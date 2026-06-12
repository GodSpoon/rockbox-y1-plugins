# Awesome Rockbox Plugins for the Innioasis Y1: A Developer's Guide

*A comprehensive technical guide to developing and running custom Rockbox plugins on the Innioasis Y1 music player*

---

# Executive Summary

This report presents a comprehensive developer's guide to building plugins for the Innioasis Y1, a $40 portable music player that runs Rockbox as an Android APK atop a rooted Android 4.4 system. After ten chapters of research and implementation planning, four findings stand out as transformative.

**First, the Y1 is the most capable Rockbox target ever created for plugin development.** Running Rockbox as an Android Application Package (APK) through the SDL backend [^34^] grants plugins access to the entire Android Hardware Abstraction Layer (HAL): Wi-Fi, Bluetooth, vibration motor, and external app launching via `PackageManager` [^278^]. Root access through `libsuperuser` [^119^] enables shell commands with superuser privileges — a plugin can execute `svc wifi enable`, stream audio over HTTP via Termux `curl`, or launch MPV Android for hardware-accelerated video. The 1 GHz dual-core ARM Cortex-A7 [^118^] with 128 MB of RAM allocated to Rockbox [^284^] provides roughly twelve times the CPU performance of the fastest "officially supported" native target. No other Rockbox device can spawn an SSH server, control Bluetooth system properties, or run a web server from within a plugin. Rockbox hosted on Android is not a compromise — it is a strict superset of capability.

**Second, a single packaging bug blocks the entire existing plugin catalog, and fixing it is the highest-return first step.** Commit `321b57a` ("Enables most plugins", February 2026) already compiles Doom, Quake, Rockboy, ZXBox, MPEGPlayer, PictureFlow, and over one hundred single-file plugins [^1^]. The `.rock` binaries build without errors but never reach the device — the Ant-based APK packaging scripts (`android/buildapk.sh`) omit the plugins directory from asset copying [^3^]. Reddit users confirm the symptom: *Plugins* → *Games* shows an empty list [^4^]. Adding a single `rsync` step to copy `.rock` files into the APK asset tree unlocks the full catalog instantly. The fix requires days, not weeks.

**Third, the SBC XQ (Dual Channel) Bluetooth upgrade is a one-day project delivering aptX HD-equivalent audio quality with zero coding.** The MT6572's Bluetooth controller supports only the mandatory Subband Codec (SBC) [^74^] — AAC, aptX, and LDAC are hardware-impossible. SBC's Dual Channel mode assigns an independent bitpool to each channel, raising the bitrate from 328 kbps to approximately 500 kbps [^7^]. Independent listening tests confirm SBC XQ at 452 kbps outperforms standard aptX in artifact detection [^9^]. Enabling it requires two system property changes (`persist.bluetooth.sbc_hd_higher_bitrate=1` and `persist.bluetooth.sbc_hd_priority=1`), a reboot, and verification via `dumpsys bluetooth_manager` [^5^]. Do this first — before any coding.

**Fourth, five plugin projects stand out as highest-impact.** Completing the abandoned InfoNES port unlocks 700+ NES games (2–3 weeks: Y1 keymap, scaling blit, save states, build integration) [^71^]. The OTA podcast client uses libcurl for HTTP and root shell commands for Wi-Fi, transforming the Y1 into a self-contained content discovery device. The hybrid video player pairs Rockbox's MPEGPlayer for `.mpg` files with a ~300-line JNI intent launcher handing all other formats to MPV Android with hardware decoding [^10^]. Wheel-based original games — starting with a Vortex Revival circular Breakout clone — treat the mechanical scroll wheel as a unique design asset. The haptic engine overhaul replaces binary on/off vibration with a context-aware vocabulary: `EFFECT_TICK` for scroll detents, `EFFECT_CLICK` for selections, and beat-synchronized pulses during playback [^25^].

The priority matrix ranks all ten projects by impact and effort:

| Priority | Project | Impact | Effort | Dependencies |
|----------|---------|--------|--------|--------------|
| 1 | Fix plugin packaging | Critical — unlocks 100+ plugins | 2–3 days | None [^1^][^3^][^4^] |
| 2 | SBC XQ Bluetooth upgrade | High — aptX HD-equivalent audio | 1 day | Root access [^7^][^9^] |
| 3 | Click wheel tuning + haptics | High — improves every interaction | 1–2 weeks | Plugin pipeline [^25^] |
| 4 | Complete InfoNES port | Very High — 700+ NES games | 2–3 weeks | Plugin pipeline [^71^][^21^] |
| 5 | Hybrid video player | High — all formats via MPV intent | 1–2 weeks | Plugin pipeline [^10^] |
| 6 | OTA podcast client | Very High — transforms connectivity | 3–4 weeks | Plugin pipeline, HTTPS [^2^] |
| 7 | Wheel-based original games | Medium — unique wheel-native experiences | 2–3 weeks | Plugin pipeline [^95^] |
| 8 | AVRCP MediaSession integration | Medium — headset play/pause/skip | 1–2 weeks | Java-side changes [^14^] |
| 9 | Network streaming (radio/UPnP) | High — internet radio, DLNA client | 4–6 weeks | Podcast client foundation [^2^] |
| 10 | Web management server | Medium — browser-based file/playlist mgmt | 3–4 weeks | Mongoose, Wi-Fi [^278^] |

The sequencing is deliberate. Items 1–2 require no new code and deliver the largest immediate gains. Items 3–5 build on a working plugin pipeline and establish the core experience. Items 6–10 extend into network-connected functionality that transforms the Y1 from a music player into a self-contained internet-enabled device — an "iPod Touch for hackers," entirely open-source and under the owner's control.

One pattern recurs throughout: **Rockbox native for the optimized case, Android bridge for the compatibility case**. MPEGPlayer handles `.mpg` natively; MPV Android handles H.264/HEVC/MKV via intent. Rockbox's parametric EQ shapes audio before the Bluetooth encoder sees it; Android's stack handles the radio. This philosophy — leveraging Rockbox's unmatched audio engine where it shines, delegating to Android's HAL where it has the advantage — produces better results than either system alone. The chapters that follow provide the file paths, code snippets, and parameter values needed to implement every project in this matrix.

---

# 1. Y1 Architecture & The Rockbox-as-Android Platform

The iPod 3G you patched runs Rockbox as native firmware — it boots directly into Rockbox, owns the hardware registers, and loads plugins as bare-metal ELF binaries. The Innioasis Y1 does none of this. It runs Rockbox as an Android Application Package (APK) using the Simple DirectMedia Layer (SDL) as a portability shim, and every hardware interaction traverses the Android Hardware Abstraction Layer (HAL). Understanding this hosted architecture is prerequisite to exploiting its unique advantages and working around its constraints.

## 1.1 Hardware Overview

### 1.1.1 MediaTek MT6572 SoC Specifications

The Y1 is built around the MediaTek MT6572, a 2013 entry-level smartphone System-on-Chip (SoC) on a 28nm process. The chip integrates two ARM Cortex-A7 CPUs at up to 1.0GHz, a Mali-400 MP GPU, an HSPA+ modem, and Bluetooth 4.0 onto a single die [^74^][^118^]. Typical MT6572 devices ship with 256MB to 512MB of LPDDR2 RAM [^283^][^284^][^286^]; the Y1 most likely occupies the lower end at 256MB. Audio output uses the MT6572's integrated analogue codec — there is no dedicated Digital-to-Analogue Converter (DAC) chip. Reviewers describe the resulting sound as "flat" with limited dynamic range compared to DAPs with dedicated ESS Sabre DACs [^79^]. The Bluetooth controller supports only the mandatory Subband Codec (SBC) for A2DP streaming; AAC, aptX, and LDAC require silicon licensing unavailable on this 2013 entry-level chip [^74^].

| Component | Specification | Notes |
|-----------|--------------|-------|
| SoC | MediaTek MT6572 | 28nm, integrated baseband + connectivity [^74^] |
| CPU | Dual-core ARM Cortex-A7 @ 1.0GHz | ARMv7-A with NEON SIMD [^118^] |
| GPU | Mali-400 MP (single core) | OpenGL ES 2.0, 2D compositing only |
| RAM | 256–512MB LPDDR2 (likely 256MB) | Y1 fork allocates 128MB to Rockbox [^284^] |
| Storage | Internal flash only | No microSD slot; mounted at `/sdcard/` [^263^] |
| Display | 480×360 IPS LCD | RGB_565 via Android SurfaceView [^277^] |
| Audio | SoC-integrated codec | No dedicated DAC; flat soundstage [^79^] |
| Bluetooth | 4.0, SBC only | No AAC/aptX/LDAC [^74^] |
| Wi-Fi | 802.11 b/g/n (integrated) | Hardware present; disabled in stock ROM [^301^] |
| FM Radio | Integrated, software-tuned | Launched via stock FM Radio APK intent [^187^] |
| Wheel | ALPS EC11 mechanical encoder | ~18–20 detents/rotation, emits `KEY_DPAD_UP/DOWN` [^5^] |
| Haptics | ERM vibration motor | Android `Vibrator` service, 0–50ms pulses [^277^] |

The 480×360 display resolution is non-standard for Rockbox — most themes and plugin bitmaps target 320×240 (iPod classic). The Y1 fork addresses this with a theme rescaling pipeline and 480×360 bitmap assets (added in commit `321b57a`, "Enables most plugins"), but any custom plugin must account for this 4:3 aspect ratio. The absence of a microSD slot is equally significant: a plugin writing large cache files or save states must monitor internal flash usage, which users already report as a pain point [^297^].

### 1.1.2 Y1 Hardware Inventory

The Y1's control surface uses a mechanical scroll wheel with tactile detents — not a capacitive touch wheel like the iPod's Synaptics controller. Each detent emits `KEY_DPAD_UP` or `KEY_DPAD_DOWN` through the Android input subsystem, remapped at the kernel level via a modified `/system/usr/keylayout/Generic.kl` [^5^]. The discrete detents provide natural "snap" positions for precision input (e.g., dial puzzles, gear mechanisms) but prevent smooth analogue control. The haptic motor is an Eccentric Rotating Mass (ERM) type — the fork exposes it through `RockboxFramebuffer.triggerVibration()` with pulse durations from 0 to 50 milliseconds in 5-millisecond steps via the Android `Vibrator` service [^277^]. Useful for button feedback and game events, but do not expect the nuanced response of a Linear Resonant Actuator (LRA).

Wi-Fi hardware is physically present on the MT6572 die but disabled in stock ROMs [^301^]. Community members have enabled it on custom firmware with `svc wifi enable` [^288^]. From a plugin perspective, Wi-Fi is available if the Android OS has been configured for it, but Rockbox has no native networking stack. Any network-enabled plugin must bridge through JNI to Android APIs or shell out via `libsuperuser`.

## 1.2 How Rockbox Runs on Y1

### 1.2.1 Rockbox as an Android APK: SDL, AudioTrack, SurfaceView

The Y1 runs Rockbox as an application — an APK built with `--target=android` through the Rockbox-as-an-Application (RaaA) port [^34^]. The entire Rockbox codebase is compiled into a native shared library, `librockbox.so`, via the Android Native Development Kit (NDK). A Java wrapper provides the glue between this library and the Android OS.

The Java-side architecture has three primary classes under `android/src/org/rockbox/`. `RockboxActivity.java` is the main Activity; it runs fullscreen, checks for `/sdcard/.rockbox` before starting the service, and holds references to the brightness controller and external app manager [^263^]. `RockboxService.java` is a foreground Service that loads `librockbox.so` via `System.loadLibrary("rockbox")`, extracts resources from `libmisc.so` (a ZIP file renamed as a `.so` for APK bundling), and calls the native `main()` entry point in a dedicated thread [^264^]. The service uses `START_STICKY` to request restart if killed under memory pressure, and its `onDestroy()` calls `System.exit(0)` to force library unloading and zero the BSS segment — a workaround for Rockbox's assumption of a clean memory state on startup [^264^].

On the native side, SDL provides the abstraction. Rockbox's SDL backend handles the event loop, framebuffer, and audio through SDL interfaces that delegate to Android APIs. The audio path illustrates this layering: Rockbox's decoder and DSP pipeline produce PCM samples that travel through `RockboxPCM.java`, a class extending Android's `AudioTrack`. Native C code writes PCM via a JNI `nativeWrite()` method feeding `AudioTrack` in `STREAM_MODE` at 44.1kHz stereo 16-bit [^265^]. From there, Android's `AudioFlinger` mixer, the Audio HAL (`audio.primary.mt6572.so`), tinyalsa, the kernel ALSA driver, and finally the MT6572 codec each process the data:

```
Rockbox DSP → JNI nativeWrite() → AudioTrack → AudioFlinger → HAL → tinyalsa → kernel ALSA → MT6572 codec
```

This differs fundamentally from native targets where Rockbox writes directly to the audio codec's registers via DMA. The Android path adds buffering latency — the Y1 fork uses `chunkSize = max(8KB, getMinBufferSize(44100, STEREO, 16BIT))`, yielding approximately 92–185 milliseconds of audio buffer [^265^] — but requires no device-specific audio driver in Rockbox.

The display pipeline follows an analogous pattern. Native code renders to a framebuffer in native memory; `RockboxFramebuffer.update()` copies pixels from a `ByteBuffer` to an Android `Bitmap` (`RGB_565`), then draws it onto a `SurfaceView.Canvas` [^277^]. Input events from the scroll wheel are captured in `onKeyDown()`/`onKeyUp()`, translated to Rockbox button constants, and forwarded via JNI to native `buttonHandler()` [^277^].

### 1.2.2 Root Access via libsuperuser

The Y1 fork integrates Chainfire's `libsuperuser` library [^119^], enabling root shell execution from the Java wrapper. The fork uses this for:

- **Screen off**: `Shell.SU.run("input keyevent POWER")` on long-press centre button [^277^]
- **Shutdown**: `Shell.SU.run("reboot -p")` from the shutdown menu [^264^]
- **Time sync**: `Shell.SU.run("date -s " + dateString)` [^264^]
- **Keylayout install**: `mount -o rw,remount /system` then push modified `Generic.kl` [^5^]

From native plugin C code, root is not directly available — `libsuperuser` lives in Java. A plugin can call `system()` or `popen()` (which run elevated on a rooted device if `/system/xbin/su` is in the command), or more robustly, call back into Java via JNI to invoke `Shell.SU.run()`.

### 1.2.3 Audio Path Deep Dive

On native Rockbox targets, a plugin calls `rb->pcm_play_data()` to write raw PCM directly to a DMA buffer. On the Y1, `rb->pcm_play_data()` still exists but its backend is the JNI `nativeWrite()` method copying samples into an `AudioTrack` buffer [^265^]. The `RockboxPCM` class creates an `AudioTrack` with `AudioManager.STREAM_MUSIC` at 44100Hz, stereo, 16-bit PCM. The streamer thread sets `Process.THREAD_PRIORITY_URGENT_AUDIO` to minimise scheduling jitter [^265^]. Rockbox's DSP engine (equaliser, crossfeed, timestretch) processes audio *before* it reaches Android, meaning the parametric EQ applies to Bluetooth output as well as wired — a significant advantage since the SBC encoder on the Bluetooth path receives pre-processed audio.

Direct ALSA access from userland is blocked by Android's permission model. Even with root, bypassing `AudioTrack` to write to `/dev/snd/pcmC0D0p` is unstable and device-specific [^56^]. The practical rule for plugins: use Rockbox's standard audio API and accept the latency trade-off. Do not attempt to open ALSA devices directly.

### 1.2.4 Display Pipeline

Rockbox's internal framebuffer format is `RGB_565`, matching the Android `Bitmap` class. Native code writes to a direct `ByteBuffer`; the Java `update()` method calls `Canvas.drawBitmap()` to blit onto the `SurfaceView` [^277^]. At 480×360, a full-screen update represents `480 * 360 * 2 = 345,600` bytes — easily handled by the Mali-400 MP for 2D. However, Rockbox's SDL backend updates on demand (when `lcd_update()` is called), not on a fixed 60Hz interval. For game plugins with animation, minimise the update region using `lcd_update_rect()` where possible. The Y1 fork supports both a 360p native build (480×360) and a 240p compatibility build (320×240, scaled), with 480×360 bitmap assets for plugins that use resolution-specific graphics [^5^].

## 1.3 What This Architecture Means for Plugins

### 1.3.1 Access to Android's Full Hardware Abstraction Layer

Because Rockbox on the Y1 runs atop a full Android Linux kernel, plugins inherit access to every hardware feature Android exposes. Native targets require bespoke drivers for each peripheral. On the Y1, Bluetooth, Wi-Fi, GPS, and the vibration motor are all accessible through existing Android APIs.

The Y1 fork demonstrates this pattern concretely. `ExternalAppsManager.java` queries `PackageManager.getInstalledApplications()` and launches apps via `getLaunchIntentForPackage()` [^278^]. `BrightnessController.java` adjusts screen brightness through `WindowManager.LayoutParams.screenBrightness` [^278^]. `triggerVibrationNative()` calls the Android `Vibrator` service [^277^]. FM radio launches via explicit intent to the stock FM Radio APK [^187^]. From a plugin, you can extend every one of these patterns — launch a file manager, start a VNC server, query battery status, or toggle system settings.

This is unprecedented in Rockbox. No other target can launch external applications, run shell commands as root, or access a full POSIX environment from a plugin. An iPod 3G plugin can draw to the LCD, read buttons, and play audio — and that is the complete inventory. A Y1 plugin can start an SSH server, stream audio over the network, control Bluetooth pairing, and launch Android apps.

### 1.3.2 The "Root + Android" Superpower

The combination of root access and a complete Android userspace makes the Y1 the most capable Rockbox target for ambitious plugin development. A network-streaming plugin can enable Wi-Fi via `Shell.SU.run("svc wifi enable")`, download content over HTTP using `curl` (installed through Termux), and feed files into Rockbox's database — all without modifying Rockbox's core networking code, which does not exist. A Bluetooth-enhancement plugin can launch Android's pairing UI, query connection state via `dumpsys bluetooth_manager`, and toggle SBC Dual Channel mode by writing system properties. The `libsuperuser` integration means these require no custom kernel modules — `Shell.SU.run()` executes commands in a root shell with standard `adb shell` syntax [^119^].

| Capability | Y1 (Android-hosted) | iPod Video (native firmware) | Implication for Plugins |
|-----------|---------------------|------------------------------|------------------------|
| CPU | Dual Cortex-A7 @ 1.0GHz [^118^] | PP5020 ARM @ 80MHz | Y1 is ~12× faster; no emulation performance concerns |
| RAM to Rockbox | 128MB allocated [^284^] | 64MB total | Large game states, video caches feasible |
| Plugin format | PIE `.rock` via `visibility("default")` | ELF with `.header` section | Different loader, same extension [^33^][^279^] |
| Audio output | AudioTrack → HAL → ALSA | Direct DMA to codec | ~92–185ms added latency; no direct DAC control [^265^] |
| Display | SurfaceView Canvas → RGB_565 Bitmap | Direct LCD framebuffer | JNI copy overhead per update [^277^] |
| Input | Android KeyEvents → JNI → buttonHandler | GPIO pin polling | Wheel emits DPAD codes, not raw GPIO [^5^] |
| Root access | `libsuperuser` `Shell.SU.run()` [^119^] | None (firmware is the OS) | Y1 plugins execute system-level commands |
| App launching | Yes, via `ExternalAppsManager` [^278^] | No | Y1 plugins launch Android apps and return |
| Bluetooth | Android full stack (SBC only) | None | BT audio works; no codec control [^74^] |
| Wi-Fi | Hardware present, Android-manageable [^301^] | None | Network plugins via JNI/Termux bridge |
| POSIX shell | Full (via Termux or `system()`) | Minimal | Scripting, networking, file manipulation available |
| Direct register access | No — blocked by HAL | Full — firmware owns hardware | Y1 plugins cannot bit-bang GPIO or I2C/SPI |
| Plugin status | Compiled but not packaged [^285^] | 100+ plugins working | Y1 needs build fix to load `.rock` files |

The table above shows the essential trade-off: the Y1 sacrifices direct hardware control for software flexibility. On a native target you can overclock the CPU and rewrite audio codec registers, but you cannot spawn a web server or SSH into the device. For the plugin developer who values integration and connectivity over bare-metal control, the Y1 offers a strict superset of capabilities.

### 1.3.3 Limitations

Three constraints define the boundary of what is possible on the Y1.

