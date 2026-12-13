# W81-D / V1.7 工作区网络：netns + veth + 默认拒出站

- 棒子：D（W81），分支 `w81d-wsnet`（**main 未动，仍在 `618085b`**），提交 `5e8d644`
- 环境：L1 `⟨USER@HOST-1⟩`，Linux 6.8.0-138-generic + nftables v1.0.2 + iproute2 5.15.0
- 基线（复核过）：**206 工具 / 21 通道 / 9 域 / seed 223**，`run_all` **51/51**
- 交付后：**208 工具**（workspace 通道 6 → 8）/ 21 通道 / 9 域 / **seed 225**，
  `run_all` **52/52 全绿**，`audit --check` **PASS**

---

## 1. 设计与边界

### 1.1 拓扑

```
                宿主默认 netns
   ┌──────────────────────────────────────────────┐
   │  aikbr0 (bridge, ⟨ADDR-1⟩/16, 只给工作区用) │
   │      │  (aikbr0 的 IPv6 已关闭，见 §1.4)      │
   │      └── aikv<hash>  ← 宿主侧 veth（网桥成员）│
   └──────────────┬───────────────────────────────┘
                  │ veth 对（内核内直连）
   ┌──────────────┴───────────────────────────────┐
   │  netns: aikws-<name>                          │
   │    lo (up)                                    │
   │    aikc<hash>  10.231.<a>.<b>/16              │
   │    inet aik_ws_<name>  ← 缺省拒出站 nft 表     │
   │      chain output: policy drop                │
   │        ct state established,related accept    │
   │        oifname "lo" accept                    │
   │        <白名单：ip/ip6 daddr X [proto dport P] accept>
   │        counter drop                           │
   │      chain input:  policy drop                │
   │        ct state established,related accept    │
   │        iifname "lo" accept                    │
   │        counter drop                           │
   └───────────────────────────────────────────────┘
```

- **命名**（纯函数 `ai_ws_net_names()`，可对账）：
  - netns `aikws-<name>`（≤ 38 字符）
  - nft 表 `aik_ws_<name>`（`[A-Za-z0-9_.-]` 是 nft 1.0.2 可接受的标识符字符集，
    实测 `aik_ws_t-1` / `aik_ws_t.1` 均能 `nft -c -f` 通过；**带引号的表名反而
    是语法错误**，所以不做任何引号包装）
  - 两侧 veth `aikv<hash8>` / `aikc<hash8>`（FNV-1a(32) of name，13 字符，
    满足 IFNAMSIZ=16；确定性，destroy 不依赖元数据也能算出名字）
- **地址**：网桥 `⟨ADDR-1⟩/16`；工作区 `10.231.<a>.<b>/16`（a≥1，b∈[1,250]），
  由 `<ws_root>/.net.seq` 序号 + 占用探测（扫全部 .meta）分配，不落在宿主网段。
- **进网络的方式**：`aik-sandbox run … --net=join:<ns>` —— 子进程
  `open("/var/run/netns/<ns>")` + `setns(CLONE_NEWNET)`，**失败即 die(2)**
  （fail-closed，绝不"join 失败就退回宿主 netns"）。`--net none` 的老路径
  （clone 里 CLONE_NEWNET + 拉起 lo）完全不动。

### 1.2 为什么网桥要有地址（实测结论，与最初设想不同）

第一次实现按字面把 IP 配在**宿主侧 veth 端口**上（网桥只做 L2），实测：

```
$ ip netns exec aikws-t2 ping -c2 -W1 ⟨ADDR-1⟩
2 packets transmitted, 0 received, 100% packet loss
$ ip netns exec aikws-t2 ip neigh show
⟨ADDR-1⟩ dev aikct2  INCOMPLETE          # ARP 无人应答
```

端口被 ensalve 后，该端口的 IP 不再由本机栈应答 ARP（帧由 bridge 处理，
只有 bridge 自己的地址会被 br_pass_frame_up 上交）。改用**网桥自身地址**
后同一命令 2/2 通。因此宿主侧唯一的地址配置落在 `aikbr0` 上——它仍然是
"给 veth 宿主侧收敛到一个专用桥"的同一件事，只是地址的落点必须在桥上。

### 1.3 缺省拒出站的实现要点

1. **规则只进工作区 netns**：所有 nft 调用都是
   `ip netns exec <ns> nft [-c] -f <file>`，宿主 filter/nat 表一次都没碰过。
