# 装机与启动流程

> 2026-12-13 改写（R07-2 / 合并对照表 install-boot-flow 拆分行）：装机与启动现状的唯一家是本文。17.15.0 v5 时期的 §1–§7 整段快照已归档：[install-boot-flow-v5-snapshot.md](../../archive/architecture/install-boot-flow-v5-snapshot.md)；讲入口的 §4、§5 已并入 [console-entry.md](console-entry.md)，原快照内保留原文。下文描述现行装机 Plan P0–P3 的行为；版本号唯一真值是 `build/VERSION`（现为 0.1.0-alpha.17.15.0），本文不自拟版本号（R07-4）。特性落点提交：`9039fb4`（P0 计划/执行拆分）、`f75a8bc`/`b4fada5`（P1 向导、计划执行、串口冲刷）、`5ceadb6`（P2 版本化 GRUB 与 ISO 救援）、`0f385ea`/`ec20f25`（P3 SSH 与 SSH AI 入口）。

## 安装介质和装机盘

- 安装介质 GRUB 提供交互安装、无人值守安装、verbose 交互安装和 ISO Rescue。
  交互安装先确认目标盘擦除，再在摘要页确认执行。无人值守安装从介质读取计划，
  其中须明确指定目标盘。
- 向导可设置主机名、DHCP 或静态网络以及 root SSH 公钥。候选镜像的时区、键盘
  和 locale 使用 `UTC`、`us`、`C.UTF-8`。首启 admin 凭据由控制台 gate 建立。
- 装机盘 GRUB 使用介质版本，提供正常启动、`verbose`、`serial console` 和
  `recovery shell`，默认 5 秒后正常启动。在菜单按 `e` 可临时编辑当次参数，按 `c`
  打开 GRUB 命令行。
- 现树事实钉：向导默认值见 `packaging/initramfs/aik-install-plan.sh`（向导默认段）；
  装机盘版本串写入见 `packaging/initramfs/aik-install-exec.sh`（装机盘 GRUB 生成段）。

## 首启和救援

- 借助 VGA tty1 或串口 ttyS0 完成控制台 SETUP。图形登录卡按 `Ctrl+Alt+F2`，
  fbterm/OCC 会话按 `Alt+F2`，可在 tty2 以新建 admin 的同一密码登录 bash。
  系统 root 口令处于锁定状态。
- 装机盘 `recovery shell` 启动 root bash。需要重挂载根分区时，先挂载 proc 和
  sysfs，再执行 `mount -o remount,rw /`。修复后执行 `sync` 和 `reboot -f`。
- 从安装介质选择 `Rescue existing AIKernel system`，选择已有的 AIKernel ext4
  根分区。默认只读且跳过日志回放，需进入写模式时输入 `rw`。退出 bash 后卸载
  救援器自身挂载，按提示重启。具备物理访问的操作者可通过两种救援方式获得 root。
- 登录门之后的入口、SSH 与程序化调用见 [console-entry.md](console-entry.md)。

施工顺序和验收判据见工作区宿主的 `docs/plans/integrated-system/install-boot-flow-plan-2026-12-02.md`（工作区文件，不随仓分发）。
