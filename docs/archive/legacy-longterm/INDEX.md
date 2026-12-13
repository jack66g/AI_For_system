# docs/ 文档索引（本机只读镜像）

> **2026-11-25 入口更新**：本目录供查历史和对照旧版。新会话从
> [现行工作区文档索引](../../../README.md) 与
> [现行接手说明](../../handoff.md) 开始，当前任务以
> [AIKernel 任务书](../../../plans/integrated-system/task-book.md) 为准。
> 入口链接已按镜像当前所在位置校正；下方路线图、账本和版本说明保留各自历史口径。

> 唯一写入口是 L1 `~/aikernel-longterm/`；本目录是只读镜像，禁止直接编辑；改完 L1 跑 `./sync-docs.sh`。

补充两条：

- 唯一写入口 **=** `⟨USER@HOST-1⟩:~/aikernel-longterm/`；`SYSTEM-ARCHITECTURE.md` 的去处在源码仓 `~/aikernel-repo-alpha11` 的 **git HEAD**（不是工作区文件）。
- 本目录下任何 `.md` 被本地修改，下一次 `./sync-docs.sh` 都会**覆盖回 L1 版本**；覆盖前脚本会在 `[2/5] 拉取前漂移预检` 把将被覆盖的文件连同两侧 md5 列出来，不会静默吞掉。**要保留的修改，请先落到 L1。**

---

## 目录结构

```
docs/
├── INDEX.md                  ← 本文件（唯一由本机维护的文档）
├── sync-docs.sh              ← 镜像刷新脚本（唯一允许改 docs/ 的程序）
├── BUGS.md                   ┐
├── ROADMAP.md                │
├── MASTER-PLAN.md            ├ 5 份账本（L1 正典镜像）
├── README.md                 │
├── FINAL-REPORT.md           ┘
├── SYSTEM-ARCHITECTURE.md    ← 架构总览（L1 git HEAD）
├── reports/*.md              ← 54 份波次报告（L1 正典镜像，只追加）
└── frozen/AIKernel_Docs/     ← 内核侧接口文档 13 份冻结快照（非本镜像同步范围，见文末）
```

## 权威性三档

| 档 | 含义 | 能不能改 |
|---|---|---|
| **正典** | L1 上的当前有效版本，冲突时以它为准 | 只能改 L1 |
| **历史证据** | 某波次的结论快照，只追加不修订 | 不修订（写新的，不回头改旧的） |
| **冻结快照** | 已下线输入源的存档副本 | 只读，永不更新 |

## 文件清单

