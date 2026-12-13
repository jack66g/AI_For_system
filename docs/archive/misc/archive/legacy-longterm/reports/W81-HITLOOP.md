# W81-B / V3.2 规则命中观测闭环（采样 → 判定 → 三档响应 → 审计）

- 棒子：B（W81），分支 `w81b-hitloop`（main 未动），提交 `618085b`
- 基线：`3dcfd37`（main），**204 工具 / 21 通道 / 9 域 / seed 221**，`run_all` 50-50
- 交付后：**206 工具 / 21 通道 / 9 域 / seed 223**，`run_all` **51-51**，`audit --check` PASS
- 环境：L1 `⟨USER@HOST-1⟩`，宿主 Linux 6.8.0-138 + nftables v1.0.2
- 通道：沿用 `netintent`（不新增通道），新增 2 件工具：`net_hit_watch`、`net_hit_policy`

---

## 1. 设计

### 1.1 数据流

```
nft -j list ruleset ── ni_ruleset_snapshot() ──► table/chain/handle/
       counter(packets/bytes)/动作/comment/人话描述
       │  与上一拍比较（计数器回退按「重置」处理；首见规则 delta=0）
       ▼
滑动窗口累计（默认 60s）≥ threshold（默认 10 包）且冷却已过
       ▼
  alert（D1）     audit.log + events.jsonl + 快照；不动规则
  escalate（D3）  向命中规则所在链追加 ip saddr <escalate_src> counter drop
                  临时规则（comment=aikhit-esc-*），TTL 到期自动删
  degrade（D3）   把命中 drop/reject 规则替换成 counter+log 只记日志规则，
                  stop/清理时按原动作恢复
```

- 计数器读取没有另起 JSON 解析器：在 `net_intent.c` 里新增
  `ni_ruleset_snapshot()`，与 `nft_ruleset_summarize` 共用同一个
  mini-DOM 和 `render_match`/`render_action`。
- 规则身份 = `(table, chain, handle)`；`comment` 以 `aikhit-` 开头的规则
  （本模块自己加的升级/降级规则）不参与判定，避免自触发。
- 无 `counter` 表达式的规则 `packets=-1/has_counter=0`，**不会被假装看到**
  （不参与阈值判定）。

### 1.2 安全边界（写进代码）

1. 只操作 start 时显式给出的 `inet <table>`；不 `flush ruleset`，不碰其他表。
2. `escalate_src` 只接受 IPv4/IPv6 字面量与 `/前缀`（字符级校验），
   任何 nft 语法字符/分号/空白一律拒绝；降级用的规则文本来自 nft 自身
   `-a list chain` 输出，且整批 `delete+add` 先 `nft -c -f` 预检。
3. 后台进程：`start` 父进程只做 nft 可用性探测 + `flock` 单例 + fork 握手，
   3 秒内返回；采样循环在 `setsid` 子进程里。
4. `stop`：先 SIGTERM 等子进程自清理（最多 5s），超时才 SIGKILL，然后
   按持久化记录兜底清理；`flock` 保证同一时刻只有一个 cleanup 在跑。
5. 进程被 SIGKILL：`state=running` + 死 pid；`status` 报 `state=orphan`，
   下一次 `start`/`stop` 先撤升级规则、恢复降级规则，再继续。
6. 实测全部在 `ip netns aiktest`（发包端 `aikw81peer`）；`--live` 要求
   `AIK_TEST_NETNS=1` 且 `stat(/var/run/netns/aiktest).st_ino ==
   stat(/proc/self/ns/net).st_ino`，否则 REFUSE。宿主只读 `nft list`。

### 1.3 判定参数（`net_hit_policy` 可配）

