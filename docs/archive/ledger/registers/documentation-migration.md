# 文档迁移核验 · 2026-11-29

| 核对项 | 结果 |
| --- | --- |
| 分类 | 工作区和仓内均有 `architecture`、`ledger`、`plans`、`misc`。计划分控制台、GUI、控制台与 GUI 的整机联调。 |
| 工作区搬迁 | 127 份各有原路径、目标路径和 SHA-256。活动入口与历史来源分别入册。主任务书 v1.48，保留状态、判据和任务编号。 |
| 日期台账 | 2026-11-07 至 2026-11-29 共 23 个日文件。原卷 244 个顶级条目有连续的起止行对照，其中 1 条日期不明单列保留。 |
| 工作区写法 | [规范](../../documentation-standard.md)约定英文文件名、技术结构分类、日台账写法及计划界限。根目录索引、三个计划入口和交接已更新。 |
| 仓内迁移 | L1 提交 `0b15624`，23 份文档归类。更新树宪章、能力基线检查和相关引用。聚合 `make test` 8/0，内部 71/0，`make check` 9/0 加 OCC CHECK PASS。 |
| 引用核验 | 现行 50 份文档的 672 个本地链接路径全部到位，受管目录和文件名均只用 ASCII。 |
| 历史镜像 | 同步脚本只写 `docs/misc/archive/legacy-longterm/`。已刷新 4 处上游变化，再按 82 份文件 SHA-256 核对，差异为 0。 |
| 历史保全 | 冻结接口原文 13 份逐字节保留。旧报告、旧计划和编年史注明历史用途。关联脚本、录屏和盘上原始证据保留原址，通过档案索引查阅。 |

- [工作区迁移清单](../../misc/archive/migration-map.tsv)登记迁移当时的字节哈希。随后刷新的归档镜像见上表。
- [源码仓路径对照](../../misc/archive/repository-path-map.tsv)登记 23 份文件的仓内去向。
- [工作区文档盘点](../../misc/archive/workspace-catalog.tsv)登记受管文档以及随台架、历史归档保留的输入资料。
- [原卷日期对照](../history/development-log-date-map.tsv)和[历史原卷](../history/development-log-through-2026-11-29.md)可交叉核对段落归日。
- [迁移前备份](../../../archive/backups/documentation-before-reorganization-2026-11-29.zip)已做 ZIP 完整性与逐件 SHA-256 核对。
- L1 原始核验位于 `~/k10-evidence/docs-reorg-1129-Z9PM4N/`。源码 commit、门禁日志和证据与工作区台账分开保存。既有 ENG-10 的其它清单欠项依任务书继续。

已保留工作区旧索引、旧交接和旧总台账的简短英文入口。现行起点为[文档首页](../../README.md)。

## 2026-11-30 · 整个工作区盘点与活文档核对

| 范围 | 本轮结果 |
| --- | --- |
| 工作区范围 | Windows 根目录和所有一级目录均扫描，含隐藏目录和工位。排除 Git 内部元数据，目录链接无跨根跟随。706 份 `.md`、`.rst`、`.adoc`、`.pdf`、`.docx` 候选记录相对路径、当前类别、类型、大小与 SHA-256。 |
| 候选分布 | 173 份位于工作区 `docs/`，70 份在源码镜像含 3 份未跟踪资料，345 份在工位，115 份在顶层历史档案，其余 3 份是根导航、工具说明和工具自带计划。位置分类用于分发内容复核。 |
| 活文档 | 宿主入门导航、四类入口、现行交接、三类计划、写作规范及 24 个日账重新串联。最终核对 54 份活文档的 577 个本地目标及其中 25 个标题链接，均无失效。3 个旧 GUI 协议路径已纠正。 |
| 旧文件处置 | 11-29 交接按原字节归档，SHA-256 为 `b09fb5653cf284a0ae53c99e770ede7ad0cd324151fed933cb52b6b52803e077`。现行交接重新核对版本、源树、证据和未验项。 |
| L1 与 Windows 镜像 | 仓内活文档与仓根入口 27 份，93 个本地目标。纠正 4 个搬迁后的内核链接并补写发布与状态规则。纯文档提交 `a529724` 通过 `make check`，已快进宿主，树 `81e8a86c8e0cdcc90217dbee553ab757ac057b22`。 |
| 未决 | 逐份核查工位资料、历史持有者、链接处置与兼容期。L1 已暂存的 17.13.2 修改与文档提交分开，源码搬迁和 ISO 验收按 ENG-03 继续。 2026-12-13 去向注记（R13-6）：本行未决项归工程治理 GOV-04（文档合并清理）办理；attic/ 内容索引缺失一项已在归档定位表 2026-12-13 补记注明，工位资料复核的现行记录见治理任务书；本册归档后不再更新。 |

