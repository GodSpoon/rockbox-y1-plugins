# Dimension 01: Y1 Plugin Build System & Infrastructure Deep Dive

**Date**: 2026-06-11
**Researcher**: Embedded Systems Research Agent
**Scope**: How to get Rockbox plugins and games compiling and running on the Innioasis Y1
**Searches Conducted**: 24

---

## Executive Summary

The Innioasis Y1 Rockbox community fork (`rockbox-y1/rockbox`, 78 stars, ~210 commits ahead of upstream) runs Rockbox as an **Android-hosted application** using SDL (`--target=android`). The fork already includes a critical commit (`321b57a`, "Enables most plugins") that activated plugin compilation in the SOURCES files. However, **plugins are NOT working on the Y1** at the time of the Reddit discussions (2 months ago). The `rockbox-y1` repo has 210 commits ahead of upstream including plugin-enabling work, Doom fixes, and keymap adjustments. The path to getting plugins working involves understanding the Rockbox plugin loader architecture, the `rb->` API, the SOURCES/CATEGORIES build system, and the Android-hosted target differences from native targets.

**Key blocker**: The Android-hosted (`PLATFORM_HOSTED`) build differs from native targets in how plugins are loaded, memory is managed, and `.rock` files are built. The Y1's 480x360 screen, lack of touch input (physical scroll wheel + buttons only), and 128MB RAM allocation are critical constraints.

---

## Section 1: The Rockbox Plugin Architecture

### 1.1 Plugin Loader and `.rock` File Format

Claim: Rockbox plugins are compiled as ELF-like binaries with `.rock` extension. They use a custom header structure with magic number and API version checking.
Source: Rockbox git - apps/plugin.h
URL: https://git.rockbox.org/cgit/rockbox.git/tree/apps/plugin.h
Date: 2026-02-24 (latest commit)
Excerpt:
```c
#define PLUGIN_MAGIC 0x526F634B /* RocK */
#define PLUGIN_API_VERSION 284

struct plugin_header {
    struct lc_header lc_hdr; /* must be the first */
    enum plugin_status(*entry_point)(const void*);
    const struct plugin_api **api;
    size_t api_size;
};
```
Context: The plugin loader checks `PLUGIN_MAGIC` and `PLUGIN_API_VERSION` before loading any `.rock` file. If the API version mismatches, the plugin is rejected with "Incompatible Version" error.
Confidence: high

### 1.2 The `rb->` Plugin API Pointer

Claim: All plugins access Rockbox core functionality through a global `rb` pointer of type `struct plugin_api*`. This pointer is initialized by the plugin loader before calling `plugin_start()`.
Source: Rockbox git - apps/plugin.h, rockbox-zig mirror
URL: https://git.rockbox.org/cgit/rockbox.git/tree/apps/plugin.h, https://tangled.org/tsiry-sandratraina.com/rockbox-zig/tree/375a6bc9b1e6a7fa14daff1e82a4b82547f7d9bc/apps/plugins/reversi
Date: 2008 (SVN r19776) / 2026 (current)
Excerpt:
```c
/* loader-initialized global plugin API:
   struct plugin_api *rb is declared in PLUGIN_HEADER, and pointed to
   by __header.api. The loader uses this pointer to initialize rb
   before calling entry_point */

/* Example usage in helloworld.c: */
rb->splash(HZ*2, "Hello world!");
```
Context: The `rb` pointer provides access to ~300+ functions including LCD drawing, file I/O, audio control, button input, memory management, and more. Plugins must `#include "plugin.h"` which defines this interface.
Confidence: high

### 1.3 Plugin Entry Point

Claim: Every plugin must implement `plugin_start(const void* parameter)` as its entry point and return an `enum plugin_status` value.
Source: Rockbox GitHub - helloworld.c
URL: https://github.com/Rockbox/rockbox/blob/master/apps/plugins/helloworld.c
Date: Current
Excerpt:
```c
/* mandatory include for all plugins */
#include "plugin.h"

/* this is the plugin entry point */
enum plugin_status plugin_start(const void* parameter)
{
    (void)parameter;
    rb->splash(HZ*2, "Hello world!");
    return PLUGIN_OK;
}
```
Context: Return codes include `PLUGIN_OK` (success), `PLUGIN_ERROR` (failure), `PLUGIN_USB_CONNECTED` (USB was inserted during plugin run), `PLUGIN_POWEROFF`, `PLUGIN_GOTO_WPS`, and `PLUGIN_GOTO_PLUGIN`. Values 1-255 are reserved for `exit()` status codes.
Confidence: high

