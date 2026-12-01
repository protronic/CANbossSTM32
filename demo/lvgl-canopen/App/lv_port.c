/**
 * LVGL auf dem STM32H5F5J-DK: Anzeige (LTDC, RGB565) und Touch ueber das BSP.
 *
 * LVGL zeichnet abschnittsweise in einen kleinen Puffer; flush_cb() kopiert die
 * Zeilen in den Bildspeicher, den der LTDC fortlaufend ausgibt.
 */
#include "lv_port.h"

#include <string.h>

#include "lvgl.h"
#include "main.h"
#include "stm32h5f5j_discovery_bus.h"
#include "stm32h5f5j_discovery_lcd.h"
#include "stm32h5f5j_discovery_ts.h"

#define DISPLAY_WIDTH   LCD_DEFAULT_WIDTH
#define DISPLAY_HEIGHT  LCD_DEFAULT_HEIGHT
#define BYTES_PER_PIXEL 2U
#define DRAW_LINES      34U /* ein Achtel der Anzeige */

static uint8_t draw_buffer[DISPLAY_WIDTH * DRAW_LINES * BYTES_PER_PIXEL] __attribute__((aligned(4)));
static bool touch_ok;

static void flush_cb(lv_display_t *display, const lv_area_t *area, uint8_t *px_map)
{
    uint8_t *frame = (uint8_t *)LCD_LAYER_0_ADDRESS;
    size_t line_bytes = (size_t)lv_area_get_width(area) * BYTES_PER_PIXEL;
    int32_t y;

    for (y = area->y1; y <= area->y2; y++) {
        size_t offset = (((size_t)y * DISPLAY_WIDTH) + (size_t)area->x1) * BYTES_PER_PIXEL;
        memcpy(frame + offset, px_map, line_bytes);
        px_map += line_bytes;
    }
    lv_display_flush_ready(display);
}

/**
 * Pixeltakt der Anzeige aus PLL2, ersetzt die Vorgabe (__weak) des BSP. Deren Werte
 * (M = 40, N = 129, R = 16) liegen mit dem HSE von 48 MHz ausserhalb der Spezifikation:
 * 1,2 MHz am Eingang bei gewaehltem Bereich 2 bis 4 MHz und 154,8 MHz am VCO bei
 * gewaehltem Bereich 192 bis 836 MHz. Rastet PLL2 damit nicht ein, bleibt die Anzeige
 * schwarz. Hier: 48 MHz / 24 = 2 MHz, x 116 = 232 MHz, / 24 = 9,67 MHz (wie die Vorgabe).
 */
HAL_StatusTypeDef MX_LTDC_ClockConfig(LTDC_HandleTypeDef *hltdc)
{
    RCC_PeriphCLKInitTypeDef clk = {0};

    (void)hltdc;
    clk.PeriphClockSelection = RCC_PERIPHCLK_LTDC;
    clk.LtdcClockSelection = RCC_LTDCCLKSOURCE_PLL2R;
    clk.PLL2.PLL2Source = RCC_PLL2_SOURCE_HSE;
    clk.PLL2.PLL2M = 24;
    clk.PLL2.PLL2N = 116;
    clk.PLL2.PLL2P = 2;
    clk.PLL2.PLL2Q = 2;
    clk.PLL2.PLL2R = 24;
    clk.PLL2.PLL2RGE = RCC_PLL2_VCIRANGE_1;
    clk.PLL2.PLL2VCOSEL = RCC_PLL2_VCORANGE_WIDE;
    clk.PLL2.PLL2FRACN = 0;
    clk.PLL2.PLL2ClockOut = RCC_PLL2_DIVR;

    return HAL_RCCEx_PeriphCLKConfig(&clk);
}

/**
 * Liest den Touch-Controller (ST1633I) bei jeder Abfrage direkt ueber I2C. BSP_TS_GetState()
 * liest nur, wenn die INT-Leitung im Augenblick der Abfrage gerade Low ist, und meldet sonst
 * "losgelassen": Im Abfragetakt von LVGL geht so der groesste Teil der Beruehrungen verloren.
 * Das Gueltig-Bit im Register des ersten Fingers zeigt den Zustand unabhaengig von INT.
 * Achsen wie im BSP bei TS_ORIENTATION_DEFAULT: Die Anzeige-X-Achse ist die Y-Achse des Controllers.
 * Der Controller zaehlt dabei entlang der langen Seite nur bis 272 und entlang der kurzen bis 480,
 * deshalb wird wie im BSP-Beispiel von ST (BSP_TS_Callback()) auf die Anzeige umgerechnet.
 */
static void touch_read_cb(lv_indev_t *indev, lv_indev_data_t *data)
{
    uint8_t reg[3];

    (void)indev;
    /* Ohne neue Koordinaten behaelt LVGL den letzten Punkt */
    data->state = LV_INDEV_STATE_RELEASED;
    if (!touch_ok || (BSP_I2C1_ReadReg(TS_I2C_ADDRESS, ST1633I_X0_H_REG, reg, sizeof reg) != BSP_ERROR_NONE)) {
        return;
    }
    if ((reg[0] & ST1633I_TD_STATUS_BIT_MASK) != 0U) {
        int32_t x = (int32_t)((((uint32_t)reg[0] & ST1633I_Y0_H_BIT_MASK) << 8) | reg[2]);
        int32_t y = (int32_t)((((uint32_t)reg[0] & ST1633I_X0_H_BIT_MASK) << 4) | reg[1]);

        x = (x * (int32_t)DISPLAY_WIDTH) / (int32_t)DISPLAY_HEIGHT;
        y = (y * (int32_t)DISPLAY_HEIGHT) / (int32_t)DISPLAY_WIDTH;
        data->point.x = LV_CLAMP(0, x, (int32_t)DISPLAY_WIDTH - 1);
        data->point.y = LV_CLAMP(0, y, (int32_t)DISPLAY_HEIGHT - 1);
        data->state = LV_INDEV_STATE_PRESSED;
    }
}

bool lv_port_init(void)
{
    TS_Init_t touch = {0};
    lv_display_t *display;
    lv_indev_t *indev;

    lv_init();
    lv_tick_set_cb(HAL_GetTick);

    /* Bildspeicher loeschen, bevor der LTDC ihn ausgibt */
    memset((void *)LCD_LAYER_0_ADDRESS, 0, DISPLAY_WIDTH * DISPLAY_HEIGHT * BYTES_PER_PIXEL);
    if (BSP_LCD_InitEx(0, LCD_ORIENTATION_LANDSCAPE, LCD_PIXEL_FORMAT_RGB565, DISPLAY_WIDTH, DISPLAY_HEIGHT)
        != BSP_ERROR_NONE) {
        return false;
    }
    (void)BSP_LCD_DisplayOn(0);

    display = lv_display_create(DISPLAY_WIDTH, DISPLAY_HEIGHT);
    lv_display_set_color_format(display, LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(display, draw_buffer, NULL, sizeof draw_buffer, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(display, flush_cb);

    /* Touch wird im Takt von LVGL abgefragt; ohne Touch laeuft die Anzeige trotzdem */
    touch.Width = DISPLAY_WIDTH;
    touch.Height = DISPLAY_HEIGHT;
    touch.Orientation = TS_ORIENTATION_DEFAULT;
    touch.Accuracy = 0;
    touch_ok = (BSP_TS_Init(0, &touch) == BSP_ERROR_NONE);

    indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, touch_read_cb);

    return true;
}
