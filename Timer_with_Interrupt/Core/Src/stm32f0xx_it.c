
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "stm32f0xx_it.h"


/* External variables --------------------------------------------------------*/
extern TIM_HandleTypeDef htim1;

//**This function handles System tick timer.
void SysTick_Handler(void)
{
  HAL_IncTick();
  /*
   * At the same time we can write the toggle expression here
   * for turn-on and turn-off LED2.
   * Because every 1ms the system come here, so we need just
   * assign one variable for getting the number that 999.
   * For Instance:
   * */
  /*
   * milisecond++;                [define this variable outside]
   * if(milisecond == 999)
   * {	  HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_5);
   * 	  milisecond = 0;
   * }
   * */

}

//**This function handles TIM1 break, update, trigger and commutation interrupts.
//**Every 1 second, that interrupt calling
void TIM1_BRK_UP_TRG_COM_IRQHandler(void)
{
  HAL_TIM_IRQHandler(&htim1);
  //**Every 1 second, it turn-on and turn-off
  HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_5);
}
