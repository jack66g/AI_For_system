# AIKernel - AI Subsystem Makefile
#
# B2 退役：AI shell 产品构建面已退役——ai / aikernel-shell 不再由 all 构建，
# 也不进 make world 与出厂。shell/ 源码与显式目标保留，供源码级开发/测试：
#   make ai
#   make aikernel-shell
# 默认 all 构建产品面组件：aik-sandbox / aik-compat / aik-gcm（以及 aistreamd）。
# 通信层：http_client 内置 mbedTLS（TLS 证书强校验，VERIFY_REQUIRED）。
#
# 用法:
#   make              # 构建产品面组件（不含 ai / aikernel-shell）
#   make all          # 同上
#   make ai           # 仅源码级开发：构建 ai（非产品入口）
#   make aikernel-shell  # 仅源码级开发：构建 aikernel-shell（非产品入口）
#   make clean        # 清理

# ============================================================================
# W46a 防呆（W45 实测根因固化）：本子树独立 make 时不继承顶层 Makefile 的
# .NOTPARALLEL，`make -j4` 下 gold 链接器并发链接偶发 internal error
# (signal 7)，产出坏产物（md5 漂移）。此处强制本 Makefile 的全部目标串行
# 执行——-jN 并发标志被显式无视，任何并发度下的构建口径都与 -j1 一致。
# ============================================================================
.NOTPARALLEL:

CC      ?= gcc
CFLAGS  := -Wall -Wextra -std=c11 -O2 -g -static -DMBEDTLS_CONFIG_FILE=\"mbedtls/mbedtls-trim.h\"
# 自动头文件依赖：-MMD 生成 <obj>.d（-MP 附带空目标防删除头后报错）。
# 旧实现只在文件末尾追加了一条「%.o: include/*.h」模式规则——GNU make
# 不会把两条同模式规则合并，该规则实际不生效；ai_lang.h 增加 TR_SB_*
# 枚举后 executor.o 未重编、与新 lang.o 混链，导致 tr(TR_SB_CREATED)
# 取到 TR_CMP_TRUNC 文案（W65 P2 工具结果串线根因）。以编译期依赖文件
# 为准，任何头文件（含子目录）变更都会重编对应 .o。
DEPFLAGS := -MMD -MP
# W10-B：链接器锁定 gold。Ubuntu 22.04 的 ld.bfd 2.38 对本工程的 .bss 布局
# 存在重定位编码缺陷（全量 clean 重建必现）：init-first.o 的
# __libc_argc/__libc_argv/__environ 三处 R_X86_64_PC32 被编码到真实地址
# -0x20 的位置（argc 写进 _dl_platform），启动期 _dl_non_dynamic_init 解引用
# 垃圾指针 SIGSEGV；且 __environ 永不被初始化，链接产物整体不可信。
# 增量链接因 .o 布局不同碰巧不触发（lottery），不可依赖。ld.gold 无此问题。
LDFLAGS := -fuse-ld=gold

# 目录
SRC_DIR        := .
SHELL_DIR      := shell
CMD_DIR        := shell/commands
RUNTIME_DIR    := runtime
COMM_DIR       := runtime/communication
BACKEND_DIR    := runtime/communication/backend
PROVIDER_DIR   := provider
CLOUD_DIR      := cloud
HTTP_DIR       := cloud/http
LOCAL_DIR      := local
MEMORY_DIR     := memory
TOOLS_DIR      := executor
CONFIG_DIR     := config
INCLUDE_DIR    := ../../user/shared/include
BUILD_DIR      := build
MBEDTLS_DIR    := ../../third_party/mbedtls

# ============================================================================
# Kconfig 三开关接线（A4：配置面与构建事实一致化）
#   CONFIG_AIKERNEL_CLOUD_PROVIDER → cloud provider/backend/http_client
#   CONFIG_AIKERNEL_LOCAL_PROVIDER → local provider/backend/chat/native
#   CONFIG_AIKERNEL_STREAM_MODE    → 流式（local_stream + stream_parse +
#                                    云通道 SSE 增量分支；关闭时 stream 恒 off）
# 开关取值优先级：
#   1. make/环境变量 AIKERNEL_CLOUD_PROVIDER=y|n 等（显式覆盖）
#   2. 内核 .config（AIKERNEL_DOTCONFIG，默认内核树根 ../../.config）
#   3. .config 缺失 → 默认全开（发行默认全功能）
# 验证：关掉某开关重编后对应符号从二进制消失（nm 查证）。
# ============================================================================
AIKERNEL_DOTCONFIG ?= ../../.config

