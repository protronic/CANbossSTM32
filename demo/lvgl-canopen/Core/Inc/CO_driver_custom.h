/**
 * Anpassung der CANopenNode-Konfiguration an das Objektverzeichnis des Demo-IO
 * (wird von CO_driver_target.h eingebunden, weil CO_DRIVER_CUSTOM definiert ist).
 */
#ifndef CO_DRIVER_CUSTOM_H
#define CO_DRIVER_CUSTOM_H

/* Das Demo-IO ueberwacht keine anderen Knoten: kein 0x1016 im Objektverzeichnis */
#define CO_CONFIG_HB_CONS 0

/*
 * Ohne Fehlerhistorie: kein 0x1003 im Objektverzeichnis. Mit der Vorgabe von CANopenNode
 * (CO_CONFIG_EM_HISTORY) lehnt CO_EM_init() den fehlenden Eintrag ab und der Stack bleibt
 * uninitialisiert. Gleiche Einstellung wie im nativen Port (native/CO_driver_custom.h).
 */
#define CO_CONFIG_EM                                                                                                   \
    (CO_CONFIG_EM_PRODUCER | CO_CONFIG_EM_PROD_CONFIGURABLE | CO_CONFIG_EM_PROD_INHIBIT                                \
     | CO_CONFIG_GLOBAL_FLAG_TIMERNEXT)

#endif /* CO_DRIVER_CUSTOM_H */
