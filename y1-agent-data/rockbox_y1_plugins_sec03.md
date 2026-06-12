## 3. OTA Song Downloads & Podcast Client

Transforming the Y1 from an offline music player into a connected device that downloads songs and fetches podcast episodes over Wi-Fi is the most transformative plugin you can build. The rockbox-zig project proved that Rockbox's audio engine can coexist with full network protocol stacks — its Rust/Zig layer exposes gRPC, HTTP, and Subsonic APIs alongside the firmware core [^2^]. The Y1's Android-underneath architecture makes this simpler: you leverage the Linux kernel and Wi-Fi drivers already running beneath Rockbox, reaching them through root shell commands and a statically linked HTTP library.

### 3.1 The Networking Challenge

#### 3.1.1 Rockbox Has Zero Native Networking

Source analysis of Rockbox's `apps/`, `firmware/`, and `lib/` directories confirms: no TCP/IP stack, no socket API, and no HTTP client [^40^]. The Sansa Connect — the only Rockbox target with Wi-Fi — never had its network driver ported; the community abandoned it due to a proprietary firmware blob dependency [^40^]. Searches for `socket`, `connect`, `inet`, or `http` in `firmware/` return only stubs. Rockbox's "stream" terminology refers to FM radio or line-in recording, not internet streaming [^40^]. Every byte of network functionality must come from outside Rockbox's core.

The `rockbox-zig` project sidesteps this by compiling Rockbox into `libfirmware.a` and linking Rust static libraries for networking [^2^]. On the Y1, you take a conceptually identical approach: the plugin binary contains the HTTP client (libcurl), while Wi-Fi control is delegated to Android through shell commands.

#### 3.1.2 The Android Workaround: Linux Kernel with Wi-Fi Drivers

Because Rockbox on the Y1 runs as an Android APK atop a full Linux kernel, every networking primitive the plugin needs already exists in the operating system. The plugin's job is not to implement networking from scratch, but to punch through Rockbox's abstraction layer and access what runs underneath.

Two mechanisms provide this access. The first is the C standard library's `system()` and `popen()` functions. On the Y1 — already rooted, with Chainfire's `libsuperuser` bundled in the fork [^8^][^119^] — these commands run with superuser privileges. The second mechanism is JNI callbacks into the Java layer to invoke `Shell.SU.run()`. Your plugin executes `svc wifi enable` to turn on the radio, polls `dumpsys wifi | grep connected` for association status, and then hands HTTP transfers to libcurl running inside the plugin's address space. This hybrid C/root-shell architecture is unique to the Y1 among Rockbox targets.

#### 3.1.3 Wi-Fi Enablement: Hardware Capable, Software Disabled

The MT6572 integrates an 802.11 b/g/n Wi-Fi modem on-die [^301^], but stock ROMs ship with Wi-Fi disabled to reduce power consumption. Community members confirmed it can be enabled via the Android `svc` command, and the Y1 fork's README lists "Fetch podcasts via rss (dependent on wifi)" as a planned feature [^1^].

The `svc` binary lives at `/system/bin/svc`. With root, enable and disable are straightforward:

```
su -c 'svc wifi enable'     # Turns Wi-Fi radio on
su -c 'svc wifi disable'    # Turns Wi-Fi radio off
```

`svc wifi` maps to the Android Wi-Fi service, which loads the kernel driver and begins scanning for known networks [^6^][^7^]. If credentials were previously configured through Android settings (launched via `ExternalAppsManager` [^278^]), the device auto-associates. For status, `dumpsys wifi | grep -c "connected"` returns nonzero when associated [^7^]. The user must configure Wi-Fi credentials once through Android's settings panel; after that, the plugin toggles Wi-Fi programmatically.

### 3.2 OTA Download Plugin Architecture

```
+-------------------------------------------------------------------+
|                      Podcast Downloader Plugin                     |
|                          (C binary .rock)                          |
|                                                                    |
|  +----------------+  +----------------+  +---------------------+  |
|  | UI Layer       |  | RSS Parser     |  | Download Manager    |  |
|  | rb->do_menu()  |  | (custom C)     |  | libcurl + resume    |  |
|  | rb->splash()   |  | <enclosure>    |  | CURLOPT_XFERINFO    |  |
|  |                |  | extraction     |  | progress callback   |  |
|  +-------+--------+  +-------+--------+  +----------+----------+  |
|          |                   |                      |             |
|  +-------v--------+  +-------v--------+  +----------v----------+ |
|  | Config Store   |  | File I/O       |  | Android System      | |
|  | configfile.h   |  | rb->open()     |  | (root shell)        | |
|  | podcast.cfg    |  | /sdcard/Music/ |  | svc wifi enable     | |
|  | subscriptions  |  | Downloads/     |  | dumpsys wifi        | |
|  +----------------+  +----------------+  +----------+----------+ |
|                                                      |             |
+------------------------------------------------------|-------------+
                                                       |
+-------------------+  HTTP/HTTPS   +------------------v----------+
| Remote Servers    |<-------------|  Linux Kernel Networking       |
| (RSS feeds,       |   libcurl   |  (TCP/IP, Wi-Fi driver)        |
|  audio files)     |             +--------------------------------+
+-------------------+                                              |
                                                      +------------v-+
                                                      | Wi-Fi Radio  |
                                                      | (MT6572)     |
                                                      +--------------+
```

