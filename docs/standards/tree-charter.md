> 移位说明（2026-12-13，R06-1/G4-2 / 合并对照表树宪章行）：本宪章自 `docs/architecture/engineering/` 移入 `docs/standards/`；同笔改动：`tools/check_tree.sh`（头部注释、冻结清单哨兵、尾提示）、`tests/ai-runtime/suite/run_all.sh`（Gate 0）、根 `Makefile`、`.gitignore`、`build/factory_tree_inventory.py` 的路径引用。铺入后的树检查与全量门禁由验收负责人跑（G4-2 三道工序）。正文一字未改；GOV-01 修订时按 R06-1 点名继承各条。

# AIKernel 树宪章（TREE CHARTER）

> **地位**：本文件规定「什么可以进这棵树」。它不是教程，是准入法。
> **条目总纲**：改树、搬动、提交与评审的规矩索引见 [工程化规矩](engineering-rules.md)（本目录）。
> **配套门禁**：`tools/check_tree.sh`——第 4 节的每个检查项与它一一对应，任一项 FAIL 即退出码非 0；
> 已挂进 `tests/ai-runtime/suite/run_all.sh`，门名 `tree-charter`。
> **口径**：出厂运行时全 C；开发 / 测试 / 构建工具链允许 Python。
> **初版**：2026-11-24（ENG-01 / ENG-02）；**2026-12-02 更新**：按 2026-12-02 最终文档树的 `git ls-files` 重测第 3 节（含 B7-2/B7-3 文档两件），并按 ENG-10 退役 `SOURCE-MANIFEST.json`。第 3、5 节的数字均为当日实测；改动树之后请连同实测数字一起更新。
> **2026-12-13 更新**：§1.1 加「写代码的规矩」的指针；§2 改 `docs/`、`tests/`、`tools/` 三行（`tests/` 行为目标态）、表后补「伴随做法」；§3 数字按当日实测刷新（同日并入 1 件新测试，加上本宪章同一批新增的 2 份文档：合计为重测值加 3，`tests/` 加 1、`docs/` 加 2）；§6 增「明示豁免」登记。
> **2026-12-14 更新**：§3 数字按当日实测全量重测（12-13/12-14 文档与测试树两轮收口入库后的树，合计 2,191 → 2,404）；§4 `ignore-selftest` 与 §6 哨兵计数按 `check_tree.sh` 实跑输出刷新（56/27 → 57/28）；§6 `SECRET_ALLOW`、`NESTED_GITIGNORE_OK` 计数随本笔门脚本改动同步（2 条、7 件）。

## 0. 一句话

整个系统要像 Linux 内核一样自洽于一棵干净的单树：树里只有源码、构建配方、锁定清单、文档、测试和开发机工具的正式版。
凡是能由树里的东西重新生成的、或者只对某一台机器成立的，都不进树。

## 1. 准入规则

### 1.1 可以进树的只有这几类

| 类别 | 含义 | 现有正例 |
|---|---|---|
| 源码 | C / Python / Shell 源文件、内核 overlay、补丁 | `user/ai-runtime/**/*.c`、`kernel/overlays/`、`kernel/patches/` |
| 构建配方 | Makefile、Kbuild、现役的构建与打版脚本 | `user/ai-runtime/Makefile`、`packaging/iso/build-editions.sh` |
| 锁定清单 | 记录「名字 / 版本 / 来源 / 哈希」，用来把树外的字节钉死 | `kernel/overlays/MANIFEST.sha256` |
| 文档 | 设计、口径、操作说明 | `docs/architecture/system/system-architecture.md`、`docs/` |
| 测试 | 测试源码、夹具、台架 | `user/ai-runtime/**/tests/test_*.c`、`*.py` |
| 开发机工具的正式版 | 有维护主、输出确定、被文档或门禁引用 | `tools/gen_registry.py`、`audit_capabilities.py` |

写代码的规矩是「怎么写」的规矩，不是准入规则，收录在 [工程文件树手册 §4a「写代码的规矩」](source-tree-handbook.md)，本宪章不重复。

### 1.2 不进树

