# W80 内核侧（2-A）实施报告

- 日期：2026-10-31
- 环境：L1 `⟨USER@HOST-1⟩`，内核树 `~/linux-6.18.39`
- 约束遵守：未跑整核 `make`（仅 `make -j1 <单目标>`）；未动 `~/aikernel-repo-alpha11`；未连生产 VM；未 git commit/push
- 证据目录：`~/aikernel-longterm/evidence/w80/kernel-side/`

## 1. 结论

**成（3 个任务全部落地；2 处与任务书假设/措辞不同，已用实测证据说明；修复后的整核 qemu 验证依赖 2-C 构建棒）**

- 任务一 config：与预期完全一致，8 个新增 `=y`，0 个被关掉。
- 任务二 LSM：per-task 工作区标签（LSM blob）、`sec.ws_label` ACT 参数、`/proc/ai/ws_labels` 只读查询、三维规则（pid > label > path_prefix）、3 个新 hook 全部实现并单目标编译通过。
- 任务三 B-097：**根因不是 `ordered_lsm_parse` 的令牌循环，而是 `MAX_LSM_COUNT` 没有把内核内建的 `ai` LSM 计入**；令牌循环本身是正确的。已在 `include/linux/lsm_count.h` 修复（`security/security.c` 保持与上游逐字节一致），并用旧 #60 内核 qemu 复现 + 目标文件尺寸证明。

## 2. 任务一：config 解锁（实测）

在 `.config` 上执行：

```sh
cp .config /tmp/config.pre-w80
./scripts/config --file .config --enable OVERLAY_FS --enable NETFILTER_ADVANCED \
  --enable NETFILTER_NETLINK_QUEUE --enable BPF_LSM --enable CGROUP_BPF
make olddefconfig
```

结果（`diff -u /tmp/config.pre-w80 .config`，见 `config-w80.diff`）：

- 新增 `=y` 共 **8 个**：
  1. `CONFIG_OVERLAY_FS=y`
  2. `CONFIG_OVERLAY_FS_REDIRECT_ALWAYS_FOLLOW=y`
  3. `CONFIG_NETFILTER_ADVANCED=y`
  4. `CONFIG_NETFILTER_NETLINK_QUEUE=y`
  5. `CONFIG_NF_CT_PROTO_SCTP=y`
  6. `CONFIG_NF_CT_PROTO_UDPLITE=y`
  7. `CONFIG_BPF_LSM=y`
  8. `CONFIG_CGROUP_BPF=y`
- 被关掉/降级：**0**（`-CONFIG_*` 行数 = 0；没有 y→m、m→n、y→n）
- 其它：新增 `# CONFIG_... is not set` 注释行 89 条；删除旧注释行 4 条（即上述 4 个选项由 not-set 翻成 =y 的同一行）；非文件头 diff 行合计 8+89+4 = **101 行**，12 个 hunk。
- 与任务书实测完全吻合。

## 3. 任务二：AI LSM 扩展

### 3.1 任务标签（workspace label）

- 存储：**per-task LSM blob**（`lbs_task`，1 字节），不改 `task_struct` 布局；任务退出时 `task->security` 由 `security_task_free()` 统一释放，无泄漏。
- 继承：新增 `task_alloc` hook，从父任务复制标签；`CLONE_THREAD` 新线程与创建者一致。ACT 设置标签时对**整个线程组**统一写（`for_each_thread`），保证同进程组一致。
- 默认 0 = 无标签；`label 0` 不参与任何 label 规则。
- 仅当 `lsm=` 启用 `ai` 时 blob 偏移才有效（`ai_lsm_init()` 置 `ai_lsm_blob_ready`）。未启用时：设置返回 `AI_ERR_DISABLED`，读取恒 0，pid 规则不受影响。
- 内存代价：启用 ai 后每任务 +8 字节（blob 对齐），file/cred 等其它 blob 不变。

### 3.2 ACT 接口与只读查询

- `sec.ws_label`：`AI_CTRL_F_REAL|TASK|EVENT|IDENT`，范围 0..255，`data[0]=pid, data[1]=label`（走既有 ACT → `ai_policy_execute` → control handler）。
  - `EVENT`：绕过 control handler 对 TASK 参数的“全局 cur 同值去重”（否则同一 label 写给不同 pid 会被误跳过）。
  - `IDENT`：新增标志，跳过 `ai_policy_safety_limit_value()` 的“相对当前值 ±max_impact%”限幅（label 是标识符不是幅度；否则 0→200 会被砍到 127），只保留硬范围 0..255。
