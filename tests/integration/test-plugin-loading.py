#!/usr/bin/env python3
"""Test that all expected plugins load successfully on Y1."""

import subprocess
import pytest
import json

EXPECTED_PLUGINS = [
    "rockboy.rock",      # Game Boy/GBC emulator
    "mpegplayer.rock",   # Video player
    "doom.rock",         # Doom
    "quake.rock",        # Quake
    "pictureflow.rock",  # CoverFlow
    "pacbox.rock",       # Pac-Man
    "zxbox.rock",        # ZX Spectrum
    "solitaire.rock",    # Card game
    "minesweeper.rock",  # Minesweeper
    "2048.rock",         # 2048 puzzle
]

def get_device_plugins():
    """List plugins installed on device via ADB."""
    result = subprocess.run(
        ["adb", "shell", "ls /sdcard/.rockbox/rocks/*.rock 2>/dev/null"],
        capture_output=True, text=True
    )
    if result.returncode != 0:
        return []
    return [p.strip().split("/")[-1] for p in result.stdout.split("\n") if p.strip()]

def test_plugins_exist():
    """Verify all expected plugins are present on device."""
    device_plugins = get_device_plugins()
    missing = [p for p in EXPECTED_PLUGINS if p not in device_plugins]

    if missing:
        pytest.fail(f"Missing plugins: {missing}")

    print(f"✓ All {len(EXPECTED_PLUGINS)} expected plugins found")

def test_plugin_loading():
    """Test that key plugins can be loaded without crashing."""
    for plugin in ["rockboy.rock", "mpegplayer.rock", "2048.rock"]:
        result = subprocess.run(
            ["adb", "shell", f"cd /sdcard/.rockbox/rocks && ./{plugin} --test-load"],
            capture_output=True, text=True, timeout=10
        )
        assert result.returncode == 0, f"{plugin} failed to load: {result.stderr}"
        print(f"✓ {plugin} loads successfully")

if __name__ == "__main__":
    pytest.main([__file__, "-v"])
