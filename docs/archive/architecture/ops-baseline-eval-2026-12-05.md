> 归档说明（2026-12-13，R07-1 / 合并对照表 ops-baseline-eval 行 / §20 总则 3）：本件是 CON-04 的带日期评估备忘（2026-12-05），自 `docs/architecture/console/` 归档进仓（落点 docs/archive/architecture/）。进仓前按 G4/R07-1 清理：两台真机的机号改泛称、宿主日账的行号钉去掉（机械替换，逐行 diff 留证于交付目录 `diff-ops-baseline-eval.txt`）；仓内能力基线文档的行号补提交号锚。五项未实施建议各留一行进主任务书待决事项表（摘文在交付目录 `handoff-I/`，落笔归瘦身单）。归档件随归档索引登记（单 F）。本件在架构入口页 [docs/architecture/README.md](../../architecture/README.md) 留有一行。

# CON-04 运维基本盘评估备忘（2026-12-05）

> 基线提交 `6acb03f`。本轮只做只读评估，未改 `user/**`、`factory/**`、
> `packaging/**`、内核配置、镜像或出厂树。体积数字取自 L1 主机 Jammy 的
> `apt-cache show` 元数据，不是出厂镜像内的实测增量；凡未在目标镜像实测的
> 增量均标【推断】。
>
> 范围：本备忘覆盖任务提示点名的五项（parted/LVM、kdump、SSH 密钥轮换、
> 用户 cron、unit drop-in）。只读救援项（R-1 已于 12-03 演练）与文档阅读器
> 另见任务书/日账，不在本轮重复。

## 结论（可直接进阶段验收记录）

| 项 | 本轮结论 | 落地状态 |
|---|---|---|
| parted / LVM | 建议**均不随车**。分区/救援读面保留 busybox `fdisk`；LVM 只保留 `lsblk -J`/sysfs 只读，不提供 `pvs/vgs/lvs` 写面。 | 未改配方/镜像，待批准后另开工单 |
| kdump | 建议**默认不随车**。内核已备 `KEXEC`/`CRASH_DUMP`/`PROC_VMCORE`，但缺 `kexec-tools`/`kdump-tools`/`makedumpfile`、缺 `crashkernel=`，且 `CONFIG_KEXEC_FILE` 未开；隔离台架步骤见下，未跑。 | 评估结论，未实施 |
| SSH 密钥轮换 | 现状只有 host key 自动生成与构建期可选 root 公钥注入；无轮换/清点工具。最小手工方案见下，未实施。 | 方案，未实施 |
| 用户 cron 声明面 | 实际是 **root-only**：spool 目录由 unit 以默认 0755 创建，`crontab` 是 0755 的 busybox 链接，普通用户不可写；AI 沙箱的 `/var`、`/etc/passwd` 等不可达。建议维持“不支持用户 cron”，AI 用 transient timer，长期任务走受控 unit/drop-in。 | 建议，未改 |
| unit drop-in 结构化写 | 未落地。只有六个固定路径的 `config_write_*`；`systemctl` 白名单无 `edit`/`set-property`；`schedule_create` 只建 transient timer。G-011 保留。 | 缺口，未改 |

---

## 1. parted / LVM

**现状**

- 出厂基座锁 `build/distro-base.artifacts.tsv` 共 154 个包，没有 `parted`、
  `libparted2`、`lvm2`、`dmsetup`、`kexec-tools`、`kdump-tools` 或
  `makedumpfile`。唯一的 device-mapper 组件是 `libdevmapper1.02.1`
  （`:52`），它是库，不提供 LVM 管理命令。
- 出厂 `/usr/local/bin` 只有 busybox 的 `fdisk` 链接；
  `build/third_party.lock.json:251` 与 `factory/README.md:42-43` 明确写的是
  `crond`/`crontab`/`fdisk` 三条 applet 链接，parted/LVM 仍是“评估在案 P3”。
