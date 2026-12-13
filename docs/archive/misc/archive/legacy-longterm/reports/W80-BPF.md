# W80 棒 2-B：用户态 BPF loader + nfqueue 消费者

- 波次：W80 棒 2-B（BPF 用户态能力面；本棒只改用户态仓库，未触碰内核树）
- 基线：`ef7ebdb`（193 工具 / 18 通道 / seed 210 / run_all 47/47），本棒不 commit
- 环境：L1 `⟨ADDR-1⟩`（Linux 6.8.0-138-generic，非 AIKernel）+ qemu（AIKernel #60，Linux 6.18.39，稳定副本 `~/alpha13-qemu/bzImage`，md5 `026e33b7…`）
- 结论：**成（带 #61 待验项）**——四件工具、19 号 `bpf` 通道、手写 LSM 程序、nfqueue 消费者全部落地并接线；L1 上 loader/BPF_LINK_CREATE/nfqueue 真收包+verdict 全通；#60 上 TRACEPOINT 加载/附着/卸载全通，LSM 加载与 nfqueue 绑定按预期如实失败（`CONFIG_BPF_LSM=n`、`CONFIG_NETFILTER_NETLINK_QUEUE=n`）。LSM 的"真拦截生效"与 #60 的 nfqueue 只能等 #61。

## 1. 做了什么

### 1.1 四件工具（新增 `bpf` 通道）

| 工具 | risk | 实现落点 | 行为 |
|---|---|---|---|
| `bpf_prog_load` | W2 | `tools/bpf_tools.c:1181` | `bpf()` 系统调用直接加载：内置 `minimal`（TRACEPOINT）/`deny_path`（LSM），或自定义 AIKBPF01 文件；`attach=true` 时 LSM 走 `BPF_LINK_CREATE(BPF_LSM_MAC)`、TRACEPOINT 走 perf_event + `BPF_LINK_CREATE(BPF_PERF_EVENT)`。返回 prog_id/fd/type/name/tag + 真能力探测。 |
| `bpf_prog_list` | R | `tools/bpf_tools.c:1604` | `BPF_PROG_GET_NEXT_ID` → `BPF_PROG_GET_FD_BY_ID` → `BPF_OBJ_GET_INFO_BY_FD` 枚举 id/type/name/tag/created_by_uid，标 `mine=yes`（本进程持有）；非 root EPERM 如实报错。 |
| `bpf_prog_unload` | W1 | `tools/bpf_tools.c:1719` | 先解 link，再关 prog fd，最后 `BPF_PROG_GET_FD_BY_ID` 复验 `ENOENT`；仍被他方引用时如实报"未完全卸载"。只卸载本进程加载的程序。 |
| `nfqueue_pump` | W2 | `tools/bpf_tools.c:2125` | `NETLINK_NETFILTER(12)` 原始 `NFQNL_MSG_CONFIG/PACKET/VERDICT`；queue 0..65535、timeout 100..60000ms、max 1..1000 包硬上限；打印 IPv4/IPv6 + TCP/UDP 五元组并按 accept/drop 回 verdict；退出前 UNBIND + close。 |

### 1.2 最小 BPF loader（不引 libbpf）

- 系统调用封装：`bpf_sys()` = `syscall(__NR_bpf, cmd, attr, sizeof(union bpf_attr))`（x86_64 `__NR_bpf=321`，另有 aarch64/i386 兜底）。
- 命令覆盖：`BPF_PROG_LOAD` / `BPF_PROG_GET_NEXT_ID` / `BPF_PROG_GET_FD_BY_ID` / `BPF_OBJ_GET_INFO_BY_FD` / `BPF_LINK_CREATE`。
- 真能力探测（`ai_bpf_probe_system`，`tools/bpf_tools.c:361`）：`/proc/sys/kernel/unprivileged_bpf_disabled`、`/sys/kernel/btf/vmlinux` 大小、`/boot/config-$(uname -r)`（不可读则 unknown）、`/sys/kernel/security/lsm`、`/proc/kallsyms` 的 `bpf_lsm_file_open` / `nfqnl_recv_config`。每个工具输出都带这行探测，避免"看起来成功"。
- 程序来源：
  a) 内置手写指令数组（`ai_bpf_build_minimal` `:747`、`ai_bpf_build_deny_path` `:771`）；
  b) 自定义 `.bpf` 文件（`AIKBPF01`：8B magic + 头 + raw instructions，`struct ai_bpf_file_hdr` 见 `tools/bpf_tools.h`）。**不解析 ELF**（L1 无 clang，见 §5）。
