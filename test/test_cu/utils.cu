#include "utils.cuh"

namespace {

// 每个线程写一个 float；index 越界的线程直接返回。
__global__ void fill_kernel(float* data, size_t count, float value) {
  const size_t index = blockIdx.x * blockDim.x + threadIdx.x;
  if (index < count) {
    data[index] = value;
  }
}

}  // namespace

cudaError_t fill_cuda(void* data, size_t count, float value) {
  if (count == 0) {
    return cudaSuccess;
  }

  constexpr int kBlockSize = 256;
  const int grid_size = static_cast<int>((count + kBlockSize - 1) / kBlockSize);
  fill_kernel<<<grid_size, kBlockSize>>>(static_cast<float*>(data), count, value);

  // <<<>>> 是异步启动：这里返回 launch 阶段的错误；
  // 真正执行时的错误要等 cudaDeviceSynchronize() 才能拿到。
  return cudaGetLastError();
}
