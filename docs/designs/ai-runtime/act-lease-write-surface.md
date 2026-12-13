# act / 租约写面规格（A2 设计稿，未实现）

> 移位说明（2026-12-13，R05-1 / 合并对照表 act-lease 行）：本稿自 `docs/architecture/ai-runtime/` 移入 `docs/designs/ai-runtime/`——未实现的设计稿不留在 architecture/；六项拍板转成 `docs/decisions/` 的记录（R09 第 3 条）。§1.3 的复述段换成指针；行号引用改「符号名加文件」（G6）；文末补写作说明。本稿不做回写——回写轮=审核单 M。


- 日期：2026-12-01
- 状态：**只设计、不实现**；§8 六项已于 2026-12-01 拍板，仍只设计不实现。
  本文件不写代码、不改接口、不改 Kconfig/测试。
- 范围：将来给 AI 开内核写能力时，必须挂在哪条租约链、如何复用确认帧与审计、
  失败/回滚边界、为什么不能做成普通 W2 工具、实现分期与前置条件。
- 正本依据：`docs/architecture/ai-runtime/occ-protocol-v0.md`、
  `docs/architecture/ai-runtime/occ-capability-baseline.md`、
  `docs/architecture/ai-runtime/capability-matrix.md`、
  `docs/architecture/system/system-architecture.md`、
  `docs/archive/w74-lease-design.md`（归档落点按 §20 总则 3）、
  `docs/archive/w75-observability-matrix.md`（同上）、`kernel/framework/ARCHITECTURE.md`、
  `kernel/framework/CHANGELOG.md`；代码引用见各节 file:line。

---

## §0 术语纠正（写规格前必须先钉死）

**本仓不存在“OCC 的租约链 D1–D9”。** 全仓 `grep -rn "D9"` 只命中第三方
mbedtls 常量与 K1/K2 设计册的“设计判决”编号；没有 D5/D6/D7/D8/D9 的级别
定义、枚举或判定代码。真实情况是：

