#include <gtest/gtest.h>
#include <cstring>
#include <memory>
#include "base/buffer.h"
#include "utils.cuh"

namespace {

constexpr size_t kElements = 64;
constexpr size_t kBytes = kElements * sizeof(float);

void fill_host(float* data, size_t count, float base) {
  for (size_t i = 0; i < count; ++i) {
    data[i] = base + static_cast<float>(i);
  }
}

}  // namespace

TEST(test_buffer_cu, allocator_basics) {
  using namespace base;
  auto allocator = CUDADeviceAllocatorFactory::get_instance();
  auto allocator2 = CUDADeviceAllocatorFactory::get_instance();

  EXPECT_EQ(allocator.get(), allocator2.get());
  EXPECT_EQ(static_cast<int>(allocator->device_type()), static_cast<int>(DeviceType::kDeviceCUDA));
  EXPECT_EQ(allocator->allocate(0), nullptr);
}

TEST(test_buffer_cu, cpu_cuda_roundtrip) {
  using namespace base;
  auto cpu_allocator = CPUDeviceAllocatorFactory::get_instance();
  auto cuda_allocator = CUDADeviceAllocatorFactory::get_instance();

  Buffer cpu_src(kBytes, cpu_allocator);
  Buffer cuda_buf(kBytes, cuda_allocator);
  Buffer cpu_dst(kBytes, cpu_allocator);
  ASSERT_NE(cpu_src.ptr(), nullptr);
  ASSERT_NE(cuda_buf.ptr(), nullptr);
  ASSERT_NE(cpu_dst.ptr(), nullptr);

  fill_host(static_cast<float*>(cpu_src.ptr()), kElements, 1.0f);
  cuda_buf.copy_from(cpu_src);
  cpu_dst.copy_from(cuda_buf);

  const auto* src = static_cast<const float*>(cpu_src.ptr());
  const auto* dst = static_cast<const float*>(cpu_dst.ptr());
  for (size_t i = 0; i < kElements; ++i) {
    EXPECT_FLOAT_EQ(dst[i], src[i]);
  }
}

TEST(test_buffer_cu, cuda_to_cuda) {
  using namespace base;
  auto cpu_allocator = CPUDeviceAllocatorFactory::get_instance();
  auto cuda_allocator = CUDADeviceAllocatorFactory::get_instance();

  Buffer cpu_src(kBytes, cpu_allocator);
  Buffer cuda_src(kBytes, cuda_allocator);
  Buffer cuda_dst(kBytes, cuda_allocator);
  Buffer cpu_dst(kBytes, cpu_allocator);
  ASSERT_NE(cpu_src.ptr(), nullptr);
  ASSERT_NE(cuda_src.ptr(), nullptr);
  ASSERT_NE(cuda_dst.ptr(), nullptr);
  ASSERT_NE(cpu_dst.ptr(), nullptr);

  fill_host(static_cast<float*>(cpu_src.ptr()), kElements, 2.0f);
  cuda_src.copy_from(cpu_src);
  cuda_dst.copy_from(cuda_src);
  cpu_dst.copy_from(cuda_dst);

  const auto* src = static_cast<const float*>(cpu_src.ptr());
  const auto* dst = static_cast<const float*>(cpu_dst.ptr());
  for (size_t i = 0; i < kElements; ++i) {
    EXPECT_FLOAT_EQ(dst[i], src[i]);
  }
}

TEST(test_buffer_cu, memset_zero) {
  using namespace base;
  auto cpu_allocator = CPUDeviceAllocatorFactory::get_instance();
  auto cuda_allocator = CUDADeviceAllocatorFactory::get_instance();

  Buffer cpu_src(kBytes, cpu_allocator);
  Buffer cuda_buf(kBytes, cuda_allocator);
  Buffer cpu_dst(kBytes, cpu_allocator);
  ASSERT_NE(cpu_src.ptr(), nullptr);
  ASSERT_NE(cuda_buf.ptr(), nullptr);
  ASSERT_NE(cpu_dst.ptr(), nullptr);

  std::memset(cpu_src.ptr(), 0x5a, kBytes);
  cuda_buf.copy_from(cpu_src);
  cuda_allocator->memset_zero(cuda_buf.ptr(), kBytes, nullptr, true);
  cpu_dst.copy_from(cuda_buf);

  const auto* dst = static_cast<const unsigned char*>(cpu_dst.ptr());
  for (size_t i = 0; i < kBytes; ++i) {
    EXPECT_EQ(dst[i], 0);
  }
}

TEST(test_buffer_cu, async_copy_need_sync) {
  using namespace base;
  auto cpu_allocator = CPUDeviceAllocatorFactory::get_instance();
  auto cuda_allocator = CUDADeviceAllocatorFactory::get_instance();

  Buffer cpu_src(kBytes, cpu_allocator);
  Buffer cuda_buf(kBytes, cuda_allocator);
  Buffer cpu_dst(kBytes, cpu_allocator);
  ASSERT_NE(cpu_src.ptr(), nullptr);
  ASSERT_NE(cuda_buf.ptr(), nullptr);
  ASSERT_NE(cpu_dst.ptr(), nullptr);

  fill_host(static_cast<float*>(cpu_src.ptr()), kElements, 3.0f);

  cudaStream_t stream = nullptr;
  ASSERT_EQ(cudaStreamCreate(&stream), cudaSuccess);

  // 异步 CPU->CUDA；need_sync=true 让函数在返回前 cudaDeviceSynchronize()。
  cuda_allocator->memcpy(cpu_src.ptr(), cuda_buf.ptr(), kBytes, MemcpyKind::kMemcpyCPU2CUDA, stream,
                         true);
  cuda_allocator->memcpy(cuda_buf.ptr(), cpu_dst.ptr(), kBytes, MemcpyKind::kMemcpyCUDA2CPU);

  ASSERT_EQ(cudaStreamDestroy(stream), cudaSuccess);

  const auto* src = static_cast<const float*>(cpu_src.ptr());
  const auto* dst = static_cast<const float*>(cpu_dst.ptr());
  for (size_t i = 0; i < kElements; ++i) {
    EXPECT_FLOAT_EQ(dst[i], src[i]);
  }
}

TEST(test_buffer_cu, fill_kernel) {
  using namespace base;
  auto cpu_allocator = CPUDeviceAllocatorFactory::get_instance();
  auto cuda_allocator = CUDADeviceAllocatorFactory::get_instance();

  Buffer cuda_buf(kBytes, cuda_allocator);
  Buffer cpu_dst(kBytes, cpu_allocator);
  ASSERT_NE(cuda_buf.ptr(), nullptr);
  ASSERT_NE(cpu_dst.ptr(), nullptr);

  constexpr float kValue = 3.25f;
  ASSERT_EQ(fill_cuda(cuda_buf.ptr(), kElements, kValue), cudaSuccess);
  ASSERT_EQ(cudaDeviceSynchronize(), cudaSuccess);
  cpu_dst.copy_from(cuda_buf);

  const auto* dst = static_cast<const float*>(cpu_dst.ptr());
  for (size_t i = 0; i < kElements; ++i) {
    EXPECT_FLOAT_EQ(dst[i], kValue);
  }
}
