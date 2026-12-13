# DSK-01 · occ 服务协议 v0

状态（2026-12-02）：B4 只读工具面、B5 三入口共用同一 OCC 会话、B7-4a 通用工具进度帧 D/G 已实装（§8.4–§8.7）；本协议其余部分仍是提案，基线以仓 HEAD 为准。§8.7 保持原文。

## 请用户核对

1. 建议固定桌面的“固定”限定为布局与组件不可编辑，会话、模型和确认仍可操作。**目标口径**：普通桌面、桌面一、桌面二共用同一份会话。**现状（B5 起）**：文字控制台、原生桌面组件与默认回环 Web 桌面已共用同一 OCC 会话；B5 前 Web 桌面自有 `chats/` 为历史。
2. 建议同一用户可同时从普通桌面和桌面一观看一轮，写入权只给一个驱动端。需要换端操作时由持有端释放，运行中的轮先完成或中断。
3. 建议桌面二只发起已登记的动作意图。确认由普通桌面或桌面一的可信交互面承接。

本文件 2026-12-13 起按 R05-3 分两部分：**A 已实装契约**（§6 现行命令、§8 全部小节、§1.1–§1.6 的 G 路线原型）与 **B 提案**（其余各节，未实装）。每个小节标题带状态；提案实装时，正文在**同一笔提交**里从 B 挪入 A（完成判据，R05-3）。文件名里的 v0 是协议版本，保留，链接不动。状态标法全仓统一（R07-8）：已实装（写提交号）/ 部分实装 / 规格未实装 / 提案。

## A 已实装契约

## 6. 斜杠命令映射与 TUI 回归（已实装；命令数与 /permission 行 2026-12-13 核改，R05-3/R07-8）

命令名共 27 个（2026-12-13 对 occ.c 逐字面量复核）：控制器处理 25 个（含 `/permission`——LD-01 三档拍板后新增，`73a99a7`；`/perm` 为其别名，不计；`/unplan` 为 `/plan` 的关断形式；`/shell` 已按 B2/D3 退役，不计入），另有 TUI 自管的 `/help` 与 `/exit`（`tui_view.c`）。旧 `exit`、`quit`、`:q` 同由前端解释。R05 评审时记的「19 个命令名」是当时的过时数，不在沿用。

| 命令 | 前端行为与服务调用 | 源码 |
|---|---|---|
| /new | 本地进入空态，首条消息前才 create；正在跑的旧轮保持其 sid，驱动权随收口释放 | `occ.c:3175–3196` |
| /clear | archive 后换空态 | `occ.c:3197–3256` |
| /delete | delete → confirm → 换空态 | `occ.c:3257–3322` |
| /theme、/zoom | 前端本地行为，配置归控制台呈现 | `occ.c:3323–3326` |
| /sessions | list、open、subscribe、history.list | `occ.c:3327–3328` |
| /tasks | task.list/get 与 task.changed | `occ.c:3329–3330` |
| /lang、/lang zh、/lang en | prefs.lang.get/set，当前端更新文案与输入法；系统级默认走管理员 `aikctl lang set`（occ.c 语言档判读处） | `occ.c:3333–3349` |
| /su、/su 0 | identity.elevate.begin/drop，可信输入面和 identity.changed | `occ.c:3350–3410` |
| /status | status.get | `occ.c:3411–3447` |
| /models | model.list/select；对未配模型可 setup.begin。筛选显隐、列表游标属前端 | `occ.c:3449–3450,3950–3995` |
| /rename [title] | session.rename；无参打开输入框 | `occ.c:3451–3453` |
| /tools、/sandbox、/trace、/lease | tools.list、sandbox.status、trace.list、lease.list | `occ.c:3454–3461` |
| /compact | session.compact，依回包切换至新 sid | `occ.c:3462–3528` |
| /autocompact [status|on|off] | 用户行为开关（B3/PL-3）：`~/.occ/settings.toml` 0600 原子写 + `settings.audit` 变更审计；只关自动换窗，手动 `/compact` 不受影响；环境总闸 `OCC_AC=off` 优先 | `occ.c:4018–4082` |
| /memory [status|write on|write off] | 只关新的跨会话写回；检索/注入始终开启（D8：不提供 `/memory off`、不暴露 `OCC_SME=off`）；配额/服务/最近写回在 status 如实展示 | `occ.c:4083–4157` |
| /plan、/unplan | B2 plan 只读门（会话级、不落盘）：非 R 工具与 `/~` 在 W2 之前硬拒；`/status` 显示 `plan=on|off` | `occ.c:4356–4371` |
| /config [get <key>] | 只读配置概览（api_key 仅显示是否配置/长度；旧 setter 无消费者已退役） | `occ.c:4475` |
| /permission [status|readonly|auto|full] | LD-01 用户三档查看/切换（别名 /perm）：落盘 `permission_mode`、写审计、本会话即时生效（occ.c `cmd_permission`，`73a99a7`） | `occ.c:4504–4560` |
| /shell [args] | **B2 已退役（2026-11-30）**：交互/单条 shell 逃逸退出产品面，输入按未知命令处理；`/bin/sh` 保留为系统脚本解释器，系统命令改由 `/~` 在沙箱内执行（租约/W2/审计照常） | —（删除前 `occ.c:3529–3554`） |
| /undo、/redo | session.undo/redo，回放由 history.changed 驱动 | `occ.c:3556–3565` |
| /help、/exit | 前端本地帮助与注销。注销关闭连接，撤销席位权限 | `tui_view.c:459–509` |

B3 行为开关落盘格式（自有文件，不碰 `model.toml`）：`autocompact = true|false`、`memory_write = true|false`、`permission_mode = readonly|auto|full`（LD-01，`73a99a7`）；优先级＝环境总闸（`OCC_AC=off`/`OCC_SME=off`，测试用）＞ 用户设置 ＞ 缺省 on。设置写失败保留旧值与旧文件并明确报错；变更行含 ts/uid/old/new/source/result。

DSK-03 的首个客户端须用现有 pty 和字节差分验证：① 新会话空态与旧轮不归错 sid；② 通告、重试清屏、工具调用配对和退出原因；③ 模型向导探测完成或失败可由 setup.changed 重建，输入与秘密留席位；④ 阻塞屏、确认关闭、取消、重连和两席位不同 UID；⑤ 侧栏分页、任务面板、上下文用量和回放，处理服务重启；⑥ 中文档的候选/提交、Home/End、滚动与缩放仍归呈现端；⑦ 审计失败按原策略可见，管理员不能凭客户端显示获得工具可执行权。

当前 `/ask` 由 `aikernel-api` 受理，读取 question 与 api-* session，走进程级会话锁，成功回 session/answer（`user/services/api/apiask.c`）。迁移在服务侧把它接为无头客户端，保留已有 HTTP 字段和错误映射。未绑定可验证主体的 HTTP 请求不能借用宿主 root 会话。（B5 第一项已落地：桌面聊天改走席位进程经 `occ --desktop-chat` 进同一 OCC，见 §8.4/§8.5。）B5 前桌面端自带的聊天与存储（`dtchat.c`、`dtstate.c` 的 chats/ 路径）为历史，按 DEC-08 冻结。

## 8. 只读工具契约（B4，2026-11-30）——已实装；§8.5a 为 LD-01 补齐（R05-3）

本节定义 OCC 侧 15 件 typed 只读工具的外部契约。实现细节（宿主固定 argv、脱敏正则、
内部缓冲）由实现固化，不在协议层展开。**现状**：二进制默认不注册这些工具；只有三入口
显式置位后才进入工具面。控制台/API 按“真读全”验收，桌面只验“配置已置 + 沙箱未放松 +
读失败诚实”（见 §8.4）。

### 8.1 工具清单（全部 R）

