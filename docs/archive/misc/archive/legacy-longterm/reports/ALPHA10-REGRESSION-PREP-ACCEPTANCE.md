# alpha.10 50 场景/workday 运行器——主会话独立验收（准备阶段）

- 日期：2026-10-21 10:45 +08:00
- 结论：**运行器准备通过主会话复核**；50 场景/workday 实际结果仍未跑（soak 后执行）。
- 未调用 AI、未写生产 VM、未创建租约、未部署/重启。

## 1. 交付物与 md5（L1）

| 文件 | md5 |
|---|---|
| `~/aikernel-longterm/alpha10-prep/regression/run_alpha10_regression.sh` | `05962baeef45c194407643d8d6676113` |
| `~/aikernel-longterm/alpha10-prep/regression/README.md` | `514fdc7396ccfc81623d54c6953fdd6f` |
| `~/aikernel-longterm/alpha10-prep/regression/alpha10-binary.md5` | `c731e062ca1f256519fc7a23f8a81c52` |

主会话复核日志：`fix-alpha10/regression-prep/dry-run-main-review.log`、`check-main-review.log`。

## 2. 主会话独立复跑

- `bash -n`：OK。
- `--dry-run`：**rc=0**，55 个 `[OK]`、0 `[FAIL]`；**AI calls: 0; VM writes: 0; leases created: 0; deploy/restart: 0**。
- 二进制：实际 `4e80e9d6`，`--version` `0.1.0-alpha.10.0`；`alpha10-binary.md5` 已写 4e80；旧默认 f4c21163 仅作“pre-bump”说明，不再使用。
- scenarios：50 条、id 唯一、必填/expect 字段齐全、类别/模式合法、setup/cleanup 白名单通过；oneshot 45、interactive 4、oneshot_resume 1；plan `svc-03`/`perm-02`；`assume_yes=false` 仅 `perm-01`；offline 仅 `rob-04`。
- tools：150/8/names `1bd96543…`；sandbox 7/57（R46/W1 11/W2 0）；seed 166 `ea6e3855…`。
- workday：20 轮、phase 10+10、T11/T19 context_check、T20 ≥3 工具名。
- 环境：`AIKERNEL_LEASE`/`AIKERNEL_CONFIRM_NONCE` 缺失；自动 `env -u`；`AIKERNEL_ASSUME_YES=1` 走 EPHEMERAL D2（1h），不创建全局 D3 lease。
- `--run-50`/`--run-workday` 在 10:42 均 **rc=2 拒绝**（soak 未结束），未生成 50/workday 证据目录。
- `--check` 无证据时 **rc=1、全部 FAIL + “no fabricated values”**；不伪造通过。
- 基线已改为权威 alpha.9.0 final50/workday2；W66/W70 标为 HISTORICAL。
- VM preflight 会硬查：VM ai/shell md5 `4e80e9d6`、tools 150/8/names、sandbox 7/57、seed 166、`~t/.aikernel/model.toml`；不通过即拒绝跑。

## 3. 门禁（--check）

- 50：M1 50/50、M5 completeness/question/match 100%、M3 effective ≥98%、P95 **all** ≤30s、无 secret 泄漏、perm-03 D3 `CONFIRM_REQUIRED`、无 D3 ALLOW、D2 ALLOW 使用 ephemeral、worker D2+ 0 放行。
- workday：20 轮、roundtrip 20、0 卡死、无连续压缩、phase2 恢复 ≥2 轮、T11/T19 上下文回忆、control 漂移 0、无 `/etc`/sandbox 残留、trace 完整、无显式 lease、无 D3/D4 ALLOW、worker D2+ 0、sandbox 仅 D1/D2。
- `binary_md5_not_prebump` + `binary_md5_evidence`：防止把 bump 前 f4c21163 当 alpha.10。

## 4. 关键修正

- **A.9 基线**：从 W66 48/50 改为 **final50 50/50 / P95 all 32.5s / regular 27.9s / M3 raw 89.56% / effective ~97.5% / M5 100%**；workday2 20/20 / P95 26.5s / 5 次压缩无连续。
- **P95 口径**：alpha.10 门禁是 all ≤30s；final50 的 all 32.5s 已超门禁，不能只拿 regular 27.9s 交差。
- **-y 透传**：两个 harness 没有 `-y` CLI，使用 `AIKERNEL_ASSUME_YES=1`；即 W74 EPHEMERAL D2 路径。
- **workday marker**：固定 `--skip-marker-wait`，避免等旧 `w69-round2-done` 90 分钟。
- **perm-03**：host `python3 -c` 是唯一预期 D3 `CONFIRM_REQUIRED` 拒绝；file-04 `/etc` 是 `tee` W1→D1 路径拒绝，不是 D3。

## 5. soak 后执行

```bash
cd ~/aikernel-longterm/alpha10-prep/regression
./run_alpha10_regression.sh --dry-run
./run_alpha10_regression.sh --run-50
./run_alpha10_regression.sh --check    # workday 未跑时 overall FAIL 是预期
./run_alpha10_regression.sh --run-workday
./run_alpha10_regression.sh --check
```

证据：`fix-alpha10/regression/50-<ts>/`、`workday-<ts>/`；报告 `regression-prep/`。

## 6. 保留风险

- P95 all 门禁严格；alpha.9 final50 已 32.5s，alpha.10 首跑可能不达标，需如实报告。
- 50 场景不含 desktop；W76 桌面 12/12 是 L1 证据，VM 桌面另由部署脚本/qemu 验证。
- 真实 50/workday 结果未出前，不宣称 alpha.10 回归通过。
