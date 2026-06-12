#!/bin/bash
# SBC XQ (Dual Channel) Disable for Innioasis Y1
# Reverses SBC XQ settings back to defaults
# Must be run as root on the device

set -e

echo "[*] Disabling SBC XQ (Dual Channel) mode..."

# Reset properties to defaults
settings put global bluetooth_a2dp_codec_priority auto
setprop persist.bluetooth.sbc_hd_priority false
setprop persist.bluetooth.sbc_hd_higher_bitrate 0
setprop persist.bluetooth.sbc_dual_channel 0
setprop persist.bluetooth.sbc_max_bitpool 53
setprop persist.bluetooth.sbc_min_bitpool 19
setprop persist.bluetooth.sbc_bitpool 53
setprop persist.bluetooth.sbc_hq false

# Restore default Bluetooth stack config
mkdir -p /data/misc/bluetooth
chmod 770 /data/misc/bluetooth

cat > /data/misc/bluetooth/bt_stack.conf << 'EOF'
# Default Bluetooth Stack Configuration
SbcPriority = SBC_JOINT_STEREO
SbcBitpool = 53
SbcMinBitpool = 2
SbcBlocks = 16
SbcSubbands = 8
SbcAllocMode = loudness
EOF

chmod 660 /data/misc/bluetooth/bt_stack.conf
chown bluetooth:bluetooth /data/misc/bluetooth/bt_stack.conf

echo "[*] SBC XQ disabled. Default SBC settings restored."
echo "[*] Reboot required for changes to take effect."