| 工具 | 动作 / 参数 | `data` 主要字段 |
|---|---|---|
| `service_status` | `action=list\|failed\|show\|timers`；`unit?`；`limit` 1..200 | `units[]` / `properties{}` / `timers[]` |
| `log_query` | `source=journal\|dmesg\|file`；`unit?`、`priority?`、`since?`、`path?`、`limit` 1..200 | `records[]`、`count`、`truncated` |
| `process_list` | `action=list\|info\|top`；`pid?`、`sort=cpu\|rss\|pid`、`include_cmdline?`、`limit` 1..200 | `processes[]` / `status{}`、`io{}`、`cgroup` |
| `disk_usage` | `action=df\|du\|stat\|mounts`；`path?`、`depth` 1..3、`limit` 1..100 | `filesystems[]` / `entries[]` / `stat{}` / `mounts[]` |
| `pkg_status` | `action=installed\|updates\|policy\|info`；`package?`、`query?`、`limit` 1..500 | `packages[]` / `updates[]` / `package{}` |
| `session_list` | `action=list\|show`；`session?`、`limit` 1..100 | `sessions[]` / `properties{}`（`remote_present` 布尔） |
| `boot_status` | `action=summary\|cmdline\|slots\|analyze`；`limit` 1..100 | `kernel_cmdline`、`slots{}`、`times{}`、`blame[]` |
| `firewall_status` | `action=runtime\|persistent\|diff`；`family=inet\|inet6\|all`；`limit` 1..500 | `ruleset{}` / `sha256`、`bytes`、`summary` / `only_runtime[]`、`only_persistent[]` |
| `time_status` | `action=status\|timesync\|timezone` | `timezone`、`ntp_synchronized`、`ntp_server`、`system_time`、`rtc_time` / `server`、`offset_ms`、`stratum` |
| `cgroup_status` | `action=tree\|usage\|limits`；`path?`（`/sys/fs/cgroup` 前缀）；`limit` 1..100 | `cgroups[]`（memory/cpu/pids） |
| `upgrade_status` | `action=status\|slots\|log`；`limit` 1..200 | `current_slot`、`stable`、`next`、`trying`、`last_result` / `log_tail[]` |
| `conntrack_list` | `action=list\|count\|summary`；`proto=tcp\|udp\|icmp\|all`；`src?`、`dst?`、`limit` 1..500 | `entries[]`、`count`、`total` |
| `file_hash` | `path` 必填；`algo=sha256`；`max_bytes` 1..1073741824 | `path`、`algo`、`hash`、`bytes`、`mtime`、`truncated` |
| `policy_status` | `action=get\|validate`；`key?` | `source`、`sha256`、`modes{}`、`users[]`、`warnings[]` |
| `audit_status` | `action=status`（B4 只做状态） | `chain{}`（`head`、`nodes`、`evicted`、`enable`、`period`）、`source` |

参数对象一律 `type:object`、`additionalProperties:false`；未知字段、越界值、路径中的 `..`
与首字符 `-` 的包名/单元名/会话名按 `E_ARG` 拒绝。`recall` 不在这 15 件之内：它由
`OCC_RECALL_TOOL` 单列注册，不连带 `task`，风险同样为 R。

### 8.2 `aik-read/1` JSON 信封

成功：

```json
{"schema":"aik-read/1","ok":true,"tool":"<name>","data":{},
 "meta":{"source":"host|proc|journald|loginctl|nft|aikctl|procfs|sysfs",
         "identity":"root|admin|user","count":0,"truncated":false,
         "bytes":0,"dur_ms":0}}
```

失败：

```json
{"schema":"aik-read/1","ok":false,"tool":"<name>",
 "error":{"code":"E_...","message":"<人话，双语>"},
 "meta":{"source":"...","identity":"...","count":0,"truncated":false,
         "bytes":0,"dur_ms":0}}
```

- `ok` 是唯一成功判据；`ok=false` 时 `data` 不出现，`error.code` 为稳定 ASCII。
- `meta.count` 是主数组条数；`meta.truncated` 表示工具内部 6000B/条数上限触发；
  `meta.bytes` 是截断前序列化字节数；`meta.dur_ms` 是工具内部耗时。
- 新工具内部硬上限 6000B；外层 `occ_tool_exec` 的 8KB 截断不得产生半截 JSON。
- 节点/二进制/单元/包缺失必须 `ok=false`（`E_NOT_FOUND`/`E_UNAVAILABLE`），不得空成功；
  权限不足必须 `E_PERM`，不得降级为“0 条”。

### 8.3 错误码（15 件共用）

| code | 语义 |
|---|---|
| `E_ARG` | 参数非法、越界或未知字段 |
| `E_NOT_FOUND` | 节点/二进制/单元/包不存在 |
| `E_PERM` | 权限不足（root/CAP） |
| `E_UNAVAILABLE` | 服务/模块/节点未启用 |
| `E_TIMEOUT` | 宿主命令超时（固定 10s） |
| `E_EXEC` | fork/exec 失败或退出码非 0 |
| `E_PARSE` | 宿主输出不可解析 |
| `E_TOO_LARGE` | 输入/输出超上限 |
| `E_UNSUPPORTED` | action/algo 不支持（B4 只支持 sha256） |
| `E_INTERNAL` | 内存/内部错误 |

### 8.4 统一 R 审计与三入口配置

**统一 R 审计**：已注册、有效风险为 R、且不自行审计的工具，每次调用在策略审计日志落
且仅落一行：`tool=<name>`、`result=OK|ERROR`、`danger=R`、`confirm=read-tool`、
`lease` 为空。`args` 统一为 `k=v; k=v; ...`（ASCII，≤240B）：路径/单元/查询/会话/包名
只落 `sha256:<hex>` 与长度，不写原文、不写命令、不写输出；`dur_ms`/`bytes`/`rc` 由执行
面注入。审计写入失败不改变工具结果、不改变 `rc/text`。`netlink_sense` 保留其内部审计，
不产生第二行；`task` 为 W1，不进入统一 R 审计面。plan 模式放行的 R 工具照常审计；
R 工具不触发 W2 门。每次执行另有既有 trace JSONL 的 `tool_exec` 一行（工具/参数摘要/
rc/耗时/输出字节），两套记录口径独立，都不得缺少。

**三入口 env**（仅契约，不规定实现顺序）：

| 入口 | 置位 | 不置位 |
|---|---|---|
| `aik-console` 真执行会话（4 条执行行） | `OCC_READ_TOOLS=1`、`OCC_RECALL_TOOL=1`、`OCC_NETCFG_TOOLS=1` | `OCC_ORCH_TOOLS`（gate-only 行也不加读工具旗） |
| `aikernel-api.service` | `Environment=OCC_READ_TOOLS=1`、`Environment=OCC_RECALL_TOOL=1`、`Environment=OCC_NETCFG_TOOLS=1` | `OCC_ORCH_TOOLS` |
| `desktopd` 席位进程（`aik-console` 认证后以席位用户拉起；8091） | spawn `occ --desktop-chat` 时在子进程 env 置 `OCC_READ_TOOLS=1`、`OCC_RECALL_TOOL=1`、`OCC_NETCFG_TOOLS=1`；确认模式下另置 `OCC_DESKTOP_CONFIRM=1`，并按会话置 `OCC_DESKTOP_SES_ALLOW`（`user/desktop/web-demo/dtchat.c`） | `OCC_ORCH_TOOLS`；不传 `--allow-w2` |
| `aik-desktop.service`（系统静态壳；桌面版不再 enable） | 保留 B4 的两行 `Environment=`（静态壳不做 AI，不 spawn occ） | — |

三入口都**不显式置** `OCC_ORCH_TOOLS`；`recall` 只靠 `OCC_RECALL_TOOL` 单列。B5.2 时本段原结论「因此 `task` 不注册」已不成立——`OCC_ORCH_TOOLS` 自 B5.3 起**缺省为开**（未置位＝开，`occ_core/orch.c` 的 `occ_orch_tools_enabled`），桌面入口由 dtchat 显式置 `=0` 才关；现状以 §8.6 为准（R05-3 点名的「task 缺省注册」缺项在此补齐）。B5 第一项起桌面 AI 走「席位进程 + 同一 OCC」：
`aik-console` 认证后以席位用户身份（`setpriv --reuid/--regid/--init-groups
--inh-caps=-all` 同款降权链）拉起 `desktopd`，其 `/api/chat` 再以同一用户身份
spawn `occ --desktop-chat <db_abs> <ses_id> <dev:ino>`——会话库、trace、审计
（`$HOME/.aikernel/audit.log`）与工具面都与文字控制台同源；模型配置只在席位用户
自己的 `$HOME/.aikernel/model.toml`，desktopd 不读 key、不再直连模型。