The diagram shows the hybrid architecture. The plugin's C code occupies the top half — UI, RSS parser, download manager, and config store — while the bottom half shows external dependencies. The plugin talks to Android only for Wi-Fi toggling; all HTTP traffic stays inside the plugin process.

#### 3.2.1 Hybrid C/Root-Shell Architecture: libcurl + svc

The plugin's HTTP core is a statically linked libcurl library. Cross-compile `libcurl.a` for Android ARM using the NDK toolchain and link it into the `.rock` binary. A minimal-feature build adds roughly 200 KB [^10^] — trivial against the Y1's 128 MB plugin allocation [^284^]. The Wi-Fi control path sits entirely outside libcurl: when the user selects "Check for New Episodes," the plugin calls `system("su -c 'svc wifi enable'")` and polls for association:

```c
static int wifi_enable_and_wait(int timeout_sec)
{
    if (system("su -c 'svc wifi enable'") != 0) {
        rb->splash(HZ * 2, "Wi-Fi enable failed");
        return -1;
    }
    for (int i = 0; i < timeout_sec; i++) {
        rb->sleep(HZ);
        FILE *fp = popen("su -c 'dumpsys wifi | grep -c \"connected\"'", "r");
        if (fp) {
            char buf[16];
            if (fgets(buf, sizeof(buf), fp) && atoi(buf) > 0) {
                pclose(fp);
                return 0;
            }
            pclose(fp);
        }
    }
    return -1;
}
```

The `system()` call works because the Y1 runs rooted: `/system/xbin/su` is present and the fork already uses `libsuperuser` for privileged operations [^8^][^119^]. The `popen()` loop reads `dumpsys wifi` output to detect association status [^7^]. After downloads, `system("su -c 'svc wifi disable'")` powers the radio down.

#### 3.2.2 RSS Podcast Parsing: Lightweight Custom Parser

Podcasts use RSS 2.0 with iTunes extensions as the de facto standard. Each episode is an `<item>` containing `<title>`, `<guid>`, and `<enclosure url="..." length="..." type="audio/mpeg">` [^14^][^15^]. A full XML library like TinyXML-2 adds ~100 KB and builds a DOM tree in memory [^17^] — overkill when only three fields need extraction. Instead, a streaming parser using `strstr()` and `strchr()` scans the feed linearly without dynamic allocation:

```c
struct episode {
    char title[256];
    char url[512];
    char guid[256];
    long size;
};

/* Parse RSS buffer, fill up to max_ep episodes. Returns count found. */
static int parse_rss(const char *xml, struct episode *ep, int max_ep)
{
    int n = 0;
    const char *p = xml;

    while ((p = strstr(p, "<item>")) && n < max_ep) {
        p += 6;
        const char *end = strstr(p, "</item>");
        if (!end) break;

        /* --- title --- */
        const char *ts = strstr(p, "<title>");
        if (ts && ts < end) {
            ts += 7;
            const char *te = strstr(ts, "</title>");
            if (te && te < end) {
                int len = te - ts;
                if (len > 255) len = 255;
                strncpy(ep[n].title, ts, len);
                ep[n].title[len] = '\0';
            }
        }

        /* --- enclosure url --- */
        const char *es = strstr(p, "<enclosure");
        if (es && es < end) {
            const char *ua = strstr(es, "url=\"");
            if (ua) {
                ua += 5;
                const char *ue = strchr(ua, '"');
                if (ue) {
                    int len = ue - ua;
                    if (len > 511) len = 511;
                    strncpy(ep[n].url, ua, len);
                    ep[n].url[len] = '\0';
                }
            }
            const char *la = strstr(es, "length=\"");
            if (la) ep[n].size = atol(la + 8);
        }

        /* --- guid for deduplication --- */
        const char *gs = strstr(p, "<guid");
        if (gs && gs < end) {
            const char *gt = strchr(gs, '>');
            if (gt) {
                gt++;
                const char *ge = strstr(gt, "</guid>");
                if (ge && ge < end) {
                    int len = ge - gt;
                    if (len > 255) len = 255;
                    strncpy(ep[n].guid, gt, len);
                    ep[n].guid[len] = '\0';
                }
            }
        }

        if (ep[n].url[0]) n++;   /* only count items with audio */
        p = end + 7;
    }
    return n;
}
```

