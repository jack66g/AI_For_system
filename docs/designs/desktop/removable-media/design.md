# 可移动介质自动挂载与弹出 — 设计（只读调研产物）

> **§3.2–§3.5 为第三版设计，待上机验收（2026-12-11，x1r2）**：按上机返工三版
> （证据包 x1r2@b0af70e0d79d 对应轮，工作区证据目录 `work/gui-refresh/accept/`，不进 git）改写——单元类型与两个动词、席位模型、
> 移除链与审计、规则的 SYSTEMD_READY。其余章节仍是第一版调研原文，未动。
>
> **状态（12-12）：上机验收通过**（A 轮 174 过/0 败/1 跳过、B1 轮 8 过/0 败、
> B2 轮 34 过/0 败/1 跳过），**已集成入库，提交 `0f0b487`**。本稿已按入库代码
> 逐节核对，更正处均标「12-12 按入库代码更正」；逐节对照表与「代码没做设计稿
> 写的」清单见证据包 x1r2@b0af70e0d79d 内 design-docs/report.md。

调研基线：源码树 `wt-gui-refresh` @ `c0789ba`（只读，用 `git show/grep` 读提交态）；候选机（只读 SSH 查询，未做任何写入）。本文不含代码改动，是实施方案设计。

---

## 0. 结论（先读这里）

1. **候选机差的东西非常少，方案可以很小**：systemd-udevd 249 已在跑（`/etc/udev/rules.d` 为空、无自动挂载规则），内核已内置 `vfat / msdos / iso9660 / ext2-4 / fuse`，util-linux 的 `mount/umount/blkid/lsblk/findmnt` 都在。**只缺一条 udev 规则 + 一个 root 辅助程序**，不需要 udisks/autofs/pmount，也不动内核。
2. **本轮内核冻结决定了硬边界**：`/proc/filesystems` 里没有 `exfat / ntfs / udf / f2fs`，用户态也没有 ntfs-3g / mount.exfat。**exFAT、NTFS 这轮做不了**（加 FUSE 件=引第三方二进制，要走 third_party 锁，另立项）。设计里对这两类给明确的人话提示「格式不支持」，不静默失败。
3. **挂载面**：`vfat`（U 盘主流）、`iso9660`（光盘）、`ext2/3/4`。挂载点 `/media/<净化后的卷标>`，选项 `nosuid,nodev,noexec,uid=<席位用户>,umask=077`（vfat/iso9660）——`noexec` 建议默认开（可配置）。（12-12 按入库代码更正：vfat/iso9660 还带 `gid=<席位>`；iso9660 恒 `ro` 且带 `iocharset=utf8`；`nosuid/nodev/noexec/ro` 只经 mount(2) 标志位传，选项串里只有文件系统自己的选项——生效面以 §3.4 表为准。）
4. **「设备」侧栏现状只列 `/media` 已有目录**（`file_browser.c` `FILE_PLACE_DEVICES`）。自动挂载落地后，**即使不改侧栏**，插 U 盘 → `/media/<label>` 出现 → 点「设备」就能进——最小可用一步到位；侧栏逐设备行与「弹出」按钮作为增强分两步做。
5. **刷新零成本**：桌面 shell 本来就有 2 秒采样定时器全量重绘（`shell.c` `enable_system_refresh`/`sample_timer`），侧栏每帧都重新调 `file_browser_list_places`——挂载点出现/消失会在 ≤2s 内自然反映，**不需要新的通知通道**。
6. **弹出（卸载）入口**：席位用户无 sudo、无 polkit、无 udisks；`mount/umount` 虽是 setuid 但只认 fstab `user=`。推荐**同一 C 辅助程序做成 setuid-root、子命令分权**：`mount` 子命令只给 root 单元用，`eject <挂载点>` 子命令给席位用户用（严格校验：只认自己注册表里的挂载点、uid 匹配、忙时返回 EBUSY 人话）。备选：root 守护 + datagram socket（照抄 `aik-auditd` 模式），多一天工作量。（12-12 按入库代码更正：eject 许可按三版放宽为 root、属主、**当时的席位用户**三选一，审计写明 rule=root/owner/seat；对调用方只回一行 ASCII 结果码，人话进 journal，用户文案由桌面按码翻译——见 §3.4、§3.6。）
7. **安全底线**：辅助程序**以 sysfs 为准、不信任 uevent 报文内容**（设备名白名单正则 + `/sys/class/block` 反查 + dev_t 对账 + 可移动位检查）；挂载点只允许 `/media` 下单层净化名；挂载选项全部硬编码白名单，label 只用于命名且先净化；LUKS/swap/LVM/RAID/整盘系统盘一律拒挂；审计一行走现成 `user/shared/audit/audit_line.c`（datagram 到 `aik-auditd`，回退本地写）。
8. **aistreamd 不动**：`hotplug-advisories.jsonl` 的写入方是 `aistreamd`（`user/services/event-stream/`，`aikernel-streams.service`），它自己订 `NETLINK_KOBJECT_UEVENT` 组 1，但它是「只建议、`executed` 恒 false」的 C7 红线服务——**不要**把挂载动作塞进去，另起独立小件。
9. **测试不真挂载可打桩**：辅助程序把 `mount/umount2/mkdir/stat` 收进函数指针钩子（event-stream 测试已有 TEST ONLY hooks 先例），单测喂 fixture；真机验收用 loop 设备（`/proc/filesystems` 有 fuse 无妨，loop0-7 在位）+ conf 白名单放行，VM 第二块虚拟盘走真 udev 链路。
10. **工作量约 6–9 人日**，分四步：辅助程序+规则（P1）→ 文件窗口侧栏设备行（P2）→ 弹出（P3）→ 审计/文档/打样（P4）。需拍板的点在 §7（五项主点加一项小项）——12-12 更正（原写「5 件」）：六项均已按推荐拍板落实（辅助程序头注与 conf 注释逐条引用了拍板号）；P1、P1.5 与 P3 的辅助程序侧已入库，P2 与 P3 的窗口面未入库，进度见 §6 状态列。

---

## 1. 现状盘点（代码库事实）

### 1.1 谁在写 hotplug-advisories.jsonl

- 写入方：`aistreamd`，源码 `user/services/event-stream/`（`as_hotplug.c/.h`、`as_streams.c`、`as_event.c`），出厂服务 `factory/etc/systemd/system/aikernel-streams.service`。
- 监听：`as_streams.c` 直接 `nl_open(NETLINK_KOBJECT_UEVENT, groups=1)`（约 978 行），uevent 文本解析在 `parse_uevent_buf()`。
- 流水线：sense→infer→decide→advisory JSONL（`/var/log/aikernel/hotplug-advisories.jsonl`，0600，日限 200 条）。
- **会不会执行动作：不会，永远不会。** `as_hotplug.h` 写死 C7 红线：「act 级永远不存在，advisory 的 executed 字段恒为字面量 false」「设备移除/下线类动作永不自动执行」。候选机日志实证：dev 字段还被 SENSE redact 成 `/***`。
- 结论：这是**观测面**，不是执行面。挂载动作放这里会破坏红线设计；独立新件。

### 1.2 出厂树与组装链（新东西放哪、走哪步）

