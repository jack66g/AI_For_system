# 12 错误码索引

> **文档类别：** 全部 errno + enum ai_error｜**生成方式：** include/uapi/asm-generic/errno*.h + AIKernel/core/ai_types.h enum ai_error｜**生成日期：** 2026-08-13
> **条目格式：** 本文件条目遵循《agent/00_AI_函数调用接口指南.md》接口登记规范，
> 每条含「路径/类型/范围/默认值/含义/AI 控制用途/相关源码/相关内核符号」八字段，
> AI 自动化解析必需。文档更新流程：代码改造完成 → 更新本文件对应条目 → 重建索引。
>

### EPERM

- **路径：** errno EPERM
- **类型：** errno 错误码
- **范围：** 值=1（< 4096）
- **默认值：** -
- **含义：** Operation not permitted
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** EPERM

### ENOENT

- **路径：** errno ENOENT
- **类型：** errno 错误码
- **范围：** 值=2（< 4096）
- **默认值：** -
- **含义：** No such file or directory
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** ENOENT

### ESRCH

- **路径：** errno ESRCH
- **类型：** errno 错误码
- **范围：** 值=3（< 4096）
- **默认值：** -
- **含义：** No such process
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** ESRCH

### EINTR

- **路径：** errno EINTR
- **类型：** errno 错误码
- **范围：** 值=4（< 4096）
- **默认值：** -
- **含义：** Interrupted system call
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** EINTR

### EIO

- **路径：** errno EIO
- **类型：** errno 错误码
- **范围：** 值=5（< 4096）
- **默认值：** -
- **含义：** I/O error
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** EIO

### ENXIO

- **路径：** errno ENXIO
- **类型：** errno 错误码
- **范围：** 值=6（< 4096）
- **默认值：** -
- **含义：** No such device or address
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** ENXIO

### E2BIG

- **路径：** errno E2BIG
- **类型：** errno 错误码
- **范围：** 值=7（< 4096）
- **默认值：** -
- **含义：** Argument list too long
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** E2BIG

### ENOEXEC

- **路径：** errno ENOEXEC
- **类型：** errno 错误码
- **范围：** 值=8（< 4096）
- **默认值：** -
- **含义：** Exec format error
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** ENOEXEC

### EBADF

- **路径：** errno EBADF
- **类型：** errno 错误码
- **范围：** 值=9（< 4096）
- **默认值：** -
- **含义：** Bad file number
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** EBADF

### ECHILD

- **路径：** errno ECHILD
- **类型：** errno 错误码
- **范围：** 值=10（< 4096）
- **默认值：** -
- **含义：** No child processes
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** ECHILD

### EAGAIN

- **路径：** errno EAGAIN
- **类型：** errno 错误码
- **范围：** 值=11（< 4096）
- **默认值：** -
- **含义：** Try again
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** EAGAIN

### ENOMEM

- **路径：** errno ENOMEM
- **类型：** errno 错误码
- **范围：** 值=12（< 4096）
- **默认值：** -
- **含义：** Out of memory
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** ENOMEM

### EACCES

- **路径：** errno EACCES
- **类型：** errno 错误码
- **范围：** 值=13（< 4096）
- **默认值：** -
- **含义：** Permission denied
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** EACCES

### EFAULT

- **路径：** errno EFAULT
- **类型：** errno 错误码
- **范围：** 值=14（< 4096）
- **默认值：** -
- **含义：** Bad address
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** EFAULT

### ENOTBLK

- **路径：** errno ENOTBLK
- **类型：** errno 错误码
- **范围：** 值=15（< 4096）
- **默认值：** -
- **含义：** Block device required
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** ENOTBLK

### EBUSY

- **路径：** errno EBUSY
- **类型：** errno 错误码
- **范围：** 值=16（< 4096）
- **默认值：** -
- **含义：** Device or resource busy
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** EBUSY

### EEXIST

- **路径：** errno EEXIST
- **类型：** errno 错误码
- **范围：** 值=17（< 4096）
- **默认值：** -
- **含义：** File exists
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** EEXIST

### EXDEV

- **路径：** errno EXDEV
- **类型：** errno 错误码
- **范围：** 值=18（< 4096）
- **默认值：** -
- **含义：** Cross-device link
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** EXDEV

### ENODEV

- **路径：** errno ENODEV
- **类型：** errno 错误码
- **范围：** 值=19（< 4096）
- **默认值：** -
- **含义：** No such device
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** ENODEV

### ENOTDIR

- **路径：** errno ENOTDIR
- **类型：** errno 错误码
- **范围：** 值=20（< 4096）
- **默认值：** -
- **含义：** Not a directory
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** ENOTDIR

### EISDIR

- **路径：** errno EISDIR
- **类型：** errno 错误码
- **范围：** 值=21（< 4096）
- **默认值：** -
- **含义：** Is a directory
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** EISDIR

### EINVAL

- **路径：** errno EINVAL
- **类型：** errno 错误码
- **范围：** 值=22（< 4096）
- **默认值：** -
- **含义：** Invalid argument
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** EINVAL

### ENFILE

- **路径：** errno ENFILE
- **类型：** errno 错误码
- **范围：** 值=23（< 4096）
- **默认值：** -
- **含义：** File table overflow
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** ENFILE

### EMFILE

