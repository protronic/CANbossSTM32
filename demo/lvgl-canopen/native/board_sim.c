/**
 * LEDs und Taster des Boards im nativen Port: Die LEDs erscheinen als Zeile auf der
 * Konsole, sobald sich eine aendert; der Taster USER ist die Leertaste im Fenster.
 */
#include "stm32h5f5j_discovery.h"

#include <stdbool.h>
#include <stdio.h>

#include <SDL2/SDL.h>

static bool led_on[LEDn];

static void led_set(Led_TypeDef led, bool on)
{
    int i;

    if ((led >= LEDn) || (led_on[led] == on)) {
        return;
    }
    led_on[led] = on;

    printf("LED1..LED%d:", (int)LEDn);
    for (i = 0; i < (int)LEDn; i++) {
        printf(" %s", led_on[i] ? "an" : "aus");
    }
    printf("\n");
    fflush(stdout);
}

int32_t BSP_LED_Init(Led_TypeDef led)
{
    (void)led;
    return BSP_ERROR_NONE;
}

int32_t BSP_LED_On(Led_TypeDef led)
{
    led_set(led, true);
    return BSP_ERROR_NONE;
}

int32_t BSP_LED_Off(Led_TypeDef led)
{
    led_set(led, false);
    return BSP_ERROR_NONE;
}

int32_t BSP_PB_Init(Button_TypeDef button, ButtonMode_TypeDef mode)
{
    (void)button;
    (void)mode;
    return BSP_ERROR_NONE;
}

int32_t BSP_PB_GetState(Button_TypeDef button)
{
    /* Der Tastaturzustand folgt den SDL-Ereignissen, die der SDL-Treiber von LVGL abholt */
    const Uint8 *keys = SDL_GetKeyboardState(NULL);

    (void)button;
    return (int32_t)keys[SDL_SCANCODE_SPACE];
}
