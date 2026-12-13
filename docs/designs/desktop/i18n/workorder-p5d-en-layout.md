# 工单 p5d · 英文版面修正（标签截断、折行、启动期字符串）

> 状态：**在施工**（2026-12-10 派发，交付在证据包 p5d@4b00a6c76055（工作区证据目录 `work/gui-refresh/accept/`，不进 git）；验收后随报告归档）。派发时点原定 W4 验收之后（文件集互斥，见 §6），实际先派、后合并。写于 2026-12-10，状态 2026-12-11 更正（文档评审 R09 指出头部没跟上）。
> 迁入注（2026-12-13）：仓内 `97c3efc` 已含 `build/i18n/strings/p5d-en-layout.tsv`（本单产物已合并入库）；上面状态行仍写「在施工」，迁入未改原文，待验收负责人追认后改头部并归档。

## 1. 背景

多语言机制 `031234a` 与界面包裹 `e650f3c` 已入库。候选机实拍（提交 `e650f3c`，`1024×768`）证明机制成立，同时查出英文版面的三类问题。证据：

- 截图与问题清单：证据包 multilingual@ee842a126755 内 README.md、同目录 screenshots/（工作区证据目录 `artifacts/desktop-refresh-2026-12/`，不进 git）
- 审图记录：证据包 candE@1dfeb480315d 内 review-main.md

## 2. 要修的三类问题

### A. 英文标签被截断

英文比中文宽，固定宽度的控件把文字省略成「···」。最严重的一处在文件窗口工具栏：复制、粘贴、删除、刷新只剩「Co···」「Pa···」「De···」「Re···」。清单（实拍所见，不限于此）：

| 位置 | 被截断的标签 | 截图 |
| --- | --- | --- |
| 文件窗口工具栏 | New folder、Copy、Paste、Delete、Refresh、Show hidden files | `files-window-en.png` |
| 文件窗口右上 | Minimize | 同上 |
| 文件窗口侧栏与路径格 | Downloads、Home、Trash | 同上、`trash-view-en.png` |
| 文件窗口提示与空文件夹 | Space adds to selection、This folder is empty | 同上 |
| AI 工作台 | Collapse navigation、Earlier messages、EN · switch to Pinyin | `ai-workspace-en.png` |
| 设置窗口标题 | Settings（截成「Settin···」，且与后面的分组名挤在一起） | `settings-*-en.png` |
| 设置各页的按钮与徽章 | Recommended、Refresh、Reset、Review、Dismiss | 同上 |
| 设置各页小节标题 | Local voice dictation and speech、Current session and devices、AI model connection security boundary | 同上 |
| 键盘页 | Switch to Chinese Pinyin | `settings-keyboard-en.png` |
| 外观页（挑选器） | Pick a local image、Restore built-in wallpaper、notifications · right | `appearance-page-en.png` |

要求：

1. **先量后改。** 交一份清单：英文态下每一个会截断的位点（控件、原文、可用宽度、所需宽度）。证据包 p5c@766c67cee714 内 _scratch/ 里已有度量脚本（`measure.py`、`fit.py`、`showcut.py`），能复用就复用。
2. **按钮宽度随文字走**，中文态的尺寸不得因此变化。
3. 工具栏确实放不下时，按桌面惯例处理（收进「更多」、图标加悬停提示），每一处版面微调在报告里单独列一行：位点、改法、理由、前后宽度。
4. 不许靠把英文砍到看不懂来过关。「Co···」这类不算过。
5. 设置窗口标题要放得下「Settings」与分组名。

### B. 英文说明文字的折行

- 现在按像素宽度硬折行，单词被掰断：「previ / ew」「k / eep」「i / nstantly」「http://12 / 7.0.0.X」。
- 句子连接处缺空格：「rule.In」「90%.Usage」。

要求：

