# alpha.10 发布执行手册（soak 后按序执行）

> 仅作执行清单；每一步以实际输出为准，失败即停、写 BUGS，不带病发版。
> soak 截止：**2026-10-21T21:25:00+08:00**。
> 执行状态（21:30）：步骤 1 soak **PASS**、步骤 2 VM 部署 **OK**；步骤 3 50/workday **运行中**；步骤 4/5 待执行。

## 0. 环境

```bash
# Windows Git Bash -> L1
ssh -o BatchMode=yes -o IdentitiesOnly=yes \
  -o UserKnownHostsFile=Windows 用户目录/aik-ssh/known_hosts \
  -i "$HOME/.ssh/aikernel_ed25519" ⟨USER@HOST-1⟩
# 生产 VM（只读/部署；重启仅 A/B）
ssh ... ⟨USER@HOST-2⟩
```

## 1. soak 收口

```bash
# L1
python3 ~/aikernel-longterm/harness/soak_report.py 2026-10-20T21:25:00
# 期望：0 reboots / 0 failed / 0 dmesg / 0 dropped/resyncs/predrain；RSS 斜率 <5MB/h
```

- 拉回 `stability.jsonl`、`telemetry.jsonl`、soak report 到 Windows `longterm/evidence/soak-alpha10/`。
- 更新 `BUGS.md` B-035 verified；更新 `ALPHA10-CHECKLIST` 第 2 节。

## 2. 部署生产 VM（不重启 VM、不 A/B）

从 **Windows 宿主**执行（L1→宿主→VM 中转，逐件 md5）：

```bash
cd "C:/Users/〈账号〉/Desktop/AIKernel_rescue/longterm/harness"
bash deploy_alpha10_vm.sh --post-soak
```

期望：`ALPHA10_DEPLOY_OK`；日志 `longterm/reports/alpha10-deploy-<ts>.log`。
脚本会：备份旧件、装 `12ba538f`/tools150/8/sandbox7/57/seed166、`systemctl start sme-seed`、装 `/opt/aikdesktop` + `aik-desktop.service`、restart `aikernel-api`，并核：
- API `/health` 200、`/tools` 150/150/desktop20；
- 8091 仅 loopback、health200、screenshot503、power501；
- `/var/lib/aikdesktop` 700 aikdesk、UID 998；
- boot_id 不变、failed=0、shell 可启动。

若失败：脚本打印 `ROLLBACK_BACKUP`，按备份恢复 userland 并 restart API；不要重启 VM。

## 3. 50 场景 + workday（VM）

前置：VM 已是 alpha.10（第 2 步通过）。在 L1 执行（runner 由子智能体交付，主会话复核后）：

```bash
R=~/aikernel-longterm/alpha10-prep/regression/run_alpha10_regression.sh
bash "$R" --run-50
bash "$R" --check
bash "$R" --run-workday
bash "$R" --check
```

- `-y` 只映射 D2 短租约；**不发全局 D3 lease**；perm-03 host python3 的 D3 `CONFIRM_REQUIRED` 是预期。
- 目标：M1 50/50、M5 100%、M3 有效 ≥98%、P95 ≤30s；workday 20 轮 0 卡死/无连续压缩/恢复≥2轮。
- 证据：`~/mbedtls-trim-evidence/logs/fix-alpha10/regression/`。

## 4. 真实 qwen（L1，非生产 VM）

```bash
# 仅主会话启动 ollama，nohup 防 SSH 退出
nohup ollama serve >/tmp/ollama-w77.log 2>&1 &
sleep 3
curl -s http://127.0.0.1:11434/api/tags | head -c 500

cd ~/aikernel-longterm/fix-w77/eval
python3 qwen_eval.py --prepare-only --agent-dir ~/linux-6.18.39/agent/ai \
  --out ~/mbedtls-trim-evidence/logs/fix-w77/qwen-eval-prep/prepare-post-soak.json
OUT=~/mbedtls-trim-evidence/logs/fix-w77/qwen-eval-$(date +%Y%m%d-%H%M%S)
python3 qwen_eval.py --run --post-soak --agent-dir ~/linux-6.18.39/agent/ai \
  --out-dir "$OUT" 2>&1 | tee ~/mbedtls-trim-evidence/logs/fix-w77/qwen-eval-prep/run.log
```

- 门槛：文本 ≥80%（16/20）、P95 ≤8s、期望工具合法调用 ≥10/15。
- `AIKERNEL_OFFLINE_INTENTS=0` 是纯模型口径；生产仍优先离线。
- 结束停止 ollama；拉回 `qwen-eval.json`/`route.jsonl`。

## 5. alpha.10 ISO（soak 后，L1）

```bash
# 1) 出包（root；不在 soak 期间做）
~/aikernel-longterm/aik-sudo.sh bash ~/aikernel-longterm/w73-build-iso.sh
# 期望：shell binary md5 12ba538f、tools150、motd alpha.10.0、desktop server/unit、
#       initrd e826546c、grub alpha.10.0、ISO_BUILT

# 2) qemu 四件套（sudo wrapper 按 qsmoke 内部）
python3 ~/mbedtls-trim-evidence/logs/fix-alpha10/qsmoke-alpha10.py install
python3 ~/mbedtls-trim-evidence/logs/fix-alpha10/qsmoke-alpha10.py diskboot
python3 ~/mbedtls-trim-evidence/logs/fix-alpha10/qsmoke-alpha10.py deskcheck
python3 ~/mbedtls-trim-evidence/logs/fix-alpha10/qsmoke-alpha10.py contentcheck
```

- 期望：install 6/6；diskboot 6/6；deskcheck active/enabled/loopback/health200/screenshot503/power501/state/UID/disable/reenable/ai_core 全 True；contentcheck 150/20desktop/seed166/全部 md5/state/softdog 全 True。
- 证据：`fix-alpha10/{install,diskboot,deskcheck,contentcheck}*.log`。
- 失败：保留 qemu 日志/磁盘，登记 BUGS；不发布。

## 6. 归档与报告

```bash
# alpha.9.0 -> archive/iso；记录 md5/size
mkdir -p ~/archive/iso
cp -a ~/AIKernel-0.1.0-alpha.9.0-x86_64.iso ~/archive/iso/
md5sum ~/archive/iso/AIKernel-0.1.0-alpha.9.0-x86_64.iso
```

- 更新 `FINAL-REPORT.md`（alpha.10 基线）、`MASTER-PLAN.md` §2/§10、`BUGS.md`、`ALPHA10-CHECKLIST.md`、`ALPHA10-PREP.md`、`W74-W75-ROLLOUT.md`。
- 关闭 B-057/B-058（仅当 VM+qemu 均通过）；B-068 qemu 通过后 verified；B-059 按真实 qwen 结果更新。
- Windows/L1 双向同步，核 md5。
- 回归不通过前不开 beta（W78）。

## 7. 红线

- 宿主 Windows「记忆插件」只读，只用 MCP。
- 不落密钥/密码；不复述密码。
- 生产 VM 不重启；重启只走 A/B；破坏性演练只在 qemu。
- 不杀 L1 8080/9999/9443；不双远端 scp；最多 2 路子智能体/flock。
- W76 是 Web demo，不是真 OS 桌面；截图 503、power 501 如实报告。