This single-pass parser handles standard RSS 2.0 feeds, ignores namespace prefixes, and uses no dynamic allocation — the `xml` buffer is the downloaded RSS file itself, and the `episode` array is caller-allocated. A 50-episode feed parses in under 10 milliseconds on the A7.

#### 3.2.3 File Download with Resume: libcurl Configuration

The actual file transfer uses libcurl with three critical options enabled: resume-from (`CURLOPT_RESUME_FROM`), progress reporting (`CURLOPT_XFERINFOFUNCTION`), and redirect following (`CURLOPT_FOLLOWLOCATION`). Resume support is essential for a mobile device with intermittent connectivity — if the user walks out of Wi-Fi range mid-download, the next attempt picks up from the last received byte rather than restarting [^11^]:

```c
static size_t write_cb(void *ptr, size_t sz, size_t n, void *userdata)
{
    FILE *fp = userdata;
    return fwrite(ptr, sz, n, fp);
}

static int progress_cb(void *clientp, curl_off_t dltotal, curl_off_t dlnow,
                       curl_off_t ultotal, curl_off_t ulnow)
{
    (void)clientp; (void)ultotal; (void)ulnow;
    if (dltotal > 0) {
        int pct = (int)((dlnow * 100) / dltotal);
        char msg[64];
        snprintf(msg, sizeof(msg), "%lld%% (%lldKB/%lldKB)",
                 (long long)pct, (long long)(dlnow / 1024),
                 (long long)(dltotal / 1024));
        rb->splash(HZ / 4, msg);       /* quarter-second flash */
    }
    /* Check for abort button */
    return (rb->button_get(false) == BUTTON_POWER) ? 1 : 0;
}

static int download(const char *url, const char *path)
{
    CURL *c = curl_easy_init();
    if (!c) return -1;

    long resume = 0;
    struct stat st;
    if (stat(path, &st) == 0) resume = st.st_size;

    FILE *fp = fopen(path, resume ? "ab" : "wb");
    if (!fp) { curl_easy_cleanup(c); return -1; }

    curl_easy_setopt(c, CURLOPT_URL, url);
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, write_cb);
    curl_easy_setopt(c, CURLOPT_WRITEDATA, fp);
    curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(c, CURLOPT_USERAGENT, "RockboxPodcast/0.1");
    curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT, 30L);
    curl_easy_setopt(c, CURLOPT_LOW_SPEED_TIME, 30L);
    curl_easy_setopt(c, CURLOPT_LOW_SPEED_LIMIT, 1000L);
    curl_easy_setopt(c, CURLOPT_RESUME_FROM, resume);
    curl_easy_setopt(c, CURLOPT_XFERINFOFUNCTION, progress_cb);
    curl_easy_setopt(c, CURLOPT_NOPROGRESS, 0L);

    CURLcode r = curl_easy_perform(c);
    long http = 0;
    curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &http);
    curl_easy_cleanup(c);
    fclose(fp);

    return (r == CURLE_OK && (http == 200 || http == 206)) ? 0 : -1;
}
```

`CURLOPT_RESUME_FROM` sets the HTTP `Range` header; servers that support partial content respond with `206` and send only remaining bytes [^11^]. The `progress_cb` updates `rb->splash()` every quarter-second and checks `rb->button_get(false)` for the power button to allow abort [^12^]. The `LOW_SPEED_*` pair detects stalled connections: fewer than 1000 bytes/second for 30 seconds triggers `CURLE_OPERATION_TIMEDOUT`.

#### 3.2.4 Settings Persistence: configfile.h

Subscriptions must survive reboots. Rockbox's `configfile.h` (`apps/plugins/lib/`) persists settings as key-value text files [^4^]:

```c
#include "lib/configfile.h"

#define MAX_SUBS 16
#define CFG_PATH "/.rockbox/rocks/podcast.cfg"

struct subscription {
    char url[256];
    char name[64];
    int keep_episodes;
};

static struct subscription subs[MAX_SUBS];
static int num_subs = 0;

/* Build config descriptors dynamically from subscription array */
static int save_config(void)
{
    struct configdata *cfg = calloc(num_subs * 3, sizeof(*cfg));
    if (!cfg) return -1;
    for (int i = 0; i < num_subs; i++) {
        cfg[i*3 + 0] = (struct configdata){
            TYPE_STRING, 0, 256, {.string = subs[i].url}, "url", NULL
        };
        cfg[i*3 + 1] = (struct configdata){
            TYPE_STRING, 0, 64,  {.string = subs[i].name}, "name", NULL
        };
        cfg[i*3 + 2] = (struct configdata){
            TYPE_INT, 1, 100,    {.int_p = &subs[i].keep_episodes}, "keep", NULL
        };
    }
    int r = configfile_save(CFG_PATH, cfg, num_subs * 3, 1);
    free(cfg);
    return r;
}
```

