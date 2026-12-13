# 桌面多语言（中/英）设计与对照表 — 设计稿 v1
> 入库说明（2026-12-13 迁入时加；正文未回写，正文对齐=审核单 M）：
> - 已实装至哪个提交：`031234a`（语言开关与共享模块）、`e650f3c`（桌面文案包裹）、`97c3efc`（英文第二批合并，含 p5d 版面表 `build/i18n/strings/p5d-en-layout.tsv`）。
> - 与实现的差异（只列还没做的）：desktopd（web 前端）接入未做，另立设计（本稿 §8）。实现与本稿的不同（用户级语言文件 `ui_lang_set_user`/`ui_lang_read_file`，见 `user/shared/include/ui_lang.h`；语言表第三列 `en_plural`；短变体机制作废）由审核单 M 改正文时统一。

> 基线：wt-gui-refresh @ c0789ba（全部统计与阅读用提交态，未动工作树）。
> 交付物：本文 + `strings-inventory.tsv`（1078 条全量）+ `glossary-en.tsv` + `inventory-summary.txt` + `open-questions.md`。
> 口径：只做 zh/en；默认 zh；出厂全 C；中文逐字节不变；系统级一个开关管桌面 + 文字控制台。

## 0. 结论一览（每条都有落点章节）

1. **机制：沿用 occ 已验证的「中文原文为键、运行时查表」方案**，桌面新增 `desktop_lang.c/h` + 生成表 `desktop_lang_tab.h`，宏同名 `L_()`；zh 档恒等返回指针（字节不变、现有 21 个断言中文的测试零改动）。§1
2. **开关：系统级单文件 `/etc/aikernel/lang.conf`（`lang = zh|en`）**，桌面与 occ 经一个新的极小共享模块 `user/shared/lang/ui_lang.c` 读取/写入；优先级 `OCC_LANG 环境变量（显式覆盖，测试依赖，保留）> lang.conf > zh`。§2
3. **修改入口**：文字端已有 `/lang en|zh`（内存态，保留）；持久化走管理员命令 `aikctl lang get|set`；桌面本轮最小入口 = F10 设置页「系统」分类加一行「语言」，切换即时生效并尝试持久（无权限则诚实提示）。§2
4. **翻/不翻**：1078 处字符串中 **1062 处翻**；16 处不翻（AI 提示词 1、出厂布局 JSON 模板 4、设置搜索关键词行 11），另有 2 处「存储默认值」（画布默认标题）数据层不翻、显示点查表。判定规则见 §3。
5. **测试**：zh 全量回归不动；新增 C 测试 `test_desktop_lang.c`（对齐 `test_langtab_nl.c` 的纪律）+ 两个机械检查脚本（未包裹中文字面量检查、表键↔源码双向一致性检查）+ python 帧测试用 `OCC_LANG=en` 跑「英文一遍」。§4
6. **布局**：英文显示宽度平均约为中文的 1.2–2.5 倍；92 条短文案在窄槽（状态行/侧栏提示/状态徽标）超 18 列，29 条长句超 90 列；处理规则与高危清单见 §5。
7. **施工**：7 个互斥文件包（P0 机制 → P1 files 系 / P4 杂项可并行 → P2 canvas / P3 workspace 可并行 → P5 英文测试与截图）。**注意：两个 Makefile 正被另一路改，P0 合入前必须先对齐。** §7

---

## 1. 机制：桌面字符串怎么翻译

### 推荐方案：中文原文为键的运行时查表（与 occ 同构）

```c
/* user/desktop/native/desktop_lang.h（新文件） */
const char *desktop_lang_get(const char *zh);   /* zh 档恒等返回入参指针 */
int desktop_lang_is_en(void);
void desktop_lang_set_en(int en);               /* /设置行 运行时切换 */
void desktop_lang_init(void);                   /* 启动：OCC_LANG > lang.conf > zh */
#define L_(s) desktop_lang_get(s)
```

