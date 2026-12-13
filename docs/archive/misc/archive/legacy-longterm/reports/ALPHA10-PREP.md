# alpha.10 soak-safe 出包准备（2026-10-21 10:45；21:30 更新）

> 本报告记录 24h soak 结束前的准备工作与随后的收口/部署结果。
> **soak 已结束，生产 VM 已部署 alpha.10 userland；ISO 仍未构建。**

## 0. 执行更新（22:35）

- 最终 soak：**288 稳定性/271 telemetry，0 重启/0 failed/0 dmesg/0 dropped/resyncs/predrain，RSS 3820KB 平坦；PASS**；B-035 verified。
- VM 部署（21:25，不重启/不 A/B；22:07 更新 B-077 hotfix）：`12ba538f`、tools 150/8/desktop20、sandbox 7/57、seed 166（新增 21 条）、desktop active/loopback、screenshot503/power501；`/health`200、`/tools`150；boot_id 未变；备份 `~t/aik-alpha10-backup-20261021T132516`。
- workday：**20/20**、stuck 0、无连续压缩（T08/T11/T14/T18）、T11/T19 通过、P95 21.9s、控制漂移/残留/泄漏 0。
- **50 场景首轮 cloud-first（clean，4e80）**：M1 48/50、P95 all 26.8s、M5 100%、M3 corrected 98.18%（raw/excl 87.23%，30/35 同轮纠正）；失败 sb-04（B-077）、rob-04（B-074）。
- **B-077 hotfix 后（12ba）**：sb-01 单场景 **pass**；50 复跑前 **44/44 全过**（含 sb-01/sb-04/rob-04）；combo-02 起 cloud API **Insufficient Balance**（B-079），failover local 后 combo-01/02/03 失败、P95 45.2s。**50/50 门禁被外部余额阻塞，不能宣称通过。**
- **B-074/B-076/B-075**：离线测试期望、local-first 质量、VM 明文 key（已 600，需轮换）；详见 `reports/ALPHA10-LOCAL-FIRST-FINDING.md`、`ALPHA10-FINAL-STATUS.md`。

## 1. soak 中间态

- `soak_report.py 2026-10-20T21:25:00`（2026-10-21T10:24 运行）：**PASS**
- 156 稳定性样本、139 telemetry 样本
- 0 重启、0 failed unit、0 dmesg WARN/BUG/OOM
- telemetry max dropped/resyncs/predrain_dropped = 0/0/0
- RSS min/max = 3820/3820 KB（平坦）
- 2026-10-21T10:36 复核：159 稳定性/141 telemetry，仍 **PASS**（0 重启/failed/dmesg/dropped）。
- 窗口结束后仍需最终重跑并结项 B-035。

## 2. W73 出包脚本（已改，未构建 ISO）

| 文件 | md5 | 变更 |
|---|---|---|
| `~/aikernel-longterm/w73_factory_refresh.py` | `d81d9fbc704203e4b9347bb24dd3c2b0` | EXPECT alpha.10（binary `12ba538f`）；备份目录 `factory-pre-alpha10`；版本串 alpha.10.0；150 工具/8 域/names sha/20 desktop/166 seed 断言；桌面 bundle/unit 存在断言；model.toml chmod 600 |
| `~/aikernel-longterm/w73-build-iso.sh` | `af1f7aaa64d7d62789678203c398198f` | `VERSION=0.1.0-alpha.10.0`；initrd md5 `e826546c…`；grub 10.0；tar 内 motd/tools 150/desktop server/unit/shell `12ba538f` 断言 |
| `~/aikernel-longterm/w73_make_qsmoke.py` | `ffa5171ea60103fc292cc5cb0a4c134d` | 从 W61 生成 alpha.10 qsmoke；新 md5/seed166/150 工具；新增 `deskcheck` 阶段；model_mode 600；不嵌入 sudo 密码 |
| `~/mbedtls-trim-evidence/logs/fix-alpha10/qsmoke-alpha10.py` | `8c5517fa7444419aee98a57ca0d5d32d` | 生成物；`py_compile` 通过 |

