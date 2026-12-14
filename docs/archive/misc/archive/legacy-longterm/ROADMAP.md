# AIKernel 大计划（单一路线图）

> 生成 2026-10-30　取代：`longterm/MASTER-PLAN.md`(W74–W88)、`longterm/README.md` 下一步、
> `W78A-SYSTEM-MINING.md` P0–P4、三篇根调研的 gap 清单　→ 全部并入本文件，旧编号作废。
>
> 事实基准：**alpha.13.0 / 内核 #60 / 182 工具·16 通道·9 域 / seed 199**
> 生成时 L1(245.136) 与生产 VM(245.138) 离线，本地仓库镜像停在 alpha.12。
> 标 `〔待核〕` 的条目 = L1 回来后需复验一次再执行。

---

## 0. 怎么用这份文件

- **唯一路线图**。任何新想法先进这里，再开工；不再另开计划文档。
- 波次号从 **W79** 起连续，旧 W74–W88 编号作废，避免多套编号互相打架。
- 已完成项只留 §2 一行账本，不再逐条维护。
- 每波收尾固定三件事（见 §7.0），不允许跳。
- 决策记录进 §11，拍过板的不再反复讨论。

---

## 1. 不可违反的约束（工程化后的理念）

理念：**AI 是系统的最高执政者，人是授权者；系统为 AI 服务，不是 AI 服务系统。**
把它翻译成六条可执行约束，后面所有设计都受这六条约束：

| # | 约束 | 工程含义 |
|---|---|---|
| C1 | **能力必须可被一次调用表达** | 新增任何系统能力，必须同时交付 AI 侧调用面（观测 + 执行 + 回滚），否则不算完成 |
| C2 | **安全是防"意图被篡改/注入/伪造"，不是限能力** | 闸门设在"意图可信度"（lease/审计/授权者确认），不设在"能力有无"。危险能力可以存在，但必须：默认关 + 可审计 + 需授权 + 开启后**真实可用**（不许做阉割桩） |
| C3 | **本地模型与云端模型同权** | 同一套工具、lease、审计路径，无特权分支 |
| C4 | **危险指令由 AI 识别、系统暂停、向授权者确认** | D3 级动作必须可中断、可回滚；执行中的外部命令要能强杀（当前缺口 B-044） |
| C5 | **指标诚实** | 不调期望凑数、不宣称未验证数字、不接受子智能体自报验收 |
| C6 | **破坏性动作三段式** | 预检 → 应用 → 验证/回滚。缺任一段的动作禁止进工具表 |
| C7 | **验收标准是"可回滚"，不是"不出事"** | 允许系统不稳定，禁止不可恢复的失败。每个高危动作必须有**实测过**的回滚路径（不是"设计上应该有"）。二次校验只放在不可逆边界上——全覆盖等于没有校验 |

### 1.1 风险分级：为什么不是所有东西都要稳

| 类型 | 例子 | 处理方式 |
|---|---|---|
| **可逆的高危操作** | 改防火墙、绑驱动、换调度参数、写 sysctl、杀进程 | 二次校验 + 操作前快照 + 自动回滚 → **放开做**，这是能力面 |
| **不可逆但局部** | 删文件、改配置、重建索引、改用户 | 先备份/打快照 → 放开 |
| **不可逆且全局** | 生产 VM 起不回、密钥外泄、仓库历史被毁、磁盘写满 | 不能靠"二次校验"兜底（校验的是"人点了同意"，不是"后果可承受"）→ 必须机制化：A/B 双槽、隔离演练、硬额度、双副本 |

**推论 1**：内核模块、LSM 策略、设备强绑、调度器替换、攻击原语这类"高风险高价值"能力，
不应该因为"可能出事"就不做，而应该配套**快照 + 一键回滚 + 实测过的回滚演练**。

**推论 2**：二次校验必须**选择性**。无差别确认会让闸门噪声化（AI 和人都会条件反射点同意），
等于没有闸门。判据是"这个动作失败后能不能回来"，不是"这个动作危不危险"。

**推论 3**：不可逆动作执行前先拍快照 —— 这不是制约 AI，是给 AI 敢试的底气。

永久红线（沿用，不随时间放宽）：宿主 Windows「记忆插件」只读、只用 MCP；API key/密码不落代码/日志/报告；
生产 VM 重启只走 A/B；破坏性演练只在 qemu；不杀 L1 8080/9999/9443 与 stability/telemetry collector；
不走双远端 scp（走宿主中转并核 md5）。

---

## 2. 已完成账本（只记结果）

