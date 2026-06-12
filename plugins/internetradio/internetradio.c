/*
 * Internet Radio Plugin for Rockbox Y1
 * ICY metadata parser for SHOUTcast/Icecast streams
 *
 * Supports MP3 streaming with inline ICY metadata.
 */

#include "plugin.h"
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

static const struct plugin_api *rb;

/* ------------------------------------------------------------------ */
/* ICY metadata structure                                               */
/* ------------------------------------------------------------------ */

struct icy_metadata {
    char title[256];
    char artist[256];
    uint32_t bitrate;
    char genre[64];
};

/* ------------------------------------------------------------------ */
/* ICY metadata parser                                                  */
/* ------------------------------------------------------------------ */

/* ICY metadata is injected into the MP3 stream at interval boundaries */
int icy_parse(const uint8_t *buffer, size_t len, struct icy_metadata *meta)
{
    if (len < 1)
        return 0;

    /* Find metadata length byte */
    uint8_t metalen = buffer[0] * 16;
    if (metalen == 0)
        return 0;  /* No metadata this interval */

    if (len < (size_t)metalen + 1)
        return 0;  /* Buffer too small */

    /* Parse key='value' pairs */
    const char *data = (const char *)buffer + 1;
    if (sscanf(data, "StreamTitle='%255[^']'", meta->title) == 1) {
        /* Split "Artist - Title" format */
        char *sep = strstr(meta->title, " - ");
        if (sep) {
            *sep = '\0';
            strcpy(meta->artist, meta->title);
            strcpy(meta->title, sep + 3);
        }
        return 1;
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* Stream management stubs                                            */
/* ------------------------------------------------------------------ */

#define MAX_STATIONS 16
#define MAX_STATION_URL 512
#define MAX_STATION_NAME 128

struct radio_station {
    char name[MAX_STATION_NAME];
    char url[MAX_STATION_URL];
    char genre[64];
};

static struct radio_station stations[MAX_STATIONS];
static int station_count = 0;

static int load_stations(void)
{
    /* TODO: Load station list from /.rockbox/internetradio/stations.cfg */
    station_count = 0;
    return 0;
}

static int save_stations(void)
{
    /* TODO: Save station list to disk */
    return 0;
}

static int connect_station(const struct radio_station *station)
{
    /* TODO: Open HTTP stream, parse headers, start PCM playback */
    (void)station;
    return -1;
}

static void disconnect_station(void)
{
    /* TODO: Stop playback, close connection */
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
/* Playback UI                                                        */
/* ------------------------------------------------------------------ */

static void show_playback_screen(const struct radio_station *station,
                                  const struct icy_metadata *meta)
{
    rb->lcd_clear_display();
    rb->lcd_puts(0, 0, "Internet Radio");
    rb->lcd_puts(0, 1, "==============");

    rb->lcd_puts(0, 3, "Station:");
    rb->lcd_puts(2, 4, station->name);

    rb->lcd_puts(0, 6, "Now Playing:");
    if (meta->artist[0]) {
        rb->lcd_puts(2, 7, meta->artist);
        rb->lcd_puts(2, 8, " - ");
        rb->lcd_puts(5, 8, meta->title);
    } else if (meta->title[0]) {
        rb->lcd_puts(2, 7, meta->title);
    } else {
        rb->lcd_puts(2, 7, "(connecting...)");
    }

    rb->lcd_puts(0, 10, "[MENU] Stop  [CENTER] Info");
    rb->lcd_update();
}

/* ------------------------------------------------------------------ */
/* Station management                                                   */
/* ------------------------------------------------------------------ */

static void add_station(void)
{
    /* TODO: Input dialog for name and URL */
    rb->splash(HZ, true, "Add station: not yet implemented");
}

static void delete_station(void)
{
    /* TODO: Show list, confirm delete */
    rb->splash(HZ, true, "Delete station: not yet implemented");
}

static void play_station(int index)
{
    if (index < 0 || index >= station_count)
        return;

    struct icy_metadata current_meta = {0};

    if (connect_station(&stations[index]) != 0) {
        rb->splash(HZ * 2, true, "Failed to connect");
        return;
    }

    bool playing = true;
    while (playing) {
        show_playback_screen(&stations[index], &current_meta);

        int btn = rb->button_get(true);
        if (btn & BUTTON_MENU) {
            playing = false;
        } else if (btn & BUTTON_CENTER) {
            /* TODO: Show station info / metadata details */
        }

        /* TODO: Poll stream for new ICY metadata */
        /* TODO: Feed decoded MP3 frames to PCM buffer */
    }

    disconnect_station();
}

/* ------------------------------------------------------------------ */
/* Main entry point                                                     */
/* ------------------------------------------------------------------ */

static int internetradio_main(void)
{
    bool running = true;

    load_stations();

    while (running) {
        int selection = show_menu("Internet Radio",
            (const char*[]){
                "Play Station",
                "Add Station",
                "Delete Station",
                "Settings"
            }, 4);

        switch (selection) {
            case 0: {
                /* TODO: Show station list sub-menu */
                if (station_count > 0) {
                    play_station(0);
                } else {
                    rb->splash(HZ, true, "No stations configured");
                }
                break;
            }
            case 1: add_station(); break;
            case 2: delete_station(); break;
            case 3:
                /* TODO: Buffer size, auto-reconnect, metadata display */
                rb->splash(HZ, true, "Settings: not yet implemented");
                break;
            default: running = false; break;
        }
    }

    save_stations();
    return PLUGIN_OK;
}

enum plugin_status plugin_start(const void *param)
{
    rb = param;
    return internetradio_main();
}
