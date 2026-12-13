# W82-WSBACKEND — V1.8：把 aik-sandbox 收敛为 workspace 的一个 backend

- 分支：`w82e-wsbackend`（基于 `main` = `8a05454`，不改 main）
- 日期：2026-11-01
- 环境：L1 `⟨USER@HOST-1⟩`，宿主 Ubuntu / Linux 6.8.0-138-generic（非 AIKernel 内核）
- 基线：226 工具 / 25 通道 / 9 域 / seed 243，`run_all` 57/57
- 结果：`run_all` **58/58 ALL PASS**（新增 1 件测试），live 24/24 + 20/20 + 28/28

---

## 0. 结论摘要

| 项 | 之前 | 之后 |
|---|---|---|
| 隔离实现 | 两套并行：`sandbox_*`（aik-sandbox 自己的状态/销毁）与 `workspace_*`（loop+ext4+cgroup+net） | **一套生命周期**：zone = `backing=tmpfs` 的 workspace，aik-sandbox 只做 tmpfs 根 + pivot_root 执行后端 |
| 元数据 | sandbox 侧 `/sandbox/<name>` 目录 + 自有 meta；workspace 侧 `<WS_ROOT>/<name>.meta` | 统一 `<WS_ROOT>/<name>.meta`（`backing=tmpfs|disk`），cgroup/产物/状态目录同名同源 |
| 销毁 | `sandbox destroy` 与 `workspace_destroy` 两条 | **唯一实现** `ws_destroy_impl()`；sandbox_destroy / workspace_destroy / ai_ws_destroy 全部走它 |
| 子进程采集 | `sb_spawn_capture`（executor）+ `ws_spawn_capture`（workspace）两份 | **一份** `ai_ws_spawn_capture()`（setsid + 环形尾部 + 超时/取消 SIGKILL 全组 + 环境注入） |
| run 参数面 | sandbox 侧直接拼 `aik-sandbox run`，workspace 侧自己拼 | **一份** `ws_build_run_argv()`（元数据 → getopt 参数面） |
| 工具数/通道 | 226 / 25 | **226 / 25**（注册表零改动，无新增工具） |

`sandbox_*` 四件工具保留、schema 未改、输出前缀与关键语义不变；内部改为「翻译参数 + 委托」workspace backend，没有第二份生命周期逻辑。

---

## 1. 背景问题（双轨）

改前：

- `sandbox_*`：executor 直接 `fork/exec aik-sandbox create|destroy|status`，状态在 `/sandbox/<name>` 与 aik-sandbox 自有 meta 里；销毁语义、错误语义、产物清理都在沙盒二进制侧。
- `workspace_*`：W79/W81 的 loop+ext4 持久盘 + cgroup + net=veth，元数据在 `/var/lib/aikernel/ws/<name>.meta`，销毁在 `ws_cmd_destroy()`。

同一个"隔离区"概念有两套生命周期 → 两套销毁、两套残留面、两套错误语义。V1.8 把前者变成后者的一个 backend。

（注：`workspace_create` 的 `backing=disk|tmpfs` 参数面在 W79/W81 已存在，本次不再新增字段，只把 sandbox 通道收口到它，并补齐单一口径。）

---

## 2. 设计

### 2.1 单一真相

```
sandbox_create ──翻译──► workspace_create{backing=tmpfs, net=host}
sandbox_destroy ─翻译──► workspace_destroy
sandbox_spawn  ─翻译──► ai_ws_zone_run（= ws_build_run_argv + ai_ws_spawn_capture）
sandbox_status ───────► ai_ws_zone_status（workspace 元数据区表 + aik-sandbox status 原文）
```

- **元数据**：只写 `<WS_ROOT>/<name>.meta`（原子替换）。
- **cgroup**：`<CG_ROOT>/aik-sandbox/<name>`，由 aik-sandbox 按 workspace 下发的限额创建，workspace 负责回收。
- **销毁**：`ws_destroy_impl()` 一个函数：后端回收（`aik-sandbox destroy`，无条件幂等）→ 解 loop → 删镜像/元数据 → 拆网络 → B-109 空产物目录清理。`workspace_destroy`（JSON 面）与 `sandbox_destroy`（区名面）只是它的两个入口。
- **残留扫描口径一致**：两边都以「元数据 + `/sandbox/<name>` + cgroup 目录 + 镜像 + 产物目录 + loop + netns」为准。
- **持久盘保护**：同名 `backing=disk` 工作区存在时，`sandbox_create` 拒绝覆盖、`sandbox_destroy` 拒绝删除；无元数据但留着实镜像时也拒绝覆盖。

### 2.2 区名 → 工作区名（历史兼容的关键）

