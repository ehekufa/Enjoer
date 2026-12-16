/* Drawing for the dark Интернетометр UI (included from app_ui.inc).
 * Layout is a single scrollable page (app_oy = -app_scroll) under a
 * fixed header. All coordinates are virtual 1920x1080 units. */

static const char *const app_browser =
#ifdef __ANDROID__
    "Enjoer 0.1 (Android)";
#else
    "Enjoer 0.1 (ПК)";
#endif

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
        (z[0] == '+' || z[0] == '-')) {
        snprintf(buf, n, "UTC%c%c:%c%c", z[0], z[1], z[3], z[4]);
    }
}

/* ---- Fixed header ----------------------------------------------------- */

static void draw_header(void) {
    app_rect(0, 0, vw, 110, 0, app_header());
    app_line(0, 111, vw, 111, 2, app_edge());
    app_dot(72, 55, 30, app_red());
    app_center(72, 55, "E", 0.7f, 0xffffffffu);
    app_text(124, 45, "Интернетометр", 0.72f, app_fg());
    app_right(1860, 47, "автономное демо", 0.46f, app_faint());
}

/* ---- Left column: user data ------------------------------------------- */

static void draw_user_data(void) {
    static const char *const labels[4] = {
        "IPv4-адрес", "Браузер", "Разрешение экрана", "Регион"};
    char res[48];
    const char *vals[4];
    int i;
    snprintf(res, sizeof res, "%d×%d, 24 бита", screen_w, screen_h);
    vals[0] = "203.0.113.42";
    vals[1] = app_browser;
    vals[2] = res;
    vals[3] = "не определён";
    app_text(90, 158, "ДАННЫЕ О ПОЛЬЗОВАТЕЛЕ", 0.5f, app_muted());
    for (i = 0; i < 4; i++) {
        float y = 214.0f + (float)i * 108.0f;
        app_text(90, y, labels[i], 0.44f, app_faint());
        app_text(90, y + 36, vals[i], 0.6f, app_fg());
    }
}

/* ---- Right column: speed test ----------------------------------------- */

static void draw_speed_section(void) {
    static const char *const para[4] = {
        "Входящее соединение определяет, как быстро открываются сайты",
        "и скачиваются файлы. Исходящее отвечает за отправку данных",
        "из устройства в сеть. Нажмите «Измерить», чтобы проверить",
        "скорость и задержку соединения."};
    static const char *const clabels[3] = {"Входящее", "Исходящее", "Пинг"};
    static const char *const cunits[3] = {"Мбит/с", "Мбит/с", "мс"};
    static const float cxs[3] = {1000.0f, 1290.0f, 1580.0f};
    const char *cvals[3];
    char b1[32], b2[32], b3[32], sc[48];
    int active = app_phase == PH_PING || app_phase == PH_DOWN || app_phase == PH_UPLOAD;
    uint32_t btn_bg, btn_fg;
    const char *btn_label;
    int i;

    app_text(1000, 158, "СКОРОСТЬ ИНТЕРНЕТА", 0.5f, app_muted());
    for (i = 0; i < 4; i++)
        app_text(1000, 212.0f + (float)i * 46.0f, para[i], 0.52f, app_gray(152));

    /* Buttons: yellow when ready, quiet when measuring. */
    if (active) {
        btn_bg = app_card2();
        btn_fg = app_sub();
        btn_label = "Измеряю…";
    } else {
        btn_bg = app_btn_pressed ? app_yellow_off() : app_yellow();
        btn_fg = app_gray(21);
        btn_label = app_res_valid ? "Измерить снова" : "Измерить";
    }
    app_rect(app_btn_x, app_btn_y, app_btn_w, app_btn_h, 20, btn_bg);
    app_center(app_btn_x + app_btn_w * 0.5f, app_btn_y + app_btn_h * 0.5f,
               btn_label, 0.66f, btn_fg);

    /* Phase progress under the button. */
    if (active) {
        float t = app_phase_t;
        float frac;
        if (app_phase == PH_DOWN)
            t += PH_DUR_PING;
        else if (app_phase == PH_UPLOAD)
            t += PH_DUR_PING + PH_DUR_DOWN;
        frac = clampf(t / (PH_DUR_PING + PH_DUR_DOWN + PH_DUR_UP), 0.0f, 1.0f);
        app_rect(1000, 562, 340, 10, 5, app_card2());
        if (frac > 0.01f)
            app_rect(1000, 562, 340 * frac, 10, 5, app_yellow());
    }

    /* Result cards: fill in progressively while the test runs. */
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
    cvals[0] = b2; /* Входящее = download */
    cvals[1] = b3; /* Исходящее = upload  */
    cvals[2] = b1; /* Пинг                */
    for (i = 0; i < 3; i++) {
        app_rect(cxs[i], 612, 250, 160, 16, app_card());
        app_text(cxs[i] + 18, 628, clabels[i], 0.4f, app_muted());
        app_center(cxs[i] + 125, 698, cvals[i], 1.15f, app_fg());
        app_center(cxs[i] + 125, 742, cunits[i], 0.38f, app_faint());
    }

    /* Verdict: 5-dot score + recommendation (Yandex-style). */
    for (i = 0; i < 5; i++)
        app_dot(1009.0f + (float)i * 30.0f, 806, 9,
                (app_res_valid && i < app_score_v) ? app_yellow() : app_edge());
    if (app_res_valid) {
        snprintf(sc, sizeof sc, "Оценка %d из 5", app_score_v);
        app_text(1160, 799, sc, 0.5f, app_sub());
        app_text(1000, 848, app_verdict(), 0.55f, app_fg());
    } else {
        app_text(1160, 799, "Скорость не измерена", 0.5f, app_muted());
    }
}

