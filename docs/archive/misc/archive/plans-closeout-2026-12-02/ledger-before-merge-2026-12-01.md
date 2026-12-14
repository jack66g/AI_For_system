# 2026-12-01 工程日账（B4 承接 11-30 夜）

## ENG-03 / CON-12 · B4 内核只读面：15 件 typed 工具 + 统一 R 审计 + 三入口

**范围与拍板（B4 规格正本 `work/refactor/.o20a3/b4-build-spec-2026-11-30.md`）**：15 件只读系统工具（service_status、log_query、process_list、disk_usage、pkg_status、session_list、boot_status、firewall_status、time_status、cgroup_status、upgrade_status、conntrack_list、file_hash、policy_status、audit_status）全部实现，统一 `aik-read/1` JSON 信封、固定 argv 宿主只读 exec（无 shell、10s 超时、256KB stdout、输出 6000B 硬上限）、全 R 统一审计与脱敏；`OCC_READ_TOOLS` 默认关，二进制默认零变化；`recall` 单列 `OCC_RECALL_TOOL`（不连带 `task`）；`task` 仍只在 `OCC_ORCH_TOOLS`，留 B5；三入口都置 `OCC_READ_TOOLS=1 OCC_RECALL_TOOL=1`，**不放松 aikdesk 的 systemd 沙箱**；写面/act/confirm/reg/租约全部留 B5；不改内核 ABI、不新开执行通道。

**A 路核心（合并 `aff9351`）**：
- `d17541b` 容量与接线：`OCC_TOOL_DYN_MAX=40`、`occ_tools_need/overflow` fail-closed 回落基础 9 件、recall 单列（ORCH 去重）、read 关闭 known=0/有效风险 W2、统一 R 审计插在 `occ_tool_exec` 的 `w2_done → args_free → t1` 之后、trace 之前（netlink_sense 自审计排除；审计失败不改 rc/text）。
- `cc2286a` 15 件实现（`occ_tools/read_tools.c/h`，5,989 行）：固定 argv + `execv` 绝对路径、无 PATH/shell、`poll` 截止 + 进程组 `SIGKILL`、`O_CLOEXEC`、stdout 256KB、`aik-read/1` 信封、6000B 元素级精确裁剪、字段白名单脱敏、路径/软链拒绝面、错误码诚实；Makefile 链接与 `test_read_tools` 目标。
- `33071bb` 既有测试旗隔离（kernel/lang/netcfg/model/plan）+ 全旗容量用例（31/26/25/24/11/10）。
- 返工 `c328be5`：read_exec EOF 后 waitpid deadline、file_hash realpath 复判、cgroup realpath 边界、log_query file lstat/realpath/O_NOFOLLOW、plan 15 件全放行断言。
- 独立安全复检后返工 `0aafbdc`：service_status `argv[24]` 越界（P0，扩到 32 + `_Static_assert` + 容量守卫）、脱敏授权 scheme/下划线键/JSON 引号键/`--key value`/PEM、空 stdout 归一、裁剪 `data.count/truncated` 一致、cgroup/policy/firewall 假成功、poll 错误路径/stderr 环形尾、test_plan_gate 旗隔离；`ce37044`：PEM 状态对 skip 行推进、`data.count` 仅在裁剪时回填。
- 真机读轮暴露 `policy_status` 与出厂 `aikctl policy get --json` 真实 schema 不符（出厂输出 `sections[]`/`effective[]`/`unparsed[]`，无 `modes{}`），`64c138b` 按真实契约重写（modes 从 sections 取、users 从 effective 取 ≤100、unparsed 只留 `{line,sha256}`、缺数组/三档全缺 E_PARSE），合并 `08b5e85`。

**B 路审计/文档/入口（合并 `468d29a`）**：
- `9af8868` 审计脚本：15 件 typed 读面、F24（三入口两旗）/F25（默认关、task 仅在 ORCH）、`factory_tools_total=26`、`objects_applicable=91`、`source_facts=24`。
- `bcbc52b` 文档：`capability-matrix.md` 237 工具/27 通道/26 出厂；`occ-protocol-v0.md` §8 15 件只读工具契约（信封/错误码/统一审计/三入口 env）。
- `df6fd87` 入口与 PTY：`aik-console` `exec_session` 4 条真执行行各加两旗（gate-only 行不加）、`aikernel-api.service`/`aik-desktop.service` 各两行 `Environment=`（两份 desktop 逐字一致）、不置 `OCC_ORCH_TOOLS`、aikdesk 沙箱零改动；`tests/console/tui/test_readtools_pty.py`（42 ok/0 fail）。
- `80dab31` 基线重生成（reach 194 行/2 来源保留）+ F25 花括号块判据 + `recall` 第 26 行（表 26 行与标题一致）。

**主会话门禁（亲跑，证据 `~/k10-evidence/b4-1130/gates/`）**：`make world` RC=0（occ 哈希稳定）；`make check` RC=0（OCC CHECK PASS：registry=237 factory=26 reachable=6、applicable=91、facts=24/24）；`make test` RC=0（run_all 71/0、顶层 SUMMARY 8/0；六套 SME 门禁全 0）；occ 全量 ALL GREEN（`test_read_tools` 535/0、`test_kernel_tools` 131/0、`test_plan_gate` 0 fail）；TUI 30 套 ALL GREEN；`check_tree.sh` 9/0；`git diff --check` 无输出。**集成缺陷修复**：`test_read_tools` 未进 `CORE_BINS`，干净 `make test` 会 `not found` → `e8af86b` 修复。

**制品与真机**：
- 树宪章 `5ecdb5f`（1,908 两处）；MANIFEST `eb607d2`→`e540d10`（1,908 条，`LC_ALL=C sha256sum -c` RC=0/0 bad；最终 main `e540d10` / tree `16cea31`，工作区干净）。
- occ：5,674,840 B；sha256 `d66b4a89816abb2d89285ec7d28e606ca470adc9f567c4052a711fd0c7159ef7`；md5 `67b31554acc1b1411229142df4afff20`（`18c33cd` 提交）。
- 出厂 unit 手工同步（`refresh.py` 不安装 systemd unit）：`w7i-rootfs/etc/systemd/system/aikernel-api.service` md5 `96e4427e…`、`aik-desktop.service` md5 `35d5368e…`，与仓内一致、各含两旗。
- 最终 ISO：`~/AIKernel-0.1.0-alpha.17.13.2-x86_64.iso`，496,959,488 B，md5 `9130519e3e285aaacb7b73dc8d7abcf9`；ISO 内 occ=`67b31554…`（refresh MATCH blob@e540d10c）。
- `boot_acceptance --keep-disk`：**W17O_PASS**（BOOT_RC=0；first-boot/root battery/admin/legacy 四章全 PASS；F6 因果、B6 root/0+admin/1001 session-start 同 B3）。
- B4 读工具轮（同一保留盘，注入+真读）：**17/17 PASS**——15 件逐件 `ok=true`（policy_status 修复后 736B）、root 审计恰 15 行 `confirm=read-tool`/`danger=R` 无原文、`B4UNIT api=1 desk=1 console=1`（unit env 与沙箱未放松）、`B4API` `/ask` 经出厂 API 二进制真读并落审计、aikdesk 运行 `audit_status` 得 `E_PERM` 诚实失败。
- `edition_acceptance`：**EDITION_BOOT_PASS**（EDITION_RC=0；61 PASS / 0 FAIL；首启 gate/单 admin/VGA UID/席位记忆、battery、admin+legacy existing_user）。
- ISO 保全：17.11.1、b2-final、b3-final、b4-rc1（`3f11f8ed…`，policy 修复前）、pre-abilities、最终版共 6 份，全部保留未删。