- **路径：** errno EMFILE
- **类型：** errno 错误码
- **范围：** 值=24（< 4096）
- **默认值：** -
- **含义：** Too many open files
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** EMFILE

### ENOTTY

- **路径：** errno ENOTTY
- **类型：** errno 错误码
- **范围：** 值=25（< 4096）
- **默认值：** -
- **含义：** Not a typewriter
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** ENOTTY

### ETXTBSY

- **路径：** errno ETXTBSY
- **类型：** errno 错误码
- **范围：** 值=26（< 4096）
- **默认值：** -
- **含义：** Text file busy
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** ETXTBSY

### EFBIG

- **路径：** errno EFBIG
- **类型：** errno 错误码
- **范围：** 值=27（< 4096）
- **默认值：** -
- **含义：** File too large
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** EFBIG

### ENOSPC

- **路径：** errno ENOSPC
- **类型：** errno 错误码
- **范围：** 值=28（< 4096）
- **默认值：** -
- **含义：** No space left on device
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** ENOSPC

### ESPIPE

- **路径：** errno ESPIPE
- **类型：** errno 错误码
- **范围：** 值=29（< 4096）
- **默认值：** -
- **含义：** Illegal seek
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** ESPIPE

### EROFS

- **路径：** errno EROFS
- **类型：** errno 错误码
- **范围：** 值=30（< 4096）
- **默认值：** -
- **含义：** Read-only file system
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** EROFS

### EMLINK

- **路径：** errno EMLINK
- **类型：** errno 错误码
- **范围：** 值=31（< 4096）
- **默认值：** -
- **含义：** Too many links
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** EMLINK

### EPIPE

- **路径：** errno EPIPE
- **类型：** errno 错误码
- **范围：** 值=32（< 4096）
- **默认值：** -
- **含义：** Broken pipe
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** EPIPE

### EDOM

- **路径：** errno EDOM
- **类型：** errno 错误码
- **范围：** 值=33（< 4096）
- **默认值：** -
- **含义：** Math argument out of domain of func
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** EDOM

### ERANGE

- **路径：** errno ERANGE
- **类型：** errno 错误码
- **范围：** 值=34（< 4096）
- **默认值：** -
- **含义：** Math result not representable
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno-base.h
- **相关内核符号：** ERANGE

### EDEADLK

- **路径：** errno EDEADLK
- **类型：** errno 错误码
- **范围：** 值=35（< 4096）
- **默认值：** -
- **含义：** Resource deadlock would occur
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EDEADLK

### ENAMETOOLONG

- **路径：** errno ENAMETOOLONG
- **类型：** errno 错误码
- **范围：** 值=36（< 4096）
- **默认值：** -
- **含义：** File name too long
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ENAMETOOLONG

### ENOLCK

- **路径：** errno ENOLCK
- **类型：** errno 错误码
- **范围：** 值=37（< 4096）
- **默认值：** -
- **含义：** No record locks available
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ENOLCK

### ENOSYS

- **路径：** errno ENOSYS
- **类型：** errno 错误码
- **范围：** 值=38（< 4096）
- **默认值：** -
- **含义：** Invalid system call number
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ENOSYS

### ENOTEMPTY

- **路径：** errno ENOTEMPTY
- **类型：** errno 错误码
- **范围：** 值=39（< 4096）
- **默认值：** -
- **含义：** Directory not empty
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ENOTEMPTY

### ELOOP

- **路径：** errno ELOOP
- **类型：** errno 错误码
- **范围：** 值=40（< 4096）
- **默认值：** -
- **含义：** Too many symbolic links encountered
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ELOOP

### ENOMSG

- **路径：** errno ENOMSG
- **类型：** errno 错误码
- **范围：** 值=42（< 4096）
- **默认值：** -
- **含义：** No message of desired type
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ENOMSG

### EIDRM

- **路径：** errno EIDRM
- **类型：** errno 错误码
- **范围：** 值=43（< 4096）
- **默认值：** -
- **含义：** Identifier removed
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EIDRM

### ECHRNG

- **路径：** errno ECHRNG
- **类型：** errno 错误码
- **范围：** 值=44（< 4096）
- **默认值：** -
- **含义：** Channel number out of range
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ECHRNG

### EL2NSYNC

- **路径：** errno EL2NSYNC
- **类型：** errno 错误码
- **范围：** 值=45（< 4096）
- **默认值：** -
- **含义：** Level 2 not synchronized
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EL2NSYNC

### EL3HLT

- **路径：** errno EL3HLT
- **类型：** errno 错误码
- **范围：** 值=46（< 4096）
- **默认值：** -
- **含义：** Level 3 halted
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EL3HLT

### EL3RST

- **路径：** errno EL3RST
- **类型：** errno 错误码
- **范围：** 值=47（< 4096）
- **默认值：** -
- **含义：** Level 3 reset
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EL3RST

### ELNRNG

- **路径：** errno ELNRNG
- **类型：** errno 错误码
- **范围：** 值=48（< 4096）
- **默认值：** -
- **含义：** Link number out of range
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ELNRNG

### EUNATCH

- **路径：** errno EUNATCH
- **类型：** errno 错误码
- **范围：** 值=49（< 4096）
- **默认值：** -
- **含义：** Protocol driver not attached
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EUNATCH

### ENOCSI