| 键 | 默认 | 范围 | 说明 |
|---|---|---|---|
| threshold | 10 | 1..1e9 | 窗口内命中包数阈值 |
| window | 60s | 1..3600 | 滑动窗口；`window ≤ interval*256`（样本上限） |
| interval | 5s | 1..300 | 采样周期；不得大于 window |
| cooldown | 60s | 0..86400 | 同一规则再次触发的最小间隔 |
| chain / handle | 空 / 0 | — | 只观测某链/某条规则 |
| escalate_src | 空 | IPv4/IPv6/前缀 | level=escalate 时必填 |
| escalate_ttl | 60s | 5..3600 | 升级规则 TTL，不允许关成 0 |

`level` **不放进策略文件**：它是每次 `start` 的显式授权决定
（alert=D1；escalate/degrade=D3），避免 D1 配置悄悄放开规则写权限。
运行中的采样器每拍重读检测参数（threshold/window/interval/cooldown/
chain/handle，≤interval 秒生效）；level/escalate_src/escalate_ttl 固定在 start 时。

---

## 2. 工具（2 件，channel=`netintent`）

| 工具 | risk | danger | 作用 |
|---|---|---|---|
| `net_hit_watch` | W1 | status→D0；start alert→D1；start escalate/degrade→**D3**；stop→D1 | start/stop/status 合一的后台采样器 |
| `net_hit_policy` | W1 | get→D0；set→D1 | 阈值配置（get/set） |

参数（JSON schema 已写入 `tools.json`/`tools.openai.json`）：

- `net_hit_watch`：`action`(start|stop|status，必填)、`table`、`level`、
  `interval`、`threshold`、`window`、`cooldown`、`chain`、`handle`、
  `escalate_src`、`escalate_ttl`
- `net_hit_policy`：`action`(get|set)、threshold/window/interval/cooldown/
  chain/handle/escalate_src/escalate_ttl

返回值：start 返回 pid/运行态/生效参数/表是否存在/前残留清理计数；
status 返回 state（not-running/running/orphan/stopped）、剩余 TTL、
降级规则清单、audit.log/daemon.log 尾部；stop 返回信号方式与清理计数。

### 2.1 状态目录

root: `/run/aik-nft-hit`；非 root: `/tmp/aik-nft-hit-<uid>`；
`AIKERNEL_NFT_HIT_DIR` 可覆盖（测试/证据用）。目录 0700、文件 0600：

```
state pid run.cfg policy.json audit.log events.jsonl daemon.log
escalations degraded snap-<epoch>-<handle>.nft daemon.lock
```

- `audit.log`：每次触发一行，含规则、计数、阈值、动作、结果、快照路径；
  生命周期（WATCH-START/STOP、ESCALATE-EXPIRE/WITHDRAW、DEGRADE-RESTORE、
  ORPHAN-DETECTED、SAMPLE-ERROR）也写这里。
- `events.jsonl`：结构化事件（ts/rule/handle/delta_packets/window_packets/
  threshold/window/action/result/snapshot/escalation_handle/expires）。
- `snap-*.nft`：每次触发时 `nft list table inet <t>` 的快照。
- `escalations`：`comment table chain handle expires src`；
  `degraded`：`table chain orig_handle new_handle action match`。

---

## 3. 改动清单（28 文件，+4106 / −50）

**新增**
- `agent/ai/tools/net_hit.c`（2440 行）、`tools/net_hit.h`
- `agent/ai/tests/test_net_hit.c`（853 行，94 checks；`--live` 在 netns）

**6 处注册（逐项落实）**
1. `tools/gen_registry.py`：`netintent_tools()` 增 2 件定义/schema、
   `SUB_MAP` 2 条（netsec）、`EXPECTED_TOOL_COUNT` 204→206、
   `EXPECTED_TOOL_NAMES` 追加 2 名、清单 SHA-256 重算
   `bc741585…c31280`、`CH_NETINTENT` 返回说明更新
