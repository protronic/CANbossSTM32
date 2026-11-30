/**
 * Nur im nativen Port: Wahl der SocketCAN-Schnittstelle.
 */
#ifndef APP_NATIVE_H
#define APP_NATIVE_H

/** Vor app_canopen_init() aufrufen; ohne Aufruf gilt "can0". */
void app_canopen_set_interface(const char *name);

#endif /* APP_NATIVE_H */
