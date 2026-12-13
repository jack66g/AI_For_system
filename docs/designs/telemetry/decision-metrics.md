# I10-METRIC-DESIGN —— 决策闭环第 4 步 outcome metric 体系设计

> 设计稿固定头部（2026-12-13 移位，R04 处置建议（验收通过）/ 合并对照表 decision-metrics 行）：本稿自工作区 `docs/architecture/telemetry/` 移入 `docs/designs/telemetry/`（AIF 专项设计稿）。移位时仅按 G4 把打版机/家目录前缀改为泛称（基线树、内核树、证据目录），其余正文一字未改；行内 file:line 引用为写作时实测。工作区原件保留原位，登记待工作区清理。


> 智能体：I10-METRIC 设计智能体（纯调查+设计，零代码改动）。
> 基线：L1 L1 工作树 `aikernel-repo-alpha11` @ `62ba75f`（实核 HEAD 一致，工作区 clean）；
> 内核 #62 内核源码树 `linux-6.18.39`（config 只读核实）。过程日志：`I10-PROGRESS.md`。
> 红线遵守：L1 只读；/run/aistreamd-soak24.*、8000 端口、aik-k3/soak24/、
> 仓库文件、.138 全程未碰。所有 file:line 本会话实读。

> **[2026-11-17 注]** 回填器 as_outcome 已于 11-09 实施（OUTCOME_ENABLED
> 默认 0）；成文基线 #62 滞后（现 f89fd83/#82），§5 验收口径仍为唯一依据。

> **2026-11-25 执行口径快照**。出厂内核冻结在 #82。该日 L1 主仓 `6175dbb` 的 factory
> 配置同时保持 `OUTCOME_ENABLED=0` 和 `DECISIONS_ENABLED=0`。AIF-05(a) 的 occ
> 审计已完成，内核账本、决策摄取与本册 §5 的七条出厂门仍归 AIF-05(b)–(f)。
> DEC-15 分三件登记：效果回填先过七门，摄取随 AIF-05，影子守护等 LT-6 收官数据。
> 11-09 mock 的方向一致性还应按 §5.2 的后续订正核对。

---

## 0. 一页结论

1. **outcome 口是"纯注记面"**：写 `<decision_id>,<outcome∈0..4>,<metric_delta>`
   → 改 decisions ring 内该记录的 3 个字段（`outcome/outcome_ts/metric_delta`，
   `ai_policy.c:419-456`）→ 发 cat18 type2 遥测 → 进因果链（chains/CSV）。**不进
   hitrate 分母、不改变任何内核行为**——与 I-TRACK 定级 C3（建议性）一致。
2. **回填率的度量锚点已在内核里**：execute 时 `outcome_ts` 恒为 0、初始 outcome
   只是**执行状态**（SUCCESS/PARTIAL/FAILED 按 executed/failed，`ai_policy.c:344-351`）；
   只有 outcome 口回填会置 `outcome_ts>0`。所以「回填率」可以精确度量：
   /proc/ai/decisions 中 `executed>0` 的记录里 `outcome_ts>0` 的占比。
3. **旋钮实数 28 个、7 个域**（不是 22/13）：GENERAL/VFS/INTERRUPT/LOCK/TIME/VIRT
   六域**零旋钮**。28 名中 #62 config 门控下 27 个 REAL、1 个 reserved
   （sec.seccomp）。逐旋钮 metric 表见 §3（全 28 行，每行给出今天可读的指标源）。
4. **任务书两处示例假设需纠正**（诚实）：`/proc/ai/latency` 是 AIKernel 决策路径
   自身的延迟（ns 级，`ai_procfs.c:276-291`），不是应用尾延迟——timeslice 的效果
   指标改用 PSI cpu some + 01.02 调度延迟遥测（run_delay_ns）+ taskstats；TCP 遥测
   （AI_EV_TCP 04.02）**无内核发射点**（仅测试引用）——RTT/重传导走
   /proc/net/netstat（TcpExt）+ INET_DIAG netlink，均为今天可读的既有面。
5. **回填器宿主=aistreamd**（K3c 已收 `AI_NL_EV_POLICY` 事件且 decision_id 原样
   透传；T8 parquet schema 已预留 outcome/outcome_ts 列）。新模块 `as_outcome.c`
   草图见 §4：事件→快照基线→窗口后读指标→写 outcome→审计。整体 C3，可选项
   「WORSE 自动 rollback」C4 默认关。
6. **验收**（§5）：回填率≥90%（outcome_ts 口径）、≥5 个 Tier-A 旋钮方向一致性
   ≥90%、无操作对照注入 PARTIAL 占比≥80%、SME 挂了不阻塞 outcome 写。
7. **I-10「再议→接」条件**（§6）：本表过审 + aistreamd 合入且工厂内核真协议
   EVENT 验证（K3C §9-1 遗留）+ Tier-A 预检通过 + 出厂默认关。

---

## 1. outcome 口语义（file:line 实读）

### 1.1 写口