| 里程碑 | 关键结果 |
|---|---|
| alpha.7.1 | 出厂固化 + ISO 重排 + qemu 双引导 |
| alpha.10 | 沙箱子智能体（combo-2 分身编程）、受限工具表 7 件、50 场景门禁 |
| alpha.11 | 模型域 5 件 + `aik model` 7 子命令、工具 130→150 |
| alpha.12 | 去 1.5b 预装、模型总线、工具 156、内核 #59 |
| **alpha.13 / W78** | 工具 **156→182**（stream 6 / macro 13 / netadmin 7）、内核 **#59→#60**（BTF+PSI+FANOTIFY+INET_DIAG+SCHED_CLASS_EXT）、**AI LSM 首次真实注册**（`lsm=ai`，id=114）、mbedtls 服务端回开 + mTLS 网关、SYSTEM-ARCHITECTURE.md、文档冻结、ISO `ab6a98e7`、repo `3f008ce` |
| **W79** | 工作区 v0（`workspace` 6 件：loop+ext4 持久盘、跨调用持久、幂等销毁、零残留；崩溃一致性与 quota 回滚已修）+ 双调度台骨架（`sched` 5 件：10 旋钮、`sched.mode`、快照、A/B harness）。qemu #60 真内核下 4 个任务级旋钮"写→读回→恢复"三态 PASS。提交 `a935b86` / `baf906a` / `ef7ebdb`，现为 **193 工具 / 18 通道 / seed 210** |
| 质量基线 | 构建 0 新警告、`run_all` **48/48**、audit PASS、qemu 6/6·8/8·58/58·15/15（W78）+ W79/W80 多轮 qemu 真内核验证、VM 零重启部署 |
| **W80** | 内核 **#60→#61**（e4f6dbea，19,489,792 B）：`OVERLAY_FS` / `NETFILTER_ADVANCED`+`NFQUEUE` / `BPF_LSM` / `CGROUP_BPF` 共 8 个新 `=y`；AI LSM 扩到任务标签 + 三维规则 + `socket_connect`/`sendmsg`/`file_permission` 三个 hook；**B-097 真根因修复**（`MAX_LSM_COUNT` 未计 `ai`，多令牌触发 out of LSM static calls）；用户态新增 `bpf` 通道四件（裸 `bpf()`/nfnetlink，无 libbpf）；qemu 实测 `LSM=capability,selinux,ai,bpf`、overlay CoW 成立。ISO **2f2c6cde**（753,551,360 B），alpha.14.0 |
| **W81** | 网络闭环 + APP 画像（五棒）：V3.1 意图↔nft 双向编译（dry-run/60 秒未确认自动回滚）、V3.2 命中三档闭环（alert/escalate/degrade + TTL）、V4.1–V4.3 应用画像与差集报告、V1.7 工作区网络（netns+veth+默认拒出站+白名单）、V3.5 conntrack 攻击链关联、V3.6 靶场（默认关/D3+TTL/硬 CIDR/全量审计）。工具 **197→215**、通道 **19→23**、seed **214→232**、`run_all` **48→54**；提交 `0e3b2e1` |
| **W82** | APP 控制面 + 硬件兼容（五棒）：V4.4 控制面适配器（`app_ctl_probe/call/task`，CLI fork+execv、HTTP 仅回环、多步任务可取消）、V4.5 画像→策略（带 `because` 的 LSM 规则 + 路径白名单，敏感项强制确认；**apply 撞到内核无注入面，见 B-117**）、V5.1/V5.2 设备身份与绑定（USB 枚举/识别、快照→写→读回→失败回滚，根 hub/class=9 拒绝）、V5.3/V5.4 四级递进 + 异步任务（`dev_adapt` 后台执行、`dev_task` 可取消并回滚）、V1.8 `aik-sandbox` 收敛为 workspace 的 tmpfs backend（单一销毁路径）。工具 **215→226**、通道 **23→25**、seed **232→243**、`run_all` **54→58**；提交 `205038e` |
| **B-117 / W82B** | 内核 **#62**：`/proc/ai/lsm/rules` 用户态规则注入面（原子批次 clear→行→commit，`-EINVAL`/`-ENOSPC`/`-ENODEV` 语义完备，qemu 实测 path deny → EPERM、label 子进程被拦、总闸关闭 `state: disabled`，bzImage `a667e916`）；用户态 `app_policy` 改整批单次 write（`writes=1`）。**V6 第一版**：`compat_probe/generate/apply/verify`，L0 路径重映射 + L2 workspace rootfs + 行为契约（含三类负向自检：空输出/强制非零/不带适配器）。工具 **226→230**、通道 **25→26**、seed **243→247**、`run_all` **58→59**；提交 `ce43077` |
| **W81 / W82** | alpha.14 发布终态：ISO **0e6c9b29**（753,551,360 B；装机盘 grub `lsm=ai,bpf`，B-105 已修）+ 新演示 VM 重装（内核 #61、`LSM=capability,ai,bpf`、197 工具、零 failed unit）。**B-107 修复**：`write_model_toml()` 临时文件改 0600 + rename 后 chmod，真机 4 次配置持久化后仍 `-rw-------`。自然语言链路首次真机打通（deepseek-flash）：一句话 → 6 轮 8 次工具调用 → 建工作区/写文件/读回/一句话销毁，全程内核侧可验证（loop0 + cgroup 配额 + 私有 mount namespace + net=none）。新开 **B-109**（destroy 残留空产物目录） |

---

## 3. 现状诊断：主线矛盾是"结构体执行"

| 层 | 内容 | 成熟度 |
|---|---|---|
| 感知 | 六条事件流（NETLINK_AI EVENT / proc connector / taskstats / NFLOG / rtnetlink / kobject uevent）、PSI、inet_diag、fanotify、遥测环（<100ns） | **9/10** |
| 标量执行 | 27 个 ACT 参数、sysctl/sysfs 写、59 条 exec 白名单 | **7/10** |
| **结构体执行** | 创建/销毁带生命周期、可回滚、有内核强制边界的对象 | **2/10** |

五条愿景（工作区 / 双调度台 / 网络策略 / APP 画像 / 硬件兼容）**没有一件是标量操作**，
全都要"造一个东西、它活着、能验证、能回滚、能强制"。所以下一阶段的主线不是把工具从 182 加到 250
（边际收益已递减），而是补一类新原语：**结构体执行器**。

三个具体证据：

1. **工作区现在没有盘。** `aik-sandbox` 已把 `clone(NEWNS|NEWPID|NEWUTS[|NEWNET])` + tmpfs 空根 +
   `pivot_root` + 只读 bind + capset + cgroup v2 限额全串起来了（`agent/ai/sandbox/aik-sandbox.c`），
   但根是 tmpfs，源码自述"随子进程退出 / destroy 消亡"；全树 `overlay|upperdir` 命中 **0**；
   `CONFIG_OVERLAY_FS` 是 `is not set`（亲核，#60 的 35 行 diff 里没有它〔待核〕）。
2. **LSM 只能按 pid 说话。** 只有 3 个 hook（`file_open` / `ptrace_access_check` / `task_kill`，
   `AIKernel/security/ai_lsm.c:429-433`），规则结构 `{u32 pid; bool deny; char detail[64];}`
   （`:119-123`），查表只按 pid（`:129-147`）。**一个网络 hook 都没有。**
3. **BTF 有钥匙没锁。** W78 拿到 BTF（eBPF CO-RE 前提），但全仓 agent 侧 grep `bpf_prog_load` **零命中**，
   `AIKernel/bpf/ai_bpf.c` 只是遥测发射器，`CONFIG_BPF_LSM` 未编。已决定 W80 补上（§11-D3）。

---

## 4. 五条愿景主线

### V1 工作区：内核级"第二个 C 盘"

> **目标**：AI 一句话 → 系统组装出一个有持久存储、有配额、有内核强制边界的工作区；
> 里面的负载拿不到外面的权限，外面的 AI 能随时进去看、进去改。
> **不做什么**：不写新的隔离原语。docker 本身就是 namespace+cgroup+overlayfs+capabilities 的组合，
> 我们要的是**不再依赖外部编排，把"隔离的组合"变成系统的一等对象**。