2. `tools/tool_registry.h`：通道注释 4 件→6 件
3. `tools/tool_registry.c`：`"netintent"` → 枚举（通道已有，未改语义）
4. `tools/executor.c`：通道审计标签更新；分发仍走 `TOOL_CH_NETINTENT`
5. `shell/commands/cmd_ask.c` / `cmd_tools.c`：`netintent` 名称映射（已有）
6. `tools/audit_capabilities.py`：`EXPECTED_TOOLS=206`、
   `EXPECTED_SEED_COUNT=223`、`tool=206`、SHA 同步

**其余接线**
- `tools/net_intent.c/.h`：`ni_ruleset_snapshot()`（规则级 counter 快照）+
  `net_hit_*` 分发到 `net_hit.c`
- `policy/ai_lease.c`：`json_has_value()` + 动态分级：
  `net_hit_watch status→D0 / start alert→D1 / start escalate|degrade→D3`；
  `net_hit_policy get→D0 / set→D1`
- `Makefile`：源清单加 `net_hit.c`
- `tests/Makefile`：`SB_EXEC_SRCS`/`MEM_ALL_SRCS` 加 `net_hit.c`、
  `test_net_intent` 链接 `net_hit.c`、新增 `test_net_hit` 目标
- `tests/run_all.sh`：测试数组加 `test_net_hit`
- `tests/test_lease.c`：+8 条 D0/D1/D3 断言
- 注册表计数口径：`test_app_profile.c` / `test_bpf.c` /
  `test_desktop_tools.c` / `test_exec_contract.c` / `test_memory_api.c` /
  `test_sched.c` / `test_workspace.c` / `test_corpus_aliases.py` 204→206、
  221→223
- 生成物由 `gen_registry.py` 单源重生成：`tools.json`、
  `tools.openai.json`、`tools-sandbox.json`、`tool_catalog.txt`、
  `sme-seed-w51.jsonl`、`tools_report.txt`

---

## 4. 测试与自查（原文）

### 4.1 `bash tests/run_all.sh 2>&1 | tail -5`

```
PASS tests/test_tls_gateway.py
PASS audit_capabilities --check

SUMMARY: pass=51 fail=0
ALL PASS
```

（基线 50 → 51，新增 `test_net_hit`；回归全绿）

### 4.2 `python3 tools/audit_capabilities.py --check 2>&1 | tail -2`

```
W75 CHECK PASS
objects=97 read_any=94/97 (96.9%) direct=87 (89.7%) semantic_structured=68 (70.1%) write=67/75 (89.3%) gaps=33 (P0=0 P1=13 P2=15 P3=5 closed=3) tools=206 domains=9 desktop=20 seed=223
```

### 4.3 `test_net_hit`（非 root，零副作用）

```
ALL PASS (checks=69 skips=0)
```

覆盖：配置解析/校验（阈值/窗口/interval 关系、level/src/chain/handle）、
滑动窗口累计/淘汰/容量、冷却判定、`nft -a list chain` 文本解析
（handle 精确匹配、counter 剥离、多行/跳转/语句分隔符拒绝）、
`ni_ruleset_snapshot`（counter/动作/comment/table 过滤/坏 JSON/截断）、
策略 get/set 往返与非法参数、status/stop 诚实错误、死 pid→orphan、
start 非 root→明确权限错误（`权限不足 … root/CAP_NET_ADMIN`）、
未知工具拒绝。

### 4.4 `test_net_hit --live`（root + netns aiktest）

```
  alert 计数：before=0 after=12（delta=12）
...
ALL PASS (checks=94 skips=1)
```

唯一 skip 是 `start-nonroot-rej`（root 下不适用，run_all 非 root 已覆盖）。

---

## 5. 一次真实触发的时间线（证据原文）

表：`ip netns exec aiktest` 内 `inet aik_hitloop`，base chain `input`
`policy accept` + `udp dport 9999 counter drop`；流量从 `aikw81peer`
（⟨ADDR-1⟩）真发 UDP 到 ⟨ADDR-2⟩:9999。

