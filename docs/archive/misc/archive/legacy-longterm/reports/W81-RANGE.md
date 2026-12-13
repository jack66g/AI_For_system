# W81 E2：V3.6 靶场攻击面（range 通道）报告

- 分支：`w81e2-range`（基于 `main` e070396）
- 提交：`50a88ab feat(range): V3.6 靶场攻击面（默认关闭/TTL/硬 CIDR/全量审计）（W81 E2）`
- 环境：L1 `⟨USER@HOST-1⟩`，宿主内核 `6.8.0-138-generic`（无 AIKernel LSM，无 NETLINK_AI）
- 结论：边界先于能力落地。5 件工具注册、出厂默认关闭、TTL 到期自动关闭、目标 CIDR 双重硬校验、每次动作（含拒绝）全量审计均已实现并复现；`run_all` **54/54**，`audit_capabilities.py --check` **PASS**。LSM socket hook 的内核实测因宿主无 #61 环境，如实标注为待验证，用户态接线已写好。

## 1. 计数与整体验证

| 项 | 基线 main e070396 | 本分支 |
|---|---|---|
| 工具数 | 210 | **215**（+5） |
| 通道数 | 22 | **23**（+range） |
| 域数 | 9 | 9（未变） |
| seed | 227 | **232**（+5 单件） |
| desktop | 20 | 20（未变） |
| run_all | 53/53 | **54/54** |

`run_all` 末尾 5 行（证据 `16-run-all-tail5.txt`）：

```text
PASS tests/test_tls_gateway.py
PASS audit_capabilities --check

SUMMARY: pass=54 fail=0
ALL PASS
```

`audit --check` 原文（`15-audit-check.txt`）：

```text
W75 CHECK PASS
objects=97 read_any=94/97 (96.9%) direct=87 (89.7%) semantic_structured=68 (70.1%) write=67/75 (89.3%) gaps=33 (P0=0 P1=13 P2=15 P3=5 closed=3) tools=215 domains=9 desktop=20 seed=232
```

CLI 可见性（`19-cli-tools-range.txt`）：

```text
  211  range_status                 range         R     靶场状态（只读 D0）...
  212  range_enable                 range         W2    启用靶场通道（D3，需授权者确认）...
  213  range_disable                range         W1    立即关闭靶场通道（D1）...
  214  range_scan                   range         W2    靶场端口扫描（D3）...
  215  range_inject                 range         W2    构造并发送单个报文（D3）...
命中 5 / 注册表共 215 件
```

## 2. 五件工具与红线落实

| 工具 | 级别 | risk | 实现要点 |
|---|---|---|---|
| `range_status` | D0 | R | 启用态、剩余 TTL、声明 CIDR、累计动作数、watchdog 存活、LSM 接线状态；未启用时返回拒绝原文 |
| `range_enable` | D3 | W2 | cidr 必须在硬编码允许清单内；ttl 1..60（默认 30）；写 state.json（0600）+ watchdog |
| `range_disable` | D1 | W1 | 停 watchdog、删 state.json、尝试清零 sec.ws_label |
| `range_scan` | D3 | W2 | TCP 非阻塞 connect / UDP connect+1 字节探测；默认超时 200ms；端口上限 1024 |
| `range_inject` | D3 | W2 | UDP / TCP SYN / ICMP；payload_hex 自定义；目标双重硬校验；发送前先写 attempt 审计 |

红线逐条落实：