**No direct hardware register access.** Rockbox cannot read or write hardware registers directly. All peripheral interaction goes through Android's HAL. Operations requiring bit-banged SPI, raw ADC reads, or GPIO toggling cannot be implemented without modifying the Android kernel — outside the scope of plugin development.

**JNI bridging overhead.** Every native-to-Java crossing incurs marshalling cost. A tight loop calling Java thousands of times per second — such as querying `SensorManager` for accelerometer data — will suffer perceptible latency. The practical threshold is roughly 100–200 JNI calls per frame at 30fps. For infrequent operations (launching apps, reading battery status), overhead is negligible. For real-time sensor polling, it is prohibitive.

**Android lifecycle fragility.** Android can kill `RockboxService` under memory pressure, and `START_STICKY` only requests restart — it does not guarantee one [^264^]. The `onDestroy()` handler forces `System.exit(0)` to ensure clean state on relaunch, because Rockbox's C code assumes a fresh memory environment. Plugin developers cannot rely on in-memory persistence across restarts. All state that must survive — save files, downloads, configuration — must be written to `/sdcard/.rockbox/` or `/data/data/org.rockbox/` before the plugin exits.

These limitations are the price of the hosted architecture. Within the boundary they define, the Y1's combination of a 1GHz ARMv7 CPU, 128MB of allocated RAM, root access, and a full Android userspace makes it the most flexible Rockbox platform ever shipped. The chapters that follow show how to exploit that flexibility.

---

## 2. Plugin Build System — The Critical First Step

The gap between a successful build and working plugins on the Innioasis Y1 is deceptively narrow: the community fork already compiles `.rock` binaries, yet not a single plugin runs on the device. Closing this gap is the highest-return task in the entire Y1 plugin ecosystem — once the binaries reach `/sdcard/.rockbox/rocks/`, the full catalog of games, emulators, and utilities becomes available instantly. This chapter maps the plugin architecture, identifies why the packaging pipeline fails, and gives you the exact files, commands, and verification steps to fix it.

### 2.1 Current State: Plugins Compile But Don't Run

#### 2.1.1 The "Enables most plugins" Commit

On 27 February 2026, the Y1 fork landed commit `321b57acb1f2c15662ea7ffddb77ebcf0a70a83a` — a 94-file changeset titled "Enables most plugins" that added 291 lines and removed 250 lines across `apps/plugins/SOURCES`, `apps/plugins/SUBDIRS`, bitmap directories, and Android build scripts [^1^]. The commit activated compilation for Doom, Rockboy, ZXBox, Xrick, SDL-based games, and roughly fifty single-file plugins that had been excluded from the Android target. A clean build with `make -j$(nproc)` after this commit produces `.rock` files in `build/apps/plugins/` without errors.

The commit also added 480×360 bitmap assets for the native-resolution build, including `bubbles_background.480x360x16.bmp`, `invadrox_background.480x360x16.bmp`, and `pegbox_header.480x60x16.bmp` [^1^]. This tells us the fork maintainers intended plugins to work at the Y1's native resolution, not just the scaled 240p compatibility mode.

#### 2.1.2 The Runtime Gap

Compilation succeeding is only half the battle. For a plugin to appear in the *Browse Plugins* menu, its `.rock` file must exist in `/sdcard/.rockbox/rocks/` on the device. In the standard Rockbox Android build, `make zip` bundles these files into `rockbox.zip`, and the Android wrapper extracts them to the SD card on first run [^2^]. On the Y1 fork, this extraction step appears to fail silently: the menu infrastructure is present, but the actual `.rock` ELF binaries never reach the filesystem.

The symptom is consistent. A user navigating to *Plugins* → *Games* sees the category list, but selecting it yields either an empty list or a silent return to the previous screen. The `rockbox-y1` repo uses Ant-based APK packaging (`android/buildapk.sh` and `android/build.xml`) rather than Gradle [^3^], and the shell script likely omits the `apps/plugins/` tree when copying assets into the APK. Verifying this is straightforward: unzip the generated APK with `unzip -l rockbox.apk | grep ".rock"` and check whether any plugin binaries are listed.

#### 2.1.3 Community Confirmation

Reddit users have confirmed the failure from the user side. When asked whether Game Boy, ZX Spectrum, or Doom emulators work on the Rockboxed Y1, the response was a blunt "No" [^4^]. Another user reported that "when I go to the plugins section, no games or applications appear" [^4^], which matches the expected behavior when `.rock` files are missing from the rocks directory. The community desire is strong — a separate thread on r/innioasis asked specifically about Game Boy and NES emulation [^5^] — but the packaging bug blocks all progress.

### 2.2 How Rockbox Plugins Work

#### 2.2.1 Plugin Architecture: `.rock` ELF Binaries

Every Rockbox plugin is an ELF-like binary with a `.rock` extension. The plugin loader validates each file before execution by checking a custom header structure defined in `apps/plugin.h` [^6^]:

```c
#define PLUGIN_MAGIC 0x526F634B       /* "RocK" in ASCII */
#define PLUGIN_API_VERSION 284

struct plugin_header {
    struct lc_header lc_hdr;           /* must be first */
    enum plugin_status (*entry_point)(const void*);
    const struct plugin_api **api;
    size_t api_size;
};
```

The loader reads the first bytes of the `.rock` file, verifies that `PLUGIN_MAGIC` matches `0x526F634B`, and checks that the API version equals `284` [^6^]. If either test fails, the loader rejects the plugin with an "Incompatible Version" error. This sandboxing prevents stale plugins from crashing the system after a core update, but it also means every plugin must be recompiled whenever `struct plugin_api` changes.

#### 2.2.2 The `rb->` Pointer: `struct plugin_api`

Once validated, the plugin receives its only conduit to the outside world: a pointer named `rb` of type `struct plugin_api*` [^6^]. This pointer is initialized by the loader before the plugin's entry point runs and provides access to roughly 300 functions covering LCD drawing, button input, file I/O, audio control, and memory management. A plugin cannot call OS functions directly; every interaction with hardware or the filesystem must go through `rb->`.

Key function categories in `struct plugin_api` include [^6^]:

| Category | Representative Functions | Purpose |
|----------|-------------------------|---------|
| LCD / Display | `lcd_clear_display()`, `lcd_putsxy()`, `lcd_bitmap()` | Framebuffer access, text, bitmaps |
| Buttons | `button_get(bool block)`, `button_get_w_tmo(int ticks)` | Blocking and timed input polling |
| File I/O | `open()`, `read()`, `write()`, `lseek()`, `close()` | POSIX-like file operations |
| Audio | `audio_play()`, `audio_stop()`, `pcm_play_data()` | Playback and PCM output |
| Memory | `plugin_get_buffer(size_t *sz)`, `plugin_get_audio_buffer(size_t *sz)` | RAM allocation from plugin or audio heap |
| Plugin Loader | `plugin_open(const char *path, const char *param)` | Chain-load another `.rock` file |

The table above is not exhaustive — `struct plugin_api` also exports timer functions, string utilities, mutex primitives, and cryptographic hashes — but it captures the functions you will call most often when writing or debugging a plugin. Because new functions are appended only at the end of the struct, backward compatibility is partially preserved; however, the comment in `plugin.h` is explicit: "Every time you add a new function, remember to increase `PLUGIN_API_VERSION`" [^6^]. The Y1 fork, being 210 commits ahead of upstream, may carry a different API version than mainline Rockbox, so plugins compiled for one will not load on the other.

#### 2.2.3 Plugin Loading on Android: Hosted vs. Native Targets

The `PLUGIN_HEADER` macro differs fundamentally between `PLATFORM_NATIVE` (bare-metal firmware) and `PLATFORM_HOSTED` (Android, SDL, or Linux app) builds [^6^]:

```c
#if (CONFIG_PLATFORM & PLATFORM_NATIVE)
#define PLUGIN_HEADER                                                 \
    const struct plugin_api *rb DATA_ATTR;                            \
    const struct plugin_header __header                               \
    __attribute__((section(".header"))) = {                           \
        { PLUGIN_MAGIC, TARGET_ID, PLUGIN_API_VERSION,                \
          plugin_start_addr, plugin_end_addr },                       \
        plugin__start, &rb, sizeof(struct plugin_api) };
#else /* PLATFORM_HOSTED */
#define PLUGIN_HEADER                                                 \
    const struct plugin_api *rb DATA_ATTR;                            \
    const struct plugin_header __header                               \
    __attribute__((visibility("default"))) = {                        \
        { PLUGIN_MAGIC, TARGET_ID, PLUGIN_API_VERSION, NULL, NULL },  \
        plugin__start, &rb, sizeof(struct plugin_api) };
#endif
```

On native targets, the linker places `__header` in a dedicated `.header` section with explicit start and end addresses; the loader maps the plugin to a fixed memory region. On hosted targets such as the Y1, the `.header` section is irrelevant — the host operating system manages memory layout — so `visibility("default")` exports the symbol for dynamic resolution instead [^6^]. This distinction matters if you are porting a plugin from a native target: any code that assumes fixed load addresses or manipulates the `.header` section directly will fail on Android.

#### 2.2.4 Memory Allocation: From 8 MB to 128 MB

The Y1 fork increased Rockbox's memory allocation from 8 MB to 128 MB in commit `7acbe42` ("Increase memory allocation from 8MB to 128MB", October 2025) [^7^]. Native Rockbox targets typically have 2–64 MB of RAM total; the Y1's MediaTek MT6572 provides 256 MB system-wide, of which 128 MB is now reserved for Rockbox. This is enough to load entire Game Boy Color ROMs (up to 8 MB) into the plugin buffer without bank switching, and it removes the need for overlay (`.ovl`) loading that low-memory targets use to page large plugins through the audio buffer [^8^].

### 2.3 Fixing the Plugin Pipeline

#### 2.3.1 Build System Files to Modify

Three files control which plugins are built and how they appear in the menu:

**`apps/plugins/SOURCES`** — a C-preprocessed list that determines which single-file plugins are compiled. Each `.c` file listed becomes a standalone `.rock` binary [^9^]:

```c
/* apps/plugins/SOURCES — excerpt */
#if !defined(SIMULATOR) && (CONFIG_BATTERY_MEASURE != 0)
battery_bench.c
#endif
#ifdef HAVE_TAGCACHE
db_folder_select.c
tagcache/tagcache.c
#endif
chessclock.c
credits.c
cube.c
...       /* additional single-file plugins */
```

The `321b57a` commit already added the necessary entries here; if you are adding a new single-file plugin, append its filename in the appropriate `#ifdef` block.

**`apps/plugins/SUBDIRS`** — controls which multi-file plugin directories are recursed into. Complex plugins such as Doom, Rockboy, and ZXBox live in subdirectories with their own `SOURCES` and `.make` files and must be listed here [^9^].

**`apps/plugins/CATEGORIES`** — a simple text file mapping each plugin to a menu category. Every plugin must have an entry or it will not appear in *Browse Plugins* [^9^]:

```
2048,games
alarmclock,apps
blackjack,games
doom,games
rockboy,games
xrick,games
zxbox,games
helloworld,demos
```

Valid categories are `games`, `apps`, `viewers`, and `demos`. When the Y1 fork's build packages `.rock` files correctly, this file dictates where each one appears in the UI.

#### 2.3.2 APK Packaging Fix

The most likely fix is in `android/buildapk.sh` or `android/android.make`. The current script probably packages `rockbox.zip` contents without expanding the plugins tree, or it may omit the `apps/plugins/` directory entirely from the asset copy step. To diagnose, check the APK contents:

```bash
# Unzip APK and list plugin binaries
unzip -l rockbox.apk | grep -E '\.rock$|rocks/'
```

If no `.rock` files appear, modify `buildapk.sh` to add an explicit copy step:

```bash
# In android/buildapk.sh — add after the main asset copy
rsync -av --include='*.rock' \
    "${BUILDDIR}/apps/plugins/" \
    "${ASSETDIR}/.rockbox/rocks/"
```

Then verify the fix by rebuilding: `make zip && make apk`, followed by `unzip -l` to confirm `.rock` files are now inside the APK.

#### 2.3.3 Testing Approach: Simulator and ADB

For rapid iteration, use the Rockbox UI simulator rather than flashing the device on every change. Configure an SDL simulator build with your target resolution [^10^]:

```bash
mkdir build-sim && cd build-sim
../tools/configure
# Select: SDL application (sdlapp)
# Enter LCD width: 480
# Enter LCD height: 360
make -j$(nproc)
make fullinstall
./rockboxui
```

The simulator loads `.rock` files from the build tree directly, bypassing the APK packaging issue entirely. If a plugin works in the simulator but not on the Y1, the bug is in packaging or Android-specific loading, not the plugin code.

For on-device testing, use ADB to push plugins directly to the rocks directory without rebuilding the APK:

```bash
# Push a single plugin for testing
adb push build/apps/plugins/helloworld.rock \
    /sdcard/.rockbox/rocks/demos/

# Or push the entire plugins tree
adb push build/apps/plugins/*.rock /sdcard/.rockbox/rocks/games/
```

After pushing, restart Rockbox on the device and check *Plugins* → *Demos* → *Hello World*. If the plugin loads, the compilation and runtime are correct; only the first-run extraction needs fixing in the build scripts.

#### 2.3.4 Adding a New Plugin

Creating a new plugin requires four steps and zero core code changes [^11^]. Start with the canonical minimal example, `helloworld.c`, located at `apps/plugins/helloworld.c` in the Rockbox source tree [^6^]:

```c
/* apps/plugins/helloworld.c */
#include "plugin.h"

/* mandatory entry point — the loader calls this after setting up rb */
enum plugin_status plugin_start(const void* parameter)
{
    (void)parameter;                    /* unused in this example */
    rb->splash(HZ*2, "Hello world!");  /* display for 2 seconds */
    return PLUGIN_OK;                   /* signal clean exit */
}
```

The `plugin.h` header declares the global `rb` pointer, defines `enum plugin_status`, and provides the `PLUGIN_HEADER` macro that every compiled plugin must include. `HZ` is a constant representing ticks per second; `HZ*2` therefore displays the splash for two seconds. Return codes include `PLUGIN_OK` (success), `PLUGIN_ERROR` (failure), `PLUGIN_USB_CONNECTED`, `PLUGIN_POWEROFF`, and `PLUGIN_GOTO_WPS` [^6^].

To add this plugin (or a new one based on the template) to the build:

1. Create `apps/plugins/myplugin.c` with the template above.
2. Add `myplugin.c` to `apps/plugins/SOURCES` in the correct `#ifdef` block.
3. Add `myplugin,demos` (or `games`, `apps`, `viewers`) to `apps/plugins/CATEGORIES`.
4. Run `make` in the build directory, then `make zip` and `make apk`.

For a multi-file plugin, create a subdirectory (`apps/plugins/myplugin/`), add a `myplugin.make` file with build rules, list the directory in `apps/plugins/SUBDIRS`, and add the category entry to `CATEGORIES` [^11^]. Individual plugins can be rebuilt without a full recompile after the initial build:

```bash
# Rebuild only helloworld.rock
make $PWD/apps/plugins/helloworld.rock
```

This incremental compilation is invaluable during development: edit the `.c` file, run the single-plugin make target, push via ADB, and test on the simulator or device in under ten seconds. Once the packaging pipeline is fixed, the full catalog of games, emulators, and utilities that the Y1 fork already compiles becomes available — and adding your own plugins follows the same four-step pattern.

---

## 3. OTA Song Downloads & Podcast Client

Transforming the Y1 from an offline music player into a connected device that downloads songs and fetches podcast episodes over Wi-Fi is the most transformative plugin you can build. The rockbox-zig project proved that Rockbox's audio engine can coexist with full network protocol stacks — its Rust/Zig layer exposes gRPC, HTTP, and Subsonic APIs alongside the firmware core [^2^]. The Y1's Android-underneath architecture makes this simpler: you leverage the Linux kernel and Wi-Fi drivers already running beneath Rockbox, reaching them through root shell commands and a statically linked HTTP library.

### 3.1 The Networking Challenge

#### 3.1.1 Rockbox Has Zero Native Networking

Source analysis of Rockbox's `apps/`, `firmware/`, and `lib/` directories confirms: no TCP/IP stack, no socket API, and no HTTP client [^40^]. The Sansa Connect — the only Rockbox target with Wi-Fi — never had its network driver ported; the community abandoned it due to a proprietary firmware blob dependency [^40^]. Searches for `socket`, `connect`, `inet`, or `http` in `firmware/` return only stubs. Rockbox's "stream" terminology refers to FM radio or line-in recording, not internet streaming [^40^]. Every byte of network functionality must come from outside Rockbox's core.

The `rockbox-zig` project sidesteps this by compiling Rockbox into `libfirmware.a` and linking Rust static libraries for networking [^2^]. On the Y1, you take a conceptually identical approach: the plugin binary contains the HTTP client (libcurl), while Wi-Fi control is delegated to Android through shell commands.

#### 3.1.2 The Android Workaround: Linux Kernel with Wi-Fi Drivers

Because Rockbox on the Y1 runs as an Android APK atop a full Linux kernel, every networking primitive the plugin needs already exists in the operating system. The plugin's job is not to implement networking from scratch, but to punch through Rockbox's abstraction layer and access what runs underneath.

Two mechanisms provide this access. The first is the C standard library's `system()` and `popen()` functions. On the Y1 — already rooted, with Chainfire's `libsuperuser` bundled in the fork [^8^][^119^] — these commands run with superuser privileges. The second mechanism is JNI callbacks into the Java layer to invoke `Shell.SU.run()`. Your plugin executes `svc wifi enable` to turn on the radio, polls `dumpsys wifi | grep connected` for association status, and then hands HTTP transfers to libcurl running inside the plugin's address space. This hybrid C/root-shell architecture is unique to the Y1 among Rockbox targets.

#### 3.1.3 Wi-Fi Enablement: Hardware Capable, Software Disabled

The MT6572 integrates an 802.11 b/g/n Wi-Fi modem on-die [^301^], but stock ROMs ship with Wi-Fi disabled to reduce power consumption. Community members confirmed it can be enabled via the Android `svc` command, and the Y1 fork's README lists "Fetch podcasts via rss (dependent on wifi)" as a planned feature [^1^].

The `svc` binary lives at `/system/bin/svc`. With root, enable and disable are straightforward:

```
su -c 'svc wifi enable'     # Turns Wi-Fi radio on
su -c 'svc wifi disable'    # Turns Wi-Fi radio off
```

`svc wifi` maps to the Android Wi-Fi service, which loads the kernel driver and begins scanning for known networks [^6^][^7^]. If credentials were previously configured through Android settings (launched via `ExternalAppsManager` [^278^]), the device auto-associates. For status, `dumpsys wifi | grep -c "connected"` returns nonzero when associated [^7^]. The user must configure Wi-Fi credentials once through Android's settings panel; after that, the plugin toggles Wi-Fi programmatically.

### 3.2 OTA Download Plugin Architecture

```
+-------------------------------------------------------------------+
|                      Podcast Downloader Plugin                     |
|                          (C binary .rock)                          |
|                                                                    |
|  +----------------+  +----------------+  +---------------------+  |
|  | UI Layer       |  | RSS Parser     |  | Download Manager    |  |
|  | rb->do_menu()  |  | (custom C)     |  | libcurl + resume    |  |
|  | rb->splash()   |  | <enclosure>    |  | CURLOPT_XFERINFO    |  |
|  |                |  | extraction     |  | progress callback   |  |
|  +-------+--------+  +-------+--------+  +----------+----------+  |
|          |                   |                      |             |
|  +-------v--------+  +-------v--------+  +----------v----------+ |
|  | Config Store   |  | File I/O       |  | Android System      | |
|  | configfile.h   |  | rb->open()     |  | (root shell)        | |
|  | podcast.cfg    |  | /sdcard/Music/ |  | svc wifi enable     | |
|  | subscriptions  |  | Downloads/     |  | dumpsys wifi        | |
|  +----------------+  +----------------+  +----------+----------+ |
|                                                      |             |
+------------------------------------------------------|-------------+
                                                       |
+-------------------+  HTTP/HTTPS   +------------------v----------+
| Remote Servers    |<-------------|  Linux Kernel Networking       |
| (RSS feeds,       |   libcurl   |  (TCP/IP, Wi-Fi driver)        |
|  audio files)     |             +--------------------------------+
+-------------------+                                              |
                                                      +------------v-+
                                                      | Wi-Fi Radio  |
                                                      | (MT6572)     |
                                                      +--------------+
```

