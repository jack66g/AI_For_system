# AIKernel 工程文件树手册

适用范围为仓内源码、测试、出厂配方与制品。需求、验收和待办查主任务书。每天的工作记录按上海日期进入 `docs/ledger/daily/YYYY/YYYY-MM-DD.md`。

## 1. 系统边界

AI 运行时是会话、任务、模型和工具控制的入口。内核、系统服务和工具按项目既有权限及审计契约执行。文字控制台与原生桌面共享 OCC 的会话和数据。超级画布布局由用户和获授权的 AI 操作，布局历史随用户数据保存。桌面按组件独立安装和卸载，文字控制台提供恢复入口。

在文件树整理中允许改路径、命名、构建依赖和安装映射。会话所有权、角色与席位、沙箱、模型密钥、接口、用户数据格式、压缩和存储策略的调整走各自任务。评估归属时从编译入口、调用方和安装路径取证。

## 2. 文件归属

| 目录 | 放置内容 |
| --- | --- |
| `kernel/framework/`、`kernel/linux-agent/` | Linux Kbuild 编入内核的框架和 Agent。开发配置在 `kernel/configs/`，叠加和补丁在 `kernel/overlays/` 与 `kernel/patches/`。 |
| `user/console/` | `session/` 的 VGA/串口启动与身份脚本，`tui/` 的文字界面和 PTY 夹具。`occ` 仍链接 TUI，文字入口保持原命令与席位路径。 |
| `user/ai-runtime/occ/` | OCC 入口、会话与任务核心、`occ_llm` 模型层、`occ_tools` 工具层、TUI 对象和单测。 |
| `user/ai-runtime/{runtime,provider,local,cloud,config,trace,policy,shell,i18n}/` | OCC 与旧文字入口共用的运行时、模型提供方、传输、配置、追踪、策略、命令层和语言表。`shell/` 是旧执行器（B2 起退役，不进 `make world`/出厂；显式目标保留供源码级开发）。 |
| `user/ai-runtime/executor/` | 工具执行器、注册表、按域工具族、`aik-compat`/`aik-gcm` 入口和注册表 JSON。`tools.json` 的正典在 `executor/`，仓内符号链接指向它。 |
| `user/ai-runtime/sandbox/` | 沙箱程序、QEMU 演练夹具与 guest initramfs 构建脚本。 |
| `user/ai-runtime/context/`、`user/ai-runtime/observation/` | 自动压缩服务、钩子与协议；OCC 观察桥。压缩适配仍由 OCC 调用。 |
| `user/desktop/native/` | 原生 AI 操作台、超级画布、图形输入和可选 X11 兼容件的构建。 |
| `user/desktop/web-demo/` | 旧回环 Web 桌面的前端资源、`server.py` 与 C 后端 `desktopd`。冻结状态见 DEC-08。 |
| `user/services/event-stream/` | `aistreamd` 事件流、parquet 写入与 `aik-pqdump`。OCC 与 `aipd` 只读复用其 parquet 源码。 |
| `user/services/aipd/` | 影子/金丝雀进程及其测试。 |
| `user/services/api/` | `apic` C API 服务与旧 `aikernel-api` 脚本。 |
| `user/services/tls-gateway/` | TLS 网关与复用自 Web 后端的 `dtcore`。 |
| `user/services/aikctl/` | 用户、策略、会话、配额与审计 CLI（Python，出厂运行时件）。 |
| `user/input-method/aikime/` | 输入法与调用契约，按条件件构建。 |
| `user/sme/` | C 长期记忆服务及 `client/`、`config/`、`engine/`、`retrieval/`、`service/`、`space/`。 |
| `user/shared/include/` | 用户态共享头文件，按模块分子目录。 |
| `user/shared/storage/` | JSON、SQLite 与快照/WAL 共用存储库。 |
| `factory/` | 出厂模板、systemd unit、静态资源和按目标路径编排的锚。不放源码。 |
| `packaging/` | `factory/` 刷新与清单、`iso/` 双版构建、`initramfs/`、`desktop/` 组件配方。发布版本读 `build/VERSION`。 |
| `build/` | 版本号、发布说明、第三方锁定清单、出厂溯源和现役工程工具（重编对拍、库存、组件打包、SBOM）。历史打版代次已归档。 |
| `third_party/` | `mbedtls/`、`sqlite3/`、`linenoise/` 等上游原样源码、许可证和生成文件。 |
| `tools/` | 树宪章门、能力审计、注册表生成器、可达性探针、mock 模型等开发工具。 |
| `tests/` | `catalog.tsv` 域清单；`ai-runtime/suite/` 跨模块回归；`console/`、`desktop/`、`packaging/` 等域入口；`kernel/` 侧测试随 KUnit 与模块耦合位置登记。目标形态见树宪章 §2 与明示豁免表，搬动之前以现树为准。 |
| `docs/` | 全部文档：仓库顶层一个文件夹 docs/，里面按类分目录，按文档规范维护；文档之间只引用、不复制；工作区根与仓库根的 README 是引导文档，以导航为主，可以在这个文件夹之外（治理任务书 §4.6 原则 2、3）。 |

