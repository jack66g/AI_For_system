# 控制台入口总图（17.15.0 现状）

一页说明从开机到 AI 会话的入口。图中为 17.15.0 已交付路径；目标项
（SSH `ai`、首启指南新增 tty2、18.0 安装向导/Recovery）见文末。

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

## 入口对照

| 入口 | 单元 / 路径 | 认证 | 落地 |
|---|---|---|---|
| VGA tty1 | `getty@tty1` autologin root → `aik-console` | gate（admin/root 条目） | OCC TUI；desktop 版门阶段先走 greeter |
| VGA tty2 | `getty@tty2` | 普通 login | v5 desktop QEMU 已验证用 SETUP 设置的 admin 密码进入 `/bin/sh`（dash） |
| 串口 ttyS0 | `serial-getty@ttyS0` autologin root → `aik-console` | gate（文字） | OCC TUI；不经过 fbterm |
| SSH | `/dev/pts/*` | sshd 仅密钥 | bash |
| Web 桌面 | `aik-desktop`（席位进程） | 登录席位用户 | 同一 OCC（只读面） |

## 回退

- desktop 版门阶段：`AIK_CONSOLE_GATE_ONLY=1` 且
  `/usr/local/libexec/aikernel/aik-greeter` 可执行时走图形卡；否则文字门。
- 卸载 `aik-desktop-web` 组件即移除 greeter，包装器自动回文字门；
  卸载全部桌面组件后 `default-mode.conf` 回 `console`。
- 串口始终是文字入口，不依赖图形链路。
- v5 desktop QEMU 中，从重启后的图形登录卡按 `Ctrl+Alt+F2` 可进入 tty2。
  同一组合键在已进入的 fbterm/OCC 会话中本次未切换。

## 不是 17.15 现状

- SSH `ai` 命令与 `ssh -t host ai` 的 AI 会话；
- tty2 作为文档化入口（含 `Ctrl+Alt+F2` 指南）；
- 18.0 的安装向导、GRUB Recovery / Verbose、ISO Rescue。

这些只在宿主 `docs/plans/integrated-system/install-boot-flow-plan-2026-12-02.md`
（管理计划，不在本仓）中作为目标描述。
