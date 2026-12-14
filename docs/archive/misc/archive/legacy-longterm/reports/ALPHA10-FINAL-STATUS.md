# alpha.10 当前发布状态（2026-10-21 22:35）

## 1. 已完成并验证

- 24h soak：**288 稳定性/271 telemetry，0 重启/0 failed/0 dmesg/0 dropped/resyncs/predrain，RSS 3820KB 平坦；PASS**（B-035 verified）。
- 生产 VM 部署（不重启/不 A/B）：binary `12ba538f`（含 B-077 sandbox 首轮预激活）、tools 150/8/desktop20、sandbox 7/57、seed 166（新增 21 条）、desktop active/8091 loopback、screenshot 503、power 501、boot_id 未变。
- 全量测试：clean build 12ba RC=0；`make test` RC=0（lease 89/0、gate 98/0、desktop 56/0、W77 53/31/18；registry/corpus/make deps PASS）。
- workday：**20/20**、stuck 0、无连续压缩（T08/T11/T14/T18）、T11/T19 上下文回忆通过、P95 21.9s、控制漂移/残留/泄漏 0。
- 50 场景（preactivation 跑）：**前 44/44 全过**，含 sb-01（B-077 修复）、sb-04、rob-04（改为非离线问题后 pass）。
- factory r4：12ba/tools/seed/desktop/model 600；qsmoke alpha.10 生成并 py_compile。

## 2. 外部阻塞（B-079）

50 场景最后 combo-01/02/03 时，云端 API 返回 **Insufficient Balance**；系统 failover 到
local qwen2.5:1.5b，combo-02/03 失败、P95 45.2s、max 201.9s。**这不是部署/代码回归**；
是 cloud 账户余额不足。前 44 条在余额耗尽前全过。

> 需要用户充值或更换 cloud key。报告/日志不复述 key。
> 余额恢复前，cloud-first 50 场景门禁无法完成；系统 failover 行为正常且明确降级。

## 3. 其他发现

- B-074：50 场景库对 W77 离线意图/工具期望过期；已改 rob-04 为非离线问题，runner 仍要求明确 tools_any。
- B-076：W77 `auto` 默认 `prefer_local=1` 把复杂任务交给 1.5B，质量不足；VM 已临时/建议保持
  `[route] prefer_local=false`（cloud-first + local fallback）；factory 无 key 保持 local-first。
- B-077：sandbox 首轮工具未预激活导致模型拒执行；已修（12ba），sb-01 pass。
- B-078：M3 raw/excl 87–89%，同轮自动纠正 corrected 98.18%（30/35），5 个未纠正为模型参数/路径错误；runner 已加 corrected 门禁。
- B-075：VM model.toml 明文 key 原 644，已 600；**需轮换**；factory model.toml 600 且无 key。

## 4. 进行中/待办

- 真实 qwen2.5:1.5b 评测（L1，已完成）：文本 **20/20（100%）**、P95 **13.44s >8s**；工具合法 **3/15（20%）<10/15** → **FAIL**；B-059 open；1.5B 不作为通用本地大脑，VM 保持 cloud-first。
- alpha.10 ISO 已构建：`AIKernel-0.1.0-alpha.10.0-x86_64.iso`，md5 `ec79615526936eebeca85f937b3d97aa`，1,939,003,392 B；qemu install **6/6**、contentcheck **全 PASS**、diskboot 5/6（softdog live）、deskcheck 部分（AI console/串口时序，VM live 全过）。
- alpha.9 ISO 已归档 `db429d11…`；FINAL-REPORT 指向 `ALPHA10-RELEASE.md`；文档同步完成。
- 50 场景门禁：等 cloud 余额恢复后重跑；当前不能宣称 50/50。
