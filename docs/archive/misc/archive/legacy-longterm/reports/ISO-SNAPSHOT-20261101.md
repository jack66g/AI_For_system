# ISO 快照报告 — 内核 #62 + 230 工具（重构前回退保险）

- 日期：2026-11-01
- 执行：ISO 保险子智能体（L1 = ⟨ADDR-1⟩，TCG qemu 冒烟）
- 结论：**已打出一份可启动、可装机的 ISO**；CD/GRUB 启动、装机全流程（分区→格式化→解压→内核→fstab→GRUB 双装）、已装系统首次开机（systemd）均实测通过。rootfs 内 `ai` 为 230 工具版本，`/sys/kernel/security/lsm` = `capability,ai,bpf`。

---

## 1. 产物

| 项 | 值 |
|---|---|
| ISO | `~/AIKernel-0.1.0-alpha.14.0-w82-20261101-x86_64.iso` |
| 字节数 | **749,965,312**（366,194 sectors） |
| md5 | **5d34670ee79e766bd37eb8c1fc754bc4** |
| 内核 | 6.18.39 **#62** `a667e9160b23036a859ebc8a70aae62b`，19,497,984 B |
| 用户态源码 | `~/aikernel-repo-alpha11` `main` = `0e9140c965b956cc5112a22e17287e75880b39f2`（构建后 `git status` 仍为 0 脏文件） |
| factory tar | `~/w7i-rootfs-factory.tar`，704,942,080 B，md5 `3e38e76e2706b711566a1ff858748b7b` |
| initrd | `~/w6i-initrd.img` = 与 alpha.14 ISO 内同一文件，13,487,276 B，md5 `6040361650abff1d56a4f5e6afc1e9ab`（0 个 `.ko`，模块无关） |
| grub.cfg | 与 alpha.14 ISO 内逐字节相同，md5 `f7c278ea6dda847437fb59918ecec6fa`，两条菜单均 `lsm=ai,bpf` |
| 构建日志/证据 | `~/aikernel-longterm/evidence/w82-iso-snapshot/`（含 4 份串口原始日志 + 5 个构建/冒烟脚本） |

参考 ISO（未改动）：`~/AIKernel-0.1.0-alpha.14.0-x86_64.iso`，753,551,360 B，md5 `0e6c9b298e842e951f8ddf56f4a854e8`（已复核）。

---

## 2. 构建链摸清结果

真实链路（alpha.12 起逐步演进，**不是** `w6i-tools/build-iso.sh` 那条 alpha.6 老链）：

1. `build/w78_factory_refresh.py` / `~/aikernel-longterm/w80_factory_refresh.py`（**root**）
   把 `agent/ai` 下的用户态件 + `tools/*.json` + seed 装进 `~/w7i-rootfs`（出厂 rootfs 权威树），并改 motd/README 版本串。
2. `~/aikernel-longterm/w80-build-iso-alpha14.sh`（**root**）
   对 `~/w7i-rootfs` 做出厂卫生（清 machine-id / ssh host key / var/log / tmp / run / sessions / .onboarded）→ `tar -C ~/w7i-rootfs -cf ~/w7i-rootfs-factory.tar .` → 门禁校验 → 组 ISO 树 → `grub-mkrescue`。
3. ISO 组成极简：`/boot/bzImage` + `/boot/initrd.img` + `/rootfs-factory.tar` + `/boot/grub/grub.cfg`，grub-mkrescue 自动加 `efi.img`（BIOS+UEFI 双引导）。
4. initrd 里跑的是安装器 `w6i-tools/init`（busybox PID1，8 步：扫描盘→y/N→sfdisk→mkfs→解 tar→swap→内核/token→fstab→GRUB 双装→完成）。
5. 必须 root 的只有：写 `~/w7i-rootfs`（root 所有）、现打 tar、`grub-mkrescue`（loop 挂载）。硬编码路径：`~/linux-6.18.39/...`、`~/w7i-rootfs`、`~/w6i-isodir`、`~/w6i-initrd.img`、`~/w6i-tools/grub-iso.cfg`。
6. 注意：`w6i-tools/export-rootfs.sh` 会从 `/mnt/aik-ro` 重新 rsync，会**冲掉** W78/W80 用户态 —— w80 脚本已明确绕开它，本次同样绕开。