| 文件 | 用途 | 权威性 | 更新方式 |
|---|---|---|---|
| `INDEX.md` | 本索引：说明本目录是什么、每个文件干什么、怎么更新 | 本机 | 手工编辑（本目录唯一手写文件） |
| `sync-docs.sh` | 从 L1 拉取全部镜像文件并逐文件 md5 对账 | 本机 | 手工编辑 |
| `README.md` | **文档入口**：按顺序读哪几份、当前状态摘要、新会话第一分钟、红线 | 正典 | `./sync-docs.sh`（上游在 L1 编辑） |
| `ROADMAP.md` | **唯一路线图**：理念→可执行约束 C1–C7、五条愿景主线、存量 40 条、波次 W79–W87、每波判据 | 正典 | `./sync-docs.sh`（上游在 L1 编辑） |
| `BUGS.md` | **缺陷/风险账本**：实时未结项与已闭合条目，派活前必读、收工后必更新 | 正典 | `./sync-docs.sh`（上游在 L1 编辑） |
| `MASTER-PLAN.md` | 长期总纲 v2.0；自 2026-10-30 起**退化为 W47–W78 执行记录**，前向计划已并入 `ROADMAP.md`，不再双轨维护 | 正典 | `./sync-docs.sh`（上游在 L1 编辑） |
| `FINAL-REPORT.md` | alpha.9.0 阶段性交付验收（历史基线，不随波次改） | 正典 | `./sync-docs.sh`（上游在 L1 编辑） |
| `SYSTEM-ARCHITECTURE.md` | **系统总架构导览**：分层、能力与权限走向、当前边界；开头声明"与代码/`tools.json` 冲突时以代码为准" | 正典 | `./sync-docs.sh`（取 `~/aikernel-repo-alpha11` 的 **git HEAD** 版本） |
| `reports/W62.md` | W62 人类式使用工程化：场景库、harness 与首轮缺陷清单 | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W63.md` | W63 内核审计 II：遥测启动期丢包、NETLINK_AI 生命周期、Runtime 资源释放 | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W64.md` | W64 沙箱成熟化：cgroup v2 限额、崩溃/残留回收、NET 隔离、产物导出与 10×3 并发 | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W65.md` | W65 Agent 侧真实缺陷修复（Ctrl-C / 工具结果 / 参数契约 / 白名单 / PSI / CLI / dumb 粘贴） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W66.md` | W66 记忆/SME 完整度与检索质量评测、修复 | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W68.md` | W68 系统逻辑收口审计报告（接口矩阵 / 死代码 / M3 失败 / 逻辑一致性） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W69.md` | W69 安全加固报告（P1 清零 / 沙箱 fail-closed / trace 口径） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W69B.md` | W69B 清理报告（死代码归档 / 文档同步 / L1 临时文件） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W70-workday.md` | W70 Workday 长会话报告（20 轮上下文/压缩/时延） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W71.md` | W71 子智能体隔离区加固：fresh procfs + 能力裁剪（B-012） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W72.md` | W72 长会话稳定性 / 沙箱编程 / 只读误伤修复 | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W74.md` | W74 报告 — 授权租约与意图保险丝 | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W74-ACCEPTANCE.md` | W74 主会话独立验收清单（草稿） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W74-ACCEPTANCE-RESULT.md` | W74 主会话独立验收结果（最终） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W74-W75-ROLLOUT.md` | W74/W75 验收后滚动计划（soak 期间准备） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W75.md` | W75 全知/全能清单 — 报告 | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W75-ACCEPTANCE.md` | W75 主会话独立验收清单（草稿） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W75-ACCEPTANCE-RESULT.md` | W75 主会话独立验收结果（最终，W76 后重跑） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W76.md` | W76 桌面能力面 v1 — 报告 | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W76-DESKTOP.md` | W76 桌面能力面 v1 | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W76-MATRIX-PATCH.md` | W76 → W75 矩阵补丁（供主会话合并，不直接改 W75 文件） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W76-ACCEPTANCE-RESULT.md` | W76 主会话独立验收结果（桌面能力面 v1） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W76B-DISPATCH.md` | W76b 派发词（桌面 demo 打包进 factory/ISO/systemd） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W76b.md` | W76b 桌面 demo 打包进 factory/ISO/systemd — 报告 | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W76b-ACCEPTANCE-RESULT.md` | W76b 主会话独立验收结果（factory/systemd 桌面打包） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W77.md` | W77 本地大脑与离线模式 — 报告 | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W77-DISPATCH.md` | W77 派发词（本地大脑/离线模式，W76 后执行） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W77-ACCEPTANCE.md` | W77 主会话独立验收清单（本地大脑/离线） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W77-ACCEPTANCE-RESULT.md` | W77 主会话独立验收结果（本地大脑/离线） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W77-QWEN-PREP-ACCEPTANCE.md` | W77 qwen2.5:1.5b 评测准备——主会话独立验收（soak-safe） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W77C-DESIGN.md` | W77c 控制台询问/决策协议（设计与验收） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W77C2B-ACCEPTANCE.md` | W77c-2b 验收报告：API 结构化澄清集成 | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W77D-DESIGN.md` | W77d 设计：本地模型生命周期（客户可替换、同能力、无特权差异） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W77D-DESIGN-ADDENDUM.md` | W77d 实现契约（2026-10-23 战略重塑版） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W77D-IMPL.md` | W77d 实现报告：云端优先 + 本地模型生命周期（2026-10-23） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W77E-DESIGN.md` | W77e 实现契约：询问意识 2.0（强烈地问，但不乱问） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W77E-IMPL.md` | W77e 实现报告：询问意识 2.0（2026-10-23） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W78A-SYSTEM-MINING.md` | W78 前置 · 系统全量只读深挖报告 | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W78-IMPL.md` | W78 实施报告（事件驱动 + 执行面升级 + 内核 P1 + 工程化） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W79-SCHED.md` | W79 棒 1-B：双调度台骨架（sched 通道） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W79-WORKSPACE.md` | W79 棒 1-A：持久工作区 v0 | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W80-KERNEL-SIDE.md` | W80 内核侧（2-A）实施报告 | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W80-BPF.md` | W80 棒 2-B：用户态 BPF loader + nfqueue 消费者 | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W80-RELEASE.md` | W80 棒 2-C 发布报告：AIKernel 0.1.0-alpha.14.0（内核 #61） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/W81-B105-B106.md` | W81：修 B-105 + B-106，重打 ISO（装机即带 bpf） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/ALPHA10-PREP.md` | alpha.10 soak-safe 出包准备 | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/ALPHA10-CHECKLIST.md` | alpha.10 出包/部署清单（W74–W77 + W76b） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/ALPHA10-RUNBOOK.md` | alpha.10 发布执行手册（soak 后按序执行） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/ALPHA10-LOCAL-FIRST-FINDING.md` | alpha.10 50 场景"本地优先"发现报告 | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/ALPHA10-REGRESSION-PREP-ACCEPTANCE.md` | alpha.10 50 场景/workday 运行器——主会话独立验收（准备阶段） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/ALPHA10-FINAL-STATUS.md` | alpha.10 当前发布状态 | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/ALPHA10-RELEASE.md` | alpha.10 交付清单与验证状态 | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/ALPHA11-RELEASE.md` | alpha.11.0 发布与门禁报告（W77c 澄清 + API v3） | 历史证据 | `./sync-docs.sh`（L1 只追加） |
| `reports/ALPHA12-RELEASE.md` | alpha.12.0 发布报告（W77d/e/f，2026-10-23） | 历史证据 | `./sync-docs.sh`（L1 只追加） |

