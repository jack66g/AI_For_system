# 归档总索引（工具生成）

> 本文件由 `tools/gen_archive_index.py` 生成，勿手改。重生成：`python3 tools/gen_archive_index.py --root <docs 目录>`；
> 校验：同命令加 `--check`（重跑输出与本文件逐字节相同才过，不同退出码 1）。
> 覆盖范围：`docs/archive/` 全部文件 + `docs/ledger/history/` 全部文件（本文件自身不列行）。
> 列：路径、字节、sha256、是什么、被谁取代、被谁引用。路径为 docs/ 起的仓内路径。
> 出处：R16 报告 §6/§7（已被取代表 13 行）、R16b 裁决 1（自称现行 4 条）、R16b still-current.tsv
> （被后波按名引用 19 条）、R16 §4（在用文档指向本批 204 处：路径有效 170、路径不存在 3、只写文件名 31；
> 目录级 misc/archive 160 行/17 份、work-frozen 263/8、attic 113/2、legacy-longterm 86/3、
> plans-closeout 17/10、kernel-interface-tables 14/2、refactor-chronicles 14/1、ledger/history 10/3）、
> R16 §5（64 份去重候选）、R16-10、merge-map G10 组备注。
> 「被谁取代/被谁引用」只记关系与位置，不引档案正文；敏感清理名单点名件（R16b sensitive.tsv）
> 只记路径/字节/sha256。
> 行尾：原卷带回车符的文件按 G3-D1/G2 例外登记（工作区正本字节不动，进仓按仓属性规范化为 LF，
> 规范化前后行数相同），在「是什么」列以（原卷带回车符 N 个…）注明。
> 政策（2026-12-14）：归档不再冻结——没用的归档件直接删、删除记清理台账（
> docs/ledger/registers/archive-cleanup-2026-12.md）；仍在用的保留；归档件正文不回改。

