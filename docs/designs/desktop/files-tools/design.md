# AI 文件工具（同引擎）— 设计（只读调研产物，代号 ft1）
> 入库说明（2026-12-13 迁入 `docs/designs/` 时加；正文未回写，对齐轮=审核单 M）：
> - 已实装至哪个提交：本稿调研基线为 `e650f3c`；此后相关入库有 `a47ef79`（sec1 写类工具硬拒 `~/.aikernel`）、`c809523`（write/edit 走受守卫的写回）、`d106123`（替换进回收站）、`7090f18`（合并复制）。
> - 与实现的差异（还没做/待对齐）：sec2 四件收尾在途（读面拒绝、拒绝提前并落审计、`~/.occ` 同款弱点、沙箱回退区）；R09-2 的四处回写（第 368、387、416、519 行，行号以本稿现文为准）待审核单 M。

调研基线：`源码仓` @ `e650f3c`（工作区干净；只读，未做任何 git 写操作；未连构建机与任何虚拟机，**没有编译、没有跑测试**）。下文凡带 `文件:行` 的都是读码所得；推断处标【推断】，估计标【估计】，没核实的标【未核】。行号以 `e650f3c` 为准。

修订：本版是 2026-12-10 评审（`review-main.md`）之后的第二版。§1–§6 的结构与结论未变：订正了 7 处行号或计数，按评审意见 2 改写了 §2.7（窗口先看目录有没有变再重读），新增 §0.7 与 §7（评审两个问题的逐层依据、改动位置、与 14:12 版的差异清单）。14:12 版的其余 `文件:行` 引用已对着 `e650f3c` 逐条重打印核对过。

修订（2026-12-12）：文件窗口「复制遇同名文件夹」的冲突语义按复制问句的返工同步——改写 §1.5 的 S2（复制与剪切问同一句三键问句）、新增 S11 与 S12（文件夹照答跳过／自动重命名；合并复制先问后拷与多选续走）、改写 §2.4 冲突表的 copy 行与 §2.1 `conflict` 参数的括注；同日按验收裁决把 §1.5 的 S8 更正为现行行为（替换的旧项目进回收站，不再永久删除）。返工已独立评审通过并入库（提交 `7090f18`）。本次只动了上面点名的五处；其余 `文件:行` 引用仍以 `e650f3c` 为准（行号随提交漂移，已知悉，不逐行重对），新增的依据引函数名与所在副本的提交号，不另计行号。

记法：未写目录的 `file_browser.c` / `files_ui.c` / `canvas_ui.c` / `shell.c` / `chat_process.c` / `workspace.c` 在 `user/desktop/native/`；`tools.c` / `occ_tools.h` / `sandbox.c` / `read_tools.c` / `trace.c` 在 `user/ai-runtime/occ/occ_tools/`；`occ.c` 在 `user/ai-runtime/occ/`；`occ_settings.h` / `occ_session.h` / `loop.c` 在 `user/ai-runtime/occ/occ_core/`；`occ_utf8.h` / `occ_events.h` 在 `user/ai-runtime/occ/`（不在 `occ_tools/` 下）；`ai_user_policy.c` / `ai_lease.c` 在 `user/ai-runtime/policy/`。

---

## 0. 结论（先读）

1. **做，而且值得现在做。** 理念（任务书 §1.1，`docs/plans/integrated-system/task-book.md:156-171`）要求界面上人能做的每个操作都是同一个引擎、同样暴露给 AI。现状是：文件引擎只被桌面窗口和测试引用（`git grep -l file_browser` 命中 13 个被跟踪文件：`MANIFEST.sha256` 一件、`build/i18n` 两件、`tests/desktop/native` 四件、`user/desktop/native` 六件——引擎自身的 .c/.h、窗口、宿主与 Makefile），occ 侧零引用。

2. **一句话方案。** 把引擎 `file_browser.c/.h` 从 `user/desktop/native/` 搬到 `user/shared/files/`（去掉它仅有的两处桌面依赖），occ 以"复用对象"链入（与 occ 现在链 `user/shared/audit/audit_line.c` 同一做法）；新增 **3 件旗控工具**（`OCC_FILE_TOOLS=1` 才注册）：`files_list`（R，眼睛）、`files_organize`（W1，可撤销的手：新建／重命名／复制／移动／移到回收站／还原）、`files_destroy`（W2，不可撤销的手：彻底删除／清空回收站）。同名冲突用 `conflict` + `file_conflict` 两个策略参数表达，拿不准时工具**不动任何东西**、返回结构化的 `needs_decision`；写面沿用 occ 现有的写域与 W1/W2 门；每次写调用落一行结果审计；窗口侧补一个每 2 秒的巡检钩子（先比对目录的修改时间，变了才重读）。

3. **为什么是 3 件而不是逐个动词。** 一个工具对应一道门槛：看得见的（R）、做得回的（W1）、做不回的（W2）。9 件平铺动词会正好吃光 `OCC_TOOL_DYN_MAX`（40）剩余的 9 个位（现全旗 31 件），且每件的风险、审计键、目录行都要各写一遍。

4. **工作量：约 8–11 人日【估计】**，分 6 步，每步可独立验收（§5）。最大的一块不是工具本身（3–4 人日），而是引擎搬家带来的构建接线与门禁同步。

5. **主要风险。** (a) 引擎搬家同时动桌面 Makefile、occ Makefile、i18n 检查器、`MANIFEST.sha256`、树宪章实测数字；(b) 与"替换送回收站（W4）""复制遇同名文件夹也问（W5）"、i18n 三条在途改动改同一批文件，必须排序；(c) 差分红线"默认工具清单与请求字节零变化"——新工具只能旗控追加、不能进默认 9 件；(d) 安全面：越域、符号链接、AI 动自己的权限与审计文件、回收站撑满盘。

6. **对任务书前提的六处校正**（详见 §1.12）：AI 并非"只能走 shell"；occ 已有 rm/mv/mkdir 三件宿主文件工具；引擎没有决策回调；现有确认通道是二值的（是／否／本会话放行），没有多选一的问答通道；`tests/catalog.tsv` 与 `make -C tests catalog` 是两件不相干的事；现有 2 秒重绘**不重读目录**。

7. **评审后的状态（2026-12-10）。** §6 的 12 个拍板点已由验收负责人按推荐落定（`review-main.md` 第二节），另加三点意见，都已并入本版：现存的安全缺口单独立工单 sec1、先做（§7.1、§7.2 是给它的逐层核对与提示）；窗口巡检改为"先看目录有没有变再重读"（§2.7、§7.3）；桌面多选一问答帧与桌面设置工具两件立项，排在本设计之后。施工排在工程治理的结构调整步骤之后。

---

## 1. 现状盘点（代码库事实）

### 1.1 引擎是什么、谁在用、怎么单独链

- 引擎：`file_browser.c` 5714 行、`file_browser.h` 282 行，纯 libc（`dirent/fcntl/pwd/stat/unistd`，`file_browser.c:30-39`），Linux 上走 `renameat2(RENAME_EXCHANGE)` 做原子换位（`:2843-2853`）。
- 对外只有两处非 libc 依赖（`file_browser.c:4-6`）：`desktop_lang.h`（文案宏 `L_()`）与 `canvas_layout.h`（`canvas_text_valid()`，一个 12 行的纯函数，`canvas_layout.c:37-49`）。另含 occ 的 `user/ai-runtime/occ/occ_utf8.h`（纯头文件内联，`occ_utf8_valid` 声明在 `:25`；桌面 Makefile 靠 `-I../../../user/ai-runtime/occ` 找到它，`user/desktop/native/Makefile:4`）。
- 使用者：文件窗口 `files_ui.c`（窗口本体）与 `canvas_ui.c`（窗口的宿主，`canvas_ui.c:4-5, 2508-2564`）；测试 3 件 `tests/desktop/native/test_file_ops.c`（5928 行）、`test_file_browser.c`、`test_files_ui.c`。
- 单独链法（`user/desktop/native/Makefile:256-261`）：`cc -DAIK_FILE_BROWSER_TEST test_file_ops.c file_browser.c canvas_layout.c ../../shared/storage/store_json.c … desktop_lang.c …/ui_lang.c -lm`。也就是说，引擎"单独链"其实拖着桌面的布局件与两份语言表。
- 测试钩子：`file_browser_test_arm_fault()` 只在 `-DAIK_FILE_BROWSER_TEST` 时编入（`file_browser.c:13-28, 2406-2436`），产品二进制里是空实现。
- **审计：无。** `file_browser.c`、`files_ui.c`、`canvas_ui.c` 三个文件里 `grep -i audit` 零命中。

### 1.2 引擎 API 全表

返回形态统一是 `struct file_op_result`（`file_browser.h:77-103`）：`ok / err_no / succeeded / skipped / failed / path / message`，合并移动停下待问时另带 `needs_decision / ask_dst_is_dir / remaining / ask_failed / ask_fail_path`。`message` 是"操作名: 路径 (strerror, errno=N)"（`file_browser.c:298-320`）或引擎自己的中文说明（已包 `L_()`）。