> 报告命名有两种前缀：`W<n>` 是波次报告，`ALPHA<n>` 是出包/发布报告。同一波次既有 `W74.md`（正文）又有 `W74-ACCEPTANCE*.md`（主会话独立验收）是刻意分开的，不要合并。

---

## 怎么用

```bash
cd /c/Users/〈账号〉/Desktop/AIKernel_rescue/docs

./sync-docs.sh          # 刷新镜像：拉取 + 逐文件 md5 对账
echo $?                 # 0 = 全部一致；1 = 有文件不一致；2 = 连不上 L1 或取不到架构总览
```

脚本行为要点：

- **幂等**：可重复跑任意次；只增改，**不删除**本地任何文件。
- 五步流程：`[1/5]` 读 L1 md5 → `[2/5]` 拉取前漂移预检（列出将被覆盖的本地文件及两侧 md5）→ `[3/5]` 拉取 → `[4/5]` 拉取后逐文件 md5 对账 → `[5/5]` 结论。
- **判定以 `[4/5]` 为准**：拉完比 `L1 md5` 与 `本地 md5`，打印表格；有不一致（传输损坏等）就以**退出码 1** 结束并列出差异。
- 本地存在但 L1 已没有的文件只 **WARN**，不自动删（本仓库规则：文件只归档、不删除），需人工确认。
- `SYSTEM-ARCHITECTURE.md` 先写临时文件、校验非空且不是 `fatal:/error:` 才落到正式路径，避免半截文件污染镜像。
- 可覆盖环境变量：`AIK_SSH_KEY` / `AIK_L1_HOST` / `AIK_L1_ROOT` / `AIK_L1_REPO`。
- ssh/scp 一律带 `-o BatchMode=yes -o StrictHostKeyChecking=no`，不会交互卡住。

## 不要做什么

- ❌ 直接编辑本目录任何 `.md`（会被下次 sync 覆盖，且当场报不一致）。
- ❌ `git clone`/手工拷一份"自己的版本"进来——历史上正是这么散成 3 个版本的。
- ❌ 用 `docs/` 里的文件反推"当前进度"而不看 `ROADMAP.md` + `BUGS.md`；报告是历史证据，不是现状。
- ❌ 修改 `docs/frozen/`。

## frozen/ 的来历（不在同步范围）

`docs/frozen/AIKernel_Docs/` 是内核侧接口文档 13 份（系统调用 / sysfs / procfs / debugfs / 导出符号 / Kconfig / 模块参数 / netlink / BPF 辅助函数 / ioctl / 关键数据结构 / 启动参数 / 错误码索引），从已下线的 `linux-6.18.39/AIKernel_Docs/` 原样冻结而来，生成日期 2026-08-13。

它的输入源（alpha.12 内核快照树）已在本轮清理中删除，因此**只读、永不更新**，也不由 `sync-docs.sh` 拉取。需要新版本请从 alpha.14 活树的对应工具重新生成，不要改这里。

---

*本索引由 2026-11-01 文档收口建立。镜像内 60 个文件的 md5 与 L1 逐一对账一致，见 `work/cleanup-1101/REPORT-docs.md`。*
---

## 2026-12-13 补记（归档索引单只追加；以上清单原文一字未改）

本目录自本日起为冻结归档（R16-1）。本清单是 2026-11-01 建立、11-25 更新入口时的口径，归档后不再更新；全目录逐件总索引见[归档总索引](../INDEX.md)。对清单的核对补记如下（出处 R16 报告 §3，行号为评审时行号）：

- 报告清单未列 23 份（当时目录实有 77 份报告，清单列 54 份）：ALPHA11-REPO-BASELINE、B117-LSM-INJECT、B117-USERSPACE、ISO-SNAPSHOT-20261101、W69_round2_risk_table、W69_round2_section、W76-ACCEPTANCE、W77B2-GATE-HOTFIX、W77C1-ACCEPTANCE、W77C2A-ACCEPTANCE、W77F-RELEASE-CHECKLIST、W81-APPPROFILE、W81-CHAIN、W81-HITLOOP、W81-NETINTENT、W81-RANGE、W81-WSNET、W82-ADAPT、W82-APPCTL、W82-APPPOLICY、W82-DEVBIND、W82-WSBACKEND、W82B-V6。
- 未列顶层件：baseline-system-architecture.md（alpha.14.0 系统总架构快照）。
- 文末「镜像内 60 个文件」现为 84 份（顶层 7 + reports 77）。
- 第 21–32 行目录结构里 5 项不在本目录：SYSTEM-ARCHITECTURE.md、sync-docs.sh、harness/、archive/、frozen/AIKernel_Docs（13 份接口导表现由上级 kernel-interface-tables/ 承载）。
- 第 51 行对 MASTER-PLAN.md 的描述与实际文件不符：实际文件是「全 C 重构总计划 v0.1」草稿；「长期总纲 v2.0 / W47–W78 执行记录」是 archive/、attic/ 里同名件的标题。
