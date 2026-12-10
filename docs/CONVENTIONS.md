# 工程约定（每课结束更新）

本文件是跨对话的"技术记忆"：环境、命令、风格、以及已经冻结的接口。
**新对话开始前必须读一遍**，避免重复决策或接口漂移。

## 1. 环境

| 项 | 值 |
|---|---|
| OS | Ubuntu 24.04 |
| 编译器 | GCC/G++ 13.3.0 |
| CUDA | 13.0（`/usr/local/cuda`），nvcc V13.0.88 |
| GPU | RTX 4070 Laptop 8GB，compute capability 8.9 |
| CMake | 3.28.3 |
| 依赖 | GTest、glog、Armadillo、SentencePiece 已装（系统路径） |
| 语言标准 | **C++17 / CUDA 17**（必须；CUDA 13 的 CCCL 要求） |

已知环境适配：

- CUDA 13 移除了 `cub::Max`，BlockReduce 求最大值用 `cuda::maximum<>{}`。
- 不要写死 `CMAKE_CUDA_ARCHITECTURES`，用 `cmake/cuda.cmake` 自动探测（本机为 89）；探测必须在 `project(... CUDA)` **之前**，否则 `project()` 会按 nvcc 默认值预填（本机 CMake 3.28 为 75），无法区分用户指定与默认值。
- 链接 CUDA 运行时需要 `cudart`；`CMAKE_CUDA_COMPILER_LIBRARY_ROOT/lib64` 加入链接目录。
- nvcc 在 `/usr/local/cuda/bin/nvcc`，但**不在 PATH**；`project(... CUDA)` 前需用 `CMAKE_CUDA_COMPILER` 兜底。
- GTest 1.14.0 / glog 0.6.0 的 config 在 `/usr/lib/x86_64-linux-gnu/cmake/`，链接 target 为 `GTest::gtest`、`glog::glog`。
- sentencepiece 0.2.0（apt）**没有 CMake config**，且 `sentencepiece.pc` 依赖缺失的 `protobuf-lite.pc`；需自写 `cmake/FindSentencePiece.cmake`（头文件 `/usr/include/sentencepiece_processor.h`，库 `/usr/lib/x86_64-linux-gnu/libsentencepiece.so`）。
- Armadillo 12.6.7 走内置 `FindArmadillo`，变量是大写 `ARMADILLO_INCLUDE_DIRS` / `ARMADILLO_LIBRARIES`。
- clang-format：APT 因 `libllvm18` 版本冻结冲突装不上（要求 `=1:18.1.3-1`，系统是 `1:18.1.3-1ubuntu1`），改用用户级 venv：`~/.local/venvs/clang-format`（18.1.8），软链到 `~/.local/bin/clang-format`。**不要为此升级/降级系统 LLVM**。

## 2. 目录约定

```
MyLLama/
├── CMakeLists.txt
├── cmake/cuda.cmake
├── kuiper/
│   ├── include/{base,tensor,op,model,sampler}/
│   └── source/{base,tensor,op,model,sampler}/
│       └── op/kernels/{cpu,cuda}/
├── test/
│   ├── CMakeLists.txt
│   ├── test_main.cpp
│   ├── utils.cu / utils.cuh
│   └── test_{tensor,op,cu,model,optimized}/
├── demo/
├── tools/
├── models/          # 权重与 tokenizer，不提交
├── lib/             # 构建产物 libmyllama.so
└── docs/            # 本学习资料，不属于最终代码
```

- 头文件根：`kuiper/include`，include 时写 `"base/alloc.h"`、`"tensor/tensor.h"`。
- 源码根：`kuiper/source`，按模块分目录。
- 测试可执行文件：`test_llm`。框架库：`myllama`（shared）。
- `docs/course-notes/` 为课程方版权资料，**不入库**（`.gitignore`），仅本地保留。

## 3. 构建与测试命令

