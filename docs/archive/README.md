# 文档档案

这些档案记录当时的方案、证据或机器状态。阅读时先看原日期和版本。新任务从[主任务书](../tasks/integrated-system/task-book.md)进入。

| 档案 | 内容 |
| --- | --- |
| [旧长期镜像](legacy-longterm/) | 早期航线、缺陷、阶段报告、波次证据和旧架构快照。镜像刷新只写这个目录。 |
| [冻结内核接口](misc/archive/kernel-interface-tables/) | 2026-08-13 导出表，十三份英文路径，内容按原字节留存。 |
| [早期重构编年史](misc/archive/refactor-chronicles/) | W、T、K 各轨的合并记录。查阅原证据对应版本。 |
| [11-29 交接原件](misc/archive/handoff-2026-11-29.md) | 逐字节保留。文中的相对路径以原 `docs/misc/` 位置为参照；现行交接以[主任务书状态行](../tasks/integrated-system/task-book.md)与任务状态表为准。 |
| [前一版工作区索引](misc/archive/workspace-index-2026-11-29.md) | 迁移前目录与归档盘点。 |
| [早期多用户触点图](misc/archive/multi-user-touchpoints-2026-11-22.md) | 首轮勘探。现行实现从[控制台架构](../designs/console/multi-user-console.md)读取。 |
| [维护窗旧版](misc/archive/maintenance-window-2026-12-05-revisions.md) | 归档历史排程和旧装机方案。当前按[维护计划](plans/integrated-system/maintenance-2026-12-05.md)执行。 |
| [2026-12-02 计划收口归档](misc/archive/plans-closeout-2026-12-02/) | 已完成计划与合并前备份：工程文件树整改计划、polish-2026-11-30、12-01 台账合并前原件、task-book v1.50 原件；含 `MANIFEST.sha256`（4 件）与恢复方法。 |
| [主开发历史原卷](ledger/history/development-log-through-2026-11-29.md) | 保留段号和行号，便于追溯已发出的引用。 |
| [迁移路径及校验表](misc/archive/migration-map.tsv) | 整理时的旧路径、新路径、原件及写入哈希。新变更按日期台账记录。 |

历史报告保留原题、内容和原路径写法。归档件处置以[清理台账](../ledger/registers/archive-cleanup-2026-12.md)登记为准，不再要求保留归档副本；外置证据与已封存工树档案的定位见[归档定位](archive-register.md)。

## 刷新旧镜像

旧镜像刷新脚本已随根目录文档整理删除，旧镜像不再刷新。现行计划、每日台账和技术文档由各自作者入口维护。
## 2026-12-13 补记（归档索引单只追加；以上正文一字未改）

本页自本日起由归档索引单（GOV-04 单 F）担任唯一写者（§20 总则 4）。2026-12-14 政策更新：归档不再冻结——没用的归档件直接删、删除记清理台账；仍在用的保留；以上正文的每行历史口径保留原文，不回改。

### 归档总索引

- 归档总索引：[INDEX.md](INDEX.md)（生成器 `tools/gen_archive_index.py` 产出；列路径、字节、sha256、是什么、被谁取代、被谁引用；`--check` 对树重跑，与本文件逐字节相同才过）。
- 页首自述补充（2026-12-14 更新）：本目录与 `ledger/history/` 不再按冻结归档管理——没用的归档件直接删、删除记清理台账，仍在用的保留。档案里以「现行」自述的句子（如 legacy-longterm 的 README、ROADMAP、BUGS）按 R16-1 在总索引里写明为归档当时的说法，档案正文不改。
- 来源分层导航（各为一行，链到对应目录）：[legacy-longterm/](legacy-longterm/)（11-05 冻结镜像）· [refactor-chronicles/](misc/archive/refactor-chronicles/)（波次报告逐字合并本）· [kernel-interface-tables/](misc/archive/kernel-interface-tables/)（2026-08-13 内核接口冻结导表）· [../ledger/history/](ledger/history/)（历史原卷，冻结件原位不动）· [misc/](misc/)（工作区 misc/ 顶层的散件，含 [handoff.md](misc/handoff.md)，随第二批进仓）· [plans/](plans/)（冻结交接单）· [ledger/registers/](ledger/registers/)（两份登记的归档落位，见下）· 其余按来源层（architecture/、design/ 等）。