kc_config_flag = $(shell grep -qs "^CONFIG_$(1)=y" $(AIKERNEL_DOTCONFIG) \
		 && echo y || echo n)

ifeq ($(origin AIKERNEL_CLOUD_PROVIDER),undefined)
KC_CLOUD := $(call kc_config_flag,AIKERNEL_CLOUD_PROVIDER)
else
KC_CLOUD := $(AIKERNEL_CLOUD_PROVIDER)
endif
ifeq ($(origin AIKERNEL_LOCAL_PROVIDER),undefined)
KC_LOCAL := $(call kc_config_flag,AIKERNEL_LOCAL_PROVIDER)
else
KC_LOCAL := $(AIKERNEL_LOCAL_PROVIDER)
endif
ifeq ($(origin AIKERNEL_STREAM_MODE),undefined)
KC_STREAM := $(call kc_config_flag,AIKERNEL_STREAM_MODE)
else
KC_STREAM := $(AIKERNEL_STREAM_MODE)
endif

KC_CFLAGS :=
KC_SRCS   :=

ifeq ($(KC_CLOUD),y)
KC_CFLAGS += -DCONFIG_AI_CLOUD_PROVIDER
KC_SRCS += $(CLOUD_DIR)/provider_openai_compatible.c \
	   $(BACKEND_DIR)/cloud_backend.c \
	   $(HTTP_DIR)/http_client.c
endif

ifeq ($(KC_LOCAL),y)
KC_CFLAGS += -DCONFIG_AI_LOCAL_PROVIDER
KC_SRCS += $(LOCAL_DIR)/provider_local.c \
	   $(LOCAL_DIR)/local_chat.c \
	   $(LOCAL_DIR)/ollama_native.c \
	   $(BACKEND_DIR)/local_backend.c
ifeq ($(KC_STREAM),y)
# 本地流式实现依赖 local_chat/ollama_native 辅助（LOCAL 开关内文件）
KC_SRCS += $(LOCAL_DIR)/local_stream.c
endif
endif

ifeq ($(KC_STREAM),y)
KC_CFLAGS += -DCONFIG_AI_STREAM_MODE
KC_SRCS += $(COMM_DIR)/stream_parse.c
endif

CFLAGS += $(KC_CFLAGS)

# 目标
# B2 退役：ai / aikernel-shell 非产品入口，自 B2 起不进 world/出厂，
# 也不由 all / install 构建安装；显式目标仅供源码级开发构建。
TARGET_AI     := ai
TARGET_SHELL  := aikernel-shell

