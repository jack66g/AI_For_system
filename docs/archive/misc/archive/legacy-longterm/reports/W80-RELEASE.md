# W80 棒 2-C 发布报告：AIKernel 0.1.0-alpha.14.0（内核 #61）

日期：2026-10-31
范围：内核 #61 出厂打包 + 出厂 rootfs 刷新 + initrd 判定 + grub LSM 参数 + ISO + qemu 四套件
约束遵守：未连生产 VM（⟨ADDR-1⟩）、未 git commit/push、未改内核源码、未部署 ISO。

## 1. 结论

**成（带一项明确遗留）**。

- alpha.14.0 用户态已构建、48/48 单测与 audit --check 全过；出厂 rootfs 已刷新到 197 工具 / 19 通道 / seed 214，三处 tools.json 一致；16 个出厂 .ko 未被覆盖。
- `w6i-initrd.img` 经实拆确认**不含任何 *.ko**，仅做最小引导，按原样复用（md5 未变）。
- `grub-iso.cfg` 两个菜单项均带 `lsm=ai,bpf`；qemu 光盘引导实测活动 LSM 为 `capability,ai,bpf`，`LSM support for eBPF active`，无 “out of LSM static calls”，bpf 与 ai **无冲突，保留 bpf**。
- ISO 产出：`~/AIKernel-0.1.0-alpha.14.0-x86_64.iso`，753,551,360 B，md5 `2f2c6cde7fea1618d2af1f1d5205d9cc`。
- qemu 四套件全绿：install 6/6、diskboot 7/7、contentcheck 58/58、deskcheck 15/15。

**遗留（需主会话决策）**：安装器写入目标盘的 `/boot/grub/grub.cfg` 仍是 `lsm=ai`（模板在 `w6i-tools/init`，本波约束只允许改 grub-iso.cfg 的 lsm 与 agent 版本号，未改 init）。因此 ISO 安装出的系统默认**只启用 ai，不启用 bpf**；ISO 引导环境和 contentcheck 显式传参环境均已验证 ai+bpf 可共存。若要装机即带 bpf，下一波需改 init 两行并重建 initrd。

## 2. 完成清单

### 2.1 版本与构建

| 项 | 值 |
|---|---|
| 源文件 | `~/aikernel-repo-alpha11/agent/ai/shell/aikernel_main.c:48` |
| 版本 | `"0.1.0-alpha.14.0"   /* W80 */` |
| 构建 | `make -B -j1`，BUILD_EXIT=0 |
| aikernel-shell md5 | `e48c198dee8fe2d3589c58efb7310f74`（5,191,616 B） |
| aik-sandbox md5 | `d03eced595447147aaec532a5f8c0629`（1,110,720 B） |
| 单测 | `bash tests/run_all.sh` → **48/48 PASS**（含 test_bpf、test_make_deps、audit_capabilities --check） |
| 审计 | `python3 tools/audit_capabilities.py --check` → **W75 CHECK PASS**，tools=197 domains=9 desktop=20 seed=214，read_any=94/97 |

说明：W80 的 197-tool 用户态在仓库树 `~/aikernel-repo-alpha11/agent/ai`；内核树 `~/linux-6.18.39/agent/ai` 仍是 W78 的 182-tool 旧副本，本波未使用、未改动。

### 2.2 出厂 rootfs 刷新（`~/w7i-rootfs`）

| 路径 | md5 |
|---|---|
| `/usr/local/bin/aikernel-shell` | `e48c198dee8fe2d3589c58efb7310f74` |
| `/usr/local/bin/ai` | `e48c198dee8fe2d3589c58efb7310f74` |
| `/usr/local/bin/aik-sandbox` | `d03eced595447147aaec532a5f8c0629` |
| `/usr/local/share/aikernel/tools.json` | `4c58837f6b7e07c2dc7f5bfea50e681a` |
| `/etc/aikernel/tools.json` | `4c58837f6b7e07c2dc7f5bfea50e681a` |
| `/opt/w7s/tools.json` | `4c58837f6b7e07c2dc7f5bfea50e681a` |
| `/usr/local/share/aikernel/tools.openai.json` | `46bf6dd8d20386fbc1dabeb36bc522c7` |
| `/usr/local/share/aikernel/tools-sandbox.json`（受限表） | `71a63f4797b6b39f6b4049be48f94cb2` |
| `/usr/local/share/aikernel/sme-seed.jsonl` | `89660071514dd8ceedb06d3f306186e4` |
| `/etc/aikernel/sme-seed.jsonl` | `89660071514dd8ceedb06d3f306186e4` |
| `/usr/local/share/aikernel/tool_catalog.txt` | `aef31ebe126a596ac4d155163c0d55f7` |
| `/usr/local/sbin/aikernel-api`（未变） | `e007a7d9d9e8cd9e81ec977d92bd9056` |
| `/usr/local/sbin/aik-upgrade`（未变） | `6d3392d26b65201e5151227717d57e8c` |

一致性检查：