| # | 条目 | P | 内核影响 |
|---|---|---|---|
| V1.1 | **持久工作区 v0：loop + ext4**。工作区 = 宿主一个稀疏文件 `/var/lib/aikernel/ws/<name>.img`，loop 挂进私有 mount ns。**一个文件 = 一个盘**。工具 6 件：`workspace_create/list/inspect/run/destroy/quota` | P0 | 零重编（`LOOP=y`/`EXT4_FS=y`/`DM=y`/`QUOTA=y` 已有） |
| V1.2 | **声明式拓扑**。一条调用描述全貌：`{name, backing(disk\|tmpfs), ro_paths[], rw_paths[], net(none\|host\|veth), cpu_max, mem_max, pids_max, allow_exec[], label}`。现在 `sandbox_create` 只有 name 一个自由度 | P0 | 零重编 |
| V1.3 | **overlay CoW 工作区**。同一 base rootfs 上秒级开 N 个、差分快照、克隆。这是最接近 docker 的形态，也是"嵌在 C 盘里的隔离文件"的原意 | P1 | `+CONFIG_OVERLAY_FS`（1 行） |
| V1.4 | **工作区标签 + LSM 强制**。给 task 打 workspace 标签（或复用 cgroup id），规则维度扩到 `{标签, 路径前缀, 操作类型, allow/deny}`；补 `socket_connect`/`socket_sendmsg`（进程级禁网）、`inode_permission`、mount 类 hook | P1 | 内核 C 代码 ~300 行 |
| V1.5 | **快照 / 克隆 / 迁移**：overlay 复制 upperdir；loop 用 `cp --sparse=always` | P2 | 零重编 |
| V1.6 | **每工作区遥测**：cgroup v2 `cpu.max/memory.max/pids.max/io.max` 全接线 + 遥测环按 label 聚合（现在遥测没有 workspace 维度） | P2 | 遥测结构体扩展 |
| V1.7 | **工作区网络**：netns + veth + 一对 nft（默认拒出站，白名单放行） | P3 | 零重编（`VETH=y`/`BRIDGE=y` 已有） |
| V1.8 | **`aik-sandbox` 降为 workspace 的一个 backend**，保向后兼容，不搞双轨 | P3 | 零重编 |

**边界写死**：这套隔离防的是**不可信负载**（可疑 APP、外来代码），**不是防 AI**。AI 有 root，
天然能进任何工作区。这条写进设计文档，否则后人一定会把它做成"限制 AI"的工具。

**判据**：`workspace_create(size=512)` 一句话建成 → 里面跑命令 → `destroy` 后 `.img` 文件还在、
可重新挂载（证明是盘不是内存）→ 工作区进程读区外路径被内核拒（不是靠 mount ns 的 bind 白名单）。

---

### V2 双调度台：自调度 / 模型调度，Agent 可切

> **目标**：两块台子并存 —— 一块是规则/固定参数（今天的行为），一块是机器学习模型输出；
> Agent 一句话切换，两者可做 A/B 对照。
> **为什么不用 LLM**：调度决策在 100µs–100ms 量级，LLM 的延迟和成本在这个环里没有位置。
> **现状**：8 个 `ai_sched_*_hook` 全部只计数、返回内核默认（`AIKernel/sched/ai_sched.c:115-180`），
> 真正能改行为的只有 4 个旋钮：`sched.nice/affinity/oom_score/timeslice`。

| # | 条目 | P | 内核影响 |
|---|---|---|---|
| V2.1 | **补齐旋钮**：cgroup v2 `cpu.weight` / `cpu.max` / `io.weight` / `io.max` 现在**零工具**（exec 白名单 59 条里连 `nice`/`chrt` 都没有）。目标 ≥10 个可写旋钮 | P0 | 零重编 |
| V2.2 | **`sched.mode` 开关**：`{static\|ml\|off}` + 每 mode 参数集快照 + 一键回滚。现在是"单参数调优"，没有"模式"概念 | P0 | 零重编 |
| V2.3 | **A/B harness**：3 档固定负载（编译 / IO / 混合）× 4 指标（吞吐、p99、公平性、能耗代理）→ 对照报告。**没有这个，"双调度台"只是口号** | P0 | 零重编 |
| V2.4 | **数据采集**：`/proc/ai/sched/{stats,classify}` + 遥测环 → 离线特征表 | P1 | 零重编 |
| V2.5 | **离线训练**：GBDT 或 2 层小 MLP，输入负载特征，输出参数组合。**不在内核跑** | P1 | 零重编 |
| V2.6 | **用户态 governor**：100ms 周期，模型输出 → 现有 `netlink_act` 写入；硬边界：不饿死、不超 profile、任意时刻可回 static | P1 | 零重编 |
| V2.7 | **scx BPF 调度器试点**：`SCHED_CLASS_EXT` 已编、`kernel/sched/ext.c` 留了 `ai_sched_query(SCX_READY)` 回调口，但树里**没有 scx loader** | P2 | 需 BPF loader（W80 交付） |
| V2.8 | **内核内 MLP 推理**：`AIKernel/core/ai_model_mlp.c`（AIKWMDL v1）已存在但没接调度器 | P3 | 内核 C 代码 |

**诚实提示**：调度是强对抗、非平稳问题，纯在线学习的 ML 调度器在文献里翻车是常态（Google 试过，失败）。
所以双台最大的价值**不是"ML 更聪明"，而是能做对照实验**——这是判断"要不要继续投 ML"的唯一依据。
第一版只做"参数级"，不做"逐任务级"。

**判据**：两 mode 各有数字、可一键来回切；模型台连续 24h 无回归且至少一项指标优于 static。

---

### V3 网络：一句话操控防御 + 受控攻击

> **现状**：感知很厚（nflog / net_monitor / inet_diag / conntrack / `nft list`），
> 执行有 `nft_txn`（预检 → 应用 → 抽查 → 留回滚凭据，W78 新增）+ netadmin 七件。
> **缺的是中间那层**：意图编译 + 命中反馈 + 内核判决面。

| # | 条目 | P | 内核影响 |
|---|---|---|---|
| V3.1 | **意图 ↔ 规则双向编译**：自然语言 → nft 规则集（带预检/回滚）；反向：现网规则 → 人话摘要（AI 必须能解释自己改了什么） | P0 | 零重编 |
| V3.2 | **命中观测闭环**：`nflog_dump` → 规则命中计数 → 自动降级/升级/告警。**W78 两块新零件第一次拼成闭环，成本最低、效果最直观** | P0 | 零重编 |
| V3.3 | **进程级禁网**：LSM `socket_connect`/`socket_sendmsg` hook（现在完全没有） | P1 | 内核 C 代码 |
| V3.4 | **nfqueue**：把包交给 AI 逐包判决 —— "智能防火墙"和"静态防火墙"的分界线 | P1 | `+CONFIG_NETFILTER_NETLINK_QUEUE` |
| V3.5 | **conntrack 事件流 + 攻击链关联**：`AIKernel/security/ai_audit.c` 已有 `(pid,类型序列)` 雏形 | P2 | 零重编 |
| V3.6 | **靶场攻击面（真实可用，默认关闭）**——见下 | P2 | 依赖 V3.3 |
| V3.7 | **次级缺口**：tc class/filter 精细整形、WireGuard、策略路由 `rule` | P3 | 零重编 |
| V3.8 | **XDP 明确不做**：`XDP_SOCKETS`/`NET_CLS_BPF` 未编。XDP 是吞吐武器，不是智能武器；"AI 决定、内核执行"架构里边际价值最低 | — | — |