2. **原子替换**：表已存在时，同一份 `nft -f` 文件里先 `delete table inet X`
   再 `table inet X { … }`，一个批次内完成，**没有 flush→add 之间的
   fail-open 窗口**（`nft -c -f` 先预检，预检失败零副作用）。
3. **规则顺序**：白名单逐条在 `counter drop` **之前**。实测踩过坑：
   用 `nft add rule` 追加会排在 drop 后面从而永不命中——所以每次变更都是
   整表重建，而不是增量 add。
4. **两条基链**：output 是任务要求的"默认拒出站"；input 同样 policy drop
   （只放行 lo 与 established/related），防同网段其他工作区主动打进来。
5. **末尾 `counter drop`**：给 `workspace_net_status` 一个可观测的丢弃计数
   （实测 3 包/180 字节后随白名单命中而停增）。

### 1.4 宿主零改动的两个细节（踩过的坑）

- **不设默认路由**：netns 里只有 `⟨ADDR-2⟩/16 dev aikc…` 直连路由，**没有
  default**。因此对 1.1.1.1 这类外网地址是 `ENETUNREACH`（curl rc=7），
  连"发出去被转发"的机会都没有；白名单语义只在 `10.231/16` 内可达，
  这也正是"不做 NAT、不做转发"的红线。默认路由**故意不加**：
  万一表被外部删掉，加了默认路由就是 fail-open。
- **aikbr0 关 IPv6**：只要有端口接入（carrier up），内核会给桥生成 fe80
  链路本地地址并在 IPv6 路由表留下 `fe80::/64 dev aikbr0`，工作区销毁后
  **这条路由不会自己消失**（会破坏"宿主路由表逐字节一致"）。因此建桥时
  对 `/proc/sys/net/ipv6/conf/aikbr0/disable_ipv6` 写 1（只作用于我们自己的
  aikbr0；内核未编 IPv6 时静默跳过）。
- **最后一个工作区下线时撤走网桥地址**：空网桥不产生任何 IPv4/IPv6 路由
  （实测 create/destroy 一轮后 `ip route` / `ip -6 route` 与基线 diff 为空）。
  网桥本身保留（任务要求"aikbr0 成员清空"而不是"aikbr0 不存在"）。

### 1.5 与既有代码的复用关系

- **nft 原语**：A 棒导出的 `ai_nft_run_file/ai_nft_list_args` 是"在宿主默认
  netns 里跑 nft"的链路，本棒**刻意不用**（那会直接犯规）。工作区网络自己
  走 `ip netns exec` + `ws_spawn_capture`（本文件既有的有界 fork/execv +
  超时 SIGKILL 整组），超时/截断语义一致。
- **隔离执行**：完全复用 `aik-sandbox`（mount/pid/uts/cgroup/capset 一处未动），
  只加了一个 `--net=join:<ns>` 入口。

---

## 2. 工具清单（workspace 通道 8 件，新增 2 件）

| 工具 | risk | danger | 作用 |
|---|---|---|---|
| `workspace_create` | W1 | D1 | 新增 `net=none\|veth\|host` 与 `allow=[{dst,port,proto}]` |
| `workspace_list` | R | D0 | 不变 |
| `workspace_inspect` | R | D0 | 新增 net 拓扑（netns/net_ip/veth/bridge/nft/白名单）与产物目录（B-109） |
| `workspace_run` | W2 | D2 | veth 工作区改走 `--net=join:<ns>`；netns 丢失时幂等自愈并回写元数据 |
| `workspace_destroy` | W1 | D1 | 新增删 netns/veth/nft 表、撤网桥地址、rmdir 空产物目录 |
| `workspace_quota` | W1 | D1 | 不变 |
| **`workspace_net_allow`** | **W2** | **D2** | 白名单增删：`action=add\|del\|list\|clear\|rebuild` |
| **`workspace_net_status`** | **R** | **D0** | veth/地址/网桥成员/规则原文/计数/白名单 |

参数（`workspace_net_allow`）：`name`、`action`、`dst`（IPv4/IPv6 或 CIDR）、
`port`（0-65535，0/省略=任意）、`proto`（tcp|udp|icmp|any，省略时：有 port
视为 tcp、无 port 视为 any —— 已在工具描述里写明，不做第三种猜测）。

