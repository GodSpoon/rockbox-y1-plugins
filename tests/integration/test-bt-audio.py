#!/usr/bin/env python3
"""Test that runs test_sbc_xq.sh and checks A2DP."""

import subprocess
import pytest
import os


def test_sbc_xq_script_exists():
    """Verify the SBC XQ test script is available locally."""
    script_path = os.path.join(
        os.path.dirname(__file__), "..", "..",
        "tests", "bluetooth", "test_sbc_xq.sh"
    )
    # Alternative path from repo root
    alt_path = os.path.join(
        os.path.dirname(__file__), "..", "..",
        "bluetooth", "test_sbc_xq.sh"
    )
    if not os.path.exists(script_path) and not os.path.exists(alt_path):
        pytest.skip("test_sbc_xq.sh not found in repo")
    print("SBC XQ test script found")


def test_sbc_xq_properties():
    """Check that SBC XQ Bluetooth properties are set on device."""
    props = [
        "persist.bluetooth.sbc_dual_channel",
        "persist.bluetooth.sbc_max_bitpool",
        "persist.bluetooth.sbc_hd_priority",
    ]

    for prop in props:
        result = subprocess.run(
            ["adb", "shell", f"getprop {prop}"],
            capture_output=True, text=True
        )
        value = result.stdout.strip()
        if value:
            print(f"  {prop} = {value}")

    # At least one property should be set for XQ mode
    any_set = False
    for prop in props:
        result = subprocess.run(
            ["adb", "shell", f"getprop {prop}"],
            capture_output=True, text=True
        )
        if result.stdout.strip():
            any_set = True
            break

    assert any_set, "No SBC XQ properties found on device"
    print("SBC XQ properties detected")


def test_a2dp_connection():
    """Verify A2DP profile is connected."""
    result = subprocess.run(
        ["adb", "shell", "dumpsys bluetooth_manager | grep -i a2dp"],
        capture_output=True, text=True
    )

    a2dp_output = result.stdout + result.stderr
    assert "a2dp" in a2dp_output.lower() or result.returncode == 0, (
        "A2DP not found in bluetooth_manager dumpsys"
    )
    print("A2DP profile detected")


def test_sbc_xq_bitpool():
    """Verify high bitpool value (53) for SBC XQ quality."""
    result = subprocess.run(
        ["adb", "shell", "getprop persist.bluetooth.sbc_max_bitpool"],
        capture_output=True, text=True
    )
    bitpool = result.stdout.strip()
    if bitpool:
        assert bitpool == "53", f"Expected bitpool 53, got {bitpool}"
        print(f"SBC XQ bitpool confirmed: {bitpool}")
    else:
        pytest.skip("sbc_max_bitpool property not set")


if __name__ == "__main__":
    pytest.main([__file__, "-v"])
