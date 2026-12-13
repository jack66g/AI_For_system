## 11. Round 2：R = 只读承诺全量收口（总控复核后）

### 11.1 背景与目标

总控复核发现 round 1 仍有 R 命令带写/执行/系统状态变更选项。Round 2 不再只补点，而是对
`tools/tools.json` 的 **97 条 exec 命令**做系统审计：R 必须无写盘、无外部执行、无系统状态
变更；W1 也检查执行面/写穿选项。处理优先级：能安全识别的动态升 W2（保留能力、需确认），
不可审计形态直接拒绝；动态写目标继续走 round 1 的 realpath/父目录校验。

### 11.2 命令风险表统计

完整表见 `w69_round2_risk_table.md`，逐用例数据见 `tests/exec_risk_cases.tsv`（183 条）。

| 类别 | 数量 | 说明 |
|---|---:|---|
| R 命令总数 | **52** | exec 命令级基础 risk=R |
| 有危险选项/子命令的 R | **22** | 18 条动态扫描 + 4 条 args0 动词分级 |
| 纯只读 R（仅安全用例） | **30** | aa-status/apparmor_status/cat/cut/du/dumpe2fs/echo/findmnt/free/getent/grep/head/id/ls/lsblk/lscpu/pgrep/pidof/printf/ps/quota/repquota/stat/tail/uname/uptime/vmstat/wc/whereis/which |
| W1 命令 | 13 | 其中 3 条补执行面：ping/cp/gcc |
| W2 命令 | 32 | 基础级已需确认 |

动态扫描 R 命令（18）：date、dmesg、ss、sort、uniq、systemd-analyze、journalctl、curl、ip、
ethtool、blkid、smartctl、hostname、find、pvs、vgs、lvs、df。

args0 动词分级 R 命令（4）：ollama、timedatectl、hostnamectl、resolvectl。

用例动作计数：R 54、W2 91、PATH 11、DENY 20、W1 3、GCC 4；共 183 条。

### 11.3 逐命令处置（要点）

**直接拒绝（DENY，无法安全审计/任意执行）**

- `sort --compress-program[=PROG]`：执行外部压缩程序。
- `ip netns exec` / `ip vrf exec`：执行任意命令。
- `ip -batch/-b FILE`（含贴合形式）：读取并执行批量 ip 命令文件。
- `curl -K/--config`、`curl --engine`/`--ssl-engine`：不可审计配置/加载加密引擎。
- `pvs/vgs/lvs --config`、`--profile`、`--commandprofile`：不可审计 LVM 配置/档案。
- `find -delete/-exec/-execdir/-ok/-okdir/-fprintf/-fls/-fprint/-fprint0`：删除/执行/写文件谓词。

**升 W2 + 动态写目标 realpath 校验（保留能力）**

- `sort -o/--output[=FILE]`、`sort -T/--temporary-directory[=DIR]`。
- `uniq INPUT OUTPUT`（第二个位置参数）。
- `ss -D/--diag FILE`。
- `ethtool -d ... file FILE`、`ethtool -w ... data FILE`。
- `curl -o/--output、-D/--dump-header、-c/--cookie-jar、--etag-save、--trace、--trace-ascii、--trace-config、--stderr、--libcurl、--hsts、--alt-svc、--output-dir`；`-O/--remote-name[-all]` 校验 cwd。
- `journalctl --cursor-file[=FILE]`。
- `systemd-analyze --output/-o FILE`（若版本支持）。
- `pvs/vgs/lvs --reportfile[=FILE]`、`--logfile[=FILE]`。

**升 W2（系统状态/设备/日志存储变更，无文件目标或目标由系统管理）**

- `date -s/--set` 及位置参数设置时间。
- `dmesg -c/-C/--clear/--read-clear/-n/--console-level/-D/--console-off/-E/--console-on`。
- `ss -K/--kill` 强制关闭 socket。
- `hostname` 位置参数、`-F/--file`、`-b/--boot` 设置主机名。
- `blkid -w/--write-cache`、`-g/--garbage-collect` 写/回收缓存（util-linux 2.37.2 实测 `-w` 写默认 `/run/blkid/blkid.tab`）。
- `smartctl -t/--test、-s/--set、-o/--offlineauto、-S/--saveauto、-X/--abort`。
- `ethtool -s/-A/-C/-G/-K/-E/-f/-r/-p/-t/-N/-U/-X/-L/-W/-Q/--set-*/--reset/--cable-test*`。
- `journalctl --vacuum-*、--rotate、--flush、--sync、--relinquish-var、--smart-relinquish-var、--setup-keys、--update-catalog`。
- `curl` 上传/发送数据：`--data*、--json、--form*（含 --form-string）、--upload-file、--request`，以及 `-d/-F/-T/-X/-a/-R`、`--create-dirs/--remove-on-error/--no-clobber/--xattr/--remote-time/--ftp-create-dirs/--crlf`。
- `ip` 写动词（add/del/delete/replace/flush/set/change/append/prepend/save/restore/attach/detach/update/rename/-force）。
- `systemd-analyze --generators[=yes|true|1]` 运行 unit generators。
- `df --sync` 强制文件系统回写。
- `pvs/vgs/lvs` 报告/日志文件写入。

**W1 执行面**