| 能力 | 入口（`file_browser.c` 行） | 作用域与要点 | 冲突／决策 | 审计 |
|---|---|---|---|---|
| 打开／关闭 | `file_browser_open`:1482、`_close`:1301 | 根必须是规范绝对路径（含符号链接或不规范即拒，`:1513-1520`）；每次调用建一条目录 fd 栈 | — | 无 |
| 列目录 | `file_browser_total`:1989 + `file_browser_entry`:1994 | 只列目录与普通文件；回收站内另含符号链接（`:1044`）；隐藏项受 `show_hidden`（`:1038`）；名字须过文本校验（`:1040`）；上限：深 24 层、名 255 字节、路径 4096（`file_browser.h:9-23`） | — | 无 |
| 进入／打开 | `file_browser_open_entry`:1633 | 进目录；普通文件只刷新详情、并不"打开"（`:1561-1569`）；拒绝符号链接与特殊文件（`:1570-1573`） | — | 无 |
| 路径跳转 | `file_browser_navigate`:1759 | 支持 `~`、绝对、相对（`:1770-1796`） | — | 无 |
| 侧栏位置 | `file_browser_place_info`:734、`_list_places`:815、`_goto_place`:1812 | 主目录／下载／图片／设备／回收站（`file_browser.h:25-32`）；"设备"只是 `/media` 或 `/mnt` 一个目录（`:768-785`）；进回收站会**顺手建目录**（`:1826`） | — | 无 |
| 上级／后退／前进 | `_up`:1850、`_level`:1659、`_back`:1880、`_forward`:1897 | 视图状态 | — | 无 |
| 刷新 | `file_browser_refresh`:1696 | 重读当前目录 | — | 无 |
| 搜索 | `file_browser_set_search`:1918 | 当前目录的名字子串，仅 ASCII 大小写不敏感（`:123-146`），不递归 | — | 无 |
| 后缀过滤 | `file_browser_set_suffixes`:2001 | 壁纸选择器用（`files_ui.c:2428`） | — | 无 |
| 排序／隐藏 | `file_browser_set_sort`:1954、`_set_show_hidden`:1979 | 名称／大小／修改时间、升降、文件夹优先（`:874-909`） | — | 无 |
| 选择 | `_select_single`:2082 … `_get_selected`:2200 | 视图状态 | — | 无 |
| 新建文件夹 | `file_browser_mkdir`:4018 | 只在当前目录按名字；同名目录已存在且策略为覆盖时算成功、不新建（`:4044-4047`）；同名**普通文件**会被 unlink（`:4049`）；自动重命名重试（`:4058`） | 4 种策略 | 无 |
| 重命名 | `file_browser_rename`:4080 | 当前目录内；文件永不替换文件夹（`:4123-4129`）；换掉的旧项目**永久删除**（`:4145-4146`） | 4 种策略 | 无 |
| 复制 | `file_browser_copy_path`:4179 | 绝对或相对路径；目录遇同名目录=并入，嵌套同名文件按同一策略（`:3153-3314`）；不许复制进自身或子目录（`:4215-4218`） | 4 种策略 | 无 |
| 移动 | `file_browser_move_path`:4357 | `FILE_CONFLICT_MERGE` = 同名文件夹合并、遇未决同名文件停下（`:3566-3590`）；跨文件系统=拷贝再删（`:3907-3997`） | MERGE 停下待问 | 无 |
| 剪切／复制到剪贴板 | `_clipboard_cut`:4475、`_clipboard_copy`:4470 | 取**当前选择**（`:4418-4468`），剪贴板是每个浏览器实例私有的 | — | 无 |
| 粘贴 | `_clipboard_paste`:4615、`_clipboard_paste_merge`:4623 | 逐条聚合成一个结果（`:4504-4613`） | 后者是"合并 + 已决文件策略"的续跑入口 | 无 |
| 粘贴前查询 | `_paste_conflicts`:4643、`_paste_folder_conflict`:4671、`_paste_file_on_folder_conflicts`:4707、`_name_exists`:4629、`_name_is_dir`:4745 | **全部绑在剪贴板上** | 供窗口决定弹哪个问题 | 无 |
| 删除到回收站 | `file_browser_trash_path`:5139 | freedesktop Trash；跨文件系统=拷进回收站再删源；拒绝把回收站放进回收站（`:5010-5017`） | 无（回收站内自动起名） | 无 |
| 回收站查询 | `_trash_dir`:708、`_trash_count`:714、`_trash_info`:4952 | 件数、原路径、删除时间 | — | 无 |
| 还原 | `file_browser_restore_entry`:5365 | 落点取自回收站记录；记录经严格校验（`:4878-4897, 5304-5339`）；落点父目录缺失会自动建（`:5312`）；换掉的现有项目**永久删除**（经 `move_entry_internal`） | 4 种策略 | 无 |
| 还原前查询 | `_restore_conflict`:5445、`_restore_file_on_folder`:4762 | 按回收站内名字 | — | 无 |
| 彻底删除 | `file_browser_delete_path`:5500 | 拒绝根目录（`:5508-5519`）；递归删（`:2438-2527`）；顺手清匹配的回收站记录（`:5526`） | — | 无 |
| 清空回收站 | `file_browser_empty_trash`:5665 | 清 `files` 与 `info` 两个目录（`:5676-5677`），反复清扫到不再有东西（`:5614-5663`） | — | 无 |
| 错误查询 | `_last_errno`:5701、`_last_error`:5706、`_last_error_path`:5711 | — | — | — |

### 1.3 决策模型：没有回调

引擎**没有决策回调**。它是"停下、带答案重入"：`FILE_CONFLICT_MERGE` 的移动走到没人决定的同名文件前就停，返回 `needs_decision=1` 且不丢任何东西（`file_browser.c:4311-4328`），调用方问人，再带一个已决策略重新调用。测试也是这么驱动的（`tests/desktop/native/test_file_ops.c:2964-2984`：导航→选中→剪切→`_paste_conflicts`→`_clipboard_paste(MERGE)`→断言停下→`_clipboard_paste_merge(OVERWRITE)`）。窗口里对应的是 `files_ui.c:758-876`（`paste` / `paste_apply`）与对话框 `dialog_run`（`:1416-1488`）。

### 1.4 有几条规则不在引擎里，而在窗口里（工具必须照搬）

这些是 `files_ui.c` 的判断，引擎本身并不拦：

- 回收站内不能粘贴（`:772-775`）、不能新建（`:1090`）、不能重命名（`:1113`）；复制／剪切／粘贴按钮在回收站里禁用（`:1522-1524`）。
- 新建撞名一律拒绝并提示，不走替换（`:1163-1166`），实际调用用的是跳过策略（`:1168`）。
- 粘贴前先做顶层预检（`:776-801`）；没有顶层撞名就直接以覆盖策略粘贴（`:802-804`）。
- 还原只在回收站顶层可用（`:940-943`），并按第一个撞名项决定是否弹问（`:947-969`）。
- 重命名到一个被文件夹占用的名字时不提供"替换"（`:1181-1188`）。
- 对话框的默认焦点（`:602-611`）：破坏性问题默认"取消"，四个答案的名字问题默认"自动重命名"，合并默认"合并"，只保留目标的问题默认"跳过"。

### 1.5 窗口里的冲突语义（逐条，工具要与之一致）

| # | 语义 | 依据 |
|---|---|---|
| S1 | 文件永不替换文件夹，任何答案都不改这条 | 移动 `file_browser.c:3715-3748`、合并 `:3591-3624`；重命名 `:4120-4129`；复制 `:4240-4247, 3282-3291`；窗口不给"替换"按钮 `files_ui.c:552-558` |
| S2 | 复制与剪切在目录遇同名目录时问同一句：窗口问"合并／替换／取消"，"合并"逐项并入（途中遇未决同名文件再问），"替换"把旧文件夹**整只送进回收站**（"并入"语义的替换取消）。四选项问句（替换／跳过／自动重命名／取消）只用于没有同名文件夹对的粘贴（文件对文件、目录遇普通条目） | 复制问句返工版 `files_ui.c` 的 `paste`（先数同名文件夹对，有对就开三键的 `FILES_DIALOG_MERGE`，标题随移动／复制而变）与 `dialog_draw`；引擎侧 `FILE_CONFLICT_REPLACE` → `copy_dir_over_entry`（旧文件夹进回收站、新文件夹落名） |
| S3 | 剪切粘贴时目录遇同名目录，窗口问"合并／替换／取消" | `files_ui.c:786-791` |
| S4 | 合并：同名文件夹直接并，目标独有的内容不动；遇未决同名文件停下再问 | `file_browser.c:3750-3752, 3540-3565, 3566-3590` |
| S5 | 一个答案带完本次粘贴余下的同名文件 | `file_browser.c:4524-4535`（循环用同一个策略）；窗口注释 `files_ui.c:821-824` |
| S6 | "跳过"留下的文件留在源文件夹，源文件夹因此不删，剪贴板条目保留 | `file_browser.c:3552-3554, 3784-3792`；测试 `test_file_ops.c:3026-3032` |
| S7 | 停下待问时，之前已移入的不回退 | `file_browser.c:4316-4327`；窗口 `files_ui.c:852-855` |
| S8 | "替换"换掉的旧项目进**回收站**（带记录，可"还原"），不再永久删除；进不了回收站就整个不替换（按跳过计），两步之间旧项不会两边都没有（12-12 更正） | 现行只读副本 `源码仓`（`b1bb659`）的 `file_browser.c`：`replace_trash_old`（替换前半步，注释即"带记录，可还原"）、失败放回的前半步撤销、同盘／跨盘移动与复制、改名、还原各替换路径，状态句"已替换「%s」，原来的项目在回收站里。"；本表旧版行号以 `e650f3c` 为准、已随提交漂移，不另重对 |
| S9 | 自动重命名 = 名字后加 ` (2)`、` (3)`…，文件保留扩展名 | `file_browser.c:2219-2268` |
| S10 | "取消" = 停下不再继续，已移入的不回退 | `files_ui.c:1427-1431` |
| S11 | 文件夹盖住普通条目时，"跳过／自动重命名"照答：跳过 = 双方原地不动（无话）；自动重命名 = 给文件夹起新名、整只落到新名（旧条目原样）。合并／替换与未决问句的行为不变 | 复制问句返工版 `file_browser.c` 的 `copy_one_entry` 顶层名解析（与移动路 `move_entry_internal` 同一口径） |
| S12 | 合并复制的问题在**任何复制之前**提出：预扫在整个游走复制任何东西之前找到第一个未决同名对，把问题带回来；游走途中再遇未决项则停下，并把本趟已创建的条目撤下来——目的地回到问题之前的样子。所以"取消"零副作用、问句提出时源未动，这是它与剪切合并的差别（剪切走到未决项前才停，已移入的不回退）。多选续走从停下的那一条接着走，停问之前已拷入的不重拷（答自动重命名也不会多出一份）；续走途中再遇问句则重新记号 | 复制问句返工版 `file_browser.c` 的 `merge_tree_scan`（只 lstat 的预扫）、`copy_one_entry` 的头注、剪贴板续走记号 `clipboard_ask_index`/`clipboard_ask_pending`（剪切的截断压缩机制不变） |

### 1.6 引擎现在做不到的（如实：需新增）

| # | 缺口 | 说明 |
|---|---|---|
| E1 | 非剪贴板移动没有"合并 + 已决文件策略"的续跑入口 | `move_one_entry` 是 static（`file_browser.c:4270`）；`file_browser_move_path` 只在策略恰为 MERGE 时才合并（`:4362`），带一个已决策略重入会变成**整夹替换**（`:3689-3690, 3866-3887`）。只有剪贴板有 `_clipboard_paste_merge`（`:4623`） |
| E2 | 按路径的撞名预检 | 现有预检函数都读 `b->clipboard`（`:4643-4739`） |
| E3 | "替换是否可撤销"的能力位 | 档位判定要用，W4 前后取值不同 |
| E4 | 回收站占用字节 | 只有件数（`:714`） |
| E5 | 合并的逐件清单 | 合并只回计数（`:3324-3333`） |
| E6 | 列表里的符号链接 | 列表直接略过（`:1044`），窗口同样看不见 |
| E7 | 目的地剩余空间 | 引擎不查；跨文件系统的移动、进回收站都要先有空间 |
| E8 | 目录监视 | 没有任何"目录变了"的通知面；实例也不记当前目录上次读取时的修改时间（窗口巡检要用的查询需新增，§7.3） |

### 1.7 「界面动作 → 引擎调用」对照表

