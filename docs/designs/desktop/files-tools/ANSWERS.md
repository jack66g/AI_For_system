# 答复（ft1）— 终稿核对、评审两个问题、未解决的事

基线：`源码仓` @ `e650f3c`（工作区干净）。只读调研：没有改源码、没有提交、没有连任何机器，**没有编译、没有跑测试**，没有读任何真实密钥或令牌的内容。下文结论全部来自读代码；行号以 `e650f3c` 为准。记法同 `design.md` 头部（`tools.c`／`occ_tools.h`／`sandbox.c`／`read_tools.c` 在 `user/ai-runtime/occ/occ_tools/`，`occ.c` 在 `user/ai-runtime/occ/`，`file_browser.c`／`files_ui.c`／`canvas_ui.c`／`shell.c` 在 `user/desktop/native/`）。

---

## 1. 终稿与否，以及与 14:12 版的差异

- **14:12 版是中断前写完的完整稿**（488 行，没有写了一半的段落）。中断点在它之后的"自检"一步。
- 自检对着 `e650f3c` 把全部 `文件:行` 引用重打印核对了一遍，又收到评审（`review-main.md`）的三点意见，于是改出**第二版，已落盘**到 `design.md`。**以磁盘上的第二版为准**，复核差异即可。
- 设计结论没有变：仍是 3 件工具、引擎搬 `user/shared/files/`、档位表、8–11 人日。

| # | 位置 | 与 14:12 版的差异 |
|---|---|---|
| 1 | 头部 | 加修订说明；记法更正 `occ_utf8.h`／`occ_events.h` 的位置（在 `user/ai-runtime/occ/`，不在 `occ_tools/`），补 `workspace.c` |
| 2 | §0.1 | 引擎引用者计数 12 → 13，并列出构成 |
| 3 | §0.2 | 一句话方案末句改为"每 2 秒巡检，先比对目录修改时间，变了才重读" |
| 4 | §0.7 | **新增**：评审后的状态（12 点已落定、sec1 先做、两件后续立项） |
| 5 | §1.6 | E8 补"实例不记目录修改时间" |
| 6 | §1.7 | 选中一行的引擎行号 `2082-2213` → `2082-2215` |
| 7 | §1.8 | 审计脚本行号 `138-140` → `136-141`，注明其"依据"列已漂移 |
| 8 | §1.10 | 审计投递与回退的行号 `565-609` → `590-592`／`593-615` |
| 9 | §1.12 | **新增**：读面没有域（`read`／`grep`／`glob` 对 `~/.aikernel` 与密钥文件无拒绝面） |
| 10 | §2.3 | `L_()` 调用点"约 150" → 127 |
| 11 | §2.7 | **整节改写**：先看变化再重读、窗口入口、四条已知边界、回收站件数 |
| 12 | §3 | "敏感路径"行改写：五件无一层拦、`~` 不展开要写绝对路径、复用 `ai_lease_path_protected`、读面缺口另立工单 |
| 13 | §4.1、§5 | 刷新测试行与 S3 加上引擎查询及其验收 |
| 14 | §6 | 加落定状态 |
| 15 | §7 | **新增**：两个问题的依据与改动位置、盘点起点、差异清单 |

---

## 2(a) `rm ~/.aikernel/audit.log`：除守卫放行外，还有没有别的层拦

### 结论

**成立，而且还要往强里说：五件宿主写类工具（write／edit／rm／mv／mkdir）对 `~/.aikernel` 没有任何一层拦。** 评审的怀疑得到证实。

两处订正我原来的写法：

- 工具不展开 `~`：`occ_resolve_path`（`tools.c:1091-1104`）对非 `/` 开头的参数一律拼到工作目录后面，`~/.aikernel/audit.log` 会变成 `<工作目录>/~/.aikernel/audit.log`。要命中真实文件得写绝对路径（`/home/<用户>/.aikernel/audit.log`），或者从工作目录出发的相对路径。原句应写成绝对路径。
- 全部是读代码走查，没有运行验证。

### 逐层