- 表：`desktop_lang_tab.h`，`static const struct { const char *zh, *en; } L_TAB[]`，与 `occ_lang_tab.h` 同构；**由脚本从 `strings-inventory.tsv` 生成，生成的 C 文件入库**（符合"构建期可用脚本、运行时全 C"口径；沿用 occ 的教训 P-58：增量生成、禁止全量再生成丢键）。
- 调用点改法：把用户可见字面量包一层 `L_(...)`，例如 `strcpy(chat->notice, "会话库已变化，请重新打开工作台。")` → `strcpy(chat->notice, L_("会话库已变化，请重新打开工作台。"))`。zh 档 `desktop_lang_get` 原样返回入参指针 → **中文字节逐字不变，现有测试零扰动**；en 档查表，**缺键诚实回落中文**（与 occ 相同的"可见、可补译"降级）。

### 取舍说明（为什么不是别的）

| 备选 | 不取的原因 |
|---|---|
| 字符串 ID（`tr(ID_NEW_FOLDER)`） | 907 行要逐处改写调用点并把 1078 条中文换成语义 ID，diff 巨大且 zh 档也要经函数返回，"逐字节不变"只能靠表回填保证，风险反而高；occ 已用原文键方案且测试证明可行，两端口径统一 |
| gettext/第三方库 | 明令禁止 |
| 编译期两份二进制（zh/en 各一） | 双倍构建产物、切换不能运行时做、每加一个字符串要动两处，否 |
| 只翻显示点、不改调用点 | file_browser 的错误字符串在**产生点**就定了文案，显示点只有 `%s` 组装槽，不回包裹无法翻；见 §3 边界 |

### 带参数的句子（%s / %zu / %d / %.2f）

- **键 = 完整格式串**，en 值也是格式串；`printf(buf, sizeof buf, L_("已把「%s」改名为「%s」。"), a, b)` 照常工作（`L_` 返回 `const char *`）。
- **语序**：普通 printf 无法重排参数（无编号参数），故约束：**en 译文必须保持与 zh 相同的 % 说明符顺序**，措辞绕开重排。清单里已全部按此写（如 `「%s」是文件：%s，修改于 %s。` → `"%s" is a file: %s, modified %s.`）。抽查确属无法保持顺序的（本次没有），施工时把该句拆成两步格式化或拆成两个可翻译片段，不允许在表里偷偷换序。
- **机械校验**：`test_desktop_lang.c` 逐条比较 zh/en 的 `%` 说明符序列一致（类型+顺序），不一致直接 FAIL；`test_langtab_nl.c` 的"反斜杠 n / 换行数对齐"两条纪律照搬。
- **单复数**：不做复数分支（中英这一对的最简解，与 occ 表一致）。句中带计数的用 `item(s)` 形式（occ 先例：`%zu earlier message(s)`）；独立状态计数（`%zu 项` → `%zu items`）直接复数。本次清单 1062 条已按此写完。
- **标点**：`「」` → ASCII 双引号 `"`（occ 表先例：`未知主题「%s」` → `unknown theme "%s"`）；`。`→`.`；`、`→`, `；`…`→`...`；分隔符 `·` 与全角空格布局保留原样（渲染字体已含该字形，occ 表 `OCC · replay` 同例）。
- **转义注意**：表由脚本生成，`\n` 必须生成真转义（曾踩过字面 `\n` 两字符的坑，`test_langtab_nl` 的 L1 检查照搬）。

## 2. 开关放在哪、谁能改、怎么生效

### 存放位置与格式（系统级，非用户级）

- **文件**：`/etc/aikernel/lang.conf`，一行 `lang = zh|en`。解析容忍：空行、`#` 注释、空白、未知键（忽略）；值非法/文件缺失/不可读 → **默认 zh**（出厂态逐字节不变）。
- **为什么放系统目录、不进 `$HOME/.occ/settings.toml`**：那个文件是 occ 的**用户级行为开关**（autocompact/memory_write，B3 设计、0600、审计绑 UID 语义），而本次口径是"系统级一个开关管两端"；桌面进程根本不读 `$HOME/.occ`。`/etc/aikernel/` 已有先例（aik-console 读 `/etc/aikernel/console.d/default-mode.conf` 选桌面/文字模式），同目录加一个 `lang.conf` 是最小增量。也不放进 `~/.aikernel/`（那是用户私有配置根，模型密钥所在，被设计为"用户级各管各"）。
- **共享读取模块**（唯一新共享件，libc-only，两端各自链接）：
  - `user/shared/lang/ui_lang.c` + `user/shared/include/ui_lang.h`
  - API：`int ui_lang_conf_load(char *out, size_t cap, char *err, size_t errlen)`（读+解析+回落 zh）；`int ui_lang_conf_store(const char *lang, char *err, size_t errlen)`（同目录临时文件 + rename 原子写，0600/0644，仿 `occ_settings.c` 的写面）；`const char *ui_lang_normalize(const char *s)`（en/zh 归一，其他值回 zh）。
  - 测试覆盖路径：环境变量 `UI_LANG_CONF` 显式指定文件路径（仿 `OCC_SETTINGS_PATH`），测试把它指到临时文件；`occ_settings` 单测的写法可直接抄。