- `ping -f/--flood`、`-l/--preload` 升 W2（DoS 形态）；普通 ping 仍 W1。
- `cp -l/--link` 硬链接：源+目标都做路径校验（防止建硬链接后写系统 inode）。
- `gcc/cc -dumpdir[=DIR]`、`-fprofile-generate=DIR`、`-fprofile-dir=DIR`、`-fprofile-note=FILE` 纳入 /tmp 路径校验。

**未安装命令的审计**

生产 VM 未安装 smartctl、pvs/vgs/lvs、quota/repquota 等；风险表按标准选项语义建立，测试通过
`tool_exec_effective_risk`/预门拒绝验证，不依赖本机二进制存在。安装后行为由同一动态扫描约束。

### 11.4 测试与构建

- 新增表驱动测试 `test_exec_risk_matrix` + `tests/exec_risk_cases.tsv`：
  - 52 条 R 命令全部有安全只读用例；
  - 22 条 R 命令的危险形态断言 W2/DENY/PATH；
  - 正向只读 `ls/uname/id` 与正向 `sort -o /tmp`、`uniq in out` 闭环；
  - STATS：`R_total=52 R_with_danger=22 cases=183`。
- clean 构建 + clean 测试：rc=0，**0 个编译器 warning**；23 个测试二进制 + `test_make_deps`
  全 PASS；日志 **702 条 `ok:`、0 条 `FAIL:`**（round 1 为 508 条）。
- 额外：`test_risk_grading`、`test_registry_shadow`、`test_sysctl_tools`、`test_registry_manifest.py` 全 PASS。
- VM 静态二进制复跑 `test_exec_risk_matrix` 与 `test_registry_shadow`：全 PASS。

### 11.5 Registry / seed

重新生成（ping path_check 调整 + 新风险语义）：

| 产物 | md5 / 结果 |
|---|---|
| `tools/tools.json` | `31fd3b5c…`；130 工具；names SHA-256 `ffc38f17…` 不变；R52/W1 13/W2 32 |
| `tools/tools-sandbox.json` | `d4f2823e…`；7 工具；exec 54 条（R46/W1 8/W2 0） |
| `tools/tools.openai.json` | `cdc362ed…` |
| `tools/tool_catalog.txt` | `ec322381…` |
| `tools/sme-seed-w51.jsonl` | 145 条（md5 未变，风险/描述无变化） |

### 11.6 VM 部署（未重启）

- 备份：`~t/w69-r2-backup-20261020T095249Z/`。
- 新 `ai`/`aikernel-shell`：`d5cf1991…`。
- **两处 tools.json 均更新**：`/usr/local/share/aikernel/tools.json` 与
  `/etc/aikernel/tools.json` 均为 `31fd3b5c…`；`tools-sandbox.json` 为 `d4f2823e…`。
- 新会话复核：`printf "exit\n" | aikernel-shell` 正常启动并 Goodbye，rc=0。
- fail-closed 探针：坏 `AIKERNEL_TOOLS_JSON` rc=1；`AIKERNEL_SANDBOX` 下加载主表 rc=1。
- 运行中 `aikernel-shell` PID 418/444 未重启（启动时间 08:45）。

### 11.7 Round 2 未解边界

1. R 命令的**资源型 DoS**（`ping` 正常速率、`find /`、`grep -r /`、`sort --parallel` 等）
   不属于“写/执行/状态变更”，仍由 30-120 秒 exec 超时约束；未做 CPU/网络配额。
2. `curl -O/--remote-name` 的文件名由远端 URL 决定，只能校验 cwd 在 W1 根内，不能预知最终
   文件名；建议模型改用 `-o /tmp/...`。
3. `ethtool -d` 无 `file` 子选项、`-w` 无 `data` 子选项时仍为 R（仅读）；带 file/data 才 W2。
   `-Q/--per-queue` 因可能包含写子命令整体按 W2 保守处理。
4. `systemd-analyze --generators=no` 保持 R；`=yes`/裸选项 W2。
5. `df --sync` 升 W2 属保守口径（只触发回写，不改配置）。
6. 未安装命令（smartctl/pvs/vgs/lvs/quota/repquota）的行为按标准选项审计，未在 VM 做实机
   写测试（避免破坏性测试）。
7. `pvs/vgs/lvs --config/--profile` 直接拒绝，可能影响合法的只读 LVM 配置查询；安全优先。
8. 其余 round 1 边界（TOCTOU、既有硬链接、tar 归档内容、B-012 沙箱能力、R 的 policy gate
   仍 W1、seed 未部署）继续有效。

### 11.8 Round 2 证据

- `w69_r2_build_test.log`：clean 构建 + 23 套测试（0 warning，702 ok/0 fail）
- `w69_r2_matrix_l1.log`：表驱动风险矩阵（183 cases）
- `w69_round2_risk_table.md`：97 命令审计表 + 统计
- `test_exec_risk_matrix.c` / `exec_risk_cases.tsv`：测试实现与逐用例数据
- `w69_r2_extra_tests.log`：risk/shadow/sysctl/manifest
- `w69_r2_vm_deploy.txt`：VM 前后 md5、两处 tools.json、备份、新会话/探针
- `w69_source.diff`：以 round 1 前 `orig/` 为基线的完整 diff（含 round 2）
