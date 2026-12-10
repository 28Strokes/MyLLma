#include <gtest/gtest.h>
#include "base/alloc.h"

// 最小烟雾测试：证明测试能被 gtest 注册，并在 RUN_ALL_TESTS() 中执行。
TEST(test_hello, arithmetic) {
  EXPECT_EQ(1 + 1, 2);
}

// __cplusplus 是编译器实际使用的标准版本号；这里验证 target 确实按 C++17 编译，
// 而不是碰巧用了编译器默认的旧标准。
TEST(test_hello, cxx17_enabled) {
  EXPECT_GE(__cplusplus, 201703L);
}

TEST(test_hello, myllama_link_and_include) {
  auto alloc = base::CPUDeviceAllocatorFactory::get_instance();
  ASSERT_NE(alloc, nullptr);
  EXPECT_EQ(static_cast<int>(alloc->device_type()), static_cast<int>(base::DeviceType::kDeviceCPU));
}