1. 唯一的租约分级是 **D0–D4**，只服务**已退役的旧 shell AI 工具面**：
   `user/shared/include/policy/ai_lease.h` 的 `enum ai_danger`（AI_D0..AI_D4；R05 复核时在 :99-104）；设计原文 `docs/archive/w74-lease-design.md`:22-28、
   157-167`。
2. **OCC 侧没有任何租约链**：`docs/architecture/system/system-architecture.md:30`
   原文“旧 shell 租约 D0–D4 · occ W2 写域确认”；
   `user/ai-runtime/occ/occ_tools/tools.c:4899` 原文“lease/danger 无
   （occ W2 门无租约面→"-"）”。
3. `D1`/`D9` 在本仓是 **K1/K2 设计册的判决条目号**，不是级别：
   `user/ai-runtime/shell/commands/cmd_netlink.c:12`“AI_CMD_ACT2（K1 D1）”、
   `:17`“AI_CMD_ACT_BATCH（K2 D1/D9）”；仓外正本
   `~/k2/KERNEL-K2-DESIGN.md:38`“## 2. 设计判决（D1-D12）”、
   `~/k1/KERNEL-K1-DESIGN.md:35` 同理。

**本规格的定义**：下文“D3+ 租约链”一律指 **D0–D4 危险级 + 租约（lease）
判定链**，不是 OCC 的 W1/W2，也不是 K1/K2 的判决号。将来若给 AI 开内核写
能力，必须显式声明是“复活/重建 D0–D4 租约面”，**不得声称复用 OCC 现行
租约**（OCC 没有），也不得把 D3 降级成 W2 y/N。

---

## §1 现状事实（决定设计边界）

### 1.1 人类写面（netlink act 系）

- 五命令固定面 `act / act2 / act2batch / confirm / reg`（`user/ai-runtime/shell/commands/cmd_netlink.c` 的命令表段）；固定面真源 `/proc/ai/control`，读不到即拒绝（fail-closed，`cmd_netlink.c` 的固定面判定与直读分支；R05 复核时固定面判定在 :847、:1111、:1347）。
- 非 TTY 确认 fail-closed：`nl_confirm_read` 非终端返回 -1 即拒（`cmd_netlink.c`；R05 复核时非 TTY 拒绝在 :432-434）。
- 审计格式 `mode=netlink ... lease=- danger=D3+ confirm=...`
  （`cmd_netlink.c:302-311`）；`danger=D3+` 是字面量，不是按命令重新分类；
  审计写失败**不阻塞发送**（`:60-64、346-348`）——与 `/act` 的 fail-closed
  相反，规格若要求“每级都有 danger 字段”必须新定义，不能宣称沿用现状。

### 1.2 API 写面（/act）

- `/act` 出厂默认 403 `write_disabled`，只有 `AIK_API_ALLOW_WRITE=="1"` 才写
  （`user/services/api/apiv2.c:1269-1282`）；unit 不得设置该变量；
  构建期断言二进制含闸（`packaging/iso/build.sh:237-238`）。
- body 的 `"confirm": true` 是**调用方自证，不是人工确认**——HTTP 层没有
  TTY、没有二次确认（`apiv2.c:796、1447-1458`）。
- B6-A1（`896998f`）已把写路径审计改 fail-closed：发送内核前先落
  `result=ATTEMPT`，失败 503 `audit_unavailable` 且不发内核；成功后
  `ALLOW` 落盘失败返回 500 `audit_finalize_failed` 且 `executed=1`
  （`apiv2.c:1020-1029、1579-1589、1660-1675`）。
- 参数白名单 = `/proc/ai/control` 27 参数，不开放 exec（`apiv2.c:1468-1477`）。

### 1.3 OCC 现行确认（W1/W2）——指针

现行确认契约不复述，以 [occ 服务协议](../../architecture/ai-runtime/occ-protocol-v0.md) 为准（2026-12-13 换指针，R05-1/G6）：

- 确认帧 P/C/A 与桌面确认门序：同上协议 §8.5（B5.2）。
- 用户三档与 M/S/N 权限帧：同上协议 §8.5a（LD-01，`73a99a7`）。
- 统一 R 审计与三入口配置：同上协议 §8.4。
- 写域守卫与两棵硬拒树：同上协议 §8.8（sec1）。

与本文写作时（2026-12-01）相比的事实变化：`occ_chat.h` 已随引擎搬家迁至
`user/shared/include/desktop/`；用户三档（readonly/auto/full）与其 W2/W1
放行语义当时未提，见文末写作说明。

### 1.4 内核侧现实（没有租约）

- netlink 入口只有 startup enabled + `CAP_SYS_ADMIN` + agent 配额 +
  参数表/限幅（`kernel/framework/senses/ai_netlink.c:385-389、410-430`）。
- blast radius：超阈且 token 不匹配 → `-EAGAIN` + 回带 radius/token
  （`kernel/framework/core/ai_policy.c:758-780`）；阈值缺省 1024、0=off
  （`:61`）；token 无状态 FNV（`:532-545`）。
- 批量事务：27 元组上限、重复 param 拒、task-scoped 必须 pid、硬范围拒收、
  Ack 48B 冻结（`kernel/overlays/include/uapi/linux/ai_netlink.h:277-300`、
  `ai_policy.c:705-710`）；失败全退+快照（`ai_policy.c:807-828`）；
  auto_rollback hrtimer 单槽（`:575-610`）。

### 1.5 既有退役决定

- **act 系是“人类写面，不迁移为 AI 工具”**：
  `user/ai-runtime/occ/occ_tools/kernel_tools.c` 的「B5-3 决定」注释原文“B5-3 决定——
  人类写面，不迁移为 AI 工具……降成 W2 y/N 就是把 D3 降级”。
- AI 侧唯一内核工具是只读 `netlink_sense`（`kernel_tools.c:6`、
  `tools.c:446-458`）。
- K5 `ec03f15` 已摘除 15 个空钩（含 io 演示件）；复活删除位须先过
  R1（真实消费者）/R2（排期）/R3（可验收收益）立新案
  （`kernel/framework/ARCHITECTURE.md:261-270`）。

---

## §2 目标与非目标

**目标**：若将来由用户拍板给 AI 开内核写能力，提供一条可审计、可确认、
可回滚、可撤销的链路：

`AI 请求 → OCC 工具面（新 kernel_act）→ D0–D4 分类 + 租约门 → 人工确认帧
→ netlink 固定面 → 内核策略/事务 → 审计/回读`

**非目标（本规格明确拒绝）**：

1. 不把 act 系做成普通 W2 工具（等同 D3 降级）。
2. 不开放 exec / 任意命令；写面仍限 `/proc/ai/control` 固定参数。
3. 不削弱现有 W2、沙箱、`/~`、plan/read_only、审计与工具权限。
4. 不改变用户数据、会话存储、模型配置、SME 格式与既有接口语义。
5. 本批不写任何实现代码。

---

## §3 架构：D3+ 租约链如何挂

### 3.1 判定链复用（旧 shell 租约面）

1. 危险级分类：`ai_danger_classify()`（`user/ai-runtime/policy/ai_lease.c`；R05 复核时在 :1762）
   基础映射 R→D0 / W1→D1 / W2 与未知→至少 D2；工具名强制升级 `netlink_act_* → D3`、`netlink_act_sec_* → D4`；路径型 D4 在同函数的路径分类段（符号锚：`ai_danger_classify` 内的工具名升级分支；R05 复核时分类与裁决分别落在 `ai_lease.c:1762` 与 `:2606-2704`）。
2. 租约裁决：`ai_lease_decide()`（`user/ai-runtime/policy/ai_lease.c`；R05 复核时裁决主体在 :2606-2704）顺序为：D4+非 root→DENY → 外层档位不能提权 → plan 拒绝 → worker D2+ 拒绝 → D0 放行 → 显式租约 ceiling → NONE/ephemeral 回落（各分支见该函数）。
3. 租约字段：`risk_ceiling`（D0–D4）、`mission`、`expires_at`、`revocable`、
   `revoked`、主体/scope（`user/shared/include/policy/ai_lease.h` 的 `ai_lease` 结构与租约字段段）；
   进程上下文含 live 撤销指纹（同头文件的进程上下文段）。
4. 硬语义：D3 必须人工确认或显式 D3+ 租约；D4 永不自动放行，即使有租约也
   必须精确短语确认；D3 ceiling 可请求人工 D4，D2 ceiling 直接拒
   （`w74-lease-design.md:24-25、204`、`ai_lease.c:2276-2283`）。

### 3.2 新 AI 工具 `kernel_act`（提议名，未注册）

- 只读侧保留 `netlink_sense`；写侧新增 `kernel_act`，**默认不注册**，由
  `OCC_KERNEL_WRITE_TOOLS=1` 显式开启（与 `OCC_KERNEL_TOOLS` 分离），
  且仅在 confirm 模式（`OCC_DESKTOP_CONFIRM=1`）可用。
- 工具参数：`sub=act|act-batch`、`param`（固定面 27 参数）、`value`、`pid`
  （task-scoped 必填正整数）、`ops[]`（≤27）、`mission`、`lease_id`
  （可选，显式租约）。
- 分类与租约：进入工具面先 `ai_danger_classify("netlink_act_"+param)`；
  再 `ai_lease_decide()`；D0/D1 不适用（本面至少 D2，实际 D3）；
  D3 需人工确认或 D3+ 租约；D4 走精确短语，不提供会话放行。
- 禁止：worker（沙箱子进程）D2+ 一律拒绝（沿用 `ai_lease.c:2213`）；
  read_only 桌面不注册写工具；plain 桌面不注册。

### 3.3 确认帧复用（P/C/A）

- 复用现有 `C` 帧 7 段 TAB：`id tool risk ses_allow key why digest`
  （`occ.c:535-546`）。约定：
  - `tool=kernel_act`；`risk` 填 `D3`/`D4`（沿用字面量风格，不新造级别）；
  - `ses_allow` 仅 D3 允许 `s`（会话放行归一理由键）；D4 置空，不提供 `s`；
  - `key` 用 `w2_audit_digest` 同源白名单字段（param/value/pid/n/lease_id），
    ≤240B；
  - `digest` 为本次参数摘要（同 `w2_audit_digest`），防确认后换参。
- 输入 `A` 仍严格 `<id> <y|n|s>`（`occ.c:488-505`）；D4 只接受 `y`，`s` 视为
  拒绝；超时/EOF/坏帧/ id 不符一律拒（沿用 B5.2）。
- D4 精确短语：要求逐次输入租约 `mission` 中预置的短语，不提供会话放行；
  短语错误不重试、直接 DENY 并审计；短语不落日志/响应。

---

## §4 审计字段（建议 schema）

统一走 `ai_user_policy` 审计（`user/ai-runtime/policy/ai_user_policy.c:522-600`），
复用 `lease/danger/confirm` 三字段（`trace-schema.md:146`）：

```
<ts> uid=<uid> user=<user> mode=occ tool=kernel_act args=<digest> result=<...>
     lease=<lease_id|-> danger=<D3|D4> confirm=<desktop|tui|session|...>
