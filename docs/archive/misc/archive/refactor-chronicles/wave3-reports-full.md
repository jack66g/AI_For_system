# WAVE3-REPORTS-FULL — 第三波（K 轮 #65 + occ 债 + UE + ISO 16.1）全报告编年史

> 合并说明：本卷由 DOCMERGE-T9W3（2026-11-09）将 10 份原件逐字合并而成，节序按派单指定
> 时间序 T9TAIL→OCCDEBT→SENSE→I8→I10IMPL→KAFF→KB→UE→F16→REVIEW3。
> 原文一字未改；各节之间以 `<!-- ======== SECTION i/10 | 文件名 | verbatim ======== -->` 注释行分隔。
> 原件 md5 清单与归档位置：`archive/docs-merged-20261109/T9-W3/`；合并台账：`DOCMERGE-T9W3-REPORT.md`。

## 执行摘要（13 行；数字均抄自各原文）

1. 波概况：第三波 A/B/F 三期全亲验收；出厂 ISO alpha.16.1（F 棒基线 HEAD `19c8400`）。
2. T9TAIL：T9 文案债清零——/help 动态表 /compact /shell 转真、占位零残留（repo 全树 grep「归 T9」零命中）；test_view_pty 23→27 断言；occ_tui 12 套 653 断言 ALL GREEN；差分 62/62。
3. OCCDEBT：occ 产品债三件（TUI 历史回放 / 向导异步验证 / /models 非 chat 三态标注）；occ 19 套 ALL GREEN、view_pty 38 ok/0 fail；取证 mock 52 + real 21；真 API 恰 2。
4. SENSE：遥测脱敏两道防线（aistreamd 落盘前 at-rest + apic 出网前 in-flight）五档策略×三态开关，出厂默认 off；aistreamd 10/10、apic 123 checks、aikapi 重放门 ALL GREEN（off 零字节差）。
5. I8-DATA：真实负载首份 decisions 数据集（94 注入+9 回滚，TCG 2vCPU）：内核口径命中 96%（attempts=100 hits=96）；oom/timeslice 100%、nice 方向 100%/精确 50%（限幅 Δ19）、affinity 0%（span=1 整数截断 bug）→ 建议 I-8 不扩注入面 + K 轨登记。
6. I10IMPL：I-10 outcome 回填器 as_outcome.c/h（1313+274 行）；§5 验收门单测/mock 层全过（回填 100%、Tier-A 6 旋钮×8 样本 100%、对照 10/10、delta 48 条）；出厂 OUTCOME_ENABLED=0。
7. KAFF：内核 #65 span=1 一行修（`allowed = max_t(s64, 1, span×pct/100)`）+ KUnit 新增回归；同盘 A/B：affinity 0/6→7/7（0%→100%），nice/oom/timeslice/rollback 无回归（30 HIT/0 MISS）；KUnit 7 套件 58/58。
8. KB：NETLINK EVENT 中心白名单桥（uapi 只追加枚举 3/4/5 + ai_telemetry.c 102 行尾挂 + ai_netlink.c 零改动）；affinity 补丁同步 repo + #65 v2 合体重建；KUnit 7 套件 59/59；cat3/cat4 订阅端直收 6 事件；md5 对拍 6/6 MATCH。
9. UE：T8 decisions 数据源接线（as_decisions，23 列 schema 零改动，DECISIONS_ENABLED 默认 0）+ I-2 采样率写口工具 procfs_write_telemetry_rate；注册表 236→237；run_all 口径换代 59→60（pass=60 fail=0）。
10. F16：ISO alpha.16.1 md5 `9381f4ef4541791fae18780164602c53`（318,656,512 B），内核 #65 v2（AI face 1015）；四阶段 7/12/52/101=172 True 全绿；回归铁门全绿（aistreamd 11 套族 / apic 123 / run_all 60/0 / 差分 62/62）。
11. F16 三处如实：I-10 §5 复跑 4/5 门（§5.2 方向一致 0 旋钮达线＝arm 时点后置读取的结构性缺陷，K 轨登记重设计）；I-8 复测修正电池 9/9=100%（另登记恒等快路径怪癖）；moat M3 因 K1A 双构证据灭失永久降级为台账断言（诚实改口）。
12. REVIEW3：再议项复审（I-2 建议激活 / I-3 已接 / I-11 维持再议）+ NETLINK EVENT 内核 glue §C 方案 A 范围界定；include 拓扑另文 INCLUDE-TOPO-DESIGN.md（不并入本卷）。
13. 波纪律：真 API 除 OCCDEBT 恰 2 外各棒均 0 或无云调用面（I8/KAFF/REVIEW3 为 qemu/只读腿）；key 零泄漏；各棒 0 commit（收口归主会话）。

## 目录

| # | 节（原件文件名） | 主题 |
|---|---|---|
| 1 | T9TAIL-REPORT.md | T9 收尾小棒：/help 与 notice 占位文案转真 |
| 2 | OCCDEBT-REPORT.md | occ 产品债批次（历史回放 + 向导异步验证 + 非 chat 标注） |
| 3 | SENSE-REDACT-REPORT.md | SENSE 遥测脱敏实施报告 |
| 4 | I8-DATA-REPORT.md | I-8 调度注入命中率数据报告 |
| 5 | I10IMPL-REPORT.md | I-10 决策闭环第 4 步 outcome 回填器实施报告 |
| 6 | KAFF-REPORT.md | ai_policy_safety span=1 截断修复（内核 #65）+ 同盘 A/B 复验 |
| 7 | KB-REPORT.md | NETLINK EVENT 中心白名单桥 + affinity 补丁同步 repo + #65 v2 重建 |
| 8 | UE-REPORT.md | T8 decisions 数据源接线 + I-2 采样率写口工具面 |
| 9 | F16-REPORT.md | F 棒收官：ISO alpha.16.1 + I-10 §5 复跑 + I-8 复测 |
| 10 | REVIEW3-REPORT.md | 再议项复审（§A）+ NETLINK EVENT 内核 glue 范围界定（§C） |

---


<!-- ======== SECTION 1/10 | T9TAIL-REPORT.md | verbatim ======== -->

# T9TAIL-REPORT — T9 收尾小棒：/help 与 notice 占位文案转真

> 2026-11-09 · 执行台账见 `T9TAIL-PROGRESS.md`。
> 背景：T9d/T9e 已把 `/compact`（occ_ac_compact_now 四层前置门）与
> `/shell`（退屏 fork bash、exit 返回重建 view）接真并取证，但 occ_tui
> 侧 /help 动态表仍写「/compact (归 T9d) /shell (归 T9e)」——功能在、
> 文案说没有，违反诚实原则。本棒修正，T9 文案债清零。

## 1. 结论一览

| 交付 | 状态 | 关键证据 |
|---|---|---|
| /help 动态表转真 | **达成** | commands 行 `/compact /shell` 并入 `(live)` 组；新增两行语义：`/compact: 手动触发 autocondense 换窗——历史折叠为摘要、token 账本重置为新基线（需 OCC_AC=on、turn 空闲、已有会话）`、`/shell: 临时退到 bash，exit 返回 occ（turn 运行中拒绝）`——与 occ.c 实现/T9E 取证逐条对齐 |
| 占位字样零残留 | **达成** | repo 全树 `grep -rn '归 T9'`（c/h/sh/py）**零命中**；occ.c 侧 notice T9E 已接真，本棒核实无第二处 |
| 文案与行为对齐（宁缺勿错） | **达成** | 无参数列可同步（两命令均无参）；/compact 不写摘要字数（occ_core 禁改、digest_chars 不回传——T9E 诚实边界沿用）；keys 行不虚构逐动作键位（c3 动态 exit+leader 口径沿用）；help 缓冲 640→800B（新文案最坏 ~720B 实测核算，防 keys 行截断） |
| 测试 | **达成** | test_view_pty 23→**27 断言**（场景 I：真 pty 子进程 `/help\r` 全链，`autocondense`/`bash` 双正向 + 占位串字节级负向 + rc 门）；既有断言零改动（核查确认无旧占位断言需更新） |
| 回归门 | **全绿** | occ 全套 ALL GREEN · occ_tui **12 套 653 断言** ALL GREEN · p-smoke 10/10 · 差分 **62/62 RC=0**（收尾统一跑，occ_llm 冻结向量与本棒正交）· 非 tty rc=2/0 字节 |
| 纪律 | **全守** | 真 API **0** 次；key 零涉；0 commit（HEAD 仍 `4313b8b`）；staging↔L1 md5 双文件全等；构建产物清场（porcelain 仅两 M 文件）；禁改集（occ_core/occ_llm/occ_tools/c1 四件套/autocondense/aistreamd）零触碰；I-10 并行构建全程 flock `/tmp/aik-build.lock` |

## 2. 产物清单

```
L1 repo  agent/ai/occ/occ_tui/tui_view.c            md5 84696ec35c8671feea5b5798623b4cda  (+11/−3 行)
         agent/ai/occ/occ_tui/tests/test_view_pty.c md5 459041a7b50aa1f31de78e90aa03a52c  (+26 行，0 删)
staging  work/refactor/_t9tail_stage/{tui_view.c, test_view_pty.c}  md5 与 L1 全等
台账     work/refactor/T9TAIL-PROGRESS.md · T9TAIL-REPORT.md（本件）
日志     L1 /tmp/t9tail-occ-test.log（occ 全套，收尾未清可复查）
```

## 3. 语义对齐账（/help 文案 ← occ.c 实现，逐条）

| 文案要素 | occ.c 实现（T9E 交付） | 对齐 |
|---|---|---|
| 手动触发/换窗 | occ_ac_compact_now（force 跳 check/judge，report→begin→digest→commit→换窗） | ✅ |
| 历史折叠为摘要 | 成功路径 DB 双证：旧消息 reverted=1 + 〈会话摘要〉system 注记（t9e 取证 13/13） | ✅ |
| token 账本重置为新基线 | 成功后 u_in=tokens_total、u_est=tokens_est 刷新（显示 ~ 估算口径） | ✅ |
| 需 OCC_AC=on | 前置门 1：!occ_ac_enabled → ⊙ac:off 人话拒绝 | ✅ |
| turn 空闲 | 前置门 2：worker_live → 「turn 运行中——收口后再 /compact」 | ✅ |
| 已有会话 | 前置门 3：session_id 空 → 「尚无会话（先发一条消息）」 | ✅ |
| （不写摘要字数） | digest_chars 经 tmp 拷贝不回传（occ_core 禁改） | ✅ 如实省略 |
| 临时退到 bash | fork/exec /bin/bash 继承 tty，bash 自管 termios | ✅ |
| exit 返回 occ | bash 退出 → 重建 view 续跑（qsmoke diskboot 实证） | ✅ |
| turn 运行中拒绝 | worker_live → 「Esc 中断或收口后再 /shell」 | ✅ |

## 4. 测试设计要点（诚实边界）

- 场景 I 跑在**真 pty**（posix_openpt 子进程完整 tui_view_run，mock 钩子），
  非 help 字符串单测——覆盖「/help 进 notice→wordwrap 折行→SGR 增量渲染」
  全链字节流。
- notice 折行断空格（tui_chat wrap_gitems wordwrap=1）：needle 取空格围边
  短 token（`autocondense` 12 列、`bash` 4 列）保证不被折断——T9E「长句
  不能作整串锚」教训的直接应用。
- 负向断言（占位串零出现）needle 用 UTF-8 字节拼装（`\xe5\xbd\x92 T9`）：
  既防占位复活回归，又使「grep 零残留」口径连测试源码一并严格成立。

## 5. 已知边界（如实）

- /compact 语义行 ~117 显示列，80 列下必然折行为 2-3 行（wordwrap 断空格，
  可读性无损）；侧栏 22 列布局下同。
- occ.c 内「T9e：接真…」三条实现注释保留（准确史注，非用户可见文案）。
- 四演练/run_all/qsmoke 未在本棒复跑（任务书门清单未列，归收口统一跑；
  occ 全套已含 loop/retry/revert/sink 同源覆盖）。
- 本棒 0 真调用；T5 parity 三套环境阻塞（T9E 移交项）与本棒无关，不动。


<!-- ======== SECTION 2/10 | OCCDEBT-REPORT.md | verbatim ======== -->

# OCCDEBT-REPORT — occ 产品债批次（历史回放 + 向导异步验证 + 非 chat 标注）

> 任务：偿还 T9C2-REPORT 裁定 2（TUI 不回放历史）、T9C3-REPORT
> 取舍 4（向导验证同步阻塞 ~10s）、取舍 12（/models 含非 chat 条目）。
> 台账（设计裁定 10 条 + 执行记录）：OCCDEBT-PROGRESS.md。
> 产物在 L1 `~/aikernel-repo-alpha11/agent/ai/occ/`（HEAD `e082a11`
> 零 commit）；宿主 stage `_occdebt_stage/`（md5 14/14 全等）。

## 0. 硬门达成（先给结论）

| 门 | 结果 |
|---|---|
| occ 全套（`make clean all test`，19 套含新 test_replay51） | **ALL GREEN**（末行 `a1+a2+a3+b1+b2+c2+c3+d1+debt`；真诊断 0） |
| occ_tui 全套（`make clean test`，12 套） | **ALL GREEN**；test_view_pty **38 ok/0 fail**（T9tail 基线 27 断言零改动 + J/K/L 新 11 断言） |
| `make p-smoke`（mock 端到端） | **10/10 ALL GREEN** |
| 四演练 recover/interrupt/retry/durable | **FAIL=0 ×4 ALL GREEN** |
| 非 tty 入口 | **rc=2、stdout 0 字节、stderr 人话** |
| headless 铁门 test_sink（终态单独复跑） | **15 ok/0 fail** |
| 差分 diff_run.py（收尾统一跑，最终二进制） | **62/62（40+16+6，fail=0）** |
| run_all.sh（收尾统一跑，最终二进制） | **59/59 ALL PASS** |
| 取证 mock 相（真 occ 二进制 + pty 字节断言） | **52 ok / 0 fail** |
| 取证 real 相 | **21 ok / 0 fail** |
| 真 API 调用 | **恰 2**（t3-proxy reqs 落盘 delta=2 地面真值） |
| key 泄漏 | **零命中**（mask 渲染 + 归档 `sk-<hex20+>` 防泄漏闸 + 报告零 key） |
| 残留 | mock/t3-proxy 进程 0；/tmp 夹具清；HEAD 零 commit |

## 1. 交付物

| 文件 | 性质 |
|---|---|
| `occ_core/occ_replay.h`/`replay.c` | 新增：回放规划器（纯函数，~230 行） |
| `occ_llm/occ_registry.h`/`registry.c` | 改：`is_chat` 三态位（1=chat/0=非对话/-1 未知）+ `occ_reg_nonchat_by_id` |
| `occ_tui/tui_view.h`/`.c` | 改：HIST_USER/HIST_SEP/HIST_BEGIN/HIST_CLEAR/ASYNC_RESULT 五事件 + `on_async_result` 钩子 + `tui_view_set_busy` |
| `occ_tui/tui_overlay.h`/`.c` | 改：busy 态状态行 spinner 前缀（输入/列表两态，自走帧） |
| `occ_tui/tui_keymap.c` | 改：`model.nonchat`=ctrl+t（OVERLAY ctx） |
| `occ.c` | 改：`app_replay_session` + 向导验证 worker 化 + /models 过滤/标注/切换 |
| `tests/test_replay.c` | 新增 51 断言（纯规划 9 组 + mock db 夹具端到端） |
| `tests/test_registry.c` | 扩 21 断言（分类器边界 14 + 三态传播 7） |
| `occ_tui/tests/test_view_pty.c` | 扩 J/K/L 三场景（27→38 断言）+ harness 双注入点/Esc 分写 |
| `Makefile` | +replay.c、+test_replay（规则/循环/末行） |
| `~/aik-k2a/tui_debt_evi.py` + 归档 6 份 | 取证（终版 mock 52/0 + real 21/0；中间调试档留档） |

## 2. 交付物 1：TUI 历史回放（偿还 T9C2 裁定 2）

**语义**：进屏与 `/sessions` 切换会话时，从 durable SQLite 读当前会话
消息，按 OCD §1.3 尾部挂载语义渲染进 scrollback——渲染与 live 完全
同路（事件走既有队列，drain 端零新渲染代码）。

- **规划器**（occ_core/replay.c，纯函数可单测）：尾部行预算圈定
  （`OCC_REPLAY_LINES` 缺省 200 可配、0=禁；72 列估算口径）；超出打
  「⋯ 更早 N 条消息未回放（尾部 X 行挂载）」分隔行；最新一条可见消息
  无条件纳入（尾部保底）。`reverted=1`（/undo 隐藏）与 system 注记
  不回放也**不计入** N（对用户不可见不冒充历史）；role='tool' 折叠进
  所属调用的 TOOL_END（结果摘要=tool 行文本、rc=occ_toolcall 行；
  无记录=✗「(结果未落库)」——不谎报 ✓）；连续 [assistant,tool*] 回合
  组合并单块（与 live 一个 turn 一个块同形）。
- **渲染形态**：user 消息/assistant 正文（markdown-lite）/推理折叠
  单行（`✻ thinking… (N chars)`）/工具行 ✓✗ 全部既有形态；回放
  footer=`OCC · 回放`——DB 无时长/tok-s 数据，**不伪造** live footer
  段值。
- **触发点**：`/sessions` Enter（HIST_CLEAR 清旧转写→历史→切换通告
  走队列排在历史尾，恰成分隔）；进屏时已有当前会话（`/shell` 退屏
  往返重建 view）即回放。**首屏无会话不回放**——保持 c2「首条提交
  建新会话」语义（「进屏」按此解释，如实申报，不做 opencode
  --continue 语义扩位）。
- **live 不受影响**：回放被 `worker_live` 门挡在 turn 外；turn 运行
  中切换=会话照切（下一轮生效，c3 语义）+ 回放推迟诚实 notice（收口
  后重进 /sessions 可补）。

## 3. 交付物 2：向导验证异步化（偿还 T9C3 取舍 4）

step4 的 1-token 实测从「主线程同步阻塞 ~10s（先画验证中帧）」改为
**worker 线程 + 队列回投**：

- worker 私有 ctx 深拷贝 provider/key（`wiz_reset`/key 清零与在途调用
  无竞争）；完成后 post `TUI_VIEW_ASYNC_RESULT`（rc 0=成功 1=失败
  2=取消）→ 主循环 drain → `on_async_result` 决策 UI（成功=
  `wiz_save` 写 toml 600+切换+关面板；失败=错误人话分类留步；取消=
  留步提示）。
- **验证中帧**：`tui_view_set_busy(1)` ——①主循环按运行中口径 30fps
  常刷（修掉了 poll 无事件不醒的真 bug，见 §7-1）；②覆盖层状态行
  braille spinner 前缀自走帧（取证断言 ≥2 帧=动画活着=界面未阻塞）。