**环境事件（如实记录）**：① 首次六轮在 admin 轮触发 #82 `crng_make_state+0x23` 偶发 panic（证据 `boot-accept/`），按 B0–B3 先例重试，非产品回归；② 第二次重试因两份 qcow2 并存导致磁盘满（`No space left on device`，证据 `boot-accept-retry/`），记录 scratch 盘 SHA-256 后删除；第三次通过。③ 为腾出最终 ISO/真机空间，记录清单后清理已合并的 B2 七个工树（分支与提交保留，清单 `worktrees-before-cleanup.txt`）；B1/B3/B4/docs 工树保留。scratch 盘 SHA-256：state1 `10cbd14e…`（2,698,379,264B）、state2 `9d3adad7…`（858,677,248B）、state3 `9e7e029e…`（2,749,038,592B）、state4 `832146dd…`（2,725,380,096B），均删除前记录。

**已知限制（B4 登记，B5 再收）**：`disk_usage` 的 `/` 允许面按规格明列等价任意绝对路径；`netcfg show` 按“已注册+有效风险 R+非自审计”进统一审计（confirm=read-tool 语义）；非法枚举字段以净化原文进审计 digest（仅用户输入）；`audit_status` 首行无 `key=` 时按 aikctl 同口径输出 head；`slots_present` 仅 summary 路径；overflow fail-open 对非 read 动态分支当前 31≤40 不可达；`session_list` state/since、`time_status` ntp_server、`process_list` io EACCES 降级为空；`policy.conf`/升级日志/`nf_conntrack` 固定读上限处静默截断无 `truncated` 标记；`df` fstype 为空、`disk.stat` 多一层嵌套；桌面仅验“配置置开+沙箱未放松+失败诚实”，三入口能力一致留 B5；`/help` 80x24 余量（B3 既有）。

**证据**：`~/k10-evidence/b4-1130/{gates,iso,boot-accept,boot-accept-retry,boot-final,readtools,readtools2,readtools-final,edition-final}/`；工作树清理清单 `worktrees-before-cleanup.txt`；scratch 盘哈希见 `scratch-disks-removed.txt` 与本节。

**状态**：B4 已毕/已合并；下一步 B5 第一项“桌面纯前端 + 统一 AI 后端”。

---

## ENG-03 / CON-12 · B5 第一项：桌面纯前端 + 统一 AI 后端（每用户本地代理）

**范围与拍板**（规格正本 `work/refactor/.o20a3/b5-build-spec-2026-12-01.md`；只读诊断
`work/refactor/.o20a3/b5-diag-2026-12-01.md`）：桌面不再自养 AI 子进程/模型配置，前端只做
显示与输入，AI 请求进入同一个 OCC；身份=当前登录席位用户；UI 零改动；`/ask` 契约冻结；
不放松既有沙箱；写面仍留 B5 后半。诊断三条硬事实定了形态：① desktopd 与 OCC 零关系
（自读 model.toml、直连模型、硬编码 `api.deepseek.com` 兜底）；② 镜像 `pam_systemd.so`
物理不存在，`systemd --user`/`/run/user` 路线不可用；③ 镜像无浏览器无 X，web 桌面消费者
是外部机经 SSH 隧道。

**架构（已实现）**：
- **席位进程**：`aik-console` 认证成功后沿用 `setpriv --reuid/--regid/--init-groups
  --inh-caps=-all` 降权链，以席位用户拉起 `/opt/aikdesktop/desktopd`
  （`AIK_DESKTOP_SEAT/ROOT/PORT=8091`），会话退出/TERM/INT/HUP 收尸；控制台版无该二进制零变化。
- **统一后端**：`/api/chat` 不再直连模型——以席位用户身份 spawn
  `occ --desktop-chat <db> <ses> <dev:ino>`（socketpair 喂 prompt、读 `T`/`R` 帧、poll 截止 +
  SIGTERM→SIGKILL、帧越界拒绝）；首条消息用新增 `occ --desktop-session-new` 建会话，
  `occ_sid` 持久化进 chat JSON；外部 JSON 形状零变化。模型配置仍只在席位用户自己的
  `$HOME/.aikernel/model.toml`；desktopd 移除 mbedtls/cloud http，不再出网。
- **解除反授权 + 只读门**：`--desktop-chat` 改 `.text_only=0/.no_pending=1/.read_only=1/
  .w2=&g_w2`，policy 档位初始化提前（原档位恒 0）；环中 pending 只拒“非本轮”（本轮 toolCall
  必须执行，否则桌面永无工具面）；`occ_tool_exec` 在 plan 门之后、W2 门之前对非 `R` 一律
  `DENY readonly-entry` + 审计——`write/edit/bash/rm/mv/mkdir` 域内判 W1（不走确认门），
  桌面只开 R 面，写面随确认通道留 B5 后半。
- **浏览器身份**：127.0.0.1 + 每席位 token（`$HOME/.aikernel/desktop/{token,url}` 0600；
  `?token=` 换 `HttpOnly; SameSite=Strict` Cookie），Host/Origin 校验；`/api/*` 除
  `/api/theme` 与静态外均需 token。顺带收掉原“任意本机 uid 可 POST `/api/input`/`/api/power`”
  的裸奔 loopback 面。
- **系统 unit**：`aik-desktop.service` 文件保留、sandbox 一字不改，桌面版不再 enable；
  手工启用即静态壳（`/api/chat` 503 `no seat session`，不 spawn occ、不读模型配置）。
- **motd**：去退役 `ask`、版本改 `@VERSION@` 模板（refresh 单源替换，兼容旧写死版本）；
  出厂树同步。

