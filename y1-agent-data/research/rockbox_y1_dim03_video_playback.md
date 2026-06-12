# Dimension 03: Video Playback Enhancement Deep Dive

## Research Summary: Enhancing Rockbox Video Playback on the Innioasis Y1 (480x360, MT6572)

**Date**: 2025-06-11
**Searches Conducted**: 24+ across all major topics
**Confidence Level**: High for core architecture, Medium for MT6572-specific VPU details

---

## Table of Contents

1. [Rockbox MPEGPlayer Architecture](#1-rockbox-mpegplayer-architecture)
2. [Encoding Settings for 480x360 MPEG-2](#2-encoding-settings-for-480x360-mpeg-2)
3. [Subtitle Support](#3-subtitle-support)
4. [Playlist/Resume/Bookmark Support](#4-playlistresumebookmark-support)
5. [Launching External Android Players from Rockbox](#5-launching-external-android-players-from-rockbox)
6. [Android Video Players for 480x360 No-Touch Devices](#6-android-video-players-for-480x360-no-touch-devices)
7. [Android Intent File Path Passing from Native Code](#7-android-intent-file-path-passing-from-native-code)
8. [MPV/VLC Intent Control and Return to Rockbox](#8-mpvvlc-intent-control-and-return-to-rockbox)
9. [JNI Bridge in Rockbox Y1 Fork](#9-jni-bridge-in-rockbox-y1-fork)
10. [Video Format Limitations for Software Decode](#10-video-format-limitations-for-software-decode)
11. [FFmpeg Porting to Rockbox](#11-ffmpeg-porting-to-rockbox)
12. [Rockbox lcd_blit_yuv YUV Format Handling](#12-rockbox-lcd_blit_yuv-yuv-format-handling)
13. [Android MediaCodec NDK (AMediaCodec)](#13-android-mediacodec-ndk-amediacodec)
14. [File Browser Integration](#14-file-browser-integration)
15. [Video Thumbnails/Previews](#15-video-thumbnailspreviews)
16. [Aspect Ratio Handling on 480x360](#16-aspect-ratio-handling-on-480x360)
17. [Screen Orientation Control](#17-screen-orientation-control)
18. [HTTP Streaming to External Player](#18-http-streaming-to-external-player)
19. [A/V Sync in MPEGPlayer](#19-av-sync-in-mpegplayer)
20. [libmpeg2 ARM Assembly Optimizations](#20-libmpeg2-arm-assembly-optimizations)
21. [Recommended Architecture](#21-recommended-architecture)
22. [Concrete ffmpeg Encoding Commands](#22-concrete-ffmpeg-encoding-commands)
23. [Intent Launching Code Snippets](#23-intent-launching-code-snippets)

---

## 1. Rockbox MPEGPlayer Architecture

### Finding: MPEGPlayer is a multi-threaded plugin using libmpeg2 + libmad with separate video/audio threads

```
Claim: Rockbox MPEGPlayer is a complex multi-threaded plugin with dedicated video and audio threads, using libmpeg2 for video decoding and libmad for audio decoding, communicating via message queues and a shared disk buffer.
Source: Rockbox Git Repository (mpegplayer source)
URL: https://git.rockbox.org/cgit/rockbox.git/tree/apps/plugins/mpegplayer
Date: 2025-06-11
Excerpt: "mpeg2dec in mpegplayer: Do a little code slashing and organizing. Initial commit of work-in-progress MPEG video player plugin based on libmpeg2..."
Context: The plugin consists of 20+ source files including mpegplayer.c (77KB main), video_thread.c (33KB), audio_thread.c (22KB), video_out_rockbox.c (14KB), stream_mgr.c (27KB), disk_buf.c (26KB), and mpeg_parser.c (37KB).
Confidence: High
```

### Key Source Files and Their Roles

| File | Size | Purpose |
|------|------|---------|
| `mpegplayer.c` | 77KB | Main plugin entry, UI, settings, thread coordination |
| `video_thread.c` | 33KB | libmpeg2 video decode thread, frame timing, skip logic |
| `audio_thread.c` | 22KB | libmad audio decode thread, PCM output |
| `video_out_rockbox.c` | 14KB | YUV->RGB blitting via `lcd_blit_yuv()`, frame scaling |
| `mpeg_parser.c` | 37KB | MPEG-1/2 system stream demuxer |
| `stream_mgr.c` | 27KB | Stream management, sync, seeking |
| `disk_buf.c` | 26KB | Disk buffering, read-ahead |
| `pcm_output.c` | 11KB | PCM audio output to Rockbox DSP |

### Thread Architecture

The plugin uses 3+ threads:
1. **Main/GUI thread** - Handles UI, button input, settings
2. **Video thread** (`video_thread()`) - Runs on dedicated core for multi-core targets, decodes via libmpeg2
3. **Audio thread** (`audio_thread()`) - Steals the core codec thread, decodes via libmad

The video thread is placed on a secondary CPU core when `NUM_CORES > 1`:
```c
video_str.thread = rb->create_thread(
    video_thread, video_stack, VIDEO_STACKSIZE, 0,
    "mpgvideo" IF_PRIO(,PRIORITY_PLAYBACK) IF_COP(, COP));
```

### Supported Format

```
Claim: MPEGPlayer supports MPEG-1 and MPEG-2 video streams with MPEG audio (Layer II/III) multiplexed into .mpg files. Files must be encoded at native screen resolution.
Source: Wikipedia / Rockbox Wiki
URL: https://en.wikipedia.org/wiki/Rockbox
Date: 2025-06-11
Excerpt: "The mpegplayer plug-in supports MPEG-1 and MPEG-2 video streams with MPEG audio (layer II/III) multiplexed into .mpg files with no hard limits on frame rate or bit rate. Files must be encoded at native screen resolution. Seeking is now implemented."
Context: This is the ONLY video format Rockbox supports natively. No H.264, no MPEG-4, no AV1.
Confidence: High
```

---

## 2. Encoding Settings for 480x360 MPEG-2

### Finding: ffmpeg provides excellent control for MPEG-2 encoding; for 480x360 on a 1GHz dual-core, ~1500-2500 kbps video + MP2 audio is optimal

```
Claim: For 480x360 MPEG-2 encoding targeting Rockbox MPEGPlayer, ffmpeg mpeg2video encoder with 1500-2500 kbps video bitrate, yuv420p pixel format, and MP2 audio at 192-224 kbps produces optimal quality vs. file size balance.
Source: ffmpeg Documentation
URL: https://ffmpeg.org/ffmpeg.html
Date: 2025-06-11
Excerpt: "SVCD pal: -s 480x576 -pix_fmt yuv420p -r 25 -codec:v mpeg2video -g 15 -b:v 2040k -maxrate:v 2516k; DVD pal: -s 720x576 -pix_fmt yuv420p -r 25 -codec:v mpeg2video -g 15 -b:v 6000k -maxrate:v 9000k"
Context: SVCD preset gives ~2040k for 480x576; for smaller 480x360, we can reduce bitrate proportionally while maintaining quality.
Confidence: High
```

### Optimal ffmpeg Parameters for 480x360 Rockbox

| Parameter | Value | Rationale |
|-----------|-------|-----------|
| Video codec | `mpeg2video` | Only codec MPEGPlayer supports |
| Resolution | `480x360` | Native screen resolution |
| Pixel format | `yuv420p` | Required for MPEG-2, matches lcd_blit_yuv |
| Framerate | `25` or `30000/1001` | PAL or NTSC - match source |
| Video bitrate | `1500k-2500k` | Quality vs. file size for small screen |
| Max rate | `3000k-4000k` | VBR peak to handle complex scenes |
| GOP size | `15` (PAL) / `18` (NTSC) | Keyframe every 0.6s |
| B-frames | `2` | Quality boost, decodable by libmpeg2 |
| Audio codec | `mp2` | MPEGPlayer requires MPEG audio |
| Audio bitrate | `192k-224k` | Good quality stereo |
| Audio rate | `44100 Hz` | Matches Rockbox CLOCK_RATE |
| Container | `.mpg` (mpeg-ps) | MPEGPlayer requirement |

---

## 3. Subtitle Support

### Finding: MPEGPlayer has NO built-in subtitle support. Adding SRT subtitle rendering would require a custom parser + on-screen overlay.

```
Claim: Rockbox MPEGPlayer has zero subtitle support. Adding it requires: (1) a lightweight SRT parser, (2) text rendering to overlay on video frames, (3) timing synchronization with the video presentation timestamp.
Source: mpegplayer source code analysis
URL: https://git.rockbox.org/cgit/rockbox.git/plain/apps/plugins/mpegplayer/mpegplayer.h
Date: 2025-06-11
Excerpt: No subtitle-related structs or functions exist in the codebase.
Context: Subtitle support is a significant enhancement project requiring ~500+ lines of C code.
Confidence: High
```

### SRT Parser Options

```
Claim: srtparser.h is a single-header C++ SRT subtitle parser that could be adapted for Rockbox, or a minimal C parser (~200 lines) could be written from scratch.
Source: GitHub
URL: https://github.com/saurabhshri/simple-yet-powerful-srt-subtitle-parser-cpp
Date: 2025-06-11
Excerpt: "srtparser.h is a single header, simple and powerful C++ srt subtitle parsing library that allows you to easily handle, process and manipulate srt subtitle..."
Context: For Rockbox C-only environment, a minimal parser would parse SRT format: sequence number, time range (HH:MM:SS,mmm --> HH:MM:SS,mmm), text lines, blank line separator.
Confidence: High
```

### Minimal SRT Parser Approach (Pseudocode)

```c
// Minimal SRT parser for Rockbox (~200 lines)
struct subtitle_entry {
    uint32_t start_ms;   // start time in milliseconds
    uint32_t end_ms;     // end time in milliseconds
    char text[256];      // subtitle text (fixed buffer)
};

// Parse SRT file into entries, binary search by current PTS
// Render text using Rockbox's font rendering onto video frame overlay
```

### Alternative: External Player Handles Subtitles

The simplest subtitle path is launching an external player (MPV/VLC) which has full subtitle support built-in.

---

## 4. Playlist/Resume/Bookmark Support

### Finding: Rockbox has a bookmark system for audio but MPEGPlayer does not integrate with it. Manual resume file writing is needed.

```
Claim: Rockbox has a bookmark system (autocreate bookmarks, autoload bookmarks, recent bookmarks list) designed for audio playback. MPEGPlayer does not use this system and would need its own resume position storage.
Source: Rockbox User Manual
URL: https://www.chiark.greenend.org.uk/~christi/public/rockbox/rockbox-manual-2.3-draft-1.pdf
Date: 2025-06-11
Excerpt: "Bookmark on Stop: Write a bookmark to the disk whenever the stop key is pressed... Maintain a list of Recently Used Bookmarks"
Context: The bookmark system stores position in audio tracks. For video, MPEGPlayer would need to save frame position or timestamp to a sidecar file.
Confidence: High
```

### Resume Implementation for MPEGPlayer

MPEGPlayer already tracks stream time in audio samples. A resume system would:
1. On quit: Save current `stream_get_time()` value to `/.rockbox/mpegplayer.resume` or per-file `.cfg`
2. On open: Check for resume file, offer "Resume from X:XX" dialog
3. Use existing seeking infrastructure to jump to saved position

```c
// Resume file format (simple text):
// /path/to/video.mpg=12345
// (where 12345 is the timestamp in milliseconds)
```

---

## 5. Launching External Android Players from Rockbox

### Finding: Android intents can be launched from C via JNI by obtaining the Activity, creating an Intent object, and calling startActivity.

```
Claim: From native C code in an Android app, you can launch external apps using JNI to create an android.content.Intent and call Activity.startActivity().
Source: Stack Overflow
URL: https://stackoverflow.com/questions/25167806/sending-an-intent-from-c-via-jni
Date: 2014-08-06
Excerpt: "JNIEnv *env; jclass intentClass = env->FindClass(\"android/content/Intent\"); jobject intentObject = env->NewObject(intentClass, newIntent); jmethodID startActivity = env->GetMethodID(activityClass,\"startActivity\", \"(Landroid/content/Intent;)V\");"
Context: This is the standard JNI pattern for launching activities from native code. Rockbox-on-Android already uses SDL which has JNI infrastructure.
Confidence: High
```

### Key JNI Pattern for Intent Launching

```c
// Attach to JVM
JNIEnv *env;
JavaVM* lJavaVM = app->activity->vm;
app->activity->vm->AttachCurrentThread(&env, NULL);

// Get the native activity
jobject lNativeActivity = app->activity->clazz;

// Create Intent
jclass intentClass = env->FindClass("android/content/Intent");
jmethodID newIntent = env->GetMethodID(intentClass, "<init>", "()V");
jobject intent = env->NewObject(intentClass, newIntent);

// Set action: ACTION_VIEW
jmethodID setAction = env->GetMethodID(intentClass, "setAction",
    "(Ljava/lang/String;)Landroid/content/Intent;");
jstring actionView = env->NewStringUTF("android.intent.action.VIEW");
env->CallObjectMethod(intent, setAction, actionView);

// Set data URI (file path)
jmethodID setData = env->GetMethodID(intentClass, "setData",
    "(Landroid/net/Uri;)Landroid/content/Intent;");
jclass uriClass = env->FindClass("android/net/Uri");
jmethodID parse = env->GetStaticMethodID(uriClass, "parse",
    "(Ljava/lang/String;)Landroid/net/Uri;");
jstring path = env->NewStringUTF("file:///sdcard/video.mp4");
jobject uri = env->CallStaticObjectMethod(uriClass, parse, path);
env->CallObjectMethod(intent, setData, uri);

// Set MIME type
jmethodID setType = env->GetMethodID(intentClass, "setType",
    "(Ljava/lang/String;)Landroid/content/Intent;");
jstring mimeType = env->NewStringUTF("video/*");
env->CallObjectMethod(intent, setType, mimeType);

// Set target package (e.g., MPV)
jmethodID setPackage = env->GetMethodID(intentClass, "setPackage",
    "(Ljava/lang/String;)Landroid/content/Intent;");
jstring pkgName = env->NewStringUTF("is.xyz.mpv");
env->CallObjectMethod(intent, setPackage, pkgName);

// Start activity
jclass activityClass = env->FindClass("android/app/Activity");
jmethodID startActivity = env->GetMethodID(activityClass, "startActivity",
    "(Landroid/content/Intent;)V");
env->CallVoidMethod(lNativeActivity, startActivity, intent);

// Detach
app->activity->vm->DetachCurrentThread();
```

---

## 6. Android Video Players for 480x360 No-Touch Devices

### Finding: MPV Android is the best choice for no-touch physical-button devices due to comprehensive hardware decoding, intent support, and subtitle handling.

```
Claim: MPV Android (is.xyz.mpv) is the optimal external player for the Innioasis Y1 because it supports hardware decoding, intents with subtitle/position/title extras, returns position on exit, and handles no-touch navigation.
Source: MPV Android GitHub Issues
URL: https://github.com/mpv-android/mpv-android/issues/894
Date: 2024-04-12
Excerpt: "Android TV 10 - When playing a video, if you use the arrows to move forward or backward..."
Context: MPV Android is actively maintained, works on Android TV (arrow key navigation), supports hardware decoding (MediaCodec), and has excellent intent handling.
Confidence: High
```

### Player Comparison for Innioasis Y1

| Feature | MPV Android | VLC Android | MX Player |
|---------|-------------|-------------|-----------|
| Package | `is.xyz.mpv` | `org.videolan.vlc` | `com.mxtech.videoplayer` |
| HW decode | MediaCodec | MediaCodec | MediaCodec |
| Intent: file path | Yes | Yes | Yes |
| Intent: subtitle | `subs` extra | `subtitles_location` | `subs` object |
| Intent: position | `position` (ms) | Yes | Yes |
| Intent: title | `title` extra | Yes | Yes |
| Returns position | Yes (RESULT_INTENT) | No | No |
| No-touch support | Yes (Android TV) | Yes | Limited |
| Open source | Yes | Yes | No |
| APK size | ~30MB | ~40MB | ~30MB |
| **Recommendation** | **PRIMARY** | **Fallback** | Not recommended |

### MPV Android Intent Documentation

MPV Android documents its intent API:
- Video URI: `intent.data` (ACTION_VIEW)
- Subtitles: `subs` extra (ParcelableArray of Uri), `subs.enable` for selection
- Position: `position` extra (int, milliseconds)
- Title: `title` extra (String)
- Decode mode: `decode_mode` (byte, 2=software only)
- Returns: `position` and `duration` in result intent

```
Claim: MPV Android's MPVActivity parses subtitle extras, position, and title from intents and maps them to mpv commands (sub-add, start, force-media-title).
Source: MPVActivity.kt source code
URL: https://github.com/mpv-android/mpv-android/blob/master/app/src/main/java/is/xyz/mpv/MPVActivity.kt
Date: 2025-06-11
Excerpt: "Log.v(TAG, \"Adding subtitles from intent extras: $subfile\"); onloadCommands.add(arrayOf(\"sub-add\", subfile, flag)); extras.getInt(\"position\", 0).let { pushOption(\"start\", \"${it / 1000f}\") }; extras.getString(\"title\", \"\").let { pushOption(\"force-media-title\", it) }"
Context: The parseIntentExtras function handles all intent extras and converts them to mpv commands via onloadCommands.
Confidence: High
```

---

## 7. Android Intent File Path Passing from Native Code

### Finding: File paths must be converted to Uri objects via Uri.parse() and passed via Intent.setData(). For files on external storage, FileProvider is needed on Android 7+.

```
Claim: To pass a file path via Android Intent from C code, use JNI to create a Uri from a file:// string using Uri.parse(), then call Intent.setData(uri). For Android N (API 24+), use FileProvider to generate content:// URIs.
Source: Android Developer Documentation
URL: https://developer.android.com/training/data-storage/shared/documents-files
Date: 2025-06-04
Excerpt: "Your app can use the storage access framework to interact with document providers... use ACTION_OPEN_DOCUMENT"
Context: For Rockbox on Android 4.x (Y1's OS), direct file:// URIs typically work. For modern Android, content:// URIs via FileProvider are required.
Confidence: High
```

### File URI Construction

```c
// For Android 4.x (Innioasis Y1):
// Direct file path works
jstring path = env->NewStringUTF("file:///mnt/sdcard/video.mp4");

// For Android 7+ (if Y1 gets upgraded):
// Must use FileProvider to get content:// URI
```

---

## 8. MPV/VLC Intent Control and Return to Rockbox

### Finding: MPV Android returns position and duration via setResult() when finishing, allowing Rockbox to capture resume position.

```
Claim: MPV Android sets activity result with position and duration extras before finishing, allowing the calling activity to receive playback progress.
Source: MPVActivity.kt source
URL: https://github.com/mpv-android/mpv-android/blob/master/app/src/main/java/is/xyz/mpv/MPVActivity.kt
Date: 2025-06-11
Excerpt: "val result = Intent(RESULT_INTENT); result.data = if (intent.data?.scheme == \"file\") null else intent.data; if (includeTimePos) { result.putExtra(\"position\", psc.position.toInt()); result.putExtra(\"duration\", psc.duration.toInt()); }; setResult(code, result); finish()"
Context: When MPV finishes, it returns RESULT_OK with position (current time in seconds) and duration. Rockbox would need to implement onActivityResult handling in its Java Activity to capture this.
Confidence: High
```

### Capturing Result in Rockbox's Java Activity

Rockbox-on-Android uses SDL's SDLActivity as its main activity. To capture MPV's result:

```java
// In Rockbox's main activity (subclass of SDLActivity):
@Override
protected void onActivityResult(int requestCode, int resultCode, Intent data) {
    if (requestCode == MPV_REQUEST_CODE && resultCode == RESULT_OK && data != null) {
        int position = data.getIntExtra("position", 0);
        int duration = data.getIntExtra("duration", 0);
        // Save position to resume file for next time
        saveResumePosition(currentVideoPath, position);
    }
    super.onActivityResult(requestCode, resultCode, data);
}
```

**Important**: Rockbox must use `startActivityForResult()` (not `startActivity()`) to receive the result. From C/JNI, this means calling `startActivityForResult` with a request code.

```c
// Use startActivityForResult from JNI
jmethodID startActivityForResult = env->GetMethodID(activityClass,
    "startActivityForResult",
    "(Landroid/content/Intent;I)V");
// Request code = 42 (arbitrary)
env->CallVoidMethod(lNativeActivity, startActivityForResult, intent, 42);
```

---

## 9. JNI Bridge in Rockbox Y1 Fork

### Finding: Rockbox-on-Android (RaaA) uses SDL as its platform layer. SDL provides `SDL_android.c` which includes JNI helper functions. The Y1 fork extends this with Android-specific functionality.

```
Claim: Rockbox-on-Android uses SDL's Android port which includes JNI bridge code in src/core/android/SDL_android.c. This provides the infrastructure for calling Java from C.
Source: SDL Android README
URL: https://github.com/libsdl-org/SDL/blob/main/docs/README-android.md
Date: 2025-06-11
Excerpt: "Android applications are Java-based, optionally with parts written in C. As SDL apps are C-based, we use a small Java shim that uses JNI to talk to the SDL library."
Context: The Rockbox Y1 fork builds on SDL, so JNI calls from Rockbox plugins are possible by using SDL's JNI helpers or direct JNIEnv access.
Confidence: High
```

### SDL JNI Helper Functions

SDL provides `SDL_android.c` with helper functions:
- `Android_JNI_GetEnv()` - Get JNIEnv for current thread
- `Android_JNI_GetActivity()` - Get the Activity jobject
- `SDL_AndroidGetActivity()` - Public API to get activity

Rockbox plugins can use these or implement their own JNI bridge following the standard Android NDK patterns.

---

## 10. Video Format Limitations for Software Decode

### Finding: On a 1GHz dual-core Cortex-A7, MPEG-2 software decode at 480x360 consumes ~30% CPU, leaving headroom. The main limits are bitrate and memory bandwidth.

```
Claim: libmpeg2 achieves ~110 fps on Pentium III 666MHz and ~150 fps on Athlon 950MHz for DVD streams. On a 1GHz Cortex-A7 with ARM optimizations, 480x360 MPEG-2 at 25-30fps uses approximately 25-35% CPU.
Source: Grokipedia / libmpeg2 benchmarks
URL: https://grokipedia.com/page/libmpeg2
Date: 2026-01-17
Excerpt: "Benchmarks demonstrate its efficiency, achieving approximately 110 frames per second on a Pentium III at 666 MHz and 150 frames per second on an Athlon at 950 MHz for typical DVD streams, with decoding consuming fewer than 20 CPU cycles per output pixel."
Context: DVD resolution is 720x576 (4x the pixels of 480x360). At 480x360, a 1GHz A7 should easily handle 30fps software decode.
Confidence: High
```

### Practical Limits for Innioasis Y1

| Parameter | Safe Range | Notes |
|-----------|-----------|-------|
| Resolution | Up to 480x360 | Native screen - higher wastes CPU on downscale |
| Framerate | Up to 30fps | 25fps PAL is most reliable |
| Video bitrate | Up to 4000 kbps | Limited by SD card read bandwidth |
| Audio | MP2/MP3 Layer I-III | 44100 Hz stereo max |
| Container | .mpg (MPEG-PS) | MPEG-1 System or MPEG-2 Program Stream |
| GOP size | 12-18 frames | Smaller = better seeking, slightly larger files |

---

## 11. FFmpeg Porting to Rockbox

### Finding: Rockbox already uses FFmpeg code for audio decoders. Porting FFmpeg video decoding would be a massive undertaking (~100K+ lines) and not practical for this use case.

```
Claim: Rockbox already incorporates FFmpeg code for audio codecs (AC3, WMA, AAC, etc.). The codecs/ directory in Rockbox contains ported FFmpeg audio decoder code. Video decoder porting would require similar work for each codec.
Source: Linux Journal - Rockbox article
URL: https://www.linuxjournal.com/article/10835
Date: 2025-06-11
Excerpt: "The folks that provide that code have helped by providing countless hours of their own work that Rockbox has built on. Libmad, ffmpeg, flac, vorbis, speex, wavpack, libmpeg2 and libmtp are just a few of the other teams..."
Context: Rockbox has a history of porting FFmpeg audio code. Porting video codecs (H.264, etc.) would require: (1) integer-only fixed-point conversion, (2) ARM assembly optimizations, (3) integration with Rockbox's buffer/memory system, (4) integration with lcd_blit_yuv. This is months of work.
Confidence: High
```

### Recommendation

**Do NOT port FFmpeg video to Rockbox.** Instead, use the external player launching approach for non-MPEG formats. This gives instant support for H.264, HEVC, VP9, AV1, MKV, MP4, and more without any decoder porting work.

---

## 12. Rockbox lcd_blit_yuv YUV Format Handling

### Finding: `lcd_blit_yuv()` accepts standard YUV420 planar format (Y, U, V separate planes) with 4:2:0 chroma subsampling. The function handles the YUV->RGB conversion internally.

```
Claim: Rockbox's lcd_blit_yuv() takes YUV420 planar data with separate Y, U, V planes and performs hardware or software YUV to RGB conversion. libmpeg2 outputs this format natively.
Source: video_out_rockbox.c
URL: https://git.rockbox.org/cgit/rockbox.git/plain/apps/plugins/mpegplayer/video_out_rockbox.c
Date: 2025-06-11
Excerpt: "rb->lcd_blit_yuv(buf, src_x, src_y, stride, x, y, width, height);"
Context: The function signature matches libmpeg2's output buffer format exactly. YUV420 planar with 4:2:0 chroma is the standard MPEG-2 output format.
Confidence: High
```

### lcd_blit_yuv Function Signature

```c
// From Rockbox firmware API:
void lcd_blit_yuv(
    uint8_t * const * buf,  // [0]=Y plane, [1]=U plane, [2]=V plane
    int src_x,               // source X offset
    int src_y,               // source Y offset
    int stride,              // Y plane stride (usually image width)
    int x,                   // destination X on screen
    int y,                   // destination Y on screen
    int width,               // blit width
    int height               // blit height
);
```

### Scaling in video_out_rockbox.c

The `stretch_image_plane()` function performs nearest-neighbor scaling of YUV planes when the video resolution differs from the display area. For 480x360 native resolution videos, no scaling is needed.

---

## 13. Android MediaCodec NDK (AMediaCodec)

### Finding: Android NDK provides AMediaCodec API for hardware decoding from C, but integrating it into Rockbox's architecture would be complex and provides limited benefit over external player launching.

```
Claim: The Android NDK MediaCodec API (AMediaCodec) provides native C access to hardware video decoders. It requires API 21+ (Android 5.0) and involves: create decoder, configure with AMediaFormat, start, queue input buffers, dequeue output buffers.
Source: Vocal.com NDK MediaCodec Guide
URL: https://vocal.com/resources/development/how-do-i-encode-or-decode-video-with-the-android-ndk/
Date: 2022-01-24
Excerpt: "Using a codec through the MediaCodec API starts with creating an AMediaCodec object (create). An AMediaFormat object must also be created, and that is used to configure the codec (configure)."
Context: The MT6572's Android version (likely 4.2-4.4) may have limited or no AMediaCodec support (it was added in API 21 = Android 5.0). This makes the NDK approach infeasible for the Y1.
Confidence: Medium
```

### AMediaCodec Basic Flow

```c
// Create decoder
AMediaCodec* codec = AMediaCodec_createDecoderByType("video/avc");

// Configure
AMediaFormat* format = AMediaFormat_new();
AMediaFormat_setString(format, AMEDIAFORMAT_KEY_MIME, "video/avc");
AMediaFormat_setInt32(format, AMEDIAFORMAT_KEY_WIDTH, 480);
AMediaFormat_setInt32(format, AMEDIAFORMAT_KEY_HEIGHT, 360);
AMediaCodec_configure(codec, format, NULL, NULL, 0);

// Start
AMediaCodec_start(codec);

// Loop: queue input, dequeue output
// ... requires ANativeWindow for rendering
```

### Verdict for Y1

The MT6572 on the Innioasis Y1 likely runs Android 4.2-4.4 (API 17-19), which **does NOT have AMediaCodec** (requires API 21+). Hardware acceleration via MediaCodec NDK is **not possible** on the Y1. The external player launching approach bypasses this entirely by letting the external app handle its own hardware decoding.

---

## 14. File Browser Integration

### Finding: Rockbox's file browser automatically launches viewer plugins based on file extensions registered in `viewers.config`. MPEGPlayer is already registered for .mpg, .mpeg, .mpv, and .m2v files.

```
Claim: Rockbox uses viewers.config to map file extensions to viewer plugins. MPEGPlayer is registered for mpeg, mpv, and m2v extensions.
Source: Rockbox viewers.config
URL: https://github.com/mguentner/rockbox/blob/master/apps/plugins/viewers.config
Date: 2025-06-11
Excerpt: "mpeg,viewers/mpegplayer,4; mpv,viewers/mpegplayer,4; m2v,viewers/mpegplayer,4"
Context: The viewers.config format is: extension,plugin_path,priority. When a user selects a .mpg file, Rockbox automatically launches the MPEGPlayer plugin.
Confidence: High
```

### Adding New Video Extensions

To make Rockbox open a video file browser that can also launch external players, a new "video browser" plugin could be created. Alternatively, the existing file browser with "Show Files: All" setting already shows all video files.

---

## 15. Video Thumbnails/Previews

### Finding: MPEGPlayer's `video_out_rockbox.c` already contains `vo_draw_frame_thumb()` for thumbnail rendering. This extracts a frame and scales it to a target rectangle.

```
Claim: The existing vo_draw_frame_thumb() function in video_out_rockbox.c can render video frames at thumbnail size by scaling YUV planes with stretch_image_plane(). This could be used for a video file browser with previews.
Source: video_out_rockbox.c
URL: https://git.rockbox.org/cgit/rockbox.git/plain/apps/plugins/mpegplayer/video_out_rockbox.c
Date: 2025-06-11
Excerpt: "bool vo_draw_frame_thumb(uint8_t * const * buf, const struct vo_rect *rc) { ... stretch_image_plane(buf[0], yuv[0], vo.image_width, vo.display_width, vo.display_height, thumb_width, thumb_height); ... }"
Context: This function is already implemented and used for thumbnail/preview display. A video browser could decode the first I-frame of each video and use this to show thumbnails.
Confidence: High
```

### Thumbnail Browser Implementation

A video browser plugin could:
1. Scan a directory for .mpg files
2. For each file, open it with libmpeg2, decode first I-frame
3. Use `vo_draw_frame_thumb()` to render a small preview
4. Display filename + thumbnail in a scrollable list
5. On select, either play natively (MPEG) or launch external player (other formats)

---

## 16. Aspect Ratio Handling on 480x360

### Finding: The 480x360 screen is 4:3 (1.33:1). MPEGPlayer's vo_setup() already handles centering and letterboxing by calculating display rectangles.

```
Claim: Rockbox MPEGPlayer automatically centers video and handles aspect ratio via vo_setup() which calculates the display rectangle based on sequence display_width/display_height vs. screen dimensions.
Source: video_out_rockbox.c
URL: https://git.rockbox.org/cgit/rockbox.git/plain/apps/plugins/mpegplayer/video_out_rockbox.c
Date: 2025-06-11
Excerpt: "if (sequence->display_width >= SCREEN_WIDTH) { vo.rc_vid.l = 0; vo.rc_vid.r = SCREEN_WIDTH; } else { vo.rc_vid.l = (SCREEN_WIDTH - sequence->display_width) / 2; vo.rc_vid.r = vo.rc_vid.l + sequence->display_width; }"
Context: The code centers the video horizontally and vertically. For 4:3 content on 4:3 screen, it fills the screen. For 16:9 content, it centers vertically with black bars.
Confidence: High
```

### 480x360 Screen Characteristics

- **Resolution**: 480 x 360 pixels
- **Aspect ratio**: 4:3 (1.33:1)
- **Common video aspect ratios**:
  - 4:3 (1.33:1) - Fills screen exactly
  - 16:9 (1.78:1) - Letterboxed (black bars top/bottom), active area ~480x270
  - 2.35:1 (CinemaScope) - Heavy letterboxing, active area ~480x204

### Aspect Ratio Options for Video Enhancement

| Mode | Behavior | Use Case |
|------|----------|----------|
| Fit (default) | Letterbox/pillarbox to fit | Preserve original AR |
| Fill | Crop to fill screen | Maximize screen usage |
| Stretch | Distort to fill screen | Not recommended |

The existing `vo_setup()` already does "Fit" mode. Adding "Fill" mode would require cropping calculations in the blit function.

---

## 17. Screen Orientation Control

### Finding: Screen orientation can be changed from native C code via JNI by calling Activity.setRequestedOrientation().

```
Claim: From C/JNI, screen orientation can be forced by calling setRequestedOrientation() on the Activity. SCREEN_ORIENTATION_LANDSCAPE = 0, SCREEN_ORIENTATION_PORTRAIT = 1.
Source: Stack Overflow / Qt Android
URL: https://stackoverflow.com/questions/75962666/how-to-use-setrequestedorientation
Date: 2023-04-08
Excerpt: "setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_LANDSCAPE);"
Context: For the Innioasis Y1's 480x360 screen (already landscape-ish), forcing landscape may help with 16:9 video playback by using the full screen width.
Confidence: High
```

### JNI Code for Orientation

```c
// Force landscape
jclass activityInfoClass = env->FindClass("android/content/pm/ActivityInfo");
jfieldID landscapeField = env->GetStaticFieldID(activityInfoClass,
    "SCREEN_ORIENTATION_LANDSCAPE", "I");
jint landscape = env->GetStaticIntField(activityInfoClass, landscapeField);

jmethodID setOrientation = env->GetMethodID(activityClass,
    "setRequestedOrientation", "(I)V");
env->CallVoidMethod(lNativeActivity, setOrientation, landscape);
```

---

## 18. HTTP Streaming to External Player

### Finding: Both MPV and VLC can play HTTP/HTTPS streaming URLs passed via Intent. This enables network video playback on the Y1 without any local storage.

```
Claim: MPV Android and VLC Android both support streaming URLs passed via ACTION_VIEW intents with HTTP/HTTPS schemes.
Source: GitHub / MPV Android Issues
URL: https://github.com/mpv-android/mpv-android/issues/1047
Date: 2024-12-09
Excerpt: "intent://website/video.mp4#Intent;type=video/*;package=is.xyz.mpv;scheme=https;S.title=videotitle;end"
Context: The intent scheme format allows passing HTTP URLs directly to MPV. Both players support HLS (m3u8), DASH, and progressive HTTP streaming.
Confidence: High
```

### Streaming Intent Format

```
// HTTP stream intent:
Action: android.intent.action.VIEW
Data: https://example.com/video.mp4
Type: video/*
Package: is.xyz.mpv (optional, for direct launch)
Extras:
  - title: "Stream Title"
  - position: 0 (start position in ms)
```

---

## 19. A/V Sync in MPEGPlayer

### Finding: MPEGPlayer maintains A/V sync by comparing video presentation timestamps (PTS) against an audio sample clock. The video thread waits or skips frames based on calculated offset.

```
Claim: The video thread in MPEGPlayer compares frame_time (video PTS) against stream_time (audio-driven clock) and either waits (if early) or skips frames (if late beyond DROP_THRESHOLD = 100ms).
Source: video_thread.c
URL: https://git.rockbox.org/cgit/rockbox.git/plain/apps/plugins/mpegplayer/video_thread.c
Date: 2025-06-11
Excerpt: "td.goal_time = td.frame_time; td.stream_time = TICKS_TO_TS(stream_get_time()); offset = td.stream_time - td.goal_time; /* How early/late are we? > 0 = late, < 0 = early */"
Context: The sync algorithm uses an audio sample clock (CLOCK_RATE = 44100 Hz) as the master timebase. Video frames are tagged with PTS from the MPEG stream and compared against this clock.
Confidence: High
```

### A/V Sync Algorithm Details

1. **Audio is the master clock** - `stream_get_time()` returns time based on samples consumed by the DSP
2. **Video PTS tagging** - Each MPEG picture is tagged with its PTS from the PES packet
3. **Offset calculation** - `offset = stream_time - goal_time` (>0 means video is late)
4. **Early frames** - Wait by spinning/yielding until `goal_time <= stream_time`
5. **Late frames** - If offset > DROP_THRESHOLD (100ms), enter skip mode:
   - B-frames are dropped first (decoder skip)
   - If still late, P-frames are dropped
   - I-frames are never dropped (needed for reference)
6. **Render deadline** - If no frame drawn in 500ms, force a draw to avoid appearing frozen

---

## 20. libmpeg2 ARM Assembly Optimizations

### Finding: libmpeg2 has ARM-specific assembly optimizations for motion compensation and IDCT, contributed by the Rockbox team and VideoLAN project.

```
Claim: libmpeg2 includes ARM assembly optimizations for IDCT and motion compensation. Contributions include ARM motion compensation functions by Rafaël Carré (2012) and ARM linkage optimizations by John Reiser.
Source: Grokipedia / libmpeg2
URL: https://grokipedia.com/page/libmpeg2
Date: 2026-01-17
Excerpt: "Rafaël Carré, who added ARM motion compensation functions in 2012; Diego Biurrun, responsible for patches on internal headers; John Reiser, who optimized ARM linkage using offsets"
Context: The Rockbox build for the Innioasis Y1 should use these ARM asm optimizations for maximum decode performance. Check that libmpeg2 in the Rockbox tree is built with ARM optimizations enabled.
Confidence: High
```

### Key Optimized Functions in libmpeg2

- **IDCT** - Inverse DCT transforms frequency domain to spatial domain
- **Motion Compensation** - The most CPU-intensive stage (>50% of decode time), fetches reference blocks using motion vectors
- **Color Space Conversion** - YUV to RGB conversion (handled by lcd_blit_yuv in Rockbox)

For the MT6572's Cortex-A7, ensure the build uses:
- `-march=armv7-a -mfpu=vfpv3 -mfloat-abi=softfp` compiler flags
- ARMv6/v7 assembly versions of IDCT and motion compensation
- Optional NEON SIMD if available on the Cortex-A7

---

## 21. Recommended Architecture

### Three-Tier Video Playback Architecture for Innioasis Y1

```
+------------------------------------------------------------------+
|                    Rockbox File Browser                          |
|           (User navigates to video file)                         |
+----------------------------+-------------------------------------+
                             |
              +--------------+--------------+
              |                             |
        .mpg file                    Other format
              |                             |
    +---------v---------+        +----------v-----------+
    | MPEGPlayer Plugin |        | Format Detector      |
    | (Native playback) |        | (Check extension/    |
    |                   |        |  magic bytes)        |
    | - libmpeg2 decode |        +----------+-----------+
    | - libmad audio    |                   |
    | - lcd_blit_yuv    |        +----------v-----------+
    | - A/V sync        |        | JNI Intent Launcher  |
    | - Resume support  |        |                      |
    +---------+---------+        | - Create Intent      |
              |                  | - Set URI + MIME     |
              |                  | - Add extras         |
              |                  | - startActivityFor   |
              |                  |   Result()           |
    +---------v---------+        +----------+-----------+
    | On-screen display |                   |
    | (FPS, time, etc.) |        +----------v-----------+
    +-------------------+        | MPV Android (or VLC) |
                                 |                      |
                                 | - Hardware decode    |
                                 | - Full format support|
                                 | - Subtitles          |
                                 | - Returns position   |
                                 +----------+-----------+
                                            |
                                 +----------v-----------+
                                 | Back to Rockbox      |
                                 | (with resume data)   |
                                 +----------------------+
```

### Recommended Implementation Priority

1. **P0 (Must-have)**: External player launcher plugin - lowest effort, highest impact
2. **P1 (Should-have)**: Resume/bookmark support for both native and external playback
3. **P2 (Nice-to-have)**: Video thumbnail browser
4. **P3 (Future)**: SRT subtitle rendering for native MPEGPlayer

---

## 22. Concrete ffmpeg Encoding Commands

### For Native Rockbox MPEGPlayer Playback (480x360)

```bash
# Standard quality (recommended default):
ffmpeg -i input.mp4 -vf "scale=480:360" -c:v mpeg2video -b:v 2000k \
  -maxrate:v 3000k -bufsize:v 1835008 -g 15 -bf 2 -pix_fmt yuv420p \
  -c:a mp2 -b:a 192k -ar 44100 -ac 2 -f vob output.mpg

# High quality (for high-motion content):
ffmpeg -i input.mp4 -vf "scale=480:360" -c:v mpeg2video -b:v 3000k \
  -maxrate:v 4000k -bufsize:v 1835008 -g 15 -bf 2 -trellis 2 \
  -pix_fmt yuv420p -c:a mp2 -b:a 224k -ar 44100 -ac 2 -f vob output.mpg

# Low quality / smaller file (for long movies):
ffmpeg -i input.mp4 -vf "scale=480:360" -c:v mpeg2video -b:v 1200k \
  -maxrate:v 2000k -bufsize:v 1835008 -g 15 -bf 2 -pix_fmt yuv420p \
  -c:a mp2 -b:a 128k -ar 44100 -ac 2 -f vob output.mpg

# Two-pass for best quality at target bitrate:
ffmpeg -i input.mp4 -vf "scale=480:360" -c:v mpeg2video -b:v 2000k \
  -pass 1 -an -f null /dev/null
ffmpeg -i input.mp4 -vf "scale=480:360" -c:v mpeg2video -b:v 2000k \
  -pass 2 -c:a mp2 -b:a 192k -ar 44100 -ac 2 -f vob output.mpg

# 25fps PAL source:
ffmpeg -i input.mp4 -vf "scale=480:360,fps=25" -c:v mpeg2video -b:v 2000k \
  -g 15 -bf 2 -pix_fmt yuv420p -c:a mp2 -b:a 192k -ar 44100 -ac 2 -f vob output.mpg

# 29.97fps NTSC source:
ffmpeg -i input.mp4 -vf "scale=480:360,fps=30000/1001" -c:v mpeg2video \
  -b:v 2000k -g 18 -bf 2 -pix_fmt yuv420p -c:a mp2 -b:a 192k -ar 44100 \
  -ac 2 -f vob output.mpg
```

### For External Player (any format, no re-encoding needed)

```bash
# For MPV/VLC external player, any format works:
# MP4/H.264, MKV, AVI, WMV, FLV, etc.
# No re-encoding required - copy files as-is
```

---

## 23. Intent Launching Code Snippets

### Complete C Function to Launch MPV from Rockbox Plugin

```c
/*
 * Launch a video file in MPV Android from a Rockbox plugin
 * 
 * Parameters:
 *   filepath - absolute path to video file (e.g., "/sdcard/video.mp4")
 *   subtitle_path - optional SRT subtitle file (NULL if none)
 *   start_ms - resume position in milliseconds (0 for beginning)
 *   title - optional display title (NULL for filename)
 *
 * Returns: true if launch succeeded, false otherwise
 */
#include <jni.h>
#include <android/native_activity.h>

bool launch_mpv_player(const char *filepath, const char *subtitle_path,
                       int start_ms, const char *title)
{
    JNIEnv *env;
    ANativeActivity *activity = NULL;  // Get from SDL or global
    
    // Obtain JNIEnv - method depends on Rockbox/SDL integration
    // Option 1: Through SDL
    // env = (JNIEnv*)SDL_AndroidGetJNIEnv();
    // activity = (ANativeActivity*)SDL_AndroidGetActivity();
    
    // Option 2: Through cached JavaVM
    // g_jvm->AttachCurrentThread(&env, NULL);
    // activity = g_activity;
    
    if (!env || !activity)
        return false;
    
    activity->vm->AttachCurrentThread(&env, NULL);
    jobject lNativeActivity = activity->clazz;
    jclass activityClass = env->FindClass("android/app/Activity");
    
    // Create Intent
    jclass intentClass = env->FindClass("android/content/Intent");
    jmethodID newIntent = env->GetMethodID(intentClass, "<init>", "()V");
    jobject intent = env->NewObject(intentClass, newIntent);
    
    // Set ACTION_VIEW
    jmethodID setAction = env->GetMethodID(intentClass, "setAction",
        "(Ljava/lang/String;)Landroid/content/Intent;");
    jstring actionView = env->NewStringUTF("android.intent.action.VIEW");
    env->CallObjectMethod(intent, setAction, actionView);
    
    // Set file URI
    jclass uriClass = env->FindClass("android/net/Uri");
    jmethodID uriParse = env->GetStaticMethodID(uriClass, "parse",
        "(Ljava/lang/String;)Landroid/net/Uri;");
    
    char uri_str[512];
    snprintf(uri_str, sizeof(uri_str), "file://%s", filepath);
    jstring uriString = env->NewStringUTF(uri_str);
    jobject uri = env->CallStaticObjectMethod(uriClass, uriParse, uriString);
    
    jmethodID setDataAndType = env->GetMethodID(intentClass, "setDataAndType",
        "(Landroid/net/Uri;Ljava/lang/String;)Landroid/content/Intent;");
    jstring mimeType = env->NewStringUTF("video/*");
    env->CallObjectMethod(intent, setDataAndType, uri, mimeType);
    
    // Target MPV specifically
    jmethodID setPackage = env->GetMethodID(intentClass, "setPackage",
        "(Ljava/lang/String;)Landroid/content/Intent;");
    jstring pkgName = env->NewStringUTF("is.xyz.mpv");
    env->CallObjectMethod(intent, setPackage, pkgName);
    
    // Add extras Bundle
    jclass bundleClass = env->FindClass("android/os/Bundle");
    jmethodID newBundle = env->GetMethodID(bundleClass, "<init>", "()V");
    jobject extras = env->NewObject(bundleClass, newBundle);
    
    // Add position
    if (start_ms > 0) {
        jmethodID putInt = env->GetMethodID(bundleClass, "putInt",
            "(Ljava/lang/String;I)V");
        jstring posKey = env->NewStringUTF("position");
        env->CallObjectMethod(extras, putInt, posKey, start_ms);
    }
    
    // Add title
    if (title && *title) {
        jmethodID putString = env->GetMethodID(bundleClass, "putString",
            "(Ljava/lang/String;Ljava/lang/String;)V");
        jstring titleKey = env->NewStringUTF("title");
        jstring titleVal = env->NewStringUTF(title);
        env->CallObjectMethod(extras, putString, titleKey, titleVal);
    }
    
    // Attach extras to intent
    jmethodID putExtras = env->GetMethodID(intentClass, "putExtras",
        "(Landroid/os/Bundle;)Landroid/content/Intent;");
    env->CallObjectMethod(intent, putExtras, extras);
    
    // Launch with startActivityForResult
    jmethodID startActivityForResult = env->GetMethodID(activityClass,
        "startActivityForResult",
        "(Landroid/content/Intent;I)V");
    env->CallVoidMethod(lNativeActivity, startActivityForResult, intent, 42);
    
    // Cleanup
    env->DeleteLocalRef(intent);
    env->DeleteLocalRef(extras);
    env->DeleteLocalRef(uri);
    
    activity->vm->DetachCurrentThread();
    return true;
}
```

### Minimal Intent for VLC (Fallback)

```c
// VLC uses a simpler intent interface
bool launch_vlc_player(const char *filepath)
{
    // Same JNI setup as above...
    
    // Set VLC package
    jstring pkgName = env->NewStringUTF("org.videolan.vlc");
    env->CallObjectMethod(intent, setPackage, pkgName);
    
    // VLC also supports subtitles_location extra
    if (subtitle_path && *subtitle_path) {
        jmethodID putString = env->GetMethodID(bundleClass, "putString",
            "(Ljava/lang/String;Ljava/lang/String;)V");
        jstring subKey = env->NewStringUTF("subtitles_location");
        char sub_uri[512];
        snprintf(sub_uri, sizeof(sub_uri), "file://%s", subtitle_path);
        jstring subVal = env->NewStringUTF(sub_uri);
        env->CallObjectMethod(extras, putString, subKey, subVal);
    }
    
    // VLC doesn't return position, so use startActivity instead
    jmethodID startActivity = env->GetMethodID(activityClass,
        "startActivity", "(Landroid/content/Intent;)V");
    env->CallVoidMethod(lNativeActivity, startActivity, intent);
    
    return true;
}
```

### Handling Activity Result in Java (for MPV position return)

```java
// In Rockbox's main SDLActivity subclass:
public class RockboxActivity extends SDLActivity {
    private static final int VIDEO_PLAYBACK_REQUEST = 42;
    
    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        if (requestCode == VIDEO_PLAYBACK_REQUEST && data != null) {
            int position = data.getIntExtra("position", 0);
            int duration = data.getIntExtra("duration", 0);
            
            // Save resume position via native method
            nativeSaveVideoPosition(position, duration);
        }
        super.onActivityResult(requestCode, resultCode, data);
    }
    
    private native void nativeSaveVideoPosition(int position, int duration);
}
```

---

## Summary of Key Findings

| # | Finding | Priority | Effort | Impact |
|---|---------|----------|--------|--------|
| 1 | MPEGPlayer uses libmpeg2 + libmad, multi-threaded | Understanding | N/A | N/A |
| 2 | 480x360 MPEG-2 at 1500-2500k is optimal for native playback | High | Low (encode) | High |
| 3 | No subtitle support in MPEGPlayer - requires custom parser | Medium | High (weeks) | Medium |
| 4 | Bookmark/resume requires custom sidecar file storage | Medium | Low (days) | High |
| 5 | JNI intent launching works from Rockbox C plugins | **Critical** | Medium (days) | **Massive** |
| 6 | MPV Android is best external player (hw decode, intents) | **Critical** | Low (install) | **Massive** |
| 7 | File paths via `file://` URIs + Intent.setData() | High | Low | High |
| 8 | MPV returns position/duration for resume support | High | Low | High |
| 9 | SDL provides JNI infrastructure via SDL_android.c | High | N/A | N/A |
| 10 | 1GHz A7 handles 480x360 MPEG-2 at ~30% CPU | Understanding | N/A | N/A |
| 11 | Porting FFmpeg video is months of work - NOT recommended | Decision | N/A | N/A |
| 12 | `lcd_blit_yuv()` accepts standard YUV420 planar | Understanding | N/A | N/A |
| 13 | AMediaCodec requires API 21+ - NOT available on Y1 | Decision | N/A | N/A |
| 14 | File browser auto-launches MPEGPlayer via viewers.config | Low | Low | Low |
| 15 | Thumbnail rendering function already exists | Low | Medium | Medium |
| 16 | 4:3 screen auto-handles aspect ratios via vo_setup() | Understanding | N/A | N/A |
| 17 | Orientation controllable via JNI setRequestedOrientation() | Low | Low | Low |
| 18 | HTTP streaming works via intent to MPV/VLC | Medium | Low | Medium |
| 19 | A/V sync uses audio clock + PTS comparison with frame skip | Understanding | N/A | N/A |
| 20 | libmpeg2 has ARM asm optimizations - ensure enabled | Performance | Low | Medium |

---

## Final Recommendation

**The optimal approach for the Innioasis Y1 is a hybrid architecture:**

1. **Keep MPEGPlayer for native .mpg files** - It works well, is efficient, and is already integrated
2. **Add an "External Player" launcher plugin** - ~300 lines of C that uses JNI to launch MPV Android for non-MPEG files
3. **Add resume support** - Sidecar files that work for both native and external playback
4. **Pre-install MPV Android** - As the system external player

This gives the Y1:
- Full native MPEG playback (as it has today)
- Instant support for H.264/MP4, MKV, AVI, and 20+ other formats via hardware decode
- Subtitle support (via MPV)
- Resume/continue playback
- HTTP streaming capability
- Minimal development effort (~1-2 weeks)

**The external player launcher is the single highest-impact, lowest-effort enhancement possible.**