- **路径：** errno ENOCSI
- **类型：** errno 错误码
- **范围：** 值=50（< 4096）
- **默认值：** -
- **含义：** No CSI structure available
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ENOCSI

### EL2HLT

- **路径：** errno EL2HLT
- **类型：** errno 错误码
- **范围：** 值=51（< 4096）
- **默认值：** -
- **含义：** Level 2 halted
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EL2HLT

### EBADE

- **路径：** errno EBADE
- **类型：** errno 错误码
- **范围：** 值=52（< 4096）
- **默认值：** -
- **含义：** Invalid exchange
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EBADE

### EBADR

- **路径：** errno EBADR
- **类型：** errno 错误码
- **范围：** 值=53（< 4096）
- **默认值：** -
- **含义：** Invalid request descriptor
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EBADR

### EXFULL

- **路径：** errno EXFULL
- **类型：** errno 错误码
- **范围：** 值=54（< 4096）
- **默认值：** -
- **含义：** Exchange full
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EXFULL

### ENOANO

- **路径：** errno ENOANO
- **类型：** errno 错误码
- **范围：** 值=55（< 4096）
- **默认值：** -
- **含义：** No anode
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ENOANO

### EBADRQC

- **路径：** errno EBADRQC
- **类型：** errno 错误码
- **范围：** 值=56（< 4096）
- **默认值：** -
- **含义：** Invalid request code
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EBADRQC

### EBADSLT

- **路径：** errno EBADSLT
- **类型：** errno 错误码
- **范围：** 值=57（< 4096）
- **默认值：** -
- **含义：** Invalid slot
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EBADSLT

### EBFONT

- **路径：** errno EBFONT
- **类型：** errno 错误码
- **范围：** 值=59（< 4096）
- **默认值：** -
- **含义：** Bad font file format
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EBFONT

### ENOSTR

- **路径：** errno ENOSTR
- **类型：** errno 错误码
- **范围：** 值=60（< 4096）
- **默认值：** -
- **含义：** Device not a stream
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ENOSTR

### ENODATA

- **路径：** errno ENODATA
- **类型：** errno 错误码
- **范围：** 值=61（< 4096）
- **默认值：** -
- **含义：** No data available
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ENODATA

### ETIME

- **路径：** errno ETIME
- **类型：** errno 错误码
- **范围：** 值=62（< 4096）
- **默认值：** -
- **含义：** Timer expired
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ETIME

### ENOSR

- **路径：** errno ENOSR
- **类型：** errno 错误码
- **范围：** 值=63（< 4096）
- **默认值：** -
- **含义：** Out of streams resources
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ENOSR

### ENONET

- **路径：** errno ENONET
- **类型：** errno 错误码
- **范围：** 值=64（< 4096）
- **默认值：** -
- **含义：** Machine is not on the network
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ENONET

### ENOPKG

- **路径：** errno ENOPKG
- **类型：** errno 错误码
- **范围：** 值=65（< 4096）
- **默认值：** -
- **含义：** Package not installed
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ENOPKG

### EREMOTE

- **路径：** errno EREMOTE
- **类型：** errno 错误码
- **范围：** 值=66（< 4096）
- **默认值：** -
- **含义：** Object is remote
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EREMOTE

### ENOLINK

- **路径：** errno ENOLINK
- **类型：** errno 错误码
- **范围：** 值=67（< 4096）
- **默认值：** -
- **含义：** Link has been severed
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ENOLINK

### EADV

- **路径：** errno EADV
- **类型：** errno 错误码
- **范围：** 值=68（< 4096）
- **默认值：** -
- **含义：** Advertise error
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EADV

### ESRMNT

- **路径：** errno ESRMNT
- **类型：** errno 错误码
- **范围：** 值=69（< 4096）
- **默认值：** -
- **含义：** Srmount error
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ESRMNT

### ECOMM

- **路径：** errno ECOMM
- **类型：** errno 错误码
- **范围：** 值=70（< 4096）
- **默认值：** -
- **含义：** Communication error on send
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ECOMM

### EPROTO

- **路径：** errno EPROTO
- **类型：** errno 错误码
- **范围：** 值=71（< 4096）
- **默认值：** -
- **含义：** Protocol error
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EPROTO

### EMULTIHOP

- **路径：** errno EMULTIHOP
- **类型：** errno 错误码
- **范围：** 值=72（< 4096）
- **默认值：** -
- **含义：** Multihop attempted
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EMULTIHOP

### EDOTDOT

- **路径：** errno EDOTDOT
- **类型：** errno 错误码
- **范围：** 值=73（< 4096）
- **默认值：** -
- **含义：** RFS specific error
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EDOTDOT

### EBADMSG

- **路径：** errno EBADMSG
- **类型：** errno 错误码
- **范围：** 值=74（< 4096）
- **默认值：** -
- **含义：** Not a data message
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EBADMSG

### EOVERFLOW

- **路径：** errno EOVERFLOW
- **类型：** errno 错误码
- **范围：** 值=75（< 4096）
- **默认值：** -
- **含义：** Value too large for defined data type
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EOVERFLOW

### ENOTUNIQ

- **路径：** errno ENOTUNIQ
- **类型：** errno 错误码
- **范围：** 值=76（< 4096）
- **默认值：** -
- **含义：** Name not unique on network
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ENOTUNIQ

### EBADFD

