/*
 * Vortex Revival - Circular Breakout for Rockbox Y1
 *
 * Game concept (from masterplan section 4.3):
 * - Wheel rotation controls paddle position around a central circle
 * - Ball bounces off paddle toward center bricks
 * - 8 sectors, each mapped to wheel position
 * - Haptic tick when paddle crosses sector boundary
 * - Progressive levels with more bricks, faster ball
 *
 * Controls:
 *   - Wheel: Rotate paddle around circle
 *   - Center: Launch ball / use power-up
 *   - Menu: Pause
 */

#include "plugin.h"
#include <string.h>
#include <stdlib.h>
#include <math.h>

static const struct plugin_api *rb;

/* Screen dimensions (Y1: 480x360) */
#define SCREEN_WIDTH  480
#define SCREEN_HEIGHT 360
#define SCREEN_CENTER_X (SCREEN_WIDTH / 2)
#define SCREEN_CENTER_Y (SCREEN_HEIGHT / 2)

/* Game circle parameters */
#define CIRCLE_RADIUS      140  /* Radius of the brick circle */
#define PADDLE_RADIUS      155  /* Radius where paddle sits */
#define PADDLE_WIDTH       40   /* Arc length of paddle in degrees */
#define BALL_RADIUS        4    /* Ball size in pixels */
#define NUM_SECTORS        8    /* Number of wheel sectors */

/* Brick layout */
#define MAX_BRICKS         64
#define BRICK_ARC          15  /* Degrees per brick */

/* Game states */
enum game_state {
    STATE_MENU,
    STATE_PLAYING,
    STATE_PAUSED,
    STATE_GAME_OVER,
    STATE_LEVEL_COMPLETE
};

/* Brick structure */
struct brick {
    int angle;          /* Center angle in degrees (0-360) */
    int radius;         /* Distance from center */
    bool active;        /* Still exists? */
    int color;          /* LCD color value */
    int hits;           /* Hits remaining (for tougher bricks) */
};

/* Ball structure */
struct ball {
    float x, y;         /* Position */
    float dx, dy;       /* Velocity */
    bool active;        /* In play? */
    float speed;        /* Current speed */
};

/* Paddle structure */
struct paddle {
    int angle;          /* Center angle in degrees */
    int width;          /* Arc width in degrees */
};

/* Game context */
static struct game_ctx {
    enum game_state state;
    struct paddle paddle;
    struct ball ball;
    struct brick bricks[MAX_BRICKS];
    int num_bricks;
    int active_bricks;
    int level;
    int score;
    int lives;
    int high_score;
    int wheel_sector;   /* Current wheel sector (0-7) */
    bool haptic_pending;/* Trigger haptic on next frame */
} game;

/* Color palette */
#define COLOR_BG       LCD_BLACK
#define COLOR_PADDLE   LCD_WHITE
#define COLOR_BALL     LCD_WHITE
#define COLOR_BRICK_1  LCD_RGBPACK(255, 80, 80)   /* Red */
#define COLOR_BRICK_2  LCD_RGBPACK(255, 160, 80)  /* Orange */
#define COLOR_BRICK_3  LCD_RGBPACK(255, 255, 80)  /* Yellow */
#define COLOR_BRICK_4  LCD_RGBPACK(80, 255, 80)   /* Green */
#define COLOR_BRICK_5  LCD_RGBPACK(80, 80, 255)  /* Blue */

/* Forward declarations */
static void init_level(int level);
static void update_game(void);
static void render_game(void);
static void render_menu(void);
static void render_pause(void);
static void render_game_over(void);
static int handle_input(void);
static void launch_ball(void);

/* ==================== MENU ==================== */

static const char *menu_items[] = {
    "New Game",
    "High Score",
    "Help",
    "Quit"
};
#define MENU_COUNT (sizeof(menu_items) / sizeof(menu_items[0]))

