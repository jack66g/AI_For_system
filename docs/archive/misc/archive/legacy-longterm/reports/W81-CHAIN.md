# W81 E1 — conntrack 事件流 + 攻击链关联

- 分支：`w81e-chain`（从 `main` `5e8d644` 拉出；未动 `main`）
- 提交：`e070396`（`feat(netchain): conntrack 事件流 + 攻击链关联（W81 E1）`）
- 通道：`netchain`（第 22 个通道）；工具：`net_chain_watch` / `net_chain_rules`
- 基线 → 交付：**208 工具 / 21 通道 / 9 域 / seed 225 / run_all 52** →
  **210 工具 / 22 通道 / 9 域 / seed 227 / run_all 53**
- 定位：把连接事件变成**可读的攻击链**；**只观测，不自动封禁**（封禁闭环在
  B 棒 `net_hit` 三档响应里，本模块不重复造）

---

## 1. 事件源与诚实降级

按优先级自动选择，三档都只读：

| 优先级 | 事件源 | 本机实测 | 说明 |
|---|---|---|---|
| 1 | `/proc/net/nf_conntrack` | **不可用** | 内核 `# CONFIG_NF_CONNTRACK_PROCFS is not set`，文件不存在（ENOENT） |
| 2 | `conntrack` 命令（`conntrack -L` 快照） | **未安装** | 不强制依赖；装了才走这条，没装自动降级 |
| 3 | 内置 `ctnetlink` dump（`NETLINK_NETFILTER` / `CTNETLINK`） | **可用（root）** | 无外部库依赖；非 root 返回 EPERM，如实报权限不足 |

关键点：
- 三档可用性在 `net_chain_watch status` / `start` 输出里**逐条原文标注**
  （不存在的原因、未安装、权限不足、表为空）。
- **三档全部不可用时 `start` 直接失败**，列出三档原因，零副作用，绝不静默
  成功（证据见 §6.3）。
- 表为空不是错误：状态标 `table=empty（0 条连接；采样继续，不报错）`。
- `nf_conntrack_acct=0` 时 `packets/bytes` 不可用，状态明确写
  `acct=off（packets/bytes 不可用：nf_conntrack_acct=0）`；关联规则只依赖
  连接事件，不假装有计数。

> 为什么加第 3 档：本机内核根本没有 procfs 接口且未装 conntrack 包。
> 若只按前两档，本功能在这台机器上只能"永远不可用"，无法产出任何真实证据。
> 内置 ctnetlink 是**同一条内核数据的另一条只读读取路径**，不引入外部依赖，
> 且仍把 procfs/命令两档的不可用原因原样报告给用户。

---

## 2. 采样器

`net_chain_watch start` 分叉 `setsid` 后台进程，父进程只做事件源探测 +
`flock` 单例 + 握手，随后立即返回，不阻塞会话。

- 周期：`interval` 默认 **2s**（1..300 可配）
- 状态目录：`AIKERNEL_NET_CHAIN_DIR` 优先；root `/run/aik-net-chain`；
  非 root `/tmp/aik-net-chain-<uid>`（0700 目录 / 0600 文件）
- 文件：`state pid run.cfg rules.json status.json audit.log events.jsonl
  daemon.log daemon.lock`
- 基线：首拍只建立基线（`PRIMED`），已有连接不产生事件；之后每拍把
  "上一拍不存在、本拍存在"的连接视为新连接进滑动窗口。
- 采样失败：写 `SAMPLE-ERROR`，重置基线（避免下一拍把旧连接全当新连接）；
  最多每 30s 重探一次事件源，恢复/切换写 `SOURCE-SWITCH`。
- `stop`：SIGTERM 等自清理，5s 不退才 SIGKILL；无规则需撤回（本模块从不
  写 nft）。

---

## 3. 关联规则（全部可配）

规则只看窗口内**新出现的连接事件**；阈值在 `rules.json`（0600），运行中
每拍重读，≤interval 秒生效。

