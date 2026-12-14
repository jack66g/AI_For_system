# factory/ — 出厂系统资产（alpha.12.0 收编）

本目录对应 guest rootfs 的绝对路径：`factory/etc/...` ↔ `/etc/...`，`factory/usr/...` ↔ `/usr/...`。只收编**项目自有**资产，不包含发行版文件、运行时密钥或 rootfs 镜像。

## systemd 单元（23 件：18 service + 5 timer，AM-1 起）

| 文件 | 作用 |
|---|---|
| `aikernel-api.service` | 远程 AI API（127.0.0.1:8761，Bearer；token 安装时生成） |
| `autocondense.service` | 上下文压缩服务 autocondensed（127.0.0.1:**8762**，T9d 改号——8761 让给 aikernel-api，撞端口坑清偿） |
| `aikernel-health.service` / `.timer` | 健康自愈（5min 一轮；C-P1e 三闸=宽限/冷却/内存闸；C-P2e 告警出口=webhook+标志文件） |
| `aikernel-memory.service` | SME 记忆引擎 REST（127.0.0.1:8000） |
| `aikernel-backup.service` / `.timer` | A/B 备份（C-P2d：`--with-home`/`--with-data` 可选用户数据面，分族保留） |
| `aikernel-upgrade-commit.service` / `.timer` | A/B 升级健康门提交 |
| `aik-disk-check.service` / `.timer` | 磁盘水位检查 |
| `aik-log-trim.service` / `.timer` | 文件日志有界化（C-P1c，2026-11-17：追加日志 >8M 保尾 4M；telemetry 天目录保 14 天） |
| `aikernel-streams.service` | 常驻事件流 aistreamd → SME 记忆（multi-user 启用） |
| `aikernel-aipd.service` | AI 决策影子守护（出厂只 install 不 enable；M2 金丝雀过闸后才自启） |
| `aik-tls-gateway.service` | mTLS 网关 8443→8761（出厂 disabled；证书就位后启用） |
| `aik-cron.service` | cron 守护（C-P2b：busybox crond；用户通道=`crontab` 命令，spool=/var/spool/cron/crontabs） |
| `aik-auditd.socket` / `.service` | 审计正式账本守护（CON-02(g)：`/run/aik-auditd.sock` 0666 收本机用户态报文，身份取内核凭据；账本 `/var/log/aikernel/audit.log` 0600 root，另在各用户家目录留影子副本；启动前 `aik-audit-migrate` 一次性并入旧影子日志） |
| `aik-user-store.service` | 开机一次性（CON-02(h)）：旧全局租约迁到 `leases.d/<uid>`、按用户补建租约与确认存储目录、清理过期待确认请求 |
| `aik-desktop.service` | Web 桌面 demo（127.0.0.1:8091；B7-1 起随 `aik-desktop-web` 组件包安装，不由出厂种子复制） |
| `ollama.service` | 本地模型引擎（127.0.0.1:11434；出厂不预装模型，按需 `aik model install`） |
| `ssh-keygen.service` | 开机补齐缺失 SSH host key |
| `aik-automount@.service` | 可移动介质自动挂载（AM-1）`Type=simple` 模板，主进程是辅助程序的 `watch` 子命令（常驻看守：等席位、等换介质；上机返工三版）。udev 规则只对 add/change 事件置 `SYSTEMD_WANTS` 并翻转 `SYSTEMD_READY`（介质来去让设备单元 inactive/active，249 才会重放 WANTS），不静态 enable（wants 表零改动）。拔盘清理：`BindsTo=dev-%i.device`，设备单元消失即本单元被停，`ExecStop=clean`（设备不在才清理并补审计；设备还在就不挂不卸）；主进程崩溃 `Restart=on-failure` 拉起，watch 接上现场不重挂 |

树内没有 `sme-seed.service`：种子由 `aikernel-memory.service` 启动时的 `--import-seed /usr/local/share/aikernel/sme-seed.jsonl` 幂等导入；`aik-reset --wipe-sme` 仍会 `systemctl start sme-seed.service || true`，属兼容引用。

## autocondense 三件套（T9d 随 occ 首次进厂）

| 件 | 出厂形态 | 说明 |
|---|---|---|
| `autocondensed` | `autocondense.service` → `/usr/local/sbin/autocondensed --port 8762` | 常驻 REST（/health /check /judge /begin /commit … 12 端点）；显式 `--port 8762` 保证旧 config.json 残留也不撞 8761 |
| `autocondense-hook` | `/usr/local/sbin/aik-ac-hook`（本目录收编的 shell 转发脚本，755） | 宿主钩子入口：`aik-ac-hook <Event> < in.json`；异常静默 exit 0（钩子绝不拖垮宿主） |
| `autocondense-mcp` | 由发布脚本装到 `/usr/local/sbin/`（stdio，无单元） | MCP 7 工具 `condense_*`，宿主按需拉起 |

三件二进制源在 `agent/ai/autocondense/`（`make -C autocondense all`），与 `aikernel-api` 同样**不在本目录重复**，由发布脚本安装。
出厂部署门：`tests/ai-runtime/occ/t9d_factory_gate.sh`（独立断言，可迁移进 qsmoke contentcheck：`bash t9d_factory_gate.sh --root "$CHROOT"`）。

