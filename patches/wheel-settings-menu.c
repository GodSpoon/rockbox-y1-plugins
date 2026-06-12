// patches/wheel-settings-menu.c
#include "plugin.h"
#include "configfile.h"

static struct wheel_settings {
    int sensitivity;      /* 1-10, default 2 */
    int fast_timeout;     /* 50-500ms, default 150 */
    int acceleration;     /* 1-5, default 3 */
    int haptic_intensity; /* 0-100, default 70 */
    bool inertial_scroll; /* true/false */
} wheel_cfg;

static struct configdata wheel_config[] = {
    {TYPE_INT, 1, 10, &wheel_cfg.sensitivity, "Wheel Sensitivity", NULL},
    {TYPE_INT, 50, 500, &wheel_cfg.fast_timeout, "Fast Off Timeout (ms)", NULL},
    {TYPE_INT, 1, 5, &wheel_cfg.acceleration, "Acceleration", NULL},
    {TYPE_INT, 0, 100, &wheel_cfg.haptic_intensity, "Haptic Intensity", NULL},
    {TYPE_BOOL, 0, 1, &wheel_cfg.inertial_scroll, "Inertial Scroll", NULL},
};

void wheel_settings_menu(void) {
    configfile_parse("/.rockbox/wheel.cfg", wheel_config, 5, 0);

    struct opt_items accel_opts[] = {
        {"Linear", -1}, {"Mild", -1}, {"Medium", -1},
        {"Strong", -1}, {"Aggressive", -1}
    };

    do_menu(NULL, "Wheel Settings", wheel_config, 5, NULL);
    configfile_save("/.rockbox/wheel.cfg", wheel_config, 5, 0);
}
