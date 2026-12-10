# MyLLama

从零实现一个支持 **CPU / CUDA 双后端** 的大模型推理框架，作为《动手自制大模型推理框架》课程的个人重写项目。

目标模型：Llama3.2、Qwen2.5、Qwen3（量化权重）。

## 当前进度

| 里程碑 | 内容 | 状态 |
|---|---|---|
| M1 基础层 | 构建系统、内存管理、算子基类、Tensor | 🚧 第 1 课完成 |
| M2 单算子 | RMSNorm、量化、向量化、显存池 | ⬜ |
| M3 模型加载 | mmap、算子层创建、后端选择 | ⬜ |
| M4 Transformer 算子 | Matmul、KV Cache、MLP、MHA、RoPE 等 | ⬜ |
| M5 端到端 | Tokenizer、Sampler、Demo、Qwen3 | ⬜ |

详细路线见 [`docs/ROADMAP.md`](docs/ROADMAP.md)，实时进度见 [`docs/PROGRESS.md`](docs/PROGRESS.md)。

## 环境

- Ubuntu 24.04、GCC 13.3、CMake 3.28
- CUDA 13.0、RTX 4070 Laptop（sm_89，8GB）
- 依赖：GTest、glog、Armadillo、SentencePiece
- 语言标准：**C++17 / CUDA 17**

## 构建与测试

```bash
# 一键：配置 + 编译 + 全量测试
bash scripts/check.sh

# 或手动
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j$(nproc)
export LD_LIBRARY_PATH=$PWD/lib:/usr/local/lib:$LD_LIBRARY_PATH
./build/test/test_llm
```

## 目录结构

```
kuiper/include/     头文件（base / tensor / op / model / sampler）
kuiper/source/      实现
test/               gtest 测试
demo/               推理示例
tools/              权重导出脚本
models/             模型权重与 tokenizer（不提交）
docs/               学习路线、进度、交接卡（课件不入库）
```

## 学习流程

本项目按课推进，每课一个对话，进度与接口契约都落在 `docs/` 中，不依赖聊天记录。入口见 [`docs/START_HERE.md`](docs/START_HERE.md)，协作约定见 [`AGENTS.md`](AGENTS.md)。

## 说明

- 课程资料（`docs/course-notes/`）为课程方版权内容，**不纳入本仓库**，仅本地存放。
- 参考实现：[zjhellofss/KuiperLLama](https://github.com/zjhellofss/KuiperLLama)，仅用于对照学习。
- 本仓库代码为个人学习实现，未声明开源许可证。
