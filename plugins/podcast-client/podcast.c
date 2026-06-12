/*
 * Podcast Client Plugin for Rockbox Y1
 * OTA Podcast Client - Phase 4 Connected Features
 *
 * Architecture:
 *   - WiFi Control (shell)
 *   - HTTP Download (libcurl)
 *   - RSS Parser (custom)
 *   - Config persistence (disk)
 */

#include "plugin.h"
#include <string.h>
#include <stdlib.h>

static const struct plugin_api *rb;

/* ------------------------------------------------------------------ */
/* Subscription management                                              */
/* ------------------------------------------------------------------ */

#define MAX_SUBSCRIPTIONS 32
#define MAX_FEED_URL_LEN  512
#define MAX_TITLE_LEN     128

struct podcast_subscription {
    char title[MAX_TITLE_LEN];
    char url[MAX_FEED_URL_LEN];
    int last_checked_episode;
};

static struct podcast_subscription subs[MAX_SUBSCRIPTIONS];
static int subscription_count = 0;

/* ------------------------------------------------------------------ */
/* Empty stubs (to be implemented)                                      */
/* ------------------------------------------------------------------ */

static void ensure_wifi(void)
{
    /* TODO: Enable WiFi via Android shell command or JNI */
    (void)rb;
}

static int load_subscriptions(void)
{
    /* TODO: Load subscriptions from /.rockbox/podcast/subscriptions.cfg */
    subscription_count = 0;
    return 0;
}

static int save_subscriptions(void)
{
    /* TODO: Save subscriptions to /.rockbox/podcast/subscriptions.cfg */
    return 0;
}

static int http_get(const char *url, char *out_buf, size_t out_len)
{
    /* TODO: HTTP GET via libcurl or Android HTTP stack */
    (void)url;
    (void)out_buf;
    (void)out_len;
    return -1;
}

static int parse_rss_and_queue_downloads(struct podcast_subscription *sub,
                                          const char *rss_data)
{
    /* TODO: Parse RSS XML, extract <enclosure> URLs, queue new episodes */
    (void)sub;
    (void)rss_data;
    return 0;
}

static void process_download_queue(void)
{
    /* TODO: Download queued episodes to /sdcard/Music/Podcasts/ */
}

/* ------------------------------------------------------------------ */
/* Menu helpers                                                         */
/* ------------------------------------------------------------------ */

static int show_menu(const char *title, const char **items, int count)
{
    int selection = 0;
    int button;
    bool done = false;

    rb->lcd_clear_display();
    rb->lcd_puts(0, 0, title);
    rb->lcd_puts(0, 1, "==================");

    while (!done) {
        for (int i = 0; i < count && i < 8; i++) {
            int y = 3 + i;
            if (i == selection) {
                rb->lcd_puts(0, y, ">");
            }
            rb->lcd_puts(2, y, items[i]);
        }
        rb->lcd_update();

        button = rb->button_get(true);
        switch (button) {
            case BUTTON_SCROLL_FWD:
            case BUTTON_DOWN:
                selection = (selection + 1) % count;
                break;
            case BUTTON_SCROLL_BACK:
            case BUTTON_UP:
                selection = (selection - 1 + count) % count;
                break;
            case BUTTON_SELECT:
            case BUTTON_CENTER:
                done = true;
                break;
            case BUTTON_MENU:
                return -1;
        }
    }
    return selection;
}

/* ------------------------------------------------------------------ */
/* Core functions                                                       */
/* ------------------------------------------------------------------ */

static void browse_episodes(void)
{
    /* TODO: Show downloaded episodes list */
    rb->splash(HZ, true, "Browse: not yet implemented");
}

static void manage_subscriptions(void)
{
    /* TODO: Add/remove/edit podcast subscriptions */
    rb->splash(HZ, true, "Manage: not yet implemented");
}

static void show_settings(void)
{
    /* TODO: Configure download path, WiFi behavior, max episodes */
    rb->splash(HZ, true, "Settings: not yet implemented");
}

static void update_all_feeds(void)
{
    for (int i = 0; i < subscription_count; i++) {
        rb->splashf(0, "Fetching: %s", subs[i].title);

        char rss_data[65536];
        if (http_get(subs[i].url, rss_data, sizeof(rss_data)) == 0) {
            parse_rss_and_queue_downloads(&subs[i], rss_data);
        }
    }

    /* Process download queue */
    process_download_queue();
}

/* ------------------------------------------------------------------ */
/* Main entry point                                                     */
/* ------------------------------------------------------------------ */

static int podcast_main(void)
{
    bool running = true;

    /* Ensure WiFi is on */
    ensure_wifi();

    /* Load subscriptions from config */
    load_subscriptions();

    /* Main menu */
    while (running) {
        int selection = show_menu("Podcasts",
            (const char*[]){
                "Update All Feeds",
                "Browse Episodes",
                "Manage Subscriptions",
                "Settings"
            }, 4);

        switch (selection) {
            case 0: update_all_feeds(); break;
            case 1: browse_episodes(); break;
            case 2: manage_subscriptions(); break;
            case 3: show_settings(); break;
            default: running = false; break;
        }
    }

    save_subscriptions();
    return PLUGIN_OK;
}

enum plugin_status plugin_start(const void *param)
{
    rb = param;
    return podcast_main();
}
