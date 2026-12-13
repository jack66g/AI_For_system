# W79 棒 1-A：持久工作区 v0

日期：2026-10-31　机器：L1（⟨ADDR-1⟩）　范围：纯用户态，不改内核

## 1. 结论

成了。新增 `workspace` 通道六件工具；`workspace_run` 复用
`aik-sandbox` 的 namespace/pivot_root/ro-bind/capset/cgroup 骨架，把根从
tmpfs 换成 loop 挂载的 ext4 稀疏镜像，跨两次独立调用验证了数据持久；
destroy 幂等且零残留；默认 tmpfs 行为与 `sandbox_*` 四件未变。

## 2. 实现

### 2.1 aik-sandbox 磁盘后端

文件：`agent/ai/sandbox/aik-sandbox.c`

- `:160-166` 新增 `--backing=disk:<image>` 语义与容量常量
  `SB_WS_MIN_MB=16`/`SB_WS_MAX_MB=8192`/`SB_MAX_BINDS=16`。
- `:209-228` `struct sb_config` 增加 backing/image/loop/disk_size_mb +
  ro/rw 路径数组；`struct sb_meta`（`:227-251`）增加
  `backing/image/loop` 三行元数据。
- `:624` `loop_attach()`：优先按 `/sys/block/loop*/loop/backing_file`
  复用已接 loop；否则 `LOOP_CTL_GET_FREE` + `LOOP_SET_FD`
  （不 shell 出 losetup）。两条路径都显式 `LOOP_SET_CAPACITY` 按当前
  文件大小刷新块设备容量（修复 loop 快速复用时首挂 EIO）。
- `:683` `loop_detach_image()`：按 sysfs 反查并 `LOOP_CLR_FD`，幂等。
- `:949` 起 `disk_prepare()`（C6 三段式，验证器 `:847`）：临时名
  `<image>.tmp.<pid>` 建稀疏文件 → loop → `mkfs.ext4` → **验证**
  （`blkid -p` 必须返回 ext4 且 `dumpe2fs -h` 成功）→ 填根骨架 →
  解 loop → 原子 `rename` 到正式名 → 重新接 loop 并刷新 capacity。
  任一步失败：解 loop、删临时镜像、删沙盒目录，明确报错。
- 已有 `<name>.img`：先 `blkid`+`dumpe2fs` 校验；不是 ext4 明确拒绝
  （提示 `workspace_destroy` 清理），绝不静默复用/重新格式化。
  上次 create 被杀留下的 `.img.tmp.*` 会在下次 create 开头解 loop 后清掉。
- `:1646` `sandbox_apply_binds()`：把显式声明的宿主绝对路径 bind 到工作区
  同路径；ro 用 remount RDONLY，rw 用 nodev/nosuid remount。
- `:1718` 子进程第 3 步：`backing_disk` 时
  `mount(loopdev, mnt, "ext4", MS_NOSUID|MS_NODEV)`，否则保持原 tmpfs。
- `:2141` `cmd_create` 调 `disk_prepare`；`:2219` `cmd_destroy` 在回收
  进程/cgroup/挂载后解 loop（镜像不删，归 workspace 工具）。
- `:2439` `cmd_run` 支持命令行 `--backing` 覆盖 / 沿用 create 落盘
  backing / 缺镜像明确失败（不静默退化为 tmpfs）。
- `:2853` usage 补选项说明。

### 2.2 workspace 六件工具

文件：`agent/ai/tools/workspace_tools.c`（新）、`.h`（新）

- `:81` `ai_ws_valid_name`：`[A-Za-z0-9_.-]{1,32}`，并额外拒绝点/横线
  开头与 `..`（比题面正则更严，防路径逃逸）。
- `:108` `ai_ws_valid_size_mb`：16–8192。
- `:251` `ws_meta_write`：`<root>/<name>.meta` 原子写（0600），记录
  backing/image/loop/size/created/label/cpu/mem/pids/net/ro/rw。
