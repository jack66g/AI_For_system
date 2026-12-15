# reinstall_candidate.py 使用说明

一个入口脚本，三个子命令，用于把候选机从桌面版 ISO 重装。**install 与 start 缺省就是
干跑**——要真碰机器必须显式加 `--execute`；带了它，守卫通过之后、第一个确认点之前
会打印一行醒目的「EXECUTE: this run will really call vmrun, VNC and ssh」。check 本来
就是只读，没有这个开关。脚本只接受候选机：displayName 必须恰好是
`AIKernel-gui-candidate-01`，且 vmx 文件名 / 目录名 / displayName / 解析后的完整路径
（小写比对）任何一处含 `baseline` 或基线机名都会被拒——这些检查在任何会改变虚拟机
状态的动作之前执行。所有路径都是显式必填参数，没有任何缺省值。12-09 的三个原脚本
（`reinstall_vm_part1.py`、`reinstall_vm_part2.py`、`start_candidate.py`）已不在
工作区，本脚本不依赖它们的缺省（本目录的 VNC 封装 `vnc_ctl.py` 是 2026-12-15 的
重建版，也非 12-14 之前的原件）。

## dry-run：缺省行为，什么都不执行

`install` 与 `start` 不带 `--execute` 时就是干跑：`vmrun`、VNC、ssh 一律不执行，每一条
「将要调用的程序与参数」按顺序打印到终端，并追加到 `reinstall/<批次>/dry-run.txt`；
截图步骤打占位提示；各个人工确认点自动视为已确认（各打印一行说明）。ssh 行里的运行
时地址在日志中被替换为 `root@<address-not-logged>`，地址不落盘。**今后所有自检一律
用缺省的干跑（不带 `--execute`）**；干跑还能钉住调用序列（守卫测试里已钉：见下）。

## 守卫（最先执行，双向）

解析出 `--vmx` 之后、任何 vmrun / SSH / VNC 调用之前，脚本读 vmx 并检查：

- displayName 必须**恰好等于** `AIKernel-gui-candidate-01`（正向），否则拒绝；
- vmx 文件名、所在目录名、displayName、`os.path.realpath(vmx)` 解析后的完整路径
  （转小写），任何一处含 `baseline` 或基线机名（反向）——完整路径这一道挡住经目录
  联接或短名指到基线机的情形。

任一命中：打印 `GUARD REFUSAL`（逐条列出），退出码 3，一个命令都不执行。守卫还会在
每次 vmx 改写前后重复执行。另有一条硬规则：`RemoteDisplay.vnc.ip` 不是 `127.0.0.1`
时预检直接失败——VNC 只连本机回环，绝不自己改这个键。vmx 不是合法 UTF-8 时在读取
处即拒绝（退出码 1），不读也不写。

## 前提

- `vmrun.exe` 在 `C:\Program Files (x86)\VMware\VMware Workstation\`（真跑前检查）。
- `--iso` 建议给绝对路径：脚本写进 vmx 的 ISO 路径会经 `os.path.abspath` 按**当前
  工作目录**规整为绝对路径（vmx 里的相对路径会被 VMware 按 vmx 所在目录解析、找错
  介质），但直接给绝对路径最稳妥。
- 终端建议用 UTF-8（Git Bash 默认即是）；脚本输出为 UTF-8。
- 脚本运行时通过 `sys.path` 找到同目录的 `vnc_ctl.py`（VNC 连接封装，只
  import，不改它）。它现在与脚本同目录、受版本管理（不再放在仓外）；自测
  是 `python -I -B -X utf8 tools/reinstall/test_vnc_ctl.py`（假 RFB 服务端
  上逐项对照，不连虚拟机）。打字限制（真机实测）：经 VNC 输入的文本只用
  小写字母、数字和 `+ / = - .` 这类不需要 Shift 的字符（`+` 由封装自动改发
  小键盘加号键），大写字母可以（封装显式按 Shift）但首启口令不要用；
  `type_text` 对需要 Shift 的符号（如 `@ _ " <` 等）直接报错，不会打出
  半截内容。安装各阶段的待打串（`yes`、公钥、`y`、口令）在发第一个键之前
  按同一规则整体预检，不可打即退出 1——公钥报段名与字符，口令只报位置；
  公钥须全程可打：大写、`+`、`/`、`=` 可，其它 Shift 字符不可。