### 原先各级索引未列的件（R16 §3 补注）

- [repository-path-map.tsv](misc/archive/repository-path-map.tsv)：源码仓文档路径对照表（23 行）。此前各级索引都没提它，特此补注。
- [workspace-catalog.tsv](misc/archive/workspace-catalog.tsv)：全工作区受管文档盘点快照（641 行）。此前只在归档定位（archive-register.md）出现过；活表已挪登记表区（R16-2，见下），本目录这份为注明截止日期的快照，原件字节未动。
- `ledger/history/` 另两份：[日期对照表](ledger/history/development-log-date-map.tsv)与[无日期条目](ledger/history/undated-records.md)此前未在本页旧表列出（旧表只列原卷一份）；另有控制台完善度仪表盘快照挪登记表区（merge-map 67 行，引用改指由台账单落笔）。
- 两份登记的归档落位（R13-6）：[文档迁移核验](ledger/registers/documentation-migration.md)与[I 轨登记册](ledger/registers/interface-integration.md)移入本目录 `ledger/registers/`；I-1 至 I-14 裁决表仍是 AIF-05(f) 的输入（从归档取）。

### 自 docs/misc/README.md 并入的导航行（K-4 拆散；单 A 补注稿 (b)）

- 接手现场：主任务书状态行与任务表；历史交接见 [archive/misc/handoff.md](misc/handoff.md)（第二批进仓）。
- 协作与智能体通则：正本只在本地备份里，未进仓（K-7；不迁、不打开备份区；工程化收尾前由验收负责人先读一遍再定是否立进仓正本）。
- 档案导航：本页即档案导航正身——旧路线图、旧发布报告、冻结接口和原工作区目录（描述句并入本节，本页正文表保留各行原文）。
- 文档迁移核验：[文档迁移核验](ledger/registers/documentation-migration.md) · 路径、原卷分日和本次验证（其记录的归档位现指 docs/archive/；登记表本身已随归档移入本目录 ledger/registers/）。

仓内旧 docs/misc/README.md 的九行归档链接表（ARCHITECTURE→agent-architecture-entry.md、CAPABILITY-GAPS→w75-capability-gaps.md、OBSERVABILITY-MATRIX→w75-observability-matrix.md、W74-LEASE→w74-lease-design.md、W76-DESKTOP→w76-desktop-demo.md、W76-MATRIX-PATCH→w76-matrix-patch.md、W77-OFFLINE→w77-offline-design.md、AIKERNEL-DOCS-FREEZE→kernel-interface-freeze.md、CLEANUP-AUDIT→source-cleanup-audit.md）已由归档总索引逐件承载，此处不重列表格。其中 `agent-architecture-entry.md`、`w76-desktop-demo.md` 两件已删除，去处见清理台账 `docs/ledger/registers/archive-cleanup-2026-12.md`。

### docs/README.md 归档行改链接（单 A 补注稿 (c)；由本单成品承载）

docs/README.md 的归档说明句随本批落树整句替换为：「原 L1 长期镜像的旧波次、旧路线图与冻结材料统一从档案入口（docs/archive/README.md）进入。」（替换成品随本单交付 tree/docs/README.md，替换后的句子带指向 archive/README.md 的链接；同表「归档」行入口格是否同步改链接，由验收负责人落树时定，见交付报告要裁决事项。）

### workspace-catalog 挪位说明（R16-2）

在用的目录活表挪至 [docs/ledger/registers/workspace-catalog.tsv](../ledger/registers/workspace-catalog.tsv)（清过机器路径的进仓版，随对账更新；带路径完整版只留本地、不进仓）。本目录的 workspace-catalog.tsv 是注明截止日期的快照（原件字节未动）。此后活的工作区清单由治理的工具出（留在本地、不进 git）。
