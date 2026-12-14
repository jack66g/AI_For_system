# W75 主会话独立验收清单（草稿）

- 目的：验证“全知/全能”审计不是手写作文，而是可复现、可计数、证据可核。
- 基线：alpha.9.0；130 工具/7 域；桌面 Web demo L1 8091；生产 VM #59。
- 只读：不改生产代码、不重启、不写系统目录、不碰宿主记忆插件。

## 0. 交付物
- [ ] `agent/ai/docs/OBSERVABILITY-MATRIX.md`
- [ ] `agent/ai/docs/CAPABILITY-GAPS.md`
- [ ] `agent/ai/tools/audit_capabilities.py`（只读扫描器）
- [ ] `reports/W75.md`（L1）
- [ ] `fix-w75/`：`STATUS.md`、`audit.json`、`audit.md`、`audit_run1.json`、`audit_run2.json`、`diff.txt`、`probes.log`、`source-hashes-before/after.txt`、`no-write-proof.txt`

## 1. 脚本可复现
- [ ] `python3 agent/ai/tools/audit_capabilities.py --check` rc=0
- [ ] `--json` 输出合法 JSON；`--markdown` 可生成矩阵
- [ ] 连续跑两次，除时间戳/uptime/负载等易变字段外一致（diff 证据）
- [ ] 脚本只读：代码审查无 `O_WRONLY`/写系统路径/`systemctl start|stop|restart`/`apt install`
- [ ] 运行前后 `source-hashes-before/after.txt` 对 `*.c/*.h/Makefile/tools.json` 完全一致

## 2. 计数与覆盖
- [ ] 对象总数、读覆盖数/%、语义覆盖数/%、写覆盖数/% 由脚本输出，报告与 JSON 一致
- [ ] 读覆盖 ≥95%，或未达标对象逐条列出原因（不能只给一个百分比）
- [ ] 语义覆盖单独报数；不得把 `cat`/原始文本冒充 semantic
- [ ] 缺口全部登记，含 P0/P1/P2/P3、现状、建议波次、验收样例
- [ ] 130 工具、7 域、channel/risk 计数与 `tools.json` 一致
- [ ] 注册但无实现/实现与描述不符/缺二进制/永远 unavailable 的清单
- [ ] exec 白名单命令在 L1/VM 的缺失二进制统计，有证据
- [ ] 只有 shell 能做的事、AI 看不到的接口单独列

## 3. 对象覆盖抽查（至少 12 类）
- [ ] 进程/线程/调度/cgroup
- [ ] CPU/内存/PSI/IO
- [ ] 文件/目录/ACL/xattr/磁盘/文件系统/SMART
- [ ] systemd/服务/journal/dmesg/启动 A-B
- [ ] 网络接口/地址/路由/连接/DNS/防火墙
- [ ] 用户/组/会话/sudo/policy/租约（future）
- [ ] 包管理/版本/依赖/更新
- [ ] 硬件 CPU/GPU/温度/电源/传感器
- [ ] 内核 AI `/proc/ai/*`、netlink、KUnit
- [ ] SME region/fact/graph/QA/检索、trace 导出
- [ ] 沙箱列表/状态/产物/限制
- [ ] 桌面应用/窗口/主题/壁纸/输入/截图/剪贴板/通知
- [ ] 时间/NTP、cron/timers、SSH 主机/密钥状态（不读私钥）

## 4. 桌面与记忆专项
- [ ] 8091 只读 API 实测（GET/只读），未改主题/窗口/输入
- [ ] 列出 AI 当前可做的桌面动作与缺口，直接作为 W76 输入
- [ ] SME 只读探测，未写入记忆；列出可读对象/语义化程度
- [ ] trace 只读分析，列出可导出字段与缺口

## 5. 零变更证明
- [ ] 生产源码哈希前后一致（只允许 docs/script/report/evidence 新增）
- [ ] VM `uptime` 连续、`systemctl --failed` 0、无重启/部署
- [ ] 未改 `/etc`、`/var`、systemd、包管理
- [ ] 未访问 Windows 宿主「记忆插件」
- [ ] 证据/报告无密码/API key/令牌

## 6. 通过标准
- 脚本可复现、计数自洽、证据逐行可核；
- 读覆盖 ≥95% 或缺口有明确原因；
- 缺口清单可直接驱动 W76/W82；
- 生产代码与生产 VM 零变更；
- 主会话抽查至少 10 行矩阵，按证据命令复现一致。
