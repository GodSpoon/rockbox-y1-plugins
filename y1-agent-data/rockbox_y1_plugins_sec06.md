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
