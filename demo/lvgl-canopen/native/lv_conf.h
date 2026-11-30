/**
 * LVGL-Konfiguration des nativen Ports: die der Demo (Core/Inc/lv_conf.h), dazu der
 * SDL-Treiber von LVGL fuer Fenster und Maus.
 */
#ifndef LV_CONF_NATIVE_H
#define LV_CONF_NATIVE_H

#include "../Core/Inc/lv_conf.h"

/* Zeiger sind auf dem Rechner doppelt so gross wie auf dem Board */
#undef LV_MEM_SIZE
#define LV_MEM_SIZE (256 * 1024)

#define LV_USE_SDL 1

#endif /* LV_CONF_NATIVE_H */