### 1.4 Plugin Header Macro (PLATFORM_NATIVE vs PLATFORM_HOSTED)

Claim: The `PLUGIN_HEADER` macro differs between native targets and hosted targets (like Android). Native targets embed plugin start/end addresses; hosted targets use NULL since the host OS handles memory.
Source: Rockbox git - apps/plugin.h
URL: https://git.rockbox.org/cgit/rockbox.git/tree/apps/plugin.h
Date: Current
Excerpt:
```c
#ifdef PLUGIN
#if (CONFIG_PLATFORM & PLATFORM_NATIVE)
#define PLUGIN_HEADER \
    const struct plugin_api *rb DATA_ATTR; \
    const struct plugin_header __header \
    __attribute__ ((section (".header")))= { \
    { PLUGIN_MAGIC, TARGET_ID, PLUGIN_API_VERSION, \
      plugin_start_addr, plugin_end_addr, }, \
    plugin__start, &rb, sizeof(struct plugin_api) };
#else /* PLATFORM_HOSTED */
#define PLUGIN_HEADER \
    const struct plugin_api *rb DATA_ATTR; \
    const struct plugin_header __header \
    __attribute__((visibility("default"))) = { \
        { PLUGIN_MAGIC, TARGET_ID, PLUGIN_API_VERSION, NULL, NULL }, \
        plugin__start, &rb, sizeof(struct plugin_api) };
#endif
#endif
```
Context: This is critical for Y1 because Android is a PLATFORM_HOSTED target. The `.header` section and address fields are not used - instead, the plugin loader on hosted targets uses `visibility("default")` to find the header via dynamic symbol resolution.
Confidence: high

---

## Section 2: Y1 Fork Plugin Status

### 2.1 The "Enables most plugins" Commit

Claim: On Feb 27, 2026, the Y1 fork made commit `321b57acb1f2c15662ea7ffddb77ebcf0a70a83a` titled "Enables most plugins" which modified 94 files, adding 291 lines and removing 250 lines across SOURCES files, SUBDIRS, bitmaps, and Android scripts.
Source: rockbox-y1/rockbox GitHub
URL: https://github.com/rockbox-y1/rockbox/commit/321b57acb1f2c15662ea7ffddb77ebcf0a70a83a
Date: 2026-02-27
Excerpt: Files changed include `apps/plugins/SUBDIRS`, `apps/plugins/SOURCES`, `apps/plugins/bitmaps/*/SOURCES`, `android/scripts/99Y1ButtonScript`, `apps/plugins/sdl/`, `apps/plugins/lua_scripts/`, and many more.
Context: This commit was the major effort to enable plugin compilation on the Y1 build. It modified the SOURCES files to include plugins that were previously excluded from the Android build.
Confidence: high

### 2.2 Plugin Directories Present in Y1 Fork

Claim: The Y1 fork's `apps/plugins/` directory contains all major plugin categories including games, emulators, utilities, and viewers.
Source: rockbox-y1/rockbox GitHub - apps/plugins tree
URL: https://github.com/rockbox-y1/rockbox/tree/y1/apps/plugins
Date: 2026-02-27
Excerpt: Present directories include: `beatbox/`, `chessbox/`, `clock/`, `doom/`, `fft/`, `fractals/`, `frotz/`, `goban/`, `imageviewer/`, `lua/`, `lua_scripts/`, `midi/`, `mikmod/`, `mpegplayer/`, `pacbox/`, `pdbox/`, `picross/`, `pictureflow/`, `puzzles/`, `reversi/`, `rockboy/`, `sdl/`, `sudoku/`, `text_viewer/`, `xrick/`, `xworld/`, `zxbox/`, plus ~50 single-file plugins.
Context: The Doom plugin has a specific fix commit "Make doom playable" (971924990a82ce21957bc2b5c3dacd47a8070bcd). Rockboy (Game Boy emulator), ZXBox (ZX Spectrum), Xrick, and SDL-based games (Duke3D, Quake, Wolf3D) are all present.
Confidence: high