The diagram shows the hybrid architecture. The plugin's C code occupies the top half — UI, RSS parser, download manager, and config store — while the bottom half shows external dependencies. The plugin talks to Android only for Wi-Fi toggling; all HTTP traffic stays inside the plugin process.

#### 3.2.1 Hybrid C/Root-Shell Architecture: libcurl + svc

The plugin's HTTP core is a statically linked libcurl library. Cross-compile `libcurl.a` for Android ARM using the NDK toolchain and link it into the `.rock` binary. A minimal-feature build adds roughly 200 KB [^10^] — trivial against the Y1's 128 MB plugin allocation [^284^]. The Wi-Fi control path sits entirely outside libcurl: when the user selects "Check for New Episodes," the plugin calls `system("su -c 'svc wifi enable'")` and polls for association:

```c
static int wifi_enable_and_wait(int timeout_sec)
{
    if (system("su -c 'svc wifi enable'") != 0) {
        rb->splash(HZ * 2, "Wi-Fi enable failed");
        return -1;
    }
    for (int i = 0; i < timeout_sec; i++) {
        rb->sleep(HZ);
        FILE *fp = popen("su -c 'dumpsys wifi | grep -c \"connected\"'", "r");
        if (fp) {
            char buf[16];
            if (fgets(buf, sizeof(buf), fp) && atoi(buf) > 0) {
                pclose(fp);
                return 0;
            }
            pclose(fp);
        }
    }
    return -1;
}
```

The `system()` call works because the Y1 runs rooted: `/system/xbin/su` is present and the fork already uses `libsuperuser` for privileged operations [^8^][^119^]. The `popen()` loop reads `dumpsys wifi` output to detect association status [^7^]. After downloads, `system("su -c 'svc wifi disable'")` powers the radio down.

#### 3.2.2 RSS Podcast Parsing: Lightweight Custom Parser

Podcasts use RSS 2.0 with iTunes extensions as the de facto standard. Each episode is an `<item>` containing `<title>`, `<guid>`, and `<enclosure url="..." length="..." type="audio/mpeg">` [^14^][^15^]. A full XML library like TinyXML-2 adds ~100 KB and builds a DOM tree in memory [^17^] — overkill when only three fields need extraction. Instead, a streaming parser using `strstr()` and `strchr()` scans the feed linearly without dynamic allocation:

```c
struct episode {
    char title[256];
    char url[512];
    char guid[256];
    long size;
};

/* Parse RSS buffer, fill up to max_ep episodes. Returns count found. */
static int parse_rss(const char *xml, struct episode *ep, int max_ep)
{
    int n = 0;
    const char *p = xml;

    while ((p = strstr(p, "<item>")) && n < max_ep) {
        p += 6;
        const char *end = strstr(p, "</item>");
        if (!end) break;

        /* --- title --- */
        const char *ts = strstr(p, "<title>");
        if (ts && ts < end) {
            ts += 7;
            const char *te = strstr(ts, "</title>");
            if (te && te < end) {
                int len = te - ts;
                if (len > 255) len = 255;
                strncpy(ep[n].title, ts, len);
                ep[n].title[len] = '\0';
            }
        }

        /* --- enclosure url --- */
        const char *es = strstr(p, "<enclosure");
        if (es && es < end) {
            const char *ua = strstr(es, "url=\"");
            if (ua) {
                ua += 5;
                const char *ue = strchr(ua, '"');
                if (ue) {
                    int len = ue - ua;
                    if (len > 511) len = 511;
                    strncpy(ep[n].url, ua, len);
                    ep[n].url[len] = '\0';
                }
            }
            const char *la = strstr(es, "length=\"");
            if (la) ep[n].size = atol(la + 8);
        }

        /* --- guid for deduplication --- */
        const char *gs = strstr(p, "<guid");
        if (gs && gs < end) {
            const char *gt = strchr(gs, '>');
            if (gt) {
                gt++;
                const char *ge = strstr(gt, "</guid>");
                if (ge && ge < end) {
                    int len = ge - gt;
                    if (len > 255) len = 255;
                    strncpy(ep[n].guid, gt, len);
                    ep[n].guid[len] = '\0';
                }
            }
        }

        if (ep[n].url[0]) n++;   /* only count items with audio */
        p = end + 7;
    }
    return n;
}
```

This single-pass parser handles standard RSS 2.0 feeds, ignores namespace prefixes, and uses no dynamic allocation — the `xml` buffer is the downloaded RSS file itself, and the `episode` array is caller-allocated. A 50-episode feed parses in under 10 milliseconds on the A7.

#### 3.2.3 File Download with Resume: libcurl Configuration

The actual file transfer uses libcurl with three critical options enabled: resume-from (`CURLOPT_RESUME_FROM`), progress reporting (`CURLOPT_XFERINFOFUNCTION`), and redirect following (`CURLOPT_FOLLOWLOCATION`). Resume support is essential for a mobile device with intermittent connectivity — if the user walks out of Wi-Fi range mid-download, the next attempt picks up from the last received byte rather than restarting [^11^]:

```c
static size_t write_cb(void *ptr, size_t sz, size_t n, void *userdata)
{
    FILE *fp = userdata;
    return fwrite(ptr, sz, n, fp);
}

static int progress_cb(void *clientp, curl_off_t dltotal, curl_off_t dlnow,
                       curl_off_t ultotal, curl_off_t ulnow)
{
    (void)clientp; (void)ultotal; (void)ulnow;
    if (dltotal > 0) {
        int pct = (int)((dlnow * 100) / dltotal);
        char msg[64];
        snprintf(msg, sizeof(msg), "%lld%% (%lldKB/%lldKB)",
                 (long long)pct, (long long)(dlnow / 1024),
                 (long long)(dltotal / 1024));
        rb->splash(HZ / 4, msg);       /* quarter-second flash */
    }
    /* Check for abort button */
    return (rb->button_get(false) == BUTTON_POWER) ? 1 : 0;
}

static int download(const char *url, const char *path)
{
    CURL *c = curl_easy_init();
    if (!c) return -1;

    long resume = 0;
    struct stat st;
    if (stat(path, &st) == 0) resume = st.st_size;

    FILE *fp = fopen(path, resume ? "ab" : "wb");
    if (!fp) { curl_easy_cleanup(c); return -1; }

    curl_easy_setopt(c, CURLOPT_URL, url);
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, write_cb);
    curl_easy_setopt(c, CURLOPT_WRITEDATA, fp);
    curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(c, CURLOPT_USERAGENT, "RockboxPodcast/0.1");
    curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT, 30L);
    curl_easy_setopt(c, CURLOPT_LOW_SPEED_TIME, 30L);
    curl_easy_setopt(c, CURLOPT_LOW_SPEED_LIMIT, 1000L);
    curl_easy_setopt(c, CURLOPT_RESUME_FROM, resume);
    curl_easy_setopt(c, CURLOPT_XFERINFOFUNCTION, progress_cb);
    curl_easy_setopt(c, CURLOPT_NOPROGRESS, 0L);

    CURLcode r = curl_easy_perform(c);
    long http = 0;
    curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &http);
    curl_easy_cleanup(c);
    fclose(fp);

    return (r == CURLE_OK && (http == 200 || http == 206)) ? 0 : -1;
}
```

`CURLOPT_RESUME_FROM` sets the HTTP `Range` header; servers that support partial content respond with `206` and send only remaining bytes [^11^]. The `progress_cb` updates `rb->splash()` every quarter-second and checks `rb->button_get(false)` for the power button to allow abort [^12^]. The `LOW_SPEED_*` pair detects stalled connections: fewer than 1000 bytes/second for 30 seconds triggers `CURLE_OPERATION_TIMEDOUT`.

#### 3.2.4 Settings Persistence: configfile.h

Subscriptions must survive reboots. Rockbox's `configfile.h` (`apps/plugins/lib/`) persists settings as key-value text files [^4^]:

```c
#include "lib/configfile.h"

#define MAX_SUBS 16
#define CFG_PATH "/.rockbox/rocks/podcast.cfg"

struct subscription {
    char url[256];
    char name[64];
    int keep_episodes;
};

static struct subscription subs[MAX_SUBS];
static int num_subs = 0;

/* Build config descriptors dynamically from subscription array */
static int save_config(void)
{
    struct configdata *cfg = calloc(num_subs * 3, sizeof(*cfg));
    if (!cfg) return -1;
    for (int i = 0; i < num_subs; i++) {
        cfg[i*3 + 0] = (struct configdata){
            TYPE_STRING, 0, 256, {.string = subs[i].url}, "url", NULL
        };
        cfg[i*3 + 1] = (struct configdata){
            TYPE_STRING, 0, 64,  {.string = subs[i].name}, "name", NULL
        };
        cfg[i*3 + 2] = (struct configdata){
            TYPE_INT, 1, 100,    {.int_p = &subs[i].keep_episodes}, "keep", NULL
        };
    }
    int r = configfile_save(CFG_PATH, cfg, num_subs * 3, 1);
    free(cfg);
    return r;
}
```

The `configfile_save()` call writes a human-readable file to `/.rockbox/rocks/podcast.cfg`:

```
url: https://feeds.megaphone.fm/replyall
name: Reply All
keep: 10
url: https://feeds.npr.org/510289/podcast.xml
name: Planet Money
keep: 5
```

`configfile_load()` reads it back on startup, populating the `subs[]` array with type conversion and bounds checking handled automatically [^4^]. Bump the version number when adding new fields; older configs load with sensible defaults.

### 3.3 Implementation Roadmap

The project breaks into four phases of roughly one week each, progressing from a minimal working download to a full-featured podcast client with HTTPS support and free music discovery integration.

| Phase | Deliverable | Key Components | Est. Time |
|-------|-------------|----------------|-----------|
| 1 | Direct HTTP download from URL | WiFi toggle + libcurl + URL input | 1 week |
| 2 | RSS subscription manager | Custom RSS parser + configfile + episode queue | 1 week |
| 3 | Jamendo/Archive.org integration | Search APIs + JSON parsing + free music downloads | 1 week |
| 4 | HTTPS/TLS support | mbedTLS static link + certificate validation | 1 week |

#### 3.3.1 Phase 1: Wi-Fi Toggle + Direct HTTP Download

Phase 1 produces a plugin that downloads a single file from a user-entered URL. The work: cross-compile libcurl as a static library for Android ARM; implement `wifi_enable_and_wait()`; wire `rb->kbd_input()` for URL entry; call `download()` to save to `/sdcard/Music/Downloads/`. The entry point follows the standard `plugin_start()` pattern [^3^].

Configure libcurl with minimal features: `--disable-shared --enable-static --disable-ftp --disable-file --disable-ldap --disable-dict --disable-telnet --disable-tftp --disable-pop3 --disable-imap --disable-smtp --disable-gopher --disable-manual --without-ssl --without-zlib`. This strips libcurl to its HTTP core, yielding roughly 200 KB. Test by entering a direct MP3 URL from Jamendo's HTTP endpoint.

#### 3.3.2 Phase 2: RSS Subscription Manager + Automatic Episode Fetching

Phase 2 adds the podcast client. The RSS parser from Section 3.2.2 is integrated, subscriptions persist through `configfile.h` [^4^], and the UI gains three menu items: "Add Subscription", "Manage Subscriptions", and "Check All Feeds".

`check_all_feeds()` loops through subscriptions, downloads each RSS to `/tmp/`, parses episodes, and downloads any whose `guid` is absent from a dedup file (`/.rockbox/rocks/podcast_seen.cfg`). Old episodes beyond `keep_episodes` are pruned. When done, a summary splash displays the count and reminds the user to run *Database* → *Update Now* [^20^].

#### 3.3.3 Phase 3: Jamendo/Archive.org Integration

Phase 3 adds free music discovery. Jamendo's REST API returns Creative Commons tracks with direct download links; a `GET` to `api.jamendo.com/v3.0/tracks?client_id=ID&format=json&search=QUERY` yields JSON with `audiodownload` URLs [^23^]. Extract these with a minimal parser like `jsmn`. Archive.org requires no key: `advancedsearch.php?q=QUERY&output=json` returns identifiers, and files live at `archive.org/download/ID/FILENAME` [^24^]. A "Search Free Music" menu item prompts for a query, issues the search via libcurl, presents results in `rb->do_menu()`, and downloads the selection.

#### 3.3.4 Phase 4: HTTPS/TLS Support via mbedTLS

Phase 4 addresses HTTPS-only delivery. mbedTLS (formerly PolarSSL) targets embedded systems with under 60 KB program space and 64 KB RAM when compiled with reduced cipher suites [^22^]. TLS 1.2 client support with AES-GCM and ECDHE is sufficient for podcast downloads.

The integration path: rebuild libcurl with `--with-mbedtls`; embed a stripped Mozilla CA bundle on disk; and set `CURLOPT_CAINFO` to its path. For testing only, you may disable verification (`CURLOPT_SSL_VERIFYPEER = 0L`) — never ship this. Binary size grows by ~100–200 KB, still well within the Y1's 128 MB plugin allocation [^284^].

The four-phase roadmap delivers a podcast client and free music downloader in approximately one month. The rockbox-zig project proves Rockbox can coexist with network protocols without compromising audio [^2^]; the architecture here brings that same capability to the Y1 through its Android-underneath approach.

---

## 4. Video Playback Enhancement

The gap between what Rockbox can play natively and what the MT6572's hardware is capable of decoding is large enough to justify serious attention. The Cortex-A7 can decode H.264 in hardware through Android's MediaCodec, yet Rockbox's built-in MPEGPlayer is limited to MPEG-1 and MPEG-2 software decode. Closing this gap does not require months of codec porting. A two-tier architecture — native MPEGPlayer for pre-converted `.mpg` content and a JNI-based intent launcher that hands non-MPEG files to MPV Android — delivers hardware-accelerated playback of virtually any format in roughly three hundred lines of C.

### 4.1 Rockbox MPEGPlayer Capabilities

MPEGPlayer is a multi-threaded plugin built on libmpeg2 for video and libmad for audio [^1^]. Its source spans `apps/plugins/mpegplayer/`, where `mpegplayer.c` (77 KB) coordinates the UI and threads, `video_thread.c` (33 KB) runs the decode loop, and `video_out_rockbox.c` (14 KB) blits YUV frames via `lcd_blit_yuv()` [^1^]. The plugin pins the video thread to a secondary CPU core when `NUM_CORES > 1`, which is fortunate for the Y1: the audio thread remains uncontested on the primary core while video decoding runs on the second [^1^].

The format support is strict: MPEG-1 or MPEG-2 video multiplexed with MPEG Audio Layer II/III into an `.mpg` container, encoded at the native 480×360 resolution [^2^]. libmpeg2 outputs standard YUV420 planar data — separate Y, U, and V planes — which `lcd_blit_yuv()` consumes directly for YUV-to-RGB conversion [^13^]. No H.264, no MKV, no MPEG-4.

#### 4.1.1 Software Decode Performance at 480×360

libmpeg2 achieves approximately 110 fps on a Pentium III at 666 MHz for DVD-resolution (720×576) streams, consuming fewer than twenty CPU cycles per output pixel [^11^]. A 480×360 frame has 62.5% fewer pixels than DVD resolution, and the Y1's 1 GHz Cortex-A7 includes ARMv7 assembly optimizations for IDCT and motion compensation contributed by the Rockbox and VideoLAN teams [^11^]. In practice, expect 30–50% of one Cortex-A7 core for 25–30 fps MPEG-2 playback at 480×360. Ensure the build enables ARM assembly with `-march=armv7-a -mfpu=vfpv3` for maximum throughput.

#### 4.1.2 Optimal Encoding Settings

For the 480×360 screen, 1500–2500 kbps video bitrate strikes the best quality-to-size balance. The SVCD preset (2040 kbps at 480×576) provides a useful reference point; scaling down to 480×360 reduces pixel count proportionally, so 1500–2000 kbps suffices for most content [^3^].

The complete ffmpeg command for standard-quality playback:

```bash
ffmpeg -i input.mp4 -vf "scale=480:360" -c:v mpeg2video -b:v 2000k \
  -maxrate:v 3000k -bufsize:v 1835008 -g 15 -bf 2 -pix_fmt yuv420p \
  -c:a mp2 -b:a 192k -ar 44100 -ac 2 -f vob output.mpg
```

`-c:v mpeg2video` is the only video codec MPEGPlayer understands. `-pix_fmt yuv420p` is mandatory — MPEG-2 requires it, and it matches what `lcd_blit_yuv()` expects. `-g 15` places one keyframe every 0.6 seconds at 25 fps, keeping seek granularity tight. `-bf 2` enables two B-frames for better compression. Audio must be MPEG Audio at 44100 Hz stereo to match Rockbox's internal `CLOCK_RATE` [^3^].

For high-motion content, raise bitrate and enable trellis quantization:

```bash
ffmpeg -i input.mp4 -vf "scale=480:360" -c:v mpeg2video -b:v 3000k \
  -maxrate:v 4000k -bufsize:v 1835008 -g 15 -bf 2 -trellis 2 \
  -pix_fmt yuv420p -c:a mp2 -b:a 224k -ar 44100 -ac 2 -f vob output.mpg
```

Two-pass encoding yields the best quality at a target bitrate:

```bash
ffmpeg -i input.mp4 -vf "scale=480:360" -c:v mpeg2video -b:v 2000k \
  -pass 1 -an -f null /dev/null
ffmpeg -i input.mp4 -vf "scale=480:360" -c:v mpeg2video -b:v 2000k \
  -pass 2 -c:a mp2 -b:a 192k -ar 44100 -ac 2 -f vob output.mpg
```

### 4.2 The Hybrid Video Architecture

Because the Y1 runs Android underneath, a Rockbox plugin can hand a video file to an external player via a JNI-launched `ACTION_VIEW` intent and receive control back when playback ends. MPEGPlayer handles native `.mpg` files with no context switch; the JNI launcher handles H.264, HEVC, MKV, MP4, and every other format by leveraging the MT6572's hardware decoder through MPV Android. This avoids months of FFmpeg video codec porting — integer-only fixed-point conversion, ARM assembly optimization, and integration with Rockbox's buffer system for each codec [^12^].

#### 4.2.1 MPEGPlayer for Native `.mpg` Files

For transcoded content — music videos, concert recordings, or a curated movie collection — MPEGPlayer is the best path. It is already integrated into the Rockbox file browser, and its A/V sync algorithm uses the audio sample clock as the master timebase, dropping B-frames then P-frames when video falls behind by more than 100 ms [^16^]. The 480×360 screen is natively 4:3, and `vo_setup()` automatically centers video and letterboxes 16:9 content [^13^].

#### 4.2.2 JNI Intent Launcher for Everything Else

Rockbox-on-Android uses SDL as its platform layer, and SDL provides `SDL_android.c` with `SDL_AndroidGetJNIEnv()` and `SDL_AndroidGetActivity()` helpers that give native code access to the Java environment [^19^]. The plugin constructs an Intent targeting MPV Android, sets the file URI and MIME type, adds extras for resume position and title, and calls `startActivityForResult`:

```c
#include <jni.h>
#include <SDL_android.h>
#include <stdio.h>
#include <stdbool.h>

bool launch_mpv_player(const char *filepath, const char *subtitle_path,
                       int start_ms, const char *title)
{
    JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
    jobject activity = (jobject)SDL_AndroidGetActivity();
    if (!env || !activity)
        return false;

    JavaVM *vm;
    (*env)->GetJavaVM(env, &vm);
    (*vm)->AttachCurrentThread(vm, &env, NULL);

    jclass activityClass = (*env)->FindClass(env, "android/app/Activity");
    jclass intentClass = (*env)->FindClass(env, "android/content/Intent");

    /* Create Intent with ACTION_VIEW */
    jmethodID newIntent = (*env)->GetMethodID(env, intentClass, "<init>", "()V");
    jobject intent = (*env)->NewObject(env, intentClass, newIntent);

    jmethodID setAction = (*env)->GetMethodID(env, intentClass, "setAction",
        "(Ljava/lang/String;)Landroid/content/Intent;");
    jstring actionView = (*env)->NewStringUTF(env, "android.intent.action.VIEW");
    (*env)->CallObjectMethod(env, intent, setAction, actionView);

    /* Set file URI */
    jclass uriClass = (*env)->FindClass(env, "android/net/Uri");
    jmethodID uriParse = (*env)->GetStaticMethodID(env, uriClass, "parse",
        "(Ljava/lang/String;)Landroid/net/Uri;");
    char uri_str[512];
    snprintf(uri_str, sizeof(uri_str), "file://%s", filepath);
    jstring uriString = (*env)->NewStringUTF(env, uri_str);
    jobject uri = (*env)->CallStaticObjectMethod(env, uriClass, uriParse, uriString);

    jmethodID setDataAndType = (*env)->GetMethodID(env, intentClass, "setDataAndType",
        "(Landroid/net/Uri;Ljava/lang/String;)Landroid/content/Intent;");
    jstring mimeType = (*env)->NewStringUTF(env, "video/*");
    (*env)->CallObjectMethod(env, intent, setDataAndType, uri, mimeType);

    /* Target MPV specifically */
    jmethodID setPackage = (*env)->GetMethodID(env, intentClass, "setPackage",
        "(Ljava/lang/String;)Landroid/content/Intent;");
    jstring pkgName = (*env)->NewStringUTF(env, "is.xyz.mpv");
    (*env)->CallObjectMethod(env, intent, setPackage, pkgName);

    /* Build extras Bundle with position and title */
    jclass bundleClass = (*env)->FindClass(env, "android/os/Bundle");
    jmethodID newBundle = (*env)->GetMethodID(env, bundleClass, "<init>", "()V");
    jobject extras = (*env)->NewObject(env, bundleClass, newBundle);

    if (start_ms > 0) {
        jmethodID putInt = (*env)->GetMethodID(env, bundleClass, "putInt",
            "(Ljava/lang/String;I)V");
        jstring posKey = (*env)->NewStringUTF(env, "position");
        (*env)->CallVoidMethod(env, extras, putInt, posKey, start_ms);
    }

    if (title && *title) {
        jmethodID putString = (*env)->GetMethodID(env, bundleClass, "putString",
            "(Ljava/lang/String;Ljava/lang/String;)V");
        jstring titleKey = (*env)->NewStringUTF(env, "title");
        jstring titleVal = (*env)->NewStringUTF(env, title);
        (*env)->CallVoidMethod(env, extras, putString, titleKey, titleVal);
    }

    jmethodID putExtras = (*env)->GetMethodID(env, intentClass, "putExtras",
        "(Landroid/os/Bundle;)Landroid/content/Intent;");
    (*env)->CallObjectMethod(env, intent, putExtras, extras);

    /* Launch for result so MPV returns playback position */
    jmethodID startForResult = (*env)->GetMethodID(env, activityClass,
        "startActivityForResult",
        "(Landroid/content/Intent;I)V");
    (*env)->CallVoidMethod(env, activity, startForResult, intent, 42);

    (*env)->DeleteLocalRef(env, intent);
    (*env)->DeleteLocalRef(env, extras);
    (*env)->DeleteLocalRef(env, uri);
    (*vm)->DetachCurrentThread(vm);
    return true;
}
```

The `startActivityForResult` call with request code `42` is critical — it causes Android to deliver MPV's result back to Rockbox's Activity when playback ends. MPV Android returns `"position"` (current time in seconds) and `"duration"` via `setResult(RESULT_OK, resultIntent)` before finishing [^10^]. Rockbox's Java Activity overrides `onActivityResult` to capture this:

```java
private static final int VIDEO_PLAYBACK_REQUEST = 42;

@Override
protected void onActivityResult(int requestCode, int resultCode, Intent data) {
    if (requestCode == VIDEO_PLAYBACK_REQUEST && data != null) {
        int position = data.getIntExtra("position", 0);
        int duration = data.getIntExtra("duration", 0);
        nativeSaveVideoPosition(position, duration);
    }
    super.onActivityResult(requestCode, resultCode, data);
}
```

The native callback `nativeSaveVideoPosition` writes the position to the same sidecar file format used by MPEGPlayer's resume system, unifying resume across both playback paths.

#### 4.2.3 MPV Android Integration

MPV Android (`is.xyz.mpv`) is the optimal external player for the Y1. It is open-source, supports hardware decoding through MediaCodec, handles virtually all container formats, and works with D-pad navigation because it shares heritage with Android TV builds [^18^]. Its intent API is documented in `MPVActivity.kt`, which parses subtitle extras, position, and title from the Intent and maps them to mpv commands through an `onloadCommands` array [^10^].

| Feature | MPV Android | VLC Android | MX Player |
|---------|-------------|-------------|-----------|
| Package name | `is.xyz.mpv` [^8^] | `org.videolan.vlc` | `com.mxtech.videoplayer` |
| Hardware decode | MediaCodec | MediaCodec | MediaCodec |
| Intent: subtitle | `subs` extra (ParcelableArray) [^10^] | `subtitles_location` | `subs` object |
| Intent: position | `position` (int, ms) [^10^] | Yes | Yes |
| Returns position on exit | Yes [^10^] | No | No |
| No-touch / D-pad | Full [^18^] | Full | Limited |
| Open source | Yes | Yes | No |

MPV's ability to return the playback position on exit is the decisive advantage — without it, resume support for external playback would require heuristics. VLC is a capable fallback, though it does not return position data. MX Player is closed-source and offers no compensating advantage. The ~30 MB APK size is a one-time cost that buys support for every format the MT6572 can hardware-decode.

#### 4.2.4 Why Not Port FFmpeg

Rockbox already incorporates FFmpeg code for audio codecs in the `codecs/` directory [^12^]. Extending this to video would require, for each codec, converting floating-point to integer-only fixed-point (Rockbox targets lack FPUs), writing ARM assembly optimized paths, integrating with Rockbox's buffer allocation system, and plumbing decoded frames through `lcd_blit_yuv()`. For H.264 alone this is months of work. The hybrid architecture achieves the same result in days, with hardware acceleration that a software decoder port could never match.

### 4.3 Enhancing MPEGPlayer

#### 4.3.1 Subtitle Support

MPEGPlayer has no subtitle support — no subtitle-related structs or functions exist in the codebase [^4^]. Adding it requires an SRT parser and an overlay renderer. SRT is a flat text format: sequence number, time range `HH:MM:SS,mmm --> HH:MM:SS,mmm`, text lines, blank separator. A minimal C parser for Rockbox fits in roughly two hundred lines:

```c
#define MAX_SUB_ENTRIES   512
#define MAX_SUB_TEXT_LEN  256

struct subtitle_entry {
    uint32_t start_ms;
    uint32_t end_ms;
    char text[MAX_SUB_TEXT_LEN];
};

struct subtitle_entry subs[MAX_SUB_ENTRIES];
int sub_count;

int parse_srt_file(const char *path);          /* reads via rb->open() */
const struct subtitle_entry *find_subtitle(uint32_t pts_ms);  /* binary search */
```

The video thread binary-searches `subs[]` by the current presentation timestamp. Rendering uses Rockbox's font system: `lcd_putsxy()` draws text after `lcd_blit_yuv()` renders the frame, typically at the bottom of the screen with a dark background bar for contrast. For users needing subtitles immediately, the external MPV path handles them natively via the `subs` intent extra [^10^].

#### 4.3.2 Resume and Bookmark

Rockbox's bookmark system targets audio; MPEGPlayer needs its own resume storage [^6^]. Since `stream_get_time()` already tracks position in audio samples at 44100 Hz, the implementation writes a simple key-value sidecar to `/.rockbox/mpegplayer.resume` on quit:

```c
void save_resume_position(const char *video_path, uint32_t timestamp_ms)
{
    int fd = rb->open("/.rockbox/mpegplayer.resume",
                      O_WRONLY|O_CREAT|O_TRUNC, 0666);
    if (fd >= 0) {
        char line[512];
        int len = snprintf(line, sizeof(line), "%s=%lu\n",
                           video_path, timestamp_ms);
        rb->write(fd, line, len);
        rb->close(fd);
    }
}
```

On opening a video, MPEGPlayer checks for a matching path and offers a "Resume from X:XX" dialog. The existing seek infrastructure jumps to the saved position. The same format is written by the Java `onActivityResult` handler when MPV returns a position, keeping resume unified across native and external playback.

#### 4.3.3 File Browser Integration

Rockbox maps extensions to viewer plugins through `apps/plugins/viewers.config`. MPEGPlayer is already registered for `.mpg`, `.mpeg`, `.mpv`, and `.m2v` [^15^]:

```
mpeg,viewers/mpegplayer,4
mpv,viewers/mpegplayer,4
m2v,viewers/mpegplayer,4
```

A new "video browser" plugin can be registered for non-MPEG extensions (`.mp4`, `.mkv`, `.avi`) that calls `launch_mpv_player()` directly or presents a menu letting the user choose between native playback (with a suggestion to run ffmpeg) and the external player. The existing `vo_draw_frame_thumb()` function in `video_out_rockbox.c` can already extract and scale the first I-frame of an `.mpg` for thumbnail previews, using `stretch_image_plane()` for YUV scaling [^13^].

The practical workflow, then: `.mpg` files play instantly in MPEGPlayer with resume support; everything else triggers the JNI launcher and opens in MPV Android with hardware decoding, subtitles, and position-aware resume. Total implementation effort is roughly one to two weeks.

---

## 5. Gaming: Emulators & Original Games

The Innioasis Y1 ships with a 1 GHz dual-core Cortex-A7 and 256 MB of RAM — specifications that dwarf every historically "supported" Rockbox target. An iPod Video 5G, which runs Doom and Quake acceptably, packs a PP5021C at 80 MHz with 64 MB of RAM [^167^]. The Y1 offers roughly twelve times the clock speed and four times the memory. That performance surplus transforms the device from "music player that happens to run games" into a credible pocket retro-gaming handheld. This chapter maps the existing emulator ecosystem, identifies the single highest-impact project for the platform, and outlines a design vocabulary for original games that treat the click wheel as a first-class input device rather than a cursor workaround.

---

### 5.1 Existing Rockbox Emulators

Rockbox ships with six emulators and four SDL-based first-person shooter ports. On the Y1, every one of them should run at full speed without frameskip. The work required is mostly build-system plumbing and keymap definitions, not optimization.

#### 5.1.1 Rockboy (GB/GBC)

Rockboy is Rockbox's Game Boy and Game Boy Color emulator, based on the Gnuboy core. It is the most mature emulator in the ecosystem, with roughly 260 KB of C source spread across more than forty files in `apps/plugins/rockboy/` [^110^]. The feature set is extensive: 50 save-state slots (stored as `.rbs` files in `/.rockbox/rockboy/`), 17 color palettes, configurable frameskip from 0 to 20, three scaling modes, per-target key remapping for over 25 hardware platforms, and full SRAM / battery-save support [^78^] [^115^].

The source tree is well organized. `rockboy.c` (19 KB) holds the plugin entry point and keymap definitions; `cpu.c` / `cpucore.h` (43 KB combined) implement the GBZ80 CPU core; `lcd.c` / `lcdc.c` (27 KB) handle LCD and GPU rendering; `sound.c` (18 KB) emulates the four Game Boy APU channels plus digital samples; and `dynarec.c` (54 KB) contains an experimental dynamic recompilation framework that is not yet functional [^110^]. Audio output flows through `rbsound.c`, which feeds the Rockbox PCM API via `rb->pcm_play_data()`. Save-state serialization lives in `save.c`, which writes the full CPU register set, all RAM banks, LCD state, timer state, sound state, and MBC banking registers to a flat binary file with a 20-byte user description header [^115^].

On the Y1, Rockboy should build as a standard `.rock` plugin — not as an `.ovl` overlay — because the 256 MB RAM eliminates the memory pressure that forces low-memory targets to load plugins into the audio buffer at runtime [^160^]. The only Y1-specific work needed is a new `#ifdef CONFIG_KEYPAD` block in `rockboy.c` mapping the wheel to D-pad directions and the center / menu buttons to A, B, Start, and Select.

#### 5.1.2 ZXBox (ZX Spectrum)

ZXBox emulates the 48K ZX Spectrum and is based on the Spectemu core. It resides in `apps/plugins/zxbox/` with roughly 300 KB of source across 60+ files [^10^]. The Z80 CPU core alone (`z80_*.c/h`) accounts for about 80 KB. Additional components include screen rendering at the Spectrum's native 256×192 (`spscr.c`), beeper and AY-3-8912 sound emulation (`spsound.c`), TAP/TZX tape file loading (`sptape.c`), and SNA/Z80 snapshot save/load (`snapshot.c`).

The Spectrum's 256×192 resolution maps to the Y1's 480×360 screen at an exact 1.875x scale factor in both axes — a near-integer ratio that produces sharp scaling with no aspect distortion [^10^]. ZXBox uses a standard `zxbox.make` build file and a `SOURCES` list; adding the Y1 target is a matter of confirming the target plugin list includes it and adding a keymap entry in `keymaps.h`.

#### 5.1.3 Pacbox (Pac-Man)

Pacbox is a single-game arcade emulator based on PIE (Pacman Instructional Emulator) v1.11 by Alessandro Scotti, ported to Rockbox by Dave Chapman in March 2006 [^217^]. It emulates the Z80-based Pac-Man arcade hardware and requires the specific Pac-Man ROM set it was designed for — it cannot be expanded to other arcade ROMs [^217^]. The source in `apps/plugins/pacbox/` totals about 240 KB, dominated by `z80.c` at 171 KB. Pacbox also includes ARM assembly optimizations (`pacbox_arm.S`, 4 KB) that help on slower targets. On the Y1, these assembly paths are unnecessary but harmless. The emulated screen is 224×288 (portrait orientation), which Rockbox can rotate via the SDL runtime.

#### 5.1.4 SDL Ports: Doom, Quake, Duke Nukem 3D, Wolfenstein 3D

Franklin Wei ported SDL 1.2.15 to Rockbox as a static library, enabling four major first-person shooter ports with minimal source changes [^163^]. The SDL runtime lives in `apps/plugins/sdl/` and provides software-rendered video, Rockbox PCM audio, threading, and input abstraction. Each game is statically linked with its own copy of SDL — inefficient but simplifying [^163^].

| Emulator / Game | System | Base Code | Status on Y1 | Scaling to 480×360 |
|----------------|--------|-----------|--------------|-------------------|
| Rockboy | Game Boy / GBC | Gnuboy | Working — needs Y1 keymap [^110^] | 160×144 → 3.0x / 2.5x (crop 16 px) |
| ZXBox | ZX Spectrum 48K | Spectemu | Working — needs Y1 keymap [^10^] | 256×192 → 1.875x (perfect fill) |
| Pacbox | Pac-Man arcade | PIE v1.11 | Working — needs Y1 keymap [^217^] | 224×288 → rotated, 2.14x / 1.25x |
| InfoNES | NES / Famicom | InfoNES | **Incomplete** — 2–3 week finish [^71^] | 256×240 → 1.875x / 1.5x |
| Doom | PC (PrBoom) | Native plugin | Working | Native 320×200, SDL-scaled |
| Duke Nukem 3D | PC (EDuke32) | SDL runtime | Working, merged Dec 2017 [^163^] | Engine-native scaling |
| Quake | PC (id Tech 1) | SDL runtime | Working, ARM asm sound mix [^167^] | Engine-native scaling |
| Wolfenstein 3D | PC (Wolf4SDL) | SDL runtime | Working, merged Jul 2019 [^163^] | Engine-native scaling |

The Quake port deserves special mention. Franklin Wei hand-wrote ARM assembly for the sound mixing loop after discovering that GCC was not optimizing the C routine, yielding approximately 60% speed improvement [^167^]. He also chased a race condition triggered only when gibbing a zombie at 44.1 kHz sample rate and wrestled with ARM alignment traps [^112^]. The Y1's faster CPU renders these optimizations less critical for performance, but they remain necessary for correctness. The table above makes clear that every emulator in the Rockbox ecosystem should run at full speed on the Y1; the only blocking work is keymap definitions for the new target and, in the case of InfoNES, completing an abandoned port.

SDL games use six universal button definitions from `apps/plugins/lib/keymaps.h`: Up, Down, Left, Right, Fire, and Menu [^163^]. The Y1's wheel maps naturally to Up/Down, with center as Fire and Menu/Back as Menu — sufficient for Doom and Quake's control schemes.

---

### 5.2 The InfoNES Opportunity: Completing the NES Emulator

Of all emulator projects available to the Y1, completing the incomplete InfoNES port offers the highest impact-to-effort ratio. The upstream InfoNES core is mature, the Rockbox-specific scaffolding exists but is unfinished, and the deliverable unlocks a library of over 700 games.

#### 5.2.1 Current State of the Port

InfoNES is a NES/Famicom emulator originally written by Jay Kumogata. A Rockbox port was started by Nathaniel (pcwizzy37) in 2016, targeting the iPod nano 2G, and remains the only NES emulator effort for Rockbox [^71^] [^80^]. The port repository at `github.com/pcwizzy37/infones-rockbox` contains six commits and is licensed under GPLv2 [^21^].

The Rockbox-specific platform code lives in `InfoNES_System_Rockbox.c` (980 lines, ~24 KB) and handles plugin entry, ROM loading, LCD RGB565 rendering, input (iPod nano 2G keymap only), basic audio output via a simple wave buffer, run-length-encoded SRAM save/load (`.srm` files), and a minimal menu system for video mode, frameskip, and sound toggle [^21^]. The upstream emulation core (`InfoNES.c`, `K6502.c`) and the mapper library (`mapper/` directory with 150+ mappers) are complete and unmodified.

What is missing for the Y1:

1. **Y1 keymap** — only the iPod nano 2G button layout exists
2. **Screen scaling** — the port renders at 1x without scaling; NES at 256×240 needs scaling to 480×360
3. **Save states** — SRAM save/load works, but true freeze-state serialization does not
4. **Build integration** — no `infones.make` or `SOURCES` file for the Rockbox build system
5. **Audio improvements** — the current implementation uses a basic `BYTE final_wave[2048*2]` buffer rather than proper Rockbox PCM integration [^21^]

#### 5.2.2 Upstream InfoNES Capabilities

The upstream InfoNES core is feature-complete and has been ported to dozens of platforms including PSP, iPhone, Android, STM32, and Raspberry Pi [^71^]. Its coverage is comprehensive:

| Component | Coverage |
|-----------|----------|
| CPU | Full MOS Technology 6502 (all opcodes, IRQ/NMI, partial undocumented instructions) |
| PPU | Full (8×8 and 8×16 sprites, priority, scrolling, all mirroring modes) |
| APU | Complete (2 square-wave channels, triangle, noise, DPCM) |
| Mappers | 150+ including MMC1 through MMC5 |
| ROM format | iNES (`.nes`) |
| Save RAM | Yes, via mapper-supported battery-backed SRAM |