`--desktop-chat` 置 `no_pending=1`（不续跑控制台/上一进程留下的待执行工具）与
`read_only=1`：非 `R` 工具（含域内判 W1 的 `write`/`edit`/`bash`/`rm`/`mv`/`mkdir`）
在 plan 门之后、W2 门之前被 `DENY readonly-entry` 拒绝并审计；写面随确认通道留
B5 后半。桌面首条消息用 `occ --desktop-session-new <db_abs>` 建会话，stdout 输出
`ses_<32hex>\t<dev:ino>`（与 `--desktop-chat` 的 argv[4] 同口径）。

### 8.5 桌面确认帧与写面（B5.2，2026-12-01）

`--desktop-chat` 在 `OCC_DESKTOP_CONFIRM=1` 时切换为确认帧模式；未设置时
保持 B5.1 的 plain 行为（stdin 读到 EOF、`read_only=1`、W2 unattended）。

- 输入帧：`P`（prompt，1..4096B，首帧且恰一条）、`A`（`<id> <y|n|s>`，
  仅在等待确认时读取）。输出帧：`T`/`R` 语义不变，新增 `C`（payload 为
  7 段 TAB：`id tool risk ses_allow key why digest`，总长 ≤1024B）。
- 门序 plan → read_only → W1 确认 → W2。R 直接放行；W1（policy 对所有
  档位为 ALLOW_AUTO）在桌面入口必经人工确认，y/n/s 与 TUI 同义；W2 严格
  沿用档位：仅 PRIVILEGED 进面板，CONFIRMED/RESTRICTED 在面板前
  `tier-deny`。`model_install`/`model_remove` 不可 `s`。
- 审计：允许一次 `result=CONFIRM=yes`/`confirm=desktop`；人拒绝/超时/EOF/
  坏帧 `result=CONFIRM=no`/`confirm=desktop-refused`；会话放行命中
  `result=ALLOW`/`confirm=session`；TUI 缺省仍 `confirm=tui`。`args=` 继续
  用 `w2_audit_digest`（≤240B），`danger=-`、`lease=-`。
- 确认窗口缺省 100s（`OCC_DESKTOP_CONFIRM_TIMEOUT_MS` 仅测试钩子，
  desktopd 不传给产品子进程）；超时/EOF/非 A/id 不符=拒。
  `OCC_DESKTOP_SES_ALLOW` 把上一 turn 人工 `s` 的归一理由键带入新进程
  （≤8 个，每个 `[A-Za-z0-9_-]{1,47}`），随进程退出即失。
- 桌面端点：`GET/POST /api/chat/confirm`（pending 查询与 y/n/s 回执；
  turn token 防串轮）；`POST /api/model/config` 以 `occ --desktop-model`
  的既有 SEQPACKET 协议 TEST→APPLY，写 `$HOME/.aikernel/model.toml`
  （0600）并落 `tool=model_configure` 审计（`args` 只含 model/url/
  protocol，无 key）；key 不进浏览器存储、desktopd 日志或响应。
- 静态壳（`AIK_DESKTOP_SEAT=none`）对 `/api/chat`、`/api/chat/confirm`、
  `/api/model/config` 均返回 503 `no seat session`，不 spawn occ。

### 8.5a 用户三档、M/S/N 权限帧与 confirm=full/auto（LD-01；R05-3 指定的 §8.5 缺项补齐，2026-12-13）

12-09 拍板（权限三档为只读、自动审批〔新装默认〕、完全访问，系统策略是上限；`/permission` 查看与设置；桌面与文字端共用 M/S/N 三帧；自动审批档普通写入自动并留审计，高风险每类每次会话问一次；完全访问每次放行留审计），实装为 `73a99a7`。R05 评审指出的 §8.5 缺项逐项落点如下（R07-8 状态标法）：

- **用户三档（已实装，`73a99a7`）**：`OCC_USER_TIER_{FULL,AUTO,…}` 三档，token 与解析在 occ（`occ_user_tier_token`/`occ_user_tier_parse`）；系统策略仍是上限，档位落盘 `permission_mode`（§6 表 /permission 行）。
- **M/S/N 帧（已实装，`73a99a7`）**：`user/shared/include/desktop/occ_chat.h` 的 `AIK_CHAT_MODE='M'`、`AIK_CHAT_SET_TIER='S'`、`AIK_CHAT_SET_PLAN='N'`（该头 :50–52）。握手时序：occ 先发一条 M（能力证明+初始态）→ 读 setup 帧 S（设档，校验+落盘+审计，同档空操作）与 N（设本 turn 的 plan，不落盘）→ P 捕获提示词；S/N 各回一条如实 M。M 载荷 3 段 TAB `tier	plan	ceiling`（ceiling=policy 派生上限，供桌面 UI 灰显）。未知 opcode=协议错；S/N 值非法宽容忽略并回当前态 M（occ.c 的 `desktop_mode_frame`/`desktop_setup_frames`）。
- **`OCC_DESKTOP_PERMS` 总闸（已实装）**：只有新桌面置 `OCC_DESKTOP_PERMS=1`；未设时零新帧（opt-in 语义同 B7-4a 的 D/G），仅在 confirm 模式下有意义（occ.c `desktop_perms_enabled`）。
- **W2 门含三档（已实装）**：完全访问档 W2 全自动放行且审计 `confirm=full`（不是 root、照旧进沙箱、每次放行都留审计）；自动审批档按白名单 `w2_auto_key` 放行、审计 `confirm=auto`（occ_tools/tools.c 的 `w2_gate_decide`）；交互面 auto/full 档的 W1 自动放行同口径留一行 `result=ALLOW confirm=auto|full`。高风险（如 `model_install`/`model_remove`）每类每次会话问一次的会话放行表对这两件不开放：`ses_allowable=0`，桌面 `s` 应答按拒绝处理（occ.c 确认应答的 `s` 分支 + `occ_w2_ses_allow_add_if_allowed`）。
- **`/permission`（已实装，`73a99a7`）**：见 §6 表。
- **写域与两棵硬拒树**：见 §8.8（sec1）。

### 8.6 task 开放与子代理隔离（B5.3，2026-12-01）

`OCC_ORCH_TOOLS` 自 B5.3 起**缺省开**（显式 `=0` 关，`=1` 兼容）；控制台/
TUI/`-p` 是同一个大脑，默认可用 `task`。桌面 `--desktop-chat` 的子进程由
`dtchat` 显式置 `OCC_ORCH_TOOLS=0`（工具表不出现桌面执行不了的 task）。

- 子代理隔离：子进程 env 只继承白名单（HOME/USER/LOGNAME/SHELL/PATH/TERM/
  LANG/LC_ALL/LC_CTYPE/LC_NUMERIC/TZ/TMPDIR/OCC_MODEL_TOML/
  OCC_PROVIDER_TOML），另注入 `OCC_DB`、`OCC_TASK_ID`、`OCC_TASK_FILESET`、
  `OCC_TASK_RESULT_FILE`、`OCC_CHILD_MODE=1`、`OCC_ORCH_DEPTH=<父+1>`、
  `OCC_READ_TOOLS=1`、`OCC_RECALL_TOOL=1`（plan 时加 `OCC_PLAN_MODE=1`）。
  其余 environ 全剔（含 `OCC_ORCH_TOOLS`/`OCC_DESKTOP_*`/`*_API_KEY`）。
- 深度闸：只有 `OCC_ORCH_DEPTH=0` 的父代理可 spawn；子代理再派发返回
  `OCC_ORCH_EDEPTH`（审计 `reason=depth`）。fork 后 execve 前
  `PR_SET_PDEATHSIG(SIGKILL)` + `getppid` 竞态复查（父死子死，不留孤儿）。
- 子代理工具表：read/glob/grep/recall + 15 件读工具 + write/edit/rm/mv/mkdir
  （fileset 强制）；**无** bash/task/netcfg/model 四件/netlink_sense；
  请求这些名字=「未知工具 (child)」，系统提示不注入编排段。
- 审计：spawn/return 各一行 `ai_policy_audit_ex`（`tool=task|task-return`、
  `danger=W1`、`confirm=orch`；args 只含 action/id/session/fileset 件数/
  prompt_len/status/exit/reason，≤240B，不含 prompt 正文）。
