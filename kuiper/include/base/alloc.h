#ifndef MYLLAMA_INCLUDE_BASE_ALLOC_H_
#define MYLLAMA_INCLUDE_BASE_ALLOC_H_

#include <cstddef>
#include <cstdint>
#include <memory>
#include "base/base.h"

namespace base {

// 内存拷贝方向。
// 指针本身看不出内存在 CPU 还是 GPU，所以方向必须由调用方显式传入。
enum class MemcpyKind : std::uint8_t {
  kMemcpyCPU2CPU = 0,
  kMemcpyCPU2CUDA = 1,
  kMemcpyCUDA2CPU = 2,
  kMemcpyCUDA2CUDA = 3,
};

// 设备分配器抽象基类。
// 上层（Buffer/Tensor/算子）只通过 allocate/release/memcpy/memset_zero 操作内存，
// 不关心底层是 malloc/free 还是 cudaMalloc/cudaFree。
class DeviceAllocator {
 public:
  explicit DeviceAllocator(DeviceType device_type);

  // 通过基类指针/shared_ptr 删除派生对象时必须调用派生类析构，所以析构要是 virtual。
  virtual ~DeviceAllocator() = default;

  virtual DeviceType device_type() const;

  // = 0 表示纯虚函数：DeviceAllocator 不能直接实例化，派生类必须实现。
  // const 表示本课的分配器没有可变状态（第 9 课的显存池才会用 mutable 成员）。
  virtual void* allocate(size_t byte_size) const = 0;
  virtual void release(void* ptr) const = 0;

  /**
   * @brief 按指定方向拷贝内存，兼容 CPU 主存与 CUDA 显存。
   *
   * 调用方必须保证 src_ptr / dest_ptr 指向的缓冲区至少有 byte_size 字节，
   * 并且 memcpy_kind 与两端设备类型一致。
   *
   * @param[in]  src_ptr     源地址；byte_size 大于 0 时不能为空。
   * @param[out] dest_ptr    目标地址；byte_size 大于 0 时不能为空。
   * @param[in]  byte_size   拷贝字节数；为 0 时函数直接返回。
   * @param[in]  memcpy_kind 拷贝方向，默认 kMemcpyCPU2CPU。
   * @param[in]  stream      CUDA stream；nullptr 表示同步拷贝，
   *                         非空时使用 cudaMemcpyAsync。
   * @param[in]  need_sync   是否在拷贝后同步设备；仅对异步 CUDA 拷贝有意义。
   *
   * @note CPU2CPU 使用 std::memcpy，其余方向使用 cudaMemcpy / cudaMemcpyAsync。
   * @note 参数错误或 CUDA 调用失败会通过 CHECK/LOG(FATAL) 终止进程；
   *       本函数没有返回值可以上报错误。
   * @warning 源和目标区域不能重叠；本函数不做设备一致性检查。
   */
  virtual void memcpy(const void* src_ptr, void* dest_ptr, size_t byte_size,
                      MemcpyKind memcpy_kind = MemcpyKind::kMemcpyCPU2CPU, void* stream = nullptr,
                      bool need_sync = false) const;

  /**
   * @brief 把 ptr 指向的内存/显存清零。
   *
   * 清零走 CPU 还是 CUDA 由本分配器的 device_type_ 决定：
   * CPU 用 std::memset，CUDA 用 cudaMemset / cudaMemsetAsync。
   * CPU 路径会忽略 stream 和 need_sync。
   *
   * @param[in,out] ptr       待清零的地址；byte_size 大于 0 时不能为空。
   * @param[in]     byte_size 清零字节数；为 0 时直接返回。
   * @param[in]     stream    CUDA stream；nullptr 表示同步 cudaMemset。
   * @param[in]     need_sync 是否在清零后同步设备，仅对 CUDA 路径有意义。
   *
   * @note 设备类型未知、参数非法或 CUDA 调用失败会 CHECK/LOG(FATAL)。
   */
  virtual void memset_zero(void* ptr, size_t byte_size, void* stream, bool need_sync = false);

 private:
  DeviceType device_type_ = DeviceType::kDeviceUnknown;
};

// CPU 分配器：allocate/release 封装 malloc/free。
class CPUDeviceAllocator : public DeviceAllocator {
 public:
  explicit CPUDeviceAllocator();

  void* allocate(size_t byte_size) const override;
  void release(void* ptr) const override;
};

// CUDA 分配器：本课只声明，T6 在 alloc_cu.cpp 里实现 cudaMalloc/cudaFree。
class CUDADeviceAllocator : public DeviceAllocator {
 public:
  explicit CUDADeviceAllocator();

  void* allocate(size_t byte_size) const override;
  void release(void* ptr) const override;
};

// 工厂 + 单例：分配器无状态，整个进程共用一个实例。
// instance 只在头文件声明，定义必须放在 .cpp 里，否则链接期会 undefined reference。
class CPUDeviceAllocatorFactory {
 public:
  static std::shared_ptr<CPUDeviceAllocator> get_instance();

 private:
  static std::shared_ptr<CPUDeviceAllocator> instance;
};

class CUDADeviceAllocatorFactory {
 public:
  static std::shared_ptr<CUDADeviceAllocator> get_instance();

 private:
  static std::shared_ptr<CUDADeviceAllocator> instance;
};

}  // namespace base

#endif  // MYLLAMA_INCLUDE_BASE_ALLOC_H_
