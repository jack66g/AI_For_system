# Test entry points that need explicit environments.
.DEFAULT_GOAL := inventory

ROOT := $(abspath ..)
AI := $(ROOT)/agent/ai
XVFB ?= /usr/bin/Xvfb

.PHONY: inventory console desktop web-demo x11 packaging
inventory:
	@cat "$(ROOT)/tests/catalog.tsv"

console:
	$(MAKE) -C "$(ROOT)/user/ai-runtime/occ" -j1 test
	$(MAKE) -C "$(ROOT)/user/console/tui" -j1 test

desktop:
	$(MAKE) -C "$(ROOT)/user/ai-runtime/observation" BUILD_DIR="$(BUILD_DIR)" -j1 test
	$(MAKE) -C "$(ROOT)/user/desktop/native" BUILD_DIR="$(BUILD_DIR)" -j1 test test-chat test-ime test-component test-model-setup test-canvas test-canvas-draft test-apps

# B5：web 桌面（席位进程）——desktopd 组件单测 + OCC 契约/鉴权/静态壳/
# 不再直连模型四套台架（隔离 HOME，不碰真实 ~/.occ）。
web-demo:
	$(MAKE) -C "$(ROOT)/user/desktop/web-demo" -j1 all
	$(MAKE) -C "$(ROOT)/user/desktop/web-demo" -j1 test
	@for t in test_occ_contract test_auth test_static_shell test_no_direct_model test_confirm test_model_config; do \
		echo "== $$t =="; python3 "$(ROOT)/tests/desktop/web-demo/$$t.py" || exit 1; \
	done

x11:
	$(MAKE) -C "$(ROOT)/user/desktop/native" BUILD_DIR="$(BUILD_DIR)" XVFB="$(XVFB)" -j1 test-x11

packaging:
	python3 "$(ROOT)/packaging/factory/factory_manifest.py" --selftest
	python3 "$(ROOT)/build/factory_tree_inventory.py" --selftest