- **路径：** errno EBADFD
- **类型：** errno 错误码
- **范围：** 值=77（< 4096）
- **默认值：** -
- **含义：** File descriptor in bad state
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EBADFD

### EREMCHG

- **路径：** errno EREMCHG
- **类型：** errno 错误码
- **范围：** 值=78（< 4096）
- **默认值：** -
- **含义：** Remote address changed
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EREMCHG

### ELIBACC

- **路径：** errno ELIBACC
- **类型：** errno 错误码
- **范围：** 值=79（< 4096）
- **默认值：** -
- **含义：** Can not access a needed shared library
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ELIBACC

### ELIBBAD

- **路径：** errno ELIBBAD
- **类型：** errno 错误码
- **范围：** 值=80（< 4096）
- **默认值：** -
- **含义：** Accessing a corrupted shared library
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ELIBBAD

### ELIBSCN

- **路径：** errno ELIBSCN
- **类型：** errno 错误码
- **范围：** 值=81（< 4096）
- **默认值：** -
- **含义：** .lib section in a.out corrupted
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ELIBSCN

### ELIBMAX

- **路径：** errno ELIBMAX
- **类型：** errno 错误码
- **范围：** 值=82（< 4096）
- **默认值：** -
- **含义：** Attempting to link in too many shared libraries
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ELIBMAX

### ELIBEXEC

- **路径：** errno ELIBEXEC
- **类型：** errno 错误码
- **范围：** 值=83（< 4096）
- **默认值：** -
- **含义：** Cannot exec a shared library directly
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ELIBEXEC

### EILSEQ

- **路径：** errno EILSEQ
- **类型：** errno 错误码
- **范围：** 值=84（< 4096）
- **默认值：** -
- **含义：** Illegal byte sequence
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EILSEQ

### ERESTART

- **路径：** errno ERESTART
- **类型：** errno 错误码
- **范围：** 值=85（< 4096）
- **默认值：** -
- **含义：** Interrupted system call should be restarted
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ERESTART

### ESTRPIPE

- **路径：** errno ESTRPIPE
- **类型：** errno 错误码
- **范围：** 值=86（< 4096）
- **默认值：** -
- **含义：** Streams pipe error
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ESTRPIPE

### EUSERS

- **路径：** errno EUSERS
- **类型：** errno 错误码
- **范围：** 值=87（< 4096）
- **默认值：** -
- **含义：** Too many users
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EUSERS

### ENOTSOCK

- **路径：** errno ENOTSOCK
- **类型：** errno 错误码
- **范围：** 值=88（< 4096）
- **默认值：** -
- **含义：** Socket operation on non-socket
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ENOTSOCK

### EDESTADDRREQ

- **路径：** errno EDESTADDRREQ
- **类型：** errno 错误码
- **范围：** 值=89（< 4096）
- **默认值：** -
- **含义：** Destination address required
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EDESTADDRREQ

### EMSGSIZE

- **路径：** errno EMSGSIZE
- **类型：** errno 错误码
- **范围：** 值=90（< 4096）
- **默认值：** -
- **含义：** Message too long
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EMSGSIZE

### EPROTOTYPE

- **路径：** errno EPROTOTYPE
- **类型：** errno 错误码
- **范围：** 值=91（< 4096）
- **默认值：** -
- **含义：** Protocol wrong type for socket
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EPROTOTYPE

### ENOPROTOOPT

- **路径：** errno ENOPROTOOPT
- **类型：** errno 错误码
- **范围：** 值=92（< 4096）
- **默认值：** -
- **含义：** Protocol not available
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ENOPROTOOPT

### EPROTONOSUPPORT

- **路径：** errno EPROTONOSUPPORT
- **类型：** errno 错误码
- **范围：** 值=93（< 4096）
- **默认值：** -
- **含义：** Protocol not supported
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EPROTONOSUPPORT

### ESOCKTNOSUPPORT

- **路径：** errno ESOCKTNOSUPPORT
- **类型：** errno 错误码
- **范围：** 值=94（< 4096）
- **默认值：** -
- **含义：** Socket type not supported
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ESOCKTNOSUPPORT

### EOPNOTSUPP

- **路径：** errno EOPNOTSUPP
- **类型：** errno 错误码
- **范围：** 值=95（< 4096）
- **默认值：** -
- **含义：** Operation not supported on transport endpoint
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EOPNOTSUPP

### EPFNOSUPPORT

- **路径：** errno EPFNOSUPPORT
- **类型：** errno 错误码
- **范围：** 值=96（< 4096）
- **默认值：** -
- **含义：** Protocol family not supported
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EPFNOSUPPORT

### EAFNOSUPPORT

- **路径：** errno EAFNOSUPPORT
- **类型：** errno 错误码
- **范围：** 值=97（< 4096）
- **默认值：** -
- **含义：** Address family not supported by protocol
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EAFNOSUPPORT

### EADDRINUSE

- **路径：** errno EADDRINUSE
- **类型：** errno 错误码
- **范围：** 值=98（< 4096）
- **默认值：** -
- **含义：** Address already in use
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EADDRINUSE

### EADDRNOTAVAIL

- **路径：** errno EADDRNOTAVAIL
- **类型：** errno 错误码
- **范围：** 值=99（< 4096）
- **默认值：** -
- **含义：** Cannot assign requested address
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EADDRNOTAVAIL

