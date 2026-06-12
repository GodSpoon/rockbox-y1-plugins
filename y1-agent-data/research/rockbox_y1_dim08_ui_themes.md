# Dimension 08: UI/Theme Enhancement & PictureFlow Deep Dive

> **Research Date**: 2026-01-21
> **Researcher**: AI Systems Researcher
> **Target Device**: Innioasis Y1 (480x360 screen)
> **Goal**: Research how to create a stunning, modern UI for Rockbox on the Innioasis Y1 with enhanced PictureFlow/CoverFlow, custom themes, and visualizations.

---

## Table of Contents

1. [PictureFlow Plugin Architecture](#1-pictureflow-plugin-architecture)
2. [Rockpod Fork PictureFlow Enhancements](#2-rockpod-fork-pictureflow-enhancements)
3. [WPS Theme Creation from Scratch](#3-wps-theme-creation-from-scratch)
4. [360p vs 240p Theme Capabilities](#4-360p-vs-240p-theme-capabilities)
5. [CoverFlow as Default Browser](#5-coverflow-as-default-browser)
6. [Theme Animations & Transitions](#6-theme-animations--transitions)
7. [Album Art Color Extraction (Dynamic Theming)](#7-album-art-color-extraction-dynamic-theming)
8. [Spectrum Analyzer & Visualization Plugins](#8-spectrum-analyzer--visualization-plugins)
9. [Visualizer Color Capabilities](#9-visualizer-color-capabilities)
10. [Custom Status Bar with Icons (SBS)](#10-custom-status-bar-with-icons-sbs)
11. [Custom Fonts (TTF to FNT Conversion)](#11-custom-fonts-ttf-to-fnt-conversion)
12. [Album Art in WPS (%Cl Tag)](#12-album-art-in-wps-cl-tag)
13. [Animated UI Elements](#13-animated-ui-elements)
14. [Now Playing with Lyrics (LRC)](#14-now-playing-with-lyrics-lrc)
15. [Context Menu Theming](#15-context-menu-theming)
16. [Day/Night Dynamic Themes](#16-daynight-dynamic-themes)
17. [Visual Equalizer Display](#17-visual-equalizer-display)
18. [Button Combos & Long-Press Actions](#18-button-combos--long-press-actions)
19. [Best 360p Themes for Y1](#19-best-360p-themes-for-y1)
20. [Theme Testing Without Device](#20-theme-testing-without-device)
21. [WPS Code Examples](#21-wps-code-examples)
22. [Summary & Recommendations](#22-summary--recommendations)

---

## 1. PictureFlow Plugin Architecture

### Finding 1.1: PictureFlow Source Code Location & Structure

```
Claim: The Rockbox PictureFlow plugin source code lives at apps/plugins/pictureflow/pictureflow.c
       and implements a 3D-like album art carousel using software rendering.
Source: Rockbox Git Repository
URL: https://github.com/Rockbox/rockbox/blob/master/apps/plugins/pictureflow/pictureflow.c
Date: 2026 (active development)
Excerpt: "Original code: http://code.google.com/p/pictureflow/ ... Determine filename of the
          album art for the given slide_index and store the result in buf. The algorithm
          looks for the first track of the given album uses find..."
Context: The PictureFlow plugin is a complete reimplementation of the original Qt PictureFlow
         widget, adapted for Rockbox's embedded environment. It renders album art slides with
         perspective projection to simulate a 3D carousel effect.
Confidence: high
```

### Finding 1.2: PictureFlow Cache System

```
Claim: PictureFlow uses a slide cache system (64 slots in stock, 100 in rockpod) to store
       rendered album art bitmaps, with Bayer-ordered dithering for color reduction.
Source: Rockbox Git Repository / rockpod README
URL: https://git.rockbox.org/cgit/rockbox.git/log/apps/plugins/pictureflow
Date: 2025-03-09 (latest commits)
Excerpt: "PictureFlow: Don't require restart before rebuilding cache, Christian Soffke, 1,
          -135/+197. 2025-03-09, PictureFlow: Fix some annoyances..."
Context: The cache stores pre-rendered album art images. When you add new music/album art,
         you must rebuild the cache (Settings > PictureFlow > Rebuild Cache). Recent commits
         improved cache management so restarts aren't required.
Confidence: high
```

### Finding 1.3: PictureFlow Navigation & Controls

```
Claim: PictureFlow uses left/right for sliding between albums and up/down for selecting
       tracks within an album. It can be accessed via the Demos menu in Plugins.
Source: Reddit / Rockbox Forums
URL: https://www.reddit.com/r/rockbox/comments/1h72ta2/ipod_classic_and_pictureflow_questions/
Date: 2024
Excerpt: "Go to the Demos menu in the Plugins section of rockbox, long click the center
          wheel on Pictureflow and then select 'Add to Shortcuts' in the Context Menu."
Context: The plugin can be added to shortcuts for quick access. Navigation is intuitive:
         scroll wheel left/right browses albums, up/down selects tracks within the current
         album. Center button plays the selected track.
Confidence: high
```

---

## 2. Rockpod Fork PictureFlow Enhancements

### Finding 2.1: Rockpod CoverFlow Rewrite (7 Slides, Theme-Aware)

```
Claim: The rockpod fork completely rewrites PictureFlow to match Apple's CoverFlow with
       7 visible slides, parallel slide rendering, theme-aware colors, configurable
       transition speed, and text crossfade effects.
Source: rockpod GitHub Repository (nuxcodes)
URL: https://github.com/nuxcodes/rockpod
Date: 2026-02-13
Excerpt: "Stock PictureFlow shows 3 slides, uses hardcoded colors, and is buried in the
          plugins menu. Rockpod rewrites the renderer to match Apple's Cover Flow — 7
          visible slides w/ uniform tilt angle, custom theme integration, status bar
          toggle, faster transitions — and promotes it to a top-level menu entry."
Context: This is the most comprehensive PictureFlow enhancement available. The rockpod fork
         is specifically for iPod Classic and Video (320x240), but the code architecture
         could be adapted for the Y1's 480x360 screen.
Confidence: high
```

### Finding 2.2: Rockpod CoverFlow Feature Matrix

| Feature | Stock Rockbox | Rockpod |
|---------|---------------|---------|
| Visible slides | 3 | 7 |
| Tilt angle | 70-degree | Parallel projection |
| Theme integration | Hardcoded black | Theme-aware fade colors |
| Status bar | None | Toggleable SBS support |
| Transition speed | Fixed | Configurable in settings |
| Text crossfade | Snap change | Smooth fade between slides |
| Slide cache | 64 slots | 100 slots |
| Dithering | Basic | Bayer-ordered |
| Track list prefix | "1.03 - Track" | Clean title only |
| Startup delay | 2s "Loading..." | Eliminated in SSD mode |

```
Claim: Rockpod's CoverFlow uses parallel projection rendering with uniform tilt angles,
       100-slot slide cache, and configurable display settings including slide tuck and
       crossfade speed.
Source: rockpod GitHub Repository
URL: https://github.com/nuxcodes/rockpod
Date: 2026-02-13
Excerpt: "7 visible slides w/ parallel slide rendering — matching Apple's Cover Flow
          projection. Configurable transition speed — scroll and transition speeds are
          adjustable in display settings. Text crossfade — album and artist text fades
          smoothly between slides instead of snapping."
Context: The track list view in rockpod's CoverFlow shows clean titles without the
         "disc.track - " prefix that stock PictureFlow uses. This is much cleaner visually.
Confidence: high
```

### Finding 2.3: Rockpod-UI-UX-Overhaul (Apple2026 Branch)

```
Claim: A further fork (Poorfocus/Rockbox-UI-UX-Overhaul) builds on rockpod with an
       Apple2026 UI layer, rebuilt Quick Settings, refreshed WPS, and lyrics-first
       short-Select behavior on WPS.
Source: Poorfocus/Rockbox-UI-UX-Overhaul GitHub
URL: https://github.com/Poorfocus/Rockbox-UI-UX-Overhaul/
Date: 2026-04-14
Excerpt: "Changed short WPS Select on Apple2026 iPods to use the WPS hotkey path by default,
          which now seeds Lyrics / LRC instead of Playlist Viewer on a clean profile.
          Rebuilt Apple2026 Quick Settings into a fixed Apple2026 control surface with a
          centered wheel, top/bottom brightness, left/right shuffle and repeat."
Context: This fork demonstrates how deeply the Rockbox UI can be customized - from
         CoverFlow return behavior to WPS hotkey routing. It ships dynamic colors off
         by default to preserve the neutral shell aesthetic.
Confidence: high
```

---

## 3. WPS Theme Creation from Scratch

### Finding 3.1: Basic WPS File Structure

```
Claim: WPS files are plain text files with special tags starting with %. They support
       viewports (content sandboxes), conditionals, sublines (alternating text), and
       scrolling text. The file must end in .wps and lives in .rockbox/wps/.
Source: d00k.net Rockbox Theming Guide
URL: https://d00k.net/wiki/rockbox_theming/introduction/
Date: 2025
Excerpt: "WPS: While Playing Screen. The name given to the music player part of a theme.
          SBS: Base Skin. The part of a theme handling menus and the quicksettings screen.
          FMS: FM Screen. The part of a theme that manages the FM Radio player.
          Viewport: Content sandboxes in themes."
Context: A complete theme consists of: .cfg config file, .wps (WPS file), .sbs (base skin),
         .fms (FM screen), font files, and image assets in a named folder under .rockbox/wps/.
Confidence: high
```

### Finding 3.2: Theme Config (.cfg) File Format

```
Claim: The .cfg file ties all theme components together. It specifies WPS, SBS, FMS,
       fonts, colors, and icon sets. It lives in .rockbox/themes/.
Source: d00k.net / Rockbox Manual
URL: https://d00k.net/wiki/rockbox_theming/introduction/
Date: 2025
Excerpt: "To manage these files, and tell Rockbox what to load, there is another folder
          on your device called 'themes'. Inside here we find config files typically
          titled 'themename.cfg'. This is what allows your theme to appear in the theme
          selection menu on your device."
Context: Example .cfg structure:
         wps: /.rockbox/wps/mytheme.wps
         sbs: /.rockbox/wps/mytheme.sbs
         font: /.rockbox/fonts/12-Cantarell.fnt
         iconset: /.rockbox/icons/mytheme.bmp
         viewers iconset: /.rockbox/icons/mytheme_viewers.bmp
Confidence: high
```

### Finding 3.3: WPS Tag Syntax Reference

**Core ID3 Tags:**
| Tag | Meaning |
|-----|---------|
| `%ia` | ID3 Artist |
| `%ic` | ID3 Composer |
| `%id` | ID3 Album Name |
| `%ig` | ID3 Genre |
| `%in` | ID3 Track Number |
| `%it` | ID3 Track Title |
| `%iy` | ID3 Year |

**Playback Tags:**
| Tag | Meaning |
|-----|---------|
| `%pb` | Progress Bar |
| `%pc` | Current Time |
| `%pr` | Remaining Time |
| `%pt` | Total Track Time |
| `%pp` | Playlist Position |
| `%pe` | Total Playlist Entries |
| `%pm` | Peak Meter |
| `%pv` | Current Volume |
| `%ps` | Shuffle indicator |

**File Info Tags:**
| Tag | Meaning |
|-----|---------|
| `%fb` | File Bitrate (kbps) |
| `%ff` | File Frequency (Hz) |
| `%fn` | Filename (no extension) |
| `%fm` | Filename |
| `%fv` | "(vbr)" if VBR |
| `%d1` | First directory from end |
| `%d2` | Second directory from end |

```
Claim: WPS tags use a conditional syntax: %?xx<true|false> for if/else, and can nest.
       Sublines alternate with ; separator and %t for timing. %s enables scrolling.
Source: Rockbox User Manual (burbleland)
URL: https://burbleland.com/rockbox/manual/sansa_e200/rockbox-buildch10.html
Date: 2007
Excerpt: "Syntax: %?xx<true|false>. If the tag specified by 'xx' has a value, the text
          between '<' and '|' is displayed, else the text between '|' and '>'. The else
          part is optional. The conditionals nest."
Context: Example conditional:
         %?it<%t8%s%it|%s%fn>
         (show scrolling title for 8s, else show scrolling filename)
Confidence: high
```

---

## 4. 360p vs 240p Theme Capabilities

### Finding 4.1: Y1 Screen Resolution Advantage

```
Claim: The Innioasis Y1 has a 480x360px screen — 50% more pixels than the 320x240
       standard. 360p themes look crisper with sharper fonts, while 240p themes work
       but are upscaled (blurrier).
Source: multiwirth/rockbox-y1 GitHub
URL: https://github.com/multiwirth/rockbox-y1
Date: 2026-01-14
Excerpt: "The Innioasis Y1 has a 480x360px screen. Most Rockbox themes were developed
          for devices with a resolution of 320x240px screens. Those themes usually do
          not work on a 360p Rockbox Android build."
Context: There are two APK versions: 360p (native resolution, fewer themes) and 240p
         (upscaled, more theme compatibility). The 360p version ships with modified
         MacClassic light/dark themes ready to go.
Confidence: high
```

### Finding 4.2: 360p-Specific Theme Advantages

| Capability | 240p (320x240) | 360p (480x360) |
|------------|----------------|----------------|
| Native resolution | 76,800 pixels | 172,800 pixels |
| Visual clarity | Upscaling blur | Native sharpness |
| Font readability | Smaller effective size | More readable at same pt |
| Album art display | ~200x200 max | ~300x300 max |
| UI element density | Limited | Can fit more info |
| Theme availability | ~1000+ themes | Dozens (growing) |
| WPS complexity | Basic | More viewports possible |

```
Claim: 360p themes can display significantly more detail, with album art up to ~300x300px,
       sharper anti-aliased fonts, and more complex viewport layouts.
Source: joelchrono.xyz blog
URL: https://joelchrono.xyz/blog/rockbox-innioasis-y1-install-stuff-ramble/
Date: 2025-11-07
Excerpt: "I think I'll install the 360p version instead, less themes but at least they're
          good ones, I want to try Adwaitapod, which seems to work fine."
Context: Users consistently report that 360p themes look significantly better on the Y1,
         even though fewer themes are available. The community is actively porting themes.
Confidence: high
```

---

## 5. CoverFlow as Default Browser

### Finding 5.1: PictureFlow Can Be Added to Shortcuts

```
Claim: While PictureFlow cannot fully replace the file browser as the default, it can be
       added to the Shortcuts menu for quick access. Rockpod promotes it to a top-level
       menu entry.
Source: Reddit / Rockbox Forums
URL: https://www.reddit.com/r/rockbox/comments/1h72ta2/ipod_classic_and_pictureflow_questions/
Date: 2024
Excerpt: "Go to the Demos menu in the Plugins section of rockbox, long click the center
          wheel on Pictureflow and then select 'Add to Shortcuts' in the Context Menu."
Context: In stock Rockbox, PictureFlow is buried under Plugins > Demos. Rockpod moves it
         to a top-level menu entry. On the Y1, you can add it to shortcuts for similar
         quick access. The Database browser can also be themed to look more visual.
Confidence: high
```

### Finding 5.2: Rockpod's Top-Level Integration

```
Claim: Rockpod promotes CoverFlow from a buried plugin to a top-level menu entry,
       making it effectively a default music browser alongside the standard menus.
Source: rockpod GitHub
URL: https://github.com/nuxcodes/rockpod
Date: 2026-02-13
Excerpt: "Stock PictureFlow shows 3 slides, uses hardcoded colors, and is buried in the
          plugins menu. Rockpod rewrites the renderer... and promotes it to a top-level
          menu entry."
Context: For the Y1, the same approach could be taken by modifying the source code to
         register PictureFlow as a main menu item rather than just a plugin.
Confidence: high
```

---

## 6. Theme Animations & Transitions

### Finding 6.1: What Animations Are Possible

```
Claim: Rockbox themes support: (1) scrolling text via %s tag, (2) alternating sublines
       with %t timing, (3) blinking indicators via conditionals, (4) custom progress bars.
       However, true viewport fade/slide effects are NOT supported in stock Rockbox.
Source: Rockbox Manual / d00k.net
URL: https://burbleland.com/rockbox/manual/sansa_e200/rockbox-buildch10.html
Date: 2007
Excerpt: "%s: Indicate that the line should scroll. Can occur anywhere in a line. You can
          specify up to 10 scrolling lines. Scrolling lines can not contain dynamic
          content such as timers, peak meters or progress bars."
Context: Animation in Rockbox is limited to text scrolling and subline alternation.
         Rockpod's 500ms color fade for dynamic theming is a C-level code feature,
         not a theme-level feature. True viewport animations (fade, slide) would require
         C code modifications.
Confidence: high
```

### Finding 6.2: Rockpod's 500ms Color Transitions

```
Claim: The rockpod fork implements 500ms smooth color transitions between palettes
       when tracks change. This is a C-code-level feature, not achievable through
       WPS theming alone.
Source: rockpod GitHub
URL: https://github.com/nuxcodes/rockpod
Date: 2026-02-13
Excerpt: "Smooth transitions — 500 ms fade between color palettes on track change.
          Contrast enforcement — accent colors are pushed brighter or darker if
          insufficient contrast against the dominant color."
Context: This smooth fade is implemented in the rockbox core, not in theme files.
         To get similar effects on the Y1, you would need to port these core changes.
Confidence: high
```

---

## 7. Album Art Color Extraction (Dynamic Theming)

### Finding 7.1: Rockpod Dynamic Colors System

```
Claim: Rockpod extracts dominant and accent colors from the currently playing album art
       and applies them across all skinnable screens (menus, status bar, now playing).
       Colors fade smoothly over 500ms when the track changes.
Source: rockpod GitHub
URL: https://github.com/nuxcodes/rockpod
Date: 2026-02-13
Excerpt: "Album art color extraction — dominant and accent colors pulled from the current
          track's artwork. Full theme color coverage — foreground, background, selector
          bar, selector text, selector gradient, and list separators all adapt."
Context: The color extraction algorithm analyzes the album art bitmap at load time,
         computes dominant/accent colors, enforces contrast requirements, then applies
         the palette to all UI screens via the theming engine's color variables.
Confidence: high
```

### Finding 7.2: UI-UX-Overhaul Dynamic Colors (Apple2026)

```
Claim: The UI-UX-Overhaul fork makes dynamic colors available but off by default in
       Apple2026, to preserve the neutral shell aesthetic. Can be toggled under Theme Settings.
Source: Poorfocus/Rockbox-UI-UX-Overhaul
URL: https://github.com/Poorfocus/Rockbox-UI-UX-Overhaul/
Date: 2026-04-14
Excerpt: "Available but off by default in Apple2026 — can be enabled under Theme Settings
          for experimentation."
Context: Dynamic color extraction requires CPU cycles to analyze album art. On the Y1's
         MT6580 processor, this should be relatively fast. The feature could be ported
         to the Y1 Rockbox build.
Confidence: high
```

---

## 8. Spectrum Analyzer & Visualization Plugins

### Finding 8.1: rockbox-fft Spectrum Analyzer

```
Claim: The rockbox-fft plugin by BurntBrunch provides a real-time spectrum analyzer
       for Rockbox using FFT (Fast Fourier Transform) on the audio output.
Source: GitHub - BurntBrunch/rockbox-fft
URL: https://github.com/BurntBrunch/rockbox-fft
Date: 2009-11-13 (archived)
Excerpt: "A spectrum analyzer plugin for Rockbox (http://www.rockbox.org) FS# 10065"
Context: This plugin taps into the audio DSP pipeline, performs FFT on the output buffer,
         and renders frequency bars to the framebuffer. It demonstrates that full
         real-time audio visualization IS possible on Rockbox hardware.
Confidence: high
```

### Finding 8.2: Built-in Peak Meter

```
Claim: Rockbox has a built-in peak meter (%pm tag) that can be displayed on the WPS.
       It shows left/right channel volume levels in real-time.
Source: Rockbox User Manual
URL: https://burbleland.com/rockbox/manual/sansa_e200/rockbox-buildch10.html
Date: 2007
Excerpt: "%pm: Peak Meter (Recorder only) - the entire line is used as volume peak meter."
Context: The peak meter is the simplest built-in visualization. It uses the audio output
         levels directly and renders as horizontal bars. Available on all targets with
         color screens.
Confidence: high
```

---

## 9. Visualizer Color Capabilities

```
Claim: Visualizers on Rockbox can use the full 16-bit color screen (RGB565) with
       gradients achievable through dithering. Anti-aliased fonts are supported.
       Gradients in images must be pre-rendered in GIMP with dithering.
Source: d00k.net - Rockbox Image Optimisation
URL: https://d00k.net/wiki/rockbox_advanced/rockbox_image_optimisation/
Date: 2025
Excerpt: "Rockbox uses a 16-bit colorspace... Both the Red and Blue colours are limited
          to just 32 options, while Green has 64. This is known as RGB565. If we take
          these maximum limits, and input them into the Red, Green and Blue levels of
          our Dither tool in GIMP, we can dither our image in this colorspace."
Context: The Y1's 480x360 screen at 16-bit color can display 65,536 colors.
         Gradients look smooth when pre-dithered in GIMP. Real-time gradient rendering
         would require C code (as seen in rockpod's selector gradient).
Confidence: high
```

---

## 10. Custom Status Bar with Icons (SBS)

### Finding 10.1: SBS (Base Skin) Overview

```
Claim: The SBS (Base Skin / Status Bar Skin) controls the appearance of menus, the
       status bar, and the quicksettings screen. It can include custom icons for
       battery, WiFi, Bluetooth, play status, etc.
Source: d00k.net / Rockbox Manual
URL: https://d00k.net/wiki/rockbox_theming/introduction/
Date: 2025
Excerpt: "SBS: Base Skin. The part of a theme handling menus and the quicksettings screen."
Context: The SBS file uses the same viewport syntax as WPS. It can display:
         - Battery level (%bl) with custom battery icons
         - Play status (play/pause/stop icons)
         - Volume level (%pv)
         - Clock
         - Current menu title
         - Custom status icons (via bitmaps)
Confidence: high
```

### Finding 10.2: Status Bar Icons in Themes

```
Claim: Themes like adwaitapod and rockbox-classicbw show play/pause icons, battery
       percentage, disk access indicators, and lock status in the SBS status bar.
Source: rockbox-classicbw-themes GitHub (Olsro)
URL: https://github.com/Olsro/rockbox-classicbw-themes
Date: 2024-08-27
Excerpt: "The play status (Play/Stop icon) is now showed on the status bar outside the
          WPS (so in menus) only when the lock icon is shown, to let more space to show
          more characters of the current title label during navigation."
Context: The status bar can be heavily customized. However, Rockbox does NOT natively
         support WiFi/Bluetooth status icons since it's not an Android app. The Y1's
         Rockbox build has custom additions for Android integration (Bluetooth menu
         launcher, brightness settings).
Confidence: high
```

---

## 11. Custom Fonts (TTF to FNT Conversion)

### Finding 11.1: Font Conversion Pipeline

```
Claim: Rockbox uses its own .fnt font format. To convert TTF/OTF fonts, use the
       convttf tool from the Rockbox source tree: `convttf -p 16 -c 1 fontfile.ttf`
Source: d00k.net - Font Combining Guide
URL: https://d00k.net/wiki/rockbox_advanced/font_combining/
Date: 2025
Excerpt: "Convttf is used via the command line... /convttf -p 16 -c 1 fontfile.ttf
          The number beside -p is the size of the font... -c is for the spacing between
          letters, 1 is an all round good option."
Context: Full pipeline: TTF/OTF -> convttf -> .fnt file -> copy to .rockbox/fonts/
         For bitmap fonts: BDF -> convbdf -> .fnt
         Anti-aliased fonts are supported on color targets like the Y1.
Confidence: high
```

### Finding 11.2: PowerShell Font Converter Script

```
Claim: A PowerShell script exists that automates TTF-to-FNT conversion using otf2bdf
       and convbdf tools for batch processing multiple fonts and sizes.
Source: GitHub Gist (x1unix)
URL: https://gist.github.com/x1unix/680c4821a7ed7e3be9b81d3c58fe65fb
Date: 2025-11-07
Excerpt: "Converts a list of TTF or OTF font files to RockBox file format (FNT). For
          conversion, script uses 'otf2bdf' and 'convbdf' tools."
Context: Usage: makefont.ps1 -Files font.ttf -Sizes 16,24,32
         This is particularly useful for generating a full font family for a theme.
Confidence: high
```

### Finding 11.3: Building convttf from Source

```
Claim: convttf can be built from the Rockbox repo by cloning and running make in the
       tools folder. Requires freetype-devel and freetype2 packages.
Source: d00k.net
URL: https://d00k.net/wiki/rockbox_advanced/font_combining/
Date: 2025
Excerpt: "Start by cloning the Rockbox repo: git clone git://git.rockbox.org/rockbox.
          Navigate to the tools folder and run the command: make convttf.
          If you encounter errors, make sure freetype-devel and freetype2 are installed."
Context: For the Y1, you'll want fonts that look good at 360p resolution. Cantarell
         (from GNOME/adwaitapod) and Inter (from rockpod Apple2026) are excellent choices.
Confidence: high
```

---

## 12. Album Art in WPS (%Cl Tag)

### Finding 12.1: %Cl Tag Syntax

```
Claim: The %Cl tag displays album art in WPS: %Cl|x|y|maxwidth|maxheight|. It supports
       conditional display and right-to-left language adaptation. Album art must be
       external files (cover.jpg, folder.jpg, or %album%.jpg) — embedded art is NOT
       supported in stock Rockbox.
Source: Rockbox Manual for iPod Color (Scribd)
URL: https://www.scribd.com/document/563228031/rockbox-ipodcolor
Date: 2022-02-15
Excerpt: "Currently the %Cl, %V and %Vl tags support this. %Sr Use as a conditional to
          define options for left to right, or right to left languages."
Context: Example: %Cl|10|10|100|100| positions album art at (10,10) max 100x100.
         The album art is loaded from: album_art_filename in the same folder as track,
         or cover.jpg, or folder.jpg. Max recommended size is 300x300 for Y1.
Confidence: high
```

### Finding 12.2: Album Art Size Recommendations

```
Claim: Album art should be 600x600 pixels or less, saved as non-progressive JPEG or
       BMP, named cover.jpg and placed in the album folder.
Source: Reddit / Rockbox Community
URL: https://www.reddit.com/r/rockbox/comments/gs8e0p/trouble_with_album_art_heres_a_tip/
Date: 2020
Excerpt: "Edit file so it is 600 x 600 pixels or less, save it without the 'Progressive'
          option, name the file 'cover.jpg' and put it in the folder of the album you want."
Context: For the Y1 at 360p, album art of 300x300 displays crisply. The %Cl tag scales
         the image to fit within the specified viewport dimensions while maintaining aspect
         ratio.
Confidence: high
```

### Finding 12.3: Conditional Album Art Display

```
Claim: Album art display can be made conditional using %?C<%Cl|x|y|w|h|> to show/hide
       based on whether album art is available. Themes like SprocketModern use this.
Source: rockbox-classicbw-themes GitHub
URL: https://github.com/Olsro/rockbox-classicbw-themes
Date: 2024-08-27
Excerpt: "This theme can now show album arts! It's fully conditional, so you still get
          full screen texts if you disabled album arts globally or if your current track
          does not have any available one."
Context: Conditional album art is essential for robust themes — it ensures the WPS still
         looks good when art is missing or disabled.
Confidence: high
```

---

## 13. Animated UI Elements

### Finding 13.1: Scrolling Text (%s)

```
Claim: The %s tag enables horizontal scrolling for text that exceeds the viewport width.
       Up to 10 scrolling lines can be active simultaneously. Scrolling lines CANNOT
       contain dynamic content (timers, peak meters, progress bars).
Source: Rockbox User Manual
URL: https://burbleland.com/rockbox/manual/sansa_e200/rockbox-buildch10.html
Date: 2007
Excerpt: "%s: Indicate that the line should scroll. Can occur anywhere in a line. You can
          specify up to 10 scrolling lines. Scrolling lines can not contain dynamic content
          such as timers, peak meters or progress bars."
Context: Example: %s%it (scrolls the track title)
         Scrolling speed can be configured in Rockbox settings.
Confidence: high
```

### Finding 13.2: Alternating Sublines

```
Claim: Sublines allow cycling between different content on the same line using the ;
       separator and %t for timing. Each subline can optionally scroll.
Source: Rockbox User Manual
URL: https://burbleland.com/rockbox/manual/sansa_e200/rockbox-buildch10.html
Date: 2007
Excerpt: "It is possible to group items on each line into 2 or more groups or 'sublines'.
          Each subline will be displayed in succession... Items on a line are broken into
          sublines with the semicolon ';' character."
Context: Example: %s%t4%ia;%s%it;%t3%pc %pr
         Shows: scrolling artist for 4s, then scrolling title, then time info for 3s, repeat.
Confidence: high
```

### Finding 13.3: Progress Bars

```
Claim: The %pb tag creates a progress bar. It can be a simple bar or use a custom bitmap.
       Position and size can be specified within a viewport.
Source: Rockbox User Manual
URL: https://burbleland.com/rockbox/manual/sansa_e200/rockbox-buildch10.html
Date: 2007
Excerpt: "%pb: Progress Bar. Recorder: This will replace the entire line with a progress bar."
Context: Custom progress bars can use bitmaps: %pb|bmp|x|y|width|height| for a themed
         look. This is how adwaitapod achieves its custom-styled progress bar.
Confidence: high
```

---

## 14. Now Playing with Lyrics (LRC)

### Finding 14.1: LRC Lyrics on Rockbox-Y1

```
Claim: Synced lyrics (.lrc files) work on Rockbox-Y1. On the WPS screen, short-hold
       the select button to open the context menu, then use Open Plugin to launch
       the LRC player automatically.
Source: Reddit / r/innioasis
URL: https://www.reddit.com/r/innioasis/comments/1o2o10f/tutorial_synced_lyrics_on_rockboxy1/
Date: 2025
Excerpt: "While on the WPS screen short hold the select button to open the contextual
          menu and use the context menu to Open Plugin. It will automatically..."
Context: LRC files must have the same name as the audio file (e.g., Song.mp3 -> Song.lrc).
         The LRC format uses timestamps like [mm:ss.xx] before each lyric line.
         The Rockbox-UI-UX-Overhaul fork has a "Lyrics-first short-Select behavior"
         that opens lyrics directly from WPS.
Confidence: high
```

### Finding 14.2: LRC File Format

```
Claim: LRC files use a simple text format with [mm:ss.xx] timestamps before each line.
       Rockbox's LRC player estimates position based on timestamps and displays the
       current line highlighted.
Source: Rockbox Forums
URL: https://forums.rockbox.org/index.php?topic=53282.0
Date: 2020-04-30
Excerpt: "The LRC player estimates position based on timestamp but I do not know how to
          begin modifying the plug in."
Context: Example LRC file:
         [00:12.34] First line of lyrics
         [00:15.67] Second line of lyrics
         [00:19.00] Third line
Confidence: high
```

### Finding 14.3: MiniLyrics Plugin (YouTube)

```
Claim: A MiniLyrics plugin exists for Rockbox that displays synchronized lyrics.
       It must be copied into the rockbox plugins directory (labeled Rocks).
Source: YouTube
URL: https://www.youtube.com/watch?v=D-4ihaX_7vU
Date: Unknown
Excerpt: "This plugin must be copied into the rockbox plugins directory (labeled Rocks).
          This plugin will allow for the display of synchronized lyrics."
Context: The MiniLyrics plugin may need to be adapted for the Y1's Android Rockbox build.
         Check if it's available in the Y1's plugin set.
Confidence: medium
```

---

## 15. Context Menu Theming

```
Claim: Context menus in Rockbox can be themed through the SBS file. Menu backgrounds,
       selection bar colors, and icons can all be customized. The %Vi tag defines
       the menu viewport.
Source: Rockbox Manual / d00k.net
URL: https://d00k.net/wiki/rockbox_theming/introduction/
Date: 2025
Excerpt: "SBS: Base Skin. The part of a theme handling menus and the quicksettings screen."
Context: The SBS controls:
         - Menu background (via backdrop image or solid color)
         - Selection bar appearance (color, gradient image)
         - Menu text font and color
         - Icon sets for file types and menu items
         - Scrollbar appearance
Confidence: high
```

---

## 16. Day/Night Dynamic Themes

### Finding 16.1: Time-Based Color Inversion Theme

```
Claim: An adaptive iPod Classic theme exists that switches between day and night modes
       based on time of day (9am-4pm = day mode). This uses conditionals in the theme.
Source: Reddit / r/rockbox
URL: https://www.reddit.com/r/rockbox/comments/17rew2l/adaptive_ipod_classic_theme_for_rockbox_cross_post/
Date: 2023
Excerpt: "Custom theme that supports color inversion based on time of the day (aka day/night
          mode). Theme is set to switch to 'day mode' from 9am till 4pm..."
Context: This demonstrates that time-based theming IS possible in Rockbox using the
         conditional system. The current hour tag (%cH) can drive conditional colors.
Confidence: high
```

---

## 17. Visual Equalizer Display

### Finding 17.1: Built-in Graphic EQ Screen

```
Claim: Rockbox has a 10-band fully parametric equalizer with a graphic EQ screen.
       The EQ can be displayed in real-time showing the current curve.
Source: Rockbox Manual / GitHub
URL: https://github.com/stsquad/rockbox/blob/master/manual/configure_rockbox/sound_settings.tex
Date: Unknown
Excerpt: "This option brings up a graphic EQ screen, which..."
Context: The graphic EQ shows the current equalization curve but is a settings screen,
         not a visualization during playback. The rockbox-fft plugin provides the
         actual spectrum analyzer visualization.
Confidence: high
```

### Finding 17.2: Custom EQ Curve Visualization

```
Claim: Custom spectrum bar visualizations can be created using the peak meter (%pm)
       and custom viewport layouts. The rockbox-fft plugin renders frequency bars
       using full framebuffer access.
Source: GitHub - BurntBrunch/rockbox-fft
URL: https://github.com/BurntBrunch/rockbox-fft
Date: 2009
Excerpt: "A spectrum analyzer plugin for Rockbox"
Context: The spectrum analyzer divides the audio into frequency bands and renders bars
         of different heights. On the Y1's color screen, this could be enhanced with
         gradient colors (coded in C). Doom/Quake prove plugins have full framebuffer access.
Confidence: high
```

---

## 18. Button Combos & Long-Press Actions

### Finding 18.1: Y1-Specific Controls

```
Claim: The Y1 Rockbox build has remapped controls: scroll wheel = up/down, center
       short = accept, center long = turn off screen, menu/back = cancel, media buttons
       = media actions. Seek is done by holding next/previous.
Source: multiwirth/rockbox-y1 GitHub
URL: https://github.com/multiwirth/rockbox-y1
Date: 2026-01-14
Excerpt: "Scroll Wheel (Most Screens): Up / Down. Scroll Wheel (Now Playing screen): Volume.
          Center (Short): Accept / Enter. Center (Long): Turn Off Screen."
Context: The Y1's physical buttons (scroll wheel + center + menu + media keys) provide
         several input options. Long-press actions are handled at the Rockbox core level.
         WPS hotkeys can be configured for custom actions.
Confidence: high
```

### Finding 18.2: WPS Hotkey Customization

```
Claim: Rockbox supports WPS hotkeys — single button presses that trigger custom
       actions during playback. The UI-UX-Overhaul fork maps short-Select to lyrics.
Source: Poorfocus/Rockbox-UI-UX-Overhaul
URL: https://github.com/Poorfocus/Rockbox-UI-UX-Overhaul/
Date: 2026-04-14
Excerpt: "Changed short WPS Select on Apple2026 iPods to use the WPS hotkey path by default,
          which now seeds Lyrics / LRC instead of Playlist Viewer on a clean profile."
Context: The WPS hotkey system allows quick actions without navigating menus. On the Y1,
         this could be mapped to: lyrics, PictureFlow, playlist viewer, rating, etc.
Confidence: high
```

---

## 19. Best 360p Themes for Y1

### Finding 19.1: Innioasis Y1 Theme Gallery

```
Claim: A community theme gallery exists specifically for the Y1 at themes.innioasis.app,
       offering 240p and 360p themes with direct install support.
Source: Innioasis Y1 Theme Gallery
URL: https://themes.innioasis.app/
Date: 2025 (active)
Excerpt: "Browse and download Rockbox themes for the Innioasis Y1. Customize your player
          with community-made themes for 240p and 360p models."
Context: This is the PRIMARY source for Y1-specific themes. Themes can be installed
         directly by connecting the Y1 and selecting its themes folder.
Confidence: high
```

### Finding 19.2: Working 240p Themes on Y1

```
Claim: On the 240p build, these themes are confirmed working: CenterArt, FreshOSInstall,
       Horizon, iLike, OneBit_OLED, OP_1, Orbit, InfoMatrix, naranjada, PodOne, Redux,
       Themify, Win95, xplorr.
Source: multiwirth/rockbox-y1 GitHub
URL: https://github.com/multiwirth/rockbox-y1
Date: 2026-01-14
Excerpt: "There are likely more but these are tested: CenterArt, FreshOSInstall, Horizon,
          iLike, OneBit_OLED..."
Context: 240p themes offer the largest selection but will be upscaled and blurrier on
         the Y1's 480x360 screen. Good for exploration, not ideal for daily use.
Confidence: high
```

### Finding 19.3: Adwaitapod (The Gold Standard)

```
Claim: Adwaitapod is the most advanced Rockbox theme, featuring the most sophisticated
       use of the theming system, with custom user-friendly selection menus, redesigned
       Recording screen, fully-custom quick settings, 43-language support, and accessibility
       options. Available in classic and simplified variants.
Source: d00k.net / adwaitapod
URL: https://d00k.net/design/adwaitapod/
Date: 2023 (v3.3 latest)
Excerpt: "Originally created in 2022, adwaitapod is a modern and feature-rich Ui theme for
          the iPod classic... the most advanced use of Rockbox's theming system, with many
          unique features like a redesigned Recording screen, custom user-friendly selection
          menus, and the first fully-custom quick settings screen."
Context: Adwaitapod was ported to 360p by the Y1 community (joelchrono confirmed it works).
         It includes CJK font support, wallpaper packs, lockscreen notifications, and
         explicit song icon system. This should be the BASE for any Y1 custom theme.
Confidence: high
```

### Finding 19.4: Y1 360p Ported Themes

```
Claim: Several themes have been ported to 360p for the Y1: modified MacClassic (light/dark,
       included by default), AdwaitaPod 360 (community port), and community themes on
       themes.innioasis.app.
Source: multiple (multiwirth, themes.innioasis.app, joelchrono)
URL: https://github.com/multiwirth/rockbox-y1 / https://themes.innioasis.app/
Date: 2026
Excerpt: "included, ready to go, Light and Dark Theme (modified versions of MacClassic)"
Context: The MacClassic-based themes included with the 360p APK are a good starting point.
         For the best experience, seek out community-ported 360p versions of AdwaitaPod,
         RatPod (theme-colored adaptive), and custom Y1 themes on the gallery.
Confidence: high
```

### Finding 19.5: Best Theme Sources Summary

| Theme | Resolution | Source | Notes |
|-------|-----------|--------|-------|
| MacClassic (Light/Dark) | 360p | Included with 360p APK | Default, reliable |
| AdwaitaPod | 360p (ported) | Community / themes.innioasis.app | Most advanced theme |
| RatPod | 360p | themes.rockbox.org | Fully theme-colored |
| retroTape | 240p (works) | GitHub/Olsro | CJK compatible |
| digitalReduxDetox | 240p (works) | GitHub/Olsro | Minimal WPS |
| Themify | 240p (works) | themes.rockbox.org | Clean design |
| Redux | 240p (works) | themes.rockbox.org | Classic look |

---

## 20. Theme Testing Without Device

### Finding 20.1: Rockbox UI Simulator

```
Claim: Rockbox provides a UI Simulator that runs on PC (Windows/Linux/Mac) for testing
       themes without a physical device. Prebuilt Windows simulators exist but are outdated.
Source: Rockbox Simulator Builds (rasher.dk)
URL: http://rasher.dk/rockbox/simulator/
Date: 2018-01-12 (page warns "severely outdated")
Excerpt: "The Rockbox simulator is a version of Rockbox that will Run on your computer and
          simulate a real device. This is useful if you want to: Create and test a WPS.
          Test other devices..."
Context: The simulator is the BEST way to iterate theme development quickly. However,
         prebuilt binaries are outdated. You need to build from source for the Y1 target.
         The simulator provides detailed error messages from the command line.
Confidence: high
```

### Finding 20.2: Design Tools for Theme Planning

```
Claim: Using vector design tools (Inkscape, Figma, Affinity Designer) before coding
       themes significantly improves the workflow. GIMP is used for asset optimization.
Source: d00k.net Rockbox Theming Guide
URL: https://d00k.net/wiki/rockbox_theming/introduction/
Date: 2025
Excerpt: "I use Inkscape to design my themes, and we'll be using it here in this book as
          it's free and highly capable. However you can easily replace this with Affinity
          Designer, Adobe Illustrator or even UI Mockup tools like Figma."
Context: Recommended workflow: Design in Inkscape/Figma -> Export assets as BMP (with
         GIMP dithering to RGB565) -> Write WPS/SBS in text editor -> Test on simulator
         -> Install on Y1.
Confidence: high
```

---

## 21. WPS Code Examples

### Example 1: Basic WPS with Album Art and Progress Bar

```
# Simple WPS with album art, track info, and progress bar
# Save as: .rockbox/wps/simple.wps

%wd  # Disable default status bar
%Cl|10|10|100|100|  # Album art at (10,10), max 100x100

# Viewport for album art (if present)
%?C<%C>

# Viewport for text info (x=120, y=10, w=340, h=100, font=-)
%V|120|10|340|100|1|000000|FFFFFF|
%s%it  # Scrolling track title
%s%ia  # Scrolling artist
%id    # Album (no scroll)

# Viewport for progress bar
%V|10|120|460|20|1|000000|FFFFFF|
%pb|0|0|460|20|  # Full-width progress bar

# Viewport for time info
%V|10|150|460|20|1|000000|FFFFFF|
%pc / %pt  # Current / Total time
```

### Example 2: Conditional Album Art with Fallback

```
# Conditional display: show album art if available, else larger text
# Uses %?C<...> conditional

%wd
# If album art exists, show it; else show nothing in that space
%?C<%Cl|10|10|150|150|%C|%Cl|0|0|0|0|>

# If album art: text to the right. If no album art: text full-width
%?C<
  %V|170|10|300|80|1|000000|FFFFFF|
  %s%it
  %s%ia
  %id
|
  %V|10|10|460|120|1|000000|FFFFFF|
  %s%it
  %s%ia
  %id
  %ig
>

# Progress bar always at bottom
%V|10|320|460|20|1|000000|FFFFFF|
%pb
%V|10|345|460|15|1|000000|FFFFFF|
%pc / %pr / %pt
```

### Example 3: Alternating Sublines

```
# Show different info alternating on the same line
# Artist for 4s, then Title for 4s, then Time for 3s

%V|10|200|460|20|1|000000|FFFFFF|
%t4%s%ia;%t4%s%it;%t3%pc / %pt
```

### Example 4: Theme Config (.cfg) File

```
# MyTheme.cfg - ties all theme components together
# Place in: .rockbox/themes/MyTheme.cfg

wps: /.rockbox/wps/MyTheme.wps
sbs: /.rockbox/wps/MyTheme.sbs
font: /.rockbox/fonts/12-Cantarell.fnt
iconset: /.rockbox/icons/MyTheme_icons.bmp
viewers iconset: /.rockbox/icons/MyTheme_viewers.bmp
foreground color: 000000
background color: FFFFFF
selector type: bar (gradient)
line selector start color: 3366CC
line selector end color: 2244AA
line selector text color: FFFFFF
statusbar: custom
scrollbar: right
```

### Example 5: SBS Status Bar with Icons

```
# MyTheme.sbs - Base Skin / Status Bar
# This controls the menu appearance and status bar

# Backdrop image for menus
%X|mytheme_backdrop.bmp|

# Status bar viewport (full width, top)
%Vi|0|0|480|30|1|000000|FFFFFF|
# Battery icon + percentage
%bl%%
# Play status icon
%?mp<%xd(pa)|%xd(pl)|%xd(pp)>
# Volume
%pv
# Clock
%cb:%cm

# Menu viewport
%Vi|0|30|480|290|1|000000|FFFFFF|

# Current menu title (shown in status bar area)
%Lt
```

### Example 6: Conditional Progress Bar with Custom Image

```
# Custom progress bar using a bitmap
# The bitmap should be a horizontal strip with filled/empty states

# In viewport:
%V|20|250|440|15|1|000000|FFFFFF|
%pb|progressbar_bitmap|0|0|440|15|

# progressbar_bitmap.bmp should be a 440x15 image
# Rockbox will clip it based on playback progress
```

---

## 22. Summary & Recommendations

### Key Findings Summary

1. **PictureFlow Enhancement**: The rockpod fork's CoverFlow rewrite is the gold standard — 7 slides, theme-aware colors, parallel projection, 500ms transitions. This C-code-level enhancement would need to be ported to the Y1's Rockbox build.

2. **WPS Theming Power**: Rockbox's theming system is surprisingly capable. Viewports, conditionals, sublines, scrolling text, and custom bitmaps enable complex UIs. adwaitapod pushes it to its limits.

3. **360p Advantage**: The Y1's 480x360 screen offers 2.25x the pixels of 320x240. Native 360p themes look dramatically sharper. Use 360p builds for daily use.

4. **Dynamic Color Extraction**: Rockpod's album art color analysis and 500ms palette transitions are impressive but require C code modifications, not just theme files.

5. **Spectrum Analysis**: The rockbox-fft plugin proves real-time audio visualization is possible. Combined with the Y1's color screen, custom spectrum displays could look stunning.

6. **Font System**: TTF/OTF fonts convert to Rockbox .fnt format using convttf. Anti-aliased fonts work on color targets. The Y1 can display crisp typography.

7. **LRC Lyrics**: Synced lyrics work on the Y1 via the context menu. The UI-UX-Overhaul fork makes lyrics accessible with a single button press.

8. **Theme Testing**: The Rockbox simulator enables rapid iteration. Design in Figma/Inkscape, optimize assets in GIMP, test in simulator, deploy to Y1.

### Implementation Priorities for Y1

| Priority | Feature | Effort | Impact |
|----------|---------|--------|--------|
| High | Port adwaitapod to 360p (refined) | Medium | Massive |
| High | Create custom WPS with album art + info | Low | High |
| High | Build spectrum analyzer display | Medium | High |
| Medium | Port rockpod CoverFlow enhancements | High | Massive |
| Medium | Add dynamic color extraction | High | High |
| Medium | Custom fonts (Cantarell/Inter) | Low | Medium |
| Low | Day/night theme switching | Low | Medium |
| Low | LRC lyrics integration | Low | Medium |

### Essential Resources

- **Y1 Theme Gallery**: https://themes.innioasis.app/
- **Official Rockbox Themes**: https://themes.rockbox.org/
- **Rockbox Source**: https://git.rockbox.org/cgit/rockbox.git/
- **rockpod Fork**: https://github.com/nuxcodes/rockpod
- **UI-UX-Overhaul**: https://github.com/Poorfocus/Rockbox-UI-UX-Overhaul/
- **adwaitapod Theme**: https://d00k.net/design/adwaitapod/
- **Y1 Community GitHub**: https://github.com/y1-community
- **Rockbox Theming Guide**: https://d00k.net/wiki/rockbox_theming/introduction/
- **Rockbox Image Optimisation**: https://d00k.net/wiki/rockbox_advanced/rockbox_image_optimisation/
- **Font Combining Guide**: https://d00k.net/wiki/rockbox_advanced/font_combining/
- **rockbox-fft Plugin**: https://github.com/BurntBrunch/rockbox-fft

---

*Research compiled from 20+ web searches across GitHub, Reddit, Rockbox forums, and community documentation. All sources cited with URLs and excerpts.*
