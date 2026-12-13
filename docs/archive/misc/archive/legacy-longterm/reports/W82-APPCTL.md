# W82-APPCTL — V4.4 控制面适配器（CLI + HTTP）实施报告

- 分支：`w82a-appctl`（从 `main` `0e3b2e1` 拉出；未动 main）
- 主机：L1 `⟨USER@HOST-1⟩`（未碰生产 VM `⟨ADDR-1⟩8）
- 日期：2026-11-01
- 结论：**完成**。新增 `appctl` 通道三件工具，`run_all` 55/55 ALL PASS，`audit --check` PASS；四条判据均真跑取证。

## 1. 工具面与前后口径

| 口径 | 前（W81 收口） | 后（W82a） |
|---|---|---|
| 主表工具 | 215 | **218**（+`app_ctl_probe` / `app_ctl_call` / `app_ctl_task`） |
| 通道 | 23 | **24**（+`appctl`） |
| 能力域 | 9 | 9（三件归 sysadmin/netsec/sandbox，未新增域） |
| SME seed | 232 | **235**（区头 9 + 单件 218 + 配方 8） |
| run_all | 54/54 | **55/55**（+`test_app_ctl`） |

三件工具（注册风险级 → 执行器 D 级映射：R→D0，W2→D2）：

| 工具 | risk | D 级 | 作用 |
|---|---|---|---|
| `app_ctl_probe` | R | D0 | 探测 CLI/HTTP/dbus/AT-SPI 控制面，只读、只探测 |
| `app_ctl_call` | W2 | D2 | 单个动作：`backend=cli|http`，argv 数组 / method+url+body |
| `app_ctl_task` | W2 | D2 | 声明式多步任务：call + 断言、进度、失败即停、可取消 |

## 2. 交付物

新增：
- `agent/ai/tools/app_ctl.c`（4005 行）
- `agent/ai/tools/app_ctl.h`（85 行）
- `agent/ai/tests/test_app_ctl.c`（1019 行，90 项检查）

注册与生成物（6 处 + 构建/锚点）：
1. `agent/ai/tools/gen_registry.py`：`CH_APPCTL`、三件工具 schema、`SUB_MAP`、`CHANNEL_RETURN`、`build_tools()`、`EXPECTED_TOOL_COUNT=218`、`EXPECTED_TOOL_NAMES` 追加三名、`EXPECTED_TOOL_NAMES_SHA256=5d20f805…05a3b5`。
2. `agent/ai/tools/tool_registry.h`：`TOOL_CH_APPCTL`（UNKNOWN 前）。
3. `agent/ai/tools/tool_registry.c`：`"appctl"` ↔ `TOOL_CH_APPCTL`、channel_str 数组。
4. `agent/ai/tools/executor.c`：include、`case TOOL_CH_APPCTL` 分发、审计通道名。
5. `agent/ai/shell/commands/cmd_tools.c`：`/tools` 展示名 `appctl`。
6. `agent/ai/tools/audit_capabilities.py`：`CHANNEL_CASE`、`EXPECTED_TOOLS=218`、`EXPECTED_SEED_COUNT=235`、seed kinds tool=218、同名 SHA 锚点。

构建/测试接线：
- `agent/ai/Makefile` `COMMON_SRCS` +`tools/app_ctl.c`
- `agent/ai/tests/Makefile`：`SB_EXEC_SRCS`、`MEM_ALL_SRCS` +`app_ctl.c`；新增 `test_app_ctl` 规则并加入 `TESTS`
- `agent/ai/tests/run_all.sh` +`test_app_ctl`
- 计数同步：`test_app_profile/bpf/desktop_tools/exec_contract/memory_api/sched/workspace/workspace_net/range` 215→218，`test_corpus_aliases` 232→235 / tool 218
- `README.md`、`SOURCE-MANIFEST.json`：218 工具 / 24 通道 / seed 235 / run_all 55/55
- 生成物：`tools.json`、`tools.openai.json`、`tools-sandbox.json`（仅时间戳）、`sme-seed-w51.jsonl`、`tool_catalog.txt`、`tools_report.txt`

## 3. 实现要点

### 3.1 CLI（无 shell）

- 一律 `setsid()` + `fork()` + `execv(argv)`，参数逐项传递；源码内 `system(` / `popen(` 零命中。
- stdout/stderr 各自管道与 256KB 环形缓冲（保留尾部、标记截断）；stdin 可选（≤60000B，写入期间临时忽略 SIGPIPE，避免子进程不读 stdin 就退出时杀掉调用方）。
- 超时/取消对**整个进程组** `SIGKILL`；子进程 `prctl(PR_SET_PDEATHSIG, SIGKILL)` 防父进程死亡留孤儿。
- 程序解析：绝对路径 realpath + `X_OK`；裸名走 PATH 逐目录解析；错误明确回报。
- `cwd` 必须已存在且为绝对目录（相对路径按任务 workdir 解析）。

### 3.2 HTTP（只回环）

- URL 自解析：只接受 `http://127.0.0.1`、`http://localhost`、`http://[::1]` / `http://::1`；拒绝 https、外网、`userinfo@`、`127.0.0.1.evil.com`、`localhost.evil.com`、fragment 混淆。
- `getaddrinfo` 后再做 loopback 地址校验（AF_INET 必须 `INADDR_LOOPBACK`；AF_INET6 必须 `IN6_IS_ADDR_LOOPBACK`），双保险。
- POSIX socket 手写 HTTP/1.1：`Content-Length`、`Connection: close`、chunked 解码、响应上限 4MB；`GET/POST/PUT/DELETE/...`（方法仅大写字母）。
- 返回 `status_code`/`body`/耗时；rc 定义：2xx/3xx→0，4xx/5xx→1，传输失败→-1。

### 3.3 审计（每次 call 全量）

默认目录：root `/run/aik-appctl`，非 root `/tmp/aik-appctl-<uid>`，可 `AIKERNEL_APPCTL_DIR` 覆盖；`audit.log` 0600 追加。字段：
`backend`、`target`、`argv`（打码）、`rc`、`timed_out`、`canceled`、`duration_ms`、`ok`；HTTP 额外记录打码后的 `body_masked`。
打码规则：`--password=…`→`--password=***`；`--token / --secret / --api-key / …` 的后一个值→`***`；`KEY=value`（KEY 敏感）→`KEY=***`；HTTP body 中敏感 JSON 键/`key=value` 值打码。

真实审计样例（证据 `audit.log`）：
```
app_ctl_call backend=cli target=/usr/bin/printf rc=0 timed_out=0 canceled=0 duration_ms=5 ok=1 argv=["%s","--password=***"]
app_ctl_call backend=cli target=/usr/bin/printf rc=0 timed_out=0 canceled=0 duration_ms=3 ok=1 argv=["%s %s","--token","***"]
app_ctl_task task_id=w82-tar-ok step=0 name=pack backend=cli target=/usr/bin/tar rc=0 ok=1 duration_ms=6 timed_out=0 canceled=0
```

### 3.4 声明式任务

- 任务体：`steps[]`（或 `task:{steps:[...]}`），每步 `{name, call:{...}, assert:{...}, continue_on_fail}`；JSON 定义，最多 32 步。
- 断言：`rc`、`status_code`、`stdout/stderr_contains`、`stdout/stderr_not_contains`、`stdout/stderr_matches`（POSIX ERE）、`body_contains`、`file_exists`、`file_absent`、`file_min_size`、`file_contains`；未写 `rc` 时隐式要求 0。
- 默认 `fail_fast=true`：失败立即停止，返回 `failed_step`、该步原始 stdout/stderr 与断言明细；可选 `continue_on_fail`。
- 进度：`<state>/<task_id>.progress.jsonl`，事件 `task_start/step_start/step_done/task_done/cancel_request`（含 ts、task_id、index、name、rc、ok、duration_ms、timed_out、canceled）。
- 取消：`action=cancel` 读 `<task_id>.child` 的 pid → `kill(-pid,SIGKILL)` + 写 `<task_id>.cancel` 标记；运行中的任务每 100ms 检查标记并杀进程组；结束清理 `.child` 与 `.cancel`。`action=status` 返回 pid 存活、取消标记、进度尾。
- 状态：`ok|failed|canceled|timeout`；失败/取消/超时返回非 0（`AI_ERR_GENERIC`），输出仍完整。

### 3.5 probe

- CLI：只跑 `--help`，失败再试 `-h`；**绝不执行调用方给的业务 argv**（早期实现曾用 argv 复跑 `python3 -m http.server`，已修）。argv 仅用于 HTTP 端口推断。
- HTTP：显式 `http_ports` / `http_urls`，或从 `python3 -m http.server [port]` 推断；不做端口扫描。每端口先试 127.0.0.1，失败再试 ::1；路径默认 `/`，可配 `http_paths`。
- dbus：session bus 检测（`DBUS_SESSION_BUS_ADDRESS`、`$XDG_RUNTIME_DIR/bus`、`/run/user/<uid>/bus`）+ `dbus-send … NameHasOwner` 查询；无 `dbus-send` 时明确降级。
- AT-SPI：只探测环境（`AT_SPI_BUS_ADDRESS`、`GTK_MODULES=atk-bridge`、`NO_AT_BRIDGE`、launcher、`org.a11y.Bus` 归属），输出固定 `implemented:false`。
- 输出 `backends`（cli/http/dbus）与 `call_supported:{cli:true,http:true,dbus:false}`，明确 dbus 只探测、call 不实现。

## 4. 判据实测（全部真跑）

### 判据 1：Agent 驱动真实 CLI APP 完成完整任务

任务 `w82-tar-ok`，workdir 下预置 `src/a.txt`（hello-w82）、`src/sub/b.txt`（second-w82），六步有依赖：

| # | 步骤 | 命令（argv 逐项） | rc | 耗时 | 关键断言 |
|---|---|---|---|---|---|
| 0 | pack | `/usr/bin/tar -czf archive.tgz -C src .` | 0 | 6ms | rc=0；archive.tgz 存在；≥50B（实际 201B） |
| 1 | list | `/usr/bin/tar -tzf archive.tgz` | 0 | 105ms | stdout 含 `a.txt`、`sub/b.txt`（实际 `./ ./sub/ ./sub/b.txt ./a.txt`） |
| 2 | mkdir | `/usr/bin/mkdir dest` | 0 | 104ms | rc=0 |
| 3 | extract | `/usr/bin/tar -xzf archive.tgz -C dest` | 0 | 111ms | `dest/a.txt`、`dest/sub/b.txt` 存在 |
| 4 | diff | `/usr/bin/diff -r src dest` | 0 | 4ms | rc=0（解包内容与源一致） |
| 5 | cat | `/usr/bin/cat dest/a.txt` | 0 | 2ms | stdout=`hello-w82\n`；正则匹配；file_contains |

最终：`status=ok`、`executed_steps=6`、`failed_step=null`、任务总耗时 337ms、`progress_path` 与 `audit_path` 均落盘。证据：`~/aikernel-longterm/evidence/w82a/task-success.json`、`task-success.progress.jsonl`、`timeline.txt`。

### 判据 2：同一 APP 的 backend 列表正确

- `curl`：`resolved=/usr/bin/curl`、`cli.available=true`、`help_ok=true`（rc=0，usage 解析成功）、`http.available=false/probed=false`（未指定端口且无服务模式，不做端口扫描）、`backends=["cli"]`。证据 `probe-curl.json`。
- 真 `python3 -m http.server`（临时端口 41053）：`backends=["cli","http"]`，endpoint `127.0.0.1:41053/` → `reachable=true`、`status_code=200`、body 340B。同时 `app_ctl_call` 对 `GET http://127.0.0.1:41053/hello.txt` 返回 200、body `hello-http\n`。证据 `probe-http.json`。
- 外网 URL 被拒：`app_ctl_call` `http://example.com/` → `AI_ERR_INVALID_ARG`，错误“url 仅允许 http://127.0.0.1|localhost|::1”。

### 判据 3：失败任务停止并回报失败步骤与原始 stderr

任务 `w82-fail` 三步：`cat src/a.txt`（成功）→ `cat no-such-file-w82`（rc=1）→ `touch never-created`（不应执行）：

- `status=failed`、`failed_step=1`、`executed_steps=2`、总耗时 106ms。
- 失败步原始 stderr：`/usr/bin/cat: no-such-file-w82: 没有那个文件或目录`（`stderr_bytes=60`）。
- 断言明细：`rc==expected` → 期望 0，实际 1。
- 第三步未执行：`never-created` 文件不存在；输出 `steps` 数组无 `never` 步。
- 进度文件含 `"status":"failed"`、`"failed_step":1`。
- 证据：`task-fail.json`、`task-fail.progress.jsonl`。

### 判据 4：执行中取消，进程被杀、无残留

任务 `w82-cancel` 单步 `/usr/bin/sleep 30`：

- 运行中 `action=status`：`pid_alive=true`、progress 含 `step_start`。
- `action=cancel`：`pid=857610`、`killed=true`、`pid_alive_before=true`、`pid_alive_after=false`。
- 任务返回：`status=canceled`、`canceled_at_step=0`、步 `canceled=true`、任务耗时 51ms（远小于 30s）。
- 残留检查：`/proc/857610` 不存在；`<task_id>.child` 与 `<task_id>.cancel` 均已清理；进度含 `cancel_request` 与 `task_done status=canceled`。
- 证据：`task-cancel.json`、`task-cancel.progress.jsonl`。

## 5. run_all 与 audit 原文

`run_all` 末尾 5 行：
```
PASS tests/test_tls_gateway.py
PASS audit_capabilities --check

SUMMARY: pass=55 fail=0
ALL PASS
```

`audit --check` 原文：
```
W75 CHECK PASS
objects=97 read_any=94/97 (96.9%) direct=87 (89.7%) semantic_structured=68 (70.1%) write=67/75 (89.3%) gaps=33 (P0=0 P1=13 P2=15 P3=5 closed=3) tools=218 domains=9 desktop=20 seed=235
```

`test_app_ctl` 自身：`SUMMARY: checks=90 fails=0 skips=0`。

注：首次 run_all 出现 `test_clarify_gate.py` / `test_api_clarify_e2e.py` 失败，根因是仓库里的 `ai` 二进制仍是 06:13（新增 `appctl` 通道前）的旧构建，加载 218 件 tools.json 时拒绝未知 channel 而 rc=1。`make -j1` 重建 `ai/aikernel-shell` 后 gate 单独复跑 31/31 通过，两个测试在全量 run_all 中均 PASS，最终 55/55。

## 6. 安全边界

- **无 shell**：`app_ctl.c` 内 `system(` / `popen(` 零命中；CLI 全部 `execv(argv)`；注入测试用 `/usr/bin/printf "%s" "; touch /tmp/w82-appctl-pwned; \`id\` $(id)"`，stdout 原样返回、目标文件未创建。
- 超时/取消 `SIGKILL` 进程组；`PR_SET_PDEATHSIG` 防孤儿；stdin 写入忽略 SIGPIPE。
- HTTP 仅回环，双重校验（URL 解析 + sockaddr loopback）；拒绝 https/外网/userinfo/后缀冒充。
- 每次 call 审计；敏感参数打码后才落 audit.log。
- 未写 nft、未改系统配置、未重启服务、未碰 ⟨ADDR-1⟩、未重编内核/ISO。

## 7. 未做到 / 局限（如实）

1. **dbus 只探测不实现**：`app_ctl_call` 仅 `cli|http`；`backend=dbus` 拒绝。probe 在提供 `dbus_name` 且 session bus/`dbus-send` 可用时能给出 `name_owner=true/false`，并把它计入 `backends`，但 `call_supported.dbus=false`。L1 上 session bus 存在（`unix:path=/run/user/1000/bus`）、`dbus-send` 存在；本次测试未传 `dbus_name`，故 `name_owner=unknown`。
2. **AT-SPI 只探测不实现**：L1 上 `environment_present=true`（launcher 存在、`org.a11y.Bus` 有主），`implemented=false`；不做可访问性树遍历/操作。
3. **YAML 未实现**：任务定义只接受 JSON；`task` 若给 YAML 字符串会明确报“本版不接受 YAML”，不静默猜测。
4. **HTTP 能力边界**：无 TLS（仅回环 http://）、无自定义 headers/认证头、无重定向跟随；响应体上限 4MB（chunked 支持）；body 含 NUL 时 JSON 渲染按 C 字符串截断。
5. **probe 不做端口扫描**：HTTP 必须显式 `http_ports`/`http_urls`，或参数形态能推断（`python3 -m http.server`）；否则 `http.probed=false` 并说明原因，避免把无关本地服务误判成该 APP 的控制面。
6. **打码是启发式**：按参数名/JSON 键名匹配 password/token/secret/credential/api-key/access_key/private_key/authorization/cookie/session 等；短选项（如 `-p`）与任意文本中的秘密无法识别。不是 DLP。
7. **D2 的租约/确认在执行器上游**：三件工具只声明 risk；真正的 D2 确认/lease 由 `executor.c` 统一闸门完成，工具内部不创建租约。
8. **证据/工作目录持久**：任务 workdir 与 progress/result 保留用于取证，不自动删除；取消只清理 `.child`/`.cancel`。上限：单步最多 64 参数、任务最多 32 步、单流输出 256KB、HTTP body 4MB。
9. **未覆盖真实 GUI APP 的 dbus 控制**：实测对象是 curl / python3 / tar / diff / cat / sleep / printf；没有在带真实桌面 session 的 APP 上做 dbus 动作（本来也不在实现范围）。

## 8. 证据目录

`~/aikernel-longterm/evidence/w82a/`
- `probe-curl.json`、`probe-http.json`
- `task-success.json`、`task-success.progress.jsonl`
- `task-fail.json`、`task-fail.progress.jsonl`
- `task-cancel.json`、`task-cancel.progress.jsonl`
- `audit.log`（全部 call/task/probe 审计，敏感值已打码）
- `timeline.txt`（三条任务时间线 + audit）
- `env.txt`

## 9. 复现命令

```bash
cd ~/aikernel-repo-alpha11/agent/ai
make -j1                     # 串行重建 ai/aikernel-shell（含 appctl）
cd tests && make -j1 test_app_ctl
./test_app_ctl               # 90 checks
./test_app_ctl --emit ~/aikernel-longterm/evidence/w82a
cd .. && bash tests/run_all.sh
python3 tools/audit_capabilities.py --check
```