- `factory/` ↔ rootfs 绝对路径一一对应（`factory/README.md`）；`build/p55_factory_stage.sh` 只是 IME 面的补装脚本。
- 正式装配链：
  1. **一方二进制**：源码进 `user/services/<目录>/`，`Makefile` 出 tracked ELF；顶层 `Makefile` 的 `world` 目标加一行；`packaging/factory/factory_manifest.py` 的 `ENTRIES` 加一条（`MANAGED_DIRS` 含 `usr/local/bin`、`usr/local/sbin`、`usr/local/lib`）；`packaging/factory/refresh.py` 是清单驱动的安装器（`install_file(REPO/factory/... → $FROOT/...)`，装后 md5 对账）。
  2. **etc 配置/规则/单元**：tracked 进 `factory/etc/...`，refresh.py 加对应 `install_file` 行（现有先例：`aistreamd.conf`、`aikernel-streams.service` 等都是这么装的）。
  3. **开机自启**：`build/factory-service-wants.tsv` + `build/factory_service_wants.py` 重放 wants 链接。我们的模板单元是 **udev 拉起、不静态 enable**，所以不用动这个表。
  4. **ISO**：`packaging/iso/build.sh` 对 `$AIK_FACTORY_ROOT`（w7i-rootfs）跑 ENG-14 清单审计后打 `rootfs-factory.tar`——清单审计不过 ISO 拒绝出，所以 manifest 必须同步登记。
- 因此新件落位：
  - `user/services/automount/Makefile`、`aik-automount.c` → 产物 `user/services/automount/aik-automount`（ELF，静态链接，安装为 **setuid 4750 root:aik-gate** 的 `/usr/local/bin/aik-automount`）。12-12 按入库代码更正（原写 4755 root:root）：组是席位组 aik-gate（gid 942，`refresh.py` §1c 建组并断言在位）；出厂清单条目 `mode=4750, gid=942`，`refresh.py` 装完 `chown 0:942`、`chmod 4750` 并做同值锚断言——只有席位组成员能执行这个 setuid 件。
  - `factory/etc/udev/rules.d/81-aik-automount.rules`
  - `factory/etc/systemd/system/aik-automount@.service`（`Type=simple` 模板：主进程是辅助程序的 `watch` 子命令、常驻看守，`ExecStop=clean` 收口，`BindsTo=dev-%i.device`；udev `SYSTEMD_WANTS` 拉起、不静态 enable）——12-12 按入库代码更正（原写「oneshot 模板」；为什么是常驻见 §3.3）。
  - `factory/etc/aikernel/automount.conf`（旗控，默认出厂形态）
  - `factory/etc/tmpfiles.d/aikernel-runtime.conf` 追加一行：`d /run/aikernel/automount 0755 root root -`（运行时注册表目录）——12-12 按入库代码更正（原写大写 `D`）：小写 `d` 只建目录，`systemd-tmpfiles --remove` 时不会把它删掉；上机验收过的就是小写（该文件第 9 行）。
  - `packaging/factory/factory_manifest.py` ENTRIES + `packaging/factory/refresh.py` install_file 若干 + 顶层 `Makefile` world/WORLD_ARTIFACTS + `MANIFEST.sha256` 重算（发布流程既有步骤）。
  - 测试与语言面（12-12 按入库代码补记，原稿没列）：`tests/Makefile` 的 `automount`/`console` 目标与 `tests/catalog.tsv` 两行登记；`user/services/automount/tests/`（`test_aik_automount.c`、`test_wiring.sh`）；`aikctl` 加只读的 `media list` 与 `tests/test_media_list.py`；桌面侧 `file_eject_result_text()`（按码取文案）与语言表 `build/i18n/strings/am1-media-eject.tsv`（16 键）、重出的 `cjk_strings_baseline.txt`/`desktop_lang_tab.h`；`.gitignore` 忽略构建产物；`factory/README.md` 单元计数改 23 件。两个语言生成物不在出厂清单里（裁决见集成评审记录）。

### 1.3 「设备」侧栏现状（衔接点）

- `user/desktop/native/file_browser.c` `file_browser_place_info()`：`FILE_PLACE_DEVICES` = `/media`（可访问且有内容）否则 `/mnt`，只给**一个目录**；`dir_has_entries()` 看有没有挂载点目录。点「设备」= 进这个目录（`file_browser_goto_place`）。
- `file_browser.h`：`struct file_place_info { label[64], path, available }`，`enum file_place` 5 个固定项。
- `files_ui.c`：侧栏 `sidebar_draw()` 每帧对 5 个固定 place 各画一行（`place_rect()` 固定行高）；工具栏 `enum files_tool` 13 项（含 TOOL_REFRESH）；`file_browser_refresh()` 全量重扫。
- `shell.c`：`enable_system_refresh()` 挂 2 秒周期 timerfd，`sample_timer()` 无条件 `redraw()`——**窗口重绘时侧栏会重查文件系统**。
- 错误提示机制现成：`file_browser.last_error`（`FILE_ERROR_MAX=512`）+ files_ui 对话框路径。

### 1.4 aikctl 与其他可能的宿主（为什么都不选）

- `aikctl`（`user/services/aikctl/aikctl`）是 **Python 脚本**（出厂清单注明），且属控制台/策略域——硬约束「出厂运行时全 C」，挂载辅助不并入它。
- `aik-console`（Python）管席位降权链，是调用方不是执行方。
- `aik-auditd`（C，root 常驻，`/run/aik-auditd.sock` 0666 + SO_PEERCRED）：**可借鉴的模式**（若拍板不用 setuid，弹出走守护 socket 就抄它的骨架）。
- 结论：独立小件 `aik-automount`，一个二进制两种用法（root 单元 mount / 席位 eject），复用 `user/shared/audit/audit_line.c`。

---

## 2. 候选机事实清单（只读实测，2026-12-09）

| 项 | 事实 | 对设计的影响 |
|---|---|---|
| 系统 | Ubuntu 22.04，内核 **6.18.66**（冻结），glibc 2.35 | 用户态面是 jammy |
| `/proc/filesystems` | 有 **vfat、msdos、iso9660、ext2/3/4、fuse/fuseblk**；**无 exfat、ntfs、udf、f2fs**；`/lib/modules/6.18.66/kernel/fs/` 为空（无 fs 模块可补） | 支持面=§0.3；exFAT/NTFS 本轮不可做 |
| udev | **udevadm 249、systemd-udevd active**、`/run/udev` 在位；`/etc/udev/rules.d/` 空，lib 规则 39 条（含 60-block.rules，不做挂载） | 加规则即生效；blkid 内置探测可用（`/run/udev/data/b*` 文本含 `E:ID_FS_TYPE=...`，无需 libudev） |
| 自动挂载 | 无 udisks/pmount/autofs（autofs inactive、无 automount）；fstab 只有 `/、/boot/efi、swap` | 无现成路径，方案自建 |
| 挂载工具 | `mount/umount`（**setuid root**，util-linux）、`blkid`（/usr/sbin）、`lsblk/findmnt/losetup` 在；`eject(1)` 无 | 卸载/退盘要自己做（`umount(2)`/`umount2(MNT_DETACH)`） |
| 目录 | `/media`、`/mnt` 均 root:root 0755 空；`/run/media` 不存在 | 用 `/media/<label>`，沿用现状 |
| C 工具链 | 候选机 **无 gcc/cc/make/ld**（仅 /usr/local/bin/ar） | 辅助程序必须**构建机交叉产出、静态链接**（glibc 静态库构建机 libc6-dev 自带），候选机零依赖 |
| setuid 现状 | chfn/gpasswd/newgrp/mount/umount/passwd/su/ssh-keysign/dbus-launch-helper | setuid 辅助有系统先例，但必须过严格校验清单（§5） |
| 用户/席位 | 席位用户（uid 1000）正在 tty1 跑 `aik-desktop-graphics --files-root <HOME>`；无 polkit/sudo/无 /run/user | eject 权限判定用 uid 对账；席位 uid 靠桌面进程探测 |
| 测试资源 | loop0-7 在位；sr0(RM=1)；sda 为系统盘(RM=0) | loop+conf 白名单=免插盘真机验收；VM 加 USB 控制器虚拟盘=真热插拔路径 |
| 审计通道 | `aik-auditd` 账本 + `/run/aik-auditd.sock`（0666，SO_PEERCRED）；共享组行件 `user/shared/audit/audit_line.c`（纯 libc，静态可用，注明「客户端不做 NSS」——静态友好） | 审计一行直接复用 |