### ENETDOWN

- **路径：** errno ENETDOWN
- **类型：** errno 错误码
- **范围：** 值=100（< 4096）
- **默认值：** -
- **含义：** Network is down
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ENETDOWN

### ENETUNREACH

- **路径：** errno ENETUNREACH
- **类型：** errno 错误码
- **范围：** 值=101（< 4096）
- **默认值：** -
- **含义：** Network is unreachable
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ENETUNREACH

### ENETRESET

- **路径：** errno ENETRESET
- **类型：** errno 错误码
- **范围：** 值=102（< 4096）
- **默认值：** -
- **含义：** Network dropped connection because of reset
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ENETRESET

### ECONNABORTED

- **路径：** errno ECONNABORTED
- **类型：** errno 错误码
- **范围：** 值=103（< 4096）
- **默认值：** -
- **含义：** Software caused connection abort
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ECONNABORTED

### ECONNRESET

- **路径：** errno ECONNRESET
- **类型：** errno 错误码
- **范围：** 值=104（< 4096）
- **默认值：** -
- **含义：** Connection reset by peer
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ECONNRESET

### ENOBUFS

- **路径：** errno ENOBUFS
- **类型：** errno 错误码
- **范围：** 值=105（< 4096）
- **默认值：** -
- **含义：** No buffer space available
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ENOBUFS

### EISCONN

- **路径：** errno EISCONN
- **类型：** errno 错误码
- **范围：** 值=106（< 4096）
- **默认值：** -
- **含义：** Transport endpoint is already connected
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EISCONN

### ENOTCONN

- **路径：** errno ENOTCONN
- **类型：** errno 错误码
- **范围：** 值=107（< 4096）
- **默认值：** -
- **含义：** Transport endpoint is not connected
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ENOTCONN

### ESHUTDOWN

- **路径：** errno ESHUTDOWN
- **类型：** errno 错误码
- **范围：** 值=108（< 4096）
- **默认值：** -
- **含义：** Cannot send after transport endpoint shutdown
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ESHUTDOWN

### ETOOMANYREFS

- **路径：** errno ETOOMANYREFS
- **类型：** errno 错误码
- **范围：** 值=109（< 4096）
- **默认值：** -
- **含义：** Too many references: cannot splice
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ETOOMANYREFS

### ETIMEDOUT

- **路径：** errno ETIMEDOUT
- **类型：** errno 错误码
- **范围：** 值=110（< 4096）
- **默认值：** -
- **含义：** Connection timed out
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ETIMEDOUT

### ECONNREFUSED

- **路径：** errno ECONNREFUSED
- **类型：** errno 错误码
- **范围：** 值=111（< 4096）
- **默认值：** -
- **含义：** Connection refused
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ECONNREFUSED

### EHOSTDOWN

- **路径：** errno EHOSTDOWN
- **类型：** errno 错误码
- **范围：** 值=112（< 4096）
- **默认值：** -
- **含义：** Host is down
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EHOSTDOWN

### EHOSTUNREACH

- **路径：** errno EHOSTUNREACH
- **类型：** errno 错误码
- **范围：** 值=113（< 4096）
- **默认值：** -
- **含义：** No route to host
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EHOSTUNREACH

### EALREADY

- **路径：** errno EALREADY
- **类型：** errno 错误码
- **范围：** 值=114（< 4096）
- **默认值：** -
- **含义：** Operation already in progress
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EALREADY

### EINPROGRESS

- **路径：** errno EINPROGRESS
- **类型：** errno 错误码
- **范围：** 值=115（< 4096）
- **默认值：** -
- **含义：** Operation now in progress
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EINPROGRESS

### ESTALE

- **路径：** errno ESTALE
- **类型：** errno 错误码
- **范围：** 值=116（< 4096）
- **默认值：** -
- **含义：** Stale file handle
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ESTALE

### EUCLEAN

- **路径：** errno EUCLEAN
- **类型：** errno 错误码
- **范围：** 值=117（< 4096）
- **默认值：** -
- **含义：** Structure needs cleaning
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EUCLEAN

### ENOTNAM

- **路径：** errno ENOTNAM
- **类型：** errno 错误码
- **范围：** 值=118（< 4096）
- **默认值：** -
- **含义：** Not a XENIX named type file
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ENOTNAM

### ENAVAIL

- **路径：** errno ENAVAIL
- **类型：** errno 错误码
- **范围：** 值=119（< 4096）
- **默认值：** -
- **含义：** No XENIX semaphores available
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ENAVAIL

### EISNAM

- **路径：** errno EISNAM
- **类型：** errno 错误码
- **范围：** 值=120（< 4096）
- **默认值：** -
- **含义：** Is a named type file
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EISNAM

### EREMOTEIO

- **路径：** errno EREMOTEIO
- **类型：** errno 错误码
- **范围：** 值=121（< 4096）
- **默认值：** -
- **含义：** Remote I/O error
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EREMOTEIO

### EDQUOT

- **路径：** errno EDQUOT
- **类型：** errno 错误码
- **范围：** 值=122（< 4096）
- **默认值：** -
- **含义：** Quota exceeded
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EDQUOT

### ENOMEDIUM

- **路径：** errno ENOMEDIUM
- **类型：** errno 错误码
- **范围：** 值=123（< 4096）
- **默认值：** -
- **含义：** No medium found
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ENOMEDIUM

