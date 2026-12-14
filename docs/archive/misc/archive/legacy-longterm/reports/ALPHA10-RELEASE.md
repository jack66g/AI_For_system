# alpha.10 交付清单与验证状态（2026-10-21 22:50）

## 1. 交付物

| 项 | 值 |
|---|---|
| ISO | `AIKernel-0.1.0-alpha.10.0-x86_64.iso`，md5 **`ec79615526936eebeca85f937b3d97aa`**，1,939,003,392 B |
| 内核 | 6.18.39 **#59**，bzImage `a50cafa6285bbef0f0a2011923481d8f` |
| Agent | `ai`/`aikernel-shell` **`12ba538ff712ac75964accfc8459521d`**，`--version` = `0.1.0-alpha.10.0` |
| 沙箱 | `aik-sandbox` `2fff618051be53bd6187b96ad11c9206` |
| 注册表 | tools `8c663baf9dc3b75917c6cd61afb8cd16`（150/8/desktop20/names `1bd96543…`）；sandbox `15f2575a49ee129d3985da40f5138d0c`（7/57）；openai `abf96693…`；catalog `deafb37c…` |
| 语料 | seed 166 行 `ea6e3855908ee7a4f06395aa1cf9178b` |
| 桌面 | `/opt/aikdesktop` 70 文件/18MB；server `f09f55a8…`；unit `16744040…`；aikdesk 998；state 0700；model.toml 600 |
| factory tar | `f09d5b3386145f5af45f19a1c9e9154c`，1,896,570,880 B |
| 归档 | alpha.9.0 ISO `db429d11ba3c4c7585581b837eeda377` → `~/archive/iso/` |

## 2. 已验证

- 24h soak **PASS**：288 稳定性/271 telemetry，0 重启/0 failed/0 dmesg/0 dropped/resyncs/predrain，RSS 3820KB 平坦。
- clean build 12ba + 全量 tests **RC=0**（lease 89/0、gate 98/0、desktop 56/0、W77 53/31/18；registry/corpus/make deps PASS）。
- VM 部署（不重启/不 A/B）：tools 150/8/desktop20、sandbox 7/57、seed 166（新增 21）、desktop active/8091 loopback、screenshot 503、power 501、boot_id 未变。
- workday **20/20**、stuck 0、无连续压缩（T08/T11/T14/T18）、T11/T19 通过、P95 21.9s、控制漂移/残留/泄漏 0。
- 50 场景（cloud-first clean，4e80）：M1 48/50、P95 all 26.8s、M5 100%、M3 corrected 98.18%；后修复 B-077（12ba）前 44/44 全过。
- qemu：install **6/6**；contentcheck **全 PASS**（150/20 desktop/seed166/全部 md5/model 600/softdog config/state）；deskcheck 部分（观测 `API_SCREENSHOT=503`，但 AI console/串口时序导致 marker 不完整；VM live 桌面检查全过）。

## 3. 未通过/阻塞（不得宣称全达标）

- **B-079**：cloud API `Insufficient Balance`，50 场景 combo-02 起 failover local；**50/50 门禁被外部余额阻塞**，需充值/换 key 后重跑。
- **B-059**：真实 qwen2.5:1.5b 文本 20/20（100%）但 P95 13.44s >8s；工具 3/15（20%）<10/15 → FAIL；1.5B 不作通用本地大脑。
- **B-068**：qemu deskcheck 自动化未完整（串口是 AI console；已用测试盘 profile 绕过但 marker 仍受时序影响）；VM live 全过，ISO 内容全过。
- B-073（P95 all 风险）、B-078（M3 raw 87–89%）、B-074（离线测试期望）、B-076（local-first 质量）、B-075（key 需轮换）保持 open/mitigated。

## 4. 证据

- `fix-alpha10/{soak-final.txt,build-iso-final-*.log,install.log,diskboot.log,contentcheck-r3.log,deskcheck-r7.log}`
- `fix-alpha10/regression/{50-*,workday-*}`、`fix-alpha10/regression-prep/`
- `fix-w77/qwen-eval-20261021-222725/{qwen-eval.json,route.jsonl}`
- `reports/ALPHA10-PREP.md`、`ALPHA10-FINAL-STATUS.md`、`ALPHA10-CHECKLIST.md`、`ALPHA10-RUNBOOK.md`、`BUGS.md`
