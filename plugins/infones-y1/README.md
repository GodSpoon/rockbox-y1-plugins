# InfoNES Y1 Port

Nintendo Entertainment System (NES) emulator for Rockbox Y1.

## Current State

Port started by Nathaniel. Core runs but missing:
- Y1 keymap (wheel -> D-pad mapping) [DONE]
- Screen scaling (256x240 -> 480x360)
- Save states
- Build system integration

## Controls

| Y1 Input | NES Button |
|----------|-----------|
| Scroll Forward | D-Pad Right |
| Scroll Back | D-Pad Left |
| Scroll + Center | D-Pad Up/Down |
| Center | A Button |
| Menu | B Button |
| Long-press Center | START |
| Play | SELECT |

## Implementation Plan

1. Week 1: Keymap + Input [DONE]
2. Week 2: Video scaling (1.875x nearest-neighbor)
3. Week 3: Save states + audio integration
4. Week 4: ROM browser, polish, build integration

## Building

```bash
cd apps/plugins/infones-y1
make
```
