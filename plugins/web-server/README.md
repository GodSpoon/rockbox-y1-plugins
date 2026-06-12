# Web Management Server

## Overview
Browser-based management interface for Rockbox Y1, built as an Android library using NanoHTTPD.

## Building as Android Library

### Option 1: AAR (Android Archive)
```
1. Create Android Library module in Android Studio
2. Add NanoHTTPD dependency: implementation 'org.nanohttpd:nanohttpd:2.3.1'
3. Add JSON dependency: implementation 'org.json:json:20231013'
4. Build: ./gradlew :web-server:assembleRelease
5. Output: web-server/build/outputs/aar/web-server-release.aar
```

### Option 2: Standalone APK
```
1. Create minimal Android app with single Activity
2. Activity starts Y1WebServer in onCreate()
3. Add foreground service to keep server running
4. Build: ./gradlew assembleRelease
```

### Option 3: Embed in Rockbox APK
```
1. Add NanoHTTPD as dependency to Rockbox Android build
2. Include Y1WebServer.java in Rockbox source tree
3. Start server from Rockbox main activity
4. Rebuild Rockbox APK with web server included
```

## API Endpoints

| Endpoint | Method | Description |
|----------|--------|-------------|
| `/api/status` | GET | Device status (battery, storage, now playing, BT, WiFi) |
| `/api/library` | GET | Music library (tracks, albums, artists) |
| `/api/upload` | POST | File upload to `/sdcard/Music/Uploads/` |
| `/api/playlist` | GET/POST/DELETE | Playlist management |
| `/` | GET | Static web UI (index.html) |

## Design Notes

### Security
- Bind to localhost (127.0.0.1) only to prevent external access
- Or bind to all interfaces with simple token auth for LAN access
- No HTTPS (assumed trusted LAN or localhost)

### Web UI
- Single-page app (SPA) with vanilla JS or lightweight framework
- Drag-and-drop file upload
- Music library browser with search
- Now-playing display with controls
- Playlist editor

### Integration with Rockbox
- Option A: Rockbox exposes content provider / service for queries
- Option B: Direct file system access to `/sdcard/.rockbox/`
- Option C: Shared preferences / broadcast intents for status

## TODO
- [ ] Implement `getBatteryLevel()` using Android BatteryManager
- [ ] Implement `getNowPlaying()` querying Rockbox state
- [ ] Implement `getMusicLibrary()` scanning music files
- [ ] Build embedded web UI (HTML/CSS/JS)
- [ ] Add playlist CRUD operations
- [ ] Test upload with large files (>100MB)
- [ ] Add authentication for LAN access
- [ ] Package as AAR for distribution