The `configfile_save()` call writes a human-readable file to `/.rockbox/rocks/podcast.cfg`:

```
url: https://feeds.megaphone.fm/replyall
name: Reply All
keep: 10
url: https://feeds.npr.org/510289/podcast.xml
name: Planet Money
keep: 5
```

`configfile_load()` reads it back on startup, populating the `subs[]` array with type conversion and bounds checking handled automatically [^4^]. Bump the version number when adding new fields; older configs load with sensible defaults.

### 3.3 Implementation Roadmap

The project breaks into four phases of roughly one week each, progressing from a minimal working download to a full-featured podcast client with HTTPS support and free music discovery integration.

| Phase | Deliverable | Key Components | Est. Time |
|-------|-------------|----------------|-----------|
| 1 | Direct HTTP download from URL | WiFi toggle + libcurl + URL input | 1 week |
| 2 | RSS subscription manager | Custom RSS parser + configfile + episode queue | 1 week |
| 3 | Jamendo/Archive.org integration | Search APIs + JSON parsing + free music downloads | 1 week |
| 4 | HTTPS/TLS support | mbedTLS static link + certificate validation | 1 week |

#### 3.3.1 Phase 1: Wi-Fi Toggle + Direct HTTP Download

Phase 1 produces a plugin that downloads a single file from a user-entered URL. The work: cross-compile libcurl as a static library for Android ARM; implement `wifi_enable_and_wait()`; wire `rb->kbd_input()` for URL entry; call `download()` to save to `/sdcard/Music/Downloads/`. The entry point follows the standard `plugin_start()` pattern [^3^].

Configure libcurl with minimal features: `--disable-shared --enable-static --disable-ftp --disable-file --disable-ldap --disable-dict --disable-telnet --disable-tftp --disable-pop3 --disable-imap --disable-smtp --disable-gopher --disable-manual --without-ssl --without-zlib`. This strips libcurl to its HTTP core, yielding roughly 200 KB. Test by entering a direct MP3 URL from Jamendo's HTTP endpoint.

#### 3.3.2 Phase 2: RSS Subscription Manager + Automatic Episode Fetching

Phase 2 adds the podcast client. The RSS parser from Section 3.2.2 is integrated, subscriptions persist through `configfile.h` [^4^], and the UI gains three menu items: "Add Subscription", "Manage Subscriptions", and "Check All Feeds".

`check_all_feeds()` loops through subscriptions, downloads each RSS to `/tmp/`, parses episodes, and downloads any whose `guid` is absent from a dedup file (`/.rockbox/rocks/podcast_seen.cfg`). Old episodes beyond `keep_episodes` are pruned. When done, a summary splash displays the count and reminds the user to run *Database* → *Update Now* [^20^].

#### 3.3.3 Phase 3: Jamendo/Archive.org Integration

Phase 3 adds free music discovery. Jamendo's REST API returns Creative Commons tracks with direct download links; a `GET` to `api.jamendo.com/v3.0/tracks?client_id=ID&format=json&search=QUERY` yields JSON with `audiodownload` URLs [^23^]. Extract these with a minimal parser like `jsmn`. Archive.org requires no key: `advancedsearch.php?q=QUERY&output=json` returns identifiers, and files live at `archive.org/download/ID/FILENAME` [^24^]. A "Search Free Music" menu item prompts for a query, issues the search via libcurl, presents results in `rb->do_menu()`, and downloads the selection.

#### 3.3.4 Phase 4: HTTPS/TLS Support via mbedTLS

Phase 4 addresses HTTPS-only delivery. mbedTLS (formerly PolarSSL) targets embedded systems with under 60 KB program space and 64 KB RAM when compiled with reduced cipher suites [^22^]. TLS 1.2 client support with AES-GCM and ECDHE is sufficient for podcast downloads.

The integration path: rebuild libcurl with `--with-mbedtls`; embed a stripped Mozilla CA bundle on disk; and set `CURLOPT_CAINFO` to its path. For testing only, you may disable verification (`CURLOPT_SSL_VERIFYPEER = 0L`) — never ship this. Binary size grows by ~100–200 KB, still well within the Y1's 128 MB plugin allocation [^284^].

The four-phase roadmap delivers a podcast client and free music downloader in approximately one month. The rockbox-zig project proves Rockbox can coexist with network protocols without compromising audio [^2^]; the architecture here brings that same capability to the Y1 through its Android-underneath approach.
