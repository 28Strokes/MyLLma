#include <gtest/gtest.h>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <type_traits>
#include "base/buffer.h"

namespace {

// 用计数分配器验证 Buffer 的所有权规则：
// - allocate_calls 记录构造时是否真的申请了内存；
// - release_calls 记录析构时是否归还了内存。
class CountingAllocator : public base::DeviceAllocator {
 public:
  CountingAllocator() : DeviceAllocator(base::DeviceType::kDeviceCPU) {
  }

  void* allocate(size_t byte_size) const override {
    ++allocate_calls;
    if (byte_size == 0) {
      return nullptr;
    }
    return std::malloc(byte_size);
  }

  void release(void* ptr) const override {
    ++release_calls;
    std::free(ptr);
  }

  // allocate/release 是 const 成员函数，所以计数器必须是 mutable。
  mutable int allocate_calls = 0;
  mutable int release_calls = 0;
};

}  // namespace

TEST(test_buffer, allocate) {
  using namespace base;
  auto allocator = CPUDeviceAllocatorFactory::get_instance();
  Buffer buffer(32, allocator);

  EXPECT_NE(buffer.ptr(), nullptr);
  EXPECT_EQ(buffer.byte_size(), size_t(32));
  EXPECT_EQ(static_cast<int>(buffer.device_type()), static_cast<int>(DeviceType::kDeviceCPU));
  EXPECT_FALSE(buffer.is_external());
  EXPECT_EQ(buffer.allocator().get(), static_cast<DeviceAllocator*>(allocator.get()));
}

TEST(test_buffer, default_allocate_without_allocator) {
  using namespace base;
  Buffer buffer;

  EXPECT_FALSE(buffer.allocate());
  EXPECT_EQ(buffer.ptr(), nullptr);
  EXPECT_EQ(static_cast<int>(buffer.device_type()), static_cast<int>(DeviceType::kDeviceUnknown));
}

TEST(test_buffer, allocate_zero_size) {
  using namespace base;
  auto allocator = CPUDeviceAllocatorFactory::get_instance();
  Buffer buffer(0, allocator);

  EXPECT_EQ(buffer.ptr(), nullptr);
  EXPECT_FALSE(buffer.allocate());
}

TEST(test_buffer, allocate_twice_returns_false) {
  using namespace base;
  auto allocator = CPUDeviceAllocatorFactory::get_instance();
  Buffer buffer(32, allocator);

  ASSERT_NE(buffer.ptr(), nullptr);
  // 已经有 ptr_ 时再 allocate 返回 false，避免覆盖旧指针造成泄漏。
  EXPECT_FALSE(buffer.allocate());
}

TEST(test_buffer, raii_release) {
  using namespace base;
  auto allocator = std::make_shared<CountingAllocator>();
  {
    Buffer buffer(32, allocator);
    ASSERT_NE(buffer.ptr(), nullptr);
  }

  EXPECT_EQ(allocator->allocate_calls, 1);
  EXPECT_EQ(allocator->release_calls, 1);
}

TEST(test_buffer, use_external) {
  using namespace base;
  auto allocator = std::make_shared<CountingAllocator>();
  void* raw = std::malloc(32);
  ASSERT_NE(raw, nullptr);

  {
    Buffer buffer(32, allocator, raw, true);
    EXPECT_EQ(buffer.ptr(), raw);
    EXPECT_TRUE(buffer.is_external());
    buffer.set_device_type(DeviceType::kDeviceCPU);
  }

  // 借用的外部指针：既不分配，也不释放。
  EXPECT_EQ(allocator->allocate_calls, 0);
  EXPECT_EQ(allocator->release_calls, 0);

  // 指针没有被 Buffer 释放，仍然可以读写。
  std::memset(raw, 0x3c, 32);
  std::free(raw);
}

TEST(test_buffer, copy_from_cpu2cpu) {
  using namespace base;
  auto allocator = CPUDeviceAllocatorFactory::get_instance();
  Buffer src(32, allocator);
  Buffer dst(32, allocator);
  ASSERT_NE(src.ptr(), nullptr);
  ASSERT_NE(dst.ptr(), nullptr);

  std::memset(src.ptr(), 0x5a, 32);
  std::memset(dst.ptr(), 0, 32);

  dst.copy_from(src);

  EXPECT_EQ(std::memcmp(dst.ptr(), src.ptr(), 32), 0);
}

TEST(test_buffer, copy_from_uses_min_size) {
  using namespace base;
  auto allocator = CPUDeviceAllocatorFactory::get_instance();
  Buffer src(16, allocator);
  Buffer dst(32, allocator);
  ASSERT_NE(src.ptr(), nullptr);
  ASSERT_NE(dst.ptr(), nullptr);

  std::memset(src.ptr(), 0x22, 16);
  std::memset(dst.ptr(), 0x11, 32);

  dst.copy_from(src);

  const auto* dst_ptr = static_cast<const unsigned char*>(dst.ptr());
  for (size_t i = 0; i < 16; ++i) {
    EXPECT_EQ(dst_ptr[i], 0x22);
  }
  for (size_t i = 16; i < 32; ++i) {
    EXPECT_EQ(dst_ptr[i], 0x11);
  }
}

TEST(test_buffer, copy_from_external_source) {
  using namespace base;
  auto allocator = CPUDeviceAllocatorFactory::get_instance();
  void* raw = std::malloc(32);
  ASSERT_NE(raw, nullptr);
  std::memset(raw, 0x7e, 32);

  {
    Buffer src(32, nullptr, raw, true);
    src.set_device_type(DeviceType::kDeviceCPU);

    Buffer dst(32, allocator);
    ASSERT_NE(dst.ptr(), nullptr);

    // 目标 allocator 执行拷贝；源是 external，没有 allocator。
    dst.copy_from(&src);
    EXPECT_EQ(std::memcmp(dst.ptr(), raw, 32), 0);
  }

  std::free(raw);
}

TEST(test_buffer, get_shared_from_this) {
  using namespace base;
  auto allocator = CPUDeviceAllocatorFactory::get_instance();
  auto buffer = std::make_shared<Buffer>(32, allocator);
  auto same = buffer->get_shared_from_this();

  EXPECT_EQ(same.get(), buffer.get());
  EXPECT_EQ(buffer.use_count(), 2);
}

TEST(test_buffer, get_shared_from_this_on_stack_throws) {
  using namespace base;
  auto allocator = CPUDeviceAllocatorFactory::get_instance();
  Buffer buffer(32, allocator);

  EXPECT_THROW(buffer.get_shared_from_this(), std::bad_weak_ptr);
}

TEST(test_buffer, not_copyable) {
  static_assert(!std::is_copy_constructible<base::Buffer>::value,
                "Buffer must not be copy-constructible");
  static_assert(!std::is_copy_assignable<base::Buffer>::value,
                "Buffer must not be copy-assignable");
}
