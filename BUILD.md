# 构建与验证

本指南覆盖用户态构建、校验、Linux 6.18.66 开发内核构建和出厂打版。正式交付基线是
**0.1.0-alpha.17.15.0 v5**（内核 6.18.66，B7 双 ISO、桌面可卸、图形登录卡与
首启指南/入场动画），具体见 [README.md](README.md) 和
[该版发布说明](build/RELEASE-NOTES.txt)。第 5 节描述当前分支的打包入口。

## 0. 一条命令（日常口径）

源码仓根（`system/`）的 `Makefile` 提供以下入口。

| 命令 | 做什么 | 前置 |
|---|---|---|
| `make world` | 构建全部一方用户态件（依赖序串行，任一步失败即停） | 见下方「前置条件」 |
| `make test` | 聚合以下门禁并给统一汇总：`../tests/ai-runtime/suite/run_all.sh` + 六套记忆门禁（engine / retrieval / smeconfig / space / smehttp / store）+ 出厂能力审计 `audit_occ_capabilities.py --check`；任一项红即退出非零并逐项列名 | 先跑过 `make world`（部分门要用仓内构建件） |
| `make check` | 轻量门（不构建）：树宪章 `check_tree.sh` + 出厂能力审计 | 无 |
| `make iso` | 打版出 ISO：先做 root / `build/VERSION` / 出厂树可写 前置检查，通过后依次跑 `packaging/factory/refresh.py`、`packaging/iso/build.sh` | **只在打版机以 root 跑**，且先跑过 `make world` |
| `make clean` | 只清构建产物（复用各子目录 clean；不删仓内跟踪的同源锚二进制，不碰出厂树） | 无 |

```bash
make world     # 1) mbedTLS 2) store->space->retrieval->smeconfig->engine
               # 3) aik-sandbox/aik-compat/aik-gcm（aikernel-shell/ai 已退役）
               # 4) aistreamd(+aik-pqdump) 5) occ 6) aipd/smehttp(aikd)/tlsgw/autocondense
               # 7) aik-ime（条件件）→ 逐件产物核对
make check     # 树宪章 + 出厂能力审计（提交前必跑）
make test      # run_all + 六套记忆门禁 + 能力审计 → SUMMARY
```

`make world` 的产物清单（逐件在位核对，缺任一件即非零退出；共 14 项，加条件件
`aik-ime` 为 15 项。B2 起 `aikernel-shell` 与 `ai` 已退役，不在清单内）：

```text
user/ai-runtime/occ/occ                 user/services/event-stream/aistreamd
user/services/event-stream/aik-pqdump    user/services/aipd/aipd
user/ai-runtime/aik-sandbox             user/ai-runtime/aik-compat
user/ai-runtime/aik-gcm                 user/sme/service/smehttp
user/sme/service/aikd            user/services/tls-gateway/aik-tls-gateway
user/ai-runtime/context/autocondensed
user/ai-runtime/context/autocondense-mcp
user/ai-runtime/context/autocondense-hook
user/services/aikctl/aikctl（Python，无构建步，只核对在位）
user/input-method/aikime/aik-ime（条件件，见下）
```

### 前置条件

- **机器**：已验证的发布构建环境为 L1（Ubuntu 22.04）。ISO 打包脚本依赖该机基础资产。
- **工具链**：GCC 11、GNU ld 2.38（链接器锁 `gold`）、GNU make、Python 3.10、`ar`/`zlib` 开发包。
- **mbedTLS**：源码及生成文件随仓保存（`third_party/mbedtls`），`make world`
  按需构建三份静态库。正常构建复用已入库的 PSA 生成文件，显式 `GEN_FILES=1` 才按
  时间戳决定是否再生成。`76a922e` 曾在全新检出时因缺少 `mbedtls_framework` 失败，
  修复后已从无预建 mbedTLS 的检出完成 17 件用户态构建（B2 退役前口径；
  现行为 15 件，`aikernel-shell` 与 `ai` 已退出构建面）。
- **静态库链**：记忆层五库由 `make world` 按 `store → space → retrieval → smeconfig → engine` 串行产出；**不要**在别处并发构建它们（并发写会产出坏库）。
- **aik-ime（条件件）**：需要勘探基座的 librime 静态库，默认路径 `$(AIK_BUILD_HOME)/p55-poc/librime/build/lib/librime.a`（`AIK_BUILD_HOME` 默认 `$(HOME)`，旧布局兼容；L1 新构建根为 `~/aikernel-build`），可用 `make world AIK_IME_RIME_LIB=<路径>` 覆盖。**不在位时 `make world` 打印 `SKIP aik-ime` 并继续**（不静默、不算失败）；在位则必须建出来，否则判 MISS。
- **make iso 额外**：root 权限、有效的 `build/VERSION` 和可写的出厂树。顶层的
  `FACTORY_ROOT` 只决定预检目录，刷新脚本与 ISO 脚本另有实际输入路径。内核、initrd、
  GRUB 配置和待装构建件还须通过各自脚本的核验。

### 失败处理

- `make world`：任一步失败即停在该步（`set -e` 语义），看最后一行 `make: *** [Makefile:NN: world] Error`；修正后重跑同一条命令（各子目录增量构建）。
- `make test`：末尾 `SUMMARY: pass=N fail=M` 与 `FAILED: <逐项名>`；单套日志由 run_all 落在 `/tmp/aik-*.log`。
- 干净重建：`make clean && make world`（`make clean` 不动 mbedtls 第三方库与出厂树，需要连第三方一起清时手工清 `third_party/mbedtls/library`）。

## 1. 环境

发布构建使用：

- Ubuntu 22.04（构建机）
- GCC 11.4.0、GNU ld 2.38
- GNU make、Python 3.10
- `grub-mkrescue`（ISO）、QEMU（装机/盘引导冒烟，可选）
- 建议 8 vCPU / 8 GiB 内存 / ≥10 GiB 空闲磁盘

Linux 内核 6.18.66 从 <https://cdn.kernel.org/pub/linux/kernel/v6.x/> 获取。不要使用发行版内核源码替换。

## 2. 内核

```bash
SRC=/path/to/system                  # 源码仓根
# 构建根：L1 新布局为 ~/aikernel-build；旧布局可用 AIK_BUILD_HOME="$HOME" 兼容
cd "${AIK_BUILD_HOME:-$HOME}"
tar -xf linux-6.18.66.tar.xz
bash "$SRC/kernel/apply-overlays.sh" "$PWD/linux-6.18.66"
cp "$SRC/kernel/configs/development.config" linux-6.18.66/.config

cd linux-6.18.66
make -j3
```

`kernel/apply-overlays.sh` 会按 `kernel/overlays/MANIFEST.sha256` 逐文件复制并校验，将框架与内核 Agent 装入 Linux 所需的 `AIKernel/` 与 `agent/`。**不要**用 `rsync -a kernel/overlays/` 整目录覆盖：`kernel/overlays/README.md` 与 `MANIFEST.sha256` 是仓库元数据，不属于内核树。

上述命令构建开发内核。开发配置开启通用 HDA、Realtek HDA 编解码器和 USB 音频。两版集成时从同一套内核配置构建，只有桌面版按需装入语音应用组件。沿用预编译内核的旧 ISO 仍使用其原有驱动配置。

