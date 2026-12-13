# 控制台与远程入口

> 2026-12-13 重组（R07-2、R04-6）：「入口」的唯一家是本文；装机与启动流程的现状唯一家是 [install-boot-flow.md](install-boot-flow.md)。两阶段控制台与席位状态摘自多用户历史设计稿 §15（CON-11），自此现行机制以本文为准。状态标法按 R07-8。

## 入口一览（现行）

| 入口 | 使用方式 | 认证 / 身份 | 落地 |
|---|---|---|---|
| VGA tty1 | `getty@tty1` autologin root → `aik-console` | gate（admin/root 条目） | OCC TUI；desktop 版门阶段先走 greeter 图形卡 |
| VGA tty2 | `getty@tty2` | 普通 login | admin 密码进 `/bin/sh`（dash）；v5 desktop QEMU 已验证 |
| 串口 ttyS0 | `serial-getty@ttyS0` autologin root → `aik-console` | gate（文字） | OCC TUI；不经过 fbterm |
| SSH | `/dev/pts/*` | sshd 仅密钥 | bash（登录 shell） |
| SSH AI 会话 | `ssh -t user@host ai`，分配 PTY | OCC 使用该 SSH 账号的 UID、模型配置和既有授权档 | OCC TUI（装机 Plan P3 起，`ec20f25`） |
| HTTP API | 回环 `127.0.0.1:8761` `POST /ask` | 独立的 API Bearer token | 无头 `occ -p` |
| Web 桌面 | `aik-desktop`（席位进程） | 登录席位用户 | 同一 OCC（读面缺省只读，写面按档位确认） |

安装向导可为 root 登记一行公钥。使用 admin 时，在系统中为 admin 单独配置公钥。
系统 root 口令在候选版出厂时锁定，sshd 允许 root 通过密钥登录。
管理员可在服务端查阅 SSH AI 会话的 journal 启动记录。

```sh
journalctl -b -t aik-console | grep -F 'session-start channel=ssh'
```

远程程序化调用通过 SSH 隧道转发回环地址。

```sh
ssh -N -L 127.0.0.1:18761:127.0.0.1:8761 user@host
```

向客户端 `http://127.0.0.1:18761/ask` 发送 `POST` 请求，JSON 字段为 `question`。
Bearer token 由有权读取服务端 `/etc/aikernel/api-token` 的管理员提供。缺少令牌返回
401，令牌错误或已失效返回 403。`/ask` 运行无头 `occ -p`，交互任务使用 SSH AI 会话。

## 17.15.0 v5 已交付路径

v5 于 2026-12-02 前后交付：发布记录见 [出厂日账 2026-12-01 的「B7-1 17.15.0 双 ISO 与桌面可卸」节](../../ledger/daily/2026/2026-12-01.md)（发布基线 `cfe142e`，核验见 12-02 日账）。当时的装机、启动与入口细节全文快照见 [装机与启动 v5 快照（已归档）](../../archive/architecture/install-boot-flow-v5-snapshot.md)；本页不再维护旧入口图（R07-2）。

## 启动到登录门

```text
UEFI/BIOS → GRUB → 内核（无 initramfs）→ systemd
  → getty@tty1（autologin root）→ /root/.profile → aik-console → gate → OCC TUI
  → serial-getty@ttyS0（autologin root）→ aik-console 文本 gate → OCC TUI
  → getty@tty2（普通 login）→ admin 的 /bin/sh（dash）
  → SSH /dev/pts/* → bash
```

- `aik-console` 把 tty1–3 归为 VGA 席位；当前启用的是 `getty@tty1`（VGA）
  与 `getty@tty2`（普通 login），ttyS0 走 `serial-getty@ttyS0`。
- tty2 是发行版 getty。v5 desktop QEMU 中，SETUP 后重启，在图形登录卡按
  `Ctrl+Alt+F2`，用 SETUP 设置的 admin 密码登录，进入 `/bin/sh`（dash）。
  同一组合键在已进入的 fbterm/OCC 会话中本次未切换。17.15 的首启指南与
  `/root/README.md` 未收录 tty2。
- SSH 登录后就是 bash；17.15 没有 `ai` 命令，也没有 SSH AI 入口。
- 串口席位不经过 fbterm；图形登录卡只作用于 VGA 门阶段。

## 首启

- 首次进入 gate 是 SETUP：设置 admin 密码（≥6 位）。admin 在 `wheel` 组。
  gate 文件存在 root 条目时才出现 root 目标。v5 desktop ISO 的 shadow 已带
  root 密码哈希，SETUP 后 `passwd -S root` 仍为 `P`。root 实际登录未测。