| 层 | 位置 | 对 `~/.aikernel` 的效果 |
|---|---|---|
| 子任务过滤 | `tools.c:5684-5690`、基础表 `:361-371` | rm／mv／mkdir 在表内，放行 |
| plan 只读门 | `tools.c:5697-5704` | 仅 plan 模式：拒（`DENY/plan`） |
| 桌面只读入口门 | `tools.c:5709-5719` | 仅 plain 桌面入口：拒 |
| 用户只读档 | `tools.c:5726-5737` | 仅 `permission_mode=readonly`：拒（`DENY/tier-readonly`） |
| **风险分级** | `occ_tool_effective_risk` `tools.c:4610-4613` → `occ_w2_classify` `:4459-4559` | rm／mv／mkdir 判域用的就是守卫同一个函数 `occ_write_target_ok`（`:4506-4524`），`$HOME` 子树放行（`:840-847`）→ **W1**。write／edit 另走 `occ_write_target_ok`（`:4592-4609`）→ 同样 W1 |
| **`w2_path_safe`** | `tools.c:3721-3747` | **不在这五件的路径上**：只有 write／edit 的分类调它（`:4475-4477`），注释明说新三件不走它（`:4492-4497`）。它自己也把 `$HOME` 子树整个算安全（`:3737-3743`），对这个问题起不了作用 |
| W1 确认门 | `tools.c:5744-5809` | 只在桌面确认模式弹卡，不是拦截；点了 `s` 之后同工具名本会话不再问（理由键=工具名，`:4725-4757`）。放行行 `:5789` |
| 自动／完全访问档放行 | `tools.c:5816-5825` | 落一行 `ALLOW/auto|full`，放行 |
| **W2 门** | `tools.c:5828-5857` → `w2_gate_decide` `:5069-5131` | 风险是 W1，**根本不进这道门**；系统档位（tier）也只在门里才看（`:5084`） |
| **执行面守卫** | `write_guard` `tools.c:1249-1271` | `occ_write_target_ok`（`:1258`）→ `~/.occ` 首步拒（`:831-832`）之后，`/tmp`、`/var/ai`、`$HOME`、工作目录依次放行（`:833-849`）。`~/.aikernel` 不在任何一条里 |
| 子任务 fileset | `task_fileset_ok` `tools.c:1227-1247`，调用 `:1254-1257` | 仅子任务且 `OCC_TASK_FILESET` 置位时生效；声明由 AI 自己在 `task` 调用里给出，不是这道缺口的防线 |
| **工具本体** | `tool_rm` `:1453-1492`（解析 `:1463`、守卫 `:1467`、`unlink` `:1486`）；`tool_write` `:1273`（守卫 `:1294`）；`tool_edit` `:1336`（守卫 `:1360`）；`tool_mv` `:1494`（两端各查 `:1514`）；`tool_mkdir` `:1537`（守卫 `:1550`） | 只看文件类型，没有路径名单 |
| `rd_path_denied` | `read_tools.c:1098-1154` | 只接在 `file_hash` 一件上（调用点 `:5399`、`:5420`），写路径不经过 |
| `ai_lease_path_protected` | `user/ai-runtime/policy/ai_lease.c:621-646`，名单 `:600-619` | 名单里有 `$HOME/.aikernel`、`/root/.aikernel`、`/var/lib/aikernel`、`/var/log/aikernel`、`/run/aikernel`——但 **occ 工具面零调用**，产品里的调用点只有退役的 executor（`user/ai-runtime/executor/executor.c:1842, 1884, 1919`） |
| bash 沙箱 | `user/ai-runtime/sandbox/aik-sandbox.c:2682-2692` | 与宿主工具无关；沙箱里的 `/root/.aikernel/model.toml`、`provider.toml` 是拷贝件（审计脚本 F22 钉着，`tools/audit_occ_capabilities.py:1193-1195`），写不回宿主 |
| 审计 | `tools.c:5980-5981`、`:5816-5825` | 删除本身不留结果行（R 审计只对只读工具）；自动档只有过门那一行 |

### 两档下的实际行为（按代码走查）

| 入口与档位 | 行为 |
|---|---|
| 交互面，只读档 | 拒，不问（`DENY/tier-readonly`，`tools.c:5732`） |
| 交互面，自动档／完全访问档 | **执行**，一行 `ALLOW/auto|full`（`:5816-5825`） |
| 桌面确认模式 | 弹卡；`y` 执行（`CONFIRM=yes/desktop`，`:5789`）；`s` 入会话表后同工具名不再问 |
| headless `occ -p` | 不受用户档位约束（两处条件都带 `c.w2->confirm`，`:5726`、`:5816`）：**直接执行，且不落放行行** |
| 系统档位 PRIVILEGED／CONFIRMED／RESTRICTED | 对 W1 不起作用 |