- `:410` `ws_image_under_root`：元数据里的镜像路径必须仍在工作区根下。
- `:490` `ws_loop_detach_image`：destroy/quota 的 loop 清理兜底。
- `:513` `ws_spawn_capture`：fork + setsid + 管道环缓冲，超时 SIGKILL
  全组；输出最多 256KB（保留尾部）。
- `:727` `workspace_create`：建根目录 → 调
  `aik-sandbox create <name> --backing=disk:<img> --disk-size-mb ...`
  → 回读 sandbox meta 的 loop → 写 workspace meta。
- `:1039` `workspace_list`：表格 NAME/BACKING/SIZE_MB/USED_MB/
  CREATED/STATUS/LABEL。
- `:1099` `workspace_inspect`：镜像/loop/挂载点/cgroup/限额/label/
  ro/rw/status。
- `:1181` `workspace_run`：读 meta → 组
  `aik-sandbox run <name> --backing=... --cpus/--mem-mb/--pids/--net
  --ro-path/--rw-path -- /bin/sh -c <command>`。退出码语义对齐
  `exec_exec_channel`：非零 → `AI_ERR_API` + `命令退出码 N，输出:`；
  0 → `AI_OK` + `命令执行成功，输出:`；超时 → `AI_ERR_API`。
- `:1319` `workspace_destroy`：先 sandbox destroy（杀进程/收 cgroup/
  卸挂载），确认锁已释放，再解 loop、删镜像、删 meta；全程幂等。
- `:1496` `workspace_quota`（回滚助手 `:1471`）：只扩不缩；离线
  `e2fsck -f -y` → truncate →
  `LOOP_SET_CAPACITY` → `resize2fs`。记录原大小；e2fsck/容量刷新/
  resize2fs 任一失败 → truncate 回原大小 + `LOOP_SET_CAPACITY` 收缩 +
  e2fsck 复核，返回“已回滚到原大小 XMB，原状可用”；只有 resize2fs
  成功才更新 meta。支持 `AIKERNEL_WORKSPACE_RESIZE2FS` 故障注入钩子。
- `:1637` `exec_workspace_channel` 分发。

### 2.3 注册表接线（6 处 + 防呆）

- `tools/gen_registry.py:87` `CH_WORKSPACE`；`:2255-2388` 六件构造；
  `:2391` `workspace_tools()`；`:3551` 追加到装配末尾；
  `:375` SUB_MAP 归属 `sandbox`/`fs`；`:748` `EXPECTED_TOOL_COUNT=188`；
  `:937` 名单末尾追加六件；`:944` SHA-256 回填
  `3e0f97db…5e6f02`（脚本打印的实际哈希）。
- `tools/tool_registry.h:44` 枚举 `TOOL_CH_WORKSPACE`；顶部通道注释同步。
- `tools/tool_registry.c:69` 字符串映射；`:81` `channel_str` 数组按下标
  对齐枚举追加 `"workspace"`。
- `tools/executor.c:70` include；`:5924` `is_exec` 纳入 workspace；
  `:6037` switch case；`:6068` 审计通道名。
- `shell/commands/cmd_ask.c:899`、`cmd_tools.c:35` 补 workspace 名字。
- `tools/audit_capabilities.py:64` EXPECTED_TOOLS=188，`:68` seed=205，
  `:69` kinds tool=188，`:91` CHANNEL_CASE 加 workspace。
- 构建：`Makefile:151` 编入 workspace_tools.c；`tests/Makefile:104/261`
  测试链接；`tests/Makefile:116` test_workspace 目标；
  `tests/run_all.sh:25` 套件登记。
- 计数断言同步：`test_exec_contract.c`、`test_desktop_tools.c`、
  `test_memory_api.c` 182→188；`test_corpus_aliases.py` 199→205、
  182→188。

## 3. 设计取舍