- fd 生命周期：`g_progs[]` 进程内登记表持有 prog fd/link fd；进程退出 fd 关闭 → 内核自动回收（零残留）；`bpf_prog_unload` 主动关 fd 并复验。

### 1.3 手写 LSM 程序 `deny_path`（不是玩具）

- 程序来源：纯手写 BPF 指令（22 条），无 clang。
- 逻辑：
  1. `file = ctx->args[0]`（LSM 上下文 = 参数数组）；
  2. `path = &file->f_path`（偏移来自 vmlinux BTF，不硬编码）；
  3. `bpf_d_path(path, buf, 128)`（helper 147）；
  4. 若 `buf` 以 `prefix`（默认 `/tmp/aikbpf`，1..32 字节）开头 → `return -EPERM`；否则 `return 0`。
- `attach_btf_id` 的解析：**不能找 `file_open`，必须找 `bpf_lsm_file_open`**（`security/bpf/hooks.c` 的 LSM_HOOK 注册 + `kernel/bpf/bpf_lsm.c` 的 `BTF_ID(func, bpf_lsm_file_open)`）；本棒写了最小 BTF 解析器（`ai_bpf_btf_find_func` `:553`、`ai_bpf_btf_member_offset` `:608`，只认 BTF 格式、不引 libbpf），两者都从 `/sys/kernel/btf/vmlinux` 运行时取得；解析失败即拒绝加载。
- 加载路径：`prog_type=BPF_PROG_TYPE_LSM`、`expected_attach_type=BPF_LSM_MAC`、license=GPL（内核强制）、`attach_btf_id=bpf_lsm_file_open`；`attach=true` 再 `BPF_LINK_CREATE(prog_fd, 0, BPF_LSM_MAC, 0)`。
- 诚实口径：活动 LSM 列表不含 `bpf` 时，即使加载+附着成功，`lsm/file_open` 也不会被调用（不生效）。工具在这种情况下输出**显式警告**，不冒充成功。

### 1.4 nfqueue 消费者

- `socket(AF_NETLINK, SOCK_RAW, 12)` + `bind`；`NFQNL_CFG_CMD_PF_UNBIND`（忽略失败）→ `PF_BIND`（必需，带 ACK）→ `BIND(queue)` + `CFG_PARAMS(copy_range=65535, COPY_PACKET)` + `QUEUE_MAXLEN=1024`。
- 收包：`poll()` 硬超时；解析 `NFQA_PACKET_HDR` + `NFQA_PAYLOAD`；IPv4 解析 IHL/proto/src/dst/ports，IPv6 解析 40B 头；打印 `pkt#N id=… hook=… PROTO src:port -> dst:port len=… -> ACCEPT/DROP`；`NFQNL_MSG_VERDICT` 回 `NF_ACCEPT(1)/NF_DROP(0)`。
- 上限与清理：`timeout_ms` 100..60000、`max_packets` 1..1000（代码与注册表 schema 双钳制）；到时/达上限即 `UNBIND` + `PF_UNBIND` + `close`（socket 关闭内核也会释放 handler）。
- 不装规则：工具**不**安装 nft/iptables 规则；没有规则引流的队列会等到超时并明确说明"这是预期"。

### 1.5 注册表 / 执行器接线（全部照 W78/W79 的坑位）

