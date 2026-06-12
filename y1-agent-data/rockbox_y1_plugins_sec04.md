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