# 公共源文件（provider/backend/http/stream 按上方 Kconfig 开关条件编入）
COMMON_SRCS := \
	$(CLOUD_DIR)/toolname_map.c \
	$(SHELL_DIR)/shell.c \
	$(CMD_DIR)/commands_registry.c \
	$(CMD_DIR)/cmd_help.c \
	$(CMD_DIR)/cmd_exit.c \
	$(CMD_DIR)/cmd_status.c \
	$(CMD_DIR)/cmd_config.c \
	$(CMD_DIR)/cmd_chat.c \
	$(CMD_DIR)/cmd_ask.c \
	$(CMD_DIR)/cmd_lease.c \
	$(CMD_DIR)/ask_context.c \
	$(CMD_DIR)/ask_compact.c \
	$(CMD_DIR)/ask_clarify.c \
	$(CMD_DIR)/cmd_model.c \
	$(CMD_DIR)/cmd_model_lifecycle.c \
	$(CMD_DIR)/model_lifecycle.c \
	$(CMD_DIR)/cmd_network.c \
	$(CMD_DIR)/cmd_netlink.c \
	$(CMD_DIR)/cmd_onboarding.c \
	$(CMD_DIR)/cmd_shell.c \
	$(RUNTIME_DIR)/ai_types.c \
	$(RUNTIME_DIR)/ai_json_util.c \
	$(RUNTIME_DIR)/ai_chat_proto.c \
	$(RUNTIME_DIR)/runtime.c \
	$(RUNTIME_DIR)/ai_route.c \
	$(RUNTIME_DIR)/netlink/ai_netlink_client.c \
	$(RUNTIME_DIR)/netlink/ai_streams.c \
	$(TOOLS_DIR)/macro_tools.c \
	$(TOOLS_DIR)/net_admin.c \
	$(TOOLS_DIR)/workspace_tools.c \
	$(TOOLS_DIR)/sched_tools.c \
	$(TOOLS_DIR)/bpf_tools.c \
	$(TOOLS_DIR)/net_intent.c \
	$(TOOLS_DIR)/net_hit.c \
	$(TOOLS_DIR)/telemetry_rate.c \
	$(TOOLS_DIR)/net_chain.c \
	$(TOOLS_DIR)/net_range.c \
	$(TOOLS_DIR)/app_profile.c \
	$(TOOLS_DIR)/app_ctl.c \
	$(TOOLS_DIR)/app_policy.c \
	$(TOOLS_DIR)/device_tools.c \
	$(TOOLS_DIR)/compat_tools.c \
	$(COMM_DIR)/communication.c \
	$(BACKEND_DIR)/backend.c \
	$(PROVIDER_DIR)/provider_core.c \
	$(MEMORY_DIR)/sme_client.c \
	$(TOOLS_DIR)/tool_registry.c \
	$(TOOLS_DIR)/executor.c \
	$(CONFIG_DIR)/config_manager.c \
	$(LOCAL_DIR)/local_http.c \
	$(LOCAL_DIR)/offline_intent.c \
	$(KC_SRCS)
# 注：local_http.c 无条件编入——它是轻量 HTTP 传输工具层，被
# memory/sme_client.c（SME 记忆服务客户端）依赖，不属于本地 provider 功能。

# W46a：REPL 主入口唯一源是 shell/aikernel_main.c（ai 与 aikernel-shell 复用）。
# 遗留副本 shell/commands/aikernel_main.c 已删除（W46a 全树 grep 零引用、
# 与 shell/ 版 diff 逐字节一致后清理）。勿在 commands/ 下再生成同名文件——
# 改 REPL 入口只改 shell/aikernel_main.c 这一份。
AI_SRCS    := $(SHELL_DIR)/main.c $(COMMON_SRCS)
SHELL_SRCS := $(SHELL_DIR)/aikernel_main.c $(COMMON_SRCS)

AI_OBJS    := $(AI_SRCS:%.c=$(BUILD_DIR)/%.o)
SHELL_OBJS := $(SHELL_SRCS:%.c=$(BUILD_DIR)/%.o)

# mbedTLS 静态库
MBEDTLS_LIBS := \
	$(MBEDTLS_DIR)/library/libmbedtls.a \
	$(MBEDTLS_DIR)/library/libmbedx509.a \
	$(MBEDTLS_DIR)/library/libmbedcrypto.a

# 头文件路径（W-C 棒 3 终态：include + mbedtls + linenoise；
# 原 -I$(SRC_DIR)/-I$(CLOUD_DIR)/-I$(RUNTIME_DIR) 已废除——跨模块头一律
# include/ 前缀形态解析，vendored 裁剪配置统一 mbedtls/mbedtls-trim.h）
INCLUDES := -I$(INCLUDE_DIR) \
	    -I$(MBEDTLS_DIR)/include

