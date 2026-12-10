#include <cuda_runtime_api.h>
#include <glog/logging.h>
#include <memory>
#include "base/alloc.h"

namespace base {

CUDADeviceAllocator::CUDADeviceAllocator() : DeviceAllocator(DeviceType::kDeviceCUDA) {
}

void* CUDADeviceAllocator::allocate(size_t byte_size) const {
  // 0 字节不分配：统一返回 nullptr，和 CPUDeviceAllocator 的语义保持一致。
  if (byte_size == 0) {
    return nullptr;
  }

  // cudaMalloc 是 out-param 风格：把设备地址写进 ptr，返回值表示成功/失败。
  // 设备指针不能在 host 上解引用，只能交给 cudaMemcpy/kernel 使用。
  void* ptr = nullptr;
  cudaError_t err = cudaMalloc(&ptr, byte_size);
  if (err != cudaSuccess) {
    // 显存不足时返回 nullptr，让 Buffer::allocate() 返回 false；
    // 这里不 CHECK，是为了让上层有机会选择更小的模型/释放缓存后重试。
    LOG(ERROR) << "cudaMalloc(" << byte_size << ") failed: " << cudaGetErrorString(err);
    // cudaMalloc 的失败也会留在 runtime 的 last error 里；清掉它，
    // 避免后续 cudaGetLastError() 读到这次失败的陈旧状态。
    cudaGetLastError();
    return nullptr;
  }
  return ptr;
}

void CUDADeviceAllocator::release(void* ptr) const {
  if (ptr == nullptr) {
    return;
  }

  // cudaFree 失败通常意味着指针不是 cudaMalloc 分配的，或 CUDA 上下文已损坏；
  // 继续运行没有意义，所以这里用 CHECK 直接终止。
  cudaError_t err = cudaFree(ptr);
  CHECK_EQ(err, cudaSuccess) << "cudaFree failed: " << cudaGetErrorString(err);
}

// 静态成员必须且只能在一个 .cpp 里定义一次。
std::shared_ptr<CUDADeviceAllocator> CUDADeviceAllocatorFactory::instance = nullptr;

std::shared_ptr<CUDADeviceAllocator> CUDADeviceAllocatorFactory::get_instance() {
  // 与 CPU 工厂相同：无状态分配器，整个进程共用一个实例。
  // 这里的“判空再创建”不是线程安全的懒初始化；本课测试是单线程，够用。
  if (instance == nullptr) {
    instance = std::make_shared<CUDADeviceAllocator>();
  }
  return instance;
}

}  // namespace base
