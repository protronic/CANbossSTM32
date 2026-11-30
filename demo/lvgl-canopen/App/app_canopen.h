/**
 * CANopen-Anbindung der Demo (Demo-IO, CANopenNode v4 auf FDCAN).
 */
#ifndef APP_CANOPEN_H
#define APP_CANOPEN_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** NMT-Zustand fuer die Anzeige */
typedef enum {
    APP_CANOPEN_OFFLINE = 0,     /**< Stack nicht gestartet oder CAN-Fehler bei der Initialisierung */
    APP_CANOPEN_INITIALIZING,
    APP_CANOPEN_PRE_OPERATIONAL,
    APP_CANOPEN_OPERATIONAL,
    APP_CANOPEN_STOPPED
} app_canopen_state_t;

/** Startet CAN und den CANopen-Stack. Liefert false, wenn das nicht gelingt. */
bool app_canopen_init(void);

/** Zyklisch aus der Hauptschleife aufrufen. */
void app_canopen_process(void);

app_canopen_state_t app_canopen_state(void);
uint8_t app_canopen_node_id(void);
uint16_t app_canopen_bitrate_kbit(void);

/** true, solange der CAN-Controller Fehler meldet (Warning, Passive oder Bus-Off) */
bool app_canopen_bus_error(void);

/**
 * Zugriff auf OD_RAM / OD_PERSIST_COMM aus der Hauptschleife klammern
 * (sperrt die CANopen-Verarbeitung im Interrupt). Nur kurz halten, nicht schachteln.
 */
void app_canopen_od_lock(void);
void app_canopen_od_unlock(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_CANOPEN_H */
