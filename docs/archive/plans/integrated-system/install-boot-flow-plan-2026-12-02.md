---
> **归档注（GOV-04-I，2026-12-13）**：本计划已收口（Plan 1 于 12-03 验收）。方案部分 §2–§12（plan.env、退出码、执行器契约）按 R03-7 摘出为交接件 `for-D-install-boot-flow-plan-sections.md`，由文档归位单落进源码仓 `docs/architecture/console/install-boot-flow.md` 现行版；余部（§0/§1/§1.1/§13/§14/§15）随本件归档、原文未改。出处与验收记录见主任务书 IBF-01 行与 12-02、12-03 日账。

---
# 装机 → 启动 → 首启 → 救援 完整流程施工计划（18.0 第一优先）

- 文档状态：**active**（2026-12-02 立项，v1.0）
- 施工负责人：主会话；派工与验收按 `work/refactor/.o20a3/AGENT-RULES.md`
- 唯一任务入口：`docs/plans/integrated-system/task-book.md`；本计划只排施工顺序、
  接口、判据和回退，任务状态仍以任务书与每日台账为准
- 关联：`docs/misc/archive/plans-closeout-2026-12-02/docs/plans/integrated-system/polish-2026-11-30.md`（B7 收口，已归档）、`acceptance-plan.md`（验收方法）、
  `docs/architecture/console/console-stability.md`、`BUILD.md`、
  `docs/architecture/desktop/component-contract.md`
- 目标版本：17.15.0 之后的 18.0 第一批；不改 B7 已验收的 gate/TUI/OCC 认证核

---

## §0 完成定义（DoD）

本计划完成时，从插入安装介质到日常使用、再到故障救援，必须同时满足：

1. **交互装机**：7–9 屏行式向导，支持磁盘/主机名/时区/键盘/网络/SSH 公钥；
   每屏有默认值、校验和返回上一步；摘要确认后才写盘。
2. **无人值守装机**：同一执行器读取 `plan.env`，无提问完成安装；失败有明确
   事件与退出码；现有 QEMU 台架可继续自动化。
3. **装好后的启动**：GRUB 提供 Normal / Verbose / Serial / Recovery 四项，
   5 秒倒计时；`e`/`c` 行为写入文档；正常启动仍进 gate → OCC TUI。
4. **首启**：gate SETUP 设 admin 密码；B7-3 指南补充 `Ctrl+Alt+F2`、SSH `ai`、
   `/ask` 入口；首启不新增第二个身份源。
5. **救援**：GRUB Recovery 可进 root shell；ISO 菜单有 Rescue existing system；
   tty2 可用 admin 密码登录 bash；三种路径都写进 README/指南并有 QEMU 验收。
6. **远程使用**：SSH 默认 bash；`ai` 命令补齐与控制台相同的工具环境并写
   `channel=ssh` 审计；`/ask` 仍为程序化入口；三者边界写清。
7. **不回归**：v5 的 console 67 PASS、desktop 114 PASS、底座门 diffs=0 不被破坏；
   `make check`、`make test`、`packaging`、`check_tree`、MANIFEST 全绿。
8. **文档**：本计划、task-book 状态、ledger、README/BUILD/factory/README、
   `docs/architecture/console/` 对应条目同步更新；L1 与 Windows 镜像同 HEAD。

---

## §1 现状基线（施工前已核对，2026-12-02）

| 面 | 现状 | 证据 |
|---|---|---|
| 安装器 | `packaging/initramfs/init`，busybox ash、PID1，线性脚本：挂 ISO → 扫盘 → Y/n → sfdisk → mkfs → 解 rootfs → swapfile → 内核 → API token → fstab → grub-install → 完成 | `packaging/initramfs/init:1-309` |
| 安装器工具 | busybox 全 applet + mkfs.ext4/mkfs.vfat/sfdisk/blkid/grub-install/efibootmgr；**无 Python、无 CJK 字体、无网络栈依赖** | `packaging/initramfs/build.sh:16-69` |
| 安装介质 GRUB | 2 项：默认 Install、Serial console；timeout=8；无 Rescue/Verbose/Auto | `packaging/iso/grub.cfg:1-17` |
| 装好后的 GRUB | 2 项：默认、Serial console；timeout=3；无 Recovery/Verbose；版本串写死 `0.1.0-alpha` | `packaging/initramfs/init:269-283` |
| 安装后启动 | 不安装 initramfs；内核直接 `root=PARTUUID=` 挂 ext4；`rw`、`vga=791`、`console=ttyS0 console=tty0`、`lsm=ai` | `packaging/initramfs/init:200-283` |
| 磁盘布局 | MBR：p1 ESP FAT32 512MiB + p2 ext4 其余；2G swapfile；无 A/B 槽 | `packaging/initramfs/init:139-230` |
| 工厂默认 | hostname=`aikernel`、localtime=UTC、LANG=C.UTF-8、无 vconsole.conf；**无 `/usr/share/zoneinfo`、无 `/usr/share/kbd/keymaps`、无 `locale-gen`；locale 仅 C/C.utf8/POSIX** | 出厂树实测 2026-12-02 |
| getty | `getty@tty1`（autologin root）与 `getty@tty2`（普通 login）已启用；ttyS0 autologin root；无 tty6 单元 | 出厂树 `getty.target.wants/`、`getty@tty1.service.d/` |
| 控制台入口 | root `.profile` 仅在 tty1/ttyS0 exec `aik-console`；SSH `/dev/pts/*` 保持 bash | 出厂树 `/root/.profile` |
| 身份 | 首启 gate SETUP 设 admin 密码；v5 root 口令状态见 §1.1；SSH 仅密钥 | 出厂树 sshd 配置、B7 验收与 P0 实测 |
| 日志 | gate 日志 `/root/aik-console.log`；会话 `/var/log/aik-console/<user>.log`；journald | `aik-console:144-176` |
| 安全 | 无 LUKS/Secure Boot/GRUB 密码；`standard` 档 | 本计划 §11 |