**施工与提交**：W1（OCC）`b0e6f87`/`fe392ea`/`6a0d58a` → 合并 `ecc11fd`；W2（桌面）
`a5e78e7`/`4e8d35d` → 合并 `d787f73`；W3（入口/打包/motd）`c4a17d8` → 合并 `62831ef`；
occ 重编 `fdf4b3e`；文档 `590927d`；树宪章 `000d9bf`；MANIFEST `aba0dcf`→`f904ea8`；
补丁 `c5500b1`（edition 证据扫 per-user 日志）、`ec5079b`（tests web-demo 门）。
主会话逐行审出并补上的安全缺口：W1 初版开工具面后 `write/bash` 等域内 W1 无确认执行，
追加 `read_only` 门后才放行。

**门禁（主会话亲跑）**：occ `make test` RC=0（**2374 ok / 0 FAIL**；test_desktop 59、
desktop_drill 23）、`p-smoke` 10/0；web-demo `make all/test` RC=0（test_dtchat/test_dtjson/
test_dtstate PASS）；`tests/desktop/web-demo` 四套台架 **107 ok / 0 fail**
（occ 契约 51、鉴权 31、静态壳 10、无直连模型 15）；`make -C tests web-demo` RC=0；
TUI 30 套 ALL GREEN；`test_readtools_pty` 42/0、`test_ac_pty` 4/0；
`make test` RC=0（SUMMARY pass=8 fail=0，79 PASS/0 FAIL）；`make check` 两道门过
（check_tree 9/0、audit `OCC CHECK PASS`，F24 新增 dtchat 子进程 env 断言）；
`git diff --check` 无输出。**制品**：occ 5,683,024 B / sha256
`8b3adb25631730036a34675ec41662f0c255cf77ad7a12655b44771e10eb163f` / md5
`a1c89f6b4b8a599ba4cbe07a99e1a7e0`；desktopd 774,144 B / md5
`e4a802362a9965b6ab97b916aebda29c`（不入 git，seed+ISO 同步）；仓库 HEAD `f904ea8`
（树 `72951c4`），MANIFEST **1,916 条** RC=0/0 bad。

**ISO 与真机**：新 ISO `~/AIKernel-0.1.0-alpha.17.13.2-x86_64.iso`，497,041,408 B，
md5 `e6e2461089b4bc0298e378fb657d48cb`；ISO 内 occ md5 `a1c89f6b…`、desktopd
`e4a80236…`、motd 为 17.13.2 且无 `ask "`、`aik-desktop.service` 在而 wants 软链不在。
- `boot_acceptance --keep-disk`：**W17O_PASS**（BOOT_RC=0；first-boot/root battery/admin/
  legacy 四章全 PASS）。首启 VGA 章实测日志
  `desktop-start pid=379 user=admin uid=1001 seat=vga port=8091`——控制台以**席位用户**
  而非 aikdesk 拉起 web 桌面。
- B5 专项真机轮（同一保留盘，注入 `b5_guest.py` + mock LLM）：**B5_ROUND_PASS 13/13**——
  席位用户 uid 1003、desktopd 进程 uid=席位 uid、鉴权五态（theme 200/无 token 401/
  错 Host 403/跨站 Origin 403/`?token=` 302+HttpOnly Cookie）、桌面 `--desktop-chat`
  真跑返回、**同人同权审计**（桌面与 `occ -p` 各一行 `danger=R confirm=read-tool`，无原文）、
  会话/库/trace 落席位 HOME、**只读门**（`write` 被 `readonly-entry` 拒、文件不落）、
  desktopd 无模型端点、console 日志 3 条 `desktop-start`、motd 单源、unit 布局正确。
- `edition_acceptance`：**EDITION_BOOT_PASS**（EDITION_RC=0；**62 PASS / 0 FAIL**），
  其中新增断言 **Seat desktop launched by console PASS ×2**（admin/legacy 章）。

**环境事件（如实记录）**：① 单机重放 B5 轮时，盘因上一章 `poweroff -f` 未清卸载而停在
fsck 交互提示（VGA 有字、ttyS1 无提示）——NBD 侧 `e2fsck -f -y` 修好后重跑通过，非产品回归；
② guest 脚本初版 `def http()` 遮蔽 `http` 模块导致 `AttributeError`，改 `HTTPConnection`
后通过；③ 首次轮次因证据目录未建导致重定向失败，补 mkdir 后重跑；④ boot 期间根盘一度
100%，按清单清理 B5 三棵 + B4 两棵已合并工树（分支/提交保留）后恢复。
scratch 盘：state1 `7525d343…`（2,718,498,816B，删前记录）；edition 盘由脚本默认自删
（未用 `--keep-disk`），见 `scratch-disks-removed.txt`。

**已知限制（B5 第一项登记）**：桌面入口只开 R 面，写/执行面（含域内 W1）一律
`DENY readonly-entry`，待确认通道（B5 后半）；web 桌面只在有席位登录后可用，系统 unit
手工启用只是静态壳且 token 在 aikdesk 属主目录（需 root 读 url）；token 防本机其它 uid 与
跨站/重绑定，不防 root；`~/.occ` 既有 0755 目录不改（新建 0700），存量权限待办；
`/api/model` 改报 `backend=occ/key_loaded=false`，现有 UI 徽标显示“AI:无密钥”（诚实但易误读，
UI 文案改动待用户拍板）；`source:"occ"` 在既有 app.js 无来源标签映射（未改 UI）；
`/ask` 仍每次新建 OCC 会话（契约冻结，登记不改）。

**证据**：`~/k10-evidence/b5-1201/{iso,boot,round,edition}/`；工树清理清单
`worktrees-before-cleanup.txt`；scratch 盘哈希 `scratch-disks-removed.txt`。

**状态**：B5 第一项已毕/已合并；下一步 B5 后半（写面 allow/ask/deny + 租约/W2/审计、
task、netlink act/act2/confirm/reg、plan v2、API `/act` 收口）。

---

## ENG-03 / CON-12 · B5 后半（B5.2）：桌面确认通道 + 写面 + 模型配置

**范围与拍板**（规格正本 `work/refactor/.o20a3/b5b-build-spec-2026-12-01.md`；只读诊断
`work/refactor/.o20a3/b5b-diag-2026-12-01.md`）：把 W2 确认从 TUI 回调提升为 OCC 协议
能力；桌面 web 入口 `--desktop-chat` 在**同一个 OCC 大脑**里按 policy 档位把 W1/W2
写面经人工确认放行或拒绝；模型配置复用 OCC 的 0600 原子写 + 审计；控制台/TUI 零变化。
协议先由主会话冻结（`4537a41`，P/C/A opcode），两路从同一提交拉工树。