- 只读查询：**`/proc/ai/ws_labels`**（0444），格式 `<pid> <label> <comm>`，仅列非 0 标签，覆盖线程组内每个带标签线程。
  - 偏离：没有塞进 `/proc/ai/control`。后者是用户态按行解析的固定格式（name domain=... min/max/current/default，工具面按“27 个参数”描述），追加异形行会破坏既有解析器；故用独立 proc 文件。

### 3.3 规则维度与匹配顺序

规则结构（64 槽，静态 8.5KiB；旧 4.5KiB，增长约 4KiB）：

```c
struct ai_lsm_rule {
    u32 pid; u8 kind; u8 label; u8 op_type; bool deny;
    char path_prefix[64]; char detail[64];
};
```

匹配（严格按任务书）：

1. **pid 精确规则**（旧接口 `ai_lsm_rule_add()`，kind=PID）
2. **label 规则**（kind=LABEL，label 1..255；label=0 不匹配）
3. **path_prefix 规则**（kind=PATH，最长前缀优先）

同级内：`op` 具体 > `AI_LSM_OP_ANY`；平手时 deny 优先（保守）。首个命中的级别决定结果（pid 的 allow 可覆盖 label 的 deny）。

执行语义（明确写清）：

- 旧 pid 规则保持历史语义：`file_open` 上受 `sec.lsm_override` 档位控制（默认 observe 只记录）；`ptrace_access_check`/`task_kill` 历史上不看档位、命中即拦，保持原样。
- label/path 规则是显式工作区策略：命中 deny **立即拦截**（不受 observe 档位影响），否则 W80“内核强制禁网”无法成立。若不希望立即生效，只能暂时不下发 label/path 规则。

规则注入 API（内核侧；与旧 `ai_lsm_rule_add()` 一样没有用户态 ABI，KUnit 覆盖）：

- `ai_lsm_rule_add(u32 pid, bool deny, const char *detail)`（兼容旧）
- `ai_lsm_rule_add_label(u8 label, u8 op_type, bool deny, const char *detail)`
- `ai_lsm_rule_add_path(const char *prefix, u8 op_type, bool deny, const char *detail)`
- `ai_lsm_rule_del(u32 pid)`（旧 pid 规则）/ `ai_lsm_rule_clear()`（全清）/ `ai_lsm_rule_count()`

### 3.4 三个新 hook

| hook | 操作类型 | 覆盖 | 空表快路径 |
|---|---|---|---|
| `socket_connect` | `AI_LSM_OP_SOCKET_CONNECT` | 仅 `AF_INET/AF_INET6`（不波及 AF_UNIX，X11/dbus 可用） | `!ai_lsm_rules_active()` → 0 |
| `socket_sendmsg` | `AI_LSM_OP_SOCKET_SENDMSG` | 同上，覆盖 UDP/DNS 等无 connect 发送 | 同上 |
| `file_permission` | `AI_LSM_OP_FILE_READ/WRITE/EXEC` | 按 label + path_prefix 拦读写执行（用 file 的 `f_path` 做前缀匹配；`inode_permission` 无路径） | 同上 |

- “空规则表零开销”：`ai_lsm_rules_active()` = `atomic_read(&nr_rules) != 0`（任务书允许的快路径形式）。不用 static key 的原因：规则增删可能在任意进程上下文发生，static key 的 inc/dec 可能睡眠，无法与自旋锁保护区原子配对；`atomic_t` 读在 x86_64 是单条 MOV，且无竞态。
- 路径构造只在**确有 path 规则**时做（`atomic_read(&nr_path_rules)`），避免每条 `read()/write()` 都 `d_path()`；无 path 规则时 object_label 退回 dentry 末节名（与旧行为一致）。
- 命中拒绝事件：`ai_telemetry_lsm_deny()`（既有 8.1 事件），payload 带 `pid`/`comm`（既有字段）、`ws=<label>`（av 字段）、路径或 af（object_label，64B）、规则 detail。