本次**没有改 main**：refresh/构建/冒烟脚本全部放在临时目录 `~/iso-snapshot-w82/`（副本已归档到 evidence）。

---

## 3. 用户态重建（main@0e9140c）

`cd ~/aikernel-repo-alpha11/agent/ai && make clean && make all`（Makefile 自身 `.NOTPARALLEL`，`flock ~/aik-build.lock`，无编译错误，只有 glibc 静态链接 getaddrinfo 告警）：

| 产物 | 构建态 md5 / 体积 | 出厂（strip -s 后）md5 / 体积 |
|---|---|---|
| aikernel-shell（= ai） | `14eec3aa72f4cfd286bd0873a225404c` / 7,526,344 B | **`eb9c58be56a8c9bf7f113baf22fe86d8` / 3,235,648 B** |
| aik-sandbox | `05e609981b3c9a63945a58f9d7c8499e` / 1,110,800 B | **`76a806451f4a8c47c224be93ae654549` / 1,020,648 B** |
| aikernel-api | `e007a7d9d9e8cd9e81ec977d92bd9056` / 47,461 B（Python，未变，无需编译） | 同左 |

**为什么 strip**：`build-rootfs.sh`（W4A）明文要求“二进制必须 strip 再进镜像”，记录过未 strip 的 ELF 布局在 AIKernel 内核上启动即 SIGSEGV。alpha.14 出厂件实际没 strip（`e48c198d`，5,191,616 B，带 debug_info）。本次按文档口径 `strip -s`，并在**已装系统内核 #62 上实跑通过**（见 §5.3），布局风险已实测排除。

rootfs 内实测（chroot + 已装系统双处）：

```
$ /usr/local/bin/ai --version
ai (AIKernel Shell) 0.1.0-alpha.14.0
内核: Linux 6.18.39

$ printf '/tools\n/exit\n' | ai -N -C | tail -3
  230  compat_verify                unknown       W1    跑行为契约（D1，必须已 apply）...
命中 230 / 注册表共 230 件
```

> 说明：`ai` 默认读 `/usr/local/share/aikernel/tools.json`（不是编译进去的）。在 L1 宿主上直接跑会读到宿主旧 79 工具版；出厂 rootfs 里该文件已刷成 230 工具版，实测命中 230。

---

## 4. factory refresh 与 ISO 门禁

`~/iso-snapshot-w82/w82_factory_refresh.py`（root）写入并逐项校验：

- 二进制：aikernel-shell、ai、aik-sandbox、aikernel-api（4 件）
- 注册表：`/usr/local/share/aikernel/tools.json`、`/etc/aikernel/tools.json`、`/opt/w7s/tools.json`（三处 md5 必须一致 = `84bc55f0ad9dd168a979ac34acfafd2b`）、`tools.openai.json`、`tools-sandbox.json`、`tool_catalog.txt`
- seed：`sme-seed.jsonl`（share + etc 两处）247 行，逐行 JSON 校验
- 新增追溯文件：`/etc/aikernel/ISO-SNAPSHOT-W82.txt`（记录内核/源码/工具数/md5）
- 不动：`model-catalog.json`、16 个 factory `.ko` 与 `modules.dep`（refresh 前后 md5 全等断言）、aik-upgrade、desktop/tls-gateway 资产
- motd / README.md **保持 `0.1.0-alpha.14.0`**（故意不篡改版本串，避免任何解析方失配；本快照身份由文件名 + ISO-SNAPSHOT-W82.txt 承担）

refresh 结果：`REGISTRY_OK tools=230 domains=9 channels=26 seed=247` / `TOOLS_CONSISTENT` / `MODULES_OK ko=16` / `FEATURE_OK` / `FACTORY_REFRESH_OK`。

