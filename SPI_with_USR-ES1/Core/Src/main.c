/*
 *************************************************************************************************
 *      Here is the project that W5500 Ethernet connection and communication with using SPI.     *
 *************************************************************************************************
 *
 *                               VDM (Variable Data Length Mode) - W5500
 * -----------------------------------------------------------------------------------------------
 * |                        Address                        |           control register          |
 * -----------------------------------------------------------------------------------------------
 * | 15  14  13  12  11  10  9  8   7  6  5  4  3  2  1  0 |  7    6    5   4    3    2   1   0  |
 * -----------------------------------------------------------------------------------------------
 * |        MSB of address        |      LSB of address    |BSB4 BSB3 BSB2 BSB1 BSB0 RWB OM1 OM0 |
 * -----------------------------------------------------------------------------------------------
 * */



//**Includes---------------------------
#include "main.h"
#include <stdio.h>
#include "W5500.h"


//**Handle type definitions---------------------------
ADC_HandleTypeDef hadc;
SPI_HandleTypeDef hspi1;
HAL_StatusTypeDef spi_status;

//**Network IDs---------------------------
uint8_t MAC[6]     = {0x02, 0x08, 0xDC, 0x01, 0x02, 0x03};
uint8_t IP[4]      = {192, 168, 1, 20};
uint8_t SUBNET[4]  = {255, 255, 255, 0};
uint8_t GATEWAY[4] = {0, 0, 0, 0};

//**Private variables---------------------------
uint8_t socketStatus;
uint32_t analogData;
uint8_t txMessage[32];
int messageLength;

//**Main function prototypes---------------------------
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_SPI1_Init(void);
static void MX_ADC_Init(void);

//**Function prototypes---------------------------
void W5500_Reset(void);
void W5500_NetworkConfig(void);
void W5500_SocketConfig(void);
void W5500_OpenServer(void);
void W5500_CheckSocket(void);
void W5500_Write16(uint16_t address, uint16_t value);
uint16_t W5500_Read16(uint16_t address);
uint8_t W5500_Send(uint8_t *data, uint16_t len);
uint32_t READ_ADC_VALUE(void);

//**Reset function before starting SPI protocol | CS and RST are Active LOW pins
void W5500_Reset(void)
{
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_SET);   //**CS HIGH (Chip Select)

    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, GPIO_PIN_RESET); //**RST LOW (Reset)

    HAL_Delay(1);	                                      //**Little delay after Reset

    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, GPIO_PIN_SET);   //**RST HIGH

    HAL_Delay(150);
}

//**Write function for Transmit process
void W5500_Write(uint16_t address, uint8_t block, uint8_t *data, uint16_t size)
{
    uint8_t header[3];

    header[0] = (address >> 8) & 0xFF;	//**MSB of address
    header[1] = address & 0xFF;         //**LSB of address
    header[2] = block | 0x04;           //**R/W select - Write 1 - Read 0

    //**CS HIGH (chip select)
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_RESET);

    HAL_SPI_Transmit(&hspi1, header, 3, 1000);    //**first two bytes are address. then one byte is control byte
    HAL_SPI_Transmit(&hspi1, data, size, 1000);   //**last byte is data

    //**CS LOW
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_SET);
}

//**Read function for Receive process
void W5500_Read(uint16_t address, uint8_t block, uint8_t *data, uint16_t size)
{
    uint8_t header[3];

    header[0] = (address >> 8) & 0xFF;
    header[1] = address & 0xFF;
    header[2] = block;

    //**CS HIGH (chip select)
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_RESET);

    HAL_SPI_Transmit(&hspi1, header, 3, 1000);
    HAL_SPI_Receive(&hspi1, data, size, 1000);

    //**CS LOW
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_SET);
}

//**Write function for 16-bit Data
void W5500_Write16(uint16_t address, uint16_t value)
{
    uint8_t data[2];

    data[0] = (value >> 8) & 0xFF;
    data[1] = value & 0xFF;

    W5500_Write(address, SOCKET0_BLOCK, data, 2);
}

//**Read function for 16-bit Data
uint16_t W5500_Read16(uint16_t address)
{
    uint8_t data[2];

    W5500_Read(address, SOCKET0_BLOCK, data, 2);

    return ((uint16_t)data[0] << 8) | data[1];
}