### §1.1 P0 验证记录（2026-12-02 静态检查与 QEMU）

| 检查 | 结果 | 结论 |
|---|---|---|
| 出厂 rootfs `/usr/share/zoneinfo` | 不存在 | 无 tzdata；时区只能 UTC，除非 P0-A 补数据 |
| 出厂 rootfs `/usr/share/kbd/keymaps` | 不存在 | 无键盘布局数据；只能 us，除非 P0-A 补数据 |
| 出厂 rootfs `locale-gen` / `locale -a` | 无 locale-gen；仅 C/C.utf8/POSIX | 只能 C.UTF-8，除非 P0-A 补 locales |
| 宿主 busybox applets | `awk`/`hexdump`/`ip`/`mdev`/`od`/`printf`/`sed`/`tar` 可用；`read` 为 shell 内建；`blkid`/`sfdisk` 用真实工具 | P0 脚本只依赖这些 |
| 已启用 getty | `getty@tty1`（autologin root）、`getty@tty2`（普通 login） | tty2 可作 break-glass，不新增 tty6 |
| 安装后是否有 initramfs | 无；内核直接 `root=PARTUUID=` 挂 ext4 | 没有 `(initramfs)` 提示符；救援走 GRUB/ISO/tty2 |
| `init=/bin/bash` 可写 root | v5 desktop 装机盘 GRUB 两项。编辑默认项后以 UID 0 进入 bash，挂载 proc 和 sysfs 后 `mount -o remount,rw /` 与创建、删除测试文件均成功 | 已有 `rw`。仅挂 proc 时，重挂载命令无法解析 fstab 的根分区 UUID |
| tty2 admin 登录 | SETUP 后重启，从图形登录卡按 `Ctrl+Alt+F2`，用同一台架钥登录 `/dev/tty2`。登录 shell 为 `/bin/sh`，指向 dash | 认证通过。登录 bash 的预期未达到；同一组合键在已进入的 fbterm/OCC 会话中本次未切换 |
| root 口令状态 | v5 desktop ISO 的 shadow 已有 root 密码哈希，安装并完成 SETUP 后 `passwd -S root` 返回 `P` | root locked 判据未通过。口令效力及实际 root 登录未测 |

QEMU 证据见 `~/k10-evidence/b8-1202/p0-recovery-tty2/` 与 [12-02 日账](../../../ledger/daily/2026/2026-12-02.md)。

账号修复候选 `e155d8b` 已复测首启。SETUP 创建的 admin 可用同一密码在 tty2
登录 bash，系统 root 口令为 locked。图形登录卡按 `Ctrl+Alt+F2`，fbterm/OCC
会话中按 `Alt+F2`。该结果适用于账号修复候选，v5 结果见上表。

**施工前必须先验证的 4 件事（P0 第一任务）**

1. **目标 rootfs 的时区/键盘/locale 数据（已实测为缺）**：
   `/usr/share/zoneinfo`、`/usr/share/kbd/keymaps`、`locale-gen` 都不存在；
   `locale -a` 只有 C/C.utf8/POSIX。P0 必须先做以下二选一，并把结果写进
   plan 的能力表：
   - **A（推荐）** 在出厂 rootfs 补 `tzdata`、`kbd` 数据（只读复制或包安装，
     由 base rootfs 批次负责）；验收 `/usr/share/zoneinfo/Asia/Shanghai`、
     `/usr/share/kbd/keymaps/**/us.map.gz`、`locale -a`。
   - **B（降级）** 本批只提供 `UTC`、`C.UTF-8`、`us`；TUI 不显示不可用选项，
     文档明确“时区/键盘/locale 定制待 rootfs 内容批次”。
   P1 采用 B，向导仅列 `UTC`、`us`、`C.UTF-8`。补齐出厂数据后再扩充列表。
2. busybox `ip`/`awk`/`sed`/`od`/`hexdump`/`printf`/`mdev`/`tar` 在 initramfs
   可用（宿主 busybox 已核）；`read` 是 shell 内建；`blkid`/`sfdisk` 用真实
   工具。不可用的命令改用目标 rootfs `chroot` 或纯 shell。
