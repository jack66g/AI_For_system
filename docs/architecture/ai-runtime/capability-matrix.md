# AIKernel 架构矩阵：能力 → 检索 → 执行 → 权限 → 追踪

> 2026-12-13 瘦身（R05-2 / 合并对照表 capability-matrix 行）：本文只留**现行注册表一张表**加两个指针；§1–§5 的 W68 快照与 §6、§7 已迁入 [capability-matrix-w68-snapshot.md（已归档）](../../archive/architecture/capability-matrix-w68-snapshot.md)。状态标法按 R07-8。

- **出厂口径**（对象可达、结构化读面、带类型语义）以 [OCC 能力基线](occ-capability-baseline.md) 为唯一权威（2026-12-01 重生成；重生成轮另有统一改口，见该文件头部）。
- **入口与工具面**（出厂 occ 的工具清单、三入口配置、确认帧、task 缺省注册、写域守卫）以 [occ 服务协议](occ-protocol-v0.md) §8 为唯一权威。

## 现行注册表（B4 口径，2026-11-30）

| 域（首个 `sub`） | 工具数 | 主要通道 |
|---|---:|---|
| aicore | 44 | macro / netlink-act / netlink-sense / procfs-read / stream / sysfs-write |
| res | 32 | macro / netlink-act / procfs-read / sched / stream / sysfs-write |
| netsec | 43 | bpf / macro / netadmin / netchain / netintent / netlink-act / procfs-read / range / stream / sysfs-write |
| fs | 9 | macro / netlink-act / procfs-read / sysfs-write |
| memory | 30 | memory |
| model | 5 | model |
| sysadmin | 32 | appctl / appprofile / device / exec / interaction / macro / procfs-read / shell / stream / sysctl / sysfs / sysfs-write |
| sandbox | 16 | compat / sandbox / workspace |
| desktop | 20 | desktop |
| occ | 6 | occ（`read/write/edit/glob/grep/bash`） |
| **合计** | **237** | **27 通道** |

> 上表按 `tools.json` 首个 `sub` 归类，是注册表口径；B4 的 15 件 typed 只读工具是 OCC 原生工具，不进注册表，也不改变 6/237 的注册表可达比。
>
> 出厂工具面：26 件基础面 + `task`（B5.3 起缺省注册，`0afe308`；`OCC_ORCH_TOOLS` 缺省开）——合计 **27 件**（2026-12-13 按源码核，`occ_core/orch.c` 的 `occ_orch_tools_enabled` 缺省开；桌面入口由 dtchat 显式置 0 关闭）。逐件清单与入口配置见 [occ 服务协议](occ-protocol-v0.md) §8.1、§8.4、§8.5a、§8.6；基线重生成轮会同步基线文档（本表不再另行维护数字）。

状态：现行注册表口径（2026-11-30 注记原文：注册表为 **237 工具 / 27 通道 / 10 域**，`user/ai-runtime/executor/tools.json`，`tool_count=237`）。W68 历史快照（130 工具/7 域/10 通道及后续 156 工具口径）见归档件，本文不再携带历史数字。