- **Esc 取消**：busy 态 dialog.close 改派 `overlay.cancel` → 置
  `wiz_cancel` + `pthread_kill(SIGINT)`（EINTR 打断阻塞读，b2 通路）
  → 以取消态收口。**取消=留步可改 key 重试——与失败路径同语义**：
  面板不关、key 输入不清，回车即重试（重试前清 `occ_interrupt_flag`
  ——llm_call 尝试前查旗标即中止，不清则重试必败；同 on_submit 口径）。
- **并发门**：turn 运行中不开验证（取消经 SIGINT 处理器置**全局**
  中断旗标会误伤在途 turn——门比修补更诚实）；验证中覆盖层全屏，
  主输入不可达，无并发提交路径。shutdown：取消+join 双保险。

## 4. 交付物 3：/models 非 chat 标注（偿还 T9C3 取舍 12）

**数据源事实**（如实）：models.dev 快照**无 modality 字段**——T9a2
裁剪器只保留 `type`（chat/decision）。任务书预想的 modality 路径落空，
降级实现为「type 位 + id 高置信特征」，且 type 位比任务书假设的更硬
（目录数据正典）：

- `occ_reg_model.is_chat` 三态：目录条目=type 位（`"chat"`→1，
  `"decision"`→0，快照实测 76 条非 chat）；toml/ollama 条目=id 特征
  表命中→0（embed/rerank/tts/whisper/speech/moderation/dall-e/
  imagen/sora/seedream/seedance/flux/sdxl/sd3/video-generate/
  transcribe），未命中→**-1 未知：不过滤不标注**（宁缺勿错）。
- **vision/guard/ocr 不入特征表**——实测快照内 vision 类 id 全部
  type=="chat"（多模态对话常见），单测钉死 `gpt-4-turbo-vision`、
  `deepseek-v4-flash-vision-exp`、`qwen3guard-gen-8b` 不得误杀。
- **/models 默认过滤** is_chat==0；**ctrl+t 切换显示全部**（OVERLAY
  ctx keymap 动作 `model.nonchat`，可覆盖改绑）；显示时 dim +
  tag「·非对话」；全空时诚实 notice（不谎报 OOM）；过滤态进程内。
- footer 缩到 80 列内含 `ctrl+t 非对话` 提示（原 footer 加提示后超
  80 列被截——实证发现并修）。

## 5. 测试与取证

- **test_replay 51 ok**：纯规划 9 组（空/单轮/推理+工具折叠/结果未
  落库/预算切割+尾部保底/极小预算/reverted 隐藏/回合组合并/est_lines
  口径锚定）+ **mock db 夹具**端到端（真 SQLite 落 user/interim
  assistant+toolCall/occ_tool_record/final assistant → occ_msg_list
  读回 → 规划断言：调用折叠 rc、单块恰一 BEGIN/END、暗号文本在列）。
- **test_registry +21**：分类器正/负边界 14（含三个「不得误杀」钉死）+
  三态位传播 7（目录 chat/decision、toml 未知/-1、toml embedding/0）。
- **pty 集成 J/K/L（任务书 ≥2，交付 3）**：J 回放渲染字节（分隔行/
  user 行/工具行 ✓ bash/`OCC · 回放` footer）；K 向导异步（busy
  spinner 帧字节 + Esc 取消留步 + **mask 断言：明文 key 不得进字节
  流** + 收口退出）；L 非对话（默认隐藏缺席断言 + ctrl+t 后条目与
  「·非对话」标注字节）。harness 升级：`run_scenario` 双中途注入点
  + Esc 首字节分写（Esc 与后续键同批会被 c1 解析成 Alt+键——c3
  取证教训 #8 在永久回归里钉死）。
- **取证（真 occ 二进制，`~/aik-k2a/`）**：
  - mock 相 `tui-debt-mock-20261109-140057.bin`（26955B）**52 ok/
    0 fail**：headless 真落库种子（S1 两短轮/S2 长中短三轮）→
    /sessions 切 S1 回放（标记甲一/甲二 + mock 回复原文 + `OCC ·
    回放`；切前深位标记缺席断言——侧栏标题窗不泄漏）→ 切 S2
    （预算 20：分隔行「⋯ 更早」+ 早问标记缺席 + 尾轮在列）→ 回放后
    直播（流式 + tok/s，live 不受影响）→ /models 非对话三相 →
    向导慢 mock 全链（验证中 + spinner 多帧 + 取消留步 + 原 key
    重试 + `1-token 实测通过` + toml 落盘 600 断言）。
  - real 相 `tui-debt-real-20261109-140135.bin`（14207B）**21 ok/
    0 fail**：mock 种子会话 → 切换回放（`OCC · 回放` 进真字节流）→
    向导真验证（call#1）→ 回放后真对话「只回复四个字：DEBT完成」
    （call#2，回复+tok/s）→ 干净退出。

## 6. 回归门（全绿；§0 表）

差分 62/62 与 run_all 59/59 为**收尾统一跑**（协调口径），于最终
二进制（clean 重建后）上执行。

## 7. 写码/联调期修掉的缺陷（6 处，4 处真产品 bug）

1. **busy 态主循环 poll 不醒（真 bug，取证抓到）**：帧门消费
   dirty 后 poll timeout=-1——无事件到达即永久睡（spinner 只动两帧
   即僵，同步阻塞的隐性残影）。修：busy 与 dirty 同参计算 poll
   超时（30fps 常醒）。
2. **HIST_CLEAR 清掉切换通告（真 bug）**：通告直写 chat、CLEAR 走
   队列后到——切完屏通告被自己的清屏吃掉。修：通告改走队列排在
   回放事件之后（落在历史尾部恰成分隔）。
3. **footer 超宽截断（真缺口）**：/models footer 加 ctrl+t 提示后
   超 80 列，提示段永不渲染。修：缩至 74 列内。
4. **验证重试必败（真 bug，走查发现）**：取消经 SIGINT 处理器置的
   `occ_interrupt_flag` 不清，llm_call 尝试前查旗标即中止——重试
   永远「interrupted」。修：验证启动前清旗标（on_submit 同口径）。
5. **harness：buf 跨 run 残留** → 首个 must 即刻命中上一 run 旧帧
   → 过早发送被子进程 tcsetattr(TCSAFLUSH) 冲掉（run 级清 buf）。
