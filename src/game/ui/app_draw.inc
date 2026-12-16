/* Drawing for the Интернетометр UI, modelled on the reference screenshot:
 * navy cards with icon rows, a glowing yellow CTA, coloured result cards
 * with sparklines, and a two-series chart. Included from app_ui.inc;
 * coordinates are virtual 1920x1080 units. */

#include "icons.inc"
#include "app_chart.inc"

static const char *const app_browser =
#ifdef __ANDROID__
    "Enjoer 0.1 (Android)";
#else
    "Enjoer 0.1 (ПК)";
#endif

/* Card with a 1.5px hairline border. */
static void app_panel(float x, float y, float w, float h, float r) {
    app_rect(x, y, w, h, r, app_edge());
    app_rect(x + 1.5f, y + 1.5f, w - 3.0f, h - 3.0f, r - 1.5f, app_card());
}

static void app_clock(char *buf, size_t n, const char *fmt) {
    time_t t = (time_t)ds_wall_clock();
    struct tm *tmv = localtime(&t);
    buf[0] = '\0';
    if (tmv)
        strftime(buf, n, fmt, tmv);
}

static void app_tz(char *buf, size_t n) {
    char z[16];
    time_t t = (time_t)ds_wall_clock();
    struct tm *tmv = localtime(&t);
    strcpy(buf, "UTC");
    if (tmv && strftime(z, sizeof z, "%z", tmv) == 5 &&
        (z[0] == '+' || z[0] == '-'))
        snprintf(buf, n, "UTC%c%c:%c%c", z[0], z[1], z[3], z[4]);
}

/* ---- Fixed header ------------------------------------------------------ */

static void draw_header(void) {
    float tw, cx;
    app_rect(0, 0, vw, 118, 0, app_header());
    app_line(0, 119, vw, 119, 2, app_edge());
    app_dot(80, 59, 30, app_red());
    app_center(80, 59, "E", 0.72f, 0xffffffffu);
    app_text(128, 26, "Интернетометр", 0.74f, app_fg());
    app_text(128, 74, "Проверьте скорость и качество интернета", 0.44f, app_muted());

    /* Theme toggle: yellow knob follows the active side (moon = dark). */
    app_rect(app_toggle_x, app_toggle_y, app_toggle_w, app_toggle_h, 22, app_tile());
    if (app_dark) {
        cx = app_toggle_x + app_toggle_w - 22.0f;
        app_dot(cx, app_toggle_y + 22.0f, 18, app_yellow());
        ic_moon(cx, app_toggle_y + 22.0f, 22, app_on_yellow(), app_yellow());
        ic_sun(app_toggle_x + 22.0f, app_toggle_y + 22.0f, 17, app_sub());
    } else {
        cx = app_toggle_x + 22.0f;
        app_dot(cx, app_toggle_y + 22.0f, 18, app_yellow());
        ic_sun(cx, app_toggle_y + 22.0f, 17, app_on_yellow());
        ic_moon(app_toggle_x + app_toggle_w - 22.0f, app_toggle_y + 22.0f, 19,
                app_sub(), app_tile());
    }

    /* Status: green dot + «Автономное демо». */
    tw = (float)text_ink_width("Автономное демо") * 0.46f * app_scale();
    app_right(1856, 51, "Автономное демо", 0.46f, app_sub());
    app_dot(1856.0f - tw - 16.0f, 59, 6, app_ok());
}

/* ---- Left card: user data ---------------------------------------------- */

static void draw_user_data(void) {
    static const char *const labels[4] = {
        "IP-адрес", "Браузер", "Разрешение экрана", "Регион"};
    char res[48];
    const char *vals[4];
    float ys[4];
    int i;

    snprintf(res, sizeof res, "%d×%d, 24 бита", screen_w, screen_h);
    vals[0] = "203.0.113.42";
    vals[1] = app_browser;
    vals[2] = res;
    vals[3] = "не определён";
    ys[0] = 232.0f;
    ys[1] = 348.0f;
    ys[2] = 464.0f;
    ys[3] = 580.0f;

    app_panel(64, 146, 580, 564, 22);
    ic_person(106, 190, 30, app_yellow());
    app_text(140, 178, "ДАННЫЕ О ПОЛЬЗОВАТЕЛЕ", 0.56f, app_fg());
    for (i = 0; i < 4; i++) {
        float y = ys[i];
        void (*icon)(float, float, float, uint32_t) =
            i == 0 ? ic_globe : i == 1 ? ic_android : i == 2 ? ic_monitor : ic_pin;
        app_rect(88, y, 532, 100, 16, app_tile());
        app_rect(104, y + 22, 56, 56, 14, app_inset());
        icon(132, y + 50, 30, app_sub());
        app_text(180, y + 20, labels[i], 0.44f, app_muted());
        app_text(180, y + 52, vals[i], 0.62f, app_fg());
        if (i == 0)
            ic_copy(588, y + 50, 26, app_faint(), app_tile());
        else
            ic_chevron(594, y + 50, 26, app_faint());
    }
}