| 面 | 事实 | 位置 |
|---|---|---|
| 节点 | `/sys/kernel/ai/policy/outcome`，0200 写-only，root + `ai_sysfs_cap_check()`（CAP_SYS_ADMIN） | `AIKernel/core/ai_sysfs.c:424-458`（attr 定义 :456-458） |
| 格式 | `sscanf("%llu,%u,%lld")` 三段：decision_id、outcome、metric_delta；输入缓冲 96B；尾部 \n/空格剥除 | ai_sysfs.c:432-446 |
| outcome 枚举 | `0=UNKNOWN 1=SUCCESS 2=PARTIAL（含被 clamp）3=FAILED（含被拒/回退）4=WORSE（量化恶化）`；>4 拒 -EINVAL | `ai_policy.h:44-48`，校验 ai_sysfs.c:447-448 |
| metric_delta | 原样存 s64，**内核不解释单位**（记录注释：「结果量化（延迟/吞吐/内存变化）」）→ 单位约定是回填器侧的文档义务（§3 表逐行给单位） | ai_policy.h:117-118 |
| 落地 | `ai_policy_outcome_update(id, outcome, delta)` | ai_sysfs.c:450 |

### 1.2 内核拿它做什么（ai_policy.c:419-456）

1. 校验 id≠0、outcome≤4；
2. decisions ring（4096 槽，`ai_policy.h:106`）内按 decision_id 定位：先查 64 槽
   id 缓存、未命中线性扫最近 4096 条（`ai_policy_ring_find_locked`，:381-417）；
   **找不到 → AI_ERR_NOT_FOUND → 写者收到 -ENOENT**（errno 映射
   `ai_types.h:56-79`）。后果：重启后 id 失效；环覆盖（>4096 条新决策）后失效；
3. 单临界区内改 3 字段：`outcome_ts=ktime_get_ns()`、`outcome`、`metric_delta`，
   并整条拷贝出 `chain_rec`；
4. 发**遥测 cat18 type2**（AI_CAT_AI / AI_EV_AI_OUTCOME：decision_id/outcome/
   delta）→ 遥测流（/proc/ai/telemetry + NETLINK SENSE）；
5. `ai_causal_chain_push(&chain_rec)` → 因果链 ring → /proc/ai/chains 与 CSV
   导出（chain_dir 口，I-13 已否决导出面本身）。

**不做什么**：不进 hitrate/attempts/hits（那是策略命中统计，
`ai_policy.c:163-176`）；不触发 rollback；不影响任何策略选择或参数——纯注记。
I-TRACK I-10 原验收口径「hitrate 曲线与 outcome 分布对得上」据此修正为
§5.5 的「hitrate 分母与回填器 armed 数对账」。

### 1.3 读回面（回填器与验收的观测点）

| 面 | 内容 | 位置 |
|---|---|---|
| /proc/ai/decisions（0400+CAP） | 每条含 `outcome_ts=… outcome=… delta=…`（最近在前）；**outcome_ts=0 ⇔ 从未回填** | ai_procfs.c:143-187（格式化 :143-160） |
| /proc/ai/chains（0400+CAP） | 同格式，最旧在前（训练样本序），仅含已 push 链的记录 | ai_procfs.c:204-244 |
| 遥测 cat18 type2 | decision_id/outcome/metric_delta 事件流 | ai_policy.c:442-449 |
| dmesg | `AIKernel: outcome decision=%llu outcome=%u delta=%lld`（每次写一行 pr_info） | ai_sysfs.c:452-453 |
| agent 工具 | `sysfs_write_policy_outcome`（gen_registry.py:323 登记、:841 工具面）——已定义无调用者 | user/ai-runtime/executor/gen_registry.py |

### 1.4 decision_id 从哪来（回填器的输入面）

- ACT（NETLINK）应答 ack 只有 `executed/hit/ai_err`，**不含 decision_id**
  （`ai_netlink.c:401-406`）；
- 两条现成路：① **EVENT 推送**——`ai_policy_execute` 尾部
  `ai_netlink_push_event(AI_NL_EV_POLICY, sev, decision_id, executed, param)`
  （ai_policy.c:369-378），aistreamd 已订阅并原样透传（K3C §2：
  `[kern] event policy decision_id=4711 executed=2 param=mm.swappiness`）；
  ② `/proc/ai/decisions` 尾条含全量 `id/domain/src/executed/data=`——task 旋钮
  `data[0]=pid、data[1]=value`、全局 `data[0]=value`（ai_control.c 策略
  handler 头注释与 :56-72 解析）。EVENT 不带 pid/domain → task 旋钮的 pid
  从 decisions 尾条反查。

---

## 2. 旋钮全表与域覆盖纠正

全树 `ai_control_register(_ex)` 共 **28 个唯一名、7 个域**（重复注册行是
config 分支的同一旋钮 REAL/reserved 两态）：

| 域 | 旋钮（注册点） |
|---|---|
| SCHED(1) | sched.nice、sched.affinity、sched.oom_score（core/ai_control.c:463-469）；sched.timeslice（sched/ai_sched.c:567）；ai.decision_sched（core/ai_decision.c:315） |
| MM(2) | mm.swappiness、mm.readahead、mm.thp、mm.reclaim_prio（mm/ai_mm.c:307-323）；ai.decision_oom、ai.decision_mm（ai_decision.c:313/317） |
| IO(3) | io.priority、io.bandwidth（io/ai_block.c:627-640） |
| NET(4) | net.cwnd、net.rto、net.qdisc、net.nftables（net/ai_net.c:718-755） |
| SECURITY(5) | sec.lsm_override、sec.seccomp（reserved）、sec.audit、sec.ws_label（security/ai_lsm.c:1848-1859）；ai.decision_inject（ai_decision.c:311） |
| POWER(6) | power.freq、power.cstate、power.wakeup（power/ai_power.c:409-420） |
| PROC(12) | proc.signal、proc.freeze、proc.rlimit（core/ai_proc_sampler.c:467-476） |