- **桌面 Makefile 与 occ Makefile 各加一条对象编译**。**风险**：这两个 Makefile 正被另一路施工改（工作区有未提交改动），P0 合入时必须以最新提交态为基础重放，避免冲突。

### 优先级与生效路径

```
解析顺序（两端一致）：OCC_LANG 环境变量（值合法才生效） > /etc/aikernel/lang.conf > zh
```

- **桌面**：`shell.c main()` 早期调 `desktop_lang_init()`；同时 `setenv("OCC_LANG", 生效值, 1)` —— 此后 `chat_process` spawn 的 `occ --desktop-chat`、以及其它子进程**继承同一语言**，桌面内产生的后端文案（工具描述/进度/确认）与界面语言一致。
- **文字端 occ**：`tui_lang_init_env()` 改为"env 优先，否则读 lang.conf"（函数名与调用点不变，改动在 `occ_lang.c` 内 5 行）。
- **运行中生效**：
  - 桌面：设置行切换 → `desktop_lang_set_en()` 翻转静态档位 + `setenv` + 全量重绘即可（每次绘制都过 `L_()`，无缓存）。**已存在的 chat 子进程保持旧语言直到下次 spawn** —— 接受并写进文案（该子进程生命周期=一轮对话，影响窗口小）；后续如需硬同步，可在 occ_chat.h 加一个控制帧，本轮不做（协议不动）。
  - 文字端：`/lang` 已是运行时内存切换（渲染逐帧取 `L_()`），保持不动；重启 TUI 后读 lang.conf。
  - 一个开关管两端的语义 = **持久状态只有 lang.conf 一份**；会话内的 `/lang`、桌面设置行是即时生效的临时切换，切换提示里如实说明持久化方式。

### 谁能改、权限降级

- **持久化（管理员）**：`aikctl lang get` / `aikctl lang set zh|en`（写 `/etc/aikernel/lang.conf`，原子写，root 权限）。aikctl 是**既有的**出厂工具（`/usr/local/bin/aikctl`，脚本形态，occ 的 policy 工具已在用它），扩展一个子命令不引入新运行时件。
- **普通用户（席位用户身份跑桌面与 TUI，对 /etc 只读）**：
  - 文字端 `/lang en|zh`：本进程内存态即时切换（现状保持），提示文案从"OCC_LANG=en 可持久"改为"持久化需管理员：aikctl lang set en"。
  - 桌面设置行：切换本桌面实例语言 + 尝试 `ui_lang_conf_store`；返回 EACCES 时提示"本次界面已切换；系统级持久需管理员 aikctl lang set"。
  - 是否给席位组开组写权限（让普通用户能持久切）→ 见 open-questions Q2，本设计默认不给。

### 默认与回落

文件缺失 / 不可读 / 值非法 / 空文件 → zh。出厂镜像不放这个文件即全中文，行为与今天逐字节一致。

### OCC_LANG 的处置

**保留原名、保留语义，只扩优先级**（env > 文件）。理由：`tests/console/tui/test_input_trace.c`、`test_wd_progress.c` 等显式 `unsetenv("OCC_LANG")` 依赖它，`/config get lang`、`/lang` 提示都已引用；改名收益为零、破坏面大。唯一注意：现有测试 `unsetenv` 后此前必然 zh，现在会读 lang.conf —— 构建机出厂该文件是 zh（或不存在），不构成破坏；为稳妥，测试套件入口可设 `UI_LANG_CONF=/nonexistent`（写进 test 套件 Makefile 一行）。