**注入面**：白名单文本只由「`inet_pton` 校验过的地址 + 枚举协议 + 整数端口」
格式化而来；`dst` 先过字符集白名单（`[0-9a-fA-F:./]`）再过 `inet_pton`，
单测覆盖了 `; reboot`、`$(id)`、换行三种注入。

---

## 3. 改动清单（22 文件，+3040 / −136）

**新增**
- `agent/ai/tests/test_workspace_net.c`（731 行；unit 52 checks + live 28 步）

**核心实现**
- `agent/ai/tools/workspace_tools.c`（+1832 / −69，共 3643 行）：net 帮助块（命名/网桥/
  netns/veth/地址分配/nft 生成与下发/拆除）、`workspace_net_allow`、
  `workspace_net_status`、create/run/destroy/inspect 接线、B-109 产物目录清理
- `agent/ai/tools/workspace_tools.h`：导出 `ai_ws_valid_allow`、`ai_ws_net_names`
- `agent/ai/sandbox/aik-sandbox.c`（+108 / −17）：`--net=join:<ns>`（setns，
  fail-closed）、meta 记 `net=join:<ns>`、status/usage 文案

**6 处注册（这道通道已存在，逐项落实）**
1. `tools/gen_registry.py`：`tool_workspace_net_allow()` / `tool_workspace_net_status()`
   定义 + `workspace_tools()` 装配 + `SUB_MAP`（`sandbox,netsec`）+ create 的
   `allow` 参数 schema + 三重锚点（count 206→208、逐名清单追加 2 名、SHA-256
   重算 `e5d44b85…7e93`）
2. `tools/workspace_tools.c`：`exec_workspace_channel()` 分发两个新名字
   （通道复用 `TOOL_CH_WORKSPACE`，故 `tool_registry.h/.c`、`executor.c`、
   `cmd_ask.c`、`cmd_tools.c` **无需改动**，通道名不变）
3. `tools/workspace_tools.h`：纯函数声明（供单测）
4. `tools/audit_capabilities.py`：`EXPECTED_TOOLS` 208、`EXPECTED_SEED_COUNT` 225、
   `EXPECTED_SEED_KINDS.tool` 208、`EXPECTED_TOOL_NAMES_SHA256` 重算
5. `tests/Makefile` + `tests/run_all.sh`：新增 `test_workspace_net` 目标与执行项
6. 生成物（由 `gen_registry.py` 单源重生成，未手改）：`tools.json`、
   `tools.openai.json`、`tools-sandbox.json`（仍 7 件，无 W2）、
   `tool_catalog.txt`、`sme-seed-w51.jsonl`、`tools_report.txt`

**锚点同步**
- `tests/test_workspace.c`（206→208、通道 6→8、逐件 risk 表加 2 项）、
  `test_bpf.c`、`test_desktop_tools.c`、`test_exec_contract.c`、
  `test_memory_api.c`、`test_sched.c`、`test_app_profile.c`、
  `tests/test_corpus_aliases.py`（seed 223→225 / tool 206→208）

---

## 4. 测试与自查（原文）

### 4.1 `bash tests/run_all.sh 2>&1 | tail -5`

```
PASS tests/test_tls_gateway.py
PASS audit_capabilities --check

SUMMARY: pass=52 fail=0
ALL PASS
```
（`rc=0`；基线 51 → 52，新增 `test_workspace_net`；`grep -c '^PASS '` = 52）

### 4.2 `python3 tools/audit_capabilities.py --check 2>&1 | tail -3`

```
W75 CHECK PASS
objects=97 read_any=94/97 (96.9%) direct=87 (89.7%) semantic_structured=68 (70.1%) write=67/75 (89.3%) gaps=33 (P0=0 P1=13 P2=15 P3=5 closed=3) tools=208 domains=9 desktop=20 seed=225
rc=0
```

### 4.3 新增用例

- `test_workspace_net`（非 root，52 checks，零副作用）：白名单校验（IPv4/IPv6/
  CIDR/前缀边界 32·33·128·129、port 0/65535/65536、proto 枚举、icmp 不收 port、
  三种注入）、命名派生（`aikws-`/`aik_ws_`/`aikv|aikc<hash>` ≤15 字符、确定性）、
  注册表 208 件与 workspace 通道 8 件、risk/有效风险、`ai_danger_classify`
  （allow=D2、status=D0）、元数据往返（net=veth + net_ns/net_ip/allow 行）、
  诚实错误（不存在 → NOT_FOUND；net=bridge → INVALID_ARG；allow 用在 net=none
  → INVALID_ARG；非法 action；add 缺 dst）。
