# 学习进度

> 每课结束必须更新本文件；每完成一个"可编译里程碑"也追加一条 checkpoint。
> 新对话开始时，我会先读这里，确认从哪继续。

- 远程仓库：<https://github.com/28Strokes/MyLLma>（PUBLIC）
- 分支模型：`main` 服务端分支保护 + 本地 pre-push 拦截 + 每课 `feat/lesson-NN-*` + squash merge + tag `lesson-NN`
- 课件 `docs/course-notes/` 与模型权重不入库

## 状态总表

图例：⬜ 未开始 / 🟨 进行中 / ✅ 已完成 / ⏭️ 跳过（只读）

| 课 | 主题 | 状态 | 完成日期 | 测试数 | 备注 |
|---|---|---|---|---|---|
| 0 | 绪论 | ⬜ | | | 只读 |
| 1 | 项目骨架与构建 | ✅ | 2026-12-10 | 2 | T2a–T2c 完成 |
| 2 | 内存与设备管理 | ⬜ | | | |
| 3 | 算子类设计 | ⬜ | | | 与第4课一起验收 |
| 4 | Tensor 设计与实现 | ⬜ | | | |
| 5 | RMSNorm 算子 | ⬜ | | | |
| 6 | Nsight 与优化 | ⬜ | | | 只读 + 优化记录 |
| 7 | 模型的量化 | ⬜ | | | |
| 8 | 向量化存取 | ⬜ | | | |
| 9 | 显存管理 | ⬜ | | | |
| 10 | mmap 映射模型文件 | ⬜ | | | |
| 11 | 算子层创建与权重载入 | ⬜ | | | |
| 12 | 算子后端选择 | ⬜ | | | |
| 13 | 矩阵乘 CPU | ⬜ | | | |
| 14 | 矩阵乘 CUDA | ⬜ | | | |
| 15 | KV Cache 原理 | ⬜ | | | |
| 16 | KV Cache 与 QKV | ⬜ | | | |
| 17 | MLP / SwiGLU | ⬜ | | | |
| 18 | 多头注意力 CUDA | ⬜ | | | |
| 19 | 其余算子 | ⬜ | | | |
| 20 | Llama3.2 支持 | ⬜ | | | 需确认 absl/re2/json |
| 21 | Demo 与整体流程 | ⬜ | | | |
| 22 | Qwen3 支持 | ⬜ | | | |
| 附 | 大模型优化综述 | ⬜ | | | 只读 |

**当前焦点**：第 2 课（内存与设备管理）
**最近一次全量回归**：2026-12-10 第1课完成：`test_llm` 2/2 通过

## 交接卡状态

| 课 | 交接卡 | 生成于 |
|---|---|---|
| 第1课 | ✅ `docs/lessons/第01课-项目骨架.md` | 2026-12-10（规划对话） |
| 第2课 | ✅ `docs/lessons/第02课-内存与设备管理.md` | 2026-12-10（第1课结束） |

## 每课日志

> 追加式，不要删除旧记录。格式：

```markdown
### 第 N 课 · YYYY-MM-DD
- 目标：
- 完成：
- 新增/修改文件：
- 构建：
- 测试：通过 X / 失败 Y（命令）
- 接口变更（同步到 CONVENTIONS 第8节）：
- 遗留问题 / 下次注意：
- 自评（1-5）：概念 __ / 代码 __ / 调试 __
```

### 第 0 课 · 规划（2026-12-10）
- 导出全部课件到 `docs/course-notes/`（24 份）
- 确认环境：CUDA 13.0、GCC 13.3、CMake 3.28、RTX 4070 sm_89，依赖齐全
- 建立跨对话交接机制：START_HERE / ROADMAP / PROGRESS / CONVENTIONS / lessons
- 用户目标修正：自己写代码，我负责讲解、review、编译测试（不代写）

