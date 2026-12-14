# INDEX — AIKernel 工作区文档入口（2026-11-29 X11 鼠标手势与编辑键）

新会话先读 [交接提示词](../handoff.md)，然后按其中的顺序核对任务行、最新日志和现场。
任务状态、验收判据与 20 项已采纳决策只在 [任务书](../../plans/integrated-system/task-book.md) 认领。
当前快照为 L1 开发 `68a2ff3`、GitHub `76a922e`、17.12 候选 `51f02ea`。
候选首启口径、发布范围和 142 换装仍待决定。详细依据见 [DEV-LOG](../../ledger/history/development-log-through-2026-11-29.md) （七十六）至（一百二十三）。

桌面打磨已结项，见 [设计与验收](../../architecture/desktop/visual-desktop.md#22-桌面外观集中打磨结项)。按任务书 §5.5 继续。DSK-05 最新为 [X11 鼠标手势与编辑键](../../architecture/desktop/visual-desktop.md#28-x11-鼠标手势与编辑键)。

## 一、现行执行文档

| 文件 | 是什么 |
|---|---|
| [任务书](../../plans/integrated-system/task-book.md) | 五轴任务和 OPS，§8 存量去向，§9 路线与出厂，§10 门禁，§11 拍板 |
| [DEV-LOG](../../ledger/history/development-log-through-2026-11-29.md) | 时间线和施工证据索引。先读最新条目，历史材料按字段查阅 |
| [测试总纲](../../plans/integrated-system/acceptance-plan.md) | 四 Track 测试方法、退出标准与测试机分工 |
| [12-05 维护窗](../../plans/integrated-system/maintenance-2026-12-05.md) | LT-6 收官、只读归档、备份校验、v5 复测核对 |
| [证据保留策略](../../architecture/engineering/evidence-retention.md) | L1 空间、历史证据和候选制品的保留规则 |
| [子智能体通则](../../../work/refactor/.o20a3/AGENT-RULES.md) | 单独工树、文件集互斥、权限与六段式汇报 |
| [冻结 TASK-BOOK](../../../work/refactor/archive/frozen-tasks-1123/TASK-BOOK.md) | 历史任务册，§1.1 继续作为用户原始设计意图正典 |

## 二、仪表盘与专项（随波更新）

| 文件 | 是什么 |
|---|---|
| [完善度仪表盘](../../ledger/registers/console-completeness-baseline.md) | Track A 历史 v4 双锚 80.6%/76.4%。v5 按 DEC-20 的三层口径复测，Ubuntu 锚目标 ≥90% |
| archive/frozen-tasks-1123/待办总册.md | 已冻结（11-24）；未完成项已逐项并入任务书 §8 |
| archive/frozen-tasks-1123/OPTIMIZATIONS.md | 已冻结（11-24）；尾项已并入任务书 §8.2 |
| archive/LIVE-TEST-PLAN.md | LT 七期计划书（史料；11-20 J-1 拍板归档；LT-6 起并入测试总纲 Track C 执行） |
| [I 轨登记](../../ledger/registers/interface-integration.md) / [I10 指标](../../architecture/telemetry/decision-metrics.md) | 接口已实现、已接入、默认开启与真机证据分开，工作去向见 AIF-05 与 DEC-15 |
| [SENSE 脱敏](../../architecture/telemetry/sense-redaction.md) | 两侧 soft、内核权限与跨版本数据口径 |
| [多用户设计](../../architecture/console/multi-user-console.md) / [触点地图](multi-user-touchpoints-2026-11-22.md) | 设计册 §15–16 是 CON-11 现行实现和验收状态，触点地图留存 11-22 勘探 |
| [桌面可视化专项方案](../../architecture/desktop/visual-desktop.md) | 双桌面、持久工作区、可卸载组件、回滚和资源设计。11-26 指定 Codex 开工，其他 AI 只读 |
| [桌面一全局操作台](../../architecture/desktop/ai-operations-workspace.md) | DSK-09 工作台、跨会话和通知定位、系统采样及统一设置，记忆和可信配置的后续验收 |
| [语言与输入法](../../architecture/input/language-and-input-method.md) | 双语和输入法实施与终验边界，17.12 的 142 真机输入仍待验 |
| [include 拓扑](../../architecture/engineering/include-topology.md) | 棒 1–3 已落地，剩余功能去重和 ABI 核对归 ENG-12、ENG-04(i) |
| [142 CON-11 验收](../../../work/142/con11-142-acceptance.md) | 142 候选散件验收与回滚，17.12 整盘走 OPS-03 |

## 三、过程正典与编年史（冻结态）

- `docs/`：14 份 FULL 编年史（T/W/K 各轨全史，2026-11-09 文档波
  字节级合并产物）。
- `_doc_merge/`：2026-11-11 v2 全量合并波读档与重复族清单（hashes.txt）。
- `../../../work/refactor/_tui_design`：TUI 方案正典+`t2_drill` 锚点钻证。

## 四、archive/（只读）

- `../../../work/refactor/archive/设计册`：32 册已收口设计册与任务书（K0 真相表+K1-K11/
  COMPAT C1-C3/DATA-L1/AIPD M1-M2/S-TRACK/UX-O/ORCH/OPENCODE/
  T9-OCD/内核深化/SENSE 报告/NEXT-PLAN/SYSTEM-EVOLUTION-PLAN/
  TASK-BOOK v2/T9-LOG/LIVE-TEST-LOG 源卷/P1 安全五项）。
- `../../../work/refactor/archive/docs-merged-20261109`：11-09 合并波 95 件原件冻结。
- `../../../work/refactor/archive/staging`：棒级暂存目录+patch 脚本族（随棒新增，不计数）。
- `../../../work/refactor/archive/snapshots`：源码快照，永不删。
- `../../../work/refactor/archive/cleanup-1101`：11-01 清理波全套记录（含 *-l1 改前全文）。
- 救援根另有 archive/{backups,waves-20261109}（历史归档，未动）；
  refactor/ 下另有 progress-archive/（历史归档，未动）。

## 五、工作目录（phase-2 待清）

- `../../../work/refactor/parity`（38M）：T1 差分认证台架，差分 62/62 门禁在用——**保留**。
- `scripts/`：波次收口/提交辅助脚本族——**保留**。
- `c2_棒3/`、`c2a-local/`、`c3a/`、`e1_work/`、`l1a/`、`lanep/`：
  历史棒工树（成品已进仓），待 phase-2 统一登记归档。

## 六、仓内与 L1 侧

- L1 仓 `~/aikernel-repo-alpha11`：以提交读取 README、BUILD、SYSTEM-ARCHITECTURE、
  `docs/CONSOLE-STABILITY.md`、`build/FACTORY-PROVENANCE.md`。前三份已在 L1 主仓对齐，
  校验清单、登记册和无仓根 CHANGELOG 的情况见 ENG-10。宿主 `AI_For_system` 是独立只读
  镜像，远端与 L1 当前提交分别核对。
- 救援根 `docs/` 中的旧路线图、缺陷记录、架构镜像、报告和冻结接口是历史参考。
  L1 `~/aikernel-longterm` 的向量、证据及其镜像按原保留约束管理。

## 七、删除记录

2026-11-17 删 8 件（md5 双侧亲验全等纯重复×7+空文件×1）：详见
DEV-LOG 同日条目。原则：只删可证重复/空；其余归档。

2026-11-17 文档波第二笔：删 3 组 md5 双侧亲验纯重复副本（staging/
p1-safety-stick/P1-安全五项-设计册.md、_k66_stage/k66-data/K66-REPORT.md、
q17/_ref/k4_README.md；正典位各留一份）+清 7 处 __pycache__；改前全树
备份=救援根 archive/backups/refactor-md-pre-docwave-20261117.tar.gz
（259 册 md）；两路全量审计结论：活文档无一册可删。
