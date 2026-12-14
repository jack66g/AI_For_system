# 02 procfs 接口

> **文档类别：** /proc/ 与 /proc/sys/ 全部｜**生成方式：** kernel/sysctl.c 体系 struct ctl_table(.procname) + proc_create + fs/proc pid_entry 表 + AIKernel /proc/ai/｜**生成日期：** 2026-08-13
> **条目格式：** 本文件条目遵循《agent/00_AI_函数调用接口指南.md》接口登记规范，
> 每条含「路径/类型/范围/默认值/含义/AI 控制用途/相关源码/相关内核符号」八字段，
> AI 自动化解析必需。文档更新流程：代码改造完成 → 更新本文件对应条目 → 重建索引。
>

> sysctl 条目：804；proc_create 条目：62；/proc/PID 条目：105。

### /proc/sys/cachefiles/error_injection

- **路径：** /proc/sys/cachefiles/error_injection
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 error_injection（定义于 fs/cachefiles/error_inject.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/cachefiles/error_inject.c:16
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/coda/fake_statfs

- **路径：** /proc/sys/coda/fake_statfs
- **类型：** sysctl（0600）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 fake_statfs（定义于 fs/coda/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/coda/sysctl.c:33
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/coda/hard

- **路径：** /proc/sys/coda/hard
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 hard（定义于 fs/coda/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/coda/sysctl.c:26
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/coda/timeout

- **路径：** /proc/sys/coda/timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 timeout（定义于 fs/coda/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/coda/sysctl.c:19
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/foo

- **路径：** /proc/sys/foo
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 foo（定义于 kernel/sysctl-test.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/sysctl-test.c:19
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/epoll/max_user_watches

- **路径：** /proc/sys/fs/epoll/max_user_watches
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_user_watches（定义于 fs/eventpoll.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/eventpoll.c:332
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/fanotify/max_queued_events

- **路径：** /proc/sys/fs/fanotify/max_queued_events
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_queued_events（定义于 fs/notify/fanotify/fanotify_user.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/notify/fanotify/fanotify_user.c:82
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/fanotify/max_user_groups

- **路径：** /proc/sys/fs/fanotify/max_user_groups
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_user_groups（定义于 fs/notify/fanotify/fanotify_user.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/notify/fanotify/fanotify_user.c:64
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/fanotify/max_user_marks

- **路径：** /proc/sys/fs/fanotify/max_user_marks
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_user_marks（定义于 fs/notify/fanotify/fanotify_user.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/notify/fanotify/fanotify_user.c:73
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/fanotify/watchdog_timeout

- **路径：** /proc/sys/fs/fanotify/watchdog_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 watchdog_timeout（定义于 fs/notify/fanotify/fanotify_user.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/notify/fanotify/fanotify_user.c:90
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/fuse/default_request_timeout

- **路径：** /proc/sys/fs/fuse/default_request_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 default_request_timeout（定义于 fs/fuse/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/fuse/sysctl.c:33
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/fuse/max_pages_limit

- **路径：** /proc/sys/fs/fuse/max_pages_limit
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_pages_limit（定义于 fs/fuse/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/fuse/sysctl.c:24
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/fuse/max_request_timeout

- **路径：** /proc/sys/fs/fuse/max_request_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_request_timeout（定义于 fs/fuse/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/fuse/sysctl.c:42
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/inotify/max_queued_events

- **路径：** /proc/sys/fs/inotify/max_queued_events
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_queued_events（定义于 fs/notify/inotify/inotify_user.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/notify/inotify/inotify_user.c:81
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/inotify/max_user_instances

- **路径：** /proc/sys/fs/inotify/max_user_instances
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_user_instances（定义于 fs/notify/inotify/inotify_user.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/notify/inotify/inotify_user.c:63
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/inotify/max_user_watches

- **路径：** /proc/sys/fs/inotify/max_user_watches
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_user_watches（定义于 fs/notify/inotify/inotify_user.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/notify/inotify/inotify_user.c:72
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/nfs/idmap_cache_timeout

- **路径：** /proc/sys/fs/nfs/idmap_cache_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 idmap_cache_timeout（定义于 fs/nfs/nfs4sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/nfs/nfs4sysctl.c:31
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/nfs/nfs_callback_tcpport

- **路径：** /proc/sys/fs/nfs/nfs_callback_tcpport
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nfs_callback_tcpport（定义于 fs/nfs/nfs4sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/nfs/nfs4sysctl.c:22
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/nfs/nfs_congestion_kb

- **路径：** /proc/sys/fs/nfs/nfs_congestion_kb
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nfs_congestion_kb（定义于 fs/nfs/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/nfs/sysctl.c:26
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/nfs/nfs_mountpoint_timeout

- **路径：** /proc/sys/fs/nfs/nfs_mountpoint_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nfs_mountpoint_timeout（定义于 fs/nfs/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/nfs/sysctl.c:19
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/nfs/nlm_grace_period

- **路径：** /proc/sys/fs/nfs/nlm_grace_period
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nlm_grace_period（定义于 fs/lockd/svc.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/lockd/svc.c:423
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/nfs/nlm_tcpport

- **路径：** /proc/sys/fs/nfs/nlm_tcpport
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nlm_tcpport（定义于 fs/lockd/svc.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/lockd/svc.c:450
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/nfs/nlm_timeout

- **路径：** /proc/sys/fs/nfs/nlm_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nlm_timeout（定义于 fs/lockd/svc.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/lockd/svc.c:432
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/nfs/nlm_udpport

- **路径：** /proc/sys/fs/nfs/nlm_udpport
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nlm_udpport（定义于 fs/lockd/svc.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/lockd/svc.c:441
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/nfs/nsm_local_state

- **路径：** /proc/sys/fs/nfs/nsm_local_state
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nsm_local_state（定义于 fs/lockd/svc.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/lockd/svc.c:466
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/nfs/nsm_use_hostnames

- **路径：** /proc/sys/fs/nfs/nsm_use_hostnames
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nsm_use_hostnames（定义于 fs/lockd/svc.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/lockd/svc.c:459
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/nr_open

- **路径：** /proc/sys/fs/nr_open
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nr_open（定义于 fs/file_table.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/file_table.c:155
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/ocfs2/nm/hb_ctl_path

- **路径：** /proc/sys/fs/ocfs2/nm/hb_ctl_path
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 hb_ctl_path（定义于 fs/ocfs2/stackglue.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/ocfs2/stackglue.c:655
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/overflowgid

- **路径：** /proc/sys/fs/overflowgid
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 overflowgid（定义于 fs/sysctls.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/sysctls.c:21
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/overflowuid

- **路径：** /proc/sys/fs/overflowuid
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 overflowuid（定义于 fs/sysctls.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/sysctls.c:12
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/protected_fifos

- **路径：** /proc/sys/fs/protected_fifos
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 protected_fifos（定义于 fs/namei.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/namei.c:1128
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/protected_hardlinks

- **路径：** /proc/sys/fs/protected_hardlinks
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 protected_hardlinks（定义于 fs/namei.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/namei.c:1119
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/protected_regular

- **路径：** /proc/sys/fs/protected_regular
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 protected_regular（定义于 fs/namei.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/namei.c:1137
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/protected_symlinks

- **路径：** /proc/sys/fs/protected_symlinks
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 protected_symlinks（定义于 fs/namei.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/namei.c:1110
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/quota/allocated_dquots

- **路径：** /proc/sys/fs/quota/allocated_dquots
- **类型：** sysctl（0444）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 allocated_dquots（定义于 fs/quota/dquot.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/quota/dquot.c:2991
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/quota/cache_hits

- **路径：** /proc/sys/fs/quota/cache_hits
- **类型：** sysctl（0444）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 cache_hits（定义于 fs/quota/dquot.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/quota/dquot.c:2984
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/quota/drops

- **路径：** /proc/sys/fs/quota/drops
- **类型：** sysctl（0444）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 drops（定义于 fs/quota/dquot.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/quota/dquot.c:2963
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/quota/free_dquots

- **路径：** /proc/sys/fs/quota/free_dquots
- **类型：** sysctl（0444）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 free_dquots（定义于 fs/quota/dquot.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/quota/dquot.c:2998
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/quota/lookups

- **路径：** /proc/sys/fs/quota/lookups
- **类型：** sysctl（0444）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 lookups（定义于 fs/quota/dquot.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/quota/dquot.c:2956
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/quota/reads

- **路径：** /proc/sys/fs/quota/reads
- **类型：** sysctl（0444）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 reads（定义于 fs/quota/dquot.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/quota/dquot.c:2970
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/quota/syncs

- **路径：** /proc/sys/fs/quota/syncs
- **类型：** sysctl（0444）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 syncs（定义于 fs/quota/dquot.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/quota/dquot.c:3005
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/quota/warnings

- **路径：** /proc/sys/fs/quota/warnings
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 warnings（定义于 fs/quota/dquot.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/quota/dquot.c:3013
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/quota/writes

- **路径：** /proc/sys/fs/quota/writes
- **类型：** sysctl（0444）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 writes（定义于 fs/quota/dquot.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/quota/dquot.c:2977
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/suid_dumpable

- **路径：** /proc/sys/fs/suid_dumpable
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 suid_dumpable（定义于 fs/exec.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/exec.c:2225
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/verity/require_signatures

- **路径：** /proc/sys/fs/verity/require_signatures
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 require_signatures（定义于 fs/verity/init.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/verity/init.c:16
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/xfs/error_level

- **路径：** /proc/sys/fs/xfs/error_level
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 error_level（定义于 fs/xfs/xfs_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/xfs/xfs_sysctl.c:81
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/xfs/filestream_centisecs

- **路径：** /proc/sys/fs/xfs/filestream_centisecs
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 filestream_centisecs（定义于 fs/xfs/xfs_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/xfs/xfs_sysctl.c:153
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/xfs/inherit_noatime

- **路径：** /proc/sys/fs/xfs/inherit_noatime
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 inherit_noatime（定义于 fs/xfs/xfs_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/xfs/xfs_sysctl.c:117
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/xfs/inherit_nodefrag

- **路径：** /proc/sys/fs/xfs/inherit_nodefrag
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 inherit_nodefrag（定义于 fs/xfs/xfs_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/xfs/xfs_sysctl.c:144
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/xfs/inherit_nodump

- **路径：** /proc/sys/fs/xfs/inherit_nodump
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 inherit_nodump（定义于 fs/xfs/xfs_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/xfs/xfs_sysctl.c:108
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/xfs/inherit_nosymlinks

- **路径：** /proc/sys/fs/xfs/inherit_nosymlinks
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 inherit_nosymlinks（定义于 fs/xfs/xfs_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/xfs/xfs_sysctl.c:126
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/xfs/inherit_sync

- **路径：** /proc/sys/fs/xfs/inherit_sync
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 inherit_sync（定义于 fs/xfs/xfs_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/xfs/xfs_sysctl.c:99
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/xfs/panic_mask

- **路径：** /proc/sys/fs/xfs/panic_mask
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 panic_mask（定义于 fs/xfs/xfs_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/xfs/xfs_sysctl.c:71
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/xfs/rotorstep

- **路径：** /proc/sys/fs/xfs/rotorstep
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rotorstep（定义于 fs/xfs/xfs_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/xfs/xfs_sysctl.c:135
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/xfs/speculative_prealloc_lifetime

- **路径：** /proc/sys/fs/xfs/speculative_prealloc_lifetime
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 speculative_prealloc_lifetime（定义于 fs/xfs/xfs_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/xfs/xfs_sysctl.c:162
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/xfs/stats_clear

- **路径：** /proc/sys/fs/xfs/stats_clear
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 stats_clear（定义于 fs/xfs/xfs_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/xfs/xfs_sysctl.c:173
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/fs/xfs/xfssyncd_centisecs

- **路径：** /proc/sys/fs/xfs/xfssyncd_centisecs
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 xfssyncd_centisecs（定义于 fs/xfs/xfs_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/xfs/xfs_sysctl.c:90
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/ipc_sysctls/auto_msgmni

- **路径：** /proc/sys/ipc_sysctls/auto_msgmni
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 auto_msgmni（定义于 ipc/ipc_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** ipc/ipc_sysctl.c:128
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/ipc_sysctls/msg_next_id

- **路径：** /proc/sys/ipc_sysctls/msg_next_id
- **类型：** sysctl（0444）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 msg_next_id（定义于 ipc/ipc_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** ipc/ipc_sysctl.c:163
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/ipc_sysctls/msgmax

- **路径：** /proc/sys/ipc_sysctls/msgmax
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 msgmax（定义于 ipc/ipc_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** ipc/ipc_sysctl.c:110
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/ipc_sysctls/msgmnb

- **路径：** /proc/sys/ipc_sysctls/msgmnb
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 msgmnb（定义于 ipc/ipc_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** ipc/ipc_sysctl.c:137
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/ipc_sysctls/msgmni

- **路径：** /proc/sys/ipc_sysctls/msgmni
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 msgmni（定义于 ipc/ipc_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** ipc/ipc_sysctl.c:119
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/ipc_sysctls/sem

- **路径：** /proc/sys/ipc_sysctls/sem
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 sem（定义于 ipc/ipc_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** ipc/ipc_sysctl.c:146
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/ipc_sysctls/sem_next_id

- **路径：** /proc/sys/ipc_sysctls/sem_next_id
- **类型：** sysctl（0444）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 sem_next_id（定义于 ipc/ipc_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** ipc/ipc_sysctl.c:154
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/ipc_sysctls/shm_next_id

- **路径：** /proc/sys/ipc_sysctls/shm_next_id
- **类型：** sysctl（0444）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 shm_next_id（定义于 ipc/ipc_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** ipc/ipc_sysctl.c:172
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/ipc_sysctls/shm_rmid_forced

- **路径：** /proc/sys/ipc_sysctls/shm_rmid_forced
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 shm_rmid_forced（定义于 ipc/ipc_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** ipc/ipc_sysctl.c:101
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/ipc_sysctls/shmall

- **路径：** /proc/sys/ipc_sysctls/shmall
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 shmall（定义于 ipc/ipc_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** ipc/ipc_sysctl.c:85
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/ipc_sysctls/shmmax

- **路径：** /proc/sys/ipc_sysctls/shmmax
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 shmmax（定义于 ipc/ipc_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** ipc/ipc_sysctl.c:78
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/ipc_sysctls/shmmni

- **路径：** /proc/sys/ipc_sysctls/shmmni
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 shmmni（定义于 ipc/ipc_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** ipc/ipc_sysctl.c:92
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/acct

- **路径：** /proc/sys/kernel/acct
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 acct（定义于 kernel/acct.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/acct.c:76
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/arch

- **路径：** /proc/sys/kernel/arch
- **类型：** sysctl（0444）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 arch（定义于 kernel/utsname_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/utsname_sysctl.c:80
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/bpf_stats_enabled

- **路径：** /proc/sys/kernel/bpf_stats_enabled
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 bpf_stats_enabled（定义于 kernel/bpf/syscall.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/bpf/syscall.c:6545
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/cap_last_cap

- **路径：** /proc/sys/kernel/cap_last_cap
- **类型：** sysctl（0444）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 cap_last_cap（定义于 kernel/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/sysctl.c:1477
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/core_file_note_size_limit

- **路径：** /proc/sys/kernel/core_file_note_size_limit
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 core_file_note_size_limit（定义于 fs/coredump.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/coredump.c:1523
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/core_modes

- **路径：** /proc/sys/kernel/core_modes
- **类型：** sysctl（0444）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 core_modes（定义于 fs/coredump.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/coredump.c:1541
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/core_pattern

- **路径：** /proc/sys/kernel/core_pattern
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 core_pattern（定义于 fs/coredump.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/coredump.c:1507
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/core_pipe_limit

- **路径：** /proc/sys/kernel/core_pipe_limit
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 core_pipe_limit（定义于 fs/coredump.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/coredump.c:1514
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/core_sort_vma

- **路径：** /proc/sys/kernel/core_sort_vma
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 core_sort_vma（定义于 fs/coredump.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/coredump.c:1532
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/core_uses_pid

- **路径：** /proc/sys/kernel/core_uses_pid
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 core_uses_pid（定义于 fs/coredump.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/coredump.c:1500
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/dmesg_restrict

- **路径：** /proc/sys/kernel/dmesg_restrict
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 dmesg_restrict（定义于 kernel/printk/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/printk/sysctl.c:62
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/domainname

- **路径：** /proc/sys/kernel/domainname
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 domainname（定义于 kernel/utsname_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/utsname_sysctl.c:116
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/ftrace_dump_on_oops

- **路径：** /proc/sys/kernel/ftrace_dump_on_oops
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ftrace_dump_on_oops（定义于 kernel/trace/trace.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/trace/trace.c:157
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/ftrace_enabled

- **路径：** /proc/sys/kernel/ftrace_enabled
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ftrace_enabled（定义于 kernel/trace/ftrace.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/trace/ftrace.c:8978
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/hardlockup_all_cpu_backtrace

- **路径：** /proc/sys/kernel/hardlockup_all_cpu_backtrace
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 hardlockup_all_cpu_backtrace（定义于 kernel/watchdog.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/watchdog.c:1243
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/hardlockup_panic

- **路径：** /proc/sys/kernel/hardlockup_panic
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 hardlockup_panic（定义于 kernel/watchdog.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/watchdog.c:1233
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/hostname

- **路径：** /proc/sys/kernel/hostname
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 hostname（定义于 kernel/utsname_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/utsname_sysctl.c:108
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/hung_task_all_cpu_backtrace

- **路径：** /proc/sys/kernel/hung_task_all_cpu_backtrace
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 hung_task_all_cpu_backtrace（定义于 kernel/hung_task.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/hung_task.c:376
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/hung_task_check_count

- **路径：** /proc/sys/kernel/hung_task_check_count
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 hung_task_check_count（定义于 kernel/hung_task.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/hung_task.c:395
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/hung_task_check_interval_secs

- **路径：** /proc/sys/kernel/hung_task_check_interval_secs
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 hung_task_check_interval_secs（定义于 kernel/hung_task.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/hung_task.c:411
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/hung_task_detect_count

- **路径：** /proc/sys/kernel/hung_task_detect_count
- **类型：** sysctl（0444）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 hung_task_detect_count（定义于 kernel/hung_task.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/hung_task.c:427
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/hung_task_panic

- **路径：** /proc/sys/kernel/hung_task_panic
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 hung_task_panic（定义于 kernel/hung_task.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/hung_task.c:386
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/hung_task_timeout_secs

- **路径：** /proc/sys/kernel/hung_task_timeout_secs
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 hung_task_timeout_secs（定义于 kernel/hung_task.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/hung_task.c:403
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/hung_task_warnings

- **路径：** /proc/sys/kernel/hung_task_warnings
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 hung_task_warnings（定义于 kernel/hung_task.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/hung_task.c:419
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/kexec_load_disabled

- **路径：** /proc/sys/kernel/kexec_load_disabled
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 kexec_load_disabled（定义于 kernel/kexec_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/kexec_core.c:1085
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/kexec_load_limit_panic

- **路径：** /proc/sys/kernel/kexec_load_limit_panic
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 kexec_load_limit_panic（定义于 kernel/kexec_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/kexec_core.c:1095
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/kexec_load_limit_reboot

- **路径：** /proc/sys/kernel/kexec_load_limit_reboot
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 kexec_load_limit_reboot（定义于 kernel/kexec_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/kexec_core.c:1101
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/kptr_restrict

- **路径：** /proc/sys/kernel/kptr_restrict
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 kptr_restrict（定义于 kernel/printk/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/printk/sysctl.c:71
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/latencytop

- **路径：** /proc/sys/kernel/latencytop
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 latencytop（定义于 kernel/latencytop.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/latencytop.c:82
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/lock_stat

- **路径：** /proc/sys/kernel/lock_stat
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 lock_stat（定义于 kernel/locking/lockdep.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/locking/lockdep.c:100
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/max_lock_depth

- **路径：** /proc/sys/kernel/max_lock_depth
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_lock_depth（定义于 kernel/locking/rtmutex_api.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/locking/rtmutex_api.c:18
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/modprobe

- **路径：** /proc/sys/kernel/modprobe
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 modprobe（定义于 kernel/module/main.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/module/main.c:137
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/modules_disabled

- **路径：** /proc/sys/kernel/modules_disabled
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 modules_disabled（定义于 kernel/module/main.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/module/main.c:144
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/ngroups_max

- **路径：** /proc/sys/kernel/ngroups_max
- **类型：** sysctl（0444）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ngroups_max（定义于 kernel/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/sysctl.c:1470
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/nmi_watchdog

- **路径：** /proc/sys/kernel/nmi_watchdog
- **类型：** sysctl（0444）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nmi_watchdog（定义于 kernel/watchdog.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/watchdog.c:1257
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/ns_last_pid

- **路径：** /proc/sys/kernel/ns_last_pid
- **类型：** sysctl（0666）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ns_last_pid（定义于 kernel/pid_namespace.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/pid_namespace.c:309
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/numa_balancing

- **路径：** /proc/sys/kernel/numa_balancing
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 numa_balancing（定义于 kernel/sched/core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/sched/core.c:4733
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/numa_balancing_promote_rate_limit_MBps

- **路径：** /proc/sys/kernel/numa_balancing_promote_rate_limit_MBps
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 numa_balancing_promote_rate_limit_MBps（定义于 kernel/sched/fair.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/sched/fair.c:151
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/oops_all_cpu_backtrace

- **路径：** /proc/sys/kernel/oops_all_cpu_backtrace
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 oops_all_cpu_backtrace（定义于 kernel/panic.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/panic.c:142
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/oops_limit

- **路径：** /proc/sys/kernel/oops_limit
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 oops_limit（定义于 kernel/exit.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/exit.c:95
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/osrelease

- **路径：** /proc/sys/kernel/osrelease
- **类型：** sysctl（0444）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 osrelease（定义于 kernel/utsname_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/utsname_sysctl.c:94
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/ostype

- **路径：** /proc/sys/kernel/ostype
- **类型：** sysctl（0444）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ostype（定义于 kernel/utsname_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/utsname_sysctl.c:87
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/overflowgid

- **路径：** /proc/sys/kernel/overflowgid
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 overflowgid（定义于 kernel/sys.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/sys.c:195
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/overflowuid

- **路径：** /proc/sys/kernel/overflowuid
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 overflowuid（定义于 kernel/sys.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/sys.c:186
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/panic

- **路径：** /proc/sys/kernel/panic
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 panic（定义于 kernel/panic.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/panic.c:158
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/panic_on_oops

- **路径：** /proc/sys/kernel/panic_on_oops
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 panic_on_oops（定义于 kernel/panic.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/panic.c:165
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/panic_on_stackoverflow

- **路径：** /proc/sys/kernel/panic_on_stackoverflow
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 panic_on_stackoverflow（定义于 kernel/panic.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/panic.c:197
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/panic_on_warn

- **路径：** /proc/sys/kernel/panic_on_warn
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 panic_on_warn（定义于 kernel/panic.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/panic.c:179
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/panic_print

- **路径：** /proc/sys/kernel/panic_print
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 panic_print（定义于 kernel/panic.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/panic.c:172
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/panic_sys_info

- **路径：** /proc/sys/kernel/panic_sys_info
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 panic_sys_info（定义于 kernel/panic.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/panic.c:205
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/perf_cpu_time_max_percent

