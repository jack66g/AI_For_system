# alpha.12.0 发布报告（W77d/e/f，2026-10-23）

## 交付物
| 项 | 值 |
|---|---|
| ISO | `AIKernel-0.1.0-alpha.12.0-x86_64.iso`，740,706,304 B（706MB，比 alpha.11 小 1.2GB），md5 `27bdfe30b6cf0ccfee675d1ffbbc240b` |
| Shell | `aikernel-shell`/`ai` md5 `784cc0f014409cfdd8186f95c557dcd0`，版本 0.1.0-alpha.12.0 |
| API | `aikernel-api` 不变 `e007a7d9d9e8cd9e81ec977d92bd9056`（v3） |
| 沙箱 | `aik-sandbox` 不变 `2fff618051be53bd6187b96ad11c9206` |
| 注册表 | **156 工具 / 9 域 / 20 desktop / seed 173**（names_sha256 1999f820…） |
| 工厂 tar | 698,347,520 B，md5 `8aae5ee68574a04e43eeed4a6674c081` |
| 内核 | 未动：6.18.39 #59，bzImage `a50cafa6285bbef0f0a2011923481d8f`，overlay 168 不变 |
| 仓库 | GitHub main `5961bef`，tag `v0.1.0-alpha.12.0`（c3f8bff）；1043 源文件/4 符号链接；全新 clone manifest 1043/1043 |

## 门禁
- L1 clean 重建 0 warning；run_all **40/40**；audit **PASS**
- clarify：33 测试函数 188/0；gate 9 场景 31/31（missed=0/unnecessary=0）；API 33/0 + 21/21 + e2e 30/30
- model 生命周期：33 + onboarding 3 + route 57（+4）
- qemu：install **6/6**、diskboot **6/6**、contentcheck **49/49**（新增断言：root_authkeys=0、ollama_blob=0、model_catalog=1+md5）、deskcheck **15/15**
- 独立审查 10/10 PASS；秘密扫描 0 命中（工厂 api_key 全空占位，root 侧已 root 复核）

## 战略变更（用户拍板）
1. **移除预装 qwen2.5:1.5b**：ISO/工厂/VM 三处清零；出厂 ollama 引擎保留（按需 pull）
2. **云端优先**：onboarding 必经云端配置（live 连通测试，跳过则持续再引导，绝不静默假配）
3. **本地模型按需安装**：`aik model` 7 子命令 + 5 个总线工具（D0/D1/D2 lease 闸），云端大模型可代用户安装；推荐目录：星火 X2.5-4B/1.7B（1M ctx）> X2.6-4B、qwen3:8b、qwen2.5:7b、llama3.1:8b（硬件门控排序）
4. **询问意识 2.0**（见 W77E-IMPL）

## 生产 VM 部署（2026-10-23，服务级，零重启）
- `deploy_alpha12_vm.sh --w77d`：md5 全对、seed 差分 added=6、**ollama rm qwen2.5:1.5b**（列表空）、[local] 中和（enabled=false/model=""，[models.cloud] 未触碰）、model.toml 600
- API 156/156（model_* 5）、desktop 20、/clarify 404 语义保持、catalog/recommend 冒烟过
- boot_id `be478eca-3d85-4d2a-afc7-d247c0fab8e1` 不变；failed_units=0；备份 `~t/aik-alpha12-backup-20261022T211518`
- 云端真实回环：route decision=cloud provider=openai_compatible，模型正确回答"推理在云端、工具在本机"
- VM 磁盘 15%（1.5B 移除后）

## 清理（两波）
- 第一波（删除）：L1 66G→40G（89%→55%）：重复 ISO/factory tar、3 个 .bak、w10a/w11 旧件、archive/iso 4 个零引用 ISO、pristine-6.18.39、ollama-dl 2.4G；宿主 31G→6.2G（alpha.9 ISO、12 个旧 ISO、.tmp、src tar 副本）。被引用 md5 正本核验在位。
- 第二波（归档/删除）：见 `evidence/w77f/cleanup-20261023.md` 第二波小节
- 工厂 root/ 残渣清除（212MB）：rafile(209MB)/ssh_hog/ssh_dd/ai_act_flip/t3 证据/01_oom~07_reclaim/w4a 脚本/陈旧 tools.json 副本/乱名文件/persistence-proof/aikctl 副本/aik2；**安全修复：出厂不再携带 root/.ssh/authorized_keys**（B-095）
- run_all.sh 收敛至 agent/ai/tests/；README/BUILD 更新 alpha.12.0

## 已知事项
- spark2_5 自定义架构需较新 ollama；install 预检失败会如实报告并建议替代（目录 notes 已标注）
- qwen3:8b 页面未标 ctx，按官方 32K 记录（notes 如实标注）
- diskboot GRUB 裸串超时走菜单回退断言——与 alpha.11 行为一致，非回归
- 工厂 var/lib/ollama/.ollama/id_ed25519（ollama 宿主身份小文件）观察项，未清理
- B-091 run-w48 runner 已修至 31 PASS/1 预存在（sysctl-root，W74 时代即失败）
