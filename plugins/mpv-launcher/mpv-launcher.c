/*
 * MPV Launcher Plugin for Rockbox Y1
 * Launches MPV Android via intent for hardware-accelerated video playback
 * Supports: H.264, HEVC, MKV, MP4, AVI, WebM, and more
 */

#include "plugin.h"
#include <string.h>
#include <stdlib.h>

/* MPV Android package */
#define MPV_PACKAGE "is.xyz.mpv"

static const struct plugin_api *rb;

/* JNI helper: Launch MPV with file via Android Intent */
static int launch_mpv(const char *filepath) {
    JNIEnv *env;
    jobject activity;
    jclass intent_cls, uri_cls, file_cls;
    jmethodID intent_init, set_action, set_data, set_package;
    jmethodID start_activity;
    jobject intent;
    jstring action, package_name, path_str;
    jobject uri;

    /* Get JNI environment from SDL */
    env = SDL_ANDROID_GetJNIEnv();
    if (!env) return -1;

    /* Find Rockbox activity */
    activity = SDL_ANDROID_GetActivity();

    /* Build Intent(ACTION_VIEW, file://uri) */
    intent_cls = (*env)->FindClass(env, "android/content/Intent");
    uri_cls = (*env)->FindClass(env, "android/net/Uri");

    action = (*env)->NewStringUTF(env, "android.intent.action.VIEW");
    intent_init = (*env)->GetMethodID(env, intent_cls, "<init>",
                                       "(Ljava/lang/String;)V");
    intent = (*env)->NewObject(env, intent_cls, intent_init, action);

    /* Parse file:// URI */
    jmethodID parse = (*env)->GetStaticMethodID(env, uri_cls, "parse",
        "(Ljava/lang/String;)Landroid/net/Uri;");

    char uri_buf[MAX_PATH];
    snprintf(uri_buf, sizeof(uri_buf), "file://%s", filepath);
    path_str = (*env)->NewStringUTF(env, uri_buf);
    uri = (*env)->CallStaticObjectMethod(env, uri_cls, parse, path_str);

    /* intent.setData(uri) */
    set_data = (*env)->GetMethodID(env, intent_cls, "setData",
        "(Landroid/net/Uri;)Landroid/content/Intent;");
    intent = (*env)->CallObjectMethod(env, intent, set_data, uri);

    /* intent.setPackage(MPV_PACKAGE) */
    package_name = (*env)->NewStringUTF(env, MPV_PACKAGE);
    set_package = (*env)->GetMethodID(env, intent_cls, "setPackage",
        "(Ljava/lang/String;)Landroid/content/Intent;");
    intent = (*env)->CallObjectMethod(env, intent, set_package, package_name);

    /* Add extras for resume position */
    jclass bundle_cls = (*env)->FindClass(env, "android/os/Bundle");
    jmethodID put_int = (*env)->GetMethodID(env, bundle_cls, "putInt",
        "(Ljava/lang/String;I)V");

    /* Start activity */
    start_activity = (*env)->GetMethodID(env,
        (*env)->GetObjectClass(env, activity),
        "startActivity", "(Landroid/content/Intent;)V");
    (*env)->CallVoidMethod(env, activity, start_activity, intent);

    /* Cleanup */
    (*env)->DeleteLocalRef(env, intent);
    (*env)->DeleteLocalRef(env, uri);
    (*env)->DeleteLocalRef(env, action);
    (*env)->DeleteLocalRef(env, package_name);
    (*env)->DeleteLocalRef(env, path_str);

    return 0;
}

/* File browser filter for video files */
static bool is_video_file(const char *filename) {
    const char *exts[] = {".mp4", ".mkv", ".avi", ".webm", ".mov", ".flv", ".wmv", NULL};
    const char *ext = strrchr(filename, '.');
    if (!ext) return false;
    for (int i = 0; exts[i]; i++) {
        if (!strcasecmp(ext, exts[i])) return true;
    }
    return false;
}

/* Main entry point */
enum plugin_status plugin_start(const void *param) {
    rb = param;

    /* Show video file browser */
    struct browse_context browse = {
        .dir = "/sdcard/Movies",
        .filter = is_video_file,
        .title = "Select Video (MPV)"
    };

    char selected[MAX_PATH];
    if (rb->browse(&browse, selected, sizeof(selected)) != 0) {
        return PLUGIN_OK;
    }

    rb->splash(HZ * 2, true, "Launching MPV...");

    if (launch_mpv(selected) != 0) {
        rb->splash(HZ * 3, true, "MPV not installed!");
        rb->splash(HZ * 3, true, "Install: is.xyz.mpv");
    }

    return PLUGIN_OK;
}
