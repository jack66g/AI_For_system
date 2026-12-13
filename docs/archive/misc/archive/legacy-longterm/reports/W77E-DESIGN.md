# W77e 实现契约：询问意识 2.0（强烈地问，但不乱问）

现状基线（侦察已确认）：clarify 骨架强于 opencode（结构化 recommended+why+impact+rollback
强制、单 ask 2 问上限、同轮 peer 抑制、TTY 15 分钟超时、非 TTY nonce 恢复）。短板四条：
(a) system prompt 零"何时问/何时不问"纪律；(b) detector 是硬编码动词表，无评分、无代词
/省略歧义检测；(c) 无跨轮/跨会话去重与答案记忆；(d) 非 TTY 挂起等人，无自动默认降级。

## 1. 询问纪律写进 system prompt（lang.c TR_ASK_SYS_RULES* 扩展，中英双语）

新增规则块（措辞可润色，语义不得弱化）：
1. **先查后问**：答案能用只读工具（D0）自己查到的，禁止问用户。
2. **只问影响结果的关键歧义**：意图/目标/范围不明确、且不同理解会导致不同动作时才问；影响小或纯偏好选合理默认并在回答中声明。
3. **问必带推荐**：每次 clarify 必须 recommended+why；一次只问一个问题。
4. **提问预算**：单次任务链最多 2 问；到限后按最佳理解执行，并在回答开头声明假设（"我按 X 理解执行，如不符请纠正"）。
5. **不重复问**：本会话已问过/用户已回答的不再问；用户表达过的偏好直接沿用。
6. **澄清不等于授权**：D2+ 危险动作一律走 lease/confirm，绝不用 clarify 替代。
7. **明确就执行**：指令明确、证据唯一、或紧急诊断中，直接执行不问。

## 2. detector 2.0：模糊度评分（ask_clarify.c，保持确定性可测）

- 信号打分（叠加）：
  - 动作动词无目标 +3；破坏性动词无目标 +4
  - 证据候选 ≥2：+2（每多一个候选再 +1，封顶 +4）
  - 代词/省略指代（"它/这个/那个/再来一次/也"）且上文实体 >1：+3（实体来自本会话最近 N=6 条消息中的服务/目录/文件名词，复用现有 evidence 采集器）
  - 已知"缺参数"模式（如"发/传到…"无目的地、"改配置"无对象）：+2
  - 证据冲突（同一目标两种状态读数不一致）：+3
- 阈值 ≥5 触发 clarify；`AIKERNEL_CLARIFY_THRESHOLD` 环境变量可调（默认 5，0=关）。
- question_blocked 语境黑名单保持；所有信号函数纯函数化，便于单测。

## 3. 跨轮去重 + 答案记忆

- 问题指纹 = hash(kind + 归一化 question + option ids)。同一 ask 链内、以及
  `~/.aikernel/clarify/answered.jsonl`（append，启动载入最近 100 条，含时间戳）中
  已存在的指纹 → 不再问，自动注入"已按你此前的选择：<label>"继续执行。
- answered.jsonl 由 TTY/API 答复消费时写入；权限 0600，属主用户。
- 这是借鉴 opencode "always" 持久化的等价物，但作用域限定 clarify 语义。

## 4. 链级提问预算

- state.asked 已有单 ask 上限 2；新增链级（一次 ask 任务的全部轮次）计数，到 2 后：
  预检不再触发，并向模型注入一条系统注记"已达提问上限：请按最佳理解执行并声明假设"。

## 5. 非 TTY 自动默认降级（有边界）

- pending clarify 过期（沿用现有 expires_at/15 分钟）且 kind != authorization 且有
  recommended/default → 自动选推荐项继续执行，发出带 tag 的 `AIKERNEL_EVENT
  clarify_auto_default`（审计可见，含 nonce 与所选 label）。
- kind=authorization 永不自动；无 recommended/default 的不自动（维持挂起）。
- config 开关 `clarify_auto_default`（默认 on；[ui] 或独立 [clarify] 段，写进
  config_manager 读取与 aik-reset 出厂模板注释）。
- API 语义不破坏：有效期窗口内 POST /clarify 行为完全不变；仅过期后从"永久挂起"变
  为"按推荐继续"。

## 6. 测试（全 mock，无网络）

- tests/test_clarify.c：23 → ≥30 个测试函数，新增覆盖：评分阈值边界、各信号独立
  加分、代词多实体触发/单实体不触发、缺参数模式、去重抑制（链内+跨会话 answered.jsonl）、
  链级预算到限注入注记、过期自动默认（非 auth）、authorization 永不自动。
- tests/test_clarify_gate.py：5 → ≥8 场景，新增：已答不再问、可自答（有只读工具能查
  到）不问、代词歧义必问、预算到限后声明假设继续。
- 既有 test_api_clarify*.py 全部保持通过（34+22 check 不回退）。

## 7. 红线

- 不改 D2/D3 lease 闸门语义；clarify 永不授权。
- 不碰 model/onboarding 相关文件（W77d 并行在做）：cmd_model*.c、cmd_onboarding.c、
  ai_route.c、tools.json、tool_registry.c。lang.c 只允许在 TR_ASK_* 区块追加/定点改
  （禁整文件重写），构建用 `flock ~/aik-build.lock make -j1`。
- 指标诚实：gate 跑出多少报多少，禁止为了好看调期望。