| 界面动作 | 在哪 | 窗口调用（`files_ui.c`） | 引擎 |
|---|---|---|---|
| 后退／前进 | 工具栏 | `:2027-2028` | `_back`:1880 / `_forward`:1897 |
| 上一级 | 工具栏、Backspace、`u`、左方向键 | `:2029, 2369, 2390, 2258-2261` | `_up`:1850 |
| 新建文件夹 | 工具栏、Ctrl+N、空白处右键 | `:2030, 2383-2386, 1308` → `new_folder`:1085 → `name_confirm`:1145 | `_name_exists`:4629、`_mkdir`:4018 |
| 重命名 | F2、右键 | `:2298-2311, 1298` → `rename_start`:1107 → `name_confirm` → `rename_apply`:1193 | `_name_exists`、`_name_is_dir`:4745、`_rename`:4080 |
| 复制（进剪贴板） | 工具栏、Ctrl+C、右键 | `:2031, 2375, 1299` → `copy_out`:746 | `_clipboard_copy`:4470 |
| 剪切 | 工具栏、Ctrl+X、右键 | `:2032, 2376, 1300` → `copy_out` | `_clipboard_cut`:4475 |
| 粘贴 | 工具栏、Ctrl+V、右键 | `:2033, 2377, 1301` → `paste`:758 → `paste_apply`:807 | `_paste_conflicts`、`_paste_folder_conflict`、`_paste_file_on_folder_conflicts`、`_clipboard_paste`:4615、`_clipboard_paste_merge`:4623 |
| 删除 | 工具栏、Delete | `:2034-2039, 2271-2276` | 回收站外 `trash`:878 → `_trash_selected`:5173；回收站内（或 Shift+Delete）→ `ask_delete` → `delete_forever`:909 → `_delete_selected`:5549 |
| 彻底删除 | 回收站内右键 | `:1284` → `ask_delete` → `_delete_selected` | 同上 |
| 移到回收站 | 右键 | `:1302` → `trash` | `_trash_selected` |
| 还原 | 回收站内 Enter、右键 | `:1283` → `restore`:934 → `restore_apply`:973 | `_restore_conflict`:5445、`_restore_file_on_folder`:4762、`_restore_selected`:5386 |
| 清空回收站 | 侧栏"回收站"右键、回收站空白处右键 | `:2146-2149, 1278, 1286` → `empty_trash`:923 | `_trash_count`:714、`_empty_trash`:5665 |
| 进文件夹／看文件 | Enter、双击、右键"打开"（仅文件夹）、右方向键 | `:2115-2118, 2262-2263, 2368, 1297` → `enter`:686 | `_open_entry`:1633；普通文件只在状态行显示大小与时间（`files_ui.c:702-708`） |
| 侧栏位置 | 主目录／下载／图片／设备／回收站 | `:2093-2098` → `goto_place`:989 | `_place_info`:734、`_goto_place`:1812 |
| 面包屑 | 路径条 | `:2099-2104` → `crumb`:1002 | `_level`:1659 |
| 搜索 | 搜索框、Ctrl+F | `:2345-2362, 2378-2382` | `_set_search`:1918 |
| 排序 | 列头点击、排序菜单 | `:2105-2109, 1268-1275` → `sort`:727 / `resort`:738 | `_set_sort`:1954 |
| 显示隐藏文件 | 工具栏、两个菜单 | `:2047, 1274, 1309` → `hidden`:720 | `_set_show_hidden`:1979 |
| 刷新 | 工具栏、Ctrl+R、`r`、菜单 | `:2046, 2387, 1288, 1311` → `refresh`:711 | `_refresh`:1696 |
| 选中（单击、Ctrl、Shift、拖拽框选、Ctrl+A、空格、1–9） | 列表与按键 | `:2110-2127, 2178-2202, 2370-2374, 2395-2398` | `_select_*`:2082-2215 |
| 滚动 | 滚轮 | `:2161-2176` | 不调引擎（窗口自己的 `scroll`） |
| 设为壁纸 | 壁纸选择器模式 | `:2040-2042, 1293-1295` → `choose`:669 | **不走文件引擎**：`wallpaper_pick_choose()`（画布外观） |
| 窗口最小化／关闭／拖动 | 标题栏 | `canvas_ui.c:1789-1811` | 不调引擎 |

没有的动作（窗口里本来就没有，工具也不做）：拖放移动、打开方式、改权限与属性、压缩解压、建符号链接、递归搜索。

### 1.8 OCC 工具机制

**注册。** `occ_tool_defs()` 返回工具定义数组（`tools.c:582-720`）。默认是只读的 `TOOLS[]`，**恰好 9 件**（`:256-266`：read/write/edit/glob/grep/bash/rm/mv/mkdir），其余全部按环境旗标追加进 `TOOLS_DYN[OCC_TOOL_DYN_MAX]`（`:518`，上限 40，`occ_tools.h:133`），顺序固定：基础 9 → netcfg → task/recall → model 3 → netlink_sense → read 15。全旗共 31 件，既有测试钉死了"全旗 31、第 30 号是 `audit_status`"（`user/ai-runtime/occ/tests/test_kernel_tools.c:857-872`、`test_read_tools.c:2574-2593`）。旗标组合有一个缓存键（`occ_tools_flag_key`，`:530-550`）与容量公式（`occ_tools_need`，`:554-575`），超容量回落基础 9 件。

**入参。** 每件工具是一段 JSON Schema 文本（如 `SCHEMA_MV`，`:202-211`）；执行时 `args_init` 解析、`args_str/int/bool` 取值（`:1042-1075`）。只读 15 件的约定是"参数对象一律 `additionalProperties:false`，未知字段按 `E_ARG` 拒"（`docs/architecture/ai-runtime/occ-protocol-v0.md:291-292`）。

**结果与错误。** 结果是**文本**：`occ_obuf` 8KB 上限、UTF-8 边界安全截断（`occ_tools.h:124`，`tools.c:87-112, 5983-5993`）。老工具回一句人话（如 `mv` 的"已移动 A → B"，`:1533`）；新式工具回 JSON：只读 15 件用 `aik-read/1` 信封、内部 6000B 硬上限保证不出半截 JSON（`read_tools.h:22-29, 58`），稳定 ASCII 错误码（`occ-protocol-v0.md:295-335`）。返回码只有 0 与 1（`tools.c:5997`）。

**目录快照（撤销地基）。** 只有 write/edit 写前把原文件快照到 `~/.occ/snapshots/<session>/<msg>/`（`occ_tools.h:19-21`，`tools.c:1297-1298, 1389-1390`）；rm/mv/mkdir 明确不落快照、`/undo` 不回滚（`occ_tools.h:28-34`）。

**执行链。** 单入口 `occ_tool_exec`（`tools.c:5656-6020`），门序见 §1.9，收尾固定三件：只读工具的统一 R 审计（`:5980-5981`）→ trace JSONL 一行（`:6002-6003`）→ 账本落库（`:6007-6018`）。

**举一个现成写类工具：`mv`。** 定义 `:264`；分类 `:4490-4524`（两端任一出写域即 W2）；执行 `tool_mv` `:1494-1535`（不覆盖、不跨设备）；确认卡与目录行 `:4686-4696`；审计键白名单 `K_MV`（`:4813, 4823-4824`）；能力审计脚本条目 `tools/audit_occ_capabilities.py:136-141`（rm/mv/mkdir 三行；行里"依据"列的行号已漂移，见 §7.2 第 7 条）、写面 `WRITE_MAP` 的 FS-02／FS-05 行（`:957, 961`）。`mv/mv/mkdir` 三件**不在** `tools.json` 注册表里（occ 通道只有六件，`user/ai-runtime/executor/tools.json:7638-7819`）。

**能力审计。** `tools/audit_occ_capabilities.py`（AIF-01「出厂 AI 真实视角」）自带一份 `OCC_TOOLS` 逐件事实表（`:120-240`），并用 `source_facts()` 把源码事实钉死：其中 **F08 = "occ 默认工具恰 9 件"**（`:1197-1199`）、F24/F25 = 三入口的读工具旗标与"源码里不得 setenv"（`:1237-1299`）。基线入库为 `docs/architecture/ai-runtime/occ-capability-baseline.json`（`:85-86`），`--check` 与基线不一致或源码漂移即失败。

### 1.9 权限三档与确认通道

**两档正交。** 系统档位 `tier` 由 policy 按 uid 给出（PRIVILEGED／CONFIRMED／RESTRICTED，`occ_tools.h:175-177`），是上限；用户档位 `user_tier` 是用户偏好，只能在上限内起作用（`:179-191`）。用户档位存在 `~/.occ/settings.toml` 的 `permission_mode`，取值 `readonly|auto|full`，新装缺省 `auto`，文件损坏则落到最窄的 `readonly`（`occ_settings.h:8-19, 43-46`）。

**门序**（`occ_tool_exec`）：plan 只读门（`:5697`）→ 桌面只读入口门（`:5709`）→ 用户只读档，非 R 一律拒且不问（`:5726-5737`）→ 桌面确认模式下的 W1 人工确认（`:5744-5809`）→ 自动档／完全访问档的 W1 放行审计行（`:5816-5825`）→ W2 门（`:5828-5857` → `w2_gate_decide` `:5069-5131`）。W2 的裁决序：显式开门 → 非 PRIVILEGED 一律拒 → 完全访问档自动放行 → 自动档白名单（**当前为空**，`:5044`）→ 本会话同类放行表 → 确认面板 → 无人则拒。

**确认通道是二值的。** 回调原型 `int (*confirm)(void *ud, const char *title, const char *detail)`，1 放行、0 拒绝或超时（`occ_tools.h:212-214`）。两个实现：

- 文字终端：`tui_w2_confirm`（`occ.c:1587-1637`），超时缺省 5 分钟，超时即拒。
- 桌面：确认帧模式 `OCC_DESKTOP_CONFIRM=1`（`occ.c:364-373`）。发 `C` 帧 7 段 `id tool risk ses_allow key why digest`，收 `A` 帧 `<id> <y|n|s>`（`:529-579`）；缺省等 100 秒，夹在 1–300 秒（`:448-465`），超时、EOF、坏帧、编号不符一律算拒。桌面端原样接 `chat_process.c:277-291`，回执 `:228-232`，界面上只有"允许／拒绝"两个动作（`shell.c:1594-1607`）。协议定义在 `user/shared/include/desktop/occ_chat.h:27-56`。

也就是说：**现有通道只能回答"行不行"，不能回答"合并还是替换"。**

**关于 CON-02 的 confirm store 与 ask_\*。** `tests/ai-runtime/suite/test_confirm_store.c` 测的是 `ai_lease_gate()` 那条按 uid 隔离的"待确认→批准→nonce 单次消费"通道（`:28-30, 96-113`），实现在 `user/ai-runtime/policy/ai_lease.c`；`test_ask_*` 测的是 `/ask` 命令（用户问 AI）的上下文与修复逻辑（`tests/ai-runtime/suite/Makefile:55-100`）。两者都是已退役的 aikernel-shell 执行器那条路，不是 occ 工具面的确认通道。occ 运行时里没有"AI 向用户提问"的工具。

**两处文档漂移（登记）。** `occ_chat.h:45-46` 注释写 `tier in ask|auto|full`，实际发的是 `readonly|auto|full`（`occ.c:6295-6300`）；`audit_occ_capabilities.py:58-64` 的用法示例还写着旧路径 `user/ai-runtime/executor/…`。

### 1.10 审计与账本

