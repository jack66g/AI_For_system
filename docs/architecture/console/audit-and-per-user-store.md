# 审计账本与按用户存储

> 固定头部（2026-12-13 补，合并对照表 audit 行）：CON-02(g)/(h)，2026-12-05 第五批落地；本文描述现行行为，状态标法按 R07-8。审计行格式的事实钉见 `user/services/aik-auditd/aik-auditd.c` 与 [轨迹协议](../telemetry/trace-schema.md)。

CON-02(g)/(h)，2026-12-05 第五批。两件事：审计行多一份只有 root 能写的正式账本；普通用户的租约和确认请求按 uid 分目录，root 仍用原全局目录。

## 审计账本

`aik-auditd` 以 root 常驻，监听 `/run/aik-auditd.sock`（0666）。用户态的三族写入口（策略判定、netlink 工具、执行器）把审计行发给它。守护只信内核给的凭据（`SO_PASSCRED`），`uid=`、`user=`、`mode=` 三个身份字段由守护重算，报文里出现身份键整包拒收。

审计套接字是套接字激活的（`aik-auditd.socket`），单元设 `PassCredentials=yes`：systemd 建套接字那一刻就设 `SO_PASSCRED`，开机最早排进队列的行也带着发送方凭据（2026-12-11 提交 `b0eaecf`）。守护收到没有凭据的行——报文完全没有控制消息，或凭据是空壳（pid 0 且 uid、gid 都是溢出值，常量钉在 65534）——丢掉这一行并在 stderr 说明（`drop: no peer credentials`），不写进账本。权衡：丢一行是丢审计，但一行身份是假的审计（root 的动作被记成 nobody/restricted）比没有更坏；套接字单元带上该选项之后，开机那一瞬排队的行本来就带凭据；真实的 nobody 进程 pid 非零，照常记录。守护自己启动时的 `setsockopt(SO_PASSCRED)` 保留：手工/夹具运行路径的凭据从它开始记，套接字激活路径上再设一次同值幂等无害。

| 项 | 事实 |
|---|---|
| 正式账本 | `/var/log/aikernel/audit.log`，文件 `0600`、目录 `0700`，均属 root；上限由 `aik-log-trim` 维持（追加日志 >8 MiB 保尾 4 MiB，见 `factory/README.md` 的 `aik-log-trim` 行） |
| 影子副本 | `~/.aikernel/audit.log`，属主 `0600`。`home` 与 `.aikernel` 逐级用目录 fd 加 `O_NOFOLLOW` 打开并核属主；影子写失败不影响账本 |
| 守护不在时 | 回退到原来的本地写路径，行内容不变 |
| 限速 | 每 uid 60 秒 600 行，超限丢弃，并在账本记一行 `auditd-rate-limit` |
| 来源归因 | `src_pid`、`src_exe` 是尽力归因。`/proc/<pid>` 属主与凭据 uid 不符时，`src_exe` 记 `pid-unverified` |
| 读面 | `aikctl audit tail --user <号>` 读账本里该用户的行；账本不在时回退读该号家目录的影子 |
| 旧日志 | `aik-audit-migrate` 在守护启动前一次性把旧影子日志并入账本，重复执行无变化 |

同 uid 的用户仍能改自己的影子副本。本件防的是「用户改写审计行的唯一副本」，影子副本不是信任锚，正式账本只有 root 能写。

当用户副本是本人所有且单链接的普通文件，权限与 `0600` 不符时，守护从正式账本最后 1 MiB 中恢复该 UID 的完整记录，并以 `0600` 的私有文件替换副本。路径形状、属主或链接不符时跳过。正式账本保留完整权威记录。

## 按用户存储

| 位置 | 形状 | 谁写 |
|---|---|---|
| `/var/lib/aikernel/leases/` | 文件 `0600` root | root，不变 |
| `/var/lib/aikernel/leases.d/<uid>/` | 目录 `0750 root:<主组>`，文件 `0640 root:<主组>` | root 签发，该用户只读 |
| `/run/aikernel/confirm.d/<uid>/{pending,approved,consumed,denied}` | 目录 `0700 <uid>:<主组>` | 用户本人写自己的请求和自批；root 代批的产物是 `0640 root:<主组>` |

- 中间层 `leases.d`、`confirm.d` 是 `0711 root:root`：可穿越，不可列目录。
- 预建有三处：`aik-console` 登录时、`aik-user-store-init` 开机时、`aikctl user add` 建号时。前两处形状不符就跳过并记日志，不阻塞登录；`aikctl` 是事务面，形状不符则建号失败并回滚。
- 已存在的目录只核对，不按路径 `chown` 或 `chmod`；只有 root 刚新建的条目才定权。`<uid>` 一层归用户控制，子目录里换成符号链接送不出任何权限。
- root 代批走目录 fd：从 `confirm.d` 的父目录起逐级 `openat`，任何一级是符号链接就整体失败，待确认的请求保留。
- 生产路径下用户无法自签租约：租约面是 `0750`，组没有写位。

生产 OCC 的租约与确认目录环境覆盖只接受真实及有效 UID 都为 0 的部署进程。普通用户使用预建的本人目录。TTY 与离线查询采用同一规则，非特权单测的字段覆盖用独立编译的测试夹具。

## 升级、迁移与回滚

| 场景 | 行为 |
|---|---|
| 升级，root 已有租约 | 留在全局 `leases/`，root 流程不变 |
| 升级，全局里有普通用户的租约 | `aik-user-store-init` 移到 `leases.d/<uid>/`，改成 `0640 root:<主组>`；对不上号的移到 `leases.d/unassigned/` |
| 升级时还在等待确认的请求 | `/run` 重启即清，请求方收到拒绝后重发 |
| 回滚到旧版 occ 或 aik-console | root 的租约照常；普通用户的租约旧版读不到，加载时报「不存在」，按失败处理。需要时由 root 手工移回：`mv /var/lib/aikernel/leases.d/<uid>/*.json /var/lib/aikernel/leases/`，再 `chown root:root`、`chmod 0600`。不做自动反向迁移，避免两份漂移 |
| 旧版 aik-console 配新版 occ | 不受影响，租约与确认都在 occ 进程内，console 只多做目录预建 |
| 回滚审计账本 | 停掉 `aik-auditd.socket`，三族写入口自动回退本地写。账本文件保留 |

## 待定

- 主组守卫只查 passwd 里的主组。经补充组持有同一 gid 的用户仍能读 `0640` 的租约文件。（2026-12-13：本项已登记主任务书待决事项表，由瘦身单落笔；登记出处 GOV04-D 交付 handoff-I。）
