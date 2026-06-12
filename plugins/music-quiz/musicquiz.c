/*
 * Music Quiz - Rockbox Y1 Plugin
 *
 * Game concept (from masterplan section 4.3):
 * - Pick random track from Rockbox database
 * - Play 10-30 second clip
 * - Present 4 artist/title options
 * - Wheel to select answer, center to confirm
 * - Score streaks, difficulty levels
 *
 * API calls:
 *   - rb->tagcache_get_random() for track selection
 *   - rb->audio_play() for clip playback
 *   - rb->tagcache_get_artist(), rb->tagcache_get_title() for options
 */

#include "plugin.h"
#include <string.h>
#include <stdlib.h>
#include <time.h>

static const struct plugin_api *rb;

/* Screen dimensions (Y1: 480x360) */
#define SCREEN_WIDTH  480
#define SCREEN_HEIGHT 360

/* Game constants */
#define MAX_OPTIONS       4
#define CLIP_DURATION_MIN 10   /* seconds */
#define CLIP_DURATION_MAX 30   /* seconds */
#define MAX_QUESTIONS     10
#define MAX_STREAK        10

/* Difficulty levels */
enum difficulty {
    DIFF_EASY,      /* 4 options, 30s clip, artist only */
    DIFF_MEDIUM,    /* 4 options, 20s clip, artist + title */
    DIFF_HARD,      /* 4 options, 10s clip, title only */
    DIFF_EXPERT     /* 6 options, 5s clip, title + year */
};

/* Game states */
enum quiz_state {
    STATE_MENU,
    STATE_PLAYING,
    STATE_CLIP_PLAYING,
    STATE_ANSWERING,
    STATE_SHOW_RESULT,
    STATE_GAME_OVER,
    STATE_HIGH_SCORES
};

/* Question structure */
struct question {
    char correct_path[MAX_PATH];       /* Path to correct track */
    char correct_artist[128];
    char correct_title[128];
    char correct_album[128];
    char options[MAX_OPTIONS][128];      /* Answer options */
    int correct_index;                  /* Index of correct answer */
    int clip_start_ms;                  /* Start position of clip */
    int clip_duration_ms;               /* Duration of clip */
};

/* Game context */
static struct quiz_ctx {
    enum quiz_state state;
    enum difficulty difficulty;
    struct question questions[MAX_QUESTIONS];
    int current_question;
    int total_questions;
    int score;
    int streak;
    int best_streak;
    int selected_option;    /* Wheel-selected answer */
    int answered;           /* Whether current question was answered */
    int correct;            /* Whether answer was correct */
    int clip_start_tick;    /* When clip started playing */
    int high_score[4];      /* Per-difficulty high scores */
} quiz;

/* Forward declarations */
static void render_menu(void);
static void render_playing(void);
static void render_answering(void);
static void render_result(void);
static void render_game_over(void);
static void render_high_scores(void);
static int generate_question(int idx);
static void play_clip(int idx);
static void stop_clip(void);
static int handle_menu_input(void);
static int handle_quiz_input(void);
static int calculate_score(void);

/* ==================== MENU ==================== */

static const char *menu_items[] = {
    "Play - Easy",
    "Play - Medium",
    "Play - Hard",
    "Play - Expert",
    "High Scores",
    "How to Play",
    "Quit"
};
#define MENU_COUNT (sizeof(menu_items) / sizeof(menu_items[0]))

static const char *difficulty_names[] = {
    "Easy", "Medium", "Hard", "Expert"
};