## 4. 任务三：B-097 多令牌 `lsm=` 修复

### 4.1 复现（旧 #60 内核，qemu，证据 `qemu-prefix-*.log`）

用现有 bzImage + 自制 initramfs 实测：

```
lsm=selinux,ai → LSMLIST: capability,selinux
  [0.577661] cmdline: out of LSM static calls!?
  [0.607050] LSM: initializing lsm=capability,selinux
lsm=ai,selinux → LSMLIST: capability,ai
  [0.569092] cmdline: out of LSM static calls!?
lsm=ai         → LSMLIST: capability,ai   （单令牌正常）
```

### 4.2 真正的根因

`security/security.c` 的令牌循环没有问题：`strsep` 会处理全部令牌。失败发生在 `append_ordered_lsm()`：

```c
if (WARN(last_lsm == MAX_LSM_COUNT, "%s: out of LSM static calls!?\n", from))
        return;   /* 静默丢弃该 LSM */
```

`MAX_LSM_COUNT` 由 `include/linux/lsm_count.h` 按上游 Kconfig 统计（capability + selinux + ...），**不包含 AIKernel 内建的 `ai` LSM**。本配置（旧 #60）下 MAX=2：capability + 第一个令牌就占满 2 格，第二个令牌必然被丢弃。因此表现为“只认第一个令牌”，与令牌本身无关。

### 4.3 修复

`include/linux/lsm_count.h`：`CONFIG_AIKERNEL_SECURITY` 开启时把 `AIKERNEL_LSM_ENABLED` 计入 `COUNT_LSMS()`，关闭时宏为空（与原生完全一致）。不改解析顺序、不改 `lsm=` 缺省顺序、不改变任何 LSM 的相对顺序。

- 修复后本配置：capability + selinux + bpf_lsm + ai = **MAX_LSM_COUNT=4**；`security/security.o` 的 `lsm_idlist` 尺寸从 24B（BPF_LSM=y、未计 ai 时）变为 **32B** = 4 指针，已用 `nm -S` 证明。
- `lsm=selinux,ai` / `lsm=ai,selinux` / `lsm=ai,bpf` / `lsm=selinux,ai,bpf` 都在 4 格以内，所有有效令牌都会被追加。
- `security/security.c` **未改动**（md5 `dc962e84...`，与 pristine tarball 一致）。原因：静态调用槽位数组大小由 `MAX_LSM_COUNT` 在头文件里决定，只改 security.c 会造成 TU 间结构体尺寸不一致；正确修法只能是补计数。
- 修复后的 qemu `/sys/kernel/security/lsm` 验证要等 2-C 整核构建（本棒不允许跑整核 make）。验证方法见 §8。

## 5. 编译结果（单目标）

命令：

```sh
make -j1 AIKernel/security/ai_lsm.o AIKernel/security/ai_lsm_telemetry.o \
     AIKernel/core/ai_control.o AIKernel/test/ai_control_test.o \
     security/security.o kernel/audit.o security/selinux/hooks.o kernel/bpf/bpf_lsm.o
```

- 8 个目标全部 `CC` 成功：**0 error，0 warning**（内核 `-Werror` 下 warning 即失败）。
- `kernel/bpf/bpf_lsm.o` 在新 `CONFIG_BPF_LSM=y` 下首次编译通过。
- `security/security.o`、`kernel/audit.o`、`security/selinux/hooks.o` 用新的 `MAX_LSM_COUNT=4` 编译通过。
- 日志：`evidence/w80/kernel-side/build-w80-final.log`。
- 另新增 KUnit 覆盖：label/path 规则 add/更新/非法参数/clear、`sec.ws_label` 参数存在性与 REAL|TASK 标志（`AIKernel/test/ai_control_test.c`）。

## 6. 改动清单

