# W77d 实现报告：云端优先 + 本地模型生命周期（2026-10-23）

战略（用户 2026-10-23 拍板）：移除预装 1.5B；首启云端优先；本地模型按需安装（指令或云端大模型协助下载）；推荐 7B 级 + 讯飞星火 X2.5（原生 1M ctx，Apache-2.0）。设计契约 `reports/W77D-DESIGN-ADDENDUM.md`。

## 交付
- `aik model` 7 子命令（catalog/recommend/install/remove/switch/rollback/benchmark），单源引擎 `shell/commands/model_lifecycle.{c,h}` + 交互层 `cmd_model_lifecycle.c`
- 总线 +5 工具（model 域）：catalog_list/recommend=D0、benchmark=D1、install/remove=D2（ai_lease_gate 实测 CONFIRM_REQUIRED danger=D2；非 root tier 拒绝）；工具 151→**156**、域 8→**9**、seed 167→**173**
- onboarding 云端优先：预设 5 项只预填 URL/不内置 key/隐藏输入（termios+explicit_bzero）/live 1-token 连通测试/失败仅重试或跳过（跳过不写 .onboarded，下次再引导）
- 目录 `tools/model-catalog.json`（2026-10-23 ollama.com 逐条核对）：spark-x2.5:4b/1.7b（1M ctx）、spark-x2.6:4b、qwen3:8b、qwen2.5:7b、llama3.1:8b；spark2_5 架构需新版 ollama 的风险已写入 notes，install 装后验证（manifest+小推理 ping），失败清理+如实报错+给替代
- 移除预装 6 连锁点全落：工厂模型 blob 941MB、aik-reset 模板、出厂 model.toml、build_guest_initramfs.sh、build-rootfs.sh（主会话补修）、ai_route_ensure_local_model（无本地→不可用，路由保持 cloud，绝不伪造）

## 验收（主会话亲核）
- clean 重建 0 warning；`tests/run_all.sh` **40/40**；audit **PASS**（156/9/173，期望常量由主会话修复：EXPECTED_TOOLS/DOMAINS/SEED_KINDS/SHA + CHANNEL_CASE 增 model）
- test_model_lifecycle 33 ok；test_onboarding_cloud 3 场景；test_w77_route 57 PASS（+4 新 ensure_local）
- 抽查：`model catalog`（6 条+why）、`model recommend`（16GB/dGPU→spark-x2.5:1.7b top1，含 fit/note）管道方式真跑通过
- 独立审查 10/10 PASS（秘密扫描/D2 闸/onboarding 不假配/路由不伪造/残留/死代码/一致性/测试质量/i18n）

## 偏离与记录
- run-w48-tests.sh 修复源清单至 31 PASS/1 预存在失败（sysctl-root，对照实验证明 W74 时代即失败）；运行时覆写了 `~/mbedtls-trim-evidence/logs/fix-w48/tests-w48.log`（证据卫生事故，旧日志已不可恢复，特此记录）
- 2GB 极限机仍可装 ram_min≤total 的条目（门控语义），测试按此口径
