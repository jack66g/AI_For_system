# AIKernel 全系统总架构

> 当前源码基线 **0.1.0-alpha.17.15.0**，出厂内核 **Linux 6.18.66**（B6；B7 双 ISO、桌面可卸、图形登录卡与首启指南/入场动画）。
> 架构按 2026-12-01 B6 后源码核对；已出厂制品与验收状态见 [README.md](../../../README.md)。
>
> 阅读顺序为 [构建与验证](../../../BUILD.md)、[安全模型](../../../SECURITY.md)、
> [内核架构](../../../kernel/framework/ARCHITECTURE.md) 和 [OCC 能力基线](../ai-runtime/occ-capability-baseline.md)。

---

## §1 系统理念

- **AI 是系统的最高执政者，人是授权者。** 权力来源不是"进程是 root"，而是 Principal（人）
  签发的显式租约 + 系统审计。
- **系统为 AI 服务**：内核与用户态的一切感知/执行面都是 AI 的器官。
  "系统只是辅助 AI，AI 即是系统"。
- **安全是防"意图被篡改/注入/伪造"，不是限制 AI 能力**：闸门拦的是冒充、越权、提示注入，
  不是给 AI 的手脚上枷锁。危险能力可以存在，但必须**默认关 + 可审计 + 需授权 + 开启后真实可用**。
- **本地与云端模型同权**：同一套工具、租约、审计，provider 只影响路由，不影响能力面。
- **验收标准是"可回滚"，不是"不出事"**：允许不稳定，禁止不可恢复的失败。
- **危险指令处理链**：AI 识别 → 系统暂停 → 向授权者确认。D4 级即使有租约也必须精确短语确认。

## §2 全景：三层 AI 面 + 服务面

```
┌──────────────────────────────────────────────────────────────────────┐
│ 第 3 层  用户态 user/ —— 智能与授权                                │
│   occ TUI（出厂默认入口）· aikernel-shell（REPL/clarify 2.0）        │
│   旧 shell 注册表 237 工具 / 27 通道（已退役）· 出厂 occ 27 工具   │
│   旧 shell 租约 D0–D4 · occ W2 写域确认 · 审计与 trace JSONL       │
├──────────────────────────────────────────────────────────────────────┤
│ 第 2 层  in-kernel AIKernel/ 子系统 —— 汇聚与钳制                     │
│                                                                      │
│   遥测 per-CPU 无锁 ring（<100ns 预算）· 决策引擎 · 可控参数表        │
│   接口：/sys/kernel/ai/* · /proc/ai/* · NETLINK_AI=31                │
│         （SENSE / ACT / REG / EVENT）· ai cgroup · KUnit              │
│   AI LSM：file_open / file_permission / socket_connect /             │
│           socket_sendmsg / ptrace_access_check / task_kill           │
├──────────────────────────────────────────────────────────────────────┤
│ 第 1 层  kernel/overlays 埋点层 —— 采集与放行                         │
│   169 个 overlay payload（171 文件含 README/MANIFEST）              │
│   遥测发射为主 + 少量门控行为修改（总闸关 = 与原生逐位一致）           │
│   + include/linux/ai_accessors.h（AI 写内核状态的唯一入口）           │
├──────────────────────────────────────────────────────────────────────┤
│ 服务面  systemd（出厂 rootfs）                                        │
│   aikernel-api 8761（Bearer）· aikernel-memory 8000（SME REST）·      │
│   ollama 11434 · aik-desktop 8091（席位进程，登录后）                 │
│   autocondensed 8762（上下文压缩判官 REST）· aistreamd（事件流）·     │
│   aik-tls-gateway 8443→8761（mTLS，出厂 disabled）                   │
└──────────────────────────────────────────────────────────────────────┘
```

> 注：图中 `aikernel-shell`（及其旧 shell 注册表/租约面）为退役前架构事实；B2 构建面退役后，
> `aikernel-shell`/`ai` 已不进 `make world`、不进出厂，`shell/` 源码与显式开发目标仍保留在树内。
>
> 注：图中 `aik-desktop 8091` 在 B5 起是**席位进程**：`aik-console` 认证后以席位用户身份拉起 `desktopd`，聊天经 `occ --desktop-chat` 走同一 OCC（同一会话库/trace/审计；B5.1 默认只读面，B5.2 起写面按 policy 档位经确认帧放行；模型配置在席位用户自己的 `model.toml`）。系统 `aik-desktop.service` 桌面版不再 enable，手工启用只是静态壳（`/api/chat` 503）。原生桌面组件 `aik-desktop-graphics` 同样经 `occ --desktop-chat` 接同一 OCC。

