# 00 系统调用接口

> **文档类别：** 系统调用（x86-64，含 x32/common）｜**生成方式：** arch/x86/entry/syscalls/syscall_64.tbl + SYSCALL_DEFINE 扫描｜**生成日期：** 2026-08-13
> **条目格式：** 本文件条目遵循《agent/00_AI_函数调用接口指南.md》接口登记规范，
> 每条含「路径/类型/范围/默认值/含义/AI 控制用途/相关源码/相关内核符号」八字段，
> AI 自动化解析必需。文档更新流程：代码改造完成 → 更新本文件对应条目 → 重建索引。
>

> 条目总数：419（表 nr=0 起）。

### syscall read (nr=0)

- **路径：** int $0 (common, read)
- **类型：** 系统调用
- **范围：** nr 0；参数/返回见签名
- **默认值：** -
- **含义：** 从文件描述符读取数据
- **AI 控制用途：** AI 可通过 syscall 触发/拦截从文件描述符读取数据行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/read_write.c:755
- **相关内核符号：** sys_read

### syscall write (nr=1)

- **路径：** int $1 (common, write)
- **类型：** 系统调用
- **范围：** nr 1；参数/返回见签名
- **默认值：** -
- **含义：** 向文件描述符写入数据
- **AI 控制用途：** AI 可通过 syscall 触发/拦截向文件描述符写入数据行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/read_write.c:779
- **相关内核符号：** sys_write

### syscall open (nr=2)

- **路径：** int $2 (common, open)
- **类型：** 系统调用
- **范围：** nr 2；参数/返回见签名
- **默认值：** -
- **含义：** 打开文件
- **AI 控制用途：** AI 可通过 syscall 触发/拦截打开文件行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/open.c:1485
- **相关内核符号：** sys_open

### syscall close (nr=3)

- **路径：** int $3 (common, close)
- **类型：** 系统调用
- **范围：** nr 3；参数/返回见签名
- **默认值：** -
- **含义：** 关闭文件描述符
- **AI 控制用途：** AI 可通过 syscall 触发/拦截关闭文件描述符行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/open.c:1603
- **相关内核符号：** sys_close

### syscall stat (nr=4)

- **路径：** int $4 (common, stat)
- **类型：** 系统调用
- **范围：** nr 4；参数/返回见签名
- **默认值：** -
- **含义：** 读取文件状态
- **AI 控制用途：** AI 可通过 syscall 触发/拦截读取文件状态行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/stat.c:432
- **相关内核符号：** sys_newstat

### syscall fstat (nr=5)

- **路径：** int $5 (common, fstat)
- **类型：** 系统调用
- **范围：** nr 5；参数/返回见签名
- **默认值：** -
- **含义：** 读取文件状态（按 fd）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截读取文件状态（按 fd）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/stat.c:458
- **相关内核符号：** sys_newfstat

### syscall lstat (nr=6)

- **路径：** int $6 (common, lstat)
- **类型：** 系统调用
- **范围：** nr 6；参数/返回见签名
- **默认值：** -
- **含义：** 读取符号链接状态
- **AI 控制用途：** AI 可通过 syscall 触发/拦截读取符号链接状态行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/stat.c:445
- **相关内核符号：** sys_newlstat

### syscall poll (nr=7)

- **路径：** int $7 (common, poll)
- **类型：** 系统调用
- **范围：** nr 7；参数/返回见签名
- **默认值：** -
- **含义：** 多路复用等待
- **AI 控制用途：** AI 可通过 syscall 触发/拦截多路复用等待行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/select.c:1062
- **相关内核符号：** sys_poll

### syscall lseek (nr=8)

- **路径：** int $8 (common, lseek)
- **类型：** 系统调用
- **范围：** nr 8；参数/返回见签名
- **默认值：** -
- **含义：** 调整文件偏移
- **AI 控制用途：** AI 可通过 syscall 触发/拦截调整文件偏移行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/read_write.c:415
- **相关内核符号：** sys_lseek

### syscall mmap (nr=9)

- **路径：** int $9 (common, mmap)
- **类型：** 系统调用
- **范围：** nr 9；参数/返回见签名
- **默认值：** -
- **含义：** 内存映射
- **AI 控制用途：** AI 可通过 syscall 触发/拦截内存映射行为（进程/文件/内存/网络/调度）
- **相关源码：** arch/arm64/kernel/sys.c:21
- **相关内核符号：** sys_mmap

### syscall mprotect (nr=10)

- **路径：** int $10 (common, mprotect)
- **类型：** 系统调用
- **范围：** nr 10；参数/返回见签名
- **默认值：** -
- **含义：** 修改内存保护
- **AI 控制用途：** AI 可通过 syscall 触发/拦截修改内存保护行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/mprotect.c:1008
- **相关内核符号：** sys_mprotect

### syscall munmap (nr=11)

- **路径：** int $11 (common, munmap)
- **类型：** 系统调用
- **范围：** nr 11；参数/返回见签名
- **默认值：** -
- **含义：** 解除内存映射
- **AI 控制用途：** AI 可通过 syscall 触发/拦截解除内存映射行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/mmap.c:1077
- **相关内核符号：** sys_munmap

### syscall brk (nr=12)

- **路径：** int $12 (common, brk)
- **类型：** 系统调用
- **范围：** nr 12；参数/返回见签名
- **默认值：** -
- **含义：** 调整堆（brk）边界
- **AI 控制用途：** AI 可通过 syscall 触发/拦截调整堆（brk）边界行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/mmap.c:115
- **相关内核符号：** sys_brk

### syscall rt_sigaction (nr=13)

- **路径：** int $13 (64, rt_sigaction)
- **类型：** 系统调用
- **范围：** nr 13；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 rt_sigaction）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 rt_sigaction）行为（进程/文件/内存/网络/调度）
- **相关源码：** arch/alpha/kernel/signal.c:90
- **相关内核符号：** sys_rt_sigaction

### syscall rt_sigprocmask (nr=14)

- **路径：** int $14 (common, rt_sigprocmask)
- **类型：** 系统调用
- **范围：** nr 14；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 rt_sigprocmask）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 rt_sigprocmask）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/signal.c:3398
- **相关内核符号：** sys_rt_sigprocmask

### syscall rt_sigreturn (nr=15)

- **路径：** int $15 (64, rt_sigreturn)
- **类型：** 系统调用
- **范围：** nr 15；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 rt_sigreturn）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 rt_sigreturn）行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** sys_rt_sigreturn

### syscall ioctl (nr=16)

- **路径：** int $16 (64, ioctl)
- **类型：** 系统调用
- **范围：** nr 16；参数/返回见签名
- **默认值：** -
- **含义：** 设备控制命令
- **AI 控制用途：** AI 可通过 syscall 触发/拦截设备控制命令行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/ioctl.c:583
- **相关内核符号：** sys_ioctl

### syscall pread64 (nr=17)

- **路径：** int $17 (common, pread64)
- **类型：** 系统调用
- **范围：** nr 17；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 pread64）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 pread64）行为（进程/文件/内存/网络/调度）
- **相关源码：** arch/sparc/kernel/sys_sparc32.c:190
- **相关内核符号：** sys_pread64

### syscall pwrite64 (nr=18)

- **路径：** int $18 (common, pwrite64)
- **类型：** 系统调用
- **范围：** nr 18；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 pwrite64）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 pwrite64）行为（进程/文件/内存/网络/调度）
- **相关源码：** arch/sparc/kernel/sys_sparc32.c:196
- **相关内核符号：** sys_pwrite64

### syscall readv (nr=19)

- **路径：** int $19 (64, readv)
- **类型：** 系统调用
- **范围：** nr 19；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 readv）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 readv）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/read_write.c:1195
- **相关内核符号：** sys_readv

### syscall writev (nr=20)

- **路径：** int $20 (64, writev)
- **类型：** 系统调用
- **范围：** nr 20；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 writev）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 writev）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/read_write.c:1201
- **相关内核符号：** sys_writev

### syscall access (nr=21)

- **路径：** int $21 (common, access)
- **类型：** 系统调用
- **范围：** nr 21；参数/返回见签名
- **默认值：** -
- **含义：** 检查访问权限
- **AI 控制用途：** AI 可通过 syscall 触发/拦截检查访问权限行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/open.c:554
- **相关内核符号：** sys_access

### syscall pipe (nr=22)

- **路径：** int $22 (common, pipe)
- **类型：** 系统调用
- **范围：** nr 22；参数/返回见签名
- **默认值：** -
- **含义：** 创建管道
- **AI 控制用途：** AI 可通过 syscall 触发/拦截创建管道行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/pipe.c:1059
- **相关内核符号：** sys_pipe

### syscall select (nr=23)

- **路径：** int $23 (common, select)
- **类型：** 系统调用
- **范围：** nr 23；参数/返回见签名
- **默认值：** -
- **含义：** 多路复用等待
- **AI 控制用途：** AI 可通过 syscall 触发/拦截多路复用等待行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/select.c:722
- **相关内核符号：** sys_select

### syscall sched_yield (nr=24)

- **路径：** int $24 (common, sched_yield)
- **类型：** 系统调用
- **范围：** nr 24；参数/返回见签名
- **默认值：** -
- **含义：** 让出 CPU
- **AI 控制用途：** AI 可通过 syscall 触发/拦截让出 CPU行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** sys_sched_yield

### syscall mremap (nr=25)

- **路径：** int $25 (common, mremap)
- **类型：** 系统调用
- **范围：** nr 25；参数/返回见签名
- **默认值：** -
- **含义：** 重映射内存
- **AI 控制用途：** AI 可通过 syscall 触发/拦截重映射内存行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/mremap.c:1961
- **相关内核符号：** sys_mremap

### syscall msync (nr=26)

- **路径：** int $26 (common, msync)
- **类型：** 系统调用
- **范围：** nr 26；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 msync）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 msync）行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/msync.c:32
- **相关内核符号：** sys_msync

### syscall mincore (nr=27)

- **路径：** int $27 (common, mincore)
- **类型：** 系统调用
- **范围：** nr 27；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 mincore）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 mincore）行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/mincore.c:278
- **相关内核符号：** sys_mincore

### syscall madvise (nr=28)

- **路径：** int $28 (common, madvise)
- **类型：** 系统调用
- **范围：** nr 28；参数/返回见签名
- **默认值：** -
- **含义：** 内存访问建议
- **AI 控制用途：** AI 可通过 syscall 触发/拦截内存访问建议行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/madvise.c:1990
- **相关内核符号：** sys_madvise

### syscall shmget (nr=29)

- **路径：** int $29 (common, shmget)
- **类型：** 系统调用
- **范围：** nr 29；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 shmget）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 shmget）行为（进程/文件/内存/网络/调度）
- **相关源码：** ipc/shm.c:849
- **相关内核符号：** sys_shmget

### syscall shmat (nr=30)

- **路径：** int $30 (common, shmat)
- **类型：** 系统调用
- **范围：** nr 30；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 shmat）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 shmat）行为（进程/文件/内存/网络/调度）
- **相关源码：** ipc/shm.c:1695
- **相关内核符号：** sys_shmat

### syscall shmctl (nr=31)

- **路径：** int $31 (common, shmctl)
- **类型：** 系统调用
- **范围：** nr 31；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 shmctl）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 shmctl）行为（进程/文件/内存/网络/调度）
- **相关源码：** ipc/shm.c:1298
- **相关内核符号：** sys_shmctl

### syscall dup (nr=32)

- **路径：** int $32 (common, dup)
- **类型：** 系统调用
- **范围：** nr 32；参数/返回见签名
- **默认值：** -
- **含义：** 复制 fd
- **AI 控制用途：** AI 可通过 syscall 触发/拦截复制 fd行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/file.c:1457
- **相关内核符号：** sys_dup

### syscall dup2 (nr=33)

- **路径：** int $33 (common, dup2)
- **类型：** 系统调用
- **范围：** nr 33；参数/返回见签名
- **默认值：** -
- **含义：** 复制 fd 到指定号
- **AI 控制用途：** AI 可通过 syscall 触发/拦截复制 fd 到指定号行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/file.c:1438
- **相关内核符号：** sys_dup2

### syscall pause (nr=34)

- **路径：** int $34 (common, pause)
- **类型：** 系统调用
- **范围：** nr 34；参数/返回见签名
- **默认值：** -
- **含义：** 挂起进程
- **AI 控制用途：** AI 可通过 syscall 触发/拦截挂起进程行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** sys_pause

### syscall nanosleep (nr=35)

- **路径：** int $35 (common, nanosleep)
- **类型：** 系统调用
- **范围：** nr 35；参数/返回见签名
- **默认值：** -
- **含义：** 纳秒睡眠
- **AI 控制用途：** AI 可通过 syscall 触发/拦截纳秒睡眠行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/time/hrtimer.c:2206
- **相关内核符号：** sys_nanosleep

### syscall getitimer (nr=36)

- **路径：** int $36 (common, getitimer)
- **类型：** 系统调用
- **范围：** nr 36；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 getitimer）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 getitimer）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/time/itimer.c:113
- **相关内核符号：** sys_getitimer

### syscall alarm (nr=37)

- **路径：** int $37 (common, alarm)
- **类型：** 系统调用
- **范围：** nr 37；参数/返回见签名
- **默认值：** -
- **含义：** 定时闹钟
- **AI 控制用途：** AI 可通过 syscall 触发/拦截定时闹钟行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/time/itimer.c:325
- **相关内核符号：** sys_alarm

### syscall setitimer (nr=38)

- **路径：** int $38 (common, setitimer)
- **类型：** 系统调用
- **范围：** nr 38；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 setitimer）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 setitimer）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/time/itimer.c:351
- **相关内核符号：** sys_setitimer

### syscall getpid (nr=39)

- **路径：** int $39 (common, getpid)
- **类型：** 系统调用
- **范围：** nr 39；参数/返回见签名
- **默认值：** -
- **含义：** 获取进程 PID
- **AI 控制用途：** AI 可通过 syscall 触发/拦截获取进程 PID行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** sys_getpid

### syscall sendfile (nr=40)

- **路径：** int $40 (common, sendfile)
- **类型：** 系统调用
- **范围：** nr 40；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 sendfile）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 sendfile）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/read_write.c:1431
- **相关内核符号：** sys_sendfile64

### syscall socket (nr=41)

- **路径：** int $41 (common, socket)
- **类型：** 系统调用
- **范围：** nr 41；参数/返回见签名
- **默认值：** -
- **含义：** 创建套接字
- **AI 控制用途：** AI 可通过 syscall 触发/拦截创建套接字行为（进程/文件/内存/网络/调度）
- **相关源码：** net/socket.c:1793
- **相关内核符号：** sys_socket

### syscall connect (nr=42)

- **路径：** int $42 (common, connect)
- **类型：** 系统调用
- **范围：** nr 42；参数/返回见签名
- **默认值：** -
- **含义：** 连接
- **AI 控制用途：** AI 可通过 syscall 触发/拦截连接行为（进程/文件/内存/网络/调度）
- **相关源码：** net/socket.c:2178
- **相关内核符号：** sys_connect

### syscall accept (nr=43)

- **路径：** int $43 (common, accept)
- **类型：** 系统调用
- **范围：** nr 43；参数/返回见签名
- **默认值：** -
- **含义：** 接受连接
- **AI 控制用途：** AI 可通过 syscall 触发/拦截接受连接行为（进程/文件/内存/网络/调度）
- **相关源码：** net/socket.c:2111
- **相关内核符号：** sys_accept

### syscall sendto (nr=44)

- **路径：** int $44 (common, sendto)
- **类型：** 系统调用
- **范围：** nr 44；参数/返回见签名
- **默认值：** -
- **含义：** 发送报文
- **AI 控制用途：** AI 可通过 syscall 触发/拦截发送报文行为（进程/文件/内存/网络/调度）
- **相关源码：** net/socket.c:2301
- **相关内核符号：** sys_sendto

### syscall recvfrom (nr=45)