```

- `result`：`ATTEMPT`（确认后、发送前，fail-closed 必落）、`ALLOW`、
  `DENY`、`CONFIRM=yes|no`（沿用现有词汇）。
- `args`：只落 `w2_audit_digest` 白名单字段（param/value/pid/n/lease_id），
  不落 token/短语；`/act` API 的 `mode=api` 行保持独立，不混用。
- 审计写失败：AI 写面必须 **fail-closed**（先 `ATTEMPT`，失败即拒，不发内核）；
  与现有 OCC 工具“审计失败不改裁决”相反，本面单独约定并在规格冻结
  （`occ-protocol-v0.md:343`、`tools.c:4901-4903` 是现状，不是本面语义）。
- 主账与双写：**OCC 审计为主账（必选）**；`/var/log/ai-audit.log` 双写为
  **可选项**，实现期决定；fail-closed 语义不因是否双写而改变。内核决策
  ring 由 `decision_id/trace_hi/lo` 回读对账（沿用 `/act` 的 trace_id 口径）。

---

## §5 失败与回滚

1. **确认失败**：超时/EOF/坏帧/短语错/id 不符 → DENY，不发送。
2. **预审计失败**：`ATTEMPT` 落盘失败 → 拒绝（503 语义），不发内核。
3. **内核拒绝**：`ai_err`/参数未命中/策略过滤 → 502/409，按现有语义回传
   `executed/hit/first_fail/decision_id`。
4. **批量部分失败**：内核事务全退已应用项（`ai_policy.c:807-828`），API 回
   `executed`/`first_fail`，审计 `DENY`。
5. **blast radius**：超阈返回 428 + `confirm_token`；token 不匹配不得重试
   自动放行（`ai_policy.c:758-780`）。
6. **自动回滚**：`auto_rollback_ms` 单槽 arm；再 arm → `-EBUSY`
   （`ai_policy.c:602-610`）；确认取消走 `/sys/kernel/ai/policy/confirm` 0200
   （`ai_sysfs.c:383-418`）。
7. **租约撤销**：live 撤销指纹命中即拒；已执行动作按内核回滚能力处理，
   不能回滚的必须在租约 mission 中预先声明。
8. **审计收尾失败**：写已执行且 ATTEMPT 已落盘时，不谎报成功；返回
   `audit_finalize_failed` 并标注 `executed=1`（与 B6-A1 同口径）。

---

## §6 为什么不能做成普通 W2 工具

1. **语义不同**：W2 是 OCC 写域确认（PRIVILEGED 档 + 面板 + 会话放行），
   没有 D 级、没有租约 `mission/risk_ceiling/expires/revoked`、没有内核
   blast/事务回滚链（`tools.c:4899`、`capability-matrix.md:36`）。
2. **降级风险**：代码正本明确“把 act 做成普通 W2 工具 = 把 D3 降级”
   （`kernel_tools.c:27-32`）；D3/D4 的主体、任务、参数、pid 绑定与可撤销
   性，W2 的 y/N 完全承载不了。
3. **审计不同**：W2 审计 `danger=-/lease=-`（`occ-protocol-v0.md:383-386`）；
   本面必须写 `danger=D3|D4` 与 `lease_id`，并对审计失败 fail-closed。
4. **结论**：AI 写内核必须走 **D0–D4 租约门 + 人工确认帧 + 内核事务/回滚**；
   W2 只能作为 OCC 普通写工具的门，不得作为本面的唯一门。

---

## §7 实现分期与前置条件（均需用户逐期授权）

- **P0 规格冻结**：本文件 + 威胁模型 + 审计 schema + 确认帧字段 + 用户拍板。
- **P1 租约面复活（影子）**：D0–D4 分类器/租约存储/撤销仅对 `kernel_act`
  影子模式（dry-run，不写内核）；只读演练与审计对账。
- **P2 只读演练**：AI 发起、人工确认、内核拒绝/不执行；验证确认帧、
  审计双写、撤销、超时。
- **P3 小范围可逆（D3）**：仅 PID 定向、单参数、`auto_rollback_ms` 必填、
  blast 阈值收紧；灰度机 + 回滚演练。
- **P4 D4 逐次精确短语**：sec/身份/启动链不开放；D4 永不自动、无会话放行。
- 每期门槛：规格更新、KUnit/API/台架测试、真机四章、审计对账、回滚演练、
  用户书面授权；任一不达标回退上一期。

---

## §8 已拍板（2026-12-01）

以下六项为用户 2026-12-01 拍板结论，实现与后续规格不得重开：

1. **租约存储与主体绑定**：**以复活旧 D0–D4 租约面（`ai_lease` 存储/
   分类器/撤销）作为评估基线**，不新造并行存储；若评估发现旧面不可用，
   回主会话另议，不得自行改口。
2. **D4 确认短语**：**mission 短语，逐次输入；不提供会话放行 `s`**；
   短语错误不重试、直接 DENY。
3. **D3**：**允许会话放行 `s`**（D4 绝不允许）。
4. **审计**：**OCC 审计为主账（必选）**；`/var/log/ai-audit.log` 双写为
   **可选项**，实现期决定；无论是否双写，ATTEMPT 必须先落主账且
   fail-closed 口径不变。
5. **`kernel_act`**：**默认关，显式 env 开启**（`OCC_KERNEL_WRITE_TOOLS=1`，
   与 `OCC_KERNEL_TOOLS` 分离），且仅 confirm 模式可用。
6. **实现分 P1–P4，每期单独授权。**

### 8.1 实现前置条件

- **P0 规格冻结**：本文件 + 威胁模型 + 审计 schema + 确认帧字段 +
  用户书面授权，未完成前不得开工。
- **P1–P4 每期必须单独授权**；每期门槛沿用 §7（规格更新、KUnit/API/
  台架、真机四章、审计对账、回滚演练），任一不达标回退上一期。
- 任何一期不得削弱 W1/W2、沙箱、租约、审计与工具权限。

---

## §9 不实现声明

本文件仅为规格。未改任何代码、接口、Kconfig、测试或打包脚本；未注册
`kernel_act`；未复活 D0–D4 判定链；未改动真实机器。任何实现须另立施工规格、
文件集、门禁与真机验收，并经用户逐期拍板。


## §10 写作说明（R05-1 要求，2026-12-13 补）

本文写于 2026-12-01。其后用户三档（readonly/auto/full，`73a99a7`）与 M/S/N 权限帧全文未提；「kernel_act 与三档的关系」是重提时要先补的设计缺口：§3.2/§3.3 的确认帧与放行语义按写作时口径描述，重提本设计时须先回答三档（含自动审批档的 W1 自动放行与审计 `confirm=auto|full`）如何与 D0–D4 租约门叠加。
