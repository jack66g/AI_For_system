# W82 V5.3 / V5.4 — USB 四级递进适配 + 异步任务/进度

- 分支：`w82d-adapt`（从 `main@21a445e` 拉出，**未动 main**）
- 提交：`8a05454 feat(agent): W82 V5.3/V5.4 USB 四级递进自适应 + 异步任务/取消回滚（device 六件）`
- 基线：224 工具 / 25 通道 / 9 域 / seed 241；`run_all` 57/57
- 结果：**226 工具 / 25 通道 / 9 域 / seed 243；`run_all` 57/57；audit CHECK PASS**
- 环境：L1 `⟨USER@HOST-1⟩`，Linux 6.8.0-138-generic（VMware VM）

## 1. 能力面（通道 `device`，在原四件上增两件，共六件）

| 工具 | risk / D 级 | 作用 |
|---|---|---|
| `dev_adapt` | W2 / **D3** | 对设备启动**四级递进**适配任务，异步执行，**立刻返回 task_id** |
| `dev_task` | W1 / **D1** | `status`（状态/当前级别/进程存活/进度与日志尾）/ `cancel`（杀任务并把设备回滚到任务开始前）/ `log`（全量日志） |

### 1.1 四级递进（每级都是「尝试 → 读回验证 → 失败回滚 → 记结果 → 进下一级」）

| 级 | 名称 | 动作 | 本机实测结果 |
|---|---|---|---|
| L1 | `in_tree_new_id` | 向已在树的目标驱动写 `new_id`（`idVendor idProduct`）强制匹配 → 必要时再 `bind`；成功后 `remove_id` 清理 | usbhid **成功**；usb-storage **rc=-1 errno=6(ENXIO) probe_failed** |
| L2 | `driver_override` | 写 `driver_override` + `unbind` + `bind` | 本内核 USB 接口**没有 driver_override 属性** → **rc=-1 errno=0 override_unsupported（零写 fail-closed）** |
| L3 | `generic_driver` | 通用类驱动兜底：`uinput` / `usb-storage` / `vfio` 逐个试（有 `new_id` 走 new_id，否则 bind），每个候选独立回滚 | uinput/vfio 未注册（跳过并记录）；usb-storage **rc=-1 errno=6 probe_failed** |
| L4 | `param_quirk` | 目标驱动 `/sys/module/<mod>/parameters/quirks`：读旧值 → 写零掩码 quirk（`0xVID:0xPID:0x0`，不改变行为）→ bind → **无条件恢复旧值** | 本机 `usb_storage` 的 quirks **可写**：真实写入并恢复，bind 仍 **rc=-1 errno=6 probe_failed** |

判定口径（不假成功）：

- 该级成功 = 读回 `driver == 目标`；HID 目标（单接口 class=3 且目标 usbhid）还要求
  `/proc/bus/input/devices` 里确有该接口的输入设备（2.5s 读回窗口）。
- 任何一级失败先回滚到任务开始前的驱动并读回校验，再进下一级。
- **任一级回滚失败立即停止后续级别**（不在未知状态上继续动设备），`rollback_ok=false` 如实上报。
- 四级全失败：`ok=false`、`error_code=all_levels_failed`、`error` 里按级列出
  `L1(...) rc=... errno=... code=... 已回滚 / ...`。

### 1.2 异步模型

```
dev_adapt
  ├─ 同步：参数/节点名/驱动名校验 → 安全闸门（非 hub、单接口、危险驱动）
  │        → 落标准快照 /run/aik-device/snapshots/<dev>.json（写前快照）
  │        → 建任务目录 /run/aik-device/tasks/<task_id>/ → 写初始 status.json
  ├─ fork + setsid + 关继承 fd + stdout/stderr 接 daemon.log
  └─ 父进程立刻返回：task_id / pid / state_dir / status_file / progress_file
```

任务目录三件套：

- `status.json`：原子重写（tmp+fsync+rename），含 task_id/device/iface/target/status/ok/
  level/pid/foreground/current_driver/started_at/finished_at/error_code/error + `levels[]`
  （每级 level/name/driver/action/rc/errno/verify/rollback_attempted/rollback_ok/code/detail）。
