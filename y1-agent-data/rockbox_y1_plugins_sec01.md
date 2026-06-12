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