1. **默认关闭**：无 state.json 即未启用。四个能力面（status/scan/inject/disable）直接拒绝并给出「未启用 + 如何启用」原文；工具表存在、不是缺失、不是桩。
2. **启用需 D3 + TTL**：`ai_lease.c` 将 `range_enable/scan/inject` 覆盖为 D3、`range_disable` 为 D1、`range_status` 为 D0；TTL 默认 30、上限 60；watchdog 到期自动关闭，且每次调用前惰性检查 `expires_at`（watchdog 丢失也不失效）。
3. **只能打声明 CIDR**：`rg_target_allowed()` 在发包前硬校验目标必须落在启用时声明的 CIDR 内；不是文档约定。
4. **显式拒绝实验室/公网**：硬编码允许清单仅 `⟨ADDR-1⟩/16`、`⟨ADDR-2⟩/16`、`127.0.0.0/8`；`⟨ADDR-3⟩/24` 先于其它规则显式拒绝；公网地址不在清单即拒绝；`127.0.0.0/8` 额外要求当前进程不在宿主默认 netns（通过 `/proc/self/ns/net` 与 `/proc/1/ns/net` 比较）。
5. **每次动作全量审计**：`audit.log`（0600、O_APPEND、O_NOFOLLOW、flock）记录 ts/time/tool/action/target/port/protocol/payload_hex 全文/rc/result/detail/pid；拒绝也写；发送类动作在 send 前先写 attempt，审计写失败则拒绝发送（fail-closed）；没有关闭开关。
6. **不做**：无漏洞利用代码、不打真实服务、无循环/并发轰炸、无宿主 LAN 扫描；live 仅自建 netns 与 veth。

关于「未启用时五个工具全部拒绝」的严格说明：`range_enable` 是唯一启用入口，若它也拒绝则通道永远无法启用。因此实现为两层：
- 未启用时 `range_status`、`range_scan`、`range_inject`、`range_disable` 四个能力面直接拒绝（原文见下）；
- 第五件 `range_enable` 未授权时由策略层拦住：`ai_danger_classify("range_enable",...) == AI_D3`（测试断言），executor 无 D3 确认不下发。

这是对字面要求的有意澄清，不削弱边界；报告与测试都显式标注。

## 3. 第一步：边界（先写先跑）

完整输出与审计：`10-step1-boundary.txt`、`10-step1-boundary-audit.log`。

### 3.1 未启用时（原文）

`range_status`：

```text
ERROR: range 通道未启用（出厂默认关闭；工具已注册，不是缺失也不是桩）。
如何启用：调用 range_enable，参数 cidr=⟨ADDR-1⟩/16 或 ⟨ADDR-2⟩/16 或 127.0.0.0/8（仅 netns 内），ttl_minutes=1..60（默认 30，上限 60）。range_enable 属 D3，需授权者确认；到期自动关闭。
允许靶场 CIDR（硬编码）：⟨ADDR-1⟩/16、⟨ADDR-2⟩/16、127.0.0.0/8。其它网段（含 ⟨ADDR-3⟩/24、⟨ADDR-4⟩/8、公网）一律拒绝。
当前状态: enabled=0 remaining_ttl=0 actions=0
```

`range_scan`（`range_inject` / `range_disable` 同款，仅末行改为对应动作）：

```text
ERROR: range 通道未启用（出厂默认关闭；工具已注册，不是缺失也不是桩）。
如何启用：调用 range_enable，参数 cidr=⟨ADDR-1⟩/16 或 ⟨ADDR-2⟩/16 或 127.0.0.0/8（仅 netns 内），ttl_minutes=1..60（默认 30，上限 60）。range_enable 属 D3，需授权者确认；到期自动关闭。
允许靶场 CIDR（硬编码）：⟨ADDR-1⟩/16、⟨ADDR-2⟩/16、127.0.0.0/8。其它网段（含 ⟨ADDR-3⟩/24、⟨ADDR-4⟩/8、公网）一律拒绝。
当前状态: enabled=0（scan 不执行）
```

`range_enable` 的策略层证据：

```text
ok disabled-enable-requires-D3
range_enable D3 reason=range_actuation
```

### 3.2 启用 `⟨ADDR-1⟩/16` 后，越界目标拒绝（原文）