**口径纠正（对任务书与 I-TRACK I-9）**：「22 旋钮/13 域」是旧约数——a7be37d
（K3a 基线）同树实测也是 28 名；13 域中 GENERAL/VFS/INTERRUPT/LOCK/TIME/VIRT
**零注册旋钮**（policy/think 可对这些域出决策，但无 ACT 动作可命中，executed
恒 0 → 回填器按 §4 规则跳过）。#62 config（THP/NET_SCHED/NETFILTER/INET/BLOCK/
TRACEPOINTS/PSI 全 =y）下 27 个 REAL；唯一 reserved=sec.seccomp。

---

## 3. 逐旋钮 metric 表

约定：
- **窗口**：S=30s（任务级/确定性/读回类）；L=5min（全局/统计类，稳态需沉淀）。
- **方向**：`↗` 表示「指标变大=符合注入意图」、`↘` 反之；无向=纯读回验证。
  回填器按「注入前值 vs 注入值」推意图方向，本文表给「典型注入」的期望。
- **delta 单位**：写入 metric_delta 的量纲，逐行注明。
- **现状**：「可读」=今天既有内核面/标准 Linux 面能读到（本会话已在 L1 运行
  内核实测的标准文件：/proc/pressure、/proc/vmstat、/proc/net/netstat、
  /proc/1/schedstat 等）；「需场景」=指标可读但**必须有负载/构造条件**才有意义
  （回填器如实给 PARTIAL——无效果证据 ≠ 变好）；「需新增观测」=今天读不到，
  登记 K 轨，不造假。
- 分层：**Tier-A**=确定性读回/即时效果（验收方向一致性的主力）；
  **Tier-B**=统计窗口效果（需基线对照，噪声门槛必设）；**Tier-C**=场景绑定。

### 3.1 SCHED（5）

| 旋钮 | Tier | 效果指标（写入 metric_delta 的量） | 读取路径（今天） | 窗口 | 方向 | 现状 |
|---|---|---|---|---|---|---|
| sched.nice（-20..19，TASK） | A | 目标任务 cpu_delay 增量（ms）＋读回 nice | taskstats cpu_delay_ms（aistreamd 已周期采样，K3C §5.2）/proc/<pid>/stat 第 19 列读回 | S | 降 nice→delay↘ | 可读（需 CPU 竞争负载方见 delta，无竞争=PARTIAL） |
| sched.affinity（单 CPU，TASK） | A | 读回 Cpus_allowed_list＋目标任务落核：/proc/<pid>/stat 第 39 列(processor) 分布熵→0；旁证 /proc/schedstat per-cpu | /proc/<pid>/status、/proc/<pid>/stat、/proc/schedstat | S | 无向（读回+落核一致） | 可读 |
| sched.oom_score（-1000..1000，TASK） | C | 读回 /proc/<pid>/oom_score_adj；效果=受控 OOM 场景下目标任务存活（AI_EV_OOM 02.09 遥测/dmesg oom-kill 行） | /proc/<pid>/oom_score_adj；/proc/ai/telemetry；dmesg | S | 加大 adj→被杀概率↗ | 可读；**效果类需场景**（须诱导 OOM），无场景时只回读回=PARTIAL |
| sched.timeslice（1..1000×0.1ms，全局 EEVDF base slice） | B | PSI cpu some avg10 差（厘=×100 整数）；辅：01.02 调度延迟遥测 run_delay_ns 分布、/proc/ai/sched/stats context_switch_calls 速率差 | /proc/pressure/cpu；/proc/ai/telemetry（01.02）；/proc/ai/sched/stats；读回 /sys/kernel/ai/stats/ai_actions `sched_base_slice_ns` | L | 大 slice→切换率↘吞吐↗尾延迟↘（工作负载相关，**方向由注入意图定义**，回填器按意图判） | 可读。**注意：不是 /proc/ai/latency**（那是决策路径自身延迟，ns 级，与调度尾延迟无关） |
| ai.decision_sched（0/1） | A | 开启后 AIKernel 自产调度决策速率：decisions_total 差＋/proc/ai/sched/stats `pick_next_ai_changed` 差 | /sys/kernel/ai/stats/decisions_total；/proc/ai/sched/stats | S | 0→1→自产决策↗ | 可读（需可触发场景） |

### 3.2 MM（6）

