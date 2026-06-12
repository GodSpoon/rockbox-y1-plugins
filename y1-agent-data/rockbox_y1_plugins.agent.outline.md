# Awesome Rockbox Plugins for the Innioasis Y1: A Developer's Guide

## Executive Summary (~800 words)
### Key Findings
#### The Y1's Rockbox-as-Android architecture with root access is the most capable Rockbox target ever for plugin development, not a limitation
#### Fixing the plugin compilation/packaging pipeline is the highest-ROI first step — it unlocks 100+ existing plugins instantly
#### SBC XQ (Dual Channel) Bluetooth upgrade is a 1-day project that dramatically improves audio quality
#### The top 5 plugin opportunities by impact: InfoNES completion, OTA podcast client, hybrid video player, wheel-based games, haptic engine overhaul

## 1. Y1 Architecture & The Rockbox-as-Android Platform (~2500 words, 2 tables)
### 1.1 Hardware Overview
#### 1.1.1 MediaTek MT6572 SoC specifications: dual-core ARM Cortex-A7 @1.0GHz, Mali-400 MP GPU, 256-512MB RAM
#### 1.1.2 Y1 hardware inventory: 480×360 IPS screen, mechanical scroll wheel (ALPS EC11-type encoder), haptic vibration motor, FM radio, Bluetooth, WiFi hardware (disabled in ROM)
### 1.2 How Rockbox Runs on Y1
#### 1.2.1 Rockbox as an Android APK: SDL backend, AudioTrack audio path, SurfaceView framebuffer rendering — not native firmware
#### 1.2.2 Root access via libsuperuser: `Shell.SU.run()` enables system-level commands from Rockbox C code
#### 1.2.3 Audio path deep dive: Rockbox native → JNI `nativeWrite()` → Android AudioTrack → AudioFlinger → HAL → ALSA → MT6572 codec
#### 1.2.4 Display pipeline: Native framebuffer → ByteBuffer → Android Bitmap (RGB_565) → SurfaceView.Canvas
### 1.3 What This Architecture Means for Plugins
#### 1.3.1 Access to Android's full hardware abstraction layer: WiFi, BT, GPS, vibration, camera (in theory) from Rockbox plugins
#### 1.3.2 The "root + Android" superpower: no other Rockbox target can shell out to a full Linux kernel or launch external apps
#### 1.3.3 Limitations: no direct hardware register access, JNI bridging overhead, Android lifecycle management

## 2. Plugin Build System — The Critical First Step (~2000 words, 1 table, code examples)
### 2.1 Current State: Plugins Compile But Don't Run
#### 2.1.1 Commit 321b57a ("Enables most plugins", Feb 2026) modified 94 files to activate plugin compilation — build succeeds
#### 2.1.2 The runtime gap: `.rock` binaries are not packaged into APK or extracted to `/sdcard/.rockbox/rocks/` on first run
#### 2.1.3 Community confirmation: Reddit users report "No, emulators don't work" despite compilation efforts
### 2.2 How Rockbox Plugins Work
#### 2.2.1 Plugin architecture: `.rock` ELF binaries using `PLUGIN_MAGIC` (0x526F634B) and API version 284
#### 2.2.2 The `rb->` pointer: `struct plugin_api` with ~300 functions providing LCD, audio, file I/O, input access
#### 2.2.3 Plugin loading on Android: `visibility("default")` symbol export vs `.header` sections on native targets
#### 2.2.4 Memory allocation: plugin RAM increased from 8MB to 128MB in Y1 fork
### 2.3 Fixing the Plugin Pipeline
#### 2.3.1 Build system files to modify: `apps/plugins/SOURCES`, `apps/plugins/SUBDIRS`, `apps/plugins/CATEGORIES`
#### 2.3.2 APK packaging fix: ensure `.rock` files are included in APK assets and extracted on first run
#### 2.3.3 Testing approach: Rockbox UI simulator for rapid iteration, on-device testing via ADB
#### 2.3.4 Adding a new plugin: create C file, add to SOURCES, implement `plugin_main()`, build, test

