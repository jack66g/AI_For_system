# W79 棒 1-B：双调度台骨架（sched 通道）

- 波次：W79 棒 1-B（计划书 V2.1–V2.3「双调度台」）
- 基线：`a935b86`（188 工具 / 17 通道 / seed 205 / run_all 46/46），本棒不 commit
- 环境：L1 `⟨ADDR-1⟩`（Linux 6.8.0-138-generic，非 AIKernel）+ qemu（AIKernel #60，Linux 6.18.39）
- 结论：**成**（第二版）。5 件新工具 / 第 18 通道 / 193 工具 / 210 seed；A/B 装置在 L1 与 qemu 真内核均跑通；qemu 复跑抓到的两处真缺陷（io.max 假成功、ACT 值槽位错）已修并复验。

## 1. 做了什么

### 1.1 五件工具（新增 `sched` 通道）

| 工具 | risk | 落点 |
|---|---|---|
| `sched_status` | R | 一次看全：mode、cgroup 限额、PSI、NETLINK_AI **真实握手**、10 旋钮清单与当前值、最近快照；带 `pid` 时读该进程 nice/affinity/oom_score |
| `sched_knob_set` | W1 | 单旋钮写：范围校验 → 写 → 读回 → 期望/实际；不一致回滚并报失败；不支持 → `N/A` + 失败；`knob=sched.mode` 等价 `sched_mode_set` |
| `sched_mode_set` | W2 | `static`/`ml`/`off`；切换前自动快照、切换后独立复验、失败回滚；`ml` 明确拒绝 |
| `sched_snapshot` | W1 | `save`/`list`/`restore`，落 `/var/lib/aikernel/sched/snap-<ts>.json`（0600），restore 逐项读回 |
| `sched_ab_run` | W2 | 2 参数集 × 3 档负载；吞吐/p99/公平性/能耗代理；硬上限 180s；无论成败恢复实验前参数集 |

### 1.2 十个真实可写旋钮

- 任务级（NETLINK_AI ACT，`param` 定向）：`nice`(-20..19)、`affinity`(0..nproc-1)、`oom_score`(-1000..1000) 走 `data[0]=pid,data[1]=value`；`timeslice`(1..1000，0.1ms，**全局** base_slice) 走 `data[0]=value`（见 §7.3）
- cgroup v2（`/sys/fs/cgroup/aikernel-sched`）：`cpu.weight`、`cpu.max`、`cpu.max.burst`、`io.weight`、`io.max`
- 台子自身：`sched.mode`（static|ml|off）

### 1.3 接线

- 注册表：`tools/gen_registry.py`（CH_SCHED、5 件、SUB_MAP、CHANNEL_RETURN、语料别名、EXPECTED_TOOL_COUNT 193、逐名清单 SHA256）
- 枚举/路由：`tools/tool_registry.h:46`、`tool_registry.c:73`（from_str）+ channel_str 按下标对齐
- 执行器：`tools/executor.c:6041`（`case TOOL_CH_SCHED`）+ `:6074`（审计名）
- 展示：`shell/commands/cmd_ask.c:900`、`cmd_tools.c:36`
- 能力审计：`tools/audit_capabilities.py`（193 / seed 210 / CHANNEL_CASE）
- 构建：`Makefile:152`、`tests/Makefile`（SB_EXEC_SRCS/MEM_ALL_SRCS/test_sched/test_sched_live/netlink_probe）、`tests/run_all.sh:34`

### 1.4 实现要点（file:line）

- 旋钮表与值域：`tools/sched_tools.c`（`g_knobs[]`，10 项，含 `is_task` 取参口径）
- cgroup 写 + 读回 + 回滚：`cg_apply`（存在/可写预检 → 校验 → 写 → 读回 → 比对 → 回滚；返回 0/=1 N/A/=2 已清空/-1 失败）
- 读回比对：`ai_sched_value_match` / `iomax_match`（内核补 `max` 字段、整盘 dev 归一、全 max 行删空算清空）
- 任务级 ACT：`nl_act_task`（`is_task` 决定 data 布局）+ `task_apply`（`/proc/<pid>` 与 `/proc/ai/control` 读回）
- 参数集 / 模式 / 快照 / A/B：`param_set_apply`、`mode_set_impl`、`snap_write|parse|apply`、`ab_run_one` / `cmd_ab_run`
- NETLINK 自检：`nl_probe`（REG 握手；失败带 errno 交给 status）
- 真客户端 live：`tests/test_sched_live`（`-DAI_SB_REAL_NETLINK`，不链 netlink 桩）；诊断：`tests/netlink_probe`

## 2. 关键设计决策与口径

