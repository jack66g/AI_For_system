# B-117 AI LSM 用户态规则注入面（/proc/ai/lsm/rules）

- 日期：2026-11-01
- 子智能体：B-117
- 内核：6.18.39 **#62**（`~/linux-6.18.39`）
- 结论：**完成**。新增只对 root 开放的规则注入面，整批原子生效；构建 0 error；QEMU 实测
  `lsm=capability,ai,bpf`，路径/标签规则端到端拦截生效，非法行/超限/未启用错误码逐项符合预期。

## 1. 交付物

| 项 | 路径 |
|---|---|
| 源码改动 | `~/linux-6.18.39/AIKernel/security/ai_lsm.c`（1157 → 1862 行，**+705**） |
| 补丁 | `~/aikernel-longterm/evidence/b117/ai_lsm-b117.patch`（`diff -u`，a/b 前缀；`patch -p1 --dry-run` 通过） |
| 构建日志 | `~/aikernel-longterm/evidence/b117/b117-build.log`（源 `/tmp/b117-build.log`） |
| 启动串口日志 | `~/aikernel-longterm/evidence/b117/b117-qemu-serial.log` |
| 原始文件备份 | `~/aikernel-longterm/evidence/b117/ai_lsm.c.orig` |

**改动文件清单：仅 `AIKernel/security/ai_lsm.c`。** `ai_lsm.h`、`AIKernel/security/Makefile`、
Kconfig、任何上游文件均未改；未新增系统调用；未动 `MAX_LSM_COUNT`；未改任何 hook 的匹配/裁决逻辑。

新增代码位置（`ai_lsm.c`）：
- 1046–1745：`/proc/ai/lsm/rules` 注入面（限定在既有
  `#if IS_ENABLED(CONFIG_PROC_FS) && IS_ENABLED(CONFIG_AIKERNEL_USRIFACE)` 块内）
- 45–53：新增 `mutex/capability/uaccess/slab/ai_startup.h` 头

## 2. 行协议

写口 `/proc/ai/lsm/rules`（`0600`，open 时再校验 `CAP_SYS_ADMIN`）。一次 write 可含多行，
也可在同一 fd 上多次 write 累积同一批次；`commit`/`close` 结束批次。

| 行 | 语义 |
|---|---|
| `clear` | 清空**暂存区**（不影响生效表），并开始/重置一个批次 |
| `path <prefix> <op> <allow\|deny>` | 路径前缀规则（`prefix` 必须以 `/` 开头，长度 1..63） |
| `label <id> <op> <allow\|deny>` | 工作区标签规则（`id` 1..255；与 app_policy 的 4 段候选协议兼容） |
| `label <pid> <label>` | 任务标签赋值（3 段；commit 时对线程组应用，`label` 0..255，0=清除） |
| `pid <pid> <op> <allow\|deny>` | pid 规则（3D 表的 pid 维度；扩展行，读回可回灌） |
| `commit` | 用暂存区**整体替换**生效表；若只暂存了 `label <pid> <label>` 则只应用标签、不动规则表 |

- op 白名单：`any`（别名 `test`）、`open`/`file_open`、`read`/`file_read`、
  `write`/`file_write`、`exec`/`file_exec`、`connect`/`socket_connect`、
  `sendmsg`/`socket_sendmsg`。
- 数值只接受十进制无符号串（拒绝 `+`/`-`/`0x`/溢出）。
- 空行与 `#` 开头的注释行忽略（便于把读回内容回灌）。
- 暂存区容量 64 槽，去重语义与 `ai_lsm_rule_add_internal()` 一致
  （同 kind + 同 op + 同 key 覆盖，不额外占槽），因此容量行为与既有规则表完全对齐。

### 批次语义（原子性）

1. 第一条非注释命令认领全局批次（单写者）；其它 fd 同时写返回 `-EBUSY`。
2. `clear` 只清暂存（同时把暂存数组整体清零，避免"清空后 commit 复活旧行"，
   由 T7b/T7c 专项覆盖）；逐行入暂存；`commit` 在 `ai_lsm_rule_lock` 内一次性
   `memcpy` 替换 `ai_lsm_rules[]`，同步重算 `nr_rules`/`nr_path_rules`、`policy_version++`，
   然后发一条 `lsm_policy_load` 遥测。