三层职责一句话：**第 1 层采集与放行，第 2 层汇聚与钳制，第 3 层智能与授权。**

## §3 每层详解

### 3.1 第 1 层：kernel/overlays（仓库 `kernel/overlays/`）

- **做什么**：在干净 Linux 6.18.66 主线文件体内插 1–3 行 `ai_*` 调用（遥测发射为主），
  另有少量门控行为修改与 `include/linux/ai_accessors.h` 门控访问器。
  默认"计数 + 放行"；决策注入总闸关闭时**不改变原生行为**。
- **可复现性**：`kernel/apply-overlays.sh <clean-tree>` 会把 overlay 复制进干净源码并逐文件校验
  `kernel/overlays/MANIFEST.sha256`。B6/B2 后 **169** 条 payload 逐文件校验全部通过。
  alpha.14.0 当时的 169 条校验和干净重建对账属于历史记录。
- **验证**：`cd kernel/overlays && sha256sum -c MANIFEST.sha256`。

### 3.2 第 2 层：in-kernel `AIKernel/`

- **做什么**：感知—决策—执行承接层。中枢为遥测 ring、策略引擎、安全边界
  （global_enable / max_impact / rollback）、可控参数表、因果链；子域覆盖
  sched / mm / net / vfs / io / power / interrupt / lock / time / security / virt / bpf。
- **接口面**：`/sys/kernel/ai/*`、`/proc/ai/*`、NETLINK_AI=31（SENSE/ACT/REG/EVENT）、
  `ai.*` 启动参数、ai cgroup 控制器、KUnit 套件。NETLINK SENSE 读取需要 `CAP_SYS_ADMIN`。
- **W80（内核 #61）新增**：
  - config 新开 `OVERLAY_FS`、`NETFILTER_ADVANCED` + `NETFILTER_NETLINK_QUEUE`、
    `BPF_LSM`、`CGROUP_BPF`（实测新增 8 个 `=y`，0 个被关）；
  - AI LSM 扩到**任务级 workspace 标签**（LSM blob，fork 继承）+ **三维规则**
    （pid > label > path_prefix）+ `socket_connect` / `socket_sendmsg` /
    `file_permission` 三个新 hook；
  - 修正多令牌 `lsm=` 只注册首个的问题（真根因是 `MAX_LSM_COUNT` 未计入内建 `ai`，
    修在 `include/linux/lsm_count.h`）；
  - qemu 实测：`lsm=selinux,ai,bpf` → `capability,selinux,ai,bpf` 四个同时注册。
- **文件入口**：`kernel/framework/ARCHITECTURE.md`（内核侧滚动架构）、`kernel/framework/boundary/ai_lsm.c`。overlay 装入内核树后对应 `AIKernel/`。

### 3.3 第 3 层：用户态 `user/ai-runtime/`

出厂默认入口是 `occ/occ.c` 及其 TUI。旧 shell 的入口在 `user/ai-runtime/shell/aikernel_main.c`，
其请求和工具执行分别从 `user/ai-runtime/shell/commands/cmd_ask.c` 与 `user/ai-runtime/executor/executor.c` 接入。
两种入口共用部分 provider 代码，各自维护工具分发和运行状态。

| 工具面 | 口径 |
|---|---|
| 旧 shell 注册表 | `user/ai-runtime/executor/tools.json` 有 237 个工具、27 个通道。各通道计数见该文件 `channel_counts` |
| 出厂 occ | 默认出厂配置的能力审计列 26 个工具；注册表 237 中可达 6 个 |

工具是否可用还取决于会话身份、配置和沙箱实际视图。对象级覆盖及 17.10、17.11.1
的分版实测见 [OCC 能力基线](../ai-runtime/occ-capability-baseline.md)。