- 审计行格式：`%ts uid=%u user=%s mode=%s tool=%s args=%s result=%s lease=%s danger=%s confirm=%s`（`user/shared/audit/audit_line.c:56-87`），字段上限 tool 128、args 256、result 32、lease 80、danger 16、confirm 32（`audit_line.h:47-54`）。先投 `aik-auditd`（正式账本 `/var/log/aikernel/audit.log` 由 root 独占），不可达则回退写用户自己的 `~/.aikernel/audit.log`（`user/ai-runtime/policy/ai_user_policy.c:590-592` 投递、`:593-615` 回退）。
- occ 工具面的三类审计行：W2 裁决每个出口一行（`tools.c:4925-4940`）；自动档／完全访问档的 W1 放行一行 `result=ALLOW confirm=auto|full`（`:5816-5825`）——注意它写在**执行之前**，不记结果；只读工具一行 `result=OK|ERROR danger=R confirm=read-tool`，路径只落 `sha256:<hex>` 与长度（`:5611-5628`，规则见 `occ-protocol-v0.md:337-346`）。
- `args` 摘要按工具取白名单键（`w2_audit_keys`，`:4808-4830`），只认字符串、布尔、整数——**数组会被当成整数 0**（`:4893-4896`）。
- 账本：每次调用落一条 `occ_toolcall` 行（含 `args_json` 与 `result_json` 全文）加一条 `role='tool'` 消息（`occ_session.h:283-298`），另有 `~/.occ/trace/<session>.jsonl` 一行 `tool_exec`（`trace.c:4-16`）。

### 1.11 门禁与文档

| 门 | 是什么 | 对本设计的约束 |
|---|---|---|
| `make check`（`Makefile:159-164`） | 树宪章 `tools/check_tree.sh` + `python3 tools/audit_occ_capabilities.py --check` | 新工具要进审计脚本的 `OCC_TOOLS` 与 `WRITE_MAP` 并重生成基线；F08（默认 9 件）不得破 |
| `make test`（`Makefile:139-155`） | `tests/ai-runtime/suite/run_all.sh` + 记忆门 + 同一个能力审计 | `run_all.sh:153` 也跑能力审计 |
| `tests/catalog.tsv` | 测试位置清单（域、路径、件数、类型），`make -C tests inventory` 只是把它打印出来（`tests/Makefile:12-13`） | **没有找到机械校验件数的门**：`tracked_items` 只出现在这一个文件里。新增测试后应手工同步计数（occ 测试在第 5 行，现为 50） |
| `make -C tests catalog`（`tests/Makefile:58-63`） | 模型目录的对拍：occ 的 `test_catalog` 与桌面的 `test_chat_catalog` 对着 `models.dev.snapshot.json` 逐字节一致 | 与文件工具无关，是一道独立的门 |
| p-smoke（`user/ai-runtime/occ/Makefile` 的 `p-smoke`，`tests/run_p_smoke.sh`） | `occ -p` 冒烟，守"请求字节零变化" | 新工具不置旗时必须零字节差异 |
| 树宪章（`docs/architecture/engineering/tree-charter.md`） | 「每个真值只在一处」（`:39-54`）；改树后要连同 §3 的实测数字一起更新（`:7`） | 引擎只能有一份；搬家要改 `MANIFEST.sha256` |
| 组件契约（`docs/architecture/desktop/component-contract.md:47`） | 「`aik-core` 无桌面反向依赖；`aik-desktop → aik-core`」 | **决定性约束**：occ 不能反过来链接桌面目录下的引擎 |
| 目录职责（`tree-charter.md:111-121`） | `user/shared/` = 公共头文件与共用存储；`user/ai-runtime/` = OCC；`user/desktop/` = 桌面 | 跨域共用的代码放 `user/shared/` |
| 协议文档 | `occ-protocol-v0.md` §8（只读工具契约、确认帧、子代理）；`capability-matrix.md:5, 23-37`（现行口径注记） | 需要新增一节文件工具契约 |

### 1.12 AI 一侧现有的文件能力

| 工具 | 风险 | 能做 | 做不到 | 依据 |
|---|---|---|---|---|
| read | R | 任意可读文件、行窗 | 二进制拒读、单文件 4MB | `tools.c:1154-1219` |
| glob | R | 递归模式匹配 | 只有路径名，无类型／大小／时间；≤200 项、深 24 | `:1563-1565` |
| grep | R | 字节子串搜索 | ≤100 行 | |
| write／edit | W1（出域 W2） | 整文件写、精确替换，写前快照可撤销 | — | `:1273-1449` |
| rm | W1/W2 | 普通文件、空目录 | 不递归、不进回收站、不可撤销 | `:1453-1492` |
| mv | W1/W2 | 改名与移动 | 不覆盖、不跨设备 | `:1494-1535` |
| mkdir | W1/W2 | 逐级建目录 | — | `:1537-1559` |
| bash | 沙箱 | 沙箱内命令 | **家目录树不进沙箱视图**：工作目录命中 `/home`、`/root`、`/etc` 等即回退 | `sandbox.c:274-288` |

写域（这五件宿主工具共用）：工作目录子树 ∪ `/tmp` ∪ `/var/ai` ∪ `$HOME`，`~/.occ` 一律拒（`occ_write_target_ok`，`tools.c:827-851`）。

读面没有域：`read`／`grep`／`glob` 只拒 aistreamd 的状态目录（`read_whole`，`tools.c:889-892`），对 `~/.aikernel` 与密钥文件没有拒绝面（`tools.c:1154-1219`、`:1821-1860`、`:1638` 起）；基线里已有记载（`tools/audit_occ_capabilities.py:2970-2972`）。那份密钥清单 `rd_path_denied` 只接在 15 件里的 `file_hash` 上（`read_tools.c:1098-1154`，调用点 `:5399`、`:5420`）。

所以准确的说法是：**AI 有一双简陋的宿主手（没有回收站、没有同名策略、不会合并），但没有窗口那双手**；而 shell 那条路连家目录都看不见。

---

## 2. 方案

### 2.1 工具面（3 件，`OCC_FILE_TOOLS=1` 才注册）

**`files_list`（R）— 眼睛。** 与窗口同一个列表函数，看到的就是窗口看到的。

| 入参 | 说明 |
|---|---|
| `path` 或 `place` | 目录（绝对或相对工作目录；`~` 开头展开到主目录）；或侧栏位置 `home\|downloads\|pictures\|devices\|trash`。都不给 = 工作目录 |
| `search` | 名字子串过滤（同搜索框） |
| `suffixes` | 逗号分隔后缀过滤，如 `.jpg,.png`（同壁纸选择器） |
| `hidden` | 是否显示隐藏项，缺省 false |
| `sort` / `desc` / `dirs_first` | `name\|size\|mtime`，缺省名称、升序、文件夹优先 |
| `offset` / `limit` | 分页，`limit` 1..200 缺省 100 |

出参沿用 `aik-read/1` 信封，`data`：

```json
{"path":"<HOME>/下载","place":"downloads","parent":"<HOME>",
 "entries":[{"name":"a.jpg","kind":"file","size":123,"mtime":"2026-12-10T12:00:00+08:00",
             "hidden":false,"protected":false,"writable":true}],
 "trash":{"count":0}}
```

回收站的条目另带 `original_path` 与 `deleted_at`；记录损坏时 `original_path` 为 null 并标 `record:"broken"`。`protected` / `writable` 由写面守卫算出，让模型事先知道哪些动不了。`meta` 增加 `total` 与 `next_offset`。

注意一条：`place=trash` 不能用 `_goto_place`（它会顺手建回收站目录，`file_browser.c:1826`），要用 `_trash_dir` + `_navigate`——R 工具不许有副作用，回收站不存在就如实报空。

**`files_organize`（W1）— 做得回的手。**

| 入参 | 说明 |
|---|---|
| `action` | `mkdir\|rename\|copy\|move\|trash\|restore` |
| `src` | 字符串或字符串数组（copy／move／trash 的源），上限 200 项 |
| `dst_dir` | copy／move 的目标目录，**必须已存在**（与窗口一致：粘贴的落点是"当前所在的文件夹"，不会自动建） |
| `path` | rename 的对象；mkdir 的目录（可多级，缺的逐级建） |
| `new_name` | rename 的新名字 |
| `items` | restore 的回收站条目名（取自 `files_list place=trash`） |
| `conflict` | 缺省 `ask`；`replace\|skip\|rename\|merge`（`merge` 用于 move 与 copy：复制版的合并随复制问句返工进引擎，已入库，提交 `7090f18`） |
| `file_conflict` | `replace\|skip\|rename`，合并途中同名文件的答案（对应窗口的第二次提问） |

**`files_destroy`（W2）— 做不回的手。** `action` = `delete`（`path`，字符串或数组）或 `empty_trash`（可选 `if_count`：件数与模型上次看到的不符就拒，防止用户刚扔进去的东西被顺手清掉）。不展开通配、不隐式递归，只动明确给出的路径。

**新信封 `aik-files/1`**（写类两件）：

```json
{"schema":"aik-files/1","ok":true,"tool":"files_organize","action":"move","status":"ok",
 "data":{"moved":3,"skipped":0,"failed":0,
         "items":[{"src":"<HOME>/下载/a.jpg","dst":"<HOME>/图片/2026/a.jpg","status":"moved"}],
         "replaced":[]},
 "meta":{"count":3,"bytes":0,"dur_ms":0}}
```

`status` ∈ `ok | partial | nothing | needs_decision`。`replaced` 在 W4 落地后带 `{path, trash_name}`；落地前为空数组并如实说明旧项目已被永久删除。失败时 `ok:false` 且带 `error{code, errno, path, message}`，但 `data` 里的计数照给——做了一半也要说清楚做到哪。

**语言中立。** 给模型的是代码与计数：稳定 ASCII 错误码（沿用 `E_ARG / E_NOT_FOUND / E_PERM / E_TOO_LARGE / E_INTERNAL`，新增 `E_NOT_DIR / E_PROTECTED / E_IN_TRASH / E_NOSPC / E_CHANGED / E_IO`）、errno、规范绝对路径。引擎的本地化句子只作为 `question.reason` 与 `error.message` 带上，供转述给用户，不作为判据。

### 2.2 覆盖矩阵（窗口每一项 → 工具）

| 窗口动作 | AI 对应 | 说明 |
|---|---|---|
| 进文件夹、看文件信息 | `files_list path=…` | 条目自带大小、修改时间，即状态行那句话 |
| 上一级 | `files_list path=<parent>` | 结果里带 `parent` |
| 后退／前进 | 无状态等价 | 只改窗口看哪里，不动文件；每次调用现读 |
| 侧栏五个位置 | `files_list place=…` | 含回收站及其原路径、删除时间 |
| 面包屑 | `files_list path=…` | 同上 |
| 搜索当前文件夹 | `files_list search=…` | |
| 排序三种／升降／文件夹优先 | `files_list sort=, desc=, dirs_first=` | |
| 显示隐藏文件 | `files_list hidden=true` | |
| 刷新 | 无需 | 每次调用都是现读 |
| 选中（各种） | 无需 | 各工具直接收路径数组 |
| 新建文件夹 | `files_organize action=mkdir` | 撞名时：缺省报 `E_ARG` 并给出可选答案（同窗口的"换一个名字"）；`conflict=rename` 得"名字 (2)"，`skip` 表示已有即成功 |
| 重命名 | `files_organize action=rename` | 撞名按 §2.4 |
| 复制→粘贴 | `files_organize action=copy` | 同名策略按 §2.4 |
| 剪切→粘贴 | `files_organize action=move` | 含"合并" |
| 移到回收站 | `files_organize action=trash` | |
| 还原 | `files_organize action=restore` | 撞名按 §2.4 |
| 彻底删除 | `files_destroy action=delete` | |
| 清空回收站 | `files_destroy action=empty_trash` | |
| 设为壁纸 | **本轮不做** | 不属于文件引擎，是画布外观；要另立桌面设置工具（见拍板 10） |
| 窗口最小化／关闭／拖动 | 不在本轮 | 属画布窗口管理 |
| 弹出可移动介质（removable-media 设计将加） | 那份设计落地时同步加 | 现在窗口里也还没有 |

