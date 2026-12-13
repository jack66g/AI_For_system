# I 轨登记册（I-TRACK REGISTRY）— AIKernel K3a 摸底

> 生成：2026-11-05，K3a 只读摸底智能体。
> 基线：L1 `~/aikernel-repo-alpha11` @ `a7be37d`（K2b 后），工作区 clean；
> 内核 #62 `~/linux-6.18.39`（只读核实 config）；出厂 ISO alpha.15.1（#63）。
> 依据：TASK-BOOK.md §12（下一棒 K3）+ MASTER-PLAN.md §I 轨。
> 本文只记事实与分级，不提内核改动方案细节（K3 设计阶段的事）。

> **2026-11-25 核对**：任务归属以任务书 AIF-05、AIF-08 和 DEC-15 为准。
> 下表保留 11-05 调查和当时裁决，末尾记录主仓 `6175dbb` 的四条勘误。
> **2026-11-30 路径注记**：下表与勘误中的模块路径是 11-05/11-25 当时口径。源码归位后，`agent/ai/smehttp/` 在 `user/sme/`，`agent/ai/aistreamd/` 在 `user/services/event-stream/`，`agent/ai/core/ai_core.c` 在 `kernel/linux-agent/ai/core/ai_core.c`。现行路径以[工程文件树手册](../../../AIKernel/docs/architecture/engineering/source-tree-handbook.md)（源仓正本）为准，本册不改写历史条目。

## 风险分级定义（C1–C7）

| 级 | 定义 |
|---|---|
| **C1** | 只读观测（读 proc/sysfs/事件历史，零副作用） |
| **C2** | 只读事件流订阅（常驻收流，不回写内核） |
| **C3** | 建议性 hint（内核可不采纳，如决策偏置、分类标注） |
| **C4** | clamp 内参数调写（有安全边界钳制的参数写，如 min/max 内调值） |
| **C5** | 策略路径选择（改内核决策路径，如 qdisc/THP 模式切换） |
| **C6** | 资源分配与优先级改变（nice/affinity/cgroup 限制/CPU 热插拔等） |
| **C7** | 安全判定或不可逆动作（LSM 覆盖、seccomp、nftables 规则、卸载设备等） |

处置建议取值：**接**（K3 候选）/ **否决**（写理由）/ **再议**（缺什么信息）。

## 总闸覆盖关系（全登记册通用事实）

- 启动参数 `ai.enabled=0`（默认 1）：/proc/ai 全树、/sys/kernel/ai 全树不创建（core/ai_sysfs.c:721、core/ai_procfs.c:536 前置检查、security/ai_lsm.c:1733/1040 同）；NETLINK_AI 协议族不注册，且全部命令处理器前置 `ai_startup_get_enabled()`（net/ai_netlink.c:216/375/430/473/592）。
- 编译期：`CONFIG_AIKERNEL_USRIFACE`（procfs 面）、`CONFIG_AIKERNEL_NETLINK`、`CONFIG_AIKERNEL_TELEMETRY`（遥测流）等分项门控（#62 config 全 =y）。
- 权限：ACT/REG 需 CAP_SYS_ADMIN（netlink_net_capable）；sysfs 写节点 0200/0644 root 属主 + `ai_sysfs_cap_check()`；/proc/ai/telemetry 写、sched/classify 写均 capable(CAP_SYS_ADMIN)（K2b 加固）。

## 登记条目

