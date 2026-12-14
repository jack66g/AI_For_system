# W77f 发布执行清单（主会话亲自跑，按序）

前置：W77d/W77e 实现完成并通过主会话验收（干净构建 0 warning + run_all 全绿 + audit）。

## 1. 主会话验收（不信子智能体自报）
- [ ] L1 正典树 flock 构建干净产物（make -j1），0 warning，记录 aikernel-shell/aik-sandbox/aikernel-api md5
- [ ] tests/run_all.sh 全绿（含新增 test_model_lifecycle / clarify 2.0 用例）；数字亲数
- [ ] audit_capabilities.py --check PASS；tools.json 工具数=156、域=8（model 域 +5）
- [ ] 抽查：aik model catalog/recommend 真跑（L1 无模型环境，recommend 按硬件给 top-3）；clarify 评分/去重/自动默认手工触发一次
- [ ] grep 出厂树+agent 树：无 alpha.11.0 残留串、无 qwen2.5:1.5b 残留引用（除历史注释/CHANGELOG 类）

## 2. 严格审查
- [ ] 秘密扫描（对变更文件集：key/token/password 模式，排除测试假 key）
- [ ] 死代码核查：新文件都有构建/测试引用；无孤儿
- [ ] 变更 diff 审读（主会话抽读关键文件：onboarding 流、install 的 D2 闸、auto-default 的 authorization 排除）
- [ ] GPL/License：model-catalog.json 无 license 违规内容（条目只含事实信息）

## 3. 仓库（GitHub jack66g/AI_For_system）
- [ ] L1 导出变更 → aikernel-repo-alpha11 同步（或重新导出到 clean 树）；.gitattributes LF 纪律
- [ ] manifest 重生成（MANIFEST.sha256/SOURCE-MANIFEST.json 从 git index blobs），数字核对（1033+新增-N删除）
- [ ] commit（信息含 W77d/e 概要）→ bundle → 宿主中转（md5 核）→ fetch/push main
- [ ] tag v0.1.0-alpha.12.0（annotated）push
- [ ] 新 clone 验证 manifest 全过

## 4. ISO alpha.12.0
- [ ] 工厂 tar 重打（无模型 blob；contentcheck 断言工厂树无 /var/lib/ollama/models blob）
- [ ] w73-build-iso.sh VERSION=0.1.0-alpha.12.0 + bzImage md5 门禁不变（内核未动，a50cafa6）+ 新 factory tar md5
- [ ] grub-mkrescue 出 ISO（-j1，flock）；md5 记录
- [ ] qemu 冒烟：install 6/6、diskboot 6/6、contentcheck、deskcheck（qsmoke 脚本版本串换 alpha.12.0，新增断言：onboarding 云端优先路径、ollama 无预装模型）
- [ ] ISO 传宿主留档；alpha.11.0 ISO 留在 L1（引用正本）

## 5. VM 部署（服务级，不重启系统）
- [ ] 新 deploy_alpha12_vm.sh（仿 alpha11：宿主中转+md5 核+aikernel-api 重启 only）
- [ ] VM 侧模型清理：ollama rm qwen2.5:1.5b（释放 ~941M）；model.toml 只动 [local] 段（enabled=false/model 置空），绝不动/不显 [models.cloud] 的 key
- [ ] 新 aikernel-shell/tools.json/api 上线；冒烟：ai -p 一句话走云端、aik model catalog、clarify 一例
- [ ] 零变更核验：boot_id 不变、无计划外服务重启、audit 无失败

## 6. 归档清理（第二波，删除已完成后的归档项）
- [ ] L1 归档项按清点清单执行（aik-0930 等，确认后压缩或外移）
- [ ] 宿主 fix-w23~w61 压包归档
- [ ] 双侧 df/du 复测记录

## 7. 文档与记忆
- [ ] longterm/reports/W77D-IMPL.md、W77E-IMPL.md、ALPHA12-RELEASE.md + evidence/w77d|e|f
- [ ] BUGS.md：B-059 关闭（预装移除）、B-074 口径更新、新增发现项
- [ ] MASTER-PLAN.md：W77d/e/f 进度、alpha.12.0 状态
- [ ] longterm/README.md 索引更新；记忆 remember 关键结论
