/* Flat icons drawn with engine primitives, matching the reference design.
 * Every icon is (cx, cy, box size s, colour c) in virtual coordinates and
 * routes through the app_* helpers so scroll/scale apply. */

#define IC_D2R 0.017453292f /* degrees -> radians (y-down: 0=E, 90=S) */

static void ic_arc(float cx, float cy, float r, float a0, float sweep,
                   float th, uint32_t c) {
    int n = 14, i;
    float px = cx + r * cosf(a0 * IC_D2R), py = cy + r * sinf(a0 * IC_D2R);
    for (i = 1; i <= n; i++) {
        float a = (a0 + sweep * ((float)i / (float)n)) * IC_D2R;
        float x = cx + r * cosf(a), y = cy + r * sinf(a);
        app_line(px, py, x, y, th, c);
        px = x;
        py = y;
    }
}

static void ic_person(float cx, float cy, float s, uint32_t c) {
    app_dot(cx, cy - s * 0.26f, s * 0.24f, c);
    app_sector(cx, cy + s * 0.34f, s * 0.44f, 0, 180, c);
}

static void ic_gauge(float cx, float cy, float s, uint32_t c) {
    float r = s * 0.46f, th = s * 0.13f;
    ic_arc(cx, cy + s * 0.06f, r, 135, 270, th, c); /* ring with bottom gap */
    app_line(cx, cy + s * 0.06f,
             cx + r * 0.62f * cosf(-0.7854f), cy + s * 0.06f + r * 0.62f * sinf(-0.7854f),
             th, c); /* needle up-right */
    app_dot(cx, cy + s * 0.06f, s * 0.07f, c);
}

static void ic_globe(float cx, float cy, float s, uint32_t c) {
    float r = s * 0.44f, th = s * 0.11f;
    app_dot(cx, cy, r, c);
    app_line(cx - r, cy, cx + r, cy, th * 0.8f, app_inset());
    ic_arc(cx - r * 0.75f, cy, r * 0.95f, -75, 150, th * 0.8f, app_inset());
    ic_arc(cx + r * 0.75f, cy, r * 0.95f, 105, 150, th * 0.8f, app_inset());
}

static void ic_android(float cx, float cy, float s, uint32_t c) {
    float th = s * 0.09f;
    app_line(cx - s * 0.20f, cy - s * 0.42f, cx - s * 0.32f, cy - s * 0.58f, th, c);
    app_line(cx + s * 0.20f, cy - s * 0.42f, cx + s * 0.32f, cy - s * 0.58f, th, c);
    app_rect(cx - s * 0.42f, cy - s * 0.42f, s * 0.84f, s * 0.40f, s * 0.18f, c);
    app_rect(cx - s * 0.42f, cy + s * 0.04f, s * 0.84f, s * 0.44f, s * 0.14f, c);
    app_dot(cx - s * 0.18f, cy - s * 0.22f, s * 0.06f, app_inset());
    app_dot(cx + s * 0.18f, cy - s * 0.22f, s * 0.06f, app_inset());
}

static void ic_monitor(float cx, float cy, float s, uint32_t c) {
    float th = s * 0.12f;
    app_rect(cx - s * 0.48f, cy - s * 0.40f, s * 0.96f, s * 0.62f, s * 0.10f, c);
    app_line(cx, cy + s * 0.24f, cx, cy + s * 0.42f, th, c);
    app_line(cx - s * 0.26f, cy + s * 0.46f, cx + s * 0.26f, cy + s * 0.46f, th, c);
}

static void ic_pin(float cx, float cy, float s, uint32_t c) {
    app_dot(cx, cy - s * 0.18f, s * 0.30f, c);
    app_sector(cx, cy - s * 0.10f, s * 0.44f, 45, 90, c);
}

