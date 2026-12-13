# W82-APPPOLICY — V4.5 画像结论 → 自动策略（LSM 规则 + 路径白名单）

- 分支：`w82b-apppolicy`（基线 `main@30cd2be`，未动 `main`）
- 宿主：L1 `⟨ADDR-1⟩`，Ubuntu `6.8.0-138-generic`，`/sys/kernel/security/lsm = lockdown,capability,landlock,yama,apparmor`
- 证据：`~/aikernel-longterm/evidence/w82b/`
- 结论一句话：**生成侧完整可用且每条规则可解释；下发侧在本机 fail-closed 拒绝（无 `ai` LSM），并在第二道探测处如实报告"内核没有用户态规则注入面"——没有伪造成功。**

---

## 1. 交付物

| 类别 | 内容 |
|---|---|
| 新代码 | `agent/ai/tools/app_policy.h`（117 行）、`agent/ai/tools/app_policy.c`（约 2050 行） |
| 新单测 | `agent/ai/tests/test_app_policy.c`（200 个断言） |
| 工具 | `app_policy_generate`（R/D1）、`app_policy_apply`（W2/D3），**复用 `appctl` 通道** |
| 通道数 | 24（不变，复用 appctl） |
| 工具数 | 218 → **220** |
| seed | 235 → **237**（区头 9 + 单件 220 + 配方 8） |
| 回归 | `tests/run_all` **56/56 ALL PASS** |
| 能力审计 | `audit_capabilities.py --check` → `W75 CHECK PASS ... tools=220 domains=9 desktop=20 seed=237` |

注册 6 处 + 锚点/生成物（全部落地）：

1. `agent/ai/Makefile` —— `app_policy.c` 进 `COMMON_SRCS`
2. `agent/ai/tools/app_ctl.c` —— `app_policy_*` 前缀委派 `exec_app_policy_tool`（同通道复用）
3. `agent/ai/tools/gen_registry.py` —— `SUB_MAP` 两件 + `appctl_tools()` 两个工具定义 + `EXPECTED_TOOL_COUNT=220` + `EXPECTED_TOOL_NAMES`（有序）+ `EXPECTED_TOOL_NAMES_SHA256=5c21de40…7fba3`
4. `agent/ai/tools/audit_capabilities.py` —— `EXPECTED_TOOLS=220`、`EXPECTED_SEED_COUNT=237`、kinds `tool:220`、同名 SHA
5. `agent/ai/tests/Makefile` + `agent/ai/tests/run_all.sh` —— 新测试目标与执行项；`SB_EXEC_SRCS`/`MEM_ALL_SRCS`/`test_app_ctl` 补 `app_policy.c`
6. `README.md` + `SOURCE-MANIFEST.json` —— 口径 220 工具 / 24 通道 / seed 237 / 56-56，清单计数 1103 跟踪文件
7. 生成物重跑：`tools.json`、`tools.openai.json`、`tools-sandbox.json`、`tool_catalog.txt`、`sme-seed-w51.jsonl`、`tools_report.txt`
8. 其它硬编码 218 的锚点（`test_bpf/app_profile/app_ctl/desktop/exec_contract/memory_api/range/sched/workspace/workspace_net/corpus_aliases`）同步为 220/237

---

## 2. 设计

### 2.1 生成（`app_policy_generate`，纯读）

