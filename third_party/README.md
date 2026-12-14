# third_party/ — 上游第三方源码（原样随车）

本目录只放随仓携带的上游第三方源码、其许可证与生成文件，**原样保留，不做项目内
改动**。各件的来源、版本、哈希、许可与出厂树路径的真值是 `build/third_party.lock.json`
（字段口径、组件总表与已知缺口见[第三方件锁定清单](../docs/build/THIRD-PARTY-LOCKS.md)）。
供应商源码与许可证随上游留存的规矩见[工程文件树手册](../docs/standards/source-tree-handbook.md)。

| 子目录 | 内容 |
| --- | --- |
| `mbedtls/` | Mbed TLS 上游树（密码原语与 TLS/DTLS 库），保留上游目录结构、许可证与文档；上游说明见 [mbedtls/README.md](mbedtls/README.md) |
| `sqlite3/` | SQLite amalgamation（`sqlite3.c`、`sqlite3.h`）；来源、版本与哈希见 [sqlite3/PROVENANCE.md](sqlite3/PROVENANCE.md) 与 `sqlite3/SHA256SUMS` |
| `linenoise/` | 行编辑库 linenoise（`linenoise.c`、`linenoise.h` 与上游许可证） |

相关规范：[第三方件锁定清单](../docs/build/THIRD-PARTY-LOCKS.md) · [工程文件树手册](../docs/standards/source-tree-handbook.md)