- **路径：** /proc/sys/kernel/perf_cpu_time_max_percent
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 perf_cpu_time_max_percent（定义于 kernel/events/core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/events/core.c:576
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/perf_event_max_contexts_per_stack

- **路径：** /proc/sys/kernel/perf_event_max_contexts_per_stack
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 perf_event_max_contexts_per_stack（定义于 kernel/events/callchain.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/events/callchain.c:302
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/perf_event_max_sample_rate

- **路径：** /proc/sys/kernel/perf_event_max_sample_rate
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 perf_event_max_sample_rate（定义于 kernel/events/core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/events/core.c:568
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/perf_event_max_stack

- **路径：** /proc/sys/kernel/perf_event_max_stack
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 perf_event_max_stack（定义于 kernel/events/callchain.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/events/callchain.c:293
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/perf_event_mlock_kb

- **路径：** /proc/sys/kernel/perf_event_mlock_kb
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 perf_event_mlock_kb（定义于 kernel/events/core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/events/core.c:561
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/perf_event_paranoid

- **路径：** /proc/sys/kernel/perf_event_paranoid
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 perf_event_paranoid（定义于 kernel/events/core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/events/core.c:554
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/poweroff_cmd

- **路径：** /proc/sys/kernel/poweroff_cmd
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 poweroff_cmd（定义于 kernel/reboot.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/reboot.c:1371
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/printk

- **路径：** /proc/sys/kernel/printk
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 printk（定义于 kernel/printk/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/printk/sysctl.c:25
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/printk_delay

- **路径：** /proc/sys/kernel/printk_delay
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 printk_delay（定义于 kernel/printk/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/printk/sysctl.c:46
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/printk_devkmsg

- **路径：** /proc/sys/kernel/printk_devkmsg
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 printk_devkmsg（定义于 kernel/printk/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/printk/sysctl.c:55
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/printk_ratelimit

- **路径：** /proc/sys/kernel/printk_ratelimit
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 printk_ratelimit（定义于 kernel/printk/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/printk/sysctl.c:32
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/printk_ratelimit_burst

- **路径：** /proc/sys/kernel/printk_ratelimit_burst
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 printk_ratelimit_burst（定义于 kernel/printk/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/printk/sysctl.c:39
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/prove_locking

- **路径：** /proc/sys/kernel/prove_locking
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 prove_locking（定义于 kernel/locking/lockdep.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/locking/lockdep.c:91
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/pty/max

- **路径：** /proc/sys/kernel/pty/max
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max（定义于 fs/devpts/inode.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/devpts/inode.c:51
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/pty/nr

- **路径：** /proc/sys/kernel/pty/nr
- **类型：** sysctl（0444）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nr（定义于 fs/devpts/inode.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/devpts/inode.c:67
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/pty/reserve

- **路径：** /proc/sys/kernel/pty/reserve
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 reserve（定义于 fs/devpts/inode.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/devpts/inode.c:59
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/randomize_va_space

- **路径：** /proc/sys/kernel/randomize_va_space
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 randomize_va_space（定义于 mm/memory.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/memory.c:135
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/sched_autogroup_enabled

- **路径：** /proc/sys/kernel/sched_autogroup_enabled
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 sched_autogroup_enabled（定义于 kernel/sched/autogroup.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/sched/autogroup.c:17
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/sched_cfs_bandwidth_slice_us

- **路径：** /proc/sys/kernel/sched_cfs_bandwidth_slice_us
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 sched_cfs_bandwidth_slice_us（定义于 kernel/sched/fair.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/sched/fair.c:141
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/sched_deadline_period_max_us

- **路径：** /proc/sys/kernel/sched_deadline_period_max_us
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 sched_deadline_period_max_us（定义于 kernel/sched/deadline.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/sched/deadline.c:39
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/sched_deadline_period_min_us

- **路径：** /proc/sys/kernel/sched_deadline_period_min_us
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 sched_deadline_period_min_us（定义于 kernel/sched/deadline.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/sched/deadline.c:47
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/sched_energy_aware

- **路径：** /proc/sys/kernel/sched_energy_aware
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 sched_energy_aware（定义于 kernel/sched/topology.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/sched/topology.c:301
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/sched_rr_timeslice_ms

- **路径：** /proc/sys/kernel/sched_rr_timeslice_ms
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 sched_rr_timeslice_ms（定义于 kernel/sched/rt.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/sched/rt.c:56
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/sched_rt_period_us

- **路径：** /proc/sys/kernel/sched_rt_period_us
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 sched_rt_period_us（定义于 kernel/sched/rt.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/sched/rt.c:38
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/sched_rt_runtime_us

- **路径：** /proc/sys/kernel/sched_rt_runtime_us
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 sched_rt_runtime_us（定义于 kernel/sched/rt.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/sched/rt.c:47
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/sched_schedstats

- **路径：** /proc/sys/kernel/sched_schedstats
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 sched_schedstats（定义于 kernel/sched/core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/sched/core.c:4699
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/sched_util_clamp_max

- **路径：** /proc/sys/kernel/sched_util_clamp_max
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 sched_util_clamp_max（定义于 kernel/sched/core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/sched/core.c:4717
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/sched_util_clamp_min

- **路径：** /proc/sys/kernel/sched_util_clamp_min
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 sched_util_clamp_min（定义于 kernel/sched/core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/sched/core.c:4710
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/sched_util_clamp_min_rt_default

- **路径：** /proc/sys/kernel/sched_util_clamp_min_rt_default
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 sched_util_clamp_min_rt_default（定义于 kernel/sched/core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/sched/core.c:4724
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/seccomp/actions_avail

- **路径：** /proc/sys/kernel/seccomp/actions_avail
- **类型：** sysctl（0444）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 actions_avail（定义于 kernel/seccomp.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/seccomp.c:2520
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/seccomp/actions_logged

- **路径：** /proc/sys/kernel/seccomp/actions_logged
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 actions_logged（定义于 kernel/seccomp.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/seccomp.c:2527
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/soft_watchdog

- **路径：** /proc/sys/kernel/soft_watchdog
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 soft_watchdog（定义于 kernel/watchdog.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/watchdog.c:1202
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/softlockup_all_cpu_backtrace

- **路径：** /proc/sys/kernel/softlockup_all_cpu_backtrace
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 softlockup_all_cpu_backtrace（定义于 kernel/watchdog.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/watchdog.c:1221
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/softlockup_panic

- **路径：** /proc/sys/kernel/softlockup_panic
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 softlockup_panic（定义于 kernel/watchdog.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/watchdog.c:1211
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/stack_erasing

- **路径：** /proc/sys/kernel/stack_erasing
- **类型：** sysctl（0600）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 stack_erasing（定义于 kernel/kstack_erase.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/kstack_erase.c:50
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/stack_tracer_enabled

- **路径：** /proc/sys/kernel/stack_tracer_enabled
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 stack_tracer_enabled（定义于 kernel/trace/trace_stack.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/trace/trace_stack.c:585
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/sysctl_writes_strict

- **路径：** /proc/sys/kernel/sysctl_writes_strict
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 sysctl_writes_strict（定义于 kernel/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/sysctl.c:1460
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/tainted

- **路径：** /proc/sys/kernel/tainted
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tainted（定义于 kernel/panic.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/panic.c:152
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/task_delayacct

- **路径：** /proc/sys/kernel/task_delayacct
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 task_delayacct（定义于 kernel/delayacct.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/delayacct.c:78
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/timer_migration

- **路径：** /proc/sys/kernel/timer_migration
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 timer_migration（定义于 kernel/time/timer.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/time/timer.c:313
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/traceoff_on_warning

- **路径：** /proc/sys/kernel/traceoff_on_warning
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 traceoff_on_warning（定义于 kernel/trace/trace.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/trace/trace.c:164
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/tracepoint_printk

- **路径：** /proc/sys/kernel/tracepoint_printk
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tracepoint_printk（定义于 kernel/trace/trace.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/trace/trace.c:171
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/unprivileged_bpf_disabled

- **路径：** /proc/sys/kernel/unprivileged_bpf_disabled
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 unprivileged_bpf_disabled（定义于 kernel/bpf/syscall.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/bpf/syscall.c:6536
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/user_events_max

- **路径：** /proc/sys/kernel/user_events_max
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 user_events_max（定义于 kernel/trace/trace_events_user.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/trace/trace_events_user.c:2901
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/usermodehelper/bset

- **路径：** /proc/sys/kernel/usermodehelper/bset
- **类型：** sysctl（0600）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 bset（定义于 kernel/umh.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/umh.c:549
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/usermodehelper/inheritable

- **路径：** /proc/sys/kernel/usermodehelper/inheritable
- **类型：** sysctl（0600）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 inheritable（定义于 kernel/umh.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/umh.c:556
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/version

- **路径：** /proc/sys/kernel/version
- **类型：** sysctl（0444）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 version（定义于 kernel/utsname_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/utsname_sysctl.c:101
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/warn_limit

- **路径：** /proc/sys/kernel/warn_limit
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 warn_limit（定义于 kernel/panic.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/panic.c:188
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/watchdog

- **路径：** /proc/sys/kernel/watchdog
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 watchdog（定义于 kernel/watchdog.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/watchdog.c:1176
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/watchdog_cpumask

- **路径：** /proc/sys/kernel/watchdog_cpumask
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 watchdog_cpumask（定义于 kernel/watchdog.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/watchdog.c:1194
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/kernel/watchdog_thresh

- **路径：** /proc/sys/kernel/watchdog_thresh
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 watchdog_thresh（定义于 kernel/watchdog.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/watchdog.c:1185
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/mq_sysctls/msg_default

- **路径：** /proc/sys/mq_sysctls/msg_default
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 msg_default（定义于 ipc/mq_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** ipc/mq_sysctl.c:50
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/mq_sysctls/msg_max

- **路径：** /proc/sys/mq_sysctls/msg_max
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 msg_max（定义于 ipc/mq_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** ipc/mq_sysctl.c:32
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/mq_sysctls/msgsize_default

- **路径：** /proc/sys/mq_sysctls/msgsize_default
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 msgsize_default（定义于 ipc/mq_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** ipc/mq_sysctl.c:59
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/mq_sysctls/msgsize_max

- **路径：** /proc/sys/mq_sysctls/msgsize_max
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 msgsize_max（定义于 ipc/mq_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** ipc/mq_sysctl.c:41
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/mq_sysctls/queues_max

- **路径：** /proc/sys/mq_sysctls/queues_max
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 queues_max（定义于 ipc/mq_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** ipc/mq_sysctl.c:25
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/accept_dad

- **路径：** /proc/sys/net/addrconf_sysctl/accept_dad
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 accept_dad（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7108
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/accept_ra

- **路径：** /proc/sys/net/addrconf_sysctl/accept_ra
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 accept_ra（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:6847
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/accept_ra_defrtr

- **路径：** /proc/sys/net/addrconf_sysctl/accept_ra_defrtr
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 accept_ra_defrtr（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:6976
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/accept_ra_from_local

- **路径：** /proc/sys/net/addrconf_sysctl/accept_ra_from_local
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 accept_ra_from_local（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7136
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/accept_ra_min_hop_limit

- **路径：** /proc/sys/net/addrconf_sysctl/accept_ra_min_hop_limit
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 accept_ra_min_hop_limit（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:6991
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/accept_ra_min_lft

- **路径：** /proc/sys/net/addrconf_sysctl/accept_ra_min_lft
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 accept_ra_min_lft（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:6998
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/accept_ra_mtu

- **路径：** /proc/sys/net/addrconf_sysctl/accept_ra_mtu
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 accept_ra_mtu（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7143
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/accept_ra_pinfo

- **路径：** /proc/sys/net/addrconf_sysctl/accept_ra_pinfo
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 accept_ra_pinfo（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7005
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/accept_ra_rt_info_max_plen

- **路径：** /proc/sys/net/addrconf_sysctl/accept_ra_rt_info_max_plen
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 accept_ra_rt_info_max_plen（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7053
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/accept_ra_rt_info_min_plen

- **路径：** /proc/sys/net/addrconf_sysctl/accept_ra_rt_info_min_plen
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 accept_ra_rt_info_min_plen（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7046
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/accept_ra_rtr_pref

- **路径：** /proc/sys/net/addrconf_sysctl/accept_ra_rtr_pref
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 accept_ra_rtr_pref（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7031
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/accept_redirects

- **路径：** /proc/sys/net/addrconf_sysctl/accept_redirects
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 accept_redirects（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:6854
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/accept_source_route

- **路径：** /proc/sys/net/addrconf_sysctl/accept_source_route
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 accept_source_route（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7069
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/accept_untracked_na

- **路径：** /proc/sys/net/addrconf_sysctl/accept_untracked_na
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 accept_untracked_na（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7282
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/addr_gen_mode

- **路径：** /proc/sys/net/addrconf_sysctl/addr_gen_mode
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 addr_gen_mode（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7216
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/autoconf

- **路径：** /proc/sys/net/addrconf_sysctl/autoconf
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 autoconf（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:6861
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/dad_transmits

- **路径：** /proc/sys/net/addrconf_sysctl/dad_transmits
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 dad_transmits（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:6868
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/disable_ipv6

- **路径：** /proc/sys/net/addrconf_sysctl/disable_ipv6
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 disable_ipv6（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7101
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/disable_policy

- **路径：** /proc/sys/net/addrconf_sysctl/disable_policy
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 disable_policy（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7223
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/drop_unicast_in_l2_multicast

- **路径：** /proc/sys/net/addrconf_sysctl/drop_unicast_in_l2_multicast
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 drop_unicast_in_l2_multicast（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7171
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/drop_unsolicited_na

- **路径：** /proc/sys/net/addrconf_sysctl/drop_unsolicited_na
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 drop_unsolicited_na（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7178
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/enhanced_dad

- **路径：** /proc/sys/net/addrconf_sysctl/enhanced_dad
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 enhanced_dad（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7209
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/force_forwarding

- **路径：** /proc/sys/net/addrconf_sysctl/force_forwarding
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 force_forwarding（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7291
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/force_mld_version

- **路径：** /proc/sys/net/addrconf_sysctl/force_mld_version
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 force_mld_version（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:6904
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/force_tllao

- **路径：** /proc/sys/net/addrconf_sysctl/force_tllao
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 force_tllao（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7115
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/forwarding

- **路径：** /proc/sys/net/addrconf_sysctl/forwarding
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 forwarding（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:6824
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/hop_limit

- **路径：** /proc/sys/net/addrconf_sysctl/hop_limit
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 hop_limit（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:6831
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/ignore_routes_with_linkdown

- **路径：** /proc/sys/net/addrconf_sysctl/ignore_routes_with_linkdown
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ignore_routes_with_linkdown（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7164
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/ioam6_enabled

- **路径：** /proc/sys/net/addrconf_sysctl/ioam6_enabled
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ioam6_enabled（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7248
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/ioam6_id

- **路径：** /proc/sys/net/addrconf_sysctl/ioam6_id
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ioam6_id（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7257
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/ioam6_id_wide

- **路径：** /proc/sys/net/addrconf_sysctl/ioam6_id_wide
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ioam6_id_wide（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7266
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/keep_addr_on_down

- **路径：** /proc/sys/net/addrconf_sysctl/keep_addr_on_down
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 keep_addr_on_down（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7185
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/max_addresses

- **路径：** /proc/sys/net/addrconf_sysctl/max_addresses
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_addresses（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:6969
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/max_desync_factor

- **路径：** /proc/sys/net/addrconf_sysctl/max_desync_factor
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_desync_factor（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:6962
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/mc_forwarding

- **路径：** /proc/sys/net/addrconf_sysctl/mc_forwarding
- **类型：** sysctl（0444）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 mc_forwarding（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7093
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/mldv1_unsolicited_report_interval

- **路径：** /proc/sys/net/addrconf_sysctl/mldv1_unsolicited_report_interval
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 mldv1_unsolicited_report_interval（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:6911
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/mldv2_unsolicited_report_interval

- **路径：** /proc/sys/net/addrconf_sysctl/mldv2_unsolicited_report_interval
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 mldv2_unsolicited_report_interval（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:6919
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/mtu

- **路径：** /proc/sys/net/addrconf_sysctl/mtu
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 mtu（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:6840
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/ndisc_evict_nocarrier

- **路径：** /proc/sys/net/addrconf_sysctl/ndisc_evict_nocarrier
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ndisc_evict_nocarrier（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7273
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/ndisc_notify

- **路径：** /proc/sys/net/addrconf_sysctl/ndisc_notify
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ndisc_notify（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7122
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/ndisc_tclass

- **路径：** /proc/sys/net/addrconf_sysctl/ndisc_tclass
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ndisc_tclass（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7230
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/optimistic_dad

- **路径：** /proc/sys/net/addrconf_sysctl/optimistic_dad
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 optimistic_dad（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7077
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/proxy_ndp

- **路径：** /proc/sys/net/addrconf_sysctl/proxy_ndp
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 proxy_ndp（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7062
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/ra_defrtr_metric

- **路径：** /proc/sys/net/addrconf_sysctl/ra_defrtr_metric
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ra_defrtr_metric（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:6983
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/ra_honor_pio_life

- **路径：** /proc/sys/net/addrconf_sysctl/ra_honor_pio_life
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ra_honor_pio_life（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7012
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/ra_honor_pio_pflag

- **路径：** /proc/sys/net/addrconf_sysctl/ra_honor_pio_pflag
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ra_honor_pio_pflag（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7021
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/regen_max_retry

- **路径：** /proc/sys/net/addrconf_sysctl/regen_max_retry
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 regen_max_retry（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:6955
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/regen_min_advance

- **路径：** /proc/sys/net/addrconf_sysctl/regen_min_advance
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 regen_min_advance（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:6948
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/router_probe_interval

- **路径：** /proc/sys/net/addrconf_sysctl/router_probe_interval
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 router_probe_interval（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7038
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/router_solicitation_delay

- **路径：** /proc/sys/net/addrconf_sysctl/router_solicitation_delay
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 router_solicitation_delay（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:6897
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/router_solicitation_interval

- **路径：** /proc/sys/net/addrconf_sysctl/router_solicitation_interval
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 router_solicitation_interval（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:6883
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/router_solicitation_max_interval

- **路径：** /proc/sys/net/addrconf_sysctl/router_solicitation_max_interval
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 router_solicitation_max_interval（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:6890
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/router_solicitations

- **路径：** /proc/sys/net/addrconf_sysctl/router_solicitations
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 router_solicitations（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:6875
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/rpl_seg_enabled

- **路径：** /proc/sys/net/addrconf_sysctl/rpl_seg_enabled
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rpl_seg_enabled（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7239
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/seg6_enabled

- **路径：** /proc/sys/net/addrconf_sysctl/seg6_enabled
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 seg6_enabled（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7193
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/seg6_require_hmac

- **路径：** /proc/sys/net/addrconf_sysctl/seg6_require_hmac
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 seg6_require_hmac（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7201
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/stable_secret

- **路径：** /proc/sys/net/addrconf_sysctl/stable_secret
- **类型：** sysctl（0600）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 stable_secret（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7150
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/suppress_frag_ndisc

- **路径：** /proc/sys/net/addrconf_sysctl/suppress_frag_ndisc
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 suppress_frag_ndisc（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7129
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/temp_prefered_lft

- **路径：** /proc/sys/net/addrconf_sysctl/temp_prefered_lft
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 temp_prefered_lft（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:6941
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/temp_valid_lft

- **路径：** /proc/sys/net/addrconf_sysctl/temp_valid_lft
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 temp_valid_lft（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:6934
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/use_oif_addrs_only

- **路径：** /proc/sys/net/addrconf_sysctl/use_oif_addrs_only
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 use_oif_addrs_only（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7157
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/use_optimistic

- **路径：** /proc/sys/net/addrconf_sysctl/use_optimistic
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 use_optimistic（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:7084
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/addrconf_sysctl/use_tempaddr

- **路径：** /proc/sys/net/addrconf_sysctl/use_tempaddr
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 use_tempaddr（定义于 net/ipv6/addrconf.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/addrconf.c:6927
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ax25_param/ax25_default_mode

- **路径：** /proc/sys/net/ax25_param/ax25_default_mode
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ax25_default_mode（定义于 net/ax25/sysctl_net_ax25.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ax25/sysctl_net_ax25.c:39
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ax25_param/backoff_type

- **路径：** /proc/sys/net/ax25_param/backoff_type
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 backoff_type（定义于 net/ax25/sysctl_net_ax25.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ax25/sysctl_net_ax25.c:47
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ax25_param/connect_mode

- **路径：** /proc/sys/net/ax25_param/connect_mode
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 connect_mode（定义于 net/ax25/sysctl_net_ax25.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ax25/sysctl_net_ax25.c:55
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ax25_param/dama_slave_timeout

- **路径：** /proc/sys/net/ax25_param/dama_slave_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 dama_slave_timeout（定义于 net/ax25/sysctl_net_ax25.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ax25/sysctl_net_ax25.c:136
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ax25_param/extended_window_size

- **路径：** /proc/sys/net/ax25_param/extended_window_size
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 extended_window_size（定义于 net/ax25/sysctl_net_ax25.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ax25/sysctl_net_ax25.c:71
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ax25_param/idle_timeout

- **路径：** /proc/sys/net/ax25_param/idle_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 idle_timeout（定义于 net/ax25/sysctl_net_ax25.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ax25/sysctl_net_ax25.c:103
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ax25_param/ip_default_mode

- **路径：** /proc/sys/net/ax25_param/ip_default_mode
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ip_default_mode（定义于 net/ax25/sysctl_net_ax25.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ax25/sysctl_net_ax25.c:31
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ax25_param/maximum_packet_length

- **路径：** /proc/sys/net/ax25_param/maximum_packet_length
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 maximum_packet_length（定义于 net/ax25/sysctl_net_ax25.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ax25/sysctl_net_ax25.c:119
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ax25_param/maximum_retry_count

- **路径：** /proc/sys/net/ax25_param/maximum_retry_count
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 maximum_retry_count（定义于 net/ax25/sysctl_net_ax25.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ax25/sysctl_net_ax25.c:111
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ax25_param/protocol

- **路径：** /proc/sys/net/ax25_param/protocol
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 protocol（定义于 net/ax25/sysctl_net_ax25.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ax25/sysctl_net_ax25.c:127
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ax25_param/standard_window_size

- **路径：** /proc/sys/net/ax25_param/standard_window_size
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 standard_window_size（定义于 net/ax25/sysctl_net_ax25.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ax25/sysctl_net_ax25.c:63
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ax25_param/t1_timeout

- **路径：** /proc/sys/net/ax25_param/t1_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 t1_timeout（定义于 net/ax25/sysctl_net_ax25.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ax25/sysctl_net_ax25.c:79
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ax25_param/t2_timeout

- **路径：** /proc/sys/net/ax25_param/t2_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 t2_timeout（定义于 net/ax25/sysctl_net_ax25.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ax25/sysctl_net_ax25.c:87
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ax25_param/t3_timeout

- **路径：** /proc/sys/net/ax25_param/t3_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 t3_timeout（定义于 net/ax25/sysctl_net_ax25.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ax25/sysctl_net_ax25.c:95
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ctl_forward_entry/ip_forward

- **路径：** /proc/sys/net/ctl_forward_entry/ip_forward
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ip_forward（定义于 net/ipv4/devinet.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/devinet.c:2734
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/empty/ack