### 2.3 Reddit Confirmation: Plugins NOT Working

Claim: A Reddit user confirmed that game emulators (Game Boy, ZX Spectrum, Doom) do NOT work on the Innioasis Y1 with Rockbox, responding simply "No" to a question about emulator functionality.
Source: Reddit - r/rockbox
URL: https://www.reddit.com/r/rockbox/comments/1p47108/apps_and_games_on_innioasis_y1/
Date: ~2 months ago (from research date)
Excerpt:
```
WPS7790: "with rockbox installed on the innioasis do the game emulators work, 
           eg gameboy, ZX spectrum, Doom etc like they do on when rockbox is on an ipod?"
mexthumb: "No"
```
Context: Another user (TerribleHorror9866) reported that "when I go to the plugins section, no games or applications appear." This suggests either plugins aren't compiled in, aren't installed in the right directory, or the menu isn't configured to show them. The Y1 uses physical buttons (scroll wheel + center button) rather than touch, which affects navigation.
Confidence: high

### 2.4 Another Reddit Thread

Claim: On r/innioasis, a user asked if the Y1 with Rockbox has game emulators, confirming community interest in plugin functionality.
Source: Reddit - r/innioasis
URL: https://www.reddit.com/r/innioasis/comments/1mubcy4/does_an_innioasis_y1_with_rockbox_have_game/
Date: ~6 months ago
Excerpt: "I have seen with ipods that with rockbox you are able to play gameboy, gameboy color, nes, etc on them. Is this the same with a rockboxed Innioasis..."
Context: This confirms plugins/games are a highly desired feature for the Y1 community.
Confidence: high

---

## Section 3: The Rockbox Build System for Plugins

### 3.1 SOURCES Files - Controlling What Gets Built

Claim: The `apps/plugins/SOURCES` file is a C-preprocessed list that determines which plugins are compiled into `.rock` files for a given target. It uses `#ifdef` conditions based on target capabilities.
Source: rockbox-y1/rockbox GitHub - apps/plugins/SOURCES
URL: https://github.com/rockbox-y1/rockbox/blob/y1/apps/plugins/SOURCES
Date: 2026-02-27 (keylock fixes)
Excerpt:
```c
/* plugins common to all models */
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
...
```
Context: The SOURCES file is processed by the Makefile system. Each `.c` file listed becomes a `.rock` plugin. Multi-file plugins (like doom, rockboy, midi) use separate `.make` files and `SUBDIRS` entries. The `SOURCES.app_build` variant is used for application builds.
Confidence: high

### 3.2 CATEGORIES File - Menu Organization

Claim: The `apps/plugins/CATEGORIES` file maps each plugin to a menu category (games, apps, viewers, demos) that determines where it appears in the Rockbox "Browse Plugins" menu.
Source: rockbox-y1/rockbox GitHub - apps/plugins/CATEGORIES
URL: https://github.com/rockbox-y1/rockbox/blob/y1/apps/plugins/CATEGORIES
Date: 2026-02-23
Excerpt:
```
2048,games
alarmclock,apps
announce_status,demos
blackjack,games
bubbles,games
calculator,apps
chessbox,games
doom,games
rockboy,games
xrick,games
zxbox,games
helloworld,demos
```
Context: Every plugin must have an entry in CATEGORIES. Without it, the plugin won't appear in the menu even if compiled. Categories are: `games`, `apps`, `viewers`, `demos`.
Confidence: high

### 3.3 SUBDIRS File

Claim: The `apps/plugins/SUBDIRS` file controls which multi-file plugin directories are built. Single-file plugins (listed in SOURCES) don't need SUBDIRS entries.
Source: Rockbox git - apps/plugins/Makefile history
URL: https://git.rockbox.org/cgit/rockbox.git/log/apps/plugins/Makefile
Date: 2026-02-24
Excerpt: Multi-file plugins like `doom/`, `rockboy/`, `midi/`, `reversi/` require SUBDIRS entries because they have their own Makefiles (e.g., `doom.make`, `rockboy.make`).
Context: The "Enables most plugins" commit (321b57a) modified `apps/plugins/SUBDIRS` to include plugin directories that were previously excluded from the Android build.
Confidence: high

