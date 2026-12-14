# W75 主会话独立验收结果（最终，W76 后重跑）

- 日期：2026-10-21 00:05 +08:00（L1 时间）
- 对象：W75 全知/全能清单（只读审计）
- 结论：**W75 作为审计波次通过**；W76 落地后最终重跑完成，P0 开放缺口为 0；语义化全知仍未达 alpha.10 目标（70.1% / typed 10.3%）。
- 未改生产代码、未部署/重启 VM；W75 窗口 450 文件源码 before/after 一致。

## 1. 最终数字（W76 后）

```text
W75 CHECK PASS
objects=97 read_any=94/97 (96.9%) direct=87 (89.7%)
semantic_structured=68 (70.1%) write=70/75 (93.3%)
gaps=33 (P0=0 P1=13 P2=15 P3=5 closed=3)
tools=150 domains=8 desktop=20 seed=166
```

- 对象：97（15 类）；无原始读路径 3 个：FS-10 磁盘配额、DISK-03 SMART、DT-06 桌面输入历史（输入动作已有 D2 工具，窗口文本可经 DT-03 观察）。
- 工具：150/8 域（desktop 20）；exec 97、沙箱 7 工具/57 命令/0 W2；注册/实现差异 0。
- 缺口：33；P0 **0**；P1 13、P2 15、P3 5；关闭 3（G-001 能力缺口、G-002 桌面、G-015 桌面写路径）。
- 保留：G-001 租约残余硬化 P2（B-044…B-051）；G-033 电源 501 unavailable（W84）；语义化 G-036 仍是 alpha.10 硬门禁。
- F-013/F-014/F-015/F-018/F-020 已关闭/不再触发；F-006/F-007 缺二进制仍：L1 15、VM 16；F-008…F-012/F-017/F-019 文档/探测/PSI 残余。

## 2. 独立复核

- `--check` 两次输出完全一致（`check.txt` == `check_run2.txt`）；JSON 归一化 diff none。
- W76 最终窗口 450 文件 `source-hashes-w76final-before/after` 完全一致（23:59:08–23:59:36）；W75 未写生产源码。
- 相对 W74 树（449 文件）W76 修改 12、新增 1（`tests/test_desktop_tools.c`）；W74→W76 的代码变化是 W76 交付，不是 W75 写入。
- `tools.json` 150/8、names hash `1bd96543…`、seed 166；`tools-sandbox.json` 仍 7 件/57 命令。
- 8091 只读探测：仅 127.0.0.1；windows/clipboard/screenshot/input 200/400 语义正确；power 501 unavailable。
- 生产 VM 未部署/未重启；`ai aa58b09f`、0 failed；`AIKernel/**`/`sandbox/**` 0 变更。

## 3. 验收判断

| 维度 | 结果 | 判断 |
|---|---|---|
| 脚本可复现 | `--check` PASS；两次一致 | 通过 |
| 生产源码零改动 | 450 文件 hash 一致 | 通过 |
| 矩阵/缺口证据 | 每对象有证据；33 缺口分级；P0=0 | 通过 |
| 读覆盖 | 96.9%（含 W2/逃逸）；直连 89.7% | 达到“有读路径”目标 |
| 写覆盖 | 93.3%（70/75，Principal-only 不计） | 通过 |
| 语义化 | 结构化+语义 70.1%；typed 10.3%；26 raw | **未达 alpha.10 “语义化全知”目标** |
| 桌面 | W76 20 件 desktop_*、10/10、56/0 | G-002/G-015 关闭；Web demo 残余 W84 |
| 租约 | W74 落地；G-001 P2 残余 | 通过 |

## 4. 后续

1. **W77 本地大脑/离线**：语义化 raw 26 个、trace 训练导出 CLI-only（G-003）；先消费 97 对象/桌面结构化数据与 trace schema，不把 raw `cat` 当世界模型。
2. 语义化缺口（G-036）仍是 alpha.10 硬门禁：70.1% / typed 10.3% 不能冒充全知。
3. P1/P2 缺口分批进入 W82（记忆世界模型）、W84（包/身份/unit/真桌面）、W85（硬件/SMART/LVM）、W83（安全/跨用户）。
4. W76 后 W75 不再重跑，除非 tools/对象目录再次变化；W77 不应改 tools.json（保持 150/8）。

## 5. 证据

- `~/aikernel-longterm/reports/W75.md`（最终段）
- `agent/ai/docs/OBSERVABILITY-MATRIX.md`、`CAPABILITY-GAPS.md`、`tools/audit_capabilities.py`
- `fix-w75/`：`audit.json/audit.md/matrix.md/gaps.md`、`check.txt/check_run2.txt`、`diff.txt`、`source-hashes-w76final-before/after.txt`、`source-hash-diff-w76-landed.txt`、`w76-final-probe.txt`
- W76：`reports/W76.md`、`W76-ACCEPTANCE-RESULT.md`、`fix-w76/`