- plan v2：`occ_tool_plan_allows` 为唯一白名单判定（有效风险 R 才放行：
  read/glob/grep/recall/15 件 read/netcfg show/netlink_sense）；bash 全拒
  （含 `/~`）；未知 fail-closed。`occ_w2_classify(task)=W1`，桌面 W1
  确认门改用 `occ_tool_effective_risk`（不再有 classify/effective 分叉）。

浏览器侧身份：127.0.0.1 + 每席位 token（`$HOME/.aikernel/desktop/{token,url}`
均 0600；`?token=` 换 `HttpOnly; SameSite=Strict` Cookie），并校验 Host/Origin。
系统 `aik-desktop.service` 保留但桌面版不 enable；手工启用时是静态壳，
`/api/chat` 返回 503 `no seat session`，不 spawn occ。

### 8.7 通用工具进度帧 D/G（B7-4a，2026-12-01）

`--desktop-chat` 在确认帧模式（`OCC_DESKTOP_CONFIRM=1`）下另有**纯增量、
默认关闭**的工具进度通道。只有同时满足 `OCC_DESKTOP_EVENTS=1`（显式
opt-in）才可能写出 D/G 字节；plain 模式、未设开关、旧客户端一律零 D/G，
`T`/`R`/`C` 的顺序、内容、确认门序与退出码均不变。

- `D`（tool descriptor）：payload 为 5 段 TAB `id state kind title detail`。
  `state ∈ running|done|failed`，`kind=tool`，`title` 只放工具名（≤64B），
  `detail` 只放结果摘要（4a 恒空，≤240B），总长 ≤1024B。
- `G`（progress）：payload 为 5 段 TAB `id current total unit note`。
  `current/total` 为十进制，`total=0` 表示未知；`unit ∈ items|bytes|percent`；
  `note` 只放 rc/结果摘要（≤240B，4a 形如 `rc=0`），总长 ≤512B。
- 发送量：`OCC_RP_TOOL_START` → 一条 D（state=running）；`OCC_RP_TOOL_END`
  → 一条 G（current=1 total=1 unit=items note=rc=<n>）。每个工具恰两条，
  **不逐 token**，因此 4a 不做限频/合帧；同一 id 的 G 只会在收尾出现一次。
  `id` 是本轮进程内的工具调用序号（1..999999，从 1 递增），D/G 成对。
- 字段净化：TAB/CR/LF 与其它 C0/DEL 一律替换为空格；超长按 UTF-8 字符
  边界截断；坏/半截多字节序列止于该处。工具参数全文、prompt 正文与工具
  结果正文绝不进入 D/G。发送失败只停发后续事件，不改变主帧、会话与审计。
- 接收（桌面服务）：D/G 按 5 段/枚举/长度严格校验，坏帧、多余段、非
  UTF-8、控制字符、孤儿 G（无同 id 的 D）与超过帧上限均按现有协议错处理
  （`OCC 输出帧协议错误` 502，不静默）。同一 `id` 的 D/G 合并为一条事件
  （running→done/failed：G 无 state 字段，`note=rc=0` 判 done，其余 rc
  判 failed）；每会话保留最近 8 条。
- 对外呈现：`GET /api/chat/confirm` 在存在事件时追加
  `events:[{id,state,kind,title,detail,current,total,unit,note}]`；没有事件
  时该字段不出现，旧响应逐字节不变。事件在 turn 结束后保留到同一会话下
  一轮开始，供客户端在回复后再取一次终态。Web 端只渲染一行工具名 + 状态 +
  rc 摘要，不新增大面板。

### 8.8 宿主写类工具的写域守卫（sec1，2026-12-11）

`write`/`edit`/`rm`/`mv`/`mkdir` 五件宿主写类工具共用 `occ_write_target_ok`
（`user/ai-runtime/occ/occ_tools/tools.c`）。允许域不变：工作目录子树 ∪
`/tmp` ∪ `/var/ai` ∪ `$HOME` 子树；域外的写照旧走 W2 门，过了门由
`write_guard` 的豁免放行。两棵子树例外，**守卫首步硬拒，任何系统档位、
用户档位、确认、`--allow-w2` 与会话放行表都不豁免**（豁免条件里同一判定
复拒）：

- `~/.occ`（原有）：会话库与快照区。
- `<HOME>/.aikernel`（本节新增）：本人的审计记录（`audit.log`）、模型
  密钥（`model.toml`、`provider.toml`）、桌面席位令牌（`desktop/token`、
  `desktop/url`）以及会话、澄清件、追踪、`work/` 等全部落在其下。只认
  这一个名字，`~/.aikernel-old`、`~/.aikernel2` 一类邻名照旧放行；
  `/root/.aikernel` 不看 `HOME`（`HOME` 为空、非绝对或指向别处时照拒）。

判定路径：先按字面规范化（折掉 `//`、`/./`、`..`）后的路径比——目标尚不
存在时 `realpath` 必然失败，不能因此放行；再按规范路径比——符号链接指
进树里的照样拒；末分量是悬空链接的跟到目标再判（`write` 顺着它会把新
文件建到链接目标处）。`~/.aikernel` 自身是符号链接时，链接目标那棵树
同样受保护。检查与使用之间的时间窗（先判后写）不在本节范围。

各入口的表现（门链未改）：`write`/`edit` 直接被守卫拒，回
`ERROR: DENIED: 目标在受保护目录 ~/.aikernel 内……`，只含路径、不含文件
内容；`rm`/`mv`/`mkdir` 的分类因守卫变 W2（「出域」），特权档会先弹 W2
确认、放行后再被守卫拒，受限档在 W2 门 `tier-deny`——与此前对 `~/.occ`
的做法一致。审计：守卫的拒绝不另落 `DENY` 行，过门那一行照旧
（`ALLOW`/`CONFIRM=yes`）；把拒绝提到 W2 门之前并给独立原因是另行安排的
事。`bash` 沙箱不在其列：非 root 的回退工作区 `~/.aikernel/work` 由
`occ_tools/sandbox.c` 自建，不经守卫。

### A-G G 路线只读原型（§1.1–§1.6，已实装的原型切片；2026-11-26）

以下六小节自原 §1 移入；传输与解码细节以本节实测为准，目标契约仍以 B 部分第 1 节为准。

### 1.1 G 路线只读联调子集（11-26）

`user/ai-runtime/observation` 是首个 C 文字外壳。它显式连接 L1 夹具的绝对 Unix socket 路径，校验内核报告的对端 UID，使用三步请求 `hello` → `session.open(mode=watch)` → `subscribe`。只发送这三种方法。握手需要 v0、`sessions`、`turn-stream` 和协商的 64 KiB 上限。按订阅号、会话号和递增序号筛选事件，流断口提示重新打开。事件与会话标题经过终端文案过滤；确认全文和思维事件不显示。

```sh
build_dir=$(mktemp -d)
make -C user/ai-runtime/observation BUILD_DIR="$build_dir" test
```

该目标在外部构建目录产出试验件，只连测试进程创建的 socket。L1 夹具负责会话快照与事件，测试中使用临时 HOME。真实 `occd`、历史重连、访问名单、受信任交互端归 DSK-02/03。G 原型接入 Store DOM 的独立严格对象入口，供 DSK-03 复用。DSK-08 仍需真实服务和目标席位验证。

### 1.2 严格对象解码

接收层先用协商的字节上限取完整帧，再传给 aik_json_parse_strict_object。该入口与 Store 兼容入口共用 DOM 解析逻辑。它拒绝非法 UTF-8 标量（包括孤立代理）、字符串 NUL、重复解码键、非对象根、超过 32 层的容器和无法用有限值表示的数字。整数 ID 和事件序号仍按协议字段类型验收。重复键检查保持对象原有插入顺序。同一线程仅在解码期间使用 C.UTF-8 locale。

Store 原有 aik_json_parse 继续用于既有快照、WAL 和持久数据，保留历史兼容语义。服务的请求、结果和事件信封以及必填字段校验另由 DSK-03 负责。开发夹具覆盖对象解码、套接字分片、CRLF 和协商行上限。

### 1.3 G 路线真实会话库只读桥（11-26）

