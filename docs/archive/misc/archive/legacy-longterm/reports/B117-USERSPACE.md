# B-117 用户态：app_policy 批量 + commit

- 分支：`b117-userspace`（从 main `e79dc97` 拉出，未动 main）
- 提交：`61b5708 B-117 用户态：app_policy 下发改为整批 write + commit`
- 日期：2026-11-01
- 证据目录：`~/aikernel-longterm/evidence/b117-user/`

## 1. 背景：新内核语义（已按 ai_lsm b117 补丁逐行核对）

`/proc/ai/lsm/rules`（0600，root）：

```
clear                          # 清空本批次暂存区（不动生效表）
path <prefix> <op> <allow|deny>
label <label_id> <op> <allow|deny>
pid <pid> <op> <allow|deny>
commit                         # 用暂存区整体替换生效表
```

关键约束（决定了用户态必须整批写）：

- 暂存区是**全局单写者**：本批次第一条命令认领，`release`/close 即清空并释放；
  **没有 commit 就 close → 整批丢弃**。所以逐行 `open→write→close` 一条规则
  也提交不上（旧 `apol_node_add` 正是这样，在新内核上必然永远失败）。
- 任一行非法 → 整批 `-EINVAL`，暂存区 `poisoned`（须重新 `clear`）。
- 超过 64 槽 → `-ENOSPC`，绝不截断。
- 运行时总闸关闭 → `-ENODEV`；单次 write > `AI_LSM_RULES_WRITE_MAX`(16384) → `-E2BIG`。
- 读回是 "rules v1" 文本：头部 `state:/lsm:/version:/effective:/staged:/commits:`
  等统计行 + `# effective` 分区（生效表规则行）+ `# staged` 分区。

## 2. 改了哪些文件

| 文件 | 改动 |
| --- | --- |
| `agent/ai/tools/app_policy.h` | 新增 `APOL_NODE_BATCH_MAX(16384)`；`struct apol_node_sink_ctx` 增加 16KB 批次缓冲（`batch/batch_len/batch_rules`）；导出批次构造 API 与 `apol_rule_line()`、`apol_node_errno_text()` |
| `agent/ai/tools/app_policy.c` | 重写 `apol_node_*` 注入后端：add 只追加缓冲，readback/restore 一次 write 下发整批；快照回灌只取 `# effective` 分区；读回校验兼容内核行协议；`apol_apply_run` 增加 64 槽入口护栏 |
| `agent/ai/tests/test_app_policy.c` | 新增 `test_node_batch()`（B-117 段落）：整批形状/单次 write/单次 open/空策略/65 条/16384 字节/快照恢复整批/errno 人话；`--emit` 落盘实际批次原文 |

保持不变的：`struct apol_sink` 的 snapshot/clear/add/readback/restore 形状，
`apol_apply_run` 的状态机顺序（快照 → 下发 → 读回 → 失败回滚）。

### 写入路径（核心）

```
apol_apply_run
  sink->snapshot   读节点（真内核读回文本原样保存）
  sink->add x N    只 apol_node_batch_push() 追加到 ctx->batch，无 IO
  sink->readback   apol_node_batch_commit()：一次 open→write→close
                   写入 "clear\n" + 规则行… + "commit\n"，再读回生效表
  任一步失败        sink->restore：begin + 回灌快照规则行 + 一次 write 整批
```

- 空策略：`apol_node_batch_commit()` 直接写 `"clear\ncommit\n"`（13 字节），
  绝不空写；这也是"恢复到一个原本为空的有效表"的路径。
- 超限：在本地 `apol_node_batch_append()` 就报错。**不分片**（暂存区跨 open
  会丢，分片必然丢前半批），也不截断。
- 快照恢复：真内核读回带 `# effective`/`# staged` 分区，只回灌 `# effective`
  里的规则行；`state:/effective:/commits:` 这类统计行回灌会被判非法行并污染
  整批。没有分区标记（单测/自产行协议）时按整份非 `#` 行回灌。
- 读回校验：同时认 `path:<前缀>:<op>:<allow>`（单测后端）与内核原文
  `path <前缀> <op> <allow|deny>`（真节点，按整行精确匹配）。旧实现只认前者，
  对真内核读回永远失配 → 每次都回滚，这次一并修掉。

## 3. 实际写出的批次原文

`apol_apply_run` 成功路径（策略 2 条规则，75 字节）：

```
clear
path /usr/bin/demo file_exec allow
path /etc/ file_read allow
commit
```

空策略（13 字节）：

```
clear
commit
```

快照恢复（内核读回格式 "# effective" 两条 → 重新整批，70 字节）：

```
clear
path /old/a/ file_read allow
path /old/b/ file_exec deny
commit
```

（三份原文在证据目录：`b117-batch-applied.txt`、`b117-batch-empty.txt`、
`b117-batch-restore.txt`；`cat -A` 已确认每行以 `$` 结尾、无多余空白。）

## 4. 错误映射表（`apol_node_errno_text()`）

