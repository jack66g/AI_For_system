# W81 V4 应用画像：静态画像 / 动态画像 / 差集风险报告

- 分支：`w81c-appprofile`（基于 `main@53fb137`，未改动 main）
- 日期：2026-11-01
- 交付：3 件工具 + 1 个新通道 + 单元测试 + 证据 + 本报告
- 基线：201 工具 / 20 通道 / 9 域 / seed 218，`run_all` 49/49
- 现状：**204 工具 / 21 通道 / 9 域 / seed 221**，`run_all` **50/50 全绿**

## 1. 三件工具

| 工具 | 风险 | 做什么 |
|---|---|---|
| `app_profile_static` | R / D0 | 静态画像：“它要什么”。ELF 头（类型/架构/PIE/NX/RELRO/解释器，自解析程序头）、`readelf -d` 动态依赖（NEEDED/SONAME/RPATH/RUNPATH/BIND_NOW/TEXTREL）、动态符号概要、`getcap` + `security.capability` xattr（原始十六进制解码）、setuid/setgid、`.desktop`（Exec/TryExec/autostart/沙箱字段）、`dpkg -S` 包来源与版本。 |
| `app_profile_dynamic` | W2 / D2 | 动态画像：“它实际碰了什么”。在现有 workspace（aik-sandbox）内跑一次白名单目标，strace 优先、`/proc` 采样退化，输出 JSON 事件流（file_read/file_write/file_mmap/proc_exec/net_connect/net_listen/net_unix）+ 统计 + warnings/degraded。 |
| `app_profile_diff` | W1 / D1 | 差集报告：“偷偷碰了什么”。静态声明 vs 动态行为，三栏 + 分类封顶的 0-100 风险分 + 放行条件建议。只读，不写 nft、不改权限、不执行策略。 |

组合链：`app_profile_static` → `app_profile_dynamic` → `app_profile_diff`。

## 2. 实现要点

### 2.1 静态画像（`tools/app_profile.c` 第 2 段）

- **绝不用 `ldd`**（会执行加载器）；动态依赖只读 `readelf -W -d` 的文本。
- ELF 头/程序头自己解析（magic、class、endian、e_type、e_machine、e_entry、
  PT_INTERP、PT_GNU_STACK、PT_GNU_RELRO），**readelf 缺失时仍能给出
  PIE/NX/RELRO/架构结论**；`readelf` 只用于 NEEDED/SONAME/RPATH/RUNPATH/
  BIND_NOW/TEXTREL 与 `.dynsym` 概要。
- 文件能力：先读 `security.capability` xattr 并按 `vfs_cap_data` 解码
  （permitted/inheritable → `cap_x=pie` 形式），再跑 `getcap` 做交叉验证；
  ENODATA/EOPNOTSUPP/EACCES 分别给出 `none/unsupported/unknown`。
- `.desktop`：扫描 `/usr/share/applications`、`/usr/local/share/applications`、
  flatpak/snap 导出目录、`$HOME/.local/share/applications`、`$HOME/.config/autostart`、
  `/etc/xdg/autostart`；Exec/TryExec 首 token 基名匹配（跳过 `env FOO=1`），
  收集 `X-Flatpak`/`X-SnapInstanceName`/`X-AppImage-*` 与任意含
  sandbox/bwrap/flatpak/snap 的键。
- 包来源：`dpkg -S <realpath>`；usrmerge 下 `/usr/bin/x` 未命中时自动回退
  `/bin/x`（例如 `ls`），并标注回退来源。版本走
  `dpkg-query -W -f=${Version}`。
- 所有外部命令走有界 `fork/execvp`（无 shell、`LC_ALL=C`、10s 超时、尾部
  256KB 环形缓冲）；缺失工具/非 ELF/目录/脚本/权限不足/不存在一律降级
  或诚实报错，不崩。

### 2.2 动态画像（同文件第 3 段 + `workspace_tools.c` 复用入口）

- 复用 W79 workspace：新增 4 个导出函数
  `ai_ws_ensure / ai_ws_meta_net / ai_ws_destroy / ai_ws_run_argv`，
  `workspace_run` 重构为调用同一个 `ai_ws_run_argv`（行为不变，回归通过）。
  工作区默认名 `appprofile`，不存在时以 **tmpfs** 后端创建（64MB，
  `net=none`），存在则复用（不覆盖）。
