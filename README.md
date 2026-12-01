# AIKernel — AI 主体接管 Linux 的控制系统

[项目文档](docs/README.md) · [文档规范](docs/documentation-standard.md)
> 当前源码基线 **0.1.0-alpha.17.14.0**（2026-12-01，B6 内核升级后）· 出厂内核 **Linux 6.18.66**（GPL-2.0）· 提交以仓库 HEAD 为准
> 仓库用于审计与构建，保存源码、配方及少量历史同源锚；ISO、完整 rootfs、现场证据与私有凭据由宿主工作区管理。

AIKernel 把 Linux 内核当作被管理对象：AI 通过统一能力总线、租约/确认/审计，
直接感知并改变内核与用户态状态。**AI 是系统的执政者，人是授权者；安全机制防的是
"意图被篡改/注入/伪造"，不是给 AI 的能力设上限。**

**先读这一份**：👉 [`docs/architecture/system/system-architecture.md`](docs/architecture/system/system-architecture.md)
—— 全系统总介绍（三层架构、注册表与出厂控制台工具面、授权及回滚边界）。

## 当前基线

- **版本与内核**：`build/VERSION` 为 `0.1.0-alpha.17.14.0`；出厂内核 Linux 6.18.66
  （B6：27 个 stable / 15,017 提交；overlay 三方合并、patch 167/13 重生成）。
  17.13.2 的双 ISO 是上一交付基线（历史见表）；17.14.0 当前为控制台单 ISO，
  双 ISO 与正式制品表随 B7 出齐。
- **双 ISO**：同一源码提交构建纯控制台版和桌面版，两版共享同一内核、initrd、OCC 与出厂底座。
  **桌面版多出的是前端，不是第二个大脑**：默认启用回环 Web 桌面，另可选安装原生桌面组件；
  B5 起默认桌面由席位进程接同一 OCC（B5 前的自有 AI 面为历史），现状见
  [工程文件树手册 §5](docs/architecture/engineering/source-tree-handbook.md)。17.13.2
  交付件（历史）在宿主工作区的 `artifacts/17.13.2/`，与 `SHA256SUMS`、`ACCEPTANCE.md`、
  `RELEASE-NOTES.md`、`edition-payload-comparison.json` 和 `evidence/` 同放。

**上一交付（17.13.2，历史）**

| 版本 | 大小（字节） | SHA-256 |
|---|---:|---|
| `AIKernel-0.1.0-alpha.17.13.2-x86_64-console.iso` | 477,687,808 | `6d52ce4d1673492d6c488a2d93eaf77da8a16d7fa3c2e72c63f932d0c787aa2d` |
| `AIKernel-0.1.0-alpha.17.13.2-x86_64-desktop.iso` | 530,128,896 | `d3cd29cca3f15d216d8b20ff884f21a3d85ed9b144e5e008b20c1f0b25e7e519` |

- **17.13.2 历史验收**：两版均从空盘安装并以 `EDITION_BOOT_PASS` 结束；控制台版 61 项、桌面版
  66 项断言通过；共享底座逐条比对 7,432 条，差异 0，桌面版独有 1,114 条。
- **17.13.2 历史门禁**：该版发布记录为 `make world` 17/17、`make check` 9/0 + `OCC CHECK PASS`、
  `make test` 8/0（内含 `run_all` 71/0）；顶层 `MANIFEST.sha256` 1,893 条逐件校验 0 失败。
- **内核**：Linux 6.18.66（B6，27 stable / 15,017 提交）。打版脚本按已知 MD5 核对
  `bzImage` 与同树 `softdog.ko`（当前守卫值见 `packaging/factory/refresh.py` 与
  `packaging/iso/build.sh`）。开发构建使用 `kernel/configs/development.config`。

## 最终目录树

| 目录 | 内容 |
|---|---|
| `kernel/` | 内核框架、Linux Agent、overlay、补丁与开发配置；`kernel/apply-overlays.sh` 按清单逐文件复制并校验。 |
| `user/` | 用户态：`ai-runtime/`（OCC 与运行时）、`services/`（aistreamd、aipd、apic、TLS 网关、aikctl）、`sme/`、`console/`、`desktop/`、`input-method/`、`shared/`。 |
| `factory/` | 出厂 rootfs 模板、systemd unit、静态资源和按目标路径编排的锚；不含运行时密钥。 |
| `packaging/` | `factory/` 刷新与清单、`iso/` 双版构建、`initramfs/`、`desktop/` 组件配方。 |
| `build/` | 版本号、发布说明、第三方锁定、出厂溯源与现役工程工具（SBOM、重编对拍、库存、组件打包）。历史打版代次已移入宿主档案。 |
| `third_party/` | mbedTLS、SQLite、linenoise 等上游原样源码、许可证与生成文件。 |
| `tools/` | 树宪章门、能力审计、注册表生成器、可达性探针、mock 模型。 |
| `tests/` | `catalog.tsv` 域清单、`ai-runtime/suite/` 跨模块回归、控制台/桌面/打包域入口。 |
| `docs/` | 架构、台账、计划与归档索引。 |