#### V3.6 靶场攻击面（按"可关但必须真能用"设计）

**设计原则（C2 的落地）**：攻击能力**真实存在、开启即真能用**，不做阉割桩；
但默认关闭，边界由**内核 + 网络双重强制**，不靠"记得别用"。

| 层 | 内容 |
|---|---|
| 能力 | 报文构造/注入（raw socket；1. sandbox 现已保留 `CAP_NET_RAW`）、端口与服务扫描、流量重放、协议模糊测试、攻击链编排 |
| 默认态 | `range.enabled=0`，工具表里存在但调用即返回"未启用 + 如何启用"（不是缺失） |
| 启用 | 需 D3 显式授权（授权者确认），授权带 TTL（默认 30 分钟），过期自动关 |
| 边界 1（网络） | 只能打到指定 netns 靶场网段；出靶场的包被 nft 默认拒 |
| 边界 2（内核） | V3.3 的 LSM socket hook 按 workspace 标签硬拦：非靶场标签的进程，`socket_connect` 到靶场外直接 `-EPERM` |
| 审计 | 每一次构造/发送/payload 全文进 audit.log，不可关闭 |
| 判据 | 靶场内跑通一条完整链（发现 → 构造 → 注入 → 验证影响）；靶场外同一工具被硬拦且留审计。**两条都要有证据** |

**为什么这么设计**：这东西一旦进了主机侧又没边界，任何人只要能让 AI 误判意图，就能拿它打东西——
这恰好是你那条"安全是防意图被篡改/注入/伪造"的红线要防的事。能力给你，笼子也给你，笼子由内核焊死。

---

### V4 APP：接入前画像 + 让 AI 操控它

> **现状最薄**：只有 `.desktop` 解析器；ELF/依赖/capabilities 分析**全仓零命中**；
> "桌面"是 web demo，`/api/apps/launch` 自述"未启动宿主进程"。

| # | 条目 | P | 依赖 |
|---|---|---|---|
| V4.1 | **静态画像**：ELF 头/flags、动态依赖、符号、`getcap`/xattr capabilities、`.desktop`（Exec 参数、autostart、sandbox 字段）、包来源与签名 → "这个 APP 要什么" | P0 | 无 |
| V4.2 | **动态画像**：在 V1 工作区里跑一次，用 **fanotify（#60 刚开）+ proc connector + net_monitor** 记录它**实际**碰了什么 | P0 | V1.1 |
| V4.3 | **差集风险报告**：要的 vs 用的 vs 偷偷碰的 → 风险分与放行条件 | P1 | V4.1/V4.2 |
| V4.4 | **控制面适配器**：四种 backend（CLI / HTTP / dbus / AT-SPI），**CLI + HTTP 先落地**，dbus 次之，AT-SPI 等真桌面 | P1 | 无（AT-SPI 除外） |
| V4.5 | **画像结论 → 自动策略**：生成 V1.4 的 LSM 规则 + 路径白名单，一条命令收口 | P2 | V1.4 |
| V4.6 | **真 GUI 操控**：硬依赖 W84 真桌面，不提前承诺 | P3 | S5 |

**判据**：一个真实 APP 出静态+动态差集报告；Agent 驱动一个 CLI APP 完成一次完整任务（不是演示）。

---

### V5 硬件：不识别/不兼容时 Agent 强行兼容

> **现状是零**：`AIKernel/` 里 `usb_`/`pci_`/`modalias` 零命中，无 `driver_override`/`new_id`/`bind`。
> **两个好消息**：W78 把 **KOBJ_UEVENT 接通了**（modalias 拿得到）；`MODULE_SIG` 未开 + `MODULES=y`
> （不签名也能载任意 `.ko`）；`HOTPLUG_PCI=y`。

| # | 条目 | P | 说明 |
|---|---|---|---|
| V5.1 | **设备身份**：uevent modalias → 精简 `pci.ids`/`usb.ids` + 类别推断（网卡/存储/输入/显示） | P0 | 无此层后面全是瞎猜 |
| V5.2 | **绑定控制面**：`new_id` / `driver_override` / `bind` / `unbind` / `uevent` 重放 | P0 | 现在是零写入面 |
| V5.3 | **四级递进流水线**：已在树驱动 `new_id` → `driver_override` 强绑 → 通用类驱动（uinput/vfio/usb-storage）→ 参数 quirk；每级都"验证 + 失败回滚" | P1 | — |
| V5.4 | **异步任务 + 进度**：他说"时间久一点"是对的 —— 必须是后台任务（进度/日志/可取消），不能是阻塞的工具调用 | P1 | 否则一次尝试卡死会话 |
| V5.5 | **风险梯度：USB 先行，PCI 后行**。绑错 USB 最坏一次 reset；绑错 PCI 可能让总线挂死（AER/reset storm）。第一版只放 USB | P2 | — |
| V5.6 | **固件/微码**：`request_firmware` 路径（现在零 hook） | P3 | — |
| V5.7 | **兼容知识库**：每次成功/失败入 SME，形成"这台机器上什么设备吃什么驱动"的长期记忆 | P3 | — |

**判据**：一个无驱动 USB 设备被强绑且功能可用；故意绑错时能回滚到原状态且总线不挂。

### V6 应用兼容：跑不起来的应用，由 AI 生成适配器

> **现状是零**。V5 解决"硬件不认"，V6 解决"应用跑不起来"。
> 核心判断：**适配器是数据，不是代码** —— AI 产出的是规则 + 补丁集 + 行为契约，应用本体不动。

| # | 条目 | P | 说明 |
|---|---|---|---|
| V6.1 | 分层：L0 环境适配（路径/环境变量/依赖重定向）→ L1 ABI 翻译（binfmt_misc / 系统调用翻译 / seccomp 白名单）→ L2 运行时隔离（工作区自带 rootfs 与库）→ L3 行为代理 | P0 | 第一版只做 L0 + L2 |
| V6.2 | 适配器格式：声明式清单 + 规则 + 可选补丁集；可回滚、可审计、可入 SME | P0 | 禁止直接改应用二进制 |
| V6.3 | 行为契约：AI 先生成"预期行为"（syscall 轨迹 / 输出 / 性能基线），适配器只有契约全过才算合格 | P0 | 防"把 ENOSYS 包装成成功" |
| V6.4 | 内核级抓手：binfmt_misc 注册、mount ns 视图、seccomp 翻译层 | P1 | 相对 Wine/Proton 的差异点 |
| V6.5 | 生命周期：探测 → 生成 → 沙箱试跑 → 契约验证 → 落库 → 升级失效检测；后台任务、可取消 | P1 | 不能阻塞会话 |
| V6.6 | 法律与供应链边界：只对开源/许可证允许的应用做补丁；闭源只做 L0–L2 代理 | P2 | 不做"二次开发闭源软件" |