**架构（已实现）**：
- **确认帧**：`OCC_DESKTOP_CONFIRM=1` 时 `--desktop-chat` 走帧模式：输入 `P`
  （prompt，1..4096B，首帧）+ `A`（`<id> <y|n|s>`）；输出 `T`/`R` 不变，新增 `C`
  （7 段 TAB：`id tool risk ses_allow key why digest`，≤1024B）。未设 env 时完全保持
  B5.1 plain 行为（stdin 读到 EOF、`read_only=1`、W2 unattended）。确认窗口缺省
  100s（`OCC_DESKTOP_CONFIRM_TIMEOUT_MS` 仅测试钩子，desktopd 不传）；超时/EOF/
  坏帧/id 不符=拒。
- **门序与档位**：plan → read_only →（新）W1 确认 → W2。R 直接放行；W1（policy 对
  所有档位 ALLOW_AUTO）在桌面入口必经人工确认，y/n/s 与 TUI 同义；W2 严格沿用档位
  （仅 PRIVILEGED 进面板，CONFIRMED/RESTRICTED 面板前 `tier-deny`）；
  `model_install/remove` 三重禁 `s` 不动。W1 桌面比控制台多一道确认，是浏览器面的
  收紧，不是能力差异。
- **审计**：允许一次 `result=CONFIRM=yes`/`confirm=desktop`；人拒绝/超时/EOF/坏帧
  `CONFIRM=no`/`desktop-refused`；会话放行命中 `ALLOW`/`session`；W2 档位拒
  `DENY`/`tier-deny`；`args=` 继续 `w2_audit_digest`（≤240B），`danger=-`/`lease=-`；
  TUI 缺省仍 `tui`/`tui-refused` 逐字不变。`confirm_writes=1` 而 `w2==NULL` 时
  `DENY/confirm-no-gate` fail-closed。
- **跨 turn 会话放行**：`s` 键由 desktopd 按 chat session 存内存（≤8），下次 spawn
  以 `OCC_DESKTOP_SES_ALLOW` 注入；occ 预载（`[A-Za-z0-9_-]{1,47}`，≤8，进程退出即失）。
- **桌面侧**：`/api/chat` 保持同步，但改发 `P` 帧、增量解析 `T/R/C`（保留半帧）；
  每 session 一个 turn 槽（≤8，mutex，turn token 16 hex），同 session 并发第二请求
  409；`GET/POST /api/chat/confirm`（pending 查询与 y/n/s 回执，无 pending/错 turn/
  错 id=409，`s` 且 `ses_allow=0`=409）；UI 只加确认卡（`textContent`、允许/拒绝/
  本会话同类放行、响应到达即收）与 OCC 标签/徽标。
- **模型配置**：`POST /api/model/config` 以 `occ --desktop-model` 的既有 SEQPACKET
  协议 TEST→APPLY；desktopd 剔除 `OCC_MODEL_TOML/OCC_PROVIDER_TOML/OCC_DB/
  OCC_DESKTOP_*`；配置写 `$HOME/.aikernel/model.toml`（0600 原子替换），OCC 落
  `tool=model_configure` 审计（`args` 只含 model/url/protocol，无 key）；key 不进
  浏览器存储/desktopd 日志/响应；设置面板加“AI 模型（OCC）”表单。
- **静态壳**：`AIK_DESKTOP_SEAT=none` 时 `/api/chat`、`/api/chat/confirm`、
  `/api/model/config` 均 503，不 spawn occ；系统 unit sandbox 一字不改、桌面版不 enable。
- **收口补丁**：W1 空 `why` 跨路契约（B 允许空，A 补 `%s 写操作（详见摘要）` 兜底）；
  静态壳新端点拦截；`confirm_writes` 无门 fail-closed；`tests/Makefile` console 目标
  从已不存在的 `agent/ai/occ` 修到 `user/ai-runtime/occ`。

**施工与提交**：协议冻结 `4537a41`；A `6fc098e`（occ.c/loop/occ_tools/model_setup +
tests）；B `c3bff1f`（dtchat/desktopd/static/tests）；合并 `4a0f7a1`/`265860f`；
收口 `bdaa813`；occ 重编 `0b85bd1`；文档/审计 `1309bce`/`e6e7c93`；MANIFEST `fe21d8f`。

**门禁（主会话亲跑）**：
- occ `make test` ALL GREEN（test_desktop **125/0**、test_w2gate **176/0**、
  desktop_drill **34**、全量 ALL GREEN）；`p-smoke` 10/0。
- web：`make -C user/desktop/web-demo all test` RC=0；新台架 `test_confirm`
  **130/0**、`test_model_config` **32/0**；旧四套 51/31/10/15 全 0；
  `make -C tests web-demo` RC=0。
- 真 occ 端到端（宿主）：W1 y/n/s 跨 turn 会话放行、W2 privileged y、W2 restricted
  tier-deny **20/20**；审计行逐条核对。
- TUI 30 套 ALL GREEN；`make check` 两道门过（tree 9/0；audit `OCC CHECK PASS`，
  source_facts **25/25**，F26 新增）；`make test` **SUMMARY pass=8 fail=0**；
  `git diff --check` 无输出。
- **真机**：`boot_acceptance --keep-disk` **W17O_PASS**（BOOT_RC=0，first-boot/
  root battery/admin/legacy 四章全 PASS）；同一保留盘 B5.2 轮 **B5C_ROUND_PASS
  18/18**（席位 uid、auth 五态、R 同源审计、会话/trace、W1 y/n/s/100s 超时、W2
  tier-deny/privileged、模型配置 applied+occ 可用、key 不在响应/日志/审计、console
  3 条 desktop-start、motd、unit）；`edition_acceptance` ****EDITION_BOOT_PASS**（EDITION_RC=0，**63 PASS / 0 FAIL**，含 Seat desktop launched ×2）**。
- **制品**：occ 5,704,232 B / sha256
  `f8c7ca553c0fe5e73b221e5c2bedb61ec953355897763b64daaf4400770642e6` / md5
  `44a909be64c0c8f6a0babfc54d73740e`；desktopd 831,616 B / md5
  `acae40ce79dab472359b94f39d7e4565`；ISO `~/AIKernel-0.1.0-alpha.17.13.2-x86_64.iso`
  497,133,568 B / md5 `14b10d5d398a45230d69f6a00f8835dd`；ISO 内 occ/desktopd/
  app.js/index.html/style.css 与 repo 一致、motd 17.13.2 无 `ask "`、unit 在 wants
  不在；仓库 HEAD `fe21d8f`（树 `93a4e85`），MANIFEST **1,918** RC=0/0 bad。
