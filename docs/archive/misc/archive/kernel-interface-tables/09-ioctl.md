# 09 ioctl 命令

> **文档类别：** include/uapi/ 全部 ioctl 命令码｜**生成方式：** _IO/_IOR/_IOW/_IOWR 宏扫描（asm-generic 布局：dir<<30|size<<16|type<<8|nr）｜**生成日期：** 2026-08-13
> **条目格式：** 本文件条目遵循《agent/00_AI_函数调用接口指南.md》接口登记规范，
> 每条含「路径/类型/范围/默认值/含义/AI 控制用途/相关源码/相关内核符号」八字段，
> AI 自动化解析必需。文档更新流程：代码改造完成 → 更新本文件对应条目 → 重建索引。
>

> 条目总数：2635。

| 名称 | 类型 | 范围/默认值 | 含义 | AI 控制用途 | 相关源码 | 相关内核符号 |
|------|------|-------------|------|-------------|----------|--------------|
| TIOCSSERIAL | ioctl（dir=R） | type='T' nr=0x2A size=struct termios2 | include/uapi/asm-generic/ioctls.h | AI 可经 ioctl 控制该设备 | 51:TIOCSSERIAL | TIOCSSERIAL |
| TIOCPKT | ioctl（dir=R） | type='T' nr=0x2A size=struct termios2 | include/uapi/asm-generic/ioctls.h | AI 可经 ioctl 控制该设备 | 52:TIOCPKT | TIOCPKT |
| FIONBIO | ioctl（dir=R） | type='T' nr=0x2A size=struct termios2 | include/uapi/asm-generic/ioctls.h | AI 可经 ioctl 控制该设备 | 53:FIONBIO | FIONBIO |
| TIOCNOTTY | ioctl（dir=R） | type='T' nr=0x2A size=struct termios2 | include/uapi/asm-generic/ioctls.h | AI 可经 ioctl 控制该设备 | 54:TIOCNOTTY | TIOCNOTTY |
| TIOCSETD | ioctl（dir=R） | type='T' nr=0x2A size=struct termios2 | include/uapi/asm-generic/ioctls.h | AI 可经 ioctl 控制该设备 | 55:TIOCSETD | TIOCSETD |
| TIOCGETD | ioctl（dir=R） | type='T' nr=0x2A size=struct termios2 | include/uapi/asm-generic/ioctls.h | AI 可经 ioctl 控制该设备 | 56:TIOCGETD | TIOCGETD |
| TCSBRKP | ioctl（dir=R） | type='T' nr=0x2A size=struct termios2 | include/uapi/asm-generic/ioctls.h | AI 可经 ioctl 控制该设备 | 57:TCSBRKP | TCSBRKP |
| TIOCSBRK | ioctl（dir=R） | type='T' nr=0x2A size=struct termios2 | include/uapi/asm-generic/ioctls.h | AI 可经 ioctl 控制该设备 | 58:TIOCSBRK | TIOCSBRK |
| TIOCCBRK | ioctl（dir=R） | type='T' nr=0x2A size=struct termios2 | include/uapi/asm-generic/ioctls.h | AI 可经 ioctl 控制该设备 | 59:TIOCCBRK | TIOCCBRK |
| TIOCGSID | ioctl（dir=R） | type='T' nr=0x2A size=struct termios2 | include/uapi/asm-generic/ioctls.h | AI 可经 ioctl 控制该设备 | 60:TIOCGSID | TIOCGSID |
| TCGETS2 | ioctl（dir=R） | type='T' nr=0x2A size=struct termios2 | include/uapi/asm-generic/ioctls.h | AI 可经 ioctl 控制该设备 | 61:TCGETS2 | TCGETS2 |
| TCSETS2 | ioctl（dir=W） | type='T' nr=0x2B size=struct termios2 | include/uapi/asm-generic/ioctls.h | AI 可经 ioctl 控制该设备 | 62:TCSETS2 | TCSETS2 |
| TCSETSW2 | ioctl（dir=W） | type='T' nr=0x2C size=struct termios2 | include/uapi/asm-generic/ioctls.h | AI 可经 ioctl 控制该设备 | 63:TCSETSW2 | TCSETSW2 |
| TCSETSF2 | ioctl（dir=W） | type='T' nr=0x2D size=struct termios2 | include/uapi/asm-generic/ioctls.h | AI 可经 ioctl 控制该设备 | 64:TCSETSF2 | TCSETSF2 |
| TIOCGRS485 | ioctl（dir=R） | type='T' nr=0x30 size=unsigned int | include/uapi/asm-generic/ioctls.h | AI 可经 ioctl 控制该设备 | 65:TIOCGRS485 | TIOCGRS485 |
| TIOCSRS485 | ioctl（dir=R） | type='T' nr=0x30 size=unsigned int | include/uapi/asm-generic/ioctls.h | AI 可经 ioctl 控制该设备 | 67:TIOCSRS485 | TIOCSRS485 |
| TIOCGPTN | ioctl（dir=R） | type='T' nr=0x30 size=unsigned int | include/uapi/asm-generic/ioctls.h | AI 可经 ioctl 控制该设备 | 69:TIOCGPTN | TIOCGPTN |
| TIOCSPTLCK | ioctl（dir=W） | type='T' nr=0x31 size=int | include/uapi/asm-generic/ioctls.h | AI 可经 ioctl 控制该设备 | 70:TIOCSPTLCK | TIOCSPTLCK |
| TIOCGDEV | ioctl（dir=R） | type='T' nr=0x32 size=unsigned int | include/uapi/asm-generic/ioctls.h | AI 可经 ioctl 控制该设备 | 71:TIOCGDEV | TIOCGDEV |
| TCGETX | ioctl（dir=W） | type='T' nr=0x36 size=int | include/uapi/asm-generic/ioctls.h | AI 可经 ioctl 控制该设备 | 72:TCGETX | TCGETX |
| TCSETX | ioctl（dir=W） | type='T' nr=0x36 size=int | include/uapi/asm-generic/ioctls.h | AI 可经 ioctl 控制该设备 | 73:TCSETX | TCSETX |
| TCSETXF | ioctl（dir=W） | type='T' nr=0x36 size=int | include/uapi/asm-generic/ioctls.h | AI 可经 ioctl 控制该设备 | 74:TCSETXF | TCSETXF |
| TCSETXW | ioctl（dir=W） | type='T' nr=0x36 size=int | include/uapi/asm-generic/ioctls.h | AI 可经 ioctl 控制该设备 | 75:TCSETXW | TCSETXW |
| TIOCSIG | ioctl（dir=W） | type='T' nr=0x36 size=int | include/uapi/asm-generic/ioctls.h | AI 可经 ioctl 控制该设备 | 76:TIOCSIG | TIOCSIG |
| TIOCVHANGUP | ioctl（dir=R） | type='T' nr=0x38 size=int | include/uapi/asm-generic/ioctls.h | AI 可经 ioctl 控制该设备 | 77:TIOCVHANGUP | TIOCVHANGUP |
| TIOCGPKT | ioctl（dir=R） | type='T' nr=0x38 size=int | include/uapi/asm-generic/ioctls.h | AI 可经 ioctl 控制该设备 | 78:TIOCGPKT | TIOCGPKT |
| TIOCGPTLCK | ioctl（dir=R） | type='T' nr=0x39 size=int | include/uapi/asm-generic/ioctls.h | AI 可经 ioctl 控制该设备 | 79:TIOCGPTLCK | TIOCGPTLCK |
| TIOCGEXCL | ioctl（dir=R） | type='T' nr=0x40 size=int | include/uapi/asm-generic/ioctls.h | AI 可经 ioctl 控制该设备 | 80:TIOCGEXCL | TIOCGEXCL |
| TIOCGPTPEER | ioctl（dir=-） | type='T' nr=0x41 size=0 | include/uapi/asm-generic/ioctls.h | AI 可经 ioctl 控制该设备 | 81:TIOCGPTPEER | TIOCGPTPEER |
| TIOCGISO7816 | ioctl（dir=R） | type='T' nr=0x42 size=struct serial_iso7816 | include/uapi/asm-generic/ioctls.h | AI 可经 ioctl 控制该设备 | 82:TIOCGISO7816 | TIOCGISO7816 |
| DRM_IOCTL_AMDGPU_CTX | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_AMDGPU_INFO nr=struct drm_amdgpu_info size=0 | include/uapi/drm/amdgpu_drm.h | AI 可经 ioctl 控制该设备 | 64:DRM_IOCTL_AMDGPU_CTX | DRM_IOCTL_AMDGPU_CTX |
| DRM_IOCTL_AMDGPU_BO_LIST | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_AMDGPU_INFO nr=struct drm_amdgpu_info size=0 | include/uapi/drm/amdgpu_drm.h | AI 可经 ioctl 控制该设备 | 65:DRM_IOCTL_AMDGPU_BO_LIST | DRM_IOCTL_AMDGPU_BO_LIST |
| DRM_IOCTL_AMDGPU_CS | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_AMDGPU_INFO nr=struct drm_amdgpu_info size=0 | include/uapi/drm/amdgpu_drm.h | AI 可经 ioctl 控制该设备 | 66:DRM_IOCTL_AMDGPU_CS | DRM_IOCTL_AMDGPU_CS |
| DRM_IOCTL_AMDGPU_INFO | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_AMDGPU_INFO nr=struct drm_amdgpu_info size=0 | include/uapi/drm/amdgpu_drm.h | AI 可经 ioctl 控制该设备 | 67:DRM_IOCTL_AMDGPU_INFO | DRM_IOCTL_AMDGPU_INFO |
| DRM_IOCTL_AMDGPU_GEM_METADATA | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_AMDGPU_GEM_VA nr=struct drm_amdgpu_gem_va size=0 | include/uapi/drm/amdgpu_drm.h | AI 可经 ioctl 控制该设备 | 68:DRM_IOCTL_AMDGPU_GEM_METADATA | DRM_IOCTL_AMDGPU_GEM_METADATA |
| DRM_IOCTL_AMDGPU_GEM_WAIT_IDLE | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_AMDGPU_GEM_VA nr=struct drm_amdgpu_gem_va size=0 | include/uapi/drm/amdgpu_drm.h | AI 可经 ioctl 控制该设备 | 69:DRM_IOCTL_AMDGPU_GEM_WAIT_IDLE | DRM_IOCTL_AMDGPU_GEM_WAIT_IDLE |
| DRM_IOCTL_AMDGPU_GEM_VA | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_AMDGPU_GEM_VA nr=struct drm_amdgpu_gem_va size=0 | include/uapi/drm/amdgpu_drm.h | AI 可经 ioctl 控制该设备 | 70:DRM_IOCTL_AMDGPU_GEM_VA | DRM_IOCTL_AMDGPU_GEM_VA |
| DRM_IOCTL_AMDGPU_VM | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_AMDGPU_SCHED nr=union drm_amdgpu_sched size=0 | include/uapi/drm/amdgpu_drm.h | AI 可经 ioctl 控制该设备 | 75:DRM_IOCTL_AMDGPU_VM | DRM_IOCTL_AMDGPU_VM |
| DRM_IOCTL_AMDGPU_FENCE_TO_HANDLE | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_AMDGPU_SCHED nr=union drm_amdgpu_sched size=0 | include/uapi/drm/amdgpu_drm.h | AI 可经 ioctl 控制该设备 | 76:DRM_IOCTL_AMDGPU_FENCE_TO_HANDLE | DRM_IOCTL_AMDGPU_FENCE_TO_HANDLE |
| DRM_IOCTL_AMDGPU_SCHED | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_AMDGPU_SCHED nr=union drm_amdgpu_sched size=0 | include/uapi/drm/amdgpu_drm.h | AI 可经 ioctl 控制该设备 | 77:DRM_IOCTL_AMDGPU_SCHED | DRM_IOCTL_AMDGPU_SCHED |
| DRM_IOCTL_VERSION | ioctl（dir=R） | type=0x02 nr=struct drm_auth size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1085:DRM_IOCTL_VERSION | DRM_IOCTL_VERSION |
| DRM_IOCTL_GET_UNIQUE | ioctl（dir=R） | type=0x02 nr=struct drm_auth size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1086:DRM_IOCTL_GET_UNIQUE | DRM_IOCTL_GET_UNIQUE |
| DRM_IOCTL_GET_MAGIC | ioctl（dir=R） | type=0x02 nr=struct drm_auth size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1087:DRM_IOCTL_GET_MAGIC | DRM_IOCTL_GET_MAGIC |
| DRM_IOCTL_IRQ_BUSID | ioctl（dir=R） | type=0x06 nr=struct drm_stats size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1088:DRM_IOCTL_IRQ_BUSID | DRM_IOCTL_IRQ_BUSID |
| DRM_IOCTL_GET_MAP | ioctl（dir=R） | type=0x06 nr=struct drm_stats size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1089:DRM_IOCTL_GET_MAP | DRM_IOCTL_GET_MAP |
| DRM_IOCTL_GET_CLIENT | ioctl（dir=R） | type=0x06 nr=struct drm_stats size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1090:DRM_IOCTL_GET_CLIENT | DRM_IOCTL_GET_CLIENT |
| DRM_IOCTL_GET_STATS | ioctl（dir=R） | type=0x06 nr=struct drm_stats size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1091:DRM_IOCTL_GET_STATS | DRM_IOCTL_GET_STATS |
| DRM_IOCTL_SET_VERSION | ioctl（dir=W） | type=0x08 nr=struct drm_modeset_ctl size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1092:DRM_IOCTL_SET_VERSION | DRM_IOCTL_SET_VERSION |
| DRM_IOCTL_MODESET_CTL | ioctl（dir=W） | type=0x08 nr=struct drm_modeset_ctl size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1093:DRM_IOCTL_MODESET_CTL | DRM_IOCTL_MODESET_CTL |
| DRM_IOCTL_GEM_CLOSE | ioctl（dir=W） | type=0x0d nr=struct drm_set_client_cap size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1107:DRM_IOCTL_GEM_CLOSE | DRM_IOCTL_GEM_CLOSE |
| DRM_IOCTL_GEM_FLINK | ioctl（dir=W） | type=0x0d nr=struct drm_set_client_cap size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1108:DRM_IOCTL_GEM_FLINK | DRM_IOCTL_GEM_FLINK |
| DRM_IOCTL_GEM_OPEN | ioctl（dir=W） | type=0x0d nr=struct drm_set_client_cap size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1109:DRM_IOCTL_GEM_OPEN | DRM_IOCTL_GEM_OPEN |
| DRM_IOCTL_GET_CAP | ioctl（dir=W） | type=0x0d nr=struct drm_set_client_cap size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1110:DRM_IOCTL_GET_CAP | DRM_IOCTL_GET_CAP |
| DRM_IOCTL_SET_CLIENT_CAP | ioctl（dir=W） | type=0x0d nr=struct drm_set_client_cap size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1111:DRM_IOCTL_SET_CLIENT_CAP | DRM_IOCTL_SET_CLIENT_CAP |
| DRM_IOCTL_SET_UNIQUE | ioctl（dir=W） | type=0x10 nr=struct drm_unique size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1113:DRM_IOCTL_SET_UNIQUE | DRM_IOCTL_SET_UNIQUE |
| DRM_IOCTL_AUTH_MAGIC | ioctl（dir=W） | type=0x11 nr=struct drm_auth size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1114:DRM_IOCTL_AUTH_MAGIC | DRM_IOCTL_AUTH_MAGIC |
| DRM_IOCTL_BLOCK | ioctl（dir=W） | type=0x14 nr=struct drm_control size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1115:DRM_IOCTL_BLOCK | DRM_IOCTL_BLOCK |
| DRM_IOCTL_UNBLOCK | ioctl（dir=W） | type=0x14 nr=struct drm_control size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1116:DRM_IOCTL_UNBLOCK | DRM_IOCTL_UNBLOCK |
| DRM_IOCTL_CONTROL | ioctl（dir=W） | type=0x14 nr=struct drm_control size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1117:DRM_IOCTL_CONTROL | DRM_IOCTL_CONTROL |
| DRM_IOCTL_ADD_MAP | ioctl（dir=W） | type=0x17 nr=struct drm_buf_desc size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1118:DRM_IOCTL_ADD_MAP | DRM_IOCTL_ADD_MAP |
| DRM_IOCTL_ADD_BUFS | ioctl（dir=W） | type=0x17 nr=struct drm_buf_desc size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1119:DRM_IOCTL_ADD_BUFS | DRM_IOCTL_ADD_BUFS |
| DRM_IOCTL_MARK_BUFS | ioctl（dir=W） | type=0x17 nr=struct drm_buf_desc size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1120:DRM_IOCTL_MARK_BUFS | DRM_IOCTL_MARK_BUFS |
| DRM_IOCTL_INFO_BUFS | ioctl（dir=W） | type=0x1a nr=struct drm_buf_free size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1121:DRM_IOCTL_INFO_BUFS | DRM_IOCTL_INFO_BUFS |
| DRM_IOCTL_MAP_BUFS | ioctl（dir=W） | type=0x1a nr=struct drm_buf_free size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1122:DRM_IOCTL_MAP_BUFS | DRM_IOCTL_MAP_BUFS |
| DRM_IOCTL_FREE_BUFS | ioctl（dir=W） | type=0x1a nr=struct drm_buf_free size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1123:DRM_IOCTL_FREE_BUFS | DRM_IOCTL_FREE_BUFS |
| DRM_IOCTL_RM_MAP | ioctl（dir=W） | type=0x1b nr=struct drm_map size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1125:DRM_IOCTL_RM_MAP | DRM_IOCTL_RM_MAP |
| DRM_IOCTL_SET_SAREA_CTX | ioctl（dir=W） | type=0x1c nr=struct drm_ctx_priv_map size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1127:DRM_IOCTL_SET_SAREA_CTX | DRM_IOCTL_SET_SAREA_CTX |
| DRM_IOCTL_ADD_CTX | ioctl（dir=W） | type=0x22 nr=struct drm_ctx size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1133:DRM_IOCTL_ADD_CTX | DRM_IOCTL_ADD_CTX |
| DRM_IOCTL_RM_CTX | ioctl（dir=W） | type=0x22 nr=struct drm_ctx size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1134:DRM_IOCTL_RM_CTX | DRM_IOCTL_RM_CTX |
| DRM_IOCTL_MOD_CTX | ioctl（dir=W） | type=0x22 nr=struct drm_ctx size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1135:DRM_IOCTL_MOD_CTX | DRM_IOCTL_MOD_CTX |
| DRM_IOCTL_GET_CTX | ioctl（dir=W） | type=0x24 nr=struct drm_ctx size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1136:DRM_IOCTL_GET_CTX | DRM_IOCTL_GET_CTX |
| DRM_IOCTL_SWITCH_CTX | ioctl（dir=W） | type=0x24 nr=struct drm_ctx size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1137:DRM_IOCTL_SWITCH_CTX | DRM_IOCTL_SWITCH_CTX |
| DRM_IOCTL_NEW_CTX | ioctl（dir=W） | type=0x25 nr=struct drm_ctx size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1138:DRM_IOCTL_NEW_CTX | DRM_IOCTL_NEW_CTX |
| DRM_IOCTL_RES_CTX | ioctl（dir=W） | type=0x2a nr=struct drm_lock size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1139:DRM_IOCTL_RES_CTX | DRM_IOCTL_RES_CTX |
| DRM_IOCTL_ADD_DRAW | ioctl（dir=W） | type=0x2a nr=struct drm_lock size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1140:DRM_IOCTL_ADD_DRAW | DRM_IOCTL_ADD_DRAW |
| DRM_IOCTL_RM_DRAW | ioctl（dir=W） | type=0x2a nr=struct drm_lock size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1141:DRM_IOCTL_RM_DRAW | DRM_IOCTL_RM_DRAW |
| DRM_IOCTL_DMA | ioctl（dir=W） | type=0x2a nr=struct drm_lock size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1142:DRM_IOCTL_DMA | DRM_IOCTL_DMA |
| DRM_IOCTL_LOCK | ioctl（dir=W） | type=0x2a nr=struct drm_lock size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1143:DRM_IOCTL_LOCK | DRM_IOCTL_LOCK |
| DRM_IOCTL_UNLOCK | ioctl（dir=W） | type=0x2b nr=struct drm_lock size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1144:DRM_IOCTL_UNLOCK | DRM_IOCTL_UNLOCK |
| DRM_IOCTL_FINISH | ioctl（dir=W） | type=0x2c nr=struct drm_lock size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1145:DRM_IOCTL_FINISH | DRM_IOCTL_FINISH |
| DRM_IOCTL_AGP_ENABLE | ioctl（dir=W） | type=0x32 nr=struct drm_agp_mode size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1182:DRM_IOCTL_AGP_ENABLE | DRM_IOCTL_AGP_ENABLE |
| DRM_IOCTL_AGP_INFO | ioctl（dir=R） | type=0x33 nr=struct drm_agp_info size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1183:DRM_IOCTL_AGP_INFO | DRM_IOCTL_AGP_INFO |
| DRM_IOCTL_AGP_ALLOC | ioctl（dir=W） | type=0x35 nr=struct drm_agp_buffer size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1184:DRM_IOCTL_AGP_ALLOC | DRM_IOCTL_AGP_ALLOC |
| DRM_IOCTL_AGP_FREE | ioctl（dir=W） | type=0x35 nr=struct drm_agp_buffer size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1185:DRM_IOCTL_AGP_FREE | DRM_IOCTL_AGP_FREE |
| DRM_IOCTL_AGP_BIND | ioctl（dir=W） | type=0x36 nr=struct drm_agp_binding size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1186:DRM_IOCTL_AGP_BIND | DRM_IOCTL_AGP_BIND |
| DRM_IOCTL_AGP_UNBIND | ioctl（dir=W） | type=0x37 nr=struct drm_agp_binding size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1187:DRM_IOCTL_AGP_UNBIND | DRM_IOCTL_AGP_UNBIND |
| DRM_IOCTL_SG_ALLOC | ioctl（dir=W） | type=0x39 nr=struct drm_scatter_gather size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1189:DRM_IOCTL_SG_ALLOC | DRM_IOCTL_SG_ALLOC |
| DRM_IOCTL_SG_FREE | ioctl（dir=W） | type=0x39 nr=struct drm_scatter_gather size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1190:DRM_IOCTL_SG_FREE | DRM_IOCTL_SG_FREE |
| DRM_IOCTL_WAIT_VBLANK | ioctl（dir=W） | type=0x3f nr=struct drm_update_draw size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1192:DRM_IOCTL_WAIT_VBLANK | DRM_IOCTL_WAIT_VBLANK |
| DRM_IOCTL_CRTC_GET_SEQUENCE | ioctl（dir=W） | type=0x3f nr=struct drm_update_draw size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1194:DRM_IOCTL_CRTC_GET_SEQUENCE | DRM_IOCTL_CRTC_GET_SEQUENCE |
| DRM_IOCTL_CRTC_QUEUE_SEQUENCE | ioctl（dir=W） | type=0x3f nr=struct drm_update_draw size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1195:DRM_IOCTL_CRTC_QUEUE_SEQUENCE | DRM_IOCTL_CRTC_QUEUE_SEQUENCE |
| DRM_IOCTL_UPDATE_DRAW | ioctl（dir=W） | type=0x3f nr=struct drm_update_draw size=0 | include/uapi/drm/drm.h | AI 可经 ioctl 控制该设备 | 1197:DRM_IOCTL_UPDATE_DRAW | DRM_IOCTL_UPDATE_DRAW |
| DRM_IOCTL_ETNAVIV_GEM_NEW | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_ETNAVIV_GEM_CPU_PREP nr=struct drm_etnaviv_gem_cpu_prep size=0 | include/uapi/drm/etnaviv_drm.h | AI 可经 ioctl 控制该设备 | 285:DRM_IOCTL_ETNAVIV_GEM_NEW | DRM_IOCTL_ETNAVIV_GEM_NEW |
| DRM_IOCTL_ETNAVIV_GEM_INFO | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_ETNAVIV_GEM_CPU_PREP nr=struct drm_etnaviv_gem_cpu_prep size=0 | include/uapi/drm/etnaviv_drm.h | AI 可经 ioctl 控制该设备 | 286:DRM_IOCTL_ETNAVIV_GEM_INFO | DRM_IOCTL_ETNAVIV_GEM_INFO |
| DRM_IOCTL_ETNAVIV_GEM_CPU_PREP | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_ETNAVIV_GEM_CPU_PREP nr=struct drm_etnaviv_gem_cpu_prep size=0 | include/uapi/drm/etnaviv_drm.h | AI 可经 ioctl 控制该设备 | 287:DRM_IOCTL_ETNAVIV_GEM_CPU_PREP | DRM_IOCTL_ETNAVIV_GEM_CPU_PREP |
| DRM_IOCTL_ETNAVIV_GEM_CPU_FINI | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_ETNAVIV_GEM_CPU_FINI nr=struct drm_etnaviv_gem_cpu_fini size=0 | include/uapi/drm/etnaviv_drm.h | AI 可经 ioctl 控制该设备 | 288:DRM_IOCTL_ETNAVIV_GEM_CPU_FINI | DRM_IOCTL_ETNAVIV_GEM_CPU_FINI |
| DRM_IOCTL_ETNAVIV_GEM_SUBMIT | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_ETNAVIV_WAIT_FENCE nr=struct drm_etnaviv_wait_fence size=0 | include/uapi/drm/etnaviv_drm.h | AI 可经 ioctl 控制该设备 | 289:DRM_IOCTL_ETNAVIV_GEM_SUBMIT | DRM_IOCTL_ETNAVIV_GEM_SUBMIT |
| DRM_IOCTL_ETNAVIV_WAIT_FENCE | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_ETNAVIV_WAIT_FENCE nr=struct drm_etnaviv_wait_fence size=0 | include/uapi/drm/etnaviv_drm.h | AI 可经 ioctl 控制该设备 | 290:DRM_IOCTL_ETNAVIV_WAIT_FENCE | DRM_IOCTL_ETNAVIV_WAIT_FENCE |
| DRM_IOCTL_ETNAVIV_GEM_USERPTR | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_ETNAVIV_GEM_WAIT nr=struct drm_etnaviv_gem_wait size=0 | include/uapi/drm/etnaviv_drm.h | AI 可经 ioctl 控制该设备 | 291:DRM_IOCTL_ETNAVIV_GEM_USERPTR | DRM_IOCTL_ETNAVIV_GEM_USERPTR |
| DRM_IOCTL_ETNAVIV_GEM_WAIT | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_ETNAVIV_GEM_WAIT nr=struct drm_etnaviv_gem_wait size=0 | include/uapi/drm/etnaviv_drm.h | AI 可经 ioctl 控制该设备 | 292:DRM_IOCTL_ETNAVIV_GEM_WAIT | DRM_IOCTL_ETNAVIV_GEM_WAIT |
| DRM_I915_GEM_CONTEXT_SETPARAM | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_INIT nr=drm_i915_init_t size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 480:DRM_I915_GEM_CONTEXT_SETPARAM | DRM_I915_GEM_CONTEXT_SETPARAM |
| DRM_I915_PERF_OPEN | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_INIT nr=drm_i915_init_t size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 481:DRM_I915_PERF_OPEN | DRM_I915_PERF_OPEN |
| DRM_I915_PERF_ADD_CONFIG | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_INIT nr=drm_i915_init_t size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 482:DRM_I915_PERF_ADD_CONFIG | DRM_I915_PERF_ADD_CONFIG |
| DRM_I915_PERF_REMOVE_CONFIG | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_INIT nr=drm_i915_init_t size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 483:DRM_I915_PERF_REMOVE_CONFIG | DRM_I915_PERF_REMOVE_CONFIG |
| DRM_I915_QUERY | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_INIT nr=drm_i915_init_t size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 484:DRM_I915_QUERY | DRM_I915_QUERY |
| DRM_I915_GEM_VM_CREATE | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_INIT nr=drm_i915_init_t size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 485:DRM_I915_GEM_VM_CREATE | DRM_I915_GEM_VM_CREATE |
| DRM_I915_GEM_VM_DESTROY | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_INIT nr=drm_i915_init_t size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 486:DRM_I915_GEM_VM_DESTROY | DRM_I915_GEM_VM_DESTROY |
| DRM_I915_GEM_CREATE_EXT | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_INIT nr=drm_i915_init_t size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 487:DRM_I915_GEM_CREATE_EXT | DRM_I915_GEM_CREATE_EXT |
| DRM_IOCTL_I915_INIT | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_INIT nr=drm_i915_init_t size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 490:DRM_IOCTL_I915_INIT | DRM_IOCTL_I915_INIT |
| DRM_IOCTL_I915_FLUSH | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_BATCHBUFFER nr=drm_i915_batchbuffer_t size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 491:DRM_IOCTL_I915_FLUSH | DRM_IOCTL_I915_FLUSH |
| DRM_IOCTL_I915_FLIP | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_BATCHBUFFER nr=drm_i915_batchbuffer_t size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 492:DRM_IOCTL_I915_FLIP | DRM_IOCTL_I915_FLIP |
| DRM_IOCTL_I915_BATCHBUFFER | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_BATCHBUFFER nr=drm_i915_batchbuffer_t size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 493:DRM_IOCTL_I915_BATCHBUFFER | DRM_IOCTL_I915_BATCHBUFFER |
| DRM_IOCTL_I915_IRQ_EMIT | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_IRQ_WAIT nr=drm_i915_irq_wait_t size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 494:DRM_IOCTL_I915_IRQ_EMIT | DRM_IOCTL_I915_IRQ_EMIT |
| DRM_IOCTL_I915_IRQ_WAIT | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_IRQ_WAIT nr=drm_i915_irq_wait_t size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 495:DRM_IOCTL_I915_IRQ_WAIT | DRM_IOCTL_I915_IRQ_WAIT |
| DRM_IOCTL_I915_GETPARAM | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_SETPARAM nr=drm_i915_setparam_t size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 496:DRM_IOCTL_I915_GETPARAM | DRM_IOCTL_I915_GETPARAM |
| DRM_IOCTL_I915_SETPARAM | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_SETPARAM nr=drm_i915_setparam_t size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 497:DRM_IOCTL_I915_SETPARAM | DRM_IOCTL_I915_SETPARAM |
| DRM_IOCTL_I915_ALLOC | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_FREE nr=drm_i915_mem_free_t size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 498:DRM_IOCTL_I915_ALLOC | DRM_IOCTL_I915_ALLOC |
| DRM_IOCTL_I915_FREE | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_FREE nr=drm_i915_mem_free_t size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 499:DRM_IOCTL_I915_FREE | DRM_IOCTL_I915_FREE |
| DRM_IOCTL_I915_INIT_HEAP | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_INIT_HEAP nr=drm_i915_mem_init_heap_t size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 500:DRM_IOCTL_I915_INIT_HEAP | DRM_IOCTL_I915_INIT_HEAP |
| DRM_IOCTL_I915_CMDBUFFER | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_CMDBUFFER nr=drm_i915_cmdbuffer_t size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 501:DRM_IOCTL_I915_CMDBUFFER | DRM_IOCTL_I915_CMDBUFFER |
| DRM_IOCTL_I915_DESTROY_HEAP | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_DESTROY_HEAP nr=drm_i915_mem_destroy_heap_t size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 502:DRM_IOCTL_I915_DESTROY_HEAP | DRM_IOCTL_I915_DESTROY_HEAP |
| DRM_IOCTL_I915_SET_VBLANK_PIPE | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_SET_VBLANK_PIPE nr=drm_i915_vblank_pipe_t size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 503:DRM_IOCTL_I915_SET_VBLANK_PIPE | DRM_IOCTL_I915_SET_VBLANK_PIPE |
| DRM_IOCTL_I915_GET_VBLANK_PIPE | ioctl（dir=R） | type=DRM_COMMAND_BASE + DRM_I915_GET_VBLANK_PIPE nr=drm_i915_vblank_pipe_t size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 504:DRM_IOCTL_I915_GET_VBLANK_PIPE | DRM_IOCTL_I915_GET_VBLANK_PIPE |
| DRM_IOCTL_I915_VBLANK_SWAP | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_HWS_ADDR nr=struct drm_i915_gem_init size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 505:DRM_IOCTL_I915_VBLANK_SWAP | DRM_IOCTL_I915_VBLANK_SWAP |
| DRM_IOCTL_I915_HWS_ADDR | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_HWS_ADDR nr=struct drm_i915_gem_init size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 506:DRM_IOCTL_I915_HWS_ADDR | DRM_IOCTL_I915_HWS_ADDR |
| DRM_IOCTL_I915_GEM_INIT | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_GEM_INIT nr=struct drm_i915_gem_init size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 507:DRM_IOCTL_I915_GEM_INIT | DRM_IOCTL_I915_GEM_INIT |
| DRM_IOCTL_I915_GEM_EXECBUFFER | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_GEM_EXECBUFFER nr=struct drm_i915_gem_execbuffer size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 508:DRM_IOCTL_I915_GEM_EXECBUFFER | DRM_IOCTL_I915_GEM_EXECBUFFER |
| DRM_IOCTL_I915_GEM_EXECBUFFER2 | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_GEM_EXECBUFFER2 nr=struct drm_i915_gem_execbuffer2 size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 509:DRM_IOCTL_I915_GEM_EXECBUFFER2 | DRM_IOCTL_I915_GEM_EXECBUFFER2 |
| DRM_IOCTL_I915_GEM_EXECBUFFER2_WR | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_GEM_UNPIN nr=struct drm_i915_gem_unpin size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 510:DRM_IOCTL_I915_GEM_EXECBUFFER2_WR | DRM_IOCTL_I915_GEM_EXECBUFFER2_WR |
| DRM_IOCTL_I915_GEM_PIN | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_GEM_UNPIN nr=struct drm_i915_gem_unpin size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 511:DRM_IOCTL_I915_GEM_PIN | DRM_IOCTL_I915_GEM_PIN |
| DRM_IOCTL_I915_GEM_UNPIN | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_GEM_UNPIN nr=struct drm_i915_gem_unpin size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 512:DRM_IOCTL_I915_GEM_UNPIN | DRM_IOCTL_I915_GEM_UNPIN |
| DRM_IOCTL_I915_GEM_BUSY | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_GEM_SET_CACHING nr=struct drm_i915_gem_caching size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 513:DRM_IOCTL_I915_GEM_BUSY | DRM_IOCTL_I915_GEM_BUSY |
| DRM_IOCTL_I915_GEM_SET_CACHING | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_GEM_SET_CACHING nr=struct drm_i915_gem_caching size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 514:DRM_IOCTL_I915_GEM_SET_CACHING | DRM_IOCTL_I915_GEM_SET_CACHING |
| DRM_IOCTL_I915_GET_PIPE_FROM_CRTC_ID | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_OVERLAY_PUT_IMAGE nr=struct drm_intel_overlay_put_image size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 531:DRM_IOCTL_I915_GET_PIPE_FROM_CRTC_ID | DRM_IOCTL_I915_GET_PIPE_FROM_CRTC_ID |
| DRM_IOCTL_I915_GEM_MADVISE | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_OVERLAY_PUT_IMAGE nr=struct drm_intel_overlay_put_image size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 532:DRM_IOCTL_I915_GEM_MADVISE | DRM_IOCTL_I915_GEM_MADVISE |
| DRM_IOCTL_I915_OVERLAY_PUT_IMAGE | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_OVERLAY_PUT_IMAGE nr=struct drm_intel_overlay_put_image size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 533:DRM_IOCTL_I915_OVERLAY_PUT_IMAGE | DRM_IOCTL_I915_OVERLAY_PUT_IMAGE |
| DRM_IOCTL_I915_GEM_CONTEXT_GETPARAM | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_PERF_OPEN nr=struct drm_i915_perf_open_param size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 544:DRM_IOCTL_I915_GEM_CONTEXT_GETPARAM | DRM_IOCTL_I915_GEM_CONTEXT_GETPARAM |
| DRM_IOCTL_I915_GEM_CONTEXT_SETPARAM | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_PERF_OPEN nr=struct drm_i915_perf_open_param size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 545:DRM_IOCTL_I915_GEM_CONTEXT_SETPARAM | DRM_IOCTL_I915_GEM_CONTEXT_SETPARAM |
| DRM_IOCTL_I915_PERF_OPEN | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_PERF_OPEN nr=struct drm_i915_perf_open_param size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 546:DRM_IOCTL_I915_PERF_OPEN | DRM_IOCTL_I915_PERF_OPEN |
| DRM_IOCTL_I915_PERF_ADD_CONFIG | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_PERF_ADD_CONFIG nr=struct drm_i915_perf_oa_config size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 547:DRM_IOCTL_I915_PERF_ADD_CONFIG | DRM_IOCTL_I915_PERF_ADD_CONFIG |
| DRM_IOCTL_I915_PERF_REMOVE_CONFIG | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_I915_PERF_REMOVE_CONFIG nr=__u64 size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 548:DRM_IOCTL_I915_PERF_REMOVE_CONFIG | DRM_IOCTL_I915_PERF_REMOVE_CONFIG |
| I915_PERF_IOCTL_ENABLE | ioctl（dir=-） | type='i' nr=0x0 size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 2917:I915_PERF_IOCTL_ENABLE | I915_PERF_IOCTL_ENABLE |
| I915_PERF_IOCTL_DISABLE | ioctl（dir=-） | type='i' nr=0x1 size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 2926:I915_PERF_IOCTL_DISABLE | I915_PERF_IOCTL_DISABLE |
| I915_PERF_IOCTL_CONFIG | ioctl（dir=-） | type='i' nr=0x2 size=0 | include/uapi/drm/i915_drm.h | AI 可经 ioctl 控制该设备 | 2939:I915_PERF_IOCTL_CONFIG | I915_PERF_IOCTL_CONFIG |
| DRM_IVPU_CMDQ_DESTROY | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_IVPU_SET_PARAM nr=struct drm_ivpu_param size=0 | include/uapi/drm/ivpu_accel.h | AI 可经 ioctl 控制该设备 | 26:DRM_IVPU_CMDQ_DESTROY | DRM_IVPU_CMDQ_DESTROY |
| DRM_IVPU_CMDQ_SUBMIT | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_IVPU_SET_PARAM nr=struct drm_ivpu_param size=0 | include/uapi/drm/ivpu_accel.h | AI 可经 ioctl 控制该设备 | 27:DRM_IVPU_CMDQ_SUBMIT | DRM_IVPU_CMDQ_SUBMIT |
| DRM_IOCTL_IVPU_GET_PARAM | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_IVPU_SET_PARAM nr=struct drm_ivpu_param size=0 | include/uapi/drm/ivpu_accel.h | AI 可经 ioctl 控制该设备 | 29:DRM_IOCTL_IVPU_GET_PARAM | DRM_IOCTL_IVPU_GET_PARAM |
| DRM_IOCTL_IVPU_SET_PARAM | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_IVPU_SET_PARAM nr=struct drm_ivpu_param size=0 | include/uapi/drm/ivpu_accel.h | AI 可经 ioctl 控制该设备 | 32:DRM_IOCTL_IVPU_SET_PARAM | DRM_IOCTL_IVPU_SET_PARAM |
| DRM_IOCTL_IVPU_BO_CREATE | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_IVPU_SUBMIT nr=struct drm_ivpu_submit size=0 | include/uapi/drm/ivpu_accel.h | AI 可经 ioctl 控制该设备 | 35:DRM_IOCTL_IVPU_BO_CREATE | DRM_IOCTL_IVPU_BO_CREATE |
| DRM_IOCTL_IVPU_BO_INFO | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_IVPU_SUBMIT nr=struct drm_ivpu_submit size=0 | include/uapi/drm/ivpu_accel.h | AI 可经 ioctl 控制该设备 | 38:DRM_IOCTL_IVPU_BO_INFO | DRM_IOCTL_IVPU_BO_INFO |
| DRM_IOCTL_IVPU_SUBMIT | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_IVPU_SUBMIT nr=struct drm_ivpu_submit size=0 | include/uapi/drm/ivpu_accel.h | AI 可经 ioctl 控制该设备 | 41:DRM_IOCTL_IVPU_SUBMIT | DRM_IOCTL_IVPU_SUBMIT |
| DRM_IOCTL_IVPU_METRIC_STREAMER_START | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_IVPU_METRIC_STREAMER_STOP nr=\ 		struct drm_ivpu_metric_streamer_stop size=0 | include/uapi/drm/ivpu_accel.h | AI 可经 ioctl 控制该设备 | 47:DRM_IOCTL_IVPU_METRIC_STREAMER_START | DRM_IOCTL_IVPU_METRIC_STREAMER_START |
| DRM_IOCTL_IVPU_METRIC_STREAMER_STOP | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_IVPU_METRIC_STREAMER_STOP nr=\ 		struct drm_ivpu_metric_streamer_stop size=0 | include/uapi/drm/ivpu_accel.h | AI 可经 ioctl 控制该设备 | 51:DRM_IOCTL_IVPU_METRIC_STREAMER_STOP | DRM_IOCTL_IVPU_METRIC_STREAMER_STOP |
| DRM_IOCTL_IVPU_CMDQ_CREATE | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_IVPU_CMDQ_DESTROY nr=struct drm_ivpu_cmdq_destroy size=0 | include/uapi/drm/ivpu_accel.h | AI 可经 ioctl 控制该设备 | 63:DRM_IOCTL_IVPU_CMDQ_CREATE | DRM_IOCTL_IVPU_CMDQ_CREATE |
| DRM_IOCTL_IVPU_CMDQ_DESTROY | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_IVPU_CMDQ_DESTROY nr=struct drm_ivpu_cmdq_destroy size=0 | include/uapi/drm/ivpu_accel.h | AI 可经 ioctl 控制该设备 | 66:DRM_IOCTL_IVPU_CMDQ_DESTROY | DRM_IOCTL_IVPU_CMDQ_DESTROY |
| DRM_IOCTL_IVPU_CMDQ_SUBMIT | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_IVPU_CMDQ_SUBMIT nr=struct drm_ivpu_cmdq_submit size=0 | include/uapi/drm/ivpu_accel.h | AI 可经 ioctl 控制该设备 | 69:DRM_IOCTL_IVPU_CMDQ_SUBMIT | DRM_IOCTL_IVPU_CMDQ_SUBMIT |
| DRM_IOCTL_LIMA_GET_PARAM | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_LIMA_GEM_SUBMIT nr=struct drm_lima_gem_submit size=0 | include/uapi/drm/lima_drm.h | AI 可经 ioctl 控制该设备 | 164:DRM_IOCTL_LIMA_GET_PARAM | DRM_IOCTL_LIMA_GET_PARAM |
| DRM_IOCTL_LIMA_GEM_CREATE | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_LIMA_GEM_SUBMIT nr=struct drm_lima_gem_submit size=0 | include/uapi/drm/lima_drm.h | AI 可经 ioctl 控制该设备 | 165:DRM_IOCTL_LIMA_GEM_CREATE | DRM_IOCTL_LIMA_GEM_CREATE |
| DRM_IOCTL_LIMA_GEM_INFO | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_LIMA_GEM_SUBMIT nr=struct drm_lima_gem_submit size=0 | include/uapi/drm/lima_drm.h | AI 可经 ioctl 控制该设备 | 166:DRM_IOCTL_LIMA_GEM_INFO | DRM_IOCTL_LIMA_GEM_INFO |
| DRM_IOCTL_LIMA_GEM_SUBMIT | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_LIMA_GEM_SUBMIT nr=struct drm_lima_gem_submit size=0 | include/uapi/drm/lima_drm.h | AI 可经 ioctl 控制该设备 | 167:DRM_IOCTL_LIMA_GEM_SUBMIT | DRM_IOCTL_LIMA_GEM_SUBMIT |
| DRM_IOCTL_LIMA_GEM_WAIT | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_LIMA_GEM_WAIT nr=struct drm_lima_gem_wait size=0 | include/uapi/drm/lima_drm.h | AI 可经 ioctl 控制该设备 | 168:DRM_IOCTL_LIMA_GEM_WAIT | DRM_IOCTL_LIMA_GEM_WAIT |
| DRM_IOCTL_LIMA_CTX_CREATE | ioctl（dir=R） | type=DRM_COMMAND_BASE + DRM_LIMA_CTX_CREATE nr=struct drm_lima_ctx_create size=0 | include/uapi/drm/lima_drm.h | AI 可经 ioctl 控制该设备 | 169:DRM_IOCTL_LIMA_CTX_CREATE | DRM_IOCTL_LIMA_CTX_CREATE |
| DRM_IOCTL_LIMA_CTX_FREE | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_LIMA_CTX_FREE nr=struct drm_lima_ctx_free size=0 | include/uapi/drm/lima_drm.h | AI 可经 ioctl 控制该设备 | 170:DRM_IOCTL_LIMA_CTX_FREE | DRM_IOCTL_LIMA_CTX_FREE |
| DRM_PANFROST_CREATE_BO | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_PANFROST_SUBMIT nr=struct drm_panfrost_submit size=0 | include/uapi/drm/panfrost_drm.h | AI 可经 ioctl 控制该设备 | 17:DRM_PANFROST_CREATE_BO | DRM_PANFROST_CREATE_BO |
| DRM_PANFROST_MMAP_BO | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_PANFROST_SUBMIT nr=struct drm_panfrost_submit size=0 | include/uapi/drm/panfrost_drm.h | AI 可经 ioctl 控制该设备 | 18:DRM_PANFROST_MMAP_BO | DRM_PANFROST_MMAP_BO |
| DRM_PANFROST_GET_PARAM | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_PANFROST_SUBMIT nr=struct drm_panfrost_submit size=0 | include/uapi/drm/panfrost_drm.h | AI 可经 ioctl 控制该设备 | 19:DRM_PANFROST_GET_PARAM | DRM_PANFROST_GET_PARAM |
| DRM_PANFROST_GET_BO_OFFSET | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_PANFROST_SUBMIT nr=struct drm_panfrost_submit size=0 | include/uapi/drm/panfrost_drm.h | AI 可经 ioctl 控制该设备 | 20:DRM_PANFROST_GET_BO_OFFSET | DRM_PANFROST_GET_BO_OFFSET |
| DRM_PANFROST_PERFCNT_ENABLE | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_PANFROST_SUBMIT nr=struct drm_panfrost_submit size=0 | include/uapi/drm/panfrost_drm.h | AI 可经 ioctl 控制该设备 | 21:DRM_PANFROST_PERFCNT_ENABLE | DRM_PANFROST_PERFCNT_ENABLE |
| DRM_PANFROST_PERFCNT_DUMP | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_PANFROST_SUBMIT nr=struct drm_panfrost_submit size=0 | include/uapi/drm/panfrost_drm.h | AI 可经 ioctl 控制该设备 | 22:DRM_PANFROST_PERFCNT_DUMP | DRM_PANFROST_PERFCNT_DUMP |
| DRM_PANFROST_MADVISE | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_PANFROST_SUBMIT nr=struct drm_panfrost_submit size=0 | include/uapi/drm/panfrost_drm.h | AI 可经 ioctl 控制该设备 | 23:DRM_PANFROST_MADVISE | DRM_PANFROST_MADVISE |
| DRM_PANFROST_SET_LABEL_BO | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_PANFROST_SUBMIT nr=struct drm_panfrost_submit size=0 | include/uapi/drm/panfrost_drm.h | AI 可经 ioctl 控制该设备 | 24:DRM_PANFROST_SET_LABEL_BO | DRM_PANFROST_SET_LABEL_BO |
| DRM_IOCTL_PANFROST_SUBMIT | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_PANFROST_SUBMIT nr=struct drm_panfrost_submit size=0 | include/uapi/drm/panfrost_drm.h | AI 可经 ioctl 控制该设备 | 26:DRM_IOCTL_PANFROST_SUBMIT | DRM_IOCTL_PANFROST_SUBMIT |
| DRM_IOCTL_PANFROST_WAIT_BO | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_PANFROST_WAIT_BO nr=struct drm_panfrost_wait_bo size=0 | include/uapi/drm/panfrost_drm.h | AI 可经 ioctl 控制该设备 | 27:DRM_IOCTL_PANFROST_WAIT_BO | DRM_IOCTL_PANFROST_WAIT_BO |
| DRM_IOCTL_PANFROST_PERFCNT_ENABLE | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_PANFROST_PERFCNT_ENABLE nr=struct drm_panfrost_perfcnt_enable size=0 | include/uapi/drm/panfrost_drm.h | AI 可经 ioctl 控制该设备 | 41:DRM_IOCTL_PANFROST_PERFCNT_ENABLE | DRM_IOCTL_PANFROST_PERFCNT_ENABLE |
| DRM_IOCTL_PANFROST_PERFCNT_DUMP | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_PANFROST_PERFCNT_DUMP nr=struct drm_panfrost_perfcnt_dump size=0 | include/uapi/drm/panfrost_drm.h | AI 可经 ioctl 控制该设备 | 42:DRM_IOCTL_PANFROST_PERFCNT_DUMP | DRM_IOCTL_PANFROST_PERFCNT_DUMP |
| DRM_IOCTL_QAIC_MANAGE | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_QAIC_ATTACH_SLICE_BO nr=struct qaic_attach_slice size=0 | include/uapi/drm/qaic_accel.h | AI 可经 ioctl 控制该设备 | 385:DRM_IOCTL_QAIC_MANAGE | DRM_IOCTL_QAIC_MANAGE |
| DRM_IOCTL_QAIC_CREATE_BO | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_QAIC_ATTACH_SLICE_BO nr=struct qaic_attach_slice size=0 | include/uapi/drm/qaic_accel.h | AI 可经 ioctl 控制该设备 | 386:DRM_IOCTL_QAIC_CREATE_BO | DRM_IOCTL_QAIC_CREATE_BO |
| DRM_IOCTL_QAIC_MMAP_BO | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_QAIC_ATTACH_SLICE_BO nr=struct qaic_attach_slice size=0 | include/uapi/drm/qaic_accel.h | AI 可经 ioctl 控制该设备 | 387:DRM_IOCTL_QAIC_MMAP_BO | DRM_IOCTL_QAIC_MMAP_BO |
| DRM_IOCTL_QAIC_ATTACH_SLICE_BO | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_QAIC_ATTACH_SLICE_BO nr=struct qaic_attach_slice size=0 | include/uapi/drm/qaic_accel.h | AI 可经 ioctl 控制该设备 | 388:DRM_IOCTL_QAIC_ATTACH_SLICE_BO | DRM_IOCTL_QAIC_ATTACH_SLICE_BO |
| DRM_IOCTL_QAIC_EXECUTE_BO | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_QAIC_EXECUTE_BO nr=struct qaic_execute size=0 | include/uapi/drm/qaic_accel.h | AI 可经 ioctl 控制该设备 | 389:DRM_IOCTL_QAIC_EXECUTE_BO | DRM_IOCTL_QAIC_EXECUTE_BO |
| DRM_IOCTL_QAIC_PARTIAL_EXECUTE_BO | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_QAIC_PARTIAL_EXECUTE_BO nr=struct qaic_execute size=0 | include/uapi/drm/qaic_accel.h | AI 可经 ioctl 控制该设备 | 390:DRM_IOCTL_QAIC_PARTIAL_EXECUTE_BO | DRM_IOCTL_QAIC_PARTIAL_EXECUTE_BO |
| DRM_IOCTL_QAIC_WAIT_BO | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_QAIC_WAIT_BO nr=struct qaic_wait size=0 | include/uapi/drm/qaic_accel.h | AI 可经 ioctl 控制该设备 | 391:DRM_IOCTL_QAIC_WAIT_BO | DRM_IOCTL_QAIC_WAIT_BO |
| DRM_IOCTL_QAIC_PERF_STATS_BO | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_QAIC_DETACH_SLICE_BO nr=struct qaic_detach_slice size=0 | include/uapi/drm/qaic_accel.h | AI 可经 ioctl 控制该设备 | 392:DRM_IOCTL_QAIC_PERF_STATS_BO | DRM_IOCTL_QAIC_PERF_STATS_BO |
| DRM_IOCTL_QAIC_DETACH_SLICE_BO | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_QAIC_DETACH_SLICE_BO nr=struct qaic_detach_slice size=0 | include/uapi/drm/qaic_accel.h | AI 可经 ioctl 控制该设备 | 393:DRM_IOCTL_QAIC_DETACH_SLICE_BO | DRM_IOCTL_QAIC_DETACH_SLICE_BO |
| DRM_IOCTL_QXL_ALLOC | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_QXL_EXECBUFFER nr=\ 		struct drm_qxl_execbuffer size=0 | include/uapi/drm/qxl_drm.h | AI 可经 ioctl 控制该设备 | 128:DRM_IOCTL_QXL_ALLOC | DRM_IOCTL_QXL_ALLOC |
| DRM_IOCTL_QXL_MAP | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_QXL_EXECBUFFER nr=\ 		struct drm_qxl_execbuffer size=0 | include/uapi/drm/qxl_drm.h | AI 可经 ioctl 控制该设备 | 131:DRM_IOCTL_QXL_MAP | DRM_IOCTL_QXL_MAP |
| DRM_IOCTL_QXL_EXECBUFFER | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_QXL_EXECBUFFER nr=\ 		struct drm_qxl_execbuffer size=0 | include/uapi/drm/qxl_drm.h | AI 可经 ioctl 控制该设备 | 134:DRM_IOCTL_QXL_EXECBUFFER | DRM_IOCTL_QXL_EXECBUFFER |
| DRM_IOCTL_QXL_UPDATE_AREA | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_QXL_UPDATE_AREA nr=\ 		struct drm_qxl_update_area size=0 | include/uapi/drm/qxl_drm.h | AI 可经 ioctl 控制该设备 | 138:DRM_IOCTL_QXL_UPDATE_AREA | DRM_IOCTL_QXL_UPDATE_AREA |
| DRM_IOCTL_QXL_GETPARAM | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_QXL_CLIENTCAP nr=\ 		struct drm_qxl_clientcap size=0 | include/uapi/drm/qxl_drm.h | AI 可经 ioctl 控制该设备 | 142:DRM_IOCTL_QXL_GETPARAM | DRM_IOCTL_QXL_GETPARAM |
| DRM_IOCTL_QXL_CLIENTCAP | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_QXL_CLIENTCAP nr=\ 		struct drm_qxl_clientcap size=0 | include/uapi/drm/qxl_drm.h | AI 可经 ioctl 控制该设备 | 146:DRM_IOCTL_QXL_CLIENTCAP | DRM_IOCTL_QXL_CLIENTCAP |
| DRM_RADEON_GEM_WAIT_IDLE | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_RADEON_CP_INIT nr=drm_radeon_init_t size=0 | include/uapi/drm/radeon_drm.h | AI 可经 ioctl 控制该设备 | 510:DRM_RADEON_GEM_WAIT_IDLE | DRM_RADEON_GEM_WAIT_IDLE |
| DRM_RADEON_CS | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_RADEON_CP_INIT nr=drm_radeon_init_t size=0 | include/uapi/drm/radeon_drm.h | AI 可经 ioctl 控制该设备 | 511:DRM_RADEON_CS | DRM_RADEON_CS |
| DRM_RADEON_INFO | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_RADEON_CP_INIT nr=drm_radeon_init_t size=0 | include/uapi/drm/radeon_drm.h | AI 可经 ioctl 控制该设备 | 512:DRM_RADEON_INFO | DRM_RADEON_INFO |
| DRM_RADEON_GEM_SET_TILING | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_RADEON_CP_INIT nr=drm_radeon_init_t size=0 | include/uapi/drm/radeon_drm.h | AI 可经 ioctl 控制该设备 | 513:DRM_RADEON_GEM_SET_TILING | DRM_RADEON_GEM_SET_TILING |
| DRM_RADEON_GEM_GET_TILING | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_RADEON_CP_INIT nr=drm_radeon_init_t size=0 | include/uapi/drm/radeon_drm.h | AI 可经 ioctl 控制该设备 | 514:DRM_RADEON_GEM_GET_TILING | DRM_RADEON_GEM_GET_TILING |
| DRM_RADEON_GEM_BUSY | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_RADEON_CP_INIT nr=drm_radeon_init_t size=0 | include/uapi/drm/radeon_drm.h | AI 可经 ioctl 控制该设备 | 515:DRM_RADEON_GEM_BUSY | DRM_RADEON_GEM_BUSY |
| DRM_RADEON_GEM_VA | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_RADEON_CP_INIT nr=drm_radeon_init_t size=0 | include/uapi/drm/radeon_drm.h | AI 可经 ioctl 控制该设备 | 516:DRM_RADEON_GEM_VA | DRM_RADEON_GEM_VA |
| DRM_RADEON_GEM_OP | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_RADEON_CP_INIT nr=drm_radeon_init_t size=0 | include/uapi/drm/radeon_drm.h | AI 可经 ioctl 控制该设备 | 517:DRM_RADEON_GEM_OP | DRM_RADEON_GEM_OP |
| DRM_RADEON_GEM_USERPTR | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_RADEON_CP_INIT nr=drm_radeon_init_t size=0 | include/uapi/drm/radeon_drm.h | AI 可经 ioctl 控制该设备 | 518:DRM_RADEON_GEM_USERPTR | DRM_RADEON_GEM_USERPTR |
| DRM_IOCTL_RADEON_CP_INIT | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_RADEON_CP_INIT nr=drm_radeon_init_t size=0 | include/uapi/drm/radeon_drm.h | AI 可经 ioctl 控制该设备 | 520:DRM_IOCTL_RADEON_CP_INIT | DRM_IOCTL_RADEON_CP_INIT |
| DRM_IOCTL_RADEON_CP_STOP | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_RADEON_CP_STOP nr=drm_radeon_cp_stop_t size=0 | include/uapi/drm/radeon_drm.h | AI 可经 ioctl 控制该设备 | 522:DRM_IOCTL_RADEON_CP_STOP | DRM_IOCTL_RADEON_CP_STOP |
| DRM_IOCTL_RADEON_FULLSCREEN | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_RADEON_FULLSCREEN nr=drm_radeon_fullscreen_t size=0 | include/uapi/drm/radeon_drm.h | AI 可经 ioctl 控制该设备 | 526:DRM_IOCTL_RADEON_FULLSCREEN | DRM_IOCTL_RADEON_FULLSCREEN |
| DRM_IOCTL_RADEON_CLEAR | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_RADEON_CLEAR nr=drm_radeon_clear_t size=0 | include/uapi/drm/radeon_drm.h | AI 可经 ioctl 控制该设备 | 528:DRM_IOCTL_RADEON_CLEAR | DRM_IOCTL_RADEON_CLEAR |
| DRM_IOCTL_RADEON_VERTEX | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_RADEON_VERTEX nr=drm_radeon_vertex_t size=0 | include/uapi/drm/radeon_drm.h | AI 可经 ioctl 控制该设备 | 529:DRM_IOCTL_RADEON_VERTEX | DRM_IOCTL_RADEON_VERTEX |
| DRM_IOCTL_RADEON_INDICES | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_RADEON_INDICES nr=drm_radeon_indices_t size=0 | include/uapi/drm/radeon_drm.h | AI 可经 ioctl 控制该设备 | 530:DRM_IOCTL_RADEON_INDICES | DRM_IOCTL_RADEON_INDICES |
| DRM_IOCTL_RADEON_STIPPLE | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_RADEON_STIPPLE nr=drm_radeon_stipple_t size=0 | include/uapi/drm/radeon_drm.h | AI 可经 ioctl 控制该设备 | 531:DRM_IOCTL_RADEON_STIPPLE | DRM_IOCTL_RADEON_STIPPLE |
| DRM_IOCTL_RADEON_INDIRECT | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_RADEON_VERTEX2 nr=drm_radeon_vertex2_t size=0 | include/uapi/drm/radeon_drm.h | AI 可经 ioctl 控制该设备 | 532:DRM_IOCTL_RADEON_INDIRECT | DRM_IOCTL_RADEON_INDIRECT |
| DRM_IOCTL_RADEON_TEXTURE | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_RADEON_VERTEX2 nr=drm_radeon_vertex2_t size=0 | include/uapi/drm/radeon_drm.h | AI 可经 ioctl 控制该设备 | 533:DRM_IOCTL_RADEON_TEXTURE | DRM_IOCTL_RADEON_TEXTURE |
| DRM_IOCTL_RADEON_VERTEX2 | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_RADEON_VERTEX2 nr=drm_radeon_vertex2_t size=0 | include/uapi/drm/radeon_drm.h | AI 可经 ioctl 控制该设备 | 534:DRM_IOCTL_RADEON_VERTEX2 | DRM_IOCTL_RADEON_VERTEX2 |
| DRM_IOCTL_RADEON_CMDBUF | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_RADEON_CMDBUF nr=drm_radeon_cmd_buffer_t size=0 | include/uapi/drm/radeon_drm.h | AI 可经 ioctl 控制该设备 | 535:DRM_IOCTL_RADEON_CMDBUF | DRM_IOCTL_RADEON_CMDBUF |
| DRM_IOCTL_RADEON_ALLOC | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_RADEON_FREE nr=drm_radeon_mem_free_t size=0 | include/uapi/drm/radeon_drm.h | AI 可经 ioctl 控制该设备 | 538:DRM_IOCTL_RADEON_ALLOC | DRM_IOCTL_RADEON_ALLOC |
| DRM_IOCTL_RADEON_FREE | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_RADEON_FREE nr=drm_radeon_mem_free_t size=0 | include/uapi/drm/radeon_drm.h | AI 可经 ioctl 控制该设备 | 539:DRM_IOCTL_RADEON_FREE | DRM_IOCTL_RADEON_FREE |
| DRM_IOCTL_RADEON_INIT_HEAP | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_RADEON_INIT_HEAP nr=drm_radeon_mem_init_heap_t size=0 | include/uapi/drm/radeon_drm.h | AI 可经 ioctl 控制该设备 | 540:DRM_IOCTL_RADEON_INIT_HEAP | DRM_IOCTL_RADEON_INIT_HEAP |
| DRM_IOCTL_RADEON_IRQ_EMIT | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_RADEON_IRQ_WAIT nr=drm_radeon_irq_wait_t size=0 | include/uapi/drm/radeon_drm.h | AI 可经 ioctl 控制该设备 | 541:DRM_IOCTL_RADEON_IRQ_EMIT | DRM_IOCTL_RADEON_IRQ_EMIT |
| DRM_IOCTL_RADEON_IRQ_WAIT | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_RADEON_IRQ_WAIT nr=drm_radeon_irq_wait_t size=0 | include/uapi/drm/radeon_drm.h | AI 可经 ioctl 控制该设备 | 542:DRM_IOCTL_RADEON_IRQ_WAIT | DRM_IOCTL_RADEON_IRQ_WAIT |
| DRM_IOCTL_RADEON_SETPARAM | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_RADEON_SETPARAM nr=drm_radeon_setparam_t size=0 | include/uapi/drm/radeon_drm.h | AI 可经 ioctl 控制该设备 | 544:DRM_IOCTL_RADEON_SETPARAM | DRM_IOCTL_RADEON_SETPARAM |
| DRM_IOCTL_RADEON_SURF_ALLOC | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_RADEON_SURF_ALLOC nr=drm_radeon_surface_alloc_t size=0 | include/uapi/drm/radeon_drm.h | AI 可经 ioctl 控制该设备 | 545:DRM_IOCTL_RADEON_SURF_ALLOC | DRM_IOCTL_RADEON_SURF_ALLOC |
| DRM_IOCTL_RADEON_SURF_FREE | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_RADEON_SURF_FREE nr=drm_radeon_surface_free_t size=0 | include/uapi/drm/radeon_drm.h | AI 可经 ioctl 控制该设备 | 546:DRM_IOCTL_RADEON_SURF_FREE | DRM_IOCTL_RADEON_SURF_FREE |
| DRM_IOCTL_RADEON_GEM_PWRITE | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_RADEON_GEM_WAIT_IDLE nr=struct drm_radeon_gem_wait_idle size=0 | include/uapi/drm/radeon_drm.h | AI 可经 ioctl 控制该设备 | 552:DRM_IOCTL_RADEON_GEM_PWRITE | DRM_IOCTL_RADEON_GEM_PWRITE |
| DRM_IOCTL_RADEON_GEM_SET_DOMAIN | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_RADEON_GEM_WAIT_IDLE nr=struct drm_radeon_gem_wait_idle size=0 | include/uapi/drm/radeon_drm.h | AI 可经 ioctl 控制该设备 | 553:DRM_IOCTL_RADEON_GEM_SET_DOMAIN | DRM_IOCTL_RADEON_GEM_SET_DOMAIN |
| DRM_IOCTL_RADEON_GEM_WAIT_IDLE | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_RADEON_GEM_WAIT_IDLE nr=struct drm_radeon_gem_wait_idle size=0 | include/uapi/drm/radeon_drm.h | AI 可经 ioctl 控制该设备 | 554:DRM_IOCTL_RADEON_GEM_WAIT_IDLE | DRM_IOCTL_RADEON_GEM_WAIT_IDLE |
| DRM_ROCKET_CREATE_BO | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_ROCKET_SUBMIT nr=struct drm_rocket_submit size=0 | include/uapi/drm/rocket_accel.h | AI 可经 ioctl 控制该设备 | 14:DRM_ROCKET_CREATE_BO | DRM_ROCKET_CREATE_BO |
| DRM_ROCKET_SUBMIT | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_ROCKET_SUBMIT nr=struct drm_rocket_submit size=0 | include/uapi/drm/rocket_accel.h | AI 可经 ioctl 控制该设备 | 15:DRM_ROCKET_SUBMIT | DRM_ROCKET_SUBMIT |
| DRM_ROCKET_PREP_BO | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_ROCKET_SUBMIT nr=struct drm_rocket_submit size=0 | include/uapi/drm/rocket_accel.h | AI 可经 ioctl 控制该设备 | 16:DRM_ROCKET_PREP_BO | DRM_ROCKET_PREP_BO |
| DRM_ROCKET_FINI_BO | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_ROCKET_SUBMIT nr=struct drm_rocket_submit size=0 | include/uapi/drm/rocket_accel.h | AI 可经 ioctl 控制该设备 | 17:DRM_ROCKET_FINI_BO | DRM_ROCKET_FINI_BO |
| DRM_IOCTL_ROCKET_CREATE_BO | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_ROCKET_SUBMIT nr=struct drm_rocket_submit size=0 | include/uapi/drm/rocket_accel.h | AI 可经 ioctl 控制该设备 | 19:DRM_IOCTL_ROCKET_CREATE_BO | DRM_IOCTL_ROCKET_CREATE_BO |
| DRM_IOCTL_ROCKET_SUBMIT | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_ROCKET_SUBMIT nr=struct drm_rocket_submit size=0 | include/uapi/drm/rocket_accel.h | AI 可经 ioctl 控制该设备 | 20:DRM_IOCTL_ROCKET_SUBMIT | DRM_IOCTL_ROCKET_SUBMIT |
| DRM_IOCTL_ROCKET_PREP_BO | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_ROCKET_PREP_BO nr=struct drm_rocket_prep_bo size=0 | include/uapi/drm/rocket_accel.h | AI 可经 ioctl 控制该设备 | 21:DRM_IOCTL_ROCKET_PREP_BO | DRM_IOCTL_ROCKET_PREP_BO |
| DRM_IOCTL_ROCKET_FINI_BO | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_ROCKET_FINI_BO nr=struct drm_rocket_fini_bo size=0 | include/uapi/drm/rocket_accel.h | AI 可经 ioctl 控制该设备 | 22:DRM_IOCTL_ROCKET_FINI_BO | DRM_IOCTL_ROCKET_FINI_BO |
| DRM_IOCTL_V3D_GET_PARAM | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_V3D_SUBMIT_TFU nr=struct drm_v3d_submit_tfu size=0 | include/uapi/drm/v3d_drm.h | AI 可经 ioctl 控制该设备 | 52:DRM_IOCTL_V3D_GET_PARAM | DRM_IOCTL_V3D_GET_PARAM |
| DRM_IOCTL_V3D_GET_BO_OFFSET | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_V3D_SUBMIT_TFU nr=struct drm_v3d_submit_tfu size=0 | include/uapi/drm/v3d_drm.h | AI 可经 ioctl 控制该设备 | 53:DRM_IOCTL_V3D_GET_BO_OFFSET | DRM_IOCTL_V3D_GET_BO_OFFSET |
| DRM_IOCTL_V3D_SUBMIT_TFU | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_V3D_SUBMIT_TFU nr=struct drm_v3d_submit_tfu size=0 | include/uapi/drm/v3d_drm.h | AI 可经 ioctl 控制该设备 | 54:DRM_IOCTL_V3D_SUBMIT_TFU | DRM_IOCTL_V3D_SUBMIT_TFU |
| DRM_IOCTL_V3D_SUBMIT_CSD | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_V3D_SUBMIT_CSD nr=struct drm_v3d_submit_csd size=0 | include/uapi/drm/v3d_drm.h | AI 可经 ioctl 控制该设备 | 55:DRM_IOCTL_V3D_SUBMIT_CSD | DRM_IOCTL_V3D_SUBMIT_CSD |
| DRM_IOCTL_V3D_PERFMON_DESTROY | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_V3D_SUBMIT_CPU nr=struct drm_v3d_submit_cpu size=0 | include/uapi/drm/v3d_drm.h | AI 可经 ioctl 控制该设备 | 58:DRM_IOCTL_V3D_PERFMON_DESTROY | DRM_IOCTL_V3D_PERFMON_DESTROY |
| DRM_IOCTL_V3D_PERFMON_GET_VALUES | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_V3D_SUBMIT_CPU nr=struct drm_v3d_submit_cpu size=0 | include/uapi/drm/v3d_drm.h | AI 可经 ioctl 控制该设备 | 60:DRM_IOCTL_V3D_PERFMON_GET_VALUES | DRM_IOCTL_V3D_PERFMON_GET_VALUES |
| DRM_IOCTL_V3D_SUBMIT_CPU | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_V3D_SUBMIT_CPU nr=struct drm_v3d_submit_cpu size=0 | include/uapi/drm/v3d_drm.h | AI 可经 ioctl 控制该设备 | 62:DRM_IOCTL_V3D_SUBMIT_CPU | DRM_IOCTL_V3D_SUBMIT_CPU |
| DRM_IOCTL_V3D_PERFMON_GET_COUNTER | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_V3D_PERFMON_SET_GLOBAL nr=\ 						   struct drm_v3d_perfmon_set_global size=0 | include/uapi/drm/v3d_drm.h | AI 可经 ioctl 控制该设备 | 63:DRM_IOCTL_V3D_PERFMON_GET_COUNTER | DRM_IOCTL_V3D_PERFMON_GET_COUNTER |
| DRM_IOCTL_V3D_PERFMON_SET_GLOBAL | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_V3D_PERFMON_SET_GLOBAL nr=\ 						   struct drm_v3d_perfmon_set_global size=0 | include/uapi/drm/v3d_drm.h | AI 可经 ioctl 控制该设备 | 65:DRM_IOCTL_V3D_PERFMON_SET_GLOBAL | DRM_IOCTL_V3D_PERFMON_SET_GLOBAL |
| DRM_VGEM_FENCE_ATTACH | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_VGEM_FENCE_SIGNAL nr=struct drm_vgem_fence_signal size=0 | include/uapi/drm/vgem_drm.h | AI 可经 ioctl 控制该设备 | 39:DRM_VGEM_FENCE_ATTACH | DRM_VGEM_FENCE_ATTACH |
| DRM_VGEM_FENCE_SIGNAL | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_VGEM_FENCE_SIGNAL nr=struct drm_vgem_fence_signal size=0 | include/uapi/drm/vgem_drm.h | AI 可经 ioctl 控制该设备 | 40:DRM_VGEM_FENCE_SIGNAL | DRM_VGEM_FENCE_SIGNAL |
| DRM_IOCTL_VGEM_FENCE_ATTACH | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_VGEM_FENCE_SIGNAL nr=struct drm_vgem_fence_signal size=0 | include/uapi/drm/vgem_drm.h | AI 可经 ioctl 控制该设备 | 42:DRM_IOCTL_VGEM_FENCE_ATTACH | DRM_IOCTL_VGEM_FENCE_ATTACH |
| DRM_IOCTL_VGEM_FENCE_SIGNAL | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_VGEM_FENCE_SIGNAL nr=struct drm_vgem_fence_signal size=0 | include/uapi/drm/vgem_drm.h | AI 可经 ioctl 控制该设备 | 43:DRM_IOCTL_VGEM_FENCE_SIGNAL | DRM_IOCTL_VGEM_FENCE_SIGNAL |
| DRM_IOCTL_XE_GEM_MMAP_OFFSET | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_XE_VM_DESTROY nr=struct drm_xe_vm_destroy size=0 | include/uapi/drm/xe_drm.h | AI 可经 ioctl 控制该设备 | 114:DRM_IOCTL_XE_GEM_MMAP_OFFSET | DRM_IOCTL_XE_GEM_MMAP_OFFSET |
| DRM_IOCTL_XE_VM_CREATE | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_XE_VM_DESTROY nr=struct drm_xe_vm_destroy size=0 | include/uapi/drm/xe_drm.h | AI 可经 ioctl 控制该设备 | 115:DRM_IOCTL_XE_VM_CREATE | DRM_IOCTL_XE_VM_CREATE |
| DRM_IOCTL_XE_VM_DESTROY | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_XE_VM_DESTROY nr=struct drm_xe_vm_destroy size=0 | include/uapi/drm/xe_drm.h | AI 可经 ioctl 控制该设备 | 116:DRM_IOCTL_XE_VM_DESTROY | DRM_IOCTL_XE_VM_DESTROY |
| DRM_IOCTL_XE_VM_BIND | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_XE_VM_BIND nr=struct drm_xe_vm_bind size=0 | include/uapi/drm/xe_drm.h | AI 可经 ioctl 控制该设备 | 117:DRM_IOCTL_XE_VM_BIND | DRM_IOCTL_XE_VM_BIND |
| DRM_IOCTL_XE_EXEC_QUEUE_CREATE | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_XE_EXEC_QUEUE_DESTROY nr=struct drm_xe_exec_queue_destroy size=0 | include/uapi/drm/xe_drm.h | AI 可经 ioctl 控制该设备 | 118:DRM_IOCTL_XE_EXEC_QUEUE_CREATE | DRM_IOCTL_XE_EXEC_QUEUE_CREATE |
| DRM_IOCTL_XE_EXEC_QUEUE_DESTROY | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_XE_EXEC_QUEUE_DESTROY nr=struct drm_xe_exec_queue_destroy size=0 | include/uapi/drm/xe_drm.h | AI 可经 ioctl 控制该设备 | 119:DRM_IOCTL_XE_EXEC_QUEUE_DESTROY | DRM_IOCTL_XE_EXEC_QUEUE_DESTROY |
| DRM_IOCTL_XE_EXEC_QUEUE_GET_PROPERTY | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_XE_EXEC nr=struct drm_xe_exec size=0 | include/uapi/drm/xe_drm.h | AI 可经 ioctl 控制该设备 | 120:DRM_IOCTL_XE_EXEC_QUEUE_GET_PROPERTY | DRM_IOCTL_XE_EXEC_QUEUE_GET_PROPERTY |
| DRM_IOCTL_XE_EXEC | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_XE_EXEC nr=struct drm_xe_exec size=0 | include/uapi/drm/xe_drm.h | AI 可经 ioctl 控制该设备 | 121:DRM_IOCTL_XE_EXEC | DRM_IOCTL_XE_EXEC |
| DRM_IOCTL_XE_WAIT_USER_FENCE | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_XE_OBSERVATION nr=struct drm_xe_observation_param size=0 | include/uapi/drm/xe_drm.h | AI 可经 ioctl 控制该设备 | 122:DRM_IOCTL_XE_WAIT_USER_FENCE | DRM_IOCTL_XE_WAIT_USER_FENCE |
| DRM_IOCTL_XE_OBSERVATION | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_XE_OBSERVATION nr=struct drm_xe_observation_param size=0 | include/uapi/drm/xe_drm.h | AI 可经 ioctl 控制该设备 | 123:DRM_IOCTL_XE_OBSERVATION | DRM_IOCTL_XE_OBSERVATION |
| DRM_IOCTL_XE_MADVISE | ioctl（dir=W） | type=DRM_COMMAND_BASE + DRM_XE_MADVISE nr=struct drm_xe_madvise size=0 | include/uapi/drm/xe_drm.h | AI 可经 ioctl 控制该设备 | 124:DRM_IOCTL_XE_MADVISE | DRM_IOCTL_XE_MADVISE |
| FWCTL_INFO | ioctl（dir=-） | type=FWCTL_TYPE nr=FWCTL_CMD_INFO size=0 | include/uapi/fwctl/fwctl.h | AI 可经 ioctl 控制该设备 | 71:FWCTL_INFO | FWCTL_INFO |
| FWCTL_RPC | ioctl（dir=-） | type=FWCTL_TYPE nr=FWCTL_CMD_RPC size=0 | include/uapi/fwctl/fwctl.h | AI 可经 ioctl 控制该设备 | 139:FWCTL_RPC | FWCTL_RPC |
| ACRN_IOCTL_TYPE | ioctl（dir=-） | type=ACRN_IOCTL_TYPE nr=0x11 size=0 | include/uapi/linux/acrn.h | AI 可经 ioctl 控制该设备 | 583:ACRN_IOCTL_TYPE | ACRN_IOCTL_TYPE |
| ACRN_IOCTL_CREATE_VM | ioctl（dir=-） | type=ACRN_IOCTL_TYPE nr=0x11 size=0 | include/uapi/linux/acrn.h | AI 可经 ioctl 控制该设备 | 588:ACRN_IOCTL_CREATE_VM | ACRN_IOCTL_CREATE_VM |
| ACRN_IOCTL_DESTROY_VM | ioctl（dir=-） | type=ACRN_IOCTL_TYPE nr=0x11 size=0 | include/uapi/linux/acrn.h | AI 可经 ioctl 控制该设备 | 590:ACRN_IOCTL_DESTROY_VM | ACRN_IOCTL_DESTROY_VM |
| ACRN_IOCTL_START_VM | ioctl（dir=-） | type=ACRN_IOCTL_TYPE nr=0x12 size=0 | include/uapi/linux/acrn.h | AI 可经 ioctl 控制该设备 | 592:ACRN_IOCTL_START_VM | ACRN_IOCTL_START_VM |
| ACRN_IOCTL_PAUSE_VM | ioctl（dir=-） | type=ACRN_IOCTL_TYPE nr=0x13 size=0 | include/uapi/linux/acrn.h | AI 可经 ioctl 控制该设备 | 594:ACRN_IOCTL_PAUSE_VM | ACRN_IOCTL_PAUSE_VM |
| ACRN_IOCTL_RESET_VM | ioctl（dir=-） | type=ACRN_IOCTL_TYPE nr=0x15 size=0 | include/uapi/linux/acrn.h | AI 可经 ioctl 控制该设备 | 596:ACRN_IOCTL_RESET_VM | ACRN_IOCTL_RESET_VM |
| ACRN_IOCTL_SET_VCPU_REGS | ioctl（dir=W） | type=ACRN_IOCTL_TYPE nr=0x16 size=struct acrn_vcpu_regs | include/uapi/linux/acrn.h | AI 可经 ioctl 控制该设备 | 598:ACRN_IOCTL_SET_VCPU_REGS | ACRN_IOCTL_SET_VCPU_REGS |
| ACRN_IOCTL_INJECT_MSI | ioctl（dir=W） | type=ACRN_IOCTL_TYPE nr=0x23 size=struct acrn_msi_entry | include/uapi/linux/acrn.h | AI 可经 ioctl 控制该设备 | 601:ACRN_IOCTL_INJECT_MSI | ACRN_IOCTL_INJECT_MSI |
| ACRN_IOCTL_VM_INTR_MONITOR | ioctl（dir=W） | type=ACRN_IOCTL_TYPE nr=0x24 size=unsigned long | include/uapi/linux/acrn.h | AI 可经 ioctl 控制该设备 | 603:ACRN_IOCTL_VM_INTR_MONITOR | ACRN_IOCTL_VM_INTR_MONITOR |
| ACRN_IOCTL_SET_IRQLINE | ioctl（dir=W） | type=ACRN_IOCTL_TYPE nr=0x25 size=__u64 | include/uapi/linux/acrn.h | AI 可经 ioctl 控制该设备 | 605:ACRN_IOCTL_SET_IRQLINE | ACRN_IOCTL_SET_IRQLINE |
| ACRN_IOCTL_NOTIFY_REQUEST_FINISH | ioctl（dir=W） | type=ACRN_IOCTL_TYPE nr=0x31 size=struct acrn_ioreq_notify | include/uapi/linux/acrn.h | AI 可经 ioctl 控制该设备 | 608:ACRN_IOCTL_NOTIFY_REQUEST_FINISH | ACRN_IOCTL_NOTIFY_REQUEST_FINISH |
| ACRN_IOCTL_CREATE_IOREQ_CLIENT | ioctl（dir=-） | type=ACRN_IOCTL_TYPE nr=0x32 size=0 | include/uapi/linux/acrn.h | AI 可经 ioctl 控制该设备 | 610:ACRN_IOCTL_CREATE_IOREQ_CLIENT | ACRN_IOCTL_CREATE_IOREQ_CLIENT |
| ACRN_IOCTL_ATTACH_IOREQ_CLIENT | ioctl（dir=-） | type=ACRN_IOCTL_TYPE nr=0x33 size=0 | include/uapi/linux/acrn.h | AI 可经 ioctl 控制该设备 | 612:ACRN_IOCTL_ATTACH_IOREQ_CLIENT | ACRN_IOCTL_ATTACH_IOREQ_CLIENT |
| ACRN_IOCTL_DESTROY_IOREQ_CLIENT | ioctl（dir=-） | type=ACRN_IOCTL_TYPE nr=0x34 size=0 | include/uapi/linux/acrn.h | AI 可经 ioctl 控制该设备 | 614:ACRN_IOCTL_DESTROY_IOREQ_CLIENT | ACRN_IOCTL_DESTROY_IOREQ_CLIENT |
| ACRN_IOCTL_CLEAR_VM_IOREQ | ioctl（dir=-） | type=ACRN_IOCTL_TYPE nr=0x35 size=0 | include/uapi/linux/acrn.h | AI 可经 ioctl 控制该设备 | 616:ACRN_IOCTL_CLEAR_VM_IOREQ | ACRN_IOCTL_CLEAR_VM_IOREQ |
| ACRN_IOCTL_SET_MEMSEG | ioctl（dir=W） | type=ACRN_IOCTL_TYPE nr=0x41 size=struct acrn_vm_memmap | include/uapi/linux/acrn.h | AI 可经 ioctl 控制该设备 | 619:ACRN_IOCTL_SET_MEMSEG | ACRN_IOCTL_SET_MEMSEG |
| ACRN_IOCTL_UNSET_MEMSEG | ioctl（dir=W） | type=ACRN_IOCTL_TYPE nr=0x42 size=struct acrn_vm_memmap | include/uapi/linux/acrn.h | AI 可经 ioctl 控制该设备 | 621:ACRN_IOCTL_UNSET_MEMSEG | ACRN_IOCTL_UNSET_MEMSEG |
| ACRN_IOCTL_SET_PTDEV_INTR | ioctl（dir=W） | type=ACRN_IOCTL_TYPE nr=0x53 size=struct acrn_ptdev_irq | include/uapi/linux/acrn.h | AI 可经 ioctl 控制该设备 | 624:ACRN_IOCTL_SET_PTDEV_INTR | ACRN_IOCTL_SET_PTDEV_INTR |
| ACRN_IOCTL_RESET_PTDEV_INTR | ioctl（dir=W） | type=ACRN_IOCTL_TYPE nr=0x54 size=struct acrn_ptdev_irq | include/uapi/linux/acrn.h | AI 可经 ioctl 控制该设备 | 626:ACRN_IOCTL_RESET_PTDEV_INTR | ACRN_IOCTL_RESET_PTDEV_INTR |
| ACRN_IOCTL_ASSIGN_PCIDEV | ioctl（dir=W） | type=ACRN_IOCTL_TYPE nr=0x55 size=struct acrn_pcidev | include/uapi/linux/acrn.h | AI 可经 ioctl 控制该设备 | 628:ACRN_IOCTL_ASSIGN_PCIDEV | ACRN_IOCTL_ASSIGN_PCIDEV |
| ACRN_IOCTL_DEASSIGN_PCIDEV | ioctl（dir=W） | type=ACRN_IOCTL_TYPE nr=0x56 size=struct acrn_pcidev | include/uapi/linux/acrn.h | AI 可经 ioctl 控制该设备 | 630:ACRN_IOCTL_DEASSIGN_PCIDEV | ACRN_IOCTL_DEASSIGN_PCIDEV |
| ACRN_IOCTL_ASSIGN_MMIODEV | ioctl（dir=W） | type=ACRN_IOCTL_TYPE nr=0x57 size=struct acrn_mmiodev | include/uapi/linux/acrn.h | AI 可经 ioctl 控制该设备 | 632:ACRN_IOCTL_ASSIGN_MMIODEV | ACRN_IOCTL_ASSIGN_MMIODEV |
| ACRN_IOCTL_DEASSIGN_MMIODEV | ioctl（dir=W） | type=ACRN_IOCTL_TYPE nr=0x58 size=struct acrn_mmiodev | include/uapi/linux/acrn.h | AI 可经 ioctl 控制该设备 | 634:ACRN_IOCTL_DEASSIGN_MMIODEV | ACRN_IOCTL_DEASSIGN_MMIODEV |
| ACRN_IOCTL_CREATE_VDEV | ioctl（dir=W） | type=ACRN_IOCTL_TYPE nr=0x59 size=struct acrn_vdev | include/uapi/linux/acrn.h | AI 可经 ioctl 控制该设备 | 636:ACRN_IOCTL_CREATE_VDEV | ACRN_IOCTL_CREATE_VDEV |
| ACRN_IOCTL_DESTROY_VDEV | ioctl（dir=W） | type=ACRN_IOCTL_TYPE nr=0x5A size=struct acrn_vdev | include/uapi/linux/acrn.h | AI 可经 ioctl 控制该设备 | 638:ACRN_IOCTL_DESTROY_VDEV | ACRN_IOCTL_DESTROY_VDEV |
| ACRN_IOCTL_PM_GET_CPU_STATE | ioctl（dir=W） | type=ACRN_IOCTL_TYPE nr=0x70 size=struct acrn_ioeventfd | include/uapi/linux/acrn.h | AI 可经 ioctl 控制该设备 | 641:ACRN_IOCTL_PM_GET_CPU_STATE | ACRN_IOCTL_PM_GET_CPU_STATE |
| ACRN_IOCTL_IOEVENTFD | ioctl（dir=W） | type=ACRN_IOCTL_TYPE nr=0x70 size=struct acrn_ioeventfd | include/uapi/linux/acrn.h | AI 可经 ioctl 控制该设备 | 644:ACRN_IOCTL_IOEVENTFD | ACRN_IOCTL_IOEVENTFD |
| ACRN_IOCTL_IRQFD | ioctl（dir=W） | type=ACRN_IOCTL_TYPE nr=0x71 size=struct acrn_irqfd | include/uapi/linux/acrn.h | AI 可经 ioctl 控制该设备 | 646:ACRN_IOCTL_IRQFD | ACRN_IOCTL_IRQFD |
| VIDIOC_AM437X_CCDC_CFG | ioctl（dir=W） | type='V' nr=BASE_VIDIOC_PRIVATE + 1 size=void * | include/uapi/linux/am437x-vpfe.h | AI 可经 ioctl 控制该设备 | 122:VIDIOC_AM437X_CCDC_CFG | VIDIOC_AM437X_CCDC_CFG |
| APM_CAP_RESUME_STANDBY_RING | ioctl（dir=-） | type='A' nr=1 size=0 | include/uapi/linux/apm_bios.h | AI 可经 ioctl 控制该设备 | 125:APM_CAP_RESUME_STANDBY_RING | APM_CAP_RESUME_STANDBY_RING |
| APM_CAP_RESUME_SUSPEND_RING | ioctl（dir=-） | type='A' nr=1 size=0 | include/uapi/linux/apm_bios.h | AI 可经 ioctl 控制该设备 | 126:APM_CAP_RESUME_SUSPEND_RING | APM_CAP_RESUME_SUSPEND_RING |
| APM_CAP_RESUME_STANDBY_PCMCIA | ioctl（dir=-） | type='A' nr=1 size=0 | include/uapi/linux/apm_bios.h | AI 可经 ioctl 控制该设备 | 127:APM_CAP_RESUME_STANDBY_PCMCIA | APM_CAP_RESUME_STANDBY_PCMCIA |
| APM_CAP_RESUME_SUSPEND_PCMCIA | ioctl（dir=-） | type='A' nr=1 size=0 | include/uapi/linux/apm_bios.h | AI 可经 ioctl 控制该设备 | 128:APM_CAP_RESUME_SUSPEND_PCMCIA | APM_CAP_RESUME_SUSPEND_PCMCIA |
| APM_IOC_STANDBY | ioctl（dir=-） | type='A' nr=1 size=0 | include/uapi/linux/apm_bios.h | AI 可经 ioctl 控制该设备 | 135:APM_IOC_STANDBY | APM_IOC_STANDBY |
| APM_IOC_SUSPEND | ioctl（dir=-） | type='A' nr=2 size=0 | include/uapi/linux/apm_bios.h | AI 可经 ioctl 控制该设备 | 136:APM_IOC_SUSPEND | APM_IOC_SUSPEND |
| __LINUX_ARCFB_H__ | ioctl（dir=-） | type='F' nr=0x88 size=0 | include/uapi/linux/arcfb.h | AI 可经 ioctl 控制该设备 | 3:__LINUX_ARCFB_H__ | __LINUX_ARCFB_H__ |
| FBIO_WAITEVENT | ioctl（dir=-） | type='F' nr=0x88 size=0 | include/uapi/linux/arcfb.h | AI 可经 ioctl 控制该设备 | 5:FBIO_WAITEVENT | FBIO_WAITEVENT |
| FBIO_GETCONTROL2 | ioctl（dir=R） | type='F' nr=0x89 size=size_t | include/uapi/linux/arcfb.h | AI 可经 ioctl 控制该设备 | 6:FBIO_GETCONTROL2 | FBIO_GETCONTROL2 |
| __ASPEED_LPC_CTRL_IOCTL_MAGIC | ioctl（dir=W） | type=__ASPEED_LPC_CTRL_IOCTL_MAGIC nr=\ 		0x01 size=struct aspeed_lpc_ctrl_mapping | include/uapi/linux/aspeed-lpc-ctrl.h | AI 可经 ioctl 控制该设备 | 54:__ASPEED_LPC_CTRL_IOCTL_MAGIC | __ASPEED_LPC_CTRL_IOCTL_MAGIC |
| ASPEED_LPC_CTRL_IOCTL_GET_SIZE | ioctl（dir=W） | type=__ASPEED_LPC_CTRL_IOCTL_MAGIC nr=\ 		0x01 size=struct aspeed_lpc_ctrl_mapping | include/uapi/linux/aspeed-lpc-ctrl.h | AI 可经 ioctl 控制该设备 | 56:ASPEED_LPC_CTRL_IOCTL_GET_SIZE | ASPEED_LPC_CTRL_IOCTL_GET_SIZE |
| ASPEED_LPC_CTRL_IOCTL_MAP | ioctl（dir=W） | type=__ASPEED_LPC_CTRL_IOCTL_MAGIC nr=\ 		0x01 size=struct aspeed_lpc_ctrl_mapping | include/uapi/linux/aspeed-lpc-ctrl.h | AI 可经 ioctl 控制该设备 | 59:ASPEED_LPC_CTRL_IOCTL_MAP | ASPEED_LPC_CTRL_IOCTL_MAP |
| __ASPEED_P2A_CTRL_IOCTL_MAGIC | ioctl（dir=W） | type=__ASPEED_P2A_CTRL_IOCTL_MAGIC nr=\ 		0x00 size=struct aspeed_p2a_ctrl_mapping | include/uapi/linux/aspeed-p2a-ctrl.h | AI 可经 ioctl 控制该设备 | 44:__ASPEED_P2A_CTRL_IOCTL_MAGIC | __ASPEED_P2A_CTRL_IOCTL_MAGIC |
| ASPEED_P2A_CTRL_IOCTL_SET_WINDOW | ioctl（dir=W） | type=__ASPEED_P2A_CTRL_IOCTL_MAGIC nr=\ 		0x00 size=struct aspeed_p2a_ctrl_mapping | include/uapi/linux/aspeed-p2a-ctrl.h | AI 可经 ioctl 控制该设备 | 51:ASPEED_P2A_CTRL_IOCTL_SET_WINDOW | ASPEED_P2A_CTRL_IOCTL_SET_WINDOW |
| _LINUX_ATMARP_H | ioctl（dir=-） | type='a' nr=ATMIOC_CLIP+1 size=0 | include/uapi/linux/atmarp.h | AI 可经 ioctl 控制该设备 | 8:_LINUX_ATMARP_H | _LINUX_ATMARP_H |
| ATMARP_RETRY_DELAY | ioctl（dir=-） | type='a' nr=ATMIOC_CLIP+1 size=0 | include/uapi/linux/atmarp.h | AI 可经 ioctl 控制该设备 | 15:ATMARP_RETRY_DELAY | ATMARP_RETRY_DELAY |
| ATMARP_MAX_UNRES_PACKETS | ioctl（dir=-） | type='a' nr=ATMIOC_CLIP+1 size=0 | include/uapi/linux/atmarp.h | AI 可经 ioctl 控制该设备 | 18:ATMARP_MAX_UNRES_PACKETS | ATMARP_MAX_UNRES_PACKETS |
| ATMARPD_CTRL | ioctl（dir=-） | type='a' nr=ATMIOC_CLIP+1 size=0 | include/uapi/linux/atmarp.h | AI 可经 ioctl 控制该设备 | 22:ATMARPD_CTRL | ATMARPD_CTRL |
| ATMARP_MKIP | ioctl（dir=-） | type='a' nr=ATMIOC_CLIP+2 size=0 | include/uapi/linux/atmarp.h | AI 可经 ioctl 控制该设备 | 23:ATMARP_MKIP | ATMARP_MKIP |
| ATMARP_SETENTRY | ioctl（dir=-） | type='a' nr=ATMIOC_CLIP+3 size=0 | include/uapi/linux/atmarp.h | AI 可经 ioctl 控制该设备 | 24:ATMARP_SETENTRY | ATMARP_SETENTRY |
| ATMARP_ENCAP | ioctl（dir=-） | type='a' nr=ATMIOC_CLIP+5 size=0 | include/uapi/linux/atmarp.h | AI 可经 ioctl 控制该设备 | 25:ATMARP_ENCAP | ATMARP_ENCAP |
| BR2684_SETFILT | ioctl（dir=W） | type='a' nr=ATMIOC_BACKEND + 0 size=\ 				struct br2684_filter_set | include/uapi/linux/atmbr2684.h | AI 可经 ioctl 控制该设备 | 115:BR2684_SETFILT | BR2684_SETFILT |
| LINUX_ATMCLIP_H | ioctl（dir=-） | type='a' nr=ATMIOC_CLIP size=0 | include/uapi/linux/atmclip.h | AI 可经 ioctl 控制该设备 | 8:LINUX_ATMCLIP_H | LINUX_ATMCLIP_H |
| RFC1483LLC_LEN | ioctl（dir=-） | type='a' nr=ATMIOC_CLIP size=0 | include/uapi/linux/atmclip.h | AI 可经 ioctl 控制该设备 | 14:RFC1483LLC_LEN | RFC1483LLC_LEN |
| RFC1626_MTU | ioctl（dir=-） | type='a' nr=ATMIOC_CLIP size=0 | include/uapi/linux/atmclip.h | AI 可经 ioctl 控制该设备 | 15:RFC1626_MTU | RFC1626_MTU |
| CLIP_DEFAULT_IDLETIMER | ioctl（dir=-） | type='a' nr=ATMIOC_CLIP size=0 | include/uapi/linux/atmclip.h | AI 可经 ioctl 控制该设备 | 17:CLIP_DEFAULT_IDLETIMER | CLIP_DEFAULT_IDLETIMER |
| CLIP_CHECK_INTERVAL | ioctl（dir=-） | type='a' nr=ATMIOC_CLIP size=0 | include/uapi/linux/atmclip.h | AI 可经 ioctl 控制该设备 | 18:CLIP_CHECK_INTERVAL | CLIP_CHECK_INTERVAL |
| SIOCMKCLIP | ioctl（dir=-） | type='a' nr=ATMIOC_CLIP size=0 | include/uapi/linux/atmclip.h | AI 可经 ioctl 控制该设备 | 20:SIOCMKCLIP | SIOCMKCLIP |
| ATM_GETLINKRATE | ioctl（dir=W） | type='a' nr=ATMIOC_ITF+1 size=struct atmif_sioc | include/uapi/linux/atmdev.h | AI 可经 ioctl 控制该设备 | 55:ATM_GETLINKRATE | ATM_GETLINKRATE |
| ATM_GETNAMES | ioctl（dir=W） | type='a' nr=ATMIOC_ITF+3 size=struct atm_iobuf | include/uapi/linux/atmdev.h | AI 可经 ioctl 控制该设备 | 57:ATM_GETNAMES | ATM_GETNAMES |
| ATM_GETTYPE | ioctl（dir=W） | type='a' nr=ATMIOC_ITF+4 size=struct atmif_sioc | include/uapi/linux/atmdev.h | AI 可经 ioctl 控制该设备 | 59:ATM_GETTYPE | ATM_GETTYPE |
| ATM_GETESI | ioctl（dir=W） | type='a' nr=ATMIOC_ITF+5 size=struct atmif_sioc | include/uapi/linux/atmdev.h | AI 可经 ioctl 控制该设备 | 61:ATM_GETESI | ATM_GETESI |
| ATM_GETADDR | ioctl（dir=W） | type='a' nr=ATMIOC_ITF+6 size=struct atmif_sioc | include/uapi/linux/atmdev.h | AI 可经 ioctl 控制该设备 | 63:ATM_GETADDR | ATM_GETADDR |
| ATM_RSTADDR | ioctl（dir=W） | type='a' nr=ATMIOC_ITF+7 size=struct atmif_sioc | include/uapi/linux/atmdev.h | AI 可经 ioctl 控制该设备 | 65:ATM_RSTADDR | ATM_RSTADDR |
| ATM_ADDADDR | ioctl（dir=W） | type='a' nr=ATMIOC_ITF+8 size=struct atmif_sioc | include/uapi/linux/atmdev.h | AI 可经 ioctl 控制该设备 | 67:ATM_ADDADDR | ATM_ADDADDR |
| ATM_DELADDR | ioctl（dir=W） | type='a' nr=ATMIOC_ITF+9 size=struct atmif_sioc | include/uapi/linux/atmdev.h | AI 可经 ioctl 控制该设备 | 69:ATM_DELADDR | ATM_DELADDR |
| ATM_GETCIRANGE | ioctl（dir=W） | type='a' nr=ATMIOC_ITF+10 size=struct atmif_sioc | include/uapi/linux/atmdev.h | AI 可经 ioctl 控制该设备 | 71:ATM_GETCIRANGE | ATM_GETCIRANGE |
| ATM_SETCIRANGE | ioctl（dir=W） | type='a' nr=ATMIOC_ITF+11 size=struct atmif_sioc | include/uapi/linux/atmdev.h | AI 可经 ioctl 控制该设备 | 73:ATM_SETCIRANGE | ATM_SETCIRANGE |
| ATM_SETESI | ioctl（dir=W） | type='a' nr=ATMIOC_ITF+12 size=struct atmif_sioc | include/uapi/linux/atmdev.h | AI 可经 ioctl 控制该设备 | 75:ATM_SETESI | ATM_SETESI |
| ATM_SETESIF | ioctl（dir=W） | type='a' nr=ATMIOC_ITF+13 size=struct atmif_sioc | include/uapi/linux/atmdev.h | AI 可经 ioctl 控制该设备 | 77:ATM_SETESIF | ATM_SETESIF |
| ATM_ADDLECSADDR | ioctl（dir=W） | type='a' nr=ATMIOC_ITF+14 size=struct atmif_sioc | include/uapi/linux/atmdev.h | AI 可经 ioctl 控制该设备 | 79:ATM_ADDLECSADDR | ATM_ADDLECSADDR |
| ATM_DELLECSADDR | ioctl（dir=W） | type='a' nr=ATMIOC_ITF+15 size=struct atmif_sioc | include/uapi/linux/atmdev.h | AI 可经 ioctl 控制该设备 | 81:ATM_DELLECSADDR | ATM_DELLECSADDR |
| ATM_GETLECSADDR | ioctl（dir=W） | type='a' nr=ATMIOC_ITF+16 size=struct atmif_sioc | include/uapi/linux/atmdev.h | AI 可经 ioctl 控制该设备 | 83:ATM_GETLECSADDR | ATM_GETLECSADDR |
| ATM_GETSTAT | ioctl（dir=W） | type='a' nr=ATMIOC_SARCOM+0 size=struct atmif_sioc | include/uapi/linux/atmdev.h | AI 可经 ioctl 控制该设备 | 86:ATM_GETSTAT | ATM_GETSTAT |
| ATM_GETSTATZ | ioctl（dir=W） | type='a' nr=ATMIOC_SARCOM+1 size=struct atmif_sioc | include/uapi/linux/atmdev.h | AI 可经 ioctl 控制该设备 | 88:ATM_GETSTATZ | ATM_GETSTATZ |
| ATM_GETLOOP | ioctl（dir=W） | type='a' nr=ATMIOC_SARCOM+2 size=struct atmif_sioc | include/uapi/linux/atmdev.h | AI 可经 ioctl 控制该设备 | 90:ATM_GETLOOP | ATM_GETLOOP |
| ATM_SETLOOP | ioctl（dir=W） | type='a' nr=ATMIOC_SARCOM+3 size=struct atmif_sioc | include/uapi/linux/atmdev.h | AI 可经 ioctl 控制该设备 | 92:ATM_SETLOOP | ATM_SETLOOP |
| ATM_QUERYLOOP | ioctl（dir=W） | type='a' nr=ATMIOC_SARCOM+4 size=struct atmif_sioc | include/uapi/linux/atmdev.h | AI 可经 ioctl 控制该设备 | 94:ATM_QUERYLOOP | ATM_QUERYLOOP |
| ATM_SETSC | ioctl（dir=W） | type='a' nr=ATMIOC_SPECIAL+1 size=int | include/uapi/linux/atmdev.h | AI 可经 ioctl 控制该设备 | 96:ATM_SETSC | ATM_SETSC |
| ATM_SETBACKEND | ioctl（dir=W） | type='a' nr=ATMIOC_SPECIAL+2 size=atm_backend_t | include/uapi/linux/atmdev.h | AI 可经 ioctl 控制该设备 | 98:ATM_SETBACKEND | ATM_SETBACKEND |
| ATM_NEWBACKENDIF | ioctl（dir=W） | type='a' nr=ATMIOC_SPECIAL+3 size=atm_backend_t | include/uapi/linux/atmdev.h | AI 可经 ioctl 控制该设备 | 100:ATM_NEWBACKENDIF | ATM_NEWBACKENDIF |
| ATM_ADDPARTY | ioctl（dir=W） | type='a' nr=ATMIOC_SPECIAL+4 size=struct atm_iobuf | include/uapi/linux/atmdev.h | AI 可经 ioctl 控制该设备 | 102:ATM_ADDPARTY | ATM_ADDPARTY |
| ATM_DROPPARTY | ioctl（dir=W） | type='a' nr=ATMIOC_SPECIAL+5 size=int | include/uapi/linux/atmdev.h | AI 可经 ioctl 控制该设备 | 104:ATM_DROPPARTY | ATM_DROPPARTY |
| _ATMLEC_H_ | ioctl（dir=-） | type='a' nr=ATMIOC_LANE size=0 | include/uapi/linux/atmlec.h | AI 可经 ioctl 控制该设备 | 9:_ATMLEC_H_ | _ATMLEC_H_ |
| ATMLEC_CTRL | ioctl（dir=-） | type='a' nr=ATMIOC_LANE size=0 | include/uapi/linux/atmlec.h | AI 可经 ioctl 控制该设备 | 18:ATMLEC_CTRL | ATMLEC_CTRL |
| ATMLEC_DATA | ioctl（dir=-） | type='a' nr=ATMIOC_LANE+1 size=0 | include/uapi/linux/atmlec.h | AI 可经 ioctl 控制该设备 | 19:ATMLEC_DATA | ATMLEC_DATA |
| ATMLEC_MCAST | ioctl（dir=-） | type='a' nr=ATMIOC_LANE+2 size=0 | include/uapi/linux/atmlec.h | AI 可经 ioctl 控制该设备 | 20:ATMLEC_MCAST | ATMLEC_MCAST |
| _ATMMPC_H_ | ioctl（dir=-） | type='a' nr=ATMIOC_MPOA size=0 | include/uapi/linux/atmmpc.h | AI 可经 ioctl 控制该设备 | 3:_ATMMPC_H_ | _ATMMPC_H_ |
| ATMMPC_CTRL | ioctl（dir=-） | type='a' nr=ATMIOC_MPOA size=0 | include/uapi/linux/atmmpc.h | AI 可经 ioctl 控制该设备 | 10:ATMMPC_CTRL | ATMMPC_CTRL |
| ATMMPC_DATA | ioctl（dir=-） | type='a' nr=ATMIOC_MPOA+1 size=0 | include/uapi/linux/atmmpc.h | AI 可经 ioctl 控制该设备 | 11:ATMMPC_DATA | ATMMPC_DATA |
| _LINUX_ATMSVC_H | ioctl（dir=-） | type='a' nr=ATMIOC_SPECIAL size=0 | include/uapi/linux/atmsvc.h | AI 可经 ioctl 控制该设备 | 8:_LINUX_ATMSVC_H | _LINUX_ATMSVC_H |
| ATMSIGD_CTRL | ioctl（dir=-） | type='a' nr=ATMIOC_SPECIAL size=0 | include/uapi/linux/atmsvc.h | AI 可经 ioctl 控制该设备 | 15:ATMSIGD_CTRL | ATMSIGD_CTRL |
| LINUX_ATM_ENI_H | ioctl（dir=W） | type='a' nr=ATMIOC_SARPRV size=struct atmif_sioc | include/uapi/linux/atm_eni.h | AI 可经 ioctl 控制该设备 | 9:LINUX_ATM_ENI_H | LINUX_ATM_ENI_H |
| ENI_MEMDUMP | ioctl（dir=W） | type='a' nr=ATMIOC_SARPRV size=struct atmif_sioc | include/uapi/linux/atm_eni.h | AI 可经 ioctl 控制该设备 | 19:ENI_MEMDUMP | ENI_MEMDUMP |
| ENI_SETMULT | ioctl（dir=W） | type='a' nr=ATMIOC_SARPRV+7 size=struct atmif_sioc | include/uapi/linux/atm_eni.h | AI 可经 ioctl 控制该设备 | 21:ENI_SETMULT | ENI_SETMULT |
| LINUX_ATM_HE_H | ioctl（dir=W） | type='a' nr=ATMIOC_SARPRV size=struct atmif_sioc | include/uapi/linux/atm_he.h | AI 可经 ioctl 控制该设备 | 5:LINUX_ATM_HE_H | LINUX_ATM_HE_H |
| HE_GET_REG | ioctl（dir=W） | type='a' nr=ATMIOC_SARPRV size=struct atmif_sioc | include/uapi/linux/atm_he.h | AI 可经 ioctl 控制该设备 | 9:HE_GET_REG | HE_GET_REG |
| IDT77105_GETSTAT | ioctl（dir=W） | type='a' nr=ATMIOC_PHYPRV+2 size=struct atmif_sioc | include/uapi/linux/atm_idt77105.h | AI 可经 ioctl 控制该设备 | 26:IDT77105_GETSTAT | IDT77105_GETSTAT |
| IDT77105_GETSTATZ | ioctl（dir=W） | type='a' nr=ATMIOC_PHYPRV+3 size=struct atmif_sioc | include/uapi/linux/atm_idt77105.h | AI 可经 ioctl 控制该设备 | 27:IDT77105_GETSTATZ | IDT77105_GETSTATZ |
| LINUX_ATM_NICSTAR_H | ioctl（dir=W） | type='a' nr=ATMIOC_SARPRV+2 size=struct atmif_sioc | include/uapi/linux/atm_nicstar.h | AI 可经 ioctl 控制该设备 | 16:LINUX_ATM_NICSTAR_H | LINUX_ATM_NICSTAR_H |
| NS_GETPSTAT | ioctl（dir=W） | type='a' nr=ATMIOC_SARPRV+2 size=struct atmif_sioc | include/uapi/linux/atm_nicstar.h | AI 可经 ioctl 控制该设备 | 25:NS_GETPSTAT | NS_GETPSTAT |
| NS_SETBUFLEV | ioctl（dir=W） | type='a' nr=ATMIOC_SARPRV+2 size=struct atmif_sioc | include/uapi/linux/atm_nicstar.h | AI 可经 ioctl 控制该设备 | 27:NS_SETBUFLEV | NS_SETBUFLEV |
| NS_ADJBUFLEV | ioctl（dir=-） | type='a' nr=ATMIOC_SARPRV+3 size=0 | include/uapi/linux/atm_nicstar.h | AI 可经 ioctl 控制该设备 | 29:NS_ADJBUFLEV | NS_ADJBUFLEV |
| SIOCSIFATMTCP | ioctl（dir=-） | type='a' nr=ATMIOC_ITF size=0 | include/uapi/linux/atm_tcp.h | AI 可经 ioctl 控制该设备 | 54:SIOCSIFATMTCP | SIOCSIFATMTCP |
| ATMTCP_CREATE | ioctl（dir=-） | type='a' nr=ATMIOC_ITF+14 size=0 | include/uapi/linux/atm_tcp.h | AI 可经 ioctl 控制该设备 | 55:ATMTCP_CREATE | ATMTCP_CREATE |
| ATMTCP_REMOVE | ioctl（dir=-） | type='a' nr=ATMIOC_ITF+15 size=0 | include/uapi/linux/atm_tcp.h | AI 可经 ioctl 控制该设备 | 57:ATMTCP_REMOVE | ATMTCP_REMOVE |
| LINUX_ATM_ZATM_H | ioctl（dir=W） | type='a' nr=ATMIOC_SARPRV+1 size=struct atmif_sioc | include/uapi/linux/atm_zatm.h | AI 可经 ioctl 控制该设备 | 9:LINUX_ATM_ZATM_H | LINUX_ATM_ZATM_H |
| ZATM_GETPOOL | ioctl（dir=W） | type='a' nr=ATMIOC_SARPRV+1 size=struct atmif_sioc | include/uapi/linux/atm_zatm.h | AI 可经 ioctl 控制该设备 | 19:ZATM_GETPOOL | ZATM_GETPOOL |
| ZATM_GETPOOLZ | ioctl（dir=W） | type='a' nr=ATMIOC_SARPRV+2 size=struct atmif_sioc | include/uapi/linux/atm_zatm.h | AI 可经 ioctl 控制该设备 | 21:ZATM_GETPOOLZ | ZATM_GETPOOLZ |
| ZATM_SETPOOL | ioctl（dir=W） | type='a' nr=ATMIOC_SARPRV+3 size=struct atmif_sioc | include/uapi/linux/atm_zatm.h | AI 可经 ioctl 控制该设备 | 23:ZATM_SETPOOL | ZATM_SETPOOL |
| AUTOFS_IOCTL | ioctl（dir=-） | type=AUTOFS_IOCTL nr=AUTOFS_IOC_READY_CMD size=0 | include/uapi/linux/auto_fs.h | AI 可经 ioctl 控制该设备 | 64:AUTOFS_IOCTL | AUTOFS_IOCTL |
| AUTOFS_IOC_READY | ioctl（dir=-） | type=AUTOFS_IOCTL nr=AUTOFS_IOC_READY_CMD size=0 | include/uapi/linux/auto_fs.h | AI 可经 ioctl 控制该设备 | 75:AUTOFS_IOC_READY | AUTOFS_IOC_READY |
| AUTOFS_IOC_FAIL | ioctl（dir=-） | type=AUTOFS_IOCTL nr=AUTOFS_IOC_FAIL_CMD size=0 | include/uapi/linux/auto_fs.h | AI 可经 ioctl 控制该设备 | 76:AUTOFS_IOC_FAIL | AUTOFS_IOC_FAIL |
| AUTOFS_IOC_CATATONIC | ioctl（dir=-） | type=AUTOFS_IOCTL nr=AUTOFS_IOC_CATATONIC_CMD size=0 | include/uapi/linux/auto_fs.h | AI 可经 ioctl 控制该设备 | 77:AUTOFS_IOC_CATATONIC | AUTOFS_IOC_CATATONIC |
| AUTOFS_IOC_PROTOVER | ioctl（dir=R） | type=AUTOFS_IOCTL nr=\ 				     AUTOFS_IOC_PROTOVER_CMD size=int | include/uapi/linux/auto_fs.h | AI 可经 ioctl 控制该设备 | 78:AUTOFS_IOC_PROTOVER | AUTOFS_IOC_PROTOVER |
| AUTOFS_IOC_SETTIMEOUT32 | ioctl（dir=R） | type=AUTOFS_IOCTL nr=\ 				     AUTOFS_IOC_EXPIRE_CMD size=\ 				     struct autofs_packet_expire | include/uapi/linux/auto_fs.h | AI 可经 ioctl 控制该设备 | 80:AUTOFS_IOC_SETTIMEOUT32 | AUTOFS_IOC_SETTIMEOUT32 |
| AUTOFS_IOC_SETTIMEOUT | ioctl（dir=R） | type=AUTOFS_IOCTL nr=\ 				     AUTOFS_IOC_EXPIRE_CMD size=\ 				     struct autofs_packet_expire | include/uapi/linux/auto_fs.h | AI 可经 ioctl 控制该设备 | 83:AUTOFS_IOC_SETTIMEOUT | AUTOFS_IOC_SETTIMEOUT |
| AUTOFS_IOC_EXPIRE | ioctl（dir=R） | type=AUTOFS_IOCTL nr=\ 				     AUTOFS_IOC_EXPIRE_CMD size=\ 				     struct autofs_packet_expire | include/uapi/linux/auto_fs.h | AI 可经 ioctl 控制该设备 | 86:AUTOFS_IOC_EXPIRE | AUTOFS_IOC_EXPIRE |
| AUTOFS_IOC_EXPIRE_MULTI | ioctl（dir=W） | type=AUTOFS_IOCTL nr=\ 					     AUTOFS_IOC_EXPIRE_MULTI_CMD size=int | include/uapi/linux/auto_fs.h | AI 可经 ioctl 控制该设备 | 224:AUTOFS_IOC_EXPIRE_MULTI | AUTOFS_IOC_EXPIRE_MULTI |
| AUTOFS_IOC_PROTOSUBVER | ioctl（dir=R） | type=AUTOFS_IOCTL nr=\ 					     AUTOFS_IOC_PROTOSUBVER_CMD size=int | include/uapi/linux/auto_fs.h | AI 可经 ioctl 控制该设备 | 226:AUTOFS_IOC_PROTOSUBVER | AUTOFS_IOC_PROTOSUBVER |
| AUTOFS_IOC_ASKUMOUNT | ioctl（dir=R） | type=AUTOFS_IOCTL nr=\ 					     AUTOFS_IOC_ASKUMOUNT_CMD size=int | include/uapi/linux/auto_fs.h | AI 可经 ioctl 控制该设备 | 228:AUTOFS_IOC_ASKUMOUNT | AUTOFS_IOC_ASKUMOUNT |
| _UAPI_LINUX_BLKDEV_H | ioctl（dir=-） | type=0x12 nr=0 size=0 | include/uapi/linux/blkdev.h | AI 可经 ioctl 控制该设备 | 3:_UAPI_LINUX_BLKDEV_H | _UAPI_LINUX_BLKDEV_H |
| BLOCK_URING_CMD_DISCARD | ioctl（dir=-） | type=0x12 nr=0 size=0 | include/uapi/linux/blkdev.h | AI 可经 ioctl 控制该设备 | 12:BLOCK_URING_CMD_DISCARD | BLOCK_URING_CMD_DISCARD |
| _UAPI__LINUX_BLKPG_H | ioctl（dir=-） | type=0x12 nr=105 size=0 | include/uapi/linux/blkpg.h | AI 可经 ioctl 控制该设备 | 3:_UAPI__LINUX_BLKPG_H | _UAPI__LINUX_BLKPG_H |
| BLKPG | ioctl（dir=-） | type=0x12 nr=105 size=0 | include/uapi/linux/blkpg.h | AI 可经 ioctl 控制该设备 | 8:BLKPG | BLKPG |
| BLKREPORTZONE | ioctl（dir=W） | type=0x12 nr=131 size=struct blk_zone_range | include/uapi/linux/blkzoned.h | AI 可经 ioctl 控制该设备 | 165:BLKREPORTZONE | BLKREPORTZONE |
| BLKRESETZONE | ioctl（dir=W） | type=0x12 nr=131 size=struct blk_zone_range | include/uapi/linux/blkzoned.h | AI 可经 ioctl 控制该设备 | 166:BLKRESETZONE | BLKRESETZONE |
| BLKGETZONESZ | ioctl（dir=R） | type=0x12 nr=132 size=__u32 | include/uapi/linux/blkzoned.h | AI 可经 ioctl 控制该设备 | 167:BLKGETZONESZ | BLKGETZONESZ |
| BLKGETNRZONES | ioctl（dir=R） | type=0x12 nr=133 size=__u32 | include/uapi/linux/blkzoned.h | AI 可经 ioctl 控制该设备 | 168:BLKGETNRZONES | BLKGETNRZONES |
| BLKOPENZONE | ioctl（dir=W） | type=0x12 nr=134 size=struct blk_zone_range | include/uapi/linux/blkzoned.h | AI 可经 ioctl 控制该设备 | 169:BLKOPENZONE | BLKOPENZONE |
| BLKCLOSEZONE | ioctl（dir=W） | type=0x12 nr=135 size=struct blk_zone_range | include/uapi/linux/blkzoned.h | AI 可经 ioctl 控制该设备 | 170:BLKCLOSEZONE | BLKCLOSEZONE |
| BLKFINISHZONE | ioctl（dir=W） | type=0x12 nr=136 size=struct blk_zone_range | include/uapi/linux/blkzoned.h | AI 可经 ioctl 控制该设备 | 171:BLKFINISHZONE | BLKFINISHZONE |
| _UAPI_LINUX_BT_BMC_H | ioctl（dir=-） | type=__BT_BMC_IOCTL_MAGIC nr=0x00 size=0 | include/uapi/linux/bt-bmc.h | AI 可经 ioctl 控制该设备 | 12:_UAPI_LINUX_BT_BMC_H | _UAPI_LINUX_BT_BMC_H |
| __BT_BMC_IOCTL_MAGIC | ioctl（dir=-） | type=__BT_BMC_IOCTL_MAGIC nr=0x00 size=0 | include/uapi/linux/bt-bmc.h | AI 可经 ioctl 控制该设备 | 16:__BT_BMC_IOCTL_MAGIC | __BT_BMC_IOCTL_MAGIC |
| BT_BMC_IOCTL_SMS_ATN | ioctl（dir=-） | type=__BT_BMC_IOCTL_MAGIC nr=0x00 size=0 | include/uapi/linux/bt-bmc.h | AI 可经 ioctl 控制该设备 | 17:BT_BMC_IOCTL_SMS_ATN | BT_BMC_IOCTL_SMS_ATN |
| BTRFS_IOC_SNAP_CREATE | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=1 size=\ 				   struct btrfs_ioctl_vol_args | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1102:BTRFS_IOC_SNAP_CREATE | BTRFS_IOC_SNAP_CREATE |
| BTRFS_IOC_DEFRAG | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=2 size=\ 				   struct btrfs_ioctl_vol_args | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1104:BTRFS_IOC_DEFRAG | BTRFS_IOC_DEFRAG |
| BTRFS_IOC_RESIZE | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=3 size=\ 				   struct btrfs_ioctl_vol_args | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1106:BTRFS_IOC_RESIZE | BTRFS_IOC_RESIZE |
| BTRFS_IOC_SCAN_DEV | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=4 size=\ 				   struct btrfs_ioctl_vol_args | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1108:BTRFS_IOC_SCAN_DEV | BTRFS_IOC_SCAN_DEV |
| BTRFS_IOC_FORGET_DEV | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=5 size=\ 				   struct btrfs_ioctl_vol_args | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1110:BTRFS_IOC_FORGET_DEV | BTRFS_IOC_FORGET_DEV |
| BTRFS_IOC_TRANS_START | ioctl（dir=-） | type=BTRFS_IOCTL_MAGIC nr=6 size=0 | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1116:BTRFS_IOC_TRANS_START | BTRFS_IOC_TRANS_START |
| BTRFS_IOC_TRANS_END | ioctl（dir=-） | type=BTRFS_IOCTL_MAGIC nr=7 size=0 | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1117:BTRFS_IOC_TRANS_END | BTRFS_IOC_TRANS_END |
| BTRFS_IOC_SYNC | ioctl（dir=-） | type=BTRFS_IOCTL_MAGIC nr=8 size=0 | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1118:BTRFS_IOC_SYNC | BTRFS_IOC_SYNC |
| BTRFS_IOC_CLONE | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=9 size=int | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1120:BTRFS_IOC_CLONE | BTRFS_IOC_CLONE |
| BTRFS_IOC_ADD_DEV | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=10 size=\ 				   struct btrfs_ioctl_vol_args | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1121:BTRFS_IOC_ADD_DEV | BTRFS_IOC_ADD_DEV |
| BTRFS_IOC_RM_DEV | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=11 size=\ 				   struct btrfs_ioctl_vol_args | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1123:BTRFS_IOC_RM_DEV | BTRFS_IOC_RM_DEV |
| BTRFS_IOC_BALANCE | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=12 size=\ 				   struct btrfs_ioctl_vol_args | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1125:BTRFS_IOC_BALANCE | BTRFS_IOC_BALANCE |
| BTRFS_IOC_CLONE_RANGE | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=13 size=\ 				  struct btrfs_ioctl_clone_range_args | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1128:BTRFS_IOC_CLONE_RANGE | BTRFS_IOC_CLONE_RANGE |
| BTRFS_IOC_SUBVOL_CREATE | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=14 size=\ 				   struct btrfs_ioctl_vol_args | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1131:BTRFS_IOC_SUBVOL_CREATE | BTRFS_IOC_SUBVOL_CREATE |
| BTRFS_IOC_SNAP_DESTROY | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=15 size=\ 				struct btrfs_ioctl_vol_args | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1133:BTRFS_IOC_SNAP_DESTROY | BTRFS_IOC_SNAP_DESTROY |
| BTRFS_IOC_DEFRAG_RANGE | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=16 size=\ 				struct btrfs_ioctl_defrag_range_args | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1135:BTRFS_IOC_DEFRAG_RANGE | BTRFS_IOC_DEFRAG_RANGE |
| BTRFS_IOC_TREE_SEARCH | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=19 size=__u64 | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1137:BTRFS_IOC_TREE_SEARCH | BTRFS_IOC_TREE_SEARCH |
| BTRFS_IOC_TREE_SEARCH_V2 | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=19 size=__u64 | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1139:BTRFS_IOC_TREE_SEARCH_V2 | BTRFS_IOC_TREE_SEARCH_V2 |
| BTRFS_IOC_INO_LOOKUP | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=19 size=__u64 | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1141:BTRFS_IOC_INO_LOOKUP | BTRFS_IOC_INO_LOOKUP |
| BTRFS_IOC_DEFAULT_SUBVOL | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=19 size=__u64 | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1143:BTRFS_IOC_DEFAULT_SUBVOL | BTRFS_IOC_DEFAULT_SUBVOL |
| BTRFS_IOC_SPACE_INFO | ioctl（dir=R） | type=BTRFS_IOCTL_MAGIC nr=24 size=__u64 | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1144:BTRFS_IOC_SPACE_INFO | BTRFS_IOC_SPACE_INFO |
| BTRFS_IOC_START_SYNC | ioctl（dir=R） | type=BTRFS_IOCTL_MAGIC nr=24 size=__u64 | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1146:BTRFS_IOC_START_SYNC | BTRFS_IOC_START_SYNC |
| BTRFS_IOC_WAIT_SYNC | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=22 size=__u64 | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1147:BTRFS_IOC_WAIT_SYNC | BTRFS_IOC_WAIT_SYNC |
| BTRFS_IOC_SNAP_CREATE_V2 | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=23 size=\ 				   struct btrfs_ioctl_vol_args_v2 | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1148:BTRFS_IOC_SNAP_CREATE_V2 | BTRFS_IOC_SNAP_CREATE_V2 |
| BTRFS_IOC_SUBVOL_CREATE_V2 | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=24 size=\ 				   struct btrfs_ioctl_vol_args_v2 | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1150:BTRFS_IOC_SUBVOL_CREATE_V2 | BTRFS_IOC_SUBVOL_CREATE_V2 |
| BTRFS_IOC_SUBVOL_GETFLAGS | ioctl（dir=R） | type=BTRFS_IOCTL_MAGIC nr=25 size=__u64 | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1152:BTRFS_IOC_SUBVOL_GETFLAGS | BTRFS_IOC_SUBVOL_GETFLAGS |
| BTRFS_IOC_SUBVOL_SETFLAGS | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=26 size=__u64 | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1153:BTRFS_IOC_SUBVOL_SETFLAGS | BTRFS_IOC_SUBVOL_SETFLAGS |
| BTRFS_IOC_SCRUB | ioctl（dir=-） | type=BTRFS_IOCTL_MAGIC nr=28 size=0 | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1154:BTRFS_IOC_SCRUB | BTRFS_IOC_SCRUB |
| BTRFS_IOC_SCRUB_CANCEL | ioctl（dir=-） | type=BTRFS_IOCTL_MAGIC nr=28 size=0 | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1156:BTRFS_IOC_SCRUB_CANCEL | BTRFS_IOC_SCRUB_CANCEL |
| BTRFS_IOC_SCRUB_PROGRESS | ioctl（dir=R） | type=BTRFS_IOCTL_MAGIC nr=31 size=\ 			       struct btrfs_ioctl_fs_info_args | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1157:BTRFS_IOC_SCRUB_PROGRESS | BTRFS_IOC_SCRUB_PROGRESS |
| BTRFS_IOC_DEV_INFO | ioctl（dir=R） | type=BTRFS_IOCTL_MAGIC nr=31 size=\ 			       struct btrfs_ioctl_fs_info_args | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1159:BTRFS_IOC_DEV_INFO | BTRFS_IOC_DEV_INFO |
| BTRFS_IOC_FS_INFO | ioctl（dir=R） | type=BTRFS_IOCTL_MAGIC nr=31 size=\ 			       struct btrfs_ioctl_fs_info_args | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1161:BTRFS_IOC_FS_INFO | BTRFS_IOC_FS_INFO |
| BTRFS_IOC_BALANCE_V2 | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=33 size=int | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1163:BTRFS_IOC_BALANCE_V2 | BTRFS_IOC_BALANCE_V2 |
| BTRFS_IOC_BALANCE_CTL | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=33 size=int | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1165:BTRFS_IOC_BALANCE_CTL | BTRFS_IOC_BALANCE_CTL |
| BTRFS_IOC_BALANCE_PROGRESS | ioctl（dir=R） | type=BTRFS_IOCTL_MAGIC nr=34 size=\ 					struct btrfs_ioctl_balance_args | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1166:BTRFS_IOC_BALANCE_PROGRESS | BTRFS_IOC_BALANCE_PROGRESS |
| BTRFS_IOC_INO_PATHS | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=38 size=struct btrfs_ioctl_send_args | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1168:BTRFS_IOC_INO_PATHS | BTRFS_IOC_INO_PATHS |
| BTRFS_IOC_LOGICAL_INO | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=38 size=struct btrfs_ioctl_send_args | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1170:BTRFS_IOC_LOGICAL_INO | BTRFS_IOC_LOGICAL_INO |
| BTRFS_IOC_SET_RECEIVED_SUBVOL | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=38 size=struct btrfs_ioctl_send_args | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1172:BTRFS_IOC_SET_RECEIVED_SUBVOL | BTRFS_IOC_SET_RECEIVED_SUBVOL |
| BTRFS_IOC_SEND | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=38 size=struct btrfs_ioctl_send_args | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1174:BTRFS_IOC_SEND | BTRFS_IOC_SEND |
| BTRFS_IOC_DEVICES_READY | ioctl（dir=R） | type=BTRFS_IOCTL_MAGIC nr=39 size=\ 				     struct btrfs_ioctl_vol_args | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1175:BTRFS_IOC_DEVICES_READY | BTRFS_IOC_DEVICES_READY |
| BTRFS_IOC_QUOTA_CTL | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=41 size=\ 			       struct btrfs_ioctl_qgroup_assign_args | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1177:BTRFS_IOC_QUOTA_CTL | BTRFS_IOC_QUOTA_CTL |
| BTRFS_IOC_QGROUP_ASSIGN | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=41 size=\ 			       struct btrfs_ioctl_qgroup_assign_args | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1179:BTRFS_IOC_QGROUP_ASSIGN | BTRFS_IOC_QGROUP_ASSIGN |
| BTRFS_IOC_QGROUP_CREATE | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=42 size=\ 			       struct btrfs_ioctl_qgroup_create_args | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1181:BTRFS_IOC_QGROUP_CREATE | BTRFS_IOC_QGROUP_CREATE |
| BTRFS_IOC_QGROUP_LIMIT | ioctl（dir=R） | type=BTRFS_IOCTL_MAGIC nr=43 size=\ 			       struct btrfs_ioctl_qgroup_limit_args | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1183:BTRFS_IOC_QGROUP_LIMIT | BTRFS_IOC_QGROUP_LIMIT |
| BTRFS_IOC_QUOTA_RESCAN | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=44 size=\ 			       struct btrfs_ioctl_quota_rescan_args | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1185:BTRFS_IOC_QUOTA_RESCAN | BTRFS_IOC_QUOTA_RESCAN |
| BTRFS_IOC_QUOTA_RESCAN_STATUS | ioctl（dir=R） | type=BTRFS_IOCTL_MAGIC nr=45 size=\ 			       struct btrfs_ioctl_quota_rescan_args | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1187:BTRFS_IOC_QUOTA_RESCAN_STATUS | BTRFS_IOC_QUOTA_RESCAN_STATUS |
| BTRFS_IOC_QUOTA_RESCAN_WAIT | ioctl（dir=-） | type=BTRFS_IOCTL_MAGIC nr=46 size=0 | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1189:BTRFS_IOC_QUOTA_RESCAN_WAIT | BTRFS_IOC_QUOTA_RESCAN_WAIT |
| BTRFS_IOC_GET_DEV_STATS | ioctl（dir=R） | type=BTRFS_IOCTL_MAGIC nr=57 size=\ 				   struct btrfs_ioctl_feature_flags | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1192:BTRFS_IOC_GET_DEV_STATS | BTRFS_IOC_GET_DEV_STATS |
| BTRFS_IOC_DEV_REPLACE | ioctl（dir=R） | type=BTRFS_IOCTL_MAGIC nr=57 size=\ 				   struct btrfs_ioctl_feature_flags | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1194:BTRFS_IOC_DEV_REPLACE | BTRFS_IOC_DEV_REPLACE |
| BTRFS_IOC_FILE_EXTENT_SAME | ioctl（dir=R） | type=BTRFS_IOCTL_MAGIC nr=57 size=\ 				   struct btrfs_ioctl_feature_flags | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1196:BTRFS_IOC_FILE_EXTENT_SAME | BTRFS_IOC_FILE_EXTENT_SAME |
| BTRFS_IOC_GET_FEATURES | ioctl（dir=R） | type=BTRFS_IOCTL_MAGIC nr=57 size=\ 				   struct btrfs_ioctl_feature_flags | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1198:BTRFS_IOC_GET_FEATURES | BTRFS_IOC_GET_FEATURES |
| BTRFS_IOC_SET_FEATURES | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=57 size=\ 				   struct btrfs_ioctl_feature_flags[2] | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1200:BTRFS_IOC_SET_FEATURES | BTRFS_IOC_SET_FEATURES |
| BTRFS_IOC_GET_SUPPORTED_FEATURES | ioctl（dir=R） | type=BTRFS_IOCTL_MAGIC nr=57 size=\ 				   struct btrfs_ioctl_feature_flags[3] | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1202:BTRFS_IOC_GET_SUPPORTED_FEATURES | BTRFS_IOC_GET_SUPPORTED_FEATURES |
| BTRFS_IOC_RM_DEV_V2 | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=58 size=\ 				   struct btrfs_ioctl_vol_args_v2 | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1204:BTRFS_IOC_RM_DEV_V2 | BTRFS_IOC_RM_DEV_V2 |
| BTRFS_IOC_LOGICAL_INO_V2 | ioctl（dir=R） | type=BTRFS_IOCTL_MAGIC nr=60 size=\ 				struct btrfs_ioctl_get_subvol_info_args | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1206:BTRFS_IOC_LOGICAL_INO_V2 | BTRFS_IOC_LOGICAL_INO_V2 |
| BTRFS_IOC_GET_SUBVOL_INFO | ioctl（dir=R） | type=BTRFS_IOCTL_MAGIC nr=60 size=\ 				struct btrfs_ioctl_get_subvol_info_args | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1208:BTRFS_IOC_GET_SUBVOL_INFO | BTRFS_IOC_GET_SUBVOL_INFO |
| BTRFS_IOC_GET_SUBVOL_ROOTREF | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=63 size=\ 				struct btrfs_ioctl_vol_args_v2 | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1210:BTRFS_IOC_GET_SUBVOL_ROOTREF | BTRFS_IOC_GET_SUBVOL_ROOTREF |
| BTRFS_IOC_INO_LOOKUP_USER | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=63 size=\ 				struct btrfs_ioctl_vol_args_v2 | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1212:BTRFS_IOC_INO_LOOKUP_USER | BTRFS_IOC_INO_LOOKUP_USER |
| BTRFS_IOC_SNAP_DESTROY_V2 | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=63 size=\ 				struct btrfs_ioctl_vol_args_v2 | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1214:BTRFS_IOC_SNAP_DESTROY_V2 | BTRFS_IOC_SNAP_DESTROY_V2 |
| BTRFS_IOC_ENCODED_READ | ioctl（dir=R） | type=BTRFS_IOCTL_MAGIC nr=64 size=\ 				    struct btrfs_ioctl_encoded_io_args | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1216:BTRFS_IOC_ENCODED_READ | BTRFS_IOC_ENCODED_READ |
| BTRFS_IOC_ENCODED_WRITE | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=64 size=\ 				     struct btrfs_ioctl_encoded_io_args | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1218:BTRFS_IOC_ENCODED_WRITE | BTRFS_IOC_ENCODED_WRITE |
| BTRFS_IOC_SUBVOL_SYNC_WAIT | ioctl（dir=W） | type=BTRFS_IOCTL_MAGIC nr=65 size=\ 					struct btrfs_ioctl_subvol_wait | include/uapi/linux/btrfs.h | AI 可经 ioctl 控制该设备 | 1220:BTRFS_IOC_SUBVOL_SYNC_WAIT | BTRFS_IOC_SUBVOL_SYNC_WAIT |
| CACHEFILES_IOC_READ_COMPLETE | ioctl（dir=W） | type=0x98 nr=1 size=int | include/uapi/linux/cachefiles.h | AI 可经 ioctl 控制该设备 | 66:CACHEFILES_IOC_READ_COMPLETE | CACHEFILES_IOC_READ_COMPLETE |
| CAPI_REGISTER | ioctl（dir=W） | type='C' nr=0x01 size=struct capi_register_params | include/uapi/linux/capi.h | AI 可经 ioctl 控制该设备 | 32:CAPI_REGISTER | CAPI_REGISTER |
| CAPI_MANUFACTURER_CMD | ioctl（dir=R） | type='C' nr=0x21 size=__u16 | include/uapi/linux/capi.h | AI 可经 ioctl 控制该设备 | 88:CAPI_MANUFACTURER_CMD | CAPI_MANUFACTURER_CMD |
| CAPI_GET_ERRCODE | ioctl（dir=R） | type='C' nr=0x21 size=__u16 | include/uapi/linux/capi.h | AI 可经 ioctl 控制该设备 | 96:CAPI_GET_ERRCODE | CAPI_GET_ERRCODE |
| CAPI_INSTALLED | ioctl（dir=R） | type='C' nr=0x22 size=__u16 | include/uapi/linux/capi.h | AI 可经 ioctl 控制该设备 | 101:CAPI_INSTALLED | CAPI_INSTALLED |
| CAPIFLAG_HIGHJACKING | ioctl（dir=R） | type='C' nr=0x23 size=unsigned | include/uapi/linux/capi.h | AI 可经 ioctl 控制该设备 | 124:CAPIFLAG_HIGHJACKING | CAPIFLAG_HIGHJACKING |
| CAPI_GET_FLAGS | ioctl（dir=R） | type='C' nr=0x23 size=unsigned | include/uapi/linux/capi.h | AI 可经 ioctl 控制该设备 | 126:CAPI_GET_FLAGS | CAPI_GET_FLAGS |
| CAPI_SET_FLAGS | ioctl（dir=R） | type='C' nr=0x24 size=unsigned | include/uapi/linux/capi.h | AI 可经 ioctl 控制该设备 | 127:CAPI_SET_FLAGS | CAPI_SET_FLAGS |
| CAPI_CLR_FLAGS | ioctl（dir=R） | type='C' nr=0x25 size=unsigned | include/uapi/linux/capi.h | AI 可经 ioctl 控制该设备 | 128:CAPI_CLR_FLAGS | CAPI_CLR_FLAGS |
| CAPI_NCCI_OPENCOUNT | ioctl（dir=R） | type='C' nr=0x26 size=unsigned | include/uapi/linux/capi.h | AI 可经 ioctl 控制该设备 | 130:CAPI_NCCI_OPENCOUNT | CAPI_NCCI_OPENCOUNT |
| CAPI_NCCI_GETUNIT | ioctl（dir=R） | type='C' nr=0x27 size=unsigned | include/uapi/linux/capi.h | AI 可经 ioctl 控制该设备 | 132:CAPI_NCCI_GETUNIT | CAPI_NCCI_GETUNIT |
| CCISS_GETPCIINFO | ioctl（dir=R） | type=CCISS_IOC_MAGIC nr=1 size=cciss_pci_info_struct | include/uapi/linux/cciss_ioctl.h | AI 可经 ioctl 控制该设备 | 65:CCISS_GETPCIINFO | CCISS_GETPCIINFO |
| CCISS_GETINTINFO | ioctl（dir=R） | type=CCISS_IOC_MAGIC nr=2 size=cciss_coalint_struct | include/uapi/linux/cciss_ioctl.h | AI 可经 ioctl 控制该设备 | 67:CCISS_GETINTINFO | CCISS_GETINTINFO |
| CCISS_SETINTINFO | ioctl（dir=W） | type=CCISS_IOC_MAGIC nr=3 size=cciss_coalint_struct | include/uapi/linux/cciss_ioctl.h | AI 可经 ioctl 控制该设备 | 68:CCISS_SETINTINFO | CCISS_SETINTINFO |
| CCISS_GETNODENAME | ioctl（dir=R） | type=CCISS_IOC_MAGIC nr=4 size=NodeName_type | include/uapi/linux/cciss_ioctl.h | AI 可经 ioctl 控制该设备 | 70:CCISS_GETNODENAME | CCISS_GETNODENAME |
| CCISS_SETNODENAME | ioctl（dir=W） | type=CCISS_IOC_MAGIC nr=5 size=NodeName_type | include/uapi/linux/cciss_ioctl.h | AI 可经 ioctl 控制该设备 | 71:CCISS_SETNODENAME | CCISS_SETNODENAME |
| CCISS_GETHEARTBEAT | ioctl（dir=R） | type=CCISS_IOC_MAGIC nr=6 size=Heartbeat_type | include/uapi/linux/cciss_ioctl.h | AI 可经 ioctl 控制该设备 | 73:CCISS_GETHEARTBEAT | CCISS_GETHEARTBEAT |
| CCISS_GETBUSTYPES | ioctl（dir=R） | type=CCISS_IOC_MAGIC nr=7 size=BusTypes_type | include/uapi/linux/cciss_ioctl.h | AI 可经 ioctl 控制该设备 | 74:CCISS_GETBUSTYPES | CCISS_GETBUSTYPES |
| CCISS_GETFIRMVER | ioctl（dir=R） | type=CCISS_IOC_MAGIC nr=8 size=FirmwareVer_type | include/uapi/linux/cciss_ioctl.h | AI 可经 ioctl 控制该设备 | 75:CCISS_GETFIRMVER | CCISS_GETFIRMVER |
| CCISS_GETDRIVVER | ioctl（dir=R） | type=CCISS_IOC_MAGIC nr=9 size=DriverVer_type | include/uapi/linux/cciss_ioctl.h | AI 可经 ioctl 控制该设备 | 76:CCISS_GETDRIVVER | CCISS_GETDRIVVER |
| CCISS_REVALIDVOLS | ioctl（dir=-） | type=CCISS_IOC_MAGIC nr=10 size=0 | include/uapi/linux/cciss_ioctl.h | AI 可经 ioctl 控制该设备 | 77:CCISS_REVALIDVOLS | CCISS_REVALIDVOLS |
| CCISS_PASSTHRU | ioctl（dir=-） | type=CCISS_IOC_MAGIC nr=12 size=0 | include/uapi/linux/cciss_ioctl.h | AI 可经 ioctl 控制该设备 | 78:CCISS_PASSTHRU | CCISS_PASSTHRU |
| CCISS_DEREGDISK | ioctl（dir=-） | type=CCISS_IOC_MAGIC nr=12 size=0 | include/uapi/linux/cciss_ioctl.h | AI 可经 ioctl 控制该设备 | 79:CCISS_DEREGDISK | CCISS_DEREGDISK |
| CCISS_REGNEWDISK | ioctl（dir=W） | type=CCISS_IOC_MAGIC nr=13 size=int | include/uapi/linux/cciss_ioctl.h | AI 可经 ioctl 控制该设备 | 82:CCISS_REGNEWDISK | CCISS_REGNEWDISK |
| CCISS_REGNEWD | ioctl（dir=-） | type=CCISS_IOC_MAGIC nr=14 size=0 | include/uapi/linux/cciss_ioctl.h | AI 可经 ioctl 控制该设备 | 84:CCISS_REGNEWD | CCISS_REGNEWD |
| CCISS_RESCANDISK | ioctl（dir=-） | type=CCISS_IOC_MAGIC nr=16 size=0 | include/uapi/linux/cciss_ioctl.h | AI 可经 ioctl 控制该设备 | 85:CCISS_RESCANDISK | CCISS_RESCANDISK |
| CCISS_GETLUNINFO | ioctl（dir=R） | type=CCISS_IOC_MAGIC nr=17 size=LogvolInfo_struct | include/uapi/linux/cciss_ioctl.h | AI 可经 ioctl 控制该设备 | 86:CCISS_GETLUNINFO | CCISS_GETLUNINFO |
| CEC_ADAP_G_PHYS_ADDR | ioctl（dir=R） | type='a' nr=1 size=__u16 | include/uapi/linux/cec.h | AI 可经 ioctl 控制该设备 | 517:CEC_ADAP_G_PHYS_ADDR | CEC_ADAP_G_PHYS_ADDR |
| CEC_ADAP_S_PHYS_ADDR | ioctl（dir=W） | type='a' nr=2 size=__u16 | include/uapi/linux/cec.h | AI 可经 ioctl 控制该设备 | 518:CEC_ADAP_S_PHYS_ADDR | CEC_ADAP_S_PHYS_ADDR |
| CEC_ADAP_G_LOG_ADDRS | ioctl（dir=R） | type='a' nr=3 size=struct cec_log_addrs | include/uapi/linux/cec.h | AI 可经 ioctl 控制该设备 | 528:CEC_ADAP_G_LOG_ADDRS | CEC_ADAP_G_LOG_ADDRS |
| CEC_ADAP_S_LOG_ADDRS | ioctl（dir=R） | type='a' nr=8 size=__u32 | include/uapi/linux/cec.h | AI 可经 ioctl 控制该设备 | 529:CEC_ADAP_S_LOG_ADDRS | CEC_ADAP_S_LOG_ADDRS |
| CEC_TRANSMIT | ioctl（dir=R） | type='a' nr=8 size=__u32 | include/uapi/linux/cec.h | AI 可经 ioctl 控制该设备 | 532:CEC_TRANSMIT | CEC_TRANSMIT |
| CEC_RECEIVE | ioctl（dir=R） | type='a' nr=8 size=__u32 | include/uapi/linux/cec.h | AI 可经 ioctl 控制该设备 | 533:CEC_RECEIVE | CEC_RECEIVE |
| CEC_DQEVENT | ioctl（dir=R） | type='a' nr=8 size=__u32 | include/uapi/linux/cec.h | AI 可经 ioctl 控制该设备 | 536:CEC_DQEVENT | CEC_DQEVENT |
| CEC_G_MODE | ioctl（dir=R） | type='a' nr=8 size=__u32 | include/uapi/linux/cec.h | AI 可经 ioctl 控制该设备 | 541:CEC_G_MODE | CEC_G_MODE |
| CEC_S_MODE | ioctl（dir=W） | type='a' nr=9 size=__u32 | include/uapi/linux/cec.h | AI 可经 ioctl 控制该设备 | 542:CEC_S_MODE | CEC_S_MODE |
| CEC_ADAP_G_CONNECTOR_INFO | ioctl（dir=R） | type='a' nr=10 size=struct cec_connector_info | include/uapi/linux/cec.h | AI 可经 ioctl 控制该设备 | 545:CEC_ADAP_G_CONNECTOR_INFO | CEC_ADAP_G_CONNECTOR_INFO |
| CSV_PVOLTAG | ioctl（dir=W） | type='c' nr=1 size=struct changer_move | include/uapi/linux/chio.h | AI 可经 ioctl 控制该设备 | 149:CSV_PVOLTAG | CSV_PVOLTAG |
| CSV_AVOLTAG | ioctl（dir=W） | type='c' nr=1 size=struct changer_move | include/uapi/linux/chio.h | AI 可经 ioctl 控制该设备 | 150:CSV_AVOLTAG | CSV_AVOLTAG |
| CSV_CLEARTAG | ioctl（dir=W） | type='c' nr=1 size=struct changer_move | include/uapi/linux/chio.h | AI 可经 ioctl 控制该设备 | 151:CSV_CLEARTAG | CSV_CLEARTAG |
| CHIOMOVE | ioctl（dir=W） | type='c' nr=1 size=struct changer_move | include/uapi/linux/chio.h | AI 可经 ioctl 控制该设备 | 154:CHIOMOVE | CHIOMOVE |
| CHIOEXCHANGE | ioctl（dir=W） | type='c' nr=2 size=struct changer_exchange | include/uapi/linux/chio.h | AI 可经 ioctl 控制该设备 | 155:CHIOEXCHANGE | CHIOEXCHANGE |
| CHIOPOSITION | ioctl（dir=W） | type='c' nr=3 size=struct changer_position | include/uapi/linux/chio.h | AI 可经 ioctl 控制该设备 | 156:CHIOPOSITION | CHIOPOSITION |
| CHIOGPICKER | ioctl（dir=R） | type='c' nr=4 size=int | include/uapi/linux/chio.h | AI 可经 ioctl 控制该设备 | 157:CHIOGPICKER | CHIOGPICKER |
| CHIOSPICKER | ioctl（dir=W） | type='c' nr=5 size=int | include/uapi/linux/chio.h | AI 可经 ioctl 控制该设备 | 158:CHIOSPICKER | CHIOSPICKER |
| CHIOGPARAMS | ioctl（dir=R） | type='c' nr=6 size=struct changer_params | include/uapi/linux/chio.h | AI 可经 ioctl 控制该设备 | 159:CHIOGPARAMS | CHIOGPARAMS |
| CHIOGSTATUS | ioctl（dir=W） | type='c' nr=8 size=struct changer_element_status | include/uapi/linux/chio.h | AI 可经 ioctl 控制该设备 | 160:CHIOGSTATUS | CHIOGSTATUS |
| CHIOGELEM | ioctl（dir=W） | type='c' nr=16 size=struct changer_get_element | include/uapi/linux/chio.h | AI 可经 ioctl 控制该设备 | 161:CHIOGELEM | CHIOGELEM |
| CHIOINITELEM | ioctl（dir=-） | type='c' nr=17 size=0 | include/uapi/linux/chio.h | AI 可经 ioctl 控制该设备 | 162:CHIOINITELEM | CHIOINITELEM |
| CHIOSVOLTAG | ioctl（dir=W） | type='c' nr=18 size=struct changer_set_voltag | include/uapi/linux/chio.h | AI 可经 ioctl 控制该设备 | 163:CHIOSVOLTAG | CHIOSVOLTAG |
| CHIOGVPARAMS | ioctl（dir=R） | type='c' nr=19 size=struct changer_vendor_params | include/uapi/linux/chio.h | AI 可经 ioctl 控制该设备 | 164:CHIOGVPARAMS | CHIOGVPARAMS |
| CIO | ioctl（dir=W） | type=CIO nr=0 size=struct comedi_devconfig | include/uapi/linux/comedi.h | AI 可经 ioctl 控制该设备 | 456:CIO | CIO |
| COMEDI_DEVCONFIG | ioctl（dir=W） | type=CIO nr=0 size=struct comedi_devconfig | include/uapi/linux/comedi.h | AI 可经 ioctl 控制该设备 | 457:COMEDI_DEVCONFIG | COMEDI_DEVCONFIG |
| COMEDI_DEVINFO | ioctl（dir=R） | type=CIO nr=1 size=struct comedi_devinfo | include/uapi/linux/comedi.h | AI 可经 ioctl 控制该设备 | 458:COMEDI_DEVINFO | COMEDI_DEVINFO |
| COMEDI_SUBDINFO | ioctl（dir=R） | type=CIO nr=2 size=struct comedi_subdinfo | include/uapi/linux/comedi.h | AI 可经 ioctl 控制该设备 | 459:COMEDI_SUBDINFO | COMEDI_SUBDINFO |
| COMEDI_CHANINFO | ioctl（dir=R） | type=CIO nr=3 size=struct comedi_chaninfo | include/uapi/linux/comedi.h | AI 可经 ioctl 控制该设备 | 460:COMEDI_CHANINFO | COMEDI_CHANINFO |
| COMEDI_LOCK | ioctl（dir=-） | type=CIO nr=5 size=0 | include/uapi/linux/comedi.h | AI 可经 ioctl 控制该设备 | 462:COMEDI_LOCK | COMEDI_LOCK |
| COMEDI_UNLOCK | ioctl（dir=-） | type=CIO nr=6 size=0 | include/uapi/linux/comedi.h | AI 可经 ioctl 控制该设备 | 463:COMEDI_UNLOCK | COMEDI_UNLOCK |
| COMEDI_CANCEL | ioctl（dir=-） | type=CIO nr=7 size=0 | include/uapi/linux/comedi.h | AI 可经 ioctl 控制该设备 | 464:COMEDI_CANCEL | COMEDI_CANCEL |
| COMEDI_RANGEINFO | ioctl（dir=R） | type=CIO nr=8 size=struct comedi_rangeinfo | include/uapi/linux/comedi.h | AI 可经 ioctl 控制该设备 | 465:COMEDI_RANGEINFO | COMEDI_RANGEINFO |
| COMEDI_CMD | ioctl（dir=R） | type=CIO nr=9 size=struct comedi_cmd | include/uapi/linux/comedi.h | AI 可经 ioctl 控制该设备 | 466:COMEDI_CMD | COMEDI_CMD |
| COMEDI_CMDTEST | ioctl（dir=R） | type=CIO nr=10 size=struct comedi_cmd | include/uapi/linux/comedi.h | AI 可经 ioctl 控制该设备 | 467:COMEDI_CMDTEST | COMEDI_CMDTEST |
| COMEDI_INSNLIST | ioctl（dir=R） | type=CIO nr=11 size=struct comedi_insnlist | include/uapi/linux/comedi.h | AI 可经 ioctl 控制该设备 | 468:COMEDI_INSNLIST | COMEDI_INSNLIST |
| COMEDI_INSN | ioctl（dir=R） | type=CIO nr=12 size=struct comedi_insn | include/uapi/linux/comedi.h | AI 可经 ioctl 控制该设备 | 469:COMEDI_INSN | COMEDI_INSN |
| COMEDI_BUFCONFIG | ioctl（dir=R） | type=CIO nr=13 size=struct comedi_bufconfig | include/uapi/linux/comedi.h | AI 可经 ioctl 控制该设备 | 470:COMEDI_BUFCONFIG | COMEDI_BUFCONFIG |
| COMEDI_BUFINFO | ioctl（dir=-） | type=CIO nr=15 size=0 | include/uapi/linux/comedi.h | AI 可经 ioctl 控制该设备 | 471:COMEDI_BUFINFO | COMEDI_BUFINFO |
| COMEDI_POLL | ioctl（dir=-） | type=CIO nr=15 size=0 | include/uapi/linux/comedi.h | AI 可经 ioctl 控制该设备 | 472:COMEDI_POLL | COMEDI_POLL |
| COMEDI_SETRSUBD | ioctl（dir=-） | type=CIO nr=16 size=0 | include/uapi/linux/comedi.h | AI 可经 ioctl 控制该设备 | 473:COMEDI_SETRSUBD | COMEDI_SETRSUBD |
| COMEDI_SETWSUBD | ioctl（dir=-） | type=CIO nr=17 size=0 | include/uapi/linux/comedi.h | AI 可经 ioctl 控制该设备 | 474:COMEDI_SETWSUBD | COMEDI_SETWSUBD |
| COUNTER_ADD_WATCH_IOCTL | ioctl（dir=W） | type=0x3E nr=0x00 size=struct counter_watch | include/uapi/linux/counter.h | AI 可经 ioctl 控制该设备 | 91:COUNTER_ADD_WATCH_IOCTL | COUNTER_ADD_WATCH_IOCTL |
| COUNTER_ENABLE_EVENTS_IOCTL | ioctl（dir=-） | type=0x3E nr=0x01 size=0 | include/uapi/linux/counter.h | AI 可经 ioctl 控制该设备 | 100:COUNTER_ENABLE_EVENTS_IOCTL | COUNTER_ENABLE_EVENTS_IOCTL |
| COUNTER_DISABLE_EVENTS_IOCTL | ioctl（dir=-） | type=0x3E nr=0x02 size=0 | include/uapi/linux/counter.h | AI 可经 ioctl 控制该设备 | 104:COUNTER_DISABLE_EVENTS_IOCTL | COUNTER_DISABLE_EVENTS_IOCTL |
| _UAPI_CXL_MEM_H_ | ioctl（dir=R） | type=0xCE nr=1 size=struct cxl_mem_query_commands | include/uapi/linux/cxl_mem.h | AI 可经 ioctl 控制该设备 | 7:_UAPI_CXL_MEM_H_ | _UAPI_CXL_MEM_H_ |
| CXL_MEM_QUERY_COMMANDS | ioctl（dir=R） | type=0xCE nr=1 size=struct cxl_mem_query_commands | include/uapi/linux/cxl_mem.h | AI 可经 ioctl 控制该设备 | 20:CXL_MEM_QUERY_COMMANDS | CXL_MEM_QUERY_COMMANDS |
| DM_GET_TARGET_VERSION | ioctl（dir=-） | type=DM_IOCTL nr=DM_MPATH_PROBE_PATHS_CMD size=0 | include/uapi/linux/dm-ioctl.h | AI 可经 ioctl 控制该设备 | 285:DM_GET_TARGET_VERSION | DM_GET_TARGET_VERSION |
| DM_TARGET_MSG | ioctl（dir=-） | type=DM_IOCTL nr=DM_MPATH_PROBE_PATHS_CMD size=0 | include/uapi/linux/dm-ioctl.h | AI 可经 ioctl 控制该设备 | 287:DM_TARGET_MSG | DM_TARGET_MSG |
| DM_DEV_SET_GEOMETRY | ioctl（dir=-） | type=DM_IOCTL nr=DM_MPATH_PROBE_PATHS_CMD size=0 | include/uapi/linux/dm-ioctl.h | AI 可经 ioctl 控制该设备 | 288:DM_DEV_SET_GEOMETRY | DM_DEV_SET_GEOMETRY |
| DM_MPATH_PROBE_PATHS | ioctl（dir=-） | type=DM_IOCTL nr=DM_MPATH_PROBE_PATHS_CMD size=0 | include/uapi/linux/dm-ioctl.h | AI 可经 ioctl 控制该设备 | 291:DM_MPATH_PROBE_PATHS | DM_MPATH_PROBE_PATHS |
| DMA_BUF_BASE | ioctl（dir=W） | type=DMA_BUF_BASE nr=0 size=struct dma_buf_sync | include/uapi/linux/dma-buf.h | AI 可经 ioctl 控制该设备 | 171:DMA_BUF_BASE | DMA_BUF_BASE |
| DMA_BUF_IOCTL_SYNC | ioctl（dir=W） | type=DMA_BUF_BASE nr=0 size=struct dma_buf_sync | include/uapi/linux/dma-buf.h | AI 可经 ioctl 控制该设备 | 172:DMA_BUF_IOCTL_SYNC | DMA_BUF_IOCTL_SYNC |
| DMA_BUF_SET_NAME | ioctl（dir=W） | type=DMA_BUF_BASE nr=1 size=const char * | include/uapi/linux/dma-buf.h | AI 可经 ioctl 控制该设备 | 177:DMA_BUF_SET_NAME | DMA_BUF_SET_NAME |
| DMA_BUF_SET_NAME_A | ioctl（dir=W） | type=DMA_BUF_BASE nr=1 size=__u32 | include/uapi/linux/dma-buf.h | AI 可经 ioctl 控制该设备 | 178:DMA_BUF_SET_NAME_A | DMA_BUF_SET_NAME_A |
| DMA_BUF_SET_NAME_B | ioctl（dir=W） | type=DMA_BUF_BASE nr=1 size=__u64 | include/uapi/linux/dma-buf.h | AI 可经 ioctl 控制该设备 | 179:DMA_BUF_SET_NAME_B | DMA_BUF_SET_NAME_B |
| DMA_BUF_IOCTL_EXPORT_SYNC_FILE | ioctl（dir=W） | type=DMA_BUF_BASE nr=3 size=struct dma_buf_import_sync_file | include/uapi/linux/dma-buf.h | AI 可经 ioctl 控制该设备 | 180:DMA_BUF_IOCTL_EXPORT_SYNC_FILE | DMA_BUF_IOCTL_EXPORT_SYNC_FILE |
| DMA_BUF_IOCTL_IMPORT_SYNC_FILE | ioctl（dir=W） | type=DMA_BUF_BASE nr=3 size=struct dma_buf_import_sync_file | include/uapi/linux/dma-buf.h | AI 可经 ioctl 控制该设备 | 181:DMA_BUF_IOCTL_IMPORT_SYNC_FILE | DMA_BUF_IOCTL_IMPORT_SYNC_FILE |
| EPOLL_PACKED | ioctl（dir=W） | type=EPOLL_IOC_TYPE nr=0x01 size=struct epoll_params | include/uapi/linux/eventpoll.h | AI 可经 ioctl 控制该设备 | 78:EPOLL_PACKED | EPOLL_PACKED |
| EPOLL_PACKED | ioctl（dir=W） | type=EPOLL_IOC_TYPE nr=0x01 size=struct epoll_params | include/uapi/linux/eventpoll.h | AI 可经 ioctl 控制该设备 | 80:EPOLL_PACKED | EPOLL_PACKED |
| EPOLL_IOC_TYPE | ioctl（dir=W） | type=EPOLL_IOC_TYPE nr=0x01 size=struct epoll_params | include/uapi/linux/eventpoll.h | AI 可经 ioctl 控制该设备 | 97:EPOLL_IOC_TYPE | EPOLL_IOC_TYPE |
| EPIOCSPARAMS | ioctl（dir=W） | type=EPOLL_IOC_TYPE nr=0x01 size=struct epoll_params | include/uapi/linux/eventpoll.h | AI 可经 ioctl 控制该设备 | 98:EPIOCSPARAMS | EPIOCSPARAMS |
| EPIOCGPARAMS | ioctl（dir=R） | type=EPOLL_IOC_TYPE nr=0x02 size=struct epoll_params | include/uapi/linux/eventpoll.h | AI 可经 ioctl 控制该设备 | 99:EPIOCGPARAMS | EPIOCGPARAMS |
| _UAPI_LINUX_EXFAT_H | ioctl（dir=R） | type='X' nr=125 size=__u32 | include/uapi/linux/exfat.h | AI 可经 ioctl 控制该设备 | 7:_UAPI_LINUX_EXFAT_H | _UAPI_LINUX_EXFAT_H |
| EXFAT_IOC_SHUTDOWN | ioctl（dir=R） | type='X' nr=125 size=__u32 | include/uapi/linux/exfat.h | AI 可经 ioctl 控制该设备 | 15:EXFAT_IOC_SHUTDOWN | EXFAT_IOC_SHUTDOWN |
| _UAPI_LINUX_EXT4_H | ioctl（dir=R） | type='f' nr=3 size=long | include/uapi/linux/ext4.h | AI 可经 ioctl 控制该设备 | 4:_UAPI_LINUX_EXT4_H | _UAPI_LINUX_EXT4_H |
| EXT4_IOC_GETVERSION | ioctl（dir=R） | type='f' nr=3 size=long | include/uapi/linux/ext4.h | AI 可经 ioctl 控制该设备 | 13:EXT4_IOC_GETVERSION | EXT4_IOC_GETVERSION |
| EXT4_IOC_SETVERSION | ioctl（dir=W） | type='f' nr=4 size=long | include/uapi/linux/ext4.h | AI 可经 ioctl 控制该设备 | 14:EXT4_IOC_SETVERSION | EXT4_IOC_SETVERSION |
| EXT4_IOC_GETVERSION_OLD | ioctl（dir=R） | type='f' nr=5 size=long | include/uapi/linux/ext4.h | AI 可经 ioctl 控制该设备 | 15:EXT4_IOC_GETVERSION_OLD | EXT4_IOC_GETVERSION_OLD |
| EXT4_IOC_SETVERSION_OLD | ioctl（dir=R） | type='f' nr=5 size=long | include/uapi/linux/ext4.h | AI 可经 ioctl 控制该设备 | 16:EXT4_IOC_SETVERSION_OLD | EXT4_IOC_SETVERSION_OLD |
| EXT4_IOC_GETRSVSZ | ioctl（dir=R） | type='f' nr=5 size=long | include/uapi/linux/ext4.h | AI 可经 ioctl 控制该设备 | 17:EXT4_IOC_GETRSVSZ | EXT4_IOC_GETRSVSZ |
| EXT4_IOC_SETRSVSZ | ioctl（dir=W） | type='f' nr=6 size=long | include/uapi/linux/ext4.h | AI 可经 ioctl 控制该设备 | 18:EXT4_IOC_SETRSVSZ | EXT4_IOC_SETRSVSZ |
| EXT4_IOC_GROUP_EXTEND | ioctl（dir=W） | type='f' nr=7 size=unsigned long | include/uapi/linux/ext4.h | AI 可经 ioctl 控制该设备 | 19:EXT4_IOC_GROUP_EXTEND | EXT4_IOC_GROUP_EXTEND |
| EXT4_IOC_GROUP_ADD | ioctl（dir=W） | type='f' nr=8 size=struct ext4_new_group_input | include/uapi/linux/ext4.h | AI 可经 ioctl 控制该设备 | 20:EXT4_IOC_GROUP_ADD | EXT4_IOC_GROUP_ADD |
| EXT4_IOC_MIGRATE | ioctl（dir=-） | type='f' nr=9 size=0 | include/uapi/linux/ext4.h | AI 可经 ioctl 控制该设备 | 21:EXT4_IOC_MIGRATE | EXT4_IOC_MIGRATE |
| EXT4_IOC_ALLOC_DA_BLKS | ioctl（dir=-） | type='f' nr=12 size=0 | include/uapi/linux/ext4.h | AI 可经 ioctl 控制该设备 | 24:EXT4_IOC_ALLOC_DA_BLKS | EXT4_IOC_ALLOC_DA_BLKS |
| EXT4_IOC_MOVE_EXT | ioctl（dir=W） | type='f' nr=16 size=__u64 | include/uapi/linux/ext4.h | AI 可经 ioctl 控制该设备 | 25:EXT4_IOC_MOVE_EXT | EXT4_IOC_MOVE_EXT |
| EXT4_IOC_RESIZE_FS | ioctl（dir=W） | type='f' nr=16 size=__u64 | include/uapi/linux/ext4.h | AI 可经 ioctl 控制该设备 | 26:EXT4_IOC_RESIZE_FS | EXT4_IOC_RESIZE_FS |
| EXT4_IOC_SWAP_BOOT | ioctl（dir=-） | type='f' nr=17 size=0 | include/uapi/linux/ext4.h | AI 可经 ioctl 控制该设备 | 27:EXT4_IOC_SWAP_BOOT | EXT4_IOC_SWAP_BOOT |
| EXT4_IOC_PRECACHE_EXTENTS | ioctl（dir=-） | type='f' nr=18 size=0 | include/uapi/linux/ext4.h | AI 可经 ioctl 控制该设备 | 28:EXT4_IOC_PRECACHE_EXTENTS | EXT4_IOC_PRECACHE_EXTENTS |
| EXT4_IOC_CLEAR_ES_CACHE | ioctl（dir=-） | type='f' nr=40 size=0 | include/uapi/linux/ext4.h | AI 可经 ioctl 控制该设备 | 30:EXT4_IOC_CLEAR_ES_CACHE | EXT4_IOC_CLEAR_ES_CACHE |
| EXT4_IOC_GETSTATE | ioctl（dir=W） | type='f' nr=41 size=__u32 | include/uapi/linux/ext4.h | AI 可经 ioctl 控制该设备 | 31:EXT4_IOC_GETSTATE | EXT4_IOC_GETSTATE |
| EXT4_IOC_GET_ES_CACHE | ioctl（dir=W） | type='f' nr=43 size=__u32 | include/uapi/linux/ext4.h | AI 可经 ioctl 控制该设备 | 32:EXT4_IOC_GET_ES_CACHE | EXT4_IOC_GET_ES_CACHE |
| EXT4_IOC_CHECKPOINT | ioctl（dir=W） | type='f' nr=43 size=__u32 | include/uapi/linux/ext4.h | AI 可经 ioctl 控制该设备 | 33:EXT4_IOC_CHECKPOINT | EXT4_IOC_CHECKPOINT |
| EXT4_IOC_GETFSUUID | ioctl（dir=R） | type='f' nr=44 size=struct fsuuid | include/uapi/linux/ext4.h | AI 可经 ioctl 控制该设备 | 34:EXT4_IOC_GETFSUUID | EXT4_IOC_GETFSUUID |
| EXT4_IOC_SETFSUUID | ioctl（dir=W） | type='f' nr=44 size=struct fsuuid | include/uapi/linux/ext4.h | AI 可经 ioctl 控制该设备 | 35:EXT4_IOC_SETFSUUID | EXT4_IOC_SETFSUUID |
| EXT4_IOC_GET_TUNE_SB_PARAM | ioctl（dir=R） | type='f' nr=45 size=struct ext4_tune_sb_params | include/uapi/linux/ext4.h | AI 可经 ioctl 控制该设备 | 36:EXT4_IOC_GET_TUNE_SB_PARAM | EXT4_IOC_GET_TUNE_SB_PARAM |
| EXT4_IOC_SET_TUNE_SB_PARAM | ioctl（dir=W） | type='f' nr=46 size=struct ext4_tune_sb_params | include/uapi/linux/ext4.h | AI 可经 ioctl 控制该设备 | 37:EXT4_IOC_SET_TUNE_SB_PARAM | EXT4_IOC_SET_TUNE_SB_PARAM |
| EXT4_IOC_SHUTDOWN | ioctl（dir=R） | type='X' nr=125 size=__u32 | include/uapi/linux/ext4.h | AI 可经 ioctl 控制该设备 | 39:EXT4_IOC_SHUTDOWN | EXT4_IOC_SHUTDOWN |
| EXT4_IOC32_GETVERSION | ioctl（dir=R） | type='f' nr=3 size=int | include/uapi/linux/ext4.h | AI 可经 ioctl 控制该设备 | 44:EXT4_IOC32_GETVERSION | EXT4_IOC32_GETVERSION |
| EXT4_IOC32_SETVERSION | ioctl（dir=W） | type='f' nr=4 size=int | include/uapi/linux/ext4.h | AI 可经 ioctl 控制该设备 | 45:EXT4_IOC32_SETVERSION | EXT4_IOC32_SETVERSION |
| EXT4_IOC32_GETRSVSZ | ioctl（dir=R） | type='f' nr=5 size=int | include/uapi/linux/ext4.h | AI 可经 ioctl 控制该设备 | 46:EXT4_IOC32_GETRSVSZ | EXT4_IOC32_GETRSVSZ |
| EXT4_IOC32_SETRSVSZ | ioctl（dir=W） | type='f' nr=6 size=int | include/uapi/linux/ext4.h | AI 可经 ioctl 控制该设备 | 47:EXT4_IOC32_SETRSVSZ | EXT4_IOC32_SETRSVSZ |
| EXT4_IOC32_GROUP_EXTEND | ioctl（dir=W） | type='f' nr=7 size=unsigned int | include/uapi/linux/ext4.h | AI 可经 ioctl 控制该设备 | 48:EXT4_IOC32_GROUP_EXTEND | EXT4_IOC32_GROUP_EXTEND |
| EXT4_IOC32_GROUP_ADD | ioctl（dir=W） | type='f' nr=8 size=struct compat_ext4_new_group_input | include/uapi/linux/ext4.h | AI 可经 ioctl 控制该设备 | 49:EXT4_IOC32_GROUP_ADD | EXT4_IOC32_GROUP_ADD |
| _UAPI_LINUX_F2FS_H | ioctl（dir=-） | type=F2FS_IOCTL_MAGIC nr=1 size=0 | include/uapi/linux/f2fs.h | AI 可经 ioctl 控制该设备 | 4:_UAPI_LINUX_F2FS_H | _UAPI_LINUX_F2FS_H |
| F2FS_IOCTL_MAGIC | ioctl（dir=-） | type=F2FS_IOCTL_MAGIC nr=1 size=0 | include/uapi/linux/f2fs.h | AI 可经 ioctl 控制该设备 | 11:F2FS_IOCTL_MAGIC | F2FS_IOCTL_MAGIC |
| F2FS_IOC_START_ATOMIC_WRITE | ioctl（dir=-） | type=F2FS_IOCTL_MAGIC nr=1 size=0 | include/uapi/linux/f2fs.h | AI 可经 ioctl 控制该设备 | 12:F2FS_IOC_START_ATOMIC_WRITE | F2FS_IOC_START_ATOMIC_WRITE |
| F2FS_IOC_COMMIT_ATOMIC_WRITE | ioctl（dir=-） | type=F2FS_IOCTL_MAGIC nr=2 size=0 | include/uapi/linux/f2fs.h | AI 可经 ioctl 控制该设备 | 13:F2FS_IOC_COMMIT_ATOMIC_WRITE | F2FS_IOC_COMMIT_ATOMIC_WRITE |
| F2FS_IOC_START_VOLATILE_WRITE | ioctl（dir=-） | type=F2FS_IOCTL_MAGIC nr=3 size=0 | include/uapi/linux/f2fs.h | AI 可经 ioctl 控制该设备 | 14:F2FS_IOC_START_VOLATILE_WRITE | F2FS_IOC_START_VOLATILE_WRITE |
| F2FS_IOC_RELEASE_VOLATILE_WRITE | ioctl（dir=-） | type=F2FS_IOCTL_MAGIC nr=4 size=0 | include/uapi/linux/f2fs.h | AI 可经 ioctl 控制该设备 | 15:F2FS_IOC_RELEASE_VOLATILE_WRITE | F2FS_IOC_RELEASE_VOLATILE_WRITE |
| F2FS_IOC_ABORT_ATOMIC_WRITE | ioctl（dir=-） | type=F2FS_IOCTL_MAGIC nr=5 size=0 | include/uapi/linux/f2fs.h | AI 可经 ioctl 控制该设备 | 16:F2FS_IOC_ABORT_ATOMIC_WRITE | F2FS_IOC_ABORT_ATOMIC_WRITE |
| F2FS_IOC_GARBAGE_COLLECT | ioctl（dir=W） | type=F2FS_IOCTL_MAGIC nr=6 size=__u32 | include/uapi/linux/f2fs.h | AI 可经 ioctl 控制该设备 | 17:F2FS_IOC_GARBAGE_COLLECT | F2FS_IOC_GARBAGE_COLLECT |
| F2FS_IOC_WRITE_CHECKPOINT | ioctl（dir=-） | type=F2FS_IOCTL_MAGIC nr=7 size=0 | include/uapi/linux/f2fs.h | AI 可经 ioctl 控制该设备 | 18:F2FS_IOC_WRITE_CHECKPOINT | F2FS_IOC_WRITE_CHECKPOINT |
| F2FS_IOC_DEFRAGMENT | ioctl（dir=W） | type=F2FS_IOCTL_MAGIC nr=10 size=\ 						struct f2fs_flush_device | include/uapi/linux/f2fs.h | AI 可经 ioctl 控制该设备 | 19:F2FS_IOC_DEFRAGMENT | F2FS_IOC_DEFRAGMENT |
| F2FS_IOC_MOVE_RANGE | ioctl（dir=W） | type=F2FS_IOCTL_MAGIC nr=10 size=\ 						struct f2fs_flush_device | include/uapi/linux/f2fs.h | AI 可经 ioctl 控制该设备 | 21:F2FS_IOC_MOVE_RANGE | F2FS_IOC_MOVE_RANGE |
| F2FS_IOC_FLUSH_DEVICE | ioctl（dir=W） | type=F2FS_IOCTL_MAGIC nr=10 size=\ 						struct f2fs_flush_device | include/uapi/linux/f2fs.h | AI 可经 ioctl 控制该设备 | 23:F2FS_IOC_FLUSH_DEVICE | F2FS_IOC_FLUSH_DEVICE |
| F2FS_IOC_GARBAGE_COLLECT_RANGE | ioctl（dir=W） | type=F2FS_IOCTL_MAGIC nr=11 size=\ 						struct f2fs_gc_range | include/uapi/linux/f2fs.h | AI 可经 ioctl 控制该设备 | 25:F2FS_IOC_GARBAGE_COLLECT_RANGE | F2FS_IOC_GARBAGE_COLLECT_RANGE |
| F2FS_IOC_GET_FEATURES | ioctl（dir=R） | type=F2FS_IOCTL_MAGIC nr=12 size=__u32 | include/uapi/linux/f2fs.h | AI 可经 ioctl 控制该设备 | 27:F2FS_IOC_GET_FEATURES | F2FS_IOC_GET_FEATURES |
| F2FS_IOC_SET_PIN_FILE | ioctl（dir=W） | type=F2FS_IOCTL_MAGIC nr=13 size=__u32 | include/uapi/linux/f2fs.h | AI 可经 ioctl 控制该设备 | 28:F2FS_IOC_SET_PIN_FILE | F2FS_IOC_SET_PIN_FILE |
| F2FS_IOC_GET_PIN_FILE | ioctl（dir=R） | type=F2FS_IOCTL_MAGIC nr=14 size=__u32 | include/uapi/linux/f2fs.h | AI 可经 ioctl 控制该设备 | 29:F2FS_IOC_GET_PIN_FILE | F2FS_IOC_GET_PIN_FILE |
| F2FS_IOC_PRECACHE_EXTENTS | ioctl（dir=-） | type=F2FS_IOCTL_MAGIC nr=15 size=0 | include/uapi/linux/f2fs.h | AI 可经 ioctl 控制该设备 | 30:F2FS_IOC_PRECACHE_EXTENTS | F2FS_IOC_PRECACHE_EXTENTS |
| F2FS_IOC_RESIZE_FS | ioctl（dir=W） | type=F2FS_IOCTL_MAGIC nr=16 size=__u64 | include/uapi/linux/f2fs.h | AI 可经 ioctl 控制该设备 | 31:F2FS_IOC_RESIZE_FS | F2FS_IOC_RESIZE_FS |
| F2FS_IOC_GET_COMPRESS_BLOCKS | ioctl（dir=R） | type=F2FS_IOCTL_MAGIC nr=17 size=__u64 | include/uapi/linux/f2fs.h | AI 可经 ioctl 控制该设备 | 32:F2FS_IOC_GET_COMPRESS_BLOCKS | F2FS_IOC_GET_COMPRESS_BLOCKS |
| F2FS_IOC_RELEASE_COMPRESS_BLOCKS | ioctl（dir=R） | type=F2FS_IOCTL_MAGIC nr=18 size=__u64 | include/uapi/linux/f2fs.h | AI 可经 ioctl 控制该设备 | 33:F2FS_IOC_RELEASE_COMPRESS_BLOCKS | F2FS_IOC_RELEASE_COMPRESS_BLOCKS |
| F2FS_IOC_RESERVE_COMPRESS_BLOCKS | ioctl（dir=R） | type=F2FS_IOCTL_MAGIC nr=19 size=__u64 | include/uapi/linux/f2fs.h | AI 可经 ioctl 控制该设备 | 35:F2FS_IOC_RESERVE_COMPRESS_BLOCKS | F2FS_IOC_RESERVE_COMPRESS_BLOCKS |
| F2FS_IOC_SEC_TRIM_FILE | ioctl（dir=W） | type=F2FS_IOCTL_MAGIC nr=20 size=\ 						struct f2fs_sectrim_range | include/uapi/linux/f2fs.h | AI 可经 ioctl 控制该设备 | 37:F2FS_IOC_SEC_TRIM_FILE | F2FS_IOC_SEC_TRIM_FILE |
| F2FS_IOC_GET_COMPRESS_OPTION | ioctl（dir=R） | type=F2FS_IOCTL_MAGIC nr=21 size=\ 						struct f2fs_comp_option | include/uapi/linux/f2fs.h | AI 可经 ioctl 控制该设备 | 39:F2FS_IOC_GET_COMPRESS_OPTION | F2FS_IOC_GET_COMPRESS_OPTION |
| F2FS_IOC_SET_COMPRESS_OPTION | ioctl（dir=W） | type=F2FS_IOCTL_MAGIC nr=22 size=\ 						struct f2fs_comp_option | include/uapi/linux/f2fs.h | AI 可经 ioctl 控制该设备 | 41:F2FS_IOC_SET_COMPRESS_OPTION | F2FS_IOC_SET_COMPRESS_OPTION |
| F2FS_IOC_DECOMPRESS_FILE | ioctl（dir=-） | type=F2FS_IOCTL_MAGIC nr=23 size=0 | include/uapi/linux/f2fs.h | AI 可经 ioctl 控制该设备 | 43:F2FS_IOC_DECOMPRESS_FILE | F2FS_IOC_DECOMPRESS_FILE |
| F2FS_IOC_COMPRESS_FILE | ioctl（dir=-） | type=F2FS_IOCTL_MAGIC nr=24 size=0 | include/uapi/linux/f2fs.h | AI 可经 ioctl 控制该设备 | 44:F2FS_IOC_COMPRESS_FILE | F2FS_IOC_COMPRESS_FILE |
| F2FS_IOC_START_ATOMIC_REPLACE | ioctl（dir=-） | type=F2FS_IOCTL_MAGIC nr=25 size=0 | include/uapi/linux/f2fs.h | AI 可经 ioctl 控制该设备 | 45:F2FS_IOC_START_ATOMIC_REPLACE | F2FS_IOC_START_ATOMIC_REPLACE |
| F2FS_IOC_GET_DEV_ALIAS_FILE | ioctl（dir=R） | type=F2FS_IOCTL_MAGIC nr=26 size=__u32 | include/uapi/linux/f2fs.h | AI 可经 ioctl 控制该设备 | 46:F2FS_IOC_GET_DEV_ALIAS_FILE | F2FS_IOC_GET_DEV_ALIAS_FILE |
| F2FS_IOC_IO_PRIO | ioctl（dir=W） | type=F2FS_IOCTL_MAGIC nr=27 size=__u32 | include/uapi/linux/f2fs.h | AI 可经 ioctl 控制该设备 | 47:F2FS_IOC_IO_PRIO | F2FS_IOC_IO_PRIO |
| F2FS_IOC_SHUTDOWN | ioctl（dir=R） | type='X' nr=125 size=__u32 | include/uapi/linux/f2fs.h | AI 可经 ioctl 控制该设备 | 53:F2FS_IOC_SHUTDOWN | F2FS_IOC_SHUTDOWN |
| FBIO_CURSOR | ioctl（dir=R） | type='F' nr=0x12 size=struct fb_vblank | include/uapi/linux/fb.h | AI 可经 ioctl 控制该设备 | 22:FBIO_CURSOR | FBIO_CURSOR |
| FBIOGET_MONITORSPEC | ioctl（dir=R） | type='F' nr=0x12 size=struct fb_vblank | include/uapi/linux/fb.h | AI 可经 ioctl 控制该设备 | 25:FBIOGET_MONITORSPEC | FBIOGET_MONITORSPEC |
| FBIOPUT_MONITORSPEC | ioctl（dir=R） | type='F' nr=0x12 size=struct fb_vblank | include/uapi/linux/fb.h | AI 可经 ioctl 控制该设备 | 26:FBIOPUT_MONITORSPEC | FBIOPUT_MONITORSPEC |
| FBIOSWITCH_MONIBIT | ioctl（dir=R） | type='F' nr=0x12 size=struct fb_vblank | include/uapi/linux/fb.h | AI 可经 ioctl 控制该设备 | 27:FBIOSWITCH_MONIBIT | FBIOSWITCH_MONIBIT |
| FBIOGET_CON2FBMAP | ioctl（dir=R） | type='F' nr=0x12 size=struct fb_vblank | include/uapi/linux/fb.h | AI 可经 ioctl 控制该设备 | 28:FBIOGET_CON2FBMAP | FBIOGET_CON2FBMAP |
| FBIOPUT_CON2FBMAP | ioctl（dir=R） | type='F' nr=0x12 size=struct fb_vblank | include/uapi/linux/fb.h | AI 可经 ioctl 控制该设备 | 29:FBIOPUT_CON2FBMAP | FBIOPUT_CON2FBMAP |
| FBIOBLANK | ioctl（dir=R） | type='F' nr=0x12 size=struct fb_vblank | include/uapi/linux/fb.h | AI 可经 ioctl 控制该设备 | 30:FBIOBLANK | FBIOBLANK |
| FBIOGET_VBLANK | ioctl（dir=R） | type='F' nr=0x12 size=struct fb_vblank | include/uapi/linux/fb.h | AI 可经 ioctl 控制该设备 | 31:FBIOGET_VBLANK | FBIOGET_VBLANK |
| FBIO_ALLOC | ioctl（dir=W） | type='F' nr=0x20 size=__u32 | include/uapi/linux/fb.h | AI 可经 ioctl 控制该设备 | 32:FBIO_ALLOC | FBIO_ALLOC |
| FBIO_FREE | ioctl（dir=W） | type='F' nr=0x20 size=__u32 | include/uapi/linux/fb.h | AI 可经 ioctl 控制该设备 | 33:FBIO_FREE | FBIO_FREE |
| FBIOGET_GLYPH | ioctl（dir=W） | type='F' nr=0x20 size=__u32 | include/uapi/linux/fb.h | AI 可经 ioctl 控制该设备 | 34:FBIOGET_GLYPH | FBIOGET_GLYPH |
| FBIOGET_HWCINFO | ioctl（dir=W） | type='F' nr=0x20 size=__u32 | include/uapi/linux/fb.h | AI 可经 ioctl 控制该设备 | 35:FBIOGET_HWCINFO | FBIOGET_HWCINFO |
| FBIOPUT_MODEINFO | ioctl（dir=W） | type='F' nr=0x20 size=__u32 | include/uapi/linux/fb.h | AI 可经 ioctl 控制该设备 | 36:FBIOPUT_MODEINFO | FBIOPUT_MODEINFO |
| FBIOGET_DISPINFO | ioctl（dir=W） | type='F' nr=0x20 size=__u32 | include/uapi/linux/fb.h | AI 可经 ioctl 控制该设备 | 37:FBIOGET_DISPINFO | FBIOGET_DISPINFO |
| FBIO_WAITFORVSYNC | ioctl（dir=W） | type='F' nr=0x20 size=__u32 | include/uapi/linux/fb.h | AI 可经 ioctl 控制该设备 | 38:FBIO_WAITFORVSYNC | FBIO_WAITFORVSYNC |
| FD_PERP | ioctl（dir=-） | type=2 nr=0x41 size=0 | include/uapi/linux/fd.h | AI 可经 ioctl 控制该设备 | 38:FD_PERP | FD_PERP |
| FDCLRPRM | ioctl（dir=-） | type=2 nr=0x41 size=0 | include/uapi/linux/fd.h | AI 可经 ioctl 控制该设备 | 49:FDCLRPRM | FDCLRPRM |
| FDSETPRM | ioctl（dir=W） | type=2 nr=0x42 size=struct floppy_struct | include/uapi/linux/fd.h | AI 可经 ioctl 控制该设备 | 52:FDSETPRM | FDSETPRM |
| FDSETMEDIAPRM | ioctl（dir=W） | type=2 nr=0x43 size=struct floppy_struct | include/uapi/linux/fd.h | AI 可经 ioctl 控制该设备 | 53:FDSETMEDIAPRM | FDSETMEDIAPRM |
| FDDEFPRM | ioctl（dir=W） | type=2 nr=0x43 size=struct floppy_struct | include/uapi/linux/fd.h | AI 可经 ioctl 控制该设备 | 56:FDDEFPRM | FDDEFPRM |
| FDGETPRM | ioctl（dir=R） | type=2 nr=0x04 size=struct floppy_struct | include/uapi/linux/fd.h | AI 可经 ioctl 控制该设备 | 57:FDGETPRM | FDGETPRM |
| FDDEFMEDIAPRM | ioctl（dir=-） | type=2 nr=0x45 size=0 | include/uapi/linux/fd.h | AI 可经 ioctl 控制该设备 | 58:FDDEFMEDIAPRM | FDDEFMEDIAPRM |
| FDGETMEDIAPRM | ioctl（dir=-） | type=2 nr=0x45 size=0 | include/uapi/linux/fd.h | AI 可经 ioctl 控制该设备 | 59:FDGETMEDIAPRM | FDGETMEDIAPRM |
| FDMSGON | ioctl（dir=-） | type=2 nr=0x45 size=0 | include/uapi/linux/fd.h | AI 可经 ioctl 控制该设备 | 63:FDMSGON | FDMSGON |
| FDMSGOFF | ioctl（dir=-） | type=2 nr=0x46 size=0 | include/uapi/linux/fd.h | AI 可经 ioctl 控制该设备 | 64:FDMSGOFF | FDMSGOFF |
| FD_FILL_BYTE | ioctl（dir=-） | type=2 nr=0x47 size=0 | include/uapi/linux/fd.h | AI 可经 ioctl 控制该设备 | 71:FD_FILL_BYTE | FD_FILL_BYTE |
| FDFMTBEG | ioctl（dir=-） | type=2 nr=0x47 size=0 | include/uapi/linux/fd.h | AI 可经 ioctl 控制该设备 | 77:FDFMTBEG | FDFMTBEG |
| FDFMTTRK | ioctl（dir=W） | type=2 nr=0x48 size=struct format_descr | include/uapi/linux/fd.h | AI 可经 ioctl 控制该设备 | 79:FDFMTTRK | FDFMTTRK |
| FDFMTEND | ioctl（dir=-） | type=2 nr=0x49 size=0 | include/uapi/linux/fd.h | AI 可经 ioctl 控制该设备 | 81:FDFMTEND | FDFMTEND |
| FDSETEMSGTRESH | ioctl（dir=-） | type=2 nr=0x4a size=0 | include/uapi/linux/fd.h | AI 可经 ioctl 控制该设备 | 106:FDSETEMSGTRESH | FDSETEMSGTRESH |
| FDFLUSH | ioctl（dir=-） | type=2 nr=0x4b size=0 | include/uapi/linux/fd.h | AI 可经 ioctl 控制该设备 | 109:FDFLUSH | FDFLUSH |
| FDSETMAXERRS | ioctl（dir=W） | type=2 nr=0x4c size=struct floppy_max_errors | include/uapi/linux/fd.h | AI 可经 ioctl 控制该设备 | 113:FDSETMAXERRS | FDSETMAXERRS |
| FDGETMAXERRS | ioctl（dir=R） | type=2 nr=0x0e size=struct floppy_max_errors | include/uapi/linux/fd.h | AI 可经 ioctl 控制该设备 | 114:FDGETMAXERRS | FDGETMAXERRS |
| FDGETDRVTYP | ioctl（dir=R） | type=2 nr=0x0f size=floppy_drive_name | include/uapi/linux/fd.h | AI 可经 ioctl 控制该设备 | 120:FDGETDRVTYP | FDGETDRVTYP |
| FDSETDRVPRM | ioctl（dir=W） | type=2 nr=0x90 size=struct floppy_drive_params | include/uapi/linux/fd.h | AI 可经 ioctl 控制该设备 | 196:FDSETDRVPRM | FDSETDRVPRM |
| FDGETDRVPRM | ioctl（dir=R） | type=2 nr=0x11 size=struct floppy_drive_params | include/uapi/linux/fd.h | AI 可经 ioctl 控制该设备 | 197:FDGETDRVPRM | FDGETDRVPRM |
| FDGETDRVSTAT | ioctl（dir=R） | type=2 nr=0x12 size=struct floppy_drive_struct | include/uapi/linux/fd.h | AI 可经 ioctl 控制该设备 | 239:FDGETDRVSTAT | FDGETDRVSTAT |
| FDPOLLDRVSTAT | ioctl（dir=R） | type=2 nr=0x13 size=struct floppy_drive_struct | include/uapi/linux/fd.h | AI 可经 ioctl 控制该设备 | 240:FDPOLLDRVSTAT | FDPOLLDRVSTAT |
| FDRESET | ioctl（dir=-） | type=2 nr=0x54 size=0 | include/uapi/linux/fd.h | AI 可经 ioctl 控制该设备 | 252:FDRESET | FDRESET |
| FDGETFDCSTAT | ioctl（dir=R） | type=2 nr=0x15 size=struct floppy_fdc_state | include/uapi/linux/fd.h | AI 可经 ioctl 控制该设备 | 290:FDGETFDCSTAT | FDGETFDCSTAT |
| FDWERRORCLR | ioctl（dir=-） | type=2 nr=0x56 size=0 | include/uapi/linux/fd.h | AI 可经 ioctl 控制该设备 | 318:FDWERRORCLR | FDWERRORCLR |
| FDWERRORGET | ioctl（dir=R） | type=2 nr=0x17 size=struct floppy_write_errors | include/uapi/linux/fd.h | AI 可经 ioctl 控制该设备 | 320:FDWERRORGET | FDWERRORGET |
| FDRAWCMD | ioctl（dir=-） | type=2 nr=0x58 size=0 | include/uapi/linux/fd.h | AI 可经 ioctl 控制该设备 | 389:FDRAWCMD | FDRAWCMD |
| FDTWADDLE | ioctl（dir=-） | type=2 nr=0x59 size=0 | include/uapi/linux/fd.h | AI 可经 ioctl 控制该设备 | 393:FDTWADDLE | FDTWADDLE |
| FDEJECT | ioctl（dir=-） | type=2 nr=0x5a size=0 | include/uapi/linux/fd.h | AI 可经 ioctl 控制该设备 | 397:FDEJECT | FDEJECT |
| FW_CDEV_IOC_GET_INFO | ioctl（dir=W） | type='#' nr=0x01 size=struct fw_cdev_send_request | include/uapi/linux/firewire-cdev.h | AI 可经 ioctl 控制该设备 | 529:FW_CDEV_IOC_GET_INFO | FW_CDEV_IOC_GET_INFO |
| FW_CDEV_IOC_SEND_REQUEST | ioctl（dir=W） | type='#' nr=0x01 size=struct fw_cdev_send_request | include/uapi/linux/firewire-cdev.h | AI 可经 ioctl 控制该设备 | 530:FW_CDEV_IOC_SEND_REQUEST | FW_CDEV_IOC_SEND_REQUEST |
| FW_CDEV_IOC_ALLOCATE | ioctl（dir=W） | type='#' nr=0x03 size=struct fw_cdev_deallocate | include/uapi/linux/firewire-cdev.h | AI 可经 ioctl 控制该设备 | 531:FW_CDEV_IOC_ALLOCATE | FW_CDEV_IOC_ALLOCATE |
| FW_CDEV_IOC_DEALLOCATE | ioctl（dir=W） | type='#' nr=0x03 size=struct fw_cdev_deallocate | include/uapi/linux/firewire-cdev.h | AI 可经 ioctl 控制该设备 | 532:FW_CDEV_IOC_DEALLOCATE | FW_CDEV_IOC_DEALLOCATE |
| FW_CDEV_IOC_SEND_RESPONSE | ioctl（dir=W） | type='#' nr=0x04 size=struct fw_cdev_send_response | include/uapi/linux/firewire-cdev.h | AI 可经 ioctl 控制该设备 | 533:FW_CDEV_IOC_SEND_RESPONSE | FW_CDEV_IOC_SEND_RESPONSE |
| FW_CDEV_IOC_INITIATE_BUS_RESET | ioctl（dir=W） | type='#' nr=0x05 size=struct fw_cdev_initiate_bus_reset | include/uapi/linux/firewire-cdev.h | AI 可经 ioctl 控制该设备 | 534:FW_CDEV_IOC_INITIATE_BUS_RESET | FW_CDEV_IOC_INITIATE_BUS_RESET |
| FW_CDEV_IOC_ADD_DESCRIPTOR | ioctl（dir=W） | type='#' nr=0x07 size=struct fw_cdev_remove_descriptor | include/uapi/linux/firewire-cdev.h | AI 可经 ioctl 控制该设备 | 535:FW_CDEV_IOC_ADD_DESCRIPTOR | FW_CDEV_IOC_ADD_DESCRIPTOR |
| FW_CDEV_IOC_REMOVE_DESCRIPTOR | ioctl（dir=W） | type='#' nr=0x07 size=struct fw_cdev_remove_descriptor | include/uapi/linux/firewire-cdev.h | AI 可经 ioctl 控制该设备 | 536:FW_CDEV_IOC_REMOVE_DESCRIPTOR | FW_CDEV_IOC_REMOVE_DESCRIPTOR |
| FW_CDEV_IOC_CREATE_ISO_CONTEXT | ioctl（dir=W） | type='#' nr=0x0a size=struct fw_cdev_start_iso | include/uapi/linux/firewire-cdev.h | AI 可经 ioctl 控制该设备 | 537:FW_CDEV_IOC_CREATE_ISO_CONTEXT | FW_CDEV_IOC_CREATE_ISO_CONTEXT |
| FW_CDEV_IOC_QUEUE_ISO | ioctl（dir=W） | type='#' nr=0x0a size=struct fw_cdev_start_iso | include/uapi/linux/firewire-cdev.h | AI 可经 ioctl 控制该设备 | 538:FW_CDEV_IOC_QUEUE_ISO | FW_CDEV_IOC_QUEUE_ISO |
| FW_CDEV_IOC_START_ISO | ioctl（dir=W） | type='#' nr=0x0a size=struct fw_cdev_start_iso | include/uapi/linux/firewire-cdev.h | AI 可经 ioctl 控制该设备 | 539:FW_CDEV_IOC_START_ISO | FW_CDEV_IOC_START_ISO |
| FW_CDEV_IOC_STOP_ISO | ioctl（dir=W） | type='#' nr=0x0b size=struct fw_cdev_stop_iso | include/uapi/linux/firewire-cdev.h | AI 可经 ioctl 控制该设备 | 540:FW_CDEV_IOC_STOP_ISO | FW_CDEV_IOC_STOP_ISO |
| FW_CDEV_IOC_GET_CYCLE_TIMER | ioctl（dir=R） | type='#' nr=0x0c size=struct fw_cdev_get_cycle_timer | include/uapi/linux/firewire-cdev.h | AI 可经 ioctl 控制该设备 | 543:FW_CDEV_IOC_GET_CYCLE_TIMER | FW_CDEV_IOC_GET_CYCLE_TIMER |
| FW_CDEV_IOC_ALLOCATE_ISO_RESOURCE | ioctl（dir=W） | type='#' nr=0x0e size=struct fw_cdev_deallocate | include/uapi/linux/firewire-cdev.h | AI 可经 ioctl 控制该设备 | 546:FW_CDEV_IOC_ALLOCATE_ISO_RESOURCE | FW_CDEV_IOC_ALLOCATE_ISO_RESOURCE |
| FW_CDEV_IOC_DEALLOCATE_ISO_RESOURCE | ioctl（dir=W） | type='#' nr=0x0e size=struct fw_cdev_deallocate | include/uapi/linux/firewire-cdev.h | AI 可经 ioctl 控制该设备 | 547:FW_CDEV_IOC_DEALLOCATE_ISO_RESOURCE | FW_CDEV_IOC_DEALLOCATE_ISO_RESOURCE |
| FW_CDEV_IOC_ALLOCATE_ISO_RESOURCE_ONCE | ioctl（dir=W） | type='#' nr=0x0f size=struct fw_cdev_allocate_iso_resource | include/uapi/linux/firewire-cdev.h | AI 可经 ioctl 控制该设备 | 548:FW_CDEV_IOC_ALLOCATE_ISO_RESOURCE_ONCE | FW_CDEV_IOC_ALLOCATE_ISO_RESOURCE_ONCE |
| FW_CDEV_IOC_DEALLOCATE_ISO_RESOURCE_ONCE | ioctl（dir=W） | type='#' nr=0x10 size=struct fw_cdev_allocate_iso_resource | include/uapi/linux/firewire-cdev.h | AI 可经 ioctl 控制该设备 | 549:FW_CDEV_IOC_DEALLOCATE_ISO_RESOURCE_ONCE | FW_CDEV_IOC_DEALLOCATE_ISO_RESOURCE_ONCE |
| FW_CDEV_IOC_GET_SPEED | ioctl（dir=-） | type='#' nr=0x11 size=0 | include/uapi/linux/firewire-cdev.h | AI 可经 ioctl 控制该设备 | 550:FW_CDEV_IOC_GET_SPEED | FW_CDEV_IOC_GET_SPEED |
| FW_CDEV_IOC_SEND_BROADCAST_REQUEST | ioctl（dir=W） | type='#' nr=0x12 size=struct fw_cdev_send_request | include/uapi/linux/firewire-cdev.h | AI 可经 ioctl 控制该设备 | 551:FW_CDEV_IOC_SEND_BROADCAST_REQUEST | FW_CDEV_IOC_SEND_BROADCAST_REQUEST |
| FW_CDEV_IOC_SEND_STREAM_PACKET | ioctl（dir=W） | type='#' nr=0x13 size=struct fw_cdev_send_stream_packet | include/uapi/linux/firewire-cdev.h | AI 可经 ioctl 控制该设备 | 552:FW_CDEV_IOC_SEND_STREAM_PACKET | FW_CDEV_IOC_SEND_STREAM_PACKET |
| FW_CDEV_IOC_GET_CYCLE_TIMER2 | ioctl（dir=W） | type='#' nr=0x16 size=struct fw_cdev_receive_phy_packets | include/uapi/linux/firewire-cdev.h | AI 可经 ioctl 控制该设备 | 555:FW_CDEV_IOC_GET_CYCLE_TIMER2 | FW_CDEV_IOC_GET_CYCLE_TIMER2 |
| FW_CDEV_IOC_SEND_PHY_PACKET | ioctl（dir=W） | type='#' nr=0x16 size=struct fw_cdev_receive_phy_packets | include/uapi/linux/firewire-cdev.h | AI 可经 ioctl 控制该设备 | 558:FW_CDEV_IOC_SEND_PHY_PACKET | FW_CDEV_IOC_SEND_PHY_PACKET |
| FW_CDEV_IOC_RECEIVE_PHY_PACKETS | ioctl（dir=W） | type='#' nr=0x16 size=struct fw_cdev_receive_phy_packets | include/uapi/linux/firewire-cdev.h | AI 可经 ioctl 控制该设备 | 559:FW_CDEV_IOC_RECEIVE_PHY_PACKETS | FW_CDEV_IOC_RECEIVE_PHY_PACKETS |
| FW_CDEV_IOC_SET_ISO_CHANNELS | ioctl（dir=W） | type='#' nr=0x17 size=struct fw_cdev_set_iso_channels | include/uapi/linux/firewire-cdev.h | AI 可经 ioctl 控制该设备 | 560:FW_CDEV_IOC_SET_ISO_CHANNELS | FW_CDEV_IOC_SET_ISO_CHANNELS |
| FW_CDEV_IOC_FLUSH_ISO | ioctl（dir=W） | type='#' nr=0x18 size=struct fw_cdev_flush_iso | include/uapi/linux/firewire-cdev.h | AI 可经 ioctl 控制该设备 | 563:FW_CDEV_IOC_FLUSH_ISO | FW_CDEV_IOC_FLUSH_ISO |
| DFL_FPGA_MAGIC | ioctl（dir=-） | type=DFL_FPGA_MAGIC nr=DFL_FPGA_BASE + 0 size=0 | include/uapi/linux/fpga-dfl.h | AI 可经 ioctl 控制该设备 | 29:DFL_FPGA_MAGIC | DFL_FPGA_MAGIC |
| DFL_FPGA_BASE | ioctl（dir=-） | type=DFL_FPGA_MAGIC nr=DFL_FPGA_BASE + 0 size=0 | include/uapi/linux/fpga-dfl.h | AI 可经 ioctl 控制该设备 | 31:DFL_FPGA_BASE | DFL_FPGA_BASE |
| DFL_PORT_BASE | ioctl（dir=-） | type=DFL_FPGA_MAGIC nr=DFL_FPGA_BASE + 0 size=0 | include/uapi/linux/fpga-dfl.h | AI 可经 ioctl 控制该设备 | 32:DFL_PORT_BASE | DFL_PORT_BASE |
| DFL_FME_BASE | ioctl（dir=-） | type=DFL_FPGA_MAGIC nr=DFL_FPGA_BASE + 0 size=0 | include/uapi/linux/fpga-dfl.h | AI 可经 ioctl 控制该设备 | 33:DFL_FME_BASE | DFL_FME_BASE |
| DFL_FPGA_GET_API_VERSION | ioctl（dir=-） | type=DFL_FPGA_MAGIC nr=DFL_FPGA_BASE + 0 size=0 | include/uapi/linux/fpga-dfl.h | AI 可经 ioctl 控制该设备 | 44:DFL_FPGA_GET_API_VERSION | DFL_FPGA_GET_API_VERSION |
| DFL_FPGA_CHECK_EXTENSION | ioctl（dir=-） | type=DFL_FPGA_MAGIC nr=DFL_FPGA_BASE + 1 size=0 | include/uapi/linux/fpga-dfl.h | AI 可经 ioctl 控制该设备 | 53:DFL_FPGA_CHECK_EXTENSION | DFL_FPGA_CHECK_EXTENSION |
| DFL_FPGA_PORT_RESET | ioctl（dir=-） | type=DFL_FPGA_MAGIC nr=DFL_PORT_BASE + 0 size=0 | include/uapi/linux/fpga-dfl.h | AI 可经 ioctl 控制该设备 | 67:DFL_FPGA_PORT_RESET | DFL_FPGA_PORT_RESET |
| DFL_FPGA_PORT_GET_INFO | ioctl（dir=-） | type=DFL_FPGA_MAGIC nr=DFL_PORT_BASE + 1 size=0 | include/uapi/linux/fpga-dfl.h | AI 可经 ioctl 控制该设备 | 86:DFL_FPGA_PORT_GET_INFO | DFL_FPGA_PORT_GET_INFO |
| DFL_PORT_REGION_MMAP | ioctl（dir=-） | type=DFL_FPGA_MAGIC nr=DFL_PORT_BASE + 2 size=0 | include/uapi/linux/fpga-dfl.h | AI 可经 ioctl 控制该设备 | 104:DFL_PORT_REGION_MMAP | DFL_PORT_REGION_MMAP |
| DFL_PORT_REGION_INDEX_AFU | ioctl（dir=-） | type=DFL_FPGA_MAGIC nr=DFL_PORT_BASE + 2 size=0 | include/uapi/linux/fpga-dfl.h | AI 可经 ioctl 控制该设备 | 107:DFL_PORT_REGION_INDEX_AFU | DFL_PORT_REGION_INDEX_AFU |
| DFL_PORT_REGION_INDEX_STP | ioctl（dir=-） | type=DFL_FPGA_MAGIC nr=DFL_PORT_BASE + 2 size=0 | include/uapi/linux/fpga-dfl.h | AI 可经 ioctl 控制该设备 | 108:DFL_PORT_REGION_INDEX_STP | DFL_PORT_REGION_INDEX_STP |
| DFL_FPGA_PORT_GET_REGION_INFO | ioctl（dir=-） | type=DFL_FPGA_MAGIC nr=DFL_PORT_BASE + 2 size=0 | include/uapi/linux/fpga-dfl.h | AI 可经 ioctl 控制该设备 | 115:DFL_FPGA_PORT_GET_REGION_INFO | DFL_FPGA_PORT_GET_REGION_INFO |
| DFL_FPGA_PORT_DMA_MAP | ioctl（dir=-） | type=DFL_FPGA_MAGIC nr=DFL_PORT_BASE + 3 size=0 | include/uapi/linux/fpga-dfl.h | AI 可经 ioctl 控制该设备 | 136:DFL_FPGA_PORT_DMA_MAP | DFL_FPGA_PORT_DMA_MAP |
| DFL_FPGA_PORT_DMA_UNMAP | ioctl（dir=-） | type=DFL_FPGA_MAGIC nr=DFL_PORT_BASE + 4 size=0 | include/uapi/linux/fpga-dfl.h | AI 可经 ioctl 控制该设备 | 152:DFL_FPGA_PORT_DMA_UNMAP | DFL_FPGA_PORT_DMA_UNMAP |
| DFL_FPGA_PORT_ERR_GET_IRQ_NUM | ioctl（dir=R） | type=DFL_FPGA_MAGIC nr=\ 					     DFL_PORT_BASE + 5 size=__u32 | include/uapi/linux/fpga-dfl.h | AI 可经 ioctl 控制该设备 | 175:DFL_FPGA_PORT_ERR_GET_IRQ_NUM | DFL_FPGA_PORT_ERR_GET_IRQ_NUM |
| DFL_FPGA_PORT_ERR_SET_IRQ | ioctl（dir=W） | type=DFL_FPGA_MAGIC nr=\ 					     DFL_PORT_BASE + 6 size=\ 					     struct dfl_fpga_irq_set | include/uapi/linux/fpga-dfl.h | AI 可经 ioctl 控制该设备 | 186:DFL_FPGA_PORT_ERR_SET_IRQ | DFL_FPGA_PORT_ERR_SET_IRQ |
| DFL_FPGA_PORT_UINT_GET_IRQ_NUM | ioctl（dir=R） | type=DFL_FPGA_MAGIC nr=\ 					     DFL_PORT_BASE + 7 size=__u32 | include/uapi/linux/fpga-dfl.h | AI 可经 ioctl 控制该设备 | 198:DFL_FPGA_PORT_UINT_GET_IRQ_NUM | DFL_FPGA_PORT_UINT_GET_IRQ_NUM |
| DFL_FPGA_PORT_UINT_SET_IRQ | ioctl（dir=W） | type=DFL_FPGA_MAGIC nr=\ 					     DFL_PORT_BASE + 8 size=\ 					     struct dfl_fpga_irq_set | include/uapi/linux/fpga-dfl.h | AI 可经 ioctl 控制该设备 | 209:DFL_FPGA_PORT_UINT_SET_IRQ | DFL_FPGA_PORT_UINT_SET_IRQ |
| DFL_FPGA_FME_PORT_PR | ioctl（dir=-） | type=DFL_FPGA_MAGIC nr=DFL_FME_BASE + 0 size=0 | include/uapi/linux/fpga-dfl.h | AI 可经 ioctl 控制该设备 | 236:DFL_FPGA_FME_PORT_PR | DFL_FPGA_FME_PORT_PR |
| DFL_FPGA_FME_PORT_RELEASE | ioctl（dir=W） | type=DFL_FPGA_MAGIC nr=DFL_FME_BASE + 1 size=int | include/uapi/linux/fpga-dfl.h | AI 可经 ioctl 控制该设备 | 245:DFL_FPGA_FME_PORT_RELEASE | DFL_FPGA_FME_PORT_RELEASE |
| DFL_FPGA_FME_PORT_ASSIGN | ioctl（dir=W） | type=DFL_FPGA_MAGIC nr=DFL_FME_BASE + 2 size=int | include/uapi/linux/fpga-dfl.h | AI 可经 ioctl 控制该设备 | 254:DFL_FPGA_FME_PORT_ASSIGN | DFL_FPGA_FME_PORT_ASSIGN |
| DFL_FPGA_FME_ERR_GET_IRQ_NUM | ioctl（dir=R） | type=DFL_FPGA_MAGIC nr=\ 					     DFL_FME_BASE + 3 size=__u32 | include/uapi/linux/fpga-dfl.h | AI 可经 ioctl 控制该设备 | 264:DFL_FPGA_FME_ERR_GET_IRQ_NUM | DFL_FPGA_FME_ERR_GET_IRQ_NUM |
| DFL_FPGA_FME_ERR_SET_IRQ | ioctl（dir=W） | type=DFL_FPGA_MAGIC nr=\ 					     DFL_FME_BASE + 4 size=\ 					     struct dfl_fpga_irq_set | include/uapi/linux/fpga-dfl.h | AI 可经 ioctl 控制该设备 | 275:DFL_FPGA_FME_ERR_SET_IRQ | DFL_FPGA_FME_ERR_SET_IRQ |
| FS_XFLAG_DAX | ioctl（dir=-） | type=0x12 nr=93 size=0 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 254:FS_XFLAG_DAX | FS_XFLAG_DAX |
| FS_XFLAG_COWEXTSIZE | ioctl（dir=-） | type=0x12 nr=93 size=0 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 255:FS_XFLAG_COWEXTSIZE | FS_XFLAG_COWEXTSIZE |
| FS_XFLAG_HASATTR | ioctl（dir=-） | type=0x12 nr=93 size=0 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 256:FS_XFLAG_HASATTR | FS_XFLAG_HASATTR |
| BLKROSET | ioctl（dir=-） | type=0x12 nr=93 size=0 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 261:BLKROSET | BLKROSET |
| BLKROGET | ioctl（dir=-） | type=0x12 nr=94 size=0 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 262:BLKROGET | BLKROGET |
| BLKRRPART | ioctl（dir=-） | type=0x12 nr=95 size=0 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 263:BLKRRPART | BLKRRPART |
| BLKGETSIZE | ioctl（dir=-） | type=0x12 nr=96 size=0 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 264:BLKGETSIZE | BLKGETSIZE |
| BLKFLSBUF | ioctl（dir=-） | type=0x12 nr=97 size=0 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 265:BLKFLSBUF | BLKFLSBUF |
| BLKRASET | ioctl（dir=-） | type=0x12 nr=98 size=0 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 266:BLKRASET | BLKRASET |
| BLKRAGET | ioctl（dir=-） | type=0x12 nr=99 size=0 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 267:BLKRAGET | BLKRAGET |
| BLKFRASET | ioctl（dir=-） | type=0x12 nr=100 size=0 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 268:BLKFRASET | BLKFRASET |
| BLKFRAGET | ioctl（dir=-） | type=0x12 nr=101 size=0 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 269:BLKFRAGET | BLKFRAGET |
| BLKSECTSET | ioctl（dir=-） | type=0x12 nr=102 size=0 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 270:BLKSECTSET | BLKSECTSET |
| BLKSECTGET | ioctl（dir=-） | type=0x12 nr=103 size=0 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 271:BLKSECTGET | BLKSECTGET |
| BLKSSZGET | ioctl（dir=-） | type=0x12 nr=104 size=0 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 272:BLKSSZGET | BLKSSZGET |
| BLKPG | ioctl（dir=-） | type=0x12 nr=105 size=0 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 274:BLKPG | BLKPG |
| BLKELVGET | ioctl（dir=R） | type=0x12 nr=106 size=size_t | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 278:BLKELVGET | BLKELVGET |
| BLKELVSET | ioctl（dir=W） | type=0x12 nr=107 size=size_t | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 279:BLKELVSET | BLKELVSET |
| BLKBSZGET | ioctl（dir=R） | type=0x12 nr=112 size=size_t | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 284:BLKBSZGET | BLKBSZGET |
| BLKBSZSET | ioctl（dir=W） | type=0x12 nr=113 size=size_t | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 285:BLKBSZSET | BLKBSZSET |
| BLKGETSIZE64 | ioctl（dir=R） | type=0x12 nr=114 size=size_t | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 286:BLKGETSIZE64 | BLKGETSIZE64 |
| BLKTRACESETUP | ioctl（dir=-） | type=0x12 nr=116 size=0 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 287:BLKTRACESETUP | BLKTRACESETUP |
| BLKTRACESTART | ioctl（dir=-） | type=0x12 nr=116 size=0 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 288:BLKTRACESTART | BLKTRACESTART |
| BLKTRACESTOP | ioctl（dir=-） | type=0x12 nr=117 size=0 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 289:BLKTRACESTOP | BLKTRACESTOP |
| BLKTRACETEARDOWN | ioctl（dir=-） | type=0x12 nr=118 size=0 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 290:BLKTRACETEARDOWN | BLKTRACETEARDOWN |
| BLKDISCARD | ioctl（dir=-） | type=0x12 nr=119 size=0 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 291:BLKDISCARD | BLKDISCARD |
| BLKIOMIN | ioctl（dir=-） | type=0x12 nr=120 size=0 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 292:BLKIOMIN | BLKIOMIN |
| BLKIOOPT | ioctl（dir=-） | type=0x12 nr=121 size=0 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 293:BLKIOOPT | BLKIOOPT |
| BLKALIGNOFF | ioctl（dir=-） | type=0x12 nr=122 size=0 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 294:BLKALIGNOFF | BLKALIGNOFF |
| BLKPBSZGET | ioctl（dir=-） | type=0x12 nr=123 size=0 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 295:BLKPBSZGET | BLKPBSZGET |
| BLKDISCARDZEROES | ioctl（dir=-） | type=0x12 nr=124 size=0 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 296:BLKDISCARDZEROES | BLKDISCARDZEROES |
| BLKSECDISCARD | ioctl（dir=-） | type=0x12 nr=125 size=0 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 297:BLKSECDISCARD | BLKSECDISCARD |
| BLKROTATIONAL | ioctl（dir=-） | type=0x12 nr=126 size=0 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 298:BLKROTATIONAL | BLKROTATIONAL |
| BLKZEROOUT | ioctl（dir=-） | type=0x12 nr=127 size=0 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 299:BLKZEROOUT | BLKZEROOUT |
| BLKGETDISKSEQ | ioctl（dir=R） | type=0x12 nr=128 size=__u64 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 300:BLKGETDISKSEQ | BLKGETDISKSEQ |
| BMAP_IOCTL | ioctl（dir=-） | type=0x00 nr=1 size=0 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 304:BMAP_IOCTL | BMAP_IOCTL |
| FIBMAP | ioctl（dir=-） | type=0x00 nr=1 size=0 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 305:FIBMAP | FIBMAP |
| FIGETBSZ | ioctl（dir=-） | type=0x00 nr=2 size=0 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 306:FIGETBSZ | FIGETBSZ |
| FIFREEZE | ioctl（dir=W） | type=0x94 nr=9 size=int | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 307:FIFREEZE | FIFREEZE |
| FITHAW | ioctl（dir=W） | type=0x94 nr=9 size=int | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 308:FITHAW | FITHAW |
| FITRIM | ioctl（dir=W） | type=0x94 nr=9 size=int | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 309:FITRIM | FITRIM |
| FICLONE | ioctl（dir=W） | type=0x94 nr=9 size=int | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 310:FICLONE | FICLONE |
| FICLONERANGE | ioctl（dir=W） | type=0x94 nr=13 size=struct file_clone_range | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 311:FICLONERANGE | FICLONERANGE |
| FIDEDUPERANGE | ioctl（dir=R） | type='f' nr=1 size=long | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 312:FIDEDUPERANGE | FIDEDUPERANGE |
| FSLABEL_MAX | ioctl（dir=R） | type='f' nr=1 size=long | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 314:FSLABEL_MAX | FSLABEL_MAX |
| FS_IOC_GETFLAGS | ioctl（dir=R） | type='f' nr=1 size=long | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 316:FS_IOC_GETFLAGS | FS_IOC_GETFLAGS |
| FS_IOC_SETFLAGS | ioctl（dir=W） | type='f' nr=2 size=long | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 317:FS_IOC_SETFLAGS | FS_IOC_SETFLAGS |
| FS_IOC_GETVERSION | ioctl（dir=R） | type='v' nr=1 size=long | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 318:FS_IOC_GETVERSION | FS_IOC_GETVERSION |
| FS_IOC_SETVERSION | ioctl（dir=W） | type='v' nr=2 size=long | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 319:FS_IOC_SETVERSION | FS_IOC_SETVERSION |
| FS_IOC_FIEMAP | ioctl（dir=R） | type='f' nr=1 size=int | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 320:FS_IOC_FIEMAP | FS_IOC_FIEMAP |
| FS_IOC32_GETFLAGS | ioctl（dir=R） | type='f' nr=1 size=int | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 321:FS_IOC32_GETFLAGS | FS_IOC32_GETFLAGS |
| FS_IOC32_SETFLAGS | ioctl（dir=W） | type='f' nr=2 size=int | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 322:FS_IOC32_SETFLAGS | FS_IOC32_SETFLAGS |
| FS_IOC32_GETVERSION | ioctl（dir=R） | type='v' nr=1 size=int | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 323:FS_IOC32_GETVERSION | FS_IOC32_GETVERSION |
| FS_IOC32_SETVERSION | ioctl（dir=W） | type='v' nr=2 size=int | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 324:FS_IOC32_SETVERSION | FS_IOC32_SETVERSION |
| FS_IOC_FSGETXATTR | ioctl（dir=R） | type='X' nr=31 size=struct fsxattr | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 325:FS_IOC_FSGETXATTR | FS_IOC_FSGETXATTR |
| FS_IOC_FSSETXATTR | ioctl（dir=W） | type='X' nr=32 size=struct fsxattr | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 326:FS_IOC_FSSETXATTR | FS_IOC_FSSETXATTR |
| FS_IOC_GETFSLABEL | ioctl（dir=R） | type=0x94 nr=49 size=char[FSLABEL_MAX] | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 327:FS_IOC_GETFSLABEL | FS_IOC_GETFSLABEL |
| FS_IOC_SETFSLABEL | ioctl（dir=W） | type=0x94 nr=50 size=char[FSLABEL_MAX] | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 328:FS_IOC_SETFSLABEL | FS_IOC_SETFSLABEL |
| FS_IOC_GETFSUUID | ioctl（dir=R） | type=0x15 nr=0 size=struct fsuuid2 | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 330:FS_IOC_GETFSUUID | FS_IOC_GETFSUUID |
| FS_IOC_GETFSSYSFSPATH | ioctl（dir=R） | type=0x15 nr=1 size=struct fs_sysfs_path | include/uapi/linux/fs.h | AI 可经 ioctl 控制该设备 | 335:FS_IOC_GETFSSYSFSPATH | FS_IOC_GETFSSYSFSPATH |
| FSCRYPT_KEY_STATUS_ABSENT | ioctl（dir=R） | type='f' nr=19 size=struct fscrypt_policy_v1 | include/uapi/linux/fscrypt.h | AI 可经 ioctl 控制该设备 | 153:FSCRYPT_KEY_STATUS_ABSENT | FSCRYPT_KEY_STATUS_ABSENT |
| FSCRYPT_KEY_STATUS_PRESENT | ioctl（dir=R） | type='f' nr=19 size=struct fscrypt_policy_v1 | include/uapi/linux/fscrypt.h | AI 可经 ioctl 控制该设备 | 154:FSCRYPT_KEY_STATUS_PRESENT | FSCRYPT_KEY_STATUS_PRESENT |
| FSCRYPT_KEY_STATUS_INCOMPLETELY_REMOVED | ioctl（dir=R） | type='f' nr=19 size=struct fscrypt_policy_v1 | include/uapi/linux/fscrypt.h | AI 可经 ioctl 控制该设备 | 155:FSCRYPT_KEY_STATUS_INCOMPLETELY_REMOVED | FSCRYPT_KEY_STATUS_INCOMPLETELY_REMOVED |
| FSCRYPT_KEY_STATUS_FLAG_ADDED_BY_SELF | ioctl（dir=R） | type='f' nr=19 size=struct fscrypt_policy_v1 | include/uapi/linux/fscrypt.h | AI 可经 ioctl 控制该设备 | 157:FSCRYPT_KEY_STATUS_FLAG_ADDED_BY_SELF | FSCRYPT_KEY_STATUS_FLAG_ADDED_BY_SELF |
| FS_IOC_SET_ENCRYPTION_POLICY | ioctl（dir=R） | type='f' nr=19 size=struct fscrypt_policy_v1 | include/uapi/linux/fscrypt.h | AI 可经 ioctl 控制该设备 | 163:FS_IOC_SET_ENCRYPTION_POLICY | FS_IOC_SET_ENCRYPTION_POLICY |
| FS_IOC_GET_ENCRYPTION_PWSALT | ioctl（dir=W） | type='f' nr=20 size=__u8[16] | include/uapi/linux/fscrypt.h | AI 可经 ioctl 控制该设备 | 164:FS_IOC_GET_ENCRYPTION_PWSALT | FS_IOC_GET_ENCRYPTION_PWSALT |
| FS_IOC_GET_ENCRYPTION_POLICY | ioctl（dir=W） | type='f' nr=21 size=struct fscrypt_policy_v1 | include/uapi/linux/fscrypt.h | AI 可经 ioctl 控制该设备 | 165:FS_IOC_GET_ENCRYPTION_POLICY | FS_IOC_GET_ENCRYPTION_POLICY |
| FS_IOC_ADD_ENCRYPTION_KEY | ioctl（dir=R） | type='f' nr=27 size=__u8[16] | include/uapi/linux/fscrypt.h | AI 可经 ioctl 控制该设备 | 167:FS_IOC_ADD_ENCRYPTION_KEY | FS_IOC_ADD_ENCRYPTION_KEY |
| FS_IOC_REMOVE_ENCRYPTION_KEY | ioctl（dir=R） | type='f' nr=27 size=__u8[16] | include/uapi/linux/fscrypt.h | AI 可经 ioctl 控制该设备 | 168:FS_IOC_REMOVE_ENCRYPTION_KEY | FS_IOC_REMOVE_ENCRYPTION_KEY |
| FS_IOC_REMOVE_ENCRYPTION_KEY_ALL_USERS | ioctl（dir=R） | type='f' nr=27 size=__u8[16] | include/uapi/linux/fscrypt.h | AI 可经 ioctl 控制该设备 | 169:FS_IOC_REMOVE_ENCRYPTION_KEY_ALL_USERS | FS_IOC_REMOVE_ENCRYPTION_KEY_ALL_USERS |
| FS_IOC_GET_ENCRYPTION_KEY_STATUS | ioctl（dir=R） | type='f' nr=27 size=__u8[16] | include/uapi/linux/fscrypt.h | AI 可经 ioctl 控制该设备 | 170:FS_IOC_GET_ENCRYPTION_KEY_STATUS | FS_IOC_GET_ENCRYPTION_KEY_STATUS |
| FS_IOC_GET_ENCRYPTION_NONCE | ioctl（dir=R） | type='f' nr=27 size=__u8[16] | include/uapi/linux/fscrypt.h | AI 可经 ioctl 控制该设备 | 171:FS_IOC_GET_ENCRYPTION_NONCE | FS_IOC_GET_ENCRYPTION_NONCE |
| SCOM_PIB_TIMEOUT | ioctl（dir=R） | type='s' nr=0x00 size=__u32 | include/uapi/linux/fsi.h | AI 可经 ioctl 控制该设备 | 41:SCOM_PIB_TIMEOUT | SCOM_PIB_TIMEOUT |
| SCOM_CHECK_SUPPORTED | ioctl（dir=R） | type='s' nr=0x00 size=__u32 | include/uapi/linux/fsi.h | AI 可经 ioctl 控制该设备 | 46:SCOM_CHECK_SUPPORTED | SCOM_CHECK_SUPPORTED |
| SCOM_CHECK_PROTECTED | ioctl（dir=R） | type='s' nr=0x00 size=__u32 | include/uapi/linux/fsi.h | AI 可经 ioctl 控制该设备 | 47:SCOM_CHECK_PROTECTED | SCOM_CHECK_PROTECTED |
| SCOM_RESET_INTF | ioctl（dir=R） | type='s' nr=0x00 size=__u32 | include/uapi/linux/fsi.h | AI 可经 ioctl 控制该设备 | 50:SCOM_RESET_INTF | SCOM_RESET_INTF |
| SCOM_RESET_PIB | ioctl（dir=R） | type='s' nr=0x00 size=__u32 | include/uapi/linux/fsi.h | AI 可经 ioctl 控制该设备 | 51:SCOM_RESET_PIB | SCOM_RESET_PIB |
| FSI_SCOM_CHECK | ioctl（dir=R） | type='s' nr=0x00 size=__u32 | include/uapi/linux/fsi.h | AI 可经 ioctl 控制该设备 | 53:FSI_SCOM_CHECK | FSI_SCOM_CHECK |
| FSI_SCOM_READ | ioctl（dir=W） | type='s' nr=0x03 size=__u32 | include/uapi/linux/fsi.h | AI 可经 ioctl 控制该设备 | 54:FSI_SCOM_READ | FSI_SCOM_READ |
| FSI_SCOM_WRITE | ioctl（dir=W） | type='s' nr=0x03 size=__u32 | include/uapi/linux/fsi.h | AI 可经 ioctl 控制该设备 | 55:FSI_SCOM_WRITE | FSI_SCOM_WRITE |
| FSI_SCOM_RESET | ioctl（dir=W） | type='s' nr=0x03 size=__u32 | include/uapi/linux/fsi.h | AI 可经 ioctl 控制该设备 | 56:FSI_SCOM_RESET | FSI_SCOM_RESET |
| FSI_SBEFIFO_CMD_TIMEOUT_SECONDS | ioctl（dir=W） | type='s' nr=0x01 size=__u32 | include/uapi/linux/fsi.h | AI 可经 ioctl 控制该设备 | 70:FSI_SBEFIFO_CMD_TIMEOUT_SECONDS | FSI_SBEFIFO_CMD_TIMEOUT_SECONDS |
| FSI_SBEFIFO_READ_TIMEOUT_SECONDS | ioctl（dir=W） | type='s' nr=0x00 size=__u32 | include/uapi/linux/fsi.h | AI 可经 ioctl 控制该设备 | 80:FSI_SBEFIFO_READ_TIMEOUT_SECONDS | FSI_SBEFIFO_READ_TIMEOUT_SECONDS |
| FS_VERITY_METADATA_TYPE_MERKLE_TREE | ioctl（dir=W） | type='f' nr=133 size=struct fsverity_enable_arg | include/uapi/linux/fsverity.h | AI 可经 ioctl 控制该设备 | 86:FS_VERITY_METADATA_TYPE_MERKLE_TREE | FS_VERITY_METADATA_TYPE_MERKLE_TREE |
| FS_VERITY_METADATA_TYPE_DESCRIPTOR | ioctl（dir=W） | type='f' nr=133 size=struct fsverity_enable_arg | include/uapi/linux/fsverity.h | AI 可经 ioctl 控制该设备 | 87:FS_VERITY_METADATA_TYPE_DESCRIPTOR | FS_VERITY_METADATA_TYPE_DESCRIPTOR |
| FS_VERITY_METADATA_TYPE_SIGNATURE | ioctl（dir=W） | type='f' nr=133 size=struct fsverity_enable_arg | include/uapi/linux/fsverity.h | AI 可经 ioctl 控制该设备 | 88:FS_VERITY_METADATA_TYPE_SIGNATURE | FS_VERITY_METADATA_TYPE_SIGNATURE |
| FS_IOC_ENABLE_VERITY | ioctl（dir=W） | type='f' nr=133 size=struct fsverity_enable_arg | include/uapi/linux/fsverity.h | AI 可经 ioctl 控制该设备 | 98:FS_IOC_ENABLE_VERITY | FS_IOC_ENABLE_VERITY |
| FUSE_DEV_IOC_MAGIC | ioctl（dir=R） | type=FUSE_DEV_IOC_MAGIC nr=0 size=uint32_t | include/uapi/linux/fuse.h | AI 可经 ioctl 控制该设备 | 1136:FUSE_DEV_IOC_MAGIC | FUSE_DEV_IOC_MAGIC |
| FUSE_DEV_IOC_CLONE | ioctl（dir=R） | type=FUSE_DEV_IOC_MAGIC nr=0 size=uint32_t | include/uapi/linux/fuse.h | AI 可经 ioctl 控制该设备 | 1137:FUSE_DEV_IOC_CLONE | FUSE_DEV_IOC_CLONE |
| FUSE_DEV_IOC_BACKING_OPEN | ioctl（dir=W） | type=FUSE_DEV_IOC_MAGIC nr=1 size=\ 					     struct fuse_backing_map | include/uapi/linux/fuse.h | AI 可经 ioctl 控制该设备 | 1138:FUSE_DEV_IOC_BACKING_OPEN | FUSE_DEV_IOC_BACKING_OPEN |
| FUSE_DEV_IOC_BACKING_CLOSE | ioctl（dir=W） | type=FUSE_DEV_IOC_MAGIC nr=2 size=uint32_t | include/uapi/linux/fuse.h | AI 可经 ioctl 控制该设备 | 1140:FUSE_DEV_IOC_BACKING_CLOSE | FUSE_DEV_IOC_BACKING_CLOSE |
| FUSE_DEV_IOC_SYNC_INIT | ioctl（dir=-） | type=FUSE_DEV_IOC_MAGIC nr=3 size=0 | include/uapi/linux/fuse.h | AI 可经 ioctl 控制该设备 | 1141:FUSE_DEV_IOC_SYNC_INIT | FUSE_DEV_IOC_SYNC_INIT |
| GPIO_GET_CHIPINFO_IOCTL | ioctl（dir=R） | type=0xB4 nr=0x01 size=struct gpiochip_info | include/uapi/linux/gpio.h | AI 可经 ioctl 控制该设备 | 508:GPIO_GET_CHIPINFO_IOCTL | GPIO_GET_CHIPINFO_IOCTL |
| GSMIOC_GETCONF | ioctl（dir=R） | type='G' nr=0 size=struct gsm_config | include/uapi/linux/gsmmux.h | AI 可经 ioctl 控制该设备 | 61:GSMIOC_GETCONF | GSMIOC_GETCONF |
| GSMIOC_SETCONF | ioctl（dir=W） | type='G' nr=1 size=struct gsm_config | include/uapi/linux/gsmmux.h | AI 可经 ioctl 控制该设备 | 62:GSMIOC_SETCONF | GSMIOC_SETCONF |
| GSMIOC_ENABLE_NET | ioctl（dir=W） | type='G' nr=2 size=struct gsm_netconfig | include/uapi/linux/gsmmux.h | AI 可经 ioctl 控制该设备 | 86:GSMIOC_ENABLE_NET | GSMIOC_ENABLE_NET |
| GSMIOC_DISABLE_NET | ioctl（dir=-） | type='G' nr=3 size=0 | include/uapi/linux/gsmmux.h | AI 可经 ioctl 控制该设备 | 87:GSMIOC_DISABLE_NET | GSMIOC_DISABLE_NET |
| GSMIOC_GETFIRST | ioctl（dir=R） | type='G' nr=4 size=__u32 | include/uapi/linux/gsmmux.h | AI 可经 ioctl 控制该设备 | 90:GSMIOC_GETFIRST | GSMIOC_GETFIRST |
| GSMIOC_GETCONF_EXT | ioctl（dir=R） | type='G' nr=5 size=struct gsm_config_ext | include/uapi/linux/gsmmux.h | AI 可经 ioctl 控制该设备 | 113:GSMIOC_GETCONF_EXT | GSMIOC_GETCONF_EXT |
| GSMIOC_SETCONF_EXT | ioctl（dir=W） | type='G' nr=6 size=struct gsm_config_ext | include/uapi/linux/gsmmux.h | AI 可经 ioctl 控制该设备 | 114:GSMIOC_SETCONF_EXT | GSMIOC_SETCONF_EXT |
| GSMIOC_GETCONF_DLCI | ioctl（dir=W） | type='G' nr=8 size=struct gsm_dlci_config | include/uapi/linux/gsmmux.h | AI 可经 ioctl 控制该设备 | 145:GSMIOC_GETCONF_DLCI | GSMIOC_GETCONF_DLCI |
| GSMIOC_SETCONF_DLCI | ioctl（dir=W） | type='G' nr=8 size=struct gsm_dlci_config | include/uapi/linux/gsmmux.h | AI 可经 ioctl 控制该设备 | 146:GSMIOC_SETCONF_DLCI | GSMIOC_SETCONF_DLCI |
| HID_FIELD_INDEX_NONE | ioctl（dir=R） | type='H' nr=0x01 size=int | include/uapi/linux/hiddev.h | AI 可经 ioctl 控制该设备 | 143:HID_FIELD_INDEX_NONE | HID_FIELD_INDEX_NONE |
| HID_VERSION | ioctl（dir=R） | type='H' nr=0x01 size=int | include/uapi/linux/hiddev.h | AI 可经 ioctl 控制该设备 | 149:HID_VERSION | HID_VERSION |
| HIDIOCGVERSION | ioctl（dir=R） | type='H' nr=0x01 size=int | include/uapi/linux/hiddev.h | AI 可经 ioctl 控制该设备 | 155:HIDIOCGVERSION | HIDIOCGVERSION |
| HIDIOCAPPLICATION | ioctl（dir=-） | type='H' nr=0x02 size=0 | include/uapi/linux/hiddev.h | AI 可经 ioctl 控制该设备 | 156:HIDIOCAPPLICATION | HIDIOCAPPLICATION |
| HIDIOCGDEVINFO | ioctl（dir=R） | type='H' nr=0x03 size=struct hiddev_devinfo | include/uapi/linux/hiddev.h | AI 可经 ioctl 控制该设备 | 157:HIDIOCGDEVINFO | HIDIOCGDEVINFO |
| HIDIOCGSTRING | ioctl（dir=R） | type='H' nr=0x04 size=struct hiddev_string_descriptor | include/uapi/linux/hiddev.h | AI 可经 ioctl 控制该设备 | 158:HIDIOCGSTRING | HIDIOCGSTRING |
| HIDIOCINITREPORT | ioctl（dir=-） | type='H' nr=0x05 size=0 | include/uapi/linux/hiddev.h | AI 可经 ioctl 控制该设备 | 159:HIDIOCINITREPORT | HIDIOCINITREPORT |
| HIDIOCGREPORT | ioctl（dir=W） | type='H' nr=0x07 size=struct hiddev_report_info | include/uapi/linux/hiddev.h | AI 可经 ioctl 控制该设备 | 161:HIDIOCGREPORT | HIDIOCGREPORT |
| HIDIOCSREPORT | ioctl（dir=W） | type='H' nr=0x08 size=struct hiddev_report_info | include/uapi/linux/hiddev.h | AI 可经 ioctl 控制该设备 | 162:HIDIOCSREPORT | HIDIOCSREPORT |
| HIDIOCGREPORTINFO | ioctl（dir=W） | type='H' nr=0x0C size=struct hiddev_usage_ref | include/uapi/linux/hiddev.h | AI 可经 ioctl 控制该设备 | 163:HIDIOCGREPORTINFO | HIDIOCGREPORTINFO |
| HIDIOCGFIELDINFO | ioctl（dir=W） | type='H' nr=0x0C size=struct hiddev_usage_ref | include/uapi/linux/hiddev.h | AI 可经 ioctl 控制该设备 | 164:HIDIOCGFIELDINFO | HIDIOCGFIELDINFO |
| HIDIOCGUSAGE | ioctl（dir=W） | type='H' nr=0x0C size=struct hiddev_usage_ref | include/uapi/linux/hiddev.h | AI 可经 ioctl 控制该设备 | 165:HIDIOCGUSAGE | HIDIOCGUSAGE |
| HIDIOCSUSAGE | ioctl（dir=W） | type='H' nr=0x0C size=struct hiddev_usage_ref | include/uapi/linux/hiddev.h | AI 可经 ioctl 控制该设备 | 166:HIDIOCSUSAGE | HIDIOCSUSAGE |
| HIDIOCGUCODE | ioctl（dir=R） | type='H' nr=0x0E size=int | include/uapi/linux/hiddev.h | AI 可经 ioctl 控制该设备 | 167:HIDIOCGUCODE | HIDIOCGUCODE |
| HIDIOCGFLAG | ioctl（dir=R） | type='H' nr=0x0E size=int | include/uapi/linux/hiddev.h | AI 可经 ioctl 控制该设备 | 168:HIDIOCGFLAG | HIDIOCGFLAG |
| HIDIOCSFLAG | ioctl（dir=W） | type='H' nr=0x0F size=int | include/uapi/linux/hiddev.h | AI 可经 ioctl 控制该设备 | 169:HIDIOCSFLAG | HIDIOCSFLAG |
| HIDIOCGCOLLECTIONINDEX | ioctl（dir=W） | type='H' nr=0x10 size=struct hiddev_usage_ref | include/uapi/linux/hiddev.h | AI 可经 ioctl 控制该设备 | 170:HIDIOCGCOLLECTIONINDEX | HIDIOCGCOLLECTIONINDEX |
| HIDIOCGCOLLECTIONINFO | ioctl（dir=-） | type=_IOC_READ nr='H' size=0x12 | include/uapi/linux/hiddev.h | AI 可经 ioctl 控制该设备 | 171:HIDIOCGCOLLECTIONINFO | HIDIOCGCOLLECTIONINFO |
| HIDIOCGUSAGES | ioctl（dir=W） | type='H' nr=0x14 size=struct hiddev_usage_ref_multi | include/uapi/linux/hiddev.h | AI 可经 ioctl 控制该设备 | 175:HIDIOCGUSAGES | HIDIOCGUSAGES |
| HIDIOCSUSAGES | ioctl（dir=W） | type='H' nr=0x14 size=struct hiddev_usage_ref_multi | include/uapi/linux/hiddev.h | AI 可经 ioctl 控制该设备 | 176:HIDIOCSUSAGES | HIDIOCSUSAGES |
| _UAPI_HIDRAW_H | ioctl（dir=R） | type='H' nr=0x01 size=int | include/uapi/linux/hidraw.h | AI 可经 ioctl 控制该设备 | 15:_UAPI_HIDRAW_H | _UAPI_HIDRAW_H |
| HIDIOCGRDESCSIZE | ioctl（dir=R） | type='H' nr=0x01 size=int | include/uapi/linux/hidraw.h | AI 可经 ioctl 控制该设备 | 34:HIDIOCGRDESCSIZE | HIDIOCGRDESCSIZE |
| HIDIOCGRDESC | ioctl（dir=R） | type='H' nr=0x02 size=struct hidraw_report_descriptor | include/uapi/linux/hidraw.h | AI 可经 ioctl 控制该设备 | 35:HIDIOCGRDESC | HIDIOCGRDESC |
| HIDIOCGRAWINFO | ioctl（dir=R） | type='H' nr=0x03 size=struct hidraw_devinfo | include/uapi/linux/hidraw.h | AI 可经 ioctl 控制该设备 | 36:HIDIOCGRAWINFO | HIDIOCGRAWINFO |
| HIDIOCREVOKE | ioctl（dir=W） | type='H' nr=0x0D size=int | include/uapi/linux/hidraw.h | AI 可经 ioctl 控制该设备 | 49:HIDIOCREVOKE | HIDIOCREVOKE |
| _UAPI__HPET__ | ioctl（dir=-） | type='h' nr=0x01 size=0 | include/uapi/linux/hpet.h | AI 可经 ioctl 控制该设备 | 3:_UAPI__HPET__ | _UAPI__HPET__ |
| HPET_INFO_PERIODIC | ioctl（dir=-） | type='h' nr=0x01 size=0 | include/uapi/linux/hpet.h | AI 可经 ioctl 控制该设备 | 15:HPET_INFO_PERIODIC | HPET_INFO_PERIODIC |
| HPET_IE_ON | ioctl（dir=-） | type='h' nr=0x01 size=0 | include/uapi/linux/hpet.h | AI 可经 ioctl 控制该设备 | 17:HPET_IE_ON | HPET_IE_ON |
| HPET_IE_OFF | ioctl（dir=-） | type='h' nr=0x02 size=0 | include/uapi/linux/hpet.h | AI 可经 ioctl 控制该设备 | 18:HPET_IE_OFF | HPET_IE_OFF |
| HPET_INFO | ioctl（dir=R） | type='h' nr=0x03 size=struct hpet_info | include/uapi/linux/hpet.h | AI 可经 ioctl 控制该设备 | 19:HPET_INFO | HPET_INFO |
| HPET_EPI | ioctl（dir=-） | type='h' nr=0x04 size=0 | include/uapi/linux/hpet.h | AI 可经 ioctl 控制该设备 | 20:HPET_EPI | HPET_EPI |
| HPET_DPI | ioctl（dir=-） | type='h' nr=0x05 size=0 | include/uapi/linux/hpet.h | AI 可经 ioctl 控制该设备 | 21:HPET_DPI | HPET_DPI |
| HPET_IRQFREQ | ioctl（dir=W） | type='h' nr=0x6 size=unsigned long | include/uapi/linux/hpet.h | AI 可经 ioctl 控制该设备 | 22:HPET_IRQFREQ | HPET_IRQFREQ |
| _I2O_DEV_H | ioctl（dir=R） | type=I2O_MAGIC_NUMBER nr=0 size=__u8[MAX_I2O_CONTROLLERS] | include/uapi/linux/i2o-dev.h | AI 可经 ioctl 控制该设备 | 22:_I2O_DEV_H | _I2O_DEV_H |
| MAX_I2O_CONTROLLERS | ioctl（dir=R） | type=I2O_MAGIC_NUMBER nr=0 size=__u8[MAX_I2O_CONTROLLERS] | include/uapi/linux/i2o-dev.h | AI 可经 ioctl 控制该设备 | 25:MAX_I2O_CONTROLLERS | MAX_I2O_CONTROLLERS |
| I2O_MAGIC_NUMBER | ioctl（dir=R） | type=I2O_MAGIC_NUMBER nr=0 size=__u8[MAX_I2O_CONTROLLERS] | include/uapi/linux/i2o-dev.h | AI 可经 ioctl 控制该设备 | 33:I2O_MAGIC_NUMBER | I2O_MAGIC_NUMBER |
| I2OGETIOPS | ioctl（dir=R） | type=I2O_MAGIC_NUMBER nr=0 size=__u8[MAX_I2O_CONTROLLERS] | include/uapi/linux/i2o-dev.h | AI 可经 ioctl 控制该设备 | 34:I2OGETIOPS | I2OGETIOPS |
| I2OPARMSET | ioctl（dir=R） | type=I2O_MAGIC_NUMBER nr=8 size=__u32 | include/uapi/linux/i2o-dev.h | AI 可经 ioctl 控制该设备 | 37:I2OPARMSET | I2OPARMSET |
| I2OPARMGET | ioctl（dir=R） | type=I2O_MAGIC_NUMBER nr=8 size=__u32 | include/uapi/linux/i2o-dev.h | AI 可经 ioctl 控制该设备 | 38:I2OPARMGET | I2OPARMGET |
| I2OSWDL | ioctl（dir=R） | type=I2O_MAGIC_NUMBER nr=8 size=__u32 | include/uapi/linux/i2o-dev.h | AI 可经 ioctl 控制该设备 | 39:I2OSWDL | I2OSWDL |
| I2OSWUL | ioctl（dir=R） | type=I2O_MAGIC_NUMBER nr=8 size=__u32 | include/uapi/linux/i2o-dev.h | AI 可经 ioctl 控制该设备 | 40:I2OSWUL | I2OSWUL |
| I2OSWDEL | ioctl（dir=R） | type=I2O_MAGIC_NUMBER nr=8 size=__u32 | include/uapi/linux/i2o-dev.h | AI 可经 ioctl 控制该设备 | 41:I2OSWDEL | I2OSWDEL |
| I2OVALIDATE | ioctl（dir=R） | type=I2O_MAGIC_NUMBER nr=8 size=__u32 | include/uapi/linux/i2o-dev.h | AI 可经 ioctl 控制该设备 | 42:I2OVALIDATE | I2OVALIDATE |
| I2OHTML | ioctl（dir=W） | type=I2O_MAGIC_NUMBER nr=10 size=struct i2o_evt_id | include/uapi/linux/i2o-dev.h | AI 可经 ioctl 控制该设备 | 43:I2OHTML | I2OHTML |
| I2OEVTREG | ioctl（dir=W） | type=I2O_MAGIC_NUMBER nr=10 size=struct i2o_evt_id | include/uapi/linux/i2o-dev.h | AI 可经 ioctl 控制该设备 | 44:I2OEVTREG | I2OEVTREG |
| I2OEVTGET | ioctl（dir=R） | type=I2O_MAGIC_NUMBER nr=11 size=struct i2o_evt_info | include/uapi/linux/i2o-dev.h | AI 可经 ioctl 控制该设备 | 45:I2OEVTGET | I2OEVTGET |
| I2OPASSTHRU | ioctl（dir=R） | type=I2O_MAGIC_NUMBER nr=12 size=struct i2o_cmd_passthru | include/uapi/linux/i2o-dev.h | AI 可经 ioctl 控制该设备 | 46:I2OPASSTHRU | I2OPASSTHRU |
| I2OPASSTHRU32 | ioctl（dir=R） | type=I2O_MAGIC_NUMBER nr=12 size=struct i2o_cmd_passthru32 | include/uapi/linux/i2o-dev.h | AI 可经 ioctl 控制该设备 | 47:I2OPASSTHRU32 | I2OPASSTHRU32 |
| PPPOEIOCSFWD | ioctl（dir=W） | type=0xB1 nr=0 size=size_t | include/uapi/linux/if_pppox.h | AI 可经 ioctl 控制该设备 | 112:PPPOEIOCSFWD | PPPOEIOCSFWD |
| PPPOEIOCDFWD | ioctl（dir=-） | type=0xB1 nr=1 size=0 | include/uapi/linux/if_pppox.h | AI 可经 ioctl 控制该设备 | 113:PPPOEIOCDFWD | PPPOEIOCDFWD |
| _UAPI__IF_TUN_H | ioctl（dir=W） | type='T' nr=200 size=int | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 18:_UAPI__IF_TUN_H | _UAPI__IF_TUN_H |
| TUN_READQ_SIZE | ioctl（dir=W） | type='T' nr=200 size=int | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 25:TUN_READQ_SIZE | TUN_READQ_SIZE |
| TUN_TUN_DEV | ioctl（dir=W） | type='T' nr=200 size=int | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 27:TUN_TUN_DEV | TUN_TUN_DEV |
| TUN_TAP_DEV | ioctl（dir=W） | type='T' nr=200 size=int | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 28:TUN_TAP_DEV | TUN_TAP_DEV |
| TUN_TYPE_MASK | ioctl（dir=W） | type='T' nr=200 size=int | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 29:TUN_TYPE_MASK | TUN_TYPE_MASK |
| TUNSETNOCSUM | ioctl（dir=W） | type='T' nr=200 size=int | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 32:TUNSETNOCSUM | TUNSETNOCSUM |
| TUNSETDEBUG | ioctl（dir=W） | type='T' nr=201 size=int | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 33:TUNSETDEBUG | TUNSETDEBUG |
| TUNSETIFF | ioctl（dir=W） | type='T' nr=202 size=int | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 34:TUNSETIFF | TUNSETIFF |
| TUNSETPERSIST | ioctl（dir=W） | type='T' nr=203 size=int | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 35:TUNSETPERSIST | TUNSETPERSIST |
| TUNSETOWNER | ioctl（dir=W） | type='T' nr=204 size=int | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 36:TUNSETOWNER | TUNSETOWNER |
| TUNSETLINK | ioctl（dir=W） | type='T' nr=205 size=int | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 37:TUNSETLINK | TUNSETLINK |
| TUNSETGROUP | ioctl（dir=W） | type='T' nr=206 size=int | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 38:TUNSETGROUP | TUNSETGROUP |
| TUNGETFEATURES | ioctl（dir=R） | type='T' nr=207 size=unsigned int | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 39:TUNGETFEATURES | TUNGETFEATURES |
| TUNSETOFFLOAD | ioctl（dir=W） | type='T' nr=208 size=unsigned int | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 40:TUNSETOFFLOAD | TUNSETOFFLOAD |
| TUNSETTXFILTER | ioctl（dir=W） | type='T' nr=209 size=unsigned int | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 41:TUNSETTXFILTER | TUNSETTXFILTER |
| TUNGETIFF | ioctl（dir=R） | type='T' nr=210 size=unsigned int | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 42:TUNGETIFF | TUNGETIFF |
| TUNGETSNDBUF | ioctl（dir=R） | type='T' nr=211 size=int | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 43:TUNGETSNDBUF | TUNGETSNDBUF |
| TUNSETSNDBUF | ioctl（dir=W） | type='T' nr=212 size=int | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 44:TUNSETSNDBUF | TUNSETSNDBUF |
| TUNATTACHFILTER | ioctl（dir=W） | type='T' nr=213 size=struct sock_fprog | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 45:TUNATTACHFILTER | TUNATTACHFILTER |
| TUNDETACHFILTER | ioctl（dir=W） | type='T' nr=214 size=struct sock_fprog | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 46:TUNDETACHFILTER | TUNDETACHFILTER |
| TUNGETVNETHDRSZ | ioctl（dir=R） | type='T' nr=215 size=int | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 47:TUNGETVNETHDRSZ | TUNGETVNETHDRSZ |
| TUNSETVNETHDRSZ | ioctl（dir=W） | type='T' nr=216 size=int | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 48:TUNSETVNETHDRSZ | TUNSETVNETHDRSZ |
| TUNSETQUEUE | ioctl（dir=W） | type='T' nr=217 size=int | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 49:TUNSETQUEUE | TUNSETQUEUE |
| TUNSETIFINDEX | ioctl（dir=W） | type='T' nr=218 size=unsigned int | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 50:TUNSETIFINDEX | TUNSETIFINDEX |
| TUNGETFILTER | ioctl（dir=R） | type='T' nr=219 size=struct sock_fprog | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 51:TUNGETFILTER | TUNGETFILTER |
| TUNSETVNETLE | ioctl（dir=W） | type='T' nr=220 size=int | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 52:TUNSETVNETLE | TUNSETVNETLE |
| TUNGETVNETLE | ioctl（dir=R） | type='T' nr=221 size=int | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 53:TUNGETVNETLE | TUNGETVNETLE |
| TUNSETVNETBE | ioctl（dir=W） | type='T' nr=222 size=int | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 58:TUNSETVNETBE | TUNSETVNETBE |
| TUNGETVNETBE | ioctl（dir=R） | type='T' nr=223 size=int | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 59:TUNGETVNETBE | TUNGETVNETBE |
| TUNSETSTEERINGEBPF | ioctl（dir=R） | type='T' nr=224 size=int | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 60:TUNSETSTEERINGEBPF | TUNSETSTEERINGEBPF |
| TUNSETFILTEREBPF | ioctl（dir=R） | type='T' nr=225 size=int | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 61:TUNSETFILTEREBPF | TUNSETFILTEREBPF |
| TUNSETCARRIER | ioctl（dir=W） | type='T' nr=226 size=int | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 62:TUNSETCARRIER | TUNSETCARRIER |
| TUNGETDEVNETNS | ioctl（dir=-） | type='T' nr=227 size=0 | include/uapi/linux/if_tun.h | AI 可经 ioctl 控制该设备 | 63:TUNGETDEVNETNS | TUNGETDEVNETNS |
| IN_CLOEXEC | ioctl（dir=W） | type='I' nr=0 size=__s32 | include/uapi/linux/inotify.h | AI 可经 ioctl 控制该设备 | 72:IN_CLOEXEC | IN_CLOEXEC |
| IN_NONBLOCK | ioctl（dir=W） | type='I' nr=0 size=__s32 | include/uapi/linux/inotify.h | AI 可经 ioctl 控制该设备 | 73:IN_NONBLOCK | IN_NONBLOCK |
| INOTIFY_IOC_SETNEXTWD | ioctl（dir=W） | type='I' nr=0 size=__s32 | include/uapi/linux/inotify.h | AI 可经 ioctl 控制该设备 | 82:INOTIFY_IOC_SETNEXTWD | INOTIFY_IOC_SETNEXTWD |
| INPUT_KEYMAP_BY_INDEX | ioctl（dir=R） | type='E' nr=0x01 size=int | include/uapi/linux/input.h | AI 可经 ioctl 控制该设备 | 118:INPUT_KEYMAP_BY_INDEX | INPUT_KEYMAP_BY_INDEX |
| EVIOCGVERSION | ioctl（dir=R） | type='E' nr=0x01 size=int | include/uapi/linux/input.h | AI 可经 ioctl 控制该设备 | 132:EVIOCGVERSION | EVIOCGVERSION |
| EVIOCGID | ioctl（dir=R） | type='E' nr=0x02 size=struct input_id | include/uapi/linux/input.h | AI 可经 ioctl 控制该设备 | 133:EVIOCGID | EVIOCGID |
| EVIOCGREP | ioctl（dir=R） | type='E' nr=0x03 size=unsigned int[2] | include/uapi/linux/input.h | AI 可经 ioctl 控制该设备 | 134:EVIOCGREP | EVIOCGREP |
| EVIOCSREP | ioctl（dir=W） | type='E' nr=0x03 size=unsigned int[2] | include/uapi/linux/input.h | AI 可经 ioctl 控制该设备 | 135:EVIOCSREP | EVIOCSREP |
| EVIOCGKEYCODE | ioctl（dir=R） | type='E' nr=0x04 size=unsigned int[2] | include/uapi/linux/input.h | AI 可经 ioctl 控制该设备 | 137:EVIOCGKEYCODE | EVIOCGKEYCODE |
| EVIOCGKEYCODE_V2 | ioctl（dir=R） | type='E' nr=0x04 size=struct input_keymap_entry | include/uapi/linux/input.h | AI 可经 ioctl 控制该设备 | 138:EVIOCGKEYCODE_V2 | EVIOCGKEYCODE_V2 |
| EVIOCSKEYCODE | ioctl（dir=W） | type='E' nr=0x04 size=unsigned int[2] | include/uapi/linux/input.h | AI 可经 ioctl 控制该设备 | 139:EVIOCSKEYCODE | EVIOCSKEYCODE |
| EVIOCSKEYCODE_V2 | ioctl（dir=W） | type='E' nr=0x04 size=struct input_keymap_entry | include/uapi/linux/input.h | AI 可经 ioctl 控制该设备 | 140:EVIOCSKEYCODE_V2 | EVIOCSKEYCODE_V2 |
| EVIOCSFF | ioctl（dir=W） | type='E' nr=0x80 size=struct ff_effect | include/uapi/linux/input.h | AI 可经 ioctl 控制该设备 | 182:EVIOCSFF | EVIOCSFF |
| EVIOCRMFF | ioctl（dir=W） | type='E' nr=0x81 size=int | include/uapi/linux/input.h | AI 可经 ioctl 控制该设备 | 183:EVIOCRMFF | EVIOCRMFF |
| EVIOCGEFFECTS | ioctl（dir=R） | type='E' nr=0x84 size=int | include/uapi/linux/input.h | AI 可经 ioctl 控制该设备 | 184:EVIOCGEFFECTS | EVIOCGEFFECTS |
| EVIOCGRAB | ioctl（dir=W） | type='E' nr=0x90 size=int | include/uapi/linux/input.h | AI 可经 ioctl 控制该设备 | 186:EVIOCGRAB | EVIOCGRAB |
| EVIOCREVOKE | ioctl（dir=W） | type='E' nr=0x91 size=int | include/uapi/linux/input.h | AI 可经 ioctl 控制该设备 | 187:EVIOCREVOKE | EVIOCREVOKE |
| EVIOCGMASK | ioctl（dir=R） | type='E' nr=0x92 size=struct input_mask | include/uapi/linux/input.h | AI 可经 ioctl 控制该设备 | 218:EVIOCGMASK | EVIOCGMASK |
| EVIOCSMASK | ioctl（dir=W） | type='E' nr=0x93 size=struct input_mask | include/uapi/linux/input.h | AI 可经 ioctl 控制该设备 | 241:EVIOCSMASK | EVIOCSMASK |
| EVIOCSCLOCKID | ioctl（dir=W） | type='E' nr=0xa0 size=int | include/uapi/linux/input.h | AI 可经 ioctl 控制该设备 | 243:EVIOCSCLOCKID | EVIOCSCLOCKID |
| IOMMU_DESTROY | ioctl（dir=-） | type=IOMMUFD_TYPE nr=IOMMUFD_CMD_DESTROY size=0 | include/uapi/linux/iommufd.h | AI 可经 ioctl 控制该设备 | 73:IOMMU_DESTROY | IOMMU_DESTROY |
| IOMMU_IOAS_ALLOC | ioctl（dir=-） | type=IOMMUFD_TYPE nr=IOMMUFD_CMD_IOAS_ALLOC size=0 | include/uapi/linux/iommufd.h | AI 可经 ioctl 控制该设备 | 89:IOMMU_IOAS_ALLOC | IOMMU_IOAS_ALLOC |
| IOMMU_IOAS_IOVA_RANGES | ioctl（dir=-） | type=IOMMUFD_TYPE nr=IOMMUFD_CMD_IOAS_IOVA_RANGES size=0 | include/uapi/linux/iommufd.h | AI 可经 ioctl 控制该设备 | 145:IOMMU_IOAS_IOVA_RANGES | IOMMU_IOAS_IOVA_RANGES |
| IOMMU_IOAS_ALLOW_IOVAS | ioctl（dir=-） | type=IOMMUFD_TYPE nr=IOMMUFD_CMD_IOAS_ALLOW_IOVAS size=0 | include/uapi/linux/iommufd.h | AI 可经 ioctl 控制该设备 | 177:IOMMU_IOAS_ALLOW_IOVAS | IOMMU_IOAS_ALLOW_IOVAS |
| IOMMU_IOAS_MAP | ioctl（dir=-） | type=IOMMUFD_TYPE nr=IOMMUFD_CMD_IOAS_MAP size=0 | include/uapi/linux/iommufd.h | AI 可经 ioctl 控制该设备 | 220:IOMMU_IOAS_MAP | IOMMU_IOAS_MAP |
| IOMMU_IOAS_MAP_FILE | ioctl（dir=-） | type=IOMMUFD_TYPE nr=IOMMUFD_CMD_IOAS_MAP_FILE size=0 | include/uapi/linux/iommufd.h | AI 可经 ioctl 控制该设备 | 244:IOMMU_IOAS_MAP_FILE | IOMMU_IOAS_MAP_FILE |
| IOMMU_IOAS_COPY | ioctl（dir=-） | type=IOMMUFD_TYPE nr=IOMMUFD_CMD_IOAS_COPY size=0 | include/uapi/linux/iommufd.h | AI 可经 ioctl 控制该设备 | 275:IOMMU_IOAS_COPY | IOMMU_IOAS_COPY |
| IOMMU_IOAS_UNMAP | ioctl（dir=-） | type=IOMMUFD_TYPE nr=IOMMUFD_CMD_IOAS_UNMAP size=0 | include/uapi/linux/iommufd.h | AI 可经 ioctl 控制该设备 | 295:IOMMU_IOAS_UNMAP | IOMMU_IOAS_UNMAP |
| IOMMU_OPTION | ioctl（dir=-） | type=IOMMUFD_TYPE nr=IOMMUFD_CMD_OPTION size=0 | include/uapi/linux/iommufd.h | AI 可经 ioctl 控制该设备 | 347:IOMMU_OPTION | IOMMU_OPTION |
| IOMMU_VFIO_IOAS | ioctl（dir=-） | type=IOMMUFD_TYPE nr=IOMMUFD_CMD_VFIO_IOAS size=0 | include/uapi/linux/iommufd.h | AI 可经 ioctl 控制该设备 | 382:IOMMU_VFIO_IOAS | IOMMU_VFIO_IOAS |
| IOMMU_HWPT_ALLOC | ioctl（dir=-） | type=IOMMUFD_TYPE nr=IOMMUFD_CMD_HWPT_ALLOC size=0 | include/uapi/linux/iommufd.h | AI 可经 ioctl 控制该设备 | 519:IOMMU_HWPT_ALLOC | IOMMU_HWPT_ALLOC |
| IOMMU_GET_HW_INFO | ioctl（dir=-） | type=IOMMUFD_TYPE nr=IOMMUFD_CMD_GET_HW_INFO size=0 | include/uapi/linux/iommufd.h | AI 可经 ioctl 控制该设备 | 717:IOMMU_GET_HW_INFO | IOMMU_GET_HW_INFO |
| IOMMU_HWPT_SET_DIRTY_TRACKING | ioctl（dir=-） | type=IOMMUFD_TYPE nr=\ 					  IOMMUFD_CMD_HWPT_SET_DIRTY_TRACKING size=0 | include/uapi/linux/iommufd.h | AI 可经 ioctl 控制该设备 | 743:IOMMU_HWPT_SET_DIRTY_TRACKING | IOMMU_HWPT_SET_DIRTY_TRACKING |
| IOMMU_HWPT_GET_DIRTY_BITMAP | ioctl（dir=-） | type=IOMMUFD_TYPE nr=\ 					IOMMUFD_CMD_HWPT_GET_DIRTY_BITMAP size=0 | include/uapi/linux/iommufd.h | AI 可经 ioctl 控制该设备 | 789:IOMMU_HWPT_GET_DIRTY_BITMAP | IOMMU_HWPT_GET_DIRTY_BITMAP |
| IOMMU_HWPT_INVALIDATE | ioctl（dir=-） | type=IOMMUFD_TYPE nr=IOMMUFD_CMD_HWPT_INVALIDATE size=0 | include/uapi/linux/iommufd.h | AI 可经 ioctl 控制该设备 | 896:IOMMU_HWPT_INVALIDATE | IOMMU_HWPT_INVALIDATE |
| IOMMU_FAULT_QUEUE_ALLOC | ioctl（dir=-） | type=IOMMUFD_TYPE nr=IOMMUFD_CMD_FAULT_QUEUE_ALLOC size=0 | include/uapi/linux/iommufd.h | AI 可经 ioctl 控制该设备 | 994:IOMMU_FAULT_QUEUE_ALLOC | IOMMU_FAULT_QUEUE_ALLOC |
| IOMMU_VIOMMU_ALLOC | ioctl（dir=-） | type=IOMMUFD_TYPE nr=IOMMUFD_CMD_VIOMMU_ALLOC size=0 | include/uapi/linux/iommufd.h | AI 可经 ioctl 控制该设备 | 1065:IOMMU_VIOMMU_ALLOC | IOMMU_VIOMMU_ALLOC |
| IOMMU_VDEVICE_ALLOC | ioctl（dir=-） | type=IOMMUFD_TYPE nr=IOMMUFD_CMD_VDEVICE_ALLOC size=0 | include/uapi/linux/iommufd.h | AI 可经 ioctl 控制该设备 | 1091:IOMMU_VDEVICE_ALLOC | IOMMU_VDEVICE_ALLOC |
| IOMMU_IOAS_CHANGE_PROCESS | ioctl（dir=-） | type=IOMMUFD_TYPE nr=IOMMUFD_CMD_IOAS_CHANGE_PROCESS size=0 | include/uapi/linux/iommufd.h | AI 可经 ioctl 控制该设备 | 1111:IOMMU_IOAS_CHANGE_PROCESS | IOMMU_IOAS_CHANGE_PROCESS |
| IOMMU_VEVENTQ_ALLOC | ioctl（dir=-） | type=IOMMUFD_TYPE nr=IOMMUFD_CMD_VEVENTQ_ALLOC size=0 | include/uapi/linux/iommufd.h | AI 可经 ioctl 控制该设备 | 1239:IOMMU_VEVENTQ_ALLOC | IOMMU_VEVENTQ_ALLOC |
| IOMMU_HW_QUEUE_ALLOC | ioctl（dir=-） | type=IOMMUFD_TYPE nr=IOMMUFD_CMD_HW_QUEUE_ALLOC size=0 | include/uapi/linux/iommufd.h | AI 可经 ioctl 控制该设备 | 1296:IOMMU_HW_QUEUE_ALLOC | IOMMU_HW_QUEUE_ALLOC |
| IPMICTL_SEND_COMMAND | ioctl（dir=R） | type=IPMI_IOC_MAGIC nr=13 size=\ 					     struct ipmi_req | include/uapi/linux/ipmi.h | AI 可经 ioctl 控制该设备 | 267:IPMICTL_SEND_COMMAND | IPMICTL_SEND_COMMAND |
| IPMICTL_SEND_COMMAND_SETTIME | ioctl（dir=R） | type=IPMI_IOC_MAGIC nr=21 size=\ 					     struct ipmi_req_settime | include/uapi/linux/ipmi.h | AI 可经 ioctl 控制该设备 | 289:IPMICTL_SEND_COMMAND_SETTIME | IPMICTL_SEND_COMMAND_SETTIME |
| IPMICTL_REGISTER_FOR_CMD | ioctl（dir=R） | type=IPMI_IOC_MAGIC nr=14 size=\ 					     struct ipmi_cmdspec | include/uapi/linux/ipmi.h | AI 可经 ioctl 控制该设备 | 350:IPMICTL_REGISTER_FOR_CMD | IPMICTL_REGISTER_FOR_CMD |
| IPMICTL_UNREGISTER_FOR_CMD | ioctl（dir=R） | type=IPMI_IOC_MAGIC nr=15 size=\ 					     struct ipmi_cmdspec | include/uapi/linux/ipmi.h | AI 可经 ioctl 控制该设备 | 357:IPMICTL_UNREGISTER_FOR_CMD | IPMICTL_UNREGISTER_FOR_CMD |
| IPMICTL_REGISTER_FOR_CMD_CHANS | ioctl（dir=R） | type=IPMI_IOC_MAGIC nr=28 size=\ 					     struct ipmi_cmdspec_chans | include/uapi/linux/ipmi.h | AI 可经 ioctl 控制该设备 | 379:IPMICTL_REGISTER_FOR_CMD_CHANS | IPMICTL_REGISTER_FOR_CMD_CHANS |
| IPMICTL_UNREGISTER_FOR_CMD_CHANS | ioctl（dir=R） | type=IPMI_IOC_MAGIC nr=29 size=\ 					     struct ipmi_cmdspec_chans | include/uapi/linux/ipmi.h | AI 可经 ioctl 控制该设备 | 386:IPMICTL_UNREGISTER_FOR_CMD_CHANS | IPMICTL_UNREGISTER_FOR_CMD_CHANS |
| IPMICTL_SET_GETS_EVENTS_CMD | ioctl（dir=R） | type=IPMI_IOC_MAGIC nr=16 size=int | include/uapi/linux/ipmi.h | AI 可经 ioctl 控制该设备 | 395:IPMICTL_SET_GETS_EVENTS_CMD | IPMICTL_SET_GETS_EVENTS_CMD |
| IPMICTL_SET_MY_CHANNEL_ADDRESS_CMD | ioctl（dir=R） | type=IPMI_IOC_MAGIC nr=24 size=struct ipmi_channel_lun_address_set | include/uapi/linux/ipmi.h | AI 可经 ioctl 控制该设备 | 409:IPMICTL_SET_MY_CHANNEL_ADDRESS_CMD | IPMICTL_SET_MY_CHANNEL_ADDRESS_CMD |
| IPMICTL_GET_MY_CHANNEL_ADDRESS_CMD | ioctl（dir=R） | type=IPMI_IOC_MAGIC nr=25 size=struct ipmi_channel_lun_address_set | include/uapi/linux/ipmi.h | AI 可经 ioctl 控制该设备 | 411:IPMICTL_GET_MY_CHANNEL_ADDRESS_CMD | IPMICTL_GET_MY_CHANNEL_ADDRESS_CMD |
| IPMICTL_SET_MY_CHANNEL_LUN_CMD | ioctl（dir=R） | type=IPMI_IOC_MAGIC nr=26 size=struct ipmi_channel_lun_address_set | include/uapi/linux/ipmi.h | AI 可经 ioctl 控制该设备 | 413:IPMICTL_SET_MY_CHANNEL_LUN_CMD | IPMICTL_SET_MY_CHANNEL_LUN_CMD |
| IPMICTL_GET_MY_CHANNEL_LUN_CMD | ioctl（dir=R） | type=IPMI_IOC_MAGIC nr=27 size=struct ipmi_channel_lun_address_set | include/uapi/linux/ipmi.h | AI 可经 ioctl 控制该设备 | 415:IPMICTL_GET_MY_CHANNEL_LUN_CMD | IPMICTL_GET_MY_CHANNEL_LUN_CMD |
| IPMICTL_SET_MY_ADDRESS_CMD | ioctl（dir=R） | type=IPMI_IOC_MAGIC nr=17 size=unsigned int | include/uapi/linux/ipmi.h | AI 可经 ioctl 控制该设备 | 418:IPMICTL_SET_MY_ADDRESS_CMD | IPMICTL_SET_MY_ADDRESS_CMD |
| IPMICTL_GET_MY_ADDRESS_CMD | ioctl（dir=R） | type=IPMI_IOC_MAGIC nr=18 size=unsigned int | include/uapi/linux/ipmi.h | AI 可经 ioctl 控制该设备 | 419:IPMICTL_GET_MY_ADDRESS_CMD | IPMICTL_GET_MY_ADDRESS_CMD |
| IPMICTL_SET_MY_LUN_CMD | ioctl（dir=R） | type=IPMI_IOC_MAGIC nr=19 size=unsigned int | include/uapi/linux/ipmi.h | AI 可经 ioctl 控制该设备 | 420:IPMICTL_SET_MY_LUN_CMD | IPMICTL_SET_MY_LUN_CMD |
| IPMICTL_GET_MY_LUN_CMD | ioctl（dir=R） | type=IPMI_IOC_MAGIC nr=20 size=unsigned int | include/uapi/linux/ipmi.h | AI 可经 ioctl 控制该设备 | 421:IPMICTL_GET_MY_LUN_CMD | IPMICTL_GET_MY_LUN_CMD |
| IPMICTL_SET_TIMING_PARMS_CMD | ioctl（dir=R） | type=IPMI_IOC_MAGIC nr=22 size=\ 					     struct ipmi_timing_parms | include/uapi/linux/ipmi.h | AI 可经 ioctl 控制该设备 | 431:IPMICTL_SET_TIMING_PARMS_CMD | IPMICTL_SET_TIMING_PARMS_CMD |
| IPMICTL_GET_TIMING_PARMS_CMD | ioctl（dir=R） | type=IPMI_IOC_MAGIC nr=23 size=\ 					     struct ipmi_timing_parms | include/uapi/linux/ipmi.h | AI 可经 ioctl 控制该设备 | 433:IPMICTL_GET_TIMING_PARMS_CMD | IPMICTL_GET_TIMING_PARMS_CMD |
| IPMICTL_GET_MAINTENANCE_MODE_CMD | ioctl（dir=R） | type=IPMI_IOC_MAGIC nr=30 size=int | include/uapi/linux/ipmi.h | AI 可经 ioctl 控制该设备 | 440:IPMICTL_GET_MAINTENANCE_MODE_CMD | IPMICTL_GET_MAINTENANCE_MODE_CMD |
| IPMICTL_SET_MAINTENANCE_MODE_CMD | ioctl（dir=W） | type=IPMI_IOC_MAGIC nr=31 size=int | include/uapi/linux/ipmi.h | AI 可经 ioctl 控制该设备 | 441:IPMICTL_SET_MAINTENANCE_MODE_CMD | IPMICTL_SET_MAINTENANCE_MODE_CMD |
| _UAPI_LINUX_IPMI_BMC_H | ioctl（dir=-） | type=__IPMI_BMC_IOCTL_MAGIC nr=0x00 size=0 | include/uapi/linux/ipmi_bmc.h | AI 可经 ioctl 控制该设备 | 7:_UAPI_LINUX_IPMI_BMC_H | _UAPI_LINUX_IPMI_BMC_H |
| __IPMI_BMC_IOCTL_MAGIC | ioctl（dir=-） | type=__IPMI_BMC_IOCTL_MAGIC nr=0x00 size=0 | include/uapi/linux/ipmi_bmc.h | AI 可经 ioctl 控制该设备 | 11:__IPMI_BMC_IOCTL_MAGIC | __IPMI_BMC_IOCTL_MAGIC |
| IPMI_BMC_IOCTL_SET_SMS_ATN | ioctl（dir=-） | type=__IPMI_BMC_IOCTL_MAGIC nr=0x00 size=0 | include/uapi/linux/ipmi_bmc.h | AI 可经 ioctl 控制该设备 | 12:IPMI_BMC_IOCTL_SET_SMS_ATN | IPMI_BMC_IOCTL_SET_SMS_ATN |
| IPMI_BMC_IOCTL_CLEAR_SMS_ATN | ioctl（dir=-） | type=__IPMI_BMC_IOCTL_MAGIC nr=0x01 size=0 | include/uapi/linux/ipmi_bmc.h | AI 可经 ioctl 控制该设备 | 13:IPMI_BMC_IOCTL_CLEAR_SMS_ATN | IPMI_BMC_IOCTL_CLEAR_SMS_ATN |
| IPMI_BMC_IOCTL_FORCE_ABORT | ioctl（dir=-） | type=__IPMI_BMC_IOCTL_MAGIC nr=0x02 size=0 | include/uapi/linux/ipmi_bmc.h | AI 可经 ioctl 控制该设备 | 14:IPMI_BMC_IOCTL_FORCE_ABORT | IPMI_BMC_IOCTL_FORCE_ABORT |
| ISST_IF_MAGIC | ioctl（dir=R） | type=ISST_IF_MAGIC nr=0 size=struct isst_if_platform_info * | include/uapi/linux/isst_if.h | AI 可经 ioctl 控制该设备 | 482:ISST_IF_MAGIC | ISST_IF_MAGIC |
| ISST_IF_GET_PLATFORM_INFO | ioctl（dir=R） | type=ISST_IF_MAGIC nr=0 size=struct isst_if_platform_info * | include/uapi/linux/isst_if.h | AI 可经 ioctl 控制该设备 | 483:ISST_IF_GET_PLATFORM_INFO | ISST_IF_GET_PLATFORM_INFO |
| ISST_IF_GET_PHY_ID | ioctl（dir=W） | type=ISST_IF_MAGIC nr=2 size=struct isst_if_io_regs * | include/uapi/linux/isst_if.h | AI 可经 ioctl 控制该设备 | 484:ISST_IF_GET_PHY_ID | ISST_IF_GET_PHY_ID |
| ISST_IF_IO_CMD | ioctl（dir=W） | type=ISST_IF_MAGIC nr=2 size=struct isst_if_io_regs * | include/uapi/linux/isst_if.h | AI 可经 ioctl 控制该设备 | 485:ISST_IF_IO_CMD | ISST_IF_IO_CMD |
| ISST_IF_MBOX_COMMAND | ioctl（dir=R） | type=ISST_IF_MAGIC nr=5 size=struct isst_tpmi_instance_count * | include/uapi/linux/isst_if.h | AI 可经 ioctl 控制该设备 | 486:ISST_IF_MBOX_COMMAND | ISST_IF_MBOX_COMMAND |
| ISST_IF_MSR_COMMAND | ioctl（dir=R） | type=ISST_IF_MAGIC nr=5 size=struct isst_tpmi_instance_count * | include/uapi/linux/isst_if.h | AI 可经 ioctl 控制该设备 | 487:ISST_IF_MSR_COMMAND | ISST_IF_MSR_COMMAND |
| ISST_IF_COUNT_TPMI_INSTANCES | ioctl（dir=R） | type=ISST_IF_MAGIC nr=5 size=struct isst_tpmi_instance_count * | include/uapi/linux/isst_if.h | AI 可经 ioctl 控制该设备 | 489:ISST_IF_COUNT_TPMI_INSTANCES | ISST_IF_COUNT_TPMI_INSTANCES |
| ISST_IF_CORE_POWER_STATE | ioctl（dir=W） | type=ISST_IF_MAGIC nr=10 size=struct isst_perf_level_control * | include/uapi/linux/isst_if.h | AI 可经 ioctl 控制该设备 | 490:ISST_IF_CORE_POWER_STATE | ISST_IF_CORE_POWER_STATE |
| ISST_IF_CLOS_PARAM | ioctl（dir=W） | type=ISST_IF_MAGIC nr=10 size=struct isst_perf_level_control * | include/uapi/linux/isst_if.h | AI 可经 ioctl 控制该设备 | 491:ISST_IF_CLOS_PARAM | ISST_IF_CLOS_PARAM |
| ISST_IF_CLOS_ASSOC | ioctl（dir=W） | type=ISST_IF_MAGIC nr=10 size=struct isst_perf_level_control * | include/uapi/linux/isst_if.h | AI 可经 ioctl 控制该设备 | 492:ISST_IF_CLOS_ASSOC | ISST_IF_CLOS_ASSOC |
| ISST_IF_PERF_LEVELS | ioctl（dir=W） | type=ISST_IF_MAGIC nr=10 size=struct isst_perf_level_control * | include/uapi/linux/isst_if.h | AI 可经 ioctl 控制该设备 | 494:ISST_IF_PERF_LEVELS | ISST_IF_PERF_LEVELS |
| ISST_IF_PERF_SET_LEVEL | ioctl（dir=W） | type=ISST_IF_MAGIC nr=10 size=struct isst_perf_level_control * | include/uapi/linux/isst_if.h | AI 可经 ioctl 控制该设备 | 495:ISST_IF_PERF_SET_LEVEL | ISST_IF_PERF_SET_LEVEL |
| ISST_IF_PERF_SET_FEATURE | ioctl（dir=W） | type=ISST_IF_MAGIC nr=11 size=struct isst_perf_feature_control * | include/uapi/linux/isst_if.h | AI 可经 ioctl 控制该设备 | 496:ISST_IF_PERF_SET_FEATURE | ISST_IF_PERF_SET_FEATURE |
| ISST_IF_GET_PERF_LEVEL_INFO | ioctl（dir=R） | type=ISST_IF_MAGIC nr=12 size=struct isst_perf_level_data_info * | include/uapi/linux/isst_if.h | AI 可经 ioctl 控制该设备 | 497:ISST_IF_GET_PERF_LEVEL_INFO | ISST_IF_GET_PERF_LEVEL_INFO |
| ISST_IF_GET_PERF_LEVEL_CPU_MASK | ioctl（dir=R） | type=ISST_IF_MAGIC nr=13 size=struct isst_perf_level_cpu_mask * | include/uapi/linux/isst_if.h | AI 可经 ioctl 控制该设备 | 498:ISST_IF_GET_PERF_LEVEL_CPU_MASK | ISST_IF_GET_PERF_LEVEL_CPU_MASK |
| ISST_IF_GET_BASE_FREQ_INFO | ioctl（dir=R） | type=ISST_IF_MAGIC nr=14 size=struct isst_base_freq_info * | include/uapi/linux/isst_if.h | AI 可经 ioctl 控制该设备 | 499:ISST_IF_GET_BASE_FREQ_INFO | ISST_IF_GET_BASE_FREQ_INFO |
| ISST_IF_GET_BASE_FREQ_CPU_MASK | ioctl（dir=R） | type=ISST_IF_MAGIC nr=15 size=struct isst_perf_level_cpu_mask * | include/uapi/linux/isst_if.h | AI 可经 ioctl 控制该设备 | 500:ISST_IF_GET_BASE_FREQ_CPU_MASK | ISST_IF_GET_BASE_FREQ_CPU_MASK |
| ISST_IF_GET_TURBO_FREQ_INFO | ioctl（dir=R） | type=ISST_IF_MAGIC nr=16 size=struct isst_turbo_freq_info * | include/uapi/linux/isst_if.h | AI 可经 ioctl 控制该设备 | 501:ISST_IF_GET_TURBO_FREQ_INFO | ISST_IF_GET_TURBO_FREQ_INFO |
| ISST_IF_GET_PERF_LEVEL_FABRIC_INFO | ioctl（dir=R） | type=ISST_IF_MAGIC nr=17 size=\ 						struct isst_perf_level_fabric_info * | include/uapi/linux/isst_if.h | AI 可经 ioctl 控制该设备 | 502:ISST_IF_GET_PERF_LEVEL_FABRIC_INFO | ISST_IF_GET_PERF_LEVEL_FABRIC_INFO |
| __LINUX_IVTVFB_H__ | ioctl（dir=W） | type='V' nr=BASE_VIDIOC_PRIVATE+0 size=struct ivtvfb_dma_frame | include/uapi/linux/ivtvfb.h | AI 可经 ioctl 控制该设备 | 23:__LINUX_IVTVFB_H__ | __LINUX_IVTVFB_H__ |
| IVTVFB_IOC_DMA_FRAME | ioctl（dir=W） | type='V' nr=BASE_VIDIOC_PRIVATE+0 size=struct ivtvfb_dma_frame | include/uapi/linux/ivtvfb.h | AI 可经 ioctl 控制该设备 | 36:IVTVFB_IOC_DMA_FRAME | IVTVFB_IOC_DMA_FRAME |
| JS_EVENT_AXIS | ioctl（dir=R） | type='j' nr=0x01 size=__u32 | include/uapi/linux/joystick.h | AI 可经 ioctl 控制该设备 | 41:JS_EVENT_AXIS | JS_EVENT_AXIS |
| JS_EVENT_INIT | ioctl（dir=R） | type='j' nr=0x01 size=__u32 | include/uapi/linux/joystick.h | AI 可经 ioctl 控制该设备 | 42:JS_EVENT_INIT | JS_EVENT_INIT |
| JSIOCGVERSION | ioctl（dir=R） | type='j' nr=0x01 size=__u32 | include/uapi/linux/joystick.h | AI 可经 ioctl 控制该设备 | 55:JSIOCGVERSION | JSIOCGVERSION |
| JSIOCGAXES | ioctl（dir=R） | type='j' nr=0x11 size=__u8 | include/uapi/linux/joystick.h | AI 可经 ioctl 控制该设备 | 57:JSIOCGAXES | JSIOCGAXES |
| JSIOCGBUTTONS | ioctl（dir=R） | type='j' nr=0x12 size=__u8 | include/uapi/linux/joystick.h | AI 可经 ioctl 控制该设备 | 58:JSIOCGBUTTONS | JSIOCGBUTTONS |
| JSIOCSCORR | ioctl（dir=W） | type='j' nr=0x21 size=struct js_corr | include/uapi/linux/joystick.h | AI 可经 ioctl 控制该设备 | 61:JSIOCSCORR | JSIOCSCORR |
| JSIOCGCORR | ioctl（dir=R） | type='j' nr=0x22 size=struct js_corr | include/uapi/linux/joystick.h | AI 可经 ioctl 控制该设备 | 62:JSIOCGCORR | JSIOCGCORR |
| JSIOCSAXMAP | ioctl（dir=W） | type='j' nr=0x31 size=__u8[ABS_CNT] | include/uapi/linux/joystick.h | AI 可经 ioctl 控制该设备 | 64:JSIOCSAXMAP | JSIOCSAXMAP |
| JSIOCGAXMAP | ioctl（dir=R） | type='j' nr=0x32 size=__u8[ABS_CNT] | include/uapi/linux/joystick.h | AI 可经 ioctl 控制该设备 | 65:JSIOCGAXMAP | JSIOCGAXMAP |
| JSIOCSBTNMAP | ioctl（dir=W） | type='j' nr=0x33 size=__u16[KEY_MAX - BTN_MISC + 1] | include/uapi/linux/joystick.h | AI 可经 ioctl 控制该设备 | 66:JSIOCSBTNMAP | JSIOCSBTNMAP |
| JSIOCGBTNMAP | ioctl（dir=R） | type='j' nr=0x34 size=__u16[KEY_MAX - BTN_MISC + 1] | include/uapi/linux/joystick.h | AI 可经 ioctl 控制该设备 | 67:JSIOCGBTNMAP | JSIOCGBTNMAP |
| KCOV_REMOTE_MAX_HANDLES | ioctl（dir=R） | type='c' nr=1 size=unsigned long | include/uapi/linux/kcov.h | AI 可经 ioctl 控制该设备 | 19:KCOV_REMOTE_MAX_HANDLES | KCOV_REMOTE_MAX_HANDLES |
| KCOV_INIT_TRACE | ioctl（dir=R） | type='c' nr=1 size=unsigned long | include/uapi/linux/kcov.h | AI 可经 ioctl 控制该设备 | 21:KCOV_INIT_TRACE | KCOV_INIT_TRACE |
| KCOV_ENABLE | ioctl（dir=-） | type='c' nr=100 size=0 | include/uapi/linux/kcov.h | AI 可经 ioctl 控制该设备 | 22:KCOV_ENABLE | KCOV_ENABLE |
| KCOV_DISABLE | ioctl（dir=-） | type='c' nr=101 size=0 | include/uapi/linux/kcov.h | AI 可经 ioctl 控制该设备 | 23:KCOV_DISABLE | KCOV_DISABLE |
| KCOV_REMOTE_ENABLE | ioctl（dir=W） | type='c' nr=102 size=struct kcov_remote_arg | include/uapi/linux/kcov.h | AI 可经 ioctl 控制该设备 | 24:KCOV_REMOTE_ENABLE | KCOV_REMOTE_ENABLE |
| AMDKFD_IOC_GET_VERSION | ioctl（dir=R） | type=0x01 nr=struct kfd_ioctl_get_version_args size=0 | include/uapi/linux/kfd_ioctl.h | AI 可经 ioctl 控制该设备 | 1560:AMDKFD_IOC_GET_VERSION | AMDKFD_IOC_GET_VERSION |
| AMDKFD_IOC_CREATE_QUEUE | ioctl（dir=W） | type=0x04 nr=struct kfd_ioctl_set_memory_policy_args size=0 | include/uapi/linux/kfd_ioctl.h | AI 可经 ioctl 控制该设备 | 1563:AMDKFD_IOC_CREATE_QUEUE | AMDKFD_IOC_CREATE_QUEUE |
| AMDKFD_IOC_DESTROY_QUEUE | ioctl（dir=W） | type=0x04 nr=struct kfd_ioctl_set_memory_policy_args size=0 | include/uapi/linux/kfd_ioctl.h | AI 可经 ioctl 控制该设备 | 1566:AMDKFD_IOC_DESTROY_QUEUE | AMDKFD_IOC_DESTROY_QUEUE |
| AMDKFD_IOC_SET_MEMORY_POLICY | ioctl（dir=W） | type=0x04 nr=struct kfd_ioctl_set_memory_policy_args size=0 | include/uapi/linux/kfd_ioctl.h | AI 可经 ioctl 控制该设备 | 1569:AMDKFD_IOC_SET_MEMORY_POLICY | AMDKFD_IOC_SET_MEMORY_POLICY |
| AMDKFD_IOC_GET_CLOCK_COUNTERS | ioctl（dir=R） | type=0x06 nr=struct kfd_ioctl_get_process_apertures_args size=0 | include/uapi/linux/kfd_ioctl.h | AI 可经 ioctl 控制该设备 | 1572:AMDKFD_IOC_GET_CLOCK_COUNTERS | AMDKFD_IOC_GET_CLOCK_COUNTERS |
| AMDKFD_IOC_GET_PROCESS_APERTURES | ioctl（dir=R） | type=0x06 nr=struct kfd_ioctl_get_process_apertures_args size=0 | include/uapi/linux/kfd_ioctl.h | AI 可经 ioctl 控制该设备 | 1575:AMDKFD_IOC_GET_PROCESS_APERTURES | AMDKFD_IOC_GET_PROCESS_APERTURES |
| AMDKFD_IOC_UPDATE_QUEUE | ioctl（dir=W） | type=0x07 nr=struct kfd_ioctl_update_queue_args size=0 | include/uapi/linux/kfd_ioctl.h | AI 可经 ioctl 控制该设备 | 1578:AMDKFD_IOC_UPDATE_QUEUE | AMDKFD_IOC_UPDATE_QUEUE |
| AMDKFD_IOC_CREATE_EVENT | ioctl（dir=W） | type=0x09 nr=struct kfd_ioctl_destroy_event_args size=0 | include/uapi/linux/kfd_ioctl.h | AI 可经 ioctl 控制该设备 | 1581:AMDKFD_IOC_CREATE_EVENT | AMDKFD_IOC_CREATE_EVENT |
| AMDKFD_IOC_DESTROY_EVENT | ioctl（dir=W） | type=0x09 nr=struct kfd_ioctl_destroy_event_args size=0 | include/uapi/linux/kfd_ioctl.h | AI 可经 ioctl 控制该设备 | 1584:AMDKFD_IOC_DESTROY_EVENT | AMDKFD_IOC_DESTROY_EVENT |
| AMDKFD_IOC_SET_EVENT | ioctl（dir=W） | type=0x0A nr=struct kfd_ioctl_set_event_args size=0 | include/uapi/linux/kfd_ioctl.h | AI 可经 ioctl 控制该设备 | 1587:AMDKFD_IOC_SET_EVENT | AMDKFD_IOC_SET_EVENT |
| AMDKFD_IOC_RESET_EVENT | ioctl（dir=W） | type=0x0B nr=struct kfd_ioctl_reset_event_args size=0 | include/uapi/linux/kfd_ioctl.h | AI 可经 ioctl 控制该设备 | 1590:AMDKFD_IOC_RESET_EVENT | AMDKFD_IOC_RESET_EVENT |
| AMDKFD_IOC_WAIT_EVENTS | ioctl（dir=W） | type=0x0D nr=struct kfd_ioctl_dbg_register_args size=0 | include/uapi/linux/kfd_ioctl.h | AI 可经 ioctl 控制该设备 | 1593:AMDKFD_IOC_WAIT_EVENTS | AMDKFD_IOC_WAIT_EVENTS |
| AMDKFD_IOC_DBG_REGISTER_DEPRECATED | ioctl（dir=W） | type=0x0D nr=struct kfd_ioctl_dbg_register_args size=0 | include/uapi/linux/kfd_ioctl.h | AI 可经 ioctl 控制该设备 | 1596:AMDKFD_IOC_DBG_REGISTER_DEPRECATED | AMDKFD_IOC_DBG_REGISTER_DEPRECATED |
| AMDKFD_IOC_DBG_UNREGISTER_DEPRECATED | ioctl（dir=W） | type=0x0E nr=struct kfd_ioctl_dbg_unregister_args size=0 | include/uapi/linux/kfd_ioctl.h | AI 可经 ioctl 控制该设备 | 1599:AMDKFD_IOC_DBG_UNREGISTER_DEPRECATED | AMDKFD_IOC_DBG_UNREGISTER_DEPRECATED |
| AMDKFD_IOC_DBG_ADDRESS_WATCH_DEPRECATED | ioctl（dir=W） | type=0x0F nr=struct kfd_ioctl_dbg_address_watch_args size=0 | include/uapi/linux/kfd_ioctl.h | AI 可经 ioctl 控制该设备 | 1602:AMDKFD_IOC_DBG_ADDRESS_WATCH_DEPRECATED | AMDKFD_IOC_DBG_ADDRESS_WATCH_DEPRECATED |
| AMDKFD_IOC_DBG_WAVE_CONTROL_DEPRECATED | ioctl（dir=W） | type=0x10 nr=struct kfd_ioctl_dbg_wave_control_args size=0 | include/uapi/linux/kfd_ioctl.h | AI 可经 ioctl 控制该设备 | 1605:AMDKFD_IOC_DBG_WAVE_CONTROL_DEPRECATED | AMDKFD_IOC_DBG_WAVE_CONTROL_DEPRECATED |
| AMDKFD_IOC_SET_SCRATCH_BACKING_VA | ioctl（dir=W） | type=0x13 nr=struct kfd_ioctl_set_trap_handler_args size=0 | include/uapi/linux/kfd_ioctl.h | AI 可经 ioctl 控制该设备 | 1608:AMDKFD_IOC_SET_SCRATCH_BACKING_VA | AMDKFD_IOC_SET_SCRATCH_BACKING_VA |
| AMDKFD_IOC_GET_TILE_CONFIG | ioctl（dir=W） | type=0x13 nr=struct kfd_ioctl_set_trap_handler_args size=0 | include/uapi/linux/kfd_ioctl.h | AI 可经 ioctl 控制该设备 | 1611:AMDKFD_IOC_GET_TILE_CONFIG | AMDKFD_IOC_GET_TILE_CONFIG |
| AMDKFD_IOC_SET_TRAP_HANDLER | ioctl（dir=W） | type=0x13 nr=struct kfd_ioctl_set_trap_handler_args size=0 | include/uapi/linux/kfd_ioctl.h | AI 可经 ioctl 控制该设备 | 1614:AMDKFD_IOC_SET_TRAP_HANDLER | AMDKFD_IOC_SET_TRAP_HANDLER |
| AMDKFD_IOC_GET_PROCESS_APERTURES_NEW | ioctl（dir=W） | type=0x15 nr=struct kfd_ioctl_acquire_vm_args size=0 | include/uapi/linux/kfd_ioctl.h | AI 可经 ioctl 控制该设备 | 1617:AMDKFD_IOC_GET_PROCESS_APERTURES_NEW | AMDKFD_IOC_GET_PROCESS_APERTURES_NEW |
| AMDKFD_IOC_ACQUIRE_VM | ioctl（dir=W） | type=0x15 nr=struct kfd_ioctl_acquire_vm_args size=0 | include/uapi/linux/kfd_ioctl.h | AI 可经 ioctl 控制该设备 | 1621:AMDKFD_IOC_ACQUIRE_VM | AMDKFD_IOC_ACQUIRE_VM |
| AMDKFD_IOC_ALLOC_MEMORY_OF_GPU | ioctl（dir=W） | type=0x17 nr=struct kfd_ioctl_free_memory_of_gpu_args size=0 | include/uapi/linux/kfd_ioctl.h | AI 可经 ioctl 控制该设备 | 1624:AMDKFD_IOC_ALLOC_MEMORY_OF_GPU | AMDKFD_IOC_ALLOC_MEMORY_OF_GPU |
| AMDKFD_IOC_FREE_MEMORY_OF_GPU | ioctl（dir=W） | type=0x17 nr=struct kfd_ioctl_free_memory_of_gpu_args size=0 | include/uapi/linux/kfd_ioctl.h | AI 可经 ioctl 控制该设备 | 1627:AMDKFD_IOC_FREE_MEMORY_OF_GPU | AMDKFD_IOC_FREE_MEMORY_OF_GPU |
| AMDKFD_IOC_MAP_MEMORY_TO_GPU | ioctl（dir=W） | type=0x1A nr=struct kfd_ioctl_set_cu_mask_args size=0 | include/uapi/linux/kfd_ioctl.h | AI 可经 ioctl 控制该设备 | 1630:AMDKFD_IOC_MAP_MEMORY_TO_GPU | AMDKFD_IOC_MAP_MEMORY_TO_GPU |
| AMDKFD_IOC_UNMAP_MEMORY_FROM_GPU | ioctl（dir=W） | type=0x1A nr=struct kfd_ioctl_set_cu_mask_args size=0 | include/uapi/linux/kfd_ioctl.h | AI 可经 ioctl 控制该设备 | 1633:AMDKFD_IOC_UNMAP_MEMORY_FROM_GPU | AMDKFD_IOC_UNMAP_MEMORY_FROM_GPU |
| AMDKFD_IOC_SET_CU_MASK | ioctl（dir=W） | type=0x1A nr=struct kfd_ioctl_set_cu_mask_args size=0 | include/uapi/linux/kfd_ioctl.h | AI 可经 ioctl 控制该设备 | 1636:AMDKFD_IOC_SET_CU_MASK | AMDKFD_IOC_SET_CU_MASK |
| KVM_VM_TYPE_ARM_IPA_SIZE_MASK | ioctl（dir=-） | type=KVMIO nr=0x00 size=0 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 685:KVM_VM_TYPE_ARM_IPA_SIZE_MASK | KVM_VM_TYPE_ARM_IPA_SIZE_MASK |
| KVM_GET_API_VERSION | ioctl（dir=-） | type=KVMIO nr=0x00 size=0 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 691:KVM_GET_API_VERSION | KVM_GET_API_VERSION |
| KVM_CREATE_VM | ioctl（dir=-） | type=KVMIO nr=0x01 size=0 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 692:KVM_CREATE_VM | KVM_CREATE_VM |
| KVM_GET_MSR_INDEX_LIST | ioctl（dir=-） | type=KVMIO nr=0x06 size=0 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 693:KVM_GET_MSR_INDEX_LIST | KVM_GET_MSR_INDEX_LIST |
| KVM_S390_ENABLE_SIE | ioctl（dir=-） | type=KVMIO nr=0x06 size=0 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 695:KVM_S390_ENABLE_SIE | KVM_S390_ENABLE_SIE |
| KVM_CHECK_EXTENSION | ioctl（dir=-） | type=KVMIO nr=0x03 size=0 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 700:KVM_CHECK_EXTENSION | KVM_CHECK_EXTENSION |
| KVM_GET_VCPU_MMAP_SIZE | ioctl（dir=-） | type=KVMIO nr=0x04 size=0 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 704:KVM_GET_VCPU_MMAP_SIZE | KVM_GET_VCPU_MMAP_SIZE |
| KVM_DEV_TYPE_LOONGARCH_EIOINTC | ioctl（dir=-） | type=KVMIO nr=0x41 size=0 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1203:KVM_DEV_TYPE_LOONGARCH_EIOINTC | KVM_DEV_TYPE_LOONGARCH_EIOINTC |
| KVM_DEV_TYPE_LOONGARCH_PCHPIC | ioctl（dir=-） | type=KVMIO nr=0x41 size=0 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1205:KVM_DEV_TYPE_LOONGARCH_PCHPIC | KVM_DEV_TYPE_LOONGARCH_PCHPIC |
| KVM_CREATE_VCPU | ioctl（dir=-） | type=KVMIO nr=0x41 size=0 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1220:KVM_CREATE_VCPU | KVM_CREATE_VCPU |
| KVM_GET_DIRTY_LOG | ioctl（dir=W） | type=KVMIO nr=0x42 size=struct kvm_dirty_log | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1221:KVM_GET_DIRTY_LOG | KVM_GET_DIRTY_LOG |
| KVM_SET_NR_MMU_PAGES | ioctl（dir=-） | type=KVMIO nr=0x44 size=0 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1222:KVM_SET_NR_MMU_PAGES | KVM_SET_NR_MMU_PAGES |
| KVM_GET_NR_MMU_PAGES | ioctl（dir=-） | type=KVMIO nr=0x45 size=0 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1223:KVM_GET_NR_MMU_PAGES | KVM_GET_NR_MMU_PAGES |
| KVM_SET_USER_MEMORY_REGION | ioctl（dir=W） | type=KVMIO nr=0x46 size=\ 					struct kvm_userspace_memory_region | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1224:KVM_SET_USER_MEMORY_REGION | KVM_SET_USER_MEMORY_REGION |
| KVM_SET_TSS_ADDR | ioctl（dir=-） | type=KVMIO nr=0x47 size=0 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1226:KVM_SET_TSS_ADDR | KVM_SET_TSS_ADDR |
| KVM_SET_IDENTITY_MAP_ADDR | ioctl（dir=W） | type=KVMIO nr=0x48 size=__u64 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1227:KVM_SET_IDENTITY_MAP_ADDR | KVM_SET_IDENTITY_MAP_ADDR |
| KVM_SET_USER_MEMORY_REGION2 | ioctl（dir=W） | type=KVMIO nr=0x49 size=\ 					 struct kvm_userspace_memory_region2 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1228:KVM_SET_USER_MEMORY_REGION2 | KVM_SET_USER_MEMORY_REGION2 |
| KVM_S390_UCAS_MAP | ioctl（dir=W） | type=KVMIO nr=0x50 size=struct kvm_s390_ucas_mapping | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1232:KVM_S390_UCAS_MAP | KVM_S390_UCAS_MAP |
| KVM_S390_UCAS_UNMAP | ioctl（dir=W） | type=KVMIO nr=0x51 size=struct kvm_s390_ucas_mapping | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1233:KVM_S390_UCAS_UNMAP | KVM_S390_UCAS_UNMAP |
| KVM_S390_VCPU_FAULT | ioctl（dir=W） | type=KVMIO nr=0x52 size=unsigned long | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1234:KVM_S390_VCPU_FAULT | KVM_S390_VCPU_FAULT |
| KVM_CREATE_IRQCHIP | ioctl（dir=-） | type=KVMIO nr=0x60 size=0 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1237:KVM_CREATE_IRQCHIP | KVM_CREATE_IRQCHIP |
| KVM_IRQ_LINE | ioctl（dir=W） | type=KVMIO nr=0x61 size=struct kvm_irq_level | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1238:KVM_IRQ_LINE | KVM_IRQ_LINE |
| KVM_GET_IRQCHIP | ioctl（dir=R） | type=KVMIO nr=0x63 size=struct kvm_irqchip | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1239:KVM_GET_IRQCHIP | KVM_GET_IRQCHIP |
| KVM_SET_IRQCHIP | ioctl（dir=R） | type=KVMIO nr=0x63 size=struct kvm_irqchip | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1240:KVM_SET_IRQCHIP | KVM_SET_IRQCHIP |
| KVM_CREATE_PIT | ioctl（dir=-） | type=KVMIO nr=0x64 size=0 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1241:KVM_CREATE_PIT | KVM_CREATE_PIT |
| KVM_GET_PIT | ioctl（dir=R） | type=KVMIO nr=0x66 size=struct kvm_pit_state | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1242:KVM_GET_PIT | KVM_GET_PIT |
| KVM_SET_PIT | ioctl（dir=R） | type=KVMIO nr=0x66 size=struct kvm_pit_state | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1243:KVM_SET_PIT | KVM_SET_PIT |
| KVM_IRQ_LINE_STATUS | ioctl（dir=W） | type=KVMIO nr=0x67 size=struct kvm_coalesced_mmio_zone | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1244:KVM_IRQ_LINE_STATUS | KVM_IRQ_LINE_STATUS |
| KVM_REGISTER_COALESCED_MMIO | ioctl（dir=W） | type=KVMIO nr=0x67 size=struct kvm_coalesced_mmio_zone | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1245:KVM_REGISTER_COALESCED_MMIO | KVM_REGISTER_COALESCED_MMIO |
| KVM_UNREGISTER_COALESCED_MMIO | ioctl（dir=W） | type=KVMIO nr=0x68 size=struct kvm_coalesced_mmio_zone | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1247:KVM_UNREGISTER_COALESCED_MMIO | KVM_UNREGISTER_COALESCED_MMIO |
| KVM_SET_GSI_ROUTING | ioctl（dir=W） | type=KVMIO nr=0x6a size=struct kvm_irq_routing | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1249:KVM_SET_GSI_ROUTING | KVM_SET_GSI_ROUTING |
| KVM_REINJECT_CONTROL | ioctl（dir=-） | type=KVMIO nr=0x71 size=0 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1250:KVM_REINJECT_CONTROL | KVM_REINJECT_CONTROL |
| KVM_IRQFD | ioctl（dir=W） | type=KVMIO nr=0x76 size=struct kvm_irqfd | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1251:KVM_IRQFD | KVM_IRQFD |
| KVM_CREATE_PIT2 | ioctl（dir=W） | type=KVMIO nr=0x77 size=struct kvm_pit_config | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1252:KVM_CREATE_PIT2 | KVM_CREATE_PIT2 |
| KVM_SET_BOOT_CPU_ID | ioctl（dir=-） | type=KVMIO nr=0x78 size=0 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1253:KVM_SET_BOOT_CPU_ID | KVM_SET_BOOT_CPU_ID |
| KVM_IOEVENTFD | ioctl（dir=W） | type=KVMIO nr=0x79 size=struct kvm_ioeventfd | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1254:KVM_IOEVENTFD | KVM_IOEVENTFD |
| KVM_XEN_HVM_CONFIG | ioctl（dir=W） | type=KVMIO nr=0x7a size=struct kvm_xen_hvm_config | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1255:KVM_XEN_HVM_CONFIG | KVM_XEN_HVM_CONFIG |
| KVM_SET_CLOCK | ioctl（dir=W） | type=KVMIO nr=0x7b size=struct kvm_clock_data | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1256:KVM_SET_CLOCK | KVM_SET_CLOCK |
| KVM_GET_CLOCK | ioctl（dir=R） | type=KVMIO nr=0x7c size=struct kvm_clock_data | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1257:KVM_GET_CLOCK | KVM_GET_CLOCK |
| KVM_GET_PIT2 | ioctl（dir=R） | type=KVMIO nr=0x9f size=struct kvm_pit_state2 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1259:KVM_GET_PIT2 | KVM_GET_PIT2 |
| KVM_SET_PIT2 | ioctl（dir=W） | type=KVMIO nr=0xa0 size=struct kvm_pit_state2 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1260:KVM_SET_PIT2 | KVM_SET_PIT2 |
| KVM_PPC_GET_PVINFO | ioctl（dir=W） | type=KVMIO nr=0xa1 size=struct kvm_ppc_pvinfo | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1262:KVM_PPC_GET_PVINFO | KVM_PPC_GET_PVINFO |
| KVM_SET_TSC_KHZ | ioctl（dir=-） | type=KVMIO nr=0xa2 size=0 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1265:KVM_SET_TSC_KHZ | KVM_SET_TSC_KHZ |
| KVM_GET_TSC_KHZ | ioctl（dir=-） | type=KVMIO nr=0xa3 size=0 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1266:KVM_GET_TSC_KHZ | KVM_GET_TSC_KHZ |
| KVM_SIGNAL_MSI | ioctl（dir=W） | type=KVMIO nr=0xa5 size=struct kvm_msi | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1268:KVM_SIGNAL_MSI | KVM_SIGNAL_MSI |
| KVM_PPC_GET_SMMU_INFO | ioctl（dir=R） | type=KVMIO nr=0xa6 size=struct kvm_ppc_smmu_info | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1270:KVM_PPC_GET_SMMU_INFO | KVM_PPC_GET_SMMU_INFO |
| KVM_PPC_ALLOCATE_HTAB | ioctl（dir=W） | type=KVMIO nr=0xa8 size=struct kvm_create_spapr_tce | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1272:KVM_PPC_ALLOCATE_HTAB | KVM_PPC_ALLOCATE_HTAB |
| KVM_CREATE_SPAPR_TCE | ioctl（dir=W） | type=KVMIO nr=0xa8 size=struct kvm_create_spapr_tce | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1273:KVM_CREATE_SPAPR_TCE | KVM_CREATE_SPAPR_TCE |
| KVM_CREATE_SPAPR_TCE_64 | ioctl（dir=W） | type=KVMIO nr=0xa8 size=\ 				       struct kvm_create_spapr_tce_64 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1274:KVM_CREATE_SPAPR_TCE_64 | KVM_CREATE_SPAPR_TCE_64 |
| KVM_ALLOCATE_RMA | ioctl（dir=R） | type=KVMIO nr=0xa9 size=struct kvm_allocate_rma | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1277:KVM_ALLOCATE_RMA | KVM_ALLOCATE_RMA |
| KVM_PPC_GET_HTAB_FD | ioctl（dir=W） | type=KVMIO nr=0xaa size=struct kvm_get_htab_fd | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1279:KVM_PPC_GET_HTAB_FD | KVM_PPC_GET_HTAB_FD |
| KVM_ARM_SET_DEVICE_ADDR | ioctl（dir=W） | type=KVMIO nr=0xab size=struct kvm_arm_device_addr | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1281:KVM_ARM_SET_DEVICE_ADDR | KVM_ARM_SET_DEVICE_ADDR |
| KVM_PPC_RTAS_DEFINE_TOKEN | ioctl（dir=W） | type=KVMIO nr=0xac size=struct kvm_rtas_token_args | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1283:KVM_PPC_RTAS_DEFINE_TOKEN | KVM_PPC_RTAS_DEFINE_TOKEN |
| KVM_PPC_RESIZE_HPT_PREPARE | ioctl（dir=R） | type=KVMIO nr=0xad size=struct kvm_ppc_resize_hpt | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1285:KVM_PPC_RESIZE_HPT_PREPARE | KVM_PPC_RESIZE_HPT_PREPARE |
| KVM_PPC_RESIZE_HPT_COMMIT | ioctl（dir=R） | type=KVMIO nr=0xae size=struct kvm_ppc_resize_hpt | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1286:KVM_PPC_RESIZE_HPT_COMMIT | KVM_PPC_RESIZE_HPT_COMMIT |
| KVM_PPC_CONFIGURE_V3_MMU | ioctl（dir=W） | type=KVMIO nr=0xaf size=struct kvm_ppc_mmuv3_cfg | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1288:KVM_PPC_CONFIGURE_V3_MMU | KVM_PPC_CONFIGURE_V3_MMU |
| KVM_PPC_GET_RMMU_INFO | ioctl（dir=W） | type=KVMIO nr=0xb0 size=struct kvm_ppc_rmmu_info | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1290:KVM_PPC_GET_RMMU_INFO | KVM_PPC_GET_RMMU_INFO |
| KVM_PPC_GET_CPU_CHAR | ioctl（dir=R） | type=KVMIO nr=0xb1 size=struct kvm_ppc_cpu_char | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1292:KVM_PPC_GET_CPU_CHAR | KVM_PPC_GET_CPU_CHAR |
| KVM_SET_PMU_EVENT_FILTER | ioctl（dir=W） | type=KVMIO nr=0xb2 size=struct kvm_pmu_event_filter | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1294:KVM_SET_PMU_EVENT_FILTER | KVM_SET_PMU_EVENT_FILTER |
| KVM_PPC_SVM_OFF | ioctl（dir=-） | type=KVMIO nr=0xb3 size=0 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1295:KVM_PPC_SVM_OFF | KVM_PPC_SVM_OFF |
| KVM_ARM_MTE_COPY_TAGS | ioctl（dir=R） | type=KVMIO nr=0xb4 size=struct kvm_arm_copy_mte_tags | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1296:KVM_ARM_MTE_COPY_TAGS | KVM_ARM_MTE_COPY_TAGS |
| KVM_ARM_SET_COUNTER_OFFSET | ioctl（dir=W） | type=KVMIO nr=0xb5 size=struct kvm_arm_counter_offset | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1298:KVM_ARM_SET_COUNTER_OFFSET | KVM_ARM_SET_COUNTER_OFFSET |
| KVM_ARM_GET_REG_WRITABLE_MASKS | ioctl（dir=R） | type=KVMIO nr=0xb6 size=struct reg_mask_range | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1299:KVM_ARM_GET_REG_WRITABLE_MASKS | KVM_ARM_GET_REG_WRITABLE_MASKS |
| KVM_CREATE_DEVICE | ioctl（dir=W） | type=KVMIO nr=0xe1 size=struct kvm_device_attr | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1302:KVM_CREATE_DEVICE | KVM_CREATE_DEVICE |
| KVM_SET_DEVICE_ATTR | ioctl（dir=W） | type=KVMIO nr=0xe1 size=struct kvm_device_attr | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1305:KVM_SET_DEVICE_ATTR | KVM_SET_DEVICE_ATTR |
| KVM_GET_DEVICE_ATTR | ioctl（dir=W） | type=KVMIO nr=0xe2 size=struct kvm_device_attr | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1306:KVM_GET_DEVICE_ATTR | KVM_GET_DEVICE_ATTR |
| KVM_HAS_DEVICE_ATTR | ioctl（dir=W） | type=KVMIO nr=0xe3 size=struct kvm_device_attr | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1307:KVM_HAS_DEVICE_ATTR | KVM_HAS_DEVICE_ATTR |
| KVM_RUN | ioctl（dir=-） | type=KVMIO nr=0x80 size=0 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1312:KVM_RUN | KVM_RUN |
| KVM_GET_REGS | ioctl（dir=R） | type=KVMIO nr=0x81 size=struct kvm_regs | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1313:KVM_GET_REGS | KVM_GET_REGS |
| KVM_SET_REGS | ioctl（dir=W） | type=KVMIO nr=0x82 size=struct kvm_regs | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1314:KVM_SET_REGS | KVM_SET_REGS |
| KVM_GET_SREGS | ioctl（dir=R） | type=KVMIO nr=0x83 size=struct kvm_sregs | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1315:KVM_GET_SREGS | KVM_GET_SREGS |
| KVM_SET_SREGS | ioctl（dir=W） | type=KVMIO nr=0x84 size=struct kvm_sregs | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1316:KVM_SET_SREGS | KVM_SET_SREGS |
| KVM_TRANSLATE | ioctl（dir=W） | type=KVMIO nr=0x86 size=struct kvm_interrupt | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1317:KVM_TRANSLATE | KVM_TRANSLATE |
| KVM_INTERRUPT | ioctl（dir=W） | type=KVMIO nr=0x86 size=struct kvm_interrupt | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1318:KVM_INTERRUPT | KVM_INTERRUPT |
| KVM_GET_MSRS | ioctl（dir=W） | type=KVMIO nr=0x89 size=struct kvm_msrs | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1319:KVM_GET_MSRS | KVM_GET_MSRS |
| KVM_SET_MSRS | ioctl（dir=W） | type=KVMIO nr=0x89 size=struct kvm_msrs | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1320:KVM_SET_MSRS | KVM_SET_MSRS |
| KVM_SET_CPUID | ioctl（dir=W） | type=KVMIO nr=0x8a size=struct kvm_cpuid | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1321:KVM_SET_CPUID | KVM_SET_CPUID |
| KVM_SET_SIGNAL_MASK | ioctl（dir=W） | type=KVMIO nr=0x8b size=struct kvm_signal_mask | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1322:KVM_SET_SIGNAL_MASK | KVM_SET_SIGNAL_MASK |
| KVM_GET_FPU | ioctl（dir=R） | type=KVMIO nr=0x8c size=struct kvm_fpu | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1323:KVM_GET_FPU | KVM_GET_FPU |
| KVM_SET_FPU | ioctl（dir=W） | type=KVMIO nr=0x8d size=struct kvm_fpu | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1324:KVM_SET_FPU | KVM_SET_FPU |
| KVM_GET_LAPIC | ioctl（dir=R） | type=KVMIO nr=0x8e size=struct kvm_lapic_state | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1325:KVM_GET_LAPIC | KVM_GET_LAPIC |
| KVM_SET_LAPIC | ioctl（dir=W） | type=KVMIO nr=0x8f size=struct kvm_lapic_state | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1326:KVM_SET_LAPIC | KVM_SET_LAPIC |
| KVM_SET_CPUID2 | ioctl（dir=W） | type=KVMIO nr=0x90 size=struct kvm_cpuid2 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1327:KVM_SET_CPUID2 | KVM_SET_CPUID2 |
| KVM_GET_CPUID2 | ioctl（dir=W） | type=KVMIO nr=0x93 size=struct kvm_vapic_addr | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1328:KVM_GET_CPUID2 | KVM_GET_CPUID2 |
| KVM_TPR_ACCESS_REPORTING | ioctl（dir=W） | type=KVMIO nr=0x93 size=struct kvm_vapic_addr | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1330:KVM_TPR_ACCESS_REPORTING | KVM_TPR_ACCESS_REPORTING |
| KVM_SET_VAPIC_ADDR | ioctl（dir=W） | type=KVMIO nr=0x93 size=struct kvm_vapic_addr | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1332:KVM_SET_VAPIC_ADDR | KVM_SET_VAPIC_ADDR |
| KVM_S390_INTERRUPT | ioctl（dir=W） | type=KVMIO nr=0x94 size=struct kvm_s390_interrupt | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1334:KVM_S390_INTERRUPT | KVM_S390_INTERRUPT |
| KVM_S390_STORE_STATUS_NOADDR | ioctl（dir=W） | type=KVMIO nr=0x95 size=unsigned long | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1336:KVM_S390_STORE_STATUS_NOADDR | KVM_S390_STORE_STATUS_NOADDR |
| KVM_S390_STORE_STATUS_PREFIXED | ioctl（dir=W） | type=KVMIO nr=0x95 size=unsigned long | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1337:KVM_S390_STORE_STATUS_PREFIXED | KVM_S390_STORE_STATUS_PREFIXED |
| KVM_S390_STORE_STATUS | ioctl（dir=W） | type=KVMIO nr=0x95 size=unsigned long | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1338:KVM_S390_STORE_STATUS | KVM_S390_STORE_STATUS |
| KVM_S390_SET_INITIAL_PSW | ioctl（dir=W） | type=KVMIO nr=0x96 size=struct kvm_s390_psw | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1340:KVM_S390_SET_INITIAL_PSW | KVM_S390_SET_INITIAL_PSW |
| KVM_S390_INITIAL_RESET | ioctl（dir=-） | type=KVMIO nr=0x97 size=0 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1342:KVM_S390_INITIAL_RESET | KVM_S390_INITIAL_RESET |
| KVM_GET_MP_STATE | ioctl（dir=R） | type=KVMIO nr=0x98 size=struct kvm_mp_state | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1343:KVM_GET_MP_STATE | KVM_GET_MP_STATE |
| KVM_SET_MP_STATE | ioctl（dir=W） | type=KVMIO nr=0x99 size=struct kvm_mp_state | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1344:KVM_SET_MP_STATE | KVM_SET_MP_STATE |
| KVM_NMI | ioctl（dir=-） | type=KVMIO nr=0x9a size=0 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1346:KVM_NMI | KVM_NMI |
| KVM_SET_GUEST_DEBUG | ioctl（dir=W） | type=KVMIO nr=0x9b size=struct kvm_guest_debug | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1348:KVM_SET_GUEST_DEBUG | KVM_SET_GUEST_DEBUG |
| KVM_X86_SETUP_MCE | ioctl（dir=W） | type=KVMIO nr=0x9c size=__u64 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1350:KVM_X86_SETUP_MCE | KVM_X86_SETUP_MCE |
| KVM_X86_GET_MCE_CAP_SUPPORTED | ioctl（dir=R） | type=KVMIO nr=0x9d size=__u64 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1351:KVM_X86_GET_MCE_CAP_SUPPORTED | KVM_X86_GET_MCE_CAP_SUPPORTED |
| KVM_X86_SET_MCE | ioctl（dir=W） | type=KVMIO nr=0x9e size=struct kvm_x86_mce | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1352:KVM_X86_SET_MCE | KVM_X86_SET_MCE |
| KVM_GET_VCPU_EVENTS | ioctl（dir=R） | type=KVMIO nr=0x9f size=struct kvm_vcpu_events | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1354:KVM_GET_VCPU_EVENTS | KVM_GET_VCPU_EVENTS |
| KVM_SET_VCPU_EVENTS | ioctl（dir=W） | type=KVMIO nr=0xa0 size=struct kvm_vcpu_events | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1355:KVM_SET_VCPU_EVENTS | KVM_SET_VCPU_EVENTS |
| KVM_GET_DEBUGREGS | ioctl（dir=R） | type=KVMIO nr=0xa1 size=struct kvm_debugregs | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1357:KVM_GET_DEBUGREGS | KVM_GET_DEBUGREGS |
| KVM_SET_DEBUGREGS | ioctl（dir=W） | type=KVMIO nr=0xa2 size=struct kvm_debugregs | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1358:KVM_SET_DEBUGREGS | KVM_SET_DEBUGREGS |
| KVM_ENABLE_CAP | ioctl（dir=W） | type=KVMIO nr=0xa3 size=struct kvm_enable_cap | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1363:KVM_ENABLE_CAP | KVM_ENABLE_CAP |
| KVM_GET_XSAVE | ioctl（dir=R） | type=KVMIO nr=0xa4 size=struct kvm_xsave | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1365:KVM_GET_XSAVE | KVM_GET_XSAVE |
| KVM_SET_XSAVE | ioctl（dir=W） | type=KVMIO nr=0xa5 size=struct kvm_xsave | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1366:KVM_SET_XSAVE | KVM_SET_XSAVE |
| KVM_GET_XCRS | ioctl（dir=R） | type=KVMIO nr=0xa6 size=struct kvm_xcrs | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1368:KVM_GET_XCRS | KVM_GET_XCRS |
| KVM_SET_XCRS | ioctl（dir=W） | type=KVMIO nr=0xa7 size=struct kvm_xcrs | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1369:KVM_SET_XCRS | KVM_SET_XCRS |
| KVM_DIRTY_TLB | ioctl（dir=W） | type=KVMIO nr=0xaa size=struct kvm_dirty_tlb | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1371:KVM_DIRTY_TLB | KVM_DIRTY_TLB |
| KVM_GET_ONE_REG | ioctl（dir=W） | type=KVMIO nr=0xab size=struct kvm_one_reg | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1373:KVM_GET_ONE_REG | KVM_GET_ONE_REG |
| KVM_SET_ONE_REG | ioctl（dir=W） | type=KVMIO nr=0xac size=struct kvm_one_reg | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1374:KVM_SET_ONE_REG | KVM_SET_ONE_REG |
| KVM_KVMCLOCK_CTRL | ioctl（dir=-） | type=KVMIO nr=0xad size=0 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1376:KVM_KVMCLOCK_CTRL | KVM_KVMCLOCK_CTRL |
| KVM_ARM_VCPU_INIT | ioctl（dir=W） | type=KVMIO nr=0xae size=struct kvm_vcpu_init | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1377:KVM_ARM_VCPU_INIT | KVM_ARM_VCPU_INIT |
| KVM_ARM_PREFERRED_TARGET | ioctl（dir=R） | type=KVMIO nr=0xaf size=struct kvm_vcpu_init | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1378:KVM_ARM_PREFERRED_TARGET | KVM_ARM_PREFERRED_TARGET |
| KVM_GET_REG_LIST | ioctl（dir=W） | type=KVMIO nr=0xb1 size=struct kvm_s390_mem_op | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1379:KVM_GET_REG_LIST | KVM_GET_REG_LIST |
| KVM_S390_MEM_OP | ioctl（dir=W） | type=KVMIO nr=0xb1 size=struct kvm_s390_mem_op | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1381:KVM_S390_MEM_OP | KVM_S390_MEM_OP |
| KVM_S390_GET_SKEYS | ioctl（dir=W） | type=KVMIO nr=0xb2 size=struct kvm_s390_skeys | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1383:KVM_S390_GET_SKEYS | KVM_S390_GET_SKEYS |
| KVM_S390_SET_SKEYS | ioctl（dir=W） | type=KVMIO nr=0xb3 size=struct kvm_s390_skeys | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1384:KVM_S390_SET_SKEYS | KVM_S390_SET_SKEYS |
| KVM_S390_IRQ | ioctl（dir=W） | type=KVMIO nr=0xb4 size=struct kvm_s390_irq | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1386:KVM_S390_IRQ | KVM_S390_IRQ |
| KVM_S390_SET_IRQ_STATE | ioctl（dir=W） | type=KVMIO nr=0xb5 size=struct kvm_s390_irq_state | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1388:KVM_S390_SET_IRQ_STATE | KVM_S390_SET_IRQ_STATE |
| KVM_S390_GET_IRQ_STATE | ioctl（dir=W） | type=KVMIO nr=0xb6 size=struct kvm_s390_irq_state | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1389:KVM_S390_GET_IRQ_STATE | KVM_S390_GET_IRQ_STATE |
| KVM_SMI | ioctl（dir=-） | type=KVMIO nr=0xb7 size=0 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1391:KVM_SMI | KVM_SMI |
| KVM_S390_GET_CMMA_BITS | ioctl（dir=W） | type=KVMIO nr=0xb9 size=struct kvm_s390_cmma_log | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1393:KVM_S390_GET_CMMA_BITS | KVM_S390_GET_CMMA_BITS |
| KVM_S390_SET_CMMA_BITS | ioctl（dir=W） | type=KVMIO nr=0xb9 size=struct kvm_s390_cmma_log | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1394:KVM_S390_SET_CMMA_BITS | KVM_S390_SET_CMMA_BITS |
| KVM_MEMORY_ENCRYPT_OP | ioctl（dir=R） | type=KVMIO nr=0xbb size=struct kvm_enc_region | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1396:KVM_MEMORY_ENCRYPT_OP | KVM_MEMORY_ENCRYPT_OP |
| KVM_MEMORY_ENCRYPT_REG_REGION | ioctl（dir=R） | type=KVMIO nr=0xbb size=struct kvm_enc_region | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1403:KVM_MEMORY_ENCRYPT_REG_REGION | KVM_MEMORY_ENCRYPT_REG_REGION |
| KVM_MEMORY_ENCRYPT_UNREG_REGION | ioctl（dir=R） | type=KVMIO nr=0xbc size=struct kvm_enc_region | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1404:KVM_MEMORY_ENCRYPT_UNREG_REGION | KVM_MEMORY_ENCRYPT_UNREG_REGION |
| KVM_HYPERV_EVENTFD | ioctl（dir=W） | type=KVMIO nr=0xbd size=struct kvm_hyperv_eventfd | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1407:KVM_HYPERV_EVENTFD | KVM_HYPERV_EVENTFD |
| KVM_GET_NESTED_STATE | ioctl（dir=W） | type=KVMIO nr=0xbf size=struct kvm_nested_state | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1410:KVM_GET_NESTED_STATE | KVM_GET_NESTED_STATE |
| KVM_SET_NESTED_STATE | ioctl（dir=W） | type=KVMIO nr=0xbf size=struct kvm_nested_state | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1411:KVM_SET_NESTED_STATE | KVM_SET_NESTED_STATE |
| KVM_CLEAR_DIRTY_LOG | ioctl（dir=W） | type=KVMIO nr=0xc2 size=int | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1414:KVM_CLEAR_DIRTY_LOG | KVM_CLEAR_DIRTY_LOG |
| KVM_GET_SUPPORTED_HV_CPUID | ioctl（dir=W） | type=KVMIO nr=0xc2 size=int | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1417:KVM_GET_SUPPORTED_HV_CPUID | KVM_GET_SUPPORTED_HV_CPUID |
| KVM_ARM_VCPU_FINALIZE | ioctl（dir=W） | type=KVMIO nr=0xc2 size=int | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1420:KVM_ARM_VCPU_FINALIZE | KVM_ARM_VCPU_FINALIZE |
| KVM_S390_NORMAL_RESET | ioctl（dir=-） | type=KVMIO nr=0xc3 size=0 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1423:KVM_S390_NORMAL_RESET | KVM_S390_NORMAL_RESET |
| KVM_S390_CLEAR_RESET | ioctl（dir=-） | type=KVMIO nr=0xc4 size=0 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1424:KVM_S390_CLEAR_RESET | KVM_S390_CLEAR_RESET |
| KVM_S390_PV_COMMAND | ioctl（dir=W） | type=KVMIO nr=0xc6 size=struct kvm_msr_filter | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1427:KVM_S390_PV_COMMAND | KVM_S390_PV_COMMAND |
| KVM_X86_SET_MSR_FILTER | ioctl（dir=W） | type=KVMIO nr=0xc6 size=struct kvm_msr_filter | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1430:KVM_X86_SET_MSR_FILTER | KVM_X86_SET_MSR_FILTER |
| KVM_RESET_DIRTY_RINGS | ioctl（dir=-） | type=KVMIO nr=0xc7 size=0 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1433:KVM_RESET_DIRTY_RINGS | KVM_RESET_DIRTY_RINGS |
| KVM_XEN_HVM_GET_ATTR | ioctl（dir=W） | type=KVMIO nr=0xc9 size=struct kvm_xen_hvm_attr | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1436:KVM_XEN_HVM_GET_ATTR | KVM_XEN_HVM_GET_ATTR |
| KVM_XEN_HVM_SET_ATTR | ioctl（dir=W） | type=KVMIO nr=0xc9 size=struct kvm_xen_hvm_attr | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1437:KVM_XEN_HVM_SET_ATTR | KVM_XEN_HVM_SET_ATTR |
| KVM_XEN_VCPU_GET_ATTR | ioctl（dir=W） | type=KVMIO nr=0xcb size=struct kvm_xen_vcpu_attr | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1440:KVM_XEN_VCPU_GET_ATTR | KVM_XEN_VCPU_GET_ATTR |
| KVM_XEN_VCPU_SET_ATTR | ioctl（dir=W） | type=KVMIO nr=0xcb size=struct kvm_xen_vcpu_attr | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1441:KVM_XEN_VCPU_SET_ATTR | KVM_XEN_VCPU_SET_ATTR |
| KVM_XEN_HVM_EVTCHN_SEND | ioctl（dir=W） | type=KVMIO nr=0xd0 size=struct kvm_irq_routing_xen_evtchn | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1444:KVM_XEN_HVM_EVTCHN_SEND | KVM_XEN_HVM_EVTCHN_SEND |
| KVM_GET_SREGS2 | ioctl（dir=R） | type=KVMIO nr=0xcc size=struct kvm_sregs2 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1446:KVM_GET_SREGS2 | KVM_GET_SREGS2 |
| KVM_SET_SREGS2 | ioctl（dir=W） | type=KVMIO nr=0xcd size=struct kvm_sregs2 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1447:KVM_SET_SREGS2 | KVM_SET_SREGS2 |
| KVM_GET_STATS_FD | ioctl（dir=-） | type=KVMIO nr=0xce size=0 | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1583:KVM_GET_STATS_FD | KVM_GET_STATS_FD |
| KVM_GET_XSAVE2 | ioctl（dir=R） | type=KVMIO nr=0xcf size=struct kvm_xsave | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1586:KVM_GET_XSAVE2 | KVM_GET_XSAVE2 |
| KVM_S390_PV_CPU_COMMAND | ioctl（dir=W） | type=KVMIO nr=0xd1 size=struct kvm_s390_zpci_op | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1589:KVM_S390_PV_CPU_COMMAND | KVM_S390_PV_CPU_COMMAND |
| KVM_X86_NOTIFY_VMEXIT_ENABLED | ioctl（dir=W） | type=KVMIO nr=0xd1 size=struct kvm_s390_zpci_op | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1592:KVM_X86_NOTIFY_VMEXIT_ENABLED | KVM_X86_NOTIFY_VMEXIT_ENABLED |
| KVM_X86_NOTIFY_VMEXIT_USER | ioctl（dir=W） | type=KVMIO nr=0xd1 size=struct kvm_s390_zpci_op | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1593:KVM_X86_NOTIFY_VMEXIT_USER | KVM_X86_NOTIFY_VMEXIT_USER |
| KVM_S390_ZPCI_OP | ioctl（dir=W） | type=KVMIO nr=0xd1 size=struct kvm_s390_zpci_op | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1596:KVM_S390_ZPCI_OP | KVM_S390_ZPCI_OP |
| KVM_SET_MEMORY_ATTRIBUTES | ioctl（dir=W） | type=KVMIO nr=0xd2 size=struct kvm_memory_attributes | include/uapi/linux/kvm.h | AI 可经 ioctl 控制该设备 | 1599:KVM_SET_MEMORY_ATTRIBUTES | KVM_SET_MEMORY_ATTRIBUTES |
| LIRC_CAN_SET_REC_FILTER | ioctl（dir=R） | type='i' nr=0x00000000 size=__u32 | include/uapi/linux/lirc.h | AI 可经 ioctl 控制该设备 | 91:LIRC_CAN_SET_REC_FILTER | LIRC_CAN_SET_REC_FILTER |
| LIRC_CAN_NOTIFY_DECODE | ioctl（dir=R） | type='i' nr=0x00000000 size=__u32 | include/uapi/linux/lirc.h | AI 可经 ioctl 控制该设备 | 92:LIRC_CAN_NOTIFY_DECODE | LIRC_CAN_NOTIFY_DECODE |
| LIRC_GET_FEATURES | ioctl（dir=R） | type='i' nr=0x00000000 size=__u32 | include/uapi/linux/lirc.h | AI 可经 ioctl 控制该设备 | 96:LIRC_GET_FEATURES | LIRC_GET_FEATURES |
| LIRC_GET_SEND_MODE | ioctl（dir=R） | type='i' nr=0x00000001 size=__u32 | include/uapi/linux/lirc.h | AI 可经 ioctl 控制该设备 | 98:LIRC_GET_SEND_MODE | LIRC_GET_SEND_MODE |
| LIRC_GET_REC_MODE | ioctl（dir=R） | type='i' nr=0x00000002 size=__u32 | include/uapi/linux/lirc.h | AI 可经 ioctl 控制该设备 | 99:LIRC_GET_REC_MODE | LIRC_GET_REC_MODE |
| LIRC_GET_REC_RESOLUTION | ioctl（dir=R） | type='i' nr=0x00000007 size=__u32 | include/uapi/linux/lirc.h | AI 可经 ioctl 控制该设备 | 100:LIRC_GET_REC_RESOLUTION | LIRC_GET_REC_RESOLUTION |
| LIRC_GET_MIN_TIMEOUT | ioctl（dir=R） | type='i' nr=0x00000008 size=__u32 | include/uapi/linux/lirc.h | AI 可经 ioctl 控制该设备 | 102:LIRC_GET_MIN_TIMEOUT | LIRC_GET_MIN_TIMEOUT |
| LIRC_GET_MAX_TIMEOUT | ioctl（dir=R） | type='i' nr=0x00000009 size=__u32 | include/uapi/linux/lirc.h | AI 可经 ioctl 控制该设备 | 103:LIRC_GET_MAX_TIMEOUT | LIRC_GET_MAX_TIMEOUT |
| LIRC_GET_LENGTH | ioctl（dir=R） | type='i' nr=0x0000000f size=__u32 | include/uapi/linux/lirc.h | AI 可经 ioctl 控制该设备 | 106:LIRC_GET_LENGTH | LIRC_GET_LENGTH |
| LIRC_SET_SEND_MODE | ioctl（dir=W） | type='i' nr=0x00000011 size=__u32 | include/uapi/linux/lirc.h | AI 可经 ioctl 控制该设备 | 108:LIRC_SET_SEND_MODE | LIRC_SET_SEND_MODE |
| LIRC_SET_REC_MODE | ioctl（dir=W） | type='i' nr=0x00000012 size=__u32 | include/uapi/linux/lirc.h | AI 可经 ioctl 控制该设备 | 109:LIRC_SET_REC_MODE | LIRC_SET_REC_MODE |
| LIRC_SET_SEND_CARRIER | ioctl（dir=W） | type='i' nr=0x00000013 size=__u32 | include/uapi/linux/lirc.h | AI 可经 ioctl 控制该设备 | 111:LIRC_SET_SEND_CARRIER | LIRC_SET_SEND_CARRIER |
| LIRC_SET_REC_CARRIER | ioctl（dir=W） | type='i' nr=0x00000014 size=__u32 | include/uapi/linux/lirc.h | AI 可经 ioctl 控制该设备 | 112:LIRC_SET_REC_CARRIER | LIRC_SET_REC_CARRIER |
| LIRC_SET_SEND_DUTY_CYCLE | ioctl（dir=W） | type='i' nr=0x00000015 size=__u32 | include/uapi/linux/lirc.h | AI 可经 ioctl 控制该设备 | 113:LIRC_SET_SEND_DUTY_CYCLE | LIRC_SET_SEND_DUTY_CYCLE |
| LIRC_SET_TRANSMITTER_MASK | ioctl（dir=W） | type='i' nr=0x00000017 size=__u32 | include/uapi/linux/lirc.h | AI 可经 ioctl 控制该设备 | 114:LIRC_SET_TRANSMITTER_MASK | LIRC_SET_TRANSMITTER_MASK |
| LIRC_SET_REC_TIMEOUT | ioctl（dir=W） | type='i' nr=0x00000018 size=__u32 | include/uapi/linux/lirc.h | AI 可经 ioctl 控制该设备 | 121:LIRC_SET_REC_TIMEOUT | LIRC_SET_REC_TIMEOUT |
| LIRC_SET_REC_TIMEOUT_REPORTS | ioctl（dir=W） | type='i' nr=0x00000019 size=__u32 | include/uapi/linux/lirc.h | AI 可经 ioctl 控制该设备 | 124:LIRC_SET_REC_TIMEOUT_REPORTS | LIRC_SET_REC_TIMEOUT_REPORTS |
| LIRC_SET_MEASURE_CARRIER_MODE | ioctl（dir=W） | type='i' nr=0x0000001d size=__u32 | include/uapi/linux/lirc.h | AI 可经 ioctl 控制该设备 | 130:LIRC_SET_MEASURE_CARRIER_MODE | LIRC_SET_MEASURE_CARRIER_MODE |
| LIRC_SET_REC_CARRIER_RANGE | ioctl（dir=W） | type='i' nr=0x0000001f size=__u32 | include/uapi/linux/lirc.h | AI 可经 ioctl 控制该设备 | 136:LIRC_SET_REC_CARRIER_RANGE | LIRC_SET_REC_CARRIER_RANGE |
| LIRC_SET_WIDEBAND_RECEIVER | ioctl（dir=W） | type='i' nr=0x00000023 size=__u32 | include/uapi/linux/lirc.h | AI 可经 ioctl 控制该设备 | 138:LIRC_SET_WIDEBAND_RECEIVER | LIRC_SET_WIDEBAND_RECEIVER |
| LIRC_GET_REC_TIMEOUT | ioctl（dir=R） | type='i' nr=0x00000024 size=__u32 | include/uapi/linux/lirc.h | AI 可经 ioctl 控制该设备 | 144:LIRC_GET_REC_TIMEOUT | LIRC_GET_REC_TIMEOUT |
| LOADPIN_IOC_SET_TRUSTED_VERITY_DIGESTS | ioctl（dir=W） | type=LOADPIN_IOC_MAGIC nr=0x00 size=unsigned int | include/uapi/linux/loadpin.h | AI 可经 ioctl 控制该设备 | 20:LOADPIN_IOC_SET_TRUSTED_VERITY_DIGESTS | LOADPIN_IOC_SET_TRUSTED_VERITY_DIGESTS |
| LPGETSTATUS | ioctl（dir=W） | type=0x6 nr=0xf size=__s64[2] | include/uapi/linux/lp.h | AI 可经 ioctl 控制该设备 | 87:LPGETSTATUS | LPGETSTATUS |
| LPRESET | ioctl（dir=W） | type=0x6 nr=0xf size=__s64[2] | include/uapi/linux/lp.h | AI 可经 ioctl 控制该设备 | 88:LPRESET | LPRESET |
| LPGETSTATS | ioctl（dir=W） | type=0x6 nr=0xf size=__s64[2] | include/uapi/linux/lp.h | AI 可经 ioctl 控制该设备 | 90:LPGETSTATS | LPGETSTATS |
| LPGETFLAGS | ioctl（dir=W） | type=0x6 nr=0xf size=__s64[2] | include/uapi/linux/lp.h | AI 可经 ioctl 控制该设备 | 92:LPGETFLAGS | LPGETFLAGS |
| LPSETTIMEOUT_OLD | ioctl（dir=W） | type=0x6 nr=0xf size=__s64[2] | include/uapi/linux/lp.h | AI 可经 ioctl 控制该设备 | 93:LPSETTIMEOUT_OLD | LPSETTIMEOUT_OLD |
| LPSETTIMEOUT_NEW | ioctl（dir=W） | type=0x6 nr=0xf size=__s64[2] | include/uapi/linux/lp.h | AI 可经 ioctl 控制该设备 | 94:LPSETTIMEOUT_NEW | LPSETTIMEOUT_NEW |
| MATROXFB_OUTPUT_PRIMARY | ioctl（dir=W） | type='n' nr=0xFA size=size_t | include/uapi/linux/matroxfb.h | AI 可经 ioctl 控制该设备 | 12:MATROXFB_OUTPUT_PRIMARY | MATROXFB_OUTPUT_PRIMARY |
| MATROXFB_OUTPUT_SECONDARY | ioctl（dir=W） | type='n' nr=0xFA size=size_t | include/uapi/linux/matroxfb.h | AI 可经 ioctl 控制该设备 | 13:MATROXFB_OUTPUT_SECONDARY | MATROXFB_OUTPUT_SECONDARY |
| MATROXFB_OUTPUT_DFP | ioctl（dir=W） | type='n' nr=0xFA size=size_t | include/uapi/linux/matroxfb.h | AI 可经 ioctl 控制该设备 | 14:MATROXFB_OUTPUT_DFP | MATROXFB_OUTPUT_DFP |
| MATROXFB_OUTPUT_MODE_PAL | ioctl（dir=W） | type='n' nr=0xFA size=size_t | include/uapi/linux/matroxfb.h | AI 可经 ioctl 控制该设备 | 16:MATROXFB_OUTPUT_MODE_PAL | MATROXFB_OUTPUT_MODE_PAL |
| MATROXFB_OUTPUT_MODE_NTSC | ioctl（dir=W） | type='n' nr=0xFA size=size_t | include/uapi/linux/matroxfb.h | AI 可经 ioctl 控制该设备 | 17:MATROXFB_OUTPUT_MODE_NTSC | MATROXFB_OUTPUT_MODE_NTSC |
| MATROXFB_OUTPUT_MODE_MONITOR | ioctl（dir=W） | type='n' nr=0xFA size=size_t | include/uapi/linux/matroxfb.h | AI 可经 ioctl 控制该设备 | 18:MATROXFB_OUTPUT_MODE_MONITOR | MATROXFB_OUTPUT_MODE_MONITOR |
| MATROXFB_SET_OUTPUT_MODE | ioctl（dir=W） | type='n' nr=0xFA size=size_t | include/uapi/linux/matroxfb.h | AI 可经 ioctl 控制该设备 | 20:MATROXFB_SET_OUTPUT_MODE | MATROXFB_SET_OUTPUT_MODE |
| MATROXFB_GET_OUTPUT_MODE | ioctl（dir=W） | type='n' nr=0xF8 size=size_t | include/uapi/linux/matroxfb.h | AI 可经 ioctl 控制该设备 | 21:MATROXFB_GET_OUTPUT_MODE | MATROXFB_GET_OUTPUT_MODE |
| MATROXFB_OUTPUT_CONN_PRIMARY | ioctl（dir=W） | type='n' nr=0xF8 size=size_t | include/uapi/linux/matroxfb.h | AI 可经 ioctl 控制该设备 | 24:MATROXFB_OUTPUT_CONN_PRIMARY | MATROXFB_OUTPUT_CONN_PRIMARY |
| MATROXFB_OUTPUT_CONN_SECONDARY | ioctl（dir=W） | type='n' nr=0xF8 size=size_t | include/uapi/linux/matroxfb.h | AI 可经 ioctl 控制该设备 | 25:MATROXFB_OUTPUT_CONN_SECONDARY | MATROXFB_OUTPUT_CONN_SECONDARY |
| MATROXFB_OUTPUT_CONN_DFP | ioctl（dir=W） | type='n' nr=0xF8 size=size_t | include/uapi/linux/matroxfb.h | AI 可经 ioctl 控制该设备 | 26:MATROXFB_OUTPUT_CONN_DFP | MATROXFB_OUTPUT_CONN_DFP |
| MATROXFB_SET_OUTPUT_CONNECTION | ioctl（dir=W） | type='n' nr=0xF8 size=size_t | include/uapi/linux/matroxfb.h | AI 可经 ioctl 控制该设备 | 28:MATROXFB_SET_OUTPUT_CONNECTION | MATROXFB_SET_OUTPUT_CONNECTION |
| MATROXFB_GET_OUTPUT_CONNECTION | ioctl（dir=R） | type='n' nr=0xF8 size=size_t | include/uapi/linux/matroxfb.h | AI 可经 ioctl 控制该设备 | 30:MATROXFB_GET_OUTPUT_CONNECTION | MATROXFB_GET_OUTPUT_CONNECTION |
| MATROXFB_GET_AVAILABLE_OUTPUTS | ioctl（dir=R） | type='n' nr=0xF9 size=size_t | include/uapi/linux/matroxfb.h | AI 可经 ioctl 控制该设备 | 32:MATROXFB_GET_AVAILABLE_OUTPUTS | MATROXFB_GET_AVAILABLE_OUTPUTS |
| MATROXFB_GET_ALL_OUTPUTS | ioctl（dir=R） | type='n' nr=0xFB size=size_t | include/uapi/linux/matroxfb.h | AI 可经 ioctl 控制该设备 | 34:MATROXFB_GET_ALL_OUTPUTS | MATROXFB_GET_ALL_OUTPUTS |
| MEDIA_IOC_ENUM_LINKS | ioctl（dir=-） | type='\|' nr=0x80 size=0 | include/uapi/linux/media.h | AI 可经 ioctl 控制该设备 | 373:MEDIA_IOC_ENUM_LINKS | MEDIA_IOC_ENUM_LINKS |
| MEDIA_IOC_SETUP_LINK | ioctl（dir=-） | type='\|' nr=0x80 size=0 | include/uapi/linux/media.h | AI 可经 ioctl 控制该设备 | 374:MEDIA_IOC_SETUP_LINK | MEDIA_IOC_SETUP_LINK |
| MEDIA_IOC_G_TOPOLOGY | ioctl（dir=-） | type='\|' nr=0x80 size=0 | include/uapi/linux/media.h | AI 可经 ioctl 控制该设备 | 375:MEDIA_IOC_G_TOPOLOGY | MEDIA_IOC_G_TOPOLOGY |
| MEDIA_IOC_REQUEST_ALLOC | ioctl（dir=-） | type='\|' nr=0x80 size=0 | include/uapi/linux/media.h | AI 可经 ioctl 控制该设备 | 376:MEDIA_IOC_REQUEST_ALLOC | MEDIA_IOC_REQUEST_ALLOC |
| MEDIA_REQUEST_IOC_QUEUE | ioctl（dir=-） | type='\|' nr=0x80 size=0 | include/uapi/linux/media.h | AI 可经 ioctl 控制该设备 | 382:MEDIA_REQUEST_IOC_QUEUE | MEDIA_REQUEST_IOC_QUEUE |
| MEDIA_REQUEST_IOC_REINIT | ioctl（dir=-） | type='\|' nr=0x81 size=0 | include/uapi/linux/media.h | AI 可经 ioctl 控制该设备 | 383:MEDIA_REQUEST_IOC_REINIT | MEDIA_REQUEST_IOC_REINIT |
| IOCTL_MEI_NOTIFY_SET | ioctl（dir=W） | type='H' nr=0x02 size=__u32 | include/uapi/linux/mei.h | AI 可经 ioctl 控制该设备 | 57:IOCTL_MEI_NOTIFY_SET | IOCTL_MEI_NOTIFY_SET |
| IOCTL_MEI_NOTIFY_GET | ioctl（dir=R） | type='H' nr=0x03 size=__u32 | include/uapi/linux/mei.h | AI 可经 ioctl 控制该设备 | 67:IOCTL_MEI_NOTIFY_GET | IOCTL_MEI_NOTIFY_GET |
| MMTIMER_IOCTL_BASE | ioctl（dir=-） | type=MMTIMER_IOCTL_BASE nr=0 size=0 | include/uapi/linux/mmtimer.h | AI 可经 ioctl 控制该设备 | 48:MMTIMER_IOCTL_BASE | MMTIMER_IOCTL_BASE |
| MMTIMER_GETOFFSET | ioctl（dir=-） | type=MMTIMER_IOCTL_BASE nr=0 size=0 | include/uapi/linux/mmtimer.h | AI 可经 ioctl 控制该设备 | 50:MMTIMER_GETOFFSET | MMTIMER_GETOFFSET |
| MMTIMER_GETRES | ioctl（dir=R） | type=MMTIMER_IOCTL_BASE nr=1 size=unsigned long | include/uapi/linux/mmtimer.h | AI 可经 ioctl 控制该设备 | 51:MMTIMER_GETRES | MMTIMER_GETRES |
| MMTIMER_GETFREQ | ioctl（dir=R） | type=MMTIMER_IOCTL_BASE nr=2 size=unsigned long | include/uapi/linux/mmtimer.h | AI 可经 ioctl 控制该设备 | 52:MMTIMER_GETFREQ | MMTIMER_GETFREQ |
| MMTIMER_GETBITS | ioctl（dir=-） | type=MMTIMER_IOCTL_BASE nr=4 size=0 | include/uapi/linux/mmtimer.h | AI 可经 ioctl 控制该设备 | 53:MMTIMER_GETBITS | MMTIMER_GETBITS |
| MMTIMER_MMAPAVAIL | ioctl（dir=-） | type=MMTIMER_IOCTL_BASE nr=6 size=0 | include/uapi/linux/mmtimer.h | AI 可经 ioctl 控制该设备 | 54:MMTIMER_MMAPAVAIL | MMTIMER_MMAPAVAIL |
| MMTIMER_GETCOUNTER | ioctl（dir=R） | type=MMTIMER_IOCTL_BASE nr=9 size=unsigned long | include/uapi/linux/mmtimer.h | AI 可经 ioctl 控制该设备 | 55:MMTIMER_GETCOUNTER | MMTIMER_GETCOUNTER |
| FAT_STATE_DIRTY | ioctl（dir=R） | type='r' nr=1 size=struct __fat_dirent[2] | include/uapi/linux/msdos_fs.h | AI 可经 ioctl 控制该设备 | 88:FAT_STATE_DIRTY | FAT_STATE_DIRTY |
| VFAT_IOCTL_READDIR_BOTH | ioctl（dir=R） | type='r' nr=1 size=struct __fat_dirent[2] | include/uapi/linux/msdos_fs.h | AI 可经 ioctl 控制该设备 | 100:VFAT_IOCTL_READDIR_BOTH | VFAT_IOCTL_READDIR_BOTH |
| VFAT_IOCTL_READDIR_SHORT | ioctl（dir=R） | type='r' nr=2 size=struct __fat_dirent[2] | include/uapi/linux/msdos_fs.h | AI 可经 ioctl 控制该设备 | 101:VFAT_IOCTL_READDIR_SHORT | VFAT_IOCTL_READDIR_SHORT |
| FAT_IOCTL_GET_ATTRIBUTES | ioctl（dir=R） | type='r' nr=0x10 size=__u32 | include/uapi/linux/msdos_fs.h | AI 可经 ioctl 控制该设备 | 103:FAT_IOCTL_GET_ATTRIBUTES | FAT_IOCTL_GET_ATTRIBUTES |
| FAT_IOCTL_SET_ATTRIBUTES | ioctl（dir=W） | type='r' nr=0x11 size=__u32 | include/uapi/linux/msdos_fs.h | AI 可经 ioctl 控制该设备 | 104:FAT_IOCTL_SET_ATTRIBUTES | FAT_IOCTL_SET_ATTRIBUTES |
| FAT_IOCTL_GET_VOLUME_ID | ioctl（dir=R） | type='r' nr=0x13 size=__u32 | include/uapi/linux/msdos_fs.h | AI 可经 ioctl 控制该设备 | 106:FAT_IOCTL_GET_VOLUME_ID | FAT_IOCTL_GET_VOLUME_ID |
| MSHV_CREATE_PARTITION | ioctl（dir=W） | type=MSHV_IOCTL nr=0x00 size=struct mshv_create_partition | include/uapi/linux/mshv.h | AI 可经 ioctl 控制该设备 | 56:MSHV_CREATE_PARTITION | MSHV_CREATE_PARTITION |
| MSHV_INITIALIZE_PARTITION | ioctl（dir=-） | type=MSHV_IOCTL nr=0x00 size=0 | include/uapi/linux/mshv.h | AI 可经 ioctl 控制该设备 | 212:MSHV_INITIALIZE_PARTITION | MSHV_INITIALIZE_PARTITION |
| MSHV_CREATE_VP | ioctl（dir=W） | type=MSHV_IOCTL nr=0x01 size=struct mshv_create_vp | include/uapi/linux/mshv.h | AI 可经 ioctl 控制该设备 | 213:MSHV_CREATE_VP | MSHV_CREATE_VP |
| MSHV_SET_GUEST_MEMORY | ioctl（dir=W） | type=MSHV_IOCTL nr=0x02 size=struct mshv_user_mem_region | include/uapi/linux/mshv.h | AI 可经 ioctl 控制该设备 | 214:MSHV_SET_GUEST_MEMORY | MSHV_SET_GUEST_MEMORY |
| MSHV_IRQFD | ioctl（dir=W） | type=MSHV_IOCTL nr=0x03 size=struct mshv_user_irqfd | include/uapi/linux/mshv.h | AI 可经 ioctl 控制该设备 | 215:MSHV_IRQFD | MSHV_IRQFD |
| MSHV_IOEVENTFD | ioctl（dir=W） | type=MSHV_IOCTL nr=0x04 size=struct mshv_user_ioeventfd | include/uapi/linux/mshv.h | AI 可经 ioctl 控制该设备 | 216:MSHV_IOEVENTFD | MSHV_IOEVENTFD |
| MSHV_SET_MSI_ROUTING | ioctl（dir=W） | type=MSHV_IOCTL nr=0x05 size=struct mshv_user_irq_table | include/uapi/linux/mshv.h | AI 可经 ioctl 控制该设备 | 217:MSHV_SET_MSI_ROUTING | MSHV_SET_MSI_ROUTING |
| MSHV_RUN_VP | ioctl（dir=R） | type=MSHV_IOCTL nr=0x00 size=struct mshv_run_vp | include/uapi/linux/mshv.h | AI 可经 ioctl 控制该设备 | 282:MSHV_RUN_VP | MSHV_RUN_VP |
| MT_ISFTAPE_UNKNOWN | ioctl（dir=W） | type='m' nr=1 size=struct mtop | include/uapi/linux/mtio.h | AI 可经 ioctl 控制该设备 | 117:MT_ISFTAPE_UNKNOWN | MT_ISFTAPE_UNKNOWN |
| MT_ISFTAPE_FLAG | ioctl（dir=W） | type='m' nr=1 size=struct mtop | include/uapi/linux/mtio.h | AI 可经 ioctl 控制该设备 | 118:MT_ISFTAPE_FLAG | MT_ISFTAPE_FLAG |
| MTIOCTOP | ioctl（dir=W） | type='m' nr=1 size=struct mtop | include/uapi/linux/mtio.h | AI 可经 ioctl 控制该设备 | 129:MTIOCTOP | MTIOCTOP |
| MTIOCGET | ioctl（dir=R） | type='m' nr=2 size=struct mtget | include/uapi/linux/mtio.h | AI 可经 ioctl 控制该设备 | 130:MTIOCGET | MTIOCGET |
| MTIOCPOS | ioctl（dir=R） | type='m' nr=3 size=struct mtpos | include/uapi/linux/mtio.h | AI 可经 ioctl 控制该设备 | 131:MTIOCPOS | MTIOCPOS |
| _UAPILINUX_NBD_H | ioctl（dir=-） | type=0xab nr=0 size=0 | include/uapi/linux/nbd.h | AI 可经 ioctl 控制该设备 | 19:_UAPILINUX_NBD_H | _UAPILINUX_NBD_H |
| NBD_SET_SOCK | ioctl（dir=-） | type=0xab nr=0 size=0 | include/uapi/linux/nbd.h | AI 可经 ioctl 控制该设备 | 23:NBD_SET_SOCK | NBD_SET_SOCK |
| NBD_SET_BLKSIZE | ioctl（dir=-） | type=0xab nr=1 size=0 | include/uapi/linux/nbd.h | AI 可经 ioctl 控制该设备 | 24:NBD_SET_BLKSIZE | NBD_SET_BLKSIZE |
| NBD_SET_SIZE | ioctl（dir=-） | type=0xab nr=2 size=0 | include/uapi/linux/nbd.h | AI 可经 ioctl 控制该设备 | 25:NBD_SET_SIZE | NBD_SET_SIZE |
| NBD_DO_IT | ioctl（dir=-） | type=0xab nr=3 size=0 | include/uapi/linux/nbd.h | AI 可经 ioctl 控制该设备 | 26:NBD_DO_IT | NBD_DO_IT |
| NBD_CLEAR_SOCK | ioctl（dir=-） | type=0xab nr=4 size=0 | include/uapi/linux/nbd.h | AI 可经 ioctl 控制该设备 | 27:NBD_CLEAR_SOCK | NBD_CLEAR_SOCK |
| NBD_CLEAR_QUE | ioctl（dir=-） | type=0xab nr=5 size=0 | include/uapi/linux/nbd.h | AI 可经 ioctl 控制该设备 | 28:NBD_CLEAR_QUE | NBD_CLEAR_QUE |
| NBD_PRINT_DEBUG | ioctl（dir=-） | type=0xab nr=6 size=0 | include/uapi/linux/nbd.h | AI 可经 ioctl 控制该设备 | 29:NBD_PRINT_DEBUG | NBD_PRINT_DEBUG |
| NBD_SET_SIZE_BLOCKS | ioctl（dir=-） | type=0xab nr=7 size=0 | include/uapi/linux/nbd.h | AI 可经 ioctl 控制该设备 | 30:NBD_SET_SIZE_BLOCKS | NBD_SET_SIZE_BLOCKS |
| NBD_DISCONNECT | ioctl（dir=-） | type=0xab nr=8 size=0 | include/uapi/linux/nbd.h | AI 可经 ioctl 控制该设备 | 31:NBD_DISCONNECT | NBD_DISCONNECT |
| NBD_SET_TIMEOUT | ioctl（dir=-） | type=0xab nr=9 size=0 | include/uapi/linux/nbd.h | AI 可经 ioctl 控制该设备 | 32:NBD_SET_TIMEOUT | NBD_SET_TIMEOUT |
| NBD_SET_FLAGS | ioctl（dir=-） | type=0xab nr=10 size=0 | include/uapi/linux/nbd.h | AI 可经 ioctl 控制该设备 | 33:NBD_SET_FLAGS | NBD_SET_FLAGS |
| NILFS_IOCTL_IDENT | ioctl（dir=W） | type=NILFS_IOCTL_IDENT nr=0x80 size=struct nilfs_cpmode | include/uapi/linux/nilfs2_api.h | AI 可经 ioctl 控制该设备 | 264:NILFS_IOCTL_IDENT | NILFS_IOCTL_IDENT |
| NILFS_IOCTL_CHANGE_CPMODE | ioctl（dir=W） | type=NILFS_IOCTL_IDENT nr=0x80 size=struct nilfs_cpmode | include/uapi/linux/nilfs2_api.h | AI 可经 ioctl 控制该设备 | 266:NILFS_IOCTL_CHANGE_CPMODE | NILFS_IOCTL_CHANGE_CPMODE |
| NILFS_IOCTL_DELETE_CHECKPOINT | ioctl（dir=W） | type=NILFS_IOCTL_IDENT nr=0x81 size=__u64 | include/uapi/linux/nilfs2_api.h | AI 可经 ioctl 控制该设备 | 268:NILFS_IOCTL_DELETE_CHECKPOINT | NILFS_IOCTL_DELETE_CHECKPOINT |
| NILFS_IOCTL_GET_CPINFO | ioctl（dir=R） | type=NILFS_IOCTL_IDENT nr=0x82 size=struct nilfs_argv | include/uapi/linux/nilfs2_api.h | AI 可经 ioctl 控制该设备 | 270:NILFS_IOCTL_GET_CPINFO | NILFS_IOCTL_GET_CPINFO |
| NILFS_IOCTL_GET_CPSTAT | ioctl（dir=R） | type=NILFS_IOCTL_IDENT nr=0x83 size=struct nilfs_cpstat | include/uapi/linux/nilfs2_api.h | AI 可经 ioctl 控制该设备 | 272:NILFS_IOCTL_GET_CPSTAT | NILFS_IOCTL_GET_CPSTAT |
| NILFS_IOCTL_GET_SUINFO | ioctl（dir=R） | type=NILFS_IOCTL_IDENT nr=0x84 size=struct nilfs_argv | include/uapi/linux/nilfs2_api.h | AI 可经 ioctl 控制该设备 | 274:NILFS_IOCTL_GET_SUINFO | NILFS_IOCTL_GET_SUINFO |
| NILFS_IOCTL_GET_SUSTAT | ioctl（dir=R） | type=NILFS_IOCTL_IDENT nr=0x85 size=struct nilfs_sustat | include/uapi/linux/nilfs2_api.h | AI 可经 ioctl 控制该设备 | 276:NILFS_IOCTL_GET_SUSTAT | NILFS_IOCTL_GET_SUSTAT |
| NILFS_IOCTL_GET_VINFO | ioctl（dir=W） | type=NILFS_IOCTL_IDENT nr=0x88 size=struct nilfs_argv[5] | include/uapi/linux/nilfs2_api.h | AI 可经 ioctl 控制该设备 | 278:NILFS_IOCTL_GET_VINFO | NILFS_IOCTL_GET_VINFO |
| NILFS_IOCTL_GET_BDESCS | ioctl（dir=W） | type=NILFS_IOCTL_IDENT nr=0x88 size=struct nilfs_argv[5] | include/uapi/linux/nilfs2_api.h | AI 可经 ioctl 控制该设备 | 280:NILFS_IOCTL_GET_BDESCS | NILFS_IOCTL_GET_BDESCS |
| NILFS_IOCTL_CLEAN_SEGMENTS | ioctl（dir=W） | type=NILFS_IOCTL_IDENT nr=0x88 size=struct nilfs_argv[5] | include/uapi/linux/nilfs2_api.h | AI 可经 ioctl 控制该设备 | 282:NILFS_IOCTL_CLEAN_SEGMENTS | NILFS_IOCTL_CLEAN_SEGMENTS |
| NILFS_IOCTL_SYNC | ioctl（dir=R） | type=NILFS_IOCTL_IDENT nr=0x8A size=__u64 | include/uapi/linux/nilfs2_api.h | AI 可经 ioctl 控制该设备 | 284:NILFS_IOCTL_SYNC | NILFS_IOCTL_SYNC |
| NILFS_IOCTL_RESIZE | ioctl（dir=W） | type=NILFS_IOCTL_IDENT nr=0x8B size=__u64 | include/uapi/linux/nilfs2_api.h | AI 可经 ioctl 控制该设备 | 286:NILFS_IOCTL_RESIZE | NILFS_IOCTL_RESIZE |
| NILFS_IOCTL_SET_ALLOC_RANGE | ioctl（dir=W） | type=NILFS_IOCTL_IDENT nr=0x8C size=__u64[2] | include/uapi/linux/nilfs2_api.h | AI 可经 ioctl 控制该设备 | 288:NILFS_IOCTL_SET_ALLOC_RANGE | NILFS_IOCTL_SET_ALLOC_RANGE |
| NILFS_IOCTL_SET_SUINFO | ioctl（dir=W） | type=NILFS_IOCTL_IDENT nr=0x8D size=struct nilfs_argv | include/uapi/linux/nilfs2_api.h | AI 可经 ioctl 控制该设备 | 290:NILFS_IOCTL_SET_SUINFO | NILFS_IOCTL_SET_SUINFO |
| NE_CREATE_VM | ioctl（dir=R） | type=0xAE nr=0x20 size=__u64 | include/uapi/linux/nitro_enclaves.h | AI 可经 ioctl 控制该设备 | 47:NE_CREATE_VM | NE_CREATE_VM |
| NE_SET_USER_MEMORY_REGION | ioctl（dir=W） | type=0xAE nr=0x23 size=struct ne_user_memory_region | include/uapi/linux/nitro_enclaves.h | AI 可经 ioctl 控制该设备 | 150:NE_SET_USER_MEMORY_REGION | NE_SET_USER_MEMORY_REGION |
| __LINUX_NSFS_H | ioctl（dir=-） | type=NSIO nr=0x1 size=0 | include/uapi/linux/nsfs.h | AI 可经 ioctl 控制该设备 | 3:__LINUX_NSFS_H | __LINUX_NSFS_H |
| NSIO | ioctl（dir=-） | type=NSIO nr=0x1 size=0 | include/uapi/linux/nsfs.h | AI 可经 ioctl 控制该设备 | 8:NSIO | NSIO |
| NS_GET_USERNS | ioctl（dir=-） | type=NSIO nr=0x1 size=0 | include/uapi/linux/nsfs.h | AI 可经 ioctl 控制该设备 | 11:NS_GET_USERNS | NS_GET_USERNS |
| NS_GET_PARENT | ioctl（dir=-） | type=NSIO nr=0x2 size=0 | include/uapi/linux/nsfs.h | AI 可经 ioctl 控制该设备 | 13:NS_GET_PARENT | NS_GET_PARENT |
| NS_GET_NSTYPE | ioctl（dir=-） | type=NSIO nr=0x3 size=0 | include/uapi/linux/nsfs.h | AI 可经 ioctl 控制该设备 | 16:NS_GET_NSTYPE | NS_GET_NSTYPE |
| NS_GET_OWNER_UID | ioctl（dir=-） | type=NSIO nr=0x4 size=0 | include/uapi/linux/nsfs.h | AI 可经 ioctl 控制该设备 | 18:NS_GET_OWNER_UID | NS_GET_OWNER_UID |
| NS_GET_PID_FROM_PIDNS | ioctl（dir=R） | type=NSIO nr=0x6 size=int | include/uapi/linux/nsfs.h | AI 可经 ioctl 控制该设备 | 20:NS_GET_PID_FROM_PIDNS | NS_GET_PID_FROM_PIDNS |
| NS_GET_TGID_FROM_PIDNS | ioctl（dir=R） | type=NSIO nr=0x7 size=int | include/uapi/linux/nsfs.h | AI 可经 ioctl 控制该设备 | 22:NS_GET_TGID_FROM_PIDNS | NS_GET_TGID_FROM_PIDNS |
| NS_GET_PID_IN_PIDNS | ioctl（dir=R） | type=NSIO nr=0x8 size=int | include/uapi/linux/nsfs.h | AI 可经 ioctl 控制该设备 | 24:NS_GET_PID_IN_PIDNS | NS_GET_PID_IN_PIDNS |
| NS_GET_TGID_IN_PIDNS | ioctl（dir=R） | type=NSIO nr=0x9 size=int | include/uapi/linux/nsfs.h | AI 可经 ioctl 控制该设备 | 26:NS_GET_TGID_IN_PIDNS | NS_GET_TGID_IN_PIDNS |
| MNT_NS_INFO_SIZE_VER0 | ioctl（dir=R） | type=NSIO nr=10 size=struct mnt_ns_info | include/uapi/linux/nsfs.h | AI 可经 ioctl 控制该设备 | 34:MNT_NS_INFO_SIZE_VER0 | MNT_NS_INFO_SIZE_VER0 |
| NS_MNT_GET_INFO | ioctl（dir=R） | type=NSIO nr=10 size=struct mnt_ns_info | include/uapi/linux/nsfs.h | AI 可经 ioctl 控制该设备 | 37:NS_MNT_GET_INFO | NS_MNT_GET_INFO |
| NS_MNT_GET_NEXT | ioctl（dir=R） | type=NSIO nr=11 size=struct mnt_ns_info | include/uapi/linux/nsfs.h | AI 可经 ioctl 控制该设备 | 39:NS_MNT_GET_NEXT | NS_MNT_GET_NEXT |
| NS_MNT_GET_PREV | ioctl（dir=R） | type=NSIO nr=12 size=struct mnt_ns_info | include/uapi/linux/nsfs.h | AI 可经 ioctl 控制该设备 | 41:NS_MNT_GET_PREV | NS_MNT_GET_PREV |
| NS_GET_MNTNS_ID | ioctl（dir=R） | type=NSIO nr=5 size=__u64 | include/uapi/linux/nsfs.h | AI 可经 ioctl 控制该设备 | 44:NS_GET_MNTNS_ID | NS_GET_MNTNS_ID |
| NS_GET_ID | ioctl（dir=R） | type=NSIO nr=13 size=__u64 | include/uapi/linux/nsfs.h | AI 可经 ioctl 控制该设备 | 45:NS_GET_ID | NS_GET_ID |
| nvme_admin_cmd | ioctl（dir=-） | type='N' nr=0x40 size=0 | include/uapi/linux/nvme_ioctl.h | AI 可经 ioctl 控制该设备 | 95:nvme_admin_cmd | nvme_admin_cmd |
| NVME_IOCTL_ID | ioctl（dir=-） | type='N' nr=0x40 size=0 | include/uapi/linux/nvme_ioctl.h | AI 可经 ioctl 控制该设备 | 97:NVME_IOCTL_ID | NVME_IOCTL_ID |
| NVME_IOCTL_ADMIN_CMD | ioctl（dir=W） | type='N' nr=0x42 size=struct nvme_user_io | include/uapi/linux/nvme_ioctl.h | AI 可经 ioctl 控制该设备 | 98:NVME_IOCTL_ADMIN_CMD | NVME_IOCTL_ADMIN_CMD |
| NVME_IOCTL_SUBMIT_IO | ioctl（dir=W） | type='N' nr=0x42 size=struct nvme_user_io | include/uapi/linux/nvme_ioctl.h | AI 可经 ioctl 控制该设备 | 99:NVME_IOCTL_SUBMIT_IO | NVME_IOCTL_SUBMIT_IO |
| NVME_IOCTL_IO_CMD | ioctl（dir=-） | type='N' nr=0x44 size=0 | include/uapi/linux/nvme_ioctl.h | AI 可经 ioctl 控制该设备 | 100:NVME_IOCTL_IO_CMD | NVME_IOCTL_IO_CMD |
| NVME_IOCTL_RESET | ioctl（dir=-） | type='N' nr=0x44 size=0 | include/uapi/linux/nvme_ioctl.h | AI 可经 ioctl 控制该设备 | 101:NVME_IOCTL_RESET | NVME_IOCTL_RESET |
| NVME_IOCTL_SUBSYS_RESET | ioctl（dir=-） | type='N' nr=0x45 size=0 | include/uapi/linux/nvme_ioctl.h | AI 可经 ioctl 控制该设备 | 102:NVME_IOCTL_SUBSYS_RESET | NVME_IOCTL_SUBSYS_RESET |
| NVME_IOCTL_RESCAN | ioctl（dir=-） | type='N' nr=0x46 size=0 | include/uapi/linux/nvme_ioctl.h | AI 可经 ioctl 控制该设备 | 103:NVME_IOCTL_RESCAN | NVME_IOCTL_RESCAN |
| _UAPI_LINUX_NVRAM_H | ioctl（dir=-） | type='p' nr=0x40 size=0 | include/uapi/linux/nvram.h | AI 可经 ioctl 控制该设备 | 3:_UAPI_LINUX_NVRAM_H | _UAPI_LINUX_NVRAM_H |
| NVRAM_INIT | ioctl（dir=-） | type='p' nr=0x40 size=0 | include/uapi/linux/nvram.h | AI 可经 ioctl 控制该设备 | 8:NVRAM_INIT | NVRAM_INIT |
| NVRAM_SETCKS | ioctl（dir=-） | type='p' nr=0x41 size=0 | include/uapi/linux/nvram.h | AI 可经 ioctl 控制该设备 | 9:NVRAM_SETCKS | NVRAM_SETCKS |
| _UAPI__LINUX_OMAPFB_H__ | ioctl（dir=W） | type=num nr=dtype size=0 | include/uapi/linux/omapfb.h | AI 可经 ioctl 控制该设备 | 26:_UAPI__LINUX_OMAPFB_H__ | _UAPI__LINUX_OMAPFB_H__ |
| OMAPFB_MIRROR | ioctl（dir=W） | type=31 nr=int size=0 | include/uapi/linux/omapfb.h | AI 可经 ioctl 控制该设备 | 39:OMAPFB_MIRROR | OMAPFB_MIRROR |
| OMAPFB_SET_UPDATE_MODE | ioctl（dir=W） | type=40 nr=int size=0 | include/uapi/linux/omapfb.h | AI 可经 ioctl 控制该设备 | 42:OMAPFB_SET_UPDATE_MODE | OMAPFB_SET_UPDATE_MODE |
| OMAPFB_GET_CAPS | ioctl（dir=R） | type=42 nr=struct omapfb_caps size=0 | include/uapi/linux/omapfb.h | AI 可经 ioctl 控制该设备 | 43:OMAPFB_GET_CAPS | OMAPFB_GET_CAPS |
| OMAPFB_GET_UPDATE_MODE | ioctl（dir=W） | type=43 nr=int size=0 | include/uapi/linux/omapfb.h | AI 可经 ioctl 控制该设备 | 44:OMAPFB_GET_UPDATE_MODE | OMAPFB_GET_UPDATE_MODE |
| OMAPFB_LCD_TEST | ioctl（dir=W） | type=45 nr=int size=0 | include/uapi/linux/omapfb.h | AI 可经 ioctl 控制该设备 | 45:OMAPFB_LCD_TEST | OMAPFB_LCD_TEST |
| OMAPFB_CTRL_TEST | ioctl（dir=W） | type=46 nr=int size=0 | include/uapi/linux/omapfb.h | AI 可经 ioctl 控制该设备 | 46:OMAPFB_CTRL_TEST | OMAPFB_CTRL_TEST |
| OMAPFB_UPDATE_WINDOW_OLD | ioctl（dir=W） | type=47 nr=struct omapfb_update_window_old size=0 | include/uapi/linux/omapfb.h | AI 可经 ioctl 控制该设备 | 47:OMAPFB_UPDATE_WINDOW_OLD | OMAPFB_UPDATE_WINDOW_OLD |
| OMAPFB_SET_COLOR_KEY | ioctl（dir=W） | type=50 nr=struct omapfb_color_key size=0 | include/uapi/linux/omapfb.h | AI 可经 ioctl 控制该设备 | 48:OMAPFB_SET_COLOR_KEY | OMAPFB_SET_COLOR_KEY |
| OMAPFB_GET_COLOR_KEY | ioctl（dir=W） | type=51 nr=struct omapfb_color_key size=0 | include/uapi/linux/omapfb.h | AI 可经 ioctl 控制该设备 | 49:OMAPFB_GET_COLOR_KEY | OMAPFB_GET_COLOR_KEY |
| OMAPFB_SETUP_PLANE | ioctl（dir=W） | type=52 nr=struct omapfb_plane_info size=0 | include/uapi/linux/omapfb.h | AI 可经 ioctl 控制该设备 | 50:OMAPFB_SETUP_PLANE | OMAPFB_SETUP_PLANE |
| OMAPFB_QUERY_PLANE | ioctl（dir=W） | type=53 nr=struct omapfb_plane_info size=0 | include/uapi/linux/omapfb.h | AI 可经 ioctl 控制该设备 | 51:OMAPFB_QUERY_PLANE | OMAPFB_QUERY_PLANE |
| OMAPFB_UPDATE_WINDOW | ioctl（dir=W） | type=54 nr=struct omapfb_update_window size=0 | include/uapi/linux/omapfb.h | AI 可经 ioctl 控制该设备 | 52:OMAPFB_UPDATE_WINDOW | OMAPFB_UPDATE_WINDOW |
| OMAPFB_SETUP_MEM | ioctl（dir=W） | type=55 nr=struct omapfb_mem_info size=0 | include/uapi/linux/omapfb.h | AI 可经 ioctl 控制该设备 | 53:OMAPFB_SETUP_MEM | OMAPFB_SETUP_MEM |
| OMAPFB_QUERY_MEM | ioctl（dir=W） | type=56 nr=struct omapfb_mem_info size=0 | include/uapi/linux/omapfb.h | AI 可经 ioctl 控制该设备 | 54:OMAPFB_QUERY_MEM | OMAPFB_QUERY_MEM |
| OMAPFB_MEMORY_READ | ioctl（dir=R） | type=58 nr=struct omapfb_memory_read size=0 | include/uapi/linux/omapfb.h | AI 可经 ioctl 控制该设备 | 56:OMAPFB_MEMORY_READ | OMAPFB_MEMORY_READ |
| OMAPFB_GET_OVERLAY_COLORMODE | ioctl（dir=R） | type=59 nr=struct omapfb_ovl_colormode size=0 | include/uapi/linux/omapfb.h | AI 可经 ioctl 控制该设备 | 57:OMAPFB_GET_OVERLAY_COLORMODE | OMAPFB_GET_OVERLAY_COLORMODE |
| OMAPFB_GET_VRAM_INFO | ioctl（dir=R） | type=61 nr=struct omapfb_vram_info size=0 | include/uapi/linux/omapfb.h | AI 可经 ioctl 控制该设备 | 59:OMAPFB_GET_VRAM_INFO | OMAPFB_GET_VRAM_INFO |
| OMAPFB_SET_TEARSYNC | ioctl（dir=W） | type=62 nr=struct omapfb_tearsync_info size=0 | include/uapi/linux/omapfb.h | AI 可经 ioctl 控制该设备 | 60:OMAPFB_SET_TEARSYNC | OMAPFB_SET_TEARSYNC |
| OMAPFB_GET_DISPLAY_INFO | ioctl（dir=R） | type=63 nr=struct omapfb_display_info size=0 | include/uapi/linux/omapfb.h | AI 可经 ioctl 控制该设备 | 61:OMAPFB_GET_DISPLAY_INFO | OMAPFB_GET_DISPLAY_INFO |
| __UAPI_LINUX_PCITEST_H | ioctl（dir=-） | type='P' nr=0x1 size=0 | include/uapi/linux/pcitest.h | AI 可经 ioctl 控制该设备 | 11:__UAPI_LINUX_PCITEST_H | __UAPI_LINUX_PCITEST_H |
| PCITEST_BAR | ioctl（dir=-） | type='P' nr=0x1 size=0 | include/uapi/linux/pcitest.h | AI 可经 ioctl 控制该设备 | 13:PCITEST_BAR | PCITEST_BAR |
| PCITEST_INTX_IRQ | ioctl（dir=-） | type='P' nr=0x2 size=0 | include/uapi/linux/pcitest.h | AI 可经 ioctl 控制该设备 | 14:PCITEST_INTX_IRQ | PCITEST_INTX_IRQ |
| PCITEST_LEGACY_IRQ | ioctl（dir=W） | type='P' nr=0x3 size=int | include/uapi/linux/pcitest.h | AI 可经 ioctl 控制该设备 | 15:PCITEST_LEGACY_IRQ | PCITEST_LEGACY_IRQ |
| PCITEST_MSI | ioctl（dir=W） | type='P' nr=0x3 size=int | include/uapi/linux/pcitest.h | AI 可经 ioctl 控制该设备 | 16:PCITEST_MSI | PCITEST_MSI |
| PCITEST_WRITE | ioctl（dir=W） | type='P' nr=0x4 size=unsigned long | include/uapi/linux/pcitest.h | AI 可经 ioctl 控制该设备 | 17:PCITEST_WRITE | PCITEST_WRITE |
| PCITEST_READ | ioctl（dir=W） | type='P' nr=0x5 size=unsigned long | include/uapi/linux/pcitest.h | AI 可经 ioctl 控制该设备 | 18:PCITEST_READ | PCITEST_READ |
| PCITEST_COPY | ioctl（dir=W） | type='P' nr=0x6 size=unsigned long | include/uapi/linux/pcitest.h | AI 可经 ioctl 控制该设备 | 19:PCITEST_COPY | PCITEST_COPY |
| PCITEST_MSIX | ioctl（dir=W） | type='P' nr=0x7 size=int | include/uapi/linux/pcitest.h | AI 可经 ioctl 控制该设备 | 20:PCITEST_MSIX | PCITEST_MSIX |
| PCITEST_SET_IRQTYPE | ioctl（dir=W） | type='P' nr=0x8 size=int | include/uapi/linux/pcitest.h | AI 可经 ioctl 控制该设备 | 21:PCITEST_SET_IRQTYPE | PCITEST_SET_IRQTYPE |
| PCITEST_GET_IRQTYPE | ioctl（dir=-） | type='P' nr=0x9 size=0 | include/uapi/linux/pcitest.h | AI 可经 ioctl 控制该设备 | 22:PCITEST_GET_IRQTYPE | PCITEST_GET_IRQTYPE |
| PCITEST_BARS | ioctl（dir=-） | type='P' nr=0xa size=0 | include/uapi/linux/pcitest.h | AI 可经 ioctl 控制该设备 | 23:PCITEST_BARS | PCITEST_BARS |
| PCITEST_DOORBELL | ioctl（dir=-） | type='P' nr=0xb size=0 | include/uapi/linux/pcitest.h | AI 可经 ioctl 控制该设备 | 24:PCITEST_DOORBELL | PCITEST_DOORBELL |
| PCITEST_CLEAR_IRQ | ioctl（dir=-） | type='P' nr=0x10 size=0 | include/uapi/linux/pcitest.h | AI 可经 ioctl 控制该设备 | 25:PCITEST_CLEAR_IRQ | PCITEST_CLEAR_IRQ |
| __PFRUT_H__ | ioctl（dir=W） | type=PFRUT_IOCTL_MAGIC nr=0x01 size=unsigned int | include/uapi/linux/pfrut.h | AI 可经 ioctl 控制该设备 | 8:__PFRUT_H__ | __PFRUT_H__ |
| PFRUT_IOCTL_MAGIC | ioctl（dir=W） | type=PFRUT_IOCTL_MAGIC nr=0x01 size=unsigned int | include/uapi/linux/pfrut.h | AI 可经 ioctl 控制该设备 | 13:PFRUT_IOCTL_MAGIC | PFRUT_IOCTL_MAGIC |
| PFRU_IOC_SET_REV | ioctl（dir=W） | type=PFRUT_IOCTL_MAGIC nr=0x01 size=unsigned int | include/uapi/linux/pfrut.h | AI 可经 ioctl 控制该设备 | 25:PFRU_IOC_SET_REV | PFRU_IOC_SET_REV |
| PFRU_IOC_STAGE | ioctl（dir=W） | type=PFRUT_IOCTL_MAGIC nr=0x02 size=unsigned int | include/uapi/linux/pfrut.h | AI 可经 ioctl 控制该设备 | 36:PFRU_IOC_STAGE | PFRU_IOC_STAGE |
| PFRU_IOC_ACTIVATE | ioctl（dir=W） | type=PFRUT_IOCTL_MAGIC nr=0x03 size=unsigned int | include/uapi/linux/pfrut.h | AI 可经 ioctl 控制该设备 | 47:PFRU_IOC_ACTIVATE | PFRU_IOC_ACTIVATE |
| PFRU_IOC_STAGE_ACTIVATE | ioctl（dir=W） | type=PFRUT_IOCTL_MAGIC nr=0x04 size=unsigned int | include/uapi/linux/pfrut.h | AI 可经 ioctl 控制该设备 | 58:PFRU_IOC_STAGE_ACTIVATE | PFRU_IOC_STAGE_ACTIVATE |
| PFRU_IOC_QUERY_CAP | ioctl（dir=R） | type=PFRUT_IOCTL_MAGIC nr=0x05 size=struct pfru_update_cap_info | include/uapi/linux/pfrut.h | AI 可经 ioctl 控制该设备 | 72:PFRU_IOC_QUERY_CAP | PFRU_IOC_QUERY_CAP |
| PFRT_LOG_IOC_SET_INFO | ioctl（dir=W） | type=PFRUT_IOCTL_MAGIC nr=0x06 size=struct pfrt_log_info | include/uapi/linux/pfrut.h | AI 可经 ioctl 控制该设备 | 233:PFRT_LOG_IOC_SET_INFO | PFRT_LOG_IOC_SET_INFO |
| PFRT_LOG_IOC_GET_INFO | ioctl（dir=R） | type=PFRUT_IOCTL_MAGIC nr=0x07 size=struct pfrt_log_info | include/uapi/linux/pfrut.h | AI 可经 ioctl 控制该设备 | 247:PFRT_LOG_IOC_GET_INFO | PFRT_LOG_IOC_GET_INFO |
| PFRT_LOG_IOC_GET_DATA_INFO | ioctl（dir=R） | type=PFRUT_IOCTL_MAGIC nr=0x08 size=struct pfrt_log_data_info | include/uapi/linux/pfrut.h | AI 可经 ioctl 控制该设备 | 261:PFRT_LOG_IOC_GET_DATA_INFO | PFRT_LOG_IOC_GET_DATA_INFO |
| __PHANTOM_H | ioctl（dir=W） | type=PH_IOC_MAGIC nr=1 size=struct phm_reg * | include/uapi/linux/phantom.h | AI 可经 ioctl 控制该设备 | 12:__PHANTOM_H | __PHANTOM_H |
| PH_IOC_MAGIC | ioctl（dir=W） | type=PH_IOC_MAGIC nr=1 size=struct phm_reg * | include/uapi/linux/phantom.h | AI 可经 ioctl 控制该设备 | 29:PH_IOC_MAGIC | PH_IOC_MAGIC |
| PHN_GET_REG | ioctl（dir=W） | type=PH_IOC_MAGIC nr=1 size=struct phm_reg * | include/uapi/linux/phantom.h | AI 可经 ioctl 控制该设备 | 30:PHN_GET_REG | PHN_GET_REG |
| PHN_SET_REG | ioctl（dir=W） | type=PH_IOC_MAGIC nr=1 size=struct phm_reg * | include/uapi/linux/phantom.h | AI 可经 ioctl 控制该设备 | 31:PHN_SET_REG | PHN_SET_REG |
| PHN_GET_REGS | ioctl（dir=W） | type=PH_IOC_MAGIC nr=3 size=struct phm_regs * | include/uapi/linux/phantom.h | AI 可经 ioctl 控制该设备 | 32:PHN_GET_REGS | PHN_GET_REGS |
| PHN_SET_REGS | ioctl（dir=W） | type=PH_IOC_MAGIC nr=3 size=struct phm_regs * | include/uapi/linux/phantom.h | AI 可经 ioctl 控制该设备 | 33:PHN_SET_REGS | PHN_SET_REGS |
| PHN_NOT_OH | ioctl（dir=-） | type=PH_IOC_MAGIC nr=4 size=0 | include/uapi/linux/phantom.h | AI 可经 ioctl 控制该设备 | 37:PHN_NOT_OH | PHN_NOT_OH |
| PHN_GETREG | ioctl（dir=W） | type=PH_IOC_MAGIC nr=6 size=struct phm_reg | include/uapi/linux/phantom.h | AI 可经 ioctl 控制该设备 | 38:PHN_GETREG | PHN_GETREG |
| PHN_SETREG | ioctl（dir=W） | type=PH_IOC_MAGIC nr=6 size=struct phm_reg | include/uapi/linux/phantom.h | AI 可经 ioctl 控制该设备 | 39:PHN_SETREG | PHN_SETREG |
| PHN_GETREGS | ioctl（dir=W） | type=PH_IOC_MAGIC nr=8 size=struct phm_regs | include/uapi/linux/phantom.h | AI 可经 ioctl 控制该设备 | 40:PHN_GETREGS | PHN_GETREGS |
| PHN_SETREGS | ioctl（dir=W） | type=PH_IOC_MAGIC nr=8 size=struct phm_regs | include/uapi/linux/phantom.h | AI 可经 ioctl 控制该设备 | 41:PHN_SETREGS | PHN_SETREGS |
| PIDFS_IOCTL_MAGIC | ioctl（dir=-） | type=PIDFS_IOCTL_MAGIC nr=1 size=0 | include/uapi/linux/pidfd.h | AI 可经 ioctl 控制该设备 | 99:PIDFS_IOCTL_MAGIC | PIDFS_IOCTL_MAGIC |
| PIDFD_GET_CGROUP_NAMESPACE | ioctl（dir=-） | type=PIDFS_IOCTL_MAGIC nr=1 size=0 | include/uapi/linux/pidfd.h | AI 可经 ioctl 控制该设备 | 101:PIDFD_GET_CGROUP_NAMESPACE | PIDFD_GET_CGROUP_NAMESPACE |
| PIDFD_GET_IPC_NAMESPACE | ioctl（dir=-） | type=PIDFS_IOCTL_MAGIC nr=2 size=0 | include/uapi/linux/pidfd.h | AI 可经 ioctl 控制该设备 | 102:PIDFD_GET_IPC_NAMESPACE | PIDFD_GET_IPC_NAMESPACE |
| PIDFD_GET_MNT_NAMESPACE | ioctl（dir=-） | type=PIDFS_IOCTL_MAGIC nr=3 size=0 | include/uapi/linux/pidfd.h | AI 可经 ioctl 控制该设备 | 103:PIDFD_GET_MNT_NAMESPACE | PIDFD_GET_MNT_NAMESPACE |
| PIDFD_GET_NET_NAMESPACE | ioctl（dir=-） | type=PIDFS_IOCTL_MAGIC nr=4 size=0 | include/uapi/linux/pidfd.h | AI 可经 ioctl 控制该设备 | 104:PIDFD_GET_NET_NAMESPACE | PIDFD_GET_NET_NAMESPACE |
| PIDFD_GET_PID_NAMESPACE | ioctl（dir=-） | type=PIDFS_IOCTL_MAGIC nr=5 size=0 | include/uapi/linux/pidfd.h | AI 可经 ioctl 控制该设备 | 105:PIDFD_GET_PID_NAMESPACE | PIDFD_GET_PID_NAMESPACE |
| PIDFD_GET_PID_FOR_CHILDREN_NAMESPACE | ioctl（dir=-） | type=PIDFS_IOCTL_MAGIC nr=6 size=0 | include/uapi/linux/pidfd.h | AI 可经 ioctl 控制该设备 | 106:PIDFD_GET_PID_FOR_CHILDREN_NAMESPACE | PIDFD_GET_PID_FOR_CHILDREN_NAMESPACE |
| PIDFD_GET_TIME_NAMESPACE | ioctl（dir=-） | type=PIDFS_IOCTL_MAGIC nr=7 size=0 | include/uapi/linux/pidfd.h | AI 可经 ioctl 控制该设备 | 107:PIDFD_GET_TIME_NAMESPACE | PIDFD_GET_TIME_NAMESPACE |
| PIDFD_GET_TIME_FOR_CHILDREN_NAMESPACE | ioctl（dir=-） | type=PIDFS_IOCTL_MAGIC nr=8 size=0 | include/uapi/linux/pidfd.h | AI 可经 ioctl 控制该设备 | 108:PIDFD_GET_TIME_FOR_CHILDREN_NAMESPACE | PIDFD_GET_TIME_FOR_CHILDREN_NAMESPACE |
| PIDFD_GET_USER_NAMESPACE | ioctl（dir=-） | type=PIDFS_IOCTL_MAGIC nr=9 size=0 | include/uapi/linux/pidfd.h | AI 可经 ioctl 控制该设备 | 109:PIDFD_GET_USER_NAMESPACE | PIDFD_GET_USER_NAMESPACE |
| PIDFD_GET_UTS_NAMESPACE | ioctl（dir=-） | type=PIDFS_IOCTL_MAGIC nr=10 size=0 | include/uapi/linux/pidfd.h | AI 可经 ioctl 控制该设备 | 110:PIDFD_GET_UTS_NAMESPACE | PIDFD_GET_UTS_NAMESPACE |
| PMU_IOC_SLEEP | ioctl（dir=-） | type='B' nr=0 size=0 | include/uapi/linux/pmu.h | AI 可经 ioctl 控制该设备 | 127:PMU_IOC_SLEEP | PMU_IOC_SLEEP |
| PMU_IOC_GET_BACKLIGHT | ioctl（dir=R） | type='B' nr=1 size=size_t | include/uapi/linux/pmu.h | AI 可经 ioctl 控制该设备 | 129:PMU_IOC_GET_BACKLIGHT | PMU_IOC_GET_BACKLIGHT |
| PMU_IOC_SET_BACKLIGHT | ioctl（dir=W） | type='B' nr=2 size=size_t | include/uapi/linux/pmu.h | AI 可经 ioctl 控制该设备 | 131:PMU_IOC_SET_BACKLIGHT | PMU_IOC_SET_BACKLIGHT |
| PMU_IOC_GET_MODEL | ioctl（dir=R） | type='B' nr=3 size=size_t | include/uapi/linux/pmu.h | AI 可经 ioctl 控制该设备 | 133:PMU_IOC_GET_MODEL | PMU_IOC_GET_MODEL |
| PMU_IOC_HAS_ADB | ioctl（dir=R） | type='B' nr=4 size=size_t | include/uapi/linux/pmu.h | AI 可经 ioctl 控制该设备 | 135:PMU_IOC_HAS_ADB | PMU_IOC_HAS_ADB |
| PMU_IOC_CAN_SLEEP | ioctl（dir=R） | type='B' nr=5 size=size_t | include/uapi/linux/pmu.h | AI 可经 ioctl 控制该设备 | 137:PMU_IOC_CAN_SLEEP | PMU_IOC_CAN_SLEEP |
| PMU_IOC_GRAB_BACKLIGHT | ioctl（dir=R） | type='B' nr=6 size=size_t | include/uapi/linux/pmu.h | AI 可经 ioctl 控制该设备 | 139:PMU_IOC_GRAB_BACKLIGHT | PMU_IOC_GRAB_BACKLIGHT |
| _UAPI_LINUX_PPDEV_H | ioctl（dir=W） | type=PP_IOCTL nr=0x80 size=int | include/uapi/linux/ppdev.h | AI 可经 ioctl 控制该设备 | 19:_UAPI_LINUX_PPDEV_H | _UAPI_LINUX_PPDEV_H |
| PP_IOCTL | ioctl（dir=W） | type=PP_IOCTL nr=0x80 size=int | include/uapi/linux/ppdev.h | AI 可经 ioctl 控制该设备 | 21:PP_IOCTL | PP_IOCTL |
| PPSETMODE | ioctl（dir=W） | type=PP_IOCTL nr=0x80 size=int | include/uapi/linux/ppdev.h | AI 可经 ioctl 控制该设备 | 24:PPSETMODE | PPSETMODE |
| PPRSTATUS | ioctl（dir=R） | type=PP_IOCTL nr=0x81 size=unsigned char | include/uapi/linux/ppdev.h | AI 可经 ioctl 控制该设备 | 27:PPRSTATUS | PPRSTATUS |
| PPWSTATUS | ioctl（dir=W） | type=PP_IOCTL nr=0x82 size=unsigned char | include/uapi/linux/ppdev.h | AI 可经 ioctl 控制该设备 | 28:PPWSTATUS | PPWSTATUS |
| PPRCONTROL | ioctl（dir=R） | type=PP_IOCTL nr=0x83 size=unsigned char | include/uapi/linux/ppdev.h | AI 可经 ioctl 控制该设备 | 31:PPRCONTROL | PPRCONTROL |
| PPWCONTROL | ioctl（dir=W） | type=PP_IOCTL nr=0x84 size=unsigned char | include/uapi/linux/ppdev.h | AI 可经 ioctl 控制该设备 | 32:PPWCONTROL | PPWCONTROL |
| PPFCONTROL | ioctl（dir=W） | type=PP_IOCTL nr=0x8e size=struct ppdev_frob_struct | include/uapi/linux/ppdev.h | AI 可经 ioctl 控制该设备 | 38:PPFCONTROL | PPFCONTROL |
| PPRDATA | ioctl（dir=R） | type=PP_IOCTL nr=0x85 size=unsigned char | include/uapi/linux/ppdev.h | AI 可经 ioctl 控制该设备 | 41:PPRDATA | PPRDATA |
| PPWDATA | ioctl（dir=W） | type=PP_IOCTL nr=0x86 size=unsigned char | include/uapi/linux/ppdev.h | AI 可经 ioctl 控制该设备 | 42:PPWDATA | PPWDATA |
| PPRECONTROL | ioctl（dir=R） | type=PP_IOCTL nr=0x87 size=unsigned char | include/uapi/linux/ppdev.h | AI 可经 ioctl 控制该设备 | 45:PPRECONTROL | PPRECONTROL |
| PPWECONTROL | ioctl（dir=W） | type=PP_IOCTL nr=0x88 size=unsigned char | include/uapi/linux/ppdev.h | AI 可经 ioctl 控制该设备 | 46:PPWECONTROL | PPWECONTROL |
| PPRFIFO | ioctl（dir=R） | type=PP_IOCTL nr=0x89 size=unsigned char | include/uapi/linux/ppdev.h | AI 可经 ioctl 控制该设备 | 49:PPRFIFO | PPRFIFO |
| PPWFIFO | ioctl（dir=W） | type=PP_IOCTL nr=0x8a size=unsigned char | include/uapi/linux/ppdev.h | AI 可经 ioctl 控制该设备 | 50:PPWFIFO | PPWFIFO |
| PPCLAIM | ioctl（dir=-） | type=PP_IOCTL nr=0x8b size=0 | include/uapi/linux/ppdev.h | AI 可经 ioctl 控制该设备 | 53:PPCLAIM | PPCLAIM |
| PPRELEASE | ioctl（dir=-） | type=PP_IOCTL nr=0x8c size=0 | include/uapi/linux/ppdev.h | AI 可经 ioctl 控制该设备 | 56:PPRELEASE | PPRELEASE |
| PPYIELD | ioctl（dir=-） | type=PP_IOCTL nr=0x8d size=0 | include/uapi/linux/ppdev.h | AI 可经 ioctl 控制该设备 | 60:PPYIELD | PPYIELD |
| PPEXCL | ioctl（dir=-） | type=PP_IOCTL nr=0x8f size=0 | include/uapi/linux/ppdev.h | AI 可经 ioctl 控制该设备 | 63:PPEXCL | PPEXCL |
| PPDATADIR | ioctl（dir=W） | type=PP_IOCTL nr=0x90 size=int | include/uapi/linux/ppdev.h | AI 可经 ioctl 控制该设备 | 66:PPDATADIR | PPDATADIR |
| PPNEGOT | ioctl（dir=W） | type=PP_IOCTL nr=0x91 size=int | include/uapi/linux/ppdev.h | AI 可经 ioctl 控制该设备 | 69:PPNEGOT | PPNEGOT |
| PPWCTLONIRQ | ioctl（dir=W） | type=PP_IOCTL nr=0x92 size=unsigned char | include/uapi/linux/ppdev.h | AI 可经 ioctl 控制该设备 | 72:PPWCTLONIRQ | PPWCTLONIRQ |
| PPCLRIRQ | ioctl（dir=R） | type=PP_IOCTL nr=0x93 size=int | include/uapi/linux/ppdev.h | AI 可经 ioctl 控制该设备 | 75:PPCLRIRQ | PPCLRIRQ |
| PPSETPHASE | ioctl（dir=W） | type=PP_IOCTL nr=0x94 size=int | include/uapi/linux/ppdev.h | AI 可经 ioctl 控制该设备 | 78:PPSETPHASE | PPSETPHASE |
| PPGETTIME | ioctl（dir=R） | type=PP_IOCTL nr=0x95 size=struct timeval | include/uapi/linux/ppdev.h | AI 可经 ioctl 控制该设备 | 81:PPGETTIME | PPGETTIME |
| PPSETTIME | ioctl（dir=W） | type=PP_IOCTL nr=0x96 size=struct timeval | include/uapi/linux/ppdev.h | AI 可经 ioctl 控制该设备 | 82:PPSETTIME | PPSETTIME |
| PPGETMODES | ioctl（dir=R） | type=PP_IOCTL nr=0x97 size=unsigned int | include/uapi/linux/ppdev.h | AI 可经 ioctl 控制该设备 | 85:PPGETMODES | PPGETMODES |
| PPGETMODE | ioctl（dir=R） | type=PP_IOCTL nr=0x98 size=int | include/uapi/linux/ppdev.h | AI 可经 ioctl 控制该设备 | 88:PPGETMODE | PPGETMODE |
| PPGETPHASE | ioctl（dir=R） | type=PP_IOCTL nr=0x99 size=int | include/uapi/linux/ppdev.h | AI 可经 ioctl 控制该设备 | 89:PPGETPHASE | PPGETPHASE |
| PPGETFLAGS | ioctl（dir=R） | type=PP_IOCTL nr=0x9a size=int | include/uapi/linux/ppdev.h | AI 可经 ioctl 控制该设备 | 92:PPGETFLAGS | PPGETFLAGS |
| PPSETFLAGS | ioctl（dir=W） | type=PP_IOCTL nr=0x9b size=int | include/uapi/linux/ppdev.h | AI 可经 ioctl 控制该设备 | 93:PPSETFLAGS | PPSETFLAGS |
| PPPIOCGFLAGS | ioctl（dir=R） | type='t' nr=90 size=int | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 86:PPPIOCGFLAGS | PPPIOCGFLAGS |
| PPPIOCSFLAGS | ioctl（dir=W） | type='t' nr=89 size=int | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 87:PPPIOCSFLAGS | PPPIOCSFLAGS |
| PPPIOCGASYNCMAP | ioctl（dir=R） | type='t' nr=88 size=int | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 88:PPPIOCGASYNCMAP | PPPIOCGASYNCMAP |
| PPPIOCSASYNCMAP | ioctl（dir=W） | type='t' nr=87 size=int | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 89:PPPIOCSASYNCMAP | PPPIOCSASYNCMAP |
| PPPIOCGUNIT | ioctl（dir=R） | type='t' nr=86 size=int | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 90:PPPIOCGUNIT | PPPIOCGUNIT |
| PPPIOCGRASYNCMAP | ioctl（dir=R） | type='t' nr=85 size=int | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 91:PPPIOCGRASYNCMAP | PPPIOCGRASYNCMAP |
| PPPIOCSRASYNCMAP | ioctl（dir=W） | type='t' nr=84 size=int | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 92:PPPIOCSRASYNCMAP | PPPIOCSRASYNCMAP |
| PPPIOCGMRU | ioctl（dir=R） | type='t' nr=83 size=int | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 93:PPPIOCGMRU | PPPIOCGMRU |
| PPPIOCSMRU | ioctl（dir=W） | type='t' nr=82 size=int | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 94:PPPIOCSMRU | PPPIOCSMRU |
| PPPIOCSMAXCID | ioctl（dir=W） | type='t' nr=81 size=int | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 95:PPPIOCSMAXCID | PPPIOCSMAXCID |
| PPPIOCGXASYNCMAP | ioctl（dir=R） | type='t' nr=80 size=ext_accm | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 96:PPPIOCGXASYNCMAP | PPPIOCGXASYNCMAP |
| PPPIOCSXASYNCMAP | ioctl（dir=W） | type='t' nr=79 size=ext_accm | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 97:PPPIOCSXASYNCMAP | PPPIOCSXASYNCMAP |
| PPPIOCXFERUNIT | ioctl（dir=-） | type='t' nr=78 size=0 | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 98:PPPIOCXFERUNIT | PPPIOCXFERUNIT |
| PPPIOCSCOMPRESS | ioctl（dir=W） | type='t' nr=77 size=struct ppp_option_data | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 99:PPPIOCSCOMPRESS | PPPIOCSCOMPRESS |
| PPPIOCGNPMODE | ioctl（dir=W） | type='t' nr=75 size=struct npioctl | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 100:PPPIOCGNPMODE | PPPIOCGNPMODE |
| PPPIOCSNPMODE | ioctl（dir=W） | type='t' nr=75 size=struct npioctl | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 101:PPPIOCSNPMODE | PPPIOCSNPMODE |
| PPPIOCSPASS | ioctl（dir=W） | type='t' nr=71 size=struct sock_fprog | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 102:PPPIOCSPASS | PPPIOCSPASS |
| PPPIOCSACTIVE | ioctl（dir=W） | type='t' nr=70 size=struct sock_fprog | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 103:PPPIOCSACTIVE | PPPIOCSACTIVE |
| PPPIOCGDEBUG | ioctl（dir=R） | type='t' nr=65 size=int | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 104:PPPIOCGDEBUG | PPPIOCGDEBUG |
| PPPIOCSDEBUG | ioctl（dir=W） | type='t' nr=64 size=int | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 105:PPPIOCSDEBUG | PPPIOCSDEBUG |
| PPPIOCGIDLE | ioctl（dir=R） | type='t' nr=63 size=struct ppp_idle | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 106:PPPIOCGIDLE | PPPIOCGIDLE |
| PPPIOCGIDLE32 | ioctl（dir=R） | type='t' nr=63 size=struct ppp_idle32 | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 107:PPPIOCGIDLE32 | PPPIOCGIDLE32 |
| PPPIOCGIDLE64 | ioctl（dir=R） | type='t' nr=63 size=struct ppp_idle64 | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 108:PPPIOCGIDLE64 | PPPIOCGIDLE64 |
| PPPIOCNEWUNIT | ioctl（dir=W） | type='t' nr=61 size=int | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 109:PPPIOCNEWUNIT | PPPIOCNEWUNIT |
| PPPIOCATTACH | ioctl（dir=W） | type='t' nr=61 size=int | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 110:PPPIOCATTACH | PPPIOCATTACH |
| PPPIOCDETACH | ioctl（dir=W） | type='t' nr=60 size=int | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 111:PPPIOCDETACH | PPPIOCDETACH |
| PPPIOCSMRRU | ioctl（dir=W） | type='t' nr=59 size=int | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 112:PPPIOCSMRRU | PPPIOCSMRRU |
| PPPIOCCONNECT | ioctl（dir=W） | type='t' nr=58 size=int | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 113:PPPIOCCONNECT | PPPIOCCONNECT |
| PPPIOCDISCONN | ioctl（dir=-） | type='t' nr=57 size=0 | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 114:PPPIOCDISCONN | PPPIOCDISCONN |
| PPPIOCATTCHAN | ioctl（dir=W） | type='t' nr=56 size=int | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 115:PPPIOCATTCHAN | PPPIOCATTCHAN |
| PPPIOCGCHAN | ioctl（dir=R） | type='t' nr=55 size=int | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 116:PPPIOCGCHAN | PPPIOCGCHAN |
| PPPIOCGL2TPSTATS | ioctl（dir=R） | type='t' nr=54 size=struct pppol2tp_ioc_stats | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 117:PPPIOCGL2TPSTATS | PPPIOCGL2TPSTATS |
| PPPIOCBRIDGECHAN | ioctl（dir=W） | type='t' nr=53 size=int | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 118:PPPIOCBRIDGECHAN | PPPIOCBRIDGECHAN |
| PPPIOCUNBRIDGECHAN | ioctl（dir=-） | type='t' nr=52 size=0 | include/uapi/linux/ppp-ioctl.h | AI 可经 ioctl 控制该设备 | 119:PPPIOCUNBRIDGECHAN | PPPIOCUNBRIDGECHAN |
| PPS_GETPARAMS | ioctl（dir=R） | type='p' nr=0xa1 size=struct pps_kparams * | include/uapi/linux/pps.h | AI 可经 ioctl 控制该设备 | 145:PPS_GETPARAMS | PPS_GETPARAMS |
| PPS_SETPARAMS | ioctl（dir=W） | type='p' nr=0xa2 size=struct pps_kparams * | include/uapi/linux/pps.h | AI 可经 ioctl 控制该设备 | 146:PPS_SETPARAMS | PPS_SETPARAMS |
| PPS_GETCAP | ioctl（dir=R） | type='p' nr=0xa3 size=int * | include/uapi/linux/pps.h | AI 可经 ioctl 控制该设备 | 147:PPS_GETCAP | PPS_GETCAP |
| PPS_FETCH | ioctl（dir=W） | type='p' nr=0xa5 size=struct pps_bind_args * | include/uapi/linux/pps.h | AI 可经 ioctl 控制该设备 | 148:PPS_FETCH | PPS_FETCH |
| PPS_KC_BIND | ioctl（dir=W） | type='p' nr=0xa5 size=struct pps_bind_args * | include/uapi/linux/pps.h | AI 可经 ioctl 控制该设备 | 149:PPS_KC_BIND | PPS_KC_BIND |
| PPS_GEN_EVENT_MISSEDPULSE | ioctl（dir=W） | type='p' nr=0xb1 size=unsigned int * | include/uapi/linux/pps_gen.h | AI 可经 ioctl 控制该设备 | 31:PPS_GEN_EVENT_MISSEDPULSE | PPS_GEN_EVENT_MISSEDPULSE |
| PPS_GEN_SETENABLE | ioctl（dir=W） | type='p' nr=0xb1 size=unsigned int * | include/uapi/linux/pps_gen.h | AI 可经 ioctl 控制该设备 | 33:PPS_GEN_SETENABLE | PPS_GEN_SETENABLE |
| PPS_GEN_USESYSTEMCLOCK | ioctl（dir=R） | type='p' nr=0xb2 size=unsigned int * | include/uapi/linux/pps_gen.h | AI 可经 ioctl 控制该设备 | 34:PPS_GEN_USESYSTEMCLOCK | PPS_GEN_USESYSTEMCLOCK |
| PPS_GEN_FETCHEVENT | ioctl（dir=R） | type='p' nr=0xb3 size=struct pps_gen_event * | include/uapi/linux/pps_gen.h | AI 可经 ioctl 控制该设备 | 35:PPS_GEN_FETCHEVENT | PPS_GEN_FETCHEVENT |
| PR_FL_IGNORE_KEY | ioctl（dir=W） | type='p' nr=200 size=struct pr_registration | include/uapi/linux/pr.h | AI 可经 ioctl 控制该设备 | 59:PR_FL_IGNORE_KEY | PR_FL_IGNORE_KEY |
| IOC_PR_REGISTER | ioctl（dir=W） | type='p' nr=200 size=struct pr_registration | include/uapi/linux/pr.h | AI 可经 ioctl 控制该设备 | 61:IOC_PR_REGISTER | IOC_PR_REGISTER |
| IOC_PR_RESERVE | ioctl（dir=W） | type='p' nr=201 size=struct pr_reservation | include/uapi/linux/pr.h | AI 可经 ioctl 控制该设备 | 62:IOC_PR_RESERVE | IOC_PR_RESERVE |
| IOC_PR_RELEASE | ioctl（dir=W） | type='p' nr=202 size=struct pr_reservation | include/uapi/linux/pr.h | AI 可经 ioctl 控制该设备 | 63:IOC_PR_RELEASE | IOC_PR_RELEASE |
| IOC_PR_PREEMPT | ioctl（dir=W） | type='p' nr=203 size=struct pr_preempt | include/uapi/linux/pr.h | AI 可经 ioctl 控制该设备 | 64:IOC_PR_PREEMPT | IOC_PR_PREEMPT |
| IOC_PR_PREEMPT_ABORT | ioctl（dir=W） | type='p' nr=204 size=struct pr_preempt | include/uapi/linux/pr.h | AI 可经 ioctl 控制该设备 | 65:IOC_PR_PREEMPT_ABORT | IOC_PR_PREEMPT_ABORT |
| IOC_PR_CLEAR | ioctl（dir=W） | type='p' nr=205 size=struct pr_clear | include/uapi/linux/pr.h | AI 可经 ioctl 控制该设备 | 66:IOC_PR_CLEAR | IOC_PR_CLEAR |
| DBCIOCUID | ioctl（dir=W） | type=DBC_IOC_TYPE nr=0x2 size=struct dbc_user_setuid | include/uapi/linux/psp-dbc.h | AI 可经 ioctl 控制该设备 | 102:DBCIOCUID | DBCIOCUID |
| PTP_CLK_MAGIC | ioctl（dir=R） | type=PTP_CLK_MAGIC nr=1 size=struct ptp_clock_caps | include/uapi/linux/ptp_clock.h | AI 可经 ioctl 控制该设备 | 224:PTP_CLK_MAGIC | PTP_CLK_MAGIC |
| PTP_CLOCK_GETCAPS | ioctl（dir=R） | type=PTP_CLK_MAGIC nr=1 size=struct ptp_clock_caps | include/uapi/linux/ptp_clock.h | AI 可经 ioctl 控制该设备 | 226:PTP_CLOCK_GETCAPS | PTP_CLOCK_GETCAPS |
| PTP_EXTTS_REQUEST | ioctl（dir=W） | type=PTP_CLK_MAGIC nr=2 size=struct ptp_extts_request | include/uapi/linux/ptp_clock.h | AI 可经 ioctl 控制该设备 | 227:PTP_EXTTS_REQUEST | PTP_EXTTS_REQUEST |
| PTP_PEROUT_REQUEST | ioctl（dir=W） | type=PTP_CLK_MAGIC nr=3 size=struct ptp_perout_request | include/uapi/linux/ptp_clock.h | AI 可经 ioctl 控制该设备 | 228:PTP_PEROUT_REQUEST | PTP_PEROUT_REQUEST |
| PTP_ENABLE_PPS | ioctl（dir=W） | type=PTP_CLK_MAGIC nr=4 size=int | include/uapi/linux/ptp_clock.h | AI 可经 ioctl 控制该设备 | 229:PTP_ENABLE_PPS | PTP_ENABLE_PPS |
| PTP_SYS_OFFSET | ioctl（dir=W） | type=PTP_CLK_MAGIC nr=5 size=struct ptp_sys_offset | include/uapi/linux/ptp_clock.h | AI 可经 ioctl 控制该设备 | 230:PTP_SYS_OFFSET | PTP_SYS_OFFSET |
| PTP_PIN_GETFUNC | ioctl（dir=W） | type=PTP_CLK_MAGIC nr=7 size=struct ptp_pin_desc | include/uapi/linux/ptp_clock.h | AI 可经 ioctl 控制该设备 | 231:PTP_PIN_GETFUNC | PTP_PIN_GETFUNC |
| PTP_PIN_SETFUNC | ioctl（dir=W） | type=PTP_CLK_MAGIC nr=7 size=struct ptp_pin_desc | include/uapi/linux/ptp_clock.h | AI 可经 ioctl 控制该设备 | 232:PTP_PIN_SETFUNC | PTP_PIN_SETFUNC |
| PTP_SYS_OFFSET_PRECISE | ioctl（dir=R） | type=PTP_CLK_MAGIC nr=10 size=struct ptp_clock_caps | include/uapi/linux/ptp_clock.h | AI 可经 ioctl 控制该设备 | 233:PTP_SYS_OFFSET_PRECISE | PTP_SYS_OFFSET_PRECISE |
| PTP_SYS_OFFSET_EXTENDED | ioctl（dir=R） | type=PTP_CLK_MAGIC nr=10 size=struct ptp_clock_caps | include/uapi/linux/ptp_clock.h | AI 可经 ioctl 控制该设备 | 235:PTP_SYS_OFFSET_EXTENDED | PTP_SYS_OFFSET_EXTENDED |
| PTP_CLOCK_GETCAPS2 | ioctl（dir=R） | type=PTP_CLK_MAGIC nr=10 size=struct ptp_clock_caps | include/uapi/linux/ptp_clock.h | AI 可经 ioctl 控制该设备 | 238:PTP_CLOCK_GETCAPS2 | PTP_CLOCK_GETCAPS2 |
| PTP_EXTTS_REQUEST2 | ioctl（dir=W） | type=PTP_CLK_MAGIC nr=11 size=struct ptp_extts_request | include/uapi/linux/ptp_clock.h | AI 可经 ioctl 控制该设备 | 239:PTP_EXTTS_REQUEST2 | PTP_EXTTS_REQUEST2 |
| PTP_PEROUT_REQUEST2 | ioctl（dir=W） | type=PTP_CLK_MAGIC nr=12 size=struct ptp_perout_request | include/uapi/linux/ptp_clock.h | AI 可经 ioctl 控制该设备 | 240:PTP_PEROUT_REQUEST2 | PTP_PEROUT_REQUEST2 |
| PTP_ENABLE_PPS2 | ioctl（dir=W） | type=PTP_CLK_MAGIC nr=13 size=int | include/uapi/linux/ptp_clock.h | AI 可经 ioctl 控制该设备 | 241:PTP_ENABLE_PPS2 | PTP_ENABLE_PPS2 |
| PTP_SYS_OFFSET2 | ioctl（dir=W） | type=PTP_CLK_MAGIC nr=14 size=struct ptp_sys_offset | include/uapi/linux/ptp_clock.h | AI 可经 ioctl 控制该设备 | 242:PTP_SYS_OFFSET2 | PTP_SYS_OFFSET2 |
| PTP_PIN_GETFUNC2 | ioctl（dir=W） | type=PTP_CLK_MAGIC nr=16 size=struct ptp_pin_desc | include/uapi/linux/ptp_clock.h | AI 可经 ioctl 控制该设备 | 243:PTP_PIN_GETFUNC2 | PTP_PIN_GETFUNC2 |
| PTP_PIN_SETFUNC2 | ioctl（dir=W） | type=PTP_CLK_MAGIC nr=16 size=struct ptp_pin_desc | include/uapi/linux/ptp_clock.h | AI 可经 ioctl 控制该设备 | 244:PTP_PIN_SETFUNC2 | PTP_PIN_SETFUNC2 |
| PTP_SYS_OFFSET_PRECISE2 | ioctl（dir=-） | type=PTP_CLK_MAGIC nr=19 size=0 | include/uapi/linux/ptp_clock.h | AI 可经 ioctl 控制该设备 | 245:PTP_SYS_OFFSET_PRECISE2 | PTP_SYS_OFFSET_PRECISE2 |
| PTP_SYS_OFFSET_EXTENDED2 | ioctl（dir=-） | type=PTP_CLK_MAGIC nr=19 size=0 | include/uapi/linux/ptp_clock.h | AI 可经 ioctl 控制该设备 | 247:PTP_SYS_OFFSET_EXTENDED2 | PTP_SYS_OFFSET_EXTENDED2 |
| PTP_MASK_CLEAR_ALL | ioctl（dir=-） | type=PTP_CLK_MAGIC nr=19 size=0 | include/uapi/linux/ptp_clock.h | AI 可经 ioctl 控制该设备 | 249:PTP_MASK_CLEAR_ALL | PTP_MASK_CLEAR_ALL |
| PTP_MASK_EN_SINGLE | ioctl（dir=W） | type=PTP_CLK_MAGIC nr=20 size=unsigned int | include/uapi/linux/ptp_clock.h | AI 可经 ioctl 控制该设备 | 250:PTP_MASK_EN_SINGLE | PTP_MASK_EN_SINGLE |
| PWM_IOCTL_REQUEST | ioctl（dir=-） | type=0x75 nr=1 size=0 | include/uapi/linux/pwm.h | AI 可经 ioctl 控制该设备 | 27:PWM_IOCTL_REQUEST | PWM_IOCTL_REQUEST |
| PWM_IOCTL_FREE | ioctl（dir=-） | type=0x75 nr=2 size=0 | include/uapi/linux/pwm.h | AI 可经 ioctl 控制该设备 | 30:PWM_IOCTL_FREE | PWM_IOCTL_FREE |
| PWM_IOCTL_ROUNDWF | ioctl（dir=W） | type=0x75 nr=5 size=struct pwmchip_waveform | include/uapi/linux/pwm.h | AI 可经 ioctl 控制该设备 | 38:PWM_IOCTL_ROUNDWF | PWM_IOCTL_ROUNDWF |
| PWM_IOCTL_GETWF | ioctl（dir=W） | type=0x75 nr=5 size=struct pwmchip_waveform | include/uapi/linux/pwm.h | AI 可经 ioctl 控制该设备 | 41:PWM_IOCTL_GETWF | PWM_IOCTL_GETWF |
| PWM_IOCTL_SETROUNDEDWF | ioctl（dir=W） | type=0x75 nr=5 size=struct pwmchip_waveform | include/uapi/linux/pwm.h | AI 可经 ioctl 控制该设备 | 44:PWM_IOCTL_SETROUNDEDWF | PWM_IOCTL_SETROUNDEDWF |
| PWM_IOCTL_SETEXACTWF | ioctl（dir=W） | type=0x75 nr=6 size=struct pwmchip_waveform | include/uapi/linux/pwm.h | AI 可经 ioctl 控制该设备 | 51:PWM_IOCTL_SETEXACTWF | PWM_IOCTL_SETEXACTWF |
| __LINUX_RADEONFB_H__ | ioctl（dir=R） | type='@' nr=3 size=size_t | include/uapi/linux/radeonfb.h | AI 可经 ioctl 控制该设备 | 3:__LINUX_RADEONFB_H__ | __LINUX_RADEONFB_H__ |
| ATY_RADEON_LCD_ON | ioctl（dir=R） | type='@' nr=3 size=size_t | include/uapi/linux/radeonfb.h | AI 可经 ioctl 控制该设备 | 8:ATY_RADEON_LCD_ON | ATY_RADEON_LCD_ON |
| ATY_RADEON_CRT_ON | ioctl（dir=R） | type='@' nr=3 size=size_t | include/uapi/linux/radeonfb.h | AI 可经 ioctl 控制该设备 | 9:ATY_RADEON_CRT_ON | ATY_RADEON_CRT_ON |
| FBIO_RADEON_GET_MIRROR | ioctl（dir=R） | type='@' nr=3 size=size_t | include/uapi/linux/radeonfb.h | AI 可经 ioctl 控制该设备 | 12:FBIO_RADEON_GET_MIRROR | FBIO_RADEON_GET_MIRROR |
| FBIO_RADEON_SET_MIRROR | ioctl（dir=W） | type='@' nr=4 size=size_t | include/uapi/linux/radeonfb.h | AI 可经 ioctl 控制该设备 | 13:FBIO_RADEON_SET_MIRROR | FBIO_RADEON_SET_MIRROR |
| _UAPI_LINUX_RANDOM_H | ioctl（dir=R） | type='R' nr=0x00 size=int | include/uapi/linux/random.h | AI 可经 ioctl 控制该设备 | 9:_UAPI_LINUX_RANDOM_H | _UAPI_LINUX_RANDOM_H |
| RNDGETENTCNT | ioctl（dir=R） | type='R' nr=0x00 size=int | include/uapi/linux/random.h | AI 可经 ioctl 控制该设备 | 18:RNDGETENTCNT | RNDGETENTCNT |
| RNDADDTOENTCNT | ioctl（dir=W） | type='R' nr=0x01 size=int | include/uapi/linux/random.h | AI 可经 ioctl 控制该设备 | 21:RNDADDTOENTCNT | RNDADDTOENTCNT |
| RNDGETPOOL | ioctl（dir=R） | type='R' nr=0x02 size=int [2] | include/uapi/linux/random.h | AI 可经 ioctl 控制该设备 | 24:RNDGETPOOL | RNDGETPOOL |
| RNDADDENTROPY | ioctl（dir=W） | type='R' nr=0x03 size=int [2] | include/uapi/linux/random.h | AI 可经 ioctl 控制该设备 | 30:RNDADDENTROPY | RNDADDENTROPY |
| RNDZAPENTCNT | ioctl（dir=-） | type='R' nr=0x04 size=0 | include/uapi/linux/random.h | AI 可经 ioctl 控制该设备 | 33:RNDZAPENTCNT | RNDZAPENTCNT |
| RNDCLEARPOOL | ioctl（dir=-） | type='R' nr=0x06 size=0 | include/uapi/linux/random.h | AI 可经 ioctl 控制该设备 | 36:RNDCLEARPOOL | RNDCLEARPOOL |
| RNDRESEEDCRNG | ioctl（dir=-） | type='R' nr=0x07 size=0 | include/uapi/linux/random.h | AI 可经 ioctl 控制该设备 | 39:RNDRESEEDCRNG | RNDRESEEDCRNG |
| RPROC_MAGIC | ioctl（dir=W） | type=RPROC_MAGIC nr=1 size=__s32 | include/uapi/linux/remoteproc_cdev.h | AI 可经 ioctl 控制该设备 | 14:RPROC_MAGIC | RPROC_MAGIC |
| RPROC_SET_SHUTDOWN_ON_RELEASE | ioctl（dir=W） | type=RPROC_MAGIC nr=1 size=__s32 | include/uapi/linux/remoteproc_cdev.h | AI 可经 ioctl 控制该设备 | 24:RPROC_SET_SHUTDOWN_ON_RELEASE | RPROC_SET_SHUTDOWN_ON_RELEASE |
| RPROC_GET_SHUTDOWN_ON_RELEASE | ioctl（dir=R） | type=RPROC_MAGIC nr=2 size=__s32 | include/uapi/linux/remoteproc_cdev.h | AI 可经 ioctl 控制该设备 | 35:RPROC_GET_SHUTDOWN_ON_RELEASE | RPROC_GET_SHUTDOWN_ON_RELEASE |
| RFKILL_EVENT_SIZE_V1 | ioctl（dir=-） | type=RFKILL_IOC_MAGIC nr=RFKILL_IOC_NOINPUT size=0 | include/uapi/linux/rfkill.h | AI 可经 ioctl 控制该设备 | 180:RFKILL_EVENT_SIZE_V1 | RFKILL_EVENT_SIZE_V1 |
| RFKILL_IOC_MAGIC | ioctl（dir=-） | type=RFKILL_IOC_MAGIC nr=RFKILL_IOC_NOINPUT size=0 | include/uapi/linux/rfkill.h | AI 可经 ioctl 控制该设备 | 183:RFKILL_IOC_MAGIC | RFKILL_IOC_MAGIC |
| RFKILL_IOC_NOINPUT | ioctl（dir=-） | type=RFKILL_IOC_MAGIC nr=RFKILL_IOC_NOINPUT size=0 | include/uapi/linux/rfkill.h | AI 可经 ioctl 控制该设备 | 184:RFKILL_IOC_NOINPUT | RFKILL_IOC_NOINPUT |
| RFKILL_IOCTL_NOINPUT | ioctl（dir=-） | type=RFKILL_IOC_MAGIC nr=RFKILL_IOC_NOINPUT size=0 | include/uapi/linux/rfkill.h | AI 可经 ioctl 控制该设备 | 185:RFKILL_IOCTL_NOINPUT | RFKILL_IOCTL_NOINPUT |
| RFKILL_IOC_MAX_SIZE | ioctl（dir=W） | type=RFKILL_IOC_MAGIC nr=RFKILL_IOC_MAX_SIZE size=__u32 | include/uapi/linux/rfkill.h | AI 可经 ioctl 控制该设备 | 186:RFKILL_IOC_MAX_SIZE | RFKILL_IOC_MAX_SIZE |
| RFKILL_IOCTL_MAX_SIZE | ioctl（dir=W） | type=RFKILL_IOC_MAGIC nr=RFKILL_IOC_MAX_SIZE size=__u32 | include/uapi/linux/rfkill.h | AI 可经 ioctl 控制该设备 | 187:RFKILL_IOCTL_MAX_SIZE | RFKILL_IOCTL_MAX_SIZE |
| RIO_CM_IOC_MAGIC | ioctl（dir=W） | type=RIO_CM_IOC_MAGIC nr=4 size=__u16 | include/uapi/linux/rio_cm_cdev.h | AI 可经 ioctl 控制该设备 | 65:RIO_CM_IOC_MAGIC | RIO_CM_IOC_MAGIC |
| RIO_CM_EP_GET_LIST_SIZE | ioctl（dir=W） | type=RIO_CM_IOC_MAGIC nr=4 size=__u16 | include/uapi/linux/rio_cm_cdev.h | AI 可经 ioctl 控制该设备 | 67:RIO_CM_EP_GET_LIST_SIZE | RIO_CM_EP_GET_LIST_SIZE |
| RIO_CM_EP_GET_LIST | ioctl（dir=W） | type=RIO_CM_IOC_MAGIC nr=4 size=__u16 | include/uapi/linux/rio_cm_cdev.h | AI 可经 ioctl 控制该设备 | 68:RIO_CM_EP_GET_LIST | RIO_CM_EP_GET_LIST |
| RIO_CM_CHAN_CREATE | ioctl（dir=W） | type=RIO_CM_IOC_MAGIC nr=4 size=__u16 | include/uapi/linux/rio_cm_cdev.h | AI 可经 ioctl 控制该设备 | 69:RIO_CM_CHAN_CREATE | RIO_CM_CHAN_CREATE |
| RIO_CM_CHAN_CLOSE | ioctl（dir=W） | type=RIO_CM_IOC_MAGIC nr=4 size=__u16 | include/uapi/linux/rio_cm_cdev.h | AI 可经 ioctl 控制该设备 | 70:RIO_CM_CHAN_CLOSE | RIO_CM_CHAN_CLOSE |
| RIO_CM_CHAN_BIND | ioctl（dir=W） | type=RIO_CM_IOC_MAGIC nr=5 size=struct rio_cm_channel | include/uapi/linux/rio_cm_cdev.h | AI 可经 ioctl 控制该设备 | 71:RIO_CM_CHAN_BIND | RIO_CM_CHAN_BIND |
| RIO_CM_CHAN_LISTEN | ioctl（dir=W） | type=RIO_CM_IOC_MAGIC nr=6 size=__u16 | include/uapi/linux/rio_cm_cdev.h | AI 可经 ioctl 控制该设备 | 72:RIO_CM_CHAN_LISTEN | RIO_CM_CHAN_LISTEN |
| RIO_CM_CHAN_ACCEPT | ioctl（dir=W） | type=RIO_CM_IOC_MAGIC nr=8 size=struct rio_cm_channel | include/uapi/linux/rio_cm_cdev.h | AI 可经 ioctl 控制该设备 | 73:RIO_CM_CHAN_ACCEPT | RIO_CM_CHAN_ACCEPT |
| RIO_CM_CHAN_CONNECT | ioctl（dir=W） | type=RIO_CM_IOC_MAGIC nr=8 size=struct rio_cm_channel | include/uapi/linux/rio_cm_cdev.h | AI 可经 ioctl 控制该设备 | 74:RIO_CM_CHAN_CONNECT | RIO_CM_CHAN_CONNECT |
| RIO_CM_CHAN_SEND | ioctl（dir=W） | type=RIO_CM_IOC_MAGIC nr=9 size=struct rio_cm_msg | include/uapi/linux/rio_cm_cdev.h | AI 可经 ioctl 控制该设备 | 75:RIO_CM_CHAN_SEND | RIO_CM_CHAN_SEND |
| RIO_MAX_DEVNAME_SZ | ioctl（dir=W） | type=RIO_MPORT_DRV_MAGIC nr=1 size=__u16 | include/uapi/linux/rio_mport_cdev.h | AI 可经 ioctl 控制该设备 | 216:RIO_MAX_DEVNAME_SZ | RIO_MAX_DEVNAME_SZ |
| RIO_MPORT_DRV_MAGIC | ioctl（dir=W） | type=RIO_MPORT_DRV_MAGIC nr=1 size=__u16 | include/uapi/linux/rio_mport_cdev.h | AI 可经 ioctl 控制该设备 | 227:RIO_MPORT_DRV_MAGIC | RIO_MPORT_DRV_MAGIC |
| RIO_MPORT_MAINT_HDID_SET | ioctl（dir=W） | type=RIO_MPORT_DRV_MAGIC nr=1 size=__u16 | include/uapi/linux/rio_mport_cdev.h | AI 可经 ioctl 控制该设备 | 229:RIO_MPORT_MAINT_HDID_SET | RIO_MPORT_MAINT_HDID_SET |
| RIO_MPORT_MAINT_COMPTAG_SET | ioctl（dir=W） | type=RIO_MPORT_DRV_MAGIC nr=2 size=__u32 | include/uapi/linux/rio_mport_cdev.h | AI 可经 ioctl 控制该设备 | 231:RIO_MPORT_MAINT_COMPTAG_SET | RIO_MPORT_MAINT_COMPTAG_SET |
| RIO_MPORT_MAINT_PORT_IDX_GET | ioctl（dir=R） | type=RIO_MPORT_DRV_MAGIC nr=3 size=__u32 | include/uapi/linux/rio_mport_cdev.h | AI 可经 ioctl 控制该设备 | 233:RIO_MPORT_MAINT_PORT_IDX_GET | RIO_MPORT_MAINT_PORT_IDX_GET |
| RIO_MPORT_GET_PROPERTIES | ioctl（dir=R） | type=RIO_MPORT_DRV_MAGIC nr=4 size=struct rio_mport_properties | include/uapi/linux/rio_mport_cdev.h | AI 可经 ioctl 控制该设备 | 235:RIO_MPORT_GET_PROPERTIES | RIO_MPORT_GET_PROPERTIES |
| RIO_MPORT_MAINT_READ_LOCAL | ioctl（dir=R） | type=RIO_MPORT_DRV_MAGIC nr=5 size=struct rio_mport_maint_io | include/uapi/linux/rio_mport_cdev.h | AI 可经 ioctl 控制该设备 | 237:RIO_MPORT_MAINT_READ_LOCAL | RIO_MPORT_MAINT_READ_LOCAL |
| RIO_MPORT_MAINT_WRITE_LOCAL | ioctl（dir=W） | type=RIO_MPORT_DRV_MAGIC nr=6 size=struct rio_mport_maint_io | include/uapi/linux/rio_mport_cdev.h | AI 可经 ioctl 控制该设备 | 239:RIO_MPORT_MAINT_WRITE_LOCAL | RIO_MPORT_MAINT_WRITE_LOCAL |
| RIO_MPORT_MAINT_READ_REMOTE | ioctl（dir=R） | type=RIO_MPORT_DRV_MAGIC nr=7 size=struct rio_mport_maint_io | include/uapi/linux/rio_mport_cdev.h | AI 可经 ioctl 控制该设备 | 241:RIO_MPORT_MAINT_READ_REMOTE | RIO_MPORT_MAINT_READ_REMOTE |
| RIO_MPORT_MAINT_WRITE_REMOTE | ioctl（dir=W） | type=RIO_MPORT_DRV_MAGIC nr=8 size=struct rio_mport_maint_io | include/uapi/linux/rio_mport_cdev.h | AI 可经 ioctl 控制该设备 | 243:RIO_MPORT_MAINT_WRITE_REMOTE | RIO_MPORT_MAINT_WRITE_REMOTE |
| RIO_ENABLE_DOORBELL_RANGE | ioctl（dir=W） | type=RIO_MPORT_DRV_MAGIC nr=9 size=struct rio_doorbell_filter | include/uapi/linux/rio_mport_cdev.h | AI 可经 ioctl 控制该设备 | 245:RIO_ENABLE_DOORBELL_RANGE | RIO_ENABLE_DOORBELL_RANGE |
| RIO_DISABLE_DOORBELL_RANGE | ioctl（dir=W） | type=RIO_MPORT_DRV_MAGIC nr=10 size=struct rio_doorbell_filter | include/uapi/linux/rio_mport_cdev.h | AI 可经 ioctl 控制该设备 | 247:RIO_DISABLE_DOORBELL_RANGE | RIO_DISABLE_DOORBELL_RANGE |
| RIO_ENABLE_PORTWRITE_RANGE | ioctl（dir=W） | type=RIO_MPORT_DRV_MAGIC nr=11 size=struct rio_pw_filter | include/uapi/linux/rio_mport_cdev.h | AI 可经 ioctl 控制该设备 | 249:RIO_ENABLE_PORTWRITE_RANGE | RIO_ENABLE_PORTWRITE_RANGE |
| RIO_DISABLE_PORTWRITE_RANGE | ioctl（dir=W） | type=RIO_MPORT_DRV_MAGIC nr=12 size=struct rio_pw_filter | include/uapi/linux/rio_mport_cdev.h | AI 可经 ioctl 控制该设备 | 251:RIO_DISABLE_PORTWRITE_RANGE | RIO_DISABLE_PORTWRITE_RANGE |
| RIO_SET_EVENT_MASK | ioctl（dir=W） | type=RIO_MPORT_DRV_MAGIC nr=13 size=__u32 | include/uapi/linux/rio_mport_cdev.h | AI 可经 ioctl 控制该设备 | 253:RIO_SET_EVENT_MASK | RIO_SET_EVENT_MASK |
| RIO_GET_EVENT_MASK | ioctl（dir=R） | type=RIO_MPORT_DRV_MAGIC nr=14 size=__u32 | include/uapi/linux/rio_mport_cdev.h | AI 可经 ioctl 控制该设备 | 255:RIO_GET_EVENT_MASK | RIO_GET_EVENT_MASK |
| RIO_MAP_OUTBOUND | ioctl（dir=W） | type=RIO_MPORT_DRV_MAGIC nr=16 size=struct rio_mmap | include/uapi/linux/rio_mport_cdev.h | AI 可经 ioctl 控制该设备 | 257:RIO_MAP_OUTBOUND | RIO_MAP_OUTBOUND |
| RIO_UNMAP_OUTBOUND | ioctl（dir=W） | type=RIO_MPORT_DRV_MAGIC nr=16 size=struct rio_mmap | include/uapi/linux/rio_mport_cdev.h | AI 可经 ioctl 控制该设备 | 259:RIO_UNMAP_OUTBOUND | RIO_UNMAP_OUTBOUND |
| RIO_MAP_INBOUND | ioctl（dir=W） | type=RIO_MPORT_DRV_MAGIC nr=18 size=__u64 | include/uapi/linux/rio_mport_cdev.h | AI 可经 ioctl 控制该设备 | 261:RIO_MAP_INBOUND | RIO_MAP_INBOUND |
| RIO_UNMAP_INBOUND | ioctl（dir=W） | type=RIO_MPORT_DRV_MAGIC nr=18 size=__u64 | include/uapi/linux/rio_mport_cdev.h | AI 可经 ioctl 控制该设备 | 263:RIO_UNMAP_INBOUND | RIO_UNMAP_INBOUND |
| RIO_ALLOC_DMA | ioctl（dir=W） | type=RIO_MPORT_DRV_MAGIC nr=20 size=__u64 | include/uapi/linux/rio_mport_cdev.h | AI 可经 ioctl 控制该设备 | 265:RIO_ALLOC_DMA | RIO_ALLOC_DMA |
| RIO_FREE_DMA | ioctl（dir=W） | type=RIO_MPORT_DRV_MAGIC nr=20 size=__u64 | include/uapi/linux/rio_mport_cdev.h | AI 可经 ioctl 控制该设备 | 267:RIO_FREE_DMA | RIO_FREE_DMA |
| RIO_TRANSFER | ioctl（dir=W） | type=RIO_MPORT_DRV_MAGIC nr=22 size=struct rio_async_tx_wait | include/uapi/linux/rio_mport_cdev.h | AI 可经 ioctl 控制该设备 | 269:RIO_TRANSFER | RIO_TRANSFER |
| RIO_WAIT_FOR_ASYNC | ioctl（dir=W） | type=RIO_MPORT_DRV_MAGIC nr=22 size=struct rio_async_tx_wait | include/uapi/linux/rio_mport_cdev.h | AI 可经 ioctl 控制该设备 | 271:RIO_WAIT_FOR_ASYNC | RIO_WAIT_FOR_ASYNC |
| RIO_DEV_ADD | ioctl（dir=W） | type=RIO_MPORT_DRV_MAGIC nr=23 size=struct rio_rdev_info | include/uapi/linux/rio_mport_cdev.h | AI 可经 ioctl 控制该设备 | 273:RIO_DEV_ADD | RIO_DEV_ADD |
| RIO_DEV_DEL | ioctl（dir=W） | type=RIO_MPORT_DRV_MAGIC nr=24 size=struct rio_rdev_info | include/uapi/linux/rio_mport_cdev.h | AI 可经 ioctl 控制该设备 | 275:RIO_DEV_DEL | RIO_DEV_DEL |
| RPMSG_CREATE_EPT_IOCTL | ioctl（dir=W） | type=0xb5 nr=0x1 size=struct rpmsg_endpoint_info | include/uapi/linux/rpmsg.h | AI 可经 ioctl 控制该设备 | 29:RPMSG_CREATE_EPT_IOCTL | RPMSG_CREATE_EPT_IOCTL |
| RPMSG_DESTROY_EPT_IOCTL | ioctl（dir=-） | type=0xb5 nr=0x2 size=0 | include/uapi/linux/rpmsg.h | AI 可经 ioctl 控制该设备 | 34:RPMSG_DESTROY_EPT_IOCTL | RPMSG_DESTROY_EPT_IOCTL |
| RPMSG_CREATE_DEV_IOCTL | ioctl（dir=W） | type=0xb5 nr=0x3 size=struct rpmsg_endpoint_info | include/uapi/linux/rpmsg.h | AI 可经 ioctl 控制该设备 | 39:RPMSG_CREATE_DEV_IOCTL | RPMSG_CREATE_DEV_IOCTL |
| RPMSG_RELEASE_DEV_IOCTL | ioctl（dir=W） | type=0xb5 nr=0x4 size=struct rpmsg_endpoint_info | include/uapi/linux/rpmsg.h | AI 可经 ioctl 控制该设备 | 44:RPMSG_RELEASE_DEV_IOCTL | RPMSG_RELEASE_DEV_IOCTL |
| RPMSG_GET_OUTGOING_FLOWCONTROL | ioctl（dir=R） | type=0xb5 nr=0x5 size=int | include/uapi/linux/rpmsg.h | AI 可经 ioctl 控制该设备 | 49:RPMSG_GET_OUTGOING_FLOWCONTROL | RPMSG_GET_OUTGOING_FLOWCONTROL |
| RPMSG_SET_INCOMING_FLOWCONTROL | ioctl（dir=R） | type=0xb5 nr=0x6 size=int | include/uapi/linux/rpmsg.h | AI 可经 ioctl 控制该设备 | 54:RPMSG_SET_INCOMING_FLOWCONTROL | RPMSG_SET_INCOMING_FLOWCONTROL |
| RTC_AIE_ON | ioctl（dir=-） | type='p' nr=0x01 size=0 | include/uapi/linux/rtc.h | AI 可经 ioctl 控制该设备 | 86:RTC_AIE_ON | RTC_AIE_ON |
| RTC_AIE_OFF | ioctl（dir=-） | type='p' nr=0x02 size=0 | include/uapi/linux/rtc.h | AI 可经 ioctl 控制该设备 | 87:RTC_AIE_OFF | RTC_AIE_OFF |
| RTC_UIE_ON | ioctl（dir=-） | type='p' nr=0x03 size=0 | include/uapi/linux/rtc.h | AI 可经 ioctl 控制该设备 | 88:RTC_UIE_ON | RTC_UIE_ON |
| RTC_UIE_OFF | ioctl（dir=-） | type='p' nr=0x04 size=0 | include/uapi/linux/rtc.h | AI 可经 ioctl 控制该设备 | 89:RTC_UIE_OFF | RTC_UIE_OFF |
| RTC_PIE_ON | ioctl（dir=-） | type='p' nr=0x05 size=0 | include/uapi/linux/rtc.h | AI 可经 ioctl 控制该设备 | 90:RTC_PIE_ON | RTC_PIE_ON |
| RTC_PIE_OFF | ioctl（dir=-） | type='p' nr=0x06 size=0 | include/uapi/linux/rtc.h | AI 可经 ioctl 控制该设备 | 91:RTC_PIE_OFF | RTC_PIE_OFF |
| RTC_WIE_ON | ioctl（dir=-） | type='p' nr=0x0f size=0 | include/uapi/linux/rtc.h | AI 可经 ioctl 控制该设备 | 92:RTC_WIE_ON | RTC_WIE_ON |
| RTC_WIE_OFF | ioctl（dir=-） | type='p' nr=0x10 size=0 | include/uapi/linux/rtc.h | AI 可经 ioctl 控制该设备 | 93:RTC_WIE_OFF | RTC_WIE_OFF |
| RTC_ALM_SET | ioctl（dir=W） | type='p' nr=0x07 size=struct rtc_time | include/uapi/linux/rtc.h | AI 可经 ioctl 控制该设备 | 95:RTC_ALM_SET | RTC_ALM_SET |
| RTC_ALM_READ | ioctl（dir=R） | type='p' nr=0x08 size=struct rtc_time | include/uapi/linux/rtc.h | AI 可经 ioctl 控制该设备 | 96:RTC_ALM_READ | RTC_ALM_READ |
| RTC_RD_TIME | ioctl（dir=R） | type='p' nr=0x09 size=struct rtc_time | include/uapi/linux/rtc.h | AI 可经 ioctl 控制该设备 | 97:RTC_RD_TIME | RTC_RD_TIME |
| RTC_SET_TIME | ioctl（dir=W） | type='p' nr=0x0a size=struct rtc_time | include/uapi/linux/rtc.h | AI 可经 ioctl 控制该设备 | 98:RTC_SET_TIME | RTC_SET_TIME |
| RTC_IRQP_READ | ioctl（dir=R） | type='p' nr=0x0b size=unsigned long | include/uapi/linux/rtc.h | AI 可经 ioctl 控制该设备 | 99:RTC_IRQP_READ | RTC_IRQP_READ |
| RTC_IRQP_SET | ioctl（dir=W） | type='p' nr=0x0c size=unsigned long | include/uapi/linux/rtc.h | AI 可经 ioctl 控制该设备 | 100:RTC_IRQP_SET | RTC_IRQP_SET |
| RTC_EPOCH_READ | ioctl（dir=R） | type='p' nr=0x0d size=unsigned long | include/uapi/linux/rtc.h | AI 可经 ioctl 控制该设备 | 101:RTC_EPOCH_READ | RTC_EPOCH_READ |
| RTC_EPOCH_SET | ioctl（dir=W） | type='p' nr=0x0e size=unsigned long | include/uapi/linux/rtc.h | AI 可经 ioctl 控制该设备 | 102:RTC_EPOCH_SET | RTC_EPOCH_SET |
| RTC_WKALM_SET | ioctl（dir=W） | type='p' nr=0x0f size=struct rtc_wkalrm | include/uapi/linux/rtc.h | AI 可经 ioctl 控制该设备 | 104:RTC_WKALM_SET | RTC_WKALM_SET |
| RTC_WKALM_RD | ioctl（dir=R） | type='p' nr=0x10 size=struct rtc_wkalrm | include/uapi/linux/rtc.h | AI 可经 ioctl 控制该设备 | 105:RTC_WKALM_RD | RTC_WKALM_RD |
| RTC_PLL_GET | ioctl（dir=R） | type='p' nr=0x11 size=struct rtc_pll_info | include/uapi/linux/rtc.h | AI 可经 ioctl 控制该设备 | 107:RTC_PLL_GET | RTC_PLL_GET |
| RTC_PLL_SET | ioctl（dir=W） | type='p' nr=0x12 size=struct rtc_pll_info | include/uapi/linux/rtc.h | AI 可经 ioctl 控制该设备 | 108:RTC_PLL_SET | RTC_PLL_SET |
| RTC_PARAM_GET | ioctl（dir=W） | type='p' nr=0x13 size=struct rtc_param | include/uapi/linux/rtc.h | AI 可经 ioctl 控制该设备 | 110:RTC_PARAM_GET | RTC_PARAM_GET |
| RTC_PARAM_SET | ioctl（dir=W） | type='p' nr=0x14 size=struct rtc_param | include/uapi/linux/rtc.h | AI 可经 ioctl 控制该设备 | 111:RTC_PARAM_SET | RTC_PARAM_SET |
| RTC_VL_DATA_INVALID | ioctl（dir=R） | type='p' nr=0x13 size=unsigned int | include/uapi/linux/rtc.h | AI 可经 ioctl 控制该设备 | 113:RTC_VL_DATA_INVALID | RTC_VL_DATA_INVALID |
| RTC_VL_BACKUP_LOW | ioctl（dir=R） | type='p' nr=0x13 size=unsigned int | include/uapi/linux/rtc.h | AI 可经 ioctl 控制该设备 | 114:RTC_VL_BACKUP_LOW | RTC_VL_BACKUP_LOW |
| RTC_VL_BACKUP_EMPTY | ioctl（dir=R） | type='p' nr=0x13 size=unsigned int | include/uapi/linux/rtc.h | AI 可经 ioctl 控制该设备 | 115:RTC_VL_BACKUP_EMPTY | RTC_VL_BACKUP_EMPTY |
| RTC_VL_ACCURACY_LOW | ioctl（dir=R） | type='p' nr=0x13 size=unsigned int | include/uapi/linux/rtc.h | AI 可经 ioctl 控制该设备 | 116:RTC_VL_ACCURACY_LOW | RTC_VL_ACCURACY_LOW |
| RTC_VL_BACKUP_SWITCH | ioctl（dir=R） | type='p' nr=0x13 size=unsigned int | include/uapi/linux/rtc.h | AI 可经 ioctl 控制该设备 | 117:RTC_VL_BACKUP_SWITCH | RTC_VL_BACKUP_SWITCH |
| RTC_VL_READ | ioctl（dir=R） | type='p' nr=0x13 size=unsigned int | include/uapi/linux/rtc.h | AI 可经 ioctl 控制该设备 | 119:RTC_VL_READ | RTC_VL_READ |
| RTC_VL_CLR | ioctl（dir=-） | type='p' nr=0x14 size=0 | include/uapi/linux/rtc.h | AI 可经 ioctl 控制该设备 | 120:RTC_VL_CLR | RTC_VL_CLR |
| SCIF_BIND | ioctl（dir=W） | type='s' nr=2 size=__s32 | include/uapi/linux/scif_ioctl.h | AI 可经 ioctl 控制该设备 | 198:SCIF_BIND | SCIF_BIND |
| SCIF_LISTEN | ioctl（dir=W） | type='s' nr=2 size=__s32 | include/uapi/linux/scif_ioctl.h | AI 可经 ioctl 控制该设备 | 199:SCIF_LISTEN | SCIF_LISTEN |
| SECCOMP_IOCTL_NOTIF_RECV | ioctl（dir=W） | type=2 nr=__u64 size=0 | include/uapi/linux/seccomp.h | AI 可经 ioctl 控制该设备 | 147:SECCOMP_IOCTL_NOTIF_RECV | SECCOMP_IOCTL_NOTIF_RECV |
| SECCOMP_IOCTL_NOTIF_SEND | ioctl（dir=W） | type=2 nr=__u64 size=0 | include/uapi/linux/seccomp.h | AI 可经 ioctl 控制该设备 | 148:SECCOMP_IOCTL_NOTIF_SEND | SECCOMP_IOCTL_NOTIF_SEND |
| SECCOMP_IOCTL_NOTIF_ID_VALID | ioctl（dir=W） | type=2 nr=__u64 size=0 | include/uapi/linux/seccomp.h | AI 可经 ioctl 控制该设备 | 150:SECCOMP_IOCTL_NOTIF_ID_VALID | SECCOMP_IOCTL_NOTIF_ID_VALID |
| SECCOMP_IOCTL_NOTIF_ADDFD | ioctl（dir=W） | type=3 nr=\ 						struct seccomp_notif_addfd size=0 | include/uapi/linux/seccomp.h | AI 可经 ioctl 控制该设备 | 152:SECCOMP_IOCTL_NOTIF_ADDFD | SECCOMP_IOCTL_NOTIF_ADDFD |
| SECCOMP_IOCTL_NOTIF_SET_FLAGS | ioctl（dir=W） | type=4 nr=__u64 size=0 | include/uapi/linux/seccomp.h | AI 可经 ioctl 控制该设备 | 155:SECCOMP_IOCTL_NOTIF_SET_FLAGS | SECCOMP_IOCTL_NOTIF_SET_FLAGS |
| IOC_OPAL_SAVE | ioctl（dir=W） | type='p' nr=220 size=struct opal_lock_unlock | include/uapi/linux/sed-opal.h | AI 可经 ioctl 控制该设备 | 197:IOC_OPAL_SAVE | IOC_OPAL_SAVE |
| IOC_OPAL_LOCK_UNLOCK | ioctl（dir=W） | type='p' nr=221 size=struct opal_lock_unlock | include/uapi/linux/sed-opal.h | AI 可经 ioctl 控制该设备 | 198:IOC_OPAL_LOCK_UNLOCK | IOC_OPAL_LOCK_UNLOCK |
| IOC_OPAL_TAKE_OWNERSHIP | ioctl（dir=W） | type='p' nr=222 size=struct opal_key | include/uapi/linux/sed-opal.h | AI 可经 ioctl 控制该设备 | 199:IOC_OPAL_TAKE_OWNERSHIP | IOC_OPAL_TAKE_OWNERSHIP |
| IOC_OPAL_ACTIVATE_LSP | ioctl（dir=W） | type='p' nr=223 size=struct opal_lr_act | include/uapi/linux/sed-opal.h | AI 可经 ioctl 控制该设备 | 200:IOC_OPAL_ACTIVATE_LSP | IOC_OPAL_ACTIVATE_LSP |
| IOC_OPAL_SET_PW | ioctl（dir=W） | type='p' nr=224 size=struct opal_new_pw | include/uapi/linux/sed-opal.h | AI 可经 ioctl 控制该设备 | 201:IOC_OPAL_SET_PW | IOC_OPAL_SET_PW |
| IOC_OPAL_ACTIVATE_USR | ioctl（dir=W） | type='p' nr=225 size=struct opal_session_info | include/uapi/linux/sed-opal.h | AI 可经 ioctl 控制该设备 | 202:IOC_OPAL_ACTIVATE_USR | IOC_OPAL_ACTIVATE_USR |
| IOC_OPAL_REVERT_TPR | ioctl（dir=W） | type='p' nr=226 size=struct opal_key | include/uapi/linux/sed-opal.h | AI 可经 ioctl 控制该设备 | 203:IOC_OPAL_REVERT_TPR | IOC_OPAL_REVERT_TPR |
| IOC_OPAL_LR_SETUP | ioctl（dir=W） | type='p' nr=227 size=struct opal_user_lr_setup | include/uapi/linux/sed-opal.h | AI 可经 ioctl 控制该设备 | 204:IOC_OPAL_LR_SETUP | IOC_OPAL_LR_SETUP |
| IOC_OPAL_ADD_USR_TO_LR | ioctl（dir=W） | type='p' nr=228 size=struct opal_lock_unlock | include/uapi/linux/sed-opal.h | AI 可经 ioctl 控制该设备 | 205:IOC_OPAL_ADD_USR_TO_LR | IOC_OPAL_ADD_USR_TO_LR |
| IOC_OPAL_ENABLE_DISABLE_MBR | ioctl（dir=W） | type='p' nr=229 size=struct opal_mbr_data | include/uapi/linux/sed-opal.h | AI 可经 ioctl 控制该设备 | 206:IOC_OPAL_ENABLE_DISABLE_MBR | IOC_OPAL_ENABLE_DISABLE_MBR |
| IOC_OPAL_ERASE_LR | ioctl（dir=W） | type='p' nr=230 size=struct opal_session_info | include/uapi/linux/sed-opal.h | AI 可经 ioctl 控制该设备 | 207:IOC_OPAL_ERASE_LR | IOC_OPAL_ERASE_LR |
| IOC_OPAL_SECURE_ERASE_LR | ioctl（dir=W） | type='p' nr=231 size=struct opal_session_info | include/uapi/linux/sed-opal.h | AI 可经 ioctl 控制该设备 | 208:IOC_OPAL_SECURE_ERASE_LR | IOC_OPAL_SECURE_ERASE_LR |
| IOC_OPAL_PSID_REVERT_TPR | ioctl（dir=W） | type='p' nr=232 size=struct opal_key | include/uapi/linux/sed-opal.h | AI 可经 ioctl 控制该设备 | 209:IOC_OPAL_PSID_REVERT_TPR | IOC_OPAL_PSID_REVERT_TPR |
| IOC_OPAL_MBR_DONE | ioctl（dir=W） | type='p' nr=233 size=struct opal_mbr_done | include/uapi/linux/sed-opal.h | AI 可经 ioctl 控制该设备 | 210:IOC_OPAL_MBR_DONE | IOC_OPAL_MBR_DONE |
| IOC_OPAL_WRITE_SHADOW_MBR | ioctl（dir=W） | type='p' nr=234 size=struct opal_shadow_mbr | include/uapi/linux/sed-opal.h | AI 可经 ioctl 控制该设备 | 211:IOC_OPAL_WRITE_SHADOW_MBR | IOC_OPAL_WRITE_SHADOW_MBR |
| IOC_OPAL_GENERIC_TABLE_RW | ioctl（dir=W） | type='p' nr=235 size=struct opal_read_write_table | include/uapi/linux/sed-opal.h | AI 可经 ioctl 控制该设备 | 212:IOC_OPAL_GENERIC_TABLE_RW | IOC_OPAL_GENERIC_TABLE_RW |
| IOC_OPAL_GET_STATUS | ioctl（dir=R） | type='p' nr=236 size=struct opal_status | include/uapi/linux/sed-opal.h | AI 可经 ioctl 控制该设备 | 213:IOC_OPAL_GET_STATUS | IOC_OPAL_GET_STATUS |
| IOC_OPAL_GET_LR_STATUS | ioctl（dir=W） | type='p' nr=237 size=struct opal_lr_status | include/uapi/linux/sed-opal.h | AI 可经 ioctl 控制该设备 | 214:IOC_OPAL_GET_LR_STATUS | IOC_OPAL_GET_LR_STATUS |
| IOC_OPAL_GET_GEOMETRY | ioctl（dir=R） | type='p' nr=238 size=struct opal_geometry | include/uapi/linux/sed-opal.h | AI 可经 ioctl 控制该设备 | 215:IOC_OPAL_GET_GEOMETRY | IOC_OPAL_GET_GEOMETRY |
| IOC_OPAL_DISCOVERY | ioctl（dir=W） | type='p' nr=239 size=struct opal_discovery | include/uapi/linux/sed-opal.h | AI 可经 ioctl 控制该设备 | 216:IOC_OPAL_DISCOVERY | IOC_OPAL_DISCOVERY |
| IOC_OPAL_REVERT_LSP | ioctl（dir=W） | type='p' nr=240 size=struct opal_revert_lsp | include/uapi/linux/sed-opal.h | AI 可经 ioctl 控制该设备 | 217:IOC_OPAL_REVERT_LSP | IOC_OPAL_REVERT_LSP |
| IOC_OPAL_SET_SID_PW | ioctl（dir=W） | type='p' nr=241 size=struct opal_new_pw | include/uapi/linux/sed-opal.h | AI 可经 ioctl 控制该设备 | 218:IOC_OPAL_SET_SID_PW | IOC_OPAL_SET_SID_PW |
| _UAPI_SERIO_H | ioctl（dir=W） | type='q' nr=0x01 size=unsigned long | include/uapi/linux/serio.h | AI 可经 ioctl 控制该设备 | 10:_UAPI_SERIO_H | _UAPI_SERIO_H |
| SPIOCSTYPE | ioctl（dir=W） | type='q' nr=0x01 size=unsigned long | include/uapi/linux/serio.h | AI 可经 ioctl 控制该设备 | 15:SPIOCSTYPE | SPIOCSTYPE |
| SIOCINQ | ioctl（dir=R） | type=SOCK_IOC_TYPE nr=0x06 size=long long[2] | include/uapi/linux/sockios.h | AI 可经 ioctl 控制该设备 | 26:SIOCINQ | SIOCINQ |
| SIOCOUTQ | ioctl（dir=R） | type=SOCK_IOC_TYPE nr=0x06 size=long long[2] | include/uapi/linux/sockios.h | AI 可经 ioctl 控制该设备 | 27:SIOCOUTQ | SIOCOUTQ |
| SOCK_IOC_TYPE | ioctl（dir=R） | type=SOCK_IOC_TYPE nr=0x06 size=long long[2] | include/uapi/linux/sockios.h | AI 可经 ioctl 控制该设备 | 29:SOCK_IOC_TYPE | SOCK_IOC_TYPE |
| SIOCGSTAMP_NEW | ioctl（dir=R） | type=SOCK_IOC_TYPE nr=0x06 size=long long[2] | include/uapi/linux/sockios.h | AI 可经 ioctl 控制该设备 | 36:SIOCGSTAMP_NEW | SIOCGSTAMP_NEW |
| SIOCGSTAMPNS_NEW | ioctl（dir=R） | type=SOCK_IOC_TYPE nr=0x07 size=long long[2] | include/uapi/linux/sockios.h | AI 可经 ioctl 控制该设备 | 38:SIOCGSTAMPNS_NEW | SIOCGSTAMPNS_NEW |
| SONET_GETSTAT | ioctl（dir=R） | type='a' nr=ATMIOC_PHYTYP size=struct sonet_stats | include/uapi/linux/sonet.h | AI 可经 ioctl 控制该设备 | 28:SONET_GETSTAT | SONET_GETSTAT |
| SONET_GETSTATZ | ioctl（dir=R） | type='a' nr=ATMIOC_PHYTYP+1 size=struct sonet_stats | include/uapi/linux/sonet.h | AI 可经 ioctl 控制该设备 | 30:SONET_GETSTATZ | SONET_GETSTATZ |
| SONET_SETDIAG | ioctl（dir=R） | type='a' nr=ATMIOC_PHYTYP+4 size=int | include/uapi/linux/sonet.h | AI 可经 ioctl 控制该设备 | 32:SONET_SETDIAG | SONET_SETDIAG |
| SONET_CLRDIAG | ioctl（dir=R） | type='a' nr=ATMIOC_PHYTYP+4 size=int | include/uapi/linux/sonet.h | AI 可经 ioctl 控制该设备 | 34:SONET_CLRDIAG | SONET_CLRDIAG |
| SONET_GETDIAG | ioctl（dir=R） | type='a' nr=ATMIOC_PHYTYP+4 size=int | include/uapi/linux/sonet.h | AI 可经 ioctl 控制该设备 | 36:SONET_GETDIAG | SONET_GETDIAG |
| SONET_SETFRAMING | ioctl（dir=W） | type='a' nr=ATMIOC_PHYTYP+5 size=int | include/uapi/linux/sonet.h | AI 可经 ioctl 控制该设备 | 38:SONET_SETFRAMING | SONET_SETFRAMING |
| SONET_GETFRAMING | ioctl（dir=R） | type='a' nr=ATMIOC_PHYTYP+6 size=int | include/uapi/linux/sonet.h | AI 可经 ioctl 控制该设备 | 40:SONET_GETFRAMING | SONET_GETFRAMING |
| SONET_GETFRSENSE | ioctl（dir=R） | type='a' nr=ATMIOC_PHYTYP+7 size=\   unsigned char[SONET_FRSENSE_SIZE] | include/uapi/linux/sonet.h | AI 可经 ioctl 控制该设备 | 42:SONET_GETFRSENSE | SONET_GETFRSENSE |
| SONYPI_EVENT_MODEKEY_PRESSED | ioctl（dir=R） | type='v' nr=0 size=__u8 | include/uapi/linux/sonypi.h | AI 可经 ioctl 控制该设备 | 109:SONYPI_EVENT_MODEKEY_PRESSED | SONYPI_EVENT_MODEKEY_PRESSED |
| SONYPI_EVENT_PKEY_P4 | ioctl（dir=R） | type='v' nr=0 size=__u8 | include/uapi/linux/sonypi.h | AI 可经 ioctl 控制该设备 | 110:SONYPI_EVENT_PKEY_P4 | SONYPI_EVENT_PKEY_P4 |
| SONYPI_EVENT_PKEY_P5 | ioctl（dir=R） | type='v' nr=0 size=__u8 | include/uapi/linux/sonypi.h | AI 可经 ioctl 控制该设备 | 111:SONYPI_EVENT_PKEY_P5 | SONYPI_EVENT_PKEY_P5 |
| SONYPI_EVENT_SETTINGKEY_PRESSED | ioctl（dir=R） | type='v' nr=0 size=__u8 | include/uapi/linux/sonypi.h | AI 可经 ioctl 控制该设备 | 112:SONYPI_EVENT_SETTINGKEY_PRESSED | SONYPI_EVENT_SETTINGKEY_PRESSED |
| SONYPI_EVENT_VOLUME_INC_PRESSED | ioctl（dir=R） | type='v' nr=0 size=__u8 | include/uapi/linux/sonypi.h | AI 可经 ioctl 控制该设备 | 113:SONYPI_EVENT_VOLUME_INC_PRESSED | SONYPI_EVENT_VOLUME_INC_PRESSED |
| SONYPI_EVENT_VOLUME_DEC_PRESSED | ioctl（dir=R） | type='v' nr=0 size=__u8 | include/uapi/linux/sonypi.h | AI 可经 ioctl 控制该设备 | 114:SONYPI_EVENT_VOLUME_DEC_PRESSED | SONYPI_EVENT_VOLUME_DEC_PRESSED |
| SONYPI_EVENT_BRIGHTNESS_PRESSED | ioctl（dir=R） | type='v' nr=0 size=__u8 | include/uapi/linux/sonypi.h | AI 可经 ioctl 控制该设备 | 115:SONYPI_EVENT_BRIGHTNESS_PRESSED | SONYPI_EVENT_BRIGHTNESS_PRESSED |
| SONYPI_EVENT_MEDIA_PRESSED | ioctl（dir=R） | type='v' nr=0 size=__u8 | include/uapi/linux/sonypi.h | AI 可经 ioctl 控制该设备 | 116:SONYPI_EVENT_MEDIA_PRESSED | SONYPI_EVENT_MEDIA_PRESSED |
| SONYPI_EVENT_VENDOR_PRESSED | ioctl（dir=R） | type='v' nr=0 size=__u8 | include/uapi/linux/sonypi.h | AI 可经 ioctl 控制该设备 | 117:SONYPI_EVENT_VENDOR_PRESSED | SONYPI_EVENT_VENDOR_PRESSED |
| SONYPI_IOCGBRT | ioctl（dir=R） | type='v' nr=0 size=__u8 | include/uapi/linux/sonypi.h | AI 可经 ioctl 控制该设备 | 120:SONYPI_IOCGBRT | SONYPI_IOCGBRT |
| SONYPI_IOCSBRT | ioctl（dir=W） | type='v' nr=0 size=__u8 | include/uapi/linux/sonypi.h | AI 可经 ioctl 控制该设备 | 121:SONYPI_IOCSBRT | SONYPI_IOCSBRT |
| SONYPI_IOCGBAT1CAP | ioctl（dir=R） | type='v' nr=2 size=__u16 | include/uapi/linux/sonypi.h | AI 可经 ioctl 控制该设备 | 124:SONYPI_IOCGBAT1CAP | SONYPI_IOCGBAT1CAP |
| SONYPI_IOCGBAT1REM | ioctl（dir=R） | type='v' nr=3 size=__u16 | include/uapi/linux/sonypi.h | AI 可经 ioctl 控制该设备 | 125:SONYPI_IOCGBAT1REM | SONYPI_IOCGBAT1REM |
| SONYPI_IOCGBAT2CAP | ioctl（dir=R） | type='v' nr=4 size=__u16 | include/uapi/linux/sonypi.h | AI 可经 ioctl 控制该设备 | 126:SONYPI_IOCGBAT2CAP | SONYPI_IOCGBAT2CAP |
| SONYPI_IOCGBAT2REM | ioctl（dir=R） | type='v' nr=5 size=__u16 | include/uapi/linux/sonypi.h | AI 可经 ioctl 控制该设备 | 127:SONYPI_IOCGBAT2REM | SONYPI_IOCGBAT2REM |
| SONYPI_BFLAGS_B1 | ioctl（dir=R） | type='v' nr=7 size=__u8 | include/uapi/linux/sonypi.h | AI 可经 ioctl 控制该设备 | 130:SONYPI_BFLAGS_B1 | SONYPI_BFLAGS_B1 |
| SONYPI_BFLAGS_B2 | ioctl（dir=R） | type='v' nr=7 size=__u8 | include/uapi/linux/sonypi.h | AI 可经 ioctl 控制该设备 | 131:SONYPI_BFLAGS_B2 | SONYPI_BFLAGS_B2 |
| SONYPI_BFLAGS_AC | ioctl（dir=R） | type='v' nr=7 size=__u8 | include/uapi/linux/sonypi.h | AI 可经 ioctl 控制该设备 | 132:SONYPI_BFLAGS_AC | SONYPI_BFLAGS_AC |
| SONYPI_IOCGBATFLAGS | ioctl（dir=R） | type='v' nr=7 size=__u8 | include/uapi/linux/sonypi.h | AI 可经 ioctl 控制该设备 | 133:SONYPI_IOCGBATFLAGS | SONYPI_IOCGBATFLAGS |
| SONYPI_IOCGBLUE | ioctl（dir=R） | type='v' nr=8 size=__u8 | include/uapi/linux/sonypi.h | AI 可经 ioctl 控制该设备 | 136:SONYPI_IOCGBLUE | SONYPI_IOCGBLUE |
| SONYPI_IOCSBLUE | ioctl（dir=W） | type='v' nr=9 size=__u8 | include/uapi/linux/sonypi.h | AI 可经 ioctl 控制该设备 | 137:SONYPI_IOCSBLUE | SONYPI_IOCSBLUE |
| SONYPI_IOCGFAN | ioctl（dir=R） | type='v' nr=10 size=__u8 | include/uapi/linux/sonypi.h | AI 可经 ioctl 控制该设备 | 140:SONYPI_IOCGFAN | SONYPI_IOCGFAN |
| SONYPI_IOCSFAN | ioctl（dir=W） | type='v' nr=11 size=__u8 | include/uapi/linux/sonypi.h | AI 可经 ioctl 控制该设备 | 141:SONYPI_IOCSFAN | SONYPI_IOCSFAN |
| SONYPI_IOCGTEMP | ioctl（dir=R） | type='v' nr=12 size=__u8 | include/uapi/linux/sonypi.h | AI 可经 ioctl 控制该设备 | 144:SONYPI_IOCGTEMP | SONYPI_IOCGTEMP |
| STP_POLICY_ID_SET | ioctl（dir=R） | type='%' nr=1 size=struct stp_policy_id | include/uapi/linux/stm.h | AI 可经 ioctl 控制该设备 | 42:STP_POLICY_ID_SET | STP_POLICY_ID_SET |
| STP_POLICY_ID_GET | ioctl（dir=R） | type='%' nr=1 size=struct stp_policy_id | include/uapi/linux/stm.h | AI 可经 ioctl 控制该设备 | 43:STP_POLICY_ID_GET | STP_POLICY_ID_GET |
| STP_SET_OPTIONS | ioctl（dir=W） | type='%' nr=2 size=__u64 | include/uapi/linux/stm.h | AI 可经 ioctl 控制该设备 | 44:STP_SET_OPTIONS | STP_SET_OPTIONS |
| _LINUX_SUSPEND_IOCTLS_H | ioctl（dir=-） | type=SNAPSHOT_IOC_MAGIC nr=1 size=0 | include/uapi/linux/suspend_ioctls.h | AI 可经 ioctl 控制该设备 | 3:_LINUX_SUSPEND_IOCTLS_H | _LINUX_SUSPEND_IOCTLS_H |
| SNAPSHOT_IOC_MAGIC | ioctl（dir=-） | type=SNAPSHOT_IOC_MAGIC nr=1 size=0 | include/uapi/linux/suspend_ioctls.h | AI 可经 ioctl 控制该设备 | 16:SNAPSHOT_IOC_MAGIC | SNAPSHOT_IOC_MAGIC |
| SNAPSHOT_FREEZE | ioctl（dir=-） | type=SNAPSHOT_IOC_MAGIC nr=1 size=0 | include/uapi/linux/suspend_ioctls.h | AI 可经 ioctl 控制该设备 | 17:SNAPSHOT_FREEZE | SNAPSHOT_FREEZE |
| SNAPSHOT_UNFREEZE | ioctl（dir=-） | type=SNAPSHOT_IOC_MAGIC nr=2 size=0 | include/uapi/linux/suspend_ioctls.h | AI 可经 ioctl 控制该设备 | 18:SNAPSHOT_UNFREEZE | SNAPSHOT_UNFREEZE |
| SNAPSHOT_ATOMIC_RESTORE | ioctl（dir=-） | type=SNAPSHOT_IOC_MAGIC nr=4 size=0 | include/uapi/linux/suspend_ioctls.h | AI 可经 ioctl 控制该设备 | 19:SNAPSHOT_ATOMIC_RESTORE | SNAPSHOT_ATOMIC_RESTORE |
| SNAPSHOT_FREE | ioctl（dir=-） | type=SNAPSHOT_IOC_MAGIC nr=5 size=0 | include/uapi/linux/suspend_ioctls.h | AI 可经 ioctl 控制该设备 | 20:SNAPSHOT_FREE | SNAPSHOT_FREE |
| SNAPSHOT_FREE_SWAP_PAGES | ioctl（dir=-） | type=SNAPSHOT_IOC_MAGIC nr=9 size=0 | include/uapi/linux/suspend_ioctls.h | AI 可经 ioctl 控制该设备 | 21:SNAPSHOT_FREE_SWAP_PAGES | SNAPSHOT_FREE_SWAP_PAGES |
| SNAPSHOT_S2RAM | ioctl（dir=-） | type=SNAPSHOT_IOC_MAGIC nr=11 size=0 | include/uapi/linux/suspend_ioctls.h | AI 可经 ioctl 控制该设备 | 22:SNAPSHOT_S2RAM | SNAPSHOT_S2RAM |
| SNAPSHOT_SET_SWAP_AREA | ioctl（dir=W） | type=SNAPSHOT_IOC_MAGIC nr=13 size=\ 							struct resume_swap_area | include/uapi/linux/suspend_ioctls.h | AI 可经 ioctl 控制该设备 | 23:SNAPSHOT_SET_SWAP_AREA | SNAPSHOT_SET_SWAP_AREA |
| SNAPSHOT_GET_IMAGE_SIZE | ioctl（dir=R） | type=SNAPSHOT_IOC_MAGIC nr=14 size=__kernel_loff_t | include/uapi/linux/suspend_ioctls.h | AI 可经 ioctl 控制该设备 | 25:SNAPSHOT_GET_IMAGE_SIZE | SNAPSHOT_GET_IMAGE_SIZE |
| SNAPSHOT_PLATFORM_SUPPORT | ioctl（dir=-） | type=SNAPSHOT_IOC_MAGIC nr=15 size=0 | include/uapi/linux/suspend_ioctls.h | AI 可经 ioctl 控制该设备 | 26:SNAPSHOT_PLATFORM_SUPPORT | SNAPSHOT_PLATFORM_SUPPORT |
| SNAPSHOT_POWER_OFF | ioctl（dir=-） | type=SNAPSHOT_IOC_MAGIC nr=16 size=0 | include/uapi/linux/suspend_ioctls.h | AI 可经 ioctl 控制该设备 | 27:SNAPSHOT_POWER_OFF | SNAPSHOT_POWER_OFF |
| SNAPSHOT_CREATE_IMAGE | ioctl（dir=W） | type=SNAPSHOT_IOC_MAGIC nr=17 size=int | include/uapi/linux/suspend_ioctls.h | AI 可经 ioctl 控制该设备 | 28:SNAPSHOT_CREATE_IMAGE | SNAPSHOT_CREATE_IMAGE |
| SNAPSHOT_PREF_IMAGE_SIZE | ioctl（dir=-） | type=SNAPSHOT_IOC_MAGIC nr=18 size=0 | include/uapi/linux/suspend_ioctls.h | AI 可经 ioctl 控制该设备 | 29:SNAPSHOT_PREF_IMAGE_SIZE | SNAPSHOT_PREF_IMAGE_SIZE |
| SNAPSHOT_AVAIL_SWAP_SIZE | ioctl（dir=R） | type=SNAPSHOT_IOC_MAGIC nr=19 size=__kernel_loff_t | include/uapi/linux/suspend_ioctls.h | AI 可经 ioctl 控制该设备 | 30:SNAPSHOT_AVAIL_SWAP_SIZE | SNAPSHOT_AVAIL_SWAP_SIZE |
| SNAPSHOT_ALLOC_SWAP_PAGE | ioctl（dir=R） | type=SNAPSHOT_IOC_MAGIC nr=20 size=__kernel_loff_t | include/uapi/linux/suspend_ioctls.h | AI 可经 ioctl 控制该设备 | 31:SNAPSHOT_ALLOC_SWAP_PAGE | SNAPSHOT_ALLOC_SWAP_PAGE |
| SWITCHTEC_IOCTL_EVENT_FLAG_DIS_FATAL | ioctl（dir=R） | type='W' nr=0x40 size=struct switchtec_ioctl_flash_info | include/uapi/linux/switchtec_ioctl.h | AI 可经 ioctl 控制该设备 | 127:SWITCHTEC_IOCTL_EVENT_FLAG_DIS_FATAL | SWITCHTEC_IOCTL_EVENT_FLAG_DIS_FATAL |
| SWITCHTEC_IOCTL_EVENT_FLAG_UNUSED | ioctl（dir=R） | type='W' nr=0x40 size=struct switchtec_ioctl_flash_info | include/uapi/linux/switchtec_ioctl.h | AI 可经 ioctl 控制该设备 | 128:SWITCHTEC_IOCTL_EVENT_FLAG_UNUSED | SWITCHTEC_IOCTL_EVENT_FLAG_UNUSED |
| SWITCHTEC_IOCTL_PFF_VEP | ioctl（dir=R） | type='W' nr=0x40 size=struct switchtec_ioctl_flash_info | include/uapi/linux/switchtec_ioctl.h | AI 可经 ioctl 控制该设备 | 139:SWITCHTEC_IOCTL_PFF_VEP | SWITCHTEC_IOCTL_PFF_VEP |
| SWITCHTEC_IOCTL_FLASH_INFO | ioctl（dir=R） | type='W' nr=0x40 size=struct switchtec_ioctl_flash_info | include/uapi/linux/switchtec_ioctl.h | AI 可经 ioctl 控制该设备 | 146:SWITCHTEC_IOCTL_FLASH_INFO | SWITCHTEC_IOCTL_FLASH_INFO |
| SWITCHTEC_IOCTL_FLASH_PART_INFO | ioctl（dir=R） | type='W' nr=0x42 size=struct switchtec_ioctl_event_summary | include/uapi/linux/switchtec_ioctl.h | AI 可经 ioctl 控制该设备 | 148:SWITCHTEC_IOCTL_FLASH_PART_INFO | SWITCHTEC_IOCTL_FLASH_PART_INFO |
| SWITCHTEC_IOCTL_EVENT_SUMMARY | ioctl（dir=R） | type='W' nr=0x42 size=struct switchtec_ioctl_event_summary | include/uapi/linux/switchtec_ioctl.h | AI 可经 ioctl 控制该设备 | 150:SWITCHTEC_IOCTL_EVENT_SUMMARY | SWITCHTEC_IOCTL_EVENT_SUMMARY |
| SWITCHTEC_IOCTL_EVENT_SUMMARY_LEGACY | ioctl（dir=R） | type='W' nr=0x42 size=struct switchtec_ioctl_event_summary_legacy | include/uapi/linux/switchtec_ioctl.h | AI 可经 ioctl 控制该设备 | 152:SWITCHTEC_IOCTL_EVENT_SUMMARY_LEGACY | SWITCHTEC_IOCTL_EVENT_SUMMARY_LEGACY |
| MGSL_MAGIC_IOC | ioctl（dir=W） | type=MGSL_MAGIC_IOC nr=0 size=struct _MGSL_PARAMS | include/uapi/linux/synclink.h | AI 可经 ioctl 控制该设备 | 278:MGSL_MAGIC_IOC | MGSL_MAGIC_IOC |
| MGSL_IOCSPARAMS | ioctl（dir=W） | type=MGSL_MAGIC_IOC nr=0 size=struct _MGSL_PARAMS | include/uapi/linux/synclink.h | AI 可经 ioctl 控制该设备 | 279:MGSL_IOCSPARAMS | MGSL_IOCSPARAMS |
| MGSL_IOCGPARAMS | ioctl（dir=R） | type=MGSL_MAGIC_IOC nr=1 size=struct _MGSL_PARAMS | include/uapi/linux/synclink.h | AI 可经 ioctl 控制该设备 | 280:MGSL_IOCGPARAMS | MGSL_IOCGPARAMS |
| MGSL_IOCSTXIDLE | ioctl（dir=-） | type=MGSL_MAGIC_IOC nr=2 size=0 | include/uapi/linux/synclink.h | AI 可经 ioctl 控制该设备 | 281:MGSL_IOCSTXIDLE | MGSL_IOCSTXIDLE |
| MGSL_IOCGTXIDLE | ioctl（dir=-） | type=MGSL_MAGIC_IOC nr=3 size=0 | include/uapi/linux/synclink.h | AI 可经 ioctl 控制该设备 | 282:MGSL_IOCGTXIDLE | MGSL_IOCGTXIDLE |
| MGSL_IOCTXENABLE | ioctl（dir=-） | type=MGSL_MAGIC_IOC nr=4 size=0 | include/uapi/linux/synclink.h | AI 可经 ioctl 控制该设备 | 283:MGSL_IOCTXENABLE | MGSL_IOCTXENABLE |
| MGSL_IOCRXENABLE | ioctl（dir=-） | type=MGSL_MAGIC_IOC nr=5 size=0 | include/uapi/linux/synclink.h | AI 可经 ioctl 控制该设备 | 284:MGSL_IOCRXENABLE | MGSL_IOCRXENABLE |
| MGSL_IOCTXABORT | ioctl（dir=-） | type=MGSL_MAGIC_IOC nr=6 size=0 | include/uapi/linux/synclink.h | AI 可经 ioctl 控制该设备 | 285:MGSL_IOCTXABORT | MGSL_IOCTXABORT |
| MGSL_IOCGSTATS | ioctl（dir=-） | type=MGSL_MAGIC_IOC nr=7 size=0 | include/uapi/linux/synclink.h | AI 可经 ioctl 控制该设备 | 286:MGSL_IOCGSTATS | MGSL_IOCGSTATS |
| MGSL_IOCWAITEVENT | ioctl（dir=-） | type=MGSL_MAGIC_IOC nr=15 size=0 | include/uapi/linux/synclink.h | AI 可经 ioctl 控制该设备 | 287:MGSL_IOCWAITEVENT | MGSL_IOCWAITEVENT |
| MGSL_IOCCLRMODCOUNT | ioctl（dir=-） | type=MGSL_MAGIC_IOC nr=15 size=0 | include/uapi/linux/synclink.h | AI 可经 ioctl 控制该设备 | 288:MGSL_IOCCLRMODCOUNT | MGSL_IOCCLRMODCOUNT |
| MGSL_IOCLOOPTXDONE | ioctl（dir=-） | type=MGSL_MAGIC_IOC nr=9 size=0 | include/uapi/linux/synclink.h | AI 可经 ioctl 控制该设备 | 289:MGSL_IOCLOOPTXDONE | MGSL_IOCLOOPTXDONE |
| MGSL_IOCSIF | ioctl（dir=-） | type=MGSL_MAGIC_IOC nr=10 size=0 | include/uapi/linux/synclink.h | AI 可经 ioctl 控制该设备 | 290:MGSL_IOCSIF | MGSL_IOCSIF |
| MGSL_IOCGIF | ioctl（dir=-） | type=MGSL_MAGIC_IOC nr=11 size=0 | include/uapi/linux/synclink.h | AI 可经 ioctl 控制该设备 | 291:MGSL_IOCGIF | MGSL_IOCGIF |
| MGSL_IOCSGPIO | ioctl（dir=W） | type=MGSL_MAGIC_IOC nr=16 size=struct gpio_desc | include/uapi/linux/synclink.h | AI 可经 ioctl 控制该设备 | 292:MGSL_IOCSGPIO | MGSL_IOCSGPIO |
| MGSL_IOCGGPIO | ioctl（dir=R） | type=MGSL_MAGIC_IOC nr=17 size=struct gpio_desc | include/uapi/linux/synclink.h | AI 可经 ioctl 控制该设备 | 293:MGSL_IOCGGPIO | MGSL_IOCGGPIO |
| MGSL_IOCWAITGPIO | ioctl（dir=-） | type=MGSL_MAGIC_IOC nr=19 size=0 | include/uapi/linux/synclink.h | AI 可经 ioctl 控制该设备 | 294:MGSL_IOCWAITGPIO | MGSL_IOCWAITGPIO |
| MGSL_IOCSXSYNC | ioctl（dir=-） | type=MGSL_MAGIC_IOC nr=19 size=0 | include/uapi/linux/synclink.h | AI 可经 ioctl 控制该设备 | 295:MGSL_IOCSXSYNC | MGSL_IOCSXSYNC |
| MGSL_IOCGXSYNC | ioctl（dir=-） | type=MGSL_MAGIC_IOC nr=20 size=0 | include/uapi/linux/synclink.h | AI 可经 ioctl 控制该设备 | 296:MGSL_IOCGXSYNC | MGSL_IOCGXSYNC |
| MGSL_IOCSXCTRL | ioctl（dir=-） | type=MGSL_MAGIC_IOC nr=21 size=0 | include/uapi/linux/synclink.h | AI 可经 ioctl 控制该设备 | 297:MGSL_IOCSXCTRL | MGSL_IOCSXCTRL |
| MGSL_IOCGXCTRL | ioctl（dir=-） | type=MGSL_MAGIC_IOC nr=22 size=0 | include/uapi/linux/synclink.h | AI 可经 ioctl 控制该设备 | 298:MGSL_IOCGXCTRL | MGSL_IOCGXCTRL |
| SYNC_IOC_MERGE | ioctl（dir=W） | type=SYNC_IOC_MAGIC nr=5 size=struct sync_set_deadline | include/uapi/linux/sync_file.h | AI 可经 ioctl 控制该设备 | 109:SYNC_IOC_MERGE | SYNC_IOC_MERGE |
| SYNC_IOC_FILE_INFO | ioctl（dir=W） | type=SYNC_IOC_MAGIC nr=5 size=struct sync_set_deadline | include/uapi/linux/sync_file.h | AI 可经 ioctl 控制该设备 | 110:SYNC_IOC_FILE_INFO | SYNC_IOC_FILE_INFO |
| SYNC_IOC_SET_DEADLINE | ioctl（dir=W） | type=SYNC_IOC_MAGIC nr=5 size=struct sync_set_deadline | include/uapi/linux/sync_file.h | AI 可经 ioctl 控制该设备 | 111:SYNC_IOC_SET_DEADLINE | SYNC_IOC_SET_DEADLINE |
| TEE_IOC_VERSION | ioctl（dir=R） | type=TEE_IOC_MAGIC nr=TEE_IOC_BASE + 0 size=\ 				     struct tee_ioctl_version_data | include/uapi/linux/tee.h | AI 可经 ioctl 控制该设备 | 91:TEE_IOC_VERSION | TEE_IOC_VERSION |
| TEE_IOC_OPEN_SESSION | ioctl（dir=R） | type=TEE_IOC_MAGIC nr=TEE_IOC_BASE + 2 size=\ 				     struct tee_ioctl_buf_data | include/uapi/linux/tee.h | AI 可经 ioctl 控制该设备 | 276:TEE_IOC_OPEN_SESSION | TEE_IOC_OPEN_SESSION |
| TEE_IOC_INVOKE | ioctl（dir=R） | type=TEE_IOC_MAGIC nr=TEE_IOC_BASE + 3 size=\ 				     struct tee_ioctl_buf_data | include/uapi/linux/tee.h | AI 可经 ioctl 控制该设备 | 306:TEE_IOC_INVOKE | TEE_IOC_INVOKE |
| TEE_IOC_CANCEL | ioctl（dir=R） | type=TEE_IOC_MAGIC nr=TEE_IOC_BASE + 4 size=\ 				     struct tee_ioctl_cancel_arg | include/uapi/linux/tee.h | AI 可经 ioctl 控制该设备 | 322:TEE_IOC_CANCEL | TEE_IOC_CANCEL |
| TEE_IOC_CLOSE_SESSION | ioctl（dir=R） | type=TEE_IOC_MAGIC nr=TEE_IOC_BASE + 5 size=\ 				     struct tee_ioctl_close_session_arg | include/uapi/linux/tee.h | AI 可经 ioctl 控制该设备 | 336:TEE_IOC_CLOSE_SESSION | TEE_IOC_CLOSE_SESSION |
| TEE_IOC_SUPPL_RECV | ioctl（dir=R） | type=TEE_IOC_MAGIC nr=TEE_IOC_BASE + 6 size=\ 				     struct tee_ioctl_buf_data | include/uapi/linux/tee.h | AI 可经 ioctl 控制该设备 | 362:TEE_IOC_SUPPL_RECV | TEE_IOC_SUPPL_RECV |
| TEE_IOC_SUPPL_SEND | ioctl（dir=R） | type=TEE_IOC_MAGIC nr=TEE_IOC_BASE + 7 size=\ 				     struct tee_ioctl_buf_data | include/uapi/linux/tee.h | AI 可经 ioctl 控制该设备 | 384:TEE_IOC_SUPPL_SEND | TEE_IOC_SUPPL_SEND |
| TEE_IOC_OBJECT_INVOKE | ioctl（dir=R） | type=TEE_IOC_MAGIC nr=TEE_IOC_BASE + 10 size=\ 				     struct tee_ioctl_buf_data | include/uapi/linux/tee.h | AI 可经 ioctl 控制该设备 | 478:TEE_IOC_OBJECT_INVOKE | TEE_IOC_OBJECT_INVOKE |
| TFD_TIMER_ABSTIME | ioctl（dir=W） | type='T' nr=0 size=__u64 | include/uapi/linux/timerfd.h | AI 可经 ioctl 控制该设备 | 30:TFD_TIMER_ABSTIME | TFD_TIMER_ABSTIME |
| TFD_TIMER_CANCEL_ON_SET | ioctl（dir=W） | type='T' nr=0 size=__u64 | include/uapi/linux/timerfd.h | AI 可经 ioctl 控制该设备 | 31:TFD_TIMER_CANCEL_ON_SET | TFD_TIMER_CANCEL_ON_SET |
| TFD_CLOEXEC | ioctl（dir=W） | type='T' nr=0 size=__u64 | include/uapi/linux/timerfd.h | AI 可经 ioctl 控制该设备 | 32:TFD_CLOEXEC | TFD_CLOEXEC |
| TFD_NONBLOCK | ioctl（dir=W） | type='T' nr=0 size=__u64 | include/uapi/linux/timerfd.h | AI 可经 ioctl 控制该设备 | 33:TFD_NONBLOCK | TFD_NONBLOCK |
| TFD_IOC_SET_TICKS | ioctl（dir=W） | type='T' nr=0 size=__u64 | include/uapi/linux/timerfd.h | AI 可经 ioctl 控制该设备 | 35:TFD_IOC_SET_TICKS | TFD_IOC_SET_TICKS |
| PMIC_BASE | ioctl（dir=-） | type=PMIC_BASE nr=0 size=0 | include/uapi/linux/tps6594_pfsm.h | AI 可经 ioctl 控制该设备 | 28:PMIC_BASE | PMIC_BASE |
| PMIC_GOTO_STANDBY | ioctl（dir=-） | type=PMIC_BASE nr=0 size=0 | include/uapi/linux/tps6594_pfsm.h | AI 可经 ioctl 控制该设备 | 30:PMIC_GOTO_STANDBY | PMIC_GOTO_STANDBY |
| PMIC_GOTO_LP_STANDBY | ioctl（dir=-） | type=PMIC_BASE nr=1 size=0 | include/uapi/linux/tps6594_pfsm.h | AI 可经 ioctl 控制该设备 | 31:PMIC_GOTO_LP_STANDBY | PMIC_GOTO_LP_STANDBY |
| PMIC_UPDATE_PGM | ioctl（dir=-） | type=PMIC_BASE nr=2 size=0 | include/uapi/linux/tps6594_pfsm.h | AI 可经 ioctl 控制该设备 | 32:PMIC_UPDATE_PGM | PMIC_UPDATE_PGM |
| PMIC_SET_ACTIVE_STATE | ioctl（dir=-） | type=PMIC_BASE nr=3 size=0 | include/uapi/linux/tps6594_pfsm.h | AI 可经 ioctl 控制该设备 | 33:PMIC_SET_ACTIVE_STATE | PMIC_SET_ACTIVE_STATE |
| PMIC_SET_MCU_ONLY_STATE | ioctl（dir=W） | type=PMIC_BASE nr=4 size=struct pmic_state_opt | include/uapi/linux/tps6594_pfsm.h | AI 可经 ioctl 控制该设备 | 34:PMIC_SET_MCU_ONLY_STATE | PMIC_SET_MCU_ONLY_STATE |
| PMIC_SET_RETENTION_STATE | ioctl（dir=W） | type=PMIC_BASE nr=5 size=struct pmic_state_opt | include/uapi/linux/tps6594_pfsm.h | AI 可经 ioctl 控制该设备 | 35:PMIC_SET_RETENTION_STATE | PMIC_SET_RETENTION_STATE |
| TRACE_MMAP_IOCTL_GET_READER | ioctl（dir=-） | type='R' nr=0x20 size=0 | include/uapi/linux/trace_mmap.h | AI 可经 ioctl 控制该设备 | 46:TRACE_MMAP_IOCTL_GET_READER | TRACE_MMAP_IOCTL_GET_READER |
| UBLK_CMD_START_DEV | ioctl（dir=R） | type='u' nr=UBLK_CMD_GET_QUEUE_AFFINITY size=struct ublksrv_ctrl_cmd | include/uapi/linux/ublk_cmd.h | AI 可经 ioctl 控制该设备 | 19:UBLK_CMD_START_DEV | UBLK_CMD_START_DEV |
| UBLK_CMD_STOP_DEV | ioctl（dir=R） | type='u' nr=UBLK_CMD_GET_QUEUE_AFFINITY size=struct ublksrv_ctrl_cmd | include/uapi/linux/ublk_cmd.h | AI 可经 ioctl 控制该设备 | 20:UBLK_CMD_STOP_DEV | UBLK_CMD_STOP_DEV |
| UBLK_CMD_SET_PARAMS | ioctl（dir=R） | type='u' nr=UBLK_CMD_GET_QUEUE_AFFINITY size=struct ublksrv_ctrl_cmd | include/uapi/linux/ublk_cmd.h | AI 可经 ioctl 控制该设备 | 21:UBLK_CMD_SET_PARAMS | UBLK_CMD_SET_PARAMS |
| UBLK_CMD_GET_PARAMS | ioctl（dir=R） | type='u' nr=UBLK_CMD_GET_QUEUE_AFFINITY size=struct ublksrv_ctrl_cmd | include/uapi/linux/ublk_cmd.h | AI 可经 ioctl 控制该设备 | 22:UBLK_CMD_GET_PARAMS | UBLK_CMD_GET_PARAMS |
| UBLK_CMD_START_USER_RECOVERY | ioctl（dir=R） | type='u' nr=UBLK_CMD_GET_QUEUE_AFFINITY size=struct ublksrv_ctrl_cmd | include/uapi/linux/ublk_cmd.h | AI 可经 ioctl 控制该设备 | 23:UBLK_CMD_START_USER_RECOVERY | UBLK_CMD_START_USER_RECOVERY |
| UBLK_CMD_END_USER_RECOVERY | ioctl（dir=R） | type='u' nr=UBLK_CMD_GET_QUEUE_AFFINITY size=struct ublksrv_ctrl_cmd | include/uapi/linux/ublk_cmd.h | AI 可经 ioctl 控制该设备 | 24:UBLK_CMD_END_USER_RECOVERY | UBLK_CMD_END_USER_RECOVERY |
| UBLK_CMD_GET_DEV_INFO2 | ioctl（dir=R） | type='u' nr=UBLK_CMD_GET_QUEUE_AFFINITY size=struct ublksrv_ctrl_cmd | include/uapi/linux/ublk_cmd.h | AI 可经 ioctl 控制该设备 | 25:UBLK_CMD_GET_DEV_INFO2 | UBLK_CMD_GET_DEV_INFO2 |
| UBLK_U_CMD_GET_QUEUE_AFFINITY | ioctl（dir=R） | type='u' nr=UBLK_CMD_GET_QUEUE_AFFINITY size=struct ublksrv_ctrl_cmd | include/uapi/linux/ublk_cmd.h | AI 可经 ioctl 控制该设备 | 28:UBLK_U_CMD_GET_QUEUE_AFFINITY | UBLK_U_CMD_GET_QUEUE_AFFINITY |
| UBLK_U_CMD_GET_DEV_INFO | ioctl（dir=R） | type='u' nr=UBLK_CMD_GET_DEV_INFO size=struct ublksrv_ctrl_cmd | include/uapi/linux/ublk_cmd.h | AI 可经 ioctl 控制该设备 | 30:UBLK_U_CMD_GET_DEV_INFO | UBLK_U_CMD_GET_DEV_INFO |
| UBLK_U_CMD_START_DEV | ioctl（dir=R） | type='u' nr=UBLK_CMD_GET_PARAMS size=struct ublksrv_ctrl_cmd | include/uapi/linux/ublk_cmd.h | AI 可经 ioctl 控制该设备 | 36:UBLK_U_CMD_START_DEV | UBLK_U_CMD_START_DEV |
| UBLK_U_CMD_STOP_DEV | ioctl（dir=R） | type='u' nr=UBLK_CMD_GET_PARAMS size=struct ublksrv_ctrl_cmd | include/uapi/linux/ublk_cmd.h | AI 可经 ioctl 控制该设备 | 38:UBLK_U_CMD_STOP_DEV | UBLK_U_CMD_STOP_DEV |
| UBLK_U_CMD_SET_PARAMS | ioctl（dir=R） | type='u' nr=UBLK_CMD_GET_PARAMS size=struct ublksrv_ctrl_cmd | include/uapi/linux/ublk_cmd.h | AI 可经 ioctl 控制该设备 | 40:UBLK_U_CMD_SET_PARAMS | UBLK_U_CMD_SET_PARAMS |
| UBLK_U_CMD_GET_PARAMS | ioctl（dir=R） | type='u' nr=UBLK_CMD_GET_PARAMS size=struct ublksrv_ctrl_cmd | include/uapi/linux/ublk_cmd.h | AI 可经 ioctl 控制该设备 | 42:UBLK_U_CMD_GET_PARAMS | UBLK_U_CMD_GET_PARAMS |
| UBLK_U_CMD_START_USER_RECOVERY | ioctl（dir=R） | type='u' nr=UBLK_CMD_GET_DEV_INFO2 size=struct ublksrv_ctrl_cmd | include/uapi/linux/ublk_cmd.h | AI 可经 ioctl 控制该设备 | 44:UBLK_U_CMD_START_USER_RECOVERY | UBLK_U_CMD_START_USER_RECOVERY |
| UBLK_U_CMD_END_USER_RECOVERY | ioctl（dir=R） | type='u' nr=UBLK_CMD_GET_DEV_INFO2 size=struct ublksrv_ctrl_cmd | include/uapi/linux/ublk_cmd.h | AI 可经 ioctl 控制该设备 | 46:UBLK_U_CMD_END_USER_RECOVERY | UBLK_U_CMD_END_USER_RECOVERY |
| UBLK_U_CMD_GET_DEV_INFO2 | ioctl（dir=R） | type='u' nr=UBLK_CMD_GET_DEV_INFO2 size=struct ublksrv_ctrl_cmd | include/uapi/linux/ublk_cmd.h | AI 可经 ioctl 控制该设备 | 48:UBLK_U_CMD_GET_DEV_INFO2 | UBLK_U_CMD_GET_DEV_INFO2 |
| UBLK_U_CMD_GET_FEATURES | ioctl（dir=R） | type='u' nr=0x13 size=struct ublksrv_ctrl_cmd | include/uapi/linux/ublk_cmd.h | AI 可经 ioctl 控制该设备 | 50:UBLK_U_CMD_GET_FEATURES | UBLK_U_CMD_GET_FEATURES |
| UBLK_U_CMD_DEL_DEV_ASYNC | ioctl（dir=R） | type='u' nr=0x14 size=struct ublksrv_ctrl_cmd | include/uapi/linux/ublk_cmd.h | AI 可经 ioctl 控制该设备 | 52:UBLK_U_CMD_DEL_DEV_ASYNC | UBLK_U_CMD_DEL_DEV_ASYNC |
| _UDF_FS_I_H | ioctl（dir=R） | type='l' nr=0x40 size=int | include/uapi/linux/udf_fs_i.h | AI 可经 ioctl 控制该设备 | 14:_UDF_FS_I_H | _UDF_FS_I_H |
| UDF_GETEASIZE | ioctl（dir=R） | type='l' nr=0x40 size=int | include/uapi/linux/udf_fs_i.h | AI 可经 ioctl 控制该设备 | 17:UDF_GETEASIZE | UDF_GETEASIZE |
| UDF_GETEABLOCK | ioctl（dir=R） | type='l' nr=0x41 size=void * | include/uapi/linux/udf_fs_i.h | AI 可经 ioctl 控制该设备 | 18:UDF_GETEABLOCK | UDF_GETEABLOCK |
| UDF_GETVOLIDENT | ioctl（dir=R） | type='l' nr=0x42 size=void * | include/uapi/linux/udf_fs_i.h | AI 可经 ioctl 控制该设备 | 19:UDF_GETVOLIDENT | UDF_GETVOLIDENT |
| UDMABUF_FLAGS_CLOEXEC | ioctl（dir=W） | type='u' nr=0x42 size=struct udmabuf_create | include/uapi/linux/udmabuf.h | AI 可经 ioctl 控制该设备 | 8:UDMABUF_FLAGS_CLOEXEC | UDMABUF_FLAGS_CLOEXEC |
| UDMABUF_CREATE | ioctl（dir=W） | type='u' nr=0x42 size=struct udmabuf_create | include/uapi/linux/udmabuf.h | AI 可经 ioctl 控制该设备 | 30:UDMABUF_CREATE | UDMABUF_CREATE |
| UDMABUF_CREATE_LIST | ioctl（dir=W） | type='u' nr=0x43 size=struct udmabuf_create_list | include/uapi/linux/udmabuf.h | AI 可经 ioctl 控制该设备 | 31:UDMABUF_CREATE_LIST | UDMABUF_CREATE_LIST |
| UINPUT_VERSION | ioctl（dir=-） | type=UINPUT_IOCTL_BASE nr=1 size=0 | include/uapi/linux/uinput.h | AI 可经 ioctl 控制该设备 | 46:UINPUT_VERSION | UINPUT_VERSION |
| UINPUT_MAX_NAME_SIZE | ioctl（dir=-） | type=UINPUT_IOCTL_BASE nr=1 size=0 | include/uapi/linux/uinput.h | AI 可经 ioctl 控制该设备 | 47:UINPUT_MAX_NAME_SIZE | UINPUT_MAX_NAME_SIZE |
| UINPUT_IOCTL_BASE | ioctl（dir=-） | type=UINPUT_IOCTL_BASE nr=1 size=0 | include/uapi/linux/uinput.h | AI 可经 ioctl 控制该设备 | 63:UINPUT_IOCTL_BASE | UINPUT_IOCTL_BASE |
| UI_DEV_CREATE | ioctl（dir=-） | type=UINPUT_IOCTL_BASE nr=1 size=0 | include/uapi/linux/uinput.h | AI 可经 ioctl 控制该设备 | 64:UI_DEV_CREATE | UI_DEV_CREATE |
| UI_DEV_DESTROY | ioctl（dir=-） | type=UINPUT_IOCTL_BASE nr=2 size=0 | include/uapi/linux/uinput.h | AI 可经 ioctl 控制该设备 | 65:UI_DEV_DESTROY | UI_DEV_DESTROY |
| UI_DEV_SETUP | ioctl（dir=W） | type=UINPUT_IOCTL_BASE nr=3 size=struct uinput_setup | include/uapi/linux/uinput.h | AI 可经 ioctl 控制该设备 | 100:UI_DEV_SETUP | UI_DEV_SETUP |
| UI_ABS_SETUP | ioctl（dir=W） | type=UINPUT_IOCTL_BASE nr=4 size=struct uinput_abs_setup | include/uapi/linux/uinput.h | AI 可经 ioctl 控制该设备 | 135:UI_ABS_SETUP | UI_ABS_SETUP |
| UI_SET_EVBIT | ioctl（dir=W） | type=UINPUT_IOCTL_BASE nr=100 size=int | include/uapi/linux/uinput.h | AI 可经 ioctl 控制该设备 | 137:UI_SET_EVBIT | UI_SET_EVBIT |
| UI_SET_KEYBIT | ioctl（dir=W） | type=UINPUT_IOCTL_BASE nr=101 size=int | include/uapi/linux/uinput.h | AI 可经 ioctl 控制该设备 | 138:UI_SET_KEYBIT | UI_SET_KEYBIT |
| UI_SET_RELBIT | ioctl（dir=W） | type=UINPUT_IOCTL_BASE nr=102 size=int | include/uapi/linux/uinput.h | AI 可经 ioctl 控制该设备 | 139:UI_SET_RELBIT | UI_SET_RELBIT |
| UI_SET_ABSBIT | ioctl（dir=W） | type=UINPUT_IOCTL_BASE nr=103 size=int | include/uapi/linux/uinput.h | AI 可经 ioctl 控制该设备 | 140:UI_SET_ABSBIT | UI_SET_ABSBIT |
| UI_SET_MSCBIT | ioctl（dir=W） | type=UINPUT_IOCTL_BASE nr=104 size=int | include/uapi/linux/uinput.h | AI 可经 ioctl 控制该设备 | 141:UI_SET_MSCBIT | UI_SET_MSCBIT |
| UI_SET_LEDBIT | ioctl（dir=W） | type=UINPUT_IOCTL_BASE nr=105 size=int | include/uapi/linux/uinput.h | AI 可经 ioctl 控制该设备 | 142:UI_SET_LEDBIT | UI_SET_LEDBIT |
| UI_SET_SNDBIT | ioctl（dir=W） | type=UINPUT_IOCTL_BASE nr=106 size=int | include/uapi/linux/uinput.h | AI 可经 ioctl 控制该设备 | 143:UI_SET_SNDBIT | UI_SET_SNDBIT |
| UI_SET_FFBIT | ioctl（dir=W） | type=UINPUT_IOCTL_BASE nr=107 size=int | include/uapi/linux/uinput.h | AI 可经 ioctl 控制该设备 | 144:UI_SET_FFBIT | UI_SET_FFBIT |
| UI_SET_PHYS | ioctl（dir=W） | type=UINPUT_IOCTL_BASE nr=108 size=char* | include/uapi/linux/uinput.h | AI 可经 ioctl 控制该设备 | 145:UI_SET_PHYS | UI_SET_PHYS |
| UI_SET_SWBIT | ioctl（dir=W） | type=UINPUT_IOCTL_BASE nr=109 size=int | include/uapi/linux/uinput.h | AI 可经 ioctl 控制该设备 | 146:UI_SET_SWBIT | UI_SET_SWBIT |
| UI_SET_PROPBIT | ioctl（dir=W） | type=UINPUT_IOCTL_BASE nr=110 size=int | include/uapi/linux/uinput.h | AI 可经 ioctl 控制该设备 | 147:UI_SET_PROPBIT | UI_SET_PROPBIT |
| UI_BEGIN_FF_UPLOAD | ioctl（dir=W） | type=UINPUT_IOCTL_BASE nr=201 size=struct uinput_ff_upload | include/uapi/linux/uinput.h | AI 可经 ioctl 控制该设备 | 149:UI_BEGIN_FF_UPLOAD | UI_BEGIN_FF_UPLOAD |
| UI_END_FF_UPLOAD | ioctl（dir=W） | type=UINPUT_IOCTL_BASE nr=201 size=struct uinput_ff_upload | include/uapi/linux/uinput.h | AI 可经 ioctl 控制该设备 | 150:UI_END_FF_UPLOAD | UI_END_FF_UPLOAD |
| UI_BEGIN_FF_ERASE | ioctl（dir=W） | type=UINPUT_IOCTL_BASE nr=203 size=struct uinput_ff_erase | include/uapi/linux/uinput.h | AI 可经 ioctl 控制该设备 | 151:UI_BEGIN_FF_ERASE | UI_BEGIN_FF_ERASE |
| UI_END_FF_ERASE | ioctl（dir=W） | type=UINPUT_IOCTL_BASE nr=203 size=struct uinput_ff_erase | include/uapi/linux/uinput.h | AI 可经 ioctl 控制该设备 | 152:UI_END_FF_ERASE | UI_END_FF_ERASE |
| UI_GET_VERSION | ioctl（dir=R） | type=UINPUT_IOCTL_BASE nr=45 size=unsigned int | include/uapi/linux/uinput.h | AI 可经 ioctl 控制该设备 | 170:UI_GET_VERSION | UI_GET_VERSION |
| USBDEVFS_CONTROL | ioctl（dir=R） | type='U' nr=3 size=unsigned int | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 187:USBDEVFS_CONTROL | USBDEVFS_CONTROL |
| USBDEVFS_CONTROL32 | ioctl（dir=R） | type='U' nr=3 size=unsigned int | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 188:USBDEVFS_CONTROL32 | USBDEVFS_CONTROL32 |
| USBDEVFS_BULK | ioctl（dir=R） | type='U' nr=3 size=unsigned int | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 189:USBDEVFS_BULK | USBDEVFS_BULK |
| USBDEVFS_BULK32 | ioctl（dir=R） | type='U' nr=3 size=unsigned int | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 190:USBDEVFS_BULK32 | USBDEVFS_BULK32 |
| USBDEVFS_RESETEP | ioctl（dir=R） | type='U' nr=3 size=unsigned int | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 191:USBDEVFS_RESETEP | USBDEVFS_RESETEP |
| USBDEVFS_SETINTERFACE | ioctl（dir=R） | type='U' nr=4 size=struct usbdevfs_setinterface | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 192:USBDEVFS_SETINTERFACE | USBDEVFS_SETINTERFACE |
| USBDEVFS_SETCONFIGURATION | ioctl（dir=R） | type='U' nr=5 size=unsigned int | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 193:USBDEVFS_SETCONFIGURATION | USBDEVFS_SETCONFIGURATION |
| USBDEVFS_GETDRIVER | ioctl（dir=W） | type='U' nr=8 size=struct usbdevfs_getdriver | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 194:USBDEVFS_GETDRIVER | USBDEVFS_GETDRIVER |
| USBDEVFS_SUBMITURB | ioctl（dir=R） | type='U' nr=10 size=struct usbdevfs_urb | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 195:USBDEVFS_SUBMITURB | USBDEVFS_SUBMITURB |
| USBDEVFS_SUBMITURB32 | ioctl（dir=R） | type='U' nr=10 size=struct usbdevfs_urb32 | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 196:USBDEVFS_SUBMITURB32 | USBDEVFS_SUBMITURB32 |
| USBDEVFS_DISCARDURB | ioctl（dir=-） | type='U' nr=11 size=0 | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 197:USBDEVFS_DISCARDURB | USBDEVFS_DISCARDURB |
| USBDEVFS_REAPURB | ioctl（dir=W） | type='U' nr=12 size=void * | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 198:USBDEVFS_REAPURB | USBDEVFS_REAPURB |
| USBDEVFS_REAPURB32 | ioctl（dir=W） | type='U' nr=12 size=__u32 | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 199:USBDEVFS_REAPURB32 | USBDEVFS_REAPURB32 |
| USBDEVFS_REAPURBNDELAY | ioctl（dir=W） | type='U' nr=13 size=void * | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 200:USBDEVFS_REAPURBNDELAY | USBDEVFS_REAPURBNDELAY |
| USBDEVFS_REAPURBNDELAY32 | ioctl（dir=W） | type='U' nr=13 size=__u32 | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 201:USBDEVFS_REAPURBNDELAY32 | USBDEVFS_REAPURBNDELAY32 |
| USBDEVFS_DISCSIGNAL | ioctl（dir=R） | type='U' nr=14 size=struct usbdevfs_disconnectsignal | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 202:USBDEVFS_DISCSIGNAL | USBDEVFS_DISCSIGNAL |
| USBDEVFS_DISCSIGNAL32 | ioctl（dir=R） | type='U' nr=14 size=struct usbdevfs_disconnectsignal32 | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 203:USBDEVFS_DISCSIGNAL32 | USBDEVFS_DISCSIGNAL32 |
| USBDEVFS_CLAIMINTERFACE | ioctl（dir=R） | type='U' nr=15 size=unsigned int | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 204:USBDEVFS_CLAIMINTERFACE | USBDEVFS_CLAIMINTERFACE |
| USBDEVFS_RELEASEINTERFACE | ioctl（dir=R） | type='U' nr=16 size=unsigned int | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 205:USBDEVFS_RELEASEINTERFACE | USBDEVFS_RELEASEINTERFACE |
| USBDEVFS_CONNECTINFO | ioctl（dir=W） | type='U' nr=17 size=struct usbdevfs_connectinfo | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 206:USBDEVFS_CONNECTINFO | USBDEVFS_CONNECTINFO |
| USBDEVFS_IOCTL | ioctl（dir=R） | type='U' nr=19 size=struct usbdevfs_hub_portinfo | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 207:USBDEVFS_IOCTL | USBDEVFS_IOCTL |
| USBDEVFS_IOCTL32 | ioctl（dir=R） | type='U' nr=19 size=struct usbdevfs_hub_portinfo | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 208:USBDEVFS_IOCTL32 | USBDEVFS_IOCTL32 |
| USBDEVFS_HUB_PORTINFO | ioctl（dir=R） | type='U' nr=19 size=struct usbdevfs_hub_portinfo | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 209:USBDEVFS_HUB_PORTINFO | USBDEVFS_HUB_PORTINFO |
| USBDEVFS_RESET | ioctl（dir=-） | type='U' nr=20 size=0 | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 210:USBDEVFS_RESET | USBDEVFS_RESET |
| USBDEVFS_CLEAR_HALT | ioctl（dir=R） | type='U' nr=21 size=unsigned int | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 211:USBDEVFS_CLEAR_HALT | USBDEVFS_CLEAR_HALT |
| USBDEVFS_DISCONNECT | ioctl（dir=-） | type='U' nr=22 size=0 | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 212:USBDEVFS_DISCONNECT | USBDEVFS_DISCONNECT |
| USBDEVFS_CONNECT | ioctl（dir=-） | type='U' nr=23 size=0 | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 213:USBDEVFS_CONNECT | USBDEVFS_CONNECT |
| USBDEVFS_CLAIM_PORT | ioctl（dir=R） | type='U' nr=24 size=unsigned int | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 214:USBDEVFS_CLAIM_PORT | USBDEVFS_CLAIM_PORT |
| USBDEVFS_RELEASE_PORT | ioctl（dir=R） | type='U' nr=25 size=unsigned int | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 215:USBDEVFS_RELEASE_PORT | USBDEVFS_RELEASE_PORT |
| USBDEVFS_GET_CAPABILITIES | ioctl（dir=R） | type='U' nr=26 size=__u32 | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 216:USBDEVFS_GET_CAPABILITIES | USBDEVFS_GET_CAPABILITIES |
| USBDEVFS_DISCONNECT_CLAIM | ioctl（dir=R） | type='U' nr=27 size=struct usbdevfs_disconnect_claim | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 217:USBDEVFS_DISCONNECT_CLAIM | USBDEVFS_DISCONNECT_CLAIM |
| USBDEVFS_ALLOC_STREAMS | ioctl（dir=R） | type='U' nr=28 size=struct usbdevfs_streams | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 218:USBDEVFS_ALLOC_STREAMS | USBDEVFS_ALLOC_STREAMS |
| USBDEVFS_FREE_STREAMS | ioctl（dir=R） | type='U' nr=29 size=struct usbdevfs_streams | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 219:USBDEVFS_FREE_STREAMS | USBDEVFS_FREE_STREAMS |
| USBDEVFS_DROP_PRIVILEGES | ioctl（dir=W） | type='U' nr=30 size=__u32 | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 220:USBDEVFS_DROP_PRIVILEGES | USBDEVFS_DROP_PRIVILEGES |
| USBDEVFS_GET_SPEED | ioctl（dir=-） | type='U' nr=31 size=0 | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 221:USBDEVFS_GET_SPEED | USBDEVFS_GET_SPEED |
| USBDEVFS_FORBID_SUSPEND | ioctl（dir=-） | type='U' nr=33 size=0 | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 227:USBDEVFS_FORBID_SUSPEND | USBDEVFS_FORBID_SUSPEND |
| USBDEVFS_ALLOW_SUSPEND | ioctl（dir=-） | type='U' nr=34 size=0 | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 228:USBDEVFS_ALLOW_SUSPEND | USBDEVFS_ALLOW_SUSPEND |
| USBDEVFS_WAIT_FOR_RESUME | ioctl（dir=-） | type='U' nr=35 size=0 | include/uapi/linux/usbdevice_fs.h | AI 可经 ioctl 控制该设备 | 229:USBDEVFS_WAIT_FOR_RESUME | USBDEVFS_WAIT_FOR_RESUME |
| _LINUX_USERFAULTFD_H | ioctl（dir=-） | type=USERFAULTFD_IOC nr=0x00 size=0 | include/uapi/linux/userfaultfd.h | AI 可经 ioctl 控制该设备 | 11:_LINUX_USERFAULTFD_H | _LINUX_USERFAULTFD_H |
| USERFAULTFD_IOC | ioctl（dir=-） | type=USERFAULTFD_IOC nr=0x00 size=0 | include/uapi/linux/userfaultfd.h | AI 可经 ioctl 控制该设备 | 16:USERFAULTFD_IOC | USERFAULTFD_IOC |
| USERFAULTFD_IOC_NEW | ioctl（dir=-） | type=USERFAULTFD_IOC nr=0x00 size=0 | include/uapi/linux/userfaultfd.h | AI 可经 ioctl 控制该设备 | 17:USERFAULTFD_IOC_NEW | USERFAULTFD_IOC_NEW |
| _UFFDIO_CONTINUE | ioctl（dir=R） | type=UFFDIO nr=_UFFDIO_UNREGISTER size=\ 				     struct uffdio_range | include/uapi/linux/userfaultfd.h | AI 可经 ioctl 控制该设备 | 80:_UFFDIO_CONTINUE | _UFFDIO_CONTINUE |
| _UFFDIO_POISON | ioctl（dir=R） | type=UFFDIO nr=_UFFDIO_UNREGISTER size=\ 				     struct uffdio_range | include/uapi/linux/userfaultfd.h | AI 可经 ioctl 控制该设备 | 81:_UFFDIO_POISON | _UFFDIO_POISON |
| _UFFDIO_API | ioctl（dir=R） | type=UFFDIO nr=_UFFDIO_UNREGISTER size=\ 				     struct uffdio_range | include/uapi/linux/userfaultfd.h | AI 可经 ioctl 控制该设备 | 82:_UFFDIO_API | _UFFDIO_API |
| UFFDIO | ioctl（dir=R） | type=UFFDIO nr=_UFFDIO_UNREGISTER size=\ 				     struct uffdio_range | include/uapi/linux/userfaultfd.h | AI 可经 ioctl 控制该设备 | 85:UFFDIO | UFFDIO |
| UFFDIO_API | ioctl（dir=R） | type=UFFDIO nr=_UFFDIO_UNREGISTER size=\ 				     struct uffdio_range | include/uapi/linux/userfaultfd.h | AI 可经 ioctl 控制该设备 | 86:UFFDIO_API | UFFDIO_API |
| UFFDIO_REGISTER | ioctl（dir=R） | type=UFFDIO nr=_UFFDIO_UNREGISTER size=\ 				     struct uffdio_range | include/uapi/linux/userfaultfd.h | AI 可经 ioctl 控制该设备 | 88:UFFDIO_REGISTER | UFFDIO_REGISTER |
| UFFDIO_UNREGISTER | ioctl（dir=R） | type=UFFDIO nr=_UFFDIO_UNREGISTER size=\ 				     struct uffdio_range | include/uapi/linux/userfaultfd.h | AI 可经 ioctl 控制该设备 | 90:UFFDIO_UNREGISTER | UFFDIO_UNREGISTER |
| UFFDIO_WAKE | ioctl（dir=R） | type=UFFDIO nr=_UFFDIO_WAKE size=\ 				     struct uffdio_range | include/uapi/linux/userfaultfd.h | AI 可经 ioctl 控制该设备 | 92:UFFDIO_WAKE | UFFDIO_WAKE |
| DIAG_IOC_MAGIC | ioctl（dir=W） | type=DIAG_IOC_MAGIC nr=1 size=char * | include/uapi/linux/user_events.h | AI 可经 ioctl 控制该设备 | 83:DIAG_IOC_MAGIC | DIAG_IOC_MAGIC |
| DIAG_IOCSREG | ioctl（dir=W） | type=DIAG_IOC_MAGIC nr=1 size=char * | include/uapi/linux/user_events.h | AI 可经 ioctl 控制该设备 | 86:DIAG_IOCSREG | DIAG_IOCSREG |
| DIAG_IOCSDEL | ioctl（dir=W） | type=DIAG_IOC_MAGIC nr=1 size=char * | include/uapi/linux/user_events.h | AI 可经 ioctl 控制该设备 | 89:DIAG_IOCSDEL | DIAG_IOCSDEL |
| DIAG_IOCSUNREG | ioctl（dir=W） | type=DIAG_IOC_MAGIC nr=2 size=struct user_unreg* | include/uapi/linux/user_events.h | AI 可经 ioctl 控制该设备 | 92:DIAG_IOCSUNREG | DIAG_IOCSUNREG |
| v4l2_subdev_edid | ioctl（dir=R） | type='V' nr=0 size=struct v4l2_subdev_capability | include/uapi/linux/v4l2-subdev.h | AI 可经 ioctl 控制该设备 | 272:v4l2_subdev_edid | v4l2_subdev_edid |
| VIDIOC_SUBDEV_QUERYCAP | ioctl（dir=R） | type='V' nr=0 size=struct v4l2_subdev_capability | include/uapi/linux/v4l2-subdev.h | AI 可经 ioctl 控制该设备 | 274:VIDIOC_SUBDEV_QUERYCAP | VIDIOC_SUBDEV_QUERYCAP |
| VIDIOC_SUBDEV_G_SELECTION | ioctl（dir=R） | type='V' nr=101 size=struct v4l2_subdev_client_capability | include/uapi/linux/v4l2-subdev.h | AI 可经 ioctl 控制该设备 | 284:VIDIOC_SUBDEV_G_SELECTION | VIDIOC_SUBDEV_G_SELECTION |
| VIDIOC_SUBDEV_S_SELECTION | ioctl（dir=R） | type='V' nr=101 size=struct v4l2_subdev_client_capability | include/uapi/linux/v4l2-subdev.h | AI 可经 ioctl 控制该设备 | 285:VIDIOC_SUBDEV_S_SELECTION | VIDIOC_SUBDEV_S_SELECTION |
| VIDIOC_SUBDEV_G_ROUTING | ioctl（dir=R） | type='V' nr=101 size=struct v4l2_subdev_client_capability | include/uapi/linux/v4l2-subdev.h | AI 可经 ioctl 控制该设备 | 286:VIDIOC_SUBDEV_G_ROUTING | VIDIOC_SUBDEV_G_ROUTING |
| VIDIOC_SUBDEV_S_ROUTING | ioctl（dir=R） | type='V' nr=101 size=struct v4l2_subdev_client_capability | include/uapi/linux/v4l2-subdev.h | AI 可经 ioctl 控制该设备 | 287:VIDIOC_SUBDEV_S_ROUTING | VIDIOC_SUBDEV_S_ROUTING |
| VIDIOC_SUBDEV_G_CLIENT_CAP | ioctl（dir=R） | type='V' nr=101 size=struct v4l2_subdev_client_capability | include/uapi/linux/v4l2-subdev.h | AI 可经 ioctl 控制该设备 | 288:VIDIOC_SUBDEV_G_CLIENT_CAP | VIDIOC_SUBDEV_G_CLIENT_CAP |
| VIDIOC_SUBDEV_S_CLIENT_CAP | ioctl（dir=R） | type='V' nr=23 size=v4l2_std_id | include/uapi/linux/v4l2-subdev.h | AI 可经 ioctl 控制该设备 | 289:VIDIOC_SUBDEV_S_CLIENT_CAP | VIDIOC_SUBDEV_S_CLIENT_CAP |
| VIDIOC_SUBDEV_G_STD | ioctl（dir=R） | type='V' nr=23 size=v4l2_std_id | include/uapi/linux/v4l2-subdev.h | AI 可经 ioctl 控制该设备 | 292:VIDIOC_SUBDEV_G_STD | VIDIOC_SUBDEV_G_STD |
| VIDIOC_SUBDEV_S_STD | ioctl（dir=W） | type='V' nr=24 size=v4l2_std_id | include/uapi/linux/v4l2-subdev.h | AI 可经 ioctl 控制该设备 | 293:VIDIOC_SUBDEV_S_STD | VIDIOC_SUBDEV_S_STD |
| VIDIOC_SUBDEV_ENUMSTD | ioctl（dir=R） | type='V' nr=63 size=v4l2_std_id | include/uapi/linux/v4l2-subdev.h | AI 可经 ioctl 控制该设备 | 294:VIDIOC_SUBDEV_ENUMSTD | VIDIOC_SUBDEV_ENUMSTD |
| VIDIOC_SUBDEV_G_EDID | ioctl（dir=R） | type='V' nr=63 size=v4l2_std_id | include/uapi/linux/v4l2-subdev.h | AI 可经 ioctl 控制该设备 | 295:VIDIOC_SUBDEV_G_EDID | VIDIOC_SUBDEV_G_EDID |
| VIDIOC_SUBDEV_S_EDID | ioctl（dir=R） | type='V' nr=63 size=v4l2_std_id | include/uapi/linux/v4l2-subdev.h | AI 可经 ioctl 控制该设备 | 296:VIDIOC_SUBDEV_S_EDID | VIDIOC_SUBDEV_S_EDID |
| VIDIOC_SUBDEV_QUERYSTD | ioctl（dir=R） | type='V' nr=63 size=v4l2_std_id | include/uapi/linux/v4l2-subdev.h | AI 可经 ioctl 控制该设备 | 297:VIDIOC_SUBDEV_QUERYSTD | VIDIOC_SUBDEV_QUERYSTD |
| VIDIOC_SUBDEV_S_DV_TIMINGS | ioctl（dir=R） | type='V' nr=99 size=struct v4l2_dv_timings | include/uapi/linux/v4l2-subdev.h | AI 可经 ioctl 控制该设备 | 298:VIDIOC_SUBDEV_S_DV_TIMINGS | VIDIOC_SUBDEV_S_DV_TIMINGS |
| VIDIOC_SUBDEV_G_DV_TIMINGS | ioctl（dir=R） | type='V' nr=99 size=struct v4l2_dv_timings | include/uapi/linux/v4l2-subdev.h | AI 可经 ioctl 控制该设备 | 299:VIDIOC_SUBDEV_G_DV_TIMINGS | VIDIOC_SUBDEV_G_DV_TIMINGS |
| VIDIOC_SUBDEV_ENUM_DV_TIMINGS | ioctl（dir=R） | type='V' nr=99 size=struct v4l2_dv_timings | include/uapi/linux/v4l2-subdev.h | AI 可经 ioctl 控制该设备 | 300:VIDIOC_SUBDEV_ENUM_DV_TIMINGS | VIDIOC_SUBDEV_ENUM_DV_TIMINGS |
| VIDIOC_SUBDEV_QUERY_DV_TIMINGS | ioctl（dir=R） | type='V' nr=99 size=struct v4l2_dv_timings | include/uapi/linux/v4l2-subdev.h | AI 可经 ioctl 控制该设备 | 301:VIDIOC_SUBDEV_QUERY_DV_TIMINGS | VIDIOC_SUBDEV_QUERY_DV_TIMINGS |
| VBG_IOCTL_DRIVER_VERSION_INFO | ioctl（dir=-） | type=_IOC_READ \| _IOC_WRITE nr='V' size=2 | include/uapi/linux/vboxguest.h | AI 可经 ioctl 控制该设备 | 97:VBG_IOCTL_DRIVER_VERSION_INFO | VBG_IOCTL_DRIVER_VERSION_INFO |
| VBG_IOCTL_VMMDEV_REQUEST_BIG | ioctl（dir=-） | type='V' nr=3 size=0 | include/uapi/linux/vboxguest.h | AI 可经 ioctl 控制该设备 | 106:VBG_IOCTL_VMMDEV_REQUEST_BIG | VBG_IOCTL_VMMDEV_REQUEST_BIG |
| _UAPI_VDUSE_H_ | ioctl（dir=R） | type=VDUSE_BASE nr=0x00 size=__u64 | include/uapi/linux/vduse.h | AI 可经 ioctl 控制该设备 | 3:_UAPI_VDUSE_H_ | _UAPI_VDUSE_H_ |
| VDUSE_BASE | ioctl（dir=R） | type=VDUSE_BASE nr=0x00 size=__u64 | include/uapi/linux/vduse.h | AI 可经 ioctl 控制该设备 | 7:VDUSE_BASE | VDUSE_BASE |
| VDUSE_API_VERSION | ioctl（dir=R） | type=VDUSE_BASE nr=0x00 size=__u64 | include/uapi/linux/vduse.h | AI 可经 ioctl 控制该设备 | 11:VDUSE_API_VERSION | VDUSE_API_VERSION |
| VDUSE_GET_API_VERSION | ioctl（dir=R） | type=VDUSE_BASE nr=0x00 size=__u64 | include/uapi/linux/vduse.h | AI 可经 ioctl 控制该设备 | 17:VDUSE_GET_API_VERSION | VDUSE_GET_API_VERSION |
| VDUSE_SET_API_VERSION | ioctl（dir=W） | type=VDUSE_BASE nr=0x01 size=__u64 | include/uapi/linux/vduse.h | AI 可经 ioctl 控制该设备 | 20:VDUSE_SET_API_VERSION | VDUSE_SET_API_VERSION |
| VDUSE_NAME_MAX | ioctl（dir=W） | type=VDUSE_BASE nr=0x02 size=struct vduse_dev_config | include/uapi/linux/vduse.h | AI 可经 ioctl 控制该设备 | 37:VDUSE_NAME_MAX | VDUSE_NAME_MAX |
| VDUSE_CREATE_DEV | ioctl（dir=W） | type=VDUSE_BASE nr=0x02 size=struct vduse_dev_config | include/uapi/linux/vduse.h | AI 可经 ioctl 控制该设备 | 50:VDUSE_CREATE_DEV | VDUSE_CREATE_DEV |
| VDUSE_DESTROY_DEV | ioctl（dir=W） | type=VDUSE_BASE nr=0x03 size=char[VDUSE_NAME_MAX] | include/uapi/linux/vduse.h | AI 可经 ioctl 控制该设备 | 56:VDUSE_DESTROY_DEV | VDUSE_DESTROY_DEV |
| VDUSE_IOTLB_GET_FD | ioctl（dir=R） | type=VDUSE_BASE nr=0x11 size=__u64 | include/uapi/linux/vduse.h | AI 可经 ioctl 控制该设备 | 84:VDUSE_IOTLB_GET_FD | VDUSE_IOTLB_GET_FD |
| VDUSE_DEV_GET_FEATURES | ioctl（dir=R） | type=VDUSE_BASE nr=0x11 size=__u64 | include/uapi/linux/vduse.h | AI 可经 ioctl 控制该设备 | 91:VDUSE_DEV_GET_FEATURES | VDUSE_DEV_GET_FEATURES |
| VDUSE_DEV_SET_CONFIG | ioctl（dir=W） | type=VDUSE_BASE nr=0x12 size=struct vduse_config_data | include/uapi/linux/vduse.h | AI 可经 ioctl 控制该设备 | 109:VDUSE_DEV_SET_CONFIG | VDUSE_DEV_SET_CONFIG |
| VDUSE_DEV_INJECT_CONFIG_IRQ | ioctl（dir=-） | type=VDUSE_BASE nr=0x13 size=0 | include/uapi/linux/vduse.h | AI 可经 ioctl 控制该设备 | 115:VDUSE_DEV_INJECT_CONFIG_IRQ | VDUSE_DEV_INJECT_CONFIG_IRQ |
| VDUSE_VQ_SETUP | ioctl（dir=W） | type=VDUSE_BASE nr=0x14 size=struct vduse_vq_config | include/uapi/linux/vduse.h | AI 可经 ioctl 控制该设备 | 135:VDUSE_VQ_SETUP | VDUSE_VQ_SETUP |
| VDUSE_EVENTFD_DEASSIGN | ioctl（dir=W） | type=VDUSE_BASE nr=0x16 size=struct vduse_vq_eventfd | include/uapi/linux/vduse.h | AI 可经 ioctl 控制该设备 | 197:VDUSE_EVENTFD_DEASSIGN | VDUSE_EVENTFD_DEASSIGN |
| VDUSE_VQ_SETUP_KICKFD | ioctl（dir=W） | type=VDUSE_BASE nr=0x16 size=struct vduse_vq_eventfd | include/uapi/linux/vduse.h | AI 可经 ioctl 控制该设备 | 205:VDUSE_VQ_SETUP_KICKFD | VDUSE_VQ_SETUP_KICKFD |
| VDUSE_VQ_INJECT_IRQ | ioctl（dir=W） | type=VDUSE_BASE nr=0x17 size=__u32 | include/uapi/linux/vduse.h | AI 可经 ioctl 控制该设备 | 211:VDUSE_VQ_INJECT_IRQ | VDUSE_VQ_INJECT_IRQ |
| VDUSE_IOTLB_REG_UMEM | ioctl（dir=W） | type=VDUSE_BASE nr=0x18 size=struct vduse_iova_umem | include/uapi/linux/vduse.h | AI 可经 ioctl 控制该设备 | 231:VDUSE_IOTLB_REG_UMEM | VDUSE_IOTLB_REG_UMEM |
| VDUSE_IOTLB_DEREG_UMEM | ioctl（dir=W） | type=VDUSE_BASE nr=0x19 size=struct vduse_iova_umem | include/uapi/linux/vduse.h | AI 可经 ioctl 控制该设备 | 234:VDUSE_IOTLB_DEREG_UMEM | VDUSE_IOTLB_DEREG_UMEM |
| VFIO_GET_API_VERSION | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 0 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 111:VFIO_GET_API_VERSION | VFIO_GET_API_VERSION |
| VFIO_CHECK_EXTENSION | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 1 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 120:VFIO_CHECK_EXTENSION | VFIO_CHECK_EXTENSION |
| VFIO_SET_IOMMU | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 2 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 133:VFIO_SET_IOMMU | VFIO_SET_IOMMU |
| VFIO_GROUP_FLAGS_VIABLE | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 3 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 149:VFIO_GROUP_FLAGS_VIABLE | VFIO_GROUP_FLAGS_VIABLE |
| VFIO_GROUP_FLAGS_CONTAINER_SET | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 3 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 150:VFIO_GROUP_FLAGS_CONTAINER_SET | VFIO_GROUP_FLAGS_CONTAINER_SET |
| VFIO_GROUP_GET_STATUS | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 3 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 152:VFIO_GROUP_GET_STATUS | VFIO_GROUP_GET_STATUS |
| VFIO_GROUP_SET_CONTAINER | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 4 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 166:VFIO_GROUP_SET_CONTAINER | VFIO_GROUP_SET_CONTAINER |
| VFIO_GROUP_UNSET_CONTAINER | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 5 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 181:VFIO_GROUP_UNSET_CONTAINER | VFIO_GROUP_UNSET_CONTAINER |
| VFIO_GROUP_GET_DEVICE_FD | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 6 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 193:VFIO_GROUP_GET_DEVICE_FD | VFIO_GROUP_GET_DEVICE_FD |
| VFIO_DEVICE_FLAGS_FSL_MC | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 7 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 214:VFIO_DEVICE_FLAGS_FSL_MC | VFIO_DEVICE_FLAGS_FSL_MC |
| VFIO_DEVICE_FLAGS_CAPS | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 7 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 215:VFIO_DEVICE_FLAGS_CAPS | VFIO_DEVICE_FLAGS_CAPS |
| VFIO_DEVICE_FLAGS_CDX | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 7 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 216:VFIO_DEVICE_FLAGS_CDX | VFIO_DEVICE_FLAGS_CDX |
| VFIO_DEVICE_GET_INFO | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 7 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 222:VFIO_DEVICE_GET_INFO | VFIO_DEVICE_GET_INFO |
| VFIO_REGION_INFO_FLAG_MMAP | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 8 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 276:VFIO_REGION_INFO_FLAG_MMAP | VFIO_REGION_INFO_FLAG_MMAP |
| VFIO_REGION_INFO_FLAG_CAPS | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 8 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 277:VFIO_REGION_INFO_FLAG_CAPS | VFIO_REGION_INFO_FLAG_CAPS |
| VFIO_DEVICE_GET_REGION_INFO | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 8 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 283:VFIO_DEVICE_GET_REGION_INFO | VFIO_DEVICE_GET_REGION_INFO |
| VFIO_IRQ_INFO_EVENTFD | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 9 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 537:VFIO_IRQ_INFO_EVENTFD | VFIO_IRQ_INFO_EVENTFD |
| VFIO_IRQ_INFO_MASKABLE | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 9 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 538:VFIO_IRQ_INFO_MASKABLE | VFIO_IRQ_INFO_MASKABLE |
| VFIO_IRQ_INFO_AUTOMASKED | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 9 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 539:VFIO_IRQ_INFO_AUTOMASKED | VFIO_IRQ_INFO_AUTOMASKED |
| VFIO_IRQ_INFO_NORESIZE | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 9 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 540:VFIO_IRQ_INFO_NORESIZE | VFIO_IRQ_INFO_NORESIZE |
| VFIO_DEVICE_GET_IRQ_INFO | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 9 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 544:VFIO_DEVICE_GET_IRQ_INFO | VFIO_DEVICE_GET_IRQ_INFO |
| VFIO_IRQ_SET_DATA_EVENTFD | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 10 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 589:VFIO_IRQ_SET_DATA_EVENTFD | VFIO_IRQ_SET_DATA_EVENTFD |
| VFIO_IRQ_SET_ACTION_MASK | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 10 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 590:VFIO_IRQ_SET_ACTION_MASK | VFIO_IRQ_SET_ACTION_MASK |
| VFIO_IRQ_SET_ACTION_UNMASK | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 10 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 591:VFIO_IRQ_SET_ACTION_UNMASK | VFIO_IRQ_SET_ACTION_UNMASK |
| VFIO_IRQ_SET_ACTION_TRIGGER | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 10 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 592:VFIO_IRQ_SET_ACTION_TRIGGER | VFIO_IRQ_SET_ACTION_TRIGGER |
| VFIO_DEVICE_SET_IRQS | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 10 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 598:VFIO_DEVICE_SET_IRQS | VFIO_DEVICE_SET_IRQS |
| VFIO_IRQ_SET_DATA_TYPE_MASK | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 11 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 600:VFIO_IRQ_SET_DATA_TYPE_MASK | VFIO_IRQ_SET_DATA_TYPE_MASK |
| VFIO_IRQ_SET_ACTION_TYPE_MASK | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 11 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 603:VFIO_IRQ_SET_ACTION_TYPE_MASK | VFIO_IRQ_SET_ACTION_TYPE_MASK |
| VFIO_DEVICE_RESET | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 11 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 611:VFIO_DEVICE_RESET | VFIO_DEVICE_RESET |
| VFIO_PCI_DEVID_NOT_OWNED | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 12 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 734:VFIO_PCI_DEVID_NOT_OWNED | VFIO_PCI_DEVID_NOT_OWNED |
| VFIO_PCI_HOT_RESET_FLAG_DEV_ID | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 12 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 744:VFIO_PCI_HOT_RESET_FLAG_DEV_ID | VFIO_PCI_HOT_RESET_FLAG_DEV_ID |
| VFIO_PCI_HOT_RESET_FLAG_DEV_ID_OWNED | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 12 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 745:VFIO_PCI_HOT_RESET_FLAG_DEV_ID_OWNED | VFIO_PCI_HOT_RESET_FLAG_DEV_ID_OWNED |
| VFIO_DEVICE_GET_PCI_HOT_RESET_INFO | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 12 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 750:VFIO_DEVICE_GET_PCI_HOT_RESET_INFO | VFIO_DEVICE_GET_PCI_HOT_RESET_INFO |
| VFIO_DEVICE_PCI_HOT_RESET | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 13 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 783:VFIO_DEVICE_PCI_HOT_RESET | VFIO_DEVICE_PCI_HOT_RESET |
| VFIO_DEVICE_QUERY_GFX_PLANE | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 14 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 836:VFIO_DEVICE_QUERY_GFX_PLANE | VFIO_DEVICE_QUERY_GFX_PLANE |
| VFIO_DEVICE_GET_GFX_DMABUF | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 15 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 846:VFIO_DEVICE_GET_GFX_DMABUF | VFIO_DEVICE_GET_GFX_DMABUF |
| VFIO_DEVICE_IOEVENTFD_32 | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 16 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 865:VFIO_DEVICE_IOEVENTFD_32 | VFIO_DEVICE_IOEVENTFD_32 |
| VFIO_DEVICE_IOEVENTFD_64 | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 16 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 866:VFIO_DEVICE_IOEVENTFD_64 | VFIO_DEVICE_IOEVENTFD_64 |
| VFIO_DEVICE_IOEVENTFD_SIZE_MASK | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 16 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 867:VFIO_DEVICE_IOEVENTFD_SIZE_MASK | VFIO_DEVICE_IOEVENTFD_SIZE_MASK |
| VFIO_DEVICE_IOEVENTFD | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 16 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 874:VFIO_DEVICE_IOEVENTFD | VFIO_DEVICE_IOEVENTFD |
| VFIO_DEVICE_FEATURE_MASK | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 17 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 895:VFIO_DEVICE_FEATURE_MASK | VFIO_DEVICE_FEATURE_MASK |
| VFIO_DEVICE_FEATURE_GET | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 17 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 896:VFIO_DEVICE_FEATURE_GET | VFIO_DEVICE_FEATURE_GET |
| VFIO_DEVICE_FEATURE_SET | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 17 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 897:VFIO_DEVICE_FEATURE_SET | VFIO_DEVICE_FEATURE_SET |
| VFIO_DEVICE_FEATURE_PROBE | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 17 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 898:VFIO_DEVICE_FEATURE_PROBE | VFIO_DEVICE_FEATURE_PROBE |
| VFIO_DEVICE_FEATURE | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 17 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 902:VFIO_DEVICE_FEATURE | VFIO_DEVICE_FEATURE |
| VFIO_DEVICE_BIND_FLAG_TOKEN | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 18 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 933:VFIO_DEVICE_BIND_FLAG_TOKEN | VFIO_DEVICE_BIND_FLAG_TOKEN |
| VFIO_DEVICE_BIND_IOMMUFD | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 18 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 939:VFIO_DEVICE_BIND_IOMMUFD | VFIO_DEVICE_BIND_IOMMUFD |
| VFIO_DEVICE_ATTACH_PASID | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 19 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 970:VFIO_DEVICE_ATTACH_PASID | VFIO_DEVICE_ATTACH_PASID |
| VFIO_DEVICE_ATTACH_IOMMUFD_PT | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 19 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 975:VFIO_DEVICE_ATTACH_IOMMUFD_PT | VFIO_DEVICE_ATTACH_IOMMUFD_PT |
| VFIO_DEVICE_DETACH_PASID | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 20 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 994:VFIO_DEVICE_DETACH_PASID | VFIO_DEVICE_DETACH_PASID |
| VFIO_DEVICE_DETACH_IOMMUFD_PT | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 20 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 998:VFIO_DEVICE_DETACH_IOMMUFD_PT | VFIO_DEVICE_DETACH_IOMMUFD_PT |
| VFIO_MIG_GET_PRECOPY_INFO | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 21 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 1303:VFIO_MIG_GET_PRECOPY_INFO | VFIO_MIG_GET_PRECOPY_INFO |
| VFIO_DEVICE_FEATURE_CLEAR_MASTER | ioctl（dir=R） | type=VFIO_TYPE nr=VFIO_BASE + 12 size=struct vfio_iommu_info | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 1476:VFIO_DEVICE_FEATURE_CLEAR_MASTER | VFIO_DEVICE_FEATURE_CLEAR_MASTER |
| VFIO_DEVICE_FEATURE_SET_MASTER | ioctl（dir=R） | type=VFIO_TYPE nr=VFIO_BASE + 12 size=struct vfio_iommu_info | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 1477:VFIO_DEVICE_FEATURE_SET_MASTER | VFIO_DEVICE_FEATURE_SET_MASTER |
| VFIO_DEVICE_FEATURE_BUS_MASTER | ioctl（dir=R） | type=VFIO_TYPE nr=VFIO_BASE + 12 size=struct vfio_iommu_info | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 1479:VFIO_DEVICE_FEATURE_BUS_MASTER | VFIO_DEVICE_FEATURE_BUS_MASTER |
| VFIO_IOMMU_TYPE1_INFO_DMA_AVAIL | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 12 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 1554:VFIO_IOMMU_TYPE1_INFO_DMA_AVAIL | VFIO_IOMMU_TYPE1_INFO_DMA_AVAIL |
| VFIO_IOMMU_GET_INFO | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 12 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 1561:VFIO_IOMMU_GET_INFO | VFIO_IOMMU_GET_INFO |
| VFIO_DMA_MAP_FLAG_READ | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 13 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 1580:VFIO_DMA_MAP_FLAG_READ | VFIO_DMA_MAP_FLAG_READ |
| VFIO_DMA_MAP_FLAG_WRITE | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 13 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 1581:VFIO_DMA_MAP_FLAG_WRITE | VFIO_DMA_MAP_FLAG_WRITE |
| VFIO_DMA_MAP_FLAG_VADDR | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 13 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 1582:VFIO_DMA_MAP_FLAG_VADDR | VFIO_DMA_MAP_FLAG_VADDR |
| VFIO_IOMMU_MAP_DMA | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 13 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 1588:VFIO_IOMMU_MAP_DMA | VFIO_IOMMU_MAP_DMA |
| VFIO_DMA_UNMAP_FLAG_GET_DIRTY_BITMAP | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 14 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 1627:VFIO_DMA_UNMAP_FLAG_GET_DIRTY_BITMAP | VFIO_DMA_UNMAP_FLAG_GET_DIRTY_BITMAP |
| VFIO_DMA_UNMAP_FLAG_ALL | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 14 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 1628:VFIO_DMA_UNMAP_FLAG_ALL | VFIO_DMA_UNMAP_FLAG_ALL |
| VFIO_DMA_UNMAP_FLAG_VADDR | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 14 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 1629:VFIO_DMA_UNMAP_FLAG_VADDR | VFIO_DMA_UNMAP_FLAG_VADDR |
| VFIO_IOMMU_UNMAP_DMA | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 14 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 1635:VFIO_IOMMU_UNMAP_DMA | VFIO_IOMMU_UNMAP_DMA |
| VFIO_IOMMU_ENABLE | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 15 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 1641:VFIO_IOMMU_ENABLE | VFIO_IOMMU_ENABLE |
| VFIO_IOMMU_DISABLE | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 16 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 1642:VFIO_IOMMU_DISABLE | VFIO_IOMMU_DISABLE |
| VFIO_IOMMU_DIRTY_PAGES_FLAG_START | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 17 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 1681:VFIO_IOMMU_DIRTY_PAGES_FLAG_START | VFIO_IOMMU_DIRTY_PAGES_FLAG_START |
| VFIO_IOMMU_DIRTY_PAGES_FLAG_STOP | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 17 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 1682:VFIO_IOMMU_DIRTY_PAGES_FLAG_STOP | VFIO_IOMMU_DIRTY_PAGES_FLAG_STOP |
| VFIO_IOMMU_DIRTY_PAGES_FLAG_GET_BITMAP | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 17 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 1683:VFIO_IOMMU_DIRTY_PAGES_FLAG_GET_BITMAP | VFIO_IOMMU_DIRTY_PAGES_FLAG_GET_BITMAP |
| VFIO_IOMMU_DIRTY_PAGES | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 17 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 1693:VFIO_IOMMU_DIRTY_PAGES | VFIO_IOMMU_DIRTY_PAGES |
| VFIO_IOMMU_SPAPR_INFO_DDW | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 12 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 1731:VFIO_IOMMU_SPAPR_INFO_DDW | VFIO_IOMMU_SPAPR_INFO_DDW |
| VFIO_IOMMU_SPAPR_TCE_GET_INFO | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 12 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 1737:VFIO_IOMMU_SPAPR_TCE_GET_INFO | VFIO_IOMMU_SPAPR_TCE_GET_INFO |
| VFIO_EEH_PE_RESET_DEACTIVATE | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 21 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 1774:VFIO_EEH_PE_RESET_DEACTIVATE | VFIO_EEH_PE_RESET_DEACTIVATE |
| VFIO_EEH_PE_RESET_HOT | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 21 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 1775:VFIO_EEH_PE_RESET_HOT | VFIO_EEH_PE_RESET_HOT |
| VFIO_EEH_PE_RESET_FUNDAMENTAL | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 21 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 1776:VFIO_EEH_PE_RESET_FUNDAMENTAL | VFIO_EEH_PE_RESET_FUNDAMENTAL |
| VFIO_EEH_PE_CONFIGURE | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 21 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 1777:VFIO_EEH_PE_CONFIGURE | VFIO_EEH_PE_CONFIGURE |
| VFIO_EEH_PE_INJECT_ERR | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 21 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 1778:VFIO_EEH_PE_INJECT_ERR | VFIO_EEH_PE_INJECT_ERR |
| VFIO_EEH_PE_OP | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 21 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 1780:VFIO_EEH_PE_OP | VFIO_EEH_PE_OP |
| VFIO_IOMMU_SPAPR_REGISTER_MEMORY | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 17 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 1796:VFIO_IOMMU_SPAPR_REGISTER_MEMORY | VFIO_IOMMU_SPAPR_REGISTER_MEMORY |
| VFIO_IOMMU_SPAPR_UNREGISTER_MEMORY | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 18 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 1805:VFIO_IOMMU_SPAPR_UNREGISTER_MEMORY | VFIO_IOMMU_SPAPR_UNREGISTER_MEMORY |
| VFIO_IOMMU_SPAPR_TCE_CREATE | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 19 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 1828:VFIO_IOMMU_SPAPR_TCE_CREATE | VFIO_IOMMU_SPAPR_TCE_CREATE |
| VFIO_IOMMU_SPAPR_TCE_REMOVE | ioctl（dir=-） | type=VFIO_TYPE nr=VFIO_BASE + 20 size=0 | include/uapi/linux/vfio.h | AI 可经 ioctl 控制该设备 | 1842:VFIO_IOMMU_SPAPR_TCE_REMOVE | VFIO_IOMMU_SPAPR_TCE_REMOVE |
| VHOST_FILE_UNBIND | ioctl（dir=R） | type=VHOST_VIRTIO nr=0x00 size=__u64 | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 18:VHOST_FILE_UNBIND | VHOST_FILE_UNBIND |
| VHOST_VIRTIO | ioctl（dir=R） | type=VHOST_VIRTIO nr=0x00 size=__u64 | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 22:VHOST_VIRTIO | VHOST_VIRTIO |
| VHOST_GET_FEATURES | ioctl（dir=R） | type=VHOST_VIRTIO nr=0x00 size=__u64 | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 26:VHOST_GET_FEATURES | VHOST_GET_FEATURES |
| VHOST_SET_FEATURES | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x00 size=__u64 | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 27:VHOST_SET_FEATURES | VHOST_SET_FEATURES |
| VHOST_SET_OWNER | ioctl（dir=-） | type=VHOST_VIRTIO nr=0x01 size=0 | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 32:VHOST_SET_OWNER | VHOST_SET_OWNER |
| VHOST_RESET_OWNER | ioctl（dir=-） | type=VHOST_VIRTIO nr=0x02 size=0 | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 35:VHOST_RESET_OWNER | VHOST_RESET_OWNER |
| VHOST_SET_MEM_TABLE | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x03 size=struct vhost_memory | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 38:VHOST_SET_MEM_TABLE | VHOST_SET_MEM_TABLE |
| VHOST_SET_LOG_BASE | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x04 size=__u64 | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 45:VHOST_SET_LOG_BASE | VHOST_SET_LOG_BASE |
| VHOST_SET_LOG_FD | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x07 size=int | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 47:VHOST_SET_LOG_FD | VHOST_SET_LOG_FD |
| VHOST_NEW_WORKER | ioctl（dir=R） | type=VHOST_VIRTIO nr=0x8 size=struct vhost_worker_state | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 61:VHOST_NEW_WORKER | VHOST_NEW_WORKER |
| VHOST_FREE_WORKER | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x9 size=struct vhost_worker_state | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 66:VHOST_FREE_WORKER | VHOST_FREE_WORKER |
| VHOST_SET_VRING_NUM | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x10 size=struct vhost_vring_state | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 71:VHOST_SET_VRING_NUM | VHOST_SET_VRING_NUM |
| VHOST_SET_VRING_ADDR | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x11 size=struct vhost_vring_addr | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 73:VHOST_SET_VRING_ADDR | VHOST_SET_VRING_ADDR |
| VHOST_SET_VRING_BASE | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x12 size=struct vhost_vring_state | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 75:VHOST_SET_VRING_BASE | VHOST_SET_VRING_BASE |
| VHOST_VRING_LITTLE_ENDIAN | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x13 size=struct vhost_vring_state | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 88:VHOST_VRING_LITTLE_ENDIAN | VHOST_VRING_LITTLE_ENDIAN |
| VHOST_VRING_BIG_ENDIAN | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x13 size=struct vhost_vring_state | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 89:VHOST_VRING_BIG_ENDIAN | VHOST_VRING_BIG_ENDIAN |
| VHOST_SET_VRING_ENDIAN | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x13 size=struct vhost_vring_state | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 90:VHOST_SET_VRING_ENDIAN | VHOST_SET_VRING_ENDIAN |
| VHOST_GET_VRING_ENDIAN | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x14 size=struct vhost_vring_state | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 91:VHOST_GET_VRING_ENDIAN | VHOST_GET_VRING_ENDIAN |
| VHOST_ATTACH_VRING_WORKER | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x15 size=\ 				       struct vhost_vring_worker | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 99:VHOST_ATTACH_VRING_WORKER | VHOST_ATTACH_VRING_WORKER |
| VHOST_GET_VRING_WORKER | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x20 size=struct vhost_vring_file | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 102:VHOST_GET_VRING_WORKER | VHOST_GET_VRING_WORKER |
| VHOST_SET_VRING_KICK | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x20 size=struct vhost_vring_file | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 109:VHOST_SET_VRING_KICK | VHOST_SET_VRING_KICK |
| VHOST_SET_VRING_CALL | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x21 size=struct vhost_vring_file | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 111:VHOST_SET_VRING_CALL | VHOST_SET_VRING_CALL |
| VHOST_SET_VRING_ERR | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x22 size=struct vhost_vring_file | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 113:VHOST_SET_VRING_ERR | VHOST_SET_VRING_ERR |
| VHOST_SET_VRING_BUSYLOOP_TIMEOUT | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x23 size=\ 					 struct vhost_vring_state | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 115:VHOST_SET_VRING_BUSYLOOP_TIMEOUT | VHOST_SET_VRING_BUSYLOOP_TIMEOUT |
| VHOST_GET_VRING_BUSYLOOP_TIMEOUT | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x24 size=\ 					 struct vhost_vring_state | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 118:VHOST_GET_VRING_BUSYLOOP_TIMEOUT | VHOST_GET_VRING_BUSYLOOP_TIMEOUT |
| VHOST_SET_BACKEND_FEATURES | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x25 size=__u64 | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 123:VHOST_SET_BACKEND_FEATURES | VHOST_SET_BACKEND_FEATURES |
| VHOST_GET_BACKEND_FEATURES | ioctl（dir=R） | type=VHOST_VIRTIO nr=0x26 size=__u64 | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 124:VHOST_GET_BACKEND_FEATURES | VHOST_GET_BACKEND_FEATURES |
| VHOST_NET_SET_BACKEND | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x30 size=struct vhost_vring_file | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 132:VHOST_NET_SET_BACKEND | VHOST_NET_SET_BACKEND |
| VHOST_SCSI_SET_ENDPOINT | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x40 size=struct vhost_scsi_target | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 136:VHOST_SCSI_SET_ENDPOINT | VHOST_SCSI_SET_ENDPOINT |
| VHOST_SCSI_CLEAR_ENDPOINT | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x41 size=struct vhost_scsi_target | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 137:VHOST_SCSI_CLEAR_ENDPOINT | VHOST_SCSI_CLEAR_ENDPOINT |
| VHOST_SCSI_GET_ABI_VERSION | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x42 size=int | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 139:VHOST_SCSI_GET_ABI_VERSION | VHOST_SCSI_GET_ABI_VERSION |
| VHOST_SCSI_SET_EVENTS_MISSED | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x43 size=__u32 | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 141:VHOST_SCSI_SET_EVENTS_MISSED | VHOST_SCSI_SET_EVENTS_MISSED |
| VHOST_SCSI_GET_EVENTS_MISSED | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x44 size=__u32 | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 142:VHOST_SCSI_GET_EVENTS_MISSED | VHOST_SCSI_GET_EVENTS_MISSED |
| VHOST_VSOCK_SET_GUEST_CID | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x60 size=__u64 | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 146:VHOST_VSOCK_SET_GUEST_CID | VHOST_VSOCK_SET_GUEST_CID |
| VHOST_VSOCK_SET_RUNNING | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x61 size=int | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 147:VHOST_VSOCK_SET_RUNNING | VHOST_VSOCK_SET_RUNNING |
| VHOST_VDPA_GET_DEVICE_ID | ioctl（dir=R） | type=VHOST_VIRTIO nr=0x70 size=__u32 | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 154:VHOST_VDPA_GET_DEVICE_ID | VHOST_VDPA_GET_DEVICE_ID |
| VHOST_VDPA_GET_STATUS | ioctl（dir=R） | type=VHOST_VIRTIO nr=0x71 size=__u8 | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 158:VHOST_VDPA_GET_STATUS | VHOST_VDPA_GET_STATUS |
| VHOST_VDPA_SET_STATUS | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x72 size=__u8 | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 159:VHOST_VDPA_SET_STATUS | VHOST_VDPA_SET_STATUS |
| VHOST_VDPA_GET_CONFIG | ioctl（dir=R） | type=VHOST_VIRTIO nr=0x73 size=\ 					     struct vhost_vdpa_config | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 163:VHOST_VDPA_GET_CONFIG | VHOST_VDPA_GET_CONFIG |
| VHOST_VDPA_SET_CONFIG | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x74 size=\ 					     struct vhost_vdpa_config | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 165:VHOST_VDPA_SET_CONFIG | VHOST_VDPA_SET_CONFIG |
| VHOST_VDPA_SET_VRING_ENABLE | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x75 size=\ 					     struct vhost_vring_state | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 168:VHOST_VDPA_SET_VRING_ENABLE | VHOST_VDPA_SET_VRING_ENABLE |
| VHOST_VDPA_GET_VRING_NUM | ioctl（dir=R） | type=VHOST_VIRTIO nr=0x76 size=__u16 | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 171:VHOST_VDPA_GET_VRING_NUM | VHOST_VDPA_GET_VRING_NUM |
| VHOST_VDPA_SET_CONFIG_CALL | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x77 size=int | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 174:VHOST_VDPA_SET_CONFIG_CALL | VHOST_VDPA_SET_CONFIG_CALL |
| VHOST_VDPA_GET_IOVA_RANGE | ioctl（dir=R） | type=VHOST_VIRTIO nr=0x78 size=\ 					     struct vhost_vdpa_iova_range | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 177:VHOST_VDPA_GET_IOVA_RANGE | VHOST_VDPA_GET_IOVA_RANGE |
| VHOST_VDPA_GET_CONFIG_SIZE | ioctl（dir=R） | type=VHOST_VIRTIO nr=0x79 size=__u32 | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 180:VHOST_VDPA_GET_CONFIG_SIZE | VHOST_VDPA_GET_CONFIG_SIZE |
| VHOST_VDPA_GET_AS_NUM | ioctl（dir=R） | type=VHOST_VIRTIO nr=0x7A size=unsigned int | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 183:VHOST_VDPA_GET_AS_NUM | VHOST_VDPA_GET_AS_NUM |
| VHOST_VDPA_GET_VRING_GROUP | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x7C size=\ 					     struct vhost_vring_state | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 190:VHOST_VDPA_GET_VRING_GROUP | VHOST_VDPA_GET_VRING_GROUP |
| VHOST_VDPA_SET_GROUP_ASID | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x7C size=\ 					     struct vhost_vring_state | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 196:VHOST_VDPA_SET_GROUP_ASID | VHOST_VDPA_SET_GROUP_ASID |
| VHOST_VDPA_SUSPEND | ioctl（dir=-） | type=VHOST_VIRTIO nr=0x7D size=0 | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 206:VHOST_VDPA_SUSPEND | VHOST_VDPA_SUSPEND |
| VHOST_VDPA_RESUME | ioctl（dir=-） | type=VHOST_VIRTIO nr=0x7E size=0 | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 214:VHOST_VDPA_RESUME | VHOST_VDPA_RESUME |
| VHOST_VDPA_GET_VRING_DESC_GROUP | ioctl（dir=R） | type=VHOST_VIRTIO nr=0x80 size=__u32 | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 222:VHOST_VDPA_GET_VRING_DESC_GROUP | VHOST_VDPA_GET_VRING_DESC_GROUP |
| VHOST_VDPA_GET_VQS_COUNT | ioctl（dir=R） | type=VHOST_VIRTIO nr=0x80 size=__u32 | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 227:VHOST_VDPA_GET_VQS_COUNT | VHOST_VDPA_GET_VQS_COUNT |
| VHOST_VDPA_GET_GROUP_NUM | ioctl（dir=R） | type=VHOST_VIRTIO nr=0x81 size=__u32 | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 230:VHOST_VDPA_GET_GROUP_NUM | VHOST_VDPA_GET_GROUP_NUM |
| VHOST_VDPA_GET_VRING_SIZE | ioctl（dir=R） | type=VHOST_VIRTIO nr=0x83 size=\ 				       struct vhost_features_array | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 236:VHOST_VDPA_GET_VRING_SIZE | VHOST_VDPA_GET_VRING_SIZE |
| VHOST_GET_FEATURES_ARRAY | ioctl（dir=R） | type=VHOST_VIRTIO nr=0x83 size=\ 				       struct vhost_features_array | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 240:VHOST_GET_FEATURES_ARRAY | VHOST_GET_FEATURES_ARRAY |
| VHOST_SET_FEATURES_ARRAY | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x83 size=\ 				       struct vhost_features_array | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 242:VHOST_SET_FEATURES_ARRAY | VHOST_SET_FEATURES_ARRAY |
| VHOST_SET_FORK_FROM_OWNER | ioctl（dir=W） | type=VHOST_VIRTIO nr=0x84 size=__u8 | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 263:VHOST_SET_FORK_FROM_OWNER | VHOST_SET_FORK_FROM_OWNER |
| VHOST_GET_FORK_FROM_OWNER | ioctl（dir=R） | type=VHOST_VIRTIO nr=0x85 size=__u8 | include/uapi/linux/vhost.h | AI 可经 ioctl 控制该设备 | 271:VHOST_GET_FORK_FROM_OWNER | VHOST_GET_FORK_FROM_OWNER |
| VIDIOC_QUERYCAP | ioctl（dir=R） | type='V' nr=0 size=struct v4l2_capability | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2723:VIDIOC_QUERYCAP | VIDIOC_QUERYCAP |
| VIDIOC_ENUM_FMT | ioctl（dir=R） | type='V' nr=10 size=struct v4l2_framebuffer | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2724:VIDIOC_ENUM_FMT | VIDIOC_ENUM_FMT |
| VIDIOC_G_FMT | ioctl（dir=R） | type='V' nr=10 size=struct v4l2_framebuffer | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2725:VIDIOC_G_FMT | VIDIOC_G_FMT |
| VIDIOC_S_FMT | ioctl（dir=R） | type='V' nr=10 size=struct v4l2_framebuffer | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2726:VIDIOC_S_FMT | VIDIOC_S_FMT |
| VIDIOC_REQBUFS | ioctl（dir=R） | type='V' nr=10 size=struct v4l2_framebuffer | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2727:VIDIOC_REQBUFS | VIDIOC_REQBUFS |
| VIDIOC_QUERYBUF | ioctl（dir=R） | type='V' nr=10 size=struct v4l2_framebuffer | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2728:VIDIOC_QUERYBUF | VIDIOC_QUERYBUF |
| VIDIOC_G_FBUF | ioctl（dir=R） | type='V' nr=10 size=struct v4l2_framebuffer | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2729:VIDIOC_G_FBUF | VIDIOC_G_FBUF |
| VIDIOC_S_FBUF | ioctl（dir=W） | type='V' nr=11 size=struct v4l2_framebuffer | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2730:VIDIOC_S_FBUF | VIDIOC_S_FBUF |
| VIDIOC_OVERLAY | ioctl（dir=W） | type='V' nr=14 size=int | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2731:VIDIOC_OVERLAY | VIDIOC_OVERLAY |
| VIDIOC_QBUF | ioctl（dir=W） | type='V' nr=18 size=int | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2732:VIDIOC_QBUF | VIDIOC_QBUF |
| VIDIOC_EXPBUF | ioctl（dir=W） | type='V' nr=18 size=int | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2733:VIDIOC_EXPBUF | VIDIOC_EXPBUF |
| VIDIOC_DQBUF | ioctl（dir=W） | type='V' nr=18 size=int | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2734:VIDIOC_DQBUF | VIDIOC_DQBUF |
| VIDIOC_STREAMON | ioctl（dir=W） | type='V' nr=18 size=int | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2735:VIDIOC_STREAMON | VIDIOC_STREAMON |
| VIDIOC_STREAMOFF | ioctl（dir=W） | type='V' nr=19 size=int | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2736:VIDIOC_STREAMOFF | VIDIOC_STREAMOFF |
| VIDIOC_G_PARM | ioctl（dir=R） | type='V' nr=23 size=v4l2_std_id | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2737:VIDIOC_G_PARM | VIDIOC_G_PARM |
| VIDIOC_S_PARM | ioctl（dir=R） | type='V' nr=23 size=v4l2_std_id | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2738:VIDIOC_S_PARM | VIDIOC_S_PARM |
| VIDIOC_G_STD | ioctl（dir=R） | type='V' nr=23 size=v4l2_std_id | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2739:VIDIOC_G_STD | VIDIOC_G_STD |
| VIDIOC_S_STD | ioctl（dir=W） | type='V' nr=24 size=v4l2_std_id | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2740:VIDIOC_S_STD | VIDIOC_S_STD |
| VIDIOC_ENUMSTD | ioctl（dir=W） | type='V' nr=30 size=struct v4l2_tuner | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2741:VIDIOC_ENUMSTD | VIDIOC_ENUMSTD |
| VIDIOC_ENUMINPUT | ioctl（dir=W） | type='V' nr=30 size=struct v4l2_tuner | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2742:VIDIOC_ENUMINPUT | VIDIOC_ENUMINPUT |
| VIDIOC_G_CTRL | ioctl（dir=W） | type='V' nr=30 size=struct v4l2_tuner | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2743:VIDIOC_G_CTRL | VIDIOC_G_CTRL |
| VIDIOC_S_CTRL | ioctl（dir=W） | type='V' nr=30 size=struct v4l2_tuner | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2744:VIDIOC_S_CTRL | VIDIOC_S_CTRL |
| VIDIOC_G_TUNER | ioctl（dir=W） | type='V' nr=30 size=struct v4l2_tuner | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2745:VIDIOC_G_TUNER | VIDIOC_G_TUNER |
| VIDIOC_S_TUNER | ioctl（dir=W） | type='V' nr=30 size=struct v4l2_tuner | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2746:VIDIOC_S_TUNER | VIDIOC_S_TUNER |
| VIDIOC_G_AUDIO | ioctl（dir=R） | type='V' nr=33 size=struct v4l2_audio | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2747:VIDIOC_G_AUDIO | VIDIOC_G_AUDIO |
| VIDIOC_S_AUDIO | ioctl（dir=W） | type='V' nr=34 size=struct v4l2_audio | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2748:VIDIOC_S_AUDIO | VIDIOC_S_AUDIO |
| VIDIOC_QUERYCTRL | ioctl（dir=R） | type='V' nr=38 size=int | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2749:VIDIOC_QUERYCTRL | VIDIOC_QUERYCTRL |
| VIDIOC_QUERYMENU | ioctl（dir=R） | type='V' nr=38 size=int | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2750:VIDIOC_QUERYMENU | VIDIOC_QUERYMENU |
| VIDIOC_G_INPUT | ioctl（dir=R） | type='V' nr=38 size=int | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2751:VIDIOC_G_INPUT | VIDIOC_G_INPUT |
| VIDIOC_S_INPUT | ioctl（dir=R） | type='V' nr=46 size=int | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2752:VIDIOC_S_INPUT | VIDIOC_S_INPUT |
| VIDIOC_G_EDID | ioctl（dir=R） | type='V' nr=46 size=int | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2753:VIDIOC_G_EDID | VIDIOC_G_EDID |
| VIDIOC_S_EDID | ioctl（dir=R） | type='V' nr=46 size=int | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2754:VIDIOC_S_EDID | VIDIOC_S_EDID |
| VIDIOC_G_OUTPUT | ioctl（dir=R） | type='V' nr=46 size=int | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2755:VIDIOC_G_OUTPUT | VIDIOC_G_OUTPUT |
| VIDIOC_S_OUTPUT | ioctl（dir=R） | type='V' nr=49 size=struct v4l2_audioout | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2756:VIDIOC_S_OUTPUT | VIDIOC_S_OUTPUT |
| VIDIOC_ENUMOUTPUT | ioctl（dir=R） | type='V' nr=49 size=struct v4l2_audioout | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2757:VIDIOC_ENUMOUTPUT | VIDIOC_ENUMOUTPUT |
| VIDIOC_G_AUDOUT | ioctl（dir=R） | type='V' nr=49 size=struct v4l2_audioout | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2758:VIDIOC_G_AUDOUT | VIDIOC_G_AUDOUT |
| VIDIOC_S_AUDOUT | ioctl（dir=W） | type='V' nr=50 size=struct v4l2_audioout | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2759:VIDIOC_S_AUDOUT | VIDIOC_S_AUDOUT |
| VIDIOC_G_MODULATOR | ioctl（dir=W） | type='V' nr=55 size=struct v4l2_modulator | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2760:VIDIOC_G_MODULATOR | VIDIOC_G_MODULATOR |
| VIDIOC_S_MODULATOR | ioctl（dir=W） | type='V' nr=55 size=struct v4l2_modulator | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2761:VIDIOC_S_MODULATOR | VIDIOC_S_MODULATOR |
| VIDIOC_G_FREQUENCY | ioctl（dir=W） | type='V' nr=57 size=struct v4l2_frequency | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2762:VIDIOC_G_FREQUENCY | VIDIOC_G_FREQUENCY |
| VIDIOC_S_FREQUENCY | ioctl（dir=W） | type='V' nr=57 size=struct v4l2_frequency | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2763:VIDIOC_S_FREQUENCY | VIDIOC_S_FREQUENCY |
| VIDIOC_CROPCAP | ioctl（dir=W） | type='V' nr=60 size=struct v4l2_crop | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2764:VIDIOC_CROPCAP | VIDIOC_CROPCAP |
| VIDIOC_G_CROP | ioctl（dir=W） | type='V' nr=60 size=struct v4l2_crop | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2765:VIDIOC_G_CROP | VIDIOC_G_CROP |
| VIDIOC_S_CROP | ioctl（dir=W） | type='V' nr=60 size=struct v4l2_crop | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2766:VIDIOC_S_CROP | VIDIOC_S_CROP |
| VIDIOC_G_JPEGCOMP | ioctl（dir=R） | type='V' nr=61 size=struct v4l2_jpegcompression | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2767:VIDIOC_G_JPEGCOMP | VIDIOC_G_JPEGCOMP |
| VIDIOC_S_JPEGCOMP | ioctl（dir=W） | type='V' nr=62 size=struct v4l2_jpegcompression | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2768:VIDIOC_S_JPEGCOMP | VIDIOC_S_JPEGCOMP |
| VIDIOC_QUERYSTD | ioctl（dir=R） | type='V' nr=63 size=v4l2_std_id | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2769:VIDIOC_QUERYSTD | VIDIOC_QUERYSTD |
| VIDIOC_TRY_FMT | ioctl（dir=R） | type='V' nr=67 size=__u32 | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2770:VIDIOC_TRY_FMT | VIDIOC_TRY_FMT |
| VIDIOC_ENUMAUDIO | ioctl（dir=R） | type='V' nr=67 size=__u32 | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2771:VIDIOC_ENUMAUDIO | VIDIOC_ENUMAUDIO |
| VIDIOC_ENUMAUDOUT | ioctl（dir=R） | type='V' nr=67 size=__u32 | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2772:VIDIOC_ENUMAUDOUT | VIDIOC_ENUMAUDOUT |
| VIDIOC_G_PRIORITY | ioctl（dir=R） | type='V' nr=67 size=__u32 | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2773:VIDIOC_G_PRIORITY | VIDIOC_G_PRIORITY |
| VIDIOC_S_PRIORITY | ioctl（dir=W） | type='V' nr=68 size=__u32 | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2774:VIDIOC_S_PRIORITY | VIDIOC_S_PRIORITY |
| VIDIOC_G_SLICED_VBI_CAP | ioctl（dir=-） | type='V' nr=70 size=0 | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2775:VIDIOC_G_SLICED_VBI_CAP | VIDIOC_G_SLICED_VBI_CAP |
| VIDIOC_LOG_STATUS | ioctl（dir=-） | type='V' nr=70 size=0 | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2776:VIDIOC_LOG_STATUS | VIDIOC_LOG_STATUS |
| VIDIOC_G_EXT_CTRLS | ioctl（dir=R） | type='V' nr=76 size=struct v4l2_enc_idx | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2777:VIDIOC_G_EXT_CTRLS | VIDIOC_G_EXT_CTRLS |
| VIDIOC_S_EXT_CTRLS | ioctl（dir=R） | type='V' nr=76 size=struct v4l2_enc_idx | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2778:VIDIOC_S_EXT_CTRLS | VIDIOC_S_EXT_CTRLS |
| VIDIOC_TRY_EXT_CTRLS | ioctl（dir=R） | type='V' nr=76 size=struct v4l2_enc_idx | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2779:VIDIOC_TRY_EXT_CTRLS | VIDIOC_TRY_EXT_CTRLS |
| VIDIOC_ENUM_FRAMESIZES | ioctl（dir=R） | type='V' nr=76 size=struct v4l2_enc_idx | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2780:VIDIOC_ENUM_FRAMESIZES | VIDIOC_ENUM_FRAMESIZES |
| VIDIOC_ENUM_FRAMEINTERVALS | ioctl（dir=R） | type='V' nr=76 size=struct v4l2_enc_idx | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2781:VIDIOC_ENUM_FRAMEINTERVALS | VIDIOC_ENUM_FRAMEINTERVALS |
| VIDIOC_G_ENC_INDEX | ioctl（dir=R） | type='V' nr=76 size=struct v4l2_enc_idx | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2782:VIDIOC_G_ENC_INDEX | VIDIOC_G_ENC_INDEX |
| VIDIOC_ENCODER_CMD | ioctl（dir=W） | type='V' nr=79 size=struct v4l2_dbg_register | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2783:VIDIOC_ENCODER_CMD | VIDIOC_ENCODER_CMD |
| VIDIOC_TRY_ENCODER_CMD | ioctl（dir=W） | type='V' nr=79 size=struct v4l2_dbg_register | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2784:VIDIOC_TRY_ENCODER_CMD | VIDIOC_TRY_ENCODER_CMD |
| VIDIOC_DBG_S_REGISTER | ioctl（dir=W） | type='V' nr=79 size=struct v4l2_dbg_register | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2791:VIDIOC_DBG_S_REGISTER | VIDIOC_DBG_S_REGISTER |
| VIDIOC_DBG_G_REGISTER | ioctl（dir=W） | type='V' nr=82 size=struct v4l2_hw_freq_seek | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2792:VIDIOC_DBG_G_REGISTER | VIDIOC_DBG_G_REGISTER |
| VIDIOC_S_HW_FREQ_SEEK | ioctl（dir=W） | type='V' nr=82 size=struct v4l2_hw_freq_seek | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2794:VIDIOC_S_HW_FREQ_SEEK | VIDIOC_S_HW_FREQ_SEEK |
| VIDIOC_S_DV_TIMINGS | ioctl（dir=R） | type='V' nr=89 size=struct v4l2_event | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2795:VIDIOC_S_DV_TIMINGS | VIDIOC_S_DV_TIMINGS |
| VIDIOC_G_DV_TIMINGS | ioctl（dir=R） | type='V' nr=89 size=struct v4l2_event | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2796:VIDIOC_G_DV_TIMINGS | VIDIOC_G_DV_TIMINGS |
| VIDIOC_DQEVENT | ioctl（dir=R） | type='V' nr=89 size=struct v4l2_event | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2797:VIDIOC_DQEVENT | VIDIOC_DQEVENT |
| VIDIOC_SUBSCRIBE_EVENT | ioctl（dir=W） | type='V' nr=90 size=struct v4l2_event_subscription | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2798:VIDIOC_SUBSCRIBE_EVENT | VIDIOC_SUBSCRIBE_EVENT |
| VIDIOC_UNSUBSCRIBE_EVENT | ioctl（dir=W） | type='V' nr=91 size=struct v4l2_event_subscription | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2799:VIDIOC_UNSUBSCRIBE_EVENT | VIDIOC_UNSUBSCRIBE_EVENT |
| VIDIOC_G_SELECTION | ioctl（dir=R） | type='V' nr=99 size=struct v4l2_dv_timings | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2802:VIDIOC_G_SELECTION | VIDIOC_G_SELECTION |
| VIDIOC_S_SELECTION | ioctl（dir=R） | type='V' nr=99 size=struct v4l2_dv_timings | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2803:VIDIOC_S_SELECTION | VIDIOC_S_SELECTION |
| VIDIOC_DECODER_CMD | ioctl（dir=R） | type='V' nr=99 size=struct v4l2_dv_timings | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2804:VIDIOC_DECODER_CMD | VIDIOC_DECODER_CMD |
| VIDIOC_TRY_DECODER_CMD | ioctl（dir=R） | type='V' nr=99 size=struct v4l2_dv_timings | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2805:VIDIOC_TRY_DECODER_CMD | VIDIOC_TRY_DECODER_CMD |
| VIDIOC_ENUM_DV_TIMINGS | ioctl（dir=R） | type='V' nr=99 size=struct v4l2_dv_timings | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2806:VIDIOC_ENUM_DV_TIMINGS | VIDIOC_ENUM_DV_TIMINGS |
| VIDIOC_QUERY_DV_TIMINGS | ioctl（dir=R） | type='V' nr=99 size=struct v4l2_dv_timings | include/uapi/linux/videodev2.h | AI 可经 ioctl 控制该设备 | 2807:VIDIOC_QUERY_DV_TIMINGS | VIDIOC_QUERY_DV_TIMINGS |
| IOCTL_VM_SOCKETS_GET_LOCAL_CID | ioctl（dir=-） | type=7 nr=0xb9 size=0 | include/uapi/linux/vm_sockets.h | AI 可经 ioctl 控制该设备 | 196:IOCTL_VM_SOCKETS_GET_LOCAL_CID | IOCTL_VM_SOCKETS_GET_LOCAL_CID |
| VT_SETACTIVATE | ioctl（dir=R） | type='V' nr=0x10 size=struct vt_consizecsrpos | include/uapi/linux/vt.h | AI 可经 ioctl 控制该设备 | 87:VT_SETACTIVATE | VT_SETACTIVATE |
| VT_GETCONSIZECSRPOS | ioctl（dir=R） | type='V' nr=0x10 size=struct vt_consizecsrpos | include/uapi/linux/vt.h | AI 可经 ioctl 控制该设备 | 96:VT_GETCONSIZECSRPOS | VT_GETCONSIZECSRPOS |
| _UAPI_LINUX_WATCHDOG_H | ioctl（dir=R） | type=WATCHDOG_IOCTL_BASE nr=0 size=struct watchdog_info | include/uapi/linux/watchdog.h | AI 可经 ioctl 控制该设备 | 11:_UAPI_LINUX_WATCHDOG_H | _UAPI_LINUX_WATCHDOG_H |
| WATCHDOG_IOCTL_BASE | ioctl（dir=R） | type=WATCHDOG_IOCTL_BASE nr=0 size=struct watchdog_info | include/uapi/linux/watchdog.h | AI 可经 ioctl 控制该设备 | 16:WATCHDOG_IOCTL_BASE | WATCHDOG_IOCTL_BASE |
| WDIOC_GETSUPPORT | ioctl（dir=R） | type=WATCHDOG_IOCTL_BASE nr=0 size=struct watchdog_info | include/uapi/linux/watchdog.h | AI 可经 ioctl 控制该设备 | 24:WDIOC_GETSUPPORT | WDIOC_GETSUPPORT |
| WDIOC_GETSTATUS | ioctl（dir=R） | type=WATCHDOG_IOCTL_BASE nr=1 size=int | include/uapi/linux/watchdog.h | AI 可经 ioctl 控制该设备 | 25:WDIOC_GETSTATUS | WDIOC_GETSTATUS |
| WDIOC_GETBOOTSTATUS | ioctl（dir=R） | type=WATCHDOG_IOCTL_BASE nr=2 size=int | include/uapi/linux/watchdog.h | AI 可经 ioctl 控制该设备 | 26:WDIOC_GETBOOTSTATUS | WDIOC_GETBOOTSTATUS |
| WDIOC_GETTEMP | ioctl（dir=R） | type=WATCHDOG_IOCTL_BASE nr=3 size=int | include/uapi/linux/watchdog.h | AI 可经 ioctl 控制该设备 | 27:WDIOC_GETTEMP | WDIOC_GETTEMP |
| WDIOC_SETOPTIONS | ioctl（dir=R） | type=WATCHDOG_IOCTL_BASE nr=4 size=int | include/uapi/linux/watchdog.h | AI 可经 ioctl 控制该设备 | 28:WDIOC_SETOPTIONS | WDIOC_SETOPTIONS |
| WDIOC_KEEPALIVE | ioctl（dir=R） | type=WATCHDOG_IOCTL_BASE nr=5 size=int | include/uapi/linux/watchdog.h | AI 可经 ioctl 控制该设备 | 29:WDIOC_KEEPALIVE | WDIOC_KEEPALIVE |
| WDIOC_SETTIMEOUT | ioctl（dir=R） | type=WATCHDOG_IOCTL_BASE nr=7 size=int | include/uapi/linux/watchdog.h | AI 可经 ioctl 控制该设备 | 30:WDIOC_SETTIMEOUT | WDIOC_SETTIMEOUT |
| WDIOC_GETTIMEOUT | ioctl（dir=R） | type=WATCHDOG_IOCTL_BASE nr=7 size=int | include/uapi/linux/watchdog.h | AI 可经 ioctl 控制该设备 | 31:WDIOC_GETTIMEOUT | WDIOC_GETTIMEOUT |
| WDIOC_SETPRETIMEOUT | ioctl（dir=R） | type=WATCHDOG_IOCTL_BASE nr=9 size=int | include/uapi/linux/watchdog.h | AI 可经 ioctl 控制该设备 | 32:WDIOC_SETPRETIMEOUT | WDIOC_SETPRETIMEOUT |
| WDIOC_GETPRETIMEOUT | ioctl（dir=R） | type=WATCHDOG_IOCTL_BASE nr=9 size=int | include/uapi/linux/watchdog.h | AI 可经 ioctl 控制该设备 | 33:WDIOC_GETPRETIMEOUT | WDIOC_GETPRETIMEOUT |
| WDIOC_GETTIMELEFT | ioctl（dir=R） | type=WATCHDOG_IOCTL_BASE nr=10 size=int | include/uapi/linux/watchdog.h | AI 可经 ioctl 控制该设备 | 34:WDIOC_GETTIMELEFT | WDIOC_GETTIMELEFT |
| _UAPI_LINUX_WATCH_QUEUE_H | ioctl（dir=-） | type='W' nr=0x60 size=0 | include/uapi/linux/watch_queue.h | AI 可经 ioctl 控制该设备 | 3:_UAPI_LINUX_WATCH_QUEUE_H | _UAPI_LINUX_WATCH_QUEUE_H |
| O_NOTIFICATION_PIPE | ioctl（dir=-） | type='W' nr=0x60 size=0 | include/uapi/linux/watch_queue.h | AI 可经 ioctl 控制该设备 | 9:O_NOTIFICATION_PIPE | O_NOTIFICATION_PIPE |
| IOC_WATCH_QUEUE_SET_SIZE | ioctl（dir=-） | type='W' nr=0x60 size=0 | include/uapi/linux/watch_queue.h | AI 可经 ioctl 控制该设备 | 11:IOC_WATCH_QUEUE_SET_SIZE | IOC_WATCH_QUEUE_SET_SIZE |
| IOC_WATCH_QUEUE_SET_FILTER | ioctl（dir=-） | type='W' nr=0x61 size=0 | include/uapi/linux/watch_queue.h | AI 可经 ioctl 控制该设备 | 12:IOC_WATCH_QUEUE_SET_FILTER | IOC_WATCH_QUEUE_SET_FILTER |
| AUDIO_CAP_DTS | ioctl（dir=-） | type='o' nr=1 size=0 | include/uapi/linux/dvb/audio.h | AI 可经 ioctl 控制该设备 | 58:AUDIO_CAP_DTS | AUDIO_CAP_DTS |
| AUDIO_CAP_LPCM | ioctl（dir=-） | type='o' nr=1 size=0 | include/uapi/linux/dvb/audio.h | AI 可经 ioctl 控制该设备 | 59:AUDIO_CAP_LPCM | AUDIO_CAP_LPCM |
| AUDIO_CAP_MP1 | ioctl（dir=-） | type='o' nr=1 size=0 | include/uapi/linux/dvb/audio.h | AI 可经 ioctl 控制该设备 | 60:AUDIO_CAP_MP1 | AUDIO_CAP_MP1 |
| AUDIO_CAP_MP2 | ioctl（dir=-） | type='o' nr=1 size=0 | include/uapi/linux/dvb/audio.h | AI 可经 ioctl 控制该设备 | 61:AUDIO_CAP_MP2 | AUDIO_CAP_MP2 |
| AUDIO_CAP_MP3 | ioctl（dir=-） | type='o' nr=1 size=0 | include/uapi/linux/dvb/audio.h | AI 可经 ioctl 控制该设备 | 62:AUDIO_CAP_MP3 | AUDIO_CAP_MP3 |
| AUDIO_CAP_AAC | ioctl（dir=-） | type='o' nr=1 size=0 | include/uapi/linux/dvb/audio.h | AI 可经 ioctl 控制该设备 | 63:AUDIO_CAP_AAC | AUDIO_CAP_AAC |
| AUDIO_CAP_OGG | ioctl（dir=-） | type='o' nr=1 size=0 | include/uapi/linux/dvb/audio.h | AI 可经 ioctl 控制该设备 | 64:AUDIO_CAP_OGG | AUDIO_CAP_OGG |
| AUDIO_CAP_SDDS | ioctl（dir=-） | type='o' nr=1 size=0 | include/uapi/linux/dvb/audio.h | AI 可经 ioctl 控制该设备 | 65:AUDIO_CAP_SDDS | AUDIO_CAP_SDDS |
| AUDIO_CAP_AC3 | ioctl（dir=-） | type='o' nr=1 size=0 | include/uapi/linux/dvb/audio.h | AI 可经 ioctl 控制该设备 | 66:AUDIO_CAP_AC3 | AUDIO_CAP_AC3 |
| AUDIO_STOP | ioctl（dir=-） | type='o' nr=1 size=0 | include/uapi/linux/dvb/audio.h | AI 可经 ioctl 控制该设备 | 68:AUDIO_STOP | AUDIO_STOP |
| AUDIO_PLAY | ioctl（dir=-） | type='o' nr=2 size=0 | include/uapi/linux/dvb/audio.h | AI 可经 ioctl 控制该设备 | 69:AUDIO_PLAY | AUDIO_PLAY |
| AUDIO_PAUSE | ioctl（dir=-） | type='o' nr=3 size=0 | include/uapi/linux/dvb/audio.h | AI 可经 ioctl 控制该设备 | 70:AUDIO_PAUSE | AUDIO_PAUSE |
| AUDIO_CONTINUE | ioctl（dir=-） | type='o' nr=4 size=0 | include/uapi/linux/dvb/audio.h | AI 可经 ioctl 控制该设备 | 71:AUDIO_CONTINUE | AUDIO_CONTINUE |
| AUDIO_SELECT_SOURCE | ioctl（dir=-） | type='o' nr=5 size=0 | include/uapi/linux/dvb/audio.h | AI 可经 ioctl 控制该设备 | 72:AUDIO_SELECT_SOURCE | AUDIO_SELECT_SOURCE |
| AUDIO_SET_MUTE | ioctl（dir=-） | type='o' nr=6 size=0 | include/uapi/linux/dvb/audio.h | AI 可经 ioctl 控制该设备 | 73:AUDIO_SET_MUTE | AUDIO_SET_MUTE |
| AUDIO_SET_AV_SYNC | ioctl（dir=-） | type='o' nr=7 size=0 | include/uapi/linux/dvb/audio.h | AI 可经 ioctl 控制该设备 | 74:AUDIO_SET_AV_SYNC | AUDIO_SET_AV_SYNC |
| AUDIO_SET_BYPASS_MODE | ioctl（dir=-） | type='o' nr=8 size=0 | include/uapi/linux/dvb/audio.h | AI 可经 ioctl 控制该设备 | 75:AUDIO_SET_BYPASS_MODE | AUDIO_SET_BYPASS_MODE |
| AUDIO_CHANNEL_SELECT | ioctl（dir=-） | type='o' nr=9 size=0 | include/uapi/linux/dvb/audio.h | AI 可经 ioctl 控制该设备 | 76:AUDIO_CHANNEL_SELECT | AUDIO_CHANNEL_SELECT |
| AUDIO_GET_STATUS | ioctl（dir=R） | type='o' nr=10 size=audio_status_t | include/uapi/linux/dvb/audio.h | AI 可经 ioctl 控制该设备 | 77:AUDIO_GET_STATUS | AUDIO_GET_STATUS |
| AUDIO_GET_CAPABILITIES | ioctl（dir=R） | type='o' nr=11 size=unsigned int | include/uapi/linux/dvb/audio.h | AI 可经 ioctl 控制该设备 | 79:AUDIO_GET_CAPABILITIES | AUDIO_GET_CAPABILITIES |
| AUDIO_CLEAR_BUFFER | ioctl（dir=-） | type='o' nr=12 size=0 | include/uapi/linux/dvb/audio.h | AI 可经 ioctl 控制该设备 | 80:AUDIO_CLEAR_BUFFER | AUDIO_CLEAR_BUFFER |
| AUDIO_SET_ID | ioctl（dir=-） | type='o' nr=13 size=0 | include/uapi/linux/dvb/audio.h | AI 可经 ioctl 控制该设备 | 81:AUDIO_SET_ID | AUDIO_SET_ID |
| AUDIO_SET_MIXER | ioctl（dir=W） | type='o' nr=14 size=audio_mixer_t | include/uapi/linux/dvb/audio.h | AI 可经 ioctl 控制该设备 | 82:AUDIO_SET_MIXER | AUDIO_SET_MIXER |
| AUDIO_SET_STREAMTYPE | ioctl（dir=-） | type='o' nr=15 size=0 | include/uapi/linux/dvb/audio.h | AI 可经 ioctl 控制该设备 | 83:AUDIO_SET_STREAMTYPE | AUDIO_SET_STREAMTYPE |
| AUDIO_BILINGUAL_CHANNEL_SELECT | ioctl（dir=-） | type='o' nr=20 size=0 | include/uapi/linux/dvb/audio.h | AI 可经 ioctl 控制该设备 | 84:AUDIO_BILINGUAL_CHANNEL_SELECT | AUDIO_BILINGUAL_CHANNEL_SELECT |
| CA_RESET | ioctl（dir=-） | type='o' nr=128 size=0 | include/uapi/linux/dvb/ca.h | AI 可经 ioctl 控制该设备 | 120:CA_RESET | CA_RESET |
| CA_GET_CAP | ioctl（dir=R） | type='o' nr=129 size=struct ca_caps | include/uapi/linux/dvb/ca.h | AI 可经 ioctl 控制该设备 | 121:CA_GET_CAP | CA_GET_CAP |
| CA_GET_SLOT_INFO | ioctl（dir=R） | type='o' nr=130 size=struct ca_slot_info | include/uapi/linux/dvb/ca.h | AI 可经 ioctl 控制该设备 | 122:CA_GET_SLOT_INFO | CA_GET_SLOT_INFO |
| CA_GET_DESCR_INFO | ioctl（dir=R） | type='o' nr=131 size=struct ca_descr_info | include/uapi/linux/dvb/ca.h | AI 可经 ioctl 控制该设备 | 123:CA_GET_DESCR_INFO | CA_GET_DESCR_INFO |
| CA_GET_MSG | ioctl（dir=R） | type='o' nr=132 size=struct ca_msg | include/uapi/linux/dvb/ca.h | AI 可经 ioctl 控制该设备 | 124:CA_GET_MSG | CA_GET_MSG |
| CA_SEND_MSG | ioctl（dir=W） | type='o' nr=133 size=struct ca_msg | include/uapi/linux/dvb/ca.h | AI 可经 ioctl 控制该设备 | 125:CA_SEND_MSG | CA_SEND_MSG |
| CA_SET_DESCR | ioctl（dir=W） | type='o' nr=134 size=struct ca_descr | include/uapi/linux/dvb/ca.h | AI 可经 ioctl 控制该设备 | 126:CA_SET_DESCR | CA_SET_DESCR |
| DMX_START | ioctl（dir=-） | type='o' nr=41 size=0 | include/uapi/linux/dvb/dmx.h | AI 可经 ioctl 控制该设备 | 289:DMX_START | DMX_START |
| DMX_STOP | ioctl（dir=-） | type='o' nr=42 size=0 | include/uapi/linux/dvb/dmx.h | AI 可经 ioctl 控制该设备 | 290:DMX_STOP | DMX_STOP |
| DMX_SET_FILTER | ioctl（dir=W） | type='o' nr=43 size=struct dmx_sct_filter_params | include/uapi/linux/dvb/dmx.h | AI 可经 ioctl 控制该设备 | 291:DMX_SET_FILTER | DMX_SET_FILTER |
| DMX_SET_PES_FILTER | ioctl（dir=W） | type='o' nr=44 size=struct dmx_pes_filter_params | include/uapi/linux/dvb/dmx.h | AI 可经 ioctl 控制该设备 | 292:DMX_SET_PES_FILTER | DMX_SET_PES_FILTER |
| DMX_SET_BUFFER_SIZE | ioctl（dir=-） | type='o' nr=45 size=0 | include/uapi/linux/dvb/dmx.h | AI 可经 ioctl 控制该设备 | 293:DMX_SET_BUFFER_SIZE | DMX_SET_BUFFER_SIZE |
| DMX_GET_PES_PIDS | ioctl（dir=R） | type='o' nr=47 size=__u16[5] | include/uapi/linux/dvb/dmx.h | AI 可经 ioctl 控制该设备 | 294:DMX_GET_PES_PIDS | DMX_GET_PES_PIDS |
| DMX_GET_STC | ioctl（dir=W） | type='o' nr=51 size=__u16 | include/uapi/linux/dvb/dmx.h | AI 可经 ioctl 控制该设备 | 295:DMX_GET_STC | DMX_GET_STC |
| DMX_ADD_PID | ioctl（dir=W） | type='o' nr=51 size=__u16 | include/uapi/linux/dvb/dmx.h | AI 可经 ioctl 控制该设备 | 296:DMX_ADD_PID | DMX_ADD_PID |
| DMX_REMOVE_PID | ioctl（dir=W） | type='o' nr=52 size=__u16 | include/uapi/linux/dvb/dmx.h | AI 可经 ioctl 控制该设备 | 297:DMX_REMOVE_PID | DMX_REMOVE_PID |
| FE_TUNE_MODE_ONESHOT | ioctl（dir=R） | type='o' nr=61 size=struct dvb_frontend_info | include/uapi/linux/dvb/frontend.h | AI 可经 ioctl 控制该设备 | 933:FE_TUNE_MODE_ONESHOT | FE_TUNE_MODE_ONESHOT |
| FE_GET_INFO | ioctl（dir=R） | type='o' nr=61 size=struct dvb_frontend_info | include/uapi/linux/dvb/frontend.h | AI 可经 ioctl 控制该设备 | 937:FE_GET_INFO | FE_GET_INFO |
| FE_DISEQC_RESET_OVERLOAD | ioctl（dir=-） | type='o' nr=62 size=0 | include/uapi/linux/dvb/frontend.h | AI 可经 ioctl 控制该设备 | 939:FE_DISEQC_RESET_OVERLOAD | FE_DISEQC_RESET_OVERLOAD |
| FE_DISEQC_SEND_MASTER_CMD | ioctl（dir=W） | type='o' nr=63 size=struct dvb_diseqc_master_cmd | include/uapi/linux/dvb/frontend.h | AI 可经 ioctl 控制该设备 | 940:FE_DISEQC_SEND_MASTER_CMD | FE_DISEQC_SEND_MASTER_CMD |
| FE_DISEQC_RECV_SLAVE_REPLY | ioctl（dir=R） | type='o' nr=64 size=struct dvb_diseqc_slave_reply | include/uapi/linux/dvb/frontend.h | AI 可经 ioctl 控制该设备 | 941:FE_DISEQC_RECV_SLAVE_REPLY | FE_DISEQC_RECV_SLAVE_REPLY |
| FE_DISEQC_SEND_BURST | ioctl（dir=-） | type='o' nr=65 size=0 | include/uapi/linux/dvb/frontend.h | AI 可经 ioctl 控制该设备 | 942:FE_DISEQC_SEND_BURST | FE_DISEQC_SEND_BURST |
| FE_SET_TONE | ioctl（dir=-） | type='o' nr=66 size=0 | include/uapi/linux/dvb/frontend.h | AI 可经 ioctl 控制该设备 | 944:FE_SET_TONE | FE_SET_TONE |
| FE_SET_VOLTAGE | ioctl（dir=-） | type='o' nr=67 size=0 | include/uapi/linux/dvb/frontend.h | AI 可经 ioctl 控制该设备 | 945:FE_SET_VOLTAGE | FE_SET_VOLTAGE |
| FE_ENABLE_HIGH_LNB_VOLTAGE | ioctl（dir=-） | type='o' nr=68 size=0 | include/uapi/linux/dvb/frontend.h | AI 可经 ioctl 控制该设备 | 946:FE_ENABLE_HIGH_LNB_VOLTAGE | FE_ENABLE_HIGH_LNB_VOLTAGE |
| FE_READ_STATUS | ioctl（dir=R） | type='o' nr=69 size=fe_status_t | include/uapi/linux/dvb/frontend.h | AI 可经 ioctl 控制该设备 | 948:FE_READ_STATUS | FE_READ_STATUS |
| FE_READ_BER | ioctl（dir=R） | type='o' nr=70 size=__u32 | include/uapi/linux/dvb/frontend.h | AI 可经 ioctl 控制该设备 | 949:FE_READ_BER | FE_READ_BER |
| FE_READ_SIGNAL_STRENGTH | ioctl（dir=R） | type='o' nr=71 size=__u16 | include/uapi/linux/dvb/frontend.h | AI 可经 ioctl 控制该设备 | 950:FE_READ_SIGNAL_STRENGTH | FE_READ_SIGNAL_STRENGTH |
| FE_READ_SNR | ioctl（dir=R） | type='o' nr=72 size=__u16 | include/uapi/linux/dvb/frontend.h | AI 可经 ioctl 控制该设备 | 951:FE_READ_SNR | FE_READ_SNR |
| FE_READ_UNCORRECTED_BLOCKS | ioctl（dir=R） | type='o' nr=73 size=__u32 | include/uapi/linux/dvb/frontend.h | AI 可经 ioctl 控制该设备 | 952:FE_READ_UNCORRECTED_BLOCKS | FE_READ_UNCORRECTED_BLOCKS |
| FE_SET_FRONTEND_TUNE_MODE | ioctl（dir=-） | type='o' nr=81 size=0 | include/uapi/linux/dvb/frontend.h | AI 可经 ioctl 控制该设备 | 954:FE_SET_FRONTEND_TUNE_MODE | FE_SET_FRONTEND_TUNE_MODE |
| FE_GET_EVENT | ioctl（dir=R） | type='o' nr=78 size=struct dvb_frontend_event | include/uapi/linux/dvb/frontend.h | AI 可经 ioctl 控制该设备 | 955:FE_GET_EVENT | FE_GET_EVENT |
| FE_DISHNETWORK_SEND_LEGACY_CMD | ioctl（dir=-） | type='o' nr=80 size=0 | include/uapi/linux/dvb/frontend.h | AI 可经 ioctl 控制该设备 | 957:FE_DISHNETWORK_SEND_LEGACY_CMD | FE_DISHNETWORK_SEND_LEGACY_CMD |
| FE_SET_PROPERTY | ioctl（dir=W） | type='o' nr=82 size=struct dtv_properties | include/uapi/linux/dvb/frontend.h | AI 可经 ioctl 控制该设备 | 959:FE_SET_PROPERTY | FE_SET_PROPERTY |
| FE_GET_PROPERTY | ioctl（dir=R） | type='o' nr=83 size=struct dtv_properties | include/uapi/linux/dvb/frontend.h | AI 可经 ioctl 控制该设备 | 960:FE_GET_PROPERTY | FE_GET_PROPERTY |
| FE_SET_FRONTEND | ioctl（dir=W） | type='o' nr=76 size=struct dvb_frontend_parameters | include/uapi/linux/dvb/frontend.h | AI 可经 ioctl 控制该设备 | 1055:FE_SET_FRONTEND | FE_SET_FRONTEND |
| FE_GET_FRONTEND | ioctl（dir=R） | type='o' nr=77 size=struct dvb_frontend_parameters | include/uapi/linux/dvb/frontend.h | AI 可经 ioctl 控制该设备 | 1056:FE_GET_FRONTEND | FE_GET_FRONTEND |
| DVB_NET_FEEDTYPE_MPE | ioctl（dir=-） | type='o' nr=53 size=0 | include/uapi/linux/dvb/net.h | AI 可经 ioctl 控制该设备 | 34:DVB_NET_FEEDTYPE_MPE | DVB_NET_FEEDTYPE_MPE |
| DVB_NET_FEEDTYPE_ULE | ioctl（dir=-） | type='o' nr=53 size=0 | include/uapi/linux/dvb/net.h | AI 可经 ioctl 控制该设备 | 35:DVB_NET_FEEDTYPE_ULE | DVB_NET_FEEDTYPE_ULE |
| NET_ADD_IF | ioctl（dir=-） | type='o' nr=53 size=0 | include/uapi/linux/dvb/net.h | AI 可经 ioctl 控制该设备 | 39:NET_ADD_IF | NET_ADD_IF |
| NET_REMOVE_IF | ioctl（dir=-） | type='o' nr=53 size=0 | include/uapi/linux/dvb/net.h | AI 可经 ioctl 控制该设备 | 40:NET_REMOVE_IF | NET_REMOVE_IF |
| OSD_CAP_MEMSIZE | ioctl（dir=W） | type='o' nr=160 size=osd_cmd_t | include/uapi/linux/dvb/osd.h | AI 可经 ioctl 控制该设备 | 158:OSD_CAP_MEMSIZE | OSD_CAP_MEMSIZE |
| OSD_SEND_CMD | ioctl（dir=W） | type='o' nr=160 size=osd_cmd_t | include/uapi/linux/dvb/osd.h | AI 可经 ioctl 控制该设备 | 163:OSD_SEND_CMD | OSD_SEND_CMD |
| OSD_GET_CAPABILITY | ioctl（dir=R） | type='o' nr=161 size=osd_cap_t | include/uapi/linux/dvb/osd.h | AI 可经 ioctl 控制该设备 | 164:OSD_GET_CAPABILITY | OSD_GET_CAPABILITY |
| VIDEO_CAP_SYS | ioctl（dir=-） | type='o' nr=21 size=0 | include/uapi/linux/dvb/video.h | AI 可经 ioctl 控制该设备 | 159:VIDEO_CAP_SYS | VIDEO_CAP_SYS |
| VIDEO_CAP_PROG | ioctl（dir=-） | type='o' nr=21 size=0 | include/uapi/linux/dvb/video.h | AI 可经 ioctl 控制该设备 | 160:VIDEO_CAP_PROG | VIDEO_CAP_PROG |
| VIDEO_CAP_SPU | ioctl（dir=-） | type='o' nr=21 size=0 | include/uapi/linux/dvb/video.h | AI 可经 ioctl 控制该设备 | 163:VIDEO_CAP_SPU | VIDEO_CAP_SPU |
| VIDEO_CAP_NAVI | ioctl（dir=-） | type='o' nr=21 size=0 | include/uapi/linux/dvb/video.h | AI 可经 ioctl 控制该设备 | 164:VIDEO_CAP_NAVI | VIDEO_CAP_NAVI |
| VIDEO_CAP_CSS | ioctl（dir=-） | type='o' nr=21 size=0 | include/uapi/linux/dvb/video.h | AI 可经 ioctl 控制该设备 | 165:VIDEO_CAP_CSS | VIDEO_CAP_CSS |
| VIDEO_STOP | ioctl（dir=-） | type='o' nr=21 size=0 | include/uapi/linux/dvb/video.h | AI 可经 ioctl 控制该设备 | 168:VIDEO_STOP | VIDEO_STOP |
| VIDEO_PLAY | ioctl（dir=-） | type='o' nr=22 size=0 | include/uapi/linux/dvb/video.h | AI 可经 ioctl 控制该设备 | 169:VIDEO_PLAY | VIDEO_PLAY |
| VIDEO_FREEZE | ioctl（dir=-） | type='o' nr=23 size=0 | include/uapi/linux/dvb/video.h | AI 可经 ioctl 控制该设备 | 170:VIDEO_FREEZE | VIDEO_FREEZE |
| VIDEO_CONTINUE | ioctl（dir=-） | type='o' nr=24 size=0 | include/uapi/linux/dvb/video.h | AI 可经 ioctl 控制该设备 | 171:VIDEO_CONTINUE | VIDEO_CONTINUE |
| VIDEO_SELECT_SOURCE | ioctl（dir=-） | type='o' nr=25 size=0 | include/uapi/linux/dvb/video.h | AI 可经 ioctl 控制该设备 | 172:VIDEO_SELECT_SOURCE | VIDEO_SELECT_SOURCE |
| VIDEO_SET_BLANK | ioctl（dir=-） | type='o' nr=26 size=0 | include/uapi/linux/dvb/video.h | AI 可经 ioctl 控制该设备 | 173:VIDEO_SET_BLANK | VIDEO_SET_BLANK |
| VIDEO_GET_STATUS | ioctl（dir=R） | type='o' nr=27 size=struct video_status | include/uapi/linux/dvb/video.h | AI 可经 ioctl 控制该设备 | 174:VIDEO_GET_STATUS | VIDEO_GET_STATUS |
| VIDEO_GET_EVENT | ioctl（dir=R） | type='o' nr=28 size=struct video_event | include/uapi/linux/dvb/video.h | AI 可经 ioctl 控制该设备 | 175:VIDEO_GET_EVENT | VIDEO_GET_EVENT |
| VIDEO_SET_DISPLAY_FORMAT | ioctl（dir=-） | type='o' nr=29 size=0 | include/uapi/linux/dvb/video.h | AI 可经 ioctl 控制该设备 | 176:VIDEO_SET_DISPLAY_FORMAT | VIDEO_SET_DISPLAY_FORMAT |
| VIDEO_STILLPICTURE | ioctl（dir=W） | type='o' nr=30 size=struct video_still_picture | include/uapi/linux/dvb/video.h | AI 可经 ioctl 控制该设备 | 177:VIDEO_STILLPICTURE | VIDEO_STILLPICTURE |
| VIDEO_FAST_FORWARD | ioctl（dir=-） | type='o' nr=31 size=0 | include/uapi/linux/dvb/video.h | AI 可经 ioctl 控制该设备 | 178:VIDEO_FAST_FORWARD | VIDEO_FAST_FORWARD |
| VIDEO_SLOWMOTION | ioctl（dir=-） | type='o' nr=32 size=0 | include/uapi/linux/dvb/video.h | AI 可经 ioctl 控制该设备 | 179:VIDEO_SLOWMOTION | VIDEO_SLOWMOTION |
| VIDEO_GET_CAPABILITIES | ioctl（dir=R） | type='o' nr=33 size=unsigned int | include/uapi/linux/dvb/video.h | AI 可经 ioctl 控制该设备 | 180:VIDEO_GET_CAPABILITIES | VIDEO_GET_CAPABILITIES |
| VIDEO_CLEAR_BUFFER | ioctl（dir=-） | type='o' nr=34 size=0 | include/uapi/linux/dvb/video.h | AI 可经 ioctl 控制该设备 | 181:VIDEO_CLEAR_BUFFER | VIDEO_CLEAR_BUFFER |
| VIDEO_SET_STREAMTYPE | ioctl（dir=-） | type='o' nr=36 size=0 | include/uapi/linux/dvb/video.h | AI 可经 ioctl 控制该设备 | 182:VIDEO_SET_STREAMTYPE | VIDEO_SET_STREAMTYPE |
| VIDEO_SET_FORMAT | ioctl（dir=-） | type='o' nr=37 size=0 | include/uapi/linux/dvb/video.h | AI 可经 ioctl 控制该设备 | 183:VIDEO_SET_FORMAT | VIDEO_SET_FORMAT |
| VIDEO_GET_SIZE | ioctl（dir=R） | type='o' nr=55 size=video_size_t | include/uapi/linux/dvb/video.h | AI 可经 ioctl 控制该设备 | 184:VIDEO_GET_SIZE | VIDEO_GET_SIZE |
| VIDEO_GET_PTS | ioctl（dir=R） | type='o' nr=57 size=__u64 | include/uapi/linux/dvb/video.h | AI 可经 ioctl 控制该设备 | 197:VIDEO_GET_PTS | VIDEO_GET_PTS |
| VIDEO_GET_FRAME_COUNT | ioctl（dir=R） | type='o' nr=58 size=__u64 | include/uapi/linux/dvb/video.h | AI 可经 ioctl 控制该设备 | 200:VIDEO_GET_FRAME_COUNT | VIDEO_GET_FRAME_COUNT |
| GENWQE_IOC_CODE | ioctl（dir=R） | type=GENWQE_IOC_CODE nr=30 size=struct genwqe_reg_io | include/uapi/linux/genwqe/genwqe_card.h | AI 可经 ioctl 控制该设备 | 442:GENWQE_IOC_CODE | GENWQE_IOC_CODE |
| GENWQE_READ_REG64 | ioctl（dir=R） | type=GENWQE_IOC_CODE nr=30 size=struct genwqe_reg_io | include/uapi/linux/genwqe/genwqe_card.h | AI 可经 ioctl 控制该设备 | 445:GENWQE_READ_REG64 | GENWQE_READ_REG64 |
| GENWQE_WRITE_REG64 | ioctl（dir=W） | type=GENWQE_IOC_CODE nr=31 size=struct genwqe_reg_io | include/uapi/linux/genwqe/genwqe_card.h | AI 可经 ioctl 控制该设备 | 446:GENWQE_WRITE_REG64 | GENWQE_WRITE_REG64 |
| GENWQE_READ_REG32 | ioctl（dir=R） | type=GENWQE_IOC_CODE nr=32 size=struct genwqe_reg_io | include/uapi/linux/genwqe/genwqe_card.h | AI 可经 ioctl 控制该设备 | 447:GENWQE_READ_REG32 | GENWQE_READ_REG32 |
| GENWQE_WRITE_REG32 | ioctl（dir=W） | type=GENWQE_IOC_CODE nr=33 size=struct genwqe_reg_io | include/uapi/linux/genwqe/genwqe_card.h | AI 可经 ioctl 控制该设备 | 448:GENWQE_WRITE_REG32 | GENWQE_WRITE_REG32 |
| GENWQE_READ_REG16 | ioctl（dir=R） | type=GENWQE_IOC_CODE nr=34 size=struct genwqe_reg_io | include/uapi/linux/genwqe/genwqe_card.h | AI 可经 ioctl 控制该设备 | 449:GENWQE_READ_REG16 | GENWQE_READ_REG16 |
| GENWQE_WRITE_REG16 | ioctl（dir=W） | type=GENWQE_IOC_CODE nr=35 size=struct genwqe_reg_io | include/uapi/linux/genwqe/genwqe_card.h | AI 可经 ioctl 控制该设备 | 450:GENWQE_WRITE_REG16 | GENWQE_WRITE_REG16 |
| GENWQE_GET_CARD_STATE | ioctl（dir=R） | type=GENWQE_IOC_CODE nr=36 size=enum genwqe_card_state | include/uapi/linux/genwqe/genwqe_card.h | AI 可经 ioctl 控制该设备 | 452:GENWQE_GET_CARD_STATE | GENWQE_GET_CARD_STATE |
| CS_IO_MAGIC | ioctl（dir=W） | type=num nr=dtype size=0 | include/uapi/linux/hsi/cs-protocol.h | AI 可经 ioctl 控制该设备 | 94:CS_IO_MAGIC | CS_IO_MAGIC |
| CS_GET_STATE | ioctl（dir=R） | type=21 nr=unsigned int size=0 | include/uapi/linux/hsi/cs-protocol.h | AI 可经 ioctl 控制该设备 | 101:CS_GET_STATE | CS_GET_STATE |
| CS_SET_WAKELINE | ioctl（dir=W） | type=23 nr=unsigned int size=0 | include/uapi/linux/hsi/cs-protocol.h | AI 可经 ioctl 控制该设备 | 102:CS_SET_WAKELINE | CS_SET_WAKELINE |
| CS_GET_IF_VERSION | ioctl（dir=R） | type=30 nr=unsigned int size=0 | include/uapi/linux/hsi/cs-protocol.h | AI 可经 ioctl 控制该设备 | 103:CS_GET_IF_VERSION | CS_GET_IF_VERSION |
| CS_CONFIG_BUFS | ioctl（dir=W） | type=31 nr=struct cs_buffer_config size=0 | include/uapi/linux/hsi/cs-protocol.h | AI 可经 ioctl 控制该设备 | 104:CS_CONFIG_BUFS | CS_CONFIG_BUFS |
| __HSI_CHAR_H | ioctl（dir=W） | type=num nr=dtype size=0 | include/uapi/linux/hsi/hsi_char.h | AI 可经 ioctl 控制该设备 | 11:__HSI_CHAR_H | __HSI_CHAR_H |
| HSI_CHAR_MAGIC | ioctl（dir=W） | type=num nr=dtype size=0 | include/uapi/linux/hsi/hsi_char.h | AI 可经 ioctl 控制该设备 | 15:HSI_CHAR_MAGIC | HSI_CHAR_MAGIC |
| HSC_SET_RX | ioctl（dir=W） | type=19 nr=struct hsc_rx_config size=0 | include/uapi/linux/hsi/hsi_char.h | AI 可经 ioctl 控制该设备 | 24:HSC_SET_RX | HSC_SET_RX |
| HSC_GET_RX | ioctl（dir=W） | type=20 nr=struct hsc_rx_config size=0 | include/uapi/linux/hsi/hsi_char.h | AI 可经 ioctl 控制该设备 | 25:HSC_GET_RX | HSC_GET_RX |
| HSC_SET_TX | ioctl（dir=W） | type=21 nr=struct hsc_tx_config size=0 | include/uapi/linux/hsi/hsi_char.h | AI 可经 ioctl 控制该设备 | 26:HSC_SET_TX | HSC_SET_TX |
| HSC_GET_TX | ioctl（dir=W） | type=22 nr=struct hsc_tx_config size=0 | include/uapi/linux/hsi/hsi_char.h | AI 可经 ioctl 控制该设备 | 27:HSC_GET_TX | HSC_GET_TX |
| IIO_BUFFER_GET_FD_IOCTL | ioctl（dir=W） | type='i' nr=0x92 size=int | include/uapi/linux/iio/buffer.h | AI 可经 ioctl 控制该设备 | 27:IIO_BUFFER_GET_FD_IOCTL | IIO_BUFFER_GET_FD_IOCTL |
| IIO_BUFFER_DMABUF_ATTACH_IOCTL | ioctl（dir=W） | type='i' nr=0x92 size=int | include/uapi/linux/iio/buffer.h | AI 可经 ioctl 控制该设备 | 28:IIO_BUFFER_DMABUF_ATTACH_IOCTL | IIO_BUFFER_DMABUF_ATTACH_IOCTL |
| IIO_BUFFER_DMABUF_DETACH_IOCTL | ioctl（dir=W） | type='i' nr=0x93 size=int | include/uapi/linux/iio/buffer.h | AI 可经 ioctl 控制该设备 | 29:IIO_BUFFER_DMABUF_DETACH_IOCTL | IIO_BUFFER_DMABUF_DETACH_IOCTL |
| IIO_BUFFER_DMABUF_ENQUEUE_IOCTL | ioctl（dir=W） | type='i' nr=0x94 size=struct iio_dmabuf | include/uapi/linux/iio/buffer.h | AI 可经 ioctl 控制该设备 | 30:IIO_BUFFER_DMABUF_ENQUEUE_IOCTL | IIO_BUFFER_DMABUF_ENQUEUE_IOCTL |
| _UAPI_IIO_EVENTS_H_ | ioctl（dir=R） | type='i' nr=0x90 size=int | include/uapi/linux/iio/events.h | AI 可经 ioctl 控制该设备 | 11:_UAPI_IIO_EVENTS_H_ | _UAPI_IIO_EVENTS_H_ |
| IIO_GET_EVENT_FD_IOCTL | ioctl（dir=R） | type='i' nr=0x90 size=int | include/uapi/linux/iio/events.h | AI 可经 ioctl 控制该设备 | 27:IIO_GET_EVENT_FD_IOCTL | IIO_GET_EVENT_FD_IOCTL |
| VK_IMAGE_TYPE_BOOT1 | ioctl（dir=W） | type=VK_MAGIC nr=0x2 size=struct vk_image | include/uapi/linux/misc/bcm_vk.h | AI 可经 ioctl 控制该设备 | 16:VK_IMAGE_TYPE_BOOT1 | VK_IMAGE_TYPE_BOOT1 |
| VK_IMAGE_TYPE_BOOT2 | ioctl（dir=W） | type=VK_MAGIC nr=0x2 size=struct vk_image | include/uapi/linux/misc/bcm_vk.h | AI 可经 ioctl 控制该设备 | 17:VK_IMAGE_TYPE_BOOT2 | VK_IMAGE_TYPE_BOOT2 |
| VK_MAGIC | ioctl（dir=W） | type=VK_MAGIC nr=0x2 size=struct vk_image | include/uapi/linux/misc/bcm_vk.h | AI 可经 ioctl 控制该设备 | 26:VK_MAGIC | VK_MAGIC |
| VK_IOCTL_LOAD_IMAGE | ioctl（dir=W） | type=VK_MAGIC nr=0x2 size=struct vk_image | include/uapi/linux/misc/bcm_vk.h | AI 可经 ioctl 控制该设备 | 29:VK_IOCTL_LOAD_IMAGE | VK_IOCTL_LOAD_IMAGE |
| VK_IOCTL_RESET | ioctl（dir=W） | type=VK_MAGIC nr=0x4 size=struct vk_reset | include/uapi/linux/misc/bcm_vk.h | AI 可经 ioctl 控制该设备 | 32:VK_IOCTL_RESET | VK_IOCTL_RESET |
| SPI_IOC_RD_MODE | ioctl（dir=R） | type=SPI_IOC_MAGIC nr=1 size=__u8 | include/uapi/linux/spi/spidev.h | AI 可经 ioctl 控制该设备 | 102:SPI_IOC_RD_MODE | SPI_IOC_RD_MODE |
| SPI_IOC_WR_MODE | ioctl（dir=W） | type=SPI_IOC_MAGIC nr=1 size=__u8 | include/uapi/linux/spi/spidev.h | AI 可经 ioctl 控制该设备 | 103:SPI_IOC_WR_MODE | SPI_IOC_WR_MODE |
| SPI_IOC_RD_LSB_FIRST | ioctl（dir=R） | type=SPI_IOC_MAGIC nr=2 size=__u8 | include/uapi/linux/spi/spidev.h | AI 可经 ioctl 控制该设备 | 106:SPI_IOC_RD_LSB_FIRST | SPI_IOC_RD_LSB_FIRST |
| SPI_IOC_WR_LSB_FIRST | ioctl（dir=W） | type=SPI_IOC_MAGIC nr=2 size=__u8 | include/uapi/linux/spi/spidev.h | AI 可经 ioctl 控制该设备 | 107:SPI_IOC_WR_LSB_FIRST | SPI_IOC_WR_LSB_FIRST |
| SPI_IOC_RD_BITS_PER_WORD | ioctl（dir=R） | type=SPI_IOC_MAGIC nr=3 size=__u8 | include/uapi/linux/spi/spidev.h | AI 可经 ioctl 控制该设备 | 110:SPI_IOC_RD_BITS_PER_WORD | SPI_IOC_RD_BITS_PER_WORD |
| SPI_IOC_WR_BITS_PER_WORD | ioctl（dir=W） | type=SPI_IOC_MAGIC nr=3 size=__u8 | include/uapi/linux/spi/spidev.h | AI 可经 ioctl 控制该设备 | 111:SPI_IOC_WR_BITS_PER_WORD | SPI_IOC_WR_BITS_PER_WORD |
| SPI_IOC_RD_MAX_SPEED_HZ | ioctl（dir=R） | type=SPI_IOC_MAGIC nr=4 size=__u32 | include/uapi/linux/spi/spidev.h | AI 可经 ioctl 控制该设备 | 114:SPI_IOC_RD_MAX_SPEED_HZ | SPI_IOC_RD_MAX_SPEED_HZ |
| SPI_IOC_WR_MAX_SPEED_HZ | ioctl（dir=W） | type=SPI_IOC_MAGIC nr=4 size=__u32 | include/uapi/linux/spi/spidev.h | AI 可经 ioctl 控制该设备 | 115:SPI_IOC_WR_MAX_SPEED_HZ | SPI_IOC_WR_MAX_SPEED_HZ |
| SPI_IOC_RD_MODE32 | ioctl（dir=R） | type=SPI_IOC_MAGIC nr=5 size=__u32 | include/uapi/linux/spi/spidev.h | AI 可经 ioctl 控制该设备 | 118:SPI_IOC_RD_MODE32 | SPI_IOC_RD_MODE32 |
| SPI_IOC_WR_MODE32 | ioctl（dir=W） | type=SPI_IOC_MAGIC nr=5 size=__u32 | include/uapi/linux/spi/spidev.h | AI 可经 ioctl 控制该设备 | 119:SPI_IOC_WR_MODE32 | SPI_IOC_WR_MODE32 |
| SSAM_CDEV_REQUEST | ioctl（dir=W） | type=0xA5 nr=2 size=struct ssam_cdev_notifier_desc | include/uapi/linux/surface_aggregator/cdev.h | AI 可经 ioctl 控制该设备 | 141:SSAM_CDEV_REQUEST | SSAM_CDEV_REQUEST |
| SSAM_CDEV_NOTIF_REGISTER | ioctl（dir=W） | type=0xA5 nr=2 size=struct ssam_cdev_notifier_desc | include/uapi/linux/surface_aggregator/cdev.h | AI 可经 ioctl 控制该设备 | 142:SSAM_CDEV_NOTIF_REGISTER | SSAM_CDEV_NOTIF_REGISTER |
| SSAM_CDEV_NOTIF_UNREGISTER | ioctl（dir=W） | type=0xA5 nr=3 size=struct ssam_cdev_notifier_desc | include/uapi/linux/surface_aggregator/cdev.h | AI 可经 ioctl 控制该设备 | 143:SSAM_CDEV_NOTIF_UNREGISTER | SSAM_CDEV_NOTIF_UNREGISTER |
| SSAM_CDEV_EVENT_ENABLE | ioctl（dir=W） | type=0xA5 nr=4 size=struct ssam_cdev_event_desc | include/uapi/linux/surface_aggregator/cdev.h | AI 可经 ioctl 控制该设备 | 144:SSAM_CDEV_EVENT_ENABLE | SSAM_CDEV_EVENT_ENABLE |
| SSAM_CDEV_EVENT_DISABLE | ioctl（dir=W） | type=0xA5 nr=5 size=struct ssam_cdev_event_desc | include/uapi/linux/surface_aggregator/cdev.h | AI 可经 ioctl 控制该设备 | 145:SSAM_CDEV_EVENT_DISABLE | SSAM_CDEV_EVENT_DISABLE |
| SDTX_IOCTL_EVENTS_ENABLE | ioctl（dir=-） | type=0xa5 nr=0x21 size=0 | include/uapi/linux/surface_aggregator/dtx.h | AI 可经 ioctl 控制该设备 | 131:SDTX_IOCTL_EVENTS_ENABLE | SDTX_IOCTL_EVENTS_ENABLE |
| SDTX_IOCTL_EVENTS_DISABLE | ioctl（dir=-） | type=0xa5 nr=0x22 size=0 | include/uapi/linux/surface_aggregator/dtx.h | AI 可经 ioctl 控制该设备 | 132:SDTX_IOCTL_EVENTS_DISABLE | SDTX_IOCTL_EVENTS_DISABLE |
| SDTX_IOCTL_LATCH_LOCK | ioctl（dir=-） | type=0xa5 nr=0x23 size=0 | include/uapi/linux/surface_aggregator/dtx.h | AI 可经 ioctl 控制该设备 | 134:SDTX_IOCTL_LATCH_LOCK | SDTX_IOCTL_LATCH_LOCK |
| SDTX_IOCTL_LATCH_UNLOCK | ioctl（dir=-） | type=0xa5 nr=0x24 size=0 | include/uapi/linux/surface_aggregator/dtx.h | AI 可经 ioctl 控制该设备 | 135:SDTX_IOCTL_LATCH_UNLOCK | SDTX_IOCTL_LATCH_UNLOCK |
| SDTX_IOCTL_LATCH_REQUEST | ioctl（dir=-） | type=0xa5 nr=0x25 size=0 | include/uapi/linux/surface_aggregator/dtx.h | AI 可经 ioctl 控制该设备 | 137:SDTX_IOCTL_LATCH_REQUEST | SDTX_IOCTL_LATCH_REQUEST |
| SDTX_IOCTL_LATCH_CONFIRM | ioctl（dir=-） | type=0xa5 nr=0x26 size=0 | include/uapi/linux/surface_aggregator/dtx.h | AI 可经 ioctl 控制该设备 | 138:SDTX_IOCTL_LATCH_CONFIRM | SDTX_IOCTL_LATCH_CONFIRM |
| SDTX_IOCTL_LATCH_HEARTBEAT | ioctl（dir=-） | type=0xa5 nr=0x27 size=0 | include/uapi/linux/surface_aggregator/dtx.h | AI 可经 ioctl 控制该设备 | 139:SDTX_IOCTL_LATCH_HEARTBEAT | SDTX_IOCTL_LATCH_HEARTBEAT |
| SDTX_IOCTL_LATCH_CANCEL | ioctl（dir=-） | type=0xa5 nr=0x28 size=0 | include/uapi/linux/surface_aggregator/dtx.h | AI 可经 ioctl 控制该设备 | 140:SDTX_IOCTL_LATCH_CANCEL | SDTX_IOCTL_LATCH_CANCEL |
| SDTX_IOCTL_GET_BASE_INFO | ioctl（dir=R） | type=0xa5 nr=0x29 size=struct sdtx_base_info | include/uapi/linux/surface_aggregator/dtx.h | AI 可经 ioctl 控制该设备 | 142:SDTX_IOCTL_GET_BASE_INFO | SDTX_IOCTL_GET_BASE_INFO |
| SDTX_IOCTL_GET_DEVICE_MODE | ioctl（dir=R） | type=0xa5 nr=0x2a size=__u16 | include/uapi/linux/surface_aggregator/dtx.h | AI 可经 ioctl 控制该设备 | 143:SDTX_IOCTL_GET_DEVICE_MODE | SDTX_IOCTL_GET_DEVICE_MODE |
| SDTX_IOCTL_GET_LATCH_STATUS | ioctl（dir=R） | type=0xa5 nr=0x2b size=__u16 | include/uapi/linux/surface_aggregator/dtx.h | AI 可经 ioctl 控制该设备 | 144:SDTX_IOCTL_GET_LATCH_STATUS | SDTX_IOCTL_GET_LATCH_STATUS |
| _UAPI__LINUX_USB_CDC_WDM_H | ioctl（dir=R） | type='H' nr=0xA0 size=__u16 | include/uapi/linux/usb/cdc-wdm.h | AI 可经 ioctl 控制该设备 | 11:_UAPI__LINUX_USB_CDC_WDM_H | _UAPI__LINUX_USB_CDC_WDM_H |
| IOCTL_WDM_MAX_COMMAND | ioctl（dir=R） | type='H' nr=0xA0 size=__u16 | include/uapi/linux/usb/cdc-wdm.h | AI 可经 ioctl 控制该设备 | 22:IOCTL_WDM_MAX_COMMAND | IOCTL_WDM_MAX_COMMAND |
| FUNCTIONFS_FIFO_STATUS | ioctl（dir=-） | type='g' nr=1 size=0 | include/uapi/linux/usb/functionfs.h | AI 可经 ioctl 控制该设备 | 358:FUNCTIONFS_FIFO_STATUS | FUNCTIONFS_FIFO_STATUS |
| FUNCTIONFS_FIFO_FLUSH | ioctl（dir=-） | type='g' nr=2 size=0 | include/uapi/linux/usb/functionfs.h | AI 可经 ioctl 控制该设备 | 361:FUNCTIONFS_FIFO_FLUSH | FUNCTIONFS_FIFO_FLUSH |
| FUNCTIONFS_CLEAR_HALT | ioctl（dir=-） | type='g' nr=3 size=0 | include/uapi/linux/usb/functionfs.h | AI 可经 ioctl 控制该设备 | 366:FUNCTIONFS_CLEAR_HALT | FUNCTIONFS_CLEAR_HALT |
| FUNCTIONFS_INTERFACE_REVMAP | ioctl（dir=-） | type='g' nr=128 size=0 | include/uapi/linux/usb/functionfs.h | AI 可经 ioctl 控制该设备 | 375:FUNCTIONFS_INTERFACE_REVMAP | FUNCTIONFS_INTERFACE_REVMAP |
| FUNCTIONFS_ENDPOINT_REVMAP | ioctl（dir=-） | type='g' nr=129 size=0 | include/uapi/linux/usb/functionfs.h | AI 可经 ioctl 控制该设备 | 381:FUNCTIONFS_ENDPOINT_REVMAP | FUNCTIONFS_ENDPOINT_REVMAP |
| FUNCTIONFS_ENDPOINT_DESC | ioctl（dir=R） | type='g' nr=130 size=\ 					     struct usb_endpoint_descriptor | include/uapi/linux/usb/functionfs.h | AI 可经 ioctl 控制该设备 | 387:FUNCTIONFS_ENDPOINT_DESC | FUNCTIONFS_ENDPOINT_DESC |
| FUNCTIONFS_DMABUF_ATTACH | ioctl（dir=W） | type='g' nr=131 size=int | include/uapi/linux/usb/functionfs.h | AI 可经 ioctl 控制该设备 | 395:FUNCTIONFS_DMABUF_ATTACH | FUNCTIONFS_DMABUF_ATTACH |
| FUNCTIONFS_DMABUF_DETACH | ioctl（dir=W） | type='g' nr=132 size=int | include/uapi/linux/usb/functionfs.h | AI 可经 ioctl 控制该设备 | 404:FUNCTIONFS_DMABUF_DETACH | FUNCTIONFS_DMABUF_DETACH |
| FUNCTIONFS_DMABUF_TRANSFER | ioctl（dir=W） | type='g' nr=133 size=\ 					     struct usb_ffs_dmabuf_transfer_req | include/uapi/linux/usb/functionfs.h | AI 可经 ioctl 控制该设备 | 414:FUNCTIONFS_DMABUF_TRANSFER | FUNCTIONFS_DMABUF_TRANSFER |
| GADGETFS_FIFO_STATUS | ioctl（dir=-） | type='g' nr=1 size=0 | include/uapi/linux/usb/gadgetfs.h | AI 可经 ioctl 控制该设备 | 79:GADGETFS_FIFO_STATUS | GADGETFS_FIFO_STATUS |
| GADGETFS_FIFO_FLUSH | ioctl（dir=-） | type='g' nr=2 size=0 | include/uapi/linux/usb/gadgetfs.h | AI 可经 ioctl 控制该设备 | 82:GADGETFS_FIFO_FLUSH | GADGETFS_FIFO_FLUSH |
| GADGETFS_CLEAR_HALT | ioctl（dir=-） | type='g' nr=3 size=0 | include/uapi/linux/usb/gadgetfs.h | AI 可经 ioctl 控制该设备 | 87:GADGETFS_CLEAR_HALT | GADGETFS_CLEAR_HALT |
| GADGET_HID_READ_GET_REPORT_ID | ioctl（dir=R） | type='g' nr=0x41 size=__u8 | include/uapi/linux/usb/g_hid.h | AI 可经 ioctl 控制该设备 | 37:GADGET_HID_READ_GET_REPORT_ID | GADGET_HID_READ_GET_REPORT_ID |
| GADGET_HID_WRITE_GET_REPORT | ioctl（dir=W） | type='g' nr=0x42 size=struct usb_hidg_report | include/uapi/linux/usb/g_hid.h | AI 可经 ioctl 控制该设备 | 38:GADGET_HID_WRITE_GET_REPORT | GADGET_HID_WRITE_GET_REPORT |
| __LINUX_USB_G_PRINTER_H | ioctl（dir=R） | type='g' nr=0x21 size=unsigned char | include/uapi/linux/usb/g_printer.h | AI 可经 ioctl 控制该设备 | 23:__LINUX_USB_G_PRINTER_H | __LINUX_USB_G_PRINTER_H |
| PRINTER_NOT_ERROR | ioctl（dir=R） | type='g' nr=0x21 size=unsigned char | include/uapi/linux/usb/g_printer.h | AI 可经 ioctl 控制该设备 | 25:PRINTER_NOT_ERROR | PRINTER_NOT_ERROR |
| PRINTER_SELECTED | ioctl（dir=R） | type='g' nr=0x21 size=unsigned char | include/uapi/linux/usb/g_printer.h | AI 可经 ioctl 控制该设备 | 26:PRINTER_SELECTED | PRINTER_SELECTED |
| PRINTER_PAPER_EMPTY | ioctl（dir=R） | type='g' nr=0x21 size=unsigned char | include/uapi/linux/usb/g_printer.h | AI 可经 ioctl 控制该设备 | 27:PRINTER_PAPER_EMPTY | PRINTER_PAPER_EMPTY |
| GADGET_GET_PRINTER_STATUS | ioctl（dir=R） | type='g' nr=0x21 size=unsigned char | include/uapi/linux/usb/g_printer.h | AI 可经 ioctl 控制该设备 | 33:GADGET_GET_PRINTER_STATUS | GADGET_GET_PRINTER_STATUS |
| UVC_EVENT_LAST | ioctl（dir=W） | type='U' nr=1 size=struct uvc_request_data | include/uapi/linux/usb/g_uvc.h | AI 可经 ioctl 控制该设备 | 22:UVC_EVENT_LAST | UVC_EVENT_LAST |
| UVC_STRING_CONTROL_IDX | ioctl（dir=W） | type='U' nr=1 size=struct uvc_request_data | include/uapi/linux/usb/g_uvc.h | AI 可经 ioctl 控制该设备 | 24:UVC_STRING_CONTROL_IDX | UVC_STRING_CONTROL_IDX |
| UVC_STRING_STREAMING_IDX | ioctl（dir=W） | type='U' nr=1 size=struct uvc_request_data | include/uapi/linux/usb/g_uvc.h | AI 可经 ioctl 控制该设备 | 25:UVC_STRING_STREAMING_IDX | UVC_STRING_STREAMING_IDX |
| UVCIOC_SEND_RESPONSE | ioctl（dir=W） | type='U' nr=1 size=struct uvc_request_data | include/uapi/linux/usb/g_uvc.h | AI 可经 ioctl 控制该设备 | 40:UVCIOC_SEND_RESPONSE | UVCIOC_SEND_RESPONSE |
| USB_RAW_IOCTL_INIT | ioctl（dir=W） | type='U' nr=0 size=struct usb_raw_init | include/uapi/linux/usb/raw_gadget.h | AI 可经 ioctl 控制该设备 | 169:USB_RAW_IOCTL_INIT | USB_RAW_IOCTL_INIT |
| USB_RAW_IOCTL_RUN | ioctl（dir=-） | type='U' nr=1 size=0 | include/uapi/linux/usb/raw_gadget.h | AI 可经 ioctl 控制该设备 | 175:USB_RAW_IOCTL_RUN | USB_RAW_IOCTL_RUN |
| USB_RAW_IOCTL_EVENT_FETCH | ioctl（dir=R） | type='U' nr=2 size=struct usb_raw_event | include/uapi/linux/usb/raw_gadget.h | AI 可经 ioctl 控制该设备 | 183:USB_RAW_IOCTL_EVENT_FETCH | USB_RAW_IOCTL_EVENT_FETCH |
| USB_RAW_IOCTL_EP0_WRITE | ioctl（dir=W） | type='U' nr=3 size=struct usb_raw_ep_io | include/uapi/linux/usb/raw_gadget.h | AI 可经 ioctl 控制该设备 | 193:USB_RAW_IOCTL_EP0_WRITE | USB_RAW_IOCTL_EP0_WRITE |
| USB_RAW_IOCTL_EP_ENABLE | ioctl（dir=W） | type='U' nr=5 size=struct usb_endpoint_descriptor | include/uapi/linux/usb/raw_gadget.h | AI 可经 ioctl 控制该设备 | 202:USB_RAW_IOCTL_EP_ENABLE | USB_RAW_IOCTL_EP_ENABLE |
| USB_RAW_IOCTL_EP_DISABLE | ioctl（dir=W） | type='U' nr=6 size=__u32 | include/uapi/linux/usb/raw_gadget.h | AI 可经 ioctl 控制该设备 | 209:USB_RAW_IOCTL_EP_DISABLE | USB_RAW_IOCTL_EP_DISABLE |
| USB_RAW_IOCTL_EP_WRITE | ioctl（dir=W） | type='U' nr=7 size=struct usb_raw_ep_io | include/uapi/linux/usb/raw_gadget.h | AI 可经 ioctl 控制该设备 | 220:USB_RAW_IOCTL_EP_WRITE | USB_RAW_IOCTL_EP_WRITE |
| USB_RAW_IOCTL_EP_READ | ioctl（dir=-） | type='U' nr=9 size=0 | include/uapi/linux/usb/raw_gadget.h | AI 可经 ioctl 控制该设备 | 221:USB_RAW_IOCTL_EP_READ | USB_RAW_IOCTL_EP_READ |
| USB_RAW_IOCTL_CONFIGURE | ioctl（dir=-） | type='U' nr=9 size=0 | include/uapi/linux/usb/raw_gadget.h | AI 可经 ioctl 控制该设备 | 227:USB_RAW_IOCTL_CONFIGURE | USB_RAW_IOCTL_CONFIGURE |
| USB_RAW_IOCTL_VBUS_DRAW | ioctl（dir=W） | type='U' nr=10 size=__u32 | include/uapi/linux/usb/raw_gadget.h | AI 可经 ioctl 控制该设备 | 234:USB_RAW_IOCTL_VBUS_DRAW | USB_RAW_IOCTL_VBUS_DRAW |
| USB_RAW_IOCTL_EPS_INFO | ioctl（dir=R） | type='U' nr=11 size=struct usb_raw_eps_info | include/uapi/linux/usb/raw_gadget.h | AI 可经 ioctl 控制该设备 | 242:USB_RAW_IOCTL_EPS_INFO | USB_RAW_IOCTL_EPS_INFO |
| USB_RAW_IOCTL_EP0_STALL | ioctl（dir=-） | type='U' nr=12 size=0 | include/uapi/linux/usb/raw_gadget.h | AI 可经 ioctl 控制该设备 | 248:USB_RAW_IOCTL_EP0_STALL | USB_RAW_IOCTL_EP0_STALL |
| USB_RAW_IOCTL_EP_SET_HALT | ioctl（dir=W） | type='U' nr=13 size=__u32 | include/uapi/linux/usb/raw_gadget.h | AI 可经 ioctl 控制该设备 | 255:USB_RAW_IOCTL_EP_SET_HALT | USB_RAW_IOCTL_EP_SET_HALT |
| USB_RAW_IOCTL_EP_CLEAR_HALT | ioctl（dir=W） | type='U' nr=14 size=__u32 | include/uapi/linux/usb/raw_gadget.h | AI 可经 ioctl 控制该设备 | 256:USB_RAW_IOCTL_EP_CLEAR_HALT | USB_RAW_IOCTL_EP_CLEAR_HALT |
| USB_RAW_IOCTL_EP_SET_WEDGE | ioctl（dir=W） | type='U' nr=15 size=__u32 | include/uapi/linux/usb/raw_gadget.h | AI 可经 ioctl 控制该设备 | 257:USB_RAW_IOCTL_EP_SET_WEDGE | USB_RAW_IOCTL_EP_SET_WEDGE |
| USBTMC_IOC_NR | ioctl（dir=-） | type=USBTMC_IOC_NR nr=1 size=0 | include/uapi/linux/usb/tmc.h | AI 可经 ioctl 控制该设备 | 77:USBTMC_IOC_NR | USBTMC_IOC_NR |
| USBTMC_IOCTL_INDICATOR_PULSE | ioctl（dir=-） | type=USBTMC_IOC_NR nr=1 size=0 | include/uapi/linux/usb/tmc.h | AI 可经 ioctl 控制该设备 | 78:USBTMC_IOCTL_INDICATOR_PULSE | USBTMC_IOCTL_INDICATOR_PULSE |
| USBTMC_IOCTL_CLEAR | ioctl（dir=-） | type=USBTMC_IOC_NR nr=2 size=0 | include/uapi/linux/usb/tmc.h | AI 可经 ioctl 控制该设备 | 79:USBTMC_IOCTL_CLEAR | USBTMC_IOCTL_CLEAR |
| USBTMC_IOCTL_ABORT_BULK_OUT | ioctl（dir=-） | type=USBTMC_IOC_NR nr=3 size=0 | include/uapi/linux/usb/tmc.h | AI 可经 ioctl 控制该设备 | 80:USBTMC_IOCTL_ABORT_BULK_OUT | USBTMC_IOCTL_ABORT_BULK_OUT |
| USBTMC_IOCTL_ABORT_BULK_IN | ioctl（dir=-） | type=USBTMC_IOC_NR nr=4 size=0 | include/uapi/linux/usb/tmc.h | AI 可经 ioctl 控制该设备 | 81:USBTMC_IOCTL_ABORT_BULK_IN | USBTMC_IOCTL_ABORT_BULK_IN |
| USBTMC_IOCTL_CLEAR_OUT_HALT | ioctl（dir=-） | type=USBTMC_IOC_NR nr=6 size=0 | include/uapi/linux/usb/tmc.h | AI 可经 ioctl 控制该设备 | 82:USBTMC_IOCTL_CLEAR_OUT_HALT | USBTMC_IOCTL_CLEAR_OUT_HALT |
| USBTMC_IOCTL_CLEAR_IN_HALT | ioctl（dir=-） | type=USBTMC_IOC_NR nr=7 size=0 | include/uapi/linux/usb/tmc.h | AI 可经 ioctl 控制该设备 | 83:USBTMC_IOCTL_CLEAR_IN_HALT | USBTMC_IOCTL_CLEAR_IN_HALT |
| USBTMC_IOCTL_CTRL_REQUEST | ioctl（dir=R） | type=USBTMC_IOC_NR nr=9 size=__u32 | include/uapi/linux/usb/tmc.h | AI 可经 ioctl 控制该设备 | 84:USBTMC_IOCTL_CTRL_REQUEST | USBTMC_IOCTL_CTRL_REQUEST |
| USBTMC_IOCTL_GET_TIMEOUT | ioctl（dir=R） | type=USBTMC_IOC_NR nr=9 size=__u32 | include/uapi/linux/usb/tmc.h | AI 可经 ioctl 控制该设备 | 85:USBTMC_IOCTL_GET_TIMEOUT | USBTMC_IOCTL_GET_TIMEOUT |
| USBTMC_IOCTL_SET_TIMEOUT | ioctl（dir=W） | type=USBTMC_IOC_NR nr=10 size=__u32 | include/uapi/linux/usb/tmc.h | AI 可经 ioctl 控制该设备 | 86:USBTMC_IOCTL_SET_TIMEOUT | USBTMC_IOCTL_SET_TIMEOUT |
| USBTMC_IOCTL_EOM_ENABLE | ioctl（dir=W） | type=USBTMC_IOC_NR nr=11 size=__u8 | include/uapi/linux/usb/tmc.h | AI 可经 ioctl 控制该设备 | 87:USBTMC_IOCTL_EOM_ENABLE | USBTMC_IOCTL_EOM_ENABLE |
| USBTMC_IOCTL_CONFIG_TERMCHAR | ioctl（dir=W） | type=USBTMC_IOC_NR nr=12 size=struct usbtmc_termchar | include/uapi/linux/usb/tmc.h | AI 可经 ioctl 控制该设备 | 88:USBTMC_IOCTL_CONFIG_TERMCHAR | USBTMC_IOCTL_CONFIG_TERMCHAR |
| USBTMC_IOCTL_WRITE | ioctl（dir=R） | type=USBTMC_IOC_NR nr=16 size=__u32 | include/uapi/linux/usb/tmc.h | AI 可经 ioctl 控制该设备 | 89:USBTMC_IOCTL_WRITE | USBTMC_IOCTL_WRITE |
| USBTMC_IOCTL_READ | ioctl（dir=R） | type=USBTMC_IOC_NR nr=16 size=__u32 | include/uapi/linux/usb/tmc.h | AI 可经 ioctl 控制该设备 | 90:USBTMC_IOCTL_READ | USBTMC_IOCTL_READ |
| USBTMC_IOCTL_WRITE_RESULT | ioctl（dir=R） | type=USBTMC_IOC_NR nr=16 size=__u32 | include/uapi/linux/usb/tmc.h | AI 可经 ioctl 控制该设备 | 91:USBTMC_IOCTL_WRITE_RESULT | USBTMC_IOCTL_WRITE_RESULT |
| USBTMC_IOCTL_API_VERSION | ioctl（dir=R） | type=USBTMC_IOC_NR nr=16 size=__u32 | include/uapi/linux/usb/tmc.h | AI 可经 ioctl 控制该设备 | 92:USBTMC_IOCTL_API_VERSION | USBTMC_IOCTL_API_VERSION |
| USBTMC488_IOCTL_GET_CAPS | ioctl（dir=R） | type=USBTMC_IOC_NR nr=17 size=unsigned char | include/uapi/linux/usb/tmc.h | AI 可经 ioctl 控制该设备 | 94:USBTMC488_IOCTL_GET_CAPS | USBTMC488_IOCTL_GET_CAPS |
| USBTMC488_IOCTL_READ_STB | ioctl（dir=R） | type=USBTMC_IOC_NR nr=18 size=unsigned char | include/uapi/linux/usb/tmc.h | AI 可经 ioctl 控制该设备 | 95:USBTMC488_IOCTL_READ_STB | USBTMC488_IOCTL_READ_STB |
| USBTMC488_IOCTL_REN_CONTROL | ioctl（dir=W） | type=USBTMC_IOC_NR nr=19 size=unsigned char | include/uapi/linux/usb/tmc.h | AI 可经 ioctl 控制该设备 | 96:USBTMC488_IOCTL_REN_CONTROL | USBTMC488_IOCTL_REN_CONTROL |
| USBTMC488_IOCTL_GOTO_LOCAL | ioctl（dir=-） | type=USBTMC_IOC_NR nr=20 size=0 | include/uapi/linux/usb/tmc.h | AI 可经 ioctl 控制该设备 | 97:USBTMC488_IOCTL_GOTO_LOCAL | USBTMC488_IOCTL_GOTO_LOCAL |
| USBTMC488_IOCTL_LOCAL_LOCKOUT | ioctl（dir=-） | type=USBTMC_IOC_NR nr=21 size=0 | include/uapi/linux/usb/tmc.h | AI 可经 ioctl 控制该设备 | 98:USBTMC488_IOCTL_LOCAL_LOCKOUT | USBTMC488_IOCTL_LOCAL_LOCKOUT |
| USBTMC488_IOCTL_TRIGGER | ioctl（dir=-） | type=USBTMC_IOC_NR nr=22 size=0 | include/uapi/linux/usb/tmc.h | AI 可经 ioctl 控制该设备 | 99:USBTMC488_IOCTL_TRIGGER | USBTMC488_IOCTL_TRIGGER |
| USBTMC488_IOCTL_WAIT_SRQ | ioctl（dir=W） | type=USBTMC_IOC_NR nr=23 size=__u32 | include/uapi/linux/usb/tmc.h | AI 可经 ioctl 控制该设备 | 100:USBTMC488_IOCTL_WAIT_SRQ | USBTMC488_IOCTL_WAIT_SRQ |
| USBTMC_IOCTL_MSG_IN_ATTR | ioctl（dir=R） | type=USBTMC_IOC_NR nr=24 size=__u8 | include/uapi/linux/usb/tmc.h | AI 可经 ioctl 控制该设备 | 102:USBTMC_IOCTL_MSG_IN_ATTR | USBTMC_IOCTL_MSG_IN_ATTR |
| USBTMC_IOCTL_AUTO_ABORT | ioctl（dir=W） | type=USBTMC_IOC_NR nr=25 size=__u8 | include/uapi/linux/usb/tmc.h | AI 可经 ioctl 控制该设备 | 103:USBTMC_IOCTL_AUTO_ABORT | USBTMC_IOCTL_AUTO_ABORT |
| USBTMC_IOCTL_GET_STB | ioctl（dir=R） | type=USBTMC_IOC_NR nr=26 size=__u8 | include/uapi/linux/usb/tmc.h | AI 可经 ioctl 控制该设备 | 105:USBTMC_IOCTL_GET_STB | USBTMC_IOCTL_GET_STB |
| USBTMC_IOCTL_GET_SRQ_STB | ioctl（dir=R） | type=USBTMC_IOC_NR nr=27 size=__u8 | include/uapi/linux/usb/tmc.h | AI 可经 ioctl 控制该设备 | 106:USBTMC_IOCTL_GET_SRQ_STB | USBTMC_IOCTL_GET_SRQ_STB |
| USBTMC_IOCTL_CANCEL_IO | ioctl（dir=-） | type=USBTMC_IOC_NR nr=35 size=0 | include/uapi/linux/usb/tmc.h | AI 可经 ioctl 控制该设备 | 109:USBTMC_IOCTL_CANCEL_IO | USBTMC_IOCTL_CANCEL_IO |
| USBTMC_IOCTL_CLEANUP_IO | ioctl（dir=-） | type=USBTMC_IOC_NR nr=36 size=0 | include/uapi/linux/usb/tmc.h | AI 可经 ioctl 控制该设备 | 110:USBTMC_IOCTL_CLEANUP_IO | USBTMC_IOCTL_CLEANUP_IO |
| __QCOM_FASTRPC_H__ | ioctl（dir=-） | type='R' nr=4 size=0 | include/uapi/misc/fastrpc.h | AI 可经 ioctl 控制该设备 | 4:__QCOM_FASTRPC_H__ | __QCOM_FASTRPC_H__ |
| FASTRPC_IOCTL_ALLOC_DMA_BUFF | ioctl（dir=-） | type='R' nr=4 size=0 | include/uapi/misc/fastrpc.h | AI 可经 ioctl 控制该设备 | 8:FASTRPC_IOCTL_ALLOC_DMA_BUFF | FASTRPC_IOCTL_ALLOC_DMA_BUFF |
| FASTRPC_IOCTL_FREE_DMA_BUFF | ioctl（dir=-） | type='R' nr=4 size=0 | include/uapi/misc/fastrpc.h | AI 可经 ioctl 控制该设备 | 9:FASTRPC_IOCTL_FREE_DMA_BUFF | FASTRPC_IOCTL_FREE_DMA_BUFF |
| FASTRPC_IOCTL_INVOKE | ioctl（dir=-） | type='R' nr=4 size=0 | include/uapi/misc/fastrpc.h | AI 可经 ioctl 控制该设备 | 10:FASTRPC_IOCTL_INVOKE | FASTRPC_IOCTL_INVOKE |
| FASTRPC_IOCTL_INIT_ATTACH | ioctl（dir=-） | type='R' nr=4 size=0 | include/uapi/misc/fastrpc.h | AI 可经 ioctl 控制该设备 | 11:FASTRPC_IOCTL_INIT_ATTACH | FASTRPC_IOCTL_INIT_ATTACH |
| FASTRPC_IOCTL_INIT_CREATE | ioctl（dir=-） | type='R' nr=8 size=0 | include/uapi/misc/fastrpc.h | AI 可经 ioctl 控制该设备 | 12:FASTRPC_IOCTL_INIT_CREATE | FASTRPC_IOCTL_INIT_CREATE |
| FASTRPC_IOCTL_MMAP | ioctl（dir=-） | type='R' nr=8 size=0 | include/uapi/misc/fastrpc.h | AI 可经 ioctl 控制该设备 | 13:FASTRPC_IOCTL_MMAP | FASTRPC_IOCTL_MMAP |
| FASTRPC_IOCTL_MUNMAP | ioctl（dir=-） | type='R' nr=8 size=0 | include/uapi/misc/fastrpc.h | AI 可经 ioctl 控制该设备 | 14:FASTRPC_IOCTL_MUNMAP | FASTRPC_IOCTL_MUNMAP |
| FASTRPC_IOCTL_INIT_ATTACH_SNS | ioctl（dir=-） | type='R' nr=8 size=0 | include/uapi/misc/fastrpc.h | AI 可经 ioctl 控制该设备 | 15:FASTRPC_IOCTL_INIT_ATTACH_SNS | FASTRPC_IOCTL_INIT_ATTACH_SNS |
| DPI_MAGIC_NUM | ioctl（dir=W） | type=DPI_MAGIC_NUM nr=1 size=struct dpi_mps_mrrs_cfg | include/uapi/misc/mrvl_cn10k_dpi.h | AI 可经 ioctl 控制该设备 | 31:DPI_MAGIC_NUM | DPI_MAGIC_NUM |
| DPI_MPS_MRRS_CFG | ioctl（dir=W） | type=DPI_MAGIC_NUM nr=1 size=struct dpi_mps_mrrs_cfg | include/uapi/misc/mrvl_cn10k_dpi.h | AI 可经 ioctl 控制该设备 | 34:DPI_MPS_MRRS_CFG | DPI_MPS_MRRS_CFG |
| DPI_ENGINE_CFG | ioctl（dir=W） | type=DPI_MAGIC_NUM nr=2 size=struct dpi_engine_cfg | include/uapi/misc/mrvl_cn10k_dpi.h | AI 可经 ioctl 控制该设备 | 37:DPI_ENGINE_CFG | DPI_ENGINE_CFG |
| OCXL_IOCTL_FEATURES_FLAGS0_P9_WAIT | ioctl（dir=W） | type=OCXL_MAGIC nr=0x10 size=struct ocxl_ioctl_attach | include/uapi/misc/ocxl.h | AI 可经 ioctl 控制该设备 | 58:OCXL_IOCTL_FEATURES_FLAGS0_P9_WAIT | OCXL_IOCTL_FEATURES_FLAGS0_P9_WAIT |
| OCXL_MAGIC | ioctl（dir=W） | type=OCXL_MAGIC nr=0x10 size=struct ocxl_ioctl_attach | include/uapi/misc/ocxl.h | AI 可经 ioctl 控制该设备 | 70:OCXL_MAGIC | OCXL_MAGIC |
| OCXL_IOCTL_ATTACH | ioctl（dir=W） | type=OCXL_MAGIC nr=0x10 size=struct ocxl_ioctl_attach | include/uapi/misc/ocxl.h | AI 可经 ioctl 控制该设备 | 72:OCXL_IOCTL_ATTACH | OCXL_IOCTL_ATTACH |
| OCXL_IOCTL_IRQ_ALLOC | ioctl（dir=R） | type=OCXL_MAGIC nr=0x11 size=__u64 | include/uapi/misc/ocxl.h | AI 可经 ioctl 控制该设备 | 73:OCXL_IOCTL_IRQ_ALLOC | OCXL_IOCTL_IRQ_ALLOC |
| OCXL_IOCTL_IRQ_FREE | ioctl（dir=W） | type=OCXL_MAGIC nr=0x12 size=__u64 | include/uapi/misc/ocxl.h | AI 可经 ioctl 控制该设备 | 74:OCXL_IOCTL_IRQ_FREE | OCXL_IOCTL_IRQ_FREE |
| OCXL_IOCTL_IRQ_SET_FD | ioctl（dir=W） | type=OCXL_MAGIC nr=0x13 size=struct ocxl_ioctl_irq_fd | include/uapi/misc/ocxl.h | AI 可经 ioctl 控制该设备 | 75:OCXL_IOCTL_IRQ_SET_FD | OCXL_IOCTL_IRQ_SET_FD |
| OCXL_IOCTL_GET_METADATA | ioctl（dir=R） | type=OCXL_MAGIC nr=0x14 size=struct ocxl_ioctl_metadata | include/uapi/misc/ocxl.h | AI 可经 ioctl 控制该设备 | 76:OCXL_IOCTL_GET_METADATA | OCXL_IOCTL_GET_METADATA |
| OCXL_IOCTL_ENABLE_P9_WAIT | ioctl（dir=R） | type=OCXL_MAGIC nr=0x15 size=struct ocxl_ioctl_p9_wait | include/uapi/misc/ocxl.h | AI 可经 ioctl 控制该设备 | 77:OCXL_IOCTL_ENABLE_P9_WAIT | OCXL_IOCTL_ENABLE_P9_WAIT |
| OCXL_IOCTL_GET_FEATURES | ioctl（dir=R） | type=OCXL_MAGIC nr=0x16 size=struct ocxl_ioctl_features | include/uapi/misc/ocxl.h | AI 可经 ioctl 控制该设备 | 78:OCXL_IOCTL_GET_FEATURES | OCXL_IOCTL_GET_FEATURES |
| XSDFEC_MAGIC | ioctl（dir=-） | type=XSDFEC_MAGIC nr=0 size=0 | include/uapi/misc/xilinx_sdfec.h | AI 可经 ioctl 控制该设备 | 268:XSDFEC_MAGIC | XSDFEC_MAGIC |
| XSDFEC_START_DEV | ioctl（dir=-） | type=XSDFEC_MAGIC nr=0 size=0 | include/uapi/misc/xilinx_sdfec.h | AI 可经 ioctl 控制该设备 | 278:XSDFEC_START_DEV | XSDFEC_START_DEV |
| XSDFEC_STOP_DEV | ioctl（dir=-） | type=XSDFEC_MAGIC nr=1 size=0 | include/uapi/misc/xilinx_sdfec.h | AI 可经 ioctl 控制该设备 | 286:XSDFEC_STOP_DEV | XSDFEC_STOP_DEV |
| XSDFEC_GET_STATUS | ioctl（dir=R） | type=XSDFEC_MAGIC nr=2 size=struct xsdfec_status | include/uapi/misc/xilinx_sdfec.h | AI 可经 ioctl 控制该设备 | 294:XSDFEC_GET_STATUS | XSDFEC_GET_STATUS |
| XSDFEC_SET_IRQ | ioctl（dir=W） | type=XSDFEC_MAGIC nr=3 size=struct xsdfec_irq | include/uapi/misc/xilinx_sdfec.h | AI 可经 ioctl 控制该设备 | 307:XSDFEC_SET_IRQ | XSDFEC_SET_IRQ |
| XSDFEC_SET_TURBO | ioctl（dir=W） | type=XSDFEC_MAGIC nr=4 size=struct xsdfec_turbo | include/uapi/misc/xilinx_sdfec.h | AI 可经 ioctl 控制该设备 | 322:XSDFEC_SET_TURBO | XSDFEC_SET_TURBO |
| XSDFEC_ADD_LDPC_CODE_PARAMS | ioctl（dir=W） | type=XSDFEC_MAGIC nr=5 size=struct xsdfec_ldpc_params | include/uapi/misc/xilinx_sdfec.h | AI 可经 ioctl 控制该设备 | 342:XSDFEC_ADD_LDPC_CODE_PARAMS | XSDFEC_ADD_LDPC_CODE_PARAMS |
| XSDFEC_GET_CONFIG | ioctl（dir=R） | type=XSDFEC_MAGIC nr=6 size=struct xsdfec_config | include/uapi/misc/xilinx_sdfec.h | AI 可经 ioctl 控制该设备 | 356:XSDFEC_GET_CONFIG | XSDFEC_GET_CONFIG |
| XSDFEC_GET_TURBO | ioctl（dir=R） | type=XSDFEC_MAGIC nr=7 size=struct xsdfec_turbo | include/uapi/misc/xilinx_sdfec.h | AI 可经 ioctl 控制该设备 | 369:XSDFEC_GET_TURBO | XSDFEC_GET_TURBO |
| XSDFEC_SET_ORDER | ioctl（dir=W） | type=XSDFEC_MAGIC nr=8 size=unsigned long | include/uapi/misc/xilinx_sdfec.h | AI 可经 ioctl 控制该设备 | 384:XSDFEC_SET_ORDER | XSDFEC_SET_ORDER |
| XSDFEC_SET_BYPASS | ioctl（dir=W） | type=XSDFEC_MAGIC nr=9 size=bool | include/uapi/misc/xilinx_sdfec.h | AI 可经 ioctl 控制该设备 | 401:XSDFEC_SET_BYPASS | XSDFEC_SET_BYPASS |
| XSDFEC_IS_ACTIVE | ioctl（dir=R） | type=XSDFEC_MAGIC nr=10 size=bool | include/uapi/misc/xilinx_sdfec.h | AI 可经 ioctl 控制该设备 | 413:XSDFEC_IS_ACTIVE | XSDFEC_IS_ACTIVE |
| XSDFEC_CLEAR_STATS | ioctl（dir=-） | type=XSDFEC_MAGIC nr=11 size=0 | include/uapi/misc/xilinx_sdfec.h | AI 可经 ioctl 控制该设备 | 421:XSDFEC_CLEAR_STATS | XSDFEC_CLEAR_STATS |
| XSDFEC_GET_STATS | ioctl（dir=R） | type=XSDFEC_MAGIC nr=12 size=struct xsdfec_stats | include/uapi/misc/xilinx_sdfec.h | AI 可经 ioctl 控制该设备 | 436:XSDFEC_GET_STATS | XSDFEC_GET_STATS |
| XSDFEC_SET_DEFAULT_CONFIG | ioctl（dir=-） | type=XSDFEC_MAGIC nr=13 size=0 | include/uapi/misc/xilinx_sdfec.h | AI 可经 ioctl 控制该设备 | 446:XSDFEC_SET_DEFAULT_CONFIG | XSDFEC_SET_DEFAULT_CONFIG |
| _UAPIUUACCE_H | ioctl（dir=-） | type='W' nr=0 size=0 | include/uapi/misc/uacce/uacce.h | AI 可经 ioctl 控制该设备 | 3:_UAPIUUACCE_H | _UAPIUUACCE_H |
| UACCE_CMD_START_Q | ioctl（dir=-） | type='W' nr=0 size=0 | include/uapi/misc/uacce/uacce.h | AI 可经 ioctl 控制该设备 | 11:UACCE_CMD_START_Q | UACCE_CMD_START_Q |
| UACCE_CMD_PUT_Q | ioctl（dir=-） | type='W' nr=1 size=0 | include/uapi/misc/uacce/uacce.h | AI 可经 ioctl 控制该设备 | 18:UACCE_CMD_PUT_Q | UACCE_CMD_PUT_Q |
| MEMSETOOBSEL | ioctl（dir=W） | type='M' nr=9 size=struct nand_oobinfo | include/uapi/mtd/mtd-abi.h | AI 可经 ioctl 控制该设备 | 201:MEMSETOOBSEL | MEMSETOOBSEL |
| MEMGETINFO | ioctl（dir=R） | type='M' nr=1 size=struct mtd_info_user | include/uapi/mtd/mtd-abi.h | AI 可经 ioctl 控制该设备 | 206:MEMGETINFO | MEMGETINFO |
| MEMERASE | ioctl（dir=W） | type='M' nr=2 size=struct erase_info_user | include/uapi/mtd/mtd-abi.h | AI 可经 ioctl 控制该设备 | 208:MEMERASE | MEMERASE |
| MEMWRITEOOB | ioctl（dir=W） | type='M' nr=5 size=struct erase_info_user | include/uapi/mtd/mtd-abi.h | AI 可经 ioctl 控制该设备 | 210:MEMWRITEOOB | MEMWRITEOOB |
| MEMREADOOB | ioctl（dir=W） | type='M' nr=5 size=struct erase_info_user | include/uapi/mtd/mtd-abi.h | AI 可经 ioctl 控制该设备 | 212:MEMREADOOB | MEMREADOOB |
| MEMLOCK | ioctl（dir=W） | type='M' nr=5 size=struct erase_info_user | include/uapi/mtd/mtd-abi.h | AI 可经 ioctl 控制该设备 | 214:MEMLOCK | MEMLOCK |
| MEMUNLOCK | ioctl（dir=W） | type='M' nr=6 size=struct erase_info_user | include/uapi/mtd/mtd-abi.h | AI 可经 ioctl 控制该设备 | 216:MEMUNLOCK | MEMUNLOCK |
| MEMGETREGIONCOUNT | ioctl（dir=R） | type='M' nr=7 size=int | include/uapi/mtd/mtd-abi.h | AI 可经 ioctl 控制该设备 | 218:MEMGETREGIONCOUNT | MEMGETREGIONCOUNT |
| MEMGETREGIONINFO | ioctl（dir=R） | type='M' nr=10 size=struct nand_oobinfo | include/uapi/mtd/mtd-abi.h | AI 可经 ioctl 控制该设备 | 220:MEMGETREGIONINFO | MEMGETREGIONINFO |
| MEMGETOOBSEL | ioctl（dir=R） | type='M' nr=10 size=struct nand_oobinfo | include/uapi/mtd/mtd-abi.h | AI 可经 ioctl 控制该设备 | 222:MEMGETOOBSEL | MEMGETOOBSEL |
| MEMGETBADBLOCK | ioctl（dir=W） | type='M' nr=11 size=__kernel_loff_t | include/uapi/mtd/mtd-abi.h | AI 可经 ioctl 控制该设备 | 224:MEMGETBADBLOCK | MEMGETBADBLOCK |
| MEMSETBADBLOCK | ioctl（dir=W） | type='M' nr=12 size=__kernel_loff_t | include/uapi/mtd/mtd-abi.h | AI 可经 ioctl 控制该设备 | 226:MEMSETBADBLOCK | MEMSETBADBLOCK |
| OTPSELECT | ioctl（dir=R） | type='M' nr=13 size=int | include/uapi/mtd/mtd-abi.h | AI 可经 ioctl 控制该设备 | 228:OTPSELECT | OTPSELECT |
| OTPGETREGIONCOUNT | ioctl（dir=W） | type='M' nr=14 size=int | include/uapi/mtd/mtd-abi.h | AI 可经 ioctl 控制该设备 | 230:OTPGETREGIONCOUNT | OTPGETREGIONCOUNT |
| OTPGETREGIONINFO | ioctl（dir=W） | type='M' nr=15 size=struct otp_info | include/uapi/mtd/mtd-abi.h | AI 可经 ioctl 控制该设备 | 232:OTPGETREGIONINFO | OTPGETREGIONINFO |
| OTPLOCK | ioctl（dir=R） | type='M' nr=16 size=struct otp_info | include/uapi/mtd/mtd-abi.h | AI 可经 ioctl 控制该设备 | 234:OTPLOCK | OTPLOCK |
| ECCGETLAYOUT | ioctl（dir=R） | type='M' nr=17 size=struct nand_ecclayout_user | include/uapi/mtd/mtd-abi.h | AI 可经 ioctl 控制该设备 | 236:ECCGETLAYOUT | ECCGETLAYOUT |
| ECCGETSTATS | ioctl（dir=R） | type='M' nr=18 size=struct mtd_ecc_stats | include/uapi/mtd/mtd-abi.h | AI 可经 ioctl 控制该设备 | 238:ECCGETSTATS | ECCGETSTATS |
| MTDFILEMODE | ioctl（dir=-） | type='M' nr=19 size=0 | include/uapi/mtd/mtd-abi.h | AI 可经 ioctl 控制该设备 | 240:MTDFILEMODE | MTDFILEMODE |
| MEMERASE64 | ioctl（dir=W） | type='M' nr=20 size=struct erase_info_user64 | include/uapi/mtd/mtd-abi.h | AI 可经 ioctl 控制该设备 | 242:MEMERASE64 | MEMERASE64 |
| MEMWRITEOOB64 | ioctl（dir=R） | type='M' nr=23 size=struct erase_info_user | include/uapi/mtd/mtd-abi.h | AI 可经 ioctl 控制该设备 | 244:MEMWRITEOOB64 | MEMWRITEOOB64 |
| MEMREADOOB64 | ioctl（dir=R） | type='M' nr=23 size=struct erase_info_user | include/uapi/mtd/mtd-abi.h | AI 可经 ioctl 控制该设备 | 246:MEMREADOOB64 | MEMREADOOB64 |
| MEMISLOCKED | ioctl（dir=R） | type='M' nr=23 size=struct erase_info_user | include/uapi/mtd/mtd-abi.h | AI 可经 ioctl 控制该设备 | 248:MEMISLOCKED | MEMISLOCKED |
| MEMWRITE | ioctl（dir=W） | type='M' nr=25 size=struct otp_info | include/uapi/mtd/mtd-abi.h | AI 可经 ioctl 控制该设备 | 254:MEMWRITE | MEMWRITE |
| OTPERASE | ioctl（dir=W） | type='M' nr=25 size=struct otp_info | include/uapi/mtd/mtd-abi.h | AI 可经 ioctl 控制该设备 | 256:OTPERASE | OTPERASE |
| UBI_VOL_NUM_AUTO | ioctl（dir=W） | type=UBI_IOC_MAGIC nr=0 size=struct ubi_mkvol_req | include/uapi/mtd/ubi-user.h | AI 可经 ioctl 控制该设备 | 155:UBI_VOL_NUM_AUTO | UBI_VOL_NUM_AUTO |
| UBI_DEV_NUM_AUTO | ioctl（dir=W） | type=UBI_IOC_MAGIC nr=0 size=struct ubi_mkvol_req | include/uapi/mtd/ubi-user.h | AI 可经 ioctl 控制该设备 | 156:UBI_DEV_NUM_AUTO | UBI_DEV_NUM_AUTO |
| UBI_MAX_VOLUME_NAME | ioctl（dir=W） | type=UBI_IOC_MAGIC nr=0 size=struct ubi_mkvol_req | include/uapi/mtd/ubi-user.h | AI 可经 ioctl 控制该设备 | 159:UBI_MAX_VOLUME_NAME | UBI_MAX_VOLUME_NAME |
| UBI_IOC_MAGIC | ioctl（dir=W） | type=UBI_IOC_MAGIC nr=0 size=struct ubi_mkvol_req | include/uapi/mtd/ubi-user.h | AI 可经 ioctl 控制该设备 | 163:UBI_IOC_MAGIC | UBI_IOC_MAGIC |
| UBI_IOCMKVOL | ioctl（dir=W） | type=UBI_IOC_MAGIC nr=0 size=struct ubi_mkvol_req | include/uapi/mtd/ubi-user.h | AI 可经 ioctl 控制该设备 | 166:UBI_IOCMKVOL | UBI_IOCMKVOL |
| UBI_IOCRMVOL | ioctl（dir=W） | type=UBI_IOC_MAGIC nr=1 size=__s32 | include/uapi/mtd/ubi-user.h | AI 可经 ioctl 控制该设备 | 168:UBI_IOCRMVOL | UBI_IOCRMVOL |
| UBI_IOCRSVOL | ioctl（dir=W） | type=UBI_IOC_MAGIC nr=2 size=struct ubi_rsvol_req | include/uapi/mtd/ubi-user.h | AI 可经 ioctl 控制该设备 | 170:UBI_IOCRSVOL | UBI_IOCRSVOL |
| UBI_IOCRNVOL | ioctl（dir=W） | type=UBI_IOC_MAGIC nr=3 size=struct ubi_rnvol_req | include/uapi/mtd/ubi-user.h | AI 可经 ioctl 控制该设备 | 172:UBI_IOCRNVOL | UBI_IOCRNVOL |
| UBI_IOCRPEB | ioctl（dir=W） | type=UBI_IOC_MAGIC nr=4 size=__s32 | include/uapi/mtd/ubi-user.h | AI 可经 ioctl 控制该设备 | 175:UBI_IOCRPEB | UBI_IOCRPEB |
| UBI_IOCSPEB | ioctl（dir=W） | type=UBI_IOC_MAGIC nr=5 size=__s32 | include/uapi/mtd/ubi-user.h | AI 可经 ioctl 控制该设备 | 177:UBI_IOCSPEB | UBI_IOCSPEB |
| UBI_IOCECNFO | ioctl（dir=W） | type=UBI_CTRL_IOC_MAGIC nr=64 size=struct ubi_attach_req | include/uapi/mtd/ubi-user.h | AI 可经 ioctl 控制该设备 | 179:UBI_IOCECNFO | UBI_IOCECNFO |
| UBI_CTRL_IOC_MAGIC | ioctl（dir=W） | type=UBI_CTRL_IOC_MAGIC nr=64 size=struct ubi_attach_req | include/uapi/mtd/ubi-user.h | AI 可经 ioctl 控制该设备 | 183:UBI_CTRL_IOC_MAGIC | UBI_CTRL_IOC_MAGIC |
| UBI_IOCATT | ioctl（dir=W） | type=UBI_CTRL_IOC_MAGIC nr=64 size=struct ubi_attach_req | include/uapi/mtd/ubi-user.h | AI 可经 ioctl 控制该设备 | 186:UBI_IOCATT | UBI_IOCATT |
| UBI_IOCDET | ioctl（dir=W） | type=UBI_CTRL_IOC_MAGIC nr=65 size=__s32 | include/uapi/mtd/ubi-user.h | AI 可经 ioctl 控制该设备 | 188:UBI_IOCDET | UBI_IOCDET |
| UBI_VOL_IOC_MAGIC | ioctl（dir=W） | type=UBI_VOL_IOC_MAGIC nr=0 size=__s64 | include/uapi/mtd/ubi-user.h | AI 可经 ioctl 控制该设备 | 192:UBI_VOL_IOC_MAGIC | UBI_VOL_IOC_MAGIC |
| UBI_IOCVOLUP | ioctl（dir=W） | type=UBI_VOL_IOC_MAGIC nr=0 size=__s64 | include/uapi/mtd/ubi-user.h | AI 可经 ioctl 控制该设备 | 198:UBI_IOCVOLUP | UBI_IOCVOLUP |
| UBI_IOCEBER | ioctl（dir=W） | type=UBI_VOL_IOC_MAGIC nr=1 size=__s32 | include/uapi/mtd/ubi-user.h | AI 可经 ioctl 控制该设备 | 200:UBI_IOCEBER | UBI_IOCEBER |
| UBI_IOCEBCH | ioctl（dir=W） | type=UBI_VOL_IOC_MAGIC nr=2 size=__s32 | include/uapi/mtd/ubi-user.h | AI 可经 ioctl 控制该设备 | 202:UBI_IOCEBCH | UBI_IOCEBCH |
| UBI_IOCEBMAP | ioctl（dir=W） | type=UBI_VOL_IOC_MAGIC nr=3 size=struct ubi_map_req | include/uapi/mtd/ubi-user.h | AI 可经 ioctl 控制该设备 | 204:UBI_IOCEBMAP | UBI_IOCEBMAP |
| UBI_IOCEBUNMAP | ioctl（dir=W） | type=UBI_VOL_IOC_MAGIC nr=4 size=__s32 | include/uapi/mtd/ubi-user.h | AI 可经 ioctl 控制该设备 | 206:UBI_IOCEBUNMAP | UBI_IOCEBUNMAP |
| UBI_IOCEBISMAP | ioctl（dir=R） | type=UBI_VOL_IOC_MAGIC nr=5 size=__s32 | include/uapi/mtd/ubi-user.h | AI 可经 ioctl 控制该设备 | 208:UBI_IOCEBISMAP | UBI_IOCEBISMAP |
| UBI_IOCSETVOLPROP | ioctl（dir=W） | type=UBI_VOL_IOC_MAGIC nr=6 size=\ 			       struct ubi_set_vol_prop_req | include/uapi/mtd/ubi-user.h | AI 可经 ioctl 控制该设备 | 210:UBI_IOCSETVOLPROP | UBI_IOCSETVOLPROP |
| UBI_IOCVOLCRBLK | ioctl（dir=W） | type=UBI_VOL_IOC_MAGIC nr=7 size=struct ubi_blkcreate_req | include/uapi/mtd/ubi-user.h | AI 可经 ioctl 控制该设备 | 213:UBI_IOCVOLCRBLK | UBI_IOCVOLCRBLK |
| UBI_IOCVOLRMBLK | ioctl（dir=-） | type=UBI_VOL_IOC_MAGIC nr=8 size=0 | include/uapi/mtd/ubi-user.h | AI 可经 ioctl 控制该设备 | 215:UBI_IOCVOLRMBLK | UBI_IOCVOLRMBLK |
| IB_IOCTL_MAGIC | ioctl（dir=W） | type=RDMA_IOCTL_MAGIC nr=0x02 size=__u32 | include/uapi/rdma/rdma_user_ioctl.h | AI 可经 ioctl 控制该设备 | 42:IB_IOCTL_MAGIC | IB_IOCTL_MAGIC |
| MAD_CMD_BASE | ioctl（dir=W） | type=RDMA_IOCTL_MAGIC nr=0x02 size=__u32 | include/uapi/rdma/rdma_user_ioctl.h | AI 可经 ioctl 控制该设备 | 47:MAD_CMD_BASE | MAD_CMD_BASE |
| HFI1_CMD_BAS | ioctl（dir=W） | type=RDMA_IOCTL_MAGIC nr=0x02 size=__u32 | include/uapi/rdma/rdma_user_ioctl.h | AI 可经 ioctl 控制该设备 | 48:HFI1_CMD_BAS | HFI1_CMD_BAS |
| IB_USER_MAD_REGISTER_AGENT | ioctl（dir=W） | type=RDMA_IOCTL_MAGIC nr=0x02 size=__u32 | include/uapi/rdma/rdma_user_ioctl.h | AI 可经 ioctl 控制该设备 | 52:IB_USER_MAD_REGISTER_AGENT | IB_USER_MAD_REGISTER_AGENT |
| IB_USER_MAD_UNREGISTER_AGENT | ioctl（dir=W） | type=RDMA_IOCTL_MAGIC nr=0x02 size=__u32 | include/uapi/rdma/rdma_user_ioctl.h | AI 可经 ioctl 控制该设备 | 53:IB_USER_MAD_UNREGISTER_AGENT | IB_USER_MAD_UNREGISTER_AGENT |
| IB_USER_MAD_ENABLE_PKEY | ioctl（dir=-） | type=RDMA_IOCTL_MAGIC nr=0x03 size=0 | include/uapi/rdma/rdma_user_ioctl.h | AI 可经 ioctl 控制该设备 | 54:IB_USER_MAD_ENABLE_PKEY | IB_USER_MAD_ENABLE_PKEY |
| IB_USER_MAD_REGISTER_AGENT2 | ioctl（dir=W） | type=RDMA_IOCTL_MAGIC nr=0xE2 size=struct hfi1_ctxt_info | include/uapi/rdma/rdma_user_ioctl.h | AI 可经 ioctl 控制该设备 | 55:IB_USER_MAD_REGISTER_AGENT2 | IB_USER_MAD_REGISTER_AGENT2 |
| HFI1_IOCTL_ASSIGN_CTXT | ioctl（dir=W） | type=RDMA_IOCTL_MAGIC nr=0xE2 size=struct hfi1_ctxt_info | include/uapi/rdma/rdma_user_ioctl.h | AI 可经 ioctl 控制该设备 | 59:HFI1_IOCTL_ASSIGN_CTXT | HFI1_IOCTL_ASSIGN_CTXT |
| HFI1_IOCTL_CTXT_INFO | ioctl（dir=W） | type=RDMA_IOCTL_MAGIC nr=0xE2 size=struct hfi1_ctxt_info | include/uapi/rdma/rdma_user_ioctl.h | AI 可经 ioctl 控制该设备 | 61:HFI1_IOCTL_CTXT_INFO | HFI1_IOCTL_CTXT_INFO |
| HFI1_IOCTL_USER_INFO | ioctl（dir=W） | type=RDMA_IOCTL_MAGIC nr=0xE3 size=struct hfi1_base_info | include/uapi/rdma/rdma_user_ioctl.h | AI 可经 ioctl 控制该设备 | 63:HFI1_IOCTL_USER_INFO | HFI1_IOCTL_USER_INFO |
| HFI1_IOCTL_TID_UPDATE | ioctl（dir=-） | type=RDMA_IOCTL_MAGIC nr=0xE6 size=0 | include/uapi/rdma/rdma_user_ioctl.h | AI 可经 ioctl 控制该设备 | 65:HFI1_IOCTL_TID_UPDATE | HFI1_IOCTL_TID_UPDATE |
| HFI1_IOCTL_TID_FREE | ioctl（dir=-） | type=RDMA_IOCTL_MAGIC nr=0xE6 size=0 | include/uapi/rdma/rdma_user_ioctl.h | AI 可经 ioctl 控制该设备 | 67:HFI1_IOCTL_TID_FREE | HFI1_IOCTL_TID_FREE |
| HFI1_IOCTL_CREDIT_UPD | ioctl（dir=-） | type=RDMA_IOCTL_MAGIC nr=0xE6 size=0 | include/uapi/rdma/rdma_user_ioctl.h | AI 可经 ioctl 控制该设备 | 69:HFI1_IOCTL_CREDIT_UPD | HFI1_IOCTL_CREDIT_UPD |
| HFI1_IOCTL_RECV_CTRL | ioctl（dir=W） | type=RDMA_IOCTL_MAGIC nr=0xE8 size=int | include/uapi/rdma/rdma_user_ioctl.h | AI 可经 ioctl 控制该设备 | 71:HFI1_IOCTL_RECV_CTRL | HFI1_IOCTL_RECV_CTRL |
| HFI1_IOCTL_POLL_TYPE | ioctl（dir=W） | type=RDMA_IOCTL_MAGIC nr=0xE9 size=int | include/uapi/rdma/rdma_user_ioctl.h | AI 可经 ioctl 控制该设备 | 73:HFI1_IOCTL_POLL_TYPE | HFI1_IOCTL_POLL_TYPE |
| HFI1_IOCTL_ACK_EVENT | ioctl（dir=W） | type=RDMA_IOCTL_MAGIC nr=0xEA size=unsigned long | include/uapi/rdma/rdma_user_ioctl.h | AI 可经 ioctl 控制该设备 | 75:HFI1_IOCTL_ACK_EVENT | HFI1_IOCTL_ACK_EVENT |
| HFI1_IOCTL_SET_PKEY | ioctl（dir=W） | type=RDMA_IOCTL_MAGIC nr=0xEB size=__u16 | include/uapi/rdma/rdma_user_ioctl.h | AI 可经 ioctl 控制该设备 | 77:HFI1_IOCTL_SET_PKEY | HFI1_IOCTL_SET_PKEY |
| HFI1_IOCTL_CTXT_RESET | ioctl（dir=-） | type=RDMA_IOCTL_MAGIC nr=0xEC size=0 | include/uapi/rdma/rdma_user_ioctl.h | AI 可经 ioctl 控制该设备 | 79:HFI1_IOCTL_CTXT_RESET | HFI1_IOCTL_CTXT_RESET |
| HFI1_IOCTL_TID_INVAL_READ | ioctl（dir=R） | type=RDMA_IOCTL_MAGIC nr=0xEE size=int | include/uapi/rdma/rdma_user_ioctl.h | AI 可经 ioctl 控制该设备 | 81:HFI1_IOCTL_TID_INVAL_READ | HFI1_IOCTL_TID_INVAL_READ |
| HFI1_IOCTL_GET_VERS | ioctl（dir=R） | type=RDMA_IOCTL_MAGIC nr=0xEE size=int | include/uapi/rdma/rdma_user_ioctl.h | AI 可经 ioctl 控制该设备 | 83:HFI1_IOCTL_GET_VERS | HFI1_IOCTL_GET_VERS |
| SNDRV_SEQ_IOCTL_PVERSION | ioctl（dir=W） | type='S' nr=0x04 size=int | include/uapi/sound/asequencer.h | AI 可经 ioctl 控制该设备 | 622:SNDRV_SEQ_IOCTL_PVERSION | SNDRV_SEQ_IOCTL_PVERSION |
| SNDRV_SEQ_IOCTL_CLIENT_ID | ioctl（dir=W） | type='S' nr=0x04 size=int | include/uapi/sound/asequencer.h | AI 可经 ioctl 控制该设备 | 623:SNDRV_SEQ_IOCTL_CLIENT_ID | SNDRV_SEQ_IOCTL_CLIENT_ID |
| SNDRV_SEQ_IOCTL_SYSTEM_INFO | ioctl（dir=W） | type='S' nr=0x04 size=int | include/uapi/sound/asequencer.h | AI 可经 ioctl 控制该设备 | 624:SNDRV_SEQ_IOCTL_SYSTEM_INFO | SNDRV_SEQ_IOCTL_SYSTEM_INFO |
| SNDRV_SEQ_IOCTL_RUNNING_MODE | ioctl（dir=W） | type='S' nr=0x04 size=int | include/uapi/sound/asequencer.h | AI 可经 ioctl 控制该设备 | 625:SNDRV_SEQ_IOCTL_RUNNING_MODE | SNDRV_SEQ_IOCTL_RUNNING_MODE |
| SNDRV_SEQ_IOCTL_USER_PVERSION | ioctl（dir=W） | type='S' nr=0x04 size=int | include/uapi/sound/asequencer.h | AI 可经 ioctl 控制该设备 | 626:SNDRV_SEQ_IOCTL_USER_PVERSION | SNDRV_SEQ_IOCTL_USER_PVERSION |
| SNDRV_HWDEP_IOCTL_PVERSION | ioctl（dir=R） | type='H' nr=0x02 size=struct snd_hwdep_dsp_status | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 134:SNDRV_HWDEP_IOCTL_PVERSION | SNDRV_HWDEP_IOCTL_PVERSION |
| SNDRV_HWDEP_IOCTL_INFO | ioctl（dir=R） | type='H' nr=0x02 size=struct snd_hwdep_dsp_status | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 135:SNDRV_HWDEP_IOCTL_INFO | SNDRV_HWDEP_IOCTL_INFO |
| SNDRV_HWDEP_IOCTL_DSP_STATUS | ioctl（dir=R） | type='H' nr=0x02 size=struct snd_hwdep_dsp_status | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 136:SNDRV_HWDEP_IOCTL_DSP_STATUS | SNDRV_HWDEP_IOCTL_DSP_STATUS |
| SNDRV_HWDEP_IOCTL_DSP_LOAD | ioctl（dir=W） | type='H' nr=0x03 size=struct snd_hwdep_dsp_image | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 137:SNDRV_HWDEP_IOCTL_DSP_LOAD | SNDRV_HWDEP_IOCTL_DSP_LOAD |
| SNDRV_CHMAP_POSITION_MASK | ioctl（dir=R） | type='A' nr=0x00 size=int | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 671:SNDRV_CHMAP_POSITION_MASK | SNDRV_CHMAP_POSITION_MASK |
| SNDRV_CHMAP_PHASE_INVERSE | ioctl（dir=R） | type='A' nr=0x00 size=int | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 672:SNDRV_CHMAP_PHASE_INVERSE | SNDRV_CHMAP_PHASE_INVERSE |
| SNDRV_CHMAP_DRIVER_SPEC | ioctl（dir=R） | type='A' nr=0x00 size=int | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 673:SNDRV_CHMAP_DRIVER_SPEC | SNDRV_CHMAP_DRIVER_SPEC |
| SNDRV_PCM_IOCTL_PVERSION | ioctl（dir=R） | type='A' nr=0x00 size=int | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 675:SNDRV_PCM_IOCTL_PVERSION | SNDRV_PCM_IOCTL_PVERSION |
| SNDRV_PCM_IOCTL_INFO | ioctl（dir=R） | type='A' nr=0x01 size=struct snd_pcm_info | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 676:SNDRV_PCM_IOCTL_INFO | SNDRV_PCM_IOCTL_INFO |
| SNDRV_PCM_IOCTL_TSTAMP | ioctl（dir=W） | type='A' nr=0x02 size=int | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 677:SNDRV_PCM_IOCTL_TSTAMP | SNDRV_PCM_IOCTL_TSTAMP |
| SNDRV_PCM_IOCTL_TTSTAMP | ioctl（dir=W） | type='A' nr=0x03 size=int | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 678:SNDRV_PCM_IOCTL_TTSTAMP | SNDRV_PCM_IOCTL_TTSTAMP |
| SNDRV_PCM_IOCTL_USER_PVERSION | ioctl（dir=W） | type='A' nr=0x04 size=int | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 679:SNDRV_PCM_IOCTL_USER_PVERSION | SNDRV_PCM_IOCTL_USER_PVERSION |
| SNDRV_PCM_IOCTL_HW_REFINE | ioctl（dir=-） | type='A' nr=0x12 size=0 | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 680:SNDRV_PCM_IOCTL_HW_REFINE | SNDRV_PCM_IOCTL_HW_REFINE |
| SNDRV_PCM_IOCTL_HW_PARAMS | ioctl（dir=-） | type='A' nr=0x12 size=0 | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 681:SNDRV_PCM_IOCTL_HW_PARAMS | SNDRV_PCM_IOCTL_HW_PARAMS |
| SNDRV_PCM_IOCTL_HW_FREE | ioctl（dir=-） | type='A' nr=0x12 size=0 | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 682:SNDRV_PCM_IOCTL_HW_FREE | SNDRV_PCM_IOCTL_HW_FREE |
| SNDRV_PCM_IOCTL_SW_PARAMS | ioctl（dir=R） | type='A' nr=0x20 size=struct snd_pcm_status | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 683:SNDRV_PCM_IOCTL_SW_PARAMS | SNDRV_PCM_IOCTL_SW_PARAMS |
| SNDRV_PCM_IOCTL_STATUS | ioctl（dir=R） | type='A' nr=0x20 size=struct snd_pcm_status | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 684:SNDRV_PCM_IOCTL_STATUS | SNDRV_PCM_IOCTL_STATUS |
| SNDRV_PCM_IOCTL_DELAY | ioctl（dir=R） | type='A' nr=0x21 size=snd_pcm_sframes_t | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 685:SNDRV_PCM_IOCTL_DELAY | SNDRV_PCM_IOCTL_DELAY |
| SNDRV_PCM_IOCTL_HWSYNC | ioctl（dir=-） | type='A' nr=0x22 size=0 | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 686:SNDRV_PCM_IOCTL_HWSYNC | SNDRV_PCM_IOCTL_HWSYNC |
| __SNDRV_PCM_IOCTL_SYNC_PTR | ioctl（dir=R） | type='A' nr=0x32 size=struct snd_pcm_channel_info | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 687:__SNDRV_PCM_IOCTL_SYNC_PTR | __SNDRV_PCM_IOCTL_SYNC_PTR |
| __SNDRV_PCM_IOCTL_SYNC_PTR64 | ioctl（dir=R） | type='A' nr=0x32 size=struct snd_pcm_channel_info | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 688:__SNDRV_PCM_IOCTL_SYNC_PTR64 | __SNDRV_PCM_IOCTL_SYNC_PTR64 |
| SNDRV_PCM_IOCTL_SYNC_PTR | ioctl（dir=R） | type='A' nr=0x32 size=struct snd_pcm_channel_info | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 689:SNDRV_PCM_IOCTL_SYNC_PTR | SNDRV_PCM_IOCTL_SYNC_PTR |
| SNDRV_PCM_IOCTL_STATUS_EXT | ioctl（dir=R） | type='A' nr=0x32 size=struct snd_pcm_channel_info | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 690:SNDRV_PCM_IOCTL_STATUS_EXT | SNDRV_PCM_IOCTL_STATUS_EXT |
| SNDRV_PCM_IOCTL_CHANNEL_INFO | ioctl（dir=R） | type='A' nr=0x32 size=struct snd_pcm_channel_info | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 691:SNDRV_PCM_IOCTL_CHANNEL_INFO | SNDRV_PCM_IOCTL_CHANNEL_INFO |
| SNDRV_PCM_IOCTL_PREPARE | ioctl（dir=-） | type='A' nr=0x40 size=0 | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 692:SNDRV_PCM_IOCTL_PREPARE | SNDRV_PCM_IOCTL_PREPARE |
| SNDRV_PCM_IOCTL_RESET | ioctl（dir=-） | type='A' nr=0x41 size=0 | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 693:SNDRV_PCM_IOCTL_RESET | SNDRV_PCM_IOCTL_RESET |
| SNDRV_PCM_IOCTL_START | ioctl（dir=-） | type='A' nr=0x42 size=0 | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 694:SNDRV_PCM_IOCTL_START | SNDRV_PCM_IOCTL_START |
| SNDRV_PCM_IOCTL_DROP | ioctl（dir=-） | type='A' nr=0x43 size=0 | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 695:SNDRV_PCM_IOCTL_DROP | SNDRV_PCM_IOCTL_DROP |
| SNDRV_PCM_IOCTL_DRAIN | ioctl（dir=-） | type='A' nr=0x44 size=0 | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 696:SNDRV_PCM_IOCTL_DRAIN | SNDRV_PCM_IOCTL_DRAIN |
| SNDRV_PCM_IOCTL_PAUSE | ioctl（dir=W） | type='A' nr=0x45 size=int | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 697:SNDRV_PCM_IOCTL_PAUSE | SNDRV_PCM_IOCTL_PAUSE |
| SNDRV_PCM_IOCTL_REWIND | ioctl（dir=W） | type='A' nr=0x46 size=snd_pcm_uframes_t | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 698:SNDRV_PCM_IOCTL_REWIND | SNDRV_PCM_IOCTL_REWIND |
| SNDRV_PCM_IOCTL_RESUME | ioctl（dir=-） | type='A' nr=0x47 size=0 | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 699:SNDRV_PCM_IOCTL_RESUME | SNDRV_PCM_IOCTL_RESUME |
| SNDRV_PCM_IOCTL_XRUN | ioctl（dir=-） | type='A' nr=0x48 size=0 | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 700:SNDRV_PCM_IOCTL_XRUN | SNDRV_PCM_IOCTL_XRUN |
| SNDRV_PCM_IOCTL_FORWARD | ioctl（dir=W） | type='A' nr=0x49 size=snd_pcm_uframes_t | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 701:SNDRV_PCM_IOCTL_FORWARD | SNDRV_PCM_IOCTL_FORWARD |
| SNDRV_PCM_IOCTL_WRITEI_FRAMES | ioctl（dir=W） | type='A' nr=0x50 size=struct snd_xferi | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 702:SNDRV_PCM_IOCTL_WRITEI_FRAMES | SNDRV_PCM_IOCTL_WRITEI_FRAMES |
| SNDRV_PCM_IOCTL_READI_FRAMES | ioctl（dir=R） | type='A' nr=0x51 size=struct snd_xferi | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 703:SNDRV_PCM_IOCTL_READI_FRAMES | SNDRV_PCM_IOCTL_READI_FRAMES |
| SNDRV_PCM_IOCTL_WRITEN_FRAMES | ioctl（dir=W） | type='A' nr=0x52 size=struct snd_xfern | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 704:SNDRV_PCM_IOCTL_WRITEN_FRAMES | SNDRV_PCM_IOCTL_WRITEN_FRAMES |
| SNDRV_PCM_IOCTL_READN_FRAMES | ioctl（dir=R） | type='A' nr=0x53 size=struct snd_xfern | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 705:SNDRV_PCM_IOCTL_READN_FRAMES | SNDRV_PCM_IOCTL_READN_FRAMES |
| SNDRV_PCM_IOCTL_LINK | ioctl（dir=W） | type='A' nr=0x60 size=int | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 706:SNDRV_PCM_IOCTL_LINK | SNDRV_PCM_IOCTL_LINK |
| SNDRV_PCM_IOCTL_UNLINK | ioctl（dir=-） | type='A' nr=0x61 size=0 | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 707:SNDRV_PCM_IOCTL_UNLINK | SNDRV_PCM_IOCTL_UNLINK |
| SNDRV_RAWMIDI_IOCTL_PVERSION | ioctl（dir=R） | type='W' nr=0x00 size=int | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 861:SNDRV_RAWMIDI_IOCTL_PVERSION | SNDRV_RAWMIDI_IOCTL_PVERSION |
| SNDRV_RAWMIDI_IOCTL_INFO | ioctl（dir=R） | type='W' nr=0x01 size=struct snd_rawmidi_info | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 862:SNDRV_RAWMIDI_IOCTL_INFO | SNDRV_RAWMIDI_IOCTL_INFO |
| SNDRV_RAWMIDI_IOCTL_USER_PVERSION | ioctl（dir=W） | type='W' nr=0x02 size=int | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 863:SNDRV_RAWMIDI_IOCTL_USER_PVERSION | SNDRV_RAWMIDI_IOCTL_USER_PVERSION |
| SNDRV_RAWMIDI_IOCTL_PARAMS | ioctl（dir=W） | type='W' nr=0x30 size=int | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 864:SNDRV_RAWMIDI_IOCTL_PARAMS | SNDRV_RAWMIDI_IOCTL_PARAMS |
| SNDRV_RAWMIDI_IOCTL_STATUS | ioctl（dir=W） | type='W' nr=0x30 size=int | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 865:SNDRV_RAWMIDI_IOCTL_STATUS | SNDRV_RAWMIDI_IOCTL_STATUS |
| SNDRV_RAWMIDI_IOCTL_DROP | ioctl（dir=W） | type='W' nr=0x30 size=int | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 866:SNDRV_RAWMIDI_IOCTL_DROP | SNDRV_RAWMIDI_IOCTL_DROP |
| SNDRV_RAWMIDI_IOCTL_DRAIN | ioctl（dir=W） | type='W' nr=0x31 size=int | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 867:SNDRV_RAWMIDI_IOCTL_DRAIN | SNDRV_RAWMIDI_IOCTL_DRAIN |
| SNDRV_UMP_IOCTL_ENDPOINT_INFO | ioctl（dir=R） | type='W' nr=0x40 size=struct snd_ump_endpoint_info | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 869:SNDRV_UMP_IOCTL_ENDPOINT_INFO | SNDRV_UMP_IOCTL_ENDPOINT_INFO |
| SNDRV_UMP_IOCTL_BLOCK_INFO | ioctl（dir=R） | type='W' nr=0x41 size=struct snd_ump_block_info | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 870:SNDRV_UMP_IOCTL_BLOCK_INFO | SNDRV_UMP_IOCTL_BLOCK_INFO |
| SNDRV_TIMER_IOCTL_PVERSION | ioctl（dir=R） | type='T' nr=0x00 size=int | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 994:SNDRV_TIMER_IOCTL_PVERSION | SNDRV_TIMER_IOCTL_PVERSION |
| SNDRV_TIMER_IOCTL_NEXT_DEVICE | ioctl（dir=W） | type='T' nr=0x02 size=int | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 995:SNDRV_TIMER_IOCTL_NEXT_DEVICE | SNDRV_TIMER_IOCTL_NEXT_DEVICE |
| SNDRV_TIMER_IOCTL_TREAD_OLD | ioctl（dir=W） | type='T' nr=0x02 size=int | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 996:SNDRV_TIMER_IOCTL_TREAD_OLD | SNDRV_TIMER_IOCTL_TREAD_OLD |
| SNDRV_TIMER_IOCTL_GINFO | ioctl（dir=W） | type='T' nr=0x04 size=struct snd_timer_gparams | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 997:SNDRV_TIMER_IOCTL_GINFO | SNDRV_TIMER_IOCTL_GINFO |
| SNDRV_TIMER_IOCTL_GPARAMS | ioctl（dir=W） | type='T' nr=0x04 size=struct snd_timer_gparams | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 998:SNDRV_TIMER_IOCTL_GPARAMS | SNDRV_TIMER_IOCTL_GPARAMS |
| SNDRV_TIMER_IOCTL_GSTATUS | ioctl（dir=W） | type='T' nr=0x10 size=struct snd_timer_select | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 999:SNDRV_TIMER_IOCTL_GSTATUS | SNDRV_TIMER_IOCTL_GSTATUS |
| SNDRV_TIMER_IOCTL_SELECT | ioctl（dir=W） | type='T' nr=0x10 size=struct snd_timer_select | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1000:SNDRV_TIMER_IOCTL_SELECT | SNDRV_TIMER_IOCTL_SELECT |
| SNDRV_TIMER_IOCTL_INFO | ioctl（dir=R） | type='T' nr=0x11 size=struct snd_timer_info | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1001:SNDRV_TIMER_IOCTL_INFO | SNDRV_TIMER_IOCTL_INFO |
| SNDRV_TIMER_IOCTL_PARAMS | ioctl（dir=W） | type='T' nr=0x12 size=struct snd_timer_params | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1002:SNDRV_TIMER_IOCTL_PARAMS | SNDRV_TIMER_IOCTL_PARAMS |
| SNDRV_TIMER_IOCTL_STATUS | ioctl（dir=R） | type='T' nr=0x14 size=struct snd_timer_status | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1003:SNDRV_TIMER_IOCTL_STATUS | SNDRV_TIMER_IOCTL_STATUS |
| SNDRV_TIMER_IOCTL_START | ioctl（dir=-） | type='T' nr=0xa0 size=0 | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1005:SNDRV_TIMER_IOCTL_START | SNDRV_TIMER_IOCTL_START |
| SNDRV_TIMER_IOCTL_STOP | ioctl（dir=-） | type='T' nr=0xa1 size=0 | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1006:SNDRV_TIMER_IOCTL_STOP | SNDRV_TIMER_IOCTL_STOP |
| SNDRV_TIMER_IOCTL_CONTINUE | ioctl（dir=-） | type='T' nr=0xa2 size=0 | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1007:SNDRV_TIMER_IOCTL_CONTINUE | SNDRV_TIMER_IOCTL_CONTINUE |
| SNDRV_TIMER_IOCTL_PAUSE | ioctl（dir=-） | type='T' nr=0xa3 size=0 | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1008:SNDRV_TIMER_IOCTL_PAUSE | SNDRV_TIMER_IOCTL_PAUSE |
| SNDRV_TIMER_IOCTL_TREAD64 | ioctl（dir=W） | type='T' nr=0xa4 size=int | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1009:SNDRV_TIMER_IOCTL_TREAD64 | SNDRV_TIMER_IOCTL_TREAD64 |
| SNDRV_TIMER_IOCTL_CREATE | ioctl（dir=-） | type='T' nr=0xa6 size=0 | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1010:SNDRV_TIMER_IOCTL_CREATE | SNDRV_TIMER_IOCTL_CREATE |
| SNDRV_TIMER_IOCTL_TRIGGER | ioctl（dir=-） | type='T' nr=0xa6 size=0 | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1011:SNDRV_TIMER_IOCTL_TRIGGER | SNDRV_TIMER_IOCTL_TRIGGER |
| SNDRV_CTL_IOCTL_PVERSION | ioctl（dir=R） | type='U' nr=0x00 size=int | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1199:SNDRV_CTL_IOCTL_PVERSION | SNDRV_CTL_IOCTL_PVERSION |
| SNDRV_CTL_IOCTL_CARD_INFO | ioctl（dir=R） | type='U' nr=0x01 size=struct snd_ctl_card_info | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1200:SNDRV_CTL_IOCTL_CARD_INFO | SNDRV_CTL_IOCTL_CARD_INFO |
| SNDRV_CTL_IOCTL_ELEM_LIST | ioctl（dir=W） | type='U' nr=0x14 size=struct snd_ctl_elem_id | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1201:SNDRV_CTL_IOCTL_ELEM_LIST | SNDRV_CTL_IOCTL_ELEM_LIST |
| SNDRV_CTL_IOCTL_ELEM_INFO | ioctl（dir=W） | type='U' nr=0x14 size=struct snd_ctl_elem_id | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1202:SNDRV_CTL_IOCTL_ELEM_INFO | SNDRV_CTL_IOCTL_ELEM_INFO |
| SNDRV_CTL_IOCTL_ELEM_READ | ioctl（dir=W） | type='U' nr=0x14 size=struct snd_ctl_elem_id | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1203:SNDRV_CTL_IOCTL_ELEM_READ | SNDRV_CTL_IOCTL_ELEM_READ |
| SNDRV_CTL_IOCTL_ELEM_WRITE | ioctl（dir=W） | type='U' nr=0x14 size=struct snd_ctl_elem_id | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1204:SNDRV_CTL_IOCTL_ELEM_WRITE | SNDRV_CTL_IOCTL_ELEM_WRITE |
| SNDRV_CTL_IOCTL_ELEM_LOCK | ioctl（dir=W） | type='U' nr=0x14 size=struct snd_ctl_elem_id | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1205:SNDRV_CTL_IOCTL_ELEM_LOCK | SNDRV_CTL_IOCTL_ELEM_LOCK |
| SNDRV_CTL_IOCTL_ELEM_UNLOCK | ioctl（dir=W） | type='U' nr=0x15 size=struct snd_ctl_elem_id | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1206:SNDRV_CTL_IOCTL_ELEM_UNLOCK | SNDRV_CTL_IOCTL_ELEM_UNLOCK |
| SNDRV_CTL_IOCTL_ELEM_REMOVE | ioctl（dir=R） | type='U' nr=0x21 size=struct snd_hwdep_info | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1210:SNDRV_CTL_IOCTL_ELEM_REMOVE | SNDRV_CTL_IOCTL_ELEM_REMOVE |
| SNDRV_CTL_IOCTL_TLV_READ | ioctl（dir=R） | type='U' nr=0x21 size=struct snd_hwdep_info | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1211:SNDRV_CTL_IOCTL_TLV_READ | SNDRV_CTL_IOCTL_TLV_READ |
| SNDRV_CTL_IOCTL_TLV_WRITE | ioctl（dir=R） | type='U' nr=0x21 size=struct snd_hwdep_info | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1212:SNDRV_CTL_IOCTL_TLV_WRITE | SNDRV_CTL_IOCTL_TLV_WRITE |
| SNDRV_CTL_IOCTL_TLV_COMMAND | ioctl（dir=R） | type='U' nr=0x21 size=struct snd_hwdep_info | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1213:SNDRV_CTL_IOCTL_TLV_COMMAND | SNDRV_CTL_IOCTL_TLV_COMMAND |
| SNDRV_CTL_IOCTL_HWDEP_NEXT_DEVICE | ioctl（dir=R） | type='U' nr=0x21 size=struct snd_hwdep_info | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1214:SNDRV_CTL_IOCTL_HWDEP_NEXT_DEVICE | SNDRV_CTL_IOCTL_HWDEP_NEXT_DEVICE |
| SNDRV_CTL_IOCTL_HWDEP_INFO | ioctl（dir=R） | type='U' nr=0x21 size=struct snd_hwdep_info | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1215:SNDRV_CTL_IOCTL_HWDEP_INFO | SNDRV_CTL_IOCTL_HWDEP_INFO |
| SNDRV_CTL_IOCTL_PCM_NEXT_DEVICE | ioctl（dir=R） | type='U' nr=0x30 size=int | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1216:SNDRV_CTL_IOCTL_PCM_NEXT_DEVICE | SNDRV_CTL_IOCTL_PCM_NEXT_DEVICE |
| SNDRV_CTL_IOCTL_PCM_INFO | ioctl（dir=W） | type='U' nr=0x32 size=int | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1217:SNDRV_CTL_IOCTL_PCM_INFO | SNDRV_CTL_IOCTL_PCM_INFO |
| SNDRV_CTL_IOCTL_PCM_PREFER_SUBDEVICE | ioctl（dir=W） | type='U' nr=0x32 size=int | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1218:SNDRV_CTL_IOCTL_PCM_PREFER_SUBDEVICE | SNDRV_CTL_IOCTL_PCM_PREFER_SUBDEVICE |
| SNDRV_CTL_IOCTL_RAWMIDI_NEXT_DEVICE | ioctl（dir=W） | type='U' nr=0x42 size=int | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1219:SNDRV_CTL_IOCTL_RAWMIDI_NEXT_DEVICE | SNDRV_CTL_IOCTL_RAWMIDI_NEXT_DEVICE |
| SNDRV_CTL_IOCTL_RAWMIDI_INFO | ioctl（dir=W） | type='U' nr=0x42 size=int | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1220:SNDRV_CTL_IOCTL_RAWMIDI_INFO | SNDRV_CTL_IOCTL_RAWMIDI_INFO |
| SNDRV_CTL_IOCTL_RAWMIDI_PREFER_SUBDEVICE | ioctl（dir=W） | type='U' nr=0x42 size=int | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1221:SNDRV_CTL_IOCTL_RAWMIDI_PREFER_SUBDEVICE | SNDRV_CTL_IOCTL_RAWMIDI_PREFER_SUBDEVICE |
| SNDRV_CTL_IOCTL_UMP_NEXT_DEVICE | ioctl（dir=R） | type='U' nr=0xd1 size=int | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1222:SNDRV_CTL_IOCTL_UMP_NEXT_DEVICE | SNDRV_CTL_IOCTL_UMP_NEXT_DEVICE |
| SNDRV_CTL_IOCTL_UMP_ENDPOINT_INFO | ioctl（dir=R） | type='U' nr=0xd1 size=int | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1223:SNDRV_CTL_IOCTL_UMP_ENDPOINT_INFO | SNDRV_CTL_IOCTL_UMP_ENDPOINT_INFO |
| SNDRV_CTL_IOCTL_UMP_BLOCK_INFO | ioctl（dir=R） | type='U' nr=0xd1 size=int | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1224:SNDRV_CTL_IOCTL_UMP_BLOCK_INFO | SNDRV_CTL_IOCTL_UMP_BLOCK_INFO |
| SNDRV_CTL_IOCTL_POWER | ioctl（dir=R） | type='U' nr=0xd1 size=int | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1225:SNDRV_CTL_IOCTL_POWER | SNDRV_CTL_IOCTL_POWER |
| SNDRV_CTL_IOCTL_POWER_STATE | ioctl（dir=R） | type='U' nr=0xd1 size=int | include/uapi/sound/asound.h | AI 可经 ioctl 控制该设备 | 1226:SNDRV_CTL_IOCTL_POWER_STATE | SNDRV_CTL_IOCTL_POWER_STATE |
| SNDRV_DM_FM_IOCTL_INFO | ioctl（dir=R） | type='H' nr=0x20 size=struct snd_dm_fm_info | include/uapi/sound/asound_fm.h | AI 可经 ioctl 控制该设备 | 85:SNDRV_DM_FM_IOCTL_INFO | SNDRV_DM_FM_IOCTL_INFO |
| SNDRV_DM_FM_IOCTL_RESET | ioctl（dir=W） | type='H' nr=0x22 size=struct snd_dm_fm_note | include/uapi/sound/asound_fm.h | AI 可经 ioctl 控制该设备 | 86:SNDRV_DM_FM_IOCTL_RESET | SNDRV_DM_FM_IOCTL_RESET |
| SNDRV_DM_FM_IOCTL_PLAY_NOTE | ioctl（dir=W） | type='H' nr=0x22 size=struct snd_dm_fm_note | include/uapi/sound/asound_fm.h | AI 可经 ioctl 控制该设备 | 87:SNDRV_DM_FM_IOCTL_PLAY_NOTE | SNDRV_DM_FM_IOCTL_PLAY_NOTE |
| SNDRV_DM_FM_IOCTL_SET_VOICE | ioctl（dir=W） | type='H' nr=0x23 size=struct snd_dm_fm_voice | include/uapi/sound/asound_fm.h | AI 可经 ioctl 控制该设备 | 88:SNDRV_DM_FM_IOCTL_SET_VOICE | SNDRV_DM_FM_IOCTL_SET_VOICE |
| SNDRV_DM_FM_IOCTL_SET_PARAMS | ioctl（dir=W） | type='H' nr=0x24 size=struct snd_dm_fm_params | include/uapi/sound/asound_fm.h | AI 可经 ioctl 控制该设备 | 89:SNDRV_DM_FM_IOCTL_SET_PARAMS | SNDRV_DM_FM_IOCTL_SET_PARAMS |
| SNDRV_DM_FM_IOCTL_SET_MODE | ioctl（dir=W） | type='H' nr=0x25 size=int | include/uapi/sound/asound_fm.h | AI 可经 ioctl 控制该设备 | 90:SNDRV_DM_FM_IOCTL_SET_MODE | SNDRV_DM_FM_IOCTL_SET_MODE |
| SNDRV_DM_FM_IOCTL_SET_CONNECTION | ioctl（dir=W） | type='H' nr=0x26 size=int | include/uapi/sound/asound_fm.h | AI 可经 ioctl 控制该设备 | 92:SNDRV_DM_FM_IOCTL_SET_CONNECTION | SNDRV_DM_FM_IOCTL_SET_CONNECTION |
| SNDRV_COMPRESS_IOCTL_VERSION | ioctl（dir=R） | type='C' nr=0x00 size=int | include/uapi/sound/compress_offload.h | AI 可经 ioctl 控制该设备 | 231:SNDRV_COMPRESS_IOCTL_VERSION | SNDRV_COMPRESS_IOCTL_VERSION |
| SNDRV_COMPRESS_GET_CAPS | ioctl（dir=W） | type='C' nr=0x12 size=struct snd_compr_params | include/uapi/sound/compress_offload.h | AI 可经 ioctl 控制该设备 | 232:SNDRV_COMPRESS_GET_CAPS | SNDRV_COMPRESS_GET_CAPS |
| SNDRV_COMPRESS_GET_CODEC_CAPS | ioctl（dir=W） | type='C' nr=0x12 size=struct snd_compr_params | include/uapi/sound/compress_offload.h | AI 可经 ioctl 控制该设备 | 233:SNDRV_COMPRESS_GET_CODEC_CAPS | SNDRV_COMPRESS_GET_CODEC_CAPS |
| SNDRV_COMPRESS_SET_PARAMS | ioctl（dir=W） | type='C' nr=0x12 size=struct snd_compr_params | include/uapi/sound/compress_offload.h | AI 可经 ioctl 控制该设备 | 235:SNDRV_COMPRESS_SET_PARAMS | SNDRV_COMPRESS_SET_PARAMS |
| SNDRV_COMPRESS_GET_PARAMS | ioctl（dir=R） | type='C' nr=0x13 size=struct snd_codec | include/uapi/sound/compress_offload.h | AI 可经 ioctl 控制该设备 | 236:SNDRV_COMPRESS_GET_PARAMS | SNDRV_COMPRESS_GET_PARAMS |
| SNDRV_COMPRESS_SET_METADATA | ioctl（dir=W） | type='C' nr=0x14 size=\ 						 struct snd_compr_metadata | include/uapi/sound/compress_offload.h | AI 可经 ioctl 控制该设备 | 237:SNDRV_COMPRESS_SET_METADATA | SNDRV_COMPRESS_SET_METADATA |
| SNDRV_COMPRESS_GET_METADATA | ioctl（dir=R） | type='C' nr=0x20 size=struct snd_compr_tstamp | include/uapi/sound/compress_offload.h | AI 可经 ioctl 控制该设备 | 239:SNDRV_COMPRESS_GET_METADATA | SNDRV_COMPRESS_GET_METADATA |
| SNDRV_COMPRESS_TSTAMP | ioctl（dir=R） | type='C' nr=0x20 size=struct snd_compr_tstamp | include/uapi/sound/compress_offload.h | AI 可经 ioctl 控制该设备 | 241:SNDRV_COMPRESS_TSTAMP | SNDRV_COMPRESS_TSTAMP |
| SNDRV_COMPRESS_AVAIL | ioctl（dir=R） | type='C' nr=0x21 size=struct snd_compr_avail | include/uapi/sound/compress_offload.h | AI 可经 ioctl 控制该设备 | 242:SNDRV_COMPRESS_AVAIL | SNDRV_COMPRESS_AVAIL |
| SNDRV_COMPRESS_TSTAMP64 | ioctl（dir=R） | type='C' nr=0x22 size=struct snd_compr_tstamp64 | include/uapi/sound/compress_offload.h | AI 可经 ioctl 控制该设备 | 243:SNDRV_COMPRESS_TSTAMP64 | SNDRV_COMPRESS_TSTAMP64 |
| SNDRV_COMPRESS_AVAIL64 | ioctl（dir=R） | type='C' nr=0x23 size=struct snd_compr_avail64 | include/uapi/sound/compress_offload.h | AI 可经 ioctl 控制该设备 | 244:SNDRV_COMPRESS_AVAIL64 | SNDRV_COMPRESS_AVAIL64 |
| SNDRV_COMPRESS_PAUSE | ioctl（dir=-） | type='C' nr=0x30 size=0 | include/uapi/sound/compress_offload.h | AI 可经 ioctl 控制该设备 | 245:SNDRV_COMPRESS_PAUSE | SNDRV_COMPRESS_PAUSE |
| SNDRV_COMPRESS_RESUME | ioctl（dir=-） | type='C' nr=0x31 size=0 | include/uapi/sound/compress_offload.h | AI 可经 ioctl 控制该设备 | 246:SNDRV_COMPRESS_RESUME | SNDRV_COMPRESS_RESUME |
| SNDRV_COMPRESS_START | ioctl（dir=-） | type='C' nr=0x32 size=0 | include/uapi/sound/compress_offload.h | AI 可经 ioctl 控制该设备 | 247:SNDRV_COMPRESS_START | SNDRV_COMPRESS_START |
| SNDRV_COMPRESS_STOP | ioctl（dir=-） | type='C' nr=0x33 size=0 | include/uapi/sound/compress_offload.h | AI 可经 ioctl 控制该设备 | 248:SNDRV_COMPRESS_STOP | SNDRV_COMPRESS_STOP |
| SNDRV_COMPRESS_DRAIN | ioctl（dir=-） | type='C' nr=0x34 size=0 | include/uapi/sound/compress_offload.h | AI 可经 ioctl 控制该设备 | 249:SNDRV_COMPRESS_DRAIN | SNDRV_COMPRESS_DRAIN |
| SNDRV_COMPRESS_NEXT_TRACK | ioctl（dir=-） | type='C' nr=0x35 size=0 | include/uapi/sound/compress_offload.h | AI 可经 ioctl 控制该设备 | 250:SNDRV_COMPRESS_NEXT_TRACK | SNDRV_COMPRESS_NEXT_TRACK |
| SNDRV_COMPRESS_PARTIAL_DRAIN | ioctl（dir=-） | type='C' nr=0x36 size=0 | include/uapi/sound/compress_offload.h | AI 可经 ioctl 控制该设备 | 251:SNDRV_COMPRESS_PARTIAL_DRAIN | SNDRV_COMPRESS_PARTIAL_DRAIN |
| SNDRV_COMPRESS_TASK_CREATE | ioctl（dir=W） | type='C' nr=0x61 size=__u64 | include/uapi/sound/compress_offload.h | AI 可经 ioctl 控制该设备 | 254:SNDRV_COMPRESS_TASK_CREATE | SNDRV_COMPRESS_TASK_CREATE |
| SNDRV_COMPRESS_TASK_FREE | ioctl（dir=W） | type='C' nr=0x61 size=__u64 | include/uapi/sound/compress_offload.h | AI 可经 ioctl 控制该设备 | 255:SNDRV_COMPRESS_TASK_FREE | SNDRV_COMPRESS_TASK_FREE |
| SNDRV_COMPRESS_TASK_START | ioctl（dir=W） | type='C' nr=0x63 size=__u64 | include/uapi/sound/compress_offload.h | AI 可经 ioctl 控制该设备 | 256:SNDRV_COMPRESS_TASK_START | SNDRV_COMPRESS_TASK_START |
| SNDRV_COMPRESS_TASK_STOP | ioctl（dir=W） | type='C' nr=0x63 size=__u64 | include/uapi/sound/compress_offload.h | AI 可经 ioctl 控制该设备 | 257:SNDRV_COMPRESS_TASK_STOP | SNDRV_COMPRESS_TASK_STOP |
| FCP_HWDEP_MINOR | ioctl（dir=R） | type='S' nr=0x60 size=int | include/uapi/sound/fcp.h | AI 可经 ioctl 控制该设备 | 62:FCP_HWDEP_MINOR | FCP_HWDEP_MINOR |
| FCP_HWDEP_SUBMINOR | ioctl（dir=R） | type='S' nr=0x60 size=int | include/uapi/sound/fcp.h | AI 可经 ioctl 控制该设备 | 63:FCP_HWDEP_SUBMINOR | FCP_HWDEP_SUBMINOR |
| FCP_HWDEP_VERSION | ioctl（dir=R） | type='S' nr=0x60 size=int | include/uapi/sound/fcp.h | AI 可经 ioctl 控制该设备 | 65:FCP_HWDEP_VERSION | FCP_HWDEP_VERSION |
| FCP_IOCTL_PVERSION | ioctl（dir=R） | type='S' nr=0x60 size=int | include/uapi/sound/fcp.h | AI 可经 ioctl 控制该设备 | 75:FCP_IOCTL_PVERSION | FCP_IOCTL_PVERSION |
| FCP_IOCTL_CMD | ioctl（dir=W） | type='S' nr=0x66 size=struct fcp_meter_map | include/uapi/sound/fcp.h | AI 可经 ioctl 控制该设备 | 103:FCP_IOCTL_CMD | FCP_IOCTL_CMD |
| FCP_IOCTL_SET_METER_MAP | ioctl（dir=W） | type='S' nr=0x66 size=struct fcp_meter_map | include/uapi/sound/fcp.h | AI 可经 ioctl 控制该设备 | 111:FCP_IOCTL_SET_METER_MAP | FCP_IOCTL_SET_METER_MAP |
| FCP_IOCTL_SET_METER_LABELS | ioctl（dir=W） | type='S' nr=0x67 size=struct fcp_meter_labels | include/uapi/sound/fcp.h | AI 可经 ioctl 控制该设备 | 118:FCP_IOCTL_SET_METER_LABELS | FCP_IOCTL_SET_METER_LABELS |
| SNDRV_FIREWIRE_IOCTL_GET_INFO | ioctl（dir=R） | type='H' nr=0xf8 size=struct snd_firewire_get_info | include/uapi/sound/firewire.h | AI 可经 ioctl 控制该设备 | 113:SNDRV_FIREWIRE_IOCTL_GET_INFO | SNDRV_FIREWIRE_IOCTL_GET_INFO |
| SNDRV_FIREWIRE_IOCTL_LOCK | ioctl（dir=-） | type='H' nr=0xf9 size=0 | include/uapi/sound/firewire.h | AI 可经 ioctl 控制该设备 | 114:SNDRV_FIREWIRE_IOCTL_LOCK | SNDRV_FIREWIRE_IOCTL_LOCK |
| SNDRV_FIREWIRE_IOCTL_UNLOCK | ioctl（dir=-） | type='H' nr=0xfa size=0 | include/uapi/sound/firewire.h | AI 可经 ioctl 控制该设备 | 115:SNDRV_FIREWIRE_IOCTL_UNLOCK | SNDRV_FIREWIRE_IOCTL_UNLOCK |
| SNDRV_FIREWIRE_IOCTL_TASCAM_STATE | ioctl（dir=R） | type='H' nr=0xfb size=struct snd_firewire_tascam_state | include/uapi/sound/firewire.h | AI 可经 ioctl 控制该设备 | 116:SNDRV_FIREWIRE_IOCTL_TASCAM_STATE | SNDRV_FIREWIRE_IOCTL_TASCAM_STATE |
| SNDRV_FIREWIRE_IOCTL_MOTU_REGISTER_DSP_METER | ioctl（dir=R） | type='H' nr=0xfc size=struct snd_firewire_motu_register_dsp_meter | include/uapi/sound/firewire.h | AI 可经 ioctl 控制该设备 | 117:SNDRV_FIREWIRE_IOCTL_MOTU_REGISTER_DSP_METER | SNDRV_FIREWIRE_IOCTL_MOTU_REGISTER_DSP_METER |
| SNDRV_FIREWIRE_IOCTL_MOTU_COMMAND_DSP_METER | ioctl（dir=R） | type='H' nr=0xfd size=struct snd_firewire_motu_command_dsp_meter | include/uapi/sound/firewire.h | AI 可经 ioctl 控制该设备 | 118:SNDRV_FIREWIRE_IOCTL_MOTU_COMMAND_DSP_METER | SNDRV_FIREWIRE_IOCTL_MOTU_COMMAND_DSP_METER |
| SNDRV_FIREWIRE_IOCTL_MOTU_REGISTER_DSP_PARAMETER | ioctl（dir=R） | type='H' nr=0xfe size=struct snd_firewire_motu_register_dsp_parameter | include/uapi/sound/firewire.h | AI 可经 ioctl 控制该设备 | 119:SNDRV_FIREWIRE_IOCTL_MOTU_REGISTER_DSP_PARAMETER | SNDRV_FIREWIRE_IOCTL_MOTU_REGISTER_DSP_PARAMETER |
| HDSP_MATRIX_MIXER_SIZE | ioctl（dir=R） | type='H' nr=0x40 size=struct hdsp_peak_rms | include/uapi/sound/hdsp.h | AI 可经 ioctl 控制该设备 | 13:HDSP_MATRIX_MIXER_SIZE | HDSP_MATRIX_MIXER_SIZE |
| SNDRV_HDSP_IOCTL_GET_PEAK_RMS | ioctl（dir=R） | type='H' nr=0x40 size=struct hdsp_peak_rms | include/uapi/sound/hdsp.h | AI 可经 ioctl 控制该设备 | 34:SNDRV_HDSP_IOCTL_GET_PEAK_RMS | SNDRV_HDSP_IOCTL_GET_PEAK_RMS |
| SNDRV_HDSP_IOCTL_GET_CONFIG_INFO | ioctl（dir=R） | type='H' nr=0x41 size=struct hdsp_config_info | include/uapi/sound/hdsp.h | AI 可经 ioctl 控制该设备 | 62:SNDRV_HDSP_IOCTL_GET_CONFIG_INFO | SNDRV_HDSP_IOCTL_GET_CONFIG_INFO |
| SNDRV_HDSP_IOCTL_UPLOAD_FIRMWARE | ioctl（dir=W） | type='H' nr=0x42 size=struct hdsp_firmware | include/uapi/sound/hdsp.h | AI 可经 ioctl 控制该设备 | 68:SNDRV_HDSP_IOCTL_UPLOAD_FIRMWARE | SNDRV_HDSP_IOCTL_UPLOAD_FIRMWARE |
| SNDRV_HDSP_IOCTL_GET_VERSION | ioctl（dir=R） | type='H' nr=0x43 size=struct hdsp_version | include/uapi/sound/hdsp.h | AI 可经 ioctl 控制该设备 | 75:SNDRV_HDSP_IOCTL_GET_VERSION | SNDRV_HDSP_IOCTL_GET_VERSION |
| SNDRV_HDSP_IOCTL_GET_MIXER | ioctl（dir=R） | type='H' nr=0x44 size=struct hdsp_mixer | include/uapi/sound/hdsp.h | AI 可经 ioctl 控制该设备 | 81:SNDRV_HDSP_IOCTL_GET_MIXER | SNDRV_HDSP_IOCTL_GET_MIXER |
| SNDRV_HDSP_IOCTL_GET_9632_AEB | ioctl（dir=R） | type='H' nr=0x45 size=struct hdsp_9632_aeb | include/uapi/sound/hdsp.h | AI 可经 ioctl 控制该设备 | 88:SNDRV_HDSP_IOCTL_GET_9632_AEB | SNDRV_HDSP_IOCTL_GET_9632_AEB |
| SNDRV_HDSPM_IOCTL_GET_PEAK_RMS | ioctl（dir=R） | type='H' nr=0x42 size=struct hdspm_peak_rms | include/uapi/sound/hdspm.h | AI 可经 ioctl 控制该设备 | 45:SNDRV_HDSPM_IOCTL_GET_PEAK_RMS | SNDRV_HDSPM_IOCTL_GET_PEAK_RMS |
| SNDRV_HDSPM_IOCTL_GET_CONFIG | ioctl（dir=R） | type='H' nr=0x41 size=struct hdspm_config | include/uapi/sound/hdspm.h | AI 可经 ioctl 控制该设备 | 64:SNDRV_HDSPM_IOCTL_GET_CONFIG | SNDRV_HDSPM_IOCTL_GET_CONFIG |
| SNDRV_HDSPM_IOCTL_GET_LTC | ioctl（dir=R） | type='H' nr=0x46 size=struct hdspm_ltc | include/uapi/sound/hdspm.h | AI 可经 ioctl 控制该设备 | 104:SNDRV_HDSPM_IOCTL_GET_LTC | SNDRV_HDSPM_IOCTL_GET_LTC |
| SNDRV_HDSPM_IOCTL_GET_STATUS | ioctl（dir=R） | type='H' nr=0x47 size=struct hdspm_status | include/uapi/sound/hdspm.h | AI 可经 ioctl 控制该设备 | 161:SNDRV_HDSPM_IOCTL_GET_STATUS | SNDRV_HDSPM_IOCTL_GET_STATUS |
| HDSPM_ADDON_TCO | ioctl（dir=R） | type='H' nr=0x48 size=struct hdspm_version | include/uapi/sound/hdspm.h | AI 可经 ioctl 控制该设备 | 168:HDSPM_ADDON_TCO | HDSPM_ADDON_TCO |
| SNDRV_HDSPM_IOCTL_GET_VERSION | ioctl（dir=R） | type='H' nr=0x48 size=struct hdspm_version | include/uapi/sound/hdspm.h | AI 可经 ioctl 控制该设备 | 178:SNDRV_HDSPM_IOCTL_GET_VERSION | SNDRV_HDSPM_IOCTL_GET_VERSION |
| SNDRV_HDSPM_IOCTL_GET_MIXER | ioctl（dir=R） | type='H' nr=0x44 size=struct hdspm_mixer_ioctl | include/uapi/sound/hdspm.h | AI 可经 ioctl 控制该设备 | 209:SNDRV_HDSPM_IOCTL_GET_MIXER | SNDRV_HDSPM_IOCTL_GET_MIXER |
| SNDRV_SB_CSP_IOCTL_INFO | ioctl（dir=R） | type='H' nr=0x10 size=struct snd_sb_csp_info | include/uapi/sound/sb16_csp.h | AI 可经 ioctl 控制该设备 | 86:SNDRV_SB_CSP_IOCTL_INFO | SNDRV_SB_CSP_IOCTL_INFO |
| SNDRV_SB_CSP_IOCTL_LOAD_CODE | ioctl（dir=-） | type=_IOC_WRITE nr='H' size=0x11 | include/uapi/sound/sb16_csp.h | AI 可经 ioctl 控制该设备 | 94:SNDRV_SB_CSP_IOCTL_LOAD_CODE | SNDRV_SB_CSP_IOCTL_LOAD_CODE |
| SNDRV_SB_CSP_IOCTL_UNLOAD_CODE | ioctl（dir=-） | type='H' nr=0x12 size=0 | include/uapi/sound/sb16_csp.h | AI 可经 ioctl 控制该设备 | 97:SNDRV_SB_CSP_IOCTL_UNLOAD_CODE | SNDRV_SB_CSP_IOCTL_UNLOAD_CODE |
| SNDRV_SB_CSP_IOCTL_START | ioctl（dir=W） | type='H' nr=0x13 size=struct snd_sb_csp_start | include/uapi/sound/sb16_csp.h | AI 可经 ioctl 控制该设备 | 99:SNDRV_SB_CSP_IOCTL_START | SNDRV_SB_CSP_IOCTL_START |
| SNDRV_SB_CSP_IOCTL_STOP | ioctl（dir=-） | type='H' nr=0x14 size=0 | include/uapi/sound/sb16_csp.h | AI 可经 ioctl 控制该设备 | 101:SNDRV_SB_CSP_IOCTL_STOP | SNDRV_SB_CSP_IOCTL_STOP |
| SNDRV_SB_CSP_IOCTL_PAUSE | ioctl（dir=-） | type='H' nr=0x15 size=0 | include/uapi/sound/sb16_csp.h | AI 可经 ioctl 控制该设备 | 103:SNDRV_SB_CSP_IOCTL_PAUSE | SNDRV_SB_CSP_IOCTL_PAUSE |
| SNDRV_SB_CSP_IOCTL_RESTART | ioctl（dir=-） | type='H' nr=0x16 size=0 | include/uapi/sound/sb16_csp.h | AI 可经 ioctl 控制该设备 | 105:SNDRV_SB_CSP_IOCTL_RESTART | SNDRV_SB_CSP_IOCTL_RESTART |
| SCARLETT2_HWDEP_SUBMINOR | ioctl（dir=R） | type='S' nr=0x60 size=int | include/uapi/sound/scarlett2.h | AI 可经 ioctl 控制该设备 | 17:SCARLETT2_HWDEP_SUBMINOR | SCARLETT2_HWDEP_SUBMINOR |
| SCARLETT2_HWDEP_VERSION | ioctl（dir=R） | type='S' nr=0x60 size=int | include/uapi/sound/scarlett2.h | AI 可经 ioctl 控制该设备 | 19:SCARLETT2_HWDEP_VERSION | SCARLETT2_HWDEP_VERSION |
| SCARLETT2_IOCTL_PVERSION | ioctl（dir=R） | type='S' nr=0x60 size=int | include/uapi/sound/scarlett2.h | AI 可经 ioctl 控制该设备 | 29:SCARLETT2_IOCTL_PVERSION | SCARLETT2_IOCTL_PVERSION |
| SCARLETT2_IOCTL_REBOOT | ioctl（dir=-） | type='S' nr=0x61 size=0 | include/uapi/sound/scarlett2.h | AI 可经 ioctl 控制该设备 | 32:SCARLETT2_IOCTL_REBOOT | SCARLETT2_IOCTL_REBOOT |
| SCARLETT2_SEGMENT_ID_SETTINGS | ioctl（dir=W） | type='S' nr=0x62 size=int | include/uapi/sound/scarlett2.h | AI 可经 ioctl 控制该设备 | 35:SCARLETT2_SEGMENT_ID_SETTINGS | SCARLETT2_SEGMENT_ID_SETTINGS |
| SCARLETT2_SEGMENT_ID_FIRMWARE | ioctl（dir=W） | type='S' nr=0x62 size=int | include/uapi/sound/scarlett2.h | AI 可经 ioctl 控制该设备 | 36:SCARLETT2_SEGMENT_ID_FIRMWARE | SCARLETT2_SEGMENT_ID_FIRMWARE |
| SCARLETT2_SEGMENT_ID_COUNT | ioctl（dir=W） | type='S' nr=0x62 size=int | include/uapi/sound/scarlett2.h | AI 可经 ioctl 控制该设备 | 37:SCARLETT2_SEGMENT_ID_COUNT | SCARLETT2_SEGMENT_ID_COUNT |
| SCARLETT2_IOCTL_SELECT_FLASH_SEGMENT | ioctl（dir=W） | type='S' nr=0x62 size=int | include/uapi/sound/scarlett2.h | AI 可经 ioctl 控制该设备 | 39:SCARLETT2_IOCTL_SELECT_FLASH_SEGMENT | SCARLETT2_IOCTL_SELECT_FLASH_SEGMENT |
| SCARLETT2_IOCTL_ERASE_FLASH_SEGMENT | ioctl（dir=-） | type='S' nr=0x63 size=0 | include/uapi/sound/scarlett2.h | AI 可经 ioctl 控制该设备 | 42:SCARLETT2_IOCTL_ERASE_FLASH_SEGMENT | SCARLETT2_IOCTL_ERASE_FLASH_SEGMENT |
| SCARLETT2_IOCTL_GET_ERASE_PROGRESS | ioctl（dir=R） | type='S' nr=0x64 size=struct scarlett2_flash_segment_erase_progress | include/uapi/sound/scarlett2.h | AI 可经 ioctl 控制该设备 | 51:SCARLETT2_IOCTL_GET_ERASE_PROGRESS | SCARLETT2_IOCTL_GET_ERASE_PROGRESS |
| SNDRV_EMUX_HWDEP_NAME | ioctl（dir=R） | type='H' nr=0x80 size=unsigned int | include/uapi/sound/sfnt_info.h | AI 可经 ioctl 控制该设备 | 180:SNDRV_EMUX_HWDEP_NAME | SNDRV_EMUX_HWDEP_NAME |
| SNDRV_EMUX_VERSION | ioctl（dir=R） | type='H' nr=0x80 size=unsigned int | include/uapi/sound/sfnt_info.h | AI 可经 ioctl 控制该设备 | 182:SNDRV_EMUX_VERSION | SNDRV_EMUX_VERSION |
| SNDRV_EMUX_IOCTL_VERSION | ioctl（dir=R） | type='H' nr=0x80 size=unsigned int | include/uapi/sound/sfnt_info.h | AI 可经 ioctl 控制该设备 | 191:SNDRV_EMUX_IOCTL_VERSION | SNDRV_EMUX_IOCTL_VERSION |
| SNDRV_EMUX_IOCTL_LOAD_PATCH | ioctl（dir=-） | type='H' nr=0x82 size=0 | include/uapi/sound/sfnt_info.h | AI 可经 ioctl 控制该设备 | 192:SNDRV_EMUX_IOCTL_LOAD_PATCH | SNDRV_EMUX_IOCTL_LOAD_PATCH |
| SNDRV_EMUX_IOCTL_RESET_SAMPLES | ioctl（dir=-） | type='H' nr=0x82 size=0 | include/uapi/sound/sfnt_info.h | AI 可经 ioctl 控制该设备 | 193:SNDRV_EMUX_IOCTL_RESET_SAMPLES | SNDRV_EMUX_IOCTL_RESET_SAMPLES |
| SNDRV_EMUX_IOCTL_REMOVE_LAST_SAMPLES | ioctl（dir=-） | type='H' nr=0x83 size=0 | include/uapi/sound/sfnt_info.h | AI 可经 ioctl 控制该设备 | 194:SNDRV_EMUX_IOCTL_REMOVE_LAST_SAMPLES | SNDRV_EMUX_IOCTL_REMOVE_LAST_SAMPLES |
| SNDRV_EMUX_IOCTL_MEM_AVAIL | ioctl（dir=W） | type='H' nr=0x84 size=int | include/uapi/sound/sfnt_info.h | AI 可经 ioctl 控制该设备 | 195:SNDRV_EMUX_IOCTL_MEM_AVAIL | SNDRV_EMUX_IOCTL_MEM_AVAIL |
| _UAPI__SOUND_USB_STREAM_H | ioctl（dir=W） | type='H' nr=0x90 size=struct usb_stream_config | include/uapi/sound/usb_stream.h | AI 可经 ioctl 控制该设备 | 7:_UAPI__SOUND_USB_STREAM_H | _UAPI__SOUND_USB_STREAM_H |
| USB_STREAM_INTERFACE_VERSION | ioctl（dir=W） | type='H' nr=0x90 size=struct usb_stream_config | include/uapi/sound/usb_stream.h | AI 可经 ioctl 控制该设备 | 9:USB_STREAM_INTERFACE_VERSION | USB_STREAM_INTERFACE_VERSION |
| SNDRV_USB_STREAM_IOCTL_SET_PARAMS | ioctl（dir=W） | type='H' nr=0x90 size=struct usb_stream_config | include/uapi/sound/usb_stream.h | AI 可经 ioctl 控制该设备 | 11:SNDRV_USB_STREAM_IOCTL_SET_PARAMS | SNDRV_USB_STREAM_IOCTL_SET_PARAMS |
| SISFB_GET_INFO_SIZE | ioctl（dir=R） | type=0xF3 nr=0x00 size=__u32 | include/uapi/video/sisfb.h | AI 可经 ioctl 控制该设备 | 159:SISFB_GET_INFO_SIZE | SISFB_GET_INFO_SIZE |
| SISFB_GET_INFO | ioctl（dir=R） | type=0xF3 nr=0x01 size=struct sisfb_info | include/uapi/video/sisfb.h | AI 可经 ioctl 控制该设备 | 160:SISFB_GET_INFO | SISFB_GET_INFO |
| SISFB_GET_VBRSTATUS | ioctl（dir=R） | type=0xF3 nr=0x02 size=__u32 | include/uapi/video/sisfb.h | AI 可经 ioctl 控制该设备 | 163:SISFB_GET_VBRSTATUS | SISFB_GET_VBRSTATUS |
| SISFB_GET_AUTOMAXIMIZE | ioctl（dir=R） | type=0xF3 nr=0x03 size=__u32 | include/uapi/video/sisfb.h | AI 可经 ioctl 控制该设备 | 166:SISFB_GET_AUTOMAXIMIZE | SISFB_GET_AUTOMAXIMIZE |
| SISFB_SET_AUTOMAXIMIZE | ioctl（dir=W） | type=0xF3 nr=0x03 size=__u32 | include/uapi/video/sisfb.h | AI 可经 ioctl 控制该设备 | 167:SISFB_SET_AUTOMAXIMIZE | SISFB_SET_AUTOMAXIMIZE |
| SISFB_GET_TVPOSOFFSET | ioctl（dir=R） | type=0xF3 nr=0x04 size=__u32 | include/uapi/video/sisfb.h | AI 可经 ioctl 控制该设备 | 170:SISFB_GET_TVPOSOFFSET | SISFB_GET_TVPOSOFFSET |
| SISFB_SET_TVPOSOFFSET | ioctl（dir=W） | type=0xF3 nr=0x04 size=__u32 | include/uapi/video/sisfb.h | AI 可经 ioctl 控制该设备 | 171:SISFB_SET_TVPOSOFFSET | SISFB_SET_TVPOSOFFSET |
| SISFB_COMMAND | ioctl（dir=W） | type=0xF3 nr=0x06 size=__u32 | include/uapi/video/sisfb.h | AI 可经 ioctl 控制该设备 | 174:SISFB_COMMAND | SISFB_COMMAND |
| SISFB_SET_LOCK | ioctl（dir=W） | type=0xF3 nr=0x06 size=__u32 | include/uapi/video/sisfb.h | AI 可经 ioctl 控制该设备 | 180:SISFB_SET_LOCK | SISFB_SET_LOCK |
| SISFB_GET_INFO_OLD | ioctl（dir=R） | type='n' nr=0xF8 size=__u32 | include/uapi/video/sisfb.h | AI 可经 ioctl 控制该设备 | 188:SISFB_GET_INFO_OLD | SISFB_GET_INFO_OLD |
| SISFB_GET_VBRSTATUS_OLD | ioctl（dir=R） | type='n' nr=0xF9 size=__u32 | include/uapi/video/sisfb.h | AI 可经 ioctl 控制该设备 | 190:SISFB_GET_VBRSTATUS_OLD | SISFB_GET_VBRSTATUS_OLD |
| SISFB_GET_AUTOMAXIMIZE_OLD | ioctl（dir=R） | type='n' nr=0xFA size=__u32 | include/uapi/video/sisfb.h | AI 可经 ioctl 控制该设备 | 192:SISFB_GET_AUTOMAXIMIZE_OLD | SISFB_GET_AUTOMAXIMIZE_OLD |
| SISFB_SET_AUTOMAXIMIZE_OLD | ioctl（dir=W） | type='n' nr=0xFA size=__u32 | include/uapi/video/sisfb.h | AI 可经 ioctl 控制该设备 | 193:SISFB_SET_AUTOMAXIMIZE_OLD | SISFB_SET_AUTOMAXIMIZE_OLD |
| __LINUX_PUBLIC_EVTCHN_H__ | ioctl（dir=-） | type=_IOC_NONE nr='E' size=0 | include/uapi/xen/evtchn.h | AI 可经 ioctl 控制该设备 | 35:__LINUX_PUBLIC_EVTCHN_H__ | __LINUX_PUBLIC_EVTCHN_H__ |
| IOCTL_EVTCHN_BIND_VIRQ | ioctl（dir=-） | type=_IOC_NONE nr='E' size=0 | include/uapi/xen/evtchn.h | AI 可经 ioctl 控制该设备 | 41:IOCTL_EVTCHN_BIND_VIRQ | IOCTL_EVTCHN_BIND_VIRQ |
| IOCTL_EVTCHN_BIND_INTERDOMAIN | ioctl（dir=-） | type=_IOC_NONE nr='E' size=1 | include/uapi/xen/evtchn.h | AI 可经 ioctl 控制该设备 | 51:IOCTL_EVTCHN_BIND_INTERDOMAIN | IOCTL_EVTCHN_BIND_INTERDOMAIN |
| IOCTL_EVTCHN_BIND_UNBOUND_PORT | ioctl（dir=-） | type=_IOC_NONE nr='E' size=2 | include/uapi/xen/evtchn.h | AI 可经 ioctl 控制该设备 | 61:IOCTL_EVTCHN_BIND_UNBOUND_PORT | IOCTL_EVTCHN_BIND_UNBOUND_PORT |
| IOCTL_EVTCHN_UNBIND | ioctl（dir=-） | type=_IOC_NONE nr='E' size=3 | include/uapi/xen/evtchn.h | AI 可经 ioctl 控制该设备 | 70:IOCTL_EVTCHN_UNBIND | IOCTL_EVTCHN_UNBIND |
| IOCTL_EVTCHN_NOTIFY | ioctl（dir=-） | type=_IOC_NONE nr='E' size=4 | include/uapi/xen/evtchn.h | AI 可经 ioctl 控制该设备 | 79:IOCTL_EVTCHN_NOTIFY | IOCTL_EVTCHN_NOTIFY |
| IOCTL_EVTCHN_RESET | ioctl（dir=-） | type=_IOC_NONE nr='E' size=5 | include/uapi/xen/evtchn.h | AI 可经 ioctl 控制该设备 | 86:IOCTL_EVTCHN_RESET | IOCTL_EVTCHN_RESET |
| IOCTL_EVTCHN_RESTRICT_DOMID | ioctl（dir=-） | type=_IOC_NONE nr='E' size=6 | include/uapi/xen/evtchn.h | AI 可经 ioctl 控制该设备 | 98:IOCTL_EVTCHN_RESTRICT_DOMID | IOCTL_EVTCHN_RESTRICT_DOMID |
| IOCTL_EVTCHN_BIND_STATIC | ioctl（dir=-） | type=_IOC_NONE nr='E' size=7 | include/uapi/xen/evtchn.h | AI 可经 ioctl 控制该设备 | 107:IOCTL_EVTCHN_BIND_STATIC | IOCTL_EVTCHN_BIND_STATIC |
| __LINUX_PUBLIC_GNTALLOC_H__ | ioctl（dir=-） | type=_IOC_NONE nr='G' size=5 | include/uapi/xen/gntalloc.h | AI 可经 ioctl 控制该设备 | 12:__LINUX_PUBLIC_GNTALLOC_H__ | __LINUX_PUBLIC_GNTALLOC_H__ |
| IOCTL_GNTALLOC_ALLOC_GREF | ioctl（dir=-） | type=_IOC_NONE nr='G' size=5 | include/uapi/xen/gntalloc.h | AI 可经 ioctl 控制该设备 | 19:IOCTL_GNTALLOC_ALLOC_GREF | IOCTL_GNTALLOC_ALLOC_GREF |
| GNTALLOC_FLAG_WRITABLE | ioctl（dir=-） | type=_IOC_NONE nr='G' size=6 | include/uapi/xen/gntalloc.h | AI 可经 ioctl 控制该设备 | 40:GNTALLOC_FLAG_WRITABLE | GNTALLOC_FLAG_WRITABLE |
| IOCTL_GNTALLOC_DEALLOC_GREF | ioctl（dir=-） | type=_IOC_NONE nr='G' size=6 | include/uapi/xen/gntalloc.h | AI 可经 ioctl 控制该设备 | 46:IOCTL_GNTALLOC_DEALLOC_GREF | IOCTL_GNTALLOC_DEALLOC_GREF |
| IOCTL_GNTALLOC_SET_UNMAP_NOTIFY | ioctl（dir=-） | type=_IOC_NONE nr='G' size=7 | include/uapi/xen/gntalloc.h | AI 可经 ioctl 控制该设备 | 66:IOCTL_GNTALLOC_SET_UNMAP_NOTIFY | IOCTL_GNTALLOC_SET_UNMAP_NOTIFY |
| IOCTL_GNTDEV_MAP_GRANT_REF | ioctl（dir=-） | type=_IOC_NONE nr='G' size=0 | include/uapi/xen/gntdev.h | AI 可经 ioctl 控制该设备 | 58:IOCTL_GNTDEV_MAP_GRANT_REF | IOCTL_GNTDEV_MAP_GRANT_REF |
| IOCTL_GNTDEV_UNMAP_GRANT_REF | ioctl（dir=-） | type=_IOC_NONE nr='G' size=1 | include/uapi/xen/gntdev.h | AI 可经 ioctl 控制该设备 | 78:IOCTL_GNTDEV_UNMAP_GRANT_REF | IOCTL_GNTDEV_UNMAP_GRANT_REF |
| IOCTL_GNTDEV_GET_OFFSET_FOR_VADDR | ioctl（dir=-） | type=_IOC_NONE nr='G' size=2 | include/uapi/xen/gntdev.h | AI 可经 ioctl 控制该设备 | 101:IOCTL_GNTDEV_GET_OFFSET_FOR_VADDR | IOCTL_GNTDEV_GET_OFFSET_FOR_VADDR |
| IOCTL_GNTDEV_SET_MAX_GRANTS | ioctl（dir=-） | type=_IOC_NONE nr='G' size=3 | include/uapi/xen/gntdev.h | AI 可经 ioctl 控制该设备 | 121:IOCTL_GNTDEV_SET_MAX_GRANTS | IOCTL_GNTDEV_SET_MAX_GRANTS |
| IOCTL_GNTDEV_SET_UNMAP_NOTIFY | ioctl（dir=-） | type=_IOC_NONE nr='G' size=7 | include/uapi/xen/gntdev.h | AI 可经 ioctl 控制该设备 | 139:IOCTL_GNTDEV_SET_UNMAP_NOTIFY | IOCTL_GNTDEV_SET_UNMAP_NOTIFY |
| IOCTL_GNTDEV_GRANT_COPY | ioctl（dir=-） | type=_IOC_NONE nr='G' size=8 | include/uapi/xen/gntdev.h | AI 可经 ioctl 控制该设备 | 198:IOCTL_GNTDEV_GRANT_COPY | IOCTL_GNTDEV_GRANT_COPY |
| IOCTL_GNTDEV_DMABUF_EXP_FROM_REFS | ioctl（dir=-） | type=_IOC_NONE nr='G' size=9 | include/uapi/xen/gntdev.h | AI 可经 ioctl 控制该设备 | 240:IOCTL_GNTDEV_DMABUF_EXP_FROM_REFS | IOCTL_GNTDEV_DMABUF_EXP_FROM_REFS |
| IOCTL_GNTDEV_DMABUF_EXP_WAIT_RELEASED | ioctl（dir=-） | type=_IOC_NONE nr='G' size=10 | include/uapi/xen/gntdev.h | AI 可经 ioctl 控制该设备 | 270:IOCTL_GNTDEV_DMABUF_EXP_WAIT_RELEASED | IOCTL_GNTDEV_DMABUF_EXP_WAIT_RELEASED |
| IOCTL_GNTDEV_DMABUF_IMP_TO_REFS | ioctl（dir=-） | type=_IOC_NONE nr='G' size=11 | include/uapi/xen/gntdev.h | AI 可经 ioctl 控制该设备 | 283:IOCTL_GNTDEV_DMABUF_IMP_TO_REFS | IOCTL_GNTDEV_DMABUF_IMP_TO_REFS |
| IOCTL_GNTDEV_DMABUF_IMP_RELEASE | ioctl（dir=-） | type=_IOC_NONE nr='G' size=12 | include/uapi/xen/gntdev.h | AI 可经 ioctl 控制该设备 | 306:IOCTL_GNTDEV_DMABUF_IMP_RELEASE | IOCTL_GNTDEV_DMABUF_IMP_RELEASE |
| IOCTL_PRIVCMD_HYPERCALL | ioctl（dir=-） | type=_IOC_NONE nr='P' size=0 | include/uapi/xen/privcmd.h | AI 可经 ioctl 控制该设备 | 147:IOCTL_PRIVCMD_HYPERCALL | IOCTL_PRIVCMD_HYPERCALL |
| IOCTL_PRIVCMD_MMAP | ioctl（dir=-） | type=_IOC_NONE nr='P' size=2 | include/uapi/xen/privcmd.h | AI 可经 ioctl 控制该设备 | 149:IOCTL_PRIVCMD_MMAP | IOCTL_PRIVCMD_MMAP |
| IOCTL_PRIVCMD_MMAPBATCH | ioctl（dir=-） | type=_IOC_NONE nr='P' size=3 | include/uapi/xen/privcmd.h | AI 可经 ioctl 控制该设备 | 151:IOCTL_PRIVCMD_MMAPBATCH | IOCTL_PRIVCMD_MMAPBATCH |
| IOCTL_PRIVCMD_MMAPBATCH_V2 | ioctl（dir=-） | type=_IOC_NONE nr='P' size=4 | include/uapi/xen/privcmd.h | AI 可经 ioctl 控制该设备 | 153:IOCTL_PRIVCMD_MMAPBATCH_V2 | IOCTL_PRIVCMD_MMAPBATCH_V2 |
| IOCTL_PRIVCMD_DM_OP | ioctl（dir=-） | type=_IOC_NONE nr='P' size=5 | include/uapi/xen/privcmd.h | AI 可经 ioctl 控制该设备 | 155:IOCTL_PRIVCMD_DM_OP | IOCTL_PRIVCMD_DM_OP |
| IOCTL_PRIVCMD_RESTRICT | ioctl（dir=-） | type=_IOC_NONE nr='P' size=6 | include/uapi/xen/privcmd.h | AI 可经 ioctl 控制该设备 | 157:IOCTL_PRIVCMD_RESTRICT | IOCTL_PRIVCMD_RESTRICT |
| IOCTL_PRIVCMD_MMAP_RESOURCE | ioctl（dir=-） | type=_IOC_NONE nr='P' size=7 | include/uapi/xen/privcmd.h | AI 可经 ioctl 控制该设备 | 159:IOCTL_PRIVCMD_MMAP_RESOURCE | IOCTL_PRIVCMD_MMAP_RESOURCE |
| IOCTL_PRIVCMD_IRQFD | ioctl（dir=W） | type='P' nr=8 size=struct privcmd_irqfd | include/uapi/xen/privcmd.h | AI 可经 ioctl 控制该设备 | 161:IOCTL_PRIVCMD_IRQFD | IOCTL_PRIVCMD_IRQFD |
| IOCTL_PRIVCMD_IOEVENTFD | ioctl（dir=W） | type='P' nr=9 size=struct privcmd_ioeventfd | include/uapi/xen/privcmd.h | AI 可经 ioctl 控制该设备 | 163:IOCTL_PRIVCMD_IOEVENTFD | IOCTL_PRIVCMD_IOEVENTFD |
| IOCTL_PRIVCMD_PCIDEV_GET_GSI | ioctl（dir=-） | type=_IOC_NONE nr='P' size=10 | include/uapi/xen/privcmd.h | AI 可经 ioctl 控制该设备 | 165:IOCTL_PRIVCMD_PCIDEV_GET_GSI | IOCTL_PRIVCMD_PCIDEV_GET_GSI |
