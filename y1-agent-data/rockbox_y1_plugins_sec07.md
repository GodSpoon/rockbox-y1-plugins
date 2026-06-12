## 7. Bluetooth Integration

### 7.1 Current Bluetooth State on Y1

#### 7.1.1 Audio path: Rockbox PCM → AudioTrack → Android BT stack → SBC codec → headphones

The Y1's Bluetooth audio follows the same pipeline as every other Android Rockbox port: the Rockbox decoder expands the source file to Pulse-Code Modulation (PCM) frames in the `pcm_playback.c` layer, hands those frames to the `AudioTrack` Java object via the Native Development Kit (JNI), and from that point the data is under Android's control [^11^]. `AudioTrack` feeds the PCM into `AudioFlinger`, Android's mixer service, which then routes the stream through the Hardware Abstraction Layer (HAL) to the Bluetooth stack. The stack encodes the audio with the Subband Codec (SBC) — the only codec the MT6572 supports — and transmits it over the radio to your headphones [^7^]. The key takeaway is that Rockbox's entire DSP chain (parametric EQ, crossfeed, replay gain, channel configuration) executes *before* the Bluetooth encoder ever sees the data, so every EQ adjustment you make in Rockbox directly shapes what reaches your ears [^27^].

#### 7.1.2 MT6572 limitation: SBC-only, no AAC/aptX/LDAC — hardware constraint of 2013 entry-level silicon

The MT6572 is a 2013 entry-level System-on-Chip (SoC) whose Bluetooth controller was designed for cost-optimized smartphones. MediaTek's press release explicitly describes it as targeting the "entry segment" with integrated Wi-Fi, FM, GPS, and Bluetooth [^2^]. Because premium audio codecs require separate licensing fees — Qualcomm's aptX family, Sony's LDAC, and Advanced Audio Coding (AAC) encoders all carry per-unit royalty costs — MediaTek omitted them from this silicon. The Bluetooth controller firmware on the MT6572 implements only the mandatory SBC encoder, and no amount of software modification can add codecs that the hardware cannot encode [^3^]. Upgrading would require replacing the Bluetooth controller firmware blobs, re-licensing codecs, and potentially hardware-level changes that are not feasible on this chip [^3^]. The codec comparison in Table 7.1 summarizes the landscape.

**Table 7.1 — Bluetooth Audio Codec Comparison for MT6572**

| Codec | Max Bitrate | Typical Latency | MT6572 Support | Notes |
|-------|------------|-----------------|----------------|-------|
| SBC (default) | 328 kbps [^7^] | ~150 ms [^38^] | Yes (mandatory) | Baseline quality, universal compatibility |
| SBC XQ (Dual Channel) | 452–551 kbps [^7^] | ~150 ms [^38^] | Yes (with root) | Best available on Y1; requires property hack |
| AAC | 256–320 kbps | ~200 ms | No | Encoder not present in MT6572 firmware [^3^] |
| aptX | 352 kbps | ~70 ms | No | Qualcomm IP; requires licensed silicon [^3^] |
| aptX HD | 576 kbps | ~200 ms | No | Qualcomm IP; requires licensed silicon [^3^] |
| LDAC | 990 kbps | ~200 ms | No | Sony IP; requires BT 4.1+ with LDAC firmware [^3^] |
| LC3 (LE Audio) | 160–345 kbps | 20–30 ms | No | Requires BT 5.2+; MT6572 has BT 4.0 [^25^] |

The table makes the constraint explicit: six of the seven codecs are hardware-impossible on the Y1. SBC XQ (Dual Channel mode) sits alone as the only lever we have to pull, and it is a substantial lever — independent listening tests by SoundExpert demonstrate that SBC XQ at 452 kbps produces fewer artifacts than standard aptX, while the 551 kbps profile approaches aptX HD quality [^9^]. Because SBC is mandatory for all Audio/Video Distribution Transport Protocol (A2DP) devices, this improvement works with virtually every Bluetooth headphone ever manufactured, unlike codec-specific enhancements that require both source and sink support.

#### 7.1.3 AVRCP gap: no headset play/pause/skip support — Rockbox doesn't register as Android MediaSession

