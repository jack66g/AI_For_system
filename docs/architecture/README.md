# 技术结构

| 技术结构 | 文档 |
| --- | --- |
| 系统总览与**多前端入口（同一 OCC 大脑）** | [系统与桌面结构](system/system-overview.md)、[仓内系统架构](../../AIKernel/docs/architecture/system/system-architecture.md) |
| 内核与内核接口 | [源码仓的内核目录](../../AIKernel/kernel/)、[冻结接口原件](../misc/archive/kernel-interface-tables/) |
| OCC 与 AI 运行时 | [OCC 协议（提案；B5/B7 已实装切片见文内）](../../AIKernel/docs/architecture/ai-runtime/occ-protocol-v0.md)、[AI 能力表（W68 历史快照）](../../AIKernel/docs/architecture/ai-runtime/capability-matrix.md)、[OCC 能力基线（现行：0/91 带类型、65/91 结构化、6/237 可达）](../../AIKernel/docs/architecture/ai-runtime/occ-capability-baseline.md) |
| C SME 长期记忆 | [上游及移植基线](../../AIKernel/docs/architecture/memory/upstream-baseline.md)、[C SME 源码](../../AIKernel/user/sme/) |
| 出厂与制品 | [出厂树组件](../../AIKernel/docs/architecture/factory/factory-tree-components.md)、[仓内构建与双版制品说明](../../AIKernel/BUILD.md) |
| 文字控制台与多用户 | [两阶段登录、席位和多用户设计（历史设计；现状见仓内 console-stability 与 B7 台账）](console/multi-user-console.md) |
| 固定专业 AI 桌面 | [会话、任务、按需成果、统一设置与通知](desktop/ai-operations-workspace.md) |
| 超级画布与图形应用 | [整张画布、底栏、版本及 X11 设计与证据](desktop/visual-desktop.md)、[GUI 里程碑](../plans/gui/README.md)、[组件与卸载契约](../../AIKernel/docs/architecture/desktop/component-contract.md) |
| 文字和 GUI 输入 | [语言与输入法](input/language-and-input-method.md) |
| 可观测性和脱敏 | [I10 指标](telemetry/decision-metrics.md)、[SENSE 脱敏](telemetry/sense-redaction.md) |
| 工程结构和证据 | [include 拓扑](engineering/include-topology.md)、[证据保留](engineering/evidence-retention.md) |
| 系统与内核 | [系统总架构](system/system-architecture.md)、[内核模块接口](../../kernel/framework/ARCHITECTURE.md)、[内核变更](../../kernel/framework/CHANGELOG.md) |
| AI 运行时 | [能力矩阵](ai-runtime/capability-matrix.md)、[OCC 基线](ai-runtime/occ-capability-baseline.md)、[OCC 桌面协议提案](ai-runtime/occ-protocol-v0.md)、[act/租约写面规格（设计稿，未实现）](ai-runtime/act-lease-write-surface.md) |
| 控制台 | [控制台稳定性](console/console-stability.md)、[控制台入口](console/console-entry.md)、[装机与启动现状](console/install-boot-flow.md)、[审计账本与按用户存储](console/audit-and-per-user-store.md) |
| GUI 桌面 | [画布协议提案](desktop/canvas-protocol-v0.md)、[组件与卸载契约提案](desktop/component-contract.md)、[壁纸资产](../../user/desktop/native/wallpapers/ASSETS.md) |
| 记忆与遥测 | [上游基线](memory/upstream-baseline.md)、[轨迹协议](telemetry/trace-schema.md) |
| 工程与出厂 | [树宪章](engineering/tree-charter.md)、[复现构建](engineering/build-reproducibility.md)、[出厂清点](factory/factory-tree-components.md)、[出厂配方](../../build/FACTORY-PROVENANCE.md)、[第三方锁](../../build/THIRD-PARTY-LOCKS.md) |

[安全入口](../../SECURITY.md) 和 [构建步骤](../../BUILD.md) 位于仓根。代码旁的说明和第三方原文跟随模块。

源码仓的技术入口见 [仓内文档所在位置](system/system-overview.md#源码与证据入口)。验收时间线见[台账](../ledger/README.md)。

- [工程文件树手册](engineering/source-tree-handbook.md)
