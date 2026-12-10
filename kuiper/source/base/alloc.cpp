#include "base/alloc.h"
#include <cuda_runtime_api.h>
#include <glog/logging.h>
#include <cstring>

namespace base {

DeviceAllocator::DeviceAllocator(DeviceType device_type) : device_type_(device_type) {
}

DeviceType DeviceAllocator::device_type() const {
  return device_type_;
}

void DeviceAllocator::memcpy(const void* src_ptr, void* dest_ptr, size_t byte_size,
                             MemcpyKind memcpy_kind, void* stream, bool need_sync) const {
  // 零长度拷贝是合法 no-op。先判长度再判指针，允许调用方在“没有数据”时传空指针。
  if (byte_size == 0) {
    return;
  }

  // byte_size > 0 时，空指针一定是调用方 bug。
  // memcpy 返回 void，没有错误码可返回；用 CHECK 让程序停在第一现场，
  // 避免目标缓冲区内容不确定、错误在很远的地方才暴露。
  CHECK_NE(src_ptr, nullptr);
  CHECK_NE(dest_ptr, nullptr);

  // 公共头文件不暴露 cudaStream_t，所以参数是 void*；这里转回 CUDA 类型。
  // stream 为空 -> 同步 cudaMemcpy；非空 -> cudaMemcpyAsync。
  cudaStream_t stream_ = nullptr;
  if (stream != nullptr) {
    stream_ = static_cast<cudaStream_t>(stream);
  }

  // 方向由调用方显式传入：指针本身看不出内存在 CPU 还是 GPU。
  switch (memcpy_kind) {
    case MemcpyKind::kMemcpyCPU2CPU: {
      // 不经过 CUDA；合法指针和长度下 std::memcpy 不会失败。
      std::memcpy(dest_ptr, src_ptr, byte_size);
      break;
    }
    case MemcpyKind::kMemcpyCPU2CUDA: {
      // 同步 API 的错误通过返回值给出；异步 API 的 launch 错误也会返回，
      // 设备端延迟错误要等 need_sync 的 cudaDeviceSynchronize 才暴露。
      cudaError_t err =
          (stream_ != nullptr)
              ? cudaMemcpyAsync(dest_ptr, src_ptr, byte_size, cudaMemcpyHostToDevice, stream_)
              : cudaMemcpy(dest_ptr, src_ptr, byte_size, cudaMemcpyHostToDevice);
      CHECK_EQ(err, cudaSuccess) << "cudaMemcpy CPU2CUDA failed: " << cudaGetErrorString(err);
      break;
    }
    case MemcpyKind::kMemcpyCUDA2CPU: {
      cudaError_t err =
          (stream_ != nullptr)
              ? cudaMemcpyAsync(dest_ptr, src_ptr, byte_size, cudaMemcpyDeviceToHost, stream_)
              : cudaMemcpy(dest_ptr, src_ptr, byte_size, cudaMemcpyDeviceToHost);
      CHECK_EQ(err, cudaSuccess) << "cudaMemcpy CUDA2CPU failed: " << cudaGetErrorString(err);
      break;
    }
    case MemcpyKind::kMemcpyCUDA2CUDA: {
      cudaError_t err =
          (stream_ != nullptr)
              ? cudaMemcpyAsync(dest_ptr, src_ptr, byte_size, cudaMemcpyDeviceToDevice, stream_)
              : cudaMemcpy(dest_ptr, src_ptr, byte_size, cudaMemcpyDeviceToDevice);
      CHECK_EQ(err, cudaSuccess) << "cudaMemcpy CUDA2CUDA failed: " << cudaGetErrorString(err);
      break;
    }
    default: {
      // 未知方向不能静默按 CPU2CPU 处理，否则会拿错 API 操作显存。
      LOG(FATAL) << "Unknown MemcpyKind: " << static_cast<int>(memcpy_kind);
    }
  }

  // 只有真正经过 CUDA 的拷贝才需要同步；CPU2CPU 调 cudaDeviceSynchronize 没有意义，
  // 还会无谓地初始化 CUDA 上下文。
  // need_sync=false 时函数返回不代表设备端完成，调用方要自己保证流顺序。
  if (need_sync && memcpy_kind != MemcpyKind::kMemcpyCPU2CPU) {
    cudaError_t sync_err = cudaDeviceSynchronize();
    CHECK_EQ(sync_err, cudaSuccess)
        << "cudaDeviceSynchronize failed: " << cudaGetErrorString(sync_err);
  }
}

void DeviceAllocator::memset_zero(void* ptr, size_t byte_size, void* stream, bool need_sync) {
  // 零长度清零是 no-op；先判长度，允许空指针。
  if (byte_size == 0) {
    return;
  }
  CHECK_NE(ptr, nullptr);

  // 与 memcpy 不同，清零方向由分配器自己的 device_type_ 决定：
  // 这块内存归它管理，所以它知道该用 CPU 还是 CUDA 的 API。
  CHECK(device_type_ != DeviceType::kDeviceUnknown);

  if (device_type_ == DeviceType::kDeviceCPU) {
    // CPU 清零是同步的，stream/need_sync 对它没有意义，直接忽略。
    std::memset(ptr, 0, byte_size);
    return;
  }

  cudaStream_t stream_ = nullptr;
  if (stream != nullptr) {
    stream_ = static_cast<cudaStream_t>(stream);
  }

  cudaError_t err = (stream_ != nullptr) ? cudaMemsetAsync(ptr, 0, byte_size, stream_)
                                         : cudaMemset(ptr, 0, byte_size);
  CHECK_EQ(err, cudaSuccess) << "cudaMemset failed: " << cudaGetErrorString(err);

  if (need_sync) {
    cudaError_t sync_err = cudaDeviceSynchronize();
    CHECK_EQ(sync_err, cudaSuccess)
        << "cudaDeviceSynchronize failed: " << cudaGetErrorString(sync_err);
  }
}

}  // namespace base
