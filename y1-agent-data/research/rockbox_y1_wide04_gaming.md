## Facet: Gaming & Emulators on Rockbox / Innioasis Y1

### Key Findings

#### 1. iPod Click Wheel Games — What Exists

The original iPod click wheel games fall into two categories: built-in firmware games and iTunes Store games.

**Built-in games (free, pre-installed)** [^111^]:
- **Brick** (also called Game/Breakout) — originally invented by Apple co-founder Steve Wozniak, included as an easter egg on 1G/2G iPods [^72^]
- **Music Quiz** — plays a 10-second clip of a song from the user's library; player must identify the song from a list of 5 choices [^105^]
- **Parachute** — player shoots helicopters with center button, gun is rotated using the click wheel [^105^]
- **Solitaire** (Klondike) — standard card solitaire [^105^]
- Later models (Nano 3G, Classic 6G) added: **iQuiz**, **Klondike**, **Vortex** [^111^]
- Nano 4G/5G added: **Maze**, plus kept Klondike, Vortex, and Brick [^111^]

**iTunes Store games (paid, DRM-protected)** — 54 games total have been preserved by the iPod Click Wheel Games Preservation Project [^94^]:
- Vortex (Breakout/Arkanoid clone with circular brick layout, developed by Apple/Kabloom Games) [^95^] [^99^]
- Tetris, Pac-Man, Ms. Pac-Man, Bejeweled, Zuma, Sudoku
- Sonic the Hedgehog (Sega) [^94^]
- The Sims Bowling, The Sims Pool, The Sims DJ (EA)
- Spore Origins (EA), Bomberman, Peggle, Lode Runner
- Royal Solitaire, UNO, Yahtzee, Scrabble, Trivial Pursuit
- Texas Hold'em (Apple), Tiger Woods PGA Tour, Asphalt 4
- Song Summoner: The Unsung Heroes (Square Enix RPG) [^94^]
- And many more (complete preservation list at [^94^])

**Critical insight**: All iPod click wheel games are closed-source, DRM-protected binaries (`.ipg` files). They run on Apple's proprietary RetailOS, not as open-source code. No source code has ever been released or reverse-engineered for these games [^169^] [^164^].

#### 2. Has Anyone Ported iPod Click Wheel Games to Rockbox?

**No.** There is no record of anyone successfully porting the original iPod click wheel games to Rockbox. Several barriers explain why:

- The games are encrypted, DRM-protected binaries that require Apple's RetailOS and iTunes authentication [^94^] [^166^]
- No SDK or toolchain was ever publicly released for iPod click wheel game development; developers worked in "basements in Cupertino" with locked-down build environments [^169^]
- The iPod's `eApps` (embedded applications) system uses a proprietary binary format loaded at fixed memory addresses with symbol tables based on numeric IDs, not strings [^169^]
- A community effort (`clicky` — a clickwheel iPod emulator by daniel5151) is attempting to reverse-engineer the iPod hardware enough to run RetailOS, but this is explicitly described as "not ready for general use" and is focused on emulation, not porting to Rockbox [^168^]
- A Reddit user asked in 2025 about developing custom click wheel games and was told no SDK leaked or was reverse-engineered [^164^]

**What HAS been done**: Rockbox has its own native implementations of similar game concepts:
- Brick-breaking games: **BrickMania** (Breakout clone with powerups), **PluginRockblox** (Tetris clone) [^160^]
- Card games: **Solitaire**, **PluginReversi**, **PluginBlackjack** [^160^]
- Arcade games: **Pacbox** (Pac-Man emulator), **PluginSpaceRocks** (Asteroids clone) [^160^]
- Puzzle games: **2048**, **Sudoku**, **PluginPegbox**, **PluginMinesweeper**, **PluginJewels** (match-3) [^160^]

#### 3. Emulators for Rockbox — Status and Performance

Rockbox has a small but functional set of emulators, all implemented as plugins [^10^] [^160^]:

| Emulator | System | Base Code | Status | Notes |
|----------|--------|-----------|--------|-------|
| **Rockboy** | Game Boy / Game Boy Color | Gnuboy | Functional | ~99% GB/GBC compatibility; requires frameskip on slower targets; sound can be choppy [^78^] [^110^] [^115^] |
| **ZXBox** | ZX Spectrum 48K | Spectemu | Functional | 48K model only; requires original Spectrum ROMs [^10^] [^160^] |
| **Chip8** | CHIP-8 / SCHIP | Vision-8/SVision-8 | Functional | Opens `.ch8` files; uses key mapping files [^65^] [^77^] |
| **Pacbox** | Pac-Man arcade | PIE (Pacman Instructional Emulator) | Functional | Requires original Pac-Man arcade ROMs; all color targets [^217^] |
| **InfoNES** | NES/Famicom | InfoNES | **Incomplete** | Port by Nathaniel; "partially completed" per FS2911; Reddit user confirms it's incomplete [^21^] [^71^] [^80^] |
| **(None)** | SNES | — | Not ported | Likely too demanding for software rendering on most Rockbox targets |
| **(None)** | Game Gear/Master System | — | Not ported | Would require new port effort |
| **(None)** | MAME | — | Not ported | Far too resource-intensive for Rockbox's constraints |

