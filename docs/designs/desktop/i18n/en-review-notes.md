# en-review-notes — strings-en.tsv 审校记录

基线：wt-gui-refresh @ c0789ba（清单与其英文建议列即基准）。审校日期 2026-12-10。
输入只读：strings-inventory.tsv、glossary-en.tsv、design.md、inventory-summary.txt、
open-questions.md 与 `user/desktop/native/` 源码（工作区有他人未提交改动，歧义处一律
用 `git show c0789ba:...` 看提交态，未在共享树写入任何字节）。

## 1. 数量

- 清单 1078 处：1062 处判「是」（含 2 处显示点）、16 处判「否」维持不翻；合并同文后
  **896 个唯一 zh 键**，strings-en.tsv 即 896 行。
- 相对「英文建议」列：**改了 35 键 / 47 处**（1015 处照用建议），分类如下：
  | 类别 | 键数 | 说明 |
  |---|---|---|
  | 术语统一（glossary） | 5 | 永久删除→delete forever ×3、通知→Notifications、远端模型供应商→Remote model providers |
  | 窄槽压缩 | 3 | 后退失败/前进失败→Back failed/Forward failed（成对紧凑式，避开窄槽短变体）、没有权限访问→Permission denied |
  | 按键提示第三人称 | 7 | F2 renames、Ctrl+F searches、Ctrl+A selects all、Ctrl+U clears 等 |
  | 措辞修正 | 11 | Enter adds a new line ×3、Tab switches category ×2、cannot be opened、can be restarted、补「enter the key」、去句末句号（zh 无 。）等 |
  | 格式结构修正 | 3 | 已按%s%s。→Sorted by %s, %s.（补分隔逗号）；预览%s→Preview %s（补空格）；长句内 em dash→分号 |
  | 单位正确性 | 1 | %lu 万像素（见待拍板 D1） |
  | 动词形式 | 1 | 恢复出厂预览  F→Restore factory preview  F |
  | 成对统一 | 2 | 降序排列/升序排列→descending order/ascending order |
  | 连接测试 | 2 | Connection test passed / test the connection（术语 连接测试） |
- en_short：**90 条**（窄槽 61 + 长句 29）；另有 7 条 NARROW 行 en 已在 1.6×zh 内，按
  「只对需要的条目填」不给短变体（名称后缀无效、名称已被使用、回到工作台 V、
  打开条目失败、本机图形应用、添加提醒组件、预览暂不可用）。
- REORDER-NEEDED：**0 条**——全部说明符顺序可在不换序前提下译出。
- flags 分布：NARROW 68、LONG 29、AMBIGUOUS 4。
- 按最终 en 重算的「出现级」窄槽为 91 处（设计稿按建议列算 92 处；差异来自
  没有权限访问 一处压缩后脱离窄槽，键级 68 vs 69 同理）。

## 2. 术语统一清单

统一原则：同一中文词全表一个译法；语境区分写入 glossary-en.tsv。

| 中文 | 建议列原译法（分叉处） | 统一后 |
|---|---|---|
| 永久删除 | delete permanently | delete forever（与 彻底删除 合流） |
| 通知 | notices（1 处） | notifications（窄槽短码 Notices 仅限徽标） |
| 任务栏 / 底栏 | —（建议列已一致） | dock（禁 taskbar） |
| 目录 / 文件夹 | — | folder；配置目录=config directory；models.dev 目录=catalog、主目录=Home、回收站根目录=top of Trash（登记例外） |
| 恢复 / 还原 | — | restore（禁 recover）；「之后无法恢复」= cannot be undone |
| 退出 | quit / exited | 语境区分：菜单动作 quit、进程结束 exited、退出重新登录 log out and back in |
| 连接 | connection / link / endpoint | connect|link；自定义连接=Custom endpoint、models.dev 探测语境（登记例外） |
| 组件 | widget / component | widget；兼容组件、录音和转写组件 = component（登记例外） |
| 打开 | open / opens / opened | 动词随句；「打开」= Open（菜单项） |
| 项目 | — | item(s)，不是 project |
| 输入法 | — | IME（禁 input method） |
| 上屏 | — | commit |
| 可对话 | — | Interactive（与 read-only observe 相对） |
| 覆盖 | — | 冲突按钮 Replace；动词 overwrite |