| 类型 | 判定 | 默认 |
|---|---|---|
| `scan` | 同一源在 `scan_window` 内访问 ≥ `scan_ports` 个不同目的端口 | 60s / 15 个 |
| `lateral` | 同一源在 `lateral_window` 内连 ≥ `lateral_hosts` 个不同目的主机的**同一目的端口** | 60s / 3 台 |
| `burst` | 同一 `(源,目的)` 的连接数：前窗 ≥1 且 ≤ `burst_low`，当前窗 ≥ `burst_min` 且 ≥ `burst_ratio` × 前窗 | 30s / 8 / 4× / 前窗≤3 |

防刷：同键（`scan|src`、`lateral|src|dport`、`burst|src|dst`）在 `cooldown`
（默认 60s）内不重复触发。

命中事件 JSON（同时写 `events.jsonl` 与 `audit.log`）：

```json
{"ts":1793482883,"time":"2026-11-01 05:41:23","type":"scan","src":"127.0.0.1","dsts":["127.0.0.1"],"ports":[30009,30015,30018,...],"window":10,"evidence_count":20,"prev_count":0,"cur_count":0,"threshold":12,"rule":"scan_ports>=12","source":"ctnetlink","netns":"aikw81e","action":"observe","note":"只观测，不封禁"}
```

字段固定包含任务要求的 `type / src / dsts / ports / window /
evidence_count`，另附 `prev_count/cur_count/threshold/rule/source/netns/
action`。

---

## 4. 工具面

| 工具 | 风险 | D 级 | 说明 |
|---|---|---|---|
| `net_chain_watch` | W1 | start/stop **D1**；status D0 | start/stop/status 合一；只观测 |
| `net_chain_rules` | W1 | set **D1**；get D0 | 阈值 get/set；只改检测参数 |

`net_chain_watch` 参数：`action`（必填）+ 全部阈值
`interval/scan_window/scan_ports/lateral_window/lateral_hosts/
burst_window/burst_ratio/burst_min/burst_low/cooldown/netns`。
`net_chain_rules` 参数：`action`（get/set，默认 get）+ 同一组阈值。

**只读边界**：`net_chain.c` 没有任何 nft 写调用；不封禁、不改路由/防火墙/
网络配置。`netns` 参数只是事件/审计文本标注，**不会切换命名空间**——采样器
观测它当前所在的 netns。

---

## 5. 注册与生成物

注册/接线点（全部已改）：

1. `tools/tool_registry.h`：`TOOL_CH_NETCHAIN` 枚举 + 通道注释
2. `tools/tool_registry.c`：`"netchain"` 字符串映射 + `channel_str` 名称数组
3. `tools/executor.c`：`case TOOL_CH_NETCHAIN` 分发 + 审计通道标签
4. `shell/commands/cmd_ask.c` / `cmd_tools.c`：通道展示名
5. `policy/ai_lease.c`：D 级分类（status/get D0；start/stop/set D1）
6. `tools/gen_registry.py`：通道常量 + 两件工具定义 + `SUB_MAP`（netsec）+
   `EXPECTED_TOOL_COUNT/NAMES/SHA256` 锚点 + 报告通道循环
7. `tools/audit_capabilities.py`：`CHANNEL_CASE` + 计数/seed 锚点
8. `Makefile` / `tests/Makefile` / `tests/run_all.sh`：源码与测试接入
9. 生成物：`tools.json` / `tools.openai.json` / `tools-sandbox.json`（不变，
   仍 7 件）/ `tool_catalog.txt` / `tools_report.txt` / `sme-seed-w51.jsonl`
10. 既有硬编码 208 的测试（app_profile/bpf/desktop/exec_contract/memory/
    sched/workspace/workspace_net）同步到 210；corpus 测试同步到 227

---

## 6. 验证与证据

### 6.1 全量回归

```
SUMMARY: pass=53 fail=0
ALL PASS
```

`run_all` 末尾 5 行原文：

```
PASS tests/test_tls_gateway.py
PASS audit_capabilities --check

SUMMARY: pass=53 fail=0
ALL PASS
```

（完整日志：`/tmp/w81e-runall3.log`。）

`audit --check` 原文：

```
W75 CHECK PASS
objects=97 read_any=94/97 (96.9%) direct=87 (89.7%) semantic_structured=68 (70.1%) write=67/75 (89.3%) gaps=33 (P0=0 P1=13 P2=15 P3=5 closed=3) tools=210 domains=9 desktop=20 seed=227
```

