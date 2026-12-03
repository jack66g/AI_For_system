# 控制台与远程入口

## 17.15.0 v5 已交付路径

```text
                         VGA tty1
                            │ getty@tty1 (autologin root)
                            ▼
                 ┌─────────────────────────────┐
                 │ aik-console 阶段 G（gate）   │
                 │  desktop 版：greeter 图形卡  │
                 │  console 版：文字门          │
                 └──────────────┬──────────────┘
                                │ 认证通过
                                ▼
                 ┌─────────────────────────────┐
                 │ aik-console 阶段 S（session）│
                 │  B7-3 动画 / 首启指南（首次）│
                 └──────────────┬──────────────┘
                                ▼
                      fbterm（包装器）→ occ TUI
                      desktop 版认证后可拉起席位桌面

ttyS0 ─ serial-getty (autologin root) ─▶ aik-console 文本 gate ─▶ occ TUI
tty2  ─ getty (普通 login) ───────────▶ admin 的 /bin/sh（dash）
SSH /dev/pts/* ──────────────────────▶ bash（17.15 无 ai 命令）
```

### 入口对照

| 入口 | 单元 / 路径 | 认证 | 落地 |
|---|---|---|---|
| VGA tty1 | `getty@tty1` autologin root → `aik-console` | gate（admin/root 条目） | OCC TUI；desktop 版门阶段先走 greeter |
| VGA tty2 | `getty@tty2` | 普通 login | v5 desktop QEMU 已验证用 SETUP 设置的 admin 密码进入 `/bin/sh`（dash） |
| 串口 ttyS0 | `serial-getty@ttyS0` autologin root → `aik-console` | gate（文字） | OCC TUI；不经过 fbterm |
| SSH | `/dev/pts/*` | sshd 仅密钥 | bash |
| Web 桌面 | `aik-desktop`（席位进程） | 登录席位用户 | 同一 OCC（只读面） |

### 回退

- desktop 版门阶段：`AIK_CONSOLE_GATE_ONLY=1` 且
  `/usr/local/libexec/aikernel/aik-greeter` 可执行时走图形卡；否则文字门。
- 卸载 `aik-desktop-web` 组件即移除 greeter，包装器自动回文字门；
  卸载全部桌面组件后 `default-mode.conf` 回 `console`。
- 串口始终是文字入口，不依赖图形链路。
- v5 desktop QEMU 中，从重启后的图形登录卡按 `Ctrl+Alt+F2` 可进入 tty2。
  同一组合键在已进入的 fbterm/OCC 会话中本次未切换。

## 18.0 候选版入口

候选版的 VGA tty1 和串口 ttyS0 仍经 `aik-console` 与 gate 进入 OCC TUI。图形登录卡
按 `Ctrl+Alt+F2`，fbterm/OCC 会话按 `Alt+F2`，可在 tty2 以首启 admin 密码登录 bash。
装机盘与 ISO 的救援方式见 [装机与启动流程](install-boot-flow.md)。

| 入口 | 使用方式 | 身份 |
|---|---|---|
| 普通 SSH | `ssh user@host`，远程命令也由登录 shell 执行。出厂 root 与首启 admin 的 shell 为 bash | sshd 验证该账号的公钥 |
| SSH AI 会话 | `ssh -t user@host ai`，分配 PTY 后进入 OCC TUI | OCC 使用该 SSH 账号的 UID、模型配置和既有授权档 |
| HTTP API | 在回环地址 `127.0.0.1:8761` 上调用 `POST /ask` | 独立的 API Bearer token |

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