```bash
# 一键：配置 + 编译 + 全量测试（pre-push 钩子也跑这个）
bash scripts/check.sh

# 配置（Debug 便于调试；Release 用于性能对比）
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug

# 编译
cmake --build build -j$(nproc)

# 运行全部测试
export LD_LIBRARY_PATH=$PWD/lib:/usr/local/lib:$LD_LIBRARY_PATH
./build/test/test_llm

# 只跑某组
./build/test/test_llm --gtest_filter='test_buffer.*'

# CUDA 越界检查（有问题时）
compute-sanitizer --tool memcheck ./build/test/test_llm --gtest_filter='test_cu_*'
```

> 每课验收 = 本课新测试 + 历史全部测试通过（回归门禁）。

## 4. 代码风格

- 基于 Google style，见 `.clang-format`：2 空格缩进、100 列、指针左贴（`int* p`）、`const` 左置。
- 命名：类型 `PascalCase`；函数/变量 `snake_case`；成员变量带尾下划线 `size_`；常量 `kPascalCase`。
- 命名空间：`base`、`tensor`、`op`、`kernel`、`model`、`sampler`。
- 头文件保护：`MYLLAMA_INCLUDE_<PATH>_H_` 或 `#pragma once`（全项目统一一种，推荐前者）。
- 不写 `using namespace` 到头文件。
- 注释用中文或英文均可，但同一文件保持一致；关键设计写"为什么"，不写"是什么"。

## 5. 错误处理与所有权

- 可恢复错误：返回 `base::Status`（`error::InvalidArgument(...)` 等），调用方用 `STATUS_CHECK` 或 `if (!status)`。
- 不可恢复的内部不变量：`CHECK` / `LOG(FATAL)`。
- 内存所有权：
  - `Buffer` 拥有内存时析构自动 `release`；`use_external = true` 时只借用，不释放。
  - `Tensor` 通过 `shared_ptr<Buffer>` 共享存储；`assign()` 只接管已有 Buffer，不拷贝。
- 设备一致性：张量/权重的 `device_type()` 必须与算子后端一致，跨设备先 `to_cpu()/to_cuda()`。
- CUDA 调用后检查 `cudaGetLastError()`；异步拷贝注意 `need_sync` / stream 顺序。

## 6. 测试约定

- 每个模块至少覆盖：正常路径、边界（0/1 元素）、错误路径（空张量、错误设备）。
- 数值算子：CPU 与 CUDA 结果对比，`float` 绝对误差 `1e-5` 量级（量化算子另定）。
- 测试命名：`TEST(test_<模块>, <行为>)`，例如 `TEST(test_buffer, use_external)`。
- 新测试加到 `test/CMakeLists.txt` 对应目录（用 `aux_source_directory` 时新增文件需重新 cmake）。

## 7. 参考实现使用规则

- 先读课件 → 自己设计 → 编译报错 → 再看 `/home/hyt/KuiperLLama` 对应文件。
- 可以对照：接口签名、数据布局、边界处理。
- 不要：整段复制、提前引入后面课程的模块、照搬 C++20 写法。

## 8. 接口契约（冻结表）

> 每课结束把"下一课会依赖"的接口登记到这里。后续课程只能扩展，不能悄悄改语义。

