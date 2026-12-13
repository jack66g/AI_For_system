# 部署流程调研（1209）— 直接覆盖、组件更新通道、ISO 重封与快速迭代

> 入库说明（2026-12-13 迁入 `docs/designs/deployment/` 时加）：
> - 来源：工作区证据区 `artifacts/desktop-refresh-2026-12/`（原件保留原位，不进 git）。迁入时只做了：清构建机路径与账号样式（机械替换）、删原末尾一行内部收尾状态行、补本头部；其余正文未改，行号与结论保持原样。
> - 三条独有结论（`768949c` 的 ISO 是归档重封、新旧图形与显示代理必须成对、直接覆盖破坏收据）由验收负责人写进装机指引（R10-7 / G4-1 裁决）。
> - 末节「请主会话写入记忆」是一次性指示，已过期，按裁决保留原文。

四个问题都已回答。正规流程的命令在 L1 隔离环境实跑通过，但**没有在虚拟机上验证**（按约束未启动任何虚拟机、未 sudo、未做 git 写操作）。

行号以 L1 工作树 `wt-gui-refresh-1208/` 为准。Windows 主干副本在 `3a8dea1`，比 ISO 提交 `768949c` 旧 19 个构建/打包文件，行号对不上。

L1 工作树比 `768949c` 多 3 个提交加 10 个未提交改动。`aik-seat-display.c` 变了 +245/−35，`seat_display_protocol.h` 新增 `AIK_DISPLAY_PRESENT_RECT=2`，所以这两个程序必须一起换。

## 问题 1：直接覆盖

**能启动，但不建议。** 启动链上没有任何摘要门，可是只换图形程序不换代理会没有画面，而且换完组件通道就废了。

| 环节 | 位置 | 查什么 |
|---|---|---|
| 登录链 | `user/console/session/aik-console:661-679` | 只测 `-x`（:664、:668）和 `default-mode.conf`=desktop（:665） |
| 启动器 | `factory/usr/local/libexec/aikernel/desktop-seat:22-23,81` | 只测 `-x`/`-r`/`-S`/`-c` |
| 代理自检 | `aik-seat-display.c`（768949c 版 :225-248） | uid=0、tty1-3、会话和前台组、KD_TEXT；失败退 3，回退直连帧缓冲 |
| 组件租约 | `user/shared/include/desktop/component_lease.h:15-62`，调用点 `shell.c:2141`、`bridge.c:1042`、`aik_ime.cpp:747` | 锁文件在、能拿共享 flock、执行文件 inode 没变 |
| 组件收据 | `/usr/local/libexec/aikernel/desktop/.install.json` | 只在 `aik-upgrade` 的组件命令里比对 |
| 出厂清单 | `/etc/aikernel/FACTORY-MANIFEST.txt` | 装机后没有任何程序读它 |

- **`aik-console` 对代理只做 `-x` 检查**（:668）。`desktop-seat` 根本不检查代理：代理是它的父进程，经 `setpriv` 拉起它（768949c 版 ：129-145）。
- **收据**由 `factory/usr/local/libexec/aikernel/desktop-component:267-269` 在安装时写。比对时机有三个：
  - `status components`（:236-237）；
  - 卸载前（:282）；
  - 安装时对暂存目录自检（:270）。
  
  比对的是三件文件的 sha256（:201-203）。
- **租约锁**是 `/var/lib/aikernel/components/desktop.lock`，安装时创建（:164-173），ISO 里自带。
- **出厂清单**由 `packaging/factory/refresh.py:526-529` 写。只在打包时比：`packaging/iso/build.sh:65-70` 和 `build-editions.sh:100`。

在 L1 私有目录实跑的结果：

- **新旧混跑**：新图形程序只发 20 字节 `PRESENT_RECT`（`fb_seat.c:563-578`）。旧代理只读 1 字节（768949c 版 ：180-183），读到 cmd=2 后忽略，剩余字节丢弃。所以新图形配旧代理什么都不会画。反过来新代理兼容旧的 1 字节命令。
- **直接覆盖图形程序后**：`status` 和 `uninstall` 都报 `desktop file changed: aik-desktop-graphics`；`install` 报 `desktop already installed; uninstall before replacing its preview`。租约照常通过，所以能启动。
- **租约**：另一个进程持排他锁（安装事务进行中）时拒绝启动；持共享锁（桌面在跑）时正常；锁文件不存在时拒绝。锁不查摘要。
- **修复**：把原文件字节放回去，`status` 和卸载就恢复。

