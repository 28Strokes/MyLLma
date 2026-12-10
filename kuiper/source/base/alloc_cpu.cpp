#include <cstdlib>
#include <memory>
#include "base/alloc.h"

namespace base {

CPUDeviceAllocator::CPUDeviceAllocator() : DeviceAllocator(DeviceType::kDeviceCPU) {
}

void* CPUDeviceAllocator::allocate(size_t byte_size) const {
  // 0 字节不分配：malloc(0) 的返回值可能是 nullptr，也可能是不可解引用的非空指针，
  // 行为依赖实现；统一返回 nullptr，让 Buffer::allocate 能明确判断失败。
  if (byte_size == 0) {
    return nullptr;
  }

  // 这里管理的是裸字节，不是有构造/析构函数的对象，所以用 malloc/free。
  // malloc 失败返回 nullptr，由上层（Buffer::allocate）决定怎么处理。
  return std::malloc(byte_size);
}

void CPUDeviceAllocator::release(void* ptr) const {
  // free(nullptr) 是合法的 no-op；显式判断让意图更清楚。
  if (ptr != nullptr) {
    std::free(ptr);
  }
}

// 静态成员必须且只能在一个 .cpp 里定义一次。
// 只声明不定义，T5 调用 get_instance() 时链接期会报 undefined reference。
std::shared_ptr<CPUDeviceAllocator> CPUDeviceAllocatorFactory::instance = nullptr;

std::shared_ptr<CPUDeviceAllocator> CPUDeviceAllocatorFactory::get_instance() {
  // 分配器无状态，整个进程共用一个实例即可。
  // 这里的“判空再创建”不是线程安全的懒初始化；本课测试是单线程，够用。
  // 如果以后要在多线程里首次调用，改用 C++11 函数内 static（magic static）。
  if (instance == nullptr) {
    instance = std::make_shared<CPUDeviceAllocator>();
  }
  return instance;
}

}  // namespace base