### 第 1 课 · 2026-12-10（checkpoint: T2a）
- 目标：打通纯 C++ 的“源码 → test_llm → 跑测试”通路
- 完成：T1 目录结构；根 `CMakeLists.txt`（C++17、GTest/glog、`add_subdirectory(test)`）；`test/CMakeLists.txt`、`test_main.cpp`、`test_hello.cpp`
- 新增/修改文件：`CMakeLists.txt`、`test/CMakeLists.txt`、`test/test_main.cpp`、`test/test_hello.cpp`
- 构建：configure + build 成功（GCC 13.3.0，`-std=gnu++17`）
- 测试：通过 2 / 失败 0（`./build/test/test_llm`）
- 接口变更：无（`test_llm`、目录约定已在 CONVENTIONS 第 8 节）
- 遗留问题 / 下次注意：T2b（CUDA 语言 + `cmake/cuda.cmake` 架构探测）；T2c（Armadillo + SentencePiece 模块）；T6 验收
- 自评：待课程结束填写

### 第 1 课 · 2026-12-10（checkpoint: T2b）
- 目标：启用 CUDA 语言并自动探测编译架构
- 完成：根 `CMakeLists.txt` 在 `project()` 前兜底 nvcc、`include(cmake/cuda.cmake)`；`cmake/cuda.cmake` 用 `nvidia-smi` 探测算力（8.9 → 89）；C++/CUDA 标准均为 17
- 构建：clean configure 输出 `CMAKE_CUDA_ARCHITECTURES: 89`，CUDA 编译器 NVIDIA 13.0.88
- 测试：通过 2 / 失败 0（`./build/test/test_llm`）
- 验证：`-DCMAKE_CUDA_ARCHITECTURES=86` 能覆盖探测结果
- 接口变更：无
- 遗留问题 / 下次注意：T2c（Armadillo + SentencePiece 模块）；T6 验收
- 自评：待课程结束填写

### 第 1 课 · 2026-12-10（完成）
- 目标：项目骨架与构建系统
- 完成：T1 目录；T2a 纯 C++ 测试闭环；T2b CUDA 语言 + 架构探测；T2c Armadillo + SentencePiece；T6 构建/测试验收
- 新增/修改文件：`CMakeLists.txt`、`cmake/cuda.cmake`、`cmake/FindSentencePiece.cmake`、`test/CMakeLists.txt`、`test/test_main.cpp`、`test/test_hello.cpp`
- 构建：clean configure 输出 `CMAKE_CUDA_ARCHITECTURES: 89`、CUDA 编译器 13.0.88、GTest 1.14.0、Armadillo 12.6.7、SentencePiece 0.2.0
- 测试：通过 2 / 失败 0（`./build/test/test_llm`）
- 接口变更：`test_llm`、`myllama`、目录约定、C++17/CUDA17、`cmake/cuda.cmake`、依赖 target（已登记 CONVENTIONS 第 8 节）
- 遗留问题 / 下次注意：第 2 课创建 `libmyllama.so` 后开始需要 `LD_LIBRARY_PATH`；`.cu` 编译、separable compilation 留到后续课
- 自评（1-5）：概念 __ / 代码 __ / 调试 __（请用户填写）

### 第 1 课 · 2026-12-10（Git 入库）
- 目标：把第 1 课成果纳入版本控制，建立企业级 Git 流程
- 完成：`git init -b main`；bootstrap 提交；远程 `origin` 指向 GitHub；推送 `main` 与 `lesson-01`
- 新增/修改文件：`.gitignore`、`.gitattributes`、`.editorconfig`、`.clang-format`、`README.md`、`CHANGELOG.md`、`scripts/check.sh`、`.githooks/*`、`.github/*`、`docs/adr/TEMPLATE.md`
- 提交规范：Conventional Commits + 中文标题 + 中文要点正文（参考 StreamSight）
- 构建/测试：`bash scripts/check.sh` 通过，2/2
- 接口变更：无（新增 `scripts/check.sh` 与 Git 约定，已登记 CONVENTIONS）
- 遗留问题 / 下次注意：仓库可见性最终为 PUBLIC（经历 PUBLIC → PRIVATE → PUBLIC）；`docs/course-notes/` 保持不入库
- 自评：不适用（基础设施）

