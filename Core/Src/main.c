/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;

I2C_HandleTypeDef hi2c1;

SPI_HandleTypeDef hspi1;

TIM_HandleTypeDef htim2;
TIM_HandleTypeDef htim3;

UART_HandleTypeDef huart1;
DMA_HandleTypeDef hdma_usart1_tx;

/* USER CODE BEGIN PV */
volatile uint8_t buttonInterruptFlag = 0;
volatile uint32_t lastButtonInterruptTime = 0;
uint32_t buttonCheckTime = 0;
GPIO_PinState ledState = GPIO_PIN_SET;
#define BUTTON_DEBOUNCE_DELAY 20U
uint32_t lastLedToggleTime = 0;
#define LED_BLINK_INTERVAL 500U
uint8_t pwmBrightness = 25;
uint32_t adcValue = 0;
uint32_t adcMillivolts = 0;
uint32_t lastUartTransmitTime = 0;
#define UART_TRANSMIT_INTERVAL 250U
char uartBuffer[100];
uint8_t spiData[] = {0xA5, 0x5A, 0x01, 0x02};
uint32_t lastSpiTransmitTime = 0;
#define SPI_TRANSMIT_INTERVAL 1000U
volatile uint8_t uartTxComplete = 1;
#define UART_RX_BUFFER_SIZE 64
uint8_t uartRxData;
volatile uint8_t uartRxBuffer[UART_RX_BUFFER_SIZE];
volatile uint16_t uartRxHead = 0;
volatile uint16_t uartRxTail = 0;
volatile uint32_t uartRxOverflowCount = 0;
#define UART_COMMAND_SIZE 32
char uartCommandBuffer[UART_COMMAND_SIZE];
uint8_t uartCommandIndex = 0;
uint8_t uartCommandOverflow = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_TIM2_Init(void);
static void MX_TIM3_Init(void);
static void MX_ADC1_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_I2C1_Init(void);
static void MX_SPI1_Init(void);
/* USER CODE BEGIN PFP */
static void I2C_Scan(void);
static void ScanI2CDevices(void);
void processUartCommand(char *command);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void setLedBrightness(uint8_t percentage)
{
    if (percentage > 100)
    {
        percentage = 100;
    }

    uint32_t pulse = ((uint32_t)(__HAL_TIM_GET_AUTORELOAD(&htim3) + 1U)
                      * percentage) / 100U;

    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, pulse);
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_TIM2_Init();
  MX_TIM3_Init();
  MX_ADC1_Init();
  MX_USART1_UART_Init();
  MX_I2C1_Init();
  MX_SPI1_Init();
  /* USER CODE BEGIN 2 */
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, ledState);

  HAL_TIM_Base_Start_IT(&htim2);
  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
  setLedBrightness(25);
  I2C_Scan();
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
  ScanI2CDevices();
  HAL_UART_Receive_IT(&huart1, &uartRxData, 1);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	  /* USER CODE BIGIN 3 */
	  /* Process received UART data */
	  if (uartRxTail != uartRxHead)
	  {
	      uint8_t command = uartRxBuffer[uartRxTail];

	      uartRxTail = (uartRxTail + 1U) % UART_RX_BUFFER_SIZE;

	      /* Assemble complete UART commands */
	      if (command == '\r' || command == '\n')
	      {
	          if (uartCommandIndex > 0 && uartCommandOverflow == 0)
	          {
	              uartCommandBuffer[uartCommandIndex] = '\0';

	              processUartCommand(uartCommandBuffer);
	          }

	          uartCommandIndex = 0;
	          uartCommandOverflow = 0;
	      }
	      else if (uartCommandOverflow == 0)
	      {
	          if (uartCommandIndex < (UART_COMMAND_SIZE - 1))
	          {
	              uartCommandBuffer[uartCommandIndex] = (char)command;
	              uartCommandIndex++;
	          }
	          else
	          {
	              uartCommandIndex = 0;
	              uartCommandOverflow = 1;
	          }
	      }
	  }

	  /* Non-blocking SPI transmission */
	  if ((HAL_GetTick() - lastSpiTransmitTime) >= SPI_TRANSMIT_INTERVAL)
	  {
	      lastSpiTransmitTime = HAL_GetTick();

	      HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);

	      HAL_SPI_Transmit(&hspi1, spiData, sizeof(spiData), HAL_MAX_DELAY);

	      HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
	  }

	  /* Process button interrupt */
	  if (buttonInterruptFlag == 1)
	  {
	      buttonCheckTime = HAL_GetTick();

	      if ((buttonCheckTime - lastButtonInterruptTime) >= BUTTON_DEBOUNCE_DELAY)
	      {
	          buttonInterruptFlag = 0;

	          if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_SET)
	          {
	              pwmBrightness += 25;

	              if (pwmBrightness > 100)
	              {
	                  pwmBrightness = 0;
	              }

	              setLedBrightness(pwmBrightness);
	          }
	      }
	  }

	  /* Read ADC */
	  HAL_ADC_Start(&hadc1);

	  if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK)
	  {
	      adcValue = HAL_ADC_GetValue(&hadc1);

	      adcMillivolts = (adcValue * 3300U) / 4095U;
	  }

	  /* UART transmission using DMA */
	  if ((HAL_GetTick() - lastUartTransmitTime) >= UART_TRANSMIT_INTERVAL
	      && uartTxComplete == 1)
	  {
	      lastUartTransmitTime = HAL_GetTick();

	      snprintf(uartBuffer, sizeof(uartBuffer),
	               "ADC Value: %lu | Voltage: %lu.%03lu V\r\n",
	               (unsigned long)adcValue,
	               (unsigned long)(adcMillivolts / 1000U),
	               (unsigned long)(adcMillivolts % 1000U));

	      uartTxComplete = 0;

	      if (HAL_UART_Transmit_DMA(&huart1, (uint8_t *)uartBuffer,
	                                strlen(uartBuffer)) != HAL_OK)
	      {
	          uartTxComplete = 1;
	      }
	  }

  /* USER CODE END 3 */
}
}
/**
  * @brief System Clock Configuration
  * @retval None
  *
  */ /* USER CODE BEGIN 4 */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI_DIV2;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV4;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}
