# MPV Launcher Plugin for Rockbox Y1

Launches MPV Android via Android Intent for hardware-accelerated video playback.

## Prerequisites

1. Install **MPV Android** on your Y1 device:
   - Package name: `is.xyz.mpv`
   - Install via Google Play or sideload the APK

2. Place video files in `/sdcard/Movies/` (or browse from any directory).

## Build

From the Rockbox source tree:

```bash
cd vendor/rockbox-y1/apps/plugins
# Ensure mpv-launcher is listed in SOURCES
cd mpv-launcher
make
```

Or build all plugins at once:

```bash
cd vendor/rockbox-y1
make -j$(nproc) rocks
```

## Install

Push the compiled `.rock` file to the device:

```bash
adb push apps/plugins/mpv-launcher/mpv-launcher.rock /sdcard/.rockbox/rocks/
```

Or use the install script:

```bash
./scripts/install/install-plugins-adb.sh
```

## Usage

1. Open **Rockbox** on your Y1.
2. Navigate to **Plugins** menu.
3. Select **MPV Launcher**.
4. Browse and select a video file.
5. MPV Android will launch and play the selected video.

## Supported Formats

- MP4, MKV, AVI, WebM, MOV, FLV, WMV
- H.264, HEVC/H.265, VP8, VP9 hardware decode

## Notes

- The plugin returns to Rockbox after launching MPV (MPV runs as a separate Android activity).
- To return to Rockbox from MPV, use the Android back button.
- Resume position is not yet passed to MPV (planned enhancement).