- `test_workspace_net --live`（root，28 步）：见 §5。
- 既有 `test_workspace` 单测 41 checks 仍全绿；`test_workspace --live` 20/20。

---

## 5. 五项自测：实际命令与输出

完整逐字记录：`~/aikernel-longterm/evidence/w81d/10-manual.txt`（手工演示）、
`02-unit.txt`、`03-live.txt`。

### 5.1 `net=none` 旧行为不回归（只有 lo）

```
$ ./test_workspace --call workspace_create {"name":"w81dnone","size_mb":64,"net":"none"}
workspace_create: w81dnone 就绪
  … net=none …
$ ./test_workspace --call workspace_run {"name":"w81dnone","command":"ip -o addr; echo ---; cat /proc/net/dev"}
命令执行成功，输出:
1: lo    inet 127.0.0.1/8 scope host lo\       valid_lft forever preferred_lft forever
1: lo    inet6 ::1/128 scope host \       valid_lft forever preferred_lft forever
---
Inter-|   Receive …
 face |bytes    packets errs drop fifo frame compressed multicast|bytes …
    lo:       0       0    0    0    0     0          0         0        0 …
```
（live 用例 `ok LIVE-2-none-only-lo` 断言：含 127.0.0.1、**不含** `aikc`）

### 5.2 `net=veth`：工作区里只有 lo + veth；外网不可达

```
$ ./test_workspace --call workspace_create {"name":"w81ddemo","size_mb":64,"net":"veth"}
workspace_create: w81ddemo 就绪
  … net=veth …
  net=veth: 独立 netns + veth + aikbr0，缺省拒出站
  netns=aikws-w81ddemo  addr=⟨ADDR-3⟩/16 gw=⟨ADDR-1⟩ veth=aikv8f346e14(宿主)<->aikc8f346e14 网桥=aikbr0

$ ip netns list
aikws-w81ddemo (id: 0)
$ ip -br addr show aikbr0
aikbr0           UP             ⟨ADDR-1⟩/16
$ ip -o link show master aikbr0
46: aikv8f346e14@if45: <BROADCAST,MULTICAST,UP,LOWER_UP> … master aikbr0 … link-netns aikws-w81ddemo

$ ./test_workspace --call workspace_run {"name":"w81ddemo","command":"ip -o addr"}
1: lo    inet 127.0.0.1/8 scope host lo\       valid_lft forever preferred_lft forever
1: lo    inet6 ::1/128 scope host \       valid_lft forever preferred_lft forever
45: aikc8f346e14    inet ⟨ADDR-3⟩/16 scope global aikc8f346e14\       valid_lft forever preferred_lft forever
45: aikc8f346e14    inet6 fe80::78bb:69ff:feaf:b123/64 scope link tentative …
（只有 lo + veth，没有 ens33）

$ ./test_workspace --call workspace_run {"name":"w81ddemo","command":"ping -c1 -W2 ⟨ADDR-1⟩; echo ping_rc=$?"}
1 packets transmitted, 0 received, 100% packet loss, time 0ms
ping_rc=1

$ ./test_workspace --call workspace_run {"name":"w81ddemo","command":"curl -sS -m 3 http://⟨ADDR-1⟩:22/; echo curl_rc=$?"}
curl: (28) Connection timed out after 3001 milliseconds
curl_rc=28

$ ./test_workspace --call workspace_run {"name":"w81ddemo","command":"curl -sS -m 3 http://1.1.1.1/; echo curl_ext_rc=$?"}
curl: (7) Couldn't connect to server
curl_ext_rc=7
```
（外网两个原因叠加，如实说明：netns 没有默认路由（rc=7 ENETUNREACH），
且即便有路由，output 链 policy drop 也会先丢——同网段目标就是后者的直接证明）

### 5.3 加白名单后目标可达、非白名单仍不可达

