# W76 主会话独立验收结果（桌面能力面 v1）

- 日期：2026-10-20 23:58 +08:00（L1 时间）
- 结论：**W76 通过主会话独立验收**（Web demo 形态）；真 OS 桌面/跨用户隔离/电源后端留 W84/W83。
- 未部署生产 VM；8091 demo 已恢复；W75 最终重跑与 W77 随后进行。

## 1. 独立构建与测试

- `flock ~/aik-build.lock` + `make clean && make -j1`：RC=0，0 warning；主二进制 md5 `9e1178cb2cf66421c77737cab3144af1` 可复现。
- 工具：`tool_count=150`、8 域（新增 desktop 20）；`tool_names_sha256=1bd96543…`；manifest 150/150 ALL PASS；seed 166 PASS。
- 全量 `make test`：RC=0；`test_desktop_tools` **56/0**；`test_lease` 89/0；`test_lease_gate` 98/0；`test_make_deps` ALL PASS。
- 沙箱表仍 7 工具 / 57 命令 / 0 W2，无 `desktop_*`（worker 不能操作宿主桌面）。

## 2. 桌面 12 项独立复跑

`python3 tests/test_w76_desktop.py http://127.0.0.1:8091 fix-w76/main-accept/demo` → **12/12 PASS**：

- 启动应用（虚拟窗口 w-0009）、主题 light→dark、壁纸 aurora→gradient、聚焦 z 3>2、关闭窗口消失、截图 303,673 B/10,453 色、输入 `W76-AI-typed-11809` API+DOM 一致、输入后截图 sha 变化、Backspace/Enter/Ctrl+U、通知 5→6→5、剪贴板 38 字符回读/恢复、清理窗口 0/theme dark/wallpaper gradient。
- 截图 >30KB，颜色数防白屏；`data/desktop.json` 与截图 0600。
- 全程无人类鼠标，AI 通过 `desktop_*` 工具/HTTP 完成。

## 3. 工具/授权

- 20 件：9 读 D0；theme/wallpaper/notifications.send/apps.launch/windows.focus D1；windows.close/apps.close/input.type/input.key/clipboard.set D2；power D3。
- `test_desktop_tools` 56/0：D2 NONE → CONFIRM_REQUIRED 且 0 后端请求；D2 `-y`/显式 D2 放行；D3 NONE/`-y` 确认，D2 租约越界 DENY；D3 lease 后 501 → `E_DESKTOP_HTTP_501`，不伪造成功；非 loopback/非法 id/参数注入/后端不可达结构化拒绝。
- trace/audit 样例含 danger/lease/confirmation；`desktop_windows_close` D2 CONFIRM → ephemeral ALLOW。

## 4. 安全/零变更

- 8091 仅 `127.0.0.1`；`/api/power` 501 unavailable（不执行）；工具拒绝非 loopback URL；无 shell/curl 路径、无任意 JS/命令。
- 卸载：停 demo 后 `ai --help` rc=0、`--lease` fail-closed rc=1、`test_lease_gate` 98/0、`test_desktop_tools` 56/0；demo 已恢复。
- 生产 VM：`ai aa58b09f`、uptime 连续、0 failed；`AIKernel/**` 与 `sandbox/**` 0 变更；未碰 8080/9999/9443/宿主记忆插件。

## 5. 未解风险

- Web demo 虚拟窗口不启动宿主进程；真窗口管理器/会话/电源留 W84。
- 输入注入/截图/剪贴板敏感；8091 loopback 无鉴权，本机任意 uid 可调；跨用户隔离留 W83。
- Playwright/chromium 单点；缺失 503，不伪造；8091 单点停机 → `E_DESKTOP_UNAVAILABLE`；power 未接 logind。
- 工具名用 `desktop_*`（注册表标识符），语义域是 desktop；与文档的 `desktop.*` 写法对应。

## 6. 证据

- L1：`~/aikernel-longterm/reports/W76.md`；`agent/ai/docs/W76-DESKTOP.md`、`W76-MATRIX-PATCH.md`；`fix-w76/`
- 主会话：`fix-w76/main-accept/`（clean build/tests、12-task demo、JSON、截图）
- Windows：`longterm/fix-w76/`（状态/报告/文档/10-task/截图/trace）
- 代码：`~/fix-w48gui/img1/{server.py,static/**}`；`agent/ai/{tools/**,policy/ai_lease.c,tests/test_desktop_tools.c,Makefile}`

## 7. 下一步

1. W75 最终重跑：tools 150/8、desktop 覆盖、G-002/G-015 关闭、G-033 保持开放。
2. W77 本地大脑/离线（W76 已完成，构建文件不再冲突）。
3. soak 结束后：W74 部署 + 50 场景 + workday；W76 桌面工具随 W74 二进制部署（无内核变更）。
