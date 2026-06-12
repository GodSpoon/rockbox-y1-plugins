import pytest
import subprocess
import time


def get_device_serial():
    """Return the serial of the first connected ADB device, or 'unknown'."""
    result = subprocess.run(["adb", "devices"], capture_output=True, text=True)
    for line in result.stdout.strip().splitlines()[1:]:
        parts = line.split()
        if len(parts) >= 2 and parts[1] == "device":
            return parts[0]
    return "unknown"


def get_rockbox_version():
    """Return the Rockbox version string reported by the device, or 'unknown'."""
    result = subprocess.run(
        ["adb", "shell", "dumpsys", "package", "org.rockbox", "|", "grep", "versionName"],
        capture_output=True, text=True
    )
    for line in result.stdout.splitlines():
        if "versionName" in line:
            return line.split("=")[-1].strip()
    return "unknown"


@pytest.fixture(scope="session")
def y1_device():
    """Ensure Y1 is connected via ADB."""
    result = subprocess.run(["adb", "devices"], capture_output=True, text=True)
    if "device" not in result.stdout:
        pytest.skip("Y1 device not connected via ADB")

    # Wait for Rockbox service
    subprocess.run(["adb", "wait-for-device"])
    time.sleep(2)  # Let Rockbox start

    return {
        "serial": get_device_serial(),
        "model": "Innioasis Y1",
        "rockbox_version": get_rockbox_version()
    }

@pytest.fixture
def plugin_loaded(y1_device, plugin_name):
    """Load a plugin and verify it starts."""
    result = subprocess.run(
        ["adb", "shell", f"am start -n org.rockbox/.RockboxActivity -e plugin {plugin_name}"],
        capture_output=True, text=True
    )
    time.sleep(1)
    yield result.returncode == 0
    # Unload plugin
    subprocess.run(["adb", "shell", "input keyevent BACK"])