3. 安装后 GRUB `init=/bin/bash` 是否能拿到可写 root（内核 ext4 内建、
   cmdline `rw`）；QEMU 实测。
4. tty2 在 admin 创建后能否用 gate 同一密码登录 bash；root 是否仍 locked；
   QEMU 实测。

---

## §2 原则与非目标

**原则**

- **单一身份源**：控制台密码仍由 gate 管理；安装器默认不建 admin、不写 gate。
- **界面可替换**：安装逻辑不写在 TUI 里；TUI/无人值守/未来 GUI 都只产出
  `plan.env`，执行器只认 plan。
- **失败可描述**：每个阶段有 phase 事件、日志、退出码；失败保留现场。
- **不做“假选项”**：`hardened`（LUKS/Secure Boot）本批不实现，装机不提供该选项；
  只保留 plan 字段和首启状态提示。
- **不碰已验收核**：aik-console、OCC TUI、gate 认证、W3/W2 策略、审计不改。
- **可回退**：任何一步失败可重跑；安装器保持幂等；测试只用一次性盘。

**非目标**

- LUKS/Secure Boot/GRUB 密码的实现（另立 B 批，见 §11）。
- 图形装机、Web 装机、桌面首启向导。
- 手动分区、LVM、RAID、多盘、加密盘。
- 安装时创建 admin/设置 gate 密码（保留为后续可选项，默认首启 SETUP）。
- 首启模型配置向导（先用 `/models`；后续 `aik-setup` 单独立项）。
- 142 真机部署（仍按授权/备份/身份核验流程）。

---

## §3 架构：plan / exec / frontends

```
安装介质 GRUB
   ├─ Install (interactive) → aik-install-tui → plan.env ─┐
   ├─ Install (unattended)  → plan.env (ISO/默认) ────────┤
   ├─ Rescue existing system → aik-install-rescue ────────┤
   └─ Verbose boot                                       │
                                                         ▼
                                             aik-install-exec --plan plan.env
                                                         │
                                      ┌──────────────────┼──────────────────┐
                                      ▼                  ▼                  ▼
                                  steps.apply      events.jsonl       /var/log
                                      │
                                      ▼
                                  重启 → GRUB → gate → OCC TUI
```

**仓内文件布局（新增/修改）**

| 路径 | 作用 |
|---|---|
| `packaging/initramfs/init` | 只做 PID1 引导、挂 proc/sys/dev、挂 ISO、按 `aiinstall.mode` 分派；不再写具体安装步骤 |
| `packaging/initramfs/aik-install-plan.sh` | plan 默认值、读取、写入、校验、摘要打印 |
| `packaging/initramfs/aik-install-exec.sh` | 非交互执行器：apply 步骤、事件、日志、失败处理、幂等 |
| `packaging/initramfs/aik-install-tui.sh` | 行式向导：屏幕、默认值、返回、确认；写 plan；调用 exec |
| `packaging/initramfs/aik-install-rescue.sh` | 扫盘、挂现有 root、chroot shell |
| `packaging/initramfs/build.sh` | 把上述脚本装进 initramfs；如缺工具再补（不引入 Python） |
| `packaging/iso/grub.cfg` | 安装介质 4 项菜单与 `aiinstall.mode=` 参数 |
| `packaging/iso/build.sh` | 写 `/aik-version`、可选 `aikinstall.plan`；保持 edition/TAR_DENY 断言 |
| `factory/usr/local/bin/ai` | SSH 交互式 AI 入口（工具环境 + journal 审计 + exec occ） |
| `factory/root/README.md`、`factory/etc/aikernel/first-boot-guide.txt` | 补 tty2/SSH ai/Rescue/GRUB 入口 |
| `tests/packaging/boot_acceptance.py` | 安装轮改为选 Auto 项或注入 plan；保持现有装机断言 |
| `tests/packaging/test_install_plan.py` | plan 校验/默认值/事件格式单测 |
| `tests/packaging/test_install_flow.sh` | initramfs 脚本 `sh -n`、纯 shell 单测（可选） |

**接口契约**

1. `plan.env`：一行一个 `KEY=value`，`plan_version=1`；不含明文密码；
   未知 KEY 拒绝；缺省值由 `aik-install-plan.sh` 补齐。
2. `events.jsonl`：每行一个 JSON 对象，字段：
   `{"ts":<epoch>,"event":"phase|log|error|done","phase":"<name>","status":"start|ok|fail","message":"<ascii>"}`
   只写 ASCII；不写密码/密钥。
3. 退出码：0=成功；2=plan 校验失败；3=磁盘/介质错误；4=分区/格式化失败；
   5=rootfs 解压失败；6=GRUB 失败；7=用户取消；其它=未分类失败。
4. 日志：执行中 `/run/aik-install.log` + `/run/aik-install/events.jsonl`；
   完成后复制到目标 `/var/log/aik-install.log`（失败也尽力复制）。

---

## §4 plan.env schema（v1）