```
[2026-11-01 04:41:53] WATCH-START table=inet aik_hitloop level=alert interval=1s window=4s threshold=5 cooldown=30s
[2026-11-01 04:41:56] TRIGGER rule="inet aik_hitloop input #2" desc="UDP 目的端口 9999 → 拒绝并丢弃" delta=12 total=12 threshold=5 window=4s action=alert result=event-only（不动规则） snapshot=.../state/snap-1793479316-2.nft
[2026-11-01 04:41:56] WATCH-STOP pid=801780 uptime=3s triggers=1 escalations_withdrawn=0 degraded_restored=0
[2026-11-01 04:41:56] WATCH-START table=inet aik_hitloop level=escalate interval=1s window=4s threshold=3 cooldown=30s
[2026-11-01 04:41:57] TRIGGER rule="inet aik_hitloop input #2" ... delta=12 total=12 threshold=3 window=4s action=escalate result=escalation-added handle=4 ttl=5s src=⟨ADDR-1⟩/32（TTL 到期自动撤）
[2026-11-01 04:42:01] ESCALATE-EXPIRE rule=inet aik_hitloop input#4 expires=1793479321 result=withdrawn
[2026-11-01 04:42:06] WATCH-STOP pid=801795 uptime=10s triggers=1 escalations_withdrawn=0 degraded_restored=0
[2026-11-01 04:42:06] WATCH-START table=inet aik_hitloop level=degrade interval=1s window=4s threshold=3 cooldown=30s
[2026-11-01 04:42:06] TRIGGER rule="inet aik_hitloop input #2" ... delta=24 total=24 threshold=3 window=4s action=degrade result=degraded orig_handle=2 new_handle=6 action=drop（原动作已记录，stop/清理时恢复）
[2026-11-01 04:42:08] DEGRADE-RESTORE rule=inet aik_hitloop input#6 orig_handle=2 action=drop reason=daemon-stop
[2026-11-01 04:42:08] WATCH-STOP pid=801823 uptime=2s triggers=1 escalations_withdrawn=0 degraded_restored=1
```

关键现场（`--live` 输出）：

```
  alert 计数：before=0 after=12（delta=12）
ok live-alert-trigger
ok live-alert-event-json
ok live-audit-fields
ok live-alert-no-rule-change
ok live-escalate-trigger
ok live-escalate-rule-present
ok live-escalate-status-ttl
ok live-escalate-ttl-withdraw
ok live-escalate-expire-audit
ok live-degrade-log-rule
ok live-degrade-stop-restore
ok live-degrade-original-restored
ALL PASS (checks=94 skips=1)
```

升级规则现场（`07-chain-escalate.txt`）：

```
table inet aik_hitloop {
	chain input { # handle 1
		type filter hook input priority filter; policy accept;
		udp dport 9999 counter packets 24 bytes 696 drop # handle 2
		ip saddr ⟨ADDR-1⟩ counter packets 0 bytes 0 drop comment "aikhit-esc-1793479316-2" # handle 4
	}
}
```

降级规则现场（`08-chain-degrade.txt`）：

```
table inet aik_hitloop {
	chain input { # handle 1
		type filter hook input priority filter; policy accept;
		udp dport 9999 counter packets 12 bytes 348 log prefix "aik-hit-degraded " comment "aikhit-deg-2" # handle 6
	}
}
```

（stop 后恢复为 `udp dport 9999 counter ... drop`；`live-degrade-original-restored` PASS。）

---

## 6. 宿主零改动

```
host ruleset bytes before: 0
host ruleset bytes after: 0
host ruleset diff lines: 0
netns after: []
```

`12-host-ruleset.diff` 为空（0 行）；netns 已删除。

---

## 7. 未解决项 / 已知限制（如实）

1. **未在 AIKernel 定制内核上复验**：实测跑在 L1 宿主 Linux 6.8.0-138 +
   nftables 1.0.2。工具只调用户态 `nft`，没有在 alpha.14 ISO 内实跑。
