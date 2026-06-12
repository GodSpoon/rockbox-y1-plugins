#!/bin/bash
# SBC XQ (Dual Channel) Enable for Innioasis Y1
# Must be run as root on the device

set -e

echo "[*] Enabling SBC XQ (Dual Channel) mode..."

# Required properties for SBC Dual Channel
settings put global bluetooth_a2dp_codec_priority sbc
setprop persist.bluetooth.sbc_hd_priority true
setprop persist.bluetooth.sbc_hd_higher_bitrate 1
setprop persist.bluetooth.sbc_dual_channel 1
setprop persist.bluetooth.sbc_max_bitpool 53
setprop persist.bluetooth.sbc_min_bitpool 19

# Optional: boost SBC bitrate further
setprop persist.bluetooth.sbc_bitpool 53
setprop persist.bluetooth.sbc_hq true

# Apply to Bluetooth stack config
mkdir -p /data/misc/bluetooth
chmod 770 /data/misc/bluetooth

cat > /data/misc/bluetooth/bt_stack.conf << 'EOF'
# SBC XQ Configuration
SbcPriority = SBC_DUAL_CHANNEL
SbcBitpool = 53
SbcMinBitpool = 19
SbcBlocks = 16
SbcSubbands = 8
SbcAllocMode = loudness
EOF

chmod 660 /data/misc/bluetooth/bt_stack.conf
chown bluetooth:bluetooth /data/misc/bluetooth/bt_stack.conf

echo "[*] SBC XQ enabled. Reboot required."
echo "[*] Verify after reboot with: dumpsys bluetooth_manager | grep -i sbc"