1. **构建产物**：ELF、`.o`、`.a`、`.d`、`obj/`、`__pycache__/`。
2. **运行报告**：测试或生成器每次跑都会重写的文本产物。
3. **一次性调试脚本**：为某一次打版 / 验尸写的驱动脚本。
4. **任何凭据**：私钥、令牌、带 key 的配置。
5. **环境地址**：打版机绝对路径、实验网段、生产机 IP（正则见 `check_tree.sh` 的 `RE_HOME` / `RE_NET`）。
6. **未锁定的生成物**：由别的东西生成、却没有生成器或没有一致性门的文件。

二进制入库的唯一例外是「同源锚」：出厂在役、ISO 所装件必须等于库内件的 ELF。现役清单冻结在 `check_tree.sh` 的
`ELF_ALLOW`（14 项），只减不增；要新增必须先由主会话裁定并登记归属任务。

### 1.3 每个真值只在一处

对树里任何一个文件问三个问题：

1. 它是不是由树里别的东西生成的？是 → 生成器在哪、一致性门在哪。
2. 它是不是另一份的副本？是 → 哪一份是真值、靠什么机械地保持一致。
3. 都不是 → 它自己就是真值：它是唯一的吗。

「带生成器与门的生成物」允许被跟踪，但要同时满足三条：

- 生成器在树里，可重跑；
- 有机械的一致性门（`--check`、或安装侧的 md5 / sha 断言）比对生成物与源；
- 提交时生成物与生成器同步更新。

正例：`user/ai-runtime/executor/tools.json` 族（生成器 `gen_registry.py`，门 `audit_capabilities.py --check`）。
其余一律是引用：符号链接（`user/ai-runtime/tools.json -> executor/tools.json`）、文档引用、安装副本。

### 1.4 版本号只在 `VERSION` 一个文件里定义

**尚未建立**，登记 ENG-04。现状：版本串散落在 32 个被跟踪文件里（根文档、出厂 motd、各世代打版脚本……）。

### 1.5 出厂镜像里的每个字节都能在树里找到出处

出处分三类，缺一不可：

- 由树内源码加配方构建；
- 由锁定清单钉死的树外件（名字 / 版本 / 来源 / 哈希）；
- 基础镜像件（包名加版本的清单）。

现状不满足，见第 5 节 ENG-05、ENG-07。

## 2. 目标布局（2026-11-30 已落地）

2026-11-30 的最终目录、路径变化验收和双 ISO 入口见 [工程文件树手册](source-tree-handbook.md)。
搬迁按「一次一个顶层目录、`git mv` 保留历史、搬迁提交不改内容」执行；旧路径到新路径的对照见手册第 7 节。

| 顶层目录 | 现路径 | 说明 |
|---|---|---|
| `kernel/` | `kernel/framework/` + `kernel/linux-agent/` + `kernel/overlays/` + `kernel/patches/` + `kernel/configs/` | 内核态全部；开发配置在 `kernel/configs/` |
| `user/` | `user/ai-runtime/`、`user/services/`、`user/sme/`、`user/console/`、`user/desktop/`、`user/input-method/`、`user/shared/` | C 用户态按职责分域 |
| `factory/` | `factory/` | 出厂配置源；不放源码 |
| `packaging/` | `packaging/` | 出厂刷新、ISO 双版、initramfs 与桌面组件配方 |
| `build/` | `build/` | 版本号、发布说明、锁定清单与现役工程工具；历史世代已归档 |
| `third_party/` | `third_party/` | vendored 源码与第三方锁定清单 |
| `tools/` | `tools/` | 开发机工具。**保留，不并入 `build/`**：它们是开发期与门禁用的，不是构建机制；树宪章的路径写死在门禁哨兵里，挪只有风险（S1 裁决第 2 条）。运维材料（监测机脚本、维护窗报告及其测试）之后挪到本地工程目录、不进 git（S1 裁决第 2 条，出树在 GOV-06） |
| `tests/` | `tests/` | 全部测试，独立一棵树：`tests/<源码路径，去掉 user/ 前缀>/` 照抄源码树，`harness/` 与 `packaging/` 保留；测试程序清单 `tests/catalog.tsv` 是门禁依据，类型记在 `kind` 列；产品代码不引用 `tests/` 下的任何东西，打包配方与出厂清单不得引用 `tests/`（明示豁免除外，见 §6 的明示豁免登记） |
| `docs/` | `docs/` | 全部文档：仓库顶层一个文件夹，里面按类分目录（分类工作稿见治理任务书 §4.6）；文档之间只引用、不复制；打包输入集不含 `docs/`，由门禁证明 |

