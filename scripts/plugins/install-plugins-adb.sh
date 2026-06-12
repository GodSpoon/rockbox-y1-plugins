#!/bin/bash
# Push compiled plugins directly to device

PLUGINS_DIR="${1:-vendor/rockbox-y1/apps/plugins}"
DEVICE_ROCKS="/sdcard/.rockbox/rocks"

echo "[*] Building plugins..."
cd vendor/rockbox-y1 && make -j"$(nproc)" rocks

echo "[*] Pushing plugins to device..."
adb shell "mkdir -p $DEVICE_ROCKS"

# Push all .rock files
find "$PLUGINS_DIR" -name "*.rock" -type f | while read -r rock; do
    plugin_name="$(basename "$rock")"
    echo "  → $plugin_name"
    adb push "$rock" "$DEVICE_ROCKS/$plugin_name"
done

echo "[*] Verifying..."
adb shell "ls -la $DEVICE_ROCKS/ | head -20"
PLUGIN_COUNT=$(adb shell "ls $DEVICE_ROCKS/*.rock 2>/dev/null | wc -l" | tr -d '\r')
echo "[*] Installed $PLUGIN_COUNT plugins"