//**Taken from outside the project (from distinct resources)
uint8_t W5500_Send(uint8_t *data, uint16_t size)
{
    uint16_t txFreeSize;
    uint16_t txWritePointer;
    uint8_t command;
    uint8_t interruptStatus;

    //**is TCP communication connect?
    W5500_Read(SN_SR, SOCKET0_BLOCK, &socketStatus, 1);

    if(socketStatus != SOCK_ESTABLISHED)
        return 0;

    //**is there enough place in TX buffer?
    uint32_t startTime = HAL_GetTick();

    do
    {
        txFreeSize = W5500_Read16(SN_TX_FSR);

        if(HAL_GetTick() - startTime > 1000)
            return 0;

    } while(txFreeSize < size);

    //**Read the 'write address' of TX Buffer
    txWritePointer = W5500_Read16(SN_TX_WR);

    //**Write data to the TX Buffer
    W5500_Write(txWritePointer, SOCKET0_TX_BLOCK, data, size);

    //**upload 'write address'
    txWritePointer += size;

    W5500_Write16(SN_TX_WR, txWritePointer);

    //**Clear old SEND_OK flag
    command = SEND_OK;
    W5500_Write(SN_IR, SOCKET0_BLOCK, &command, 1);

    //**Give SEND command
    command = SEND_COMMAND;
    W5500_Write(SN_CR, SOCKET0_BLOCK, &command, 1);

    //**Wait SEND_OK
    startTime = HAL_GetTick();

    while(1)
    {
        W5500_Read(SN_IR, SOCKET0_BLOCK, &interruptStatus, 1);

        if(interruptStatus & SEND_OK)
        {
            command = SEND_OK;
            W5500_Write(SN_IR, SOCKET0_BLOCK, &command, 1);

            return 1;
        }

        //**TIMEOUT interrupt control
        if(interruptStatus & 0x08)
        {
            command = 0x08;
            W5500_Write(SN_IR, SOCKET0_BLOCK, &command, 1);

            return 0;
        }

        if(HAL_GetTick() - startTime > 3000)
            return 0;
    }
}

void W5500_OpenServer(void)
{
    uint8_t command = 0x01;

    //**OPEN command
    W5500_Write(0x0001, SOCKET0_BLOCK, &command, 1);

    //**Wait until SOCK_INIT
    do
    {
        W5500_CheckSocket();
    }
    while (socketStatus != SOCK_INIT);

    command = 0x02;

    //**LISTEN command
    W5500_Write(0x0001, SOCKET0_BLOCK, &command, 1);

    //**Wait until SOCK_LISTEN
    do
    {
        W5500_CheckSocket();
    }
    while (socketStatus != SOCK_LISTEN);
}

void W5500_CheckSocket(void)
{
    W5500_Read(
        0x0003,
        SOCKET0_BLOCK,
        &socketStatus,
        1
    );
}



//**Read ADC value and return that value to the main
uint32_t READ_ADC_VALUE(void)
{
    uint32_t value;

    HAL_ADC_Start(&hadc);
    HAL_ADC_PollForConversion(&hadc, 1000);

    value = HAL_ADC_GetValue(&hadc);

    HAL_ADC_Stop(&hadc);

    return value;
}


//**main-------------------
int main(void)
{

  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();
  MX_SPI1_Init();
  MX_ADC_Init();

  //**Reset before starting
  W5500_Reset();

  //**Configure Socket 0
  W5500_SocketConfig();

  //**Network Configuration
  W5500_NetworkConfig();

  //**Open TCP Server
  W5500_OpenServer();


  uint32_t lastSendTime = 0;

  while(1)
  {
      W5500_CheckSocket();

      if(socketStatus == SOCK_ESTABLISHED)
      {
          if(HAL_GetTick() - lastSendTime >= 250)
          {
              lastSendTime = HAL_GetTick();

              //**Read ADC value
              analogData = READ_ADC_VALUE();

              //**Convert ADC value to the text
              messageLength = snprintf(
                  (char*)txMessage,
                  sizeof(txMessage),
                  "ADC: %lu\r\n",
                  (unsigned long)analogData
              );

              //**Convey over the TCP
              if(messageLength > 0 && messageLength < sizeof(txMessage))
              {
                  W5500_Send(txMessage, messageLength);
              }
          }
      }
  }

}

//**System Clock Configuration
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK|RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

//**ADC Initialization Function
static void MX_ADC_Init(void)
{
  ADC_ChannelConfTypeDef sConfig = {0};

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

  sConfig.Channel = ADC_CHANNEL_0;
  sConfig.Rank = ADC_RANK_CHANNEL_NUMBER;
  sConfig.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;
  if (HAL_ADC_ConfigChannel(&hadc, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
}

//**SPI1 Initialization Function
static void MX_SPI1_Init(void)
{
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_16;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 7;
  hspi1.Init.CRCLength = SPI_CRC_LENGTH_DATASIZE;
  hspi1.Init.NSSPMode = SPI_NSS_PULSE_ENABLE;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
}

//**GPIO Initialization Function
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5|GPIO_PIN_6, GPIO_PIN_SET);

  GPIO_InitStruct.Pin = GPIO_PIN_5|GPIO_PIN_6;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}

//**Socket configuration
void W5500_SocketConfig(void)
{
    //**TCP Mode
    W5500_Write(0x0000, SOCKET0_BLOCK, &MODE, 1);

    //**Port 5000 - In case of Socket 0 Port = 5000(0x1388)
    W5500_Write(0x0004, SOCKET0_BLOCK, PORT, 1);
}


//**Network configuration
void W5500_NetworkConfig(void)
{
	//**BSB is 0x00 because of using common register
    W5500_Write(0x0001, 0x00, GATEWAY, 4);
    W5500_Write(0x0005, 0x00, SUBNET, 4);
    W5500_Write(0x0009, 0x00, MAC, 6);
    W5500_Write(0x000F, 0x00, IP, 4);
}


//**This function is executed in case of error occurrence.
void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
  }
}
