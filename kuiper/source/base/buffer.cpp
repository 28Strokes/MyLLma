#include "base/buffer.h"
#include <glog/logging.h>
#include <algorithm>
#include <utility>

namespace base {

Buffer::Buffer(size_t byte_size, std::shared_ptr<DeviceAllocator> allocator, void* ptr,
               bool use_external)
    : byte_size_(byte_size),
      ptr_(ptr),
      use_external_(use_external),
      allocator_(std::move(allocator)) {
  // 只处理“自己分配”的情况。外部指针的 device_type 无法从 ptr 推断，
  // 保留 kDeviceUnknown，等调用方 set_device_type()。
  if (ptr_ == nullptr && allocator_ != nullptr) {
    device_type_ = allocator_->device_type();
    use_external_ = false;
    ptr_ = allocator_->allocate(byte_size_);
  }
}

Buffer::~Buffer() {
  // 三个条件缺一不可：拥有、指针非空、有 allocator 才能释放。
  // 借用的外部指针（use_external_ == true）不能在这里 release，否则可能 double free。
  if (!use_external_ && ptr_ != nullptr && allocator_ != nullptr) {
    allocator_->release(ptr_);
    ptr_ = nullptr;
  }
}

bool Buffer::allocate() {
  // 默认构造后使用；如果已经有 ptr_（构造时已分配/借用），直接返回 false，
  // 避免覆盖旧指针造成泄漏。
  if (allocator_ == nullptr || byte_size_ == 0 || ptr_ != nullptr) {
    return false;
  }

  use_external_ = false;
  ptr_ = allocator_->allocate(byte_size_);
  return ptr_ != nullptr;
}

void Buffer::copy_from(const Buffer& buffer) const {
  // 允许目标比源小/大：只拷贝两者较小值，避免越界。
  const size_t copy_size = std::min(byte_size_, buffer.byte_size_);
  if (copy_size == 0) {
    return;
  }

  // 目标必须知道怎么拷贝；源可以是 external Buffer，没有 allocator。
  CHECK(allocator_ != nullptr);
  CHECK(buffer.ptr_ != nullptr);

  const DeviceType src_device = buffer.device_type_;
  const DeviceType dst_device = device_type_;
  CHECK(src_device != DeviceType::kDeviceUnknown && dst_device != DeviceType::kDeviceUnknown);

  // 方向由两端设备决定；CPU2CPU 是默认值。
  MemcpyKind memcpy_kind = MemcpyKind::kMemcpyCPU2CPU;
  if (src_device == DeviceType::kDeviceCPU && dst_device == DeviceType::kDeviceCUDA) {
    memcpy_kind = MemcpyKind::kMemcpyCPU2CUDA;
  } else if (src_device == DeviceType::kDeviceCUDA && dst_device == DeviceType::kDeviceCPU) {
    memcpy_kind = MemcpyKind::kMemcpyCUDA2CPU;
  } else if (src_device == DeviceType::kDeviceCUDA && dst_device == DeviceType::kDeviceCUDA) {
    memcpy_kind = MemcpyKind::kMemcpyCUDA2CUDA;
  }

  // 用目标 allocator 执行拷贝：源可能是 external，根本没有 allocator。
  allocator_->memcpy(buffer.ptr_, ptr_, copy_size, memcpy_kind);
}

void Buffer::copy_from(const Buffer* buffer) const {
  // 先判空再解引用；然后复用引用版本，避免维护两份相同的方向判断逻辑。
  CHECK(buffer != nullptr);
  copy_from(*buffer);
}

void* Buffer::ptr() {
  return ptr_;
}

const void* Buffer::ptr() const {
  return ptr_;
}

size_t Buffer::byte_size() const {
  return byte_size_;
}

std::shared_ptr<DeviceAllocator> Buffer::allocator() const {
  return allocator_;
}

DeviceType Buffer::device_type() const {
  return device_type_;
}

void Buffer::set_device_type(DeviceType device_type) {
  device_type_ = device_type;
}

std::shared_ptr<Buffer> Buffer::get_shared_from_this() {
  return shared_from_this();
}

bool Buffer::is_external() const {
  return use_external_;
}

}  // namespace base
