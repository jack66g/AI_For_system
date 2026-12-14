# NOTES.md — L1 清理工具（merge_l1.py / l1_apply.py）

## 接手须知（先读这节）

- **做到哪**：两个脚本已写完、自测 90/90 全绿；对真实数据跑过合并，覆盖 266/266 全齐，
  但因存在 27 个跨路重复 id，按工单规则**未输出 l1-plan.tsv**（只输出了 plan-report.md）。
  卡点在「重复 id 消解」，需主会话/各路负责人处理后重跑合并（命令见下）。
- **已验证**（Windows 本机，2026-12-15）：
  - `python -I -B -X utf8 selftest.py` → `SUMMARY: pass=90 fail=0`（完整输出在本目录
    `selftest-output.txt`，含每条 PASS 明细；临时测试树已删除）。
  - `python -I -B -X utf8 merge_l1.py lanes master/l1 master/l1/rulings-l1.tsv master/l1/plan`
    → 硬错误 28（=重复 id 27 + 总述行 1）、警告 0、高危 1、覆盖 266/266（缺 0）、
    判定行并入 6793、lane 未到: 无；报告落在 `..\l1\plan\plan-report.md`。
- **没验证的**（本机做不到，要在构建机上做）：
  - `l1_apply.py` 的真实 `/proc` 占用检查、真实 `findmnt`、真实 `pgrep`、构建机上的
    回车符路径文件处置（Windows 的 NT 层拒绝创建含 `\r` 的文件名，自测只能验到
    「manifest 含回车路径行读入与处置不崩」）。占用命中的**逻辑**已用 junction 造的假
    /proc 验证（A4b），`hit_target` 前缀语义用单元断言验证（A4a）。
- **下一步的确切命令**（重复消解后，在 cleanup-20261214 目录下）：
  1. `python -I -B -X utf8 master/l1-tools/merge_l1.py lanes master/l1 master/l1/rulings-l1.tsv master/l1/plan`
  2. 报告结论为「覆盖完整、无硬错误」且 `master\l1\plan\l1-plan.tsv` 存在后，把
     `l1-plan.tsv` 放到构建机 manifest 旁，先 dry-run：
     `python3 -B l1_apply.py <manifest.tsv> <l1-plan.tsv> dry-run`
  3. dry-run 通过后再 `apply`。退出码约定：0=完成；1=有条目 refused/changed/failed；
     2=整体停机（预检不过或数据错位）。
- **踩过的坑**（都已修进脚本，但接手者要知道）：
  1. 三路 decide.tsv 有两种列格式：通用规则的 6 列（L1-aik-gui、L1-unknown）与
     L1-home 自加 kind 的 7 列。合并器按**表头列名**映射，两种都吃；kind 缺列时从
     manifest 补。宽容规则：行尾 target 缺省（少 1 列，仅 keep/ask 接受）、evidence
     内含制表符（多列并回 evidence），其余列错位为硬错误。
  2. `-X utf8` 下 Python 的 subprocess 默认按 UTF-8 解码子进程输出，cmd/mklink 输出
     GBK 会炸——所有 subprocess 调用都加了 `encoding="utf-8", errors="replace"`。
  3. Windows junction 的 readlink 返回 `\\?\C:\...` 前缀，`hit_target` 会剥掉再判；
     Linux /proc 无此前缀，不受影响。
  4. Windows 上 git 树内对象文件带只读位，`shutil.rmtree` 会 PermissionError——
     执行器 `do_delete` 挂了 onerror 钩子（清只读位重试），对构建机（Linux）无害。
  5. manifest 含回车路径的行有 9 行：读入一律整体读后按 `"\n"` 切分（两个脚本都是）。
  6. L1-home/coverage.txt 写的 251 行与该路当前 decide.tsv 实际行数不符（文件晚于
     coverage 更新）；合并器独立按工单口径核算覆盖，不依赖各路 coverage.txt。

## 一、merge_l1.py（Windows 上跑）