- **路径：** /proc/sys/net/empty/ack
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ack（定义于 net/llc/sysctl_net_llc.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/llc/sysctl_net_llc.c:16
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/empty/busy

- **路径：** /proc/sys/net/empty/busy
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 busy（定义于 net/llc/sysctl_net_llc.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/llc/sysctl_net_llc.c:23
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/empty/p

- **路径：** /proc/sys/net/empty/p
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 p（定义于 net/llc/sysctl_net_llc.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/llc/sysctl_net_llc.c:30
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/empty/rej

- **路径：** /proc/sys/net/empty/rej
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rej（定义于 net/llc/sysctl_net_llc.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/llc/sysctl_net_llc.c:37
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ip4_frags_ctl/ipfrag_high_thresh

- **路径：** /proc/sys/net/ip4_frags_ctl/ipfrag_high_thresh
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ipfrag_high_thresh（定义于 net/ipv4/ip_fragment.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/ip_fragment.c:550
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ip4_frags_ctl/ipfrag_low_thresh

- **路径：** /proc/sys/net/ip4_frags_ctl/ipfrag_low_thresh
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ipfrag_low_thresh（定义于 net/ipv4/ip_fragment.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/ip_fragment.c:556
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ip4_frags_ctl/ipfrag_max_dist

- **路径：** /proc/sys/net/ip4_frags_ctl/ipfrag_max_dist
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ipfrag_max_dist（定义于 net/ipv4/ip_fragment.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/ip_fragment.c:568
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ip4_frags_ctl/ipfrag_secret_interval

- **路径：** /proc/sys/net/ip4_frags_ctl/ipfrag_secret_interval
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ipfrag_secret_interval（定义于 net/ipv4/ip_fragment.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/ip_fragment.c:580
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ip4_frags_ctl/ipfrag_time

- **路径：** /proc/sys/net/ip4_frags_ctl/ipfrag_time
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ipfrag_time（定义于 net/ipv4/ip_fragment.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/ip_fragment.c:562
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ip6_frags_ctl/ip6frag_high_thresh

- **路径：** /proc/sys/net/ip6_frags_ctl/ip6frag_high_thresh
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ip6frag_high_thresh（定义于 net/ipv6/reassembly.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/reassembly.c:423
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ip6_frags_ctl/ip6frag_low_thresh

- **路径：** /proc/sys/net/ip6_frags_ctl/ip6frag_low_thresh
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ip6frag_low_thresh（定义于 net/ipv6/reassembly.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/reassembly.c:429
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ip6_frags_ctl/ip6frag_secret_interval

- **路径：** /proc/sys/net/ip6_frags_ctl/ip6frag_secret_interval
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ip6frag_secret_interval（定义于 net/ipv6/reassembly.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/reassembly.c:446
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ip6_frags_ctl/ip6frag_time

- **路径：** /proc/sys/net/ip6_frags_ctl/ip6frag_time
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ip6frag_time（定义于 net/ipv6/reassembly.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/reassembly.c:435
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/cipso_cache_bucket_size

- **路径：** /proc/sys/net/ipv4_net/cipso_cache_bucket_size
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 cipso_cache_bucket_size（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:580
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/cipso_cache_enable

- **路径：** /proc/sys/net/ipv4_net/cipso_cache_enable
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 cipso_cache_enable（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:573
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/cipso_rbm_optfmt

- **路径：** /proc/sys/net/ipv4_net/cipso_rbm_optfmt
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 cipso_rbm_optfmt（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:587
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/cipso_rbm_strictvalid

- **路径：** /proc/sys/net/ipv4_net/cipso_rbm_strictvalid
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 cipso_rbm_strictvalid（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:594
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/fib_multipath_hash_fields

- **路径：** /proc/sys/net/ipv4_net/fib_multipath_hash_fields
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 fib_multipath_hash_fields（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1155
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/fib_multipath_hash_policy

- **路径：** /proc/sys/net/ipv4_net/fib_multipath_hash_policy
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 fib_multipath_hash_policy（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1146
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/fib_multipath_hash_seed

- **路径：** /proc/sys/net/ipv4_net/fib_multipath_hash_seed
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 fib_multipath_hash_seed（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1164
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/fib_multipath_use_neigh

- **路径：** /proc/sys/net/ipv4_net/fib_multipath_use_neigh
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 fib_multipath_use_neigh（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1137
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/fib_notify_on_flag_change

- **路径：** /proc/sys/net/ipv4_net/fib_notify_on_flag_change
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 fib_notify_on_flag_change（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1527
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/fib_sync_mem

- **路径：** /proc/sys/net/ipv4_net/fib_sync_mem
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 fib_sync_mem（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:615
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/fwmark_reflect

- **路径：** /proc/sys/net/ipv4_net/fwmark_reflect
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 fwmark_reflect（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:862
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/icmp_echo_enable_probe

- **路径：** /proc/sys/net/ipv4_net/icmp_echo_enable_probe
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 icmp_echo_enable_probe（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:643
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/icmp_echo_ignore_all

- **路径：** /proc/sys/net/ipv4_net/icmp_echo_ignore_all
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 icmp_echo_ignore_all（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:634
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/icmp_echo_ignore_broadcasts

- **路径：** /proc/sys/net/ipv4_net/icmp_echo_ignore_broadcasts
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 icmp_echo_ignore_broadcasts（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:652
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/icmp_errors_use_inbound_ifaddr

- **路径：** /proc/sys/net/ipv4_net/icmp_errors_use_inbound_ifaddr
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 icmp_errors_use_inbound_ifaddr（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:670
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/icmp_ignore_bogus_error_responses

- **路径：** /proc/sys/net/ipv4_net/icmp_ignore_bogus_error_responses
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 icmp_ignore_bogus_error_responses（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:661
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/icmp_msgs_burst

- **路径：** /proc/sys/net/ipv4_net/icmp_msgs_burst
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 icmp_msgs_burst（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:701
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/icmp_msgs_per_sec

- **路径：** /proc/sys/net/ipv4_net/icmp_msgs_per_sec
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 icmp_msgs_per_sec（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:693
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/icmp_ratelimit

- **路径：** /proc/sys/net/ipv4_net/icmp_ratelimit
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 icmp_ratelimit（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:679
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/icmp_ratemask

- **路径：** /proc/sys/net/ipv4_net/icmp_ratemask
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 icmp_ratemask（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:686
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/igmp_link_local_mcast_reports

- **路径：** /proc/sys/net/ipv4_net/igmp_link_local_mcast_reports
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 igmp_link_local_mcast_reports（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:934
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/igmp_max_memberships

- **路径：** /proc/sys/net/ipv4_net/igmp_max_memberships
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 igmp_max_memberships（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:941
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/igmp_max_msf

- **路径：** /proc/sys/net/ipv4_net/igmp_max_msf
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 igmp_max_msf（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:948
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/igmp_qrv

- **路径：** /proc/sys/net/ipv4_net/igmp_qrv
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 igmp_qrv（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:956
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/inet_peer_maxttl

- **路径：** /proc/sys/net/ipv4_net/inet_peer_maxttl
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 inet_peer_maxttl（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:551
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/inet_peer_minttl

- **路径：** /proc/sys/net/ipv4_net/inet_peer_minttl
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 inet_peer_minttl（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:544
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/inet_peer_threshold

- **路径：** /proc/sys/net/ipv4_net/inet_peer_threshold
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 inet_peer_threshold（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:537
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/ip_autobind_reuse

- **路径：** /proc/sys/net/ipv4_net/ip_autobind_reuse
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ip_autobind_reuse（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:853
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/ip_default_ttl

- **路径：** /proc/sys/net/ipv4_net/ip_default_ttl
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ip_default_ttl（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:800
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/ip_dynaddr

- **路径：** /proc/sys/net/ipv4_net/ip_dynaddr
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ip_dynaddr（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:763
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/ip_early_demux

- **路径：** /proc/sys/net/ipv4_net/ip_early_demux
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ip_early_demux（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:770
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/ip_forward_update_priority

- **路径：** /proc/sys/net/ipv4_net/ip_forward_update_priority
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ip_forward_update_priority（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:837
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/ip_forward_use_pmtu

- **路径：** /proc/sys/net/ipv4_net/ip_forward_use_pmtu
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ip_forward_use_pmtu（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:830
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/ip_local_port_range

- **路径：** /proc/sys/net/ipv4_net/ip_local_port_range
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ip_local_port_range（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:809
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/ip_local_reserved_ports

- **路径：** /proc/sys/net/ipv4_net/ip_local_reserved_ports
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ip_local_reserved_ports（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:816
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/ip_no_pmtu_disc

- **路径：** /proc/sys/net/ipv4_net/ip_no_pmtu_disc
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ip_no_pmtu_disc（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:823
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/ip_nonlocal_bind

- **路径：** /proc/sys/net/ipv4_net/ip_nonlocal_bind
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ip_nonlocal_bind（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:846
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/ip_unprivileged_port_start

- **路径：** /proc/sys/net/ipv4_net/ip_unprivileged_port_start
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ip_unprivileged_port_start（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1172
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/nexthop_compat_mode

- **路径：** /proc/sys/net/ipv4_net/nexthop_compat_mode
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nexthop_compat_mode（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:791
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/ping_group_range

- **路径：** /proc/sys/net/ipv4_net/ping_group_range
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ping_group_range（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:709
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/raw_l3mdev_accept

- **路径：** /proc/sys/net/ipv4_net/raw_l3mdev_accept
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 raw_l3mdev_accept（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:717
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_abort_on_overflow

- **路径：** /proc/sys/net/ipv4_net/tcp_abort_on_overflow
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_abort_on_overflow（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1262
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_adv_win_scale

- **路径：** /proc/sys/net/ipv4_net/tcp_adv_win_scale
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_adv_win_scale（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1300
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_allowed_congestion_control

- **路径：** /proc/sys/net/ipv4_net/tcp_allowed_congestion_control
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_allowed_congestion_control（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:978
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_app_win

- **路径：** /proc/sys/net/ipv4_net/tcp_app_win
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_app_win（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1291
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_autocorking

- **路径：** /proc/sys/net/ipv4_net/tcp_autocorking
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_autocorking（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1391
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_available_congestion_control

- **路径：** /proc/sys/net/ipv4_net/tcp_available_congestion_control
- **类型：** sysctl（0444）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_available_congestion_control（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:972
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_available_ulp

- **路径：** /proc/sys/net/ipv4_net/tcp_available_ulp
- **类型：** sysctl（0444）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_available_ulp（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:602
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_backlog_ack_defer

- **路径：** /proc/sys/net/ipv4_net/tcp_backlog_ack_defer
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_backlog_ack_defer（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1463
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_base_mss

- **路径：** /proc/sys/net/ipv4_net/tcp_base_mss
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_base_mss（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:894
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_challenge_ack_limit

- **路径：** /proc/sys/net/ipv4_net/tcp_challenge_ack_limit
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_challenge_ack_limit（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1360
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_child_ehash_entries

- **路径：** /proc/sys/net/ipv4_net/tcp_child_ehash_entries
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_child_ehash_entries（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1487
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_comp_sack_delay_ns

- **路径：** /proc/sys/net/ipv4_net/tcp_comp_sack_delay_ns
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_comp_sack_delay_ns（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1441
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_comp_sack_nr

- **路径：** /proc/sys/net/ipv4_net/tcp_comp_sack_nr
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_comp_sack_nr（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1455
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_comp_sack_slack_ns

- **路径：** /proc/sys/net/ipv4_net/tcp_comp_sack_slack_ns
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_comp_sack_slack_ns（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1448
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_congestion_control

- **路径：** /proc/sys/net/ipv4_net/tcp_congestion_control
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_congestion_control（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:965
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_dsack

- **路径：** /proc/sys/net/ipv4_net/tcp_dsack
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_dsack（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1284
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_early_demux

- **路径：** /proc/sys/net/ipv4_net/tcp_early_demux
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_early_demux（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:784
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_early_retrans

- **路径：** /proc/sys/net/ipv4_net/tcp_early_retrans
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_early_retrans（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1211
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_ecn

- **路径：** /proc/sys/net/ipv4_net/tcp_ecn
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_ecn（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:727
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_ecn_fallback

- **路径：** /proc/sys/net/ipv4_net/tcp_ecn_fallback
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_ecn_fallback（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:754
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_ecn_option

- **路径：** /proc/sys/net/ipv4_net/tcp_ecn_option
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_ecn_option（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:736
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_ecn_option_beacon

- **路径：** /proc/sys/net/ipv4_net/tcp_ecn_option_beacon
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_ecn_option_beacon（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:745
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_ehash_entries

- **路径：** /proc/sys/net/ipv4_net/tcp_ehash_entries
- **类型：** sysctl（0444）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_ehash_entries（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1481
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_fack

- **路径：** /proc/sys/net/ipv4_net/tcp_fack
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_fack（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1269
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_fastopen

- **路径：** /proc/sys/net/ipv4_net/tcp_fastopen
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_fastopen（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1109
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_fastopen_blackhole_timeout_sec

- **路径：** /proc/sys/net/ipv4_net/tcp_fastopen_blackhole_timeout_sec
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_fastopen_blackhole_timeout_sec（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1128
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_fastopen_key

- **路径：** /proc/sys/net/ipv4_net/tcp_fastopen_key
- **类型：** sysctl（0600）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_fastopen_key（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1116
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_fin_timeout

- **路径：** /proc/sys/net/ipv4_net/tcp_fin_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_fin_timeout（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1070
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_frto

- **路径：** /proc/sys/net/ipv4_net/tcp_frto
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_frto（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1309
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_fwmark_accept

- **路径：** /proc/sys/net/ipv4_net/tcp_fwmark_accept
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_fwmark_accept（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:869
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_invalid_ratelimit

- **路径：** /proc/sys/net/ipv4_net/tcp_invalid_ratelimit
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_invalid_ratelimit（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1400
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_keepalive_intvl

- **路径：** /proc/sys/net/ipv4_net/tcp_keepalive_intvl
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_keepalive_intvl（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:998
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_keepalive_probes

- **路径：** /proc/sys/net/ipv4_net/tcp_keepalive_probes
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_keepalive_probes（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:991
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_keepalive_time

- **路径：** /proc/sys/net/ipv4_net/tcp_keepalive_time
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_keepalive_time（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:984
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_l3mdev_accept

- **路径：** /proc/sys/net/ipv4_net/tcp_l3mdev_accept
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_l3mdev_accept（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:877
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_limit_output_bytes

- **路径：** /proc/sys/net/ipv4_net/tcp_limit_output_bytes
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_limit_output_bytes（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1353
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_low_latency

- **路径：** /proc/sys/net/ipv4_net/tcp_low_latency
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_low_latency（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:565
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_max_orphans

- **路径：** /proc/sys/net/ipv4_net/tcp_max_orphans
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_max_orphans（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:530
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_max_reordering

- **路径：** /proc/sys/net/ipv4_net/tcp_max_reordering
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_max_reordering（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1276
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_max_syn_backlog

- **路径：** /proc/sys/net/ipv4_net/tcp_max_syn_backlog
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_max_syn_backlog（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1102
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_max_tw_buckets

- **路径：** /proc/sys/net/ipv4_net/tcp_max_tw_buckets
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_max_tw_buckets（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:627
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_mem

- **路径：** /proc/sys/net/ipv4_net/tcp_mem
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_mem（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:558
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_migrate_req

- **路径：** /proc/sys/net/ipv4_net/tcp_migrate_req
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_migrate_req（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1030
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_min_rtt_wlen

- **路径：** /proc/sys/net/ipv4_net/tcp_min_rtt_wlen
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_min_rtt_wlen（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1382
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_min_snd_mss

- **路径：** /proc/sys/net/ipv4_net/tcp_min_snd_mss
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_min_snd_mss（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:901
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_min_tso_segs

- **路径：** /proc/sys/net/ipv4_net/tcp_min_tso_segs
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_min_tso_segs（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1367
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_moderate_rcvbuf

- **路径：** /proc/sys/net/ipv4_net/tcp_moderate_rcvbuf
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_moderate_rcvbuf（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1332
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_mtu_probe_floor

- **路径：** /proc/sys/net/ipv4_net/tcp_mtu_probe_floor
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_mtu_probe_floor（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:910
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_mtu_probing

- **路径：** /proc/sys/net/ipv4_net/tcp_mtu_probing
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_mtu_probing（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:887
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_no_metrics_save

- **路径：** /proc/sys/net/ipv4_net/tcp_no_metrics_save
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_no_metrics_save（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1316
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_no_ssthresh_metrics_save

- **路径：** /proc/sys/net/ipv4_net/tcp_no_ssthresh_metrics_save
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_no_ssthresh_metrics_save（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1323
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_notsent_lowat

- **路径：** /proc/sys/net/ipv4_net/tcp_notsent_lowat
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_notsent_lowat（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1077
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_orphan_retries

- **路径：** /proc/sys/net/ipv4_net/tcp_orphan_retries
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_orphan_retries（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1063
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_pacing_ca_ratio

- **路径：** /proc/sys/net/ipv4_net/tcp_pacing_ca_ratio
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_pacing_ca_ratio（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1416
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_pacing_ss_ratio

- **路径：** /proc/sys/net/ipv4_net/tcp_pacing_ss_ratio
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_pacing_ss_ratio（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1407
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_pingpong_thresh

- **路径：** /proc/sys/net/ipv4_net/tcp_pingpong_thresh
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_pingpong_thresh（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1595
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_plb_cong_thresh

- **路径：** /proc/sys/net/ipv4_net/tcp_plb_cong_thresh
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_plb_cong_thresh（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1568
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_plb_enabled

- **路径：** /proc/sys/net/ipv4_net/tcp_plb_enabled
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_plb_enabled（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1536
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_plb_idle_rehash_rounds

- **路径：** /proc/sys/net/ipv4_net/tcp_plb_idle_rehash_rounds
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_plb_idle_rehash_rounds（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1545
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_plb_rehash_rounds

- **路径：** /proc/sys/net/ipv4_net/tcp_plb_rehash_rounds
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_plb_rehash_rounds（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1553
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_plb_suspend_rto_sec

- **路径：** /proc/sys/net/ipv4_net/tcp_plb_suspend_rto_sec
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_plb_suspend_rto_sec（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1561
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_probe_interval

- **路径：** /proc/sys/net/ipv4_net/tcp_probe_interval
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_probe_interval（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:926
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_probe_threshold

- **路径：** /proc/sys/net/ipv4_net/tcp_probe_threshold
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_probe_threshold（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:919
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_recovery

- **路径：** /proc/sys/net/ipv4_net/tcp_recovery
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_recovery（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1220
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_reflect_tos

- **路径：** /proc/sys/net/ipv4_net/tcp_reflect_tos
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_reflect_tos（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1472
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_reordering

- **路径：** /proc/sys/net/ipv4_net/tcp_reordering
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_reordering（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1039
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_retrans_collapse

- **路径：** /proc/sys/net/ipv4_net/tcp_retrans_collapse
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_retrans_collapse（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1241
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_retries1

- **路径：** /proc/sys/net/ipv4_net/tcp_retries1
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_retries1（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1048
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_retries2

- **路径：** /proc/sys/net/ipv4_net/tcp_retries2
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_retries2（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1056
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_rfc1337

- **路径：** /proc/sys/net/ipv4_net/tcp_rfc1337
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_rfc1337（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1255
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_rmem

- **路径：** /proc/sys/net/ipv4_net/tcp_rmem
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_rmem（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1433
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_rto_max_ms

- **路径：** /proc/sys/net/ipv4_net/tcp_rto_max_ms
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_rto_max_ms（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1611
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_rto_min_us

- **路径：** /proc/sys/net/ipv4_net/tcp_rto_min_us
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_rto_min_us（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1603
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_sack

- **路径：** /proc/sys/net/ipv4_net/tcp_sack
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_sack（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1190
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_shrink_window

- **路径：** /proc/sys/net/ipv4_net/tcp_shrink_window
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_shrink_window（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1586
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_slow_start_after_idle

- **路径：** /proc/sys/net/ipv4_net/tcp_slow_start_after_idle
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_slow_start_after_idle（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1234
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_stdurg

- **路径：** /proc/sys/net/ipv4_net/tcp_stdurg
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_stdurg（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1248
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_syn_linear_timeouts

- **路径：** /proc/sys/net/ipv4_net/tcp_syn_linear_timeouts
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_syn_linear_timeouts（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1577
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_syn_retries

- **路径：** /proc/sys/net/ipv4_net/tcp_syn_retries
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_syn_retries（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1005
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_synack_retries

- **路径：** /proc/sys/net/ipv4_net/tcp_synack_retries
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_synack_retries（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1014
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_syncookies

- **路径：** /proc/sys/net/ipv4_net/tcp_syncookies
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_syncookies（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1022
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_thin_linear_timeouts

- **路径：** /proc/sys/net/ipv4_net/tcp_thin_linear_timeouts
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_thin_linear_timeouts（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1227
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_timestamps

- **路径：** /proc/sys/net/ipv4_net/tcp_timestamps
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_timestamps（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1204
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_tso_rtt_log

- **路径：** /proc/sys/net/ipv4_net/tcp_tso_rtt_log
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_tso_rtt_log（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1375
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_tso_win_divisor

- **路径：** /proc/sys/net/ipv4_net/tcp_tso_win_divisor
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_tso_win_divisor（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1339
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_tw_reuse

- **路径：** /proc/sys/net/ipv4_net/tcp_tw_reuse
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_tw_reuse（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1084
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_tw_reuse_delay

- **路径：** /proc/sys/net/ipv4_net/tcp_tw_reuse_delay
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_tw_reuse_delay（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1093
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_window_scaling

- **路径：** /proc/sys/net/ipv4_net/tcp_window_scaling
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_window_scaling（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1197
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_wmem

- **路径：** /proc/sys/net/ipv4_net/tcp_wmem
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_wmem（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1425
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/tcp_workaround_signed_windows

- **路径：** /proc/sys/net/ipv4_net/tcp_workaround_signed_windows
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_workaround_signed_windows（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1346
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/udp_child_hash_entries

- **路径：** /proc/sys/net/ipv4_net/udp_child_hash_entries
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 udp_child_hash_entries（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1502
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/udp_early_demux

- **路径：** /proc/sys/net/ipv4_net/udp_early_demux
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 udp_early_demux（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:777
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/udp_hash_entries

- **路径：** /proc/sys/net/ipv4_net/udp_hash_entries
- **类型：** sysctl（0444）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 udp_hash_entries（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1496
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/udp_l3mdev_accept

- **路径：** /proc/sys/net/ipv4_net/udp_l3mdev_accept
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 udp_l3mdev_accept（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1180
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/udp_mem

- **路径：** /proc/sys/net/ipv4_net/udp_mem
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 udp_mem（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:608
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/udp_rmem_min

- **路径：** /proc/sys/net/ipv4_net/udp_rmem_min
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 udp_rmem_min（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1511
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_net/udp_wmem_min

- **路径：** /proc/sys/net/ipv4_net/udp_wmem_min
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 udp_wmem_min（定义于 net/ipv4/sysctl_net_ipv4.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/sysctl_net_ipv4.c:1519
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_route_netns/error_burst

- **路径：** /proc/sys/net/ipv4_route_netns/error_burst
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 error_burst（定义于 net/ipv4/route.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/route.c:3578
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_route_netns/error_cost

