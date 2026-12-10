#ifndef MYLLAMA_TEST_TEST_CU_UTILS_CUH_
#define MYLLAMA_TEST_TEST_CU_UTILS_CUH_

#include <cuda_runtime_api.h>
#include <cstddef>

// 用同一个 value 填满 data[0..count)（设备端）。
// data 必须是 cudaMalloc 分配的设备指针，count 是 float 元素个数。
// 返回 kernel 启动错误；设备端执行错误需要调用方再 cudaDeviceSynchronize() 获取。
cudaError_t fill_cuda(void* data, size_t count, float value);

#endif  // MYLLAMA_TEST_TEST_CU_UTILS_CUH_
