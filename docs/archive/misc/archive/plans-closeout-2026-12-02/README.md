# 2026-12-02 计划收口归档

按 [backlog §5](../../../plans/integrated-system/backlog-2026-12-02.md) 的归档规则建立：
已完成且已入台账的计划保留原相对路径归档，原件字节不改写，不物理删除。

## 批次内容

| 文件 | 原路径 | 说明 |
|---|---|---|
| [source-tree-cleanup-draft.md](docs/plans/integrated-system/source-tree-cleanup-draft.md) | `docs/plans/integrated-system/source-tree-cleanup-draft.md` | ENG-03 已毕（[task-book](../../../plans/integrated-system/task-book.md) ENG-03 行），文末有施工结果；现行任务状态以 task-book 与 [12-01 合并台账](../../../ledger/daily/2026/2026-12-01.md)为准。 |
| [polish-2026-11-30.md](docs/plans/integrated-system/polish-2026-11-30.md) | `docs/plans/integrated-system/polish-2026-11-30.md` | B0–B7 已完成；B7 已收口 v5。已加“历史施工计划”头；B7 待拍板项已抽到 backlog §3/§4 与 task-book 待拍板表。 |
| [ledger-before-merge-2026-12-01.md](ledger-before-merge-2026-12-01.md) | `docs/ledger/daily/2026/2026-12-01.md`（合并前） | 2026-12-01 台账合并前原件（485 行）；合并正本见 `docs/ledger/daily/2026/2026-12-01.md`。 |
| [task-book-before-v1.51.md](task-book-before-v1.51.md) | `docs/plans/integrated-system/task-book.md`（v1.50） | task-book v1.50 原件（1,199 行）；v1.51 见 `docs/plans/integrated-system/task-book.md`。 |

归档件内的相对链接以原位置为参照，直接打开可能失效；查现行入口用
[计划目录](../../../plans/README.md)与[台账索引](../../../ledger/README.md)。

## 清单与校验

- `MANIFEST.sha256`：本批四件归档/备份的 SHA-256（两空格分隔，相对本目录）。
- 校验：在本目录执行 `sha256sum -c MANIFEST.sha256`。
- 移动前 `source-tree-cleanup-draft.md` 的 SHA-256 为
  `231a270301771689f95484dd1dccc74877be88d5f5389fc6580d433f4b065512`，移动后复算一致。

## 恢复方法

```sh
# 在工作区根（AIKernel_rescue）执行
cp docs/misc/archive/plans-closeout-2026-12-02/docs/plans/integrated-system/source-tree-cleanup-draft.md \
   docs/plans/integrated-system/source-tree-cleanup-draft.md

# polish 回滚（B7 已收口；仅在回退时用）
cp docs/misc/archive/plans-closeout-2026-12-02/docs/plans/integrated-system/polish-2026-11-30.md \
   docs/plans/integrated-system/polish-2026-11-30.md

# 台账回滚（会覆盖已合并的唯一正本，仅在回退时用）
cp docs/misc/archive/plans-closeout-2026-12-02/ledger-before-merge-2026-12-01.md \
   docs/ledger/daily/2026/2026-12-01.md

# task-book 回滚（会覆盖 v1.51，仅在回退时用）
cp docs/misc/archive/plans-closeout-2026-12-02/task-book-before-v1.51.md \
   docs/plans/integrated-system/task-book.md
```

两份备份的文件名与原路径文件名不同，按上面的目标路径恢复；恢复后按
`MANIFEST.sha256` 复核。

## 未归档（保留原位）

- `acceptance-plan.md`、`maintenance-2026-12-05.md` 与各 README：方法册、未来窗口、
  导航，按规则保留原位。