ISO 构建门禁（`iso-build.log`）全部通过：内核 md5+字节数+`#62 SMP PREEMPT_DYNAMIC`、grub cfg 两条 `lsm=ai,bpf`、initrd md5、tar 内 desktop/tls unit/modules.dep/16 ko/motd/stamp/tools 230 三处一致/无 ollama blob/model-catalog/shell+sandbox+api md5/seed 247 → `TAR_GATES_OK` → `grub-mkrescue` → `ISO_BUILT`。

---

## 5. qemu 冒烟（全部 TCG，无 KVM；2 vCPU / 2 GB）

### 5.1 CD + GRUB 启动（ISO 原样从光盘引导）

命令：`qemu-system-x86_64 -accel tcg -m 2048 -smp 2 -display none -vga none -nic none -no-reboot -serial unix:... -cdrom <ISO> -boot d`

原始串口片段（`evidence/w82-iso-snapshot/cd-boot.log`）：

```
[    0.000000] Command line: BOOT_IMAGE=/boot/bzImage console=ttyS0 cole=tty0 vga=791 lsm=ai,bpf
[    0.000000] Linux version 6.18.39 (jack66g@⟨VM-1⟩) ... #62 SMP PREEMPT_DYNAMIC Sun Nov  1 15:36:36 CST 2026
[    0.205493] LSM: initializing lsm=capability,ai,bpf
[    0.207579] AIKernel: AI LSM (name=ai id=114) registered, 256 model slots, 64 rule slots, ws_label=on
[    0.209844] LSM support for eBPF active
...
[   26.380174] Run /init as init process
```

脚本判定：`CD_GRUB_CFG_OK=1` `CD_KERNEL_62=1` `CD_ACTIVE_LSMS=capability,ai,bpf` `CD_HAS_AI=1 CD_HAS_BPF=1`。
内核自带 KUnit 同时全绿：`ai_decision 9/9`、`ai_causal 2/2`、`ai_netlink 3/3`。

> 已知行为（alpha.14 相同，非本次引入）：默认 GRUB 项 `console=ttyS0 console=tty0` 使**用户态** `/dev/console` 落在 tty0，串口只看得到内核日志、看不到安装器横幅与交互；第二项 `(serial console)`（`console=tty0 console=ttyS0`）才是串口可交互入口。本 ISO 两条菜单都在。

### 5.2 装机（写入 12 GiB qcow2，全流程）

为拿到串口交互，用 ISO 内同一 bzImage/initrd 直启并显式 `console=tty0 console=ttyS0`（CD/GRUB 路径已由 5.1 单独证明），光盘仍挂本 ISO 作为安装介质。原始片段（`install.log`）：

```
  - /media/boot/bzImage        OK (19497984 bytes)
  - /media/rootfs-factory.tar  OK (704942080 bytes)
目标盘   : /dev/vda (VirtIO Block Device, 12 GiB)
确认安装到 /dev/vda? [y/N] y

[1/8] 分区 sfdisk /dev/vda (MBR: p1=ESP 512MiB type-ef bootable, p2=Linux 其余)...
[2/8] 格式化 ESP /dev/vda1 (mkfs.vfat -F32, label=AIK-EFI)...
      格式化 ext4 /dev/vda2 (label=aikernel-root)...
[3/8] 解压出厂 rootfs (约2GB, TCG下需数分钟, 请耐心等待)...
      解压完成: 16388 文件
[4/8] 创建 2G swapfile...
[5/8] 安装内核 -> /boot/vmlinuz-aikernel...
      生成 /etc/aikernel/api-token (远程AI接口鉴权)...
[6/8] 写 /etc/fstab (root UUID=423c17ec-..., ESP UUID=2D51-B556, cmdline PARTUUID=0302b203-02)...
[7/8] 安装 GRUB...
      [BIOS] grub-install --target=i386-pc -> /dev/vda MBR...
      [BIOS] OK
      [UEFI] grub-install --target=x86_64-efi -> ESP...
      [UEFI] OK
      [UEFI] 放置 fallback \EFI\BOOT\BOOTX64.EFI...
   AIKernel 安装完成!
   引导  : BIOS(MBR)=OK  UEFI(ESP)=OK
[  122.495148] reboot: Restarting system
```