static void render_menu(void)
{
    rb->lcd_clear_display();

    /* Title */
    rb->lcd_set_foreground(LCD_WHITE);
    rb->lcd_putsxyf(160, 20, "MUSIC QUIZ");
    rb->lcd_putsxyf(140, 40, "Test Your Knowledge");

    /* Decorative note symbol */
    rb->lcd_set_foreground(LCD_RGBPACK(200, 200, 200));
    rb->lcd_putsxyf(40, 80, "♪");
    rb->lcd_putsxyf(420, 80, "♫");

    /* Menu items */
    static int menu_selection = 0;
    int y_start = 100;
    for (int i = 0; i < (int)MENU_COUNT; i++) {
        int y = y_start + i * 28;
        if (i == menu_selection) {
            rb->lcd_set_foreground(LCD_RGBPACK(255, 255, 0));
            rb->lcd_putsxyf(120, y, "> %s", menu_items[i]);
        } else {
            rb->lcd_set_foreground(LCD_WHITE);
            rb->lcd_putsxyf(130, y, "  %s", menu_items[i]);
        }
    }

    /* Controls hint */
    rb->lcd_set_foreground(LCD_RGBPACK(128, 128, 128));
    rb->lcd_putsxyf(20, SCREEN_HEIGHT - 30, "Wheel: Navigate | Center: Select | Menu: Back");

    rb->lcd_update();

    /* Handle input */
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
            case 0: quiz.difficulty = DIFF_EASY; break;
            case 1: quiz.difficulty = DIFF_MEDIUM; break;
            case 2: quiz.difficulty = DIFF_HARD; break;
            case 3: quiz.difficulty = DIFF_EXPERT; break;
            case 4:
                quiz.state = STATE_HIGH_SCORES;
                return;
            case 5:
                rb->splash(HZ * 3, "Listen to the clip. Wheel to select answer. Center to confirm. Faster = more points!");
                return;
            case 6:
                quiz.state = STATE_GAME_OVER;
                return;
        }
        /* Start new game */
        quiz.score = 0;
        quiz.streak = 0;
        quiz.best_streak = 0;
        quiz.current_question = 0;
        quiz.total_questions = MAX_QUESTIONS;
        quiz.state = STATE_PLAYING;

        /* TODO: Generate all questions */
        /* for (int i = 0; i < MAX_QUESTIONS; i++) { */
        /*     generate_question(i); */
        /* } */
    }
}

/* ==================== QUESTION GENERATION ==================== */

static int generate_question(int idx)
{
    /* TODO: Select random track from Rockbox database
     * 1. Use rb->tagcache_get_random() or iterate database
     * 2. Pick 3 other random tracks for wrong answers
     * 3. Randomize option order
     * 4. Set clip start position (avoid very start/end)
     * 5. Set clip duration based on difficulty
     */

    struct question *q = &quiz.questions[idx];
    memset(q, 0, sizeof(*q));

    /* TODO: Get random track from tagcache */
    /* rb->tagcache_get_random(q->correct_path, sizeof(q->correct_path)); */

    /* TODO: Read metadata */
    /* rb->tagcache_get_artist(q->correct_path, q->correct_artist, sizeof(q->correct_artist)); */
    /* rb->tagcache_get_title(q->correct_path, q->correct_title, sizeof(q->correct_title)); */

    /* TODO: Generate wrong options from other tracks */
    /* for (int i = 0; i < MAX_OPTIONS - 1; i++) { */
    /*     char wrong_path[MAX_PATH]; */
    /*     rb->tagcache_get_random(wrong_path, sizeof(wrong_path)); */
    /*     /\* Extract artist or title based on difficulty *\/ */
    /* } */

    /* TODO: Randomize correct answer position */
    q->correct_index = rand() % MAX_OPTIONS;

    /* TODO: Set clip parameters based on difficulty */
    switch (quiz.difficulty) {
        case DIFF_EASY:
            q->clip_duration_ms = 30000;
            break;
        case DIFF_MEDIUM:
            q->clip_duration_ms = 20000;
            break;
        case DIFF_HARD:
            q->clip_duration_ms = 10000;
            break;
        case DIFF_EXPERT:
            q->clip_duration_ms = 5000;
            break;
    }

    /* TODO: Pick random start position (skip first/last 10% of track) */
    /* q->clip_start_ms = random_position; */

    return 0;
}

/* ==================== AUDIO ==================== */

static void play_clip(int idx)
{
    struct question *q = &quiz.questions[idx];

    /* TODO: Play audio clip
     * 1. rb->audio_play(q->correct_path)
     * 2. rb->audio_ff_rewind(q->clip_start_ms) or seek to position
     * 3. Set timer to stop after q->clip_duration_ms
     */

    quiz.clip_start_tick = *rb->current_tick;

    /* TODO: Handle case where track is shorter than clip duration */
    /* TODO: Handle case where track is currently playing (queue?) */
}

