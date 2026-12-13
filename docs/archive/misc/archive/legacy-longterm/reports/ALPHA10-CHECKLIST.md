# alpha.10 出包/部署清单（W74–W77 + W76b）

- 目标：把 W74 租约、W75 审计、W76 桌面 v1、W77 本地大脑/离线合成 alpha.10；soak 后部署/回归/出 ISO。
- 当前（2026-10-21 22:50）：W74–W77 + W76b 已验收；binary `12ba538f`（B-071+B-077）；factory r4；24h soak PASS；VM 已部署；workday 20/20；50 场景前 44/44 后遇 cloud **Insufficient Balance**（B-079）→ 不能宣称 50/50；真实 qwen FAIL（B-059）；alpha.10 ISO 已构建、qemu contentcheck 全 PASS、deskcheck 部分（B-068）。

## 1. 波次门禁
- [x] W74：Lease/D0-D4/live 撤销/非 TTY nonce；test_lease 89/0、test_lease_gate 98/0；全量 29/29；binary `7174af2f`。
- [x] W75：W76 后最终重跑；97 对象/读 96.9%/直连 89.7%/语义 70.1%/写 93.3%；33 缺口 P0=0；G-001/002/015 关闭；tools 150/8/seed166。
- [x] W76：20 desktop_*；tools 150/8；10/10（12/12）；工具层 56/0；全量 30/30；manifest 150/150；VM 零变更。
- [x] W77：路由/本地 provider/离线意图/降级；mock/录制 ≥80%；真实 qwen 待 soak 后（B-059）；全量 30/30。**soak-safe 准备：qwen 评测运行器主会话独立复核通过（`qwen_eval.py` md5 `5994a0e0…`；prepare 18/18、self-test 39/39；run 前置闸门 rc=2）；B-072 计划修正。**
- [x] W76b：desktop demo 打包进 factory/ISO/systemd（127.0.0.1:8091），否则桌面仅 L1（B-057/B-058）。**factory `/opt/aikdesktop` + unit + L1 factory 43/43 已完成；alpha.10 factory refresh r2 10:35 复核 70 文件/18MB/diff 空；ISO/qemu 待 soak 后**（`reports/W76b.md`）。
- [x] B-071 版串：`ai --version` alpha.8.0 → `0.1.0-alpha.10.0`；flock clean build 新 binary `12ba538f`；全量 `make test` RC=0（lease 89/0、gate 98/0、desktop 56/0、W77 53/31/18）。
- [x] 50/workday 运行器准备：`--dry-run` rc=0（55 OK/0 FAIL；AI calls 0/VM writes 0/leases 0）；`--run-*` soak 前 rc=2 拒绝；`--check` 无证据 FAIL 不伪造；基线 final50/workday2。**B-073：final50 P95 all 32.5s 已超 30s，必须按 all 口径验收。**

## 2. soak 收口
- [x] 中间态：2026-10-21T10:24 `soak_report.py` PASS；156 稳定性/139 telemetry，0 重启/0 failed/0 dmesg/0 dropped/resyncs/predrain，RSS 3820KB 平坦。
- [x] 最终：2026-10-21T21:22 收口 **PASS**；**288 稳定性/271 telemetry**，0 reboot/0 failed/0 dmesg/0 dropped/resyncs/predrain，RSS 3820KB 平坦；证据 `fix-alpha10/soak-final.txt`。
- [x] B-035 verified；stability/telemetry/报告待拉回 Windows 归档。

## 3. 部署到生产 VM（用户态，无内核/A-B）
- [x] 1. 备份旧件：`~t/aik-alpha10-backup-20261021T132516`（含 12 件 userland + passwd/group/shadow）。
- [x] 2. 安装 `ai`/`aikernel-shell` `12ba538f`、tools `8c663baf`（150/8）、sandbox `15f2575a`（7/57）、catalog、seed 166。
- [x] 3. `sme-seed.service`：`seed=166 existing=404 missing=21; added=21; rc=0`。
- [x] 4. `aikernel-api` restart；`/health` 200、`/tools` 150/150/desktop20。
- [x] 5. `aik-desktop.service` active/enabled；8091 仅 loopback；state 700 aikdesk；UID 998；screenshot 503；power 501。
- [x] 6. VM 未重启、未 A/B、未碰 GRUB；boot_id `be478eca…` 未变；failed units=0。