`aik-seat-display` 直接覆盖能跑，没有任何收据，只是出厂清单里记的 md5 变旧。

scp 实际操作上的两个障碍：sshd 只认密钥，镜像不带 `authorized_keys`；目标目录归 root，要到用户家目录再 `sudo install`。

## 问题 2：正规组件更新流程

**代理走 W-7 散件通道，图形走组件通道（先卸后装）。** 不用重启，注销后重新登录就生效。

### L1 构建（不写工作树，已实跑，约 20 秒）

```bash
W=~/wt-gui-refresh-1208; D=<仓外目录>/aik-deploy; B=$D/build; mkdir -p $B $D/out $D/tmp; export TMPDIR=$D/tmp
cd $W
# 显示代理（出厂形态是 strip 后的）
cc -O2 -std=c11 -Wall -Wextra -Werror -I $W/user/desktop/native -o $B/aik-seat-display $W/user/console/session/aik-seat-display.c
strip -o $B/aik-seat-display.stripped $B/aik-seat-display
# 私有 libsqlite3.a：Makefile 默认会把它写进源码树
cc -O2 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=1 -I third_party/sqlite3 -c -o $B/sqlite3.o third_party/sqlite3/sqlite3.c && ar rcs $B/libsqlite3.a $B/sqlite3.o
make -C user/desktop/native BUILD_DIR=$B SQLITE=$B/libsqlite3.a
make -C user/ai-runtime/observation BUILD_DIR=$B SQLITE=$B/libsqlite3.a sqlite=$B/libsqlite3.a all
python3 build/desktop_component_pkg.py $D/out/aik-desktop.tar.gz --build-dir $B --occ $W/user/ai-runtime/occ/occ --ime $W/user/input-method/aikime/aik-ime
```

- **`--occ` 必须是目标机上那份 occ**（sha256 `91c5c3d9…`，工作树里的 `user/ai-runtime/occ/occ` 正好是它）。否则安装时报 `installed occ does not match this desktop preview build`（`desktop-component:248-249`）。
- **代理的 W-7 包**要手打，成员名不能带 `./`：

```bash
P=$D/w7; mkdir -p $P/files/usr/local/libexec/aikernel
install -m 0755 $B/aik-seat-display.stripped $P/files/usr/local/libexec/aikernel/aik-seat-display
printf '%s\t0755\troot:root\tf\t/usr/local/libexec/aikernel/aik-seat-display\n' "$(sha256sum $P/files/usr/local/libexec/aikernel/aik-seat-display | cut -d' ' -f1)" > $P/manifest.tsv
tar -C $P -czf $D/out/aik-seat-display.tar.gz manifest.tsv files
```

- **输出目录**别放 `/tmp` 或家目录：L1 根盘只剩 1.4G，用 `/run/qemu/promo-1208/disk/`（剩 5.0G）。

### 包内容

组件包 `aik-desktop.tar.gz` 共 5 个成员：`manifest.tsv`、`component.json`、`files/usr/local/libexec/aikernel/desktop/{aik-desktop-graphics,aik-occ-watch,aik-ime}`（`desktop_component_pkg.py:138-144`）。

### 目标机

```bash
scp $D/out/aik-desktop.tar.gz $D/out/aik-seat-display.tar.gz <user>@<vm>:/home/<user>/
ssh <user>@<vm>
sha256sum ~/aik-desktop.tar.gz ~/aik-seat-display.tar.gz        # 与 L1 一致
sudo aik-upgrade install userland /home/<user>/aik-seat-display.tar.gz    # 代理，可 aik-upgrade userland-rollback
pgrep -af 'aik-desktop-graphics|aik-occ-watch|desktop/aik-ime'            # 必须为空
sudo aik-upgrade uninstall component aik-desktop
sudo aik-upgrade install userland --component aik-desktop /home/<user>/aik-desktop.tar.gz <包的sha256>
sudo aik-upgrade status components aik-desktop
```

- **先在所有 tty 退出原生桌面并注销。** 否则卸载报 `desktop is active or changing; close the active workspace or voice operation first`（`desktop-component:178-181`）。
- **代理先装。** 新代理向后兼容，顺序反了中间有一段没画面。
- **图形程序不能走 W-7 通道**：`aik-upgrade:623,727-733` 会拒收组件目录下的路径。