6. **harness：Esc+/exit 同批成 Alt+/**（c3 教训重演）→ run_scenario
   exit 首字节 Esc 分写 60ms 间隔。
   另：test_replay 自身两处堆管理 bug（free 栈数组/栈 calls 指针）
   gdb 定位修复——产品代码无辜，测试台账如实记。

## 8. 取舍清单（如实）

| # | 取舍 | 理由 |
|---|---|---|
| 1 | 首屏无会话不回放（无 --continue 语义） | 保持 c2「首条提交建新会话」；任务书「进屏」按「已有当前会话的进屏（/shell 往返）」解释并申报 |
| 2 | 行预算=72 列估算非渲染精确行数 | occ.c 侧无渲染宽度；口径稳定可单测（est_lines 锚定）；渲染差异见边界 2 |
| 3 | 回放 footer=`OCC · 回放` 不带 model/时长/tok-s | occ_message 无逐消息 model/时长列——宁可少说不可伪造 |
| 4 | turn 运行中切换=会话照切+回放推迟 | 回放事件会插进 live 块撕流；诚实 notice 可补 |
| 5 | HIST_CLEAR 连 init notices 一起清 | 切会话=整屏替换（OCD 路由语义）；主题回落通知是启动期一次性信息 |
| 6 | 验证并发门=turn 运行中拒绝验证 | 取消路径置全局中断旗标会误伤在途 turn；门比旗标修补更诚实 |
| 7 | 快照无 modality → type 位+id 特征降级 | 任务书预想字段不存在；type 是目录数据正典（更硬）；-1 未知不过滤不标注 |
| 8 | vision/guard/ocr 不入非对话特征表 | 实测快照内此类 id 全 type=="chat"；宁缺勿错（单测钉死） |
| 9 | ctrl+t 借位（OCD=variant.cycle 未实现） | overlay ctx 空闲键；keymap 覆盖文件可改绑；若实现 variant 需让位 |
| 10 | 过滤态进程内不持久化 | 显隐是浏览态非偏好；state.json 挂接留后续 |

## 9. 已知边界（诚实）

- 回放只挂载尾部一次成型；PgUp 上翻只见已推入 scrollback 的行，
  「按 60 行/批回填更早」未实现（预算外的更早消息只能重开更大会话
  看全量——headless `occ sessions` 语境）。分隔行在视口顶部时若回放
  总行数超屏会滚出首屏（取证用小预算钉住断言；PgUp 可见）。
- 行估算 72 列 vs 渲染实际列（resize 后）有偏差——预算语义稳定但
  非逐行精确（分隔行 N 为消息数，不是行数——文案如实写「N 条消息」）。
- 验证无独立超时旋钮（依赖传输层超时；Esc 取消即时响应）。
- /models 切换后选择复位（c3 取舍 8 既有行为，过滤重开同语义）。
- 中间三轮失败取证档（52→47→38→52 的调试轨迹）保留在 aik-k2a
  留档；终版两档为准。
- `OCC_REPLAY_LINES` 仅交互模式消费；headless `--session` 续接本就
  全量进上下文（a3 语义），与回放显示互不影响。

## 10. 复核指引（主会话亲验用）

```sh
# L1（均 flock 串行）：
flock /tmp/aik-build.lock make -C ~/aikernel-repo-alpha11/agent/ai/occ -j1 clean all test
  # 末行 occ unit tests (…+d1+debt): ALL GREEN（test_replay 51 ok）
make -C ~/aikernel-repo-alpha11/agent/ai/occ/occ_tui -j1 clean test   # 12 套；view_pty 38 ok
cd ~/aikernel-repo-alpha11/agent/ai/occ && make -j1 p-smoke           # 10/10
cd ~/aikernel-repo-alpha11/agent/ai/occ && make -j1 b2-drills durable-drill   # FAIL=0 ×4
cd ~/aikernel-longterm/parity/vectors/occ && python3 diff_run.py . \
    ~/aikernel-repo-alpha11/agent/ai/occ                               # 62/62（勿外套 flock）
cd ~/aikernel-repo-alpha11/agent/ai/tests && flock /tmp/aik-build.lock bash run_all.sh  # 59/59
# 取证复跑（mock 0 真调用 / real 需 t3-proxy + 真 key，预算 2）：
python3 ~/aik-k2a/tui_debt_evi.py mock    # 52 ok / 0 fail
python3 ~/aik-k2a/tui_debt_evi.py real    # 21 ok / 0 fail；reqs delta=2
# md5 对账：宿主 _occdebt_stage/occ/ 与 L1 逐文件（OCCDEBT-PROGRESS §0 清单 14 件）
```


<!-- ======== SECTION 3/10 | SENSE-REDACT-REPORT.md | verbatim ======== -->

# SENSE-REDACT-REPORT — SENSE 遥测脱敏实施报告

> 范围：`agent/ai/aistreamd/**`、`agent/ai/apic/**`（独占）。基线 `4313b8b`
> + I-10 工作区改动叠加，零 commit。设计依据（唯一）：
> `SENSE-REDACT-DESIGN.md`（先于实施落盘，主会话审定 §5 出厂默认建议）。

## 1. 一页结论

1. **两道防线落地**：产生侧 aistreamd（事件构造器内、行冻结前——管
   SME 记忆/parquet **落盘前** at-rest）+ 暴露侧 apic（api_do_sense
   utf8 解码后、limit 截断前——管 HTTP **出网前** in-flight，且覆盖其
   直读内核 procfs 的路径）。一张权威策略表（设计 §2）驱动两侧同语义
   实现，hash 公式同源、测试样例同集交叉锁定。
2. **五档策略×三态开关**：pass/hash/trunc/mask/drop（drop=键保留值置
   `-`，不静默吞字段）；`SENSE_REDACT=off|soft|strict` + 可选盐
   `SENSE_REDACT_SALT`（aistreamd conf 键 / apic model.toml 键 + env
   测试覆盖）。**出厂默认 off**（=单用户现状零字节变化；理由与备选
   否决见设计 §5，翻档时点移交主会话拍板）。
3. **decision_id 恒原样**（K3-DESIGN §K3c 审计链例外，两侧代码写死
   不可配）；未知字段**透传+计数**（aistreamd stats
   `sense_redact.unknown_pass`、apic 进程内计数）——不静默吞，
   计数>0 提示字段表待升级。
4. **能力实测**：apic 真进程 HTTP 冒烟（procshim 假树）soft/strict/off
   三态 × telemetry/status/chains 全符合设计（§4 贴响应）；aistreamd
   --check-conf/坏值拒绝/journal 行/stats 段实测。
5. **回归门全绿**：aistreamd **10/10**（9 既有+新 test_sense_redact，
   冻结 fixture 零改动=off 恒等的回归证明）；apic 2 套（api_units
   123 checks 0 fail）；`run_all.sh` **59/59**；occ 差分 **62/62**；
   T8 parquet parity **ALL PASS**；**aikapi 重放门 ALL GREEN**（rc=0，
   off 零字节差的直接证据）。desync_oversize 步的间歇失败经 **HEAD
   干净版二进制复现同率**（5 跑 2 绿 3 红 ×2 版本）定性为存量环境
   抖动，非本棒引入。
6. **残余缺口登记**（设计 §7）：内核 /proc/ai 原始文件本机直读、aikd
   Parquet 落盘、NETLINK SENSE 无权限拉取——文件集外，移交主会话。

## 2. 交付物清单（staging↔L1 md5 18/18 一致，§7）

| 文件 | 状态 | 行数/变更 | 内容 |
|---|---|---|---|
| `aistreamd/as_redact.h` | 新 | 88 | 五档/三态枚举、计数器、API（pid 列派生规则） |
| `aistreamd/as_redact.c` | 新 | 123 | FNV-1a64(salt\|0x01\|value) 引擎 + 四变换 + 计数 |
| `aistreamd/as_event.c` | 改 | +176/−28 | 14 构造器按 §2.2 表挂策略（decision_id 例外直拼；proc_id 非 uid/gid=未知键透传+计数） |
| `aistreamd/as_event.h` | 改 | 注释 | 构造器契约更新（off=纯函数恒等） |
| `aistreamd/as_conf.c/.h` | 改 | +95 | SENSE_REDACT/SENSE_REDACT_SALT 严格校验（off\|soft\|strict；盐 ≤64B 无空白） |
| `aistreamd/as_stats.c/.h` | 改 | +33 | sense_redact.* 6 键段（追加段，旧键零位移） |
| `aistreamd/aistreamd.c` | 改 | +64 | as_redact_set 装配 + journal 一行 + --check-conf + 版本 1.4 |
| `aistreamd/aistreamd.conf` | 改 | +18 | 出厂段（默认 off+三态说明+多用户翻档指引） |
| `aistreamd/Makefile` | 改 | +2 | OWN_SRCS+as_redact.c；TESTS+test_sense_redact |
| `aistreamd/tests/test_sense_redact.c` | 新 | 309 | §6 全覆盖（见 §3） |
| `apic/apiredact.h` | 新 | 69 | 档位/策略宏、计数器、api_sense_redact_text 契约 |
| `apic/apiredact.c` | 新 | 422 | 同公式引擎 + 配置解析（env>toml>off）+ telemetry/chains/decisions k=v 逐键重写 + status 定点替换（model_path:/name=）+ 透传 what dup |
| `apic/apiv2.c` | 改 | +14 | api_do_sense 挂点（off 零调用差；失败回退原文不吞 /sense） |
| `apic/apimain.c` | 改 | +13 | 非 off 启动一行 stderr（off 零输出=重放门不扰） |
| `apic/Makefile` | 改 | 1 行 | LIB_SRCS+apiredact.c（TESTS wildcard 自动收） |
| `apic/tests/test_sense_redact.c` | 新 | 362 | §6 全覆盖 + toml 配置源/坏值降级 |
| `SENSE-REDACT-{DESIGN,PROGRESS,REPORT}.md` | 新 | 本三件 | 设计/台账/报告（staging `_sense_stage/` 副本） |

## 3. 测试证据（设计 §6 逐项）

- **五档各 ≥1 精确断言**：两侧 pass 恒等 / hash=FNV 独立重算逐字符 /
  trunc `abcdef01~19` / mask `c***` 与空值 `***` / drop `-`。
- **三态**：aistreamd off=冻结基线逐字节（`[kern] proc comm
  pid=4242 comm=chrome` 等）；soft/strict 按表逐字段期望串（pid=h:…、
  comm=h:…/`-`、addr=`1***`/`-`、uevent=`/***`/`-`、nflog prefix=`D***`/
  `-` uid=h:…/`-`、model=`m***`/`-`、device soft 原样 strict=`t***`）。
  apic off=strdup 等价；soft telemetry data=`6368726f~25`；strict
  data=`-`、chains data=`4***`、model_path/name=`-`。
- **未知字段**：aistreamd proc_id what=sid → `rsid=5 esid=6` 原样 +
  unknown_pass +1；apic telemetry 行 newkey=zz → 透传 + 计数 +1。
- **前后对拍（泄漏扫描）**：soft/strict 全构造器/全文输出中
  alice/chrome/⟨ADDR-1⟩/⟨ADDR-2⟩/⟨ADDR-3⟩/DROP user-a/
  mlp-v3-alice.bin/serial42 零命中。
- **decision_id 例外**：aistreamd policy/outcome 行、apic chains
  id=4711 三态恒原样。
- **盐**：加盐/无盐 hash 不同、同盐稳定（两侧各证）。
- **pid 列（T8）**：soft 下 ev->pid=fnv 派生非零非原值、off 原值；
  as_stats 渲染 sense_redact.* 段在案。
- **配置源**：apic model.toml `[api] sense_redact="soft"` 生效、
  `"bogus"` 降级 off；aistreamd 坏值启动拒绝（line 21 报因）。

## 4. 实测冒烟记录（L1，全真进程）

**apic 真守护 + procshim 假树**（AIK_FAKE_PROC + LD_PRELOAD，敏感样例
虚构；soft 档 journal：`sense_redact=soft (exposure-side; …)`）：

- `?what=telemetry` soft：`pid=h:9efc904a95402c3a tgid=h:9efc… 
  data=6368726f~25`（原 `pid=4242 … data=6368726f6d652065786563...`）
- `?what=status` soft：`model_path: h:db78622c0175b9e6`、
  `name=h:9b8ab0d27dc4dde1`（原 `~/model.bin`/
  `mlp-v3-alice.bin`）；strict：`model_path: -`、`name=-`；其余行原字节
- `?what=chains` strict：`data=4***`，`id=4711 … executed=1` 原样
- off 三 what 逐字节=fixture 原文，且 stderr 零输出（重放门语义）
- `total_bytes` 如实计脱敏后码点（soft telemetry 117 vs off 103）

**aistreamd**：--check-conf 打印 `sense_redact=soft salt=set`；
SENSE_REDACT=bogus 与盐含空白均启动拒绝（含行号与原因）；短跑 journal
`sense_redact=soft salted (producing-side; …)`；stats 文件
sense_redact.* 6 键就位（零事件时全 0）。

## 5. 回归账（全部 2026-11-09 L1 亲跑）

| 门 | 命令/位置 | 结果 |
|---|---|---|
| aistreamd 单测 | `make test` | **10/10 PASS**（quota/ring/conf/event/sme/shutdown/hotplug/outcome/parquet/**sense_redact**） |
| apic 单测 | `make test` | **2 套**：api_units 123 checks 0 failures + sense_redact all passed |
| run_all | `bash tests/run_all.sh` | **pass=59 fail=0 ALL PASS**（/tmp/aik-runall-sense.log） |
| occ 差分 | `vectors/occ: diff_run.py`（occ make test 先行 ALL GREEN） | **62/62 pass** |
| T8 parquet parity | `vectors/parquet: run_parity.py` | **ALL PASS** |
| **aikapi 重放门** | `parity: replay_aikapi_http.py`（v1/v2/misc，勿外套 flock） | **ALL GREEN rc=0**（271 http 步含 sense_absent/sense_present 逐字节） |
| 构建 | flock /tmp/aik-build.lock make | -Wall -Wextra -Werror 零告警（两侧） |

**desync_oversize 抖动定性**：与 run_all 并行首轮 2 步失败→隔离 5 跑
2 绿 3 红→**HEAD 干净版二进制（git archive 独立构建，md5 027cb034≠本棒
7aa5e0cf）同场景 5 跑 2 绿 3 红**→存量 L1 连接 reset 竞态（客户端
ConnectionResetError 吞 400），非本棒引入；随后本棒二进制全量门一次
**ALL GREEN**。台账 §5.4 附时间戳教训（临时换二进制需 rm 强制重链）。

## 6. 红线与卫生

- **零 commit**；tracked 改动=aistreamd 9 件+apic 3 件；occ_tui 2 件
  （tui_view.c/test_view_pty.c）为 T9 并行会话产物，未触碰未回退
  （I10IMPL-REPORT §7 移交知悉项延续）。
- I-10 工作区改动（as_outcome 等）原样叠加，未回退未 commit。
- 真 API 调用 **0**（apic 冒烟为本机回环+虚构样例；无任何云/key）；
  key 零泄漏；敏感样例全部虚构。
- 内核面（AIKernel/**）、aikd、factory、occ、autocondense 零改动。
- /tmp 冒烟夹具全清（aik-red-smoke/aik-as-red-smoke/apic-head-check/
  dbg 三件）；证据日志留 /tmp（aik-runall-sense.log、gate-full.log）；
  磁盘余 9.5G 未变。apic 构建产物 untracked（与 aistreamd 惯例一致）。

## 7. staging↔L1 md5 对账（18/18 一致）

```
c39056b91c7b0e22032088eddcd7daf4  aistreamd/as_redact.c      b792e5950f8612c2df2d715dfc48e190  aistreamd/as_redact.h
64af513f676b6109dc43859c60d2f485  aistreamd/as_event.c       276437e4a5fab6bb3584ae70c823cd77  aistreamd/as_event.h
99b00888e8d763fae745e3a0d3c83998  aistreamd/as_conf.c        3e98d841bd1777a91916893601e8bd1a  aistreamd/as_conf.h
647fff916a0cedcad889b27c2e09577a  aistreamd/as_stats.c       6ced00eb69ecdedbeb43e13cba3aa3d6  aistreamd/as_stats.h
5952d3e11ba1466e2ba0e4fee8c3c88d  aistreamd/aistreamd.c      d4e6ba5e9aef6b0b64f3549122c3deab  aistreamd/aistreamd.conf
c8b2d93cf6bfc60fee8a241749964029  aistreamd/Makefile         bcc29c29e7360b8716c0062bbefa03d8  aistreamd/tests/test_sense_redact.c
a59ce9a7614ab3435ee0abdd403e9c20  apic/apiredact.c           736d23c280d0e645a043c13bccd43614  apic/apiredact.h
682d6acc2852fb0f4f6f2adfb4771f08  apic/apiv2.c               38b4250e0269bd23887abd2453908f09  apic/apimain.c
c458f00355e962f2ea975cf4bafb0ac8  apic/Makefile              5cf33b4351a2cb5e52c2cbecc8f37f6c  apic/tests/test_sense_redact.c
```

## 8. 移交清单（主会话拍板/登记）

1. **出厂默认翻档**：本棒交付 off（设计 §5 论证）；多用户立项轮拍板
   翻 soft（factory 配置位写入属 factory/**——未动，建议值：
   aistreamd.conf `SENSE_REDACT=soft` + model.toml
   `sense_redact = "soft"`，届时配 SENSE_REDACT_SALT）。
2. TASK-BOOK §12「下一波」SENSE 条目可销：调研→设计→实施→门全绿
   （登记文案建议：**已实施（2026-11-09，off 出厂默认，翻档待多用户
   立项）**）。
3. 文件集外残余（设计 §7）：内核 payload 级脱敏（K 轮候选）、aikd
   Parquet 落盘治理、NETLINK SENSE(16) 权限收紧（与 EVENT glue 同批）。
4. desync_oversize 重放步存量抖动（HEAD 复现实证）——建议台架侧加
   retry/容差或登记 L1 网络层观测（与 T9E parity 三套 ENOENT 同类
   环境层议题）。
5. per-field 规则覆盖键（SENSE_REDACT_RULES）：真实需求出现再立项。
6. apic /sense 在 soft/strict 下的 `total_bytes` 语义=脱敏后码点
   （响应 schema 未变）——消费方文档若引用旧口径需同步（aikd 只读
   /proc 原文不受影响）。


<!-- ======== SECTION 4/10 | I8-DATA-REPORT.md | verbatim ======== -->

# I-8 调度注入命中率数据报告（I8-DATA-REPORT）

> 生成：2026-11-09，I-8 数据采集智能体（只读采集，零产品代码改动，零 git commit）。
> 依据：I-TRACK-REGISTRY.md I-8 行（问题=缺真实负载下命中率证据）、I-5/I-9 行、TASK-BOOK §11/§12。
> 台架：qemu alpha.16.0（出厂 ISO md5 `2156f635…` 核对一致，#64 内核），L1 `~/aik-k2a/i8-data/`（原始数据+脚本）+ 宿主 `_i8_stage/`（镜像副本）。
> 用途：供 I-TRACK-REGISTRY I-8 行改判（是否扩内核注入面）。

## 0. 一句话结论

**真实负载下现有 4 旋钮：内核口径命中率 96%（100 决策仅 4 拒绝且全部是设计内拒绝）；读回口径 oom/timeslice 100% 生效、nice 方向性 100%/精确 50%（安全限幅 Δ19 所致，非缺陷）、affinity 0%——affinity 是「安全限幅整数截断」造成的结构性失效（bug，不是注入面缺口）。建议：维持「不扩内核注入面」，把 affinity 限幅失效登记为 K 轨一行修复；六个候选缺口（uclamp/per-task slice/weight/策略类/RT-DL/cpuset）全部没有负载侧需求证据。**

## 1. 数据源勘察（先行，如实记录口径）

| 源 | 位置（VM 内） | 本轮实测 |
|---|---|---|
| decisions 日志 | `/proc/ai/decisions`（0400 root，ring，最近在前）| 全量 100 条逐条采集；格式 `id= trig_ts= trig_evid= dec_ts= type= data=d0:…:d7 … executed= safety_clamped=`；task 旋钮 data[0]=pid data[1]=请求值（负数为 u64 补码），全局旋钮 data[0]=请求值 |
| 内核命中率口径 | `/proc/ai/latency`（decisions_total/attempts/hits + 延迟）、`/proc/ai/hitrate`（`attempts=100 hits=96 hitrate=96%`）| hits=executed>0 的决策数（ai_policy.c:173-175） |
| 因果链视图 | `/proc/ai/chains` | **空**（本会话无 heuristic 决策链；ACT 注入不产生链记录） |
| 回滚面 | `/sys/kernel/ai/policy/rollback`（写 decision_id 或 all） | 9/9 成功 |
| 控制表 | `/proc/ai/control` | timeslice 读回 `current=` 用此处；27 参数在册 |
| SENSE 面 | `GET /sense?what=sched`（8761，Bearer）| 200，pick_next 86 万次/pelt_adjust 420 万次/classify 计数在流 |
| 遥测落盘 | aistreamd（aikernel-streams.service）+ parquet `/var/lib/aikernel/telemetry/2026-11-09/` + index.parquet | 工厂默认开（W-153），本轮 live 会话真落盘；`/var/lib/aikernel/decisions/` **空**（decisions 数据源未接线，T8 遗留 qemu 轮确认仍在） |
| K3 观察期既有数据 | K3C soak 4h1m = L1 宿主 aistreamd 健康/RSS + mock 通道，**无真 decisions**；rel152/rel153 台架无 session 数据留存 | **结论：本轮之前真实负载 decisions 数据为 0 存量，本数据集是首份** |

ACT 调用面（alpha.16.0 现役唯一）：`ai` CLI 已随 T9e 出厂移除；走 HTTP `POST 127.0.0.1:8761/act`，body `{"param","value","pid","confirm":true}`，Bearer token 取 `/root/.aikernel/model.toml`。netlink ack 只含 executed/hit/ai_err（无 decision_id），decision_id 必须从 decisions ring 尾条配对——本轮用 data[0:2] 匹配，91/91 达内核注入全部配对成功。

## 2. 采集方法

- **台架**：`qemu-system-x86_64 -accel tcg -m 2048 -smp 2 -display none -serial unix:…`（qsmoke-alpha16_0 同配方；差异 1：`-smp 2`——affinity 需要 nr_cpu_ids>1，否则旋钮值域退化为 {0}；差异 2：WRK=`i8-qemu` 自建，pkill 模式只打 i8-qemu，**未碰 alpha15_3-qemu/rel152 存量**）。ISO 装机 75s 全自动（qsmoke install 同配方），盘引导真系统（systemd 起 aikernel-api/aistreamd），occ TUI `/shell\r` 逃逸到 root bash（CR 非 LF，T9E 台架结论复现）。
- **负载**（busybox sh，rootfs 无编译器——**「编译内核」负载不可行，如实以 CPU/磁盘/多进程替代**，代表性限制见 §5）：
  - `idle`（sleep 基线）、`cpu`（4×sh 纯算自旋）、`disk`（2×dd /dev/vda 裸读 48MB/轮 + 2×sha256sum 32MB 文件循环）、`mp`（6×fork-churn(ls /proc) + 6×sleep 循环 + 6×自旋）、`rt`（chrt -f 50 SCHED_FIFO 自旋——RT 边界探针）
- **注入**：每负载组对同一/次级目标 pid 依次注入 nice×6（-5/10/-15/5/19/-20）、affinity×4（1/0/1/0）、oom×4（500/-500/1000/-1000）、timeslice×5（40/80/10/60/20），另含回滚探针×2、同值重复（idem）×2、边界探针（RT nice×2、死 pid×2、越界值×3）。共 **94 次注入 + 9 次回滚**。
- **读回判定**：nice=`/proc/<pid>/stat` 字段19；affinity=`/proc/<pid>/status` Cpus_allowed_list；oom=`/proc/<pid>/oom_score_adj`；timeslice=`/proc/ai/control` current。

## 3. 数据表

### 3.1 旋钮×负载命中率（读回口径=「注入后系统真实读回==请求值」）

| 旋钮 | 负载 | 注入(达内核) | 内核 executed>0 | safety_clamp | 读回精确生效 | 读回命中率 |
|---|---|---|---|---|---|---|
| aff | idle/cpu/disk/mp | 各4 | 各4 | 各2 | **0** | **0%** |
| aff | rt | 2 | 2 | 1 | 0 | 0% |
| nice | idle/cpu/disk/mp | 各8(含idem2) | 各8 | 各3 | 各3 | 3/6=50%（方向性 6/6） |
| nice | rt | 2 | **0（拒绝）** | 0 | - | 设计内拒绝 |
| oom | 各负载 | 17+1死pid | 17 | 0 | **17** | **100%** |
| ts | idle/cpu/disk/mp | 各5 | 各5 | 0 | 各5 | **100%** |

**合计**：aff 0/18=0%；nice 12/24=50% 精确（**24/24=100% 方向性**——12 次被限幅但值仍朝请求方向移动，见 3.3）；oom 17/17=100%；ts 20/20=100%。

### 3.2 两种口径的差距（I-8 关键证据）

- **内核口径**（hits=executed>0）：`decisions_total=100 attempts=100 hits=96 hitrate=96%`；延迟 avg 1.36ms / max 28ms。
- 100 条 decisions 完全对账：91 次达内核注入 + 9 次回滚操作（回滚也产生决策记录）。4 个 miss = 2×RT 任务 nice（`rt_task()` 检查拒绝，HTTP 409，executed=0，decision 仍入 ring）+ 2×死 pid（AI_ERR_NOT_FOUND 同样 409）。**无一是非预期失败**。
- **口径差距来源**：aff 的 18 次「内核 hit」读回全部无效（9 次被限幅钳回原值 + 9 次请求值==当前值走恒等快路径）；nice 的 12 次 clamp 同理仍计 hit。**内核 hitrate 会高估真实生效约 16 个百分点（96% vs 读回综合 49/61=80%）**——I-10 outcome 回填若以 executed 为准会继承这个偏差，建议 outcome 口径文档里写明。

### 3.3 safety limiter 实测（Prompt 13 安全带，默认 max_impact=50%）

- `allowed = (max−min)×50%`（ai_policy_safety.c:64 整数除法）：
  - **nice**（span 39）→ Δ≤19：实测 10→-15 请求被钳到 -9（outcome=2, safety_clamped=1，决策可回滚），跨大步长需多决策逼近——设计行为，非缺陷。
  - **affinity**（span=1，2 CPU）→ **allowed=1×50/100=0：任何迁移请求都被钳回当前值 → affinity 旋钮在 ≤2 CPU 系统上结构性失效（0/18）**。根因是限幅算式对小 span 参数的整数截断，不是 apply 函数坏（K2 的 nice A/B、set_cpus_allowed_ptr 路径本身没变）。span≥4 的系统（4 CPU：3×50%=1）才恢复可用。
  - oom（span 2000）→ Δ≤1000：本轮值梯最大 Δ1000，未触发；ts（span 999）→ Δ≤499：未触发。
- dmesg 佐证 ts 真生效：`AIKernel: sched.timeslice 40 (0.1ms) -> base_slice 4000000 ns`。

### 3.4 边界与配套面

| 探针 | 结果 |
|---|---|
| 越界值（nice 99 / nice -21 / ts 2000） | API 层 400 拦截，decisions_total 不变（未达内核）——用户态防线在位 |
| 死 pid（nice/oom on 999999） | 409 + executed=0 + decision 入 ring——内核拒绝路径有审计 |
| RT 任务（chrt -f 50）nice | 409 + executed=0（`rt_task()` 检查）；**RT 的 affinity/oom 注入合法生效路径与普通任务一致** |
| 回滚（9 次：nice×4/oom×4/aff×1） | **9/9 rbrc=0 且读回==决策前值**（含从限幅值回滚） |
| classify 查询面 | 负载进程 pre/post 均给出分类（自旋→batch、sleep→ai_load），注入 nice 后分类可变 |
| idem 同值重复 | 第 2 次走恒等快路径 executed=1 但读回不变——「hit 但无变化」的第二来源（口径文档需列） |
| chains 视图 | 空（ACT 注入不产生因果链记录；链是 heuristic 决策的产物） |

## 4. I-8 所列缺口逐个评估（扩/不扩 + 一句证据）

| 缺口 | 建议 | 证据 |
|---|---|---|
| uclamp（util clamp） | **不扩** | 4 旋钮在真负载全部可注入可读回（除 aff 为 bug）；uclamp 收益集中在 freq/thermal 场景，本台架（TCG、无 governor 压力）与现有负载无任何 uclamp 需求信号；I-5/I-6 观察期也无此类事件 |
| per-task timeslice | **不扩** | 全局 EEVDF base slice 20/20=100% 生效且 dmesg 证实落 base_slice；nice 已经是 per-task 权重通道（EEVDF 下 weight 即 latency 尺度），方向性 100%——「per-task 影响调度」已有可用路径，无独立场景证据 |
| weight | **不扩** | nice→weight 是现成映射（-20..19 全值域可用，受 Δ19 限幅约束可多步逼近），真负载 24/24 方向生效 |
| 调度策略类 | **不扩（继续观察）** | classify 查询面在真负载正常出分类（ai_load/batch/interactive），但没有任何负载事件需要「切策略类」动作；RT 边界实验反而证明策略面被设计性保护（nice 对 RT 拒绝） |
| RT/DL 参数 | **不扩** | sense 流 `rt_admission_calls=5 dl_admission_calls=0`——RT admission 钩子罕见触发、DL 为零；单 chrt 实验已覆盖的边界按设计拒绝 |
| cpuset 归属 | **不扩 cpuset；转 K 轨修 affinity** | affinity 0/18 的根因是限幅算式 bug（span×50% 整数截断为 0），不是缺 cpuset 钩子；**修 `allowed = max(1, span×pct/100)` 一行即可让 4 旋钮在小 CPU 数系统全部可用**；扩 cpuset 是为不存在的问题加面 |

**给 I-8 行的改判输入**：「再议（缺命中率证据）」的证据缺口已补——现有 4 旋钮（修 affinity 限幅后）在真实负载下命中/生效证据充分，六个扩展缺口全部无需求证据 → 建议 I-8 维持**不扩内核注入面**，另登记 **K 轨新条目：ai_policy_safety_limit_value 小 span 参数整数截断使 sched.affinity 在 ≤3 CPU 系统失效（0/18 实测，修复=取 max(1,…) 或对 TASK 位掩码类参数豁免幅度限幅）**。

## 5. 诚实边界（样本量与代表性限制）

1. **单 VM 单会话**：94 注入 + 9 回滚 + 3 越界，全部来自一台 TCG 2vCPU/2G qemu（无 KVM；TCG 下调度行为与真机有差异，负载绝对值不可外推，命中率结论是「注入-生效链路」层面的）。
2. **负载为 busybox 模拟**：出厂 rootfs 无编译器/无内核源，「编译内核」负载不可行；CPU=sh 自旋、磁盘=vda 裸读+sha256、多进程=fork churn，覆盖调度压力形态但不含真实构建/服务负载。
3. **RT/DL 样本极小**：1 个 SCHED_FIFO 任务×2 注入；DL 零样本（admission_calls=0）。
4. **2 CPU 台架**：affinity 结论适用于 ≤3 CPU（span≤3）；4+ CPU 系统该旋钮按算式恢复可用，未实测。
5. **首份数据集**：此前 K3 观察期无任何真 decisions 存量（K3C soak 是 mock 通道健康数据），无历史可对照；结论应随 I-5/I-6 常驻观察数据积累复核。
6. decisions ring 尾部 1 条记录在 collect 文本截取时跨行损坏（100 vs 可解析 99），逐注入配对不受影响（91/91）。

## 6. 工件清单

- L1 `~/aik-k2a/i8-data/`：`i8_steps.txt`（130 条标记行=94 I8S+9 I8R+env/w/c）、`i8-hits.tsv`（逐注入判定）、`i8-summary.md`（汇总表）、`collect-full.txt`（decisions 全量+chains+latency/hitrate+control+telemetry 头+aistreamd stats/conf/parquet 目录+dmesg+sense）、`i8_run.py`/`i8-analyze.py`（驱动与分析，md5 `8c5614e7`/`5bd2a476`）、`serial-full.log`（全串口 279KB 原始证据）、battery-*.out、i8_status.txt。
- 宿主 `_i8_stage/`：上述全集镜像 + `i8-data-bundle.tar.gz`（md5 `0c57d6f9`）。
- 清理收据：`~/i8-qemu`（2.5G）已删；`alpha15_3-qemu` 在位未碰；出厂 ISO 全部在位；df 9.5G 可用。


<!-- ======== SECTION 5/10 | I10IMPL-REPORT.md | verbatim ======== -->

# I10IMPL-REPORT — I-10 决策闭环第 4 步 outcome 回填器实施报告

> 实施范围：`agent/ai/aistreamd/**`（独占）；单测/mock 层落地 + L1 实测层
> mock 树冒烟。**qemu 工厂内核真 EVENT 验证轮登记移交**（K3C §9-1 同源
> 依赖——L1 无 AIKernel 内核，/sys/kernel/ai 不在）。
> 基线：`4313b8b`，零 commit（改动全在工作区）。设计依据（唯一）：
> `I10-METRIC-DESIGN.md`。

## 1. 一页结论

1. **as_outcome.c/h 落地**（1313+274 行）：EVENT policy → decisions 反查
   （scan_max 截断）→ §3 指标表（28 行全量 C 化）命中 → 基线快照 →
   有界 pending 队 → 窗口到期重读 → 意图分类（§4.3：同向出带=SUCCESS、
   反向出带=WORSE、带内/无操作=PARTIAL、读失败=PARTIAL+delta0+meas_fail）
   → 写 `/sys/kernel/ai/policy/outcome "<id>,<outcome>,<metric_delta>"`
   → decisions 自校验 → journal 审计行 + 合成事件走既有 SME/parquet 管道。
   回填器只写 {1,2,4}——FAILED(3) 留给内核执行失败口径（§4.3 语义约定）。
2. **C3 默认关**：`OUTCOME_ENABLED=0` 出厂（aistreamd.conf 已注释明示）；
   enabled=0 时 init 零分配、tap 零开销。`OUTCOME_AUTO_ROLLBACK`（C4）
   conf 接收但**写路径不实现**（置 1 仅 journal 明示 acknowledged-not-
   active——需单独拍板，设计 §4.6/§6.4）。
3. **验收门（§5 原文）在单测/mock 层全过**：回填率 100%（mock 写口口径）、
   Tier-A 方向一致 6 旋钮×8 样本 **100%/旋钮（≥5×≥90% 门）**、无操作对照
   PARTIAL **10/10（≥80% 门）**、delta 精确一致 **48 条（≥10 门）**、
   对账 armed+skip==事件数、健壮性（洪泛丢旧/ENOENT 一次即止/SME 死端口
   下照写）。
4. **回归不回退**：aistreamd 单测 9 套（原 8+新 1）全 PASS；agent/ai
   `run_all.sh` **59/59**；occ 差分 **62/62**；T8 parquet parity ALL PASS。
5. **L1 实测层冒烟（mock 树）**：真守护 + K3c mock 通道注入 + kill -USR1
   读数——sec.audit 窗口中途 mutate 捕获为 **SUCCESS delta=-1**（方向机制
   忠实：夹具错序把 domain 灌进 data[0] 时如实判 WORSE，恰为反向验证）；
   SME 指向死端口（sme_ok=0、ring_used=11）下 4/4 outcome 照写（§5.6）。
6. **真内核 qemu 轮移交**（K3C §9-1 同源依赖）：真 EVENT decision_id 到达、
   0200 写口、decisions outcome_ts 动态映照、§5 全量原口径复跑。

## 2. 交付物清单（staging↔L1 md5 逐一相同，§8）

| 文件 | 状态 | 行数/变更 | 内容 |
|---|---|---|---|
| `aistreamd/as_outcome.h` | 新 | 274 | API/28 行表结构/19 metric kind/分类纯函数签名/mock root 钩子 |
| `aistreamd/as_outcome.c` | 新 | 1313 | §3 表、全部 reader、tap/tick/写口/自校验/合成事件 |
| `aistreamd/tests/test_outcome.c` | 新 | 1445 | §5 验收门单测/mock 层 + 降级 + T8 衔接 |
| `aistreamd/aistreamd.c` | 改 | +66 | tap 挂 on_event、tick/due 挂主循环、close 挂退出、outcome_emit 出口、--check-conf 打印、版本串 1.3 |
| `aistreamd/as_conf.c/.h` | 改 | +110 | 9 键（8 设计键 §4.5 + OUTCOME_MOCK_ROOT TEST ONLY）；严格校验（范围/绝对路径/无 ..） |
| `aistreamd/as_stats.c/.h` | 改 | +55 | outcome.* 16 计数段（旧键零位移，追加段） |
| `aistreamd/as_event.c/.h` | 改 | +22 | as_event_outcome 构造器（行格式冻结） |
| `aistreamd/Makefile` | 改 | +3 | OWN_SRCS+as_outcome.c；TESTS+test_outcome |
| `aistreamd/aistreamd.conf` | 改 | +22 | OUTCOME_* 出厂段（默认全 off；C4 注释） |
| `work/refactor/I10IMPL-{PROGRESS,REPORT}.md` | 新 | 本二件 | 台账/本报告 |

一次性夹具（不进仓库，冒烟后已删）：`/tmp/i10_inject.c`（policy 事件注入
器）、`/tmp/i10_smoke.sh`（mock 树+守护+USR1 读数全流程）；留档于宿主
staging `_i10_stage/`。

## 3. 设计对齐与诚实偏差登记

1. **conf 键名**：设计 §4.5 写 snake_case，实际 conf 文件先例为 UPPER
   （as_conf.c key_names）——按真实约定落地为 `OUTCOME_*`（映射一一对应：
   outcome_enabled→OUTCOME_ENABLED 等 8 键），文件内注释标设计 §4.5 出处。
2. **OUTCOME_MOCK_ROOT**（第 9 键，TEST ONLY）：设计未列——L1 无内核面，
   冒烟需 mock 树前缀；沿 AI_MOCK_PROTO「仅测试键 + journal 明示」先例加。
   生产恒默认 "/"（=真路径，qemu 轮零改码）。
3. **窗口最小值**：SHORT 下限 5s（设计默认 30 不变；L1 冒烟用 5s 缩时——
   语义不变，仅可测性）。
4. **match 类分类**：设计 §4.3 只给数值方向语义；确定性读回旋钮
   （affinity/freeze/signal/ws_label/qdisc）按状态迁移判（0→1=SUCCESS、
   1→0=WORSE、不动=PARTIAL）——无操作对照天然 PARTIAL（§5.3 反假阳性的
   核心机制），freeze 的 delta 报冻结期 CPU 增量 ms（§3「最干净行」口径）。
5. **sched.nice 效果指标**：taskstats cpu_delay 的标准文件同源替代
   /proc/<pid>/schedstat 第 2 列（run 等待，ns→ms）——设计 §3 行所列
   「taskstats cpu_delay_ms（aistreamd 已周期采样）」与 schedstat 同源；
   避免在回填器内重建 netlink 请求路径（K3C §5.2 采样路不动）。
6. **net.qdisc 读回**：RTM_GETQDISC 同源标准面 /sys/class/net/<dev>/qdisc
   （默认 dev=eth0，表行 key 可配）——不做 RTNL dump（设计列为可发但
   标准文件面等价且 mock 友好；per-flow 延迟缺口仍按 K 轨 §7.1）。
7. **mm.swappiness 读回**：以 /proc/ai/control current 为准（§7.8 双源
   歧义规避）——主指标按 §3 行用 PSI memory。
8. **写口格式**：`"<id>,<outcome>,<delta>\n"`（尾部换行）——内核
   ai_outcome_store 剥离后 sscanf（真 sysfs 兼容）；mock 层文件可按行解析。
9. **notfound 双来源**：arm 时 decisions 反查不到（截断/环覆盖/§7.6）与
   写口 -ENOENT（§4.4）同桶计数（journal 场景可区分），均不重试。
10. **parquet 衔接按设计 §0.5「落盘侧零改动」**：outcome/outcome_ts 列
    已在 pq_dec_row（as_parquet.h）——单测实证填充后 write_decisions
    落盘 footer num_rows=1 读回；同时回填合成事件走 telemetry 路进 T8 链
    （event→ai cat18）。decisions.parquet 的常驻生产者不在本轮（T8 读面
    边界，见 T8-REPORT §4.2「接内核决策源需 qemu」）。

## 4. 验收门证据（§5 原文 → 单测/mock 层数字）

- **§5.1 回填率 ≥90%**：单测 fill-gates armed 48 全部落写口（mock 写口
  行数=48；no write_fail）；L1 冒烟 4/4=100%。decisions outcome_ts>0 的
  精确口径属真内核面（qemu 轮）——mock 层以写口成功数对账，verify_fail=0
  （预置 outcome_ts 的静态 mock，见 §3 偏差 9 的动态移交）。
- **§5.2 方向一致 ≥5 旋钮 ≥90%（各 ≥8 次、独立重算）**：
  proc.freeze 8/8、sched.nice 8/8、mm.thp 8/8、net.nftables 8/8、
  power.wakeup 8/8、proc.signal 8/8——**6 旋钮全 100%**（期望由测试本地
  expect_num/迁移规则独立重算，读原始 mock 指标文件，不经模块代码；
  含故意反方向样本：nice r6=-90ms、thp r6=-150、actrate r6=-3000——
  模块均判 WORSE，与独立重算一致）。
- **§5.3 对照 PARTIAL ≥80%**：10 无操作注入 **10/10 PARTIAL**
  （nice/swappiness/wakeup/audit/nftables/thp/freeze(已冻结)/signal(已
  T)/affinity(已钉)/io.priority——含 noop 计数 7 + match 不动 3）。
- **§5.4 delta 一致 ≥10**：**48/48 精确一致**（速率换算 rdiv 四舍五入、
  freeze cpu-ms=(ticks 差)×1000/CLK_TCK、gauge 原差、readback 原差）。
- **§5.5 对账**：tap-paths 断言 armed(2)+skip_broadcast(1)+skip_noexec(1)
  +skip_unknown(1)+skip_reserved(1)+notfound(1)==注入事件数（7）。
- **§5.6 健壮性**：洪泛 20 注入 cap=8 → dropped=12 计数可见、filled=8、
  无崩溃无写风暴；写口 dangling symlink→ENOENT → notfound=1 一次即止、
  不计 success/partial；pid 消亡 → PARTIAL+delta=0+meas_fail（仍写口，
  如实注记）；**SME 死端口（sme_ok=0、ring_used 涨）下全部 outcome 照写**
  （L1 冒烟 + 单测 write_sme=0 路）。
- **§5.7 回滚语义**：写口唯一来源=本模块（enabled=0/停守护=零回填，
  decisions 自然回全量 outcome_ts=0）——结构保证；动态实证 qemu 轮。

## 5. L1 实测层冒烟记录（mock 树，全流程真守护）

配置：AI_MOCK_PROTO=2（K3c mock 通道）、OUTCOME_MOCK_ROOT=/tmp/i10-mock、
S 窗 5s/L 窗 30s、SME_URL=http://127.0.0.1:9（死端口）、其余流关。
事件 7 条：mm.thp(9001,L)/proc.freeze(9002)/sec.audit(9003)/
power.wakeup(9004) + sec.seccomp(reserved)/mm.thp executed=0(noexec)/
param 空(broadcast)。audit_capture 于窗口中途 1→0（sed）。

终态：armed=4 filled=4 **success=1 partial=3 worse=0**；写口
`9002,2,0 / 9003,1,-1 / 9004,2,0 / 9001,2,0`；skip 三桶各 1；
meas_fail/notfound/write_fail/dropped/noop/verify_fail 全 **0**；
sme_ok=0、ring_used=11（合成事件入环形缓冲——不阻塞写口）；SIGTERM
优雅退出、终笔 stats。kill -USR1 两轮读数（S 窗后/L 窗后）计数正确递增。

## 6. 回归账（收尾统一跑，全部 2026-11-09 L1 实跑）

| 项 | 命令/位置 | 结果 |
|---|---|---|
| aistreamd 单测 9 套 | `agent/ai/aistreamd: make test` | **9/9 PASS**（quota/ring/conf/event/sme/shutdown/hotplug/**outcome**/parquet） |
| run_all | `agent/ai: bash tests/run_all.sh` | **pass=59 fail=0 ALL PASS** |
| occ 差分 | `~/aikernel-longterm/parity/vectors/occ: python3 diff_run.py . ~/aikernel-repo-alpha11/agent/ai/occ` | **62/62 pass**（occ make test 先行 ALL GREEN，为差分建 occ_reqbuild） |
| T8 parquet parity | `~/aikernel-longterm/parity/vectors/parquet: python3 run_parity.py` | **ALL PASS** |
| 构建 | flock /tmp/aik-build.lock make | -Wall -Wextra -Werror 零告警 |

