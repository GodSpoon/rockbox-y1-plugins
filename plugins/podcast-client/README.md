# Podcast Client Plugin

## Overview
OTA Podcast Client for Rockbox Y1. Downloads podcast episodes over WiFi and manages subscriptions.

## Architecture
```
┌─────────────────────────────────────────┐
│         Rockbox Y1 Plugin               │
│  ┌─────────┐  ┌─────────┐  ┌─────────┐ │
│  │  WiFi   │  │  HTTP   │  │  RSS    │ │
│  │ Control │  │ Download│  │ Parser  │ │
│  │ (shell) │  │(libcurl)│  │ (custom)│ │
│  └────┬────┘  └────┬────┘  └────┬────┘ │
│       └──────────────┴──────────────┘    │
│                    │                     │
│              ┌─────────┐                 │
│              │  Config │                 │
│              │  (disk) │                 │
│              └─────────┘                 │
└─────────────────────────────────────────┘
```

## Design Notes

### WiFi Control
- On Android target: use `am start` or JNI to toggle WiFi
- On SDL sim: assume network is available
- Consider adding a "WiFi timeout" setting to auto-disable after downloads

### HTTP Download
- Options: libcurl (if available in Rockbox build), Android HTTP stack via JNI, or custom socket code
- Need resume support for large episode files
- Progress callback for UI updates

### RSS Parser
- Lightweight custom parser (no full XML library)
- Parse `<channel>`, `<item>`, `<enclosure url="..." length="..." type="..."/>`
- Store last-checked episode count per feed to avoid re-downloads

### File Storage
- Config: `/.rockbox/podcast/subscriptions.cfg`
- Episodes: `/sdcard/Music/Podcasts/<feed-title>/`
- Metadata: JSON or simple key=value per episode

### Menu Flow
1. Update All Feeds - fetch RSS, queue new episodes, download
2. Browse Episodes - list downloaded, play, delete, mark played
3. Manage Subscriptions - add URL, remove, edit title
4. Settings - download path, max episodes per feed, auto-delete played

## TODO
- [ ] Implement `ensure_wifi()` for Android target
- [ ] Implement `http_get()` with libcurl or JNI fallback
- [ ] Implement `parse_rss_and_queue_downloads()`
- [ ] Implement `process_download_queue()` with progress
- [ ] Implement subscription add/remove UI
- [ ] Implement episode browser with play/delete
- [ ] Add settings persistence
- [ ] Test on Y1 hardware