3. 未 `commit` 直接 `close` → 暂存丢弃（实测 T6/C6）。
4. 任意一行非法 → 整批拒绝：暂存清空、批次标脏（`poisoned`），后续 `commit` 也返回
   `-EINVAL`，必须重新 `clear` 才能再提交。
5. 超限 → `-ENOSPC`，暂存清空并标脏，**不截断、不部分生效**（实测 C4/T7：生效表保持原样）。

## 3. 错误码表

| 场景 | errno | 实测 |
|---|---|---|
| 未知 op / 非法 allow-deny / 参数个数不对 / 前缀非 `/` 或 ≥64B / pid=0 / label 规则 id=0 / 非法十进制 | `-EINVAL` (`-22`) | C2/C3/C7/C8/T4/T5 |
| 暂存规则超过 64 槽 | `-ENOSPC` (`-28`) | C4/T7（`sh: write error: No space left on device`） |
| 批次已被其它写者持有 | `-EBUSY` (`-16`) | 代码路径（单写者争用） |
| 单次 write > 16384B | `-E2BIG` (`-7`) | C10 |
| `ai.enabled=0`（运行时） | `-ENODEV` (`-19`) | C12 |
| 打开时无 `CAP_SYS_ADMIN` | `-EPERM` (`-1`) | 代码路径 |
| 只写 `commit`（无 clear/规则/标签） | `-EINVAL` | 防误清空生效表 |
| 已标脏批次上 `commit` | `-EINVAL` | C5 |

## 4. 读口格式

`cat /proc/ai/lsm/rules`（同样 0600 + CAP_SYS_ADMIN）。首部为 `key: value`，规则行为可回灌格式：

```
# ai_lsm rules v1
state: enabled
lsm: active
version: 7
effective: 2/64 path=1 label=0 pid=1
staged: 0/64 task_labels=0 owner=no clear=no
rejected: 0
commits: 1
label_skipped: 0
last_commit_pid: 215
# effective
path /tmp/ any allow
pid 1 any deny
# staged
```

- `effective`：当前生效条数/容量 + 三维分解；`staged`：暂存条数、任务标签数、批次属主/clear/poisoned。
- `rejected`：被拒批次数；`commits`：成功 commit 次数；`label_skipped`：commit 时目标 pid 已消失而被跳过的标签赋值数；
  `last_commit_pid`：最近一次 commit 的来源 pid。
- 总闸关闭时只输出 `state: disabled` 与说明行（不列出规则）。

## 5. 匹配语义

未改动 `ai_lsm_rule_lookup()` / `ai_lsm_best_in_kind()`：commit 只是把候选表整体放进
同一个 `ai_lsm_rules[]`，因此 **pid > label > path_prefix** 的优先级、同级"更具体者赢"、
"平手 deny 优先"、旧 pid 规则的 `sec.lsm_override` observe/enforce 档位全部保持原样。

## 6. 构建（内核 #62）

- 构建方式：`flock ~/aik-build.lock make -j3 bzImage`，日志 `/tmp/b117-build.log`。
- 结果：`Kernel: arch/x86/boot/bzImage is ready  (#62)`，**0 error**。
- objtool：1 条告警
  `vmlinux.o: warning: objtool: do_machine_check+0x3e5: call to snprintf() leaves .noinstr.text section`
  —— **既有告警，非本改动引入**：`/tmp/build61.log` 与 `evidence/build-w58*.log`、`evidence/w78/kernel/build3.log`
  均逐字相同（`BUGS.md` 已记录）。本改动无新增 objtool 告警。
- bzImage：
  - 路径 `~/linux-6.18.39/arch/x86/boot/bzImage`
  - 大小 **19497984** 字节
  - md5 **a667e9160b23036a859ebc8a70aae62b**
- 版本串实测：`Linux version 6.18.39 ... #62 SMP PREEMPT_DYNAMIC ... 2026`（`.version` 在修复重建前复位为 61，使本次修复版仍为 #62）

## 7. QEMU 启动验证（原始串口片段）

qemu 6.2.0，`-m 1024 -smp 1 -kernel <#62 bzImage> -initrd <busybox 验证 initrd> -append "console=ttyS0 lsm=ai,bpf"`，
自建 1.4MB busybox initramfs（含静态 errno 测试程序），脚本跑完 `poweroff -f`。