- **路径：** int $45 (64, recvfrom)
- **类型：** 系统调用
- **范围：** nr 45；参数/返回见签名
- **默认值：** -
- **含义：** 接收报文
- **AI 控制用途：** AI 可通过 syscall 触发/拦截接收报文行为（进程/文件/内存/网络/调度）
- **相关源码：** net/compat.c:398
- **相关内核符号：** sys_recvfrom

### syscall sendmsg (nr=46)

- **路径：** int $46 (64, sendmsg)
- **类型：** 系统调用
- **范围：** nr 46；参数/返回见签名
- **默认值：** -
- **含义：** 发送消息
- **AI 控制用途：** AI 可通过 syscall 触发/拦截发送消息行为（进程/文件/内存/网络/调度）
- **相关源码：** net/compat.c:350
- **相关内核符号：** sys_sendmsg

### syscall recvmsg (nr=47)

- **路径：** int $47 (64, recvmsg)
- **类型：** 系统调用
- **范围：** nr 47；参数/返回见签名
- **默认值：** -
- **含义：** 接收消息
- **AI 控制用途：** AI 可通过 syscall 触发/拦截接收消息行为（进程/文件/内存/网络/调度）
- **相关源码：** net/compat.c:378
- **相关内核符号：** sys_recvmsg

### syscall shutdown (nr=48)

- **路径：** int $48 (common, shutdown)
- **类型：** 系统调用
- **范围：** nr 48；参数/返回见签名
- **默认值：** -
- **含义：** 关闭连接
- **AI 控制用途：** AI 可通过 syscall 触发/拦截关闭连接行为（进程/文件/内存/网络/调度）
- **相关源码：** net/socket.c:2543
- **相关内核符号：** sys_shutdown

### syscall bind (nr=49)

- **路径：** int $49 (common, bind)
- **类型：** 系统调用
- **范围：** nr 49；参数/返回见签名
- **默认值：** -
- **含义：** 绑定地址
- **AI 控制用途：** AI 可通过 syscall 触发/拦截绑定地址行为（进程/文件/内存/网络/调度）
- **相关源码：** net/socket.c:1942
- **相关内核符号：** sys_bind

### syscall listen (nr=50)

- **路径：** int $50 (common, listen)
- **类型：** 系统调用
- **范围：** nr 50；参数/返回见签名
- **默认值：** -
- **含义：** 监听
- **AI 控制用途：** AI 可通过 syscall 触发/拦截监听行为（进程/文件/内存/网络/调度）
- **相关源码：** net/socket.c:1987
- **相关内核符号：** sys_listen

### syscall getsockname (nr=51)

- **路径：** int $51 (common, getsockname)
- **类型：** 系统调用
- **范围：** nr 51；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 getsockname）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 getsockname）行为（进程/文件/内存/网络/调度）
- **相关源码：** net/socket.c:2215
- **相关内核符号：** sys_getsockname

### syscall getpeername (nr=52)

- **路径：** int $52 (common, getpeername)
- **类型：** 系统调用
- **范围：** nr 52；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 getpeername）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 getpeername）行为（进程/文件/内存/网络/调度）
- **相关源码：** net/socket.c:2252
- **相关内核符号：** sys_getpeername

### syscall socketpair (nr=53)

- **路径：** int $53 (common, socketpair)
- **类型：** 系统调用
- **范围：** nr 53；参数/返回见签名
- **默认值：** -
- **含义：** 创建成对套接字
- **AI 控制用途：** AI 可通过 syscall 触发/拦截创建成对套接字行为（进程/文件/内存/网络/调度）
- **相关源码：** net/socket.c:1894
- **相关内核符号：** sys_socketpair

### syscall setsockopt (nr=54)

- **路径：** int $54 (64, setsockopt)
- **类型：** 系统调用
- **范围：** nr 54；参数/返回见签名
- **默认值：** -
- **含义：** 设置套接字选项
- **AI 控制用途：** AI 可通过 syscall 触发/拦截设置套接字选项行为（进程/文件/内存/网络/调度）
- **相关源码：** net/socket.c:2442
- **相关内核符号：** sys_setsockopt

### syscall getsockopt (nr=55)

- **路径：** int $55 (64, getsockopt)
- **类型：** 系统调用
- **范围：** nr 55；参数/返回见签名
- **默认值：** -
- **含义：** 读取套接字选项
- **AI 控制用途：** AI 可通过 syscall 触发/拦截读取套接字选项行为（进程/文件/内存/网络/调度）
- **相关源码：** net/socket.c:2508
- **相关内核符号：** sys_getsockopt

### syscall clone (nr=56)

- **路径：** int $56 (common, clone)
- **类型：** 系统调用
- **范围：** nr 56；参数/返回见签名
- **默认值：** -
- **含义：** 按标志创建任务
- **AI 控制用途：** AI 可通过 syscall 触发/拦截按标志创建任务行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/fork.c:2753
- **相关内核符号：** sys_clone

### syscall fork (nr=57)

- **路径：** int $57 (common, fork)
- **类型：** 系统调用
- **范围：** nr 57；参数/返回见签名
- **默认值：** -
- **含义：** 创建子进程
- **AI 控制用途：** AI 可通过 syscall 触发/拦截创建子进程行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** sys_fork

### syscall vfork (nr=58)

- **路径：** int $58 (common, vfork)
- **类型：** 系统调用
- **范围：** nr 58；参数/返回见签名
- **默认值：** -
- **含义：** 创建子进程（共享地址空间）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截创建子进程（共享地址空间）行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** sys_vfork

### syscall execve (nr=59)

- **路径：** int $59 (64, execve)
- **类型：** 系统调用
- **范围：** nr 59；参数/返回见签名
- **默认值：** -
- **含义：** 执行程序
- **AI 控制用途：** AI 可通过 syscall 触发/拦截执行程序行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/exec.c:2172
- **相关内核符号：** sys_execve

### syscall exit (nr=60)

- **路径：** int $60 (common, exit)
- **类型：** 系统调用
- **范围：** nr 60；参数/返回见签名
- **默认值：** -
- **含义：** 退出进程
- **AI 控制用途：** AI 可通过 syscall 触发/拦截退出进程行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/exit.c:1108
- **相关内核符号：** sys_exit

### syscall wait4 (nr=61)

- **路径：** int $61 (common, wait4)
- **类型：** 系统调用
- **范围：** nr 61；参数/返回见签名
- **默认值：** -
- **含义：** 等待子进程状态
- **AI 控制用途：** AI 可通过 syscall 触发/拦截等待子进程状态行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/exit.c:1930
- **相关内核符号：** sys_wait4

### syscall kill (nr=62)

- **路径：** int $62 (common, kill)
- **类型：** 系统调用
- **范围：** nr 62；参数/返回见签名
- **默认值：** -
- **含义：** 向进程发送信号
- **AI 控制用途：** AI 可通过 syscall 触发/拦截向进程发送信号行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/signal.c:4029
- **相关内核符号：** sys_kill

### syscall uname (nr=63)

- **路径：** int $63 (common, uname)
- **类型：** 系统调用
- **范围：** nr 63；参数/返回见签名
- **默认值：** -
- **含义：** 系统版本信息
- **AI 控制用途：** AI 可通过 syscall 触发/拦截系统版本信息行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sys.c:1372
- **相关内核符号：** sys_newuname

### syscall semget (nr=64)

- **路径：** int $64 (common, semget)
- **类型：** 系统调用
- **范围：** nr 64；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 semget）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 semget）行为（进程/文件/内存/网络/调度）
- **相关源码：** ipc/sem.c:624
- **相关内核符号：** sys_semget

### syscall semop (nr=65)

- **路径：** int $65 (common, semop)
- **类型：** 系统调用
- **范围：** nr 65；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 semop）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 semop）行为（进程/文件/内存/网络/调度）
- **相关源码：** ipc/sem.c:2296
- **相关内核符号：** sys_semop

### syscall semctl (nr=66)

- **路径：** int $66 (common, semctl)
- **类型：** 系统调用
- **范围：** nr 66；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 semctl）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 semctl）行为（进程/文件/内存/网络/调度）
- **相关源码：** ipc/sem.c:1705
- **相关内核符号：** sys_semctl

### syscall shmdt (nr=67)

- **路径：** int $67 (common, shmdt)
- **类型：** 系统调用
- **范围：** nr 67；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 shmdt）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 shmdt）行为（进程/文件/内存/网络/调度）
- **相关源码：** ipc/shm.c:1836
- **相关内核符号：** sys_shmdt

### syscall msgget (nr=68)

- **路径：** int $68 (common, msgget)
- **类型：** 系统调用
- **范围：** nr 68；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 msgget）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 msgget）行为（进程/文件/内存/网络/调度）
- **相关源码：** ipc/msg.c:315
- **相关内核符号：** sys_msgget

### syscall msgsnd (nr=69)

- **路径：** int $69 (common, msgsnd)
- **类型：** 系统调用
- **范围：** nr 69；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 msgsnd）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 msgsnd）行为（进程/文件/内存/网络/调度）
- **相关源码：** ipc/msg.c:971
- **相关内核符号：** sys_msgsnd

### syscall msgrcv (nr=70)

- **路径：** int $70 (common, msgrcv)
- **类型：** 系统调用
- **范围：** nr 70；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 msgrcv）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 msgrcv）行为（进程/文件/内存/网络/调度）
- **相关源码：** ipc/msg.c:1270
- **相关内核符号：** sys_msgrcv

### syscall msgctl (nr=71)

- **路径：** int $71 (common, msgctl)
- **类型：** 系统调用
- **范围：** nr 71；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 msgctl）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 msgctl）行为（进程/文件/内存/网络/调度）
- **相关源码：** ipc/msg.c:640
- **相关内核符号：** sys_msgctl

### syscall fcntl (nr=72)

- **路径：** int $72 (common, fcntl)
- **类型：** 系统调用
- **范围：** nr 72；参数/返回见签名
- **默认值：** -
- **含义：** 文件控制
- **AI 控制用途：** AI 可通过 syscall 触发/拦截文件控制行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/fcntl.c:574
- **相关内核符号：** sys_fcntl

### syscall flock (nr=73)

- **路径：** int $73 (common, flock)
- **类型：** 系统调用
- **范围：** nr 73；参数/返回见签名
- **默认值：** -
- **含义：** 文件锁
- **AI 控制用途：** AI 可通过 syscall 触发/拦截文件锁行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/locks.c:2146
- **相关内核符号：** sys_flock

### syscall fsync (nr=74)

- **路径：** int $74 (common, fsync)
- **类型：** 系统调用
- **范围：** nr 74；参数/返回见签名
- **默认值：** -
- **含义：** 刷盘
- **AI 控制用途：** AI 可通过 syscall 触发/拦截刷盘行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/sync.c:215
- **相关内核符号：** sys_fsync

### syscall fdatasync (nr=75)

- **路径：** int $75 (common, fdatasync)
- **类型：** 系统调用
- **范围：** nr 75；参数/返回见签名
- **默认值：** -
- **含义：** 刷数据盘
- **AI 控制用途：** AI 可通过 syscall 触发/拦截刷数据盘行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/sync.c:220
- **相关内核符号：** sys_fdatasync

### syscall truncate (nr=76)

- **路径：** int $76 (common, truncate)
- **类型：** 系统调用
- **范围：** nr 76；参数/返回见签名
- **默认值：** -
- **含义：** 截断文件
- **AI 控制用途：** AI 可通过 syscall 触发/拦截截断文件行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/open.c:155
- **相关内核符号：** sys_truncate

### syscall ftruncate (nr=77)

- **路径：** int $77 (common, ftruncate)
- **类型：** 系统调用
- **范围：** nr 77；参数/返回见签名
- **默认值：** -
- **含义：** 截断文件（按 fd）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截截断文件（按 fd）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/open.c:217
- **相关内核符号：** sys_ftruncate

### syscall getdents (nr=78)

- **路径：** int $78 (common, getdents)
- **类型：** 系统调用
- **范围：** nr 78；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 getdents）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 getdents）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/readdir.c:312
- **相关内核符号：** sys_getdents

### syscall getcwd (nr=79)

- **路径：** int $79 (common, getcwd)
- **类型：** 系统调用
- **范围：** nr 79；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 getcwd）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 getcwd）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/d_path.c:412
- **相关内核符号：** sys_getcwd

### syscall chdir (nr=80)

- **路径：** int $80 (common, chdir)
- **类型：** 系统调用
- **范围：** nr 80；参数/返回见签名
- **默认值：** -
- **含义：** 切换工作目录
- **AI 控制用途：** AI 可通过 syscall 触发/拦截切换工作目录行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/open.c:559
- **相关内核符号：** sys_chdir

### syscall fchdir (nr=81)

- **路径：** int $81 (common, fchdir)
- **类型：** 系统调用
- **范围：** nr 81；参数/返回见签名
- **默认值：** -
- **含义：** 切换工作目录（按 fd）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截切换工作目录（按 fd）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/open.c:585
- **相关内核符号：** sys_fchdir

### syscall rename (nr=82)

- **路径：** int $82 (common, rename)
- **类型：** 系统调用
- **范围：** nr 82；参数/返回见签名
- **默认值：** -
- **含义：** 重命名
- **AI 控制用途：** AI 可通过 syscall 触发/拦截重命名行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/namei.c:5457
- **相关内核符号：** sys_rename

### syscall mkdir (nr=83)

- **路径：** int $83 (common, mkdir)
- **类型：** 系统调用
- **范围：** nr 83；参数/返回见签名
- **默认值：** -
- **含义：** 创建目录
- **AI 控制用途：** AI 可通过 syscall 触发/拦截创建目录行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/namei.c:4530
- **相关内核符号：** sys_mkdir

### syscall rmdir (nr=84)

- **路径：** int $84 (common, rmdir)
- **类型：** 系统调用
- **范围：** nr 84；参数/返回见签名
- **默认值：** -
- **含义：** 删除目录
- **AI 控制用途：** AI 可通过 syscall 触发/拦截删除目录行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/namei.c:4644
- **相关内核符号：** sys_rmdir

### syscall creat (nr=85)

- **路径：** int $85 (common, creat)
- **类型：** 系统调用
- **范围：** nr 85；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 creat）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 creat）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/open.c:1553
- **相关内核符号：** sys_creat

### syscall link (nr=86)

- **路径：** int $86 (common, link)
- **类型：** 系统调用
- **范围：** nr 86；参数/返回见签名
- **默认值：** -
- **含义：** 创建硬链接
- **AI 控制用途：** AI 可通过 syscall 触发/拦截创建硬链接行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/namei.c:5081
- **相关内核符号：** sys_link

### syscall unlink (nr=87)

- **路径：** int $87 (common, unlink)
- **类型：** 系统调用
- **范围：** nr 87；参数/返回见签名
- **默认值：** -
- **含义：** 删除文件
- **AI 控制用途：** AI 可通过 syscall 触发/拦截删除文件行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/namei.c:4812
- **相关内核符号：** sys_unlink

### syscall symlink (nr=88)

- **路径：** int $88 (common, symlink)
- **类型：** 系统调用
- **范围：** nr 88；参数/返回见签名
- **默认值：** -
- **含义：** 创建符号链接
- **AI 控制用途：** AI 可通过 syscall 触发/拦截创建符号链接行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/namei.c:4900
- **相关内核符号：** sys_symlink

### syscall readlink (nr=89)

- **路径：** int $89 (common, readlink)
- **类型：** 系统调用
- **范围：** nr 89；参数/返回见签名
- **默认值：** -
- **含义：** 读取符号链接
- **AI 控制用途：** AI 可通过 syscall 触发/拦截读取符号链接行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/stat.c:618
- **相关内核符号：** sys_readlink

### syscall chmod (nr=90)

- **路径：** int $90 (common, chmod)
- **类型：** 系统调用
- **范围：** nr 90；参数/返回见签名
- **默认值：** -
- **含义：** 修改权限
- **AI 控制用途：** AI 可通过 syscall 触发/拦截修改权限行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/open.c:734
- **相关内核符号：** sys_chmod

### syscall fchmod (nr=91)

- **路径：** int $91 (common, fchmod)
- **类型：** 系统调用
- **范围：** nr 91；参数/返回见签名
- **默认值：** -
- **含义：** 修改权限（按 fd）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截修改权限（按 fd）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/open.c:685
- **相关内核符号：** sys_fchmod