### 确认生效

```bash
sudo aik-upgrade status components aik-desktop       # installed:true，files.aik-desktop-graphics 是新摘要
sha256sum /usr/local/libexec/aikernel/desktop/aik-desktop-graphics /usr/local/libexec/aikernel/aik-seat-display
cat /usr/local/libexec/aikernel/desktop/.install.json; cat /var/lib/aikernel/userland-state
# 重新登录后
ps -eo pid,ppid,user,args | grep -E 'aik-seat-display|desktop-seat|aik-desktop-graphics' | grep -v grep
sudo sha256sum /proc/$(pgrep -n aik-seat-display)/exe /proc/$(pgrep -n aik-desktop-graphics)/exe
```

代理要求调用方是 tty1-3 上的真实会话，无法通过 ssh 单独试跑。

### 我这次构建的摘要（12-09 08:20 的工作树状态，源码再改就要重编）

| 件 | 摘要 |
|---|---|
| `aik-seat-display`（strip 后） | `84967fa1fa6f2ad880d7bdd4219438ee105f3f152318e7d94efc1fec26ec9311` |
| `aik-desktop-graphics` | `e82a2513303b8cf48a9c0ee433fe4a1939d22849444854335cef7f8556cd93aa` |
| 组件包（三件全重编） | `a119e9a31a0f95a9e83f14bce65315a72960366ba927becd542225a8709eee1e` |
| 组件包（只换图形，另两件用机上原件） | `94f53135cd22332e0c821bb469b325f5daf9b1406a1666b981015782b9e99d87` |

- 出厂代理（`31281356…`）用 768949c 源码按同配方重编加 strip 可逐字节复现。
- 用机上三件原件重打包，得到与出厂收据相同的 `796f4c11…`，可当救援包。
- 新图形多了一个动态依赖 `libm.so.6`，装机系统里有。它还会可选读 `/usr/local/share/aikernel/models.dev.snapshot.json`，装机系统没有，代码里读不到就回落。

## 问题 3：完整重打双版 ISO

`768949c` 那次实际是**现有归档重封**，不是从种子全量构建。两条路的输入和耗时不同。

### 路线 A：归档重封（12-08 的做法，约 1 分钟出两版）

脚本在 `/run/qemu/promo-1208/disk/voice-1208/rebuild-editions.sh`（:20-52）。为这次任务要改三处：

1. 归档取 `voice-1208/release-768949c/<edition>/candidate-archive.tar`。
2. 解开后先把 strip 后的代理 `sudo install -o root -g root -m 0755` 到 `usr/local/libexec/aikernel/`。
3. `check-editions.py:40` 的预期变更集加上 `usr/local/libexec/aikernel/aik-seat-display`。

其余照旧：桌面版先卸后装组件，重写出厂清单，再用原来的 `initrd.img`、`grub.cfg` 和 `kernel/` 跑 `packaging/iso/build.sh`。

**前置条件：**
- **工作树要先 `make world` 加 `make aik-auditd`。** 那里缺 11 件出厂件（aik-sandbox、aik-compat、aik-gcm、aik-pqdump、aikd、aik-tls-gateway、autocondense 三件、aik-seat-audio、aik-auditd）。`build.sh:65-70` 的审计会因缺件失败。
- **先提交。** `refresh.py:465` 把 HEAD 写进快照，脚本 ：12 要求工作树干净。
- 需要 sudo，输出放工作盘。
- 其余输入都在：候选内核三件加 `SHA256SUMS`、库存 initrd 和 grub.cfg、XvFB 包 `~/b7-1-build/xvfb.deb`、语音包 `candidates/rebuilt/aik-desktop-voice.tar.gz`（已绑定 `91c5c3d9…`）。

**耗时证据：** 12-08 13:00:10 出控制台版，13:00:48 出桌面版。归档逐件对账另计约 5 分钟。

### 路线 B：从种子全量（`BUILD.md:679-699`）

