# Bluetooth Audio Tweaks for Rockbox Y1 (Innioasis Y1)

This document covers Bluetooth audio quality improvements, AVRCP media controls, and A2DP codec configuration for the Y1.

---

## Table of Contents

1. [SBC XQ (Dual Channel)](#sbc-xq)
2. [AVRCP Media Controls](#avrcp)
3. [A2DP Codec Priority](#a2dp-codecs)
4. [Bluetooth Stack Configuration](#bt-stack)
5. [Verification](#verification)
6. [Troubleshooting](#troubleshooting)

---

## 1. SBC XQ (Dual Channel) <a name="sbc-xq"></a>

### What is SBC XQ?

SBC XQ is a non-standard extension of the SBC Bluetooth audio codec that uses **Dual Channel** mode (separate channels instead of joint stereo) with a higher bitpool value of **53**. This achieves approximately **500 kbps** audio quality, comparable to aptX HD, without requiring proprietary codecs.

### How it Works

Standard SBC uses Joint Stereo mode at a bitpool of 32-53, resulting in ~328 kbps. SBC XQ forces:
- **Dual Channel** mode (independent left/right encoding)
- **Bitpool 53** (maximum quality)
- **16 blocks, 8 subbands** (maximum frequency resolution)
- **Loudness allocation** (optimal bit distribution)

### Enabling SBC XQ

Run the enable script on the Y1 (requires root):

```bash
adb shell su -c /system/bin/sh /sdcard/scripts/sbc_xq_enable.sh
```

Or push and execute directly:

```bash
adb push scripts/bluetooth/sbc_xq_enable.sh /data/local/tmp/
adb shell su -c "sh /data/local/tmp/sbc_xq_enable.sh"
```

### Disabling SBC XQ

To revert to default SBC settings:

```bash
adb push scripts/bluetooth/sbc_xq_disable.sh /data/local/tmp/
adb shell su -c "sh /data/local/tmp/sbc_xq_disable.sh"
```

### Files

| File | Purpose |
|------|---------|
| `scripts/bluetooth/sbc_xq_enable.sh` | Enable SBC XQ mode |
| `scripts/bluetooth/sbc_xq_disable.sh` | Revert to default SBC |
| `tests/bluetooth/test_sbc_xq.sh` | Verify SBC XQ is active |

---

## 2. AVRCP Media Controls <a name="avrcp"></a>

### What is AVRCP?

AVRCP (Audio/Video Remote Control Profile) allows Bluetooth headsets and speakers to send media control commands to the Y1:
- Play / Pause
- Next / Previous track
- Volume up / down
- Browsing (folder navigation on supported headsets)

### Configuration

The `avrcp_setup.sh` script configures:
- AVRCP Controller (CT) and Target (TG) support
- Absolute volume control
- Browsing and cover art support (AVRCP 1.6)
- A2DP codec priority ordering

### Running the Setup

```bash
adb push scripts/bluetooth/avrcp_setup.sh /data/local/tmp/
adb shell su -c "sh /data/local/tmp/avrcp_setup.sh"
```

### AVRCP Features Enabled

| Feature | Status | Description |
|---------|--------|-------------|
| Play/Pause | Enabled | Basic media control |
| Skip | Enabled | Next/previous track |
| Volume | Enabled | Absolute volume sync |
| Browsing | Enabled | Folder navigation (AVRCP 1.6) |
| Cover Art | Enabled | Album art transfer (AVRCP 1.6) |

---

## 3. A2DP Codec Priority <a name="a2dp-codecs"></a>

### Supported Codecs (Priority Order)

The Y1's Android Bluetooth stack supports the following codecs, configured in priority order:

1. **SBC XQ** (~500 kbps) - Best quality, universal compatibility
2. **aptX HD** (~576 kbps) - Requires aptX HD headset
3. **LDAC** (~990 kbps) - Requires LDAC headset (Sony)
4. **aptX** (~352 kbps) - Requires aptX headset
5. **AAC** (~250 kbps) - Supported by most Apple headsets
6. **SBC** (~328 kbps) - Universal fallback

### Codec Selection

The codec used depends on what both the Y1 and the Bluetooth headset support. The stack negotiates the highest-priority mutually supported codec automatically.

### Checking Active Codec

```bash
adb shell dumpsys bluetooth_manager | grep -i codec
```

Example output:
```
  A2DP Codec: SBC_DUAL_CHANNEL
  Bitpool: 53
  Sample Rate: 48000
```

---

## 4. Bluetooth Stack Configuration <a name="bt-stack"></a>

### Configuration File

All Bluetooth tweaks write to `/data/misc/bluetooth/bt_stack.conf`. This file is read by the Android Bluetooth stack (`com.android.bluetooth`) on startup.

### SBC XQ Configuration Section

```
# SBC XQ Configuration
SbcPriority = SBC_DUAL_CHANNEL
SbcBitpool = 53
SbcMinBitpool = 19
SbcBlocks = 16
SbcSubbands = 8
SbcAllocMode = loudness
```

### AVRCP Configuration Section

```
# AVRCP Configuration
AvrcpEnableCoverArt = true
AvrcpEnableBrowsing = true
AvrcpVersion = 1.6

# A2DP Configuration
A2dpCodecPriority = sbc_xq,aptx_hd,ldac,aptx,aac,sbc
A2dpAbsoluteVolume = true
```

### System Properties

The scripts also set Android system properties via `setprop`:

| Property | Value | Purpose |
|----------|-------|---------|
| `persist.bluetooth.sbc_dual_channel` | 1 | Enable dual channel mode |
| `persist.bluetooth.sbc_max_bitpool` | 53 | Max bitpool value |
| `persist.bluetooth.avrcp.ct_support` | true | Enable AVRCP controller |
| `persist.bluetooth.a2dp.abs_volume_support` | true | Enable absolute volume |
| `persist.bluetooth.a2dp.codec_support_aptx` | true | Enable aptX support |

---

## 5. Verification <a name="verification"></a>

### Test SBC XQ Status

Run the verification test:

```bash
./tests/bluetooth/test_sbc_xq.sh
```

Expected output (PASS):
```
PASS: SBC XQ detected
  A2DP Codec: SBC_DUAL_CHANNEL
  Bitpool: 53
```

### Manual Verification Commands

```bash
# Check Bluetooth manager status
adb shell dumpsys bluetooth_manager | grep -i sbc

# Check active codec
adb shell dumpsys bluetooth_manager | grep -i codec

# Check AVRCP status
adb shell dumpsys bluetooth_manager | grep -i avrcp

# Check A2DP connection details
adb shell dumpsys bluetooth_manager | grep -i a2dp

# Check Bluetooth properties
adb shell getprop | grep bluetooth

# Check settings
adb shell settings get global bluetooth_a2dp_codec_priority
```

---

## 6. Troubleshooting <a name="troubleshooting"></a>

### SBC XQ Not Detected After Reboot

1. Verify the script ran as root:
   ```bash
   adb shell su -c "cat /data/misc/bluetooth/bt_stack.conf"
   ```

2. Check properties are set:
   ```bash
   adb shell getprop persist.bluetooth.sbc_dual_channel
   ```
   Should return `1`.

3. Re-run the enable script and reboot again.

### Bluetooth Headset Won't Connect

1. Check if the headset supports the configured codecs
2. Try disabling SBC XQ temporarily to test with standard SBC
3. Clear Bluetooth data: `adb shell pm clear com.android.bluetooth`

### Audio Stuttering or Dropouts

- SBC XQ at 500 kbps may exceed some headsets' bandwidth
- Try reducing bitpool: `setprop persist.bluetooth.sbc_max_bitpool 45`
- Ensure the headset is in close range (no interference)

### AVRCP Controls Not Working

1. Verify AVRCP is enabled:
   ```bash
   adb shell getprop persist.bluetooth.avrcp.ct_support
   ```

2. Check headset AVRCP version compatibility
3. Some headsets require re-pairing after AVRCP changes

### Reverting All Changes

To completely reset Bluetooth to factory defaults:

```bash
adb shell su -c "rm /data/misc/bluetooth/bt_stack.conf"
adb shell su -c "settings put global bluetooth_a2dp_codec_priority auto"
adb shell su -c "setprop persist.bluetooth.sbc_dual_channel 0"
adb shell su -c "setprop persist.bluetooth.sbc_hd_priority false"
adb shell su -c "pm clear com.android.bluetooth"
adb reboot
```

---

## References

- [SBC XQ Specification](https://habr.com/en/articles/456476/) - Detailed technical explanation
- [Android Bluetooth Stack](https://source.android.com/docs/core/connect/bluetooth) - Official Android docs
- [AVRCP 1.6 Specification](https://www.bluetooth.com/specifications/specs/?status=active&show_latest_version=0&search_avrcp=on) - Bluetooth SIG
- [A2DP Codec Comparison](https://www.soundguys.com/a2dp-codecs-what-you-need-to-know-28052/) - Codec quality comparison

---

*Last updated: 2026-06-12*