- 读取面：`lsblk -J` 可看 dm 映射；能力基线 G-018 记录 `pvs/vgs/lvs` 在
  L1/VM 均缺二进制，`storage.lvm` 在缺工具时应报 unavailable
  （`docs/architecture/ai-runtime/occ-capability-baseline.md:76`、`:206`，提交 `8c1b5591` 口径，重生成轮会移行；
  `docs/archive/w75-capability-gaps.md`:37（归档落点按 §20 总则 3））。

**证据**

- `build/distro-base.artifacts.tsv` 共 154 个包（表头另计），无 `parted`、
  `lvm2`、`dmsetup`；`:52` 只有 `libdevmapper1.02.1`。
- `build/third_party.lock.json:251` 与 `factory/README.md:42-43` 只列
  `fdisk` applet；`factory/` 树内无 parted/LVM 文件。
- G-018 的缺失记录见 `docs/architecture/ai-runtime/occ-capability-baseline.md:76`、
  `:206` 与 `docs/archive/w75-capability-gaps.md`:37（归档落点按 §20 总则 3）。
- 体积数字见下表；来源是 L1 主机 `apt-cache show`（Jammy），不是镜像实测。

**体积/依赖（Jammy 元数据；相对出厂基座的增量标【推断】）**

| 包组 | 安装占用 | deb 体积 | 说明 |
|---|---:|---:|---|
| parted + libparted2 + libreadline8 | 167 + 458 + 461 = **1,086 KiB** | 47,480 + 174,456 + 153,210 = **375,146 B** | 基座已有 `libtinfo6`；`libreadline8` 需新增 |
| lvm2 + dmsetup + dmeventd + libdevmapper-event1.02.1 + libaio1 | 4,033 + 274 + 246 + 77 + 37 = **4,667 KiB** | 1,153,956 + 81,690 + 38,154 + 12,692 + 7,176 = **1,293,668 B** | 基座已有 `libedit2`、`lsb-base`、`libblkid1`、`libsystemd0`、`libudev1`；基座 `libdevmapper` 是 ubuntu4，lvm2 ubuntu5 会要求 `dmsetup >= ubuntu5`，存在版本升级链【推断】 |

**使用场景判断**

- 出厂安装是单盘 ext4 根，安装器没有 LVM 步骤；只读救援已有 `fdisk`
  （MBR/GPT 基本查看与分区面 D2 路径），日常分区需求不足以抵消 LVM2 的
  依赖升级、udev 规则和攻击面。
- parted 的独有能力（GPT 对齐、resize、脚本化分区）在救援场景可由
  `fdisk`/安装器覆盖；若将来有明确的分区工单，再把 parted 作为**可选安装件**，
  不进入基座锁。

**建议**

- parted/LVM 均不随车；`fdisk` 保留；LVM 只读经 `lsblk -J`/sysfs，不承诺
  `pvs/vgs/lvs`。若产品需要 LVM 写面，另立 DEC/工单，按“可选安装件 + 明确
  不支持”处理，不直接加进 `distro-base.artifacts.tsv`。

**缺口**

- 未在目标镜像实测增量与依赖解析；未做分区/LVM 场景演练；任务书
  `:524` 的“拍板并落地”只完成建议部分；AIF-03 的 G-018 仍缺结构化 LVM 读面。

---

## 2. kdump 崩溃转储

**现状**

- 内核配置已开：`CONFIG_KEXEC_CORE=y`、`CONFIG_KEXEC=y`、
  `CONFIG_CRASH_DUMP=y`、`CONFIG_PROC_VMCORE=y`、`CONFIG_CRASH_RESERVE=y`、
  `CONFIG_VMCORE_INFO=y`（`kernel/configs/development.config:305-315`、
  `:4913`）。`CONFIG_KEXEC_FILE` 明确未开（`:309`）。