## 7. 红线与卫生

- **零 commit**；git status：本棒改动仅 `agent/ai/aistreamd/`（8 改+3 新+
  obj/tests 构建产物 untracked——与 K3C 以来构建惯例一致）。
- **occ_tui 两文件（tui_view.c、tests/test_view_pty.c）有非本棒改动**：
  mtime 09:23/09:29 早于本棒首次构建（09:52）——T9 并行会话产物；
  本棒仅在 occ 目录跑过 `make test`（构建不改源）。未触碰、未回退，如实
  登记移交主会话知悉。
- 真 API 调用 **0**（occ 差分为本地向量回放；SME 全程死端口/环形缓冲）；
  key 零泄漏；/tmp 测试数据全清（i10_*/as-oc-*/as-hp-*）；磁盘 9.5G 余。
- 一次性夹具（/tmp/i10_inject.c、i10_smoke.sh）已删，源留宿主 staging
  `_i10_stage/`（i10_inject.c、i10_smoke.sh、aistreamd/ 全量副本）。

## 8. staging↔L1 md5 对账（12/12 一致）

```
3af7eb51beb642cb9b814147bc9dac4a  as_outcome.c        0c3f7d7120cd24b69f1d0ec14e3211d2  as_outcome.h
491f0d1c16ffe2dc68a867539f802ac7  aistreamd.c         fc423bd80049bc4c545b35ebdd79496e  as_conf.c
7c0f21739233aeec2ba08e787c6335f1  as_conf.h           aaeb370aaf101bc7cdb4bc5cdd825979  as_stats.c
6ced00eb69ecdedbeb43e13cba3aa3d6  as_stats.h          08b6995cf7bce707a529aceb1aec1f60  as_event.c
b1f7c4d434ba584ab8db47c81db7ddab  as_event.h          8915d318f5cd9a26759b8d2fb690b135  Makefile
41c85d5f2f3d78bcde1f8feb49847e93  aistreamd.conf      4f3c0b3e3c9966153d74c2fef934514b  tests/test_outcome.c
```

## 9. I-TRACK-REGISTRY I-10 行更新建议（已同步写入登记册）

状态列：**再议→设计就绪→已实施（单测/mock 层；qemu 真 EVENT 验证待
K3C §9-1）**；其余列保持（C3 定级、验收口径不变——真内核轮全量复跑）。

## 10. 移交清单

1. qemu 工厂内核轮：K3C §9-1 真 EVENT 验证 → OUTCOME_ENABLED=1 演示 →
   §5 全量门原口径复跑（含 decisions outcome_ts>0 精确回填率、hitrate
   对账 attempts==armed+skip_*）。
2. Tier-B 阈值定稿（§7.5）：PSI/速率噪声带随 qemu 实测校准（现值=设计
   默认：PSI 200 厘、速率 1/s、flip gauge 0、cpufreq 1000kHz、cpuidle
   1000us——表行常量，单点可调）。
3. K 轨新增观测不变：qdisc per-flow 延迟（§7.1）、AI_EV_TCP（§7.3）、
   EVENT 载荷扩 domain/pid（§7.9）。
4. occ_tui 并行改动归属主会话知悉处置。
5. 生产开关拍板：出厂默认关维持到 qemu 演示通过（§6.4）；
   outcome_auto_rollback（C4）恒 0 待单独拍板。


<!-- ======== SECTION 6/10 | KAFF-REPORT.md | verbatim ======== -->

# KAFF 报告：ai_policy_safety span=1 截断修复（内核 #65）+ 同盘 A/B 实测复验

> 2026-11-09 · K-A 实现智能体 · 依据：I-TRACK-REGISTRY「K 轨新缺陷（2026-11-09 登记）」+ I8-DATA-REPORT §3.3
> 红线遵守：`~/linux-6.18.39`（#62 树）只读（收工复核 bzImage md5 `a667e9160b23036a859ebc8a70aae62b` 不变）；
> `~/aikernel-repo-alpha11` 零改动（收工 `git status --porcelain` **0 行**）；`~/aik-k2a` 存量未动
> （plain64 `15a49029…` 复核不变；新产物全部 #65/k65 命名）；生产 VM/.138/alpha15_3-qemu/kernels/ 未碰；
> 未 git commit；WRK `~/k65-qemu`（2.5G）用完即删（收工 df 26G avail）。
> 产物与证据：L1 `~/aik-k2a/{bzImage.plain65, System.map.plain65, plain65-build.log, patches-k65/, k65-data/}`；
> 进度台账 `KAFF-PROGRESS.md`；宿主镜像 `work/refactor/_k65_stage/`。

---

## 0. 一句话结论

**一行修复（`allowed = max_t(s64, 1, span×pct/100)`）+ 新增 KUnit 回归测试，#65 构建零门红；同盘 A/B 实测：sched.affinity 读回命中率 0/6 → 7/7（0%→100%，含往返 1/0 与双目标 pid），nice/oom/timeslice/rollback 全部无回归（30 HIT / 0 MISS），KUnit 7 套件 58/58（含新测试×2 引导全过）。I-8 读回口径回升坐实，I-TRACK K 轨行可闭。**

## 1. 修前/修后对照

### 1.1 源码（`~/linux-k2/AIKernel/core/ai_policy_safety.c` limit_value ② 幅度限制）