---

## 3. 方案：一条规则 + 一个 C 辅助 + 一份旗控

### 3.1 数据流

状态（12-12）：按入库代码核过——本图的「拉起形态」「拔盘清理链」「弹出契约」三处按三版与入库代码改写；GUI 弹出按钮未随本批入库（见 §3.6 状态行与报告 C1）。

```
插入 U 盘
  内核 uevent → systemd-udevd
    81-aik-automount.rules：IMPORT{builtin}="blkid" → 只放行 ID_FS_USAGE=="filesystem"
      且 KERNEL ∈ { sd[a-z](ATTR{removable}==1), sd[a-z][0-9]+(ATTRS{removable}==1), sr[0-9]* }
      → TAG+="systemd", ENV{SYSTEMD_WANTS}+="aik-automount@%k.service"
      （白名单设备而介质不在：SYSTEMD_READY=0 先收进 inactive，介质到来翻回 1）
    systemd 拉起模板单元 aik-automount@<sdX>.service（Type=simple，主进程常驻）
      ExecStart=/usr/local/bin/aik-automount watch %i       ← root，看守
        watch 每秒轮询 sysfs 与 udev 数据库；席位在、介质是新的一张
        → 另起子进程跑 mount %i（30s 超时，注册表锁由子进程自己拿）：
        校验（§5）→ 选挂载点 /media/<label净化> → mount(2) 选项白名单
        → 写注册表 /run/aikernel/automount/<name>.rec（uid/dev/fstype/
          挂载点身份 mpdev/mpino、介质身份 fsid）
        → 审计一行（aik-auditd datagram，回退 root 账本）
  文件窗口 ≤2s 重绘 → 「设备」入口能看到 /media/<label> → 点入即用
拔出 U 盘（未弹出）
  remove 事件不拉单元（规则只认 add|change）：设备单元消失
    → BindsTo=dev-%i.device 停本模板单元 → ExecStop=clean %i 兜底：
    还挂着的 umount2(MNT_DETACH)；收口挂载点目录与 .rec、补 remove 审计
    （systemd 先卸的记 by=systemd，本程序卸的记 by=helper）
GUI「弹出」按钮（P3；按钮未随本批入库）
  席位进程 execv setuid 辅助：aik-automount eject <挂载点名>
    许可校验（root / 属主 / 当时的席位用户）→ sync() → 严格 umount2(路径,0)
      EBUSY → 退出码 16 + 结果码 E_BUSY，桌面按码弹
        「设备正在使用，请先关闭其中打开的文件再弹出。」
      成功 → 删空目录 + 注销记录 + 审计 + 写 <dev>.eject「已弹出」标记
```

### 3.2 udev 规则（`factory/etc/udev/rules.d/81-aik-automount.rules`；第三版）

状态（12-12）：上机验收通过，已集成入库（提交 `0f0b487`）。本节规则体与入库文件逐行一致；入库文件只是多了一段解释性注释头（45 行）。

```text
SUBSYSTEM!="block", GOTO="aik_end"
ACTION!="add|change", GOTO="aik_end"
IMPORT{builtin}="blkid"

# 光驱（含整盘 iso9660）
KERNEL=="sr[0-9]*", GOTO="aik_fs"

# 可移动盘：整盘或分区（removable 只在盘级，分区用 ATTRS 上溯）
KERNEL=="sd[a-z]",  ATTR{removable}=="1", GOTO="aik_fs"
KERNEL=="sd[a-z]*[0-9]", ATTRS{removable}=="1", GOTO="aik_fs"
GOTO="aik_end"

LABEL="aik_fs"
# 文件系统面才挂；LUKS/swap/LVM/RAID 在辅助程序里再拦一道（人话+审计）。
# 走到这里的只有上面三条白名单——SYSTEMD_READY 不会落到别的设备上。
ENV{ID_FS_USAGE}!="filesystem", GOTO="aik_ready0"
ENV{ID_FS_USAGE}=="filesystem", TAG+="systemd", ENV{SYSTEMD_READY}="1", ENV{SYSTEMD_WANTS}+="aik-automount@%k.service"
GOTO="aik_end"

LABEL="aik_ready0"
# 白名单设备、但介质不在（空光驱、取走了的盘位）：设备单元先收进
# inactive，等介质到来（change 事件）时上面那条把它翻回 active。
TAG+="systemd", ENV{SYSTEMD_READY}="0"
LABEL="aik_end"
```

要点（第三版）：只管 `add|change`，`remove` 不在这里拉单元——设备已消失时 blkid 探不到文件系统，systemd 249 的 PID 1 对 remove 也只做设备单元消失。`SYSTEMD_READY` 是为 systemd 249 的行为补的：**PID 1 只在设备单元第一次 active 时处理 `SYSTEMD_WANTS`**（`systemd.device(7)` 原文「systemd will only act on Wants= dependencies when a device first becomes active. It will not act on them if they are added to devices that are already active」；2026-12-11 构建机上 249.11 的手册核对，候选机同版本）——一直在位的设备（光驱里的介质来去）只有 `change` 事件，WANTS 不会重放，所以对白名单设备翻转 `SYSTEMD_READY`，介质取走 → 设备单元 inactive，新介质 → 重新 active → WANTS 重新处理（开机空光驱里插第一张盘也靠这一下）。这一条**绝不落到白名单之外的设备**（LVM 成员、加密盘、交换分区、普通硬盘分区），否则它们的 device 单元会被置成 inactive。规则不写 `RUN+=`——挂载耗时不得占 udev worker，交给 systemd 单元。

### 3.3 systemd 模板单元（`factory/etc/systemd/system/aik-automount@.service`；第三版）

状态（12-12）：上机验收通过，已集成入库（提交 `0f0b487`）。

```ini
[Unit]
Description=AIKernel removable-media automount (%i)
Documentation=file:/etc/aikernel/automount.conf
After=systemd-udevd.service
BindsTo=dev-%i.device
After=dev-%i.device
ConditionPathExists=/etc/aikernel/automount.conf

[Service]
Type=simple
ExecStart=/usr/local/bin/aik-automount watch %i
ExecStop=/usr/local/bin/aik-automount clean %i
Restart=on-failure
RestartSec=2s
TimeoutStartSec=30
TimeoutStopSec=30
NoNewPrivileges=false
PrivateNetwork=true
RestrictAddressFamilies=AF_UNIX
```

