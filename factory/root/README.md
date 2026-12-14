# AIKernel @VERSION@ —— AI 即系统

本说明对应 18.0 候选构建。17.15.0 v5 的说明以该镜像内的出厂文件为准。

这是一台 AI 优先的 Linux。默认入口是文字 AI 控制台（OCC TUI）：用自然语言
管理整机；读文件、跑命令、看服务与日志、查网络与升级状态都由 AI 调用
26 件运行时工具完成，危险动作走 W2 确认并留审计。

## 两个版本

| 版本 | 内容 |
|---|---|
| console | 文字控制台；不带桌面组件，也不带图形登录卡 |
| desktop | 同一文字控制台，另带图形登录卡和可卸载的桌面组件（native / X11 / Web） |

两版都从同一个 AI 控制台启动。桌面组件只影响 VGA 登录卡和图形席位；串口
始终是文字入口。系统默认模式在 `/etc/aikernel/console.d/default-mode.conf`
（desktop 版为 `desktop`，console 版不带这个文件）；桌面组件全部卸载后会
回到 `console`。

## 首次启动

1. 开机从 VGA tty1 或串口 ttyS0 进入登录门。
2. 首次使用按提示设置 **admin 密码（≥6 位）**。admin 是日常控制台账号，
   在 `wheel` 组，可用 `sudo` 与 `aikctl`。
3. 登录后直接进入 OCC TUI。root 是独立特权目标，只有 gate 文件里存在
   root 条目时才会出现。系统 root 口令在出厂时锁定。
4. 凭据文件 `/etc/aikernel/console-gate`（0640 root:aik-gate）由登录门
   自己维护；`console-gate.last*` 只记录各席位上次登录的用户名。

## 控制台入口

- **VGA tty1** 由 `aik-console` 接管，登录门通过后进入 OCC TUI。
- **VGA tty2** 提供普通登录。图形登录卡上按 `Ctrl+Alt+F2`，fbterm/OCC
  会话中按 `Alt+F2`。用首启设置的 admin 密码进入 bash。
- **串口**：ttyS0 自动登录后同样进入 `aik-console`；桌面组件卸载或图形
  链路故障时，串口始终提供文字入口。
- **SSH 普通登录**以 `ssh user@host` 进入账号原有的 shell，出厂 root 与首启
  admin 均为 bash。sshd 使用公钥认证，root 允许密钥登录。
- **SSH AI 会话**以 `ssh -t user@host ai` 进入 OCC TUI。`-t` 分配交互终端。
  OCC 使用 SSH 登录账号的 UID、模型配置与授权档。管理员可在服务器用
  `journalctl -b -t aik-console | grep -F 'session-start channel=ssh'`
  查看会话启动记录。

安装向导中的 SSH 公钥写到 root 的 `/root/.ssh/authorized_keys`。如以 admin
连接，先在系统中把公钥配置到 admin 自己的 `~/.ssh/authorized_keys`。

## 启动与救援

- 装机盘 GRUB 默认进入正常启动，也提供 `verbose`、`serial console` 和
  `recovery shell`。在菜单按 `e` 可临时编辑本次参数，按 `c` 打开 GRUB 命令行。
- 装机盘的 `recovery shell` 以 root 启动 bash。需要重挂载根分区时，先挂载
  proc 和 sysfs，再执行 `mount -o remount,rw /`。修复完成后执行 `sync`，
  然后 `reboot -f`。
- 从安装介质选择 `Rescue existing AIKernel system`。选中已有系统后，默认以
  只读方式进入其 bash。需要修复时在挂载提示输入 `rw`。退出 shell 后，救援器
  卸载自己的挂载点，按提示重启。
- GRUB 和 ISO 的救援 shell 都允许有物理访问权限的人取得 root。日常运维可用
  tty2 的 admin 账号。

## OCC TUI 常用命令

| 命令 | 作用 |
|---|---|
| `/help` | 命令列表与补全 |
| `/tools` | 当前注册的运行时工具 |
| `/models` | 选择本地 ollama 或云端 OpenAI 兼容模型 |
| `/status` | 会话、模型、内核与控制面状态 |
| `/sessions` | 列出/恢复会话 |
| `/new`、`/clear`、`/delete`、`/rename` | 会话管理 |
| `/compact`、`/autocompact [on\|off]` | 手动/自动上下文压缩 |
| `/memory [status\|write on\|write off]` | 长期记忆检索与写回开关 |
| `/plan`、`/unplan` | 只读调研门（会话级） |
| `/undo`、`/redo` | 会话内撤销/重做 |
| `/tasks` | 后台任务面板 |
| `/sandbox`、`/trace`、`/lease` | 沙箱、链路追踪与租约状态 |
| `/config [get <key>]` | 只读配置概览（密钥只显示是否配置） |
| `/su`、`/su 0` | 身份提升/落下（可信输入面） |
| `/exit` | 注销 |

`/shell` 已退役；系统命令由 AI 通过沙箱工具执行，交互输入里没有 shell
逃逸面。

## 26 件运行时工具

读面（免确认）：`read` `glob` `grep` `service_status` `log_query`
`process_list` `disk_usage` `pkg_status` `session_list` `boot_status`
`firewall_status` `time_status` `cgroup_status` `upgrade_status`
`conntrack_list` `file_hash` `policy_status` `audit_status` `recall`

写/执行面：`bash`（沙箱）`write` `edit` `rm` `mv` `mkdir`
`config_write_network`（固定写 systemd-network 文件，恒 W2）