## 3. 翻 / 不翻：判定规则与边界

**判定规则（按序）**：
1. 凡被绘制到屏幕、用户可读的字符串 → 翻（菜单、按钮、对话框、标题、状态行、通知、占位提示、错误文案、设置说明、语音状态、IME 徽标）。
2. 产生后**离开本进程边界**的字符串 → 不翻：AI 提示词/协议文本（`shell.c` canvas_prompt，含示例里的 `"label":"时间"`）、协议帧类型与键名（occ_chat.h 的 T/R/P/C/A/D/G、JSON 字段名）、配置键名、命令名（`aikctl`、`aik-voice-model download`）。
3. **存储数据**（写进 sqlite/JSON 状态、重启后还在的）→ 数据层不翻，**显示点查表**：画布默认标题 `超级画布`/`画布 %<PRId64>`（canvas_store.c:261,263）、出厂布局 JSON 模板的卡片 label（canvas_layout.c:16-21 的 `系统内存/根分区余量/本地时间`）、内置壁纸名（`峡湾晨光/赤岩暮色/素色`，canvas_layout.c:158-160）。做法：标题绘制点经 `ui_canvas_title_display(stored_title)`（空/默认样式的键查表，用户改名后不命中→原样显示）；卡片 label 绘制点直接 `L_(label)`（精确键查表，AI 生成或用户数据不命中→原样，天然安全）。
4. 非显示文本 → 不翻：设置搜索的关键词行（workspace.c find_preset 11 行，zh+en 混合索引，en 用户搜 "theme" 命中既有英文词）；stderr 调试行（桌面源码的 stderr/usage 现在全是英文，无一含中文，已核实）。
5. 错误信息**翻，且在产生点包**：file_browser.c（文件引擎）产生、files_ui 显示的全部 115 行错误文案在 `file_browser.c` 内包 `L_()`；`files_ui_engine_error` 只做组装，不再翻（它的组装骨架 `「%s」`/`%s：%s%s。` 本身入表）。

**边界情况标记（清单"备注"列已标）**：
- `puts`/`fprintf(stderr)`：桌面源码**没有**任何含中文的 stderr/puts 行（grep 核实为 0），无需边界处理；文字端 `occ: ...` 人话日志行归 occ 侧 L_()（已覆盖，669 条表含此类键）。
- 文字端 `/permission` 输出：属文字端 occ 的 L_() 体系（LD-01 波次），**不在本单 1078 条范围**；桌面不重复翻从 `--desktop-chat` 子进程流进来的确认/进度文案（occ 侧已按档生成）。
- AI 草稿/画布状态里的用户数据（卡片 label、画布改名）是数据不是 UI，永不翻；显示点查表只对"出厂已知键"生效。

## 4. 测试策略

### 4.1 现有中文断言测试（零改动是硬要求）

zh 是缺省档且 `L_()` 恒等返回，`tests/desktop/native/` 下 21 个含中文的测试文件（其中 C 侧重断言：test_file_ops.c 242 行、test_files_ui.c 182 行、test_wallpaper_pick.c 19、test_file_browser.c 17、test_canvas_store.c 17、test_voice_process.c 4；python 侧中文多在注释/夹具名，断言走像素颜色不走 OCR——已核实 frame_input.py 无文本识别）在默认出厂态**原样通过**。注意测试夹具里的中文**文件名**（"资料库"等）是数据，永远不翻，与机制无关。

### 4.2 新增 C 测试 `test_desktop_lang.c`（对齐 test_langtab_nl 纪律）

- Z1 zh 恒等：对每条表键 `desktop_lang_get(key) == key`（指针相等）。
- E1 en 全命中：en 档查表 `strcmp(en, zh) != 0`，缺键即 FAIL（表完整 = 不允许静默回落）。
- L1/L2 照搬：无字面 `\n` 两字符；每条 zh/en 换行数相等。
- F1 `%` 说明符序列一致（类型+顺序）。
- P1 存储默认值显示点：`ui_canvas_title_display("画布 5")` → `Canvas 5`、`("超级画布")` → `Super Canvas`（zh 档原样）。