qsmoke alpha.10 新增断言：
- install：安装器/softdog/BIOS/UEFI/powerdown；
- diskboot：#59、softdog、motd alpha.10.0、onboarding；
- deskcheck：`aik-desktop` active/enabled、8091 仅 loopback、health 200、screenshot **503**、power **501**、state 0700/aikdesk、UID 998、停用后端口关闭且 AI 核心可用、重新启用；
- contentcheck：150 工具/8 域/20 desktop、binaries/tools/openai/sandbox/seed/catalog/upgrade/desktop server/unit md5、seed166 全 JSON 合法、state 700/998、softdog/#59。

## 3. B-071 版本串修正与 clean build（10:33）

发现 `ai --version` 仍报 `0.1.0-alpha.8.0`（W65 起未随发行版 bump）。修正 `shell/aikernel_main.c` 的 `AIKERNEL_SHELL_VERSION` 为 `0.1.0-alpha.10.0`，备份原文件后 clean build：

- `flock ~/aik-build.lock -c 'make clean && make -j1'`：RC=0（仅静态 glibc `getaddrinfo` 已知警告）
- 新 binary `ai`/`aikernel-shell`：`12ba538ff712ac75964accfc8459521d`
- `./aikernel-shell --version`：`ai (AIKernel Shell) 0.1.0-alpha.10.0`
- `aik-sandbox` 保持 `2fff6180`
- 全量 `make -C tests clean && make test`：RC=0；lease 89/0、lease_gate 98/0、desktop 56/0、W77 route 53/0/offline 31/0/gate 18/0、registry manifest ALL PASS、corpus PASS、make deps ALL PASS
- 冒烟：shell `exit` rc=0；坏 tools rc=1 fail-closed；坏 lease rc=1 fail-closed
- 证据：`fix-alpha10/build-alpha10-version.log`、`tests-alpha10.log`、`aikernel_main.c.pre-alpha10`、`aikernel-shell.f4c21163`（旧件备份）

## 4. factory refresh（10:27 首跑；10:35 版串修正后 r2，RC=0）

预检 `alpha10_preflight_factory.py`（md5 `16e03c529c9c70a223e3b5fc72644f7b`）全 PASS 后整跑：

| 项 | 值 |
|---|---|
| ai/aikernel-shell | `12ba538ff712ac75964accfc8459521d`（`--version` alpha.10.0） |
| tools.json（share 与 /etc） | `8c663baf9dc3b75917c6cd61afb8cd16`（150/8/names `1bd96543…`/desktop20） |
| tools-sandbox | `15f2575a49ee129d3985da40f5138d0c`（7/57） |
| tools.openai | `abf966931d2f64f255aa202033ca84de` |
| seed | `ea6e3855908ee7a4f06395aa1cf9178b`（166 行） |
| tool_catalog | `deafb37c699caf0f0b92405dc3090927` |
| desktop server/unit | `f09f55a8…` / `16744040…`，70 文件/18MB，与 `~/aikernel-longterm/desktop` diff 为空 |
| motd/README/grub | `0.1.0-alpha.10.0` |
| model.toml | `600 root:root`，无 cloud key（出厂） |
| 回滚快照 | `~/w73-backup/factory-pre-alpha10`（旧 ai `aa58b09f`、tools `a44f4045`、seed `f48f8fc…` 等） |

独立复核：factory 目标文件 md5 全一致；unit enable symlink 存在；ctx_len 32768；无 VM 变更。

## 5. 生产 VM 基线与部署准备（未执行）

