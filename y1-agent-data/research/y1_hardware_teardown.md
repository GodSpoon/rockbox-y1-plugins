# Innioasis Y1 Complete Hardware Teardown & Component Analysis

> **Device**: Innioasis Y1 Digital Audio Player (DAP)  
> **Manufacturer**: Shenzhen Innioasis Technology Co., Ltd. (est. 2012)  
> **FCC ID**: 2A6DB-Y1  
> **Target Price**: ~$40 USD  
> **Form Factor**: iPod Classic-style with click wheel, plastic body  
> **Report Date**: 2026-06-12  
> **Sources**: 25+ searches across FCC filings, iFixit, Reddit, GitHub, datasheets, reviews

---

## Table of Contents

1. [System Overview](#system-overview)
2. [Main SoC - MediaTek MT6572](#1-main-soc---mediatek-mt6572)
3. [RAM](#2-ram)
4. [Storage / Flash](#3-storage--flash)
5. [Display](#4-display)
6. [Click Wheel](#5-click-wheel)
7. [Haptic Motor](#6-haptic-motor)
8. [Battery](#7-battery)
9. [DAC / Audio Codec & Amplifier](#8-dac--audio-codec--amplifier)
10. [Bluetooth](#9-bluetooth)
11. [WiFi](#10-wifi)
12. [FM Radio](#11-fm-radio)
13. [USB](#12-usb)
14. [Buttons](#13-buttons)
15. [Speaker](#14-speaker)
16. [Headphone Jack](#15-headphone-jack)
17. [PCB Layout & Construction](#16-pcb-layout--construction)
18. [Power Management (PMIC)](#17-power-management-pmic)
19. [Antennas](#18-antennas)
20. [MicroSD Slot Analysis](#19-microsd-slot-analysis)
21. [Rockbox Custom Firmware](#20-rockbox-custom-firmware)
22. [References](#references)

---

## System Overview

The Innioasis Y1 is a budget digital audio player built around the MediaTek MT6572 smartphone SoC, repurposed from its original 3G handset application to serve as a dedicated music player. The MT6572 was first announced in May 2013 and was designed for entry-level Android smartphones. Its use in a ~$40 DAP in 2025-2026 demonstrates the cost-down potential of repurposing old smartphone silicon.

The MT6572 platform typically pairs with:
- **MT6323** PMIC (power management + audio codec + battery charging)
- **MT6627** 4-in-1 connectivity chip (BT/WiFi/GPS/FM) OR integrated MT6572 BT/WiFi
- **MT6166** cellular modem (not used/non-populated on Y1, since it's not a phone)

```
System Block Diagram (Inferred):
+------------------+     +------------------+     +-------------+
|  MediaTek MT6572 |<--->|   MT6323 PMIC    |<--->|  Battery    |
|  (SoC + CPU +    | SPI | (Power + Audio   |     | 1250mAh    |
|   GPU + DDR Ctrl)|     |  Codec + Charge) |     +-------------+
+--------+---------+     +--------+---------+            |
         |                          |                    |
    +----+----+    +----------------+--------+          |
    | LPDDR2  |    | Speaker + HP Jack + Mic |          |
    |  256MB  |    +-------------------------+          |
    +----+----+                                         |
         |                                    +---------+---------+
    +----+----+                               |  microSD Card     |
    |microSD  |                               |  (internal slot)  |
    | 64-128GB |                               +-------------------+
    +----+----+
         |
    +----+----+     +---------+     +---------------+
    |  LCD    |     |  Click  |     |  Haptic Motor |
    | 2.4"    |<--->|  Wheel  |     |  (ERM Coin)   |
    |480x360  |     | Encoder |     +---------------+
    +---------+     +---------+     +---------------+
                                    | USB-C (USB 2.)|
                                    +---------------+
```

---

## 1. Main SoC - MediaTek MT6572

- **Part Number**: MediaTek MT6572 (also referenced as MT6572A; MT6572M is a possible variant designation)
- **Package**: FC-BGA, 12mm x 12mm (typical for MediaTek smartphone SoCs)
- **Specifications**:
  - **Process Node**: 28nm (TSMC 28nm HPM or HLP) - world's first 28nm entry-level dual-core smartphone SoC at launch [^213^]
  - **CPU**: Dual-core ARM Cortex-A7 MPCore, up to 1.2 GHz
    - 32KB L1 I-Cache + 32KB L1 D-Cache per core
    - 256KB unified L2 cache
    - NEON multimedia processing engine with SIMDv2/VFPv4 ISA support
    - DVFS technology with adaptive operating voltage from 1.05V to 1.26V [^757^]
  - **GPU**: ARM Mali-400 MP1 (Utgard architecture) @ 500 MHz, single core
    - OpenGL ES 2.0 support
    - Supports up to qHD (960x540) display resolution [^74^]
  - **Memory Controller**: 32-bit LPDDR2 (up to 667 MHz), single channel
    - Also supports LPDDR-1, LPDDR-3, PCDDR3 in hardware but LPDDR2 is standard [^757^]
  - **Storage Controller**: eMMC 4.5 boot support, SLC NAND flash controller
    - MMC/SD card interface [^826^]
  - **Video**: Hardware 720p video decoder (H.264, MPEG-4, 3GP)
    - Supports up to 720p30 encode/decode [^74^]
  - **Camera ISP**: Integrated, supports up to 5MP camera sensor [^213^]
  - **Display Interface**: MIPI DSI (up to 960x540/qHD), parallel RGB also supported
    - MiraVision image enhancement technology [^213^]
  - **Cellular Modem**: Integrated multi-mode HSPA+/TD-SCDMA modem (Rel. 8)
    - GSM Quad-band (850/900/1800/1900 MHz)
    - WCDMA (850/900/2100 MHz)
    - HSDPA 21 Mbps / HSUPA 5.76 Mbps [^757^]
    - **Note**: Cellular functionality is NOT used in the Y1 DAP; the modem is either disabled or not connected
  - **Integrated Connectivity**: WiFi (802.11b/g/n), Bluetooth (typically BT 4.0 + EDR or BT 2.1), FM radio, GPS - all integrated into the MT6572 die OR via companion MT6627 chip [^74^] [^826^]
  - **USB**: USB 2.0 High-Speed (480 Mbps), OTG support optional [^837^]
  - **Process Technology**: 28nm with support for 4-layer PCB design (cost reduction) [^213^]
  - **Operating Systems**: Android 4.2+ (original target); Innioasis runs a heavily customized firmware stack
- **Connection to Subsystems**: Central hub; all peripherals connect through its various interfaces
  - **SPI**: To MT6323 PMIC
  - **MIPI DSI**: To LCD panel
  - **USB 2.0**: To USB-C connector
  - **SD/MMC**: To internal microSD slot
  - **GPIO**: To click wheel encoder, buttons, haptic motor
- **Datasheet/Ref**: MediaTek MT6572 Technical Brief (confidential, leaked copies available) [^755^]
- **Sources**: [^74^] [^213^] [^754^] [^756^] [^757^] [^762^] [^826^]

---

## 2. RAM

- **Part Number**: Unknown specific DRAM part; typically Samsung/Kingston/Hynix LPDDR2 PoP (Package-on-Package) mounted on top of or adjacent to the MT6572
- **Specifications**:
  - **Capacity**: 256 MB (inferred from similar MT6572 devices) [^772^] [^774^]
  - **Type**: LPDDR2 (Low-Power DDR2 SDRAM)
  - **Bus Width**: 32-bit, single channel
  - **Frequency**: Up to 667 MHz data rate (MT6572 max); typical devices run at 266 MHz [^772^]
  - **Package**: PoP (Package-on-Package) stacked with MT6572 SoC, or discrete BGA beside it
- **Connection to SoC**: Directly connected to MT6572's integrated LPDDR2 memory controller via 32-bit data bus, address bus, and control signals. This is a point-to-point connection.
- **Notes**: The 256MB RAM is sufficient for a dedicated music player running Rockbox. MT6572 supports up to 512MB LPDDR2 theoretically, but cost-optimized devices typically use 256MB.
- **Datasheet/Ref**: JEDEC LPDDR2 standard JESD209-2
- **Sources**: [^74^] [^772^] [^774^] [^757^]

---

## 3. Storage / Flash

- **Part Number**: N/A - uses removable **microSD card** as primary storage (not NAND/eMMC)
- **Specifications**:
  - **Type**: microSD card (removable, swappable by opening device) [^802^] [^803^] [^796^]
  - **Capacity**: 64 GB or 128 GB (depending on SKU purchased) [^760^] [^762^]
  - **File System**: FAT32 (exFAT not mentioned) [^760^]
  - **Interface**: SD/MMC via MT6572's integrated SD card controller
  - **Performance**: Class-dependent; UHS-I not confirmed
- **Connection to SoC**: MT6572 SD/MMC interface → microSD card slot (internal)
- **Critical Finding**: The Y1 does NOT use soldered NAND flash or eMMC. Instead, it has an **internal microSD card slot** that holds the storage card. This is confirmed by:
  - Reddit post: "the SD card inside my Innoasis Y1" [^796^]
  - Patreon tutorial: "How to replace the microSD card in your Innioasis Y1" showing step-by-step disassembly [^802^]
  - YouTube comment: "The internal storage on these things is just a microsd card so it can be swapped." [^780^]
  - Procedure: Pry open case → disconnect ribbon cable → unscrew 3 screws → peel up speaker → lift board → swap microSD card [^802^]
- **Storage Expansion**: Since there is NO external microSD slot, expansion requires disassembling the device and swapping the internal microSD card. Cards up to 256GB+ have been tested successfully by users [^804^]. The new card must be formatted FAT32.
- **Sources**: [^802^] [^796^] [^780^] [^760^] [^762^] [^17^]

---

## 4. Display

- **Part Number**: Unknown specific panel; likely a generic Chinese TFT module
- **Specifications**:
  - **Size**: 2.4 inches (diagonal)
  - **Resolution**: 480 x 360 pixels (some sources list 320x240 but official manual says 480x360) [^762^] [^244^]
  - **Type**: TFT color LCD (official specs say TFT, not IPS - some marketing materials claim IPS but this is likely inaccurate) [^753^]
  - **Color Depth**: 16.7M colors (24-bit), 18-bit interface likely
  - **Touch Panel**: **No touch** - navigation is exclusively via click wheel
  - **Interface**: Likely **MIPI DSI** (1 or 2 lane) or possibly parallel RGB
    - MT6572 natively supports MIPI DSI up to 960x540 [^213^]
    - For a 480x360 display, MIPI DSI 1-lane would be sufficient
  - **Backlight**: LED backlight, brightness adjustable (software setting, default 50%)
  - **Glass**: Plastic cover (NOT glass - reviewer noted it "bends under pressure" and "is easy to scratch") [^17^]
  - **Viewing Area**: Approximately 48mm x 36mm (estimated from 2.4" diagonal @ 4:3 aspect ratio)
- **Connection to SoC**: MT6572 MIPI DSI controller → LCD FPC (Flexible Printed Circuit) connector
  - Signals: DSI_CLK, DSI_D0, DSI_D1 (if 2-lane), VDD, GND, backlight control (GPIO/PWM)
- **Sources**: [^762^] [^244^] [^760^] [^17^] [^753^]

---

## 5. Click Wheel

- **Part Number**: Unknown; likely a generic rotary encoder or custom assembly
  - Speculated to be similar to ALPS EC11 style or a custom capacitive/tactile hybrid
- **Specifications**:
  - **Type**: Mechanical rotary encoder with quadrature output + integrated push button (center click) + surrounding buttons
  - **Mechanism**: Incremental rotary encoder with detents
    - Generates A/B quadrature signals for direction detection
    - Polling via GPIO or interrupt-driven
  - **Navigation**: Scroll = Up/Down movement; Center press = Select; Additional buttons around wheel for Menu, Back, Play/Pause, Previous, Next
  - **Interface**: GPIO-mapped to MT6572 GPIO pins
  - **Key Mapping** (from Rockbox keymap analysis):
    - Scroll wheel generates UP/DOWN key events
    - Center press = DPAD_CENTER (accept/enter)
    - Media buttons: MEDIA_PREVIOUS, MEDIA_NEXT
    - GPIO key codes involved: 103 (DPAD_UP), 105 (DPAD_LEFT), 106 (DPAD_RIGHT), 108 (DPAD_DOWN), 163 (MEDIA_NEXT), 165 (MEDIA_PREVIOUS) [^5^]
  - **Polling**: Likely polled via Linux input subsystem; Rockbox reports "responsive" with good scrolling feel
  - **Build Quality**: Reviewer noted "I like the wheel and it works very nicely, it definitely feels cool to use, it's probably nothing like an iPod's though" [^17^]
- **Connection to SoC**: Rotary encoder A/B/COMMON pins → MT6572 GPIO pins (pulled up, read via GPIO or interrupt). Push button also via GPIO with internal pull-up.
- **Datasheet/Ref**: Generic 2-phase mechanical rotary encoder datasheet (similar to ALPS EC11E series)
- **Sources**: [^17^] [^5^] [^773^] [^811^]

---

## 6. Haptic Motor

- **Part Number**: Unknown generic ERM (Eccentric Rotating Mass) coin motor
- **Specifications**:
  - **Type**: ERM coin vibration motor (cylindrical or pancake/coin type)
  - **Size**: Likely 8mm diameter x 3mm thick (8x3) or 10mm x 3mm (10x3) - common sizes for this form factor
  - **Voltage**: 3.0V DC (typical for ERM motors; driven from battery voltage via LDO or boost)
  - **Current**: ~60-100mA typical
  - **Resistance**: ~20-30 Ohm (typical for 3V ERM motors)
  - **Drive Circuit**: H-bridge or single-ended driver connected to MT6572 GPIO
    - Controlled via PWM for intensity variation
    - Rockbox has "Haptic scroll wheel vibration" setting with adjustable intensity [^5^]
  - **Function**: Provides tactile feedback during scroll wheel operation; can be disabled in settings
- **Connection to SoC**: Motor driver IC (or direct GPIO via transistor) → MT6572 GPIO pin, controlled via PWM
- **Sources**: [^811^] [^5^] [^773^]

---

## 7. Battery

- **Part Number**: Unknown (generic Chinese Li-ion/Li-polymer cell)
- **Specifications**:
  - **Type**: Lithium-ion or Lithium-polymer ( pouch cell) [^760^] [^777^]
  - **Capacity**: 1250 mAh (advertised) [^762^] [^244^]
  - **Voltage**: Nominal 3.7V; charging at 4.2V cutoff
  - **Charge Voltage**: 5V input via USB-C, charge current ~0.5-1A (specs say 5V/1A input) [^759^]
  - **Charging Time**: ~90 minutes (0-100% with 5V/2A charger per specs; real-world ~1.5 hours) [^773^] [^760^]
  - **Playtime**: 25-35 hours music (lab data at 50% volume, FLAC); 8 hours video [^762^] [^244^]
    - Real-world user reported ~40 hours with wired headphones [^773^]
  - **Protection**: Integrated protection circuit (PCM) in the cell or on PCB - overcharge, over-discharge, overcurrent
  - **Charger IC**: Integrated in MT6323 PMIC (see PMIC section)
  - **Connector**: Likely a small 2-pin JST-style connector or soldered wires to PCB
- **Connection to PMIC**: Battery → MT6323 PMIC (VBAT input) → 3 buck converters + 23 LDOs supply all rails
- **Sources**: [^762^] [^244^] [^760^] [^759^] [^773^] [^777^]

---

## 8. DAC / Audio Codec & Amplifier

- **Part Number**: **No dedicated DAC chip** - audio is handled by the MT6323 PMIC's integrated codec [^753^] [^17^]
- **Specifications (MT6323 Integrated Audio)**:
  - **Codec Type**: MT6323 integrated audio CODEC (uplink/downlink)
  - **ADC/DAC**: Integrated 16-bit or better audio DAC for playback; ADC for recording
  - **Sample Rates**: Supports standard rates (8kHz to 48kHz typical for smartphone PMICs)
  - **Headphone Output**: Direct from MT6323 audio output pins (AU_HSP/AU_HSN)
    - Output impedance: ~16-32 Ohm capable
    - Output Power: 25mW + 25mW into 16 Ohm (per Innioasis specs) [^760^]
    - Frequency Response: 20Hz - 20kHz [^760^]
    - Signal-to-Noise Ratio: >98dB (claimed) [^760^]
  - **Speaker Amplifier**: MT6323 Class AB/D mono audio amplifier
    - Output: 0.7W into 8 Ohm [^824^] [^765^]
    - High-efficiency Class D mode selectable
  - **Microphone Input**: Supports built-in microphone for voice recording (FM radio recording, voice memos)
    - Microphone bias outputs: AU_MICBIAS0, AU_MICBIAS1 [^824^]
    - Voice recording: WAV format, 8kHz/16bit [^760^]
  - **Accessory Detection**: ACCDET pin for headphone plug detection [^824^]
- **Audio Quality Assessment**:
  - **NOT Hi-Fi** - "more like what you'd find in a medium-range phone" [^17^]
  - "The soundstage is flat, imaging is congested, and the high frequencies roll off earlier than they should" [^753^]
  - No dedicated DAC like ESS Sabre or CS43131 - uses SoC-integrated audio [^753^]
  - "Bass is present but one-dimensional" [^753^]
  - Sufficient for casual listening but not for audiophiles
- **Connection to SoC**: MT6323 ↔ MT6572 via dedicated audio serial interface (AUD_MOSI, AUD_MISO, AUD_CLK) + SPI control bus
- **Datasheet/Ref**: MT6323 Technical Brief, MediaTek confidential [^824^] [^823^]
- **Sources**: [^753^] [^17^] [^824^] [^823^] [^760^] [^765^]

---

## 9. Bluetooth

- **Part Number**: Either MT6572 integrated Bluetooth OR MT6627 companion chip
- **Specifications**:
  - **Bluetooth Version**: 4.2 (confirmed by official specs) [^762^] [^244^]
  - **Profiles**: A2DP (audio sink), AVRCP (remote control), HFP/HSP (headset)
  - **Codecs**: SBC only (NO aptX, NO LDAC, NO AAC over BT confirmed) [^753^] [^779^]
  - **Range**: Class 2 (~10 meters)
  - **Performance**: Users report "doesn't sound great and there's a lot of compression" [^17^]
    - Works with AirPods, Sony, Bose, Samsung earbuds (SBC profile) [^760^]
  - **Integration**: Likely MT6627 (WiFi/BT/GPS/FM combo) connected to MT6572 via SDIO/USB
    - If MT6627 is used: BT 4.0 + EDR/LE typical; some reports say MT6572 has integrated BT 4.0 [^757^]
    - The BT 4.2 spec may indicate a newer MT6627 revision or software version number
- **Connection to SoC**: UART/SDIO interface to MT6572
- **Sources**: [^762^] [^244^] [^753^] [^17^] [^760^] [^757^]

---

## 10. WiFi

- **Part Number**: Likely shared with MT6627 connectivity chip or MT6572 integrated WiFi
- **Specifications**:
  - **Standard**: 802.11 b/g/n (2.4 GHz only) [^826^] [^757^]
  - **Band**: Single-band 2.4 GHz
  - **Integration**: MT6572 has integrated WiFi module per original 2013 spec [^213^] [^74^]
  - **Status on Y1**: **WiFi is DISABLED/NOT EXPOSED in firmware**
    - Rockbox known issues list includes "Wifi (not enabled in current ROMs)" [^5^]
    - Stock firmware does not show any WiFi settings
    - The hardware may support it but it's not utilized
- **Connection to SoC**: SDIO interface to MT6572 (internal, not exposed to user)
- **Sources**: [^213^] [^74^] [^826^] [^5^]

---

## 11. FM Radio

- **Part Number**: Integrated into MT6572 or MT6627 connectivity chip
- **Specifications**:
  - **Frequency Range**: 87.5 MHz ~ 108.0 MHz [^762^] [^244^]
  - **Presets**: 20 station presets
  - **Recording**: Yes - can record FM radio to WAV files [^760^]
  - **Antenna**: **Headphone wire serves as FM antenna**
    - "It uses a set of wired headphones as an antenna... That's why it asks you to plug in a set of headphones to use the radio. After you plug in the wired headphones, you can switch the output to Bluetooth or the internal speaker." [^773^]
    - The longer the headphone cable, the better reception
  - **Interface**: Controlled via Rockbox or stock firmware UI
- **Connection to SoC**: FM radio is integrated into MT6572 SoC (shared with BT/WiFi RF) or MT6627 companion chip
- **Sources**: [^762^] [^244^] [^773^] [^760^]

---

## 12. USB

- **Part Number**: N/A - USB 2.0 High-Speed via MT6572 integrated controller
- **Specifications**:
  - **USB Version**: USB 2.0 High-Speed (480 Mbps) [^837^] [^757^]
  - **Connector Type**: **USB-C** (physical) [^762^] [^759^]
    - USB 2.0 signals (D+, D-) only; no USB 3.0 SuperSpeed lines
    - Used for both charging and data transfer
  - **OTG Support**: MT6572 hardware supports USB OTG [^837^], but likely not exposed/enabled in Y1 firmware
  - **Charging**: USB charging via MT6323 PMIC charger circuit
    - Input: 5V/1A (specs) [^759^]
    - Supports USB standard charger detection [^837^]
  - **Data Transfer**: Device enumerates as USB Mass Storage (MSC), NOT MTP [^17^]
    - Drag-and-drop file transfer, no drivers required
    - Shows up as removable drive on Windows/macOS/Linux
  - **Charger Compatibility**: Use a slow charger (5V/1A or 5V/2A max); fast chargers may cause issues [^17^]
- **Connection to SoC**: MT6572 USB 2.0 PHY → USB-C connector via protection/filtering components
- **Sources**: [^837^] [^762^] [^759^] [^17^] [^757^]

---

## 13. Buttons

- **Part Number**: Unknown generic tact switches or dome contacts
- **Specifications**:
  - **Types**:
    1. **Rotary encoder center push**: Main selection button (integrated into click wheel)
    2. **Four directional buttons**: Menu, Back, Previous, Next (integrated around click wheel)
    3. **Reset button**: Tiny recessed pinhole button on device exterior [^17^]
  - **Mechanism**: Carbon contact or dome switch under click wheel assembly
  - **Interface**: GPIO-mapped to MT6572
    - Key codes: DPAD_UP (103), DPAD_DOWN (108), DPAD_LEFT (105), DPAD_RIGHT (106), DPAD_CENTER, MEDIA_NEXT (163), MEDIA_PREVIOUS (165) [^5^]
  - **No physical volume buttons**: Volume control requires using the click wheel while in the playing screen [^17^]
  - **Other Buttons**: Power/Menu, Play/Pause, Previous, Next
- **Connection to SoC**: Button contacts → MT6572 GPIO pins (with internal pull-ups, active-low when pressed)
- **Sources**: [^17^] [^5^] [^773^] [^811^]

---

## 14. Speaker

- **Part Number**: Unknown generic micro speaker
- **Specifications**:
  - **Type**: Internal micro speaker (likely Mylar/coil type)
  - **Channels**: **Mono** (single speaker) [^17^]
  - **Power**: Up to 0.7W driven by MT6323 Class AB/D amplifier [^824^]
  - **Impedance**: Likely 8 Ohm
  - **Quality**: "A mono speaker that works, nothing special but it's rather handy!" [^17^]
  - **Mounting**: Glued/adhesive-mounted to front case; "gently unstuck the speaker by prying it from the right side" during disassembly [^802^]
- **Connection to SoC**: MT6323 audio amp output → speaker via thin wires or FPC
- **Sources**: [^17^] [^802^] [^824^]

---

## 15. Headphone Jack

- **Part Number**: Unknown 3.5mm TRRS jack (CTIA standard) [^760^]
- **Specifications**:
  - **Connector**: 3.5mm 4-pole TRRS (Tip-Ring-Ring-Sleeve)
  - **Standard**: CTIA pinout (Left-Right-Ground-Mic) [^760^]
  - **Output Power**: 25mW + 25mW into 16 Ohm [^760^]
  - **Frequency Response**: 20Hz - 20kHz [^760^]
  - **SNR**: >98dB (claimed) [^760^]
  - **FM Antenna Function**: Sleeve/contact used as FM radio antenna when headphones plugged in [^773^]
  - **Accessory Detection**: MT6323 ACCDET pin detects plug insertion and type [^824^]
- **Connection to SoC**: Headphone jack contacts → MT6323 audio output pins (AU_HSP/AU_HSN) + mic bias
- **Sources**: [^760^] [^773^] [^824^] [^17^]

---

## 16. PCB Layout & Construction

- **PCB Type**: Multi-layer (likely 4-layer, MT6572 supports 4-layer PCB design for cost reduction) [^213^]
- **Dimensions**: Approximately 55mm x 40mm (estimated from case dimensions 98mm x 61mm x 9mm)
- **Component Placement** (inferred from iFixit disassembly and FCC photos):
  - **Top side**: MT6572 SoC (shielded), LPDDR2 RAM (PoP or adjacent), microSD card slot, LCD FPC connector
  - **Bottom side**: MT6323 PMIC, passive components, USB-C connector, headphone jack, speaker contacts
  - **Front assembly**: Click wheel PCB (separate small PCB with tact switches/encoder), LCD panel, speaker
  - **Battery**: Pouch cell, likely 3.7V 1250mAh, sits behind PCB or beside it
- **Case Construction**: 
  - Two halves clipped together, plastic [^17^]
  - Disassembly from top (above screen) or from sides using pry tool [^761^] [^764^]
  - Internal ribbon cable connects front panel (screen + wheel) to main PCB
  - 3 small Phillips screws hold PCB to rear case [^802^]
- **Shielding**: Likely metal can shield over MT6572 SoC (standard for smartphone SoCs to meet EMC)
- **FCC Internal Photos**: Available at FCC ID 2A6DB-Y1 [^757^] [^763^]
- **iFixit Disassembly Guide**: Available at iFixit (disassembly from top above screen recommended) [^764^] [^761^]
- **Sources**: [^764^] [^757^] [^763^] [^761^] [^802^] [^17^]

---

## 17. Power Management (PMIC)

- **Part Number**: **MediaTek MT6323** (VFBGA-145L package, 5.8mm x 5.8mm) [^824^] [^823^]
- **Specifications**:
  - **Input Voltage**: 3.4V ~ 4.5V (from battery)
  - **Battery Charger**: Integrated Li-ion/Li-poly charger
    - Supports pre-charge indication
    - Charger input up to 10V
    - USB charging supported
    - Charge current programmable
  - **Regulators**:
    - 3x Buck (step-down) converters for main rails (VPROC for CPU, VPA for RF/power amp, VSYS for system)
    - 23x LDOs for various subsystems [^824^]
  - **Audio**: Full integrated audio CODEC + Class AB/D amplifier (see Audio section)
    - Uplink/downlink audio CODEC
    - Mono 0.7W into 8 Ohm speaker amplifier
    - Headphone output driver
  - **Real-Time Clock**: 32.768 kHz crystal oscillator for RTC
  - **LED Drivers**: 4x ISINK channels for indicator LEDs (register/PWM/breath modes)
  - **Fuel Gauge**: Precision voltage, temperature, and current measurement [^824^]
  - **Protection**: Over-current, thermal overload, programmable UVLO, watchdog timer
  - **Interface**: SPI to MT6572 SoC + PMIC wrapper (pwrap) protocol [^825^]
  - **GPIO**: Multiple multifunction GPIO pins available
- **Connection to SoC**: SPI interface (SPI_CLK, SPI_MOSI, SPI_MISO, SPI_CSN) + interrupt line (INT) + control signals
- **Datasheet/Ref**: MT6323 Technical Brief (MediaTek confidential) [^824^] [^823^]
- **Sources**: [^824^] [^823^] [^825^] [^826^] [^765^]

---

## 18. Antennas

- **FM Radio Antenna**:
  - **Type**: Wire antenna (headphone cable acts as FM antenna) [^773^]
  - **Location**: Headphone jack sleeve contact
  - **Mechanism**: When headphones are plugged in, the cable acts as a ~1m monopole antenna for 88-108 MHz
  - **Performance**: "The longer you can make your headphones, the better it functions as an antenna" [^773^]
  
- **Bluetooth Antenna**:
  - **Type**: PCB trace antenna or small ceramic chip antenna
  - **Location**: Likely on main PCB, near MT6572/MT6627 RF section
  - **Band**: 2.4 GHz ISM band

- **WiFi Antenna**:
  - Likely shared with Bluetooth antenna (combo antenna)
  - **Note**: WiFi is not enabled in firmware

- **GPS Antenna** (if equipped):
  - Not used in Y1 (no GPS functionality exposed)

- **Cellular Antennas** (MT6572 modem capability):
  - Not used in Y1 (no cellular function; antennas not populated)

- **Sources**: [^773^] [^826^] [^213^]

---

## 19. microSD Slot Analysis

**This is a critical finding for the Y1.**

Contrary to what many buyers assume, the Y1 does NOT have soldered NAND or eMMC storage. Instead:

- The "internal storage" is a **physically removable microSD card** sitting in an internal microSD slot
- The card is not accessible from outside the device - you must disassemble to reach it
- This design choice is both a blessing and a curse:
  - **Pro**: If the storage fails, you can replace it. You can upgrade capacity.
  - **Con**: No hot-swappable expansion. Must disassemble to change.

**microSD Card Replacement Procedure** [^802^]:
1. Pry open the case (credit card recommended; plastic is soft)
2. Carefully disconnect the ribbon cable connecting front to back
3. Unscrew 3 tiny Phillips screws holding the PCB
4. Gently pry up the speaker (adhesive-mounted)
5. Lift the PCB from the left side and flip up
6. Remove tape covering the microSD slot
7. Swap the microSD card (must be FAT32 formatted)
8. Reassemble
9. **CRITICAL**: After swapping, plug into USB, enable USB connection, then safely eject. The device will reindex files.

**Confirmed Compatible Card Sizes**: Up to 256GB+ tested by users [^804^]

**Format Requirement**: FAT32 (confirmed by Innioasis support via email) [^802^]

**Brand Note**: Samsung cards recommended; SanDisk may have compatibility issues with some DAPs [^802^]

- **Sources**: [^802^] [^796^] [^780^] [^804^] [^17^]

---

## 20. Rockbox Custom Firmware

The Innioasis Y1 has an active community around custom firmware, specifically Rockbox.

- **Rockbox Port**: Community-developed, not official Rockbox [^5^] [^8^]
  - GitHub: `multiwirth/rockbox-y1` - Rockbox Android fork for Y1
  - Runs on top of Android (Y1 runs Android internally, Rockbox is an app that replaces the UI)
- **Key Features**:
  - Dual-boot between stock firmware and Rockbox
  - Custom themes (240p and 360p versions)
  - Enhanced codec support
  - Gapless playback
  - Customizable UI
  - Haptic wheel vibration with adjustable intensity
  - FM radio launcher
- **Controls in Rockbox** [^5^]:
  - Scroll wheel: Up/Down (navigation) or Volume (in Now Playing)
  - Center press (short): Accept/Enter
  - Center press (long): Turn off screen
  - Menu/Back button: Cancel/Back
  - Media buttons: Track skip actions
- **Installation Methods**:
  - **Y1 Helper** (Windows/Mac) - recommended graphical tool
  - **SP Flash Tool** (cross-platform) - for full ROM flashing
  - **MTKclient** (Linux) - command-line tool for MediaTek devices
  - Root required (Framaroot method available) [^5^]
- **Limitations**:
  - WiFi not enabled in any current ROM
  - Rockbox may randomly crash (usually self-recovers)
  - No plugins/games in community build
  - Bluetooth support works but is basic (SBC only)
- **Sources**: [^5^] [^8^] [^832^] [^7^] [^17^] [^773^]

---

## Bill of Materials Summary

| Component | Part Number | Est. Cost |
|-----------|-------------|-----------|
| SoC | MediaTek MT6572 | ~$3-5 |
| PMIC/Codec/Amp | MediaTek MT6323 | ~$1-2 |
| RAM | 256MB LPDDR2 (PoP) | ~$1-2 |
| Storage | microSD 64-128GB | ~$3-8 |
| LCD | 2.4" 480x360 TFT (generic) | ~$2-3 |
| Click Wheel | Custom rotary encoder assembly | ~$1-2 |
| Battery | 1250mAh Li-ion pouch | ~$1-2 |
| Haptic Motor | ERM coin motor 8x3mm | ~$0.20 |
| Speaker | 8 Ohm micro speaker | ~$0.30 |
| USB-C Connector | Generic USB-C 2.0 | ~$0.30 |
| Headphone Jack | 3.5mm TRRS | ~$0.20 |
| PCB + Passives | 4-layer FR4 | ~$1-2 |
| Case + Buttons | Injection molded ABS/PC | ~$1-2 |
| **Total BOM** | | **~$15-30** |

---

## Key Findings & Notes

1. **No Dedicated DAC**: The single biggest audio quality limitation. Uses MT6323 PMIC audio codec, same as a budget smartphone from 2013. Sound quality is acceptable for casual listening but not for audiophiles.

2. **microSD, not NAND**: The internal storage is a removable microSD card. This is unusual for a DAP and means storage failures are recoverable, but also means there's no external expansion without disassembly.

3. **Repurposed Phone SoC**: The MT6572 is a 2013 smartphone SoC. The Y1 effectively disables most of its features (cellular, camera, 3G modem, GPS) and uses it purely as an application processor + audio engine.

4. **No External microSD Slot**: Despite the internal storage being microSD, there's no external slot for easy expansion. This is a significant design limitation.

5. **Bluetooth 4.2 SBC Only**: No high-quality Bluetooth codecs. Wireless audio will be compressed and lower quality than wired.

6. **WiFi Disabled**: The hardware likely supports WiFi but it's not enabled in any firmware. Cannot stream, download podcasts, or use network features.

7. **Active Community**: Despite budget hardware, the Y1 has an enthusiastic modding community with Rockbox dual-boot, custom themes, and an Updater tool.

8. **Build Quality**: Plastic case (good), plastic screen (scratches easily), click wheel works well but isn't premium, mono speaker is functional. Overall "you get what you pay for" at ~$40.

9. **Battery Life**: Excellent for the category. 25-40 hours of music playback depending on format and volume.

10. **USB Mass Storage**: Shows up as a regular USB drive, not MTP. Makes file transfer simple across all operating systems.

---

## References

### FCC Filings
- [^757^] FCC ID 2A6DB-Y1 - Internal Photos: https://fccid.io/2A6DB-Y1/Internal-Photos/Internal-Photos-6262700
- [^763^] FCC ID 2A6DB-Y1 - Test Report Details
- [^771^] Device.Report - Shenzhen Innioasis Technology Y1

### Datasheets & Technical Documents
- [^74^] MediaTek MT6572 SoC Specs (NotebookCheck): https://www.notebookcheck.net/MediaTek-MT6572-SoC.111468.0.html
- [^213^] MediaTek MT6572 Press Release: https://www.mediatek.com/press-room/mediatek-launches-the-worlds-first-integrated-platform-for-entry-smartphones-featuring-dual-core-hspa-soc
- [^754^] MT6572 Datasheet (PhoneDB): https://phonedb.net/index.php?m=processor&id=404&c=mediatek_mt6572&d=detailed_specs
- [^755^] MT6572 Datasheet (Datasheet4U): https://datasheet4u.com/datasheets/MediaTek/MT6572/1094073
- [^756^] MT6572 Specs (Chinese): https://m.16rd.com/thread-14601-1-1.html
- [^824^] MT6323 PMIC Technical Brief: https://freedelivery.com.ua/files/datasheets/mt6323.pdf
- [^823^] MT6323 Datasheet (Datasheet4U): https://datasheet4u.com/datasheets/MEDIATEK/MT6323/770421
- [^825^] MT6323 Linux Device Tree Bindings: https://www.kernel.org/doc/Documentation/devicetree/bindings/mfd/mediatek%2Cmt6397.yaml
- [^826^] MT6572+MT6323 Platform Description (FCC): https://fcc.report/FCC-ID/GAO-BLEYD/2349533.pdf
- [^837^] MTK USB 2.0/OTG Design Guide: http://www.czwtech.com/uploadfile/cfile/2010101394115469.pdf

### Official Sources
- [^760^] Innioasis Y1 Official Specs (64GB): https://innioasis.net/product/64gb-innioasis-brand-y1-walkman-music-player/
- [^762^] Innioasis Y1 Official Specs (manuals.plus): https://manuals.plus/m/db9df78782933adce972bd7284cd03a1014dd50f63deefcb8aeaa6af6f150e66
- [^759^] Innioasis Official Store: https://www.innioasis.com/products/y1
- [^244^] Y1 User Manual PDF: https://support.innioasis.com/download/user_manual/Y1_Manual-English.pdf
- [^777^] Innioasis Y1 Product Page: https://www.innioasis.com/products/y1

### Reviews & Community
- [^17^] Joel Chrono Innioasis Y1 Review: https://joelchrono.xyz/blog/innioasis-y1-review/
- [^773^] Reddit Review - Innioasis Y1: https://www.reddit.com/r/DigitalAudioPlayer/comments/1abvzgt/a_review_of_the_innioasis_y1/
- [^811^] Reddit Review (same as above with more detail): https://www.reddit.com/r/DigitalAudioPlayer/comments/1abvzgt/a_review_of_the_innioasis_y1/
- [^753^] HiFi Walker Y1 Analysis: https://hifiwalker.com/blogs/dap-guides-tips/innioasis-y1-review-2026-complete-music-player-analysis
- [^779^] HiFi Walker Comparison: https://hifiwalker.com/blogs/dap-guides-tips/innioasis-y1-review-2026-complete-music-player-analysis

### Rockbox & Custom Firmware
- [^5^] Rockbox Y1 GitHub (multiwirth): https://github.com/multiwirth/rockbox-y1
- [^8^] Rockbox Installation Blog: https://joelchrono.xyz/blog/rockbox-innioasis-y1-install-stuff-ramble/
- [^832^] Reddit Rockbox Issues: https://www.reddit.com/r/innioasis/comments/1rnl4vc/issues_with_rockbox_y1/
- [^7^] Y1 Firmware Downloads: https://innioasis.app/firmware.html
- [^2^] Head-Fi Y1 Thread: https://www.head-fi.org/threads/innioasis-y1-ipod-clone-with-rockbox-support.978265/

### Disassembly & microSD
- [^764^] iFixit Disassembly Guide: https://zh.ifixit.com/Guide/Disassembling+Innioasis+Y1+Case/169709
- [^761^] Reddit Disassembly Tips: https://www.reddit.com/r/innioasis/comments/1qc838t/cant_disassemble_innioasis_y1/
- [^802^] microSD Replacement Tutorial (Patreon): https://www.patreon.com/posts/how-to-replace-146823247
- [^796^] Reddit - SD Card Inside Y1: https://www.reddit.com/r/innioasis/comments/1ohn0ae/the_sd_card_inside_my_innoasis_y1/
- [^804^] TikTok SD Card Upgrade Guide: https://www.tiktok.com/@xakaveli/video/7602292684761369886
- [^780^] YouTube Comments on Y1 Review: https://www.youtube.com/watch?v=8GL5ISDsdt0

### Reference Devices with MT6572
- [^772^] Cubot GT72 (MT6572, 256MB RAM): https://www.devicespecifications.com/en/model/fa712a8d
- [^774^] Orange Pi i96 (MT6572, 256MB LPDDR2): https://wikidevi.wi-cat.ru/Orange_Pi_i96

### MT6572 Platform References
- [^757^] OPPO R829 MT6572 Platform FCC Filing: https://fcc.report/FCC-ID/R9C-R831/2135849.pdf
- [^765^] MT6572 Datasheet (Scribd): https://www.scribd.com/document/398302050/MT6572-MediaTek-pdf
- [^764^] LinuxGizmos MT6572 Article: https://linuxgizmos.com/mediatek-mt6572-dual-core-arm-cortex-a7/