- **路径：** /proc/sys/net/ipv4_route_netns/error_cost
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 error_cost（定义于 net/ipv4/route.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/route.c:3571
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_route_netns/gc_elasticity

- **路径：** /proc/sys/net/ipv4_route_netns/gc_elasticity
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 gc_elasticity（定义于 net/ipv4/route.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/route.c:3585
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_route_netns/gc_interval

- **路径：** /proc/sys/net/ipv4_route_netns/gc_interval
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 gc_interval（定义于 net/ipv4/route.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/route.c:3543
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_route_netns/gc_min_interval

- **路径：** /proc/sys/net/ipv4_route_netns/gc_min_interval
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 gc_min_interval（定义于 net/ipv4/route.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/route.c:3522
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_route_netns/gc_min_interval_ms

- **路径：** /proc/sys/net/ipv4_route_netns/gc_min_interval_ms
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 gc_min_interval_ms（定义于 net/ipv4/route.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/route.c:3529
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_route_netns/gc_thresh

- **路径：** /proc/sys/net/ipv4_route_netns/gc_thresh
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 gc_thresh（定义于 net/ipv4/route.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/route.c:3506
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_route_netns/gc_timeout

- **路径：** /proc/sys/net/ipv4_route_netns/gc_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 gc_timeout（定义于 net/ipv4/route.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/route.c:3536
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_route_netns/max_size

- **路径：** /proc/sys/net/ipv4_route_netns/max_size
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_size（定义于 net/ipv4/route.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/route.c:3513
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_route_netns/min_adv_mss

- **路径：** /proc/sys/net/ipv4_route_netns/min_adv_mss
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 min_adv_mss（定义于 net/ipv4/route.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/route.c:3618
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_route_netns/min_pmtu

- **路径：** /proc/sys/net/ipv4_route_netns/min_pmtu
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 min_pmtu（定义于 net/ipv4/route.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/route.c:3603
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_route_netns/mtu_expires

- **路径：** /proc/sys/net/ipv4_route_netns/mtu_expires
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 mtu_expires（定义于 net/ipv4/route.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/route.c:3611
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_route_netns/redirect_load

- **路径：** /proc/sys/net/ipv4_route_netns/redirect_load
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 redirect_load（定义于 net/ipv4/route.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/route.c:3550
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_route_netns/redirect_number

- **路径：** /proc/sys/net/ipv4_route_netns/redirect_number
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 redirect_number（定义于 net/ipv4/route.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/route.c:3557
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv4_route_netns/redirect_silence

- **路径：** /proc/sys/net/ipv4_route_netns/redirect_silence
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 redirect_silence（定义于 net/ipv4/route.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/route.c:3564
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_icmp_table_template/echo_ignore_all

- **路径：** /proc/sys/net/ipv6_icmp_table_template/echo_ignore_all
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 echo_ignore_all（定义于 net/ipv6/icmp.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/icmp.c:1188
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_icmp_table_template/echo_ignore_anycast

- **路径：** /proc/sys/net/ipv6_icmp_table_template/echo_ignore_anycast
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 echo_ignore_anycast（定义于 net/ipv6/icmp.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/icmp.c:1202
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_icmp_table_template/echo_ignore_multicast

- **路径：** /proc/sys/net/ipv6_icmp_table_template/echo_ignore_multicast
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 echo_ignore_multicast（定义于 net/ipv6/icmp.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/icmp.c:1195
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_icmp_table_template/error_anycast_as_unicast

- **路径：** /proc/sys/net/ipv6_icmp_table_template/error_anycast_as_unicast
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 error_anycast_as_unicast（定义于 net/ipv6/icmp.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/icmp.c:1216
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_icmp_table_template/ratelimit

- **路径：** /proc/sys/net/ipv6_icmp_table_template/ratelimit
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ratelimit（定义于 net/ipv6/icmp.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/icmp.c:1181
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_icmp_table_template/ratemask

- **路径：** /proc/sys/net/ipv6_icmp_table_template/ratemask
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ratemask（定义于 net/ipv6/icmp.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/icmp.c:1209
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_rotable/anycast_src_echo_reply

- **路径：** /proc/sys/net/ipv6_rotable/anycast_src_echo_reply
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 anycast_src_echo_reply（定义于 net/ipv6/sysctl_net_ipv6.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/sysctl_net_ipv6.c:73
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_rotable/auto_flowlabels

- **路径：** /proc/sys/net/ipv6_rotable/auto_flowlabels
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 auto_flowlabels（定义于 net/ipv6/sysctl_net_ipv6.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/sysctl_net_ipv6.c:87
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_rotable/bindv6only

- **路径：** /proc/sys/net/ipv6_rotable/bindv6only
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 bindv6only（定义于 net/ipv6/sysctl_net_ipv6.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/sysctl_net_ipv6.c:66
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_rotable/calipso_cache_bucket_size

- **路径：** /proc/sys/net/ipv6_rotable/calipso_cache_bucket_size
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 calipso_cache_bucket_size（定义于 net/ipv6/sysctl_net_ipv6.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/sysctl_net_ipv6.c:243
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_rotable/calipso_cache_enable

- **路径：** /proc/sys/net/ipv6_rotable/calipso_cache_enable
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 calipso_cache_enable（定义于 net/ipv6/sysctl_net_ipv6.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/sysctl_net_ipv6.c:236
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_rotable/fib_multipath_hash_fields

- **路径：** /proc/sys/net/ipv6_rotable/fib_multipath_hash_fields
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 fib_multipath_hash_fields（定义于 net/ipv6/sysctl_net_ipv6.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/sysctl_net_ipv6.c:176
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_rotable/fib_multipath_hash_policy

- **路径：** /proc/sys/net/ipv6_rotable/fib_multipath_hash_policy
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 fib_multipath_hash_policy（定义于 net/ipv6/sysctl_net_ipv6.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/sysctl_net_ipv6.c:167
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_rotable/fib_notify_on_flag_change

- **路径：** /proc/sys/net/ipv6_rotable/fib_notify_on_flag_change
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 fib_notify_on_flag_change（定义于 net/ipv6/sysctl_net_ipv6.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/sysctl_net_ipv6.c:192
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_rotable/flowlabel_consistency

- **路径：** /proc/sys/net/ipv6_rotable/flowlabel_consistency
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 flowlabel_consistency（定义于 net/ipv6/sysctl_net_ipv6.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/sysctl_net_ipv6.c:80
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_rotable/flowlabel_reflect

- **路径：** /proc/sys/net/ipv6_rotable/flowlabel_reflect
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 flowlabel_reflect（定义于 net/ipv6/sysctl_net_ipv6.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/sysctl_net_ipv6.c:130
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_rotable/flowlabel_state_ranges

- **路径：** /proc/sys/net/ipv6_rotable/flowlabel_state_ranges
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 flowlabel_state_ranges（定义于 net/ipv6/sysctl_net_ipv6.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/sysctl_net_ipv6.c:116
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_rotable/fwmark_reflect

- **路径：** /proc/sys/net/ipv6_rotable/fwmark_reflect
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 fwmark_reflect（定义于 net/ipv6/sysctl_net_ipv6.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/sysctl_net_ipv6.c:95
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_rotable/idgen_delay

- **路径：** /proc/sys/net/ipv6_rotable/idgen_delay
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 idgen_delay（定义于 net/ipv6/sysctl_net_ipv6.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/sysctl_net_ipv6.c:109
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_rotable/idgen_retries

- **路径：** /proc/sys/net/ipv6_rotable/idgen_retries
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 idgen_retries（定义于 net/ipv6/sysctl_net_ipv6.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/sysctl_net_ipv6.c:102
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_rotable/ioam6_id

- **路径：** /proc/sys/net/ipv6_rotable/ioam6_id
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ioam6_id（定义于 net/ipv6/sysctl_net_ipv6.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/sysctl_net_ipv6.c:201
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_rotable/ioam6_id_wide

- **路径：** /proc/sys/net/ipv6_rotable/ioam6_id_wide
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ioam6_id_wide（定义于 net/ipv6/sysctl_net_ipv6.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/sysctl_net_ipv6.c:209
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_rotable/ip_nonlocal_bind

- **路径：** /proc/sys/net/ipv6_rotable/ip_nonlocal_bind
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ip_nonlocal_bind（定义于 net/ipv6/sysctl_net_ipv6.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/sysctl_net_ipv6.c:123
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_rotable/max_dst_opts_length

- **路径：** /proc/sys/net/ipv6_rotable/max_dst_opts_length
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_dst_opts_length（定义于 net/ipv6/sysctl_net_ipv6.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/sysctl_net_ipv6.c:153
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_rotable/max_dst_opts_number

- **路径：** /proc/sys/net/ipv6_rotable/max_dst_opts_number
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_dst_opts_number（定义于 net/ipv6/sysctl_net_ipv6.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/sysctl_net_ipv6.c:139
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_rotable/max_hbh_length

- **路径：** /proc/sys/net/ipv6_rotable/max_hbh_length
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_hbh_length（定义于 net/ipv6/sysctl_net_ipv6.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/sysctl_net_ipv6.c:160
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_rotable/max_hbh_opts_number

- **路径：** /proc/sys/net/ipv6_rotable/max_hbh_opts_number
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_hbh_opts_number（定义于 net/ipv6/sysctl_net_ipv6.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/sysctl_net_ipv6.c:146
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_rotable/mld_max_msf

- **路径：** /proc/sys/net/ipv6_rotable/mld_max_msf
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 mld_max_msf（定义于 net/ipv6/sysctl_net_ipv6.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/sysctl_net_ipv6.c:220
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_rotable/mld_qrv

- **路径：** /proc/sys/net/ipv6_rotable/mld_qrv
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 mld_qrv（定义于 net/ipv6/sysctl_net_ipv6.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/sysctl_net_ipv6.c:227
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_rotable/seg6_flowlabel

- **路径：** /proc/sys/net/ipv6_rotable/seg6_flowlabel
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 seg6_flowlabel（定义于 net/ipv6/sysctl_net_ipv6.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/sysctl_net_ipv6.c:185
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_route_table_template/flush

- **路径：** /proc/sys/net/ipv6_route_table_template/flush
- **类型：** sysctl（0200）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 flush（定义于 net/ipv6/route.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/route.c:6559
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_route_table_template/gc_elasticity

- **路径：** /proc/sys/net/ipv6_route_table_template/gc_elasticity
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 gc_elasticity（定义于 net/ipv6/route.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/route.c:6587
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_route_table_template/gc_interval

- **路径：** /proc/sys/net/ipv6_route_table_template/gc_interval
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 gc_interval（定义于 net/ipv6/route.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/route.c:6580
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_route_table_template/gc_min_interval

- **路径：** /proc/sys/net/ipv6_route_table_template/gc_min_interval
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 gc_min_interval（定义于 net/ipv6/route.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/route.c:6566
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_route_table_template/gc_min_interval_ms

- **路径：** /proc/sys/net/ipv6_route_table_template/gc_min_interval_ms
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 gc_min_interval_ms（定义于 net/ipv6/route.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/route.c:6608
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_route_table_template/gc_thresh

- **路径：** /proc/sys/net/ipv6_route_table_template/gc_thresh
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 gc_thresh（定义于 net/ipv6/route.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/route.c:6552
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_route_table_template/gc_timeout

- **路径：** /proc/sys/net/ipv6_route_table_template/gc_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 gc_timeout（定义于 net/ipv6/route.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/route.c:6573
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_route_table_template/max_size

- **路径：** /proc/sys/net/ipv6_route_table_template/max_size
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_size（定义于 net/ipv6/route.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/route.c:6545
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_route_table_template/min_adv_mss

- **路径：** /proc/sys/net/ipv6_route_table_template/min_adv_mss
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 min_adv_mss（定义于 net/ipv6/route.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/route.c:6601
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_route_table_template/mtu_expires

- **路径：** /proc/sys/net/ipv6_route_table_template/mtu_expires
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 mtu_expires（定义于 net/ipv6/route.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/route.c:6594
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/ipv6_route_table_template/skip_notify_on_dev_down

- **路径：** /proc/sys/net/ipv6_route_table_template/skip_notify_on_dev_down
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 skip_notify_on_dev_down（定义于 net/ipv6/route.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/route.c:6615
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/lowpan_frags_ctl/6lowpanfrag_high_thresh

- **路径：** /proc/sys/net/lowpan_frags_ctl/6lowpanfrag_high_thresh
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 6lowpanfrag_high_thresh（定义于 net/ieee802154/6lowpan/reassembly.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ieee802154/6lowpan/reassembly.c:331
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/lowpan_frags_ctl/6lowpanfrag_low_thresh

- **路径：** /proc/sys/net/lowpan_frags_ctl/6lowpanfrag_low_thresh
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 6lowpanfrag_low_thresh（定义于 net/ieee802154/6lowpan/reassembly.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ieee802154/6lowpan/reassembly.c:337
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/lowpan_frags_ctl/6lowpanfrag_secret_interval

- **路径：** /proc/sys/net/lowpan_frags_ctl/6lowpanfrag_secret_interval
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 6lowpanfrag_secret_interval（定义于 net/ieee802154/6lowpan/reassembly.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ieee802154/6lowpan/reassembly.c:354
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/lowpan_frags_ctl/6lowpanfrag_time

- **路径：** /proc/sys/net/lowpan_frags_ctl/6lowpanfrag_time
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 6lowpanfrag_time（定义于 net/ieee802154/6lowpan/reassembly.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ieee802154/6lowpan/reassembly.c:343
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/mpls/default_ttl

- **路径：** /proc/sys/net/mpls/default_ttl
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 default_ttl（定义于 net/mpls/af_mpls.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/mpls/af_mpls.c:2645
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/mpls/input

- **路径：** /proc/sys/net/mpls/input
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 input（定义于 net/mpls/af_mpls.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/mpls/af_mpls.c:1373
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/mpls/ip_ttl_propagate

- **路径：** /proc/sys/net/mpls/ip_ttl_propagate
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ip_ttl_propagate（定义于 net/mpls/af_mpls.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/mpls/af_mpls.c:2636
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/mpls/platform_labels

- **路径：** /proc/sys/net/mpls/platform_labels
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 platform_labels（定义于 net/mpls/af_mpls.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/mpls/af_mpls.c:2629
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/mptcp_sysctl/add_addr_timeout

- **路径：** /proc/sys/net/mptcp_sysctl/add_addr_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 add_addr_timeout（定义于 net/mptcp/ctrl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/mptcp/ctrl.c:287
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/mptcp_sysctl/allow_join_initial_addr_port

- **路径：** /proc/sys/net/mptcp_sysctl/allow_join_initial_addr_port
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 allow_join_initial_addr_port（定义于 net/mptcp/ctrl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/mptcp/ctrl.c:301
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/mptcp_sysctl/available_path_managers

- **路径：** /proc/sys/net/mptcp_sysctl/available_path_managers
- **类型：** sysctl（0444）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 available_path_managers（定义于 net/mptcp/ctrl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/mptcp/ctrl.c:360
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/mptcp_sysctl/available_schedulers

- **路径：** /proc/sys/net/mptcp_sysctl/available_schedulers
- **类型：** sysctl（0444）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 available_schedulers（定义于 net/mptcp/ctrl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/mptcp/ctrl.c:329
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/mptcp_sysctl/blackhole_timeout

- **路径：** /proc/sys/net/mptcp_sysctl/blackhole_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 blackhole_timeout（定义于 net/mptcp/ctrl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/mptcp/ctrl.c:341
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/mptcp_sysctl/checksum_enabled

- **路径：** /proc/sys/net/mptcp_sysctl/checksum_enabled
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 checksum_enabled（定义于 net/mptcp/ctrl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/mptcp/ctrl.c:293
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/mptcp_sysctl/close_timeout

- **路径：** /proc/sys/net/mptcp_sysctl/close_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 close_timeout（定义于 net/mptcp/ctrl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/mptcp/ctrl.c:335
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/mptcp_sysctl/enabled

- **路径：** /proc/sys/net/mptcp_sysctl/enabled
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 enabled（定义于 net/mptcp/ctrl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/mptcp/ctrl.c:276
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/mptcp_sysctl/path_manager

- **路径：** /proc/sys/net/mptcp_sysctl/path_manager
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 path_manager（定义于 net/mptcp/ctrl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/mptcp/ctrl.c:354
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/mptcp_sysctl/pm_type

- **路径：** /proc/sys/net/mptcp_sysctl/pm_type
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 pm_type（定义于 net/mptcp/ctrl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/mptcp/ctrl.c:315
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/mptcp_sysctl/scheduler

- **路径：** /proc/sys/net/mptcp_sysctl/scheduler
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 scheduler（定义于 net/mptcp/ctrl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/mptcp/ctrl.c:323
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/mptcp_sysctl/stale_loss_cnt

- **路径：** /proc/sys/net/mptcp_sysctl/stale_loss_cnt
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 stale_loss_cnt（定义于 net/mptcp/ctrl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/mptcp/ctrl.c:309
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/mptcp_sysctl/syn_retrans_before_tcp_fallback

- **路径：** /proc/sys/net/mptcp_sysctl/syn_retrans_before_tcp_fallback
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 syn_retrans_before_tcp_fallback（定义于 net/mptcp/ctrl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/mptcp/ctrl.c:348
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/neigh_vars/gc_interval

- **路径：** /proc/sys/net/neigh_vars/gc_interval
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 gc_interval（定义于 net/core/neighbour.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/neighbour.c:3804
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/neigh_vars/gc_thresh1

- **路径：** /proc/sys/net/neigh_vars/gc_thresh1
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 gc_thresh1（定义于 net/core/neighbour.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/neighbour.c:3810
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/neigh_vars/gc_thresh2

- **路径：** /proc/sys/net/neigh_vars/gc_thresh2
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 gc_thresh2（定义于 net/core/neighbour.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/neighbour.c:3818
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/neigh_vars/gc_thresh3

- **路径：** /proc/sys/net/neigh_vars/gc_thresh3
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 gc_thresh3（定义于 net/core/neighbour.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/neighbour.c:3826
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/bpf_jit_enable

- **路径：** /proc/sys/net/netns_core/bpf_jit_enable
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 bpf_jit_enable（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:441
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/bpf_jit_harden

- **路径：** /proc/sys/net/netns_core/bpf_jit_harden
- **类型：** sysctl（0600）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 bpf_jit_harden（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:456
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/bpf_jit_kallsyms

- **路径：** /proc/sys/net/netns_core/bpf_jit_kallsyms
- **类型：** sysctl（0600）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 bpf_jit_kallsyms（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:465
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/bpf_jit_limit

- **路径：** /proc/sys/net/netns_core/bpf_jit_limit
- **类型：** sysctl（0600）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 bpf_jit_limit（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:475
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/busy_poll

- **路径：** /proc/sys/net/netns_core/busy_poll
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 busy_poll（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:529
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/busy_read

- **路径：** /proc/sys/net/netns_core/busy_read
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 busy_read（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:537
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/default_qdisc

- **路径：** /proc/sys/net/netns_core/default_qdisc
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 default_qdisc（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:547
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/dev_weight

- **路径：** /proc/sys/net/netns_core/dev_weight
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 dev_weight（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:402
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/dev_weight_rx_bias

- **路径：** /proc/sys/net/netns_core/dev_weight_rx_bias
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 dev_weight_rx_bias（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:410
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/dev_weight_tx_bias

- **路径：** /proc/sys/net/netns_core/dev_weight_tx_bias
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 dev_weight_tx_bias（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:418
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/devconf_inherit_init_net

- **路径：** /proc/sys/net/netns_core/devconf_inherit_init_net
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 devconf_inherit_init_net（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:594
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/fb_tunnels_only_for_init_net

- **路径：** /proc/sys/net/netns_core/fb_tunnels_only_for_init_net
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 fb_tunnels_only_for_init_net（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:585
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/flow_limit_cpu_bitmap

- **路径：** /proc/sys/net/netns_core/flow_limit_cpu_bitmap
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 flow_limit_cpu_bitmap（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:515
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/flow_limit_table_len

- **路径：** /proc/sys/net/netns_core/flow_limit_table_len
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 flow_limit_table_len（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:520
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/gro_normal_batch

- **路径：** /proc/sys/net/netns_core/gro_normal_batch
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 gro_normal_batch（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:610
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/high_order_alloc_disable

- **路径：** /proc/sys/net/netns_core/high_order_alloc_disable
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 high_order_alloc_disable（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:603
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/max_skb_frags

- **路径：** /proc/sys/net/netns_core/max_skb_frags
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_skb_frags（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:568
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/mem_pcpu_rsv

- **路径：** /proc/sys/net/netns_core/mem_pcpu_rsv
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 mem_pcpu_rsv（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:394
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/message_burst

- **路径：** /proc/sys/net/netns_core/message_burst
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 message_burst（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:499
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/message_cost

- **路径：** /proc/sys/net/netns_core/message_cost
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 message_cost（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:492
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/netdev_budget

- **路径：** /proc/sys/net/netns_core/netdev_budget
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 netdev_budget（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:554
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/netdev_budget_usecs

- **路径：** /proc/sys/net/netns_core/netdev_budget_usecs
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 netdev_budget_usecs（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:577
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/netdev_max_backlog

- **路径：** /proc/sys/net/netns_core/netdev_max_backlog
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 netdev_max_backlog（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:426
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/netdev_rss_key

- **路径：** /proc/sys/net/netns_core/netdev_rss_key
- **类型：** sysctl（0444）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 netdev_rss_key（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:433
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/netdev_tstamp_prequeue

- **路径：** /proc/sys/net/netns_core/netdev_tstamp_prequeue
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 netdev_tstamp_prequeue（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:485
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/netdev_unregister_timeout_secs

- **路径：** /proc/sys/net/netns_core/netdev_unregister_timeout_secs
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 netdev_unregister_timeout_secs（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:618
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/optmem_max

- **路径：** /proc/sys/net/netns_core/optmem_max
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 optmem_max（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:654
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/rmem_default

- **路径：** /proc/sys/net/netns_core/rmem_default
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rmem_default（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:707
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/rmem_max

- **路径：** /proc/sys/net/netns_core/rmem_max
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rmem_max（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:691
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/rps_default_mask

- **路径：** /proc/sys/net/netns_core/rps_default_mask
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rps_default_mask（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:639
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/rps_sock_flow_entries

- **路径：** /proc/sys/net/netns_core/rps_sock_flow_entries
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rps_sock_flow_entries（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:507
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/skb_defer_max

- **路径：** /proc/sys/net/netns_core/skb_defer_max
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 skb_defer_max（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:627
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/somaxconn

- **路径：** /proc/sys/net/netns_core/somaxconn
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 somaxconn（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:646
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/tstamp_allow_data

- **路径：** /proc/sys/net/netns_core/tstamp_allow_data
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tstamp_allow_data（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:671
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/txrehash

- **路径：** /proc/sys/net/netns_core/txrehash
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 txrehash（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:662
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/warnings

- **路径：** /proc/sys/net/netns_core/warnings
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 warnings（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:561
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/wmem_default

- **路径：** /proc/sys/net/netns_core/wmem_default
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 wmem_default（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:699
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/netns_core/wmem_max