- 输入：`app`（绝对路径，内部依次跑 `app_profile_static` / `app_profile_dynamic`）**或** `profile_static` / `profile_dynamic`（JSON 或 `@文件`）。内部跑画像直接复用 W81 通道（`exec_app_profile_channel`），不重写采样。
- 输出 schema `aik-app-policy/1`：`rules[]`（`kind/op/op_id/deny/path_prefix/label_id/sensitive/requires_confirm/witnesses`）+ `allowlist{read,write,exec,net}` + `sensitive_hits[]` + `stats` + `warnings/degraded`。
- **可解释**：每条规则带 `because`（人话）与 `fact{seq,basis,path}`（哪条画像事实）；`basis=dynamic` 的 `seq` 就是 `app_profile_dynamic` 的事件序号。唯一不来自观测的规则是"目标自身 exec"，其 `basis=static` 且 `because` 明写。
- **最小权限**：只对出现过的路径写 allow；没出现过的路径一条规则都不写（由 LSM 默认策略决定）。**永不生成 allow-all**：生成侧丢弃 `path_prefix=/`、空前缀、`op=any`，校验侧再拒一次，下发侧第三次拒（三处独立）。
- **危险项**：命中 `/etc/shadow`、`/etc/gshadow`、`/etc/sudoers(.d)`、`~t/`、`**/.ssh/`、`/proc/<pid>/mem|environ|kcore`、`/proc/kcore`、`/dev/mem|kmem|port`、`/etc/ssl/private/`、`/etc/ssh/ssh_host_*`、`/var/lib/shadow` 时：生成**精确路径 deny**（绝不放大到父目录）、规则标 `sensitive=true` + `requires_confirm=true`、策略级 `requires_confirm=true`。
- **合并**：按 `(kind, op, path_prefix)` 去重；同键 allow/deny 冲突时 deny 胜。

### 2.2 与内核规则面的逐项对齐（写代码前先读的）

| 内核事实 | 本实现的处理 |
|---|---|
| `AI_LSM_RULE_MAX = 64` | `APOL_MAX_RULES = 64`，超限置 `cap_hit` 并在 warnings 明说丢了 N 条（不静默截断） |
| `AI_LSM_PATH_PREFIX_LEN = 64`（前缀 ≤63） | `APOL_PREFIX_LEN = 63`；超长路径逐级向上收敛到能容下的目录前缀（计 `clamped`），绝不切断路径分量 |
| 前缀匹配是 `strncmp` | 目录前缀一律带结尾 `/`，避免 `/etc` 命中 `/etcfoo` |
| 同级"前缀越长越具体，平手 deny 优先" | allow 用目录前缀、deny 用精确路径；敏感路径落在更宽 allow 之下时显式写 warning 说明"靠更长前缀 deny 覆盖" |
| `file_permission` 按 mask 取 `FILE_READ/WRITE/EXEC` | op 编号与 `enum ai_lsm_op_type` 一致，`_Static_assert` + 单测钉住 |
| **`socket_connect`/`socket_sendmsg` 的 `path` 传 `NULL`，只按 pid/label 匹配** | **路径规则无法表达网络目的地址**：net 目标只进 `allowlist.net`，标 `enforceable=false` + `reason` + `because`，绝不像素造假成 path 规则 |
| 同一 `(kind, op, prefix)` 重复下发是更新 | 与生成侧去重语义一致 |

### 2.3 下发（`app_policy_apply`，三道闸 + 状态机）

闸门顺序（任一不过：`refused=true`、`changed=false`、零改动）：

1. 策略校验：schema、`rules` 非空、`op` 必须 1..6（禁 ANY）、前缀合法（非 `/`）、**每条必须有 `because`**、禁 `allow_all=true`。
2. 敏感确认：`requires_confirm` 且未传 `confirm_sensitive=true` → `requires_confirmation`。
3. 内核能力：读 `/sys/kernel/security/lsm` 判 `ai`；没有 → `no_ai_lsm`，**原样报出实际列表**；读不到 → 同一错误码但说明"无法判定，fail-closed"。
4. 注入面：探测 `proc/ai/lsm/rules`、`sys/kernel/ai/lsm/rules`、`proc/ai/lsm_rules`；都没有 → `no_rule_injection_interface`。

状态机（`apol_apply_run`，后端抽象成 `struct apol_sink`）：
`snapshot → 逐条 add → readback 逐条命中校验 →` 任一步失败 `restore(snapshot)`，结果里带 `rules_applied / rolled_back / rollback_ok / fail_rule / snapshot_ref(fnv64)`。单测用临时文件 sink 覆盖成功/中途写失败/读回不一致/快照失败四种路径。

---

## 3. 实测（L1，真机）

### 3.1 真实 APP：`/usr/bin/curl`（用 W81 已采的画像，50 事件）

命令（走真实注册表 + 真实执行器通道）：

```
AIKERNEL_TOOLS_JSON=…/tools/tools.json \
  /tmp/w82b/w82b_drive app_policy_generate args/gen-curl.json out.json
```

结果：`rc=0`，5 条规则，46 条事实被合并，0 丢弃，0 冲突，网络目标 1 条（声明化）。

