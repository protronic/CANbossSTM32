/**
 * LVGL im nativen Port: Fenster und Maus ueber den SDL-Treiber von LVGL, in der
 * Groesse der Anzeige des STM32H5F5J-DK. Ersetzt App/lv_port.c.
 */
#include "lv_port.h"

#include <time.h>

#include "lvgl.h"

#define DISPLAY_WIDTH  480
#define DISPLAY_HEIGHT 272

static uint32_t tick_ms(void)
{
    struct timespec now;

    (void)clock_gettime(CLOCK_MONOTONIC, &now);
    return (uint32_t)(((uint64_t)now.tv_sec * 1000U) + ((uint64_t)now.tv_nsec / 1000000U));
}

bool lv_port_init(void)
{
    lv_display_t *display;

    lv_init();
    lv_tick_set_cb(tick_ms);

    display = lv_sdl_window_create(DISPLAY_WIDTH, DISPLAY_HEIGHT);
    if (display == NULL) {
        return false;
    }
    lv_sdl_window_set_title(display, "CANboss LVGL-/CANopen-Demo");

    /* Die Maus ist der Touch; ohne sie laeuft die Anzeige trotzdem */
    (void)lv_sdl_mouse_create();

    return true;
}