| 旋钮 | Tier | 效果指标 | 读取路径（今天） | 窗口 | 方向 | 现状 |
|---|---|---|---|---|---|---|
| mm.swappiness（0..100，默认 60） | B | PSI memory some avg10 差（厘）；辅：/proc/vmstat pswpin/pswpout、pgscan/pgsteal 速率差 | /proc/pressure/memory；/proc/vmstat；读回 /proc/ai/control `current`（走内核门控访问器，**不落 /proc/sys/vm/swappiness**，ai_mm.c:49-63） | L | 降 swappiness（有 swap 压力时）→memory some↘ | 可读（需内存压力负载；无压力=PARTIAL） |
| mm.readahead（0..4096 KB，全 bdi） | B | 顺序读吞吐差（KB/s，工作负载侧）＋vmstat pgmajfault 速率差＋PSI io some 差 | /sys/class/bdi/*/ra_pages 读回（标准 sysfs）；/proc/vmstat；/proc/pressure/io | S/L | 大 ra→顺序读吞吐↗ majfault↘ | 可读（需顺序读负载） |
| mm.thp（0/1/2=never/madvise/always） | A/B | /proc/vmstat `thp_fault_alloc`+`thp_cow_fault` 速率差；辅：PSI memory、02.03 缺页遥测 | /sys/kernel/mm/transparent_hugepage/enabled 读回（标准）；/proc/vmstat | L | always→alloc 速率↗；never→↘ | 可读 |
| mm.reclaim_prio（0..100→vfs_cache_pressure） | B | /proc/ai/vfs/stats `dentry/inode hitrate` 差（permille 点）＋02.04 回收遥测（nr_scanned/nr_reclaimed/priority）速率差 | 读回 /proc/sys/vm/vfs_cache_pressure＋/sys/kernel/ai/stats/ai_actions `vfs_cache_pressure`（ai_sysfs_stats.c:144/155）；/proc/ai/vfs/stats；遥测（ai_mm_telemetry_reclaim.c:28-46） | L | 低压力值→缓存命中↗ 回收↘ | 可读（语义=vfs_cache_pressure，ai_mm.c:78-90 注释自证） |
| ai.decision_oom（0/1） | C | decisions_total 差＋AI_EV_OOM（02.09）事件差 | /sys/kernel/ai/stats/decisions_total；/proc/ai/telemetry | S | 0→1→自产 OOM 决策↗ | 可读（效果需内存压力场景） |
| ai.decision_mm（0/1） | C | decisions_total 差＋02 域遥测速率差（cat=2） | 同上＋遥测流 | S | 0→1→自产 MM 决策↗ | 可读 |

### 3.3 IO（2）

| 旋钮 | Tier | 效果指标 | 读取路径（今天） | 窗口 | 方向 | 现状 |
|---|---|---|---|---|---|---|
| io.priority（0..7 IOPRIO 编码，TASK） | A/B | 目标任务 blkio_delay_ms 增量（ms）＋PSI io some 差（厘）；读回 ioprio | taskstats blkio_delay_ms（aistreamd 已采样）；/proc/pressure/io；读回 /proc/ai/control `current`（io_block_ioprio_read 已注册读回，ai_block.c:633-635）＋ioprio_get 系统调用（ionice 同源） | S | 提优先级（小编号）→delay↘ | 可读（需 IO 负载） |
| io.bandwidth（0..100→bdi max_ratio） | B | /proc/vmstat `NrDirty`/writeback 速率差＋03.05 磁盘统计遥测吞吐差；读回 max_ratio | 读回 /sys/class/bdi/*/max_ratio（标准 sysfs；ai_block.c:626-638 `ai_bdi_max_ratio_set` **真生效**——源内「接口预留」注释陈旧，本设计如实修正）；/proc/vmstat；遥测 | L | 低 max_ratio→脏页↗ 突发写吞吐↘（平滑） | 可读（需写负载） |

### 3.4 NET（4）

| 旋钮 | Tier | 效果指标 | 读取路径（今天） | 窗口 | 方向 | 现状 |
|---|---|---|---|---|---|---|
| net.cwnd（1..4096，ai_cca 钳制） | B | TcpExt 重传段速率差（段/s）＋INET_DIAG 每流 rtt/rttvar 中位差（us）；钳制命中数 | /proc/net/netstat `TcpExt:`（TcpRetransSegs 等，L1 实测可读）；每流 RTT=INET_DIAG netlink（`ss -ti` 同源；aistreamd 自持 RTNL socket 可直发，不依赖 ss 二进制）；钳制命中=/sys/kernel/ai/stats/ai_actions `cwnd_clamp_hits`（ai_sysfs_stats.c:142） | S | 小 cwnd→RTT↘ 重传↘ 吞吐↘（权衡，方向按意图） | 可读（需 TCP 流负载） |
| net.rto（1..10000ms） | B | TcpExt `TCPTimeouts` 速率差＋重传率差 | /proc/net/netstat TcpExt；读回 /proc/ai/control | S | 大 RTO→伪超时↘（高丢包链路）；真丢包恢复↘ | 可读（**需丢包场景**：netem/可控丢包，否则 PARTIAL） |
| net.qdisc（0=回滚/1=codel/2=fq/3=fq_codel） | A/B | 读回根 qdisc 名（RTNL RTM_GETQDISC dump，aistreamd 既有 RTNL 路径可发）＋TcpExt 丢段/重传差 | RTM_GETQDISC（tc qdisc show 同源内核面）；/proc/net/netstat；每流队列延迟无直接读面→见 §7 缺口 | S | fq→大流公平↗ 交互延迟↘（统计信号） | 可读（qdisc 级 per-flow 延迟分布**需新增观测**，已用 TcpExt 替代） |
| net.nftables（0/1，AIKernel 自有采集钩子开关） | A | `netfilter_pkts/bytes` 差＋遥测 04.05 速率差＋telemetry_emitted 差 | /sys/kernel/ai/stats/ai_actions `netfilter_hook/netfilter_pkts/netfilter_bytes`（ai_sysfs_stats.c:148-150）；/sys/kernel/ai/stats/telemetry_emitted | S | 0→1→采集↗ | 可读（效果=观测量本身，非性能——语义如实） |