### syscall chown (nr=92)

- **路径：** int $92 (common, chown)
- **类型：** 系统调用
- **范围：** nr 92；参数/返回见签名
- **默认值：** -
- **含义：** 修改属主
- **AI 控制用途：** AI 可通过 syscall 触发/拦截修改属主行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/open.c:861
- **相关内核符号：** sys_chown

### syscall fchown (nr=93)

- **路径：** int $93 (common, fchown)
- **类型：** 系统调用
- **范围：** nr 93；参数/返回见签名
- **默认值：** -
- **含义：** 修改属主（按 fd）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截修改属主（按 fd）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/open.c:895
- **相关内核符号：** sys_fchown

### syscall lchown (nr=94)

- **路径：** int $94 (common, lchown)
- **类型：** 系统调用
- **范围：** nr 94；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 lchown）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 lchown）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/open.c:866
- **相关内核符号：** sys_lchown

### syscall umask (nr=95)

- **路径：** int $95 (common, umask)
- **类型：** 系统调用
- **范围：** nr 95；参数/返回见签名
- **默认值：** -
- **含义：** 设置文件创建掩码
- **AI 控制用途：** AI 可通过 syscall 触发/拦截设置文件创建掩码行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sys.c:1960
- **相关内核符号：** sys_umask

### syscall gettimeofday (nr=96)

- **路径：** int $96 (common, gettimeofday)
- **类型：** 系统调用
- **范围：** nr 96；参数/返回见签名
- **默认值：** -
- **含义：** 读取时间
- **AI 控制用途：** AI 可通过 syscall 触发/拦截读取时间行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/time/time.c:140
- **相关内核符号：** sys_gettimeofday

### syscall getrlimit (nr=97)

- **路径：** int $97 (common, getrlimit)
- **类型：** 系统调用
- **范围：** nr 97；参数/返回见签名
- **默认值：** -
- **含义：** 读取资源限制
- **AI 控制用途：** AI 可通过 syscall 触发/拦截读取资源限制行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sys.c:1563
- **相关内核符号：** sys_getrlimit

### syscall getrusage (nr=98)

- **路径：** int $98 (common, getrusage)
- **类型：** 系统调用
- **范围：** nr 98；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 getrusage）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 getrusage）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sys.c:1934
- **相关内核符号：** sys_getrusage

### syscall sysinfo (nr=99)

- **路径：** int $99 (common, sysinfo)
- **类型：** 系统调用
- **范围：** nr 99；参数/返回见签名
- **默认值：** -
- **含义：** 系统信息
- **AI 控制用途：** AI 可通过 syscall 触发/拦截系统信息行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sys.c:2959
- **相关内核符号：** sys_sysinfo

### syscall times (nr=100)

- **路径：** int $100 (common, times)
- **类型：** 系统调用
- **范围：** nr 100；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 times）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 times）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sys.c:1064
- **相关内核符号：** sys_times

### syscall ptrace (nr=101)

- **路径：** int $101 (64, ptrace)
- **类型：** 系统调用
- **范围：** nr 101；参数/返回见签名
- **默认值：** -
- **含义：** 进程跟踪
- **AI 控制用途：** AI 可通过 syscall 触发/拦截进程跟踪行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/ptrace.c:1397
- **相关内核符号：** sys_ptrace

### syscall getuid (nr=102)

- **路径：** int $102 (common, getuid)
- **类型：** 系统调用
- **范围：** nr 102；参数/返回见签名
- **默认值：** -
- **含义：** 读取 UID
- **AI 控制用途：** AI 可通过 syscall 触发/拦截读取 UID行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** sys_getuid

### syscall syslog (nr=103)

- **路径：** int $103 (common, syslog)
- **类型：** 系统调用
- **范围：** nr 103；参数/返回见签名
- **默认值：** -
- **含义：** 内核日志接口
- **AI 控制用途：** AI 可通过 syscall 触发/拦截内核日志接口行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/printk/printk.c:1851
- **相关内核符号：** sys_syslog

### syscall getgid (nr=104)

- **路径：** int $104 (common, getgid)
- **类型：** 系统调用
- **范围：** nr 104；参数/返回见签名
- **默认值：** -
- **含义：** 读取 GID
- **AI 控制用途：** AI 可通过 syscall 触发/拦截读取 GID行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** sys_getgid

### syscall setuid (nr=105)

- **路径：** int $105 (common, setuid)
- **类型：** 系统调用
- **范围：** nr 105；参数/返回见签名
- **默认值：** -
- **含义：** 设置 UID
- **AI 控制用途：** AI 可通过 syscall 触发/拦截设置 UID行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sys.c:698
- **相关内核符号：** sys_setuid

### syscall setgid (nr=106)

- **路径：** int $106 (common, setgid)
- **类型：** 系统调用
- **范围：** nr 106；参数/返回见签名
- **默认值：** -
- **含义：** 设置 GID
- **AI 控制用途：** AI 可通过 syscall 触发/拦截设置 GID行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sys.c:515
- **相关内核符号：** sys_setgid

### syscall geteuid (nr=107)

- **路径：** int $107 (common, geteuid)
- **类型：** 系统调用
- **范围：** nr 107；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 geteuid）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 geteuid）行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** sys_geteuid

### syscall getegid (nr=108)

- **路径：** int $108 (common, getegid)
- **类型：** 系统调用
- **范围：** nr 108；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 getegid）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 getegid）行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** sys_getegid

### syscall setpgid (nr=109)

- **路径：** int $109 (common, setpgid)
- **类型：** 系统调用
- **范围：** nr 109；参数/返回见签名
- **默认值：** -
- **含义：** 设置进程组
- **AI 控制用途：** AI 可通过 syscall 触发/拦截设置进程组行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sys.c:1114
- **相关内核符号：** sys_setpgid

### syscall getppid (nr=110)

- **路径：** int $110 (common, getppid)
- **类型：** 系统调用
- **范围：** nr 110；参数/返回见签名
- **默认值：** -
- **含义：** 获取父进程 PID
- **AI 控制用途：** AI 可通过 syscall 触发/拦截获取父进程 PID行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** sys_getppid

### syscall getpgrp (nr=111)

- **路径：** int $111 (common, getpgrp)
- **类型：** 系统调用
- **范围：** nr 111；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 getpgrp）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 getpgrp）行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** sys_getpgrp

### syscall setsid (nr=112)

- **路径：** int $112 (common, setsid)
- **类型：** 系统调用
- **范围：** nr 112；参数/返回见签名
- **默认值：** -
- **含义：** 创建新会话
- **AI 控制用途：** AI 可通过 syscall 触发/拦截创建新会话行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** sys_setsid

### syscall setreuid (nr=113)

- **路径：** int $113 (common, setreuid)
- **类型：** 系统调用
- **范围：** nr 113；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 setreuid）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 setreuid）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sys.c:635
- **相关内核符号：** sys_setreuid

### syscall setregid (nr=114)

- **路径：** int $114 (common, setregid)
- **类型：** 系统调用
- **范围：** nr 114；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 setregid）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 setregid）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sys.c:469
- **相关内核符号：** sys_setregid

### syscall getgroups (nr=115)

- **路径：** int $115 (common, getgroups)
- **类型：** 系统调用
- **范围：** nr 115；参数/返回见签名
- **默认值：** -
- **含义：** 读取组列表
- **AI 控制用途：** AI 可通过 syscall 触发/拦截读取组列表行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/groups.c:161
- **相关内核符号：** sys_getgroups

### syscall setgroups (nr=116)

- **路径：** int $116 (common, setgroups)
- **类型：** 系统调用
- **范围：** nr 116；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 setgroups）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 setgroups）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/groups.c:198
- **相关内核符号：** sys_setgroups

### syscall setresuid (nr=117)

- **路径：** int $117 (common, setresuid)
- **类型：** 系统调用
- **范围：** nr 117；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 setresuid）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 setresuid）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sys.c:783
- **相关内核符号：** sys_setresuid

### syscall getresuid (nr=118)

- **路径：** int $118 (common, getresuid)
- **类型：** 系统调用
- **范围：** nr 118；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 getresuid）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 getresuid）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sys.c:788
- **相关内核符号：** sys_getresuid

### syscall setresgid (nr=119)

- **路径：** int $119 (common, setresgid)
- **类型：** 系统调用
- **范围：** nr 119；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 setresgid）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 setresgid）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sys.c:872
- **相关内核符号：** sys_setresgid

### syscall getresgid (nr=120)

- **路径：** int $120 (common, getresgid)
- **类型：** 系统调用
- **范围：** nr 120；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 getresgid）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 getresgid）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sys.c:877
- **相关内核符号：** sys_getresgid

### syscall getpgid (nr=121)

- **路径：** int $121 (common, getpgid)
- **类型：** 系统调用
- **范围：** nr 121；参数/返回见签名
- **默认值：** -
- **含义：** 读取进程组
- **AI 控制用途：** AI 可通过 syscall 触发/拦截读取进程组行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sys.c:1215
- **相关内核符号：** sys_getpgid

### syscall setfsuid (nr=122)

- **路径：** int $122 (common, setfsuid)
- **类型：** 系统调用
- **范围：** nr 122；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 setfsuid）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 setfsuid）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sys.c:940
- **相关内核符号：** sys_setfsuid

### syscall setfsgid (nr=123)

- **路径：** int $123 (common, setfsgid)
- **类型：** 系统调用
- **范围：** nr 123；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 setfsgid）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 setfsgid）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sys.c:984
- **相关内核符号：** sys_setfsgid

### syscall getsid (nr=124)

- **路径：** int $124 (common, getsid)
- **类型：** 系统调用
- **范围：** nr 124；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 getsid）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 getsid）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sys.c:1229
- **相关内核符号：** sys_getsid

### syscall capget (nr=125)

- **路径：** int $125 (common, capget)
- **类型：** 系统调用
- **范围：** nr 125；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 capget）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 capget）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/capability.c:137
- **相关内核符号：** sys_capget

### syscall capset (nr=126)

- **路径：** int $126 (common, capset)
- **类型：** 系统调用
- **范围：** nr 126；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 capset）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 capset）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/capability.c:216
- **相关内核符号：** sys_capset

### syscall rt_sigpending (nr=127)

- **路径：** int $127 (64, rt_sigpending)
- **类型：** 系统调用
- **范围：** nr 127；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 rt_sigpending）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 rt_sigpending）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/signal.c:3470
- **相关内核符号：** sys_rt_sigpending

### syscall rt_sigtimedwait (nr=128)

- **路径：** int $128 (64, rt_sigtimedwait)
- **类型：** 系统调用
- **范围：** nr 128；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 rt_sigtimedwait）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 rt_sigtimedwait）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/signal.c:3884
- **相关内核符号：** sys_rt_sigtimedwait

### syscall rt_sigqueueinfo (nr=129)

- **路径：** int $129 (64, rt_sigqueueinfo)
- **类型：** 系统调用
- **范围：** nr 129；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 rt_sigqueueinfo）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 rt_sigqueueinfo）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/signal.c:4291
- **相关内核符号：** sys_rt_sigqueueinfo

### syscall rt_sigsuspend (nr=130)

- **路径：** int $130 (common, rt_sigsuspend)
- **类型：** 系统调用
- **范围：** nr 130；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 rt_sigsuspend）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 rt_sigsuspend）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/signal.c:4932
- **相关内核符号：** sys_rt_sigsuspend

### syscall sigaltstack (nr=131)

- **路径：** int $131 (64, sigaltstack)
- **类型：** 系统调用
- **范围：** nr 131；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 sigaltstack）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 sigaltstack）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/signal.c:4526
- **相关内核符号：** sys_sigaltstack

### syscall utime (nr=132)

- **路径：** int $132 (common, utime)
- **类型：** 系统调用
- **范围：** nr 132；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 utime）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 utime）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/utimes.c:210
- **相关内核符号：** sys_utime

### syscall mknod (nr=133)

- **路径：** int $133 (common, mknod)
- **类型：** 系统调用
- **范围：** nr 133；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 mknod）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 mknod）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/namei.c:4422
- **相关内核符号：** sys_mknod

### syscall uselib (nr=134)

- **路径：** int $134 (64, uselib)
- **类型：** 系统调用
- **范围：** nr 134；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 uselib）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 uselib）行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** 

### syscall personality (nr=135)

- **路径：** int $135 (common, personality)
- **类型：** 系统调用
- **范围：** nr 135；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 personality）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 personality）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/exec_domain.c:38
- **相关内核符号：** sys_personality

### syscall ustat (nr=136)

- **路径：** int $136 (common, ustat)
- **类型：** 系统调用
- **范围：** nr 136；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 ustat）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 ustat）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/statfs.c:246
- **相关内核符号：** sys_ustat

### syscall statfs (nr=137)

- **路径：** int $137 (common, statfs)
- **类型：** 系统调用
- **范围：** nr 137；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 statfs）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 statfs）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/statfs.c:190
- **相关内核符号：** sys_statfs

### syscall fstatfs (nr=138)

- **路径：** int $138 (common, fstatfs)
- **类型：** 系统调用
- **范围：** nr 138；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 fstatfs）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 fstatfs）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/statfs.c:211
- **相关内核符号：** sys_fstatfs

### syscall sysfs (nr=139)

- **路径：** int $139 (common, sysfs)
- **类型：** 系统调用
- **范围：** nr 139；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 sysfs）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 sysfs）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/filesystems.c:195
- **相关内核符号：** sys_sysfs

### syscall getpriority (nr=140)

- **路径：** int $140 (common, getpriority)
- **类型：** 系统调用
- **范围：** nr 140；参数/返回见签名
- **默认值：** -
- **含义：** 读取进程优先级
- **AI 控制用途：** AI 可通过 syscall 触发/拦截读取进程优先级行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sys.c:329
- **相关内核符号：** sys_getpriority

### syscall setpriority (nr=141)

- **路径：** int $141 (common, setpriority)
- **类型：** 系统调用
- **范围：** nr 141；参数/返回见签名
- **默认值：** -
- **含义：** 设置进程优先级
- **AI 控制用途：** AI 可通过 syscall 触发/拦截设置进程优先级行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sys.c:259
- **相关内核符号：** sys_setpriority

### syscall sched_setparam (nr=142)

- **路径：** int $142 (common, sched_setparam)
- **类型：** 系统调用
- **范围：** nr 142；参数/返回见签名
- **默认值：** -
- **含义：** 设置调度参数
- **AI 控制用途：** AI 可通过 syscall 触发/拦截设置调度参数行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sched/syscalls.c:981
- **相关内核符号：** sys_sched_setparam

### syscall sched_getparam (nr=143)

- **路径：** int $143 (common, sched_getparam)
- **类型：** 系统调用
- **范围：** nr 143；参数/返回见签名
- **默认值：** -
- **含义：** 读取调度参数
- **AI 控制用途：** AI 可通过 syscall 触发/拦截读取调度参数行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sched/syscalls.c:1057
- **相关内核符号：** sys_sched_getparam

### syscall sched_setscheduler (nr=144)

- **路径：** int $144 (common, sched_setscheduler)
- **类型：** 系统调用
- **范围：** nr 144；参数/返回见签名
- **默认值：** -
- **含义：** 设置调度策略
- **AI 控制用途：** AI 可通过 syscall 触发/拦截设置调度策略行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sched/syscalls.c:966
- **相关内核符号：** sys_sched_setscheduler

### syscall sched_getscheduler (nr=145)

- **路径：** int $145 (common, sched_getscheduler)
- **类型：** 系统调用
- **范围：** nr 145；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 sched_getscheduler）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 sched_getscheduler）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sched/syscalls.c:1027
- **相关内核符号：** sys_sched_getscheduler

### syscall sched_get_priority_max (nr=146)

- **路径：** int $146 (common, sched_get_priority_max)
- **类型：** 系统调用
- **范围：** nr 146；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 sched_get_priority_max）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 sched_get_priority_max）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sched/syscalls.c:1523
- **相关内核符号：** sys_sched_get_priority_max