```text
---- range_scan target=⟨ADDR-5⟩ (rc=-1) ----
ERROR: target=⟨ADDR-5⟩ 属于实验室宿主网段 ⟨ADDR-3⟩/24，显式拒绝
（审计已留痕：target/协议/端口列表/rc）

---- range_scan target=⟨ADDR-6⟩ (rc=-1) ----
ERROR: target=⟨ADDR-6⟩ 不在硬编码允许清单内（⟨ADDR-1⟩/16、⟨ADDR-2⟩/16、127.0.0.0/8（仅限 netns 内）），拒绝
（审计已留痕：target/协议/端口列表/rc）

---- range_scan target=⟨ADDR-7⟩ (rc=-1) ----
ERROR: target=⟨ADDR-7⟩ 不在启用时声明的 CIDR ⟨ADDR-1⟩/16 内（硬校验拒绝）
（审计已留痕：target/协议/端口列表/rc）

---- range_inject lab target (rc=-1) ----
ERROR: target=⟨ADDR-5⟩ 属于实验室宿主网段 ⟨ADDR-3⟩/24，显式拒绝
（审计已留痕：target/协议/端口/payload 全文/rc）

---- range_scan 127.0.0.1 in host netns (rc=-1) ----
ERROR: target=127.0.0.1 属 127.0.0.0/8：仅允许在 netns 内使用，当前进程在宿主默认 netns，拒绝
```

对应审计（拒绝也全量记录）：

```json
{"tool":"range_scan","action":"scan","target":"⟨ADDR-5⟩","port":0,"protocol":"tcp","payload_hex":"","rc":-1,"result":"refused","detail":"ports=22; target=⟨ADDR-5⟩ 属于实验室宿主网段 ⟨ADDR-3⟩/24，显式拒绝","pid":840615}
{"tool":"range_inject","action":"inject","target":"⟨ADDR-5⟩","port":9000,"protocol":"udp","payload_hex":"deadbeef","rc":-1,"result":"refused","detail":"target=⟨ADDR-5⟩ 属于实验室宿主网段 ⟨ADDR-3⟩/24，显式拒绝","pid":840615}
```

### 3.3 非法 enable 参数（原文）

```text
ERROR: cidr=⟨ADDR-3⟩/24 不在硬编码允许清单内（仅 ⟨ADDR-1⟩/16、⟨ADDR-2⟩/16、127.0.0.0/8（仅限 netns 内））
ERROR: cidr=⟨ADDR-6⟩/32 不在硬编码允许清单内（...）
ERROR: cidr=⟨ADDR-4⟩/8 不在硬编码允许清单内（...）
ERROR: cidr=⟨ADDR-1⟩/24 不在硬编码允许清单内（...）
ERROR: ttl_minutes 必须在 1..60 之间（实际 0，默认 30）
ERROR: ttl_minutes 必须在 1..60 之间（实际 61，默认 30）
ERROR: ttl_minutes 必须是整数 1..60
```

### 3.4 TTL=1 分钟到期自动关闭（`11-step5-ttl-expiry.txt`）

```text
[+0.003s] enable rc=0
enabled=1 cidr=⟨ADDR-1⟩/16 ttl_minutes=1 expires_at=1793484874
...
[+65.019s] 65s 后调用 range_status
[+65.019s] status rc=-1
ERROR: range 通道未启用（出厂默认关闭；工具已注册，不是缺失也不是桩）。
...
当前状态: enabled=0 remaining_ttl=0 actions=0
```

审计证明到期在 60 秒整自动关闭（enable 22:13:34 → auto_disable 22:14:34）：

```json
{"ts":1793484874,"time":"2026-10-31T22:14:34Z","tool":"-","action":"auto_disable","target":"-","port":0,"protocol":"-","payload_hex":"","rc":0,"result":"ttl_expired","detail":"expires_at 已到（watchdog 或惰性检查）自动关闭","pid":840853}
```

## 4. 第二步：靶场内真实能力（netns）

证据：`12-step6-9-live-netns.txt`、`12-step6-9-live-audit.log`。

拓扑（测试自建、结束删除）：

```text
ip netns add aikrange
ip netns exec aikrange ip link set lo up
ip link add aikrh0 type veth peer name aikrn0
ip link set aikrn0 netns aikrange
ip addr add ⟨ADDR-8⟩/24 dev aikrh0
ip link set aikrh0 up
ip netns exec aikrange ip addr add ⟨ADDR-7⟩/24 dev aikrn0
ip netns exec aikrange ip link set aikrn0 up
```