- **路径：** /proc/sys/net/netns_core/wmem_max
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 wmem_max（定义于 net/core/sysctl_net_core.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/core/sysctl_net_core.c:683
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_frag6_sysctl/nf_conntrack_frag6_high_thresh

- **路径：** /proc/sys/net/nf_ct_frag6_sysctl/nf_conntrack_frag6_high_thresh
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_frag6_high_thresh（定义于 net/ipv6/netfilter/nf_conntrack_reasm.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/netfilter/nf_conntrack_reasm.c:60
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_frag6_sysctl/nf_conntrack_frag6_low_thresh

- **路径：** /proc/sys/net/nf_ct_frag6_sysctl/nf_conntrack_frag6_low_thresh
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_frag6_low_thresh（定义于 net/ipv6/netfilter/nf_conntrack_reasm.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/netfilter/nf_conntrack_reasm.c:54
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_frag6_sysctl/nf_conntrack_frag6_timeout

- **路径：** /proc/sys/net/nf_ct_frag6_sysctl/nf_conntrack_frag6_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_frag6_timeout（定义于 net/ipv6/netfilter/nf_conntrack_reasm.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/netfilter/nf_conntrack_reasm.c:48
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_acct

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_acct
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_acct（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:693
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_buckets

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_buckets
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_buckets（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:661
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_checksum

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_checksum
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_checksum（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:668
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_count

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_count
- **类型：** sysctl（0444）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_count（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:655
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_events

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_events
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_events（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:703
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_expect_max

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_expect_max
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_expect_max（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:684
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_generic_timeout

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_generic_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_generic_timeout（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:724
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_gre_timeout

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_gre_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_gre_timeout（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:911
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_gre_timeout_stream

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_gre_timeout_stream
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_gre_timeout_stream（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:917
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_icmp_timeout

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_icmp_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_icmp_timeout（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:848
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_icmpv6_timeout

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_icmpv6_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_icmpv6_timeout（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:854
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_log_invalid

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_log_invalid
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_log_invalid（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:677
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_max

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_max
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_max（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:646
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_sctp_timeout_closed

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_sctp_timeout_closed
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_sctp_timeout_closed（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:861
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_sctp_timeout_cookie_echoed

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_sctp_timeout_cookie_echoed
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_sctp_timeout_cookie_echoed（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:873
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_sctp_timeout_cookie_wait

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_sctp_timeout_cookie_wait
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_sctp_timeout_cookie_wait（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:867
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_sctp_timeout_established

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_sctp_timeout_established
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_sctp_timeout_established（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:879
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_sctp_timeout_heartbeat_sent

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_sctp_timeout_heartbeat_sent
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_sctp_timeout_heartbeat_sent（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:903
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_sctp_timeout_shutdown_ack_sent

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_sctp_timeout_shutdown_ack_sent
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_sctp_timeout_shutdown_ack_sent（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:897
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_sctp_timeout_shutdown_recd

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_sctp_timeout_shutdown_recd
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_sctp_timeout_shutdown_recd（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:891
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_sctp_timeout_shutdown_sent

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_sctp_timeout_shutdown_sent
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_sctp_timeout_shutdown_sent（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:885
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_tcp_be_liberal

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_tcp_be_liberal
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_tcp_be_liberal（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:806
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_tcp_ignore_invalid_rst

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_tcp_ignore_invalid_rst
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_tcp_ignore_invalid_rst（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:814
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_tcp_loose

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_tcp_loose
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_tcp_loose（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:798
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_tcp_max_retrans

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_tcp_max_retrans
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_tcp_max_retrans（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:822
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_tcp_timeout_close

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_tcp_timeout_close
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_tcp_timeout_close（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:772
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_tcp_timeout_close_wait

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_tcp_timeout_close_wait
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_tcp_timeout_close_wait（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:754
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_tcp_timeout_established

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_tcp_timeout_established
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_tcp_timeout_established（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:742
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_tcp_timeout_fin_wait

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_tcp_timeout_fin_wait
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_tcp_timeout_fin_wait（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:748
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_tcp_timeout_last_ack

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_tcp_timeout_last_ack
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_tcp_timeout_last_ack（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:760
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_tcp_timeout_max_retrans

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_tcp_timeout_max_retrans
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_tcp_timeout_max_retrans（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:778
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_tcp_timeout_syn_recv

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_tcp_timeout_syn_recv
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_tcp_timeout_syn_recv（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:736
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_tcp_timeout_syn_sent

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_tcp_timeout_syn_sent
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_tcp_timeout_syn_sent（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:730
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_tcp_timeout_time_wait

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_tcp_timeout_time_wait
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_tcp_timeout_time_wait（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:766
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_tcp_timeout_unacknowledged

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_tcp_timeout_unacknowledged
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_tcp_timeout_unacknowledged（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:784
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_timestamp

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_timestamp
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_timestamp（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:714
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_udp_timeout

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_udp_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_udp_timeout（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:828
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_conntrack_udp_timeout_stream

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_conntrack_udp_timeout_stream
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_conntrack_udp_timeout_stream（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:834
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_flowtable_tcp_timeout

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_flowtable_tcp_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_flowtable_tcp_timeout（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:791
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_ct_netfilter/nf_flowtable_udp_timeout

- **路径：** /proc/sys/net/nf_ct_netfilter/nf_flowtable_udp_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_flowtable_udp_timeout（定义于 net/netfilter/nf_conntrack_standalone.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_conntrack_standalone.c:841
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_log_sysctl_ftable/nf_log_all_netns

- **路径：** /proc/sys/net/nf_log_sysctl_ftable/nf_log_all_netns
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_log_all_netns（定义于 net/netfilter/nf_log.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_log.c:429
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nf_lwtunnel_sysctl/nf_hooks_lwtunnel

- **路径：** /proc/sys/net/nf_lwtunnel_sysctl/nf_hooks_lwtunnel
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nf_hooks_lwtunnel（定义于 net/netfilter/nf_hooks_lwtunnel.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/nf_hooks_lwtunnel.c:59
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nr/default_path_quality

- **路径：** /proc/sys/net/nr/default_path_quality
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 default_path_quality（定义于 net/netrom/sysctl_net_netrom.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netrom/sysctl_net_netrom.c:36
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nr/link_fails_count

- **路径：** /proc/sys/net/nr/link_fails_count
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 link_fails_count（定义于 net/netrom/sysctl_net_netrom.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netrom/sysctl_net_netrom.c:126
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nr/network_ttl_initialiser

- **路径：** /proc/sys/net/nr/network_ttl_initialiser
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 network_ttl_initialiser（定义于 net/netrom/sysctl_net_netrom.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netrom/sysctl_net_netrom.c:54
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nr/obsolescence_count_initialiser

- **路径：** /proc/sys/net/nr/obsolescence_count_initialiser
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 obsolescence_count_initialiser（定义于 net/netrom/sysctl_net_netrom.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netrom/sysctl_net_netrom.c:45
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nr/reset

- **路径：** /proc/sys/net/nr/reset
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 reset（定义于 net/netrom/sysctl_net_netrom.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netrom/sysctl_net_netrom.c:135
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nr/routing_control

- **路径：** /proc/sys/net/nr/routing_control
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 routing_control（定义于 net/netrom/sysctl_net_netrom.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netrom/sysctl_net_netrom.c:117
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nr/transport_acknowledge_delay

- **路径：** /proc/sys/net/nr/transport_acknowledge_delay
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 transport_acknowledge_delay（定义于 net/netrom/sysctl_net_netrom.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netrom/sysctl_net_netrom.c:81
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nr/transport_busy_delay

- **路径：** /proc/sys/net/nr/transport_busy_delay
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 transport_busy_delay（定义于 net/netrom/sysctl_net_netrom.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netrom/sysctl_net_netrom.c:90
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nr/transport_maximum_tries

- **路径：** /proc/sys/net/nr/transport_maximum_tries
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 transport_maximum_tries（定义于 net/netrom/sysctl_net_netrom.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netrom/sysctl_net_netrom.c:72
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nr/transport_no_activity_timeout

- **路径：** /proc/sys/net/nr/transport_no_activity_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 transport_no_activity_timeout（定义于 net/netrom/sysctl_net_netrom.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netrom/sysctl_net_netrom.c:108
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nr/transport_requested_window_size

- **路径：** /proc/sys/net/nr/transport_requested_window_size
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 transport_requested_window_size（定义于 net/netrom/sysctl_net_netrom.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netrom/sysctl_net_netrom.c:99
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/nr/transport_timeout

- **路径：** /proc/sys/net/nr/transport_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 transport_timeout（定义于 net/netrom/sysctl_net_netrom.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netrom/sysctl_net_netrom.c:63
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/phonet/local_port_range

- **路径：** /proc/sys/net/phonet/local_port_range
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 local_port_range（定义于 net/phonet/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/phonet/sysctl.c:78
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/rds_ib_sysctl/flow_control

- **路径：** /proc/sys/net/rds_ib_sysctl/flow_control
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 flow_control（定义于 net/rds/ib_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/rds/ib_sysctl.c:100
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/rds_ib_sysctl/max_recv_allocation

- **路径：** /proc/sys/net/rds_ib_sysctl/max_recv_allocation
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_recv_allocation（定义于 net/rds/ib_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/rds/ib_sysctl.c:93
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/rds_ib_sysctl/max_recv_wr

- **路径：** /proc/sys/net/rds_ib_sysctl/max_recv_wr
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_recv_wr（定义于 net/rds/ib_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/rds/ib_sysctl.c:75
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/rds_ib_sysctl/max_send_wr

- **路径：** /proc/sys/net/rds_ib_sysctl/max_send_wr
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_send_wr（定义于 net/rds/ib_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/rds/ib_sysctl.c:66
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/rds_ib_sysctl/max_unsignaled_wr

- **路径：** /proc/sys/net/rds_ib_sysctl/max_unsignaled_wr
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_unsignaled_wr（定义于 net/rds/ib_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/rds/ib_sysctl.c:84
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/rds_sysctl_rds/max_unacked_bytes

- **路径：** /proc/sys/net/rds_sysctl_rds/max_unacked_bytes
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_unacked_bytes（定义于 net/rds/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/rds/sysctl.c:79
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/rds_sysctl_rds/max_unacked_packets

- **路径：** /proc/sys/net/rds_sysctl_rds/max_unacked_packets
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_unacked_packets（定义于 net/rds/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/rds/sysctl.c:72
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/rds_sysctl_rds/ping_enable

- **路径：** /proc/sys/net/rds_sysctl_rds/ping_enable
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ping_enable（定义于 net/rds/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/rds/sysctl.c:86
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/rds_sysctl_rds/reconnect_max_delay_ms

- **路径：** /proc/sys/net/rds_sysctl_rds/reconnect_max_delay_ms
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 reconnect_max_delay_ms（定义于 net/rds/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/rds/sysctl.c:63
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/rds_sysctl_rds/reconnect_min_delay_ms

- **路径：** /proc/sys/net/rds_sysctl_rds/reconnect_min_delay_ms
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 reconnect_min_delay_ms（定义于 net/rds/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/rds/sysctl.c:54
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/rds_tcp_sysctl/rds_tcp_rcvbuf

- **路径：** /proc/sys/net/rds_tcp_sysctl/rds_tcp_rcvbuf
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rds_tcp_rcvbuf（定义于 net/rds/tcp.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/rds/tcp.c:84
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/rds_tcp_sysctl/rds_tcp_sndbuf

- **路径：** /proc/sys/net/rds_tcp_sysctl/rds_tcp_sndbuf
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rds_tcp_sndbuf（定义于 net/rds/tcp.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/rds/tcp.c:75
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/rose/acknowledge_hold_back_timeout

- **路径：** /proc/sys/net/rose/acknowledge_hold_back_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 acknowledge_hold_back_timeout（定义于 net/rose/sysctl_net_rose.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/rose/sysctl_net_rose.c:71
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/rose/call_request_timeout

- **路径：** /proc/sys/net/rose/call_request_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 call_request_timeout（定义于 net/rose/sysctl_net_rose.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/rose/sysctl_net_rose.c:35
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/rose/clear_request_timeout

- **路径：** /proc/sys/net/rose/clear_request_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 clear_request_timeout（定义于 net/rose/sysctl_net_rose.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/rose/sysctl_net_rose.c:53
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/rose/link_fail_timeout

- **路径：** /proc/sys/net/rose/link_fail_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 link_fail_timeout（定义于 net/rose/sysctl_net_rose.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/rose/sysctl_net_rose.c:89
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/rose/maximum_virtual_circuits

- **路径：** /proc/sys/net/rose/maximum_virtual_circuits
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 maximum_virtual_circuits（定义于 net/rose/sysctl_net_rose.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/rose/sysctl_net_rose.c:98
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/rose/no_activity_timeout

- **路径：** /proc/sys/net/rose/no_activity_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 no_activity_timeout（定义于 net/rose/sysctl_net_rose.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/rose/sysctl_net_rose.c:62
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/rose/reset_request_timeout

- **路径：** /proc/sys/net/rose/reset_request_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 reset_request_timeout（定义于 net/rose/sysctl_net_rose.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/rose/sysctl_net_rose.c:44
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/rose/restart_request_timeout

- **路径：** /proc/sys/net/rose/restart_request_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 restart_request_timeout（定义于 net/rose/sysctl_net_rose.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/rose/sysctl_net_rose.c:26
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/rose/routing_control

- **路径：** /proc/sys/net/rose/routing_control
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 routing_control（定义于 net/rose/sysctl_net_rose.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/rose/sysctl_net_rose.c:80
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/rose/window_size

- **路径：** /proc/sys/net/rose/window_size
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 window_size（定义于 net/rose/sysctl_net_rose.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/rose/sysctl_net_rose.c:107
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/rxrpc_sysctl/idle_ack_delay

- **路径：** /proc/sys/net/rxrpc_sysctl/idle_ack_delay
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 idle_ack_delay（定义于 net/rxrpc/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/rxrpc/sysctl.c:46
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/rxrpc_sysctl/idle_conn_expiry

- **路径：** /proc/sys/net/rxrpc_sysctl/idle_conn_expiry
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 idle_conn_expiry（定义于 net/rxrpc/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/rxrpc/sysctl.c:55
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/rxrpc_sysctl/idle_conn_fast_expiry

- **路径：** /proc/sys/net/rxrpc_sysctl/idle_conn_fast_expiry
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 idle_conn_fast_expiry（定义于 net/rxrpc/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/rxrpc/sysctl.c:64
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/rxrpc_sysctl/inject_rx_delay

- **路径：** /proc/sys/net/rxrpc_sysctl/inject_rx_delay
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 inject_rx_delay（定义于 net/rxrpc/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/rxrpc/sysctl.c:76
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/rxrpc_sysctl/max_backlog

- **路径：** /proc/sys/net/rxrpc_sysctl/max_backlog
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_backlog（定义于 net/rxrpc/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/rxrpc/sysctl.c:97
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/rxrpc_sysctl/reap_client_conns

- **路径：** /proc/sys/net/rxrpc_sysctl/reap_client_conns
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 reap_client_conns（定义于 net/rxrpc/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/rxrpc/sysctl.c:88
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/rxrpc_sysctl/rx_jumbo_max

- **路径：** /proc/sys/net/rxrpc_sysctl/rx_jumbo_max
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rx_jumbo_max（定义于 net/rxrpc/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/rxrpc/sysctl.c:124
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/rxrpc_sysctl/rx_mtu

- **路径：** /proc/sys/net/rxrpc_sysctl/rx_mtu
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rx_mtu（定义于 net/rxrpc/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/rxrpc/sysctl.c:115
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/rxrpc_sysctl/rx_window_size

- **路径：** /proc/sys/net/rxrpc_sysctl/rx_window_size
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rx_window_size（定义于 net/rxrpc/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/rxrpc/sysctl.c:106
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/rxrpc_sysctl/soft_ack_delay

- **路径：** /proc/sys/net/rxrpc_sysctl/soft_ack_delay
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 soft_ack_delay（定义于 net/rxrpc/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/rxrpc/sysctl.c:37
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/addip_enable

- **路径：** /proc/sys/net/sctp_net/addip_enable
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 addip_enable（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:258
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/addip_noauth_enable

- **路径：** /proc/sys/net/sctp_net/addip_noauth_enable
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 addip_noauth_enable（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:265
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/addr_scope_policy

- **路径：** /proc/sys/net/sctp_net/addr_scope_policy
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 addr_scope_policy（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:332
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/association_max_retrans

- **路径：** /proc/sys/net/sctp_net/association_max_retrans
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 association_max_retrans（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:210
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/auth_enable

- **路径：** /proc/sys/net/sctp_net/auth_enable
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 auth_enable（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:286
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/cookie_hmac_alg

- **路径：** /proc/sys/net/sctp_net/cookie_hmac_alg
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 cookie_hmac_alg（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:176
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/cookie_preserve_enable

- **路径：** /proc/sys/net/sctp_net/cookie_preserve_enable
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 cookie_preserve_enable（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:169
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/default_auto_asconf

- **路径：** /proc/sys/net/sctp_net/default_auto_asconf
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 default_auto_asconf（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:251
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/ecn_enable

- **路径：** /proc/sys/net/sctp_net/ecn_enable
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ecn_enable（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:300
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/encap_port

- **路径：** /proc/sys/net/sctp_net/encap_port
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 encap_port（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:323
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/hb_interval

- **路径：** /proc/sys/net/sctp_net/hb_interval
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 hb_interval（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:201
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/intl_enable

- **路径：** /proc/sys/net/sctp_net/intl_enable
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 intl_enable（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:293
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/l3mdev_accept

- **路径：** /proc/sys/net/sctp_net/l3mdev_accept
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 l3mdev_accept（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:360
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/max_autoclose

- **路径：** /proc/sys/net/sctp_net/max_autoclose
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_autoclose（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:350
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/max_burst

- **路径：** /proc/sys/net/sctp_net/max_burst
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_burst（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:160
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/max_init_retransmits

- **路径：** /proc/sys/net/sctp_net/max_init_retransmits
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_init_retransmits（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:228
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/path_max_retrans

- **路径：** /proc/sys/net/sctp_net/path_max_retrans
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 path_max_retrans（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:219
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/pf_enable

- **路径：** /proc/sys/net/sctp_net/pf_enable
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 pf_enable（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:370
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/pf_expose

- **路径：** /proc/sys/net/sctp_net/pf_expose
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 pf_expose（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:377
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/pf_retrans

- **路径：** /proc/sys/net/sctp_net/pf_retrans
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 pf_retrans（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:115
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/plpmtud_probe_interval

- **路径：** /proc/sys/net/sctp_net/plpmtud_probe_interval
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 plpmtud_probe_interval（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:307
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/prsctp_enable

- **路径：** /proc/sys/net/sctp_net/prsctp_enable
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 prsctp_enable（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:272
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/ps_retrans

- **路径：** /proc/sys/net/sctp_net/ps_retrans
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ps_retrans（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:124
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/rcvbuf_policy

- **路径：** /proc/sys/net/sctp_net/rcvbuf_policy
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rcvbuf_policy（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:244
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/reconf_enable

- **路径：** /proc/sys/net/sctp_net/reconf_enable
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 reconf_enable（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:279
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/rto_alpha_exp_divisor

- **路径：** /proc/sys/net/sctp_net/rto_alpha_exp_divisor
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rto_alpha_exp_divisor（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:142
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/rto_beta_exp_divisor

- **路径：** /proc/sys/net/sctp_net/rto_beta_exp_divisor
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rto_beta_exp_divisor（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:151
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/rto_initial

- **路径：** /proc/sys/net/sctp_net/rto_initial
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rto_initial（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:133
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/rto_max

- **路径：** /proc/sys/net/sctp_net/rto_max
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rto_max（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:106
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/rto_min

- **路径：** /proc/sys/net/sctp_net/rto_min
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rto_min（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:97
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/rwnd_update_shift

- **路径：** /proc/sys/net/sctp_net/rwnd_update_shift
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rwnd_update_shift（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:341
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/sack_timeout

- **路径：** /proc/sys/net/sctp_net/sack_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 sack_timeout（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:192
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/sctp_mem

- **路径：** /proc/sys/net/sctp_net/sctp_mem
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 sctp_mem（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:63
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/sctp_rmem

- **路径：** /proc/sys/net/sctp_net/sctp_rmem
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 sctp_rmem（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:70
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/sctp_wmem

- **路径：** /proc/sys/net/sctp_net/sctp_wmem
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 sctp_wmem（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:77
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/sndbuf_policy

- **路径：** /proc/sys/net/sctp_net/sndbuf_policy
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 sndbuf_policy（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:237
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/udp_port

- **路径：** /proc/sys/net/sctp_net/udp_port
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 udp_port（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:314
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/sctp_net/valid_cookie_life

- **路径：** /proc/sys/net/sctp_net/valid_cookie_life
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 valid_cookie_life（定义于 net/sctp/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sctp/sysctl.c:183
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/smc/autocorking_size

- **路径：** /proc/sys/net/smc/autocorking_size
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 autocorking_size（定义于 net/smc/smc_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/smc/smc_sysctl.c:35
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/smc/limit_smc_hs

- **路径：** /proc/sys/net/smc/limit_smc_hs
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 limit_smc_hs（定义于 net/smc/smc_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/smc/smc_sysctl.c:94
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/smc/rmem

- **路径：** /proc/sys/net/smc/rmem
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rmem（定义于 net/smc/smc_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/smc/smc_sysctl.c:67
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/smc/smcr_buf_type

- **路径：** /proc/sys/net/smc/smcr_buf_type
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 smcr_buf_type（定义于 net/smc/smc_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/smc/smc_sysctl.c:42
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/smc/smcr_max_conns_per_lgr

- **路径：** /proc/sys/net/smc/smcr_max_conns_per_lgr
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 smcr_max_conns_per_lgr（定义于 net/smc/smc_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/smc/smc_sysctl.c:85
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/smc/smcr_max_links_per_lgr

- **路径：** /proc/sys/net/smc/smcr_max_links_per_lgr
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 smcr_max_links_per_lgr（定义于 net/smc/smc_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/smc/smc_sysctl.c:76
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/smc/smcr_testlink_time

- **路径：** /proc/sys/net/smc/smcr_testlink_time
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 smcr_testlink_time（定义于 net/smc/smc_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/smc/smc_sysctl.c:51
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/smc/wmem

- **路径：** /proc/sys/net/smc/wmem
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 wmem（定义于 net/smc/smc_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/smc/smc_sysctl.c:58
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/tipc/bc_retruni

- **路径：** /proc/sys/net/tipc/bc_retruni
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 bc_retruni（定义于 net/tipc/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/tipc/sysctl.c:88
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/tipc/key_exchange_enabled

- **路径：** /proc/sys/net/tipc/key_exchange_enabled
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 key_exchange_enabled（定义于 net/tipc/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/tipc/sysctl.c:78
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/tipc/max_tfms

- **路径：** /proc/sys/net/tipc/max_tfms
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_tfms（定义于 net/tipc/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/tipc/sysctl.c:70
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/tipc/named_timeout

- **路径：** /proc/sys/net/tipc/named_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 named_timeout（定义于 net/tipc/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/tipc/sysctl.c:54
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/tipc/sk_filter

- **路径：** /proc/sys/net/tipc/sk_filter
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 sk_filter（定义于 net/tipc/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/tipc/sysctl.c:62
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/tipc/tipc_rmem

