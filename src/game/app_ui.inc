/* Интернетометр — тёмная тема, макет в духе Яндекс.Интернетометра.
 * Одна прокручиваемая страница: данные о пользователе, скорость
 * (кнопка «Измерить», результаты, оценка), график и техническая
 * информация. Тест моделируется локально, сеть не используется.
 * Рисование — в ui/app_draw.inc (включается внизу этого файла). */

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "ui/app_theme.inc"

/* ---- Virtual canvas (landscape) -------------------------------------- */

static float vw = 1920.0f, vh = 1080.0f;
static float app_content_h = 1900.0f; /* scrollable content height */

static float to_vx(float px) { return px * vw / screen_w; }
static float to_vy(float py) { return py * vh / screen_h; }
static float to_sx(float x) { return x * screen_w / vw; }
static float to_sy(float y) { return y * screen_h / vh; }
static float app_scale(void) {
    float a = screen_w / vw, b = screen_h / vh;
    return a < b ? a : b;
}

/* Palette lives in ui/app_theme.inc (dark default + light toggle). */

/* ---- Text helpers (y = top of capitals, like geo_text) --------------- */

static float app_oy; /* scroll offset applied while drawing content */

static void app_text(float x, float y, const char *str, float size, uint32_t c) {
    float s = app_scale();
    text_scaled_color(str, to_sx(x), to_sy(y + app_oy), c, size * s);
}

static void app_right(float rx, float y, const char *str, float size, uint32_t c) {
    float s = app_scale(), sc = size * s;
    float w = (float)text_ink_width(str) * sc;
    text_scaled_color(str, to_sx(rx) - w, to_sy(y + app_oy), c, sc);
}

static void app_center(float cx, float cy, const char *str, float size, uint32_t c) {
    float s = app_scale(), sc = size * s;
    float w = (float)text_ink_width(str) * sc;
    float mid = (float)(text_ink_top(str) + text_ink_height(str) / 2) * sc;
    text_scaled_color(str, to_sx(cx) - w * 0.5f, to_sy(cy + app_oy) - mid, c, sc);
}

static void app_rect(float x, float y, float w, float h, float r, uint32_t c) {
    float s = app_scale();
    roundrect(to_sx(x), to_sy(y + app_oy), to_sx(w), to_sy(h), r * s, c);
}

static void app_line(float x1, float y1, float x2, float y2, float th, uint32_t c) {
    float s = app_scale();
    line(to_sx(x1), to_sy(y1 + app_oy), to_sx(x2), to_sy(y2 + app_oy), th * s, c);
}

static void app_dot(float cx, float cy, float r, uint32_t c) {
    float s = app_scale();
    circle(to_sx(cx), to_sy(cy + app_oy), r * s, c);
}

static void app_sector(float cx, float cy, float r, float start, float sweep,
                       uint32_t c) {
    float s = app_scale();
    sector(to_sx(cx), to_sy(cy + app_oy), r * s, start, sweep, c);
}

static void app_ring(float cx, float cy, float r, float th, uint32_t c) {
    float s = app_scale();
    ring(to_sx(cx), to_sy(cy + app_oy), r * s, th * s, c);
}

/* ---- Test state ------------------------------------------------------ */

enum { PH_IDLE, PH_PING, PH_DOWN, PH_UPLOAD, PH_DONE };
#define PH_DUR_PING 1.0f
#define PH_DUR_DOWN 3.0f
#define PH_DUR_UP   2.5f
#define CHART_N     120 /* big chart samples per series */
#define HIST_N      48  /* card sparkline samples */

static int app_phase;
static float app_phase_t;
static float app_ping, app_ping_target, app_ping_time;
static float app_speed, app_speed_target, app_speed_time;
static float app_up;
static float app_res_ping, app_res_down, app_res_up;
static int app_have_ping, app_have_down, app_have_up;
static int app_res_valid;
static int app_score_v;
static char app_id[40];
static int app_id_seq;
static float chart_down[CHART_N], chart_up[CHART_N];
static int chart_down_n, chart_up_n;
static float hist_down[HIST_N], hist_up[HIST_N], hist_ping[HIST_N];
static int hist_down_n, hist_up_n, hist_ping_n;
static float app_sum; /* running average of the active phase */
static int app_cnt;

static float app_scroll, app_scroll_vel;
static int app_scrolling;
static int app_btn_pressed;
static int app_toggle_pressed;
static float app_down_y, app_down_scroll;

/* Button geometry (virtual, content space) — shared with touch & draw. */
static const float app_btn_x = 716.0f;
static const float app_btn_y = 356.0f;
static const float app_btn_w = 372.0f;
static const float app_btn_h = 96.0f;