### 3.5 SECURITY（5）

| 旋钮 | Tier | 效果指标 | 读取路径（今天） | 窗口 | 方向 | 现状 |
|---|---|---|---|---|---|---|
| sec.lsm_override（0/1） | C | `lsm_enforce` 读回＋规则命中遥测（cat08）速率差 | /sys/kernel/ai/stats/ai_actions `lsm_enforce/lsm_rules`；/proc/ai/lsm/rules；遥测 cat=8 | S | 0↔1 状态翻转读回 | 可读（**规则命中效果需探针场景**：触发规则匹配操作） |
| sec.seccomp（reserved，无 apply） | — | **无** | — | — | — | **如实标：不可注入生效**（ai_lsm.c:1851-1853 诚实降级 reserved），回填器固定 skip＋计数，不造假 outcome |
| sec.audit（0/1，默认 1） | A | `audit_capture` 读回＋`audit_gate_drops` 差＋cat08 遥测速率差 | /sys/kernel/ai/stats/ai_actions `audit_capture/audit_gate_drops`（ai_sysfs_stats.c:142-143）；telemetry_emitted | S | 关→cat08 流量↘ gate_drops↘ | 可读 |
| sec.ws_label（0..LABEL_MAX，TASK） | A | /proc/ai/ws_labels 出现该 pid 标签行（I-3 面，0444 可读零消费）＋sched/classify 相关性 | /proc/ai/ws_labels（security/ai_lsm.c:1008-1043，show:1019）；/proc/ai/sched/classify | S | 设标签→ws_labels 行↗ | 可读（I-3「再议」面顺带获得首个消费场景） |
| ai.decision_inject（0/1 总开关） | A | decisions_total 速率差（开启后自产决策出现） | /sys/kernel/ai/stats/decisions_total；读回 /proc/ai/control 与 /sys/kernel/ai/decision_inject 同源（ai_decision.c:311-312 注释） | S | 0→1→自产决策↗ | 可读 |

### 3.6 POWER（3）

| 旋钮 | Tier | 效果指标 | 读取路径（今天） | 窗口 | 方向 | 现状 |
|---|---|---|---|---|---|---|
| power.freq（0..10000→aiguard cap‱） | A/B | 实测频率：/sys/devices/system/cpu/cpu*/cpufreq/scaling_cur_freq 均值差（kHz）＋钳制请求计数差 | cpufreq sysfs（标准）；01.03 cpu_frequency 遥测（ai_sched.c 采样器）；/sys/kernel/ai/stats/ai_actions `aiguard_freq_cap_pct/requests/clamped`（ai_sysfs_stats.c:144-146） | S | 降 cap→负载下实测频率↘ | 可读（需 CPU 负载方见差） |
| power.cstate（0..10→PM QoS 退出延迟×100us） | B | cpuidle 驻留分布差：深态 time 差 | /sys/devices/system/cpu/cpu*/cpuidle/state*/{usage,time}（标准）；cstate 语义=cpu_latency_qos（ai_power.c apply 实读） | L | 低档（浅 C-state）→深态 time↘ 唤醒延迟↘ | 可读（**需空闲场景**，负载下无差=PARTIAL） |
| power.wakeup（0/1） | A | `wakeup_capture` 读回＋`wakeup_events` 差 | /sys/kernel/ai/stats/ai_actions `wakeup_capture/wakeup_events`（ai_sysfs_stats.c:146-147） | S | 0→1→wakeup_events↗ | 可读 |

### 3.7 PROC（3）

| 旋钮 | Tier | 效果指标 | 读取路径（今天） | 窗口 | 方向 | 现状 |
|---|---|---|---|---|---|---|
| proc.signal（0..64 信号号，TASK/EVENT） | A | 目标任务 /proc/<pid>/stat state 变化（T/S/Z/消亡）——确定性 | /proc/<pid>/stat | 1-5s | 注 SIGSTOP→state=T；SIGKILL→消亡 | 可读 |
| proc.freeze（0/1，TASK） | A | 读回 /proc/<pid>/status `State:T`＋utime+stime 增量=0（冻结期 CPU 0） | /proc/<pid>/status、/proc/<pid>/stat；读回 /proc/ai/control（read 已注册，ai_proc_sampler.c:477-479） | S | freeze→CPU 增量→0 | 可读（**方向一致性验收最干净的旋钮**） |
| proc.rlimit（0..1000000，data[2]=资源号，TASK） | C | 读回 /proc/<pid>/limits 对应 soft 行；效果=目标撞限行为（如 RLIMIT_NPROC fork 失败、RLIMIT_FSIZE 写截断） | /proc/<pid>/limits（标准）；效果需探针负载 | S | 设低限→受限行为出现 | 可读（效果类**需场景**） |

