# AIKernel — AI 主体接管 Linux 的控制系统

[项目文档](../docs/README.md) · [文档规范](../docs/tree/standards/documentation-standard.md)
> 正式交付基线 **0.1.0-alpha.17.15.0 v5**（2026-12-01，B7 双 ISO 与桌面可卸）· 出厂内核 **Linux 6.18.66**（GPL-2.0）· 候选源码以仓库 HEAD 为准
> 仓库用于审计与构建，保存源码、配方及少量历史同源锚；ISO、完整 rootfs、现场证据与私有凭据由宿主工作区管理。

AIKernel 把 Linux 内核当作被管理对象：AI 通过统一能力总线、租约/确认/审计，
直接感知并改变内核与用户态状态。**AI 是系统的执政者，人是授权者；安全机制防的是
"意图被篡改/注入/伪造"，不是给 AI 的能力设上限。**

**先读这一份**：👉 [`docs/design/architecture/system/system-architecture.md`](../docs/design/architecture/system/system-architecture.md)
—— 全系统总介绍（三层架构、注册表与出厂控制台工具面、授权及回滚边界）。

## 正式交付基线

- **版本与内核**：v5 的构建版本为 `0.1.0-alpha.17.15.0`，出厂内核 Linux 6.18.66
  （B6：27 个 stable / 15,017 提交；overlay 三方合并、patch 167/13 重生成）。
  17.15.0（v5 为最终件）是当前交付基线：控制台/桌面双 ISO 同源构建，桌面版的原生、X11、
  X11 运行时与 Web 桌面均为可卸载组件，卸后回文字控制台；桌面版 VGA 门阶段
  走图形登录卡（B7-2），认证后首启指南与 ≤0.6s 入场动画在会话阶段呈现（B7-3）。
  17.14.0 是上一版控制台单 ISO（历史）。正式制品表随 B7-5 落盘宿主 `artifacts/17.15.0/`。
- **双 ISO**：同一源码提交构建纯控制台版和桌面版，两版共享同一内核、initrd、OCC 与出厂底座。
  **桌面版多出的是前端，不是第二个大脑**：预装回环 Web 桌面与可卸载的原生/X11/X11 运行时组件；
  B5 起默认桌面由席位进程接同一 OCC（B5 前的自有 AI 面为历史），现状见
  [工程文件树手册 §5](../docs/tree/source-tree-handbook.md)。17.13.2
  交付件（历史）在宿主工作区的 `artifacts/17.13.2/`，与 `SHA256SUMS`、`ACCEPTANCE.md`、
  `RELEASE-NOTES.md`、`edition-payload-comparison.json` 和 `evidence/` 同放。

**更早交付（17.13.2，历史；上一交付为 17.14.0 控制台单 ISO）**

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

## 18.0 候选版入口

候选版提供行式安装向导、无人值守安装、装机盘 GRUB Recovery 和 ISO Rescue。
首启在 VGA tty1 或串口 ttyS0 设置 admin 密码。从图形登录卡按 `Ctrl+Alt+F2`，
或从 fbterm/OCC 会话按 `Alt+F2`，可在 tty2 用该密码进入 bash。
[装机与救援说明](../docs/design/architecture/console/install-boot-flow.md)

为登录账号配置公钥后，`ssh user@host` 打开普通登录 shell，出厂 root 和首启 admin
的 shell 为 bash。`ssh -t user@host ai` 使用该 SSH 身份进入 OCC TUI，管理员可从
journal 查看 `channel=ssh` 的会话记录。程序化调用使用回环 `/ask`，远程通过 SSH
隧道转发并携带 API Bearer token。[控制台与远程入口](../docs/design/architecture/console/console-entry.md)

## 最终目录树

逐目录职责与文件归属见 [工程文件树手册](../docs/tree/source-tree-handbook.md)；本文件只保留交付基线与入口。

`kernel/apply-overlays.sh` 从 [overlay 清单](kernel/overlays/MANIFEST.sha256) 逐项复制与校验，
再把框架与内核 Agent 接入干净 Linux 6.18.66 树。顶层 `MANIFEST.sha256` 由 `git ls-files`
对全部普通文件逐件生成，`sha256sum -c` 零失败；`SOURCE-MANIFEST.json` 已退役，
版本、发布说明与这套顶层清单是权威口径。

## 构建与校验

在源码仓根（`system/`）执行用户态构建与校验：

```bash
make world    # 全部一方用户态件，依赖序串行，逐件产物核对
make check    # 树宪章 + 出厂能力审计（不构建）
make test     # run_all + 六套记忆门禁 + 能力审计，统一汇总
```

前置条件、内核开发构建、出厂前置条件与双版 ISO 打版见 [BUILD.md](BUILD.md)。

## 文档入口

| 目录 | 内容 |
|---|---|
| [plans](../docs/plans/README.md) | 计划与任务书（主任务书、治理任务书、控制台/GUI/整机联调计划）。 |
| [ledger](../docs/ledger/README.md) | 每日台账、登记表、历史原卷、裁定与门禁日志。 |
| [design](../docs/design/README.md) | 系统架构、运行时、控制台、桌面协议、记忆、遥测、设计稿、决策与构建出厂。 |
| [kernel](../docs/kernel/README.md) | 内核 K 轨变更、接口冻结说明与接口导表。 |
| [tree](../docs/tree/README.md) | 树宪章、源码树手册、工程化规矩、冻结大名单、仓库树索引与文档规范。 |
| [misc](../docs/misc/README.md) | 文档杂项（宣传片脚本与评审等）。 |
| [archive](../docs/archive/README.md) | 冻结与已替代材料、归档总索引。 |
| [CHANGELOG](../docs/kernel/CHANGELOG.md) | 系统变更记录（自 kernel/framework/CHANGELOG.md 移入）。 |

工作区顶层 `docs/`（与源码仓 `system/` 并列）保存技术契约和索引；执行任务书、每日推进、私有验收材料、
制品与证据由宿主工作区维护。宿主工作区同时保留 `artifacts/<version>/` 与证据目录，
仓内不复制这些大件与私有材料。

## 已知限制（如实记录）

- **装机盘默认不带 bpf LSM**（B-105）：光盘引导是 `lsm=ai,bpf`，安装器写入目标盘的 grub 仍是
  `lsm=ai`，装机后 BPF LSM 程序可加载但不生效（工具会告警，不假成功）。
- **contentcheck 的 LSM 断言测错对象**（B-106）：在 `chroot` 里读 `/sys`，读到的是 Live 环境。
- **MCE 埋点在 noinstr 路径调 snprintf**（B-104）：objtool 报警，属既有债。
- **W76 桌面是 Web Demo**：8091 是浏览器演示面；原生桌面组件与 VGA 图形登录卡已随 17.15.0 交付，但仍不是完整桌面环境，真实 GUI 控制面仍在 DSK 任务中。B5 起由登录席位以用户身份承载，AI 走同一 OCC（只读面），系统 unit 桌面版不 enable。
- **出厂工具可达性**按 [OCC 能力基线](../docs/design/architecture/ai-runtime/occ-capability-baseline.md) 核验。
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
为 2026-11 的早期出厂标签链；17.14.0 是上一交付（控制台单 ISO），17.13.2 是
更早交付；当前正式制品为 17.15.0 v5（B7 双 ISO、桌面可卸、图形登录卡与首启指南），
其正式制品随 B7-5 落盘。各版制品按相应发布记录及校验值核对。