/* Header theme toggle (fixed, not scrolled). */
static const float app_toggle_x = 1548.0f;
static const float app_toggle_y = 37.0f;
static const float app_toggle_w = 104.0f;
static const float app_toggle_h = 44.0f;

static float clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static float app_scroll_max(void) {
    float m = app_content_h - vh;
    return m > 0.0f ? m : 0.0f;
}

static void app_reset(void) {
    app_phase = PH_IDLE;
    app_phase_t = 0.0f;
    app_ping = app_ping_target = 0.0f;
    app_ping_time = 0.0f;
    app_speed = app_speed_target = 0.0f;
    app_speed_time = 0.0f;
    app_up = 0.0f;
    app_res_ping = app_res_down = app_res_up = 0.0f;
    app_have_ping = app_have_down = app_have_up = 0;
    app_res_valid = 0;
    app_score_v = 0;
    app_id[0] = '\0';
    chart_down_n = chart_up_n = 0;
    hist_down_n = hist_up_n = hist_ping_n = 0;
    app_sum = 0.0f;
    app_cnt = 0;
    app_scroll = 0.0f;
    app_scroll_vel = 0.0f;
    app_scrolling = 0;
    app_btn_pressed = 0;
}

/* ---- Simulated measurements (offline demo) --------------------------- */

static void ping_update(float step) {
    float drift = sinf(app_ping_time * 1.7f) * 14.0f;
    app_ping_time += step;
    app_ping_target = 34.0f + drift;
    app_ping += (app_ping_target - app_ping) * clampf(step * 5.0f, 0.0f, 1.0f);
}

static void speed_update(float step) {
    float s, w1, w2;
    app_speed_time += step;
    s = app_speed_time * 0.8f;
    w1 = sinf(s) * 0.5f + sinf(s * 2.7f + 1.3f) * 0.3f;
    w2 = sinf(s * 0.37f + 2.1f) * 0.2f;
    app_speed_target = 85.0f + 45.0f * (w1 + w2);
    app_speed += (app_speed_target - app_speed) * clampf(step * 6.0f, 0.0f, 1.0f);
}

static void series_push(float *a, int *n, int cap, float v) {
    if (!(v >= 0.0f) || v > 10000.0f)
        return; /* NaN/insane guard */
    if (*n < cap) {
        a[(*n)++] = v;
    } else {
        memmove(a, a + 1, sizeof(float) * (size_t)(cap - 1));
        a[cap - 1] = v;
    }
}

static const char *app_verdict(void) {
    switch (app_score_v) {
    case 1:  return "Хватит на почту и чаты";
    case 2:  return "Можно смотреть HD-видео";
    case 3:  return "Можно смотреть видео 1080p";
    case 4:  return "Можно смотреть видео 4K";
    default: return "Подходит для стримов и облака";
    }
}

static void app_finish_test(void) {
    float d = app_res_down;
    app_score_v = d < 5.0f ? 1 : d < 15.0f ? 2 : d < 40.0f ? 3 : d < 100.0f ? 4 : 5;
    snprintf(app_id, sizeof app_id, "%08lx-%04x",
             (unsigned long)ds_wall_clock() & 0x7ffffffful,
             (unsigned)(++app_id_seq & 0xffff));
    app_res_valid = 1;
    app_phase = PH_DONE;
    app_phase_t = 0.0f;
}

static void app_toggle_test(void) {
    if (app_phase == PH_PING || app_phase == PH_DOWN || app_phase == PH_UPLOAD) {
        app_phase = PH_IDLE; /* cancel: keep whatever was measured */
        app_phase_t = 0.0f;
        return;
    }
    app_phase = PH_PING;
    app_phase_t = 0.0f;
    app_res_valid = 0;
    app_score_v = 0;
    app_id[0] = '\0';
    app_have_ping = app_have_down = app_have_up = 0;
    app_res_ping = app_res_down = app_res_up = 0.0f;
    app_up = 0.0f;
    chart_down_n = chart_up_n = 0;
    hist_down_n = hist_up_n = hist_ping_n = 0;
    app_sum = 0.0f;
    app_cnt = 0;
}

static void scroll_update(float step);

