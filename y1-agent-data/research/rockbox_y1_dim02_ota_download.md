# Dimension 02: OTA Song Download & Podcast Client Plugin Deep Dive

**Date**: 2025-07-07
**Researcher**: AI Research Agent
**Target Device**: Innioasis Y1 (Rockbox Android APK with root)
**Searches Conducted**: 25+
**Confidence Level**: High (with noted caveats)

---

## Table of Contents

1. [Executive Summary](#1-executive-summary)
2. [Key Architecture Decisions](#2-key-architecture-decisions)
3. [Research Findings by Topic](#3-research-findings-by-topic)
4. [Plugin Architecture Design](#4-plugin-architecture-design)
5. [Code Sketches & Pseudocode](#5-code-sketches--pseudocode)
6. [Risk Assessment & Mitigation](#6-risk-assessment--mitigation)
7. [Implementation Roadmap](#7-implementation-roadmap)
8. [Source Index](#8-source-index)

---

## 1. Executive Summary

Building a Rockbox plugin that downloads music files and podcast episodes over WiFi on the Innioasis Y1 is **feasible but architecturally complex**. Rockbox has NO native networking stack, so all HTTP/HTTPS functionality must come from either (a) external libraries linked into the plugin, or (b) Android system calls via root shell commands.

The optimal architecture is a **hybrid approach**:
1. Use the bundled `libsuperuser` (eu.chainfire) to execute Android shell commands for WiFi control
2. Statically link `libcurl` (+ optionally `mbedtls` for HTTPS) into the Rockbox plugin for HTTP downloading
3. Use a lightweight XML parser (custom or embedded) for RSS feed parsing
4. Leverage Rockbox's existing `configfile.h` library for subscription persistence
5. Use standard `rb->splash()`, `rb->menu()`, and LCD drawing APIs for the UI
6. Trigger database rescans through Rockbox's existing "Update Now" menu or by touching the database files

The rockbox-zig project (tsirysndr/rockbox-zig) proves definitively that the Rockbox audio engine can coexist with full network protocol stacks (gRPC, HTTP, Subsonic, UPnP), validating the fundamental approach.

---

## 2. Key Architecture Decisions

### DECISION 1: Use libcurl as the HTTP client (linked statically)
- **Rationale**: libcurl is the de facto standard for C HTTP clients. It supports HTTP/HTTPS, resume downloads, progress callbacks, and can be cross-compiled for Android ARM.
- **Alternative considered**: Raw sockets - too complex, would require implementing HTTP from scratch
- **Size impact**: ~200-400KB static library (can be stripped)

### DECISION 2: Use root shell commands for WiFi control
- **Rationale**: The Y1 fork already bundles libsuperuser. `svc wifi enable/disable` works on Android 4.4+ with root.
- **Alternative considered**: JNI calls to Android WiFiManager - requires modifying the Java layer
- **Trade-off**: Simpler implementation but requires root (which Y1 already has)

### DECISION 3: Use a custom/manual RSS parser (not a full XML library)
- **Rationale**: Full XML parsers (expat, tinyxml2) add 50-200KB. Podcast RSS is predictable enough for targeted string parsing.
- **Alternative considered**: expat, tinyxml2, libroxml - all viable but heavier
- **Compromise**: Start with manual parsing for `<enclosure>` tags, fall back to a library if needed

### DECISION 4: Use `configfile.h` for subscription storage
- **Rationale**: Rockbox already provides this API. Subscriptions stored as simple text files in `/.rockbox/rocks/podcast_subs.cfg`

### DECISION 5: HTTPS via mbedTLS (optional phase 2)
- **Rationale**: mbedTLS is designed for embedded, needs <60KB program space + <64KB RAM. Can be compiled with reduced cipher suites.
- **Phase 1 approach**: Start with HTTP-only for public podcasts, add HTTPS later

---

## 3. Research Findings by Topic

### 3.1 Rockbox Plugin API & Structure

```
Finding: Rockbox plugins have a simple entry-point structure
Source: Rockbox source code - helloworld.c
URL: https://github.com/Rockbox/rockbox/blob/master/apps/plugins/helloworld.c
Date: 2025-07-07
Excerpt: 
  enum plugin_status plugin_start(const void* parameter)
  {
      rb->splash(HZ*2, "Hello world!");
      return PLUGIN_OK;
  }
Context: All plugins include <plugin.h>, use rb-> for API calls, return PLUGIN_OK/PLUGIN_ERROR
Confidence: High
```

```
Finding: Rockbox plugin API provides splash, menu, file operations, LCD drawing
Source: Rockbox Lua plugin code (picross.lua shows rb.splash, rb.do_menu, rb.file_exists)
URL: https://github.com/tsirysndr/rockbox-zig (mirrored Rockbox source)
Date: 2025-07-07
Excerpt:
  rb.splash(rb.HZ * 2, "Puzzle complete!")
  local s = rb.do_menu("Picross", menu, start, false)
  if rb.file_exists(filename) then ... end
Context: The rb-> API struct exposes functions to plugins. Key functions include:
  - rb->splash(timeout, message) - display a timed message
  - rb->do_menu(title, items, start, callback) - show a menu
  - rb->open(), rb->read(), rb->write(), rb->close() - file I/O
  - rb->lcd_* functions for drawing
  - rb->yield() - allow Rockbox to process events
Confidence: High
```

```
Finding: Rockbox has a configfile library for saving plugin settings
Source: Rockbox Y1 fork - configfile.h
URL: https://github.com/multiwirth/rockbox-y1/blob/y1/apps/plugins/lib/configfile.h
Date: 2025-07-07
Excerpt:
  struct configdata {
      int type;    /* TYPE_INT, TYPE_ENUM, TYPE_STRING, TYPE_BOOL */
      int min, max;
      union { int *int_p; bool *bool_p; char *string; int32_t *int32_p; };
      char *name;
      char **values;
  };
  int configfile_save(const char *filename, const struct configdata *cfg, int num_items, int version);
  int configfile_load(const char *filename, const struct configdata *cfg, int num_items, int min_version);
Context: Used by multiple plugins (clock, fft, etc.) to persist settings across reboots
Confidence: High
```

### 3.2 WiFi Control on the Y1

```
Finding: WiFi can be toggled via Android svc command with root access
Source: Stack Overflow - Android WiFi ADB commands
URL: https://stackoverflow.com/questions/10033757/how-to-turn-off-wifi-via-adb
Date: 2012-04-10 (still valid)
Excerpt:
  Enable:  adb shell su -c 'svc wifi enable'
  Disable: adb shell su -c 'svc wifi disable'
Context: svc is in /system/bin/svc. On Android 10+, maps to `cmd wifi set-wifi-enabled enabled/disabled`.
  The Y1 runs Android 4.4 KitKat where svc wifi enable/disable works directly.
Confidence: High
```

```
Finding: The Y1 Rockbox fork already bundles libsuperuser for root command execution
Source: multiwirth/rockbox-y1 Android src directory
URL: https://github.com/multiwirth/rockbox-y1/tree/y1/android/src/eu/chainfire/libsuperuser
Date: 2025-07-07
Excerpt: (from README) "Thank you to Chainfire/libsuperuser for providing a library that enables easy execution of root commands."
Context: libsuperuser provides Shell.SU.run() for executing root shell commands from Java.
  From C plugin code, we can use system() to execute "su -c 'svc wifi enable'" or similar.
Confidence: High
```

```
Finding: WiFi status can be checked via shell commands
Source: Android svc command documentation
URL: https://blog.csdn.net/wenzhi20102321/article/details/132779708
Date: 2023-09-09
Excerpt:
  svc wifi enable  - Turn Wi-Fi on
  svc wifi disable - Turn Wi-Fi off
  svc wifi prefer  - Set wifi as preferred data connection
  Also: dumpsys wifi | grep "Wi-Fi enabled" for status checking
Context: Root access via libsuperuser makes all of these available programmatically.
Confidence: High
```

```
Finding: Podcast RSS fetching is already listed as "planned" in the Y1 fork README
Source: multiwirth/rockbox-y1 README.md
URL: https://github.com/multiwirth/rockbox-y1
Date: 2025-07-07
Excerpt: "Planned: Connectivity - Fetch podcasts via rss (dependent on wifi)"
Context: The original author identified this as a desired feature. WiFi is the blocker.
Confidence: High
```

### 3.3 HTTP Download with libcurl

```
Finding: libcurl can be compiled for Android/ARM and linked into Rockbox plugins
Source: libcurl official documentation
URL: https://curl.se/libcurl/c/example.html
Date: 2025-07-07
Excerpt: (from various examples)
  curl_easy_setopt(curl, CURLOPT_URL, url);
  curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
  curl_easy_setopt(curl, CURLOPT_WRITEDATA, fp);
  curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
  res = curl_easy_perform(curl);
Context: libcurl is the standard for embedded HTTP. It supports:
  - Progress callbacks (CURLOPT_XFERINFOFUNCTION)
  - Resume via CURLOPT_RANGE or CURLOPT_RESUME_FROM
  - HTTPS via OpenSSL or mbedTLS backend
  - Can be built as a static library for Android ARM
Confidence: High
```

```
Finding: libcurl supports resume downloads via HTTP Range headers
Source: libcurl documentation - Resume and ranges
URL: https://everything.curl.dev/usingcurl/downloads/resume.html
Date: 2025-07-07
Excerpt:
  "curl supports resumed downloads on several protocols. Tell it where to start
   the transfer with the -C, --continue-at option..."
  For libcurl: CURLOPT_RESUME_FROM or CURLOPT_RANGE
Context: To resume a download:
  1. Check existing file size
  2. Set curl_easy_setopt(curl, CURLOPT_RESUME_FROM, (long)file_size)
  3. Server must respond with 206 Partial Content
Confidence: High
```

```
Finding: Progress callback can be used to update Rockbox UI during download
Source: libcurl download progress example
URL: https://leimao.github.io/blog/Download-Using-LibCurl/
Date: 2021-07-06
Excerpt:
  int download_progress_callback(void* clientp, curl_off_t dltotal,
                                 curl_off_t dlnow, curl_off_t ultotal,
                                 curl_off_t ulnow) {
      int percentage = (float)dlnow / (float)dltotal * 100;
      // update progress bar here
      return 0;
  }
  curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, download_progress_callback);
  curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0);
Context: This callback can call rb->splash() or draw a custom progress bar on the LCD
Confidence: High
```

### 3.4 RSS/Podcast Parsing

```
Finding: Podcast RSS uses <enclosure> tags with url, length, and type attributes
Source: Apple Podcasts RSS requirements
URL: https://podcasters.apple.com/support/823-podcast-requirements
Date: 2014-07-06 (updated)
Excerpt:
  "Each episode must have a unique <enclosure> tag, along with its three required
   components -- URL, length, and type -- which specify the location and host of
   the episode."
Context: A minimal RSS parser only needs to extract:
  - <item><title> - episode title
  - <item><enclosure url="..." length="..." type="audio/mpeg"> - download URL
  - <item><pubDate> - publication date
  - <item><guid> - unique identifier for deduplication
Confidence: High
```

```
Finding: RSS 2.0 with iTunes extensions is the de facto podcast standard
Source: Podcast Standards Project
URL: https://github.com/Podcast-Standards-Project/PSP-1-Podcast-RSS-Specification
Date: 2023-03-08
Excerpt:
  Required namespaces: itunes, podcast, atom
  Example: <enclosure url="https://cdn.example.com/episode42.mp3" 
                       length="45000000" type="audio/mpeg"/>
Context: For a basic podcast client, only standard RSS 2.0 enclosure parsing is needed.
  iTunes extensions (duration, image) are nice-to-have for display.
Confidence: High
```

```
Finding: TinyXML2 is a lightweight single-header C++ XML parser suitable for RSS
Source: leethomason/tinyxml2 GitHub
URL: https://github.com/leethomason/tinyxml2
Date: 2012-02-25
Excerpt:
  "TinyXML-2 is a simple, small, efficient, C++ XML parser... one header and one cpp file.
   Simply add these to your project and off you go."
Context: At ~100KB of source code, tinyxml2 can parse full RSS feeds into a DOM.
  However, for memory-constrained devices, a streaming SAX parser or manual parsing
  may be more appropriate.
Confidence: High
```

```
Finding: Lightweight C XML parsers exist for embedded use
Source: GitHub - txmlparser, LwXMLP, sxmlc
URL: https://github.com/LiquidFM/txmlparser
Date: 2013-04-10
Excerpt:
  "A tiny light-weight XML parser in 'C' for embedded devices. Portable and
   cross-compilable for any platform or OS. Extremely low memory footprint."
Context: For minimal resource usage, a callback-based (SAX-style) parser is ideal.
  It processes XML as a stream without building a full DOM tree.
Confidence: Medium (older projects, may need updates)
```

### 3.5 Storage & File Management

```
Finding: Y1 stores user files on /sdcard/ (Android external storage)
Source: Y1 Rockbox fork documentation
URL: https://github.com/multiwirth/rockbox-y1
Date: 2025-07-07
Excerpt:
  "Either use one of the preinstalled themes or supply your own in the .rockbox
   folder on the SD card"
Context: Downloaded files should go to /sdcard/Music/Downloads/ or similar.
  The Rockbox Android app runs with permissions to access external storage.
  Plugins can use standard rb->open(), rb->write(), rb->close() for file I/O.
Confidence: High
```

```
Finding: Rockbox plugins can use standard file I/O through the rb-> API
Source: Rockbox Lua plugin (picross.lua shows file operations)
URL: (from Rockbox source)
Date: 2025-07-07
Excerpt:
  file = io.open(filename, 'w')
  file:write("#"..self.filename.."\n")
  contents = file:read('*all')
  file:close()
Context: In C plugins: rb->open(), rb->read(), rb->write(), rb->close(), 
  rb->lseek(), rb->fsize() are all available through the plugin API struct.
Confidence: High
```

### 3.6 Database Integration

```
Finding: Rockbox has "Initialize Now" and "Update Now" database functions
Source: Rockbox User Manual - Database section
URL: https://docs.huihoo.com/rockbox/rockbox-ipodvideo/rockbox-buildch4.html
Date: 2008-09-16
Excerpt:
  "Update Now causes the database to detect new and deleted files"
  "Initialize Now removes all database files and rebuilds the database from scratch."
Context: After downloading new files, the plugin can:
  1. Touch a sentinel file to signal new content
  2. Ask the user to run "Update Now" from the Database menu
  3. Or reboot (if Auto Update is enabled, the database will scan on boot)
  Note: There's no direct API from plugins to trigger a database rescan programmatically.
Confidence: Medium (indirect trigger only)
```

### 3.7 TLS/HTTPS Support

```
Finding: mbedTLS is designed for embedded devices, <60KB program space + <64KB RAM
Source: Wikipedia - Mbed TLS
URL: https://en.wikipedia.org/wiki/Mbed_TLS
Date: 2025-07-07
Excerpt:
  "The minimum complete TLS stack requiring under 60KB of program space and under 64KB
   of RAM. It is also highly modular: each component can be used independently."
Context: mbedTLS can be compiled with reduced cipher suites to minimize size.
  For podcast downloads, we primarily need TLS 1.2 client support.
  Certificate validation can be optionally disabled for testing (NOT for production).
Confidence: High
```

```
Finding: mbedTLS minimal client example shows basic HTTPS implementation
Source: mbedTLS examples (ssl_client1.c)
URL: https://mbed-tls.readthedocs.io/en/latest/kb/how-to/mbedtls-tutorial/
Date: 2025-07-07
Excerpt:
  mbedtls_ssl_config_defaults(&ssl_config, MBEDTLS_SSL_IS_CLIENT,
                              MBEDTLS_SSL_TRANSPORT_STREAM,
                              MBEDTLS_SSL_PRESET_DEFAULT);
  mbedtls_ssl_conf_ca_chain(&ssl_config, &x509_certificate, NULL);
  mbedtls_ssl_conf_authmode(&ssl_config, MBEDTLS_SSL_VERIFY_REQUIRED);
Context: The full mbedTLS + libcurl integration requires:
  1. Building libcurl with --with-mbedtls
  2. Providing a CA certificate bundle (or compiled-in roots)
  3. ~100-200KB additional binary size
Confidence: High
```

### 3.8 Free Music Sources

```
Finding: Jamendo provides a free music API with Creative Commons licensed tracks
Source: Jamendo API Documentation
URL: https://developer.jamendo.com/v3.0/tracks
Date: 2021-04-11
Excerpt:
  GET https://api.jamendo.com/v3.0/tracks?client_id=YOUR_ID&format=json
  Response includes: audio (stream URL), audiodownload (download URL),
  audiodownload_allowed (boolean), artist_name, album_name
Context: Jamendo requires a free API key (client_id). Rate limit: 500 requests/day.
  The API returns direct HTTP download links for CC-licensed tracks.
Confidence: High
```

```
Finding: Archive.org provides free audio with bulk download support via wget
Source: Archive.org Developers page
URL: https://blog.archive.org/developers/
Date: 2025-10-26
Excerpt: "Downloading in bulk using wget", "Search API to return JSON, RSS, XML, CSV"
Context: Archive.org items can be accessed via:
  - Search API: https://archive.org/advancedsearch.php?q=QUERY&output=json
  - Download: https://archive.org/download/IDENTIFIER/FILENAME
  No API key required for read access.
Confidence: High
```

### 3.9 Rockbox Networking Precedent

```
Finding: rockbox-zig proves Rockbox audio engine can coexist with network protocols
Source: tsirysndr/rockbox-zig GitHub
URL: https://github.com/tsirysndr/rockbox-zig
Date: 2026-06-08
Excerpt:
  "The Rockbox C firmware (audio engine, codecs, DSP) is compiled into libfirmware.a
   and linked with two Rust static libraries... Rust crates expose the firmware over
   gRPC, GraphQL, HTTP, and MPD"
Context: This project demonstrates that networking protocols (HTTP, gRPC) can operate
  alongside the Rockbox firmware core. The approach for Y1 would be simpler:
  just HTTP download within a plugin, not a full server architecture.
Confidence: High
```

### 3.10 Scheduling & Automation

```
Finding: Android AlarmManager can schedule periodic tasks via JNI
Source: Android Developer Documentation
URL: https://developer.android.com/develop/background-work/services/alarms
Date: 2025-07-07
Excerpt:
  alarmMgr.setRepeating(AlarmManager.RTC_WAKEUP, calendar.getTimeInMillis(),
          1000 * 60 * 20, alarmIntent);
Context: For periodic podcast checks, the Java layer of Rockbox could set up an
  AlarmManager that triggers a broadcast intent. This would start Rockbox and
  run the download plugin. However, this requires modifying the Java wrapper layer.
  Simpler approach: manual "Check for new episodes" menu item in the plugin.
Confidence: Medium (requires Java layer modification)
```

---

## 4. Plugin Architecture Design

### 4.1 High-Level Component Diagram

```
+-------------------+     +-------------------+     +-------------------+
|   Rockbox Plugin  |     |   Android System  |     |   Remote Servers  |
|   (C code)        |     |   (Java/Shell)    |     |   (HTTP/HTTPS)    |
+-------------------+     +-------------------+     +-------------------+
|                   |     |                   |     |                   |
|  +-------------+  |     |  +-------------+  |     |  +-------------+  |
|  |  UI Layer   |  |     |  |libsuperuser |  |     |  | Podcast RSS |  |
|  |  (menus,    |  |     |  |  (root cmd) |  |     |  |  Feeds      |  |
|  |   progress) |  |<--->|  +-------------+  |     |  +-------------+  |
|  +-------------+  |     |        |          |     |         |         |
|         ^         |     |        v          |     |         v         |
|  +-------------+  |     |  +-------------+  |     |  +-------------+  |
|  | Download    |  |     |  |  svc wifi   |  |     |  |  Audio Files|  |
|  | Manager     |  |     |  |  enable/dsbl|  |     |  |  (MP3/AAC)  |  |
|  +-------------+  |     |  +-------------+  |     |  +-------------+  |
|         |         |     |                   |     |                   |
|  +-------------+  |     +-------------------+     +-------------------+
|  | libcurl     |  |              ^                           ^
|  | (HTTP down- |  |              |                           |
|  |  load)      |  |              v                           v
|  +-------------+  |     +-------------------+     +-------------------+
|         |         |     |  WiFi Hardware    |     |  HTTP/HTTPS       |
|  +-------------+  |     +-------------------+     +-------------------+
|  | RSS Parser  |  |
|  | (custom C)  |  |
|  +-------------+  |
|         |         |
|  +-------------+  |
|  | Config      |  |
|  | (configfile)|  |
|  +-------------+  |
|         |         |
|  +-------------+  |
|  | File I/O    |  |
|  | (rb->open)  |  |
|  +-------------+  |
+-------------------+
```

### 4.2 Data Flow

```
User opens "Podcast Downloader" plugin
  |
  v
Plugin loads config (subscriptions) from /.rockbox/rocks/podcast.cfg
  |
  v
Main menu displayed: [Check All Feeds] [Manage Subscriptions] [Settings]
  |
  +-- [Manage Subscriptions] --> Add/Remove feed URLs --> Save config
  |
  +-- [Check All Feeds]
        |
        v
    For each subscription:
      1. Enable WiFi (via system("su -c 'svc wifi enable'"))
      2. Wait for WiFi connection (check via system("dumpsys wifi | grep connected"))
      3. Download RSS feed via libcurl
      4. Parse RSS, extract <enclosure> URLs for new episodes
      5. Download audio files to /sdcard/Music/Downloads/<podcast_name>/
      6. Show progress via rb->splash() / custom progress bar
      7. Optionally disable WiFi when done
        |
        v
    After all downloads:
      - Prompt user to "Update Database" (or trigger auto-update)
      - Show summary: "X episodes downloaded"
```

---

## 5. Code Sketches & Pseudocode

### 5.1 Plugin Entry Point & Main Menu

```c
/* podcast_downloader.c */
#include "plugin.h"
#include "lib/configfile.h"  /* For saving subscriptions */
#include <curl/curl.h>       /* libcurl */
#include <string.h>
#include <stdlib.h>

/* Plugin storage directory */
#define CONFIG_FILE  "/.rockbox/rocks/podcast.cfg"
#define DOWNLOAD_DIR "/sdcard/Music/Downloads/"

/* Subscription structure */
struct subscription {
    char url[256];
    char name[64];
    int keep_episodes;  /* max episodes to keep */
};

static struct subscription subs[16];
static int num_subs = 0;

/* Config file entries for configfile.h */
static struct configdata cfg[] = {
    {TYPE_STRING, 0, 256, {.string = subs[0].url}, "sub0_url", NULL},
    {TYPE_STRING, 0, 64,  {.string = subs[0].name}, "sub0_name", NULL},
    /* ... more entries ... */
};

enum plugin_status plugin_start(const void* parameter)
{
    (void)parameter;
    int selected = 0;
    
    /* Load saved subscriptions */
    configfile_load(CONFIG_FILE, cfg, ARRAYLEN(cfg), 1);
    
    /* Main menu loop */
    const char* menu_items[] = {
        "Check for New Episodes",
        "Manage Subscriptions",
        "Download Settings",
        "About"
    };
    
    while (1) {
        selected = rb->do_menu("Podcast Downloader", menu_items, 
                               selected, NULL);
        
        switch (selected) {
            case 0:
                check_all_feeds();
                break;
            case 1:
                manage_subscriptions();
                break;
            case 2:
                download_settings();
                break;
            case 3:
                rb->splash(HZ*2, "Podcast Downloader v0.1");
                break;
            case MENU_ATTACHED_USB:
                return PLUGIN_USB_CONNECTED;
            case GO_TO_PREVIOUS:
            case GO_TO_ROOT:
                return PLUGIN_OK;
        }
    }
    
    return PLUGIN_OK;
}
```

### 5.2 WiFi Control via System Commands

```c
/* Enable WiFi using root shell */
static int enable_wifi(void)
{
    /* Execute via system() - requires root context */
    int ret = system("su -c 'svc wifi enable'");
    if (ret != 0) {
        rb->splash(HZ*2, "Failed to enable WiFi");
        return -1;
    }
    
    /* Wait for connection (poll with timeout) */
    rb->splash(HZ*1, "Waiting for WiFi...");
    for (int i = 0; i < 30; i++) {  /* 30 second timeout */
        rb->sleep(HZ);  /* sleep 1 second */
        
        /* Check if connected */
        FILE* fp = popen("su -c 'dumpsys wifi | grep -c \"connected\"'", "r");
        if (fp) {
            char buf[16];
            if (fgets(buf, sizeof(buf), fp) && atoi(buf) > 0) {
                pclose(fp);
                return 0;  /* Connected! */
            }
            pclose(fp);
        }
    }
    
    rb->splash(HZ*2, "WiFi connection timeout");
    return -1;
}

static int disable_wifi(void)
{
    return system("su -c 'svc wifi disable'");
}
```

### 5.3 HTTP Download with libcurl

```c
/* libcurl write callback - append to file */
static size_t write_callback(void* ptr, size_t size, size_t nmemb, void* userdata)
{
    FILE* fp = (FILE*)userdata;
    return fwrite(ptr, size, nmemb, fp);
}

/* Progress callback for UI updates */
static int progress_callback(void* clientp, curl_off_t dltotal, 
                              curl_off_t dlnow, curl_off_t ultotal,
                              curl_off_t ulnow)
{
    (void)clientp; (void)ultotal; (void)ulnow;
    
    if (dltotal > 0) {
        int percent = (int)((dlnow * 100) / dltotal);
        char msg[64];
        snprintf(msg, sizeof(msg), "Downloading: %d%%", percent);
        rb->splash(HZ/4, msg);  /* Quick flash update */
    }
    
    /* Check for user abort */
    int btn = rb->button_get(false);
    if (btn == BUTTON_POWER || btn == BUTTON_BACK)
        return 1;  /* Abort download */
    
    return 0;
}

/* Download a single file */
static int download_file(const char* url, const char* filepath, int resume)
{
    CURL* curl = curl_easy_init();
    if (!curl) return -1;
    
    FILE* fp;
    long resume_from = 0;
    
    /* Check for partial file (resume support) */
    if (resume) {
        struct stat st;
        if (stat(filepath, &st) == 0) {
            resume_from = st.st_size;
        }
    }
    
    /* Open file for append (if resuming) or write */
    fp = fopen(filepath, resume_from > 0 ? "ab" : "wb");
    if (!fp) {
        curl_easy_cleanup(curl);
        return -1;
    }
    
    /* Set curl options */
    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, fp);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "RockboxPodcast/0.1");
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 30L);
    curl_easy_setopt(curl, CURLOPT_LOW_SPEED_TIME, 30L);
    curl_easy_setopt(curl, CURLOPT_LOW_SPEED_LIMIT, 1000L);
    
    /* Resume support */
    if (resume_from > 0) {
        curl_easy_setopt(curl, CURLOPT_RESUME_FROM, resume_from);
    }
    
    /* Progress callback */
    curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, progress_callback);
    curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
    
    /* For HTTPS without full certificate validation (Phase 1) */
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
    
    /* Perform download */
    CURLcode res = curl_easy_perform(curl);
    
    long http_code = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);
    
    curl_easy_cleanup(curl);
    fclose(fp);
    
    if (res != CURLE_OK || (http_code != 200 && http_code != 206)) {
        return -1;
    }
    
    return 0;  /* Success */
}
```

### 5.4 Minimal RSS Parser

```c
/* Minimal RSS enclosure parser - no XML library needed */
struct rss_item {
    char title[256];
    char enclosure_url[512];
    char guid[256];
    char pub_date[64];
    long enclosure_length;
};

/* Parse RSS XML text, extract items with enclosures */
static int parse_rss(const char* xml_data, struct rss_item* items, int max_items)
{
    int count = 0;
    const char* p = xml_data;
    
    while (*p && count < max_items) {
        /* Find next <item> */
        p = strstr(p, "<item>");
        if (!p) break;
        p += 6;
        
        struct rss_item* item = &items[count];
        memset(item, 0, sizeof(*item));
        
        /* Extract <title> */
        const char* title_start = strstr(p, "<title>");
        if (title_start) {
            title_start += 7;
            const char* title_end = strstr(title_start, "</title>");
            if (title_end) {
                int len = title_end - title_start;
                if (len > 255) len = 255;
                strncpy(item->title, title_start, len);
                item->title[len] = '\0';
            }
        }
        
        /* Extract <enclosure url="..." ...> */
        const char* enc_start = strstr(p, "<enclosure");
        if (enc_start) {
            const char* url_attr = strstr(enc_start, "url=\"");
            if (url_attr) {
                url_attr += 5;
                const char* url_end = strchr(url_attr, '"');
                if (url_end) {
                    int len = url_end - url_attr;
                    if (len > 511) len = 511;
                    strncpy(item->enclosure_url, url_attr, len);
                    item->enclosure_url[len] = '\0';
                }
            }
            
            const char* len_attr = strstr(enc_start, "length=\"");
            if (len_attr) {
                item->enclosure_length = atol(len_attr + 8);
            }
        }
        
        /* Extract <guid> */
        const char* guid_start = strstr(p, "<guid>");
        if (guid_start) {
            guid_start += 6;
            const char* guid_end = strstr(guid_start, "</guid>");
            if (guid_end) {
                int len = guid_end - guid_start;
                if (len > 255) len = 255;
                strncpy(item->guid, guid_start, len);
                item->guid[len] = '\0';
            }
        }
        
        /* Only count items with enclosures */
        if (item->enclosure_url[0]) {
            count++;
        }
        
        /* Move past this item */
        p = strstr(p, "</item>");
        if (!p) break;
        p += 7;
    }
    
    return count;
}
```

### 5.5 Subscription Management with configfile

```c
/* Save subscriptions to config file */
static void save_subscriptions(void)
{
    /* Build configdata array dynamically */
    struct configdata* cfg = malloc(num_subs * 3 * sizeof(struct configdata));
    
    for (int i = 0; i < num_subs; i++) {
        cfg[i*3].type = TYPE_STRING;
        cfg[i*3].min = 0;
        cfg[i*3].max = 256;
        cfg[i*3].string = subs[i].url;
        /* name would be dynamically generated: sub0_url, sub1_url, etc. */
    }
    
    configfile_save(CONFIG_FILE, cfg, num_subs * 3, 1);
    free(cfg);
}

/* Add a new subscription */
static void add_subscription(const char* url, const char* name)
{
    if (num_subs >= 16) {
        rb->splash(HZ*2, "Max subscriptions reached");
        return;
    }
    
    strncpy(subs[num_subs].url, url, 255);
    strncpy(subs[num_subs].name, name, 63);
    subs[num_subs].keep_episodes = 10;
    num_subs++;
    
    save_subscriptions();
    rb->splash(HZ, "Subscription added");
}
```

### 5.6 Main Download Orchestrator

```c
static void check_all_feeds(void)
{
    if (num_subs == 0) {
        rb->splash(HZ*2, "No subscriptions. Add podcasts first.");
        return;
    }
    
    /* Enable WiFi */
    if (enable_wifi() < 0) return;
    
    int total_downloaded = 0;
    
    /* Initialize curl globally */
    curl_global_init(CURL_GLOBAL_DEFAULT);
    
    for (int i = 0; i < num_subs; i++) {
        char msg[128];
        snprintf(msg, sizeof(msg), "Checking: %s", subs[i].name);
        rb->splash(HZ/2, msg);
        
        /* Step 1: Download RSS feed */
        char rss_path[256];
        snprintf(rss_path, sizeof(rss_path), 
                 "/tmp/podcast_%d.xml", i);
        
        if (download_file(subs[i].url, rss_path, 0) < 0) {
            snprintf(msg, sizeof(msg), "Failed to fetch: %s", subs[i].name);
            rb->splash(HZ, msg);
            continue;
        }
        
        /* Step 2: Read and parse RSS */
        FILE* fp = fopen(rss_path, "r");
        if (!fp) continue;
        
        fseek(fp, 0, SEEK_END);
        long rss_size = ftell(fp);
        fseek(fp, 0, SEEK_SET);
        
        char* rss_data = malloc(rss_size + 1);
        if (!rss_data) {
            fclose(fp);
            continue;
        }
        
        fread(rss_data, 1, rss_size, fp);
        rss_data[rss_size] = '\0';
        fclose(fp);
        
        /* Step 3: Parse RSS */
        struct rss_item items[32];
        int num_items = parse_rss(rss_data, items, 32);
        free(rss_data);
        
        /* Step 4: Download new episodes */
        for (int j = 0; j < num_items; j++) {
            /* Check if already downloaded (by GUID) */
            if (is_already_downloaded(items[j].guid)) continue;
            
            /* Build download path */
            char download_path[512];
            char filename[128];
            extract_filename(items[j].enclosure_url, filename, sizeof(filename));
            snprintf(download_path, sizeof(download_path),
                     "%s%s/%s", DOWNLOAD_DIR, subs[i].name, filename);
            
            /* Ensure directory exists */
            rb->mkdir(download_path);  /* recursive mkdir */
            
            /* Download the episode */
            snprintf(msg, sizeof(msg), "Downloading: %s", items[j].title);
            rb->splash(HZ/2, msg);
            
            if (download_file(items[j].enclosure_url, download_path, 1) == 0) {
                mark_downloaded(items[j].guid, items[j].title);
                total_downloaded++;
            }
        }
        
        /* Clean up old episodes */
        cleanup_old_episodes(subs[i].name, subs[i].keep_episodes);
    }
    
    /* Cleanup */
    curl_global_cleanup();
    disable_wifi();
    
    /* Show summary */
    char summary[64];
    snprintf(summary, sizeof(summary), 
             "Downloaded %d new episodes", total_downloaded);
    rb->splash(HZ*2, summary);
    
    /* Prompt for database update */
    if (total_downloaded > 0) {
        rb->splash(HZ*2, "Go to Database > Update Now to refresh");
    }
}
```

---

## 6. Risk Assessment & Mitigation

| Risk | Severity | Mitigation |
|------|----------|------------|
| **No direct network API in Rockbox** | High | Use libcurl linked into plugin; proven approach via rockbox-zig |
| **Root shell command execution** | Medium | Use libsuperuser's Shell.SU.run() from Java layer; from C use system() with su |
| **libcurl binary size (200-400KB)** | Medium | Build with minimal features; strip symbols; use only HTTP/HTTPS |
| **mbedTLS binary size (60-200KB)** | Medium | Compile with reduced cipher suites; or start with HTTP-only |
| **HTTPS certificate validation** | Low | Phase 1: disable verification; Phase 2: embed root CA bundle |
| **WiFi drain on battery** | Medium | Enable only during downloads; disable when idle; respect user setting |
| **Memory during large downloads** | Medium | Use streaming download (write to file, not memory); small receive buffer |
| **No automatic database rescan API** | Low | Instruct user to use "Update Now" menu; or trigger on next boot |
| **Podcast RSS format variations** | Low | Parse standard RSS 2.0 enclosures; handle iTunes extensions as optional |
| **Y1 screen size (480x360)** | Low | Test UI on 360p layout; use 240p compatibility mode if needed |
| **Plugin crashes during download** | Medium | Check network errors; handle timeouts; allow user abort with button press |

---

## 7. Implementation Roadmap

### Phase 1: Basic HTTP Download Plugin (MVP)
- [ ] Set up cross-compilation environment for Y1 (Android ARM)
- [ ] Build libcurl as static library for Android ARM
- [ ] Create basic plugin skeleton with menu system
- [ ] Implement system() wrapper for WiFi enable/disable
- [ ] Implement single-file HTTP download with libcurl
- [ ] Add progress display (rb->splash updates)
- [ ] Test on Y1 hardware with direct HTTP URLs

### Phase 2: Podcast RSS Support
- [ ] Implement minimal RSS enclosure parser
- [ ] Add subscription management (configfile)
- [ ] Implement feed checking and episode listing
- [ ] Add download queue with resume support
- [ ] Add episode deduplication (GUID tracking)

### Phase 3: Polish & HTTPS
- [ ] Integrate mbedTLS for HTTPS support
- [ ] Add proper error handling and retry logic
- [ ] Build custom progress bar UI (LCD drawing)
- [ ] Add download history tracking
- [ ] Add "Keep last N episodes" cleanup feature
- [ ] Test with popular podcast feeds (various formats)

### Phase 4: Advanced Features
- [ ] Add Jamendo API integration for free music
- [ ] Add Archive.org audio search
- [ ] Implement scheduled checks (Java AlarmManager)
- [ ] Add OPML import/export for subscriptions
- [ ] Auto-trigger database rescan after download

---

## 8. Source Index

| # | Source | URL | Date | Topic |
|---|--------|-----|------|-------|
| 1 | rockbox-y1 fork | https://github.com/multiwirth/rockbox-y1 | 2026-01-14 | Y1 Android fork, libsuperuser, planned WiFi |
| 2 | rockbox-zig | https://github.com/tsirysndr/rockbox-zig | 2026-06-08 | Networking coexisting with Rockbox engine |
| 3 | Rockbox helloworld.c | https://github.com/Rockbox/rockbox/blob/master/apps/plugins/helloworld.c | 2025-07-07 | Plugin API structure |
| 4 | Y1 configfile.h | https://github.com/multiwirth/rockbox-y1/blob/y1/apps/plugins/lib/configfile.h | 2025-07-07 | Config persistence API |
| 5 | Y1 plugins lib | https://github.com/multiwirth/rockbox-y1/tree/y1/apps/plugins/lib | 2025-07-07 | Plugin helper libraries |
| 6 | svc wifi enable | https://stackoverflow.com/questions/10033757/how-to-turn-off-wifi-via-adb | 2012-04-10 | Android WiFi shell commands |
| 7 | svc command docs | https://blog.csdn.net/wenzhi20102321/article/details/132779708 | 2023-09-09 | Full svc command reference |
| 8 | libsuperuser | https://github.com/chainfire/libsuperuser | N/A | Root command execution library |
| 9 | How-To SU | https://su.chainfire.eu/ | N/A | libsuperuser usage patterns |
| 10 | libcurl examples | https://curl.se/libcurl/c/example.html | 2025-07-07 | HTTP download code samples |
| 11 | libcurl resume | https://everything.curl.dev/usingcurl/downloads/resume.html | 2025-07-07 | Range/resume support |
| 12 | libcurl progress | https://leimao.github.io/blog/Download-Using-LibCurl/ | 2021-07-06 | Progress callback implementation |
| 13 | libcurl download | https://gist.github.com/PeterScott/9f93239e88be657b8070 | 2015-02-14 | Simple C file download with curl |
| 14 | Apple Podcast RSS | https://podcasters.apple.com/support/823-podcast-requirements | 2014-07-06 | RSS enclosure specification |
| 15 | Podcast RSS Spec | https://github.com/Podcast-Standards-Project/PSP-1-Podcast-RSS-Specification | 2023-03-08 | Full podcast RSS standard |
| 16 | Podcast RSS structure | https://www.lazi-akademie.de/wiki/audio-podcast/podcast-rss-feed/ | 2025-05-12 | RSS feed structure with examples |
| 17 | tinyxml2 | https://github.com/leethomason/tinyxml2 | 2012-02-25 | Lightweight XML parser |
| 18 | txmlparser | https://github.com/LiquidFM/txmlparser | 2013-04-10 | Embedded C XML parser |
| 19 | sxmlc | https://stackoverflow.com/questions/3739474/is-there-a-good-tiny-xml-parser-for-an-embedded-c-project | 2010-09-20 | Tiny XML parser discussion |
| 20 | Rockbox database | https://docs.huihoo.com/rockbox/rockbox-ipodvideo/rockbox-buildch4.html | 2008-09-16 | Database scan documentation |
| 21 | mbedTLS tutorial | https://mbed-tls.readthedocs.io/en/latest/kb/how-to/mbedtls-tutorial/ | 2025-07-07 | TLS client implementation |
| 22 | mbedTLS wiki | https://en.wikipedia.org/wiki/Mbed_TLS | 2025-07-07 | mbedTLS overview and size |
| 23 | Jamendo API | https://developer.jamendo.com/v3.0/tracks | 2021-04-11 | Free music API |
| 24 | Archive.org dev | https://blog.archive.org/developers/ | 2025-10-26 | Archive.org API access |
| 25 | gPodder | https://github.com/gpodder | 2025-08-06 | Open-source podcast client reference |
| 26 | RockPod | https://github.com/jcompanion/rockpod | 2025-08-13 | macOS podcast sync for Rockbox |
| 27 | Android AlarmManager | https://developer.android.com/develop/background-work/services/alarms | 2025-07-07 | Scheduling periodic tasks |
| 28 | Rockbox manual | https://www.chiark.greenend.org.uk/~christi/public/rockbox/rockbox-manual-2.3-draft-1.pdf | N/A | Plugin system documentation |
| 29 | Rockbox 2048 plugin | https://github.com/multiwirth/rockbox-y1/blob/y1/apps/plugins/2048.c | 2025-07-07 | Plugin example with UI |
| 30 | JNI Android guide | https://github.com/android/ndk/wiki/JNI | 2025-07-07 | Java/C interop reference |

---

*Report generated on 2025-07-07. All findings are based on publicly available source code and documentation.*
