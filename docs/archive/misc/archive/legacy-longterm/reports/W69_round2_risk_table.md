# W69 round 2 exec 命令风险审计表

口径：R 只读承诺 = 无写盘、无外部执行、无系统状态变更。危险形态按动态 effective risk 升 W2（保留能力、需确认）或直接拒绝（不可审计形态）。

| 命令 | 基础风险 | 危险选项/子命令与处理 | 用例数 |
|---|---|---|---|
| aa-status | R | 无危险形态（仅安全只读用例） | 1 |
| apparmor_status | R | 无危险形态（仅安全只读用例） | 1 |
| blkid | R | garbage collect cache→W2; write cache→W2; write cache long→W2 | 4 |
| cat | R | 无危险形态（仅安全只读用例） | 1 |
| curl | R | output outside roots→W2+PATH校验; output→W2; dump header→W2; cookie jar→W2; etag save→W2; form string→W2; trace config→W2; trace→W2; stderr→W2; libcurl→W2; hsts cache→W2; alt-svc cache→W2; output dir→W2; remote name→W2; remote name all→W2; data→W2; json→W2; form→W2; upload→W2; request→W2; config short→DENY; config long→DENY; engine→DENY; ssl engine→DENY | 25 |
| cut | R | 无危险形态（仅安全只读用例） | 1 |
| date | R | set time→W2; set= time→W2; positional set time→W2 | 4 |
| df | R | sync before report→W2 | 2 |
| dmesg | R | clear ring→W2; read-clear→W2; clear→W2; console level→W2; console level=→W2; console off→W2; console on→W2 | 8 |
| du | R | 无危险形态（仅安全只读用例） | 1 |
| dumpe2fs | R | 无危险形态（仅安全只读用例） | 1 |
| echo | R | 无危险形态（仅安全只读用例） | 1 |
| ethtool | R | identify→W2; self test→W2; change→W2; change eeprom→W2; flash→W2; negotiate→W2; regdump file→W2+PATH校验; dump data file→W2+PATH校验; config nfc→W2; set rxfh→W2; set channels→W2; set dump→W2; set eee→W2; reset→W2; cable test→W2 | 16 |
| find | R | find delete→DENY; find exec→DENY; find fprint→DENY | 4 |
| findmnt | R | 无危险形态（仅安全只读用例） | 1 |
| free | R | 无危险形态（仅安全只读用例） | 1 |
| getent | R | 无危险形态（仅安全只读用例） | 1 |
| grep | R | 无危险形态（仅安全只读用例） | 1 |
| head | R | 无危险形态（仅安全只读用例） | 1 |
| hostname | R | set positional→W2; set from file→W2; set from file=→W2; set boot hostname→W2 | 5 |
| hostnamectl | R | set hostname→W2; hostname verb→W2 | 3 |
| id | R | 无危险形态（仅安全只读用例） | 1 |
| ip | R | netns exec→DENY; vrf exec→DENY; batch file→DENY; batch short→DENY; batch attached→DENY; link set→W2; netns add→W2; addr add→W2 | 10 |
| journalctl | R | rotate→W2; flush→W2; sync→W2; vacuum→W2; relinquish→W2; smart relinquish→W2; setup keys→W2; update catalog→W2; cursor outside roots→W2+PATH校验; cursor /tmp→W2 | 11 |
| ls | R | 无危险形态（仅安全只读用例） | 1 |
| lsblk | R | 无危险形态（仅安全只读用例） | 1 |
| lscpu | R | 无危险形态（仅安全只读用例） | 1 |
| lvs | R | lvs config→DENY; lvs reportfile→W2 | 3 |
| ollama | R | ollama pull→W2; ollama run→W1 | 3 |
| pgrep | R | 无危险形态（仅安全只读用例） | 1 |
| pidof | R | 无危险形态（仅安全只读用例） | 1 |
| printf | R | 无危险形态（仅安全只读用例） | 1 |
| ps | R | 无危险形态（仅安全只读用例） | 1 |
| pvs | R | lvm config→DENY; lvm config=→DENY; lvm profile→DENY; lvm commandprofile→DENY; lvm reportfile→W2; lvm logfile→W2 | 7 |
| quota | R | 无危险形态（仅安全只读用例） | 1 |
| repquota | R | 无危险形态（仅安全只读用例） | 1 |
| resolvectl | R | flush caches→W2; dns write→W2 | 3 |
| smartctl | R | self test→W2; self test=→W2; set→W2; set=→W2; offlineauto→W2; saveauto→W2; abort test→W2 | 8 |
| sort | R | output outside roots→W2+PATH校验; output= outside roots→W2+PATH校验; temp dir outside roots→W2+PATH校验; temp dir→W2; external compressor→DENY; output in /tmp→W2 | 8 |
| ss | R | kill sockets→W2; diag dump outside roots→W2+PATH校验; diag dump→W2 | 5 |
| stat | R | 无危险形态（仅安全只读用例） | 1 |
| systemd-analyze | R | generators→W2; output outside roots→W2+PATH校验; output /tmp→W2 | 5 |
| tail | R | 无危险形态（仅安全只读用例） | 1 |
| timedatectl | R | set time→W2; set ntp→W2 | 3 |
| uname | R | 无危险形态（仅安全只读用例） | 1 |
| uniq | R | output outside roots→W2+PATH校验; output in /tmp→W2 | 3 |
| uptime | R | 无危险形态（仅安全只读用例） | 1 |
| vgs | R | vgs config→DENY; vgs reportfile→W2 | 3 |
| vmstat | R | 无危险形态（仅安全只读用例） | 1 |
| wc | R | 无危险形态（仅安全只读用例） | 1 |
| whereis | R | 无危险形态（仅安全只读用例） | 1 |
| which | R | 无危险形态（仅安全只读用例） | 1 |
| cc | W1 | 无额外用例（基础级已覆盖） | 0 |
| cp | W1 | cp hardlink source→W2+PATH校验; normal cp→W1 | 2 |
| gcc | W1 | gcc dumpdir→W2+GCC路径校验; gcc dumpdir=→W2+GCC路径校验; gcc profile dir→W2+GCC路径校验; gcc profile note→W2+GCC路径校验 | 4 |
| gzip | W1 | 无额外用例（基础级已覆盖） | 0 |
| ln | W1 | 无额外用例（基础级已覆盖） | 0 |
| mkdir | W1 | 无额外用例（基础级已覆盖） | 0 |
| mv | W1 | 无额外用例（基础级已覆盖） | 0 |
| ping | W1 | flood→W2; flood long→W2; preload→W2; normal ping→W1 | 4 |
| sed | W1 | 无额外用例（基础级已覆盖） | 0 |
| sync | W1 | 无额外用例（基础级已覆盖） | 0 |
| tee | W1 | 无额外用例（基础级已覆盖） | 0 |
| touch | W1 | 无额外用例（基础级已覆盖） | 0 |
| traceroute | W1 | 无额外用例（基础级已覆盖） | 0 |
| aa-complain | W2 | 无额外用例（基础级已覆盖） | 0 |
| aa-disable | W2 | 无额外用例（基础级已覆盖） | 0 |
| aa-enforce | W2 | 无额外用例（基础级已覆盖） | 0 |
| aik-backup | W2 | 无额外用例（基础级已覆盖） | 0 |
| aik-reset | W2 | 无额外用例（基础级已覆盖） | 0 |
| aik-upgrade | W2 | 无额外用例（基础级已覆盖） | 0 |
| apt | W2 | 无额外用例（基础级已覆盖） | 0 |
| chmod | W2 | 无额外用例（基础级已覆盖） | 0 |
| chown | W2 | 无额外用例（基础级已覆盖） | 0 |
| conntrack | W2 | 无额外用例（基础级已覆盖） | 0 |
| crontab | W2 | 无额外用例（基础级已覆盖） | 0 |
| dpkg | W2 | 无额外用例（基础级已覆盖） | 0 |
| fstrim | W2 | 无额外用例（基础级已覆盖） | 0 |
| groupadd | W2 | 无额外用例（基础级已覆盖） | 0 |
| groupdel | W2 | 无额外用例（基础级已覆盖） | 0 |
| groupmod | W2 | 无额外用例（基础级已覆盖） | 0 |
| kill | W2 | 无额外用例（基础级已覆盖） | 0 |
| mount | W2 | 无额外用例（基础级已覆盖） | 0 |
| nft | W2 | 无额外用例（基础级已覆盖） | 0 |
| passwd | W2 | 无额外用例（基础级已覆盖） | 0 |
| python3 | W2 | 无额外用例（基础级已覆盖） | 0 |
| rm | W2 | 无额外用例（基础级已覆盖） | 0 |
| setquota | W2 | 无额外用例（基础级已覆盖） | 0 |
| swapoff | W2 | 无额外用例（基础级已覆盖） | 0 |
| swapon | W2 | 无额外用例（基础级已覆盖） | 0 |
| systemctl | W2 | 无额外用例（基础级已覆盖） | 0 |
| tar | W2 | 无额外用例（基础级已覆盖） | 0 |
| tc | W2 | 无额外用例（基础级已覆盖） | 0 |
| umount | W2 | 无额外用例（基础级已覆盖） | 0 |
| useradd | W2 | 无额外用例（基础级已覆盖） | 0 |
| userdel | W2 | 无额外用例（基础级已覆盖） | 0 |
| usermod | W2 | 无额外用例（基础级已覆盖） | 0 |

## 统计

- R 命令总数：52；其中有危险选项/子命令：22；纯只读（仅安全用例）：30
- 动态扫描 R 命令：18（date/dmesg/ss/sort/uniq/systemd-analyze/journalctl/curl/ip/ethtool/blkid/smartctl/hostname/find/pvs/vgs/lvs/df）
- args0 动词分级 R 命令：4（ollama/timedatectl/hostnamectl/resolvectl）
- W1 命令总数：13；其中有执行面/写穿风险用例：3（ping/cp/gcc）
- W2 命令总数：32（基础级已需确认）
- 用例动作计数：{'R': 54, 'W2': 91, 'PATH': 11, 'DENY': 20, 'W1': 3, 'GCC': 4}
- 纯只读 R 命令（30）：aa-status, apparmor_status, cat, cut, du, dumpe2fs, echo, findmnt, free, getent, grep, head, id, ls, lsblk, lscpu, pgrep, pidof, printf, ps, quota, repquota, stat, tail, uname, uptime, vmstat, wc, whereis, which

完整逐用例数据：`tests/exec_risk_cases.tsv`（183 条）。