| 区名长度 | 工作区名 | 说明 |
|---|---|---|
| 1–32 | 与区名相同 | 历史行为逐字保留（`/sandbox/<name>` 目录名不变） |
| 33–64 | `"<区名前 23 字符>-<fnv32:08x>"`（32 字符） | 确定性映射；元数据写 `alias=<原区名>`；create/run/destroy 走同一映射；销毁时若 `/sandbox/<原区名>` 仍存在（V1.8 前建的），按原名再交给同一个后端回收，避免升级后清不掉 |

workspace 名上限 32 是不可改的既有契约（`test_workspace` 断言 33 字符拒绝），所以用短名映射而不是放宽上限。

---

## 3. 参数映射表（aik-sandbox 选项 → workspace 字段）

| aik-sandbox（getopt / env / 子命令） | workspace schema 字段 | sandbox_* 侧取值 |
|---|---|---|
| `create <name>` / `run <name>` / `destroy <name>` 位置参数 | `name` | 区名 → 工作区名（见 2.2） |
| `--backing=tmpfs` | `backing="tmpfs"` | **固定**（sandbox_create 只建 tmpfs 后端） |
| `--backing=disk:<image>` | `backing="disk"`（镜像路径由工具生成 `<WS_ROOT>/<name>.img`） | 不暴露 |
| `--disk-size-mb N` | `size_mb`（16–8192） | 不暴露（tmpfs 不需要） |
| `--cpus N` | `cpu_max`（0–64） | 不暴露 → 元数据默认 1.00（= aik-sandbox 默认） |
| `--mem-mb N` | `mem_max`（0–1048576） | 不暴露 → 默认 1024 |
| `--pids N` | `pids_max`（0–4000000） | 不暴露 → 默认 256 |
| `--net none` | `net="none"` | 不暴露 |
| `--net host` | `net="host"` | **固定**（与 W42 "网络保留"默认一致） |
| `--net join:<ns>` | `net="veth"`（workspace 自建 `aikws-<name>` netns + veth + 默认拒出站 nft） | 不暴露 |
| `--ro-path P`（可重复） | `ro_paths[]`（≤16） | 不暴露（空） |
| `--rw-path P`（可重复） | `rw_paths[]`（≤16） | 不暴露（空） |
| `--no-cgroup` | —（无对应） | workspace 恒启用 cgroup v2，不提供关闭开关 |
| `--keep` | —（无对应） | `workspace_run` 无 keep 语义 |
| `status` 子命令 | `workspace_list` 的 tmpfs 子集 | sandbox_status = 统一区表 + `aik-sandbox status` 原文 |
| `export <name> <src> <dest>` | —（未包装） | 仍直接使用 aik-sandbox export |
| env `AIKERNEL_SANDBOX_CPUS/MEM_MB/PIDS/NET/NO_CGROUP` | —（工具不用 env 当参数面） | 工具总是显式传参，显式优先 |

工具 schema → backend 翻译：

| 工具 / 字段 | 翻译结果 |
|---|---|
| `sandbox_create.name` | `workspace_create{name=mapped, backing=tmpfs, net=host}` |
| `sandbox_destroy.name` | `workspace_destroy{name=mapped}`（唯一销毁实现） |
| `sandbox_status {}` | `ai_ws_zone_status()`：元数据 tmpfs 区表 + 后端 status 原文 |
| `sandbox_spawn.name` | 区（工作区）名 |
| `sandbox_spawn.task` | 区内命令 `ai -p <task>` |
| `sandbox_spawn.model` | `AIKERNEL_SANDBOX_MODEL`（原样，仅跟踪；行为不变） |
| `sandbox_spawn.max_seconds` | run 超时（1–900，超时 SIGKILL 全组） |
| `AIKERNEL_TOOLS_JSON` 注入 | 保持（经 `extra_env` 交给统一采集实现） |

---

## 4. 代码改动

| 文件 | 改动 |
|---|---|
| `agent/ai/tools/workspace_tools.h` | +44：V1.8 zone API（`ai_ws_zone_name/create/destroy/status/run`）与统一采集 `ai_ws_spawn_capture` 声明；`ws_meta` 增 `alias` |
| `agent/ai/tools/workspace_tools.c` | 主体：`ws_meta.alias` 读写；`ws_spawn_capture` 收敛为 `ai_ws_spawn_capture` 的薄封装；新增统一采集实现；新增 `ws_build_run_argv`（run 参数面唯一翻译）；`ws_cmd_destroy` 拆出 `ws_destroy_impl(name,out,bin_tail)`（唯一销毁实现，后端回收改为无条件幂等调用）；新增 zone 适配层（名称映射、建区、销毁、状态、执行）与持久盘保护 |
| `agent/ai/tools/executor.c` | 删除 `sb_spawn_capture`（-159 行）；`sandbox_status/create/destroy` 改为调用 workspace backend（保留 TR_SB_* 文案、W69 跨区销毁防护、非法名拒绝）；`sandbox_spawn` 改走 `ai_ws_zone_run`（外层 run 参数由 workspace 翻译，采集/超时/取消复用同一实现） |
| `agent/ai/tests/test_workspace_backend.c` | 新增：非 root 单测 37 项（名称映射/建区元数据/run 参数面/单一销毁/持久盘保护/历史长名/状态视图/取消采集）+ `--live` 真机 24 项 |
| `agent/ai/tests/test_sandbox_tools.c` | +16 行：仅新增 4 个 env 指向临时目录（workspace 根/沙盒基/产物根/cgroup 根），**断言与期望值一条未改** |
| `agent/ai/tests/Makefile` | 新增 `test_workspace_backend` 目标并加入 `TESTS` |
| `agent/ai/tests/run_all.sh` | 测试列表加入 `test_workspace_backend`（57 → 58） |