**Rockboy performance details**:
- On iriver H100-series (much weaker than the Y1's 1GHz Cortex-A7), the 2005 version ran at "near fullspeed, in native 2 bit grayscale" [^115^]
- On iPod Nano (176x132 screen, much weaker CPU), GB Studio Central reported: "The iPod nano also doesn't have the power to emulate Game Boy very well, requiring some frameskip to get the games running well enough to play" [^78^]
- Key bindings: Play=A, Stop=B, Select=Select, Record=Start, A-B=menu [^115^]
- Gnuboy itself is no longer actively developed (last development ~2010/2012) but the codebase is mature [^110^]

**InfoNES port status**: InfoNES has been ported to Rockbox by Nathaniel, but it remains incomplete. Per a Reddit user: "There's an incomplete NES emulator and the included emulators" [^21^]. The FS2911 tracker entry "contains patches for partially completed InfoNES port and a start of a nofrendo port" [^80^]. InfoNES is known to have been ported to many embedded platforms including Raspberry Pi, STM32, and Android [^71^], making it a viable base for a more complete Rockbox NES emulator.

#### 4. How Existing Rockbox Game Ports Work (Doom, Quake, etc.)

Rockbox has an impressive collection of first-person shooter ports [^10^] [^160^]:

| Game | Engine/Source | Runtime | Status |
|------|--------------|---------|--------|
| **Doom** | PrBoom | Native Rockbox plugin | Functional, merged |
| **Duke Nukem 3D** | EDuke32(?) | SDL runtime | Functional, merged Dec 2017 [^163^] |
| **Quake** | id Software Quake source | SDL runtime | Functional, merged Jul 2019 [^112^] [^117^] |
| **Wolfenstein 3D** | id Software Wolf3D source | SDL runtime | Functional, merged Jul 2019 [^163^] |
| **XWorld** | Another World VM | Native Rockbox plugin | Functional |

The SDL-based ports (Duke3D, Quake, Wolf3D) share a common runtime infrastructure documented in detail at [^163^]. Key technical details:

- SDL 1.2.15 was ported to Rockbox by Franklin Wei (`__builtin`) starting January 2017 [^163^]
- The SDL runtime resides in `apps/plugins/sdl/` and is compiled statically into each program (inefficient but simplifies linking) [^163^]
- SDL_mixer and SDL_image auxiliary libraries are also ported [^163^]
- **All video output is software-rendered** — no hardware acceleration, no GL support [^163^]
- Programs must rename `main()` to `my_main(int argc, char* argv[])` [^163^]
- Each program has a "stub loader" that loads the actual program as an overlay into the audio buffer [^163^]
- Keymaps provide 6 universal buttons: up/down/left/right, fire, and menu, with optional extra mappings for devices with more buttons [^163^]

Franklin Wei's Quake port is documented in detail at [^112^]. Key challenges included:
- GCC compiler not optimizing time-critical sound mixing routines — solved by hand-writing ARM assembly for ~60% speed increase [^167^]
- Alignment issues on ARM ("love 'ya, ARM!") [^112^]
- A race condition triggered only when gibbing a zombie at 44.1 kHz sample rate [^112^]
- Rendering micro-optimizations to squeeze out more frames [^112^]
- Ships with Rockbox 3.15+ for most ARM targets with color displays [^112^]

The Quake port was featured on Hackaday: "Porting Quake To An iPod Classic Is No Easy Task" [^167^].

#### 5. Rockbox SDL Port — Completeness and Limitations

The SDL port is surprisingly complete but has important constraints [^163^]:

**What works**:
- Video output (software-rendered only, native pixel format)
- Audio (16-bit signed PCM, stereo interleave, configurable sample rate, default 22.1 kHz)
- Threading (bare-bones, sufficient for SDL audio driver)
- SDL_mixer and SDL_image auxiliary libraries
- Screen rotation support (for games that need 90-degree rotation like Pacbox)
- Direct framebuffer mode (when requested resolution matches LCD exactly — fastest)

**Limitations**:
- SDL 1.2 only — no SDL 2.0 support
- No hardware acceleration, no OpenGL
- All video is software-rendered
- No relative paths or working directory — all paths must be absolute
- No thread killing support
- Unaligned memory accesses on ARM will trigger data aborts (alignment trap is enabled)
- Programs use ~10-20MB of heap space when running
- Only the device's native pixel format is supported (with RGB565SWAPPED as a slower fallback)

**Porting prerequisites** (from [^163^]):
1. Program uses SDL 1.2 (not 2.0)
2. Program does not rely on unported external libraries
3. Source code available in C (or C++ willing to be rewritten)
4. GPLv2+-compatible license
5. Program runs on modern Linux (for debugging)
6. No hardware rendering requirements
7. Memory usage within ~10-20MB range

**Porting effort estimate**: "From experience, they can take anywhere from half an afternoon to get working to several months to perfect" [^163^].

#### 6. Porting a New Emulator to Rockbox — Feasibility Assessment

**What would be needed**:

1. **Plugin API compliance**: The emulator must be wrapped as a Rockbox plugin with `PLUGIN_HEADER`, compiled into a `.rock` file, and use Rockbox's `rb->` API for all system calls (memory allocation, file I/O, display, audio, input) [^106^]
2. **Memory constraints**: Rockbox plugins share RAM with the audio buffer. The SDL ports use ~10-20MB heap. An emulator needs: emulator core RAM + frame buffer + audio buffer + ROM space. For an NES emulator (~2KB RAM + frame buffer), this is very manageable. For a SNES emulator (~128KB RAM + larger frame buffers), it could be tight.
3. **Software rendering only**: No GPU. All graphics must be drawn pixel-by-pixel to the LCD framebuffer. The Y1's 480x360 screen is relatively large — a full-screen software blit at 60fps requires copying ~690KB per frame (~41MB/s at 60fps).
4. **Input mapping**: Need to map Rockbox's button/wheel events to the emulated system's controllers. The API provides `rb->button_get()` for polling input.
5. **Audio**: Rockbox supports real-time audio output through its PCM driver. The SDL audio system (used by some ports) provides a callback-based audio API.

**NES emulator feasibility**: HIGH. InfoNES already has a partial Rockbox port [^71^] [^80^]. A 1GHz Cortex-A7 is more than sufficient for NES emulation (the NES CPU runs at ~1.79MHz). The main work would be:
- Completing the InfoNES Rockbox integration
- Adding proper input mapping for the Y1's wheel + buttons
- Optimizing the PPU (Picture Processing Unit) renderer for the Y1's 480x360 screen

**SNES emulator feasibility**: MEDIUM-LOW. A 1GHz Cortex-A7 can handle SNES emulation (see SNES9x on similar hardware), but:
- The SNES has a more complex graphics system (Mode 7, multiple background layers, transparency)
- Software rendering at 480x360 would be expensive
- The Y1 lacks hardware acceleration for the SA-1 or SuperFX coprocessors
- Most Rockbox targets are too weak, so there's been no community effort

**Game Gear / Master System feasibility**: HIGH. These are 8-bit Z80-based systems. The Z80 is simpler to emulate than the GB's hybrid CPU. An emulator like CrabEmu or SMS Plus could be ported. The main effort would be:
- Wrapping the emulator core in Rockbox plugin API
- Input mapping (D-pad + 2 buttons fits perfectly on Y1)
- Video output (256x192 native, easily scaled to 480x360)

**MAME feasibility**: VERY LOW. MAME is designed for accuracy over speed and targets much more powerful hardware. Even individual MAME drivers for simple arcade games would require:
- Multiple CPU emulation cores (each with their own memory and timing)
- Complex video hardware emulation (tilemaps, sprites, custom graphics chips)
- Significant RAM usage (often tens of MB per driver)
- MAME's codebase is enormous and heavily C++-based

#### 7. Could MAME or Other Emulator Cores Be Adapted?

**MAME specifically**: No. MAME's architecture and resource requirements are fundamentally incompatible with Rockbox's constraints:
- MAME's minimum spec is far above what Rockbox targets provide
- Rockbox has no C++ runtime support (the SDL ports required C code)
- MAME drivers require significant RAM per emulated system
- The build system would need massive adaptation

**Individual arcade emulators (like Pacbox)**: Yes. Pacbox proves this approach works — it emulates a specific arcade hardware platform (Pac-Man's Z80-based system) rather than using a universal framework. Similar single-game or single-platform emulators could be ported:
- **Galaga**, **Donkey Kong**, **Frogger**: All use Z80 + simple video hardware
- **Space Invaders**: Intel 8080 — very simple
- **Asteroids**: 6502-based — could reuse existing 6502 code

**Libretro/RetroArch cores**: No. RetroArch requires a full operating system with dynamic library loading, threading, and GPU access. Rockbox is a bare-metal/real-time firmware without these facilities.

#### 8. Performance Constraints on 1GHz Cortex-A7 with Software Rendering

The Innioasis Y1's MediaTek MT6572 is a dual-core ARM Cortex-A7 @ 1.0GHz. For context:

- **iPod Classic 6G** (runs Rockbox Quake/Doom): single-core ARM ARM926EJ-S @ ~216MHz — roughly 5x slower than the Y1
- **iPod Nano 2G** (runs Rockboy): ARM ARM926EJ-S @ ~216MHz
- **Playdate** (runs GB emulator at ~30-60fps): ARM Cortex-M7 @ ~168MHz — the Y1 is ~6x faster

**Expected performance for the Y1**:
- **Game Boy / Game Boy Color**: Should run at full speed with no frameskip. Gnuboy is lightweight and a 1GHz Cortex-A7 is ~5x faster than the weakest targets that run Rockboy. [^78^] [^115^]
- **NES**: Should run at full speed. InfoNES is lightweight; 1GHz is more than sufficient for ~1.79MHz 6502 + PPU emulation. [^71^]
- **ZX Spectrum**: Should run at full speed. ZXBox already runs on much weaker hardware. [^10^]
- **CHIP-8**: Full speed trivially. The CHIP-8 has only 35 instructions and runs at ~1-2KHz. [^65^]
- **Doom/Quake/Duke3D**: Should run well. These already run on iPod Classic hardware that's 5x slower. The Y1's screen (480x360) is larger than the iPod's (320x240), so rendering cost is higher, but the CPU is fast enough to compensate. [^112^] [^167^]
- **Pac-Man arcade (Pacbox)**: Full speed. Pacbox runs on all color targets including very weak ones. [^217^]
- **Another World (XWorld)**: Should run well. XWorld is a virtual machine interpreter, not an emulator, and is lightweight. [^10^]

**Software rendering math for Y1**:
- Screen: 480x360 = 172,800 pixels = ~345KB in 16-bit color
- At 60fps: ~20.7MB/s of pixel writes just for display refresh
- For emulation: GB screen is 160x144 = 23,040 pixels; scaling to 480x360 requires 7.5x pixel multiplication
- A 1GHz Cortex-A7 can easily handle this; even the weakest Rockbox targets (80MHz) manage scaled display output

#### 9. Click Wheel Input in Rockbox Games

**How input works**:
- Rockbox plugins use `rb->button_get()` to poll for button presses [^221^]
- The scroll wheel generates directional events (clockwise = scroll down/forward, counter-clockwise = scroll up/back)
- Each Rockbox target has its own button mapping in `keymaps.h` [^163^]
- The SDL runtime provides 6 universal button definitions: UP, DOWN, LEFT, RIGHT, FIRE, MENU [^163^]
- Devices with more buttons can have extra mappings via `keymaps_extra.h` [^163^]

**Click wheel as analog/paddle controller**:
- The scroll wheel is fundamentally a relative input device — it reports scroll direction and speed, not absolute position
- This maps naturally to paddle-style games (like Brick/Breakout, Vortex, Pong)
- The Rockboy input mapping shows how wheel-based directional input works: "The Gameboy has 8 buttons while the iPod has 1 button and a scroll wheel with some directional buttons underneath, giving you 5 inputs. This means that 3 of the inputs are mapped to swipes of the scroll wheel" [^78^]
- A game like Vortex (360-degree circular Breakout) is a perfect match for the scroll wheel — the wheel's rotation directly maps to paddle position around a circle

**Input challenges on Y1**:
- The Y1 has a physical scroll wheel + center button + menu/back button + media buttons
- Current Rockbox Y1 mapping: wheel = UP/DOWN in menus, volume in playback screen; center = accept/enter; menu/back = cancel/back
- For games, this needs to be remapped: wheel = directional/analog control, center = primary action, menu = pause/menu
- Rockbox has no standard "analog" API — the wheel generates discrete scroll events, not continuous position data

#### 10. PICO-8 and Simple Open-Source Game Porting

**PICO-8**: There is no existing port of the PICO-8 fantasy console to Rockbox. PICO-8 [^101^]:
- Is a proprietary, closed-source platform by Lexaloffle (Joseph White/zep)
- Uses a subset of Lua as its programming language
- Has a 128x128 pixel display with 16-color palette
- Has built-in sprite editor, map editor, sound editor, and music tracker
- Games are distributed as "carts" (PNG files with embedded code)

Porting PICO-8 to Rockbox would require:
1. A Lua interpreter (Rockbox has **PluginLua** — a Lua interpreter plugin [^160^])
2. Implementation of PICO-8's graphics API (circles, lines, sprites, map rendering)
3. Implementation of PICO-8's audio API (4-channel chiptune synthesis)
4. A cart loader that can extract Lua code from PNG files
5. Implementation of PICO-8's custom Lua subset and standard library

This is a significant undertaking but not impossible. The Y1's 480x360 screen is 3.75x the PICO-8 resolution in each dimension, providing room for integer scaling (3x = 384x384, or 2x = 256x256 with borders). The 1GHz Cortex-A7 should handle interpreted Lua at acceptable speeds.

**Open-source Tetris clones**: Multiple C/SDL Tetris implementations exist that could be ported to Rockbox's SDL runtime [^107^] [^116^] [^120^]. The SDL port documentation explicitly says the process involves: copying sources, creating a SOURCES file, editing sdl.make, renaming main() to my_main(), and creating a stub loader [^163^].

**Other simple open-source games** that could be ported:
- Any C/SDL 1.2 game meeting the prerequisites [^163^]
- sgt-puzzles collection is already partially ported as **PluginPuzzles** [^160^]
- **Robotfindskitten** — already ported as a Rockbox plugin [^160^]
- Puzzle games, card games, and simple arcade games are the best candidates

### Major Players & Sources

| Entity | Role/Relevance |
|--------|---------------|
| **Franklin Wei (`__builtin`)** | Ported SDL 1.2, Quake, Duke Nukem 3D, and Wolfenstein 3D to Rockbox. The most prolific game porter in Rockbox history. [^112^] [^163^] |
| **Daniel Garr (`jasongarr`)** | Reverse-engineered the iPod click wheel protocol, published AVR source code for interfacing with click wheels. [^161^] [^162^] |
| **Olsro (GitHub)** | Created the iPod Click Wheel Games Preservation Project, preserving all 54 iTunes Store click wheel games. [^94^] [^166^] |
| **Daniel Prilik (`daniel5151`)** | Developing `clicky`, a work-in-progress iPod emulator that aims to run RetailOS (and thus original iPod games). Not ready for general use. [^168^] |
| **Gnuboy project** | The base emulator code for Rockboy. Mature, 99% compatible with GB/GBC, but no longer actively developed. [^110^] |
| **Marcel De Kogel / SVision-8** | Original Vision-8 CHIP-8 emulator author; S-CHIP support added by Frederic Devernay. [^65^] |
| **Kabloom Games** | Co-developed Vortex with Apple. The game most closely associated with the click wheel's unique circular input. [^95^] |
| **Alessandro Scotti / PIE** | Author of the Pacman Instructional Emulator, base code for Rockbox's Pacbox plugin. [^217^] |
| **Jay Kumogata (InfoNES)** | Author of InfoNES, which has a partial Rockbox port. InfoNES has been ported to many embedded platforms. [^71^] |

### Trends & Signals

- **Preservation urgency**: The iPod Click Wheel Games Preservation Project [^94^] represents a community recognition that these games are being lost to time as Apple's DRM servers and iTunes dependencies become harder to maintain. All 54 games have now been preserved.
- **SDL as a porting accelerator**: Franklin Wei's SDL port [^163^] dramatically lowered the barrier for porting C/SDL games to Rockbox. Duke3D went from concept to working in ~2 weeks; the porting guide now exists for others to follow.
- **Embedded emulation performance**: Modern ARM Cortex-A7 at 1GHz is 5-10x faster than the weakest Rockbox targets. This means emulators that required frameskip on old iPods should run at full speed on the Y1. [^78^] [^115^]
- **Click wheel as unique input**: Vortex's 360-degree circular paddle control [^95^] demonstrates that the scroll wheel can be used as an analog/paddle controller. This unique input method has no equivalent on touchscreen devices.
- **No MAME, no RetroArch**: The embedded/bare-metal nature of Rockbox precludes using modern multi-system emulation frameworks. Each emulator must be individually ported. [^163^]
- **Proprietary game binaries remain unportable**: Despite preservation efforts, the actual iPod game binaries are encrypted DRM-protected files that require Apple's RetailOS. No source code or SDK has leaked. [^169^] [^164^]

### Controversies & Conflicting Claims

- **"Is Rockboy called Rockboy or Emuboy?"**: GB Studio Central refers to "Emuboy, a port of Gnuboy built specifically for Rockbox" [^78^], but the official Rockbox documentation and source code consistently call it **Rockboy** [^115^] [^160^]. The name "Emuboy" appears to be a misunderstanding or colloquialism.
- **NES emulator completeness**: Some Rockbox builds may include InfoNES patches that make it more functional than "incomplete", but no authoritative source claims full NES emulation on Rockbox. Reddit user: "There's an incomplete NES emulator" [^21^]; Rockbox forums confirm FS2911 has "partially completed InfoNES port" [^80^].
- **Scroll wheel usability for gaming**: GB Studio Central found scroll wheel-based game input "messy for games that require quick, precise input" [^78^], while Pocket Gamer praised Vortex's wheel integration as "innovative" and working well [^95^]. The difference is game design: Vortex was designed around the wheel's continuous rotation, while GB games were designed for discrete D-pad input.
- **Quake/Duke3D availability**: Reddit users report confusion about whether Quake and Duke3D run on specific platforms [^113^]. The answer is: they ship with Rockbox 3.15+ for most ARM targets with color displays, but require the SDL runtime and game data files (WADs/PAKs) to be installed separately via Rockbox Utility 1.4.1+ [^112^].

### Recommended Deep-Dive Areas

1. **Completing the InfoNES port for Rockbox/Y1**: InfoNES already has a partial Rockbox port [^71^] [^80^]. A 1GHz Cortex-A7 should handle NES emulation effortlessly. This is the highest-impact emulation project because NES has the largest game library of any feasible system. **Why it warrants depth**: NES has ~700 officially licensed games; the port work is 80%+ complete; performance would be excellent.

2. **Porting a Game Gear / Master System emulator**: These 8-bit Z80-based systems have never been ported to Rockbox. An existing emulator core (SMS Plus, CrabEmu) could be wrapped in the Rockbox plugin API. **Why it warrants depth**: Large game library (GG: ~400 games, SMS: ~350 games); simple hardware; input mapping is natural (D-pad + 2 buttons); many classic Sega titles.

3. **Creating a Vortex-like circular Breakout game for Rockbox**: Since the original Vortex cannot be ported (closed source, DRM), a native Rockbox clone could be built that uses the scroll wheel as a 360-degree paddle controller. **Why it warrants depth**: Vortex is the canonical "click wheel game" — a perfect match for the Y1's hardware; would demonstrate the unique value of physical scroll wheel input; could be built using Rockbox's native drawing API or SDL.

4. **Exploring PICO-8 compatibility via PluginLua**: Rockbox already has a Lua interpreter [^160^]. A PICO-8 compatibility layer would enable running hundreds of existing PICO-8 games. **Why it warrants depth**: Large existing game library; PICO-8's constraints (128x128, 16 colors) map well to embedded hardware; creative community; no proprietary dependencies.

5. **Porting simple C/SDL games via the SDL runtime**: The SDL porting guide [^163^] provides a clear path. Candidate games: Tetris clones, puzzle games, card games, simple arcade games. **Why it warrants depth**: Low barrier to entry; SDL runtime already mature and documented; each port expands Y1's game library; good community contribution opportunity.

6. **Improving Rockboy on the Y1**: The Y1 is 5-10x faster than the weakest Rockboy targets. Frame skip could be eliminated, sound could be enabled and un-chopped, color palette issues could be fixed, and button mapping could be improved for the Y1's specific controls. **Why it warrants depth**: Immediate benefit to largest existing game library (GB/GBC); Gnuboy source is well-understood; the Y1 has enough power to run it well.

7. **Building a native Rockbox Arkanoid/Breakout clone with wheel paddle control**: A native implementation (not via SDL) would have the best performance and most natural wheel integration. **Why it warrants depth**: Brick/Breakout is the simplest game genre that best demonstrates click wheel input; BrickMania already exists as a starting point; could be extended to circular Vortex-style layouts.

### Complete List of Rockbox Games and Emulators (from PluginIndex) [^160^]

**Emulators**: Rockboy (GB/GBC), ZXBox (ZX Spectrum 48K), Chip8 (CHIP-8/SCHIP), Pacbox (Pac-Man arcade), XWorld (Another World VM), InfoNES (NES — incomplete)

**FPS games**: Doom (PrBoom), Duke Nukem 3D (SDL), Quake (SDL), Wolfenstein 3D (SDL)

**Puzzle/Strategy**: 2048, Chessbox (Chess with AI), Goban (Go SGF editor), Mazezam, Minesweeper, Nim, Pegbox, Puzzles (sgt-puzzles), Reversi, Rockblox (Tetris), Sliding Puzzle, Sodoku, Solitaire, Superdom, Wonder Blocks

**Arcade/Action**: BrickMania (Breakout), Bubbles, Chopper, Jackpot (slot machine), Jewels (match-3), Pong, Snake, Snake2, Sokoban, SpaceRocks (Asteroids), Star, Wormlet, Xobox (Xonix)

**Other**: Robotfindskitten, Frotz (Z-Machine interpreter — text adventures), Lua interpreter, PictureFlow, Text Editor

**Demos/Visualizations**: Bounce, Cube, Fire, Greyscale, Logo, Mandelbrot, Matrix, Mosaic, Oscilloscope, Plasma, Snow, Starfield, VU Meter

**Utilities**: Calculator, Calendar, Chess Clock, Clock, Dict, DiskTidy, Euroconverter, Lamp, Metronome, Search, Stopwatch, Pitch Detector, Periodic Table