- 认证通过后进入 OCC TUI。B7-3 的首启指南
  `/etc/aikernel/first-boot-guide.txt`（24 行、26 件运行时工具）在认证后的
  首次会话出现，任意键跳过，最多 1.2 秒；会话阶段先播 ≤0.6 秒 ASCII 动画，
  清屏后才 `exec /usr/bin/fbterm`。
- 桌面版 VGA 门阶段是图形登录卡（B7-2）；greeter 只随 `aik-desktop-web`
  组件包，console 版没有，卸载 Web 组件即回文字门。
- 桌面默认模式：`/etc/aikernel/console.d/default-mode.conf` 首行 `desktop`
  才拉起桌面席位；`console` 或缺文件回文字控制台。console 版 ISO 不带该文件，
  desktop 版写 `desktop`；桌面组件全部卸载后回 `console`。

## 回退

- desktop 版门阶段：`AIK_CONSOLE_GATE_ONLY=1` 且
  `/usr/local/libexec/aikernel/aik-greeter` 可执行时走图形卡；否则文字门。
- 卸载 `aik-desktop-web` 组件即移除 greeter，包装器自动回文字门；
  卸载全部桌面组件后 `default-mode.conf` 回 `console`。
- 串口始终是文字入口，不依赖图形链路。
- v5 desktop QEMU 中，从重启后的图形登录卡按 `Ctrl+Alt+F2` 可进入 tty2。
  同一组合键在已进入的 fbterm/OCC 会话中本次未切换。

## 候选版入口（装机 Plan P0–P3）

R07-4：版本号只有一处真值（`build/VERSION`），本文不再自拟版本号；下述候选特性实际指装机 Plan P0–P3 的落地提交 `9039fb4`（P0 计划/执行拆分）、`f75a8bc`/`b4fada5`（P1 向导与串口冲刷）、`5ceadb6`（P2 版本化 GRUB 与 ISO 救援）、`0f385ea`/`ec20f25`（P3 SSH 与 SSH AI 入口）。

候选版的 VGA tty1 和串口 ttyS0 仍经 `aik-console` 与 gate 进入 OCC TUI。图形登录卡
按 `Ctrl+Alt+F2`，fbterm/OCC 会话按 `Alt+F2`，可在 tty2 以首启 admin 密码登录 bash。
装机盘与 ISO 的救援方式见 [装机与启动流程](install-boot-flow.md)。

候选版出厂：装机盘 GRUB 提供正常启动、`verbose`、`serial console` 和 `recovery shell`；
安装介质提供交互安装、无人值守安装、verbose 交互安装和 ISO Rescue（见
[装机与启动流程](install-boot-flow.md)）。

## 两阶段控制台与席位状态（CON-11）

> 本节摘自多用户历史设计稿 [multi-user-console.md](../../designs/console/multi-user-console.md) §15（2026-12-13 起，现行机制以本节为准，R04-6）；设计稿其余部分归历史。


> 修 §3 的假切换：登录门在 occ 进程内、occ 的身份由「上一轮 .last」
> 先定，改名登录只换密码校验对象、不换进程 uid（P-2 Phase A 起即
> 如此）。本节把「认证身份 = 会话身份」定为不变量，控制台拆成两个
> 进程阶段；gate 只当特权验密者，不做 setuid 助手。

### §15.1 两阶段

```
阶段 G（gate，root）:  aik-console(root) → occ(AIK_CONSOLE_GATE_ONLY=1)
   occ main 早期只跑 tui_gate_enter()：成功 _exit(0) / 退出失败 _exit(1)，
   绝不进会话（不 open db、不读 policy/模型/catalog/provider）。凭据与
   per-seat .last 都由 root 写（gate 是特权验密者，权限面只剩门本身）。
   结果出带外 marker：/run/aik-console-gate.<seat>，格式
   `<ver> <0|1> <门实际认证的用户名|->`（fbterm 吞退出码，与 P-47 同因）。
阶段 S（session，认证身份）: aik-console 读 marker → 以该用户 uid 走
   v9 setpriv 链起 occ（GATE_SKIP=1 旁路门，AIK_CONSOLE_AUTHED=<user>
   供诊断）。会话进程 getuid() == 认证用户；档位/家目录/审计/数据面
   全部随该 uid。
```

- **不变量**：阶段 S 的目标 uid 只来自阶段 G marker 的认证用户名；
  两阶段模式下 marker 必须是 `2 0 <合法用户名>`。`2 0 -`（skipgate
  旁路）、无 marker、旧格式、坏格式一律回登录门——**绝不**回落
  `.last`/admin（那等于未认证直进会话）。