1. **loop 在 create 时常驻，destroy 时解除**：inspect/list 能显示真实
   loop；run 之间不需要重复 attach。镜像本身归 workspace 工具所有，
   `aik-sandbox destroy` 只解 loop 不删数据。
2. **workspace 元数据与 sandbox 元数据分离**：sandbox meta 每次 run 被
   重写，不适合承载工作区拓扑；workspace meta 独立原子写，run 每次从
   它重建 `--ro-path/--rw-path`。
3. **root 骨架在 create 时预置**：ext4 镜像必须先有 `/usr /etc /dev`
   等挂载点；填骨架需要 root，放在 create 的临时挂载阶段，run 阶段只
   幂等补齐。
4. **命令经 `/bin/sh -c` 传入**：workspace_run 是"工作区里的 shell"，
   但 command 只作为 `sh` 的单个 argv，不经过宿主 shell 拼接；宿主侧
   注入面由 name/size/path 校验关闭。退出码语义完全照抄 exec_run：
   非零 = `AI_ERR_API` + `命令退出码 N，输出:`。
5. **quota 前强制 e2fsck，失败自动回滚**：每次 run 的 mount namespace
   退出后 ext4 可能带 journal/dirty 标记，resize2fs 会拒绝；离线
   `e2fsck -f -y` 是标准前置步骤（已挡在线调整）。记录原大小，任一
   步骤失败 → truncate 回原大小 + 收缩 loop capacity + e2fsck 复核。
6. **create 先写临时名再原子改名**：正式 `<name>.img` 只有“已验证
   ext4”这一种形态；崩溃留下的 `.tmp.<pid>` 在下次 create 清掉。
7. **net=veth 未实现**：显式接受但按 `none` 执行，create 输出末尾给出
   NOTE；不假装生效。
8. **name 比题面更严**：除字符集/长度外拒绝点开头、横线与 `..`，
   与 sandbox 的 valid_name 口径一致。

## 4. 验收数字（原始输出摘要）

### 构建（`make -B -j1`）

```
BUILD_RC=0
C warnings: 1
tools/macro_tools.c:638:41: warning: ... [-Wformat-truncation=]
Chinese linker warnings: 14  （7 类 getaddrinfo 静态链接提示 × 2 个二进制）
```

- 新增警告 **0**：唯一 C 警告在未改动的 `macro_tools.c`；14 条中文
  提示均为存量静态链接 getaddrinfo 提示，两个目标各 7 条。
-  touched 文件（aik-sandbox.c / workspace_tools.c / executor.c /
  tool_registry.c / cmd_ask.c / cmd_tools.c）零警告。

### 单测

```
SUMMARY: 41 checks, 0 failed
```

覆盖：name 合法/非法/点开头/`..`/32/33 字符；size 16/8192/15/8193/0/-1；
label；注册表 188 件 + workspace 6 件 + risk R/R/R/W2/W1/W1；
run/inspect/quota 不存在 → `AI_ERR_NOT_FOUND`；create 注入名/size=8 →
`AI_ERR_INVALID_ARG` 且无镜像/无空目录；destroy 不存在 → AI_OK 幂等。

`--live`（root，真 aik-sandbox）新增用例：**20/20**
- create 后无 `.img.tmp.*` 残留；
- `false` → 工具失败 `命令退出码 1`；`true` → 成功；
- 注入失败 resize2fs 后 quota 返回“已回滚到原大小 96MB”，镜像文件
  实测 96MB，inspect 仍 96，随后 `cat /ok96` 成功（原状可用）；
- 预放 64MB 未格式化 `ws-badimg.img`：create 明确拒绝“不是可用 ext4”，
  无 temp/loop/沙盒目录残留。

### 全量

```
SUMMARY: pass=46 fail=0
ALL PASS
SKIP test_sysctl_tools (requires root)
```

基线 45/45 → 46/46（新增 test_workspace）。

### audit

```
W75 CHECK PASS
objects=97 read_any=94/97 (96.9%) ... tools=188 domains=9 desktop=20 seed=205
```