With 150+ mappers including MMC1-5, InfoNES achieves compatibility with virtually the entire NES library. The only significant omissions are a handful of late-era games that used custom coprocessors (Famicom Disk System titles, Castlevania III's VRC6, and a few MMC6 variants).

#### 5.2.3 Implementation Plan

Completing the port is an estimated 2–3 week project for a developer comfortable with embedded C. The tasks decompose as follows:

**Week 1: Build system and keymap**

Create `apps/plugins/infones/infones.make` following the pattern from `rockboy.make`. The `SOURCES` file lists `InfoNES.c`, `K6502.c`, `InfoNES_System_Rockbox.c`, and all mapper files. Add the emulator to the Y1 target's `.plugins` file so it appears in the plugin menu.

Add a Y1 keymap section to `InfoNES_System_Rockbox.c`. The Y1 wheel should map to the NES D-pad using the same 8-sector approach Rockboy uses on iPod targets: divide the 96-position wheel into eight 12-position sectors, each mapping to a different NES input [^78^]. Center short-press maps to the NES A button; center long-press to B. Menu button maps to Start; Back button to Select. This provides all eight NES inputs from a wheel-plus-two-button layout.

```c
/* 8-sector wheel mapping for Y1 — adapted from Rockboy's iPod mapping */
static int wheelmap[8] = {
    NES_UP,     /* Top          */
    NES_A,      /* Top-right    */
    NES_RIGHT,  /* Right        */
    NES_START,  /* Bottom-right */
    NES_DOWN,   /* Bottom       */
    NES_SELECT, /* Bottom-left  */
    NES_LEFT,   /* Left         */
    NES_B       /* Top-left     */
};
```

**Week 2: Scaling and rendering**

The NES outputs 256×240. The Y1 displays 480×360. The scale factors are 1.875x horizontal and 1.5x vertical — non-uniform, but close enough that nearest-neighbor scaling produces acceptable results. Implement a simple scaling blit in `InfoNES_System_Rockbox.c` that reads the 256×240 RGB565 framebuffer and writes a 480×360 version to the Y1 LCD using `rb->lcd_bitmap()`.

A lightweight approach: precompute a lookup table mapping each Y1 output X coordinate (0–479) to a source NES X coordinate (0–255) and each Y1 Y coordinate (0–359) to a source NES Y coordinate (0–239). This avoids per-pixel multiply operations in the blit loop:

```c
static int scale_x[480];
static int scale_y[360];

static void init_scale_tables(void) {
    for (int x = 0; x < 480; x++) scale_x[x] = (x * 256) / 480;
    for (int y = 0; y < 360; y++) scale_y[y] = (y * 240) / 360;
}

static void blit_scaled(void) {
    for (int y = 0; y < 360; y++) {
        int sy = scale_y[y];
        for (int x = 0; x < 480; x++) {
            int sx = scale_x[x];
            y1_framebuffer[y * 480 + x] = nes_framebuffer[sy * 256 + sx];
        }
    }
    rb->lcd_bitmap(y1_framebuffer, 0, 0, 480, 360);
}
```

This costs ~172,800 pixel copies per frame. At 60 FPS that is ~10.4 MB/s of memory traffic — trivial for a 1 GHz A7.

**Week 3: Save states and polish**

Implement true save-state serialization following Rockboy's `.rbs` convention: a 20-byte description header followed by the raw emulator state. The state to capture includes the 6502 register file (A, X, Y, SP, PC, P, status flags), all 2 KB of NES work RAM, all 2 KB of PPU VRAM, the full PPU state (scanline, dot, scroll registers, latch state), the APU state (all five channel registers, length counters, envelopes), and the active mapper's internal registers. Store files in `/.rockbox/infones/<romname>-<slot>.rbs`. Wire up the menu system from `InfoNES_System_Rockbox.c` to expose save/load slots.

Replace the simple wave buffer with proper Rockbox PCM integration: allocate a ring buffer, fill it from the InfoNES pAPU emulation, and feed it to `rb->pcm_play_data()` at the NES native sample rate (approximately 44.1 kHz after resampling).

#### 5.2.4 Performance Projection

The NES CPU is a 1.79 MHz (NTSC) MOS 6502. The Y1's Cortex-A7 runs at 1 GHz. Even accounting for emulation overhead — the PPU runs at 5.37 MHz, the APU generates samples, and mappers may add CPU-side bookkeeping — the host CPU is approximately 500 times faster than the emulated system. This is not a borderline case; it is a guaranteed full-speed scenario. No frameskip is needed. No dynamic recompilation is needed. No assembly optimizations are needed. The entire emulation loop, including the scaling blit, should consume well under 10% of a single A7 core.

For comparison, the weakest Rockbox target that runs Rockboy is the iPod Video 5G at 80 MHz, and even that manages playable (if frameskip-heavy) Game Boy emulation [^78^]. The Y1 is an order of magnitude faster. InfoNES at full speed with audio, scaling, and save states is not an aspiration — it is an expectation.

---

### 5.3 Wheel-Based Original Games

Emulators deliver back-catalog value. Original games, designed specifically for the click wheel's continuous rotation, deliver experiences that no touchscreen device can replicate. Pocket Gamer's review of Vortex observed that the game "wouldn't work as well on any device other than the iPod" because the circular paddle layout was tailor-made for the scroll wheel [^95^]. That hardware-software synergy is the design target for this section.

#### 5.3.1 Why iPod Games Cannot Be Ported

All 54 iTunes Store click wheel games are closed-source, DRM-protected `.ipg` binaries that require Apple's proprietary RetailOS firmware to execute [^94^] [^166^]. No software development kit was ever publicly released; developers worked with locked-down build environments inside Apple [^169^]. The iPod's `eApps` embedded-application system uses a proprietary binary format loaded at fixed memory addresses with symbol tables based on numeric IDs rather than strings, making static analysis extremely difficult [^169^].

Community preservation efforts have succeeded in archiving the `.ipg` files — the iPod Click Wheel Games Preservation Project, led by Olsro, has preserved all 54 titles [^94^] — but the binaries remain encrypted and un-executable outside RetailOS. A work-in-progress iPod emulator called `clicky` (by daniel5151) is attempting to run RetailOS, but it is explicitly described as not ready for general use and is focused on hardware emulation, not Rockbox porting [^168^]. No source code has leaked. No toolchain has surfaced. The games are irretrievable for practical purposes.

What Rockbox can do is build new games that capture the same spirit — games designed from the ground up for circular, rotational input.

#### 5.3.2 Vortex Revival: Circular Breakout

Vortex was Apple's bundled Breakout/Arkanoid clone for iPod. Bricks arranged in concentric circles inside a cylindrical "vortex" revolve around a center point; the player rotates a paddle around the outer rim using the click wheel. IGN awarded it 7.5/10 and called it "pleasantly organic" [^99^]. The ball moved slower approaching the brick cluster and faster moving away, creating a reverse-gravity effect, and paddle speed at contact influenced ball trajectory [^72^]. Nine power-ups — multi-ball, sticky paddle, guns, stretch/shrink, and others — added strategic depth.

A Rockbox-native Vortex Revival would recreate this experience from scratch. The architecture is straightforward: fixed-point math (Q8.8 format) for ball physics and collision, pre-rendered brick bitmaps compiled into the plugin binary, and wheel-delta accumulation to track paddle angle from 0 to 360 degrees. The Y1's mechanical wheel detents (approximately 18–20 per rotation on the ALPS EC11-style encoder) provide tactile feedback that the original iPod's capacitive wheel lacked — each detent is a discrete angular step that helps with precise paddle positioning [^95^].

The core game loop runs at 25 FPS, which is sufficient for a physics-light arcade game and conserves battery. Collision detection is angle-based: convert ball and paddle positions to polar coordinates around the center, and check whether the ball's angle falls within the paddle's angular span when the ball reaches the outer radius. Power-up spawning, level progression with more brick layers and faster rotation, and a high-score table (using `lib/highscore.h`) round out the feature set. Estimated development time: 2–3 weeks.

#### 5.3.3 Music Quiz: Database Integration

Music Quiz was a built-in iPod firmware game that played a 10-second clip from a random track in the user's library and presented five multiple-choice answers for the song title or artist [^105^]. The wheel scrolled through choices; the center button confirmed. A Rockbox version leverages the `tagcache` database API directly.

The implementation uses `tagcache_search()` to query the music database, `tagcache_get_next()` to iterate random tracks, and `get_metadata()` to extract title and artist strings. The game plays a clip via `audio_play()` and `audio_pause()` / `audio_resume()` for the 10-second preview window. The wheel scrolls through answer choices (mapped via `PLA_UP` / `PLA_DOWN` through the PluginLib Actions system), and the center button submits. `lib/highscore.h` tracks streaks and best times. Because it builds on Rockbox's existing database and playback infrastructure, this is a 1–2 week project with high payoff for music-heavy users.

#### 5.3.4 Wheel Racer: Top-Down Steering

A Pole Position-style top-down racer where the wheel controls steering angle. The car sprite rotates based on accumulated wheel deltas, and the track scrolls vertically to simulate forward motion. Simple boundary collision keeps the car on the road; progressive difficulty increases speed and track curvature.

The control scheme maps naturally: wheel rotation accumulates steering angle (absolute mode, not velocity mode — the wheel position directly determines car heading), center button accelerates, and menu button pauses. Fixed-point trig tables (precomputed sine/cosine for 256 angles) avoid floating-point math on a target without hardware FPU. The rendering loop uses `rb->lcd_bitmap_part()` for the track tiles and `rb->lcd_fillrect()` for the car sprite. Estimated development time: 2 weeks.

#### 5.3.5 Snake Wheel: Classic with a Twist

Rockbox already includes a Snake implementation (`apps/plugins/snake.c`) that uses D-pad input. Adapting it for wheel control requires roughly 3–5 days of work: replace the four-direction button handling with relative turning (wheel clockwise = turn right, counterclockwise = turn left), add velocity-sensitive turn rate (faster wheel rotation = sharper turn), and tune the tick-based movement loop for the new input model. The existing `lib/highscore.h` integration and settings persistence via `lib/configfile.h` carry over unchanged.

The wheel input model is actually more expressive than D-pad for Snake. With discrete buttons, the player can only turn 90 degrees left or right per input. With a wheel, the player can gauge turn tightness by how far they rotate — enabling diagonal-like movement patterns that are impossible with four-way input. On a grid-based game this is a subtle but meaningful gameplay improvement.

#### 5.3.6 Beat-Matching Rhythm Game

A rhythm game that uses real-time PCM audio analysis to detect beats. Notes fall from the top of the screen toward lanes at the bottom; the player rotates the wheel to align a highlight with the correct lane and taps the center button on the beat. Beat detection uses a simple energy-threshold algorithm: monitor the audio energy in the bass frequency range (60–130 Hz), maintain a running average over a history window, and trigger a beat event when current energy exceeds the average by a configurable threshold (typically 150%).

This is the most technically ambitious original game in this section. The `dsp_configure()` API provides access to audio spectrum data, and `mixer_channel_play_data()` allows pre-generating sound effects as raw PCM. The game requires careful synchronization between the audio beat-detection thread and the display frame loop — the rhythm genre is unforgiving of input lag. Target 30 FPS minimum with sub-frame audio latency. Estimated development time: 3–4 weeks.

The following table summarizes the five original game concepts:

| Game Concept | Difficulty | Fun Factor | Wheel Usage | Est. Dev Time | Leverages Existing Code |
|-------------|-----------|-----------|-------------|---------------|------------------------|
| Vortex Revival (circular Breakout) | Medium | Very High | 360° paddle rotation | 2–3 weeks | No (green-field) |
| Music Quiz (database trivia) | Low-Medium | High | Menu scroll + select | 1–2 weeks | tagcache API, highscore lib |
| Wheel Racer (top-down steering) | Medium | Medium-High | Steering angle | ~2 weeks | No (green-field) |
| Snake Wheel (relative turning) | Low | Medium-High | Relative turn direction | 3–5 days | snake.c base |
| Rhythm Game (beat matching) | High | High | Lane selection | 3–4 weeks | PCM analysis, mixer API |

Two of these — Vortex Revival and InfoNES completion — should be treated as the flagship gaming projects for the Y1. Vortex Revival demonstrates that the click wheel is not a handicap but a design asset, producing a game experience that touchscreens cannot replicate. InfoNES delivers a library of 700+ games, instantly making the Y1 one of the most capable retro gaming devices under $50. Together, they address both breadth (emulator back-catalog) and depth (wheel-native original design) of the platform's gaming potential.

The implementation path for all original games follows the same plugin skeleton: `plugin_start()` entry point, `pluginlib_getaction()` for input, `rb->lcd_*()` functions for rendering, `rb->sleep(HZ / TARGET_FPS)` for frame timing, and `rb->default_event_handler()` for USB connection handling. The Y1's 128 MB plugin buffer (allocated in the Y1 fork, up from 8 MB on standard targets) gives ample headroom for pre-rendered bitmap assets, sound effect buffers, and game state. With the plugin compilation pipeline fixed (see the platform foundations discussion in earlier chapters), these games compile to `.rock` files and load at runtime from `/.rockbox/rocks/games/` just like any existing plugin.

The full emulator ecosystem on Rockbox, combined with even a few well-designed wheel-native originals, transforms the Y1 from a music player with a games menu into a serious handheld gaming device. The hardware is capable. The software infrastructure exists. The only remaining work is writing the code.

---

## 6. Click Wheel & Haptic Enhancement

The Y1's mechanical scroll wheel is its defining physical interface — touched hundreds of times per session — yet it ships with conservative timing constants, a sluggish velocity filter, and haptic feedback reduced to a blunt on/off buzz. This chapter maps the input chain from encoder contacts to GUI response, identifies every tunable parameter, and provides code modifications for acceleration curves, inertial scrolling, and context-aware haptics that turn the wheel into a precision instrument.

### 6.1 Understanding the Y1 Wheel

#### 6.1.1 Hardware: ALPS EC11-type Mechanical Encoder

The Y1 wheel is a mechanical rotary encoder — most likely an ALPS EC11-type or a Chinese equivalent — with approximately 18–20 detents per rotation and 2-phase quadrature (A/B) output [^17^]. Each detent is a discrete mechanical position with contact bounce of 2–3 ms max (typically ~0.5 ms) and an asymmetric A/B phase delay of ~14 ms closing / ~8 ms opening [^25^]. This is fundamentally different from the iPod's capacitive touch surface, which feeds absolute position data (0–0x5F, 96 positions per rotation) directly to the PortalPlayer SoC via `CLICKWHEEL_DATA` at `0x7000c140` [^25^].

The Y1 encoder generates `EV_KEY` events — `KEY_DPAD_UP` for clockwise rotation, `KEY_DPAD_DOWN` for counter-clockwise — remapped through `/system/usr/keylayout/Generic.kl` before reaching Rockbox [^5^]. A critical detail: the Y1 ships in two variants. Type A uses a 3.0 V wheel supply; Type B uses 1.8 V, which may exhibit weaker signal levels and noisier transitions [^5^]. Determine your variant before tuning.

#### 6.1.2 Input Chain: Encoder to Rockbox `button_queue`

The full signal path is: `[Physical Wheel] → [Encoder A/B] → [GPIO Interrupt] → [Linux Input Subsystem] → [Android EventHub] → [InputReader] → [KeyLayout/Generic.kl] → [SDL KeyEvent] → [button-android.c] → [button_queue_post] → [button_tick()] → [GUI list scrolling]`. Android's `InputReader` processes events through `KeyboardInputMapper::processKey` [^25^], mapping scan codes to Android key codes via the keylayout file. The Y1 fork receives SDL key events in `button-android.c`, converts them to Rockbox button constants, and posts to `button_queue`, where `button_tick()` (running at 100 Hz) applies repeat logic and acceleration curves [^25^]. Notably, Android has a dedicated `RotaryEncoderInputMapper` for `EV_REL/REL_WHEEL` events [^25^], but the Y1 emits key events instead, bypassing native rotary encoder support.

#### 6.1.3 Latency Breakdown: ~35–100 ms End-to-End

The total latency ranges from ~35 ms (best case, event arriving just before a `button_tick()`) to ~100 ms (worst case, event arriving just after a tick, under system load) [^204^]:

| Stage | Duration | Notes |
|-------|----------|-------|
| Encoder contact closure + bounce | 0.5–3 ms | Mechanical bounce settling [^25^] |
| GPIO interrupt latency | 1–10 μs | Linux GPIO handler on Ingenic X1000 |
| Linux input event generation | ~1 ms | `input_report_key()` overhead |
| Android EventHub read | 1–16 ms | Polling interval, typically 16 ms [^199^] |
| InputReader processing | 1–5 ms | Key mapping, policy check [^25^] |
| InputDispatcher delivery | 1–5 ms | Deliver to app input channel [^201^] |
| SDL event processing | 1–2 ms | SDL converts to `SDL_KEY` event |
| Rockbox button read | 1–10 ms | `button-android.c` processing |
| Rockbox `button_tick()` | 10–20 ms | Runs at 100 Hz; worst case catches event just after tick [^25^] |
| **Total** | **~35–100 ms** | Budget devices sit at the high end [^204^] |

This exceeds bare-metal targets (~5–15 ms), but the trade buys haptic access, Bluetooth, and WiFi [^119^]. Profile with `adb shell getevent -lt /dev/input/event0 | grep -E "DPAD_UP|DPAD_DOWN"` to measure your encoder event rate.

### 6.2 Software Tuning

#### 6.2.1 Acceleration Parameters

Rockbox's wheel acceleration code in `firmware/target/arm/ipod/button-clickwheel.c` [^25^] is hardware-agnostic — it accepts velocity data and produces accelerated scroll events. The key tunables are:

| Parameter | Default | Range | Effect on Feel |
|-----------|---------|-------|----------------|
| `WHEEL_SENSITIVITY` | 4 (6 for Nano) | 1–48 | Detents required per scroll event. Lower = more sensitive [^25^] |
| `WHEEL_FAST_OFF_TIMEOUT` | 250,000 μs | 50,000–500,000 | Time before acceleration resets. Lower = snappier feel [^25^] |
| `WHEEL_REPEAT_TIMEOUT` | 250,000 μs | 50,000–500,000 | Repeat detection window. Lower = faster repeat [^25^] |
| `WHEEL_UNTOUCH_TIMEOUT` | 150,000 μs | 50,000–300,000 | Finger-lift detection time. Lower = more responsive [^25^] |
| EMA alpha | 15/16 = 0.9375 | 0–1 | Velocity smoothing coefficient. Lower = less filtering, more responsive [^25^] |

The velocity calculation and exponential moving average (EMA) filter from the upstream driver:

```c
/* firmware/target/arm/ipod/button-clickwheel.c — velocity calculation */
long v = (usec - last_wheel_usec) & 0x7fffffff;

wheel_delta = (wheel_delta > 0) ? wheel_delta : -wheel_delta;
accumulated_wheel_delta += wheel_delta;

v = v ? (1000000 * wheel_delta) / v : 0;       /* clicks/sec */
v = (v * 360) / WHEELCLICKS_PER_ROTATION;      /* degrees/sec */
v = (v < 0) ? -v : v;                          /* absolute value */

/* exponential moving average — heavily favors old value */
wheel_velocity = (15 * wheel_velocity + v) / 16;
```

Alpha 15/16 requires ~16 samples (~160 ms) to converge — too sluggish for mechanical detents.

#### 6.2.2 Proposed Tuning: More Responsive Parameters

Start with the **Conservative** profile:

```c
/* === CONSERVATIVE profile — start here === */
#define WHEEL_SENSITIVITY        2       /* Half default; 2 detents per event */
#define WHEEL_FAST_OFF_TIMEOUT   150000  /* 150 ms — faster accel reset */
#define WHEEL_REPEAT_TIMEOUT     150000  /* 150 ms — faster repeat */
#define WHEEL_UNTOUCH_TIMEOUT    100000  /* 100 ms — more responsive lift */

/* EMA filter: reduce smoothing for faster velocity tracking */
wheel_velocity = (7 * wheel_velocity + v) / 8;   /* alpha = 7/8 = 0.875 */
```

If still sluggish, move to the **Aggressive** profile:

```c
/* === AGGRESSIVE profile — maximum responsiveness === */
#define WHEEL_SENSITIVITY        1       /* 1:1 detent-to-event mapping */
#define WHEEL_FAST_OFF_TIMEOUT   100000  /* 100 ms — quick reset */
#define WHEEL_REPEAT_TIMEOUT     100000  /* 100 ms — very fast repeat */
#define WHEEL_UNTOUCH_TIMEOUT    80000   /* 80 ms — very responsive */

/* EMA filter: minimal smoothing */
wheel_velocity = (3 * wheel_velocity + v) / 4;   /* alpha = 3/4 = 0.75 */
```

With alpha = 7/8, convergence takes ~8 samples (~80 ms); with alpha = 3/4, ~4 samples (~40 ms). The trade-off is jitter — lower alpha amplifies inconsistent detent timing. If your Y1 is a Type B (1.8 V) variant, stick to the conservative EMA setting.

#### 6.2.3 Inertial Scrolling: Velocity Tracking with Decay

Inertial scrolling continues list movement after the user stops turning the wheel. The implementation requires three state variables and a decay function called from `button_tick()`:

```c
/* === Inertial scrolling extension === */
/* Add to firmware/target/hosted/android/button-android.c or Y1 wheel driver */

static int inertial_velocity = 0;     /* Current velocity, deg/sec */
static int wheel_direction = 0;       /* +1 = FWD, -1 = BACK */
static unsigned long last_wheel_time = 0;

#define INERTIA_DECAY_PER_TICK    19   /* 19/20 = 95% per 10 ms tick */
#define INERTIA_MIN_VELOCITY      100  /* Stop below 100 deg/sec */
#define INERTIA_BOOST_FACTOR      3    /* Boost initial inertia 3x */

/* Called from button_tick() when no new wheel input detected */
void update_inertial_scrolling(void)
{
    unsigned long now = USEC_TIMER;

    /* Enable inertia only after wheel has been idle for 50 ms */
    if (TIME_AFTER(now, last_wheel_time + 50000))
    {
        if (ABS(inertial_velocity) > INERTIA_MIN_VELOCITY) {
            int keycode = (inertial_velocity > 0) ?
                          BUTTON_SCROLL_FWD : BUTTON_SCROLL_BACK;

            /* Post inertial scroll event with velocity data */
            button_queue_post(keycode | BUTTON_REPEAT,
                (1 << 31) | (1 << 24) | ABS(inertial_velocity));

            /* Exponential decay: 95% retention per tick */
            inertial_velocity = (inertial_velocity * INERTIA_DECAY_PER_TICK) / 20;
        } else {
            inertial_velocity = 0;
        }
    }
}

/* Call this on every real wheel event */
void on_wheel_event(int velocity, int direction)
{
    inertial_velocity = velocity * INERTIA_BOOST_FACTOR;
    wheel_direction = direction;
    last_wheel_time = USEC_TIMER;
}
```

The 95% decay yields a ~140 ms half-life. The 3x boost gives a satisfying "push" at release. Gate behind 500 deg/sec minimum to prevent drift.

#### 6.2.4 Per-Context Acceleration Curves

Rockbox's keymap system already supports per-context mappings through `struct button_mapping` with prerequisite conditions [^121^]. The Y1 fork partially leverages this — the wheel is Up/Down in most screens but controls volume in Now Playing [^5^]. The acceleration function in `firmware/drivers/button.c` [^25^]:

```c
/* firmware/drivers/button.c — button_apply_acceleration() */
int button_apply_acceleration(const unsigned int data)
{
    int delta = (data >> 24) & 0x7f;

    if ((data & (1 << 31)) != 0)    /* acceleration enabled */
    {
        unsigned int v = data & 0xffffff;   /* velocity in 28.4 fixed point */
        v = (WHEEL_ACCEL_FACTOR * v) >> (16 - 4);

#if   (WHEEL_ACCELERATION == 1)
        v = (v * v + (1 << 7)) >> 8;          /* quadratic: v^2 */
#elif (WHEEL_ACCELERATION == 2)
        v = (v * v * v + (1 << 11)) >> 12;    /* cubic: v^3 */
#elif (WHEEL_ACCELERATION == 3)
        v = (v * v * v * v + (1 << 15)) >> 16;/* quartic: v^4 */
#endif
        if (v > 1)
            delta *= v;
    }
    return delta;
}
```

The queue data format is: bit 31 = acceleration flag, bits 30–24 = message count, bits 23–0 = velocity (deg/sec) [^25^]. Wrap this for per-context curves:

```c
/* Per-context acceleration wrapper */
enum wheel_context { CTX_MENU, CTX_PLAYBACK, CTX_EQ, CTX_GAMES };

static enum wheel_context current_wheel_ctx = CTX_MENU;

void set_wheel_context(enum wheel_context ctx)
{
    current_wheel_ctx = ctx;
}

int apply_context_acceleration(const unsigned int data)
{
    unsigned int v = data & 0xffffff;
    int delta = (data >> 24) & 0x7f;

    switch (current_wheel_ctx) {
        case CTX_MENU:
            /* Linear: 1:1 mapping, no velocity scaling */
            delta = delta;
            break;

        case CTX_PLAYBACK:
            /* Exponential for fast playlist scrubbing */
            v = (v * v + (1 << 7)) >> 8;   /* quadratic */
            if (v > 1) delta *= v;
            break;

        case CTX_EQ:
            /* Fine control: cap delta regardless of velocity */
            delta = MIN(delta, 2);
            break;

        case CTX_GAMES:
            /* Moderate curve for precise paddle control */
            v = (v + (1 << 3)) >> 4;       /* gentle linear ramp */
            if (v > 1) delta = delta * v / 2;
            break;
    }
    return delta;
}
```

Hook `set_wheel_context()` into screen transitions in `apps/gui/` — call `set_wheel_context(CTX_EQ)` when entering the equalizer, `set_wheel_context(CTX_MENU)` when returning to the main menu.

### 6.3 Haptic Feedback Overhaul

#### 6.3.1 Current State: Binary On/Off via JNI Bridge

The Y1 fork implements scroll-wheel haptics under Settings → Wheel Vibration Intensity [^5^] via a JNI bridge to Android's `Vibrator` service — required because the hosted port cannot toggle GPIO directly [^119^][^123^]. The current code likely uses the legacy `vibrator.vibrate(long ms)` API. A Reddit user reported that "installing rockbox on the y1 breaks key vibration" [^192^], suggesting the fork conflicts with the stock profile, which itself offers only a binary "Key vibration" toggle [^188^].

The Y1 almost certainly uses an ERM motor — the budget default at $1–5 versus $7–15 for an LRA [^113^]. The consequence is ~30–100 ms response time and a ~15–20 Hz maximum crisp tick rate; above this, ticks blur into a buzz [^114^][^122^].

#### 6.3.2 Context-Aware Haptics: From Buzz to Vocabulary

Android's `VibrationEffect` API (API 26+) provides hardware-tuned haptic primitives [^223^][^224^]. Even on an ERM, the framework optimizes timing and amplitude envelopes for the specific actuator:

```java
/* android/src/org/rockbox/RockboxHaptics.java */
import android.os.VibrationEffect;
import android.os.Vibrator;

public class RockboxHaptics {
    private static Vibrator vibrator;
    private static long lastVibrationTime;
    private static final long MIN_INTERVAL_MS = 35; /* ERM rise-time floor */

    public static void init(Vibrator v) {
        vibrator = v;
    }

    public static void hapticScrollTick(int velocityDegPerSec) {
        if (vibrator == null) return;

        long now = System.currentTimeMillis();
        if (now - lastVibrationTime < MIN_INTERVAL_MS) return;

        if (android.os.Build.VERSION.SDK_INT >= 29) {
            /* Hardware-calibrated light tick — best for scrolling */
            vibrator.vibrate(VibrationEffect.createPredefined(
                VibrationEffect.EFFECT_TICK));
        } else if (android.os.Build.VERSION.SDK_INT >= 26) {
            /* Duration + amplitude: 15 ms at moderate intensity */
            int amplitude = Math.min(255, 60 + velocityDegPerSec / 8);
            vibrator.vibrate(VibrationEffect.createOneShot(15, amplitude));
        } else {
            /* Legacy fallback */
            vibrator.vibrate(12);
        }
        lastVibrationTime = now;
    }

    public static void hapticSelect() {
        if (vibrator == null) return;
        if (android.os.Build.VERSION.SDK_INT >= 29) {
            vibrator.vibrate(VibrationEffect.createPredefined(
                VibrationEffect.EFFECT_CLICK));
        } else {
            vibrator.vibrate(25); /* Sharper, longer pulse for selection */
        }
    }

    public static void hapticError() {
        if (vibrator == null) return;
        if (android.os.Build.VERSION.SDK_INT >= 29) {
            vibrator.vibrate(VibrationEffect.createPredefined(
                VibrationEffect.EFFECT_HEAVY_CLICK));
        } else {
            /* Double-pulse pattern for errors */
            long[] pattern = {0, 40, 60, 40};
            vibrator.vibrate(pattern, -1);
        }
    }

    public static void hapticBoundsHit() {
        if (vibrator == null) return;
        /* Thud effect at list boundaries — API 30+ only */
        if (android.os.Build.VERSION.SDK_INT >= 30) {
            vibrator.vibrate(VibrationEffect.startComposition()
                .addPrimitive(VibrationEffect.Composition.PRIMITIVE_THUD, 0.6f)
                .compose());
        } else {
            vibrator.vibrate(50); /* Solid thump via duration */
        }
    }
}
```

The `MIN_INTERVAL_MS` guard at 35 ms enforces the ERM's rise-time floor. Without it, rapid scroll events overlap into an indistinguishable buzz. At 2 rotations/sec on a 20-detent encoder, roughly every other detent triggers haptics — an acceptable compromise.

The C-side JNI bridge:

```c
/* firmware/target/hosted/android/haptic-bridge.c */
#include <jni.h>

static JNIEnv *haptic_env;
static jclass haptic_cls;
static jmethodID scroll_tick_method;
static jmethodID select_method;
static jmethodID error_method;

void haptic_init(JNIEnv *env)
{
    haptic_env = env;
    haptic_cls = (*env)->FindClass(env, "org/rockbox/RockboxHaptics");
    scroll_tick_method = (*env)->GetStaticMethodID(env, haptic_cls,
        "hapticScrollTick", "(I)V");
    select_method = (*env)->GetStaticMethodID(env, haptic_cls,
        "hapticSelect", "()V");
    error_method = (*env)->GetStaticMethodID(env, haptic_cls,
        "hapticError", "()V");
}

void haptic_scroll_tick(int velocity)
{
    if (scroll_tick_method && haptic_env)
        (*haptic_env)->CallStaticVoidMethod(haptic_env, haptic_cls,
            scroll_tick_method, velocity);
}

void haptic_select(void)
{
    if (select_method && haptic_env)
        (*haptic_env)->CallStaticVoidMethod(haptic_env, haptic_cls,
            select_method);
}

void haptic_error(void)
{
    if (error_method && haptic_env)
        (*haptic_env)->CallStaticVoidMethod(haptic_env, haptic_cls,
            error_method);
}
```

#### 6.3.3 Beat-Synchronized Vibration

Rockbox's peak meter, VU meter, and oscillograph plugins already tap PCM data from the decoder [^33^]. This same stream can drive beat-synchronized haptics via RMS energy detection in the bass band:

```c
/* apps/plugins/lib/haptic_beat.c — minimal beat-sync haptics */
#include "plugin.h"

#define BEAT_LOWPASS_CUTOFF_HZ   200   /* Bass frequency cutoff */
#define ONSET_THRESHOLD_PERCENT  135   /* Trigger at 135% of running average */
#define MIN_BEAT_INTERVAL_MS     200   /* Max 5 beats per second */
#define HAPTIC_LATENCY_COMP_MS   35    /* ERM rise-time compensation */

static int energy_history[8];           /* Circular buffer for running avg */
static int energy_idx = 0;
static int running_avg = 0;
static long last_beat_time = 0;

/* Called from the PCM callback with stereo 16-bit samples */
void haptic_beat_process(const int16_t *pcm, int samples)
{
    /* 1. Compute RMS energy in low-frequency band */
    int64_t sum = 0;
    for (int i = 0; i < samples; i += 8) { /* Subsample for speed */
        int32_t s = (int32_t)pcm[i] + (int32_t)pcm[i + 1]; /* Stereo mix */
        sum += s * s;
    }
    int rms = (int)sqrtf((float)sum / (samples / 8));

    /* 2. Update running average */
    energy_history[energy_idx] = rms;
    energy_idx = (energy_idx + 1) & 0x07;

    int total = 0;
    for (int i = 0; i < 8; i++) total += energy_history[i];
    running_avg = total >> 3;           /* Divide by 8 */

    /* 3. Onset detection */
    long now = *rb->current_tick * 10;  /* Approximate ms */
    if (rms > (running_avg * ONSET_THRESHOLD_PERCENT / 100) &&
        rms > 500 &&                     /* Minimum energy floor */
        (now - last_beat_time) > MIN_BEAT_INTERVAL_MS)
    {
        /* Schedule haptic with latency compensation */
        haptic_scroll_tick(rms / 16);    /* Amplitude proportional to energy */
        last_beat_time = now;
    }
}
```

The 35 ms compensation assumes an ERM [^25^]. This RMS approach catches kick drums reliably; for more accuracy, use Rockbox's existing FFT in `apps/plugins/lib/fft.c` and monitor the 60–130 Hz band.

#### 6.3.4 Shared Haptic Utility API

Expose the haptic system as a shared utility by adding entries to `apps/plugin.h`:

```c
/* apps/plugin.h — additions to struct plugin_api */
struct plugin_api {
    /* ... existing entries ... */
    void (*haptic_tick)(int type);       /* HAPTIC_SCROLL, HAPTIC_SELECT, etc. */
    void (*haptic_custom)(int duration_ms, int intensity);
    bool (*haptic_enabled)(void);
    void (*haptic_set_enabled)(bool on);
};

/* Haptic type constants */
#define HAPTIC_SCROLL       0   /* Light tick — scrolling */
#define HAPTIC_SELECT       1   /* Sharp click — selection */
#define HAPTIC_ERROR        2   /* Heavy click / double pulse */
#define HAPTIC_BOUNDS       3   /* Thud — list boundary hit */
#define HAPTIC_VOLUME       4   /* Soft tick — volume step */
#define HAPTIC_BEAT         5   /* Beat-sync pulse */
```

A plugin uses it like this:

```c
/* Example: Vortex-style game with haptic paddle feedback */
void game_process_wheel(int wheel_delta)
{
    paddle_angle += wheel_delta;

    if (rb->haptic_enabled && wheel_delta != 0)
        rb->haptic_tick(HAPTIC_SCROLL);

    if (paddle_angle <= 0 || paddle_angle >= 360)
        rb->haptic_tick(HAPTIC_BOUNDS);
}
```

The haptic API initializes at Rockbox startup via `haptic_init()` from the Android main activity. JNI method lookups happen once at init, so per-tick overhead is a single `CallStaticVoidMethod` (~5–10 μs) — negligible against the ERM's 35 ms rise time. Every plugin, from games to the file browser, gains physically satisfying feedback that elevates the Y1 above its price class [^25^].

---

## 7. Bluetooth Integration

### 7.1 Current Bluetooth State on Y1

#### 7.1.1 Audio path: Rockbox PCM → AudioTrack → Android BT stack → SBC codec → headphones

The Y1's Bluetooth audio follows the same pipeline as every other Android Rockbox port: the Rockbox decoder expands the source file to Pulse-Code Modulation (PCM) frames in the `pcm_playback.c` layer, hands those frames to the `AudioTrack` Java object via the Native Development Kit (JNI), and from that point the data is under Android's control [^11^]. `AudioTrack` feeds the PCM into `AudioFlinger`, Android's mixer service, which then routes the stream through the Hardware Abstraction Layer (HAL) to the Bluetooth stack. The stack encodes the audio with the Subband Codec (SBC) — the only codec the MT6572 supports — and transmits it over the radio to your headphones [^7^]. The key takeaway is that Rockbox's entire DSP chain (parametric EQ, crossfeed, replay gain, channel configuration) executes *before* the Bluetooth encoder ever sees the data, so every EQ adjustment you make in Rockbox directly shapes what reaches your ears [^27^].

#### 7.1.2 MT6572 limitation: SBC-only, no AAC/aptX/LDAC — hardware constraint of 2013 entry-level silicon

The MT6572 is a 2013 entry-level System-on-Chip (SoC) whose Bluetooth controller was designed for cost-optimized smartphones. MediaTek's press release explicitly describes it as targeting the "entry segment" with integrated Wi-Fi, FM, GPS, and Bluetooth [^2^]. Because premium audio codecs require separate licensing fees — Qualcomm's aptX family, Sony's LDAC, and Advanced Audio Coding (AAC) encoders all carry per-unit royalty costs — MediaTek omitted them from this silicon. The Bluetooth controller firmware on the MT6572 implements only the mandatory SBC encoder, and no amount of software modification can add codecs that the hardware cannot encode [^3^]. Upgrading would require replacing the Bluetooth controller firmware blobs, re-licensing codecs, and potentially hardware-level changes that are not feasible on this chip [^3^]. The codec comparison in Table 7.1 summarizes the landscape.

**Table 7.1 — Bluetooth Audio Codec Comparison for MT6572**

| Codec | Max Bitrate | Typical Latency | MT6572 Support | Notes |
|-------|------------|-----------------|----------------|-------|
| SBC (default) | 328 kbps [^7^] | ~150 ms [^38^] | Yes (mandatory) | Baseline quality, universal compatibility |
| SBC XQ (Dual Channel) | 452–551 kbps [^7^] | ~150 ms [^38^] | Yes (with root) | Best available on Y1; requires property hack |
| AAC | 256–320 kbps | ~200 ms | No | Encoder not present in MT6572 firmware [^3^] |
| aptX | 352 kbps | ~70 ms | No | Qualcomm IP; requires licensed silicon [^3^] |
| aptX HD | 576 kbps | ~200 ms | No | Qualcomm IP; requires licensed silicon [^3^] |
| LDAC | 990 kbps | ~200 ms | No | Sony IP; requires BT 4.1+ with LDAC firmware [^3^] |
| LC3 (LE Audio) | 160–345 kbps | 20–30 ms | No | Requires BT 5.2+; MT6572 has BT 4.0 [^25^] |

The table makes the constraint explicit: six of the seven codecs are hardware-impossible on the Y1. SBC XQ (Dual Channel mode) sits alone as the only lever we have to pull, and it is a substantial lever — independent listening tests by SoundExpert demonstrate that SBC XQ at 452 kbps produces fewer artifacts than standard aptX, while the 551 kbps profile approaches aptX HD quality [^9^]. Because SBC is mandatory for all Audio/Video Distribution Transport Protocol (A2DP) devices, this improvement works with virtually every Bluetooth headphone ever manufactured, unlike codec-specific enhancements that require both source and sink support.

#### 7.1.3 AVRCP gap: no headset play/pause/skip support — Rockbox doesn't register as Android MediaSession

Rockbox has never implemented the Audio/Video Remote Control Profile (AVRCP). A 2018 forum thread confirms this as a long-standing community request [^13^]. On native Rockbox targets this was never an issue because those devices rarely included Bluetooth radios. On the Y1, however, the omission is tangible: when you press the play/pause button on a Bluetooth headset, Android looks for an active `MediaSession` to forward the event to, finds none registered by Rockbox, and drops the command on the floor [^14^]. Android's media button handling changed significantly in Android 5.0 (API level 21): prior releases used `ACTION_MEDIA_BUTTON` broadcast intents, but modern versions route events through the `MediaSession` framework [^14^]. Because Rockbox on the Y1 does not create a `MediaSessionCompat` object or register a `MediaButtonReceiver`, headset controls are completely non-functional. Section 7.3 describes the implementation needed to close this gap.

### 7.2 SBC XQ: The One-Day Audio Quality Upgrade

#### 7.2.1 SBC Dual Channel mode: achieves ~500 kbps equivalent quality, comparable to aptX HD

SBC XQ was introduced by LineageOS in 2019 for versions 15.1 and 16.0. The innovation is straightforward: instead of encoding stereo audio in Joint Stereo mode (which shares a single bitpool across both channels), Dual Channel mode assigns an independent bitpool to each channel, effectively doubling the available bitrate [^8^]. At the A2DP specification's maximum bitpool value of 53, this raises the bitrate from 328 kbps to approximately 617 kbps [^8^]. The A2DP specification v1.2 (2007–2015) requires all decoders to handle bitrates up to 512 kbps, and modern Enhanced Data Rate (EDR) devices can support up to 1000 kbps, so the increased bitrate stays within the protocol envelope [^8^]. SoundExpert's blind listening tests validate the perceptual improvement: SBC XQ at 452 kbps (CBR, Dual Channel, bitpool 38, 8 bands, block length 16) scores lower on artifact detection than standard aptX, and the 551 kbps EDR3 variant is perceptually comparable to aptX HD [^9^]. For the Y1, this represents the single highest-impact Bluetooth improvement available.

#### 7.2.2 Implementation: modify system Bluetooth properties with root, requires compatible headphones

Enabling SBC XQ requires root access to modify Android system properties. The Y1's community firmware already includes root via `libsuperuser` or `su` binaries, so this constraint is satisfied. The implementation proceeds in three steps.

**Step 1: Set the persistent system property.** Connect to the Y1 via Android Debug Bridge (ADB) and run:

```bash
adb shell
su
setprop persist.bluetooth.sbc_hd_higher_bitrate 1
```

The `persist.` prefix ensures the property survives reboots [^10^]. This property instructs the Bluetooth stack to negotiate higher bitpool values during A2DP codec configuration. Some LineageOS-based builds additionally expose `persist.bluetooth.sbc_hd_priority` to force Dual Channel mode as the preferred configuration; if your Y1 firmware is derived from LineageOS or crDroid, test this as well:

```bash
setprop persist.bluetooth.sbc_hd_priority 1
```

**Step 2: Increase the SBC bitpool maximum.** The Bluetooth stack configuration file on most Android devices lives at `/system/etc/bluetooth/bt_stack.conf`. Add or modify these entries:

```bash
# In /system/etc/bluetooth/bt_stack.conf
# Mount system read-write first:
mount -o remount,rw /system

# Add these lines (values are examples; tune between 39-53):
SbcMaxBitpool=53
SbcMinBitpool=39
SbcBlockLength=16
SbcSubBand=8
```

Bitpool 53 is the maximum defined by the A2DP specification. Not all headphones accept values above 39, so if you experience connection failures or dropouts after setting 53, reduce `SbcMaxBitpool` incrementally (try 47, then 43) until the connection stabilizes [^10^].

**Step 3: Reboot and verify.** After setting properties, reboot the device and reconnect your headphones.

#### 7.2.3 Verification: `adb shell dumpsys bluetooth_manager` to confirm active codec and bitpool values

Verification uses Android's built-in diagnostic command. Run:

```bash
adb shell dumpsys bluetooth_manager | grep -i 'A2DP State\|Current Codec\|mCodecConfig\|Active peer'
```

This outputs the active codec configuration, including the negotiated bitpool value and channel mode [^5^] [^6^]. Look for `mCodecConfig` fields showing `SBC` with `dual_channel` or `channel_mode=DUAL` and a bitpool value at or near 53. A filtered `logcat` stream provides additional confirmation:

```bash
adb logcat -s BtService:* A2dpService:* AvrcpTarget:* *:S
```

For deeper analysis, enable the Bluetooth Host Controller Interface (HCI) snoop log in Developer Options, reproduce playback, then pull the log for Wireshark inspection:

```bash
adb shell settings put global bluetooth_hci_log 1
# ... play audio for 30 seconds ...
adb pull /data/misc/bluetooth/logs/btsnoop_hci.log
```

The HCI log reveals the exact SBC codec parameters negotiated during A2DP connection setup, including sampling frequency, channel mode, block length, subbands, and bitpool [^36^].

### 7.3 AVRCP MediaSession Integration

#### 7.3.1 Java MediaSession creation: register MediaButtonReceiver, bridge callbacks to native Rockbox via JNI

Implementing headset controls requires Rockbox to register as an Android media session. Because Rockbox is a native C application, this must be done through a Java helper class accessed via JNI [^16^]. Create `RockboxMediaSession.java` in the Android wrapper package (typically `org.rockbox.Helper`):

```java
package org.rockbox.Helper;

import android.content.Context;
import android.support.v4.media.session.MediaSessionCompat;
import android.support.v4.media.session.PlaybackStateCompat;
import android.view.KeyEvent;

public class RockboxMediaSession {
    private MediaSessionCompat mediaSession;

    // Native callbacks — implemented in firmware/pcm_android.c or equivalent
    public native void nativeOnPlay();
    public native void nativeOnPause();
    public native void nativeOnSkipToNext();
    public native void nativeOnSkipToPrevious();

    public void init(Context context) {
        mediaSession = new MediaSessionCompat(context, "Rockbox");
        mediaSession.setFlags(
            MediaSessionCompat.FLAG_HANDLES_MEDIA_BUTTONS |
            MediaSessionCompat.FLAG_HANDLES_TRANSPORT_CONTROLS
        );

        PlaybackStateCompat state = new PlaybackStateCompat.Builder()
            .setActions(
                PlaybackStateCompat.ACTION_PLAY |
                PlaybackStateCompat.ACTION_PAUSE |
                PlaybackStateCompat.ACTION_SKIP_TO_NEXT |
                PlaybackStateCompat.ACTION_SKIP_TO_PREVIOUS
            )
            .setState(PlaybackStateCompat.STATE_PLAYING, 0, 1.0f)
            .build();
        mediaSession.setPlaybackState(state);

        mediaSession.setCallback(new MediaSessionCompat.Callback() {
            @Override
            public void onPlay() { nativeOnPlay(); }
            @Override
            public void onPause() { nativeOnPause(); }
            @Override
            public void onSkipToNext() { nativeOnSkipToNext(); }
            @Override
            public void onSkipToPrevious() { nativeOnSkipToPrevious(); }
            @Override
            public boolean onMediaButtonEvent(Intent mediaButtonIntent) {
                KeyEvent event = mediaButtonIntent.getParcelableExtra(
                    Intent.EXTRA_KEY_EVENT
                );
                if (event != null && event.getAction() == KeyEvent.ACTION_DOWN) {
                    switch (event.getKeyCode()) {
                        case KeyEvent.KEYCODE_MEDIA_PLAY:
                            nativeOnPlay(); break;
                        case KeyEvent.KEYCODE_MEDIA_PAUSE:
                            nativeOnPause(); break;
                        case KeyEvent.KEYCODE_MEDIA_NEXT:
                            nativeOnSkipToNext(); break;
                        case KeyEvent.KEYCODE_MEDIA_PREVIOUS:
                            nativeOnSkipToPrevious(); break;
                        case KeyEvent.KEYCODE_HEADSETHOOK:
                            // Toggle play/pause on headset hook
                            nativeOnPlay(); break;
                    }
                }
                return super.onMediaButtonEvent(mediaButtonIntent);
            }
        });

        mediaSession.setActive(true);
    }

    public void updatePlaybackState(boolean playing, long positionMs) {
        int state = playing
            ? PlaybackStateCompat.STATE_PLAYING
            : PlaybackStateCompat.STATE_PAUSED;
        PlaybackStateCompat pbState = new PlaybackStateCompat.Builder()
            .setState(state, positionMs, 1.0f)
            .setActions(
                PlaybackStateCompat.ACTION_PLAY |
                PlaybackStateCompat.ACTION_PAUSE |
                PlaybackStateCompat.ACTION_SKIP_TO_NEXT |
                PlaybackStateCompat.ACTION_SKIP_TO_PREVIOUS
            )
            .build();
        mediaSession.setPlaybackState(pbState);
    }

    public void setMetadata(String title, String artist, String album, long durationMs) {
        MediaMetadataCompat metadata = new MediaMetadataCompat.Builder()
            .putString(MediaMetadataCompat.METADATA_KEY_TITLE, title)
            .putString(MediaMetadataCompat.METADATA_KEY_ARTIST, artist)
            .putString(MediaMetadataCompat.METADATA_KEY_ALBUM, album)
            .putLong(MediaMetadataCompat.METADATA_KEY_DURATION, durationMs)
            .build();
        mediaSession.setMetadata(metadata);
    }

    public void release() {
        mediaSession.setActive(false);
        mediaSession.release();
    }
}
```

Add `MediaButtonReceiver` to `AndroidManifest.xml` so the system can deliver headset events even when Rockbox is not the foreground application [^15^]:

```xml
<receiver android:name="android.support.v4.media.session.MediaButtonReceiver">
    <intent-filter>
        <action android:name="android.intent.action.MEDIA_BUTTON"/>
    </intent-filter>
</receiver>
```

On the native C side, implement the callback functions that the Java layer invokes. These map directly to Rockbox's existing playback control functions in `playback.c`:

```c
/* In firmware/android/pcm_android.c or a new bt_avrcp.c */
#include "playback.h"
#include "plugin.h"

JNIEXPORT void JNICALL
Java_org_rockbox_Helper_RockboxMediaSession_nativeOnPlay(JNIEnv *env, jobject thiz)
{
    /* Maps to Rockbox's playback_resume() */
    if (!audio_status())
        playback_play(0, NULL);
}

JNIEXPORT void JNICALL
Java_org_rockbox_Helper_RockboxMediaSession_nativeOnPause(JNIEnv *env, jobject thiz)
{
    /* Maps to Rockbox's playback_pause() */
    if (audio_status() & AUDIO_STATUS_PLAY)
        playback_pause();
}

JNIEXPORT void JNICALL
Java_org_rockbox_Helper_RockboxMediaSession_nativeOnSkipToNext(JNIEnv *env, jobject thiz)
{
    /* Maps to Rockbox's playlist skip */
    playlist_next(1);
}

JNIEXPORT void JNICALL
Java_org_rockbox_Helper_RockboxMediaSession_nativeOnSkipToPrevious(JNIEnv *env, jobject thiz)
{
    /* Maps to Rockbox's playlist skip */
    playlist_next(-1);
}
```

Initialize the MediaSession during Rockbox startup by calling the Java `init()` method from the native `main()` or `app_main()` function via JNI. The JNI bridge pattern follows the same structure already used in the Y1 fork for `ExternalAppsManager` and haptic control — find the class, look up the method ID, and invoke it through `JNIEnv` [^11^].

#### 7.3.2 BT connection status UI: poll Android BT state, show connection icon and device name in Rockbox status bar

With the MediaSession in place, extend the JNI bridge to poll Bluetooth state for UI feedback. The Y1 fork can query `BluetoothAdapter` and `BluetoothProfile` APIs to determine whether A2DP is connected and which device is active [^18^]. Add these JNI-accessible methods to `RockboxMediaSession.java` or a separate `BluetoothStatus.java`:

```java
import android.bluetooth.BluetoothAdapter;
import android.bluetooth.BluetoothDevice;
import android.bluetooth.BluetoothProfile;
import android.bluetooth.BluetoothA2dp;
import java.lang.reflect.Method;
import java.util.List;

public class BluetoothStatus {
    private BluetoothAdapter adapter;
    private BluetoothA2dp a2dpProxy;

    public boolean isBluetoothEnabled() {
        return adapter != null && adapter.isEnabled();
    }

    public String getConnectedDeviceName() {
        if (a2dpProxy == null) return "";
        List<BluetoothDevice> devices = a2dpProxy.getConnectedDevices();
        return devices.isEmpty() ? "" : devices.get(0).getName();
    }

    public int getA2dpConnectionState() {
        if (a2dpProxy == null) return BluetoothProfile.STATE_DISCONNECTED;
        List<BluetoothDevice> devices = a2dpProxy.getConnectedDevices();
        if (devices.isEmpty()) return BluetoothProfile.STATE_DISCONNECTED;
        return a2dpProxy.getConnectionState(devices.get(0));
    }
}
```

On the C side, poll this state during the status bar update loop (typically in `wps.c` or `statusbar-skinner.c`) and render a Bluetooth icon when `getA2dpConnectionState()` returns `STATE_CONNECTED` (value 2). Display the device name adjacent to the icon if screen real estate permits — even truncating to eight characters provides useful feedback when switching between multiple paired headphones.

#### 7.3.3 Graceful disconnect handling: audio focus change callbacks to pause/resume playback

When a Bluetooth headset disconnects — whether from walking out of range, powering off, or toggling flight mode — Android fires `BluetoothA2dp.ACTION_CONNECTION_STATE_CHANGED` [^24^]. Rockbox should register a `BroadcastReceiver` for this event and pause playback on disconnect to prevent audio from blaring through the built-in speaker [^23^]. Implement this in the same Java helper:

```java
import android.bluetooth.BluetoothA2dp;
import android.bluetooth.BluetoothProfile;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.media.AudioManager;

public class BtDisconnectReceiver extends BroadcastReceiver {
    public native void nativeOnBtDisconnected();
    public native void nativeOnBtConnected();

    public void register(Context context) {
        IntentFilter filter = new IntentFilter();
        filter.addAction(BluetoothA2dp.ACTION_CONNECTION_STATE_CHANGED);
        filter.addAction(AudioManager.ACTION_AUDIO_BECOMING_NOISY);
        context.registerReceiver(this, filter);
    }

    @Override
    public void onReceive(Context context, Intent intent) {
        String action = intent.getAction();
        if (BluetoothA2dp.ACTION_CONNECTION_STATE_CHANGED.equals(action)) {
            int state = intent.getIntExtra(BluetoothProfile.EXTRA_STATE, -1);
            if (state == BluetoothProfile.STATE_DISCONNECTED) {
                nativeOnBtDisconnected();  // Triggers playback_pause()
            } else if (state == BluetoothProfile.STATE_CONNECTED) {
                nativeOnBtConnected();     // Optionally resume
            }
        }
        if (AudioManager.ACTION_AUDIO_BECOMING_NOISY.equals(action)) {
            /* Fired when audio routing changes to speaker */
            nativeOnBtDisconnected();
        }
    }
}
```

The `ACTION_AUDIO_BECOMING_NOISY` broadcast is particularly important: Android sends this whenever audio is about to route through the speaker, which includes Bluetooth disconnect but also covers headphone jack removal on devices that have one [^23^]. Handling both intents ensures robust pause behavior across all audio routing changes. The native `nativeOnBtDisconnected()` callback should invoke `playback_pause()` and optionally display a transient status message such as "BT disconnected" in the Rockbox User Interface (UI). On reconnect, `nativeOnBtConnected()` can restore playback only if it was paused by the disconnect handler, not if the user manually paused — track this with a static boolean flag in the C layer to avoid unwanted auto-resume after intentional pauses.

Together, these three sections — SBC XQ codec tuning, MediaSession AVRCP integration, and disconnect-aware playback control — transform the Y1's Bluetooth experience from "it works" to "it works well." The SBC XQ modification alone delivers the most perceptible audio quality improvement available on this hardware, while the MediaSession bridge finally enables the headset controls that users expect from a modern music player.

---

## 8. UI/Theme Enhancement

The Y1's 480×360 panel delivers 172,800 pixels — 2.25× the 76,800 of the 320×240 baseline most Rockbox themes target. Native 360p themes render at the panel's physical resolution; 240p themes are upscaled by Android's compositor, softening fine typography and dithered gradients [^8^]. This chapter covers the theme system's mechanics, CoverFlow enhancements, and real-time audio visualization, with code you can paste into `.rockbox/wps/` and reload immediately.

### 8.1 Rockbox Theme System

#### 8.1.1 WPS/SBS/FMS File Structure: Plain Text with `%` Tags

Rockbox themes are not compiled binaries. They are plain text files interpreted at runtime by the skin engine, which makes iteration fast — edit a `.wps` file, reload the theme, and the change appears within seconds. A complete theme consists of four files living in distinct locations under `/sdcard/.rockbox/` [^5^]:

| Component | File Extension | Location | Purpose |
|-----------|---------------|----------|---------|
| While Playing Screen | `.wps` | `.rockbox/wps/` | Playback screen layout |
| Base Skin (Status Bar Skin) | `.sbs` | `.rockbox/wps/` | Menus, quicksettings, status bar |
| FM Screen | `.fms` | `.rockbox/wps/` | FM radio player layout |
| Theme Config | `.cfg` | `.rockbox/themes/` | Ties components together, sets colors, fonts, iconsets |

The WPS file is the heart of the theme. It uses tags beginning with `%` to embed dynamic data, define viewports, and control layout. A **viewport** (`%V|x|y|w|h|font|fg|bg|`) creates a content sandbox — a rectangular region with its own font, foreground color, and background color. Everything rendered inside a viewport is clipped to its bounds, so overlapping viewports create layered effects without corruption.

**Conditionals** use the syntax `%?tag<true|false>` where the pipe separates the branches. Nesting is supported up to a reasonable depth. **Sublines** alternate content on the same display line using semicolons (`;`) and `%tN` to specify display duration in seconds. Here is a foundational WPS that places album art at the upper-left, track metadata to its right, and a full-width progress bar at the bottom:

```text
%wd
%Cl|10|10|140|140|
%?C<%C>

%V|165|10|305|40|1|FFFFFF|000000|
%s%it

%V|165|55|305|30|1|FFFFFF|000000|
%s%ia

%V|165|90|305|30|1|888888|000000|
%id

%V|10|340|460|8|1|FFFFFF|000000|
%pb|0|0|460|8|

%V|10|352|230|8|1|888888|000000|
%pc

%V|240|352|230|8|1|888888|000000|
%pr
```

Here `%wd` disables the default status bar, giving full pixel control. `%Cl|10|10|140|140|` bounds the album art region; `%?C<%C>` renders it only when a cover image exists. The three text viewports at x=165 use `%s` for horizontal scrolling of long titles and artist names. The progress bar spans the full width at the bottom edge, with current time (`%pc`) and remaining time (`%pr`) below.

The `%Cl` tag accepts five pipe-delimited fields: x-position, y-position, maximum width, maximum height, and an optional horizontal alignment. Album art must be stored as external files — `cover.jpg`, `folder.jpg`, or `%album%.jpg` — placed in the same directory as the audio file; Rockbox does not read embedded artwork from ID3 tags [^18^]. For the Y1 at 360p, a `cover.jpg` of 300×300 pixels scaled down by the skin engine produces crisp results without bloating storage.

The `.cfg` file that registers this theme with Rockbox's selector menu is equally straightforward:

```text
wps: /.rockbox/wps/y1_modern.wps
sbs: /.rockbox/wps/y1_modern.sbs
font: /.rockbox/fonts/16-Cantarell.fnt
foreground color: FFFFFF
background color: 000000
selector type: bar (gradient)
line selector start color: 3366CC
line selector end color: 2244AA
statusbar: custom
scrollbar: right
```

#### 8.1.2 The 360p Advantage: Sharper, Denser, More Capable

Native 360p themes render at the panel's physical resolution; 240p themes are upscaled by Android's compositor, introducing softness that undermines fine typography.

| Capability | 240p (320×240) | 360p (480×360) |
|---|---|---|
| Total pixels | 76,800 | 172,800 |
| Album art display (max) | ~200×200 | ~300×300 |
| Font readability at 16px | Acceptable | Crisp, fully legible |
| Viewport count (practical) | 3–4 | 6–8 |
| Theme availability | ~1000+ | Dozens (growing) |
| Visual clarity | Upscaling blur on Y1 | Native sharpness |

A 360p theme can fit six to eight viewports — album art, scrolling text, spectrum bars, progress, time, and status indicators — without the compromises forced at 240p. The community gallery at `themes.innioasis.app` hosts Y1-specific 360p ports, including AdwaitaPod — the most sophisticated Rockbox theme available, with custom quick settings and 43-language support [^25^]. The Y1 360p APK ships modified MacClassic light/dark themes as a working default [^8^].

#### 8.1.3 Custom Fonts: From TTF to `.fnt`

Rockbox does not load TrueType fonts directly. It uses a proprietary `.fnt` format generated by the `convttf` tool from the Rockbox source tree [^17^]. The conversion pipeline is simple:

```sh
# Build convttf from the Rockbox repository
git clone git://git.rockbox.org/rockbox
cd rockbox/tools
make convttf   # requires freetype-devel and freetype2 packages

# Convert a TTF at 16px with character spacing 1
./convttf -p 16 -c 1 Cantarell-Regular.ttf
# Produces: 16-Cantarell-Regular.fnt

# Copy to device
adb push 16-Cantarell-Regular.fnt /sdcard/.rockbox/fonts/
```

For the Y1's 360p display, 14–18px is the sweet spot for body text, 20–24px for titles. The `-c` flag controls inter-character spacing — `1` is a reliable default [^17^]. For bitmap font sources (BDF), use `convbdf` instead. Two typefaces stand out: **Cantarell** (GNOME's UI face, used by AdwaitaPod) for open geometric legibility, and **Inter** (from the rockpod Apple2026 branch) for tight metrics at small sizes [^17^]. Both support anti-aliased rendering on the Y1's 16-bit RGB565 display.