### syscall sched_get_priority_min (nr=147)

- **路径：** int $147 (common, sched_get_priority_min)
- **类型：** 系统调用
- **范围：** nr 147；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 sched_get_priority_min）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 sched_get_priority_min）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sched/syscalls.c:1551
- **相关内核符号：** sys_sched_get_priority_min

### syscall sched_rr_get_interval (nr=148)

- **路径：** int $148 (common, sched_rr_get_interval)
- **类型：** 系统调用
- **范围：** nr 148；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 sched_rr_get_interval）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 sched_rr_get_interval）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sched/syscalls.c:1609
- **相关内核符号：** sys_sched_rr_get_interval

### syscall mlock (nr=149)

- **路径：** int $149 (common, mlock)
- **类型：** 系统调用
- **范围：** nr 149；参数/返回见签名
- **默认值：** -
- **含义：** 锁页
- **AI 控制用途：** AI 可通过 syscall 触发/拦截锁页行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/mlock.c:661
- **相关内核符号：** sys_mlock

### syscall munlock (nr=150)

- **路径：** int $150 (common, munlock)
- **类型：** 系统调用
- **范围：** nr 150；参数/返回见签名
- **默认值：** -
- **含义：** 解锁页
- **AI 控制用途：** AI 可通过 syscall 触发/拦截解锁页行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/mlock.c:679
- **相关内核符号：** sys_munlock

### syscall mlockall (nr=151)

- **路径：** int $151 (common, mlockall)
- **类型：** 系统调用
- **范围：** nr 151；参数/返回见签名
- **默认值：** -
- **含义：** 锁定全部内存
- **AI 控制用途：** AI 可通过 syscall 触发/拦截锁定全部内存行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/mlock.c:747
- **相关内核符号：** sys_mlockall

### syscall munlockall (nr=152)

- **路径：** int $152 (common, munlockall)
- **类型：** 系统调用
- **范围：** nr 152；参数/返回见签名
- **默认值：** -
- **含义：** 解锁全部内存
- **AI 控制用途：** AI 可通过 syscall 触发/拦截解锁全部内存行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** sys_munlockall

### syscall vhangup (nr=153)

- **路径：** int $153 (common, vhangup)
- **类型：** 系统调用
- **范围：** nr 153；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 vhangup）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 vhangup）行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** sys_vhangup

### syscall modify_ldt (nr=154)

- **路径：** int $154 (common, modify_ldt)
- **类型：** 系统调用
- **范围：** nr 154；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 modify_ldt）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 modify_ldt）行为（进程/文件/内存/网络/调度）
- **相关源码：** arch/x86/kernel/ldt.c:667
- **相关内核符号：** sys_modify_ldt

### syscall pivot_root (nr=155)

- **路径：** int $155 (common, pivot_root)
- **类型：** 系统调用
- **范围：** nr 155；参数/返回见签名
- **默认值：** -
- **含义：** 切换根/挂载点
- **AI 控制用途：** AI 可通过 syscall 触发/拦截切换根/挂载点行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/namespace.c:4565
- **相关内核符号：** sys_pivot_root

### syscall _sysctl (nr=156)

- **路径：** int $156 (64, _sysctl)
- **类型：** 系统调用
- **范围：** nr 156；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 _sysctl）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 _sysctl）行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** sys_ni_syscall

### syscall prctl (nr=157)

- **路径：** int $157 (common, prctl)
- **类型：** 系统调用
- **范围：** nr 157；参数/返回见签名
- **默认值：** -
- **含义：** 进程控制
- **AI 控制用途：** AI 可通过 syscall 触发/拦截进程控制行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sys.c:2518
- **相关内核符号：** sys_prctl

### syscall arch_prctl (nr=158)

- **路径：** int $158 (common, arch_prctl)
- **类型：** 系统调用
- **范围：** nr 158；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 arch_prctl）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 arch_prctl）行为（进程/文件/内存/网络/调度）
- **相关源码：** arch/x86/kernel/process.c:1063
- **相关内核符号：** sys_arch_prctl

### syscall adjtimex (nr=159)

- **路径：** int $159 (common, adjtimex)
- **类型：** 系统调用
- **范围：** nr 159；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 adjtimex）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 adjtimex）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/time/time.c:269
- **相关内核符号：** sys_adjtimex

### syscall setrlimit (nr=160)

- **路径：** int $160 (common, setrlimit)
- **类型：** 系统调用
- **范围：** nr 160；参数/返回见签名
- **默认值：** -
- **含义：** 设置资源限制
- **AI 控制用途：** AI 可通过 syscall 触发/拦截设置资源限制行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sys.c:1577
- **相关内核符号：** sys_setrlimit

### syscall chroot (nr=161)

- **路径：** int $161 (common, chroot)
- **类型：** 系统调用
- **范围：** nr 161；参数/返回见签名
- **默认值：** -
- **含义：** 切换根目录
- **AI 控制用途：** AI 可通过 syscall 触发/拦截切换根目录行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/open.c:602
- **相关内核符号：** sys_chroot

### syscall sync (nr=162)

- **路径：** int $162 (common, sync)
- **类型：** 系统调用
- **范围：** nr 162；参数/返回见签名
- **默认值：** -
- **含义：** 全局刷盘
- **AI 控制用途：** AI 可通过 syscall 触发/拦截全局刷盘行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** sys_sync

### syscall acct (nr=163)

- **路径：** int $163 (common, acct)
- **类型：** 系统调用
- **范围：** nr 163；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 acct）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 acct）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/acct.c:295
- **相关内核符号：** sys_acct

### syscall settimeofday (nr=164)

- **路径：** int $164 (common, settimeofday)
- **类型：** 系统调用
- **范围：** nr 164；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 settimeofday）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 settimeofday）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/time/time.c:199
- **相关内核符号：** sys_settimeofday

### syscall mount (nr=165)

- **路径：** int $165 (common, mount)
- **类型：** 系统调用
- **范围：** nr 165；参数/返回见签名
- **默认值：** -
- **含义：** 挂载文件系统
- **AI 控制用途：** AI 可通过 syscall 触发/拦截挂载文件系统行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/namespace.c:4230
- **相关内核符号：** sys_mount

### syscall umount2 (nr=166)

- **路径：** int $166 (common, umount2)
- **类型：** 系统调用
- **范围：** nr 166；参数/返回见签名
- **默认值：** -
- **含义：** 卸载文件系统
- **AI 控制用途：** AI 可通过 syscall 触发/拦截卸载文件系统行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** sys_umount

### syscall swapon (nr=167)

- **路径：** int $167 (common, swapon)
- **类型：** 系统调用
- **范围：** nr 167；参数/返回见签名
- **默认值：** -
- **含义：** 启用交换设备
- **AI 控制用途：** AI 可通过 syscall 触发/拦截启用交换设备行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/swapfile.c:3455
- **相关内核符号：** sys_swapon

### syscall swapoff (nr=168)

- **路径：** int $168 (common, swapoff)
- **类型：** 系统调用
- **范围：** nr 168；参数/返回见签名
- **默认值：** -
- **含义：** 停用交换设备
- **AI 控制用途：** AI 可通过 syscall 触发/拦截停用交换设备行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/swapfile.c:2880
- **相关内核符号：** sys_swapoff

### syscall reboot (nr=169)

- **路径：** int $169 (common, reboot)
- **类型：** 系统调用
- **范围：** nr 169；参数/返回见签名
- **默认值：** -
- **含义：** 重启
- **AI 控制用途：** AI 可通过 syscall 触发/拦截重启行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/reboot.c:728
- **相关内核符号：** sys_reboot

### syscall sethostname (nr=170)

- **路径：** int $170 (common, sethostname)
- **类型：** 系统调用
- **范围：** nr 170；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 sethostname）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 sethostname）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sys.c:1419
- **相关内核符号：** sys_sethostname

### syscall setdomainname (nr=171)

- **路径：** int $171 (common, setdomainname)
- **类型：** 系统调用
- **范围：** nr 171；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 setdomainname）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 setdomainname）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sys.c:1473
- **相关内核符号：** sys_setdomainname

### syscall iopl (nr=172)

- **路径：** int $172 (common, iopl)
- **类型：** 系统调用
- **范围：** nr 172；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 iopl）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 iopl）行为（进程/文件/内存/网络/调度）
- **相关源码：** arch/x86/kernel/ioport.c:179
- **相关内核符号：** sys_iopl

### syscall ioperm (nr=173)

- **路径：** int $173 (common, ioperm)
- **类型：** 系统调用
- **范围：** nr 173；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 ioperm）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 ioperm）行为（进程/文件/内存/网络/调度）
- **相关源码：** arch/x86/kernel/ioport.c:158
- **相关内核符号：** sys_ioperm

### syscall create_module (nr=174)

- **路径：** int $174 (64, create_module)
- **类型：** 系统调用
- **范围：** nr 174；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 create_module）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 create_module）行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** 

### syscall init_module (nr=175)

- **路径：** int $175 (common, init_module)
- **类型：** 系统调用
- **范围：** nr 175；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 init_module）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 init_module）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/module/main.c:3583
- **相关内核符号：** sys_init_module

### syscall delete_module (nr=176)

- **路径：** int $176 (common, delete_module)
- **类型：** 系统调用
- **范围：** nr 176；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 delete_module）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 delete_module）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/module/main.c:779
- **相关内核符号：** sys_delete_module

### syscall get_kernel_syms (nr=177)

- **路径：** int $177 (64, get_kernel_syms)
- **类型：** 系统调用
- **范围：** nr 177；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 get_kernel_syms）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 get_kernel_syms）行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** 

### syscall query_module (nr=178)

- **路径：** int $178 (64, query_module)
- **类型：** 系统调用
- **范围：** nr 178；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 query_module）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 query_module）行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** 

### syscall quotactl (nr=179)

- **路径：** int $179 (common, quotactl)
- **类型：** 系统调用
- **范围：** nr 179；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 quotactl）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 quotactl）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/quota/quota.c:918
- **相关内核符号：** sys_quotactl

### syscall nfsservctl (nr=180)

- **路径：** int $180 (64, nfsservctl)
- **类型：** 系统调用
- **范围：** nr 180；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 nfsservctl）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 nfsservctl）行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** 

### syscall getpmsg (nr=181)

- **路径：** int $181 (common, getpmsg)
- **类型：** 系统调用
- **范围：** nr 181；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 getpmsg）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 getpmsg）行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** 

### syscall putpmsg (nr=182)

- **路径：** int $182 (common, putpmsg)
- **类型：** 系统调用
- **范围：** nr 182；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 putpmsg）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 putpmsg）行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** 

### syscall afs_syscall (nr=183)

- **路径：** int $183 (common, afs_syscall)
- **类型：** 系统调用
- **范围：** nr 183；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 afs_syscall）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 afs_syscall）行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** 

### syscall tuxcall (nr=184)

- **路径：** int $184 (common, tuxcall)
- **类型：** 系统调用
- **范围：** nr 184；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 tuxcall）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 tuxcall）行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** 

### syscall security (nr=185)

- **路径：** int $185 (common, security)
- **类型：** 系统调用
- **范围：** nr 185；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 security）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 security）行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** 

### syscall gettid (nr=186)

- **路径：** int $186 (common, gettid)
- **类型：** 系统调用
- **范围：** nr 186；参数/返回见签名
- **默认值：** -
- **含义：** 获取线程 TID
- **AI 控制用途：** AI 可通过 syscall 触发/拦截获取线程 TID行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** sys_gettid

### syscall readahead (nr=187)

- **路径：** int $187 (common, readahead)
- **类型：** 系统调用
- **范围：** nr 187；参数/返回见签名
- **默认值：** -
- **含义：** 预读
- **AI 控制用途：** AI 可通过 syscall 触发/拦截预读行为（进程/文件/内存/网络/调度）
- **相关源码：** arch/sparc/kernel/sys_sparc32.c:202
- **相关内核符号：** sys_readahead

### syscall setxattr (nr=188)

- **路径：** int $188 (common, setxattr)
- **类型：** 系统调用
- **范围：** nr 188；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 setxattr）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 setxattr）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/xattr.c:743
- **相关内核符号：** sys_setxattr

### syscall lsetxattr (nr=189)

- **路径：** int $189 (common, lsetxattr)
- **类型：** 系统调用
- **范围：** nr 189；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 lsetxattr）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 lsetxattr）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/xattr.c:750
- **相关内核符号：** sys_lsetxattr

### syscall fsetxattr (nr=190)

- **路径：** int $190 (common, fsetxattr)
- **类型：** 系统调用
- **范围：** nr 190；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 fsetxattr）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 fsetxattr）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/xattr.c:758
- **相关内核符号：** sys_fsetxattr

### syscall getxattr (nr=191)

- **路径：** int $191 (common, getxattr)
- **类型：** 系统调用
- **范围：** nr 191；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 getxattr）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 getxattr）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/xattr.c:888
- **相关内核符号：** sys_getxattr

### syscall lgetxattr (nr=192)

- **路径：** int $192 (common, lgetxattr)
- **类型：** 系统调用
- **范围：** nr 192；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 lgetxattr）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 lgetxattr）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/xattr.c:894
- **相关内核符号：** sys_lgetxattr

### syscall fgetxattr (nr=193)

- **路径：** int $193 (common, fgetxattr)
- **类型：** 系统调用
- **范围：** nr 193；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 fgetxattr）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 fgetxattr）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/xattr.c:901
- **相关内核符号：** sys_fgetxattr

### syscall listxattr (nr=194)

- **路径：** int $194 (common, listxattr)
- **类型：** 系统调用
- **范围：** nr 194；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 listxattr）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 listxattr）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/xattr.c:998
- **相关内核符号：** sys_listxattr

### syscall llistxattr (nr=195)

- **路径：** int $195 (common, llistxattr)
- **类型：** 系统调用
- **范围：** nr 195；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 llistxattr）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 llistxattr）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/xattr.c:1004
- **相关内核符号：** sys_llistxattr

### syscall flistxattr (nr=196)

- **路径：** int $196 (common, flistxattr)
- **类型：** 系统调用
- **范围：** nr 196；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 flistxattr）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 flistxattr）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/xattr.c:1010
- **相关内核符号：** sys_flistxattr

### syscall removexattr (nr=197)

- **路径：** int $197 (common, removexattr)
- **类型：** 系统调用
- **范围：** nr 197；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 removexattr）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 removexattr）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/xattr.c:1097
- **相关内核符号：** sys_removexattr

### syscall lremovexattr (nr=198)

- **路径：** int $198 (common, lremovexattr)
- **类型：** 系统调用
- **范围：** nr 198；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 lremovexattr）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 lremovexattr）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/xattr.c:1103
- **相关内核符号：** sys_lremovexattr

### syscall fremovexattr (nr=199)

- **路径：** int $199 (common, fremovexattr)
- **类型：** 系统调用
- **范围：** nr 199；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 fremovexattr）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 fremovexattr）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/xattr.c:1109
- **相关内核符号：** sys_fremovexattr

### syscall tkill (nr=200)

- **路径：** int $200 (common, tkill)
- **类型：** 系统调用
- **范围：** nr 200；参数/返回见签名
- **默认值：** -
- **含义：** 向线程发送信号
- **AI 控制用途：** AI 可通过 syscall 触发/拦截向线程发送信号行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/signal.c:4263
- **相关内核符号：** sys_tkill

### syscall time (nr=201)

- **路径：** int $201 (common, time)
- **类型：** 系统调用
- **范围：** nr 201；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 time）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 time）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/time/time.c:62
- **相关内核符号：** sys_time

### syscall futex (nr=202)

- **路径：** int $202 (common, futex)
- **类型：** 系统调用
- **范围：** nr 202；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 futex）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 futex）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/futex/syscalls.c:188
- **相关内核符号：** sys_futex

### syscall sched_setaffinity (nr=203)

- **路径：** int $203 (common, sched_setaffinity)
- **类型：** 系统调用
- **范围：** nr 203；参数/返回见签名
- **默认值：** -
- **含义：** 设置 CPU 亲和
- **AI 控制用途：** AI 可通过 syscall 触发/拦截设置 CPU 亲和行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/compat.c:124
- **相关内核符号：** sys_sched_setaffinity

