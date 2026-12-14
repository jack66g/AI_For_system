# kernel/ — 内核侧：OCC 框架、内核 Agent 与对上游树的全部改动

本目录承载内核侧全部产物：`framework/` 与 `linux-agent/` 是随 Kbuild 编入内核的
OCC 框架与内核 Agent；对干净上游树（Linux 6.18.66）的全部改动以「overlay 逐文件」
与「补丁系列」两种形态保存在 `overlays/` 与 `patches/`，由 `apply-overlays.sh` 按
overlay 清单复制并校验、接入干净上游树；内核构建配置在 `configs/`。逐目录职责与
文件归属的真值见[工程文件树手册 §2](../docs/standards/source-tree-handbook.md)；
内核开发构建步骤见 [BUILD.md](../BUILD.md) 的内核一节。

| 子目录 / 文件 | 内容 |
| --- | --- |
| `framework/` | OCC 内核框架：`core/`（决策、因果、运行时）、`senses/`（proc 与 sysfs 感知采集）、`reflex/`（模型反射）、`actuators/`（执行、cgroup、策略安全）、`boundary/`（LSM、审计、链路边界）、`subsys/`（bpf/mm/net/sched/vfs/virt 等子系统接线）、`test/`（KUnit 测试）、`scripts/`（补丁系列与配置校验脚本）、`tools/`（真值校验）；总览与状态见 [framework/ARCHITECTURE.md](framework/ARCHITECTURE.md) |
| `linux-agent/` | 内核 Agent：`ai/` 与 Kconfig、Kbuild |
| `configs/` | 内核构建配置：出厂配置 `aikernel_factory.config`、开发配置 `development.config` 与两份 K10.4 配置碎片（`k104_base.frag`、`k104_off.frag`） |
| `overlays/` | 对上游树的完整改动面（与内核源码同相对路径的逐文件 overlay 与 `MANIFEST.sha256`）；应用与校验方法见 [overlays/README.md](overlays/README.md) |
| `patches/` | 同一改动面的补丁系列形态（`0000`–`0011` 分域补丁、`0099-misc` 与 `SERIES.md`）；系列由 `framework/scripts/k10_patch_series.py` 再生成 |
| `apply-overlays.sh` | 把 `overlays/` 逐文件复制进干净上游树并按清单校验的脚本 |

相关规范：[树宪章](../docs/standards/tree-charter.md) · [工程文件树手册](../docs/standards/source-tree-handbook.md) · [BUILD.md](../BUILD.md)
