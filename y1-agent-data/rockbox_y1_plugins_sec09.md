## 9. Android App Bridge & System Integration

Rockbox on the Y1 is not a monolith. It shares the Android runtime with every other APK on the device, and the boundary between Rockbox's native C world and Android's Java framework is intentionally porous. The Y1 fork already exploits this to launch Bluetooth settings, open the FM radio, and control screen brightness from within Rockbox's menu system [^278^][^187^]. This chapter extends those patterns into a general-purpose bridge that lets Rockbox start external apps, execute commands in Termux's Linux environment, run an SSH server, share files over the network, and ultimately feel less like a guest on Android and more like the operating system itself.

### 9.1 External App Launcher

#### 9.1.1 How ExternalAppsManager Works

The Y1 fork ships `ExternalAppsManager.java` in `android/src/org/rockbox/Helper/`. The class wraps Android's `PackageManager` to enumerate user-installed APKs and launch them via standard Android intents [^278^]. Its public API is minimal: `getInstalledApps()` returns a sorted list of non-system applications, `launchApp(String packageName)` resolves and starts the MAIN/LAUNCHER activity for a given package, and `getAppCount()` returns the list size.

The implementation iterates `packageManager.getInstalledApplications(PackageManager.GET_META_DATA)`, skips anything with `ApplicationInfo.FLAG_SYSTEM` set, and uses `getLaunchIntentForPackage()` to resolve the default activity:

```java
/* android/src/org/rockbox/Helper/ExternalAppsManager.java */
public boolean launchApp(String packageName) {
    try {
        Intent launchIntent = packageManager.getLaunchIntentForPackage(packageName);
        if (launchIntent != null) {
            launchIntent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            context.startActivity(launchIntent);
            return true;
        }
    } catch (Exception e) {
        Logger.d("Error launching app: " + packageName, e);
    }
    return false;
}
```

`FLAG_ACTIVITY_NEW_TASK` is required because `ExternalAppsManager` is not an Activity — it is a helper instantiated from `RockboxService`. Without this flag, Android throws `AndroidRuntimeException: Calling startActivity from outside of an Activity context`. The flag tells the Activity Manager to create a new task stack for the launched app: Rockbox keeps running while the external app opens in another task. This is the same pattern the Y1 fork already uses for BT settings and FM radio — we generalise it to any APK.

#### 9.1.2 JNI Pattern from Native C

When a Rockbox plugin wants to launch an Android app, it bridges through JNI (Java Native Interface). Rockbox's C thread attaches to the JVM, locates the Java class and method, invokes it, and detaches:

```c
/* In a Rockbox plugin — e.g., apps/plugins/external_apps.c */
#include "plugin.h"
#include <jni.h>

extern JavaVM *java_vm;
extern jobject manager_instance;

void launch_android_app(const char *package_name)
{
    JNIEnv *env;
    (*java_vm)->AttachCurrentThread(java_vm, &env, NULL);

    jclass mgr_cls = (*env)->FindClass(env,
        "org/rockbox/Helper/ExternalAppsManager");
    jmethodID launch = (*env)->GetMethodID(env, mgr_cls, "launchApp",
        "(Ljava/lang/String;)Z");

    jstring pkg = (*env)->NewStringUTF(env, package_name);
    (*env)->CallBooleanMethod(env, manager_instance, launch, pkg);

    (*env)->DeleteLocalRef(env, pkg);
    (*java_vm)->DetachCurrentThread(java_vm);
}
```

The sequence is unforgiving. `AttachCurrentThread` promotes the native POSIX thread to a Java-attached thread with a functioning `JNIEnv`. `FindClass` loads by fully-qualified dotted name; failure returns `NULL` with a pending exception. `GetMethodID` resolves the signature `"(Ljava/lang/String;)Z"` — takes a String, returns boolean. `NewStringUTF` converts the C string to a Java `String`, which must be freed with `DeleteLocalRef` to prevent JNI local reference table exhaustion. `DetachCurrentThread` releases the thread before returning to Rockbox's event loop [^308^].

In production, delegate all Intent construction to Java helpers and expose simple methods the C side calls through JNI. The `ExternalAppsManager` pattern already does this — use it rather than constructing Intents manually in C.

#### 9.1.3 D-Pad Navigable Apps

Most Android apps expect touch input and are unusable on a wheel-only device. The Y1's scroll wheel emits `KEY_DPAD_UP` and `KEY_DPAD_DOWN`; the centre button emits `KEY_ENTER`. Apps labelled "Android TV compatible" in the Play Store must pass Google's D-pad requirements and are the only practical candidates [^303^].