```
### lsm=capability,ai,bpf
### proc_ai=[chains control decisions hitrate latency lsm sched status telemetry vfs ws_labels ]
### proc_ai_lsm=[total 0 -rw-------    1 0        0                0 Nov  1 07:33 rules ]
### node=[-rw-------    1 0        0                0 Nov  1 07:33 /proc/ai/lsm/rules]
```

### 7.1 合法注入 + 读回（`path /tmp/ test allow` + `label 1 7` + `pid 1 any deny` + `commit`）

```
[    5.231005] AIKernel: ai_lsm rules commit: 2 effective (1 path, 0 label, 1 pid), task_labels=1 applied=1 skipped=0, source_pid=215
### T2_write_rc=0
# ai_lsm rules v1
state: enabled
lsm: active
version: 7
effective: 2/64 path=1 label=0 pid=1
staged: 0/64 task_labels=0 owner=no clear=no
rejected: 0
commits: 1
label_skipped: 0
last_commit_pid: 215
# effective
path /tmp/ any allow
pid 1 any deny
# staged
```

### 7.2 规则真实生效（path file_read deny）

```
### T3_commit_rc=0
cat: read error: Operation not permitted
### T3_cat_rc=1 (expect nonzero/EPERM)
### T3_clear_rc=0
secretdata
### T3_cat_after_clear_rc=0 (expect 0)
```

### 7.3 非法行 / 超长前缀 / 容量 / 同 fd clear（生效表不变）

```
### T4_invalid_op_rc=1 (expect 1)
...
rejected: 1
### T5_long_prefix_rc=1 (expect 1)
...
rejected: 2
### T7_enospc_group_rc=1 (expect nonzero)
### T7_stderr=sh: write error: No space left on device
sh: write error: Invalid argument
...
rejected: 4
effective: 0/64 path=0 label=0 pid=0
```

同 fd 上 `path staleA` → `clear` → `path staleB` → `commit`，生效表只应留下 staleB：

```
[    5.397879] AIKernel: ai_lsm rules commit: 1 effective (1 path, 0 label, 0 pid), task_labels=0 applied=0 skipped=0, source_pid=231
### T7b_group_rc=0 (expect 0)
version: 10
effective: 1/64 path=1 label=0 pid=0
commits: 4
# effective
path /tmp/staleb any allow
```

同 fd 上 `path staleC` → `clear` → `commit`，生效表应为空：

```
[    5.418374] AIKernel: ai_lsm rules commit: 0 effective (0 path, 0 label, 0 pid), task_labels=0 applied=0 skipped=0, source_pid=233
### T7c_group_rc=0 (expect 0)
effective: 0/64 path=0 label=0 pid=0
commits: 5
```

### 7.4 label 维度端到端（label 5 file_write deny）

```
[    5.443938] AIKernel: ai_lsm rules commit: 1 effective (0 path, 1 label, 0 pid), task_labels=1 applied=1 skipped=0, source_pid=236
### T8_commit_rc=0 (pid=235)
### T8_child_rc=7 (expect 7 = write denied)
### T8_file=empty-or-absent
```

子进程 `echo hello > /tmp/labelfile` 被内核 hook 拒绝（文件由 open 创建但写入失败、内容为空），
证明 label 规则已进入真实裁决路径。

### 7.5 精确 errno 表（静态 C 测试程序）

```
C1_valid=0
C2_badop=-22
C3_longprefix=-22
C4_capacity_enospc=-28
C5_poisoned_commit=-22
C6_nocommit_discard=0
C7_pid0=-22
C8_label_rule0=-22
C9_label_assign0=0
C10_oversize=-7
[    7.502351] AIKernel: AI disabled
C11_disable_master=0
C12_write_disabled=-19
```

### 7.6 总闸关闭

```
# ai_lsm rules v1
state: disabled
# AI master switch (ai.enabled) is off; rule injection is not enabled.
### T10_write_rc=1 (expect nonzero)
```

### 7.7 审计日志（每次 commit 一条，只含规则数/来源 pid，不打印路径）