```json
{"tool":"app_policy_generate","schema":"aik-app-policy/1","ok":true,"policy":{
 "schema":"aik-app-policy/1","app_path":"/usr/bin/curl","app_base":"curl",
 "label":"app-61391b3c","label_id":242,"allow_all":false,"requires_confirm":false,
 "dynamic_available":true,
 "stats":{"rules":5,"merged":46,"dropped":0,"conflicts":0,"clamped":0,
          "cap_hit":false,"sensitive":0,"net":1,"resolved_sonames":3},
 "rules":[
  {"id":1,"kind":"path","op":"file_exec","op_id":4,"deny":false,"witnesses":2,
   "path_prefix":"/usr/bin/curl",
   "fact":{"seq":0,"basis":"static","path":"/usr/bin/curl"},
   "because":"策略主体：目标自身 /usr/bin/curl（静态事实；这是唯一一条不来自运行观测的规则）"},
  {"id":2,"kind":"path","op":"file_read","op_id":2,"deny":false,"witnesses":1,
   "path_prefix":"/lib64/",
   "fact":{"seq":0,"basis":"static","path":"/lib64/ld-linux-x86-64.so.2"},
   "because":"静态画像 elf.interp=/lib64/ld-linux-x86-64.so.2：动态加载器是运行必需"},
  {"id":3,"kind":"path","op":"file_read","op_id":2,"deny":false,"witnesses":34,
   "path_prefix":"/lib/x86_64-linux-gnu/",
   "fact":{"seq":2,"basis":"dynamic","path":"/lib/x86_64-linux-gnu/libcurl.so.4"},
   "because":"动态画像事件 #2 读取了 /lib/x86_64-linux-gnu/libcurl.so.4 → 允许读取 /lib/x86_64-linux-gnu/"},
  {"id":4,"kind":"path","op":"file_read","op_id":2,"deny":false,"witnesses":3,
   "path_prefix":"/etc/",
   "fact":{"seq":33,"basis":"dynamic","path":"/etc/nsswitch.conf"},
   "because":"动态画像事件 #33 读取了 /etc/nsswitch.conf → 允许读取 /etc/"},
  {"id":5,"kind":"path","op":"file_read","op_id":2,"deny":false,"witnesses":11,
   "path_prefix":"/usr/lib/x86_64-linux-gnu/sasl2/",
   "fact":{"seq":39,"basis":"dynamic","path":"/usr/lib/x86_64-linux-gnu/sasl2"},
   "because":"动态画像事件 #39 读取了 /usr/lib/x86_64-linux-gnu/sasl2 → 允许读取 /usr/lib/x86_64-linux-gnu/sasl2/"}
 ],
 "allowlist":{"read":["/lib64/","/lib/x86_64-linux-gnu/","/etc/","/usr/lib/x86_64-linux-gnu/sasl2/"],
              "write":[],"exec":["/usr/bin/curl"],
              "net":[{"proto":"inet","remote":"127.0.0.53:53","count":2,"loopback":true,
                      "enforceable":false,
                      "reason":"ai_lsm_socket_connect/socket_sendmsg 只按 pid/label 匹配（path 传 NULL），路径规则无法表达网络目的地址；本项仅作声明，不下发"}]},
 "sensitive_hits":[],"unresolved_sonames":[],"warnings":[],"degraded":[]}}
```

### 3.2 含敏感路径的画像 → `sensitive=true` + `requires_confirm=true`

合成"读了 `/etc/shadow`、`/proc/4321/mem`、`~/.ssh/id_rsa`"（外加 `/etc/hosts` 让"更宽 allow"场景出现）：

