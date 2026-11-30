/**
 * CANopen-Anbindung der Demo: CANopenNode v4 (protronic/canopennode) mit dem
 * STM32-Treiber aus protronic/CANopenSTM32 auf FDCAN, Objektverzeichnis od/OD.c.
 */
#include "app_canopen.h"

#include "CANopen.h"
#include "CO_app_STM32.h"
#include "board_can.h"

/** Node-ID des Demo-IO im Demo-Netzwerk (CANopenEditor, demo/README.md) */
#define APP_CANOPEN_NODE_ID 16U

static CANopenNodeSTM32 node;
static bool running;
static uint32_t od_primask;

/**
 * canopen_app_init() meldet einen Fehler beim Kommunikations-Reset nicht weiter (es liefert
 * auch dann 0). Sicher erkennbar ist der Erfolg daran, dass der Stack am Ende den CAN in den
 * Normalbetrieb geschaltet hat. Ohne diese Pruefung arbeitet CO_process() auf nicht
 * initialisierten Objekten (HardFault, die Anzeige bleibt schwarz).
 */
static bool stack_started(void)
{
    const CO_t *co = node.canOpenStack;

    return (co != NULL) && (co->CANmodule != NULL) && co->CANmodule->CANnormal;
}

bool app_canopen_init(void)
{
    running = false;

    if (!board_canopen_timer_init()) {
        return false;
    }

    node.CANHandle = &hfdcan;
    node.HWInitFunction = board_can_init;
    node.timerHandle = &htim_canopen;
    node.desiredNodeID = APP_CANOPEN_NODE_ID;
    node.baudrate = BOARD_CAN_BITRATE_KBIT;

    running = (canopen_app_init(&node) == 0) && board_can_ok() && stack_started();
    return running;
}

void app_canopen_process(void)
{
    if (running) {
        canopen_app_process();
        /* Ein Kommunikations-Reset (NMT) baut den Stack neu auf und kann dabei scheitern */
        running = stack_started();
    }
}

app_canopen_state_t app_canopen_state(void)
{
    if (!running || (node.canOpenStack == NULL) || (node.canOpenStack->NMT == NULL)) {
        return APP_CANOPEN_OFFLINE;
    }

    switch (CO_NMT_getInternalState(node.canOpenStack->NMT)) {
        case CO_NMT_PRE_OPERATIONAL: return APP_CANOPEN_PRE_OPERATIONAL;
        case CO_NMT_OPERATIONAL:     return APP_CANOPEN_OPERATIONAL;
        case CO_NMT_STOPPED:         return APP_CANOPEN_STOPPED;
        default:                     return APP_CANOPEN_INITIALIZING;
    }
}

uint8_t app_canopen_node_id(void)
{
    return running ? node.activeNodeID : APP_CANOPEN_NODE_ID;
}

uint16_t app_canopen_bitrate_kbit(void)
{
    return BOARD_CAN_BITRATE_KBIT;
}

bool app_canopen_bus_error(void)
{
    if (!running || (node.canOpenStack == NULL) || (node.canOpenStack->CANmodule == NULL)) {
        return true;
    }
    return node.canOpenStack->CANmodule->CANerrorStatus != 0U;
}

void app_canopen_od_lock(void)
{
    uint32_t primask = __get_PRIMASK();

    __disable_irq();
    od_primask = primask;
}

void app_canopen_od_unlock(void)
{
    __set_PRIMASK(od_primask);
}