`STEPS_SEEN=[1/8]..[7/8]`、`INSTALL_COMPLETE=1`、`INSTALL_FAILED=0`。
（现版安装器共 8 步，脚本里只打印 `[1/8]`–`[7/8]`，第 8 步即完成横幅；任务描述里的“6/6”是旧口径。）

### 5.3 已装系统内核态实测（init=/bin/sh，root=/dev/vda2）

`installed-boot.log` / `disk-boot.out`：

```
===PROC_VERSION===
Linux version 6.18.39 ... #62 SMP PREEMPT_DYNAMIC Sun Nov  1 15:36:36 CST 2026
===LSM_FILE===
capability,ai,bpf
===AI_VERSION===
ai (AIKernel Shell) 0.1.0-alpha.14.0
内核: Linux 6.18.39
===TOOLS===
命中 230 / 注册表共 230 件
===MD5===
eb9c58be56a8c9bf7f113baf22fe86d8  /usr/local/bin/aikernel-shell
76a806451f4a8c47c224be93ae654549  /usr/local/bin/aik-sandbox
84bc55f0ad9dd168a97934acfafd2b  /usr/local/share/aikernel/tools.json
===COUNT===
"tool_count": 230
```

→ **`/sys/kernel/security/lsm` 文件里确实含 `ai`**（securityfs 实挂后读取，不是只看 dmesg）。

### 5.4 已装系统正常开机（systemd，顺带验 16 个 factory .ko 与 #62 的兼容）

```
[    9.558892] softdog: initialized. soft_noboot=0 soft_margin=60 sec ...
[  OK  ] Reached target Login Prompts.
AIKernel 0.1.0-alpha.14.0 —— AI 即系统。...
  AIKernel 就绪（root / 特权模式）
内核: Linux 6.18.39
AI 运行时启动中...
内核 AI 接口        : 就绪
=== AIKernel 初始化引导 (onboarding) ===
界面语言 Interface language: 1=中文 2=English [1]:
```

→ 能正常进 multi-user、softdog 模块加载成功（#61 编的 .ko 在 #62 上 vermagic 一致、无符号/校验错误）、aikernel-shell 在 tty1 自动接管并进首次初始化引导（`.onboarded` 已按出厂卫生清除）。

---

## 6. 与 alpha.14.0 参考 ISO 的差异清单

| 项 | alpha.14.0（参考） | 本次 w82 快照 |
|---|---|---|
| 内核 | 6.18.39 **#61** `e4f6dbeac8eeb006abcb17c0871cf9e8`，19,489,792 B | 6.18.39 **#62** `a667e9160b23036a859ebc8a70aae62b`，19,497,984 B |
| aikernel-shell / ai | `e48c198d…`，5,191,616 B，**未 strip** | `eb9c58be…`，3,235,648 B，**strip -s** |
| aik-sandbox | `d03eced5…`，1,110,720 B | `76a80645…`，1,020,648 B（strip -s） |
| aikernel-api | `e007a7d9…` 47,461 B | 不变 |
| tools.json（三处一致） | `4c58837f…`，**197 工具 / 19 通道** | `84bc55f0…`，**230 工具 / 26 通道** |
| tool_catalog.txt | `aef31ebe…` | `2ecd20f7…` |
| tools.openai.json | `46bf6dd8…` | `592e9791…` |
| tools-sandbox.json | `71a63f47…` | `6dadf278…` |
| sme-seed.jsonl | `89660071…`，214 行 | `3d5457c5…`，**247 行** |
| model-catalog.json | `07fd7274…` | 不变 |
| factory tar | 708,536,320 B | 704,942,080 B（二进制 strip 后变小） |
| ISO | 753,551,360 B / `0e6c9b29…` | 749,965,312 B / `5d34670e…` |
| initrd / grub.cfg | `60403616…` / `f7c278ea…` | **完全一致（未重建）** |
| 新增文件 | — | `/etc/aikernel/ISO-SNAPSHOT-W82.txt` |
| 工具净增 | — | **+33，-0** |