新增 `test_net_chain`：非 root 57 项纯函数/IO 断言；`--live` 79 项
（1 skip：root 下不测"非 root 拒绝"分支）。

### 6.2 真流量证据（netns `aikw81e`，只在该 netns 内造）

复现命令：

```bash
sudo ip netns add aikw81e
sudo ip netns exec aikw81e ip link set lo up
cd ~/aikernel-repo-alpha11/agent/ai/tests
sudo ip netns exec aikw81e env AIK_TEST_NETNS=1 AIK_W81E_NETNS=aikw81e \
  AIK_W81E_EVIDENCE_DIR=~/aikernel-longterm/evidence/w81e1/run-live \
  ./test_net_chain --live
```

测试夹具只在测试 netns 内加一条 `ct state new` 规则激活 conntrack；被测工具
本身不写任何 nft 规则。

**scan**：对 `127.0.0.1` 的 20 个端口（30000..30019）各发一个 UDP 包：

```json
{"ts":1793482883,"time":"2026-11-01 05:41:23","type":"scan","src":"127.0.0.1","dsts":["127.0.0.1"],"ports":[30009,30015,30018,30013,30001,30008,30002,30000,30014,30005,30003,30011,30007,30019,30017,30012,30006,30016,30004,30010],"window":10,"evidence_count":20,"prev_count":0,"cur_count":0,"threshold":12,"rule":"scan_ports>=12","source":"ctnetlink","netns":"aikw81e","action":"observe","note":"只观测，不封禁"}
```

**lateral**：同源对 `127.0.0.2..6` 的 **同一端口 4444**：

```json
{"ts":1793482884,"time":"2026-11-01 05:41:24","type":"lateral","src":"127.0.0.1","dsts":["⟨ADDR-1⟩","⟨ADDR-2⟩","⟨ADDR-3⟩","⟨ADDR-4⟩","⟨ADDR-5⟩"],"ports":[4444],"window":10,"evidence_count":5,"prev_count":0,"cur_count":0,"threshold":3,"rule":"lateral_hosts>=3@dport=4444","source":"ctnetlink","netns":"aikw81e","action":"observe","note":"只观测，不封禁"}
```

**burst**：同一 `127.0.0.1 -> ⟨ADDR-6⟩:5555` 前窗 2 条、当前窗 8 条：

```json
{"ts":1793482891,"time":"2026-11-01 05:41:31","type":"burst","src":"127.0.0.1","dsts":["⟨ADDR-6⟩"],"ports":[5555],"window":5,"evidence_count":8,"prev_count":2,"cur_count":8,"threshold":5,"rule":"burst cur>=5 && cur>=3x prev(2)","source":"ctnetlink","netns":"aikw81e","action":"observe","note":"只观测，不封禁"}
```

审计原文（`audit.log`，逐字）：

```
[2026-11-01 05:41:20] WATCH-START pid=827072 source=ctnetlink interval=1s scan(window=10s,ports>=12) lateral(window=10s,hosts>=3) burst(window=5s,min=5,ratio=3,low<=2) cooldown=30s netns=aikw81e（只观测，不封禁）
[2026-11-01 05:41:20] SAMPLE-EMPTY entries=0（conntrack 表为空；采样继续，不报错）
[2026-11-01 05:41:20] PRIMED source=ctnetlink entries=0（建立基线；已有连接不产生事件）
[2026-11-01 05:41:23] CHAIN type=scan src=127.0.0.1 dsts=127.0.0.1 ports=30009,30015,30018,30013,30001,30008,30002,30000,30014,30005,30003,30011,30007,30019,30017,30012,30006,30016,30004,30010 window=10s evidence=20 prev=0 cur=0 threshold=12 rule=scan_ports>=12 source=ctnetlink netns=aikw81e action=observe（只观测，不封禁）
[2026-11-01 05:41:24] CHAIN type=lateral src=127.0.0.1 dsts=⟨ADDR-1⟩,⟨ADDR-2⟩,⟨ADDR-3⟩,⟨ADDR-4⟩,⟨ADDR-5⟩ ports=4444 window=10s evidence=5 prev=0 cur=0 threshold=3 rule=lateral_hosts>=3@dport=4444 source=ctnetlink netns=aikw81e action=observe（只观测，不封禁）
[2026-11-01 05:41:31] CHAIN type=burst src=127.0.0.1 dsts=⟨ADDR-6⟩ ports=5555 window=5s evidence=8 prev=2 cur=8 threshold=5 rule=burst cur>=5 && cur>=3x prev(2) source=ctnetlink netns=aikw81e action=observe（只观测，不封禁）
[2026-11-01 05:41:31] WATCH-STOP pid=827072 uptime=11s samples=12 new_connections=35 events=3 errors=0（只观测，无规则需撤回）
```