| | 代码 | span=1（2 CPU affinity）行为 |
|---|---|---|
| 修前（#64 及更早） | `allowed = (param_max - param_min) * (s64)pct / 100;` | 1×50/100=**0** → lo=hi=cur → 任意请求钳回当前值 → 恒等快路径返回（I-8 实测 0/18；本轮 A 侧复现 0/6） |
| **修后（#65）** | `allowed = max_t(s64, 1, (param_max - param_min) * (s64)pct / 100);` | 保底 **1** → 单步迁移放行；span≥2 数值不变（span=3→1、39→19）；`if (pct < 100)` 全幅门原样 |

注释引证 I8-DATA-REPORT §3.3（0/18 证据）；`ai_policy_safety.h:84` 公式文档同步。类型安全：全式 s64，`max_t(s64, …)` 避免宏异型比较；span=0（min==max）参数经①硬范围钳定后不受②影响（请求恒等于唯一合法值），无新增越幅面。

### 1.2 配套源码更新（同一补丁，4 文件）

| 文件 | 改动 | 目的 |
|---|---|---|
| `core/ai_policy_safety.c` | 核心一行 + 证据注释 | 修复本体 |
| `core/ai_policy_safety.h` | 公式文档行同步 | 文档不漂移 |
| `test/ai_policy_test.c` | **新增 `policy_safety_span1_test`**（span1 双向放行 / span39 大步仍钳 Δ19 / pct=100 门不变 / 全局幅度还原）+ 注册 KUNIT_CASE | K2 台架 A/B 断言同步（此前无任何断言覆盖 span=1；旧行为仅在 `ai_control_test.c` 注释里被误记为「既有设计」） |
| `test/ai_control_test.c` | 过时注释更新（旧注把 bug 写成设计） | 防后人再误读 |

补丁归档：`~/aik-k2a/patches-k65/k65-affinity-span1.patch`（107 行，4 文件，diff 基准=repo 原典；逐 hunk 人工核对仅含上述意图改动）。
**未同步 repo/overlays**（任务书铁律：仓库零改动）——验收轮需把 4 文件同步 `~/aikernel-repo-alpha11/AIKernel/` 并重算 MANIFEST（若 test/ 文件在 overlays 管辖内）。

## 2. #65 构建账

| 项 | 值 |
|---|---|
| 源树 | `~/linux-k2` 树内增量（修前树内 bzImage md5=`15a49029…`≡plain64，.config=`04973337…`≡#62 原config——与 #64 构建态逐位一致） |
| 环境 | 重建 K1A buildenv 口径：`KBUILD_BUILD_TIMESTAMP=@1775000000` `KBUILD_BUILD_USER=builder` `KBUILD_BUILD_HOST=aikbuild` `LC_ALL=C LANG=C TZ=UTC` + **`KBUILD_BUILD_VERSION=65`**（`~/aik-k2a/buildenv-k65.sh`；原 `~/aik-k1a/buildenv.sh` 已被前轮清理，按 K1A-REPORT §构建环境复原） |
| 命令 | `flock /tmp/aik-build.lock make -j8 bzImage`（后台 nohup+轮询） |
| 结果 | **rc=0**；`Kernel: arch/x86/boot/bzImage is ready  (#65)`；banner `6.18.39 (builder@aikbuild) #65 SMP PREEMPT_DYNAMIC @1775000000` |
| 门 | **GATE FAIL 0 · error 0**；仅 1 条 objtool `do_machine_check+0x3e5 … .noinstr.text`（#62/#63/#64 族同款上游既有噪声） |
| 产物 | `~/aik-k2a/bzImage.plain65` md5 **`74f319d8e95c56a2f38bb7485baa0524`**（19,489,792B）；`~/aik-k2a/System.map.plain65` md5 `3cc4eccc8f205eac393e7a23a911a850`；树内 vmlinux md5 `8d2df1870c5cc47c12ca9461c7ca78f6`（plain vmlinux 按惯例不入档——K2A 轮仅档 kasan vmlinux） |
| 日志 | `~/aik-k2a/plain65-build.log` / `plain65-build.rc` |

## 3. 实测复验（同盘 A/B，qemu alpha.16.0，-accel tcg -m 2048 **-smp 2**）

**台架**（I-8 同款）：ISO `AIKernel-0.1.0-alpha.16.0-x86_64.iso`（md5 `2156f635…` 复核不变）装机 75s 全自动 → disk.qcow2；
A 侧=装机盘 grub 引导（#64）；B 侧=**同盘** `-kernel bzImage.plain65` 直启（cmdline 镜像装机口径
`root=PARTUUID=6194cc8c-02 rw console=ttyS0 console=tty0 vga=791 ai.enabled=1 kunit.enable=0 lsm=ai,bpf`，
自 A 侧串口 `Command line:` 行取证；无 initrd——内核 virtio/ext4 内建，qsmoke contentcheck 同款手法）。
两侧同负载环境（4×sh 自旋）、同 API 通道（HTTP 8761 /act，Bearer）、同读回口径。驱动 `~/aik-k2a/k65_run.py`
（md5 `8e3c12f7…`），逐注入判定 `k65-analyze.py`。

### 3.1 主对照表（读回精确口径=注入后读回==按侧别模型期望值）

| 旋钮 | A 侧（#64，修前） | **B 侧（#65，修后）** | 判定 |
|---|---|---|---|
| **sched.affinity**（Cpus_allowed_list） | **0/6**：pre=[0-1]→post=[0-1] 六连 no-op（safety_clamped=1 与恒等 idem 交替——I-8 签名原样复现） | **7/7=100%**：0-1→**1**、1→**0**、0→**1**、1→**0**（pid 371）；0-1→**1**、1→**0**（pid 372）；0→**1**（pid 371 再证）。全部 executed=1、safety_clamped=0、dmesg `policy act 'sched.affinity' … executed=1 failed=0` ×8 | **0%→100%，修复生效** |
| sched.nice（stat 字段19） | —（I-8 基线 24/24 方向性） | **6/6 按模型**：-15 精确；-15→19 请求**钳到 4**（Δ19 限幅语义保持）；4→-20 请求**钳到 -15**；10 精确；-15→10 钳 4 后第二次 10 **精确到 10**（多决策逼近路径工作） | 无回归，限幅未失守 |
| sched.oom_score | 1/1（500 精确） | **2/2**：500、-500 精确 | 无回归 |
| sched.timeslice（control current） | 1/1（20→40） | **3/3**：40/80/10 精确；dmesg `base_slice 4000000/8000000/1000000 ns` 落地佐证 | 无回归 |
| rollback（/sys/…/rollback） | 1/1（aff 恒等回滚 rbrc=0） | **3/3 rbrc=0 且读回==决策前值**：aff（恒等档）、nice 10→12→**回 10**、oom 500→400→**回 500**（后两者为真变更回滚） | 无回归 |
| 内核口径 | — | `/proc/ai/latency: attempts=21 hits=21 hitrate=100%`；control 表 `sched.affinity … current=1` 正确跟踪 | — |
| 判定合计 | 分析器 **30 HIT / 0 MISS**（A 侧按「期望=no-op」模型判，B 侧按「期望=硬范围∩幅度钳」模型判） | | |

### 3.2 KUnit（#65 + kunit.enable=1 引导 ×2）

| 项 | 结果 |
|---|---|
| 套件 | 7/7 全绿：ai_control 13、**ai_policy 9（8 存量+新增 span1）**、ai_runtime 10、ai_telemetry 12、ai_decision 9、ai_causal 2、ai_netlink 3 = **58/58**，fail 0 skip 0（基线 57/57 +1，纯增） |
| 新测试 | `ok 6 policy_safety_span1_test` ×2 引导全过（覆盖：span1 双向单步放行、span39 大步钳 Δ19、pct=100 全幅门不变、全局幅度还原） |
| 'not ok' 排查 | 串口日志 3 处命中均为**回显命令文本**（grep 模式自匹配），真失败 0 |
| 说明 | 与 K2A 同口径：串口流有控制台交错丢行，套件摘要行以多次出现互证（两引导合并后 7 套件行齐） |

### 3.3 证据清单（L1 `~/aik-k2a/k65-data/`，MANIFEST-k65data.md5 全集 272K；宿主镜像 `_k65_stage/`）

`k65-hits.tsv`（30 行逐注入判定）· `k65-summary.md` · `aside-battery.out`/`bside-battery.out`（K65S/K65R 标记行含 decisions ring 尾条配对）· `bside-collect.out`（uname #65 + latency/hitrate + control + dmesg）· `serial-full.log`（175K 全串口原始流，含 A/B/KUnit 三段）· `install-serial.log` · `k65_status.txt`（驱动时间线）· 驱动/分析器/修复脚本 md5 在案。

## 4. 对登记行的回填建议

- **I-TRACK-REGISTRY「K 轨新缺陷」行**：可闭——修复=#65（补丁 `patches-k65/k65-affinity-span1.patch`），A/B 复验 0%→100%，KUnit 回归测试入册；遗留：repo/overlays 同步待验收轮（本任务禁改仓库）。
- **I-8 行读回口径**：affinity 0/18（2026-11-09 I-8 台架，#64）→ 7/7（本台架，#65）；I-8 报告「修复后读回口径应回升」的预判坐实。
- 正典链：`~/linux-k2` 现含 #65 源态；下一轮若出 kasan 重建，照 kasan64-fresh.sh 手法（tar 重解+apply-overlays+cp repo AIKernel 后**需先并入本 4 文件补丁**，否则重建不含修复）。

## 5. 诚实边界

1. **单 VM 单会话**：A 6 注入+2 快检、B 18 注入+3 回滚，一台 TCG 2vCPU/2G qemu（无 KVM）；负载为 4×busybox 自旋（I-8 已述「真构建负载不可行」限制同样适用）；结论层面是「注入-生效链路」因果，非统计强结论（I-8 的 0/18 是修前统计基线，本轮 A 侧 0/6 为同盘因果对照）。
2. **span=1 实测覆盖**：span=2/3（3/4 CPU）系统的 `max(1,…)` 行为由算式与 KUnit 数值断言保证，未上 4vCPU 台架直测（I-8 §5.4 同类限制）。
3. **B 侧 nice/oom/ts 注入量**为回归抽样（各 2-3 次+3 回滚），非 I-8 全电池重复；深回归靠 KUnit 58/58 与 I-8 既有 94 注入基线互证。
4. 台架小疵（已绕过，不影响数据）：grub.cfg 串口抓取被 echo 自匹配截断 → 改从引导日志 `Command line:` 取证；VM 内 busybox grep 不支持 `-a` → KUnit 汇总改从原始串口流提取。
5. repo/overlays 未同步是任务边界（禁改），非遗漏；验收轮动作已在 §4 列明。


<!-- ======== SECTION 7/10 | KB-REPORT.md | verbatim ======== -->

# KB 报告：NETLINK EVENT 中心白名单桥（glue）+ affinity 补丁同步 repo + #65 v2 重建（glue+affinity 合体）

> 2026-11-09 · K-B 实现智能体 · 依据：REVIEW3-REPORT §C（方案定稿）、KAFF-REPORT（affinity 4 文件）、I-TRACK I-4/I-9 行、K3D2-REPORT（用户侧冻结契约）
> 红线遵守：repo 零 git commit（主会话收口）；`~/linux-6.18.39`（#62 树）只读（收工 bzImage md5 `a667e916…` 不变）；plain64 `15a49029…` 复核不变；ISO `2156f635…` 不变；`ai_netlink.c` 零改动（两树 md5 `567aaba8…` 一致）；生产 VM/.138 未碰；WRK `~/kb-qemu`（2.5G）用完即删（收工 df 26G avail）；真 API 0；key 零泄漏。
> 产物：L1 `~/aik-k2a/{bzImage.plain65(v2), System.map.plain65, plain65v2-build.log, patches-k65/(两补丁), kb-data/(17 件+MANIFEST), kb-backup-pre/}`；宿主镜像 `work/refactor/_kb_stage/`；台账 `KB-PROGRESS.md`。

---

## 0. 一句话结论

**§C 方案 A 原样落地：uapi 只追加 3 枚举（3/4/5）+ ai_telemetry.c 中心白名单桥 102 行（emit_common 尾挂，单挂点双路径）+ ai_netlink.c 零改动 + 用户侧零改动。#65 v2 构建零门红；KUnit 7 套件 59/59（含新增 glue 用例与 KAFF span1）；qemu 冒烟：cat3（device probe/remove）+ cat4（CPU 上下线）双通道落地——kb-sub 订阅端直收 6 条事件（code/param 与 K3d-2 冻结契约逐字段一致），出厂 aistreamd 零改动产出 `source=ai-netlink` advisory（cpu.offline/cpu.online/device.probe/device.unprobe），K3D2 §9-1 验收口径达成。affinity 4 文件 + glue 全部同步 repo 正典（md5 对拍 6/6 MATCH）。**

## 1. glue 改动行号账（linux-k2 与 repo 同 md5，正典一致）

### 1.1 uapi `kernel-overlays/include/uapi/linux/ai_netlink.h`（两树 + 树内镜像三份同源，md5 `e7d850f3…`）

| 位置 | 改动 |
|---|---|
| :107-118 | 追加注释块（3/4/5 契约逐字写明 + 两命名空间撞号警示 K3D2 §7-4） |
| :119-121 | `AI_NL_EV_DEVICE=3` / `AI_NL_EV_CPU_HOTPLUG=4` / `AI_NL_EV_HW_ERROR=5`（只追加不重排） |
| :122 | `AI_NL_EV_MAX` 2→5 |
| MANIFEST.sha256 :60 | uapi 哈希行更新 `d68a548b…`→`280927c1…` |

### 1.2 `AIKernel/core/ai_telemetry.c`（1167→1269 行，+102）

| 位置 | 内容 |
|---|---|
| :54-57 | 两 include：`../sched/ai_sched.h`（仅取 ai_cpu_hotplug_payload 布局）、`../net/ai_netlink.h`（NETLINK=n 时为桩；ai_policy.c 同款先例） |
| :514-533 | 设计注释（白名单三行 / 尾挂语义 / #MC 上下文论证——push_event 短临界区自旋与上游 mce_log 同级先例 / 命名空间警示） |
| :535 | `ai_tel_nl_param_trunc` 截断计数器（>23B 设备名计数；导出面未加——可选议题不做，见 §5） |
| :537-547 | `ai_tel_nl_sev()`：AI_SEV_CRITICAL→ERROR / IMPORTANT→WARN / DEBUG,NORMAL→INFO |
| :549-604 | `ai_telemetry_nl_bridge()`：白名单三分支（16.01→3、01.07→4、16.03→5）+ 载荷判形打包 |
| :728-732 | **尾挂**：emit_common `local_irq_restore` 之后、`rc==AI_OK` 才调桥——emit_direct（HW_ERROR 不采样）经同一尾挂自然全量推，**无需第二挂点** |

判形规则（data_len 识别，未知形状只留 ring 不推）：
- **16.01**：`ai_device_payload`(132B)→code=action(0=probe/1=remove)、param=dev 名；`ai_platform_payload`(76B)→code=0、param=name（platform probe 同属 16.01）
- **01.07**：`ai_cpu_hotplug_payload`→code=online 位、param=cpu 号十进制
- **16.03**：**仅** `ai_hw_error_payload`(92B)→param="cpu,bank"；`ai_nmi_payload`(80B) 共享 16.03 但无消费契约——不推（诚实边界，见 §5-3）
- param 均 strscpy 入 24B 缓冲；device/platform 超长计 `ai_tel_nl_param_trunc`

### 1.3 `AIKernel/test/ai_telemetry_test.c`（+71 行）

:590-656 新增 `telemetry_nl_glue_test`（三类类型化发射经桥不炸主路径 + rate=0 同门关闭 + NMI 判形入 ring 正常）+ :33 include + :871 注册。套件 12→13。

### 1.4 零改动面（实测复核）

`AIKernel/net/ai_netlink.c` 两树 md5 `567aaba8…` 一致未动（push_event :464-523 通用面直接复用）；Kconfig 零新增（白名单只在 TELEMETRY∩NETLINK 编译单元生效，n 时静态桩）；用户侧 aistreamd/as_streams/as_event/aikd/apic/occ 零改动。

## 2. repo 正典同步（交付物 2）

| 文件 | linux-k2 md5 | repo md5（同步后） | 判定 |
|---|---|---|---|
| AIKernel/core/ai_policy_safety.c | 824ab073… | 824ab073… | MATCH |
| AIKernel/core/ai_policy_safety.h | 6727408b… | 6727408b… | MATCH |
| AIKernel/test/ai_policy_test.c | 2a9c64ee… | 2a9c64ee… | MATCH |
| AIKernel/test/ai_control_test.c | b4ce1336… | b4ce1336… | MATCH |
| AIKernel/core/ai_telemetry.c（glue） | 34319edb… | 34319edb… | MATCH |
| AIKernel/test/ai_telemetry_test.c（glue） | 1d18ef42… | 1d18ef42… | MATCH |
| kernel-overlays/…/ai_netlink.h（uapi） | e7d850f3… | e7d850f3… | MATCH（+MANIFEST 哈希行） |

同步前预检：repo 侧 ai_telemetry.c/test 与 kb-backup-pre 原典逐位一致（03988ce3/3135e1b2）——同步起点干净。收工 repo `git status` 我方 delta 恰为上述 6+2 文件（其余 occ 相关脏行系 T9E 等并行方遗留，非本方足迹，未触碰）。

## 3. #65 v2 构建（交付物 3）

| 项 | 值 |
|---|---|
| 源树 | `~/linux-k2` 增量（修前树内 bzImage=`74f319d8…`≡#65 v1；.config=`04973337…`≡#62 原config） |
| 环境 | `~/aik-k2a/buildenv-k65.sh` + 命令行注入 `KBUILD_BUILD_VERSION=65`。**诚实备注**：KAFF-REPORT §2 称该变量在 buildenv-k65.sh 内，实测脚本文件无此行（本轮按报告口径命令行补齐，banner 正确 `#65`） |
| 命令 | `flock /tmp/aik-build.lock make -j8 bzImage`（nohup+轮询） |
| 结果 | **rc=0**；`Kernel: arch/x86/boot/bzImage is ready (#65)`；banner `6.18.39 (builder@aikbuild) #65 SMP PREEMPT_DYNAMIC @1775000000` |
| 门 | **GATE FAIL 0 · error 0**；仅 1 条 objtool `do_machine_check+0x3e5 … .noinstr.text`（#62-#65 族同款上游既有噪声） |
| 产物 | `~/aik-k2a/bzImage.plain65`（覆盖式）md5 **`74f319d8…`→`f55b3a1a7c561ef7e952c12b45b69677`**（19,493,888B）；`System.map.plain65` md5 `f8cf0c1b7f276f5ddf009acc33188075`；树内 vmlinux `17e4d416…`（不入档，K2A 惯例） |
| 补丁归档 | `patches-k65/k65-netlink-event-glue.patch`（240 行 7 hunks，diff 基准=kb-backup-pre 前态）+ 存量 `k65-affinity-span1.patch` 不动；日志 `plain65v2-build.log`/`.rc` |