## check：只读预检

```
python reinstall_candidate.py check --vmx <候选机vmx完整路径> --iso <桌面版ISO> --sha256sums <SHA256SUMS> --pubkey <SSH公钥文件>
```

打印：vmx 字节数、行尾类型（LF/CRLF）、是否纯 ASCII、displayName、vmx 目录名、
`sata0:1.fileName` 现值、`RemoteDisplay.vnc.port` / `vnc.ip` / `vnc.enabled`、
`bios.bootOrder`、全部 `ethernet*.address`、同目录 `.vmsd` 里记录的快照名（只读）、
ISO 存在性 / 大小 / sha256（与 SHA256SUMS 对）、公钥文件存在性（不打印内容）。任何
一项不符逐条列出并以退出码 2 退出。什么都不改。

## install：完整重装

```
python reinstall_candidate.py install --vmx ... --iso ... --sha256sums ... --pubkey ... --batch <批次名> [--snapshot-before <快照名>] [--execute]
```

`--snapshot-before` 给了就在停机之后、改 vmx 之前给候选机打一个快照留底现状。

步骤与人工环节（每一步之前终端都打印「[next step] 将要做什么」）：

| # | 动作 | 人工环节 |
|---|---|---|
| 1 | 预检（同 check，含守卫） | - |
| 2 | 带 `--execute` 时打印醒目的「EXECUTE: this run will really call vmrun, VNC and ssh」 | 这是真跑的最后提示；干跑无此行 |
| 3 | `vmrun list` 判断：在运行才停机；不在运行打印 already off 跳过 stop（按解析后的完整路径匹配，大小写/分隔符不敏感） | - |
| 4 | **人工确认点一**：打印「即将整盘擦除并重装：<机器名>，<vmx 路径>，ISO 摘要前 12 位」，要求原样输入机器名 | 对不上或 EOF 即退出（退出码 4），此时**什么都没改**；干跑自动确认并打印说明 |
| 5 | 在运行才 `vmrun stop hard`；（可选）`vmrun snapshot <名字>` | - |
| 6 | **按字节**改 vmx 三键：`sata0:1.fileName` = ISO 的 Windows 路径（反斜杠转义照现值写法，单/双自适应）、`sata0:1.startConnected=TRUE`、`bios.bootOrder=cdrom,hdd`。每次写之前 vmx 自己对当前文件做一份快照（`<vmx名>.pre-write-<时间戳>`，撞名加序号），写回后与这份快照逐行比较，**差异必须恰好等于本次改动的键数**，不等就把快照拷回去并停止（退出码 5）。第一次写的快照就是**装机前的原件**，结束提示会写明它的路径 | 改动前后值都打印在终端 |
| 7 | `vmrun start nogui` 起机（无界面，不抢前台），等 22 秒 | - |
| 8 | 按 vmx 里 `RemoteDisplay.vnc.port` 连 VNC（只连 127.0.0.1），截 01 | **人工确认点二（第一回车前）**：「看图 01：安装器的第一个画面在等输入吗？回车继续（Ctrl+C 退出）」——机器若没从光驱启动，后面的 yes 会打到别处；干跑自动确认并记录 |
| 9 | 盲打安装键序：ENTER（欢迎屏 continue）→ ENTER（选盘）→ `yes`（整盘擦除确认）→ **ENTER×N**（N＝公钥行之前的屏幕数，`--walk-enters` 指定，见下）→ 公钥（须全程可打，见「前提」打字限制；不可打在发键前退出）→ `y`（Proceed? [y/N]）→ 等 45 秒 → 截 07 | **每一步之后截图一张**（02–06、07），终端提示「look at it to confirm this step」。判据是人看截图 |
| 10 | **人工确认点三**：看 07 后回答 `y`=已完成继续；`r`=再打一次 y、等 45 秒、重截 07-retry-N 再问（12-09 那次人工重试就是这么做的）；**其它=退出（退出码 6）**，机器与 vmx 保持原样 | 看 07（与 retry 图）决定 |
| 11 | 确认完成后截 08；`vmrun list` 在运行才 `vmrun stop hard` | - |
| 12 | 改回 vmx：`sata0:1.startConnected=FALSE`、`bios.bootOrder=hdd,cdrom`（`fileName` 保持指 ISO——装完还要用这张盘挂载验收；同样按字节改、与本次写前快照核差异行数） | - |
| 13 | `vmrun start nogui` 起机等首启，等 28 秒 | - |
| 14 | VNC 截 09 → **人工确认点四**：提示「看图确认首启向导在等输入，回车继续」，回车后才键入口令 → getpass 输入管理口令（不回显、不进文件，打两遍：口令 → 回车 → 口令 → 回车；首启设置的两个输入栏只认回车切换与提交）→ 等 10 秒 → 截 10 | 看 09 再回车；干跑自动继续并用占位口令 |