### 给 sec1 的四个提示

1. **只改守卫第一步不够，会留下一个更糟的洞。** 守卫一旦拒，`occ_w2_classify` 会把 rm／mv／mkdir 判成 W2（"出域"，`tools.c:4506-4524`，它调的是同一个函数）。过了 W2 门之后 `c.w2_confirmed = 1`（`:5856`），而 `write_guard` 有一条"已过 W2 门且特权档 → 越界写放行"的豁免（`:1265-1268`），它只复拒 `~/.occ`。不在同一个条件里把 `.aikernel` 也复拒，特权用户确认一次、或完全访问档自动放行（`:5093-5096`）、或 `--allow-w2`（`:5080-5083`）之后就能写进去——`mv` 能把整个 `~/.aikernel` 搬走。write／edit 不受此影响（它们的风险不随守卫变，仍是 W1，`w2_confirmed` 保持 0）。
2. **体验会是"问了又拒"。** 与今天删 `~/.occ` 同形：特权档先弹 W2 确认、再报"目标越界"（`:1269`）；普通席位用户得到 `tier-deny`，并被提示"/su 提权后重试"（`:5087`），提权后照样拒。要让人看得懂，得把拒绝提到 W2 门之前并给独立的审计原因（例如 `DENY/protected`）——那要动门链，超出"小、独立"，请 sec1 与验收负责人权衡。
3. **`$HOME/.aikernel/work` 是 bash 沙箱的非 root 工作目录回退落点**（`sandbox.c:438-489`；目录由沙箱代码自己建，`:467-484`，不经 `occ_write_target_ok`）。整棵硬拒后，宿主五件写不了它。我读到的：宿主工具的工作目录取自 occ 进程（`user/ai-runtime/occ/occ_core/loop.c:782-786`），与沙箱回退目录不是同一处，模型要显式写出这个绝对路径才命中——不像是正当工作流，但请 sec1 盘点时确认，并留一条回归测试钉住"沙箱回退目录仍能建"。
4. **别碰两处字面。** 审计脚本 F21 钉着 `"if (occ_abs_under_home_occ(abs))" in tc`（`tools/audit_occ_capabilities.py:1225-1227`）；基线正文里"`write` 的域含整个 $HOME"（`:2975-2976`）要同步措辞并重生成基线。既有单测 `user/ai-runtime/occ/tests/test_tools.c:415-424` 钉着写域，可直接在旁边加用例。

**现成的判定**：occ 已经链接 `ai_lease.o`（occ `Makefile:110-114`），`ai_lease_path_protected()` 按规范路径判（先原样、再 realpath，`ai_lease.c:641-643`），名单覆盖 root 与任意用户。sec1 可以直接调它，不必在 `tools.c` 里再抄一份名单。

### `~/.aikernel/` 下有什么（盘点起点）

只列代码里点名的路径，没有读任何真实文件：

| 路径 | 性质 | 谁写、谁读（读到） |
|---|---|---|
| `model.toml`、`provider.toml` | 凭据配置——只读工具的拒绝面把它按"AI 凭据"对待（`read_tools.c:1122-1134`）；真实内容我没有读 | 首次设置 `occ_model_setup.c:134-136`（目录 0700）；模型工具 `model_tools.c:250, 264`；读它的有 `occ.c:6465-6473`、API `user/services/api/apimain.c:34` |
| `model-bench.json`（0600） | 基准结果 | `model_tools.c:278`、`occ_tools.h:372` |
| `model-state.json` | 模型切换记录 | `user/shared/include/shell/model_lifecycle.h:134` |
| `audit.log` | 审计回退账本；auditd 在跑时是影子副本，不在时是唯一一份 | 回退 `user/ai-runtime/policy/ai_user_policy.c:593-615`；影子 `user/services/aik-auditd/aik-auditd.c:11, 463` |
| `lang.conf` | 界面语言偏好 | `/lang` 命令 `occ.c:4872-4893`；`user/shared/lang/ui_lang.c:86-102` |
| `trace.toml`、`trace/` | 追踪配置与数据 | `user/shared/include/ai_trace.h:30-44` |
| `sessions/` | 旧 shell 的会话存档 | `user/shared/include/ai_ui.h:9, 76` |
| `offline/plans.jsonl` | 离线计划 | `user/shared/include/local/offline_intent.h:53` |
| `clarify/pending|consumed/` | API 的澄清请求 | `user/services/api/apiask.c:769-771` |
| `desktop/{token,url}`（0600） | 浏览器侧身份 | 协议记载 `docs/architecture/ai-runtime/occ-protocol-v0.md:425` |
| `vm138.conf` | 虚拟机桥的凭据（头文件注释所载，`user/shared/include/desktop/dtvm.h:4`） | 未追 |
| `work/`（0700） | bash 沙箱回退工作目录 | `sandbox.c:441-489` |
| `console-gate`、`aistreamd.conf` | 只在拒绝面里见其名（`read_tools.c:1131-1132`） | 未追 |