**判据**：挑一个在本系统上装不上的真实应用，AI 在 workspace 里生成适配器并跑通、行为契约通过；人为破坏契约后适配器自动判不合格；全过程 lease + 审计 + 回滚。

---

## 5. 存量任务

### S1 安全 / 授权（9 条：P0×1 P1×2 P2×4 P3×2）

- [P0] **B-098 仓库历史泄露 sudo 密码**（`w6i-tools/build-iso.sh:109`，自首个提交 `5c66793` 起公开，alpha.11/12/13 三个 tag 均带）→ **已决定：立即改密 + `git filter-repo` 清洗 + 重打三 tag + force push + 重建本地镜像 + 全历史扫描复验**
- [P1] B-044 执行中的 D3 外部命令不能强制中止/回滚，只拒撤销后的后续动作
- [P1] B-075 cloud API key 明文，需轮换 + 受限 secret store
- [P2] B-045 root AI 可自签租约（`python3`/`apt` 任意代码通道），路径黑名单挡不住 → 需独立 Broker
- [P2] B-046 租约无密码学签名；live 指纹 inode/size/mtime 可漏检，TOCTOU 仍在
- [P2] B-049 gate 审计顺序错位：先记 ALLOW 后拒
- [P2] B-053 8091 桌面控制面无鉴权，本机任意 uid 可调窗口/输入/剪贴板/截图
- [P3] B-051 非 root 同 UID 可改自己的 `audit.log`，缺 append-only/远程审计
- [P3] B-050 `ai_policy_gate_reason` 仍保留 assume_yes 旧语义

### S2 语义化全知 / 工具面（8 条：P1×2 P2×2 P3×4）

- [P1] B-036 97 对象读路径 96.9%，但**结构化+语义仅 70.1%、typed 仅 10.3%**，33 缺口（P1 级 13 个）
- [P1] B-037 生产 VM 缺 16 个注册命令二进制（ethtool/conntrack/smartctl/quota/pvs/vgs/lvs/aa-*/traceroute/setquota；crontab 已由 W78 移除白名单消解）
- [P2] B-047 D4 工具未进注册表（useradd/visudo/grub），`lease_request` 工具未实现
- [P2] 缺服务编排语义化：无 `service_enable/disable`；无"出厂服务拓扑"语料
- [P3] exec 白名单缺 lsof/dig（出厂无二进制）/nc/openssl s_client/dbus-send
- [P3] 无文件编辑通道（读→改→diff→W1 写回），只有 tee 整覆盖 + sed
- [P3] 无 `ai doctor` 七项自检、无 `ai reset` 出厂重置
- [P3] 仍是单 root 账户模型，AI 的 wheel/default 档位没有真实用户可服务

### S3 智能 / 组合 / 记忆（7 条：P1×2 P2×3 P3×2）

- [P1] 组合与技能引擎整波未开始（技能格式、录制/重放、计划引擎、多智能体编排、≥20 内置技能、重放≥90%）
- [P1] B-076 任务类别路由未做：现在只有 `[route] prefer_local` 单开关
- [P2] B-088 记忆演化闭环未做（摘要→SME→下轮注入；去重/冲突/置信衰减）；"当前会话事实优先"需加固
- [P2] 事件网关未收口：六条流各自成工具，没做去重/分级/按相关性注入会话
- [P2] B-074 50 场景库双口径期望未定（离线正确算不算通过）
- [P3] 六段组合语法显式化 + "语料先行"元能力
- [P3] ML 决策三元组采集器（为插件训练攒数据）

### S4 工程化 / 发布 / 运维（12 条：P0×1 P1×1 P2×2 P3×8）

- [P0] **longterm 权威文档滞后一个版本**：`MASTER-PLAN.md`/`README.md`/`BUGS.md` 仍写 alpha.12、缺 B-097/B-098〔L1 侧〕
- [P1] B-039 无 CI、无可复现构建、无产物签名
- [P2] 混沌周 / 72h soak 未做（模型/SME/磁盘/沙箱/更新故障 + 20 并发）
- [P2] beta.0 门禁未采集（M15–M18）
- [P3] B-018 trace 目录只留约 20 个文件，长会话训练数据轮转/归档策略未定
- [P3] B-014 trace schema 无 `status` 字段；B-023/B-024 SME `total_hits=0`
- [P3] 工程债：3 个 `.pre-w6kfix` 备份、`.o/.cmd` 未出源码树、`vmlinux.unstripped`(114MB) 保留策略未成文
- [P3] Kconfig 三组符号（`AI_AGENT`/`AIKERNEL_AGENT`/`AIKERNEL`）未合并；`/proc/aikernel` 与 `/proc/ai/status` 重复页未删并
- [P3] B-066 工厂 payload 18MB 未压缩（static icons 11MB + wallpapers 6.8MB）
- [P3] `tests/tls_test_certs.h` 含 5 个测试私钥（待定是否改运行时生成）
- [P3] 服务自愈未统一 `Restart=on-failure`+`RestartSec`；网络无持久化声明面
- [P3] REPL `tools` 列表 Channel 列渲染 "unknown"（JSON 内正常）

### S5 桌面（4 条：P1×1 P2×1 P3×2）

- [P1] B-052 真 OS 桌面未开始：窗口/应用是服务端虚拟状态，不启动宿主进程/WM
- [P2] 四单点：截图 503、power 501、Playwright/chromium 未打包、8091 停服即不可用（B-054/055/056/065）
- [P3] B-067 出厂真实 `.desktop` 应用为 0，51 件 catalog 全 `virtual=true`
- [P3] B-069 `aikdesk` 固定 UID/GID 998

### 长线（不在 W79–W86，单独排队）

内核裁剪 profile（DRM_I915/SND/WLAN/KEXEC/CRASH_DUMP ≈ −3~5MB）· aikd 事件网关 + Parquet 管道出厂 ·
"记忆即世界模型" · 真机硬件启用（休眠/Wi-Fi/GPU/电源）· 签名 A/B + Secure Boot · 插件/SDK + 能力插件 ABI ·
阶段二三（万物插件化 / 训练生态）· 语料版本化通道 · 两树合并与桌面技术栈的最终选型

---

## 6. 波次总表

**版本与 ISO 规则（吸取 W78 教训）**：ISO 只在"内核或出厂 rootfs 变化"时重打；
纯 agent 工具迭代走服务级部署（`deploy_*_vm_remote.sh` 模式，boot_id 三验、零重启）。
每 2 波至少一个可部署版本点。