截图目录：`<脚本所在目录>/reinstall/<批次名>/`，01-installer、02-continue、
03-disk-selected、04-erase-confirmed、05-sshkey-prompt、06-summary、
07-install-progress（重试时 07-install-progress-retry-N）、08-install-done、
09-firstboot、10-after-setup。`<批次名>` 每次重装换新的，不覆盖 12-09 的九张旧图
（它们在 `reinstall/` 根下）；该目录由脚本自建、已被 `.gitignore` 忽略。

### ENTER 数（--walk-enters）与两版安装器的屏幕清单

`yes` 之后、公钥行之前，**两版安装器同为六屏**（Hostname / Timezone / Keyboard /
Locale / Network mode / SSH public key），公钥行之前是 **5 个回车**。2026-12-15
真机逐步核实（console A 轮、desktop 一次一键一帧观察）与 ISO 实物一致（两版 ISO 的
initramfs sha256 相同，ISO 内安装器脚本与仓内本版及 `febd220` 三方一致，Timezone 屏
在 `aik-install-tui.sh` :112 无条件存在）。首试 desktop 批次官方 04/05/06 图是错帧
（逐像素相同且与真实屏幕不符，成因未明），据此下的「desktop 无 Timezone 屏、公钥被
跳过」判断已更正——装出的系统流程走完，后续阶段不受影响。

规矩：`install-walk` 前先看 **04 图**——必须是**新连接取到的稳定帧**（官方截图在
按键后可能滞后，见下）——数一遍它之后到公钥行之间有几屏，把 N 用 `--walk-enters N`
（整数 1–8，**缺省 5**）显式给脚本作覆盖项；walk 开头会打印「ENTERs before the
public key line: N」并把 N 记进 state.json 的 `walk_enters`。超出 1–8 直接拒绝
（退出 2），一个键都不发。

### 官方截图可能滞后：判读以新连接整屏稳定帧为准

真机实测（2026-12-15，desktop 批次首试）出现过三类错帧：01 为整屏条纹（安装器画面
尚未就绪）、04/05/06 逐像素相同且与真实屏幕不符、开机时输出与内核日志并发叠字。取帧
路径本身无缺陷（每张截图都是全新连接 + 非增量整屏请求，另有自测钉住），滞后发生在
VMware 一侧（nogui 下画面刷新可能滞后），仓内修不了根因。对策：`shot()` 在本阶段发过
键后，把新帧与上一张官方图**逐像素比较**，相同就等 2 秒重取（至多 3 次）；仍相同则照
常保存并打印「frame unchanged since the previous shot -- possibly stale; judge the
step with a fresh settled capture」——此时判读该步以另开新连接取得的稳定帧为准。

### 截图口径：每张都是全新连接的整屏帧

`vnc_ctl` 的取帧实现是：每次 `capture_png`（即每张截图）都**关闭旧连接、开一条全新
连接**，新连接的第一个帧请求是非增量的（`incremental=0`）、覆盖整屏，读到覆盖全部
像素才算成功（`vnc_ctl.py` 的 `frame()`/`_sync_full_screen()`/`_request_full_update()`，
与台架工具 `r8m_shot.py` 同一机制）。因此两张截图逐行相同就说明两次之间画面真的
没有变化，而不是取帧滞后；开机初（显示模式切换前后）的 01 图可能是安装器画面尚未
就绪时的帧，画面可疑就另开连接重取一张对照。

### 失败时怎么恢复