## 3. OTA Song Downloads & Podcast Client (~2500 words, 1 architecture diagram, code sketches)
### 3.1 The Networking Challenge
#### 3.1.1 Rockbox has zero native networking: no TCP/IP stack, no HTTP client, confirmed by source analysis of `apps/`, `firmware/`, `lib/`
#### 3.1.2 The Android workaround: full Linux kernel with WiFi drivers sits underneath — accessible via `system()` calls with root
#### 3.1.3 WiFi enablement: `svc wifi enable/disable` via root shell; current ROMs have WiFi disabled but hardware capable
### 3.2 OTA Download Plugin Architecture
#### 3.2.1 Hybrid C/root-shell architecture: libcurl (static-linked) for HTTP + `system("su -c 'svc wifi enable'")` for WiFi control
#### 3.2.2 RSS podcast parsing: lightweight custom parser for `<enclosure>` tags (~100 lines of C)
#### 3.2.3 File download with resume: libcurl `CURLOPT_RESUME_FROM` + `CURLOPT_XFERINFOFUNCTION` for progress
#### 3.2.4 Settings persistence: Rockbox `configfile.h` library saves subscriptions to `/.rockbox/rocks/podcast.cfg`
### 3.3 Implementation Roadmap
#### 3.3.1 Phase 1: WiFi toggle shell command + direct HTTP download from URL input (~1 week)
#### 3.3.2 Phase 2: RSS subscription manager + automatic episode fetching (~1 week)
#### 3.3.3 Phase 3: Jamendo/Archive.org integration for free music discovery (~1 week)
#### 3.3.4 Phase 4: HTTPS/TLS support via mbedTLS (~1 week)

## 4. Video Playback Enhancement (~2000 words, 1 table, ffmpeg commands)
### 4.1 Rockbox MPEGPlayer Capabilities
#### 4.1.1 libmpeg2-based playback: MPEG-1/MPEG-2 video + MP2/MP3 audio in .mpg containers, ARM assembly optimized
#### 4.1.2 Software decode performance at 480×360: estimated 30-50% of one Cortex-A7 core for 30fps MPEG-2
#### 4.1.3 Optimal encoding settings: `ffmpeg -vcodec mpeg2video -s 480x360 -b:v 1500k -acodec libmp3lame -b:a 192k`
### 4.2 The Hybrid Video Architecture
#### 4.2.1 MPEGPlayer for native .mpg files: efficient, integrated, no context switching
#### 4.2.2 JNI intent launcher for everything else: ~300 lines of C to launch MPV Android for H.264/HEVC/MKV
#### 4.2.3 MPV Android integration: `ACTION_VIEW` intent with `file://` URI, supports hw decode, subtitles, resume position
#### 4.2.4 Why not port FFmpeg: months of work vs instant format support via external player
### 4.3 Enhancing MPEGPlayer
#### 4.3.1 Subtitle support: SRT parser (~200 lines C) + on-screen rendering via `lcd_putsxy()`
#### 4.3.2 Resume/bookmark: custom sidecar file storing playback position in audio samples
#### 4.3.3 File browser integration: `viewers.config` mapping for .mpg/.mpeg/.mpv files

## 5. Gaming: Emulators & Original Games (~3500 words, 2 tables, game concepts)
### 5.1 Existing Rockbox Emulators
#### 5.1.1 Rockboy (GB/GBC): Gnuboy-based, 50 save states, 17 color palettes, should run full-speed on Y1
#### 5.1.2 ZXBox (ZX Spectrum): Spectemu-based, 48K emulation, 256×192 resolution scales to 480×360 at 1.875x
#### 5.1.3 Pacbox (Pac-Man): PIE-based arcade emulator, limited to specific ROM sets
#### 5.1.4 SDL ports: Doom, Quake, Duke Nukem 3D, Wolfenstein 3D — all via Franklin Wei's SDL 1.2.15 port
### 5.2 The InfoNES Opportunity: Completing the NES Emulator
#### 5.2.1 Current state: Rockbox port started by Nathaniel (pcwizzy37) — core runs but missing Y1 keymap, scaling, save states, build integration
#### 5.2.2 Upstream InfoNES capabilities: 150+ mappers (MMC1-5), full 6502+PPU+pAPU emulation, 700+ compatible games
#### 5.2.3 Implementation plan: add Y1 keymap (wheel as D-pad), implement 256×240→480×360 scaling, add save state serialization, integrate build system
#### 5.2.4 Performance projection: 1GHz A7 is ~500x faster than NES 1.79MHz 6502 — full speed guaranteed, no frameskip needed
### 5.3 Wheel-Based Original Games
#### 5.3.1 Why iPod games can't be ported: all 54 titles are closed-source DRM .ipg binaries requiring Apple's RetailOS
#### 5.3.2 Vortex Revival: circular Breakout clone using wheel rotation for paddle position — 2-3 week project
#### 5.3.3 Music Quiz: random track from database, guess artist/title — leverages Rockbox's tag database API
#### 5.3.4 Wheel Racer: top-down racing game with wheel steering — Pole Position-style, ~2 week project
#### 5.3.5 Snake Wheel: classic Snake controlled by wheel direction — 3-5 day project
#### 5.3.6 Beat-matching rhythm game: tap center on beat, wheel to select lane — uses PCM audio analysis