| 波次 | 主线 | 内核 | 交付形态 |
|---|---|---|---|
| **即时** | B-098 清洗；B-097/098 补账本；longterm 文档回填 alpha.13；L1 上线后文档整理 | 否 | 仓库 + 文档 |
| **W79** | V1.1+V1.2 持久工作区；V2.1–V2.3 双调度台骨架 | 否 | 服务级部署 |
| **W80** | **一次重编解锁五件**：OVERLAY_FS + LSM 标签/socket hook + nfqueue + BPF_LSM + BPF loader | **是** | **新 ISO** |
| **W81** | V3.1/V3.2/V3.5 网络闭环 + V3.6 靶场攻击面 + V4.1–V4.3 APP 画像 | 否 | 服务级部署 |
| **W82** | V4.4/V4.5 APP 控制面 + V5.1–V5.4 硬件兼容 | 否 | 服务级部署 |
| **W82B** | V6 应用兼容试点（L0 环境适配 + L2 运行时隔离；适配器即数据） | 否 | 服务级部署 |
| **W83** | V2.4–V2.7 ML 调度台 + scx 试点；V1.5/V1.6 工作区快照与遥测 | 否 | **新 ISO** |
| **W84** | S4 CI/可复现/签名 + 混沌周 | 否 | 服务级 |
| **W85** | S5 真桌面（W84 原计划） | 否 | 新 ISO |
| **W86** | S2 语义化补口（33 缺口）+ S1 剩余安全 | 否 | 服务级 |
| **W87** | S3 组合与技能引擎 + 记忆闭环 | 否 | 服务级 |
| **beta.0** | 门禁 M15–M18 采集 | 否 | ISO + 文档 |

**排序理由**：**工作区是其余四项的地基** —— APP 画像要跑在工作区里，硬件兼容要能回滚到工作区，
攻击原语只能关在隔离区里。调度台可完全并行，所以放同一波。

---

## 7. 波次详细定义

### 7.0 每波收尾固定四件事（不许跳）

1. **CI 碎片**：本波新增的每一条硬事实（工具数/通道数/参数数/配置项），同步进 `tests/run_all` 的断言。
   目标是 W86 之前把"文档计数 vs 注册表"这类漂移做成 CI 红色（B-039 的分步偿还）。
2. **文档回填**：本文件 §2 加一行的同时，改掉所有被推翻的旧论断（W78 的教训：`SYSTEM-ARCHITECTURE.md`
   的 6 条"已知限制"被 W78 推翻后没人回头改）。
3. **事实口径核对**：跑一遍 §10 的核对脚本，任何不一致先修再进下一波。
4. **回滚演练（C7）**：本波每个新增的高危动作，必须现场演示一次"失败 → 回滚 → 恢复原状"，
   录进 `evidence/`。**设计上有回滚路径不算过，要真跑过一次。**

### W79 — 工作区 v0 + 调度台骨架（零重编）

- **交付**
  - `workspace` 新通道 6 件（V1.1）：`workspace_create/list/inspect/run/destroy/quota`
  - 声明式拓扑解析（V1.2）：键值或 JSON 入参，落到 mount ns + cgroup v2 + 路径白名单
  - 调度旋钮补到 ≥10（V2.1）：`cpu.weight`/`cpu.max`/`io.weight`/`io.max` 新增
  - `sched.mode` 开关 + 参数集快照 + 一键回滚（V2.2）
  - A/B harness（V2.3）：3 档负载 × 4 指标，输出对照报告
  - 新通道要改 **6 处**（`gen_registry.py` / `tool_registry.h` / `tool_registry.c` / `executor.c` /
    `cmd_ask.c` / `cmd_tools.c`），另加两处防呆锚点（`EXPECTED_TOOL_COUNT` / `EXPECTED_TOOL_NAMES` 及 SHA）
- **判据**：`workspace_create(size=512)` → `run` 里跑命令 → `destroy` 后 `.img` 存在且可重新挂载；
  两调度台各有数字且可一键来回切；`audit --check` PASS；`run_all` 全绿
- **风险**：中低。loop 设备泄漏与 cgroup 残留是主要失败模式 → 必须做 destroy 的幂等与残留扫描

### W80 — 一次重编解锁五件（**本波是 W78 之后第二次"一编解一串"**）

- **config diff**（预计 40–50 行）
  - `+CONFIG_OVERLAY_FS`（V1.3）
  - `+CONFIG_NETFILTER_NETLINK_QUEUE`（V3.4）
  - `+CONFIG_BPF_LSM`（BPF 策略线）
  - `+CONFIG_CGROUP_BPF`（可选顺手：cgroup 级 BPF 钩子）
  - 不动：`XDP_SOCKETS` / `NET_CLS_BPF`（§V3.8 已定不做）
- **内核代码**
  - LSM：`task_struct` 标签（或 cgroup id 复用）+ 规则维度扩展（路径前缀/操作类型/标签）
    + 新增 `socket_connect` / `socket_sendmsg` / `inode_permission` hook（V1.4 / V3.3）
  - `lsm=` 多令牌问题（B-097）：修 `security/security.c` 的令牌解析，或明确维持单令牌策略（二选一，写进结论）
- **用户态**
  - BPF loader：最小可用加载器（`bpf()` 系统调用直连，或引 libbpf）+ 程序注册/校验/卸载 + 审计
  - 第一个 BPF 程序：一个能实测生效的最小 LSM 程序（证明链路通，不是玩具）
- **判据**：工作区进程被内核强制禁网（不靠 netns 也能拦）；overlay 工作区秒级创建；
  nfqueue 能把包交用户态并返回 verdict；一个 BPF LSM 程序 load 后策略真实生效；
  qemu 四套件全绿；16 个 `.ko` 与新内核版本号一致（W78 踩过这个坑）
- **风险**：高。内核重编 + BTF 变化会导致 `.ko` 全量失效（W78 已踩）；LSM hook 新增会影响所有进程，
  必须默认放行 + 空规则表验证零回归

### W81 — 网络闭环 + APP 画像

- **交付**
  - V3.1 意图 ↔ 规则双向编译（自然语言 → nft 规则 → 预检 → 应用 → 回滚；规则 → 人话）
  - V3.2 `nflog_dump` → 命中计数 → 自适应动作（告警/升级/降级）
  - V3.5 conntrack 事件 + 攻击链关联
  - V3.6 靶场攻击面（默认关 + D3 + netns 边界 + LSM 硬拦 + 全审计）
  - V4.1 静态画像器 / V4.2 动态画像（fanotify + proc connector + net_monitor）/ V4.3 差集报告
  - V1.7 工作区网络（netns + veth + 默认拒出站）
- **判据**：一句话下发规则 → 命中 → 自动响应，全程有回滚凭据；靶场内跑通完整攻击链且靶场外被硬拦；
  一个真实 APP 出"要的 vs 用的 vs 偷偷碰的"三栏报告