### 第 1 课 · 2026-12-10（仓库转私有）
- 目标：仓库由 PUBLIC 改为 PRIVATE，推送统一走 GitHub CLI 凭据
- 完成：`gh repo edit --visibility private`；确认 HTTPS credential helper 为 `gh auth git-credential`
- 变更：GitHub Free 私有仓库不支持服务端分支保护（403），新增 `.githooks/pre-push` 本地拦截直推 `main`
- 验证：钩子拦截测试；分支 → push → PR → squash merge 流程通过
- 遗留问题：clang-format 未安装，格式检查仍为跳过状态
- 自评：不适用（基础设施）

### 第 1 课 · 2026-12-10（仓库转回 PUBLIC）
- 目标：恢复 PUBLIC 与服务端分支保护
- 完成：`gh repo edit --visibility public`；重新应用 `main` 保护（必需 PR、禁止 force push / 删除、`enforce_admins`）
- 变更：本地 `pre-push` 直推拦截保留，作为快速失败；服务端仍会拒绝绕过
- 验证：保护 API 返回 `required_pr=0`、`enforce_admins=true`、`force_push=false`
- 遗留问题：clang-format 改用用户级安装，绕开 APT 依赖冲突
- 自评：不适用（基础设施）

### 第 1 课 · 2026-12-10（clang-format 生效）
- 目标：启用 pre-commit 格式门禁
- 完成：用户级 venv 安装 clang-format 18.1.8（绕开 APT 的 libllvm18 版本冻结冲突），软链到 `~/.local/bin/clang-format`
- 配置：`.clang-format` 增加 `AllowShortFunctionsOnASingleLine: None` 与 `AllowShortLambdasOnASingleLine: None`，保持 gtest 用例多行可读
- 验证：`clang-format --dry-run --Werror test/test_main.cpp test/test_hello.cpp` 通过
- 遗留问题：无
- 自评：不适用（基础设施）

### 第 1 课 · 2026-12-10（修正提交身份）
- 目标：消除 squash merge 自动追加的 `Co-authored-by` trailer
- 原因：本地 author 用旧式 noreply `28Strokes@users.noreply.github.com`，GitHub squash 时改写为规范 noreply `76995612+...`，两者不一致被当作共同作者
- 完成：仓库级 `user.email` 设为规范 noreply；新增 `.mailmap` 统一历史显示；AGENTS/CONVENTIONS 记录规则
- 验证：本次 PR squash 合并后检查提交正文不应再含 `Co-authored-by`
- 遗留问题：历史 #1–#4 的 trailer 保留（不改写受保护分支）
- 自评：不适用（基础设施）

### 第 1 课 · 2026-12-10（历史整理）
- 目标：把第 1 课的多条 bootstrap/基础设施提交压成一个提交
- 完成：`main` 重写为单个提交（含全部第 1 课内容），`lesson-01` tag 指向该提交
- 旧历史：保存在本地 `refs/backup/pre-squash`，可用 `git log refs/backup/pre-squash` 查看
- 规则调整：之后每课只保留一个提交，开发期 WIP 在收尾时 squash
- 验证：全量测试通过；服务端 `main` 保护已恢复
- 自评：不适用（基础设施）

## 风险与约定

- **接口漂移**：每课冻结的接口登记到 `CONVENTIONS.md` 第 8 节；下一课只读头文件，不重新设计。
- **回归门禁**：每课开始先跑历史测试；失败先修，再学新课。
- **对话中断**：以 PROGRESS 的最后一条 checkpoint 为准；不要依赖聊天记录。
- **Git 门禁**：`main` 只接受 PR；每课收尾必须 `scripts/check.sh` 全绿后 squash merge，并打 `lesson-NN` tag。
- **参考代码**：只在卡住时看 `/home/hyt/KuiperLLama`；不要提前引入后续课程的模块。
