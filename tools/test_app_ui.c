/* Interface logic for the dark Интернетометр-style tester: state machine
 * (ping → download → upload → verdict), button hit-testing, touch
 * handling, scroll physics, palette sanity, and a portrait draw.
 * No runtime.h: CI compiles this with only -Isrc (no Android headers),
 * so the platform surface is stubbed right here. */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int screen_w = 1920, screen_h = 1080;
static double dt = 0.05;

int main(void);

/* Recording stubs ------------------------------------------------------- */
#define MAX_TEXT 8192
#define MAX_RRECT 1024

static char texts[MAX_TEXT][96];
static int text_n;
static uint32_t text_col[MAX_TEXT];
static float text_x[MAX_TEXT], text_y[MAX_TEXT], text_sc[MAX_TEXT];

static uint32_t rrect_col[MAX_RRECT];
static float rrect_x[MAX_RRECT], rrect_y[MAX_RRECT], rrect_w[MAX_RRECT];
static int rrect_n;
static int line_n, circle_n;

static void text_scaled_color(const char *s, float x, float y, uint32_t c, float sc) {
    if (text_n < MAX_TEXT && s) {
        snprintf(texts[text_n], sizeof texts[0], "%s", s);
        text_col[text_n] = c;
        text_x[text_n] = x;
        text_y[text_n] = y;
        text_sc[text_n] = sc;
        text_n++;
    }
}

static int text_ink_width(const char *s) {
    return s ? (int)strlen(s) * 12 : 0;
}
static int text_ink_height(const char *s) {
    (void)s;
    return 24;
}
static int text_ink_top(const char *s) {
    (void)s;
    return 0;
}

static void roundrect(float x, float y, float w, float h, float r, uint32_t c) {
    (void)r;
    (void)h;
    if (rrect_n < MAX_RRECT) {
        rrect_x[rrect_n] = x;
        rrect_y[rrect_n] = y;
        rrect_w[rrect_n] = w;
        rrect_col[rrect_n] = c;
        rrect_n++;
    }
}

static void line(float x1, float y1, float x2, float y2, float th, uint32_t c) {
    (void)x1; (void)y1; (void)x2; (void)y2; (void)th; (void)c;
    line_n++;
}

static void circle(float x, float y, float r, uint32_t c) {
    (void)x; (void)y; (void)r; (void)c;
    circle_n++;
}

static long ds_wall_clock(void) {
    return 1765600000L;
}

static int sector_n, ring_n;
static void sector(float x, float y, float r, float start, float sweep, uint32_t c) {
    (void)x; (void)y; (void)r; (void)start; (void)sweep; (void)c;
    sector_n++;
}
static void ring(float x, float y, float r, float t, uint32_t c) {
    (void)x; (void)y; (void)r; (void)t; (void)c;
    ring_n++;
}

#include "game/app_ui.inc"

static int has_text(const char *s) {
    int i;
    for (i = 0; i < text_n; i++)
        if (strcmp(texts[i], s) == 0)
            return 1;
    return 0;
}

static int has_text_prefix(const char *s) {
    int i;
    size_t n = strlen(s);
    for (i = 0; i < text_n; i++)
        if (strncmp(texts[i], s, n) == 0)
            return 1;
    return 0;
}

static int find_rrect_color(uint32_t c) {
    int i;
    for (i = 0; i < rrect_n; i++)
        if (rrect_col[i] == c)
            return 1;
    return 0;
}