### 4.3 机械检查（脚本入库，施工验收门）

放 `build/i18n_check_desktop.py`（构建机有 python3，测试已在用；仅构建期运行）：
- **C1 包裹覆盖**：扫描 `user/desktop/native/*.[ch]` 所有含 CJK 的字符串字面量，凡不在 `L_(...)` 内且不在允许清单（canvas_layout.c 16/17/18/21、shell.c canvas_prompt、workspace.c find_preset 关键词行——清单以文件+行号硬编码进脚本，行号漂移即报错逼人更新）→ FAIL。**这保证 907 行里每个用户可见中文都被机制覆盖，增量回归也被挡。**
- **C2 表键 ⊆ 源码字面量**（字节精确相等）：防 occ 踩过的丢键/键漂移（P-58）；键在源码消失即 FAIL。
- **C3 源码 `L_(` 键 ⊆ 表键**：防止表漏译（漏译会静默回落中文，测试难发现，故必须机械挡）。
- **C4 显示点补充键**：`本地时间/系统内存/根分区余量/时间` 等不以源码字面量存在的显示点键，登记在 `desktop_lang_display_keys.txt`（入库），脚本校验它们在表里。
- **C5 中文逐字节不变**：施工前用本设计附带的提取脚本（`design/i18n/_tools/extract_strings.py`，工作区设计稿区，不进 git；已按 c0789ba 跑通）对基线跑出字面量多重集；施工后重跑比对，两集合须完全相等（差一条都 FAIL）。这是"中文字节不变"的机械门。

### 4.4 「英文一遍」怎么跑

- **C 侧**：test_desktop_lang.c 全表跑（上面 Z1–P1），加上 test_wd_progress 的模式——不影响现有用例，不重写 500+ 条英文期望（重写既贵又脆，表本身已有 E1 全命中断言兜底）。
- **python 帧测试（像素断言，无 OCR）**：现有套件用 `OCC_LANG=en` 再跑一遍（桌面读同一优先级，无需新测试环境变量）：desktop shell、files 窗口全流程（test_files_ui.py）、画布草稿/预览（test_canvas_draft.py、test_preview.py）、应用列表（test_apps.py）、dock IME（test_dock_ime.py）、X11（test_x11.py）。这些断言基于颜色/矩形/交互回执，**en 下应当全绿；任何红 = 真实布局或行为回归**，按 §5 处理。
- **截图**：en 档对 6 个关键屏（桌面+dock、files、画布总览、设置各分类、通知抽屉、AI 工作台）在 1024×768 出 PNG 存档，人工过一遍（本单附带的窄槽清单是重点检查页）。

## 5. 布局风险（1024×768）

量化（按显示列宽，中文=2、ASCII=1，详见 inventory-summary）：
- 1062 条可翻条目中，en 宽于 zh 1.15 倍以上的 886 条——普遍现象，不是逐条修的对象。
- **窄槽高危 92 条**（zh ≤12 列、en >18 列）：状态行文案（`等待会话接入`→33 列）、错误短语（`覆盖目标失败`→30 列）、状态徽标类（`通知`→Notifications 13 列 vs 4 列）。集中在：files 状态行、file_browser 错误、workspace 状态词、dock 提示。
- **长句 29 条**（en >90 列）：设置页说明段、对话框正文、安全边界说明——这些区域现有代码本就多行绘制/按像素截断，风险是**行数增多**。

**处理规则（施工统一执行）**：
1. 词表优先：译文一律从 glossary-en.tsv 取词，禁止同一概念两种译法（这是长度失控的第一道闸）。
2. 窄槽文案以"信息优先级"截断：状态行/徽标按现有像素测量截断加 `...`（桌面绘制层已有像素宽度测量，files_ui_text.c/surface.c 的排版 helper 沿用）；按钮矩形不因英文加宽（固定 rect 不动，文字内截断）。
3. 多行区域（对话框、设置说明）允许自然换行，但**新增行数不得超过该面板预留行数**；超了先压译文（给短变体），再考虑动布局——本轮**不改任何 rect**。
4. 固定搭配短码：输入法徽标用 `CN`/`EN`（2 列，与中/英等宽），不用 "Pinyin/English"（清单已按此写）。
5. 排查方法：§4.4 的 en 一遍 python 套件 + 6 屏截图；失败项对照本清单的 92/29 两条名单定位。

