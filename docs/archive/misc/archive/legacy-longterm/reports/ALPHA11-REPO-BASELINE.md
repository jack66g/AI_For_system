# alpha.11.0 源码仓库基线（2026-10-23）

## 1. 结论

**alpha.11.0 的纯净源码已经进入 GitHub 仓库，工作区/正典树/生产 VM 均完成独立核对。**

- 仓库：<内部仓库地址>
- main：`d118fe787cf28569368dea3312966f7c40e124d4`
- tag：`v0.1.0-alpha.11.0`（annotated `00cf4f6b3e6532eb5f5e5e3886da359289e92931`，peeled `d118fe7`）
- 提交链：`5c66793` 基线 → `bfd7720` 补齐 `agent/Kconfig`/`Makefile` → `d118fe7` LF 规范化/清单修正
- 仓库内容：**1039 tracked**（1033 源文件 + `MANIFEST.sha256` + `SOURCE-MANIFEST.json` + 4 个内部符号链接）；源文件 **45,283,545 B**；**0 ELF**、0 ISO/factory tar/证据、0 敏感文件；最大单文件 <5 MiB
- 完整内核 overlay：**168 文件**（旧仓库只有 10 个，且不完整）
- 新克隆 `sha256sum -c MANIFEST.sha256`：**1033/1033 成功**
- 干净导出构建 + `tests/run_all.sh`：**40/40 PASS**
- 发布内核 19 个独立目标文件重建后与 10/20 原件**逐字节一致**；全量链接 `#59` 成功
- 生产 VM 只读核对：boot_id `be478eca…` 未变、服务 active、binary/API md5 一致、`model.toml` 600、failed=0

## 2. 系统当前状态（未因本次仓库工作变化）

alpha.11.0 发布门禁仍为：

| 项 | 结果 |
|---|---|
| 50 场景 | M1 **50/50**、M3 契约 **100%**、M5 **100%**、P95 all 30.5s / regular 23.7s |
| workday | **20/20**、stuck 0、无连续压缩、T11/T19 PASS |
| Clarify | **23/23**（漏问 0、不必要 0、推荐 3/3、澄清后成功 3/3、avg 0.60） |
| qemu | install 6/6、diskboot 6/6、contentcheck 全 PASS、deskcheck 15/15 |
| 注册表 | 151 工具 / 8 域 / 20 desktop；seed 167；0 未授权 D3/D4 |
| 发布件 | shell `adb71f65`、API `e007a7d9`（v3）、factory `5f26e2bf`、ISO `550c003d` |
| 生产 VM | boot_id `be478eca…` 未变；`aikernel-api`/`aik-desktop`/`ollama` active；failed 0；300 权限正确 |

本次只做源码仓库与 L1 构建树恢复，**未部署、未重启、未改生产 VM**。

## 3. 原仓库差距

- 原 GitHub main：`6f2b78eba462df0f8791ab321ed34339a929f7fb`（v1.5.4，2026-10-04），停在 W13。
- 缺少 W14–W77c 的全部用户态/内核侧演进：lease/D0-D4、审计、desktop、路由/离线、clarify、API v3、151 工具/167 seed 等。
- 旧 `kernel-overlays/` 10 文件清单**不是完整侵入面**：alpha.11.0 有 168 个 overlay 文件，约 80 个上游目标文件引用 AI 符号。
- 旧仓库仍把 `agent/Kconfig`、`agent/Makefile` 等内核接入文件与源码混在一起；本次按“干净源码基线”重新整理。

## 4. 仓库内容

```
AIKernel/            内核侧 AI 子系统（108 个源/文档文件）
agent/               用户态控制台 + 内核接入（Kconfig/Makefile + agent/ai）
kernel-overlays/     168 个完整内核改动 + README + MANIFEST.sha256
.config              alpha.11.0 内核配置
factory/             14 个 systemd 单元、sbin、seed/注册表、配置
desktop/             Web 桌面 demo 源码（wallpapers/icons 属于 UI 资产）
build/               apply-overlays.sh、发布/部署/监控脚本
w6i-tools/           ISO 安装/打包线
docs/                BUILD/SECURITY/CLEANUP-AUDIT
tests/run_all.sh     当前全量测试 runner
```