/* ---- Chart ------------------------------------------------------------- */

static void draw_chart(void) {
    static const float grid_v[3] = {150.0f, 75.0f, 0.0f};
    const float px0 = 240, px1 = 1790, py0 = 1012, py1 = 1216;
    char b[16];
    int i;

    app_rect(90, 920, 1740, 340, 18, app_header());
    app_text(130, 954, "ГРАФИК СКОРОСТИ, МБИТ/С", 0.46f, app_muted());
    for (i = 0; i < 3; i++) {
        float y = py1 - (grid_v[i] / 150.0f) * (py1 - py0);
        snprintf(b, sizeof b, "%.0f", grid_v[i]);
        app_line(px0, y, px1, y, 2, app_gray(38));
        app_right(222, y - 8, b, 0.36f, app_faint());
    }
    app_text(240, 1224, "давнее значение", 0.34f, app_faint());
    app_right(1790, 1224, "сейчас", 0.34f, app_faint());

    if (app_chart_n == 0) {
        app_center(1015, 1092, "Нажмите «Измерить», чтобы построить график",
                   0.5f, app_faint());
        return;
    }
    for (i = 0; i < app_chart_n; i++) {
        float x = px0 + (float)i * ((px1 - px0) / (float)(CHART_N - 1));
        float y = py1 - clampf(app_chart[i] / 150.0f, 0.0f, 1.0f) * (py1 - py0);
        if (i == 0) {
            app_dot(x, y, 6, app_yellow());
        } else {
            float xp = px0 + (float)(i - 1) * ((px1 - px0) / (float)(CHART_N - 1));
            float yp = py1 - clampf(app_chart[i - 1] / 150.0f, 0.0f, 1.0f) * (py1 - py0);
            app_line(xp, yp, x, y, 5, app_yellow());
        }
    }
}

/* ---- Technical information --------------------------------------------- */

static void draw_tech(void) {
    static const char *const labels[10] = {
        "Приложение", "Дата", "Время", "Часовой пояс", "IPv4-адрес",
        "Разрешение экрана", "Скорость входящего", "Скорость исходящего",
        "ID измерения", "JavaScript"};
    char date[32], timebuf[32], tz[32], res[48], dn[48], up[48];
    const char *vals[10];
    int i;

    app_text(90, 1330, "ТЕХНИЧЕСКАЯ ИНФОРМАЦИЯ", 0.5f, app_muted());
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
        float y = 1386.0f + (float)i * 64.0f;
        app_text(90, y, labels[i], 0.46f, app_muted());
        app_text(640, y, vals[i], 0.46f, app_fg());
    }
    app_text(90, 2030, "Измерение моделируется локально — данные не покидают устройство.",
             0.44f, app_faint());
}

/* ---- Entry point -------------------------------------------------------- */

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
