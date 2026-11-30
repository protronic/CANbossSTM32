/**
 * Prozessabbild des Demo-IO: Ausgaenge auf die LEDs des Boards, Eingaenge simuliert.
 */
#ifndef DEMO_IO_H
#define DEMO_IO_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void demo_io_init(void);

/** Zyklisch aus der Hauptschleife aufrufen, elapsed_ms ist die Zeit seit dem letzten Aufruf. */
void demo_io_process(uint32_t elapsed_ms);

#ifdef __cplusplus
}
#endif

#endif /* DEMO_IO_H */