- 用法：`python -I -B -X utf8 merge_l1.py <lanes 目录> <master/l1 目录> <裁决文件> <输出目录>`
- 行为：读三路 `L1-home`、`L1-aik-gui`、`L1-unknown` 的 decide.tsv（缺哪路跳过并注明，
  可重复运行）；同一 id 多行为硬错误——列出全部重复并**不输出计划**；套用裁决文件
  （match = id 精确 / 相对家目录路径精确 / 以 `*` 结尾的路径前缀；按文件行序套用，
  后行覆盖前行；空列不改；note 追加进 evidence，未命中的裁决行警告）；核对覆盖
  （manifest 中 path 不含 `/` 的每行即 266 条 = 241 第一层 + 25 masked，恰好一行判定）；
  输出 `l1-plan.tsv`（id,path,kind,bytes,action,reason,evidence,target,lane；path 取
  manifest，masked 行保持 `<masked>`，执行器在构建机按 id 取无遮罩正本的真实路径）与
  `plan-report.md`（各 action 条目数与字节数按第一层条目汇总、ask 清单、move 清单、
  执行前实测清单、裁决套用记录、高危警示、重复并排明细）。
- 裁决文件：`..\l1\rulings-l1.tsv`（已建空表头）。验收负责人加行后重跑即可。
- 硬保护条目被判 delete/move 时合并不拦（工单未授权拦），但在报告「高危警示」节列出。

## 二、l1_apply.py（构建机上跑，Python 3.10，只用标准库）

- 用法：`python3 -B l1_apply.py <manifest.tsv> <l1-plan.tsv> dry-run|apply [家目录]`
  （家目录第 4 参数 > 环境变量 `L1_HOME` > `expanduser("~")`；工单用法为前 3 个参数，
  第 4 参数是本工单为自测加的可选项，构建机上不传即默认）。
- 硬保护（逐条 REFUSED）：规范化后不在家目录内；第一段属于 accept、
  aikernel-repo-alpha11、lt-vm、k10-evidence、aikernel-longterm（另含拼写二义的
  aikkernel-longterm，保守一并保护）；位于 aik-gui/stage/probe、
  aik-gui/freeze-build/freeze、aik-gui/evidence-20261214 之内；第一段以点开头的隐藏
  目录；文件名含 pubkey/pub.key/zhipu.key/.pem 或以 id_ 开头。move 目标同样过检，
  且目标不得落在任何待删子树内、目标已存在即拒。