- **ISO 保全**：原 B5.1 ISO 改名 `...-b5a-final-x86_64.iso` 保留；现有 8 份 ISO 全在。

**环境事件（如实记录）**：① boot 装机期间盘一度 99%（1.1G），按清单移除 5 棵已完成
分支工树（b1-diag/b1-tilde/b3-memgate/b3-settings/docs-brain；分支/提交保留，
`worktrees-before-cleanup.txt`）；② B5.2 轮前两次失败均为台架用例问题（status 元组
当 int、`s` 会话键污染 timeout 用例、`occ -p` 查错位置、round 的 W2DENY `file=1/0`
正则），修正后 18/18；③ 保留盘删前记录 SHA-256 `a2a39182…` / 2,739,666,944 B
（`scratch-disks-removed.txt`）；④ `make -C tests console` 撞到既有 `agent/ai/occ`
路径漂移，已修 `tests/Makefile`。

**已知限制（B5.2 登记）**：确认窗口 100s；desktop 的 `s` 只存 desktopd 内存（进程
退出即失，不等同 TUI 的整个控制台会话）；W1 在桌面比控制台多一道确认；原生桌面仍走
旧 plain 协议（未安装；其第五参已不满足 dev:ino）；`/act` 仍为独立写旁路（B5-3
收口）；静态资源仍由 seed 供货（本批手工同步 app.js/index.html/style.css，ISO 内已核
md5）；`OCC_MODEL_TOOLS`/`OCC_KERNEL_TOOLS` 未从桌面 env 剥离（B5 前既有，B5-3 收）；
`~/.occ` 存量 0755 不改。

**证据**：`~/k10-evidence/b5b-1201/{iso,boot,round,edition}/`；
`agent-evidence/{occ,desk}/`；`worktrees-before-cleanup.txt`、
`scratch-disks-removed.txt`。

**状态**：B5.2 已毕/已合并；下一步 B5-3（task 开放、netlink act/act2/confirm/reg、
plan v2、API `/act` 收口、`~/.occ` 存量 0755 处置）。

---

## ENG-03 / CON-12 · B5 第三项（B5.3）：task 开放 + netlink/API 收口 + `~/.occ` 权限

**范围与拍板**（规格正本 `work/refactor/.o20a3/b5c-build-spec-2026-12-01.md`；只读诊断
`work/refactor/.o20a3/b5c-diag-2026-12-01.md`）：把 `task` 从"默认关的实验工具"提升为
控制台/TUI/`-p` 缺省可用的派发能力，并给子代理最小权限；把 netlink 人类写面与出厂
API `/act` 的"不经大脑的写旁路"逐条收紧；把 `~/.occ` **新建**路径收紧到 0700/0600。
用户拍板（12-01）：**存量 `~/.occ` 755/644 一律不动**，不提供修复命令。

**架构（已实现）**：
- **task 缺省开**：`OCC_ORCH_TOOLS` 缺省 true（`=0` 关、`=1` 兼容），控制台/TUI/`-p`
  同一个大脑可用；桌面 `--desktop-chat` 子进程由 `dtchat` 显式置 0（工具表不出现
  桌面执行不了的 task）。
- **子代理隔离**：env 白名单（HOME/USER/LOGNAME/SHELL/PATH/TERM/LANG/LC_*/TZ/TMPDIR/
  `OCC_MODEL_TOML`/`OCC_PROVIDER_TOML`），其余全剔；注入 `OCC_DB/OCC_TASK_*`、
  `OCC_CHILD_MODE=1`、`OCC_ORCH_DEPTH=父+1`、`OCC_READ_TOOLS=1`、`OCC_RECALL_TOOL=1`
  （plan 时 `OCC_PLAN_MODE=1`）。深度闸只允许 depth=0 派发（子代理再派
  `OCC_ORCH_EDEPTH`）；fork 后 execve 前 `PR_SET_PDEATHSIG(SIGKILL)` + `getppid`
  竞态复查；子代理工具表=read/glob/grep/recall+15 件 read+write/edit/rm/mv/mkdir
  （fileset 强制），**无** bash/task/netcfg/model 四件/netlink_sense，系统提示不注入
  编排段。
- **风险真源（plan v2）**：`occ_w2_classify("task")=W1`；桌面 W1 确认门改用
  `occ_tool_effective_risk`；plan 白名单收敛到 `occ_tool_plan_allows` 单一函数
  （`occ_tool_exec` 与 `occ_console_bash` 同源；bash 全拒含 `/~`，未知 fail-closed）。
- **task 审计**：spawn/return 各一行 `ai_policy_audit_ex`（`tool=task|task-return`、
  `danger=W1`、`confirm=orch`，args 只含 action/id/session/fileset 件数/prompt_len/
  status/exit/reason，≤240B，不含 prompt 正文）；spawn 失败 `result=DENY` +
  `reason=depth|ebusy|nofileset|eargs`（orch 错误码透传，不再被 jerr 归一成 eargs）。
- **netlink 人类写面**：`act/act2/act2batch` 发送前按 `/proc/ai/control` 校验固定面
  （读不到即拒）；五个子命令发送前写 `$HOME/.aikernel/audit.log`（0600，
  `mode=netlink`、`danger=D3+`、`confirm=local-yes|local-no|non-tty|none`）；
  非 tty fail-closed 提示走 stderr；`-EACCES/-EPERM` 追加 `CAP_SYS_ADMIN` 诚实提示。
  **不新增 act 类 AI 工具**（D3 已退役 AI 写面，OCC 无租约链；做成普通 W2 工具=降级），
  `kernel_tools.c` 头注登记为显式事实。
- **`/act` 收口**：`AIK_API_ALLOW_WRITE != "1"` 时 `/act`（含 batch）在 Bearer 之后、
  参数解析之前返回 403 `write_disabled`；unit 不设该 env（要开须 drop-in）。审计头改
  真实 `uid/user`（getpwuid_r），args 记 sub/param/domain/n/confirm，不含 token；
  result 归一 `ALLOW/DENY/NEED_CONFIRM/write-disabled`；`confirm:true` 语义钉死为
  “调用方预授权声明”。
- **出厂 API 件**：修 `user/services/api/Makefile` 复用源路径（`../desktop/` →
  `../../desktop/web-demo/`），重编 `aikerneld-api` 561,480B（K3 agent=4 + 写面闸），
  人工装入 seed（旧 11-13 件备份 `~/w7i-seed-backup-b5c/aikernel-api.11-13`）；
  `packaging/iso/build.sh` 断言出厂 tar 的二进制含 `AIK_API_ALLOW_WRITE` 与
  `write_disabled`；`aikernel-api.service` 保持 enabled（boot 验收要求 active），
  写面由二进制闸关闭。