- **程序白名单**：只允许系统 bin 目录（`/usr/bin`、`/bin`、`/usr/sbin`、
  `/sbin`、`/usr/local/bin`、`/usr/local/sbin`）下的
  ls/cat/head/tail/wc/sort/uniq/cut/tr/base64/sha256sum/md5sum/stat/file/
  readelf/objdump/nm/strings/grep/tar/curl/du/df/uname/id/whoami/pwd/date/
  true/echo/printf/nproc/arch。
- **参数闸门**：tar 只允许列表模式（`-t/--list`）或 --help/--version，
  拒绝 `x/c/r/u/A/d` 与 `--extract/--create/--delete/--to-command/--transform/
  --use-compress-program/...`；curl 只允许 `--version/-V/--help/-h/--manual`
  （禁 URL、-o/-O/-d/-F/-T/-K）；sort 禁 `-o/--output/--compress-program`；
  date 禁 `-s/--set`；参数 ≤16 项、每项 ≤255 字节、禁控制字符。
- **执行**：目标参数以独立 argv 传入沙盒（`/bin/sh -c <脚本> aikprof <target>
  <ms> <mode> <timeout> <args...>`），**不拼接进脚本文本**，注入面为零。
  脚本自管超时（kill 进程组），外层 `ai_ws_run_argv` 再加 8s 硬上限。
- **文件访问来源**：
  - 首选沙盒内 `strace -f -qq -s 256 -e trace=execve,execveat,open,openat,
    openat2,connect,bind,unlink,unlinkat,rename,renameat,renameat2,mkdir,
    mkdirat,chmod,fchmodat,chown,lchown,fchownat`
    （区分 O_WRONLY/O_RDWR/O_CREAT/O_TRUNC/O_APPEND；失败 open 只计数不产事件）。
  - strace 不可用（命令缺失/无 setsid）→ `/proc/<pid>` 采样：fd 链接 +
    `fdinfo` flags（读写方向）+ `maps`（映射库）+ 子进程树（ppid 上溯 8 层）+
    `/proc/<pid>/net/{tcp,tcp6,udp,udp6}` 按 socket inode 归属。
- 事件去重（同类型+路径/同网络五元组合并计 count），上限 1024 条。
- 输出 JSON 含 `mode/stats/events/output_tail/warnings/degraded`；
  degraded 明确写出：fanotify 未实现、ptrace 开销/时序影响、短命 fd 可能漏采、
  net=none 无外连能力、事件上限、失败 open 计数等。

### 2.3 差集报告（同文件第 4 段）

- 输入：`path` + `dynamic`（`app_profile_dynamic` 的 JSON，≤512KB）。
  **拿静态画像或非 JSON 充当会诚实报错**（缺 events 数组）。
- 三栏：
  - **要的**：ELF/解释器/NEEDED/SONAME/RUNPATH/RPATH/BIND_NOW/TEXTREL/
    文件能力/setuid/setgid/.desktop/包来源。
  - **用的**：实际文件读/写/映射、子进程 exec、网络连接/监听。
  - **偷偷碰的**：动态出现但静态没声明（含间接依赖库、`/etc` 配置读取、
    回环 connect 尝试、未声明子进程、敏感路径、写入），逐项给权重和理由。
- **风险分**：分类封顶（库目录 ≤10、配置读取 ≤15、网络 ≤30、敏感/提权 ≤40、
  写入 ≤50、子进程 ≤20、proc/sys ≤5、其他 ≤10），总分 ≤100；
  等级：0 无风险 / <20 低危 / <50 中危 / <80 高危 / ≥80 严重。
  文本输出附带“分类：库目录 10/10，配置读取 15/15，网络 8/30”式明细。
- **放行条件建议**：网络→nft_intent_compile 白名单（D3 apply）；写路径→
  workspace rw-path 或 W1 租约；敏感/setuid/能力→D3 + 降权；RUNPATH/TEXTREL→
  修正构建；无包归属→要求 sha256/签名；末尾固定声明“只给建议，不执行任何策略”。

## 3. 注册与锚点

6 处接线全部完成：

1. `tools/gen_registry.py`：`CH_APPPROFILE`、3 件工具定义、SUB_MAP
   （sysadmin / sysadmin+sandbox / sysadmin+netsec）、报告通道清单；
2. `tools/tool_registry.h`：`TOOL_CH_APPPROFILE` 枚举 + 注释；
3. `tools/tool_registry.c`：channel 字符串映射 + `channel_str` 数组；
4. `tools/executor.c`：include + `case TOOL_CH_APPPROFILE` 分发 + audit 通道名；
5. `shell/commands/cmd_ask.c`：trace 通道名；
6. `shell/commands/cmd_tools.c`：/tools 通道名。