- **风险**：中。攻击面是本波最大风险点 → 边界测试必须先写、先过，再放能力

### W82 — APP 控制面 + 硬件兼容

- **交付**
  - V4.4 控制面适配器（CLI / HTTP 先行，dbus 次之，AT-SPI 留接口）
  - V4.5 画像结论 → LSM 规则 + 路径白名单自动生成
  - V5.1 设备身份（uevent modalias → ids 库 → 类别）
  - V5.2 绑定控制面（`new_id`/`driver_override`/`bind`/`unbind`/`uevent`）
  - V5.3 四级递进流水线 + V5.4 异步任务与进度
  - V1.8 `aik-sandbox` 收敛为 workspace backend
- **判据**：Agent 驱动一个 CLI APP 完成完整任务；一个无驱动 USB 设备被强绑并功能可用，
  故意绑错能回滚且总线不挂
- **风险**：中。设备绑定不可预测 → 全部在 qemu + 独立测试机先跑；第一版只放 USB

### W82B — V6 应用兼容试点（L0 + L2）

- **交付**
  - 适配器格式 v0：`adapters/<app>.toml`（目标架构/依赖/环境变量/路径映射）+ `rules/`（L0 规则）+ 可选补丁集
  - L0 执行面：路径重映射、环境变量注入、依赖库重定向（全部落在 workspace 的 mount ns 内）
  - L2 执行面：workspace 内自带 rootfs/库，不污染宿主；失败自动回滚
  - 行为契约 v0：采集"预期 syscall 轨迹 + 输出 + 耗时"，契约不过即判不合格（禁止成功假象）
  - 探测 → 生成 → 试跑 → 契约验证 → 落库，全流程可取消、有进度
- **判据**：一个真实装不上的应用跑通且契约全过；破坏契约后自动判不合格；`run_all` 全绿、审计链完整
- **风险**：最高风险是"看起来成功了" —— 契约必须包含负向用例；闭源应用只做 L0/L2，不碰二进制

### W83 — ML 调度台 + scx

- **交付**
  - V2.4 数据采集 → 特征表；V2.5 离线训练；V2.6 用户态 governor（带硬边界）
  - V2.7 scx BPF 调度器试点（用 W80 的 loader）
  - V1.5 工作区快照/克隆；V1.6 每工作区遥测聚合
- **判据**：模型台连续 24h 无回归且至少一项指标优于 static；scx 调度器能加载、接管、卸载回 EEVDF
- **风险**：中。ML 震荡 → 只做参数级、硬边界、随时可回 static

### W84–W87 — 存量偿还

按 §6 表格顺序；每波沿用 §7.0 固定动作。W84 把 CI 做成真门禁（不是断言碎片），W85 真桌面，
W86 语义化 33 缺口 + 剩余安全，W87 组合引擎 + 记忆闭环。

---

## 8. 风险登记册

| 风险 | 影响 | 缓解 |
|---|---|---|
| 内核重编导致 `.ko` 版本漂移 | 出厂 modprobe 全失败（W78 已踩一次） | 内核一变，16 个模块全量重编 + `depmod` + ISO 全量 qemu 四套件 |
| LSM 新 hook 影响所有进程 | 系统级回归，可能起不来 | 默认放行 + 空规则表零回归验证 + qemu 先跑 |
| 设备强绑挂死总线 | 机器不可用 | 只做 USB 第一版；先在 qemu/测试机；强制回滚路径 |
| 攻击面被误用/意图注入 | 主机被当作攻击源 | 默认关 + D3 + netns + LSM 硬拦 + 全审计；边界测试先于能力落地 |
| ML 调度震荡 | 性能反而下降 | 参数级 + 硬边界 + 随时回 static + A/B 可测 |
| 31 天不重启的生产 VM 承载试验 | 生产中断 | 只走 A/B（90s 自动回滚）；破坏性演练只在 qemu |
| 文档再次多口径 | 决策依据失真 | §7.0 固定动作 + §10 口径表 + CI 断言 |
| 并发受限导致波次拖长 | 进度不可控 | 每波 ≤2 路并行；主会话承担关键路径（W78 验证过） |

---

## 9. 文档治理（L1 回来后执行，本地镜像不删）

**合并后归档**（`longterm/archive/`）：
- 三篇根调研（总路线 / 无桌面对标 / 系统完整性）—— 待办已全部并入本文件
- `reports/ALPHA10-*.md` 7 份 —— 被 alpha.11/12/13 取代
- `FINAL-REPORT.md`（alpha.9 验收）
- 根目录 `SYSTEM-ARCHITECTURE.md`（348 行，快照 162/14）→ 以 staging 207 行版为基线合并后归档
- `MASTER-PLAN.md` / `README.md` 的"下一步"章节 → 由本文件取代；两个文件保留但只留指针

**删除重复副本**（逐字节相同，md5 亲测）：
- `reports/W76.md` = `fix-w76/W76.md` = `fix-w76/reports/W76.md`
- `reports/W76-DESKTOP.md` = `fix-w76/W76-DESKTOP.md` = `fix-w76/docs/W76-DESKTOP.md`
- `reports/W76-MATRIX-PATCH.md` = `fix-w76/…` ×2
- `work/w77/W77E-DESIGN.md` = `reports/W77E-DESIGN.md`；`W77D-DESIGN-ADDENDUM.md` 同

**保持现状**：`AIKernel_Docs/` 13 份（已冻结，只补 FREEZE.md 的 182/16 数字）；
`BUGS.md`（账本，补 B-097/B-098）；`reports/W6x–W7x`（历史证据）

---

## 10. 事实唯一口径

| 事实 | 唯一值 |
|---|---|
| 发布基线 | **`0.1.0-alpha.14.0` / 内核 `6.18.39 #61` / 197 工具 · 19 通道 · seed 214 / ISO `2f2c6cde`** |
| **main 分支（B-117/W82B 后，未发版）** | 230 工具 · 26 通道 · seed 247；`run_all` 59/59；仓库 `ce43077`；内核 **#62**（`a667e916`，19,497,984 B） |
| 工作树 | `ce43077`（B-117/W82B 收口）；`run_all` **59/59**；audit PASS(230/9/247) |
| **alpha.13.0 基线（上一版）** | 内核 #60 / 182 工具 · 16 通道 · seed 199 / ISO `ab6a98e7` |
| 内核 | `6.18.39 #60`，bzImage `026e33b75af0661d5a8f9313414abe51`，19,305,472 B |
| 内核可控参数 | 27 个 ACT 动作（`register` 24 + `register_ex` 3） |
| overlay | 152 个 `.c` = 145 active / 7 dormant |
| in-kernel 规模 | 19,332 行 `.c` + 9,058 行 `.h` |
| ISO（发布版） | `2f2c6cde7fea1618d2af1f1d5205d9cc`，753,551,360 B（alpha.14.0）；上一版 `ab6a98e7`，752,271,360 B |
| 仓库（发布版） | main `0e3b2e1`；alpha.11/12/13/14 四个 tag 均在（B-098 重写后）；W81 未发版、未打 tag |
| 测试 | `run_all` **59/59**；W78 qemu 6/6 · 8/8 · 58/58 · 15/15；W79 qemu 真内核两轮全 PASS；W80 qemu install 6/6 · diskboot 7/7 · contentcheck 58/58 · deskcheck 15/15；**W81 全部 live 证据跑在 L1 宿主 6.8（B-110）** |
| AI LSM | 3 hook / 64 规则槽 / 256 行为槽 / pid 单维匹配 |
| 未完成 | 存量 **50** 条（B-117 已闭、B-121 新开，总数不变）+ 愿景 **19** 条（37 − W81 8 − W82 7 − V6 第一版 3）+ 长线 9 条 |

