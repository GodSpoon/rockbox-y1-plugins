## 5. Gaming: Emulators & Original Games

The Innioasis Y1 ships with a 1 GHz dual-core Cortex-A7 and 256 MB of RAM — specifications that dwarf every historically "supported" Rockbox target. An iPod Video 5G, which runs Doom and Quake acceptably, packs a PP5021C at 80 MHz with 64 MB of RAM [^167^]. The Y1 offers roughly twelve times the clock speed and four times the memory. That performance surplus transforms the device from "music player that happens to run games" into a credible pocket retro-gaming handheld. This chapter maps the existing emulator ecosystem, identifies the single highest-impact project for the platform, and outlines a design vocabulary for original games that treat the click wheel as a first-class input device rather than a cursor workaround.

---

### 5.1 Existing Rockbox Emulators

Rockbox ships with six emulators and four SDL-based first-person shooter ports. On the Y1, every one of them should run at full speed without frameskip. The work required is mostly build-system plumbing and keymap definitions, not optimization.

#### 5.1.1 Rockboy (GB/GBC)

Rockboy is Rockbox's Game Boy and Game Boy Color emulator, based on the Gnuboy core. It is the most mature emulator in the ecosystem, with roughly 260 KB of C source spread across more than forty files in `apps/plugins/rockboy/` [^110^]. The feature set is extensive: 50 save-state slots (stored as `.rbs` files in `/.rockbox/rockboy/`), 17 color palettes, configurable frameskip from 0 to 20, three scaling modes, per-target key remapping for over 25 hardware platforms, and full SRAM / battery-save support [^78^] [^115^].

The source tree is well organized. `rockboy.c` (19 KB) holds the plugin entry point and keymap definitions; `cpu.c` / `cpucore.h` (43 KB combined) implement the GBZ80 CPU core; `lcd.c` / `lcdc.c` (27 KB) handle LCD and GPU rendering; `sound.c` (18 KB) emulates the four Game Boy APU channels plus digital samples; and `dynarec.c` (54 KB) contains an experimental dynamic recompilation framework that is not yet functional [^110^]. Audio output flows through `rbsound.c`, which feeds the Rockbox PCM API via `rb->pcm_play_data()`. Save-state serialization lives in `save.c`, which writes the full CPU register set, all RAM banks, LCD state, timer state, sound state, and MBC banking registers to a flat binary file with a 20-byte user description header [^115^].

On the Y1, Rockboy should build as a standard `.rock` plugin — not as an `.ovl` overlay — because the 256 MB RAM eliminates the memory pressure that forces low-memory targets to load plugins into the audio buffer at runtime [^160^]. The only Y1-specific work needed is a new `#ifdef CONFIG_KEYPAD` block in `rockboy.c` mapping the wheel to D-pad directions and the center / menu buttons to A, B, Start, and Select.

#### 5.1.2 ZXBox (ZX Spectrum)

ZXBox emulates the 48K ZX Spectrum and is based on the Spectemu core. It resides in `apps/plugins/zxbox/` with roughly 300 KB of source across 60+ files [^10^]. The Z80 CPU core alone (`z80_*.c/h`) accounts for about 80 KB. Additional components include screen rendering at the Spectrum's native 256×192 (`spscr.c`), beeper and AY-3-8912 sound emulation (`spsound.c`), TAP/TZX tape file loading (`sptape.c`), and SNA/Z80 snapshot save/load (`snapshot.c`).

The Spectrum's 256×192 resolution maps to the Y1's 480×360 screen at an exact 1.875x scale factor in both axes — a near-integer ratio that produces sharp scaling with no aspect distortion [^10^]. ZXBox uses a standard `zxbox.make` build file and a `SOURCES` list; adding the Y1 target is a matter of confirming the target plugin list includes it and adding a keymap entry in `keymaps.h`.

#### 5.1.3 Pacbox (Pac-Man)