```
$ ./test_workspace --call workspace_net_allow {"name":"w81ddemo","action":"add","dst":"⟨ADDR-1⟩","proto":"icmp"}
workspace_net_allow: w81ddemo action=add 已下发（缺省拒出站不变；共 1 条白名单）
  [0] icmp;0;⟨ADDR-1⟩
$ ./test_workspace --call workspace_net_allow {"name":"w81ddemo","action":"add","dst":"⟨ADDR-1⟩","port":22,"proto":"tcp"}
workspace_net_allow: w81ddemo action=add 已下发（缺省拒出站不变；共 2 条白名单）
  [0] icmp;0;⟨ADDR-1⟩
  [1] tcp;22;⟨ADDR-1⟩

$ … workspace_run ping -c1 -W2 ⟨ADDR-1⟩
64 bytes from ⟨ADDR-1⟩: icmp_seq=1 ttl=64 time=0.082 ms
1 packets transmitted, 1 received, 0% packet loss, time 0ms
ping_rc=0

$ … workspace_run curl -sS -m 3 http://⟨ADDR-1⟩:22/
curl: (1) Received HTTP/0.9 when not allowed      ← TCP 已连上（sshd 不是 HTTP）
curl_rc=1

$ … workspace_run curl -sS -m 3 http://⟨ADDR-1⟩:80/      ← 非白名单端口
curl: (28) Connection timed out after 3001 milliseconds
curl80_rc=28

$ … workspace_net_status {"name":"w81ddemo"}
  mode:      net=veth
  netns:     aikws-w81ddemo（存在）
  addr:      工作区 ⟨ADDR-3⟩/16 ←→ 宿主 ⟨ADDR-1⟩/16
  veth:      aikv8f346e14（宿主侧 在）<-> aikc8f346e14（工作区侧 在）
  bridge:    aikbr0（存在），成员 1 个，本工作区在网桥内
  nft:       inet aik_ws_w81ddemo（已下发）
table inet aik_ws_w81ddemo {
	chain output {
		type filter hook output priority filter; policy drop;
		ct state established,related accept
		oifname "lo" accept
		ip daddr ⟨ADDR-1⟩ meta l4proto icmp accept
		ip daddr ⟨ADDR-1⟩ tcp dport 22 accept
		counter packets 3 bytes 180 drop
	}
	chain input {
		type filter hook input priority filter; policy drop;
		ct state established,related accept
		iifname "lo" accept
		counter packets 0 bytes 0 drop
	}
}
  白名单:    2 条（缺省拒出站；只放行 lo、已建立连接、下列目标）
```
删除白名单后重新不可达：live 用例 `ok LIVE-8-del-tcp22` +
`ok LIVE-8-denied-again`（curl 又变回 `timed out`）。

### 5.4 destroy 后零残留

```
$ ./test_workspace --call workspace_destroy {"name":"w81ddemo"}
workspace_destroy: w81ddemo 已清理（进程/cgroup/挂载/loop/镜像/元数据/netns/veth/nft 表/空产物目录）

$ ip netns list
(end)
$ ip -o link show master aikbr0
(end)
$ ip -o link show | grep -E 'aik[vc][0-9a-f]{8}'
(无 veth 残留)
$ ls -A /var/tmp/w81d-demo/art        ← 产物目录已 rmdir（B-109）
$ ls -A /var/tmp/w81d-demo/ws
.net.lock                              ← 网络配置锁（跨工作区共享的状态文件）
.net.seq                               ← 地址分配序号
$ ip route show | grep 10.231
(无 10.231 路由残留)
```
nft 表：表在 netns 内，随 netns 一起消失；destroy 仍会先显式
`nft delete table inet aik_ws_<name>` 再删 netns（顺序可观测、可验证）。
`05-residue.txt` 的现场：

```
===== ip netns list =====
(end)
===== aikws-* netns 残留 =====
0
===== aikv*/aikc* 接口残留 =====
(无)
===== aikbr0 =====
aikbr0           DOWN
===== aikbr0 成员 =====
(end)
===== 临时工作区根（测试自建，应无残留） =====
(无)
```

### 5.5 宿主连通性对照：ruleset 与路由表逐字节一致

live 用例在**所有操作之前**取快照、在 destroy 之后取快照逐字节比较：

```
ok LIVE-11-host-ruleset-identical
ok LIVE-11-host-routes-identical
```
证据文件（`04-host.diff`）：

```
===== ruleset diff (- 前 / + 后) =====
(无差异)
===== routes diff (- 前 / + 后) =====
(无差异)
```
**diff 行数：ruleset 0 行，路由表 0 行**（`diff -u` 输出为空）。
独立两处采集互相印证：证据脚本（`01-host-before.txt` → `04-host-after.txt`）
与 live 用例内部的基线快照 → 结束时快照；宿主 nft 规则集全程为空
（`nft list ruleset` 0 字节）。