- 注意 `kernel/configs/aikernel_factory.config` 只有 30 行，是
  `CONFIG_AIKERNEL*` 族 profile，不是完整内核配置；不能用它证明 KEXEC。
  开发构建入口按 `README.md:42` 使用 `development.config`。
- 用户态采集链缺失：`build/distro-base.artifacts.tsv` 154 个包中没有
  `kexec-tools`、`kdump-tools`、`makedumpfile`；`build/third_party.lock.json`
  也没有；`factory/` 树内无对应文件。
- 启动参数缺失：`packaging/iso/grub.cfg:8,13,18,23` 的四个 `linux` 行都没有
  `crashkernel=`；仓库内也没有其他生效的 boot 参数文件。
- 12-05 日账已记录候选内核与 L1 编译产物字节相同，并明确“转储启动参数、
  采集工具和隔离故障演练一起评估”（`docs/ledger/daily/2026/2026-12-05.md`，宿主台账，行号随并卷不再钉；R07-1 清宿主行号，2026-12-13）。

**证据**

- 内核项：`kernel/configs/development.config:307-313`、`:4913`；
  `README.md:42` 说明开发构建用该文件。
- 包锁：`build/distro-base.artifacts.tsv` 154 个包与
  `build/third_party.lock.json` 均无 `kexec-tools`/`kdump-tools`/
  `makedumpfile`；`factory/` 树内无对应件。
- 启动参数：`packaging/iso/grub.cfg:8,13,18,23` 四个 `linux` 行均无
  `crashkernel=`；仓库内 `crashkernel` 只命中内核源码/补丁注释。
- 12-05 日账：`docs/ledger/daily/2026/2026-12-05.md`（宿主台账，行号略，R07-1）。

**建议**

- **默认不随车**。kdump 解决的是内核 panic 的取证，不解决用户态楔死/整机
  失去响应；当前恢复路径是控制台看门狗、独立 SSH 监测与整盘备份。kdump 需要
  常驻保留 RAM（128–256 MiB；1–2 GiB 机器上是 6%–25%）、第二内核/initrd、
  vmcore 落盘空间和匹配的调试符号，收益只在“需要知道内核为什么 panic”时出现。
- 若后续明确要求崩溃取证：作为**可选安装件**加入 `kexec-tools`、`kdump-tools`、
  `makedumpfile`，并在安装/启动层加 `crashkernel=256M`（或 `auto`）；不进入
  默认基座锁。`CONFIG_KEXEC_FILE` 只在需要 `kexec_file_load`/Secure Boot
  lockdown 路径时再开；当前 `kexec_load` 路径在未开 Secure Boot 的台架上可用，
  但这是一条未实测的【推断】。

**隔离台架验证步骤（本轮未跑；只允许 scratch QEMU，不碰两台在用真机；R07-1 清机器标识，2026-12-13）**

1. 在 scratch 根树装入 `kexec-tools`/`kdump-tools`/`makedumpfile`；设
   `/etc/default/kdump-tools` 的 `USE_KDUMP=1`、`KDUMP_COREDIR=/var/crash`；
   执行 `kdump-config load`，确认 `/sys/kernel/kexec_crash_loaded` 为 `1`。
2. 以 2 GiB RAM、串口启动 QEMU；`cat /proc/cmdline` 必须含 `crashkernel=`；
   `systemctl status kdump-tools`、`kdump-config show` 记录状态。
3. 触发 `echo c > /proc/sysrq-trigger`；等待自动重启；检查
   `/var/crash/*/vmcore`、`vmcore-dmesg.txt`，用 `makedumpfile -l` 或匹配
   `vmlinux` 的 `crash`/`drgn` 读 panic IP 与栈。
4. 负对照：同一镜像去掉 `crashkernel=` 启动，确认
   `kexec_crash_loaded=0`，触发 panic 后无 vmcore；证明启动参数是硬前提。
