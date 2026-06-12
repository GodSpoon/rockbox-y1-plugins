#!/bin/bash
# AVRCP Media Controls and A2DP Codec Priority Setup for Innioasis Y1
# Configures Bluetooth headset controls and prioritizes A2DP codecs
# Must be run as root on the device

set -e

echo "[*] Configuring AVRCP media controls and A2DP codec priorities..."

# --- AVRCP Configuration ---
# Enable AVRCP media controls (play, pause, skip, volume)
setprop persist.bluetooth.avrcp.ct_support true
setprop persist.bluetooth.avrcp.tg_support true
setprop persist.bluetooth.avrcp.volume_control true
setprop persist.bluetooth.avrcp.browsing_support true
setprop persist.bluetooth.avrcp.coverart_support true

# Enable absolute volume control
setprop persist.bluetooth.a2dp.abs_volume_support true

# --- A2DP Codec Priority ---
# Prioritize high-quality codecs: SBC XQ > aptX HD > aptX > LDAC > SBC (default)
# The Y1's Android stack will negotiate the best available codec with the headset
settings put global bluetooth_a2dp_codec_priority sbc_xq

# Enable optional codec support if available
setprop persist.bluetooth.a2dp.codec_support_aptx true
setprop persist.bluetooth.a2dp.codec_support_aptx_hd true
setprop persist.bluetooth.a2dp.codec_support_ldac true
setprop persist.bluetooth.a2dp.codec_support_aac true

# --- Bluetooth Audio Quality Tuning ---
# Increase audio buffer for stability with high-bitrate codecs
setprop persist.bluetooth.a2dp.buffer_size_ms 20

# Disable Bluetooth audio reconfiguration on every connect (faster pairing)
setprop persist.bluetooth.a2dp.reconfig_disable true

# --- Bluetooth Manager Settings ---
# Enable AVRCP 1.6 features (cover art, browsing)
settings put global bluetooth_avrcp_version 1.6

# Enable A2DP offload if supported by hardware
settings put global bluetooth_a2dp_offload_supported 1

# --- Bluetooth Stack Config ---
cat >> /data/misc/bluetooth/bt_stack.conf << 'EOF'

# AVRCP Configuration
AvrcpEnableCoverArt = true
AvrcpEnableBrowsing = true
AvrcpVersion = 1.6

# A2DP Configuration
A2dpCodecPriority = sbc_xq,aptx_hd,ldac,aptx,aac,sbc
A2dpAbsoluteVolume = true
EOF

chmod 660 /data/misc/bluetooth/bt_stack.conf
chown bluetooth:bluetooth /data/misc/bluetooth/bt_stack.conf

echo "[*] AVRCP and A2DP codec priority configured."
echo "[*] Supported codecs (in priority order): SBC XQ, aptX HD, LDAC, aptX, AAC, SBC"
echo "[*] Reboot required for full effect."
echo "[*] Verify with: dumpsys bluetooth_manager | grep -i -E 'codec|avrcp|a2dp'"