- [文档候选清单](workspace-document-inventory.tsv)
- [11-29 交接原件](../../misc/archive/handoff-2026-11-29.md)与[现行接手说明](../../misc/handoff.md)
- [文档工作计划](../../plans/integrated-system/documentation-maintenance-plan.md)与[双端工程文件树整改（已归档）](../../misc/archive/plans-closeout-2026-12-02/docs/plans/integrated-system/source-tree-cleanup-draft.md)

## 2026-11-30 · 源码终态、工位归档与活文档校正

| 范围 | 本轮结果 |
| --- | --- |
| 源码仓 | L1 `7e7dbba`+`a070a58`、`2c3d535`+`59f0312`、`52b3269`、`6a76619` 完成第三方/共享头、OCC/运行时/事件流、服务/输入法/测试/Web 与旧打版代次归位；`agent/ai/` 空目录移除。 |
| 仓内活文档 | 12 份架构文档的模块路径按终态校正；`source-tree-handbook.md` 重写为最终目录与迁移对照；`BUILD.md`、`README.md`、`SECURITY.md` 同步打包入口。历史台账、原卷与 `misc/archive/` 保留当时口径。 |
| 宿主活文档 | 任务书升 v1.49，更新 §0、ENG-03、OPS-03 接续与 §10 门禁；接手说明按 17.13.2 重写；`AGENT-RULES.md` 的唯一任务入口改到 `docs/plans/integrated-system/task-book.md`。 |
| 工位归档 | 根目录 140 个文件、12.7 MB 移入 `archive/2026-11-30-root-workstations/`，含逐件 SHA-256、大小与恢复方法；`archive/MANIFEST-2026-11-30.sizes.tsv` 成为当前内容索引，旧 `MANIFEST.txt` 保留为历史流水。 |
| 文档清单复核 | 706 份候选的路径、大小与 SHA-256 与磁盘一致；`docs/` 内 0 组字节重复；55 份活文档 586 个本地目标 0 失效。`workspace-catalog.tsv` 的 12 条过期哈希与 6 份漏登、`repository-path-map.tsv` 缺表头、`migration-map.tsv` 哈希漂移待下轮重生成。 |
| 待核 | 345 份工位资料中仍有历史证据与副本混放；`attic` 46 份独有件、`archive` 6 个顶层项需补逐件清单；`work/142` 串口日志仍在写入，保持原位。 2026-12-13 去向注记（R13-6）：本行待核项归工程治理 GOV-04 办理；工位资料复核、attic/archive 逐件清单补登与 work/142 处置的现行记录见治理任务书与归档定位表 2026-12-13 补记；本册归档后不再更新。 |
- `migration-map.tsv` 的 SHA-256 是迁移当时口径；迁移后仍被编辑的 9 条与现物不同，属预期，查询现物请重新计算。
- 2026-11-30 收口：活文档 390 个本地链接 0 失效；`workspace-catalog.tsv` 重算并补 6 份漏登至 621 行；`repository-path-map.tsv` 补表头；`migration-map.tsv` 增加“哈希为迁移时口径”说明；顶层清单 1,894 条全绿。

## 2026-11-30 · 工位冻结与文档单源化

| 范围 | 本轮结果 |
| --- | --- |
| 工位冻结 | `work/` 内 35 项（13 个工位目录、2 份 K2b 脚本、`work/refactor/` 除 `.o20a3/` 外的 20 项）同盘移入 `archive/work-frozen-20261130/`，保留原相对路径。 |
| 规模核对 | 移动前 2,077 个文件、336 个目录、302,113,110 逻辑字节（`du -sk` 299,945 KB）；移动后 2,077 个文件、302,113,110 字节（`du -sk` 300,329 KB，含包内新目录与 3 份元数据）。35 项逐项文件数与字节数前后一致。 |
| 清单与哈希 | 包根 `MANIFEST.tsv` 2,077 行（字节数 + 包内相对路径）、`SHA256SUMS` 2,077 行，`sha256sum -c --status` 复算通过；`README.md` 记旧→新路径映射、用途、恢复方法和相对链接语义说明。 |
| `work/` 余项 | 只剩 `work/refactor/.o20a3/`（在用工作台）与 `work/142/`（设备证据，日志仍在写入），均未触碰。 |
| 文档单源化 | 外层 `docs/architecture/engineering/source-tree-handbook.md` 与 `docs/documentation-standard.md` 改为简短指针页，指向 `AI_For_system/docs/` 内对应正本；源仓文件未改动。外层保留宿主补充（日账路径、计划分区、归档命名）和四类目录链接。 |
| 活文档口径 | 现行基线统一为 17.15.0（17.13.2 作回退候选；2026-12-02 更新）；`source-tree-handbook` 与 `documentation-standard` 的旧版正文退役；旧模块路径在 `interface-integration.md`、`source-tree-cleanup-draft.md` 加 11-30 路径注记，历史表格不改写。 |
| 索引 | [归档定位](../../misc/archive/archive-register.md)新增工位冻结包条目并改指新位置；工作区根 `README.md` 与 `WORKSPACE-LAYOUT.md` 接入新入口。 |