### 3.4 Build Process Overview

Claim: The Rockbox build process for Android uses: `tools/configure` -> `make` -> `make zip` -> `make apk`.
Source: rockbox-y1/rockbox GitHub - android/README and android/building.md
URL: https://github.com/rockbox-y1/rockbox/tree/y1/android
Date: 2026-02-23
Excerpt:
```
1. Create a separate build folder. Do not build in this source directory.
2. Run "../tools/configure". Choose the "Android" target and input your screen resolution.
3. Run "make"
4. Run "make zip". This has to be run the first time, and any time themes or plugins have changed.
5. Run "make apk"
6. Optional: Install on your target/emulator
```
Context: Environment variables `ANDROID_SDK_PATH` and `ANDROID_NDK_PATH` must be set. The `installToolchain.sh` script can set up the Android NDK r10e. The Y1 fork uses `buildapk.sh` for APK packaging.
Confidence: high

### 3.5 Compiling Individual Plugins

Claim: Individual plugins can be compiled without a full rebuild using `make $PWD/apps/plugins/<plugin>.rock` after the initial full build.
Source: Rockbox-dev mailing list archive
URL: https://rockbox-dev.cool.haxx.narkive.com/ewDpGpll/beginner-question-compile-only-a-single-plugin
Date: 2011-11-28
Excerpt:
```
Sebastian Aus: "make $PWD/apps/plugins/<plugin>.rock
But for this to work you need to have integrated the plugin into the build system; 
which you have probably done if it's compiling as part of the whole-rockbox-compilation."
```
Context: This is useful for development iteration. The plugin must already be registered in SOURCES and CATEGORIES for this to work.
Confidence: high

### 3.6 Simulator for Testing

Claim: The Rockbox simulator (`./rockboxui`) can run plugins for testing without physical hardware. It uses the SDL backend.
Source: Rockbox-dev mailing list, rasher.dk
URL: https://rockbox-dev.cool.haxx.narkive.com/ewDpGpll/beginner-question-compile-only-a-single-plugin, http://rasher.dk/rockbox/simulator/
Date: 2011, 2018
Excerpt:
```
Jeff: "create a test folder inside the svn checkout folder, use '../tools/configure' 
in it and specify a simulator build, then 'make', then 'make fullinstall'. 
Run the sim with './rockboxui'."
```
Context: For Y1 plugin development, the simulator is invaluable. Use `--target=sdlapp` with configure for an SDL-based simulator build. The simulator runs on Linux, macOS, and Windows.
Confidence: high

---

## Section 4: Android/Hosted Target Specifics

### 4.1 Hosted vs Native Target Differences

Claim: Rockbox distinguishes between PLATFORM_NATIVE (bare-metal firmware) and PLATFORM_HOSTED (runs as app on another OS). The Android build is PLATFORM_HOSTED, which affects plugin loading, memory management, and binary format.
Source: Rockbox Wikipedia, Rockbox git - plugin.h
URL: https://en.wikipedia.org/wiki/Rockbox, https://git.rockbox.org/cgit/rockbox.git/tree/apps/plugin.h
Date: 2010/2026
Excerpt:
```
Wikipedia: "In 2010, work began on supporting 'hosted' architectures where Rockbox 
runs as an application inside a more complex operating system."

plugin.h:
#if (CONFIG_PLATFORM & PLATFORM_NATIVE)
    // uses .header section with start/end addresses
#else /* PLATFORM_HOSTED */
    // uses visibility("default") for dynamic loading, NULL addresses
#endif
```
Context: On native targets, plugins are loaded at fixed memory addresses. On hosted targets, the OS handles memory allocation and the plugin loader uses dynamic loading via the host OS.
Confidence: high

### 4.2 Memory Allocation on Android

Claim: The Y1 fork increased memory allocation from 8MB to 128MB in the Android build, enabling larger plugins to run.
Source: rockbox-y1/rockbox GitHub - android/android.make
URL: https://github.com/rockbox-y1/rockbox/blob/y1/android/android.make
Date: 2025-10-02
Excerpt: Commit message "Increase memory allocation from 8MB to 128MB, remove old references to..."
Context: Native Rockbox targets often have 2-64MB RAM. The Y1 has 256MB total, with 128MB allocated to Rockbox. This is more than enough for plugins including Doom and Rockboy. A 2025 commit also increased the plugin buffer to 2MB on high-RAM targets.
Confidence: high