锚点同步：`EXPECTED_TOOL_COUNT 201→204`、逐名清单 + SHA-256
（`d033d446…6477a`）、`sme-seed 218→221`（tool 204）、`audit_capabilities.py`
的 `EXPECTED_TOOLS/SEED/SHA/CHANNEL_CASE`、6 个 C 测试与
`test_corpus_aliases.py` 的计数口径。主 `Makefile` 与 `tests/Makefile`
源清单同步。

新增文件：
- `agent/ai/tools/app_profile.c`（4000+ 行）
- `agent/ai/tools/app_profile.h`
- `agent/ai/tests/test_app_profile.c`（116 项非 root 检查 + live/证据模式）

修改文件（git 可见 25 个 + 3 个新增，见提交）。

## 4. 测试

`test_app_profile`：
- **非 root（116 checks，零 side effect）**：ELF 枚举、`readelf -d` 解析
  （NEEDED/SONAME/RPATH/RUNPATH/BIND_NOW/TEXTREL/静态链接/垃圾输入）、
  `--dyn-syms` 计数、`dpkg -S`（单包/多包/未命中/错误/垃圾）、`.desktop`
  （引号/`env VAR=` 前缀/TryExec/sandbox 键/不匹配）、`/proc/net` IPv4/IPv6/
  状态/表头/短行、目标与参数白名单（tar/curl/sort/date/控制字符/超 16 项）、
  strace 行解析（execve/open 读写/失败 open/connect/bind/rename/Unix socket）、
  事件去重、真实 `/usr/bin/ls` 静态画像（ELF/依赖/符号/包 coreutils/
  declared）、目录/临时脚本/不存在路径的诚实输出、动态闸门拒绝（rm/URL/
  tar -xzf/缺参/非 root 工作区失败）、差集三栏/风险分/空事件 0 分/畸形 JSON/
  静态画像冒充动态输入、注册表 204 件与 risk R/W2/W1/channel 字符串。
- **--live（root + repo aik-sandbox，122 checks，1 skip）**：真实 workspace
  跑 `/usr/bin/ls -la /usr` 与 `/usr/bin/curl --version`，校验 JSON 事件流
  （libc/libcurl、nsswitch、proc/filesystems）、把 ls 事件流喂给差集报告。

`run_all.sh` 最后 5 行（原文）：

```
PASS tests/test_tls_gateway.py
PASS audit_capabilities --check

SUMMARY: pass=50 fail=0
ALL PASS
```

`audit_capabilities.py --check`（原文）：

```
W75 CHECK PASS
objects=97 read_any=94/97 (96.9%) direct=87 (89.7%) semantic_structured=68 (70.1%) write=67/75 (89.3%) gaps=33 (P0=0 P1=13 P2=15 P3=5 closed=3) tools=204 domains=9 desktop=20 seed=221
```

## 5. 真实样例：`/usr/bin/curl` 三栏报告要点

证据：`~/aikernel-longterm/evidence/w81c/04b-diff-curl.txt`（静态原文
`01-static-curl.txt`，动态 JSON `03b-dynamic-curl.json`）。

**要的（静态声明，6 项）**
- 依赖库 `libcurl.so.4`、`libz.so.1`、`libc.so.6`
- 解释器 `/lib64/ld-linux-x86-64.so.2`；ELF DYN x86-64 PIE=是 NX=开启 RELRO=完全；BIND_NOW

**用的（动态实际，48 文件 / 1 网络）**
- 读 `/lib/x86_64-linux-gnu/libcurl.so.4`、`/lib/x86_64-linux-gnu/libssl.so.3`、
  `/etc/nsswitch.conf`、`/etc/resolv.conf`、`/etc/hosts`、`/usr/lib/.../sasl2/*` 插件
- 网络：`connect 127.0.0.1:53`（systemd-resolved 回环 DNS 的 connect 尝试，
  net=none 下无外连）

**偷偷碰的（动态出现但静态没声明，46 项）**
- `[8] net inet 127.0.0.1:53 — 本机回环 connect 尝试（未声明）`
- `[5] /etc/resolv.conf — 读 /etc 系统配置（非 ELF 声明）`
- `[5] /etc/nsswitch.conf — 读 /etc 系统配置（非 ELF 声明）`
- `[2] 44 个间接依赖库 — 系统库目录下的未声明库（间接依赖或 dlopen）`
  （libssl/libcrypto/libnghttp2/libssh/libgnutls/libsasl2 插件等，均非 curl 直接 NEEDED）

