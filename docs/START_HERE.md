# MyLLama 学习项目 · 从这里开始

在 `/home/hyt/MyLLama` 从零实现一个 CUDA 大模型推理框架，按飞书课程第 0～22 课的顺序推进。

- 课件（已导出为 Markdown）：`docs/course-notes/`
- 参考实现（课程的最终完成版，已适配本机 CUDA 13）：`/home/hyt/KuiperLLama`
- 参考实现只用于对照，**不要整段照抄**；先自己写，卡住再看。

## 四条原则

1. **你写代码，我当导师**：讲解、出题、review、编译、跑测试、定位 bug；不替你写实现（除非你明确要求示例）。
2. **进度存在仓库里，不存在聊天记录里**：每课结束更新 `docs/PROGRESS.md`；接口约定更新到 `docs/CONVENTIONS.md`。
3. **一课一对话**：每次新对话只推进一课；大课可以拆成 A/B 两次。
4. **一课一分支一 PR**：`main` 永远可构建、测试全绿；每课走短分支 + PR + tag。

## 新对话怎么开始

最稳妥的一句话（即使客户端不自动加载 `AGENTS.md` 也能生效）：

```
开始第 N 课，先读 AGENTS.md 和 docs/PROGRESS.md
```

如果客户端会自动加载项目根目录的 `AGENTS.md`，只发：

```
开始第 N 课
```

我会自动按下面的顺序读取：

1. `docs/START_HERE.md`（本文件）
2. `docs/PROGRESS.md`（上次做到哪、遗留问题）
3. `docs/CONVENTIONS.md`（环境、构建命令、已冻结接口）
4. `docs/lessons/第N课-*.md`（本课交接卡）
5. `docs/course-notes/第N课-*.md`（原始课件）
6. 必要的现有代码

如果你用的客户端没有自动读取，把这句话作为第一条消息即可：

> 开始第 N 课。先读 docs/START_HERE.md、docs/PROGRESS.md、docs/CONVENTIONS.md 和 docs/lessons/ 里第 N 课的交接卡，再读对应课件，然后按交接卡带我。

## 每个对话的固定流程

1. **回顾检查（3 分钟）**：我用 3 个小问题检查上一课是否真的掌握；不会就直接说不会。
2. **讲解**：用大白话讲本课概念，并指出它在最终框架里的位置（数据流、模块关系）。
3. **拆任务**：交接卡里把本课拆成 T1…Tn，每一步都能单独编译/测试。
4. **你写**：卡住时我先给提示；同一处卡两次以上才给最小示例。
5. **验收**：我 review 代码 → 编译 → 跑本课测试 → 跑历史回归测试。
6. **收尾交接**：更新 `PROGRESS.md`（完成项、测试数、遗留问题、自评）和 `CONVENTIONS.md`（新冻结的接口），并生成下一课交接卡。
7. **中途 checkpoint**：每完成一个可编译里程碑就更新一次 PROGRESS，防止对话中断丢进度。

## Git 工作流（每课固定动作）

远程仓库：<https://github.com/28Strokes/MyLLma>（PUBLIC，课件目录不入库）

> `main` 已开启服务端分支保护；本地 `pre-push` 还会再拦截一次直推，作为快速失败。

**开课**

```bash
git switch main
git pull
git switch -c feat/lesson-02-memory-allocator
```

**开发中**

```bash
# 可以多次 WIP 提交，作为本地 checkpoint
git add <files>
git commit   # 格式见下

# 收尾时压成一个提交（保留最终文件状态）
git reset --soft main
git commit -F -   # 正文用要点覆盖本课改动
```

**收尾**

```bash
bash scripts/check.sh          # 全量构建 + 测试
git push -u origin HEAD
gh pr create --fill            # 正文按 .github/pull_request_template.md 补充
# review 通过后：
gh pr merge --squash --delete-branch
git switch main && git pull
git tag -a lesson-02 -m "第2课：内存与设备管理"
git push origin lesson-02
```

**提交格式**（参考 StreamSight 仓库：Conventional Commits + 中文标题 + 中文要点正文）

```text
<type>(<scope>): <简洁中文标题>

- <变更点 1：具体模块/文件与核心机制>
- <变更点 2：关键实现细节或修复根因>
- <变更点 3：验证结果或核心指标>
```

- type：`feat` / `fix` / `test` / `docs` / `refactor` / `build` / `perf` / `chore`
- scope：`base` / `tensor` / `op` / `cuda` / `model` / `demo` / `build` / `repo` 等
- 每课最终只保留一个 commit；正文用要点覆盖本课改动

**本地钩子**（已配置 `core.hooksPath=.githooks`）

- `pre-commit`：空白检查、拒绝 >10MB 和权重文件、clang-format
- `pre-push`：拒绝直接 push `main`；跑 `scripts/check.sh`
- 紧急跳过：`SKIP_CHECKS=1 git push`（跳过测试）或 `ALLOW_MAIN_PUSH=1 git push`（允许直推 main）

## 目录说明

```
docs/
├── START_HERE.md      # 本文件：使用说明与开场协议
├── ROADMAP.md         # 全部课程路线图、依赖关系、每课产出
├── PROGRESS.md        # 当前进度、每课日志、遗留问题（最重要）
├── CONVENTIONS.md     # 环境、构建/测试命令、代码风格、接口契约
├── lessons/           # 每课交接卡（开课前读，结课时写下一次）
│   ├── TEMPLATE.md
│   ├── 第01课-项目骨架.md
│   └── 第02课-内存与设备管理.md
└── course-notes/      # 飞书课件导出的 Markdown（按课读，别一次读完）
```

## 当前状态

第 1 课已完成并入库（tag `lesson-01`）。下一课：第 2 课「内存与设备管理」，交接卡：`docs/lessons/第02课-内存与设备管理.md`。

> 说明：`docs/` 只放学习资料和进度，不是最终代码仓库的一部分；代码从 `/home/hyt/MyLLama` 根目录开始写。
> `docs/course-notes/` 是课程方版权资料，已加入 `.gitignore`，不推送到远程仓库。