```
[    5.231005] AIKernel: ai_lsm rules commit: 2 effective (1 path, 0 label, 1 pid), task_labels=1 applied=1 skipped=0, source_pid=215
[    5.252507] AIKernel: ai_lsm rules commit: 1 effective (1 path, 0 label, 0 pid), task_labels=0 applied=0 skipped=0, source_pid=217
[    5.267589] AIKernel: ai_lsm rules commit: 0 effective (0 path, 0 label, 0 pid), task_labels=0 applied=0 skipped=0, source_pid=1
[    5.397879] AIKernel: ai_lsm rules commit: 1 effective (1 path, 0 label, 0 pid), task_labels=0 applied=0 skipped=0, source_pid=231
[    5.418374] AIKernel: ai_lsm rules commit: 0 effective (0 path, 0 label, 0 pid), task_labels=0 applied=0 skipped=0, source_pid=233
[    5.443938] AIKernel: ai_lsm rules commit: 1 effective (0 path, 1 label, 0 pid), task_labels=1 applied=1 skipped=0, source_pid=236
[    7.471779] AIKernel: ai_lsm rules commit: 0 effective (0 path, 0 label, 0 pid), task_labels=0 applied=0 skipped=0, source_pid=238
[    7.490851] AIKernel: ai_lsm rules commit: 2 effective (1 path, 0 label, 1 pid), task_labels=1 applied=1 skipped=0, source_pid=239
[    7.498871] AIKernel: ai_lsm rules commit: 0 effective (0 path, 0 label, 0 pid), task_labels=1 applied=1 skipped=0, source_pid=239
```

## 8. 兼容性

- **未启用 `ai` LSM（无 `lsm=ai`）**：节点仍可读写（若 `/proc/ai` 存在），规则只入表不被消费，
  与旧内核"规则表为空"的行为等价；hook 未注册，所有文件/网络/进程路径逐位不变。
- **`ai.enabled=0` 启动**：沿用既有约定 `/proc/ai` 整棵树不创建（`ai_procfs_get_root()` 返回 NULL），
  因此本节点也不存在；这是零回归设计，与 status/control/telemetry 等节点一致。
  **运行中**把 `/sys/kernel/ai/enabled` 写 0 后，节点保留：读口输出 `state: disabled`，
  写口返回 `-ENODEV`（明确的"未启用"语义，不改任何状态、不报参数错误）。
- **空表快路径**：`ai_lsm_nr_rules == 0` 时所有 hook 仍是原来的单条 atomic 读后立即返回；
  commit 只写同一套 `ai_lsm_rules[]`/计数器，不改变 hook 内逻辑。
- **内存**：新增静态暂存区约 9.2KB（64×136B 规则 + 64×8B 标签赋值），全部在 bss。
- **接口**：无新系统调用；无新 EXPORT；未改 netlink/`/proc/ai/control` 既有格式。

## 9. 限制与后续

1. **app_policy 适配器**：`agent/ai/tools/app_policy.c` 的 `procfs-line-v1` sink 目前是
   "打开-写一行-关闭"且不带 `commit`。按本内核语义（无 commit 即丢弃），需要把
   规则行缓存后一次性写入并以 `commit\n` 结尾；读回解析需跳过 `#`/`key: value` 头（或只取
   `# effective` 段）。这属于用户态改动，本次未碰用户态仓库。
2. **`label <pid> <label>` 是 commit 时尽力应用**：目标 pid 在 stage 与 commit 之间消失时
   不阻塞整批提交，计入 `label_skipped` 并在读口可见；规则表替换本身仍是原子的。
3. **`test` op 别名**：为兼容验收示例 `path /tmp/ test allow`，`test` 被接受为 `any` 的别名。
   若不需要，删掉 `ai_lsm_op_parse()` 中一个 `|| !strcmp(s, "test")` 即可。
4. **单写者批次**：并发写口会得到 `-EBUSY`；设计上规则下发是低频管理操作，单写者足够。
5. **read 口 0600**：读回包含路径策略，按"只对 root 开放"处理（不是 0444）。

## 10. 复现验证

```
qemu-system-x86_64 -m 1024 -smp 1 \
  -kernel ~/linux-6.18.39/arch/x86/boot/bzImage \
  -initrd ~/b117-qemu/initrd.img.gz \
  -append "console=ttyS0 lsm=ai,bpf" \
  -display none -monitor none -serial file:serial.log -no-reboot
```

手工最小验证：

```
printf 'clear\npath /tmp/ test allow\ncommit\n' > /proc/ai/lsm/rules
cat /proc/ai/lsm/rules
printf 'clear\npath /tmp/ bogus allow\ncommit\n' > /proc/ai/lsm/rules   # EINVAL
```