---

## 6. 未做到 / 已知限制（如实）

1. **没有在 AIKernel 定制内核/alpha.14 ISO 上复验**：本棒实测在 L1 宿主
   6.8.0-138 + nft 1.0.2 上完成；工具是用户态调 `ip`/`nft`，内核侧语义应
   一致，但没有 ISO 实跑。
2. **没有装到 `/usr/local/bin/aik-sandbox`**：改动只在仓库里 `make` 出
   `agent/ai/aik-sandbox`，测试用 `AIKERNEL_SANDBOX_BIN` 指向它。生产环境
   需要按原有流程安装（本棒遵守"不打 ISO/不动真机服务"约束）。
3. **外网不可达的两层原因**：netns 无默认路由 + nft 缺省 drop。**故意不加
   默认路由**（避免表被误删后 fail-open，也避免把流量引向宿主转发）。
   因此"外网失败"的直接观测是 `ENETUNREACH`；"nft 在丢"的直接证据是同网段
   目标的 deny/allow 对照 + `counter drop` 计数。
4. **aikbr0 需要写一个 per-device sysctl**（`disable_ipv6=1`）：这是为了让
   宿主 IPv6 路由表不残留 `fe80::/64 dev aikbr0`。它只作用于我们自建的
   aikbr0，但仍属于"宿主上动了 sysctl"这一事实，如实登记。
5. **网桥保留**：最后一个 veth 工作区销毁后 `aikbr0` 仍在（无地址、无成员、
   无路由）。这是按"aikbr0 成员清空"的措辞做的；若要"桥也不留"，删一行即可，
   但那样"成员清空"就无法用 `ip -o link show master aikbr0` 证明。
6. **地址池是 ⟨ADDR-2⟩/16 内的顺序分配**：`.net.seq` 与 `*.meta` 是唯一
   依据；手工删 meta 会造成地址可被复用（有占用探测，实际不会撞车）。
7. **重启后运行时状态丢失**：netns/veth 不持久，工作区元数据仍在。
   `workspace_run` 会幂等自愈（重建 netns/veth/规则并回写元数据），
   `workspace_net_allow action=rebuild` 是显式入口。
8. **loop 首挂偶发 EIO 是既有问题**：create 后首次 run 偶发
   `mount … Input/output error`（W79 loop 复用路径），`test_workspace --live`
   也复现（一次 18/20，重跑 20/20）。与本棒无关，live 用例对首挂做了一次
   重试并注明原因。
9. **`workspace_create` 对已存在的工作区仍是幂等返回**：想从 net=none 改成
   net=veth 需要先 destroy 再建（不提供在线改网络模式）。
10. **模型端到端未跑**：两个新工具经 `exec_workspace_channel`（executor 的同一
    分发入口）与 `tools.json` 校验验证，但没有可用模型跑"模型 → tool_call"全链路。
11. **D2 确认流程未做 TTY 实跑**：`ai_danger_classify` 断言
    `workspace_net_allow`=D2、`workspace_net_status`=D0（单测覆盖），
    没有用真实 TTY 确认一遍。

---

## 7. 证据索引

`~/aikernel-longterm/evidence/w81d/`

| 文件 | 内容 |
|---|---|
| `00-env.txt` | 时间/内核/nft/iproute2/git 分支与 HEAD/tools.json 计数 |
| `01-host-before.txt`、`04-host-after.txt`、`04-host.diff` | 宿主 ruleset 与 IPv4/IPv6 路由表前后对照（diff 0 行） |
| `02-unit.txt` | 非 root 单测：52 checks / 0 failed |
| `03-live.txt` | root live：28/28（含 deny/allow/destroy/宿主对照） |
| `05-residue.txt` | netns/veth/网桥成员/产物目录/临时根的残留现场 |
| `06-runall-tail.txt` | `run_all` 尾部 12 行 + PASS 计数 |
| `07-audit.txt` | `audit_capabilities --check` 原文（tools=208 seed=225） |
| `08-new-tools.txt` | `tools.json` 中两个新工具与 `workspace_create` 的完整定义 |
| `09-git.txt` | `git status --short` + `git diff --stat` |
| `10-manual.txt` | 手工演示逐条命令与逐字输出（本报告 §5 的来源） |
| `w81d-evidence.sh` | 可重跑的证据脚本 |