（`Documentation=file:/etc/aikernel/automount.conf` 一行为 12-12 按入库代码更正所补：原稿的 ini 块漏了它，入库单元里有。）

- **Type=simple、主进程是辅助程序的 `watch` 子命令（常驻看守）**：systemd 249 只在设备单元第一次 active 时处理 `SYSTEMD_WANTS`（见 §3.2），一直在位的设备换了介质 `ExecStart` 不会重跑——换盘由 watch 等；本单元的 ExecStart 一次到位，之后常驻。
- **`ExecStop=clean %i`（上机返工三版 D5b F / D6）**：设备消失时跑的是这一条——设备不在才清理（卸载/收口目录与记录、补审计）；设备还在（弹出后盘留在机里、手工 stop、关机）就什么都不做、**也不挂**。第二版的 `ExecStop=mount %i` 会把弹出的盘重新挂上，实测推翻。用 ExecStop 而不用 ExecStopPost：后者在「启动失败」后也会跑。
- **移除链（照实写；上机返工三版 D6，2026-12-11 候选机实测）**：带着挂载真删设备 → systemd 先停挂载单元（挂载单元绑在设备单元上，journal「Unmounting /media/…」= 卸载动作）→ 经 `BindsTo` 停本单元 → `ExecStop=clean` 兜底：设备已不在，把挂载点目录、注册记录收口，并**补一行 `remove` 审计**（谁、设备、挂载点、卸载者 by=systemd|helper、结果）。辅助程序这边凡注销任何一条注册记录都发审计（watch 的陈旧收口是 by=external，用户弹出是 by=eject）。并发安全：两边只在注册表 flock 内动记录；journal 文案分三种——「清理分支（本程序卸的）」「清理分支（兜底，systemd 先卸的）」「无事可做」。
- **`Restart=on-failure` + `RestartSec=2s`（上机返工三版约束 B）**：主进程自己退出（崩溃）时 ExecStop 不跑（手册 `systemd.service(5)`：正常停止序列才执行 ExecStop；249.11 手册 2026-12-11 在构建机核对），注册记录不会被误清；systemd 拉起来后 watch 接上现场——注册表里已有本设备的在位挂载就接着看，不重挂、不清记录。
- **不带头任何会建私有挂载命名空间的选项（上机返工三版 D4；2026-12-11 实测，候选机 systemd 249.11 / 内核 6.18.66）**：第二版带的 `ProtectSystem=full` + `ProtectHome=true` 让单元进了私有挂载命名空间——实测表（临时单元 bind mount 后看宿主）：带这两项（或只带其一，或再加 `MountFlags=shared`、`PrivateDevices` 等）→ 服务里根挂载 `shared,slave`，**宿主看不到挂载**；只带 `PrivateNetwork=yes` → `shared`，看得到；`PrivateNetwork`+`RestrictAddressFamilies`+`NoNewPrivileges`+`LockPersonality`+`RestrictRealtime`+`SystemCallArchitectures` → 看得到且宿主的 `/home`、`/root`、`/usr` 未被波及。手册依据（`systemd.exec(5)` PrivateMounts=/MountFlags= 段，249.11）：命名空间建起来后「all existing mounts are remounted to MS_SLAVE to disable propagation from the unit's processes to the host」「Setting this option to shared does not reestablish propagation」，且「Other file system namespace unit settings — PrivateMounts=, PrivateTmp=, PrivateDevices=, ProtectSystem=, ProtectHome=, ReadOnlyPaths=, … — also enable file system namespacing」。所以本单元只保留实测可见的那组收紧项；要再加沙箱选项，先上机验过再写进来。
- **`PrivateNetwork=true` 的前提**：watch 只轮询 sysfs 与 `/run/udev/data`（udev 数据库文件）——内核 uevent 按网络名字空间投递，私有网络里收不到 libudev monitor 的套接字；哪天把 watch 改成 monitor，先把这个选项一起改掉。
- 服务不静态 enable → `factory-service-wants.tsv` 零改动。

### 3.4 辅助程序 `aik-automount`（C11，静态链接；第三版）

一个二进制、四个子命令 + 三个自检/诊断入口：

| 子命令 | 身份 | 作用 |
|---|---|---|
| `aik-automount mount <dev>` | root | 设备在且有席位 → 挂载（无席位 → OK+审计 skip reason=no-seat，不挂）；设备已消失 → 清理分支（umount2(MNT_DETACH)+rmdir+删 rec+审计 remove） |
| `aik-automount watch <dev>` | root（单元主进程） | 每台设备一个看守：等席位（无席位不挂，席位出现下一轮挂）、等换介质（弹出过的介质不再挂，取走过或换了一张才再挂）；每次挂载尝试另起子进程、带 30s 超时；设备没了等 10 秒没人来停单元就自行收口退 0 |
| `aik-automount clean <dev>` | root（单元 ExecStop） | 设备不在才清理并补审计；设备还在就不挂也不卸（只收口「记录在、挂载已不在」的陈旧记录） |
| `aik-automount eject <挂载点名>` | 席位用户（setuid 4750 root:aik-gate） | 校验后 umount，EBUSY 退 16，成功退 0；许可：root、属主、**当时的席位用户**（审计写明 rule=root/owner/seat）；成功后写 `<dev>.eject`「已弹出」标记 |
| `aik-automount --selftest` | 任意 | 纯函数自检（跑单测断言，出厂可用） |
| `aik-automount --check-conf [路径]` | 任意（带路径须 euid==uid） | 只读核对配置，走 mount 的解析路径（装机断言用） |
| `aik-automount --seat` | 任意 | 只读打印探到的席位 uid 与来源编号 ①–⑥（上机核对席位模型用） |