| 文件 | 位置 | 内容 |
|---|---|---|
| `~/linux-6.18.39/.config` | 全局 | 8 项新增 `=y`（见 §2） |
| `AIKernel/security/ai_lsm.c` | 54-143 | 工作区标签 blob、继承、get/set |
| 同上 | 218-520 | 三维规则结构/匹配/增删清、atomic 计数、path 计数 |
| 同上 | 644-898 | file_open/ptrace/task_kill 接入三维规则；socket_connect/socket_sendmsg/file_permission 新 hook |
| 同上 | 900-907 | `ai_lsm_hooks[]` 注册 7 个 hook |
| 同上 | 1000-1041 | `/proc/ai/ws_labels` |
| 同上 | 1047-1064 | `ai_lsm_init` 置 blob ready；`DEFINE_LSM(ai).blobs` |
| 同上 | 1114-1155 | `sec.ws_label` apply + 注册 |
| `AIKernel/security/ai_lsm.h` | 58-77 | label/path 上限、`enum ai_lsm_op_type` |
| 同上 | 353-397 / 513-522 | 新 API 与 !SECURITY stub |
| `AIKernel/core/ai_control.h` | 37 | 新增 `AI_CTRL_F_IDENT` |
| `AIKernel/core/ai_control.c` | 168-178 | IDENT 参数只做硬范围限幅 |
| `AIKernel/test/ai_control_test.c` | 217-247 | W80 规则/参数 KUnit |
| `include/linux/lsm_count.h` | 105-142 | AIKERNEL_LSM_ENABLED 计入 MAX_LSM_COUNT（B-097） |

`security/security.c` 无改动（见 §4.3）。

## 7. 没做到 / 偏离设计（诚实）

1. **B-097 的修复位置与任务书假设不同**：任务书说根因在 `security/security.c` 的 `ordered_lsm_parse`；实测根因是 `MAX_LSM_COUNT` 未计 `ai`。已按真实根因修复（`include/linux/lsm_count.h`），并在 §4 给出 qemu WARN 证据与 `lsm_idlist` 尺寸证据。没有为了让文件清单好看而改 security.c。
2. **只读查询落在 `/proc/ai/ws_labels`**，不是 `/proc/ai/control`；理由见 §3.2（避免破坏既有 27 参数行格式）。
3. **label/path 规则立即拦截，不受 `sec.lsm_override` observe 档位影响**；旧 pid 规则保持历史行为（file_open observe / ptrace+kill 命中即拦）。这是为了让“工作区强制禁网”成立，已写进代码注释。
4. **没有新增用户态规则注入 ABI**（只有 `sec.ws_label`）。label/path 规则目前只有内核 API（与既有 `ai_lsm_rule_add()` 一致，KUnit 覆盖）。W80“工作区进程被内核强制禁网”的端到端演示需要主会话决定：补一个 ACT/proc 规则接口，或用 BPF LSM 程序验证。
5. **修复后的 `/sys/kernel/security/lsm` qemu 验证未做**：本棒禁止整核 make，无法产出新 bzImage；只做了修复前复现。2-C 构建后按 §8 一条命令即可验收。
6. **overlay 未写入 `~/aikernel-repo-alpha11`**（任务书禁止动该仓库）：`include/linux/lsm_count.h` 是 overlay 目录的新文件（原 168 文件清单里没有），已按相对路径暂存到 `evidence/w80/kernel-side/overlays/` 并给出 `MANIFEST.append`；AIKernel 源码副本暂存 `evidence/w80/kernel-side/repo-sync/`。需要 2-C/主会话在仓库空闲时合并。
7. `MAX_LSM_COUNT` 从 2（旧 #60）变为 4（+BPF_LSM +ai）后，`struct lsm_static_calls_table` 每个 hook 的槽位 276×32B×2 ≈ **+17.7KiB** 静态数据（其中 ai 计数本身占 1 格 ≈ 8.8KiB）；`kernel/audit.c` 两组 LSM id 数组 +16B。属于可接受开销，但不是零成本。
8. **代码量超出“约 300 行”预估**：`ai_lsm.c` 611→1157 行（+546，含约 200 行中文注释与数据结构说明）；`ai_lsm.h` 487→566（+79）。功能面（标签/blob、三维规则、3 hook、proc、ACT 参数）本身约 450 行代码，其余是注释与 KUnit。
9. **`lsm_idlist` 尺寸口径**：旧 #60（BPF_LSM=n）为 16B（2 指针）；若只开 BPF_LSM 而未计 ai 会是 24B（3 指针）；本修复后为 32B（4 指针），与 `nm -S security/security.o` 实测一致。

## 8. 交给 2-C 构建棒的风险与步骤