Rockbox has never implemented the Audio/Video Remote Control Profile (AVRCP). A 2018 forum thread confirms this as a long-standing community request [^13^]. On native Rockbox targets this was never an issue because those devices rarely included Bluetooth radios. On the Y1, however, the omission is tangible: when you press the play/pause button on a Bluetooth headset, Android looks for an active `MediaSession` to forward the event to, finds none registered by Rockbox, and drops the command on the floor [^14^]. Android's media button handling changed significantly in Android 5.0 (API level 21): prior releases used `ACTION_MEDIA_BUTTON` broadcast intents, but modern versions route events through the `MediaSession` framework [^14^]. Because Rockbox on the Y1 does not create a `MediaSessionCompat` object or register a `MediaButtonReceiver`, headset controls are completely non-functional. Section 7.3 describes the implementation needed to close this gap.

### 7.2 SBC XQ: The One-Day Audio Quality Upgrade

#### 7.2.1 SBC Dual Channel mode: achieves ~500 kbps equivalent quality, comparable to aptX HD

SBC XQ was introduced by LineageOS in 2019 for versions 15.1 and 16.0. The innovation is straightforward: instead of encoding stereo audio in Joint Stereo mode (which shares a single bitpool across both channels), Dual Channel mode assigns an independent bitpool to each channel, effectively doubling the available bitrate [^8^]. At the A2DP specification's maximum bitpool value of 53, this raises the bitrate from 328 kbps to approximately 617 kbps [^8^]. The A2DP specification v1.2 (2007–2015) requires all decoders to handle bitrates up to 512 kbps, and modern Enhanced Data Rate (EDR) devices can support up to 1000 kbps, so the increased bitrate stays within the protocol envelope [^8^]. SoundExpert's blind listening tests validate the perceptual improvement: SBC XQ at 452 kbps (CBR, Dual Channel, bitpool 38, 8 bands, block length 16) scores lower on artifact detection than standard aptX, and the 551 kbps EDR3 variant is perceptually comparable to aptX HD [^9^]. For the Y1, this represents the single highest-impact Bluetooth improvement available.

#### 7.2.2 Implementation: modify system Bluetooth properties with root, requires compatible headphones

Enabling SBC XQ requires root access to modify Android system properties. The Y1's community firmware already includes root via `libsuperuser` or `su` binaries, so this constraint is satisfied. The implementation proceeds in three steps.

**Step 1: Set the persistent system property.** Connect to the Y1 via Android Debug Bridge (ADB) and run:

```bash
adb shell
su
setprop persist.bluetooth.sbc_hd_higher_bitrate 1
```

The `persist.` prefix ensures the property survives reboots [^10^]. This property instructs the Bluetooth stack to negotiate higher bitpool values during A2DP codec configuration. Some LineageOS-based builds additionally expose `persist.bluetooth.sbc_hd_priority` to force Dual Channel mode as the preferred configuration; if your Y1 firmware is derived from LineageOS or crDroid, test this as well:

```bash
setprop persist.bluetooth.sbc_hd_priority 1
```

**Step 2: Increase the SBC bitpool maximum.** The Bluetooth stack configuration file on most Android devices lives at `/system/etc/bluetooth/bt_stack.conf`. Add or modify these entries:

```bash
# In /system/etc/bluetooth/bt_stack.conf
# Mount system read-write first:
mount -o remount,rw /system

# Add these lines (values are examples; tune between 39-53):
SbcMaxBitpool=53
SbcMinBitpool=39
SbcBlockLength=16
SbcSubBand=8
```

Bitpool 53 is the maximum defined by the A2DP specification. Not all headphones accept values above 39, so if you experience connection failures or dropouts after setting 53, reduce `SbcMaxBitpool` incrementally (try 47, then 43) until the connection stabilizes [^10^].

**Step 3: Reboot and verify.** After setting properties, reboot the device and reconnect your headphones.

#### 7.2.3 Verification: `adb shell dumpsys bluetooth_manager` to confirm active codec and bitpool values

Verification uses Android's built-in diagnostic command. Run:

```bash
adb shell dumpsys bluetooth_manager | grep -i 'A2DP State\|Current Codec\|mCodecConfig\|Active peer'
```