---

## 11. 决策记录

| # | 决策 | 结论 | 日期 |
|---|---|---|---|
| D1 | 五愿景波次顺序 | **地基优先**：W79 工作区 + 调度台骨架 → W80 重编 → W81 网络+APP → W82 控制面+硬件 → W83 ML | 2026-10-30 |
| D2 | 存量任务排布 | **愿景优先**：存量压到 W84+；CI 拆成碎片塞进每波收尾（§7.0） | 2026-10-30 |
| D3 | BTF/BPF 路线 | **补 BPF loader + 开 BPF_LSM**，纳入 W80；不做 XDP | 2026-10-30 |
| D4 | B-098 密码泄露 | **立即改密 + filter-repo 重写历史 + 重打三 tag + force push** | 2026-10-30 |
| D5 | 攻击能力边界 | **能力必须真实可用，默认关闭；边界由内核 + 网络双重强制，不靠自律** | 2026-10-30 |
| D6 | V6 应用兼容形态 | **适配器即数据**：AI 生成规则/补丁集/行为契约，不改应用本体；只对开源应用做补丁；判据是行为契约而非"能跑起来"；W82 之后以 W82B 试点 | 2026-11-01 |

**仍待拍板**：
1. VM 内核 A/B 升级 #60 的时间点（qemu 已验无回归；生产仍 #59）
2. B-097 二选一：修 `security/security.c` 支持多令牌 `lsm=`，还是长期维持单令牌
3. V5.5 PCI 兼容是否进本版（默认只做 USB）
4. KVM overlay 4 文件 / serial-getty root autologin：留还是删
5. `tests/tls_test_certs.h` 的 5 个测试私钥是否改运行时生成

## 状态补记（2026-11-09）

> 主会话补记：ROADMAP 正文停在 11-01，以下为 11-02 之后各阶段一行结果；详情与证据位置见 `REFACTOR-PLAN.md`（=TASK-BOOK 副本）§11「状态」/ §12「下一步」。

- **T6 desktop**：✅ 完成（2026-11-03，tag `t6-desktop`，`9215de4`）——desktopd + dt 系列 ~11,000 行 C；七套向量 TCP 重放 229 步 / 1455 文件逐字节全绿；`run_all` 59/59；快照 `a6148ac0` 双份。（TASK-BOOK §11/§12）
- **T7 镜像整合**：✅ 完成（2026-11-04，tag `t7-image`，`2a3fd9d`）——四守护全 C、rootfs 无 python 三连 0 + ELF7 门、tar −59.6%；qemu 四阶段全绿（deskcheck 22/22 含 NRestarts=0）；ISO alpha.15.0 `04117cdf`；快照 `b4eff6ef` 双份。（TASK-BOOK §11/§12）
- **T8 Parquet 链**：✅ 完成（2026-11-06，tag `t8-parquet`，`62ba75f`，GitHub 已推镜像已 ff）——方案 A 保留 Parquet 兼容：as_snappy 299 行真压缩 + as_parquet 1,789 行 + as_pq_sink 497 行；差分 pyarrow 读回全等 + e2e v2 五分布轮对账 + 脏注入检出；快照 `719d1ade` 双份。（TASK-BOOK §11/§12）
- **K1 内核审计**：✅ 完成（2026-11-04，纯审计零代码改动）——`KERNEL-AUDIT-REPORT.md` 成册：High 3 / Med 5 / Low 11 / Info 13；干净面 fuzz 22k 零错、KUnit 57/57×2、soak 6.14h 294/294 零崩溃；K2 处置清单 8 项。（TASK-BOOK §11/§12）
- **K2 处置**：✅ 完成（2026-11-05，`k2-kernel-fixes` `18911ed` + `k2b-hardening` `a7be37d`）——三 High 修复 A/B 归零；nice 真根因=快照环恒空；K2c 出厂 alpha.15.1 ISO `d187b1c8`（#63）；快照 `bd804da7`/`a246e6f2` 双份。（TASK-BOOK §11/§12）
- **K3 AI 适配**：✅ 完成（2026-11-06，`k3-ai-adapt` `4f94016`，GitHub 已推镜像已 ff）——`I-TRACK-REGISTRY.md` 14 条（接 7/否决 2/再议 5）；aistreamd 六路事件流→SME 记忆、PSI 触发源（默认关=T5 向量逐位不变）、热插招建议流水线；出厂 ISO alpha.15.2 `d20ad3bf`（#64）；快照 `ecd41115` 双份。（TASK-BOOK §11/§12）
- **W-153（ISO alpha.15.3）**：✅ 完成（2026-11-07，`W153-REPORT.md`）——三件套：audit 校准（na=7 注出处）/ smartmontools 补件 DISK-03 / T8 默认开；四阶段 6/6+12/12+40/40+86/86 全绿；`run_all` 59/59 双跑互证；ISO md5 `17b2588d` 双份；soak24 25.87h 观察期 PASS。（TASK-BOOK §12）
- **T9 opencode C 化（occ）**：✅ **全线结项（2026-11-09，tag `t9-occ`）**——13 棒全过亲验（~21k 行 C：云对话/工具/TUI/绑定/出厂）；收口 commit `18c379a`+`4313b8b` 已推 GitHub，porcelain=0；出厂 ISO alpha.16.0 md5 `2156f635`；快照 `702d98cc` 三地一致；挂起项=T5 parity 环境阻塞补跑（命令在案）+ L1 aikernel-longterm 磁盘层故障待宿主侧检查。（TASK-BOOK §11/§12）
- 2026-11-09 深夜：三波全收口（K 轮 #65 v2/occ 债/UE/ISO alpha.16.1）+文档波（85 报告→14 FULL/INDEX）——详见 TASK-BOOK §11/§12 与 INDEX.md。
