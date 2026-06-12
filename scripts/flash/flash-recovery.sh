#!/bin/bash
# TWRP/Custom Recovery flash script for Innioasis Y1
set -euo pipefail

ZIP_SRC="${1:-firmware_output/rockbox.zip}"
RECOVERY_ZIP="firmware_output/y1-rockbox-update.zip"
DEVICE_RECOVERY_PATH="/sdcard/y1-rockbox-update.zip"

# Build a TWRP-compatible update zip
build_recovery_zip() {
    local src="$1"
    local out="$2"
    local tmpdir="$(mktemp -d)"

    echo "[*] Building recovery flashable zip..."
    mkdir -p "$tmpdir/META-INF/com/google/android"

    # updater-script: extract .rockbox to /sdcard
    cat > "$tmpdir/META-INF/com/google/android/updater-script" << 'EOF'
ui_print("Rockbox Y1 Plugin Update");
ui_print("Extracting to /sdcard...");
package_extract_dir(".rockbox", "/sdcard/.rockbox");
ui_print("Done.");
EOF

    # update-binary stub (bash script for compatibility)
    cat > "$tmpdir/META-INF/com/google/android/update-binary" << 'EOF'
#!/sbin/sh
# Recovery update-binary stub
exit 0
EOF
    chmod 755 "$tmpdir/META-INF/com/google/android/update-binary"

    # Extract rockbox.zip contents into the recovery zip
    if [ -f "$src" ]; then
        unzip -q "$src" -d "$tmpdir/"
    else
        echo "[!] Source zip not found: $src"
        exit 1
    fi

    # Package
    (cd "$tmpdir" && zip -r "$out" . -x "*.DS_Store")
    rm -rf "$tmpdir"
    echo "[*] Created: $out"
}

# Flash via ADB to recovery
flash_recovery() {
    echo "[*] Pushing recovery zip to device..."
    adb push "$RECOVERY_ZIP" "$DEVICE_RECOVERY_PATH"

    echo "[*] Rebooting to recovery..."
    adb reboot recovery

    echo "[*] Waiting for recovery..."
    sleep 15

    echo "[*] Installing via TWRP sideload..."
    adb sideload "$RECOVERY_ZIP"

    echo "[*] Recovery flash complete."
}

# Main
case "${1:-}" in
    --build-only)
        build_recovery_zip "$ZIP_SRC" "$RECOVERY_ZIP"
        ;;
    *)
        build_recovery_zip "$ZIP_SRC" "$RECOVERY_ZIP"
        flash_recovery
        ;;
esac