### 3.8 六个无旋钮域（诚实标注）

GENERAL(0)/VFS(7)/INTERRUPT(8)/LOCK(9)/TIME(10)/VIRT(11)：**零注册旋钮**——
对这些域的 think 决策 executed 恒 0，无 ACT 可命中，outcome 回填器按规则跳过
（§4.4）。VFS 域有只读观测面（/proc/ai/vfs/stats、fs/rates）但无动作面——
若未来注册 vfs.* 旋钮（如 vfs_cache_pressure 直控），指标源已就绪
（dentry/inode hitrate，见 mm.reclaim_prio 行）。

---

## 4. 回填器设计草图（宿主=aistreamd，模块 `as_outcome.c`）

### 4.1 模块边界

```
┌─ aistreamd（既有，root 单线程 poll）─────────────────────────────┐
│ as_streams.c（既有）──AI_NL_EV_POLICY(decision_id,executed,param)─┤
│                                    │ 只对 param 非空且 executed>0 │
│                                    ▼                               │
│ as_outcome.c（新）                                                 │
│   ①arm：查 /proc/ai/decisions 尾条（反查 domain/pid/data）        │
│      → metric 表(§3 静态表)命中？→ 快照基线（读该行指标源）        │
│      → 入 pending 队（有界，FIFO）                                 │
│   ②tick（主循环既有定时器挂接）：窗口到期 → 重读指标 → delta       │
│      → 分类（§4.3）→ 写 /sys/kernel/ai/policy/outcome             │
│      → journal 审计行＋stats 计数＋(可选)SME 记忆行                │
│   ③失败路径：-ENOENT→notfound 计数（环覆盖/重启，不重试风暴）；     │
│      指标源读失败→PARTIAL+delta=0+journal meas_fail（不装 FAILED） │
│ 配套：as_conf.c 新键（§4.5）；as_stats.c 新计数段；                │
│      T8 parquet schema 已有 outcome/outcome_ts 列（as_parquet.h:  │
│      59-60）——落盘侧零改动即兼容                                   │
└──────────────────────────────────────────────────────────────────┘
```

不新增 socket、不新增内核面；读=§3 表内路径（proc/sysfs/RTNL/INET_DIAG/
taskstats——后两者复用 as_streams.c 既有 netlink 代码形态）。

### 4.2 数据结构（草图）

```c
struct as_outcome_job {
    u64  decision_id;
    char param[32];            /* 旋钮名（EVENT 原样） */
    u8   domain;               /* decisions 尾条反查 */
    s32  pid;                  /* task 旋钮：data[0]；全局 0 */
    s64  injected_value;       /* data[1]（task）/data[0]（全局），判意图方向 */
    s64  baseline[4];          /* 该行指标源的 T0 快照（按 metric_kind 解释） */
    int  metric_kind;          /* 枚举：PSI_SOME_IO/MEM/CPU、TASKSTATS_*、
                                  VMSTAT_*、TCPEXT_*、AI_ACTIONS_*、READBACK_* */
    int  window_sec;           /* 30 / 300（按表行） */
    s64  arm_mono_ns;
};
/* pending 队：环形数组，容量=OUTCOME_MAX_PENDING（默认 256，丢旧+计数） */
```

metric 表=§3 的 C 化静态表：`{param, metric_kind, window, better_dir, unit,
threshold}`——threshold=噪声带（如 PSI avg10 差 ≥2 个百分点才算信号），逐行
可配，出厂默认值写入本设计附录后随代码评审定稿。

### 4.3 时序（端到端）

```
t0     ACT 注入（apinl/gen_registry 工具/policy think 三路任一）
t0     内核：ai_policy_execute → ring 记录（outcome=执行状态, outcome_ts=0）
              → EVENT 推送（decision_id, executed, param）
t0+ε   aistreamd event 路：param 空(广播)→skip_broadcast 计数；
       executed=0→skip_noexec；否则 arm()：
         decisions 尾条反查 domain/pid/data → 表命中 → 快照基线
t0+W   tick：重读指标 → delta=after-before（单位=表行）
       分类：
         delta 与意图同向且出噪声带   → SUCCESS(1)
         反向且出噪声带              → WORSE(4)
         带内（无效果）              → PARTIAL(2)   ← "无效"信号
         指标源读失败/需场景无负载    → PARTIAL(2)+delta=0+journal meas_fail
       写 "<id>,<oc>,<delta>"（0200 root）
t0+W+δ 验证：decisions 尾条 outcome_ts>0（自校验，失败计数）
```

**分类语义约定（叠在内核枚举上的文档义务）**：回填器只写
{SUCCESS, PARTIAL, WORSE}——FAILED 保留给内核的执行失败口径（arm 已滤
executed=0），避免「测量失败」被误读为「动作失败」。metric_delta 单位逐
旋钮见 §3 表（PSI 用厘、延迟用 ms/us、计数用 事件/s 差、读回用原量纲）。

### 4.4 跳过与降级（诚实清单）