/* ---- Right card: speed test -------------------------------------------- */

static void result_card(float x, float y, float w, float h, uint32_t accent,
                        void (*icon)(float, float, float, uint32_t),
                        const char *label, const char *value, const char *unit,
                        const float *hist, int hist_n) {
    float vwid;
    app_rect(x, y, w, h, 18, accent);
    app_rect(x + 2, y + 2, w - 4.0f, h - 4.0f, 16, app_card());
    app_rect(x + 16, y + 14, 48, 48, 12, app_inset());
    icon(x + 40, y + 38, 26, accent);
    app_text(x + 78, y + 24, label, 0.44f, app_sub());
    app_text(x + 18, y + 62, value, 1.35f, app_fg());
    vwid = (float)text_ink_width(value) * 1.35f * app_scale();
    app_text(x + 18 + vwid + 12, y + 80, unit, 0.44f, app_sub());
    draw_spark(hist, hist_n, x + 18, x + w - 18, y + 100, y + 128, accent);
}

static void draw_speed_section(void) {
    static const char *const para[3] = {
        "Входящее соединение определяет, как быстро открываются сайты и",
        "скачиваются файлы. Исходящее отвечает за отправку данных из",
        "устройства в сеть. Нажмите «Измерить», чтобы проверить связь."};
    const char *btn_label;
    uint32_t btn_bg, btn_fg, btn_icon_c;
    char b1[32], b2[32], b3[32], sc[48];
    int active = app_phase == PH_PING || app_phase == PH_DOWN || app_phase == PH_UPLOAD;
    int i, tw;
    float textw, group, start, tcx, pill_w;

    app_panel(680, 146, 1176, 564, 22);
    ic_gauge(722, 190, 34, app_yellow());
    app_text(760, 178, "СКОРОСТЬ ИНТЕРНЕТА", 0.56f, app_fg());

    /* Badge «Система онлайн». */
    tw = text_ink_width("Система онлайн");
    pill_w = (float)tw * 0.44f * app_scale() + 52.0f;
    app_rect(1820.0f - pill_w, 172, pill_w, 36, 18, app_ok_bg());
    app_dot(1820.0f - pill_w + 18.0f, 190, 5, app_ok());
    app_text(1820.0f - pill_w + 32.0f, 181, "Система онлайн", 0.44f, app_ok());

    for (i = 0; i < 3; i++)
        app_text(716, 236.0f + (float)i * 38.0f, para[i], 0.52f, app_body());

    /* Glow + CTA button. */
    if (active) {
        btn_bg = app_tile();
        btn_fg = app_sub();
        btn_icon_c = app_sub();
        btn_label = "Измеряю…";
    } else {
        btn_bg = app_btn_pressed ? app_yellow_off() : app_yellow();
        btn_fg = app_on_yellow();
        btn_icon_c = app_on_yellow();
        btn_label = app_res_valid ? "Измерить снова" : "Измерить";
        app_rect(app_btn_x - 8, app_btn_y - 8, app_btn_w + 16, app_btn_h + 16,
                 34, app_glow());
    }
    app_rect(app_btn_x, app_btn_y, app_btn_w, app_btn_h, 26, btn_bg);
    textw = (float)text_ink_width(btn_label) * 0.68f * app_scale();
    group = 34.0f + 16.0f + textw;
    start = app_btn_x + app_btn_w * 0.5f - group * 0.5f;
    tcx = start + 50.0f + textw * 0.5f;
    ic_gauge(start + 17.0f, app_btn_y + app_btn_h * 0.5f, 30, btn_icon_c);
    app_center(tcx, app_btn_y + app_btn_h * 0.5f, btn_label, 0.68f, btn_fg);

    /* Phase progress. */
    if (active) {
        float t = app_phase_t, frac;
        if (app_phase == PH_DOWN)
            t += PH_DUR_PING;
        else if (app_phase == PH_UPLOAD)
            t += PH_DUR_PING + PH_DUR_DOWN;
        frac = clampf(t / (PH_DUR_PING + PH_DUR_DOWN + PH_DUR_UP), 0.0f, 1.0f);
        app_rect(app_btn_x, 470, app_btn_w, 8, 4, app_inset());
        if (frac > 0.01f)
            app_rect(app_btn_x, 470, app_btn_w * frac, 8, 4, app_yellow());
    }

    /* Result cards with per-metric sparklines. */
    if (app_have_ping)
        snprintf(b1, sizeof b1, "%.0f", app_res_ping);
    else if (app_phase == PH_PING)
        snprintf(b1, sizeof b1, "%.0f", app_ping);
    else
        strcpy(b1, "—");
    if (app_have_down)
        snprintf(b2, sizeof b2, "%.0f", app_res_down);
    else if (app_phase == PH_DOWN)
        snprintf(b2, sizeof b2, "%.0f", app_speed);
    else
        strcpy(b2, "—");
    if (app_have_up)
        snprintf(b3, sizeof b3, "%.0f", app_res_up);
    else if (app_phase == PH_UPLOAD)
        snprintf(b3, sizeof b3, "%.0f", app_up);
    else
        strcpy(b3, "—");
    result_card(716, 494, 354, 142, app_green(), ic_down, "Входящее",
                b2, "Мбит/с", hist_down, hist_down_n);
    result_card(1090, 494, 354, 142, app_purple(), ic_up, "Исходящее",
                b3, "Мбит/с", hist_up, hist_up_n);
    result_card(1464, 494, 354, 142, app_blue(), ic_target, "Пинг",
                b1, "мс", hist_ping, hist_ping_n);

    /* 5-dot score + recommendation. */
    for (i = 0; i < 5; i++)
        app_dot(725.0f + (float)i * 30.0f, 660, 9,
                (app_res_valid && i < app_score_v) ? app_yellow() : app_inset());
    if (app_res_valid) {
        snprintf(sc, sizeof sc, "Оценка %d из 5", app_score_v);
        app_text(878, 651, sc, 0.46f, app_sub());
        ic_bolt(730, 692, 26, app_yellow());
        app_text(754, 683, app_verdict(), 0.54f, app_fg());
    } else {
        app_text(878, 651, "Скорость не измерена", 0.46f, app_muted());
    }
}

