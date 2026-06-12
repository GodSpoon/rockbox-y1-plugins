# Rockbox Y1 Plugins

> Auto-Flashing, AI-Driven Rockbox Plugin Pipeline for the Innioasis Y1

This monorepo transforms the Innioasis Y1 (an iPod Classic-style DAP running Android 4.2.2 on a MediaTek MT6572) from a basic music player into a fully-featured retro gaming handheld with wireless capabilities -- all automated and iteratively deployed.

## What This Project Does

- **Custom Plugin Development** -- Build and package Rockbox plugins for the Y1's 480x360 screen, scroll wheel, and physical buttons
- **Auto-Flashing Pipeline** -- Build firmware, flash to device, and run tests automatically via ADB
- **AI Agent Orchestration** -- Structured iteration plans with Builder, Tester, and Fixer agents working in sequence
- **Community Plugin Repository** -- Share and distribute user-contributed plugins, themes, and utilities

## Project Structure

```
rockbox-y1-plugins/
├── vendor/                    # Git submodules (Rockbox Y1 fork, upstream reference)
│   ├── rockbox-y1/
│   └── rockbox-upstream/
├── patches/                   # Patches to apply to Rockbox source
├── plugins/                   # New custom plugins (mpv-launcher, podcast-client, etc.)
├── scripts/                   # Automation scripts
│   ├── build/                 # Build scripts (rockbox, plugins, APK)
│   ├── flash/                 # Flashing scripts (ADB, MTK, recovery)
│   ├── test/                  # Test runners
│   ├── bluetooth/             # Bluetooth configuration scripts
│   ├── wheel/                 # Wheel sensitivity tuning scripts
│   ├── install/               # Installation helpers
│   └── utils/                 # Backup, restore, logging utilities
├── ci/                        # CI/CD configuration (Docker, build matrix)
├── tests/                     # Test suite (unit + integration)
│   ├── unit/
│   ├── integration/
│   └── fixtures/
├── firmware_output/           # Build artifacts (gitignored)
├── docs/                      # Documentation
│   ├── DEVELOPMENT.md         # Development setup guide
│   ├── PLUGIN_API.md          # Plugin API reference
│   ├── WHEEL_TUNING.md        # Wheel tuning guide
│   ├── BLUETOOTH.md           # Bluetooth configuration
│   ├── VIDEO.md               # Video player documentation
│   ├── GAMING.md              # Gaming and emulator docs
│   └── THEMES.md              # Theme development guide
├── ai-agents/                 # AI agent orchestration
│   ├── prompts/               # Agent prompts (builder, tester, fixer)
│   ├── agent-config.yml
│   └── iteration-plans/       # Iteration YAML files
├── Makefile                   # Top-level build orchestration
├── README.md                  # This file
├── LICENSE                    # MIT License
└── .version                   # Current release version
```

## Quick Start

### Prerequisites

- Linux or macOS (or use the provided Docker container)
- `adb` (Android Debug Bridge) for device communication
- `make`, `git`, `python3`, `pytest`
- Docker (optional, for containerized builds)

### Getting Started Checklist

**Day 1 -- Right Now:**
- [ ] Fork `rockbox-y1/rockbox` to your GitHub
- [ ] Clone this repo: `git clone --recursive <repo-url>`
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

## Build Instructions

### Using the Top-Level Makefile

```bash
# Full setup + patch + build (first time)
make all

# Or step by step:
make setup      # Clone and init submodules
make patch      # Apply all patches
make build      # Build Rockbox + all plugins
make test       # Run test suite
make flash      # Flash to device via ADB
```

### Using Docker (Recommended for CI)

```bash
# Build the Docker image
docker build -t rockbox-y1-build -f ci/Dockerfile .

# Run build inside container
docker run -v $(pwd):/workspace rockbox-y1-build make build
```

### Manual Build

```bash
# Configure Rockbox for SDL/Android target
cd vendor/rockbox-y1
../tools/configure --target=sdlapp --lcdwidth=480 --lcdheight=360

# Build everything
make -j$(nproc)
make -j$(nproc) zip
make -j$(nproc) apk  # Android APK (if Android build env available)
```

## Test Instructions

### Simulator Tests

```bash
cd tests
pytest -v
```

### Device Tests (requires Y1 connected via ADB)

```bash
# Verify device is connected
adb devices

# Run integration tests on device
pytest tests/integration/ -v --device

# Specific test suites
pytest tests/integration/test-plugin-load.py -v --device
pytest tests/integration/test-video-playback.py -v --device
pytest tests/integration/test-wheel-input.py -v --device
pytest tests/integration/test-bt-audio.py -v --device
```

## Flash Instructions

### ADB Flash (Recommended -- No PC Tool Needed)

```bash
make flash
# Or directly:
scripts/flash/flash-adb.sh firmware_output/rockbox.zip
```

### MTK SP Flash Tool (Full ROM Flash)

```bash
scripts/flash/flash-mtk.sh firmware_output/rom/
```

### Custom Recovery (TWRP)

```bash
scripts/flash/flash-recovery.sh firmware_output/rockbox-update.zip
```

## Development Roadmap

| Phase | Duration | Focus |
|-------|----------|-------|
| **Phase 0: Foundation** | Week 1 | Repo bootstrap, dev environment, build scripts |
| **Phase 1: Quick Wins** | Week 1-2 | SBC XQ Bluetooth, plugin packaging, wheel tuning |
| **Phase 2: Hybrid Video** | Week 2-3 | MPV launcher, enhanced MPEGPlayer with subtitles |
| **Phase 3: Emulators & Games** | Week 3-6 | InfoNES completion, SDL ports, original games |
| **Phase 4: Connected Features** | Week 6-10 | OTA podcast, web server, internet radio |
| **Phase 5: Polish & Community** | Week 10+ | Auto-updater, community repo, documentation |

## License

MIT License -- see [LICENSE](LICENSE) for details.

## Resources

| Resource | URL |
|----------|-----|
| **Rockbox Y1 Port** | https://github.com/rockbox-y1/rockbox |
| **Rockbox Themes** | https://themes.innioasis.app/ |
| **r/innioasis Community** | https://reddit.com/r/innioasis |
| **Discord** | https://discord.gg/u95pr8XfN |

---

*This project is community-driven and not affiliated with Innioasis. Use at your own risk. Always back up your device before flashing.*