| 情形 | 动作 |
|---|---|
| param 空（域广播） | skip_broadcast 计数，不回填（无法归因单一旋钮） |
| executed=0 | skip_noexec 计数（内核已置 FAILED/UNKNOWN，效果无从谈起） |
| sec.seccomp（reserved） | 表内固定 skip_reserved |
| 表未收录旋钮 | skip_unknown 计数+journal（新旋钮上线时的显式提醒） |
| 决策 id 已被环覆盖/重启 | 写口 -ENOENT → notfound 计数，**不重试** |
| task pid 已消亡 | taskstats/proc 读失败 → PARTIAL+meas_fail（如实） |
| SME 不可达 | **不阻塞**：outcome 写与 SME 解耦（SME 走既有环形缓冲路径） |
| 决策洪泛（>4096/窗口） | pending 队有界丢旧+计数；写口天然被 ENOENT 截流 |

### 4.5 conf 键（沿 aistreamd snake_case 先例，as_conf.c:16-47）

```
outcome_enabled          = 0        # 总开关（出厂默认关）
outcome_window_short_sec = 30       # S 类窗口
outcome_window_long_sec  = 300      # L 类窗口
outcome_grace_sec        = 10       # 窗口后宽容（读口确认用）
outcome_max_pending      = 256      # pending 队容量
outcome_decisions_scan_max = 64     # decisions 尾条反查最大行数（读有 557KB 成本，K1B-20 口径）
outcome_write_sme        = 1        # 回填结果写 SME 记忆（src=outcome_backfill）
outcome_auto_rollback    = 0        # WORSE 时自动 policy/rollback <id>（C4，默认关）
```

stats 文件（/run/aistreamd.stats）新增段：`outcome armed/filled/success/
partial/worse/skip_broadcast/skip_noexec/skip_reserved/skip_unknown/notfound/
write_fail/meas_fail`。

### 4.6 风险分级（I 轨 C1-C7）

| 面 | 级 | 理由 |
|---|---|---|
| 指标读取（proc/sysfs/RTNL/INET_DIAG/taskstats） | C1 | 只读既有面 |
| EVENT 订阅 | C2 | 既有 event 路（K3c 已 C2 定级） |
| 写 policy/outcome | **C3** | 内核纯注记不改行为（§1.2 实读证明）——与 I-TRACK I-10 定级一致 |
| outcome_auto_rollback=1 时写 policy/rollback | **C4** | 走既有内核回滚路径（安全边界内恢复原值），默认关，开启需单独拍板 |
| SME 记忆写入 | 用户态既有面（K3c 同款） | — |
| 本设计**不含**自动 ACT 注入 | — | 那是 I-9/K3d-2 域（executed 恒 false 的建议式），不混入 |

---

## 5. 验收方式定义（闭环演示判定标准）

演示环境：qemu 工厂内核（#62 系）+L1 各一轮；注入器用 gen_registry 既有
netlink_act_* 工具（每条 ACT 自带 decision_id 审计链）。

1. **回填率 ≥90%**（I-TRACK 原口径精确化）：演示窗内全部 ACT 注入中，
   `executed>0 且 param 非空`的决策（=回填器应处理集），在窗口+grace 后
   /proc/ai/decisions 里 `outcome_ts>0` 的占比 ≥90%。脚本口径：
   `awk` decisions 输出统计 `executed=0` 之外各条 outcome_ts。
2. **方向一致性抽检**（证明指标不是装饰）：Tier-A 旋钮取 ≥5 个
   （建议 proc.freeze、proc.signal、sched.nice、mm.thp、net.nftables、
   power.wakeup 中选），每个 ≥8 次已知方向注入；独立脚本从原始指标源
   （不经回填器）重算方向，与 decisions 里 outcome 标签比对，一致率 ≥90%；
   不一致样本逐条列入报告（不许静默）。
3. **无效类正确性**（防假阳性）：对照组——注入「与当前值相同」的无操作值
   （如 nice 不变、swappiness=60→60），outcome=PARTIAL 占比 ≥80%。
4. **delta 一致性**：抽 ≥10 条 decisions，`delta=` 值与外部重算差值一致
   （含单位约定）。
5. **hitrate 对账**（替代 I-TRACK 原「hitrate 与 outcome 分布对得上」）：
   hitrate 分母增量（attempts）== 回填器 armed+skip_* 总和（±1%，事件无丢失
   的证据）；outcome 分布仅作描述性输出（WORSE 率异常时人工复核）。
6. **健壮性**：SME 停机 10min 期间 outcome 回填不中断（写内核不依赖 SME）；
   快速注入 200 条决策（超 pending 容量）→ 丢旧计数可见、无崩溃、无写风暴；
   写不存在 id → -ENOENT 计数一次即止。
7. **回滚验证**：整体停 aistreamd（或 outcome_enabled=0）→ decisions 恢复
   全量 outcome_ts=0（回现状）。

---

## 6. I-TRACK-REGISTRY I-10「再议→接」建议

处置建议改为 **接（K3 候选，条件成熟即开工）**，具体条件：

1. **本设计过审**：§3 表逐行的「读取路径」经主会话抽查 file:line 与可读性
   （标准文件已在 L1 实测；AIKernel 面 file:line 本会话全实读）；
