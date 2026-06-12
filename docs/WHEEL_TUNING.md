# Y1 Wheel Sensitivity Tuning Documentation

## Overview

The Innioasis Y1 uses a physical jog wheel for navigation. The stock Rockbox firmware has conservative wheel parameters that can feel sluggish. This tuning system provides runtime-configurable wheel sensitivity with three presets.

## Parameters

| Parameter | Range | Default | Description |
|-----------|-------|---------|-------------|
| `Wheel Sensitivity` | 1-10 | 2 | Lower = more responsive (fewer ticks per detent) |
| `Fast Off Timeout` | 50-500ms | 150 | Time before wheel "fast mode" deactivates |
| `Acceleration` | 1-5 | 3 | Multiplier applied at high scroll velocities |
| `Haptic Intensity` | 0-100 | 70 | Strength of vibration feedback per detent |
| `Inertial Scroll` | on/off | on | Momentum scrolling after wheel release |

## Preset Values

| Parameter | Stock | Conservative | Aggressive | Description |
|-----------|-------|-------------|------------|-------------|
| `WHEEL_SENSITIVITY` | 4 | 3 | 1 | Lower = more responsive |
| `WHEEL_FAST_OFF_TIMEOUT` | 250ms | 200ms | 100ms | Shorter = faster repeat |
| EMA alpha | 15/16 | 7/8 | 3/4 | Lower alpha = more smoothing |
| Acceleration curve | linear | v^2 | v^3 | Higher = faster at high speed |
| Inertial scroll | off | on (90%) | on (95%) | Momentum after release |

### Conservative Preset
- Best for: users who accidentally skip tracks, precise menu navigation
- Characteristics: more smoothing, slower acceleration, stronger haptic feedback
- Use case: audiobooks, long playlists, browsing large menus

### Default Preset
- Best for: general daily use
- Characteristics: balanced responsiveness with moderate smoothing
- Use case: mixed music browsing and playback

### Aggressive Preset
- Best for: power users, fast scrolling through large libraries
- Characteristics: minimal smoothing, high acceleration, lighter haptic
- Use case: 1000+ track libraries, quick navigation

## Files

| File | Purpose |
|------|---------|
| `patches/001-wheel-sensitivity.patch` | Firmware patch for `button-android.c` |
| `patches/wheel-settings-menu.c` | Runtime tuning UI (Rockbox settings menu) |
| `scripts/wheel/tune-default.sh` | Apply default preset via ADB |
| `scripts/wheel/tune-conservative.sh` | Apply conservative preset via ADB |
| `scripts/wheel/tune-aggressive.sh` | Apply aggressive preset via ADB |

## Applying a Preset

```bash
# Connect Y1 via USB, enable ADB, then run:
./scripts/wheel/tune-default.sh
# or
./scripts/wheel/tune-conservative.sh
# or
./scripts/wheel/tune-aggressive.sh
```

The configuration is written to `/sdcard/.rockbox/wheel.cfg` and takes effect on next Rockbox startup.

## Technical Details

The firmware patch modifies `handle_dpad_event()` in `button-android.c` to:

1. **Convert tick delta to milliseconds** using `TICKS_MS()` for consistent timing
2. **Compute scroll velocity** as clicks-per-second (1000/delta)
3. **Apply exponential moving average (EMA) filter** to smooth velocity readings
4. **Gate acceleration by sensitivity threshold** — higher velocity = higher step multiplier
5. **Trigger haptic feedback** per detent via `android_haptic_tick()`

The runtime UI (`wheel-settings-menu.c`) uses Rockbox's `configfile` API to read/write `/.rockbox/wheel.cfg`, making settings persistent across reboots.
