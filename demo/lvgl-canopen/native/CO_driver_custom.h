/**
 * Anpassung der CANopenNode-Konfiguration an das Objektverzeichnis des Demo-IO
 * (wird von CO_driver_target.h aus protronic/CANopenLinux eingebunden, weil
 * CO_DRIVER_CUSTOM definiert ist).
 *
 * CANopenLinux schaltet in der Vorgabe alles ein (Master, Gateway, SDO-Client ...).
 * Das Demo-IO ist ein einfacher Slave; hier bleibt, was auch die Firmware nutzt.
 */
#ifndef CO_DRIVER_CUSTOM_H
#define CO_DRIVER_CUSTOM_H

#define CO_CONFIG_NMT     (CO_CONFIG_GLOBAL_FLAG_TIMERNEXT)
#define CO_CONFIG_HB_CONS 0 /* kein 0x1016 im Objektverzeichnis */
/* ohne Fehlerhistorie: kein 0x1003 im Objektverzeichnis */
#define CO_CONFIG_EM                                                                                                   \
    (CO_CONFIG_EM_PRODUCER | CO_CONFIG_EM_PROD_CONFIGURABLE | CO_CONFIG_EM_PROD_INHIBIT                                \
     | CO_CONFIG_GLOBAL_FLAG_TIMERNEXT)
#define CO_CONFIG_SDO_CLI 0
#define CO_CONFIG_TIME    0
#define CO_CONFIG_LSS     (CO_CONFIG_LSS_SLAVE | CO_CONFIG_LSS_SLAVE_FASTSCAN_DIRECT_RESPOND)
#define CO_CONFIG_GFC     0
#define CO_CONFIG_SRDO    0
#define CO_CONFIG_GTW     0
#define CO_CONFIG_FIFO    0
#define CO_CONFIG_TRACE   0

#endif /* CO_DRIVER_CUSTOM_H */