### EMEDIUMTYPE

- **路径：** errno EMEDIUMTYPE
- **类型：** errno 错误码
- **范围：** 值=124（< 4096）
- **默认值：** -
- **含义：** Wrong medium type
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EMEDIUMTYPE

### ECANCELED

- **路径：** errno ECANCELED
- **类型：** errno 错误码
- **范围：** 值=125（< 4096）
- **默认值：** -
- **含义：** Operation Canceled
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ECANCELED

### ENOKEY

- **路径：** errno ENOKEY
- **类型：** errno 错误码
- **范围：** 值=126（< 4096）
- **默认值：** -
- **含义：** Required key not available
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ENOKEY

### EKEYEXPIRED

- **路径：** errno EKEYEXPIRED
- **类型：** errno 错误码
- **范围：** 值=127（< 4096）
- **默认值：** -
- **含义：** Key has expired
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EKEYEXPIRED

### EKEYREVOKED

- **路径：** errno EKEYREVOKED
- **类型：** errno 错误码
- **范围：** 值=128（< 4096）
- **默认值：** -
- **含义：** Key has been revoked
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EKEYREVOKED

### EKEYREJECTED

- **路径：** errno EKEYREJECTED
- **类型：** errno 错误码
- **范围：** 值=129（< 4096）
- **默认值：** -
- **含义：** Key was rejected by service
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EKEYREJECTED

### EOWNERDEAD

- **路径：** errno EOWNERDEAD
- **类型：** errno 错误码
- **范围：** 值=130（< 4096）
- **默认值：** -
- **含义：** Owner died
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EOWNERDEAD

### ENOTRECOVERABLE

- **路径：** errno ENOTRECOVERABLE
- **类型：** errno 错误码
- **范围：** 值=131（< 4096）
- **默认值：** -
- **含义：** State not recoverable
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ENOTRECOVERABLE

### ERFKILL

- **路径：** errno ERFKILL
- **类型：** errno 错误码
- **范围：** 值=132（< 4096）
- **默认值：** -
- **含义：** Operation not possible due to RF-kill
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** ERFKILL

### EHWPOISON

- **路径：** errno EHWPOISON
- **类型：** errno 错误码
- **范围：** 值=133（< 4096）
- **默认值：** -
- **含义：** Memory page has hardware error
- **AI 控制用途：** AI 决策/接口返回值对照（ai_error_to_errno 映射用）
- **相关源码：** include/uapi/asm-generic/errno.h
- **相关内核符号：** EHWPOISON

### AI_ERR_GENERIC

- **路径：** enum ai_error AI_ERR_GENERIC
- **类型：** ai_error 错误码
- **范围：** 值=-1
- **默认值：** -
- **含义：** 通用错误
- **AI 控制用途：** AI 接口统一返回码（0=成功，负值=错误）
- **相关源码：** AIKernel/core/ai_types.h
- **相关内核符号：** AI_ERR_GENERIC

### AI_ERR_NO_CONFIG

- **路径：** enum ai_error AI_ERR_NO_CONFIG
- **类型：** ai_error 错误码
- **范围：** 值=-2
- **默认值：** -
- **含义：** 配置不存在
- **AI 控制用途：** AI 接口统一返回码（0=成功，负值=错误）
- **相关源码：** AIKernel/core/ai_types.h
- **相关内核符号：** AI_ERR_NO_CONFIG

### AI_ERR_NO_PROVIDER

- **路径：** enum ai_error AI_ERR_NO_PROVIDER
- **类型：** ai_error 错误码
- **范围：** 值=-3
- **默认值：** -
- **含义：** Provider 未配置
- **AI 控制用途：** AI 接口统一返回码（0=成功，负值=错误）
- **相关源码：** AIKernel/core/ai_types.h
- **相关内核符号：** AI_ERR_NO_PROVIDER

### AI_ERR_NO_MODEL

- **路径：** enum ai_error AI_ERR_NO_MODEL
- **类型：** ai_error 错误码
- **范围：** 值=-4
- **默认值：** -
- **含义：** 模型未选择/未加载
- **AI 控制用途：** AI 接口统一返回码（0=成功，负值=错误）
- **相关源码：** AIKernel/core/ai_types.h
- **相关内核符号：** AI_ERR_NO_MODEL

### AI_ERR_NETWORK

- **路径：** enum ai_error AI_ERR_NETWORK
- **类型：** ai_error 错误码
- **范围：** 值=-5
- **默认值：** -
- **含义：** 网络错误
- **AI 控制用途：** AI 接口统一返回码（0=成功，负值=错误）
- **相关源码：** AIKernel/core/ai_types.h
- **相关内核符号：** AI_ERR_NETWORK

### AI_ERR_API

- **路径：** enum ai_error AI_ERR_API
- **类型：** ai_error 错误码
- **范围：** 值=-6
- **默认值：** -
- **含义：** API 返回错误
- **AI 控制用途：** AI 接口统一返回码（0=成功，负值=错误）
- **相关源码：** AIKernel/core/ai_types.h
- **相关内核符号：** AI_ERR_API

### AI_ERR_AUTH