仓根 `.config` 与出厂实配存在差异，实配归档与跨环境复现尚待
完成。当前 ISO 打包由 `packaging/iso/build.sh` 核对打版机存档的 6.18.66 `bzImage`
（B6/B1 后 md5 `939943c4…`）与同树 `softdog.ko`（`0bb563a6…`）。开发构建所得
`bzImage` 的校验值还受路径、时间戳与工具链影响。

复验同一版本的重建内核时，在已核验的内核构建目录生成候选清单。

```sh
sha256sum .config arch/x86/boot/bzImage drivers/watchdog/softdog.ko > kernel-SHA256SUMS
```

两版打包都传入同一个 `AIK_KERNEL_BUILD` 和 `AIK_KERNEL_SHA256SUMS`。打包检查配置、镜像、软看门狗摘要和内核发行号，并核对光盘归档里的软看门狗与本次构建件相同。默认路径随 `AIK_BUILD_HOME`（默认 `$HOME`；L1 新构建根 `~/aikernel-build`，旧布局设 `AIK_BUILD_HOME=$HOME` 兼容）派生：出厂树 `$AIK_BUILD_HOME/w7i-rootfs`、librime `$AIK_BUILD_HOME/p55-poc`，6.18.66 树建议置于 `$AIK_BUILD_HOME/linux-6.18.66` 并显式传入 `AIK_KERNEL_BUILD`。桌面版可通过 `AIK_DESKTOP_VOICE_PACKAGE` 传入与本次 OCC 匹配的语音组件。

历史参照保留在原发布线记录中。alpha.12.0 的 #59 发布构建时间为
`Tue Oct 20 20:46:18 CST 2026`，该历史产物的 MD5 为
`a50cafa6285bbef0f0a2011923481d8f`。

顶层接入已在 overlay 中：

- `Makefile`：`core-y += AIKernel/`
- `Kconfig`：`source "agent/Kconfig"`、`source "AIKernel/Kconfig"`
- `Kbuild`：`obj-$(CONFIG_AI_AGENT) += agent/`

## 3. 用户态控制台

日常用顶层入口（源码仓根 `system/`）：

```bash
make world     # 全部一方用户态件，见第 0 节
```

只重建运行时组件时（传统口径，产物与 `make world` 同位置）：

```bash
cd user/ai-runtime
make -j1          # Makefile 已设置 .NOTPARALLEL，禁止并发构建
```

产物：

- `aik-sandbox`（沙箱子智能体二进制）
- `aik-compat`（compat probe 生产 CLI 面）
- `aik-gcm`（corpus 包加密面）
- `occ` / `aistreamd`（出厂在役件；occ TUI 为系统默认交互入口，当前出厂刷新从构建清单取件）
- **退役（B2）**：`aikernel-shell` 与 `ai` 已退役——不进 `make world`、不进出厂；
  `shell/` 源码与显式目标保留，供开发/测试做源码级构建
  （`make ai` / `make aikernel-shell`，非产品入口，不由 `all` / `install` 触发）。

安装（可选）：

```bash
sudo make install
```

B2 起 `make install` 只安装其它出厂件（沙箱、aistreamd、autocondense），
不再把 `ai` / `aikernel-shell` 装到 `/usr/local/bin`。

`tools.json`、`tools.openai.json`、`tools-sandbox.json`、`tool_catalog.txt` 在 `user/ai-runtime/` 下以符号链接指向 `user/ai-runtime/executor/` 的生成物。常规检出请保留这些链接。Windows 检出请使用 WSL/Linux 或开启符号链接支持。

### 可选 AI 操作台图形预览

`user/desktop/native` 为 DSK-05 的独立 C 图形预览。它复用桌面观察客户端，在 RGB
帧缓冲内排版，使用 FreeType 绘制中文，原子更新指定的 1440×900 PNG。构建端需要
FreeType、libpng 开发头及 `pkg-config`，也可以显式传 `DISPLAY_CFLAGS` 与
`DISPLAY_LIBS`。默认测试使用 Noto Sans CJK SC，其他字体通过 `FONT`、`FONT_FACE` 选择。

```sh
make -C user/desktop/native BUILD_DIR=/tmp/aik-graphics-build test
```

测试同时构建现有只读桥，在临时会话库和 Unix socket 上验证工作台、设置、任务变更通知、翻页和刷新。
单独运行时，参数是输出 PNG、字体文件、字体索引、可选私有 socket 和会话 ID。工作台显示该会话的近期
任务。支持工作台快照的观察桥还会提供最近八个会话的状态。按 `v` 加回车打开会话总览，
用鼠标或数字键选择。跨会话通知保留所属会话与任务，打开后定位到该任务。
设置集中显示本机 CPU、RAM、根分区和负载。Linux 定时器每两秒更新带时间的读数，CPU
利用率从累计计数差值计算。AI 记忆授权仍待接入。模型配置预览见下文。
也可以在已取得设备权限的当前前台 Linux 虚拟终端上，显式指定帧缓冲和相对鼠标：

```sh
aik-desktop-graphics --fb /dev/fb0 /dev/tty1 /dev/input/eventN FONT FACE_INDEX SOCKET SESSION_ID
```

选择本席位实际的相对鼠标设备。可点击任务、通知、设置、历史按钮或退出。键盘输入后按回车，
`j` / `k` 选择任务，`c` 切换任务与原会话，`s` 打开或收起设置，`n` 查看任务变更通知，
`p` / `r` 访更早记录或刷新，`q` 退出。
可选纯文字对话预览在字体索引后追加 `--chat /absolute/occ /absolute/sessions.db`。
会话库须与只读桥打开的库一致。按 I 或点输入框进入编辑，Enter 发送，Esc 结束编辑，Ctrl+U 清空。
流式回复可按 X 或点「停止」，收口后按原会话重读历史。此入口使用现有模型配置。工具审批和正式席位仍需后续验收。
`make -C user/desktop/native BUILD_DIR=/tmp/aik-graphics-build test-chat` 使用本地模拟模型和临时会话库。

要在聊天区用拼音，先运行 `make -C user/input-method/aikime`，再在会话库路径后接
`--ime /absolute/aik-ime`，指向本次编出的帮助进程。与文字控制台共用 librime 和词典，
默认从 `/usr/share/rime-data` 读取，L1 可通过 `AIK_IME_DATA` 指向现有的共享数据目录（测试 Makefile 的 `RIME_DATA` 默认 `$(AIK_BUILD_HOME)/p55-poc/rime-data`，旧布局兼容）。
桌面用户词典默认在 `$XDG_DATA_HOME/aikernel/desktop-ime`，未设置时在
`~/.local/share/aikernel/desktop-ime`。测试可用 `AIK_DESKTOP_IME_USERDIR` 指向独立 0700 目录。
Ctrl+Space 或点击输入区下方的语言按钮切换。候选出现时可按数字、空格、Enter 或点击选字，
用 `-` / `=` 翻页。候选上屏后再按 Enter 发送草稿。Esc 取消当前拼音。帮助进程退出后回到直接输入，
已录入草稿保留。`make -C user/desktop/native BUILD_DIR=/tmp/aik-graphics-build test-ime` 用实际 librime、
本地模拟模型和隔离会话库测试整个路径。桌面安装卸载与正式图形席位继续按对应任务验收。