## 6. Click Wheel & Haptic Enhancement (~2500 words, code examples, parameter tables)
### 6.1 Understanding the Y1 Wheel
#### 6.1.1 Hardware: ALPS EC11-type mechanical encoder, ~18-20 detents per rotation, NOT capacitive like iPod
#### 6.1.2 Input chain: encoder → GPIO → Linux input → EventHub → InputReader → SDL → Rockbox `button_queue`
#### 6.1.3 Latency breakdown: ~35-100ms end-to-end, tunable at multiple points
### 6.2 Software Tuning for Better Feel
#### 6.2.1 Rockbox acceleration parameters: `WHEEL_SENSITIVITY` (default 4), `WHEEL_FAST_OFF_TIMEOUT` (250ms), EMA filter coefficient (15/16)
#### 6.2.2 Proposed tuning: reduce `WHEEL_SENSITIVITY` to 2-3, increase EMA alpha to 7/8 for faster response, shorten timeouts
#### 6.2.3 Inertial scrolling implementation: velocity tracking with 95% decay per tick, threshold gating for momentum
#### 6.2.4 Per-context acceleration: different curves for menu navigation (linear) vs playback (exponential)
### 6.3 Haptic Feedback Overhaul
#### 6.3.1 Current state: binary on/off vibration via Android `Vibrator` JNI bridge, limited to scroll ticks
#### 6.3.2 Context-aware haptics: `EFFECT_TICK` for scroll, `EFFECT_CLICK` for selection, `EFFECT_HEAVY_CLICK` for errors/bounds
#### 6.3.3 Beat-synchronized vibration: FFT→RMS→onset detection → vibrate on beat, ~20-50ms latency compensation
#### 6.3.4 Shared haptic utility API: `rb->haptic_tick(HAPTIC_SCROLL)` callable from any plugin

## 7. Bluetooth Integration (~2000 words, 1 table)
### 7.1 Current Bluetooth State on Y1
#### 7.1.1 Audio path: Rockbox PCM → AudioTrack → Android BT stack → SBC codec → headphones
#### 7.1.2 MT6572 limitation: SBC-only, no AAC/aptX/LDAC — hardware constraint of 2013 entry-level silicon
#### 7.1.3 AVRCP gap: no headset play/pause/skip support — Rockbox doesn't register as Android MediaSession
### 7.2 SBC XQ: The One-Day Audio Quality Upgrade
#### 7.2.1 SBC Dual Channel mode: achieves ~500kbps equivalent quality, comparable to aptX HD
#### 7.2.2 Implementation: modify system Bluetooth properties with root, requires compatible headphones
#### 7.2.3 Verification: `adb shell dumpsys bluetooth_manager` to confirm active codec and bitpool values
### 7.3 AVRCP MediaSession Integration
#### 7.3.1 Java MediaSession creation: register MediaButtonReceiver, bridge callbacks to native Rockbox via JNI
#### 7.3.2 BT connection status UI: poll Android BT state, show connection icon and device name in Rockbox status bar
#### 7.3.3 Graceful disconnect handling: audio focus change callbacks to pause/resume playback

## 8. UI/Theme Enhancement (~2000 words, WPS code examples)
### 8.1 Rockbox Theme System
#### 8.1.1 WPS/SBS/FMS file structure: plain text with `%` tags, viewports (`%V`), conditionals (`%?xx<|>`)
#### 8.1.2 360p advantage: 480×360 = 2.25x pixels vs 320×240 — native themes are dramatically sharper
#### 8.1.3 Custom fonts: `convttf` tool converts TTF to Rockbox `.fnt` — Cantarell/Inter recommended for modern look
### 8.2 PictureFlow & CoverFlow
#### 8.2.1 Rockpod fork enhancement: 7 visible slides, theme-aware colors, parallel projection, 500ms crossfades
#### 8.2.2 Adapting to Y1: promote to top-level menu, optimize for 480×360, add dynamic color from album art
#### 8.2.3 Album art integration: `%Cl` tag for cover display, conditional theming based on dominant colors
### 8.3 Spectrum Analyzer & Visualizations
#### 8.3.1 rockbox-fft plugin: real-time FFT on audio output for spectrum bars
#### 8.3.2 Full framebuffer access: Doom/Quake prove any visualization is possible via direct `lcd_bitmap()` calls
#### 8.3.3 Visual equalizer display: 10-band parametric EQ curve rendered over playback screen

