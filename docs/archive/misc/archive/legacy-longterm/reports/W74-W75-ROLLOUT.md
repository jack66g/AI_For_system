# W74/W75 验收后滚动计划（soak 期间准备）

## 当前约束
- 24h soak：2026-10-20T21:25:00 +08 起，至 2026-10-21T21:25:00；采集器 300s，另加 telemetry_collect.py 读 `/proc/ai/status`。
- soak 期间：L1 可构建/测试；生产 VM 不部署、不重启；W74 不碰内核/沙箱；W75 只读。
- 生产 VM 当前：内核 #59，`ai aa58b09f`，tools `a44f4045`，`aik-sandbox 2fff6180`。

## 阶段 A：soak 结束（2026-10-21T21:25 后）
1. 生成最终 soak 报告：`soak_report.py 2026-10-20T21:25:00`；核对
   - 0 reboot / 0 failed / 0 dmesg WARN/BUG/OOM；
   - RSS 斜率 <5MB/h；
   - telemetry max dropped/resyncs/predrain_dropped = 0；
   - 采集缺口（collector_error/采样间隔）说明。
2. 把 stability.jsonl、telemetry.jsonl、报告摘要拉回 Windows `longterm/reports/`（只拉证据，不拉密钥）。
3. 更新 BUGS B-035 状态（in progress → verified 或 open with reason）。

## 阶段 B：W74 部署前
1. 主会话完成 `W74-ACCEPTANCE.md` 全部关键项；子智能体自测不能替代。
2. 生产 VM 备份：`/usr/local/bin/ai`、`aikernel-shell`、`tools.json`、`tools-sandbox.json`、`/etc/aikernel/policy.conf`；记录 md5。
3. 新二进制先在 L1 以非 root 用户跑：
   - `ai --help`、`--lease` 失败关闭、`-y` D2/D3 探针；
   - 全量 C tests；
   - 无 lease 的只读/D1 会话不回归。
4. 不部署内核；不改 GRUB；不做 A/B（W74 是用户态变更）。

## 阶段 C：部署 + 回归（soak 结束后）
1. 安装 W74+W76（+W77）新 `ai`/`aikernel-shell` + `tools.json` 150/8 + `tools-sandbox.json` 7/57 + `tool_catalog.txt` + `sme-seed-w51.jsonl`/`sme-seed.jsonl` 166 到 VM `/usr/local/bin`、`/usr/local/share/aikernel`；全部先备份。无内核/A-B 变更。
2. **seed 部署**：VM `sme-seed.service` 的 canonical 文件是 `/usr/local/share/aikernel/sme-seed.jsonl`（当前 145 行）；覆盖为 166 行后 `systemctl start sme-seed.service`（oneshot，差量导入、幂等），检查 `/tmp/sme-seed.log` 的 `seed/existing/missing/done`。不重启 VM。
3. **服务**：`aikernel-api` 是 Python 服务（ExecStart `/usr/bin/python3 /usr/local/sbin/aikernel-api`），读 `tools.json`；部署后 `systemctl restart aikernel-api` 让它加载 150 工具。桌面 W76b 另加 `aik-desktop.service`（127.0.0.1:8091）。不重启 VM。
4. 50 场景：`agent/ai/tests/usage/run_usage.py` + `scenarios.json`，仍用 `-y` D2；M1 50/50、M5 100%、M3 有效 ≥98%、P95 ≤30s；与 alpha.9.0 对比。**不发全局 D3 lease**（唯一 host python3 是 perm-03 拒绝用例，D3 CONFIRM_REQUIRED 符合预期）；**50 场景不包含 desktop**；W76 桌面 12/12 已在 L1 8091 验收。
5. **W76 桌面部署边界**：`desktop_*` 只连 `127.0.0.1:8091`；生产 VM 未运行 demo，部署后 VM 上 desktop 工具会 `E_DESKTOP_UNAVAILABLE`（B-057）。要么把 demo 部署到 VM（Python/Playwright 依赖，截图可能 503），要么等 W84 系统桌面；不要宣称 VM 上桌面已可用。
6. 20 轮 workday：0 卡死、无连续压缩、恢复保留 ≥2 轮、上下文回忆通过。
7. 授权专项：D2+ 100% lease/确认；0 未授权 D3/D4；`-y` 不绕过 D3/D4；worker D2+ 0 放行。
8. 沙箱 99/99 + 10×3 并发抽跑（W74/W76 不应影响沙箱，但 gate 改动需复核）。
9. 若不达标：恢复备份，BUGS 登记，W74b 修复；不进入 alpha.10。

## 阶段 D：文档与版本
1. `reports/W74.md`、`W75.md` 定稿；`BUGS.md` 更新；`MASTER-PLAN.md` §2 基线/§5 租约模型按实际实现修订。
2. W75 矩阵/gap 作为 W76/W82 输入；W76 只做 desktop v1，不扩到 W84。
3. alpha.10 出包条件：W74+W75+W76+W77 完成，**W76b 桌面 demo 打包进 factory/ISO/systemd（否则 desktop v1 仅 L1）**，72h soak 基线，50 场景回归；W78+ 进 beta。
4. ISO 构建不在 soak 期间做；出包后 qemu install/diskboot/deskcheck/content 四件套 + md5 + MANIFEST。
   - **2026-10-21 10:35 已完成 soak-safe 前置**：`w73_factory_refresh.py` EXPECT/版本串改 alpha.10 并整跑 RC=0；B-071 版串修正后 clean build 新 binary `12ba538f`（`--version` alpha.10.0），全量 tests RC=0；factory 独立复核 binary `12ba538f`/tools `8c663baf`/sandbox `15f2575a`/seed `ea6e3855`/desktop 70 文件；`w73-build-iso.sh` 已改 `0.1.0-alpha.10.0` + initrd/binary/desktop/tools 断言；qsmoke 生成器新增 `deskcheck`。ISO 仍未构建。
5. W76b：把 `~/fix-w48gui/img1` 的 server/static/data 复制到 factory `/opt/aikdesktop`，加 systemd service（127.0.0.1:8091，可卸载）；Playwright/chromium 可选，缺失时 screenshot 503；qemu/VM 10 任务复核。

## 回滚
- 用户态：恢复备份二进制/注册表，重启相关服务；无需 A/B。
- 租约策略若导致自主性下降：用任务级 D2/D3 lease，不退回到每步确认；不改宪法。
- 任何回滚都写 trace/audit 和报告。