- **装机前的原件在哪**：vmx 同目录，第一次改写前的快照 `<vmx名>.pre-write-<时间戳>`
  （结束提示打印的「pre-install original vmx」就是这个文件）——它是改键之前的完整原样。
- **中途快照**：之后每次 vmx 改写前还会各留一份 `<vmx名>.pre-write-<时间戳>[-<序号>]`。
  差异行数校验失败时脚本已自动把对应快照拷回并停止。
- **怎么还原**：确认目标 vmx 后 `copy /Y <原件文件> <vmx>`（或 `cp`）覆盖，再用
  `vmrun list` / `vmrun start nogui` 起回。还原后的 vmx 是「改动前」状态。
- **光驱与启动顺序怎么改回**（手工改而非整份还原时）：
  - 光驱接通状态：vmx 里 `sata0:1.startConnected = "FALSE"`（装完应为 FALSE）；
  - 启动顺序：`bios.bootOrder = "hdd,cdrom"`（装完应为盘优先）；
  - 光驱挂载的 ISO：`sata0:1.fileName = "<ISO 的 Windows 路径>"`——这个键**不自动
    还原**，装完保持指 ISO，供后续可移动介质验收挂盘用；要清空就手工改成原值
    （预检打印过现值）。
- **盲打中途发现画面不对**：Ctrl+C 停脚本 → vmx 已在第 6 步改过、机器还在 ISO 引导
  状态 → 先 `vmrun stop hard`，还原 vmx 备份，`vmrun start nogui` 起回原状态，查截图
  找原因再重来。`--snapshot-before` 打过快照时，回滚快照是更强的还原手段（12-12 的
  0f0b487 现状没有快照留底时建议这次一定给 `--snapshot-before`）。
- **确认点二答了「其它」**（退出码 6）：机器停在安装器、vmx 是改过的——按上一条恢复。
- **vmrun 某一步失败**：脚本当场退出（退出码 5），不会带着失败的电源状态继续盲打。

## start：起机拿地址、核验文件（对象跟随 `--expect`）

```
python reinstall_candidate.py start --vmx <候选机vmx> --batch <批次名> --known-hosts <system/tools/bin/ 下按批次命名的新known_hosts文件> [--address <地址>] [--expect <期望清单>] [--execute]
```

步骤：守卫 → `vmrun list`，不在跑就 `vmrun start nogui` → 从 vmx 读
`ethernet0.address`（不写死 MAC）→ 轮询 `C:\ProgramData\VMware\vmnetdhcp.leases`
（60 次 x 2 秒；`--address` 给了就跳过）→ **第一次 SSH 连接是可见的**：ssh 询问主机
密钥时人工核对指纹后回答 yes，密钥写进 `--known-hosts` 指的**新**文件（放
`system/tools/bin/`）；旧
`cand_known_hosts` 永不读写 → 轮询 SSH（60 次 x 3 秒）跑 `hostname; uptime -p;
sha256sum`，核验对象由 `--expect` 决定（见下；不给时是桌面版三件：occ、
aik-seat-display、aik-desktop-graphics）→ 打印结果与复用行：

```
use:  AIK_VM=<displayName> AIK_VM_SSH=root@<地址>
```

`--expect <文件>`：每行「sha256 两个空格 机器上的路径」（`#` 注释与空行忽略）。给了它，
远端 `sha256sum` 的对象就取清单里列出的路径、按清单顺序；不给时固定核验桌面版三件。
清单里任何一件缺失或摘要不符：列出哪一件不符、退出码 1；全对打印 passed；机器报告的
多余文件只提示不算败。没给 `--expect` 就打印一行「not verified against an expected
list」。地址只打印到终端，不写进任何文件。失败时两类原因分开说：SSH 始终没连上
（退 255）报「ssh did not come up」；SSH 已连上但核验命令退其它非 0 报
「verification failed:」加核验命令 stderr 的最后一行——console 版没有桌面版第三件
（aik-desktop-graphics），给一份只含两件的清单即可正常核验：

```
<64位十六进制摘要>  /usr/local/bin/occ
<64位十六进制摘要>  /usr/local/libexec/aikernel/aik-seat-display
```

