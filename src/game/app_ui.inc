/* Enjoer interface — clean UI, landscape orientation, monochrome grays with colored accents. */
/* No Plague Inc copy. Background mode is an Android permission, not a button. */

#include <stdlib.h>
#include <math.h>

/* ---- Tabs --------------------------------------------------------------- */
enum { TAB_PING, TAB_SPEED };

static int app_tab;
static float app_scroll, app_scroll_vel, app_down_y, app_down_scroll;
static int app_scrolling;

static float app_ping, app_ping_target, app_ping_time;
static float app_speed, app_speed_target, app_speed_time;
static float app_chart[120];
static int app_chart_n;

/* Virtual coordinate space is always landscape 1920x1080. */
static float vw = 1920.0f, vh = 1080.0f;

static float to_vx(float px) { return px * vw / (float)screen_w; }
static float to_vy(float py) { return py * vh / (float)screen_h; }
static float to_sx(float vx) { return vx * (float)screen_w / vw; }
static float to_sy(float vy) { return vy * (float)screen_h / vh; }
static float app_scale(void) { return fmaxf(0.1f, fminf(screen_w / 1920.0f, screen_h / 1080.0f)); }

/* ---- Colors: monochrome grays (R=G=B) + colored accents ----------------- */
static uint32_t app_gray(unsigned v) { return 0xff000000u | v | (v << 8) | (v << 16); }
static uint32_t app_surface(void) { return app_gray(245); }   /* light background */
static uint32_t app_panel(void) { return app_gray(230); }     /* panels */
static uint32_t app_card(void) { return app_gray(210); }      /* cards */
static uint32_t app_fg(void) { return app_gray(30); }         /* dark text */
static uint32_t app_muted(void) { return app_gray(120); }     /* muted text */
static uint32_t app_primary(void) { return 0xff6750a4u; }     /* purple accent */
static uint32_t app_onprimary(void) { return 0xffffffffu; }

/* ---- Drawing helpers ---------------------------------------------------- */
static void app_text(float x, float y, const char *str, float size, uint32_t c) {
    float s = app_scale();
    text_scaled_color(str, to_sx(x), to_sy(y) + size * s * 3.0f, c, size * s);
}
static void app_center(float cx, float y, const char *str, float size, uint32_t c) {
    app_text(cx - text_ink_width(str) * size * app_scale() * 0.5f, y, str, size, c);
}
static void app_rect(float x, float y, float w, float h, float r, uint32_t c) {
    float s = app_scale();
    roundrect(to_sx(x), to_sy(y), to_sx(w), to_sy(h), r * s, c);
}

/* ---- Clamp -------------------------------------------------------------- */
static float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

/* ---- Spring-based scrolling with inertia and rebound -------------------- */
static void scroll_update(float dt) {
    float max_scroll = 0;
    if (fabsf(app_scroll_vel) > 0.5f || fabsf(app_scroll) > 0.5f) {
        app_scroll += app_scroll_vel * dt;
        app_scroll_vel *= powf(0.15f, dt);
        if (app_scroll < 0) { app_scroll_vel += (0 - app_scroll) * 12.0f * dt; app_scroll = clampf(app_scroll, -8, 0); }
        if (app_scroll > max_scroll) { app_scroll_vel += (max_scroll - app_scroll) * 12.0f * dt; app_scroll = clampf(app_scroll, max_scroll - 8, max_scroll + 8); }
    }
}

/* ---- Simulated ping ----------------------------------------------------- */
static void ping_update(float dt) {
    app_ping_time += dt;
    float target = 30 + 45 * sinf(app_ping_time * 0.9f) + 10 * sinf(app_ping_time * 3.1f);
    target = clampf(target, 15, 140);
    app_ping_target = app_ping_target + (target - app_ping_target) * clampf(dt * 2.0f, 0, 1);
    app_ping = app_ping + (app_ping_target - app_ping) * clampf(dt * 6.0f, 0, 1);
}

static const char *ping_rating(float ms) {
    if (ms < 40) return "Excellent";
    if (ms < 70) return "Good";
    if (ms < 100) return "Poor";
    return "Best";
}

/* ---- Simulated internet speed ------------------------------------------- */
static void speed_update(float dt) {
    app_speed_time += dt;
    float target = 40 + 50 * sinf(app_speed_time * 1.3f) + 25 * sinf(app_speed_time * 0.4f);
    target = clampf(target, 10, 150);
    app_speed_target = app_speed_target + (target - app_speed_target) * clampf(dt * 1.5f, 0, 1);
    app_speed = app_speed + (app_speed_target - app_speed) * clampf(dt * 4.0f, 0, 1);

    if (app_chart_n < 120) app_chart_n++;
    for (int i = app_chart_n - 1; i > 0; i--) app_chart[i] = app_chart[i - 1];
    app_chart[0] = app_speed;
}

/* ---- Reset -------------------------------------------------------------- */
static void app_reset(void) {
    app_tab = 0;
    app_scroll = 0; app_scroll_vel = 0; app_down_y = 0; app_down_scroll = 0; app_scrolling = 0;
    app_ping = 45; app_ping_target = 45; app_ping_time = 0;
    app_speed = 60; app_speed_target = 60; app_speed_time = 0;
    app_chart_n = 0;
    for (int i = 0; i < 120; i++) app_chart[i] = 60;
}