1. **三态写结果**：`0=成功(读回一致)`、`1=N/A（文件不存在/不支持，未写）`、`2=已清空（io.max 全 max，文件存在可写，读回无限制行）`、`-1=失败（已回滚）`。空读回**永不**返回 0。required 项遇 N/A 视为失败，`best_effort` 项只记 N/A。
2. **cgroup 专用子组**：`/sys/fs/cgroup/aikernel-sched`，首次写入创建；缺控制器时按需往 root `cgroup.subtree_control` 加 `+cpu`/`+io`（幂等）。
3. **static 台固定参数**：`cpu.max=50000 100000`、`cpu.weight=100`、`cpu.max.burst=0`、`io.weight=default 100`、`io.max=<整盘> 16MiB/s`；实验子进程 `nice=10`（`setpriority`）。`off` = 内核默认。
4. **timeslice 是全局参数**：值放 `data[0]`；读回依次 `/proc/sys/kernel/sched_base_slice`（ns/100000）与 `/proc/ai/control`。
5. **A/B 指标口径**：吞吐=单元/秒（CPU=~2ms 自旋批；IO=256KiB pwrite+fdatasync+pread）；p99=**单元级**墙钟耗时 99 分位（非端到端）；公平性=各进程完成量 CV；能耗=RAPL 差值，不可读 N/A。
6. **预算**：duration 2..20；`2×负载数×duration + 25s ≤ 180s`，超预算自动缩。
7. **C6 恢复**：ab 前快照，成功/失败/超时/参数集失败四种出口都 restore 并逐项读回。

## 3. 验收数字（最终）

- `make -B -j1`：rc=0；警告 **1 条**（存量 `tools/macro_tools.c:638`），新增 0
- `tests/test_sched`：**109 checks / 0 failed**
- `bash tests/run_all.sh`：**47/47 PASS**
- `audit_capabilities.py --check`：**PASS**，`tools=193 domains=9 desktop=20 seed=210`，read_any 96.9%
- 工具 **193** / 通道 **18**
- qemu（AIKernel #60）：`test_sched_live --live` **ALL OK**（10 旋钮 + A/B + 演练）

## 4. L1 实跑证据（`~/aikernel-longterm/evidence/w79/sched/`）

- status 真值：`mode=off`、`netlink-ai: unavailable（无 /proc/ai/control（非 AIKernel 内核））`、cgroup 存在、PSI 三档真读、10 旋钮清单
- knob：`cpu.max max 100000 → 50000 100000（写后读回一致）`，status 读到新值；`1 100000` 被拒且原值不变
- 其余 4 旋钮写读回：cpu.weight 100→150、burst 0→20000、io.weight default 100→200、io.max 空→`8:0 rbps=… wbps=…`
- mode off：5 项回默认 + 复验 5/5；restore：6 项读回一致
- ml 原文：`ERROR: ml 台未就绪（计划 W83 交付），拒绝切换——本工具绝不假成功。…本次调用未做任何快照/写入/切换`
- A/B（static vs baseline，3 档×4 进程×4s，墙钟 24.2s）：cpu 221.8 vs 2021.7 unit/s（p99 92.6 vs 2.2ms）、io 64.5 vs 7120.0（p99 112.5 vs 0.8ms）、mix 300.9 vs 6730.7；恢复 6/6，ab 后参数与实验前一致
- 回滚演练：非法负载名→前置拒绝零变更；中途注入→6/6 恢复、`pgrep -x aik-sched-ab`=0
- 零残留：state 目录只剩快照与报告、无 abwork、cgroup 全默认

## 5. 没做到 / 偏离（诚实清单）

1. **27 个 `netlink_act_*` 历史工具仍未做工具级真内核验证**：它们在 W74 里是 D3，非交互（无 TTY）会被租约闸门拒绝，本棒无法在自动化里跑到内核；其**传输层**已由 `netlink_probe`（同一客户端、同一 param）在 qemu 证明可用（REG/ACT 均 rc=0、executed=1）。建议后续用显式 D3 租约补一次工具级验证。
2. **ml 台不存在**（W83）：A/B 两臂是 static vs baseline，不是"模型 vs 规则"。
3. 能耗代理 **N/A**（L1 与 qemu 均无 RAPL）；**p99 是单元级近似**；**mix 档 CV 混了异质 worker**（只有 cpu/io 单档可比）。
4. static 台参数是自定义固定规则，非计划书给定数值。
5. 控制器 `+io` 常驻（off 不回退）；快照不含 per-pid 参数；`sched_knob_set` 按任务书定为 W1，与既有 `netlink_act_sched_*`（W2/D3）分级不一致；cgroup 目录常驻不删。
6. `io.max` 的"已清空"是独立状态（不是"一致"）：清空后内核删掉设备行，读回必然为空；只在**文件存在且可写**时返回该状态，其余空读回一律失败。

## 6. 留给下一棒的风险