overlay 分类：arch 11、block 8、drivers 12、fs 20、include 6、init 2、kernel 45、lib 1、mm 27、net 23、samples 5、security 4、virt 1，加顶层 `Makefile`/`Kconfig`/`Kbuild`。

仓库纪律：

- **不包含**二进制、`.o/.a/.cmd`、`__pycache__`、测试可执行文件、ISO、factory tar、rootfs、trace、证据日志、`model.toml`、API token、私钥。
- `agent/ai/tools.json` 等 4 个文件是**指向 `tools/` 的符号链接**，保持单源，不复制实体。
- `.gitattributes` 固定文本 LF；`MANIFEST.sha256` 从 Git index 规范化 blob 生成，避免 Windows CRLF 漂移。
- 旧仓库根目录的 `cmd_session.c`/`ui_common.c` 重复副本已在 W48 删除；`cloud/tls`、`config/certs` 死模块也已不存在。本轮**没有删除任何源码**。

## 5. 验证

### 5.1 干净导出构建（非正典树）

在 `~/aik-repo-build` 从导出树构建：

- `make -j1` RC=0；`aikernel-shell --version` = `0.1.0-alpha.11.0`
- `aik-sandbox` md5 `2fff618051be53bd6187b96ad11c9206`，与发布件一致
- `aikernel-shell` md5 因构建路径/调试信息不同为 `d76106ff…`；源码逐文件 SHA-256 已与正典树核对，不把路径相关 md5 当源码差异

### 5.2 测试（干净导出）

| 项 | 结果 |
|---|---|
| `tests/Makefile` 全量目标 | 35 个测试目标全部编译 |
| `tests/run_all.sh` | **40/40 PASS**（33 C + make deps + 5 Python + audit；`test_sysctl_tools` 非 root 跳过） |
| C 单测 | clarify 121、lease 89、lease_gate 98、w77 53/31/18、desktop 56、trace 75 等，33/33 rc=0 |
| API mock | 33/33 |
| clarify gate | 23/23（asked=3/5、0 漏问/0 不必要、推荐 3/3、post 3/3、avg 0.60） |
| 真 shell API E2E | 21/21 |
| 注册表 | manifest/corpus PASS；`audit_capabilities.py --check` PASS：151/8/20、seed 167、P0=0 |

旧 `run-w48-tests.sh` 对 `test_ask_autocompact`/`test_compact_loop` 报 BUILD-FAIL，原因是它的 `CORE` 源列表没有包含后来新增的 `local/` 依赖；正典树同样复现。当前口径以 `tests/Makefile` + `tests/run_all.sh` 为准（B-091）。`test_sysctl_tools` 需要 root，当前 sudo 非交互不可用。

### 5.3 内核源码恢复验证

- 19 个恢复源文件的独立目标文件重建后与 10/20 发布构建**逐字节一致**（`kernel-object-match.txt`）。
- 6 个恢复文件（blk-throttle、blk-wbt、cfi、kvm irq/vmx/mmu）在当前配置下没有独立 `.o`（composite/disabled），源码 SHA-256 与 9/30 一致；全量编译/链接通过。
- 全量链接 `bzImage #59`；新旧 `System.map` 符号名集合一致，差异仅为版本横幅时间串导致的 `.rodata` 地址 +0x20 后移。
- 发布内核产物已恢复：`vmlinux 4165fca0…`、`bzImage a50cafa6…`、`System.map 9c87bf56…`。
- 正典树复核：shell `adb71f65`、API `e007a7d9`、tools 151、seed 167、mode 000=0、顶层接入齐全。

### 5.4 仓库自检

- 从最终 bundle（commit 与 GitHub main 相同）在 L1 克隆到 `aikernel-repo-alpha11`，`sha256sum -c MANIFEST.sha256` **1033/1033 成功**。
- `build/apply-overlays.sh` 在空目标目录实测：**168/168** 复制并逐文件校验通过（`overlay-apply.txt`）。
- L1 直接 `git clone https://github.com/...` 受 GnuTLS/RPC 网络错误失败（`CLONE_RC=128`），不是仓库内容问题；Windows 端推送成功、`git ls-remote` 的 main/tag 均为 `d118fe7`，bundle 克隆与清单自检通过。
- 远端 `refs/heads/main` 与 `refs/tags/v0.1.0-alpha.11.0^{}` 均为 `d118fe7`。
- 最终 bundle：`work/aik-alpha11-final.bundle`，md5 `56b6337e173e9d580a9c5ef1108d48eb`（完整历史）。

