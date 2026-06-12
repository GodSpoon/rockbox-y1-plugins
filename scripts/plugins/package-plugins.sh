#!/bin/bash
# Package all .rock plugin files into a zip under firmware_output/plugins/

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"

PLUGINS_DIR="${1:-$REPO_ROOT/vendor/rockbox-y1/apps/plugins}"
OUTPUT_DIR="$REPO_ROOT/firmware_output/plugins"
ZIPFILE="$OUTPUT_DIR/rockbox-plugins.zip"

echo "[*] Packaging plugins..."
echo "    Source: $PLUGINS_DIR"
echo "    Output: $ZIPFILE"

# Create output directory
mkdir -p "$OUTPUT_DIR"

# Find all .rock files
ROCK_FILES=$(find "$PLUGINS_DIR" -name "*.rock" -type f 2>/dev/null || true)

if [ -z "$ROCK_FILES" ]; then
    echo "[!] WARNING: No .rock files found in $PLUGINS_DIR"
    echo "    Build plugins first with: make rocks"
    exit 1
fi

ROCK_COUNT=$(echo "$ROCK_FILES" | wc -l | tr -d ' ')
echo "[*] Found $ROCK_COUNT plugin rocks"

# Create zip with .rockbox/rocks/ structure
rm -f "$ZIPFILE"

# Build zip from a temp directory with correct structure
TMPDIR=$(mktemp -d)
trap 'rm -rf "$TMPDIR"' EXIT

mkdir -p "$TMPDIR/.rockbox/rocks"

for rock in $ROCK_FILES; do
    cp "$rock" "$TMPDIR/.rockbox/rocks/"
done

# Create the zip
cd "$TMPDIR"
zip -r "$ZIPFILE" .rockbox/

echo "[*] Packaged $ROCK_COUNT plugins into $ZIPFILE"
echo "    Size: $(du -h "$ZIPFILE" | cut -f1)"

# List contents
unzip -l "$ZIPFILE" | tail -5