- 并发 `sched_ab_run` 共用同一 cgroup，会互相污染（建议加 flock）
- systemd 可能重写 root `subtree_control` 导致 io.* 消失（工具会报 N/A，可加重试开控制器）
- io.max 设备解析假设"分区→整盘"，LVM/dm/md 下可能 ENODEV
- 快照 schema 演进需保兼容；`--live`/`test_sched_live` 会改系统状态，不可进默认回归
- W1/W2 分级需在权限模型定稿时统一
- **内核侧观测缺口**：`max_impact_pct` 的 clamp 不出现在 ACT ack 里（executed=1 但值被改写/跳过），客户端只能靠读回发现（详见 §7.4）

## 7. qemu 真内核验证与两处缺陷修复（第二版新增）

装置：`/tmp/b099_qemu.py` 的同类脚本 `/tmp/w79_fix_qemu.py`（qemu + #60 内核 + 注入盘），
guest 内依次跑 `netlink_probe`、旧 `aikernel-shell netlink` CLI、`test_sched_live --live`、`dmesg`。
证据：`evidence/w79/sched/qemu/`（含最后一次启动的完整串口日志）。

### 7.1 缺陷 1：`io.max` 假成功（C2 违规）— 根因与修复

**现象**（qemu，修复前）：该内核 cgroup 有 io 控制器但**没有 `io.max` 文件**；
`sched_knob_set io.max` 返回 `OK: io.max (空) → (空)（写后读回一致）`，`ok=1`。

**根因（三层叠加）**：
1. `cg_apply` 用 `read_text()` 失败区分 ENOENT → 返回 **1（N/A）**；
2. `cmd_knob_set` 只把 `rc < 0` 当失败，`rc == 1` **落到成功分支**，把空的 `rec.before/after` 打印成"读回一致"；
3. `ai_sched_value_match("" vs "")` 对 io.max 全 max 请求返回"一致"，掩盖了空读回。

**修复**：
- 写前 `access(F_OK)` + `access(W_OK)` 双预检：不存在 → `N/A`（rc=1，**不创建空文件**）；不可写 → 失败；
- 空读回永不算一致：io.max 全 max 请求 → rc=2「已清空（读回无限制行）」；其余 → 回滚 +「读回为空，写入未生效」；
- `cmd_knob_set` / `param_set_apply` / `param_verify` / `snap_apply` 四处统一处理 1/2/-1；
- 单测新增：**五个 cgroup 旋钮**逐个删文件 → `N/A` + NOT_IMPLEMENTED 且不建文件；全 max → 「已清空」且不含"读回一致"；非清空 + 空读回 → 失败。

**qemu 复验**：`N/A: io.max 未写入：io.max 不可用：/sys/fs/cgroup/aikernel-sched/io.max 不存在（该内核/该设备不支持 io.max）`，审计 `result=fail`；`off` 路径记 `io.max N/A`；status 显示 `当前=N/A（文件不存在/不可读）`。

### 7.2 缺陷 2：NETLINK_AI ACT "Generic error" — 根因与结论

**结论：不是内核问题，也不是 W79 的传输层代码问题，而是 live 二进制链了 netlink 桩。**
`tests/test_sched` 链接 `test_sandbox_stubs.c`，其 `ai_nl_client_open()` 恒返回 `-1`
（`AI_ERR_GENERIC` → "Generic error"），ACT 从未发出。

**证明（qemu，真客户端）**：
```
[1] socket(AF_NETLINK,31)  rc=3  errno=0
[2] bind(nl_pid=0)         rc=0  errno=0   portid=269
[3] ai_nl_client_open      rc=0  errno=0
[4] REG  rc=0 ai_err=0 count=1 kern_errno=0
[5] ACT  rc=0 kern_errno=0 executed=1 hit=1 ai_err=0     (param=sched.nice)
[6] SENSE(max_records=1)   rc=0 kern_errno=0 records=1 bytes=104
```
`dmesg`：`AIKernel: policy act 'sched.nice' domain=1 param='sched.nice' ... executed=1 failed=0`。

**修复**：
- 新增 `tests/test_sched_live`（`-DAI_SB_REAL_NETLINK`，链 `runtime/netlink/ai_netlink_client.c` 真客户端），
  qemu/L1 的 10 旋钮验证以它为准；`test_sandbox_stubs.c` 的 netlink 桩加 `#ifndef` 保护。
- 新增 `tests/netlink_probe`（逐层 errno + 请求字段 + REG/SENSE/ACT），作为后续排障入口。
- `sched_status` 的可用性改为**真实 REG 握手**：`netlink-ai: 可用（REG 握手通过，内核已登记 portid 数=1）`；
  失败时打印 `unavailable（原因… errno=N …）`，不再以 `/proc/ai/control` 存在作为"可用"。

