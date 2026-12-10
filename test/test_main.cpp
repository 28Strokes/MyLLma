#include <glog/logging.h>
#include <gtest/gtest.h>

int main(int argc, char* argv[]) {
  // 先初始化 glog：测试正文里的 LOG(INFO) 等才有输出目标。
  google::InitGoogleLogging(argv[0]);
  // 同时输出到 stderr。不设置 FLAGS_log_dir：目录不存在时 glog 会额外报警告。
  FLAGS_alsologtostderr = true;

  // 由 gtest 解析自己的参数，例如 --gtest_filter='test_hello.*'。
  testing::InitGoogleTest(&argc, argv);

  LOG(INFO) << "Start Test...";

  const int result = RUN_ALL_TESTS();

  // 与 InitGoogleLogging 配对，释放 glog 内部资源。
  google::ShutdownGoogleLogging();
  return result;
}
