cmake_minimum_required(VERSION 3.20)

# 1) nvcc 不在 PATH：必须在 project() 之前兜底，否则编译器识别直接失败。
if(NOT DEFINED CMAKE_CUDA_COMPILER AND EXISTS "/usr/local/cuda/bin/nvcc")
  set(CMAKE_CUDA_COMPILER "/usr/local/cuda/bin/nvcc")
endif()

# 2) 架构探测也必须在 project() 之前，原因见上。
include(cmake/cuda.cmake)

# 3) 启用 CUDA；到这一步才真正识别 nvcc、校验架构。
project(myllama LANGUAGES CXX CUDA)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 4) CUDA 标准是独立开关；不设的话用 nvcc 自己的默认值。
set(CMAKE_CUDA_STANDARD 17)
set(CMAKE_CUDA_STANDARD_REQUIRED ON)

# 生成 compile_commands.json，供 clangd / VSCode 做跳转和补全。
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# 依赖统一在根目录查找：find_package 生成的 imported target 只在当前目录
# 及其子目录可见。放在根目录，test/ 和后续在根目录定义的 myllama 库都能用；
# 如果只在 test/ 里 find，根目录和 demo/（兄弟目录）都看不到。
find_package(GTest REQUIRED)
find_package(glog REQUIRED)

# CUDA 运行时：提供 imported target CUDA::cudart，
# 它自带 /usr/local/cuda/include 和 libcudart 的链接信息，不用手写路径。
find_package(CUDAToolkit REQUIRED)

# sentencepiece 的 apt 包（0.2.0）没有 CMake config，且 sentencepiece.pc 依赖
# 缺失的 protobuf-lite.pc，pkg_check_modules 也找不到。这里用项目内的 Find
# 模块（cmake/FindSentencePiece.cmake）直接定位头文件和库。
list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake")
find_package(SentencePiece REQUIRED)

# Armadillo 走 CMake 内置的 FindArmadillo（module 模式）；
# 后续链接时使用 ARMADILLO_INCLUDE_DIRS / ARMADILLO_LIBRARIES。
find_package(Armadillo REQUIRED)

# ---- 框架共享库 ----
# T4a 先建库；T3 已加入 buffer.cpp。
# add_library 必须写在 add_subdirectory(test) 之前，
# 这样 test/ 里的 target 才能看到并链接 myllama。
add_library(myllama SHARED
  kuiper/source/base/alloc.cpp
  kuiper/source/base/alloc_cpu.cpp
  kuiper/source/base/alloc_cu.cpp
  kuiper/source/base/buffer.cpp
)

# PUBLIC：编译 myllama 自己时用，链接 myllama 的 target 也继承。
# T4b 的 test_llm 只要链接 myllama，就自动拿到 kuiper/include。
target_include_directories(myllama PUBLIC
  ${PROJECT_SOURCE_DIR}/kuiper/include
)

# PRIVATE：glog / CUDA 是 myllama 的实现依赖，不向使用方传播 include 路径。
target_link_libraries(myllama PRIVATE
  glog::glog
  CUDA::cudart
)

# 产物放到 lib/libmyllama.so，和 scripts/check.sh 里的 LD_LIBRARY_PATH 对应。
set_target_properties(myllama PROPERTIES
  LIBRARY_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/lib
)

# 进入 test/，由 test/CMakeLists.txt 定义 test_llm。
add_subdirectory(test)