- **`~/.occ` 新建权限**：trace 目录 0700/文件 0600；transcript `O_CREAT|O_EXCL,0600`
  （既有不动）；telemetry 创建窗口 `umask(0077)`；`sessions.db` 新建 `umask(0077)` +
  `chmod 0600`。存量 755/644/664 零触碰。

**施工与提交**：A `112d2e4`/`265378f`（tools.c/orch.c/h + 6 套测试语义更新）；
B `46e253e`（cmd_netlink/apiv2/aikapi/service/tests）；合并 `46eed5b`/`0afe308`；
主会话 `c36cec4`（API 构建路径 + 出厂断言）、`bd0c93b`（桌面显式关 task + 子代理
提示段）、`8fee5bf`/`c2f1c41`（occ 两版重编）、权限小批 `320ec3a`/`5b3473a`、
`9e4245a`（审计透传 + db 0600）、文档/审计 `29ef468`、MANIFEST `7baa495`。

**门禁（主会话亲跑）**：
- occ `make test` ALL GREEN（37 套 0 FAIL；loop 115、tools 187、task 108、orch 179、
  w2gate 200、plan_gate 174、read_tools 535、desktop 125、**perms 31**、
  desktop_drill 34）；`p-smoke` ALL GREEN。
- 宿主真 occ 端到端 **33/33**：task 缺省开 spawn→wait→read_result（child exit 0）、
  spawn 审计一行（ALLOW/confirm=orch/danger=W1/fileset=1/prompt_len>0，无 prompt 正文）、
  子代理工具表 24 件（无 bash/task/netcfg/model/netlink）、子代理提示无编排段、
  child 调 bash 得“未知工具 (child)”、无孙任务、`OCC_ORCH_TOOLS=0` 关、
  `OCC_ORCH_DEPTH=1` 拒（reason=depth）、`OCC_PLAN_MODE=1` 拒（confirm=plan）。
- web：`make -C tests web-demo` RC=0；旧四套 51/31/10/15、test_confirm 130/0、
  test_model_config 32/0；desktopd 重建 831,592B `76706083…`。
- netlink/API 新套件：`test_netlink_batch` 12/0、`test_netlink_audit` 71/0、
  `test_act_closed` 62/0、`test_factory_wants` 4/0（`SEED_ROOT` 给出时 7/0）。
- TUI 31 套 ALL GREEN；`make check` 两道门过（tree 9/0；audit `OCC CHECK PASS`，
  source_facts **26/26**，F27 新增）；`make test` **SUMMARY pass=8 fail=0**。
- **真机**：`boot_acceptance --keep-disk` `W17O_PASS`（BOOT2_RC=0，first-boot/root battery/admin/legacy 四章全 PASS；首跑 #82 偶发崩溃已换盘重跑）；同一保留盘 B5.3 轮
  **B5C_ROUND_PASS 21/21**（保留 B5.2 全标记 + task 四态、`/act` 403 审计无 key、新建 `~/.occ`
  0700/0600）；`edition_acceptance` **EDITION_BOOT_PASS**（EDITION_RC=0，63 PASS / 0 FAIL，含 Seat desktop launched）。
- **制品**：occ 5,730,192B / sha256
  `b6340e6fb4a7671b5848afb7adcef59bcbaa254e6a013ae29cedd7a6d13c3dbd` / md5
  `e6116e831adcf0d02d2bfcd5c90c89dd`；desktopd 831,592B / `76706083…`；
  `aikernel-api` 561,480B / md5 `269e0ef1392d45fb48a077cbd13e2422`；ISO
  `~/AIKernel-0.1.0-alpha.17.13.2-x86_64.iso` 497,174,528B /
  md5 `8e75ec3413834f37bea9975ce24d340b`；仓库 HEAD `7baa495`，MANIFEST **1,922**
  RC=0/0 bad。ISO 内 occ/desktopd/app.js/API 四件与 repo 一致，API 二进制含 2 处
  闸字符串，`aikernel-api.wants` 在、`aik-desktop.wants` 不在，motd 17.13.2 无
  `@VERSION@`/`ask "`。
- **ISO 保全**：原 B5.2 ISO 改名 `...-b5b-final`，现有 9 份 ISO 全在（17.11.1、b2/b3/b4/b4-rc1/pre-abilities、b5a-final、b5b-final、当前 17.13.2）。

**环境事件（如实记录）**：① 首次 `boot_acceptance` 撞**已知 #82 内核偶发**
（`crng_make_state+0x23` + `Kernel panic - not syncing: Fatal exception in
interrupt`，非产品回归）；保留日志、记录保留盘 SHA-256 `1ee3b2d0…` /
2,690,056,192B 后换新 state 重跑，四章全 PASS；② 工树 3 棵按清单移除
（`wt-b5c-task`/`wt-b5c-nlapi`/`wt-b5c-perms`，分支/提交保留，
`worktrees-before-cleanup.txt`）；③ 装机期间盘一度 1.3G（99%），移除外置旧构建
scratch `~/w17-isodir`（462M，tar sha256 `263f2232…`，`scratch-removed.txt`）；
④ 宿主 E2E 第一版失败三处均为台架口径（cwd=$HOME 命中沙箱拒绝面致 child chdir
126、mock 请求分类器、计数未按轮重置），修正后 33/33；⑤ `test_perms` 第一版 30
条时 db 仍 0644，主会话补 session.c 后 31/0；⑥ 全套单测会在真实 `~/.occ` 下新建
trace/telemetry 文件（`test_orch`/`test_review` 未隔离 HOME）——本批后新文件均为
0600，存量 755/644 未被 chmod/读取/删除。

**已知限制（B5.3 登记）**：`-p` 一次性调用若只 spawn 不 wait，父进程退出按
`occ_orch_free` 合同终止子进程（不留孤儿），任务行停留 dispatched——要结果必须
wait/read_result；桌面端 task 仍未开（无进度帧，B7 前再评估）；act 系无 AI 工具、
内核“执行前确认”需 ABI（B6）；`/act` 审计与 OCC 审计分表且 `api_audit_line` 写失败
仍 fail-open（既有行为，B6 收）；`cmd_netlink` 只编入已退役 shell，出厂无该 CLI
（本次收紧落在非出厂二进制上）；`~/.occ` 存量 755/644/664 按用户拍板不动；
`occ_sme.c` 的 `.smeq` 仍按 umask 创建（低敏，未列本批）；子代理并发仍是每进程 2 路
（禁递归后即每树 ≤2）。

**证据**：`~/k10-evidence/b5c-1201/{iso,boot,round,edition,occ,web,tui}/`；
`agent-evidence/{task,nlapi,perms}/`；`worktrees-before-cleanup.txt`、
`scratch-removed.txt`。

