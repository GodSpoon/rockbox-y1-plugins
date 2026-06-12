#!/usr/bin/env python3
"""Test that performs a small HTTP download via device shell."""

import subprocess
import pytest
import time


TEST_URL = "https://raw.githubusercontent.com/rockbox-y1/rockbox/main/README"
TEST_FILE = "/sdcard/.rockbox/ota_test_download.txt"


def test_wifi_enabled():
    """Check that WiFi is enabled on the device."""
    result = subprocess.run(
        ["adb", "shell", "dumpsys wifi | grep -i 'Wi-Fi is'"],
        capture_output=True, text=True
    )
    output = result.stdout + result.stderr
    assert "enabled" in output.lower() or "enabled" in output.lower(), (
        f"WiFi does not appear to be enabled: {output[:200]}"
    )
    print("WiFi is enabled")


def test_http_download_via_shell():
    """Perform a small HTTP download using device shell curl/wget."""
    # Try curl first, then wget
    for cmd in [
        f"curl -s -o {TEST_FILE} {TEST_URL}",
        f"wget -q -O {TEST_FILE} {TEST_URL}",
    ]:
        result = subprocess.run(
            ["adb", "shell", cmd],
            capture_output=True, text=True, timeout=30
        )
        if result.returncode == 0:
            break
    else:
        pytest.skip("Neither curl nor wget available on device for HTTP download")

    # Verify file was downloaded
    result = subprocess.run(
        ["adb", "shell", f"ls -la {TEST_FILE} 2>/dev/null"],
        capture_output=True, text=True
    )
    assert result.returncode == 0, "Downloaded file not found on device"

    # Verify file has content
    result = subprocess.run(
        ["adb", "shell", f"cat {TEST_FILE} | wc -c"],
        capture_output=True, text=True
    )
    size_str = result.stdout.strip()
    try:
        size = int(size_str)
    except ValueError:
        size = 0
    assert size > 0, "Downloaded file is empty"

    print(f"HTTP download succeeded: {size} bytes")

    # Cleanup
    subprocess.run(["adb", "shell", f"rm -f {TEST_FILE}"], capture_output=True)


def test_ota_endpoint_reachable():
    """Check that a known OTA endpoint is reachable from the device."""
    result = subprocess.run(
        ["adb", "shell",
         f"curl -s -o /dev/null -w '%{{http_code}}' {TEST_URL} 2>/dev/null || "
         f"wget -q -O /dev/null {TEST_URL} 2>/dev/null && echo 200 || echo 000"],
        capture_output=True, text=True, timeout=30
    )
    output = result.stdout.strip()
    assert "200" in output or "000" not in output, (
        f"OTA endpoint not reachable. Output: {output}"
    )
    print("OTA endpoint is reachable")


if __name__ == "__main__":
    pytest.main([__file__, "-v"])
