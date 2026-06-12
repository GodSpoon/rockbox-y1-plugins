# Innioasis Y1 Firmware Architecture Deep Dive

## Complete Analysis: Stock Firmware vs. Rockbox Community ROM

**Research Date:** June 2025
**Device:** Innioasis Y1 MP3 Music Player
**SoC:** MediaTek MT6572
**Original OS:** Android 4.4 KitKat (Linux 3.4.5/3.10.x kernel)

---

## Table of Contents

1. [Executive Summary](#1-executive-summary)
2. [Hardware Platform](#2-hardware-platform)
3. [Stock Firmware Architecture](#3-stock-firmware-architecture)
4. [Rockbox Community ROM](#4-rockbox-community-rom)
5. [Boot Process](#5-boot-process)
6. [Rockbox as Android Application](#6-rockbox-as-android-application)
7. [Root Access & libsuperuser](#7-root-access--libsuperuser)
8. [Audio Pipeline](#8-audio-pipeline)
9. [Input Pipeline](#9-input-pipeline)
10. [Display Pipeline](#10-display-pipeline)
11. [Storage Architecture](#11-storage-architecture)
12. [Dual Boot Mechanism](#12-dual-boot-mechanism)
13. [Firmware Images & Partitions](#13-firmware-images--partitions)
14. [Updater Tool Architecture](#14-updater-tool-architecture)
15. [Kernel Analysis](#15-kernel-analysis)
16. [Android Services](#16-android-services)
17. [Feature Comparison Matrix](#17-feature-comparison-matrix)
18. [Modification Potential](#18-modification-potential)
19. [Source Citations](#19-source-citations)

---

## 1. Executive Summary

The Innioasis Y1 is a ~$40 MP3 player built on the MediaTek MT6572 platform, running a heavily customized Android 4.4 KitKat system. The device ships with a custom Android skin ("Y1 System Menu") that presents a click-wheel UI reminiscent of classic iPods. The community has developed a complete alternative firmware called **Project Gallagher** (also referred to as **rockbox-y1**), which replaces the stock Android experience with **Rockbox** -- a 23-year-old open-source firmware project ported to run as an Android native application.

Unlike traditional Rockbox installations that replace the device's bootloader and firmware directly, the Y1's Rockbox implementation is architecturally unique: **it runs as a native C application inside Android, using SDL for portability, while leveraging root access via libsuperuser to modify system-level behavior**. The community ROM combines a pre-rooted Android system with the Rockbox APK set as the default launcher, creating the illusion of a firmware replacement while Android continues to run underneath.

---

## 2. Hardware Platform

### 2.1 SoC: MediaTek MT6572

| Specification | Detail |
|--------------|--------|
| **CPU** | Dual-core ARM Cortex-A7 @ 1.0-1.2 GHz |
| **GPU** | ARM Mali-400 @ 500 MHz |
| **Process** | 28nm |
| **RAM** | 256-512 MB LPDDR2 |
| **Storage** | 64-128GB eMMC (soldered, not microSD) |
| **Display** | 2.4" TFT LCD, 480x360 px |
| **Bluetooth** | 4.2 (via integrated MT6572 BT) |
| **Wi-Fi** | Not enabled on Y1 (chip present but unused) |
| **Audio** | SoC-integrated codec (no dedicated DAC) |
| **Battery** | 1250 mAh Li-ion |

### 2.2 Key Hardware Limitations

- **No dedicated Hi-Fi DAC**: Audio output quality is comparable to a mid-range smartphone
- **No physical volume buttons**: All control via scroll wheel
- **Plastic screen**: Prone to scratching
- **Soldered storage**: No microSD slot; requires opening the device to replace the eMMC
- ** mono speaker**: Basic onboard audio output
- **USB-C**: Only supports USB-A to USB-C charging (no USB-C to USB-C)

**Sources:** [NotebookCheck MT6572 Specs](https://www.notebookcheck.net/MediaTek-MT6572-SoC.111468.0.html), [FCC Y1 Manual](https://fcc.report/FCC-ID/2a6dby1/6262706.pdf), [Innioasis Product Page](https://www.innioasis.com/products/y1)

---

## 3. Stock Firmware Architecture

### 3.1 Operating System: Android 4.4 KitKat

The Y1 runs a modified version of **Android 4.4 KitKat** (API level 19) on a **Linux 3.4.5 or 3.10.x kernel**. This is typical for MT6572 devices from the 2014-2016 era. The Android build is heavily customized by Innioasis to function as a dedicated music player rather than a general-purpose smartphone.

### 3.2 Stock Android Customizations

| Layer | Stock Implementation |
|-------|---------------------|
| **Launcher** | Custom "Y1 System Menu" - a native Android app with iPod-style UI |
| **Package Name** | Unknown custom package (not a standard Android launcher) |
| **Input Method** | Scroll wheel mapped to DPAD_UP/DOWN/LEFT/RIGHT key events |
| **System Apps** | Music player, Audiobook player, FM Radio, Photos viewer, Bluetooth settings |
| **App Store** | None - device does not support installing third-party apps |
| **Google Services** | None (no GMS, no Play Store, no Google account) |
| **Wi-Fi** | Present in hardware, not enabled in software |

### 3.3 Stock UI Features

The stock firmware provides:
- **Music playback** with sorting by artist, album, genre
- **Custom EQ** with 10 presets (Normal, Classical, Dance, Flat, Folk, Heavy Metal, Hip Hop, Jazz, Pop, Rock) + custom EQ
- **Audiobook mode** with A-B repeat, bookmarks, speed control
- **FM Radio** with recording capability (requires wired headset as antenna)
- **Photo viewer** with wallpaper setting
- **Bluetooth 4.2** pairing for headphones/speakers
- **Scroll wheel** for navigation (clockwise=down/right, counterclockwise=up/left)
- **Key lock** to prevent accidental presses
- **Timed shutdown**

### 3.4 Stock Limitations

- **Sorts music by filename** rather than metadata tags (major community complaint)
- **No gapless playback**
- **Limited codec support** compared to Rockbox
- **Cannot install apps** (ADB is available but system is not rooted)
- **Basic EQ** compared to Rockbox's parametric EQ
- **No theme/customization** support

**Sources:** [FCC Y1 Manual](https://fcc.report/FCC-ID/2a6dby1/6262706.pdf), [Y1 User Manual](https://support.innioasis.com/download/user_manual/Y1_Manual-English.pdf), [Reddit Stock vs Rockbox](https://www.reddit.com/r/innioasis/comments/1pffyqg/stock_vs_rockbox_y1/)

---

## 4. Rockbox Community ROM

### 4.1 What is Project Gallagher / rockbox-y1?

**Project Gallagher** (named after the "Slide" team that packages it) is a **community-built ROM** for the Innioasis Y1 that combines:

1. A **pre-rooted, modified Android system image** (based on the stock firmware)
2. The **Rockbox APK** (the `org.rockbox` Android application)
3. **Modified keylayout files** for scroll wheel support
4. **Pre-configured settings** to make Rockbox the default launcher

The ROM is distributed as a `rom.zip` containing:
- `boot.img` - Pre-rooted boot image with recovery
- `system.img` - Modified system partition with Rockbox pre-installed
- `recovery.img` - Custom recovery
- `userdata.img` - Pre-configured user data
- `MT6572_Android_scatter.txt` - SP Flash Tool scatter file
- Download Agent file for MTK protocol

### 4.2 Rockbox-Y1 APK (The Application)

The Rockbox Y1 port is fundamentally an **Android APK** (`rockbox-[240p/360p]-[release].apk`) that:

- Is **~99% C code** (86.9% C, 6.9% C++, 2.0% Assembly) compiled as a native shared library (`librockbox.so`)
- Uses **SDL (Simple DirectMedia Layer)** as the portability abstraction layer
- Runs as an **Android Service** (`RockboxService`) with an **Activity** (`RockboxActivity`)
- Renders to a **SurfaceView** via Android's framebuffer mechanism
- Outputs audio through **AudioTrack** at 44.1kHz stereo 16-bit PCM

### 4.3 ROM Variants

| Variant | Scroll Wheel Voltage | Screen Resolution |
|---------|---------------------|-------------------|
| **Type A** (most common) | 3.0V | 240p or 360p |
| **Type B** | 1.8V | 240p or 360p |

The ROM developer (@rockbox-y1, aka After-Acanthaceae547 on Reddit, aka multiwirth on GitHub) packages the ROM with the appropriate scatter file and device configuration.

### 4.4 Resolution Variants

| Variant | Resolution | Theme Compatibility | Visual Quality |
|---------|-----------|-------------------|----------------|
| **240p** | 320x240 (scaled) | ~2/3 of Rockbox themes work | Slightly blurry, pixelated |
| **360p** | 480x360 native | Limited (MacClassic variants pre-installed) | Crisp, sharp |

**Sources:** [rockbox-y1 GitHub](https://github.com/multiwirth/rockbox-y1), [Innioasis Firmware Downloads](https://innioasis.app/firmware.html), [Innioasis Updater README](https://github.com/y1-community/Innioasis-Updater/blob/main/README.md)

---

## 5. Boot Process

### 5.1 MTK Boot Chain (Both Stock and Rockbox ROM)

```
Power ON
    |
    v
+---+------------------+
|  MTK Preloader        |  <- BootROM (mask ROM, unchangeable)
|  (in SoC)             |     Checks for BROM mode (USB download)
+---+------------------+
    |
    v
+---+------------------+
|  lk.bin (Little Kernel)|  <- MTK bootloader (open source, customizable)
|  Bootloader            |     Initializes DRAM, display, USB
|                        |     Loads kernel + ramdisk from boot.img
+---+------------------+
    |
    v
+---+------------------+
|  Linux Kernel 3.4.5   |  <- Compiled from MTK sources
|  (zImage)             |     Mounts rootfs from ramdisk
|                        |     Initializes MT6572 peripherals
+---+------------------+
    |
    v
+---+------------------+
|  initramfs (rootfs)   |  <- From boot.img
|  /init                |     Mounts system, data, cache partitions
+---+------------------+
    |
    v
+---+------------------+
|  /system/bin/app_process|  <- Android runtime starts
|  Zygote               |     Preloads common Android classes
+---+------------------+
    |
    v
+---+------------------+
|  System Server        |  <- Core Android services
|  (ActivityManager,    |     PackageManager, WindowManager, etc.)
+---+------------------+
    |
    +---> Stock: Custom Y1 Launcher starts
    |
    +---> Rockbox ROM: RockboxActivity starts (set as default launcher)
```

### 5.2 Boot Mode Selection (MTK)

The MT6572 supports multiple boot modes:
- **Normal boot**: Boots from eMMC (standard operation)
- **BROM mode** (USB): Forced by holding specific buttons at power-on; allows flashing via MTK protocol
- **Recovery mode**: Boots recovery.img from recovery partition

### 5.3 BROM Exploit (Key to Modding)

The MT6572 uses MediaTek's **BROM (Boot ROM)** which contains the **kamakiri/xyzz exploit** (also known as the linecode exploit/chimera). This security vulnerability allows unsigned code execution at the bootloader level, which is how:
- The Innioasis Updater can flash custom firmware without OEM signatures
- MTKclient can perform low-level memory reads/writes
- The device can be recovered from "bricked" states

**Sources:** [MTKclient Credits](https://github.com/y1-community/Innioasis-Updater), [XDA MTK-su Article](https://www.xda-developers.com/mediatek-su-rootkit-exploit/)

---

## 6. Rockbox as Android Application

### 6.1 Application Architecture

Rockbox on the Y1 is **NOT a firmware replacement** in the traditional sense. It is a **native Android application** that uses a unique architecture:

```
+----------------------------------------------------------+
|                    Android Framework                       |
|  (ActivityManager, WindowManager, PackageManager)        |
+----------------------------------------------------------+
|                    Rockbox APK                             |
|  +-------------------+  +-----------------------------+  |
|  | RockboxActivity   |  | RockboxService              |  |
|  | (Launcher entry)  |  | (Background service)        |  |
|  +--------+----------+  +--------------+--------------+  |
|           |                            |                 |
|  +--------v----------+  +--------------v--------------+  |
|  | RockboxFramebuffer|  | RockboxPCM (AudioTrack)     |  |
|  | (SurfaceView)     |  | (44.1kHz PCM output)        |  |
|  +--------+----------+  +--------------+--------------+  |
|           |                            |                 |
|  +--------v---------------------------v--------------+  |
|  |           librockbox.so (Native Library)          |  |
|  |  (Core Rockbox firmware compiled for SDL/Android)  |  |
|  +----------------------------------------------------+  |
+----------------------------------------------------------+
|                    SDL for Android                         |
|  (Input, display, audio abstraction layer)               |
+----------------------------------------------------------+
|                    Linux Kernel                            |
+----------------------------------------------------------+
```

### 6.2 Key Java Components

| Java Class | Source File | Purpose |
|-----------|-------------|---------|
| `RockboxActivity` | `RockboxActivity.java` | Main entry point, launcher activity, hosts SurfaceView |
| `RockboxService` | `RockboxService.java` | Background service, loads native library, manages lifecycle |
| `RockboxFramebuffer` | `RockboxFramebuffer.java` | SurfaceView subclass, receives framebuffer from native code |
| `RockboxPCM` | `RockboxPCM.java` | Extends AudioTrack, receives PCM audio data from native code |
| `RockboxKeyboardInput` | `RockboxKeyboardInput.java` | Handles key input events and forwards to native code |
| `RockboxYesno` | `RockboxYesno.java` | Dialog handler for yes/no prompts |

### 6.3 Launcher Replacement Mechanism

Rockbox becomes the default UI through Android's **Home/Launcher** intent system:

1. Rockbox APK declares `CATEGORY_HOME` and `CATEGORY_DEFAULT` in its manifest
2. On first boot after Rockbox installation, Android presents a dialog: "Complete action using..."
3. User selects "Rockbox" and taps "Always"
4. Android sets RockboxActivity as the default handler for `ACTION_MAIN`/`CATEGORY_HOME`
5. All subsequent "home" button presses launch Rockbox instead of the stock UI

The stock firmware remains accessible:
- From Rockbox: `Main Menu > System > Return to Stock Firmware`
- From the community ROM's Rockbox build: Menu option to return to stock

### 6.4 Rockbox APK Manifest

```xml
<activity android:name="RockboxActivity"
          android:launchMode="singleTask"
          android:configChanges="...">
    <intent-filter>
        <action android:name="android.intent.action.MAIN" />
        <category android:name="android.intent.category.LAUNCHER" />
        <category android:name="android.intent.category.HOME" />
        <category android:name="android.intent.category.DEFAULT" />
    </intent-filter>
</activity>
```

### 6.5 Native Library Loading

The `RockboxService.startService()` method:
1. Extracts `libmisc.so` (assets/themes/codecs packaged as a shared library) to `/data/data/org.rockbox/app_rockbox/`
2. Loads `librockbox.so` via `System.loadLibrary("rockbox")`
3. Calls the native `main()` function which starts the Rockbox firmware loop
4. When Rockbox exits, calls `System.exit(0)` to force Android to unload the library

**Sources:** [Rockbox Git - RockboxService.java](https://git.rockbox.org/cgit/rockbox.git/plain/android/src/org/rockbox/RockboxService.java), [Rockbox Git - RockboxActivity.java](https://git.rockbox.org/cgit/rockbox.git/plain/android/src/org/rockbox/RockboxActivity.java)

---

## 7. Root Access & libsuperuser

### 7.1 Root Method: Framaroot

For manual Rockbox installation on stock firmware, root is obtained using **Framaroot 1.9.3**, a one-click rooting application that exploits vulnerabilities in Android's system:

```bash
adb install Framaroot-1.9.3.apk
adb shell monkey -p com.alephzain.framaroot -c android.intent.category.LAUNCHER 1
# User selects "Gandalf" exploit in Framaroot UI
adb reboot
```

Framaroot works by exploiting a **privilege escalation vulnerability** in the Android kernel or system services specific to older Android versions (4.0-4.4) on MediaTek devices.

### 7.2 Community ROM: Pre-Rooted

The Project Gallagher/rockbox-y1 ROM comes **pre-rooted**:
- The `boot.img` contains a kernel with SELinux disabled or in permissive mode
- The `system.img` includes the `su` binary (likely in `/system/xbin/su`)
- Superuser/SuperSU/Magisk app may be pre-installed to manage root requests
- `/system` partition is mounted read-write by default

### 7.3 libsuperuser

Rockbox-y1 uses **Chainfire's libsuperuser** library to execute root commands from within the app:

| Aspect | Detail |
|--------|--------|
| **Library** | `Chainfire/libsuperuser` |
| **Purpose** | Execute shell commands with root privileges from Java/C |
| **Mechanism** | Spawns `su` process, communicates via stdin/stdout pipes |
| **Key API** | `Shell.SU.run(String command)` |

### 7.4 Root Commands Used by Rockbox

The Rockbox Y1 fork uses root access for:
- **Key remapping**: Modifying `/system/usr/keylayout/Generic.kl`
- **Brightness control**: Writing to `/sys/class/leds/lcd-backlight/brightness`
- **Haptic feedback**: Controlling vibration motor via `/sys` interfaces
- **App management**: Disabling/uninstalling stock apps via `pm disable-user`
- **FM radio**: Launching the stock FM radio app via system intents
- **Bluetooth**: Opening Android system settings for Bluetooth pairing
- **Shutdown**: Executing `reboot -p` for power off

**Source:** [rockbox-y1 README](https://github.com/multiwirth/rockbox-y1)

---

## 8. Audio Pipeline

### 8.1 Complete Audio Path (Rockbox)

```
+-------------------------------------------------------------+
| Rockbox Core (C)                                            |
| - Codec decoding (software codecs for FLAC, MP3, OGG, etc.) |
| - DSP chain (EQ, crossfade, replaygain, dithering)          |
| - PCM buffer management                                      |
+-------------------------------------------------------------+
    |
    | Native call (JNI)
    v
+-------------------------------------------------------------+
| RockboxPCM.java                                             |
| - Receives raw PCM byte[] from native code                  |
| - Extends AudioTrack (MODE_STREAM)                          |
| - Config: 44.1kHz, stereo, 16-bit PCM                      |
| - Buffer: 8KB chunks (~125ms)                               |
+-------------------------------------------------------------+
    |
    | Java AudioTrack.write()
    v
+-------------------------------------------------------------+
| Android AudioFlinger (native service)                       |
| - MixerThread (mixes all audio streams)                     |
| - Resampling if needed                                      |
| - Volume control, format conversion                         |
+-------------------------------------------------------------+
    |
    | HAL interface (audio.primary.mt6572.so)
    v
+-------------------------------------------------------------+
| Audio HAL (Hardware Abstraction Layer)                      |
| - MediaTek MT6572 audio driver                             |
| - ALSA/tinyALSA interface                                   |
+-------------------------------------------------------------+
    |
    | Kernel driver
    v
+-------------------------------------------------------------+
| Linux Kernel ALSA                                           |
| - `/dev/snd/pcmC0D0p` (PCM playback device)                 |
| - DMA to audio codec                                        |
+-------------------------------------------------------------+
    |
    | I2S/PCM bus
    v
+-------------------------------------------------------------+
| MT6572 Audio Codec (integrated)                             |
| - Digital-to-analog conversion                              |
| - 3.5mm headphone output / speaker                          |
+-------------------------------------------------------------+
```

### 8.2 RockboxPCM.java Details

```java
public class RockboxPCM extends AudioTrack {
    private static final int streamtype = AudioManager.STREAM_MUSIC;
    private static final int samplerate = 44100;
    private static final int channels = AudioFormat.CHANNEL_OUT_STEREO;
    private static final int encoding = AudioFormat.ENCODING_PCM_16BIT;
    private static final int chunkSize = 
        Math.max(8<<10, getMinBufferSize(samplerate, channels, encoding));
    
    // Uses MODE_STREAM for continuous playback
    // Thread priority: THREAD_PRIORITY_URGENT_AUDIO
}
```

### 8.3 Volume Control Architecture

Rockbox uses a **dual-stage volume control**:
1. **Android stream volume** (coarse, typically 8-15 steps) - controlled via `AudioManager.setStreamVolume()`
2. **PCM volume** (fine, 100 steps) - controlled via `AudioTrack.setStereoVolume()`

This gives the user ~100 distinct volume levels by combining the two.

### 8.4 Native Audio Interface

The native-to-Java audio bridge uses JNI:
- `nativeWrite(byte[] temp, int len)` - called from Java Streamer thread
- The native side fills the `byte[]` buffer with decoded PCM data
- Java then writes this to AudioTrack via `AudioTrack.write(buffer, 0, length)`

**Source:** [Rockbox Git - RockboxPCM.java](https://git.rockbox.org/cgit/rockbox.git/plain/android/src/org/rockbox/RockboxPCM.java)

---

## 9. Input Pipeline

### 9.1 Complete Input Path

```
+-------------------------------------------------------------+
| Physical Input                                              |
| - Scroll wheel (rotary encoder or capacitive)               |
| - Center button (click)                                     |
| - Menu/Back button                                          |
| - Play/Pause button                                         |
| - Previous/Rewind button                                    |
| - Next/Forward button                                       |
+-------------------------------------------------------------+
    |
    | GPIO interrupts
    v
+-------------------------------------------------------------+
| Linux Kernel Input Subsystem                                |
| - GPIO key driver (mediatek/gpio-keys)                      |
| - Generates Linux input events (EV_KEY, EV_REL)             |
| - Key codes: KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT,         |
|   KEY_ENTER, KEY_BACK, KEY_PLAYPAUSE, etc.                  |
+-------------------------------------------------------------+
    |
    | /dev/input/event*
    v
+-------------------------------------------------------------+
| Android InputReader (system_server)                         |
| - Reads from kernel input devices                           |
| - Maps Linux keycodes to Android keycodes                   |
| - KeyLayout: /system/usr/keylayout/Generic.kl              |
+-------------------------------------------------------------+
    |
    | KeyEvent dispatch
    v
+-------------------------------------------------------------+
| SDL for Android                                             |
| - Receives Android KeyEvents                                |
| - Maps to SDL keycodes (SDLK_UP/DOWN/LEFT/RIGHT/etc.)       |
| - Injects into SDL event queue                              |
+-------------------------------------------------------------+
    |
    | SDL_PollEvent()
    v
+-------------------------------------------------------------+
| Rockbox Native Code                                         |
| - Reads SDL events in the main event loop                   |
| - Maps to Rockbox button definitions                        |
| - Processes in button_queue                                 |
+-------------------------------------------------------------+
```

### 9.2 Key Remapping for Y1

The scroll wheel on the Y1 generates Linux input events that must be remapped. The stock `Generic.kl` maps:

| Linux Key | Stock Mapping | Rockbox Remap |
|-----------|--------------|---------------|
| KEY_UP (103) | DPAD_UP | MEDIA_PREVIOUS |
| KEY_DOWN (108) | DPAD_DOWN | MEDIA_NEXT |
| KEY_LEFT (105) | DPAD_LEFT | DPAD_UP |
| KEY_RIGHT (106) | DPAD_RIGHT | DPAD_DOWN |
| MEDIA_NEXT (163) | DPAD_RIGHT | DPAD_RIGHT |
| MEDIA_PREVIOUS (165) | DPAD_LEFT | DPAD_LEFT |

The remapping is done by modifying `/system/usr/keylayout/Generic.kl`:

```bash
adb shell mount -o rw,remount /system
# Swap key 103 and 105 for UP
sed -i '/key 103   DPAD_UP/c\key 105   DPAD_UP' Generic.kl
# Swap key 108 and 106 for DOWN
sed -i '/key 108   DPAD_DOWN/c\key 106   DPAD_DOWN' Generic.kl
# Remap LEFT/RIGHT to media controls
sed -i '/key 105   DPAD_LEFT/c\key 103   MEDIA_PREVIOUS' Generic.kl
sed -i '/key 106   DPAD_RIGHT/c\key 108   MEDIA_NEXT' Generic.kl
```

### 9.3 SDL-to-Rockbox Button Mapping

The Y1-specific Rockbox fork adds custom button mappings:

| Input | Action (Most Screens) | Action (Now Playing) |
|-------|----------------------|----------------------|
| Scroll wheel CW | Down/Right | Volume Up |
| Scroll wheel CCW | Up/Left | Volume Down |
| Center (short) | Accept/Enter | Pause/Play |
| Center (long) | - | Turn off screen |
| Menu/Back | Cancel/Back | Back |
| Prev (hold) | - | Seek backward |
| Next (hold) | - | Seek forward |

**Source:** [rockbox-y1 GitHub Controls](https://github.com/multiwirth/rockbox-y1#controls)

---

## 10. Display Pipeline

### 10.1 Complete Display Path

```
+-------------------------------------------------------------+
| Rockbox Native Code (C)                                     |
| - Internal framebuffer (LCD_WIDTH x LCD_HEIGHT, RGB565)     |
| - SDL surface: SDL_CreateRGBSurface()                       |
| - Drawing operations via SDL/ Rockbox LCD API               |
+-------------------------------------------------------------+
    |
    | JNI callback
    v
+-------------------------------------------------------------+
| RockboxFramebuffer.java                                     |
| - Extends SurfaceView                                       |
| - Implements SurfaceHolder.Callback                         |
| - Receives ByteBuffer containing raw framebuffer data        |
| - Bitmap.createBitmap() with Bitmap.Config.RGB_565          |
| - copyPixelsFromBuffer() to transfer data                    |
+-------------------------------------------------------------+
    |
    | Canvas.drawBitmap()
    v
+-------------------------------------------------------------+
| Android SurfaceFlinger                                      |
| - Compositing engine for all Android surfaces               |
| - Hardware-accelerated composition via Mali-400 GPU         |
+-------------------------------------------------------------+
    |
    | Hardware overlay
    v
+-------------------------------------------------------------+
| Display Controller (MT6572)                                 |
| - LCD controller outputs to panel                            |
| - 2.4" 480x360 TFT LCD panel                                |
+-------------------------------------------------------------+
```

### 10.2 RockboxFramebuffer.java Implementation

```java
public class RockboxFramebuffer extends SurfaceView 
                                 implements SurfaceHolder.Callback {
    private Bitmap btm;
    
    private void update(ByteBuffer framebuffer) {
        SurfaceHolder holder = getHolder();
        Canvas c = holder.lockCanvas();
        if (c == null) return;
        
        btm.copyPixelsFromBuffer(framebuffer);
        synchronized (holder) {
            c.drawBitmap(btm, 0.0f, 0.0f, null);
        }
        holder.unlockCanvasAndPost(c);
    }
    
    public void surfaceChanged(SurfaceHolder holder, int format, 
                               int width, int height) {
        btm = Bitmap.createBitmap(width, height, Bitmap.Config.RGB_565);
        setEnabled(true);
    }
    
    /* Native methods */
    public native void surfaceCreated(SurfaceHolder holder);
    public native void surfaceDestroyed(SurfaceHolder holder);
}
```

### 10.3 Update Strategy

Rockbox supports two framebuffer update modes:
1. **Full update**: `update(ByteBuffer framebuffer)` - redraws entire screen
2. **Dirty rect update**: `update(ByteBuffer framebuffer, Rect dirty)` - redraws only changed region

For the Y1's small 480x360 screen, full updates are fast enough and preferred for simplicity.

### 10.4 Display Configuration

| Parameter | Value |
|-----------|-------|
| LCD resolution | 480x360 px |
| Color depth | 16-bit (RGB565) |
| Pixel format | `Bitmap.Config.RGB_565` |
| SDL target | `--target=sdlapp` |
| LCD width | `--lcdwidth=480` (360p) or `--lcdwidth=320` (240p) |
| LCD height | `--lcdheight=360` (360p) or `--lcdheight=240` (240p) |

**Source:** [Rockbox Git - RockboxFramebuffer.java](https://git.rockbox.org/cgit/rockbox.git/plain/android/src/org/rockbox/RockboxFramebuffer.java)

---

## 11. Storage Architecture

### 11.1 Storage Hierarchy

```
/dev/block/mmcblk0 (64-128GB eMMC)
    |
    +-- p1: boot         (boot.img - kernel + ramdisk)
    +-- p2: recovery     (recovery.img - recovery OS)
    +-- p3: system       (system.img - Android OS, read-only)
    +-- p4: cache        (temporary data, OTA updates)
    +-- p5: userdata     (/data partition - apps, settings, databases)
    +-- p6: misc         (bootloader messages)
    +-- p7: fat/storage  (shared partition - music, photos, exposed via USB)
```

### 11.2 Rockbox Data Locations

| Path | Contents |
|------|----------|
| `/data/data/org.rockbox/` | App private data (databases, shared_prefs) |
| `/data/data/org.rockbox/app_rockbox/` | Extracted Rockbox resources from `libmisc.so` |
| `/data/data/org.rockbox/app_rockbox/rockbox/` | Core Rockbox files (rocks, viewers) |
| `/data/data/org.rockbox/lib/librockbox.so` | Main native library |
| `/data/data/org.rockbox/lib/libmisc.so` | Resources packaged as .so |
| `/sdcard/rockbox/` or `/sdcard/.rockbox/` | User data: themes, fonts, config.cfg |
| `/sdcard/Music/` | Music files (user-managed) |

### 11.3 Rockbox Configuration

```
/sdcard/rockbox/config.cfg          # Main configuration
/sdcard/rockbox/themes/             # Theme files
/sdcard/rockbox/rocks/              # Plugins (viewers, games)
/sdcard/rockbox/codecs/             # Audio codecs
/sdcard/rockbox/langs/              # Language files
/sdcard/rockbox/fonts/              # Custom fonts
/sdcard/rockbox/backdrops/          # Backdrop images
/sdcard/rockbox/database.idx        # Music database index
```

### 11.4 USB Mass Storage Mode

When connected via USB-C:
1. Y1 presents as USB Mass Storage device (not MTP)
2. The shared FAT partition is exposed to the host computer
3. User copies music directly to the exposed drive
4. On disconnect, the Y1 rescans the media library

### 11.5 Storage Caveats

- The eMMC is **soldered** -- not replaceable without opening the device
- No microSD expansion slot
- Database rebuild may be required after bulk music transfers
- Rockbox uses `/sdcard/rockbox/` as its primary data directory on Android

**Sources:** [Reddit - Rockbox doesn't populate](https://www.reddit.com/r/innioasis/comments/1odegg7/rockbox_doesnt_populate_on_device/), [Y1 Storage Fix Guide](https://www.patreon.com/posts/fix-your-y1-no-146837753)

---

## 12. Dual Boot Mechanism

### 12.1 How Dual Boot Works

The Y1 does **NOT** have a true dual-boot bootloader. Instead, "dual boot" is implemented at the Android application layer:

**Stock firmware + Rockbox APK:**
1. Android boots normally with the stock system
2. Rockbox APK is installed and set as default launcher
3. Rockbox UI appears to be "the OS"
4. User can "return to stock" by exiting Rockbox (which launches the stock launcher)

**Community ROM:**
1. Pre-rooted Android boots
2. Rockbox is pre-installed and pre-configured as the default launcher
3. Stock apps may be disabled/removed
4. Rockbox has a menu option to "Return to Stock Firmware"

### 12.2 Switching Between Stock and Rockbox

| Direction | Method |
|-----------|--------|
| **Stock -> Rockbox** | Menu button + Play/Pause button simultaneously (hold 15 seconds) |
| **Rockbox -> Stock** | Main Menu > System > Return to Stock Firmware |

From Reddit user reports:
> "Stock -> Rockbox: Press the top button; Back (Menu) first and hold it, then hold the play/pause button at the same time as Back. Continue this..."

> "Have you tried holding the menu/back + play/pause button for 15 seconds? This worked for me when I was using rockbox."

### 12.3 Technical Reality

The "dual boot" is really just **two Android launchers** -- the stock Y1 UI and Rockbox compete for the HOME intent. When you "boot to Rockbox", Android has already fully booted; Rockbox is simply the app that receives the HOME intent.

**Sources:** [Reddit - Switching between Rockbox and Stock](https://www.reddit.com/r/innioasis/comments/1rqlf0z/y1_switching_between_rockbox_and_stock/), [Reddit - How to switch](https://www.reddit.com/r/innioasis/comments/1nk8hxm/how_to_switch_between_stock_and_rockbox_on_the_y1/)

---

## 13. Firmware Images & Partitions

### 13.1 Standard MT6572 Partition Layout

Based on the scatter file (`MT6572_Android_scatter.txt`) used by SP Flash Tool:

| Partition | Image File | Size (typical) | Purpose |
|-----------|-----------|---------------|---------|
| **PRELOADER** | `preloader.bin` | ~128KB | MTK BootROM -> loads LK |
| **MBR** | `MBR` | 512B | Master Boot Record |
| **EBR1** | `EBR1` | 512B | Extended Boot Record |
| **UBOOT** | `lk.bin` | ~256KB | Little Kernel bootloader |
| **BOOTIMG** | `boot.img` | ~8-16MB | Kernel (zImage) + ramdisk |
| **RECOVERY** | `recovery.img` | ~8-16MB | Recovery kernel + ramdisk |
| **SEC_RO** | `secro.img` | ~256KB | Security region (IMEI, etc.) |
| **LOGO** | `logo.bin` | ~1MB | Boot logo bitmap |
| **ANDROID** | `system.img` | ~400-600MB | Android system partition |
| **CACHE** | `cache.img` | ~50-100MB | Temporary/cache data |
| **USRDATA** | `userdata.img` | Remainder | User data, apps, media |

### 13.2 Image Formats

| Image | Format | Notes |
|-------|--------|-------|
| `boot.img` | Android bootimg | Kernel + ramdisk, standard Android format |
| `system.img` | ext4 or squashfs | Read-only system partition |
| `recovery.img` | Android bootimg | Recovery mode kernel |
| `lk.bin` | Binary | MediaTek Little Kernel |
| `preloader.bin` | Binary | Loaded by BootROM |

### 13.3 Scatter File

The scatter file tells SP Flash Tool how to flash each image to the correct eMMC offset:

```
PARTITION: PRELOADER
    file: preloader.bin
    is_download: true
    
PARTITION: BOOTIMG
    file: boot.img
    is_download: true
    
PARTITION: ANDROID
    file: system.img
    is_download: true
    ...
```

**Sources:** [Innioasis Updater README](https://github.com/y1-community/Innioasis-Updater/blob/main/README.md), [Reddit Manual Flashing Guide](https://www.reddit.com/r/innioasis/comments/1qinqbc/innioasis_y1_manual_firmware_flashing_guide/)

---

## 14. Updater Tool Architecture

### 14.1 Innioasis Updater

The **Innioasis Updater** (formerly "Y1 Helper") is a Python-based GUI application that serves as a one-click firmware installer:

| Aspect | Detail |
|--------|--------|
| **Developer** | Ryan Specter (Team Slide) |
| **Language** | Python (with PyQt/PySide GUI) |
| **IDE** | Cursor |
| **Backend** | MTKclient (by bkerler) + SP Flash Tool |
| **Platforms** | Windows (best support), macOS, Linux |

### 14.2 Architecture

```
+-------------------------------------------------------------+
| Innioasis Updater GUI (Python/Qt)                           |
| - Firmware catalog (downloads from GitHub releases)          |
| - Device detection (ADB, USB storage, DFU)                  |
| - Theme installation                                         |
| - File transfer (Smart Drop)                                 |
+-------------------------------------------------------------+
    |
    +-- USB Storage Mode --> File copy to /sdcard
    |
    +-- ADB Mode --> adb install, adb shell commands
    |
    +-- DFU Mode (powered off) -->
        |
        v
+-------------------------------------------------------------+
| MTKclient (Python)                                          |
| - Exploits MTK BROM via USB                                |
| - Read/Write eMMC at block level                            |
| - No bootloader unlock needed                               |
+-------------------------------------------------------------+
    |
    v
+-------------------------------------------------------------+
| SP Flash Tool (Windows, optional)                           |
| - MTK's official flashing tool                              |
| - Uses scatter file for partition mapping                   |
| - USB driver: MTK USB Driver                                |
+-------------------------------------------------------------+
```

### 14.3 Flashing Methods

| Method | When Used | Speed |
|--------|-----------|-------|
| **Fast Update** | Already rooted, Rockbox installed | <5 minutes |
| **Install/Restore** | Fresh install, bricked recovery | 10-15 minutes |
| **Smart Drop** | File/theme transfers | Variable |

### 14.4 Firmware Catalog

Updater reads from `slidia_manfiest.xml` to list available firmwares:
- **Factory Software**: Official Innioasis firmware releases (OS 3.0.2, 3.0.7, etc.)
- **Rockbox ROM**: Community builds (stable/nightly, 240p/360p, Type A/B)
- **Themes**: Visual themes for both stock and Rockbox

### 14.5 DFU Mode

For full firmware reflash:
1. Power off the Y1 completely
2. Connect USB cable
3. Updater detects the MTK Preloader via USB
4. Updater uses MTKclient to write firmware images directly to eMMC
5. Device reboots automatically

**Sources:** [Innioasis Updater GitHub](https://github.com/y1-community/Innioasis-Updater), [Innioasis Troubleshooting Guide](https://innioasis.app/Troubleshooting/)

---

## 15. Kernel Analysis

### 15.1 Kernel Version

| Parameter | Value |
|-----------|-------|
| **Base version** | Linux 3.4.5 or 3.10.x |
| **MTK modifications** | MediaTek proprietary drivers (LCM, touchscreen, audio, PMIC) |
| **Source availability** | Partial (MTK GPL compliance releases) |
| **Defconfig** | `mt6572_debug_defconfig` or similar |

### 15.2 Key Kernel Modules

| Module | Purpose |
|--------|---------|
| `mtk_pwm` | PWM for backlight control |
| `mtk_leds` | LED/backlight driver |
| `gt9xx` | Goodix touchscreen/touchpad controller |
| `mtk-sdcard` | eMMC/SD card driver |
| `mtk-btcvsd` | Bluetooth audio driver |
| `mt6572-audio` | Audio codec driver |

### 15.3 Kernel Modifications in Community ROM

The rockbox-y1 community ROM may include kernel modifications:
- **SELinux disabled or permissive**: Required for root access
- **ADB over USB**: Always enabled for debugging
- **Init.d support**: May be added for startup scripts
- **Governor tweaks**: CPU governor adjustments for battery life

### 15.4 Wi-Fi Status

Despite the MT6572 having integrated Wi-Fi:
- **Stock firmware**: Wi-Fi is NOT enabled
- **Rockbox ROM**: Wi-Fi is NOT enabled (planned but not implemented)
- The hardware combo chip (Wi-Fi/BT/FM) is present but only Bluetooth is utilized
- Community efforts to port Wi-Fi from other MT6572 ROMs are ongoing

**Source:** [Reddit Wi-Fi Porting Request](https://www.reddit.com/r/androidafterlife/comments/1lw8yno/can_someone_help_us_port_wifi_functionality_from/)

---

## 16. Android Services

### 16.1 Background Services (Stock)

A typical Android 4.4 system on MT6572 runs these services:

| Service | Purpose | Can Disable? |
|---------|---------|-------------|
| `system_server` | Core Android services | No |
| `SurfaceFlinger` | Display compositing | No |
| `AudioFlinger` | Audio mixing/routing | No |
| `MediaServer` | Media playback service | No |
| `rild` | RIL (Radio Interface) - cellular | Yes (unused on Y1) |
| `bluetoothd` | Bluetooth stack | No (needed for BT audio) |
| `wpa_supplicant` | Wi-Fi | Yes (Wi-Fi disabled) |
| `netd` | Network management | Partial |
| `zygote` | App process launcher | No |
| `servicemanager` | Binder service registry | No |

### 16.2 Service Optimization in Rockbox ROM

The community ROM attempts to optimize battery life by:
- Disabling cellular/RIL services (device has no cellular radio)
- Disabling Wi-Fi services
- Disabling location/GPS services
- Disabling Google services (not present on stock either)
- Reducing background app activity

### 16.3 Rockbox Service Lifecycle

```
RockboxService (Android Service)
    |
    +-- START_STICKY (restarts if killed by system)
    |
    +-- Loads librockbox.so via System.loadLibrary()
    |
    +-- Starts native Rockbox thread (calls main())
    |
    +-- Runs foreground with notification (prevents killing)
    |
    +-- Handles media button events (headphone remote controls)
    |
    +-- On exit: calls System.exit(0) to force library reload
```

**Source:** [Rockbox Git - RockboxService.java](https://git.rockbox.org/cgit/rockbox.git/plain/android/src/org/rockbox/RockboxService.java)

---

## 17. Feature Comparison Matrix

### 17.1 Detailed Comparison

| Feature | Stock Firmware | Rockbox Community ROM | Winner |
|---------|---------------|----------------------|--------|
| **Base OS** | Android 4.4 KitKat | Android 4.4 KitKat (pre-rooted) | Tie |
| **UI Style** | iPod-style click wheel menu | Classic Rockbox UI (themeable) | Rockbox |
| **Codec Support** | 21 formats (MP3, FLAC, WAV, etc.) | 30+ formats (including more obscure codecs) | Rockbox |
| **Gapless Playback** | No | Yes | Rockbox |
| **EQ** | 10 presets + custom 5-band | Parametric EQ, crossfeed, dithering, stereo width | Rockbox |
| **Theme Support** | Wallpaper only | 1000+ themes (240p compat) | Rockbox |
| **Max Volume Limit** | No | Yes | Rockbox |
| **ReplayGain** | No | Yes | Rockbox |
| **Crossfade** | No | Yes | Rockbox |
| **Database Sorting** | By filename only | By artist, album, genre, year, composer, rating | Rockbox |
| **Playlist Management** | Basic | Advanced (dynamic playlists, queue) | Rockbox |
| **Bluetooth** | 4.2 (SBC) | 4.2 (SBC) | Tie |
| **Wi-Fi** | No | No | Tie |
| **FM Radio** | Yes (with recording) | Yes (launches stock FM app) | Stock |
| **Video Playback** | Yes (limited formats) | No (not supported in Rockbox) | Stock |
| **Audiobook Support** | A-B repeat, bookmarks | Yes + speed control | Rockbox |
| **Photo Viewer** | Yes | No | Stock |
| **Battery Life** | 25-35 hours claimed | Slightly worse (Android services still run) | Stock |
| **App Installation** | Not supported | Via ADB (rooted) | Rockbox |
| **Customization** | Limited | Extensive | Rockbox |
| **Stability** | Stable (official) | Occasional crashes (community) | Stock |
| **Scroll Wheel Feel** | Hardware-mapped | Software-remapped (haptic vibration option) | Rockbox |

### 17.2 Summary Verdict

| Use Case | Recommendation |
|----------|---------------|
| ** Casual listening, simplicity** | Stock firmware |
| **Audiophile features, customization** | Rockbox ROM |
| **Format compatibility** | Rockbox ROM |
| **Gapless playback** | Rockbox ROM |
| **Battery life priority** | Stock firmware |
| **Video playback** | Stock firmware |
| **Theme customization** | Rockbox ROM |

---

## 18. Modification Potential

### 18.1 Modification Layers

| Layer | What's Possible | Difficulty |
|-------|----------------|------------|
| **Kernel** | Custom kernel compile, governor tweaks, Wi-Fi enable, DAC tuning | Hard - requires MTK sources |
| **System Partition** | Remove bloatware, add init.d scripts, modify build.prop, change default apps | Medium - ROM rebuild needed |
| **Recovery** | Custom TWRP recovery, backup/restore | Medium |
| **Rockbox App** | Theme creation, plugin development, C code modifications | Easy-Medium |
| **Configuration** | Key remapping, settings tweaks, database options | Easy |
| **Plugins** | Rockbox has a plugin API for games, viewers, tools | Medium |

### 18.2 Specific Modification Ideas

| Mod | Description | Approach |
|-----|-------------|----------|
| **Enable Wi-Fi** | Port Wi-Fi driver from other MT6572 ROM | Kernel-level, requires driver移植 |
| **Add volume buttons** | Hardware mod - solder buttons to GPIO points | Hardware modification |
| **Better DAC** | External USB DAC via USB-C OTG | Kernel USB audio support |
| **Custom boot logo** | Replace `logo.bin` in ROM | Rebuild ROM zip |
| **New codecs** | Compile additional Rockbox codecs | Rebuild Rockbox APK |
| **Theme porting** | Convert iPod themes to 360p | Edit .wps, .sbs, .cfg files |
| **Podcast support** | RSS feed downloader | Rockbox plugin development |
| **Airplane mode toggle** | Disable BT for battery savings | Already in Rockbox settings |

### 18.3 Development Environment

To build Rockbox for the Y1:
```bash
# 1. Clone the rockbox-y1 fork
git clone https://github.com/multiwirth/rockbox-y1.git
cd rockbox-y1

# 2. Set up Android NDK (r10e or compatible)
export NDK_PATH=/path/to/android-ndk

# 3. Configure for SDL app target
mkdir build && cd build
../tools/configure --target=sdlapp --type=N --lcdwidth=480 --lcdheight=360

# 4. Build
make && make zip

# 5. Install APK
adb install rockbox.apk
```

### 18.4 Safety Considerations

- **Brick risk**: Low with MT6572 BROM exploit (always recoverable)
- **Backup**: Use Updater to backup current firmware before flashing
- **eMMC wear**: Frequent flashing may wear the soldered eMMC
- **Battery**: Always flash with adequate battery charge

---

## 19. Source Citations

### Primary Sources

1. **Rockbox Y1 Fork (GitHub)** - `https://github.com/multiwirth/rockbox-y1`
   - Forked from `https://github.com/rockbox-y1/rockbox`
   - Y1-specific modifications, README with installation instructions

2. **Innioasis Updater (GitHub)** - `https://github.com/y1-community/Innioasis-Updater`
   - Official firmware installation tool
   - ROM catalog, flashing documentation

3. **Rockbox Source Code (Git)** - `https://git.rockbox.org/cgit/rockbox.git/`
   - `android/src/org/rockbox/RockboxService.java` - Service architecture
   - `android/src/org/rockbox/RockboxFramebuffer.java` - Display pipeline
   - `android/src/org/rockbox/RockboxPCM.java` - Audio pipeline
   - `android/src/org/rockbox/RockboxActivity.java` - Launcher activity

4. **Innioasis Official Firmware Downloads** - `https://innioasis.app/firmware.html`
   - Stock firmware releases
   - Rockbox ROM downloads
   - Installation guides

5. **MT6572 SoC Specifications** - `https://www.notebookcheck.net/MediaTek-MT6572-SoC.111468.0.html`
   - CPU: Dual-core Cortex-A7 @ 1.0-1.2 GHz
   - GPU: Mali-400
   - 28nm process

6. **FCC Y1 Manual** - `https://fcc.report/FCC-ID/2a6dby1/6262706.pdf`
   - Hardware specifications
   - Button mappings
   - Feature documentation

7. **Y1 User Manual** - `https://support.innioasis.com/download/user_manual/Y1_Manual-English.pdf`
   - UI walkthrough
   - Settings documentation

### Community Sources

8. **r/innioasis Subreddit** - Multiple posts:
   - Stock vs Rockbox comparison: `https://www.reddit.com/r/innioasis/comments/1pffyqg/stock_vs_rockbox_y1/`
   - Switching between Rockbox and Stock: `https://www.reddit.com/r/innioasis/comments/1rqlf0z/y1_switching_between_rockbox_and_stock/`
   - Manual flashing guide: `https://www.reddit.com/r/innioasis/comments/1qinqbc/innioasis_y1_manual_firmware_flashing_guide/`
   - Rockbox doesn't populate fix: `https://www.reddit.com/r/innioasis/comments/1odegg7/rockbox_doesnt_populate_on_device/`

9. **Joel Chrono's Blog** - `https://joelchrono.xyz/blog/rockbox-innioasis-y1-install-stuff-ramble/`
   - Installation experience
   - Community tool observations

10. **Joel Chrono's Y1 Review** - `https://joelchrono.xyz/blog/innioasis-y1-review/`
    - Hardware assessment
    - Bluetooth and storage limitations

11. **Head-Fi Thread** - `https://www.head-fi.org/threads/innioasis-y1-ipod-clone-with-rockbox-support.978265/`
    - Bluetooth support discussion

12. **Framaroot XDA Thread** - `https://xdaforums.com/t/root-framaroot-a-one-click-apk-to-root-some-devices.2130276/`
    - Root exploit for manual installation

13. **MTK-su Article (XDA)** - `https://www.xda-developers.com/mediatek-su-rootkit-exploit/`
    - MediaTek security vulnerabilities

### Technical Sources

14. **Rockbox Android Port Wiki** - `https://www.rockbox.org/wiki/AndroidPort`
    - Original Android port documentation

15. **SDL on Android Documentation** - `https://wiki.libsdl.org/SDL2/Android`
    - SDL Android build instructions

16. **Chainfire libsuperuser** - `https://github.com/Chainfire/libsuperuser`
    - Root command execution library

17. **MTKclient (GitHub)** - `https://github.com/bkerler/mtkclient`
    - MTK BROM exploitation tool
    - Credits: bkerler, kamakiri [xyzz], linecode exploit [chimera]

18. **Kaeru Issue #36 (MT6572)** - `https://github.com/R0rt1z2/kaeru/issues/36`
    - MT6572-specific Android compatibility issues

19. **Y1 Community GitHub Organization** - `https://github.com/y1-community`
    - Updater, stock firmware repository, APKs, themes

---

## Appendix A: Glossary

| Term | Definition |
|------|-----------|
| **APK** | Android Package Kit - application distribution format |
| **BROM** | Boot ROM - mask-programmed ROM in SoC, unchangeable |
| **DFU** | Device Firmware Update - USB-based flashing mode |
| **eMMC** | Embedded MultiMediaCard - soldered flash storage |
| **HAL** | Hardware Abstraction Layer - Android's hardware interface |
| **JNI** | Java Native Interface - Java/C interoperability |
| **LK** | Little Kernel - MediaTek's bootloader |
| **PCM** | Pulse Code Modulation - raw digital audio format |
| **SDL** | Simple DirectMedia Layer - cross-platform multimedia library |
| **SP Flash Tool** | Smart Phone Flash Tool - MediaTek's official flashing utility |
| **Scatter file** | Text file defining partition layout for MTK flashing |
| **SoC** | System on Chip - integrated processor |
| **SurfaceFlinger** | Android's display compositing service |
| **TWRP** | Team Win Recovery Project - custom recovery |

## Appendix B: File Paths Reference

| Path | Description |
|------|-------------|
| `/data/data/org.rockbox/` | Rockbox app data |
| `/data/data/org.rockbox/app_rockbox/rockbox/` | Extracted Rockbox resources |
| `/sdcard/rockbox/` or `/sdcard/.rockbox/` | User data (themes, config) |
| `/system/usr/keylayout/Generic.kl` | Android keylayout file |
| `/sys/class/leds/lcd-backlight/brightness` | Backlight control |
| `/dev/block/mmcblk0` | eMMC block device |
| `/dev/input/event*` | Input event devices |
| `/dev/snd/pcmC0D0p` | PCM audio playback device |

---

*Document compiled from 20+ web searches, direct source code examination, and community documentation analysis.*
