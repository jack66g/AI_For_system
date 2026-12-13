# 技术结构

架构与契约的唯一在用入口。文字控制台与各图形前端共用同一个 OCC 大脑（见[系统总架构](system/system-architecture.md) §2 注）；标注「设计稿」的文档描述未实现的目标形态，标注「历史设计」「已归档」的不再维护。

| 技术结构 | 当前入口 |
| --- | --- |
| 系统与内核 | [系统总架构](system/system-architecture.md)、[内核模块接口](../../kernel/framework/ARCHITECTURE.md)、[内核变更](../../kernel/framework/CHANGELOG.md) |
| AI 运行时 | [能力矩阵](ai-runtime/capability-matrix.md)、[OCC 能力基线](ai-runtime/occ-capability-baseline.md)、[OCC 桌面服务协议 v0](ai-runtime/occ-protocol-v0.md)、[出厂基线评估备忘（已归档，2026-12-05）](../archive/architecture/ops-baseline-eval-2026-12-05.md) |
| act/租约写面 | [act/租约写面规格（设计稿，未实现）](../designs/ai-runtime/act-lease-write-surface.md) |
| 控制台 | [控制台入口](console/console-entry.md)、[装机与启动现状](console/install-boot-flow.md)、[控制台稳定性](console/console-stability.md)、[审计账本与按用户存储](console/audit-and-per-user-store.md)、[两阶段登录与多用户（历史设计）](../designs/console/multi-user-console.md) |
| GUI 桌面 | [画布协议 v0](desktop/canvas-protocol-v0.md)、[组件与卸载契约](desktop/component-contract.md)、[壁纸资产](../../user/desktop/native/wallpapers/ASSETS.md)、[固定专业 AI 桌面（设计稿）](../designs/desktop/ai-operations-workspace.md)、[整张画布与图形应用（设计稿）](../designs/desktop/visual-desktop.md)、[GUI 里程碑](../plans/gui/README.md) |
| 输入 | [语言与输入法契约](input/language-and-input-method.md) |
| 记忆 | [记忆层上游基线](memory/upstream-baseline.md)、[C SME 源码](../../user/sme/) |
| 遥测 | [轨迹协议](telemetry/trace-schema.md)、[SENSE 脱敏契约](telemetry/sense-redaction.md)、[决策指标（设计稿）](../designs/telemetry/decision-metrics.md) |
| 规范 | [树宪章](../standards/tree-charter.md)、[源码树手册](../standards/source-tree-handbook.md)、[证据留存规则](../standards/evidence-retention.md) |
| 构建与出厂 | [复现构建](../build/build-reproducibility.md)、[出厂树盘点](../build/factory-tree-components.md)、[出厂配方](../build/FACTORY-PROVENANCE.md)、[第三方锁](../build/THIRD-PARTY-LOCKS.md) |
| 归档（architecture 来源层） | [include 拓扑侦察稿（已归档，2026-11）](../archive/architecture/include-topology.md)、[W68 能力矩阵快照（已归档）](../archive/architecture/capability-matrix-w68-snapshot.md)、[装机与启动 v5 快照（已归档）](../archive/architecture/install-boot-flow-v5-snapshot.md)、[控制台稳定性过程记录（已归档）](../archive/architecture/console-stability-process-notes.md) |

[安全入口](../../SECURITY.md) 和 [构建步骤](../../BUILD.md) 位于仓根。代码旁的说明和第三方原文跟随模块。

源码仓的文档入口为 [docs/README.md](../README.md)，架构、构建、协议和发布说明按各自提交阅读；验收时间线见[每日台账](../ledger/README.md)（记录可核验的日期、提交、制品与实验环境；历史报告中的结论适用于报告所载版本）；冻结接口原件见[冻结接口原件（已归档）](../misc/archive/kernel-interface-freeze.md)。

- [源码树手册（规范）](../standards/source-tree-handbook.md)
