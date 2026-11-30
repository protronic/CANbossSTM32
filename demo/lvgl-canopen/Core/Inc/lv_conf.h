/**
 * LVGL-Konfiguration der Demo (protronic/lvgl).
 * Nur Abweichungen von den Vorgaben; alles andere kommt aus lv_conf_internal.h.
 */
#ifndef LV_CONF_H
#define LV_CONF_H

/* Anzeige: RK043FN48H, 480 x 272, RGB565 ueber LTDC */
#define LV_COLOR_FORMAT_DEFAULT LV_COLOR_FORMAT_RGB565

/* Speicher: eigener LVGL-Heap, kein malloc */
#define LV_USE_STDLIB_MALLOC  LV_STDLIB_BUILTIN
#define LV_USE_STDLIB_STRING  LV_STDLIB_BUILTIN
#define LV_USE_STDLIB_SPRINTF LV_STDLIB_BUILTIN
#define LV_MEM_SIZE           (96 * 1024)

/* Ohne Betriebssystem, Zeitbasis ist HAL_GetTick() (siehe lv_port.c) */
#define LV_USE_OS          LV_OS_NONE
#define LV_DEF_REFR_PERIOD 33
#define LV_DPI_DEF         130

/* Nur Software-Renderer */
#define LV_USE_DRAW_SW       1
#define LV_DRAW_SW_COMPLEX   1
#define LV_USE_DRAW_DMA2D    0
#define LV_USE_ST_LTDC       0

#define LV_USE_LOG    0
#define LV_USE_ASSERT_NULL   1
#define LV_USE_ASSERT_MALLOC 1

/* Schriften: aus od/meta_glyphs.txt erzeugt (od/regenerate.sh), siehe AGENTS.md "Fonts" */
#define LV_FONT_MONTSERRAT_14 0
#define LV_FONT_CUSTOM_DECLARE LV_FONT_DECLARE(ui_font_16) LV_FONT_DECLARE(ui_font_22)
#define LV_FONT_DEFAULT        &ui_font_16

#define LV_USE_THEME_DEFAULT     1
#define LV_THEME_DEFAULT_DARK    0
#define LV_THEME_DEFAULT_GROW    0

/* Nicht benoetigt */
#define LV_BUILD_EXAMPLES 0
#define LV_BUILD_DEMOS    0
#define LV_USE_SYSMON     0
#define LV_USE_THORVG_INTERNAL 0
#define LV_USE_VECTOR_GRAPHIC  0
#define LV_USE_LOTTIE     0
#define LV_USE_SVG        0

#endif /* LV_CONF_H */