- 预检（顺序）：1) pgrep 门禁/台架/构建进程非空→整体停机；2) /proc/*/cwd、/proc/*/fd/*
  与 findmnt 挂载点落在待处置路径内→整体停机；3) CHANGED（目录按清单文件数、文件按
  字节数，不一致逐条跳过；子树内含 CHANGED 的祖先条目一并跳过，防止整删吞掉已变内容）；
  4) git 工作树整删：porcelain 必须 0 行、HEAD 须为 gui-refresh-accept 祖先或被
  refs/keep/* 指着，否则整体停机；5) build-a.pid/build-b.pid 的 pid 仍活→跳过该条。
- ENG-13 落档（仅 apply、任何删除之前）：`k10-evidence/eng13-inventory-20261214-cleanup/`
  下 items.tsv（将删条目 id/path/bytes/mtime/sha256，按 id 去重追加）、第一层条目
  `ls -la -b` 存档 ls-d1-\<id\>.txt、将删文件中 >64MiB 或清单 sha256 为 `-` 的现算
  sha256 落 rehash.tsv、df 前后落 df-before.txt/df-after.txt（家目录绝对路径一律替换
  为 `~`）。dry-run 不写任何东西。
- 动作：先 move 后 delete；第一层条目按 manifest 子树字节从大到小，深层行跟随其第一层
  条目，masked 行按自身字节殿后；单条目异常记 FAILED 不中断。
- 输出：executed.tsv（id,path,action,result,detail；按轮追加，run 注释行分隔）与
  summary.txt（各 action × result 的条目数与字节数、警告、df 前后）同落 ENG-13 目录。
- 全部打印与落盘只含相对家目录路径、计数、哈希；家目录绝对路径替换为 `~`。
- 测试开关：`L1_ALLOW_MISSING_TOOLS=1` 时 pgrep/findmnt/ls 缺失降级为警告（仅自测用；
  默认缺失即整体停机，构建机上不要设）。

## 三、自测（selftest.py，Windows 本机）

- `python -I -B -X utf8 selftest.py` → pass=90 fail=0（明细见 selftest-output.txt）。
- 场景：merge 正常/重复 id 拒出计划/缺覆盖警告/6 列宽容解析/6 列 delete 硬错误/裁决三种
  match 与未命中警告；apply dry-run 树快照不变且不写 k10-evidence、硬保护五类 REFUSED、
  CHANGED 逐条跳过与嵌套传播、move 双拒绝、masked 行按 id 取 manifest 真路径、git 四态
  （干净+祖先→删、refs/keep→删、脏→停机、非祖先→停机）、pgrep 缺失停机、占用注入与
  junction 假 /proc 命中、pid 活/死两态、控制字符转义。测完临时目录删除。
- 限制：Windows NT 层拒绝创建含 `\r` 的文件名（连 `\\?\` 前缀也拒），故「名字带控制
  字符的文件」只验到清单读入与处置不崩（文件不存在按 CHANGED 跳过）；物理删除回车
  路径的能力留构建机 dry-run 验证。

## 四、真实数据合并现状与要裁决的事项

- 覆盖 266/266 全齐（L1-home 251 + L1-aik-gui 6503 行判 aik-gui 子树 + L1-unknown 45 行）。
- **卡点：27 个跨路重复 id**（工单：同一 id 多行必须为 0，故不输出计划）。已查明
  **全部是 keep/keep 的冗余确认，无 delete/move 冲突**：16 个连 reason 都一致，
  11 个仅 reason 措辞不同（home 用 fixed-path/never-delete，unknown 用 system）。
  并排明细在 `..\l1\plan\plan-report.md` 的「重复并排明细」节。
  **要裁决**：由各路负责人删自己路里的副本行（建议 L1-unknown 删与 L1-home 重复的 27 行，
  保留其独有的 18 行），或授权合并器把「action/target 完全一致的重复」降为警告放行——
  后者偏离工单字面，未获授权前合并器保持拒绝。
- **高危 1 条**：L1-home 判 `id=64 .b7-2-gen`（隐藏目录）为 delete——执行器硬保护按工单
  「第一段以点开头的隐藏目录」任何情况下拒绝。**要裁决**：把该条裁决改回 keep/ask，
  或主会话确认硬保护例外（改动硬保护清单超出本工单边界，未做）。
- **工单硬保护列表笔误**：列表里 aikernel-longterm 写了两遍。我按工单字面取其一，并
  **保守加入了拼写二义的 `aikkernel-longterm`**（_COMMON-L1.md 里判定为 keep 的条目）。
  如认为不该保护它，从 l1_apply.py 的 PROTECTED_TOPS 去掉即可。
- 裁决语义（工单未明确，选了保守可预期的一种）：按裁决文件行序依次套用，后行覆盖前行，
  报告记录每次改动的前后值。
- 三路判定里 move 为 0 条；ask 5 条（4 个第一层 + aik-gui 候选机目录）；各 action 汇总
  数字见 plan-report.md（注明含未消解重复，消重后重跑以重跑为准）。

## 五、交付清单

- `merge_l1.py`、`l1_apply.py`、`selftest.py`、`selftest-output.txt`（本目录，均 LF、
  无 BOM、以换行收尾）。
- `..\l1\rulings-l1.tsv`（空表头裁决文件）。
- `..\l1\plan\plan-report.md`（本轮合并报告；l1-plan.tsv 因重复 id 未输出）。
- 未改、未删任何已有文件；未连任何机器；未运行 accept\bin 下任何东西。