**W79 新增**：`workspace` 通道（loop+ext4 持久盘，一个文件就是一个盘，跨调用持久、
幂等销毁、崩溃一致性与 quota 回滚已实现）；`sched` 通道（双调度台：10 个可写旋钮、
`sched.mode` 切换与快照、A/B 对照 harness）。

**W80 新增**：`bpf` 通道（裸 `bpf()` 系统调用加载/查询/卸载，无 libbpf；
`nfqueue_pump` 走裸 nfnetlink，把包交用户态判决）。

**近期演进（alpha.17.x，2026-11）**。occ TUI 接管出厂交互入口，旧 shell 源码仍可构建。
控制台提供 W2 写域约束、/su、undo/redo 快照、会话自动压缩与 `occ unstuck`。
17.11.1 发布之后，源码加入两阶段登录，按认证结果启动对应席位的用户会话，并修正空闲重绘。

**文件入口**：`docs/architecture/ai-runtime/capability-matrix.md`（能力→检索→执行→权限→追踪矩阵）、
`user/ai-runtime/executor/tools.json`（旧 shell 注册表）、`user/ai-runtime/occ/occ_tools/`（occ 工具）、`user/ai-runtime/policy/ai_lease.c`。
注：`kernel/linux-agent/ai/core/ai_core.c` 是**内核侧**模块，不是用户态代码。

### 3.4 服务面（出厂 rootfs）

| 服务 | 端口（loopback） | 作用 | 出厂状态 |
|---|---|---|---|
| aikernel-api | 8761 | Remote AI API（Bearer 认证） | enabled |
| aikernel-memory | 8000 | C 版 `aikd`，启动时按单元参数处理 seed | enabled |
| autocondense（autocondensed） | 8762 | 上下文压缩判官 REST（/health /check /judge /begin /commit 等 12 端点；T9d 起改号 8762，8761 让给 aikernel-api） | enabled |
| aistreamd（aikernel-streams） | — | 常驻事件流→SME 记忆（telemetry parquet 落盘） | enabled |
| ollama | 11434 | 本地推理引擎（不预装模型） | enabled |
| aik-desktop（席位进程） | 8091 | Web 桌面 demo（登录席位以用户身份拉起；系统 unit 桌面版不 enable） | 登录后 |
| aik-tls-gateway | 8443→8761 | mTLS 入站网关（证书就位才启动） | disabled |

（另有 aik-cron、aik-log-trim+timer、aikernel-health+timer、aikernel-backup+timer、
aikernel-upgrade-commit+timer 等运维单元，见 `factory/etc/systemd/system/` 与
`factory/README.md`。）

## §4 请求、授权与审计

出厂用户通过 occ TUI 对话，Remote AI API 的 `/ask` 走 occ 的 headless 入口。
当模型发来工具请求时，occ 按其工具表及会话身份处理，bash 进入沙箱，文件操作由自身
的 W2 写域门裁决。root 控制台在需要确认时显示面板，普通用户和 headless 请求按对应
档位处理。授权结果记入审计，工具输出回到对话。

旧 shell 的 `ask` 通过常驻工具和 SME 检索加载注册表工具，使用独立的 D0–D4 租约与
执行链。涉及系统控制动作时，经受控 sysfs 或 NETLINK_AI ACT 进入内核策略与参数表。
D4 在符合身份条件时仍要求精确确认短语。

实现入口见 [occ 工具](../../../user/ai-runtime/occ/occ_tools)、
[API](../../../user/services/api)、[旧 shell 执行器](../../../user/ai-runtime/executor/executor.c)
与 [授权租约](../../../user/ai-runtime/policy/ai_lease.c)。

## §5 当前边界（诚实清单）

- **装机盘默认不带 bpf LSM**（B-105）：ISO 光盘引导为 `lsm=ai,bpf`，但安装器写入目标盘的
  grub 仍是 `lsm=ai`。装机后 BPF LSM 程序可加载但 hook 不生效（工具会告警，不假成功）。
- **contentcheck 的 LSM 断言测错对象**（B-106）：在 `chroot` 里读 `/sys`，读到的是 Live
  环境而非装机盘配置，恒真；已记入缺陷账本。
- **MCE 埋点在 noinstr 路径调 snprintf**（B-104）：`do_machine_check` 是 `noinstr`，
  objtool 报警；属既有债，待改为延迟发射。