### 4.3 Android Build Files

Claim: The Y1 Android build uses a combination of Makefiles (`android.make`, `buildapk.sh`), Ant (`build.xml`), and traditional Android packaging rather than modern Gradle.
Source: rockbox-y1/rockbox GitHub - android/
URL: https://github.com/rockbox-y1/rockbox/tree/y1/android
Date: Current
Excerpt: Key files:
- `android/android.make` - Main Makefile for Android native build
- `android/buildapk.sh` - Script to package APK
- `android/build.xml` - Ant build configuration
- `android/AndroidManifest.xml` - Android app manifest
- `android/installToolchain.sh` - NDK setup script
- `android/building.md` - Build instructions
Context: This is NOT a standard Gradle/Android Studio project. It uses the older Ant-based Android build system. The native code is built via the Rockbox configure/Makefile system, then packaged into an APK.
Confidence: high

### 4.4 Screen Resolution Build Options

Claim: The Y1 supports two build configurations: 240p (320x240, for iPod theme compatibility) and 360p (480x360 native resolution).
Source: multiwirth/rockbox-y1 GitHub README
URL: https://github.com/multiwirth/rockbox-y1
Date: 2026-01-14
Excerpt:
```
The Innioasis Y1 has a 480x360px screen. Most Rockbox themes were developed for 
devices with a resolution of 320x240px screens. Those themes usually do not work 
on a 360p Rockbox Android build. Therefore there are 2 versions of this Rockbox port.
```
Context: The 240p build scales themes down; the 360p build uses native resolution. Plugin bitmaps need to match the selected resolution. The "Enables most plugins" commit added 480x360 bitmaps for the 360p build.
Confidence: high

---

## Section 5: Plugin API Deep Dive

### 5.1 Key `struct plugin_api` Functions

Claim: The `plugin_api` structure contains ~300 function pointers providing access to LCD, buttons, file I/O, audio, memory, and system functions.
Source: Rockbox git - apps/plugin.h
URL: https://git.rockbox.org/cgit/rockbox.git/tree/apps/plugin.h
Date: Current
Excerpt: Key function categories:
```c
/* LCD / Display */
void (*lcd_clear_display)(void);
void (*lcd_putsxy)(int x, int y, const unsigned char *string);
void (*lcd_bitmap)(const fb_data *src, int x, int y, int width, int height);

/* Buttons */
long (*button_get)(bool block);
long (*button_get_w_tmo)(int ticks);

/* File I/O */
int (*open)(const char *path, int oflag, ...);
ssize_t (*read)(int fildes, void *buf, size_t nbyte);

/* Audio */
void (*audio_play)(unsigned long elapsed, unsigned long offset);
void (*audio_stop)(void);

/* Memory */
void* (*plugin_get_buffer)(size_t *buffer_size);
void* (*plugin_get_audio_buffer)(size_t *buffer_size);

/* Plugin loader */
int (*plugin_open)(const char *path, const char *parameter);
```
Context: Plugins are sandboxed - they can only call functions exposed through `rb->`. No direct OS access is available (though on hosted targets, the underlying OS can be accessed through the hosted platform layer).
Confidence: high

### 5.2 Plugin API Version Compatibility

Claim: `PLUGIN_API_VERSION` is currently 284. Any change to the `plugin_api` struct requires incrementing this version, which invalidates all previously compiled `.rock` files.
Source: Rockbox git - apps/plugin.h
URL: https://git.rockbox.org/cgit/rockbox.git/tree/apps/plugin.h
Date: 2026-02-24
Excerpt:
```c
#define PLUGIN_API_VERSION 284
/* 239 Marks the removal of ARCHOS HWCODEC and CHARCELL */

/* NOTE: To support backwards compatibility, only add new functions at
         the end of the structure. Every time you add a new function,
         remember to increase PLUGIN_API_VERSION. */
```
Context: The Y1 fork (210 commits ahead of upstream) likely has a different API version than upstream. All plugins must be compiled against the same Rockbox version they will run on.
Confidence: high

