## 10. Implementation Roadmap & Getting Started

The preceding nine chapters have established the technical foundation for every project area: the Y1's unique Android-hosted architecture, the plugin packaging bug blocking all `.rock` binaries, the hybrid video architecture, the incomplete InfoNES port, wheel tuning parameters, haptic JNI bridges, SBC XQ Bluetooth tuning, 360p theme capabilities, and the Termux-powered wireless development workflow. What remains is a concrete action plan that tells you what to do first, what delivers the most impact for the least effort, and how the projects depend on each other. This chapter is your personal execution schedule.

### 10.1 Quick Wins (This Week)

These three tasks require no new code and deliver immediate perceptible improvements. Complete all three before touching a single line of C.

**Enable SBC XQ Bluetooth.** Connect via ADB, set the persistent property, reboot, and verify. The MT6572's Bluetooth silicon is locked to SBC — no firmware hack can add AAC or aptX — but SBC Dual Channel mode achieves ~500 kbps equivalent quality, perceptually comparable to aptX HD, using only the mandatory codec every headphone must support [^7^][^8^][^9^]. The procedure from Section 7.2.2: `adb shell`, `su`, `setprop persist.bluetooth.sbc_hd_higher_bitrate 1`, optionally add `persist.bluetooth.sbc_hd_priority 1`, modify `/system/etc/bluetooth/bt_stack.conf` to set `SbcMaxBitpool=53`, reboot, then confirm with `dumpsys bluetooth_manager | grep -i 'Current Codec'` [^5^][^6^]. If you experience dropouts, reduce the bitpool incrementally to 47, then 43 [^10^]. This is a single evening's work with the biggest audio-quality payoff on the platform.

**Fix plugin packaging.** The Y1 fork's commit `321b57a` already compiles Doom, Rockboy, ZXBox, MPEGPlayer, and 50+ single-file plugins [^1^], but the `.rock` files never reach `/sdcard/.rockbox/rocks/` because `android/buildapk.sh` omits them from the APK asset copy. Diagnose in thirty seconds: `unzip -l rockbox.apk | grep -E '\.rock$|rocks/'`. If nothing appears, add an explicit `rsync` step to `buildapk.sh` that copies `${BUILDDIR}/apps/plugins/*.rock` into `${ASSETDIR}/.rockbox/rocks/` under the correct category subdirectories, then rebuild with `make zip && make apk` [^3^]. As an immediate workaround, push binaries directly via ADB: `adb push build/apps/plugins/*.rock /sdcard/.rockbox/rocks/games/` [^2^]. Fixing this unlocks the entire existing plugin catalog — games, emulators, video playback, utilities — instantly.

**Tune wheel sensitivity.** The stock acceleration parameters are tuned for capacitive iPod wheels, not the Y1's ALPS EC11 mechanical encoder with its ~18–20 discrete detents per rotation [^17^][^25^]. Edit `firmware/target/arm/ipod/button-clickwheel.c` and apply the conservative profile: `WHEEL_SENSITIVITY = 2`, `WHEEL_FAST_OFF_TIMEOUT = 150000`, `WHEEL_REPEAT_TIMEOUT = 150000`, `WHEEL_UNTOUCH_TIMEOUT = 100000`, and EMA alpha = 7/8 [^25^]. If the wheel still feels sluggish, move to the aggressive profile with `WHEEL_SENSITIVITY = 1` and alpha = 3/4. Test by navigating long playlists — you should feel the acceleration kick in after three to four fast detents and reset promptly when you stop turning. This is one day's work that transforms the device from "frustrating" to "fluid."

### 10.2 Short-Term Projects (This Month)

With quick wins delivered, tackle these three projects in parallel where possible. Each delivers a major new capability.

**Complete the InfoNES port.** This is the single highest-impact gaming project. Nathaniel's abandoned port gives us a working `InfoNES_System_Rockbox.c` with 150+ mappers, LCD rendering, and basic audio; what remains is Y1 keymap (8-sector wheel mapping adapted from Rockboy's iPod scheme [^78^]), nearest-neighbor scaling from 256×240 to 480×360 via precomputed lookup tables, true save-state serialization following Rockboy's `.rbs` convention, and a `infones.make` build file [^21^][^71^]. The Y1's 1 GHz Cortex-A7 is roughly 500× faster than the emulated 1.79 MHz MOS 6502 — full speed with no frameskip is guaranteed [^71^]. Budget two to three weeks. The deliverable makes the Y1 one of the most capable pocket retro-gaming devices under $50.

