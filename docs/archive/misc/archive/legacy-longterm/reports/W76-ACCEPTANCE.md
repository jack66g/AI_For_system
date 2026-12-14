# W76 主会话独立验收清单（桌面能力面 v1）

- 目标：AI 通过一等 `desktop_*` 工具操作 8091 Web demo，不靠 `exec_run curl`，全程无人类鼠标。
- 基线：W74 租约已验收（binary `7174af2f`）；W75 重跑 97 对象/67.0% 语义；W76 新增 desktop 域。
- soak 期间：不部署/不重启生产 VM；8091 demo 可重启后恢复。

## 0. 交付物
- [ ] `tools/tools.json` 新 count（预期 150）/8 域/`desktop_*` 20 工具；`tools.openai.json`、`tool_catalog.txt`、seed 同步
- [ ] `tools/executor.c` desktop channel/工具路由；`tool_registry.c` channel 枚举
- [ ] `policy/ai_lease.c` desktop D0-D3 映射
- [ ] `tests/test_desktop_tools.c` + demo `tests/test_w76_desktop.py`
- [ ] `docs/W76-DESKTOP.md`、`docs/W76-MATRIX-PATCH.md`
- [ ] `reports/W76.md`、`fix-w76/STATUS.md`、10-task JSON/log、截图、trace sample、md5

## 1. 构建/测试
- [ ] `flock` + clean build RC=0、0 warning
- [ ] 全量测试 RC=0（含 `test_desktop_tools`）；0 FAIL（负向用例除外）
- [ ] manifest 按新 count/hash PASS；tool_names hash 与 tools.json 一致
- [ ] `--check`/audit 脚本在 W76 后更新（W75 最终重跑）

## 2. API 与 10 任务
- [ ] `GET /api/windows`、`/api/clipboard`、`/api/screenshot` 200；`POST /api/input` type/key 正常
- [ ] `POST /api/windows/focus|close`、`/api/apps/launch|close` 状态变化可验证
- [ ] 10 任务全过：启动应用、主题、壁纸、聚焦、关闭、截图、输入文本、按键、通知、剪贴板；恢复初始状态
- [ ] 截图 >30KB、sha256/bytes 记录；输入后 DOM/窗口状态变化；关闭后窗口消失
- [ ] 无人类鼠标/无 `exec_run curl` 作为唯一写路径；desktop 工具一等可达

## 3. 授权/安全
- [ ] desktop 读 D0；theme/wallpaper/notif/app launch/focus D1；window/app close/input/clipboard set D2；power D3
- [ ] `-y`（D2 短租约）下 D1 自动、D2 CONFIRM_REQUIRED；D2 lease 放行；D3 需 D3 lease/确认
- [ ] trace 每笔 desktop tool_call 有 danger/lease/status；拒绝有结构化原因
- [ ] 8091 只绑定 127.0.0.1；input 不接受任意 JS/命令；无路径穿越/命令注入
- [ ] 截图/剪贴板敏感数据不写入无关日志；不新增密钥
- [ ] 未改生产 VM/内核/沙箱；8091 已恢复；8080/9999/9443 未触碰

## 4. 可卸载/回归
- [ ] 停止 8091 demo 后 AI 核心/其他工具仍工作；恢复 demo
- [ ] 既有 29 测试不回归；无 desktop 时注册表/工具调用不崩
- [ ] 桌面 demo 不是真 OS 桌面（W84）已在文档登记；Web demo 虚拟窗口不代表宿主进程

## 5. 通过标准
- 10/10 任务、API/截图/输入/窗口/主题/剪贴板可复核；
- D0-D3 分级与 lease gate 正确；无 R/bypass 写桌面；
- 全量测试 PASS/0 warning、manifest 新 count/hash；
- 生产 VM 零变更；
- W75 最终重跑把 DT-03/06、G-002/G-015 更新为 W76 已落地（或明确残余）。

## 6. 未解风险（预期）
- Web demo ≠ 真 OS 桌面（W84）；输入注入/剪贴板/截图隐私；Playwright 依赖；8091 单点；桌面写审计最终结果与 gate/path 顺序（B-049）。