**伴随做法**（治理任务书 §7 GOV-01，2026-12-13 登记）：之后改构建、打包、源码目录或测试的任务，可以顺手减少重复入口、理顺依赖、改成更贴切的名称；整体搬迁与批量改名另行评估。

## 3. 当前真实布局的目录职责表（2026-12-14 实测）

合计 2,404 个被跟踪文件（`git ls-files`，2026-12-14 实测；上一版 2026-12-13 实测 2,191，其后文档与测试树两轮收口入库，本节按现行头加本笔的全量重测刷新）。下表按顶层目录和 `user/` 分域统计；逐目录归属见 [工程文件树手册](source-tree-handbook.md)。

### 3.1 根文件与顶层目录

| 路径 | 文件数 | 职责 | 是否合规 |
|---|---:|---|---|
| `.gitignore` | 1 | 忽略规则，全仓唯一一份（嵌套件仅限上游 mbedtls 七件） | 合规 |
| `.gitattributes` | 1 | 文本归一化（LF）与二进制标记 | 合规 |
| `Makefile` | 1 | 顶层构建入口（world/check/test） | 合规 |
| `README.md` `SECURITY.md` `BUILD.md` | 3 | 总览 / 安全说明 / 构建说明 | 合规（内含环境地址，记在债务基线，ENG-08） |
| `LICENSE` | 1 | GPL-2.0 | 合规 |
| `MANIFEST.sha256` | 1 | 顶层哈希清单：2026-12-01 B6/B1–B4/C1/B7-1 收口由 `git ls-files` 重新生成，2026-12-02 文档更新后 1,970 条逐件校验通过（B5 第一项新增 8 件；B5.2 新增 2 件；B5.3 新增 tests/ai-runtime/suite/test_netlink_audit.c、tests/api/test_act_closed.c、tests/packaging/test_factory_wants.sh、user/ai-runtime/occ/tests/test_perms.c 4 件；B7-1 新增 factory/usr/local/libexec/aikernel/desktop-extra-component、tests/packaging/test_desktop_extra_component.py、tests/desktop/web-demo/test_mode_file.py 3 件；B7-2/B7-3 新增 docs/architecture/console/console-entry.md、docs/architecture/console/install-boot-flow.md 2 件） | 合规（ENG-10 收口） |
| `kernel/` | 511 | 框架 134、overlay 171、补丁 194、linux-agent 6、配置 4、README 与接入脚本 2 | 合规；overlay 与补丁已按 vanilla 6.18.66 重生成（--check-only 门在位） |
| `user/` | 597 | 运行时 181、桌面 159、服务 79、共享 104、SME 34、控制台 36、输入法 3、README 1 | 合规 |
| `factory/` | 128 | 出厂配置源：etc 57、usr 67、root 3、README 1 | 部分不合规：预编译件与字典 ENG-07；配置多份 ENG-04 |
| `packaging/` | 27 | factory 刷新与清单、ISO 双版、initramfs、桌面组件配方 | 合规（ENG-03 收口） |
| `build/` | 40 | 版本号、发布说明、第三方锁定、出厂溯源、现役工程工具 | 合规（历史世代已归档） |
| `third_party/` | 422 | mbedtls、sqlite3、linenoise 上游原样源码与生成文件 | 合规 |
| `tools/` | 30 | 树宪章门、能力审计、注册表生成器、可达性探针、mock 模型 | 合规 |
| `tests/` | 405 | 跨模块回归、控制台/桌面/打包域入口、目录清单（2026-12-14 实测，测试树压平并档后的重测值） | 合规 |
| `docs/` | 231 | 架构、台账、计划、归档索引（2026-12-14 实测；归档清理删 6 件、新立清理台账后重测） | 合规 |

### 3.2 `user/` 分域（597 件）

