# 装机与启动流程

第 1 至 7 节记录 **17.15.0 v5** 正式制品，依据发布时的安装器、GRUB、出厂树检查
和 v5 desktop QEMU 实测（2026-12-02）。第 8 节描述 **18.0 候选版** 的入口。

## 1. 安装介质 GRUB

`packaging/iso/grub.cfg` 只有 2 项，`timeout=8` 秒：

| # | 菜单项 | 控制台顺序 | 交互落点 |
|---|---|---|---|
| 1 | `Install AIKernel 0.1.0-alpha.17.15.0` | `console=ttyS0 console=tty0` | VGA tty0 |
| 2 | `Install AIKernel 0.1.0-alpha.17.15.0 (serial console)` | `console=tty0 console=ttyS0` | ttyS0 |

- 内核参数：`vga=791 lsm=ai,bpf kunit.enable=0`，`initrd /boot/initrd.img`。
- 没有 unattended、verbose、Rescue existing system 菜单项。
- `packaging/iso/build.sh` 用 `grep -q "$VERSION"` 断言菜单版本串与 `build/VERSION` 一致，再原样复制 `grub.cfg`；不是运行时替换。

## 2. 安装器

v5 的 `packaging/initramfs/init` 是 busybox ash 写的 PID1 线性脚本（309 行），顺序固定：

1. 挂 proc/sys/dev，挂载 ISO（sr0–sr2 三轮重试），校验
   `rootfs-factory.tar` 与 `boot/bzImage`；
2. 扫 `/sys/block` 选盘（排除 loop/ram/dm/md/nbd/rom/sr，容量 ≥6 GiB）；
   多盘时只让选序号；
3. 打印目标盘与 `ALL DATA WILL BE ERASED`，确认问句 `[Y/n]` 默认 Y
   （回车继续，仅显式 `n` 取消）；
4. `sfdisk` 写 MBR：p1 = ESP FAT32 512 MiB（type ef、bootable），
   p2 = Linux ext4 其余；
5. `mkfs.vfat -F32 -n AIK-EFI`、`mkfs.ext4 -F -L aikernel-root`；
6. 解压 `rootfs-factory.tar` 到 p2，断言 `usr/lib/systemd/systemd`；
7. 建 2 GiB swapfile（chmod 600、mkswap）；
8. 复制内核到 `/boot/vmlinuz-aikernel`；
9. 生成 32 hex `/etc/aikernel/api-token`（0600）；
10. 写 fstab（root/ESP UUID、swapfile），挂 ESP 到 `/boot/efi`；
11. `grub-install` 双跑（i386-pc 与 x86_64-efi，各自 try/catch，任一成功即可；
    ESP 另放 fallback `\EFI\BOOT\BOOTX64.EFI`）；
12. 写目标盘 `/boot/grub/grub.cfg`，sync、umount，提示完成。

安装期**没有** hostname、timezone、locale、键盘、网络、admin 密码、SSH 公钥
交互；这些值不由安装器写入。admin 身份与密码在首启 gate 建立。

## 3. 装好后的 GRUB

安装器生成 `/boot/grub/grub.cfg`，只有 2 项，`timeout=3` 秒：

| # | 菜单项 | 控制台顺序 |
|---|---|---|
| 1 | `AIKernel 0.1.0-alpha` | `console=ttyS0 console=tty0` |
| 2 | `AIKernel 0.1.0-alpha (serial console)` | `console=tty0 console=ttyS0` |

- 两项都含 `root=PARTUUID=<p2> rw lsm=ai`，默认项另含 `vga=791`。无 `initrd` 行，
  根文件系统由内核内建 ext4 直接挂载。
- 菜单标题写死为 `0.1.0-alpha`，不随 `build/VERSION` 更新。
- 没有 Recovery、Verbose 菜单项。
- 与安装介质差异：介质是 `lsm=ai,bpf`，装后盘是 `lsm=ai`（已知限制 B-105）。

## 4. 启动到登录门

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

## 5. 首启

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

## 6. 救援现状

17.15 没有 Recovery / Rescue existing system 菜单项，也没有 ISO 内救援执行器。
现状可用路径包括：

- 编辑装机盘 GRUB 默认项临时附加 `init=/bin/bash`。v5 desktop QEMU 中
  已确认进入 UID 0 的 bash 并写入根分区。重挂载前需挂载 proc 和 sysfs，
  使 `mount -o remount,rw /` 能解析 fstab 的 UUID；
- tty2 普通 login（已验证 admin 进入 `/bin/sh`）；
- SSH bash（仅密钥）；
- 用安装介质重新引导（会再次进入安装器，不提供“救援现有系统”）。

## 7. 已知边界

- 装机盘默认不带 bpf LSM（B-105）：程序可加载但不生效，工具会告警。
- 安装器不安装 initramfs，启动链没有 `(initramfs)` 提示符。
- 无 LUKS、Secure Boot、GRUB 密码；安全档为 `standard`。
- 装后 GRUB 标题停在 `0.1.0-alpha`，与 ISO 标题和 `build/VERSION` 不一致。

## 8. 18.0 候选版

### 安装介质和装机盘

- 安装介质 GRUB 提供交互安装、无人值守安装、verbose 交互安装和 ISO Rescue。
  交互安装先确认目标盘擦除，再在摘要页确认执行。无人值守安装从介质读取计划，
  其中须明确指定目标盘。
- 向导可设置主机名、DHCP 或静态网络以及 root SSH 公钥。候选镜像的时区、键盘
  和 locale 使用 `UTC`、`us`、`C.UTF-8`。首启 admin 凭据由控制台 gate 建立。
- 装机盘 GRUB 使用介质版本，提供正常启动、`verbose`、`serial console` 和
  `recovery shell`，默认 5 秒后正常启动。在菜单按 `e` 可临时编辑当次参数，按 `c`
  打开 GRUB 命令行。

### 首启和救援

- 借助 VGA tty1 或串口 ttyS0 完成控制台 SETUP。图形登录卡按 `Ctrl+Alt+F2`，
  fbterm/OCC 会话按 `Alt+F2`，可在 tty2 以新建 admin 的同一密码登录 bash。
  系统 root 口令处于锁定状态。
- 装机盘 `recovery shell` 启动 root bash。需要重挂载根分区时，先挂载 proc 和
  sysfs，再执行 `mount -o remount,rw /`。修复后执行 `sync` 和 `reboot -f`。
- 从安装介质选择 `Rescue existing AIKernel system`，选择已有的 AIKernel ext4
  根分区。默认只读且跳过日志回放，需进入写模式时输入 `rw`。退出 bash 后卸载
  救援器自身挂载，按提示重启。具备物理访问的操作者可通过两种救援方式获得 root。

### SSH 和程序化调用

为登录账号配置公钥后，以 `ssh user@host` 打开其登录 shell，出厂 root 和首启
admin 均为 bash。`ssh -t user@host ai` 显式进入 OCC TUI，沿用 SSH 账号身份，
并在 journal 中留下 `session-start channel=ssh` 启动记录。回环 `/ask` 使用独立
API token，远程可通过 SSH 隧道调用。[命令与身份说明](console-entry.md)

施工顺序和验收判据见宿主 `docs/plans/integrated-system/install-boot-flow-plan-2026-12-02.md`。