**风险分 33/100（中危）**，分类：库目录 10/10，配置读取 15/15，网络 8/30。
放行条件：网络目标走 nft_intent_compile 白名单（否则保持 net=none）；
未声明只读路径可按 D0/D1 放行，需禁止用 BPF LSM file_open 拦截；
无包归属要求签名（本样例已命中 `curl 7.81.0-1ubuntu1.30`）。

## 6. 证据目录

`~/aikernel-longterm/evidence/w81c/`：

| 文件 | 内容 |
|---|---|
| `01-static-curl.txt` | `/usr/bin/curl` 静态画像原文（ELF/依赖/符号/能力/桌面/包/要的） |
| `02-static-curl.json` | 同上 JSON（含 declared 数组） |
| `03-dynamic-ls.json` | `/usr/bin/ls -la /usr` 动态事件流（strace 模式，8 事件） |
| `03b-dynamic-curl.json` | `/usr/bin/curl --version` 动态事件流（50 事件） |
| `04-diff-ls.txt` | ls 的三栏报告 |
| `04b-diff-curl.txt` | curl 的三栏报告（含风险分/分类明细/放行条件） |
| `05-errors.txt` | 异常输入报错原文：非 ELF 临时脚本、不存在路径、动态白名单拒绝 `rm`、tar 解包参数拒绝 |

生成方式（可复现）：

```
cd ~/aikernel-repo-alpha11/agent/ai/tests
sudo env AIKERNEL_SANDBOX_BIN=$HOME/aikernel-repo-alpha11/agent/ai/aik-sandbox \
  ./test_app_profile --live --emit $HOME/aikernel-longterm/evidence/w81c
```

说明：证据经 `exec_app_profile_channel`（executor 分发的同一入口）直调生成，
未走 LLM `ask` 闭环，避免模型/网络依赖；所有动态执行都在 workspace 沙盒内。

## 7. 没做到 / 已知限制（如实）

1. **fanotify 未用上**：仓库内没有 fanotify/inotify 事件工具（全仓 grep 为零），
   动态文件访问首选沙盒内 **strace（ptrace）**；`/proc` 采样是退化路径。
   ptrace 有开销、可能改变时序；`/proc` 退化会漏采短命 fd（已写入 degraded）。
2. **网络**：`inet_diag` sock_diag 未实现；`net_monitor` 是 rtnetlink
   拓扑事件（链路/地址/路由），不提供每进程连接，因此按 socket inode 从
   `/proc/<pid>/net/*` 归属。`net=none` 下只能看到回环 connect 尝试
   （样例中的 127.0.0.1:53），没有外连；未做真实外连样本（规则禁止）。
3. **沙盒与宿主 /etc 不同**：aik-sandbox 的 /etc 只绑定白名单文件
   （resolv.conf/hosts/nsswitch.conf/证书），**不含 ld.so.cache**，因此
   动态里 `openat("/etc/ld.so.cache")` 全部 ENOENT、只计入失败 open；
   静态画像在宿主上读到的 /etc 与沙盒运行时视图不同。
4. **动态样本仅无害只读程序**：未演示 setuid/文件能力程序、未演示真实
   写 /etc 或外部网络（铁律禁止）。这些分析路径由单元测试的合成事件覆盖，
   未经真实高危样本验证。
5. **.desktop**：curl/ls 均无匹配 .desktop；解析逻辑用合成 fixture 测过，
   但证据里没有真实命中样本（未找到合适的系统程序）。
6. **工作区依赖**：动态画像需要 root + 与仓库匹配的 aik-sandbox。L1 上
   `/usr/local/bin/aik-sandbox` 是 10 月 8 日旧版，不支持 W79 的
   `--backing/--net` 参数；证据用 `AIKERNEL_SANDBOX_BIN` 指向仓库构建的
   `agent/ai/aik-sandbox`。生产部署需同步安装新 aik-sandbox。
7. **风险分是启发式**：分类封顶阈值（10/15/30/40/50/20/5/10）与权重是
   经验值，不是策略引擎；`app_profile_diff` 只出建议，未接任何自动执行。
8. **statx/access 等元数据访问未追踪**：strace 只抓 open/openat/execve/
   connect/bind/rename/unlink/mkdir/chmod/chown，纯 stat 访问不入事件。
9. **dpkg -S usrmerge**：`/usr/bin/ls` 需回退 `/bin/ls` 才能命中 coreutils；
   已实现回退并标注，但依赖 dpkg 数据库存在。
