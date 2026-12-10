# T2a 先用显式源文件列表，便于看清“哪些文件进 test_llm”。
# 测试文件多了以后可以改用 aux_source_directory，但新增文件后需要重新 configure。
add_executable(test_llm
  test_main.cpp
  test_hello.cpp
  test_tensor/test_buffer.cpp
  test_cu/utils.cu
  test_cu/test_buffer_cu.cpp
)

# test_main.cpp 自己提供了 main()，所以 GTest 只链接 GTest::gtest，
# 不链 GTest::gtest_main，否则会出现两个 main。
# test_llm 含 .cu 源文件，CUDA::cudart 同时给 C++ 测试文件提供 CUDA 头文件路径。
target_link_libraries(test_llm PRIVATE
  myllama
  GTest::gtest
  glog::glog
  CUDA::cudart
)

# 供 CTest / IDE 生成器启动该 target 时使用：把工作目录固定为项目根，
# 这样测试访问 models/ 等相对路径时不会因启动目录不同而失效。
# CUDA_RUNTIME_LIBRARY Shared 与 CUDA::cudart 保持一致，避免混用静态/动态 cudart。
set_target_properties(test_llm PROPERTIES
  WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
  CUDA_RUNTIME_LIBRARY Shared
)