## 9. Android App Bridge & System Integration (~2000 words, intent code examples)
### 9.1 External App Launcher
#### 9.1.1 How it works: `ExternalAppsManager.java` uses `PackageManager.getLaunchIntentForPackage()` to start any APK
#### 9.1.2 JNI pattern from C: `AttachCurrentThread` → `FindClass` → `CallVoidMethod(startActivity)` → `DetachCurrentThread`
#### 9.1.3 Best D-pad navigable apps: AnExplorer (file manager), Termux (terminal), X-Plore
### 9.2 Termux Integration
#### 9.2.1 RUN_COMMAND intent: official API with 8+ extras, requires `allow-external-apps=true`
#### 9.2.2 SSH server: `sshd` on port 8022 for remote management, key auth via `~/.ssh/authorized_keys`
#### 9.2.3 On-device compilation: `pkg install clang make cmake git` — full C toolchain for compiling Rockbox plugins natively
### 9.3 System Integration Opportunities
#### 9.3.1 Web server for management: Mongoose (2 files, MIT license) for browser-based file upload/playlist editing
#### 9.3.2 Samba file sharing: Termux `pkg install samba` for network file access without USB cable
#### 9.3.3 Wireless development workflow: ADB over WiFi + Termux SSH + on-device build = PC-optional development

## 10. Implementation Roadmap & Getting Started (~1500 words, 1 priority table)
### 10.1 Quick Wins (This Week)
#### 10.1.1 Enable SBC XQ Bluetooth: modify system props, instant audio quality improvement (~1 day)
#### 10.1.2 Fix plugin packaging: find why `.rock` files aren't installed, enable all existing plugins (~2-3 days)
#### 10.1.3 Tune wheel sensitivity: adjust `WHEEL_SENSITIVITY`, `WHEEL_FAST_OFF_TIMEOUT`, test feel (~1 day)
### 10.2 Short-Term Projects (This Month)
#### 10.2.1 Complete InfoNES port: Y1 keymap, screen scaling, save states — unlock 700 NES games (~2-3 weeks)
#### 10.2.2 Hybrid video player: JNI intent launcher for MPV + MPEGPlayer enhancements (~1-2 weeks)
#### 10.2.3 Haptic engine overhaul: context-aware vibration patterns, beat sync (~1-2 weeks)
### 10.3 Medium-Term Projects (Next 2-3 Months)
#### 10.3.1 OTA podcast client: RSS parsing, subscription management, automatic downloads (~3-4 weeks)
#### 10.3.2 Wheel-based original games: Vortex Revival, Music Quiz, Snake Wheel (~3-4 weeks total)
#### 10.3.3 UI theme overhaul: port AdwaitaPod to 360p, enhanced PictureFlow, custom WPS (~2-3 weeks)
### 10.4 Ambitious Projects (Longer Term)
#### 10.4.1 Network streaming: internet radio with ICY metadata, UPnP/DLNA client (~4-6 weeks)
#### 10.4.2 Web management server: browser-based file upload, playlist editing, settings (~3-4 weeks)
#### 10.4.3 Bluetooth AVRCP full integration: MediaSession, headset controls, battery display (~2-3 weeks)

# References
## rockbox_y1_plugins.agent.outline.md
- **Type**: Report outline
- **Description**: This outline file
- **Path**: /mnt/agents/output/rockbox_y1_plugins.agent.outline.md

## Research Dimension Files
- **Type**: Deep research artifacts (16 files)
- **Description**: 6 wide-exploration + 10 deep-dive dimension research files
- **Path**: /mnt/agents/output/research/rockbox_y1_wide*.md, /mnt/agents/output/research/rockbox_y1_dim*.md

## Cross-Verification & Insights
- **Type**: Synthesis files
- **Description**: Confidence-tier classification and cross-dimension insights
- **Path**: /mnt/agents/output/research/rockbox_y1_cross_verification.md, /mnt/agents/output/research/rockbox_y1_insight.md