### syscall sched_getaffinity (nr=204)

- **路径：** int $204 (common, sched_getaffinity)
- **类型：** 系统调用
- **范围：** nr 204；参数/返回见签名
- **默认值：** -
- **含义：** 读取 CPU 亲和
- **AI 控制用途：** AI 可通过 syscall 触发/拦截读取 CPU 亲和行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/compat.c:144
- **相关内核符号：** sys_sched_getaffinity

### syscall set_thread_area (nr=205)

- **路径：** int $205 (64, set_thread_area)
- **类型：** 系统调用
- **范围：** nr 205；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 set_thread_area）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 set_thread_area）行为（进程/文件/内存/网络/调度）
- **相关源码：** arch/csky/kernel/syscall.c:6
- **相关内核符号：** 

### syscall io_setup (nr=206)

- **路径：** int $206 (64, io_setup)
- **类型：** 系统调用
- **范围：** nr 206；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 io_setup）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 io_setup）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/aio.c:1386
- **相关内核符号：** sys_io_setup

### syscall io_destroy (nr=207)

- **路径：** int $207 (common, io_destroy)
- **类型：** 系统调用
- **范围：** nr 207；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 io_destroy）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 io_destroy）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/aio.c:1455
- **相关内核符号：** sys_io_destroy

### syscall io_getevents (nr=208)

- **路径：** int $208 (common, io_getevents)
- **类型：** 系统调用
- **范围：** nr 208；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 io_getevents）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 io_getevents）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/aio.c:2274
- **相关内核符号：** sys_io_getevents

### syscall io_submit (nr=209)

- **路径：** int $209 (64, io_submit)
- **类型：** 系统调用
- **范围：** nr 209；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 io_submit）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 io_submit）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/aio.c:2105
- **相关内核符号：** sys_io_submit

### syscall io_cancel (nr=210)

- **路径：** int $210 (common, io_cancel)
- **类型：** 系统调用
- **范围：** nr 210；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 io_cancel）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 io_cancel）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/aio.c:2199
- **相关内核符号：** sys_io_cancel

### syscall get_thread_area (nr=211)

- **路径：** int $211 (64, get_thread_area)
- **类型：** 系统调用
- **范围：** nr 211；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 get_thread_area）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 get_thread_area）行为（进程/文件/内存/网络/调度）
- **相关源码：** arch/x86/kernel/tls.c:238
- **相关内核符号：** 

### syscall lookup_dcookie (nr=212)

- **路径：** int $212 (common, lookup_dcookie)
- **类型：** 系统调用
- **范围：** nr 212；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 lookup_dcookie）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 lookup_dcookie）行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** 

### syscall epoll_create (nr=213)

- **路径：** int $213 (common, epoll_create)
- **类型：** 系统调用
- **范围：** nr 213；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 epoll_create）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 epoll_create）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/eventpoll.c:2256
- **相关内核符号：** sys_epoll_create

### syscall epoll_ctl_old (nr=214)

- **路径：** int $214 (64, epoll_ctl_old)
- **类型：** 系统调用
- **范围：** nr 214；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 epoll_ctl_old）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 epoll_ctl_old）行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** 

### syscall epoll_wait_old (nr=215)

- **路径：** int $215 (64, epoll_wait_old)
- **类型：** 系统调用
- **范围：** nr 215；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 epoll_wait_old）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 epoll_wait_old）行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** 

### syscall remap_file_pages (nr=216)

- **路径：** int $216 (common, remap_file_pages)
- **类型：** 系统调用
- **范围：** nr 216；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 remap_file_pages）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 remap_file_pages）行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/mmap.c:1087
- **相关内核符号：** sys_remap_file_pages

### syscall getdents64 (nr=217)

- **路径：** int $217 (common, getdents64)
- **类型：** 系统调用
- **范围：** nr 217；参数/返回见签名
- **默认值：** -
- **含义：** 读取目录项
- **AI 控制用途：** AI 可通过 syscall 触发/拦截读取目录项行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/readdir.c:397
- **相关内核符号：** sys_getdents64

### syscall set_tid_address (nr=218)

- **路径：** int $218 (common, set_tid_address)
- **类型：** 系统调用
- **范围：** nr 218；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 set_tid_address）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 set_tid_address）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/fork.c:1745
- **相关内核符号：** sys_set_tid_address

### syscall restart_syscall (nr=219)

- **路径：** int $219 (common, restart_syscall)
- **类型：** 系统调用
- **范围：** nr 219；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 restart_syscall）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 restart_syscall）行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** sys_restart_syscall

### syscall semtimedop (nr=220)

- **路径：** int $220 (common, semtimedop)
- **类型：** 系统调用
- **范围：** nr 220；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 semtimedop）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 semtimedop）行为（进程/文件/内存/网络/调度）
- **相关源码：** ipc/sem.c:2268
- **相关内核符号：** sys_semtimedop

### syscall fadvise64 (nr=221)

- **路径：** int $221 (common, fadvise64)
- **类型：** 系统调用
- **范围：** nr 221；参数/返回见签名
- **默认值：** -
- **含义：** 文件访问模式建议
- **AI 控制用途：** AI 可通过 syscall 触发/拦截文件访问模式建议行为（进程/文件/内存/网络/调度）
- **相关源码：** arch/sparc/kernel/sys_sparc32.c:208
- **相关内核符号：** sys_fadvise64

### syscall timer_create (nr=222)

- **路径：** int $222 (64, timer_create)
- **类型：** 系统调用
- **范围：** nr 222；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 timer_create）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 timer_create）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/time/posix-timers.c:573
- **相关内核符号：** sys_timer_create

### syscall timer_settime (nr=223)

- **路径：** int $223 (common, timer_settime)
- **类型：** 系统调用
- **范围：** nr 223；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 timer_settime）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 timer_settime）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/time/posix-timers.c:954
- **相关内核符号：** sys_timer_settime

### syscall timer_gettime (nr=224)

- **路径：** int $224 (common, timer_gettime)
- **类型：** 系统调用
- **范围：** nr 224；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 timer_gettime）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 timer_gettime）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/time/posix-timers.c:751
- **相关内核符号：** sys_timer_gettime

### syscall timer_getoverrun (nr=225)

- **路径：** int $225 (common, timer_getoverrun)
- **类型：** 系统调用
- **范围：** nr 225；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 timer_getoverrun）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 timer_getoverrun）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/time/posix-timers.c:799
- **相关内核符号：** sys_timer_getoverrun

### syscall timer_delete (nr=226)

- **路径：** int $226 (common, timer_delete)
- **类型：** 系统调用
- **范围：** nr 226；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 timer_delete）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 timer_delete）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/time/posix-timers.c:1059
- **相关内核符号：** sys_timer_delete

### syscall clock_settime (nr=227)

- **路径：** int $227 (common, clock_settime)
- **类型：** 系统调用
- **范围：** nr 227；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 clock_settime）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 clock_settime）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/time/posix-stubs.c:26
- **相关内核符号：** sys_clock_settime

### syscall clock_gettime (nr=228)

- **路径：** int $228 (common, clock_gettime)
- **类型：** 系统调用
- **范围：** nr 228；参数/返回见签名
- **默认值：** -
- **含义：** 读取时钟
- **AI 控制用途：** AI 可通过 syscall 触发/拦截读取时钟行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/time/posix-stubs.c:60
- **相关内核符号：** sys_clock_gettime

### syscall clock_getres (nr=229)

- **路径：** int $229 (common, clock_getres)
- **类型：** 系统调用
- **范围：** nr 229；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 clock_getres）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 clock_getres）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/time/posix-stubs.c:75
- **相关内核符号：** sys_clock_getres

### syscall clock_nanosleep (nr=230)

- **路径：** int $230 (common, clock_nanosleep)
- **类型：** 系统调用
- **范围：** nr 230；参数/返回见签名
- **默认值：** -
- **含义：** 时钟睡眠
- **AI 控制用途：** AI 可通过 syscall 触发/拦截时钟睡眠行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/time/posix-stubs.c:94
- **相关内核符号：** sys_clock_nanosleep

### syscall exit_group (nr=231)

- **路径：** int $231 (common, exit_group)
- **类型：** 系统调用
- **范围：** nr 231；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 exit_group）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 exit_group）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/exit.c:1152
- **相关内核符号：** sys_exit_group

### syscall epoll_wait (nr=232)

- **路径：** int $232 (common, epoll_wait)
- **类型：** 系统调用
- **范围：** nr 232；参数/返回见签名
- **默认值：** -
- **含义：** 等待 epoll 事件
- **AI 控制用途：** AI 可通过 syscall 触发/拦截等待 epoll 事件行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/eventpoll.c:2535
- **相关内核符号：** sys_epoll_wait

### syscall epoll_ctl (nr=233)

- **路径：** int $233 (common, epoll_ctl)
- **类型：** 系统调用
- **范围：** nr 233；参数/返回见签名
- **默认值：** -
- **含义：** 控制 epoll 事件
- **AI 控制用途：** AI 可通过 syscall 触发/拦截控制 epoll 事件行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/eventpoll.c:2442
- **相关内核符号：** sys_epoll_ctl

### syscall tgkill (nr=234)

- **路径：** int $234 (common, tgkill)
- **类型：** 系统调用
- **范围：** nr 234；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 tgkill）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 tgkill）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/signal.c:4247
- **相关内核符号：** sys_tgkill

### syscall utimes (nr=235)

- **路径：** int $235 (common, utimes)
- **类型：** 系统调用
- **范围：** nr 235；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 utimes）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 utimes）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/utimes.c:204
- **相关内核符号：** sys_utimes

### syscall vserver (nr=236)

- **路径：** int $236 (64, vserver)
- **类型：** 系统调用
- **范围：** nr 236；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 vserver）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 vserver）行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** 

### syscall mbind (nr=237)

- **路径：** int $237 (common, mbind)
- **类型：** 系统调用
- **范围：** nr 237；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 mbind）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 mbind）行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/mempolicy.c:1758
- **相关内核符号：** sys_mbind

### syscall set_mempolicy (nr=238)

- **路径：** int $238 (common, set_mempolicy)
- **类型：** 系统调用
- **范围：** nr 238；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 set_mempolicy）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 set_mempolicy）行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/mempolicy.c:1785
- **相关内核符号：** sys_set_mempolicy

### syscall get_mempolicy (nr=239)

- **路径：** int $239 (common, get_mempolicy)
- **类型：** 系统调用
- **范围：** nr 239；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 get_mempolicy）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 get_mempolicy）行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/mempolicy.c:1915
- **相关内核符号：** sys_get_mempolicy

### syscall mq_open (nr=240)

- **路径：** int $240 (common, mq_open)
- **类型：** 系统调用
- **范围：** nr 240；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 mq_open）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 mq_open）行为（进程/文件/内存/网络/调度）
- **相关源码：** ipc/mqueue.c:945
- **相关内核符号：** sys_mq_open

### syscall mq_unlink (nr=241)

- **路径：** int $241 (common, mq_unlink)
- **类型：** 系统调用
- **范围：** nr 241；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 mq_unlink）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 mq_unlink）行为（进程/文件/内存/网络/调度）
- **相关源码：** ipc/mqueue.c:955
- **相关内核符号：** sys_mq_unlink

### syscall mq_timedsend (nr=242)

- **路径：** int $242 (common, mq_timedsend)
- **类型：** 系统调用
- **范围：** nr 242；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 mq_timedsend）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 mq_timedsend）行为（进程/文件/内存/网络/调度）
- **相关源码：** ipc/mqueue.c:1258
- **相关内核符号：** sys_mq_timedsend

### syscall mq_timedreceive (nr=243)

- **路径：** int $243 (common, mq_timedreceive)
- **类型：** 系统调用
- **范围：** nr 243；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 mq_timedreceive）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 mq_timedreceive）行为（进程/文件/内存/网络/调度）
- **相关源码：** ipc/mqueue.c:1272
- **相关内核符号：** sys_mq_timedreceive

### syscall mq_notify (nr=244)

- **路径：** int $244 (64, mq_notify)
- **类型：** 系统调用
- **范围：** nr 244；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 mq_notify）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 mq_notify）行为（进程/文件/内存/网络/调度）
- **相关源码：** ipc/mqueue.c:1400
- **相关内核符号：** sys_mq_notify

### syscall mq_getsetattr (nr=245)

- **路径：** int $245 (common, mq_getsetattr)
- **类型：** 系统调用
- **范围：** nr 245；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 mq_getsetattr）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 mq_getsetattr）行为（进程/文件/内存/网络/调度）
- **相关源码：** ipc/mqueue.c:1452
- **相关内核符号：** sys_mq_getsetattr

### syscall kexec_load (nr=246)

- **路径：** int $246 (64, kexec_load)
- **类型：** 系统调用
- **范围：** nr 246；参数/返回见签名
- **默认值：** -
- **含义：** 装载新内核
- **AI 控制用途：** AI 可通过 syscall 触发/拦截装载新内核行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/kexec.c:242
- **相关内核符号：** sys_kexec_load

### syscall waitid (nr=247)

- **路径：** int $247 (64, waitid)
- **类型：** 系统调用
- **范围：** nr 247；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 waitid）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 waitid）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/exit.c:1838
- **相关内核符号：** sys_waitid

### syscall add_key (nr=248)

- **路径：** int $248 (common, add_key)
- **类型：** 系统调用
- **范围：** nr 248；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 add_key）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 add_key）行为（进程/文件/内存/网络/调度）
- **相关源码：** security/keys/keyctl.c:77
- **相关内核符号：** sys_add_key

### syscall request_key (nr=249)

- **路径：** int $249 (common, request_key)
- **类型：** 系统调用
- **范围：** nr 249；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 request_key）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 request_key）行为（进程/文件/内存/网络/调度）
- **相关源码：** security/keys/keyctl.c:170
- **相关内核符号：** sys_request_key

### syscall keyctl (nr=250)

- **路径：** int $250 (common, keyctl)
- **类型：** 系统调用
- **范围：** nr 250；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 keyctl）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 keyctl）行为（进程/文件/内存/网络/调度）
- **相关源码：** security/keys/compat.c:17
- **相关内核符号：** sys_keyctl

### syscall ioprio_set (nr=251)

- **路径：** int $251 (common, ioprio_set)
- **类型：** 系统调用
- **范围：** nr 251；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 ioprio_set）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 ioprio_set）行为（进程/文件/内存/网络/调度）
- **相关源码：** block/ioprio.c:65
- **相关内核符号：** sys_ioprio_set

### syscall ioprio_get (nr=252)

- **路径：** int $252 (common, ioprio_get)
- **类型：** 系统调用
- **范围：** nr 252；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 ioprio_get）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 ioprio_get）行为（进程/文件/内存/网络/调度）
- **相关源码：** block/ioprio.c:180
- **相关内核符号：** sys_ioprio_get

### syscall inotify_init (nr=253)

- **路径：** int $253 (common, inotify_init)
- **类型：** 系统调用
- **范围：** nr 253；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 inotify_init）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 inotify_init）行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** sys_inotify_init

### syscall inotify_add_watch (nr=254)

- **路径：** int $254 (common, inotify_add_watch)
- **类型：** 系统调用
- **范围：** nr 254；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 inotify_add_watch）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 inotify_add_watch）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/notify/inotify/inotify_user.c:730
- **相关内核符号：** sys_inotify_add_watch

### syscall inotify_rm_watch (nr=255)

- **路径：** int $255 (common, inotify_rm_watch)
- **类型：** 系统调用
- **范围：** nr 255；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 inotify_rm_watch）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 inotify_rm_watch）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/notify/inotify/inotify_user.c:787
- **相关内核符号：** sys_inotify_rm_watch

### syscall migrate_pages (nr=256)

- **路径：** int $256 (common, migrate_pages)
- **类型：** 系统调用
- **范围：** nr 256；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 migrate_pages）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 migrate_pages）行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/mempolicy.c:1878
- **相关内核符号：** sys_migrate_pages

### syscall openat (nr=257)