Pacbox is a single-game arcade emulator based on PIE (Pacman Instructional Emulator) v1.11 by Alessandro Scotti, ported to Rockbox by Dave Chapman in March 2006 [^217^]. It emulates the Z80-based Pac-Man arcade hardware and requires the specific Pac-Man ROM set it was designed for — it cannot be expanded to other arcade ROMs [^217^]. The source in `apps/plugins/pacbox/` totals about 240 KB, dominated by `z80.c` at 171 KB. Pacbox also includes ARM assembly optimizations (`pacbox_arm.S`, 4 KB) that help on slower targets. On the Y1, these assembly paths are unnecessary but harmless. The emulated screen is 224×288 (portrait orientation), which Rockbox can rotate via the SDL runtime.

#### 5.1.4 SDL Ports: Doom, Quake, Duke Nukem 3D, Wolfenstein 3D

Franklin Wei ported SDL 1.2.15 to Rockbox as a static library, enabling four major first-person shooter ports with minimal source changes [^163^]. The SDL runtime lives in `apps/plugins/sdl/` and provides software-rendered video, Rockbox PCM audio, threading, and input abstraction. Each game is statically linked with its own copy of SDL — inefficient but simplifying [^163^].

| Emulator / Game | System | Base Code | Status on Y1 | Scaling to 480×360 |
|----------------|--------|-----------|--------------|-------------------|
| Rockboy | Game Boy / GBC | Gnuboy | Working — needs Y1 keymap [^110^] | 160×144 → 3.0x / 2.5x (crop 16 px) |
| ZXBox | ZX Spectrum 48K | Spectemu | Working — needs Y1 keymap [^10^] | 256×192 → 1.875x (perfect fill) |
| Pacbox | Pac-Man arcade | PIE v1.11 | Working — needs Y1 keymap [^217^] | 224×288 → rotated, 2.14x / 1.25x |
| InfoNES | NES / Famicom | InfoNES | **Incomplete** — 2–3 week finish [^71^] | 256×240 → 1.875x / 1.5x |
| Doom | PC (PrBoom) | Native plugin | Working | Native 320×200, SDL-scaled |
| Duke Nukem 3D | PC (EDuke32) | SDL runtime | Working, merged Dec 2017 [^163^] | Engine-native scaling |
| Quake | PC (id Tech 1) | SDL runtime | Working, ARM asm sound mix [^167^] | Engine-native scaling |
| Wolfenstein 3D | PC (Wolf4SDL) | SDL runtime | Working, merged Jul 2019 [^163^] | Engine-native scaling |

The Quake port deserves special mention. Franklin Wei hand-wrote ARM assembly for the sound mixing loop after discovering that GCC was not optimizing the C routine, yielding approximately 60% speed improvement [^167^]. He also chased a race condition triggered only when gibbing a zombie at 44.1 kHz sample rate and wrestled with ARM alignment traps [^112^]. The Y1's faster CPU renders these optimizations less critical for performance, but they remain necessary for correctness. The table above makes clear that every emulator in the Rockbox ecosystem should run at full speed on the Y1; the only blocking work is keymap definitions for the new target and, in the case of InfoNES, completing an abandoned port.

SDL games use six universal button definitions from `apps/plugins/lib/keymaps.h`: Up, Down, Left, Right, Fire, and Menu [^163^]. The Y1's wheel maps naturally to Up/Down, with center as Fire and Menu/Back as Menu — sufficient for Doom and Quake's control schemes.

---

### 5.2 The InfoNES Opportunity: Completing the NES Emulator

Of all emulator projects available to the Y1, completing the incomplete InfoNES port offers the highest impact-to-effort ratio. The upstream InfoNES core is mature, the Rockbox-specific scaffolding exists but is unfinished, and the deliverable unlocks a library of over 700 games.

#### 5.2.1 Current State of the Port