新路径使用英文小写短横线。工具链要求的 `Makefile`、`Kbuild`、`Kconfig` 和外部固定接口沿原名。组件目录按职责命名，波次、日期和试验标签写进提交、分支和证据。新依赖列出使用方、来源版本、许可证和哈希。供应商源码、测试和许可证随上游留存。

## 3. 变更路径的工作顺序

1. 从构建、Kbuild、脚本、systemd、出厂清单、台架和文档查清消费者。登记现路径、目标路径、安装路径和受影响的测试。
2. 保留移动前提交、门禁结果和关键制品哈希。分域提交移动与接线变更。建表核对路径移入、移出和确认保留的项目。
3. 同步所有消费者。Linux 现有目标位置由 `kernel/apply-overlays.sh` 复制并校验。出厂二进制与脚本由 `packaging/factory/factory_manifest.py` 从仓内定源，逐件核对。GUI 装卸走现有 W-7 组件，按匹配的 OCC 哈希验证。
4. 从干净状态重编。纯路径变更导致的二进制差异按加载节、调试节和 build-id 逐项验证。入库锚由主会话重编并单独提交。
5. 跑对应域和全局测试。记录参考环境、测试命令、计数、失败、跳过、制品哈希与日志位置。镜像、数据和历史证据进入制品或档案目录。
6. 迁移后才核对旧入口是否可收。保留仍在调用的路径或消费端兼容映射。历史波次用原提交或归档索引复现。
7. 顺手整理的边界按树宪章 §2 的「伴随做法」：改构建、打包、源码目录或测试的任务可以顺手减少重复入口、理顺依赖、改成更贴切的名称；整体搬迁与批量改名另行评估。

生产源码、依赖、生成物、夹具和用户数据各有明确所有者。源码路径变更只在确有使用方时同步安装映射，持久化与用户配置继续通过各自的契约和回归保护。凭据和真机状态留在既有受控位置。

## 4. 测试和发布

| 检查 | 入口 |
| --- | --- |
| 静态树与能力门 | `make check` |
| 用户态构建与总回归 | `make world` 与 `make test` |
| 文字控制台 | `make -C tests console` |
| 自动压缩 | `make -C user/ai-runtime/context test` |
| 原生桌面、观察、可选 X11 | `make -C tests desktop BUILD_DIR=/absolute/build-dir`、`make -C tests x11 BUILD_DIR=/absolute/build-dir XVFB=/path/to/Xvfb`，并按已记录依赖环境执行 |
| 清单与出厂装机 | `make -C tests packaging`、`tests/packaging/edition_acceptance.py` |
| 内核 | 临时 Linux 树平铺和哈希校验，另在目标内核运行 KUnit。记录目标内核与硬件加速方式。 |

全局计数与专项结果一同保存。QEMU 自动化的通过依据为串口或屏幕的实际证据与退出码。报告里区分源码构建、安装启动、首次身份初始化、二次开机、可选组件装卸和真实图形输入。

## 4a. 写代码的规矩（2026-12-11 用户定）

治理窗口里新写的代码和动到的代码照这七条办；治理只搬不改的旧代码不因这七条被重构。

1. **一个模块一个目录、一个公开头文件。** 模块对外只经这一个头文件露面；别的模块不许 include 它的内部头文件。
2. **依赖只许向下。** 共享库 ← 运行时核心 ← 各入口（桌面、文字终端、服务）。核心不依赖桌面——这一条要有机器检查。
3. **动手之前先写一行「落位」。** 归哪个模块、依赖谁、测试放哪、进哪张语言表。写进工单或提交说明里。
4. **代码与测试同一个提交**；测试登记进 `tests/catalog.tsv`。
5. **过大的源文件不再加新代码。** 新代码写进新文件；阈值定为 2,000 行，口径是 `user/` 下的 `.c` 与 `.h`。达到阈值的文件在[冻结名单](frozen-large-files.tsv)里，名单只减不增：名单上的文件可以修缺陷、可以搬动、可以把代码移出去，新功能写进新文件；没上榜的文件长到阈值即红；豁免要带到期日。
6. **治理期间不为好看去重构旧代码。** 治理只搬不改；规矩对新写的和动到的代码生效；整模块重构另立任务。
7. **注释不写工单代号与路线名**，写清是哪一件事、为什么；要引用就引用设计文档的节号或提交号。

配套：依赖方向、公开头文件、文件大小三条的机器检查落成之前靠评审把关。

## 5. 双 ISO 规则