- **路径：** int $257 (common, openat)
- **类型：** 系统调用
- **范围：** nr 257；参数/返回见签名
- **默认值：** -
- **含义：** 打开文件（带路径解析选项）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截打开文件（带路径解析选项）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/open.c:1492
- **相关内核符号：** sys_openat

### syscall mkdirat (nr=258)

- **路径：** int $258 (common, mkdirat)
- **类型：** 系统调用
- **范围：** nr 258；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 mkdirat）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 mkdirat）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/namei.c:4525
- **相关内核符号：** sys_mkdirat

### syscall mknodat (nr=259)

- **路径：** int $259 (common, mknodat)
- **类型：** 系统调用
- **范围：** nr 259；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 mknodat）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 mknodat）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/namei.c:4416
- **相关内核符号：** sys_mknodat

### syscall fchownat (nr=260)

- **路径：** int $260 (common, fchownat)
- **类型：** 系统调用
- **范围：** nr 260；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 fchownat）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 fchownat）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/open.c:855
- **相关内核符号：** sys_fchownat

### syscall futimesat (nr=261)

- **路径：** int $261 (common, futimesat)
- **类型：** 系统调用
- **范围：** nr 261；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 futimesat）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 futimesat）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/utimes.c:198
- **相关内核符号：** sys_futimesat

### syscall newfstatat (nr=262)

- **路径：** int $262 (common, newfstatat)
- **类型：** 系统调用
- **范围：** nr 262；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 newfstatat）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 newfstatat）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/stat.c:544
- **相关内核符号：** sys_newfstatat

### syscall unlinkat (nr=263)

- **路径：** int $263 (common, unlinkat)
- **类型：** 系统调用
- **范围：** nr 263；参数/返回见签名
- **默认值：** -
- **含义：** 删除目录项
- **AI 控制用途：** AI 可通过 syscall 触发/拦截删除目录项行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/namei.c:4802
- **相关内核符号：** sys_unlinkat

### syscall renameat (nr=264)

- **路径：** int $264 (common, renameat)
- **类型：** 系统调用
- **范围：** nr 264；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 renameat）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 renameat）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/namei.c:5450
- **相关内核符号：** sys_renameat

### syscall linkat (nr=265)

- **路径：** int $265 (common, linkat)
- **类型：** 系统调用
- **范围：** nr 265；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 linkat）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 linkat）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/namei.c:5074
- **相关内核符号：** sys_linkat

### syscall symlinkat (nr=266)

- **路径：** int $266 (common, symlinkat)
- **类型：** 系统调用
- **范围：** nr 266；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 symlinkat）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 symlinkat）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/namei.c:4894
- **相关内核符号：** sys_symlinkat

### syscall readlinkat (nr=267)

- **路径：** int $267 (common, readlinkat)
- **类型：** 系统调用
- **范围：** nr 267；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 readlinkat）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 readlinkat）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/stat.c:612
- **相关内核符号：** sys_readlinkat

### syscall fchmodat (nr=268)

- **路径：** int $268 (common, fchmodat)
- **类型：** 系统调用
- **范围：** nr 268；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 fchmodat）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 fchmodat）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/open.c:728
- **相关内核符号：** sys_fchmodat

### syscall faccessat (nr=269)

- **路径：** int $269 (common, faccessat)
- **类型：** 系统调用
- **范围：** nr 269；参数/返回见签名
- **默认值：** -
- **含义：** 检查访问权限（按路径）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截检查访问权限（按路径）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/open.c:543
- **相关内核符号：** sys_faccessat

### syscall pselect6 (nr=270)

- **路径：** int $270 (common, pselect6)
- **类型：** 系统调用
- **范围：** nr 270；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 pselect6）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 pselect6）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/select.c:793
- **相关内核符号：** sys_pselect6

### syscall ppoll (nr=271)

- **路径：** int $271 (common, ppoll)
- **类型：** 系统调用
- **范围：** nr 271；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 ppoll）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 ppoll）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/select.c:1095
- **相关内核符号：** sys_ppoll

### syscall unshare (nr=272)

- **路径：** int $272 (common, unshare)
- **类型：** 系统调用
- **范围：** nr 272；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 unshare）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 unshare）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/fork.c:3236
- **相关内核符号：** sys_unshare

### syscall set_robust_list (nr=273)

- **路径：** int $273 (64, set_robust_list)
- **类型：** 系统调用
- **范围：** nr 273；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 set_robust_list）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 set_robust_list）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/futex/syscalls.c:28
- **相关内核符号：** sys_set_robust_list

### syscall get_robust_list (nr=274)

- **路径：** int $274 (64, get_robust_list)
- **类型：** 系统调用
- **范围：** nr 274；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 get_robust_list）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 get_robust_list）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/futex/syscalls.c:98
- **相关内核符号：** sys_get_robust_list

### syscall splice (nr=275)

- **路径：** int $275 (common, splice)
- **类型：** 系统调用
- **范围：** nr 275；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 splice）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 splice）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/splice.c:1618
- **相关内核符号：** sys_splice

### syscall tee (nr=276)

- **路径：** int $276 (common, tee)
- **类型：** 系统调用
- **范围：** nr 276；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 tee）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 tee）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/splice.c:1979
- **相关内核符号：** sys_tee

### syscall sync_file_range (nr=277)

- **路径：** int $277 (common, sync_file_range)
- **类型：** 系统调用
- **范围：** nr 277；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 sync_file_range）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 sync_file_range）行为（进程/文件/内存/网络/调度）
- **相关源码：** arch/sparc/kernel/sys_sparc32.c:223
- **相关内核符号：** sys_sync_file_range

### syscall vmsplice (nr=278)

- **路径：** int $278 (64, vmsplice)
- **类型：** 系统调用
- **范围：** nr 278；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 vmsplice）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 vmsplice）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/splice.c:1580
- **相关内核符号：** sys_vmsplice

### syscall move_pages (nr=279)

- **路径：** int $279 (64, move_pages)
- **类型：** 系统调用
- **范围：** nr 279；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 move_pages）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 move_pages）行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/migrate.c:2618
- **相关内核符号：** sys_move_pages

### syscall utimensat (nr=280)

- **路径：** int $280 (common, utimensat)
- **类型：** 系统调用
- **范围：** nr 280；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 utimensat）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 utimensat）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/utimes.c:143
- **相关内核符号：** sys_utimensat

### syscall epoll_pwait (nr=281)

- **路径：** int $281 (common, epoll_pwait)
- **类型：** 系统调用
- **范围：** nr 281；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 epoll_pwait）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 epoll_pwait）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/eventpoll.c:2569
- **相关内核符号：** sys_epoll_pwait

### syscall signalfd (nr=282)

- **路径：** int $282 (common, signalfd)
- **类型：** 系统调用
- **范围：** nr 282；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 signalfd）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 signalfd）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/signalfd.c:318
- **相关内核符号：** sys_signalfd

### syscall timerfd_create (nr=283)

- **路径：** int $283 (common, timerfd_create)
- **类型：** 系统调用
- **范围：** nr 283；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 timerfd_create）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 timerfd_create）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/timerfd.c:394
- **相关内核符号：** sys_timerfd_create

### syscall eventfd (nr=284)

- **路径：** int $284 (common, eventfd)
- **类型：** 系统调用
- **范围：** nr 284；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 eventfd）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 eventfd）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/eventfd.c:428
- **相关内核符号：** sys_eventfd

### syscall fallocate (nr=285)

- **路径：** int $285 (common, fallocate)
- **类型：** 系统调用
- **范围：** nr 285；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 fallocate）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 fallocate）行为（进程/文件/内存/网络/调度）
- **相关源码：** arch/sparc/kernel/sys_sparc32.c:232
- **相关内核符号：** sys_fallocate

### syscall timerfd_settime (nr=286)

- **路径：** int $286 (common, timerfd_settime)
- **类型：** 系统调用
- **范围：** nr 286；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 timerfd_settime）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 timerfd_settime）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/timerfd.c:559
- **相关内核符号：** sys_timerfd_settime

### syscall timerfd_gettime (nr=287)

- **路径：** int $287 (common, timerfd_gettime)
- **类型：** 系统调用
- **范围：** nr 287；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 timerfd_gettime）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 timerfd_gettime）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/timerfd.c:577
- **相关内核符号：** sys_timerfd_gettime

### syscall accept4 (nr=288)

- **路径：** int $288 (common, accept4)
- **类型：** 系统调用
- **范围：** nr 288；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 accept4）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 accept4）行为（进程/文件/内存/网络/调度）
- **相关源码：** net/socket.c:2105
- **相关内核符号：** sys_accept4

### syscall signalfd4 (nr=289)

- **路径：** int $289 (common, signalfd4)
- **类型：** 系统调用
- **范围：** nr 289；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 signalfd4）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 signalfd4）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/signalfd.c:306
- **相关内核符号：** sys_signalfd4

### syscall eventfd2 (nr=290)

- **路径：** int $290 (common, eventfd2)
- **类型：** 系统调用
- **范围：** nr 290；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 eventfd2）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 eventfd2）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/eventfd.c:423
- **相关内核符号：** sys_eventfd2

### syscall epoll_create1 (nr=291)

- **路径：** int $291 (common, epoll_create1)
- **类型：** 系统调用
- **范围：** nr 291；参数/返回见签名
- **默认值：** -
- **含义：** 创建 epoll 实例
- **AI 控制用途：** AI 可通过 syscall 触发/拦截创建 epoll 实例行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/eventpoll.c:2251
- **相关内核符号：** sys_epoll_create1

### syscall dup3 (nr=292)

- **路径：** int $292 (common, dup3)
- **类型：** 系统调用
- **范围：** nr 292；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 dup3）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 dup3）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/file.c:1433
- **相关内核符号：** sys_dup3

### syscall pipe2 (nr=293)

- **路径：** int $293 (common, pipe2)
- **类型：** 系统调用
- **范围：** nr 293；参数/返回见签名
- **默认值：** -
- **含义：** 创建管道（带标志）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截创建管道（带标志）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/pipe.c:1054
- **相关内核符号：** sys_pipe2

### syscall inotify_init1 (nr=294)

- **路径：** int $294 (common, inotify_init1)
- **类型：** 系统调用
- **范围：** nr 294；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 inotify_init1）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 inotify_init1）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/notify/inotify/inotify_user.c:720
- **相关内核符号：** sys_inotify_init1

### syscall preadv (nr=295)

- **路径：** int $295 (64, preadv)
- **类型：** 系统调用
- **范围：** nr 295；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 preadv）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 preadv）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/read_write.c:1207
- **相关内核符号：** sys_preadv

### syscall pwritev (nr=296)

- **路径：** int $296 (64, pwritev)
- **类型：** 系统调用
- **范围：** nr 296；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 pwritev）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 pwritev）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/read_write.c:1227
- **相关内核符号：** sys_pwritev

### syscall rt_tgsigqueueinfo (nr=297)

- **路径：** int $297 (64, rt_tgsigqueueinfo)
- **类型：** 系统调用
- **范围：** nr 297；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 rt_tgsigqueueinfo）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 rt_tgsigqueueinfo）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/signal.c:4331
- **相关内核符号：** sys_rt_tgsigqueueinfo

### syscall perf_event_open (nr=298)

- **路径：** int $298 (common, perf_event_open)
- **类型：** 系统调用
- **范围：** nr 298；参数/返回见签名
- **默认值：** -
- **含义：** 性能事件
- **AI 控制用途：** AI 可通过 syscall 触发/拦截性能事件行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/events/core.c:13616
- **相关内核符号：** sys_perf_event_open

### syscall recvmmsg (nr=299)

- **路径：** int $299 (64, recvmmsg)
- **类型：** 系统调用
- **范围：** nr 299；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 recvmmsg）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 recvmmsg）行为（进程/文件/内存/网络/调度）
- **相关源码：** net/socket.c:3131
- **相关内核符号：** sys_recvmmsg

### syscall fanotify_init (nr=300)

- **路径：** int $300 (common, fanotify_init)
- **类型：** 系统调用
- **范围：** nr 300；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 fanotify_init）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 fanotify_init）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/notify/fanotify/fanotify_user.c:1587
- **相关内核符号：** sys_fanotify_init

### syscall fanotify_mark (nr=301)

- **路径：** int $301 (common, fanotify_mark)
- **类型：** 系统调用
- **范围：** nr 301；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 fanotify_mark）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 fanotify_mark）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/notify/fanotify/fanotify_user.c:2167
- **相关内核符号：** sys_fanotify_mark

### syscall prlimit64 (nr=302)

- **路径：** int $302 (common, prlimit64)
- **类型：** 系统调用
- **范围：** nr 302；参数/返回见签名
- **默认值：** -
- **含义：** 按 PID 设置/读取资源限制
- **AI 控制用途：** AI 可通过 syscall 触发/拦截按 PID 设置/读取资源限制行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sys.c:1729
- **相关内核符号：** sys_prlimit64

### syscall name_to_handle_at (nr=303)

- **路径：** int $303 (common, name_to_handle_at)
- **类型：** 系统调用
- **范围：** nr 303；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 name_to_handle_at）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 name_to_handle_at）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/fhandle.c:130
- **相关内核符号：** sys_name_to_handle_at

### syscall open_by_handle_at (nr=304)

- **路径：** int $304 (common, open_by_handle_at)
- **类型：** 系统调用
- **范围：** nr 304；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 open_by_handle_at）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 open_by_handle_at）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/fhandle.c:458
- **相关内核符号：** sys_open_by_handle_at

### syscall clock_adjtime (nr=305)

- **路径：** int $305 (common, clock_adjtime)
- **类型：** 系统调用
- **范围：** nr 305；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 clock_adjtime）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 clock_adjtime）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/time/posix-timers.c:1164
- **相关内核符号：** sys_clock_adjtime

### syscall syncfs (nr=306)

- **路径：** int $306 (common, syncfs)
- **类型：** 系统调用
- **范围：** nr 306；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 syncfs）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 syncfs）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/sync.c:149
- **相关内核符号：** sys_syncfs

### syscall sendmmsg (nr=307)

- **路径：** int $307 (64, sendmmsg)
- **类型：** 系统调用
- **范围：** nr 307；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 sendmmsg）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 sendmmsg）行为（进程/文件/内存/网络/调度）
- **相关源码：** net/compat.c:364
- **相关内核符号：** sys_sendmmsg

### syscall setns (nr=308)

- **路径：** int $308 (common, setns)
- **类型：** 系统调用
- **范围：** nr 308；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 setns）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 setns）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/nsproxy.c:536
- **相关内核符号：** sys_setns

### syscall getcpu (nr=309)

- **路径：** int $309 (common, getcpu)
- **类型：** 系统调用
- **范围：** nr 309；参数/返回见签名
- **默认值：** -
- **含义：** 读取当前 CPU
- **AI 控制用途：** AI 可通过 syscall 触发/拦截读取当前 CPU行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sys.c:2879
- **相关内核符号：** sys_getcpu

### syscall process_vm_readv (nr=310)

- **路径：** int $310 (64, process_vm_readv)
- **类型：** 系统调用
- **范围：** nr 310；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 process_vm_readv）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 process_vm_readv）行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/process_vm_access.c:292
- **相关内核符号：** sys_process_vm_readv

### syscall process_vm_writev (nr=311)

- **路径：** int $311 (64, process_vm_writev)
- **类型：** 系统调用
- **范围：** nr 311；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 process_vm_writev）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 process_vm_writev）行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/process_vm_access.c:299
- **相关内核符号：** sys_process_vm_writev

### syscall kcmp (nr=312)

- **路径：** int $312 (common, kcmp)
- **类型：** 系统调用
- **范围：** nr 312；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 kcmp）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 kcmp）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/kcmp.c:135
- **相关内核符号：** sys_kcmp

### syscall finit_module (nr=313)

- **路径：** int $313 (common, finit_module)
- **类型：** 系统调用
- **范围：** nr 313；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 finit_module）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 finit_module）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/module/main.c:3737
- **相关内核符号：** sys_finit_module

### syscall sched_setattr (nr=314)