### 5.3 `plugin_ram_size` and Memory Buffers

Claim: Plugins get memory from `plugin_get_buffer()` and `plugin_get_audio_buffer()`. On the Y1 with 128MB allocation, there is substantial space available. The audio buffer can be temporarily borrowed by plugins.
Source: Rockbox git - apps/plugin.h, android/android.make commit
URL: https://git.rockbox.org/cgit/rockbox.git/tree/apps/plugin.h, https://github.com/rockbox-y1/rockbox/blob/y1/android/android.make
Date: 2026 / 2025-10-02
Excerpt:
```c
void* (*plugin_get_buffer)(size_t *buffer_size);
void* (*plugin_get_audio_buffer)(size_t *buffer_size);
void (*plugin_release_audio_buffer)(void);
```
Context: `plugin_get_buffer()` returns the main plugin memory buffer. Large plugins like Doom and Rockboy need significant memory. The 128MB allocation on Y1 should be sufficient - the upstream commit "Increase plugin buffer size to 2MB" (Sept 2025) shows headroom on high-RAM targets.
Confidence: high

---

## Section 6: What Plugins Need Y1-Specific Adaptation

### 6.1 Screen Size and Resolution

Claim: The Y1 has a 480x360 screen. Plugins with hardcoded coordinates or bitmap assets need 480x360 versions of their graphics.
Source: multiwirth/rockbox-y1 README, "Enables most plugins" commit
URL: https://github.com/multiwirth/rockbox-y1, https://github.com/rockbox-y1/rockbox/commit/321b57acb1f2c15662ea7ffddb77ebcf0a70a83a
Date: 2026-01-14 / 2026-02-27
Excerpt: The "Enables most plugins" commit added 480x360 bitmaps:
```
bubbles_bubble.480x360x1.bmp
bubbles_background.480x360x16.bmp
invadrox_background.480x360x16.bmp
jewels.480x360x16.bmp
pegbox_header.480x60x16.bmp
```
Context: Plugin bitmaps are resolution-specific. The build system includes the right bitmaps based on `LCD_WIDTH` and `LCD_HEIGHT` configured at build time. For 240p builds, existing 320x240 assets are scaled.
Confidence: high

### 6.2 Input Method (No Touch)

Claim: The Y1 has no touchscreen - it uses a physical scroll wheel (up/down), center button (select), and media buttons (next/previous). This requires keymap adaptations for every plugin.
Source: multiwirth/rockbox-y1 README
URL: https://github.com/multiwirth/rockbox-y1
Date: 2026-01-14
Excerpt:
```
I mostly added quick hacks to make this usable on a device without any touch inputs.

Controls:
- Scroll Wheel (Most Screens): Up / Down
- Scroll Wheel (Now Playing screen): Volume
- Center (Short): Accept / Enter
- Center (Long): Turn Off Screen
- Menu/Back: Cancel / Back
- Media Buttons: Media Actions
```
Context: The Y1 fork has keymap files in `apps/keymaps/` and `apps/plugins/keymaps/`. The "Fixes keylock" commit (5a86855) and similar commits show ongoing keymap refinement work.
Confidence: high

### 6.3 Plugins Most Likely to Work Out-of-the-Box

Based on analysis of the Y1 fork's plugin list and the simplicity of the plugins:

1. **helloworld** - Minimal, no input needed, pure API test
2. **calculator** - Simple button-based input
3. **clock** - Display only with minimal button use
4. **cube** - 3D demo, minimal input
5. **credits** - Display-only scroll
6. **jackpot** - Simple button game
7. **logo** - Display only
8. **stopwatch** - Start/stop/reset only
9. **text_viewer** - Scroll wheel maps naturally to page up/down
10. **2048** - Grid-based, scroll wheel + select works

### 6.4 Plugins Requiring More Adaptation

1. **Doom** - Needs WAD files, many buttons, significant memory
2. **Rockboy** - Game Boy emulator needs ROM files, precise button timing
3. **ZXBox** - ZX Spectrum emulator, keyboard input needed
4. **Xrick** - Rick Dangerous clone, action game buttons
5. **Chessbox** - Chess needs cursor navigation
6. **SDL-based games** (Duke3D, Quake, Wolf3D) - Heavy SDL dependencies