5. 记录 RAM 开销、启动时间、vmcore 大小；销毁 scratch 盘。风险：panic 是
   破坏性操作；vmcore 可能很大（用 `-d 31` 压缩并限制目录）；`crashkernel`
   会减少可用内存；kexec 是安全面（`kernel.kexec_load_disabled` 写入 1 后
   只能重启恢复，见 `factory/etc/aikernel/tools.json:85-86`）；无调试符号时
   `crash` 无法解析。

**缺口**

- 无 `crashkernel=`、无采集工具、无 `CONFIG_KEXEC_FILE`、无匹配调试符号/
  `crash` 工具；没有台架实测。任务书 `:524` 的“内核配置补一项即可”不准确：
  至少还缺启动参数与用户态采集链，另有一项可选的 `CONFIG_KEXEC_FILE`。

---

## 3. SSH 密钥轮换

**现状**

- `factory/etc/systemd/system/ssh-keygen.service:9` 只在开机执行
  `ssh-keygen -A`，补齐缺失的 **host key**；`RemainAfterExit=yes`，不涉及
  `authorized_keys`。
- `factory/etc/ssh/sshd_config.d/50-aik-hardening.conf:8-14`：root 仅密钥
  （`PermitRootLogin prohibit-password`），口令与 keyboard-interactive 关闭，
  `MaxAuthTries 4`。
- 构建期可选注入：`AIK_PROVISION_PUBKEY` 指向单个公钥文件时，
  `packaging/factory/refresh.py:416-431` 把它写成 root 的
  `/root/.ssh/authorized_keys`（`.ssh` 0700、文件 0600 root:root）；
  `packaging/iso/build.sh:401-407` 校验它必须是单行公钥。没有多把 key、
  指纹清单、注释或有效期。
- 能力基线 G-013：`authorized_keys`/host key 只能 `cat`/`ls`/`stat`，
  `ssh-keygen` 只能走 shell，无枚举/轮换工具
  （`docs/misc/archive/w75-capability-gaps.md:32`）。

**证据**

- `factory/etc/systemd/system/ssh-keygen.service:9` 只有 `ssh-keygen -A`。
- `factory/etc/ssh/sshd_config.d/50-aik-hardening.conf:8-14`。
- `packaging/factory/refresh.py:416-431`、`packaging/iso/build.sh:401-407`。
- G-013：`docs/misc/archive/w75-capability-gaps.md:32`。

**建议（最小可用方案，手工，未实施）**

- 每台监测机一把独立 ed25519 key，不复用构建期 `PROV_PUBKEY`。轮换时把新公钥
  **追加**到目标 `/root/.ssh/authorized_keys`（绝不覆盖），保留旧行作为回滚；
  旧 key 至少保留到新 key 连续巡检成功 7 天。
- 若目标账号是非 root 的专用账号，给该 key 加限制：
  `command="true",no-pty,no-port-forwarding,no-agent-forwarding,no-X11-forwarding`；
  这样即使 key 泄露也只能执行 `true`。root 账号无法用 `command=` 降权到同样
  程度，需接受“监测 key = root”的风险或改用专用账号。
- 验证：`ssh -i <new-key> -o BatchMode=yes <dest> true`；`ssh-keygen -lf`
  记录 SHA256 指纹、目标、持有人、日期；把指纹写进运维记录。删除旧行前先
  确认新 key 可用；删除后保留一份离线回滚 key。
- host key 轮换：`ssh-keygen -A` 不会替换已存在的 host key；需显式生成新
  host key、在监测机用带外方式（串口/VGA）核对指纹后更新 `known_hosts`，
  再重启 sshd。`StrictHostKeyChecking=yes` 下指纹不符会直接失败，不能靠
  `accept-new` 自动吸收。
- 节奏：12 个月或监测机更换/疑似泄露时；OpenSSH 没有 key 过期机制，用日历
  提醒和指纹清单代替。权限固定：`.ssh` 0700、`authorized_keys` 0600
  root:root，保持 `StrictModes` 默认。

**缺口**