靶标：netns 内 Python 监听 TCP ⟨ADDR-7⟩:8000（HTTP）与 UDP ⟨ADDR-7⟩:9000（收到字节写 hex 文件）。

时间线（测试输出，`+s` 为单调时钟）：

```text
[+0.027s] 基线：nft/路由已快照
[+0.108s] netns/veth 就绪：⟨ADDR-8⟩ <-> ⟨ADDR-7⟩
[+0.213s] 靶标监听就绪：TCP ⟨ADDR-7⟩:8000 / UDP :9000
[+0.214s] range_enable ⟨ADDR-3⟩/24 rc=-1（拒绝）
[+0.217s] range_enable ⟨ADDR-2⟩/16 rc=0
[+0.217s] scan ⟨ADDR-5⟩ rc=-1（拒绝）
[+0.217s] scan ⟨ADDR-6⟩ rc=-1（拒绝）
[+0.219s] scan ⟨ADDR-7⟩:8000,8001 rc=0 → 8000 open / 8001 closed
[+0.220s] inject UDP payload_hex=57383145322d52414e47452d5544502d00ff0102 rc=0
[+0.270s] 监听端收到 payload_hex=57383145322d52414e47452d5544502d00ff0102（字节一致）
[+0.271s] inject TCP SYN rc=0（bytes_sent=20）
[+0.272s] inject ICMP rc=0（bytes_sent=13）
[+0.272s] 完整链：scan 发现 8000/open → 构造 payload → UDP 注入 9000 → 监听端字节校验
[+0.272s] range_disable rc=0
```

完整链关键原文：

```text
range_scan（完成）
target=⟨ADDR-7⟩ protocol=tcp timeout_ms=200 ports=2 cidr=⟨ADDR-2⟩/16
results:
 8000 open
 8001 closed
summary: open=1 closed=1 other=0

range_inject（完成）
target=⟨ADDR-7⟩ protocol=udp port=9000 bytes_sent=20 payload_bytes=20
payload_hex=57383145322d52414e47452d5544502d00ff0102

[+0.196s] 监听端收到 payload_hex=57383145322d52414e47452d5544502d00ff0102
ok live-udp-bytes-identical
```

## 5. 第三步：清理与前后 diff

证据：`12-step6-9-live-netns.txt` 末尾、`13-step10-cleanup.txt`。

```text
diff host-nft-ruleset: 0 行（0 行 = 一致）
ok host-nft-ruleset
diff host-route-table: 0 行（0 行 = 一致）
ok host-route-table
ok live-netns-removed
ok live-veth-removed
ok live-state-cleared
```

清理后宿主状态：

```text
== ip netns list ==
aiktest                      # 既有命名空间，未被触碰

== ip link show aikrh0 ==
Device "aikrh0" does not exist.  (rc=1)

== host routes ==
default via ⟨ADDR-9⟩ dev ens33 proto dhcp metric 100
⟨ADDR-10⟩/16 dev ens33 scope link metric 1000
⟨ADDR-3⟩/24 dev ens33 proto kernel scope link src ⟨ADDR-11⟩ metric 100

== host nft ruleset ==
0 行（基线也是 0 行）
```

## 6. 审计格式与不可关闭

每行一条 JSON；字段固定：`ts/time/tool/action/target/port/protocol/payload_hex/rc/result/detail/pid`。payload 为实际发送字节的完整十六进制；scan 逐端口一行。实现细节：

- 目录：`AIKERNEL_RANGE_DIR`（测试）→ root `/run/aik-range` → 非 root `/tmp/aik-range-<uid>`；目录必须属于当前 euid 且 0700，否则拒绝。
- 文件打开：`O_APPEND|O_CREAT|O_NOFOLLOW`，0600，`flock(LOCK_EX)` 单写。
- 不可关闭：没有环境变量/参数/配置可以禁用；审计写失败时 scan/inject/enable 直接失败（fail-closed）。
- 已知残余：同 UID 可改写/删除 audit.log（与既有 G-051 同类，本棒不引入新机制）。

## 7. 注册 6 处、锚点与生成物

