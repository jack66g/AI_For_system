# DSK-01 · 组件与卸载契约

状态（2026-12-02；2026-12-13 修订）：B7-1 双 ISO/桌面可卸、B7-2 图形登录卡、B7-3 首启指南与入场动画已在 17.15.0 实装（切片见下）；组件拆分与 DSK-06/07 仍是规格草案。普通桌面是出厂文字控制台；桌面一是固定可视化客户端；桌面二是由 AI 生成描述文件的画布。DEC-08 冻结现有 Web 演示。DEC-09 先走文字原型再做纯 C 帧缓冲底座。DEC-10 要求桌面一、二均为可选安装件。原设计基线为 `b436d06`；B7 实装切片以仓 HEAD 为准。
>
> 本次修订（R07-7/R07-8，2026-12-13）：「请用户核对」四条按验收负责人裁决改为「已定的四条」（日期 2026-12-11，与 DEC-10 细则同源）；全文状态标法统一为——已实装（写提交号）/ 部分实装 / 规格未实装 / 提案；13 字段组件元数据与拟新增单元逐条标状态；行号按现树刷新（R07 评审清点为口径底稿）。

> **路径注记（2026-11-30）**：文中 `build/w17n_*`、`build/w76b_*` 是已归档脚本的历史证据；现役入口为 `packaging/factory/refresh.py`、`packaging/iso/build-editions.sh` 与 `build/desktop_component_pkg.py`。

### B7 实装切片（17.15.0）

- **B7-1 双 ISO / 桌面可卸**：console/desktop 同源；desktop 预装 native、X11、X11 运行时与 Web 四个可卸组件，按 native → x11 → x11-runtime → web 顺序卸载，卸后回文字控制台。
- **B7-2 图形登录卡**：`factory/usr/local/bin/fbterm` 是两版共有的包装器；门阶段 `AIK_CONSOLE_GATE_ONLY=1` 且 `aik-greeter` 可执行时转图形卡，会话阶段仍 `exec /usr/bin/fbterm`。greeter 只随 `aik-desktop-web` 组件包，卸载 Web 即回文字门；串口席位不经过 fbterm。
- **B7-3 首启指南与入场动画**：认证后的会话阶段先播 ≤0.6s ASCII 动画，首次会话打印 `/etc/aikernel/first-boot-guide.txt` 一屏（任意键跳过，最多 1.2s），清屏后 `exec /usr/bin/fbterm`。
- **默认模式**：`/etc/aikernel/console.d/default-mode.conf` 首行 `desktop` 才拉起桌面席位；`console` 或缺文件回文字控制台。console 版 ISO 不带该文件，desktop 版写 `desktop`；桌面组件全部卸载后回 `console`。串口始终是文字入口。

### 本地语音准备

原生席位在「设置 → 系统状态」显示录音／转写组件或本地模型缺失的原因。管理员可用 W-7 组件入口安装或卸载 `aik-desktop-voice`，安装校验包摘要和同版 OCC。运行件入 `/usr/local/libexec/aikernel/desktop-voice`，录音和转写持共享锁，操作期间拒绝卸载。卸载保留账号模型和会话。下一次登录重新探测语音组件。

系统也兼容管理员单独提供的 `/usr/bin/arecord` 和 `/usr/local/bin/whisper-cli`。需要播报时可另外安装 `/usr/bin/espeak-ng`。