## 4. 验证

### 4.1 KUnit 全套（#65 v2 + kunit.enable=1 + init=/bin/sh 引导）

| 套件 | 结果 |
|---|---|
| ai_control 13 · **ai_policy 9（8+span1）** · ai_runtime 10 · **ai_telemetry 13（12+新增 glue）** · ai_decision 9 · ai_causal 2 · ai_netlink 3 | **7/7 套件全绿 = 59/59**（#65 v1 基线 58/58 +1，纯增；fail 0 skip 0） |
| 新用例 | `ok 6 telemetry_nl_glue_test` ✓；KAFF `ok 6 policy_safety_span1_test` 复跑 ✓ |
| 'not ok' | 串口全流零真命中（1 处为回显命令文本自匹配） |

### 4.2 qemu 冒烟（交付物 4 验收面，qemu alpha.16.0 TCG 2vCPU/2G 同盘直启 #65 v2）

**引导面**：`uname -a` = `6.18.39 #65 SMP PREEMPT_DYNAMIC @1775000000`；`/sys/kernel/security/lsm` = `capability,ai,bpf`（LSM ai,bpf 起）；`ai.enabled=1`、telemetry ring 2 CPU×256KB 运转；cmdline 与装机 grub 口径同构（root=PARTUUID=ce1061ef-02——**新发现**：安装器 sfdisk 每装机随机盘 id，KAFF 的 6194cc8c 是其装机值，不可硬编码，见 §5-4）。

**订阅端一（kb-sub，本轮自写静态订阅端，kb-sub.c 120 行）**：REG 后 portid=340，收到 **6 条事件，cat3+cat4 双双命中冻结契约**：

```
KBSUB-EVENT cat=4 sev=1 code=0 param=[1]   <- cpu1 下线（code=online位, param=cpu号, sev=WARN）
KBSUB-EVENT cat=4 sev=1 code=1 param=[1]   <- cpu1 上线
KBSUB-EVENT cat=3 sev=0 code=1 param=[virtio1]       <- 设备 remove（dd.c 驱动解绑）
KBSUB-EVENT cat=3 sev=0 code=1 param=[0000:00:03.0]  <- PCI 函数 remove
KBSUB-EVENT cat=3 sev=0 code=0 param=[virtio1]       <- 设备 probe（重新绑定）
KBSUB-EVENT cat=3 sev=0 code=0 param=[0000:00:03.0]  <- PCI 函数 probe
```

**订阅端二（出厂 aistreamd，零改动）**：`/var/log/aikernel/hotplug-advisories.jsonl` 新增 `source=ai-netlink` advisory：`cpu.offline`/`cpu.online`（cpu=1）+ `device.unprobe`/`device.probe`（dev=virtio1、0000:00:03.0）——即 **K3D2 §9-1 验收原文「3s 内 advisory 且 source=ai-netlink」达成**（实测 cpu.offline advisory 距注入 <1.5s，且先于 uevent 路 ~27ms 到达）。

**注入手法**（可复现，驱动 kb_run.py + 串口全流在案）：
- cat4：`echo 0/1 > /sys/devices/system/cpu/cpu1/online`（CONFIG_HOTPLUG_CPU=y；01.07 率表默认 1=全量推）
- cat3：PCI unbind/bind vdb（FAT 共享盘，安全非根盘）——**首跑被率表 1/16 默认限频挡下（设计使然，验证了 DEVICE 继承限频），写 `rate=16:94:1` 后确定性复现，事后恢复 16**（这本身构成 I-2 写口对 EVENT 推送同权生效的实测证据）
- cat5（MCE）：TCG 无法真注 #MC——未冒烟，路径由 KUnit telemetry_nl_glue_test 的 hw_error 分支覆盖（诚实边界）

**采样语义实测**：smoke4（rate=16:94:16=默认）中 unbind/bind 的 uevent advisory 21 条在案而 NETLINK 镜像 0 条——DEVICE 类 1/16 限频继承属实；smoke5（rate=1）同操作 4 条镜像全到——率表同权门属实。

## 5. 诚实边界

1. **NMI 载荷不镜像**：ai_telemetry_nmi_evt 共享 16.03 但消费面（as_streams cat5 分支）契约仅 "cpu,bank"——按形状判别只推 MCE 载荷，NMI 留遥测 ring；待消费者契约扩展后同批放开（一行 data_len 条件事）。
2. **param[24] 截断计数器无导出面**：`ai_tel_nl_param_trunc` 在位自增但未接任何读面——「EVENT 载荷扩展/全长」属任务书明列可选议题，**不做**（如实申报）。冒烟中 virtio1/0000:00:03.0 均 <24B 无截断。
3. **#MC 上下文自旋锁论证为设计判断**：push_event 的 reg 锁临界区为纳秒级 memcpy≤32 portid，#MC 打断同 CPU 持锁窗口的概率量级 1e-7/事件，且上游 mce_log 在同路径同语境已用 raw_spinlock（先例）；未做形式化证明。折衷依据 REVIEW3 §C-5 风险 2 的「低」定级。
4. **装机 PARTUUID 每次随机**：安装日志 `[6/8] 写 /etc/fstab (… cmdline PARTUUID=ce1061ef-02)` 证实；后续直启台架应从装机日志回读 PARTUUID 而非沿用旧值（本轮已栽并修复，写入教训）。
5. **qemu monitor device_add 热插未生效**（无 vdc、无内核 virtio 探测日志、无报错回显）——改用 VM 内 PCI unbind/bind 达成同类注入；monitor 路未深究（不在验收路径）。
6. **KUnit 内无 netlink socket 断言面**：push 可见性按任务书由 qemu 订阅端断言（4.2 已双路落地）；KUnit 侧覆盖「不炸主路径+率表同门+判形」。
7. kb-sub 退出汇总行被 kill 提前截断（SIGTERM 不打 summary）——事件行证据完整，无实质影响。
8. 单 VM 单会话，TCG 2vCPU；结论为链路级因果验证，非统计强度。

## 6. 登记册回填建议（主会话审定）

- **I-TRACK I-4 行**：EVENT 通道 category 3/4/5 内核侧 glue 已落地（本报告），消费面不变——建议在行内补「2026-11-09 K-B：遥测镜像 3/4/5 追加，uapi AI_NL_EV_MAX=5」。
- **I-9 / K3D2 §7 遗留「内核 glue 待议」**：可闭——01.07→EVENT 通路实测真感测（cpu.offline source=ai-netlink）。
- **K 轨可选议题**：param 全长/载荷扩展（§7.9）与 SENSE(16) 权限收紧仍为可选未做，维持原状态。

## 7. 台架工件清单（L1 `~/aik-k2a/kb-data/`，MANIFEST-kbdata.md5 全集 17 件）

`smoke-collect.out`（smoke5 全证据：KBSUB 6 事件+advisories+LSM+dmesg）· `kunit-counts.out`/`kunit-full.out`（7 套件行）· `serial-drive.log`（全串口原始流，含 install/smoke×4/kunit）· `install-serial.log` · `kb_status.txt`（驱动时间线）· `kb-sub{,.c}`/`kb_run.py`（驱动/订阅端源与静态件，md5 在案）· 各阶段 run 日志。前态备份 `~/aik-k2a/kb-backup-pre/`（5 件原典）。


<!-- ======== SECTION 8/10 | UE-REPORT.md | verbatim ======== -->

# UE-REPORT — T8 decisions 数据源接线 + I-2 采样率写口工具面（实施报告）

> 实施范围：`agent/ai/aistreamd/**`（独占）+ `agent/ai/tools/**`（独占）
> + tests/注册表锚点换代 + factory 三件套同步。**零 commit**，改动全在
> 工作区。基线 `e082a11`（SENSE 落库后）。
> 依据：T8-REPORT §7.2 遗留 + I-TRACK-REGISTRY I-2 行（REVIEW3-REPORT
> §A-1 激活）+ I8-DATA-REPORT §1（ring 格式实测口径）。

## 1. 一页结论

1. **A 件（T8 遗留接线）**：aistreamd 新增 `as_decisions.c/h`——周期
   轮询 `/proc/ai/decisions`（ring 最新在前，23 字段行解析与
   as_outcome 反查同源）→ **decision_id 单调游标去重** → T8 parquet 链
   decisions 行（`decisions/<UTC日>/decisions.parquet`，23 列 schema
   与 T8/aikd_lib **逐字段一致，零 schema 改动**）→ 每条新决策合成
   事件走既有管道（category=18/event_type=0 既有口径，**零新类**）。
   坏行跳过/id 空洞/ring 回绕（或重启）全部如实计数（stats
   decisions.* 17 键）；无内核面（L1）→ noiface_polls + journal 限频
   告警，进程不退。单测 test_decisions（mock procfs 夹具）+ L1 真守护
   冒烟（pyarrow 读回 5 行 ids=[1..5]、telemetry cat18 事件 5 行）全绿。
2. **DECISIONS_ENABLED 默认 0（我的建议+理由）**：①本仓新面出厂默认
   关的既定节奏（HOTPLUG/OUTCOME/SENSE 同款，统一收口轮拍板）；②真
   内核行为（ring 覆盖/重启 id 重置判别）L1 不可验，mock 层验证后留
   qemu/ISO 实测定夺；③翻开=factory conf 一行（factory 树非本棒文件
   集，随 ISO 棒同步）。T8 遗留里 PARQUET_ENABLED 出厂开由 W-153 在
   ISO 轮拍板——DECISIONS 同路径。
3. **B 件（I-2 工具面）**：新工具 `procfs_write_telemetry_rate`
   （gen_registry 惯例命名）——写 `/proc/ai/telemetry` 的
   `rate=cat:ev:N`；**cat:ev 枚举表（18 大类名/ev 上界）+ 默认率表
   （16.01=1/16、16.04=1/64、17.02=1/16，出处 REVIEW3-REPORT §A-1 /
   ai_telemetry.h:64-215、ai_telemetry.c:421-427）内置**；越界/未知
   cat:ev 人话报错（带类名与有效域）；**读回校验**走 /proc/ai/status
   非默认率行（四分支：一致/不一致如实报/N=1 无行=一致/18 类不在
   status 列表——内核循环只到 17 类，ai_procfs.c:112，如实注记）；
   写失败按 errno 分类（ENOENT=无内核面/EPERM=CAP 提示/EINVAL=内核
   拒收）。
4. **注册表换代（如实口径）**：主表 **236→237**、seed **247→248**
   （单件 230→231；telemetry_rate 走系统 executor，正常入 seed——
   occ 六件套排除规则不适用）、catalog 237 行、names SHA 换代
   `45ad9099…`。三方一致门：tools/ 正典 == agent/ai 顶层符号链接 ==
   factory/usr/local/share == factory/etc 全 `0b43e906…` PASS；
   tools-sandbox.json 新旧仅 generated_at 差异，按 T9E 台账裁定恢复
   原件（`3f86884a…` 不变）。测试锚点 236→237 sweep：13 文件 32 处
   （词边界，零残留，与 T9E 同口径手法）。
5. **回归门**：aistreamd **11/11**（+test_decisions）、run_all
   **60/60**（59+test_telemetry_rate）、occ 套件 ALL GREEN + 差分
   **62/62**、T8 parquet parity **ALL PASS**、audit --check PASS
   （tools=237 domains=11 seed=248）。aikapi 重放 4 全量跑：除
   misc/desync_oversize（存量 L1 连接 reset 竞态，SENSE-REDACT
   §5 已定性签名逐字一致；**换回 236 旧表对照同样红→数据无关**；
   apic git 零改动）外全绿——环境因子，非本棒引入，如实入账。
6. 真 API 调用 **0**；key 零泄漏；qemu 实测（可选加分）未做——mock
   层验收 + 真内核轮随 ISO 棒（§6 移交）。磁盘 26G 余未变。

## 2. 交付物清单（staging↔L1 md5 逐一相同，§7）

| 文件 | 状态 | 内容 |
|---|---|---|
| `aistreamd/as_decisions.c/h` | 新 | 消费面主体（~470+130 行） |
| `aistreamd/tests/test_decisions.c` | 新 | 单测 10 节（解析/游标/去重/坏行/空洞/回绕/跨日/parquet-off/noiface/容量） |
| `aistreamd/aistreamd.c` | 改 | init/tick/due/close 挂接、decisions_emit 出口、--check-conf、版本 1.5 |
| `aistreamd/as_conf.c/.h` | 改 | 6 键（DECISIONS_ENABLED/INTERVAL_SEC/SCAN_MAX/BATCH_MAX/WRITE_SME/MOCK_ROOT），严格校验 |
| `aistreamd/as_stats.c/.h` | 改 | decisions.* 17 计数段（追加，旧键零位移） |
| `aistreamd/as_event.c/.h` | 改 | as_event_decision 构造器（行格式冻结） |
| `aistreamd/as_pq_sink.c/.h` | 改 | 抽 as_pq_retain_root（telemetry+decisions 链同一保留策略；sink 行为零变化） |
| `aistreamd/aistreamd.conf` | 改 | DECISIONS_* 出厂段（默认值+理由注释） |
| `aistreamd/Makefile` | 改 | OWN_SRCS+as_decisions.c；TESTS+test_decisions（10→11） |
| `tools/telemetry_rate.c/h` | 新 | 枚举表+默认率表+parse/status_find/run（~300+90 行） |
| `tools/executor.c` | 改 | TOOL_CH_SYSFS_WRITE 按名特路由（sysctl 先例）+头注释 |
| `tools/gen_registry.py` | 改 | 工具装配+EXPECTED 237/names/SHA+SUB_MAP+seed 口径 |
| `tools/audit_capabilities.py` | 改 | EXPECTED_TOOLS 237/SEED 248/tool 231/SHA |
| `tools/{tools.json,tools.openai.json,tool_catalog.txt,sme-seed-w51.jsonl,tools_report.txt}` | 再生 | 三件套+seed+报告（§3 md5） |
| `tests/{Makefile,run_all.sh}` | 改 | TESTS+test_telemetry_rate（59→60）；SB_EXEC_SRCS/MEM_ALL_SRCS +telemetry_rate.c |
| `tests/test_telemetry_rate.c` | 新 | 单测 8 节（表冻结/parse 好坏值/status_find/run 全分支） |
| `tests/test_corpus_aliases.py` | 改 | seed 247→248、tool 230→231 |
| `tests/` 13 个 C 锚点文件 | 改 | `\b236\b`→237 共 32 处（词边界 sweep） |
| `factory/{usr/local/share/aikernel,etc/aikernel}/…` 4 件 | 改 | 三方同步（md5 见 §3） |

一次性夹具（不进仓库，跑完已删）：`/tmp/ue_dec_smoke.sh`（守护冒烟
全流程）、`/tmp/fix_{mk,mk2,anchors}.py`（Makefile/锚点 scp 补丁——
T9 教训「先写文件再 scp」的执行件）；源留宿主 staging `_ue_stage/`。

## 3. 注册表换代账目（对照 T9E B 段手法逐项）

| 项 | T9e 基线 | UE 后 | 备注 |
|---|---|---|---|
| 主表 tools.json | 236 件 `5edbde60…` | **237 件 `0b43e906…`** | +procfs_write_telemetry_rate（W1，sysfs-write 通道复用，无新通道） |
| tools.openai.json | `98485ae3…` | `55bb63c0…` | 237 条 |
| tool_catalog.txt | 236 行 `2952e46…` | 237 行 `8f5652d1…` | |
| names_sha256 | `3c6cb4bb…` | `45ad9099…` | manifest 自校验过 |
| sme-seed-w51.jsonl | 247（9+230+8）`1cf5979c…` | **248（9+231+8）`16e1311a…`** | telemetry_rate 经 executor 路由→入 seed（occ 排除规则不适用） |
| tools-sandbox.json | `3f86884a…` | `3f86884a…` **不变** | 再生后仅 generated_at 差异，恢复原件（T9E 裁定沿用） |
| audit --check | tools=236 seed=247 | **tools=237 domains=11 seed=248** | PASS |
| 三方一致 | share==etc==顶层 | **全 `0b43e906…`** | rootfs 副本随 ISO 构建（build-rootfs.sh 拷 factory/） |

**qsmoke EXPECT 属出厂面，本棒不动**：qsmoke/deskcheck 内嵌的
tools.json md5（`5edbde60…`）、236 计数、names_sha、seed 247、
api_tools_live 236 等 EXPECT 随 **ISO 棒统一换代同步**（T9E 先例：
qsmoke EXPECT 换代属 D 棒出厂面）——本棒如实登记移交。

## 4. 设计裁定与诚实偏差登记（A 件）

1. **落盘语义=REF 同名覆盖+有界累积批**：REF aikd 每轮全量读 ring
   重写 decisions.parquet（快照式，ring 滚动即丢历史）。本棒改进为
   「批保留不剪」：批内累积（按 decision_ts 有序插入、id 去重），
   每次 flush 同名覆盖重写全批——**无覆盖丢行窗口**；内存由
   DECISIONS_BATCH_MAX（默认 8192=2×ring）有界，溢出丢最旧+计数。
   初版「旧日组写后出批」被冒烟抓到晚到同日行覆盖丢行（file 5→2），
   已改并加 no-clobber 单测回归。
2. **跨日分组**：批内按 decision_ts→UTC 日（btime 换算同 telemetry
   链，as_pq_day_from_ts）连续分组各写各的日文件；日界由 ts 动态算
   （午夜竞态免疫）。
3. **回绕/重启判别（如实边界）**：可见 ring 最大 id < 游标 → 计
   rebases + journal + 游标回贴 file_max（重启后新 id 从 file_max 后
   恢复摄取；重启早期 id≤file_max 的行如实丢失不重复计）。boot 级
   精确判别（uptime/boot_id）需真内核面，**留 qemu 轮拍板**（单 boot
   内单调假设与 I8 实测一致）。
4. **T8 schema 兼容性（任务书点名写明）**：decisions 行 23 列与 T8
   writer（as_parquet pq_dec_row）/REF aikd_lib 逐字段一致，零改动；
   合成事件按**既有口径** category=18（ai_telemetry.h 18.01
   AI_EV_AI_DECISION「决策记录回写 ring」的守护侧对应物）、
   event_type=0（aistreamd 归一化行专用，与 outcome 合成事件同款）——
   **不加列、不改类型、零新类**；telemetry 9 列 schema 不变。
5. **PARQUET_ENABLED=0 时**：decisions parquet 不写（write_skipped
   计数+init 一次性 journal），合成事件照走（SME 记忆路不受影响）。
6. **坏行口径**：I8 §5.6 实测 ring 尾条跨行损坏——坏行跳过+计数，
   不重试不fatal；rows_seen 计全部行、bad_lines 为其子集。