- `tools/gen_registry.py`：
  - `CH_BPF="bpf"` `:89`；四件工具定义 `:2601-2742`；`SUB_MAP` 全部 `["netsec"]` `:390`；`CHANNEL_RETURN` 增 `CH_BPF`；报告分通道循环增 `CH_BPF`。
  - `EXPECTED_TOOL_COUNT=197` `:761`；`EXPECTED_TOOL_NAMES` 末尾追加四名 `:961`；SHA-256 由脚本实际值回填 `:966`（`96f81f10…674da93f`）。
- `tools/tool_registry.h:47` 新增 `TOOL_CH_BPF`；`tools/tool_registry.c:75` from_str + `channel_str` 数组同步。
- `tools/executor.c:6045` `case TOOL_CH_BPF` → `exec_bpf_channel`；`:6080` 审计通道名 `bpf（BPF loader + nfqueue）`。
- `shell/commands/cmd_ask.c:901`、`shell/commands/cmd_tools.c:37` 两处 channel switch 补 `bpf`。
- `tools/audit_capabilities.py`：`EXPECTED_TOOLS=197`、`EXPECTED_SEED_COUNT=214`、`EXPECTED_SEED_KINDS.tool=197`、`EXPECTED_TOOL_NAMES_SHA256`、`CHANNEL_CASE["bpf"]="TOOL_CH_BPF"`。
- 构建：`Makefile:153` 编入 `tools/bpf_tools.c`；`tests/Makefile:105/262` 的 `SB_EXEC_SRCS`/`MEM_ALL_SRCS` 增 `bpf_tools.c`；`:29/:359` 新增 `test_bpf`；`tests/run_all.sh:34` 增 `test_bpf`。
- 硬编码计数断言同步：`test_sched.c`、`test_workspace.c`、`test_memory_api.c`、`test_exec_contract.c`、`test_desktop_tools.c` 193→197；`test_corpus_aliases.py` 210→214 / 193→197。

### 1.6 顺手修掉的真缺陷（超出本棒范围，但阻塞参数校验）

`tools/tool_registry.c` 的 `parse_parameters()` 只从 properties 的**值对象**里找 `"name"`，而 gen_registry 生成的 schema 把参数名放在**成员键**上（`"id": {…}`），且值对象无 `name` 字段 → `parse_tool_param` 一律返回 `AI_ERR_PARSE`，**所有 197 件工具的 `param_count` 恒为 0、required 永不回填**（`params_min_json` 也会给模型发空 schema）。本棒改为从成员键取参数名（`tools/tool_registry.c:112`、`:208/:222`），`test_bpf` 直接断言 `unload.id` 必填/min=1、`nfqueue.timeout_ms` max=60000。修复后 run_all 48/48 全绿（证明对既有工具无回归）。

## 2. 关键设计决策与口径

1. **不引 libbpf/libnetfilter_queue**：L1 无外网、拿不到库；全部走 `bpf()` 与 netlink 原始报文，构建零新依赖。
2. **不解析 ELF**：`command -v clang` 为空（见 §5），无法产出 `.bpf.o`；文件加载定义为 `AIKBPF01`（magic+头+raw insns），并明确拒绝非该 magic 的输入。内置样例全部手写指令。
3. **BTF 用最小解析器**：只认 BTF 头/类型段/字符串段，kind 1..19，未知 kind 直接失败；不处理 split BTF / BTF.ext / 变量。`attach_btf_id` 必须是 `bpf_lsm_file_open` 的 FUNC id（不是 `file_open`），`f_path` 偏移必须是 `struct file` 成员偏移；两者解析失败一律拒绝加载，**绝不硬编码偏移**。
4. **fd 所有权 = 零残留**：程序随本进程 fd 存活；`bpf_prog_unload` 只动 `mine=yes`。卸载后一定用 `BPF_PROG_GET_FD_BY_ID` 复验；仍可取得则报"未完全卸载"，不谎报成功。
5. **风险分级**：`load=W2`、`list=R`、`nfqueue_pump=W2`、`unload=W1`。任务书正文写"卸载是 W1"，工具清单处写 `(W2)`；本实现采用正文口径 W1（卸载只关自己持有的 fd，是清理动作，不放大能力）。
6. **能力探测全真**：`unprivileged_bpf_disabled`、vmlinux BTF、CONFIG_*、活动 LSM、kallsyms 符号，每个工具输出都带；#60 上 config 不可读时用 kallsyms 符号缺失作为"未编"佐证，并在错误文案里写明"#60 预期/需 #61"。
7. **nfqueue 硬上限**：timeout 60s、1000 包；任何路径（含错误）都 close socket；不自动改防火墙规则。
8. **附着失败自动回滚**：`attach=true` 时若 `BPF_LINK_CREATE`/perf_event 失败，关闭已加载程序并报错，避免"半加载"残留。