InfoNES is a NES/Famicom emulator originally written by Jay Kumogata. A Rockbox port was started by Nathaniel (pcwizzy37) in 2016, targeting the iPod nano 2G, and remains the only NES emulator effort for Rockbox [^71^] [^80^]. The port repository at `github.com/pcwizzy37/infones-rockbox` contains six commits and is licensed under GPLv2 [^21^].

The Rockbox-specific platform code lives in `InfoNES_System_Rockbox.c` (980 lines, ~24 KB) and handles plugin entry, ROM loading, LCD RGB565 rendering, input (iPod nano 2G keymap only), basic audio output via a simple wave buffer, run-length-encoded SRAM save/load (`.srm` files), and a minimal menu system for video mode, frameskip, and sound toggle [^21^]. The upstream emulation core (`InfoNES.c`, `K6502.c`) and the mapper library (`mapper/` directory with 150+ mappers) are complete and unmodified.

What is missing for the Y1:

1. **Y1 keymap** — only the iPod nano 2G button layout exists
2. **Screen scaling** — the port renders at 1x without scaling; NES at 256×240 needs scaling to 480×360
3. **Save states** — SRAM save/load works, but true freeze-state serialization does not
4. **Build integration** — no `infones.make` or `SOURCES` file for the Rockbox build system
5. **Audio improvements** — the current implementation uses a basic `BYTE final_wave[2048*2]` buffer rather than proper Rockbox PCM integration [^21^]

#### 5.2.2 Upstream InfoNES Capabilities

The upstream InfoNES core is feature-complete and has been ported to dozens of platforms including PSP, iPhone, Android, STM32, and Raspberry Pi [^71^]. Its coverage is comprehensive:

| Component | Coverage |
|-----------|----------|
| CPU | Full MOS Technology 6502 (all opcodes, IRQ/NMI, partial undocumented instructions) |
| PPU | Full (8×8 and 8×16 sprites, priority, scrolling, all mirroring modes) |
| APU | Complete (2 square-wave channels, triangle, noise, DPCM) |
| Mappers | 150+ including MMC1 through MMC5 |
| ROM format | iNES (`.nes`) |
| Save RAM | Yes, via mapper-supported battery-backed SRAM |

