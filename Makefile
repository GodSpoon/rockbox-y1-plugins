# Makefile -- Unified build orchestration

ROCKBOX_DIR = vendor/rockbox-y1
BUILD_JOBS = $(shell nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)
PATCH_DIR = patches

.PHONY: all setup patch build build-plugins flash test ci clean release

all: setup patch build

# Clone and setup submodules
setup:
	git submodule update --init --recursive
	$(ROCKBOX_DIR)/tools/configure --help >/dev/null 2>&1 || \
	    (cd $(ROCKBOX_DIR) && ./tools/rockboxdev.sh)

# Apply all patches
patch:
	@echo "[*] Applying patches..."
	@for p in $(PATCH_DIR)/*.patch; do \
	    if [ -f "$$p" ]; then \
	        echo "  -> $$p"; \
	        (cd $(ROCKBOX_DIR) && patch -p1 < ../../$$p) || \
	            echo "  WARNING: patch $$p may already be applied"; \
	    fi \
	done

# Build Rockbox + all plugins
build:
	cd $(ROCKBOX_DIR) && ./tools/configure --target=sdlapp
	cd $(ROCKBOX_DIR) && make -j$(BUILD_JOBS)
	cd $(ROCKBOX_DIR) && make -j$(BUILD_JOBS) zip
	cp $(ROCKBOX_DIR)/rockbox.zip firmware_output/

# Build only plugins
build-plugins:
	cd $(ROCKBOX_DIR) && make -j$(BUILD_JOBS) rocks
	scripts/install/install-plugins-adb.sh

# Flash to device
flash:
	scripts/flash/flash-adb.sh firmware_output/rockbox.zip

# Run test suite
test:
	cd tests && pytest -v

# Full CI pipeline
ci: clean setup patch build test
	@echo "[*] CI pipeline complete"

# Create release
release:
	scripts/build/create-release.sh

clean:
	cd $(ROCKBOX_DIR) && make clean 2>/dev/null || true
	rm -rf firmware_output/*