| 路径 | 文件数 | 职责 |
|---|---:|---|
| `ai-runtime/` | 181 | OCC、运行时、provider、上下文压缩、观察桥与旧 shell |
| `desktop/` | 159 | 原生操作台、超级画布、Web demo 与桌面工具 |
| `services/` | 79 | aistreamd、aipd、apic、TLS 网关与 aikctl |
| `shared/` | 104 | 公共头文件与 JSON/SQLite/快照存储 |
| `sme/` | 34 | C 长期记忆服务、客户端、配置、引擎、检索与空间 |
| `console/` | 36 | VGA/串口启动、登录席位与 TUI 夹具 |
| `input-method/` | 3 | aik-ime 输入法引擎与调用契约 |
| `README.md`（根） | 1 | user 域说明 |

## 4. 提交前检查清单

机器门（`bash tools/check_tree.sh`，几秒跑完，`run_all.sh` 已挂为第一道门）：

| # | 门名 | 检查什么 | FAIL 了怎么修 |
|---|---|---|---|
| 1 | `tracked-artifacts` | 没有被跟踪的 `.d` / `.o` / `.pyc`，`obj/` 下没有被跟踪文件 | `git rm --cached` |
| 2 | `elf-whitelist` | 被跟踪的 ELF 只在 `ELF_ALLOW` 内（索引与工作区两个视图都查）；白名单无失效项 | 出库；确需入库先裁定再加白名单 |
| 3 | `debt-baseline` | 环境地址不新增：出现新文件、或某文件命中数上升即 FAIL；下降则提示收紧基线 | 清零归 ENG-08；基线只降不升 |
| 4 | `secrets` | 五类密钥模式零命中；豁免精确到文件，能钉字面量的钉死哈希 | 立即出库并轮换 |
| 5 | `run-reports` | 运行报告不得被跟踪 | `git rm --cached`，并在 `.gitignore` 第六节登记 |
| 6 | `junk-names` | 被跟踪文件名里无 `.log` `.tmp` `.orig` `.rej` `.swp`、不以 `~` 结尾 | 删除 |
| 7 | `ignore-selftest` | 忽略规则语义哨兵全过（57 条应忽略 / 28 条不得忽略）；嵌套 `.gitignore` 只许白名单内的 | 改仓根 `.gitignore`，按类别写 |
| 8 | `untracked-products` | `git status` 可见的未跟踪文件里没有构建产物 | 是产物就补类别规则，不是就删 |
| 9 | `no-tracked-ignored` | 没有被跟踪文件被 `.gitignore` 命中（本仓零特例） | 调规则顺序，或出库 |

人要做的事：

1. `git add` 写明清单，不用 `git add -A` / `git add .`。
2. 提交消息用 `git commit -F <消息文件>`。
3. 动了生成物的源，就连生成物一起重新生成并提交，跑一遍它的一致性门。
4. 新的构建产物落在了既有的类别规则之外：补**类别**规则，并在 `check_tree.sh` 的哨兵里加一条，不写「某个具体文件」的规则。
5. 新的测试 / 探针可执行文件：源码带扩展名，产物不带扩展名——规则自动生效，不必改 `.gitignore`。

## 5. 已知违规清单（实测，各挂任务编号）

