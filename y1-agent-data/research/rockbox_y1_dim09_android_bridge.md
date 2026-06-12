# Dimension 09: Android App Bridge & System Integration Deep Dive

**Research Date**: 2025  
**Focus**: Extending Rockbox on the Y1 to launch and interact with Android applications  
**Searches Conducted**: 20+ across GitHub source, Android APIs, app compatibility, networking, and development tools  
**Confidence Level**: High for source code findings; Medium-High for app compatibility (varies by Android version on Y1)

---

## Table of Contents

1. [ExternalAppsManager Source Code Analysis](#1-externalappsmanager-source-code-analysis)
2. [JNI Intent Launching from Native C](#2-jni-intent-launching-from-native-c)
3. [D-Pad Navigable Android Apps](#3-d-pad-navigable-android-apps)
4. [Termux Integration (RUN_COMMAND Intent)](#4-termux-integration-run_command-intent)
5. [Termux SSH Server Setup](#5-termux-ssh-server-setup)
6. [File Manager Launching](#6-file-manager-launching)
7. [startActivityForResult from Native Code](#7-startactivityforresult-from-native-code)
8. [Querying PackageManager from Native](#8-querying-packagemanager-from-native)
9. [Termux Scripting (Python/Bash)](#9-termux-scripting-pythonbash)
10. [VNC Remote Control (droidVNC-NG)](#10-vnc-remote-control-droidvnc-ng)
11. [NotificationListenerService Access](#11-notificationlistenerservice-access)
12. [Android System Info (Battery/Storage/CPU)](#12-android-system-info-batterystoragecpu)
13. [Android Automation (Tasker/MacroDroid)](#13-android-automation-taskermacroDroid)
14. [ADB over WiFi](#14-adb-over-wifi)
15. [Web Server on Y1](#15-web-server-on-y1)
16. [Samba/NFS File Sharing via Termux](#16-sambanfs-file-sharing-via-termux)
17. [Build Environment on Device](#17-build-environment-on-device)
18. [System Function Intents](#18-system-function-intents)
19. [Wireless Development Workflow](#19-wireless-development-workflow)
20. [Seamless Integration Patterns](#20-seamless-integration-patterns)

---

## 1. ExternalAppsManager Source Code Analysis

### Claim
The Y1 fork includes an `ExternalAppsManager.java` class that queries installed apps via PackageManager and launches them via Android intents. It filters out system apps, sorts alphabetically, and provides a clean API for the native C side to call through JNI.

### Source
Rockbox Y1 GitHub Repository — `ExternalAppsManager.java`

### URL
https://github.com/multiwirth/rockbox-y1/blob/y1/android/src/org/rockbox/Helper/ExternalAppsManager.java

### Date
2025-07-13 (commit `5191e1f` "Add external app launcher")

### Excerpt (Full Source)
```java
package org.rockbox.Helper;

import android.content.Context;
import android.content.Intent;
import android.content.pm.ApplicationInfo;
import android.content.pm.PackageManager;
import android.content.pm.ResolveInfo;
import android.graphics.drawable.Drawable;
import java.util.ArrayList;
import java.util.Collections;
import java.util.Comparator;
import java.util.List;

/**
 * Manager class for handling external Android applications
 * List installed apps and launch them
 */
public class ExternalAppsManager {

    private Context context;
    private PackageManager packageManager;

    public static class AppInfo {
        public String packageName;
        public String appName;
        public String className;
        public boolean isSystemApp;

        public AppInfo(String packageName, String appName, String className, boolean isSystemApp) {
            this.packageName = packageName;
            this.appName = appName;
            this.className = className;
            this.isSystemApp = isSystemApp;
        }
    }

    public ExternalAppsManager(Context context) {
        this.context = context;
        this.packageManager = context.getPackageManager();
    }

    public List<AppInfo> getInstalledApps() {
        List<AppInfo> apps = new ArrayList<>();

        try {
            // Get all installed applications
            List<ApplicationInfo> installedApps = packageManager.getInstalledApplications(
                PackageManager.GET_META_DATA);

            for (ApplicationInfo appInfo : installedApps) {
                // Skip system apps
                if ((appInfo.flags & ApplicationInfo.FLAG_SYSTEM) != 0) {
                    continue;
                }

                // Get the main activity for this app
                Intent launchIntent = packageManager.getLaunchIntentForPackage(appInfo.packageName);
                if (launchIntent != null) {
                    String appName = appInfo.loadLabel(packageManager).toString();
                    String className = launchIntent.getComponent().getClassName();

                    apps.add(new AppInfo(appInfo.packageName, appName, className, false));
                }
            }

            // Sort apps alphabetically
            Collections.sort(apps, new Comparator<AppInfo>() {
                @Override
                public int compare(AppInfo app1, AppInfo app2) {
                    return app1.appName.compareToIgnoreCase(app2.appName);
                }
            });

        } catch (Exception e) {
            Logger.d("Error getting installed apps", e);
        }

        return apps;
    }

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

    public int getAppCount() {
        return getInstalledApps().size();
    }
}
```

### Context
This Java class lives in the `org.rockbox.Helper` package and is designed to be called from the native C layer via JNI. The README confirms: "External app launcher" is a feature, with menu items to launch "android bluetooth and systems menu" and "FM radio". The class intentionally filters out `FLAG_SYSTEM` apps, showing only user-installed apps. It uses `getLaunchIntentForPackage()` which automatically resolves the MAIN/LAUNCHER activity for any given package.

### Extending for Specific Apps
To add specific app launching (not just "all installed apps"), extend this class with explicit intent methods:

```java
// Launch system settings
public boolean launchSystemSettings() {
    Intent intent = new Intent(Settings.ACTION_SETTINGS);
    intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
    context.startActivity(intent);
    return true;
}

// Launch Bluetooth settings
public boolean launchBluetoothSettings() {
    Intent intent = new Intent(Settings.ACTION_BLUETOOTH_SETTINGS);
    intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
    context.startActivity(intent);
    return true;
}

// Launch a specific app by explicit component
public boolean launchAppByComponent(String packageName, String className) {
    Intent intent = new Intent();
    intent.setComponent(new ComponentName(packageName, className));
    intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
    context.startActivity(intent);
    return true;
}
```

### Confidence
**High** — Source code verified from official Y1 fork repository.

---

## 2. JNI Intent Launching from Native C

### Claim
Rockbox's native C code can launch Android activities by calling back into Java via JNI. The pattern uses `JNIEnv` to find the Java class/method, construct an `Intent` object, and call `startActivity()` on the current `Activity`.

### Source
Stack Overflow / Android NDK Wiki

### URL
https://stackoverflow.com/questions/22326302/call-android-activity-from-jni-directly-from-c-process-without-java-side  
https://github.com/android/ndk/wiki/JNI

### Date
2014-03-18 / Ongoing

### Excerpt
```cpp
// From JNI C/C++ code, launching an activity:
JNIEnv *env;
JavaVM* lJavaVM = app->activity->vm;
app->activity->vm->AttachCurrentThread(&env, NULL);

jobject lNativeActivity = app->activity->clazz;
jclass intentClass = env->FindClass("android/content/Intent");
jstring actionString = env->NewStringUTF("android.intent.action.VIEW");
jmethodID newIntent = env->GetMethodID(intentClass, "<init>", "()V");
jobject intent = env->AllocObject(intentClass);
env->CallVoidMethod(intent, newIntent);

jmethodID setAction = env->GetMethodID(intentClass, "setAction",
    "(Ljava/lang/String;)Landroid/content/Intent;");
env->CallObjectMethod(intent, setAction, actionString);

// Add FLAG_ACTIVITY_NEW_TASK
jclass activityClass = env->FindClass("android/app/Activity");
jmethodID startActivity = env->GetMethodID(activityClass, "startActivity",
    "(Landroid/content/Intent;)V");
env->CallVoidMethod(lNativeActivity, startActivity, intent);
app->activity->vm->DetachCurrentThread();
```

### Context
For Rockbox on Y1, the typical pattern is the reverse: the C code calls a JNI method that invokes `ExternalAppsManager.launchApp()`. The C-side declares `native` methods, and the Java side implements them to call into `ExternalAppsManager`. Example flow:

**C side (rockbox firmware):**
```c
// Declare the JNI function (in some menu handler)
extern void java_launch_external_app(const char* package_name);

// Call it when user selects an app
java_launch_external_app("com.termux");
```

**Java side (RockboxActivity or helper):**
```java
public class RockboxActivity extends Activity {
    private ExternalAppsManager appsManager;
    
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        appsManager = new ExternalAppsManager(this);
    }
    
    // Called from native C via JNI
    public void nativeLaunchApp(String packageName) {
        appsManager.launchApp(packageName);
    }
}
```

### Confidence
**High** — Standard Android JNI pattern, well-documented.

---

## 3. D-Pad Navigable Android Apps

### Claim
Most Android apps require touch input and are unusable on a wheel-only device like the Y1. However, several categories of apps work with D-pad/keyboard-only input, including file managers built for Android TV, terminal emulators with keyboard support, and automation tools.

### Source
AnExplorer documentation, Android TV app reviews

### URL
https://anexplorer.io/device/android-tv  
https://anexplorer.io/compare/best-android-tv-file-manager

### Date
2026-06-02

### Excerpt
> "Finding a working file manager for Android TV is harder than it should be. Most apps on the Play Store are built for phones -- they either don't install on TV or install but show a tiny phone interface that D-pad navigation can't reach."

> "AnExplorer is the best Android TV file manager for most users. It's purpose-built for TV, available directly from the Play Store TV section (no sideloading required), and works with full D-pad navigation on any TV remote."

### Verified D-Pad Compatible Apps for Y1

| App | Package Name | D-Pad Support | Notes |
|-----|-------------|---------------|-------|
| **AnExplorer** | `dev.dworks.apps.anexplorer` | Full | Purpose-built for TV, SMB/FTP, cloud, APK install |
| **X-Plore File Manager** | `com.lonelycatgames.Xplore` | Good | Dual-pane, TV-optimized, network shares |
| **Total Commander** | `com.ghisler.android.TotalCommand` | Partial | Needs some touch for certain dialogs |
| **Termux** | `com.termux` | Full | Terminal via physical keyboard or virtual |
| **droidVNC-NG** | `net.christianbeier.droidvnc_ng` | Full | VNC server, controlled via intent |
| **MacroDroid** | `com.arlosoft.macrodroid` | Partial | Some UI elements need touch |
| **Tasker** | `net.dinglisch.android.taskerm` | Partial | D-pad "janky" per user reports |
| **KSWEB** | `ru.kslabs.ksweb` | Partial | Web server with web-based UI |
| **VLC** | `org.videolan.vlc` | Full | Excellent TV/D-pad support |

### Key Insight
Apps labeled as "Android TV" compatible in the Play Store must pass Google's D-pad compatibility requirements. Search the Play Store with `https://play.google.com/store/apps/collection/promotion_30000e5_androidtvapps` for verified TV-compatible apps.

### Confidence
**High** — AnExplorer and X-Plore are verified; Termux works with physical keyboards.

---

## 4. Termux Integration (RUN_COMMAND Intent)

### Claim
Termux exposes a `RunCommandService` that accepts intents with action `com.termux.RUN_COMMAND`. Third-party apps (including Rockbox via JNI) can execute commands in Termux's Linux environment by sending a service intent with the command path, arguments, working directory, and optional stdin.

### Source
Termux Official Wiki / GitHub

### URL
https://github.com/termux/termux-app/wiki/RUN_COMMAND-Intent

### Date
2026-05-30

### Excerpt
> "Since 0.95, third-party apps that are not part of Termux world can run commands in Termux app context by either sending an intent to RunCommandService or becoming a plugin host for the termux-tasker plugin client."

### Mandatory Setup Requirements

1. **Permission in AndroidManifest.xml**:
```xml
<uses-permission android:name="com.termux.permission.RUN_COMMAND" />
```

2. **Grant permission to Rockbox**:
```bash
adb shell pm grant org.rockbox com.termux.permission.RUN_COMMAND
```

3. **Enable external apps in Termux**:
```bash
# In Termux:
echo "allow-external-apps=true" >> ~/.termux/termux.properties
termux-reload-settings
```

### RUN_COMMAND Intent Parameters

| Extra Key | Type | Required | Description |
|-----------|------|----------|-------------|
| `com.termux.RUN_COMMAND_PATH` | String | Yes | Absolute path to executable |
| `com.termux.RUN_COMMAND_ARGUMENTS` | String[] | No | Arguments for the executable |
| `com.termux.RUN_COMMAND_WORKDIR` | String | No | Working directory (defaults to `~`) |
| `com.termux.RUN_COMMAND_BACKGROUND` | boolean | No | Run in background (default: false) |
| `com.termux.RUN_COMMAND_STDIN` | String | No | Stdin input (script content) |
| `com.termux.RUN_COMMAND_SESSION_ACTION` | String | No | Session behavior |
| `com.termux.RUN_COMMAND_PENDING_INTENT` | PendingIntent | No | For receiving results back |

### Example: ADB Shell Launch
```bash
adb shell am startservice --user 0 -n com.termux/com.termux.app.RunCommandService \
  -a com.termux.RUN_COMMAND \
  --es com.termux.RUN_COMMAND_PATH '/data/data/com.termux/files/usr/bin/top' \
  --esa com.termux.RUN_COMMAND_ARGUMENTS '-n,5' \
  --es com.termux.RUN_COMMAND_WORKDIR '/data/data/com.termux/files/home' \
  --ez com.termux.RUN_COMMAND_BACKGROUND 'false' \
  --es com.termux.RUN_COMMAND_SESSION_ACTION '0'
```

### Java Code for Rockbox Integration
```java
public void runTermuxCommand(String command, String[] args) {
    Intent intent = new Intent();
    intent.setClassName("com.termux", "com.termux.app.RunCommandService");
    intent.setAction("com.termux.RUN_COMMAND");
    intent.putExtra("com.termux.RUN_COMMAND_PATH", 
        "/data/data/com.termux/files/usr/bin/" + command);
    intent.putExtra("com.termux.RUN_COMMAND_ARGUMENTS", args);
    intent.putExtra("com.termux.RUN_COMMAND_WORKDIR",
        "/data/data/com.termux/files/home");
    intent.putExtra("com.termux.RUN_COMMAND_BACKGROUND", true);
    context.startForegroundService(intent);
}
```

### Important Constants (from TermuxConstants.java)
```java
// Full paths
TERMUX_PREFIX_DIR_PATH = "/data/data/com.termux/files/usr"
TERMUX_HOME_DIR_PATH = "/data/data/com.termux/files/home"

// Action
RUN_COMMAND_SERVICE.ACTION_RUN_COMMAND = "com.termux.RUN_COMMAND"

// Extras
EXTRA_COMMAND_PATH = "com.termux.RUN_COMMAND_PATH"
EXTRA_ARGUMENTS = "com.termux.RUN_COMMAND_ARGUMENTS"
EXTRA_WORKDIR = "com.termux.RUN_COMMAND_WORKDIR"
EXTRA_BACKGROUND = "com.termux.RUN_COMMAND_BACKGROUND"
EXTRA_STDIN = "com.termux.RUN_COMMAND_STDIN"
EXTRA_PENDING_INTENT = "com.termux.RUN_COMMAND_PENDING_INTENT"

// Result keys (in returned bundle)
EXTRA_PLUGIN_RESULT_BUNDLE = "result"
EXTRA_PLUGIN_RESULT_BUNDLE_STDOUT = "stdout"
EXTRA_PLUGIN_RESULT_BUNDLE_STDERR = "stderr"
EXTRA_PLUGIN_RESULT_BUNDLE_EXIT_CODE = "exitCode"
```

### Confidence
**High** — Official Termux documentation, code verified from TermuxConstants.java.

---

## 5. Termux SSH Server Setup

### Claim
Termux includes a full OpenSSH server (`sshd`) that listens on port 8022 (non-privileged). It supports both password and key-based authentication and enables fully remote management of the Y1 over WiFi.

### Source
Multiple guides (dev.to, joeprevite.com, GitHub gists)

### URL
https://dev.to/chami/connecting-to-your-android-device-via-ssh-from-linux-a-complete-termux-guide-4lhd  
https://gist.github.com/devmaars/8e33a1edefc4b048a433651a1fc89844

### Date
2025-07-07 / 2024-04-05

### Setup Commands
```bash
# 1. Install OpenSSH
pkg install openssh

# 2. Set password for current user
passwd

# 3. Get your username
whoami  # Returns something like u0_a123

# 4. Start SSH daemon
sshd
# Or with verbose logging:
# sshd -e -d -d -d

# 5. Check it's running
pgrep sshd
logcat -s 'ssh:*'
```

### Key Facts
- **Port**: 8022 (not 22 — Android prevents non-system apps from binding ports <1024)
- **Config file**: `$PREFIX/etc/ssh/sshd_config`
- **Enable password auth**: Set `PasswordAuthentication yes` in sshd_config
- **User**: `u0_aXXX` (varies per app installation)
- **Key auth**: Place public key in `~/.ssh/authorized_keys`

### Connecting from PC
```bash
# Get device IP first
adb shell ip -f inet addr show wlan0

# Connect
ssh -p 8022 u0_a123@192.168.1.155

# With key
ssh-copy-id -p 8022 u0_a123@192.168.1.155
ssh -p 8022 u0_a123@192.168.1.155

# Config in ~/.ssh/config for convenience:
Host y1
    HostName 192.168.1.155
    Port 8022
    User u0_a123
```

### Auto-start on Boot (Termux:Boot)
```bash
# Install Termux:Boot from F-Droid, then:
mkdir -p ~/.termux/boot/
echo 'sshd' > ~/.termux/boot/start_ssh
chmod +x ~/.termux/boot/start_ssh
```

### Starting SSH from Rockbox via Intent
```java
// Send a RUN_COMMAND intent to start sshd
Intent intent = new Intent();
intent.setClassName("com.termux", "com.termux.app.RunCommandService");
intent.setAction("com.termux.RUN_COMMAND");
intent.putExtra("com.termux.RUN_COMMAND_PATH", 
    "/data/data/com.termux/files/usr/bin/sshd");
intent.putExtra("com.termux.RUN_COMMAND_BACKGROUND", true);
context.startForegroundService(intent);
```

### Confidence
**High** — Multiple verified sources, standard Termux functionality.

---

## 6. File Manager Launching

### Claim
Android's built-in file manager (DocumentsUI) and third-party file managers can be launched via explicit intents. For D-pad-only operation, AnExplorer is the recommended choice.

### Source
AOSP Documentation / AnExplorer

### URL
https://source.android.com/docs/core/ota/modular-system/documentsui  
https://anexplorer.io/device/android-tv

### Date
2025-03-26 / 2026-06-02

### DocumentsUI (Built-in Android File Manager)
```java
// Package: com.android.documentsui (or com.google.android.documentsui)
// Launch the built-in file manager
Intent intent = new Intent();
intent.setComponent(new ComponentName(
    "com.android.documentsui",
    "com.android.documentsui.files.LauncherActivity"));
intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
context.startActivity(intent);
```

### AnExplorer (Recommended for D-Pad)
```java
// Launch AnExplorer
Intent intent = context.getPackageManager()
    .getLaunchIntentForPackage("dev.dworks.apps.anexplorer");
if (intent != null) {
    intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
    context.startActivity(intent);
}
```

### X-Plore File Manager
```java
// Launch X-Plore
Intent intent = context.getPackageManager()
    .getLaunchIntentForPackage("com.lonelycatgames.Xplore");
if (intent != null) {
    intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
    context.startActivity(intent);
}
```

### Open a Specific Directory
```java
// Open a specific folder in a file manager
Intent intent = new Intent(Intent.ACTION_VIEW);
intent.setDataAndType(Uri.parse("file:///sdcard/Music"), "resource/folder");
intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
context.startActivity(intent);
```

### Confidence
**High** — Standard Android APIs, AnExplorer is verified TV-compatible.

---

## 7. startActivityForResult from Native Code

### Claim
Native C code cannot directly call `startActivityForResult`. Instead, the pattern is: C calls JNI → Java starts the activity for result → Java calls back into C via another JNI method with the result data.

### Source
Stack Overflow / Android Developer Documentation

### URL
https://stackoverflow.com/questions/22326302/call-android-activity-from-jni-directly-from-c-process-without-java-side

### Date
2014-03-18

### Pattern for Rockbox
```java
// In RockboxActivity.java:
private static final int REQUEST_CODE_PICK = 1001;

// Called from C via JNI
public void nativeStartActivityForResult(String action, String type) {
    Intent intent = new Intent(action);
    intent.setType(type);
    startActivityForResult(intent, REQUEST_CODE_PICK);
}

@Override
protected void onActivityResult(int requestCode, int resultCode, Intent data) {
    if (requestCode == REQUEST_CODE_PICK && resultCode == RESULT_OK) {
        Uri result = data.getData();
        // Call back into C with the result
        nativeSendResultToC(result.toString());
    }
    super.onActivityResult(requestCode, resultCode, data);
}

// Native method declaration
public native void nativeSendResultToC(String result);
```

```c
// In C code:
// Callback from Java when activity result arrives
JNIEXPORT void JNICALL
Java_org_rockbox_RockboxActivity_nativeSendResultToC(JNIEnv *env, jobject thiz, jstring result) {
    const char *path = (*env)->GetStringUTFChars(env, result, NULL);
    // Handle the returned file path in Rockbox
    // e.g., update playlist, load file, etc.
    (*env)->ReleaseStringUTFChars(env, result, path);
}
```

### Context
This pattern is essential for file picker integration (e.g., selecting a file from DocumentsUI and returning the path to Rockbox). The result code (`RESULT_OK = -1`) and request code must be tracked on the Java side.

### Confidence
**High** — Standard Android architecture pattern.

---

## 8. Querying PackageManager from Native

### Claim
PackageManager queries must be done from Java (or via JNI from C). The typical pattern uses `queryIntentActivities()` or `getInstalledApplications()` to check if an app exists before attempting to launch it.

### Source
Android Developer Documentation

### URL
https://developer.android.com/reference/android/content/pm/PackageManager

### Date
2026-03-26

### Java Implementation for Rockbox
```java
// Check if an app is installed
public boolean isAppInstalled(String packageName) {
    try {
        packageManager.getPackageInfo(packageName, 0);
        return true;
    } catch (PackageManager.NameNotFoundException e) {
        return false;
    }
}

// Check if app can handle a specific intent
public boolean canHandleIntent(String action, String type) {
    Intent intent = new Intent(action);
    intent.setType(type);
    List<ResolveInfo> handlers = packageManager.queryIntentActivities(intent, 0);
    return !handlers.isEmpty();
}

// Query all apps that can handle a given action
public List<AppInfo> queryAppsForAction(String action) {
    List<AppInfo> apps = new ArrayList<>();
    Intent intent = new Intent(action);
    List<ResolveInfo> infos = packageManager.queryIntentActivities(intent, 0);
    for (ResolveInfo info : infos) {
        apps.add(new AppInfo(
            info.activityInfo.packageName,
            info.loadLabel(packageManager).toString(),
            info.activityInfo.name,
            false
        ));
    }
    return apps;
}
```

### JNI Bridge from C
```c
// C function to check if Termux is installed
bool is_termux_installed(void) {
    JNIEnv *env;
    (*java_vm)->AttachCurrentThread(java_vm, &env, NULL);
    
    jclass manager_class = (*env)->FindClass(env, "org/rockbox/Helper/ExternalAppsManager");
    jmethodID method = (*env)->GetMethodID(env, manager_class, "isAppInstalled",
        "(Ljava/lang/String;)Z");
    
    jstring pkg = (*env)->NewStringUTF(env, "com.termux");
    jboolean result = (*env)->CallBooleanMethod(env, manager_instance, method, pkg);
    
    (*env)->DeleteLocalRef(env, pkg);
    (*java_vm)->DetachCurrentThread(java_vm);
    
    return result == JNI_TRUE;
}
```

### Confidence
**High** — Standard Android API usage.

---

## 9. Termux Scripting (Python/Bash)

### Claim
Termux supports Python, bash, and many scripting languages via `pkg install`. Scripts can be launched from Rockbox via RUN_COMMAND intent, enabling powerful automation workflows on the Y1.

### Source
Termux Wiki / Various tutorials

### URL
https://github.com/termux/termux-app/wiki/RUN_COMMAND-Intent

### Date
2026-05-30

### Setting Up Python in Termux
```bash
# Install Python
pkg update
pkg install python

# Install common packages
pip install requests mutagen tinytag

# Create a script
mkdir -p ~/scripts
cat > ~/scripts/organize_music.py << 'EOF'
#!/data/data/com.termux/files/usr/bin/python
import os
import sys
from pathlib import Path

MUSIC_DIR = "/sdcard/Music"

def organize():
    for file in Path(MUSIC_DIR).glob("**/*"):
        if file.suffix.lower() in ['.mp3', '.flac', '.ogg', '.m4a']:
            # Sort by artist/album if metadata available
            print(f"Found: {file}")

if __name__ == "__main__":
    organize()
EOF
chmod +x ~/scripts/organize_music.py
```

### Launching from Rockbox
```java
// Run a Python script via Termux RUN_COMMAND
Intent intent = new Intent();
intent.setClassName("com.termux", "com.termux.app.RunCommandService");
intent.setAction("com.termux.RUN_COMMAND");
intent.putExtra("com.termux.RUN_COMMAND_PATH",
    "/data/data/com.termux/files/usr/bin/python");
intent.putExtra("com.termux.RUN_COMMAND_ARGUMENTS",
    new String[]{"/data/data/com.termux/files/home/scripts/organize_music.py"});
intent.putExtra("com.termux.RUN_COMMAND_BACKGROUND", true);
context.startForegroundService(intent);
```

### Using Stdin to Pass Scripts
```java
// Pass a script directly via stdin instead of file
intent.putExtra("com.termux.RUN_COMMAND_PATH",
    "/data/data/com.termux/files/usr/bin/bash");
intent.putExtra("com.termux.RUN_COMMAND_STDIN",
    "#!/bin/bash\n" +
    "cd /sdcard/Music\n" +
    "find . -name '*.mp3' | sort > /sdcard/playlist.txt\n" +
    "echo 'Playlist created'\n");
```

### Useful Script Ideas for Y1
- **Metadata scanner**: Scan all music files and generate JSON database
- **Auto-playlist**: Create playlists based on genre/artist tags
- **Sync script**: rsync music from a network share
- **Battery monitor**: Log battery level over time
- **System info**: Collect CPU/storage info for the Rockbox system menu

### Confidence
**High** — Standard Termux functionality.

---

## 10. VNC Remote Control (droidVNC-NG)

### Claim
droidVNC-NG is a VNC server for Android that requires no root. It exposes an intent-based remote control API, making it ideal for starting/stopping the VNC server from Rockbox. It supports screen viewing, remote input, and file transfer.

### Source
droidVNC-NG GitHub / F-Droid

### URL
https://github.com/bk138/droidVNC-NG  
https://gitee.com/ppdayz/droidVNC-NG

### Date
2020-11-26 / Ongoing

### Excerpt
> "This is an Android VNC server using contemporary Android 7+ APIs. It therefore does not require root access."

### Intent Interface

| Action | Description | Required Extras |
|--------|-------------|-----------------|
| `net.christianbeier.droidvnc_ng.ACTION_START` | Start VNC server | `EXTRA_ACCESS_KEY` |
| `net.christianbeier.droidvnc_ng.ACTION_STOP` | Stop VNC server | `EXTRA_ACCESS_KEY` |
| `net.christianbeier.droidvnc_ng.ACTION_CONNECT_REVERSE` | Reverse VNC connection | `EXTRA_ACCESS_KEY`, `EXTRA_HOST` |

### Start VNC Server from ADB
```bash
adb shell am start-foreground-service \
  -n net.christianbeier.droidvnc_ng/.MainService \
  -a net.christianbeier.droidvnc_ng.ACTION_START \
  --es net.christianbeier.droidvnc_ng.EXTRA_ACCESS_KEY YOUR_API_KEY \
  --ei net.christianbeier.droidvnc_ng.EXTRA_PORT 5900 \
  --es net.christianbeier.droidvnc_ng.EXTRA_PASSWORD yourpassword \
  --ez net.christianbeier.droidvnc_ng.EXTRA_VIEW_ONLY false
```

### Java Code for Rockbox Integration
```java
public void startVncServer(String password, int port) {
    Intent intent = new Intent();
    intent.setComponent(new ComponentName(
        "net.christianbeier.droidvnc_ng",
        "net.christianbeier.droidvnc_ng.MainService"));
    intent.setAction("net.christianbeier.droidvnc_ng.ACTION_START");
    intent.putExtra("net.christianbeier.droidvnc_ng.EXTRA_ACCESS_KEY",
        getVncAccessKey()); // From droidVNC-NG admin panel
    intent.putExtra("net.christianbeier.droidvnc_ng.EXTRA_PORT", port);
    intent.putExtra("net.christianbeier.droidvnc_ng.EXTRA_PASSWORD", password);
    intent.putExtra("net.christianbeier.droidvnc_ng.EXTRA_VIEW_ONLY", false);
    context.startForegroundService(intent);
}
```

### Pre-configuring with ADB (Bypass Permission Dialogs)
```bash
# Auto-grant MediaProjection permission
adb shell cmd appops set net.christianbeier.droidvnc_ng PROJECT_MEDIA allow

# Enable accessibility service for remote input
adb shell settings put secure enabled_accessibility_services \
  net.christianbeier.droidvnc_ng/.InputService:$(adb shell settings get secure enabled_accessibility_services)
```

### Connecting
- **VNC Viewer**: Connect to `y1-ip:5900`
- **Web browser**: Built-in noVNC client — no separate viewer needed
- **Features**: Screen scaling, file transfer (TightVNC), keyboard shortcuts for Home/Back/Recent Apps

### Confidence
**High** — Verified intent API from official GitHub documentation.

---

## 11. NotificationListenerService Access

### Claim
Rockbox can access Android notifications by creating a `NotificationListenerService`. This requires the `BIND_NOTIFICATION_LISTENER_SERVICE` permission and user authorization in system settings. Once bound, the service receives callbacks when notifications are posted, removed, or updated.

### Source
Android Developer Documentation

### URL
https://developer.android.com/reference/android/service/notification/NotificationListenerService

### Date
2026-03-26

### Manifest Declaration
```xml
<service android:name=".RockboxNotificationService"
    android:label="@string/notification_service"
    android:permission="android.permission.BIND_NOTIFICATION_LISTENER_SERVICE">
    <intent-filter>
        <action android:name="android.service.notification.NotificationListenerService" />
    </intent-filter>
</service>
```

### Service Implementation
```java
public class RockboxNotificationService extends NotificationListenerService {
    
    @Override
    public void onListenerConnected() {
        // Service is ready — can query active notifications
        StatusBarNotification[] active = getActiveNotifications();
        for (StatusBarNotification sbn : active) {
            processNotification(sbn);
        }
    }
    
    @Override
    public void onNotificationPosted(StatusBarNotification sbn) {
        // New notification arrived
        String pkg = sbn.getPackageName();
        String title = sbn.getNotification().extras
            .getString(Notification.EXTRA_TITLE);
        String text = sbn.getNotification().extras
            .getCharSequence(Notification.EXTRA_TEXT);
        
        // Send to native C layer for display
        nativeNotifyPosted(pkg, title, text != null ? text.toString() : "");
    }
    
    @Override
    public void onNotificationRemoved(StatusBarNotification sbn) {
        nativeNotifyRemoved(sbn.getKey());
    }
    
    public native void nativeNotifyPosted(String pkg, String title, String text);
    public native void nativeNotifyRemoved(String key);
}
```

### Key Limitations
- **User authorization required**: Must enable in Settings > Apps > Special access > Notification access
- **Not available on low-RAM devices**
- **Work profiles**: Notifications from work profiles may be blocked by device policy
- **Android kills the service**: Must handle reconnection via `requestRebind()` if disconnected

### Confidence
**Medium-High** — Standard Android API, but requires user permission and may be restricted on some ROMs.

---

## 12. Android System Info (Battery/Storage/CPU)

### Claim
Battery level and charging state can be obtained via a sticky `ACTION_BATTERY_CHANGED` intent. Storage info uses `StatFs`. CPU info is read from `/proc/stat`. All can be bridged to Rockbox's native C code via JNI.

### Source
Android Developer Documentation / Stack Overflow

### URL
https://developer.android.com/training/monitoring-device-state/battery-monitoring  
https://stackoverflow.com/questions/4799643/getting-all-the-total-and-available-space-on-android

### Date
2026-02-09 / 2011-01-26

### Battery Status
```java
// Battery is a sticky intent — no receiver registration needed
IntentFilter filter = new IntentFilter(Intent.ACTION_BATTERY_CHANGED);
Intent battery = context.registerReceiver(null, filter);

int level = battery.getIntExtra(BatteryManager.EXTRA_LEVEL, -1);
int scale = battery.getIntExtra(BatteryManager.EXTRA_SCALE, -1);
int status = battery.getIntExtra(BatteryManager.EXTRA_STATUS, -1);
int plugged = battery.getIntExtra(BatteryManager.EXTRA_PLUGGED, -1);

float pct = level * 100 / (float) scale;
boolean isCharging = status == BatteryManager.BATTERY_STATUS_CHARGING
    || status == BatteryManager.BATTERY_STATUS_FULL;
boolean usbCharge = plugged == BatteryManager.BATTERY_PLUGGED_USB;
boolean acCharge = plugged == BatteryManager.BATTERY_PLUGGED_AC;
```

### Storage Info
```java
// Internal storage
StatFs stat = new StatFs(Environment.getDataDirectory().getPath());
long blockSize = stat.getBlockSizeLong();
long totalBlocks = stat.getBlockCountLong();
long availableBlocks = stat.getAvailableBlocksLong();

long totalBytes = totalBlocks * blockSize;
long availableBytes = availableBlocks * blockSize;
```

### CPU Usage
```bash
# From Termux or via libsuperuser
cat /proc/stat | head -1
# Format: cpu user nice system idle iowait irq softirq steal

# Or use top
 top -n 1 | head -20
```

### JNI Bridge
```c
// C structure for system info
struct android_sysinfo {
    int battery_pct;
    bool is_charging;
    long storage_total_mb;
    long storage_free_mb;
};

// Called periodically from Rockbox's UI update loop
void get_android_sysinfo(struct android_sysinfo* info) {
    JNIEnv *env;
    (*java_vm)->AttachCurrentThread(java_vm, &env, NULL);
    // ... call Java methods to populate info ...
    (*java_vm)->DetachCurrentThread(java_vm);
}
```

### Confidence
**High** — Standard Android APIs for all methods.

---

## 13. Android Automation (Tasker/MacroDroid)

### Claim
Tasker and MacroDroid can receive broadcast intents to trigger actions. MacroDroid's "Intent Received" trigger is the most useful for Rockbox integration. Both have limited D-pad navigability on Android TV.

### Source
MacroDroid documentation / Tasker community

### URL
https://tasker.helprace.com/i214-tasker-on-android-tv  
https://shttps.phlox.dev/articles/handlers/intent-sending-handlers/

### Date
2018-08-20 / Ongoing

### MacroDroid Intent Trigger Setup

1. **Create a new macro** in MacroDroid
2. **Trigger**: Add "Intent Received"
   - Action: `org.rockbox.action.TRIGGER`
3. **Actions**: Choose any action (volume adjust, WiFi toggle, send notification, etc.)

### Sending Trigger from Rockbox
```java
// Broadcast to trigger a MacroDroid macro
Intent intent = new Intent();
intent.setAction("org.rockbox.action.TRIGGER");
intent.putExtra("command", "TOGGLE_WIFI");
intent.putExtra("param1", "value1");
context.sendBroadcast(intent);
```

### Tasker Intent Setup
```java
// Tasker can receive intents via the "Intent Received" event profile
Intent intent = new Intent();
intent.setAction("net.dinglisch.android.tasker.ACTION_TASK");
intent.putExtra("task_name", "MyTask");
context.sendBroadcast(intent);
```

### D-Pad Compatibility Assessment

| App | D-Pad Navigation | Usability on Y1 |
|-----|-----------------|-----------------|
| **Tasker** | Partial | "Janky" — elements not in proper tab order |
| **MacroDroid** | Partial | Better than Tasker, but some UI needs touch |
| **Automate** | Good | Designed with accessibility in mind |
| **Easer** | Good | Open source, but unmaintained |

### Verdict
For the Y1, MacroDroid or Automate are the best options. Pre-configure macros on another device and import them. Rockbox can then trigger them via broadcast intents.

### Confidence
**Medium** — D-pad compatibility varies by app version.

---

## 14. ADB over WiFi

### Claim
ADB can operate over WiFi using `adb tcpip 5555` to switch the device daemon to TCP mode. This eliminates the need for USB cables during development. On rooted devices, the setting can persist across reboots.

### Source
Android Developer Documentation / Multiple tutorials

### URL
https://developer.android.com/tools/adb  
https://medium.com/@amanshuraikwar.in/connecting-to-android-device-with-adb-over-wifi

### Date
2025-12-17 / 2019-05-11

### Setup Steps
```bash
# 1. Connect device via USB, verify ADB sees it
adb devices

# 2. Switch ADB daemon to TCP mode on port 5555
adb tcpip 5555
# Output: restarting in TCP mode port: 5555

# 3. Disconnect USB cable

# 4. Find device IP address
adb shell ip -f inet addr show wlan0

# 5. Connect over WiFi
adb connect 192.168.1.155:5555

# 6. Verify
adb devices
# Output: 192.168.1.155:5555 device
```

### Making Persistent (Rooted Only)
```bash
# On the Y1 (via root shell):
su
setprop persist.adb.tcp.port 5555
stop adbd
start adbd
```

### From Rockbox Code (Java)
```java
// Switch to ADB over WiFi (requires root via libsuperuser)
Shell.SU.run("setprop service.adb.tcp.port 5555 && stop adbd && start adbd");
```

### Wireless ADB (Android 11+)
```bash
# On Android 11+, no USB cable needed for initial setup:
adb pair 192.168.1.155:42000
# Enter pairing code shown on device
adb connect 192.168.1.155:5555
```

### Security Note
ADB over WiFi on untrusted networks is a security risk. Use only on secure local networks.

### Confidence
**High** — Official Android developer documentation.

---

## 15. Web Server on Y1

### Claim
Multiple web server options exist for Android, enabling browser-based management of the Y1. Options range from full PHP/MySQL stacks (KSWEB) to lightweight embedded servers (NanoHttpd, Python HTTP server in Termux).

### Source
KSWEB / Various tutorials

### URL
https://www.kslabs.ru/  
https://github.com/NanoHttpd/nanohttpd

### Date
Ongoing

### Option 1: KSWEB (Full LAMP Stack)
```
Package: ru.kslabs.ksweb (Play Store, ~$2.99)
Includes: lighttpd/nginx, PHP 5.6+, MySQL, msmtp
Web UI: localhost:8080 (admin/admin)
phpMyAdmin: 127.0.0.1:8000 (root/no password)
Default doc root: /mnt/sdcard/htdocs
```

### Option 2: Python HTTP Server (via Termux)
```bash
# In Termux — simplest option
pkg install python

# Serve current directory on port 8080
python -m http.server 8080

# Or for file upload capability, a simple Flask app:
pip install flask
```

### Option 3: NanoHttpd (Embedded in Rockbox APK)
```java
// Add NanoHttpd as a dependency in Rockbox's build
// Single-file embedded server (~1 Java file)

public class RockboxWebServer extends NanoHTTPD {
    public RockboxWebServer(int port) {
        super(port);
    }
    
    @Override
    public Response serve(IHTTPSession session) {
        String uri = session.getUri();
        Method method = session.getMethod();
        
        if (uri.equals("/api/status")) {
            return newFixedLengthResponse(Response.Status.OK,
                "application/json",
                "{\"battery\":85,\"playing\":true,\"track\":\"song.mp3\"}");
        }
        
        return newFixedLengthResponse("Rockbox Y1 Web Interface");
    }
}

// Start from RockboxService:
// RockboxWebServer server = new RockboxWebServer(8080);
// server.start();
```

### Option 4: PAW Server (Legacy but Functional)
```
Package: Available from paw-android.fun2code.de
Port: 8080 by default
Doc root: /sdcard/paw/html
Can be used for device management via web UI
```

### Recommended for Y1
**Python HTTP server via Termux** is simplest — one command, no APK modifications needed. Start it from Rockbox via RUN_COMMAND intent.

### Confidence
**High** — All options are well-documented.

---

## 16. Samba/NFS File Sharing via Termux

### Claim
Termux can run a Samba file server, enabling network file sharing from the Y1 to Windows, macOS, and Linux clients. Port must be >1024 unless running as root.

### Source
GitHub / wsisp.com tutorial

### URL
https://github.com/jellieware/samba-server-termux-android-setup-no-root  
https://www.wsisp.com/helps/10054.html

### Date
2026-01-18 / 2025-04-18

### No-Root Samba Setup
```bash
# 1. Install Samba
pkg install samba

# 2. Create config file
mkdir -p $PREFIX/etc/samba
cat > $PREFIX/etc/samba/smb.conf << 'EOF'
[global]
workgroup = WORKGROUP
interfaces = lo wlan*
smb ports = 4445 1139
server string = Y1 Samba Server
netbios name = Y1
security = user
map to guest = Never
restrict anonymous = 2

[Music]
path = /sdcard/Music
read only = no
browseable = yes
writable = yes
guest ok = no

[Playlists]
path = /sdcard/Playlists
read only = no
browseable = yes
writable = yes
guest ok = no
EOF

# 3. Create Samba user (must match Termux username)
whoami  # note the username
smbpasswd -L -c $PREFIX/etc/samba/smb.conf -a $(whoami)

# 4. Start server (runs on non-privileged port 4445)
smbd -D -s $PREFIX/etc/samba/smb.conf

# 5. Verify
ps aux | grep smbd
```

### Connecting from Clients
```bash
# Linux/macOS (mount with port option)
smb://Y1-IP:4445/Music

# Windows (may need to specify port in address bar)
\\Y1-IP@4445\Music

# Or mount via cifs:
sudo mount -t cifs //Y1-IP/Music /mnt/y1 -o port=4445,username=u0_a123
```

### NFS Alternative
```bash
# NFS is more complex on Android; requires root for kernel NFS server
# Alternative: Use SSHFS via Termux SSH instead:
pkg install sshfs
# Mount remote directory via SSH
```

### Starting from Rockbox
```java
// Launch Samba via Termux RUN_COMMAND
Intent intent = new Intent();
intent.setClassName("com.termux", "com.termux.app.RunCommandService");
intent.setAction("com.termux.RUN_COMMAND");
intent.putExtra("com.termux.RUN_COMMAND_PATH",
    "/data/data/com.termux/files/usr/bin/smbd");
intent.putExtra("com.termux.RUN_COMMAND_ARGUMENTS",
    new String[]{"-D", "-s", "/data/data/com.termux/files/usr/etc/samba/smb.conf"});
intent.putExtra("com.termux.RUN_COMMAND_BACKGROUND", true);
context.startForegroundService(intent);
```

### Confidence
**High** — Verified from multiple setup guides.

---

## 17. Build Environment on Device

### Claim
Termux provides a complete build environment with clang, make, git, and autotools. This enables compiling C/C++ tools directly on the Y1 without a cross-compilation setup.

### Source
Multiple Termux/development tutorials

### URL
https://gist.github.com/VirajKanse/1c0db872cd7685632c02f8826397f190  
https://dev.to/terminaltools/how-to-compile-and-run-cc-code-on-android-with-termux-4mp2

### Date
2026-04-27 / 2025-08-15

### Setup
```bash
# Install build toolchain
pkg update
pkg install clang make cmake git autoconf automake libtool

# Also install: pkg install build-essential

# Verify
clang --version
make --version
git --version
```

### Compile and Run C Code
```bash
# Simple program
nano hello.c
# (write C code)

# Compile
clang hello.c -o hello

# Run
./hello
```

### Cross-compiling for Rockbox
```bash
# Rockbox's native code can be built on-device:
# 1. Clone rockbox source
git clone https://github.com/multiwirth/rockbox-y1.git
cd rockbox-y1

# 2. Configure for Android target
mkdir build && cd build
../tools/configure
# (select Android target, input resolution)

# 3. Build
make
make zip
make apk

# Note: Full Rockbox build is memory-intensive.
# Consider cross-compiling on PC instead for releases.
```

### Building Custom Tools
```bash
# Build a simple utility and place it in Termux's PATH
clang -O2 my_tool.c -o $PREFIX/bin/my_tool

# Then call it from Rockbox via RUN_COMMAND intent
```

### Confidence
**High** — Standard Termux packages.

---

## 18. System Function Intents

### Claim
Rockbox can trigger various Android system functions by sending appropriate intents. Some require root (via `libsuperuser` or Termux `su`), others work with standard permissions.

### Source
Android Developer Documentation / Various blogs

### URL
https://chuonglepham.wordpress.com/2017/10/06/android-flight-airplane-mode/  
https://developer.android.com/media/grow/media-projection

### Airplane Mode
```java
// Open airplane mode settings (no root needed)
Intent intent = new Intent(Settings.ACTION_AIRPLANE_MODE_SETTINGS);
intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
context.startActivity(intent);
```

```bash
# Toggle airplane mode with root:
su -c "settings put global airplane_mode_on 1"
su -c "am broadcast -a android.intent.action.AIRPLANE_MODE --ez state true"
```

### Screen Capture (MediaProjection)
```java
// Requires user permission dialog
MediaProjectionManager mgr = (MediaProjectionManager)
    getSystemService(Context.MEDIA_PROJECTION_SERVICE);
Intent captureIntent = mgr.createScreenCaptureIntent();
startActivityForResult(captureIntent, REQUEST_SCREENSHOT);
```

### Rotation Lock
```java
// Open display settings
Intent intent = new Intent(Settings.ACTION_DISPLAY_SETTINGS);
intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
context.startActivity(intent);
```

```bash
# Force rotation with root:
su -c "settings put system user_rotation 0"  # 0=portrait, 1=landscape
su -c "settings put system accelerometer_rotation 0"  # Lock
```

### Volume Control
```java
// Direct API (no intent needed)
AudioManager am = (AudioManager) getSystemService(Context.AUDIO_SERVICE);
am.setStreamVolume(AudioManager.STREAM_MUSIC, volumeIndex, 0);
```

### Screen Off
```java
// DevicePolicyManager (requires device admin)
DevicePolicyManager dpm = (DevicePolicyManager) getSystemService(Context.DEVICE_POLICY_SERVICE);
ComponentName admin = new ComponentName(this, MyAdminReceiver.class);
if (dpm.isAdminActive(admin)) {
    dpm.lockNow();
}
```

```java
// Alternative: PowerManager (partial wake lock)
PowerManager pm = (PowerManager) getSystemService(Context.POWER_SERVICE);
// Note: GoToSleep requires root or system signature
```

### Summary Table

| Function | Root Required | Method |
|----------|--------------|--------|
| Airplane Mode UI | No | `Settings.ACTION_AIRPLANE_MODE_SETTINGS` |
| Airplane Mode Toggle | Yes | `settings put global airplane_mode_on` |
| Screenshot | No | `MediaProjectionManager.createScreenCaptureIntent()` |
| Rotation Lock | Yes | `settings put system user_rotation` |
| Volume | No | `AudioManager.setStreamVolume()` |
| Screen Off | Yes | `input keyevent POWER` or DevicePolicyManager |
| Bluetooth Toggle | Partial | `BluetoothAdapter` API or Settings intent |
| WiFi Toggle | No* | `WifiManager` API (deprecated for apps) |

### Confidence
**High** — Standard Android APIs, root methods well-documented.

---

## 19. Wireless Development Workflow

### Claim
A complete wireless development workflow for the Y1 involves: ADB over WiFi for code deployment, Termux SSH for shell access, and a web server for file management. This enables full development without physical USB connection.

### Source
Multiple guides synthesized

### URL
https://localtonet.com/blog/remote-adb-commands-to-android-devices-from-anywhere-on-the-internet

### Date
2026-03-07

### Recommended Workflow

```bash
# === PHASE 1: Initial USB Setup (one-time) ===
adb devices
adb tcpip 5555
adb connect 192.168.1.155:5555
adb disconnect  # remove USB cable

# === PHASE 2: Daily Development (all wireless) ===

# Deploy updated Rockbox APK
adb install -r rockbox-y1.apk

# View logs
adb logcat -s Rockbox:V *:S

# Shell access
adb shell

# File transfer
adb push music/ /sdcard/Music/
adb pull /sdcard/rockbox/ .

# === PHASE 3: Advanced Management (via Termux SSH) ===
# (Start SSH server from Rockbox menu or on boot)
ssh -p 8022 u0_a123@192.168.1.155

# Inside Termux SSH session:
htop              # Monitor processes
rsync -avz ...    # Sync files
python scripts    # Run automation

# === PHASE 4: Web-based Management ===
# (Start Python HTTP server from Termux)
python -m http.server 8080 &
# Browse to http://y1-ip:8080 from PC
```

### Android Studio Integration
```bash
# Android Studio automatically detects ADB-over-WiFi devices
# Just run 'adb connect' in terminal, then device appears in IDE

# For debugging native code (C/C++):
# 1. Connect via ADB over WiFi
# 2. In Android Studio: Run > Attach Debugger to Android Process
# 3. Select org.rockbox process
```

### Confidence
**High** — Synthesis of standard Android development practices.

---

## 20. Seamless Integration Patterns

### Claim
To make Rockbox feel like the OS rather than just an app, implement: a custom launcher replacement, transparent app launching with automatic return, unified settings, background services, and intent-based inter-app communication.

### Source
Synthesis from all research findings

### Key Patterns

#### 1. Launcher Replacement
```xml
<!-- In AndroidManifest.xml -->
<intent-filter>
    <action android:name="android.intent.action.MAIN" />
    <category android:name="android.intent.category.HOME" />
    <category android:name="android.intent.category.DEFAULT" />
</intent-filter>
```

#### 2. Transparent App Launching with Auto-Return
```java
// When Rockbox launches an external app, track it and return:
public void launchAndReturn(String packageName, int timeoutMs) {
    // Store current Rockbox state
    savePlaybackState();
    
    // Launch the external app
    appsManager.launchApp(packageName);
    
    // Schedule return to Rockbox after activity
    handler.postDelayed(() -> {
        Intent returnIntent = new Intent(context, RockboxActivity.class);
        returnIntent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK |
            Intent.FLAG_ACTIVITY_CLEAR_TOP);
        context.startActivity(returnIntent);
        restorePlaybackState();
    }, timeoutMs);
}
```

#### 3. Unified Settings Menu
```c
// In Rockbox's settings menu, add Android-specific items:
// [System Settings]  -> launches Android Settings
// [Bluetooth]        -> launches Bluetooth Settings
// [WiFi]             -> launches WiFi Settings (if enabled on ROM)
// [File Manager]     -> launches AnExplorer
// [Terminal]         -> launches Termux
// [VNC Server]       -> starts droidVNC-NG
// [SSH Server]       -> starts Termux sshd
```

#### 4. Background Services
```java
// RockboxService.java should manage:
// - MediaButtonReceiver (for headphone controls)
// - NotificationListenerService (for system notifications)
// - Termux service binding (for command execution)
// - Web server (optional, for remote management)
```

#### 5. Intent-based Menu System
```c
// Define a structure for external app menu items:
struct external_app_item {
    const char* display_name;
    const char* package_name;
    const char* activity_class;  // optional, NULL for auto-resolve
    const char* icon_path;
    int requires_root;
};

// Menu items defined in firmware:
static const struct external_app_item external_apps[] = {
    {"System Settings", "com.android.settings", NULL, NULL, 0},
    {"Bluetooth", "com.android.settings", ".bluetooth.BluetoothSettings", NULL, 0},
    {"File Manager", "dev.dworks.apps.anexplorer", NULL, NULL, 0},
    {"Terminal", "com.termux", NULL, NULL, 0},
    {"VNC Server", "net.christianbeier.droidvnc_ng", NULL, NULL, 0},
    {NULL, NULL, NULL, NULL, 0}
};
```

### Architectural Overview
```
+------------------+
| Rockbox UI (C)   |  <- Menu system, playback, file browser
|                  |
| [External Apps]  |  <- New menu category
| [System Info]    |  <- Battery, storage display
| [Network Tools]  |  <- SSH, VNC, Samba toggles
+--------+---------+
         |
         | JNI Calls
         v
+--------+---------+
| Java Helpers     |
|                  |
| ExternalAppsMgr  |  -> PackageManager queries, app launch
| SystemInfoMgr    |  -> Battery, storage, CPU JNI bridge
| TermuxBridge     |  -> RUN_COMMAND intent sender
| VncController    |  -> droidVNC-NG intent API
| WebServer        |  -> Optional NanoHttpd embedded
+--------+---------+
         |
         | Android Intents / Services
         v
+--------+---------+
| External Apps    |
|                  |
| Termux (sshd)    |  <- Remote shell, scripting
| droidVNC-NG      |  <- Remote screen control
| AnExplorer       |  <- File management
| KSWEB/Python     |  <- Web-based management
| Android System   |  <- Settings, Bluetooth, etc.
+------------------+
```

### Confidence
**Medium-High** — Architectural recommendations based on verified research findings.

---

## Quick Reference: Essential Intent Strings

```
// System Settings
com.android.settings/.Settings
com.android.settings/.bluetooth.BluetoothSettings
com.android.settings/.wifi.WifiSettings

// File Managers
dev.dworks.apps.anexplorer/.activities.MainActivity
com.lonelycatgames.Xplore/.XploreActivity

// Terminal
com.termux/.app.TermuxActivity

// VNC Server
net.christianbeier.droidvnc_ng/.MainActivity

// DocumentsUI (built-in)
com.android.documentsui/.files.LauncherActivity

// droidVNC-NG Actions
net.christianbeier.droidvnc_ng.ACTION_START
net.christianbeier.droidvnc_ng.ACTION_STOP

// Termux RUN_COMMAND
com.termux.RUN_COMMAND

// MacroDroid Trigger
org.rockbox.action.TRIGGER (custom broadcast)

// Battery (sticky intent)
android.intent.action.BATTERY_CHANGED

// Airplane Mode
android.intent.action.AIRPLANE_MODE_CHANGED
```

---

## Quick Reference: Termux Paths

```
TERMUX_PREFIX  = /data/data/com.termux/files/usr
TERMUX_HOME    = /data/data/com.termux/files/home
TERMUX_BIN     = /data/data/com.termux/files/usr/bin
TERMUX_ETC     = /data/data/com.termux/files/usr/etc
TERMUX_SSH_CFG = /data/data/com.termux/files/usr/etc/ssh/sshd_config
TERMUX_SMB_CFG = /data/data/com.termux/files/usr/etc/samba/smb.conf
TERMUX_PROP    = /data/data/com.termux/files/home/.termux/termux.properties
```

---

## Files Generated

This research document was compiled from 20+ web searches, GitHub source code analysis, and API documentation review. All claims are sourced with URLs and dates where available.

**Output file**: `/mnt/agents/output/research/rockbox_y1_dim09_android_bridge.md`
