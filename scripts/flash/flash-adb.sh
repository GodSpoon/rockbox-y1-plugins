#!/bin/bash
set -euo pipefail

FIRMWARE="${1:-firmware_output/rockbox.zip}"
DEVICE_PATH="/sdcard/rockbox-update.zip"

echo "[*] Waiting for device..."
adb wait-for-device

echo "[*] Pushing firmware..."
adb push "$FIRMWARE" "$DEVICE_PATH"

echo "[*] Triggering update..."
adb shell "am start -a android.intent.action.VIEW \
    -d file://$DEVICE_PATH \
    -t application/zip \
    -f 0x10000000"

echo "[*] Monitoring update..."
adb logcat -s RockboxUpdate:* | while read line; do
    echo "  $line"
    if echo "$line" | grep -q "UPDATE_COMPLETE"; then
        echo "[*] Update complete!"
        exit 0
    fi
    if echo "$line" | grep -q "UPDATE_FAILED"; then
        echo "[*] Update failed!"
        exit 1
    fi
done