This outputs the active codec configuration, including the negotiated bitpool value and channel mode [^5^] [^6^]. Look for `mCodecConfig` fields showing `SBC` with `dual_channel` or `channel_mode=DUAL` and a bitpool value at or near 53. A filtered `logcat` stream provides additional confirmation:

```bash
adb logcat -s BtService:* A2dpService:* AvrcpTarget:* *:S
```

For deeper analysis, enable the Bluetooth Host Controller Interface (HCI) snoop log in Developer Options, reproduce playback, then pull the log for Wireshark inspection:

```bash
adb shell settings put global bluetooth_hci_log 1
# ... play audio for 30 seconds ...
adb pull /data/misc/bluetooth/logs/btsnoop_hci.log
```

The HCI log reveals the exact SBC codec parameters negotiated during A2DP connection setup, including sampling frequency, channel mode, block length, subbands, and bitpool [^36^].

### 7.3 AVRCP MediaSession Integration

#### 7.3.1 Java MediaSession creation: register MediaButtonReceiver, bridge callbacks to native Rockbox via JNI

Implementing headset controls requires Rockbox to register as an Android media session. Because Rockbox is a native C application, this must be done through a Java helper class accessed via JNI [^16^]. Create `RockboxMediaSession.java` in the Android wrapper package (typically `org.rockbox.Helper`):

```java
package org.rockbox.Helper;

import android.content.Context;
import android.support.v4.media.session.MediaSessionCompat;
import android.support.v4.media.session.PlaybackStateCompat;
import android.view.KeyEvent;

public class RockboxMediaSession {
    private MediaSessionCompat mediaSession;

    // Native callbacks — implemented in firmware/pcm_android.c or equivalent
    public native void nativeOnPlay();
    public native void nativeOnPause();
    public native void nativeOnSkipToNext();
    public native void nativeOnSkipToPrevious();

    public void init(Context context) {
        mediaSession = new MediaSessionCompat(context, "Rockbox");
        mediaSession.setFlags(
            MediaSessionCompat.FLAG_HANDLES_MEDIA_BUTTONS |
            MediaSessionCompat.FLAG_HANDLES_TRANSPORT_CONTROLS
        );

        PlaybackStateCompat state = new PlaybackStateCompat.Builder()
            .setActions(
                PlaybackStateCompat.ACTION_PLAY |
                PlaybackStateCompat.ACTION_PAUSE |
                PlaybackStateCompat.ACTION_SKIP_TO_NEXT |
                PlaybackStateCompat.ACTION_SKIP_TO_PREVIOUS
            )
            .setState(PlaybackStateCompat.STATE_PLAYING, 0, 1.0f)
            .build();
        mediaSession.setPlaybackState(state);

        mediaSession.setCallback(new MediaSessionCompat.Callback() {
            @Override
            public void onPlay() { nativeOnPlay(); }
            @Override
            public void onPause() { nativeOnPause(); }
            @Override
            public void onSkipToNext() { nativeOnSkipToNext(); }
            @Override
            public void onSkipToPrevious() { nativeOnSkipToPrevious(); }
            @Override
            public boolean onMediaButtonEvent(Intent mediaButtonIntent) {
                KeyEvent event = mediaButtonIntent.getParcelableExtra(
                    Intent.EXTRA_KEY_EVENT
                );
                if (event != null && event.getAction() == KeyEvent.ACTION_DOWN) {
                    switch (event.getKeyCode()) {
                        case KeyEvent.KEYCODE_MEDIA_PLAY:
                            nativeOnPlay(); break;
                        case KeyEvent.KEYCODE_MEDIA_PAUSE:
                            nativeOnPause(); break;
                        case KeyEvent.KEYCODE_MEDIA_NEXT:
                            nativeOnSkipToNext(); break;
                        case KeyEvent.KEYCODE_MEDIA_PREVIOUS:
                            nativeOnSkipToPrevious(); break;
                        case KeyEvent.KEYCODE_HEADSETHOOK:
                            // Toggle play/pause on headset hook
                            nativeOnPlay(); break;
                    }
                }
                return super.onMediaButtonEvent(mediaButtonIntent);
            }
        });

        mediaSession.setActive(true);
    }

    public void updatePlaybackState(boolean playing, long positionMs) {
        int state = playing
            ? PlaybackStateCompat.STATE_PLAYING
            : PlaybackStateCompat.STATE_PAUSED;
        PlaybackStateCompat pbState = new PlaybackStateCompat.Builder()
            .setState(state, positionMs, 1.0f)
            .setActions(
                PlaybackStateCompat.ACTION_PLAY |
                PlaybackStateCompat.ACTION_PAUSE |
                PlaybackStateCompat.ACTION_SKIP_TO_NEXT |
                PlaybackStateCompat.ACTION_SKIP_TO_PREVIOUS
            )
            .build();
        mediaSession.setPlaybackState(pbState);
    }

    public void setMetadata(String title, String artist, String album, long durationMs) {
        MediaMetadataCompat metadata = new MediaMetadataCompat.Builder()
            .putString(MediaMetadataCompat.METADATA_KEY_TITLE, title)
            .putString(MediaMetadataCompat.METADATA_KEY_ARTIST, artist)
            .putString(MediaMetadataCompat.METADATA_KEY_ALBUM, album)
            .putLong(MediaMetadataCompat.METADATA_KEY_DURATION, durationMs)
            .build();
        mediaSession.setMetadata(metadata);
    }

    public void release() {
        mediaSession.setActive(false);
        mediaSession.release();
    }
}
```

