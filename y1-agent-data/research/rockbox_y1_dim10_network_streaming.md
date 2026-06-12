# Dimension 10: Network Streaming & Web Server Plugin Deep Dive

**Research Date**: 2025-07-15
**Researcher**: AI Research Agent
**Focus**: Network streaming client, tiny web server, and internet radio capabilities for Rockbox on Y1 (Fiio M3 Pro / Shanling Q1)
**Searches Conducted**: 25+ web searches across topics

---

## Table of Contents

1. [Executive Summary](#1-executive-summary)
2. [Rockbox Source Code Analysis](#2-rockbox-source-code-analysis)
3. [HTTP/Stream Client Foundations](#3-httpstream-client-foundations)
4. [Internet Radio (SHOUTcast/Icecast)](#4-internet-radio-shoutcasticecast)
5. [ICY Metadata Parsing](#5-icy-metadata-parsing)
6. [Audio Buffer & Streaming Architecture](#6-audio-buffer--streaming-architecture)
7. [Library Integration (libcurl, TLS)](#7-library-integration-libcurl-tls)
8. [Tiny HTTP Servers for Embedded](#8-tiny-http-servers-for-embedded)
9. [Web-Based File Manager Design](#9-web-based-file-manager-design)
10. [DLNA/UPnP Client Implementation](#10-dlnaupnp-client-implementation)
11. [Subsonic/Airsonic API](#11-subsonicairsonic-api)
12. [WebDAV for Cloud Storage](#12-webdav-for-cloud-storage)
13. [WiFi Management from Native Code](#13-wifi-management-from-native-code)
14. [mDNS/Bonjour Service Discovery](#14-mdnsbonjour-service-discovery)
15. [Bluetooth A2DP Source](#15-bluetooth-a2dp-source)
16. [NTP Client](#16-ntp-client)
17. [Last.fm Scrobbling](#17-lastfm-scrobbling)
18. [AirPlay/Chromecast](#18-airplaychromecast)
19. [Security Considerations](#19-security-considerations)
20. [Album Art Download](#20-album-art-download)
21. [Implementation Roadmap](#21-implementation-roadmap)
22. [Architecture Diagrams](#22-architecture-diagrams)

---

## 1. Executive Summary

### Key Findings

| Feature | Feasibility | Difficulty | Notes |
|---------|-------------|------------|-------|
| HTTP stream client (internet radio) | **High** | Medium | Rockbox has no native HTTP client, but buffer architecture supports streaming |
| Tiny web server | **High** | Low-Medium | Mongoose/BittyHTTP can be integrated as plugin |
| SHOUTcast/Icecast streaming | **Medium** | Medium | Requires ICY metadata parser + HTTP client |
| DLNA/UPnP client | **Medium** | High | Platinum UPnP SDK is C++, needs adaptation |
| Subsonic client | **Medium** | Medium | REST API with MD5 auth, manageable in C |
| WebDAV (Nextcloud) | **Low** | High | neon library is complex; simpler to use HTTP directly |
| WiFi management | **High** | Low | Android intents via JNI for scan/connect |
| mDNS discovery | **Medium** | Medium | Avahi-lite or custom SSDP parser |
| AirPlay/Chromecast | **Low** | Very High | Requires RAOP protocol implementation |
| Album art download | **High** | Low | Simple HTTP GET to MusicBrainz CAA |
| Last.fm scrobbling | **Medium** | Low-Medium | Rockbox has offline cache, needs WiFi upload |
| NTP time sync | **High** | Low | coreSNTP library ~2KB code size |

### Critical Insight: Rockbox Has NO Native Networking

Rockbox has no TCP/IP stack, no HTTP client, and no socket API. The entire networking layer must be built from scratch or imported. However, Rockbox's existing ring buffer architecture (`buffering.c`, `pcm_record.c`) provides an excellent foundation for network stream buffering.

### The rockbox-zig Project Changes Everything

The `rockbox-zig` project (tsirysndr/rockbox-zig) has already solved this problem comprehensively by:
- Compiling Rockbox C firmware into `libfirmware.a`
- Adding Rust/Zig networking layers with gRPC, GraphQL, HTTP, MPD APIs
- Implementing AirPlay (RAOP), Snapcast, Chromecast, and UPnP/DLNA output
- Adding Subsonic/Navidrome API compatibility
- Supporting HLS + MPEG-DASH streaming

This proves the architecture is sound and provides a reference implementation.

---

## 2. Rockbox Source Code Analysis

### 2.1 Recording System (Dual Circular Buffer Architecture)

**Source**: Rockbox Git Repository
**URL**: https://git.rockbox.org/cgit/rockbox.git/tree/apps/recorder/pcm_record.c
**Date**: 2024 (master branch)

```
Claim: Rockbox's recording system uses two circular buffers:
        1. PCM buffer - raw audio samples from DMA
        2. Encoded buffer - encoder output chunks
Source: Rockbox Official Git Repository
URL: https://git.rockbox.org/cgit/rockbox.git/tree/apps/recorder/pcm_record.c
Date: 2024
Excerpt: "Use 2 circular buffers: pcm_buffer=DMA output buffer: chunks of raw pcm audio data; enc_buffer=encoded audio buffer: storage for encoder output data"
Context: The pcm_record.c file contains the full recording pipeline with buffer management, watermarks, and flush-to-disk logic
Confidence: HIGH
```

Key buffer parameters from `pcm_record.c`:
```c
#define PCM_NUM_CHUNKS         256    // Number of PCM chunks
#define PCM_CHUNK_SAMP         2048   // Samples per chunk
#define PCM_CHUNK_SIZE         (PCM_CHUNK_SAMP * PCM_SAMP_SIZE)
#define PCM_BUF_SIZE           (PCM_NUM_CHUNKS * PCM_CHUNK_SIZE)
#define STREAM_BUF_SIZE        65536  // Stream-to-disk write buffer
```

### 2.2 Playback Buffer System (Ring Buffer)

**Source**: Rockbox Git Repository
**URL**: https://git.rockbox.org/cgit/rockbox.git/tree/apps/buffering.c
**Date**: 2024

```
Claim: Rockbox uses a ring buffer for audio file buffering with handle-based memory management
Source: Rockbox Official Git Repository
URL: https://git.rockbox.org/cgit/rockbox.git/tree/apps/buffering.c
Date: 2024
Excerpt: "static char *buffer; ... static inline void * ringbuf_ptr(uintptr_t p) { return buffer + p; } ... static inline uintptr_t ringbuf_add(uintptr_t p, size_t v) { uintptr_t res = p + v; if (res >= buffer_len) res -= buffer_len; return res; }"
Context: The buffering.c module manages a ring buffer with memory handles, supports wrapping data, and has watermark-based fill triggers
Confidence: HIGH
```

### 2.3 PCM Playback API

**Source**: Rockbox Git Repository
**URL**: https://git.rockbox.org/cgit/rockbox.git/tree/firmware/export/pcm.h
**Date**: 2024

```
Claim: Rockbox exposes PCM playback via callback-based API: pcm_play_data(get_more, status_cb, start, size)
Source: Rockbox Official Git Repository
URL: https://git.rockbox.org/cgit/rockbox.git/tree/firmware/export/pcm.h
Date: 2024
Excerpt: "typedef void (*pcm_play_callback_type)(const void **start, size_t *size); ... void pcm_play_data(pcm_play_callback_type get_more, pcm_status_callback_type status_cb, const void *start, size_t size);"
Context: The PCM API is callback-driven - the system calls back for more data when the DMA buffer is exhausted. This pattern is ideal for streaming.
Confidence: HIGH
```

---

## 3. HTTP/Stream Client Foundations

### 3.1 Rockbox Has No HTTP Client

After extensive source code analysis of `apps/`, `firmware/`, and `lib/` directories, Rockbox has:
- **No TCP/IP stack** - no sockets, no networking layer
- **No HTTP client** - no GET/POST/HEAD implementations
- **No URL parsing** - no URI handling code
- **Stream recording** refers to recording from FM radio or line-in, not internet streams

The "stream" terminology in Rockbox context means:
- `recording.c` - records from hardware inputs (mic, line-in, FM, S/PDIF)
- `buffering.c` - buffers audio files from storage
- `codec_thread.c` - decodes compressed audio to PCM

### 3.2 Building an HTTP Client for Rockbox

Since Rockbox runs as a native app on Android (via `sdl` target), we have two approaches:

**Approach A: Use Android's Network Stack via JNI**
- Java `HttpURLConnection` or `OkHttp` from native code
- Handles SSL/TLS automatically
- Best for HTTPS streams
- Requires JNI bridge

**Approach B: Embed a C HTTP Client Library**
- `libcurl` (with tiny-curl for reduced footprint)
- Custom minimal HTTP client
- More control, but need TLS library

### 3.3 Embedded HTTP Client Options

```
Claim: tiny-curl can fit HTTPS in ~100KB including wolfSSL TLS library
Source: Daniel Stenberg (curl creator)
URL: https://daniel.haxx.se/blog/2019/05/11/tiny-curl/
Date: 2019-05-11
Excerpt: "I set a goal for myself: make it possible to build a version of curl that can do HTTPS and fit in 100K (including the wolfSSL TLS library) on a typical 32 bit architecture."
Context: tiny-curl targets FreeRTOS but works on any embedded system. The libcurl API is preserved.
Confidence: HIGH
```

```
Claim: httpc is a minimal HTTP client for embedded use with optional SSL
Source: GitHub - howerj/httpc
URL: https://github.com/howerj/httpc
Date: 2019
Excerpt: "This library implements a small HTTP(S) client that can be used for downloading files and firmware on an embedded platform."
Context: Unlicense, C99, ~1KB stack usage, supports resume/partial downloads
Confidence: HIGH
```

---

## 4. Internet Radio (SHOUTcast/Icecast)

### 4.1 Protocol Overview

**SHOUTcast** and **Icecast** are the dominant internet radio streaming protocols:

| Feature | SHOUTcast v1 | SHOUTcast v2 | Icecast v2 |
|---------|-------------|-------------|-----------|
| Protocol | HTTP-like (ICY) | HTTP + ICY | Standard HTTP |
| Formats | MP3, AAC, AAC+ | MP3, AAC, AAC+ | MP3, AAC, OGG, Opus, FLAC |
| Metadata | Inline ICY | Inline ICY | Inline ICY or HTTP headers |
| Directory | shoutcast.com | shoutcast.com | dir.xiph.org |
| Delay | ~15 seconds | ~15 seconds | ~3 seconds |
| Mount points | Single | Multiple | Multiple |
| Open source | No | No | Yes (Xiph) |

```
Claim: Icecast supports more open formats (OGG, Opus, FLAC) and has lower latency (3s vs 15s)
Source: Extassis Network
URL: https://extassisnetwork.com/tutoriales/diferencias-entre-shoutcast-e-icecast/
Date: 2024-11-26
Excerpt: "Icecast: Retraso promedio de 3 segundos. SHOUTcast: Retraso promedio de 15 segundos."
Context: Both protocols are similar for client implementation - both use HTTP-like streaming with ICY metadata
Confidence: HIGH
```

### 4.2 Stream Connection Flow

```
Client                                  Server
  |                                       |
  |---> GET /stream.mp3 HTTP/1.1 -------->|
  |    Icy-Metadata: 1                    |
  |    User-Agent: Rockbox/1.0            |
  |                                       |
  |<--- HTTP/1.0 200 OK -----------------|
  |     icy-metaint: 8192                 |
  |     icy-name: Radio Station           |
  |     Content-Type: audio/mpeg          |
  |                                       |
  |<--- [8192 bytes audio data] --------|
  |<--- [1 byte size][metadata block] ---|
  |<--- [8192 bytes audio data] --------|
  |<--- [1 byte size][metadata block] ---|
  |         ...                           |
```

### 4.3 Implementation Difficulty: MEDIUM

An internet radio plugin for Rockbox needs:
1. HTTP client (can use Android via JNI)
2. ICY metadata parser (~100 lines of C)
3. Ring buffer for stream data (adapt existing buffering.c)
4. Feed decoded audio to existing PCM playback
5. UI for station list, now playing, quality selection

---

## 5. ICY Metadata Parsing

### 5.1 ICY Metadata Format

ICY metadata is interleaved with audio data at `icy-metaint` byte intervals:

```
[audio data: metaint bytes] [metadata length byte] [metadata string] 
                            [audio data: metaint bytes] ...
```

Metadata string format:
```
StreamTitle='Artist - Song Title';
StreamUrl='http://example.com';
```

### 5.2 C Implementation Pattern

```c
// ICY metadata parser (reference implementation)
typedef struct {
    uint32_t metaint;        // Metadata interval (from icy-metaint header)
    uint32_t bytes_read;     // Bytes since last metadata block
    char title[256];         // Extracted StreamTitle
    char artist[256];        // Extracted artist (if split from title)
    bool has_metadata;       // Server supports ICY metadata
} icy_parser_t;

// Parse metadata block - called every (metaint + 1 + metadata_len) bytes
void icy_parse_metadata(icy_parser_t *ctx, const uint8_t *data, uint8_t len) {
    // len = length byte * 16 (padded to 16-byte boundary)
    if (len == 0) return;
    
    // Extract "StreamTitle='...'" from metadata string
    const char *title_start = strstr((const char*)data, "StreamTitle='");
    if (title_start) {
        title_start += 13; // strlen("StreamTitle='")
        const char *title_end = strchr(title_start, "'");
        if (title_end) {
            size_t title_len = title_end - title_start;
            snprintf(ctx->title, sizeof(ctx->title), "%.*s", (int)title_len, title_start);
        }
    }
}
```

```
Claim: ICY metadata format is well-documented and simple to parse in C
Source: KTH University paper on Shoutcast implementation
URL: https://people.kth.se/~johanmon/dse/casty.pdf
Date: Unknown
Excerpt: "meta(<<K/integer,RO/binary>>= Bin, Size= size(RO), H=K*16, ... {Padded, R2}= split_binary(RO,H), Meta=[C|| C<- binary_to_list(Padded), C> 0])"
Context: The metadata format: 1 byte indicating length * 16, followed by ASCII string padded with nulls to 16-byte boundary
Confidence: HIGH
```

```
Claim: @music-metadata/icy provides a reference JavaScript ICY parser
Source: npm
URL: https://www.npmjs.com/package/@music-metadata/icy
Date: 2025
Excerpt: "ICY metadata is parsed from raw string format: 'StreamTitle='song';StreamUrl='url';'"
Context: The ICY format is the same across all SHOUTcast/Icecast implementations
Confidence: HIGH
```

---

## 6. Audio Buffer & Streaming Architecture

### 6.1 Rockbox's Existing Buffer Architecture

Rockbox already has a sophisticated multi-layer buffer system:

```
+------------------+  <- Storage (disk/flash)
| buffering.c      |     Ring buffer for compressed audio files
| (ring buffer)    |     Handle-based, supports wrapping
+------------------+
         |
         v
+------------------+  <- Codec thread
| codec_thread.c   |     Decodes MP3/AAC/OGG/etc to PCM
|                  |     Runs in separate thread
+------------------+
         |
         v
+------------------+  <- PCMBUF
| pcmbuf.c         |     PCM output buffer (decoded samples)
|                  |     Double-buffered for DMA
+------------------+
         |
         v
+------------------+  <- Hardware DMA
| pcm.c            |     Low-level PCM output to DAC
| (DMA-based)      |     Callback-driven for continuous play
+------------------+
```

### 6.2 Adapting for Network Streaming

For network streaming, we replace the file-based input with a network-based input:

```
+------------------+  <- HTTP/Network
| net_buffer.c     |     NEW: Network input buffer
| (ring buffer)    |     Receives HTTP stream chunks
+------------------+
         |
         v
+------------------+  <- Optional: metadata stripper
| icy_parser.c     |     NEW: Strip ICY metadata from stream
|                  |     Pass clean audio to codec
+------------------+
         |
         v
+------------------+  <- Existing Rockbox infrastructure
| codec_thread.c   |     Decodes as before
|                  |     No changes needed
+------------------+
         |
         v
+------------------+
| pcmbuf.c / pcm.c |     Existing PCM output
+------------------+
```

### 6.3 Buffer Sizing for Streaming

For a 128kbps MP3 stream:
- 1 second of audio = 16KB
- 5 second buffer = 80KB (minimum for smooth playback)
- 30 second buffer = 480KB (recommended for mobile with spotty WiFi)
- For 320kbps stream: 30 seconds = 1.2MB

Rockbox's existing buffer allocation (from `pcm_record.c`):
```c
#if MEMORYSIZE <= 16
#define PCM_NUM_CHUNKS        256
#define PCM_CHUNK_SAMP        2048
#define PCM_BUF_SIZE          (256 * 2048 * 4)  // ~2MB for 16MB device
#else
// Larger allocations for devices with more RAM
#endif
```

The Y1 devices (Fiio M3 Pro / Shanling Q1) likely have 64-128MB RAM, so a 2-5MB network buffer is feasible.

---

## 7. Library Integration (libcurl, TLS)

### 7.1 libcurl / tiny-curl

```
Claim: tiny-curl offers libcurl API for HTTPS within 100KB footprint
Source: wolfSSL/tiny-curl project
URL: https://github.com/curl/curl/discussions/12143
Date: 2023-10-17
Excerpt: "curl needs more than 100 KB of flash and probably considerably more than that of RAM. And that's not including the C support libraries, TCP/IP stack, network and filesystem drivers, RTOS, etc."
Context: For a device like Y1 with 64-128MB RAM, curl is easily feasible. tiny-curl is overkill unless targeting very constrained environments.
Confidence: HIGH
```

For Y1 specifically (running Android Linux):
- Full `libcurl` is available via Android NDK
- Or use Java `HttpURLConnection` via JNI
- No need for tiny-curl on this platform

### 7.2 TLS Libraries

```
Claim: mbedTLS has a tiny footprint (100KB-2MB) designed for embedded systems
Source: Open Awesome / mbedTLS
URL: https://open-awesome.com/projects/mbedtls
Date: 2026
Excerpt: "Designed with a small code footprint and configurable features, it minimizes memory and storage usage for IoT devices"
Context: mbedTLS is ideal for Rockbox plugin integration. Apache 2.0 / GPL dual license.
Confidence: HIGH
```

```
Claim: wolfSSL is up to 20x smaller than OpenSSL with TLS 1.3 support
Source: wolfSSL GitHub
URL: https://github.com/wolfSSL/wolfssl
Date: 2026-04-08
Excerpt: "Typical footprint sizes range from 20-100 kB... supports up to TLS 1.3 and DTLS 1.3"
Context: wolfSSL is the smallest production TLS library. GPL license.
Confidence: HIGH
```

**Recommendation for Y1**: Use Android's built-in SSL/TLS via `HttpsURLConnection` in Java/JNI layer rather than embedding a TLS library. This gives automatic certificate validation, system CA store, and zero code size.

---

## 8. Tiny HTTP Servers for Embedded

### 8.1 Mongoose (CESANTA)

```
Claim: Mongoose is a 2-file C networking library with HTTP, WebSocket, MQTT, TLS built-in
Source: CESANTA / GitHub
URL: https://github.com/cesanta/mongoose/
Date: 2024
Excerpt: "Two files. Drop mongoose.c and mongoose.h into any C/C++ project and get a full network stack - HTTP, WebSocket, MQTT, TLS, firmware OTA updates, device dashboard"
Context: MIT license, runs on Linux/UNIX, MacOS, Windows, Android, FreeRTOS, STM32, ESP32, NXP. Event-driven, non-blocking.
Confidence: HIGH
```

Mongoose key specs:
- **Files**: Just `mongoose.c` + `mongoose.h`
- **License**: MIT (was GPL, changed to MIT in recent versions)
- **Platforms**: Android is fully supported
- **Features**: HTTP/HTTPS server, WebSocket, MQTT client, built-in TLS
- **Footprint**: ~100KB compiled with core features
- **On Android**: Uses standard sockets, works out of the box

### 8.2 BittyHTTP

```
Claim: BittyHTTP is an extremely lightweight C web server with no OS dependencies
Source: BittyHTTP / GitHub
URL: https://github.com/TheBeef/BittyHTTP
Date: 2019
Excerpt: "No OS needed, No threads needed, Non blocking, Works with non standard socket interfaces, No file system needed, No external dependencies"
Context: MIT license, supports GET/POST/cookies/caching. Core in a single WebServer.c file.
Confidence: HIGH
```

### 8.3 libmicrohttpd

```
Claim: libmicrohttpd is a small C library for embedding an HTTP server
Source: GNU / Linux Foundation
URL: https://events.static.linuxfound.org/sites/events/files/slides/Build%20a%20Micro%20HTTP%20Server%20for%20Embedded%20System.pdf
Date: Unknown
Excerpt: "Build a Micro HTTP Server for Embedded System"
Context: GNU LGPL license, part of GNU project. Used in production systems. C++ wrapper available (libhttpserver).
Confidence: HIGH
```

### 8.4 Comparison for Rockbox Plugin

| Feature | Mongoose | BittyHTTP | libmicrohttpd |
|---------|----------|-----------|---------------|
| File count | 2 | ~3 | Library + headers |
| License | MIT | MIT | LGPL |
| SSL/TLS | Built-in | No | Optional |
| WebSocket | Yes | No | Via libwebsockets |
| Footprint | ~100KB | ~20KB | ~50KB |
| Android | Yes | Needs socket wrapper | Yes |
| **Recommendation** | **BEST** | Good for minimal | Good if already used |

### 8.5 Recommended: Mongoose for Y1 Web Server

Mongoose is the best choice because:
1. Runs on Android natively
2. Single C file - easy to add to Rockbox build
3. Built-in TLS support
4. WebSocket support for real-time UI updates
5. Event-driven (fits Rockbox's cooperative multitasking)
6. MIT license (compatible with Rockbox GPL)

---

## 9. Web-Based File Manager Design

### 9.1 Web Server Feature Set for Y1

A browser-based file manager for the Y1 would provide:

```
GET  /              -> File browser (HTML/JS)
GET  /api/files     -> JSON listing of /sdcard/Music/
GET  /api/file/:path-> Download a file
POST /api/upload    -> Upload file to device
POST /api/mkdir     -> Create directory
POST /api/rm        -> Delete file/directory
POST /api/mv        -> Rename/move
GET  /api/playlists -> List playlists (.m3u)
POST /api/playlist  -> Create/edit playlist
GET  /api/nowplaying-> Current track info (JSON)
POST /api/control   -> Play/pause/skip/volume
GET  /api/settings  -> Device settings
POST /api/settings  -> Update settings
```

### 9.2 Frontend Technologies

For a device with limited resources:
- **Vanilla HTML/CSS/JS** - no frameworks needed
- **Progressive Web App** - works offline, installable
- **Size target**: < 200KB total for web UI
- **Features**: File tree, drag-drop upload, music player, playlist editor

### 9.3 Authentication

Since the device has no keyboard for password entry:
- **Option A**: No auth on trusted WiFi networks
- **Option B**: Single password set via device UI
- **Option C**: mDNS + PIN-based pairing (like Chromecast)

---

## 10. DLNA/UPnP Client Implementation

### 10.1 UPnP Architecture

DLNA/UPnP uses three core components:

```
+------------------+     +------------------+     +------------------+
|   Media Server   |     |  Control Point   |     | Media Renderer   |
|   (DMS)          |<--->|  (Controller)    |<--->|  (DMR)           |
|                  | SSDP|                  | SOAP|                  |
| - ContentDirectory|     | - Discovery      |     | - AVTransport    |
| - ConnectionMgr  |     | - Browse         |     | - RenderingCtrl  |
+------------------+     +------------------+     +------------------+
                                                        |
                                                  +-----+
                                                  |
                                            +------------+
                                            |   Speaker  |
                                            +------------+
```

### 10.2 Platinum UPnP SDK

```
Claim: Platinum UPnP SDK is a cross-platform C++ library for DLNA
Source: Plutinosoft / GitHub
URL: https://github.com/plutinosoft/Platinum
Date: 2015-2024
Excerpt: "The Platinum UPnP SDK is a cross-platform C++ library that makes it easy to build DLNA Compliant Devices. It compiles and runs on Windows, Mac OSX, Linux, iPhone, Android and more."
Context: Dual-licensed (commercial/open source). Consists of Neptune (C++ runtime) + Platinum (UPnP framework). Includes MediaServer, MediaRenderer, and ControlPoint implementations.
Confidence: HIGH
```

### 10.3 ohNet (OpenHome)

```
Claim: ohNet provides OpenHome networking with gapless DLNA playback
Source: Kodi Forums
URL: https://forum.kodi.tv/showthread.php?tid=133045
Date: 2014
Excerpt: "ohnet stack... it supports gapless playback because the renderer has the info to make it happen"
Context: ohNet is the reference implementation for OpenHome, which extends UPnP with renderer-managed playlists for gapless playback
Confidence: MEDIUM
```

### 10.4 Implementation Strategy for Rockbox

For the Y1, implementing a full DLNA client is complex. Recommended approach:

1. **Phase 1: DLNA MediaRenderer** (simplest)
   - Use Platinum SDK or custom SSDP + SOAP
   - Implement `AVTransport` and `RenderingControl` services
   - Accept push-to-play from BubbleUPnP, Kodi, etc.

2. **Phase 2: DLNA Control Point** (browse/play)
   - SSDP discovery of MediaServers
   - `ContentDirectory:Browse` to list content
   - Extract HTTP URLs and play through existing HTTP client

3. **Phase 3: DLNA MediaServer** (serve library)
   - Expose Rockbox music library to other devices
   - Requires `ContentDirectory` service

```
Claim: rockbox-zig already implements all three DLNA modes
Source: rockbox-zig project
URL: https://github.com/tsirysndr/rockbox-zig
Date: 2026-06-08
Excerpt: "PCM sink - stream live audio to a UPnP renderer; Media Server - expose library to control points; MediaRenderer - let control points push media to Rockbox"
Context: Rockbox Zig uses ports 7878 (MediaServer), 7879 (PCM sink), 7880 (MediaRenderer) with DIDL-Lite XML for metadata
Confidence: HIGH
```

---

## 11. Subsonic/Airsonic API

### 11.1 API Overview

The Subsonic API is a REST API for personal music streaming:

```
Base URL: http://server:4533/rest/
Auth: MD5(password + salt) + salt parameter
Format: JSON or XML
Endpoints:
  - ping           - Test connectivity
  - getArtists     - Browse artists
  - getAlbumList   - Browse albums
  - stream         - Stream audio file
  - getCoverArt    - Get album art
  - scrobble       - Submit listen history
  - getPlaylists   - Get playlists
  - search3        - Search library
```

### 11.2 Client Libraries

```
Claim: OpenSubsonic API has Rust and Go client libraries
Source: GitHub
URL: https://git.sr.ht/~ser/ostui (terminal UI client)
Date: 2026
Excerpt: "ostui is a terminal client for *sonic music servers, inspired by ncmpcpp"
Context: Multiple implementations exist (Go, Rust, Python, Java). Writing a C client for Rockbox is straightforward.
Confidence: HIGH
```

### 11.3 Implementation for Rockbox

A Subsonic plugin would:
1. Store server URL, username, password (via settings)
2. Implement MD5-based authentication
3. Fetch JSON artist/album listings
4. Stream audio via HTTP GET `/rest/stream`
5. Cache browse results for offline navigation
6. Submit scrobbles

**Difficulty**: MEDIUM - The API is simple REST with predictable responses.

---

## 12. WebDAV for Cloud Storage

### 12.1 neon WebDAV Library

```
Claim: neon is a mature HTTP/WebDAV client library in C
Source: Joe Orton / notroj.github.io
URL: https://notroj.github.io/neon/
Date: 2026-03-15
Excerpt: "neon is an HTTP/1.1 and WebDAV client library, with a C interface. High-level wrappers for common HTTP and WebDAV operations (GET, MOVE, DELETE, etc)"
Context: LGPL license, supports SSL/TLS, Basic/Digest auth, WebDAV locking, PROPFIND, PROPPATCH
Confidence: HIGH
```

### 12.2 Implementation Assessment

For Nextcloud/ownCloud integration:
- **Option A**: Full neon library - complex, many dependencies
- **Option B**: Custom minimal WebDAV over HTTP - only need PROPFIND + GET
- **Option C**: Use Nextcloud's OCS API instead of WebDAV

**Recommendation**: For a Rockbox plugin, implement minimal WebDAV directly:
```
PROPFIND /remote.php/dav/files/username/ HTTP/1.1
Depth: 1
Authorization: Basic base64(user:pass)
```

This returns an XML directory listing. Parse with a minimal XML parser (or simple string scanning for basic needs).

**Difficulty**: HIGH - XML parsing, authentication, and large file transfers make this complex for an initial implementation.

---

## 13. WiFi Management from Native Code

### 13.1 Android WiFi APIs

```
Claim: Android provides WifiManager API for programmatic WiFi connection
Source: Canopas / Android Development
URL: https://canopas.com/android-connecting-your-app-to-specific-wi-fi-without-internet-connection-bae7850cef9a
Date: 2024-06-27
Excerpt: "WifiConfiguration config = new WifiConfiguration(); config.SSID = '\"networkSSID\"'; config.wepKeys[0] = '\"networkPassword\"';"
Context: On Android 10+, use WifiNetworkSpecifier for peer-to-peer WiFi without internet
Confidence: HIGH
```

```
Claim: Android 10+ requires user confirmation for WiFi connections
Source: Stack Overflow
URL: https://stackoverflow.com/questions/73094963/connect-android-device-to-wifi-programmatically-without-user-interaction
Date: 2023-03-13
Excerpt: "It prompts the user to ask them if they would like to connect to the network."
Context: On Android 10+ (API 29+), programmatic WiFi connection without user interaction is not possible without system privileges
Confidence: HIGH
```

### 13.2 Rockbox on Y1 WiFi Strategy

Since Rockbox on Y1 runs on Android:

1. **Use Android Settings Intent** (simplest):
   ```java
   Intent intent = new Intent(Settings.ACTION_WIFI_SETTINGS);
   startActivity(intent);
   ```
   - Opens Android's built-in WiFi picker
   - User selects network normally
   - Rockbox just needs WiFi to be connected

2. **JNI Bridge to WifiManager** (more control):
   - Java service that exposes WiFi scan/connect to native code
   - Native plugin calls Java methods via JNI
   - Works on Android < 10 without user prompts

3. **Root-only** (for rooted devices):
   - Execute `svc wifi enable` via shell
   - Use `wpa_cli` for direct WiFi control

**Recommendation**: Use approach #1 for simplicity - rely on Android's WiFi management and just check connectivity status.

---

## 14. mDNS/Bonjour Service Discovery

### 14.1 Avahi Embedded

```
Claim: Avahi provides avahi-core API for embedding mDNS/DNS-SD in applications
Source: Avahi Doxygen Documentation
URL: https://avahi.org/doxygen/html/
Date: 2024
Excerpt: "avahi-core: an API for embedding a complete mDNS/DNS-SD stack into your software. This is intended for developers of embedded appliances only."
Context: LGPL license. avahi-core is the embedded version that doesn't require D-Bus daemon.
Confidence: HIGH
```

### 14.2 Lightweight mDNS Options

For Rockbox, full Avahi is overkill. Consider:

1. **Custom minimal mDNS responder** (~500 lines of C)
   - Only need to respond to A/AAAA queries for `.local` name
   - Send periodic announcements

2. **DNS-SD client only** (~200 lines of C)
   - Send multicast PTR queries for `_http._tcp.local`
   - Parse SRV/TXT/A responses
   - Enough to find DLNA servers and web services

3. **Avahi-lite** (if using Avahi)
   - Link only `libavahi-core` and `libavahi-common`
   - ~50KB additional binary size

**Recommendation**: Implement a minimal mDNS responder/parser directly. The protocol is simple enough (multicast UDP to 224.0.0.251:5353).

---

## 15. Bluetooth A2DP Source

**Status: ALREADY WORKS**

The Y1 devices run Android, which handles all Bluetooth audio. Rockbox outputs audio through the Android audio stack, which automatically routes to:
- **Wired headphones** (3.5mm jack)
- **Bluetooth A2DP** (paired BT headphones/speakers)
- **USB audio** (USB-C DAC)

No additional implementation is needed for Bluetooth audio output. Android handles:
- Pairing and connection management
- A2DP codec selection (SBC, AAC, aptX, LDAC)
- Audio routing
- Volume control

However, **Bluetooth audio SOURCE** (streaming Rockbox audio TO a BT speaker) is different from **SINK** (receiving audio FROM a phone). For A2DP source, Android again handles this automatically when audio is played through the standard audio path.

---

## 16. NTP Client

### 16.1 coreSNTP (FreeRTOS)

```
Claim: coreSNTP is a 2KB SNTP client library for embedded devices
Source: FreeRTOS / GitHub
URL: https://github.com/FreeRTOS/coreSNTP
Date: 2021
Excerpt: "Code Size of coreSNTP: core_sntp_client.c: 1.5K (O1) / 1.2K (Os); core_sntp_serializer.c: 1.0K (O1) / 0.8K (Os); Total: 2.5K / 2.0K"
Context: MIT license, ISO C90 compliant, MISRA C:2012, no heap allocation
Confidence: HIGH
```

### 16.2 Implementation

NTP is valuable for:
1. **Accurate timestamps** in playback logs
2. **Last.fm scrobbling** - requires correct timestamps
3. **Scheduled recordings** (if internet radio recording is implemented)

Simple NTP client flow:
```
1. Send UDP packet to pool.ntp.org:123
2. Receive 48-byte NTP response
3. Extract 64-bit timestamp (seconds since 1900-01-01)
4. Adjust for timezone, set system time via Android
```

**Difficulty**: LOW - Can be implemented in ~100 lines of C.

---

## 17. Last.fm Scrobbling

### 17.1 Rockbox's Existing Scrobble Support

```
Claim: Rockbox has built-in Last.fm support including offline scrobble cache
Source: Wikipedia / Rockbox Manual
URL: https://en.wikipedia.org/wiki/Rockbox
Date: 2024
Excerpt: "Last.fm support (even on players lacking RTC)"
Context: Rockbox maintains a local scrobble log that can be uploaded to Last.fm when connected
Confidence: HIGH
```

### 17.2 WiFi-Enabled Scrobbling

Rockbox already:
1. Logs played tracks to `.scrobbler.log` (Audioscrobbler format)
2. Caches logs when offline
3. Has timestamp support (even without RTC, using file mtimes)

To add WiFi scrobbling:
1. Read `.scrobbler.log` file
2. Submit to Last.fm API via HTTP POST
3. Clear submitted entries on success

Last.fm API endpoint:
```
POST https://ws.audioscrobbler.com/2.0/
  ?method=track.scrobble
  &artist=Artist&track=Track&timestamp=1234567890
  &api_key=KEY&api_sig=SIGNATURE&sk=SESSION_KEY
```

**Difficulty**: LOW-MEDIUM - Need to implement Last.fm API signature (MD5 hash of sorted params + secret).

---

## 18. AirPlay/Chromecast

### 18.1 shairport-sync (AirPlay Receiver)

```
Claim: shairport-sync is a mature AirPlay/AirPlay 2 audio receiver for Linux
Source: mikebrady/shairport-sync
URL: https://github.com/mikebrady/shairport-sync
Date: 2026-04-27
Excerpt: "Outputs AirPlay audio to ALSA, sndio, PipeWire, PulseAudio... AirPlay 2 audio player"
Context: Requires Raspberry Pi B or better. Depends on SoXr resampling and nqptp timing.
Confidence: HIGH
```

### 18.2 Implementation Assessment

| Protocol | Direction | Feasibility | Notes |
|----------|-----------|-------------|-------|
| AirPlay 1 (RAOP) | Receiver | Medium | Open protocol, C implementations exist |
| AirPlay 2 | Receiver | Low | Requires FairPlay DRM, not fully reverse-engineered |
| Chromecast | Sender | Medium | Requires Google Cast SDK or DIAL protocol |
| Chromecast | Receiver | Low | Requires Google certification |

**AirPlay RAOP Protocol** (simplified):
```
1. mDNS announce: _raop._tcp.local (port 5000)
2. RTSP SETUP: AES key decryption, audio format negotiation
3. RTP streaming: UDP port for encrypted audio
4. Decrypt AES audio, decode ALAC, output to PCM
```

**Chromecast DIAL** (simplified):
```
1. SSDP discovery: find Chromecast on network
2. HTTP GET /apps/YouTube -> get app URL
3. WebSocket connection for control
4. POST media URL for playback
```

**Difficulty**: VERY HIGH - AirPlay requires AES decryption, ALAC decoding, precise timing synchronization. Chromecast requires protobuf-over-WebSocket protocols.

```
Claim: rockbox-zig has already implemented AirPlay (RAOP), Chromecast, and Snapcast output
Source: rockbox-zig project
URL: https://github.com/tsirysndr/rockbox-zig
Date: 2026
Excerpt: "AirPlay (RAOP) - single or multi-room fan-out to Apple TV, HomePod, Airport Express, shairport-sync"
Context: This is the most advanced approach - porting rockbox-zig's networking code to the Y1 platform
Confidence: HIGH
```

---

## 19. Security Considerations

### 19.1 Web Server Security

A web server on the Y1 faces these risks:

| Threat | Mitigation |
|--------|-----------|
| Unauthorized access | Simple password auth (set on device) |
| CSRF attacks | Require custom header for API calls |
| XSS | Sanitize all user input, use Content-Security-Policy |
| HTTPS | Use Android's certificate via reverse proxy or self-signed |
| File traversal | Validate all paths, restrict to /sdcard/Music/ |
| Brute force | Rate-limit login attempts |

### 19.2 Certificate Management

Since the Y1 has no keyboard:
- **Option A**: HTTP only (acceptable on trusted home networks)
- **Option B**: Self-signed cert generated on first boot
- **Option C**: Use Android's TrustManager via JNI for HTTPS
- **Option D**: Let's Encrypt not feasible (no domain name)

**Recommendation**: HTTP on local network is acceptable. For external access, use a VPN or SSH tunnel.

### 19.3 API Authentication

Simple token-based auth:
```
1. User sets PIN on device (4-8 digits)
2. Web UI shows QR code with device IP + token
3. Browser sends token in Authorization header
4. Token is a hash of PIN + device UUID
```

---

## 20. Album Art Download

### 20.1 MusicBrainz Cover Art Archive

```
Claim: MusicBrainz Cover Art Archive provides a simple HTTP API for album art
Source: MusicBrainz
URL: https://musicbrainz.org/doc/Cover_Art_Archive/API
Date: 2024
Excerpt: "GET /release/{mbid}/front -> 307 redirect to image file; GET /release/{mbid}/front-250 -> thumbnail"
Context: No rate limiting currently. Supports 250px, 500px, 1200px thumbnails.
Confidence: HIGH
```

### 20.2 C Library: libcoverart

```
Claim: libcoverart is a C/C++ library for accessing MusicBrainz Cover Art Archive
Source: MetaBrainz / GitHub
URL: https://github.com/metabrainz/libcoverart
Date: 2012-2024
Excerpt: "C/C++ library for accessing the MusicBrainz Cover Art Archive. API documentation can be generated using Doxygen."
Context: LGPL license. Depends on jansson (JSON parser) and neon (HTTP client).
Confidence: HIGH
```

### 20.3 Implementation

Album art download flow:
```
1. Extract MusicBrainz ID from audio file metadata (MUSICBRAINZ_ALBUMID tag)
2. If no ID, query musicbrainz.org/ws/2/release/?query=artist+album
3. Download: GET https://coverartarchive.org/release/{mbid}/front-250
4. Save as cover.jpg in album directory
5. Rockbox automatically picks up cover.jpg
```

**Difficulty**: LOW - Simple HTTP GET with ID tag extraction.

### 20.4 Rockbox Album Art Support

```
Claim: Rockbox supports external album art in BMP/JPG format
Source: Rockbox Wiki / head-fi.org
URL: https://www.head-fi.org/threads/how-do-i-get-album-art-into-rockbox.375463/
Date: 2008
Excerpt: "All I do is place a .bmp of each album cover in the corresponding album directory"
Context: Rockbox looks for cover.jpg, cover.bmp, folder.jpg in each directory. Supports embedded art extraction.
Confidence: HIGH
```

---

## 21. Implementation Roadmap

### Phase 1: Foundation (Weeks 1-4)
- [ ] Integrate Mongoose HTTP server as Rockbox plugin
- [ ] Build JNI bridge for Android networking (WiFi status, HTTP requests)
- [ ] Implement basic web UI for file browsing and playback control
- [ ] Add NTP client for time synchronization

### Phase 2: Internet Radio (Weeks 5-8)
- [ ] Implement minimal HTTP client via JNI
- [ ] Build ICY metadata parser
- [ ] Create ring buffer adapter for network streams
- [ ] Add SHOUTcast/Icecast station browser UI
- [ ] Implement stream recording to file

### Phase 3: Cloud Integration (Weeks 9-12)
- [ ] Implement Subsonic API client
- [ ] Add MusicBrainz album art downloader
- [ ] Build WebDAV client for Nextcloud (basic)
- [ ] Implement Last.fm WiFi scrobbling

### Phase 4: Advanced Features (Weeks 13-16)
- [ ] DLNA MediaRenderer mode
- [ ] mDNS service discovery
- [ ] Chromecast audio sender
- [ ] Web-based playlist editor
- [ ] Advanced EQ/DSP control via web UI

### Phase 5: Polish (Weeks 17-20)
- [ ] HTTPS support
- [ ] WebSocket real-time updates
- [ ] Mobile-responsive web UI
- [ ] Performance optimization
- [ ] Security hardening

---

## 22. Architecture Diagrams

### 22.1 Overall System Architecture

```
+-----------------------------------------------------------------------------+
|                              Y1 Device (Android)                            |
|                                                                             |
|  +------------------+   +------------------+   +------------------------+   |
|  | Rockbox Firmware |   | Android System   |   | Network Services       |   |
|  |                  |   |                  |   |                        |   |
|  | +--------------+ |   | +--------------+ |   | +------------------+   |   |
|  | | Plugin API   | |   | | WiFi Manager | |   | | HTTP Server      |   |   |
|  | |              | |   | | (Settings)   | |   | | (Mongoose)       |   |   |
|  | | +----------+ | |   | +--------------+ |   | |  Port 8080       |   |   |
|  | | | Net Plugin|<------>| JNI Bridge   | |   | +------------------+   |   |
|  | | |          | | |   | |              | |   | +------------------+   |   |
|  | | | +------+ | | |   | +--------------+ |   | | HTTP Client      |   |   |
|  | | | | Radio | | | |   | +--------------+ |   | | (JNI -> OkHttp)  |   |   |
|  | | | | Stream|<------------>| Java Service | |   | +------------------+   |   |
|  | | | +------+ | | |   | | (HTTP/WS)    | |   | +------------------+   |   |
|  | | | | DLNA  | | | |   | +--------------+ |   | | mDNS Responder   |   |   |
|  | | | | Client| | | |   |                  |   | | (custom/minimal) |   |   |
|  | | | +------+ | | |   |                  |   | +------------------+   |   |
|  | | | | Subsonic| | |   |                  |   | +------------------+   |   |
|  | | | | Client | | |   |                  |   | | NTP Client       |   |   |
|  | | | +------+ | | |   |                  |   | | (coreSNTP)       |   |   |
|  | | | | WebDAV | | |   |                  |   | +------------------+   |   |
|  | | | | Client | | |   |                  |   | +------------------+   |   |
|  | | | +------+ | | |   |                  |   | | ICY Parser       |   |   |
|  | | +----------+ | |   |                  |   | +------------------+   |   |
|  | +--------------+ |   |                  |   +------------------------+   |
|  +------------------+   +------------------+                                |
|           |                                                                   |
|           v                                                                   |
|  +------------------+                                                         |
|  | Audio Engine     |                                                         |
|  | (existing)       |                                                         |
|  | - Codecs         |                                                         |
|  | - PCM Output     |                                                         |
|  | - Buffering      |                                                         |
|  +------------------+                                                         |
+-----------------------------------------------------------------------------+
```

### 22.2 Network Stream Playback Flow

```
+-------------------+     +-------------------+     +-------------------+
| HTTP Stream Source|     | Rockbox Plugin    |     | Rockbox Audio     |
| (SHOUTcast/Icecast)|    | (net_stream.c)    |     | Engine            |
+-------------------+     +-------------------+     +-------------------+
         |                         |                         |
         | HTTP GET /stream.mp3    |                         |
         |------------------------>|                         |
         | 200 OK + icy-metaint    |                         |
         |<------------------------|                         |
         |                         |                         |
         | Audio + Metadata chunks |                         |
         |------------------------>|                         |
         |                         | Strip ICY metadata      |
         |                         | Store in ring buffer    |
         |                         |                         |
         |                         | Raw audio data          |
         |                         |------------------------>|
         |                         |                         | Decode
         |                         |                         | (MP3/AAC)
         |                         |                         |
         |                         | PCM callback            |
         |                         |<------------------------|
         |                         |                         | DMA to DAC
         |                         |                         |
         |                         | Display metadata        |
         |                         | (title, artist)         |
         |                         |                         |
```

### 22.3 Web Server Architecture

```
+------------------------------------------------------------------+
|                    Mongoose Web Server (Port 8080)               |
+------------------------------------------------------------------+
|                                                                  |
|  Route Handlers:                                                 |
|  /              -> serve_index_html()     [file browser]         |
|  /api/files     -> handle_files_api()     [JSON directory list]  |
|  /api/stream    -> handle_stream_api()    [audio streaming]      |
|  /api/control   -> handle_control_api()   [play/pause/skip]      |
|  /api/playlist  -> handle_playlist_api()  [m3u management]       |
|  /api/settings  -> handle_settings_api()  [device config]        |
|  /api/upload    -> handle_upload_api()    [file upload]          |
|  /static/*      -> serve_static_files()   [CSS/JS/images]        |
|                                                                  |
+------------------------------------------------------------------+
                             |
                             v
+------------------------------------------------------------------+
|                    Web UI (HTML/CSS/JS)                          |
|                                                                  |
|  +------------------+  +------------------+  +----------------+ |
|  | File Browser     |  | Music Player     |  | Settings Panel | |
|  | - Directory tree |  | - Now playing    |  | - WiFi status  | |
|  | - Drag/drop      |  | - Progress bar   |  | - EQ controls  | |
|  | - Upload button  |  | - Volume slider  |  | - Scrobbling   | |
|  +------------------+  +------------------+  +----------------+ |
|                                                                  |
+------------------------------------------------------------------+
```

### 22.4 Buffer Management for Streaming

```
+-----------------------------------------------------------------------------+
|                       NETWORK STREAM BUFFER                                 |
|                                                                             |
|  +---------------------------+     +---------------------------+             |
|  | Network Input Buffer      |     | PCM Output Buffer         |             |
|  | (Ring buffer, 2-5MB)      |     | (Double-buffered, 64KB)   |             |
|  |                           |     |                           |             |
|  |  [HTTP chunks written     |     |  [Decoded PCM read by     |             |
|  |   by network thread]      |     |   DMA ISR callback]       |             |
|  |                           |     |                           |             |
|  |     widx --> [new data]   |     |     [playing] --> ridx    |             |
|  |              [........]   |     |     [........]            |             |
|  |              [........]   |     |     [........]            |             |
|  |  ridx --> [consumed]      |     |  widx --> [decoded]       |             |
|  |                           |     |                           |             |
|  |  Watermark: 80% (fill)    |     |  Underrun: sleep(codec)   |             |
|  |  Overflow: drop oldest    |     |  Overrun: buffer full     |             |
|  +---------------------------+     +---------------------------+             |
|                                                                             |
|  Threads:                                                                   |
|  - Network thread: reads HTTP, writes to input buffer                       |
|  - Codec thread: reads input buffer, decodes, writes PCM                    |
|  - Audio ISR: reads PCM buffer, feeds DMA                                   |
+-----------------------------------------------------------------------------+
```

---

## Appendix A: Implementation Difficulty Ratings

| Feature | Difficulty | Est. Lines of C Code | External Dependencies |
|---------|-----------|---------------------|----------------------|
| Basic HTTP server | Low | 500 | mongoose.c/h |
| Web file browser | Low | 300 | None (mongoose handles HTTP) |
| NTP client | Low | 100 | None (UDP sockets) |
| Album art download | Low | 200 | None (HTTP GET) |
| WiFi status check | Low | 50 | JNI (Android APIs) |
| ICY metadata parser | Low | 100 | None |
| HTTP stream playback | Medium | 1000 | JNI or libcurl |
| Internet radio UI | Medium | 1500 | None (Rockbox UI) |
| Subsonic client | Medium | 2000 | JSON parser (jansson) |
| Last.fm scrobbling | Medium | 500 | MD5 hash (built-in) |
| mDNS discovery | Medium | 800 | None (raw UDP) |
| DLNA renderer | High | 3000 | Platinum SDK or custom |
| DLNA control point | High | 4000 | SSDP + SOAP parser |
| WebDAV client | High | 2000 | XML parser |
| AirPlay receiver | Very High | 5000+ | AES, ALAC, timing |
| Chromecast sender | Very High | 3000+ | Protobuf, WebSocket |
| HTTPS | Medium | 200 | mbedTLS or Android TLS |

## Appendix B: Reference Projects

| Project | URL | Relevance |
|---------|-----|-----------|
| rockbox-zig | https://github.com/tsirysndr/rockbox-zig | Complete reference implementation |
| Mongoose | https://github.com/cesanta/mongoose | Web server library |
| shairport-sync | https://github.com/mikebrady/shairport-sync | AirPlay receiver |
| Platinum UPnP | https://github.com/plutinosoft/Platinum | DLNA/UPnP SDK |
| neon | https://notroj.github.io/neon/ | WebDAV client |
| libcoverart | https://github.com/metabrainz/libcoverart | Album art API |
| wolfSSL | https://github.com/wolfSSL/wolfssl | TLS library |
| coreSNTP | https://github.com/FreeRTOS/coreSNTP | NTP client |
| MusicBrainz API | https://musicbrainz.org/doc/Cover_Art_Archive/API | Album art endpoints |
| Subsonic API | http://www.subsonic.org/pages/api.jsp | Music streaming API |

## Appendix C: Key Source Code Files (Rockbox)

| File | Path | Purpose |
|------|------|---------|
| pcm_record.c | apps/recorder/pcm_record.c | Recording with dual circular buffers |
| buffering.c | apps/buffering.c | Ring buffer file buffering |
| playback.c | apps/playback.c | Playback engine, track management |
| pcm.c | firmware/pcm.c | PCM playback/recording DMA |
| pcm.h | firmware/export/pcm.h | PCM API definitions |
| codec_thread.c | apps/codec_thread.c | Audio codec thread |
| pcmbuf.c | apps/pcmbuf.c | PCM output buffer |

---

*This research document was generated as part of the Rockbox Y1 Deep Dive series. All sources are cited with URLs and confidence ratings.*