static void ic_down(float cx, float cy, float s, uint32_t c) {
    float th = s * 0.15f;
    app_line(cx, cy - s * 0.44f, cx, cy + s * 0.10f, th, c);
    app_line(cx - s * 0.26f, cy - s * 0.12f, cx, cy + s * 0.16f, th, c);
    app_line(cx + s * 0.26f, cy - s * 0.12f, cx, cy + s * 0.16f, th, c);
    app_line(cx - s * 0.38f, cy + s * 0.44f, cx + s * 0.38f, cy + s * 0.44f, th, c);
}

static void ic_up(float cx, float cy, float s, uint32_t c) {
    float th = s * 0.15f;
    app_line(cx, cy + s * 0.44f, cx, cy - s * 0.10f, th, c);
    app_line(cx - s * 0.26f, cy + s * 0.12f, cx, cy - s * 0.16f, th, c);
    app_line(cx + s * 0.26f, cy + s * 0.12f, cx, cy - s * 0.16f, th, c);
    app_line(cx - s * 0.38f, cy - s * 0.44f, cx + s * 0.38f, cy - s * 0.44f, th, c);
}

static void ic_target(float cx, float cy, float s, uint32_t c) {
    app_ring(cx, cy, s * 0.42f, s * 0.12f, c);
    app_ring(cx, cy, s * 0.20f, s * 0.10f, c);
}

static void ic_bars(float cx, float cy, float s, uint32_t c) {
    float w = s * 0.18f, base = cy + s * 0.44f;
    app_rect(cx - s * 0.40f, base - s * 0.38f, w, s * 0.38f, w * 0.3f, c);
    app_rect(cx - s * 0.09f, base - s * 0.66f, w, s * 0.66f, w * 0.3f, c);
    app_rect(cx + s * 0.22f, base - s * 0.94f, w, s * 0.94f, w * 0.3f, c);
}

static void ic_bolt(float cx, float cy, float s, uint32_t c) {
    float th = s * 0.16f;
    app_line(cx - s * 0.16f, cy - s * 0.46f, cx + s * 0.20f, cy - s * 0.02f, th, c);
    app_line(cx + s * 0.20f, cy - s * 0.02f, cx - s * 0.06f, cy + s * 0.02f, th, c);
    app_line(cx - s * 0.06f, cy + s * 0.02f, cx + s * 0.16f, cy + s * 0.46f, th, c);
}

static void ic_chevron(float cx, float cy, float s, uint32_t c) {
    float th = s * 0.14f;
    app_line(cx - s * 0.18f, cy - s * 0.34f, cx + s * 0.16f, cy, th, c);
    app_line(cx + s * 0.16f, cy, cx - s * 0.18f, cy + s * 0.34f, th, c);
}

static void ic_copy(float cx, float cy, float s, uint32_t c, uint32_t bg) {
    app_rect(cx - s * 0.40f, cy - s * 0.40f, s * 0.62f, s * 0.62f, s * 0.12f, c);
    app_rect(cx - s * 0.28f, cy - s * 0.28f, s * 0.62f, s * 0.62f, s * 0.12f, bg);
    app_rect(cx - s * 0.28f, cy - s * 0.28f, s * 0.62f, s * 0.62f, s * 0.12f, c);
    app_rect(cx - s * 0.16f, cy - s * 0.16f, s * 0.62f, s * 0.62f, s * 0.12f, bg);
}

static void ic_sun(float cx, float cy, float s, uint32_t c) {
    int i;
    float r = s * 0.34f, th = s * 0.14f;
    app_dot(cx, cy, r, c);
    for (i = 0; i < 8; i++) {
        float a = (float)i * 45.0f * IC_D2R;
        app_line(cx + r * 1.45f * cosf(a), cy + r * 1.45f * sinf(a),
                 cx + r * 2.05f * cosf(a), cy + r * 2.05f * sinf(a), th, c);
    }
}

static void ic_moon(float cx, float cy, float s, uint32_t c, uint32_t bg) {
    app_dot(cx, cy, s * 0.44f, c);
    app_dot(cx + s * 0.24f, cy - s * 0.14f, s * 0.38f, bg);
}