- **路径：** enum ai_error AI_ERR_AUTH
- **类型：** ai_error 错误码
- **范围：** 值=-7
- **默认值：** -
- **含义：** 认证失败
- **AI 控制用途：** AI 接口统一返回码（0=成功，负值=错误）
- **相关源码：** AIKernel/core/ai_types.h
- **相关内核符号：** AI_ERR_AUTH

### AI_ERR_CONFIG

- **路径：** enum ai_error AI_ERR_CONFIG
- **类型：** ai_error 错误码
- **范围：** 值=-8
- **默认值：** -
- **含义：** 配置错误
- **AI 控制用途：** AI 接口统一返回码（0=成功，负值=错误）
- **相关源码：** AIKernel/core/ai_types.h
- **相关内核符号：** AI_ERR_CONFIG

### AI_ERR_MEMORY

- **路径：** enum ai_error AI_ERR_MEMORY
- **类型：** ai_error 错误码
- **范围：** 值=-9
- **默认值：** -
- **含义：** 内存分配失败
- **AI 控制用途：** AI 接口统一返回码（0=成功，负值=错误）
- **相关源码：** AIKernel/core/ai_types.h
- **相关内核符号：** AI_ERR_MEMORY

### AI_ERR_NOT_FOUND

- **路径：** enum ai_error AI_ERR_NOT_FOUND
- **类型：** ai_error 错误码
- **范围：** 值=-10
- **默认值：** -
- **含义：** 资源未找到
- **AI 控制用途：** AI 接口统一返回码（0=成功，负值=错误）
- **相关源码：** AIKernel/core/ai_types.h
- **相关内核符号：** AI_ERR_NOT_FOUND

### AI_ERR_NOT_IMPLEMENTED

- **路径：** enum ai_error AI_ERR_NOT_IMPLEMENTED
- **类型：** ai_error 错误码
- **范围：** 值=-11
- **默认值：** -
- **含义：** 功能未实现
- **AI 控制用途：** AI 接口统一返回码（0=成功，负值=错误）
- **相关源码：** AIKernel/core/ai_types.h
- **相关内核符号：** AI_ERR_NOT_IMPLEMENTED

### AI_ERR_INVALID_ARG

- **路径：** enum ai_error AI_ERR_INVALID_ARG
- **类型：** ai_error 错误码
- **范围：** 值=-12
- **默认值：** -
- **含义：** 无效参数
- **AI 控制用途：** AI 接口统一返回码（0=成功，负值=错误）
- **相关源码：** AIKernel/core/ai_types.h
- **相关内核符号：** AI_ERR_INVALID_ARG

### AI_ERR_STORAGE

- **路径：** enum ai_error AI_ERR_STORAGE
- **类型：** ai_error 错误码
- **范围：** 值=-13
- **默认值：** -
- **含义：** 存储错误
- **AI 控制用途：** AI 接口统一返回码（0=成功，负值=错误）
- **相关源码：** AIKernel/core/ai_types.h
- **相关内核符号：** AI_ERR_STORAGE

### AI_ERR_PARSE

- **路径：** enum ai_error AI_ERR_PARSE
- **类型：** ai_error 错误码
- **范围：** 值=-14
- **默认值：** -
- **含义：** 解析错误
- **AI 控制用途：** AI 接口统一返回码（0=成功，负值=错误）
- **相关源码：** AIKernel/core/ai_types.h
- **相关内核符号：** AI_ERR_PARSE

### AI_ERR_BUSY

- **路径：** enum ai_error AI_ERR_BUSY
- **类型：** ai_error 错误码
- **范围：** 值=-15
- **默认值：** -
- **含义：** 资源忙
- **AI 控制用途：** AI 接口统一返回码（0=成功，负值=错误）
- **相关源码：** AIKernel/core/ai_types.h
- **相关内核符号：** AI_ERR_BUSY

### AI_ERR_RING_FULL

- **路径：** enum ai_error AI_ERR_RING_FULL
- **类型：** ai_error 错误码
- **范围：** 值=-16
- **默认值：** -
- **含义：** 遥测 ring buffer 满（记录被丢弃）
- **AI 控制用途：** AI 接口统一返回码（0=成功，负值=错误）
- **相关源码：** AIKernel/core/ai_types.h
- **相关内核符号：** AI_ERR_RING_FULL

### AI_ERR_DISABLED

- **路径：** enum ai_error AI_ERR_DISABLED
- **类型：** ai_error 错误码
- **范围：** 值=-17
- **默认值：** -
- **含义：** 功能被禁用（CONFIG 关闭或运行时关闭）
- **AI 控制用途：** AI 接口统一返回码（0=成功，负值=错误）
- **相关源码：** AIKernel/core/ai_types.h
- **相关内核符号：** AI_ERR_DISABLED

### AI_ERR_GENERIC

- **路径：** enum ai_error AI_ERR_GENERIC
- **类型：** ai_error 错误码
- **范围：** 值=-1
- **默认值：** -
- **含义：** 通用错误
- **AI 控制用途：** AI 接口统一返回码（0=成功，负值=错误）
- **相关源码：** agent/ai/include/ai_types.h
- **相关内核符号：** AI_ERR_GENERIC

### AI_ERR_NO_CONFIG

- **路径：** enum ai_error AI_ERR_NO_CONFIG
- **类型：** ai_error 错误码
- **范围：** 值=-2
- **默认值：** -
- **含义：** 配置不存在
- **AI 控制用途：** AI 接口统一返回码（0=成功，负值=错误）
- **相关源码：** agent/ai/include/ai_types.h
- **相关内核符号：** AI_ERR_NO_CONFIG

