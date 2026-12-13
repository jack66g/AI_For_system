# 工单 p6 · 多语言一批的合并轮（p5a + p5b + p5c 裁决 + p5d，在 `a47ef79` 上）

> 状态：已派（2026-12-11 10:43 写，10:47 派出；施工中）。工作树：构建机 `wt-p6`（提交 `a47ef79`，开工时干净，由验收负责人建好）。交付到证据包 p6@5dc9a4746f16（工作区证据目录 `work/gui-refresh/accept/`，不进 git）。写于 2026-12-11。

## 1. 背景

四路交付都基于 `e650f3c`。集成头已经是 `a47ef79`（比它多两笔：W4 `d106123`「替换时旧项先进回收站」、sec1 `a47ef79`「宿主写类工具不得动 `~/.aikernel`」）。四路改了同一批文件，要合成一棵树，而且合成之后测试要全绿。

证据包引用写法：包名@摘要前缀，实体在工作区证据目录 `work/gui-refresh/accept/` 与 `artifacts/desktop-refresh-2026-12/`，不进 git；源码路径相对源码仓根。

| 代号 | 交付在哪 | 改了什么 | 裁决与说明在哪 |
| --- | --- | --- | --- |
| p5a | 证据包 p5a@5e3e8ca380b0 内 tree/（17 个整文件） | 语言表加可选的第三列 `en_plural`；`LN_()` 与 `desktop_lang_get_n`；生成器与检查器（C6、C7） | 证据包 p5a@5e3e8ca380b0 内 report.md（验收通过） |
| p5b | 证据包 p5b@c7643f60dfbc 内 tree/（10 个，全在 `tests/`） | 英文像素门禁；`tests/Makefile` 的 `desktop` 拆成 `desktop-zh` 与 `desktop-en` | 证据包 p5b@c7643f60dfbc 内 rulings.md、RERUN.md |
| p5c | 证据包 p5c@766c67cee714 内 wording.tsv、plurals.tsv、fit.tsv | 只交提案 | 证据包 p5c@766c67cee714 内 rulings.md（哪些采纳都写了） |
| p5d | 证据包 p5d@4b00a6c76055 内 tree/（17 个整文件） | 英文版面修正：截断、折行、启动期字符串 | 证据包 p5d@4b00a6c76055 内 rulings.md、report.md |

## 2. 要做的

### 2.1 合并四路

顺序：**p5a → p5c 的裁决（改表）→ p5b → p5d**。

- 每一路的每个文件相对 `e650f3c` 做三方合并到 `a47ef79` 上（`git merge-file` 或等价做法）。**不许整文件覆盖**。
- 逐文件记：干净合并，或冲突几块、每一块怎么解、为什么这么解（两边的意图都要保住）。
- 已知会撞的地方（实际以合并时看到的为准）：

| 文件 | 谁和谁撞 |
| --- | --- |
| `user/desktop/native/files_ui.c` | p5a 包裹文案 × W4 已入库的改动（p5a 报过至少 1 块） |
| `tests/desktop/native/test_files_ui.py` | p5b × W4 |
| `tests/Makefile` | p5b 拆目标 × p5d 往 `desktop` 里加了一行 |
| `user/desktop/native/workspace.c`、`shell.c`、`canvas_ui.c` | p5a 把 `L_(` 改成 `LN_(` × p5d 约几十处宽度改动 |
| `build/i18n/i18n_check_desktop.py` 与 `test_i18n_check_desktop.py` | p5a 的 C6、C7 × p5d 的 C2（不含中文的 `L_()` 键算源码字面量） |
| `user/desktop/native/desktop_lang_tab.h` | **不手并**：四路都到齐后用仓里的生成器重生成 |

### 2.2 门禁清单怎么定（`tests/Makefile`）

- `desktop` = `desktop-zh` + `desktop-en`。
- 两档都跑的那一份里有：`test-label-wrap`、`test-lang-follow`、`test-settings-lang`。
- `desktop-en` 里有：`test-en-layout`、`test_english_words`。
- `desktop-zh` 显式写 `AIK_TEST_LANG=zh`。
- p5b 的 `test_english_words.py` 现在对文件窗口还会红（那 21 条文字留给第二波）。给它一份**显式白名单**只放文件窗口的位点，每条写理由并指到证据包 p5d@4b00a6c76055 内 fit.tsv 的行；规矩与 p5d 的 `test_en_layout.py` 相同：白名单只能跟着收缩，某一条不再命中就判红。

### 2.3 落实 p5c 的裁决

按证据包 p5c@766c67cee714 内 rulings.md 逐条办，不自行增减：

- A 的 1（直双引号）、4（美式拼写）、5（五个短状态词）：改 `build/i18n/strings/` 下的表。
- A 的 6：顶栏那一格放 `Professional AI`，要放得下（版面在 p5d 的范围里，合并后确认）。
- A 的 8：登录卡片（`user/console/greeter/aik-greeter`，是脚本）的 `test_en_widths` 上限放到真实卡片宽度（900 px，约 37 字符），提示用 `Tab switch  Enter login  Esc quit`。
- A 的 10、B 的 9、13、14、C 的五条「必须改」：都办。C 节里有四处缺空格（`workspace.c` 两处、`base.tsv` 两行、`aik-greeter` 一处）。
- A 的 2（中圆点后的大小写规则）：规则本身由验收负责人写进 `en-style.md`；你只在 p5d 的版面里顺手把普通词统一成小写。
- **不动的**：A 的 3（occ 那 4 行，只登记）、7（字体，另一件事）、9（occ 表的生成链，治理项）、11（`Delete forever` 保持）、B 的 1–8、10–12。
- **occ 的语言表**（`user/ai-runtime/occ/occ_core/occ_lang_tab.h`）按裁决要改行（B 的 13、14 等）：改行必须在报告里逐行列出改前与改后；不许重排、不许动别的行。

