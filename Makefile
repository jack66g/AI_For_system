# AIKernel 顶层 Makefile —— ENG-06：一条命令构建 / 测试 / 检查 / 打版 / 清理
#
# 在仓根执行（细节与前置条件见 BUILD.md 第 0 节）：
#   make world   构建全部一方用户态件（依赖序串行；任一步失败即停）
#   make test    聚合测试：../tests/ai-runtime/suite/run_all.sh + 六套记忆门禁 + 出厂能力审计
#                + world 产物核对下限的单元测试，给统一汇总；任一项红即退出
#                非零并逐项列出失败名
#   make check   轻量门（不构建）：树宪章 check_tree + 出厂能力审计
#   make iso     打版出 ISO：root + build/VERSION + 出厂树可写 前置检查通过后，
#                依次跑 packaging/factory/refresh.py、packaging/iso/build.sh
#   make clean   只清构建产物（复用各子目录 clean；不删仓内跟踪的同源锚二进制，
#                不碰出厂树）
#
# 纪律（../docs/tree/tree-charter.md）：
#   - 本文件不写死任何构建机绝对路径：一律 $(CURDIR) / $(AIK_BUILD_HOME) / 可覆盖变量。
#   - 新增的 CC 与 CXX 两行导出只展开 $(CURDIR)，不引入任何构建机绝对路径。
#   - 组件清单与依赖顺序单点在本文件；子 Makefile 的规则语义零修改。
#   - 构建全部串行（-j1）：smehttp 家族与仓内静态库不容并发写。
#   - make iso 只能在打版机以 root 跑，且由主会话串行独占（不与其他台架并发）。

.DEFAULT_GOAL := help

SHELL := /bin/bash
export CC := cc -ffile-prefix-map=$(CURDIR)=.
export CXX := c++ -ffile-prefix-map=$(CURDIR)=.

AI_RUNTIME := user/ai-runtime
INPUT_METHOD := user/input-method
SERVICES := user/services
TESTS_DIR ?= $(abspath ../tests)
AIK_BUILD_HOME ?= $(HOME)
export AIK_BUILD_HOME

# ---- make iso 的输入（全部可用环境变量/命令行覆盖）----------------------
VERSION_FILE   ?= build/VERSION
FACTORY_ROOT   ?= $(AIK_BUILD_HOME)/w7i-rootfs
REFRESH_SCRIPT ?= packaging/factory/refresh.py
ISO_SCRIPT     ?= packaging/iso/build.sh

# ---- aik-ime 的条件依赖：librime 静态库在位才建（不在位明示 SKIP）------
AIK_IME_RIME_LIB ?= $(AIK_BUILD_HOME)/p55-poc/librime/build/lib/librime.a

# ---- world 产物清单（收尾逐件核对用：在位、可执行、非空、头可辨认）------
# B2：$(AI_RUNTIME)/aikernel-shell 与 $(AI_RUNTIME)/ai 已退役，不进 world/出厂；
# 清单只列产品面产物（共 17 项），shell 源码与显式目标保留供源码级开发构建。
# 16 件是编译出的 ELF；aikctl 是入库的 python3 脚本（git 模式 100755，无构建步）
# ——收尾核对按 ELF 魔数 / shebang 分别判头，见 tools/check_world_artifacts.sh。
WORLD_ARTIFACTS := \
	$(AI_RUNTIME)/occ/occ \
	$(SERVICES)/event-stream/aistreamd \
	$(SERVICES)/event-stream/aik-pqdump \
	$(SERVICES)/aipd/aipd \
	$(AI_RUNTIME)/aik-sandbox \
	$(AI_RUNTIME)/aik-compat \
	$(AI_RUNTIME)/aik-gcm \
	user/sme/service/smehttp \
	user/sme/service/aikd \
	$(SERVICES)/tls-gateway/aik-tls-gateway \
	user/ai-runtime/context/autocondensed \
	user/ai-runtime/context/autocondense-mcp \
	user/ai-runtime/context/autocondense-hook \
	$(SERVICES)/aikctl/aikctl \
	$(SERVICES)/automount/aik-automount \
	user/console/session/aik-seat-audio \
	user/console/session/aik-seat-display

# 六套记忆层门禁（各自 make test；engine 依赖其余四库，store 最底层）
MEM_GATES := engine:user/sme/engine retrieval:user/sme/retrieval \
	smeconfig:user/sme/config space:user/sme/space smehttp:user/sme/service \
	store:user/shared/storage

.PHONY: help world test check iso iso-precheck clean

