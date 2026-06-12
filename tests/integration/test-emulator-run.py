#!/usr/bin/env python3
"""Test that launches an emulator plugin and checks it doesn't crash."""

import subprocess
import pytest
import time


EMULATOR_PLUGINS = [
    "rockboy.rock",   # Game Boy / Game Boy Color
    "pacbox.rock",    # Pac-Man arcade
    "zxbox.rock",     # ZX Spectrum
    # "infones.rock", # InfoNES (when port is complete)
]


def test_emulator_plugin_loads():
    """Launch each emulator plugin and verify no crash within 5 seconds."""
    for plugin in EMULATOR_PLUGINS:
        # Check plugin exists
        result = subprocess.run(
            ["adb", "shell", f"ls /sdcard/.rockbox/rocks/{plugin} 2>/dev/null"],
            capture_output=True, text=True
        )
        if result.returncode != 0:
            pytest.skip(f"{plugin} not installed on device")

        # Clear logcat
        subprocess.run(["adb", "logcat", "-c"], capture_output=True)

        # Launch plugin via Rockbox activity
        result = subprocess.run(
            ["adb", "shell",
             f"am start -n org.rockbox/.RockboxActivity -e plugin {plugin}"],
            capture_output=True, text=True
        )
        assert result.returncode == 0, f"Failed to launch {plugin}: {result.stderr}"

        time.sleep(5)

        # Check logcat for crash indicators
        log_result = subprocess.run(
            ["adb", "logcat", "-d", "-s", "AndroidRuntime:E", "Rockbox:E"],
            capture_output=True, text=True, timeout=10
        )
        crash_indicators = ["FATAL EXCEPTION", "SIGSEGV", "SIGABRT", "crash"]
        log_output = log_result.stdout + log_result.stderr
        for indicator in crash_indicators:
            assert indicator not in log_output, (
                f"{plugin} crashed: {indicator} found in logcat"
            )

        # Go back to clean state
        subprocess.run(["adb", "shell", "input keyevent BACK"], capture_output=True)
        time.sleep(1)

        print(f"{plugin} launched without crash")


def test_emulator_save_state_directory():
    """Verify save state directory exists or can be created."""
    result = subprocess.run(
        ["adb", "shell", "mkdir -p /sdcard/.rockbox/savestates && echo OK"],
        capture_output=True, text=True
    )
    assert "OK" in result.stdout, "Failed to create savestate directory"
    print("Savestate directory ready")


if __name__ == "__main__":
    pytest.main([__file__, "-v"])