**Build the hybrid video player.** For native `.mpg` files, MPEGPlayer with libmpeg2 already works — encode with `ffmpeg -c:v mpeg2video -b:v 2000k -pix_fmt yuv420p` at 480×360 [^1^][^3^]. For everything else (H.264, HEVC, MKV, MP4), implement the JNI intent launcher from Section 4.2.2 — roughly 300 lines of C using `SDL_android.c` helpers to construct an `ACTION_VIEW` Intent targeting MPV Android (`is.xyz.mpv`), with extras for resume position and title [^10^][^19^]. MPV returns position data via `onActivityResult`, enabling unified resume across both playback paths. Add SRT subtitle parsing to MPEGPlayer (200-line C parser, binary search by PTS) and a sidecar-based resume store. Total effort: one to two weeks.

**Overhaul the haptic engine.** Replace the binary on/off vibration with a context-aware vocabulary: 12–15 ms tick per scroll detent, 25 ms click on selection, double-pulse error buzz, and 50 ms boundary thud [^223^][^224^]. Create `RockboxHaptics.java` with `VibrationEffect.createPredefined()` calls gated by a 35 ms `MIN_INTERVAL_MS` guard to respect the ERM motor's rise-time floor [^114^][^122^]. Expose the system through a shared C API in `struct plugin_api`: `rb->haptic_tick(HAPTIC_SCROLL)`, `rb->haptic_select()`, `rb->haptic_error()`, `rb->haptic_bounds()`. Every plugin — from the file browser to games — calls these for physically satisfying feedback that elevates the device above its price class. Budget one to two weeks, ideally done in parallel with InfoNES (add haptic feedback to the emulator's button presses as a test case).

### 10.3 Medium-Term Projects (Next 2–3 Months)

These projects require the prerequisites above to be functional and each delivers a transformative capability.

**OTA podcast client.** With libcurl statically linked (~200 KB) and WiFi toggled via `svc wifi enable/disable` [^6^][^7^], build a four-phase plugin: direct HTTP download (week 1), RSS subscription manager with the streaming parser from Section 3.2.2 and `configfile.h` persistence (week 2), Jamendo/Archive.org free music search (week 3), and HTTPS via mbedTLS (week 4) [^10^][^14^][^15^]. The RSS parser extracts `<enclosure url="...">` from `<item>` blocks using `strstr()` — no XML library needed. Downloads resume via `CURLOPT_RESUME_FROM` with 206 Partial Content support [^11^]. The result: a self-contained podcast client that downloads episodes automatically, no PC required.

**Wheel-based original games.** Design for the mechanical detents rather than against them. Vortex Revival (circular Breakout) uses fixed-point Q8.8 math, polar-coordinate collision, and wheel-delta accumulation for 360-degree paddle control — the detents provide natural "snap" positions that the original iPod's capacitive wheel lacked [^72^][^95^]. Music Quiz leverages `tagcache_search()` and `audio_play()` for a database-driven trivia game using the user's actual library [^105^]. Snake Wheel adapts the existing `snake.c` with relative turning (clockwise = right, counterclockwise = left) in three to five days. Budget three to four weeks total for all three.

**UI theme overhaul.** Port AdwaitaPod (the most sophisticated Rockbox theme, with custom quick settings and 43-language support [^25^]) to 480×360 native resolution. Promote PictureFlow from *Plugins > Demos* to a top-level menu item via one `MENUITEM_FUNCTION` addition in `apps/menus.c` [^1^][^3^]. Import the rockpod fork's seven-slide CoverFlow renderer with parallel projection, theme-aware fade colors, and 500 ms text crossfade [^4^]. This work runs in parallel with coding projects — theme files are plain text interpreted at runtime, so iteration is fast [^5^].

### 10.4 Ambitious Projects (Longer Term)