**挂载点命名**（都在 `/media/` 下，单层）：
- 名字源 = `ID_FS_LABEL`；净化（12-12 按入库代码更正，`am_label_sanitize`）：控制字符/空格/`/`/`\` → `_`；非法 UTF-8 字节 → `_`；其余 ASCII 原样、合法多字节（中文卷标）原样；去前导 `.`；48 字节上限（UTF-8 边界截断、多字节段不拆）；全空/纯符号 → `udisk`。原稿的「字符集收敛到 `[A-Za-z0-9._-]`」与代码不符：可打印 ASCII 符号原样保留，纯符号名靠「结果里没有字母数字也没有多字节即兜底」挡住。
- 冲突：与现有目录同名或与已有挂载点名撞 → 后缀 `-(2)`、`-(3)`…（至 99）；最终兜底 `udisk-<UUID 前 4 个字母数字字符>`——12-12 按入库代码补：UUID 缺位时取 major:minor 的尾四位。
- 目录创建：`mkdir(0755)`，已存在则 `lstat` 必须是真目录且**不是 symlink**（`O_NOFOLLOW` 打开目录句柄，防 TOCTOU，见 §5）。
- 卸载后 `rmdir`（只删自己的、空的）。

**挂载选项白名单**（硬编码，按 fstype 查表，conf 不可绕过安全三件套）：

| fs | 选项 |
|---|---|
| vfat | `nosuid,nodev,noexec,uid=<seat>,gid=<seat>,umask=077,utf8,shortname=mixed` |
| ext2/3/4 | `nosuid,nodev`（+conf 允许时 `noexec`；ext 有 Unix 权限，不递归 chown，属主随盘） |
| iso9660 | `ro,nosuid,nodev,noexec,uid=<seat>,gid=<seat>,iocharset=utf8`（光驱恒只读） |
| 其余 | 拒绝（见下） |

- `noexec` 由 conf `noexec=1`（默认 1）控制；**安全三件 `nosuid,nodev` 永不可关**。
- conf `ro=1` 可全局只读兜底（默认 0）。
- 12-12 按入库代码更正（实现形态）：`nosuid/nodev/noexec/ro` 四个标准项只经 mount(2) 的标志位传，选项串里只有文件系统自己的选项——内核 6.18 的 vfat 见到选项串里的标准项回 EINVAL（上机返工二版 D2，候选机对照实测）；ext2/3/4 选项串为空，mount(2) 的 data 传 NULL。
- vfat 挂载前 `fsync`? 不需要；ext4 带日志脏盘由内核回放，属正常。

**拒绝清单（每条都有审计行 + journal 人话）**：

| 情形 | 处置 | 提示语（journal/审计 args 摘要） |
|---|---|---|
| 介质在位而**没有席位**（第三版 D5） | **不挂**（OK；审计 `skip reason=no-seat seat-source=<n>`），watch 等席位出现再挂 | 「介质在位但没有席位（来源 n），不挂：等席位出现」 |
| `ID_FS_TYPE=crypto_LUKS` | 拒挂 | 「设备已加密，本系统不做自动解密挂载」 |
| `LVM2_member` / `linux_raid_member` / `swap` / 空白盘（无 ID_FS_USAGE） | 跳过 | 「非数据文件系统，跳过」 |
| fstype ∉ {vfat,ext2,ext3,ext4,iso9660}（含 exfat/ntfs/udf/f2fs） | 拒挂 | 「此设备使用 X 格式，本系统暂不支持」 |
| 设备不可移动（RM=0 且非 sr*） | 拒挂 | 「非可移动介质，不自动挂载」（系统盘双保险：即使规则漏了也拦） |
| 目标 major:minor 已挂载在 `/media` 之外 | 拒挂 | 「设备已挂载于系统位置」 |
| conf `enabled=0` | 全局静默跳过（watch 记「这张介质处理过」） | journal 一行（不打审计，避免噪音） |

**重复插拔/竞态**：入口先 `flock(/run/aikernel/automount/.lock)` 串行化；查 `/proc/self/mountinfo` 中本 `major:minor` 已挂载 → 直接成功返回（幂等）。`change` 风暴不再靠 oneshot 合并（第三版不是 oneshot）：watch 每秒轮询一次 sysfs 与 udev 数据库，状态不变就不做事（空闲 CPU 实测 <0.01% 单核，2026-12-11 构建机）；挂载尝试在子进程里做，watch 睡觉与等子进程时都不持锁（尝试前把锁交出去）——不挡弹出。12-12 按入库代码更正：mount 子进程从进门到收尾全程持注册表锁（含 mount(2) 与写记录），原稿「锁只在动记录的短暂窗口内持有」只对 watch 成立；并发的 eject 会在锁上等 mount 子进程做完这一台。

**「已弹出、不再挂」（第三版，约束 A）**：弹出成功时把介质身份（类型+UUID+卷标+容量的 64 位散列 `fsid`）写进注册表的 `<dev>.eject`——状态落在 `/run` 下、不在 watch 进程内存里，看门进程重启之后仍然认得这张盘；watch 每轮比对，同一张介质不再挂；介质取走过（udev 数据库里一度没有文件系统）、设备真删、或换了一张（fsid 不同）时清掉。手工 `mount` 子命令不受标记约束（那是 root 的明确动作）。

**席位判定（第三版 D5 重做；六条来源，按先后）**：

| 来源 | 判定 | 说明 |
|---|---|---|
| ① | conf `seat_uid` 非 0 | **固定席位，优先于一切探测**（验收 A 轮走这条；gid 同值） |
| ② | `aik-desktop-graphics` 在跑 | 按 `/proc/<pid>/exe` 的**完整路径**认（`/usr/local/libexec/aikernel/desktop/aik-desktop-graphics`；exe 由内核解析，argv[0] 伪装无效；comm 被截成 15 个字符，不能按 comm 全称认），取它的真实 uid/gid |
| ③ | `aik-greeter` 在跑 | **无席位**——登录卡片挡在前面；tty1 上那个 root 会话只是卡片的宿主，不算。这一条不看版别。greeter 是 python 脚本（exe 指向解释器），按 comm=`aik-greeter` 或命令行里的脚本全路径认，且必须 uid=0（普通用户起个同名进程不算，否则谁都能让自动挂载停摆） |
| ④ | `/etc/aikernel/edition` 的内容**不是** `desktop`（控制台版、legacy、文件不在都算） | 本机控制台上文字会话的登录用户就是席位，**root 也是合法席位**（uid 0 时 `umask=077`，只有 root 读得了、弹得了）。判定纯看 /proc：会话首领（sid==pid）且控制终端是本机虚拟终端（/proc/stat 第 7 字段 1025–1087，串口 ttyS* 不算）的会话，登录用户=首领最早的直接子进程的真实 uid（getty→login→会话程序）；多处登录取最近登录的；ssh 会话（无本机控制终端）任何情况都不算 |
| ⑤ | 内容是 `desktop` 而 ②③ 都没命中 | 无席位（等登录） |
| ⑥ | 只有 ssh 会话 | 无席位（⑥ 的情形并入 ④⑤ 的判定：没有本机控制台会话就是无席位） |

没有席位就**不挂**（第二版在这里兜底成 uid=0 挂载——实测推翻：登录前挂上的盘席位用户读不了、弹不出）。watch 每秒重判，席位出现后的下一轮挂上；审计在第一次发现「介质在位而无席位」时记一行 `mount … result=skip reason=no-seat seat-source=<n>`（同一张介质只记一次，不刷屏）。

机器事实（2026-12-11 11:51–11:57，候选机桌面版实测，验收负责人提供）：`getty@tty1` 与 `serial-getty@ttyS0` 都是 `--autologin root`（出厂 drop-in），两个终端上都是 `login`(root) → `aik-console`(root)；桌面版 tty1 上是 `aik-greeter`（python3，root），登录卡片阶段没有任何非 root 用户进程；在卡片上登录后 greeter 退出，新出现 `aik-seat-audio`(root)、`aik-seat-display`(root)、`aik-desktop-graphics`(admin)、`aik-ime`(admin)、`aik-occ-watch`(admin)，控制终端都是 tty1，会话号就是开机时那个 root 会话；`loginctl list-sessions` 登录前后都是空的——所以**只看 logind 会话在这张镜像上探不到席位**，本设计不看 logind。`factory/usr/local/bin/fbterm:17`：只有 `/usr/local/libexec/aikernel/aik-greeter` 可执行时 `aik-console` 的门阶段才转给图形登录卡片，greeter 只在 Web 组件包里——**文字控制台版没有 greeter，tty1 一直是 root 的文字会话**（来源④让它成为合法席位）。

不做 NSS 调用（静态纪律）。

### 3.5 conf（`factory/etc/aikernel/automount.conf`，0644）

```text
# AIKernel 可移动介质自动挂载（C 解析：key=value，# 注释——整行的、行尾的都算）
enabled = 1          # 总闸（§7 拍板 1：出厂默认开）；0=完全回到现状
noexec = 1           # §7 拍板 2；0=允许介质上程序执行（不建议）
ro = 0               # §7 拍板 5：默认可写；1=全部只读兜底（光驱恒只读）
seat_uid = 0         # 固定席位（优先于一切探测）；0=自动探测（§3.4 六条来源）
allow_extra =        # 逗号分隔的额外放行设备名（仅测试 VM 用，如 loop0）
```

12-12 按入库代码更正：出厂默认 `seat_uid = 0`（自动探测）——原稿示例写的 `1000` 是验收 A 轮的临时设值（脚本把它临时写进 conf、退出时恢复），不是出厂值。解析语义按代码补两句：行尾注释在该行第一个 `#` 处截断（返工二版 D1）；坏值=挂载全拒并在 journal 逐处点名（行号、键、原值，D3）；conf 文件缺位=出厂默认，在位却读不到或超长=挂载全拒。

