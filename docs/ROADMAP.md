# MyLLama 课程路线图

目标：按课程顺序，从零实现一个支持 CPU/CUDA 双后端、可跑 Llama3.2 / Qwen2.5 / Qwen3 的大模型推理框架。

## 最终架构（你会一层层搭出来）

```
                ┌──────────────────────────────┐
                │ demo/  main.cpp  采样与生成循环 │
                └──────────────┬───────────────┘
                               │
                ┌──────────────▼───────────────┐
                │ model/  配置解析、权重加载、     │
                │         Transformer 层组装     │
                └──────────────┬───────────────┘
                               │
     ┌─────────────────────────▼─────────────────────────┐
     │ op/  算子层：Layer / LayerParam / 各算子(Matmul,    │
     │      RMSNorm, RoPE, MHA, SwiGLU, Add, Embedding…)  │
     └───────────────┬───────────────────┬───────────────┘
                     │                   │
        ┌────────────▼───────┐  ┌────────▼──────────────┐
        │ kernels/cpu        │  │ kernels/cuda          │
        │ (朴素/armadillo)    │  │ (CUDA kernel + cublas)│
        └────────────┬───────┘  └────────┬──────────────┘
                     │                   │
     ┌───────────────▼───────────────────▼───────────────┐
     │ tensor/  Tensor（形状+类型+Buffer）                 │
     │ base/    Allocator / Buffer / Status / mmap        │
     └───────────────────────────────────────────────────┘
```

数据流（第 21 课会完整串起来）：

```
输入文本 → Tokenizer → token ids → Embedding → N × (RMSNorm → Attention → Add
        → RMSNorm → MLP/SwiGLU → Add) → RMSNorm → LM Head → logits → Sampler → 下一个 token
```

## 五个里程碑

| 里程碑 | 课次 | 完成后你能做到 |
|---|---|---|
| M1 基础层 | 1–4 | 项目能编译测试；有内存管理、算子基类、Tensor |
| M2 单算子 | 5–9 | RMSNorm 的 CPU/CUDA 实现、量化、向量化、显存池 |
| M3 模型加载 | 10–12 | mmap 读权重、创建所有层、CPU/GPU 后端切换 |
| M4 Transformer 算子 | 13–19 | Matmul、KV Cache、MLP、MHA、RoPE/Add/Embedding/Softmax |
| M5 端到端 | 20–22 | Tokenizer + 采样 + Demo，能真正生成文本；支持 Qwen3 |

## 课程明细

> "对照参考"是 `/home/hyt/KuiperLLama` 里对应的文件，**卡住时再看**，不要提前通读。
> 课件路径统一在 `docs/course-notes/`。