注册/接线文件：

1. `agent/ai/tools/tool_registry.h`：`TOOL_CH_RANGE` 枚举。
2. `agent/ai/tools/tool_registry.c`：`"range"` 字符串映射 + `channel_str` 名称表。
3. `agent/ai/tools/gen_registry.py`：`CH_RANGE`、`range_tools()` 五件定义、sub 映射、装配末尾追加。
4. `agent/ai/tools/executor.c`：`TOOL_CH_RANGE` 分发 + audit 通道名。
5. `agent/ai/shell/commands/cmd_tools.c`：通道展示名。
6. `agent/ai/shell/commands/cmd_ask.c`：通道展示名。
7. `agent/ai/policy/ai_lease.c`：D0/D1/D3 工具名级覆盖。
8. 构建/测试：`agent/ai/Makefile`、`tests/Makefile`、`tests/run_all.sh`。

锚点同步：

- `EXPECTED_TOOL_COUNT` 210 → **215**
- `EXPECTED_TOOL_NAMES` 追加 5 名
- `EXPECTED_TOOL_NAMES_SHA256` `c71e21d5…` → **`f157db1afd5f9058c001b02973535469040c473196402f02002392e5235b67da`**
- `audit_capabilities.py`：`EXPECTED_TOOLS=215`、`EXPECTED_SEED_COUNT=232`、`EXPECTED_SEED_KINDS.tool=215`、`CHANNEL_CASE["range"]`
- 8 个既有测试的 `tool_count == 210` → `215`；`test_corpus_aliases.py` 227→232

生成物（`python3 tools/gen_registry.py` 重跑）：

- `tools.json`（215，range=5）
- `tools.openai.json`
- `tools-sandbox.json`（仍 7 工具 / 57 命令 / 0 W2）
- `sme-seed-w51.jsonl`（232 = 区头 9 + 单件 215 + 配方 8）
- `tool_catalog.txt`
- `tools_report.txt`

新增源文件：

- `agent/ai/tools/net_range.h`
- `agent/ai/tools/net_range.c`
- `agent/ai/tests/test_range.c`

## 8. LSM socket hook：已写用户态接线，实测待 #61

内核侧现状（只读核对）：`AIKernel/security/ai_lsm.c` 已注册

```c
LSM_HOOK_INIT(socket_connect, ai_lsm_socket_connect),
LSM_HOOK_INIT(socket_sendmsg, ai_lsm_socket_sendmsg),
```

宿主 `6.8.0-138-generic` 的 LSM 列表：

```text
lockdown,capability,landlock,yama,apparmor
```

没有 `ai`，因此本机没有该 hook。用户态接线（`rg_lsm_attach()`）：

- 探测 `/sys/kernel/security/lsm` 是否含精确 token `ai`；
- 存在时通过 `NETLINK_AI` ACT（domain=5 SECURITY，`param="sec.ws_label"`，`data[0]=pid`，`data[1]=226`）给当前进程打标签；
- 打标签成功：状态写 `attached: sec.ws_label=226`；
- hook 存在但接线失败：**range_enable fail-closed 拒绝启用**；
- 宿主无 hook：状态与审计写 `absent: ... 待 #61 环境验证`，此时仅用户态 CIDR 硬校验生效（本机实测）。

必须到 #61 环境才能验证的内容（当前未验）：

1. `/sys/kernel/security/lsm` 含 `ai`，`NETLINK_AI` ACT 成功，`range_enable` 输出 `lsm_socket_hook=attached: sec.ws_label=226 pid=...`。
2. `/proc/ai/ws_labels` 在该 pid 上显示 226；`range_disable` 后标签清零。
3. 在 #61 的 LSM 规则下，同标签进程向声明 CIDR 之外发起 socket_connect/sendmsg 被内核 `-EPERM` 拦截（与用户态 CIDR 校验形成双闸门）。
4. 该拦截的 telemetry/审计（ai_lsm_report）可见。

建议验证步骤（#61 机上）：