| 编号 | 面（内核侧现状 file:line） | 用户侧现状 | 价值 | 风险级 | 回滚方式 | 验收方式 | 处置建议 |
|---|---|---|---|---|---|---|---|
| I-1 | /proc/ai/sched/stats（0444，sched/ai_sched_procfs.c:181）、/proc/ai/sched/classify（0644 写 pid 读分类，:182）；/proc/ai/vfs/stats（0444，vfs/ai_vfs_procfs.c:164）、/fs/rates（0444，:165） | apic `/sense` 表把 `sched`/`vfs` 指到**目录** `/proc/ai/sched`、`/proc/ai/vfs`（apiv2.c:601/604），`api_read_file` 拒绝非 regular 文件（aikapi.c:437）→ 恒 500 sense_unreadable。4 个真实文件仅 gen_registry 工具层覆盖（gen_registry.py:1146-1149,2092-2094），apic/desktopd 永远读不到 | 修复后 API 消费者（AI agent 走 HTTP）直接拿到调度分类与 VFS 速率数据，不必走工具层 | C1 | 改 apiv2.c 路径表字面量即可回退；无内核改动 | qemu 内 `curl /sense?sched=…` 返回 200 且 content 非空；`/sense?vfs=…` 同 | **接**（K3 候选：用户态小修，先决于其余 API 化条目） |
| I-2 | /proc/ai/telemetry 写口 `rate=cat:ev:N`（per-事件采样率 0..65535，core/ai_procfs.c:483-497 → ai_telemetry_rate_cmd） | 0 消费（全树 grep `rate=cat\|telemetry_rate\|rate_cmd` 排除 AIKernel/overlays = 0 命中；gen_registry 只定义 format/reset 两个写工具，:1215-1219） | AI 按需调观测密度（热路径减流/排障加密），是"内核观测面本身可被 AI 管理"的现成口 | C4（只影响遥测流量，不改被观测对象行为） | 写 `rate=cat:ev:1` 恢复全量；或 `reset`；无持久化，重启即默认 | 写 rate 后 cat /sys/kernel/ai/stats/telemetry_emitted 增速变化符合 N 分之一；越界 cat/ev 拒收 -EINVAL | **已实施（2026-11-09 UE 棒：telemetry_rate 工具面落地，注册表 236→237；REVIEW3 §A 激活理由在案——枚举表/率表补齐+常驻订阅者在）**（缺：cat:ev 取值枚举的完整清单与当前默认表——K3 设计阶段先出对照表再接；另需决定常驻订阅者是谁，避免与 I-5/I-6 重复造轮子） |
| I-3 | /proc/ai/ws_labels（0444，security/ai_lsm.c:1043：显示当前任务工作区标签映射） | 0 消费（全树 grep `ws_labels` 排除 AIKernel/overlays = 0 命中）。写侧 sec.ws_label（task-scoped ACT，ai_lsm.c:1858）已被 net_range.c:874-875 + gen_registry:4862 使用 | LSM 工作区标签的调试/审计可读面；接上后 AI 可验证自己打的标签是否生效 | C1 | 纯读，无回滚需求 | 读到非空标签行（打标后） | **已接（2026-11-09 REVIEW3：as_outcome.c:40/629 实际消费 ws_labels——「0 消费」登记过期；C1）**（缺：多用户形态前的价值判断——当前单用户出厂形态下标签面用得少；SENSE 遥测脱敏待办（TASK-BOOK §12）落地时一并定） |
| I-4 | NETLINK_AI REG(18)/EVENT(19)：内核异步推送策略执行（AI_NL_EV_POLICY）与模型装载（AI_NL_EV_MODEL）事件，≤32 注册 portid（net/ai_netlink.c UAPI kernel-overlays/include/uapi/linux/ai_netlink.h:104-124） | 仅工具层按需：ai_streams.c event_listen（REG 后收 EVENT，:225-310）、cmd_netlink.c（shell 命令）、gen_registry/executor 工具。**无常驻订阅者**：aikd 只轮询 SENSE（aikd_lib.py:436），apic 只 ACT（apinl.c:205） | 决策结果的实时反馈通道（成功/clamp/拒绝+decision_id），是闭环（I-10）与记忆（I-6）的最低成本事件源，内核零改动 | C2 | 订阅进程退出即注销（NETLINK_URELEASE 处理，ai_netlink.c:127-155）；不写内核 | 注入一条 ACT 后订阅端在 1s 内收到 category=1 事件且 decision_id 与 /proc/ai/decisions 尾条一致 | **接**（K3 候选） |
| I-5 | 内核遥测流 18 大类/~101 子类（core/ai_telemetry.h:63-215）经 /proc/ai/telemetry + NETLINK SENSE 出口；W78 六条流订阅器已写好：event_listen/proc_watch(CN_PROC)/taskstats/nflog/net_monitor(RTNLGRP)/udev_monitor（runtime/netlink/ai_streams.c:1-13） | 六条流全部是**按需工具**（executor.c:1332-1359 一次性调用输出 JSON 行后退出）；无常驻订阅、无落盘、无路由。aikd 轮询 SENSE 仅落 Parquet（T8 未 C 化，Python 460 行） | 把"按需拉"变成"常驻推"是候选 a/b/d 共同的地基；六条流代码已存在，缺的只是编排 | C2 | 停守护进程即可；不写内核、不改工具语义 | 守护进程连续运行 24h：事件计数与 /sys/kernel/ai/stats/telemetry_emitted 同量级；无内存增长（soak 复用 K1 方法） | **接**（K3 候选，作为 I-6/I-7/I-9 的公共前置） |
| I-6 | 候选 a：记忆吃内核事件。SENSE 流含进程(06)/文件(07)/网络(04)等六路数据；LSM 安全流(08)同一出口；SME C 版 36 路由就绪（agent/ai/smehttp/，POST /memories 等 5 端点 autocondense 已在用） | **管道断裂**：内核事件 →（无人）→ SME。aikd 落 Parquet（aikd_lib.py:266-301）但不进记忆；autocondense 只在自身信号时查记忆；六条流工具输出后即丢 | MASTER-PLAN 点名的核心场景：进程/文件/网络事件成记忆后可检索，AI 决策有历史上下文 | C2（订阅只读；记忆写入是用户态既有面） | 停订阅；SME 记忆可按 batch 删除（既有 API）；内核零改动 | 事件→记忆端到端延迟 <5s；检索该事件命中；记忆量有配额上限不撑爆磁盘 | **接**（K3 候选，最高价值/风险比） |
| I-7 | 候选 b：压缩触发接压力信号。CONFIG_PSI=y 且非 default_disabled（#62 config:151-152，/proc/pressure 可用）；内核每 1s 采样 PSI cpu/mem/io some/full avg10/60/300 发 AI_EV_PSI 遥测（sched/ai_sched.c:430-449 采样器 :451-462） | autocondense C 版 acsignals.c **无任何 PSI/pressure 输入**（grep psi/pressure//proc = 0 命中）；无人消费 AI_EV_PSI | 上下文压缩时机从"轮次/水位"升级为"系统忙时少压/闲时多压"，防抖动 | C2（读 /proc/pressure 或订阅 PSI 遥测；触发的压缩是既有动作） | 新触发源开关置 0 回到纯轮次/水位逻辑；内核零改动 | 构造内存压力（stress）下触发序列与录制基线一致；PSI 不可用（非 AIKernel 内核）时诚实降级 | **接**（K3 候选） |
| I-8 | 候选 c：调度注入面现状——已可注入：sched.nice（-20..19，task，REAL，core/ai_control.c:463）、sched.affinity（单 CPU，task，:466）、sched.oom_score（-1000..1000，task，:469）、sched.timeslice（全局 EEVDF base slice 1..1000×0.1ms，sched/ai_sched.c:567）；查询面 sched/classify（写 pid 读分类，ai_sched_procfs.c:103-135）。**不可注入**：per-task timeslice/weight、uclamp、调度策略类、RT/DL 参数、cpuset 归属 | sched_tools.c 已接任务级旋钮（NETLINK_AI ACT param=sched.nice/affinity/oom_score + timeslice 读回 fallback /proc/ai/control，sched_tools.c:1084-1235）；gen_registry 有全套 netlink_act_sched_* 工具 | 已接面够 MVP；缺口（uclamp/per-task slice/策略类）需内核新钩子，收益待证 | C6（nice/affinity 改优先级即资源分配；timeslice 全局 C4/C5） | ACT 每次带 rollback 快照（/sys/kernel/ai/policy/rollback 按 decision_id 回退，ai_sysfs.c:323-356）；nice/affinity 可用 sched_tools 改回 | nice 注入后 /proc/<pid>/stat 变化与读回一致；rollback 后逐字段恢复（K2 已有 A/B 台架可复用） | **不扩（2026-11-09 改判，证据=`I8-DATA-REPORT.md`：qemu alpha.16.0 真负载 94 注入+9 回滚——内核口径 hitrate 96%（4 拒绝全为设计内：RT nice×2+死 pid×2）、读回 oom 17/17、timeslice 20/20、nice 方向性 24/24（精确 50%=安全限幅 Δ19 设计行为）、affinity 0/18=**结构性 bug 非缺口**；六缺口（uclamp/per-task slice/weight/策略类/RT-DL/cpuset）零负载侧需求证据）** |
| I-9 | 候选 d：热插拔事件入口已备——设备 probe/remove：AI_EV_DEVICE 16.01（overlay drivers/base/dd.c:780/1397 → ai_telemetry_device_evt，core/ai_telemetry.c:1062 EXPORT）；CPU 上下线：AI_EV_CPU_HOTPLUG 01.07（sched/ai_sched.c:472-492 cpuhp 链；~~01.06~~ **K3d-2 纠正：ai_telemetry.h:94 实为 01.07，01.06 是 PSI——本表原文笔误**）；MCE 硬件错误 16.03（overlay arch/x86/.../mce/core.c:1388）；用户态 udev_monitor 工具（KOBJECT_UEVENT）。四级件各自存在：infer=sysfs model_infer（ai_sysfs.c:512-601）、decide=policy/think 闭环（:361-420 + core/ai_runtime.c:620）、act=ACT 22 旋钮 | **编排缺位**：没有任何守护把 16.01/01.07 事件接进 infer→decide→act；事件只进遥测流等人拉。**K3d-2 已落地 MVP（建议式）**：uevent 真流+mock 已验；**新发现**：NETLINK_AI EVENT uapi 只到 category 2，遥测类事件不经该通道（真内核面需内核 glue，已登记 K 轨待议）；Linux 6.18 CPU 上下线不发 KOBJ_UEVENT | MASTER-PLAN 点名场景；全部件已存在，缺纯用户态粘合 | MVP 定 C2（只做 sense→infer→decide 建议输出，不自动 act；自动 act 时按 knob 重新分级，设备移除类 C7 永不自动） | 守护退出即回现状；每条自动动作必须走既有 decision_id/rollback 审计链 | 注入式热插拔（qemu CPU on/off、virtio 盘插拔）→ 流水线 3s 内产出决策记录；只建议模式下零内核写 | **接**（K3 候选）**→ 已实施（K3d-2，executed 恒 false）** |
| I-10 | 决策闭环第 4 步回填口：sysfs policy/outcome（decision_id,outcome,metric_delta，core/ai_sysfs.c:424-458 → ai_policy.c:419-456 环内更新+cat18 遥测+因果链；**不进 hitrate 分母、不改行为**）；decisions/chains 只读日志 | outcome 工具已定义（gen_registry:323 sysfs_write_policy_outcome）但**无自动回填者**；decisions 日志仅供人/aikd 落盘。**metric 体系已定义（2026-11-06，`../../architecture/telemetry/decision-metrics.md`：28 旋钮/7 域逐个指标表——纠正原 22/13 口径；回填率锚点=decisions 中 outcome_ts>0 占比）**；**回填器已实施（2026-11-09，`I10IMPL-REPORT.md`）：aistreamd as_outcome.c/h（28 行指标表+意图分类+match 迁移分类）合入工作区，OUTCOME_ENABLED 默认 0** | 闭环数据（成功/恶化率）是 K3 一切"AI 管内核"效果的度量衡；没有它，K3 各项验收只能靠人看 | C3（outcome 是建议性数据，内核不采纳也不改变行为） | 不上报即维持 UNKNOWN；无内核改动 | 回填率≥90%（outcome_ts>0 口径）+ ≥5 个 Tier-A 旋钮方向一致性≥90%（独立重算）+ 无操作对照 PARTIAL≥80% | **再议→设计就绪→已实施（单测/mock 层，2026-11-09，`I10IMPL-REPORT.md`：as_outcome.c/h 合入 aistreamd，§5 门在 mock 层全过——6 Tier-A 旋钮 100%/对照 10/10/delta 48；qemu 工厂内核真 EVENT 验证待 K3C §9-1，届时 §5 全量原口径复跑；出厂默认关维持）** |
| I-11 | cgroup ai 控制器：ai.inferences（RO 计数）、ai.max_inferences（RW，超限拒新推理 AI_ERR_BUSY）、ai.max_tops（RW 未强制）、ai.mem_limit_mb（RW）（core/ai_cgroup.c:148-170，CONFIG_AIKERNEL_CGROUP） | 仅通用 sysfs_set 白名单可达（gen_registry.py:2034 允许 /sys/fs/cgroup/ 前缀）；无专用工具、无守护调它；gen_registry:1165 注释称根层只见 ai.inferences（其余 NOT_ON_ROOT，在子 cgroup 才出现） | AI 推理资源配额的内核原生控制点；多模型并发时防失控 | C6（资源限制） | 写 "max" 恢复无限；cgroup 删即回滚 | 子 cgroup 设 max_inferences=N 后第 N+1 次推理得 AI_ERR_BUSY 且 cgroup_limit_hit 遥测出现 | **再议维持（2026-11-09 REVIEW3 改写触发条件：≥2 进程同时 model_infer 的负载证据或多租户立项——occ 云对话不经 sysfs 不产生 ai.inferences）**（缺：单模型出厂形态下没有多租户场景；等 I-6/I-9 让推理并发成为现实再接） |
| I-12 | （用户侧错线，内核面本身正常）a) macro_tools.c:292-295 读 `/proc/ai/stats_decisions_total` 等 4 项——该路径不存在（数据在 /sys/kernel/ai/stats/*）→ 恒 "unavailable"；b) macro_tools.c:816 写 `/sys/kernel/ai/model_in`——实际属性名 model_infer（ai_sysfs.c:599）→ 恒 ENOENT；c) build/monitor/stability_collect.py:32 读 `/proc/ai/stats`——不存在 → STATS 恒空 | 三处全部失效（healthcheck 的 4 项统计、模型闭环 verify step2、长稳采集 STATS 字段） | 消除"以为在监控其实全空"的假观测；K1 长稳数据里 STATS 字段实际从未采到过 | C1 | 改字面量回退；无内核改动 | 修后三处分别返回真实数字/成功 step2/非空 STATS；对拍 /sys/kernel/ai/stats/* | **接**（K3 前置小修，非炫技：先让现有面真实可用） |
| I-13 | /sys/kernel/ai/policy/chain_dir（0644，因果链 CSV 导出目录，core/ai_sysfs.c:461-494）+ /proc/ai/chains（0400 只读因果链视图） | chain_dir 有工具定义（gen_registry:1206）；chains 被 aikd 落盘（aikd_lib.py:122）与 apic /sense（apiv2.c:602）读。**CSV 导出无消费者**（无人设 chain_dir、无导出文件被读） | 因果链离线分析入口；价值中等偏低（chains 文本面已可读） | C1 | 目录置空即停导出 | 导出 CSV 行数与 chains 视图一致 | **否决**（理由：与 /proc/ai/chains 信息重复，CSV 导出属"锦上添花"；K3 预算优先给 I-5/I-6/I-7/I-9。若日后离线训练需要再重开） |
| I-14 | /proc/aikernel（0444，agent/ai/core/ai_core.c:52，CONFIG_AIKERNEL_AGENT 模块；静态版本信息） | 已消费（aikernel_main.c:92、cmd_status.c:29 在位探测）。信息量≈0（固定文本，T2 审计后去掉了假 provider 状态） | 无增量信息 | C1 | — | — | **否决**（理由：面已被消费、内容为静态自述，无"未接"差距；仅登记在册） |

## 汇总统计

**共 14 条：接 7（I-1/I-4/I-5/I-6/I-7/I-9/I-12）· 否决 2（I-13/I-14）· 再议 4（I-2/I-3/I-11 + I-10 已实施单测层）· 不扩 1（I-8，2026-11-09 证据改判）**。
> **K 轨新缺陷（I-8 采集副产物，2026-11-09 登记）**：`ai_policy_safety_limit_value`（AIKernel/core/ai_policy_safety.c:86-88，工作树 ~/linux-k2 同源）`allowed=(param_max−param_min)×pct/100` 在 span=1（2 CPU 的 sched.affinity）整数截断为 0 → 任意 affinity 请求被 clamp 回原值（读回 0/18=0%，主会话亲读源码证实）。修法一行：span 小时 `allowed=max(1,…)`。**已闭（2026-11-09，#65：max_t(s64,1,…) 一行修+KUnit 新增 span1 回归；同盘 A/B 实测 affinity 0/6→7/7=100%、nice/oom/timeslice/rollback 零回退，主会话亲核原始电池输出；bzImage.plain65 md5 74f319d8；repo kernel-overlays 同步随 NETLINK glue 棒。证据 `KAFF-REPORT.md`）**

"接"的风险级分布：C1×2（I-1/I-12 用户侧修复）、C2×5（I-4/I-5/I-6/I-7/I-9——全部只读订阅/用户态粘合，内核零改动）。
没有任何一条"接"建议触碰 C5 及以上内核写面；C6+ 的候选（I-8 扩展、I-11）全部停在"再议"。

> **K 轨 2026-11-09 F16 增补**：①I-10 §5.2 方向一致重设计（pre-execute arm/decision pre 快照，mock 100% 系预置基线假象）；②affinity 恒等快路径全局 cur 判同值——多掩码新目标==全局 cur 时静默 no-op（executed=1 不应用），一行级修法在 F16-REPORT；③ws_label ACT decision 数据面不带 pid；④出厂工作树 w6i/w7i（16.1 起为 F16 重建件）后续清理保留。

## 11-25 源码勘误与出厂状态

| 条目 | 本次核对 | 仍须验证的边界 |
|---|---|---|
| I-3 | `agent/ai/aistreamd/as_outcome.c` 已引用并读 `/proc/ai/ws_labels`，旧「零消费者」与历史汇总的「再议」只保留为初查。 | `OUTCOME_ENABLED=0` 为出厂默认。多用户标签的可见性和消费者覆盖仍待对账。 |
| I-4 | `kernel-overlays/include/uapi/linux/ai_netlink.h` 的 EVENT 1/2 仍为策略/模型，并已追加 3–8。 | 订阅者有效性、出厂 #82 的运行覆盖按 AIF-05 逐项取证。 |
| I-9 | 现行 UAPI 已定义设备、CPU 热插拔、硬件错误为 3/4/5，旧「只到 2」是 K3d-2 的当时边界。AI_NL_EV 与 AI_CAT 是不同命名空间。 | MVP 的建议模式和冻结 #82 的实测单独记录，头文件声明不计出厂 E2E。 |
| I-10 | 回填实现及历史 mock 已入库。现行 factory `OUTCOME_ENABLED=0`、`DECISIONS_ENABLED=0`，部署开关分开。 | [I10 指标设计](../../architecture/telemetry/decision-metrics.md) §5 的七条出厂门按 AIF-05(c) 执行，模块接入和开关决定分别计证。 |

上表更新四条现行注记，原 14 条分类统计作为 11-05/11-09 历史。实跑及任务状态继续记到
[任务书](../../plans/integrated-system/task-book.md) 和 [DEV-LOG](../history/development-log-through-2026-11-29.md)。
## 2026-12-13 归档注记（R13-6、R16-10；归档索引单只追加，以上原文一字未改）

本册按 R13-6 自 `docs/ledger/registers/` 归档至 `docs/archive/ledger/registers/`。两点注记：

- **I-1 至 I-14 裁决表入口保留**：上方裁决表仍是 AIF-05(f) 的输入（R13-6），从归档取用；本册归档后不再更新，实跑与任务状态以任务书为准。
- **裸名 MASTER-PLAN.md 指哪一份（R16-10）**：本册头部「依据」一行写的裸名 `MASTER-PLAN.md` 指 `docs/archive/legacy-longterm/MASTER-PLAN.md`（11-05 当时的版本，内容为「全 C 重构总计划 v0.1」草稿）；archive/、attic/ 另有同名件，内容不同，勿混。