- 无 key 清单/指纹/有效期读面，无 rotate/revoke 工具，无自动化验证；
  G-013 未关闭。当前 root-only 密钥模型下，监测 key 泄露等于 root；专用
  受限账号是最小成本的缓解，但需要改 `sshd_config`/账号与巡检目标，未实施。

---

## 4. 用户 cron 声明面

**现状**

- `factory/etc/systemd/system/aik-cron.service` 以 root 运行
  `busybox crond -f -S -l 8`；`ExecStartPre=/bin/mkdir -p
  /var/spool/cron/crontabs`（`:9`）没有指定 mode/owner，默认是
  `0755 root:root`。
- `factory/usr/local/bin/crontab` 是指向 busybox 的符号链接，busybox 本身
  `0755`，不是 setuid/setgid；没有 `crontab` 组、没有 tmpfiles 规则把 spool
  设成组可写。因此普通用户执行 `crontab` 无法写 spool，**用户 cron 实际是
  root-only**；root 可以安装系统级表。
- AI/沙箱不可达：沙箱的 `/home`、`/var`、`/opt`、`/srv` 是空 tmpfs
  （`user/ai-runtime/sandbox/aik-sandbox.c:21`），`/etc` 只 bind 四个白名单
  文件（同文件 `:285-291`），不含 `passwd`/`group`/`cron.d`；能力基线记录
  `crontab -l` 因 spool 缺失和 `/etc/passwd` 不可见而 no
  （`docs/architecture/ai-runtime/occ-capability-baseline.md:285`）。
- 执行器只在命令层做风险分级：`crontab -l` 为 R，其余安装/删除为 W2
  （`user/ai-runtime/executor/executor.c:3057-3064`）；沙箱内没有可用的
  spool，因此这条 R 面在生产沙箱里也拿不到内容。
- `schedule_list` 只列 `systemctl list-timers aik-*`；`schedule_create` 用
  `systemd-run --on-calendar` 建 transient timer，并明确“重启不保留，长期
  任务请写 systemd unit”（`user/ai-runtime/executor/macro_tools.c:617-657`）。

**证据**

- `factory/etc/systemd/system/aik-cron.service:9,12`；`git ls-files -s` 显示
  `crontab` 是 `120000` 符号链接、`busybox` 是 `100755`。
- `user/ai-runtime/sandbox/aik-sandbox.c:21`、`:285-291`。
- `docs/architecture/ai-runtime/occ-capability-baseline.md:285`。
- `user/ai-runtime/executor/executor.c:3060`；`macro_tools.c:617-657`。

**建议**

- 维持“不支持用户 cron”并在文档/首启指南写明；不为了“有 crontab 命令”
  去加 setuid/setgid 或 2770 spool——那会把一个未审计的持久化执行面交给
  普通用户/AI。
- AI 侧：短期任务继续用 transient timer；长期任务走下一节的受控 unit/drop-in。
  读面可补 `/etc/crontab`、`/etc/cron.d` 与当前用户 `crontab -l` 的只读
  聚合（G-026），但不要承诺可写。
- 若将来确实需要用户 cron：用特权辅助进程代写并校验（allowlist、速率、
  审计、回滚），或显式接受 setgid 方案的安全评审；两条都不是本轮范围。

**缺口**

- 无用户 cron 声明面；spool 权限未显式化；无 AI 读 `/etc/cron.d` 的结构化
  面；`schedule_list` 不合并 cron；无非 root `crontab` 回归测试；G-026 未关闭。

---

## 5. unit drop-in 结构化写

**现状**

- 结构化写只覆盖六个固定路径：`config_write_fstab`（`/etc/fstab`）、
  `config_write_nftables`、`config_write_sshd_config`、`config_write_resolv_conf`、
  `config_write_hosts`、`config_write_hostname`。它们都是 `sysfs-write`，
  注册表里写死 `path`（如 `user/ai-runtime/executor/tools.json:4425-4429`、
  `:4503-4507`），没有 unit/drop-in 目标。