## 3. 验收数字（最终代码）

- `make -B -j1`：rc=0；警告 **1 条**（存量 `tools/macro_tools.c:638` `-Wformat-truncation`），**新增 0**；error **0**。
- `tests/test_bpf`：**46 checks / 0 failed**（注册表接线、BTF 解析、指令回归、参数校验、非 root 诚实失败）。
- `bash tests/run_all.sh`：**48/48 PASS**（原 47 + `test_bpf`）。
- `python3 tools/audit_capabilities.py --check`：**PASS**，`tools=197 domains=9 desktop=20 seed=214`；`read_any=94/97 (96.9%)`。
- 工具 **197** / 通道 **19**（新增 `bpf`）；`tools.json` SHA-256 锚点 `96f81f10c59dcde5919eeb8593358ee299d64d83f7896fa2873b83fe674da93f`。
- 运行时证据：L1 `test_bpf --live` **ALL OK**、`--nfqueue-e2e` **ALL OK**；qemu #60 `test_bpf --live` **ALL OK**（预期失败路径如实失败）。

## 4. 实跑证据（`~/aikernel-longterm/evidence/w80/bpf/`）

索引：`index.txt`。核心文件：

| 文件 | 内容 |
|---|---|
| `01-test-bpf-default.txt` | 非 root 单测 46/46 PASS |
| `02-build.txt` / `03-accept.txt` | make -B -j1 / run_all 48 / audit PASS |
| `04-l1-live.txt` | L1 root live：list→load→unload→attach→deny_path→nfqueue→最终 list |
| `05-l1-nfqueue-e2e.txt` | L1 真收包：临时 nft 表 + UDP 回环 → 五元组 + DROP |
| `06-l1-tools-display.txt` | `aikernel-shell /tools bpf`（L1，4 件） |
| `07-qemu60-run.log` | qemu #60 逐步输出（探测/加载/失败原文/最终零残留） |
| `08-qemu60-serial.log` | #60 完整串口日志 |
| `09-qemu60-probe.txt` | #60 探测原文 |
| `10-zero-residue.txt` | L1 零残留检查 |

### 4.1 L1（Linux 6.8.0-138-generic，root，非 AIKernel）

探测：`unprivileged_bpf_disabled=2`；`vmlinux_btf=存在(6099393 B)`；`CONFIG_BPF_LSM=y`；`active_lsm_bpf=否`；`CONFIG_NETFILTER_NETLINK_QUEUE=m`。

