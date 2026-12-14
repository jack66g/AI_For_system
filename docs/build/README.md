# docs/build/ — 构建与出厂对账文档

构建、打版与出厂资产的对账文档归本目录：出厂溯源（即所编对账）、第三方件锁定、
可复现构建对账与出厂树成分盘点。构建与打版的**操作正文**不在文档里，入口是仓根
[BUILD.md](../../BUILD.md)；版本与发布文件的真值在 `build/`（用法与文件表见
[build/README.md](../../build/README.md)）。

| 文件 | 内容 |
| --- | --- |
| [FACTORY-PROVENANCE.md](FACTORY-PROVENANCE.md) | 出厂「即所编」对账（ENG-14）：镜像内容与源码提交逐件对账 |
| [THIRD-PARTY-LOCKS.md](THIRD-PARTY-LOCKS.md) | 第三方件锁定清单：字段口径、组件总表、已知缺口与出库方案（清单真值是 `build/third_party.lock.json`） |
| [build-reproducibility.md](build-reproducibility.md) | 可复现构建对账（BUILD REPRODUCIBILITY） |
| [factory-tree-components.md](factory-tree-components.md) | 出厂树成分盘点（FACTORY TREE COMPONENTS） |

相关规范：[文档规范](../standards/documentation-standard.md) · [项目文档入口](../README.md)