`agent/ai/sandbox/aik-sandbox.c` **未改**（只作为 tmpfs 后端被执行）。

---

## 5. 行为差异（诚实清单）

1. **33–64 字符区名**：工具面名字不变，但宿主 `/sandbox` 目录名变成短名（元数据 `alias` 记原名）。V1.8 前建的同名老区在首次 destroy 时按原名兜底回收。
2. **create 失败不再谎报成功**：旧实现在后端 exit≠0 时仍输出 `TR_SB_CREATED`；现在返回 ERROR 且 `ok=0`。
3. **sandbox_status 输出**：新增「workspace tmpfs 后端区表」头部，`aik-sandbox status` 原文保留在末尾（既有断言只做包含匹配，全绿）。
4. **同名持久盘保护**：`sandbox_create`/`sandbox_destroy` 对 `backing=disk` 的同名工作区拒绝操作（旧实现会覆盖/不涉及）。
5. **销毁更彻底**：后端回收改为无条件幂等调用（旧实现只在 `/sandbox/<name>` 或 cgroup 目录存在时才调）。
6. **非 root 单测**：`test_sandbox_tools` 增加了 4 个 env 指向临时目录（新逻辑确实会写状态根），断言零改动。

---

## 6. 测试与实测

### 6.1 run_all（权威门禁）

```
$ cd ~/aikernel-repo-alpha11/agent/ai && bash tests/run_all.sh
...
PASS tests/test_tls_gateway.py
PASS audit_capabilities --check

SUMMARY: pass=58 fail=0
ALL PASS
```

`audit_capabilities --check` 原文：

```
W75 CHECK PASS
objects=97 read_any=94/97 (96.9%) direct=87 (89.7%) semantic_structured=68 (70.1%) write=67/75 (89.3%) gaps=33 (P0=0 P1=13 P2=15 P3=5 closed=3) tools=226 domains=9 desktop=20 seed=243
```

工具数 226 → 226；通道 25 → 25；域 9；seed 243（注册表零改动）。

### 6.2 五条实测（命令 + 关键输出）

**① tmpfs backend 能建、能跑、能销毁，零残留**

```
$ cd agent/ai/tests
$ sudo env AIKERNEL_SANDBOX_BIN=../aik-sandbox ./test_workspace_backend --live
ok LIVE-1 sandbox_create 建 tmpfs backend
ok LIVE-1 元数据落 workspace 根且 backing=tmpfs
ok LIVE-1 后端挂载点 /sandbox/<zone>~t 就绪
ok LIVE-1 cgroup 由统一路径创建
ok LIVE-2 tmpfs 区能跑命令（uid=0、可写根、宿主 /var 不可见）
ok LIVE-3 workspace_create backing=tmpfs 可建
ok LIVE-3 tmpfs 工作区能跑命令
ok LIVE-6 sandbox_destroy 委托同一条销毁路径
ok LIVE-6 zone 元数据无残留
ok LIVE-6 /sandbox 区目录无残留
ok LIVE-6 cgroup 无残留
ok LIVE-6 空产物目录已按 B-109 清理
ok LIVE-6 区锁文件无残留
SUMMARY(live): 24 checks, 0 failed
```

**② backing=disk 旧行为不变（loop+ext4、持久、跨调用）**

```
$ sudo env AIKERNEL_SANDBOX_BIN=../aik-sandbox ./test_workspace_backend --live
ok LIVE-4 workspace_create backing=disk 建镜像
ok LIVE-4 盘内写文件
ok LIVE-4 跨调用读回（disk 持久化行为不变）
ok LIVE-6 disk 销毁
ok LIVE-6 disk 镜像已删
ok LIVE-6 无 loop 残留

$ sudo env AIKERNEL_SANDBOX_BIN=../aik-sandbox ./test_workspace --live
LIVE SUMMARY: 20/20
```

