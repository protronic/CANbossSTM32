/**
 * Ersatz fuer das BSP des STM32H5F5J-DK im nativen Port: nur was App/demo_io.c
 * braucht (LED1..LED4 und Taster USER), umgesetzt in board_sim.c.
 */
#ifndef STM32H5F5J_DISCOVERY_H
#define STM32H5F5J_DISCOVERY_H

#include <stdint.h>

typedef enum { LED1 = 0, LED2, LED3, LED4, LEDn } Led_TypeDef;
typedef enum { BUTTON_USER = 0 } Button_TypeDef;
typedef enum { BUTTON_MODE_GPIO = 0 } ButtonMode_TypeDef;

#define BSP_ERROR_NONE 0

int32_t BSP_LED_Init(Led_TypeDef led);
int32_t BSP_LED_On(Led_TypeDef led);
int32_t BSP_LED_Off(Led_TypeDef led);
int32_t BSP_PB_Init(Button_TypeDef button, ButtonMode_TypeDef mode);
int32_t BSP_PB_GetState(Button_TypeDef button);

#endif /* STM32H5F5J_DISCOVERY_H */