- `progress.jsonl`：逐事件追加（`task_created`/`task_start`/`snapshot`/`level_start`/
  `candidate_skip`/`candidate_failed`/`level_end`/`cancel`/`cancel_restore`/`task_end` …）。
- `daemon.log`：后台进程 stdout/stderr + 每事件一行人读文本。

`dev_task` 不传 `task_id` 时取任务目录里**纳秒 mtime 最新**的那个（秒级 mtime 在同一秒内会
打平，实测踩过，已改用 `st_mtim`）。

### 1.3 取消

- `dev_task action=cancel`：pid 存活 + `/proc/<pid>/cmdline` 与自身一致（防 pid 复用）→
  `SIGTERM` → 轮询 6s → 仍不退 `SIGKILL` 兜底 → `waitpid(WNOHANG)` 收尸。
- daemon 侧：`SIGTERM` 处理函数置取消标志；检查点（每级动作后/候选之间/延时窗口）命中
  取消 → 中止 → **`dv_ensure_original()` 按任务快照回滚并读回** → 写
  `status=canceled` + `cancel_source` + 恢复说明。
- cancel 侧兜底：杀完再看驱动；若 ≠ 快照原值就自己回滚（复用 `dv_rollback`）；daemon 已写
  canceled 时**保留 daemon 的完整状态**（含 started_at/levels），SIGKILL 兜底才补写，并把
  原 `status.json` 原文另存 `status.before-cancel.json`（不假装拿得到 levels）。
- **已完成且成功**（`done`+`ok=true`）的任务不会被 cancel 回滚（避免毁掉成功结果，提示改用
  `dev_restore`）。

## 2. 注册 6 处 + 锚点 + 生成物

通道 `device` 复用，逐处同步：

1. `agent/ai/tools/gen_registry.py`：`CH_DEVICE` 注释（六件）、`device_tools()` 两件新工具、
   `SUB_MAP`（dev_adapt→sysadmin+res，dev_task→sysadmin）、`CHANNEL_RETURN[CH_DEVICE]`
2. `agent/ai/tools/device_tools.c`：`exec_device_channel` 分发 + 第 7 段实现
3. `agent/ai/tools/device_tools.h`：六件说明 + 纯函数声明（`dv_adapt_level_name`/
   `dv_task_id_valid`/`dv_task_state_terminal`）
4. `agent/ai/policy/ai_lease.c`：`dev_adapt`→D3（usb_adaptation）、`dev_task`→D1（usb_adapt_task_control）
5. 锚点：`EXPECTED_TOOL_COUNT 224→226`、`EXPECTED_TOOL_NAMES +2`、
   `EXPECTED_TOOL_NAMES_SHA256 f2b0b78c…→7c24e0c7…`、`audit EXPECTED_TOOLS 224→226 /
   EXPECTED_SEED_COUNT 241→243 / SEED_KINDS tool 226`、`test_corpus_aliases 243/226`
6. 各测试硬编码 224→226（app_ctl/app_profile/bpf/desktop_tools/exec_contract/memory_api/
   range/sched/workspace/workspace_net）

生成物（gen_registry 单源重生成）：`tools.json`、`tools.openai.json`、`tools-sandbox.json`、
`tool_catalog.txt`、`sme-seed-w51.jsonl`、`tools_report.txt`。
另更新 `SOURCE-MANIFEST.json`（226 工具 / seed 243 / W82d 增补行；未重算 `MANIFEST.sha256`，
按前几棒惯例留到收口）。

## 3. 测试

`agent/ai/tests/test_device_tools.c` 增两段（并入 `run_all` 的 `test_device_tools`）：

- **非 root（假 sysfs 树）159 checks 全过**：四级递进成功路径（L1 done/ok=true/verify=true）、
  失败路径（四级全失败、ok=false、每级 rc/errno/code/detail、设备回 usbhid、快照落盘）、
  安全闸门（根 hub/虚拟 hub/危险驱动/缺 driver）、异步 fork + `dev_task` status/log、
  **运行中 cancel**（进程消失、status canceled、驱动恢复）、不存在的 task_id/
  非法 action 的诚实错误。
- `--live-adapt`（root，真 `/sys`，硬编码只允许 `1-1`）**44 checks 全过**。

`test_lease.c` 增：`dev_adapt`(W2)→D3、`dev_task`(W1)→D1。