| errno | 人话 |
| --- | --- |
| EINVAL | `-EINVAL：内核拒绝了整批（某行非法），暂存区已标脏，须重新 clear 后整批重下` |
| ENOSPC | `-ENOSPC：超过内核 64 槽上限，整批未生效（内核绝不截断）` |
| ENODEV | `-ENODEV：AI 运行时总闸关闭（ai.enabled=0），规则注入未启用` |
| E2BIG | `-E2BIG：单批超过内核 16384 字节上限，请减少规则` |
| EPERM / EACCES | `-EPERM/-EACCES：权限不足（节点 0600，需 root/CAP_SYS_ADMIN）` |
| EBUSY | `-EBUSY：暂存区被另一写者占用（另一进程持有本批次），稍后重试` |
| ENOENT | `-ENOENT：注入节点不存在（内核未提供 /proc/ai/lsm/rules）` |
| EISDIR | `-EISDIR：注入节点路径是目录，不是可写规则节点` |
| ENOMEM / EFAULT | 内核内存不足 / 内核拷贝批次缓冲失败 |
| 其他 | `strerror(err)（errno=N）` 兜底 |

另外两条**本地**人话（不发内核，避免整批 -ENOSPC / -E2BIG）：

- 第 65 条：`规则超过内核 64 槽上限（已有 64 条，再加 1 条会整批 -ENOSPC）：本工具不静默截断，请减少规则`
- 超 16384 字节：`单批过大（N 字节 > 内核 16384 字节上限）：规则过多，且暂存区跨 open 会丢、不能分片，请减少规则`

## 5. 测试与证据

`test_app_policy`（新增 B-117 段落，共 261 checks）：

```
checks=261 fails=0 skips=0
RESULT: PASS
```

覆盖点：

1. 整批形状：文件内容逐字节等于 `clear\n` + 每条规则一行 + `commit\n`；
   无 `state:`/`path:` 等其他格式残留。
2. 不是每行一次 open：inotify 计到 `writes=1 close_write=1`（逐行下发会是
   `writes=N`）；另用 4000 字节哨兵钉住"整批在 offset 0 连续覆盖、哨兵尾原样
   保留"（旧实现无 `O_APPEND/O_TRUNC`，每行从 offset 0 覆盖，文件只会剩最后
   一行）。注：`opens` 事件数受 fsnotify 合并影响（相邻同 mask 的 `IN_OPEN`
   会合并，实测"快照读"与"整批写"合成 1 个事件），故 opens 只做区间断言，
   `writes`/`close_write` 是硬证据。
3. 空策略 → `clear\ncommit\n`。
4. 第 65 条规则 → 本地报错且 `batch_rules` 仍为 64（不截断）、节点文件零写入；
   策略 `rule_n=65` → `rule_overflow|...` 在入口拒绝（在 `apol_has_allow_all`
   之前，避免越界遍历）。
5. 超 16384 字节 → `单批过大`，节点文件零写入（分片被明确拒绝）。
6. 回滚/恢复：用真内核读回格式快照（含头部统计 + `# effective` + `# staged`
   的任务标签行）→ 模拟下发失败 → `restore` 一次 write 写出
   `clear + /old/a/ + /old/b/ + commit`，`state:` 行被过滤、暂存的 `/new/`
   规则被丢弃；inotify `writes=1 opens=1`。
7. errno 人话：映射表逐项断言 + 端到端 `-ENOENT`（节点不存在）、`-EISDIR`
   （节点是目录）、`-EPERM/-EACCES`（只读节点，非 root；root 时 SKIP）。

`run_all` 末尾 5 行：

```
PASS tests/test_tls_gateway.py
PASS audit_capabilities --check

SUMMARY: pass=59 fail=0
ALL PASS
```

`audit_capabilities.py --check` 原文：

```
W75 CHECK PASS
objects=97 read_any=94/97 (96.9%) direct=87 (89.7%) semantic_structured=68 (70.1%) write=67/75 (89.3%) gaps=33 (P0=0 P1=13 P2=15 P3=5 closed=3) tools=230 domains=9 desktop=20 seed=247
```

（230 工具 / 9 域 / seed 247，与基线一致；通道数与工具面未改动。）

## 6. 没做到 / 边界诚实

- **没有真内核端到端跑过 apply**：本机 LSM 列表无 `ai`，`app_policy_apply` 仍
  在第二道闸 fail-closed（工具级测试照旧断言拒绝并列出实际 LSM）。批次协议
  是对着 b117 补丁源码（`ai_lsm_rules_write/format`）逐行对齐的，不是瞎猜；
  真正写 `/proc/ai/lsm/rules` 的联调要在带 ai LSM + b117 内核的机器上做。
- **空策略在 `apol_apply_run` 入口仍被拒**（`empty_policy`）：任务要求"没有
  规则时也要能 clear + commit"在**节点层**已实现（`apol_node_batch_commit()`
  写 `clear\ncommit\n`，恢复空快照也走这条路）；但 apply 状态机的入口护栏
  没放宽（避免"空策略=清空生效表"这种破坏性语义被误触发）。若要开放成显式
  `app_policy_apply --clear`，需要单独的工具参数与确认闸，本次未做。
- 快照分区识别依赖内核的 `# effective` / `# staged` 标记字符串；若内核改文案，
  会被当成"无分区"按非 `#` 行整份回灌，真内核会以 `-EINVAL` 整批拒绝（错误会
  明确上报并触发 rollback_failed，不会静默成功）。已把该行为写进注释。
- `struct apol_node_sink_ctx` 增大 16KB（栈上）；`apol_tool_apply` 的 `nctx`
  因此从 ~0.5KB 变成 ~16.5KB，单次调用的栈开销可接受，但已记录。
- `sink->clear` 语义改为"只清用户态批次缓冲"（内核的 `clear` 在 commit 时随
  整批写出）；`apol_apply_run` 不调用 clear，单测后端也不受影响。
- sink 名字从 `procfs-line-v1` 改为 `procfs-batch-v2`（返回体 `sink` 字段随之
  变化）；没有任何测试/调用方依赖旧名字。
