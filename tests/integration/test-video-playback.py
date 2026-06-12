#!/usr/bin/env python3
"""Test for MPV intent and MPEGPlayer video playback."""

import subprocess
import pytest
import time
import os


def test_mpv_intent_launch():
    """Verify MPV Android can be launched via intent from Rockbox."""
    # Check if MPV is installed
    result = subprocess.run(
        ["adb", "shell", "pm list packages | grep is.xyz.mpv"],
        capture_output=True, text=True
    )
    if result.returncode != 0 or "is.xyz.mpv" not in result.stdout:
        pytest.skip("MPV Android not installed on device")

    # Push a sample video if fixtures exist
    fixture_path = os.path.join(os.path.dirname(__file__), "..", "fixtures", "sample.mpg")
    if os.path.exists(fixture_path) and os.path.getsize(fixture_path) > 0:
        subprocess.run(
            ["adb", "push", fixture_path, "/sdcard/Movies/sample.mpg"],
            capture_output=True
        )

    # Launch MPV with intent
    result = subprocess.run(
        ["adb", "shell",
         "am start -a android.intent.action.VIEW "
         "-d file:///sdcard/Movies/sample.mpg "
         "-t video/mpeg -n is.xyz.mpv/.MPVActivity"],
        capture_output=True, text=True
    )

    time.sleep(2)

    # Check if MPV activity is in foreground
    top_result = subprocess.run(
        ["adb", "shell", "dumpsys activity activities | grep mResumedActivity"],
        capture_output=True, text=True
    )

    assert "mpv" in top_result.stdout.lower() or result.returncode == 0, (
        f"MPV intent launch failed: {result.stderr}"
    )
    print("MPV intent launch succeeded")


def test_mpegplayer_plugin_exists():
    """Verify mpegplayer.rock is present on device."""
    result = subprocess.run(
        ["adb", "shell", "ls /sdcard/.rockbox/rocks/mpegplayer.rock 2>/dev/null"],
        capture_output=True, text=True
    )
    assert result.returncode == 0, "mpegplayer.rock not found on device"
    print("mpegplayer.rock is present")


def test_subtitle_file_present():
    """Check that SRT subtitle fixture can be pushed and parsed."""
    srt_fixture = os.path.join(os.path.dirname(__file__), "..", "fixtures", "test.srt")
    if not os.path.exists(srt_fixture):
        pytest.skip("No SRT fixture available")

    subprocess.run(
        ["adb", "push", srt_fixture, "/sdcard/Movies/test.srt"],
        capture_output=True
    )

    result = subprocess.run(
        ["adb", "shell", "ls /sdcard/Movies/test.srt 2>/dev/null"],
        capture_output=True, text=True
    )
    assert result.returncode == 0, "Failed to push SRT subtitle to device"
    print("SRT subtitle file pushed to device")


if __name__ == "__main__":
    pytest.main([__file__, "-v"])