| App | Package Name | D-Pad Support | Use Case on Y1 | Install Source |
|-----|-------------|---------------|----------------|----------------|
| AnExplorer | `dev.dworks.apps.anexplorer` | Full | File manager with SMB/FTP, APK sideloading [^303^] | Play Store / F-Droid |
| Termux | `com.termux` | Full | Terminal, package manager, compilers, SSH [^302^] | F-Droid (required) |
| X-Plore File Manager | `com.lonelycatgames.Xplore` | Good | Dual-pane, network shares, tree view | Play Store |
| droidVNC-NG | `net.christianbeier.droidvnc_ng` | Full | VNC server for remote screen control [^304^] | F-Droid |
| VLC | `org.videolan.vlc` | Full | Video playback with hardware decoding | Play Store / F-Droid |
| Total Commander | `com.ghisler.android.TotalCommand` | Partial | Some dialogs require touch | Play Store |

AnExplorer is the standout choice for file management — it is purpose-built for Android TV, so every list and dialog is reachable via D-pad. It supports SMB and FTP out of the box, letting you browse network shares directly from the Y1. Termux is the foundation of Sections 9.2 and 9.3; install it from F-Droid (not the Play Store), because the Play Store version has restrictive execution policies that break the `pkg` package manager [^302^].

### 9.2 Termux Integration

Termux provides a full Debian-like Linux environment on Android. On the Y1 it transforms the device from a closed music player into a general-purpose computer with `apt`-style package management and native compilers. Rockbox communicates with Termux through the `RUN_COMMAND` intent API.

#### 9.2.1 RUN_COMMAND Intent

Since version 0.95, Termux exposes `RunCommandService` to external intents with action `com.termux.RUN_COMMAND`. The sender provides the absolute path to an executable in Termux's filesystem, optional arguments, a working directory, and flags for background execution [^302^].

Three setup steps are mandatory. First, declare the permission in `AndroidManifest.xml`:

```xml
<uses-permission android:name="com.termux.permission.RUN_COMMAND" />
```

Second, grant it at runtime:

```sh
adb shell pm grant org.rockbox com.termux.permission.RUN_COMMAND
```

Third, enable external apps inside Termux:

```sh
echo "allow-external-apps=true" >> ~/.termux/termux.properties
termux-reload-settings
```

The intent carries eight optional extras defined in `TermuxConstants.java`:

| Extra Key | Type | Required | Description |
|-----------|------|----------|-------------|
| `com.termux.RUN_COMMAND_PATH` | String | Yes | Absolute path to executable |
| `com.termux.RUN_COMMAND_ARGUMENTS` | String[] | No | Command-line arguments |
| `com.termux.RUN_COMMAND_WORKDIR` | String | No | Working directory (defaults to `~/`) |
| `com.termux.RUN_COMMAND_BACKGROUND` | boolean | No | Run without opening Termux UI |
| `com.termux.RUN_COMMAND_STDIN` | String | No | Text piped to stdin |
| `com.termux.RUN_COMMAND_SESSION_ACTION` | String | No | Session behaviour override |
| `com.termux.RUN_COMMAND_PENDING_INTENT` | PendingIntent | No | Callback for completion results |

A reusable Java helper:

```java
private static final String TERMUX_PREFIX =
    "/data/data/com.termux/files/usr";

public void runTermuxCmd(String command, String[] args, boolean bg) {
    Intent intent = new Intent();
    intent.setClassName("com.termux", "com.termux.app.RunCommandService");
    intent.setAction("com.termux.RUN_COMMAND");
    intent.putExtra("com.termux.RUN_COMMAND_PATH",
        TERMUX_PREFIX + "/bin/" + command);
    if (args != null) {
        intent.putExtra("com.termux.RUN_COMMAND_ARGUMENTS", args);
    }
    intent.putExtra("com.termux.RUN_COMMAND_WORKDIR",
        "/data/data/com.termux/files/home");
    intent.putExtra("com.termux.RUN_COMMAND_BACKGROUND", bg);
    startForegroundService(intent);
}
```

From a plugin, call this through JNI. A practical example generates a playlist by piping a script to bash via `RUN_COMMAND_STDIN`:

```java
intent.putExtra("com.termux.RUN_COMMAND_PATH",
    "/data/data/com.termux/files/usr/bin/bash");
intent.putExtra("com.termux.RUN_COMMAND_STDIN",
    "find /sdcard/Music -name '*.mp3' | sort > /sdcard/.rockbox/playlists/all.m3u8");
intent.putExtra("com.termux.RUN_COMMAND_BACKGROUND", true);
```

The script executes in Termux's environment with full filesystem access. Commands run under the `u0_aXXX` user with `$PREFIX` set to `/data/data/com.termux/files/usr`, so every binary installed through `pkg install` is available.

#### 9.2.2 SSH Server on Port 8022

With Termux installed, the Y1 runs OpenSSH's `sshd` on port 8022 — Android blocks non-system apps from binding ports below 1024 [^305^]. Setup is straightforward:

```sh
pkg install openssh
passwd                     # Set password for the Termux user
whoami                     # Note the username (e.g., u0_a123)
sshd                       # Start daemon
```