2. **没有模型端到端**：工具经 `exec_net_intent_channel()`（executor 同一
   分发入口）验证，schema 经 `audit`/`test_registry_manifest` 校验；
   没有可用模型，未跑「模型 → tool_call → 工具」全链路。
3. **D3 TTY 确认流程未实跑**：`test_lease` 断言
   `net_hit_watch start escalate/degrade → D3`，但没有用真实 TTY/带外
   审批走一遍。
4. **TTL 撤销精度 = 采样周期**：daemon 在每拍开头检查过期（默认 5s，
   证据里 interval=1s）；daemon 被杀时升级规则会留到下一次
   `start`/`stop`（status 标 orphan；`/run` 重启即清）。
5. **`degrade` 只支持单行 accept/drop/reject 规则**：多行（集合换行）、
   jump/goto/return 规则明确拒绝（`只支持降级 accept/drop/reject 单动作
   规则`）；降级文本来自 nft listing，整批先 `nft -c -f` 预检，失败零副作用。
6. **`escalate` 追加在链尾**：如果链里更早的 drop 规则已经匹配同一流量，
   新规则可能看不到包（证据里 escalation 规则 counter=0）。它的语义是
   「对命中的这条链追加更严格的隔离条件」，不是插队；需要插队时应把
   目标链/顺序设计进策略。
7. **单采样器/单表**：同一 uid 同时只能有一个 watcher，start 后表固定；
   跨表观测需 stop 再 start。`nft -j list ruleset` 上限 512KB，超限报
   `SAMPLE-ERROR kind=nft -j 输出被截断`（不会解析半截 JSON）。
8. **窗口样本上限**：`window/interval ≤ 256`（每规则 256 个增量样本），
   更长窗口需增大 interval；超出直接拒绝，不静默缩短。
9. **`status` 本身不删规则**：只报告 `state=orphan`；清理发生在下一次
   `start`/`stop`（避免 D0 只读工具产生副作用）。
10. **`net_hit_policy set` 不改变 level**：level 是每次 start 的 D3 授权
    决定；策略里写了 level 会被明确拒绝。

---

## 8. 证据索引

`~/aikernel-longterm/evidence/w81b/`

| 文件 | 内容 |
|---|---|
| `w81b-hitloop-evidence.sh` | 可重跑证据脚本（netns 搭建/live/宿主 diff/清理） |
| `00-host-ruleset-before.txt` / `11-host-ruleset-after.txt` / `12-host-ruleset.diff` | 宿主规则集前后一致（0 字节 / 0 行 diff） |
| `01-aiktest-links.txt` / `01-peer-links.txt` | netns 接口与地址 |
| `02-table-before.txt` | netns 内初始表（drop+counter） |
| `03-live.txt` | 完整 live 输出（94 checks） |
| `04-audit.log` | 审计原文（触发/升级/过期/降级/恢复/生命周期） |
| `05-events.jsonl` | 结构化事件流 |
| `06-daemon.log` | 采样器启停日志 |
| `07-chain-escalate.txt` / `08-chain-degrade.txt` | 升级/降级现场链原文 |
| `09-timeline.txt` | 过滤后的完整时间线 |
| `10-netns-final-ruleset.txt` | netns 内终态（表已由测试删除） |
| `state/` | 本次运行的完整状态目录（run.cfg/audit/events/snap） |

---

## 9. 工程备注

`--live` 首轮暴露了一个真实缺陷：轨迹表 `tn` 在 `while` 采样循环内声明，
每拍从 0 重建，导致滑动窗口/冷却状态丢失（升级规则每秒重复添加）。
修复为跨拍保留 `tn` 并在每拍清零每条轨迹的 `seen` 标记；修复后
`cooldown=30s` 只触发一次，TTL 正常撤销。证据目录是修复后的最终运行。