```json
"requires_confirm":true,
"stats":{"rules":6,"merged":1,"sensitive":3,...},
"rules":[
 {"id":3,"op":"file_read","deny":true,"sensitive":true,"requires_confirm":true,
  "path_prefix":"/etc/shadow",
  "fact":{"seq":2,"basis":"dynamic","path":"/etc/shadow"},
  "because":"动态画像事件 #2 命中危险路径 /etc/shadow（读取操作）：危险项绝不自动放行，生成精确 deny 并要求人工确认"},
 {"id":4,"op":"file_read","deny":true,"sensitive":true,"requires_confirm":true,
  "path_prefix":"/proc/4321/mem","fact":{"seq":3,...}},
 {"id":5,"op":"file_read","deny":true,"sensitive":true,"requires_confirm":true,
  "path_prefix":"~/.ssh/id_rsa","fact":{"seq":4,...}},
 {"id":6,"op":"file_read","deny":false,"path_prefix":"/etc/","fact":{"seq":5,"path":"/etc/hosts"}}
],
"sensitive_hits":[{"path":"/etc/shadow",...},{"path":"/proc/4321/mem",...},{"path":"~/.ssh/id_rsa",...}],
"warnings":["敏感路径 /etc/shadow 落在 allow 前缀 /etc/ 之下：由更长的精确 deny 覆盖（内核前缀越长越具体）"]
```

### 3.3 `app_policy_apply` 在 L1 被拒绝（原文）

curl 策略（无敏感项）→ 拒绝：

```json
{"tool":"app_policy_apply","schema":"aik-app-policy/1",
 "policy":{"app_path":"/usr/bin/curl","label":"app-61391b3c","label_id":242,
           "rules":5,"requires_confirm":false},
 "ok":false,"refused":true,"changed":false,"applied":0,
 "error_code":"no_ai_lsm",
 "error":"内核未启用 ai LSM：AI LSM 规则面不存在，策略无法下发（fail-closed，未做任何改动、未写任何规则）",
 "lsm":{"source":"/sys/kernel/security/lsm",
        "raw":"lockdown,capability,landlock,yama,apparmor",
        "actual":["lockdown","capability","landlock","yama","apparmor"],
        "ai_present":false,"probe_error":null},
 "requires_confirmation":false,
 "next_steps":["内核打开 CONFIG_AIKERNEL_SECURITY 并以 lsm=...,ai,... 启动（多令牌 lsm= 已在 W80 修好）",
               "启动后确认 /sys/kernel/security/lsm 里出现 ai",
               "规则注入面就绪后重跑 app_policy_apply"]}
```

敏感策略（未确认）→ 更早的闸门拦下：

```json
{"ok":false,"refused":true,"changed":false,"applied":0,
 "error_code":"requires_confirmation",
 "error":"策略含敏感路径命中（sensitive=true / requires_confirm=true）：必须先人工确认，传 confirm_sensitive=true 才继续；本次未做任何改动"}
```

敏感策略 + `confirm_sensitive=true` → 回到 `no_ai_lsm`（同上，且 `requires_confirmation:true`）。

复现要点：`app_policy_apply` 是 W2，普通用户先被权限分级拦（`普通用户执行 W2 需 root`），root 下还要过 D2 确认/`-y` 短租约；证据用 root + `-y` 语义的驱动跑到工具体，才能看到工具自己的拒绝文本。

### 3.4 注册表可见性（真实 shell）

```
  ID   名字                           通道           风险  描述
  218  app_policy_generate          appctl        R     画像结论 → 自动策略（R/D1，只生成不落盘、不下发）…
  219  app_policy_apply             appctl        W2    策略下发到 AI LSM（W2/D3，fail-closed）…
命中 2 / 注册表共 220 件
```

---

## 4. 测试

`agent/ai/tests/test_app_policy.c`：**200 断言 / 0 失败**（并入 `run_all`，第 56 项）。

覆盖：
- 常量锚点（64/63/op 编号/schema）
- 危险路径分类 17 例（含负例 `/.sshx/`、`/proc/<pid>/status`）
- 路径/前缀合法性、前缀推导（文件→目录、目录→自身、根拒绝、超长收敛不切分量）
- op 名称往返、标签稳定性与范围
- 真实 curl 形态事件流 → 5 规则、全带 because、去重合并 46、无网络 path 规则、无 allow-all
- 合成敏感画像 → 3 条 deny/sensitive/confirm、策略级 confirm、"更宽 allow 需解释"的 warning
- 异常画像：空画像、坏 JSON（动态/静态）、`path="/"` 事件被丢弃、只有网络事件
- 策略往返：render→parse 规则数/标签一致；schema/空策略/allow_all/op=any/prefix=`/`/缺 because/缺 op/70 条 全部拒绝
- LSM 探测三态（无 ai / 有 ai / 读不到）+ 注入面探测（空 root 找不到、造节点能找到）
- 下发状态机四路径：成功（读回 2/2）、中途写失败回滚、读回不一致回滚、快照失败零改动、allow-all 拒下发
- 工具级：`@文件` 生成、缺参、坏动态画像、空画像、真实 `apply` 拒绝（宿主含 `ai` 时自动 skip）、敏感确认、坏 schema