| # | 违规 | 实测证据 | 归属 |
|---|---|---|---|
| 5.1 | 出厂 rootfs 权威树在仓外 | `packaging/iso/build-editions.sh:16` 的 `AIK_FACTORY_SEED` 与 `packaging/factory/refresh.py:38` 的 `AIK_FACTORY_ROOT` 都指向构建机上的仓外目录；镜像 `etc/` + `usr/local/` 可读文件 276 个，仓内 `factory/` 只跟踪 101 个；项目件 `etc/ai/*.bin`、`ISO-SNAPSHOT-*`、`sysctl.d/99-aikernel.conf`、`modules-load.d/aik-softdog.conf` 在树里没有出处 | ENG-05 |
| 5.2 | factory 预编译第三方件与字典入库 | 11 个 ELF 共 40.0 MiB（`usr/local/bin/aik-ime`、`busybox`、`usr/local/lib/aik-ime/` 9 个 `.so`）；`usr/share/rime-data` 18 件约 20 MiB | ENG-07 |
| 5.3 | build/ 世代脚本 | **已收口（2026-11-30）**：历史 `refresh` / `build_iso` / `boot` / `install2` 世代移入宿主档案；`build/` 只留现役工程工具、版本与锁定清单 | 已毕（ENG-03） |
| 5.4 | 两份同名 `aistreamd.conf` 取值相反 | `user/services/event-stream/aistreamd.conf` 对 `factory/etc/aikernel/aistreamd.conf`：`HOTPLUG_ENABLED` 0 对 1、`PARQUET_ENABLED` 0 对 1；共有键 34 个，另有 16 键只在源码侧、2 键只在出厂侧 | ENG-04 |
| 5.5 | `tools.json` 族多份且互不一致 | 五个产物族各有 2–3 份实体、内容互不一致：`tools.json`、`tools.openai.json`、`tools-sandbox.json`、`tool_catalog.txt`、`sme-seed*.jsonl`。出厂镜像实装的 `/etc/aikernel/tools.json` 与仓内任何一份都不同 | ENG-04 |
| 5.6 | 语言表生成器不在仓内 | `user/ai-runtime/occ/occ_core/occ_lang_tab.h` 头注声明由 `gen_lang_tab.py` / `mk_tab_delta.py` / `mk_tab_p2a.py` 生成，三者均未被跟踪 | ENG-04 |
| 5.7 | 打版机家目录散脚本 | 家目录顶层 `*.sh` / `*.py` 共 103 个 | ENG-13 |
| 5.8 | 顶层 `MANIFEST.sha256` 失效 | **已收口（2026-12-01）**：B6/B2 收口按最终树重新生成 1,968 条并逐件通过；2026-12-02 文档更新后为 1,970 条并逐件通过。`SOURCE-MANIFEST.json` 已退役并移入宿主档案（SHA-256 见归档 `SHA256SUMS`；2026-12-14 政策更新：宿主档案与归档副本不再是要求，处置以清理台账登记为准）。对照：`kernel/overlays/MANIFEST.sha256` 169 条全绿 | 已毕 |
| 5.9 | 打版链依赖未入库的构建产物 | `packaging/factory/factory_manifest.py:100-106` 与 `:115-117` 把 `user/ai-runtime/aik-sandbox`、`user/services/event-stream/aik-pqdump` 定为出厂源，二者是 Makefile 产物、未被跟踪；`packaging/factory/refresh.py:312-314,344-345` 直接断言出厂树内这两件。**11-25 ENG-14 定谳：aik-sandbox 是「旧构建 vs 新构建」而非两条配方**——当前源码重编 = 1,111,080B / md5 6ad156b1，与出厂件、旧锚三者同一件；1,111,040B 是 O-8 修复前的陈旧构建。刷新脚本与打 ISO 已改取 Makefile 产物 `user/ai-runtime/aik-sandbox`（`user/ai-runtime/Makefile:342-345`），旧 `sandbox/` 锚退役 | ENG-07、ENG-14 |
| 5.10 | 版本号多处定义、`build/VERSION` 未成为唯一来源 | 见 1.4 | ENG-04 |

本棒新发现、待主会话编号：

- **5.11** ~~`tests/ai-runtime/suite/tls_test_certs.h` 是入库的私钥夹具~~ **已收口（2026-12-05，`2a0fec5`）**：头文件出库，`test_tls_srv` 编译前由 `tls_certs_regen.sh` 生成到 `.tls-certs/`（gitignore），`check_tree.sh` 的 SECRET_ALLOW 与 MUST_TRACK 死项同步删除。
- **5.12** 出厂镜像的 `/usr/local/bin/aikctl` 是 Python 脚本，依赖镜像内的 `/usr/bin/python3.10`——该二进制不属于任何 dpkg 包（孤儿件）。与「出厂运行时全 C」口径不符。
- **5.13** ~~`user/sme/service/.gitignore`（仅 `/aikd` 一条）待并回仓根；并入后从 `check_tree.sh` 的 `NESTED_GITIGNORE_OK` 删除。~~ **已收口（2026-12-14，`0ac6d11`）**：`/aikd` 一条已并回仓根 `.gitignore`（第 100 行），嵌套文件已删除，`git check-ignore` 唯一命中仓根 `.gitignore`；本笔把 `check_tree.sh` 的 `NESTED_GITIGNORE_OK` 收窄为 mbedtls 七件（第 6 节计数同步 8 件改 7 件）。