### tmpfs 默认行为回归（真 aik-sandbox，非 mock）

```
create: w79tmp 就绪（... backing=tmpfs ...）
tmpfs-ok
tmpfs           3.9G  8.0K  3.9G    1% /
destroy: w79tmp 已焚毁
LOOP_EMPTY
```

日志：`regression-tmpfs.log`。默认根仍是 tmpfs，未接任何 loop。

### 口径

- 工具总数 **188**（workspace 6；通道计数 17 个字符串，含 workspace）。
- 通道数 **17**（procfs-read…netadmin + workspace）。
- seed 205 = 区头 9 + 单件 188 + 配方 8。
- 受限表仍 7 件 / 57 命令 / 0 W2。

## 5. 实跑证据（L1，sudo -n，日志均在 evidence/w79/workspace/）

1. **create 64MB**：`live-01-create.log`
   `workspace_create: ws-test 就绪`，image=`/var/lib/aikernel/ws/ws-test.img`，
   loop=`/dev/loop18`，cgroup=`/sys/fs/cgroup/aik-sandbox/ws-test`，
   cpu/mem/pids 三项均 `on`。
2. **list / inspect**：`live-02-list.log`（ws-test/disk/64MB/5MB/ready/w79）、
   `live-03-inspect.log`（镜像 exists、loop、挂载点、cgroup、限额、label）。
3. **跨调用持久性**：`live-04-run-write.log` 写 `/data.txt` 成功；
   `live-05-run-read.log` 第二次独立 `workspace_run` 读到 `hello`。
4. **根是镜像**：`live-06-run-rootfs.log`
   `id` = uid=0；`ls /` 有 `lost+found`/`data.txt`；
   `df -h /` 显示 `/dev/loop18 56M ... /`（不是宿主根）。
5. **quota**：`live-07-quota.log` 64→96MB，`live-07b-inspect-96.log`
   显示 `size: 96 MB`。
6. **destroy 幂等**：`live-08-destroy.log` 已清理；
   `live-09-destroy-idempotent.log` 无残留（本就干净，幂等成功）。
7. **回滚演练 A（size=8）**：`live-10-rollback-size.log` +
   `live-10b-rollback-check.log`：明确 `ERROR: 非法 size_mb=8`；
   losetup/镜像/sandbox 目录/cgroup 四项全 NO/empty。
8. **回滚演练 B（run 不存在）**：`live-11-rollback-run.log` +
   `live-11b-rollback-check.log`：`ERROR: 工作区 'ws-noexist' 不存在`；
   无 loop/镜像/空目录。
9. **ro/rw 拓扑**：`live-14-paths.log`：rw_paths 写入出现在宿主
   `/tmp/w79share/out.txt`；ro_paths 写报 Read-only file system。
10. **退出码语义**：`live-10-2-exit1.log`：`false` → 工具失败
    `命令退出码 1，输出:`，harness rc=1；`live-10-3-exit0.log`：
    `true` → `命令执行成功`，harness rc=0。
11. **quota 失败回滚**：`live-11-3-quota-fail.log`：
    `resize2fs ... 失败（exit=1）；已回滚到原大小 32MB，原状可用`；
    `live-11-4-size-check.log` 镜像字节数=33554432（32MB）；
    `live-11-5-inspect.log` 仍 32MB；`live-11-6-still-usable.log`
    `cat /ok` 成功。
12. **已存在未格式化镜像**：`live-12-1-badimg.log` 明确
    `已有镜像 ... 不是可用 ext4 ... 可用 workspace_destroy 清理后重建`；
    `live-12-2-badimg-check.log` temp/loop/沙盒目录全无。
13. **零残留**：`cleanup-check.log`：
    losetup 空、mount 空、`/var/lib/aikernel/ws` 0 文件、
    `/sandbox/ws-*` 0 个、cgroup `ws-*` 0 个。
14. **全量 live 回放**：`live-12-full-replay.log` `LIVE SUMMARY: 20/20`。