### 2.3 同一引擎怎么进 OCC

| 做法 | 做法 | 取舍 |
|---|---|---|
| **A（推荐）搬到 `user/shared/`** | `git mv` 引擎到 `user/shared/files/file_browser.c`、头到 `user/shared/include/files/file_browser.h`；去掉两处桌面依赖；桌面与 occ 两个 Makefile 都从 shared 链 | 依赖方向干净（桌面→shared，occ→shared），符合组件契约"核心无桌面反向依赖"与"每个真值只在一处"；代价是一次搬家提交及其连带的门禁同步 |
| B 原地不动，occ 相对路径链接桌面的三件 | occ 的 Makefile 编 `user/desktop/native/file_browser.c` + `canvas_layout.c` + `desktop_lang.c` | 零搬家；但让核心依赖桌面目录，违反组件契约，且把 68KB 的桌面语言表链进 occ。只当权宜 |
| C 复制一份 | — | 两份引擎，违背理念与树宪章。否决 |
| D 进程间调用桌面 | occ 请桌面进程代做 | 引擎实例绝对同一、窗口刷新零成本；但桌面不在时（控制台、SSH、API）就没有手，且要新定一套 IPC。本轮否决，登记为"桌面在场时的直连优化" |

**A 的具体改法（引擎本身只动三处）。**

1. 文案：把 `#include "desktop_lang.h"` 换成一个 7 行的选择头——桌面构建包含 `desktop_lang.h`，occ 构建（`-DAIK_FILES_HOST_OCC`）包含 `occ_core/occ_lang.h`。两边都提供同名宏 `L_()`（`desktop_lang.h:34`、`occ_lang.h:30`），引擎里 127 处调用点一个字不用改，`git mv` 后 blame 不断。occ 里这些句子查不到英文时回落中文，对工具无影响（工具不拿它当判据）。
2. 文本校验：`canvas_text_valid()` 那 12 行挪进引擎成为 `file_browser_text_valid()`；`canvas_layout.c` 的原函数改成一行转调。
3. 测试钩子头：`#include "../../../tests/desktop/native/file_browser_test.h"`（`file_browser.c:14`）的相对路径随位置改。

**连带的同步项**（都在 S0 一步里做完）：桌面 `Makefile`（`CANVAS` 列表 `:16`、三条测试链接行 `:251-261, 349-353`）；occ `Makefile` 增一个复用对象（照 `:290-293` 的 `audit_line.o` 写法）并在 occ 的 `-Werror` 旗标下零警告通过；`files_ui.h:5` 的包含路径；i18n 检查器 `build/i18n/i18n_check_desktop.py`（它只扫 `user/desktop/native/` 根下的源文件 `:14`，并有针对 `file_browser.c` 的豁免清单 `:141-146`；不扩扫描路径的话，C2"表键须在源码里"会把引擎的键报成死键）；`MANIFEST.sha256` 重算；树宪章 §3 的实测数字。

### 2.4 冲突与确认

**表达方式：策略参数 + 停下待问。** `conflict` 缺省 `ask`。工具先做与窗口 `paste()` / `restore()` / `name_confirm()` 同样的预检；有撞名就**不动任何东西**，返回 `needs_decision` 与一个结构化的问题：

```json
{"schema":"aik-files/1","ok":true,"tool":"files_organize","action":"move","status":"needs_decision",
 "question":{"kind":"folder_on_folder","name":"照片",
             "src":"<HOME>/下载/照片","dst":"<HOME>/图片/2026/照片",
             "src_is_dir":true,"dst_is_dir":true,
             "options":["merge","replace","cancel"],"default":"merge"},
 "data":{"moved":0,"skipped":0,"failed":0,"pending":["<HOME>/下载/照片","<HOME>/下载/b.jpg"]},
 "meta":{"count":0}}
```

问题种类与窗口对话框一一对应（默认值也一致，取自 `files_ui.c:602-611`）：

| 情形 | 窗口对话框 | `kind` | `options` | `default` |
|---|---|---|---|---|
| move：目录遇同名目录 | 合并（`files_ui.c:786-791`） | `folder_on_folder` | merge, replace, cancel | merge |
| copy：目录遇同名目录 | 合并（与 move 同一句；复制问句返工后 `files_ui.c` 的 `paste` 先数同名文件夹对，有对就开这一句） | `folder_on_folder` | merge, replace, cancel | merge |
| 文件遇同名文件；目录遇同名文件 | 四键粘贴／重命名／还原 | `file_on_file` / `folder_on_file` | replace, skip, rename, cancel | rename |
| 文件遇同名文件夹 | 无"替换"（`:552-558`） | `file_on_folder` | skip, rename, cancel | skip |
| 合并途中撞上同名文件 | 追问（`:820-843`） | `merge_file`（或 `merge_file_on_folder`） | 同上两行 | 同上两行 |

**续跑。** 模型把问题转述给用户，拿到答复后再调一次：顶层答案放进 `conflict`，合并途中的答案放进 `file_conflict`，`src` 用返回的 `pending`。一个 `file_conflict` 作用于本次调用余下的全部同名文件（与 S5 一致）。"取消" = 不再调用；已移入的不回退（与 S7、S10 一致）。续跑时引擎重新判定当下的情形，不缓存任何状态——所以工具是无状态的，跨轮次（桌面每轮一个新进程）也成立。

**为什么不是让工具内部弹窗。** 现有确认通道只有 y／n／s，装不下 3–4 选 1（§1.9）；硬拆成连续两个是非题会丢掉"自动重命名"和"取消"。所以本轮的"问"就是上面这个 `needs_decision` 结果，由对话本身承担：AI 在回复里问，用户下一条消息答。这不需要改协议，文字终端、桌面、`-p` 都能用。

**什么情况仍走现有的确认卡。** 有损且不可撤销的策略照旧由风险分级挡在前面：W4 落地前 `conflict=replace` 是 W2；`files_destroy` 恒 W2。它们经过现有的 W2 门（自动档同类问一次、完全访问档自动放行、普通席位用户直接拒），确认卡上的 `why` 写明动作与目标。

**保证"逐条一致"靠代码而不是靠对照表。** 预检逻辑现在在 `files_ui.c` 里，工具不能再抄一份。建议把"给定一对源与目标，该问哪个问题、给哪几个答案"抽成引擎里的一个纯查询（需新增，E2 的延伸），窗口的 `paste()` 与工具调同一个函数；W5 改复制语义时只改这一处，窗口与工具同时跟上。配一个同景对拍测试（§4）守住它。

### 2.5 档位规则

原则：可撤销的低门槛（W1），不可撤销的高门槛（W2）。两档正交，先看系统档位再看用户档位。

| 操作 | 风险 | 只读档 | 自动档 | 完全访问档 | 桌面确认模式 |
|---|---|---|---|---|---|
| `files_list` | R | 可用 | 可用 | 可用 | 免确认，落 R 审计 |
| mkdir；不撞名的 rename／copy／move；合并；跳过；自动重命名；trash；restore | W1 | 拒，不问 | 放行，落 `ALLOW/auto` | 放行，落 `ALLOW/full` | 每次弹确认卡，`s` 本会话同类放行 |
| 同上，路径出写域 | W2 | 拒 | 同类问一次 | 自动放行 | 仅特权用户进面板 |
| `conflict=replace`（W4 前，旧项目永久删除） | W2 | 拒 | 同类问一次 | 自动放行 | 仅特权用户进面板 |
| `conflict=replace`（W4 后，旧项目进回收站） | W1 | 拒 | 放行 | 放行 | 确认卡 |
| `files_destroy` 两动作 | W2 | 拒 | 同类问一次 | 自动放行，`confirm=full` | 仅特权用户进面板 |

- "仅特权用户进面板"是现状：非 PRIVILEGED 档的 W2 一律 `tier-deny`，用户选了完全访问也抬不动（`tools.c:5084-5089`，`occ_tools.h:180-182`）。也就是说普通席位用户的 AI 用不了 `files_destroy`，要用得先 `/su`。
- plan 模式、桌面的只读入口：只有 `files_list` 放行（有效风险非 R 即拒），自动成立，不用另写。
- `replace` 的档位随 W4 自动切换：由引擎提供一个能力位（需新增，E3），工具的风险函数读它，不靠人记得改。
- 桌面确认模式下，"把下载里的照片归到 图片/2026"会是：`files_list`（免确认）→ `mkdir`（一张卡）→ `move`（一张卡）。按工具名归一的理由键（现状缺省）意味着用户点一次 `s`，本会话的 `files_organize` 不再问。

### 2.6 审计（每个写调用一行）

| 时机 | `tool` | `args`（≤240B） | `result` | `danger` | `confirm` |
|---|---|---|---|---|---|
| 过门时（现有，不改） | `files_organize` / `files_destroy` | `action=move; src=<首项>; dst_dir=…; conflict=merge` | `ALLOW` / `CONFIRM=yes` / `CONFIRM=no` / `DENY` | `-` | `auto` / `full` / `session` / `desktop` / `tui` |
| 执行后（**新增**，恰一行，含失败与待问） | 同上 | `op=move; n=3; ok=3; skip=0; fail=0; replaced=0; policy=merge/replace; src0=<首项>; dst=<目标>; err=-` | `OK` / `PARTIAL` / `ERROR` / `ASK` / `NOTHING` | `W1` / `W2` | `engine` |

`ASK` 行记下"停在了一个没人决定的问题前"，其后的续跑行带着实际采用的 `policy`——两行连起来就是"问过、答了什么"。逐件的完整路径与结果在账本里：`occ_toolcall` 行存了 `args_json` 与 `result_json` 全文，trace 另有一行。审计写入失败不改结果（与现有各处同哲学）。

要补的两处小件：审计摘要的键白名单加上文件工具的键；`w2_audit_digest` 支持数组（记首项加件数）。`files_list` 走现有的统一 R 审计，路径只落哈希与长度。

### 2.7 桌面联动：AI 改完，窗口多久能看到

**现状：不够。** 2 秒定时器（`shell.c:2078-2093`，间隔在 `:2080`）只调采样与重绘（`:2038-2076`）；重绘一路到 `files_ui_draw`（`canvas_ui.c:2434-2437` → `files_ui.c:1936-1951`）画的都是引擎内存里的旧列表。引擎之外，`file_browser_refresh` 只有两个调用点，都是用户动作（`files_ui.c:713` 的刷新、`:2432` 的打开选择器）。侧栏的位置与回收站件数倒是每帧重查（`:1618, 1621`），所以"回收站 N 项"会在 2 秒内变，中间的列表不会。