`aik-occ-watch` 由开发夹具交付已连接的 Unix stream socket（fd 0）和明确的同 UID 数据库绝对路径。桥接进程校验对端 UID，经 `occ_db_open_readonly` 打开已有 v4 库，复用 `occ_session_get`。旧库、缺库、链接及非本 UID 的文件当场拒绝。观察连接不建库、不迁移、不改变 journal mode，SQLite 正常使用 WAL 的锁和共享内存旁文件。测试用 occ 生产写接口新建隔离库并从另一个进程提交状态，记录真实读写交互。

G 客户端与桥共用有界 LF 读取器、严格对象解码及有界写出。桥接子集以 `watch-state` 协商，只支持 hello、session.open(watch) 和 subscribe，不声明完整 `turn-stream`。session.open 返回现有会话 ID、标题与状态。订阅后以约 200 ms 间隔观察已提交的状态变化，用连接内递增序号发 `session.state`。连读之间的多次状态切换可能合并，数据不可读或消失时提示 `stream.gap`。该子集不提供轮内工具事件、重放、驱动、确认或写入。真实 `occd` 的席位监督器、完整对象形状和并发仍按 DSK-03 接续，协议草案表继续定义目标接口。

G 桥同时可选协商 `watch-tasks`。握手和打开 watch 会话后、subscribe 之前，可为同一会话请求一次 `task.list`。G 子集读取最近 1–50 条，顺序为更新时间倒序、相同更新时间按任务 ID，结果有 items、`next:null` 与 `truncated`。每项只投影 sid、task_id、title、state、可用的 child_sid 和 budget，不读取任务书原文或裁决原文。任务窗口外的数据仍通过完整 occd 的分页外观接续。

订阅后首次读取与初始快照对账。之后每次唤醒先比较此 SQLite 连接的 `data_version`，数据库无外部提交时跳过会话和任务查询。版本改变时比较窗口内任务元数据，新增或变化发送 `task.changed`，并与 `session.state` 共用连接内递增序号。离开最近窗口本身没有删除含义。此方式展示已提交状态，可能合并两次采样间的变化，完整审计事件保留到 DSK-03 连续事件实现。

开发测试由独立入口执行，G 桥和试验客户端均在外部构建目录生成。图形包、出厂默认与卸载守卫按 DSK-06/07 验收。

### 1.4 G 路线按用户启动与重新读取快照（11-26）

user/ai-runtime/observation/systemd 提供实验用用户 socket 单元。使用 Accept=yes，由该 UID 的用户管理器按连接启动 aik-occ-watch@ 实例。端点位于 %t/aikernel/occ-watch.sock，目录和 socket 分别为 0700、0600，连接上限 32。桥继续使用内核对端 UID 判断，并只读打开本用户指定的数据库。实例由 PartOf 跟随 socket 停止，端点随停止移除。

G 客户端可用 aik-desktop-preview session-id 从私有 XDG_RUNTIME_DIR 找端点，也接受显式路径。启用 --follow 时，已建立订阅的正常 EOF 后按 250 ms 到 2 s 退避等待重连，逐次重新握手、打开会话和读取当前任务快照。它只对端点暂不可用与正常 EOF 自动重连，协商或协议错误会报告并退出。连续事件、恢复游标与正式席位启动还需 DSK-03 完成。

独立 `test-systemd` 门用唯一命名、运行时临时链接的用户单元和隔离数据库。验收双客户端并行，停止时的进程与端点回收，以及停机期间修改状态后重新读取同一会话。默认构建和默认启动仍沿现行口径。

### 1.5 G 路线按会话续接任务活动（11-26）

B 原型可显式启用同用户纯文本对话。观察桥继续提供只读数据。图形端校验订阅回传的
源库身份后，由本席位启动独立的 `occ --desktop-chat` 子进程，选定会话和源库再次校验。
输入从私有文件描述符以 UTF-8 送入，长度上限 4096 字节。输出为有界文本块和重置事件，
收口由进程退出和原库回读两步确认。该入口沿用 occ 模型配置、上下文组装和消息事务。
同库同会话使用共同的轮次锁，其他会话仍可独立执行。纯文本入口关闭外部绑定及工具，
正式驱动、审批、轮次幂等和通用流事件继续按下文目标协议验收。

在同 UID 私有数据库桥上，图形端可选协商 `workspace-overview`。订阅后接收
`workspace.snapshot`，`body.sid` 为当前观察会话，`body.sessions` 首先包含当前会话，
随后是最近登记的会话，合计至多八个。会话只投影 `sid/title/status` 及近期至多五项任务的
`task_id/title/state`。会话窗口和任务窗口分别有 `truncated` / `tasks_truncated`。
源库提交改变投影时按同一序号流送新快照，连续变化可合并。当前会话的任务、历史与游标沿用原会话读面。

当双方在 `watch-tasks` 之外协商 `task-replay`，可读取已有 `occ_task_event` 的有序元数据。首次 session.open(watch) 记录该会话当前活动高水位，subscribe 响应包含 `task_db_id` 与 `task_event_cursor`。重连时，同一个客户端进程可让 subscribe 携带原 task_db_id 和 `after_task_event`。源库以设备号和 inode 标识，非零锚点必须仍存在并属于已打开的会话。库身份变动、锚点缺失或跨会话时返回 `E_EVENT_GAP`，客户端明确提示重新打开取快照。

桥从该会话按持久行号升序、每批至多 64 条补发 `task.activity`。事件只包含 sid、task_id、kind、created_ms 与 task_event_cursor，原始任务结果、裁决和其它 payload 留在核心库。连接内 seq 依然重新起算。G 客户端按已消费的持久游标去重，重新取会话和任务快照与补发活动可以并行。该游标只保留在本次前端进程，覆盖同源数据库中的任务活动续接。原地覆盖数据库的备份恢复由用户重新打开新快照。会话全文、模型输出、工具流和跨进程持久游标继续按完整 DSK-03 接入。

### 1.6 G 路线会话历史分页（11-26）

双方协商 `history-page` 后，客户端在已订阅的连接上发 `history.list`。原型历史请求号使用 `history-<递增整数>`，一次一个在途请求，回复与会话和任务事件共用连接。G 客户端加 `--history` 打开最近一页，按 `p`、回车取更早一页，按 `r`、回车重取首页。

原型 `limit` 为 1–16，缺省 16。页内按插入序升序返回，`snapshot_head` 为十进制字符串。会话与过滤范围随游标固定。`next` 是仅供当前连接消费的临时令牌，继续翻页时更新，同一连接内的状态事件仍正常送达。锚点或撤销阶段失效返回 `E_CURSOR_STALE`，可在同一连接重开首页。源库文件被更换时返回 `E_EVENT_GAP` 并结束连接。

原型每条返回第一段用户或助手正文，最多 512 UTF-8 字节，使用 `text_truncated` 标记单条摘要，顶层 `truncated` 表示本页有摘要。是否还有更早历史看 `next`。内部推理、工具参数、工具结果和原始 JSON 留在核心。已撤内容默认隐藏。协议本体的完整消息分片、正式认证席位、轮次事件和图形界面分别按对应任务验收。

## B 提案（未实装）

> 实装次序与验收钩子见各节内的 DSK 编号；`hello` 握手与一行一事件的传输已由 A-G 的原型走通，正式 occd 服务未实现。

## 1. 传输（提案，目标契约；原型切片见 A-G）

使用 Linux `AF_UNIX/SOCK_STREAM`，一行一条 UTF-8 JSON 对象，以 LF 结束。收取端可接受 LF 前一个 CR；拒绝 BOM、非法 UTF-8、字符串内的 NUL、重复键、超过 32 层的嵌套和非完整对象。进程输出和 JSON 线路独立，字符串中的换行必须转义。每行上限 1 MiB，按 LF 前的字节数计，客户端可以协商更小值，最低 64 KiB。读取半包保留到下一次读取，EOF 有半行则丢弃。越界关闭该连接，发送端不可假定请求已失败。

服务地址为 `/run/aikernel/occ/<uid>/occd.sock`。可信启动器按系统 UID 创建目录，目录 0700、套接字 0600；服务运行的 OS UID 与路径 UID 和对端 UID 必须一致（包括 root 服务只接 UID 0）。父目录归系统控制，启动时拒绝符号链接及不符属主的路径；服务以套接字锁或监督器保证每 UID 一个实例。两端验证 UID，客户端验证服务端点归属，服务对每连接用 `SO_PEERCRED` 取得 UID/PID。连接入队、读写缓冲、并发请求及空闲时间皆设定上限。实现默认 32 连接、每连接 16 个在途请求、输出队列 4 MiB，握手 10 s，监视空闲连接可保持。