/* ---- Technical information ---------------------------------------------- */

static void draw_tech(void) {
    static const char *const labels[10] = {
        "Приложение", "Дата", "Время", "Часовой пояс", "IP-адрес",
        "Разрешение экрана", "Скорость входящего", "Скорость исходящего",
        "ID измерения", "JavaScript"};
    char date[32], timebuf[32], tz[32], res[48], dn[48], up[48];
    const char *vals[10];
    int i;

    app_text(64, 1140, "ТЕХНИЧЕСКАЯ ИНФОРМАЦИЯ", 0.5f, app_muted());
    app_clock(date, sizeof date, "%d.%m.%Y");
    app_clock(timebuf, sizeof timebuf, "%H:%M");
    app_tz(tz, sizeof tz);
    snprintf(res, sizeof res, "%d×%d, 24 бита", screen_w, screen_h);
    if (app_have_down)
        snprintf(dn, sizeof dn, "%.0f Мбит/с", app_res_down);
    else
        strcpy(dn, "скорость не измерена");
    if (app_have_up)
        snprintf(up, sizeof up, "%.0f Мбит/с", app_res_up);
    else
        strcpy(up, "скорость не измерена");
    vals[0] = "Enjoer 0.1";
    vals[1] = date;
    vals[2] = timebuf;
    vals[3] = tz;
    vals[4] = "203.0.113.42";
    vals[5] = res;
    vals[6] = dn;
    vals[7] = up;
    vals[8] = app_id[0] ? app_id : "—";
    vals[9] = "не применимо (нативное приложение)";
    for (i = 0; i < 10; i++) {
        float y = 1196.0f + (float)i * 62.0f;
        app_text(64, y, labels[i], 0.46f, app_muted());
        app_text(610, y, vals[i], 0.46f, app_fg());
    }
    app_text(64, 1830, "Измерение моделируется локально — данные не покидают устройство.",
             0.44f, app_faint());
}

/* ---- Entry point --------------------------------------------------------- */

static void app_draw(void) {
    app_oy = 0.0f;
    app_rect(0, 0, vw, vh, 0, app_bg());
    app_oy = -app_scroll;
    draw_user_data();
    draw_speed_section();
    draw_chart();
    draw_tech();
    app_oy = 0.0f;
    draw_header();
}
