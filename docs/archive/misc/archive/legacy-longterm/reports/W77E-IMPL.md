# W77e 实现报告：询问意识 2.0（2026-10-23）

目标（用户）：强烈的询问意识，但不乱问、合理地问。侦察结论：已有骨架（结构化 recommended+why+impact+rollback 强制、单 ask 2 问上限、同轮 peer 抑制、TTY 15 分钟超时、nonce 恢复）强于 opencode；短板=system prompt 零询问纪律、detector 硬编码动词、无去重、非 TTY 永久挂起。设计契约 `reports/W77E-DESIGN.md`。

## 交付
1. 询问纪律 7 条进 TR_ASK_SYS_RULES（中英，native/降级路径都带）：先查后问/只问影响结果的关键歧义/问必带推荐/预算 2 问到限按最佳理解执行并声明假设/不重复问/澄清不等于授权/明确就执行
2. detector 2.0 评分制：动词无目标+3、破坏性+4、候选≥2 +2（封顶+4）、代词+多实体+3、缺参模式+2、证据冲突+3；阈值 AIKERNEL_CLARIFY_THRESHOLD（默认5，0=关）；信号纯函数可单测
3. 跨轮+跨会话去重：FNV-1a 指纹（kind+归一化question+option ids）；`~/.aikernel/clarify/answered.jsonl`（0600，最近100条）；命中注入"已按你此前的选择：<label>"
4. 链级预算 2 问：到限预检停触发+向模型注入声明假设注记
5. 非 TTY 过期自动默认：仅 kind!=authorization 且有 recommended/default；带 tag 的 clarify_auto_default 事件（nonce/label，审计）；原子 consume；开关 clarify_auto_default 默认 on；API 有效窗口内语义不变（410 断言保留）

## 验收数字
- test_clarify.c 23→**33 测试函数 188/0**；test_clarify_gate.py 5→**9 场景 31/31**（missed=0/unnecessary=0/推荐接受 3/3）
- API 不回退：test_api_clarify **33/0**、e2e **21/21**、clarify_e2e **30/30**
- clean 全量构建 rc=0 **0 warning**
- 偏离：自动默认挂 shell `--clarify-answer` 过期分支（API 侧保持 410），即"过期后从永久挂起变为按推荐继续"