# 颜色
GREEN  := \033[0;32m
YELLOW := \033[0;33m
NC     := \033[0m

.PHONY: all clean install help mbedtls

all: mbedtls aistreamd

mbedtls:
	@if [ -n "$(filter-out $(wildcard $(MBEDTLS_LIBS)),$(MBEDTLS_LIBS))" ]; then \
		echo "$(YELLOW)[MBEDTLS]$(NC) Building mbedTLS..."; \
		$(MAKE) -C $(MBEDTLS_DIR)/library -j$$(nproc) $(notdir $(MBEDTLS_LIBS)) CFLAGS='-O2 -DMBEDTLS_CONFIG_FILE=\"mbedtls/mbedtls-trim.h\" -I$(abspath $(INCLUDE_DIR))'; \
	fi

$(TARGET_AI): $(AI_OBJS) $(MBEDTLS_LIBS)
	@echo "$(GREEN)[LINK]$(NC) $@"
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ -lpthread

$(TARGET_SHELL): $(SHELL_OBJS) $(MBEDTLS_LIBS)
	@echo "$(GREEN)[LINK]$(NC) $@"
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ -lpthread

$(BUILD_DIR)/$(MEMORY_DIR)/sme_client.o: ../../user/sme/client/sme_client.c $(wildcard $(INCLUDE_DIR)/*.h)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(DEPFLAGS) $(INCLUDES) -c -o $@ $<

$(BUILD_DIR)/%.o: %.c $(wildcard $(INCLUDE_DIR)/*.h)
	@mkdir -p $(dir $@)
	@echo "$(YELLOW)[CC]$(NC) $<"
	$(CC) $(CFLAGS) $(DEPFLAGS) $(INCLUDES) -c -o $@ $<

clean:
	@echo "$(YELLOW)[CLEAN]$(NC)"
	rm -rf $(BUILD_DIR) $(TARGET_AI) $(TARGET_SHELL) $(SB_BIN)

# B2：install 原先把 ai / aikernel-shell 装到 /usr/local/bin，二者已退出产品
# 面，故不再作为 install 的前置与安装项；其它出厂件安装见下方追加段
# （install-sandbox / install-aistreamd / install-autocondense）。
# 源码级开发构建请显式 make ai / make aikernel-shell，不要走 install。
install:

help:
	@echo "AIKernel Build System (Phase 4: Communication Layer)"
	@echo ""
	@echo "Targets:"
	@echo "  all       - Build product tools: aik-sandbox + aik-compat + aik-gcm (default)"
	@echo "  ai        - Build ai (source-level development only; retired from product surface)"
	@echo "  aikernel-shell - Build aikernel-shell (source-level development only; retired)"
	@echo "  install   - Install product components (no ai / aikernel-shell)"
	@echo "  clean     - Remove build artifacts"
	@echo "  mbedtls   - Build mbedTLS static library"
	@echo ""
	@echo "After building, run: ./occ (product entry), or ./ai / ./aikernel-shell for source-level dev"

# ============================================================================
# UI Phase（终端 AI 界面）：以下为追加内容，既有规则不修改
#  - linenoise 单文件行编辑库（antirez/linenoise，MIT，third_party_ui/）
#  - shell/ui_common.c（颜色/token 格式化/会话存储/spinner 公共层）
#  - shell/commands/cmd_session.c（会话管理命令）
#  - runtime/communication/stream_parse.c（SSE/NDJSON 流式帧解析，Phase C）
# ============================================================================

LINENOISE_DIR  := ../../third_party/linenoise
UI_COMM_DIR    := runtime/communication

# ollama_native.c / local_stream.c / stream_parse.c 已由上方 Kconfig 开关
# 段（KC_SRCS）按 CONFIG_AIKERNEL_LOCAL_PROVIDER / STREAM_MODE 条件编入，
# 不再在此无条件追加（A4：关闭开关必须真的编不进去）。
UI_EXTRA_SRCS := \
	$(LINENOISE_DIR)/linenoise.c \
	$(SHELL_DIR)/ui_common.c \
	$(SHELL_DIR)/repl_paste.c \
	$(CMD_DIR)/cmd_session.c \
	$(CMD_DIR)/cmd_compact.c

# 既有 AI_SRCS/SHELL_SRCS 与链接规则均为立即展开且位于本追加段之前，
# 追加源以「无命令的补充前置规则」并入链接目标（make 允许同一目标的
# 多条规则叠加前置条件，原有 recipe 保持不变）。
UI_EXTRA_OBJS := $(UI_EXTRA_SRCS:%.c=$(BUILD_DIR)/%.o)
$(TARGET_AI): $(UI_EXTRA_OBJS)
$(TARGET_SHELL): $(UI_EXTRA_OBJS)

INCLUDES += -I$(LINENOISE_DIR)

# 'ai' 二进制复用 aikernel_main.o 的共享入口（main.c 只做 main() 薄封装）
$(TARGET_AI): $(BUILD_DIR)/$(SHELL_DIR)/aikernel_main.o
# aikernel-shell 同样补入 main.o（两个目标物集完全一致，双入口同程序）
$(TARGET_SHELL): $(BUILD_DIR)/$(SHELL_DIR)/main.o

# 第三方代码不追改：仅对本目标放宽未使用参数告警并启用 GNU 扩展
# （linenoise 需要 strdup/strcasecmp/fileno 等 POSIX 声明，-std=c11 下需显式开）
$(BUILD_DIR)/$(LINENOISE_DIR)/linenoise.o: CFLAGS += -Wno-unused-parameter -D_GNU_SOURCE

# 头文件依赖：以编译器生成的 .d 文件为准（见上方 DEPFLAGS；-include 汇总
# 放在文件末尾，确保所有 *_OBJS 变量已定义）。旧「%.o: include/*.h」第二
# 模式规则不会与既有 pattern rule 合并，实际是 no-op——已由 W65 修正
# （stale executor.o 串线事故）。

# B2：原 install-ui-link（/usr/local/bin/ai -> aikernel-shell 软链）与
# build-ai-link（构建目录 ./ai -> ./aikernel-shell 软链）已删除。ai 与
# aikernel-shell 不再是产品入口；显式 make ai / make aikernel-shell 只产出
# 对应二进制供源码级开发，不再生成第二入口或安装软链。

# ============================================================================
# P2 权限分级（user/ai-runtime/policy/）：追加段，既有规则不修改
# ============================================================================
POLICY_EXTRA_SRCS := policy/ai_user_policy.c policy/ai_lease.c
POLICY_EXTRA_OBJS := $(POLICY_EXTRA_SRCS:%.c=$(BUILD_DIR)/%.o)
$(TARGET_AI): $(POLICY_EXTRA_OBJS)
$(TARGET_SHELL): $(POLICY_EXTRA_OBJS)

# ============================================================================
# CON-02(g) 线 G：审计行共享件（user/shared/audit/）——executor.c/
# cmd_netlink.c/ai_user_policy.c 的客户端发送依赖；对象显式落 build/
# （不污染源码树），依赖随 -include 汇总。
# ============================================================================
AUDIT_LINE_OBJ := $(BUILD_DIR)/shared_audit/audit_line.o
$(AUDIT_LINE_OBJ): ../../user/shared/audit/audit_line.c $(wildcard $(INCLUDE_DIR)/*.h)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(DEPFLAGS) $(INCLUDES) -c -o $@ $<
$(TARGET_AI): $(AUDIT_LINE_OBJ)
$(TARGET_SHELL): $(AUDIT_LINE_OBJ)

# ============================================================================
# W17-H i18n（user/ai-runtime/i18n/）：追加段，既有规则不修改
#  - i18n/lang.c（中/英双语字符串表 tr() + 语言状态，见 include/ai_lang.h）
#  - shell/commands/cmd_lang.c（lang 命令：显示/切换界面语言并持久化）
#  语言来源优先级：AIKERNEL_LANG > model.toml [ui] lang > zh（缺省中文）
# ============================================================================
I18N_EXTRA_SRCS := i18n/lang.c \
	$(CMD_DIR)/cmd_lang.c
I18N_EXTRA_OBJS := $(I18N_EXTRA_SRCS:%.c=$(BUILD_DIR)/%.o)
$(TARGET_AI): $(I18N_EXTRA_OBJS)
$(TARGET_SHELL): $(I18N_EXTRA_OBJS)

# ============================================================================
# W42 隔离区工具（user/ai-runtime/sandbox/）：追加段，既有规则不修改
#  - aik-sandbox：独立静态产物，gcc 直链单文件，不依赖 agent 其余部分
#    （子智能体宿主侧生命周期工具：create/run/destroy/status，见
#    sandbox/aik-sandbox.c；executor.c 的 sandbox 通道经它组装 namespace
#    沙盒）。生产布局装 /usr/local/bin/aik-sandbox。
# ============================================================================
SB_DIR   := sandbox
SB_BIN   := aik-sandbox
SB_CFLAGS := -Wall -Wextra -std=c11 -O2 -static

$(SB_BIN): $(SB_DIR)/aik-sandbox.c $(wildcard $(INCLUDE_DIR)/*.h)
	@echo "$(GREEN)[LINK]$(NC) $@"
	$(CC) $(SB_CFLAGS) $(LDFLAGS) -o $@ $<

all: $(SB_BIN)

install-sandbox: $(SB_BIN)
	@echo "$(GREEN)[INSTALL]$(NC) $(SB_BIN) -> /usr/local/bin/"
	install -m 755 $(SB_BIN) /usr/local/bin/
	@if [ -f executor/tools-sandbox.json ]; then \
		mkdir -p /usr/local/share/aikernel/; \
		install -m 644 executor/tools-sandbox.json \
			/usr/local/share/aikernel/; \
		echo "$(GREEN)[INSTALL]$(NC) executor/tools-sandbox.json -> /usr/local/share/aikernel/"; \
	fi

install: install-sandbox

# ============================================================================
# W43 合并波（plan 只读模式 + slash 命令体系）：追加段，既有规则不修改
#  - shell/commands/cmd_plan.c（/plan /unplan：会话级只读规划模式开关，
#    状态位在 policy/ai_user_policy.c，工具闸门在 tools/executor.c）
#  - shell/commands/cmd_tools.c（/tools：注册表清单，通道/关键词过滤）
#  - shell/commands/cmd_sandbox.c（/sandbox：隔离区手动管理——与 ask 内
#    sandbox_* 工具同链路（注册表+闸门+执行器），不旁路安全层）
# ============================================================================
W43_EXTRA_SRCS := $(CMD_DIR)/cmd_plan.c \
	$(CMD_DIR)/cmd_tools.c \
	$(CMD_DIR)/cmd_sandbox.c
W43_EXTRA_OBJS := $(W43_EXTRA_SRCS:%.c=$(BUILD_DIR)/%.o)
$(TARGET_AI): $(W43_EXTRA_OBJS)
$(TARGET_SHELL): $(W43_EXTRA_OBJS)

# ============================================================================
# W48B 全轨迹日志（user/ai-runtime/trace/）：追加段，既有规则不修改
#  - trace/ai_trace.c：JSONL 事件写入（O_APPEND 单写/脱敏/轮转/降级），
#    session/turn/model/tool/policy/degraded/error 全链路
#  - shell/commands/cmd_trace.c：trace stats|dump|export（训练数据导出）
# ============================================================================
TRACE_EXTRA_SRCS := trace/ai_trace.c \
	$(CMD_DIR)/cmd_trace.c
TRACE_EXTRA_OBJS := $(TRACE_EXTRA_SRCS:%.c=$(BUILD_DIR)/%.o)
$(TARGET_AI): $(TRACE_EXTRA_OBJS)
$(TARGET_SHELL): $(TRACE_EXTRA_OBJS)


# W48 security fix: root tools.json / tools.openai.json / tool_catalog.txt /
# tools-sandbox.json are symlinks to tools/ (single canonical source, 114 tools).
# Never edit the root paths; regenerate tools/ with tools/gen_registry.py.

# W65：自动头文件依赖汇总（必须位于全部 *_OBJS 定义之后；见 DEPFLAGS）。
-include $(AI_OBJS:.o=.d) $(SHELL_OBJS:.o=.d) $(UI_EXTRA_OBJS:.o=.d) \
	$(POLICY_EXTRA_OBJS:.o=.d) $(I18N_EXTRA_OBJS:.o=.d) \
	$(W43_EXTRA_OBJS:.o=.d) $(TRACE_EXTRA_OBJS:.o=.d) \
	$(AUDIT_LINE_OBJ:.o=.d)
# ============================================================================
# K3c 常驻事件流守护（user/services/event-stream/）：追加段，既有规则不修改
#  - aistreamd：六路内核事件流常驻订阅（NETLINK_AI REG→EVENT / CN_PROC /
#    RTNLGRP / KOBJECT_UEVENT / NFLOG / taskstats 周期采样）→ 配额筛选 →
#    POST /memories 写 SME 记忆（I-5+I-4+I-6，K3-DESIGN §K3c）
#  - 独立目标，不挂 all：K3b 并行智能体在 apic/tools 上跑 flock 构建，
#    本目录文件集与之互斥；独立目标保证其 `make`/`make all` 不受本目录
#    半成品影响（ISO 出厂整合在 K3 收口轮挂接）
#  - 只读复用兄弟目录源码（memory/sme_client、local/local_http、
#    runtime/ai_json_util、runtime/ai_types、runtime/netlink/
#    ai_netlink_client——各自编译进 aistreamd/obj/reuse/，不改原文件）
# ============================================================================
AISTREAMD_DIR := aistreamd

.PHONY: aistreamd aistreamd-test aistreamd-clean install-aistreamd

# K3e 出厂挂接（2026-11-05）：install 追加 aistreamd 三件（二进制/service/conf）
install: install-aistreamd

aistreamd:
	$(MAKE) -C $(AISTREAMD_DIR)

aistreamd-test:
	$(MAKE) -C $(AISTREAMD_DIR) test

aistreamd-clean:
	$(MAKE) -C $(AISTREAMD_DIR) clean

install-aistreamd: aistreamd
	@echo "$(GREEN)[INSTALL]$(NC) aistreamd -> /usr/local/sbin/"
	install -m 755 $(AISTREAMD_DIR)/aistreamd /usr/local/sbin/
	@if [ -f factory/etc/systemd/system/aikernel-streams.service ]; then \
		install -d /etc/systemd/system; \
		install -m 644 factory/etc/systemd/system/aikernel-streams.service /etc/systemd/system/; \
		echo "$(GREEN)[INSTALL]$(NC) aikernel-streams.service -> /etc/systemd/system/"; \
	fi
	@if [ -f factory/etc/aikernel/aistreamd.conf ]; then \
		install -d /etc/aikernel; \
		install -m 644 factory/etc/aikernel/aistreamd.conf /etc/aikernel/aistreamd.conf; \
		echo "$(GREEN)[INSTALL]$(NC) aistreamd.conf -> /etc/aikernel/"; \
	fi

# ============================================================================
# T9e 出厂挂接（2026-11-09）：install 追加 autocondense 三件（同 aistreamd 手法）
#  - autocondensed / autocondense-mcp / autocondense-hook：autocondense/ 源码出件
#  - autocondense.service：ExecStart 显式 --port 8762（8761 归 aikernel-api，
#    T9d 改号的清偿——单元内注释有据）
#  - aik-ac-hook：宿主钩子转发入口（factory 树资产）
#  - enable：multi-user.target.wants 绝对路径 symlink（镜像内既有手法）
# 厂件刷入 rootfs 的正典链是 refresh（t9e 版 D 棒）；本目标供 chroot 内
# make install 与宿主自装两用。
# ============================================================================
.PHONY: autocondense autocondense-test autocondense-clean install-autocondense

install: install-autocondense

autocondense:
	$(MAKE) -C ../../user/ai-runtime/context

autocondense-test:
	$(MAKE) -C ../../user/ai-runtime/context test

autocondense-clean:
	$(MAKE) -C ../../user/ai-runtime/context clean

install-autocondense: autocondense
	@echo "$(GREEN)[INSTALL]$(NC) autocondense trio -> /usr/local/sbin/"
	install -m 755 $(addprefix ../../user/ai-runtime/context/,autocondensed autocondense-mcp autocondense-hook) /usr/local/sbin/
	@if [ -f factory/etc/systemd/system/autocondense.service ]; then 		install -d /etc/systemd/system /etc/systemd/system/multi-user.target.wants; 		install -m 644 factory/etc/systemd/system/autocondense.service /etc/systemd/system/; 		ln -sfn /etc/systemd/system/autocondense.service /etc/systemd/system/multi-user.target.wants/autocondense.service; 		echo "$(GREEN)[INSTALL]$(NC) autocondense.service -> /etc/systemd/system/ + enable"; 	fi
	@if [ -f factory/usr/local/sbin/aik-ac-hook ]; then 		install -m 755 factory/usr/local/sbin/aik-ac-hook /usr/local/sbin/; 		echo "$(GREEN)[INSTALL]$(NC) aik-ac-hook -> /usr/local/sbin/"; 	fi

# ============================================================================
# C1 aik-compat（compat probe 生产 CLI 面，COMPAT-C1-DESIGN §2.2）：
# 追加段，既有规则不修改。
#  - 独立小二进制：tools/compat_main.c + tools/compat_tools.c 两源，
#    -ffunction-sections -fdata-sections + -Wl,--gc-sections 只保留
#    probe 调用图（generate/apply/verify 与注册表/工作区面不进产物）
#  - cp_jstr 依赖 runtime/ai_json_util.c 的 UTF-8 清洗/转义（该文件只
#    依赖 libc），一并编入 build-compat/（编译 CFLAGS 与主 build/ 不同，
#    独立目录防混链）
#  - 挂 all 不挂 install（主会话整合改判：run_all 第 62 门 c1_compat_samples
#    依赖本产物存在，全量 make 后不产即红灯；install 仍归 build-rootfs.sh
#    第 [5] 步——构建≠安装）
# C2 棒2（COMPAT-C2-DESIGN §1）：compat_main.c 扩 generate/apply/verify/
#  rollback 四子命令——经 exec_compat_channel 直调，apply/verify/rollback
#  的落地/契约/回滚链在 compat_tools.c 内引用 workspace 面
#  （ai_ws_ensure_backing/ai_ws_info_get/ai_ws_valid_name/ai_ws_destroy），
#  实现在 tools/workspace_tools.c——其非 libc 未定义符号仅 ai_json_*
#  四个（runtime/ai_json_util.c，已在本链）。故 CP_OBJS 增链
#  workspace_tools.o 一个（lease/policy 面零拖入；gc-sections 按调用图
#  裁剪，probe-only 调用图不受影响）。
# ============================================================================
CP_BIN   := aik-compat
CP_BUILD := build-compat
CP_OBJS  := $(CP_BUILD)/executor/compat_main.o \
	    $(CP_BUILD)/executor/compat_tools.o \
	    $(CP_BUILD)/executor/workspace_tools.o \
	    $(CP_BUILD)/runtime/ai_json_util.o

all: $(CP_BIN)

$(CP_BIN): $(CP_OBJS)
	@echo "$(GREEN)[LINK]$(NC) $@"
	$(CC) $(CFLAGS) $(LDFLAGS) -Wl,--gc-sections -o $@ $(CP_OBJS)

$(CP_BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	@echo "$(YELLOW)[CC]$(NC) $< (aik-compat)"
	$(CC) $(CFLAGS) -ffunction-sections -fdata-sections $(DEPFLAGS) \
		$(INCLUDES) -c -o $@ $<

.PHONY: aik-compat-clean
clean: aik-compat-clean
aik-compat-clean:
	rm -rf $(CP_BUILD) $(CP_BIN)

-include $(CP_OBJS:.o=.d)

# ============================================================================
# L1 棒③ aik-gcm（corpus 包加密面，DATA-L1-DESIGN §3）：
# 追加段，既有规则不修改（沿 C1 aik-compat 先例）。
#  - 独立小二进制：tools/gcm_main.c 单源，stdin→stdout 纯字节面，
#    -ffunction-sections -fdata-sections + -Wl,--gc-sections
#  - 只链 libmbedcrypto.a（GCM/CTR_DRBG/ENTROPY；裁剪配置
#    include/mbedtls/mbedtls-trim.h B7 批保留——GCM 内部依赖 CTR），
#    TLS/X509 面不进产物；前置依赖既有 mbedtls 目标（其配方自带
#    库文件存在性短路，与 all 的先例一致）
#  - 包格式 versioned：magic AIKCORP1|ver u16|key_ref 32B 定长|nonce 12B|
#    tag 16B|ciphertext；AAD=tag 前包头（详见 gcm_main.c 头注）
#  - 挂 all 不挂 install（安装归 build-rootfs.sh [5] 步——构建≠安装，
#    同 aik-compat 裁定）
# ============================================================================
GCM_BIN   := aik-gcm
GCM_BUILD := build-gcm
GCM_OBJS  := $(GCM_BUILD)/executor/gcm_main.o

all: $(GCM_BIN)

$(GCM_BIN): $(GCM_OBJS) mbedtls
	@echo "$(GREEN)[LINK]$(NC) $@"
	$(CC) $(CFLAGS) $(LDFLAGS) -Wl,--gc-sections -o $@ $(GCM_OBJS) \
		$(MBEDTLS_DIR)/library/libmbedcrypto.a

$(GCM_BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	@echo "$(YELLOW)[CC]$(NC) $< (aik-gcm)"
	$(CC) $(CFLAGS) -ffunction-sections -fdata-sections $(DEPFLAGS) \
		$(INCLUDES) -c -o $@ $<

.PHONY: aik-gcm-clean
clean: aik-gcm-clean
aik-gcm-clean:
	rm -rf $(GCM_BUILD) $(GCM_BIN)

-include $(GCM_OBJS:.o=.d)