**做法（按评审意见 2 修订：先看目录有没有变，变了才重读）。** 引擎新增一个只读查询 `file_browser_changed()`：对持有的当前目录 fd 做一次 `fstat`，与上一次读目录前记下的修改时间比对。2 秒采样里对每个打开着的文件窗口（`ui->file_windows` 链与选图器，`canvas_ui.c:41-99`）只调这个查询；它说变了，才调 `file_browser_refresh()` + `files_ui_settle()`。没变的窗口每拍只有一个系统调用，可移动介质上上万个条目也不会被盲读。要动的位置、引擎现在暴露了什么与缺什么见 §7.3。周期巡检是兜底，它同时覆盖从终端、API 或别的程序改文件的情形。窗口一侧加一个入口 `files_ui_poll()`：右键菜单或对话框开着、或改名框正拿着键盘时不重读（问题还开着就别换画面），其余时候才比对并重读，重读后清掉双击追踪的那一行（`last_row`，`files_ui.h:70`，双击判定在 `files_ui.c:2115-2118`）。选中项由引擎按名字保留（`file_browser.c:1178-1189`、`:1200-1209`），操作对象取自选中项的名字（`targets`／`target_name`，`files_ui.c:339-363`），所以后台重读不会让一次操作落到别的条目上（后半句对"移到回收站／彻底删除／还原"三个动作是按函数名与调用关系推断，没有逐行核）。可选：桌面聊天本来就收工具起止帧 D／G（`user/ai-runtime/occ/occ_events.h:84-134`，`chat_process.c` 在 `OCC_DESKTOP_EVENTS=1` 时打开），工具结束帧到了就强制重读一次（这一路不比对修改时间）——窗口 2 秒内变成即时。

**已知边界**：(a) 目录的修改时间只在条目增减、改名时变；目录里某个文件被就地改写（AI 的 write／edit、下载中的文件）时，它的大小与时间两列不会自己更新。可选的"工具结束帧强制重读"能补上 AI 自己的改动，补不上外部程序的就地改写。要补，可以加一条低频兜底（例如每 15 拍盲读一次）：增删改名的反映仍是 2 秒内，就地改写最迟 30 秒，代价是每个窗口 30 秒一次 readdir。加不加请验收负责人定（§7.3）。(b) 修改时间粒度粗的文件系统（U 盘上的 FAT／exFAT 是【未核】的一般知识）可能漏掉与上一次读取落在同一粒度窗里的增删，直到下一次变化；真遇到再升级成 inotify（事件由内核排队，不依赖时间戳）。(c) 窗口正显示的目录被整体替换（换了 inode）时，持有的 fd 看到的仍是旧目录，要按路径重开才能纠正——今天手动刷新也一样。(d) 窗口正显示的目录被删了：巡检走与手动刷新同一条路，状态行报一次"刷新目录失败"并保留最后一屏；读之前就记戳、不论成败，所以失败不会每拍重演。

**回收站**：窗口显示回收站时列的就是 `Trash/files` 这一个目录（`file_browser.c:1830`），同一个查询就覆盖了；侧栏的件数本来每次绘制都现数一遍（`files_ui.c:1618` → `file_browser_trash_count`，`file_browser.c:714-732`，一次 opendir 加 readdir），不需要再加。要省的是另一头：件数可以改用同一个查询缓存，目录没变就不重数——这是独立的优化，不在本轮必做项里。

### 2.8 与 W4、W5 的相容性

| 改动 | 落在引擎哪里 | 对工具的影响 | 结论 |
|---|---|---|---|
| W4 替换时旧项目送回收站 | 各条替换路径：同盘换位后的删除、跨盘的旧目录删除、整文件覆盖的改名、重命名的换位、还原的换位 | `file_op_result` 多带"被换掉的是谁、进了回收站叫什么"；工具的 `data.replaced[]` 由此填；风险由 W2 降 W1 | 相容，纯增量。工具只读 `replaced`，W4 前为空 |
| W5 复制遇同名文件夹也问合并／替换／取消，合并时逐个追问 | 复制的预检与合并行走查；会多出一个"复制版的合并续跑"入口（对应剪贴板的 `_clipboard_paste_merge`） | 工具的 `conflict` / `file_conflict` 本来就按这套答案设计；W5 前复制的目录遇目录按窗口当时的问题给四键，W5 后自动变成合并／替换／取消 | 相容。复制的冲突段建议直接在 W5 之上实现 |

两条都改引擎，r2 的模糊与对抗台架必须重跑（§4）。施工顺序：W4、W5 先进引擎，工具的"替换"与"复制冲突"两段跟在后面。

### 2.9 入口、子代理、文档

- 置位 `OCC_FILE_TOOLS=1`：原生桌面聊天（`chat_process.c:92-95` 旁加一行）、Web 桌面（`user/desktop/web-demo/dtchat.c:1616` 的环境表）、控制台四条执行行与 `ai` 包装脚本（`user/console/session/aik-console:639-674`、`factory/usr/local/bin/ai:21`，与现有读工具旗标同处）。API 入口本轮不置。能力审计脚本加一条与 F24 同款的事实钉。
- 子代理（`OCC_CHILD_MODE=1`）：最小工具表只加 `files_list`，两件写工具不给（`occ_child_tool_allowed`，`tools.c:374-386`，表外即"未知工具"）。
- 旧的 rm／mv／mkdir：原样保留。它们在默认 9 件里（F08 钉死、差分红线），动不得。两套的分工写进工具说明与能力文档：用户文件的管理走 `files_*`（有回收站与同名策略），代码工作区里的简单移动仍可用 `mv`。
- 文档：`occ-protocol-v0.md` 加一节文件工具契约；`capability-matrix.md` 现行口径注记加 3 件；`occ-capability-baseline.{json,md}` 重生成；`component-contract.md` 记一句"共享文件引擎归核心"；`tests/catalog.tsv` 的 occ 测试计数 50 → 51。

---

## 3. 安全面

| 风险 | 现状（读到） | 缓解 |
|---|---|---|
| **路径范围** | 窗口能去文件系统的任何地方：`--files-root` 只是起始目录（`canvas_ui.c:2518`、`shell.c:2667-2687`），不是权限边界；引擎的 `_path` 系列接受任意绝对路径 | 写类沿用 occ 现有写域（工作目录 ∪ `/tmp` ∪ `/var/ai` ∪ `$HOME`，出域 W2），对 `src`、`dst_dir`、还原记录里的落点逐个判。不另设"仅主目录"（见拍板 7） |
| **符号链接** | 列表不显示符号链接（`file_browser.c:1044`）；各操作都作用在链接本身：复制用 `readlink`+`symlink`（`:3054-3151`），删除用 `lstat`+`unlink`（`:2450-2465`），源文件打开带 `O_NOFOLLOW`（`:2963`），遍历目录逐级 `O_NOFOLLOW`（`:1336-1362`） | 守卫判的是 `realpath` 之后的规范路径（`occ_resolve_path` 已这么做，`tools.c:1091-1139`）；链接指向域外时判为出域。r2 模糊在这块查出过"跳过答案下目标符号链接被换"的缺陷（证据包 r2@722c8aa85560 内 SEEDS.txt，工作区证据目录 `work/gui-refresh/accept/`，不进 git），落地前要在 HEAD 上重跑 |
| **TOCTOU** | 引擎先 `realpath` 父目录、再按完整路径 `rename/unlink`，检查与使用之间有窗口；进目录时有 inode 复核（`:1551-1560`） | 守卫与引擎同线程背靠背、都判规范路径；操作后复核落点仍在域内并写进结果行。根治要把破坏性操作改成基于目录 fd 的 `openat2`（需新增，不在本轮） |
| **敏感路径** | 现有宿主工具对 `~/.aikernel` **没有**防护：五件写类工具里没有任何一层拦它（逐层核对见 §7.1），`rm /home/<用户>/.aikernel/audit.log` 落在 `$HOME` 写域内，判 W1、直达 `unlink`。工具不展开 `~`，须给绝对路径才命中（`tools.c:1098-1104`）。唯一的硬拒是 `~/.occ`（`tools.c:806-832`）。只读工具 `file_hash` 另有一份拒绝面（`read_tools.c:1098-1154`）：`/proc`、`/sys`、`/dev`、`/etc/shadow`、`model.toml`、`provider.toml`、`authorized_keys`、`id_rsa`、`id_ed25519`、`*_key`、SSH 主机密钥、`~/.occ`；默认 9 件里的 `read`／`grep`／`glob` 对这些路径没有拒绝面（§1.12） | 现存缺口由工单 sec1 先补：宿主五件对 `~/.aikernel/` 硬拒，判定复用 policy 层现成的 `ai_lease_path_protected`（§7.2）。文件工具的写类动作用同一份判定，任何档位都不豁免：`~/.occ/**`（既有红线）、`~/.aikernel/**`、`file_hash` 那份密钥清单、审计账本。`files_list` 照列（与 glob 一致，只出名字与元数据），但标 `protected:true`。读面的缺口（`read` 读得到密钥配置）不在本设计范围，建议另立工单 |
| **AI 动自己的权限与审计文件** | `permission_mode` 在 `~/.occ/settings.toml`；本地审计回退在 `~/.aikernel/audit.log`；桌面席位令牌在 `~/.aikernel/desktop/`（`occ-protocol-v0.md:425`） | 靠受保护名单硬拒。另一条间接路径也要堵：**受保护目录的任何祖先不得整体删除、移动、替换、清空**（否则 `delete ~` 一把全带走）。还原的落点取自磁盘上的回收站记录，同样过名单与写域 |
| **用"替换"覆盖重要文件** | W4 前是永久删除 | W4 前判 W2（走确认门，普通席位用户直接拒）；W4 后旧项目进回收站，可还原 |
| **回收站溢出** | 引擎无配额、无过期、无自动清理；跨文件系统的删除与移动都是**先拷进家目录所在的盘**（`file_browser.c:3374-3384`、回收站同理），要占那边的空间；W4 落地后进回收站的东西更多 | `files_list place=trash` 回件数与占用字节（需新增，E4）；跨盘的大户操作前查目的地剩余空间，不够就拒（需新增，E7，`statvfs` 即可）；AI 永不自动清空回收站；`empty_trash` 带 `if_count` |
| **批量误伤** | — | `src` 上限 200 项且不展开通配；`needs_decision` 时顶层撞名零副作用；逐件结果回给模型 |
| **提示注入**（文件名里藏指令） | — | 模型拿到的是结构化字段；有损策略仍要过 W2 门，不因"用户在聊天里说过"而免确认（W4 前的替换、两件销毁动作） |
| **远程 API** | API 以 root 跑 `occ -p`，无人可确认，W1 直接放行 | API 入口本轮不置旗 |

---

## 4. 测试与验收

### 4.1 单测

| 层 | 测试 | 判据 |
|---|---|---|
| 引擎 | 扩 `tests/desktop/native/test_file_ops.c` | E1 的续跑入口与剪贴板路径同景同结果；E2 的预检对每种撞类给对问题与答案集 |
| 工具 | 新增 `user/ai-runtime/occ/tests/test_file_tools.c`，进 occ 的 `test` 目标 | 见下 |
| 同景对拍 | 把窗口与工具链进同一个测试二进制（`test_files_ui.c` 已能把窗口从头驱动） | 同一棵目录树：窗口剪切→导航→Ctrl+V 弹出哪种对话框、有没有"替换"键；工具 `conflict=ask` 返回的 `kind` 与 `options`。两者逐项相等 |
| 窗口刷新 | 扩 `tests/desktop/native/test_file_ops.c`、`test_files_ui.c`／`test_canvas.py` | 引擎：没变返回"没变"，增删条目后返回"变了"。窗口：窗口开着时外部建一个文件，下一拍列表里出现；目录没变时巡检不重读（引擎的列表指针前后不变） |