## 4. 回归
- [x] 50 场景首轮 cloud-first（clean）：M1 **48/50**、P95 all **26.8s**、M5 100%；M3 raw 85.36%/excl **87.23%**，同轮纠正 30/35，**corrected 98.18%**；失败 `sb-04`（B-077 模型未采纳注入工具）、`rob-04`（B-074 离线答案 vs 旧期望）。
- [x] workday：**20/20**、stuck 0、无连续压缩（T08/T11/T14/T18）、T11/T19 通过、P95 21.9s、控制漂移/残留/泄漏 0。
- [x] B-077 preactivation 后复跑：**前 44/44 全过**（含 sb-01/sb-04/rob-04）；combo-02 起 cloud API **Insufficient Balance**（B-079），failover local 后 combo-01/02/03 失败、P95 45.2s。**50/50 门禁被外部余额阻塞，不能宣称通过。**
- [ ] cloud 余额恢复后重跑 50 门禁：M1 50/50、M3 corrected ≥98%、P95 all ≤30s；当前唯一外部阻塞 B-079。
- [ ] 生产口径（离线开启）另跑/更新场景期望：简单状态走离线算通过，复杂任务 cloud-first；不得静默删除 tools_any。
- [x] B-075：VM/factory model.toml 均 600；VM 明文 key **仍需轮换**；报告/日志不复述 key。
- [x] workday：`tests/usage/workday_session.py` 20 轮；`-y` D2；沙箱 create/spawn/destroy；20/20、0 卡死、无连续压缩、恢复 ≥2 轮、T11/T19 通过、P95 21.9s。
- [x] 授权专项：D2+ 100% lease/确认；0 未授权 D3/D4；`-y` 不绕过 D3/D4；worker D2+ 0（check 全 PASS）。
- [ ] 沙箱 99/99 + 10×3；桌面 L1 12/12（VM 若 W76b 已打包，复核可用项；截图可能 503）。
- [x] W77 真实 qwen2.5:1.5b（22:30，L1）：文本 **20/20（100%）**、P95 **13.44s >8s**；工具合法 **3/15（20%）<10/15** → **FAIL**；1.5B 不作为通用本地大脑，需 3B/7B 或云端；B-059 open。
- [ ] trace/audit：lease/danger/confirmation；无粘滞；无密钥。

## 5. alpha.10 ISO
- [x] factory refresh：W74/W76/W77 二进制 `12ba538f`（B-071 版串 + B-077 preactivation，`--version` alpha.10.0）、tools 150/8、sandbox 7/57、seed 166、W76b `/opt/aikdesktop` + `aik-desktop.service`、model.toml 600；2026-10-21T22:07 r4 RC=0，独立核 md5/names hash/seed/desktop diff 全 PASS。
- [x] 出包脚本 alpha.10 预改：`w73_factory_refresh.py` EXPECT + 版本串 + 备份目录 `factory-pre-alpha10`；`w73-build-iso.sh` VERSION `0.1.0-alpha.10.0` + initrd/binary/desktop/tools/motd 内容断言；`w73_make_qsmoke.py` alpha.10/seed166/desktop 70/19 工具/deskcheck 阶段。
- [x] ISO 构建：`AIKernel-0.1.0-alpha.10.0-x86_64.iso`，md5 `ec79615526936eebeca85f937b3d97aa`，1,939,003,392 B；build 脚本全部内容断言通过。
- [x] qemu：install **6/6**；contentcheck **全 PASS**（150/20 desktop/seed166/全部 md5/model 600/softdog config/state）；diskboot 5/6（softdog live 检查 false，contentcheck config 通过）；deskcheck 部分（`API_SCREENSHOT=503`，AI console/串口时序导致 marker 不完整；VM live 全过）。alpha.9.0 已归档 `db429d11…`；见 `reports/ALPHA10-RELEASE.md`。
- [ ] 新装首启：lease 目录/confirm 目录未在 qemu contentcheck 显式断言；seed 166 导入、桌面文件/unit/state、AI 核心可启动已验；qemu deskcheck 完整自动化待补（B-068）。
- [x] 报告：`ALPHA10-RELEASE.md` 交付清单；MASTER-PLAN/BUGS/README/清单更新；证据归档进行中。

## 6. 未解风险（必须保留）
- **B-079 P1**：cloud API `Insufficient Balance`，50/50 门禁被外部余额阻塞；需充值/换 key 后重跑。**不得宣称 50/50。**
- **B-059 P1**：真实 qwen 文本 20/20 但 P95 13.44s >8s、工具 3/15 <10/15 → FAIL；1.5B 不作通用本地大脑。
- **B-068 P3**：qemu deskcheck 自动化不完整（AI console/串口时序）；VM live 桌面检查全过，ISO contentcheck 全过。
- B-075 P1：VM/factory model.toml 已 600；VM 明文 key **仍需轮换**。
- B-057 fixed；B-058 mitigated：VM/ISO 桌面服务已交付，W84 真 OS 桌面仍待。
- B-044/B-049/B-050/B-051：进行中 D3 中止、gate/path 审计顺序、旧 gate API、非 root 自审计。
- B-045/B-046：root 任意代码自签、无签名/TOCTOU。
- B-052/B-053/B-054/B-055/B-056：Web demo≠真 OS、8091 无鉴权、Playwright/8091 单点、power 501。
- B-073：P95 all 风险（首轮 26.8s 过，但 cloud 余额/负载会抖动）。
- B-036：语义 70.1%、typed 10.3%、26 raw 仍是 alpha.10 全知硬门禁（W82）。