## 6. 事故与恢复（必须记录）

导出过程中，为取得官方 6.18.39 基线，后台执行 `tar -xf linux-6.18.39.tar.xz`；归档根目录与 L1 活动构建树同名（`~/linux-6.18.39`），解压直接写入正典树。已立即终止，但 18,825 个源文件 ctime 被更新，顶层 `Makefile`/`Kconfig` 接入行被覆盖，2 个文件变 mode 000、1 个 AMD 头文件截断。

恢复：

- 以 9/30 项目源码快照 + 官方 pristine 分离目录做全树差异（49 处，含生成/构建产物）。
- 回灌 **29 个项目文件**（26 个 9/30、3 个官方 pristine 截断上游）；其余 9/30 后正常演进的文件保留当前。
- 恢复顶层接入行；重建 19 个对象逐字节一致；全量链接 #59。
- 恢复发布内核产物原始 md5；生产 VM 零改动。
- 全程未删除 `AIKernel/`、`agent/` 或项目源码；未影响 alpha.11.0 的 binary/API/factory/ISO/VM。

根因与防复发（已写入 `evidence/alpha11-repo/incident-recovery.md`）：

1. 解压前必须建专用目录：`mkdir -p ~/pristine-6.18.39 && tar -C ~/pristine-6.18.39 -xf ...`。
2. 先 `tar -tf | head` 核对归档根；必要时 `--strip-components`。
3. 不在活动树路径后台解压；先确认 `pwd`/目标。
4. 每波改动前 `cp -a` 精确 `orig/`（B-043）；W81 把 L1 正典树纳入 git/CI。

## 7. 遗留

| ID | 状态 | 说明 |
|---|---|---|
| B-091 | mitigated | 旧 `run-w48-tests.sh` 源列表过时；用 `tests/run_all.sh` |
| B-092 | mitigated | agent Makefile 缺 `../../.config` 时实际关闭 LOCAL_PROVIDER，standalone 构建需先复制 `.config`；注释与代码不一致待修 |
| B-093 | verified | 本次解压事故，已恢复并验证 |
| B-094 | fixed | CRLF 清单漂移；`.gitattributes` + index 清单修复 |
| B-043 | mitigated | 源码基线 git/tag 已建立；L1 正典树仍未 git 化，逐波 `orig/` 仍需到 W81 CI |
| B-075 | open | cloud key 轮换/secret store |
| B-074 | mitigated | 离线/纯模型双口径期望，交 W79/W82 |
| B-036 | open | 语义全知 70.1%/typed 10.3%，W82 |
| B-059 | open | 真实 qwen1.5B 工具能力 FAIL（占位） |
| W74b | open | B-044/B-049/B-050/B-051 |
| W81 | partial | git/tag/LF/overlay 已完成；CI、密钥管理、可复现 ISO 仍待 |

## 8. 下一步

1. **W77d 本地模型生命周期实现**（manifest/list/hardware → install/benchmark/switch/rollback/remove；D2/D3 lease；benchmark 失败回退云端）。
2. W74b 残余；B-075 key 轮换；B-074 双口径；W81 CI/密钥。
3. beta：W78 内核闭环 → W79 组合/技能/任务类别路由 → W80 混沌/72h → W81–W84。

## 9. 证据

- `longterm/evidence/alpha11-repo/`：`MANIFEST.sha256`、`SOURCE-MANIFEST.json`、`git.txt`、`clean-build.log`、`run_all.log`、`audit.log`、`kernel-object-match.txt`、`recovery-files.tsv`、`full-build-tail.txt`、`release-artifacts.md5`、`clone-manifest-check.txt`、`overlay-apply.txt`、`vm-readonly.txt`、`bundle.md5`、`incident-recovery.md`
- L1：`~/aik-repo-build/`、`~/aik-obj-before/`、`~/aik-recovery-before/`、`~/aik-full-build.log`
- 发布证据：`longterm/evidence/alpha11/`、`reports/ALPHA11-RELEASE.md`
