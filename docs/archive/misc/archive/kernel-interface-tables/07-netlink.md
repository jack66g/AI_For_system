# 07 netlink 协议族

> **文档类别：** 全部 netlink 家族（含 NETLINK_AI）｜**生成方式：** include/uapi/linux/netlink.h + netlink_kernel_create 使用点｜**生成日期：** 2026-08-13
> **条目格式：** 本文件条目遵循《agent/00_AI_函数调用接口指南.md》接口登记规范，
> 每条含「路径/类型/范围/默认值/含义/AI 控制用途/相关源码/相关内核符号」八字段，
> AI 自动化解析必需。文档更新流程：代码改造完成 → 更新本文件对应条目 → 重建索引。
>

> 条目总数：35。

### NETLINK_ROUTE

- **路径：** AF_NETLINK protocol NETLINK_ROUTE (netlink family 0)
- **类型：** netlink 家族
- **范围：** family nr=0（< MAX_LINKS=32）
- **默认值：** -
- **含义：** 路由/链路/邻居/地址管理
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** net/core/rtnetlink.c
- **相关内核符号：** netlink_kernel_create(NETLINK_ROUTE)

### NETLINK_UNUSED

- **路径：** AF_NETLINK protocol NETLINK_UNUSED (netlink family 1)
- **类型：** netlink 家族
- **范围：** family nr=1（< MAX_LINKS=32）
- **默认值：** -
- **含义：** 未使用
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** net/netlink/
- **相关内核符号：** netlink_kernel_create(NETLINK_UNUSED)

### NETLINK_USERSOCK

- **路径：** AF_NETLINK protocol NETLINK_USERSOCK (netlink family 2)
- **类型：** netlink 家族
- **范围：** family nr=2（< MAX_LINKS=32）
- **默认值：** -
- **含义：** 用户态保留
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** net/netlink/
- **相关内核符号：** netlink_kernel_create(NETLINK_USERSOCK)

### NETLINK_FIREWALL

- **路径：** AF_NETLINK protocol NETLINK_FIREWALL (netlink family 3)
- **类型：** netlink 家族
- **范围：** family nr=3（< MAX_LINKS=32）
- **默认值：** -
- **含义：** 防火墙（已废弃）
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** net/netlink/
- **相关内核符号：** netlink_kernel_create(NETLINK_FIREWALL)

### NETLINK_SOCK_DIAG

- **路径：** AF_NETLINK protocol NETLINK_SOCK_DIAG (netlink family 4)
- **类型：** netlink 家族
- **范围：** family nr=4（< MAX_LINKS=32）
- **默认值：** -
- **含义：** netlink 协议族（nr=4）
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** net/core/sock_diag.c
- **相关内核符号：** netlink_kernel_create(NETLINK_SOCK_DIAG)

### NETLINK_NFLOG

- **路径：** AF_NETLINK protocol NETLINK_NFLOG (netlink family 5)
- **类型：** netlink 家族
- **范围：** family nr=5（< MAX_LINKS=32）
- **默认值：** -
- **含义：** netfilter 日志
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** net/netlink/
- **相关内核符号：** netlink_kernel_create(NETLINK_NFLOG)

### NETLINK_XFRM

- **路径：** AF_NETLINK protocol NETLINK_XFRM (netlink family 6)
- **类型：** netlink 家族
- **范围：** family nr=6（< MAX_LINKS=32）
- **默认值：** -
- **含义：** IPsec/加密
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** net/xfrm/xfrm_user.c
- **相关内核符号：** netlink_kernel_create(NETLINK_XFRM)

### NETLINK_SELINUX

- **路径：** AF_NETLINK protocol NETLINK_SELINUX (netlink family 7)
- **类型：** netlink 家族
- **范围：** family nr=7（< MAX_LINKS=32）
- **默认值：** -
- **含义：** SELinux 事件
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** security/selinux/netlink.c
- **相关内核符号：** netlink_kernel_create(NETLINK_SELINUX)

### NETLINK_ISCSI

- **路径：** AF_NETLINK protocol NETLINK_ISCSI (netlink family 8)
- **类型：** netlink 家族
- **范围：** family nr=8（< MAX_LINKS=32）
- **默认值：** -
- **含义：** iSCSI
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** drivers/scsi/scsi_transport_iscsi.c
- **相关内核符号：** netlink_kernel_create(NETLINK_ISCSI)

### NETLINK_AUDIT

- **路径：** AF_NETLINK protocol NETLINK_AUDIT (netlink family 9)
- **类型：** netlink 家族
- **范围：** family nr=9（< MAX_LINKS=32）
- **默认值：** -
- **含义：** 审计
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** kernel/audit.c
- **相关内核符号：** netlink_kernel_create(NETLINK_AUDIT)

### NETLINK_FIB_LOOKUP

- **路径：** AF_NETLINK protocol NETLINK_FIB_LOOKUP (netlink family 10)
- **类型：** netlink 家族
- **范围：** family nr=10（< MAX_LINKS=32）
- **默认值：** -
- **含义：** FIB 查询
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** net/ipv4/fib_frontend.c
- **相关内核符号：** netlink_kernel_create(NETLINK_FIB_LOOKUP)