- **路径：** /proc/sys/net/tipc/tipc_rmem
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tipc_rmem（定义于 net/tipc/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/tipc/sysctl.c:46
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/unix/max_dgram_qlen

- **路径：** /proc/sys/net/unix/max_dgram_qlen
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_dgram_qlen（定义于 net/unix/sysctl_net_unix.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/unix/sysctl_net_unix.c:18
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/vs_vars/am_droprate

- **路径：** /proc/sys/net/vs_vars/am_droprate
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 am_droprate（定义于 net/netfilter/ipvs/ip_vs_ctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/ipvs/ip_vs_ctl.c:2087
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/vs_vars/amemthresh

- **路径：** /proc/sys/net/vs_vars/amemthresh
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 amemthresh（定义于 net/netfilter/ipvs/ip_vs_ctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/ipvs/ip_vs_ctl.c:2081
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/vs_vars/backup_only

- **路径：** /proc/sys/net/vs_vars/backup_only
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 backup_only（定义于 net/netfilter/ipvs/ip_vs_ctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/ipvs/ip_vs_ctl.c:2220
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/vs_vars/cache_bypass

- **路径：** /proc/sys/net/vs_vars/cache_bypass
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 cache_bypass（定义于 net/netfilter/ipvs/ip_vs_ctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/ipvs/ip_vs_ctl.c:2157
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/vs_vars/conn_reuse_mode

- **路径：** /proc/sys/net/vs_vars/conn_reuse_mode
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 conn_reuse_mode（定义于 net/netfilter/ipvs/ip_vs_ctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/ipvs/ip_vs_ctl.c:2226
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/vs_vars/conntrack

- **路径：** /proc/sys/net/vs_vars/conntrack
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 conntrack（定义于 net/netfilter/ipvs/ip_vs_ctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/ipvs/ip_vs_ctl.c:2106
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/vs_vars/debug_level

- **路径：** /proc/sys/net/vs_vars/debug_level
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 debug_level（定义于 net/netfilter/ipvs/ip_vs_ctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/ipvs/ip_vs_ctl.c:2263
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/vs_vars/drop_entry

- **路径：** /proc/sys/net/vs_vars/drop_entry
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 drop_entry（定义于 net/netfilter/ipvs/ip_vs_ctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/ipvs/ip_vs_ctl.c:2093
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/vs_vars/drop_packet

- **路径：** /proc/sys/net/vs_vars/drop_packet
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 drop_packet（定义于 net/netfilter/ipvs/ip_vs_ctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/ipvs/ip_vs_ctl.c:2099
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/vs_vars/est_cpulist

- **路径：** /proc/sys/net/vs_vars/est_cpulist
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 est_cpulist（定义于 net/netfilter/ipvs/ip_vs_ctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/ipvs/ip_vs_ctl.c:2250
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/vs_vars/est_nice

- **路径：** /proc/sys/net/vs_vars/est_nice
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 est_nice（定义于 net/netfilter/ipvs/ip_vs_ctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/ipvs/ip_vs_ctl.c:2256
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/vs_vars/expire_nodest_conn

- **路径：** /proc/sys/net/vs_vars/expire_nodest_conn
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 expire_nodest_conn（定义于 net/netfilter/ipvs/ip_vs_ctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/ipvs/ip_vs_ctl.c:2163
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/vs_vars/expire_quiescent_template

- **路径：** /proc/sys/net/vs_vars/expire_quiescent_template
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 expire_quiescent_template（定义于 net/netfilter/ipvs/ip_vs_ctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/ipvs/ip_vs_ctl.c:2181
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/vs_vars/ignore_tunneled

- **路径：** /proc/sys/net/vs_vars/ignore_tunneled
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 ignore_tunneled（定义于 net/netfilter/ipvs/ip_vs_ctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/ipvs/ip_vs_ctl.c:2238
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/vs_vars/lblc_expiration

- **路径：** /proc/sys/net/vs_vars/lblc_expiration
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 lblc_expiration（定义于 net/netfilter/ipvs/ip_vs_lblc.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/ipvs/ip_vs_lblc.c:120
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/vs_vars/lblcr_expiration

- **路径：** /proc/sys/net/vs_vars/lblcr_expiration
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 lblcr_expiration（定义于 net/netfilter/ipvs/ip_vs_lblcr.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/ipvs/ip_vs_lblcr.c:291
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/vs_vars/nat_icmp_send

- **路径：** /proc/sys/net/vs_vars/nat_icmp_send
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nat_icmp_send（定义于 net/netfilter/ipvs/ip_vs_ctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/ipvs/ip_vs_ctl.c:2208
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/vs_vars/pmtu_disc

- **路径：** /proc/sys/net/vs_vars/pmtu_disc
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 pmtu_disc（定义于 net/netfilter/ipvs/ip_vs_ctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/ipvs/ip_vs_ctl.c:2214
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/vs_vars/run_estimation

- **路径：** /proc/sys/net/vs_vars/run_estimation
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 run_estimation（定义于 net/netfilter/ipvs/ip_vs_ctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/ipvs/ip_vs_ctl.c:2244
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/vs_vars/schedule_icmp

- **路径：** /proc/sys/net/vs_vars/schedule_icmp
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 schedule_icmp（定义于 net/netfilter/ipvs/ip_vs_ctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/ipvs/ip_vs_ctl.c:2232
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/vs_vars/secure_tcp

- **路径：** /proc/sys/net/vs_vars/secure_tcp
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 secure_tcp（定义于 net/netfilter/ipvs/ip_vs_ctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/ipvs/ip_vs_ctl.c:2113
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/vs_vars/sloppy_sctp

- **路径：** /proc/sys/net/vs_vars/sloppy_sctp
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 sloppy_sctp（定义于 net/netfilter/ipvs/ip_vs_ctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/ipvs/ip_vs_ctl.c:2175
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/vs_vars/sloppy_tcp

- **路径：** /proc/sys/net/vs_vars/sloppy_tcp
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 sloppy_tcp（定义于 net/netfilter/ipvs/ip_vs_ctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/ipvs/ip_vs_ctl.c:2169
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/vs_vars/snat_reroute

- **路径：** /proc/sys/net/vs_vars/snat_reroute
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 snat_reroute（定义于 net/netfilter/ipvs/ip_vs_ctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/ipvs/ip_vs_ctl.c:2119
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/vs_vars/sync_persist_mode

- **路径：** /proc/sys/net/vs_vars/sync_persist_mode
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 sync_persist_mode（定义于 net/netfilter/ipvs/ip_vs_ctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/ipvs/ip_vs_ctl.c:2139
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/vs_vars/sync_ports

- **路径：** /proc/sys/net/vs_vars/sync_ports
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 sync_ports（定义于 net/netfilter/ipvs/ip_vs_ctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/ipvs/ip_vs_ctl.c:2133
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/vs_vars/sync_qlen_max

- **路径：** /proc/sys/net/vs_vars/sync_qlen_max
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 sync_qlen_max（定义于 net/netfilter/ipvs/ip_vs_ctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/ipvs/ip_vs_ctl.c:2145
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/vs_vars/sync_refresh_period

- **路径：** /proc/sys/net/vs_vars/sync_refresh_period
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 sync_refresh_period（定义于 net/netfilter/ipvs/ip_vs_ctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/ipvs/ip_vs_ctl.c:2194
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/vs_vars/sync_retries

- **路径：** /proc/sys/net/vs_vars/sync_retries
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 sync_retries（定义于 net/netfilter/ipvs/ip_vs_ctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/ipvs/ip_vs_ctl.c:2200
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/vs_vars/sync_sock_size

- **路径：** /proc/sys/net/vs_vars/sync_sock_size
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 sync_sock_size（定义于 net/netfilter/ipvs/ip_vs_ctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/ipvs/ip_vs_ctl.c:2151
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/vs_vars/sync_threshold

- **路径：** /proc/sys/net/vs_vars/sync_threshold
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 sync_threshold（定义于 net/netfilter/ipvs/ip_vs_ctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/ipvs/ip_vs_ctl.c:2187
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/vs_vars/sync_version

- **路径：** /proc/sys/net/vs_vars/sync_version
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 sync_version（定义于 net/netfilter/ipvs/ip_vs_ctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/netfilter/ipvs/ip_vs_ctl.c:2125
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/x25/acknowledgement_hold_back_timeout

- **路径：** /proc/sys/net/x25/acknowledgement_hold_back_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 acknowledgement_hold_back_timeout（定义于 net/x25/sysctl_net_x25.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/x25/sysctl_net_x25.c:59
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/x25/call_request_timeout

- **路径：** /proc/sys/net/x25/call_request_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 call_request_timeout（定义于 net/x25/sysctl_net_x25.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/x25/sysctl_net_x25.c:32
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/x25/clear_request_timeout

- **路径：** /proc/sys/net/x25/clear_request_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 clear_request_timeout（定义于 net/x25/sysctl_net_x25.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/x25/sysctl_net_x25.c:50
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/x25/reset_request_timeout

- **路径：** /proc/sys/net/x25/reset_request_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 reset_request_timeout（定义于 net/x25/sysctl_net_x25.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/x25/sysctl_net_x25.c:41
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/x25/restart_request_timeout

- **路径：** /proc/sys/net/x25/restart_request_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 restart_request_timeout（定义于 net/x25/sysctl_net_x25.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/x25/sysctl_net_x25.c:23
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/x25/x25_forward

- **路径：** /proc/sys/net/x25/x25_forward
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 x25_forward（定义于 net/x25/sysctl_net_x25.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/x25/sysctl_net_x25.c:68
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/xfrm/xfrm_acq_expires

- **路径：** /proc/sys/net/xfrm/xfrm_acq_expires
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 xfrm_acq_expires（定义于 net/xfrm/xfrm_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/xfrm/xfrm_sysctl.c:36
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/xfrm/xfrm_aevent_etime

- **路径：** /proc/sys/net/xfrm/xfrm_aevent_etime
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 xfrm_aevent_etime（定义于 net/xfrm/xfrm_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/xfrm/xfrm_sysctl.c:18
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/xfrm/xfrm_aevent_rseqth

- **路径：** /proc/sys/net/xfrm/xfrm_aevent_rseqth
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 xfrm_aevent_rseqth（定义于 net/xfrm/xfrm_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/xfrm/xfrm_sysctl.c:24
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/xfrm/xfrm_larval_drop

- **路径：** /proc/sys/net/xfrm/xfrm_larval_drop
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 xfrm_larval_drop（定义于 net/xfrm/xfrm_sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/xfrm/xfrm_sysctl.c:30
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/xfrm4_policy/xfrm4_gc_thresh

- **路径：** /proc/sys/net/xfrm4_policy/xfrm4_gc_thresh
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 xfrm4_gc_thresh（定义于 net/ipv4/xfrm4_policy.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv4/xfrm4_policy.c:146
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/net/xfrm6_policy/xfrm6_gc_thresh

- **路径：** /proc/sys/net/xfrm6_policy/xfrm6_gc_thresh
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 xfrm6_gc_thresh（定义于 net/ipv6/xfrm6_policy.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/ipv6/xfrm6_policy.c:191
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/pid/cad_pid

- **路径：** /proc/sys/pid/cad_pid
- **类型：** sysctl（0600）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 cad_pid（定义于 kernel/pid.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/pid.c:753
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/pid/pid_max

- **路径：** /proc/sys/pid/pid_max
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 pid_max（定义于 kernel/pid.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** kernel/pid.c:743
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/sunrpc/max_resvport

- **路径：** /proc/sys/sunrpc/max_resvport
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_resvport（定义于 net/sunrpc/xprtsock.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sunrpc/xprtsock.c:148
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/sunrpc/min_resvport

- **路径：** /proc/sys/sunrpc/min_resvport
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 min_resvport（定义于 net/sunrpc/xprtsock.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sunrpc/xprtsock.c:139
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/sunrpc/nfs_debug

- **路径：** /proc/sys/sunrpc/nfs_debug
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nfs_debug（定义于 net/sunrpc/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sunrpc/sysctl.c:137
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/sunrpc/nfsd_debug

- **路径：** /proc/sys/sunrpc/nfsd_debug
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nfsd_debug（定义于 net/sunrpc/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sunrpc/sysctl.c:144
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/sunrpc/nlm_debug

- **路径：** /proc/sys/sunrpc/nlm_debug
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nlm_debug（定义于 net/sunrpc/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sunrpc/sysctl.c:151
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/sunrpc/rdma_inline_write_padding

- **路径：** /proc/sys/sunrpc/rdma_inline_write_padding
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rdma_inline_write_padding（定义于 net/sunrpc/xprtrdma/transport.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sunrpc/xprtrdma/transport.c:116
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/sunrpc/rdma_max_inline_read

- **路径：** /proc/sys/sunrpc/rdma_max_inline_read
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rdma_max_inline_read（定义于 net/sunrpc/xprtrdma/transport.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sunrpc/xprtrdma/transport.c:98
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/sunrpc/rdma_max_inline_write

- **路径：** /proc/sys/sunrpc/rdma_max_inline_write
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rdma_max_inline_write（定义于 net/sunrpc/xprtrdma/transport.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sunrpc/xprtrdma/transport.c:107
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/sunrpc/rdma_memreg_strategy

- **路径：** /proc/sys/sunrpc/rdma_memreg_strategy
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rdma_memreg_strategy（定义于 net/sunrpc/xprtrdma/transport.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sunrpc/xprtrdma/transport.c:125
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/sunrpc/rdma_pad_optimize

- **路径：** /proc/sys/sunrpc/rdma_pad_optimize
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rdma_pad_optimize（定义于 net/sunrpc/xprtrdma/transport.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sunrpc/xprtrdma/transport.c:134
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/sunrpc/rdma_slot_table_entries

- **路径：** /proc/sys/sunrpc/rdma_slot_table_entries
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rdma_slot_table_entries（定义于 net/sunrpc/xprtrdma/transport.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sunrpc/xprtrdma/transport.c:89
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/sunrpc/rpc_debug

- **路径：** /proc/sys/sunrpc/rpc_debug
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rpc_debug（定义于 net/sunrpc/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sunrpc/sysctl.c:130
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/sunrpc/svc_rdma/max_outbound_read_requests

- **路径：** /proc/sys/sunrpc/svc_rdma/max_outbound_read_requests
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_outbound_read_requests（定义于 net/sunrpc/xprtrdma/svc_rdma.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sunrpc/xprtrdma/svc_rdma.c:130
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/sunrpc/svc_rdma/max_req_size

- **路径：** /proc/sys/sunrpc/svc_rdma/max_req_size
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_req_size（定义于 net/sunrpc/xprtrdma/svc_rdma.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sunrpc/xprtrdma/svc_rdma.c:121
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/sunrpc/svc_rdma/max_requests

- **路径：** /proc/sys/sunrpc/svc_rdma/max_requests
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_requests（定义于 net/sunrpc/xprtrdma/svc_rdma.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sunrpc/xprtrdma/svc_rdma.c:112
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/sunrpc/svc_rdma/rdma_stat_read

- **路径：** /proc/sys/sunrpc/svc_rdma/rdma_stat_read
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rdma_stat_read（定义于 net/sunrpc/xprtrdma/svc_rdma.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sunrpc/xprtrdma/svc_rdma.c:140
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/sunrpc/svc_rdma/rdma_stat_recv

- **路径：** /proc/sys/sunrpc/svc_rdma/rdma_stat_recv
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rdma_stat_recv（定义于 net/sunrpc/xprtrdma/svc_rdma.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sunrpc/xprtrdma/svc_rdma.c:147
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/sunrpc/svc_rdma/rdma_stat_rq_poll

- **路径：** /proc/sys/sunrpc/svc_rdma/rdma_stat_rq_poll
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rdma_stat_rq_poll（定义于 net/sunrpc/xprtrdma/svc_rdma.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sunrpc/xprtrdma/svc_rdma.c:177
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/sunrpc/svc_rdma/rdma_stat_rq_prod

- **路径：** /proc/sys/sunrpc/svc_rdma/rdma_stat_rq_prod
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rdma_stat_rq_prod（定义于 net/sunrpc/xprtrdma/svc_rdma.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sunrpc/xprtrdma/svc_rdma.c:186
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/sunrpc/svc_rdma/rdma_stat_rq_starve

- **路径：** /proc/sys/sunrpc/svc_rdma/rdma_stat_rq_starve
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rdma_stat_rq_starve（定义于 net/sunrpc/xprtrdma/svc_rdma.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sunrpc/xprtrdma/svc_rdma.c:168
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/sunrpc/svc_rdma/rdma_stat_sq_poll

- **路径：** /proc/sys/sunrpc/svc_rdma/rdma_stat_sq_poll
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rdma_stat_sq_poll（定义于 net/sunrpc/xprtrdma/svc_rdma.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sunrpc/xprtrdma/svc_rdma.c:195
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/sunrpc/svc_rdma/rdma_stat_sq_prod

- **路径：** /proc/sys/sunrpc/svc_rdma/rdma_stat_sq_prod
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rdma_stat_sq_prod（定义于 net/sunrpc/xprtrdma/svc_rdma.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sunrpc/xprtrdma/svc_rdma.c:204
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/sunrpc/svc_rdma/rdma_stat_sq_starve

- **路径：** /proc/sys/sunrpc/svc_rdma/rdma_stat_sq_starve
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rdma_stat_sq_starve（定义于 net/sunrpc/xprtrdma/svc_rdma.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sunrpc/xprtrdma/svc_rdma.c:161
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/sunrpc/svc_rdma/rdma_stat_write

- **路径：** /proc/sys/sunrpc/svc_rdma/rdma_stat_write
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 rdma_stat_write（定义于 net/sunrpc/xprtrdma/svc_rdma.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sunrpc/xprtrdma/svc_rdma.c:154
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/sunrpc/tcp_fin_timeout

- **路径：** /proc/sys/sunrpc/tcp_fin_timeout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_fin_timeout（定义于 net/sunrpc/xprtsock.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sunrpc/xprtsock.c:157
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/sunrpc/tcp_max_slot_table_entries

- **路径：** /proc/sys/sunrpc/tcp_max_slot_table_entries
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_max_slot_table_entries（定义于 net/sunrpc/xprtsock.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sunrpc/xprtsock.c:130
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/sunrpc/tcp_slot_table_entries

- **路径：** /proc/sys/sunrpc/tcp_slot_table_entries
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 tcp_slot_table_entries（定义于 net/sunrpc/xprtsock.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sunrpc/xprtsock.c:121
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/sunrpc/transports

- **路径：** /proc/sys/sunrpc/transports
- **类型：** sysctl（0444）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 transports（定义于 net/sunrpc/sysctl.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sunrpc/sysctl.c:158
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/sunrpc/udp_slot_table_entries

- **路径：** /proc/sys/sunrpc/udp_slot_table_entries
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 udp_slot_table_entries（定义于 net/sunrpc/xprtsock.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** net/sunrpc/xprtsock.c:112
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/admin_reserve_kbytes

- **路径：** /proc/sys/vm/admin_reserve_kbytes
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 admin_reserve_kbytes（定义于 mm/util.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/util.c:856
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/compact_memory

- **路径：** /proc/sys/vm/compact_memory
- **类型：** sysctl（0200）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 compact_memory（定义于 mm/compaction.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/compaction.c:3298
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/compact_unevictable_allowed

- **路径：** /proc/sys/vm/compact_unevictable_allowed
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 compact_unevictable_allowed（定义于 mm/compaction.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/compaction.c:3323
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/compaction_proactiveness

- **路径：** /proc/sys/vm/compaction_proactiveness
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 compaction_proactiveness（定义于 mm/compaction.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/compaction.c:3305
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/defrag_mode

- **路径：** /proc/sys/vm/defrag_mode
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 defrag_mode（定义于 mm/page_alloc.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/page_alloc.c:6774
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/dirty_background_bytes

- **路径：** /proc/sys/vm/dirty_background_bytes
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 dirty_background_bytes（定义于 mm/page-writeback.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/page-writeback.c:2283
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/dirty_background_ratio

- **路径：** /proc/sys/vm/dirty_background_ratio
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 dirty_background_ratio（定义于 mm/page-writeback.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/page-writeback.c:2274
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/dirty_bytes

- **路径：** /proc/sys/vm/dirty_bytes
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 dirty_bytes（定义于 mm/page-writeback.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/page-writeback.c:2300
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/dirty_expire_centisecs

- **路径：** /proc/sys/vm/dirty_expire_centisecs
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 dirty_expire_centisecs（定义于 mm/page-writeback.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/page-writeback.c:2315
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/dirty_ratio

- **路径：** /proc/sys/vm/dirty_ratio
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 dirty_ratio（定义于 mm/page-writeback.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/page-writeback.c:2291
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/dirty_writeback_centisecs

- **路径：** /proc/sys/vm/dirty_writeback_centisecs
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 dirty_writeback_centisecs（定义于 mm/page-writeback.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/page-writeback.c:2308
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/dirtytime_expire_seconds

- **路径：** /proc/sys/vm/dirtytime_expire_seconds
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 dirtytime_expire_seconds（定义于 fs/fs-writeback.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/fs-writeback.c:2537
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/drop_caches

- **路径：** /proc/sys/vm/drop_caches
- **类型：** sysctl（0200）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 drop_caches（定义于 fs/drop_caches.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/drop_caches.c:83
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/enable_soft_offline

- **路径：** /proc/sys/vm/enable_soft_offline
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 enable_soft_offline（定义于 mm/memory-failure.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/memory-failure.c:150
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/extfrag_threshold

- **路径：** /proc/sys/vm/extfrag_threshold
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 extfrag_threshold（定义于 mm/compaction.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/compaction.c:3314
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/highmem_is_dirtyable

- **路径：** /proc/sys/vm/highmem_is_dirtyable
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 highmem_is_dirtyable（定义于 mm/page-writeback.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/page-writeback.c:2324
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/hugetlb_optimize_vmemmap

- **路径：** /proc/sys/vm/hugetlb_optimize_vmemmap
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 hugetlb_optimize_vmemmap（定义于 mm/hugetlb_vmemmap.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/hugetlb_vmemmap.c:891
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/hugetlb_shm_group

- **路径：** /proc/sys/vm/hugetlb_shm_group
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 hugetlb_shm_group（定义于 mm/hugetlb.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/hugetlb.c:5215
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/laptop_mode

- **路径：** /proc/sys/vm/laptop_mode
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 laptop_mode（定义于 mm/page-writeback.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/page-writeback.c:2334
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/legacy_va_layout

- **路径：** /proc/sys/vm/legacy_va_layout
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 legacy_va_layout（定义于 mm/mmap.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/mmap.c:1519
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/lowmem_reserve_ratio

- **路径：** /proc/sys/vm/lowmem_reserve_ratio
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 lowmem_reserve_ratio（定义于 mm/page_alloc.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/page_alloc.c:6791
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/max_map_count

- **路径：** /proc/sys/vm/max_map_count
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 max_map_count（定义于 mm/mmap.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/mmap.c:1509
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/memory_failure_early_kill

- **路径：** /proc/sys/vm/memory_failure_early_kill
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 memory_failure_early_kill（定义于 mm/memory-failure.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/memory-failure.c:132
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/memory_failure_recovery

- **路径：** /proc/sys/vm/memory_failure_recovery
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 memory_failure_recovery（定义于 mm/memory-failure.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/memory-failure.c:141
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/min_free_kbytes