- `bpf_prog_list`：列出 21 个系统程序（全部 `mine=no`），说明全局枚举与 tag/name 解码正常。
- `bpf_prog_load sample=minimal attach=false`：`prog_id=459 type=TRACEPOINT(5) name=aik_min insns=2 license=GPL`；list 出现 `mine=yes fd=3`；`bpf_prog_unload id=459` → `已卸载…（BPF_PROG_GET_FD_BY_ID → ENOENT）`；list 消失。
- `minimal attach=true`：`attach=perf_event(BPF_PERF_EVENT) link_fd=5`——**`BPF_LINK_CREATE` 真链路验证通过**；随后 unload 成功。
- `sample=deny_path`：`attach_btf_id=70830（bpf_lsm_file_open）f_path_off=152`；LSM 程序**加载并附着成功**（`prog_id=461`），但工具输出警告：`活动 LSM 列表不含 bpf（lockdown,capability,landlock,yama,apparmor）——程序已加载并附着，但 lsm/file_open 当前不会被调用，实际不生效；需要启动参数 lsm=...,bpf（留给 #61 验证）`。已 unload，零残留。
- `nfqueue_pump`（无规则）：绑定成功，300ms 超时，输出"未收到任何包（队列没有 nft/iptables 规则引流；如需实测，先加 nft …）"。
- `--nfqueue-e2e`（临时 nft 表 `inet aik_w80`，仅 UDP 47123 → queue 47，子进程发回环包，结束删表）：
  `已绑定 NFQUEUE queue=47 …`；`pkt#1 id=1 hook=3 UDP 127.0.0.1:35254 -> 127.0.0.1:47123 len=34 -> DROP`；`结果: 收到 1 包，发送 1 个 verdict（policy=drop）…零残留`。
- 零残留：最终 list `mine=yes fd=` 记录数 **0**；`nft list tables` 空；无 `test_bpf`/qemu 进程；无 netfilter netlink socket。

### 4.2 qemu AIKernel #60（Linux 6.18.39，root）

探测原文（`09-qemu60-probe.txt`）：

```
6.18.39
2
-r--r--r-- 1 root root 7225745 /sys/kernel/btf/vmlinux
bpf_lsm_sym=0
nfqnl_sym=0
capability,ai        # /sys/kernel/security/lsm（无 bpf；串口无换行，后接 ls 错误）
/boot/config-6.18.39: No such file（config 不可读，用 kallsyms/errno 佐证）
```

- `bpf_prog_list`：**正常执行**，返回 `未发现已加载的 BPF 程序（列表为空）`；走完整执行器（注册表 → 租约闸门 → `TOOL_CH_BPF`）也成功：`[audit] tool=bpf_prog_list channel=bpf（BPF loader + nfqueue） args={} result=ok`。
- `bpf_prog_load sample=minimal`：**真实成功** `prog_id=1 fd=3 type=TRACEPOINT(5) name=aik_min insns=2 license=GPL`；`attach=true` 也成功 `link_fd=5`（perf + BPF_LINK_CREATE）；unload 复验 ENOENT，列表回到空。
- `bpf_prog_load sample=deny_path`：**如实失败**（rc=AI_ERR_API）——
  `ERROR: vmlinux BTF 中找不到 bpf_lsm_file_open 的 FUNC 定义——内核未编 BPF_LSM（/proc/kallsyms 也无 bpf_lsm_file_open；#60 预期如此，需 #61）；拒绝用猜测的 attach_btf_id 加载`
  `权限说明: 本次失败与 unprivileged_bpf_disabled=2 无关（root/CAP_BPF 不受该开关限制）；根因是内核未编 BPF_LSM。`
- `nfqueue_pump`：**如实失败**（rc=AI_ERR_GENERIC）——
  `ERROR: NFQNL_CFG_CMD_PF_BIND(AF_INET) 失败：Invalid argument (errno=22)`
  `原因: 本内核未编 nfqueue（CONFIG_NETFILTER_NETLINK_QUEUE=n，/proc/kallsyms 无 nfqnl_recv_config），内核返回 EINVAL；需 #61`
- 最终 list：`未发现已加载的 BPF 程序（列表为空）` → 零残留。
- `/tools bpf`（显式 `AIKERNEL_TOOLS_JSON=~t/w80/tools/tools.json`）：`命中 4 / 注册表共 197 件`（194 `bpf_prog_load` … 197 `nfqueue_pump`）。