### 5.14 止血记录（ENG-01 本棒；历史路径按当时口径）

- **出库 40 件**：`.d` 25、`aipd/tests/` 测试 ELF 11、`sandbox/aik-sandbox` 1、运行报告 3（`tools/tools_report.txt`、`tools_report.txt`、`occ/tests/orch_b2_report.txt`）。
- **删除 3 件**一次性调试脚本：`build/w17nd.py`、`w17ne.py`、`w17ng.py`。
- **保留未动**：`tools/tool_catalog.txt`（部署脚本与 preflight 以 md5 当冻结基线比对，属「带门的生成物」）；三件同源锚 ELF；factory 的 11 件预编译件。
- **合并后的遗留动作**：主仓检出本提交时会删掉工作区里的 `user/ai-runtime/sandbox/aik-sandbox` 与 `aipd/tests/test_*`。现役 make 目标（`user/ai-runtime/Makefile:337-341`）把 aik-sandbox 输出到 `user/ai-runtime/aik-sandbox`，而旧打版链曾取 `user/ai-runtime/sandbox/aik-sandbox`。**11-25 ENG-14 已修**：刷新脚本与 build_iso 改取 Makefile 产物 `user/ai-runtime/aik-sandbox`，旧 `sandbox/` 锚退役；打版前只需 `make -C user/ai-runtime aik-sandbox` 重建。

## 6. 基线与豁免的维护

| 文件 / 常量 | 作用 | 怎么改 |
|---|---|---|
| `tools/check_tree_debt_baseline.txt` | 环境地址债务基线：路径、命中数合计、两类各多少处 | 只用 `bash tools/check_tree.sh --update-debt-baseline` 收紧；它只降不升，新债务写不进去 |
| `ELF_ALLOW` | 现役入库 ELF 白名单（14 项） | 只减不增；迁出制品库后同步删除 |
| `SECRET_ALLOW` | 密钥扫描豁免（2 条，精确到文件） | 新增必须写明理由；能钉字面量哈希的必须钉 |
| `NESTED_GITIGNORE_OK` | 允许存在的嵌套 `.gitignore`（7 件，均为 mbedtls 上游原样） | 只减不增 |
| `MUST_IGNORE` / `MUST_TRACK` | 忽略规则哨兵（57 / 28 条） | 新增一类产物时两边各加哨兵 |
| `RUN_REPORTS` | 不得被跟踪的运行报告（2 件） | 判定为运行报告的才加；冻结基线不加 |

### 6.1 明示豁免（产品里带着测试代码的现存情形）

登记册按测试树约束的豁免条款建立（2026-12-13）。`kernel/framework/test/` 现有 19 个被跟踪文件：13 件 KUnit 套件（W01–W13）与 6 个伴随件（W14–W19）一并豁免、同批处置，不拆散台架（2026-12-13 裁定）；另有产品源码里的测试钩子一行（W20）。豁免只减不增；到期点一到按「到期后处置」列办，不留死豁免。

