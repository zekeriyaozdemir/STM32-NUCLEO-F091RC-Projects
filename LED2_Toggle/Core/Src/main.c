
#include "main.h"

//**Function Prototypes (or Declarations)
void SystemClock_Config(void);
static void MX_GPIO_Init(void);

int main(void)
{
  HAL_Init();				//**Initialization Hardware Abstraction Layer.
  SystemClock_Config();		//**Adjust system clock configuration as selected on CubeMX.
  MX_GPIO_Init();			//**GPIO Initialization

  while (1)
  {
	  HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_5);	//**toggle pin 5 that is LED2 on Nucleo-F030R8
	  HAL_Delay(1500);							//**simple time delay. counter until 0xFFFFFFFFU, to add every time 1U to the delay.
  }
}

void SystemClock_Config(void)
{
  //**Oscillator and Clock struct initialization
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  //**Given values that selected on CubeMX
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE; //**(0x00000001U)
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;                   //**(0x00000001U) HSE clock activation.
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;             //**(0x00000000U) PLL is not configured.

  //**Check error for Osc.
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  //**Given values that selected on CubeMX
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK|RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSE; //**selected as RCC_CFGR_SW_HSE = (0x00000001U)
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;     //**RCC_CFGR_HPRE_DIV1 system clock not defined.
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

  //**Check error for RCC(Reset and Clock Control).
  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

//**GPIO Initialization Function
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);

  /*Configure GPIO pin : PA5 */
  GPIO_InitStruct.Pin = GPIO_PIN_5;				//**((uint16_t)0x0020U)
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;   //**output push pull mode
  GPIO_InitStruct.Pull = GPIO_NOPULL;           //**(0x00000000U)  No Pull-up or Pull-down activation
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;  //**(0x00000000U)
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);		//**GPIO initialazation

}


//**brief  This function is executed in case of error occurrence.
void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
  }
}

