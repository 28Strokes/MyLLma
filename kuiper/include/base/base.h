#ifndef MYLLAMA_INCLUDE_BASE_BASE_H_
#define MYLLAMA_INCLUDE_BASE_BASE_H_

#include <cstdint>

namespace base {

// 设备标签：Allocator/Buffer/Tensor 用它决定资源从哪申请、拷贝走哪个方向。
enum class DeviceType : std::uint8_t {
  kDeviceUnknown = 0,  // 还未确定设备
  kDeviceCPU = 1,
  kDeviceCUDA = 2,
};

// 禁止拷贝基类
class NoCopyable {
  // protected：只允许派生类构造/析构，外部不能直接创建 NoCopyable 对象
 protected:
  NoCopyable() = default;
  // 非虚 + protected：NoCopyable 只作为策略基类，禁止通过 NoCopyable* delete 派生对象；
  // 派生类自己的析构函数仍然可以调用它。
  ~NoCopyable() = default;
  // 删除拷贝构造和拷贝赋值，避免浅拷贝导致的双重释放问题
  NoCopyable(const NoCopyable& other) = delete;
  NoCopyable& operator=(const NoCopyable& other) = delete;
};

}  // namespace base

#endif  // MYLLAMA_INCLUDE_BASE_BASE_H_