## /usr/local/sbin

- `aik-backup`、`aik-cert-gen`、`aik-reset`、`aik-token`、`aik-upgrade`、`aikernel-health.sh`、`aik-ac-hook`、`aik-log-trim`（C-P1c）
- `busybox`（C-P2b/g，2026-11-17：L1 静态 busybox v1.30.1 入厂）+ 同目录
  `crond`/`crontab`/`fdisk` 符号链（分区面 D2 路径：`fdisk -l`/`fdisk /dev/vda`
  经 busybox applet 提供；parted/LVM 评估在案 P3）
- 静态 IP 工具（C-P2a，2026-11-17）：occ 第九工具 config_write_network
  （OCC_NETCFG_TOOLS=1 旗控注册——差分红线：默认清单零变化；出厂在
  aik-console 三处调用与 aikernel-api.service 置位）。write/remove/show
  三动作，目标恒 /etc/systemd/network/70-static-<iface>.network（先于
  出厂 80-wired 生效=静态覆盖 DHCP，删文件即回）；全参校验；W2 门。
- 告警出口（C-P2e）：`/etc/aikernel/health-alert.conf` 写
  `WEBHOOK_URL=http://host/path` 即开（缺省=仅 journal+wall）；
  FAIL-ALERT 升级/RECOVERED 各发一次 JSON POST；本地标志
  `/run/aikernel-health/alert-<item>.flag`
- `aikernel-api` **不在本目录重复**：源在 `user/services/api/aikernel-api`，由发布脚本安装到 `/usr/local/sbin/`。
- `autocondensed` / `autocondense-mcp` / `autocondense-hook` 同上：源在 `agent/ai/autocondense/`，发布脚本安装。

## /usr/local/share/aikernel

- `tools.json` / `tools.openai.json` / `tools-sandbox.json` / `tool_catalog.txt`（237 工具/27 通道/20 desktop；sandbox 7 工具）
- `sme-seed.jsonl`（248 行）由 `aikernel-memory.service` 启动时幂等导入；`sme-seed.sh` 不在树内。
- `model-catalog.json`（`aik model` 目录源，6 条目，硬件门控推荐）

## /etc 配置

`motd`、`nftables.conf`、`default/locale`、`apt/apt.conf.d/51-aik-upgrade-policy`、`systemd/journald.conf`、`systemd/timesyncd.conf`、`systemd/network/80-wired.network`、`ssh/sshd_config`（纯净基线）+ `ssh/sshd_config.d/50-aik-hardening.conf`（硬化，C-P1a）、`aikernel/policy.conf`；AM-1 起：`udev/rules.d/81-aik-automount.rules`（可移动介质白名单规则，blkid 探测 + `SYSTEMD_WANTS`）、`systemd/system/aik-automount@.service`、`aikernel/automount.conf`（旗控：enabled/noexec/ro/seat_uid/allow_extra；安全三件 nosuid,nodev 恒不可关）、`tmpfiles.d/aikernel-runtime.conf` 追加 `/run/aikernel/automount`（运行时注册表目录）。

## 可移动介质自动挂载（AM-1）

二进制 `/usr/local/bin/aik-automount`（setuid 4750 root:aik-gate）由 `user/services/automount/` 构建，`refresh.py` 按清单安装并每次重设属主与权限。两点发布注意：

- 从清单摘除本条目时须同时删除已安装的 4750 二进制（`refresh.py` 没有卸载面，`--check-installed` 只会把它标成未托管件）。
- 二进制按仓惯例不入库，工厂组装机须先 `make world` 再跑 refresh（refresh 有在位断言兜底）。

## 桌面

`desktop/` 是回环 Web 桌面源码；**B5 起不 enable（unit 在、wants 不在，`build.sh` 断言）；席位桌面由 `aik-console` 以席位用户拉起，经 `occ --desktop-chat` 走同一 OCC（只读面）**。

B7-1（17.15.0）起：Web 运行件不再从出厂种子复制，而由 `build/desktop_component_pkg.py --web` 打成 `aik-desktop-web` 组件包，经 `aik-upgrade install userland --component` 装到 `/opt/aikdesktop`；系统默认模式文件 `/etc/aikernel/console.d/default-mode.conf` 在桌面版为 `desktop`，console 版不带该文件；两个 ISO 都带 `/etc/aikernel/edition` 标记。X11 兼容件与可卸载的 `aik-desktop-x11-runtime`（Xvfb、X11 数据与 `/etc/aikernel/X11-RUNTIME.json`）走组件通道，卸载桌面时按 native → x11 → x11-runtime → web 顺序移除，重装先恢复运行时。apps-catalog.json 等四件（apps-catalog/desktop/notifs/pin.json）为静态种子数据，随仓库 `desktop/data/` 收编（T7e 起）；运行时可写态由服务在 StateDirectory 生成。