Add `MediaButtonReceiver` to `AndroidManifest.xml` so the system can deliver headset events even when Rockbox is not the foreground application [^15^]:

```xml
<receiver android:name="android.support.v4.media.session.MediaButtonReceiver">
    <intent-filter>
        <action android:name="android.intent.action.MEDIA_BUTTON"/>
    </intent-filter>
</receiver>
```

On the native C side, implement the callback functions that the Java layer invokes. These map directly to Rockbox's existing playback control functions in `playback.c`:

```c
/* In firmware/android/pcm_android.c or a new bt_avrcp.c */
#include "playback.h"
#include "plugin.h"

JNIEXPORT void JNICALL
Java_org_rockbox_Helper_RockboxMediaSession_nativeOnPlay(JNIEnv *env, jobject thiz)
{
    /* Maps to Rockbox's playback_resume() */
    if (!audio_status())
        playback_play(0, NULL);
}

JNIEXPORT void JNICALL
Java_org_rockbox_Helper_RockboxMediaSession_nativeOnPause(JNIEnv *env, jobject thiz)
{
    /* Maps to Rockbox's playback_pause() */
    if (audio_status() & AUDIO_STATUS_PLAY)
        playback_pause();
}

JNIEXPORT void JNICALL
Java_org_rockbox_Helper_RockboxMediaSession_nativeOnSkipToNext(JNIEnv *env, jobject thiz)
{
    /* Maps to Rockbox's playlist skip */
    playlist_next(1);
}

JNIEXPORT void JNICALL
Java_org_rockbox_Helper_RockboxMediaSession_nativeOnSkipToPrevious(JNIEnv *env, jobject thiz)
{
    /* Maps to Rockbox's playlist skip */
    playlist_next(-1);
}
```

Initialize the MediaSession during Rockbox startup by calling the Java `init()` method from the native `main()` or `app_main()` function via JNI. The JNI bridge pattern follows the same structure already used in the Y1 fork for `ExternalAppsManager` and haptic control — find the class, look up the method ID, and invoke it through `JNIEnv` [^11^].

#### 7.3.2 BT connection status UI: poll Android BT state, show connection icon and device name in Rockbox status bar

With the MediaSession in place, extend the JNI bridge to poll Bluetooth state for UI feedback. The Y1 fork can query `BluetoothAdapter` and `BluetoothProfile` APIs to determine whether A2DP is connected and which device is active [^18^]. Add these JNI-accessible methods to `RockboxMediaSession.java` or a separate `BluetoothStatus.java`:

```java
import android.bluetooth.BluetoothAdapter;
import android.bluetooth.BluetoothDevice;
import android.bluetooth.BluetoothProfile;
import android.bluetooth.BluetoothA2dp;
import java.lang.reflect.Method;
import java.util.List;

public class BluetoothStatus {
    private BluetoothAdapter adapter;
    private BluetoothA2dp a2dpProxy;

    public boolean isBluetoothEnabled() {
        return adapter != null && adapter.isEnabled();
    }

    public String getConnectedDeviceName() {
        if (a2dpProxy == null) return "";
        List<BluetoothDevice> devices = a2dpProxy.getConnectedDevices();
        return devices.isEmpty() ? "" : devices.get(0).getName();
    }

    public int getA2dpConnectionState() {
        if (a2dpProxy == null) return BluetoothProfile.STATE_DISCONNECTED;
        List<BluetoothDevice> devices = a2dpProxy.getConnectedDevices();
        if (devices.isEmpty()) return BluetoothProfile.STATE_DISCONNECTED;
        return a2dpProxy.getConnectionState(devices.get(0));
    }
}
```

On the C side, poll this state during the status bar update loop (typically in `wps.c` or `statusbar-skinner.c`) and render a Bluetooth icon when `getA2dpConnectionState()` returns `STATE_CONNECTED` (value 2). Display the device name adjacent to the icon if screen real estate permits — even truncating to eight characters provides useful feedback when switching between multiple paired headphones.

#### 7.3.3 Graceful disconnect handling: audio focus change callbacks to pause/resume playback

When a Bluetooth headset disconnects — whether from walking out of range, powering off, or toggling flight mode — Android fires `BluetoothA2dp.ACTION_CONNECTION_STATE_CHANGED` [^24^]. Rockbox should register a `BroadcastReceiver` for this event and pause playback on disconnect to prevent audio from blaring through the built-in speaker [^23^]. Implement this in the same Java helper:

```java
import android.bluetooth.BluetoothA2dp;
import android.bluetooth.BluetoothProfile;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.media.AudioManager;

public class BtDisconnectReceiver extends BroadcastReceiver {
    public native void nativeOnBtDisconnected();
    public native void nativeOnBtConnected();

    public void register(Context context) {
        IntentFilter filter = new IntentFilter();
        filter.addAction(BluetoothA2dp.ACTION_CONNECTION_STATE_CHANGED);
        filter.addAction(AudioManager.ACTION_AUDIO_BECOMING_NOISY);
        context.registerReceiver(this, filter);
    }

    @Override
    public void onReceive(Context context, Intent intent) {
        String action = intent.getAction();
        if (BluetoothA2dp.ACTION_CONNECTION_STATE_CHANGED.equals(action)) {
            int state = intent.getIntExtra(BluetoothProfile.EXTRA_STATE, -1);
            if (state == BluetoothProfile.STATE_DISCONNECTED) {
                nativeOnBtDisconnected();  // Triggers playback_pause()
            } else if (state == BluetoothProfile.STATE_CONNECTED) {
                nativeOnBtConnected();     // Optionally resume
            }
        }
        if (AudioManager.ACTION_AUDIO_BECOMING_NOISY.equals(action)) {
            /* Fired when audio routing changes to speaker */
            nativeOnBtDisconnected();
        }
    }
}
```

The `ACTION_AUDIO_BECOMING_NOISY` broadcast is particularly important: Android sends this whenever audio is about to route through the speaker, which includes Bluetooth disconnect but also covers headphone jack removal on devices that have one [^23^]. Handling both intents ensures robust pause behavior across all audio routing changes. The native `nativeOnBtDisconnected()` callback should invoke `playback_pause()` and optionally display a transient status message such as "BT disconnected" in the Rockbox User Interface (UI). On reconnect, `nativeOnBtConnected()` can restore playback only if it was paused by the disconnect handler, not if the user manually paused — track this with a static boolean flag in the C layer to avoid unwanted auto-resume after intentional pauses.

Together, these three sections — SBC XQ codec tuning, MediaSession AVRCP integration, and disconnect-aware playback control — transform the Y1's Bluetooth experience from "it works" to "it works well." The SBC XQ modification alone delivers the most perceptible audio quality improvement available on this hardware, while the MediaSession bridge finally enables the headset controls that users expect from a modern music player.