要从统一设置配置模型，在 `--chat OCC DB` 后加 `--model-setup` 并使用同时构建的 occ。
按 S 打开设置，按 E 或点击「配置连接」进入表单。可选 OpenAI 兼容或 Anthropic Messages。
Tab 在地址、模型 ID 和掩码密钥间切换，Ctrl+U 清空当前字段。Ctrl+T 启动最短连接测试，
测试通过再按 Ctrl+S 应用。Esc 可退出填写或放弃未应用的测试。远端地址使用 HTTPS，
同机测试可用 `http://127.0.0.1`。测试请求生成上限为 1 token。

保存通过同用户 occ 的独立私有通道，原子更新 `~/.aikernel/model.toml`。新增或更新
`[models.aik_desktop]` 并设为有效默认，保留其他槽位和设置。图形不会回显已存密钥。
环境变量 `OCC_MODEL_TOML` 接管时，界面显示受运行环境管理。测试配用隔离 HOME 和模拟服务。
`make -C user/desktop/native BUILD_DIR=/tmp/aik-graphics-build test-model-setup` 验收本地路径。
正式登录席位的可信交接和在线账号验证继续按 DSK-03/09 验收。

#### 超级画布预览

创建一个由启动用户所有、权限为 0700 的绝对目录。在字体索引后、可选的 `--chat` 前传入
`--canvas /absolute/private-state`。图形程序将 `workspaces.db` 存在该目录中。启用时首次
打开固定 AI 操作台，默认桌面列表另含一张出厂画布。这个状态目录也可供后来重装的预览包使用。

- 在操作台点击「桌面」或按 D 查看目录，按 1–6 或点击切入当页的画布。R 打开最近使用的画布，A 回到原会话。
- N 从出厂布局新建，C 复制选中画布的当前版本。J/K 选择，P / ] 翻页。画布内 T 改名。
- L 预览布局，按 1–3 选模板，Enter 应用。H 查看版本历史，预览选中版本后可按 Enter 恢复，或按 N 从这版新建。
  历史里 F 预览出厂重置，Enter 确认。恢复和重置都追加目标画布的版本。Esc 退出预览。
- 当前卡片支持本地时间、内存和根分区读数。模板版使用纯数据，正式的 AI 编辑、应用组件和席位授权按各自任务验收。
- `make -C user/desktop/native BUILD_DIR=/tmp/aik-graphics-build test-canvas` 验收隔离状态库和键盘工作流。

同时启用 `--canvas` 和 `--chat` 可从同一个 OCC 会话创建设计草稿。在会话记录点击「设计画布」，
或停止输入后按 B，再描述想要的布局并发送。完整短回复将显示「预览最新草稿」入口（G）。
选择一个目标画布后，预览显示基础版本和增删改数量。V 在草稿与原版之间切换，Enter 在草稿画面应用，
Esc 返回选择，A 回到会话。如果其他客户端先更新了目标，需要重开预览。保存后可到 H 选旧版恢复。
重新打开同一个会话时，最近的合规回复仍可预览。入口沿用历史的 512 字节预览上限。
`make -C user/desktop/native BUILD_DIR=/tmp/aik-graphics-build test-canvas-draft` 使用本地模拟模型走完整 OCC 路径。

画布已应用的「文件管理器」快捷方式和停靠栏文件按钮均可点击。F 也能打开。文件窗口按数字或点击进入目录，
按 Enter 打开当前选项，U 返回上一层，R 刷新，P / ] 翻页，Esc 关闭。选中普通文件可看体积和修改时间。
默认目录来自当前有效用户的账户记录。隔离启动可在 `--canvas STATE` 后传入 `--files-root /absolute/directory`，
选用现成的规范绝对路径。文件窗以当前权限浏览，显示普通文件和目录，隐藏点文件、链接及特殊文件。
文件窗口目前提供目录浏览和文件信息。普通图形软件的启动与窗口管理由后续桌面任务提供。

设计画布时，界面会把最近打开画布在长度限制内的当前布局作为本轮请求的参考。用户发送设计请求才会发送该布局。
布局中的文件快捷方式按 `type:app`、`value:{"app":"files"}` 登记。预览图标仅显示位置。应用后才可打开。
以前保存的布局按原内容读取，可从停靠栏打开文件管理器，也可选新出厂布局或用 AI 草稿加入图标。

点击底部「应用」或按 M 打开列表。直接输入名称或应用 ID 搜索，Tab 选择，Enter 或点击应用卡片启动。
Ctrl+P / Ctrl+N 翻页，Ctrl+U 清空，Ctrl+R 重新读取已登记应用，Esc 回到画布。内置文件管理器始终可用。
席位有 GIO 时，列表采用应用登记的可见性规则并显示可读的 PNG 图标。图标缺失时使用原生占位。
GIO 由图形预览按需发现，已装预览包的 ELF 无 GIO 直接依赖。应用目录显示最多 512 项系统登记。

外部图形程序的本轮入口使用已运行的本地 X11 会话，当前进程须有与该席位匹配的 DISPLAY 和认证。
图形进入当前已提供的会话，窗口的焦点、合成和生命周期由该会话负责。无 X11 时列表仍可查，界面提示先决条件。
终端类型和 D-Bus 激活类型在首轮显示单独提示。启动请求只对用户点选的已登记条目生效，启动前对照条目文件。
程序使用登记的入口和最小图形会话环境，标准输入输出与工作台分开。
`make -C user/desktop/native BUILD_DIR=/tmp/aik-graphics-build test-apps` 验证本地应用列表。
测试环境可指定 `AIK_TEST_XVFB=/absolute/Xvfb`，用独立 X11 验真实窗口出现。

