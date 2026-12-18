/*
 * Here is the simple adjusting Celsius with potentiometer.
 * To see the changes on the "0.96 inç I2C OLED screen - SSD1306"
 * the files "fonts.c - ssd1306.c - fonts.h - ssd1306.h" taken from 'CONTROLLERSTECH'
 *
 * Before starting the project for observation or creation let's glance on those files...
 * "fonts.c - ssd1306.c - fonts.h - ssd1306.h"
 * */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "string.h"
#include "ssd1306.h"
#include "fonts.h"

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c2;
ADC_HandleTypeDef hadc;

volatile uint32_t analogData;
char *ADC_TEXT;

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C2_Init(void);
static void MX_ADC_Init(void);
uint32_t READ_ADC_VALUE(void);

//**Create function for ADC Start-Poll-Get-Stop operations and return acquired value
volatile uint32_t READ_ADC_VALUE(void)
{
	uint32_t adcVAL = 0;

	HAL_ADC_Start(&hadc);
	HAL_ADC_PollForConversion(&hadc, 1000);
	adcVAL = HAL_ADC_GetValue(&hadc);
	HAL_ADC_Stop(&hadc);

	return adcVAL;
}

int main(void)
{
  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();
  MX_ADC_Init();
  MX_I2C2_Init();

  /*
   *  Initialize the SSD1306 "SSD1306_Init()"
   * check whether an I2C device is connected and responding to its address
   *        if(HAL_I2C_IsDeviceReady(SSD1306_I2C, SSD1306_I2C_ADDR, 1, 20000) != HAL_OK)
   * @brief inside of "ssd1306.c"
   *
   * */
  SSD1306_Init();

  //**Deploy special character (*C as Celsius)
  SSD1306_GotoXY (75, 20);
  SSD1306_Puts ("*C", &Font_11x18, 1);
  SSD1306_UpdateScreen();               //**This calls "SSD1306_WRITECOMMAND()" and then goes "HAL_I2C_Master_Transmit"
                                        //**This means that with every screen refresh, the STM32 sends data as an I2C Master.
  while (1)
  {
	  analogData = READ_ADC_VALUE();   //**Get ADC value

	  //**Adjust 0-4035 ADC value amid of 25 and 45
	  if(analogData>0 && analogData<=202)	        ADC_TEXT = "25";
	  else if(analogData>202 && analogData<=404)	ADC_TEXT = "26";
	  else if(analogData>404 && analogData<=606)	ADC_TEXT = "27";
	  else if(analogData>606 && analogData<=808)	ADC_TEXT = "28";
	  else if(analogData>808 && analogData<=1010)	ADC_TEXT = "29";
	  else if(analogData>1010 && analogData<=1212)	ADC_TEXT = "30";
	  else if(analogData>1212 && analogData<=1414)	ADC_TEXT = "31";
	  else if(analogData>1414 && analogData<=1616)	ADC_TEXT = "32";
	  else if(analogData>1616 && analogData<=1818)	ADC_TEXT = "33";
	  else if(analogData>1818 && analogData<=2020)	ADC_TEXT = "34";
	  else if(analogData>2020 && analogData<=2222)	ADC_TEXT = "35";
	  else if(analogData>2222 && analogData<=2424)	ADC_TEXT = "36";
	  else if(analogData>2424 && analogData<=2626)	ADC_TEXT = "37";
	  else if(analogData>2626 && analogData<=2828)	ADC_TEXT = "38";
	  else if(analogData>2828 && analogData<=3030)	ADC_TEXT = "39";
	  else if(analogData>3030 && analogData<=3232)	ADC_TEXT = "40";
	  else if(analogData>3232 && analogData<=3434)	ADC_TEXT = "41";
	  else if(analogData>3434 && analogData<=3636)	ADC_TEXT = "42";
	  else if(analogData>3636 && analogData<=3838)	ADC_TEXT = "43";
	  else if(analogData>3838 && analogData<=4040)	ADC_TEXT = "44";

	  //**Get ADC value as Text format and throw it on specified function that...
	  //**SSD1306_Puts(char* str, FontDef_t* Font, SSD1306_COLOR_t color)

	  SSD1306_GotoXY (35, 20);                  //**Position text
	  SSD1306_Puts (ADC_TEXT, &Font_16x26, 1);  //**Arrange Font size and color(0x00 black, 0x01 white)
	  SSD1306_UpdateScreen();                   //**Update screen
  }
}

//**System Clock Configuration
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

//**Initializes the RCC Oscillators according to the specified parameters in the RCC_OscInitTypeDef structure.
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL6;
  RCC_OscInitStruct.PLL.PREDIV = RCC_PREDIV_DIV1;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

//**Initializes the CPU, AHB and APB buses clocks
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
}

//**ADC Initialization Function
static void MX_ADC_Init(void)
{
  ADC_ChannelConfTypeDef sConfig = {0};

  //**Configure the global features of the ADC
  hadc.Instance = ADC1;
  hadc.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc.Init.Resolution = ADC_RESOLUTION_12B;
  hadc.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc.Init.ScanConvMode = ADC_SCAN_DIRECTION_FORWARD;
  hadc.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc.Init.LowPowerAutoWait = DISABLE;
  hadc.Init.LowPowerAutoPowerOff = DISABLE;
  hadc.Init.ContinuousConvMode = ENABLE;
  hadc.Init.DiscontinuousConvMode = DISABLE;
  hadc.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc.Init.DMAContinuousRequests = DISABLE;
  hadc.Init.Overrun = ADC_OVR_DATA_PRESERVED;
  if (HAL_ADC_Init(&hadc) != HAL_OK)
  {
    Error_Handler();
  }

  //**Configure for the selected ADC regular channel to be converted.
  sConfig.Channel = ADC_CHANNEL_0;
  sConfig.Rank = ADC_RANK_CHANNEL_NUMBER;
  sConfig.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;
  if (HAL_ADC_ConfigChannel(&hadc, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
}

//**I2C2 Initialization Function
static void MX_I2C2_Init(void)
{
  hi2c2.Instance = I2C2;
  hi2c2.Init.Timing = 0x2010091A;
  hi2c2.Init.OwnAddress1 = 0;
  hi2c2.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c2.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c2.Init.OwnAddress2 = 0;
  hi2c2.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c2.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c2.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c2) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c2, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c2, 0) != HAL_OK)
  {
    Error_Handler();
  }
}

//**GPIO Initialization Function
static void MX_GPIO_Init(void)
{
  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
}

//**This function is executed in case of error occurrence.
void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
  }
}