int main(void) {
    int i;
    app_reset();

    /* --- initial state ------------------------------------------------ */
    if (app_phase != PH_IDLE || app_scroll != 0.0f || app_res_valid != 0 ||
        chart_down_n != 0 || chart_up_n != 0 || hist_down_n != 0 ||
        hist_up_n != 0 || hist_ping_n != 0) {
        printf("Enjoer interface ... failed: bad initial state\n");
        return 1;
    }

    /* --- idle draw: dark theme, yellow CTA ---------------------------- */
    app_draw();
    if (text_n == 0 || !has_text("Измерить") ||
        !has_text("ДАННЫЕ О ПОЛЬЗОВАТЕЛЕ") ||
        !has_text("Проверьте скорость и качество интернета")) {
        printf("Enjoer interface ... failed: idle draw misses labels\n");
        return 1;
    }
    if (!find_rrect_color(0xffffd60au)) {
        printf("Enjoer interface ... failed: CTA is not Yandex yellow\n");
        return 1;
    }
    /* Background must be dark navy (blue-tinted, not neutral grey); text
     * must be a soft light blue-white, never pure white ("cuts the eyes"). */
    {
        uint32_t bg = app_bg();
        unsigned r = (bg >> 16) & 0xffu, g = (bg >> 8) & 0xffu, b = bg & 0xffu;
        if (!(r < 40u && g < 48u && b < 72u && b > r)) {
            printf("Enjoer interface ... failed: background not dark navy\n");
            return 1;
        }
    }
    {
        uint32_t fg = app_fg();
        unsigned r = (fg >> 16) & 0xffu, b = fg & 0xffu;
        if (r < 200u || b < r || fg == 0xffffffffu) {
            printf("Enjoer interface ... failed: text colour not soft light\n");
            return 1;
        }
    }

    /* --- theme toggle flips to light and back -------------------------- */
    {
        uint32_t bg_dark = app_bg();
        if (!app_hit_toggle(1600, 59) || app_hit_toggle(1000, 59)) {
            printf("Enjoer interface ... failed: toggle hit-test\n");
            return 1;
        }
        app_touch(1600, 59, 0, 4);
        app_touch(1600, 59, 1, 4);
        if (app_dark != 0 || app_bg() == bg_dark) {
            printf("Enjoer interface ... failed: toggle did not switch theme\n");
            return 1;
        }
        app_touch(1600, 59, 0, 4);
        app_touch(1600, 59, 1, 4);
        if (app_dark != 1 || app_bg() != bg_dark) {
            printf("Enjoer interface ... failed: toggle did not restore dark\n");
            return 1;
        }
    }

    /* --- button hit test ---------------------------------------------- */
    if (!app_hit_button(900, 400) || app_hit_button(100, 400) ||
        app_hit_button(900, 200)) {
        printf("Enjoer interface ... failed: button hit-test\n");
        return 1;
    }

    /* --- tap CTA: down → move → up starts the test -------------------- */
    app_touch(900, 400, 0, 1);
    app_touch(902, 402, 2, 1);
    app_touch(902, 402, 1, 1);
    if (app_phase != PH_PING) {
        printf("Enjoer interface ... failed: tap did not start test\n");
        return 1;
    }

    /* --- drive to completion ------------------------------------------ */
    for (i = 0; i < 400 && app_phase != PH_DONE; i++)
        app_update();
    if (app_phase != PH_DONE || !app_res_valid) {
        printf("Enjoer interface ... failed: test did not finish\n");
        return 1;
    }
    if (!(app_res_ping >= 15.0f && app_res_ping <= 140.0f)) {
        printf("Enjoer interface ... failed: ping out of range (%.1f)\n", app_res_ping);
        return 1;
    }
    if (!(app_res_down > 5.0f && app_res_down < 160.0f)) {
        printf("Enjoer interface ... failed: download out of range (%.1f)\n", app_res_down);
        return 1;
    }
    if (!(app_res_up > 0.0f && app_res_up < app_res_down * 1.6f + 20.0f)) {
        printf("Enjoer interface ... failed: upload out of range (%.1f)\n", app_res_up);
        return 1;
    }
    if (chart_down_n <= 0 || hist_ping_n <= 0 || hist_down_n <= 0 ||
        app_score_v < 1 || app_score_v > 5 || !app_id[0]) {
        printf("Enjoer interface ... failed: chart/score/id missing\n");
        return 1;
    }
    for (i = 0; i < chart_down_n; i++) {
        if (!(chart_down[i] >= 0.0f) || chart_down[i] != chart_down[i]) {
            printf("Enjoer interface ... failed: NaN in chart\n");
            return 1;
        }
    }
    for (i = 0; i < chart_up_n; i++) {
        if (!(chart_up[i] >= 0.0f) || chart_up[i] != chart_up[i]) {
            printf("Enjoer interface ... failed: NaN in upload chart\n");
            return 1;
        }
    }

    /* --- done draw: verdict + restart --------------------------------- */
    text_n = rrect_n = 0;
    app_draw();
    if (!has_text("Измерить снова") || !has_text_prefix("Оценка") ||
        !(has_text_prefix("Хватит") || has_text_prefix("Можно") ||
          has_text_prefix("Подходит"))) {
        printf("Enjoer interface ... failed: verdict missing\n");
        return 1;
    }

    /* --- restart resets chart, then cancel via back ------------------- */
    app_touch(900, 400, 0, 1);
    app_touch(902, 402, 2, 1);
    app_touch(902, 402, 1, 1);
    if (app_phase != PH_PING || chart_down_n != 0 || chart_up_n != 0 ||
        hist_down_n != 0 || hist_up_n != 0 || hist_ping_n != 0 ||
        app_res_valid != 0) {
        printf("Enjoer interface ... failed: restart did not reset\n");
        return 1;
    }
    for (i = 0; i < 30; i++)
        app_update();
    if (app_back() != 1 || app_phase != PH_IDLE) {
        printf("Enjoer interface ... failed: back did not cancel\n");
        return 1;
    }
    if (app_back() != 0) {
        printf("Enjoer interface ... failed: idle back not ignored\n");
        return 1;
    }

    /* --- drag scrolls with inertia and clamps ------------------------- */
    app_scroll = 0.0f;
    app_scroll_vel = 0.0f;
    app_touch(500, 900, 0, 2);
    app_touch(500, 500, 2, 2); /* finger up 400px → content scrolls down */
    if (!app_scrolling || app_scroll <= 100.0f) {
        printf("Enjoer interface ... failed: drag did not scroll\n");
        return 1;
    }
    app_touch(500, 500, 1, 2);
    for (i = 0; i < 300; i++)
        app_update();
    if (app_scroll < -1.0f || app_scroll > app_scroll_max() + 1.0f) {
        printf("Enjoer interface ... failed: scroll out of bounds (%.1f)\n", app_scroll);
        return 1;
    }

    /* --- portrait draw stays sane ------------------------------------- */
    screen_w = 1080;
    screen_h = 1920;
    app_reset();
    text_n = rrect_n = 0;
    app_draw();
    if (text_n == 0) {
        printf("Enjoer interface ... failed: portrait draw empty\n");
        return 1;
    }

    /* --- reset clears every history ----------------------------------- */
    if (chart_down_n != 0 || chart_up_n != 0 || hist_down_n != 0 ||
        hist_up_n != 0 || hist_ping_n != 0) {
        printf("Enjoer interface ... failed: histories not cleared\n");
        return 1;
    }

    printf("Enjoer interface ... OK\n");
    return 0;
}