`kernel/apply-overlays.sh` 从 [overlay 清单](kernel/overlays/MANIFEST.sha256) 逐项复制与校验，
再把框架与内核 Agent 接入干净 Linux 6.18.66 树。顶层 `MANIFEST.sha256` 由 `git ls-files`
对全部普通文件逐件生成，`sha256sum -c` 零失败；`SOURCE-MANIFEST.json` 已退役，
版本、发布说明与这套顶层清单是权威口径。

## 构建与校验

在仓根执行用户态构建与校验：

```bash
make world    # 全部一方用户态件，依赖序串行，逐件产物核对
make check    # 树宪章 + 出厂能力审计（不构建）
make test     # run_all + 六套记忆门禁 + 能力审计，统一汇总
```

前置条件、内核开发构建、出厂前置条件与双版 ISO 打版见 [BUILD.md](BUILD.md)。

## 文档入口

| 目录 | 内容 |
|---|---|
| [architecture](docs/architecture/README.md) | 系统架构、运行时、控制台、桌面协议、记忆、遥测、构建与出厂。 |
| [ledger](docs/ledger/README.md) | 每日台账与历史验收依据。 |
| [plans](docs/plans/README.md) | 控制台、GUI 桌面及带桌面的整机联调。 |
| [misc](docs/misc/README.md) | 归档与已替代材料。 |

仓内 `docs/` 保存随仓交付的技术契约和索引；执行任务书、每日推进、私有验收材料、
制品与证据由宿主工作区维护。宿主工作区同时保留 `artifacts/<version>/` 与证据目录，
仓内不复制这些大件与私有材料。

## 已知限制（如实记录）

- **装机盘默认不带 bpf LSM**（B-105）：光盘引导是 `lsm=ai,bpf`，安装器写入目标盘的 grub 仍是
  `lsm=ai`，装机后 BPF LSM 程序可加载但不生效（工具会告警，不假成功）。
- **contentcheck 的 LSM 断言测错对象**（B-106）：在 `chroot` 里读 `/sys`，读到的是 Live 环境。
- **MCE 埋点在 noinstr 路径调 snprintf**（B-104）：objtool 报警，属既有债。
- **W76 桌面是 Web Demo**：8091 是浏览器演示面，真实 GUI 控制面未做。B5 起由登录席位以用户身份承载，AI 走同一 OCC（只读面），系统 unit 桌面版不 enable。
- **出厂工具可达性**按 [OCC 能力基线](docs/architecture/ai-runtime/occ-capability-baseline.md) 核验。
  旧 B-036 百分比属于旧入口登记口径。
- 尚无产物签名；CI 矩阵已立（G1：11 段 110s）；生产 VM 的 cloud key 需按 B-075 轮换。

## 许可证与来源

- 基础内核：[Linux 6.18.66](https://www.kernel.org/)，GPL-2.0。
- `kernel/`、`user/`、`factory/`、`packaging/` 和 `tests/` 为项目原创代码，
  延续 GPL-2.0，文件头保留 SPDX 标识。
- 第三方 `third_party/mbedtls` 保留上游许可证与目录结构。

## 安全

仓库**不包含任何密钥、密码或 token**。`/root/.aikernel/model.toml`、`/etc/aikernel/api-token`、
VM 备份、ISO、证据目录与 trace 都不入库。安全模型与红线见 [`SECURITY.md`](SECURITY.md)。

## 历史

alpha.10 及更早的发布记录、门禁证据与缺陷账本保存在宿主工作区（不随源码仓库提交）。
本仓库自 alpha.11.0 起作为源码基线；alpha.11.0 / 12.0 / 13.0 三个 tag 已随一次历史清洗
重新指向（见 SECURITY.md 的凭据处理说明）。alpha.17.4 → 17.5 → 17.6 → 17.7 → 17.8 → 17.8.1
为 2026-11 的早期出厂标签链；17.13.2 是上一交付基线；当前源码基线 17.14.0（B6），
其正式制品随 B7 双 ISO 出齐。各版制品按相应发布记录及校验值核对。