static void render_menu(void)
{
    rb->lcd_clear_display();

    /* Title */
    rb->lcd_set_foreground(LCD_WHITE);
    rb->lcd_putsxyf(SCREEN_CENTER_X - 80, 30, "VORTEX REVIVAL");
    rb->lcd_putsxyf(SCREEN_CENTER_X - 60, 50, "Circular Breakout");

    /* Draw decorative circle */
    rb->lcd_drawcircle(SCREEN_CENTER_X, SCREEN_CENTER_Y - 10, 80);
    rb->lcd_drawcircle(SCREEN_CENTER_X, SCREEN_CENTER_Y - 10, 82);

    /* Menu items */
    static int menu_selection = 0;
    int y_start = 200;
    for (int i = 0; i < (int)MENU_COUNT; i++) {
        if (i == menu_selection) {
            rb->lcd_set_foreground(LCD_RGBPACK(255, 255, 0));
            rb->lcd_putsxyf(SCREEN_CENTER_X - 50, y_start + i * 25, "> %s", menu_items[i]);
        } else {
            rb->lcd_set_foreground(LCD_WHITE);
            rb->lcd_putsxyf(SCREEN_CENTER_X - 40, y_start + i * 25, "  %s", menu_items[i]);
        }
    }

    /* Controls hint */
    rb->lcd_set_foreground(LCD_RGBPACK(128, 128, 128));
    rb->lcd_putsxyf(20, SCREEN_HEIGHT - 30, "Wheel: Navigate | Center: Select");

    rb->lcd_update();

    /* Handle menu input */
    int btn = rb->button_get(false);
    if (btn & BUTTON_SCROLL_FWD) {
        menu_selection = (menu_selection + 1) % MENU_COUNT;
        rb->sleep(HZ / 10);
    }
    if (btn & BUTTON_SCROLL_BACK) {
        menu_selection = (menu_selection + MENU_COUNT - 1) % MENU_COUNT;
        rb->sleep(HZ / 10);
    }
    if (btn & BUTTON_CENTER) {
        rb->sleep(HZ / 5);
        switch (menu_selection) {
            case 0: /* New Game */
                game.score = 0;
                game.lives = 3;
                game.level = 1;
                init_level(1);
                game.state = STATE_PLAYING;
                break;
            case 1: /* High Score */
                rb->splashf(HZ * 2, "High Score: %d", game.high_score);
                break;
            case 2: /* Help */
                rb->splash(HZ * 3, "Wheel: Move paddle | Center: Launch/Use power-up | Menu: Pause");
                break;
            case 3: /* Quit */
                game.state = STATE_GAME_OVER;
                break;
        }
    }
}

/* ==================== LEVEL INIT ==================== */

static void init_level(int level)
{
    memset(&game, 0, sizeof(game));
    game.state = STATE_PLAYING;
    game.level = level;
    game.lives = 3;
    game.paddle.angle = 0;
    game.paddle.width = PADDLE_WIDTH;
    game.ball.active = false;
    game.wheel_sector = 0;

    /* TODO: Generate brick layout based on level
     * - Level 1: Single ring of 16 bricks, all 1-hit
     * - Level 2+: Multiple rings, tougher bricks
     * - Higher levels: Faster ball, narrower paddle
     */

    /* Stub: Create a single ring of bricks */
    game.num_bricks = 16;
    game.active_bricks = 16;
    for (int i = 0; i < game.num_bricks; i++) {
        game.bricks[i].angle = i * (360 / game.num_bricks);
        game.bricks[i].radius = CIRCLE_RADIUS;
        game.bricks[i].active = true;
        game.bricks[i].hits = 1;
        /* Color by ring position */
        switch (i % 5) {
            case 0: game.bricks[i].color = COLOR_BRICK_1; break;
            case 1: game.bricks[i].color = COLOR_BRICK_2; break;
            case 2: game.bricks[i].color = COLOR_BRICK_3; break;
            case 3: game.bricks[i].color = COLOR_BRICK_4; break;
            case 4: game.bricks[i].color = COLOR_BRICK_5; break;
        }
    }

    /* TODO: Add inner rings for higher levels */
    /* TODO: Add special bricks (power-ups, indestructible) */
}

/* ==================== INPUT ==================== */

static int handle_input(void)
{
    int btn = rb->button_get(false);
    int new_sector = game.wheel_sector;

    /* Wheel → sector mapping (8 sectors around circle) */
    if (btn & BUTTON_SCROLL_FWD) {
        new_sector = (new_sector + 1) % NUM_SECTORS;
    }
    if (btn & BUTTON_SCROLL_BACK) {
        new_sector = (new_sector + NUM_SECTORS - 1) % NUM_SECTORS;
    }

    /* Haptic feedback on sector change */
    if (new_sector != game.wheel_sector) {
        game.haptic_pending = true;
        game.wheel_sector = new_sector;
        /* Map sector to paddle angle */
        game.paddle.angle = game.wheel_sector * (360 / NUM_SECTORS);
    }

    /* Center button: launch ball or use power-up */
    if (btn & BUTTON_CENTER) {
        if (!game.ball.active) {
            launch_ball();
        }
        /* TODO: Power-up activation when available */
    }

    /* Menu button: pause */
    if (btn & BUTTON_MENU) {
        game.state = STATE_PAUSED;
    }

    return btn;
}