纯控制台和带桌面的两个发行介质使用同一版本、内核和 OCC。`packaging/iso/build-editions.sh` 在打版机上用隔离目录刷新出厂树，运行配方审计并生成两个 ISO。纯控制台版保留文字入口和完整 AI 底座。桌面版通过同一 OCC 哈希绑定的 W-7 包预装可卸载原生桌面组件（`aik-desktop-graphics`，经 `occ --desktop-chat` 使用同一 OCC）及独立的 X11 兼容组件，并保留回环 Web 桌面。B5 第一项起 web 桌面改为**席位进程**：`aik-console` 认证后以席位用户身份拉起 `/opt/aikdesktop/desktopd`，`/api/chat` 以同一用户 spawn `occ --desktop-chat`（同一会话库/trace/审计/只读工具面，模型配置仍只在用户自己的 `model.toml`）；系统 `aik-desktop.service` 桌面版不再 enable，手工启用只是静态壳。原生桌面组件按需手动打开，不是默认服务。三入口能力口径见 [occ 协议 §8](../ai-runtime/occ-protocol-v0.md)。X11 使用台架实际跑过的运行件和依赖清单，包含应用列表通过 `dlopen` 加载的 GIO。正式图形席位能力以 DSK 对应验收为准。B7-2（17.15.0）起桌面版 VGA 门阶段先走图形登录卡；B7-3 起认证后的会话阶段先播 ≤0.6s 动画、首次会话打印首启指南一屏再进 fbterm；卸载 Web 组件即回文字门。

B7 双 ISO 验收（17.15.0 v5，已完成）：console 67 PASS / desktop 114 PASS，两版 `EDITION_BOOT_PASS`，共享底座门 diffs=0、console_only=0、unexpected=0，桌面前端可卸（卸后回文字控制台、原会话续接）。B5 后控制台/桌面/headless 三入口能力一致，差异只来自人授权档位；`EDITION_BOOT_PASS` 覆盖启动、组件装卸与卸载/重装回退。Web 桌面自有聊天与存储的协议记录见[occ 服务协议 v0 §6](../ai-runtime/occ-protocol-v0.md)（该缺口是 B5 第一项的直接对象）；三前端共核口径见[画布协议 v0](../desktop/canvas-protocol-v0.md)首行。

准备 `make world` 及与当前 OCC 匹配的原生桌面包。打版前按源码仓的 `BUILD.md` 设定 `AIK_BUILD_HOME` 和依赖，指定实际工件与输出目录。ISO 同时保存 SHA-256SUMS、源码提交、出厂清单、内核哈希和每个版本的启动证据。旧候选按发布版本保留。

ISO、QEMU 和 NBD 由主会话在打版机串行操作。每个版本使用独立临时盘和证据目录。实际部署及日常维护沿现行设备授权。

## 6. L1 与宿主镜像同步

源码在 L1 主仓提交。宿主 `AI_For_system/` 接收已核的 Git 历史，使用已有提交做快进锚点。同步前检查宿主已跟踪文件和分支关系，完成后逐一核对 HEAD、Git 树和工作区已跟踪文件。宿主工作区的每日台账、工程计划和制品各保留在惯例目录。ISO 传输后按本次 `SHA256SUMS` 复算。

## 7. 2026-11-30 归位对照

| 旧路径 | 新路径或去向 |
| --- | --- |
| `agent/ai/occ/` | `user/ai-runtime/occ/` |
| `agent/ai/{runtime,provider,local,cloud,config,trace,policy,shell,sandbox,i18n}/` | `user/ai-runtime/` 同名目录 |
| `agent/ai/tools/`（执行器与注册表） | `user/ai-runtime/executor/` |
| `agent/ai/tools/`（门禁与审计） | `tools/` |
| `agent/ai/include/` | `user/shared/include/` |
| `agent/ai/third_party/`、`agent/ai/third_party_ui/linenoise/` | `third_party/` |
| `agent/ai/aistreamd/` | `user/services/event-stream/` |
| `agent/ai/{aipd,apic,tlsgw,aikctl}/` | `user/services/{aipd,api,tls-gateway,aikctl}/` |
| `agent/ai/aikime/` | `user/input-method/aikime/` |
| `agent/ai/tests/` | `tests/ai-runtime/suite/` |
| `desktop/`、`agent/ai/desktop/` | `user/desktop/web-demo/` |
| `agent/ai/aikd/`（退役 Python 遥测）、`agent/ai/build-rootfs.sh`、W48 说明与旧 runner | 宿主 `~/archive/repo-retired-2026-11-30/`（含 SHA256SUMS） |
| `w6i-tools/`、`build/w17*/`、`build/w73*`、`build/w76*`、`build/w77*`、`build/w78*`、`build/deploy/`、`build/monitor/` | 宿主 `~/archive/repo-retired-2026-11-30/`（含 SHA256SUMS） |

旧路径的活文档引用已在本轮改正；历史台账、历史原卷和 `docs/misc/archive/` 保留当时口径。
