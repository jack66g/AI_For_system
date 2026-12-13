# 工程文件树手册 §7 · 2026-11-30 归位对照（已归档）

> 归档说明（2026-12-13，R06-9 / 合并对照表源码树手册行）：本件是 `source-tree-handbook.md` §7 的一次性归位对照记录，随手册拆分归档；正文仅按 G4 把宿主家目录前缀 `~/` 改为泛称并就地标注。现行手册见 [docs/standards/source-tree-handbook.md](../../standards/source-tree-handbook.md)。归档件随归档索引登记（单 F）。

## 7. 2026-11-30 归位对照

| 旧路径 | 新路径或去向 |
| --- | --- |
| `agent/ai/occ/` | `user/ai-runtime/occ/` |
| `agent/ai/{runtime,provider,local,cloud,config,trace,policy,shell,sandbox,i18n}/` | `user/ai-runtime/` 同名目录 |
| `agent/ai/tools/`（执行器与注册表） | `user/ai-runtime/executor/` |
| `agent/ai/tools/`（门禁与审计） | `tools/` |
| `agent/ai/include/` | `user/shared/include/` |
| `agent/ai/third_party/`、`agent/ai/third_party_ui/linenoise/` | `third_party/` |
| `agent/ai/aistreamd/` | `user/services/event-stream/` |
| `agent/ai/{aipd,apic,tlsgw,aikctl}/` | `user/services/{aipd,api,tls-gateway,aikctl}/` |
| `agent/ai/aikime/` | `user/input-method/aikime/` |
| `agent/ai/tests/` | `tests/ai-runtime/suite/` |
| `desktop/`、`agent/ai/desktop/` | `user/desktop/web-demo/` |
| `agent/ai/aikd/`（退役 Python 遥测）、`agent/ai/build-rootfs.sh`、W48 说明与旧 runner | 宿主 `archive/repo-retired-2026-11-30/`（含 SHA256SUMS；归档说明去家目录前缀） |
| `w6i-tools/`、`build/w17*/`、`build/w73*`、`build/w76*`、`build/w77*`、`build/w78*`、`build/deploy/`、`build/monitor/` | 宿主 `archive/repo-retired-2026-11-30/`（含 SHA256SUMS；归档说明去家目录前缀） |

旧路径的活文档引用已在本轮改正；历史台账、历史原卷和 `docs/misc/archive/` 保留当时口径。