/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{
  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Common config
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 1;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_1;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_8;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 35999;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 499;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */

}

/**
  * @brief TIM3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM3_Init(void)
{

  /* USER CODE BEGIN TIM3_Init 0 */

  /* USER CODE END TIM3_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM3_Init 1 */

  /* USER CODE END TIM3_Init 1 */
  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 35;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 999;
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim3, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 500;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM3_Init 2 */

  /* USER CODE END TIM3_Init 2 */
  HAL_TIM_MspPostInit(&htim3);

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Channel4_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel4_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel4_IRQn);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);

  /*Configure GPIO pin : LED_Pin */
  GPIO_InitStruct.Pin = LED_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : PA0 */
  GPIO_InitStruct.Pin = GPIO_PIN_0;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : PA4 */
  GPIO_InitStruct.Pin = GPIO_PIN_4;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI0_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI0_IRQn);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM2)
    {
        /* TIM2 interrupt handled here */
    }
}
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == GPIO_PIN_0)
    {
        lastButtonInterruptTime = HAL_GetTick();
        buttonInterruptFlag = 1;
    }
}
static void I2C_Scan(void)
{
    uint8_t address;
    uint8_t deviceFound = 0;

    snprintf(uartBuffer, sizeof(uartBuffer),
             "Starting I2C scan...\r\n");

    HAL_UART_Transmit(&huart1, (uint8_t *)uartBuffer,
                      strlen(uartBuffer), HAL_MAX_DELAY);

    for (address = 0x08; address <= 0x77; address++)
    {
        if (HAL_I2C_IsDeviceReady(&hi2c1,
                                  (uint16_t)(address << 1),
                                  2,
                                  10) == HAL_OK)
        {
            deviceFound = 1;

            snprintf(uartBuffer, sizeof(uartBuffer),
                     "I2C device found at address: 0x%02X\r\n",
                     (unsigned int)address);

            HAL_UART_Transmit(&huart1, (uint8_t *)uartBuffer,
                              strlen(uartBuffer), HAL_MAX_DELAY);
        }
    }

    if (deviceFound == 0)
    {
        snprintf(uartBuffer, sizeof(uartBuffer),
                 "No I2C devices found.\r\n");

        HAL_UART_Transmit(&huart1, (uint8_t *)uartBuffer,
                          strlen(uartBuffer), HAL_MAX_DELAY);
    }
}
static void ScanI2CDevices(void)
{
    uint8_t found = 0;

    snprintf(uartBuffer, sizeof(uartBuffer),
             "Starting I2C scan...\r\n");

    HAL_UART_Transmit(&huart1, (uint8_t *)uartBuffer,
                      strlen(uartBuffer), HAL_MAX_DELAY);

    for (uint8_t address = 0x08; address <= 0x77; address++)
    {
        if (HAL_I2C_IsDeviceReady(&hi2c1,
                                  (uint16_t)(address << 1),
                                  2, 10) == HAL_OK)
        {
            found = 1;

            snprintf(uartBuffer, sizeof(uartBuffer),
                     "I2C device found at address: 0x%02X\r\n",
                     address);

            HAL_UART_Transmit(&huart1, (uint8_t *)uartBuffer,
                              strlen(uartBuffer), HAL_MAX_DELAY);
        }
    }

    if (found == 0)
    {
        snprintf(uartBuffer, sizeof(uartBuffer),
                 "No I2C devices found.\r\n");

        HAL_UART_Transmit(&huart1, (uint8_t *)uartBuffer,
                          strlen(uartBuffer), HAL_MAX_DELAY);
    }
}
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        uint16_t nextHead =
            (uartRxHead + 1U) % UART_RX_BUFFER_SIZE;

        if (nextHead != uartRxTail)
        {
            uartRxBuffer[uartRxHead] = uartRxData;
            uartRxHead = nextHead;
        }
        else
        {
            uartRxOverflowCount++;
        }

        HAL_UART_Receive_IT(&huart1, &uartRxData, 1);
    }
}