完整文件：
`~/aikernel-longterm/evidence/w81e1/{events.jsonl,audit.log,live-start.txt,
live-status-empty-table.txt,live-status-after.txt,live-stop.txt,live-rules.json,
live-test.log,degrade-*,env.txt}`。

### 6.3 空表 / 不可用 / 权限不足的诚实输出

**空表**（start 后、造流量前）：`live-status-empty-table.txt`

```
last_sample:
  source=ctnetlink
  entries=0
  table=empty（0 条连接；采样继续，不报错）
  acct=off（packets/bytes 不可用：nf_conntrack_acct=0）
source_probe:
  procfs=不可用：/proc/net/nf_conntrack 不存在（内核未启用 CONFIG_NF_CONNTRACK_PROCFS 或 nf_conntrack 未加载）
  conntrack_cmd=不可用：未安装 conntrack 命令（不强制依赖，自动降级）
  ctnetlink=可用：内置 ctnetlink dump（0 条，表为空）
  active=ctnetlink
```

**非 root / 全部不可用**（`degrade-start-error.txt`）：

```
ERROR: conntrack 事件源不可用：procfs=不可用：/proc/net/nf_conntrack 不存在（内核未启用 CONFIG_NF_CONNTRACK_PROCFS 或 nf_conntrack 未加载）；conntrack 命令=不可用：未安装 conntrack 命令（不强制依赖，自动降级）；ctnetlink=不可用：权限不足：需要 root/CAP_NET_ADMIN（Operation not permitted）
  procfs=不可用：...
  conntrack_cmd=不可用：...
  ctnetlink=不可用：权限不足：...
未启动、零副作用。可先 net_chain_watch status 复核事件源可用性。
```

环境原文（`env.txt`）：

```
Linux ⟨VM-1⟩ 6.8.0-138-generic ... x86_64 GNU/Linux
CONFIG_NF_CONNTRACK=m
# CONFIG_NF_CONNTRACK_PROCFS is not set
conntrack: absent
```

---

## 7. 未做到 / 局限（如实）

1. **本机 procfs 事件源无法实测**：内核 `CONFIG_NF_CONNTRACK_PROCFS` 未开，
   `/proc/net/nf_conntrack` 永远不存在。解析器已用真实 procfs 行格式做单测，
   但 live 证据走的是内置 ctnetlink，不是 procfs 轮询。
2. **`conntrack -E` 未使用**：本机未安装 `conntrack`，`-E` 事件订阅路径没有
   实测；代码只实现了 `conntrack -L` 快照降级（装了才走）。没有强依赖。
3. **`packets/bytes` 实测不可用**：本机 `nf_conntrack_acct=0`，计数全空。
   状态如实标 `acct=off`；规则按连接事件工作，不依赖计数。
4. **轮询可能漏掉短命连接**：周期默认 2s，生命周期短于一个采样周期的连接
   可能看不到；没有实现内核事件订阅（`ctnetlink` 的 `-E` 组播）作为补充。
5. **只观测当前 netns**：工具不支持跨 netns 采样/切换；live 证据是在
   `ip netns aikw81e` 内运行的。`netns` 参数只是文本标注。
6. **IPv6 仅单测**：解析器支持 IPv6 文本，live 证据只造了 IPv4/UDP；
   TCP 扫描未单独造（UDP 端口扫描是真实扫描，20 个不同目的端口）。
7. **容量上限**：单拍最多 4096 条连接、128 个源、每源 512 个观测；超出会
   截断/丢弃（内部计数存在但未在 status 展示）。
8. **不做封禁**（设计如此）：本模块没有 nft 写路径；响应动作在 B 棒
   `net_hit`，不重复造。
9. 未碰生产 VM `⟨ADDR-7⟩`，未重编内核/ISO，未重启服务。
