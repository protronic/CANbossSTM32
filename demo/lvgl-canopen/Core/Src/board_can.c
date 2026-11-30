/**
 * FDCAN und 1-ms-Timer fuer CANopenNode, Belegung siehe board_can.h.
 */
#include "board_can.h"

#include "CO_app_STM32.h"

/* Bitzeit: 16 Zeitquanten, Abtastpunkt 87,5 % (CiA 301) */
#define CAN_TQ_PER_BIT 16U
#define CAN_SEG1       13U
#define CAN_SEG2       2U
#define CAN_SJW        2U

FDCAN_HandleTypeDef hfdcan;
TIM_HandleTypeDef htim_canopen;

static bool can_ok;

void board_can_init(void)
{
    RCC_PeriphCLKInitTypeDef clk = {0};
    uint32_t bitrate = BOARD_CAN_BITRATE_KBIT * 1000U;
    uint32_t freq;
    uint32_t prescaler;

    can_ok = false;

    /* FDCAN-Takt aus dem HSE (48 MHz auf dem STM32H5F5J-DK), unabhaengig vom Systemtakt */
    clk.PeriphClockSelection = RCC_PERIPHCLK_FDCAN;
    clk.FdcanClockSelection = RCC_FDCANCLKSOURCE_HSE;
    if (HAL_RCCEx_PeriphCLKConfig(&clk) != HAL_OK) {
        return;
    }

    /* Der Vorteiler muss den Takt ohne Rest auf 16 Zeitquanten pro Bit bringen */
    freq = HAL_RCCEx_GetPeriphCLKFreq(RCC_PERIPHCLK_FDCAN);
    prescaler = freq / (bitrate * CAN_TQ_PER_BIT);
    if ((prescaler == 0U) || (prescaler > 512U) || ((prescaler * bitrate * CAN_TQ_PER_BIT) != freq)) {
        return;
    }

    hfdcan.Instance = BOARD_CAN_INSTANCE;
    hfdcan.Init.ClockDivider = FDCAN_CLOCK_DIV1;
    hfdcan.Init.FrameFormat = FDCAN_FRAME_CLASSIC;
    hfdcan.Init.Mode = FDCAN_MODE_NORMAL;
    hfdcan.Init.AutoRetransmission = ENABLE;
    hfdcan.Init.TransmitPause = DISABLE;
    hfdcan.Init.ProtocolException = DISABLE;
    hfdcan.Init.NominalPrescaler = prescaler;
    hfdcan.Init.NominalSyncJumpWidth = CAN_SJW;
    hfdcan.Init.NominalTimeSeg1 = CAN_SEG1;
    hfdcan.Init.NominalTimeSeg2 = CAN_SEG2;
    hfdcan.Init.DataPrescaler = prescaler;
    hfdcan.Init.DataSyncJumpWidth = CAN_SJW;
    hfdcan.Init.DataTimeSeg1 = CAN_SEG1;
    hfdcan.Init.DataTimeSeg2 = CAN_SEG2;
    hfdcan.Init.StdFiltersNbr = 0;
    hfdcan.Init.ExtFiltersNbr = 0;
    hfdcan.Init.TxFifoQueueMode = FDCAN_TX_FIFO_OPERATION;

    can_ok = (HAL_FDCAN_Init(&hfdcan) == HAL_OK);
}

bool board_can_ok(void)
{
    return can_ok;
}

void HAL_FDCAN_MspInit(FDCAN_HandleTypeDef *handle)
{
    GPIO_InitTypeDef gpio = {0};

    if (handle->Instance != BOARD_CAN_INSTANCE) {
        return;
    }

    __HAL_RCC_FDCAN_CLK_ENABLE();
    BOARD_CAN_GPIO_CLK_ENABLE();

    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    gpio.Pin = BOARD_CAN_RX_PIN;
    gpio.Alternate = BOARD_CAN_RX_AF;
    HAL_GPIO_Init(BOARD_CAN_RX_PORT, &gpio);
    gpio.Pin = BOARD_CAN_TX_PIN;
    gpio.Alternate = BOARD_CAN_TX_AF;
    HAL_GPIO_Init(BOARD_CAN_TX_PORT, &gpio);

    HAL_NVIC_SetPriority(BOARD_CAN_IRQn, BOARD_CAN_IRQ_PRIORITY, 0);
    HAL_NVIC_EnableIRQ(BOARD_CAN_IRQn);
}

void HAL_FDCAN_MspDeInit(FDCAN_HandleTypeDef *handle)
{
    if (handle->Instance != BOARD_CAN_INSTANCE) {
        return;
    }

    HAL_NVIC_DisableIRQ(BOARD_CAN_IRQn);
    HAL_GPIO_DeInit(BOARD_CAN_RX_PORT, BOARD_CAN_RX_PIN);
    HAL_GPIO_DeInit(BOARD_CAN_TX_PORT, BOARD_CAN_TX_PIN);
    __HAL_RCC_FDCAN_CLK_DISABLE();
}

bool board_canopen_timer_init(void)
{
    uint32_t freq = HAL_RCC_GetPCLK1Freq(); /* APB1-Teiler ist 1, also auch der Timertakt */

    htim_canopen.Instance = TIM6;
    htim_canopen.Init.Prescaler = (freq / 1000000U) - 1U; /* 1 MHz */
    htim_canopen.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim_canopen.Init.Period = 1000U - 1U; /* 1 ms */
    htim_canopen.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

    return HAL_TIM_Base_Init(&htim_canopen) == HAL_OK;
}

void HAL_TIM_Base_MspInit(TIM_HandleTypeDef *handle)
{
    if (handle->Instance == TIM6) {
        __HAL_RCC_TIM6_CLK_ENABLE();
        HAL_NVIC_SetPriority(TIM6_IRQn, BOARD_CAN_IRQ_PRIORITY, 0);
        HAL_NVIC_EnableIRQ(TIM6_IRQn);
    }
}

/* 1-ms-Takt: SYNC, RPDO und TPDO */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *handle)
{
    if (handle == &htim_canopen) {
        canopen_app_interrupt();
    }
}
