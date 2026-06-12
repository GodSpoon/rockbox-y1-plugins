#!/bin/bash
# ============================================================================
# download-extras.sh — Archive extra Rockbox themes, icon sets, and Doom WADs
# that are no longer in the user’s Downloads folder but still exist on the net.
#
# These are mostly 320x240 colour themes (iPod Video/Colour class) and are
# stored here "for later" rather than installed on the 160x128 iPod 3G.
# ============================================================================

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

THEME_DIR="$SCRIPT_DIR/themes"
ICON_DIR="$SCRIPT_DIR/icons"
DOOM_DIR="$SCRIPT_DIR/doom"

mkdir -p "$THEME_DIR" "$ICON_DIR" "$DOOM_DIR"

# Theme list: each line is "themeid|filename"
THEME_LIST="$SCRIPT_DIR/theme-list.txt"
cat > "$THEME_LIST" <<'EOF'
3693|OP_1
3880|SNAZx90
3902|Obsede'
3627|SNAZZY v3.03
3633|OneBitMono
3930|Wii_menu
3911|Pixel_Computer
3936|Snappy
3987|SNARTYNEON
3998|SNARTYGREY
3950|BACKBONE
3951|CrazyBitMono
4030|v1.0
4037|SNAZZPKT
4040|minimal_RTCsync
4043|Jive_mono
4060|Horizon-v1.5a
4059|RatPod
3819|OneBitMono2
3817|One_Bit_VFD
EOF

ICON_URL="https://www.rockbox.org/realwiki/pub/Main/IconSets/Iconsets-full-20070429.zip"
DOOM_URLS=(
    "https://www.gamers.org/pub/idgames/levels/doom2/Ports/megawads/aaliens.zip"
    "https://youfailit.net/pub/idgames/levels/doom2/Ports/a-c/cosmogenesis.zip"
)

MANIFEST="$SCRIPT_DIR/manifest.txt"
echo "Rockbox extras archive manifest" > "$MANIFEST"
echo "Generated: $(date)" >> "$MANIFEST"
echo "================================" >> "$MANIFEST"
echo "" >> "$MANIFEST"

echo "=== Downloading themes ==="
while IFS='|' read -r id name; do
    [ -n "$id" ] || continue
    out="$THEME_DIR/${name}.zip"
    url="https://themes.rockbox.org/download.php?themeid=$id"
    echo "[$id] $name"
    if [ -f "$out" ]; then
        echo "  already exists, skipping"
    else
        curl -fsSL -o "$out" "$url"
    fi
    echo "THEME: $name" >> "$MANIFEST"
    echo "  URL: $url" >> "$MANIFEST"
    echo "  FILE: $out" >> "$MANIFEST"
    echo "" >> "$MANIFEST"
done < "$THEME_LIST"

echo ""
echo "=== Downloading icon set ==="
ICON_OUT="$ICON_DIR/Iconsets-full-20070429.zip"
if [ -f "$ICON_OUT" ]; then
    echo "already exists, skipping"
else
    curl -fsSL -o "$ICON_OUT" "$ICON_URL"
fi
echo "ICONSET: Iconsets-full-20070429" >> "$MANIFEST"
echo "  URL: $ICON_URL" >> "$MANIFEST"
echo "  FILE: $ICON_OUT" >> "$MANIFEST"
echo "" >> "$MANIFEST"

echo ""
echo "=== Downloading Doom WADs ==="
for url in "${DOOM_URLS[@]}"; do
    fname="$(basename "$url")"
    out="$DOOM_DIR/$fname"
    echo "$fname"
    if [ -f "$out" ]; then
        echo "  already exists, skipping"
    else
        curl -fsSL -o "$out" "$url"
    fi
    echo "DOOM WAD: $fname" >> "$MANIFEST"
    echo "  URL: $url" >> "$MANIFEST"
    echo "  FILE: $out" >> "$MANIFEST"
    echo "" >> "$MANIFEST"
done

echo ""
echo "=== Done ==="
echo "Manifest: $MANIFEST"
find "$SCRIPT_DIR" -type f | sort