static void stop_clip(void)
{
    /* TODO: rb->audio_stop() or rb->audio_pause() */
    /* TODO: Resume previous playback if applicable */
}

/* ==================== GAMEPLAY SCREENS ==================== */

static void render_playing(void)
{
    rb->lcd_clear_display();

    /* Header */
    rb->lcd_set_foreground(LCD_WHITE);
    rb->lcd_putsxyf(10, 5, "Question %d/%d", quiz.current_question + 1, quiz.total_questions);
    rb->lcd_putsxyf(SCREEN_WIDTH - 100, 5, "Score: %d", quiz.score);

    /* Streak indicator */
    if (quiz.streak > 2) {
        rb->lcd_set_foreground(LCD_RGBPACK(255, 200, 0));
        rb->lcd_putsxyf(SCREEN_CENTER_X - 40, 25, "STREAK x%d!", quiz.streak);
    }

    /* Playing indicator */
    rb->lcd_set_foreground(LCD_RGBPACK(0, 255, 128));
    rb->lcd_putsxyf(SCREEN_CENTER_X - 60, 80, "♪ PLAYING ♪");

    /* Progress bar for clip */
    struct question *q = &quiz.questions[quiz.current_question];
    int elapsed = (*rb->current_tick - quiz.clip_start_tick) * 1000 / HZ;
    int progress = (elapsed * 100) / q->clip_duration_ms;
    if (progress > 100) progress = 100;

    rb->lcd_set_foreground(LCD_RGBPACK(64, 64, 64));
    rb->lcd_fillrect(60, 120, 360, 12);
    rb->lcd_set_foreground(LCD_RGBPACK(0, 200, 255));
    rb->lcd_fillrect(60, 120, (360 * progress) / 100, 12);

    /* Instructions */
    rb->lcd_set_foreground(LCD_RGBPACK(128, 128, 128));
    rb->lcd_putsxyf(100, 160, "Listen to the clip...");
    rb->lcd_putsxyf(80, 180, "Press CENTER when ready to answer");

    rb->lcd_update();

    /* Check if clip finished */
    if (elapsed >= q->clip_duration_ms) {
        stop_clip();
        quiz.state = STATE_ANSWERING;
        quiz.selected_option = 0;
    }

    /* Check for early answer */
    int btn = rb->button_get(false);
    if (btn & BUTTON_CENTER) {
        stop_clip();
        quiz.state = STATE_ANSWERING;
        quiz.selected_option = 0;
        rb->sleep(HZ / 5);
    }
}

static void render_answering(void)
{
    rb->lcd_clear_display();

    /* Header */
    rb->lcd_set_foreground(LCD_WHITE);
    rb->lcd_putsxyf(10, 5, "Question %d/%d", quiz.current_question + 1, quiz.total_questions);
    rb->lcd_putsxyf(SCREEN_WIDTH - 100, 5, "Score: %d", quiz.score);

    /* Question prompt */
    rb->lcd_set_foreground(LCD_RGBPACK(200, 200, 255));
    switch (quiz.difficulty) {
        case DIFF_EASY:
            rb->lcd_putsxyf(120, 40, "Who is the ARTIST?");
            break;
        case DIFF_MEDIUM:
            rb->lcd_putsxyf(100, 40, "Artist and Title?");
            break;
        case DIFF_HARD:
            rb->lcd_putsxyf(120, 40, "What is the TITLE?");
            break;
        case DIFF_EXPERT:
            rb->lcd_putsxyf(110, 40, "Title and Year?");
            break;
    }

    /* Answer options */
    struct question *q = &quiz.questions[quiz.current_question];
    int y_start = 80;
    for (int i = 0; i < MAX_OPTIONS; i++) {
        int y = y_start + i * 50;

        if (i == quiz.selected_option) {
            /* Selected option highlight */
            rb->lcd_set_foreground(LCD_RGBPACK(255, 255, 0));
            rb->lcd_fillrect(50, y - 2, 380, 30);
            rb->lcd_set_foreground(LCD_BLACK);
        } else {
            rb->lcd_set_foreground(LCD_WHITE);
        }

        rb->lcd_putsxyf(70, y, "%c. %s", 'A' + i, q->options[i]);
    }

    /* Controls hint */
    rb->lcd_set_foreground(LCD_RGBPACK(128, 128, 128));
    rb->lcd_putsxyf(20, SCREEN_HEIGHT - 30, "Wheel: Select | Center: Confirm");

    rb->lcd_update();

    /* Handle input */
    int btn = rb->button_get(false);
    if (btn & BUTTON_SCROLL_FWD) {
        quiz.selected_option = (quiz.selected_option + 1) % MAX_OPTIONS;
        rb->sleep(HZ / 10);
    }
    if (btn & BUTTON_SCROLL_BACK) {
        quiz.selected_option = (quiz.selected_option + MAX_OPTIONS - 1) % MAX_OPTIONS;
        rb->sleep(HZ / 10);
    }
    if (btn & BUTTON_CENTER) {
        /* Confirm answer */
        quiz.answered = true;
        quiz.correct = (quiz.selected_option == q->correct_index);

        if (quiz.correct) {
            quiz.streak++;
            if (quiz.streak > quiz.best_streak) {
                quiz.best_streak = quiz.streak;
            }
            /* Score based on speed and streak */
            quiz.score += calculate_score();
        } else {
            quiz.streak = 0;
        }

        quiz.state = STATE_SHOW_RESULT;
        rb->sleep(HZ / 5);
    }
}

