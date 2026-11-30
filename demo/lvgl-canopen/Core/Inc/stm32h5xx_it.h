/** Interrupt-Handler der Demo */
#ifndef STM32H5XX_IT_H
#define STM32H5XX_IT_H

void NMI_Handler(void);
void HardFault_Handler(void);
void MemManage_Handler(void);
void BusFault_Handler(void);
void UsageFault_Handler(void);
void SVC_Handler(void);
void DebugMon_Handler(void);
void PendSV_Handler(void);
void SysTick_Handler(void);
void TIM6_IRQHandler(void);
void BOARD_CAN_IRQHandler(void);

#endif /* STM32H5XX_IT_H */