| 报文 | 固定字段 |
|---|---|
| 请求 | `{id,method,params}`，id 是 1–64 字节 ASCII 关联号，连接内不得重用。params 是对象 |
| 成功 | `{id,result}`，result 是对象 |
| 失败 | `{id,error:{code,message,details,retryable}}`；message 随语言档，程序按 code 处理 |
| 推送 | `{event,sub,seq,body}`；订阅号 sub；seq 为会话域或连接域的十进制字符串，由服务递增并保留高水位 |

第一个请求必须是 `hello`。服务从交集选最高支持版本，返回能力交集、连接标识和基础档。能力列举 `sessions`、`turn-stream`、`history-page`、`confirm-ui`、`tasks`、`recover`、`canvas-actions`、`clip-read`，按方法表可缺；依赖能力的方法无可用能力时返回 `E_UNSUPPORTED`。握手返回的 `role` 只读，由服务导出。请求参数未知字段返回 `E_BAD_PARAMS`；客户端忽略未知响应字段及未订阅的新事件，不能忽略自己依赖的新语义。v0→v1 增加方法、可选字段与协商能力，字段含义、默认权限、事件排序和错误码保持；不兼容语义另起协议主版本，旧行为随原版本保留。

## 2. 身份、登录门与交互权限（提案；登录链现役事实钉在本节首段）

现役脚本在启动 occ 之前按 `console-gate.last` 选用户并降权，登录门成功后记录输入名，策略初始化读进程 UID。对照 `user/console/session/aik-console:93,129–156`、`user/ai-runtime/occ/occ_tui/tui_gate.c:1199–1205`、`user/ai-runtime/occ/occ.c:4699–4707`；以任务书 CON-11 跟踪现役差异。

**v0 的登录发生在创建连接之前。** TTY/席位监督器向既有或后续代验组件认证，取得账户 UID/GID，校验账户仍有效，以目标身份启动前端并连接同 UID 服务。上次账号只作本席位的提示值。任何用户名变化均回到监督器完成验证及凭据切换，释放旧驱动权、销毁旧连接与短期权限后才开启新会话。用户名、档位、`interactive` 和目标 UID 均不可由请求指定。服务状态、审计 actor 和会话存储与验证成功的实际 UID 一致。TTY 与串口各自维护选中账号及登录生命周期。底层登录凭据留在可信输入面，任何登录消息不得携带密码。

| 身份 | 用法与危险操作 |
|---|---|
| root | 用 UID 0 自己的会话。可信交互端可以处理二次确认；仍受沙箱、工具级规则、审计及实际执行约束 |
| admin | 由现役 UID/组规则得到基础档；未提权时 W2 直接拒绝；读取、会话及工具受自身权限和沙箱可用性约束 |
| 普通用户 | 自有会话和现役受限档允许的操作；沙箱不可用时明确拒绝相关工具，保持实际执行主体 |
| 无头调用方 | OS UID 仍来自对端，只在该 UID 范围内读写或发轮；无交互准许权。来自 HTTP 的会话按已验证主体分区；无法绑定 OS 主体时使用独立受限服务账户 |
| 桌面二 | 用户级画布连接仅拥有其组件的显式授权范围，允许请求提案及读取已授权事件；展示面与可信确认连接由监督器分开 |

基础策略使用 `ai_policy_mode_for_uid`（`user/ai-runtime/policy/ai_user_policy.c:462–487`）；裁决审计参照 `user/ai-runtime/occ/occ_tools/tools.c:3851–3909`。`/su` 只从可信本地交互端开启，当前门的验密交由监督器，成功后签发绑定 UID、连接、席位、有效期的短期策略授予，由服务记录并消耗；不改变会话属主、OS 身份或已有文件权限。注销、断线、超时、`/su 0` 立即收回。启用跨进程授予之前须验证 CON-02/03 的代验边界，否则返回 `E_UNSUPPORTED`。

交互端由可信席位监督器在启动已核定客户端时登记，登记凭据绑定连接与内核确认的进程身份，失效时间随席位。常规套接字上的 `hello`、UID 0 或声明有界面都无法获得交互权。服务端另核对验证过的交互端与待确认操作的会话、来源、席位及确认代次，不支持从 HTTP 或画布注册席位。DSK-03 验证登记交接边界前，跨进程确认入口保持关闭。

## 3. 数据与消息全表（提案；「来源」列的已有锚点为部分实装的事实钉）

下表每项的“已有”表示有对应语义，报文编码由 DSK-03 统一补。引用简称 `occ.c` = `user/ai-runtime/occ/occ.c`，`session.h` = `user/ai-runtime/occ/occ_core/occ_session.h`，`loop.h` = `user/ai-runtime/occ/occ_core/occ_loop.h`，`tui_view.c` = `user/ai-runtime/occ/occ_tui/tui_view.c`。各结构只通过已认证连接在许可范围内可见。

- `Session` = `{sid,kind,status,title,model_id,created_ms,updated_ms,cwd,tokens_total,tokens_est,rev}`；kind 为 main/child，status 为 active/running/error/interrupted/archived。旧会话 ID 保留，rev 供并发比较，按提交单调递增。
- `Message` = `{mid,sid,role,parts,created_ms,reverted,finish?,usage?,content_ref?}`。角色 user/assistant/tool/system；parts 类型 text/reasoning/toolCall/toolResult，分别用 `text`、`text`、`{call_id,tool,args}`、`{call_id,text,rc}`。限制后可返回观测数据引用。应答引用按 UID/会话/用途校验，从左到右累积序号读取；前端遇未知 part 保留位置。会话和消息域的既有持久字段见 `session.h:74–135`，稳定外部游标和修订号由 DSK-03 补。
- `Usage` = `{input,output,cache_read,cache_write,total,estimated}`，total=input+output，整数计数用十进制字符串，未报值为 null。计量保持 provider 原口径，context 指标单列，避免重复加缓存。对应 `user/ai-runtime/occ/occ_core/occ_tokens.h:18–36`。
- `Model` = `{id,label,provider,kind,available,context_limit}`，provider/kind 只标识可展示元数据，密钥不出线路。上下文、任务、工具、诊断对象中遇独立长文本使用 `content_ref`，每次分片请求仍校验同一授权。
- 带 rev 的变更必须给 `if_rev`；驱动方法除另列外须持有本连接的会话驱动权。列表统一 `{items,next}`，next 是不透明游标，可为 null。ID 由服务器分配，`op_id` 是每 UID、每动作域的客户端幂等标识，重发同一参数返回原结果，参数变更返回 `E_OP_CONFLICT`。

