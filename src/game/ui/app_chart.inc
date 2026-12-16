/* Speed chart (two series with translucent area fills) and the small
 * sparklines inside the result cards. Included from app_draw.inc; the
 * app_* coordinate helpers and chart history arrays live in app_ui.inc. */

#define CHART_MAX 180.0f /* Мбит/с top of the Y axis, like the reference */

/* Y of a sample series at fraction f in [0,1] of the plot height. */
static float series_y(const float *a, int n, float f, float py0, float py1) {
    float t, v;
    int i;
    if (n <= 0)
        return py1;
    t = (n == 1) ? 0.0f : f * (float)(n - 1);
    if (t > (float)(n - 1))
        t = (float)(n - 1);
    i = (int)t;
    if (i >= n)
        i = n - 1;
    v = a[i];
    if (i + 1 < n)
        v += (a[i + 1] - a[i]) * (t - (float)i);
    if (!(v >= 0.0f))
        v = 0.0f;
    if (v > CHART_MAX)
        v = CHART_MAX;
    return py1 - (v / CHART_MAX) * (py1 - py0);
}

/* Sparkline inside a result card: auto-scaled polyline in `c`. */
static void draw_spark(const float *a, int n, float x0, float x1,
                       float y0, float y1, uint32_t c) {
    float vmax = 1.0f, span = y1 - y0;
    int i;
    if (n <= 0 || span <= 0.0f)
        return;
    for (i = 0; i < n; i++)
        if (a[i] > vmax)
            vmax = a[i];
    if (n == 1) {
        app_dot(x0, y1 - (a[0] / vmax) * span * 0.92f - span * 0.04f, 4.0f, c);
        return;
    }
    for (i = 1; i < n; i++) {
        float fa = (float)(i - 1) / (float)(n - 1), fb = (float)i / (float)(n - 1);
        float xa = x0 + fa * (x1 - x0), xb = x0 + fb * (x1 - x0);
        float ya = y1 - (a[i - 1] / vmax) * span * 0.92f - span * 0.04f;
        float yb = y1 - (a[i] / vmax) * span * 0.92f - span * 0.04f;
        app_line(xa, ya, xb, yb, 3.0f, c);
    }
}

static void draw_chart(void) {
    const float card_x = 64, card_y = 746, card_w = 1792, card_h = 340;
    const float px0 = 170, px1 = 1820, py0 = 830, py1 = 1040;
    const char *legend[2] = {"Входящее", "Исходящее"};
    uint32_t lcol[2];
    char b[16];
    int i, k;

    lcol[0] = app_green();
    lcol[1] = app_purple();
    app_rect(card_x, card_y, card_w, card_h, 20, app_card());
    app_rect(card_x, card_y, card_w, card_h, 20, app_edge()); /* hairline */
    app_rect(card_x + 1, card_y + 1, card_w - 2, card_h - 2, 19, app_card());
    ic_bars(card_x + 44, card_y + 40, 30, app_yellow());
    app_text(card_x + 74, card_y + 30, "ГРАФИК СКОРОСТИ, МБИТ/С", 0.5f, app_sub());

    /* Legend, top-right: ● Входящее  ● Исходящее */
    {
        float r = card_x + card_w - 40;
        float w1 = (float)text_ink_width(legend[1]) * 0.46f * app_scale();
        float w0 = (float)text_ink_width(legend[0]) * 0.46f * app_scale();
        float t2r = r - w1 - 44.0f;
        app_right(r, card_y + 33, legend[1], 0.46f, app_sub());
        app_dot(r - w1 - 16.0f, card_y + 41, 6, lcol[1]);
        app_right(t2r, card_y + 33, legend[0], 0.46f, app_sub());
        app_dot(t2r - w0 - 16.0f, card_y + 41, 6, lcol[0]);
    }

    /* Dashed grid + Y labels 0..180. */
    for (k = 0; k < 4; k++) {
        float y = py0 + (float)k * ((py1 - py0) / 3.0f);
        float v = CHART_MAX - (float)k * (CHART_MAX / 3.0f);
        snprintf(b, sizeof b, "%.0f", v);
        for (float x = px0; x < px1; x += 18.0f)
            app_line(x, y, x + 9.0f > px1 ? px1 : x + 9.0f, y, 2, app_grid());
        app_right(150, y - 8, b, 0.42f, app_faint());
    }

    /* Series: translucent vertical bars (area fill) + solid polyline. */
    for (k = 0; k < 2; k++) {
        const float *a = k == 0 ? chart_down : chart_up;
        int n = k == 0 ? chart_down_n : chart_up_n;
        uint32_t line_c = k == 0 ? app_green() : app_purple();
        uint32_t fill_c = k == 0 ? app_fill_green() : app_fill_purple();
        float x;
        if (n <= 0)
            continue;
        for (x = px0; x < px1; x += 7.0f) {
            float f = (x - px0) / (px1 - px0);
            float y = series_y(a, n, f, py0, py1);
            if (y < py1 - 0.5f)
                app_rect(x, y, 7.0f, py1 - y, 0, fill_c);
        }
        if (n == 1) {
            app_dot(px0, series_y(a, n, 0.0f, py0, py1), 6, line_c);
        } else {
            for (i = 1; i < n; i++) {
                float fa = (float)(i - 1) / (float)(n - 1), fb = (float)i / (float)(n - 1);
                app_line(px0 + fa * (px1 - px0), series_y(a, n, fa, py0, py1),
                         px0 + fb * (px1 - px0), series_y(a, n, fb, py0, py1),
                         5.0f, line_c);
            }
        }
    }

    if (chart_down_n <= 0 && chart_up_n <= 0)
        app_center((px0 + px1) * 0.5f, (py0 + py1) * 0.5f - 8,
                   "Нажмите «Измерить», чтобы построить график", 0.52f, app_faint());
    app_text(px0, py1 + 18, "начало теста", 0.4f, app_faint());
    app_right(px1, py1 + 18, "сейчас", 0.4f, app_faint());
}
