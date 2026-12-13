# tools/ — 运维与验证脚本

本目录只放可复用的宿主/监测机脚本与部署模板，不随出厂镜像安装。
出厂镜像的 `/usr/local/bin`、`/usr/local/sbin` 内容以 `factory/` 配方为准。

## console-watch.sh

在**独立监测机**上运行的 SSH 探针。每次调用做一次非交互 SSH 往返并执行
`true`；连续三次失败只记一条 `UNREACHABLE`，持续失败不重复；恢复后只记一条
`RECOVERED`。状态留在监测机，不依赖目标机的 AI 或控制台进程存活。

```sh
bash tools/console-watch.sh <state-dir> <user>@<target-host>
```

- `<state-dir>` 必须是调用者所有、权限 `0700` 的目录；状态文件 `state` 为
  `0600`，内容两行：目标、连续失败数（0–3）。同一目录只能绑定一个目标；目标
  变更会以退出码 2 拒绝，且不覆盖原状态。
- 事件同时写入监测机 syslog（`logger -t aik-console-watch`）和 stdout；正常时
  无输出。退出码：0 正常完成，2 参数/状态目录/目标不匹配。
- 目标账号只需能通过既有 SSH 配置非交互登录并执行 `true`；建议用专用账号或
  在 `authorized_keys` 上限制 `command="true",no-pty,no-port-forwarding,...`。
  监测机的 `known_hosts` 必须预先登记目标公钥，脚本使用
  `StrictHostKeyChecking=yes`。
- 建议巡检间隔 1 分钟（约 3 分钟确认失联）；低频场景可用 5 分钟（约 15 分钟
  确认）。定时器模板见下。

### 可选外部通知钩子

设置环境变量 `AIK_CONSOLE_WATCH_NOTIFY` 为一个**绝对路径的可执行文件**即可。
每次产生事件时恰好调用一次，参数固定为：

```
<通知程序> UNREACHABLE|RECOVERED <SSH 目标>
```

钩子在监测机上运行，可以是 webhook、邮件或自定义 logger 的包装脚本；目标机
不需要安装任何东西。钩子有 15 秒超时（`timeout --kill-after=2s 15s`）。
钩子缺失、不可执行或失败只在 stderr 提示，不改变探针的退出码、stdout 与
state 文件——告警通道故障不能反过来把监测打挂。

未设置该变量（或设为空）时，脚本行为、退出码、stdout 与 state 文件与加入
钩子前逐字节一致。

## tests/tools/tests/console-watch-test.sh
note: entry-section heading of the console-watch test, signing addendum makes these two lines B12-specific; the rest of tools/README.md is untouched; apply by content

不依赖 sshd、sudo 或真实网络的状态机回归测试。用 PATH 里的假 `ssh`、假
`logger`、假通知程序模拟健康、连续失败、持续失败、恢复、目标变更和坏钩子。

```sh
bash tests/tools/tests/console-watch-test.sh
note: usage line inside the section's code fence; apply by content
```

覆盖：三次失败只发一次 `UNREACHABLE`；第四次、第五次失败不重复；恢复只发一次
`RECOVERED`；钩子每次事件只调用一次且参数为 `2|<kind>|<destination>`；state
文件 `0600`、状态目录 `0700`、目标变更/损坏状态不覆盖原文件；钩子缺失或失败
不影响核心状态机。输出 `PASS`/`FAIL` 行，末尾 `RESULT pass=N fail=M`。

## console-watch.service.in / console-watch.timer.in

监测机的 systemd 模板，**不装进 AIKernel 出厂镜像**。复制到监测机后替换
`@WATCH_SCRIPT@`、`@SSH_DESTINATION@`、`@WATCH_USER@`、`@STATE_DIR_NAME@`、
`@NOTIFY_HOOK@`（不用的钩子留空）。service 用 `StateDirectory` 建
`/var/lib/<STATE_DIR_NAME>` 并强制 `0700`；timer 默认 1 分钟一拍。

安装示例（在监测机上以 root 或维护账号执行，按实际路径/账号替换）：

```sh
install -d -m 0755 /opt/aikernel/tools
install -m 0755 tools/console-watch.sh /opt/aikernel/tools/
sed -e 's|@WATCH_SCRIPT@|/opt/aikernel/tools/console-watch.sh|' \
    -e 's|@SSH_DESTINATION@|<user>@<target-host>|' \
    -e 's|@WATCH_USER@|<watch-user>|' \
    -e 's|@STATE_DIR_NAME@|aik-console-watch|' \
    -e 's|@NOTIFY_HOOK@||' \
    tools/console-watch.service.in > /etc/systemd/system/console-watch.service
install -m 0644 tools/console-watch.timer.in /etc/systemd/system/console-watch.timer
systemctl daemon-reload
systemctl enable --now console-watch.timer
```

部署检查：

- 状态目录属主为巡检账号、`0700`；不要把状态目录放到目标机或共享盘。
- 目标账号最小权限，禁止口令登录；`known_hosts` 用带外核对的指纹预登记。
- 通知钩子自己的凭据（webhook URL、SMTP 口令等）放在钩子私有的 `0600`
  配置里，不要写进 unit、README 或 git。
- 事件落点：`journalctl -t aik-console-watch`（事件）与
  `journalctl -u console-watch.service`（每次巡检的 stdout/stderr）。
- 首次部署先在监测机手动跑一次探针，再启用 timer；停 sshd 或断网演练一次，
  确认事件只出现一条、恢复只出现一条。

## log-retention-report.sh

只读日志留存报告，供维护窗在目标机上以普通账号复采 7 天锚。不删除、不
vacuum、不改 journald 配置；无权限的目录/日志如实标 `SKIPPED`/`PARTIAL`。

```sh
bash tools/log-retention-report.sh <output.tsv>
bash tools/log-retention-report.sh --json <output.json>
```

输出内容：

- `journalctl --disk-usage` 的 journal 磁盘占用（人类可读与字节数）；
- `systemd-analyze cat-config systemd/journald.conf` 的有效上限
  （`SystemMaxUse`、`SystemMaxFileSize`、`SystemMaxFiles`、`MaxRetentionSec`
  等；未显式设置的键为 `null`/`unset`）；
- `/var/log/journal` 与 `/run/log/journal` 的 `*.journal`/`*.journal~`
  文件数、字节数，以及 journal 最早/最新条目时间（`short-iso` 时间戳）；
- `/var/log` 总占用与顶层各项占用（按字节降序）；
- `/var/log` 下超过 7 天（可用 `--days N` 改阈值）的文件清单：mtime、字节、
  路径，并给出件数与总字节。

TSV 列为 `section key value unit status note`；JSON 为同名字段的结构化对象。
`status` 为 `OK`、`PARTIAL`（有权限错误但已采到部分）、`SKIPPED`（整项不可
读）。报告只读，适合在 141/142 维护窗由普通账号运行后回传。
