.DEFAULT_GOAL := build

BUILD_DIR := build
RELEASE_DIR := $(BUILD_DIR)/release
DEBUG_DIR := $(BUILD_DIR)/debug
DIST_DIR := $(BUILD_DIR)/dist

.PHONY: build # Build the project with release configuration
build:
	@meson setup --buildtype release --cross cross-win64.ini $(RELEASE_DIR)
	@ninja -C $(RELEASE_DIR)

.PHONY: debug # Build the project with debug configuration
debug:
	@meson setup --buildtype debug --cross cross-win64.ini $(DEBUG_DIR)
	@ninja -C $(DEBUG_DIR)

.PHONY: clean
clean:
	@-rm -rf $(BUILD_DIR) subprojects/minhook-1.3.3

.PHONY: dist
dist: build
	@mkdir -p $(DIST_DIR)
	@cp doorstop_config.ini $(RELEASE_DIR)/src/doorstop.dll $(DIST_DIR)/
	@bsdtar -caf $(BUILD_DIR)/doorstop.zip -C $(DIST_DIR) `ls $(DIST_DIR)`