help:
	@echo "AIKernel 顶层入口（在仓根执行；前置条件与故障处理见 BUILD.md）"
	@echo ""
	@echo "  make world   构建全部一方用户态件（干净树一条命令；失败即停）"
	@echo "               B2：aikernel-shell/ai 已退役，不进 world/出厂"
	@echo "  make test    跑全部测试并给统一汇总（run_all + 六套记忆门禁 + 能力审计 + world 产物核对单测）"
	@echo "  make check   轻量门：树宪章 + 出厂能力审计（不构建）"
	@echo "  make iso     打版出 ISO（仅打版机 root；前置检查不过即退出非零）"
	@echo "  make clean   清构建产物（不删仓内跟踪二进制/资产，不碰出厂树）"
	@echo ""
	@echo "可覆盖变量：FACTORY_ROOT=$(FACTORY_ROOT)"
	@echo "            AIK_IME_RIME_LIB=$(AIK_IME_RIME_LIB)"

# ===========================================================================
# make world —— 全部一方用户态件，依赖序串行
#   1) mbedTLS 静态库（user/ai-runtime/Makefile 的 mbedtls 目标，存在即短路）
#   2) 记忆层静态库：store → space → retrieval → smeconfig → engine
#   3) user/ai-runtime 主件：aik-sandbox、aik-compat、aik-gcm
#      （aikernel-shell/ai 自 B2 起退役：不进 world/出厂，显式目标保留供开发）
#   4) aistreamd（同目录出 aik-pqdump）
#   5) occ（含 occ_tui 对象）
#   6) aipd、smehttp（出 aikd）、tlsgw、autocondense 三件
#   7) aik-ime：librime 在位才建，否则明示 SKIP（不静默）
# ===========================================================================
world:
	@echo "== [world] 1/7 mbedTLS 静态库 =="
	$(MAKE) -C $(AI_RUNTIME) mbedtls
	@echo "== [world] 2/7 记忆层静态库（store -> space -> retrieval -> smeconfig -> engine）=="
	$(MAKE) -C user/shared/storage -j1 all
	$(MAKE) -C user/sme/space -j1 all
	$(MAKE) -C user/sme/retrieval -j1 all
	$(MAKE) -C user/sme/config -j1 all
	$(MAKE) -C user/sme/engine -j1 all
	@echo "== [world] 3/7 user/ai-runtime 主件（aik-sandbox / aik-compat / aik-gcm）=="
	$(MAKE) -C $(AI_RUNTIME) -j1 aik-sandbox aik-compat aik-gcm
	@echo "== [world] 4/7 aistreamd（含 ai_inject / pq_dump 测试驱动与 aik-pqdump）=="
	$(MAKE) -C $(SERVICES)/event-stream -j1 all
	@echo "== [world] 4b/7 可移动介质自动挂载辅助（AM-1，静态 setuid 件）=="
	$(MAKE) -C $(SERVICES)/automount -j1 all
	@echo "== [world] 5/7 occ（occ_tui 对象编入同一二进制）=="
	$(MAKE) -C $(AI_RUNTIME)/occ -j1 all
	$(MAKE) -C user/console/session -j1 all
	@echo "== [world] 6/7 aipd / smehttp(出 aikd) / tlsgw / autocondense 三件 =="
	$(MAKE) -C $(SERVICES)/aipd -j1 all
	$(MAKE) -C user/sme/service -j1 all
	$(MAKE) -C $(SERVICES)/tls-gateway -j1 all
	$(MAKE) -C user/ai-runtime/context -j1 all
	@echo "== [world] 7/7 aik-ime（条件件）=="
	@if [ -f "$(AIK_IME_RIME_LIB)" ]; then \
		echo "aik-ime: librime 在位（$(AIK_IME_RIME_LIB)），构建"; \
		$(MAKE) -C $(INPUT_METHOD)/aikime -j1 all RIME_LIB=$(AIK_IME_RIME_LIB); \
	else \
		echo "SKIP  aik-ime：未找到 librime 静态库 $(AIK_IME_RIME_LIB)"; \
		echo "SKIP  aik-ime：装好勘探基座（或 make world AIK_IME_RIME_LIB=<路径>）后重跑 world"; \
	fi
	@echo "== [world] 产物核对（逐件在位、可执行、非空、头可辨认；任一不合格即非零退出）=="
	@sh tools/check_world_artifacts.sh $(WORLD_ARTIFACTS) || { echo "world: 产物核对未过，见上方 BAD 行"; exit 1; }
	@if [ -f "$(AIK_IME_RIME_LIB)" ]; then \
		sh tools/check_world_artifacts.sh $(INPUT_METHOD)/aikime/aik-ime || { echo "world: aik-ime 产物核对未过，见上方 BAD 行"; exit 1; }; \
	else \
		echo "SKIP  $(INPUT_METHOD)/aikime/aik-ime（librime 不在位，按约定跳过）"; \
	fi; \
	echo "world: 全部一方用户态件在位"

