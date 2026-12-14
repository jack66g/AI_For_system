# 归档清理台账 · 2026-12

> 状态：现行登记表（归档件处置台账）
> 适用：仓内归档件（`docs/archive/**`、`docs/misc/**` 及此后新增归档）的删除与处置登记
> 权威来源：本文件；删除依据 2026-12-14 政策「以后不再归档，没用的归档件直接删，记录只进台账」与本件逐件核对
> 最后复核：2026-12-14
> 接续文档：[台账首页](../README.md)；[零丢失规则](../../standards/zero-loss-rules.md)（删除前置与哈希入册）；盘点底稿 `repo-archive.tsv`（验收目录存档，不进仓）

自 2026-12-14 起，归档不再冻结：没用的归档件直接删除，删除逐件记入本台账（路径、sha256 前 16 位、字节、删除理由、依据）；仍在用的归档件保留；归档件正文不回改。**以后归档件处置一律记此台账。**

本轮（2026-12-14）删除 6 件，合计 260,826 字节；删除前逐件核对为零引用或内容已被在用/保留件承载，重生成 `docs/archive/INDEX.md` 并同笔收紧 `tools/check_tree_debt_baseline.txt`。

| 日期 | 路径 | sha256（前 16 位） | 字节 | 删除理由 | 依据 |
| --- | --- | --- | --- | --- | --- |
| 2026-12-14 | `docs/archive/misc/archive/legacy-longterm/INDEX.md` | a5690423f883beb6 | 13919 | 旧嵌套结构残留副本，被保留件完整包含 | 前 147 行与保留件 `docs/archive/legacy-longterm/INDEX.md` 逐字相同，后者另多 2026-12-13 补记 12 行；在用引用 0（`import-path-map.tsv:87` 源路径指其上层扁平件） |
| 2026-12-14 | `docs/misc/README.md` | 0c599507b59da8e5 | 956 | 过渡层入口页已作废 | 作废状态已在 `import-path-map.tsv:61` 登记（「原件留在工作区」），导航行已并入 `docs/archive/README.md` 补记（K-4 节，原文在案）；在用引用 0 |
| 2026-12-14 | `docs/archive/architecture/ops-baseline-eval-2026-12-05.md` | 634489076d383747 | 19486 | 进仓时清理机号/行号的同名副本，内容被在用版完整承载 | 逐段 diff 对在用版 `docs/architecture/console/ops-baseline-eval-2026-12-05.md`（315 行）仅 5 处清理性差异：归档头注、路径改指归档位、宿主台账行号钉去除、机号改泛称；结论表与五项未实施建议同文，在用版信息为超集；在用入口页 `docs/architecture/README.md` 原有 1 条活链接指向本件，随本笔改指在用版（主任务书 3 处链接原指向不存在的 `docs/archive/architecture/console/` 路径，同笔改指在用版） |
| 2026-12-14 | `docs/archive/misc/archive/plans-closeout-2026-12-02/task-book-before-v1.51.md` | 1b500498c0493a4c | 214188 | git 化前的主任务书 v1.50 原件，已被修订链取代 | 归档总索引「被谁取代」栏定谳：主任务书 v1.51（R16 §7）；现行主任务书 v2.x 接续；内容引用 0（仅登记表与索引注记；工作区镜像 `docs/misc/archive/plans-closeout-2026-12-02/` 仍持一件 214324 字节、sha256 前 16 位 be679f80f270bc81 的原件，本仓副本与其不同版） |
| 2026-12-14 | `docs/misc/archive/w76-desktop-demo.md` | f6fc31257637ae7d | 11400 | W75/W76 Web demo 线已作废（R16b-5，桌面 2026-11 另起实现） | 现行桌面组件契约在 `docs/architecture/desktop/component-contract.md`；内容引用 0（仅 `tools/check_tree_debt_baseline.txt` 一行债务基线，随本笔收紧） |
| 2026-12-14 | `docs/misc/archive/agent-architecture-entry.md` | 63c1114575c1d97e | 877 | 纯指针页，无独立内容 | 五层速览 2026-10-31 并入系统总架构 §3.3（`docs/architecture/system/system-architecture.md:177` 合并来源注记在案）；其余 4 个链接全指向在用文件；在用引用 0（`tools/gen_archive_index.py` 失效注记键随本笔清理） |

## 保留备查

本轮同批核对的「待核」件中 14 件按零丢失优先保留（仓内唯一正本，不算没用）：`docs/archive/misc/archive/handoff-2026-11-29.md`（11-29 交接原件）、`docs/archive/misc/archive/kernel-interface-tables/05-kconfig.md` 与 `11-kernel-boot-parameters.md`（2026-08-13 冻结导表 13 份中仅 2 份进仓）、`docs/archive/misc/archive/legacy-longterm/reports/W77E-DESIGN.md`（W77E-IMPL 未进仓）、`docs/archive/misc/archive/refactor-chronicles/` 9 件逐字合并本（原件在禁入工作区）、`docs/misc/archive/kernel-interface-freeze.md`（冻结口径说明，与在仓导表同进退）。