### `run_all` 末尾 5 行

```
PASS tests/test_tls_gateway.py
PASS audit_capabilities --check

SUMMARY: pass=57 fail=0
ALL PASS
```

### `audit --check` 原文

```
W75 CHECK PASS
objects=97 read_any=94/97 (96.9%) direct=87 (89.7%) semantic_structured=68 (70.1%) write=67/75 (89.3%) gaps=33 (P0=0 P1=13 P2=15 P3=5 closed=3) tools=226 domains=9 desktop=20 seed=243
```

## 4. 真机实测（证据 `~/aikernel-longterm/evidence/w82d/`）

准备：`sudo modprobe usb-storage`（仅为让失败路径有真实目标驱动），结束后
`sudo modprobe -r usb-storage`（模块状态复原，`lsmod` 计数 0）。全程只碰 `1-1`（非 hub
单接口 HID），未碰 PCI/根 hub/`1-2`。

### 4.1 成功路径（A）：`dev_adapt 1-1 usbhid`

时间线（`41-adapt-A-start.json` → `42-adapt-A-final.json` → `43-adapt-A-log.json`）：

| 时刻 | 事件 |
|---|---|
| t0 | `dev_adapt` 同步返回：`accepted=true`、`async=true`、`status=queued`、`task_id=t-20261101T062923Z-96661-1`、`pid=896662` |
| t0+ | daemon：`task_start` → `snapshot`（`driver=usbhid override_present=0`）→ `level_start L1` |
| t0+ | L1：`usbhid/unbind` → `usbhid/new_id=0e0f 0003` → 内核自动匹配 → 读回 usbhid → `remove_id` |
| t0+ | `level_end rc=0 errno=0 verify=1` → `task_end status=done` |

读回值：`status=done`、`ok=true`、`level=1`、`verify=true`、`current_driver=usbhid`、
`1-1:1.0 driver → usbhid`、`/dev/input/by-id/` 有
`usb-VMware_VMware_Virtual_USB_Mouse-event-mouse` 与 `-mouse`、
`/proc/bus/input/devices` 有 `VMware VMware Virtual USB Mouse`。

### 4.2 失败路径（B）：`dev_adapt 1-1 usb-storage`（不兼容）

逐级原因（`45-adapt-B-final.json`，任务 `t-…-2`）：

| 级 | rc | errno | verify | rollback | code | 说明 |
|---|---|---|---|---|---|---|
| L1 `in_tree_new_id` | -1 | **6 (ENXIO)** | false | 1/1 成功 | `probe_failed` | 失败写 `/sys/bus/usb/drivers/usb-storage/bind`；「目标驱动接受匹配后 probe 失败」 |
| L2 `driver_override` | -1 | 0 | false | 1/1 成功 | `override_unsupported` | `1-1:1.0` 无 driver_override 属性（零写 fail-closed） |
| L3 `generic_driver` | -1 | **6 (ENXIO)** | false | 1/1 成功 | `probe_failed` | uinput/vfio 未注册（记 `candidate_skip`）；usb-storage 真实 probe 失败 |
| L4 `param_quirk` | -1 | **6 (ENXIO)** | false | 1/1 成功 | `probe_failed` | `usb_storage` quirks 可写：真实写入零掩码并**已恢复**；bind 仍 ENXIO |

最终：`status=failed`、`ok=false`、`error_code=all_levels_failed`、
`error="四级递进全部失败：L1(...) errno=6 probe_failed 已回滚 / L2(...) errno=0
override_unsupported 已回滚 / L3(...) errno=6 probe_failed 已回滚 / L4(...) errno=6
probe_failed 已回滚"`；`current_driver=usbhid`，sysfs 侧 `1-1:1.0 → usbhid`，
鼠标输入节点仍在。

### 4.3 取消（C）：延迟窗口内 `dev_task action=cancel`

做法：`AIKERNEL_ADAPT_LEVEL_DELAY_MS=4000`（只用于把「L1 动作完成、尚未验证/回滚」的窗口
拉长，默认 0，不改变语义），启动 `dev_adapt 1-1 usb-storage` 后约 1s 发 cancel。

时间线（`46/47/48/49`）：