- **路径：** int $314 (common, sched_setattr)
- **类型：** 系统调用
- **范围：** nr 314；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 sched_setattr）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 sched_setattr）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sched/syscalls.c:992
- **相关内核符号：** sys_sched_setattr

### syscall sched_getattr (nr=315)

- **路径：** int $315 (common, sched_getattr)
- **类型：** 系统调用
- **范围：** nr 315；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 sched_getattr）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 sched_getattr）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sched/syscalls.c:1092
- **相关内核符号：** sys_sched_getattr

### syscall renameat2 (nr=316)

- **路径：** int $316 (common, renameat2)
- **类型：** 系统调用
- **范围：** nr 316；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 renameat2）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 renameat2）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/namei.c:5443
- **相关内核符号：** sys_renameat2

### syscall seccomp (nr=317)

- **路径：** int $317 (common, seccomp)
- **类型：** 系统调用
- **范围：** nr 317；参数/返回见签名
- **默认值：** -
- **含义：** 安全计算模式
- **AI 控制用途：** AI 可通过 syscall 触发/拦截安全计算模式行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/seccomp.c:2154
- **相关内核符号：** sys_seccomp

### syscall getrandom (nr=318)

- **路径：** int $318 (common, getrandom)
- **类型：** 系统调用
- **范围：** nr 318；参数/返回见签名
- **默认值：** -
- **含义：** 获取随机数
- **AI 控制用途：** AI 可通过 syscall 触发/拦截获取随机数行为（进程/文件/内存/网络/调度）
- **相关源码：** drivers/char/random.c:1400
- **相关内核符号：** sys_getrandom

### syscall memfd_create (nr=319)

- **路径：** int $319 (common, memfd_create)
- **类型：** 系统调用
- **范围：** nr 319；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 memfd_create）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 memfd_create）行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/memfd.c:496
- **相关内核符号：** sys_memfd_create

### syscall kexec_file_load (nr=320)

- **路径：** int $320 (common, kexec_file_load)
- **类型：** 系统调用
- **范围：** nr 320；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 kexec_file_load）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 kexec_file_load）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/kexec_file.c:364
- **相关内核符号：** sys_kexec_file_load

### syscall bpf (nr=321)

- **路径：** int $321 (common, bpf)
- **类型：** 系统调用
- **范围：** nr 321；参数/返回见签名
- **默认值：** -
- **含义：** BPF 程序控制
- **AI 控制用途：** AI 可通过 syscall 触发/拦截BPF 程序控制行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/bpf/syscall.c:6302
- **相关内核符号：** sys_bpf

### syscall execveat (nr=322)

- **路径：** int $322 (64, execveat)
- **类型：** 系统调用
- **范围：** nr 322；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 execveat）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 execveat）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/exec.c:2180
- **相关内核符号：** sys_execveat

### syscall userfaultfd (nr=323)

- **路径：** int $323 (common, userfaultfd)
- **类型：** 系统调用
- **范围：** nr 323；参数/返回见签名
- **默认值：** -
- **含义：** 用户态缺页
- **AI 控制用途：** AI 可通过 syscall 触发/拦截用户态缺页行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/userfaultfd.c:2187
- **相关内核符号：** sys_userfaultfd

### syscall membarrier (nr=324)

- **路径：** int $324 (common, membarrier)
- **类型：** 系统调用
- **范围：** nr 324；参数/返回见签名
- **默认值：** -
- **含义：** 内存屏障
- **AI 控制用途：** AI 可通过 syscall 触发/拦截内存屏障行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/sched/membarrier.c:627
- **相关内核符号：** sys_membarrier

### syscall mlock2 (nr=325)

- **路径：** int $325 (common, mlock2)
- **类型：** 系统调用
- **范围：** nr 325；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 mlock2）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 mlock2）行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/mlock.c:666
- **相关内核符号：** sys_mlock2

### syscall copy_file_range (nr=326)

- **路径：** int $326 (common, copy_file_range)
- **类型：** 系统调用
- **范围：** nr 326；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 copy_file_range）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 copy_file_range）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/read_write.c:1681
- **相关内核符号：** sys_copy_file_range

### syscall preadv2 (nr=327)

- **路径：** int $327 (64, preadv2)
- **类型：** 系统调用
- **范围：** nr 327；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 preadv2）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 preadv2）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/read_write.c:1215
- **相关内核符号：** sys_preadv2

### syscall pwritev2 (nr=328)

- **路径：** int $328 (64, pwritev2)
- **类型：** 系统调用
- **范围：** nr 328；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 pwritev2）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 pwritev2）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/read_write.c:1235
- **相关内核符号：** sys_pwritev2

### syscall pkey_mprotect (nr=329)

- **路径：** int $329 (common, pkey_mprotect)
- **类型：** 系统调用
- **范围：** nr 329；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 pkey_mprotect）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 pkey_mprotect）行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/mprotect.c:1016
- **相关内核符号：** sys_pkey_mprotect

### syscall pkey_alloc (nr=330)

- **路径：** int $330 (common, pkey_alloc)
- **类型：** 系统调用
- **范围：** nr 330；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 pkey_alloc）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 pkey_alloc）行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/mprotect.c:1022
- **相关内核符号：** sys_pkey_alloc

### syscall pkey_free (nr=331)

- **路径：** int $331 (common, pkey_free)
- **类型：** 系统调用
- **范围：** nr 331；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 pkey_free）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 pkey_free）行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/mprotect.c:1052
- **相关内核符号：** sys_pkey_free

### syscall statx (nr=332)

- **路径：** int $332 (common, statx)
- **类型：** 系统调用
- **范围：** nr 332；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 statx）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 statx）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/stat.c:820
- **相关内核符号：** sys_statx

### syscall io_pgetevents (nr=333)

- **路径：** int $333 (common, io_pgetevents)
- **类型：** 系统调用
- **范围：** nr 333；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 io_pgetevents）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 io_pgetevents）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/aio.c:2299
- **相关内核符号：** sys_io_pgetevents

### syscall rseq (nr=334)

- **路径：** int $334 (common, rseq)
- **类型：** 系统调用
- **范围：** nr 334；参数/返回见签名
- **默认值：** -
- **含义：** 可重启序列
- **AI 控制用途：** AI 可通过 syscall 触发/拦截可重启序列行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/rseq.c:474
- **相关内核符号：** sys_rseq

### syscall uretprobe (nr=335)

- **路径：** int $335 (common, uretprobe)
- **类型：** 系统调用
- **范围：** nr 335；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 uretprobe）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 uretprobe）行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** sys_uretprobe

### syscall uprobe (nr=336)

- **路径：** int $336 (common, uprobe)
- **类型：** 系统调用
- **范围：** nr 336；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 uprobe）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 uprobe）行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** sys_uprobe

### syscall pidfd_send_signal (nr=424)

- **路径：** int $424 (common, pidfd_send_signal)
- **类型：** 系统调用
- **范围：** nr 424；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 pidfd_send_signal）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 pidfd_send_signal）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/signal.c:4145
- **相关内核符号：** sys_pidfd_send_signal

### syscall io_uring_setup (nr=425)

- **路径：** int $425 (common, io_uring_setup)
- **类型：** 系统调用
- **范围：** nr 425；参数/返回见签名
- **默认值：** -
- **含义：** io_uring 初始化
- **AI 控制用途：** AI 可通过 syscall 触发/拦截io_uring 初始化行为（进程/文件/内存/网络/调度）
- **相关源码：** io_uring/io_uring.c:4019
- **相关内核符号：** sys_io_uring_setup

### syscall io_uring_enter (nr=426)

- **路径：** int $426 (common, io_uring_enter)
- **类型：** 系统调用
- **范围：** nr 426；参数/返回见签名
- **默认值：** -
- **含义：** io_uring 提交/完成
- **AI 控制用途：** AI 可通过 syscall 触发/拦截io_uring 提交/完成行为（进程/文件/内存/网络/调度）
- **相关源码：** io_uring/io_uring.c:3505
- **相关内核符号：** sys_io_uring_enter

### syscall io_uring_register (nr=427)

- **路径：** int $427 (common, io_uring_register)
- **类型：** 系统调用
- **范围：** nr 427；参数/返回见签名
- **默认值：** -
- **含义：** io_uring 注册资源
- **AI 控制用途：** AI 可通过 syscall 触发/拦截io_uring 注册资源行为（进程/文件/内存/网络/调度）
- **相关源码：** io_uring/register.c:937
- **相关内核符号：** sys_io_uring_register

### syscall open_tree (nr=428)

- **路径：** int $428 (common, open_tree)
- **类型：** 系统调用
- **范围：** nr 428；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 open_tree）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 open_tree）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/namespace.c:3113
- **相关内核符号：** sys_open_tree

### syscall move_mount (nr=429)

- **路径：** int $429 (common, move_mount)
- **类型：** 系统调用
- **范围：** nr 429；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 move_mount）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 move_mount）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/namespace.c:4438
- **相关内核符号：** sys_move_mount

### syscall fsopen (nr=430)

- **路径：** int $430 (common, fsopen)
- **类型：** 系统调用
- **范围：** nr 430；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 fsopen）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 fsopen）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/fsopen.c:120
- **相关内核符号：** sys_fsopen

### syscall fsconfig (nr=431)

- **路径：** int $431 (common, fsconfig)
- **类型：** 系统调用
- **范围：** nr 431；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 fsconfig）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 fsconfig）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/fsopen.c:350
- **相关内核符号：** sys_fsconfig

### syscall fsmount (nr=432)

- **路径：** int $432 (common, fsmount)
- **类型：** 系统调用
- **范围：** nr 432；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 fsmount）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 fsmount）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/namespace.c:4298
- **相关内核符号：** sys_fsmount

### syscall fspick (nr=433)

- **路径：** int $433 (common, fspick)
- **类型：** 系统调用
- **范围：** nr 433；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 fspick）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 fspick）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/fsopen.c:163
- **相关内核符号：** sys_fspick

### syscall pidfd_open (nr=434)

- **路径：** int $434 (common, pidfd_open)
- **类型：** 系统调用
- **范围：** nr 434；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 pidfd_open）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 pidfd_open）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/pid.c:646
- **相关内核符号：** sys_pidfd_open

### syscall clone3 (nr=435)

- **路径：** int $435 (common, clone3)
- **类型：** 系统调用
- **范围：** nr 435；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 clone3）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 clone3）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/fork.c:2925
- **相关内核符号：** sys_clone3

### syscall close_range (nr=436)

- **路径：** int $436 (common, close_range)
- **类型：** 系统调用
- **范围：** nr 436；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 close_range）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 close_range）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/file.c:790
- **相关内核符号：** sys_close_range

### syscall openat2 (nr=437)

- **路径：** int $437 (common, openat2)
- **类型：** 系统调用
- **范围：** nr 437；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 openat2）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 openat2）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/open.c:1500
- **相关内核符号：** sys_openat2

### syscall pidfd_getfd (nr=438)

- **路径：** int $438 (common, pidfd_getfd)
- **类型：** 系统调用
- **范围：** nr 438；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 pidfd_getfd）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 pidfd_getfd）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/pid.c:907
- **相关内核符号：** sys_pidfd_getfd

### syscall faccessat2 (nr=439)

- **路径：** int $439 (common, faccessat2)
- **类型：** 系统调用
- **范围：** nr 439；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 faccessat2）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 faccessat2）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/open.c:548
- **相关内核符号：** sys_faccessat2

### syscall process_madvise (nr=440)

- **路径：** int $440 (common, process_madvise)
- **类型：** 系统调用
- **范围：** nr 440；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 process_madvise）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 process_madvise）行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/madvise.c:2062
- **相关内核符号：** sys_process_madvise

### syscall epoll_pwait2 (nr=441)

- **路径：** int $441 (common, epoll_pwait2)
- **类型：** 系统调用
- **范围：** nr 441；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 epoll_pwait2）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 epoll_pwait2）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/eventpoll.c:2580
- **相关内核符号：** sys_epoll_pwait2

### syscall mount_setattr (nr=442)

- **路径：** int $442 (common, mount_setattr)
- **类型：** 系统调用
- **范围：** nr 442；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 mount_setattr）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 mount_setattr）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/namespace.c:5007
- **相关内核符号：** sys_mount_setattr

### syscall quotactl_fd (nr=443)

- **路径：** int $443 (common, quotactl_fd)
- **类型：** 系统调用
- **范围：** nr 443；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 quotactl_fd）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 quotactl_fd）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/quota/quota.c:974
- **相关内核符号：** sys_quotactl_fd

### syscall landlock_create_ruleset (nr=444)

- **路径：** int $444 (common, landlock_create_ruleset)
- **类型：** 系统调用
- **范围：** nr 444；参数/返回见签名
- **默认值：** -
- **含义：** Landlock 规则集
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Landlock 规则集行为（进程/文件/内存/网络/调度）
- **相关源码：** security/landlock/syscalls.c:195
- **相关内核符号：** sys_landlock_create_ruleset

### syscall landlock_add_rule (nr=445)

- **路径：** int $445 (common, landlock_add_rule)
- **类型：** 系统调用
- **范围：** nr 445；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 landlock_add_rule）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 landlock_add_rule）行为（进程/文件/内存/网络/调度）
- **相关源码：** security/landlock/syscalls.c:418
- **相关内核符号：** sys_landlock_add_rule

### syscall landlock_restrict_self (nr=446)

- **路径：** int $446 (common, landlock_restrict_self)
- **类型：** 系统调用
- **范围：** nr 446；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 landlock_restrict_self）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 landlock_restrict_self）行为（进程/文件/内存/网络/调度）
- **相关源码：** security/landlock/syscalls.c:478
- **相关内核符号：** sys_landlock_restrict_self

### syscall memfd_secret (nr=447)

- **路径：** int $447 (common, memfd_secret)
- **类型：** 系统调用
- **范围：** nr 447；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 memfd_secret）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 memfd_secret）行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/secretmem.c:225
- **相关内核符号：** sys_memfd_secret

### syscall process_mrelease (nr=448)

- **路径：** int $448 (common, process_mrelease)
- **类型：** 系统调用
- **范围：** nr 448；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 process_mrelease）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 process_mrelease）行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/oom_kill.c:1235
- **相关内核符号：** sys_process_mrelease

### syscall futex_waitv (nr=449)

- **路径：** int $449 (common, futex_waitv)
- **类型：** 系统调用
- **范围：** nr 449；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 futex_waitv）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 futex_waitv）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/futex/syscalls.c:318
- **相关内核符号：** sys_futex_waitv

### syscall set_mempolicy_home_node (nr=450)

- **路径：** int $450 (common, set_mempolicy_home_node)
- **类型：** 系统调用
- **范围：** nr 450；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 set_mempolicy_home_node）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 set_mempolicy_home_node）行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/mempolicy.c:1691
- **相关内核符号：** sys_set_mempolicy_home_node

### syscall cachestat (nr=451)

- **路径：** int $451 (common, cachestat)
- **类型：** 系统调用
- **范围：** nr 451；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 cachestat）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 cachestat）行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/filemap.c:4700
- **相关内核符号：** sys_cachestat

### syscall fchmodat2 (nr=452)

- **路径：** int $452 (common, fchmodat2)
- **类型：** 系统调用
- **范围：** nr 452；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 fchmodat2）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 fchmodat2）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/open.c:722
- **相关内核符号：** sys_fchmodat2

### syscall map_shadow_stack (nr=453)

- **路径：** int $453 (common, map_shadow_stack)
- **类型：** 系统调用
- **范围：** nr 453；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 map_shadow_stack）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 map_shadow_stack）行为（进程/文件/内存/网络/调度）
- **相关源码：** arch/arm64/mm/gcs.c:71
- **相关内核符号：** sys_map_shadow_stack

### syscall futex_wake (nr=454)

- **路径：** int $454 (common, futex_wake)
- **类型：** 系统调用
- **范围：** nr 454；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 futex_wake）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 futex_wake）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/futex/syscalls.c:366
- **相关内核符号：** sys_futex_wake

### syscall futex_wait (nr=455)

- **路径：** int $455 (common, futex_wait)
- **类型：** 系统调用
- **范围：** nr 455；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 futex_wait）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 futex_wait）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/futex/syscalls.c:398
- **相关内核符号：** sys_futex_wait

