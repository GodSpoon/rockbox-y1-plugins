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