SSH 私钥路径取家目录 `.ssh/aikernel_ed25519`（路径可公开、内容不读）。`--known-hosts`
建议给按批次命名的新文件（如 `system/tools/bin/cand_known_hosts.<批次名>`；若重跑，已接受过的密钥
保留，不覆盖）。拒绝过一次主机密钥就删掉该新文件重跑。
干跑模式（缺省，不带 `--execute`）下 start 记录 list / ssh 调用模板（地址脱敏）与
轮询说明，不执行、不轮询。

## 子进程环境

所有 vmrun / ssh 子进程的环境里显式设置 `AIK_VM=<displayName>`（SSH 阶段再加
`AIK_VM_SSH=root@<地址>`），机器身份不靠缺省继承。

## 退出码

| 码 | 含义 |
|---|---|
| 0 | 成功 |
| 1 | 一般错误（文件缺失、vmx 非 UTF-8、SSH 没起来、期望清单不符等） |
| 2 | 预检不符（逐条列出） |
| 3 | 守卫拒绝（基线机或非候选机） |
| 4 | 清盘确认点未确认（名字对不上或 EOF），什么都没改 |
| 5 | vmrun 失败，或 vmx 改写与其写前快照的差异行数对不上（快照已拷回） |
| 6 | 安装完成与否未被人工确认（确认点二答了 y/r 之外的输入） |

## 自检（全部用缺省干跑或假文件，不带 --execute，不碰虚拟机）

- `python -m py_compile reinstall_candidate.py` 通过。
- `--help`（顶层与 check/install/start 三层）通过；install/start 的帮助写明「dry run
  unless --execute is given」。
- 守卫测试现已不在工作区（原路径 `accept/_verify/lead-reinstall/test_reinstall_candidate_guard.py`；
  2026-12-14 清理轮的核查即记录其时已不在树内，出处 `docs/ledger/cleanup/cleanup-20261214/lanes/round3-work/NOTES.md`；
  `tools/reinstall/` 下现无等价的守卫自测），当时的读数存档：
  临时目录假 vmx，SUMMARY: pass=20 fail=0。被干跑钉住的调用序列：候选机假 vmx 干跑
  install（带 --snapshot-before）恰为 [stop hard → snapshot → start nogui → stop hard →
  start nogui]，每条 vmrun 行的 vmx 实参就是 --vmx，vmx 字节不变、无备份文件产生；
  不带 snapshot 恰为 [stop hard → start nogui → stop hard → start nogui]；**缺省（不带
  --execute、stdin 给错误机器名）也是干跑：确认点自动确认、什么都不写**；基线机假 vmx
  干跑 install，记录器一条都没有（dry-run.txt 都不生成）。键序用假 VNC 类钉死：ENTER、
  ENTER、"yes\n"、ENTER×5、<公钥>"\n"、"y\n"；第一回车前的确认点干跑自动确认并记录；
  r 应答补打一次 y 并重截。另有 vmx 改写（3 键恰 3 行差异、返回的快照即写前状态；
  同值写入触发校验并恢复快照；连续两次改写后与最初原件只差 1 行）、`vmrun list` 的
  规范化完整路径匹配（大小写/分隔符不敏感、同名不同目录不混淆）、无效 UTF-8 拒写、
  正向守卫（非候选机名拒绝）、--expect 比对逻辑等格。
- `vnc_ctl.py` 自测 `tools/reinstall/test_vnc_ctl.py`（命令见「前提」）：线程里的
  假 RFB 服务端逐项字节级对照——握手、格式协商、截图 PNG 逐像素、VNC 认证、
  DES 已知答案、键序、鼠标、无人监听端口、接口覆盖、断线重连与公开异常——`SUMMARY: pass=21 fail=0`。
- 全程未运行 vmrun、未连接任何虚拟机（基线机、候选机都不连）。

## 重装之后的两件事

- guest 内的注入工具（`/root/inguest`）随盘被擦掉了；旧的宿主侧操作工具
  `vmctl.py`/`vmwin.py` 也已不在、没有可重新部署的副本——不存在「先重新部署
  再操作候选机」这一步。
- 现在的做法：命令行走 SSH 直连候选机（私钥用家目录 `.ssh/aikernel_ed25519`；
  候选机重装后主机密钥已变，本脚本的 start 子命令会用新的按批次命名的
  known_hosts 文件（放 `system/tools/bin/`），画面与键盘注入用同目录的 `vnc_ctl.py`。
