
#include "main.h"
#include "stm32f0xx_it.h"


//**This function handles EXTI4_15 for Interrupt.
/*
 * When interrupt emerges, the beneath function is working,
 * which is responsible for any interrupting from 4 to 15 on board.
 * */

void EXTI4_15_IRQHandler(void)
{
  //**Interrupt flag control and clear
  //**so every time will obstruct the processing same interrupt request
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_13);

  //**when interrupt emerges, toggle LED2(PA5).
  HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_5);

}

