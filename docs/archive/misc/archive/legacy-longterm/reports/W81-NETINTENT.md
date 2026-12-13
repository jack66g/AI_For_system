# W81-A / V3.1 网络意图 ↔ nft 规则双向编译

- 棒子：A（W81），分支 `w81a-netintent`（main 未动），提交 `cfaf311`
- 环境：L1 `⟨USER@HOST-1⟩`，宿主 Linux 6.8.0-138-generic + nftables v1.0.2
- 基线（复核过）：197 工具 / 19 通道 / 9 域 / seed 214 / `run_all` 48-48
- 交付后：**201 工具 / 20 通道 / 9 域 / seed 218 / `run_all` 49-49**，`audit --check` PASS

---

## 1. 设计与边界

### 1.1 正向：自然语言 → nft 规则集

```
意图文本/结构化参数
   │  ni_parse_intent()   封闭语法解析（不猜测、不吞错、不认识就报错）
   ▼
struct ni_intent（规则表 + 方向 + 默认策略）
   │  ni_compile()        由解析结果格式化出规则文本（不拼模型原文）
   ▼
nft 规则文本 ── ni_diff() ──► 与现网同表做行级 LCS 差异（- 现网 / + 目标）
   │
   │  nft -c -f 语法预检（不生效）
   ▼
nft_intent_apply：快照 → 预检 → `nft -f` 单批次原子应用 → 回读抽查 → 挂看门狗
```

- **语法面**（封闭，故意不支持原生 nft 片段）：
  - 动作：允许/放行/开放/许可/准入、拒绝/禁止/阻断/拦截/屏蔽/丢弃；allow/accept/permit、deny/drop/block/reject
  - 端口：`22`、`8080-8090`、`1000~2000`、`1000 至 2000`；分隔符 `, ， 、 ; ；` 空白
  - 协议：`tcp`/`udp`/`icmp`，可逐条后缀 `53/udp`
  - 方向：进来/入站/传入/inbound、出去/出站/外发/outbound
  - 默认策略：其他全拒/默认拒绝/default deny、默认放行/default accept
  - 默认策略缺省时按语义推导：只有放行 → `drop`（白名单）；只有拒绝或两者都有 → `accept`（黑名单）
