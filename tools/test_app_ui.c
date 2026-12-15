#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static int screen_w=1920, screen_h=1080;
static double dt=.05;
static void roundrect(float x,float y,float w,float h,float r,uint32_t c) {(void)x;(void)y;(void)w;(void)h;(void)r;(void)c;}
static void line(float x1,float y1,float x2,float y2,float th,uint32_t c) {(void)x1;(void)y1;(void)x2;(void)y2;(void)th;(void)c;}
static void text_scaled_color(const char *str,float x,float y,uint32_t c,float size) {assert(str);(void)x;(void)y;(void)c;(void)size;}
static int text_ink_width(const char *str) {return (int)strlen(str)*12;}
#include "game/app_ui.inc"
int main(void) {
    (void)app_back;

    /* Reset and draw should not crash. */
    app_reset();
    app_draw();
    assert(app_tab == 0);

    /* Ping updates over time. */
    float ping_before = app_ping;
    for (int i = 0; i < 100; i++) app_update();
    assert(app_ping != ping_before);

    /* Speed updates over time. */
    float speed_before = app_speed;
    for (int i = 0; i < 100; i++) app_update();
    assert(app_speed != speed_before);

    /* Tab switching via bottom bar tap. */
    /* Ping tab is at left half of tab bar. */
    app_touch(700, 1030, 0, 1); app_touch(700, 1030, 1, 1);
    assert(app_tab == 0);

    /* Speed tab is at right half of tab bar. */
    app_touch(1300, 1030, 0, 1); app_touch(1300, 1030, 1, 1);
    assert(app_tab == 1);

    /* Back to ping tab. */
    app_touch(700, 1030, 0, 1); app_touch(700, 1030, 1, 1);
    assert(app_tab == 0);

    /* Scrolling with inertia: drag down then release. */
    app_reset();
    app_touch(500, 500, 0, 1);          /* touch down */
    app_touch(500, 700, 2, 1);          /* drag down */
    app_touch(500, 700, 1, 1);          /* release */
    assert(app_scrolling == 1 || fabsf(app_scroll_vel) > 0.5f);

    /* Scroll decays over time (inertia). */
    float vel_before = fabsf(app_scroll_vel);
    for (int i = 0; i < 200; i++) app_update();
    assert(fabsf(app_scroll_vel) < vel_before);

    /* Draw in portrait mode (no crash). */
    screen_w = 1080; screen_h = 1920;
    app_reset();
    assert(app_tab == 0);
    app_draw();

    puts("Enjoer interface (ping/speed tabs, scroll inertia, tab switch): OK");
    return 0;
}