| # | 文件 | 是什么测试代码 | 为什么现在豁免 | 到期点 | 到期后处置 |
|---|---|---|---|---|---|
| W01 | `kernel/framework/test/ai_agent_test.c` | KUnit 套件源码，随出厂内核编入 bzImage（`CONFIG_AIKERNEL_KUNIT_TEST=y`，`kernel/configs/aikernel_factory.config:13`；全部启动路径以 `kunit.enable=0` 关闭，grub 配置四处与安装器三条内核命令行已逐项核过） | 内核配置与二进制冻结期不动（DEC-04）；断言宏嵌 `__FILE__`，搬动会改 bzImage 字节（13 件共 1,123 处断言） | 下一次内核重编（DEC-04 解冻），或本来就要重编内核的那一批 | 搬进测试树；出厂配置去留（改 `=n` 或保留并写理由）一并定；进内核批次的立项清单 |
| W02 | `kernel/framework/test/ai_causal_test.c` | 同 W01（KUnit 套件） | 同 W01 | 同 W01 | 同 W01 |
| W03 | `kernel/framework/test/ai_chain_test.c` | 同 W01（KUnit 套件） | 同 W01 | 同 W01 | 同 W01 |
| W04 | `kernel/framework/test/ai_control_test.c` | 同 W01（KUnit 套件） | 同 W01 | 同 W01 | 同 W01 |
| W05 | `kernel/framework/test/ai_decision_test.c` | 同 W01（KUnit 套件） | 同 W01 | 同 W01 | 同 W01 |
| W06 | `kernel/framework/test/ai_effect_test.c` | 同 W01（KUnit 套件） | 同 W01 | 同 W01 | 同 W01 |
| W07 | `kernel/framework/test/ai_hooks_test.c` | 同 W01（KUnit 套件） | 同 W01 | 同 W01 | 同 W01 |
| W08 | `kernel/framework/test/ai_mlp_test.c` | 同 W01（KUnit 套件） | 同 W01 | 同 W01 | 同 W01 |
| W09 | `kernel/framework/test/ai_netlink_test.c` | 同 W01（KUnit 套件） | 同 W01 | 同 W01 | 同 W01 |
| W10 | `kernel/framework/test/ai_perf_test.c` | 同 W01（KUnit 套件） | 同 W01 | 同 W01 | 同 W01 |
| W11 | `kernel/framework/test/ai_policy_test.c` | 同 W01（KUnit 套件） | 同 W01 | 同 W01 | 同 W01 |
| W12 | `kernel/framework/test/ai_runtime_test.c` | 同 W01（KUnit 套件） | 同 W01 | 同 W01 | 同 W01 |
| W13 | `kernel/framework/test/ai_telemetry_test.c` | 同 W01（KUnit 套件） | 同 W01 | 同 W01 | 同 W01 |
| W14 | `kernel/framework/test/Makefile` | W01–W13 的构建清单（Kbuild 编入出厂内核） | 编译期输入，与 13 件同批冻结；单独搬动同样要内核重编才生效 | 与 W01–W13 同批 | 同 W01 |
| W15 | `kernel/framework/test/ai_test_env.h` | W01–W13 共用的测试环境头（编译期 include） | 同 W14 | 同 W01 | 同 W01 |
| W16 | `kernel/framework/test/perf/budgets.json` | W01–W13 的性能台架金标数据（不编进 bzImage） | 只服务 `kernel/framework/test/` 的套件；与套件同批处置，不拆散台架 | 同 W01 | 同 W01 |
| W17 | `kernel/framework/test/perf/k9_perf.py` | 同 W16（性能台架脚本） | 同 W16 | 同 W01 | 同 W01 |
| W18 | `kernel/framework/test/perf/k10_matrix.py` | 同 W16（性能台架脚本） | 同 W16 | 同 W01 | 同 W01 |
| W19 | `kernel/framework/test/perf/k11_golden.py` | 同 W16（性能台架脚本） | 同 W16 | 同 W01 | 同 W01 |
| W20 | `user/desktop/native/file_browser.c` | 产品源码内的测试专用故障注入：（行号按 2026-12-13 合并后的树）文件开头第 13 行起在 `AIK_FILE_BROWSER_TEST` 下 include `file_browser_test.h`（第 14 行；头文件随本笔搬至本目录），第 2708–2738 行在测试宏内实现钩子 `file_browser_test_arm_fault` 与 `file_test_take_fault`；出厂构建走 `#else` 分支，只有空桩 `file_test_take_fault`（第 25 行）与枚举副本，出厂二进制不带 include 也不带钩子实现 | 破坏性路径（树删除半途失败、rename 被拒）无法在健康文件系统上安排，单元测试需要故障注入（`file_browser_test.h` 头注原文）；生产不装任何故障，未装故障只花一次数组读 | 头文件搬到源码旁边（`user/desktop/native/`），随桌面原生那一批，排在文件窗口的施工之后 | 产品源码不再引用 `tests/`；登记为欠账 D05（`docs/ledger/governance-debts.tsv`） |
