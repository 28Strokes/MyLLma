#ifndef MYLLAMA_INCLUDE_BASE_BUFFER_H_
#define MYLLAMA_INCLUDE_BASE_BUFFER_H_

#include <memory>
#include "base/alloc.h"
#include "base/base.h"

namespace base {

// 一块内存/显存的“所有权 + 元数据”封装。
//
// use_external_ == false：Buffer 拥有 ptr_，析构时调用 allocator_->release()；
// use_external_ == true ：Buffer 只借用外部指针（例如第 10 课 mmap 的权重），
//                          析构时什么都不做，调用方自己管理外部内存。
//
// Buffer 对象本身禁止拷贝（NoCopyable）；需要共享时用 std::shared_ptr<Buffer>。
class Buffer : public NoCopyable, public std::enable_shared_from_this<Buffer> {
 public:
  Buffer() = default;

  // 构造的三种情况：
  // 1) ptr == nullptr 且 allocator != nullptr：立刻用 allocator 分配 byte_size 字节，
  //    device_type 取自 allocator，use_external 被置为 false；
  // 2) ptr != nullptr 且 use_external == true：只借用外部内存，不分配、不释放；
  //    外部指针不会自动推断设备，调用方需要 set_device_type()；
  // 3) ptr != nullptr 且 use_external == false：析构时会用 allocator 释放这个外部指针，
  //    只适用于“ptr 确实是该 allocator 分配的”场景，否则会 double free。
  Buffer(size_t byte_size, std::shared_ptr<DeviceAllocator> allocator = nullptr,
         void* ptr = nullptr, bool use_external = false);

  // 只有“拥有且 allocator 非空”时才 release；借用的外部指针不释放。
  virtual ~Buffer();

  // 默认构造后延迟分配。没有 allocator、byte_size 为 0、或 ptr_ 已存在时返回 false。
  bool allocate();

  // 把 buffer 的数据拷贝到 *this；拷贝长度取两者较小值，方向由两端 device_type 决定。
  // 使用目标（*this）的 allocator 执行拷贝；源可以是 external Buffer（没有 allocator）。
  void copy_from(const Buffer& buffer) const;
  void copy_from(const Buffer* buffer) const;

  void* ptr();
  const void* ptr() const;

  size_t byte_size() const;
  std::shared_ptr<DeviceAllocator> allocator() const;
  DeviceType device_type() const;
  void set_device_type(DeviceType device_type);

  // 返回“管理当前 Buffer 的那个 shared_ptr”。前提：Buffer 已经被 shared_ptr 管理；
  // 栈对象调用会抛 std::bad_weak_ptr。
  std::shared_ptr<Buffer> get_shared_from_this();

  bool is_external() const;

 private:
  size_t byte_size_ = 0;
  void* ptr_ = nullptr;
  bool use_external_ = false;
  DeviceType device_type_ = DeviceType::kDeviceUnknown;
  std::shared_ptr<DeviceAllocator> allocator_;
};

}  // namespace base

#endif  // MYLLAMA_INCLUDE_BASE_BUFFER_H_