### 3.6 与文件窗口的衔接

**P1（不动窗口代码）**：挂载即出现 `/media/<label>`，「设备」入口现状已能进目录浏览——立即可用。

**P2（侧栏逐设备）**：
- `file_browser.h` 加：
  ```c
  struct file_device_info { char label[64]; char path[PATH_MAX]; char fstype[16]; int readonly; };
  size_t file_browser_device_list(const struct file_browser *b,
                                  struct file_device_info out[], size_t cap);
  ```
  实现 = 解析 `/proc/self/mountinfo`（取挂载在 `/media/` 下、深度 1 的项）+ 对每项读挂载点 statfs（`FSTYPE` 用 `statfs` 的 magic 映射，或读注册表 `.rec`）。
- `files_ui.c` `sidebar_draw()`：「设备」行下方为每个设备画一行（label + 弹出小图标占位）；行点击 `file_browser_goto_path()`（新增薄封装，走既有 history/crumb 链）。
- 刷新：`sample_timer()` 2s 全量重绘已覆盖；无需事件通道。手动「刷新」也覆盖。
- 现有 `FILE_PLACE_DEVICES` 目录语义保留为兜底。

**P3（弹出）**：

> 状态（12-12）：本小节**辅助程序侧已入库**——`eject` 子命令、结果码契约、语言表 16 键、桌面侧 `file_eject_result_text()` 与其单测；**工具栏 `TOOL_EJECT` 与 spawn 调用面未入库**（`file_browser.h` 注释明言「The eject call itself is not in the tree yet (design P3)」，见报告 C1）。下面的计划原文保留，作为下一批的依据。

- 工具栏加 `TOOL_EJECT`（「弹出」，仅当当前路径位于某设备挂载点内或侧栏选中设备行时可用；`tool_enabled()`/`tools[]` 布局各加一行）。
- 动作：`posix_spawn("/usr/local/bin/aik-automount", "eject", <挂载点基名>)` + `waitpid`；退 16 → 对话框「设备正在使用，请先关闭其中打开的文件再弹出。」；退 0 → 状态条「已安全弹出，可拔出设备。」；其他 → 按结果码取文案。12-12 按入库代码更正（语言口径定案）：不再显示辅助程序 stderr——辅助程序以 root 身份运行，读到的语言设置是 root 的那一份，它的句子不能给用户看；对调用方只回一行 ASCII 结果码（stdout 恒一行，OK 或 E_*），用户文案由桌面 `file_eject_result_text()` 按码经 `L_()` 翻译（16 码逐一有句，未知码兜底「弹出失败。」），辅助 stderr 只进 journal。
- `mount` 子命令对非 root 一律拒绝（setuid 程序内部 `getuid()==0` 才放行 mount），席位面只暴露 eject。

---

## 4. 安全面（必读）

**自动挂载不可信介质的风险面**：
1. 内核文件系统解析器漏洞（构造的 vfat/iso9660 镜像打内核）——内核冻结无法修补，缓解：**只挂白名单 fs**（vfat/iso9660/ext*），未知格式一律拒；`nosuid,nodev,noexec` 把提权面压到最小；高敏场景 conf `ro=1`。
2. 恶意文件（木马、 exploiter 文档）——`noexec=1` 默认；umask 077 只给席位用户可见；文件窗口打开仍由既有下载/打开链路把关。
3. 卷标/命名注入——label 只在净化后用作目录名；辅助程序全程 `execv` 不经 shell；注册表文件名也是净化名。
4. **uevent 伪造**——本地进程理论上能收/订 uevent 组，但 `mount` 子命令只接受 root 单元调用（setuid 程序内 `getuid()!=0` 拒 mount），且执行前**以 sysfs 为准**重验：设备名 `^[a-z0-9]{1,32}$` → `lstat /sys/class/block/<dev>` 存在 → 读 `dev` 文件得 `major:minor` → `stat /dev/<dev>` 的 `st_rdev` 对账 → 盘级 `removable` 位=1 或 sr*。四步任一不符即拒。凭空 uevent 打不进这条链。
5. **setuid 辅助的加固清单**：静态链接（免疫 LD_PRELOAD/LD_LIBRARY_PATH）；不读任何环境变量（conf 路径写死 `/etc/aikernel/automount.conf`；审计回退只写 root 账本，euid≠0 的误装形态行仅入 stderr——root 永不写任何用户目录）；argv 严格白名单子命令；路径参数只接受**净化名**（不含 `/`，杜绝传绝对路径）；卸载/删目录**不持挂载点自己的任何描述符**（12-12 按入库代码更正：原稿「先持挂载点 fd、umount 前后各 `fstat` 一次确认同一 inode 再 `rmdir`」在真机上每弹必 EBUSY——内核对严格 umount2 的忙判定是「挂载引用计数 > 2」，自持一个 fd 即自绊，x1r2 评审改掉）。入库做法：持父目录 `/media` 的 fd（`O_NOFOLLOW|O_DIRECTORY`）；挂载点目录身份在 mount 流程 `mkdir` 之后、`mount(2)` 之前用 `fstatat(父fd, 名, AT_SYMLINK_NOFOLLOW)` 取并记进 `.rec`；卸载后再取一次对账，`st_dev+st_ino` 一致才 `unlinkat(AT_REMOVEDIR)`（防卸载窗口内换掉目录的竞态；卸载前不能临时取——那时取到的是盘上文件系统自己的根，与卸载后取到的底层目录恒不相等）；审计含 `uid=`（守护按 SO_PEERCRED 重算，root 伪造不了他人身份）。
6. **拒绝自动挂载的清单**见 §3.4 表（LUKS/RAID/LVM/swap/整盘系统盘/不可移动设备/已挂到系统位置的设备）。
7. 挂载点属主：`/media/<name>` 目录 root:root 0755，访问控制交给 mount 选项（vfat uid 映射；ext 随盘权限）；辅助程序不 `chown -R`（防越权改盘上属主）。

---

## 5. 测试方案与验收

### 5.1 单元测试（不真挂载）