### 2.4 英文复数审计

- W4 新增了 7 条带计数的英文句子（`build/i18n/strings/w4-replace-trash.tsv`，例如 `Restored %zu items: %s`）。逐条看调用处：**计数到得了 1 的**，接进单复数机制（表里给第三列，调用处换成 `LN_()`）；到不了 1 的写明依据；有两个计数的那一句改成对两个计数都中性的写法（p5c 给过）。
- p5c 在 `plurals.tsv` 里点名的 10 个键：逐个列出调用处作证（哪些到不了 1、所以不加第三列）。
- occ 那边维持 `(s)` 的写法。
- 结果写成一张表 `plurals-applied.tsv`：键、调用处、计数能不能到 1、处置、依据。

### 2.5 生成物与检查器

- `desktop_lang_tab.h` 用 `build/i18n/gen_desktop_lang.py` 重生成；`--check` 要 OK。
- `build/i18n/i18n_check_desktop.py --strict` 要 PASS。
- 若中文字面量基线（`cjk_strings_baseline.txt`）按工具自己的约定需要重生成，就重生成，并在报告里写明（提交说明由验收负责人写）。

## 3. 测试（合并后必须全绿，原始输出留档）

构建机、普通用户、构建目录放树外（p5d 的做法见证据包 p5d@4b00a6c76055 内 report.md §8；p5b 的命令与坑见证据包 p5b@c7643f60dfbc 内 RERUN.md）。至少跑：

1. `python3 build/i18n/test_i18n_check_desktop.py`、`test_gen_desktop_lang.py`
2. `gen_desktop_lang.py --check`、`i18n_check_desktop.py --strict`
3. `make -C tests desktop`（两档）——这是全量门禁跑的那一项，必须 rc=0
4. `test-desktop-lang`、`test-settings-lang`、`test-label-wrap`、`test-lang-follow`、`test-en-layout`
5. W4 自己的 `test_file_ops` 与 sec1 的测试不受影响（它们不在你的改动范围里，跑一遍证明）
6. 变红验证各留一份：把合并结果里的 p5d 那部分撤掉，`test_english_words.py` 与 `test_en_layout.py` 要红（证明门禁真的在管事）

p5b 的巡走坐标是写死的，p5d 挪了东西以后没打中的停靠点会就地报错——按 `RERUN.md` 第 3 节改坐标，不许静默少看。带探针的预览先比时间，探针比预览新就先删预览再链。

## 4. 交付

放在证据包 p6@5dc9a4746f16：

- `tree/`：与 `a47ef79` 不同的每一个文件的整文件（仓库相对路径，LF、无 BOM）
- `changes.md5`：`tree/` 里每个文件的 md5
- `merge-report.md`：逐文件怎么合的（冲突块与解法）、落实了 p5c 的哪几条、occ 表改了哪几行、门禁清单最后长什么样、白名单内容、测试命令与结果、没做到的
- `plurals-applied.tsv`（2.4 的表）
- `wording-changes.tsv`：这一轮新改的用户可见文案，中英各一列
- `logs/`：原始输出
- `NOTES.md`：进度，每做完一步写一行（额度中断后从中断处续）

## 5. 约束（逐字遵守）

- 不用 sudo、不以 root 身份操作；不连接任何虚拟机；构建机只经 `l1` / `l1scp` 包装脚本（工作区 `work/gui-refresh/` 目录下的包装脚本 `./accept/bin/l1 '<命令>'`、`./accept/bin/l1scp <源> <目标>`，不进 git；从 Bash 里调，不要从 Python 里调），只动自己的工作树 `wt-p6`（构建机）与 `/tmp` 下自己的私有短目录。
- **不提交、不推送**；不建新的工作树；不动别人的工作树（`wt-p5a`、`wt-p5b`、`wt-p5d`、`wt-w4`、`wt-sec1` 等）与共享树。
- 只改四路交付涉及的文件，加上 2.3、2.4 明确点名的（`aik-greeter`、occ 语言表、`w4-replace-trash.tsv` 及其调用处）。不夹带任何别的改动。
- 不动 `file_browser.c/.h`、`files_ui.c/.h` 里 W4 的逻辑（`files_ui.c` 只做合并，不改行为）。
- 密钥零落聊天/日志/git；个人凭据、用户资产、内网材料不写进任何文档。
- 不在 `/run` 上留只存在于内存盘的工作；构建机根分区只剩约 15 G，树外构建目录用完要清，并在报告里写清留下了什么。

## 6. 验收负责人随后做的

全量门禁、字节核对后提交并推到构建机、候选机重装重拍英文。合并轮不碰这些。
