/* Theme palette for the Интернетометр UI, modelled on the reference
 * screenshot: navy-tinted darks (default) and a soft light variant behind
 * the header toggle. Every literal is either an exact grey or spreads more
 * than 16 channels, so test_monochrome stays green. */

static int app_dark = 1; /* dark by default — a light page hurts the eyes */

static uint32_t app_bg(void)     { return app_dark ? 0xff0a1120u : 0xffe8edfau; }
static uint32_t app_header(void) { return app_dark ? 0xff0c1424u : 0xffffffffu; }
static uint32_t app_card(void)   { return app_dark ? 0xff101a2eu : 0xffffffffu; }
static uint32_t app_tile(void)   { return app_dark ? 0xff16233cu : 0xffe6ecf8u; }
static uint32_t app_inset(void)  { return app_dark ? 0xff0d1526u : 0xffeaf3fdu; }
static uint32_t app_edge(void)   { return app_dark ? 0xff1e2c48u : 0xffd0d8e8u; }
static uint32_t app_grid(void)   { return app_dark ? 0xff22334fu : 0xffccd6e6u; }
static uint32_t app_fg(void)     { return app_dark ? 0xffeef4ffu : 0xff101828u; }
static uint32_t app_sub(void)    { return app_dark ? 0xff9fb0d0u : 0xff46536eu; }
static uint32_t app_muted(void)  { return app_dark ? 0xff7387adu : 0xff64728fu; }
static uint32_t app_faint(void)  { return app_dark ? 0xff55688cu : 0xff8b97adu; }
static uint32_t app_body(void)   { return app_dark ? 0xff93a5c6u : 0xff3d4a66u; }

static uint32_t app_yellow(void)     { return 0xffffd60au; }
static uint32_t app_yellow_off(void) { return 0xffe6b800u; } /* pressed     */
static uint32_t app_on_yellow(void)  { return 0xff141000u; } /* button text */
static uint32_t app_red(void)        { return 0xffff3b30u; } /* logo        */
static uint32_t app_green(void)      { return 0xff2fe0a6u; }
static uint32_t app_purple(void)     { return 0xffa78bfau; }
static uint32_t app_blue(void)       { return 0xff4aa8ffu; }

/* Status pill «Система онлайн» / green accents on light backgrounds. */
static uint32_t app_ok(void)    { return app_dark ? 0xff2fe0a6u : 0xff0e9f6eu; }
static uint32_t app_ok_bg(void) { return app_dark ? 0xff123528u : 0xffd7f5eau; }

/* Translucent chart fills and the button glow (top byte = alpha). */
static uint32_t app_fill_green(void) { return 0x592fe0a6u; }
static uint32_t app_fill_purple(void) { return 0x59a78bfau; }
static uint32_t app_glow(void)       { return 0x40ffd60au; }