新增 33 个工具（按域）：
`app_ctl_call/probe/task`（3）、`app_policy_apply/generate`（2）、`app_profile_static/dynamic/diff`（3）、`compat_probe/generate/apply/verify`（4）、`dev_list/identify/bind/restore/adapt/task`（6）、`net_chain_watch/rules`（2）、`net_hit_watch/policy`（2）、`nft_intent_compile/confirm/apply` + `nft_ruleset_summarize`（4）、`range_status/enable/disable/scan/inject`（5）、`workspace_net_status/allow`（2）。

---

## 7. 没做到 / 风险与注意事项

1. **没有 Live 模式**：本 ISO 是纯安装器（initrd 直接进安装流程），不存在“Live 桌面/救援 shell”。任务里的“Live 启动”按“CD 启动 + 内核/LSM 可见”执行：CD/GRUB 启动看到 `#62` 与 `LSM: initializing lsm=capability,ai,bpf`；`/sys/kernel/security/lsm` 的**文件内容**是在已装系统里实读的（5.3），没有在 CD 环境里读（安装器无 shell 出口）。
2. **UEFI 引导未实测**：装机时 `grub-install --target=x86_64-efi` 成功、ESP fallback 已放，但 qemu 只跑了 BIOS 引导（`-boot d` / MBR）。ISO 内 `efi.img` 存在（grub-mkrescue 双引导结构在）。
3. **已装盘没有走“MBR/ESP 真实链”开机**：5.3/5.4 都用 `-kernel` 直启已装根分区（5.3 用 `init=/bin/sh`，5.4 用 systemd）。grub-install 报 OK 但未做“拔掉光盘、从硬盘 MBR 冷启动”的完整链验证。
4. **服务面未验**：aikernel-api / memory(SME) / ollama / desktop / tls-gateway / nftables / backup 等 systemd 单元只确认到开机进 multi-user 与 AI 控制台起来，没有逐服务探活（无网络：qemu `-nic none`）。
5. **版本串仍写 `0.1.0-alpha.14.0`**：motd / README / `ai --version` 都不带 `-w82-20261101`，只有 ISO 文件名与 `/etc/aikernel/ISO-SNAPSHOT-W82.txt` 标记本快照。若下游有“版本串必须等于文件名”的假设，需要另行处理。
6. **构建脚本未回收到仓库**：`w82-build-iso.sh` / `w82_factory_refresh.py` 只在 `~/iso-snapshot-w82/` 与 evidence 目录，`main` 保持 `0e9140c` 干净（遵守“不改 main”）。要长期化需另开分支收编。
7. **alpha.14 构建脚本有陈旧门禁值**：`w80-build-iso-alpha14.sh` 里 initrd 期望 md5 写的是 `212e68d6`，而 alpha.14 ISO 实际带的是 `60403616`（已从 ISO 内提取复核）。本次脚本按实际值写死，避免误判。
8. **TCG 时延**：无 KVM，装机全程约 2 分钟 guest 时间/约 2 分钟墙钟（解压 16,388 文件），上真机会快很多；本次未做长稳/soak。

---

## 8. 复现命令（root 权限仅 refresh + 打 ISO 需要）

```bash
# 1) 重建用户态（普通用户）
cd ~/aikernel-repo-alpha11/agent/ai && flock ~/aik-build.lock bash -c 'make clean && make all'
mkdir -p ~/iso-snapshot-w82/bin
cp aikernel-shell aik-sandbox api/aikernel-api ~/iso-snapshot-w82/bin/
strip -s ~/iso-snapshot-w82/bin/aikernel-shell ~/iso-snapshot-w82/bin/aik-sandbox

# 2) factory refresh（root）
sudo -n python3 ~/iso-snapshot-w82/w82_factory_refresh.py

# 3) 打 ISO（root）
sudo -n bash ~/iso-snapshot-w82/w82-build-iso.sh

# 4) 冒烟
python3 -u ~/iso-snapshot-w82/w82_cd_boot.py     # CD/GRUB + LSM
python3 -u ~/iso-snapshot-w82/w82_install.py     # 装机到 qcow2
python3 -u ~/iso-snapshot-w82/w82_disk_boot.py   # 已装系统 ai/LSM/工具数
```
