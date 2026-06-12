# Rockbox Plugin API Reference

## Overview

Rockbox plugins interact with the firmware through a single `rb->` pointer to `struct plugin_api`. This pointer is passed to the plugin's `plugin_start()` entry point and provides access to approximately 300 functions across all subsystems.

## Key API Categories

### LCD (`rb->lcd_*`)
- `rb->lcd_clear_display()` — Clear the screen
- `rb->lcd_putsxy(x, y, str)` — Draw text at coordinates
- `rb->lcd_update()` — Flush framebuffer to display
- `rb->lcd_getstringsize(str, &w, &h)` — Measure text dimensions
- `rb->lcd_bitmap(bitmap, x, y, w, h)` — Draw a bitmap

The Y1 uses a 480×360 LCD. All drawing coordinates must stay within these bounds.

### Audio (`rb->pcm_*`, `rb->audio_*`)
- `rb->pcm_play_data()` — Queue PCM data for playback
- `rb->audio_play(track)` — Start playing a track from the database
- `rb->audio_stop()` — Stop playback
- `rb->audio_status()` — Get current playback state

### File I/O (`rb->open`, `rb->read`, etc.)
- `rb->open(path, flags)` — Open a file (returns fd)
- `rb->read(fd, buf, count)` — Read bytes
- `rb->write(fd, buf, count)` — Write bytes
- `rb->close(fd)` — Close file descriptor
- `rb->lseek(fd, offset, whence)` — Seek within file

Paths on the Y1 typically start with `/sdcard/` for user data and `/.rockbox/` for firmware files.

### Input (`rb->button_*`)
- `rb->button_get(bool block)` — Poll or wait for button state
- `rb->button_status()` — Get current button mask without waiting

Common Y1 button masks:
- `BUTTON_SCROLL_FWD` / `BUTTON_SCROLL_BACK` — Wheel rotation
- `BUTTON_CENTER` — Center click
- `BUTTON_MENU` — Menu/back button
- `BUTTON_PLAY` — Play/pause button

### Other Categories
- **Memory**: `rb->malloc()`, `rb->free()`, `rb->memset()`
- **Time**: `rb->current_tick`, `rb->sleep(ticks)`
- **Strings**: `rb->snprintf()`, `rb->strlen()`, `rb->strcmp()`
- **Splash/UI**: `rb->splash(timeout, true, "msg")`, `rb->splashf()`
- **Database**: `rb->tagcache_get_random()`, `rb->tagcache_get_artist()`

## Plugin Entry Point

Every plugin must define:

```c
enum plugin_status plugin_start(const void *param) {
    rb = param;  // Store the API pointer
    // ... plugin logic ...
    return PLUGIN_OK;
}
```

Return values:
- `PLUGIN_OK` — Normal exit
- `PLUGIN_USB_CONNECTED` — Exit because USB was connected
- `PLUGIN_ERROR` — Fatal error

## Further Reading

See the Rockbox source tree (`apps/plugin.h`) for the complete `struct plugin_api` definition.
