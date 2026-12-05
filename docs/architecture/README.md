# 技术结构

| 技术结构 | 当前入口 |
| --- | --- |
| 系统与内核 | [系统总架构](system/system-architecture.md)、[内核模块接口](../../kernel/framework/ARCHITECTURE.md)、[内核变更](../../kernel/framework/CHANGELOG.md) |
| AI 运行时 | [能力矩阵](ai-runtime/capability-matrix.md)、[OCC 基线](ai-runtime/occ-capability-baseline.md)、[OCC 桌面协议提案](ai-runtime/occ-protocol-v0.md)、[act/租约写面规格（设计稿，未实现）](ai-runtime/act-lease-write-surface.md) |
| 控制台 | [控制台稳定性](console/console-stability.md)、[控制台入口](console/console-entry.md)、[装机与启动现状](console/install-boot-flow.md)、[审计账本与按用户存储](console/audit-and-per-user-store.md) |
| GUI 桌面 | [画布协议提案](desktop/canvas-protocol-v0.md)、[组件与卸载契约提案](desktop/component-contract.md)、[壁纸资产](../../user/desktop/native/wallpapers/ASSETS.md) |
| 记忆与遥测 | [上游基线](memory/upstream-baseline.md)、[轨迹协议](telemetry/trace-schema.md) |
| 工程与出厂 | [树宪章](engineering/tree-charter.md)、[复现构建](engineering/build-reproducibility.md)、[出厂清点](factory/factory-tree-components.md)、[出厂配方](../../build/FACTORY-PROVENANCE.md)、[第三方锁](../../build/THIRD-PARTY-LOCKS.md) |

[安全入口](../../SECURITY.md) 和 [构建步骤](../../BUILD.md) 位于仓根。代码旁的说明和第三方原文跟随模块。

- [工程文件树手册](engineering/source-tree-handbook.md)