2. **宿主就绪**：aistreamd（K3c）合入出厂路径，且 **K3C §9-1 遗留闭环**——
   qemu 工厂内核上真 NETLINK_AI REG→EVENT 跑通（decision_id 实际到达守护）。
   这是回填器的唯一事件源依赖，未验证前接了也是 mock；
3. **Tier-A 预检**：§5.2 的 ≥5 旋钮方向一致性在 qemu/L1 演示预跑通过；
4. **默认关**：`outcome_enabled=0` 进出厂，验收演示通过后再谈默认开；
   `outcome_auto_rollback` 恒默认 0（C4 单独拍板）；
5. 登记册该行更新要点：验收方式替换为 §5（原「hitrate 曲线对得上」口径已按
   §1.2 事实修正）；风险级维持 C3（+C4 可选项注记）。

**顺带收益（登记不实施）**：I-3 /proc/ai/ws_labels（sec.ws_label 行的读回源）
获得首个潜在消费场景；I-2 遥测 rate= 可作为回填器窗口内加密采样的顺手接口
（仍按 I-2 独立再议）。

---

## 7. 诚实标注：不确定项与需新增观测（K 轨登记）

1. **qdisc 每流队列延迟分布**：无内核读面（tc -s 只有聚合 qlen/drops）——
   本设计用 TcpExt 重传/丢段替代；若要 per-flow 延迟，需新增观测（登记 K 轨，
   不做假指标）。
2. **/proc/ai/latency 语义**：决策路径延迟（policy 执行 ns 级，
   ai_procfs.c:276-291），**不可**当应用尾延迟用——任务书 timeslice 示例
   假设据此纠正（改 PSI cpu+01.02 遥测+taskstats）。
3. **AI_EV_TCP（04.02）无内核发射点**（全树仅测试引用）——TCP 指标全走
   标准面（netstat+INET_DIAG）；若未来接 TCP 遥测，属于新增观测。
4. **sched.oom_score/ai.decision_oom/sec.lsm_override/proc.rlimit/net.rto 的
   效果类**：指标源可读但必须构造场景（OOM/探针/丢包），无场景时回填器如实
   PARTIAL——这是「没有证据」不是「变好」。
5. **PSI avg10 粒度**：10s 滑窗均值，30s 窗口只有 ~3 个独立样本——短窗判定
   阈值需在 Tier-B 验收时用实测噪声校准（设计只给结构，阈值随演示定稿）。
6. **decisions 全量读成本**：每次读输出整环（~557KB，K1B-20/K2b kvmalloc 口径）
   ——回填器用「尾条截断扫描」（outcome_decisions_scan_max）限成本，但截断
   在决策洪泛时可能反查不到 → 归入 notfound 计数（如实）。
7. **INET_DIAG 自读**：避免依赖工厂镜像是否有 ss 二进制——用 aistreamd 既有
   netlink 代码形态直发（内核面零新增）；这是用户态实现量，非内核改动。
8. **mm.swappiness 读回不落 /proc/sys/vm**（内核门控访问器，
   ai_mm.c:49-63）——读回以 /proc/ai/control `current` 为准，避免双源歧义。
9. **事件不带 domain/pid**（AI_NL_EV_POLICY 载荷仅 decision_id/executed/
   param，ai_policy.c:369-378）——task 旋钮 pid 依赖 decisions 尾条反查，
   极端速率下见第 6 条；若日后扩 EVENT 载荷属内核改动（K 轨），本设计不依赖。

---

## 附：证据清单（本会话 L1 实读 file:line 汇总）

outcome 面：ai_sysfs.c:323-358(rollback)/361-420(think)/424-458(outcome)；
ai_policy.h:44-48(枚举)/106-134(记录结构)/204-213(API)；ai_policy.c:163-176
(attempts/hits)/206-207(id 生成)/344-351(初始 outcome)/419-456(update)/
369-378(EVENT 推送)；ai_procfs.c:139-198(decisions)/204-244(chains)/246-261
(control)/276-325(latency+hitrate)/541-543；ai_sysfs_stats.c:61-178(8 属性，
ai_actions:133-166)；ai_types.h:56-79(errno)；ai_netlink.c:375-407(ACT ack)。

旋钮面：ai_control.c:463-475；ai_sched.c:555-585；ai_lsm.c:1844-1860；
ai_decision.c:303-320；ai_power.c:407-420(+cstate apply 实读)；ai_mm.c:49-135/
305-324；ai_block.c:620-642；ai_net.c:714-757；ai_proc_sampler.c:462-479。

指标面：kernel-overlays/kernel/sched/core.c:2095-2130(01.02 payload)；
ai_mm_telemetry_reclaim.c:28-46(02.04 payload)；ai_telemetry.h:63-215(18 类)；
L1 运行内核实测：/proc/pressure/{cpu,io,memory}、/proc/net/netstat TcpExt、
/proc/1/schedstat、/proc/vmstat 可读；#62 config：PSI/THP/NET_SCHED/NETFILTER/
INET/BLOCK/TRACEPOINTS 全 =y。

宿主面：user/services/event-stream/（K3C §2 架构、as_conf.c:16-47、as_parquet.h:59-60）；
gen_registry.py:323/841。