证据生成方式：`test_workspace --call <tool> <json>` 直接走
`tool_registry_load` + `tool_executor_run`（真注册表/真 lease 闸门/真
aik-sandbox），不是手工 shell 复刻。

## 6. 没做到 / 偏离设计

1. **net=veth 未实现**：只是接受参数并按 none 跑，create 输出有 NOTE。
2. **label 仅登记**：存 meta、list/inspect 展示；不改 hostname、不参与
   任何策略。
3. **tmpfs backing 不持久**：每次 run 新 tmpfs；工具会明确标注
   `backing=tmpfs`，但持久性承诺只对 disk 成立。
4. **quota 只扩不缩**；需要离线 `e2fsck` + `resize2fs`；运行中拒绝调整。
   失败已自动回滚并复核可用（本轮修复），但缩容仍未实现。
5. **destroy 使用 `LOOP_CLR_FD` ioctl，不是字面调用 `losetup -d`**：
   语义等价（losetup -d 本身也是这个 ioctl），且避免 PATH/命令注入；
   证据用 `losetup -a` 验证为空。
6. **create 中途被 SIGKILL 的残留**：临时镜像/loop 会在**下一次
   create 开头**被清理，最终名永远不会出现未格式化镜像；但没有后台
   reaper，残留会保留到下次 create 或人工 destroy。
7. **destroy 保留产物目录** `/var/ai/sandbox-artifacts/<name>`（sandbox
   既有语义，沙盒产物不随区焚毁）。零残留口径只覆盖
   `/var/lib/aikernel/ws`、loop、mount、/sandbox、cgroup。
8. **单次 run 独占**：同一工作区并发 run 被 sandbox `.lock` 拒绝；没有
   队列/并发调度。
9. **create 幂等但不校验参数**：已存在 meta 时直接返回，size/backing
   与本次请求不同也不改（绝不重新格式化）。
10. **未验证重启后行为**：镜像/meta 在磁盘上，理论上重启后
    `workspace_run` 会重新 attach loop；没有做一次真实 reboot 演练。
11. **live 证据走测试驱动**，不是交互式 `ai` REPL 的 TTY 确认路径；
    W2 确认流程由既有 test_lease_gate/test_sandbox_tools 覆盖。
12. **部署未执行**：L1 的 `/usr/local/bin/aik-sandbox` 仍是 10 月 8 日
    旧版；证据通过 `AIKERNEL_SANDBOX_BIN` 指向仓库内新构建。正式部署需
    `make install-sandbox`。
13. **镜像未加密、未做 ext4 内部配额**（quota=文件大小，不是用户/目录
    级配额）；镜像权限 0600、父目录 0755。
14. **resize2fs 故障注入钩子留在生产代码**：`AIKERNEL_WORKSPACE_RESIZE2FS`
    仅测试用；未设置时走固定候选路径，不读 PATH。

## 7. 留给下一棒的风险

1. 中途 SIGKILL 的临时镜像/loop 会保留到**下一次 create 或 destroy**；
   建议后续加 `workspace doctor/reap` 主动巡检。
2. 每次 run 退出后 ext4 可能需要 journal recovery，quota 已强制 e2fsck；
   频繁 run + 扩容的组合应再压测。
3. resize2fs 自动回滚依赖“失败发生在写入前或写入很少”；若真实
   resize2fs 中途崩溃，truncate 回原大小 + e2fsck 仍可能无法完全恢复。
   生产扩容前建议镜像快照。
4. `workspace_run` 是 W2：非 TTY 无 `-y`/租约时会 CONFIRM_REQUIRED；
   这是既有授权架构，不是缺陷，但上层产品要准备好确认交互。
5. 部署顺序：先 `make install-sandbox`（新 aik-sandbox 必须支持
   `--backing=disk`），再发布新 `ai`；否则 workspace_run 会因旧二进制
   报"未知选项 --backing"。