static void app_update(void) {
    float step = dt < 0.05f ? dt : 0.05f;
    if (step < 0.0f)
        step = 0.0f;
    scroll_update(step);
    ping_update(step);
    speed_update(step);
    if (app_phase == PH_IDLE || app_phase == PH_DONE)
        return;
    app_phase_t += step;
    if (app_phase == PH_PING) {
        series_push(hist_ping, &hist_ping_n, HIST_N, app_ping);
        if (app_phase_t >= PH_DUR_PING) {
            app_res_ping = app_ping;
            app_have_ping = 1;
            app_phase = PH_DOWN;
            app_phase_t = 0.0f;
            app_speed = 0.0f;
            app_sum = 0.0f;
            app_cnt = 0;
        }
    } else if (app_phase == PH_DOWN) {
        app_sum += app_speed;
        app_cnt++;
        series_push(hist_down, &hist_down_n, HIST_N, app_speed);
        series_push(chart_down, &chart_down_n, CHART_N, app_speed);
        if (app_phase_t >= PH_DUR_DOWN) {
            app_res_down = app_cnt > 0 ? app_sum / (float)app_cnt : app_speed;
            app_have_down = 1;
            app_phase = PH_UPLOAD;
            app_phase_t = 0.0f;
            app_sum = 0.0f;
            app_cnt = 0;
            app_up = 0.0f;
        }
    } else if (app_phase == PH_UPLOAD) {
        float target = clampf(app_res_down * 0.45f + 15.0f * sinf(app_speed_time * 2.3f),
                              3.0f, 160.0f);
        app_up += (target - app_up) * clampf(step * 4.0f, 0.0f, 1.0f);
        app_sum += app_up;
        app_cnt++;
        series_push(hist_up, &hist_up_n, HIST_N, app_up);
        series_push(chart_up, &chart_up_n, CHART_N, app_up);
        if (app_phase_t >= PH_DUR_UP) {
            app_res_up = app_cnt > 0 ? app_sum / (float)app_cnt : app_up;
            app_have_up = 1;
            app_finish_test();
        }
    }
}

/* ---- Touch ------------------------------------------------------------ */

static int app_hit_button(float vx, float vy) {
    float y0 = app_btn_y - app_scroll;
    return vx >= app_btn_x && vx < app_btn_x + app_btn_w &&
           vy >= y0 && vy < y0 + app_btn_h;
}

static int app_hit_toggle(float vx, float vy) {
    return vx >= app_toggle_x && vx < app_toggle_x + app_toggle_w &&
           vy >= app_toggle_y && vy < app_toggle_y + app_toggle_h;
}

static void app_touch(float px, float py, int action, int id) {
    float x = to_vx(px), y = to_vy(py);
    (void)id;
    if (action == 0) {
        app_down_y = y;
        app_down_scroll = app_scroll;
        app_scrolling = 0;
        app_btn_pressed = app_hit_button(x, y);
        app_toggle_pressed = app_hit_toggle(x, y);
    } else if (action == 2) {
        float dy = y - app_down_y;
        if (fabsf(dy) > 6.0f) {
            app_scrolling = 1;
            app_btn_pressed = 0;
            app_toggle_pressed = 0;
            app_scroll = clampf(app_down_scroll - dy, -60.0f, app_scroll_max() + 60.0f);
            app_scroll_vel = -dy * 2.0f;
        }
    } else if (action == 1) {
        if (app_toggle_pressed && !app_scrolling && app_hit_toggle(x, y))
            app_dark = !app_dark;
        if (app_btn_pressed && !app_scrolling && app_hit_button(x, y))
            app_toggle_test();
        app_btn_pressed = 0;
        app_toggle_pressed = 0;
        app_scrolling = 0;
    }
}

static int app_back(void) {
    if (app_phase == PH_PING || app_phase == PH_DOWN || app_phase == PH_UPLOAD) {
        app_phase = PH_IDLE;
        app_phase_t = 0.0f;
        return 1; /* consumed: cancel the running test */
    }
    return 0;
}

static void scroll_update(float step) {
    float max_scroll = app_scroll_max();
    if (fabsf(app_scroll_vel) > 0.5f || fabsf(app_scroll) > 0.5f) {
        app_scroll += app_scroll_vel * step;
        app_scroll_vel *= powf(0.15f, step);
        if (app_scroll < 0.0f) {
            app_scroll_vel += (0.0f - app_scroll) * 12.0f * step;
            app_scroll = clampf(app_scroll, -60.0f, 0.0f);
        }
        if (app_scroll > max_scroll) {
            app_scroll_vel += (max_scroll - app_scroll) * 12.0f * step;
            app_scroll = clampf(app_scroll, max_scroll - 60.0f, max_scroll);
        }
    } else {
        app_scroll_vel = 0.0f;
        app_scroll = clampf(app_scroll, 0.0f, max_scroll);
    }
}

#include "ui/app_draw.inc"

/* lifecycle.inc (included after this file by game.c) sees these. */
static void app_reset(void);
static void app_update(void);
static void app_touch(float px, float py, int action, int id);
static void app_draw(void);
static int app_back(void);
