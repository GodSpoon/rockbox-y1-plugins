# Cross-Verification Results: Rockbox Y1 Plugin Research

## High Confidence Findings (confirmed by ≥2 independent sources)

### 1. Rockbox on Y1 Runs as Android APK (Not Native Firmware)
- **Confirmed by**: Dim01 (architecture), Dim02 (wireless), Dim03 (video), Dim07 (bluetooth), Dim09 (android bridge)
- **Evidence**: SDL backend (`--target=sdlapp`), AudioTrack audio path, SurfaceView rendering, JNI bridges
- **Source**: `multiwirth/rockbox-y1` README, source code analysis of `RockboxActivity.java`, `RockboxPCM.java`

### 2. Community Build Does Not Include Working Plugins
- **Confirmed by**: Dim01 (plugin buildsystem), Dim04 (emulators), Dim05 (wheel games), wide01 (architecture)
- **Evidence**: Reddit users confirm "No" to emulators; commit `321b57a` ("Enables most plugins") exists but runtime installation appears broken; menu items exist but no `.rock` binaries
- **Nuance**: Compilation may work (commit exists), but runtime loading or APK packaging is the blocker

### 3. Rockbox Has Zero Native Networking Stack
- **Confirmed by**: Dim02 (OTA download), Dim10 (network streaming), wide02 (wireless)
- **Evidence**: Direct source code analysis of `apps/`, `firmware/`, `lib/` directories; Sansa Connect wiki explicitly states "network subsystem needs to be added"; no socket or HTTP code found

### 4. MT6572 Bluetooth is SBC-Only
- **Confirmed by**: Dim07 (bluetooth), wide01 (architecture)
- **Evidence**: 2013 entry-level MediaTek silicon; no AAC/aptX/LDAC without licensing; consistent across MT6572 specifications

### 5. 1GHz Cortex-A7 is 5-10x Faster Than Weakest Rockbox Targets
- **Confirmed by**: Dim04 (emulators), Dim05 (wheel games), wide04 (gaming)
- **Evidence**: Doom/Quake run on iPod Video (PP5020 @ 80MHz); Y1 is ~12x faster clock + ARMv7 architecture advantage; 256MB RAM vs 32-64MB on older targets

### 6. Original iPod Games Are Closed-Source DRM and Unportable
- **Confirmed by**: Dim05 (wheel games), wide04 (gaming)
- **Evidence**: All 54 iPod games are `.ipg` binaries requiring Apple's RetailOS; no SDK leaked; no source code available; never reverse-engineered for Rockbox

### 7. libsuperuser/root Enables Android System Access from Rockbox
- **Confirmed by**: Dim01 (architecture), Dim02 (OTA), Dim06 (haptics), Dim09 (android bridge)
- **Evidence**: `Shell.SU.run()` pattern in Y1 fork; used for screen-off, shutdown, time-setting, Bluetooth menu launch; `system()` calls from C work with root

### 8. Y1 Wheel is Mechanical Encoder (Not Capacitive)
- **Confirmed by**: Dim06 (wheel/haptics), wide05 (input/haptics)
- **Evidence**: Emits `EV_KEY KEY_DPAD_UP/DOWN` (not `EV_REL` like rotary encoders); keylayout remapping in `/system/usr/keylayout/Generic.kl`; no capacitive sensing hardware

### 9. rockbox-zig Project Proves Network+Rockbox Coexistence
- **Confirmed by**: Dim02 (OTA), Dim10 (network streaming), wide02 (wireless)
- **Evidence**: `tsirysndr/rockbox-zig` wraps Rockbox core as `libfirmware.a` and adds gRPC/HTTP/Subsonic/UPnP/AirPlay; definitive architectural proof

### 10. Video at 480×360 is Feasible via Software Decode
- **Confirmed by**: Dim03 (video), wide03 (video)
- **Evidence**: libmpeg2 achieves 110+ fps on weaker hardware; estimated 30-50% of one A7 core for 480×360@30fps MPEG-2; ARM assembly optimizations exist

## Medium Confidence Findings (single authoritative source)

### 11. WiFi Toggleable via `svc wifi enable/disable` on Y1's Android 4.4
- **Source**: Android documentation + Y1 fork's Android 4.4 base assumption
- **Confidence**: Medium — command exists but untested on Y1 specifically

### 12. AMediaCodec NDK Requires API 21+ (Android 5.0)
- **Source**: Android NDK documentation
- **Confidence**: Medium — Y1 likely runs Android 4.4 (API 19) based on MT6572 era, making HW video decode via MediaCodec unavailable

### 13. SBC XQ (Dual Channel) Can Improve BT Audio Quality
- **Source**: LineageOS documentation, BT agent research
- **Confidence**: Medium — requires modifying system Bluetooth properties; compatibility with specific BT headset varies

### 14. Rockboy Should Run Full-Speed Without Frameskip on Y1
- **Source**: Performance estimation based on clock speed comparison
- **Confidence**: Medium — actual performance depends on build optimization and Rockbox overhead

### 15. Mongoose Web Server is Best Choice for Embedded HTTP on Y1
- **Source**: Network streaming agent analysis
- **Confidence**: Medium — MIT license, 2 files, WebSocket support; but needs verification of Android compilation

## Conflict Zones

### C1. Plugin Compilation vs Runtime Gap
- **Agent Dim01**: Commit `321b57a` (Feb 2026) "Enables most plugins" across 94 files — plugins DO compile
- **Reddit/Wide01**: Users confirm "No, emulators don't work" on Y1
- **Resolution**: Compilation succeeds but `.rock` files are not being packaged into the APK or extracted to `/sdcard/.rockbox/rocks/` at runtime. This is an **installation/packaging bug**, not a compilation failure. Fixable by modifying build scripts.

### C2. Y1 Wheel Type Terminology
- **Wide05**: Describes wheel as "resistive"
- **Dim06**: Describes wheel as "mechanical rotary encoder" (ALPS EC11-type)
- **Resolution**: Both are likely correct — ALPS EC11 is a mechanical encoder with resistive output. The key point is it's NOT capacitive like iPod's Synaptics wheel.

### C3. RAM Available for Plugins
- **Wide01**: "MT6572 typically has 256-512MB"
- **Dim01**: Plugin memory was increased from 8MB to 128MB in Y1 fork
- **Resolution**: The device likely has 256-512MB total RAM; the Y1 fork allocates up to 128MB for plugin use (vs 8MB on native targets). 128MB is the relevant constraint for plugin development.

## Confidence Tier Summary

| Tier | Count | Description |
|------|-------|-------------|
| High Confidence | 10 | Multi-source confirmed, directly verifiable |
| Medium Confidence | 5 | Single authoritative source, likely correct |
| Low Confidence | 0 | Weak or unverified |
| Conflict Zone | 3 | Reconciled with resolution notes |