These are the projects that transform the Y1 from a music player into a connected self-managing device. Attempt them only after the medium-term stack is complete.

**Network streaming: internet radio.** HTTP stream ingestion with ICY metadata parsing, integrated into Rockbox's existing audio pipeline via `pcm_play_data()`. The `rockbox-zig` project proves that Rockbox's audio engine can coexist with network protocol stacks without compromising playback [^2^]. UPnP/DLNA client for browsing and playing from local media servers. Budget four to six weeks.

**Web management server.** Embed NanoHTTPD (single Java file, MIT license [^307^]) or Mongoose (two C files, WebSocket support) into the Rockbox APK. Expose endpoints for file upload, playlist editing, playback control, and subscription management. Access the Y1 from any browser on the LAN without installing software. Budget three to four weeks.

**Bluetooth AVRCP full integration.** Complete the MediaSession bridge from Section 7.3: Java `MediaSessionCompat` creation with `MediaButtonReceiver` in `AndroidManifest.xml` [^15^], native callback implementations mapping to `playback_play()`, `playback_pause()`, and `playlist_next()` [^16^], `BluetoothStatus` polling for connection icon and device name in the status bar [^18^], and `BtDisconnectReceiver` for graceful pause-on-disconnect [^23^][^24^]. Budget two to three weeks.

### 10.5 Priority Summary

The following table ranks every project by impact, effort, execution order, and what must be in place before starting.

| Project | Effort | Impact | Order | Prerequisites |
|---------|--------|--------|-------|--------------|
| Fix plugin packaging | 2–3 days | Critical — unlocks all existing plugins | **1st** | ADB access, build environment [^1^][^3^] |
| SBC XQ Bluetooth upgrade | 1 day | High — instant audio quality gain | **2nd** (parallel with 1st) | Root access, ADB, BT headphones [^7^][^8^] |
| Wheel sensitivity tune | 1 day | High — transforms daily navigation | **3rd** | Source edit access, rebuild capability [^25^] |
| Haptic engine overhaul | 1–2 weeks | High — improves every plugin | **4th** | Java JNI knowledge, `Vibrator` API [^223^][^224^] |
| InfoNES completion | 2–3 weeks | Very High — 700+ NES games | **5th** | Plugin packaging fixed, emulator build knowledge [^21^][^71^] |
| Hybrid video player | 1–2 weeks | High — any format playback | **6th** | JNI intent pattern, MPV installed [^10^][^19^] |
| OTA podcast client | 3–4 weeks | Very High — self-contained downloads | **7th** | libcurl cross-compiled, WiFi enabled, RSS parser [^10^][^11^] |
| Wheel-based original games | 3–4 weeks total | Medium — unique wheel experiences | **8th** | Haptics API, `tagcache` knowledge [^72^][^95^] |
| UI theme overhaul | 2–3 weeks | Medium — sharper, modern look | **Parallel** | Theme file editing, AdwaitaPod assets [^25^] |
| Internet radio + UPnP | 4–6 weeks | High — always-on streaming | **9th** | Podcast client done, HTTP streaming proven [^2^] |
| Web management server | 3–4 weeks | High — browser-based control | **10th** | Java HTTP server, APK rebuild [^307^] |
| BT AVRCP full integration | 2–3 weeks | Medium — headset controls | **11th** | MediaSession API, JNI callback bridge [^16^] |

The dependency chain is deliberate: fixing plugin packaging unlocks the existing catalog, which gives you a testbed for everything that follows. SBC XQ and wheel tuning require no coding — do them this weekend while setting up the build environment. The haptic overhaul produces a shared API that InfoNES, original games, and the file browser all consume. The podcast client builds on libcurl and WiFi patterns that the streaming projects reuse. Each completed project makes the next one easier.

The total commitment to reach a "transformed device" — one with 700+ NES games, any-format video, OTA podcast downloads, tuned wheel response, rich haptics, and a modern theme — is approximately three months of focused evening and weekend work. The quick wins alone, delivered in the first week, justify the entire effort: instant Bluetooth audio improvement, working emulators, and a wheel that finally feels right. Start with the table's first row today.