普通用户在装机后执行 `aik-voice-model download`，或将可信的 Whisper tiny 文件带到本机并执行 `aik-voice-model import /path/to/ggml-tiny.bin`。命令校验固定版本的大小和 SHA-256，原子写入本账号私有的 `~/.local/share/aikernel/voice/ggml-tiny.bin`。可用 `aik-voice-model status` 复核，准备完成后重新登录桌面。模型来源为 [whisper.cpp 发布页](https://huggingface.co/ggerganov/whisper.cpp/blob/fb5ed9369c26eaf08392504d8446da431e0fffb9/ggml-tiny.bin)。

ISO 构建拒绝语音模型路径和 `ggml-*.bin`。

图文共用的登录链在本地 VGA 账号认证后创建 `aik-seat-audio`。录音仅接受当前本地会话内、与认证 UID 相符的进程，虚拟终端切走时关闭音频流和录音进程。录音子进程只能使用打包的固定 ALSA 配置和最多 30 秒的 PCM 参数，禁用附加 capabilities。普通账号继续受原有设备节点权限约束。串口及另行登录的同名账号不会接入本地席位的录音流。

真机声卡与麦克风、扬声器以及独立锁屏流程按 GUI 里程碑 5 验收。

## 已定的四条（2026-12-11 验收负责人按授权代定，依据 R07-7；随时可被用户推翻，备查于「等用户说」清单；细则进主任务书 DEC-10）

1. 启动时可选「普通桌面 / 桌面一 / 桌面二」，出厂选择普通桌面。系统级启停由机主决定，单个图形客户端崩溃只让该席位回到普通桌面。
2. 桌面二依赖桌面一以保留编辑、授权和确认入口。卸载桌面一前由用户明确决定是否一并卸载桌面二。
3. 卸载默认保留个人配置与画布原稿，清除选项仅处理明确列出的组件自有状态。
4. DEC-10 与冻结演示的安装记录的张力按此处理：DSK-07 新版出厂守卫覆盖冻结演示的已安装运行件，独立源代码保留作参考；已安装机器上的演示数据随其独立迁移项处理。

## 1. 归属与依赖

现役是整包。下表定义拆分后的所有权和引用证据。路径是已确认的现有位置，新增位置明确列于另表。目录前缀只表示允许分布范围，真正删除和覆盖看签名清单逐件记录；共享父目录可以拆给多个包。权限随属主与组件清单保全。

| 归属 | 基线文件与路径 | unit 或运行入口 | 状态与证据 |
|---|---|---|---|
| `aik-core` 必需 | 现有 `/usr/local/bin/occ`（当前合一程序）、`aikctl`、`aik-sandbox`、`aik-pqdump`，`/usr/local/sbin/{aistreamd,aipd,aikd,aikernel-api,autocondensed,aik-upgrade,aik-reset}`；`/etc/aikernel` 的 policy、模型层、streams 与 aipd 配置；内核 AI 面随内核槽走 | `aikernel-streams.service`、`aikernel-aipd.service`、`aikernel-memory.service`、`aikernel-api.service`、`autocondense.service`；备份、健康、升级提交、日志修整和盘检为核心维护单元 | `~/.occ/sessions.db`、快照、会话回放材料，系统审计、模型配置、SME 数据、W-7 事务历史。占位路径在 `user/ai-runtime/occ/occ.c:26–33`、`user/ai-runtime/occ/occ_tools/occ_tools.h:19,43`、`factory/etc/systemd/system/aikernel-memory.service:8`、`factory/usr/local/sbin/aik-upgrade:615–620`。已刷件与权限见 `packaging/factory/factory_manifest.py` 的清单条目与 `packaging/factory/refresh.py`，服务入口见相应 unit 的 ExecStart（streams:11、aipd:12、API:13、autocondense:13），维护单元见 `factory/README.md:9–21,77–80` |
| `aik-console` 必需 | `/usr/local/bin/aik-console`、发行版 fbterm、`/root/.fbtermrc` 模板、`/usr/local/bin/aik-ime`、`/usr/local/lib/aik-ime/`、`/usr/share/rime-data/`、`/etc/ld.so.conf.d/aik-ime.conf`、字体及控制台静音配置 | getty/登录席位 → aik-console；tty1 等进 fbterm 链，`ttyS*` 先走 aik-console 文本门（不直接进 occ） | UI 视图字号、偏好、`/var/log/aik-console`、登录提示状态。登录凭据和认证审计单列为共享保护资产。证据 `user/console/session/aik-console:85–106,244–255,313–331`、`factory/root/.fbtermrc:1–3`、`packaging/factory/refresh.py`、`packaging/iso/build-editions.sh` |
| 冻结 Web 演示 | `/opt/aikdesktop` 下运行件与静态数据；`/etc/systemd/system/aik-desktop.service` | 旧 unit 以独立账户监听回环，`/api/windows` 为 Web 界面数据 | `/var/lib/aikdesktop`。已核旧安装器落运行件、unit、状态目录与启用链接（旧安装器已归档；现役组件打包见 `build/desktop_component_pkg.py`），以及 `factory/etc/systemd/system/aik-desktop.service:1–29`、`user/desktop/web-demo/desktopd.c:566`、`factory/README.md:64,77–79`。不归入新桌面，现役镜像中的完整成员需 DSK-07 从 tar 实测。B5 起该演示由 `aik-console` 以席位用户拉起，聊天经 `occ --desktop-chat` 走同一 OCC，不再自读模型配置/直连模型；系统 unit 桌面版不 enable。B5.2 起 `/api/chat` 走 P/C/A 确认帧（W1 人工确认、W2 仅特权档确认），新增 `/api/chat/confirm` 与 `/api/model/config`（复用 `occ --desktop-model`，key 不进浏览器存储/日志）；静态壳三个端点均 503。B5.3 起桌面 occ 子进程显式置 `OCC_ORCH_TOOLS=0`（工具表不出现桌面执行不了的 task）；`/act` 出厂默认 403 `write_disabled`（`AIK_API_ALLOW_WRITE=1` 才写），审计记真实 uid/user；`~/.occ` 新建路径 0700/0600（存量不动） |
| `aik-desktop` 可选 | 桌面一，目前无新组件安装件。**注意同名撞车**：现役 W-7 组件 ID `aik-desktop` 装的是原生图形（`aik-desktop-graphics`），不是本行所指的新固定客户端；本行是拆分后的目标归属 | 新固定客户端，消费 occ 协议 | 界面布局呈现和窗口位置等私有状态；核心会话主权归 `aik-core` |
| `aik-canvas` 可选 | 桌面二，目前无新组件安装件 | 新画布渲染与用户侧订阅代理 | 用户模板、绑定、显式授权记录、画布设置与固定状态；核心审计归 `aik-core` |

拆分后 `aik-core` 无桌面反向依赖；`aik-console → aik-core`、`aik-desktop → aik-core + aik-console`、`aik-canvas → aik-desktop + aik-core`。版本约束写成区间和所需协议能力；不满足即拒装或提示升级。桌面渲染与核心保护目录之间以 [occ 服务协议](../ai-runtime/occ-protocol-v0.md) 和 [画布协议](canvas-protocol-v0.md) 交互。核心出现故障时图形客户端应退出到文字前端并显示服务不可用；控制台仍能给出登录和本地恢复入口。普通桌面优先有可用的控制台维护路径，不能依赖图形功能更新。

### 新增位置与目录边界

| 组件 | 只读程序、资产与配置 | unit（拟定；**规格未实装**，单元名与目录均为提案） | 私有状态范围 |
|---|---|---|---|
| `aik-core` | `/usr/local/libexec/aikernel/core/` 的 occd 与协议实现，现有公共 occ 入口保留兼容；`/etc/aikernel/core.d/` | `aik-occd@.service` 或可验证按 UID 启动器 | `/var/lib/aikernel/core/`、`/run/aikernel/occ/<uid>/`，保留基线会话、审计位置直到受控迁移 |
| `aik-console` | `/usr/local/libexec/aikernel/console/`，文字客户端/托管器；`/etc/aikernel/console.d/` | `aik-console@.service` 或现役登录席位入口 | `/var/lib/aikernel/console/` 和用户的 `$XDG_STATE_HOME/aikernel/console/`；席位运行态 `/run/aikernel/console/` |
| `aik-desktop` | `/usr/local/libexec/aikernel/desktop/`，`/usr/local/share/aikernel/desktop/`，`/etc/aikernel/desktop.d/` | `aik-visual-desktop@.service`，静态启动模板，由席位托管器调度；名称与旧演示区分 | `/var/lib/aikernel/desktop/`、`$XDG_STATE_HOME/aikernel/desktop/`、`/run/aikernel/desktop/` |
| `aik-canvas` | `/usr/local/libexec/aikernel/canvas/`，`/usr/local/share/aikernel/canvas/` 模板，`/etc/aikernel/canvas.d/` | `aik-canvas@.service`，由席位启动；用户画布工厂缺省停用 | `/var/lib/aikernel/canvas/`、`$XDG_STATE_HOME/aikernel/canvas/`、`/run/aikernel/canvas/` |

`XDG_STATE_HOME` 未设置时取认证用户 `~/.local/state`，已配置时在当前身份下检查受控目录与属主。系统级卸载不会扫描任意 HOME 或容器挂载。选择清除的用户状态需要明确列出 UID、目录归属、卷以及保存期限，再用该 UID 的受限清理入口执行；离线用户保留，等待其下次批准清理。系统状态与用户可扩展配置不要混在安装文件清单。会话与审计不受任何桌面事务影响，按核心的独立保留规则清理。

### 待定归属与迁移

- `occ` 当前合一二进制在拆出服务前由核心单独拥有；文本前端分离后单独入 `aik-console`。`~/.occ` 内未知文件逐项验明归属后才迁移，初期原目录整体按核心保护资产看待。
- `console-gate.last` 当前全局，按 CON-11 的席位修复迁成受保护的分席位提示状态。根账号门、认证审计交给核心或已认可的登录辅助进程，组件复位均保护这些文件。基线定义见 `user/console/session/aik-console:93–96`。
- 底层 getty 配置、字体包及 fbterm 的包管理归属须对 ISO 和基础系统的正式清单完成对账，发现共享件则由基础层拥有，组件只能声明运行依赖。【未核】整包内逐件 dpkg 所属。
- 17.11.1 从 `b436d06` 打版后，洁净换装实测 `/opt/aikdesktop/desktopd` 可执行，`/var/lib/aikdesktop/` 与旧单元均在，`aik-desktop.service` 已启用且运行。现有卫生门只拦其中一份旧 service 副本（`packaging/iso/build-editions.sh`）。B5 起桌面版不再建该系统 unit 的启用链接（web 桌面改为席位进程），归档内的完整成员及启用链接形态待 DSK-07 对照 tar。

## 2. 制品与安装

沿用 W-7 用户态渠道 `aik-upgrade install userland` 的逐件清单、校验和回滚。现格式为 tar.gz 内的 `manifest.tsv`（sha256、mode、owner:group、type、path）和 `files/`，详见 `factory/usr/local/sbin/aik-upgrade:606–620`。新增组件元数据 `component.json`，列出 `format,id,version,arch,required,depends,capabilities,manifest_sha256,units,owned_state,factory_templates`（13 字段元数据；**规格未实装**——现役预览包的 `component.json` 尚未含全部 13 字段，字段集冻结于 DSK-06 施工）。组件类型严格枚举，元数据与件清单一起由发布信任链签名，声明所有权不得越出组件路径预置界线。内部命令不接受任意安装后钩子；保持安装包数据、程序与管理器的执行边界。离线用同一组包、依赖、签名和索引，在本机拥有预装信任材料时校验。安装后默认停用可选件，用户从控制台切换席位后开启。

先获取版本清单与可信制品，检查依赖、路径冲突、签名/清单绑定、包内容大小、成员类型、链接目标及逐件散列。无论在线离线都在接触目标路径前验完。核验安装目录每一级防越界，暂存目录属 root；对包格式的扩展需先更新安全解包验证并禁止链路重定向。开始事务后锁全局组件索引，备份旧文件和启用态，按 W-7 安装与复验，原子提交组件记录。首次安装的运行时状态由组件以正确 UID 初始化。有效打印收据展示组件、版本、件数、所需能力和事务 ID。安装中断恢复规则见 §3。DEC-03 制品库提供可按组件、架构、版本检索的签名摘要与发布来源；ENG-05 提供核心/控制台出厂锁定清单；ENG-07 提供逐件散列与可追溯构建配方。源树只留配方、文档、锁定清单和测试（`docs/standards/tree-charter.md`；行号锚为迁移前 `docs/architecture/engineering/tree-charter.md:20–47` 口径，2026-12-13 改路径）。

## 3. 卸载、回滚与复位

- **依赖检查。** 拒绝卸载任何必需件。被可选件依赖时显示反向依赖并拒绝单件卸载；明确选择级联的事务先卸 `aik-canvas`，后卸 `aik-desktop`。事务前确认文字席位入口和占用情况。
- **停席位。** 如当前模式受影响，先切回文字链，保证可重获操作通路。撤销桌面连接的驱动权和确认权，等待进程收口、停止 unit，撤下激活链接。保留普通控制台和核心；同一 UID 中其他会话继续按服务规则处理。
- **移除文件。** 依据已验证的安装记录逐件核查当前类型、属主与摘要；本地改过的配置明确列出，按“保留并隔离”缺省处理。禁止清除共享父目录中的他件。服务缓存和注册索引重新生成，提交前验证 unit 与可选包记录一致。
- **保留或清除状态。** 默认保留组件所有的系统与用户状态目录，撤去自动恢复标记。明确清除时先把列出的状态移动至事务暂存隔离，终态提交且保留期结束才物理删除，报出清除结果。只用已经核验的目录句柄操作。恢复或重新安装个人画布前，以旧 manifest 和当前权限重审。
- **中途失败。** 持久化事务 ID、计划、旧 manifest、旧 unit/模式、逐件变更和墓碑。修改文件前先刷盘备份；异常时从日志判断是回滚还是完成提交后的清理。回滚按相反顺序恢复文件、链接和状态，再按安全策略重启；恢复失败保持普通桌面、禁用有冲突组件并记录准确阶段，支持同 ID 重试。组件回滚选对应事务而非全机“最近一次”。
- **组件复位。** 停组件后备份它自己的状态，校验模板后原子写入并恢复权限，重建索引并审计。恢复默认普通桌面，或让单个画布回组件模板且保持停用。会话、审计、模型、系统账号、凭据、网络、SME、内核都走各自的核心管理口。核心保留现有独立数据面复位路径，不把普通桌面复位转成全局擦除。

给机主的查询接口设为 `aik-upgrade status components`（显示已安装/启用/残留/事务态）、`aik-upgrade uninstall component <id> [--purge-state]`、`aik-reset --component <id>`。**状态：部分实装**——`aik-upgrade status components` 与 `uninstall component` 已随 DSK-06 预览包实装（见「DSK-06 预览包实装切片」节）；`--purge-state` 与 `aik-reset --component` 仍是规格未实装的拟新增 CLI 形式。与现有脚本对接点：

| 入口 | 基线 | DSK-06 追加 |
|---|---|---|
| `aik-upgrade` | `factory/usr/local/sbin/aik-upgrade:879–937` 装前验证、备份、逐件应用、失败恢复；:939–952 从最近一个 W-7 备份回滚；:962–983 主分发 | 在展开安装包前验证可信制品摘要与根元数据种类，在安装预检与 manifest 解析时核对签名成员范围，装完前提交归属索引。沿同一事务机制加 uninstall 分支、依赖图、选择事务 ID 的回滚。保留既有散件格式用于老调用，阻止旧入口覆盖归属已登记的可选件 |
| `aik-reset` | `factory/usr/local/sbin/aik-reset:111–146,164–193` 解析整机选项后转交备份、轮换 API token、归档旧会话、按需清 SME | 增加 `--component` 并在整机确认与第一项副作用之前分流，组件范围内持久事务。组件分支与 `--keep-cloud/--wipe-sme` 混用为参数错误。保留原整机入口的契约 |

## 4. 恢复到普通桌面

`/etc/aikernel/console.d/default-mode.conf` 由核心/控制台接口写入，为系统默认模式 `console/desktop/canvas`，出厂是 `console`。17.15.0 的 ISO 里由 `packaging/iso/build-editions.sh` 写：桌面版 `desktop`，console 版不带该文件；组件卸载时回到 `console`。每 UID 持久选择置入控制台自己的用户状态，经可信 UI 确认修改。席位监督器登录后按“本次临时选择 → 已安装且允许的个人选择 → 系统缺省 → console”解析。串口始终提供文字入口。卸载、版本不符、启动失败、心跳连续丢失、进程结束或 VT 接管失败时释放图形资源、停止相应 scope，再进既有文字客户端。连续失败记录本次席位回退锁，避免重启环；用户可以从文字链确认后重试启用。所有回退按实际认证 UID 建连接，保留当前会话与历史。

回退成功须同时满足：文字登录及两个语言档可用、VGA 和串口入口可访问、旧的会话和审计仍在、核心守护及协议监听正常、无可选包 unit 进程或启动链接、没有当前选中已卸载包的有效模式。静态显示能回到文字仅是第一个观测点。

## 5. DSK-06/07 验收

| 编号 | 操作 | 判据 |
|---|---|---|
| 06-1 | 全新安装桌面一，再装桌面二；另做离线安装 | 包摘要、签名、依赖和所有权可查；安装后未自动接管登录；个人启用后服务连接 UID 正确 |
| 06-2 | 伪造清单、改件、符号链越界、装包路径碰撞、架构错、依赖不符 | 每类在写目标前被拒；已装组件、系统状态和已知散列一致 |
| 06-3 | 从活动的画布席位启动卸载，分别覆盖保留状态、清除状态、依赖拒绝、显式级联、必需件拒绝四类边界 | 提示与实际归属一致，文字席位正常；默认保留用户原稿。清除只作用于明确 UID 的桌面状态，核心会话、模型与审计字节保全 |
| 06-4 | 分别在备份、更新文件、更新 unit、更新状态、提交阶段注入失败与重启 | 无未记录半装态，日志能判定恢复动作；幂等重试；恢复后的 unit、文件散列和有效默认模式一致 |
| 06-5 | 复位桌面一、单画布、整画布组件，覆盖用户无模板与模板损坏 | 作用域内恢复经过校验的模板，失败保留旧状态。整机 token、配置、会话及记忆散列未变 |
| 06-6 | 模拟退出、挂死、掉帧缓冲和失去核心 socket | 资源交还文字席位，用户能登入、中文输入和看历史。串口始终可恢复，回退不重启核心守护 |
| 06-7 | 双可选件卸载后跑既有 pty、协议差分、全量门禁 | 普通桌面与出厂默认一致；会话可读、审计连续，全部既有测试通过 |
| 07-1 | 对 ISO 内根文件系统 tar 的清单校验 | 必需件及已锁定内容命中；桌面一、二的 units、二进制、默认模式、pkg manifest、缓存路径和 enable 链接零命中；正反样本覆盖路径规范化 |
| 07-2 | 在出厂证据中验证冻结演示路径和 unit | 源码可保留，默认 ISO 无 Web 演示运行件、状态和启用链接。旧设备的演示私有数据按迁移计划保留 |
| 07-3 | 新 ISO 首启与第二次登录跑台架 | 普通文字链是实际默认；中文候选可用；席位没有可选件依赖。用明确构建 ID 和件摘要核验 |
| 07-4 | 把已签可选件装到洁净镜像，再卸掉 | 主仓验证可选组件清单保持真实；回到 07-3 的结果 |

DSK-07 在 `packaging/iso/build-editions.sh` 同一 tar 断言阶段加入包所有权驱动的必需/禁入清单校验，检查实际归档成员和 unit 链接的相对规范路径。使用已存在的台架启动链验运行态，不靠静态字符串推定登录结果。

### 11-26 首棒验收口径

G 文字外壳是定向构建的开发试验件。它没有安装入口，也不进入 `make world` 或出厂制品。可选图形组件的安装、启用、停用、卸载通过后续正式组件入口单独验证，清理开发夹具不计作卸载通过。

卸载图形包前，先把受影响的席位交回文字控制台。卸载后须实证原认证用户能登录并读回同一会话，串口恢复入口可用，核心服务仍运行。默认保留个人画布目录、资产和历史，重新安装时用当前格式和许可复核。只有独立确认的组件自有数据清除才能移除这些数据。单画布恢复出厂布局按画布协议 §2.1 追加版本，其作用域独立于组件复位和整机复位。

### G 路线用户单元与整机卸载验收的边界（11-26）

用户 socket 和按连接的只读服务单元位于 user/ai-runtime/observation/systemd。组件停用先停止 socket，由 PartOf 停止活动的观察实例，再撤下相应用户单元。会话数据库沿核心所有权和 WAL 口径读写，图形观察组件默认保留它。真实安装件、席位回退和卸载事务仍按 DSK-06/07 验收。

L1 的 `test-systemd` 隔离门只临时链接唯一测试单位、启动测试 socket、停止并撤下这些链接。夹具以真实测试库校验保留原数据，所得证据登记为生命周期前置验证。

### DSK-06 预览包实装切片（11-27）

`aik-upgrade install userland --component aik-desktop PACKAGE SHA256` 接收开发预览包。
普通 W-7 的散件视图、回滚记录和组件视图各按自己的事务维护。组件包包含三件 ELF、固定
`component.json` 及逐件 W-7 清单。管理员提供可信摘要。依赖绑定同版 OCC 的字节摘要，
并核对文字控制台入口可执行。预览卸载命令为 `aik-upgrade uninstall component aik-desktop`，
组件状态查询为 `aik-upgrade status components`。

组件落在 `/usr/local/libexec/aikernel/desktop`，安装回执位于目录内部。先在同父目录准备完整目录，
核对内容，再一次改名。卸载逐件复核摘要、权限和归属，再改名移出可执行路径，清理阶段可以重试。
工作台和同包帮助进程持共享锁，安装或卸载持独占锁。预览卸载先手动退出，运行中拒绝移除。
局部修改或未知文件造成冲突时保留现场。默认只移除包所有的三个文件和回执，用户词典、画布、
模型配置、会话和其他 W-7 备份都留在原归属目录。

手动运行图形客户端时可用 `--bridge` 在同一 UID 下开一条私有观察连接，退出回收帮助进程。
预览包无开机服务与默认模式切换。出厂 tar 检查拒绝该包目录、未清理事务和组件锁，
安装管理脚本按出厂清单校验。正式签名、认证席位托管、选择性复位、画布包和 142 验收仍按对应任务走。

### B7-1 双 ISO 与完整卸载实装切片（17.15.0）

`packaging/iso/build-editions.sh` 在同一出厂副本上先出 console 再改桌面：两个 ISO 的
`/etc/aikernel/edition` 分别为 `console\n`、`desktop\n`；桌面版另写
`/etc/aikernel/console.d/default-mode.conf`=`desktop\n`。console 版在打包前删掉该模式文件，
`packaging/iso/build.sh` 的 TAR_DENY 再拒绝 `opt/aikdesktop`、`aik-desktop.service`（含 wants
链接）、`usr/bin/Xvfb`、`var/lib/aikernel/components/aik-desktop-web` 与
`etc/aikernel/console.d/default-mode.conf`。桌面分支在 `build.sh` 里断言 edition 标记、
`aik-desktop`/`aik-desktop-x11`/`aik-desktop-web` 三个组件 installed 且无待清理、Xvfb 与
Web `desktopd` 可执行、`X11-RUNTIME.json` 与 unit 在位、wants 链接不在、默认模式为 `desktop`。

Web 桌面不再从出厂种子复制：`build/desktop_component_pkg.py --web --source-dir <仓内
web-demo> --unit <unit 文件> --occ <出厂 occ>` 产出 `aik-desktop-web` 包，再以
`aik-upgrade install userland --component aik-desktop-web <包> <sha256>` 装入；卸载为
`aik-upgrade uninstall component aik-desktop-web`，组件状态用 `aik-upgrade status components`。
X11 运行时 `aik-desktop-x11-runtime` 由 `packaging/desktop/stage_x11_runtime.py` 铺设，
卸载命令为 `aik-upgrade uninstall component aik-desktop-x11-runtime`，恢复用
`aik-upgrade install userland --component aik-desktop-x11-runtime`（无包参数，按出厂件恢复）。
完整移除顺序为 native → x11 → x11-runtime → web；重装先恢复 x11-runtime，再 native/x11/web。

`user/desktop/web-demo/desktopd.c` 在参数解析后、任何席位/状态初始化前读模式文件
（`AIK_DESKTOP_MODE_FILE` 可覆盖，缺省 `/etc/aikernel/console.d/default-mode.conf`）：首行去
首尾空白等于 `desktop` 才继续；其它值向 stderr 打一行 `desktopd: mode=<x>; desktop seat
disabled` 并以 0 退出（文字回退）；文件不存在（ENOENT）按存量镜像兼容继续；其它读错误以 1
退出（fail-closed）。`tests/desktop/web-demo/test_mode_file.py` 覆盖 console/canvas 拒绝、
缺省文件继续和读错误三类。

`tests/packaging/edition_acceptance.py` 新增必填 `--edition {console,desktop}`；桌面版另需
`--desktop-web-package` 并新增主机侧生命周期章：逐文件 sha256 快照
`/home/admin/.occ`、`/home/admin/.aikernel`、`/home/admin/.autocondense` 与 `/opt/sme/data`；
按上述顺序卸载四个组件并断言状态、件、unit、模式与快照不变；独立 tag 起一轮文字机验
session-start 且无 desktop-start；再从挂载盘 `var/tmp` 重装并断言桌面件、unit、`desktop`
模式回来且用户状态不变，打 `DESKTOP_FULL_UNINSTALL`/`DESKTOP_FULL_REINSTALL`。

### B7-2 图形登录卡实装切片（17.15.0）

认证核与会话链不动：桌面版 VGA 席位的 `aik-console` 仍以同一组门环境起
`occ --console-gate-only`，会话阶段仍以同一路径起真 fbterm。新增的只是门阶段的显示与
键序驱动：

- `factory/usr/local/bin/fbterm`（0755，出厂底座，两版都有）按
  `AIK_CONSOLE_GATE_ONLY=1` 且 `/usr/local/libexec/aikernel/aik-greeter` 可执行转给
  greeter；否则 `exec /usr/bin/fbterm`。认证后的会话阶段不带该标记，因此始终是真 fbterm。
- `user/console/greeter/aik-greeter`（Python 3，仅标准库，内嵌 8x16 ASCII + 16x16 CJK
  位图）只随 `aik-desktop-web` 组件包安装。它打开 `/dev/fb0`（32/24/16bpp，读取
  `FBIOGET_VSCREENINFO/FSCREENINFO` 后 mmap），绘制 AIKernel 登录卡；LOGIN 用
  `AIK_CONSOLE_GATE_LAST` 预填用户名、初始焦点在密码框；SETUP（gate 文件不存在/空）
  显示两个密码框和“首次使用：设置 admin 密码（≥6 位）”。Tab/Enter/Backspace/Esc 是
  终端 raw 键码（0x09/0x0d/0x7f/0x1b）。
- 提交时 greeter 用 `pty.fork()` 起 occ（继承全部环境，不增删 gate 变量，winsize 80x24），
  LOGIN 只在用户名与预填不同时先 Tab/Backspace×旧长/用户名/Tab，再送密码+Enter；SETUP
  送 password+Enter、短延时、confirm+Enter。成功判据是子进程 exit 0 且
  `/run/aik-console-gate.vga` 为 `2 0 <合法用户>`（SETUP 为 admin）。失败后 ~4s 未退出则
  kill；greeter 只读 gate 文件第 4 段显示“登录失败（第 N 次）/尝试过多，冷却 10 秒…”，
  不写 gate/.last/marker，也不自行放行。3 错后的冷却由 gate 执行；greeter 在文件计数
  ≥3 时等冷却结束再向同一 occ 重发一次密码，让 gate 自己清计数并验密。
- 进程/PTY/映射任一初始化失败都 `exec /usr/bin/fbterm "$@"` 回文字门；画卡前向 stdout
  打印并 flush `+------------------------------------------+` 与 `AIKernel 登录` 或
  `首次使用：设置 admin 密码（≥6 位）`。这两行走 VGA tty1，串口席位不经过 fbterm，
  串口日志看不到；VGA 台架用 QEMU `screendump` 取证（`greeter-setup/login.ppm`，
  见 `~/k10-evidence/b7-1201/greeter-probe-v4/`）。
- 构建与验收：`build/desktop_component_pkg.py --web` 只多打包 greeter 一件（0755，
  `--greeter` 可覆盖源路径），32MiB 上限与确定性不变；`desktop-extra-component` 的
  allowed/required 只加 greeter，卸载 Web 组件先切回 console 模式再逐件删除，包装器留在
  底座。`build.sh` 对两版断言 `/usr/local/bin/fbterm`，桌面版断言 greeter 可执行，console
  版用 TAR_DENY 拒绝 greeter。`tests/packaging/test_desktop_extra_component.py` 覆盖 Web 包
  成员/必含/卸载/回滚与底座包装器分支；`tests/console/test_aik_greeter.py` 用假 occ 覆盖
  PTY 键序、门文件解析、marker 判定、4s 失败 kill 与冷却重提；`edition_acceptance.py`
  对 console 断言 greeter 不存在，对 desktop 断言存在，完整卸载后断言 greeter 消失而包装器
  仍在，重装后 greeter 恢复。

## 未决问题

- DSK-03 选定 per-UID 监督器实现，DSK-06 据此冻结 unit 的真实名字及失败回退入口。【状态：提案，未实装】
- DSK-07 按实际发布物做旧 Web demo 归属与迁移盘点。17.11.1 的启用态已实测，完整归档内容待对账。
- ENG-05/07 提供基础包/共享件的精确归属与锁定清单后，替换本契约中暂列为基础层的文件前缀。

### 原生席位与可选语音

完成现有控制台认证后，桌面版在 VGA 上以该账号及原组尝试原生入口。入口只尝试当前用户能打开的显示设备和相对指针，使用已认证文字席位传入的终端。图形进程、观察服务和 OCC 子进程维持同一 UID。普通用户的会话从其原有会话库打开，缺会话才由 OCC 建立。设备、组件或库不可用时恢复同一账号的文字会话。兼容 Web 组件的既有席位路径可继续使用。

原生 `desktop-seat` 同时接受已安装的本地录音、转写和可选播报程序。Whisper tiny 在装机后放进用户自己的 `~/.local/share/aikernel/voice/ggml-tiny.bin`。语音仍经原 OCC 确认和审计。语音对话需要在当前席位显式开启，松手才送出语音。已有文字草稿仍由用户确认发送。切换 VT、离开席位或关闭录音入口时结束采集或播报。

### 普通图形席位的设备访问

aik-console 通过认证后启动席位设备代理。系统进程保留真实帧缓冲和鼠标设备。普通账号的桌面进程用私有共享像素缓冲呈现画面，并通过私有套接字接收经过筛选的指针事件。设备代理只对当前前台图形席位复制画面和发送指针事件。退出时恢复文字席位。文字控制台通过同一认证和 AI 执行路径，按出厂版本决定组件是否在位。