对 glossary.tsv → glossary-en.tsv 的改动：原 73 词条全部保留，其中 超级画布/回收站/
还原/彻底删除/替换/新建文件夹/外观/底栏/通知/登录/文字控制台/AI 工作台/侧边助手/
定时提醒/播报/组件/固定/候选词/密钥/连接测试/观察连接/估算值/指针 等词条补充语境与
禁用词说明；新增词条见文末文件行数（中文侧新增：任务栏、恢复、提醒、快捷键、记忆、
声音、音频、网络、光标、选区、时间、连接、语音、退出、观察、未命名、空间、永久删除、
覆盖、文字终端、项目、目录、路径、应用、应用登记、启动服务、图形会话、工作目录、
快捷位置、剪贴板、全选、清空、跳过、版本、布局、出厂、峡湾、到期、压缩、账本、后端、
上限、转写、录音、可对话、观察席位、输入框）。

## 3. 关键裁定记录（非拍板项）

- **`已按%s%s。` → `Sorted by %s, %s.`**：zh 把排序字段与「降序/升序排列」直接拼接；
  en 字面里补 `", "`，说明符顺序不变。降序排列/升序排列 → descending order /
  ascending order。
- **`预览%s   %s` → `Preview %s   %s`**：zh 的模板名紧跟动词无空格，en 补一个空格；
  `%s` 间三个空格逐字保留。
- **`Ctrl+空格`** → `Ctrl+Space`（硬规则示例）；表格里 zh 本就带空格的 `Ctrl + A` 原样。
- **后退失败/前进失败 → Back failed / Forward failed**：两键是文件窗口工具栏回执，
  成对紧凑式使其脱离窄槽；file_browser 其余 40+ 错误保持 "Failed to X" 句式。
- **em dash 清零**：en 一律不用 —（zh 无此字符，T8/T11 挡）。
- **语态**：状态行过去式（Window moved. / Canvas order saved.）；错误句 Failed to X /
  Cannot X；全程无 please、无感叹号（R20 机械挡）。
- en 单元格沿用清单的 C 转义约定（`\"`、`\n` 两字符），生成 desktop_lang_tab.h 的脚本
  按此约定原样入 C 字符串即可。

## 4. 待拍板（附推荐）

- **D1 %lu 万像素单位**：代码传 `WALLPAPER_PICK_PIXELS/10000`（万单位，现为 3200）。
  建议列 "over %lu megapixels" 会输出 3200 MP，偏大 100 倍。现译
  `over %lu x 10,000 pixels`（数学正确、ASCII、说明符不动）。
  推荐：接受现译；若要更好观感，走代码侧改传像素或 MP（另立施工项，不在本单）。
  备选：`over %lu0,000 pixels`（32000,000，数字拼接更怪）。
- **D2 降序排列 双语境**：同一键既是排序状态行的中缀，又是排序菜单的勾选项；en 取
  `descending order`（状态行读得顺），菜单里呈小写。推荐：接受小写；
  若菜单观感优先，改 `Descending order`（状态行出现句中大写，二选一）。
- **D3 `通知 / 设置` 的 en_short = `Notices/Settings`**：按术语表启用了窄槽专用词
  Notices（斜杠两侧空格去掉以满足 1.6×）。推荐：接受；这条只出现在设置页快捷键表。
- **D4 `跟踪固定会话` en_short = `Follow session`**：为满足 1.6×（cap 19.2）丢了
  「固定」；同组另两条保留 pinned/this。推荐：接受（上下文是边栏三选一，歧义小）。

## 5. 机械自查输出（_tools/review_strings.py，最终一轮）

```
=== review_strings.py ===
rows: 896   narrow: 68   long: 29   with en_short: 90
flags: AMBIGUOUS=4, LONG=29, NARROW=68
inventory "yes" rows: 1062   unique zh keys: 896   table keys: 896
--- PASS: all checks green ---
```

## 6. 未做 / 存疑

- zh 列以清单「中文原文」列为准（它就是运行时查表键），未逐条回源码重提取；若施工前
  源码文案有新改动，按 design.md C5 流程用 `extract_strings.py` 重跑基线再对表。
- 机械检查不覆盖像素/rect 布局表现（那是 P5 的 en 一遍 + 6 屏截图的职责）；en_short 的
  1.6× 是列宽估算（CJK=2、ASCII=1），非字体像素实测。
- 「桌面 1   AI 操作台 → AI console」与「AI 工作台 → AI workbench」按原文区分保留；
  若产品想把两处统一，需 zh 侧先改文案。
- 16 条判「否」的条目（AI 提示词 1、出厂布局 JSON 模板 4、设置搜索关键词行 11）未进表。
- review_strings.py 的 T19 术语检查只作用于 en（en_short 豁免，窄槽允许 Notices 等
  短码）；例外子串清单在脚本 TERM 表内，与 glossary-en.tsv 的说明一一对应。