**状态**：B5.3 已毕/已合并；下一步 B6（内核安全批次，等 DEC-04 用户开批）与 B7
（双 ISO/图形登录/首启引导/Windows 对账）。

---

## ENG-03 / CON-12 · B6 内核安全批次：6.18.39 → 6.18.66

**范围与拍板**（诊断正本 `work/refactor/.o20a3/b6-kernel-diag-2026-12-01.md`；规格
`work/refactor/.o20a3/b6-build-spec-2026-12-01.md`）：用户 12-01 批准 B6 走“升级优先”
——升级到 6.18 线最新 stable（Phase 0 时 65，实施时最新 66，经用户确认取 66），
Phase 0 只读诊断作 go/no-go 闸，不通过退有界回补。Phase 0 判定 **go**（正确 base
三方合并 CLEAN 157 / CONFLICT 6 / PURE_NEW 9，6 冲突全机械，需重写 AI 语义 0，
AI 面语义无变化）。全程用户资产零触碰；`~/.occ` 存量权限按 B5.3 拍板不动。

**Phase 0（只读诊断）**：
- 源码：6.18.66 官方 tar.xz 155,505,468B sha256 `ec20b4ab…`（与 kernel.org
  sha256sums 一致），pristine 91,188 文件。任务后按用户指令删除，Phase 1 重取。
- 版本：39→66 共 **27 个 stable**（2026-07-18→11-30）、**15,017 提交**（40–65 =
  14,032 与 B0 报告逐字一致，66 单版 985）；B0 triage 15 条 CVE 的 stable 提交哈希
  **15/15** 在 ChangeLog 命中（累进线，66 全覆盖）。
- 结构纠正：当前 overlay 真基线是 `~/linux-k2`（MANIFEST **172/172 全等**），不是
  旧代扁平树 `~/linux-6.18.39`（只对 34 条）；旧 patch 系列 `--base` 指向旧树，
  138/138 在 pristine 66 失败、b 侧 100% 等于 overlay → 系列不可用于升级，须以
  vanilla 39 重生成。
- 整文件覆盖判死：172 payload vs 66 全部不同（+7,401/−8,225），会回退 66 上游
  8,186 行新增并把版本号降回 39；不可用。
- vanilla 6.18.39 参照（按文件从 kernel.org stable git 取 163 文件，AI 引用 0）
  三方合并：**CLEAN 157 / CONFLICT 6（7 hunk）/ PURE_NEW 9**；6 冲突全为同锚点
  插入/上游改名（eventpoll、dcache、vmscan、kprobes、kvm-mmu、dev.c），主会话逐条
  读原文确认；唯一隐性语义漂移 `oom_kill` 的 `get_mm_rss`→`get_mm_rss_sum`。
- AI 面：控制面头文件（proc_fs/seq_file/capability）39→66 diff=0、`struct cftype`
  逐字节同、`NETLINK_AI=31` 不冲突、cgroup 仅注释差 → 无语义变化；要搬 318 行挂钩
  /135 文件。
- 配置：olddefconfig 掉 32 个符号 = 31 个 AI 自己的（overlay Kconfig 提供）+ 1 个
  非关键 `SATA_INIC162X`；构建硬编码 77 行/33 文件 + 6 处硬守卫。
- 空间：清 `~/k2/vm` 2.7G（296 行清单+SHA）、删旧 39 树 4.6G（归档 598 文件/14M +
  SHA 清单）、删 39 树 `vmlinux*` 2.8G（SHA）——删除前全部记账。

**Phase 1（实施）**：
- C1 repo 完整性（`fbc25c7`）：`crypto/api.c` 11 行 AI 钩子入 MANIFEST（修双管道
  矛盾）；factory config 补 `CONFIG_AI_AGENT=y`（27 符号）；恢复
  `samples/ai/ai_io_scheduler_sample.c`（只存档不接线——K5 `ec03f15` 已摘除演示件，
  接线需 Kconfig+io API，属 B7）；`k10_config_check.sh` 扩到 AI_AGENT +
  `kernel/linux-agent`。MANIFEST 174 OK（含 crypto 与 sample 两新增）。
- 合并落盘：163 个三方文件 = **157 自动 + 6 按裁决**（取并集/采用上游新名）；
  9 PURE_NEW（6 个 AI 新增照抄，3 个 `mm/*.pre-*` 备份丢弃）；`AIKernel/` 125 +
  `agent/` 6 安装；`oom_kill` 改 `get_mm_rss_sum`（66 已删旧函数，硬需求）；
  影子树 163/163 逐字节未污染。
- 首编译：`make -j8` **0 error / 1 upstream objtool warning**
  （`do_machine_check` snprintf，非 AI 面）→ C4 闸 0 文件返工。产物：bzImage
  17,830,912B md5 `cc6f9f4fbddce5c300b7c7199cb334dc`；softdog.ko 337,408B md5
  `0bb563a6a620dac265ebed7af575c1e6`，vermagic `6.18.66 SMP preempt mod_unload`；
  15 个 `.ko`。
- KUnit（built-in，QEMU + `w6i-initrd.img`，`kunit.enable=1`）：新 66 与旧 39 均
  **158 ok / 3 失败**，失败集合相同（`policy_record_write_p99` 5010ns>5000ns、
  `effect_timeout`、`sysfs_stats_outlets` 无 /sys 挂载；`perf_record_write` 两版偶发）
  → **无回归**（A/B 各复跑一轮确认漂移）。
- overlay 回同步 + patch 重生成（`2b3881b`）：170 payload 逐字节 = 合并树（cmp 0
  mismatch）；MANIFEST 170 OK；patch 以 **vanilla 6.18.66** 为 base 重生成
  **168 补丁 / 13 系列**，168/168 在 vanilla 66 上干净应用，`--check-only`
  integrity 170/170。
- 打包/版本（`6afc6f1`）：`KREL=6.18.66`、`BZ_MD5`/`SOFTDOG_MD5` 换新、build.sh
  softdog 路径两处与 bzImage/softdog 守卫换新；`build/VERSION`
  `0.1.0-alpha.17.14.0`、grub 菜单两处、RELEASE-NOTES；k10 perf `kernel_ver` 断言
  6.18.66；`k10_patch_series` 默认 base 改为 `$AIK_BASE_TREE` 或
  `~/linux-6.18.66-vanilla`，SERIES.md 模板改“构建树不可作 base”。
- 出厂模块：16→15（`ai_io_scheduler_sample.ko` 无源码不装）；新
  `usr/lib/modules/6.18.66/` = 15 `.ko` + 13 元数据，depmod 0 警告，vermagic 全
  6.18.66；旧 6.18.39 目录备份 29 文件+SHA 后移除。