VM 仍 alpha.9.0，实测：
- ai/shell `aa58b09f`、tools `a44f4045`、sandbox `e7f909d6`、openai `cdc362ed`、catalog `ec322381`、seed 145 `f48f8fc…`
- API `127.0.0.1:8761`（Bearer 鉴权），`/tools` 130；`/health` 200
- 无 `/opt/aikdesktop`、无 `aik-desktop.service`、无 aikdesk 用户；UID/GID 998 空闲
- Playwright 缺失 → 桌面截图应 503
- boot_id `be478eca-3d85-4d2a-afc7-d247c0fab8e1`，未重启

已准备（**未运行**）：
- `longterm/harness/deploy_alpha10_vm.sh`：宿主中转 L1→本机→VM，逐件 md5（binary 期望 `12ba538f`）；`--post-soak` + L1 时钟双闸门；拒绝 soak 期执行。
- `longterm/harness/deploy_alpha10_vm_remote.sh`：备份 12 件旧文件 + passwd/group/shadow；安装 userland/tools/seed/desktop；`systemctl start sme-seed`；restart `aikernel-api`（不重启 VM）；核 150 工具/20 desktop/health200/screenshot503/power501/loopback/state/UID/boot_id/failed=0；失败打印回滚目录。

## 6. 并行准备（均通过主会话独立复核）

- **qwen 真实评测运行器**：`~/aikernel-longterm/fix-w77/eval/qwen_eval.py` md5 `5994a0e0…`，README `b0474023…`；`--prepare-only` 主会话复跑 **18/18 PASS**，`--self-test` **39/39 PASS**；`--run --post-soak` 在 soak 截止前拒绝（rc=2，0 模型请求）；11434 未监听、无 ollama 进程；20 文本 + 15 工具任务，工具门槛只计“期望工具”，防止 `memory_search` 刷分。发现 B-072：原计划缺 `[models.local]` 且 7/20 文本、12/15 工具会被离线意图拦截，harness 已补配置并在评测时设 `AIKERNEL_OFFLINE_INTENTS=0`。详见 `reports/W77-QWEN-PREP-ACCEPTANCE.md`。
- **50 场景/workday 运行器**：`~/aikernel-longterm/alpha10-prep/regression/run_alpha10_regression.sh` md5 `05962bae…`；主会话 `--dry-run` rc=0（55 OK/0 FAIL，AI calls 0/VM writes 0/leases 0）；`--run-50`/`--run-workday` 在 soak 前均 rc=2 拒绝；`--check` 无证据时 FAIL 且不伪造；基线已改为 final50/workday2，门禁 M1 50/50、M5 100%、M3 effective ≥98%、P95 all ≤30s。B-073：final50 P95 all 32.5s 已超 30s，50 场景必须按 all 口径验收。详见 `reports/ALPHA10-REGRESSION-PREP-ACCEPTANCE.md`。

## 7. soak 后顺序

1. 21:25 后跑最终 soak_report，结项 B-035。
2. 部署 VM（上述脚本）：binary/tools/seed/desktop，restart API，不重启 VM。
3. 50 场景 + 20 轮 workday（`-y` D2，perm-03 预期 D3 拒绝）。
4. 真实 qwen 评测（L1 ollama，非生产 VM）。
5. 构建 alpha.10 ISO + qemu install/diskboot/deskcheck/content 四件套；归档 alpha.9.0；更新 FINAL-REPORT/BUGS/MASTER-PLAN。
6. 回归不通过前不开 beta。

## 8. 保留风险

- B-057/B-058 仍 mitigated，ISO/qemu/VM 首启后才 closed。
- B-059 真实 qwen 未跑；当前 P95 108.6ms 是 mock。
- B-071 已 verified：版串 alpha.10.0，binary `12ba538f`，全量测试 RC=0；后续任何源码改动都必须重新构建并更新 md5 链。
- B-068 unit 安全属性需 qemu 首启复核。
- B-053 8091 无鉴权；B-065 VM 截图 503；B-056 power 501。
- B-044/B-049/B-050/B-051 W74b 残余。