- marker 写侧：固定 `/run`（root tmpfs），**无 /tmp 回落**（/tmp 任何
  用户可预置同名符号链接，而 marker 是「下一个 uid」的信任源）；
  `unlink → open(O_CREAT|O_EXCL|O_NOFOLLOW,0600) → fchmod/fchown`，
  写失败=不产出 marker=console fail-closed。每轮阶段 G 前清旧 marker，
  读后即焚。
- 退出码：阶段 G 非 0 → console 退 0（getty 回来重新进 G）；阶段 S
  rc=71（/exit）→ 退 0；rc=70（/zoom）→ 直接重起阶段 S；其它（72
  看门狗等）→ sleep 2 回阶段 G（重新认证，不静默续跑）。

### §15.2 席位状态

- 席位按 tty 判：tty1–3=`vga`（fbterm 链）、ttyS*=`serial`。
- 状态文件 `/var/lib/aikernel/console-gate.last.vga|.serial`
  （root:root 0600，root 写）。VGA 与串口各读各写，互不覆盖——
  §5 所谓「双用户并发」在控制台面上由此成立。
- 旧全局 `.last` 只作首次迁移来源（拷贝后不再依赖）；阶段 S 成功后
  反向同步一份到旧全局，让旧 console（只读全局）仍能工作。
- 登录框预填走 per-seat 路径（`AIK_CONSOLE_GATE_LAST`，env 契约沿用）。

### §15.3 fail-closed 边界（安全取舍）

目标用户**有** OS 号 → 正常 setpriv 会话（uid=0 的 root 条目=显式
root 会话）。目标用户**无** OS 号：

- 目标名是 `admin` 且 gate 文件有 admin 条目 → 先试出厂归位
  （`aikctl user add admin --wheel --from-gate`）；aikctl 缺席/失败
  才允许旧盘升级的 root 回落（warning 日志）。admin 本是 wheel、
  可 `/su` 的角色，且回落会话仍要过旧门密码——旧盘不砖。
- 其它任何用户名（alice/bob…）→ 记日志 + 屏上人话 + 回登录门，
  **绝不回落 root**（否则「改用户名+自己密码」就能拿 root 会话）。
- 空/非法用户名按 admin 处理（现行为），同样只走上面那条 admin 例外。

### §15.4 兼容与能力探针（新旧件过渡必须 fail-safe）

- 新 console + 旧 occ 的陷阱：旧 occ 不认 `AIK_CONSOLE_GATE_ONLY`，
  若以 root 起它会直接进会话=提权。所以新 occ 提供无副作用探针
  `occ --console-gate-version`（只打印 `occ-console-gate 2` 退 0，
  不读配置/不建库/不碰终端；旧 occ 未知参数退 2）。console 启动时
  先跑探针：通过才走两阶段；不过则整体回退 v12.1 单阶段（按 `.last`
  降权起 occ、不传 GATE_SKIP），并在 root 日志记 `two-phase=0`。
- 旧 console + 新 occ：没有 GATE_ONLY 就按老单阶段跑；per-seat 文件
  缺席也能工作（gate 预填回落 admin，与 v12.1 等价）。
- 过渡期已知残余（如实）：回退单阶段时，「改名登录但进程身份是
  .last」的 CON-11 本缺陷仍在（旧 occ 内无法修）——这是过渡窗口的
  安全取舍，日志可辨；升级 occ 后即消失。

### §15.5 威胁模型与旧面去留

- **用户可写通道不得决定下一个 uid**：`.last`（per-seat 与旧全局）、
  gate marker 全为 root 写；gate 文件仍按 DEC-07 过渡 0640
  root:aik-gate（`gate_perm_fix` 每轮归一），本棒不动组读面——
  组内用户可离线读他人 `$6$` 哈希的代价已登记，收口留 DEC-07 阶段 2。
  §15.1 的 gate 是该方向的轻量实现（特权进程代验密），不是 setuid
  助手：没有新的 setuid 二进制，也没有把 gate 文件交给非 root 写。
- 残留（登记）：①skipgate（`ai.skipgate=1`/`AIK_CONSOLE_GATE_SKIP`）
  在全新盘上会因「无认证身份」反复回登录门（诚实拒绝，不静默进
  admin）；②旧 console 直接起 occ 时，per-seat 语义不生效（仍全局
  `.last`）；③CON-11 的 W-7 散件真机章（142）已于 11-25 完成——串口 alice + VGA
  bob 与反向 VGA alice + 串口 bob 两组同时在线均实证，回滚后逐字节
  复原；证据 `打版机证据目录 k10-evidence/con11-1125/`。