- 三处 tools.json（share / etc / opt-w7s）**md5 完全相同**。
- tools=197、通道=19、域=9、desktop=20、model=6、memory=30、sandbox=4；`tool_names_sha256=96f81f10c59dcde5919eeb8593358ee299d64d83f7896fa2873b83fe674da93f`；无 crontab。
- seed=214 行，逐行 JSON 合法。
- 16 个 `.ko` 集合与 md5 前后一致（未覆盖）；`modules.dep` 存在，16 条依赖。
- motd / README 已升到 `0.1.0-alpha.14.0`。
- aik-desktop 与 aik-tls-gateway 仍为“出厂存在、gateway 未启用”。

### 2.3 initrd 判定

结论：**复用 `~/w6i-initrd.img`（md5 `212e68d612f0fa4d4a8730cbd14699c3`），不重建**。

依据（实拆，不靠猜）：

- `zcat | cpio -id` 解包 898 个条目；`find -name '*.ko'` = **0**；`./lib/modules*` = **0**；`modules.dep` = **0**。
- 内嵌 `/init` md5 `66162e5f2886b3bab52cbc434f425250` 与 `~/w6i-tools/init` 完全一致；init 内无 `insmod/modprobe/*.ko` 字面。
- initrd 只含 busybox、mkfs/sfdisk/blkid/grub 工具链与 GRUB 模块，属于版本无关的最小安装引导；#61 内核不依赖它携带模块。

### 2.4 grub 启动参数

- 实测 `~/w6i-tools/grub-iso.cfg` **原文件没有任何 `lsm=`**（与任务描述“现在是 lsm=ai”不符；`lsm=ai` 实际在安装器 `w6i-tools/init` 生成的目标盘 grub 模板里）。
- 本波在两个 `menuentry` 的 `linux` 行末尾均加 `lsm=ai,bpf`，并把菜单版本号升到 0.1.0-alpha.14.0。
- qemu 光盘引导（BIOS/GRUB，真实走 grub.cfg）实测：
  - `LSM: initializing lsm=capability,ai,bpf`
  - `AIKernel: AI LSM (name=ai id=114) registered ... ws_label=on`
  - `LSM support for eBPF active`
  - 无 “out of LSM static calls” 告警。
- 结论：ai 与 bpf 共存正常，**未回退**。

### 2.5 factory tar 与 ISO

| 项 | 值 |
|---|---|
| factory tar | `~/w7i-rootfs-factory.tar`，708,536,320 B，md5 `8bfe52830c28608487e3bbfe74aba981` |
| ISO | `~/AIKernel-0.1.0-alpha.14.0-x86_64.iso` |
| ISO 大小 | **753,551,360 B** |
| ISO md5 | **`2f2c6cde7fea1618d2af1f1d5205d9cc`** |
| ISO 内 bzImage | `e4f6dbeac8eeb006abcb17c0871cf9e8`（#61，19,489,792 B） |
| ISO 内 initrd | `212e68d612f0fa4d4a8730cbd14699c3` |
| ISO 内 grub.cfg | `f7c278ea6dda847437fb59918ecec6fa` |
| ISO 内 factory tar | `8bfe52830c28608487e3bbfe74aba981` |

## 3. qemu 四套件逐项数字

| 套件 | 结果 | 关键断言 |
|---|---|---|
| install | **6/6 PASS** | installer_banner / softdog_summary / install_done / bios_ok / uefi_ok / powerdown |
| diskboot | **7/7 PASS** | grub / k61 / softdog_loaded / ai_lsm / watchdog_line / motd alpha.14.0 / onboarding |
| contentcheck | **58/58 PASS** | 挂载、chroot 输出、lsm 含 **ai**、lsm 含 **bpf**、PSI、softdog modprobe、全部二进制/注册表/seed/kernel md5、197 工具、214 seed、无 crontab、三处 tools.json 显式三方一致（`tools_3way`）、桌面/网关/卫生断言 |
| deskcheck | **15/15 PASS** | active/enabled/仅 127.0.0.1:8091/state 0700+aikdesk/uid 998/health 200/screenshot 503/power 501/停用/重启用/ai 可用/api active+loopback |

关键实测值：

- 安装盘 `/boot/vmlinuz-aikernel` md5 = `e4f6dbeac8eeb006abcb17c0871cf9e8`（#61）。
- 盘上 tools=197（声明 197），seed=214（214 行全部合法 JSON），sandbox 四件名称齐全。
- contentcheck 运行态 `/sys/kernel/security/lsm`：`grep -qw ai` 与 `grep -qw bpf` 均返回 0。
- 安装内核 = 出厂内核 = ISO 内核 = #61，三者一致。

## 4. 证据路径

目录：`~/aikernel-longterm/evidence/w80/release/`

