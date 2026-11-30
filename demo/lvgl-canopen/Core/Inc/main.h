/**
 * Gemeinsamer Kopf der Demo. CANopenNode_STM32 (CO_driver_target.h, CO_app_STM32.c)
 * erwartet eine main.h, die die HAL einbindet.
 */
#ifndef MAIN_H
#define MAIN_H

#include "stm32h5xx_hal.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Haelt bei einem nicht behebbaren Fehler an (rote LED blinkt). */
void Error_Handler(void);

#ifdef __cplusplus
}
#endif

#endif /* MAIN_H */