### syscall futex_requeue (nr=456)

- **路径：** int $456 (common, futex_requeue)
- **类型：** 系统调用
- **范围：** nr 456；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 futex_requeue）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 futex_requeue）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/futex/syscalls.c:442
- **相关内核符号：** sys_futex_requeue

### syscall statmount (nr=457)

- **路径：** int $457 (common, statmount)
- **类型：** 系统调用
- **范围：** nr 457；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 statmount）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 statmount）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/namespace.c:5799
- **相关内核符号：** sys_statmount

### syscall listmount (nr=458)

- **路径：** int $458 (common, listmount)
- **类型：** 系统调用
- **范围：** nr 458；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 listmount）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 listmount）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/namespace.c:5953
- **相关内核符号：** sys_listmount

### syscall lsm_get_self_attr (nr=459)

- **路径：** int $459 (common, lsm_get_self_attr)
- **类型：** 系统调用
- **范围：** nr 459；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 lsm_get_self_attr）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 lsm_get_self_attr）行为（进程/文件/内存/网络/调度）
- **相关源码：** security/lsm_syscalls.c:84
- **相关内核符号：** sys_lsm_get_self_attr

### syscall lsm_set_self_attr (nr=460)

- **路径：** int $460 (common, lsm_set_self_attr)
- **类型：** 系统调用
- **范围：** nr 460；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 lsm_set_self_attr）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 lsm_set_self_attr）行为（进程/文件/内存/网络/调度）
- **相关源码：** security/lsm_syscalls.c:55
- **相关内核符号：** sys_lsm_set_self_attr

### syscall lsm_list_modules (nr=461)

- **路径：** int $461 (common, lsm_list_modules)
- **类型：** 系统调用
- **范围：** nr 461；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 lsm_list_modules）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 lsm_list_modules）行为（进程/文件/内存/网络/调度）
- **相关源码：** security/lsm_syscalls.c:103
- **相关内核符号：** sys_lsm_list_modules

### syscall mseal (nr=462)

- **路径：** int $462 (common, mseal)
- **类型：** 系统调用
- **范围：** nr 462；参数/返回见签名
- **默认值：** -
- **含义：** 内存密封
- **AI 控制用途：** AI 可通过 syscall 触发/拦截内存密封行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/mseal.c:187
- **相关内核符号：** sys_mseal

### syscall setxattrat (nr=463)

- **路径：** int $463 (common, setxattrat)
- **类型：** 系统调用
- **范围：** nr 463；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 setxattrat）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 setxattrat）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/xattr.c:719
- **相关内核符号：** sys_setxattrat

### syscall getxattrat (nr=464)

- **路径：** int $464 (common, getxattrat)
- **类型：** 系统调用
- **范围：** nr 464；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 getxattrat）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 getxattrat）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/xattr.c:863
- **相关内核符号：** sys_getxattrat

### syscall listxattrat (nr=465)

- **路径：** int $465 (common, listxattrat)
- **类型：** 系统调用
- **范围：** nr 465；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 listxattrat）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 listxattrat）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/xattr.c:991
- **相关内核符号：** sys_listxattrat

### syscall removexattrat (nr=466)

- **路径：** int $466 (common, removexattrat)
- **类型：** 系统调用
- **范围：** nr 466；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 removexattrat）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 removexattrat）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/xattr.c:1091
- **相关内核符号：** sys_removexattrat

### syscall open_tree_attr (nr=467)

- **路径：** int $467 (common, open_tree_attr)
- **类型：** 系统调用
- **范围：** nr 467；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 open_tree_attr）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 open_tree_attr）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/namespace.c:5049
- **相关内核符号：** sys_open_tree_attr

### syscall file_getattr (nr=468)

- **路径：** int $468 (common, file_getattr)
- **类型：** 系统调用
- **范围：** nr 468；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 file_getattr）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 file_getattr）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/file_attr.c:374
- **相关内核符号：** sys_file_getattr

### syscall file_setattr (nr=469)

- **路径：** int $469 (common, file_setattr)
- **类型：** 系统调用
- **范围：** nr 469；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 file_setattr）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 file_setattr）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/file_attr.c:431
- **相关内核符号：** sys_file_setattr

### syscall rt_sigaction (nr=512)

- **路径：** int $512 (x32, rt_sigaction)
- **类型：** 系统调用
- **范围：** nr 512；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 rt_sigaction）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 rt_sigaction）行为（进程/文件/内存/网络/调度）
- **相关源码：** arch/alpha/kernel/signal.c:90
- **相关内核符号：** compat_sys_rt_sigaction

### syscall rt_sigreturn (nr=513)

- **路径：** int $513 (x32, rt_sigreturn)
- **类型：** 系统调用
- **范围：** nr 513；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 rt_sigreturn）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 rt_sigreturn）行为（进程/文件/内存/网络/调度）
- **相关源码：** -:-
- **相关内核符号：** compat_sys_x32_rt_sigreturn

### syscall ioctl (nr=514)

- **路径：** int $514 (x32, ioctl)
- **类型：** 系统调用
- **范围：** nr 514；参数/返回见签名
- **默认值：** -
- **含义：** 设备控制命令
- **AI 控制用途：** AI 可通过 syscall 触发/拦截设备控制命令行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/ioctl.c:583
- **相关内核符号：** compat_sys_ioctl

### syscall readv (nr=515)

- **路径：** int $515 (x32, readv)
- **类型：** 系统调用
- **范围：** nr 515；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 readv）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 readv）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/read_write.c:1195
- **相关内核符号：** sys_readv

### syscall writev (nr=516)

- **路径：** int $516 (x32, writev)
- **类型：** 系统调用
- **范围：** nr 516；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 writev）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 writev）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/read_write.c:1201
- **相关内核符号：** sys_writev

### syscall recvfrom (nr=517)

- **路径：** int $517 (x32, recvfrom)
- **类型：** 系统调用
- **范围：** nr 517；参数/返回见签名
- **默认值：** -
- **含义：** 接收报文
- **AI 控制用途：** AI 可通过 syscall 触发/拦截接收报文行为（进程/文件/内存/网络/调度）
- **相关源码：** net/compat.c:398
- **相关内核符号：** compat_sys_recvfrom

### syscall sendmsg (nr=518)

- **路径：** int $518 (x32, sendmsg)
- **类型：** 系统调用
- **范围：** nr 518；参数/返回见签名
- **默认值：** -
- **含义：** 发送消息
- **AI 控制用途：** AI 可通过 syscall 触发/拦截发送消息行为（进程/文件/内存/网络/调度）
- **相关源码：** net/compat.c:350
- **相关内核符号：** compat_sys_sendmsg

### syscall recvmsg (nr=519)

- **路径：** int $519 (x32, recvmsg)
- **类型：** 系统调用
- **范围：** nr 519；参数/返回见签名
- **默认值：** -
- **含义：** 接收消息
- **AI 控制用途：** AI 可通过 syscall 触发/拦截接收消息行为（进程/文件/内存/网络/调度）
- **相关源码：** net/compat.c:378
- **相关内核符号：** compat_sys_recvmsg

### syscall execve (nr=520)

- **路径：** int $520 (x32, execve)
- **类型：** 系统调用
- **范围：** nr 520；参数/返回见签名
- **默认值：** -
- **含义：** 执行程序
- **AI 控制用途：** AI 可通过 syscall 触发/拦截执行程序行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/exec.c:2172
- **相关内核符号：** compat_sys_execve

### syscall ptrace (nr=521)

- **路径：** int $521 (x32, ptrace)
- **类型：** 系统调用
- **范围：** nr 521；参数/返回见签名
- **默认值：** -
- **含义：** 进程跟踪
- **AI 控制用途：** AI 可通过 syscall 触发/拦截进程跟踪行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/ptrace.c:1397
- **相关内核符号：** compat_sys_ptrace

### syscall rt_sigpending (nr=522)

- **路径：** int $522 (x32, rt_sigpending)
- **类型：** 系统调用
- **范围：** nr 522；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 rt_sigpending）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 rt_sigpending）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/signal.c:3470
- **相关内核符号：** compat_sys_rt_sigpending

### syscall rt_sigtimedwait (nr=523)

- **路径：** int $523 (x32, rt_sigtimedwait)
- **类型：** 系统调用
- **范围：** nr 523；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 rt_sigtimedwait）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 rt_sigtimedwait）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/signal.c:3884
- **相关内核符号：** compat_sys_rt_sigtimedwait_time64

### syscall rt_sigqueueinfo (nr=524)

- **路径：** int $524 (x32, rt_sigqueueinfo)
- **类型：** 系统调用
- **范围：** nr 524；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 rt_sigqueueinfo）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 rt_sigqueueinfo）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/signal.c:4291
- **相关内核符号：** compat_sys_rt_sigqueueinfo

### syscall sigaltstack (nr=525)

- **路径：** int $525 (x32, sigaltstack)
- **类型：** 系统调用
- **范围：** nr 525；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 sigaltstack）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 sigaltstack）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/signal.c:4526
- **相关内核符号：** compat_sys_sigaltstack

### syscall timer_create (nr=526)

- **路径：** int $526 (x32, timer_create)
- **类型：** 系统调用
- **范围：** nr 526；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 timer_create）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 timer_create）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/time/posix-timers.c:573
- **相关内核符号：** compat_sys_timer_create

### syscall mq_notify (nr=527)

- **路径：** int $527 (x32, mq_notify)
- **类型：** 系统调用
- **范围：** nr 527；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 mq_notify）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 mq_notify）行为（进程/文件/内存/网络/调度）
- **相关源码：** ipc/mqueue.c:1400
- **相关内核符号：** compat_sys_mq_notify

### syscall kexec_load (nr=528)

- **路径：** int $528 (x32, kexec_load)
- **类型：** 系统调用
- **范围：** nr 528；参数/返回见签名
- **默认值：** -
- **含义：** 装载新内核
- **AI 控制用途：** AI 可通过 syscall 触发/拦截装载新内核行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/kexec.c:242
- **相关内核符号：** compat_sys_kexec_load

### syscall waitid (nr=529)

- **路径：** int $529 (x32, waitid)
- **类型：** 系统调用
- **范围：** nr 529；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 waitid）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 waitid）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/exit.c:1838
- **相关内核符号：** compat_sys_waitid

### syscall set_robust_list (nr=530)

- **路径：** int $530 (x32, set_robust_list)
- **类型：** 系统调用
- **范围：** nr 530；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 set_robust_list）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 set_robust_list）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/futex/syscalls.c:28
- **相关内核符号：** compat_sys_set_robust_list

### syscall get_robust_list (nr=531)

- **路径：** int $531 (x32, get_robust_list)
- **类型：** 系统调用
- **范围：** nr 531；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 get_robust_list）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 get_robust_list）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/futex/syscalls.c:98
- **相关内核符号：** compat_sys_get_robust_list

### syscall vmsplice (nr=532)

- **路径：** int $532 (x32, vmsplice)
- **类型：** 系统调用
- **范围：** nr 532；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 vmsplice）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 vmsplice）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/splice.c:1580
- **相关内核符号：** sys_vmsplice

### syscall move_pages (nr=533)

- **路径：** int $533 (x32, move_pages)
- **类型：** 系统调用
- **范围：** nr 533；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 move_pages）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 move_pages）行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/migrate.c:2618
- **相关内核符号：** sys_move_pages

### syscall preadv (nr=534)

- **路径：** int $534 (x32, preadv)
- **类型：** 系统调用
- **范围：** nr 534；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 preadv）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 preadv）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/read_write.c:1207
- **相关内核符号：** compat_sys_preadv64

### syscall pwritev (nr=535)

- **路径：** int $535 (x32, pwritev)
- **类型：** 系统调用
- **范围：** nr 535；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 pwritev）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 pwritev）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/read_write.c:1227
- **相关内核符号：** compat_sys_pwritev64

### syscall rt_tgsigqueueinfo (nr=536)

- **路径：** int $536 (x32, rt_tgsigqueueinfo)
- **类型：** 系统调用
- **范围：** nr 536；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 rt_tgsigqueueinfo）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 rt_tgsigqueueinfo）行为（进程/文件/内存/网络/调度）
- **相关源码：** kernel/signal.c:4331
- **相关内核符号：** compat_sys_rt_tgsigqueueinfo

### syscall recvmmsg (nr=537)

- **路径：** int $537 (x32, recvmmsg)
- **类型：** 系统调用
- **范围：** nr 537；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 recvmmsg）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 recvmmsg）行为（进程/文件/内存/网络/调度）
- **相关源码：** net/socket.c:3131
- **相关内核符号：** compat_sys_recvmmsg_time64

### syscall sendmmsg (nr=538)

- **路径：** int $538 (x32, sendmmsg)
- **类型：** 系统调用
- **范围：** nr 538；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 sendmmsg）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 sendmmsg）行为（进程/文件/内存/网络/调度）
- **相关源码：** net/compat.c:364
- **相关内核符号：** compat_sys_sendmmsg

### syscall process_vm_readv (nr=539)

- **路径：** int $539 (x32, process_vm_readv)
- **类型：** 系统调用
- **范围：** nr 539；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 process_vm_readv）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 process_vm_readv）行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/process_vm_access.c:292
- **相关内核符号：** sys_process_vm_readv

### syscall process_vm_writev (nr=540)

- **路径：** int $540 (x32, process_vm_writev)
- **类型：** 系统调用
- **范围：** nr 540；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 process_vm_writev）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 process_vm_writev）行为（进程/文件/内存/网络/调度）
- **相关源码：** mm/process_vm_access.c:299
- **相关内核符号：** sys_process_vm_writev

### syscall setsockopt (nr=541)

- **路径：** int $541 (x32, setsockopt)
- **类型：** 系统调用
- **范围：** nr 541；参数/返回见签名
- **默认值：** -
- **含义：** 设置套接字选项
- **AI 控制用途：** AI 可通过 syscall 触发/拦截设置套接字选项行为（进程/文件/内存/网络/调度）
- **相关源码：** net/socket.c:2442
- **相关内核符号：** sys_setsockopt

### syscall getsockopt (nr=542)

- **路径：** int $542 (x32, getsockopt)
- **类型：** 系统调用
- **范围：** nr 542；参数/返回见签名
- **默认值：** -
- **含义：** 读取套接字选项
- **AI 控制用途：** AI 可通过 syscall 触发/拦截读取套接字选项行为（进程/文件/内存/网络/调度）
- **相关源码：** net/socket.c:2508
- **相关内核符号：** sys_getsockopt

### syscall io_setup (nr=543)

- **路径：** int $543 (x32, io_setup)
- **类型：** 系统调用
- **范围：** nr 543；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 io_setup）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 io_setup）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/aio.c:1386
- **相关内核符号：** compat_sys_io_setup

### syscall io_submit (nr=544)

- **路径：** int $544 (x32, io_submit)
- **类型：** 系统调用
- **范围：** nr 544；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 io_submit）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 io_submit）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/aio.c:2105
- **相关内核符号：** compat_sys_io_submit

### syscall execveat (nr=545)

- **路径：** int $545 (x32, execveat)
- **类型：** 系统调用
- **范围：** nr 545；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 execveat）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 execveat）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/exec.c:2180
- **相关内核符号：** compat_sys_execveat

### syscall preadv2 (nr=546)

- **路径：** int $546 (x32, preadv2)
- **类型：** 系统调用
- **范围：** nr 546；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 preadv2）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 preadv2）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/read_write.c:1215
- **相关内核符号：** compat_sys_preadv64v2

### syscall pwritev2 (nr=547)

- **路径：** int $547 (x32, pwritev2)
- **类型：** 系统调用
- **范围：** nr 547；参数/返回见签名
- **默认值：** -
- **含义：** Linux 系统调用（详见 man 2 pwritev2）
- **AI 控制用途：** AI 可通过 syscall 触发/拦截Linux 系统调用（详见 man 2 pwritev2）行为（进程/文件/内存/网络/调度）
- **相关源码：** fs/read_write.c:1235
- **相关内核符号：** compat_sys_pwritev64v2