| KEY | 类型/取值 | 默认 | 校验 |
|---|---|---|---|
| `plan_version` | `1` | `1` | 必须等于 1 |
| `mode` | `interactive|auto|rescue` | `interactive` | 枚举 |
| `target_disk` | `/dev/sdX`、`/dev/vdX`、`/dev/nvmeXnY` | 自动选唯一候选 | 存在、非介质、≥6GiB、无挂载 |
| `hostname` | RFC1123，1–63 | `aikernel` | `[A-Za-z0-9][A-Za-z0-9-]*`，不含 `--` 首尾 |
| `timezone` | `UTC` 或 zoneinfo 名（P0-A 后才提供列表） | `UTC` | 目标 rootfs `/usr/share/zoneinfo/$tz` 存在；当前缺失时只允许 UTC |
| `locale` | `C.UTF-8`（P0-A 后才加 `en_US.UTF-8`） | `C.UTF-8` | 当前只有 C/C.utf8/POSIX；未补数据前不提供其它项 |
| `keymap` | `us`（P0-A 后才加 `uk`/`de`/`fr`） | `us` | 当前无 keymaps 数据；未补数据前只允许 `us` |
| `network_mode` | `dhcp|static` | `dhcp` | 枚举 |
| `network_iface` | `en*`/`eth*`/`enp*`… | 第一个非 lo 有线口 | `/sys/class/net/<iface>` 存在 |
| `network_address` | `a.b.c.d/len` | 空 | static 必填，IPv4/前缀 0–32 |
| `network_gateway` | IPv4 | 空 | static 必填 |
| `network_dns` | 逗号分隔 IPv4 | `⟨公共DNS⟩,⟨公共DNS⟩` | 每项 IPv4 |
| `ssh_authorized_key` | 单行公钥 | 空 | `ssh-ed25519|ssh-rsa|ecdsa-sha2-` 前缀 |
| `security_profile` | `standard` | `standard` | 本批只允许 standard |
| `autoreboot` | `0|1` | `0` | 1=完成自动关机（台架） |
| `on_error` | `poweroff|shell` | `poweroff`（auto）/`shell`（interactive） | 枚举 |

**禁止项**：`admin_password`、`root_password`、`api_token`、任何私钥/口令不进
plan；API token 仍由安装器生成，gate 密码仍由首启设置。

---

## §5 安装介质 GRUB（`packaging/iso/grub.cfg`）

```
set default=0
set timeout=8
serial --unit=0 --speed=115200
terminal_input serial console
terminal_output serial console

menuentry 'Install AIKernel <version>' {
    linux /boot/bzImage console=ttyS0 console=tty0 vga=791 lsm=ai,bpf kunit.enable=0 aiinstall.mode=interactive
    initrd /boot/initrd.img
}
menuentry 'Install AIKernel <version> (unattended defaults)' {
    linux /boot/bzImage ... aiinstall.mode=auto
    initrd /boot/initrd.img
}
menuentry 'Install AIKernel <version> (verbose)' {
    linux /boot/bzImage ... aiinstall.mode=interactive loglevel=7
    initrd /boot/initrd.img
}
menuentry 'Rescue existing AIKernel system' {
    linux /boot/bzImage ... aiinstall.mode=rescue
    initrd /boot/initrd.img
}
```

- `<version>` 由 `packaging/iso/build.sh` 从 `build/VERSION` 注入，实际打包的
  CFG 保留版本串。build.sh 同时写入 ISO 根 `/aik-version` 和 `/aik-edition`。
- `aiinstall.mode` 只由 GRUB 传；`aiinstall.plan=` 可追加为介质内路径
  （默认 `/aikinstall.plan`）。
- 串口/图形双可见：`console=ttyS0 console=tty0`，交互落在 tty0；串口仍收日志。
- 保留 `aiinstall.autoreboot=1` 参数供台架；优先级：cmdline > plan > 默认。
- **台架连动**：`tests/packaging/boot_acceptance.py:install_round()` 在 P2 介质
  有嵌入 plan 时选第二项 Auto，无 plan 时选第三项串口 verbose 交互。旧介质选
  原串口项。无有效 plan 或未指定目标盘时，Auto 退出 2 并保护目标盘。

---

## §6 交互 TUI（`aik-install-tui.sh`，纯 ASCII、行式、串口友好）

> initramfs 无 CJK 字体，全部英文；行式问答，不做 ncurses。每屏支持：
> 回车=默认、`b`=返回上一屏（摘要页除外）、`q`=取消、非法输入重问。