- **路径：** /proc/sys/vm/min_free_kbytes
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 min_free_kbytes（定义于 mm/page_alloc.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/page_alloc.c:6749
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/min_slab_ratio

- **路径：** /proc/sys/vm/min_slab_ratio
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 min_slab_ratio（定义于 mm/page_alloc.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/page_alloc.c:6815
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/min_unmapped_ratio

- **路径：** /proc/sys/vm/min_unmapped_ratio
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 min_unmapped_ratio（定义于 mm/page_alloc.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/page_alloc.c:6806
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/mmap_rnd_bits

- **路径：** /proc/sys/vm/mmap_rnd_bits
- **类型：** sysctl（0600）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 mmap_rnd_bits（定义于 mm/mmap.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/mmap.c:1529
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/mmap_rnd_compat_bits

- **路径：** /proc/sys/vm/mmap_rnd_compat_bits
- **类型：** sysctl（0600）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 mmap_rnd_compat_bits（定义于 mm/mmap.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/mmap.c:1540
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/nr_hugepages

- **路径：** /proc/sys/vm/nr_hugepages
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nr_hugepages（定义于 mm/hugetlb.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/hugetlb.c:5199
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/nr_hugepages_mempolicy

- **路径：** /proc/sys/vm/nr_hugepages_mempolicy
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nr_hugepages_mempolicy（定义于 mm/hugetlb.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/hugetlb.c:5207
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/nr_overcommit_hugepages

- **路径：** /proc/sys/vm/nr_overcommit_hugepages
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nr_overcommit_hugepages（定义于 mm/hugetlb.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/hugetlb.c:5222
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/nr_trim_pages

- **路径：** /proc/sys/vm/nr_trim_pages
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 nr_trim_pages（定义于 mm/nommu.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/nommu.c:409
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/numa_stat

- **路径：** /proc/sys/vm/numa_stat
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 numa_stat（定义于 mm/vmstat.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/vmstat.c:2252
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/numa_zonelist_order

- **路径：** /proc/sys/vm/numa_zonelist_order
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 numa_zonelist_order（定义于 mm/page_alloc.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/page_alloc.c:6799
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/oom_dump_tasks

- **路径：** /proc/sys/vm/oom_dump_tasks
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 oom_dump_tasks（定义于 mm/oom_kill.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/oom_kill.c:736
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/oom_kill_allocating_task

- **路径：** /proc/sys/vm/oom_kill_allocating_task
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 oom_kill_allocating_task（定义于 mm/oom_kill.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/oom_kill.c:729
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/overcommit_kbytes

- **路径：** /proc/sys/vm/overcommit_kbytes
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 overcommit_kbytes（定义于 mm/util.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/util.c:842
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/overcommit_memory

- **路径：** /proc/sys/vm/overcommit_memory
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 overcommit_memory（定义于 mm/util.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/util.c:826
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/overcommit_ratio

- **路径：** /proc/sys/vm/overcommit_ratio
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 overcommit_ratio（定义于 mm/util.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/util.c:835
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/page_lock_unfairness

- **路径：** /proc/sys/vm/page_lock_unfairness
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 page_lock_unfairness（定义于 mm/filemap.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/filemap.c:1091
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/panic_on_oom

- **路径：** /proc/sys/vm/panic_on_oom
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 panic_on_oom（定义于 mm/oom_kill.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/oom_kill.c:720
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/percpu_pagelist_high_fraction

- **路径：** /proc/sys/vm/percpu_pagelist_high_fraction
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 percpu_pagelist_high_fraction（定义于 mm/page_alloc.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/page_alloc.c:6783
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/stat_interval

- **路径：** /proc/sys/vm/stat_interval
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 stat_interval（定义于 mm/vmstat.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/vmstat.c:2236
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/stat_refresh

- **路径：** /proc/sys/vm/stat_refresh
- **类型：** sysctl（0600）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 stat_refresh（定义于 mm/vmstat.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/vmstat.c:2243
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/swappiness

- **路径：** /proc/sys/vm/swappiness
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 swappiness（定义于 mm/vmscan.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/vmscan.c:7607
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/unprivileged_userfaultfd

- **路径：** /proc/sys/vm/unprivileged_userfaultfd
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 unprivileged_userfaultfd（定义于 fs/userfaultfd.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/userfaultfd.c:41
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/user_reserve_kbytes

- **路径：** /proc/sys/vm/user_reserve_kbytes
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 user_reserve_kbytes（定义于 mm/util.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/util.c:849
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/vfs_cache_pressure

- **路径：** /proc/sys/vm/vfs_cache_pressure
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 vfs_cache_pressure（定义于 fs/dcache.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/dcache.c:226
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/vfs_cache_pressure_denom

- **路径：** /proc/sys/vm/vfs_cache_pressure_denom
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 vfs_cache_pressure_denom（定义于 fs/dcache.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** fs/dcache.c:234
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/watermark_boost_factor

- **路径：** /proc/sys/vm/watermark_boost_factor
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 watermark_boost_factor（定义于 mm/page_alloc.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/page_alloc.c:6757
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/watermark_scale_factor

- **路径：** /proc/sys/vm/watermark_scale_factor
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 watermark_scale_factor（定义于 mm/page_alloc.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/page_alloc.c:6765
- **相关内核符号：** .data 指向的内核变量

### /proc/sys/vm/zone_reclaim_mode

- **路径：** /proc/sys/vm/zone_reclaim_mode
- **类型：** sysctl（0644）
- **范围：** 按 ctl_table 定义（min/max/maxlen）
- **默认值：** 见 ctl_table .extra1/.extra2
- **含义：** sysctl 控制项 zone_reclaim_mode（定义于 mm/vmscan.c）
- **AI 控制用途：** AI 可读/写该 sysctl 控制系统行为（对应内核全局变量）
- **相关源码：** mm/vmscan.c:7617
- **相关内核符号：** .data 指向的内核变量

### /proc/LinuxExtensionsEnabled

- **路径：** /proc/LinuxExtensionsEnabled
- **类型：** proc 文件（0644）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/LinuxExtensionsEnabled 节点（定义于 fs/smb/client/cifs_debug.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** fs/smb/client/cifs_debug.c:964
- **相关内核符号：** proc_ops (LinuxExtensionsEnabled)

### /proc/LookupCacheEnabled

- **路径：** /proc/LookupCacheEnabled
- **类型：** proc 文件（0644）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/LookupCacheEnabled 节点（定义于 fs/smb/client/cifs_debug.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** fs/smb/client/cifs_debug.c:968
- **相关内核符号：** proc_ops (LookupCacheEnabled)

### /proc/SecurityFlags

- **路径：** /proc/SecurityFlags
- **类型：** proc 文件（0644）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/SecurityFlags 节点（定义于 fs/smb/client/cifs_debug.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** fs/smb/client/cifs_debug.c:966
- **相关内核符号：** proc_ops (SecurityFlags)

### /proc/Stats

- **路径：** /proc/Stats
- **类型：** proc 文件（0644）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/Stats 节点（定义于 fs/smb/client/cifs_debug.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** fs/smb/client/cifs_debug.c:961
- **相关内核符号：** proc_ops (Stats)

### /proc/adv

- **路径：** /proc/adv
- **类型：** proc 文件（0444）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/adv 节点（定义于 samples/ai/ai_io_scheduler_sample.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** samples/ai/ai_io_scheduler_sample.c:143
- **相关内核符号：** proc_ops (adv)

### /proc/ai/chains

- **路径：** /proc/ai/chains
- **类型：** proc 文件（0400）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/ai/chains 节点（定义于 AIKernel/core/ai_procfs.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** AIKernel/core/ai_procfs.c:505
- **相关内核符号：** proc_ops (ai/chains)

### /proc/ai/control

- **路径：** /proc/ai/control
- **类型：** proc 文件（0444）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/ai/control 节点（定义于 AIKernel/core/ai_procfs.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** AIKernel/core/ai_procfs.c:506
- **相关内核符号：** proc_ops (ai/control)

### /proc/ai/decisions

- **路径：** /proc/ai/decisions
- **类型：** proc 文件（0400）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/ai/decisions 节点（定义于 AIKernel/core/ai_procfs.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** AIKernel/core/ai_procfs.c:504
- **相关内核符号：** proc_ops (ai/decisions)

### /proc/ai/hitrate

- **路径：** /proc/ai/hitrate
- **类型：** proc 文件（0444）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/ai/hitrate 节点（定义于 AIKernel/core/ai_procfs.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** AIKernel/core/ai_procfs.c:508
- **相关内核符号：** proc_ops (ai/hitrate)

### /proc/ai/latency

- **路径：** /proc/ai/latency
- **类型：** proc 文件（0444）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/ai/latency 节点（定义于 AIKernel/core/ai_procfs.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** AIKernel/core/ai_procfs.c:507
- **相关内核符号：** proc_ops (ai/latency)

### /proc/ai/sched/classify

- **路径：** /proc/ai/sched/classify
- **类型：** proc 文件（0644）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/ai/sched/classify 节点（定义于 AIKernel/sched/ai_sched_procfs.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** AIKernel/sched/ai_sched_procfs.c:175
- **相关内核符号：** proc_ops (ai/sched/classify)

### /proc/ai/sched/stats

- **路径：** /proc/ai/sched/stats
- **类型：** proc 文件（0444）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/ai/sched/stats 节点（定义于 AIKernel/sched/ai_sched_procfs.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** AIKernel/sched/ai_sched_procfs.c:174
- **相关内核符号：** proc_ops (ai/sched/stats)

### /proc/ai/status

- **路径：** /proc/ai/status
- **类型：** proc 文件（0444）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/ai/status 节点（定义于 AIKernel/core/ai_procfs.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** AIKernel/core/ai_procfs.c:503
- **相关内核符号：** proc_ops (ai/status)

### /proc/ai/telemetry

- **路径：** /proc/ai/telemetry
- **类型：** proc 文件（0644）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/ai/telemetry 节点（定义于 AIKernel/core/ai_procfs.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** AIKernel/core/ai_procfs.c:509
- **相关内核符号：** proc_ops (ai/telemetry)

### /proc/ai/vfs/rates

- **路径：** /proc/ai/vfs/rates
- **类型：** proc 文件（0444）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/ai/vfs/rates 节点（定义于 AIKernel/vfs/ai_vfs_procfs.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** AIKernel/vfs/ai_vfs_procfs.c:165
- **相关内核符号：** proc_ops (ai/vfs/rates)

### /proc/ai/vfs/stats

- **路径：** /proc/ai/vfs/stats
- **类型：** proc 文件（0444）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/ai/vfs/stats 节点（定义于 AIKernel/vfs/ai_vfs_procfs.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** AIKernel/vfs/ai_vfs_procfs.c:164
- **相关内核符号：** proc_ops (ai/vfs/stats)

### /proc/aikernel

- **路径：** /proc/aikernel
- **类型：** proc 文件（0）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/aikernel 节点（定义于 agent/ai/core/ai_core.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** agent/ai/core/ai_core.c:48
- **相关内核符号：** proc_ops (aikernel)

### /proc/atags

- **路径：** /proc/atags
- **类型：** proc 文件（0400）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/atags 节点（定义于 arch/arm/kernel/atags_proc.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** arch/arm/kernel/atags_proc.c:64
- **相关内核符号：** proc_ops (atags)

### /proc/bootinfo

- **路径：** /proc/bootinfo
- **类型：** proc 文件（0400）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/bootinfo 节点（定义于 arch/m68k/kernel/bootinfo_proc.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** arch/m68k/kernel/bootinfo_proc.c:70
- **相关内核符号：** proc_ops (bootinfo)

### /proc/cifsFYI

- **路径：** /proc/cifsFYI
- **类型：** proc 文件（0644）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/cifsFYI 节点（定义于 fs/smb/client/cifs_debug.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** fs/smb/client/cifs_debug.c:962
- **相关内核符号：** proc_ops (cifsFYI)

### /proc/control

- **路径：** /proc/control
- **类型：** proc 文件（0644）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/control 节点（定义于 lib/dynamic_debug.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** lib/dynamic_debug.c:1402
- **相关内核符号：** proc_ops (control)

### /proc/cpuinfo

- **路径：** /proc/cpuinfo
- **类型：** proc 文件（0）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/cpuinfo 节点（定义于 fs/proc/cpuinfo.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** fs/proc/cpuinfo.c:25
- **相关内核符号：** proc_ops (cpuinfo)

### /proc/debug_level

- **路径：** /proc/debug_level
- **类型：** proc 文件（0644）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/debug_level 节点（定义于 drivers/net/wireless/intel/ipw2x00/libipw_module.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** drivers/net/wireless/intel/ipw2x00/libipw_module.c:265
- **相关内核符号：** proc_ops (debug_level)

### /proc/debug_options

- **路径：** /proc/debug_options
- **类型：** proc 文件（0644）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/debug_options 节点（定义于 drivers/misc/sgi-gru/gruprocfs.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** drivers/misc/sgi-gru/gruprocfs.c:293
- **相关内核符号：** proc_ops (debug_options)

### /proc/devices

- **路径：** /proc/devices
- **类型：** proc 文件（0）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/devices 节点（定义于 drivers/input/input.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** drivers/input/input.c:1239
- **相关内核符号：** proc_ops (devices)

### /proc/dfph

- **路径：** /proc/dfph
- **类型：** proc 文件（0）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/dfph 节点（定义于 drivers/video/fbdev/via/viafbdev.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** drivers/video/fbdev/via/viafbdev.c:1578
- **相关内核符号：** proc_ops (dfph)

### /proc/dfpl

- **路径：** /proc/dfpl
- **类型：** proc 文件（0）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/dfpl 节点（定义于 drivers/video/fbdev/via/viafbdev.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** drivers/video/fbdev/via/viafbdev.c:1579
- **相关内核符号：** proc_ops (dfpl)

### /proc/dfscache

- **路径：** /proc/dfscache
- **类型：** proc 文件（0644）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/dfscache 节点（定义于 fs/smb/client/cifs_debug.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** fs/smb/client/cifs_debug.c:974
- **相关内核符号：** proc_ops (dfscache)

### /proc/dvp0

- **路径：** /proc/dvp0
- **类型：** proc 文件（0）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/dvp0 节点（定义于 drivers/video/fbdev/via/viafbdev.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** drivers/video/fbdev/via/viafbdev.c:1576
- **相关内核符号：** proc_ops (dvp0)

### /proc/dvp1

- **路径：** /proc/dvp1
- **类型：** proc 文件（0）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/dvp1 节点（定义于 drivers/video/fbdev/via/viafbdev.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** drivers/video/fbdev/via/viafbdev.c:1577
- **相关内核符号：** proc_ops (dvp1)

### /proc/exitcode

- **路径：** /proc/exitcode
- **类型：** proc 文件（0600）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/exitcode 节点（定义于 arch/um/kernel/exitcode.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** arch/um/kernel/exitcode.c:70
- **相关内核符号：** proc_ops (exitcode)

### /proc/exports

- **路径：** /proc/exports
- **类型：** proc 文件（0）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/exports 节点（定义于 fs/nfsd/nfsctl.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** fs/nfsd/nfsctl.c:1398
- **相关内核符号：** proc_ops (exports)

### /proc/handlers

- **路径：** /proc/handlers
- **类型：** proc 文件（0）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/handlers 节点（定义于 drivers/input/input.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** drivers/input/input.c:1244
- **相关内核符号：** proc_ops (handlers)

### /proc/i8k

- **路径：** /proc/i8k
- **类型：** proc 文件（0）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/i8k 节点（定义于 drivers/hwmon/dell-smm-hwmon.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** drivers/hwmon/dell-smm-hwmon.c:740
- **相关内核符号：** proc_ops (i8k)

### /proc/kallsyms

- **路径：** /proc/kallsyms
- **类型：** proc 文件（0444）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/kallsyms 节点（定义于 kernel/kallsyms.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** kernel/kallsyms.c:932
- **相关内核符号：** proc_ops (kallsyms)

### /proc/label

- **路径：** /proc/label
- **类型：** proc 文件（0644）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/label 节点（定义于 fs/ntfs3/super.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** fs/ntfs3/super.c:571
- **相关内核符号：** proc_ops (label)

### /proc/latency_stats

- **路径：** /proc/latency_stats
- **类型：** proc 文件（0644）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/latency_stats 节点（定义于 kernel/latencytop.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** kernel/latencytop.c:293
- **相关内核符号：** proc_ops (latency_stats)

### /proc/led

- **路径：** /proc/led
- **类型：** proc 文件（0）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/led 节点（定义于 arch/sparc/kernel/led.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** arch/sparc/kernel/led.c:124
- **相关内核符号：** proc_ops (led)

### /proc/loglevel

- **路径：** /proc/loglevel
- **类型：** proc 文件（0）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/loglevel 节点（定义于 fs/jfs/jfs_debug.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** fs/jfs/jfs_debug.c:71
- **相关内核符号：** proc_ops (loglevel)

### /proc/mconsole

- **路径：** /proc/mconsole
- **类型：** proc 文件（0200）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/mconsole 节点（定义于 arch/um/drivers/mconsole_kern.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** arch/um/drivers/mconsole_kern.c:795
- **相关内核符号：** proc_ops (mconsole)

### /proc/mcs_statistics

- **路径：** /proc/mcs_statistics
- **类型：** proc 文件（0644）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/mcs_statistics 节点（定义于 drivers/misc/sgi-gru/gruprocfs.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** drivers/misc/sgi-gru/gruprocfs.c:291
- **相关内核符号：** proc_ops (mcs_statistics)

### /proc/modules

- **路径：** /proc/modules
- **类型：** proc 文件（0）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/modules 节点（定义于 kernel/module/procfs.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** kernel/module/procfs.c:149
- **相关内核符号：** proc_ops (modules)

### /proc/mount_params

- **路径：** /proc/mount_params
- **类型：** proc 文件（0444）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/mount_params 节点（定义于 fs/smb/client/cifs_debug.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** fs/smb/client/cifs_debug.c:971
- **相关内核符号：** proc_ops (mount_params)

### /proc/options

- **路径：** /proc/options
- **类型：** proc 文件（0600）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/options 节点（定义于 drivers/macintosh/via-pmu.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** drivers/macintosh/via-pmu.c:561
- **相关内核符号：** proc_ops (options)

### /proc/output_devices

- **路径：** /proc/output_devices
- **类型：** proc 文件（0）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/output_devices 节点（定义于 drivers/video/fbdev/via/viafbdev.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** drivers/video/fbdev/via/viafbdev.c:1590
- **相关内核符号：** proc_ops (output_devices)

### /proc/output_devices

- **路径：** /proc/output_devices
- **类型：** proc 文件（0）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/output_devices 节点（定义于 drivers/video/fbdev/via/viafbdev.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** drivers/video/fbdev/via/viafbdev.c:1594
- **相关内核符号：** proc_ops (output_devices)

### /proc/rdma_readwrite_threshold

- **路径：** /proc/rdma_readwrite_threshold
- **类型：** proc 文件（0644）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/rdma_readwrite_threshold 节点（定义于 fs/smb/client/cifs_debug.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** fs/smb/client/cifs_debug.c:978
- **相关内核符号：** proc_ops (rdma_readwrite_threshold)

### /proc/smbd_keep_alive_interval

- **路径：** /proc/smbd_keep_alive_interval
- **类型：** proc 文件（0644）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/smbd_keep_alive_interval 节点（定义于 fs/smb/client/cifs_debug.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** fs/smb/client/cifs_debug.c:982
- **相关内核符号：** proc_ops (smbd_keep_alive_interval)

### /proc/smbd_max_fragmented_recv_size

- **路径：** /proc/smbd_max_fragmented_recv_size
- **类型：** proc 文件（0644）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/smbd_max_fragmented_recv_size 节点（定义于 fs/smb/client/cifs_debug.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** fs/smb/client/cifs_debug.c:986
- **相关内核符号：** proc_ops (smbd_max_fragmented_recv_size)

### /proc/smbd_max_frmr_depth

- **路径：** /proc/smbd_max_frmr_depth
- **类型：** proc 文件（0644）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/smbd_max_frmr_depth 节点（定义于 fs/smb/client/cifs_debug.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** fs/smb/client/cifs_debug.c:980
- **相关内核符号：** proc_ops (smbd_max_frmr_depth)

### /proc/smbd_max_receive_size

- **路径：** /proc/smbd_max_receive_size
- **类型：** proc 文件（0644）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/smbd_max_receive_size 节点（定义于 fs/smb/client/cifs_debug.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** fs/smb/client/cifs_debug.c:984
- **相关内核符号：** proc_ops (smbd_max_receive_size)

### /proc/smbd_max_send_size

- **路径：** /proc/smbd_max_send_size
- **类型：** proc 文件（0644）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/smbd_max_send_size 节点（定义于 fs/smb/client/cifs_debug.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** fs/smb/client/cifs_debug.c:988
- **相关内核符号：** proc_ops (smbd_max_send_size)

### /proc/smbd_receive_credit_max

- **路径：** /proc/smbd_receive_credit_max
- **类型：** proc 文件（0644）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/smbd_receive_credit_max 节点（定义于 fs/smb/client/cifs_debug.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** fs/smb/client/cifs_debug.c:992
- **相关内核符号：** proc_ops (smbd_receive_credit_max)

### /proc/smbd_send_credit_target

- **路径：** /proc/smbd_send_credit_target
- **类型：** proc 文件（0644）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/smbd_send_credit_target 节点（定义于 fs/smb/client/cifs_debug.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** fs/smb/client/cifs_debug.c:990
- **相关内核符号：** proc_ops (smbd_send_credit_target)

### /proc/stat

- **路径：** /proc/stat
- **类型：** proc 文件（0）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/stat 节点（定义于 fs/proc/stat.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** fs/proc/stat.c:213
- **相关内核符号：** proc_ops (stat)

### /proc/statistics

- **路径：** /proc/statistics
- **类型：** proc 文件（0644）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/statistics 节点（定义于 drivers/misc/sgi-gru/gruprocfs.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** drivers/misc/sgi-gru/gruprocfs.c:289
- **相关内核符号：** proc_ops (statistics)

### /proc/swaps

- **路径：** /proc/swaps
- **类型：** proc 文件（0）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/swaps 节点（定义于 mm/swapfile.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** mm/swapfile.c:3162
- **相关内核符号：** proc_ops (swaps)

### /proc/traceSMB

- **路径：** /proc/traceSMB
- **类型：** proc 文件（0644）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/traceSMB 节点（定义于 fs/smb/client/cifs_debug.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** fs/smb/client/cifs_debug.c:963
- **相关内核符号：** proc_ops (traceSMB)

### /proc/volinfo

- **路径：** /proc/volinfo
- **类型：** proc 文件（0444）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/volinfo 节点（定义于 fs/ntfs3/super.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** fs/ntfs3/super.c:569
- **相关内核符号：** proc_ops (volinfo)

### /proc/vt1636

- **路径：** /proc/vt1636
- **类型：** proc 文件（0）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/vt1636 节点（定义于 drivers/video/fbdev/via/viafbdev.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** drivers/video/fbdev/via/viafbdev.c:1582
- **相关内核符号：** proc_ops (vt1636)

### /proc/wakeup

- **路径：** /proc/wakeup
- **类型：** proc 文件（0644）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/wakeup 节点（定义于 drivers/acpi/proc.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** drivers/acpi/proc.c:142
- **相关内核符号：** proc_ops (wakeup)