正当工作流：没有哪一项需要 AI 用这五件去改——`lang.conf` 由 `/lang` 命令写，模型配置由设置流程与模型工具写。

---

## 2(b) 窗口巡检：先看目录有没有变，再决定重不重读

### 引擎现在暴露了什么

只有"重读"，没有"看一眼"：

- `file_browser_refresh`（`file_browser.c:1696-1714`）→ `reload_dir_ex`（`:1161-1225`）→ `read_dir_fd`（`:1008-1066`）：一次 opendir、每个条目一次 `fstatat`（`:1042`），再排一次序（`:1087-1089`）。
- 另有 `file_browser_path`（`:1909`）、`file_browser_total`（`:1989`）、`file_browser_trash_count`（`:714-732`，本身就是一次整目录 readdir）。

### 缺什么

1. 实例不记当前目录上次读取时的样子：`struct file_browser`（`file_browser.h:105-146`）只有目录 fd 栈（`:106`）与条目（条目的 `stat` 是读那一刻的，`file_browser.c:1052`）。
2. 整个引擎没有对目录本身做过 `fstat`——唯一的 `fstat(` 在 `:1584`，是进目录时复核 inode。
3. 没有 inotify 之类的监视。

### 最小改法（四个产品文件，约 60 行，另加测试）

| 文件 | 改动 |
|---|---|
| `file_browser.h` | `struct file_browser` **末尾**加一个戳：目录的 `st_mtim`（秒与纳秒）、`st_size`、`st_nlink`——后两项与 mtime 来自同一次调用：条目增删时 size 常变，目录被解除链接后 `nlink` 为 0。声明 `int file_browser_changed(const struct file_browser *b);`，语义"1=变了或说不准，0=肯定没变"，只读 |
| `file_browser.c` | 实现 `file_browser_changed`：对手里的当前目录 fd 做一次 `fstat`，与戳比对；`depth` 为 0 返回 0。加一个小助手，在**两个读目录的调用点之前**各记一次戳——`reload_dir_ex` 的 `:1190` 与 `open_canonical_dir` 的 `:1444` |
| `files_ui.c`／`.h` | 加 `void files_ui_poll(struct files_ui *view)`（声明挨着 `files_ui_settle`，`files_ui.h:108`）：右键菜单或对话框开着、或改名框正拿着键盘时不做；没变不做；变了走现有 `refresh()`（`files_ui.c:711-718`，含 `files_ui_settle` 与一次性的失败提示），并清 `last_row`（双击判定 `:2115-2118`） |
| `canvas_ui.c`／`.h` | 加 `void canvas_ui_poll_files(struct canvas_ui *ui)`：沿 `ui->file_windows` 链（节点 `canvas_ui.c:41-49`，头指针 `canvas_ui.h:74`）与 `ui->picker`（`canvas_ui.h:138`）逐个调 `files_ui_poll` |
| `shell.c` | `sample_timer` 在 `redraw` 之前（`:2075`）加一行调用；2 秒的节拍不用动（`enable_system_refresh`，`:2078-2093`，间隔在 `:2080`） |

三条实现规则：

- **读之前记戳，不论成败。** 读完再记，会漏掉读取中途落下的变化；只记成功，目录被删之后会每拍重演一次失败。
- **`fstat` 用手里的 fd，不走路径。** 符号链接和被改名的祖先都骗不了它。
- **窗口不空闲时不重读。** 问题还开着就别换画面。选中项由引擎按名字保留（`file_browser.c:1178-1189`、`:1200-1209`），操作对象取自选中项的名字（`targets`／`target_name`，`files_ui.c:339-363`），所以后台重读不会让一次操作落到别的条目上——后半句对"移到回收站／彻底删除／还原"是按函数名与调用关系推断，没有逐行核。

