/**
 * CAN-Anschluss der Demo: FDCAN des STM32H5F5 an den Transceiver des CAN-FD-Shields.
 *
 * ANNAHME, auf dem Board zu pruefen: Die Belegung unten (FDCAN2, PB12 = RX, PB13 = TX,
 * AF9) ist ohne Schaltplan von Board und Shield gewaehlt. Sie muss zu den Pins passen,
 * auf denen das Shield CAN_RX und CAN_TX erwartet; sonst hier anpassen (Instanz,
 * Interrupt, Port, Pin, Alternate Function) oder RX/TX mit Draehten verbinden.
 * Nicht verwendbar sind die Pins von Anzeige, Touch, LEDs und Taster
 * (siehe stm32h5f5j_discovery*.h).
 */
#ifndef BOARD_CAN_H
#define BOARD_CAN_H

#include "main.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BOARD_CAN_INSTANCE        FDCAN2
#define BOARD_CAN_IRQn            FDCAN2_IT0_IRQn
#define BOARD_CAN_IRQHandler      FDCAN2_IT0_IRQHandler

#define BOARD_CAN_RX_PORT         GPIOB
#define BOARD_CAN_RX_PIN          GPIO_PIN_12
#define BOARD_CAN_RX_AF           GPIO_AF9_FDCAN2
#define BOARD_CAN_TX_PORT         GPIOB
#define BOARD_CAN_TX_PIN          GPIO_PIN_13
#define BOARD_CAN_TX_AF           GPIO_AF9_FDCAN2
#define BOARD_CAN_GPIO_CLK_ENABLE() __HAL_RCC_GPIOB_CLK_ENABLE()

/** Bitrate des Demo-Netzwerks (Classic CAN) */
#define BOARD_CAN_BITRATE_KBIT    500U

/** Prioritaet von CAN- und 1-ms-Interrupt (0 = hoechste, 15 = niedrigste) */
#define BOARD_CAN_IRQ_PRIORITY    5U

extern FDCAN_HandleTypeDef hfdcan;
extern TIM_HandleTypeDef htim_canopen;

/**
 * Initialisiert den FDCAN fuer Classic CAN mit BOARD_CAN_BITRATE_KBIT. Wird von
 * CANopenNode_STM32 bei jedem Kommunikations-Reset aufgerufen. Das Ergebnis steht
 * in board_can_ok().
 */
void board_can_init(void);

/** false, wenn der FDCAN nicht initialisiert werden konnte (Takt, Bit-Timing, HAL-Fehler) */
bool board_can_ok(void);

/** Richtet den 1-ms-Timer der CANopen-Verarbeitung ein (wird vom Stack gestartet). */
bool board_canopen_timer_init(void);

#ifdef __cplusplus
}
#endif

#endif /* BOARD_CAN_H */