**历史路径对照**：`netlink_act_sched_nice`（既有工具）在 qemu 里先被 W74 租约闸门拒绝
（D3 需人工确认，非交互默认 N），**没有走到 NETLINK_AI**；因此"历史工具是否可用"用
`netlink_probe` 的 ACT（同 param、同 payload 布局）回答：可用。

### 7.3 真内核复跑暴露的第三个缺陷：`timeslice` 值槽位错

修复前 qemu `dmesg`：`sched.timeslice 394 (0.1ms)`、读回 `期望 30 实际 394` ——
工具把 **pid** 写进了全局 `base_slice`。内核 `core/ai_control.c:155` 的规则是：
`AI_CTRL_F_TASK` 参数取 `data[0]=pid,data[1]=value`；**非 task 参数取 `data[0]=value`**。
`sched.timeslice` 注册时没有 `F_TASK`，属全局参数。

修复：旋钮表加 `is_task` 标志（nice/affinity/oom_score=1，timeslice=0），`nl_act_task` 按标志填槽；
`task_apply` 对全局参数不再要求 pid；`sched_status` 对 timeslice 直接显示全局当前值。
修复后 qemu `dmesg`：`sched.timeslice 30 (0.1ms) -> base_slice 3000000 ns`，读回 30，恢复 20。

### 7.4 内核侧观测缺口：`max_impact_pct` clamp 不可见

2 核 guest 上 `sched.affinity` 范围 [0,1]，默认 `max_impact_pct=50%` → 允许幅度 0 →
请求 CPU1 被 clamp 回 0；又因 `requested == cur`，内核走"无变化→免应用"快路径，
但 **ack 仍报 `executed=1`**（dmesg 有 `clamped` 标记）。客户端无法从 ack 区分"真执行"与"被 clamp 后跳过"，
只能靠读回发现——本工具正是这样发现的（读回 0-1 ≠ 1 → 报失败）。
live 驱动在测试期间把 `/sys/kernel/ai/policy/max_impact_pct` 临时调到 100，结束后恢复，
才让 affinity 走通完整三态。建议内核后续把 clamped/跳过信息带回 ack（本棒未改内核）。

### 7.5 逐旋钮三态（qemu 真内核，`evidence/w79/sched/qemu/02-live-task-knobs.txt`）

| 旋钮 | 写前 | 写 | 读回 | 恢复 | 恢复读回 | 结论 |
|---|---|---|---|---|---|---|
| nice | 0 | 10 | 10 | 0 | 0 | PASS |
| oom_score | 0 | 500 | 500 | 0 | 0 | PASS |
| affinity | 0-1 | 1 | 1 | 0 | 0 | PASS（测试期 max_impact=100） |
| timeslice | 20 | 30 | 30 | 20 | 20 | PASS（修复后） |
| cpu.weight | 100 | 150 | 150 | 100（收尾 mode off） | 100 | PASS |
| cpu.max | max 100000 | 50000 100000 | 50000 100000 | max 100000（mode off） | max 100000 | PASS |
| cpu.max.burst | 0 | 20000 | 20000 | 0 | 0 | PASS |
| io.weight | default 100 | default 200 | default 200 | default 100 | default 100 | PASS |
| io.max | （文件不存在） | — | — | — | — | **N/A**（内核无该文件，明确失败） |
| sched.mode | off | static / off | 复验 5/5 | off | off | PASS |

A/B（qemu，TCG 慢速）：cpu 276.2 vs 1049.3 unit/s（p99 86.0 vs 6.2ms）；io 510.9 vs 1185.2；mix 303.2 vs 1207.6；
恢复 6 项一致；演练注入后 6 项一致、无残留进程；`live 结果：ALL OK`。

## 8. 变更文件清单

- 新增：`agent/ai/tools/sched_tools.c` / `.h`、`agent/ai/tests/test_sched.c`、`tests/netlink_probe.c`
- 注册表/执行器：`tools/gen_registry.py`、`tools/tool_registry.h`、`tools/tool_registry.c`、`tools/executor.c`
- 展示：`shell/commands/cmd_ask.c`、`cmd_tools.c`
- 审计：`tools/audit_capabilities.py`
- 构建与测试：`Makefile`、`tests/Makefile`、`tests/run_all.sh`、`.gitignore`（netlink_probe 产物）、`tests/test_sandbox_stubs.c`（netlink 桩可选化）、
  `tests/test_memory_api.c`、`tests/test_workspace.c`、`tests/test_exec_contract.c`、`tests/test_desktop_tools.c`、`tests/test_corpus_aliases.py`
- 生成物：`tools/tools.json`、`tools.openai.json`、`tool_catalog.txt`、`sme-seed-w51.jsonl`（`tools-sandbox.json` 仅时间戳变化）

未 commit（按任务要求）。