---

## Section 7: Development Environment Setup

### 7.1 Build Prerequisites

Claim: Building Rockbox for Y1 requires: Linux/macOS/WSL, Android SDK, Android NDK r10e+, cross-compiler toolchain, Perl, and standard build tools.
Source: rockbox-y1/rockbox GitHub - android/README, android/building.md
URL: https://github.com/rockbox-y1/rockbox/tree/y1/android
Date: Current
Excerpt:
```
Prerequisites:
- Download and install the Android SDK and NDK r10e, or run installToolchain.sh
- Set ANDROID_SDK_PATH and ANDROID_NDK_PATH environment variables
- Install: build-essential libtool-bin flex bison texinfo perl
```
Context: The Y1 fork has `installToolchain.sh` to automate NDK setup. Building on Windows requires WSL or Cygwin. The `tools/configure` script detects the compiler and generates Makefiles.
Confidence: high

### 7.2 Build Steps for Y1

```bash
# 1. Clone the fork
git clone https://github.com/rockbox-y1/rockbox.git
cd rockbox

# 2. Create build directory
mkdir build && cd build

# 3. Set environment variables
export ANDROID_SDK_PATH=/path/to/android-sdk
export ANDROID_NDK_PATH=/path/to/android-ndk-r10e

# 4. Configure for Android target
cd build
../tools/configure
# Choose: Android target
# Enter LCD width: 480 (or 320 for 240p)
# Enter LCD height: 360 (or 240 for 240p)
# Enter DPI: ~160

# 5. Build everything (including plugins)
make -j$(nproc)

# 6. Package with themes and plugins
make zip

# 7. Build APK
make apk

# 8. Install on device
adb install -r rockbox.apk
```

### 7.3 Testing with Simulator

```bash
# 1. Create sim build directory
mkdir build-sim && cd build-sim

# 2. Configure for SDL simulator
../tools/configure
# Choose: SDL application (sdlapp)
# Enter your desired screen resolution (480x360 for Y1)

# 3. Build
make -j$(nproc)
make fullinstall

# 4. Run simulator
./rockboxui
```

---

## Section 8: Adding a New Plugin

### 8.1 Minimal New Plugin Steps

Claim: Adding a new plugin requires: (1) create .c file, (2) add to SOURCES, (3) add to CATEGORIES, (4) rebuild. No core code changes needed.
Source: Rockbox wiki - ContributingToRockbox, HowtoWritePlugins
URL: https://www.rockbox.org/wiki/ContributingToRockbox
Date: 2025-04-05
Excerpt: "If you want to write a new plugin, see HowtoWritePlugins."
Context: The minimal steps are:
1. Create `apps/plugins/myplugin.c`
2. Add `myplugin.c` to `apps/plugins/SOURCES` (in appropriate `#ifdef` section)
3. Add `myplugin,games` (or appropriate category) to `apps/plugins/CATEGORIES`
4. Run `make` and `make zip`

### 8.2 Plugin Template

```c
/* apps/plugins/myplugin.c */
#include "plugin.h"

enum plugin_status plugin_start(const void* parameter)
{
    (void)parameter;
    
    /* Your plugin code here */
    rb->splash(HZ*2, "My Plugin!");
    
    return PLUGIN_OK;
}
```

### 8.3 Multi-File Plugins

For multi-file plugins:
1. Create directory: `apps/plugins/myplugin/`
2. Add source files
3. Create `apps/plugins/myplugin.make` with build rules
4. Add directory to `apps/plugins/SUBDIRS`
5. Add entry to `apps/plugins/CATEGORIES`

---

## Section 9: Contributing Upstream

### 9.1 Patch Submission via Gerrit

