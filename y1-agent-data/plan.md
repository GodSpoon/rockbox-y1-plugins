# Research Plan: Rockbox Plugins & Hacks for Innioasis Y1

## User Profile
- Experienced IT engineer & hacker, embedded C (ESP32), Python, HTML
- Previous Rockbox contributor (iPod 3G click wheel patch — first ever)
- Target device: Innioasis Y1 (Rockbox as Android app on MediaTek MT6572)
- Goals: personal use first, open source release later

## Priority Areas (from user)
1. **Wireless/Network**: OTA song downloads, WiFi leveraging, network features
2. **Video Player**: Enhanced video playback capabilities
3. **Gaming**: Port original iPod click wheel games, emulators
4. **Click Wheel**: Fix sensitivity/feel — currently bad
5. **Haptic Engine**: Improve haptic feedback
6. **Bluetooth**: Better integration
7. **UI**: Cool/reworked UI possibilities
8. **Android Software**: Run Android apps that normally wouldn't work

## Research Stages

### Stage 1 — Parallel Deep Research (6 tracks)
Load `deep-research-swarm` skill. Deploy parallel research agents:

**Agent 1: Rockbox Architecture & Y1 Specifics**
- Innioasis Y1 hardware deep dive (MT6572, screen, wheel, haptic, BT, WiFi)
- How Rockbox runs on Y1 (as Android app — not native port)
- Plugin API, loader, build system for Y1 target
- Limitations of "Rockbox as Android app" vs native hardware access

**Agent 2: Wireless, Network & OTA**
- Rockbox networking stack, HTTP client, TCP/IP capabilities
- Existing download plugins (e.g., Rockbox radio stream recording)
- OTA firmware update mechanisms
- WiFi integration on Android-hosted Rockbox
- Database sync over network

**Agent 3: Video & Media Playback**
- Rockbox video playback architecture (MPEGPlayer, codecs)
- Hardware acceleration access from Rockbox-on-Android
- Extending codec support (H.264, etc.)
- Optimizing video for 480×360 IPS screen

**Agent 4: Gaming — iPod Ports & Emulators**
- Original iPod click wheel games (Vortex, Music Quiz, Parachute, etc.)
- Existing Rockbox games (Doom, Pong, Snake, etc.)
- Emulator cores on Rockbox (Game Boy, NES, etc.)
- Porting iPod click wheel games to Rockbox plugin API
- New game development with click wheel as input

**Agent 5: Input (Click Wheel) & Haptics**
- Rockbox click wheel driver architecture
- Sensitivity/acceleration tuning parameters
- Your iPod 3G patch as reference for wheel improvements
- Haptic feedback API in Rockbox
- Android vibration bridge from Rockbox
- Custom acceleration curves

**Agent 6: Bluetooth, UI & Android Integration**
- Rockbox Bluetooth stack / A2DP / AVRCP
- Android Intent bridge from Rockbox plugins
- Running Android apps from within Rockbox
- Rockbox UI theming engine (custom WPS, themes)
- Status bar, menu system customization
- Android system API access from Rockbox

### Stage 2 — Synthesis & Recommendation
- Compile all research into structured recommendations
- Prioritize by feasibility + user interest
- Provide implementation roadmaps for top picks
- Include code pointers, file paths, and getting-started steps

### Stage 3 — Deliverable
- Comprehensive report in .md format
- Cover all research findings with actionable implementation paths
- Include quick wins, medium projects, and ambitious hacks

## Output
- Final report: `/mnt/agents/output/rockbox_y1_plugins_research.md`
- Convert to .docx using `docx` skill for delivery