### NETLINK_CONNECTOR

- **路径：** AF_NETLINK protocol NETLINK_CONNECTOR (netlink family 11)
- **类型：** netlink 家族
- **范围：** family nr=11（< MAX_LINKS=32）
- **默认值：** -
- **含义：** 内核连接器
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** drivers/connector/connector.c
- **相关内核符号：** netlink_kernel_create(NETLINK_CONNECTOR)

### NETLINK_NETFILTER

- **路径：** AF_NETLINK protocol NETLINK_NETFILTER (netlink family 12)
- **类型：** netlink 家族
- **范围：** family nr=12（< MAX_LINKS=32）
- **默认值：** -
- **含义：** netfilter
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** net/netfilter/nfnetlink.c
- **相关内核符号：** netlink_kernel_create(NETLINK_NETFILTER)

### NETLINK_IP6_FW

- **路径：** AF_NETLINK protocol NETLINK_IP6_FW (netlink family 13)
- **类型：** netlink 家族
- **范围：** family nr=13（< MAX_LINKS=32）
- **默认值：** -
- **含义：** IPv6 防火墙
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** net/netlink/
- **相关内核符号：** netlink_kernel_create(NETLINK_IP6_FW)

### NETLINK_DNRTMSG

- **路径：** AF_NETLINK protocol NETLINK_DNRTMSG (netlink family 14)
- **类型：** netlink 家族
- **范围：** family nr=14（< MAX_LINKS=32）
- **默认值：** -
- **含义：** DECnet
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** net/netlink/
- **相关内核符号：** netlink_kernel_create(NETLINK_DNRTMSG)

### NETLINK_KOBJECT_UEVENT

- **路径：** AF_NETLINK protocol NETLINK_KOBJECT_UEVENT (netlink family 15)
- **类型：** netlink 家族
- **范围：** family nr=15（< MAX_LINKS=32）
- **默认值：** -
- **含义：** 设备事件（udev）
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** lib/kobject_uevent.c
- **相关内核符号：** netlink_kernel_create(NETLINK_KOBJECT_UEVENT)

### NETLINK_GENERIC

- **路径：** AF_NETLINK protocol NETLINK_GENERIC (netlink family 16)
- **类型：** netlink 家族
- **范围：** family nr=16（< MAX_LINKS=32）
- **默认值：** -
- **含义：** 通用 netlink（genl）
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** net/netlink/genetlink.c
- **相关内核符号：** netlink_kernel_create(NETLINK_GENERIC)

### NETLINK_SCSITRANSPORT

- **路径：** AF_NETLINK protocol NETLINK_SCSITRANSPORT (netlink family 18)
- **类型：** netlink 家族
- **范围：** family nr=18（< MAX_LINKS=32）
- **默认值：** -
- **含义：** SCSI 传输
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** drivers/scsi/scsi_netlink.c
- **相关内核符号：** netlink_kernel_create(NETLINK_SCSITRANSPORT)

### NETLINK_ECRYPTFS

- **路径：** AF_NETLINK protocol NETLINK_ECRYPTFS (netlink family 19)
- **类型：** netlink 家族
- **范围：** family nr=19（< MAX_LINKS=32）
- **默认值：** -
- **含义：** eCryptfs
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** net/netlink/
- **相关内核符号：** netlink_kernel_create(NETLINK_ECRYPTFS)

### NETLINK_RDMA

- **路径：** AF_NETLINK protocol NETLINK_RDMA (netlink family 20)
- **类型：** netlink 家族
- **范围：** family nr=20（< MAX_LINKS=32）
- **默认值：** -
- **含义：** RDMA
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** drivers/infiniband/core/netlink.c
- **相关内核符号：** netlink_kernel_create(NETLINK_RDMA)

### NETLINK_CRYPTO

- **路径：** AF_NETLINK protocol NETLINK_CRYPTO (netlink family 21)
- **类型：** netlink 家族
- **范围：** family nr=21（< MAX_LINKS=32）
- **默认值：** -
- **含义：** crypto 用户态
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** crypto/crypto_user.c
- **相关内核符号：** netlink_kernel_create(NETLINK_CRYPTO)

### NETLINK_SMC

- **路径：** AF_NETLINK protocol NETLINK_SMC (netlink family 22)
- **类型：** netlink 家族
- **范围：** family nr=22（< MAX_LINKS=32）
- **默认值：** -
- **含义：** SMC
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** net/netlink/
- **相关内核符号：** netlink_kernel_create(NETLINK_SMC)

### NETLINK_AI

- **路径：** AF_NETLINK protocol NETLINK_AI (netlink family 31)
- **类型：** netlink 家族
- **范围：** family nr=31（< MAX_LINKS=32）
- **默认值：** -
- **含义：** netlink 协议族（nr=31）
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** AIKernel/net/ai_netlink.c
- **相关内核符号：** netlink_kernel_create(NETLINK_AI)

### NETLINK_ADD_MEMBERSHIP