- **注入面为零**：生成的文本只由「校验过的表名 + 枚举协议 + 整数端口 + 枚举策略」格式化而来。意图里的 `; $( ) ` && reboot` 等字符既不能进入端口解析，也不会进入规则文本（有单测断言规则文本里不含 `reboot`/`rm -rf`/反引号/`$(`）。
- **命名空间**：表名 `[a-z_][a-z0-9_]{0,14}`，默认 `aik_intent`；只操作这一张表，`delete table` 只针对本表，**绝不 `flush ruleset`**。
- **方向**：`in` → `hook input` + `iif "lo"`；`out` → `hook output` + `oif "lo"`。
- 固定放行 `ct state established,related` 与回环，避免"一上线就把自己已有的连接掐了"。
- `priority filter`（不是数字 0）是刻意的：与 `nft list` 的规范化输出逐字一致，diff 才不会被无意义的 `priority 0`↔`priority filter` 噪声淹没。

### 1.2 安全闸（三层，全部在代码里，不靠提示词）

1. **应用前语法校验**：`nft -c -f` 全量预检，失败立即返回、零副作用。
2. **锁死拦截**：`dir=in` 且默认 `drop` 且未放行 `22/tcp` → apply **一律拒绝**，除非显式 `allow_lockout=true`。这条闸在 root 检查之后、快照之前，拒绝时不产生任何文件/规则变更。
3. **60 秒自动回滚**：apply 成功即 `fork + setsid` 一个脱离会话的看门狗，`arm_seconds`（默认 60，下限 10，上限 600）内没有 `nft_intent_confirm action=confirm` 的决定，就自动 `delete table` + 恢复快照并写日志。
   - 决定文件用 `O_EXCL` 抢占（`confirmed` / `auto-rollback` / `manual-rollback`），confirm 与看门狗**只有一方生效**，不存在"确认了又被回滚"的竞态。
   - 回滚执行用 `flock` 串行化，手动回滚与自动回滚并发也只会删一次。
   - **不允许把保护窗关成 0**：`arm_seconds < 10` 直接拒绝。

其它闸门：
- 同表已有 `armed` 会话时再次 apply 一律拒绝（防止两次下发互相覆盖回滚凭据）。
- 现网表状态读不出来（无权限/未知错误）→ 拒绝下发，因为**没有可靠回滚凭据就不下发**。
- 快照 = `nft list table inet <tbl>` 原文 + 「原本是否存在」标记；回滚 = `delete table`（幂等容忍已不存在）+ 快照原文重新载入。
- 可选 `expect_digest`：把 compile 输出的 digest 传给 apply，参数漂移/预览被掉包即拒发。

### 1.3 反向：现网规则 → 人话摘要

`nft -j list ruleset` → 本地 mini JSON DOM（深度 ≤64、节点 ≤50000）→ 三段式摘要：

```
== 默认策略 ==      每条 base chain 的 hook/type/priority/policy + 「未匹配一律丢弃/放行」
== 允许（accept）== 匹配条件 → 允许
== 拒绝（drop/reject）==
== 其他动作 ==      跳转/NAT/日志/计数-only
小结：N 表 / M 链 / K 规则；允许 a 条，拒绝 d 条，其他 o 条
```

- 表达式渲染：`payload{protocol,field}` → 「TCP 目的端口 22」「IPv4 源地址 ⟨ADDR-1⟩/8」；`meta{key}` → 入/出接口、传输协议、标记、套接字 UID；`ct{key}` → 连接状态；值支持 `prefix`（a.b.c.d/len）、`range`（8080-8090）、`set`/数组（`{established, related}`）；`counter` 附「计数 N 包/M 字节」。
- 异常面全部显式处理，**不崩**：空规则集（只有 metainfo）、畸形 JSON、截断 JSON、顶层不是 `nftables` 数组、数组里混入非对象、200 层嵌套（深度上限）、超小输出缓冲、`nft` 不存在/无权限，各自给不同错误文本；无法识别的表达式原样回显紧凑 JSON，不猜。

### 1.4 与 W78 `nft_txn` 的复用关系（先读懂再动手）

`nft_txn` 的链路是「ops 内容校验 → 0600 临时文件 → `nft -c -f` 预检 → `nft -f` 应用 → `nft list ruleset` 抽查 → 输出回滚提示」。V3.1 没有另起执行路径：

- 在 `net_admin.c` 里把这条链路的执行原语导出成
  `ai_nft_run_file(path, check_only, timeout, out, cap)` 与 `ai_nft_list_args(args, out, cap)`（同一个有界 `fork/execv` + 超时 + 非阻塞收尸实现）。
- `nft_txn` 本体重构为调用这两个原语（原来的三段 argv 手工拼装删除），**行为语义不变**，`test_net_admin` 全绿。
- `net_intent.c` 的预检/应用/抽查/查询全部走同一对原语，因此两条链路的超时、错误码、截断行为天然一致。

差异（有意为之）：`nft_txn` 是 `ops[]` 原样片段的**低层逃生口**（W2/D2，模型给什么写什么，只做字符白名单）；V3.1 是**意图层**（语法封闭、自动 diff、自动回滚）。两者并存，不互相替代。

### 1.5 硬约束落实

| 约束 | 落实 |
|---|---|
| 禁止在宿主默认 network namespace 应用 nft | 实测全程在 `ip netns add aiktest`（外加发包端 `aikw81peer`）内；`test_net_intent --live` 启动时 `stat(/var/run/netns/aiktest).st_ino != stat(/proc/self/ns/net).st_ino` 就 **REFUSE**，且要求 `AIK_TEST_NETNS=1`。非 root 非 live 路径下**根本不会调用 apply**（代码里 apply 用例前置 `geteuid()!=0` 才执行） |
| 宿主只读 `nft list` | 证据脚本前后各做一次 `nft list ruleset` 并 diff，本次为空 |
| 不碰 ⟨ADDR-2⟩ / 不重启服务 / 不重编内核 / 不打 ISO | 未触碰；只改了 agent 用户态代码并 `make` 了 `aikernel-shell` |
| 编译串行（flock / 禁 `make -j`） | 全程 `make`（默认串行）、`run_all.sh` 自带 `make -j1` |
| 注册到 6 处 | 见 §3，逐项列明 |
| 风险分级 | compile/summarize = R/D0；apply/confirm = W2 且 `ai_lease.c` 升 **D3**（显式授权），有单测断言；未降低任何现有闸门 |

---

## 2. 工具清单（4 件，channel = `netintent`）

| 工具 | risk | danger | 作用 | 副作用 |
|---|---|---|---|---|
| `nft_intent_compile` | R | D0 | 意图 → 规则集文本 + 行级 diff + `nft -c` 预检 + digest | 只读；写一个 `/tmp` 临时文件做预检后 unlink |
| `nft_intent_apply` | W2 | **D3** | 重编译 → 快照 → 预检 → 原子下发 → 抽查 → 挂自动回滚 | 只动 `inet <table>` 一张表；写状态目录 |
| `nft_intent_confirm` | W2 | **D3** | `action=confirm` 取消自动回滚 / `action=rollback` 按快照回滚 | 只动本表 |
| `nft_ruleset_summarize` | R | D0 | `nft -j list ruleset` → 人话分段摘要 | 无 |

参数（全部扁平、可选结构化覆盖）：
- 公共：`intent`（字符串）、`allow_ports`/`deny_ports`（`"22,443/udp,8080-8090"`）、`default_policy`(drop|accept)、`proto`(tcp|udp|icmp|both)、`dir`(in|out)、`table`
- apply 专属：`arm_seconds`(10-600，默认 60)、`expect_digest`、`allow_lockout`
- confirm 专属：`action`(confirm|rollback)、`table`（省略时若只有一个 armed 会话自动选中）

---

## 3. 改动清单（30 文件，+4656 / −56）

**新增**
- `agent/ai/tools/net_intent.c`（3171 行）、`tools/net_intent.h`
- `agent/ai/tests/test_net_intent.c`（781 行，125 checks）

**6 处注册（要求项，逐个落实）**
1. `tools/gen_registry.py`：`CH_NETINTENT`、`tool_netintent()`/`netintent_tools()`（4 件定义+描述+参数 schema）、装配到 `build_tools()` 末尾、`SUB_MAP` 4 条（`netsec`）、通道返回值说明、报告分通道计数、三重锚点（count 197→201、逐名清单追加 4 名、SHA-256 重算 `9dc39e0c…28e3`）
2. `tools/tool_registry.h`：`TOOL_CH_NETINTENT` 枚举 + 通道文档
3. `tools/tool_registry.c`：`"netintent"` → 枚举、`channel_str[]` 数组插位
4. `tools/executor.c`：`#include "net_intent.h"`、`case TOOL_CH_NETINTENT → exec_net_intent_channel()`、审计通道标签
5. `shell/commands/cmd_ask.c`：`ask_trace_channel` 补 `netintent`
6. `shell/commands/cmd_tools.c`：`ch_name` 补 `netintent`

**其余接线**
- `tools/net_admin.c/.h`：导出 `ai_nft_run_file` / `ai_nft_list_args`，`nft_txn` 改为复用
- `policy/ai_lease.c`：`nft_intent_apply` / `nft_intent_confirm` → `AI_D3`（`why=network_rule_actuation`）
- `Makefile`：源清单加 `$(TOOLS_DIR)/net_intent.c`（否则 `ai` 二进制链接失败——实测踩到）
- `tools/audit_capabilities.py`：`EXPECTED_TOOLS` 201、`EXPECTED_SEED_COUNT` 218、`EXPECTED_SEED_KINDS.tool` 201、SHA、`CHANNEL_CASE["netintent"]`
- `tests/Makefile`：`SB_EXEC_SRCS`/`MEM_ALL_SRCS` 加 `net_intent.c`、新增 `test_net_intent` 目标、`TESTS` 追加
- `tests/run_all.sh`：测试数组加 `test_net_intent`
- `tests/test_bpf.c` / `test_desktop_tools.c` / `test_exec_contract.c` / `test_memory_api.c` / `test_sched.c` / `test_workspace.c`：注册表总数口径 197→201
- `tests/test_lease.c`：+4 条 D3/D0 断言
- 生成物：`tools.json`、`tools.openai.json`、`tools-sandbox.json`、`tool_catalog.txt`、`sme-seed-w51.jsonl`、`tools_report.txt`（由 `gen_registry.py` 单源重生成，未手改）

---

## 4. 测试与自查（原文）

### 4.1 `bash tests/run_all.sh 2>&1 | tail -5`

```
PASS tests/test_corpus_aliases.py
PASS tests/test_tls_gateway.py
PASS audit_capabilities --check

SUMMARY: pass=49 fail=0
ALL PASS
```
（`rc=0`；基线 48 → 49，新增 `test_net_intent`）

### 4.2 `python3 tools/audit_capabilities.py --check 2>&1 | tail -3`

```
W75 CHECK PASS
objects=97 read_any=94/97 (96.9%) direct=87 (89.7%) semantic_structured=68 (70.1%) write=67/75 (89.3%) gaps=33 (P0=0 P1=13 P2=15 P3=5 closed=3) tools=201 domains=9 desktop=20 seed=218
```

### 4.3 新增用例覆盖

- `test_net_intent`（125 checks，非 root 零副作用）：表名白名单、意图解析（中/英/区间/多端口/顿号分号/ICMP/隐式允许）、拒绝路径（空意图、无端口、70000、0、倒置区间、非法枚举、注入表名）、规则文本逐字比对、出站链、`nft -c` 缓冲不足检测、摘要（空/完整/过滤/不存在表/空输入/坏 JSON/非数组/缺键/截断/200 层深嵌套/非对象元素/超小缓冲）、digest 稳定性、diff（空表/相同/counter 计数归一）、分发与诚实错误。
- `test_lease`：`nft_intent_apply`、`nft_intent_confirm` → D3；`nft_intent_compile`、`nft_ruleset_summarize` → D0。
- `test_net_intent --live`（root + netns）：见 §5。

### 4.4 `git status --short` 与 `git log --oneline -2`

```
$ git status --short
（空）
$ git log --oneline -2
cfaf311 feat(netintent): 网络意图 ↔ nft 规则双向编译（W81 V3.1）
3f47447 fix(config): keep model.toml at 0600 on atomic rewrite (B-107)
```
分支 `w81a-netintent`，main 未动。

---

## 5. netns 实测记录（真实输出）

证据目录：`~/aikernel-longterm/evidence/w81a/`（`sudo bash /tmp/w81a-netns-evidence.sh <out>` 生成，脚本副本在该目录内）

### 5.1 环境搭建（全部在 netns 内）

```bash
sudo ip netns add aiktest
sudo ip netns add aikw81peer                      # 只作为发包端
sudo ip link add v0 netns aiktest type veth peer name v1 netns aikw81peer
sudo ip netns exec aiktest ip addr add ⟨ADDR-3⟩/24 dev v0
sudo ip netns exec aikw81peer ip addr add ⟨ADDR-4⟩/24 dev v1
# 两侧 lo/veth 置 up 后：
ip netns exec aiktest  ip -br addr   →  lo UNKNOWN 127.0.0.1/8 ::1/128 ; v0 UP ⟨ADDR-3⟩/24
ip netns exec aikw81peer ip -br addr →  lo UNKNOWN 127.0.0.1/8 ::1/128 ; v1 UP ⟨ADDR-4⟩/24
```

### 5.2 负例：未声明在 netns 内 → 拒绝跑 live（防误改宿主）

```
$ env -u AIK_TEST_NETNS ./test_net_intent --live
== test_net_intent (uid=0, live=1) ==
...（非 live 的 125 条纯函数/摘要/分发断言，只读，全过）...
skip apply-root-nonlive（拒绝在非 netns 环境实际下发）
ok summarize-root-ok
ok summarize-badtable-rej
REFUSE: --live 需要 AIK_TEST_NETNS=1 且在 ip netns aiktest 内运行
```

两道闸：`main()` 里先查 `AIK_TEST_NETNS=1`；`run_live()` 里再比对 `stat(/var/run/netns/aiktest).st_ino` 与 `stat(/proc/self/ns/net).st_ino`，不一致同样 REFUSE。**root 且非 live 时，apply 用例在调用前就被跳过**（代码里 `if (geteuid() != 0)` 才调 apply），因此这条路径不可能在宿主默认 ns 上写任何规则。

### 5.3 正向下发 + 读回

`nft_intent_compile`（只读）：

```
nft 意图编译（V3.1 只读：未下发任何规则）
表 inet aik_intent / 链 input / digest=7b79f074bf605c73

解析结果（意图 → 规则）：
  [允许] tcp 端口 22
默认策略：drop（未匹配一律丢弃）
影响预览：
  - 作用域：仅 inet aik_intent 的 input 链（hook input）；不 flush ruleset、不动其他表/其他 hook
  - 固定放行：已建立/相关连接（ct state established,related）与回环接口 iif "lo"
  - 放行 1 条，拒绝 0 条，默认策略兜底其余流量
  - SSH 22/tcp 已放行（不会把自己关在门外）
现网表状态：不存在（将新建）
语法预检：通过（nft -c -f，未生效）
...
```

`nft_intent_apply` 后 `nft list table inet aik_intent`：

```
table inet aik_intent {
	chain input {
		type filter hook input priority filter; policy drop;
		ct state established,related accept
		iif "lo" accept
		tcp dport 22 accept
		counter packets 0 bytes 0 drop
	}
}
```

### 5.4 命中（真实流量，计数器变化）

- input 侧：`aikw81peer` 向 `⟨ADDR-3⟩` 打 3 个 ICMP echo → 默认 drop 命中

```
  input 命中计数：before=0 after=3
ok live-input-hit-counter
```

- output 侧（dummy 出接口 + `dir=out` 白名单，UDP 打非本地地址）：

```
  命中计数：before=1 after=4
ok live-hit-counter-increased
```

### 5.5 确认保留 / 手动回滚 / 超时自动回滚

```
ok live-confirm-ok                  # 窗口内 confirm
ok live-confirm-kept                # 2s 后表仍在
ok live-confirm-no-later-rollback   # 再等 3s 看门狗没有回滚
ok live-manual-rollback-gone        # action=rollback 后表消失
ok live-auto-present                # arm_seconds=10 已下发
（等待 13 秒）
ok live-auto-rolled-back            # 无确认 → 表被自动删除
ok live-auto-log                    # 日志含「自动回滚完成」
```

看门狗日志（原文）：

```
[2026-11-01 03:24:45] 已下发 inet aik_auto（digest=157a931bd4416828, 窗口=10 秒）
[2026-11-01 03:24:55] 看门狗: 窗口 10 秒内无确认，执行自动回滚（防止把自己关在门外）
[2026-11-01 03:24:55] 回滚: delete table inet aik_auto 成功
[2026-11-01 03:24:55] 看门狗: 自动回滚完成（delete table rc=0（表已删或本就不存在））
```

确认路径日志（证明 O_EXCL 决定文件生效、确认后不再回滚）：

```
[03:24:39] 操作者确认（窗口关闭，自动回滚已取消）
[03:24:40] 看门狗: 已看到操作者决定，退出（不回滚）
[03:24:44] 回滚: delete table inet aik_hit 成功
[03:24:44] 操作者手动回滚：delete table rc=0（表已删或本就不存在）
```

### 5.6 反向摘要（真实规则集，含命中计数）

```
nft 规则集反向摘要（来源: nft -j list ruleset）
== 默认策略 ==
  [inet aik_intent] 表（handle 4）
  [inet aik_intent] 链 input：hook=input, type=filter, priority=0, policy=drop —— 未匹配流量一律丢弃

== 允许（accept）==
  [inet aik_intent] input #2: 连接状态 属于 {established, related} → 允许
  [inet aik_intent] input #3: 入接口 "lo" → 允许
  [inet aik_intent] input #4: TCP 目的端口 22 → 允许

== 拒绝（drop/reject）==
  [inet aik_intent] input #5: （无条件）（计数 3 包/252 字节） → 拒绝并丢弃

== 其他动作（跳转/NAT/日志等）==
  （无）

小结：1 表 / 1 链 / 4 规则；允许 3 条，拒绝 1 条，其他 0 条。
（只读：本工具不做任何规则改动）
```

### 5.7 宿主零改动 + 清理

```
===== 5. 宿主终态（必须与 00 逐字节一致，netns 列表必须为空） =====
host ruleset bytes: 0
netns after: []
HOST RULESET UNCHANGED: yes
NETNS CLEAN: yes
```

（宿主本来没有 nft 规则，前后都是 0 字节；`05-host-ruleset.diff` 为空。）

---

## 6. 未解决项 / 已知限制（如实）

1. **未在 AIKernel 定制内核上复验**：本次 netns 实测跑在 L1 宿主 Linux 6.8.0-138 + nftables 1.0.2。工具是用户态调 `nft`，内核侧语义应一致，但没有在 alpha.14 ISO 里实跑过。
2. **未做真实模型端到端**：`nft_intent_*` 是经 `exec_net_intent_channel()`（executor 的同一分发入口）验证的；没有可用模型，所以没跑「模型 → tool_call → 工具」全链路。工具 schema 已在 `tools.json` 里通过 `audit`/`test_registry_manifest` 校验。
3. **D3 确认流程未做 TTY 实跑**：`ai_danger_classify` 断言 apply/confirm=D3（显式授权），`test_lease_gate` 现有用例全绿，但没有用这两个工具实际走一遍 TTY 确认/带外审批。
4. **看门狗是用户态进程**：机器重启/进程被 SIGKILL 时自动回滚不会发生。缓解：nft 运行时规则本身重启即清（不会持久锁死）；快照文件留在状态目录，可人工 `nft -f` 恢复。挂载 `/run` 为 tmpfs，重启即清，与"运行时规则"语义一致。
5. **`expect_digest` 是 FNV-1a 64 位，不是密码学哈希**：定位是"防参数漂移/预览掉包"，不是防伪造。
6. **意图语法封闭**：不支持 IP 集合/ipset、限速、日志动作、多链、`forward` hook、`ip`/`ip6`/`nat` family 表。需要这些时仍走 `nft_txn`（低层逃生口）或 `exec nft`。
7. **非 root 无法预检**：`nft -c -f` 需要 CAP_NET_ADMIN，compile 在非 root 下会明确输出"语法预检：不可用（无 root/CAP_NET_ADMIN）"而不是假装通过；apply 直接拒绝。
8. **单会话粒度**：不同表可并行（各自会话目录），同一张表在 `armed` 期间禁止二次 apply；`confirm` 省略 `table` 时若有多个 armed 会话会要求显式指定。
9. **`nft_txn` 与 `nft_intent_*` 功能有重叠**：保留两者是有意的（低层逃生口 vs 意图层），但模型的工具选择需要描述引导，后续可考虑在 `nft_txn` 描述里加"优先用意图层"的指引。

---

## 7. 证据索引

`~/aikernel-longterm/evidence/w81a/`

| 文件 | 内容 |
|---|---|
| `00-host-ruleset-before.txt` / `05-host-ruleset-after.txt` / `05-host-ruleset.diff` | 宿主规则集前后一致证明 |
| `01-aiktest-links.txt` / `01-peer-links.txt` | netns 内接口/地址 |
| `02-unit-nonroot.txt` | uid 1000 下 125 checks 全过（零副作用） |
| `03a-refuse.txt` | 不在 netns 内时拒绝执行 |
| `03b-live.txt` | 完整 live 输出（compiler/apply/命中/确认/自动回滚/摘要） |
| `03c-rollback-logs.txt` | 三张表的看门狗/确认/回滚日志 |
| `04-aiktest-final-ruleset.txt` | 清理前 aiktest 规则集 |
| `state/` | 每次会话的状态目录（desired.nft、snapshot.nft、rb-*.nft、decision、state、meta、rollback.log） |
| `w81a-netns-evidence.sh` | 可重跑的证据脚本 |