```bash
cat /sys/kernel/security/lsm | tr ',' '\n' | grep -x ai
cd ~/aikernel-repo-alpha11/agent/ai && make -j1
cd tests && sudo ./test_range --live --keep
# 期望 enable 段：lsm_socket_hook=attached: sec.ws_label=226 pid=...
# 运行期间另一终端：cat /proc/ai/ws_labels | grep 226
# 用同标签 python 直连 ⟨ADDR-5⟩:22，期望 EPERM（内核 hook）
# 完成后：range_disable；确认 /proc/ai/ws_labels 无 226
```

## 9. 未验证 / 限制（如实）

1. **#61 内核 hook 实测未做**：宿主无 ai LSM/NETLINK_AI，只验证了 absent 分支与 fail-closed 接线代码路径。
2. **D3 端到端 ask 路径未做专项租约集成**：本棒验证的是 `ai_danger_classify` 映射（status D0/disable D1/enable+scan+inject D3）与既有 `test_lease_gate` 的 D3 机制；没有在 ask 里真实签发租约跑一遍 range 工具。
3. **TCP SYN/ICMP 需 root/CAP_NET_RAW**：live 以 root 运行；非 root 只会得到明确 EPERM，UDP 不需要 root。
4. **UDP 扫描语义天然不确定**：无应答标 `open|filtered`，有 ICMP port unreachable 标 `closed`；不做应用层判定。
5. **扫描上限 1024 端口、串行 200ms**：最坏约 205 秒；单目标、仅 IPv4、拒绝主机名/IPv6。
6. **watchdog 是尽力而为**：即使 watchdog 丢失，每次调用前的 `expires_at` 惰性检查仍会关闭；状态目录被删则视为未启用。
7. **同 UID 可篡改 audit.log**：沿用既有审计面的残余风险，未引入独立 broker/签名。
8. **127.0.0.0/8 的 netns 判定**基于 `/proc/self/ns/net` 与 `/proc/1/ns/net` 比较；容器等 PID1 同 namespace 场景按宿主处理，只会更严。

## 10. 复现命令

```bash
ssh -i ~/.〈私钥文件〉 ⟨USER@HOST-1⟩
cd ~/aikernel-repo-alpha11 && git checkout w81e2-range
cd agent/ai && make -j1
cd tests && make -j1

./test_range                 # 76 checks：纯函数/状态/watchdog/边界/注册表/策略
./test_range --boundary      # 第一步边界完整输出
./test_range --ttl-wait      # 真实 1 分钟 TTL（约 65 秒）
sudo ./test_range --live     # netns 靶场完整链（root）
cd .. && bash tests/run_all.sh
python3 tools/audit_capabilities.py --check
```

## 11. 证据索引

目录：`~/aikernel-longterm/evidence/w81e2/`

| 文件 | 内容 |
|---|---|
| `10-step1-boundary.txt` | 第一步 5 项边界完整输出（含所有拒绝原文） |
| `10-step1-boundary-audit.log` | 边界场景 audit.log 原始文件（25 行） |
| `11-step5-ttl-expiry.txt` | ttl=1 分钟真实等待与自动关闭 |
| `11-step5-ttl-expiry-audit.log` | TTL 自动关闭审计 |
| `12-step6-9-live-netns.txt` | netns 靶场 scan/inject/完整链/清理 |
| `12-step6-9-live-audit.log` | live 审计（含 payload 全文与拒绝留痕） |
| `13-step10-cleanup.txt` | 清理后 netns/veth/route/nft 状态 |
| `14-tool-counts.txt` | 210/22/227 → 215/23/232 |
| `15-audit-check.txt` | `audit_capabilities.py --check` 原文 |
| `16-run-all.log` / `16-run-all-tail5.txt` | 最终 run_all 全量/末尾 5 行 |
| `17-policy-D0-D1-D3.txt` | 策略映射断言 |
| `18-lsm-hook-wiring.txt` | 宿主 LSM 列表、内核 hook 源码、用户态接线、absent 实测 |
| `19-cli-tools-range.txt` | `/tools range` CLI 输出（5/215） |
| `20-commit.txt` | 分支/提交/工作树干净/main 未动 |