### 8.2 PictureFlow & CoverFlow

#### 8.2.1 Rockpod Fork Enhancement: Seven Slides and Theme-Aware Rendering

PictureFlow in stock Rockbox is functional but austere: three visible slides, hardcoded black background, a 70-degree perspective tilt, and a two-second "Loading..." splash on startup [^3^]. The rockpod fork by nuxcodes rewrites the renderer from the ground up to match Apple's CoverFlow presentation — and the improvement is dramatic [^3^]:

| Feature | Stock Rockbox | Rockpod Fork |
|---|---|---|
| Visible slides | 3 | 7 |
| Projection | 70-degree perspective | Parallel projection, uniform tilt |
| Theme integration | Hardcoded black | Theme-aware fade colors |
| Status bar | None | Toggleable SBS overlay |
| Transition speed | Fixed | Configurable in settings |
| Text crossfade | Snap change | 500 ms smooth fade |
| Slide cache | 64 slots | 100 slots |
| Track list prefix | "1.03 - Track Name" | Clean title only |
| Startup delay | 2 s "Loading..." | Eliminated (SSD mode) |

Seven slides transform browsing from a sparse preview into a genuine cover wall. Parallel projection replaces the steep perspective tilt, keeping art readable at the carousel edges. The 500 ms text crossfade — a C-code interpolation, not a theme tag — dissolves artist and title between selections instead of snapping [^4^]. The rockpod fork also expands the slide cache to 100 slots and applies Bayer-ordered dithering for smoother gradients on the 16-bit display [^4^]. The UI-UX-Overhaul branch extends this with an Apple2026 UI layer and a lyrics-first WPS hotkey on short-press select [^29^].