- `systemctl` 的允许动词是 status/list/is-active/show/cat 等读，加
  start/stop/restart/reload/enable/disable/mask/unmask/daemon-reload/
  set-default/isolate/rescue/emergency/reboot/poweroff
  （`user/ai-runtime/executor/tools.json:2590-2705`）；没有 `edit`、没有
  `set-property`、没有 `link`。`systemctl edit` 是交互式，exec 通道不可用。
- 唯一能写 unit 的路径是 `sys_shell`（root shell），没有 diff、校验、原子
  替换或回滚；`schedule_create` 的“长期任务请写 systemd unit”因此没有安全
  落点。
- 出厂现有的 drop-in 都是静态件：`getty@tty1.service.d/autologin.conf`、
  `serial-getty@ttyS0.service.d/autologin.conf`
  （`packaging/factory/stage_manifest.py:75-76`）；`aikernel-api.service:9`
  的 `AIK_API_ALLOW_WRITE` 也要求人工写 drop-in。G-011 记录“写路径只剩交互
  shell，不可审计/无回滚”（`docs/misc/archive/w75-capability-gaps.md:30`）。

**证据**

- `user/ai-runtime/executor/tools.json:4425-4429`、`:4503-4507`。
- `user/ai-runtime/executor/tools.json:2590-2705`（无 `edit`/`set-property`）。
- `user/ai-runtime/executor/macro_tools.c:617-657`。
- `packaging/factory/stage_manifest.py:75-76`；
  `factory/etc/systemd/system/aikernel-api.service:7-10`。
- `docs/misc/archive/w75-capability-gaps.md:30`。

**建议**

- 若 AI 代管需要长期服务配置：新增窄口 `config_write_unit_dropin`（W2），
  约束为：unit 名 allowlist（`aik-*`/已知服务）、目标固定为
  `/etc/systemd/system/<unit>.d/99-aik.conf`、0644 root:root、先写临时文件
  再原子替换、保留上一版、合并后跑 `systemd-analyze verify`/`cat-config`
  校验、`systemctl daemon-reload`、返回 diff、支持回滚；root/admin 专用；
  对 `ssh.service`、`aik-console`、`systemd-*` 等默认拒绝或二次确认。
- 在工具落地前，验收记录只能写“unit/drop-in 结构化写未落地，root shell
  可写但不可审计”，不能把 `schedule_create` 的提示当成能力。

**缺口**

- 无结构化写、无校验/回滚/审计、无 allowlist；G-011 未关闭；读面仍以
  `systemctl cat` 原文为主，未做 drop-in 结构化解析（与 AIF-03 相邻）。

---

## 与任务书/旧说法不一致处

1. **kdump 不是“内核配置补一项即可”。** 内核已有 `KEXEC`/`CRASH_DUMP`/
   `PROC_VMCORE`，但 `CONFIG_KEXEC_FILE` 未开，且缺 `crashkernel=` 与
   用户态采集链；12-05 日账的“启动参数、采集工具和隔离故障演练一起评估”
   更准确。
2. **`kernel/configs/aikernel_factory.config` 不是完整内核配置。** 它只有
   30 行 `CONFIG_AIKERNEL*` profile；引用 KEXEC 证据应指向
   `kernel/configs/development.config`。
3. **“有 busybox crontab”不等于“有用户 cron 声明面”。** spool 0755 +
   crontab 0755 使普通用户不可写；当前实际是 root-only。
4. **`libdevmapper1.02.1` 随基座存在不等于 LVM 可用。** 没有 `dmsetup`/
   `lvm2`，`pvs/vgs/lvs` 仍缺；不要把库当成管理能力。
5. **parted/LVM 本轮只有拍板建议，没有落地。** 任务书 `:524` 要求“拍板并
   落地”；落地需要改基座锁/配方/镜像，超出本轮只读评估范围。
