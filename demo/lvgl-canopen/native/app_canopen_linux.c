/**
 * CANopen-Anbindung des nativen Ports: CANopenNode v4 (protronic/canopennode) mit dem
 * SocketCAN-Treiber aus protronic/CANopenLinux, Objektverzeichnis od/OD.c.
 * Ersetzt App/app_canopen.c; Ablauf nach CO_main_basic.c (CO_SINGLE_THREAD).
 *
 * Der Stack laeuft in der Hauptschleife, nicht im Interrupt: app_canopen_od_lock()
 * hat hier nichts zu sperren.
 */
#include "app_canopen.h"
#include "app_native.h"

#include <net/if.h>
#include <stdarg.h>
#include <stdio.h>
#include <unistd.h>

#include "CANopen.h"
#include "CO_epoll_interface.h"
#include "OD.h"

/** Node-ID des Demo-IO im Demo-Netzwerk (CANopenEditor, demo/README.md) */
#define APP_CANOPEN_NODE_ID 16U

/**
 * Bitrate des Demo-Netzwerks. Die tatsaechliche Bitrate legt die Schnittstelle fest
 * (ip link set can0 type can bitrate 500000), der Stack kann sie nicht aendern.
 */
#define APP_CANOPEN_BITRATE_KBIT 500U

/** Takt des Stacks und laengste Wartezeit in app_canopen_process() */
#define PROCESS_INTERVAL_US 1000U

#define NMT_CONTROL                                                                                                    \
    (CO_NMT_STARTUP_TO_OPERATIONAL | CO_NMT_ERR_ON_ERR_REG | CO_ERR_REG_GENERIC_ERR | CO_ERR_REG_COMMUNICATION)
#define FIRST_HB_TIME_MS        500U
#define SDO_SRV_TIMEOUT_TIME_MS 1000U

static const char *interface_name = "can0";
static CO_t *CO;
static CO_epoll_t epoll_main;
static CO_CANptrSocketCan_t can_ptr;
static uint8_t pending_node_id;
static uint16_t pending_bitrate;
static uint8_t active_node_id = APP_CANOPEN_NODE_ID;
static bool running;

/* Meldungen des SocketCAN-Treibers (CO_error.h) auf die Konsole statt ins Systemprotokoll */
void log_printf(int priority, const char *format, ...)
{
    va_list args;

    (void)priority;
    va_start(args, format);
    (void)vfprintf(stderr, format, args);
    va_end(args);
    (void)fputc('\n', stderr);
}

void app_canopen_set_interface(const char *name)
{
    interface_name = name;
}

/* Kommunikation (neu) starten: beim Programmstart und nach NMT "Reset" */
static bool communication_init(void)
{
    CO_LSS_address_t lss_address = {.identity = {.vendorID = OD_PERSIST_COMM.x1018_identity.vendor_ID,
                                                 .productCode = OD_PERSIST_COMM.x1018_identity.productCode,
                                                 .revisionNumber = OD_PERSIST_COMM.x1018_identity.revisionNumber,
                                                 .serialNumber = OD_PERSIST_COMM.x1018_identity.serialNumber}};
    CO_ReturnError_t err;
    uint32_t err_info = 0;

    CO->CANmodule->CANnormal = false;
    CO_CANsetConfigurationMode(&can_ptr);
    CO_CANmodule_disable(CO->CANmodule);

    err = CO_CANinit(CO, &can_ptr, 0 /* Bitrate legt die Schnittstelle fest */);
    if (err != CO_ERROR_NO) {
        fprintf(stderr, "CAN-Schnittstelle %s: CO_CANinit() meldet %d\n", interface_name, (int)err);
        return false;
    }

    err = CO_LSSinit(CO, &lss_address, &pending_node_id, &pending_bitrate);
    if (err != CO_ERROR_NO) {
        fprintf(stderr, "CO_LSSinit() meldet %d\n", (int)err);
        return false;
    }
    active_node_id = pending_node_id;

    err = CO_CANopenInit(CO, NULL, NULL, OD, NULL, NMT_CONTROL, FIRST_HB_TIME_MS, SDO_SRV_TIMEOUT_TIME_MS, 0, false,
                         active_node_id, &err_info);
    if ((err != CO_ERROR_NO) && (err != CO_ERROR_NODE_ID_UNCONFIGURED_LSS)) {
        fprintf(stderr, "CO_CANopenInit() meldet %d (Objekt 0x%X)\n", (int)err, (unsigned)err_info);
        return false;
    }

    CO_epoll_initCANopenMain(&epoll_main, CO);

    err = CO_CANopenInitPDO(CO, CO->em, OD, active_node_id, &err_info);
    if ((err != CO_ERROR_NO) && (err != CO_ERROR_NODE_ID_UNCONFIGURED_LSS)) {
        fprintf(stderr, "CO_CANopenInitPDO() meldet %d (Objekt 0x%X)\n", (int)err, (unsigned)err_info);
        return false;
    }

    CO_CANsetNormalMode(CO->CANmodule);
    return true;
}

bool app_canopen_init(void)
{
    uint32_t heap_used = 0;

    running = false;
    pending_node_id = APP_CANOPEN_NODE_ID;
    pending_bitrate = APP_CANOPEN_BITRATE_KBIT;

    can_ptr.can_ifindex = (int)if_nametoindex(interface_name);
    if (can_ptr.can_ifindex == 0) {
        fprintf(stderr, "CAN-Schnittstelle %s nicht gefunden, die Demo laeuft ohne CAN\n", interface_name);
        return false;
    }

    CO = CO_new(NULL, &heap_used);
    if (CO == NULL) {
        return false;
    }
    if (CO_epoll_create(&epoll_main, PROCESS_INTERVAL_US) != CO_ERROR_NO) {
        return false;
    }
    can_ptr.epoll_fd = epoll_main.epoll_fd;

    running = communication_init();
    return running;
}

void app_canopen_process(void)
{
    CO_NMT_reset_cmd_t reset = CO_RESET_NOT;

    if (!running) {
        /* kein Stack, der wartet: die Hauptschleife trotzdem nicht ungebremst drehen lassen */
        (void)usleep(PROCESS_INTERVAL_US);
        return;
    }

    CO_epoll_wait(&epoll_main);
    CO_epoll_processRT(&epoll_main, CO, false);
    CO_epoll_processMain(&epoll_main, CO, false, &reset);
    CO_epoll_processLast(&epoll_main);

    /* Auch "Reset Node" startet hier nur die Kommunikation neu; das Programm laeuft weiter */
    if (reset != CO_RESET_NOT) {
        running = communication_init();
    }
}

app_canopen_state_t app_canopen_state(void)
{
    if (!running || (CO->NMT == NULL)) {
        return APP_CANOPEN_OFFLINE;
    }

    switch (CO_NMT_getInternalState(CO->NMT)) {
        case CO_NMT_PRE_OPERATIONAL: return APP_CANOPEN_PRE_OPERATIONAL;
        case CO_NMT_OPERATIONAL:     return APP_CANOPEN_OPERATIONAL;
        case CO_NMT_STOPPED:         return APP_CANOPEN_STOPPED;
        default:                     return APP_CANOPEN_INITIALIZING;
    }
}

uint8_t app_canopen_node_id(void)
{
    return active_node_id;
}

uint16_t app_canopen_bitrate_kbit(void)
{
    return APP_CANOPEN_BITRATE_KBIT;
}

bool app_canopen_bus_error(void)
{
    if (!running) {
        return true;
    }
    return CO->CANmodule->CANerrorStatus != 0U;
}

void app_canopen_od_lock(void)
{
}

void app_canopen_od_unlock(void)
{
}