/* ==================== BALL LOGIC ==================== */

static void launch_ball(void)
{
    /* TODO: Launch ball from paddle position toward center */
    /* - Calculate launch angle based on paddle position */
    /* - Set initial velocity toward center bricks */
    /* - Add slight randomization for variety */

    game.ball.active = true;
    game.ball.x = SCREEN_CENTER_X + PADDLE_RADIUS * cos(game.paddle.angle * M_PI / 180);
    game.ball.y = SCREEN_CENTER_Y + PADDLE_RADIUS * sin(game.paddle.angle * M_PI / 180);
    game.ball.speed = 2.0f + (game.level * 0.3f);  /* Speed increases with level */

    /* Launch toward center */
    float angle_rad = (game.paddle.angle + 180) * M_PI / 180;
    game.ball.dx = game.ball.speed * cos(angle_rad);
    game.ball.dy = game.ball.speed * sin(angle_rad);
}

/* TODO: Ball physics
 * - Bounce off paddle (angle depends on hit position)
 * - Bounce off bricks (destroy brick, reverse direction)
 * - Bounce off inner/outer walls
 * - Ball lost when it goes outside outer wall
 */

/* TODO: Collision detection
 * - Point-in-arc for paddle collision
 * - Distance + angle for brick collision
 * - Circle bounds for wall collision
 */

/* ==================== UPDATE ==================== */

static void update_game(void)
{
    if (!game.ball.active) {
        return;
    }

    /* TODO: Update ball position */
    /* game.ball.x += game.ball.dx; */
    /* game.ball.y += game.ball.dy; */

    /* TODO: Check collisions */
    /* - Paddle collision: bounce with angle reflection */
    /* - Brick collision: destroy brick, add score */
    /* - Wall collision: bounce or lose ball */

    /* TODO: Check win/lose conditions */
    /* - All bricks destroyed: level complete */
    /* - Ball lost (outside circle): lose life, relaunch */
    /* - Lives = 0: game over */

    /* TODO: Haptic feedback */
    /* if (game.haptic_pending) { */
    /*     android_haptic_tick(HAPTIC_TICK_GAME); */
    /*     game.haptic_pending = false; */
    /* } */
}

/* ==================== RENDERING ==================== */

static void render_game(void)
{
    rb->lcd_clear_display();

    /* Draw outer boundary circle */
    rb->lcd_set_foreground(LCD_RGBPACK(64, 64, 64));
    rb->lcd_drawcircle(SCREEN_CENTER_X, SCREEN_CENTER_Y, CIRCLE_RADIUS + 20);

    /* Draw bricks */
    for (int i = 0; i < game.num_bricks; i++) {
        if (!game.bricks[i].active) continue;

        /* TODO: Draw brick as arc segment */
        /* - Calculate arc endpoints from angle and BRICK_ARC */
        /* - Fill arc at brick's radius */
        /* - Use brick's color */

        /* Stub: Draw small circle at brick position */
        float angle_rad = game.bricks[i].angle * M_PI / 180;
        int bx = SCREEN_CENTER_X + game.bricks[i].radius * cos(angle_rad);
        int by = SCREEN_CENTER_Y + game.bricks[i].radius * sin(angle_rad);
        rb->lcd_set_foreground(game.bricks[i].color);
        rb->lcd_fillrect(bx - 6, by - 4, 12, 8);
    }

    /* Draw paddle */
    /* TODO: Draw paddle as arc at PADDLE_RADIUS */
    /* - Center at paddle.angle, width = paddle.width */
    /* - Fill arc with COLOR_PADDLE */
    /* Stub: Draw line segment */
    float pa_rad = game.paddle.angle * M_PI / 180;
    int px1 = SCREEN_CENTER_X + (PADDLE_RADIUS - 10) * cos(pa_rad - 0.2);
    int py1 = SCREEN_CENTER_Y + (PADDLE_RADIUS - 10) * sin(pa_rad - 0.2);
    int px2 = SCREEN_CENTER_X + (PADDLE_RADIUS + 10) * cos(pa_rad + 0.2);
    int py2 = SCREEN_CENTER_Y + (PADDLE_RADIUS + 10) * sin(pa_rad + 0.2);
    rb->lcd_set_foreground(COLOR_PADDLE);
    rb->lcd_drawline(px1, py1, px2, py2);

    /* Draw ball */
    if (game.ball.active) {
        rb->lcd_set_foreground(COLOR_BALL);
        rb->lcd_fillrect((int)game.ball.x - BALL_RADIUS,
                         (int)game.ball.y - BALL_RADIUS,
                         BALL_RADIUS * 2, BALL_RADIUS * 2);
    }

    /* HUD */
    rb->lcd_set_foreground(LCD_WHITE);
    rb->lcd_putsxyf(10, 5, "Score: %d", game.score);
    rb->lcd_putsxyf(SCREEN_WIDTH - 80, 5, "Level: %d", game.level);
    rb->lcd_putsxyf(SCREEN_CENTER_X - 20, 5, "Lives: %d", game.lives);

    rb->lcd_update();
}