- 新增根页[工作区布局](../../../WORKSPACE-LAYOUT.md)：两层结构、可构建位置（仅 L1）、四类文档入口、`work/` 与 `archive/` 的边界。
- 两份指针页改写后的字节与哈希，以及 `work/` 归档后的路径，已在下节重算入册。
- 历史台账、历史原卷和 `docs/misc/archive/` 内的原路径引用保持原口径，未批量改写。

## 2026-11-30 · 文档清单重算（收尾）

| 范围 | 本轮结果 |
| --- | --- |
| 目录清单 | `workspace-catalog.tsv` 由 621 行增至 640 行。原 621 条全部存在，逐条重算 SHA-256；`work/` 下 251 条改指 `archive/work-frozen-20261130/<原路径>`，状态统一为 `archive-in-place`（其中 3 条原为 `navigation` 的导航存根一并降为归档件）。追加 19 条。 |
| 候选清单 | `workspace-document-inventory.tsv` 由 706 行增至 710 行。原 706 条中 687 条存在并重算字节与 SHA-256，同 251 条改到归档新位置；其余 19 条镜像旧路径按下行回写。追加 4 条。 |
| 口径 | 迁移行保留原分类 `work-material-review`，使“345 份工位资料”的复核计数仍可追溯；`archive/` 下新增两页记 `archive-material`，根页记 `workspace-navigation`。目录清单按路径字节序排序，候选清单按 casefold 排序；两份均无重复路径，列结构不变。 |
| 数值变动 | 与 11-30 快照相比，目录清单 11 条、候选清单 46 条字节或哈希不同，来源为镜像 02:47 同步与本轮文档改写；已全部按现物重算。 |
| 追加项 | 目录清单：根 `README.md`、`WORKSPACE-LAYOUT.md`、两份新归档 README、`.o20a3` 源码快照内 14 份第三方文档与本轮新增手册副本。候选清单：`WORKSPACE-LAYOUT.md`、两份新归档 README、`work/refactor/.o20a3/agent-main/source-tree-handbook.md`。 |
| 镜像旧路径 | 候选清单原 19 条指向源码镜像旧路径的条目已按主会话逐条核对的新位置回写：17 条改到现位置（15 条哈希不变、沿用原 bytes/sha；`tests/usage/README.md` 与 `cloud/tls_gateway/README.md` 按现物重算），2 份 W48 说明标 `retired:`；源仓根 `SYSTEM-ARCHITECTURE.md` 删除后同样标 `retired: repo history`。未删行，缺失路径归零。 |

- `work/refactor/.o20a3/docs-reorg-1129/` 下 4 个一次性重组脚本（`catalog_workspace.py`、`check_private.py`、`finish_workspace.py`、`migrate_workspace.py`）仍硬编码旧 `work/refactor/*` 路径，已执行完毕、不再重跑；重跑前需按新归档位置改路径。`polish_workspace.py` 仅在替换串里保留旧路径字样。
- 候选清单的镜像旧路径已映射到现位置：`agent/ai/third_party/…` → `third_party/…`、`desktop/README.md` → `user/desktop/web-demo/README.md`、`agent/ai/tests/usage/README.md` → `tests/ai-runtime/suite/usage/README.md`、`agent/ai/cloud/tls_gateway/README.md` → `user/ai-runtime/cloud/tls_gateway/README.md`。两份 W48 说明（`CHANGELOG-W48B.md`、`README-dead-code-w48.md`）标记为已退役入 L1 档案；根 `SYSTEM-ARCHITECTURE.md` 标 `retired: repo history (removed 2026-11-30)`：`current_location` 记为 `retired: L1 ~/archive/repo-retired-2026-11-30/<name>`，扫描时的 bytes/sha 保留为历史值，`workspace_path` 沿用扫描路径。