### /proc/weight

- **路径：** /proc/weight
- **类型：** proc 文件（0444）
- **范围：** 按 proc_ops 实现
- **默认值：** -
- **含义：** /proc/weight 节点（定义于 samples/ai/ai_io_scheduler_sample.c，读写由 proc_ops 决定）
- **AI 控制用途：** AI 通过该节点感知内核状态/下发控制
- **相关源码：** samples/ai/ai_io_scheduler_sample.c:142
- **相关内核符号：** proc_ops (weight)

### /proc/PID/apparmor

- **路径：** /proc/PID/apparmor
- **类型：** proc PID 条目（0555）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/apparmor：进程级接口（apparmor）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:2947
- **相关内核符号：** pid_entry apparmor

### /proc/PID/arch_status

- **路径：** /proc/PID/arch_status
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/arch_status：进程级接口（arch_status）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3450
- **相关内核符号：** pid_entry arch_status

### /proc/PID/arch_status

- **路径：** /proc/PID/arch_status
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/arch_status：进程级接口（arch_status）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3786
- **相关内核符号：** pid_entry arch_status

### /proc/PID/attr

- **路径：** /proc/PID/attr
- **类型：** proc PID 条目（S_IRUGO|S_IXUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/attr：进程级接口（attr）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3393
- **相关内核符号：** pid_entry attr

### /proc/PID/attr

- **路径：** /proc/PID/attr
- **类型：** proc PID 条目（S_IRUGO|S_IXUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/attr：进程级接口（attr）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3739
- **相关内核符号：** pid_entry attr

### /proc/PID/autogroup

- **路径：** /proc/PID/autogroup
- **类型：** proc PID 条目（S_IRUGO|S_IWUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/autogroup：进程级接口（autogroup）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3363
- **相关内核符号：** pid_entry autogroup

### /proc/PID/auxv

- **路径：** /proc/PID/auxv
- **类型：** proc PID 条目（S_IRUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/auxv：进程级接口（auxv）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3357
- **相关内核符号：** pid_entry auxv

### /proc/PID/auxv

- **路径：** /proc/PID/auxv
- **类型：** proc PID 条目（S_IRUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/auxv：进程级接口（auxv）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3705
- **相关内核符号：** pid_entry auxv

### /proc/PID/cgroup

- **路径：** /proc/PID/cgroup
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/cgroup：进程所属 cgroup 路径（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3411
- **相关内核符号：** pid_entry cgroup

### /proc/PID/cgroup

- **路径：** /proc/PID/cgroup
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/cgroup：进程所属 cgroup 路径（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3757
- **相关内核符号：** pid_entry cgroup

### /proc/PID/children

- **路径：** /proc/PID/children
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/children：进程级接口（children）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3721
- **相关内核符号：** pid_entry children

### /proc/PID/clear_refs

- **路径：** /proc/PID/clear_refs
- **类型：** proc PID 条目（S_IWUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/clear_refs：进程级接口（clear_refs）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3387
- **相关内核符号：** pid_entry clear_refs

### /proc/PID/clear_refs

- **路径：** /proc/PID/clear_refs
- **类型：** proc PID 条目（S_IWUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/clear_refs：进程级接口（clear_refs）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3733
- **相关内核符号：** pid_entry clear_refs

### /proc/PID/cmdline

- **路径：** /proc/PID/cmdline
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/cmdline：进程命令行（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3372
- **相关内核符号：** pid_entry cmdline

### /proc/PID/cmdline

- **路径：** /proc/PID/cmdline
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/cmdline：进程命令行（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3716
- **相关内核符号：** pid_entry cmdline

### /proc/PID/comm

- **路径：** /proc/PID/comm
- **类型：** proc PID 条目（S_IRUGO|S_IWUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/comm：进程命令行名（可写）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3368
- **相关内核符号：** pid_entry comm

### /proc/PID/coredump_filter

- **路径：** /proc/PID/coredump_filter
- **类型：** proc PID 条目（S_IRUGO|S_IWUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/coredump_filter：进程级接口（coredump_filter）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3428
- **相关内核符号：** pid_entry coredump_filter

### /proc/PID/cpu_resctrl_groups

- **路径：** /proc/PID/cpu_resctrl_groups
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/cpu_resctrl_groups：进程级接口（cpu_resctrl_groups）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3414
- **相关内核符号：** pid_entry cpu_resctrl_groups

### /proc/PID/cpu_resctrl_groups

- **路径：** /proc/PID/cpu_resctrl_groups
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/cpu_resctrl_groups：进程级接口（cpu_resctrl_groups）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3760
- **相关内核符号：** pid_entry cpu_resctrl_groups

### /proc/PID/cpuset

- **路径：** /proc/PID/cpuset
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/cpuset：进程级接口（cpuset）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3408
- **相关内核符号：** pid_entry cpuset

### /proc/PID/cpuset

- **路径：** /proc/PID/cpuset
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/cpuset：进程级接口（cpuset）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3754
- **相关内核符号：** pid_entry cpuset

### /proc/PID/environ

- **路径：** /proc/PID/environ
- **类型：** proc PID 条目（S_IRUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/environ：进程环境变量（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3356
- **相关内核符号：** pid_entry environ

### /proc/PID/environ

- **路径：** /proc/PID/environ
- **类型：** proc PID 条目（S_IRUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/environ：进程环境变量（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3704
- **相关内核符号：** pid_entry environ

### /proc/PID/fd

- **路径：** /proc/PID/fd
- **类型：** proc PID 条目（S_IRUSR|S_IXUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/fd：进程级接口（fd）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3349
- **相关内核符号：** pid_entry fd

### /proc/PID/fd

- **路径：** /proc/PID/fd
- **类型：** proc PID 条目（S_IRUSR|S_IXUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/fd：进程级接口（fd）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3698
- **相关内核符号：** pid_entry fd

### /proc/PID/fdinfo

- **路径：** /proc/PID/fdinfo
- **类型：** proc PID 条目（S_IRUGO|S_IXUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/fdinfo：进程级接口（fdinfo）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3351
- **相关内核符号：** pid_entry fdinfo

### /proc/PID/fdinfo

- **路径：** /proc/PID/fdinfo
- **类型：** proc PID 条目（S_IRUGO|S_IXUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/fdinfo：进程级接口（fdinfo）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3699
- **相关内核符号：** pid_entry fdinfo

### /proc/PID/gid_map

- **路径：** /proc/PID/gid_map
- **类型：** proc PID 条目（S_IRUGO|S_IWUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/gid_map：进程级接口（gid_map）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3435
- **相关内核符号：** pid_entry gid_map

### /proc/PID/gid_map

- **路径：** /proc/PID/gid_map
- **类型：** proc PID 条目（S_IRUGO|S_IWUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/gid_map：进程级接口（gid_map）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3778
- **相关内核符号：** pid_entry gid_map

### /proc/PID/io

- **路径：** /proc/PID/io
- **类型：** proc PID 条目（S_IRUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/io：进程级接口（io）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3431
- **相关内核符号：** pid_entry io

### /proc/PID/io

- **路径：** /proc/PID/io
- **类型：** proc PID 条目（S_IRUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/io：进程级接口（io）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3774
- **相关内核符号：** pid_entry io

### /proc/PID/ksm_merging_pages

- **路径：** /proc/PID/ksm_merging_pages
- **类型：** proc PID 条目（S_IRUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/ksm_merging_pages：进程级接口（ksm_merging_pages）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3456
- **相关内核符号：** pid_entry ksm_merging_pages

### /proc/PID/ksm_merging_pages

- **路径：** /proc/PID/ksm_merging_pages
- **类型：** proc PID 条目（S_IRUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/ksm_merging_pages：进程级接口（ksm_merging_pages）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3792
- **相关内核符号：** pid_entry ksm_merging_pages

### /proc/PID/ksm_stat

- **路径：** /proc/PID/ksm_stat
- **类型：** proc PID 条目（S_IRUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/ksm_stat：进程级接口（ksm_stat）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3457
- **相关内核符号：** pid_entry ksm_stat

### /proc/PID/ksm_stat

- **路径：** /proc/PID/ksm_stat
- **类型：** proc PID 条目（S_IRUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/ksm_stat：进程级接口（ksm_stat）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3793
- **相关内核符号：** pid_entry ksm_stat

### /proc/PID/latency

- **路径：** /proc/PID/latency
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/latency：进程级接口（latency）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3405
- **相关内核符号：** pid_entry latency

### /proc/PID/latency

- **路径：** /proc/PID/latency
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/latency：进程级接口（latency）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3751
- **相关内核符号：** pid_entry latency

### /proc/PID/limits

- **路径：** /proc/PID/limits
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/limits：进程级接口（limits）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3360
- **相关内核符号：** pid_entry limits

### /proc/PID/limits

- **路径：** /proc/PID/limits
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/limits：进程级接口（limits）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3708
- **相关内核符号：** pid_entry limits

### /proc/PID/loginuid

- **路径：** /proc/PID/loginuid
- **类型：** proc PID 条目（S_IWUSR|S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/loginuid：进程级接口（loginuid）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3420
- **相关内核符号：** pid_entry loginuid

### /proc/PID/loginuid

- **路径：** /proc/PID/loginuid
- **类型：** proc PID 条目（S_IWUSR|S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/loginuid：进程级接口（loginuid）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3766
- **相关内核符号：** pid_entry loginuid

### /proc/PID/map_files

- **路径：** /proc/PID/map_files
- **类型：** proc PID 条目（S_IRUSR|S_IXUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/map_files：进程级接口（map_files）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3350
- **相关内核符号：** pid_entry map_files

### /proc/PID/maps

- **路径：** /proc/PID/maps
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/maps：进程虚拟内存映射表（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3375
- **相关内核符号：** pid_entry maps

### /proc/PID/maps

- **路径：** /proc/PID/maps
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/maps：进程虚拟内存映射表（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3719
- **相关内核符号：** pid_entry maps

### /proc/PID/mem

- **路径：** /proc/PID/mem
- **类型：** proc PID 条目（S_IRUSR|S_IWUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/mem：进程级接口（mem）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3379
- **相关内核符号：** pid_entry mem

### /proc/PID/mem

- **路径：** /proc/PID/mem
- **类型：** proc PID 条目（S_IRUSR|S_IWUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/mem：进程级接口（mem）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3726
- **相关内核符号：** pid_entry mem

### /proc/PID/mountinfo

- **路径：** /proc/PID/mountinfo
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/mountinfo：进程级接口（mountinfo）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3384
- **相关内核符号：** pid_entry mountinfo

### /proc/PID/mountinfo

- **路径：** /proc/PID/mountinfo
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/mountinfo：进程级接口（mountinfo）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3731
- **相关内核符号：** pid_entry mountinfo

### /proc/PID/mounts

- **路径：** /proc/PID/mounts
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/mounts：进程级接口（mounts）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3383
- **相关内核符号：** pid_entry mounts

### /proc/PID/mounts

- **路径：** /proc/PID/mounts
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/mounts：进程级接口（mounts）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3730
- **相关内核符号：** pid_entry mounts

### /proc/PID/mountstats

- **路径：** /proc/PID/mountstats
- **类型：** proc PID 条目（S_IRUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/mountstats：进程级接口（mountstats）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3385
- **相关内核符号：** pid_entry mountstats

### /proc/PID/net

- **路径：** /proc/PID/net
- **类型：** proc PID 条目（S_IRUGO|S_IXUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/net：进程级接口（net）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3354
- **相关内核符号：** pid_entry net

### /proc/PID/net

- **路径：** /proc/PID/net
- **类型：** proc PID 条目（S_IRUGO|S_IXUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/net：进程级接口（net）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3702
- **相关内核符号：** pid_entry net

### /proc/PID/ns

- **路径：** /proc/PID/ns
- **类型：** proc PID 条目（S_IRUSR|S_IXUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/ns：进程级接口（ns）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3352
- **相关内核符号：** pid_entry ns

### /proc/PID/ns

- **路径：** /proc/PID/ns
- **类型：** proc PID 条目（S_IRUSR|S_IXUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/ns：进程级接口（ns）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3700
- **相关内核符号：** pid_entry ns

### /proc/PID/numa_maps

- **路径：** /proc/PID/numa_maps
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/numa_maps：进程 NUMA 映射（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3377
- **相关内核符号：** pid_entry numa_maps

### /proc/PID/numa_maps

- **路径：** /proc/PID/numa_maps
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/numa_maps：进程 NUMA 映射（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3724
- **相关内核符号：** pid_entry numa_maps

### /proc/PID/oom_adj

- **路径：** /proc/PID/oom_adj
- **类型：** proc PID 条目（S_IRUGO|S_IWUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/oom_adj：旧式 OOM 调整（-17~15，已弃用，写 oom_score_adj 更佳）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3417
- **相关内核符号：** pid_entry oom_adj

### /proc/PID/oom_adj

- **路径：** /proc/PID/oom_adj
- **类型：** proc PID 条目（S_IRUGO|S_IWUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/oom_adj：旧式 OOM 调整（-17~15，已弃用，写 oom_score_adj 更佳）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3763
- **相关内核符号：** pid_entry oom_adj

### /proc/PID/oom_score

- **路径：** /proc/PID/oom_score
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/oom_score：进程当前 OOM 分数（只读，由内核按内存占用/adj 计算）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3416
- **相关内核符号：** pid_entry oom_score

### /proc/PID/oom_score

- **路径：** /proc/PID/oom_score
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/oom_score：进程当前 OOM 分数（只读，由内核按内存占用/adj 计算）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3762
- **相关内核符号：** pid_entry oom_score

### /proc/PID/oom_score_adj

- **路径：** /proc/PID/oom_score_adj
- **类型：** proc PID 条目（S_IRUGO|S_IWUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/oom_score_adj：进程 OOM 分数调整（-1000~1000，越低越优先保留，-1000 免 OOM）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3418
- **相关内核符号：** pid_entry oom_score_adj

### /proc/PID/oom_score_adj

- **路径：** /proc/PID/oom_score_adj
- **类型：** proc PID 条目（S_IRUGO|S_IWUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/oom_score_adj：进程 OOM 分数调整（-1000~1000，越低越优先保留，-1000 免 OOM）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3764
- **相关内核符号：** pid_entry oom_score_adj

### /proc/PID/pagemap

- **路径：** /proc/PID/pagemap
- **类型：** proc PID 条目（S_IRUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/pagemap：进程级接口（pagemap）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3390
- **相关内核符号：** pid_entry pagemap

### /proc/PID/pagemap

- **路径：** /proc/PID/pagemap
- **类型：** proc PID 条目（S_IRUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/pagemap：进程级接口（pagemap）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3736
- **相关内核符号：** pid_entry pagemap

### /proc/PID/patch_state

- **路径：** /proc/PID/patch_state
- **类型：** proc PID 条目（S_IRUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/patch_state：进程级接口（patch_state）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3444
- **相关内核符号：** pid_entry patch_state

### /proc/PID/patch_state

- **路径：** /proc/PID/patch_state
- **类型：** proc PID 条目（S_IRUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/patch_state：进程级接口（patch_state）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3783
- **相关内核符号：** pid_entry patch_state

### /proc/PID/personality

- **路径：** /proc/PID/personality
- **类型：** proc PID 条目（S_IRUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/personality：进程级接口（personality）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3359
- **相关内核符号：** pid_entry personality

### /proc/PID/personality

- **路径：** /proc/PID/personality
- **类型：** proc PID 条目（S_IRUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/personality：进程级接口（personality）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3707
- **相关内核符号：** pid_entry personality

### /proc/PID/projid_map

- **路径：** /proc/PID/projid_map
- **类型：** proc PID 条目（S_IRUGO|S_IWUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/projid_map：进程级接口（projid_map）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3436
- **相关内核符号：** pid_entry projid_map

### /proc/PID/projid_map

- **路径：** /proc/PID/projid_map
- **类型：** proc PID 条目（S_IRUGO|S_IWUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/projid_map：进程级接口（projid_map）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3779
- **相关内核符号：** pid_entry projid_map

### /proc/PID/sched

- **路径：** /proc/PID/sched
- **类型：** proc PID 条目（S_IRUGO|S_IWUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/sched：进程调度属性（sched_getscheduler/sched_setscheduler 操作）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3361
- **相关内核符号：** pid_entry sched

### /proc/PID/sched

- **路径：** /proc/PID/sched
- **类型：** proc PID 条目（S_IRUGO|S_IWUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/sched：进程调度属性（sched_getscheduler/sched_setscheduler 操作）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3709
- **相关内核符号：** pid_entry sched

### /proc/PID/schedstat

- **路径：** /proc/PID/schedstat
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/schedstat：进程级接口（schedstat）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3402
- **相关内核符号：** pid_entry schedstat

### /proc/PID/schedstat

- **路径：** /proc/PID/schedstat
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/schedstat：进程级接口（schedstat）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3748
- **相关内核符号：** pid_entry schedstat

### /proc/PID/seccomp_cache

- **路径：** /proc/PID/seccomp_cache
- **类型：** proc PID 条目（S_IRUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/seccomp_cache：进程级接口（seccomp_cache）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3453
- **相关内核符号：** pid_entry seccomp_cache

### /proc/PID/seccomp_cache

- **路径：** /proc/PID/seccomp_cache
- **类型：** proc PID 条目（S_IRUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/seccomp_cache：进程级接口（seccomp_cache）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3789
- **相关内核符号：** pid_entry seccomp_cache

### /proc/PID/sessionid

- **路径：** /proc/PID/sessionid
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/sessionid：进程级接口（sessionid）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3421
- **相关内核符号：** pid_entry sessionid

### /proc/PID/sessionid

- **路径：** /proc/PID/sessionid
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/sessionid：进程级接口（sessionid）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3767
- **相关内核符号：** pid_entry sessionid

### /proc/PID/setgroups

- **路径：** /proc/PID/setgroups
- **类型：** proc PID 条目（S_IRUGO|S_IWUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/setgroups：进程级接口（setgroups）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3437
- **相关内核符号：** pid_entry setgroups

### /proc/PID/setgroups

- **路径：** /proc/PID/setgroups
- **类型：** proc PID 条目（S_IRUGO|S_IWUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/setgroups：进程级接口（setgroups）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3780
- **相关内核符号：** pid_entry setgroups

### /proc/PID/smack

- **路径：** /proc/PID/smack
- **类型：** proc PID 条目（0555）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/smack：进程级接口（smack）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:2943
- **相关内核符号：** pid_entry smack

### /proc/PID/smaps

- **路径：** /proc/PID/smaps
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/smaps：进程内存映射细目（RSS/PSS）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3388
- **相关内核符号：** pid_entry smaps

### /proc/PID/smaps

- **路径：** /proc/PID/smaps
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/smaps：进程内存映射细目（RSS/PSS）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3734
- **相关内核符号：** pid_entry smaps

### /proc/PID/smaps_rollup

- **路径：** /proc/PID/smaps_rollup
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/smaps_rollup：进程级接口（smaps_rollup）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3389
- **相关内核符号：** pid_entry smaps_rollup

### /proc/PID/smaps_rollup

- **路径：** /proc/PID/smaps_rollup
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/smaps_rollup：进程级接口（smaps_rollup）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3735
- **相关内核符号：** pid_entry smaps_rollup

### /proc/PID/stack

- **路径：** /proc/PID/stack
- **类型：** proc PID 条目（S_IRUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/stack：进程级接口（stack）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3399
- **相关内核符号：** pid_entry stack

### /proc/PID/stack

- **路径：** /proc/PID/stack
- **类型：** proc PID 条目（S_IRUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/stack：进程级接口（stack）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3745
- **相关内核符号：** pid_entry stack

### /proc/PID/stack_depth

- **路径：** /proc/PID/stack_depth
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/stack_depth：进程级接口（stack_depth）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3447
- **相关内核符号：** pid_entry stack_depth

### /proc/PID/stat

- **路径：** /proc/PID/stat
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/stat：进程状态统计（ps 数据源）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3373
- **相关内核符号：** pid_entry stat

### /proc/PID/stat

- **路径：** /proc/PID/stat
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/stat：进程状态统计（ps 数据源）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3717
- **相关内核符号：** pid_entry stat

### /proc/PID/statm

- **路径：** /proc/PID/statm
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/statm：进程级接口（statm）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3374
- **相关内核符号：** pid_entry statm

### /proc/PID/statm

- **路径：** /proc/PID/statm
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/statm：进程级接口（statm）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3718
- **相关内核符号：** pid_entry statm

### /proc/PID/status

- **路径：** /proc/PID/status
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/status：进程状态详情（含内存/信号/能力）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3358
- **相关内核符号：** pid_entry status

### /proc/PID/status

- **路径：** /proc/PID/status
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/status：进程状态详情（含内存/信号/能力）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3706
- **相关内核符号：** pid_entry status

### /proc/PID/syscall

- **路径：** /proc/PID/syscall
- **类型：** proc PID 条目（S_IRUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/syscall：进程级接口（syscall）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3370
- **相关内核符号：** pid_entry syscall

### /proc/PID/syscall

- **路径：** /proc/PID/syscall
- **类型：** proc PID 条目（S_IRUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/syscall：进程级接口（syscall）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3714
- **相关内核符号：** pid_entry syscall

### /proc/PID/task

- **路径：** /proc/PID/task
- **类型：** proc PID 条目（S_IRUGO|S_IXUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/task：进程级接口（task）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3348
- **相关内核符号：** pid_entry task

### /proc/PID/timens_offsets

- **路径：** /proc/PID/timens_offsets
- **类型：** proc PID 条目（S_IRUGO|S_IWUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/timens_offsets：进程级接口（timens_offsets）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3366
- **相关内核符号：** pid_entry timens_offsets

### /proc/PID/timers

- **路径：** /proc/PID/timers
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/timers：进程级接口（timers）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3440
- **相关内核符号：** pid_entry timers

### /proc/PID/timerslack_ns

- **路径：** /proc/PID/timerslack_ns
- **类型：** proc PID 条目（S_IRUGO|S_IWUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/timerslack_ns：进程级接口（timerslack_ns）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3442
- **相关内核符号：** pid_entry timerslack_ns

### /proc/PID/uid_map

- **路径：** /proc/PID/uid_map
- **类型：** proc PID 条目（S_IRUGO|S_IWUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/uid_map：用户命名空间 UID 映射（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3434
- **相关内核符号：** pid_entry uid_map

### /proc/PID/uid_map

- **路径：** /proc/PID/uid_map
- **类型：** proc PID 条目（S_IRUGO|S_IWUSR）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/uid_map：用户命名空间 UID 映射（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3777
- **相关内核符号：** pid_entry uid_map

### /proc/PID/wchan

- **路径：** /proc/PID/wchan
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/wchan：进程级接口（wchan）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3396
- **相关内核符号：** pid_entry wchan

### /proc/PID/wchan

- **路径：** /proc/PID/wchan
- **类型：** proc PID 条目（S_IRUGO）
- **范围：** 按 pid_entry 操作实现
- **默认值：** -
- **含义：** /proc/<PID>/wchan：进程级接口（wchan）（定义于 fs/proc/base.c）
- **AI 控制用途：** AI 按 PID 感知/控制进程（OOM 分数/调度/内存/文件）
- **相关源码：** fs/proc/base.c:3742
- **相关内核符号：** pid_entry wchan