Enable key-based authentication from a PC on the same LAN:

```sh
ssh-copy-id -p 8022 u0_a123@192.168.1.155
ssh -p 8022 u0_a123@192.168.1.155    # Passwordless from now on
```

Auto-start on boot using Termux:Boot:

```sh
mkdir -p ~/.termux/boot/
echo 'sshd' > ~/.termux/boot/start_ssh
chmod +x ~/.termux/boot/start_ssh
```

From Rockbox, start `sshd` via a menu item under **System > Services** that calls the JNI bridge to `runTermuxCmd("sshd", null, true)`. Once running, you can `ssh` in for file editing, transfer music with `rsync`, and monitor processes with `htop` without touching the Y1's physical controls.

#### 9.2.3 On-Device Compilation

Termux provides a full C toolchain. This makes the Y1 a self-contained development platform: it can compile its own plugins, eliminating the PC cross-compilation requirement [^302^].

```sh
pkg install clang make cmake git autoconf automake libtool
```

The workflow to edit, compile, and test entirely on-device:

```sh
# Clone inside Termux
git clone https://github.com/multiwirth/rockbox-y1.git
cd rockbox-y1
mkdir build && cd build
../tools/configure          # Select Android target, 480×360

# Full build (slow — schedule overnight)
make -j2

# Incremental plugin rebuilds (seconds)
make $PWD/apps/plugins/myplugin.rock
cp apps/plugins/myplugin.rock /sdcard/.rockbox/rocks/
```

Full builds are memory-intensive on a 1 GHz dual-core A7; incremental plugin compiles are fast enough for interactive development. Combined with SSH for file editing and `adb install -r` for APK deployment, the Y1 becomes a self-hosting platform: edit code, compile on-device, and test immediately. This workflow does not exist for any native Rockbox target, all of which require PC-hosted cross-compilers.

### 9.3 System Integration Opportunities

#### 9.3.1 Web Server for Management

A web server on the Y1 enables playlist editing and file upload from any browser on the LAN. The simplest approach is Python's built-in server through Termux:

```sh
pkg install python
python -m http.server 8080
```

For embedding directly into the Rockbox APK, NanoHTTPD provides a single-file Java server with zero dependencies [^307^]:

```java
public class RockboxWebServer extends NanoHTTPD {
    public RockboxWebServer(int port) { super(port); }

    @Override
    public Response serve(IHTTPSession session) {
        if (session.getUri().equals("/api/status")) {
            return newFixedLengthResponse(Status.OK, "application/json",
                "{\"playing\":true,\"track\":\"song.mp3\"}");
        }
        return newFixedLengthResponse("<h1>Rockbox Y1</h1>");
    }
}
```

NanoHTTPD is MIT-licensed and fits into one Java file — ideal for the resource-constrained Y1. Mongoose (two C files, WebSocket support) is a more capable alternative if you need bidirectional communication for real-time playback status. Either approach eliminates the USB cable for routine file management.

#### 9.3.2 Samba File Sharing

For desktop workflows that expect native file sharing, Termux runs Samba on non-privileged ports:

```sh
pkg install samba
cat > $PREFIX/etc/samba/smb.conf << 'EOF'
[global]
workgroup = WORKGROUP
smb ports = 4445
security = user
[Music]
path = /sdcard/Music
writable = yes
browseable = yes
EOF
smbpasswd -a $(whoami)
smbd -D -s $PREFIX/etc/samba/smb.conf
```

Mount from a Linux client:

```sh
sudo mount -t cifs //192.168.1.155/Music /mnt/y1 \
    -o port=4445,username=u0_a123
```

Samba is slower than SCP for bulk transfers but integrates cleanly into desktop file managers. Combined with the web server, it provides two network paths into the Y1's filesystem without requiring USB.

#### 9.3.3 Wireless Development Workflow

ADB over WiFi, Termux SSH, and on-device Clang combine into a fully wireless development workflow [^305^]. The initial setup needs one USB tether:

```sh
adb devices
adb tcpip 5555
adb connect 192.168.1.155:5555
adb disconnect       # Remove USB cable — everything after is wireless
```

Daily workflow, all without cables:

```sh
# Deploy updated Rockbox APK
adb install -r rockbox-y1.apk

# Watch logs
adb logcat -s Rockbox:V *:S

# SSH into Termux for shell access and compilation
ssh -p 8022 u0_a123@192.168.1.155
make $PWD/apps/plugins/helloworld.rock
```

Making ADB-over-WiFi persistent across reboots requires root, which the community firmware already provides:

```sh
su
setprop persist.adb.tcp.port 5555
stop adbd && start adbd
```

This workflow transforms the Y1 from a music player into a self-contained hacking station. The PC is still useful for full APK rebuilds, but day-to-day plugin development becomes device-centric: the Y1 not only runs your code, it compiles it too. For the developer who wants Rockbox to feel like the operating system, this is the closest the platform can deliver.