| # | 屏幕 | 字段/显示 | 默认 | 校验/失败提示 |
|---|---|---|---|---|
| 1 | Welcome | 版本、edition、内存、检测到的盘数 | — | 介质不完整→错误页 |
| 2 | Disk | 候选盘列表（设备/型号/容量）、选择序号 | 唯一候选自动选中 | 无盘/≥6GiB 不足→阻止 |
| 3 | Confirm erase | 目标盘、布局、`ALL DATA WILL BE ERASED` | 空=取消 | **必须输入 `yes`** 才继续；`n`/空=取消 |
| 4 | Hostname | 主机名 | `aikernel` | 正则；空=默认 |
| 5 | Timezone | `UTC`；P0-A 后加常用列表/手输 zoneinfo | `UTC` | 目标 rootfs 存在才接受；当前只 UTC |
| 6 | Keyboard | `us`；P0-A 后加 `uk`/`de`/`fr` | `us` | 目标 keymap 存在才显示；当前只 `us` |
| 7 | Locale | `C.UTF-8`；P0-A 后加 `en_US.UTF-8` | `C.UTF-8` | 目标 rootfs 可生成/已有才显示；当前只 C.UTF-8 |
| 8 | Network | `dhcp`/`static`；static 时接口/地址/网关/DNS | `dhcp` | 接口存在；IPv4/前缀校验 |
| 9 | SSH key | 粘贴一行公钥；空=跳过 | 空 | 前缀/单行/长度；不接受私钥 |
| 10 | Summary | 全部值 + “Proceed? [y/N]” | `N` | `y` 才执行；`b` 返回改 |
| 11 | Progress | phase 1..N、当前步骤、耗时、日志尾 3 行 | — | 失败→错误页 |
| 12 | Error | 失败 phase、退出码、日志路径；`r`=重试、`s`=shell、`q`=重启 | `q` | 不自动清盘 |
| 13 | Done | 目标盘、UUID、GRUB BIOS/UEFI 结果、重启提示 | — | `autoreboot=1` 自动关机 |

**实现细节**

- 每屏只读写 plan.env 的一个或几个键；返回上一屏不丢已填值。
- `Summary` 重新跑一次 `aik-install-plan.sh --validate`，不通过则回到对应屏。
- `Progress` 用 `tail -f /run/aik-install.log` 的行式输出；不引入 curses。
- 磁盘确认必须输入 `yes`，防止回车误擦盘；无人值守由 plan 显式给
  `target_disk`，不走该确认。
- 所有提示 ASCII；中文说明只放在安装后的 README/指南。

---

## §7 执行器步骤（`aik-install-exec.sh`）

| phase | 动作 | 输出/断言 | 失败处理 |
|---|---|---|---|
| `media` | 挂 ISO（3 轮重试 sr0..sr2），校验 `rootfs-factory.tar`、`boot/bzImage`、`aik-version` | `MEDIA`、版本 | 退出 3，回错误页 |
| `probe` | 扫 `/sys/block`，排除 loop/ram/sr/nbd/dm/md，≥6GiB；验证 `target_disk` | 候选/选中盘 | 退出 3 |
| `partition` | `sfdisk`：p1 ESP 512MiB type ef bootable，p2 Linux；`mdev -s` 等分区节点 | 节点出现 | 退出 4 |
| `format` | `mkfs.vfat -F32 -n AIK-EFI`；`mkfs.ext4 -F -L aikernel-root` | 成功 | 退出 4 |
| `extract` | 挂 p2 到 `/mnt/newroot`；`tar -xpf`；断言 `usr/lib/systemd/systemd` | 文件数 | 退出 5 |
| `infra` | 写 hostname/hosts/localtime/timezone/locale/vconsole/network/SSH key；P0-A 且选了非 C.UTF-8 时 `chroot locale-gen`；P0-B 且 tz=UTC 时保留出厂 `/etc/localtime` 符号链接，不新建断链 | 逐项校验 | 退出 5，保留现场 |
| `swap` | 2G swapfile、chmod 600、mkswap | 成功 | 退出 5 |
| `kernel` | 复制 `/media/boot/bzImage` → `/boot/vmlinuz-aikernel` | 存在 | 退出 5 |
| `token` | 生成 32 hex `/etc/aikernel/api-token` 0600 | 长度 32 | 退出 5 |
| `fstab` | UUID/PARTUUID/ESP UUID；`/boot/efi` 挂载；写 fstab | 三行 | 退出 5 |
| `grub` | 双跑 grub-install（BIOS/EFI），至少一条成功；ESP fallback | rc | 退出 6 |
| `grubcfg` | 写 Normal/Verbose/Serial/Recovery 四项，版本从 `/media/aik-version` 读 | 4 项 | 退出 6 |
| `finish` | sync、umount、打印 UUID/GRUB 结果；复制日志到目标 | 完成 | 退出 0 |

**幂等**：重跑同一磁盘时，`sfdisk`/`mkfs` 重新覆盖；`extract` 覆盖同路径；
`grub-install` 重跑；不依赖上一次成功。失败后重跑可修复。

**禁止**：不在 plan 里写密码；不在日志打印 SSH 公钥全文（只打印指纹/前缀）；
不自动 reboot 除非 `autoreboot=1`。

---

## §8 装好后的启动链

### 8.1 GRUB（`init` 生成的 `/boot/grub/grub.cfg`）

```
set default=0
set timeout=5
serial --unit=0 --speed=115200
terminal_input serial console
terminal_output serial console

menuentry 'AIKernel <version>' {
    linux /boot/vmlinuz-aikernel root=PARTUUID=<p2> rw console=ttyS0 console=tty0 vga=791 lsm=ai quiet
}
menuentry 'AIKernel <version> (verbose)' {
    linux ... loglevel=7 systemd.log_level=debug
}
menuentry 'AIKernel <version> (serial console)' {
    linux ... console=tty0 console=ttyS0
}
menuentry 'AIKernel <version> (recovery shell)' {
    linux ... rw init=/bin/bash
}
```