| 模块 | 符号 | 约定 | 冻结于 |
|---|---|---|---|
| 构建 | `test_llm` | 测试可执行文件名；链接 `myllama`（继承其 PUBLIC include）与 `GTest::gtest`/`glog::glog`，不链 `gtest_main` | 第1课（T4b 扩展） |
| 构建 | `test_llm`（CUDA 测试） | `test_cu/*.cu` 加入 `test_llm`；链接 `CUDA::cudart`，`CUDA_RUNTIME_LIBRARY Shared`；本课不需要 `CUDA_SEPARABLE_COMPILATION` | 第2课 |
| 构建 | `myllama` | 框架共享库 target/产物 `lib/libmyllama.so`；`PUBLIC` include `kuiper/include`；`PRIVATE` 链接 `glog::glog`、`CUDA::cudart` | 第1课（T4a 扩展） |
| 依赖 | `CUDA::cudart` | `find_package(CUDAToolkit REQUIRED)` 提供的 imported target；`myllama` 以 PRIVATE 链接 | 第2课 |
| base | `base::DeviceType` | `kDeviceUnknown=0`、`kDeviceCPU=1`、`kDeviceCUDA=2`；底层 `uint8_t` | 第2课 |
| base | `base::MemcpyKind` | `kMemcpyCPU2CPU=0`、`kMemcpyCPU2CUDA=1`、`kMemcpyCUDA2CPU=2`、`kMemcpyCUDA2CUDA=3` | 第2课 |
| base | `base::DeviceAllocator` | 虚析构；纯虚 `allocate/release`；`memcpy/memset_zero`；`device_type()` | 第2课 |
| base | 分配器实现/工厂 | `CPUDeviceAllocator`（malloc/free）、`CUDADeviceAllocator`（cudaMalloc/cudaFree）；工厂 `get_instance()` 返回 `shared_ptr` | 第2课 |
| base | `base::Buffer` | 拥有/借用内存；`use_external=true` 不释放；`copy_from` 用目标 allocator、长度取 min、方向由两端 `device_type` 决定；`NoCopyable` + `enable_shared_from_this` | 第2课 |
| 目录 | `kuiper/include` / `kuiper/source` | 头文件根 / 源码根 | 第1课 |
| 语言 | C++17 / CUDA 17 | 全项目标准 | 第1课 |
| 构建 | `cmake/cuda.cmake` | 架构探测；必须在 `project()` 前 include，输出 `CMAKE_CUDA_ARCHITECTURES=89` | 第1课 |
| 依赖 | `GTest::gtest` / `glog::glog` | 测试链接 target；自己写 `main()`，不链 `gtest_main` | 第1课 |
| 依赖 | `SentencePiece::sentencepiece` | imported target（`cmake/FindSentencePiece.cmake`） | 第1课 |
| 依赖 | `ARMADILLO_INCLUDE_DIRS` / `ARMADILLO_LIBRARIES` | 内置 `FindArmadillo`（module 模式） | 第1课 |
| 工具 | `bash scripts/check.sh` | 本地质量门禁：配置 + 编译 + 全量测试 | 第1课 |
| Git | `main` / `feat/lesson-NN-*` / `lesson-NN` tag | 主干保护 + 每课分支 + 每课标签 | 第1课 |

（后续课逐行追加：`base::Status`、`DeviceType`、`Buffer`、`Tensor`、`Layer`、kernel 接口……）

## 9. Git 规范

- 远程：<https://github.com/28Strokes/MyLLma>（PUBLIC）。`docs/course-notes/` 与模型权重不入库。
- 凭据：`gh auth setup-git` 已配置 HTTPS credential helper（`gh auth git-credential`），push 无需手动输入 token。
- 提交身份：本仓库 `user.email` 必须是 GitHub 规范 noreply `76995612+28Strokes@users.noreply.github.com`。若用旧式 `28Strokes@users.noreply.github.com`，GitHub squash merge 会把作者改写成规范 noreply，并自动追加 `Co-authored-by: 28Strokes <旧邮箱>`。
- 模型：Trunk-based。`main` 始终可构建、全量测试通过；禁止直接 push `main`。服务端已开分支保护（必需 PR、禁止 force push/删除、`enforce_admins`），本地 `.githooks/pre-push` 再做一次直推拦截。
- 分支：`feat/lesson-NN-<slug>`（如 `feat/lesson-02-memory-allocator`），合并后删除。
- 提交：Conventional Commits + **中文**标题 + 中文要点正文（参考 StreamSight 仓库）：

  ```text
  <type>(<scope>): <简洁中文标题>

  - <变更点 1>
  - <变更点 2>
  ```

- 提交粒度：**每课只保留一个提交**。开发期可多次 WIP；收尾用 `git reset --soft main` 或 `git rebase -i main` 压成一个 commit；PR squash 后 `main` 上每课只有一个 commit。
- 合并：PR + squash merge，PR 正文按 `.github/pull_request_template.md` 填写。
- 标签：每课完成在 `main` 打 annotated tag `lesson-NN`；里程碑打 `v0.x.0`。
- 钩子：`core.hooksPath=.githooks`；`pre-commit` 查格式/大文件，`pre-push` 拦截直推 `main` 并跑全量测试。
- 忽略：`build/`、`lib/`、`models/`、`*.bin`、`*.gguf`、`tokenizer.model`、`docs/course-notes/`。
