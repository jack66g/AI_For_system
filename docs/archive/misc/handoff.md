# AIKernel 接手说明

> 更新于 2026-11-30 夜（上海）。执行先看[任务书](../plans/integrated-system/task-book.md)和[最新台账](../ledger/README.md)。11-29 及更早的完整交接作为[历史原件](archive/handoff-2026-11-29.md)保留。

## 现在从哪继续

- ENG-03 的源码侧已收口。L1 主仓头为 `6a76619`：`third_party/`、`user/shared/include/`、`user/ai-runtime/`、`user/services/`、`user/input-method/`、`user/desktop/web-demo/`、`tests/ai-runtime/suite/`、`tools/` 就位；旧打版代次与 `w6i-tools` 退役入 `~/archive/repo-retired-2026-11-30/`（含 SHA256SUMS）。
- 17.13.2 双版介质从该提交构建，两版空盘验收均 `EDITION_BOOT_PASS`；制品与验收索引在 Windows `artifacts/17.13.2/`，原始证据在 `~/k10-evidence/eng03-1130/`。17.13.1 两份候选仍在 Windows `artifacts/17.13.1/`，作为回退与共享底座对照。
- Windows 根目录工位已归位：`_tui1_src`、`o2work`、`p3438`、`p35_repro`、`.p4748_stage`、`p35_src`、`p41-mirror`、`p52` 与两份根层旧脚本移入 `archive/2026-11-30-root-workstations/`，逐件 SHA-256 与恢复方法在该目录 README。当前 archive 索引为 `archive/MANIFEST-2026-11-30.sizes.tsv`。
- 文档已单源化：`source-tree-handbook.md` 与 `documentation-standard.md` 以源码仓 `docs/` 为正本，外层只留指针；根文档为 `README.md`、`BUILD.md`、`SECURITY.md` 三份。`work/` 的 35 项历史工位已冻结入 `archive/work-frozen-20261130/`，`work/` 只剩 `.o20a3/` 与 `142/`。
- Windows 源码镜像已快进到 `f6d2c65`（树 `e6d75a6`），制品在 `artifacts/17.13.2/` 并复算通过。

## 施工和机器

1. AI 运行时调度系统能力，用户授权、既有安全和审计边界照旧。C SME 是系统的长期记忆。桌面包括固定 AI 操作台和用户可新建的持久超级画布，**它只是同一个底座大脑的前端**：可卸载、可文字回退，装/卸桌面不换大脑。**现状缺口**：默认回环 Web 桌面在 B5 前仍自带模型调用。
2. 现行工具入口、工作约定和多路施工规则见[协作通则](../../work/refactor/.o20a3/AGENT-RULES.md)和任务书 §10–11。主会话负责最终门禁、OCC 主仓重编、证据和台账。图形专项沿既有 Codex 授权。
3. 141 仅只读，138 生产机和旧机按原红线保全。142 只在对应授权和备份后部署。串口、打版、QEMU 和 NBD 由主会话串行。真机操作前按当前台账核身份，凭据及用户资产留在原受控位置。
4. 每批完成写入具体任务行和当天台账。完成 ENG-03 双 ISO 验收后，把源码与制品同步 Windows，再核提交、Git 树、文件哈希和接手入口。