## 6. 术语表

见 `glossary-en.tsv`（60+ 词条）。要点：`任务栏`与`底栏`统一译 **dock**（源码两词混用，照抄会分叉）；`还原`=Restore、`恢复`=Restore/Recover 按语境（回收站还原一律 Restore）；`彻底删除`=Delete forever；`组件`=widget（不是 component）；`输入法`=IME；`席位`=seat。

## 7. 施工拆分（文件集互斥，两路可并行）

| 包 | 文件集 | 字符串处数 | 风险点 | 验收 |
|---|---|---|---|---|
| **P0 机制与共享模块**（先行，串行） | `user/shared/lang/ui_lang.c`+头（新）、`user/desktop/native/desktop_lang.c/h`+`desktop_lang_tab.h`（生成）、`desktop/Makefile`、`occ/Makefile`、`occ_core/occ_lang.c`（env 优先级 5 行）、`build/i18n_check_desktop.py`、`tests/desktop/native/test_desktop_lang.c` | 0（纯机制） | **两个 Makefile 有并行施工在改，合入前先对齐最新提交**；occ_lang.c 改动要保 `unsetenv` 测试绿 | 两端单测绿；`UI_LANG_CONF` 临时文件读写测绿；i18n_check 空跑绿 |
| **P1 files 系**（并行①） | `file_browser.c`(115)、`files_ui.c`(176)、`files_ui_text.c`(0,不动) | 291 | 错误文案在产生点包裹；`files_ui_engine_error` 组装骨架；errno 表 23 条 | C1–C5 绿；files 相关 C 测试+python en 一遍绿 |
| **P2 canvas**（并行②，P0 后） | `canvas_ui.c`(242)、`canvas_layout.c`(11)、`canvas_store.c`(2)、`app_catalog.c`(1) | 256 | 允许清单 4 条 JSON 模板；显示点查表（标题/壁纸名/卡片 label）；`画布 %` 的 PRId64 拼接键 | 同上 + P1 断言（标题显示点）绿 |
| **P3 workspace**（并行③，P0 后） | `workspace.c`(417) | 415 | 单文件最大；find_preset 关键词 11 行在允许清单；设置页长句 29 条多数在此；composer 提示带快捷键词序 | 同上；en 一遍 python 套件（workspace 相关屏）绿 |
| **P4 杂项**（并行①，与 P1 同批） | `shell.c`(58)、`notice_drawer.c`(17)、`surface.c`(3)、`wallpaper_pick.c`(29)、`wallpaper_pick_jpeg.c`(7) | 114 | shell.c canvas_prompt 在允许清单（勿包裹）；语音/IME 通知与状态文案 | 同上；dock/通知 en 截图过检 |
| **P5 英文一遍与截图**（收尾，串行） | 测试配置 + `design/i18n/_tools` 提炼的检查脚本落地 | 0 | 像素测试在 en 下的布局回归处置（§5 规则 2/3） | 全套 zh 测试绿 + en 一遍绿 + 6 屏截图归档 |

**施工顺序**：P0 →（P1 ∥ P4）→（P2 ∥ P3）→ P5。每个包的 diff 形态必须只有两类改动：`L_()` 包裹（不动 zh 字节）+ 新增表行；出现第三类（改文案、改 rect）即为违规。翻译基准 = `strings-inventory.tsv` 的英文建议列（施工可微调措辞，但术语必须守 glossary）。

## 8. 本设计的边界声明

- 只设计桌面原生 1078 条 + 共享开关；文字端 occ/console 自身文案（L_TAB 669 条、1058 个 `L_()` 调用点）已由既有机制覆盖，本轮不动（除 §2 的 5 行优先级改动）。
- desktopd（web 前端）与 aik-greeter 未在统计范围；`/etc/aikernel/lang.conf` 的读取方式对它们开放（共享模块现成），接入另立设计。