Claim: Rockbox uses Gerrit for code review. Patches are submitted via `git push` to the Gerrit server.
Source: Rockbox wiki - ContributingToRockbox
URL: https://www.rockbox.org/wiki/ContributingToRockbox
Date: 2025-04-05
Excerpt: "People who contribute substantial and well implemented improvements to Rockbox often get Git access, allowing them to change Rockbox without having to submit patches."
Context: The Y1 fork has a `.gitreview` file for Gerrit integration. For plugin contributions, the process is:
1. Write plugin following coding style
2. Test on simulator and target device
3. Submit patch to Gerrit (http://gerrit.rockbox.org/)
4. Address review feedback
5. Get approval from core developers
Confidence: high

---

## Section 10: Critical Files Summary

| File | Purpose |
|------|---------|
| `apps/plugins/SOURCES` | Lists which single-file plugins to build |
| `apps/plugins/SUBDIRS` | Lists multi-file plugin directories |
| `apps/plugins/CATEGORIES` | Maps plugins to menu categories |
| `apps/plugins/plugin.h` | Plugin API header (struct plugin_api, PLUGIN_MAGIC) |
| `apps/plugins/helloworld.c` | Minimal plugin example |
| `apps/plugins/<plugin>/` | Multi-file plugin directories |
| `apps/plugins/<plugin>.make` | Makefile for multi-file plugins |
| `apps/plugins/lib/` | Plugin library functions |
| `android/android.make` | Android-specific build rules |
| `android/buildapk.sh` | APK packaging script |
| `android/building.md` | Build instructions |
| `tools/configure` | Build configuration script |
| `apps/plugin.h` | Core plugin API definition |

---

## Section 11: Action Plan to Enable Plugins on Y1

Based on this research, here are the concrete steps to get plugins working:

### Phase 1: Verify Plugin Compilation
1. Clone `rockbox-y1/rockbox` and configure for Android target
2. Build with `make -j$(nproc)` and verify `.rock` files are generated
3. Check build output for plugin compilation errors
4. Package with `make zip` and `make apk`

### Phase 2: Plugin Installation
1. Verify `.rockbox/rocks/` directory contains `.rock` files in the APK
2. Check that the plugin menu is configured to browse `/.rockbox/rocks/`
3. Install on Y1 and verify plugins appear in Browse Plugins menu

### Phase 3: Fix Runtime Issues
1. Test simple plugins first (helloworld, calculator)
2. Debug any plugin loader errors (API version mismatches, memory issues)
3. Fix keymaps for plugins that need input
4. Test progressively: simple games -> emulators -> SDL games

### Phase 4: Y1-Specific Optimizations
1. Add 480x360 bitmaps for plugins that need them
2. Customize keymaps for Y1's scroll wheel + buttons
3. Disable plugins that can't work with Y1's input method
4. Optimize memory usage for heavy plugins (Doom, Rockboy)

---

## Appendix A: Key Commits in rockbox-y1/rockbox

| Commit | Message | Date |
|--------|---------|------|
| `321b57a` | "Enables most plugins" - 94 files changed | 2026-02-27 |
| `5a86855` | "Fixes keylock" - Keymap fixes for plugins | 2026-02-28 |
| `9719249` | "Make doom playable" - Doom adaptations | 2026-02-08 |
| `7acbe42` | "Increase memory allocation from 8MB to 128MB" | 2025-10-02 |
| `e8c6a2e` | "Add MacClassic as default theme" | 2025-07-11 |
| `5261130` | "Update README and build process to accommodate different resolutions" | 2025-07-24 |

## Appendix B: References

1. Rockbox upstream: https://git.rockbox.org/cgit/rockbox.git/
2. Y1 fork: https://github.com/rockbox-y1/rockbox
3. Original Y1 fork (archived): https://github.com/multiwirth/rockbox-y1
4. Rockbox wiki - Contributing: https://www.rockbox.org/wiki/ContributingToRockbox
5. Rockbox wiki - HowToWritePlugins: https://www.rockbox.org/wiki/HowtoWritePlugins
6. Rockbox wiki - AndroidPort: https://www.rockbox.org/wiki/AndroidPort
7. Rockbox wiki - SDL Plugin Port: https://www.rockbox.org/wiki/SdlPluginPort
8. Reddit r/rockbox - Y1 plugins discussion: https://www.reddit.com/r/rockbox/comments/1p47108/
9. Reddit r/innioasis - Y1 emulators: https://www.reddit.com/r/innioasis/comments/1mubcy4/
10. Y1 Helper tool: https://github.com/team-slide/Y1-helper
11. Project Gallagher (firmware): https://github.com/team-slide/project-gallagher

---

*Research compiled from 24+ web searches, direct GitHub source code analysis, mailing list archives, Reddit discussions, and official Rockbox documentation.*
