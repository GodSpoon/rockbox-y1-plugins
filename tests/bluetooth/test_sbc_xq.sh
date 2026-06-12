#!/bin/bash
# Verify SBC XQ is active

adb shell dumpsys bluetooth_manager | grep -i "codec.*sbc" > /tmp/bt_codec.txt
if grep -q "Dual" /tmp/bt_codec.txt || grep -q "53" /tmp/bt_codec.txt; then
    echo "PASS: SBC XQ detected"
    cat /tmp/bt_codec.txt
    exit 0
else
    echo "FAIL: SBC XQ not detected"
    cat /tmp/bt_codec.txt
    exit 1
fi
