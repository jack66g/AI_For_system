# tools/ — 可复用脚本（宿主侧）

规则：这里只放会被再次使用的宿主脚本。一次性补丁、旧版本部署与生成器移入 `archive/`，不在此目录。

| 脚本 | 在哪跑 | 用途 | 备注 |
|---|---|---|---|
| `w78_secret_scan.sh` | L1（脚本内 `cd` 到仓库） | 提交前密钥扫描 | 命中即阻断提交；口令模式已改为运行时从环境读取 |

## 已退役

`deploy_alpha13_vm_remote.sh`、`w78_make_qsmoke_alpha13.py`、`w78_regen_manifests.py` 于 2026-11-30 移入
`archive/2026-11-30-root-workstations/tools-retired/`：分别绑定 alpha.13 生产部署、旧 qemu 冒烟和旧的
两清单生成逻辑。顶层 `MANIFEST.sha256` 现由 `git ls-files` 与逐文件 SHA-256 重新生成；`SOURCE-MANIFEST.json`
保留为历史发布流水账，`build/sbom_check.sh` 对其无哈希面按既有约定跳过。

## 调用约定

- 从宿主调用远端脚本：`ssh -i ~/.ssh/aikernel_ed25519 <user>@<ip> 'bash -s' < tools/xxx.sh`
- 修改这些脚本前先看它们写死的绝对路径（`/home/<user>/...`、`/usr/local/bin/...`）。
- 这里不放大体积产物、不放入口密码或 API key。
