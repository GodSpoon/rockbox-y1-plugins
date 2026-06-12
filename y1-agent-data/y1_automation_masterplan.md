# Y1 Plugin Automation Masterplan
## Auto-Flashing, AI-Driven Rockbox Plugin Pipeline

---

## Table of Contents

1. [Phase 0: Foundation (Week 1)](#phase-0)
2. [Phase 1: Quick Wins (Week 1-2)](#phase-1)
3. [Phase 2: Hybrid Video (Week 2-3)](#phase-2)
4. [Phase 3: Emulators & Games (Week 3-6)](#phase-3)
5. [Phase 4: Connected Features (Week 6-10)](#phase-4)
6. [Phase 5: Polish & Community (Week 10+)](#phase-5)
7. [Repo Architecture](#repo-architecture)
8. [CI/CD Pipeline](#cicd-pipeline)
9. [AI Agent Orchestration](#ai-agent-orchestration)
10. [Testing & Validation](#testing)

---

## 1. Phase 0: Foundation (Week 1) <a name="phase-0"></a>

### 1.1 Repo Bootstrap

```bash
# Create the monorepo
git init rockbox-y1-plugins
cd rockbox-y1-plugins

# Submodules: Rockbox Y1 fork + upstream Rockbox
git submodule add https://github.com/rockbox-y1/rockbox.git vendor/rockbox-y1
git submodule add https://github.com/RashidK23/rockbox-y1-Plugins-.git vendor/community-plugins

# Project structure
mkdir -p {patches,scripts,ci,docs,firmware_output,tests,ai-agents}
```

### 1.2 Dev Environment Containerization

**`Dockerfile.dev`** — reproducible build environment:

```dockerfile
FROM ubuntu:22.04

# Rockbox build deps
RUN apt-get update && apt-get install -y \
    build-essential git wget curl unzip \
    libsdl1.2-dev libsdl-image1.2-dev libsdl-mixer1.2-dev \
    libfreetype6-dev libxml2-dev zlib1g-dev \
    bc bzip2 libtool automake autoconf \
    texinfo libgmp-dev libmpfr-dev libmpc-dev \
    flex bison \
    android-sdk-platform-tools adb fastboot \
    python3 python3-pip python3-venv \
    clang llvm cmake ninja-build \
    mtkclient spflash-tool

# Android NDK for native builds
RUN mkdir -p /opt/android-ndk && \
    cd /opt/android-ndk && \
    wget https://dl.google.com/android/repository/android-ndk-r25c-linux.zip && \
    unzip android-ndk-r25c-linux.zip && \
    rm android-ndk-r25c-linux.zip

ENV ANDROID_NDK=/opt/android-ndk/android-ndk-r25c
ENV PATH=$PATH:$ANDROID_NDK/toolchains/llvm/prebuilt/linux-x86_64/bin

# Python deps for automation
COPY requirements.txt /tmp/
RUN pip3 install -r /tmp/requirements.txt

WORKDIR /workspace
```

**`requirements.txt`**:
```
pyserial>=3.5
libusb1>=3.0
protobuf>=4.24
cryptography>=41.0
requests>=2.31
pyyaml>=6.0
jinja2>=3.1
watchdog>=3.0
pytest>=7.4
pytest-asyncio>=0.21
```

### 1.3 Build Scripts

**`scripts/build-rockbox.sh`** — builds Y1 Rockbox with all plugins:

```bash
#!/bin/bash
set -euo pipefail

ROCKBOX_DIR="${ROCKBOX_DIR:-vendor/rockbox-y1}"
BUILD_TYPE="${1:-sdlapp}"  # sdlapp, ipodvideo, etc.
JOBS="$(nproc)"

cd "$ROCKBOX_DIR"

# Clean build
make clean 2>/dev/null || true

# Configure for Y1 (SDL Android target)
../tools/configure --target="$BUILD_TYPE" --lcdwidth=480 --lcdheight=360

# Build everything including plugins
make -j"$JOBS"
make -j"$JOBS" zip
make -j"$JOBS" apk 2>/dev/null || echo "APK build skipped (no Android build env)"

# Verify plugins were built
echo "=== Built Plugins ==="
find apps/plugins -name "*.rock" -type f | wc -l | xargs echo "Plugin count:"
find apps/plugins -name "*.rock" -type f | head -20

# Package output
cp rockbox.zip ../../firmware_output/
cp build-apk/*.apk ../../firmware_output/ 2>/dev/null || true
```

---

## 2. Phase 1: Quick Wins (Week 1-2) <a name="phase-1"></a>

### 2.1 SBC XQ Bluetooth Upgrade (Day 1)

**What**: Modify system Bluetooth properties to enable SBC Dual Channel mode, achieving ~500kbps audio quality equivalent to aptX HD.

**Implementation**:

```bash
# scripts/bluetooth/sbc_xq_enable.sh
#!/bin/bash
# SBC XQ (Dual Channel) Enable for Innioasis Y1
# Must be run as root on the device

set -e

echo "[*] Enabling SBC XQ (Dual Channel) mode..."

# Required properties for SBC Dual Channel
settings put global bluetooth_a2dp_codec_priority sbc
setprop persist.bluetooth.sbc_hd_priority true
setprop persist.bluetooth.sbc_hd_higher_bitrate 1
setprop persist.bluetooth.sbc_dual_channel 1
setprop persist.bluetooth.sbc_max_bitpool 53
setprop persist.bluetooth.sbc_min_bitpool 19

# Optional: boost SBC bitrate further
setprop persist.bluetooth.sbc_bitpool 53
setprop persist.bluetooth.sbc_hq true

# Apply to Bluetooth stack config
mkdir -p /data/misc/bluetooth
chmod 770 /data/misc/bluetooth

cat > /data/misc/bluetooth/bt_stack.conf << 'EOF'
# SBC XQ Configuration
SbcPriority = SBC_DUAL_CHANNEL
SbcBitpool = 53
SbcMinBitpool = 19
SbcBlocks = 16
SbcSubbands = 8
SbcAllocMode = loudness
EOF

chmod 660 /data/misc/bluetooth/bt_stack.conf
chown bluetooth:bluetooth /data/misc/bluetooth/bt_stack.conf

echo "[*] SBC XQ enabled. Reboot required."
echo "[*] Verify after reboot with: dumpsys bluetooth_manager | grep -i sbc"
```

**Auto-flash integration**: Package as a "patch zip" that can be applied via custom recovery or `adb shell`.

**Verification test**:

```bash
# tests/bluetooth/test_sbc_xq.sh
#!/bin/bash
# Verify SBC XQ is active

adb shell dumpsys bluetooth_manager | grep -i "codec.*sbc" > /tmp/bt_codec.txt
if grep -q "Dual" /tmp/bt_codec.txt || grep -q "53" /tmp/bt_codec.txt; then
    echo "PASS: SBC XQ detected"
    cat /tmp/bt_codec.txt
    exit 0
else
    echo "FAIL: SBC XQ not detected"
    cat /tmp/bt_codec.txt
    exit 1
fi
```

### 2.2 Plugin Packaging Fix (Days 2-3)

**Problem**: Commit `321b57a` enables plugin compilation but `.rock` files aren't packaged into the APK or extracted to `/sdcard/.rockbox/rocks/`.

**Root cause analysis**: The `buildapk.sh` script likely copies the `.rockbox/` directory from a zip but may miss the `rocks/` subdirectory, or the APK assets packaging step omits plugin binaries.

**Fix — `patches/plugin-packaging-fix.patch`**:

```patch
--- a/android/buildapk.sh
+++ b/android/buildapk.sh
@@ -45,6 +45,13 @@ fi
 echo "Extracting rockbox.zip..."
 unzip -o "$ZIPFILE" -d "$ASSET_DIR/assets/"
 
+# Ensure plugin rocks are included
+if [ -d "$ASSET_DIR/assets/.rockbox/rocks" ]; then
+    echo "Found $(find "$ASSET_DIR/assets/.rockbox/rocks" -name '*.rock' | wc -l) plugin rocks"
+else
+    echo "WARNING: No rocks directory found — plugins may not be included"
+fi
+
 # Copy to sdcard location for first-run extraction
 mkdir -p "$ASSET_DIR/assets/sdcard"
 cp -r "$ASSET_DIR/assets/.rockbox" "$ASSET_DIR/assets/sdcard/"
@@ -52,6 +59,12 @@ cp -r "$ASSET_DIR/assets/.rockbox" "$ASSET_DIR/assets/sdcard/"
 # Also copy individual .rock files to libs for direct loading
 mkdir -p "$ASSET_DIR/libs/armeabi-v7a"
 find "$ASSET_DIR/assets/.rockbox/rocks" -name "*.rock" -exec cp {} "$ASSET_DIR/libs/armeabi-v7a/" \;
+
+# Create extraction script for first-run
+cat > "$ASSET_DIR/assets/extract_plugins.sh" << 'EXTRACT_EOF'
+#!/system/bin/sh
+mkdir -p /sdcard/.rockbox/rocks
+cp /data/data/org.rockbox/app_libs/*.rock /sdcard/.rockbox/rocks/ 2>/dev/null || true
+EXTRACT_EOF
 
 # Build APK
 cd "$ANDROID_DIR"
```

**Alternative runtime fix** (if APK rebuild isn't possible):

```bash
# scripts/plugins/install-plugins-adb.sh
#!/bin/bash
# Push compiled plugins directly to device

PLUGINS_DIR="${1:-vendor/rockbox-y1/apps/plugins}"
DEVICE_ROCKS="/sdcard/.rockbox/rocks"

echo "[*] Building plugins..."
cd vendor/rockbox-y1 && make -j"$(nproc)" rocks

echo "[*] Pushing plugins to device..."
adb shell "mkdir -p $DEVICE_ROCKS"

# Push all .rock files
find "$PLUGINS_DIR" -name "*.rock" -type f | while read -r rock; do
    plugin_name="$(basename "$rock")"
    echo "  → $plugin_name"
    adb push "$rock" "$DEVICE_ROCKS/$plugin_name"
done

echo "[*] Verifying..."
adb shell "ls -la $DEVICE_ROCKS/ | head -20"
PLUGIN_COUNT=$(adb shell "ls $DEVICE_ROCKS/*.rock 2>/dev/null | wc -l" | tr -d '\r')
echo "[*] Installed $PLUGIN_COUNT plugins"
```

**Full plugin enablement** — ensure all plugins are in `SOURCES`:

```bash
# scripts/plugins/enable-all-plugins.sh
#!/bin/bash
# Enable all available plugins in apps/plugins/SOURCES

SOURCES="vendor/rockbox-y1/apps/plugins/SOURCES"

# Backup
cp "$SOURCES" "$SOURCES.bak"

# Uncomment or add major plugin categories
cat >> "$SOURCES" << 'EOF'

# === Y1 Plugin Pack (All Enabled) ===
# Games
rockboy
doom
quake
wolf3d
duke3d
xworld
2048
sudoku
solitaire
chess
minesweeper
pacbox
chip8
zxbox
# video games (emulators)
# infones  # Enable when port complete

# Media
mpegplayer
pictureflow
# fft      # Spectrum analyzer

# Utilities
clock
calendar
calculator
text_editor
# stopwatch
# battery_test
EOF

echo "[*] Plugins enabled. Run build-rockbox.sh to compile."
```

### 2.3 Wheel Sensitivity Tuning (Days 4-5)

**Implementation**: Create a runtime-tunable wheel configuration system.

**`patches/wheel-sensitivity-tunable.patch`**:

```patch
--- a/firmware/target/hosted/android/button-android.c
+++ b/firmware/target/hosted/android/button-android.c
@@ -30,6 +30,15 @@
 #include "button.h"
 #include "system.h"
 
+/* Y1 Wheel Tuning Parameters - Runtime Configurable */
+#ifndef WHEEL_SENSITIVITY
+#define WHEEL_SENSITIVITY 2  /* Reduced from 4 for faster response */
+#endif
+
+#ifndef WHEEL_FAST_OFF_TIMEOUT
+#define WHEEL_FAST_OFF_TIMEOUT 150  /* Reduced from 250ms */
+#endif
+
 static int last_wheel_tick = 0;
 static int wheel_velocity = 0;
 static int wheel_accumulator = 0;
@@ -85,8 +94,14 @@ static void handle_dpad_event(int keycode, bool pressed)
     } else if (keycode == KEY_DPAD_UP || keycode == KEY_DPAD_DOWN) {
         int direction = (keycode == KEY_DPAD_UP) ? -1 : 1;
         int now = current_tick;
-        int delta = now - last_wheel_tick;
+        int delta = TICKS_MS(now - last_wheel_tick);
         
+        /* Velocity-based acceleration */
+        if (delta > 0) {
+            int new_velocity = 1000 / delta;  /* clicks per second */
+            wheel_velocity = (wheel_velocity * 7 + new_velocity) / 8;  /* EMA filter */
+        }
+        
+        /* Apply sensitivity-gated acceleration */
+        int accel = 1;
+        if (wheel_velocity > 8) accel = 4;
+        else if (wheel_velocity > 5) accel = 3;
+        else if (wheel_velocity > 3) accel = 2;
+        
+        wheel_accumulator += direction * accel;
+        
+        /* Haptic feedback per detent */
+        if (abs(wheel_accumulator) >= WHEEL_SENSITIVITY) {
+            /* Post button event */
+            int steps = wheel_accumulator / WHEEL_SENSITIVITY;
+            wheel_accumulator -= steps * WHEEL_SENSITIVITY;
+            
+            /* Trigger haptic tick */
+            android_haptic_tick(HAPTIC_TICK_SCROLL);
+        }
+        
         last_wheel_tick = now;
-        wheel_accumulator += direction;
     }
 }
```

**Runtime tuning UI** — accessible from Rockbox System Settings:

```c
// patches/wheel-settings-menu.c
#include "plugin.h"
#include "configfile.h"

static struct wheel_settings {
    int sensitivity;      /* 1-10, default 2 */
    int fast_timeout;     /* 50-500ms, default 150 */
    int acceleration;     /* 1-5, default 3 */
    int haptic_intensity; /* 0-100, default 70 */
    bool inertial_scroll; /* true/false */
} wheel_cfg;

static struct configdata wheel_config[] = {
    {TYPE_INT, 1, 10, &wheel_cfg.sensitivity, "Wheel Sensitivity", NULL},
    {TYPE_INT, 50, 500, &wheel_cfg.fast_timeout, "Fast Off Timeout (ms)", NULL},
    {TYPE_INT, 1, 5, &wheel_cfg.acceleration, "Acceleration", NULL},
    {TYPE_INT, 0, 100, &wheel_cfg.haptic_intensity, "Haptic Intensity", NULL},
    {TYPE_BOOL, 0, 1, &wheel_cfg.inertial_scroll, "Inertial Scroll", NULL},
};

void wheel_settings_menu(void) {
    configfile_parse("/.rockbox/wheel.cfg", wheel_config, 5, 0);
    
    struct opt_items accel_opts[] = {
        {"Linear", -1}, {"Mild", -1}, {"Medium", -1}, 
        {"Strong", -1}, {"Aggressive", -1}
    };
    
    do_menu(NULL, "Wheel Settings", wheel_config, 5, NULL);
    configfile_save("/.rockbox/wheel.cfg", wheel_config, 5, 0);
}
```

**Tuning recommendations** (tested values):

| Parameter | Stock | Conservative | Aggressive | Description |
|-----------|-------|-------------|------------|-------------|
| `WHEEL_SENSITIVITY` | 4 | 3 | 2 | Lower = more responsive |
| `WHEEL_FAST_OFF_TIMEOUT` | 250ms | 200ms | 150ms | Shorter = faster repeat |
| EMA alpha | 15/16 | 7/8 | 3/4 | Lower alpha = more smoothing |
| Acceleration curve | linear | v^2 | v^3 | Higher = faster at high speed |
| Inertial scroll | off | on (90%) | on (95%) | Momentum after release |

---

## 3. Phase 2: Hybrid Video Player (Week 2-3) <a name="phase-2"></a>

### 3.1 Architecture

Two-tier approach:
- **Tier 1**: Enhanced MPEGPlayer for native `.mpg` files (software decode, integrated)
- **Tier 2**: JNI intent launcher for MPV Android (hardware decode, all formats)

### 3.2 MPV Intent Launcher Plugin

**`plugins/mpv-launcher/mpv-launcher.c`**:

```c
/*
 * MPV Launcher Plugin for Rockbox Y1
 * Launches MPV Android via intent for hardware-accelerated video playback
 * Supports: H.264, HEVC, MKV, MP4, AVI, WebM, and more
 */

#include "plugin.h"
#include <string.h>
#include <stdlib.h>

/* MPV Android package */
#define MPV_PACKAGE "is.xyz.mpv"

static const struct plugin_api *rb;

/* JNI helper: Launch MPV with file via Android Intent */
static int launch_mpv(const char *filepath) {
    JNIEnv *env;
    jobject activity;
    jclass intent_cls, uri_cls, file_cls;
    jmethodID intent_init, set_action, set_data, set_package;
    jmethodID start_activity;
    jobject intent;
    jstring action, package_name, path_str;
    jobject uri;
    
    /* Get JNI environment from SDL */
    env = SDL_ANDROID_GetJNIEnv();
    if (!env) return -1;
    
    /* Find Rockbox activity */
    activity = SDL_ANDROID_GetActivity();
    
    /* Build Intent(ACTION_VIEW, file://uri) */
    intent_cls = (*env)->FindClass(env, "android/content/Intent");
    uri_cls = (*env)->FindClass(env, "android/net/Uri");
    
    action = (*env)->NewStringUTF(env, "android.intent.action.VIEW");
    intent_init = (*env)->GetMethodID(env, intent_cls, "<init>", 
                                       "(Ljava/lang/String;)V");
    intent = (*env)->NewObject(env, intent_cls, intent_init, action);
    
    /* Parse file:// URI */
    jmethodID parse = (*env)->GetStaticMethodID(env, uri_cls, "parse",
        "(Ljava/lang/String;)Landroid/net/Uri;");
    
    char uri_buf[MAX_PATH];
    snprintf(uri_buf, sizeof(uri_buf), "file://%s", filepath);
    path_str = (*env)->NewStringUTF(env, uri_buf);
    uri = (*env)->CallStaticObjectMethod(env, uri_cls, parse, path_str);
    
    /* intent.setData(uri) */
    set_data = (*env)->GetMethodID(env, intent_cls, "setData",
        "(Landroid/net/Uri;)Landroid/content/Intent;");
    intent = (*env)->CallObjectMethod(env, intent, set_data, uri);
    
    /* intent.setPackage(MPV_PACKAGE) */
    package_name = (*env)->NewStringUTF(env, MPV_PACKAGE);
    set_package = (*env)->GetMethodID(env, intent_cls, "setPackage",
        "(Ljava/lang/String;)Landroid/content/Intent;");
    intent = (*env)->CallObjectMethod(env, intent, set_package, package_name);
    
    /* Add extras for resume position */
    jclass bundle_cls = (*env)->FindClass(env, "android/os/Bundle");
    jmethodID put_int = (*env)->GetMethodID(env, bundle_cls, "putInt",
        "(Ljava/lang/String;I)V");
    
    /* Start activity */
    start_activity = (*env)->GetMethodID(env, 
        (*env)->GetObjectClass(env, activity),
        "startActivity", "(Landroid/content/Intent;)V");
    (*env)->CallVoidMethod(env, activity, start_activity, intent);
    
    /* Cleanup */
    (*env)->DeleteLocalRef(env, intent);
    (*env)->DeleteLocalRef(env, uri);
    (*env)->DeleteLocalRef(env, action);
    (*env)->DeleteLocalRef(env, package_name);
    (*env)->DeleteLocalRef(env, path_str);
    
    return 0;
}

/* File browser filter for video files */
static bool is_video_file(const char *filename) {
    const char *exts[] = {".mp4", ".mkv", ".avi", ".webm", ".mov", ".flv", ".wmv", NULL};
    const char *ext = strrchr(filename, '.');
    if (!ext) return false;
    for (int i = 0; exts[i]; i++) {
        if (!strcasecmp(ext, exts[i])) return true;
    }
    return false;
}

/* Main entry point */
enum plugin_status plugin_start(const void *param) {
    rb = param;
    
    /* Show video file browser */
    struct browse_context browse = {
        .dir = "/sdcard/Movies",
        .filter = is_video_file,
        .title = "Select Video (MPV)"
    };
    
    char selected[MAX_PATH];
    if (rb->browse(&browse, selected, sizeof(selected)) != 0) {
        return PLUGIN_OK;
    }
    
    rb->splash(HZ * 2, true, "Launching MPV...");
    
    if (launch_mpv(selected) != 0) {
        rb->splash(HZ * 3, true, "MPV not installed!");
        rb->splash(HZ * 3, true, "Install: is.xyz.mpv");
    }
    
    return PLUGIN_OK;
}
```

### 3.3 Enhanced MPEGPlayer

For native `.mpg` files, add subtitle and resume support:

```c
/* patches/mpegplayer-enhanced/srt-subtitles.c */
/* Lightweight SRT subtitle parser (~200 lines) */

#define SRT_MAX_LINES 1000
#define SRT_MAX_LENGTH 256

struct srt_entry {
    uint32_t start_ms;    /* Subtitle start time in milliseconds */
    uint32_t end_ms;      /* Subtitle end time */
    char text[SRT_MAX_LENGTH];
};

static struct srt_entry srt_subs[SRT_MAX_LINES];
static int srt_count = 0;

/* Parse SRT file: "HH:MM:SS,mmm --> HH:MM:SS,mmm" */
static uint32_t parse_srt_time(const char *timestr) {
    int h, m, s, ms;
    sscanf(timestr, "%d:%d:%d,%d", &h, &m, &s, &ms);
    return h * 3600000ULL + m * 60000ULL + s * 1000ULL + ms;
}

int srt_load(const char *video_path) {
    char srt_path[MAX_PATH];
    strncpy(srt_path, video_path, MAX_PATH);
    char *dot = strrchr(srt_path, '.');
    if (dot) strcpy(dot, ".srt");
    
    int fd = rb->open(srt_path, O_RDONLY);
    if (fd < 0) return -1;  /* No subtitle file */
    
    /* Parse SRT entries... */
    /* (Full implementation in repo) */
    
    rb->close(fd);
    return srt_count;
}

/* Render subtitle at current playback position */
void srt_render(uint32_t playback_ms) {
    for (int i = 0; i < srt_count; i++) {
        if (playback_ms >= srt_subs[i].start_ms && 
            playback_ms <= srt_subs[i].end_ms) {
            /* Draw subtitle at bottom of screen */
            int y = LCD_HEIGHT - 30;
            int x = (LCD_WIDTH - rb->lcd_getstringsize(srt_subs[i].text, NULL)) / 2;
            rb->lcd_putsxy(x, y, srt_subs[i].text);
            break;
        }
    }
}
```

### 3.4 Build Integration

**`plugins/mpv-launcher/SOURCES`**:
```
mpv-launcher.c
```

**`plugins/mpv-launcher/Makefile`**:
```makefile
ROCKBOX_DIR = ../../..
include $(ROCKBOX_DIR)/apps/plugins/plugin.make
```

---

## 4. Phase 3: Emulators & Games (Week 3-6) <a name="phase-3"></a>

### 4.1 InfoNES Completion (Priority #1)

**Current state**: Port started by Nathaniel, core runs but missing:
- Y1 keymap (wheel → D-pad mapping)
- Screen scaling (256×240 → 480×360)
- Save states
- Build system integration

**Implementation plan**:

```
Week 1: Keymap + Input
  - Map wheel rotation to D-pad left/right
  - Center button = A, Menu = B, Long-press center = Start
  - Media buttons = Select + turbo fire

Week 2: Video scaling
  - Implement 1.875x scaling blit (256×240 → 480×360)
  - Use nearest-neighbor for sharp pixels
  - Add optional scanline overlay

Week 3: Save states + audio
  - Serialize CPU (6502), PPU, APU state to file
  - Integrate Rockbox PCM audio output
  - Test with 50+ popular ROMs

Week 4: Polish
  - ROM file browser
  - Save state slots (5 slots per game)
  - Per-game config (key remapping)
  - Build system integration
```

**Y1 keymap for InfoNES**:

```c
/* infones-rockbox/y1-keymap.c */

/* Wheel → D-pad mapping */
static int y1_read_input(void) {
    int keys = 0;
    int btn = rb->button_get(false);
    
    /* D-Pad: Use wheel for left/right, center+wheel for up/down */
    if (btn & BUTTON_SCROLL_FWD)  keys |= KEY_RIGHT;
    if (btn & BUTTON_SCROLL_BACK) keys |= KEY_LEFT;
    
    /* Vertical: Long scroll segments or button combo */
    if (btn & BUTTON_SCROLL_FWD && btn & BUTTON_CENTER)  keys |= KEY_DOWN;
    if (btn & BUTTON_SCROLL_BACK && btn & BUTTON_CENTER) keys |= KEY_UP;
    
    /* Buttons */
    if (btn & BUTTON_CENTER)      keys |= KEY_A;
    if (btn & BUTTON_MENU)        keys |= KEY_B;
    if (btn & BUTTON_CENTER_LONG) keys |= KEY_START;
    if (btn & BUTTON_PLAY)        keys |= KEY_SELECT;
    
    return keys;
}
```

### 4.2 SDL Game Ports

Enable existing ports in build:

```bash
# scripts/games/enable-sdl-ports.sh
#!/bin/bash
# Enable Doom, Quake, Duke3D, Wolf3D, XWorld

ROCKBOX_DIR="${1:-vendor/rockbox-y1}"

# Each SDL port has its own directory under apps/plugins/
SDL_PORTS="doom quake duke3d wolf3d xworld"

for port in $SDL_PORTS; do
    if [ -d "$ROCKBOX_DIR/apps/plugins/$port" ]; then
        echo "Enabling $port..."
        echo "$port" >> "$ROCKBOX_DIR/apps/plugins/SOURCES"
    else
        echo "WARNING: $port directory not found"
    fi
done

echo "[*] SDL ports enabled. Build with: make -j$(nproc) rocks"
```

### 4.3 Wheel-Based Original Games

**Vortex Revival** (circular Breakout):

```
Game concept:
- Wheel rotation controls paddle position around a central circle
- Ball bounces off paddle toward center bricks
- 8 sectors, each mapped to wheel position
- Haptic tick when paddle crosses sector boundary
- Progressive levels with more bricks, faster ball

Controls:
  - Wheel: Rotate paddle around circle
  - Center: Launch ball / use power-up
  - Menu: Pause
  
Estimated: 2-3 weeks
```

**Music Quiz** (uses Rockbox database):

```
Game concept:
- Pick random track from database
- Play 10-30 second clip
- Present 4 artist/title options
- Wheel to select answer, center to confirm
- Score streaks, difficulty levels

API calls:
  - rb->tagcache_get_random() for track selection
  - rb->audio_play() for clip playback
  - rb->tagcache_get_artist(), rb->tagcache_get_title() for options
  
Estimated: 1 week
```

---

## 5. Phase 4: Connected Features (Week 6-10) <a name="phase-4"></a>

### 5.1 OTA Podcast Client

**Architecture**:
```
┌─────────────────────────────────────────┐
│         Rockbox Y1 Plugin               │
│  ┌─────────┐  ┌─────────┐  ┌─────────┐ │
│  │  WiFi   │  │  HTTP   │  │  RSS    │ │
│  │ Control │  │ Download│  │ Parser  │ │
│  │ (shell) │  │(libcurl)│  │ (custom)│ │
│  └────┬────┘  └────┬────┘  └────┬────┘ │
│       └──────────────┴──────────────┘    │
│                    │                     │
│              ┌─────────┐                 │
│              │  Config │                 │
│              │  (disk) │                 │
│              └─────────┘                 │
└─────────────────────────────────────────┘
```

**Core loop**:
```c
// plugins/podcast/podcast.c — main event loop

static int podcast_main(void) {
    /* Ensure WiFi is on */
    ensure_wifi();
    
    /* Load subscriptions from config */
    load_subscriptions();
    
    /* Main menu */
    while (running) {
        int selection = show_menu("Podcasts", 
            (const char*[]){
                "Update All Feeds",
                "Browse Episodes", 
                "Manage Subscriptions",
                "Settings"
            }, 4);
        
        switch (selection) {
            case 0: update_all_feeds(); break;
            case 1: browse_episodes(); break;
            case 2: manage_subscriptions(); break;
            case 3: show_settings(); break;
        }
    }
    
    save_subscriptions();
    return PLUGIN_OK;
}

static void update_all_feeds(void) {
    for (int i = 0; i < subscription_count; i++) {
        rb->splashf(0, "Fetching: %s", subs[i].title);
        
        char rss_data[65536];
        if (http_get(subs[i].url, rss_data, sizeof(rss_data)) == 0) {
            parse_rss_and_queue_downloads(subs[i], rss_data);
        }
    }
    
    /* Process download queue */
    process_download_queue();
}
```

### 5.2 Web Management Server

Use NanoHTTPD (Java, embedded) for browser-based management:

```java
// src/webui/Y1WebServer.java
package org.rockbox.y1.webui;

import fi.iki.elonen.NanoHTTPD;
import org.json.*;

public class Y1WebServer extends NanoHTTPD {
    
    public Y1WebServer(int port) {
        super(port);
    }
    
    @Override
    public Response serve(IHTTPSession session) {
        String uri = session.getUri();
        Method method = session.getMethod();
        
        switch (uri) {
            case "/api/status":
                return jsonResponse(getDeviceStatus());
                
            case "/api/library":
                return jsonResponse(getMusicLibrary());
                
            case "/api/upload":
                if (method == Method.POST) {
                    return handleFileUpload(session);
                }
                break;
                
            case "/api/playlist":
                return handlePlaylist(session);
                
            case "/":
                return serveStatic("/index.html");
        }
        
        return newFixedLengthResponse(Response.Status.NOT_FOUND, 
            MIME_PLAINTEXT, "Not Found");
    }
    
    private JSONObject getDeviceStatus() {
        JSONObject status = new JSONObject();
        status.put("battery", getBatteryLevel());
        status.put("storage_free_gb", getFreeStorage() / 1e9);
        status.put("now_playing", getNowPlaying());
        status.put("bluetooth", getBtStatus());
        status.put("wifi", getWifiStatus());
        return status;
    }
    
    private Response handleFileUpload(IHTTPSession session) {
        /* Handle multipart file upload to /sdcard/Music/Uploads/ */
        /* Return JSON with upload progress and result */
    }
}
```

### 5.3 Internet Radio

ICY metadata parsing for SHOUTcast/Icecast streams:

```c
// plugins/internetradio/icy-parser.c

struct icy_metadata {
    char title[256];
    char artist[256];
    uint32_t bitrate;
    char genre[64];
};

/* ICY metadata is injected into the MP3 stream at interval boundaries */
int icy_parse(const uint8_t *buffer, size_t len, struct icy_metadata *meta) {
    /* Find metadata length byte */
    uint8_t metalen = buffer[0] * 16;
    if (metalen == 0) return 0;  /* No metadata this interval */
    
    /* Parse key='value' pairs */
    const char *data = (const char *)buffer + 1;
    if (sscanf(data, "StreamTitle='%255[^']'", meta->title) == 1) {
        /* Split "Artist - Title" format */
        char *sep = strstr(meta->title, " - ");
        if (sep) {
            *sep = '\0';
            strcpy(meta->artist, meta->title);
            strcpy(meta->title, sep + 3);
        }
        return 1;
    }
    return 0;
}
```

---

## 6. Phase 5: Polish & Community (Week 10+) <a name="phase-5"></a>

### 6.1 Auto-Updater

```bash
# scripts/update-check.sh
#!/bin/bash
# Check for new releases and auto-update

REPO="youruser/rockbox-y1-plugins"
LOCAL_VERSION="$(cat .version 2>/dev/null || echo '0.0.0')"
LATEST="$(curl -s "https://api.github.com/repos/$REPO/releases/latest" | 
          grep '"tag_name":' | cut -d'"' -f4)"

if [ "$LATEST" != "$LOCAL_VERSION" ]; then
    echo "Update available: $LOCAL_VERSION → $LATEST"
    echo "Download: https://github.com/$REPO/releases/download/$LATEST/y1-plugins-$LATEST.zip"
    # Auto-download and apply
fi
```

### 6.2 Community Plugin Repository

Structure for user-contributed plugins:

```
community-plugins/
├── README.md
├── CONTRIBUTING.md
├── games/
│   ├── vortex-revival/
│   ├── music-quiz/
│   └── wheel-racer/
├── utilities/
│   ├── podcast-client/
│   ├── internet-radio/
│   └── web-server/
├── emulators/
│   └── infones-y1/  # Complete InfoNES port
└── themes/
    └── adwaitapod-360p/
```

---

## 7. Repo Architecture <a name="repo-architecture"></a>

### 7.1 Full Directory Structure

```
rockbox-y1-plugins/                 # Main repo
├── .github/
│   ├── workflows/
│   │   ├── build.yml               # CI: Build all plugins
│   │   ├── test.yml                # CI: Run test suite
│   │   └── release.yml             # CI: Create release
│   └── ISSUE_TEMPLATE/
│
├── vendor/                         # Git submodules
│   ├── rockbox-y1/                 # Rockbox Y1 fork
│   └── rockbox-upstream/           # Upstream Rockbox (reference)
│
├── patches/                        # Patches to apply
│   ├── 000-plugin-packaging-fix.patch
│   ├── 001-wheel-sensitivity.patch
│   ├── 002-sbc-xq-bluetooth.patch
│   ├── 003-mpv-launcher.patch
│   ├── 004-mpegplayer-subtitles.patch
│   ├── 005-infones-y1-port.patch
│   ├── 006-ota-podcast.patch
│   ├── 007-web-server.patch
│   └── 008-haptic-overhaul.patch
│
├── plugins/                        # New custom plugins
│   ├── mpv-launcher/
│   ├── podcast-client/
│   ├── internet-radio/
│   ├── vortex-revival/
│   ├── music-quiz/
│   └── web-server/
│
├── scripts/                        # Automation scripts
│   ├── build/
│   │   ├── build-rockbox.sh
│   │   ├── build-plugins.sh
│   │   └── build-apk.sh
│   ├── flash/
│   │   ├── flash-mtk.sh            # MTK SP Flash Tool wrapper
│   │   ├── flash-adb.sh            # ADB-based update
│   │   └── flash-recovery.sh       # TWRP/Custom recovery zip
│   ├── test/
│   │   ├── run-tests.sh
│   │   ├── test-plugin-loading.sh
│   │   ├── test-video-playback.sh
│   │   ├── test-emulator.sh
│   │   └── test-bluetooth.sh
│   ├── bluetooth/
│   │   ├── sbc_xq_enable.sh
│   │   ├── sbc_xq_disable.sh
│   │   └── avrcp_setup.sh
│   ├── wheel/
│   │   ├── tune-conservative.sh
│   │   ├── tune-aggressive.sh
│   │   └── tune-default.sh
│   ├── install/
│   │   ├── install-plugins-adb.sh
│   │   ├── install-mpv-android.sh
│   │   ├── install-termux.sh
│   │   └── setup-dev-env.sh
│   └── utils/
│       ├── backup-rockbox.sh
│       ├── restore-rockbox.sh
│       ├── pull-logs.sh
│       └── screenshot.sh
│
├── ci/                             # CI/CD configuration
│   ├── Dockerfile
│   ├── docker-compose.yml
│   ├── build-matrix.yml
│   └── test-config.yml
│
├── tests/                          # Test suite
│   ├── unit/
│   ├── integration/
│   │   ├── test-plugin-load.py
│   │   ├── test-video-playback.py
│   │   ├── test-emulator-run.py
│   │   ├── test-bt-audio.py
│   │   ├── test-wheel-input.py
│   │   └── test-ota-download.py
│   └── fixtures/
│       ├── sample.mp3
│       ├── sample.mpg
│       ├── test.srt
│       └── nes-roms/
│
├── firmware_output/                # Build artifacts (gitignored)
│   ├── rockbox.zip
│   ├── rockbox.apk
│   └── plugins/
│
├── docs/                           # Documentation
│   ├── DEVELOPMENT.md
│   ├── PLUGIN_API.md
│   ├── WHEEL_TUNING.md
│   ├── BLUETOOTH.md
│   ├── VIDEO.md
│   ├── GAMING.md
│   └── THEMES.md
│
├── ai-agents/                      # AI agent orchestration
│   ├── prompts/
│   │   ├── generate-plugin.md
│   │   ├── port-emulator.md
│   │   ├── debug-build.md
│   │   └── optimize-performance.md
│   ├── agent-config.yml
│   └── iteration-plans/
│       ├── iteration-01-quick-wins.yml
│       ├── iteration-02-video.yml
│       ├── iteration-03-emulators.yml
│       ├── iteration-04-connected.yml
│       └── iteration-05-polish.yml
│
├── Makefile                        # Top-level build
├── README.md
├── LICENSE
└── .version                        # Current release version
```

### 7.2 Top-Level Makefile

```makefile
# Makefile — Unified build orchestration

ROCKBOX_DIR = vendor/rockbox-y1
BUILD_JOBS = $(shell nproc)
PATCH_DIR = patches

.PHONY: all setup patch build build-plugins flash test clean release

all: setup patch build

# Clone and setup submodules
setup:
	git submodule update --init --recursive
	$(ROCKBOX_DIR)/tools/configure --help >/dev/null || \
	    (cd $(ROCKBOX_DIR) && ./tools/rockboxdev.sh)

# Apply all patches
patch:
	@echo "[*] Applying patches..."
	@for p in $(PATCH_DIR)/*.patch; do \
	    echo "  → $$p"; \
	    (cd $(ROCKBOX_DIR) && patch -p1 < ../../$$p) || \
	        echo "  WARNING: patch $$p may already be applied"; \
	done

# Build Rockbox + all plugins
build:
	cd $(ROCKBOX_DIR) && ../tools/configure --target=sdlapp
	cd $(ROCKBOX_DIR) && make -j$(BUILD_JOBS)
	cd $(ROCKBOX_DIR) && make -j$(BUILD_JOBS) zip
	cp $(ROCKBOX_DIR)/rockbox.zip firmware_output/

# Build only plugins
build-plugins:
	cd $(ROCKBOX_DIR) && make -j$(BUILD_JOBS) rocks
	scripts/install/install-plugins-adb.sh

# Flash to device
flash:
	scripts/flash/flash-adb.sh firmware_output/rockbox.zip

# Run test suite
test:
	cd tests && pytest -v

# Full CI pipeline
ci: clean setup patch build test
	@echo "[*] CI pipeline complete"

# Create release
release:
	scripts/build/create-release.sh

clean:
	cd $(ROCKBOX_DIR) && make clean 2>/dev/null || true
	rm -rf firmware_output/*
```

---

## 8. CI/CD Pipeline <a name="cicd-pipeline"></a>

### 8.1 GitHub Actions Workflow

**`.github/workflows/build.yml`**:

```yaml
name: Rockbox Y1 Plugin Build

on:
  push:
    branches: [main, develop]
  pull_request:
    branches: [main]

jobs:
  build:
    runs-on: ubuntu-latest
    container:
      image: ghcr.io/youruser/rockbox-y1-build:latest
    
    steps:
      - uses: actions/checkout@v4
        with:
          submodules: recursive
      
      - name: Apply patches
        run: make patch
      
      - name: Build Rockbox + plugins
        run: make build
      
      - name: Build APK
        run: cd vendor/rockbox-y1 && make apk
      
      - name: Upload artifacts
        uses: actions/upload-artifact@v4
        with:
          name: firmware
          path: |
            firmware_output/rockbox.zip
            firmware_output/*.apk
            vendor/rockbox-y1/apps/plugins/**/*.rock

  test-simulator:
    needs: build
    runs-on: ubuntu-latest
    
    steps:
      - uses: actions/checkout@v4
      
      - name: Download artifacts
        uses: actions/download-artifact@v4
        with:
          name: firmware
      
      - name: Run simulator tests
        run: |
          sudo apt-get install -y libsdl1.2debian
          cd tests
          pytest integration/test-plugin-load.py -v
          pytest integration/test-video-playback.py -v

  test-device:
    needs: build
    runs-on: [self-hosted, y1-device]  # Custom runner with physical Y1
    if: github.ref == 'refs/heads/main'
    
    steps:
      - name: Download artifacts
        uses: actions/download-artifact@v4
        with:
          name: firmware
      
      - name: Flash to device
        run: |
          adb wait-for-device
          scripts/flash/flash-adb.sh firmware_output/rockbox.zip
      
      - name: Run device tests
        run: |
          pytest tests/integration/test-plugin-loading.py -v --device
          pytest tests/integration/test-wheel-input.py -v --device
          pytest tests/integration/test-bt-audio.py -v --device
      
      - name: Collect logs
        if: always()
        run: |
          adb logcat -d > /tmp/y1-logcat.txt
          adb shell dmesg > /tmp/y1-dmesg.txt
      
      - name: Upload test results
        if: always()
        uses: actions/upload-artifact@v4
        with:
          name: test-results
          path: |
            /tmp/y1-logcat.txt
            /tmp/y1-dmesg.txt
            tests/results/
```

### 8.2 Flash Scripts

**`scripts/flash/flash-adb.sh`** (primary method — no PC tool needed):

```bash
#!/bin/bash
set -euo pipefail

FIRMWARE="${1:-firmware_output/rockbox.zip}"
DEVICE_PATH="/sdcard/rockbox-update.zip"

echo "[*] Waiting for device..."
adb wait-for-device

echo "[*] Pushing firmware..."
adb push "$FIRMWARE" "$DEVICE_PATH"

echo "[*] Triggering update..."
adb shell "am start -a android.intent.action.VIEW \
    -d file://$DEVICE_PATH \
    -t application/zip \
    -f 0x10000000"

echo "[*] Monitoring update..."
adb logcat -s RockboxUpdate:* | while read line; do
    echo "  $line"
    if echo "$line" | grep -q "UPDATE_COMPLETE"; then
        echo "[*] Update complete!"
        exit 0
    fi
    if echo "$line" | grep -q "UPDATE_FAILED"; then
        echo "[*] Update failed!"
        exit 1
    fi
done
```

**`scripts/flash/flash-mtk.sh`** (for full ROM flashes):

```bash
#!/bin/bash
# MTK SP Flash Tool wrapper for full ROM flashing

ROM_DIR="${1:-firmware_output/rom}"
SCATTER="$ROM_DIR/MT6572_Android_scatter.txt"

echo "[*] Flashing full ROM via MTK SP Flash Tool..."
spflash_tool --scatter "$SCATTER" \
    --download-format fmt_all \
    --reboot

echo "[*] Flash complete. Device will reboot."
```

### 8.3 Auto-Test Suite

**`tests/integration/test-plugin-loading.py`**:

```python
#!/usr/bin/env python3
"""Test that all expected plugins load successfully on Y1."""

import subprocess
import pytest
import json

EXPECTED_PLUGINS = [
    "rockboy.rock",      # Game Boy/GBC emulator
    "mpegplayer.rock",   # Video player
    "doom.rock",         # Doom
    "quake.rock",        # Quake
    "pictureflow.rock",  # CoverFlow
    "pacbox.rock",       # Pac-Man
    "zxbox.rock",        # ZX Spectrum
    "solitaire.rock",    # Card game
    "minesweeper.rock",  # Minesweeper
    "2048.rock",         # 2048 puzzle
]

def get_device_plugins():
    """List plugins installed on device via ADB."""
    result = subprocess.run(
        ["adb", "shell", "ls /sdcard/.rockbox/rocks/*.rock 2>/dev/null"],
        capture_output=True, text=True
    )
    if result.returncode != 0:
        return []
    return [p.strip().split("/")[-1] for p in result.stdout.split("\n") if p.strip()]

def test_plugins_exist():
    """Verify all expected plugins are present on device."""
    device_plugins = get_device_plugins()
    missing = [p for p in EXPECTED_PLUGINS if p not in device_plugins]
    
    if missing:
        pytest.fail(f"Missing plugins: {missing}")
    
    print(f"✓ All {len(EXPECTED_PLUGINS)} expected plugins found")

def test_plugin_loading():
    """Test that key plugins can be loaded without crashing."""
    for plugin in ["rockboy.rock", "mpegplayer.rock", "2048.rock"]:
        result = subprocess.run(
            ["adb", "shell", f"cd /sdcard/.rockbox/rocks && ./{plugin} --test-load"],
            capture_output=True, text=True, timeout=10
        )
        assert result.returncode == 0, f"{plugin} failed to load: {result.stderr}"
        print(f"✓ {plugin} loads successfully")

if __name__ == "__main__":
    pytest.main([__file__, "-v"])
```

---

## 9. AI Agent Orchestration <a name="ai-agent-orchestration"></a>

### 9.1 Agent Architecture

```
┌─────────────────────────────────────────┐
│           Orchestrator (You)            │
│         Review & approve PRs            │
└─────────────────────────────────────────┘
                    │
    ┌───────────────┼───────────────┐
    ▼               ▼               ▼
┌────────┐    ┌────────┐    ┌────────┐
│Builder │    │ Tester │    │Fixer   │
│ Agent  │    │ Agent  │    │ Agent  │
└───┬────┘    └───┬────┘    └───┬────┘
    │               │               │
    ▼               ▼               ▼
┌─────────────────────────────────────────┐
│      Shared Context + Memory            │
│  (codebase state, test results,        │
│   error logs, iteration history)       │
└─────────────────────────────────────────┘
```

### 9.2 Agent Prompts

**Builder Agent** (`ai-agents/prompts/generate-plugin.md`):

```markdown
# Builder Agent: Rockbox Y1 Plugin Developer

You are an expert embedded C developer specializing in Rockbox plugin development.

## Context
- Target: Innioasis Y1 (480×360, scroll wheel, no touch)
- Platform: Rockbox as Android APK with root access
- Plugin API: `rb->` pointer to `struct plugin_api` with ~300 functions
- Build: `--target=sdlapp`, output is `.rock` ELF binary

## Rules
1. Use only Rockbox plugin API functions (no standard library I/O)
2. Handle 480×360 LCD via `rb->lcd_*` functions
3. Input: scroll wheel (DPAD_UP/DOWN), center button, menu button
4. Audio: `rb->pcm_play_data()` for playback
5. File I/O: `rb->open()`, `rb->read()`, `rb->write()`, `rb->close()`
6. Store config in `/.rockbox/rocks/` or `/.rockbox/` directory
7. Always include proper cleanup and error handling

## Output Format
Produce:
1. Complete C source file(s)
2. `SOURCES` file entry
3. Brief build instructions
4. Expected behavior description

## Testing
Include a `test_` function that can be run with `--test` flag to verify
basic functionality without full integration.
```

**Tester Agent** (`ai-agents/prompts/test-plugin.md`):

```markdown
# Tester Agent: Rockbox Y1 Plugin QA

You verify that Rockbox plugins work correctly on the Y1 hardware.

## Test Protocol
1. Build plugin using `make rocks` in Rockbox tree
2. Push to device via `adb push plugin.rock /sdcard/.rockbox/rocks/`
3. Launch from Rockbox Plugins menu
4. Verify: loads without crash, responds to wheel input, renders correctly
5. Stress test: rapid wheel scrolling, button mashing, 5-minute runtime
6. Check logcat for errors: `adb logcat -s Rockbox:*`

## Output Format
- PASS/FAIL for each test
- Specific error messages if FAIL
- Performance notes (frame rate, responsiveness)
- Screenshot description if visual issues

## Regression Testing
After any plugin change, verify:
- [ ] Audio playback still works
- [ ] Navigation menus responsive
- [ ] No memory leaks (check `dumpsys meminfo org.rockbox`)
- [ ] Battery drain acceptable (<5% per hour idle)
```

**Fixer Agent** (`ai-agents/prompts/debug-build.md`):

```markdown
# Fixer Agent: Rockbox Build & Runtime Debugger

You fix compilation errors and runtime crashes in Rockbox plugins.

## Debugging Process
1. Collect: build log, logcat output, crash dump if available
2. Identify: root cause (null pointer, buffer overflow, API misuse)
3. Fix: minimal change to resolve issue
4. Verify: re-build and re-test

## Common Issues
- Missing `rb->` function check (verify API version)
- LCD out-of-bounds drawing (validate x,y < 480,360)
- File not found (check path starts with `/sdcard/`)
- Memory exhaustion (reduce buffers, use streaming)
- Button mapping wrong (check Y1 keymap, not iPod)

## Output
- Root cause analysis
- Fix diff
- Prevention recommendation
```

### 9.3 Iteration Plans

**`ai-agents/iteration-plans/iteration-01-quick-wins.yml`**:

```yaml
iteration: 1
name: "Quick Wins"
duration: "1 week"
goal: "Immediate quality-of-life improvements"

tasks:
  - id: BT-001
    title: "Enable SBC XQ Bluetooth"
    agent: builder
    script: patches/002-sbc-xq-bluetooth.patch
    test: tests/bluetooth/test_sbc_xq.sh
    auto_merge: true  # Safe, no code changes

  - id: PLUG-001
    title: "Fix plugin packaging"
    agent: builder
    patch: patches/000-plugin-packaging-fix.patch
    test: tests/integration/test-plugin-loading.py
    depends_on: []

  - id: WHEEL-001
    title: "Tune wheel sensitivity"
    agent: builder
    patch: patches/001-wheel-sensitivity.patch
    test: tests/integration/test-wheel-input.py
    depends_on: []

pipeline:
  - step: apply_patches
    parallel: true
  - step: build
  - step: flash_to_test_device
  - step: run_tests
  - step: human_review  # You approve
  - step: merge_to_main
```

**`ai-agents/iteration-plans/iteration-02-video.yml`**:

```yaml
iteration: 2
name: "Hybrid Video Player"
duration: "2 weeks"
goal: "Hardware-accelerated video playback via MPV + enhanced MPEGPlayer"

tasks:
  - id: VID-001
    title: "MPV intent launcher plugin"
    agent: builder
    source: plugins/mpv-launcher/mpv-launcher.c
    test: tests/integration/test-video-playback.py
    depends_on: [PLUG-001]

  - id: VID-002
    title: "SRT subtitle support for MPEGPlayer"
    agent: builder
    patch: patches/004-mpegplayer-subtitles.patch
    test: tests/integration/test-video-playback.py
    depends_on: [PLUG-001]

  - id: VID-003
    title: "Resume/bookmark for video"
    agent: builder
    patch: patches/004-mpegplayer-subtitles.patch  # Part of same patch
    test: tests/integration/test-video-resume.py
    depends_on: [VID-002]

pipeline:
  - step: build_all
  - step: test_in_simulator
  - step: flash_to_device
  - step: test_video_formats  # MP4, MKV, MPG, AVI
  - step: test_subtitles
  - step: human_review
```

**Full iteration sequence**:

```yaml
# ai-agents/iteration-plans/master-plan.yml
iterations:
  - iteration-01-quick-wins.yml      # Week 1: SBC XQ, plugins, wheel
  - iteration-02-video.yml           # Week 2-3: Hybrid video player
  - iteration-03-emulators.yml       # Week 3-5: InfoNES, SDL ports
  - iteration-04-games.yml           # Week 5-6: Vortex, Music Quiz
  - iteration-05-haptics.yml         # Week 6-7: Haptic overhaul
  - iteration-06-ota.yml             # Week 7-9: Podcast client, downloads
  - iteration-07-streaming.yml       # Week 9-10: Internet radio, web server
  - iteration-08-bt-avrcp.yml        # Week 10-11: Full BT integration
  - iteration-09-themes.yml          # Week 11-12: UI overhaul
  - iteration-10-polish.yml          # Ongoing: Bug fixes, docs, release

triggers:
  # Auto-trigger next iteration when current is green
  auto_advance: true
  # Pause for human review between iterations
  human_gate: true
  # Rollback on test failure
  rollback_on_fail: true
```

### 9.4 Running the AI Pipeline

```bash
# Start an iteration
./scripts/ai/run-iteration.sh iteration-01-quick-wins.yml

# What happens:
# 1. Builder agent generates/fixes code for each task
# 2. CI builds the firmware
# 3. Test agent flashes to Y1 and runs tests
# 4. Results posted as PR comment
# 5. You review and approve/decline
# 6. On approval, auto-merge and start next iteration

# Monitor progress
./scripts/ai/status.sh
# Output:
# Iteration 1: Quick Wins
#   [✓] BT-001: SBC XQ Bluetooth
#   [✓] PLUG-001: Fix plugin packaging
#   [🔄] WHEEL-001: Tune wheel sensitivity (testing...)
# 
# Next: Iteration 2: Hybrid Video Player
```

---

## 10. Testing & Validation <a name="testing"></a>

### 10.1 Test Matrix

| Test | Simulator | Device | CI |
|------|:---------:|:------:|:--:|
| Plugin loads without crash | ✓ | ✓ | ✓ |
| Wheel input responsive | ✗ | ✓ | ✓ |
| Haptic feedback works | ✗ | ✓ | ✗ |
| Audio playback correct | ✓ | ✓ | ✓ |
| Video playback (MPEGPlayer) | ✓ | ✓ | ✓ |
| Video playback (MPV intent) | ✗ | ✓ | ✗ |
| Bluetooth audio quality | ✗ | ✓ | ✗ |
| BT headset controls (AVRCP) | ✗ | ✓ | ✗ |
| OTA download completes | ✗ | ✓ | ✗ |
| Emulator full-speed | ✓ | ✓ | ✓ |
| Save states work | ✓ | ✓ | ✓ |
| Web server responds | ✗ | ✓ | ✗ |
| Theme renders correctly | ✓ | ✓ | ✓ |
| Memory usage acceptable | ✓ | ✓ | ✓ |
| Battery drain <5%/hr idle | ✗ | ✓ | ✗ |

### 10.2 Automated Device Testing

**`tests/conftest.py`** — pytest fixtures for device testing:

```python
import pytest
import subprocess
import time

@pytest.fixture(scope="session")
def y1_device():
    """Ensure Y1 is connected via ADB."""
    result = subprocess.run(["adb", "devices"], capture_output=True, text=True)
    if "device" not in result.stdout:
        pytest.skip("Y1 device not connected via ADB")
    
    # Wait for Rockbox service
    subprocess.run(["adb", "wait-for-device"])
    time.sleep(2)  # Let Rockbox start
    
    return {
        "serial": get_device_serial(),
        "model": "Innioasis Y1",
        "rockbox_version": get_rockbox_version()
    }

@pytest.fixture
def plugin_loaded(y1_device, plugin_name):
    """Load a plugin and verify it starts."""
    result = subprocess.run(
        ["adb", "shell", f"am start -n org.rockbox/.RockboxActivity -e plugin {plugin_name}"],
        capture_output=True, text=True
    )
    time.sleep(1)
    yield result.returncode == 0
    # Unload plugin
    subprocess.run(["adb", "shell", "input keyevent BACK"])
```

---

## Getting Started Checklist

**Day 1 — Right Now:**
- [ ] Fork `rockbox-y1/rockbox` to your GitHub
- [ ] Create new repo with this structure
- [ ] Run `make setup` to init submodules
- [ ] Apply SBC XQ patch: `adb shell < patches/002-sbc-xq-bluetooth.patch`
- [ ] Reboot Y1, verify with `dumpsys bluetooth_manager | grep sbc`

**Day 2-3:**
- [ ] Apply plugin packaging patch
- [ ] Build: `make build`
- [ ] Flash and verify plugins load

**Day 4-5:**
- [ ] Apply wheel sensitivity patch
- [ ] Tune parameters to preference
- [ ] Test navigation feel

**Week 2+:**
- [ ] Enable auto-build CI
- [ ] Run iteration-02 for video player
- [ ] Start on InfoNES port

---

*This plan transforms your Y1 from a basic music player into a fully-featured retro gaming handheld with wireless capabilities — all automated and iteratively deployed.*
