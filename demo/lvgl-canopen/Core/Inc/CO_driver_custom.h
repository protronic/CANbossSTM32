/**
 * Anpassung der CANopenNode-Konfiguration an das Objektverzeichnis des Demo-IO
 * (wird von CO_driver_target.h eingebunden, weil CO_DRIVER_CUSTOM definiert ist).
 */
#ifndef CO_DRIVER_CUSTOM_H
#define CO_DRIVER_CUSTOM_H

/* Das Demo-IO ueberwacht keine anderen Knoten: kein 0x1016 im Objektverzeichnis */
#define CO_CONFIG_HB_CONS 0

#endif /* CO_DRIVER_CUSTOM_H */
