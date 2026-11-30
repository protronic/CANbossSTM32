/**
 * LVGL auf dem STM32H5F5J-DK: Anzeige (LTDC, RGB565) und Touch ueber das BSP.
 */
#ifndef LV_PORT_H
#define LV_PORT_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Initialisiert LVGL, Anzeige und Touch. Liefert false, wenn die Anzeige nicht startet. */
bool lv_port_init(void);

#ifdef __cplusplus
}
#endif

#endif /* LV_PORT_H */