- **W76 桌面是 Web Demo**：8091 是浏览器演示面，不是完整桌面环境；原生桌面组件与 VGA 图形登录卡已随 17.15.0 交付，真实 GUI 控制面仍在 DSK 任务中。B5 起它由登录席位以用户身份承载，AI 走同一 OCC 的只读面。
- **旧登记覆盖率**（B-036）属于旧 shell 的静态对象统计。出厂 occ 的对象可达性及实测日志按 §3.3 的能力基线核对。
- **AI LSM 规则接口**已在内核源码中提供（B-117）。可用范围取决于运行内核和用户态权限。
- **加密私钥 PEM 解析被裁剪**：明文 EC/RSA 私钥可解析，加密容器不支持。
- **记忆服务鉴权**依赖部署时的设置。现行出厂配置绑定回环，Bearer token 默认空，多用户鉴权仍待解决。

## §6 关键文件在哪

| 想知道 | 看这里 |
|---|---|
| 怎么构建 | `BUILD.md` |
| 安全模型与红线 | `SECURITY.md` |
| 内核子系统细节 | `kernel/framework/ARCHITECTURE.md` |
| 能力/通道/风险矩阵 | `docs/architecture/ai-runtime/capability-matrix.md` |
| 旧 shell 注册表与出厂 occ 工具 | `user/ai-runtime/executor/tools.json`、`user/ai-runtime/occ/occ_tools/` |
| 内核改动清单 | `kernel/overlays/MANIFEST.sha256` + `README.md` |
| 前端入口 | `README.md` |

---
*本文 2026-10-31 由三份分散文档（原 SYSTEM-ARCHITECTURE.md / docs/archive/agent-architecture-entry.md（归档落点按 §20 总则 3，2026-12-13 改写）/
README 概览段）合并而成。运行时能力与已验制品如有变动，同步更新 §2 与 §5。*


## 开发桌面结构补记 · 2026-11-29（2026-12-13 并入工作区《系统与桌面结构》独有条目）

出厂基线和前文的工具普查使用各自注明的快照。开发分支在输入扩展验收 `68a2ff3` 时已有两个桌面入口。固定 AI 操作台复用 OCC 核心的会话、历史、任务活动和模型配置，提供对话、历史、Agent 状态、通知、系统状态和可信模型配置。默认超级画布承载日常软件、快捷方式、组件与布局，可另建持久画布；AI 能提出设计草稿，经用户确认应用。布局版本管理布局与组件引用，支持恢复历史版本与恢复出厂布局，应用进程及窗口位置归当前图形会话。图形包卸载后可回文字控制台，个人画布资料依[组件与卸载契约](../desktop/component-contract.md)保留。

原生图形前端在 `user/desktop/native/`，观察桥在 `user/ai-runtime/observation/`。X11 兼容进程作为独立进程按应用使用私有显示，经有界像素及输入通道接入画布，与图形外壳分别安装卸载。开发预览的多窗口、编辑键、手势、画布恢复、双档台架输入及 W-7 单独装卸已经实测。正式席位、完整事件和发布制品仍需分别验收。见 [整机联调](../../plans/integrated-system/README.md)。

## §7 模型战略现状（R16b-6，2026-12-13 补记）

用户 2026-10-23 就模型战略拍板四条，明示「不可偏离」；出处为 W77D 设计稿附录（归档层，本段按裁决文字转述，未摘录原文——该件在打码清单点名，摘录须先清）。在用架构文档此前没有重述，本段补齐：

1. **不捆绑模型权重**：出厂介质与出厂树不携带任何模型权重文件。
2. **云端优先**：默认走云端模型（provider 配置在用户自己的 `model.toml`，密钥不出仓、不进镜像）。
3. **本地模型按需安装**：本地推理引擎（ollama，见 §3.4）出厂 enabled 但不预装模型；权重由用户按需安装。
4. **推荐清单**：向用户提供推荐模型清单，不写死在出厂配置里。

现状与四条一致：§3.4 的 ollama 行即第 3 条的落地。四条是否仍沿用已列进「等用户说」备查（R16b-6，2026-12-11），默认沿用；用户未另行拍板前本节不改。