7. **保留策略共用**：as_pq_retain_root 抽取后 telemetry+decisions
   链同一 PARQUET_MAX_GB 预算/同一布局白名单/同一当天不删口径；删除
   计数仍记 pq.retained_*（链级统一账，decisions.* 不重复计）。

## 5. B 件诚实边界

1. **N>65535 不代钳**：内核会钳 65535，但工具直接人话报错（提示显式
   写 65535）——代钳=静默改值，违反不静默降级红线。
2. **cat 18 读回盲区**：/proc/ai/status 采样率循环只列 1..17 类
   （ai_procfs.c:112）——18 类（AI 自观测）写成功以内核无 -EINVAL
   为准，工具输出如实注记（非缺陷，内核面现状）。
3. **默认表三条 vs 源常量四条**：ai_telemetry.c:114-116 有
   AI_TEL_PLATFORM_SAMPLE=16 常量但 :421-427 初始化未引用——按初始化
   代码（实际生效面）如实三条，表内注释登记。
4. **executor 路由为 10 行胶水**（arg_str+按名分派），编译覆盖由
   run_all 的 executor 链测试承担，行为面由 telemetry_rate 单测承担；
   真内核 EINVAL/EPERM 路径 L1 不可达，留 qemu 轮。
5. **risk 定级 W1**：per-(cat,ev) 观测密度调节，一条写可逆
   （rate=cat:ev:1/默认值恢复）、易失（重启即默认）、不毁已录数据
   （reset 才是 W2）——与 format（W1）同档，description 内明示
   0=丢弃语义。

## 6. 回归账（全 2026-11-09 L1 亲跑）与移交

| 门 | 命令/位置 | 结果 |
|---|---|---|
| aistreamd 单测 | `aistreamd: make test`（flock） | **11/11 PASS** |
| run_all | `agent/ai: bash tests/run_all.sh` | **pass=60 fail=0 ALL PASS**（口径换代 59→60，+test_telemetry_rate） |
| occ | `occ: make test` + `vectors/occ: diff_run.py` | ALL GREEN + **62/62 pass** |
| T8 parquet parity | `vectors/parquet: run_parity.py` | **ALL PASS** |
| aikapi 重放 | `parity: replay_aikapi_http.py`（勿外套 flock） | 4 跑 271-272 http/16 file/40 fn_probe/2 probe；唯一红 misc/desync_oversize（存量竞态签名与 SENSE-REDACT §5 逐字一致；236 旧表对照同红=数据无关；apic git 零改动）——环境因子如实入账 |
| audit --check | `tools/audit_capabilities.py --check` | **PASS**（tools=237 domains=11 seed=248） |
| 构建 | aistreamd/tools/apic -Wall -Wextra（aistreamd -Werror） | 零告警 |
| L1 冒烟 | ue_dec_smoke（真守护+mock 树+USR1+pyarrow） | decisions 5 行/telemetry cat18 5 事件/计数全对账 |

**移交清单**：
1. **qemu/ISO 棒**：DECISIONS_ENABLED=1 + telemetry_rate 真内核验证
   （/proc/ai/decisions 真数据轮询、rate 写后 telemetry_emitted 增速
   N 分之一对拍、status 读回、EINVAL/EPERM 路径）；qsmoke/deskcheck
   EXPECT 换代（§3）；factory conf 拍板 DECISIONS_ENABLED 出厂值。
2. I-TRACK-REGISTRY I-2 行更新建议：**再议→已激活（工具面+订阅者
   配套就绪；REVIEW3 §A-1 的「诊断窗口白名单+配额限流」编排属后续
   使用侧）**；T8-REPORT §7.2 遗留可标「守护侧已接线（真内核轮随
   ISO）」。
3. aikapi desync_oversize 环境竞态：SENSE-REDACT §5 移交项延续
   （本棒 4 跑+对照实验再证）。
4. K 轨候选：ai_telemetry_rate_cmd 无批量设率接口（AI 诊断窗口要
   一次调 N 类需 N 次写）——低优先，登记不动。

## 7. staging↔L1 md5 对账（20/20 源件 + 13 锚点 + 5 生成件）

```
1ac21c0f8d5dd00ae3188a071cf9245e  as_decisions.c     70ea9fe6df814eccb096363d14040260  as_decisions.h
e566987111eea116b427ce50fdd2d007  as_event.c         145dfdeb1821682360c2f33ff9efe5de  as_event.h
cba62ae793080a1dec776477c0aa4367  as_conf.c          c130cb90db225d7798b71884f4e983c7  as_conf.h
d2e90a971118ddb543c78a86223fba05  as_stats.c         4cabb0ff1c55249aabc7f8f0da2c6a1d  as_stats.h
1ac4c906d71f1e5a724761b554bb5cef  as_pq_sink.c       cf4cbcad7bcbf2f893bb0d376236b25c  as_pq_sink.h
1fc2273bb5b7abc8ae3838415e3b1f42  aistreamd.c        03c22764a58b3eaa410fb160288f353f  aistreamd.conf
bf631200124b32bd07f1013ba19204fd  Makefile(aistd)    41b00d661781dbac553caa786d9b0aa9  tests/test_decisions.c
20ca3766f77517ee1d6d459a73cd9583  telemetry_rate.c   34e3aa928485c32d9d15db822ed465ec  telemetry_rate.h
50590355751d185e1f216f0ebcd4c392  executor.c         e7ea8f7e08d04825a14dc15f70b4604b  gen_registry.py
e72b0b475d1c919088ee444929df50c6  audit_capabilities.py  997357407866b5dc2e4c99bca66f03fd  tests/test_telemetry_rate.c
生成件：tools.json 0b43e906…  openai 55bb63c0…  catalog 8f5652d1…  seed 16e1311a…（镜像 _ue_stage/tools/artifacts/）
锚点 13 件（tests_mirror/anchors/）与 L1 逐一相同；tools-sandbox.json 3f86884a… 双地不变
```

## 8. 红线与卫生

- **零 commit**；本棒 tracked 改动=aistreamd 13 件+tools 8 件+tests
  17 件+factory 4 件（§2）；occ/AIKernel/kernel-overlays 的工作区改动
  属并行会话（T9/I10 以来既有状态），未触碰未回退。
- 真 API 调用 **0**（全部本机回环/mock 通道/差分向量/临时文件）；
  key 零泄漏；敏感样例全部虚构（smoke 决策行 pid=4242 等）。
- /tmp 一次性夹具全清；证据日志留 /tmp（aik-ue-runall.log、
  ue-aikapi-replay{,2,3,4}.log、ue-occ-test.log、ue-apic-build.log）；
  磁盘 26G 余。


<!-- ======== SECTION 9/10 | F16-REPORT.md | verbatim ======== -->

# F16-REPORT — F 棒收官（ISO alpha.16.1：#65 v2 内核 + 全部新面进厂 + I-10 §5 原口径复跑 + I-8 复测）

> 2026-11-09 · 执行台账见 `F16-PROGRESS.md`（逐门实跑记录+诚实发现全录）。
> 环境：L1 `⟨USER@HOST-1⟩`（key `~/.ssh/aikernel_ed25519`），
> 仓库 `~/aikernel-repo-alpha11` HEAD `19c8400`，全程 **0 commit**（工作区 delta 仅 factory 三件）。

## 1. 结论一览

| 交付 | 状态 | 关键证据 |
|---|---|---|
| **内核换代 #64→#65 v2** | **达成** | ISO 内核 pin `f55b3a1a`（19,493,888B，banner `#65 SMP PREEMPT_DYNAMIC`）；AI face 1014→**1015**（+`ai_tel_nl_param_trunc`，桥/ sev 被 -O2 内联无独立符号）；`~/kernels/65/` 五件正典+moat-baseline-65.json；16 .ko 字节不动（contentcheck softdog 实载复证） |
| **新面进厂** | **达成** | occ `221d7c35`（/help+产品债批次）/aistreamd `dffb3248`（I-10+SENSE+decisions）/aikernel-api `3c7c40f8`（apiredact+telemetry_rate）三重编进 rootfs；注册表 237 `0b43e906`（share=etc=w7s）/names `45ad9099`/seed **248** `16e1311a`（UE 漏同步的 factory 双份 seed 本棒补齐）；conf 三键 `OUTCOME_ENABLED=0`/`SENSE_REDACT=off`/`DECISIONS_ENABLED=0`（rootfs+repo 双侧，check-conf 活体三面报出） |
| **refresh/构建/qsmoke 演化** | **达成** | `f_factory_refresh.py` RC=0（237/248/三键/anti-stale 7 新 pin 全断言）；`f-build-iso-alpha16_1.sh` 全门绿（16.1×2 拒 16.0、#65 三 pin、ELF10、check-conf 四 grep）；`qsmoke-alpha16_1.py` A161 命名空间+三修复回移+gate 一行保留+**NETLINK glue 探针门新增**（cat3/4 advisory 落盘断言，deskcheck -smp 2） |
| **MOAT GATE #65** | **达成（诚实改口）** | f-moat-gate.sh：M1/M2/M4/M5 全过；M3 K1A 证据已被清理波删除（全盘+宿主档零命中）→ 改为封存台账冻结断言并双处注明 historic not re-runnable |
| **I-10 §5 原口径复跑（K3C §9-1）** | **4/5 门过 + §5.2 如实 FAIL** | **§9-1 闭环：armed 50/50 事件零丢失**（attempts Δ50==armed+skip）；5.1 回填 **100%**（paired 49/49；armed 98%）/5.3 对照 **100%**/5.5 对账 **PASS**/5.7 关形态尾行 `outcome_ts=0` **PASS**；5.2 方向一致 **0 旋钮达线**——根因=arm 时点后置读取（意图源 control-current 与 match 基线均读到 post-execute 值，瞬时旋钮 SUCCESS 结构性不可达；mock 100% 系预置基线产物），登记 K 轨 |
| **I-8 affinity 复测** | **达成 100%** | 修正电池 **9/9=100% 读回**（8 真迁移+1 标注 idem），clamp 0/拒绝 0——#65 span-1 修复出厂形态坐实（#64 基线 0%）；首电池 7/8=88% **暴露恒等快路径怪癖**（全局 cur 同值→多掩码新目标静默 no-op，executed=1），K 轨登记 |
| **四阶段** | **全绿 0 False** | install **7/7** + diskboot **12/12** + deskcheck **52/52** + contentcheck **101/101** = **172 True**（verdict 解析器计数；52=40+12 glue 新键、101=95+6 新键分毫吻合） |
| **回归铁门** | **全绿** | aistreamd 11 套族全 PASS · apic 123 checks+sense 全过 · occ ALL GREEN（+debt）· run_all **60/0** · 差分 **62/62** · -Werror 零告警 |
| **纪律** | **全守** | 真 API **0**（≤1）；key 零泄漏；WRK `f16-qemu` 用完删（证据 9 件先档 /tmp/evidence-f16-*）；存量 ISO/快照/alpha15_3-qemu/kernels/k3e-* 零触碰；零 commit；df 25G 余 |

**ISO `AIKernel-0.1.0-alpha.16.1-x86_64.iso` md5 `9381f4ef4541791fae18780164602c53`（318,656,512 B）**

## 2. 产物清单

```
ISO   ~/AIKernel-0.1.0-alpha.16.1-x86_64.iso   md5 9381f4ef4541791fae18780164602c53  318,656,512B
      rootfs tar md5 2d72fde7c03f538444924147e41cd7c4 · grub.cfg 7128f698
      内核 #65 v2 f55b3a1a7c561ef7e952c12b45b69677 (19493888B) · initrd 60403616…（pin 原样）

L1 正典  ~/aikernel-longterm/f-src/{f_factory_refresh.py, f-build-iso-alpha16_1.sh,
         f-moat-gate.sh, f10_run.py, i8a_run.py}（t9e 原件副本同目录留档）
         ~/aikernel-longterm/qsmoke-alpha16_1.py
         ~/kernels/65/{bzImage,System.map,config-65,moat-symbols-65.txt,moat-baseline-65.json}
repo     factory/{etc/aikernel,usr/local/share/aikernel}/sme-seed.jsonl（248/16e1311a）
         factory/etc/aikernel/aistreamd.conf（+三键段）——工作区 delta 恰此三件，零 commit

出厂 pin  occ 221d7c35 · aistreamd dffb3248 · aikernel-api 3c7c40f8（三重编，strip）
         注册表 237/0b43e906 · openai 55bb63c0 · catalog 8f5652d1 · seed 248/16e1311a
         names_sha 45ad9099… · channels 27 · risk R101/W1 58/W2 77 · conf md5 f8791e15
         其余（aikd/sandbox/desktopd/tls-gw/ac 三件/软狗/模块）与 16.0 逐字节同 pin

证据     /tmp/evidence-f16-{qs-install,qs-diskboot,qs-deskcheck,qs-contentcheck,
         iso-build,i10-run,i8a-run2,regress,serial-drive,serial-i10,serial-i8a}.log
         I-10/I-8 分析输出在 /tmp/f16-i10-run.log、f16-i8a-run2.log 尾部（f10/i8a analyze）
宿主     work/refactor/_f_stage/（全部脚本+t9e 原件）· 本报告+台账
```

## 3. I-10 §5 复跑账目（原口径三门 + 全门）

| 门 | 原口径 | 实测 | 判定 |
|---|---|---|---|
| 回填率 | ≥90%（outcome_ts>0 / executed>0¶非空） | **49/49=100%**（paired；armed 49/50=98%） | ✅ |
| 方向一致 | ≥5 Tier-A 旋钮各 ≥8 次 ≥90% | **0 旋钮达线**（freeze 1/8、signal 4/8、affinity 0/8、nice 0/8、ws_label 不可判） | ❌ 如实 |
| 对照 PARTIAL | 无操作对照 ≥80% | **10/10=100%** | ✅ |
| hitrate 对账 | attempts Δ == armed+skip_*（±1%） | 50 == 50+0 | ✅ |
| 关形态回滚 | 停/outcome=0 → outcome_ts 全回 0 | 会话还原 0+重启后新 decision `outcome_ts=0`（尾行 id=51 亲证）；出厂镜像三键断言在 contentcheck | ✅ |

§5.2 FAIL 根因（全证据在案，F16-PROGRESS §2-1）：数值类意图源与 match 基线均在 arm
时点读**后置**状态（内核 execute→EVENT→arm 顺序不可逆），瞬时旋钮 SUCCESS 结构性不可达；
唯一 SUCCESS 通道是异步落地效应（SIGSTOP 投递竞速 4/8）。mock 层 §5 100% 源于预置基线。
**这不是本棒电池设计错误**（freeze/signal 终态 T、nice delta 38 秒级、affinity 9/9 可迁
——原始指标源全部真实动了；是模块 arm 语义与生产时序的错配）。

## 4. 诚实边界与移交

1. **§5.2 生产口径 FAIL**：需重设计（基线取 decision pre 值/rollback 快照，或 pre-execute
   arm）——K 轨候选，随 §2-2/§2-3 两怪癖一并拍板。
2. **K1A 双构证据灭失**：清理波删除且无处可寻；moat M3 永久降级为台账断言（诚实改口，
   报告+baseline 双处注明）。
3. **w7i/w6i 工作树为本棒重建**：16.0 版已被清理波删；16.1 版在位，后续清理请保留。
4. UE factory seed 漏同步已补；qsmoke deskcheck 的 audit carry 仍为 230 时代自洽件
   （T9E §4-5 口径，未换 237——不影响 audit_pass na7/obj90）。
5. build-rootfs.sh 零改动（rootfs 从 16.0 tar 重建而非从模板；.profile occ 链在位断言过）。

## 5. 预算

- 真 API：**0 / ≤1**（全部本机回环/镜像内） · key 零泄漏 · 磁盘 26G→25G（ISO 319M+kernels/65+证据）
- 本棒新增/改动：f-src 五脚本（refresh ~490 行/build ~360/moat 145/f10 ~330/i8a ~230）、
  qsmoke 16_0→16_1（+4 键族+glue 门 12 键+S 窗 -smp 2）、kernels/65 五件、factory 三件


<!-- ======== SECTION 10/10 | REVIEW3-REPORT.md | verbatim ======== -->

# REVIEW3-REPORT — 再议项复审（§A）+ NETLINK EVENT 内核 glue 范围界定（§C）

> 生成：2026-11-09，REVIEW3 侦察智能体（纯只读，零改动零 git 零 qemu）。
> 基线：L1 `~/aikernel-repo-alpha11` @ `e082a11`（T9 收口+第二波三段 commit 后），
> 工作区 clean。内核面以仓内 `AIKernel/` + `kernel-overlays/` 为正典源实读核实。
> 依据：I-TRACK-REGISTRY.md（14 条）、TASK-BOOK.md §11/§12、I8-DATA-REPORT、
> I10IMPL-REPORT、SENSE-REDACT-REPORT、T9D-REPORT、K3D2-REPORT。
> include 拓扑部分（任务 B）单独成文：`INCLUDE-TOPO-DESIGN.md`（草案 v0）。
> **本文不改 I-TRACK-REGISTRY——建议条目供主会话审定后改。**

---

## §A. 再议项复审（I-2 / I-3 / I-11）

复审框架：原文依据 → 当时再议理由 → **今天的新事实**（I-8 数据 / I-10 落地 /
SENSE 落地 / T9 结项后系统形态）→ 建议（维持再议 / 激活 / 否决）+ 一句话理由。

### A-1. I-2：/proc/ai/telemetry 采样率写口（rate=cat:ev:N）——建议**激活**（转「接」候补，低优先级，随 #65 后用户态小棒）

**原文依据**（I-TRACK I-2 行）：/proc/ai/telemetry 写口 `rate=cat:ev:N`
（per-事件采样率 0..65535，core/ai_procfs.c:483-497 → ai_telemetry_rate_cmd）；
用户侧 0 消费（全树 grep 排除 AIKernel/overlays = 0 命中）；C4。

**当时再议理由**：① 缺 cat:ev 取值枚举完整清单与当前默认表——K3 设计阶段先出
对照表再接；② 需决定常驻订阅者是谁，避免与 I-5/I-6 重复造轮子。

**今天的新事实**（两条再议缺口均已被后续落地消解）：

1. **枚举表与默认表现已可完整给出**（本轮 L1 实读核实，正是当时缺的对照表）：
   - 18 大类：`AI_CAT_SCHED(1)`…`AI_CAT_KCONFIG(17)`/`AI_CAT_AI(18)`
     （AIKernel/core/ai_telemetry.h:64-81）；子类枚举逐类定义
     （如 01.01-01.08 sched、02.01-02.10 mm、04.01-04.10 net，ai_telemetry.h:88+）。
   - **默认表**：全类全事件默认 1（全量），仅三处限频——
     `HW.DEVICE=1/16`（AI_TEL_DEVICE_SAMPLE，ai_telemetry.c:114、:423-424）、
     `HW.DMA=1/64`（:115、:425）、`KCONFIG.SYSCTL=1/16`（:116、:427）；
     率表为 `ai_telemetry_sample_rate[AI_CAT_AI][AI_EV_MAX-1]`（:119）。
   - **语法与边界**：`"cat:ev:N"`，cat∈[1,18]、ev∈[1,AI_EV_MAX)、N∈[0,65535]
     （>65535 钳制），在 unsigned long 域先查界再窄化防 u8 截断绕过
     （ai_telemetry.c:721-760，`ai_telemetry_rate_cmd`）；写口前置
     `capable(CAP_SYS_ADMIN)`（ai_procfs.c:472，K2b 加固在位）。