## 5. 没做到 / 偏离（诚实清单）

1. **没有 clang**：`command -v clang`/`llvm-objdump` 均为空。所有样例是**手写指令数组**，没有 `clang -target bpf` 编译链路；也因此**没有 ELF 解析**，文件加载只支持自定义 `AIKBPF01`（头 + raw insns）。这是明确的能力边界，不是桩。
2. **LSM"真能生效"未证明**：L1 内核编了 BPF_LSM 但启动参数 `lsm=` 不含 `bpf` → 程序可加载、可附着（trampoline 建立成功），但 hook 不会被调用，工具显式告警"不生效"；#60 则 `CONFIG_BPF_LSM=n`，按预期加载失败。**实际 -EPERM 拦截效果只能等 #61**（带 `CONFIG_BPF_LSM=y` 且 `lsm=...,bpf`）。
3. **#60 的 nfqueue 不可用**：`CONFIG_NETFILTER_NETLINK_QUEUE` 未编（内核 config 不可读，但 `/proc/kallsyms` 无 `nfqnl_recv_config`、PF_BIND 返回 EINVAL 双重佐证）。工具按验收要求输出"未编 nfqueue，需 #61"。L1 的 nfqueue **真收包+verdict** 已证明，但依赖测试脚本临时安装的 nft 规则；工具本身不装规则（安全边界）。
4. **风险分级口径冲突**：任务书"风险分级"段写 unload=W1，工具清单处写 `(W2)`；本实现取 W1，理由见 §2.5。若验收坚持 W2，只需把注册表 risk 改一处（`gen_registry.py` 的 `tool_bpf_prog_unload`）并重跑锚点。
5. **W2 实跑走的是通道入口**：非 TTY 下租约闸门对 D2 返回 `CONFIRM_REQUIRED`（executor 层），自动化证据无法交互确认；`test_bpf --live` 因此直接调 `exec_bpf_channel`（与执行器 `case TOOL_CH_BPF` 同一实现），而 R 类 `bpf_prog_list` 已额外走完整 `tool_executor_run`（#60 audit 行可见）。这不是绕过风险分级：W2 的 D2 映射仍由 executor 承担。
6. **只支持两种 prog type**（LSM/TRACEPOINT）；文件里其它 type 直接拒绝。没有 map、tail call、BTF-defined struct_ops、BPF_PROG_TEST_RUN、pin、BTF.ext。
7. **unload 只能按本进程 fd**：他方程序（`mine=no`）拒绝；没有 `BPF_PROG_GET_FD_BY_ID` + 强行 detach 的路径（内核也不允许关别人的 fd）。
8. **nfqueue 只处理 accept/drop**：没有 NF_REPEAT/NF_STOLEN、没有 conntrack/UID/GID/SECCTX 元数据、没有 GSO/VLAN 解析；IPv6 代码路径已写但**未做端到端实测**（L1 只测了 IPv4）。
9. **BTF 解析器是最小实现**：kind 1..19、拒绝未知 kind；不处理 split BTF/BTF.ext；`f_path` 偏移按字节取（bit offset 低 24 位 / 8）。#61 若 BTF 缺失，deny_path 会明确拒绝而不是猜偏移。
10. **参数解析修复是范围外改动**：`tool_registry.c` 的 param 名来源缺陷（§1.6）会改变所有工具的 `params_min_json` 输出（从空 schema 变为真实 schema）。run_all 48/48 证明无回归，但它是本棒顺带修的既有缺陷，评审时请留意。
11. **qemu 磁盘里的旧注册表**：`~t/w80/tools/tools.json` 是本棒从仓库复制的 197 件；ISO 安装路径下的注册表仍是旧版（182 件），因此 guest 里 `/tools bpf` 必须显式 `AIKERNEL_TOOLS_JSON`（证据里已如此），新 ISO 重打后自动消失。
12. **nfnetlink_queue 模块**：L1 上由 nfnetlink 自动加载（refcount 0），本棒未卸载（避免影响宿主网络栈）；它不是我方 socket/程序残留。BPF 程序与 netlink socket 均已零残留。
13. **`BPF_LINK_CREATE` 的 LSM 分支**只在 L1 跑到"附着成功"（hook 不生效）；#60 因加载失败没走到 link_create；其 target_fd=0/target_btf_id=0 口径依据内核源码 `kernel/bpf/syscall.c`（LSM 分支）与 libbpf 行为，留待 #61 运行时复核。
14. **没有 `bpf_prog_load` 的 pin/持久化**：本设计就是"随进程 fd 存活"，agent 重启后程序自动消失；若后续需要跨重启常驻，需要 bpffs pin（不在本棒范围）。

