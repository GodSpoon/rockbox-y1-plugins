# Development Setup Guide

This guide covers setting up your development environment for the Rockbox Y1 Plugins project.

## Prerequisites

- **OS**: Linux (Ubuntu 22.04+ recommended), macOS, or Windows with WSL2
- **Tools**: `git`, `make`, `python3` (3.10+), `pytest`
- **Device**: Innioasis Y1 with ADB enabled (for device testing)

## Quick Setup

### Option 1: Docker (Recommended)

The fastest way to get a reproducible build environment:

```bash
# Build the development container
docker build -t rockbox-y1-dev -f ci/Dockerfile .

# Run an interactive shell
docker run -it -v $(pwd):/workspace rockbox-y1-dev bash

# Inside the container:
make setup
make patch
make build
```

### Option 2: Native Setup

#### Linux (Ubuntu/Debian)

```bash
# Install build dependencies
sudo apt-get update && sudo apt-get install -y \
    build-essential git wget curl unzip \
    libsdl1.2-dev libsdl-image1.2-dev libsdl-mixer1.2-dev \
    libfreetype6-dev libxml2-dev zlib1g-dev \
    bc bzip2 libtool automake autoconf \
    texinfo libgmp-dev libmpfr-dev libmpc-dev \
    flex bison \
    python3 python3-pip python3-venv \
    clang llvm cmake ninja-build

# Install Android tools (for device flashing)
sudo apt-get install -y android-sdk-platform-tools adb fastboot

# Install Python dependencies
pip3 install -r requirements.txt

# Clone and setup
git clone --recursive <repo-url>
cd rockbox-y1-plugins
make setup
```

#### macOS

```bash
# Install Homebrew dependencies
brew install git wget curl unzip sdl12-compat \
    freetype libxml2 zlib automake autoconf libtool \
    texinfo gmp mpfr mpc flex bison python3

# Install Android platform tools
brew install --cask android-platform-tools

# Install Python dependencies
pip3 install -r requirements.txt

# Clone and setup
git clone --recursive <repo-url>
cd rockbox-y1-plugins
make setup
```

## Project Makefile Targets

The top-level `Makefile` provides unified build orchestration:

| Target | Description |
|--------|-------------|
| `make all` | Full pipeline: setup + patch + build |
| `make setup` | Initialize git submodules |
| `make patch` | Apply all patches from `patches/` |
| `make build` | Build Rockbox + all plugins |
| `make build-plugins` | Build only plugins |
| `make flash` | Flash firmware to device via ADB |
| `make test` | Run test suite |
| `make ci` | Full CI pipeline (clean + setup + patch + build + test) |
| `make release` | Create release package |
| `make clean` | Clean build artifacts |

## Device Testing

Connect your Y1 via USB with ADB enabled:

```bash
# Verify device connection
adb devices

# Run tests on device
pytest tests/integration/ -v --device

# Check logs
adb logcat -s Rockbox:*
```

## Plugin Development

1. Create a new directory under `plugins/`
2. Write your plugin C code
3. Add a `SOURCES` file listing your source files
4. Add a `Makefile` that includes `$(ROCKBOX_DIR)/apps/plugins/plugin.make`
5. Build with `make build-plugins`
6. Test on device with `scripts/install/install-plugins-adb.sh`

See `docs/PLUGIN_API.md` for the full Rockbox plugin API reference.

## Troubleshooting

### Build fails with "configure not found"
Run `make setup` first to initialize submodules.

### Patches fail to apply
Patches may already be applied. Check with `cd vendor/rockbox-y1 && git status`.

### ADB device not found
- Enable ADB on the Y1: Settings -> Developer Options -> USB Debugging
- Try `adb kill-server && adb start-server`
- Check USB cable (some cables are charge-only)

### Docker build fails
Ensure Docker is running and you have sufficient disk space (~5GB for the full build environment).

## Next Steps

- Read `docs/PLUGIN_API.md` for plugin development
- Read `docs/WHEEL_TUNING.md` for wheel sensitivity configuration
- Check `ai-agents/iteration-plans/` for the current development roadmap