B7-2（17.15.0）起：`usr/local/bin/fbterm` 是本目录的底座包装器（两版都随 refresh 安装）。`aik-console` 的门阶段带 `AIK_CONSOLE_GATE_ONLY=1`，包装器在 `/usr/local/libexec/aikernel/aik-greeter` 可执行时转给图形登录卡；该 greeter 只驱动同一 occ gate-only，会话阶段（无 gate 标记）仍 `exec /usr/bin/fbterm`。greeter 只在 `aik-desktop-web` 组件包里，console 版没有；卸载 Web 组件即回文字门。`packaging/iso/build.sh` 对两版都断言包装器在位，桌面版另断言 greeter 可执行，console 版由 TAR_DENY 拒绝 greeter。

B7-3（17.15.0）起：会话阶段（无 `AIK_CONSOLE_GATE_ONLY`）的包装器先播 ≤0.6s ASCII 动画，首次会话再打印 `etc/aikernel/first-boot-guide.txt` 一屏（任意键跳过，最多 1.2s），清屏后 `exec /usr/bin/fbterm`；门分支与串口席位不变。指南由 `build/gen_first_boot_guide.py` 从 `docs/design/architecture/ai-runtime/occ-capability-baseline.md` 的 26 件运行时口径生成（不用 tools.json 的 237 件注册表），漂移由 `tests/packaging/test_first_boot_guide.py` 拦截。`/root/README.md` 与指南随 refresh 安装，README 的 `@VERSION@` 由 refresh 的版本串循环替换。

## 席位界面字体

`usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc` 自本批起随出厂清单走：refresh 按 `packaging/factory/factory_manifest.py` 的条目从本目录安装（0644，root:root；落点目录由 refresh 预建），**两版 ISO 都带**。`desktop-seat` 指名它（第 2 张脸 = Noto Sans CJK SC），读不到才退回 `/usr/share/fonts/truetype/wqy/wqy-microhei.ttc`（第 0 张脸）——清单缺它时，构建机像素门禁量的是 Noto、装出来的机器画的却是文泉驿，实拍与量测对不上。来源 Ubuntu 22.04 包 `fonts-noto-cjk 1:20220127+repack1-1`（上游 noto-cjk Sans 2.004 投放），19,484,784 字节，sha256 `b76b0433203017ca80401b2ee0dd69350349871c4b19d504c34dbdd80541690a`；许可证 SIL OFL 1.1，随厂带全文两份（同一字节）：`/usr/share/doc/fonts-noto-cjk/LICENSE`（席位面）与 `/usr/local/share/aikernel/fonts/LICENSE`（等宽面旁）。文件头部是字体名表的版权署名（© 2014-2021 Adobe），正文为上游 noto-cjk 仓库 `523d033d…` 提交的 LICENSE 逐字全文（git blob `d952d62c…`，与锁内等宽条目引用一致；上游原文件不含版权行，合成时保留其逐字内容）。清单条目照字体本体同款（asset、refresh、0644），落点目录由 refresh 预建。与锁内的 `NotoSansMonoCJKsc-Regular.otf` 同一上游投放。测试：`tests/packaging/test_factory_seat_font.py`（条目形状、字节钉死、两版 tar 卫生不排除它、镜像对账口径覆盖、缺件诚实失败）。

## 秘密与安全

- 本目录不含 `model.toml`、API token、SSH host key 或任何私钥。`aik-token` 在安装/运维时生成。
- SSH 出厂硬化（C-P1a/W83，2026-11-17 落地）：`sshd_config`=纯净基线，硬化集中
  `ssh/sshd_config.d/50-aik-hardening.conf`（prohibit-password+密钥制+防爆破键组）；
  控制台 gate/TUI 不受影响。首启公钥注入：17.8 起 build 侧 PROV_PUBKEY（可选）。
- unattended-upgrades **显式禁用**（C-P1b 决策，2026-11-17）：`apt/apt.conf.d/51-aik-upgrade-policy`
  ——自研开机链经不起 apt 无人值守升级；升级走 aik-upgrade（A/B+金丝雀）与 AI 通道
  （W2 门+undo）。对标 Ubuntu Server 的差异为安全取舍，非能力缺失。
- API token 存储位：`~/.aikernel/model.toml [api] token`（默认，600）或 `/etc/aikernel/api-token`（600）。

## 启用关系

出厂 rootfs 的 `multi-user.target.wants`（树内不存 wants 链接）：`aikernel-api`、`autocondense`、`aikernel-memory`、`aikernel-streams`、`ollama`、`ssh-keygen`、`nftables`、`systemd-networkd`、`systemd-resolved`、`systemd-timesyncd`、`ssh`、`aik-cron`、`aik-auditd`、`aik-user-store`。`aik-desktop` 是回环 Web 桌面（unit 在、wants 不在），由 `aik-console` 认证后以席位用户拉起，AI 经同一 OCC；B5 起不再随系统启用。
`timers.target.wants`：`aikernel-health.timer`、`aikernel-backup.timer`、`aikernel-upgrade-commit.timer`、`aik-disk-check.timer`、`aik-log-trim.timer`。

修改流程：改构建机 rootfs → ISO/qemu 实测 → 按相同相对路径收编回本目录；不要只改本目录当构建层。