## 6. 留给 #61 验证的风险

1. **CONFIG_BPF_LSM=y + 启动参数 `lsm=...,bpf` 缺一不可**：#61 若只编不开，`deny_path` 会像 L1 一样"加载/附着成功但不生效"——工具会告警，但验收必须做真实 open 测试。检查：`grep -c bpf_lsm_file_open /proc/kallsyms` ≠ 0 且 `/sys/kernel/security/lsm` 含 `bpf`。
2. **`ctx[0] == struct file *` 的假设**：手写程序按 fentry/LSM 参数数组布局取 `ctx[0]`；#61 上需用真实文件验证（open `/tmp/aikbpf-*` 应 `EPERM`，open 其它路径不受影响）。若 #61 改成 BTF-typed ctx 直传，需调整指令（`ctx + 0` 取值方式）。
3. **`bpf_d_path` 对 LSM 的可用性**：6.18 源码 `bpf_lsm_func_proto → tracing_prog_func_proto` 含 `BPF_FUNC_d_path`；#61 若调整 helper allowlist，verifier 会拒绝，工具会带 verifier log 失败（不会假成功）。
4. **BTF 偏移随内核变化**：`struct file.f_path` 偏移在 #61 可能变（6.8 是 152）；本实现运行时从 vmlinux BTF 取，自动适配；**前提是 #61 保留 `CONFIG_DEBUG_INFO_BTF=y`**。若 BTF 被裁掉，deny_path 会拒绝加载。
5. **LSM 返回值范围**：`lsm/file_open` 期望 int；`-EPERM` 在允许范围。若 #61 对 hook 返回值做更严格范围校验，可能需要在 verifier log 里调整。
6. **nfqueue #61**：需 `CONFIG_NETFILTER_NETLINK_QUEUE=y/m`。若 #61 只编成模块，第一次 PF_BIND 会触发 autoload（本棒在 L1 已见）；若 initramfs/rootfs 缺模块则仍失败，错误文案会从"未编"变成"模块不可用"，需按实际 errno 复核。
7. **tracefs**：TRACEPOINT 的 perf link 需要 `/sys/kernel/tracing` 或 `/sys/kernel/debug/tracing` 已挂载；#60 本次可用，#61 若裁剪 tracefs，`attach=true` 会失败并自动卸载（工具会提示传 `tracepoint=group/name` 或 `attach=false`）。
8. **锁死/安全启动**：若 #61 开 lockdown/secure boot，root 也可能被拒 `bpf()`（EPERM/EACCES）；`unprivileged_bpf_disabled=2` 本身不拦 root，但 LSM/lockdown 可能。工具会把 errno 与探测值一起给出。
9. **LSM 顺序**：`bpf` 通常应放在 `lsm=` 列表末位；顺序错可能导致 hook 未注册或行为差异——#61 启动参数需与内核文档一致。
10. **两次加载的 fd 语义**：`bpf_prog_list` 是全局枚举（需 CAP_BPF）；#61 上若 agent 以非 root 运行，list 会 EPERM（工具已说明），而 load/unload 本身也需要 root/CAP_BPF。