| 请求 | params | result | 来源 |
|---|---|---|---|
| `hello` | `{versions,caps,lang,max_line?}`，lang=zh/en | `{version,caps,max_line,connection,uid,role,base_tier,boot_id}` | 需 DSK-03 补 |
| `session.create` | `{title?,model_id?,cwd?,op_id}` | `{session,driver}` | 已有：`occ.c:3175–3196` 换空窗、`loop.h:137–146` 建库；显式空会话需 DSK-03 补 |
| `session.list` | `{kind?,status?,cursor?,limit?}` | `{items:Session[],next}` | 已有：`occ.c:2402–2473` |
| `session.open` | `{sid,mode}`，mode=watch/drive | `{session,driver,head_mid}` | 已有：`occ.c:3571–3699` 打开会话；归属锁需 DSK-03 补 |
| `session.release` | `{sid}` | `{released}` | 需 DSK-03 补 |
| `session.rename` | `{sid,title,if_rev,op_id}` | `{session}` | 已有：`occ.c:3451–3453`；空标题走现有 AI 标题入口；见 `occ.c:2782–2825` 与覆盖层处理 |
| `session.archive` | `{sid,if_rev,op_id}` | `{session}` | 已有：`occ.c:3197–3256` |
| `session.delete` | `{sid,if_rev,op_id}` | `{sid,op}`，服务先发确认 | 已有：`occ.c:3257–3322` |
| `history.list` | `{sid,before?,limit?,include_reverted?}` | `{items:Message[],next,snapshot_head,truncated}` | 已有：`occ.c:851–946`；稳定锚点需 DSK-03 补 |
| `subscribe` / `unsubscribe` | `{sid?,after_seq?,boot_id?}` / `{sub}` | `{sub,boot_id,seq,snapshot_head}` / `{closed}` | 需 DSK-03 补 |
| `turn.submit` | `{sid,text,op_id,if_rev}` | `{turn_id,user_mid,rev}` | 已有：`occ.c:1186–1223`；轮号、幂等与跨进程持久需要 DSK-03 补 |
| `turn.interrupt` | `{sid,turn_id}` | `{pending,state}` | 已有：`occ.c:1224–1244` |
| `turn.recover` | `{sid,if_rev,op_id}` | `{turn_id,rev}` | 已有：`session.h:41–47`、`loop.h:97–105`；以明确请求接续 |
| `confirm.reply` | `{confirm_id,preview_digest,decision}`，allow/deny/session | `{confirm_id,state}` | 已有：`occ.c:1023–1075` 等应答；全文、绑定与跨进程回包需 DSK-03 补 |
| `content.read` | `{ref,offset,limit}` | `{text,next_offset,bytes,digest}` | 需 DSK-03 补 |
| `model.list` | `{kind?,cursor?,limit?}` | `{items:Model[],next,active_id}` | 已有：`occ.c:2240–2398` |
| `model.select` | `{sid?,id,if_rev?,op_id}` | `{model,rev}` | 已有：`occ.c:3571–3699` 模型选择覆盖层 |
| `status.get` | `{sid?}` | `{session?,model?,context:{used,limit,estimated},tier,capabilities,kernel?}` | 已有：`occ.c:3411–3447` |
| `prefs.lang.get` / `prefs.lang.set` | `{}` / `{lang}` | `{lang}` | 已有：`occ.c:3333–3349`；每连接立即生效，设置保存为用户 UI 缺省供新连接读 |
| `tools.list` | `{sid?,cursor?,limit?}` | `{items:[{name,desc,policy,registered,available}],next}` | 已有：`occ.c:2563–2582` 目录显示；运行可用性由 DSK-03 补 |
| `sandbox.status` | `{sid?}` | `{available,reason?,rw_path_supported,scope}` | 已有：`occ.c:2760–2779` |
| `trace.list` / `lease.list` | 各 `{sid?,cursor?,limit?}` | 分别 `{items:[{trace_id,call_id?,tool,state,created_ms,args_summary?,content_ref?}],next}`、`{tier,items:[{kind,state,scope,mission?,expires_ms?}],next}` | 已有：`occ.c:2585–2639`，只读列表与详情 |
| `task.list` / `task.get` | `{sid,cursor?,limit?}` / `{sid,task_id}` | `{items:[{task_id,state,title,child_sid?,budget?}],next}` / `{task,details}` | 已有：`occ.c:1428–1458,2478–2537` |
| `session.compact` | `{sid,if_rev,op_id}` | `{old_sid,new_sid,op}` | 已有：`occ.c:3462–3528` |
| `session.undo` / `session.redo` | `{sid,if_rev,op_id}` | `{session,changes:[{kind,path,status}],partial}` | 已有：`occ.c:3556–3565`；按既有快照合同与权限复核 |
| `identity.elevate.begin` / `identity.elevate.drop` | `{sid?}` / `{}` | `{challenge_id}` / `{tier}` | 已有：`occ.c:3350–3410,3810–3887`；代验及绑定需 DSK-03 补 |
| `setup.status` / `setup.begin` | `{}` / `{model_id}` | `{model_configured,missing_fields,probe_state}` / `{setup_id,required_fields}` | 已有：`occ.c:1641–1655,2134,3645–3654`；只有可信端可发起 begin，密钥由独立可信配置入口处理，结果发事件 |
| `action.propose` | `{sid,canvas_id,action_id,target,args,op_id}` | `{op,confirm_id}` | 需 DSK-03 补；后续画布能力，见画布协议，拒绝任意未登记目标 |

`model.select` 无 sid 只设用户默认，有 sid 只改目标会话且需空闲；`session.create` 的 cwd 只接受服务按 UID 校验已存在的工作树。每轮 `turn.submit` 沿用会话已登记的 cwd。列表 limit 默认 50、最大 200。驱动者获得的 `driver` 是状态提示，不是可转赠令牌。会话侧栏的显示策略由服务按身份返回，日志和观察接口不得为诊断旁路带出会话标题。

| 事件 | body | 何时发送 / 来源 |
|---|---|---|
| `session.state` | `{sid,rev,status,driver,reason}` | 建立、变更、锁移交或释放；已有：`session.h:74–105`，锁与推送需 DSK-03 补 |
| `history.changed` | `{sid,rev,head_mid,reason}` | 可见历史发生变化，undo/redo 或归档均通知；已有：`session.h:41–57`，事件需 DSK-03 补 |
| `turn.started` | `{sid,turn_id,user_mid,model_id,attempt}` | 用户消息落库后且首次增量前；需 DSK-03 补 |
| `text.delta` / `reasoning.delta` | `{sid,turn_id,attempt,text}` | 同一尝试内按生成顺序追加；已有：`loop.h:66–68,80–85` |
| `turn.reset` | `{sid,turn_id,attempt,next_attempt,reason}` | 旧尝试增量作废，已登记工具结果不回滚；已有：`loop.h:75–77` |
| `tool.started` | `{sid,turn_id,call_id,tool,args_summary}` | 执行判定前；已有：`loop.h:69–70`，调用号与跨度需 DSK-03 补 |
| `tool.finished` | `{sid,turn_id,call_id,status,rc,exit_code?,elapsed_ms,result_preview?,content_ref?}` | 每个 started 配一个，status=done/failed/denied/skipped；rc 是工具返回码，子命令码单列；已有：`loop.h:71–72,85–87`，耗时等需 DSK-03 补 |
| `notice` | `{sid?,turn_id?,code,level,text}` | 重试、重放、落库提示，文本按语言档；已有：`loop.h:73–77` |
| `confirm.requested` | `{sid,turn_id?,call_id?,op?,confirm_id,kind,preview,preview_digest,deadline_ms,choices}` | 只向指定确认端，完整预览前置；已有：`occ.c:1023–1045`，全文及路由需 DSK-03 补 |
| `confirm.closed` | `{confirm_id,state,reason}` | 答复、断线、超时、打断或预览失效；已有：`occ.c:1064–1075`，结构化状态需 DSK-03 补 |
| `turn.usage` | `{sid,turn_id,usage,context?}` | 轮收口前一次，缺失给 null；已有：`loop.h:116–132`，每轮跨模型片段累计口径与协议事件需 DSK-03 补 |
| `turn.finished` | `{sid,turn_id,state,reason,provider_finish?,assistant_mid?,rev,error?}` | 一次终态；已有：`loop.h:116–145`，协议映射需 DSK-03 补 |
| `task.changed` | `{sid,task_id,state,child_sid?,budget?}` | 新任务、态变更、预算变化；已有：`occ.c:2478–2558` 轮询视图，推送需 DSK-03 补 |
| `model.changed` / `identity.changed` / `setup.changed` | 分别 `{sid?,model,context_limit}`、`{tier,expires_ms?,reason}`、`{model_configured,probe_state}` | 相应状态提交时；已有：`occ.c:3339–3410,3780–3896,4104–4142`，事件需 DSK-03 补 |
| `action.finished` | `{op,state,error?,changed_fields}` | 画布动作确认执行、拒绝或执行失败后；需 DSK-03 补 |
| `stream.gap` | `{sid?,after_seq,head_seq,boot_id,reason}` | 历史有间隙时要求重对账；需 DSK-03 补 |

## 4. 驱动权、分页和轮次状态（提案）

同一服务给同 UID 的多个连接服务，只读 watch 无需驱动权。同一会话一个 drive，在 `session.open(mode=drive)` 时原子取得；冲突回 `E_SESSION_BUSY`，用户可改 watch。释放或进程离开后，先对进行中的轮请求中断，在安全点结束、确认收口和持久状态写定后再释放。运行中的轮没有强行换端。命令与变更在每会话串行，多个会话可分别运行；容量上限返回 `E_LIMIT`。DSK-02/03 把 PID 全局中断标记、W2 当前档位、选中模型和压缩上下文改为轮或会话上下文，验证 A 轮打断对 B 轮无影响。遗留进程独占模式只能在相应数据库完全切换之前运行，迁移后旧客户端通过服务，避免双写。

