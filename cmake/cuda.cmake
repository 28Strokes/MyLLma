# 本文件在 project(... CUDA) 之前 include。
#
# 为什么不能放在 project() 之后：project() 识别 nvcc 时会把编译器默认架构
# （本机 CMake 3.28 / CUDA 13 为 75）预填进 CMAKE_CUDA_ARCHITECTURES。
# 之后再判断 if(NOT CMAKE_CUDA_ARCHITECTURES) 永远为假，探测不会执行。
#
# 放在 project() 之前，变量只有两种状态：
#   - 用户传了 -DCMAKE_CUDA_ARCHITECTURES=...：已定义，尊重用户，跳过探测；
#   - 未定义：查询 nvidia-smi，得到本机算力并写入。

if(NOT DEFINED CMAKE_CUDA_ARCHITECTURES)
  # 输出示例：单卡 "8.9"，多卡两行 "8.9\n8.6"。
  execute_process(
    COMMAND nvidia-smi --query-gpu=compute_cap --format=csv,noheader
    OUTPUT_VARIABLE _caps
    OUTPUT_STRIP_TRAILING_WHITESPACE
    RESULT_VARIABLE _rc
  )

  # nvidia-smi 不存在、驱动异常或没有 GPU 时，提示手动指定架构。
  if(NOT _rc EQUAL 0 OR _caps STREQUAL "")
    message(FATAL_ERROR
      "无法探测 GPU 架构；请用 -DCMAKE_CUDA_ARCHITECTURES=<算力> 手动指定，例如 89")
  endif()

  # 多卡时每行一个算力；取第一块卡即可（本项目只需要能编译运行）。
  string(REPLACE "\n" ";" _cap_list "${_caps}")
  list(GET _cap_list 0 _cap)

  # "8.9" -> "89"：CMAKE_CUDA_ARCHITECTURES 要数字，不是 "sm_89"。
  string(STRIP "${_cap}" _cap)
  string(REPLACE "." "" _arch "${_cap}")
  set(CMAKE_CUDA_ARCHITECTURES "${_arch}")
endif()

# 验收时看这一行；用户手动指定时也会打印，便于确认。
message(STATUS "CMAKE_CUDA_ARCHITECTURES: ${CMAKE_CUDA_ARCHITECTURES}")
