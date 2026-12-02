/**
 * CANopen-/LVGL-Demo fuer das STM32H5F5J-DK mit CAN-FD-Shield.
 *
 * Das Board ist der Knoten "Demo-IO" (Node-ID 16) des Demo-Netzwerks aus
 * protronic/CANopenEditor. Die Anzeige zeigt und bedient dessen Objektverzeichnis;
 * alle Texte dazu kommen aus den generierten Anzeigetexten od/meta.c (siehe AGENTS.md).
 */
#include "main.h"

#include "app_canopen.h"
#include "demo_io.h"
#include "lv_port.h"
#include "lvgl.h"
#include "stm32h5f5j_discovery.h"
#include "ui.h"

/** Takt fuer Prozessabbild und Wertanzeige */
#define UPDATE_PERIOD_MS 100U

static void SystemClock_Config(void);

int main(void)
{
    uint32_t last_update;

    HAL_Init();
    SystemClock_Config();
    if (HAL_ICACHE_Enable() != HAL_OK) {
        Error_Handler();
    }

    demo_io_init();
    if (!lv_port_init()) {
        Error_Handler();
    }

    /* Erstes Bild vor dem Start von CAN: Die Anzeige haengt nicht vom CAN-Anschluss ab */
    ui_init();
    lv_refr_now(NULL);

    /* Ohne CAN laeuft die Anzeige weiter; die Kopfzeile zeigt den Zustand */
    (void)app_canopen_init();

    last_update = HAL_GetTick();
    while (1) {
        uint32_t now = HAL_GetTick();

        app_canopen_process();

        if ((now - last_update) >= UPDATE_PERIOD_MS) {
            demo_io_process(now - last_update);
            last_update = now;
            ui_update();
        }

        (void)lv_timer_handler();
    }
}

/**
 * Systemtakt 250 MHz aus dem HSE (48 MHz), wie in den ST-Beispielen fuer das Board
 * (STM32CubeH5, Projects/STM32H5F5J-DK/Examples/BSP).
 */
static void SystemClock_Config(void)
{
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};

    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE0);
    while (!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {
    }

    osc.OscillatorType = RCC_OSCILLATORTYPE_HSE | RCC_OSCILLATORTYPE_CSI;
    osc.HSEState = RCC_HSE_ON;
    osc.CSIState = RCC_CSI_ON;
    osc.CSICalibrationValue = RCC_CSICALIBRATION_DEFAULT;
    osc.PLL.PLLState = RCC_PLL_ON;
    osc.PLL.PLLSource = RCC_PLL1_SOURCE_HSE;
    osc.PLL.PLLM = 24;
    osc.PLL.PLLN = 250;
    osc.PLL.PLLP = 2;
    osc.PLL.PLLQ = 2;
    osc.PLL.PLLR = 2;
    osc.PLL.PLLRGE = RCC_PLL1_VCIRANGE_1;
    osc.PLL.PLLVCOSEL = RCC_PLL1_VCORANGE_WIDE;
    osc.PLL.PLLFRACN = 0;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) {
        Error_Handler();
    }

    clk.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2
                    | RCC_CLOCKTYPE_PCLK3;
    clk.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV1;
    clk.APB2CLKDivider = RCC_HCLK_DIV1;
    clk.APB3CLKDivider = RCC_HCLK_DIV1;
    if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_5) != HAL_OK) {
        Error_Handler();
    }
    __HAL_FLASH_SET_PROGRAM_DELAY(FLASH_PROGRAMMING_DELAY_2);
}

void Error_Handler(void)
{
    volatile uint32_t delay;

    __disable_irq();
    (void)BSP_LED_Init(LED_RED);
    while (1) {
        (void)BSP_LED_Toggle(LED_RED);
        for (delay = 0; delay < 2000000U; delay++) {
        }
    }
}