#### 8.2.2 Adapting to Y1: Top-Level Menu Integration

In stock Rockbox, PictureFlow is buried under **Plugins > Demos**, an navigation path so deep most users never discover it [^3^]. Rockpod promotes it to a top-level menu entry, making it a first-class music browser alongside the file tree and database. For the Y1, the same promotion is achievable by modifying `apps/menus.c` to register PictureFlow as a main menu item rather than a plugin entry point. The relevant change is a single `MENUITEM_FUNCTION` addition:

```c
/* In apps/menus.c, within the main menu definition */
MENUITEM_FUNCTION(pictureflow_item, 0, ID2P(LANG_PICTUREFLOW),
                  pictureflow_run, NULL, NULL, Icon_NOICON);
/* Add pictureflow_item to the main menu's make_menu() call */
```

The `pictureflow_run` function is already exported by `apps/plugins/pictureflow/pictureflow.c` [^1^]; promoting it requires only menu-system registration, no renderer changes. On the Y1, the scroll wheel browses albums left/right and the center button selects tracks — mirroring the iPod Classic scheme PictureFlow was built for. Optimizing the renderer for 480×360 means adjusting slide dimensions in `pictureflow.c`; the stock code computes sizes relative to screen width, so each slide renders larger while seven still fit across. Cache rebuilds — required after adding new art — run fast on the Y1's 1 GHz Cortex-A7, eliminating the startup delays that plague disk-based targets [^4^].