void processUartCommand(char *command)
{
    /* Turn LED ON */
    if (strcmp(command, "LED ON") == 0)
    {
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);

        snprintf(uartBuffer, sizeof(uartBuffer),
                 "LED turned ON\r\n");
    }

    /* Turn LED OFF */
    else if (strcmp(command, "LED OFF") == 0)
    {
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);

        snprintf(uartBuffer, sizeof(uartBuffer),
                 "LED turned OFF\r\n");
    }

    /* Process PWM brightness command */
    else if (strncmp(command, "PWM ", 4) == 0)
    {
        char *endptr;
        long brightness;

        brightness = strtol(command + 4, &endptr, 10);

        while (*endptr == ' ')
        {
            endptr++;
        }

        if (endptr != command + 4 &&
            *endptr == '\0' &&
            brightness >= 0 &&
            brightness <= 100)
        {
            pwmBrightness = (uint8_t)brightness;

            setLedBrightness(pwmBrightness);

            snprintf(uartBuffer, sizeof(uartBuffer),
                     "PWM brightness set to %d%%\r\n",
                     pwmBrightness);
        }
        else
        {
            snprintf(uartBuffer, sizeof(uartBuffer),
                     "Error: brightness must be between 0 and 100\r\n");
        }
    }
    else
    {
        snprintf(uartBuffer, sizeof(uartBuffer),
                 "Error: unknown command\r\n");
    }

    /* Send command response using UART DMA */
    if (uartTxComplete == 1)
    {
        uartTxComplete = 0;

        if (HAL_UART_Transmit_DMA(&huart1,
                                  (uint8_t *)uartBuffer,
                                  strlen(uartBuffer)) != HAL_OK)
        {
            uartTxComplete = 1;
        }
    }
}

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
