# Internet Radio Plugin

## Overview
SHOUTcast/Icecast internet radio streaming for Rockbox Y1.

## ICY Metadata Format
ICY metadata is injected into the MP3 stream at interval boundaries (typically every 16KB-32KB of audio data).

```
[audio data...] [length byte] [metadata string] [audio data...]
```

The length byte is multiplied by 16 to get the metadata length. A zero length byte means no metadata in this interval.

The metadata string contains key='value' pairs, most commonly:
- `StreamTitle='Artist - Title'`
- `StreamUrl='http://...'`

## Architecture

### Stream Pipeline
```
HTTP Stream -> ICY Header Parse -> MP3 Decode -> PCM Buffer -> Audio Out
                     |
                     v
               ICY Metadata Parse -> LCD Display
```

### Components
1. **HTTP Client** - Connect to stream URL, handle redirects
2. **ICY Parser** - Extract metadata from stream intervals
3. **MP3 Decoder** - Use Rockbox's existing MP3 decoder (madlib)
4. **PCM Output** - Feed decoded frames to Rockbox audio buffer
5. **UI** - Station list, now-playing display, metadata overlay

## Design Notes

### Station List
- Stored in `/.rockbox/internetradio/stations.cfg`
- Format: `name|url|genre` per line
- Pre-populate with a few popular stations (SomaFM, DI.FM, etc.)

### Stream Connection
- Send `Icy-Metadata: 1` header to request metadata
- Parse `icy-metaint` header for metadata interval
- Handle 302 redirects
- Support both HTTP and HTTPS (if SSL available)

### Playback
- Decode MP3 frames using existing Rockbox decoder
- Buffer 2-5 seconds ahead for network jitter
- Auto-reconnect on disconnect

### Metadata Display
- Parse `StreamTitle='Artist - Title'`
- Split on " - " to separate artist and title
- Update LCD when new metadata arrives
- Scroll long titles

## TODO
- [ ] Implement HTTP stream connection with ICY headers
- [ ] Implement MP3 frame extraction from stream
- [ ] Integrate with Rockbox PCM audio output
- [ ] Build station list UI with add/delete
- [ ] Add auto-reconnect logic
- [ ] Test with popular SHOUTcast/Icecast stations
- [ ] Add buffering configuration