# ===========================================================================
# make test —— 聚合全部测试，统一汇总；任一红即非零
#   顺序：run_all -> 六套记忆门禁 -> 出厂能力审计 -> world 产物核对单测
#   注：run_all 自 7126c14 起内含同一个 audit_occ_capabilities --check 门；
#       顶层按其任务书列为独立项再跑一次（1 秒静态检查），便于单看该项判定。
#   不重复的：六套记忆门禁各跑一次（engine 只链接 store 等库，不重跑其测试）。
#   world 产物核对单测（../tests/tools/test_check_world_artifacts.sh）测的是 world 收尾
#       调用的 tools/check_world_artifacts.sh 的判定合同：临时目录自管（设
#       TMPDIR 沿用，未设在当前目录自建私有目录、结束即删），不碰真产物。
#   tools-tests：tools/check_commits.py（每笔提交说明的门）的自测逐件显式列出，
#       不走 unittest discover——该自测把 sys.argv[1] 当可选被测工具路径，而
#       discover 模式下 argv[1] 是字面量 discover，导入即退 2（../tests/tools/
#       现仅此一件 test_*.py；../tests/Makefile 的 tools 目标跑同一条命令）。
# ===========================================================================
test:
	@set -u; pass=0; fail=0; failed=""; \
	run() { \
		n=$$1; shift; \
		printf '\n== [test] %s ==\n' "$$n"; \
		if "$$@"; then printf 'PASS  %s\n' "$$n"; pass=$$((pass+1)); \
		else printf 'FAIL  %s\n' "$$n"; fail=$$((fail+1)); failed="$$failed $$n"; fi; \
	}; \
	run run_all bash $(TESTS_DIR)/ai-runtime/suite/run_all.sh; \
	for d in $(MEM_GATES); do \
		run "mem-$${d%%:*}" $(MAKE) -C "$${d#*:}" -j1 test; \
	done; \
	run audit-occ-capabilities python3 tools/audit_occ_capabilities.py --check; \
	run third-party-lock-selftest python3 build/third_party_lock.py --selftest; \
	run build-repro-compare-selftest python3 build/build_repro_compare.py --selftest; \
	run world-artifacts-check sh $(TESTS_DIR)/tools/test_check_world_artifacts.sh; \
	run tools-tests python3 -I -B $(TESTS_DIR)/tools/test_check_commits.py; \
	printf '\nSUMMARY: pass=%d fail=%d\n' "$$pass" "$$fail"; \
	if [ "$$fail" -ne 0 ]; then printf 'FAILED:%s\n' "$$failed"; exit 1; fi; \
	echo "ALL PASS"

# ===========================================================================
# make check —— 轻量门，不构建
# ===========================================================================
check:
	@echo "== [check] 树宪章（tools/check_tree.sh）=="
	bash tools/check_tree.sh
	@echo "== [check] 出厂能力审计（audit_occ_capabilities --check）=="
	python3 tools/audit_occ_capabilities.py --check
	python3 build/gen_catalog_snapshot.py --selftest
	@echo "check: 两道门全过"

# ===========================================================================
# CON-02(g) 线 G：审计正式账本守护 aik-auditd（独立构建目标）
#   不进 world 产物清单（清单语义与出厂登记归主会话合并时统一定）；
#   产物 user/services/aik-auditd/aik-auditd（不入库，装机时按清单装）。
# ===========================================================================
.PHONY: aik-auditd
aik-auditd:
	$(MAKE) -C $(SERVICES)/aik-auditd -j1 all

# ===========================================================================
# make iso —— 打版（真跑由主会话在打版机 root 下串行执行）
#   前置检查全部通过才会往下走；任一不满足即打印指引并非零退出，不做半途写入。
# ===========================================================================
iso: iso-precheck
	AIK_REPO="$(CURDIR)" AIK_VERSION_FILE="$(abspath $(VERSION_FILE))" AIK_FACTORY_ROOT="$(abspath $(FACTORY_ROOT))" python3 "$(REFRESH_SCRIPT)"
	AIK_REPO="$(CURDIR)" AIK_VERSION_FILE="$(abspath $(VERSION_FILE))" AIK_FACTORY_ROOT="$(abspath $(FACTORY_ROOT))" bash "$(ISO_SCRIPT)"