`run_all` 末尾：

```
PASS tests/test_tls_gateway.py
PASS audit_capabilities --check

SUMMARY: pass=56 fail=0
ALL PASS
```

`audit_capabilities.py --check` 原文：

```
W75 CHECK PASS
objects=97 read_any=94/97 (96.9%) direct=87 (89.7%) semantic_structured=68 (70.1%) write=67/75 (89.3%) gaps=33 (P0=0 P1=13 P2=15 P3=5 closed=3) tools=220 domains=9 desktop=20 seed=237
```

---

## 5. 没做到 / 限制（如实）

1. **下发没跑通**：L1 内核没有 `ai` LSM，`apply` 只能证明"拒绝正确"。**且即便内核启用 `ai`，当前内核也没有用户态规则注入节点**（`ai_lsm_rule_add_path/_label` 只是内核内部函数，`/proc/ai/*` 无写口，netlink ACT 走的是 policy 域不是 LSM 规则表）——所以 `no_rule_injection_interface` 这道闸是真实存在的第二道墙，不是本机的偶发情况。要真正下发，需要内核补一个 procfs/netlink 规则注入面（本次按铁律不重编内核）。
2. **注入行协议是"候选协议"**：`apol_sink_node` 的 `path <prefix> <op> <allow|deny>` / `label <id> …` / `clear` 是本工具定义的，只用于承载状态机；内核一旦提供节点，格式很可能不同，需改适配器（输出里 `sink="procfs-line-v1"` 且 degraded 明确写了协议不承载 detail/because）。
3. **网络目标不可表达**：受限于 `socket_connect/socket_sendmsg` 不按路径匹配，`allowlist.net` 只是声明；真正落网策略仍需 `nft_intent_compile`（W81）那条线。
4. **动态画像非 root 跑不了**（需要 `aik-sandbox` 工作区）：给 `app` 路径时内部动态采样会降级为"仅静态事实"，并在 `degraded` 里说明；本报告的 curl 策略用的是 W81 已采的真实画像（`@文件`）。
5. **静态 NEEDED 只有 soname**（`libcurl.so.4` 等），无法直接变成绝对路径规则；只在动态事件里能定位到的才算"已解析"，其余列进 `unresolved_sonames` 并不生成规则（不猜）。
6. **label 维度只生成绑定信息**：规则都是 `kind=path`（内核一条规则只占一个维度），`label_id` 随策略给出；要真正把规则收窄到某工作区，需要先 `ai_lsm_ws_label_set` 给目标进程打标签，而这一步当前也没有用户态接口。
7. `ROADMAP.md` 在仓库里不存在（`docs/` 只有 `AIKERNEL-DOCS-FREEZE.md`、`CLEANUP-AUDIT.md`），V1.4/V4.5 条目未能与文档对照，规格以任务书为准。

---

## 6. 复现

```bash
# 单测
cd agent/ai/tests && make test_app_policy && ./test_app_policy --emit /tmp/apppolicy-ev

# 全量
cd agent/ai && bash tests/run_all.sh          # 期望 pass=56 fail=0

# 审计
cd agent/ai && python3 tools/audit_capabilities.py --check

# 真机策略生成（证据驱动的构建见 evidence/w82b/11-driver.txt）
cd agent/ai
AIKERNEL_TOOLS_JSON=$PWD/tools/tools.json \
  /tmp/w82b/w82b_drive app_policy_generate /tmp/w82b/args/gen-curl.json /tmp/curl-policy.json

# 真机下发（root + -y；本机预期 no_ai_lsm）
sudo -n env AIKERNEL_TOOLS_JSON=$PWD/tools/tools.json \
  /tmp/w82b/w82b_drive app_policy_apply /tmp/w82b/args/apply-curl.json /tmp/apply-refused.json
```