static void render_pause(void)
{
    rb->lcd_clear_display();
    render_game();  /* Draw game behind pause overlay */

    /* Pause overlay */
    rb->lcd_set_foreground(LCD_RGBPACK(0, 0, 0));
    rb->lcd_fillrect(SCREEN_CENTER_X - 100, SCREEN_CENTER_Y - 40, 200, 80);
    rb->lcd_set_foreground(LCD_WHITE);
    rb->lcd_drawrect(SCREEN_CENTER_X - 100, SCREEN_CENTER_Y - 40, 200, 80);
    rb->lcd_putsxyf(SCREEN_CENTER_X - 40, SCREEN_CENTER_Y - 15, "PAUSED");
    rb->lcd_putsxyf(SCREEN_CENTER_X - 70, SCREEN_CENTER_Y + 5, "Menu: Resume");

    rb->lcd_update();

    /* Wait for menu button to resume */
    int btn = rb->button_get(true);
    if (btn & BUTTON_MENU) {
        game.state = STATE_PLAYING;
    }
}

static void render_game_over(void)
{
    rb->lcd_clear_display();

    rb->lcd_set_foreground(LCD_RGBPACK(255, 80, 80));
    rb->lcd_putsxyf(SCREEN_CENTER_X - 70, SCREEN_CENTER_Y - 40, "GAME OVER");

    rb->lcd_set_foreground(LCD_WHITE);
    rb->lcd_putsxyf(SCREEN_CENTER_X - 60, SCREEN_CENTER_Y - 10, "Score: %d", game.score);
    if (game.score > game.high_score) {
        game.high_score = game.score;
        rb->lcd_putsxyf(SCREEN_CENTER_X - 70, SCREEN_CENTER_Y + 10, "NEW HIGH SCORE!");
    } else {
        rb->lcd_putsxyf(SCREEN_CENTER_X - 70, SCREEN_CENTER_Y + 10, "Best: %d", game.high_score);
    }

    rb->lcd_putsxyf(SCREEN_CENTER_X - 80, SCREEN_CENTER_Y + 40, "Center: Main Menu");

    rb->lcd_update();

    int btn = rb->button_get(true);
    if (btn & BUTTON_CENTER) {
        game.state = STATE_MENU;
    }
}

/* ==================== MAIN ENTRY ==================== */

enum plugin_status plugin_start(const void *param)
{
    rb = param;

    /* Load high score from config */
    /* TODO: rb->configfile_load("/.rockbox/vortex.cfg", ...); */
    game.high_score = 0;

    game.state = STATE_MENU;

    /* Main game loop */
    while (game.state != STATE_GAME_OVER) {
        switch (game.state) {
            case STATE_MENU:
                render_menu();
                break;
            case STATE_PLAYING:
                handle_input();
                update_game();
                render_game();
                rb->sleep(HZ / 30);  /* ~30 FPS */
                break;
            case STATE_PAUSED:
                render_pause();
                break;
            case STATE_LEVEL_COMPLETE:
                /* TODO: Show level complete screen, advance to next level */
                rb->splashf(HZ * 2, "Level %d Complete!", game.level);
                game.level++;
                init_level(game.level);
                game.state = STATE_PLAYING;
                break;
            default:
                break;
        }
    }

    /* Save high score */
    /* TODO: rb->configfile_save("/.rockbox/vortex.cfg", ...); */

    return PLUGIN_OK;
}
