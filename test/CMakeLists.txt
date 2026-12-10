# T2a 先用显式源文件列表，便于看清“哪些文件进 test_llm”。
# 测试文件多了以后可以改用 aux_source_directory，但新增文件后需要重新 configure。
add_executable(test_llm
  test_main.cpp
  test_hello.cpp
)

# test_main.cpp 自己提供了 main()，所以只链接 GTest::gtest。
# 如果同时链 GTest::gtest_main，会出现两个 main，链接期报 duplicate symbol。
target_link_libraries(test_llm PRIVATE
  GTest::gtest
  glog::glog
)

# 后续课程的头文件按 "base/xxx.h"、"tensor/xxx.h" 引用，根目录是 kuiper/include。
# 第 2 课建立 myllama 共享库后，这里改成链接 myllama，由 PUBLIC 属性自动继承。
target_include_directories(test_llm PRIVATE
  ${PROJECT_SOURCE_DIR}/kuiper/include
)

# 供 CTest / IDE 生成器启动该 target 时使用：把工作目录固定为项目根，
# 这样测试访问 models/ 等相对路径时不会因启动目录不同而失效。
set_target_properties(test_llm PROPERTIES
  WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
)