```sh
make world
make -C user/desktop/native BUILD_DIR="$desktop_build_dir" all
make -C user/ai-runtime/observation BUILD_DIR="$desktop_build_dir" all
make -C user/desktop/web-demo -j1 all test
python3 build/desktop_component_pkg.py "$desktop_package" --build-dir "$desktop_build_dir"
make -C user/desktop/native BUILD_DIR="$desktop_build_dir" x11
python3 build/desktop_component_pkg.py "$x11_package" --x11 --build-dir "$desktop_build_dir"
python3 build/desktop_component_pkg.py "$web_package" --web --source-dir user/desktop/web-demo --unit factory/etc/systemd/system/aik-desktop.service --occ user/ai-runtime/occ/occ
sudo env AIK_BUILD_HOME="$HOME" AIK_KERNEL_BUILD="$HOME/linux-6.18.66" AIK_DESKTOP_VOICE_PACKAGE=/run/qemu/promo-1208/disk/candidates/rebuilt/aik-desktop-voice.tar.gz \
    bash packaging/iso/build-editions.sh "$image_output_dir" "$desktop_package" "$x11_package" "$xvfb_deb"
```

- **内核会和 `768949c` 不同。** `~/linux-6.18.66` 是 12-01 的基线内核（md5 `939943c4…`）。`768949c` 用的是 12-07 构建的那份（md5 `447b9033…`），L1 上只剩 `/run/qemu/promo-1208/disk/kernel/` 里的三个文件，没有完整的构建树。
- **initrd 会按 L1 当前工具重新生成**，不会和库存件逐字节相同。
- **种子 `~/w7i-rootfs` 是否与候选同底，未验证。**
- **耗时**：`768949c` 之后的 ISO 段约 3 分钟（02:14:31 至 02:17:34），全量脚本本身未验证；`make world` 日志里没有时长。
- **验收**：控制台版约 7 分钟，桌面版 10 到 17 分钟。

## 问题 4：快速迭代建议

**先给虚拟机打快照，然后每轮用组件通道换包。** 每轮约 30 到 60 秒，不用重启。

如果虚拟机在 L1 的 QEMU 上，可以照 12-08 的覆盖层做法：`run.sh:28` 建写时复制盘，`probe.py:55-62` 挂载后换组件。日志显示从建覆盖层到桌面可见约 55 秒。动手前查 `/sys/block/nbd1/pid`，我工作期间 L1 上还有别人在跑打包测试。

风险和对策：

- **组件通道没有自动回滚。** 卸载直接删目录，不备份。保留上一版包和出厂救援包（见问题 2）。
- **W-7 回滚只回到最近一次。** 代理反复装过后回不到出厂版，除非最后再装一次出厂包。
- **桌面没退干净就换不了**，报 `desktop is active or changing…`。
- **occ 一变，组件包必须重打。** 否则安装被拒；`task-book.md:1406` 记过这个教训。
- **用户状态会跟着新版本演进。** 卸载组件不清理画布、工作区和会话库，所以靠快照保住干净装机态。
- **日志和备份逐轮累积。** `/var/log/aik-upgrade.log` 每次操作加一行，每次装代理留一份 18KB 备份。
- **直接覆盖留下的坑。** 收据不一致后卸载、重装、全卸载验收都会失败，必须先把原字节放回去。

## 未验证

- 虚拟机上的实际安装、登录和新桌面显示。
- ISO 两条路线（需要 sudo）；路线 B 的耗时和种子状态。
- 通过 scp 和 sudo 在目标机上操作。目标机的管理员账号带 sudo 组资格，应可 `sudo`，未实测。
- 新图形读不到 `models.dev.snapshot.json` 时的实际表现，只读了代码。


## 请主会话写入记忆

- 桌面启动链没有摘要门；收据只在 `aik-upgrade` 组件命令里比对，租约只看锁和 inode。
- `aik-desktop` 不能走 W-7 散件通道，只能先卸后装，且要求没有进程持共享租约。
- 组件包必须按目标机 occ 重打，`--occ` 用工作树的 `user/ai-runtime/occ/occ`（`91c5c3d9…`）。
- `aik-seat-display` 是出厂底座件，走 `aik-upgrade install userland`，包成员名不能带 `./`。
- 新图形与新显示代理必须成对部署，代理先装。
- `768949c` 的 ISO 是归档重封（约 1 分钟），全量构建在 L1 上输入不全。
- 构建时 `SQLITE=` 覆盖可避免把 `libsqlite3.a` 写进只读工作树。