static void render_result(void)
{
    rb->lcd_clear_display();

    /* Result header */
    if (quiz.correct) {
        rb->lcd_set_foreground(LCD_RGBPACK(0, 255, 128));
        rb->lcd_putsxyf(SCREEN_CENTER_X - 60, 60, "CORRECT!");
    } else {
        rb->lcd_set_foreground(LCD_RGBPACK(255, 80, 80));
        rb->lcd_putsxyf(SCREEN_CENTER_X - 50, 60, "WRONG!");
    }

    /* Show correct answer */
    struct question *q = &quiz.questions[quiz.current_question];
    rb->lcd_set_foreground(LCD_WHITE);
    rb->lcd_putsxyf(60, 100, "Answer: %s", q->options[q->correct_index]);

    /* Score info */
    rb->lcd_putsxyf(60, 140, "Score: %d", quiz.score);
    if (quiz.streak > 1) {
        rb->lcd_set_foreground(LCD_RGBPACK(255, 200, 0));
        rb->lcd_putsxyf(60, 165, "Streak: x%d", quiz.streak);
    }

    /* Continue prompt */
    rb->lcd_set_foreground(LCD_RGBPACK(128, 128, 128));
    rb->lcd_putsxyf(100, 220, "Press CENTER to continue");

    rb->lcd_update();

    /* Wait for input */
    int btn = rb->button_get(true);
    if (btn & BUTTON_CENTER) {
        quiz.current_question++;
        if (quiz.current_question >= quiz.total_questions) {
            quiz.state = STATE_GAME_OVER;
        } else {
            quiz.state = STATE_PLAYING;
            /* TODO: play_clip(quiz.current_question); */
        }
        rb->sleep(HZ / 5);
    }
}

static int calculate_score(void)
{
    /* Base score + streak bonus + speed bonus */
    int base = 100;
    int streak_bonus = (quiz.streak - 1) * 50;
    int speed_bonus = 0;  /* TODO: Calculate based on answer speed */

    /* Difficulty multiplier */
    int multiplier = 1;
    switch (quiz.difficulty) {
        case DIFF_EASY:   multiplier = 1; break;
        case DIFF_MEDIUM: multiplier = 2; break;
        case DIFF_HARD:   multiplier = 3; break;
        case DIFF_EXPERT: multiplier = 5; break;
    }

    return (base + streak_bonus + speed_bonus) * multiplier;
}

/* ==================== GAME OVER & HIGH SCORES ==================== */