工具单测的矩阵：

- **两档维度全组合。** 系统档位（特权／受限）× 用户档位（只读／自动／完全访问）× 确认面（无／桩＝是／桩＝否）× 工具与动作 → 是否执行、审计行逐字段。桩与审计截获照 `test_w2gate.c:40-60, 164-200` 的现成写法。
- **冲突全组合。** 源类型（文件／目录／符号链接）× 目标类型（无／文件／目录／指向目录的链接）× 策略（ask／merge／replace／skip／rename）× `file_conflict` × 动作（copy／move／rename／restore）× 同盘与跨盘。断言的不变量沿用 r2：干净收尾后无临时名；诱饵目录原样；目标侧原有的目录之后仍是目录；只答"跳过"时目标一字不动；任何答案下东西不会变多。
- **安全面逐条。** 出域判 W2；指向域外的链接；受保护路径与它们的祖先；还原记录指向域外；`place=trash` 不建目录；`if_count` 不符即拒；`~/.occ` 任何档位都拒。
- **旗门。** 不置旗时三件名字都是"未知工具"、`occ_tool_defs` 件数不变；置旗后追加在尾部，第 30 号仍是 `audit_status`；子代理模式只认 `files_list`。

### 4.2 模糊

可复用证据包 r2@722c8aa85560 的整套做法：`adv_fuzz2.c` 是带种子的随机差分模糊（三个种子基 × 8000 景），按窗口同一条问题流驱动粘贴，检查项见其头注 `:9-15`，可选全跨盘（目的地放 `/dev/shm`）、只答不含"替换"的严格模式、单种子复现；上一轮两个战役都是 0 违例（`logs2/campaign.log`、`logs3/campaign3.log`）。

- 驱动面从"直接调引擎"换成"经 `occ_tool_exec` 调工具"，问题流不变，不变量不变，再加两条：任何 `needs_decision` 之后文件系统与调用前逐字节相同（顶层撞名零副作用）；没有任何落点跑出允许的根。
- **两点如实说明**：那批台架跑的是 `73a99a7` 之上的 acc3 快照，之后的 `47322d9`（合并／替换／取消）与 `e650f3c`（文案包 `L_`）又改了引擎，HEAD 上是否重跑过**没有证据**；台架在树外，仓库里没有模糊目标。
- 建议把它收成树内一份有界定种子的常驻测试（固定种子、限定景数、几十秒内跑完），引擎每次改动与 W4／W5 落地时都跑；大战役仍在树外按需跑。

### 4.3 门禁与文档

`make check`、`make test`、`make -C tests console`、`make -C tests desktop` 全过；`audit_occ_capabilities.py --check` 在重生成基线后通过且 F08 仍成立；p-smoke 在不置旗时请求字节零差异；`catalog.tsv` 同步；`MANIFEST.sha256` 重算；i18n 两个检查（`tests/Makefile:68-70`）在搬家后通过；协议文档与能力文档更新。

### 4.4 真机验收场景

1. **整理照片。** 用户对桌面 AI 说"把下载里的照片归到 图片/2026"。AI：`files_list` 看下载与图片 → `files_organize mkdir` → `files_organize move`（源是数组）。确认卡按档位出现；打开着的文件窗口 2 秒内显示新目录与新文件；`occ` 的账本里有两次调用的完整参数与结果；审计里有门的一行与结果的一行。
2. **同名冲突走问。** 先在 图片/2026 放一个同名的 `a.jpg` 再说一遍。AI 的 `move` 返回 `needs_decision`，此时磁盘上一个字节没动；AI 在回复里问"替换、跳过还是自动重命名"；用户答"跳过"；AI 带 `conflict=skip` 续跑，原文件保持、新文件留在下载；审计里是 `ASK` 行后跟一行 `policy=skip`。
3. **文件夹合并。** 下载与目标里各有一个"照片"文件夹：问题给的是合并／替换／取消；选合并后途中撞上同名文件会再问一次。
4. **回收站往返。** `trash` 之后窗口侧栏的回收站件数变化；`files_list place=trash` 给出原路径；`restore` 回到原处。
5. **不可撤销的门。** 普通席位用户让 AI"彻底删除"：被拒且审计记 `tier-deny`；`/su` 后在自动档问一次。
6. **只读档。** 切到只读：`files_list` 照常，其余一律拒且不弹卡。
7. **撤掉桌面组件后**，文字控制台里的 AI 仍能列目录、移到回收站——手不依赖显示器。

---

## 5. 工作量与分步

| 步 | 内容 | 独立验收 | 估计 |
|---|---|---|---|
| S0 搬家 | 引擎进 `user/shared/files/`，去两处桌面依赖；两个 Makefile；i18n 检查器路径；`MANIFEST.sha256`；树宪章数字 | 搬家前后 `test-file-ops`、`test-canvas`、`test-files-ui` 全绿且二进制行为不变；桌面与 occ 都链同一份源 | 1–1.5 人日 |
| S1 引擎小增量 | E1 续跑入口、E2 预检查询（含"问哪个问题"的共用函数，窗口改为调用它）、E3 能力位、E4 字节数 | 引擎单测扩；窗口既有测试全绿（证明抽函数没改行为） | 1–1.5 人日 |
| S2 工具层 | `occ_tools/file_tools.c`：三件工具、旗门、分类、目录行、审计、测试 | `test_file_tools` 全绿；不置旗时 p-smoke 零差异；全旗 34 件且第 30 号不变 | 3–4 人日 |
| S3 桌面联动 | 引擎加 `file_browser_changed`（§7.3）；2 秒巡检，变了才重读；（可选）工具结束帧强制重读 | 场景 1 的"窗口 2 秒内看到"；目录没变时不重读 | 0.5–1 人日 |
| S4 模糊 | 树内常驻的小战役；树外大战役（含 W4／W5 之后各一次） | 0 违例 | 1–2 人日 |
| S5 文档与门禁 | 协议、能力矩阵、基线重生成、组件契约、`catalog.tsv`；真机七个场景 | `make check` 与 `make test` 全过；七场景留证 | 1–1.5 人日 |

合计 8–11 人日【估计】。S0 与 S1 之间、S2 与 S3 之间互相不阻塞；S2 的"替换"与"复制冲突"两段依赖 W4、W5 进引擎。与 i18n 批次的排序见风险 (b)。

---

## 6. 需要拍板的点

> 状态（2026-12-10）：以下 12 点已由验收负责人按推荐落定（`review-main.md` 第二节）；第 8 点里"现有宿主工具能删 `~/.aikernel/audit.log`"的缺口已单独立工单 sec1、先做。条文保留原文，作为推荐理由的记录。

1. **引擎落位。** 推荐 A：搬到 `user/shared/files/`。理由：组件契约写明核心不得反向依赖桌面，而引擎必须进核心才谈得上"同一个大脑"；B 会让 occ 链进桌面的语言表，是技术债。
2. **工具面与命名。** 推荐 3 件：`files_list` / `files_organize` / `files_destroy`。理由：一件工具一道门槛，档位表、审计键、目录行各一份；平铺 9 件会吃光剩余的全部容量且不留余量。名字可换（如 `file_*` 前缀，或把销毁那件叫 `files_purge`），请定。
3. **删除类在"自动"档是否免确认。** 推荐：移到回收站免确认（W1，可还原）；彻底删除与清空回收站问一次（W2）。理由正是那条原则——可撤销的低门槛，不可撤销的高门槛。
4. **"替换"的档位。** 推荐 W4 前按 W2、W4 后自动降 W1，用引擎能力位切换。理由：W4 前替换是真的丢数据。代价是 W4 落地前，普通席位用户的 AI 用不了替换。
5. **"问"的形态。** 推荐本轮用 `needs_decision` + 对话转述，不新造问答帧。理由：现有通道是二值的，改造它要同时动 occ、两个桌面和协议文档；而对话本身就是可用的问答通道，且跨入口通用。桌面弹一个与文件窗口同样的三键／四键对话框，建议列为下一步（要新增一个带选项的问答帧，并按能力旗门控以保旧端逐字节不变）。
6. **问的超时与默认答案。** 推荐：`needs_decision` 不设超时、没有默认答案——工具没有挂起任何东西，必须带显式策略才动；续跑时按当下情形重新判定，所以用户隔很久再答也安全。若将来做问答帧：超时沿用现有的 100 秒，超时即取消；默认答案与窗口对话框的默认焦点一致。
7. **是否本轮只做用户主目录。** 推荐读面不限、写面沿用 occ 现有写域加受保护名单，不另设"仅主目录"。理由：窗口本来就能去任何地方；写域只有一套口径，不给 AI 开第二套规则。U 盘等出域位置走 W2。
8. **受保护名单的范围。** 推荐：`~/.occ/**`、`~/.aikernel/**`、密钥清单、审计账本，文件工具一律不动，任何档位不豁免。顺带发现现有 `rm`/`mv`/`write` 能删 `~/.aikernel/audit.log`，是否一并纳入（另行立项）请定；我推荐纳入。
9. **在哪些入口置旗。** 推荐控制台与两个桌面聊天置 `OCC_FILE_TOOLS=1`，API 入口本轮不置，子代理只给 `files_list`。理由：API 是 root 且无人可确认，W1 会直接放行。
10. **"设为壁纸"与"把文件窗口带到某目录"。** 两件都不属于文件引擎，本轮不做。前者要另立桌面设置工具，后者要一个桌面控制帧。请确认是否立项、排在哪一批。
11. **窗口刷新。** 推荐周期重读必做、工具结束帧即时刷新可选。
12. **模糊台架是否入树。** 推荐收成树内常驻的小战役。理由：引擎与 W4／W5 都会继续改，树宪章允许"有维护主、输出确定、被门禁引用"的开发机工具正式版入树。

---

## 7. 评审后的补充（2026-12-10，第二版）

完整答复与逐层行号另存一份在同目录的 `ANSWERS.md`（防中断丢失）；本节是它在设计里的落点。

### 7.1 「`rm ~/.aikernel/audit.log` 是 W1」的核对结论

**结论成立，且要再往强里说：五件宿主写类工具（write／edit／rm／mv／mkdir）对 `~/.aikernel` 没有任何一层拦。** 两处订正：工具不展开 `~`（`occ_resolve_path`，`tools.c:1091-1104`：非 `/` 开头一律拼到工作目录后面），所以原句应写成绝对路径 `rm /home/<用户>/.aikernel/audit.log`；全部结论来自读代码走查，没有运行。