- **路径：** AF_NETLINK protocol NETLINK_ADD_MEMBERSHIP (netlink family 1)
- **类型：** netlink 家族
- **范围：** family nr=1（< MAX_LINKS=32）
- **默认值：** -
- **含义：** netlink 协议族（nr=1）
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** net/netlink/
- **相关内核符号：** netlink_kernel_create(NETLINK_ADD_MEMBERSHIP)

### NETLINK_DROP_MEMBERSHIP

- **路径：** AF_NETLINK protocol NETLINK_DROP_MEMBERSHIP (netlink family 2)
- **类型：** netlink 家族
- **范围：** family nr=2（< MAX_LINKS=32）
- **默认值：** -
- **含义：** netlink 协议族（nr=2）
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** net/netlink/
- **相关内核符号：** netlink_kernel_create(NETLINK_DROP_MEMBERSHIP)

### NETLINK_PKTINFO

- **路径：** AF_NETLINK protocol NETLINK_PKTINFO (netlink family 3)
- **类型：** netlink 家族
- **范围：** family nr=3（< MAX_LINKS=32）
- **默认值：** -
- **含义：** netlink 协议族（nr=3）
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** net/netlink/
- **相关内核符号：** netlink_kernel_create(NETLINK_PKTINFO)

### NETLINK_BROADCAST_ERROR

- **路径：** AF_NETLINK protocol NETLINK_BROADCAST_ERROR (netlink family 4)
- **类型：** netlink 家族
- **范围：** family nr=4（< MAX_LINKS=32）
- **默认值：** -
- **含义：** netlink 协议族（nr=4）
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** net/netlink/
- **相关内核符号：** netlink_kernel_create(NETLINK_BROADCAST_ERROR)

### NETLINK_NO_ENOBUFS

- **路径：** AF_NETLINK protocol NETLINK_NO_ENOBUFS (netlink family 5)
- **类型：** netlink 家族
- **范围：** family nr=5（< MAX_LINKS=32）
- **默认值：** -
- **含义：** netlink 协议族（nr=5）
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** net/netlink/
- **相关内核符号：** netlink_kernel_create(NETLINK_NO_ENOBUFS)

### NETLINK_RX_RING

- **路径：** AF_NETLINK protocol NETLINK_RX_RING (netlink family 6)
- **类型：** netlink 家族
- **范围：** family nr=6（< MAX_LINKS=32）
- **默认值：** -
- **含义：** netlink 协议族（nr=6）
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** net/netlink/
- **相关内核符号：** netlink_kernel_create(NETLINK_RX_RING)

### NETLINK_TX_RING

- **路径：** AF_NETLINK protocol NETLINK_TX_RING (netlink family 7)
- **类型：** netlink 家族
- **范围：** family nr=7（< MAX_LINKS=32）
- **默认值：** -
- **含义：** netlink 协议族（nr=7）
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** net/netlink/
- **相关内核符号：** netlink_kernel_create(NETLINK_TX_RING)

### NETLINK_LISTEN_ALL_NSID

- **路径：** AF_NETLINK protocol NETLINK_LISTEN_ALL_NSID (netlink family 8)
- **类型：** netlink 家族
- **范围：** family nr=8（< MAX_LINKS=32）
- **默认值：** -
- **含义：** netlink 协议族（nr=8）
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** net/netlink/
- **相关内核符号：** netlink_kernel_create(NETLINK_LISTEN_ALL_NSID)

### NETLINK_LIST_MEMBERSHIPS

- **路径：** AF_NETLINK protocol NETLINK_LIST_MEMBERSHIPS (netlink family 9)
- **类型：** netlink 家族
- **范围：** family nr=9（< MAX_LINKS=32）
- **默认值：** -
- **含义：** netlink 协议族（nr=9）
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** net/netlink/
- **相关内核符号：** netlink_kernel_create(NETLINK_LIST_MEMBERSHIPS)

### NETLINK_CAP_ACK

- **路径：** AF_NETLINK protocol NETLINK_CAP_ACK (netlink family 10)
- **类型：** netlink 家族
- **范围：** family nr=10（< MAX_LINKS=32）
- **默认值：** -
- **含义：** netlink 协议族（nr=10）
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** net/netlink/
- **相关内核符号：** netlink_kernel_create(NETLINK_CAP_ACK)

### NETLINK_EXT_ACK

- **路径：** AF_NETLINK protocol NETLINK_EXT_ACK (netlink family 11)
- **类型：** netlink 家族
- **范围：** family nr=11（< MAX_LINKS=32）
- **默认值：** -
- **含义：** netlink 协议族（nr=11）
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** net/netlink/
- **相关内核符号：** netlink_kernel_create(NETLINK_EXT_ACK)

### NETLINK_GET_STRICT_CHK

- **路径：** AF_NETLINK protocol NETLINK_GET_STRICT_CHK (netlink family 12)
- **类型：** netlink 家族
- **范围：** family nr=12（< MAX_LINKS=32）
- **默认值：** -
- **含义：** netlink 协议族（nr=12）
- **AI 控制用途：** AI 可经该家族与内核通信（GENL 通用协议族适合 AI 扩展）
- **相关源码：** net/netlink/
- **相关内核符号：** netlink_kernel_create(NETLINK_GET_STRICT_CHK)