static void render_game_over(void)
{
    rb->lcd_clear_display();

    rb->lcd_set_foreground(LCD_WHITE);
    rb->lcd_putsxyf(SCREEN_CENTER_X - 60, 40, "GAME OVER");

    /* Final score */
    rb->lcd_set_foreground(LCD_RGBPACK(0, 255, 128));
    rb->lcd_putsxyf(SCREEN_CENTER_X - 70, 80, "Final Score: %d", quiz.score);

    /* Stats */
    rb->lcd_set_foreground(LCD_WHITE);
    rb->lcd_putsxyf(100, 120, "Correct: %d/%d", quiz.score / 100, quiz.total_questions);  /* Approximate */
    rb->lcd_putsxyf(100, 145, "Best Streak: x%d", quiz.best_streak);
    rb->lcd_putsxyf(100, 170, "Difficulty: %s", difficulty_names[quiz.difficulty]);

    /* High score check */
    if (quiz.score > quiz.high_score[quiz.difficulty]) {
        quiz.high_score[quiz.difficulty] = quiz.score;
        rb->lcd_set_foreground(LCD_RGBPACK(255, 255, 0));
        rb->lcd_putsxyf(SCREEN_CENTER_X - 80, 210, "NEW HIGH SCORE!");

        /* TODO: Save high scores to config file */
        /* rb->configfile_save("/.rockbox/musicquiz.cfg", ...); */
    }

    /* Menu options */
    rb->lcd_set_foreground(LCD_RGBPACK(128, 128, 128));
    rb->lcd_putsxyf(80, 260, "Center: Play Again | Menu: Main Menu");

    rb->lcd_update();

    int btn = rb->button_get(true);
    if (btn & BUTTON_CENTER) {
        /* Restart with same difficulty */
        quiz.score = 0;
        quiz.streak = 0;
        quiz.best_streak = 0;
        quiz.current_question = 0;
        quiz.state = STATE_PLAYING;
        /* TODO: Regenerate questions */
        rb->sleep(HZ / 5);
    }
    if (btn & BUTTON_MENU) {
        quiz.state = STATE_MENU;
        rb->sleep(HZ / 5);
    }
}

static void render_high_scores(void)
{
    rb->lcd_clear_display();

    rb->lcd_set_foreground(LCD_WHITE);
    rb->lcd_putsxyf(SCREEN_CENTER_X - 60, 20, "HIGH SCORES");

    for (int i = 0; i < 4; i++) {
        int y = 60 + i * 40;
        rb->lcd_set_foreground(LCD_WHITE);
        rb->lcd_putsxyf(100, y, "%s:", difficulty_names[i]);

        if (quiz.high_score[i] > 0) {
            rb->lcd_set_foreground(LCD_RGBPACK(0, 255, 128));
            rb->lcd_putsxyf(250, y, "%d", quiz.high_score[i]);
        } else {
            rb->lcd_set_foreground(LCD_RGBPACK(128, 128, 128));
            rb->lcd_putsxyf(250, y, "---");
        }
    }

    rb->lcd_set_foreground(LCD_RGBPACK(128, 128, 128));
    rb->lcd_putsxyf(100, 260, "Press MENU to return");

    rb->lcd_update();

    int btn = rb->button_get(true);
    if (btn & BUTTON_MENU) {
        quiz.state = STATE_MENU;
        rb->sleep(HZ / 5);
    }
}

/* ==================== MAIN ENTRY ==================== */

enum plugin_status plugin_start(const void *param)
{
    rb = param;

    /* Seed random number generator */
    /* TODO: Use a better entropy source if available */
    srand(*rb->current_tick);

    /* Load high scores from config */
    /* TODO: rb->configfile_load("/.rockbox/musicquiz.cfg", ...); */
    memset(quiz.high_score, 0, sizeof(quiz.high_score));

    quiz.state = STATE_MENU;

    /* Main game loop */
    while (quiz.state != STATE_GAME_OVER || quiz.state == STATE_MENU) {
        switch (quiz.state) {
            case STATE_MENU:
                render_menu();
                break;
            case STATE_PLAYING:
                render_playing();
                rb->sleep(HZ / 10);
                break;
            case STATE_ANSWERING:
                render_answering();
                rb->sleep(HZ / 10);
                break;
            case STATE_SHOW_RESULT:
                render_result();
                break;
            case STATE_HIGH_SCORES:
                render_high_scores();
                break;
            default:
                break;
        }
    }

    /* Save high scores */
    /* TODO: rb->configfile_save("/.rockbox/musicquiz.cfg", ...); */

    return PLUGIN_OK;
}