| 时刻 | 事件 |
|---|---|
| t0 | `dev_adapt` 返回 `async=true`、`task_id=t-…-3`、`pid=896683` |
| t0+1s | `dev_task status`：`process_alive=true`、`level=1`（`47-adapt-C-running.json`） |
| t0+1.2s | `dev_task cancel`：`SIGTERM`、`was_alive=true`、`pid_owned=true`、`process_gone=true`、`restored_ok=true`、`current_driver=usbhid`（`48`） |
| t0+ | daemon 日志：`cancel` → **`cancel_restore 已恢复到 usbhid`** → `task_end status=canceled` |
| t0+ | `dev_task status`：`status=canceled`、`process_alive=false`；`/proc/896683` 已消失（`49`） |

**这条最能说明问题**：取消发生在 L1 的 `unbind+bind(ENXIO)` 之后（此时接口确实处于未绑定），
daemon 的 `cancel_restore` 事件证明是**任务自己在检查点回滚**回了 `usbhid`；cancel 侧再读回
确认 `1-1:1.0 → usbhid`、输入节点仍在。

### 4.4 收尾核对

`50-adapt-post-sysfs.txt` 与 `40-adapt-preflight-sysfs.txt` **逐字一致**：
`usb1/usb2`（driver=usb, class=09）、`1-0:1.0/2-0:1.0/1-2:1.0`（driver=hub, class=09）、
`1-2`（driver=usb, class=09）；实验后 8 个节点不变（`1-0:1.0 1-1 1-1:1.0 1-2 1-2:1.0
2-0:1.0 usb1 usb2`），`1-1:1.0 driver=usbhid`；`lsmod` 无 `usb_storage`。

## 5. 偏差与未做到

1. **L2 override 在本内核不可用**（USB 接口无 `driver_override`）：与 C 棒一致，工具
   fail-closed、零写，如实记 `override_unsupported`。
2. **L3 的 uinput / vfio 在 USB 驱动目录下不存在**（`uinput` 不是 USB 驱动；本机无
   `vfio` 平台驱动）：如实记 `candidate_skip not_registered`，只有 usb-storage 真正试过。
3. **L4 参数 quirk 是「写后仍失败」而不是「写不进去」**：`/sys/module/usb_storage/
   parameters/quirks` 在本机可写，工具真的写了一次零掩码 quirk 并在 bind 后**恢复旧值**
   （detail 里有「quirk 已恢复为 ""」）。零掩码意味着不改行为，只用来验证参数通道。
4. **异步用 fork（不是独立可执行体）**：daemon 是 agent 进程的 fork；agent 的 UI 有
   spinner 线程，理论上 fork 后只用 glibc 已 atfork 保护的 malloc/IO，实测三条路径均正常。
   跨进程重启后 `dev_task` 仍能读状态（纯文件），但 pid 复用防护靠
   `/proc/<pid>/cmdline` 与自身一致，重启后若 pid 被别的进程复用则会拒绝 kill（只回滚）。
5. **`dev_task` 的 cancel 会杀进程 + 回滚，实际动作超过只读**：按任务书注册为 D1
   （与 `net_hit_watch start/stop`、`sched_mode_set` 同档的低危控制面），risk 标 `W1`
   而不是 `R`，避免被当成纯读工具放行。
6. **SIGKILL 兜底路径拿不到完整 `levels[]`**：补写的 status 用重建结构，原 `status.json`
   原文保存在 `status.before-cancel.json`；本次实测走的是 SIGTERM 优雅路径，未触发。
7. **`MANIFEST.sha256` 未重算**：与前几棒一致，留待收口波统一重算源码清单。

## 6. 证据文件

`00-TIMELINE.txt`、`40-adapt-preflight-sysfs.txt`、`41-adapt-A-start.json`、
`42-adapt-A-final.json`、`43-adapt-A-log.json`、`44-adapt-B-start.json`、
`45-adapt-B-final.json`、`46-adapt-C-start.json`、`47-adapt-C-running.json`、
`48-adapt-C-cancel.json`、`49-adapt-C-final.json`、`50-adapt-post-sysfs.txt`、
`state/tasks/<task_id>/{status.json,progress.jsonl,daemon.log,snapshot.json,pid}`、
`state/snapshots/1-1.json`、`state/audit.log`。