### AI_ERR_NO_PROVIDER

- **路径：** enum ai_error AI_ERR_NO_PROVIDER
- **类型：** ai_error 错误码
- **范围：** 值=-3
- **默认值：** -
- **含义：** Provider 未配置
- **AI 控制用途：** AI 接口统一返回码（0=成功，负值=错误）
- **相关源码：** agent/ai/include/ai_types.h
- **相关内核符号：** AI_ERR_NO_PROVIDER

### AI_ERR_NO_MODEL

- **路径：** enum ai_error AI_ERR_NO_MODEL
- **类型：** ai_error 错误码
- **范围：** 值=-4
- **默认值：** -
- **含义：** 模型未选择
- **AI 控制用途：** AI 接口统一返回码（0=成功，负值=错误）
- **相关源码：** agent/ai/include/ai_types.h
- **相关内核符号：** AI_ERR_NO_MODEL

### AI_ERR_NETWORK

- **路径：** enum ai_error AI_ERR_NETWORK
- **类型：** ai_error 错误码
- **范围：** 值=-5
- **默认值：** -
- **含义：** 网络错误
- **AI 控制用途：** AI 接口统一返回码（0=成功，负值=错误）
- **相关源码：** agent/ai/include/ai_types.h
- **相关内核符号：** AI_ERR_NETWORK

### AI_ERR_API

- **路径：** enum ai_error AI_ERR_API
- **类型：** ai_error 错误码
- **范围：** 值=-6
- **默认值：** -
- **含义：** API 返回错误
- **AI 控制用途：** AI 接口统一返回码（0=成功，负值=错误）
- **相关源码：** agent/ai/include/ai_types.h
- **相关内核符号：** AI_ERR_API

### AI_ERR_AUTH

- **路径：** enum ai_error AI_ERR_AUTH
- **类型：** ai_error 错误码
- **范围：** 值=-7
- **默认值：** -
- **含义：** 认证失败
- **AI 控制用途：** AI 接口统一返回码（0=成功，负值=错误）
- **相关源码：** agent/ai/include/ai_types.h
- **相关内核符号：** AI_ERR_AUTH

### AI_ERR_CONFIG

- **路径：** enum ai_error AI_ERR_CONFIG
- **类型：** ai_error 错误码
- **范围：** 值=-8
- **默认值：** -
- **含义：** 配置错误
- **AI 控制用途：** AI 接口统一返回码（0=成功，负值=错误）
- **相关源码：** agent/ai/include/ai_types.h
- **相关内核符号：** AI_ERR_CONFIG

### AI_ERR_MEMORY

- **路径：** enum ai_error AI_ERR_MEMORY
- **类型：** ai_error 错误码
- **范围：** 值=-9
- **默认值：** -
- **含义：** 内存分配失败
- **AI 控制用途：** AI 接口统一返回码（0=成功，负值=错误）
- **相关源码：** agent/ai/include/ai_types.h
- **相关内核符号：** AI_ERR_MEMORY

### AI_ERR_NOT_FOUND

- **路径：** enum ai_error AI_ERR_NOT_FOUND
- **类型：** ai_error 错误码
- **范围：** 值=-10
- **默认值：** -
- **含义：** 资源未找到
- **AI 控制用途：** AI 接口统一返回码（0=成功，负值=错误）
- **相关源码：** agent/ai/include/ai_types.h
- **相关内核符号：** AI_ERR_NOT_FOUND

### AI_ERR_NOT_IMPLEMENTED

- **路径：** enum ai_error AI_ERR_NOT_IMPLEMENTED
- **类型：** ai_error 错误码
- **范围：** 值=-11
- **默认值：** -
- **含义：** 功能未实现
- **AI 控制用途：** AI 接口统一返回码（0=成功，负值=错误）
- **相关源码：** agent/ai/include/ai_types.h
- **相关内核符号：** AI_ERR_NOT_IMPLEMENTED

### AI_ERR_INVALID_ARG

- **路径：** enum ai_error AI_ERR_INVALID_ARG
- **类型：** ai_error 错误码
- **范围：** 值=-12
- **默认值：** -
- **含义：** 无效参数
- **AI 控制用途：** AI 接口统一返回码（0=成功，负值=错误）
- **相关源码：** agent/ai/include/ai_types.h
- **相关内核符号：** AI_ERR_INVALID_ARG

### AI_ERR_STORAGE

- **路径：** enum ai_error AI_ERR_STORAGE
- **类型：** ai_error 错误码
- **范围：** 值=-13
- **默认值：** -
- **含义：** 存储错误
- **AI 控制用途：** AI 接口统一返回码（0=成功，负值=错误）
- **相关源码：** agent/ai/include/ai_types.h
- **相关内核符号：** AI_ERR_STORAGE

### AI_ERR_PARSE

- **路径：** enum ai_error AI_ERR_PARSE
- **类型：** ai_error 错误码
- **范围：** 值=-14
- **默认值：** -
- **含义：** 解析错误
- **AI 控制用途：** AI 接口统一返回码（0=成功，负值=错误）
- **相关源码：** agent/ai/include/ai_types.h
- **相关内核符号：** AI_ERR_PARSE

> errno 总数：162。