- 新目录 `user/services/automount/tests/`，风格照 `tests/desktop/native/test_file_browser.c`（OK 宏 + 临时目录）。
- 把 `mount(2)/umount2/mkdir/lstat/stat/flock` 收进结构体函数指针 `struct am_syscalls`，生产默认=libc，测试注入记录器（先例：`as_hotplug` TEST ONLY hooks）。
- 覆盖用例（纯函数 + 打桩）：
  - label 净化：中文卷标、控制字符、`../`、超长、全空格、非法 UTF-8 → 期望名；
  - 冲突后缀与 UUID 兜底；
  - fstype→选项表：vfat/ext4/iso9660 正确；exfat/ntfs → 拒绝码；LUKS/swap/RAID → 跳过码；
  - 设备校验链：伪造 devname（含 `..`、绝对路径、不存在）→ 拒；
  - mountinfo 解析去重（fixture 字符串）；
  - eject 权限：uid 不匹配 → 拒；`mount` 子命令非 root → 拒；
  - 注册表 `.rec` 读写与清理。
- 接入 `tests/Makefile` / 顶层 `make test` 汇总。12-12 按事实补记：前半已做——`make -C tests automount`（单测普通构建 3491 检查/0 失败，ASAN+UBSAN 再一轮 3491/0，出厂件 `--selftest` 63 项，接线静态核对 113 过/0 败/0 跳过）与 `console` 目标末行的 `test_media_list.py`（4 项过）；后半未达——顶层 `make test` 的聚合清单是硬编码的，跑不到本批登记的三个测试（见 §8 第 3 条）。

### 5.2 文件窗口单测

状态（12-12）：本节计划的 `file_browser_device_list` 用例未随本批入库（P2 未做，见报告 C2）；本批入库的桌面侧用例是弹出文案——`file_eject_result_text` 的 16 码逐一断言 + 未知码/空串/NULL 兜底「弹出失败。」、中英对拍、英文面无汉字（`tests/desktop/native/test_file_browser.c`，随文件窗口套件跑）。

- `tests/desktop/native/test_file_browser.c` 加 `file_browser_device_list` 用例：临时目录造 `/media/a`、`/media/b` + fixture mountinfo（挂载提供器同样做成可注入），断言列表、去重、只认 `/media` 一层。

### 5.3 候选机/VM 真机验收（全部只读宿主，guest 内操作）

状态（12-12）：已按本节跑完并通过——A 轮（装机后固定席位，loop 通道：挂载/弹出/忙路径、拒绝面与权限对账、陈旧记录收口、真链路首现、真删设备）174 过/0 败/1 跳过；B1 轮（重启后未登录：不挂、等席位的 journal 与审计）8 过/0 败；B2 轮（登录后真设备，移除链两条合法路径各一趟）34 过/0 败/1 跳过。脚本 `vm-accept.sh A|B1|B2`。**出厂链重装轮未做**（候选机重装到入库提交后整包重跑，见 §8 第 6 条）。

1. **loop 通道（免插盘）**：guest 内 `dd` 100M 文件 → `losetup -fP` → conf `allow_extra = loop0` → 手动触发 `udevadm trigger --action=add /sys/class/block/loop0`（或直接 root 跑辅助）→ `findmnt /media/<label>` 断言挂载与选项（必须含 `nosuid,nodev,noexec`）；`umount` 经 `aik-automount eject <label>`（以 admin 身份）→ 断言目录已删、审计行落地。
2. **真热插拔通道**：VM 配置 USB 控制器 + 虚拟 U 盘（或宿主直通 U 盘）→ 插入 → ≤2s 侧栏出现设备 → 浏览/复制文件 → 弹出按钮 → EBUSY（先在盘上开文件）→ 关文件再弹出 → 安全拔出。全程 guest 内，不触宿主磁盘。
3. **光盘**：VM 光驱挂 ISO（iso9660）→ 只读挂载断言。
4. **拒绝面抽测**：LUKS 测试镜像（`cryptsetup` 若无则用伪造 `ID_FS_TYPE` 触发器打桩说明）、不可移动第二虚拟盘（VMware sdb RM=0，正好验证拒绝）、未知格式盘。
5. **拔盘不弹**：挂载后直接移除虚拟盘 → 下个事件清理注册表、挂载点消失、无残留。
6. **出厂合规**：`factory_manifest.py --audit`、`third_party_lock.py --check`（零新增第三方）、ISO 打版通过。

### 5.4 验收标准（可勾选）

- [x] 插入 vfat U 盘 ≤2s 出现在文件窗口，admin 可读写，`findmnt` 选项齐备（12-12：A 轮过；窗口面为 P1 形态——挂载点落在 `/media/<label>`、「设备」入口 ≤2s 可见可进；侧栏逐设备行是 P2，未做，见 §3.6 与报告 C2）
- [x] 弹出成功/忙时人话正确；拔盘自动清理（12-12：B1/B2 轮过；人话=桌面按结果码取的文案，见 §3.6；拔盘清理链见 §3.3 移除链）
- [x] LUKS/NTFS/exFAT/不可移动盘均拒挂且有审计行（12-12：A 轮拒绝面抽测过；代码侧四条拒绝分支各落一行审计 deny——`E_ENCRYPTED`/`E_UNSUPPORTED`/`E_NOT_REMOVABLE`/`E_MOUNTED_ELSEWHERE`）
- [x] 单测全绿（12-12：automount 目标普通+消毒剂各 3491 检查/0 失败、接线核对 113 过/0 败、`test_media_list.py` 4 项、桌面弹出文案用例随文件窗口套件）——「`make test` 汇总通过」**未达**（聚合入口跑不到本批三个测试，见 §8 第 3 条）；「ISO 打版过 ENG-14 审计」**未验**（本批记录里没有 ISO 打版读数）
- [x] 零新增第三方件；内核零改动；`aistreamd` 与其红线零改动（12-12：本批 24 件纯 libc、无新依赖，辅助程序静态链接只并 `audit_line.c`；24 件里没有内核与 event-stream 路径；`third_party_lock --check` 的单独读数本批记录未留，依赖面以「零新依赖」为据）

---

## 6. 工作量与分步

| 步骤 | 内容 | 估时 | 状态（12-12 按入库代码更正） |
|---|---|---|---|
| P1 辅助+规则 | `aik-automount.c`（mount/unmount 清理/注册表/conf/审计）、Makefile、udev 规则、单元、tmpfiles、manifest/refresh 接线 | 2.5–3d | **已入库**（提交 `0f0b487`；watch/clean 两动词为三版新增，超出本行原估内容） |
| P1.5 单测 | syscalls 打桩 + 全用例 | 1d | **已入库**（普通+ASAN/UBSAN 各 3491 检查/0 失败；wiring 113 过/0 败；`--selftest` 63 项） |
| P2 侧栏 | `file_browser_device_list` + sidebar 行 + 点击进盘 | 1.5–2d | **未做**（见报告 C2） |
| P3 弹出 | eject 子命令（setuid 加固）+ TOOL_EJECT + 对话框文案 | 1–1.5d | **做了一半**：eject 子命令、结果码、语言表、`file_eject_result_text` 及其单测已入库；TOOL_EJECT 与 spawn 调用面未做（见报告 C1） |
| P4 收尾 | VM 验收脚本、conf 文档、SECURITY 段、发布对账（MANIFEST.sha256 等） | 0.5–1d | **大半已做**：验收脚本 v3-1、conf 逐键注释、清单/refresh 接线与 README 均入库；安全文档以源码头注的加固清单充任（未见独立 SECURITY 文件）；两个语言生成物不进清单（裁决见集成评审记录），`MANIFEST.sha256` 按发布流程另行 |
| 合计 | | **6.5–8.5 人日** | 已入库部分见提交 `0f0b487`（2026-12-12）；未做部分与后续见 §8 |