取历史首屏时，以当前最大持久消息插入序为 `snapshot_head` 固定边界，`before` 为该快照中“下一页早于第一条”的不透明游标。按消息插入序稳定升序返回，每页取紧邻游标的前 N 条。快照内后到消息不翻入旧页，用事件或新首屏获得。会话删除、撤销等造成旧游标无效，返回 `E_CURSOR_STALE` 并重开。首次订阅回包带采样高水位，之后只发其后的事件。连接中断后在同服务代次可用 `after_seq` 补有限的授权事件；服务重启、超环或溢出时重取历史，对未持久化增量显示失去连续性并等待轮终态。确认内容及答复权不参与重放。

正常轮顺序为持久用户消息→`turn.started`→增量、重试与成对工具事件→`turn.usage`→持久终态→`turn.finished`。单轮工具事件严格按调用号配对，允许并行子调用交错，并按会话 seq 合流；`confirm.requested` 必在相关工具完成之前；新尝试有独立 attempt，收到 reset 后丢弃旧尝试的未收口文本。订阅注册响应先于其任何事件。请求响应只确认接收成功，最终效果以终态为准。状态 reason 定义为 `stop/length/step_cap/interrupted/provider_error/storage_error/permission_denied/config_error`；provider 自有结束字面值单列。中断态保留已写入进展，未执行工具闭合为 skipped，已发生外部副作用按实记录。错误或断电后恢复先对账，操作效果不明时显示 `E_OUTCOME_UNKNOWN`，经人工确认后才重试，不主动重放有副作用工具。

## 5. 确认和审计（提案；桌面确认的已实装口径见 §8.5/§8.5a）

后端按权限、档位和工具规则产生确认。服务冻结完整命令、diff 或变更清单，保存摘要与执行输入的绑定。预览 `{format,text?,ref?,bytes,digest}` 使用内联或受控分页，读取者限本次选定的交互连接；显示至完整确认后可答复。超过行上限按 UTF-8 边界分片，无法完整交付或目标变化即撤销。要执行的精确输入与批准的摘要应复核一致。无确认端、超时（缺省 5 min，单调计时）、断线、中断都在执行前拒绝，发关闭事件并记审计。每次答复原子消费确认请求，重复答复得 `E_CONFIRM_STALE`。用户明确选择 `session` 仅给服务标明可记忆的工具和同一 UID/会话的策略范围，受现行 allow/ask/deny 与档位复核；保留现役会话同类记忆放行（`occ.c:3578–3590`），按服务决策的工具范围键和策略代次限定。画布显式确认动作维持逐次审阅。交互通道密码输入与预览保留采用不同路径，审计只存身份、范围、动作摘要、裁决及结果。协议不声称内核链账本当前已通，映射由 AIF-05 后续验收。

## 7. 错误码全表（提案；§8.3 为已实装的 15 件读工具错误码）

| code | 返回条件 | 客户端处理 |
|---|---|---|
| `E_BAD_FRAME` | 非法编码、JSON、重复字段、半行 | 关闭重接 |
| `E_FRAME_LIMIT` | 超行长或嵌套 | 缩小请求或按分片接口读取 |
| `E_HELLO_REQUIRED` | 首包不是 hello 或握手尚未结束 | 重连握手 |
| `E_VERSION` | 无共同版本 | 显示双方支持范围后停止 |
| `E_UNSUPPORTED` | 方法未知、能力未协商或功能未启用 | 隐藏对应入口 |
| `E_BAD_PARAMS` | 缺字段、值域、类型或枚举错误 | 按 details 修正 |
| `E_AUTH` | 对端凭据或席位校验失败 | 回到可信登录，连接关闭 |
| `E_DENIED` | 无相应身份或策略拒绝 | 显示拒绝，保持状态 |
| `E_NOT_FOUND` | 对象不存在或对该 UID 不可见 | 刷新列表 |
| `E_LIMIT` | 并发、容量或速率上限 | 按 details.retry_after_ms 退避 |
| `E_SESSION_BUSY` | 已被其他连接驱动 | watch 或等待释放 |
| `E_DRIVE_REQUIRED` | 修改时未持锁 | 先尝试 drive |
| `E_TURN_RUNNING` | 命令需空闲轮 | 等轮结束或中断 |
| `E_STALE_REV` | 状态修订已变 | 重取、重审后提交 |
| `E_CURSOR_STALE` | 分页游标失效 | 重开历史首屏 |
| `E_EVENT_GAP` | 无法从指定序号恢复 | 同 stream.gap，重对账 |
| `E_OP_CONFLICT` | 幂等标识与不同请求绑定 | 显示冲突；只有明确新意图才换 ID |
| `E_CONFIRM_REQUIRED` | 当前端无法取得可信交互确认 | 旧请求未执行，经可信端重发意图 |
| `E_CONFIRM_STALE` | 超时、重复答复、主体不符或预览变化 | 关闭确认面，重新预览 |
| `E_STORAGE` | 读写或持久化失败 | 保留可见历史，等修复或查询终态 |
| `E_PROVIDER` | 模型不可用或流协议异常 | 展示可重试性，先查询轮态 |
| `E_SANDBOX` | 执行所需沙箱不可用 | 展示原因并终止具体动作 |
| `E_TIMEOUT` | 读服务或操作等待超限 | 查询状态后决定重试 |
| `E_OUTCOME_UNKNOWN` | 外部效果没有可靠提交记录 | 对账后由用户决定是否重做 |
| `E_INTERNAL` | 服务内部故障 | 记录关联号，查询终态；不自动重做写操作 |

## 未决问题（随 B 部分提案走）

- DSK-03 随 CON-02/03 设计可信监督器登记与代验接口，现场需核对 tty、SSH 与固定桌面的席位边界。
- 并发先验证控制器上下文隔离、快照与自动压缩，再定生产资源上限。服务内事件环长度与日志留存由台架数据决定。
- 现役模型向导的配置入口与语言状态迁移需要 DSK-02/03 巩固。DSK-08 先经只读原型验证握手、历史、状态与事件流。

### 统一设置的模型预览通道（11-27；已实装的通道契约，归属 B 区仅因正式席位验收未关）

`--model-setup` 调用配套 occ 的 `--desktop-model`。这是本地同 UID、继承式
SOCK_SEQPACKET 连接，与观察和聊天通道独立。固定请求和回执见
`user/ai-runtime/include/desktop/occ_setup.h`。状态只包含模型标识、协议和配置存在性。
配置草稿经 `TEST` 发送，密钥只留在填写期间和专用进程中。测试通过后载有测试状态
的同一进程才接受 `APPLY`。外部编辑文件后会使旧测试结果失效，直接断开则放弃此次测试。

应用走同一用户层的 TOML 槽位及默认选择器。保留系统层和其他用户槽位，环境显式覆盖为
只读状态。事务持有与文字版配置写入口共用的写锁，私有副本复读验证成功后原子发布。
正式席位认证、在线账号验收和完整模型注册服务继续按 DSK-03/09 推进。

## 实装清单（R07-8，2026-12-13 核）

| 日期 | 切片 | 提交/出处 |
|---|---|---|
| 2026-11-26 | G 路线只读原型（§1.1–§1.6） | 开发夹具交付（见各小节） |
| 2026-11-30 | B4 只读工具契约（§8–§8.4） | 2026-11-30 状态注记（文首原文保留） |
| 2026-12-01 | B5.1/B5.2 桌面确认帧（§8.5） | B5 批次 |
| 2026-12-01 | B5.3 task 缺省开与子代理隔离（§8.6） | `0afe308`（B5.3 A 路合并） |
| 2026-12-01 | B7-4a 工具进度帧 D/G（§8.7） | B7-4a 批次 |
| 2026-12-09 | LD-01 用户三档、M/S/N 帧、/permission（§8.5a） | `73a99a7`（occ+desktop permission tiers） |
| 2026-12-11 | sec1 写域守卫与两棵硬拒树（§8.8） | sec1 批次 |