1. **整核构建必须重跑**：`.config` 已变（8 项 =y），旧 bzImage #60 与新 config 不一致；`make -jN` 会全量失效 `.ko`（W78 版本号坑），提醒模块一并重编。
2. **新 hook 对所有进程的影响**：
   - `task_alloc`：每次 fork/clone 多一次 1 字节读写（仅 ai 启用时）；
   - `file_open`：ai 启用时本来就有行为模型+遥测；本次只多一次 `atomic_read`（空规则表时）；规则表非空且存在 path 规则时才 `d_path()`；
   - `socket_connect/socket_sendmsg/file_permission`：空规则表时只有 `atomic_read` + 分支，不做路径构造/不扫表；
   - 规则表非空且存在 path 规则时，`file_permission` 每次 read/write 会 `d_path()`（路径规则是 opt-in 的管理策略，代价可接受，但不要给大范围读热路径挂 path 规则）。
3. **blob 大小变化**：ai 的 task blob 在 selinux 之后追加 8B/任务；selinux 的 blob 偏移不变，LSM 排序不变。`task_alloc` 返回 0，不会让 fork 失败。
4. **MAX_LSM_COUNT 容量**：现在是 4（capability+selinux+bpf_lsm+ai）。若 W81 再启用第 5 个 LSM（yama/landlock/…），必须重新确认 `lsm_count.h` 计数；`lsm=selinux,ai,bpf` 正好 4 格。BPF loader 验收时启动参数必须带 `bpf`（例如 `lsm=selinux,ai,bpf`），否则 CONFIG_LSM 里的 bpf 也会因 `lsm=` 覆盖而 disabled。
5. **overlay 落地**（关键，否则干净树重建会丢修复）：
   - 把 `evidence/w80/kernel-side/overlays/include/linux/lsm_count.h` 复制到仓库 `kernel-overlays/include/linux/lsm_count.h`；
   - 把 `overlays/MANIFEST.append` 的 1 行（sha256 `572ba27f...`）并入 `kernel-overlays/MANIFEST.sha256`；
   - AIKernel 的 5 个文件从 `evidence/w80/kernel-side/repo-sync/AIKernel/` 复制回仓库（等另一路用户态 agent 结束）。仓库根 `MANIFEST.sha256` / `SOURCE-MANIFEST.json` 需由仓库 owner 重新生成。
   - 注意：`build/apply-overlays.sh` 只复制 manifest 里列的文件，**不会删除**树里已有的 `lsm_count.h`；但“tar 解压 + apply-overlays”的干净构建必须靠新增的 manifest 行才能带上这个修复。
6. **修复后 qemu 验证命令**（可直接复用暂存的 initramfs）：
   ```sh
   qemu-system-x86_64 -m 1024 -smp 1 \
     -kernel ~/linux-6.18.39/arch/x86/boot/bzImage \
     -initrd ~/aikernel-longterm/evidence/w80/kernel-side/w80-lsm-test-initramfs.img \
     -append "console=ttyS0 panic=-1 lsm=selinux,ai" -nographic -no-reboot
   ```
   init 内已 mount securityfs 并打印 `LSMLIST`；期望 `capability,selinux,ai`（顺序跟随 `lsm=`）。再跑 `lsm=ai,selinux` 期望 `capability,ai,selinux`；两者都不应再出现 `out of LSM static calls`。
7. **label/socket 端到端**：构建后可用 KUnit 验证规则引擎（`sec.ws_label` 参数存在、label/path 规则增删清）。真正的禁网演示需要规则注入路径（见 §7.4），请主会话在 2-C 之前拍板。

## 9. 证据清单（`~/aikernel-longterm/evidence/w80/kernel-side/`）

- `config.pre-w80` / `config.post-w80` / `config-w80.diff` / `olddefconfig-w80.log`
- `build-w80-final.log`（8 目标，0 error 0 warning）
- `qemu-prefix-debug.log` / `qemu-prefix-lsmlist.log`（旧 #60 复现 B-097）
- `w80-lsm-test-initramfs.img`（2-C 验收用最小 initramfs）
- `diff/`（5 个 AIKernel 文件 + lsm_count.h 的 unified diff）
- `overlays/include/linux/lsm_count.h` + `overlays/MANIFEST.append`
- `repo-sync/AIKernel/...`（可直接回填仓库的 5 个源码副本）
