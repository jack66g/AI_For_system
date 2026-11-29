# Test entry points that need explicit environments.
.DEFAULT_GOAL := inventory

ROOT := $(abspath ..)
AI := $(ROOT)/agent/ai
XVFB ?= /usr/bin/Xvfb

.PHONY: inventory console desktop x11 packaging
inventory:
	@cat "$(ROOT)/tests/catalog.tsv"

console:
	$(MAKE) -C "$(AI)/occ" -j1 test
	$(MAKE) -C "$(ROOT)/user/console/tui" -j1 test

desktop:
	$(MAKE) -C "$(ROOT)/user/ai-runtime/observation" BUILD_DIR="$(BUILD_DIR)" -j1 test
	$(MAKE) -C "$(ROOT)/user/desktop/native" BUILD_DIR="$(BUILD_DIR)" -j1 test test-chat test-ime test-component test-model-setup test-canvas test-canvas-draft test-apps

x11:
	$(MAKE) -C "$(ROOT)/user/desktop/native" BUILD_DIR="$(BUILD_DIR)" XVFB="$(XVFB)" -j1 test-x11

packaging:
	python3 "$(ROOT)/packaging/factory/factory_manifest.py" --selftest
	python3 "$(ROOT)/build/factory_tree_inventory.py" --selftest
