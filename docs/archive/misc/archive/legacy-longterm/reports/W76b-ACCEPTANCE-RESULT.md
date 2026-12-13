# W76b 主会话独立验收结果（factory/systemd 桌面打包）

- 日期：2026-10-21 01:05 +08:00（L1 时间）
- 结论：**W76b factory/systemd 打包通过主会话验收**；VM 部署/ISO/qemu 首启仍待 soak 后，B-057/B-058 记 mitigated（不 closed）。
- 未部署生产 VM、未构建 ISO；tools 150/8 未变。

## 1. 独立核对

- factory payload：`~/w7i-rootfs/opt/aikdesktop` 70 文件/18MB；`server.py` md5 `f09f55a8…` 与源 bundle 一致；`aik-desktop.service` md5 `16744040…`，`systemctl --root is-enabled=enabled`。
- 用户/权限：factory `aikdesk` 998:998，`/var/lib/aikdesktop` 0700 aikdesk；state 文件 0600。
- unit：`User/Group=aikdesk`、`StateDirectory=aikdesktop`、`ProtectSystem=strict/ProtectHome/...`、`IPAddressAllow=127.0.0.1/32 ::1/128`、`IPAddressDeny=any`、`Restart=on-failure`、`ConditionPathExists=/opt/aikdesktop/server.py`。
- factory 副本验证器：`verify_w76b_l1.py` **43/43 PASS**（health 200、windows/theme/wallpaper/notifs/input/clipboard 200、`/api/vm/*` 200 reachable=false、state 0600/0700、端口 18091 关闭、catalog 51 virtual、8091/0.0.0.0 guard）。
- live 8091 W76 12 项独立复跑：**12/12 PASS**（截图 326,699 B / 328,279 B，14,859 色；状态恢复 windows=0/theme=dark/wallpaper=gradient）。
- unit toggle：`disable`→`is-enabled` 返回 1（预期）；重新 `enable` 恢复 `enabled`。
- tools：`tools.json` md5 `8c663baf…`、sandbox `15f2575a…` 未变；manifest 150/150；names hash `1bd96543…`。
- 生产 VM：`aa58b09f`、uptime 连续、0 failed；`AIKernel/**`/`sandbox/**` 0 变更；未构建 alpha.10 ISO（`find *alpha.10*` 空）。

## 2. VM/factory 可用项

- 可用：health、windows 枚举/聚焦/关闭、apps 枚举/启动/关闭（虚拟窗口）、theme/壁纸、通知、input type/key、clipboard、stats；19 件 desktop 工具。
- 不可用（如实）：screenshot **503**（无 Playwright）、power **501**、真实进程/真窗口管理器 W84；L1 〈地址末段〉 VM 实况视图禁用。
- factory 真实 .desktop 应用 0；51 件 `virtual=true` catalog 兜底，不启动宿主进程。

## 3. 风险/ISO 前置

- Playwright/chromium 未装：VM 截图 503（B-065）；L1 12/12 仍作截图证据。
- factory 18MB 增量（icons 11MB + wallpapers 6.8MB；B-066）；51 virtual apps（B-067）；systemd User/Protect/IPAddress 需 qemu 首启复核（B-068）；aikdesk UID 998 固定（B-069）。
- **W70**：`w73_factory_refresh.py` EXPECT 仍 alpha.9，W76b 未整跑 refresh（B-070）；ISO 前必须更新 EXPECT md5、VERSION/kernel/grub/initrd、qsmoke alpha/seed166/binary md5，并整跑 refresh。
- 8091 loopback 无鉴权（B-053）；服务以低权 aikdesk 运行，跨用户隔离 W83。
- B-057/B-058 mitigated：factory 打包完成，VM/ISO/qemu 验证前不 closed。

## 4. 证据

- L1：`~/aikernel-longterm/docs/W76B-PACKAGING.md`、`reports/W76b.md`、`fix-w76b/`；`~/mbedtls-trim-evidence/logs/fix-w76b/`（verify-l1.json、real-tools、factory manifest/perms、unit verify、disable/uninstall、ports、l1-demo-12）。
- Windows：`longterm/docs/W76B-PACKAGING.md`、`longterm/reports/W76b.md`、`longterm/fix-w76b/`。
- 主会话：`fix-w76b/main-accept/`（factory verifier、live 12/12、unit toggle、VM/ISO 核对）。

## 5. 下一步

1. soak 结束（2026-10-21T21:25）后：更新 `w73_factory_refresh.py` EXPECT、整跑 refresh、构建 alpha.10 ISO、qemu install/diskboot/content。
2. qemu 必测：`aik-desktop` active、8091 loopback、health 200、screenshot 503、desktop 工具、停用/卸载、state 0700/0600、aikdesk UID。
3. VM 部署 W74+W76+W77 + seed166 + 50 场景/workday + 真实 qwen；桌面 VM 可用项/截图 503 如实记录。
