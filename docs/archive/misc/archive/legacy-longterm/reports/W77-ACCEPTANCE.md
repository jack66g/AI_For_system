# W77 主会话独立验收清单（本地大脑/离线）

- 目标：断网/云故障时核心运维仍可用；云只做重推理；AI 不因离线变成“只会报错”。
- 基线：W74 lease（D0-D4）、W76 tools 150/8、W75 最终 96.9% 读/70.1% 语义。
- soak 期间：不在生产 VM 跑重推理；真实 qwen 评测留 soak 后。

## 0. 交付物
- [ ] 模型路由 `auto|local|cloud`（config/env）；本地/云选择理由；失败切换
- [ ] 本地 provider 工具调用/JSON fallback；超时/重试/流式；32768 上下文
- [ ] 离线意图/缓存；结构化来源/年龄；常见状态/诊断/文件/服务/沙箱/记忆
- [ ] 降级 UX（离线/受限、替代方案、不丢会话）
- [ ] `docs/W77-OFFLINE.md`、`reports/W77.md`、`fix-w77/`（STATUS、build/test、route transcript、trace sample、mock、qwen eval 计划、md5）

## 1. 构建/回归
- [ ] `flock` + clean build RC=0、0 warning
- [ ] 全量 30 C 测试 RC=0；`test_lease*`/`test_desktop*` 不回归
- [ ] manifest 150/150、names hash 不变；未改 tools.json/desktop/lease 核心
- [ ] 生产 VM 零变更；未跑重推理

## 2. 路由/降级
- [ ] `auto` 按任务/延迟/隐私/成本选择；云失败 <2s 切本地；本地失败明确降级
- [ ] 断网/DNS 失败/云 500/超时/429 均有可读降级，不丢会话
- [ ] trace `route` 事件含 provider/decision/reason/latency，不泄漏 key
- [ ] D0/D1 离线自动；D2+ 仍走 W74 lease/确认，0 绕过

## 3. 离线核心意图
- [ ] 核心意图集 ≥80%（mock/录制；真实 qwen 留 soak 后）
- [ ] 状态/诊断/文件/服务/沙箱/记忆查询有结构化答案（来源/缓存年龄）
- [ ] 不把 raw `cat` 当世界模型；消费 W75 97 对象/桌面结构化数据
- [ ] P95 本地 ≤8s（mock/实测）；真实 qwen 单独记录

## 4. 通过标准
- 路由/降级/离线意图/测试/文档齐全；mock/录制达标；
- 真实 qwen 评测未跑则明确标“条件通过，待 soak 后”；
- 全量测试 PASS/0 warning、manifest 150、VM 零变更；
- 未解风险：qwen 1.5b 能力上限、mock vs 实测、云依赖、本地服务单点。