- MANIFEST 重生成（`bbbdacf`）：**1,952**（tracked 1,968 − 15 symlink − 自身），
  RC=0。
- 门禁：`make check` 树宪章 **9/9** + OCC CHECK PASS（source_facts 26/26）；
  `make test` **8/0**。

**Phase 2（真机验收）**：
- ISO `0.1.0-alpha.17.14.0` **497,084,416B / md5
  `97663ee2c299efbdfd1eb4ea374bd104`**；ISO 内 bzImage `cc6f9f4f`、softdog
  `0bb563a6`、15 模块（0 个 6.18.39 残留）、occ `b6340e6f`、desktopd `76706083`、
  API `269e0ef1`、motd/ISO-SNAPSHOT 17.14.0 —— 全部与 repo/seed 一致。
- `boot_acceptance --keep-disk` **W17O_PASS**：first-boot / root battery /
  admin / legacy-machine 四章 PASS，0 FAIL。
- 同盘 B5.3 回归轮 **B5C_ROUND_PASS（21 checks, 0 failed）**：task 四态
  （spawn/off/depth/plan）、`/act` 403 `write_disabled` + 审计无 key、新建 `~/.occ`
  0700/0600（db/trace）全过。
- edition：**EDITION_BOOT_PASS**（EDITION_RC=0，**63 PASS / 0 FAIL**，含
  Seat desktop launched by console PASS）。
- 保留盘 SHA 记录后删除：`791e1f09a1f8defcde1765eb006c164d1c1667e0571ad278db2272f6351a92f5`
  / 2,726,494,208B（`boot-disk-removal.txt`）。

**已知限制**：
- KUnit 三个失败项是 TCG/环境既有（旧 39 同败），完整 guest（挂 /sys）下的
  KUnit 全绿未在本批复跑。
- `samples/ai/ai_io_scheduler_sample.c` 只存档不接线（K5 摘除演示件；恢复需
  Kconfig + io API，B7 评估）。
- 桌面 seat 未在 17.14.0 复跑（无 17.14.0 桌面包；B7 双 ISO 时验）；
  ISO-SNAPSHOT 的 softdog 行仍带历史 “linux-k2 #82” 字样（文案已在 repo 修正，
  本 ISO 构建早于修正，仅文档行差异）。
- `aikerneld-api` 未重编（uapi 未变；K3 agent=4 配对已复核）。
- 旧 39 树已删（598 文件归档）；`~/linux-6.18.66` 成为新出厂构建树，`~/linux-k2`
  （39 构建树）保留作回退参照。

**证据**：`~/k10-evidence/b6-1201/{phase1,boot,round,edition,overlay-patch,ai-surface,build-pack,legacy-39}/`；
`k2-vm-removal.txt`、`vmlinux-removal.txt`、`legacy-39-removal.txt`、
`boot-disk-removal.txt`、`phase1/kunit/`。

**状态**：B6 内核升级已毕（6.18.66 / 17.14.0），待最终提交与 MANIFEST 收口；
下一步 B7（双 ISO/图形登录/首启引导/Windows 对账）。

## 2026-12-01 收口：B6 两债 + 收尾四件 + C1

- **A1 `/act` 审计 fail-closed**（`896998f`）：`api_audit_line` 返回落盘结果；
  写路径发送内核前落 `ATTEMPT`，失败 503 且不发内核；成功后 `ALLOW` 失败
  500 `audit_finalize_failed`（executed=1）；测试 75 checks。
- **A2 act/租约写面规格**（`7ed7f88`）：只设计不实现；纠正“OCC D1–D9 租约
  链”前提（真实为旧 shell D0–D4，OCC 现行只有 W1/W2）；6 项待拍板。
- **B1 KUnit 0 fail**（`96390ff`）：effect 下溢修复、sysfs 真挂载判定、
  QEMU/TCG perf 环境闸；新 bzImage `939943c4`；144 pass / 0 fail / 7 skip。
- **B2 io 示例正式弃用**（`e56a450`）：overlay 170→169，patch 167/13。
- **B3 文档版本对账**（`658e91c`）：当前基线 17.14.0 / 6.18.66；MANIFEST 1,952。
- **B4 ISO 重打**（`3a40dae`）：`fc6f0065` / 497,084,416B；W17O_PASS 四章、
  B5C_ROUND_PASS 21/21、EDITION_BOOT_PASS；旧 ISO `97663ee2` 改名 `.b6.iso`
  保留；证据 `~/k10-evidence/b4-1201/`。
- **C1 文档低风险收口**（`0fb427d`）：状态/计数/索引修正 + 仓内
  `docs/ledger/daily/2026/2026-12-01.md`；MANIFEST 1,953。
- **待拍板**：C2 合并方案（plans 薄指针归档）、A2 六项、宿主 handoff/polish
  的归档方式。未拍板前不移动/不删除任何文档。

### B7-0 / B7-5 进度（2026-12-01 晚）

- B7 施工规格：`work/refactor/.o20a3/b7-build-spec-2026-12-01.md`（PL-5 范围 +
  6 项待拍板）。
- B7-0 双 ISO 盘点：`b7-0-dual-iso-2026-12-01.md`。硬阻塞：桌面包旧 OCC
  绑定、原生桌面重编缺 dev 头、Web 资产无仓内配方、卸载不覆盖 Web 且卸后
  仍起 Web 桌面、共享底座比对原不在仓、磁盘 6.6G 偏紧。
- B7-0 登录/首启/OCC 帧盘点：`b7-0-login-protocol-2026-12-01.md`。图形登录
  必须复用 gate 认证核；真实首启是 gate SETUP（旧 onboarding 已随 shell
  退役）；桌面 task 当前显式关闭，task 帧属 B5.3 安全决策变更。
- B7-1 前置件已提交：`0bfe730` 共享底座比对 fail-closed 门禁（10 checks）、
  `7a56ff6` build-editions 内核树 fail-fast、`9cbf5ab` 桌面 wants/席位口径
  修正；MANIFEST 1,955。
- B7-5 第一段：Windows 内层镜像 `f6d2c65 → 9cbf5ab` fast-forward，
  `sha256sum -c MANIFEST` RC=0；未跟踪 `.m2a_tmp/.w1_patches/.w3` 原样保留；
  记录 `b7-windows-reconcile-2026-12-01.md`。
- 待拍板：B7-0 报告 §5（卸载范围/版本/依赖/磁盘）、B7-2 方案 A/B、B7-3 形态、
  B7-4 先 4a 还是 4b；未拍板前不启动双 ISO、不改桌面 task 安全面。