- **Recovery 的口径**：系统 root 口令锁定，Recovery 使用 `init=/bin/bash`。
  菜单写明 `physical access = root`。shell 显示挂载 proc、sysfs 和重挂载
  `mount -o remount,rw /` 的指引。
- 不添加 GRUB 密码（见 §11）。
- `quiet` 只影响 Normal；Verbose 用于排障。
- 版本来自 `/media/aik-version`，与 ISO 标题一致。

### 8.2 启动到登录

```
UEFI/BIOS → GRUB → 内核（无 initramfs，ext4 内建）→ systemd
→ getty@tty1 autologin root → aik-console gate → OCC TUI
→ getty@tty2 普通 login → admin 密码 → bash（break-glass）
→ serial-getty@ttyS0 autologin root → aik-console gate（文字）
```

- **tty2 是现有单元，不新增 tty6**：出厂树已启用 `getty@tty2`，admin 创建后
  可用 gate 同一密码登录。账号修复候选已实测 bash、root locked 与两种 VT
  切换键，见 §1.1。
- tty1/ttyS0 仍是 AI 门；串口不提供 shell。
- 不安装 initramfs，因此没有 `(initramfs)` 提示符；救援走 GRUB/ISO/tty2。

### 8.3 SSH

- sshd 仅密钥（`PasswordAuthentication no`、`PermitRootLogin prohibit-password`）。
- 安装器可选写入 `/root/.ssh/authorized_keys`（0600，root:root），用于远程
  break-glass；admin 的 key 由用户在系统内自行添加。
- SSH 默认 bash。`/usr/local/bin/ai` 核对标准输入的 PTY 与 sshd 提供的 `SSH_TTY`，
  通过 `id` 取当前账号及 UID，写入 `session-start channel=ssh`。启动 OCC 前设置
  `OCC_NETCFG_TOOLS=1`、`OCC_READ_TOOLS=1`、`OCC_RECALL_TOOL=1`。
- OCC 交互入口默认会显示控制台 gate。已由 sshd 登录的入口复用
  `AIK_CONSOLE_GATE_SKIP=1` 进入当前账号的会话，清除继承的
  `AIK_CONSOLE_AUTHED` 和 `AIK_CONSOLE_GATE_ONLY`。OCC 的 UID 和授权档沿用 SSH 账号。
- 文档写清：`ssh -t host ai`；非交互命令仍走 bash；`/ask` 用 token + 隧道。
- W2 在 SSH pty 的行为必须实测并记录；如果 root 远程能触发 W2，按 root
  特权记录，不额外收紧（除非用户另行拍板）。

---

## §9 首启

1. gate SETUP：设置 admin 密码（≥6），沿用现有 `occ --console-gate-only`；
   不新增第二身份源。
2. 首启指南（B7-3）补充：
   - 图形登录卡按 `Ctrl+Alt+F2`，fbterm 会话按 `Alt+F2`，然后以 admin 密码进入 bash。
   - `ssh -t <host> ai`：远程 AI 控制台；`/ask` + token + 隧道；
   - GRUB Recovery / ISO Rescue 的存在与代价；
   - `security.profile=standard`（本版不做 LUKS/Secure Boot）。
3. 首启不自动跑 `systemd-firstboot`（出厂无该单元）；hostname/timezone/locale
   已在安装期写入。
4. 模型配置仍走 `/models`；不在首启新增向导（后续 `aik-setup` 单独立项）。

---

## §10 救援

### 10.1 ISO Rescue（新增）

- GRUB 第 4 项 → `aiinstall.mode=rescue` → `aik-install-rescue.sh`：
  1. 挂 ISO；扫盘，按 `blkid` 找 `LABEL=aikernel-root` 的 ext4；
  2. 多候选时列盘选择；无候选→提示并进 shell；
  3. 挂载到独立命名空间内的临时目录，默认 `ro,noload`，显式输入 `rw` 可修复；
  4. 绑定 `/dev`、`/proc`、`/sys` 后 `chroot` 到 bash；退出时逆序卸载，再按提示重启；
  5. 救援入口不格式化，默认只读且跳过日志回放。
- 用途：改密码、修 fstab/grub、看日志、恢复 SSH key。

### 10.2 GRUB Recovery

- `init=/bin/bash`。v5 实测需先挂载 proc 和 sysfs，再执行 `mount -o remount,rw /`；
  18.0 的 Recovery 提示应覆盖这一前置步骤。
- `rescue.target` 暂不设菜单项。该路径依赖 sulogin 和 root 口令状态。

### 10.3 tty2

- v5 已验证从图形登录卡按 `Ctrl+Alt+F2`，用 admin 密码进入 `/bin/sh`（dash）。
- 账号修复候选实测进入 bash。图形登录卡按 `Ctrl+Alt+F2`，fbterm/OCC 中按
  `Alt+F2`，两条路径均进入 tty2。系统 root 口令锁定验证见 §1.1。