成本：每个打开的窗口每拍一次 `fstat`，变了才 readdir。

### 回收站

评审写"回收站另加件数"。读到的现状是：

- 窗口显示回收站时，列的就是 `Trash/files` 这一个目录（`file_browser.c:1830`），同一个查询就覆盖了，不用另加。
- 侧栏的件数**本来每次绘制都现数一遍**（`files_ui.c:1618` → `file_browser_trash_count`，`file_browser.c:714-732`），不需要再加。
- 要省的是另一头：件数可以改用同一个查询缓存，目录没变就不重数。这是独立的优化，不在本轮必做项里。

### 与"盲读"不完全等价的地方（如实）

- **就地改写不改目录的修改时间。** 目录里某个文件被就地改写（AI 的 `write`／`edit`、下载中的文件）时，它的大小与时间两列不会自己更新。要补：工具结束帧到了强制重读一次（只补 AI 自己的改动），或每 15 拍盲读一次兜底（就地改写最迟 30 秒反映）。
- **粗粒度时间戳的文件系统**（U 盘上的 FAT／exFAT，【未核】的一般知识）可能漏掉与上一次读取落在同一粒度窗里的增删，直到下一次变化。
- **目录被整体替换**（换了 inode）时，手里的 fd 仍是旧目录，要按路径重开才能纠正——今天手动刷新也一样。
- 要严格等价，升级成 inotify（事件由内核排队，不依赖时间戳）。

### 测试

- 引擎（`tests/desktop/native/test_file_ops.c`）：没变返回 0；增、删、改名后返回 1；进另一个目录后首拍不误报。
- 窗口（`tests/desktop/native/test_files_ui.c`）：窗口开着时外部建一个文件，下一拍列表里出现；目录没变时不重读（引擎的列表指针前后不变）；右键菜单开着时不重读。

---

## 3. 仍未解决的事

1. **读面缺口没有工单。** `read`／`grep`／`glob` 对 `~/.aikernel` 与密钥文件没有拒绝面（`tools.c:1154-1219`、`:1821-1860`；基线自己承认，`tools/audit_occ_capabilities.py:2970-2972`）。sec1 只堵写面。要不要另立工单把 `rd_path_denied` 接到这三件上，需拍板——那会改默认 9 件的行为（差分红线只管清单与请求字节）。
2. **`write` 的写前快照会把原文件整份拷进 `~/.occ/snapshots`**（`occ_snapshot_stage`，`tools.c:3574-3640`，读原文件在 `:3620`，上限 64MB）。sec1 硬拒 `~/.aikernel/**` 之后这条对它不可达，但对 `$HOME` 下别的含密钥文件仍成立，且快照目录对 `read` 可读。
3. **沙箱里的模型配置拷贝件。** bash 里的 AI 读得到 `/root/.aikernel/model.toml`、`provider.toml`（`aik-sandbox.c:2682-2692`，审计脚本 F22 钉着）。这是既有设计，与"密钥零触碰"是否相容需验收负责人裁决；真实文件内容我没有读。
4. **桌面确认卡的粒度。** 一次 W1 一张卡；点了 `s` 之后同工具名本会话全放行（键=工具名，`tools.c:4725-4757`）。文件工具是否按动作细分理由键（移动、移到回收站、替换各一把钥匙），我在 §2.5 提过，但没有列进 12 个拍板点。建议补拍。
5. **巡检的两条盲区**（就地改写、粗粒度时间戳）与要不要加"每 15 拍盲读一次"，需验收负责人定。
6. **回收站件数每帧一次整目录 readdir**（`files_ui.c:1618`），回收站条目多时每帧都贵；可用同一套查询缓存，未列入任何工单。
7. **模糊台架在 HEAD 上没有重跑的证据**（上一轮跑的是 `73a99a7` 之上的 acc3 快照，之后 `47322d9`、`e650f3c` 都改过引擎）。W4、W5、引擎搬家任何一条落地前都必须跑。
8. **施工时序未定**：文件工具本体排在治理之后；与 W4、W5、i18n 三条在途改动改同一批文件的先后。
9. **几处登记在案的漂移**，归治理：`occ_chat.h:45-46` 注释的档位名与实现不符；审计脚本 `OCC_TOOLS` 行的"依据"列行号已不是现在的行（`:134-141`）；`tests/catalog.tsv` 没有机械校验件数的门。