/* ---- Update ------------------------------------------------------------- */
static void app_update(void) {
    float step = (float)fminf(dt, 0.05);
    scroll_update(step);
    ping_update(step);
    speed_update(step);
}

/* ---- Touch -------------------------------------------------------------- */
static void app_touch(float px, float py, int action, int id) { (void)id;
    float x = to_vx(px), y = to_vy(py);
    float w = vw, h = vh;

    if (action == 0) {
        app_down_y = y; app_down_scroll = app_scroll; app_scrolling = 0;
    } else if (action == 2) {
        float dy = y - app_down_y;
        if (fabsf(dy) > 6) { app_scrolling = 1; app_scroll = clampf(app_down_scroll - dy, -200, 200); app_scroll_vel = -dy * 2.0f; }
    } else if (action == 1) {
        /* Tab bar at bottom: tap to switch tabs. */
        float barY = h - 110;
        if (y >= barY) {
            float tw = 400, tx0 = (w - 2 * tw) * 0.5f;
            if (x >= tx0 && x < tx0 + tw) app_tab = TAB_PING;
            else if (x >= tx0 + tw && x < tx0 + 2 * tw) app_tab = TAB_SPEED;
        }
        if (!app_scrolling && fabsf(y - app_down_y) < 6) {
            /* Tap on content: no interactive elements. */
        }
        app_scrolling = 0;
    }
}

static int app_back(void) { return 0; }

/* ---- Draw: Ping tab ----------------------------------------------------- */
static void draw_ping(float w, float h) {
    app_rect(0, 0, w, h, 0, app_surface());
    app_rect(0, 0, w, 100, 0, app_panel());
    app_center(w * 0.5f, 50, "Ping", 0.7f, app_fg());

    float cx = w * 0.5f;
    char buf[32];
    snprintf(buf, sizeof(buf), "%.0f ms", app_ping);
    app_center(cx, h * 0.38f, buf, 1.8f, app_primary());
    app_center(cx, h * 0.52f, ping_rating(app_ping), 0.55f, app_muted());

    /* Rating chips. */
    const char *ratings[] = { "Good", "Poor", "Excellent", "Best" };
    float rw = 260, rh = 70;
    float rx = cx - rw * 0.5f;
    float ry = h * 0.64f;
    int level = (int)(app_ping / 25.0f);
    if (level < 0) level = 0;
    if (level > 3) level = 3;
    for (int i = 0; i < 4; i++) {
        float bx = rx + i * (rw + 30);
        int on = (i == level);
        app_rect(bx, ry, rw, rh, 16, on ? app_primary() : app_card());
        app_center(bx + rw * 0.5f, ry + rh * 0.5f + 8, ratings[i], 0.5f, on ? app_onprimary() : app_fg());
    }
}

/* ---- Draw: Speed tab ---------------------------------------------------- */
static void draw_speed(float w, float h) {
    app_rect(0, 0, w, h, 0, app_surface());
    app_rect(0, 0, w, 100, 0, app_panel());
    app_center(w * 0.5f, 50, "Internet Speed", 0.7f, app_fg());

    float cx = w * 0.5f;
    char buf[32];
    snprintf(buf, sizeof(buf), "%.0f", app_speed);
    app_center(cx, h * 0.34f, buf, 1.8f, app_primary());
    app_center(cx, h * 0.44f, "Mbps", 0.5f, app_muted());

    /* Chart area. */
    float gx = 140, gw = w - 280, gy = h * 0.58f, gh = h * 0.30f;
    app_rect(gx, gy, gw, gh, 12, app_panel());
    float minv = 10, maxv = 150;
    float prevx = 0, prevy = 0;
    for (int i = 0; i < app_chart_n; i++) {
        float t = (float)i / (float)(app_chart_n - 1 > 0 ? app_chart_n - 1 : 1);
        float x = gx + t * gw;
        float v = clampf(app_chart[i], minv, maxv);
        float y = gy + gh - (v - minv) / (maxv - minv) * gh;
        if (i > 0) line(prevx, prevy, x, y, 4, app_primary());
        prevx = x; prevy = y;
    }
    app_text(140, gy + gh + 30, "Real-time", 0.45f, app_muted());
}

/* ---- Draw: tab bar ------------------------------------------------------ */
static void draw_tab_bar(float w, float h) {
    app_rect(0, h - 110, w, 110, 0, app_panel());
    const char *labels[] = { "Ping", "Internet Speed" };
    float tw = 400, tx0 = (w - 2 * tw) * 0.5f;
    for (int i = 0; i < 2; i++) {
        float bx = tx0 + i * tw;
        int active = (i == app_tab);
        app_rect(bx + 30, h - 90, tw - 60, 60, 20, active ? app_primary() : app_card());
        app_center(bx + tw * 0.5f, h - 60, labels[i], 0.6f, active ? app_onprimary() : app_fg());
    }
}

/* ---- Draw --------------------------------------------------------------- */
static void app_draw(void) {
    float w = vw, h = vh;
    if (app_tab == TAB_PING) draw_ping(w, h);
    else draw_speed(w, h);
    draw_tab_bar(w, h);
}

/* ---- Forward declarations for lifecycle --------------------------------- */
static void app_reset(void);
static void app_update(void);
static void app_draw(void);
static int app_back(void);
static void app_touch(float px, float py, int action, int id);
