# AIKernel — AI 主体接管 Linux 的控制系统


[项目文档](docs/README.md) · [文档规范](docs/documentation-standard.md)
> 已出厂版本 **0.1.0-alpha.17.11.1**（2026-11-24）· 出厂内核 **Linux 6.18.39 #82**（GPL-2.0）
> 仓库用于审计与构建，保存源码、配方及少量历史同源锚，ISO、完整 rootfs、现场证据与私有凭据在仓外管理。

AIKernel 把 Linux 内核当作被管理对象：AI 通过统一能力总线、租约/确认/审计，
直接感知并改变内核与用户态状态。**AI 是系统的执政者，人是授权者；安全机制防的是
"意图被篡改/注入/伪造"，不是给 AI 的能力设上限。**

**先读这一份**：👉 [`SYSTEM-ARCHITECTURE.md`](docs/architecture/system/system-architecture.md) —— 全系统总介绍
（三层架构、注册表与出厂控制台工具面、授权及回滚边界）。

## 已出厂基线与源码

- **17.11.1 制品**由 `b436d06` 刷新出厂树。ISO 为 495,915,008 字节，MD5 为
  `e89fc0a4e9853cb36c74ead239e3e43c`。QEMU 首启、root 电池、二次开机管理员和存量机
  四章分别通过 8/8、28/28、11/11、13/13。142 的整盘验收为部分通过。
- **出厂内核 #82** 沿用 Linux 6.18.39。打版脚本按已知 MD5 核对 `bzImage` 与同树的
  `softdog.ko`。仓根 `.config` 可供开发构建，#82 的可复现构建待补。
- **出厂控制台**使用 occ TUI。旧 shell 的 `agent/ai/tools/tools.json` 登记 237 个工具、
  27 个通道。出厂 occ 的能力审计列出默认配置下的 10 个工具，含出厂置位的网络配置工具。
  按身份、沙箱视图和运行态划分的实测边界见 [OCC 能力基线](docs/architecture/ai-runtime/occ-capability-baseline.md)。
- **后续源码**加入了双席位按认证身份启动、空闲重绘修复、记忆服务更新和出厂清单审计。
  11-25 的源码快照 `76a922e` 已验 `make test` 8/0（其中 `run_all` 71/0）与
  `make check` 9/0 加 OCC 能力审计。17.11.1 的镜像制品仍按该版发布说明核对。
  [构建与验证](BUILD.md) · [17.11.1 发布说明](build/RELEASE-NOTES.txt)

## 已知限制（如实记录）

- **装机盘默认不带 bpf LSM**（B-105）：光盘引导是 `lsm=ai,bpf`，安装器写入目标盘的 grub 仍是
  `lsm=ai`，装机后 BPF LSM 程序可加载但不生效（工具会告警，不假成功）。
- **contentcheck 的 LSM 断言测错对象**（B-106）：在 `chroot` 里读 `/sys`，读到的是 Live 环境。
- **MCE 埋点在 noinstr 路径调 snprintf**（B-104）：objtool 报警，属既有债。
- **W76 桌面是 Web Demo**：8091 是浏览器演示面，真实 GUI 控制面未做。
- **出厂工具可达性**按 [OCC 能力基线](docs/architecture/ai-runtime/occ-capability-baseline.md) 核验。
  旧 B-036 百分比属于旧入口登记口径。
- 尚无产物签名；CI 矩阵已立（G1：11 段 110s）；生产 VM 的 cloud key 需按 B-075 轮换。

## 仓库结构

```
SYSTEM-ARCHITECTURE.md  系统导览（三层架构、能力面与边界）
BUILD.md                从零构建（含 -j3 内核 / -j1 用户态的约束与原因）
SECURITY.md             安全模型与红线
AIKernel/               内核侧 AI 子系统（感知/决策/执行/遥测/KUnit）
agent/ai/               用户态 AI 控制台（occ TUI 主入口/工具/租约/API/沙箱/测试）
kernel-overlays/        Linux 6.18.39 overlay（172 个清单项，逐文件 SHA-256）
.config                 仓内开发内核配置
factory/                出厂 rootfs 自有资产（systemd 单元、sbin、seed、配置）
desktop/                Web 桌面 demo 源码（不含运行时 data/）
build/                  发布/部署/监控脚本（含 apply-overlays.sh）
w6i-tools/              ISO 安装/打包线（init、grub、导出脚本）
docs/                   能力矩阵、清理审计、轨迹 schema、文档冻结说明
```

`build/apply-overlays.sh` 从 [overlay 清单](kernel-overlays/MANIFEST.sha256) 逐项复制与校验，
并接入仓内内核子系统。顶层 `MANIFEST.sha256` 有历史失配，待逐项校对。

## 构建

在仓根执行用户态构建与校验。

```bash
make world
make check
make test
```

内核开发构建、出厂前置条件与台架入口见 [BUILD.md](BUILD.md)。

## 许可证与来源

- 基础内核：[Linux 6.18.39](https://www.kernel.org/)，GPL-2.0。
- `AIKernel/`、`agent/ai/`、`kernel-overlays/`、`factory/`、`desktop/`、`build/`、`w6i-tools/`
  为项目原创代码，延续 GPL-2.0，文件头保留 SPDX 标识。
- 第三方 `agent/ai/third_party/mbedtls` 保留上游许可证与目录结构。

## 安全

仓库**不包含任何密钥、密码或 token**。`/root/.aikernel/model.toml`、`/etc/aikernel/api-token`、
VM 备份、ISO、证据目录与 trace 都不入库。安全模型与红线见 [`SECURITY.md`](SECURITY.md)。

## 历史

alpha.10 及更早的发布记录、门禁证据与缺陷账本保存在项目工作区（不随源码仓库提交）。
本仓库自 alpha.11.0 起作为源码基线；alpha.11.0 / 12.0 / 13.0 三个 tag 已随一次历史清洗
重新指向（见 SECURITY.md 的凭据处理说明）。alpha.17.4 → 17.5 → 17.6 → 17.7 → 17.8 → 17.8.1
为 2026-11 的出厂标签链。各版制品应按相应发布记录及校验值核对。
17.8.1 的 ISO 为 449,699,840 字节，MD5 `e705bc82d823305b348bd01821a68fa1`。
17.8 的 ISO 为 449,536,000 字节，MD5 `0aa1beba5d70a1f2a11b2619ca8a737e`。
