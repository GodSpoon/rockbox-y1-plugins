# Innioasis Y1: Complete Hardware Specifications & Firmware Architecture

## Table of Contents

1. [System Overview](#1-system-overview)
2. [Core Processing Platform](#2-core-processing-platform)
3. [Memory & Storage](#3-memory--storage)
4. [Display Subsystem](#4-display-subsystem)
5. [Input Devices](#5-input-devices)
6. [Audio Subsystem](#6-audio-subsystem)
7. [Wireless & RF](#7-wireless--rf)
8. [Power Management](#8-power-management)
9. [Physical Interfaces](#9-physical-interfaces)
10. [PCB Layout & Construction](#10-pcb-layout--construction)
11. [Stock Firmware Architecture](#11-stock-firmware-architecture)
12. [Rockbox Community ROM Architecture](#12-rockbox-community-rom-architecture)
13. [Signal Flow Diagrams](#13-signal-flow-diagrams)
14. [Stock vs Rockbox Comparison](#14-stock-vs-rockbox-comparison)
15. [Bill of Materials](#15-bill-of-materials)

---

## 1. System Overview

The Innioasis Y1 is a budget digital audio player (DAP) built around the MediaTek MT6572 smartphone SoC, a 2013-era chip originally designed for entry-level 3G handsets. The device retails for approximately $40 USD and is designed to emulate the form factor and user experience of the Apple iPod Classic, featuring a physical scroll wheel, color display, and dedicated music playback controls.

### 1.1 System Architecture Block Diagram

```
+==============================================================================+
|                           INNIOASIS Y1 SYSTEM ARCHITECTURE                   |
+==============================================================================+
|                                                                              |
|   +------------------+        SPI/I2C         +-------------------------+   |
|   |  MediaTek MT6572 |<--------------------->|   MT6323 PMIC             |   |
|   |                  |                       |  (Power + Audio Codec    |   |
|   |  Dual Cortex-A7  |                       |   + Battery Charger      |   |
|   |  @ 1.0-1.2 GHz   |                       |   + 23 LDO Regulators)   |   |
|   |  Mali-400 MP1    |                       +------------+--------------+   |
|   |  28nm Process    |                                    |                 |
|   +--+----------+--+                                     |                 |
|      |          |                    +-------------------v--------------+  |
|      |          |                    |  AUDIO SUBSYSTEM                  |  |
|      |          | MIPI DSI           |  * DAC (integrated, 24-bit)      |  |
|      |          v                    |  * HP Amp (Class AB/D)            |  |
|      |    +------------+             |  * Speaker Driver (0.7W mono)     |  |
|      |    | 2.4" TFT   |             |  * 3.5mm Headphone Jack           |  |
|      |    | 480x360    |             |  * Microphone Input               |  |
|      |    | No Touch   |             +-------------------^--------------+  |
|      |    +------------+                                 |                 |
|      |                                                   | I2S             |
|      | LPDDR2                            +----------------v--------------+  |
|      v                                   | MT6627 4-in-1 Connectivity   |  |
|   +---------+                            |  * Bluetooth 4.2              |  |
|   | 256 MB  |                            |  * WiFi 802.11b/g/n           |  |
|   | LPDDR2  |                            |  * FM Radio 65-108MHz         |  |
|   +---------+                            |  * GPS (unused)               |  |
|                                          +----------------+--------------+  |
| SD/MMC Interface                                          |                 |
|      v                                                    | BT/WiFi/FM     |
|   +---------+          GPIO                    +----------v---------+      |
|   | microSD |<---------+--------------------->| PCB Trace Antenna  |      |
|   | 64-128GB|          |                       +--------------------+      |
|   +---------+          |                                                    |
|              +---------+---------+  +------------------+  +--------------+  |
|              | Click Wheel       |  | Haptic ERM Motor |  | USB-C 2.0    |  |
|              | (Rotary Encoder)  |  | (Coin Type 10mm) |  | (480 Mbps)   |  |
|              +-------------------+  +------------------+  +--------------+  |
|                                                                              |
|   +-------------------+  +-------------------+  +---------------------+     |
|   | 1250 mAh Li-ion   |  | Pinhole Reset     |  | Headphone = FM Ant  |     |
|   | Battery (3.7V)    |  | Button            |  | (Shared Antenna)    |     |
|   +-------------------+  +-------------------+  +---------------------+     |
|                                                                              |
+==============================================================================+
```

### 1.2 At-a-Glance Specifications

| Parameter | Specification |
|-----------|--------------|
| **Dimensions** | 91 x 51 x 14 mm (estimated from iPod Classic form factor) |
| **Weight** | ~90g |
| **Body Material** | Plastic (ABS/polycarbonate blend) |
| **Screen** | 2.4" TFT color LCD, 480 x 360 pixels, no touch |
| **CPU** | MediaTek MT6572, dual-core ARM Cortex-A7 @ 1.0-1.2 GHz |
| **GPU** | ARM Mali-400 MP1 @ 500 MHz |
| **RAM** | 256 MB LPDDR2 |
| **Storage** | 64 GB or 128 GB internal microSD (user-replaceable) |
| **Battery** | 1250 mAh Li-ion, ~25-40 hours playback |
| **DAC** | MT6323 PMIC integrated codec (no dedicated DAC) |
| **Bluetooth** | 4.2, SBC codec only |
| **WiFi** | 802.11b/g/n capable (disabled in firmware) |
| **FM Radio** | 87.5-108 MHz, headphone-as-antenna |
| **USB** | USB 2.0 via USB-C connector, mass storage mode |
| **Operating System** | Android 4.4 KitKat (stock); Rockbox community ROM |
| **Retail Price** | ~$35-50 USD |

---

## 2. Core Processing Platform

### 2.1 Application Processor: MediaTek MT6572

| Attribute | Specification |
|-----------|--------------|
| **Part Number** | MediaTek MT6572 (MT6572A) |
| **Process Node** | 28nm TSMC HPM |
| **Package** | FC-BGA, 12mm x 12mm |
| **CPU** | Dual-core ARM Cortex-A7 MPCore |
| **CPU Frequency** | Up to 1.2 GHz (DVFS: 1.05V - 1.26V) |
| **L1 Cache** | 32 KB I-Cache + 32 KB D-Cache per core |
| **L2 Cache** | 256 KB unified |
| **SIMD** | NEON with SIMDv2/VFPv4 |
| **GPU** | ARM Mali-400 MP1 (Utgard) @ 500 MHz |
| **GPU API** | OpenGL ES 2.0 |
| **Memory Controller** | 32-bit LPDDR2, up to 667 MHz |
| **Storage Controller** | SD/MMC, eMMC 4.5 boot |
| **Display Interface** | MIPI DSI up to 960 x 540 (qHD) |
| **Video Decode** | Hardware H.264/MPEG-4/3GP up to 720p30 |
| **Camera ISP** | Up to 5 MP |
| **USB** | USB 2.0 High-Speed (480 Mbps), OTG optional |
| **Cellular Modem** | HSPA+/TD-SCDMA (present but unused on Y1) |

The MT6572 was the world's first 28nm entry-level dual-core smartphone SoC when announced in May 2013. In the Y1, the cellular modem is either disabled or not connected, as the device has no cellular functionality. The SoC provides more than adequate processing power for audio decoding, UI rendering, and even emulation of retro gaming consoles.

### 2.2 SoC Interconnects

| Interface | Connected To | Purpose |
|-----------|-------------|---------|
| **SPI/I2C** | MT6323 PMIC | Power management, audio codec control |
| **MIPI DSI** | LCD panel | Display output |
| **SD/MMC** | Internal microSD card | Mass storage |
| **USB 2.0** | USB-C connector | Charging + data |
| **I2S/PCM** | MT6323 audio codec | Digital audio |
| **GPIO** | Click wheel, buttons, haptic motor | User input/output |
| **PCIe (internal)** | MT6627 connectivity chip | BT/WiFi/FM/GPS |

---

## 3. Memory & Storage

### 3.1 RAM: 256 MB LPDDR2

| Parameter | Specification |
|-----------|--------------|
| **Type** | LPDDR2 (Low-Power DDR2 SDRAM) |
| **Capacity** | 256 MB |
| **Bus Width** | 32-bit, single channel |
| **Data Rate** | Up to 667 MHz (typically 266 MHz in cost-optimized devices) |
| **Package** | PoP (Package-on-Package) stacked with MT6572, or adjacent BGA |
| **Bandwidth** | ~2.1 GB/s theoretical at 533 MHz |

The 256 MB of RAM is shared between the Android operating system (~80-120 MB), Rockbox application (~40-60 MB), and plugin execution space (up to 128 MB allocated in the Y1 fork). This is sufficient for audio playback and light emulation, but constrains large game ROMs and complex applications.

### 3.2 Storage: Internal microSD Card (User-Replaceable)

**Critical Finding**: The Y1 does NOT use soldered NAND flash or eMMC. Instead, it uses a physically removable microSD card in an internal slot.

| Parameter | Specification |
|-----------|--------------|
| **Type** | microSD card (removable, swappable by opening device) |
| **Capacity** | 64 GB or 128 GB (depending on SKU) |
| **File System** | FAT32 |
| **Interface** | SD/MMC via MT6572 integrated controller |
| **Expansion** | Up to 256 GB+ tested by community |
| **Access** | USB mass storage mode via USB-C |

To replace the storage card, the device must be disassembled: pry open the case, disconnect the ribbon cable, unscrew three screws, peel up the speaker, lift the PCB, and swap the microSD card. The new card must be formatted FAT32.

---

## 4. Display Subsystem

### 4.1 LCD Panel

| Parameter | Specification |
|-----------|--------------|
| **Size** | 2.4 inches (diagonal) |
| **Resolution** | 480 x 360 pixels (4:3 aspect ratio) |
| **Type** | TFT color LCD (marketing may claim IPS; actual panel is TFT) |
| **Color Depth** | ~262K colors (18-bit), marketed as 16.7M |
| **Touch Panel** | **None** — navigation via click wheel only |
| **Interface** | MIPI DSI (1-2 lanes) from MT6572 |
| **Backlight** | LED, software-adjustable (default 50%) |
| **Cover Material** | Plastic (scratches easily, bends under pressure) |
| **Viewing Area** | ~48 mm x 36 mm |

### 4.2 Display Interface

The MT6572's MIPI DSI controller drives the LCD panel via a flexible printed circuit (FPC) connector. The signals include DSI_CLK, DSI_D0 (data lane 0), DSI_D1 (data lane 1, if 2-lane), power (VDD), ground, and a backlight control signal (driven by GPIO or PWM from the MT6572).

The 480 x 360 resolution is notable because it matches the iPod Classic's pixel density in a smaller physical size, making iPod themes compatible (though often requiring 240p mode for full compatibility).

---

## 5. Input Devices

### 5.1 Click Wheel: Mechanical Rotary Encoder

| Parameter | Specification |
|-----------|--------------|
| **Type** | Mechanical incremental rotary encoder with integrated push button |
| **Style** | Similar to ALPS EC11 series or equivalent |
| **Output** | Quadrature A/B signals + center push (SPST) |
| **Detents** | ~15-30 per revolution (tactile feedback) |
| **Pulses per Revolution** | ~15 (one pulse per detent) |
| **Rotation** | Continuous (no end stops) |
| **Interface** | GPIO-mapped to MT6572 |
| **Debounce** | Software debounce in Linux input driver |

The click wheel is the primary navigation input. It generates UP/DOWN key events through the Linux input subsystem. The wheel supports continuous rotation with no end stops, enabling rapid scrolling through long music libraries.

**Key Mappings** (Android key codes):

| Physical Input | Android Key Code | Function |
|----------------|-----------------|---------|
| Scroll clockwise | DPAD_DOWN (108) | Navigate down/right |
| Scroll counter-clockwise | DPAD_UP (103) | Navigate up/left |
| Center press | DPAD_CENTER | Select/Enter |
| Center long press | KEYCODE_POWER | Screen off |
| Menu/Back button | KEYCODE_BACK | Go back |
| Play/Pause button | MEDIA_PLAY_PAUSE | Toggle playback |
| Previous track | MEDIA_PREVIOUS | Previous track |
| Next track | MEDIA_NEXT | Next track |

### 5.2 Haptic Motor: ERM Coin Type

| Parameter | Specification |
|-----------|--------------|
| **Type** | ERM (Eccentric Rotating Mass) coin motor |
| **Size** | ~10 mm diameter x 3.0 mm thickness (estimated) |
| **Drive Voltage** | 3.0V (typical), up to 3.6V max |
| **Current** | ~85 mA (typical operating) |
| **RPM** | ~13,500 RPM at rated voltage |
| **Control** | GPIO + PWM via Android Vibrator HAL |
| **Mounting** | Soldered to PCB with flex connector |

The haptic motor provides tactile feedback for scroll wheel movements and button presses. In the Rockbox community ROM, vibration intensity is configurable via Settings > Wheel Vibration Intensity. The motor is controlled through Android's Vibrator service, which Rockbox accesses via JNI.

### 5.3 Reset Button

A pinhole reset button is located on the device, connected to the MT6572's reset line or PMIC reset input. Pressing it forces a hardware reboot.

---

## 6. Audio Subsystem

### 6.1 The "No Dedicated DAC" Reality

**The single most important audio specification**: The Innioasis Y1 does NOT contain a separate dedicated audiophile DAC chip. All audio digital-to-analog conversion is performed by the audio codec integrated within the MT6323 PMIC. This is a cost-saving decision that places the Y1's audio quality in the "mid-range smartphone" category rather than "audiophile DAP."

### 6.2 Audio Codec: MT6323 Integrated

| Parameter | Specification |
|-----------|--------------|
| **Part Number** | Integrated within MT6323 PMIC |
| **Manufacturer** | MediaTek |
| **Type** | Multi-bit delta-sigma CODEC |
| **DAC Resolution** | 16-24 bit |
| **Sample Rates** | 8, 11.025, 16, 22.05, 32, 44.1, 48 kHz |
| **SNR (DAC)** | ~85-95 dB (estimated) |
| **THD+N** | ~-70 to -80 dB (estimated) |
| **Dynamic Range** | ~90 dB (estimated) |
| **Interface** | I2S/PCM to MT6572 |

### 6.3 Headphone Amplifier

| Parameter | Specification |
|-----------|--------------|
| **Type** | Class AB/D switchable (integrated in MT6323) |
| **Output Power @ 16 ohm** | ~30-50 mW per channel |
| **Output Power @ 32 ohm** | ~15-25 mW per channel |
| **Output Impedance** | ~1-2 ohm |
| **Frequency Response** | 20 Hz - 20 kHz (+/- 1 dB) |

### 6.4 Internal Speaker

| Parameter | Specification |
|-----------|--------------|
| **Configuration** | Mono |
| **Size** | ~15-20 mm |
| **Amplifier** | MT6323 integrated Class AB/D |
| **Power** | Up to 0.7W into 8 ohm |
| **Auto-mute** | When headphones inserted |

### 6.5 Headphone Jack

| Parameter | Specification |
|-----------|--------------|
| **Connector** | 3.5 mm TRRS (4-pole: stereo + mic) |
| **Detection** | Mechanical insertion switch |
| **Impedance Range** | 16-300 ohm supported |

### 6.6 Microphone

An ECM (Electret Condenser Microphone) is present for voice recording and FM radio RDS. The microphone connects to the MT6323's ADC input path.

### 6.7 FM Radio Receiver

| Parameter | Specification |
|-----------|--------------|
| **Chip** | MT6627 4-in-1 connectivity (FM section) |
| **Frequency Range** | 87.5 - 108.0 MHz |
| **Channel Spacing** | 50 kHz, 100 kHz, 200 kHz |
| **RDS/RBDS** | Supported |
| **Antenna** | Headphone cable (required for reception) |
| **Audio Output** | I2S from MT6627 to MT6323 DAC |

---

## 7. Wireless & RF

### 7.1 Bluetooth

| Parameter | Specification |
|-----------|--------------|
| **Version** | 4.2 (Bluetooth Classic + BLE) |
| **Chip** | Integrated in MT6572 or MT6627 |
| **Profiles** | A2DP, AVRCP, HFP, HSP, OPP |
| **Codecs** | SBC only (no AAC, no aptX, no LDAC) |
| **Max Bitrate** | ~328 kbps (SBC default); up to ~500 kbps with SBC XQ |
| **Antenna** | PCB trace |

The MT6572's Bluetooth stack is hardware-limited to SBC codec. The SBC XQ (Dual Channel) modification can achieve ~500 kbps equivalent quality, which is the only viable path to improved Bluetooth audio on this hardware.

### 7.2 WiFi

| Parameter | Specification |
|-----------|--------------|
| **Standard** | 802.11b/g/n |
| **Band** | 2.4 GHz only |
| **Chip** | Integrated in MT6572 or MT6627 |
| **Status** | **Hardware present but DISABLED in firmware** |
| **Antenna** | PCB trace (shared with BT) |

WiFi can be enabled via `svc wifi enable` with root access, but the Rockbox UI has no WiFi management interface.

### 7.3 GPS

The MT6627 includes GPS functionality, but it is unused in the Y1 (no GPS antenna, no location services).

---

## 8. Power Management

### 8.1 PMIC: MediaTek MT6323

| Parameter | Specification |
|-----------|--------------|
| **Part Number** | MediaTek MT6323A |
| **Type** | Smartphone PMIC |
| **Buck Converters** | 3 (for CPU, GPU, DDR) |
| **LDO Regulators** | 23 (for various peripherals) |
| **Audio Codec** | Integrated (DAC + ADC + HP Amp) |
| **Battery Charger** | Linear, 3-stage (pre-charge/CC/CV) |
| **Fuel Gauge** | Integrated coulomb counter |
| **LED Driver** | RGB LED support |
| **Interface** | SPI/I2C to MT6572 via PWRAP |

### 8.2 Battery

| Parameter | Specification |
|-----------|--------------|
| **Type** | Li-ion or Li-polymer |
| **Capacity** | 1250 mAh |
| **Voltage** | 3.7V nominal (4.2V fully charged) |
| **Charging** | USB 5V/1A via MT6323 linear charger |
| **Charge Time** | ~90 minutes (0-100%) |
| **Playback Life** | 25-40 hours (music, headphones) |
| **Standby** | Several weeks |
| **Connector** | 2-pin JST or soldered to PCB |

### 8.3 Power Consumption (Estimated)

| Mode | Current | Power |
|------|---------|-------|
| **Idle (screen off)** | ~15-25 mA | ~55-90 mW |
| **Music playback (screen off)** | ~30-50 mA | ~110-185 mW |
| **Music playback (screen on)** | ~60-80 mA | ~220-300 mW |
| **Emulation (Game Boy)** | ~80-120 mA | ~300-440 mW |
| **Video playback** | ~100-150 mA | ~370-555 mW |
| **WiFi active** | +30-50 mA | +110-185 mW |
| **Bluetooth active** | +15-25 mA | +55-90 mW |

---

## 9. Physical Interfaces

### 9.1 USB-C Port

| Parameter | Specification |
|-----------|--------------|
| **Connector** | USB Type-C (reversible) |
| **Protocol** | USB 2.0 High-Speed (480 Mbps) |
| **Functions** | Charging + Mass Storage (MTP not supported) |
| **Modes** | Device mode (host/OTG not confirmed) |
| **Cable** | USB-A to USB-C (USB-C to USB-C may not work) |

### 9.2 3.5mm Headphone Jack

| Parameter | Specification |
|-----------|--------------|
| **Type** | 3.5 mm TRRS (4-pole) |
| **Poles** | Tip (L), Ring (R), Ring (Mic), Sleeve (GND) |
| **Detection** | Mechanical switch |
| **Dual Purpose** | Audio output + FM radio antenna |

---

## 10. PCB Layout & Construction

### 10.1 Board Structure

The Y1 uses a 4-layer PCB design (minimum for MT6572 signal routing). The PCB is approximately 80 mm x 45 mm to fit within the plastic case.

### 10.2 Component Placement

```
+----------------------------------------------------------+
|  PCB TOP SIDE (Component Side)                           |
|                                                          |
|   +--------+    +---------+    +--------------------+   |
|   |microSD |    | MT6572  |    |  LPDDR2 (PoP)      |   |
|   | Slot   |    |  SoC    |    |  256MB             |   |
|   |(internal)|  |         |    |                    |   |
|   +--------+    +---------+    +--------------------+   |
|                                                          |
|   +---------+   +---------+   +---------------------+  |
|   | MT6323  |   | MT6627  |   |  Click Wheel        |  |
|   | PMIC    |   | BT/WiFi |   |  Encoder (top)      |  |
|   +---------+   +---------+   +---------------------+  |
|                                                          |
|   +---------+   +---------+   +---------------------+  |
|   | USB-C   |   | 3.5mm   |   |  Haptic Motor       |  |
|   | Connector|  | Jack    |   |  (coin, soldered)   |  |
|   +---------+   +---------+   +---------------------+  |
|                                                          |
+----------------------------------------------------------+

+----------------------------------------------------------+
|  PCB BOTTOM SIDE (Solder/Shield Side)                    |
|                                                          |
|   +-------------------+   +-------------------------+   |
|   |  Battery          |   |  LCD FPC Connector      |   |
|   |  (soldered or     |   |  (MIPI DSI)             |   |
|   |   JST connector)  |   |                         |   |
|   +-------------------+   +-------------------------+   |
|                                                          |
|   +-------------------+   +-------------------------+   |
|   |  Speaker          |   |  Reset Button           |   |
|   |  (soldered)       |   |  (tact switch)          |   |
|   +-------------------+   +-------------------------+   |
|                                                          |
+----------------------------------------------------------+
```

### 10.3 Shielding

No metal RF shields are used (cost reduction). The MT6572 and MT6627 rely on PCB ground planes for EMI management. The plastic case provides minimal RF shielding.

---

## 11. Stock Firmware Architecture

### 11.1 Operating System Stack

| Layer | Component | Version |
|-------|-----------|---------|
| **Hardware** | MT6572 + MT6323 + MT6627 | - |
| **Bootloader** | MTK Preloader + Little Kernel (lk) | Custom |
| **Kernel** | Linux | 3.4.5 or 3.10.x |
| **Android OS** | Android | 4.4 KitKat (API 19) |
| **Launcher** | Custom "Y1 System Menu" | Innioasis |
| **Apps** | Music, Audiobook, FM, Photos, BT Settings | Stock |

### 11.2 Stock Boot Process

```
Power ON
    |
    v
+-----------------------------+
| MTK BootROM (mask ROM)      |  <- Unchangeable hardware ROM
| Loads preloader from NAND   |     Checks USB for download mode
+-----------------------------+
    |
    v
+-----------------------------+
| Preloader                   |  <- Loads lk (Little Kernel)
| Initializes basic hardware  |     from boot partition
+-----------------------------+
    |
    v
+-----------------------------+
| Little Kernel (lk)          |  <- MTK bootloader
| Init DRAM, display, USB     |     Loads Linux kernel
+-----------------------------+
    |
    v
+-----------------------------+
| Linux Kernel 3.4.5          |  <- Mounts rootfs
| Initializes all drivers     |     (ALSA, display, input, SD)
+-----------------------------+
    |
    v
+-----------------------------+
| Android 4.4 init            |  <- Mounts system, data
| Starts Zygote, SystemServer |     partitions
+-----------------------------+
    |
    v
+-----------------------------+
| System Server               |  <- Starts all Android services
| ActivityManager, WindowMgr  |     AudioFlinger, Bluetooth
+-----------------------------+
    |
    v
+-----------------------------+
| Y1 System Menu (Launcher)   |  <- Custom Innioasis UI
| iPod-style click wheel UI   |     Music, audiobook, FM radio
+-----------------------------+
```

### 11.3 Stock UI Features

- Music playback with artist/album/genre sorting (by filename, not metadata tags)
- 10-band EQ with presets
- Audiobook mode with A-B repeat and speed control
- FM radio with recording
- Photo viewer
- Bluetooth 4.2 pairing
- Key lock, timed shutdown
- No app store, no Google services

### 11.4 Stock Limitations

- Sorts music by filename rather than metadata tags
- No gapless playback
- Limited codec support compared to Rockbox
- Cannot install third-party apps
- Basic EQ vs Rockbox's parametric EQ
- No theme/customization support

---

## 12. Rockbox Community ROM Architecture

### 12.1 What Is Project Gallagher?

Project Gallagher (also "rockbox-y1") is a community-built ROM combining:
1. A **pre-rooted Android system image** (modified stock)
2. The **Rockbox APK** (`org.rockbox`)
3. **Modified keylayout files** for scroll wheel
4. **Pre-configured settings** making Rockbox the default launcher

### 12.2 Rockbox as Android Application

Rockbox on the Y1 is **NOT a firmware replacement** — it is a native C application running inside Android:

| Attribute | Detail |
|-----------|--------|
| **Composition** | ~87% C, ~7% C++, ~2% Assembly |
| **Build System** | SDL (Simple DirectMedia Layer) as portability layer |
| **Binary** | Native shared library `librockbox.so` |
| **Android Component** | `RockboxService` (background) + `RockboxActivity` (UI) |
| **Rendering** | SurfaceView via ByteBuffer -> Bitmap |
| **Audio Output** | AudioTrack at 44.1 kHz stereo 16-bit PCM |
| **Root Access** | libsuperuser (Chainfire) for system commands |

### 12.3 Rockbox Boot Process (Community ROM)

```
Power ON
    |
    v
[Same MTK boot chain through Linux kernel]
    |
    v
+-----------------------------+
| Pre-rooted Android 4.4      |  <- system.img has root
| Superuser binary pre-installed|    SELinux disabled
+-----------------------------+
    |
    v
+-----------------------------+
| Rockbox APK                 |  <- Registered as HOME launcher
| (org.rockbox)               |     via CATEGORY_HOME intent
|                             |
| librockbox.so runs:         |
| * Audio DSP/EQ              |
| * File browser              |
| * Music database            |
| * Plugin loader             |
+-----------------------------+
    |
    v
+-----------------------------+
| Rockbox UI appears          |  <- User sees "Rockbox OS"
| Android fully hidden          |     But Android is still running
| (no Android UI visible)       |     underneath as the host
+-----------------------------+
```

### 12.4 Audio Pipeline (Rockbox)

```
+-------------------------------------------------------------+
|  ROCKBOX AUDIO PIPELINE (DETAILED)                          |
+-------------------------------------------------------------+
|                                                              |
|  Music File (FLAC/MP3/etc.)                                  |
|      |                                                       |
|      v                                                       |
|  +-------------------+     Rockbox DSP                       |
|  | Decoder           |    (codec-specific)                   |
|  | (libmad, libFLAC, |--------->+------------------------+  |
|  |  libogg, etc.)    |         | Parametric EQ           |  |
|  +-------------------+         | Crossfeed               |  |
|      | 16/24-bit PCM          | ReplayGain              |  |
|      | 44.1 kHz               | Speed/Pitch             |  |
|      v                         | Dithering               |  |
|  +-------------------+         +-------------------------+  |
|  | Rockbox PCM Buffer|                   |                  |
|  | (ring buffer)     |                   v                  |
|  +-------------------+         +------------------------+  |
|      |                         | JNI Bridge              |  |
|      v                         | (nativeWrite)           |  |
|  +-------------------+         +-------------------------+  |
|  | JNI Output        |                   |                  |
|  | (pcm_android.c)   |                   v                  |
|  +-------------------+         +------------------------+  |
|      |  PCM data      <--------| AudioTrack (Java)       |  |
|      |  byte[]        |         | (android.media)         |  |
|      v                |         +-------------------------+  |
|  +-------------------+                   |                  |
|  | ByteBuffer        |                   v                  |
|  | (direct allocation)|        +------------------------+  |
|  +-------------------+         | AudioFlinger (native)   |  |
|      |                         | (system service)        |  |
|      v                         +-------------------------+  |
|  +-------------------+                   |                  |
|  | Android           |                   v                  |
|  | AudioTrack.write()|         +------------------------+  |
|  +-------------------+         | Audio Hardware Abstr.   |  |
|                                 | Layer (HAL)             |  |
|                                 +-------------------------+  |
|                                             |                |
|                                             v                |
|                                 +------------------------+  |
|                                 | ALSA driver           |  |
|                                 | (snd-soc-mt6572)      |  |
|                                 +-------------------------+  |
|                                             |                |
|                                             v                |
|                                 +------------------------+  |
|                                 | MT6323 Audio Codec    |  |
|                                 | (I2S input -> DAC)    |  |
|                                 +-------------------------+  |
|                                             |                |
|                                             v                |
|                                 +------------------------+  |
|                                 | Headphone Amplifier   |  |
|                                 | (Class AB/D)          |  |
|                                 +-------------------------+  |
|                                             |                |
|                              +--------------+--------------+ |
|                              |                             | |
|                              v                             v |
|                        +----------+               +----------+
|                        | Headphone|               | Speaker  |
|                        | Jack     |               | (Mono)   |
|                        +----------+               +----------+
+-------------------------------------------------------------+
```

### 12.5 Input Pipeline (Rockbox)

```
+-------------------------------------------------------------+
|  INPUT PIPELINE (Click Wheel -> Rockbox Action)             |
+-------------------------------------------------------------+
|                                                              |
|  Click Wheel (physical rotation)                             |
|      |                                                       |
|      v                                                       |
|  Rotary Encoder A/B signals                                  |
|      |                                                       |
|      v                                                       |
|  MT6572 GPIO pins (pulled up, interrupt-driven)              |
|      |                                                       |
|      v                                                       |
|  Linux Input Subsystem (evdev)                               |
|      |  Creates input events                                 |
|      v                                                       |
|  Android InputReader (system_server)                         |
|      |  Processes raw events                                 |
|      |  Applies keylayout mapping                            |
|      v                                                       |
|  KeyLayout File: /system/usr/keylayout/Generic.kl           |
|      |  Maps scan codes -> key codes                         |
|      |  (DPAD_UP, DPAD_DOWN, DPAD_CENTER, etc.)             |
|      v                                                       |
|  SDL (Simple DirectMedia Layer)                              |
|      |  Receives Android KeyEvents                           |
|      |  Converts to SDL key events                           |
|      v                                                       |
|  Rockbox SDL Backend                                         |
|      |  Maps SDL keys to Rockbox button constants            |
|      |  (BUTTON_SCROLL_FWD, BUTTON_SCROLL_BACK, etc.)        |
|      v                                                       |
|  Rockbox Button Queue                                        |
|      |  Posts events to GUI thread                           |
|      v                                                       |
|  Rockbox GUI / Application Code                              |
|      |  Interprets as: scroll, select, play, pause, etc.     |
|      v                                                       |
|  On-Screen Action (menu navigation, playback control)        |
+-------------------------------------------------------------+
```

### 12.6 Display Pipeline (Rockbox)

```
+-------------------------------------------------------------+
|  DISPLAY PIPELINE (Rockbox -> Screen)                       |
+-------------------------------------------------------------+
|                                                              |
|  Rockbox Internal Framebuffer                                |
|  (16-bit RGB565, 480x360 or 320x240)                        |
|      |                                                       |
|      v                                                       |
|  SDL Surface (software-rendered)                             |
|      |                                                       |
|      v                                                       |
|  JNI Bridge (lcd-android.c)                                  |
|      |  Converts framebuffer to Android Bitmap               |
|      v                                                       |
|  Android Bitmap (RGB_565 config)                             |
|      |                                                       |
|      v                                                       |
|  SurfaceView Canvas.drawBitmap()                             |
|      |                                                       |
|      v                                                       |
|  Android SurfaceFlinger                                      |
|      |  Composites to display                                |
|      v                                                       |
|  Hardware Composer / DRM                                     |
|      |                                                       |
|      v                                                       |
|  MIPI DSI Driver                                             |
|      |                                                       |
|      v                                                       |
|  LCD Panel (480x360 displayed)                               |
+-------------------------------------------------------------+
```

---

## 13. Signal Flow Diagrams

### 13.1 Audio Playback Path (Complete)

```
microSD Card                                                    3.5mm Jack
    |                                                              ^
    | SDIO (MT6572)                                                |
    v                                                              |
+---------+     +---------+     +---------+     +---------+     +---------+
| File    |---->| Decoder |---->| Rockbox |---->|  JNI    |---->|AudioTrack|
| System  |     | (SW)    |     | DSP/EQ  |     | Bridge  |     | (Java)  |
+---------+     +---------+     +---------+     +---------+     +----+----+
                                                      |                |
                                               +------v------+   +----v----+
                                               |  PCM Ring   |   |AudioFlinger
                                               |  Buffer     |   | (Native) |
                                               +-------------+   +----+----+
                                                                      |
                                                               +------v------+
                                                               |  ALSA HAL   |
                                                               |  (Driver)   |
                                                               +------+------+
                                                                      |
                                                               +------v------+
                                                               |  MT6323     |
                                                               |  I2S In ->  |
                                                               |  DAC ->     |
                                                               |  HP Amp     |
                                                               +------+------+
                                                                      |
                                                               +------v------+
                                                               | Headphones  |
                                                               | OR Speaker  |
                                                               +-------------+
```

### 13.2 FM Radio Signal Path

```
Headphone Cable (as antenna)
    |
    v
+---------+     +---------+     +---------+     +---------+
|  3.5mm  |---->| MT6627  |---->| FM Demod|---->|  I2S    |
|  Jack   |     | FM RF   |     | + RDS   |     | Output  |
+---------+     +---------+     +---------+     +----+----+
                                                      |
                                               +------v------+
                                               |  MT6323     |
                                               |  DAC        |
                                               +------+------+
                                                      |
                                               +------v------+
                                               | Headphones  |
                                               +-------------+
```

### 13.3 Haptic Control Path

```
Rockbox Plugin / UI
    |
    v  JNI Call
+---------+     +---------+     +---------+     +---------+
| librock |---->| Vibrator|---->| Android |---->|  GPIO   |
| box.so  |     | JNI     |     | Vibrator|     | Driver  |
|         |     | Wrapper |     | Service |     | (MT6572)|
+---------+     +---------+     +---------+     +----+----+
                                                      |
                                               +------v------+
                                               | Transistor  |
                                               | H-Bridge    |
                                               +------+------+
                                                      |
                                               +------v------+
                                               | ERM Motor   |
                                               | (Vibration) |
                                               +-------------+
```

### 13.4 USB Data Path

```
USB-C Connector
    |
    v  USB 2.0 HS (480 Mbps)
+---------+     +---------+     +---------+     +---------+
| USB-C   |---->| MT6572  |---->| Android |---->|  Mass   |
| Port    |     | USB OTG |     | USB     |     | Storage |
+---------+     | (Device)|     | Gadget  |     | Driver  |
                +---------+     +---------+     +----+----+
                                                      |
                                               +------v------+
                                               | microSD     |
                                               | (FAT32)     |
                                               +-------------+
```

---

## 14. Stock vs Rockbox Comparison

| Feature | Stock Firmware | Rockbox Community ROM |
|---------|---------------|----------------------|
| **OS** | Android 4.4 (custom skin) | Android 4.4 + Rockbox launcher |
| **Root Access** | No | Yes (pre-rooted) |
| **Music Sorting** | By filename | By metadata tags (artist/album/genre) |
| **Codec Support** | ~10 formats | 30+ formats (FLAC, ALAC, APE, etc.) |
| **Gapless Playback** | No | Yes |
| **EQ** | 10 presets | 5-band parametric + crossfeed |
| **ReplayGain** | No | Yes |
| **Themes** | None | Full theme engine (WPS/SBS) |
| **Plugins** | None | Plugin system (when enabled) |
| **Games** | None | Doom, Quake, emulators (when enabled) |
| **PictureFlow** | No | Yes (CoverFlow clone) |
| **FM Radio** | Yes | Yes (via Android menu) |
| **Bluetooth** | Basic | Enhanced (SBC XQ capable) |
| **WiFi** | Hidden/disabled | Toggleable with root |
| **App Installation** | No | Via ADB/sideloading |
| **File Browser** | Limited | Full file tree |
| **Database** | Basic | Advanced tagcache |
| **Recording** | FM only | FM + voice |
| **USB Mode** | MTP/Mass Storage | Mass Storage |
| **Battery Life** | ~35 hours | ~25-35 hours |
| **Customization** | None | Extensive |
| **Open Source** | No | Yes (GPL v2+) |
| **Community** | Minimal | Active (Reddit, GitHub) |

---

## 15. Bill of Materials

| Component | Est. Cost | Source |
|-----------|----------|--------|
| MT6572 SoC | $4-6 | MediaTek (EOL, surplus pricing) |
| MT6323 PMIC | $1.50-2.50 | MediaTek (bundled with MT6572) |
| MT6627 Connectivity | $1-2 | MediaTek (optional, may be integrated) |
| LPDDR2 256MB | $1-2 | Samsung/Hynix (EOL) |
| microSD 64GB | $3-5 | Various (bulk) |
| LCD 2.4" 480x360 | $2-3 | Generic Chinese |
| Battery 1250mAh | $1-2 | Generic Li-ion |
| Case (plastic) | $1-2 | Injection molded ABS |
| PCB (4-layer) | $0.50-1 | Fabricated in China |
| USB-C connector | $0.20-0.40 | Generic |
| 3.5mm jack | $0.10-0.20 | Generic |
| ERM motor | $0.15-0.30 | Generic |
| Rotary encoder | $0.30-0.50 | ALPS or equivalent |
| Speaker | $0.20-0.40 | Generic 15mm |
| Passive components | $0.50-1 | Resistors, capacitors, etc. |
| Assembly | $1-2 | Manual or semi-automated |
| **Total BOM** | **~$18-30** | At volume (1000+ units) |
| **Retail Price** | **$35-50** | Consumer pricing |

---

*This specification is based on community teardowns, FCC filings (FCC ID: 2A6DB-Y1), MediaTek datasheets, and user reports. Some specifications are inferred from similar MT6572 devices and may vary between production batches. The Y1 has at least two hardware variants (Type A: 3.0V wheel; Type B: 1.8V wheel) with minor electrical differences.*