- 构建：`build.log`、`run_all.log`、`audit-check.log`、`prebuild-md5.txt`、`postbuild-md5.txt`
- rootfs：`rootfs-refresh.log`、`rootfs-consistency.txt`
- initrd：`initrd-check.txt`
- grub/LSM：`grub-iso.cfg.pre-w80`、`grub-iso.cfg.post-w80`、`lsm-qemu-verify.txt`、`lsm-verification.txt`、`serial-lsmboot.log`
- ISO：`iso-build.log`、`iso-md5.txt`
- 四套件：`qsmoke-alpha14-install.log`、`qsmoke-alpha14-diskboot.log`、`qsmoke-alpha14-contentcheck.log`、`qsmoke-alpha14-deskcheck.log`、`suite-summary.txt`、`serial-drive.log`
- 脚本：`w80_factory_refresh.py`、`w80-build-iso-alpha14.sh`、`w80_lsm_cdboot.py`、`w80_make_qsmoke_alpha14.py`、`qsmoke-alpha14.py`

## 5. 没做到 / 偏离（如实）

1. **`export-rootfs.sh` 未按原样执行**。原脚本先 `rm -rf ~/w7i-rootfs` 再从 `/mnt/aik-ro` 重新 rsync；而 `/mnt/aik-ro` 当前未挂载（该源是早期 w6i 出厂盘的只读挂载点，不是 W78/W79/W80 的最新树），原样跑会丢掉 W78/W79/W80 全部用户态。改为在现有 `~/w7i-rootfs` 上原地执行脚本中同样的“出厂化”步骤（清 .onboarded/machine-id/ssh host key/历史/random-seed/log/tmp/run/sessions），再用同一条 `tar -C DST -cf TAR .` 导出。此偏离已写入 `w80-build-iso-alpha14.sh` 头注释。
2. **grub 前提不符**：`grub-iso.cfg` 原本没有 `lsm=`，不是 `lsm=ai`。已按意图加 `lsm=ai,bpf`（两项）。安装器 `w6i-tools/init` 生成的**目标盘** grub 仍是 `lsm=ai`，本波未改（受“只准改 grub-iso.cfg 的 lsm 与 agent 版本号”约束），导致装机默认不带 bpf。qemu 已实测该事实（盘引导 dmesg 为 `capability,ai`）。
3. **diskboot 实际 7 项断言，不是 8 项**。驱动从 W78 派生，W78 最终日志同样是 7 个键；未为了凑 8 而新增断言。
4. **contentcheck 首跑 1 项 False（md5_sandbox）**：原因不是盘上文件错，而是派生 qsmoke 时漏同步 aik-sandbox 新 md5。盘上/ tar/ 仓库三处实测均为 `d03eced5...`；把 EXPECT 从 W78 的 `2fff6180...` 更正为 `d03eced5...` 后重跑全绿（最终 58/58，含新增 `tools_3way`）。这是修正过期期望值，不是放宽断言。
5. **未 git commit/push**。因此 `~/aikernel-repo-alpha11` 工作树因 `aikernel_main.c` 版本号改动而变 dirty（构建产物均被 .gitignore 覆盖）。需要主会话决定是否提交。
6. **ISO 未做任何部署**，只在本机 qemu 验证；未连生产 VM。

## 6. 留给主会话的风险

1. **装机后 bpf LSM 不生效（最高优先）**：ISO 安装出的系统 grub 为 `lsm=ai`。BPF loader 工具在活动 LSM 不含 bpf 时会显式告警（W80-BPF 已实现“不冒充成功”），但 `bpf_prog_load` 的 LSM 程序不会真正拦截。要“装机即带 bpf”，需下一波改 `w6i-tools/init` 两处 `lsm=ai` → `lsm=ai,bpf` 并重建 initrd（init 变更会改变 initrd md5，ISO 需重打）；或部署后在目标盘 `/boot/grub/grub.cfg` 手工改并重启。
2. **部署顺序**：先确认目标机 `/boot/vmlinuz-aikernel` = `e4f6dbea...`（#61），再确认 `/usr/lib/modules/6.18.39` 为同一构建的 16 个 .ko 且 `modules.dep` 16 条；内核与模块必须同批替换，不能只换 bzImage。
3. **A/B 升级**：`aik-upgrade` 用验证过的 try 镜像覆盖 slot。新 slot 必须同时满足 vmlinuz=#61、shell/ai=`e48c198d`、tools=197；只换内核不换 rootfs（或反之）会让 contentcheck 类断言红，且 197 vs 182 工具会造成注册表/种子不一致。
4. **回滚口径**：内核回滚镜像 `~/bzImage-60-rollback.bin`（`026e33b7...`）配的是 alpha.13 的 182-tool rootfs 与旧 initrd；回滚时三件要一起回，单独回内核会与 197-tool 用户态混用。旧 factory tar 未在本波备份（`~/w73-backup/factory-pre-alpha14/` 只备份了被覆盖的单个文件）。
5. **磁盘余量**：L1 根分区 78G，已用 51G，余 24G；再保留多份 700MB+ ISO/tar 需注意。
6. **生产 VM 升级注意**：生产 VM 的 `/etc/aikernel/tools.json` 与 `/opt/w7s/tools.json` 若不同步，升级后 `w7s_tools_match` 会红；建议升级脚本显式覆盖这三处并校验 `4c58837f...`。