**③ sandbox_* 全量回归**

```
$ ./test_sandbox_tools          → test_sandbox_tools: ALL PASS
$ ./test_sandbox_programming    → PASS（run_all 内）
$ ./test_workspace              → SUMMARY: 41 checks, 0 failed
$ ./test_workspace_net          → SUMMARY: 52 checks, 0 failed
$ bash tests/run_all.sh         → SUMMARY: pass=58 fail=0 / ALL PASS
```

**④ 销毁后残留扫描（loop / cgroup / mount / 状态目录 / tmpfs backend）**

```
$ ls -la /var/lib/aikernel/ws      → 只有 . 与 ..（空）
$ ls -la /sandbox                  → 只有 . 与 ..（空）
$ ls /sys/fs/cgroup/aik-sandbox    → 只剩父级控制文件，无 per-zone 目录
$ grep -c "aikernel\|sandbox" /proc/mounts → 0
$ sudo losetup -a | grep var/lib/aikernel → （无）
```

另有 live 断言：`/var/lib/aikernel/ws/<name>.meta`、`/sandbox/<name>`、cgroup 目录、产物目录、`.lock` 全部不存在。

**⑤ 双 backend 同跑（一个 disk + 一个 tmpfs）**

```
ok LIVE-5 双 backend 同跑互不影响（disk + tmpfs）
# 同一时刻：w82edisk<pid>（loop+ext4，跨调用持久）
#           w82ezone<pid>（tmpfs 后端，命令可执行）
# 两者各自销毁、各自零残留
```

### 6.3 其他回归

```
$ sudo env SB_BIN=../aik-sandbox W64_BASE=/sandbox W64_ART=/tmp/w64-artifacts bash sandbox/tests/run.sh
RESULT: PASS=110 FAIL=2 SKIP=0
FAIL: /proc/ai 在新 procfs 上可见
FAIL: /sys/kernel/ai 在新 sysfs 上可见
```

这 2 条断言依赖 AIKernel 内核（`/proc/ai`、`/sys/kernel/ai`），本机是 Ubuntu 6.8 内核；`aik-sandbox.c` 本次未改，属环境性既有失败。

---

## 7. 没做到 / 已知限制

1. **`sandbox_spawn` 未做真 LLM 端到端**（需要模型服务）：超时击杀、取消、参数组装、受限工具表注入由 `test_sandbox_tools`（mock 后端）与 `test_workspace_backend`（采集取消）覆盖；真机上只验证了 `workspace_run` 的同类执行路径。
2. **`aik-sandbox export` 未纳入 workspace 包装**（不在本次收口范围）。
3. **`--no-cgroup` / `--keep` 无 schema 对应**：workspace 恒用 cgroup；`workspace_run` 无 keep 语义。已在映射表标注。
4. **首次 `test_workspace --live` 出现一次 loop 挂载 EIO（18/20）**：紧随其后重跑 20/20，且与 backend live 背靠背连跑两次仍 20/20。宿主存在 W79 遗留的 deleted loop18，判定为 loop 设备瞬时状态；改动代码中未找到关联路径（`aik-sandbox.c` 未改，loop 逻辑未触碰）。如实记录，不掩盖。
5. **>32 字符区名的宿主目录名变化**（见 5.1）——工具面兼容，物理面改名。
6. **本机为 Ubuntu 内核，非 AIKernel 6.18.39**；内核侧能力（`/proc/ai` 等）未在本次验证。
7. **部署注意**：本机 `/usr/local/bin/aik-sandbox` 仍是 10 月 8 日构建（不支持 `--backing`）。本次所有 live 证据均以 `AIKERNEL_SANDBOX_BIN=../aik-sandbox` 指向仓库内构建产物；生产安装需同步更新该二进制（W79 起即有此依赖，非本次引入）。
8. **远端未推送**：只做了本地分支提交（`w82e-wsbackend`），`main` 保持 `8a05454` 未动。

---

## 8. 复现

```bash
cd ~/aikernel-repo-alpha11
git checkout w82e-wsbackend

# 构建（串行）
cd agent/ai && flock /tmp/aik-build.lock -c "make -j1"
cd tests && flock /tmp/aik-build.lock -c "make -j1"

# 全量门禁
cd agent/ai && bash tests/run_all.sh          # 期望 58/58

# 真机（root）
cd agent/ai/tests
sudo env AIKERNEL_SANDBOX_BIN=../aik-sandbox ./test_workspace_backend --live   # 24/24
sudo env AIKERNEL_SANDBOX_BIN=../aik-sandbox ./test_workspace --live           # 20/20
sudo env AIKERNEL_SANDBOX_BIN=../aik-sandbox ./test_workspace_net --live       # 28/28
```

证据目录：`~/aikernel-longterm/evidence/w82e/`