| 课 | 主题 | 你写什么 | 对照参考 | 验收 |
|---|---|---|---|---|
| 0 | 绪论 | 无代码，读课件 | — | 能画出上面的数据流 |
| 1 | 环境与项目骨架 | 目录、CMake、gtest 框架、hello 测试 | `CMakeLists.txt`、`test/CMakeLists.txt` | 构建成功，1 个测试通过 |
| 2 | 内存与设备管理 | `base/base.h`、`alloc.*`、`buffer.*` | `include/base/`、`source/base/` | buffer/alloc 单元测试全过 |
| 3 | 算子类设计 | `op/layer.h/.cpp`（BaseLayer/Layer/LayerParam） | `include/op/layer.h`、`source/op/layer.cpp` | 可实例化、输入输出与权重设置正确 |
| 4 | Tensor 设计与实现 | `tensor/tensor.h/.cpp` | `include/tensor/`、`source/tensor/` | 初始化/分配/访问/reshape/clone 测试全过 |
| 5 | RMSNorm 算子 | CPU + CUDA kernel、`op/rmsnorm.*` | `kernels/{cpu,cuda}/rmsnorm_kernel.*`、`op/rmsnorm.*` | CPU 与 CUDA 结果一致（误差内） |
| 6 | Nsight 与优化 | 不改接口，优化 RMSNorm kernel + benchmark | 同上 | 优化前后耗时对比有记录 |
| 7 | 模型的量化 | 理解 int8 分组量化；实现/qtensor 权重加载 | `tools/export_llama.py`、`LayerParam` 量化分支 | 能读 q8 权重并正确反量化 |
| 8 | 向量化存取 | RMSNorm/Matmul 用 float4 访存 | `rmsnorm_kernel.cu` 等 | 测试通过且性能提升 |
| 9 | 显存管理 | CUDA 内存池、`Tensor::to_cpu/to_cuda` | `source/base/alloc_cu.cpp` | 显存复用与 CPU↔GPU 转换测试 |
| 10 | mmap 映射模型文件 | `model/raw_model_data.*`、配置读取 | `include/model/raw_model_data.h`、`source/model/` | 能读出 config 与权重指针 |
| 11 | 算子层创建与权重载入 | `model/model.cpp`、层组装、权重绑定 | `source/model/model.cpp`、`llama3.cpp` | 全部层创建完成，权重非空 |
| 12 | 算子后端选择 | `kernels_interface.*` 注册与分发 | `source/op/kernels/kernels_interface*` | 同一算子可切 CPU/CUDA 并测试 |
| 13 | 矩阵乘 CPU | Armadillo 实现 SGEMM/SGEMV + 测试 | `kernels/cpu/matmul_kernel.*` | 与 PyTorch/armadillo 结果一致 |
| 14 | 矩阵乘 CUDA | CUDA SGEMM/SGEMV + 量化版本 | `kernels/cuda/matmul_kernel.*` | CUDA 与 CPU 结果一致 |
| 15 | KV Cache 原理 | 理解 Attention 与 cache 推导，设计 cache 布局 | 第 15 课课件 | 能讲清 K/V 为何能复用 |
| 16 | KV Cache 与 QKV | cache 分配/拆分、QKV 写入 | `model` 中的 kKeyCache/kValueCache | cache 读写位置正确 |
| 17 | MLP / SwiGLU | CPU/CUDA swiglu kernel、`op/swiglu.*` | `kernels/*/swiglu_kernel.*`、`op/swiglu.*` | 单测通过 |
| 18 | 多头注意力 CUDA | MHA kernel、`op/mha.*` | `kernels/cuda/mha_kernel.*`、`op/mha.cpp` | 与朴素实现结果一致 |
| 19 | 其余算子 | RoPE、Add、Embedding、Softmax、Scale | `kernels/*/{rope,add,emb,softmax,scale}*`、对应 op | 各算子单测全过 |
| 20 | Llama3.2 支持 | BPE tokenizer（tiktoken/unicode）、Llama3 配置与模型 | `base/unicode*`、`base/tiktoken.h`、`model/llama3.*` | 文本编码→解码往返一致 |
| 21 | Demo 与整体流程 | Argmax sampler、generate 循环、`demo/main.cpp` | `sampler/argmax_sampler.*`、`demo/main.cpp` | 端到端生成文本 |
| 22 | Qwen3 支持 | `model/qwen3.*`、Qwen 的 RMSNorm/MHA 差异、聊天模板 | `model/qwen2.*`、`qwen3.*`、`demo/main_qwen3.cpp` | Qwen3 能对话 |
| 附 | 大模型优化综述 | 只读 slides，理解后续优化方向 | — | 能说出 3 种推理优化手段 |

## 拆分与合并建议

- **可合并**：第 3+4 课（层与张量强耦合，但建议仍按顺序写接口，编译放在一起验收）。
- **必须拆**：第 13-14 课（CPU / CUDA 两次）、第 20 课（Tokenizer 很长）、第 21 课（Demo 调试）。
- **只读**：第 0 课、第 6 课（性能分析，不动接口）、大模型优化综述。
- 每课预计 1～2 小时；M4 的课（13-19）每课可能 2～3 小时。

## 环境约束（贯穿全程）

- Ubuntu 24.04 / GCC 13.3 / CMake 3.28 / CUDA 13.0 / RTX 4070 Laptop 8GB（sm_89）
- **C++17 与 CUDA 17**：课件正文写的是 C++20，不要用 C++20 特性
- CUDA 13 移除了 `cub::Max`，归约用 `cuda::maximum<>`
- 不要写死 CUDA 架构，交给 CMake 自动探测
- 模型权重不要提交到仓库（`.gitignore` 里排除 `*.bin`、`models/`）
- Llama3 的 BPE 依赖 absl / re2 / nlohmann_json，到第 20 课再确认是否安装