### 10.4 文档

- README/首启指南写清三种救援路径、代价和“物理访问=root”；
- 不把 Recovery 说成“安全”的；它是运维通路。

---

## §11 安全档位（本批只做 standard）

| 项 | 本批 | 后续 B 批 |
|---|---|---|
| `security.profile` | 固定 `standard` | `standard`/`hardened` |
| LUKS | 不做 | LUKS2 + TPM2/口令；恢复密钥 |
| Secure Boot | 不做 | 自签内核/模块 + 自动签名钩子 |
| GRUB 密码 | 不做 | 可选，与 LUKS/Secure Boot 一起 |
| `aik-security` | 不新增 CLI | detect/status/enroll/reseal/sign |

- 本批不提供 `hardened` 选项，避免“选了但没实现”的假承诺。
- plan.env 保留 `security_profile=standard` 字段，后续 B 批直接扩展。
- 文档写明：standard 档的物理安全边界=机柜/机房/BIOS 密码 SOP；AI 仍是
  root，安全控制不削弱 AI 的日常控制权。

---

## §12 测试与验收矩阵

### 12.1 单测/静态

- `test_install_plan.py`：默认值、必填、非法 hostname/timezone/network/key、
  `plan_version`、未知 KEY、摘要输出、事件 JSONL 格式。
- `sh -n` 所有 initramfs 脚本；`tests/packaging/test_install_flow.sh`
  在宿主用桩命令跑 plan/validate（不写盘）。
- **P0 能力表测试**：`test_install_plan.py` 断言 TUI 只列目标 rootfs 实际存在的
  timezone/keymap/locale；P0-B 下强制只允许 `UTC`/`us`/`C.UTF-8`，且计划里
  不出现选了会失败的选项。
- `make -C tests packaging` 必须仍 RC=0。

### 12.2 QEMU 装机

| 用例 | 步骤 | 断言 |
|---|---|---|
| I-1 交互默认 | 选 Install，按默认走完（磁盘输 `yes`） | 装完重启；hostname=aikernel；UTC；DHCP；无 SSH key；GRUB 四项按 P2 的 B-1 验收 |
| I-2 交互自定义 | hostname=lab01、tz 按 P0 能力（P0-A: Asia/Shanghai；P0-B: UTC）、static 网络、SSH key | 目标文件逐项正确；`sshd -T` 仅密钥；root authorized_keys 0600 |
| I-3 取消 | 磁盘确认输 `n` | 不写盘；返回/重启；目标盘无分区变化 |
| I-4 无人值守 | 选 unattended defaults | 无提问完成；事件 JSONL 完整；退出码 0；`autoreboot=1` 关机 |
| I-5 失败 | 人为给不存在的盘/只读介质 | 退出码 3/4；错误页/日志；不 panic |
| R-1 ISO Rescue | 装好后从 ISO 选 Rescue | 找到 root；chroot 后能读 `/etc/hostname`；不格式化 |
| B-1 GRUB 四档 | 分别选 Normal/Verbose/Serial/Recovery | 前三进 gate；Recovery 进 root shell；`mount -o remount,rw /` 可写 |
| B-2 tty2 | 首启后 Ctrl+Alt+F2，admin 密码 | 进 bash；`id` 为 admin；root 登录失败 |
| S-1 SSH ai | 装 SSH key；`ssh -t host ai` | 进 OCC TUI；journal 有 `channel=ssh`；工具面与控制台一致 |
| S-2 API | `POST /ask` + token | 200/answer；无 token 401 |
| W-1 W2 | SSH root/admin 在 TUI 触发 W2 | 记录实际行为；不 panic、不绕过审计 |
| E-1 回归 | v5 console/desktop `edition_acceptance.py` | 67/114 PASS、`EDITION_BOOT_PASS`；底座门 diffs=0 |

### 12.3 门禁

- `make check`、`make test`、`make -C tests packaging`、`tools/check_tree.sh`；
- `MANIFEST.sha256` 重生成 + `sha256sum -c` RC=0；
- L1/Windows 同 HEAD；无 QEMU 残留；测试盘按清单+SHA 删除。

---

## §13 施工阶段与提交边界

### P0 地基（先做，行为不变）

1. **前置数据决策（P0-A/P0-B）**：按 §1 第 1 条，先补 rootfs 的
   `tzdata`/`kbd`/`locales` 数据或确认降级；把可用时区/键盘/locale 列表
   写进 plan 能力表。P0-A 需单独提交 rootfs 内容变更（不动安装器逻辑）；
   P0-B 只改安装器文案与选项。
2. 新增 `aik-install-plan.sh`、`aik-install-exec.sh`：把现有 `init` 的步骤
   原样搬进 exec，`init` 只做挂载/分派；默认交互路径仍走现有 Y/n（暂时），
   保证 v5 验收不回退。
3. 新增 `test_install_plan.py`、`sh -n` 测试；`make -C tests packaging`。
4. 提交：`install P0: plan/exec split, no behavior change`。

### P1 交互向导