登记读取、可见性和启动参考 [GIO AppInfo](https://docs.gtk.org/gio/iface.AppInfo.html)、
[Desktop Entry Specification](https://specifications.freedesktop.org/desktop-entry/latest/)。

应用列表里点应用卡片右上角的「固定」，或者 Tab 选择以后按 Ctrl+G。系统在当前画布找空位置，
打开布局预览。V 对照原版，Enter 确认固定，Esc 回到应用列表。当前画布已有相同应用时显示提示。
在画布直接点击快捷方式，或者 Tab 选择后按 Enter 打开。R 可刷新应用状态。H 选历史版本可恢复
任一版的快捷方式及布局。应用登记移除后保留快捷方式占位。重新安装同 ID 的应用并刷新后恢复可用。
纯帧缓冲席位可以固定外部图标，实际启动仍需可用的既有本地 X11 会话。

固定操作只写同一张画布的新版本。应用列表会复核预览前后的当前登记和画布版本。
同一应用 ID 在每张画布有各自的位置。旧版画布可在新客户端正常加载。含外部图标的新历史需要本版图形组件。

新固定的图标优先排在已有快捷方式所在行。在已应用的画布按住左键拖动图标，看到落点轮廓后松开。
空位可以放置，碰到卡片或越界会保留原位置。右键选择图标后点「移出快捷方式」，也可按 Tab 选图标后按 U。
拖动和移出各保存为当前画布的新版本。可按 H 恢复此前的位置和快捷方式。

取得首个历史响应后才将当前终端切到图形模式。切换虚拟终端时暂停绘制，切回重绘。正常退出及 Ctrl+C 还原
文字模式。正式登录席位的设备授权、强制终止恢复及 142 台架仍按 DSK-05/08 和 DSK-06 验收。

### 可选图形预览包

下面的开发包接入 W-7，适用于带新版 `aik-upgrade` 和配套 `occ` 的环境。只装图形工作台、观察桥和
桌面拼音帮助进程。安装后手动启动。占用中的图形客户端或桥接会让卸载暂停，退出后可直接重试。
会话库、模型配置、个人画布与词典由原归属保留。

```sh
builddir=/tmp/aik-graphics-build
make -C user/desktop/native BUILD_DIR="$builddir" all
make -C user/ai-runtime/observation BUILD_DIR="$builddir" all
make -C user/input-method/aikime
python3 build/desktop_component_pkg.py /tmp/aik-desktop.tar.gz --build-dir "$builddir"
sudo aik-upgrade install userland --component aik-desktop /tmp/aik-desktop.tar.gz "$expected_sha256"
aik-upgrade status components
```

安装时传入从可信构建者独立取得的 SHA-256，打包命令同时打印摘要供登记。预览包按目标 `occ` 字节
核验依赖，`--occ` 可指定对应的已构建产物。正常在当前用户下手动打开一条已有会话：

```sh
desktop=/usr/local/libexec/aikernel/desktop
db="$HOME/.occ/sessions.db"
"$desktop/aik-desktop-graphics" /tmp/aik-desktop-frame.png "$font" 2 \
  --chat /usr/local/bin/occ "$db" --ime "$desktop/aik-ime" \
  --bridge "$desktop/aik-occ-watch" "$session_id"
```

`font` 指向实际字体，`session_id` 指向这个库中的原会话。加入已有的 `--fb` 参数可从获授权的
前台 VT 用帧缓冲。此入口为本次工作台生成私有观察连接，同时保留已有用户 socket 用法。
退出后用 `sudo aik-upgrade uninstall component aik-desktop` 卸载。查询和卸载按组件的回执执行。
包内件有本地改动时保留现场。开发包的摘要验收与正式签名发布、席位集成、组件复位分开登记。
`make -C user/desktop/native BUILD_DIR=/tmp/aik-graphics-build test-component` 验证完整预览生命周期。

## 4. 测试与审计

源码仓根（`system/`）的聚合门禁与快速校验如下。

```bash
make test      # run_all + 六套记忆门禁 + 能力审计；SUMMARY: pass=N fail=M
make check     # 树宪章 + 出厂能力审计（不构建）
```

单套手工口径（排查时用）：

```bash
make -C ../tests/ai-runtime/suite -j1              # 构建测试 Makefile 中的默认目标
bash ../tests/ai-runtime/suite/run_all.sh          # C、Python 与审计门，报告实际 SUMMARY
make -C user/sme/engine -j1 test        # 记忆层六套：engine / retrieval /
make -C user/sme/retrieval -j1 test     #   smeconfig / space / smehttp / store
make -C user/sme/config -j1 test     # 各自带库构建，可单独跑
make -C user/sme/space -j1 test
make -C user/sme/service -j1 test
make -C user/shared/storage -j1 test

# 源码仓根单项入口（system/）
python3 ../tests/ai-runtime/suite/test_api_clarify.py
python3 tools/audit_capabilities.py --check
python3 tools/audit_occ_capabilities.py --check
```

`audit_occ_capabilities.py --check` 的入库基线从 `docs/design/architecture/ai-runtime/occ-capability-baseline.json` 读取（仓库内 `docs/` 优先，否则兄弟 `../docs`）。只有 `system/`、`tests/` 的 L1 新构建根（`$AIK_BUILD_HOME=~/aikernel-build`）需把工作区 `docs/` 同步到 `$AIK_BUILD_HOME/docs/`（与 `tests/` 并列）；docs 树在别处时用环境变量 `AIK_DOCS_ROOT=<docs 树根>` 显式指向。

仓内注册表有 237 个工具、27 个通道和 20 个 desktop 工具。子智能体注册表
`tools-sandbox.json` 有 7 个工具，factory 两份 seed 均为 248 行且字节一致。
出厂 occ 使用自己的工具分发，验收依据为 [OCC 能力基线](../docs/design/architecture/ai-runtime/occ-capability-baseline.md)。

2026-10-23 alpha.12.0 验证结果：`tests/run_all.sh` **40/40**（C 37 目标：clarify 188、lease 89、lease_gate 98、w77 57、desktop 56、trace 75、model_lifecycle 33、onboarding_cloud 3 等），API mock **33/33**，clarify gate **9 场景 31/31**，API clarify e2e **21/21**，`audit_capabilities.py --check` PASS（156/9/173）。

注意：W48 时代的历史 runner 已移入宿主档案，不在树内；当前全量构建/运行以 `../tests/ai-runtime/suite/Makefile` + `../tests/ai-runtime/suite/run_all.sh` 为准。`test_sysctl_tools` 需要 root，非 root 环境会跳过。

50 场景 / workday 运行器依赖生产 VM 的 cloud key 与模型，不在仓库内提供。场景文件在 `../tests/ai-runtime/suite/usage/scenarios.json`；运行方法见该目录 `README.md`。

## 5. 出厂资产与 ISO

`factory/` 是 rootfs 自有资产的**收编层**，路径对应 guest 根：

```text
factory/etc/...      -> guest /etc/...
factory/usr/...      -> guest /usr/...
```

`user/desktop/web-demo/` 是 Web 桌面 demo 源码；B7-1 起由 `build/desktop_component_pkg.py --web` 打成 `aik-desktop-web` 组件包，经 `aik-upgrade install userland --component` 安装到 `/opt/aikdesktop`，unit 在 `factory/etc/systemd/system/aik-desktop.service`（打包时不再从出厂种子复制）。B5 起由 `aik-console` 认证后以席位用户拉起（AI 走同一 OCC），桌面版不再 enable 系统 unit；`/etc/aikernel/console.d/default-mode.conf` 首行 `desktop` 才启动席位，`console` 或缺文件时回文字控制台。

B7-2（17.15.0）起桌面版 VGA 席位先走图形登录卡。出厂底座 `/usr/local/bin/fbterm` 是两版共有的包装器：只有 `AIK_CONSOLE_GATE_ONLY=1` 且 `/usr/local/libexec/aikernel/aik-greeter` 可执行时才转到 greeter，其余调用中 console 版直接 `exec /usr/bin/fbterm`；认证后的会话阶段自 B7-3 起先播入场动画/首启指南，见下一条。greeter 只画卡并把键序送进现有 `occ --console-gate-only` 的 80x24 PTY；门文件、per-seat `.last`、`/run/aik-console-gate.vga` marker 仍由 occ 独占读写，greeter 不写任何门状态。greeter 随 `aik-desktop-web` 组件包安装（`--web` 默认源 `user/console/greeter/aik-greeter`，也可用 `--greeter` 覆盖）；console 版不带 greeter，卸载 Web 组件后包装器自动回文字门。主机侧键序/门解析/成功判定/冷却重提用 `python3 ../tests/console/test_aik_greeter.py` 验证。

B7-3（17.15.0）起，认证后的会话阶段（无 `AIK_CONSOLE_GATE_ONLY`）先播 ≤0.6s ASCII 动画，首次会话再打印 `/etc/aikernel/first-boot-guide.txt` 一屏（任意键跳过，最多 1.2s），清屏后 `exec /usr/bin/fbterm`；门分支与串口席位不变。

18.0 候选版通过出厂清单安装 `/usr/local/bin/ai`。配置账号公钥后，以
`ssh -t user@host ai` 进入 OCC TUI，普通 SSH 登录沿用该账号的 shell。
SSH 会话启动写入 journal，标记为 `session-start channel=ssh`。
程序化 `/ask` 继续使用回环监听、SSH 隧道和独立 API token。
[远程入口说明](../docs/design/architecture/console/console-entry.md)

候选版的 `/root/README.md` 源自 `factory/root/README.md`。编辑首启指南模板后，
执行 `python3 build/gen_first_boot_guide.py` 重生成 ASCII 卡片，再用同一命令加
`--check` 检查生成结果。`python3 ../tests/packaging/test_first_boot_guide.py` 检查
80×24 一屏约束及 26 件运行时工具。17.15.0 v5 使用发布时随镜像打包的文档。

现役 ISO 打包和 GRUB 配置在 `packaging/iso/`，安装器与 initramfs 构建在
`packaging/initramfs/`，出厂清单在 `packaging/factory/`。历史打版世代已移入
宿主档案，不在树内。

### 发行版基座离线重建（ENG-05）

使用 [包身份锁](build/distro-base.lock.tsv) 固定 Ubuntu 22.04 Jammy 的包名、
架构和版本，并用 [包体锁](build/distro-base.artifacts.tsv) 固定 154 个精确包的
来源、大小和 SHA-256。制锁时先验证 Ubuntu `InRelease` 签名，再用签名文件中
的 SHA-256 校验 `Packages.xz`，最后按索引校验 `.deb` 的大小和 SHA-256，并
读取包的控制字段核对身份。来源包括 `archive.ubuntu.com` 的 `jammy/main`
和 `snapshot.ubuntu.com` 固定时点 `20260915T120000Z`、`20261103T160000Z`
的 `jammy-updates`。

从源码仓根（`system/`）执行以下命令。`cache_dir` 指向仓外包缓存，`base_dir` 指向尚未存在的
仓外输出路径。`fetch` 需要联网，`verify` 可离线校验本地缓存。
脚本使用 Python 3.10，下载依赖 `urllib`，包验证使用 `dpkg-deb`。重建另需
`dpkg-query`、`dpkg`、`apt-ftparchive`、`debootstrap` 和 Linux `unshare`。

```sh
python3 build/distro_base.py fetch "$cache_dir"
python3 build/distro_base.py verify "$cache_dir"
sudo python3 build/distro_base.py rebuild "$cache_dir" "$base_dir"
```

`rebuild` 在隔离的挂载、网络和 PID 命名空间内，用缓存生成本地 `file:` 仓库，
通过 `debootstrap` 从空树安装基座。L1 的离线回放安装了与身份锁逐项一致的 154 个包，
`dpkg --audit` 无输出。包清单路径和 conffile 的对账结果见成分盘点。完整出厂树还需
对账项目覆盖层、维护脚本产物和清理规则。双版打包与启动验收按相应制品记录。
[出厂成分与重建缺口](../docs/design/build/factory-tree-components.md)

#### 可选出厂基座 profile

默认 `rebuild` 仍生成纯发行版基座。需要重放现有出厂树中已确认的发行版差异时，
在已验证的包缓存上使用 `--factory-profile`。仍由 root 执行，输出路径必须尚未存在。

```sh
sudo python3 build/distro_base.py rebuild "$cache_dir" "$factory_base_dir" --factory-profile
```

该 profile 从重建树移除 `usr/share/man`、`usr/share/apport`、`usr/share/gcc` 和
`usr/share/gdb` 四棵目录。现有刷新与 ISO 打包的 C-P2c 门禁要求去掉 man 页。
另三棵目录依据权威树整棵缺席的对账结果移除。随后应用仓内 `factory/etc/` 下的
`nftables.conf`、`systemd/journald.conf` 和 `systemd/timesyncd.conf`，并沿用历史
`RuntimeWatchdogSec=15s` 与 `RebootWatchdogSec=10min`。

需要部署时指定解析器配置，可在上述命令末尾追加 `--resolver-conf "$resolver_conf"`。
脚本只读外部文件 `[Resolve]` 段的 `DNS` 和 `FallbackDNS`。地址只用于重建输出树，
仓库和脚本输出只登记配置机制。省略该参数保留发行版解析器默认值。

本轮验收范围是发行版基座及上述 profile 差异。完整出厂覆盖层、维护脚本生成物和双版
制品仍按各自的对账与启动验收核定。

#### 出厂一方件与共享运行时回放

从独立检出执行 `make world`，准备一方件清单中的构建产物。`stage_manifest.py`
把现役清单的全部刷新件装入已建好的离线基座，并按现有清单做 strip、权限及所有权处理
（件数随清单走，以 `factory_manifest.py --selftest` 的读数为准）。
`--repo` 可以指向准备好产物的检出。对账采用入库 ELF 锚时，三项入库锚的路径应保留
所选提交的字节。配方复用已一致的文件，预检发现缺源或目标冲突时退出。

```sh
sudo python3 packaging/factory/stage_manifest.py --root "$factory_base_dir" --repo "$build_repo"
python3 packaging/factory/stage_manifest.py --root "$factory_base_dir" --repo "$build_repo" --check
```

控制台和桌面共享的 Python 3.10 有独立的[签名包档锁](build/factory-python.artifacts.tsv)。
`fetch` 首次填充仓外缓存，`verify` 离线核对。`stage` 从包载荷取解释器和标准库，使用
同一解释器生成锁中记录的字节码。配方保留源码时间戳，并核对 SHA-256、链接文本和目标冲突。

```sh
python3 packaging/factory/stage_runtime.py python fetch "$python_cache"
python3 packaging/factory/stage_runtime.py python verify "$python_cache"
sudo python3 packaging/factory/stage_runtime.py python stage "$python_cache" "$factory_base_dir"
python3 packaging/factory/stage_runtime.py python stage "$python_cache" "$factory_base_dir" --check
```

底层 `fbterm` 和四个依赖库使用[另一份锁定清单](build/factory-fbterm.artifacts.tsv)。
装配和检查也按各自缓存执行。

```sh
python3 packaging/factory/stage_runtime.py fbterm fetch "$fbterm_cache"
sudo python3 packaging/factory/stage_runtime.py fbterm stage "$fbterm_cache" "$factory_base_dir"
python3 packaging/factory/stage_runtime.py fbterm stage "$fbterm_cache" "$factory_base_dir" --check
```

ARM 和 AArch64 用户态模拟器共用 [qemu-user-static 签名包档锁](build/factory-qemu-user-static.artifacts.tsv)。
离线装配从锁定包档提取两个出厂二进制，校验其 SHA-256，保留执行权限。

```sh
python3 packaging/factory/stage_runtime.py qemu-user-static fetch "$qemu_cache"
python3 packaging/factory/stage_runtime.py qemu-user-static verify "$qemu_cache"
sudo python3 packaging/factory/stage_runtime.py qemu-user-static stage "$qemu_cache" "$factory_base_dir"
python3 packaging/factory/stage_runtime.py qemu-user-static stage "$qemu_cache" "$factory_base_dir" --check
```

磁盘健康检测的 `smartctl` 及 `drivedb.h` 从 [smartmontools 签名包档锁](build/factory-smartmontools.artifacts.tsv) 回放。

```sh
python3 packaging/factory/stage_runtime.py smartmontools fetch "$smartmontools_cache"
sudo python3 packaging/factory/stage_runtime.py smartmontools stage "$smartmontools_cache" "$factory_base_dir"
python3 packaging/factory/stage_runtime.py smartmontools stage "$smartmontools_cache" "$factory_base_dir" --check
```

文泉驿微米黑从 [fonts-wqy-microhei 包档锁](build/factory-fonts-wqy-microhei.artifacts.tsv) 回放。
配方校验 `all` 架构包身份，装入字体、配置、版权说明等六个文件和一条相对链接。

```sh
python3 packaging/factory/stage_runtime.py fonts-wqy-microhei fetch "$wqy_cache"
sudo python3 packaging/factory/stage_runtime.py fonts-wqy-microhei stage "$wqy_cache" "$factory_base_dir"
python3 packaging/factory/stage_runtime.py fonts-wqy-microhei stage "$wqy_cache" "$factory_base_dir" --check
```

BusyBox 从 [busybox-static 签名包档锁](build/factory-busybox-static.artifacts.tsv) 回放。
包内 `/bin/busybox` 安装到出厂的 `/usr/local/bin/busybox`。逐一核对清单里的 109 个 applet
均出现在实际二进制的 `--list` 输出中，再生成对应相对链接。

```sh
python3 packaging/factory/stage_runtime.py busybox-static fetch "$busybox_cache"
sudo python3 packaging/factory/stage_runtime.py busybox-static stage "$busybox_cache" "$factory_base_dir"
python3 packaging/factory/stage_runtime.py busybox-static stage "$busybox_cache" "$factory_base_dir" --check
```

这些运行时 profile 只布置锁内文件，保留 154 项 dpkg 基座状态。
项目服务的运行仍需相应的完整覆盖层。

#### 输入法库和字典装配

从仓内出厂资产回放 aik-ime 的 9 个共享库文件、8 条库链接、18 个 Rime 数据文件和加载器配置。
配方在写入前核对第三方锁与目标冲突。装配后可在该根树内重建动态链接缓存。

```sh
sudo python3 packaging/factory/stage_ime_assets.py --root "$factory_base_dir"
python3 packaging/factory/stage_ime_assets.py --root "$factory_base_dir" --check
sudo chroot "$factory_base_dir" ldconfig
```

使用上述运行时配方、Noto、Ollama 和一方件入口在同一棵基座合装后，第三方锁检查
1203 个文件和 135 条链接，结果为 CLEAN。
[合装记录](../docs/ledger/daily/2026/2026-12-05.md#plan-2-e-1--eng-05-输入法资产与第三方运行件合装)

#### 默认等宽中文字体装配

fbterm 的出厂 Fontconfig 配置优先使用 Noto Sans Mono CJK SC。取固定上游提交的
[Sans2.004 OTF](https://github.com/notofonts/noto-cjk/blob/523d033d6cb47f4a80c58a35753646f5c3608a78/Sans/Mono/NotoSansMonoCJKsc-Regular.otf)，
用离线入口按第三方锁校验大小、SHA-256 和目标路径。许可证全文可从同一提交取得。
[上游 OFL](https://github.com/notofonts/noto-cjk/blob/523d033d6cb47f4a80c58a35753646f5c3608a78/LICENSE)

```sh
sudo python3 packaging/factory/stage_noto_font.py "$noto_font" "$factory_base_dir"
python3 packaging/factory/stage_noto_font.py "$noto_font" "$factory_base_dir" --check
```

验收使用出厂 Fontconfig 配置，`monospace:lang=zh-cn` 选中装配后的锁定字体。

#### API 离线装配

API 二进制是出厂清单的一方件：源文件 `user/services/api/aikerneld-api`，装入目标树的
`/usr/local/sbin/aikernel-api`。它曾长期没有安装步骤，源码修复到不了已装机器；现在清单
把它列为现役刷新件，离线装配默认就装它，`--with-api` 只是旧命令行的兼容开关（行为与
默认相同）。

```sh
make -C "$build_repo/user/services/api" -j1 all
sudo python3 packaging/factory/stage_manifest.py --root "$factory_base_dir" --repo "$build_repo" --with-api
python3 packaging/factory/stage_manifest.py --root "$factory_base_dir" --repo "$build_repo" --with-api --check
```

API 与现有一方件一同预检，源缺失或目标冲突时报告错误；现役清单的全部刷新件（含 API）
都在装配范围里，不带开关的默认装配与带开关核对同一份清单，件数以 `factory_manifest.py
--selftest` 的读数为准，现役刷新和 ISO 入口继续按原发布配方执行。启动还需安装仓内
API 单元和 `tools.json`，并按下节安排启用链接。生产模型、记忆存储配置及 API 凭据在其
各自部署环节提供。装机之后的更新走 refresh 链（refresh.py 按清单换件）；在已装机器上
换过 API 二进制后须重启 `aikernel-api` 服务。

#### Ollama 运行件装配

使用 [Ollama v0.34.4 的 Linux amd64 官方包](https://github.com/ollama/ollama/releases/tag/v0.34.4)
或已从该包提取并验证的运行件缓存。两者的大小和 SHA-256 见[包档锁](build/factory-ollama.archive.json)。
装配工具使用 `zstd` 读取归档，按第三方锁验明 36 个文件和 11 条链接，再写入离线根树。

```sh
sudo python3 packaging/factory/stage_ollama.py "$ollama_archive" "$factory_base_dir"
python3 packaging/factory/stage_ollama.py "$ollama_archive" "$factory_base_dir" --check
```

在干净根树启用仓内 `ollama.service` 前，准备其声明的 `ollama` 系统账号和属主为该账号的空模型目录。
在装配 `--with-service-files` 后，使用同一份声明初始化空根树的账号、模型目录和记忆配置。

```sh
sudo systemd-sysusers --root "$factory_base_dir" aikernel-runtime.conf
sudo systemd-tmpfiles --root "$factory_base_dir" --create aikernel-runtime.conf
```

重复执行时保留已有记忆配置。默认记忆服务在回环端口启动并自动写快照，增量 WAL 关闭。
ISO 构建在复制出厂树前和归档后检查模型内容，允许空目录。管理员在装机后按需执行 `ollama pull`，
模型下载进已安装系统的 `/var/lib/ollama/models`。Ollama、记忆服务和 API 已在无网卡的隔离根联启验证。

目录内的模型可在装机后使用 `aik model install <name>` 下载并登记。手工下载或导入的模型可在
登录用户的 `~/.aikernel/model.toml` 中配置模型槽位。填写完整 Ollama 模型名，协议用
`openai_compatible`，地址用 `http://127.0.0.1:11434/v1`。TUI 用 `/models` 切换，
桌面 Web 聊天经同一用户的 OCC 读取默认槽位。

正式 v5 桌面版已在装机后导入测试模型，并在无网卡客机上通过 TUI 和桌面聊天接口的回复验收。
本次微型测试模型的注意力头维度为 8，测试盘以 systemd 覆盖设置
`OLLAMA_KV_CACHE_TYPE=f16`。验收细节见[工程日账](../docs/ledger/daily/2026/2026-12-04.md#plan-2-e-1--eng-05-装机后离线本地推理)。

#### 双版 ISO 暂存根卫生

双版入口在暂存副本中过滤退役的 fbterm 脚本、演示账号的 OCC 历史及 APT 索引、下载包和缓存数据库。
索引与包档目录各保留一个空的 `partial`，按目标 `_apt` 的 UID 设置属主、属组为 root、权限为
`0700`。归档门禁只允许这两处目录各保留一个空的 `partial`，并检查缓存数据库是否已清理。
离线根的空 APT 源列表由 `--with-console-files` 填入 [Ubuntu 官方 Jammy 源](https://ubuntu.com/project/docs/how-ubuntu-is-made/concepts/package-archive/)，
启用 `main` 和 `universe` 的基础、更新、安全更新分支并限定 Ubuntu 归档签名密钥。
自定义源在预检时报告冲突并保留。打版过程继续使用已验证的锁定包档，装机后可刷新索引。
暂存副本的 `/etc/resolv.conf` 指向 systemd-resolved 的运行时 stub，DNS 由装机后的网络配置提供。
控制台候选以 DHCP 交互安装，桌面候选以静态地址、网关和 DNS 交互安装，两版首启后均通过
resolved 和 libc 两条解析验证。实测记录见[工程日账](../docs/ledger/daily/2026/2026-12-04.md#plan-2-e-1--eng-05-双版暂存根裁剪与装机-dns)。

#### 出厂服务文件和启用链接回放

在已装配共享运行时的离线根树上，按仓内配方装入 26 项共享服务文件。配方覆盖 unit、
有线网络配置、策略、工具清单及记忆种子。API 和其他一方件的构建产物沿用上节。
随后按[权威树链接清单](build/factory-service-wants.tsv)回放 15 条多用户目标链接，
加 `--with-boot-links` 时一并回放 tty2、socket 和 timer 的 8 条链接。

```sh
sudo python3 packaging/factory/stage_manifest.py --root "$factory_base_dir" --repo "$build_repo" --with-api --with-service-files
python3 packaging/factory/stage_manifest.py --root "$factory_base_dir" --repo "$build_repo" --with-api --with-service-files --check
sudo python3 build/factory_service_wants.py "$factory_base_dir" --with-boot-links
python3 build/factory_service_wants.py "$factory_base_dir" --with-boot-links --check
```

配方保留已有的匹配文件和链接，发现占位冲突即在写入前报错。`--check` 只读核对。
记忆存储配置、Ollama 系统账号及 API 凭据随部署准备。首启登录链、桌面专属服务和
发布归档走各自的配方和验收。

#### 冻结内核模块装配

用对应的 6.18.66 内核构建输出作为输入，按[模块摘要锁](build/factory-kernel-modules.sha256)
装配 15 个模块和 3 个构建生成的元数据。工具在临时目录运行 `depmod` 再生成 10 个索引，
校验全部 28 项后写入离线根树，权限统一为 `root:root 0644`。

```sh
sudo python3 packaging/factory/stage_kernel_modules.py --root "$factory_base_dir" --kernel-build "$kernel_build_dir"
python3 packaging/factory/stage_kernel_modules.py --root "$factory_base_dir" --check
```

正式 v5 两版的 28 项内容均匹配。历史归档中 `modules.order`、`modules.builtin` 和
`modules.builtin.modinfo` 保留构建账号的 UID/GID 1000 与 `0664`，新配方将其规范化。
无网卡客机用同源内核实测加载和卸载了装配后的 `softdog`。

#### 首启登录入口和共享配置

从已经装配共享服务和内核模块的离线根树继续。选用 `--with-console-files` 可装入首启指南、
字体、工具清单、SSH 加固、看门狗加载配置、`aik-gate` 系统组声明和控制台登录链。

```sh
sudo python3 packaging/factory/stage_manifest.py --root "$factory_base_dir" --repo "$build_repo" --with-api --with-service-files --with-console-files
sudo python3 packaging/factory/stage_manifest.py --root "$factory_base_dir" --repo "$build_repo" --with-api --with-service-files --with-console-files --check
sudo systemd-tmpfiles --root "$factory_base_dir" --create aikernel-console.conf
```

此步骤核对 root 的系统口令锁定状态、标准 bash 登录入口和 `aik-gate` 的保留 GID。
对 `/root/.profile` 的替换只接受锁定发行版基座的原始字节；遇到自定义 profile 或优先级更高
的 Bash 登录文件时，预检退出。打包前按 tmpfiles 声明准备三处运行目录。启动时 systemd
创建组和缺失的运行目录，tty1 和 ttyS0 的单元须在 profile、
`aik-console` 和 OCC 齐备后才能启动。tty2 使用发行版登录，admin 由首启向导设置口令并建立。
出厂 `/etc/hosts` 提供回环映射，安装器按装机时选择的主机名更新本机条目。

### 打版入口

```bash
make world
make check
sudo make iso
```

由主会话在打版机串行打包。顶层入口依次调用 `packaging/factory/refresh.py`
和 `packaging/iso/build.sh`，需要该机已有的出厂树、冻结内核与 initrd。
版本号从 `build/VERSION` 读取，版本说明在 `build/RELEASE-NOTES.txt`。
`make iso` 生成单个控制台 ISO；同源双版交付使用下节的 `build-editions.sh`。

首次用离线重建根树打版时，刷新程序从模板生成 `motd` 和首启说明，生成 W82、K17 和装配清单。
K17 仅记录本次版本的说明，重跑只保留同版本一条记录。升级旧种子时保留其余历史记录。
双版介质保留空的机器 ID 文件，SSH 主机密钥和机器 ID 由安装后的系统生成。

- `packaging/factory/factory_manifest.py` 维护一方件出厂清单。17.13.2 刷新（历史）按清单装 29 项：
  `MATCH=16`、`SCRIPT=11`、`NO_RECIPE=2`。打包前 `--audit` 拒绝漂移和缺件，
  `--check-installed` 报告非白名单的清单外一方件。[出厂对账说明](../docs/design/build/FACTORY-PROVENANCE.md)
- `../tests/packaging/edition_acceptance.py` 验证真实首启、root 电池、管理员二次开机和存量机；
  `--edition console|desktop` 必填并断言 `/etc/aikernel/edition`，桌面版另需
  `--desktop-web-package`。桌面版还跑主机侧完整卸载/恢复章：native、X11、X11 运行时、
  Web 四个组件逐个卸掉，验文字回退与用户状态哈希不变，再从挂载盘重装并验桌面件/默认模式回来。
  台架结论随具体镜像登记；17.13.2 的两版通过记录（历史）原在宿主工作区制品目录，已不在救援根。17.15.0 双 ISO 验收
  （v5 最终件：console 67 checks / desktop 114 checks，各 `EDITION_BOOT_PASS`，桌面含
  完整卸载/文字回退/重装）与 17.14.0 单 ISO 验收（W17O_PASS /
  B5C_ROUND_PASS / EDITION_BOOT_PASS）见 `../docs/ledger/daily/2026/2026-12-01.md`。
- 用户态组件升级走 `aik-upgrade install userland --component <组件> <tar.gz> <sha256>`
  （`factory/usr/local/sbin/aik-upgrade`）。升级器校验 SHA-256、备份现值并支持回滚。

历史版本的打版记录保存在宿主档案，不在树内。

### 源码包（make source-package）

```bash
make source-package                                       # 包落在系统临时目录，命令行回显路径
make source-package AIK_SOURCE_PKG_OUT=/absolute/out/dir  # 或指定输出目录（目录可现建）
```

从 git 对象库（HEAD）出 `aik-source-<短提交号>.tar`：包含本源码仓（`system/`）
全部被跟踪文件；`docs/` 与 `tests/` 已拆到工作区顶层，不在包内。不读工作区
未跟踪件：树上没有工作区改动时包内容才可复现；目标不构建任何件、不写仓内
任何路径。包内容即 HEAD 树全部被跟踪文件。

## 6. 发布校验清单

- [ ] `make world` 全绿、产物逐件在位（`make world` 末尾打印 `world: 全部一方用户态件在位`）
- [ ] `make test` 全绿（末尾 `SUMMARY: pass=N fail=0`）
- [ ] `make check` 全绿（树宪章 9/0 + `OCC CHECK PASS`）
- [ ] 镜像 motd 与安装介质 GRUB 版本和构建版本一致。18.0 候选版另核对装机盘四项 GRUB 标题和介质版本，17.15.0 v5 装机盘标题为 `0.1.0-alpha`
- [ ] `tools.json` 237 工具、27 通道、20 desktop；`tools-sandbox.json` 7 工具
- [ ] `sme-seed.jsonl` 248 行（factory 双份一致）
- [ ] `factory_manifest.py --audit` 无漂移和缺件，`--check-installed` 无未纳管项
- [ ] `audit_capabilities.py --check` PASS
- [ ] 无 `model.toml`、token、私钥、ISO、`.o`、测试 ELF 进入仓库
- [ ] 按具体镜像登记 QEMU 章和后续目标机验收，保存 ISO 校验值与快照提交

## 7. 已知不可复现项

- `bzImage`/`vmlinux` 的字节级 md5 依赖构建路径、时间戳、工具链；源码树用 overlay SHA 校验。
- factory tar / ISO 含时间戳与构建机路径；发布记录中的 md5 仅用于该次产物。
- 本地模型评测依赖按需安装的 Ollama 模型（`aik model install`，出厂不预装）与 cloud key，不在本仓库。

## 现役双版本 ISO

同一源码提交构建两个版本。原生桌面包使用本次构建的 `occ`、`aik-ime`
以及同一图形构建目录的 `aik-desktop-graphics` 和 `aik-occ-watch`。
在 L1 执行以下命令，图形编译缺依赖时使用已配置的 `DISPLAY_CFLAGS` 与 `DISPLAY_LIBS`。

```sh
make world
make -C user/desktop/native BUILD_DIR="$desktop_build_dir" all
make -C user/ai-runtime/observation BUILD_DIR="$desktop_build_dir" all
make -C user/desktop/web-demo -j1 all test
python3 build/desktop_component_pkg.py "$desktop_package" --build-dir "$desktop_build_dir"
make -C user/desktop/native BUILD_DIR="$desktop_build_dir" x11
python3 build/desktop_component_pkg.py "$x11_package" --x11 --build-dir "$desktop_build_dir"
python3 build/desktop_component_pkg.py "$web_package" --web \
    --source-dir user/desktop/web-demo \
    --unit factory/etc/systemd/system/aik-desktop.service \
    --occ user/ai-runtime/occ/occ
# 新构建根示例（~/aikernel-build）；旧布局可改为 AIK_BUILD_HOME="$HOME" 与 "$HOME/linux-6.18.66"
sudo env AIK_BUILD_HOME="$HOME/aikernel-build" \
    AIK_KERNEL_BUILD="$HOME/aikernel-build/linux-6.18.66" \
    bash packaging/iso/build-editions.sh \
    "$image_output_dir" "$desktop_package" "$x11_package" "$xvfb_deb"
```

新构建根 `~/aikernel-build/` 收纳 `system/`（源码干净检出）、`tests/`（与 `system/` 并列的
顶层测试树副本，使 `../../../../tests`、`../system` 相对路径成立）、`freeze-build/`
（打版工作件根：native、whisper.cpp、x11dev、组件包、脚本、日志）以及 `linux-6.18.66`、
`linux-k2`、`w7i-rootfs`、`p55-poc`、`b7-1-build`、`rig`、`aikernel-repo-alpha11` 等；不设
`AIK_BUILD_HOME` 时保持旧布局默认（`$HOME` 下的同名目录），需显式传入
`AIK_BUILD_HOME=~/aikernel-build` 启用新根。

`desktop_build_dir` 为仓外绝对路径，`desktop_package`、`x11_package`、`web_package` 为组件包路径，
`image_output_dir` 为已存在的输出目录。脚本将刷新隔离的出厂副本，
生成 `-console.iso`、`-desktop.iso` 和 `SHA256SUMS`。两个 ISO 都带 `/etc/aikernel/edition`
（`console`/`desktop`）；桌面版另写 `/etc/aikernel/console.d/default-mode.conf`=`desktop`，
console 版不带该文件与任何 Web 桌面运行件。桌面版通过 W-7 装入原生、X11 和 `aik-desktop-web`
三个可卸载组件，X11 运行时（`aik-desktop-x11-runtime`）随组件卸载/无包恢复。B5 起 web 桌面是
席位进程：登录后由 `aik-console` 以席位用户拉起，AI 经 `occ --desktop-chat` 走同一 OCC
（只读面，模型配置在用户自己的 `model.toml`）；系统 `aik-desktop.service` 桌面版不 enable；
原生桌面组件需手动打开。`xvfb_deb` 指 L1 已核验的 amd64 Ubuntu Xvfb 包。X11 加载库、
应用列表动态加载的 GIO、键盘与字体数据自动对账，在镜像内的 `/etc/aikernel/X11-RUNTIME.json` 留痕。
原生图形席位和可选 X11 组件见 [组件契约](../docs/design/architecture/desktop/component-contract.md)。

分别指定 `AIK_ISO_INPUT`、`AIK_BOOT_EVIDENCE` 和全新的 `AIK_BOOT_STATE`，
在 L1 串行运行 `python3 ../tests/packaging/edition_acceptance.py --edition console`
或 `--edition desktop`。桌面版追加
`--desktop-fixture-build "$desktop_build_dir" --desktop-package "$desktop_package" --desktop-web-package "$web_package"`，
可选 `--desktop-x11-package "$x11_package"`。桌面版在 admin/legacy 章之后跑完整卸载/恢复章：
按 native → X11 → X11 运行时 → Web 顺序卸载，断言四个组件状态、运行件、unit、
`default-mode.conf`=`console` 与 admin 用户状态逐文件哈希不变；再起一轮文字机验文字回退；
最后从挂载盘重装并验 `default-mode.conf`=`desktop` 与用户状态不变。
先在观察模块的构建目录生成 `test_occ_database`，作为装机后的隔离测试夹具。
测试目录保留独立装机盘、串口和结果。工程规则见
[工程文件树手册](../docs/tree/source-tree-handbook.md)。