1. 英文在空格处折行；只有超过整行宽度的连续串（长路径、长网址）才允许在任意处断。
2. 折行不得吞掉空格，也不得在行首多出空格。
3. 查清「rule.In」「90%.Usage」是源文本本来就缺空格，还是折行吞的，分别修。
4. 中文折行行为不变。

### C. 启动时定下的字符串不随切换变化（缺陷）

- 切到英文后，设置 › 声音页仍有一句中文「语音需要本地转写模型」；重启会话后才是英文。
- 原因：`user/desktop/native/shell.c:2727`（及 2729）在进程启动时把 `L_(…)` 的**译文**存进 `view.workspace.voice_setup`，画页面时直接用存好的字符串（`workspace.c:2905`）。
- 同类：设置 › 外观「画布壁纸」一栏直接显示存储的中文名「峡湾晨光」，挑选器页显示的却是「Fjord Dawn」。

要求：

1. 这一类改为**存键、画的时候翻译**：存枚举或字面量键，显示处过 `L_()` 或显示名函数。
2. 排查桌面代码里所有「把 `L_()` 的结果长期持有」的写法（`grep -n "= L_(\"" user/desktop/native/*.c` 有 41 处，另有经变量间接持有的）。逐处判定：启动时赋值、之后才画的，必须改；事件当时生成随即显示的，可以不改，但要写明理由。
3. 壁纸名在设置 › 外观的显示改为与挑选器一致（经显示名翻译；存储值不动）。

## 3. 测试（修复必带测试）

1. **切换后不重启，与重启后，界面文字相同。** 至少覆盖声音页的那一句与外观页的壁纸名。
2. **英文态下不得出现省略。** 把第 2.A 节清单里的每个位点做成断言：英文态渲染后，该标签的完整文字可见。允许的白名单要逐条写明理由。
3. **折行单测。** 给定英文句子与宽度，断点只落在空格处；中文用例照旧。
4. 既有检查照过：`build/i18n/i18n_check_desktop.py --strict`（0 条未包裹未豁免）、中文字面量基线不变、中文像素套件不变。
5. 像素门禁（p5b 在做）里加上「英文态不得出现省略」这一条，交给验收负责人合并。

## 4. 交付

放在证据包 p5d@4b00a6c76055：

- 改动的源文件与测试（按验收负责人给的工作树交付，不提交）
- `report.md`：三类问题各自怎么修的；版面微调逐条；没改的 `L_()` 持有点及理由
- `fit.tsv`：截断位点的清单与修后结果
- `wording-changes.tsv`：新增或改动的用户可见文案，中英各一列
- 自查命令与输出

## 5. 约束（逐字遵守）

- 不用 sudo、不以 root 身份操作；不连接任何虚拟机，除非工单写明；构建机只经 `l1` / `l1scp` 包装脚本、只动自己的工作树。
- 不提交、不推送；结论写成摘要返回，由主会话登记。
- 不动共享树；不动 `docs/plans/integrated-system/companion-development-plan-2026-12-03.md`。
- 密钥零落聊天/日志；个人凭据、用户资产、内网材料不写进任何文档。
- 不在 `/run` 上留只存在于内存盘的工作；门禁日志拉回 Windows。

## 6. 与其他工单的关系

- **W4**（替换 → 回收站）在改 `file_browser.c`、`file_browser.h`、`files_ui.c` 与它的测试。p5d 的第一波**不碰这四个文件**：先做清单、设置页（`workspace.c`）、工作台标签、启动期字符串（`shell.c`）；文件窗口工具栏的版面等 W4 验收入库后做第二波。
- **p5c**（英文措辞通读）会提出译文改动。p5d 以版面与机制为主；确需改译文的，写进 `wording-changes.tsv`，由验收负责人与 p5c 的提案一并裁决，不各自改表。
- **p5b**（英文像素门禁）需要 p5d 的位点清单来做断言，两家通过验收负责人交换清单，不直接改对方文件。