iso-precheck:
	@set -e; \
	printf '== [iso] 前置检查（root / 版本单点 / 出厂树可写 / 既有脚本在位）==\n'; \
	if [ "$$(id -u)" != "0" ]; then \
		echo "iso: 需要 root。非 root 下不做任何写入，直接退出。"; \
		echo "iso: 在打版机上执行 'sudo make iso'；且先跑过 'make world'（出厂面按清单审计仓内构建件）。"; \
		exit 1; \
	fi; \
	if [ ! -s "$(VERSION_FILE)" ]; then \
		echo "iso: $(VERSION_FILE) 缺失或为空（版本号单点）"; exit 1; \
	fi; \
	ver=$$(cat "$(VERSION_FILE)"); \
	case "$$ver" in \
		0.1.0-alpha.*) : ;; \
		*) echo "iso: $(VERSION_FILE) 版本串 '$$ver' 不是 0.1.0-alpha.* 形态"; exit 1 ;; \
	esac; \
	if [ ! -d "$(FACTORY_ROOT)" ]; then \
		echo "iso: 出厂树 $(FACTORY_ROOT) 不存在（可用 FACTORY_ROOT=<路径> 覆盖）"; exit 1; \
	fi; \
	if [ ! -w "$(FACTORY_ROOT)" ]; then \
		echo "iso: 出厂树 $(FACTORY_ROOT) 不可写（refresh 要按清单装件）；修正权限或用 root 重跑"; \
		exit 1; \
	fi; \
	[ -f "$(REFRESH_SCRIPT)" ] || { echo "iso: 缺 $(REFRESH_SCRIPT)"; exit 1; }; \
	[ -f "$(ISO_SCRIPT)" ] || { echo "iso: 缺 $(ISO_SCRIPT)"; exit 1; }; \
	echo "iso: 前置通过（root；$(VERSION_FILE)=$$ver；出厂树 $(FACTORY_ROOT) 可写）"

# ============================================================================
# make source-package —— 源码包（从对象库出，不读工作区未跟踪件）
#   定义只有一条：本源码仓（system/）全部被跟踪文件；docs/ 与 tests/ 已拆到
#   工作区顶层，不在包里。对没有工作区改动的树，包内容只取决于 HEAD，逐字节可复现。
#   输出目录用 AIK_SOURCE_PKG_OUT 覆盖；不给则落到构建目录之外的系统临时
#   目录（mktemp -d 现造）。不写死任何家目录路径，不构建任何件。
# ============================================================================
.PHONY: source-package
source-package:
	@set -e; \
	out=$(AIK_SOURCE_PKG_OUT); \
	if [ -z "$$out" ]; then out="$$(mktemp -d)/aik-source-pkg"; fi; \
	mkdir -p "$$out"; \
	head=$$(git --no-optional-locks rev-parse --short HEAD); \
	tar_name="$$out/aik-source-$$head.tar"; \
	git --no-optional-locks archive --format=tar --output="$$tar_name" HEAD; \
	echo "source-package: $$tar_name (every tracked file in the source repository; docs/ and tests/ live outside the repo)"

# ===========================================================================
# make clean —— 只清构建产物
#   - 复用各子目录 clean；仓内跟踪的同源锚二进制（occ / aistreamd / aipd）
#     通过命令行变量把 BIN 置空，避免子目录 clean 删掉入库件
#   - aistreamd 的 clean 不覆盖 aik-pqdump（子 Makefile 现状），本层补删
#   - mbedtls 第三方静态库与出厂树一律不动
# ===========================================================================
clean:
	@echo "== [clean] 只清构建产物（不删仓内跟踪二进制/资产，不碰出厂树）=="
	@set -e; \
	for d in $(MEM_GATES); do \
		echo "-- clean $${d#*:}"; \
		$(MAKE) -C "$${d#*:}" clean; \
	done; \
	$(MAKE) -C $(SERVICES)/tls-gateway clean; \
	$(MAKE) -C $(INPUT_METHOD)/aikime clean; \
	$(MAKE) -C user/ai-runtime/context clean; \
	echo "-- clean $(AI_RUNTIME)（aikernel-shell / ai / aik-sandbox / aik-compat / aik-gcm）"; \
	$(MAKE) -C $(AI_RUNTIME) clean; \
	echo "-- clean $(AI_RUNTIME)/occ 构建目录（保留入库同源锚 occ 二进制）"; \
	$(MAKE) -C $(AI_RUNTIME)/occ clean BIN_OCC=; \
	echo "-- clean $(AI_RUNTIME)/occ/occ_tui"; \
	$(MAKE) -C user/console/tui clean; \
	$(MAKE) -C user/console/session clean; \
	echo "-- clean $(SERVICES)/event-stream 构建目录（保留入库同源锚 aistreamd 二进制）"; \
	$(MAKE) -C $(SERVICES)/event-stream clean BIN=; \
	rm -f $(SERVICES)/event-stream/aik-pqdump; \
	echo "-- clean $(SERVICES)/aipd 构建目录（保留入库同源锚 aipd 二进制）"; \
	$(MAKE) -C $(SERVICES)/aipd clean BIN=; \
	echo "clean: 完成（mbedtls 第三方库与出厂树未动）"