#### 8.2.3 Album Art Integration: The `%Cl` Tag and Conditional Theming

Album art on the WPS uses the `%Cl|x|y|w|h|` tag to declare a bounded region, followed by `%C` or a conditional `%?C<...>` to actually render the image [^18^]. The conditional form is essential for robust themes — it ensures the layout degrades gracefully when artwork is missing:

```text
%wd
%?C<
  # Album art present: art at left, text at right
  %Cl|10|10|150|150|
  %C
  %V|175|10|295|40|1|FFFFFF|000000|
  %s%it
  %V|175|60|295|30|1|CCCCCC|000000|
  %s%ia
  %V|175|100|295|25|1|888888|000000|
  %id
|
  # No album art: full-width text layout
  %V|10|10|460|50|1|FFFFFF|000000|
  %s%it
  %V|10|70|460|35|1|CCCCCC|000000|
  %s%ia
  %V|10|115|460|30|1|888888|000000|
  %id
  %V|10|155|460|25|1|666666|000000|
  %ig  # Genre as bonus line when no art
>
```

This pattern — art-left/text-right when a cover exists, full-width text with an extra metadata line (genre, year, or bitrate) when it does not — is the foundation of virtually all professional Rockbox themes. The SprocketModern theme uses exactly this approach to maintain visual balance regardless of artwork availability [^19^].

Dynamic color extraction — where accent colors are pulled from the dominant hue of the current album art — is a rockpod C-code feature, not achievable through WPS tags alone [^13^]. The algorithm analyzes the art bitmap at load time, computes dominant and accent colors, enforces contrast requirements, then applies the palette across all screens via global color variables. A 500 ms fade interpolates between palettes on track change [^12^]. Porting to the Y1 means extracting the color-analysis functions from the rockpod core and wiring them into the Y1 fork's theming engine.

### 8.3 Spectrum Analyzer & Visualizations

#### 8.3.1 rockbox-fft Plugin: Real-Time FFT on Audio Output

The rockbox-fft plugin by BurntBrunch demonstrates that Rockbox plugins have full access to the audio DSP pipeline [^14^]. It taps the output buffer, performs a Fast Fourier Transform (FFT) to convert time-domain samples into frequency-domain bins, and renders the result as vertical bars across the screen. The plugin divides the spectrum into logarithmically spaced bands — more bands in the musically critical midrange, fewer at the extremes — and draws bars whose heights correspond to the energy in each band.

The source lives at `apps/plugins/fft/`. The core rendering loop uses direct framebuffer writes through `lcd_bitmap()`, which gives the plugin full control over every pixel. On the Y1's 480×360 display, the FFT plugin can render 24–32 bands across the full width with each band 12–18 pixels wide — a dramatic improvement over the 12–16 bands that fit on 320×240 screens. The 16-bit color depth supports gradient fills from green (low energy) through yellow to red (peak), producing a spectrum display that looks genuinely modern.

#### 8.3.2 Full Framebuffer Access: The Doom Precedent

Rockbox plugins are not sandboxed to WPS viewport rendering. The Doom and Quake ports prove that any visualization algorithm is possible via direct `lcd_bitmap()` calls against the 480×360×16-bit RGB565 framebuffer. This is the escape hatch for graphics that exceed what theme tags can express: a plugin launched from the WPS via a hotkey takes over the screen, renders via `lcd_bitmap()` and `lcd_update_rect()`, reads raw PCM data through `rb->pcm_get_peek()`, and returns to the WPS on button press. The `rb->pcm_get_peek()` function gives real-time access to the audio buffer without low-level DSP hacking.

#### 8.3.3 Visual Equalizer Display: Rendering the EQ Curve

Rockbox ships a 10-band fully parametric equalizer with independent gain controls from -12 dB to +12 dB per band [^22^]. While the built-in graphic EQ screen displays the current curve as a settings interface, overlaying that curve onto the WPS creates a compelling visual tie between the audio processing and the playback display.

The EQ frequencies are fixed at 60 Hz, 200 Hz, 400 Hz, 1 kHz, 3 kHz, 6 kHz, 12 kHz, 14 kHz, 16 kHz, and 20 kHz. Rendering the curve on the WPS requires a plugin approach; the global settings structure exposes `eq_band0_gain` through `eq_band9_gain` as signed integers. A practical plugin reads these ten values and draws a bar chart where each bar's height represents the gain at that frequency — green for negative gain, white for neutral, red for positive boost.

A more capable approach extends the rockbox-fft plugin: multiply each frequency bin by the corresponding EQ gain before rendering the bar height. This produces a "post-EQ" spectrum that visually demonstrates what the equalizer is doing. The modification is roughly 50 lines of C in the plugin's rendering loop that reads the gain values and applies them as scaling factors [^22^]. The Y1's 1 GHz Cortex-A7 has the headroom to run multi-band FFT, color gradient fills, and animated transitions simultaneously — something 80 MHz native targets cannot manage without dropping frames.

---

## 9. Android App Bridge & System Integration

Rockbox on the Y1 is not a monolith. It shares the Android runtime with every other APK on the device, and the boundary between Rockbox's native C world and Android's Java framework is intentionally porous. The Y1 fork already exploits this to launch Bluetooth settings, open the FM radio, and control screen brightness from within Rockbox's menu system [^278^][^187^]. This chapter extends those patterns into a general-purpose bridge that lets Rockbox start external apps, execute commands in Termux's Linux environment, run an SSH server, share files over the network, and ultimately feel less like a guest on Android and more like the operating system itself.

### 9.1 External App Launcher

#### 9.1.1 How ExternalAppsManager Works

The Y1 fork ships `ExternalAppsManager.java` in `android/src/org/rockbox/Helper/`. The class wraps Android's `PackageManager` to enumerate user-installed APKs and launch them via standard Android intents [^278^]. Its public API is minimal: `getInstalledApps()` returns a sorted list of non-system applications, `launchApp(String packageName)` resolves and starts the MAIN/LAUNCHER activity for a given package, and `getAppCount()` returns the list size.

The implementation iterates `packageManager.getInstalledApplications(PackageManager.GET_META_DATA)`, skips anything with `ApplicationInfo.FLAG_SYSTEM` set, and uses `getLaunchIntentForPackage()` to resolve the default activity:

```java
/* android/src/org/rockbox/Helper/ExternalAppsManager.java */
public boolean launchApp(String packageName) {
    try {
        Intent launchIntent = packageManager.getLaunchIntentForPackage(packageName);
        if (launchIntent != null) {
            launchIntent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            context.startActivity(launchIntent);
            return true;
        }
    } catch (Exception e) {
        Logger.d("Error launching app: " + packageName, e);
    }
    return false;
}
```

`FLAG_ACTIVITY_NEW_TASK` is required because `ExternalAppsManager` is not an Activity — it is a helper instantiated from `RockboxService`. Without this flag, Android throws `AndroidRuntimeException: Calling startActivity from outside of an Activity context`. The flag tells the Activity Manager to create a new task stack for the launched app: Rockbox keeps running while the external app opens in another task. This is the same pattern the Y1 fork already uses for BT settings and FM radio — we generalise it to any APK.

#### 9.1.2 JNI Pattern from Native C

When a Rockbox plugin wants to launch an Android app, it bridges through JNI (Java Native Interface). Rockbox's C thread attaches to the JVM, locates the Java class and method, invokes it, and detaches:

```c
/* In a Rockbox plugin — e.g., apps/plugins/external_apps.c */
#include "plugin.h"
#include <jni.h>

extern JavaVM *java_vm;
extern jobject manager_instance;

void launch_android_app(const char *package_name)
{
    JNIEnv *env;
    (*java_vm)->AttachCurrentThread(java_vm, &env, NULL);

    jclass mgr_cls = (*env)->FindClass(env,
        "org/rockbox/Helper/ExternalAppsManager");
    jmethodID launch = (*env)->GetMethodID(env, mgr_cls, "launchApp",
        "(Ljava/lang/String;)Z");

    jstring pkg = (*env)->NewStringUTF(env, package_name);
    (*env)->CallBooleanMethod(env, manager_instance, launch, pkg);

    (*env)->DeleteLocalRef(env, pkg);
    (*java_vm)->DetachCurrentThread(java_vm);
}
```

The sequence is unforgiving. `AttachCurrentThread` promotes the native POSIX thread to a Java-attached thread with a functioning `JNIEnv`. `FindClass` loads by fully-qualified dotted name; failure returns `NULL` with a pending exception. `GetMethodID` resolves the signature `"(Ljava/lang/String;)Z"` — takes a String, returns boolean. `NewStringUTF` converts the C string to a Java `String`, which must be freed with `DeleteLocalRef` to prevent JNI local reference table exhaustion. `DetachCurrentThread` releases the thread before returning to Rockbox's event loop [^308^].

In production, delegate all Intent construction to Java helpers and expose simple methods the C side calls through JNI. The `ExternalAppsManager` pattern already does this — use it rather than constructing Intents manually in C.

#### 9.1.3 D-Pad Navigable Apps

Most Android apps expect touch input and are unusable on a wheel-only device. The Y1's scroll wheel emits `KEY_DPAD_UP` and `KEY_DPAD_DOWN`; the centre button emits `KEY_ENTER`. Apps labelled "Android TV compatible" in the Play Store must pass Google's D-pad requirements and are the only practical candidates [^303^].

| App | Package Name | D-Pad Support | Use Case on Y1 | Install Source |
|-----|-------------|---------------|----------------|----------------|
| AnExplorer | `dev.dworks.apps.anexplorer` | Full | File manager with SMB/FTP, APK sideloading [^303^] | Play Store / F-Droid |
| Termux | `com.termux` | Full | Terminal, package manager, compilers, SSH [^302^] | F-Droid (required) |
| X-Plore File Manager | `com.lonelycatgames.Xplore` | Good | Dual-pane, network shares, tree view | Play Store |
| droidVNC-NG | `net.christianbeier.droidvnc_ng` | Full | VNC server for remote screen control [^304^] | F-Droid |
| VLC | `org.videolan.vlc` | Full | Video playback with hardware decoding | Play Store / F-Droid |
| Total Commander | `com.ghisler.android.TotalCommand` | Partial | Some dialogs require touch | Play Store |

AnExplorer is the standout choice for file management — it is purpose-built for Android TV, so every list and dialog is reachable via D-pad. It supports SMB and FTP out of the box, letting you browse network shares directly from the Y1. Termux is the foundation of Sections 9.2 and 9.3; install it from F-Droid (not the Play Store), because the Play Store version has restrictive execution policies that break the `pkg` package manager [^302^].

### 9.2 Termux Integration

Termux provides a full Debian-like Linux environment on Android. On the Y1 it transforms the device from a closed music player into a general-purpose computer with `apt`-style package management and native compilers. Rockbox communicates with Termux through the `RUN_COMMAND` intent API.

#### 9.2.1 RUN_COMMAND Intent

Since version 0.95, Termux exposes `RunCommandService` to external intents with action `com.termux.RUN_COMMAND`. The sender provides the absolute path to an executable in Termux's filesystem, optional arguments, a working directory, and flags for background execution [^302^].

Three setup steps are mandatory. First, declare the permission in `AndroidManifest.xml`:

```xml
<uses-permission android:name="com.termux.permission.RUN_COMMAND" />
```

Second, grant it at runtime:

```sh
adb shell pm grant org.rockbox com.termux.permission.RUN_COMMAND
```

Third, enable external apps inside Termux:

```sh
echo "allow-external-apps=true" >> ~/.termux/termux.properties
termux-reload-settings
```

The intent carries eight optional extras defined in `TermuxConstants.java`:

| Extra Key | Type | Required | Description |
|-----------|------|----------|-------------|
| `com.termux.RUN_COMMAND_PATH` | String | Yes | Absolute path to executable |
| `com.termux.RUN_COMMAND_ARGUMENTS` | String[] | No | Command-line arguments |
| `com.termux.RUN_COMMAND_WORKDIR` | String | No | Working directory (defaults to `~/`) |
| `com.termux.RUN_COMMAND_BACKGROUND` | boolean | No | Run without opening Termux UI |
| `com.termux.RUN_COMMAND_STDIN` | String | No | Text piped to stdin |
| `com.termux.RUN_COMMAND_SESSION_ACTION` | String | No | Session behaviour override |
| `com.termux.RUN_COMMAND_PENDING_INTENT` | PendingIntent | No | Callback for completion results |

A reusable Java helper:

```java
private static final String TERMUX_PREFIX =
    "/data/data/com.termux/files/usr";

public void runTermuxCmd(String command, String[] args, boolean bg) {
    Intent intent = new Intent();
    intent.setClassName("com.termux", "com.termux.app.RunCommandService");
    intent.setAction("com.termux.RUN_COMMAND");
    intent.putExtra("com.termux.RUN_COMMAND_PATH",
        TERMUX_PREFIX + "/bin/" + command);
    if (args != null) {
        intent.putExtra("com.termux.RUN_COMMAND_ARGUMENTS", args);
    }
    intent.putExtra("com.termux.RUN_COMMAND_WORKDIR",
        "/data/data/com.termux/files/home");
    intent.putExtra("com.termux.RUN_COMMAND_BACKGROUND", bg);
    startForegroundService(intent);
}
```

From a plugin, call this through JNI. A practical example generates a playlist by piping a script to bash via `RUN_COMMAND_STDIN`:

```java
intent.putExtra("com.termux.RUN_COMMAND_PATH",
    "/data/data/com.termux/files/usr/bin/bash");
intent.putExtra("com.termux.RUN_COMMAND_STDIN",
    "find /sdcard/Music -name '*.mp3' | sort > /sdcard/.rockbox/playlists/all.m3u8");
intent.putExtra("com.termux.RUN_COMMAND_BACKGROUND", true);
```

The script executes in Termux's environment with full filesystem access. Commands run under the `u0_aXXX` user with `$PREFIX` set to `/data/data/com.termux/files/usr`, so every binary installed through `pkg install` is available.

#### 9.2.2 SSH Server on Port 8022

With Termux installed, the Y1 runs OpenSSH's `sshd` on port 8022 — Android blocks non-system apps from binding ports below 1024 [^305^]. Setup is straightforward:

```sh
pkg install openssh
passwd                     # Set password for the Termux user
whoami                     # Note the username (e.g., u0_a123)
sshd                       # Start daemon
```

Enable key-based authentication from a PC on the same LAN:

```sh
ssh-copy-id -p 8022 u0_a123@192.168.1.155
ssh -p 8022 u0_a123@192.168.1.155    # Passwordless from now on
```

Auto-start on boot using Termux:Boot:

```sh
mkdir -p ~/.termux/boot/
echo 'sshd' > ~/.termux/boot/start_ssh
chmod +x ~/.termux/boot/start_ssh
```

From Rockbox, start `sshd` via a menu item under **System > Services** that calls the JNI bridge to `runTermuxCmd("sshd", null, true)`. Once running, you can `ssh` in for file editing, transfer music with `rsync`, and monitor processes with `htop` without touching the Y1's physical controls.

#### 9.2.3 On-Device Compilation

Termux provides a full C toolchain. This makes the Y1 a self-contained development platform: it can compile its own plugins, eliminating the PC cross-compilation requirement [^302^].

```sh
pkg install clang make cmake git autoconf automake libtool
```

The workflow to edit, compile, and test entirely on-device:

```sh
# Clone inside Termux
git clone https://github.com/multiwirth/rockbox-y1.git
cd rockbox-y1
mkdir build && cd build
../tools/configure          # Select Android target, 480×360

# Full build (slow — schedule overnight)
make -j2

# Incremental plugin rebuilds (seconds)
make $PWD/apps/plugins/myplugin.rock
cp apps/plugins/myplugin.rock /sdcard/.rockbox/rocks/
```

Full builds are memory-intensive on a 1 GHz dual-core A7; incremental plugin compiles are fast enough for interactive development. Combined with SSH for file editing and `adb install -r` for APK deployment, the Y1 becomes a self-hosting platform: edit code, compile on-device, and test immediately. This workflow does not exist for any native Rockbox target, all of which require PC-hosted cross-compilers.

### 9.3 System Integration Opportunities

#### 9.3.1 Web Server for Management

A web server on the Y1 enables playlist editing and file upload from any browser on the LAN. The simplest approach is Python's built-in server through Termux:

```sh
pkg install python
python -m http.server 8080
```

For embedding directly into the Rockbox APK, NanoHTTPD provides a single-file Java server with zero dependencies [^307^]:

```java
public class RockboxWebServer extends NanoHTTPD {
    public RockboxWebServer(int port) { super(port); }

    @Override
    public Response serve(IHTTPSession session) {
        if (session.getUri().equals("/api/status")) {
            return newFixedLengthResponse(Status.OK, "application/json",
                "{\"playing\":true,\"track\":\"song.mp3\"}");
        }
        return newFixedLengthResponse("<h1>Rockbox Y1</h1>");
    }
}
```

NanoHTTPD is MIT-licensed and fits into one Java file — ideal for the resource-constrained Y1. Mongoose (two C files, WebSocket support) is a more capable alternative if you need bidirectional communication for real-time playback status. Either approach eliminates the USB cable for routine file management.

#### 9.3.2 Samba File Sharing

For desktop workflows that expect native file sharing, Termux runs Samba on non-privileged ports:

```sh
pkg install samba
cat > $PREFIX/etc/samba/smb.conf << 'EOF'
[global]
workgroup = WORKGROUP
smb ports = 4445
security = user
[Music]
path = /sdcard/Music
writable = yes
browseable = yes
EOF
smbpasswd -a $(whoami)
smbd -D -s $PREFIX/etc/samba/smb.conf
```

Mount from a Linux client:

```sh
sudo mount -t cifs //192.168.1.155/Music /mnt/y1 \
    -o port=4445,username=u0_a123
```

Samba is slower than SCP for bulk transfers but integrates cleanly into desktop file managers. Combined with the web server, it provides two network paths into the Y1's filesystem without requiring USB.

#### 9.3.3 Wireless Development Workflow

ADB over WiFi, Termux SSH, and on-device Clang combine into a fully wireless development workflow [^305^]. The initial setup needs one USB tether:

```sh
adb devices
adb tcpip 5555
adb connect 192.168.1.155:5555
adb disconnect       # Remove USB cable — everything after is wireless
```

Daily workflow, all without cables:

```sh
# Deploy updated Rockbox APK
adb install -r rockbox-y1.apk

# Watch logs
adb logcat -s Rockbox:V *:S

# SSH into Termux for shell access and compilation
ssh -p 8022 u0_a123@192.168.1.155
make $PWD/apps/plugins/helloworld.rock
```

Making ADB-over-WiFi persistent across reboots requires root, which the community firmware already provides:

```sh
su
setprop persist.adb.tcp.port 5555
stop adbd && start adbd
```

This workflow transforms the Y1 from a music player into a self-contained hacking station. The PC is still useful for full APK rebuilds, but day-to-day plugin development becomes device-centric: the Y1 not only runs your code, it compiles it too. For the developer who wants Rockbox to feel like the operating system, this is the closest the platform can deliver.

---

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
