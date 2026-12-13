# W76b 派发词（桌面 demo 打包进 factory/ISO/systemd）

## 背景
W76 的 desktop v1 只在 L1 `~/fix-w48gui/img1` 的 8091 验收；生产 VM/ISO 没有该服务，`desktop_*` 会 `E_DESKTOP_UNAVAILABLE`（B-057/B-058）。W76b 负责把桌面 demo 变成可随 alpha.10 交付的可卸载服务。

## 先读
- `reports/W76.md`、`docs/W76-DESKTOP.md`、`docs/W76-MATRIX-PATCH.md`、`fix-w76/`。
- L1 桌面 demo：`~/fix-w48gui/img1/{server.py,static/**,data/**,theme.json,run.sh,tests/}`。
- factory/ISO：`~/linux-6.18.39` 之外的 `w7i-rootfs`/factory 脚本（`~/aikernel-longterm/harness/w73_factory_refresh.py`、`w73-build-iso.sh`、`w73_make_qsmoke.py`，以及 L1 上实际 factory 路径；先定位）。
- B-057/B-058；MASTER-PLAN §4 W76/W84。

## 目标/交付
1. 把 demo 的 server/static/data/theme 复制到 factory rootfs `/opt/aikdesktop`（或等价路径），**去掉/隔离 L1 专用 VM 隧道**（`127.0.0.1:18761 -> 138:8761`），在 VM 上只提供本地桌面状态；L1 demo 不破坏。
2. 新增 systemd unit `aik-desktop.service`：`127.0.0.1:8091`，root/专用用户，`Restart=on-failure`，可 `disable/stop`；开机自启可配置；不占 8080/9999/9443。
3. 可用性 probe：给 20 件 `desktop_*` 加可选 `probe`（如 `/run/aikdesktop/ready`），服务不在时注册表排除/明确 unavailable；保持 `tool_count=150`、工具名 hash 不变（加 probe 不改 names）。
4. Playwright/chromium：factory/ISO 默认不装（体积/依赖）；screenshot 在 VM 上返回 503 unavailable，W76 的 L1 12/12 仍作为截图证据；若可轻量集成则集成并记录体积。文档明确“VM 截图 W84/可选”。
5. 测试：factory rootfs/chroot 或 qemu 中启动服务，`/api/health` 200、windows/theme/input/clipboard 200、screenshot 503（无 Playwright）；`desktop_*` 工具 loopback 可达；stop/disable 后工具 unavailable；不影响 AI 核心/其他工具。
6. 出包：**soak 期间不构建 ISO/不部署生产 VM**；先准备 factory/service/qemu 测试脚本，soak 结束后由主会话/后续波次构建 alpha.10 ISO + qemu install/diskboot/content。
7. 文档/证据：`docs/W76B-PACKAGING.md`、`reports/W76b.md`、`fix-w76b/`（factory diff、unit、qemu/chroot 日志、md5、卸载测试）。

## 红线
- 不部署/不重启生产 VM（soak 至 2026-10-21T21:25）；不构建 ISO during soak；不碰宿主记忆插件；不打印密钥；不改 W74 lease 核心/W77 local/provider。
- 保持 150 工具/8 域/names hash；desktop 工具名不变；sandbox 表仍 7 件/57 命令/0 W2。
- 卸载桌面服务后 AI 核心/其他工具仍工作。

## 验收
- factory/qemu 中服务启动、8091 loopback、desktop 工具可达；截图 503 如实；卸载/停用测试通过；L1 demo 仍 12/12；无 VM 变更/无 ISO 构建 during soak。
- 报告给出：服务路径/unit、工具 probe、qemu/chroot 结果、VM 可用项/不可用项、ISO 构建前置、未解风险（Playwright/体积/真桌面 W84）。