1. 实现 TUI 7–9 屏（磁盘/主机名/时区/键盘/locale/网络/SSH/摘要/进度）。
2. `infra` 阶段写 hostname/timezone/locale/vconsole/network/SSH key。
3. 磁盘确认改 `yes`；auto 路径保持默认。
4. QEMU I-1/I-2/I-3/I-4/I-5；提交 1–2 个 commit。

P1 候选保留 VGA 和串口两项交互入口。制作介质时提供有效 `AIK_ISO_INSTALL_PLAN`
才追加无人值守项，plan 必须显式指定目标盘。未带 `aiinstall.mode` 的启动保留
旧交互路径。P1 验证当前默认 GRUB 两项的安装启动，四项与版本注入按 P2 验收。

### P2 启动与救援

1. 安装介质 GRUB 4 项；装好后 GRUB 4 项 + 版本注入。
2. `aik-install-rescue.sh` + ISO Rescue 菜单。
3. tty2 文档/验收；首启指南/README 更新。
   - 指南内容改 `build/gen_first_boot_guide.py` 模板后必须重跑生成器，
     `tests/packaging/test_first_boot_guide.py` 与 `--check` 必须过。
   - `factory/root/README.md` 的 VGA 入口文案（tty1 aik-console / tty2 getty）
     随 v6 构建修正；v5 保持原样，避免已验收 ISO 与源码出厂件不一致。
4. QEMU R-1/B-1/B-2；提交。

R-1、B-1、B-2 已通过，证据及双版回归见 [12-03 日账](../../../ledger/daily/2026/2026-12-03.md)。

### P3 SSH AI 与收尾

1. `factory/usr/local/bin/ai` + manifest/refresh 安装。
2. SSH 测试 S-1/S-2/W-1；文档。
3. 执行全量回归。按 v5 的 67/114 判据复跑候选双版及底座门，更新台账和任务书后提交。

S-1、S-2、W-1 的实测结果与证据见 [12-03 日账](../../../ledger/daily/2026/2026-12-03.md#plan-1-p3--ssh-ai-与装机流程收尾)。

> 每个 commit 显式 `git add <路径>` + `git commit -F <消息文件>`；不 push；
> 每批跑 `check_tree`；MANIFEST 先 add 新文件再生成。

---

## §14 风险与回退

| 风险 | 影响 | 缓解 |
|---|---|---|
| 误擦盘 | 数据丢失 | 摘要+输入 `yes`；auto 必须显式 `target_disk`；测试盘一次性 |
| initramfs 缺工具 | 脚本跑不通 | P0 前置验证；只依赖 busybox 已列 applet；必要工具在 build.sh 加 |
| 目标 rootfs 缺 locale/keymap | 装机失败 | 验证后只提供可用选项；默认 UTC/C.UTF-8/us |
| 静态网络接口名不确定 | 配置错 | 从 `/sys/class/net` 列；仅写配置不现场联网 |
| 版本串写死 | 制品不一致 | `/aik-version` 单源；build.sh 注入；测试比对 |
| GRUB 4 项破坏现有启动 | 开不了机 | QEMU B-1 覆盖；保留 Serial 项；失败回滚到旧模板 |
| tty2 被 gate 占用 | 断救援路 | tty1 使用 `aik-console`，tty2 保留普通 getty。QEMU B-2 验证两种切换方式 |
| SSH ai 工具面不一致 | 远程能力缩水 | 显式设 `OCC_*` 三变量；S-1 对比 `/tools` 输出 |
| W2 远程行为不清 | 安全口径错 | W-1 实测并写文档；不改策略除非拍板 |
| 现有验收脚本依赖旧菜单 | 台架挂 | 四项菜单有 plan 时选 Auto，其余情况选串口 Verbose。旧介质仍走原串口安装项 |

**回退**：P0 保留旧 `init` 步骤的等价执行；若 P1 出问题，`aiinstall.mode=legacy`
回到“Y/n + 默认值”路径（保留一个 release 周期）；GRUB 模板保留旧两项副本，
失败可切回。任何回退都不删除用户盘数据，只影响新装。

---

## §15 DoD 清单（逐项打勾）

- [x] P0 前置验证 4 项有证据
- [x] plan.env schema/validate 单测通过
- [x] 交互 TUI 8 屏可返回、取消和确认
- [x] 交互擦盘前须输入 `yes`，auto 按显式计划完成
- [x] hostname、timezone、locale、keymap、network 与 SSH key 写入正确
- [x] 安装介质与装机盘各有 GRUB 4 项
- [x] Recovery `init=/bin/bash` 与 ISO Rescue 均可用
- [x] tty2 admin 登录 bash，root 口令保持 locked 且已实测拒绝密码登录
- [x] SSH `ai` 进 TUI，journal 有审计，`/ask` 经隧道完成鉴权与问答
- [x] 最终候选 console 67、desktop 114 项全过，达 v5 基线，共享底座差异 0
- [x] make check / make test / packaging / check_tree / MANIFEST 全绿
- [x] README、指南、BUILD、出厂 README、控制台架构和台账已更新
- [x] L1 与 Windows 同 HEAD，QEMU 与本轮测试盘已清理