写域＝工作目录 ∪ `/tmp` ∪ `/var/ai` ∪ `$HOME`，`~/.occ` 恒拒；`bash` 在
独立沙箱视图里执行，与宿主只共享工作目录。

## 授权档与 W2

`/etc/aikernel/policy.conf` 的出厂档位：

| 身份 | 档位 | 说明 |
|---|---|---|
| root | privileged | 控制台 root 路径 |
| wheel | confirmed | 日常管理员（admin 在 wheel） |
| default | restricted | 普通用户 |

W2 动作（`nft`/`kill`/`mount`/`dd`/`reboot`、越界写、网络配置等）受 OCC
的授权档与交互确认约束。SSH AI 会话沿用登录账号的权限，普通 SSH 终端沿用
系统账户权限。无头 `/ask` 拒绝 W2。审计记录可从 `/proc/ai/audit` 与
`aikctl audit` 查看。

## 模型

- `/models` 选择通道：本地 ollama（`127.0.0.1:11434`，出厂不预装模型）
  或云端 OpenAI 兼容服务（`base_url`、`api_key`、`model` 三参数）。
- 模型配置在 `~/.aikernel/model.toml`（0600），按用户隔离。
- SME 长期记忆由 `aikernel-memory.service` 提供（`127.0.0.1:8000`）；
  上下文压缩服务在 `127.0.0.1:8762`。

## 程序化入口（HTTP API）

`aikernel-api.service` 开机自启，监听 `127.0.0.1:8761`。本机授权管理员可直接调用。

```sh
read -r api_token < /etc/aikernel/api-token
printf 'header = "Authorization: Bearer %s"\n' "$api_token" |
    curl --config - -H 'Content-Type: application/json' \
         -d '{"question":"系统健康吗"}' http://127.0.0.1:8761/ask
unset api_token
```

远程调用先在客户端建立只监听回环的 SSH 隧道。

```sh
ssh -N -L 127.0.0.1:18761:127.0.0.1:8761 user@host
```

调用方使用有权读取 `/etc/aikernel/api-token` 的管理员安全提供的令牌，向
`http://127.0.0.1:18761/ask` 发送同样的请求。`GET /health` 也使用 Bearer
认证。安装时随机生成的 token 文件权限为 0600。缺少令牌返回 401，令牌错误或已失效返回 403。
API 走无头 `occ -p`，交互操作使用 `ssh -t user@host ai`。

## 服务与端口（只绑回环）

| 服务 | 端口 | 说明 |
|---|---|---|
| aikernel-api | 8761 | POST /ask、GET /health（Bearer） |
| autocondense | 8762 | 上下文压缩 REST |
| aikernel-memory（SME） | 8000 | 记忆检索 |
| ollama | 11434 | 本地模型引擎 |
| desktopd（仅 desktop 版席位） | 8091 | Web 桌面，按登录 UID 启动 |

## 桌面组件（仅 desktop 版）

desktop 版在 VGA 登录门使用图形登录卡（`aik-greeter`，仍在同一条
`occ --console-gate-only` 认证链上），并在登录后按默认模式拉起 Web 桌面
席位。三个可选组件：

- `aik-desktop`：native 图形客户端运行件
- `aik-desktop-x11`：X11 兼容客户端
- `aik-desktop-x11-runtime`：Xvfb 与 X11 运行时（含 `/etc/aikernel/X11-RUNTIME.json`）
- `aik-desktop-web`：Web 桌面运行件与图形登录卡

查看状态与卸载：

    aik-upgrade status components
    aik-upgrade uninstall component aik-desktop-web

完整移除顺序为 native → x11 → x11-runtime → web。卸载 Web 组件会删掉
图形登录卡，保留底座 `fbterm` 包装器，登录门自动回文字；全部卸载后系统
默认模式回到 `console`。重装先恢复 x11-runtime，再按 native/x11/web
安装对应组件包（`aik-upgrade install userland --component <id> <包> <sha256>`）。
用户会话、`~/.occ`、模型配置、SME 数据与审计不随组件卸载删除。

## 日志与审计

    journalctl -b                     # 本次启动
    journalctl -u aikernel-api -b     # 单个服务
    journalctl -p err -b              # 只看错误
    tail -f /var/log/aik-console/admin.log   # 控制台会话
    cat /proc/ai/audit                # 审计链头

`/root/aik-console.log` 记录登录门的 gate-start/gate-exit；`/root/aik-console.err`
记录门阶段的 stderr。

## 升级与恢复

- 大版本升级走 `aik-upgrade` 的 A/B 槽与金丝雀确认，不自动重启。
- `unattended-upgrades` 出厂显式禁用；需要安全补丁时手动
  `apt update && apt upgrade` 或走 AI 控制台。
- 桌面组件损坏/卸载后，文字控制台和串口入口不受影响；图形登录卡初始化
  失败时门会自动回文字 `fbterm`。

## 安全基线

- 登录门凭据 `console-gate` 0640 root:aik-gate；密码哈希 `$6$`。
- 写面越界、危险命令与网络配置走 W2；审计链只读入口 `/proc/ai/audit`。
- API token 0600；API 默认只绑回环；SSH 仅密钥。
- 防火墙入站默认拒绝，仅回环、已建立连接、ICMP 与 SSH(22)；出站不限。

更多架构与验收材料见仓库 `docs/design/architecture/`；首次启动的一屏速查在
`/etc/aikernel/first-boot-guide.txt`。
