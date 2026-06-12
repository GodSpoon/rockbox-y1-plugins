#!/bin/bash
# MTK SP Flash Tool wrapper for full ROM flashing

ROM_DIR="${1:-firmware_output/rom}"
SCATTER="$ROM_DIR/MT6572_Android_scatter.txt"

echo "[*] Flashing full ROM via MTK SP Flash Tool..."
spflash_tool --scatter "$SCATTER" \
    --download-format fmt_all \
    --reboot

echo "[*] Flash complete. Device will reboot."