| 路径 | 字节 | sha256 | 是什么 | 被谁取代 | 被谁引用 |
| --- | --- | --- | --- | --- | --- |
| docs/archive/README.md | 7635 | d07d03a8f0f2739c4df158fc8e5e1ae769f4b729fa0389a0be12e4d40bcfdb26 | 归档入口页（本目录唯一写者=归档索引单，§20 总则 4）；2026-12-13 补记见文末追加节 | — | docs/README.md 归档行、台账首页等（改指归档位的落笔登记见交付目录 for-C-D-refs.tsv） |
| docs/archive/architecture/capability-matrix-w68-snapshot.md | 11017 | 37574e11c5f6065cd67b3e9cab9287fd6f5c10881aa218306741b9763add2d5e | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/architecture/console-stability-process-notes.md | 9722 | f71ceb5181b1592d995a7cb833529c9fd72c49d6d5fd3af539a8392f30cc3f77 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/architecture/include-topology.md | 21990 | 2406f977dbd8707cf5f4152cf82be9da6697df5277f1eb9829152a651c2ccd81 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/architecture/install-boot-flow-v5-snapshot.md | 6424 | 701816317225e3f3bdbcc2e7ecea5012aa313e6f9d12b60004fbc6a91533a9ea | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/architecture/source-tree-handbook-part7.md | 1842 | 6f3e195099ea11d7fd115ed2fe3f1a630c6e73aaf19daf712ee0215f2dd6462a | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/archive-register.md | 3605 | e54f9f17ef980d1dc5e70fba54144d3f9d52d7f32e1709e07f9db9e143fa8215 | 归档定位表：根级 archive/ 批次包（work-frozen-20261130 等）、attic/ 总述、12-02 计划收口包、工作区盘点快照 | — | 工作区根 README「档案定位」行、WORKSPACE-LAYOUT（仓外导航，改指归档位登记移交 GOV-06）；在用引用 4 处（R16 §4） |
| docs/archive/design/glossary.tsv | 4194 | 7d4c18a8815d6e1307d53e2eb3e7f9bab92cdf73594ac8032721ec7fed549e6f | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/design/open-questions.md | 6929 | 5be0df53ac68d0b2f3363a955c10e21d809238104d4ae6e26b14186fe1b6699b | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/ledger/history/development-log-date-map.tsv | 28281 | 44cf52c1243ae138f0948df1adc1be27819380114d0a5fd56d7b4c51d5864968 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/ledger/history/development-log-through-2026-11-29.md | 503449 | a17f40ecb03bf1f0b9840ab75f00b4c6f4c6d0a2fb806276f1b07f25a5d62100 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/ledger/history/undated-records.md | 1033 | 523e4521f9876551d96d48eba92a5128764c1a9a4cb0d5586c6408061935271b | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/ledger/registers/documentation-migration.md | 12022 | 11b2cee9467fa21ec4be429fe030533cdefc770ed47952bd4c4d0c4b5e6f6ee0 | 文档迁移核验登记（2026-11-29 至 11-30 五节；R13-6 归档，行 32、47 未决项去向已注明） | 迁移已完成之核验记录（现行文档维护安排见治理任务书 GOV-04） | 台账首页、11-29 日账、backlog、文档维护计划 2 处、主任务书共 7 处改指归档位（单 C 落笔，本单 for-C-D-refs.tsv 登记） |
| docs/archive/ledger/registers/interface-integration.md | 20217 | 6df7c71209f0d36a8d58230954290f53e4e073de71c25d2e577e4a86655e765f | I 轨登记册（K3a 摸底，2026-11-05；I-1 至 I-14 裁决表；11-25 勘误与 11-30 路径注记在册） | 无（摸底记录；现行路径以工程文件树手册为准，册内 11-30 注记已载） | I-1 至 I-14 裁决表仍是 AIF-05(f) 输入（R13-6，从归档取）；台账首页与 sense-redaction.md 引用改指归档位（单 C/单 D 落笔） |
| docs/archive/legacy-longterm/INDEX.md | 15376 | cadea5540f74d4b6ea5d8f70100f42460fbc101f1dac1c58fe49ca049b4b59c6 | 镜像文件清单（2026-11-01 建立，11-25 加入口更新）——清单不全，补记见本文件文末 2026-12-13 节（原卷带回车符 147 个，G2/R16-6 例外登记，进仓规范化为 LF） | — | — |
| docs/archive/legacy-longterm/README.md | 4074 | e1dcf769390faeffbcb73875da8cb1c92a490506b15bb0c5ea3767f9d83047e5 | 旧长期镜像入口与读法——以现行入口自居的句子是归档当时说法，归档声明见本文件文末 2026-12-13 节（R16-1） | — | — |
| docs/archive/misc/archive/handoff-2026-11-29.md | 99090 | 28d658ec07a25209c37aa7ab16e3c6b5e67bac5189ef41716a1c8f8ddfee2ed8 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/kernel-interface-tables/00-system-calls.md | 190951 | e1bce69bd925e194fc7c584132feefb0e93e795f99cdfb414bca7395af81127d | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/kernel-interface-tables/01-sysfs.md | 1904933 | e16d35b0657bd8ff01c6d668b19559a5a512c2bade96fef522792fdc10e8a37a | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/kernel-interface-tables/02-procfs.md | 499528 | a4395ed6917e02b98199e87ed81e9d14f9b6d8996676643a86b3d6df172e1899 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/kernel-interface-tables/03-debugfs.md | 1245894 | 585c0470ddafce020563f08f38f041e0526d44db54fb5d2fd7ddb5eabd4a8c97 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/kernel-interface-tables/04-kernel-exports.md | 6431731 | 5f01c745f18b9f328e69c9a605e5b9dcafc0026271d56b17577a09b14de9a215 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/kernel-interface-tables/05-kconfig.md | 2876291 | d97162c37590e2bcc11b6132cef14ed1484ceb1519d18ecf2360d97fe664e883 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/kernel-interface-tables/06-module-parameters.md | 1038658 | d0ae307d931e5c01774fcc4008b314446d5cf73e3e38690125e125ffb2d51bc8 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/kernel-interface-tables/07-netlink.md | 16051 | 5d039e2f96e451d336fc3598f45f703bfb10a99dc17ab7bee4ade56b054cf67e | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/kernel-interface-tables/08-bpf-helpers.md | 87637 | 8efeb9eb49dd1985442bf9700ef7b2ba725c195007d09d98f3f70916c05b79b7 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/kernel-interface-tables/09-ioctl.md | 527864 | 1c46b0c213033cc5de61aacbb41daf6571618ed60bb416a658395c6090d673e3 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/kernel-interface-tables/10-data-structures.md | 21086 | dbf969a4adc5e8fd34ec4eed9bb3715646357297a256b21c10d37cc4298917f3 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/kernel-interface-tables/11-kernel-boot-parameters.md | 1449958 | d28b5beec4ceb3dbeb543122aac704b67a4e80105173583184294fe790c7a1bb | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/kernel-interface-tables/12-error-codes.md | 58011 | e7e2974b18c27943b50d407d22ce88bdab9bf18ef089e27c685831f490f9902a | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/BUGS.md | 48474 | ed23bb99ab02984e563a75791d12082ae0e48fa24549a148bb57aa3553063bf2 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/FINAL-REPORT.md | 7169 | 008e7428458fd2f3a0d6bc75011b717db99ac6f51fa479e5212903b742c93ebf | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/MASTER-PLAN.md | 9753 | 85d9d15e93b4587e8c2fe9166cccd5eba4de640939337f654b3704e45ceb1cd3 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/ROADMAP.md | 44302 | 0ba00fa6ea6409bdd84758073c567158f5f29e784c1946aa5ff3c4c5745a7f6f | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/baseline-system-architecture.md | 11535 | 78dc7d70531948ee26da8e7d22aadc3e721dd492bdb8a6a2ba0b61a674c74972 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/ALPHA10-CHECKLIST.md | 7606 | 8bd6859c22bfaec3f2266f653f3d6c550c3a17ee74ad2f1080c4c715970507d0 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/ALPHA10-FINAL-STATUS.md | 2961 | 72da77bec012617ceaea649db13dad83feb6bbaf963396296bd9ef2cc4e1a30f | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/ALPHA10-LOCAL-FIRST-FINDING.md | 4689 | e22a1d30a4432205e47e9a50143c65d3615de0ed606ca2872092525591ca61cd | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/ALPHA10-PREP.md | 8773 | fe1e03a9d8da5c1a70e786f7a96b24ac445246b8ea5d0329599571866e70adad | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/ALPHA10-REGRESSION-PREP-ACCEPTANCE.md | 4175 | 585884c071065c952f376199c4ce92f0448a328d712b5bb40827002871853acc | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/ALPHA10-RELEASE.md | 3110 | b230add7c1903a1f31de7b73b37c19adfcd7661f3c5585bf935343f6b96f33d6 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/ALPHA10-RUNBOOK.md | 5363 | 2ff58a79662f4e3ddf122e8975c261587d4bfc6faba37ff5acc953f7a32795d4 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/ALPHA11-RELEASE.md | 6570 | 4d6d59cbe6354ae1c70f1cd5ecc69c348a168eec8b25402beff4b6c5e704a164 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/ALPHA11-REPO-BASELINE.md | 10108 | 80cc3ed1295a3963bea0d58fb72b592dda3f80bf155763b943125606c347e812 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/ALPHA12-RELEASE.md | 3869 | 7dd34dc791290b262d8ad0a2ecf26d7d85bdfd7ce3fefe01c8d2a2640f13e635 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/B117-LSM-INJECT.md | 13747 | 120f42fea3c44001f79fdd6d4ca12abd1bd3b31e23e7ae6a4dd3e2dae685fbde | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/B117-USERSPACE.md | 9501 | 2eb5bff00c612f7d3b249cf9805d1be8e015e2720c00d7b30ed2af740901f0e6 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/ISO-SNAPSHOT-20261101.md | 15264 | df78468c767c32288b1e1b9b72c99ec3a5adf3b24f6f54f53f1a1ee6092ae28c | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W62.md | 16249 | 9bc62ba0375de1d722aaa00f24ebc1a61ccd1a75339602a39eaf79ebf3372e47 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W63.md | 5436 | 1b123942dbcd52ed4efe6edef6655d36a9e13fa9a46191d04232692071736266 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W64.md | 16901 | 7e00192d5a0e768ecc1c40ba0b565a15e7b19217b57c75a25e5481c28f232643 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W65.md | 22151 | 7d7a84d66291bc27c41d0940ad6d8c56a15a9e1c20811531df4a75798b96d055 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W66.md | 9515 | 31b7efa88c62fa519edf2dab69d675b24321d58374df96540d9e023563a68b36 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W68.md | 35491 | a8ff8513ff6a48fea96e9ebebc104412c1de7ff99a70027d69beab4dad587796 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W69.md | 21334 | 3efd78959220feecc6d91c2278a8e3c6c2baa6219a034a5c1ebd2d279ae6e082 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W69B.md | 12771 | c1c149e441b99a238c4407fd749bd5127a301318969d94926ed2fea5aa6cb8ae | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W69_round2_risk_table.md | 8702 | 0c256df630f2172bad292ba38ba95019f41f5545848a72b54a203ffa69259836 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W69_round2_section.md | 8340 | 7c09bf9d07bce48c82ce65b94c5289bbe729dbf12b0dd0aa7e5ca3c027f57193 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W70-workday.md | 21512 | f25eabe42b95efb7695ad8b16515dca8496a6209f5cad4dfb4dd0ab2ec94efcb | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W71.md | 16075 | ece50e42553ece2098578f5b140e0e431a0ad17b4ef2332b8d66da294f1ffb94 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W72.md | 18786 | f3b9c73297baf3ea26a57a4ffb811b31579bf91ebdddb3ef646136d9ac96d351 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W74-ACCEPTANCE-RESULT.md | 5530 | 181dd47852d02aea9341a769da48d5ed4586a23494b9583543b5e8bc874ae4f2 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W74-ACCEPTANCE.md | 7231 | 1593d94663d15947b5625e8668abd0f96e1e54d0b34587b378a48a3baa3e7a66 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W74-W75-ROLLOUT.md | 4951 | 6a1db30ba56aa5ac81b1e078f9b853586b6a25aeac484bbb320e32bb4a7c90f4 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W74.md | 10301 | 3df8eef9f7c07d9b00323899f538eb98127b6380be4c1641debee3c9188f939b | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W75-ACCEPTANCE-RESULT.md | 3826 | 194a4d09cf10a8595f51c09ff34ee26c723b5b579bf18a008059d488a66830d1 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W75-ACCEPTANCE.md | 3458 | e0ebd62bb89ace68ee856bfd0296c86b30c66cc0f31b24693e727675f525898e | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W75.md | 20167 | 4fc066bd4240bab379a449095f4379ba00ffa3c405b99b8788581f8e1c0d7f17 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W76-ACCEPTANCE-RESULT.md | 3765 | ffed77529e343dfe1ede5221f2664a0220f78f75b04727406856b5e4cfb7e926 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W76-ACCEPTANCE.md | 3147 | ae09c9d8a5a43e858f1ac7df2af2c1ab8c960e3e0c023896f138fa8edafd4951 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W76-DESKTOP.md | 11140 | 316266190508c8707b8b05c292fb9e79f4246f979808431991559ab1ec3724a4 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W76-MATRIX-PATCH.md | 5426 | 65a21946735652a8b3db7323eb5b76e88509d597a5aaba328d5b688d37f6688c | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W76.md | 9035 | e531285219588cbb2a2b15b46e11c7c95add0a8042084054241a0730cc4a66ab | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W76B-DISPATCH.md | 3026 | c86fb6e372a9ece91a777f44ecf0af72d741430ac50e9db52f926560d0e65172 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W76b-ACCEPTANCE-RESULT.md | 3771 | 491f640d1a542eb5cee6436f1b185e9200b9cbb380bd7d44e9c5572ed64fb4f2 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W76b.md | 8928 | 442a4426334266b559ada4c3e2632351ea69431b7d290e268c0edd0a1fa3e703 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W77-ACCEPTANCE-RESULT.md | 3521 | 976f10a4e7aa2f3656d8c3e6f1f2ee2d55214f6ff18e0805f1b9c98ef4fa839c | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W77-ACCEPTANCE.md | 2148 | 27f55cd2ac453541650bf9b26160786a8beb3bad910445ce0542479d4f96ebde | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W77-DISPATCH.md | 3493 | 26b92a60fb6be058f8fbc78186219d0c18623b11fddf42fecaee363be4e0e693 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W77-QWEN-PREP-ACCEPTANCE.md | 3734 | 8d82e55cecd9ba2edc2825287be4a4da5cf35e02ae26a7ade634773d2dc99a72 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W77.md | 10601 | 607d2d44ce36be1067d110630f23d53bba3806dc1f36d996926643ef3749ce8e | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W77B2-GATE-HOTFIX.md | 8831 | 4992fde8d997025c09dbddf6380dd5acf4796580d4dc93892026a8b825cf0118 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W77C-DESIGN.md | 9396 | 1f53adcbb92cbaee94db3eb0f667f679fc2ef9fc7c89af58be197e15d3f1bf2d | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W77C1-ACCEPTANCE.md | 5296 | b8290e4a887d755b817249523889b73a62fbb0662d4bbea1fbfbaf63b57c1e50 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W77C2A-ACCEPTANCE.md | 4126 | eede7ef20e2e5ca4e6dfe445d5d5627a9125b9a6722964bae3ce650a13eb7e7f | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W77C2B-ACCEPTANCE.md | 7711 | e2aa46b5578f5022e45275f71009eb18b88876f918b96f2075354b6753f5cfab | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W77D-DESIGN-ADDENDUM.md | 7857 | bc002a0483d1697a9878b64ddeff4eec7d2a5c9038f8faeac507406b5dd3ce5e | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W77D-DESIGN.md | 10844 | 931770777e5b527da328b7bc87caaa21872bdc2f549258c5ee646e78b3b4b461 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W77D-IMPL.md | 2520 | b347f0158c2e3b084ab3e801b3763b512801599f9fc0e0817938d0070510481b | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W77E-DESIGN.md | 4858 | 8b7da702d7b7ffc79f355f4aa6be6a0a735c3119280c262672bd43f0fc2003bc | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W77E-IMPL.md | 1906 | 290641a0e389f877f8ac29bd9e92111b6ea37162f0f7f35ebd2dd84ea79eafaf | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W77F-RELEASE-CHECKLIST.md | 3367 | 2f78e0d3da20b1680b3ce32b655ed9d5e88c9ef75dd1f6834f99f078ef3c4a98 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W78-IMPL.md | 5412 | 9bff43c22c3ab8e9049dba074d21b54bd5cc20b1f4852dc017fbb2afc5edabfb | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W78A-SYSTEM-MINING.md | 16320 | 473438d0b345f4123050dd6baa933401d1410fe75829e8c5916ac508501c43d2 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W79-SCHED.md | 15235 | c6e3015cbee07c4cd017b6ed473e608771fa4f91a1d0b09bf4b308ad0d9015f6 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W79-WORKSPACE.md | 15789 | 80583ab91ef51d24adf0e2683860aeab745c61526b18db8c30b98ec704a5014f | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W80-BPF.md | 20871 | 0afd918f302a753265c11548307057b9dc3898598f44a7664b963912bc0ef64f | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W80-KERNEL-SIDE.md | 17081 | c4a54107d3caeec22ca2b1bb4bfdaa2c5f39ff16c7f6de781bb6ac68311427b0 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W80-RELEASE.md | 11258 | 16dcba2537a9ba8ead02b5ffb1a4cd95e6be137bee140a3aa7086128778de2f4 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W81-APPPROFILE.md | 14420 | acf81e4be2fb30607e87c3327e5b2a58876dcfa0ae58acf84ac54e71c8ccc3c8 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W81-B105-B106.md | 11935 | 37cefa247b2573410fff1dc6428018b3637e187b4ee8ec1c4ebb41061c6ac341 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W81-CHAIN.md | 13549 | 43357f79261e88da1772ec48e68fef4f4eb8dabad6b26eb1bb0c4ce358803054 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W81-HITLOOP.md | 15912 | 7c43f5aa3edf36a1702099cd16cb7790cd6e1bde35c5177e116cd55b0723617a | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W81-NETINTENT.md | 20585 | 83dba302beb3d97e3093b2fb97776c03748185e74dae5c5fb09d83a1c414064a | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W81-RANGE.md | 19051 | ecf43a19a188a0ceb91ee510d191cf127186f300c8ad2af883ba6ec4079da404 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W81-WSNET.md | 22138 | 09bb0641bd3b67f4a38c4a020ee79e54b34f2f997b27ad3348d8fbea729cfee5 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W82-ADAPT.md | 13586 | 0a2a06052a71a7dc28cdd585bea7aeaeb2e60e4fe8092bf503a52daa4bbe3f3e | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W82-APPCTL.md | 14768 | cf1d33b8e467b065640c0bab4a42ffaa66d2f52a5b576659ac67507d28a47961 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W82-APPPOLICY.md | 17097 | 03b59870bee76ad49b618bb019799caa8b138dfd454b18d022b95d660877e865 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W82-DEVBIND.md | 8806 | 1cf15b3d87d932d806513e38d319109dde7879e00550c6b900526764a129cdbd | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W82-WSBACKEND.md | 15213 | f46faa11eb10716253f35817d3ef06391946812b49a96a92f3e1831630ccad7d | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/legacy-longterm/reports/W82B-V6.md | 21212 | b594b0102877535abbdc266365208e289f484a3bf58321707980c42d06720fda | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/maintenance-window-2026-12-05-revisions.md | 10566 | ff9a72f6cba0195b787e6b5f29bae1bebbf2a628f2e6731334bbd75e2fed240d | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/migration-map.tsv | 29136 | 739e4f43f4ab84dc1e1058fff45b67bfd8f29cb46543444c5b907ca32dc019be | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/multi-user-touchpoints-2026-11-22.md | 6251 | 836240c5621ac0b548b1337c55375b90163acae8e696355962152b67f1f7f488 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/plans-closeout-2026-12-02/MANIFEST.sha256 | 432 | d2ba6ecc3724c03c4f267998a044e7c9f26dff3ce9dac67f4664377a5d374434 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/plans-closeout-2026-12-02/README.md | 3068 | 72307bc349b3edc4683561eae1078e74fff6b7ecc524d3204981b9e26068b9cd | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/plans-closeout-2026-12-02/docs/plans/integrated-system/polish-2026-11-30.md | 25681 | 6bac1e83387f49baf395525612a99196d7e6f471ab1eeb93659f0ac002dc53ba | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/plans-closeout-2026-12-02/docs/plans/integrated-system/source-tree-cleanup-draft.md | 21997 | 1fdaaedac1bff22296cc2522694c9329a8adaf2246dcc5d19d4ff90024fb1fa7 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/plans-closeout-2026-12-02/ledger-before-merge-2026-12-01.md | 41846 | dbbeb2583f3209c05d278696a3e0eb3bf1f1ad50f2d78e1b86e202631c44280f | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/refactor-chronicles/k1-full.md | 136052 | da58ae90afdea815201961aa5ddd2e351ff6f5215431c0c4f89e64223069c84b | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/refactor-chronicles/k2-full.md | 68236 | a5e6f300d709c6cc057e7af92aeb28ba82ae98156d3549d19992b8d1cee7fd7c | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/refactor-chronicles/k3-full.md | 152664 | 1482196f52778b7fe8fc5a9cee0b5e5ccfbbe6219f2e4b1147d763d8b219e7bb | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/refactor-chronicles/t1-parity-full.md | 9575 | 350b794b9cd7fa2cec9515adf4f8478c160cb6c501fa6f8f629e4bfbbec102b0 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/refactor-chronicles/t2-full.md | 27803 | c2c7a99afdaed57e0c546f88b42be4dd13445e476dce8ddcd6bfece0b487a0ec | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/refactor-chronicles/t3-t3b-full.md | 42101 | 3dab4ba2d39b993eff9c29fb0c6bec10614bb240ab8dcb6356458fc6d3731611 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/refactor-chronicles/t4-full.md | 65554 | 432862d6c408a88b5ffb88b0f65daae9c3ba252fd588b1251ed7f448e070a14f | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/refactor-chronicles/t5-full.md | 17083 | db2d296c5974c593e9660ad6b37ab0e0144030941b4604fa70b3ea5350d37718 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/refactor-chronicles/t6-full.md | 119079 | fd3c8ccf4ac3f9f70a7ff7ca85f583902fecb29ccd63991b7a0ab8cd1db1a363 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/refactor-chronicles/t7-full.md | 179223 | 3580fe6feab6aa90b778605248fb05dd34a31fbd4d90326fe363dc93c7550206 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/refactor-chronicles/t8-full.md | 29313 | 294c88d49f95a484be468a0eda3d6dbb22b2513888a4c16dd358fe82915f3d32 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/refactor-chronicles/t9-reports-full.md | 237092 | 565c0afb2c347e4b988517595985b96d13877fc2045c5a1b83e2079e552e8500 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/refactor-chronicles/w-waves-full.md | 47264 | f9be79ea509cb6b9d43f8354ff3c2e3f3f7fbd60f6b5d74f28cf31adf48073ec | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/refactor-chronicles/wave3-reports-full.md | 124106 | cbe581a85189236889fb42214ec3c97e669d3c42a0975424046af7acddc99e54 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/repository-path-map.tsv | 1779 | 0aaef7e3056dfff6375551365e858265a1434c74ab2af1df3a85dd8f73424fd5 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/workspace-catalog.tsv | 96288 | 50ac6a7de4f12333cf4724c9936626375ebae14cd9fee87d81f7cc76fae1ad7e | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/archive/workspace-index-2026-11-29.md | 6730 | a81ea630ff1f1d2e2c70956b37224cc2a8f22be28a79625a938ffa3d855e3216 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/misc/handoff.md | 2736 | bcd49e10496bf18475c5cd8cda7a9adb08fd76784c73bc6de4b6b69df821a3c6 | 现行接手说明原件（K-2 归档；进仓前按归档清理单清内部设备操作约定，§17.18） | 定稿后的接手现场=主任务书状态行与工作区根 README 任务表（K-2） | 交接页归档登记归单 A（§17.18） |
| docs/archive/plans/integrated-system/backlog-2026-12-02.md | 18833 | e687af0d4a20a703b6aadfc8ac36a250af4ea6e126ea88e3bb37e20c1a39efd1 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/plans/integrated-system/install-boot-flow-plan-2026-12-02.md | 33129 | 518683633a83a5db8df79dd017a6dfb21cefce71398fe3e4f28f8639b6157ed4 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/plans/integrated-system/maintenance-2026-12-05.md | 2607 | abee79012b935623540d4f3b6eef468d478bccfd1fa26d84c614fae248ee1081 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/archive/plans/integrated-system/task-book-baseline-2026-11-23.md | 34564 | ab9b92062b210be8b288fbc8ac75c5d2f430cd324a7dfac83bdc1aa3d5fc9ad3 | —（总索引未登记说明；见归档入口页与本目录来源层说明） | — | — |
| docs/ledger/history/memory-factory-validation.md | 19014 | 104d0c0de07a9cf3120b969884580f514cd08dcd9a394f0f728d4481595d9c3e | 记忆层出厂配置验证记录（MEM-FACTORY-1125；仓里独有件原位保留，merge-map 63） | — | 主任务书 MEM-11 行、11-25 日账、upstream-baseline §2（改指进仓位置由台账单落笔，merge-map 63） |
| docs/ledger/history/orch-e10-model-call-log.md | 14176 | 166e3e9cb0bc955713c54d17b52c65f54d07b995fe0a4862466446e27d0aafdf | ORCH-E10 真模型调用记账（2026-11-15 前半；与 11-15 日账同日各节同摘要，不去重不删，merge-map 64） | — | 与 11-15 日账同源（merge-map 64） |

（生成器扫得归档层文件 144 份（不含本文件）；索引数据行 144 行；
去重候选 0 行；敏感清理名单点名件 0 行。重生成与校验命令见文件头。）
