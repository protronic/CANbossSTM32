/**
 * Nativer Port der CANopen-/LVGL-Demo fuer Linux: Ablauf wie Core/Src/main.c, die
 * Anzeige ist ein SDL-Fenster, der CAN-Bus eine SocketCAN-Schnittstelle.
 *
 *   lvgl-canopen-demo-native [Schnittstelle]     (Vorgabe: can0)
 */
#include <stdio.h>
#include <stdlib.h>

#include "app_canopen.h"
#include "app_native.h"
#include "demo_io.h"
#include "lv_port.h"
#include "lvgl.h"
#include "ui.h"

/** Takt fuer Prozessabbild und Wertanzeige */
#define UPDATE_PERIOD_MS 100U

int main(int argc, char *argv[])
{
    uint32_t last_update;

    if (argc > 1) {
        app_canopen_set_interface(argv[1]);
    }

    demo_io_init();
    if (!lv_port_init()) {
        fprintf(stderr, "Anzeige (SDL) startet nicht\n");
        return EXIT_FAILURE;
    }

    /* Ohne CAN laeuft die Anzeige weiter; die Kopfzeile zeigt den Zustand */
    (void)app_canopen_init();
    ui_init();

    /* Endet mit dem Schliessen des Fensters (SDL-Treiber von LVGL) */
    last_update = lv_tick_get();
    while (1) {
        uint32_t now = lv_tick_get();

        /* wartet bis zu 1 ms auf CAN-Nachrichten und gibt damit den Takt der Schleife vor */
        app_canopen_process();

        if ((now - last_update) >= UPDATE_PERIOD_MS) {
            demo_io_process(now - last_update);
            last_update = now;
            ui_update();
        }

        (void)lv_timer_handler();
    }
}