依赖注意：P1 的 ELF 要在构建机出（候选机无工具链）；静态 glibc 需构建机 `libc6-dev`（build-essential 标配，打版机已具备，无需确认即可写进 Makefile 说明）。

---

## 7. 需要项目负责人拍板的点

1. **自动挂载默认开吗？** 推荐：开（`enabled=1` 出厂默认）——这是本特性的意义所在；风险面已由白名单 fs + nosuid/nodev/noexec + 拒绝清单压住。备选：出厂关、conf 打开。（12-12：已按推荐拍板——conf 第 8 行 `enabled = 1`。）
2. **noexec 默认值。** 推荐 1（可执行文件不落地执行）。代价：用户没法直接跑 U 盘上的程序（本机零接触设备场景下几乎无影响）。（12-12：已按推荐拍板——conf 第 9 行；conf 关得掉，安全三件关不掉。）
3. **「弹出」入口要不要这轮做？** 推荐做（P3），且接受**一个 setuid-root C 辅助**；若组织上不接受 setuid，改 root 守护 + datagram socket（照 `aik-auditd` 模式），加约 1 人日。也可以先 P2 止步（只读浏览，靠拔盘清理）。（12-12：已按推荐拍板并落实一半——setuid 4750 root:aik-gate 的辅助与 eject 已入库；窗口按钮未入库，见报告 C1。）
4. **exFAT/NTFS 支持立项与否。** 本轮明确不做（内核冻结、无用户态 FUSE 件）；引入 `exfat-fuse`/`ntfs-3g` 需走 third_party 锁与供给链审计，建议另立小项，先给人话提示。（12-12：已按推荐拍板——`E_UNSUPPORTED`，journal 人话「此设备使用 X 格式，本系统暂不支持」。）
5. **只读挂载为默认？** 推荐 0（可写）——文件窗口「设备」要能拷文件才有用；`ro=1` 留作高安全模式开关。光驱（iso9660）恒只读。（12-12：已按推荐拍板——conf 第 10 行；光驱恒只读在代码里硬编码，conf 关不掉。）
6. （小项）**挂载点根**：沿用 `/media/<label>` 单层（现状 `/media` root:root 0755），不做 `/media/<user>/` 多席位分层——单席位机现状下属过度设计，多席位需求出现再改。（12-12：已按推荐拍板——辅助程序与 `aikctl media list` 都只认 `/media` 一层。）

---

## 8. 已知边界与后续（12-12 登记）

以下按验收负责人的裁决与独立评审照录，都是**已知且已立项/已裁决**的边界，不是新发现；出处见括号。

1. **弹出成功之后光驱的门锁没有放开**：产品的 eject 只做校验、同步、严格卸载、收口与审计，不发任何设备命令；真机上卸载后没人持有时光盘会自己解锁，但光驱没有任何「可以取盘了」的动作，文案「可拔出设备」对盘式光驱也不贴切。已立单修（`workorder-x1r2-tail.md` A 节；工作区设计稿区，不进 git）：对光盘类设备（以 sysfs 型别为准）以 `O_NONBLOCK` 打开发 `CDROM_LOCKDOOR` 置 0——「允许取出介质」，**不吐盘**；解锁失败不回滚、不进审计码表。
2. **关机时盘还挂着，挂载点目录会留在盘上**：注册表在 `/run`（重启即空），目录在系统盘上；关机时 clean 按约「设备还在、挂载还在：不动」，systemd 卸载后没人删目录，开机收口又以注册记录为门票——残留永远没人清，**同名盘的名字逐轮 `-(2)`、`-(3)` 加后缀往上漂**。已立单修（同上工单 B 节）：挂载点目录里放空标记文件 `.aik-mount`，watch 启动时扫一遍 `/media`，六条全中（带标记、空、root 属主、不在挂载表、无注册记录、名字合规）才删；**第三版留下的、不带标记的残留目录不迁就**（裁决：不写一次性迁移逻辑，留给人工清理，候选机重装时自然清掉）。
3. **顶层 `make test` 的聚合入口跑不到本批登记的三个测试**：聚合清单（`tests/ai-runtime/suite/run_all.sh`）是硬编码的，不读 `tests/catalog.tsv`；三个测试经类目入口进入——`make -C tests automount`（单测两轮 + 接线核对）与 `make -C tests console`（末行 `test_media_list.py`）。裁决：不是本批缺陷（头上既有登记同样如此），**口径统一交治理侧**（评审 F4）。
4. **顶层 `Makefile` world 收尾的产物核对只判可执行位**：`[ -x ]` 过就算在位，0 字节的产物也能过（评审实证：被中断编译留下的 0 字节 `aik-automount` 照样逐件 OK）。已裁**另立小单**：核对加「非空且是 ELF」下限；核对循环是既有代码，本批只加了一个条目（评审 F7）。
5. **轮询方式决定了单元的 `PrivateNetwork=true`**：watch 只轮 sysfs 与 `/run/udev/data`（udev 数据库文件），不是 libudev 的监听——内核 uevent 按网络名字空间投递，私有网络里收不到监听套接字，所以这个选项现在不碍事；**哪天把 watch 改成监听，要一起把这个选项去掉**（单元文件注释里写了）。
6. **出厂链重装轮未做**：上机验收的是第三版的 7 个产品文件包（与入库字节相同）；出厂链（清单 + `refresh.py`）装出来的是不是同一回事，要等候选机重装到入库提交 `0f0b487` 后把 A、B1、B2 三轮整包重跑（裁决记录第四节）。
7. **GUI 弹出入口与侧栏逐设备行未入库**（P2 整步、P3 的窗口面）：辅助程序、结果码契约、语言表与文案函数已入库；按钮与调用面是后续批次（证据行号见报告 C1/C2）。

---

## 附：关键证据指针

- 本稿与入库代码的逐节对照、「代码没做设计稿写的」清单：证据包 x1r2@b0af70e0d79d 内 design-docs/report.md；入库提交 `0f0b487`（24 个文件）
- 热插拔建议流水线与 C7 红线：`user/services/event-stream/as_hotplug.h`（头注释）、`as_streams.c:978`（uevent 订阅）、`aikernel-streams.service`
- 「设备」现状：`user/desktop/native/file_browser.c:745`（`FILE_PLACE_DEVICES`）、`file_browser.h`（`file_place_info`）、`files_ui.c:1424`（`sidebar_draw`）、`shell.c:2079`（2s 采样重绘）
- 组装链：`packaging/factory/factory_manifest.py`（ENTRIES/MANAGED_DIRS）、`packaging/factory/refresh.py`（install_file 先例 166-186 行）、`packaging/iso/build.sh`（ENG-14 审计门）、`build/factory_service_wants.py`
- 审计复用件：`user/shared/audit/audit_line.c/.h`（纯 libc、静态友好、SO_PEERCRED 身份守护重算）
- 候选机（只读实测）：udev 249 active、规则目录空；fs 面 vfat/iso9660/ext*、无 exfat/ntfs/udf/f2fs；无 gcc；`admin`(1000) 席位在跑；loop0-7/sr0 在位；`/media`、`/mnt` root:root 0755 空
