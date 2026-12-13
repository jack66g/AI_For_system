# en-style — 英文书写规范（strings-en.tsv）

适用范围：`strings-en.tsv` 全部 en / en_short 单元格；「一页规范」十条同样适用于入库的字符串表 `build/i18n/strings/*.tsv`（第二列英文、第三列复数，2026-12-11 起）。术语一律取自 `glossary-en.tsv`；
机械检查由 `_tools/review_strings.py` 执行（T1–T21，见文末规则清单）。单元格内的引号、
`\n` 与清单同约定：C 源码形态的转义（`\"`、`\n` 两个字符）原样保存在单元格里。

## 一页规范

1. **大小写**：按钮/菜单项/标题/标签用 sentence case（只首词与专有名词大写），不带句号；
   完整句子才带句号。专有名词固定大写：AIKernel、OCC、Super Canvas、Files、Trash（指回收站
   这个地方）、Dock 不大写（dock 小写）、Home/Downloads/Pictures/Devices、CN/EN/Pinyin/IME。
   `·` 分隔符之后：键名与专名照写（`Ctrl+Space`、`Esc`、`Enter`、`Pinyin`、`English`），
   普通词小写（`click or Ctrl+Space for English`、`In %s · out %s · cache %s`）——2026-12-11 定（p5c 裁决 A-2）。
2. **句式**：状态行/操作回执以过去式陈述结果（`Moved %zu items to Trash.`、`Window moved.`）；
   错误句说明发生了什么（`Failed to open folder`、`Cannot save the canvas order.`）；
   请求类用直接祈使句（`Press Esc to retry.`）。**不用感叹号，不写 please**（zh 的「请」
   直接并入祈使句）。带计数的句子用 `LN_()` 并给复数形；`L_()` 的键不得带计数占位。
3. **printf**：en 与 zh 的 % 说明符序列（类型+顺序）完全一致，禁止换序、增删；普通 %
   拼接键（`画布 %`）里的孤立 `%` 原样保留（运行时接 PRId64）。实在绕不开语序时标
   REORDER-NEEDED 并给保守译法（本表 0 条）。
4. **标点**：`「」`→`\"`；`。`→`.`；`、`→`, `；`：`→`: `；`；`→`; `；`…`→`...`；
   禁全角/CJK 标点。分隔符 `·` 及其两侧空格逐字节保留 zh 原样（含 `  ·  `、`   ·   `）；
   zh 里的 `×`、`–`、`←/→` 等符号原样保留。
5. **保留原文**：命令、路径、按键、标识符、文件名不翻译（`/permission`、`aikctl`、
   `~/.occ/settings.toml`、`aik-voice-model download`、`F10`、`Ctrl+空格`→`Ctrl+Space`、
   `F2`、`0700/0600`、`models.dev`）。en 不出现 CJK 字符；en 中的非 ASCII 字符必须 zh 里也有。
6. **按键提示**：「键 作动作」的行，动作用第三人称单数（`Enter opens`、`F2 renames`、
   `Ctrl+A selects all`、`Esc cancels`；主语复数用原形 `Arrows select`）；
   「动作 · 键」或功能名行用祈使/名词（`Preview latest draft  G`、`Select all / clear`）。
   组合键写法：无空格加号 `Ctrl+Space`；表格里带空格的 `Ctrl + A` 仅当 zh 如此。
7. **换行**：en 与 zh 的 `\n` 个数相等；zh 末尾有 `。` 则 en 末尾必须有 `.`，zh 末尾无句点
   则 en 不得以 `.`/`...`/`?` 收尾（`？`↔`?` 同理）。
8. **窄槽**：窄槽靠版面解决——加宽、按空格折行，不靠缩写。
9. **术语**：一词一译，见 glossary-en.tsv；「恢复/还原」= restore（禁 recover），
   「彻底删除/永久删除」= delete forever（禁 permanently），「组件」= widget
   （X11 兼容组件例外 = component），「输入法」= IME，席位 = seat，
   任务栏/底栏 = dock，项目/条目 = item（不是 project）。
10. **带计数的句子**（2026-12-11 定，随单复数机制落地）：英文会随计数变的，源码用 `LN_(中文, n)`，
    表里给第三列（第二列是单数形、第三列是复数形），如 `Copied %zu item.` / `Copied %zu items.`；
    计数到不了 1 的（只在 `n != 1` 的分支里说，或恒大于 1）照旧用 `L_()`，在 `plurals-applied.tsv` 里写明依据；
    一句话里有两个计数、没法用一个 n 选形态的，改写成不需要单复数的说法（`%zu moved in, %zu left in place`）。
    检查器 C6、C7 两条互锁（`build/i18n/i18n_check_desktop.py`）。

## 机器可查规则清单（供检查脚本）

| # | 规则 | 检查方式 |
|---|---|---|
| R1 | 6 列 TSV，表头 `zh en en_short category flags note`；单元格无制表符/真换行；zh、en 非空 | 解析即检 |
| R2 | zh 全表唯一 | 集合去重 |
| R3 | 行序 = zh 的 UTF-8 字节序 | 相邻比较 |
| R4 | zh 键集合与 strings-inventory.tsv 判「是」行的中文原文逐字节相等（双向） | 集合比对 |
| R5 | % 说明符序列（含孤立 `%` 与 `%%`）zh=en、zh=en_short | `%` 扫描器 |
| R6 | 字面 `\n`（两字符）个数 zh=en=en_short | 计数 |
| R7 | en/en_short 无 CJK 字符 | Unicode 区段 |
| R8 | en/en_short 的非 ASCII 字符必须存在于同行的 zh | 字符集合包含 |
| R9 | en/en_short 不得新增 zh 没有的行首/行尾空白 | strip 比对 |
| R10 | 末标点镜像：zh `。`↔en `.`；zh `…`↔en `...`；zh `？`↔en `?`；否则不得以 `.`/`...`/`?` 结尾 | 尾字符 |
| R11 | en/en_short 无全角/CJK 标点（「」（）。、；：？！…—— 等一票否决） | 禁用字符集 |
| R12 | flags 只能取 NARROW, LONG, REORDER-NEEDED, DO-NOT-TRANSLATE, AMBIGUOUS | 词表 |
| R13 | NARROW ⟺ zh 宽度 ≤12 且 en 宽度 >18（CJK=2、ASCII=1 列） | 宽度函数 |
| R14 | LONG ⟺ en 宽度 >90 | 宽度函数 |
| R15 | NARROW 且 en > 1.6×zh：必须给 en_short 且 en_short ≤ 1.6×zh | 宽度函数 |
| R16 | LONG：必须给 en_short 且严格短于 en | 宽度函数 |
| R17 | DO-NOT-TRANSLATE 行 en == zh | 字节比较 |
| R18 | category 非空 | 非空 |
| R19 | 术语一致性：glossary-en.tsv 的中文术语出现在 zh 时，en 必含对应英文术语、不含禁用同义词（例外清单在 review_strings.py 的 TERM 表，中文侧注明） | 正则 |
| R20 | 全局禁词：please、taskbar、recover*、input method、dustbin、独立 bin、`!`、component（zh 含「兼容组件」或「录音和转写组件」除外） | 正则 |
| R21 | glossary-en.tsv 3 列可解析，T19 用到的每个术语都有词条 | 解析 |

R1–R21 全部在 `_tools/review_strings.py` 落地；当前全绿。