2. **常驻订阅者已存在且有真实容量压力**：aistreamd（K3c 落地、W-153 起出厂
   默认开）是唯一常驻 SENSE 消费者；率表直接决定它从 ring 拿到的数据量
   （采样判定在 ai_telemetry_emit_common，ai_telemetry.c:510-560）。
   soak24 已见容量形态：proc 日配额跨日双触顶（2000=2×1000）。
3. **闭环需求侧出现**：I-10 as_outcome 落地（出厂默认关）——诊断窗口对特定
   cat/ev 加密采样（如 01.06 PSI、18.x AI 自观测）是回填质量的自然配套。
4. **用户侧消费仍为 0**（本轮复查：agent/ai 内 grep `rate=cat|telemetry_rate|`
   rate_cmd` 排除 tests = 0 命中）——即除登记信息外无新变化，但缺口不在信息
   而在「没人写」，激活后也只需用户态小面。

**建议**：**激活**（改判「接」，C4 定级不变；排期在 #65 内核轮之后，作为
aistreamd 的一个小棒：诊断窗口加密白名单 + 配额压力下高频类限流，两三个 conf
键 + 写口调用，无内核改动）。一句话理由：两大再议缺口（枚举表、订阅者身份）
已被 T8/K3c/I-10 的落地事实逐一消解，剩下的是低风险纯用户态小面，价值挂钩
「内核观测面本身可被 AI 管理」的 I 轨主旨。

### A-2. I-3：/proc/ai/ws_labels 读面——建议**激活**（登记册更新为「已接」：消费面已随 I-10 自然存在）

**原文依据**（I-TRACK I-3 行）：/proc/ai/ws_labels（0444，
security/ai_lsm.c:1043：显示当前任务工作区标签映射）；用户侧 0 消费；写侧
sec.ws_label（task-scoped ACT）已被使用；C1。

**当时再议理由**：多用户形态前的价值判断——当前单用户出厂形态下标签面用得
少；SENSE 遥测脱敏待办（TASK-BOOK §12）落地时一并定。

**今天的新事实**：

1. **决定性新事实：I-10 已使该面获得真实消费者**——aistreamd as_outcome 以
   /proc/ai/ws_labels 作 sec.ws_label 注入的 match 判定读回源：
   `as_outcome.c:40`（`AS_OC_SUB_WS_LABELS "/proc/ai/ws_labels"`）、
   `as_outcome.c:629-630`（`rd_ws_label_match`，读 `"<pid> <label> <comm>"` 行，
   label 非 0 才列）、`:768`（match 分类调用点）；指标表含 sec.ws_label 行
   （as_outcome.c:99，OC_K_MATCH_WS_LABEL）。登记册「0 消费」自 2026-11-09 起
   过期（OUTCOME_ENABLED=1 时生效；出厂默认关）。
2. **SENSE 脱敏已落地**（SENSE-REDACT-REPORT）：出厂 off、翻档条件=多用户立项
   ——I-3 当时挂钩的「SENSE 落地时一并定」条件已到达决策点，结论是单用户
   形态维持，与本读面无冲突（读面是 root 只读审计面，不属出网面）。
3. 写侧 sec.ws_label 旋钮在 K2 A/B 与 I-8 台架中多次注入成功（net_range.c 路径），
   读面配套价值（验证打标生效）从「用得少」变为「闭环判定的一部分」。
4. qemu 轮（K3C §9-1）复跑 §5 门时会真实走过该读面。

**建议**：**激活**（主会话把 I-3 行处置改为「已接（2026-11-09，作为 I-10
依赖面被 as_outcome 消费）」，用户侧现状列同步改写；无专项工作，随 qemu 轮
验证即可）。一句话理由：再议的两个理由（价值判断、等 SENSE）一个被 I-10
自然消解、一个已到点且结论无碍，读面已事实上在闭环里。

### A-3. I-11：cgroup ai 控制器（max_inferences/max_tops/mem_limit_mb）——建议**维持再议**（触发条件改写为可测）

**原文依据**（I-TRACK I-11 行）：ai.inferences（RO 计数）、ai.max_inferences
（RW，超限拒新推理 AI_ERR_BUSY）、ai.max_tops（RW 未强制）、ai.mem_limit_mb
（RW）（core/ai_cgroup.c:148-170，CONFIG_AIKERNEL_CGROUP）；用户侧仅
sysfs_set 白名单可达；C6。

**当时再议理由**：单模型出厂形态下没有多租户场景；等 I-6/I-9 让推理并发
成为现实再接。

**今天的新事实**：

1. **I-6（K3c）/I-9（K3d-2）均已落地，但均未产生内核侧推理并发**：I-9 流水线
   是串行建议式（executed 恒 false，每事件至多一次 model_infer 且
   HOTPLUG_MODEL 出厂默认空）；I-6 是事件摄取，不推理。
2. **T9 occ 出厂为默认入口，但多模型不经内核推理面**：occ 的多模型兼容支柱
   （双协议/models.dev 快照/任意 baseURL）是**客户端侧云 HTTP 调用**，不写
   /sys/kernel/ai/model_infer → 不产生 ai.inferences 计数，cgroup 配额对它
   无意义。
3. 内核 model_infer 的现役消费者仍只有实验面与 K3d-2 advisory infer（默认关）
   ——「≥2 进程同时推理」的负载证据为零。
4. ai_policy_safety span=1 bug（I-8 采集新发现的 K 轨条目）影响的是 ACT 限幅，
   与 cgroup 配额面无关，不改变本条判断。

**建议**：**维持再议**，但把触发条件从模糊的「推理并发成为现实」改写为可测：
「出现 ≥2 进程同时 sysfs model_infer 的负载证据，或多租户/多会话出厂形态
立项」——两者之一成立即激活（届时 max_inferences 强制路径 AI_ERR_BUSY 与
cgroup_limit_hit 遥测按原验收行验证）。一句话理由：I-6/I-9 落地与 T9 多模型
出厂都没把推理压力带进内核面，C6 资源限制在无并发消费者的系统上是无的放矢。

### A-0. 汇总

| 条目 | 原处置 | 新建议 | 定级 | 一句话理由 |
|---|---|---|---|---|
| I-2 采样率写口 | 再议 | **激活（接）** | C4 不变 | 枚举表+订阅者两缺口均被 T8/K3c/I-10 消解，纯用户态小面 |
| I-3 ws_labels 读面 | 再议 | **激活（已接，改登记）** | C1 不变 | as_outcome 已实际消费（as_outcome.c:40/629），登记册「0 消费」过期 |
| I-11 cgroup ai 控制器 | 再议 | **维持再议（条件改写可测）** | C6 不变 | occ 多模型是客户端行为不经内核推理，并发证据仍为零 |

---

## §C. NETLINK EVENT 内核 glue 范围界定（遥测事件进 NETLINK_AI EVENT 通道）

### C-1. 背景与已定边界

- **I-4（已接）**：NETLINK_AI REG(18)/EVENT(19) 通道已存在且被工具层消费——
  内核异步推 `AI_NL_EV_POLICY(1)`（决策执行结果，event_id=decision_id，
  AIKernel/core/ai_policy.c:374 调用点）与 `AI_NL_EV_MODEL(2)`（模型装载，
  ai_runtime.c:244/314）。
- **K3d-2 结论（I-9 MVP 附带发现）**：EVENT 通道 uapi 只定义到 category 2
  （kernel-overlays/include/uapi/linux/ai_netlink.h:107-109，AI_NL_EV_MAX=2）；
  遥测类事件（16.01 设备 / 01.07 CPU 热插拔 / 16.03 MCE）全部走 telemetry
  ring→SENSE 出口，**不经 NETLINK EVENT**。`ai_netlink_push_event` 是通用 API
  但无人用遥测类调它。K3d-2 在用户侧按「预留契约」实现了 category 3/4/5 的
  解析（as_streams.c），内核侧 glue 留待本轮界定——即本节。
- 另一动机：Linux 6.18 CPU 上下线不发 KOBJ_UEVENT（K3D2 §7-3，
  drivers/base/cpu.c 无 kobject_uevent）——uevent 路感测不到 CPU 热插拔，
  01.07→EVENT glue 是真感测的唯一通路。

### C-2. 内核侧现状（L1 实读核实）

| 面 | 现状 | file:line |
|---|---|---|
| 推送 API | `ai_netlink_push_event(category, severity, event_id, code, param)`：portid 快照→锁外逐条单播；GFP_ATOMIC+MSG_DONTWAIT（原子上下文安全，头注释明文「允许从…遥测等可能处于原子上下文的调用点进入」）；ECONNREFUSED/ESRCH 惰性摘除死槽；skb 分配失败丢弃本事件（消费者仍可轮询 SENSE）；`ai_startup_get_enabled()` 前置闸 | AIKernel/net/ai_netlink.c:464-523（EXPORT :523）；net/ai_netlink.h:27-41（CONFIG_AIKERNEL_NETLINK=n 时 static inline 桩 :41） |
| 注册面 | REG 命令 + `ai_nl_reg_list[32]`（AI_NL_REG_MAX=32，:71/:73），满 32 拒（:90）；订阅进程退出经 NETLINK_URELEASE 注销（:127-155）；REG 需 CAP_SYS_ADMIN | ai_netlink.c:71-155 |
| uapi 事件契约 | `AI_NL_EV_POLICY=1/MODEL=2/MAX=2`（:107-109，注释「只追加不重排」）；`struct ai_nl_event`：ts/event_id/category/severity/code(s32)/reserved/param[24]（:116-124；AI_NL_ACT_PARAM_LEN=24 于 :65） | kernel-overlays/include/uapi/linux/ai_netlink.h |
| 遥测发射中心 | `ai_telemetry_emit_common`：率表判定→local_irq_save→写 per-CPU ring→发布（:510-560）；`ai_telemetry_emit_direct`：硬件错误不采样全量直写（ai_telemetry.c:1053-1059 段，EXPORT :673） | AIKernel/core/ai_telemetry.c |
| 三类事件发射点 | 设备 probe/remove：overlays drivers/base/dd.c:780/1397→`ai_telemetry_device_evt(action,dev,drv)`（core/ai_telemetry.c:1062-1077，采样走率表默认 1/16）；CPU 上下线：sched/ai_sched.c cpuhp 链（I-TRACK I-9 行 :472-492，AI_EV_CPU_HOTPLUG=01.07，ai_telemetry.h:94）；MCE：overlays arch/x86/.../mce/core.c:1388→`ai_telemetry_hw_error`（全量直写） | 见左 |
| 消费者侧（用户态） | **已就绪、零改动**：aistreamd as_streams.c 解析 category 1/2/3/4/5——3/4/5 语义已冻结：DEVICE `code 0=probe/1=remove、param=dev 名`；CPU_HOTPLUG `code=online 位、param=cpu 号`；HW_ERROR `param="cpu,bank"`（as_streams.c:225-250，K3d-2 实现+单测冻结） | agent/ai/aistreamd/as_streams.c |

### C-3. 改动清单（建议方案：中心白名单桥）

**方案 A（推荐）：ai_telemetry.c 中心白名单 + 两个挂点**

1. **uapi（3 行）**：追加
   `#define AI_NL_EV_DEVICE 3` / `#define AI_NL_EV_CPU_HOTPLUG 4` /
   `#define AI_NL_EV_HW_ERROR 5`，`AI_NL_EV_MAX` 2→5
   （kernel-overlays/include/uapi/linux/ai_netlink.h:107-109 区段，遵「只追加
   不重排」自述）。与 K3D2 §4-2 的用户侧预留契约（3/4/5）严格一致。
2. **AIKernel/core/ai_telemetry.c（约 30-40 行）**：
   - 白名单表 `{cat, ev} → {AI_NL_EV_*, code/param 打包}`，初版仅三行
     （16.01→DEVICE、01.07→CPU_HOTPLUG、16.03→HW_ERROR）；
   - 挂点一：`ai_telemetry_emit_common` 尾部（ring 发布、`local_irq_restore`
     之后）——**采样判定已通过才推**，故 DEVICE 类推送自动继承 1/16 默认限频，
     率表（I-2 写口）对 EVENT 推送同权生效；
   - 挂点二：`ai_telemetry_emit_direct`（HW_ERROR 不采样路径，MCE 频度天然
     稀疏，全量推）；
   - payload 打包按消费者冻结契约：param[24]（dev 名/cpu 号/"cpu,bank" 均在
     24B 内；**长设备名 strscpy 截断**——见 C-5 风险 3）。
3. **AIKernel/net/ai_netlink.c：零改动**（push_event 已是通用面）。
   注册面零改动（aistreamd 出厂即 REG）。
4. **Kconfig**：零新增（CONFIG_AIKERNEL_NETLINK 与 CONFIG_AIKERNEL_TELEMETRY
   双门天然交叠：白名单只在两者皆 =y 的编译单元内生效；n 时 static inline 桩）。

**方案 B（备选，不推荐）**：三个类型化包装点直接各加一次 push_event
（dd.c overlay 侧不动，改 ai_telemetry_device_evt / ai_sched.c cpuhp 块 /
ai_telemetry_hw_error 三处）。行数更少，但 DEVICE 推送绕开采样判定（16 倍
放大，K3D2 §7-5 已记录 uevent 风暴先例）、每加一类事件要再动一处、且
ai_sched.c cpuhp 块在原子上下文需自行论证。仅当中心挂点的 IRQ-off 区外调用
位置论证受阻时退回。

### C-4. 消费者侧接入面（零改动，仅列验证面）

- aistreamd：cat 3/4/5 解析+事件构造+hotplug 流水线已在 K3d-2 冻结
  （as_streams.c:225-250、as_hotplug.c、as_event.c:145-161），AI_MOCK_PROTO=0
  即真通道。
- aikd：只轮询 SENSE（aikd_lib.py:436），不经 EVENT——不受影响；
  （aikd 仍 Python 岛，T7 口径的 C 化进程以 api/aikernel-api 为准，亦不涉 EVENT。）
- apic：只 ACT（apinl.c），不订阅 EVENT——不受影响。
- occ：parquet 复用 aistreamd 同源（T9D §6），事件面随 aistreamd 走。

### C-5. 风险分级

| # | 风险 | 级 | 缓解 |
|---|---|---|---|
| 1 | 推送频率：设备风暴（dummy netdev add = 3 kobj/设备） | 低 | 方案 A 继承率表限频（DEVICE 默认 1/16）；白名单可在运行期经率表归零（rate=cat:ev:0 同关推送） |
| 2 | 原子/IRQ 上下文安全 | 低 | push_event 设计即面向原子上下文（net/ai_netlink.h:5、ai_netlink.c:458-462 注释）；挂点选在 IRQ 恢复后；KUnit 并发用例照 K1 惯例补 |
| 3 | `param[24]` 截断：设备名 >23B（DEVNAME_MAX=32） | 中低 | 打包处显式 strscpy + 超长计数遥测；如需全长，与「EVENT 载荷扩 domain/pid」（I10IMPL 移交 §7.9，K 轨已登记）同批做 uapi v3——本 scoping 默认不做 |
| 4 | 与 SENSE 轮询双通道数据重复 | 低 | 事件同源同格式（as_event 构造器一致）；重复仅增加一条 ring 外副本；SME/parquet 幂等键（cat/ev/ts/seq）在位 |
| 5 | 内核改动本身 | C2（只读推送，不改任何决策行为；ring/SENSE 出口零变化） | 走 K 轨流程：A/B（总闸 on/off）、护城河门 M1-M5（`ai.enabled=0` 时 NETLINK_AI 不注册=逐位一致天然成立，push_event 首行即 startup 闸） |
| 6 | 撞号混淆（AI_CAT_SCHED=1 与 AI_NL_EV_POLICY=1） | 已在册 | 两命名空间不混用，as_hotplug.h 注释钉死（K3D2 §7-4）；uapi 追加时注释重申 |

### C-6. 与 I-4 已接面的关系

同一 REG/EVENT 通道的**只追加扩展**：不新增命令、不新增协议族、不改 ack 格式；
I-4 既有消费（policy/model 事件→decision_id 回读、工具层 event_listen）零影响。
I-4 的验收口径（ACT 注入后 1s 内收到 category=1 事件且 decision_id 与
/proc/ai/decisions 尾条一致）在本 glue 落地后应原样复跑作回归。

### C-7. 分棒与工作量建议

- **并入 #65 内核轮攒批**（与 affinity span=1 一行修、K3C §9-1 qemu 真内核
  I-10 验证、T8 decisions 数据源接线同批）：内核侧代码量 ~40-60 行 + KUnit；
  估 0.5-1 天。
- **验证复用已写好的清单**（K3D2 §9-1 原文）：AI_MOCK_PROTO=0 起守护 → qemu
  CPU 上下线/virtio 盘插拔 → 3s 内 advisory 且 source=ai-netlink；随 K3C §9-1
  同批跑，边际成本 ~0.5 天。
- **可选同批议题（单独拍板，不默认捆绑）**：NETLINK SENSE(16) 权限收紧
  （SENSE-REDACT-REPORT §8-3 移交项，「与 EVENT glue 同批」是其原始建议）；
  EVENT 载荷扩 domain/pid（K 轨 §7.9）。两者都动同一 uapi/家族文件，同批可
  省一轮内核轮，但会扩大 A/B 面——由主会话拍板。
- **不建议**：把 ~101 遥测子类全量推 EVENT（与 SENSE 出口完全重复、无消费者
  诉求）；本 glue 严格限定「三类热插拔事件 + 白名单可扩展」。

---

## 附：本轮 file:line 核实清单（全部 L1 实读）

内核侧：ai_netlink.c:71/73/90/464-523；ai_netlink.h:5/27/38/41；
uapi ai_netlink.h:65/107-109/116-124；ai_policy.c:374；ai_runtime.c:244/314；
ai_telemetry.h:64-81/88+/94；ai_telemetry.c:108-116/119/410-428/510-560/
673/721-760/1053-1077；ai_procfs.c:469-497（rate= :482-497、CAP 闸 :472）；
ai_lsm.c:1019/1043；ai_cgroup.c:148-170。
用户侧：as_outcome.c:36-48/99/629-630/768；as_streams.c:225-250；
agent/ai 各 Makefile -I（顶层 :193-198/276、aistreamd:26、occ:33/42/52/186/
198/202/214、tests 全量）；越界与重复清单见 INCLUDE-TOPO-DESIGN.md §3。
