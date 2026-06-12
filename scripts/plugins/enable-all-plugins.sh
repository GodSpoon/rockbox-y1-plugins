#!/bin/bash
# Enable all available plugins in apps/plugins/SOURCES

SOURCES="vendor/rockbox-y1/apps/plugins/SOURCES"

# Backup
cp "$SOURCES" "$SOURCES.bak"

# Uncomment or add major plugin categories
cat >> "$SOURCES" << 'EOF'

# === Y1 Plugin Pack (All Enabled) ===
# Games
rockboy
doom
quake
wolf3d
duke3d
xworld
2048
sudoku
solitaire
chess
minesweeper
pacbox
chip8
zxbox
# video games (emulators)
# infones  # Enable when port complete

# Media
mpegplayer
pictureflow
# fft      # Spectrum analyzer

# Utilities
clock
calendar
calculator
text_editor
# stopwatch
# battery_test
EOF

echo "[*] Plugins enabled. Run build-rockbox.sh to compile."