With 150+ mappers including MMC1-5, InfoNES achieves compatibility with virtually the entire NES library. The only significant omissions are a handful of late-era games that used custom coprocessors (Famicom Disk System titles, Castlevania III's VRC6, and a few MMC6 variants).

#### 5.2.3 Implementation Plan

Completing the port is an estimated 2–3 week project for a developer comfortable with embedded C. The tasks decompose as follows:

**Week 1: Build system and keymap**

Create `apps/plugins/infones/infones.make` following the pattern from `rockboy.make`. The `SOURCES` file lists `InfoNES.c`, `K6502.c`, `InfoNES_System_Rockbox.c`, and all mapper files. Add the emulator to the Y1 target's `.plugins` file so it appears in the plugin menu.

Add a Y1 keymap section to `InfoNES_System_Rockbox.c`. The Y1 wheel should map to the NES D-pad using the same 8-sector approach Rockboy uses on iPod targets: divide the 96-position wheel into eight 12-position sectors, each mapping to a different NES input [^78^]. Center short-press maps to the NES A button; center long-press to B. Menu button maps to Start; Back button to Select. This provides all eight NES inputs from a wheel-plus-two-button layout.

```c
/* 8-sector wheel mapping for Y1 — adapted from Rockboy's iPod mapping */
static int wheelmap[8] = {
    NES_UP,     /* Top          */
    NES_A,      /* Top-right    */
    NES_RIGHT,  /* Right        */
    NES_START,  /* Bottom-right */
    NES_DOWN,   /* Bottom       */
    NES_SELECT, /* Bottom-left  */
    NES_LEFT,   /* Left         */
    NES_B       /* Top-left     */
};
```

**Week 2: Scaling and rendering**

The NES outputs 256×240. The Y1 displays 480×360. The scale factors are 1.875x horizontal and 1.5x vertical — non-uniform, but close enough that nearest-neighbor scaling produces acceptable results. Implement a simple scaling blit in `InfoNES_System_Rockbox.c` that reads the 256×240 RGB565 framebuffer and writes a 480×360 version to the Y1 LCD using `rb->lcd_bitmap()`.

A lightweight approach: precompute a lookup table mapping each Y1 output X coordinate (0–479) to a source NES X coordinate (0–255) and each Y1 Y coordinate (0–359) to a source NES Y coordinate (0–239). This avoids per-pixel multiply operations in the blit loop:

```c
static int scale_x[480];
static int scale_y[360];

static void init_scale_tables(void) {
    for (int x = 0; x < 480; x++) scale_x[x] = (x * 256) / 480;
    for (int y = 0; y < 360; y++) scale_y[y] = (y * 240) / 360;
}

static void blit_scaled(void) {
    for (int y = 0; y < 360; y++) {
        int sy = scale_y[y];
        for (int x = 0; x < 480; x++) {
            int sx = scale_x[x];
            y1_framebuffer[y * 480 + x] = nes_framebuffer[sy * 256 + sx];
        }
    }
    rb->lcd_bitmap(y1_framebuffer, 0, 0, 480, 360);
}
```

This costs ~172,800 pixel copies per frame. At 60 FPS that is ~10.4 MB/s of memory traffic — trivial for a 1 GHz A7.

**Week 3: Save states and polish**

Implement true save-state serialization following Rockboy's `.rbs` convention: a 20-byte description header followed by the raw emulator state. The state to capture includes the 6502 register file (A, X, Y, SP, PC, P, status flags), all 2 KB of NES work RAM, all 2 KB of PPU VRAM, the full PPU state (scanline, dot, scroll registers, latch state), the APU state (all five channel registers, length counters, envelopes), and the active mapper's internal registers. Store files in `/.rockbox/infones/<romname>-<slot>.rbs`. Wire up the menu system from `InfoNES_System_Rockbox.c` to expose save/load slots.

Replace the simple wave buffer with proper Rockbox PCM integration: allocate a ring buffer, fill it from the InfoNES pAPU emulation, and feed it to `rb->pcm_play_data()` at the NES native sample rate (approximately 44.1 kHz after resampling).

#### 5.2.4 Performance Projection

The NES CPU is a 1.79 MHz (NTSC) MOS 6502. The Y1's Cortex-A7 runs at 1 GHz. Even accounting for emulation overhead — the PPU runs at 5.37 MHz, the APU generates samples, and mappers may add CPU-side bookkeeping — the host CPU is approximately 500 times faster than the emulated system. This is not a borderline case; it is a guaranteed full-speed scenario. No frameskip is needed. No dynamic recompilation is needed. No assembly optimizations are needed. The entire emulation loop, including the scaling blit, should consume well under 10% of a single A7 core.

For comparison, the weakest Rockbox target that runs Rockboy is the iPod Video 5G at 80 MHz, and even that manages playable (if frameskip-heavy) Game Boy emulation [^78^]. The Y1 is an order of magnitude faster. InfoNES at full speed with audio, scaling, and save states is not an aspiration — it is an expectation.

---

### 5.3 Wheel-Based Original Games

Emulators deliver back-catalog value. Original games, designed specifically for the click wheel's continuous rotation, deliver experiences that no touchscreen device can replicate. Pocket Gamer's review of Vortex observed that the game "wouldn't work as well on any device other than the iPod" because the circular paddle layout was tailor-made for the scroll wheel [^95^]. That hardware-software synergy is the design target for this section.

#### 5.3.1 Why iPod Games Cannot Be Ported

All 54 iTunes Store click wheel games are closed-source, DRM-protected `.ipg` binaries that require Apple's proprietary RetailOS firmware to execute [^94^] [^166^]. No software development kit was ever publicly released; developers worked with locked-down build environments inside Apple [^169^]. The iPod's `eApps` embedded-application system uses a proprietary binary format loaded at fixed memory addresses with symbol tables based on numeric IDs rather than strings, making static analysis extremely difficult [^169^].

Community preservation efforts have succeeded in archiving the `.ipg` files — the iPod Click Wheel Games Preservation Project, led by Olsro, has preserved all 54 titles [^94^] — but the binaries remain encrypted and un-executable outside RetailOS. A work-in-progress iPod emulator called `clicky` (by daniel5151) is attempting to run RetailOS, but it is explicitly described as not ready for general use and is focused on hardware emulation, not Rockbox porting [^168^]. No source code has leaked. No toolchain has surfaced. The games are irretrievable for practical purposes.

What Rockbox can do is build new games that capture the same spirit — games designed from the ground up for circular, rotational input.

#### 5.3.2 Vortex Revival: Circular Breakout

Vortex was Apple's bundled Breakout/Arkanoid clone for iPod. Bricks arranged in concentric circles inside a cylindrical "vortex" revolve around a center point; the player rotates a paddle around the outer rim using the click wheel. IGN awarded it 7.5/10 and called it "pleasantly organic" [^99^]. The ball moved slower approaching the brick cluster and faster moving away, creating a reverse-gravity effect, and paddle speed at contact influenced ball trajectory [^72^]. Nine power-ups — multi-ball, sticky paddle, guns, stretch/shrink, and others — added strategic depth.

A Rockbox-native Vortex Revival would recreate this experience from scratch. The architecture is straightforward: fixed-point math (Q8.8 format) for ball physics and collision, pre-rendered brick bitmaps compiled into the plugin binary, and wheel-delta accumulation to track paddle angle from 0 to 360 degrees. The Y1's mechanical wheel detents (approximately 18–20 per rotation on the ALPS EC11-style encoder) provide tactile feedback that the original iPod's capacitive wheel lacked — each detent is a discrete angular step that helps with precise paddle positioning [^95^].

The core game loop runs at 25 FPS, which is sufficient for a physics-light arcade game and conserves battery. Collision detection is angle-based: convert ball and paddle positions to polar coordinates around the center, and check whether the ball's angle falls within the paddle's angular span when the ball reaches the outer radius. Power-up spawning, level progression with more brick layers and faster rotation, and a high-score table (using `lib/highscore.h`) round out the feature set. Estimated development time: 2–3 weeks.

#### 5.3.3 Music Quiz: Database Integration

Music Quiz was a built-in iPod firmware game that played a 10-second clip from a random track in the user's library and presented five multiple-choice answers for the song title or artist [^105^]. The wheel scrolled through choices; the center button confirmed. A Rockbox version leverages the `tagcache` database API directly.

The implementation uses `tagcache_search()` to query the music database, `tagcache_get_next()` to iterate random tracks, and `get_metadata()` to extract title and artist strings. The game plays a clip via `audio_play()` and `audio_pause()` / `audio_resume()` for the 10-second preview window. The wheel scrolls through answer choices (mapped via `PLA_UP` / `PLA_DOWN` through the PluginLib Actions system), and the center button submits. `lib/highscore.h` tracks streaks and best times. Because it builds on Rockbox's existing database and playback infrastructure, this is a 1–2 week project with high payoff for music-heavy users.

#### 5.3.4 Wheel Racer: Top-Down Steering

A Pole Position-style top-down racer where the wheel controls steering angle. The car sprite rotates based on accumulated wheel deltas, and the track scrolls vertically to simulate forward motion. Simple boundary collision keeps the car on the road; progressive difficulty increases speed and track curvature.

The control scheme maps naturally: wheel rotation accumulates steering angle (absolute mode, not velocity mode — the wheel position directly determines car heading), center button accelerates, and menu button pauses. Fixed-point trig tables (precomputed sine/cosine for 256 angles) avoid floating-point math on a target without hardware FPU. The rendering loop uses `rb->lcd_bitmap_part()` for the track tiles and `rb->lcd_fillrect()` for the car sprite. Estimated development time: 2 weeks.

#### 5.3.5 Snake Wheel: Classic with a Twist

Rockbox already includes a Snake implementation (`apps/plugins/snake.c`) that uses D-pad input. Adapting it for wheel control requires roughly 3–5 days of work: replace the four-direction button handling with relative turning (wheel clockwise = turn right, counterclockwise = turn left), add velocity-sensitive turn rate (faster wheel rotation = sharper turn), and tune the tick-based movement loop for the new input model. The existing `lib/highscore.h` integration and settings persistence via `lib/configfile.h` carry over unchanged.

The wheel input model is actually more expressive than D-pad for Snake. With discrete buttons, the player can only turn 90 degrees left or right per input. With a wheel, the player can gauge turn tightness by how far they rotate — enabling diagonal-like movement patterns that are impossible with four-way input. On a grid-based game this is a subtle but meaningful gameplay improvement.

#### 5.3.6 Beat-Matching Rhythm Game

A rhythm game that uses real-time PCM audio analysis to detect beats. Notes fall from the top of the screen toward lanes at the bottom; the player rotates the wheel to align a highlight with the correct lane and taps the center button on the beat. Beat detection uses a simple energy-threshold algorithm: monitor the audio energy in the bass frequency range (60–130 Hz), maintain a running average over a history window, and trigger a beat event when current energy exceeds the average by a configurable threshold (typically 150%).

This is the most technically ambitious original game in this section. The `dsp_configure()` API provides access to audio spectrum data, and `mixer_channel_play_data()` allows pre-generating sound effects as raw PCM. The game requires careful synchronization between the audio beat-detection thread and the display frame loop — the rhythm genre is unforgiving of input lag. Target 30 FPS minimum with sub-frame audio latency. Estimated development time: 3–4 weeks.

The following table summarizes the five original game concepts:

| Game Concept | Difficulty | Fun Factor | Wheel Usage | Est. Dev Time | Leverages Existing Code |
|-------------|-----------|-----------|-------------|---------------|------------------------|
| Vortex Revival (circular Breakout) | Medium | Very High | 360° paddle rotation | 2–3 weeks | No (green-field) |
| Music Quiz (database trivia) | Low-Medium | High | Menu scroll + select | 1–2 weeks | tagcache API, highscore lib |
| Wheel Racer (top-down steering) | Medium | Medium-High | Steering angle | ~2 weeks | No (green-field) |
| Snake Wheel (relative turning) | Low | Medium-High | Relative turn direction | 3–5 days | snake.c base |
| Rhythm Game (beat matching) | High | High | Lane selection | 3–4 weeks | PCM analysis, mixer API |

Two of these — Vortex Revival and InfoNES completion — should be treated as the flagship gaming projects for the Y1. Vortex Revival demonstrates that the click wheel is not a handicap but a design asset, producing a game experience that touchscreens cannot replicate. InfoNES delivers a library of 700+ games, instantly making the Y1 one of the most capable retro gaming devices under $50. Together, they address both breadth (emulator back-catalog) and depth (wheel-native original design) of the platform's gaming potential.

The implementation path for all original games follows the same plugin skeleton: `plugin_start()` entry point, `pluginlib_getaction()` for input, `rb->lcd_*()` functions for rendering, `rb->sleep(HZ / TARGET_FPS)` for frame timing, and `rb->default_event_handler()` for USB connection handling. The Y1's 128 MB plugin buffer (allocated in the Y1 fork, up from 8 MB on standard targets) gives ample headroom for pre-rendered bitmap assets, sound effect buffers, and game state. With the plugin compilation pipeline fixed (see the platform foundations discussion in earlier chapters), these games compile to `.rock` files and load at runtime from `/.rockbox/rocks/games/` just like any existing plugin.

The full emulator ecosystem on Rockbox, combined with even a few well-designed wheel-native originals, transforms the Y1 from a music player with a games menu into a serious handheld gaming device. The hardware is capable. The software infrastructure exists. The only remaining work is writing the code.
