
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "stm32f0xx_it.h"

/* External variables --------------------------------------------------------*/
extern UART_HandleTypeDef huart1;

extern uint8_t GET_MESSAGE[10];
extern uint8_t MESSAGE_FLAG;
extern uint8_t INDEX;

//**This function handles System tick timer.
void SysTick_Handler(void)
{
  HAL_IncTick();
}

//**This function handles USART1 global interrupt / USART1 wake-up interrupt through EXTI line 25.
void USART1_IRQHandler(void)
{
  //**Get char directly from RDR(Receive Data Register), then Read it.
  //**Use 0x00FF for mask operation that is 8-bit max-value.(0-255)
  GET_MESSAGE[INDEX] = (uint8_t)(huart1.Instance->RDR & (uint8_t )0x00FF);
  INDEX++;

  //**Pick up flag to the main.
  MESSAGE_FLAG = 1;

  HAL_UART_IRQHandler(&huart1);
}