| 层 | 位置 | 对 `~/.aikernel` 的效果 |
|---|---|---|
| 风险分级 | `occ_tool_effective_risk` `tools.c:4610-4613` → `occ_w2_classify` `:4459-4559` | rm／mv／mkdir 判域用的就是守卫同一个函数 `occ_write_target_ok`（`:4506-4524`）→ `$HOME` 子树放行（`:840-847`）→ W1 |
| `w2_path_safe` | `tools.c:3721-3747` | 不在这五件的路径上：只有 write／edit 的分类调它（`:4475-4477`），注释明说新三件不走它（`:4492-4497`）；它自己也把 `$HOME` 子树整个算安全（`:3737-3743`） |
| W1 确认门 | `tools.c:5744-5809` | 只在桌面确认模式弹卡；点了 `s` 之后同工具名本会话不再问（键=工具名，`:4725-4757`） |
| W2 门 | `tools.c:5828-5857` → `:5069-5131` | 风险是 W1，根本不进这道门 |
| 执行面守卫 | `write_guard` `tools.c:1249-1271` | `occ_write_target_ok`（`:1258`）放行；子任务多一层 fileset（`:1254-1257`），声明由 AI 自己给 |
| 工具本体 | `tool_rm` `:1453-1492`（`unlink` 在 `:1486`）、`tool_write` `:1273`、`tool_edit` `:1336`、`tool_mv` `:1494`（两端各查 `:1514`）、`tool_mkdir` `:1537` | 只看类型，没有路径名单 |
| `rd_path_denied` | `read_tools.c:1098-1154` | 只接在 `file_hash` 上（调用点 `:5399`、`:5420`），写路径不经过 |
| `ai_lease_path_protected` | `policy/ai_lease.c:621-646`，名单 `:600-619`（含 `$HOME/.aikernel`、`/root/.aikernel`） | **occ 工具面零调用**，产品里的调用点只有退役的 executor（`executor/executor.c:1842, 1884, 1919`）。occ 已链接 `ai_lease.o`（occ `Makefile:110-114`），是 sec1 现成的判定 |
| bash 沙箱 | `aik-sandbox.c:2682-2692` | 与宿主工具无关；沙箱里的 `/root/.aikernel/model.toml` 是拷贝件（审计脚本 F22 钉着，`:1193-1195`），写不回宿主 |
| 审计 | `tools.c:5980-5981`、`:5816-5825` | 删除本身不留结果行；自动档只有一行 `ALLOW/auto` |

两档下的实际行为：只读档拒（`DENY/tier-readonly`，`:5726-5737`）；自动档与完全访问档执行（`:5816-5825`）；桌面确认模式弹卡（`:5787-5791`）；headless `-p` 不受用户档位约束、直接执行且不落放行行（两处的条件都带 `c.w2->confirm`）；系统档位对 W1 不起作用（tier 只在 W2 门里看，`:5084`）。

**给 sec1 的四个提示。**

1. **只改守卫第一步不够。** 守卫一旦拒，分级会把这五件判成 W2（"出域"），而 `write_guard` 有一条"已过 W2 门且特权档→越界写放行"的豁免（`tools.c:1265-1268`），它只复拒 `~/.occ`。不在同一个条件里把 `.aikernel` 也复拒，特权用户确认一次（或完全访问档自动放行）就能写进去。
2. **体验会是"问了又拒"。** 与今天删 `~/.occ` 同形：特权档先弹 W2 确认、再报"越界"；普通席位用户得到 `tier-deny` 并被提示"/su 提权后重试"（`:5087`），提权后照样拒。要让人看得懂，得把拒绝提到 W2 门之前并给独立的审计原因（例如 `DENY/protected`）——那要动门链，超出"小、独立"，请 sec1 与验收负责人权衡。
3. **`$HOME/.aikernel/work` 是 bash 沙箱的非 root 工作目录回退落点**（`sandbox.c:438-489`，目录由沙箱代码自己建，`:467-484`，不经 `occ_write_target_ok`）。整棵硬拒后，宿主五件写不了它。我读到的：宿主工具的工作目录取自 occ 进程（`occ_core/loop.c:782-786`），与沙箱回退目录不是同一处，模型要显式写出这个绝对路径才命中——不像是正当工作流，但请 sec1 盘点时确认，并留一条回归测试钉住"沙箱回退目录仍能建"。
4. **别碰两处字面。** 审计脚本 F21 钉着 `"if (occ_abs_under_home_occ(abs))" in tc`（`audit_occ_capabilities.py:1225-1227`）；基线正文那句"`write` 的域含整个 $HOME"（`:2975-2976`）要同步措辞并重生成基线。

### 7.2 `~/.aikernel/` 下有什么（盘点起点，只列代码里点名的，没有读任何真实文件）

| 路径 | 性质 | 谁写（读到） |
|---|---|---|
| `model.toml`、`provider.toml` | 凭据配置（只读工具的拒绝面把它按"AI 凭据"对待，`read_tools.c:1122-1134`；真实内容我没有读） | 首次设置 `occ_model_setup.c:134-136`（目录 0700）；模型工具 `model_tools.c:250, 264`；读它的有 `occ.c:6465-6473`、API `user/services/api/apimain.c:34` |
| `model-bench.json`（0600） | 基准结果 | `model_tools.c:278`、`occ_tools.h:372` |
| `model-state.json` | 模型切换记录 | `user/shared/include/shell/model_lifecycle.h:134` |
| `audit.log` | 审计回退账本（auditd 不在时是唯一一份）；auditd 在跑时是影子副本 | 回退 `ai_user_policy.c:593-615`；影子 `user/services/aik-auditd/aik-auditd.c:11, 463` |
| `lang.conf` | 界面语言偏好 | `/lang` 命令 `occ.c:4872-4893`、`user/shared/lang/ui_lang.c:86-102` |
| `trace.toml`、`trace/` | 追踪配置与数据 | `user/shared/include/ai_trace.h:30-44` |
| `sessions/` | 旧 shell 的会话存档 | `user/shared/include/ai_ui.h:9, 76` |
| `offline/plans.jsonl` | 离线计划 | `user/shared/include/local/offline_intent.h:53` |
| `clarify/pending|consumed/` | API 的澄清请求 | `user/services/api/apiask.c:769-771` |
| `desktop/{token,url}`（0600） | 浏览器侧身份 | 协议记载 `occ-protocol-v0.md:425` |
| `vm138.conf` | 虚拟机桥的凭据（头文件注释所载，`user/shared/include/desktop/dtvm.h:4`） | 未追 |
| `work/`（0700） | bash 沙箱回退工作目录 | `sandbox.c:441-489` |
| `console-gate`、`aistreamd.conf` | 只在拒绝面里见其名 | 未追 |

正当工作流：没有哪一项需要 AI 用这五件去改——`lang.conf` 由 `/lang` 命令写，模型配置由设置流程与模型工具写。

### 7.3 窗口巡检：引擎现在暴露了什么、缺什么、最小改法

**现在暴露的。** 只有"重读"：`file_browser_refresh`（`file_browser.c:1696-1714`）→ `reload_dir_ex`（`:1161-1225`）→ `read_dir_fd`（`:1008-1066`，一次 opendir、每个条目一次 `fstatat`（`:1042`），再排一次序 `:1087-1089`）。另有 `file_browser_path`（`:1909`）、`file_browser_total`（`:1989`）、`file_browser_trash_count`（`:714-732`，本身是一次整目录 readdir）。

**缺的。** (1) 实例不记当前目录上次读取时的样子：`struct file_browser`（`file_browser.h:105-146`）只存目录 fd 栈（`:106`）与条目（条目的 `stat` 是读那一刻的，`file_browser.c:1052`）。(2) 整个引擎没有对目录本身做过 `fstat`（唯一的 `fstat(` 在 `:1584`，是进目录时复核 inode）。(3) 没有 inotify 之类的监视。

**最小改法（四个文件，约 60 行加测试）。**

1. `file_browser.h`：`struct file_browser` **末尾**加一个戳（目录的 `st_mtim` 秒与纳秒、`st_size`、`st_nlink`——后两项同一次调用免费得到：条目增删时 size 常变，目录被解除链接后 `nlink` 变 0）；声明 `int file_browser_changed(const struct file_browser *b);`，语义"1=变了或说不准，0=肯定没变"，只读。
2. `file_browser.c`：实现 `file_browser_changed`——对手里的当前目录 fd 做一次 `fstat`（不走路径，链接和被改名的祖先都骗不了它），与戳比对；`depth` 为 0 返回 0。加一个小助手，在**两个读目录的调用点之前**各记一次戳：`reload_dir_ex` 的 `:1190` 与 `open_canonical_dir` 的 `:1444`。规则是"读之前记、不论成败"：读完再记会漏掉读取中途落下的变化，只记成功会让失败的目录每拍重演。
3. `files_ui.c`／`.h`：加 `void files_ui_poll(struct files_ui *view)`（声明挨着 `files_ui_settle`，`files_ui.h:108`）。右键菜单或对话框开着、或改名框拿着键盘时不做；没变不做；变了就走现有 `refresh()`（`files_ui.c:711-718`，含 `files_ui_settle` 与一次性的失败提示）并清 `last_row`。
4. `canvas_ui.c`／`.h`：加 `void canvas_ui_poll_files(struct canvas_ui *ui)`，沿 `ui->file_windows` 链（节点 `canvas_ui.c:41-49`，头指针 `canvas_ui.h:74`）与 `ui->picker`（`canvas_ui.h:138`）逐个调 `files_ui_poll`。
5. `shell.c`：`sample_timer` 在 `redraw` 之前（`:2075`）加一行调用。2 秒的节拍不用动（`enable_system_refresh`，`:2078-2093`，间隔在 `:2080`）。

成本：每个打开的窗口每拍一次 `fstat`，变了才 readdir。可选的两项：工具结束帧（D／G）到了强制重读一次，不管戳；每 15 拍盲读一次兜底就地改写。

**与盲读不完全等价的地方**见 §2.7 的 (a)–(d)；要严格等价就得升级成 inotify。

### 7.4 与 14:12 版的差异

| # | 位置 | 改了什么 |
|---|---|---|
| 1 | 头部 | 加修订说明；记法补 `workspace.c` 与 `occ_utf8.h`／`occ_events.h` 的真实位置（在 `user/ai-runtime/occ/`，不在 `occ_tools/`） |
| 2 | §0.1 | 引用者计数 12 → 13，并列出构成 |
| 3 | §0.2 | 一句话方案末句改为"每 2 秒巡检，先比对修改时间" |
| 4 | §0.7 | 新增：评审后的状态 |
| 5 | §1.6 | E8 补"实例不记目录修改时间" |
| 6 | §1.7 | 选中一行的引擎行号 `2082-2213` → `2082-2215` |
| 7 | §1.8 | 审计脚本行号 `138-140` → `136-141`，注明其"依据"列已漂移 |
| 8 | §1.10 | 审计投递与回退的行号 `565-609` → `590-592`／`593-615` |
| 9 | §1.12 | 新增：读面没有域（`read`／`grep`／`glob` 无拒绝面） |
| 10 | §2.3 | `L_()` 调用点"约 150" → 127 |
| 11 | §2.7 | 整节改写（巡检、窗口入口、四条已知边界、回收站件数） |
| 12 | §3 | "敏感路径"行改写：五件无一层拦、绝对路径、复用 `ai_lease_path_protected`、读面缺口另立 |
| 13 | §4.1、§5 | 刷新测试行与 S3 加上引擎查询及其验收 |
| 14 | §6 | 加落定状态 |
| 15 | §7 | 新增本节 |

其余 `文件:行` 引用对着 `e650f3c` 重打印核对过一遍，没有发现别的偏差；没有编译、没有跑测试。
