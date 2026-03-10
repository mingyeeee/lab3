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
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef enum
{
  KEY_NONE = -1,
  KEY_0 = 0,
  KEY_1,
  KEY_2,
  KEY_3,
  KEY_4,
  KEY_5,
  KEY_6,
  KEY_7,
  KEY_8,
  KEY_9,
  KEY_FN,
  KEY_NEXT_BACK
} KeypadKey_t;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define KEYPAD_POLL_MS      (20u)   /* main loop pace */
#define KEYPAD_READ_DELAY_MS (10u)  /* small delay after IRQ goes active */

/* Touch keypad (I2C) address from lab guide figure: Address = 0x5A << 1
 * This is already the STM32 HAL format (7-bit address shifted left by 1).
 * So 0x5A<<1 = 0xB4.
 */
#define TOUCH_KEYPAD_I2C_ADDR   (0x5Au << 1)   /* 0xB4 */

/* Simple debounce delay in ms */
#define KEYPAD_DEBOUNCE_MS      (30u)

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c2;

UART_HandleTypeDef hlpuart1;

/* USER CODE BEGIN PV */
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_LPUART1_UART_Init(void);
static void MX_I2C2_Init(void);
static void MX_ICACHE_Init(void);
/* USER CODE BEGIN PFP */

static HAL_StatusTypeDef TouchKeypad_ReadMask(uint16_t *mask);
static uint16_t TouchKeypad_GetStableMask(void);


/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/* Returns a single key (edge detected).
 * Assumes only one key is pressed at a time.
 * If multiple bits are set, returns KEY_NONE.
 */
static KeypadKey_t TouchKeypad_GetSingleKey(void)
{
  static uint16_t last_mask = 0;

  uint16_t mask = TouchKeypad_GetStableMask();

  /* Rising edge detection */
  uint16_t new_presses = (uint16_t)(mask & (uint16_t)(~last_mask));
  last_mask = mask;

  if (new_presses == 0)
    return KEY_NONE;

  /* Ensure only one bit is set */
  if ((new_presses & (new_presses - 1)) != 0)
    return KEY_NONE;  /* Multiple keys pressed */

  /* Find which bit */
  for (uint8_t i = 0; i < 12; i++)
  {
    if (new_presses & (1u << i))
      return (KeypadKey_t)i;
  }

  return KEY_NONE;
}

static void TouchKeypad_PrintKeyEnum(KeypadKey_t key)
{
  switch (key)
  {
    case KEY_0:  printf("Touch key: 0\r\n"); break;
    case KEY_1:  printf("Touch key: 1\r\n"); break;
    case KEY_2:  printf("Touch key: 2\r\n"); break;
    case KEY_3:  printf("Touch key: 3\r\n"); break;
    case KEY_4:  printf("Touch key: 4\r\n"); break;
    case KEY_5:  printf("Touch key: 5\r\n"); break;
    case KEY_6:  printf("Touch key: 6\r\n"); break;
    case KEY_7:  printf("Touch key: 7\r\n"); break;
    case KEY_8:  printf("Touch key: 8\r\n"); break;
    case KEY_9:  printf("Touch key: 9\r\n"); break;
    case KEY_FN: printf("Touch key: Fn\r\n"); break;
    case KEY_NEXT_BACK: printf("Touch key: Next/Back\r\n"); break;
    default: break;
  }
}
/* Read 2 bytes from the touch keypad (bitmask for 12 keys / multi-touch). */
static HAL_StatusTypeDef TouchKeypad_ReadMask(uint16_t *mask)
{
  if (mask == NULL) return HAL_ERROR;

  uint8_t rx[2] = {0, 0};

  HAL_StatusTypeDef st = HAL_I2C_Master_Receive(&hi2c2,
                                                TOUCH_KEYPAD_I2C_ADDR,
                                                rx,
                                                2,
                                                100);
  if (st != HAL_OK) return st;

  /* LSB-first assumption */
  *mask = (uint16_t)rx[0] | ((uint16_t)rx[1] << 8);

  /* Keep only 12 bits (12 electrodes/keys) */
  *mask &= 0x0FFFu;

  return HAL_OK;
}

/* Debounced read: read twice and accept only if stable. */
static uint16_t TouchKeypad_GetStableMask(void)
{
  uint16_t m1 = 0, m2 = 0;

  if (TouchKeypad_ReadMask(&m1) != HAL_OK) return 0;
  HAL_Delay(KEYPAD_DEBOUNCE_MS);
  if (TouchKeypad_ReadMask(&m2) != HAL_OK) return 0;

  if (m1 != m2) return 0;
  return m1;
}

static void TouchKeypad_Init(void)
{
  uint8_t cmd[2];

  // Soft reset
  cmd[0] = 0x80;
  cmd[1] = 0x63;
  HAL_I2C_Master_Transmit(&hi2c2, TOUCH_KEYPAD_I2C_ADDR, cmd, 2, 100);
  HAL_Delay(5);

  // Enable electrodes
  cmd[0] = 0x5E;
  cmd[1] = 0x0F;
  HAL_I2C_Master_Transmit(&hi2c2, TOUCH_KEYPAD_I2C_ADDR, cmd, 2, 100);
  HAL_Delay(10);
}


/* Retarget printf to LPUART1 */
int _write(int file, char *ptr, int len)
{
  (void)file;
  HAL_UART_Transmit(&hlpuart1, (uint8_t*)ptr, len, HAL_MAX_DELAY);
  return len;
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  HAL_Init();
  SystemClock_Config();

  MX_GPIO_Init();
  MX_LPUART1_UART_Init();
  MX_I2C2_Init();
  TouchKeypad_Init();
  MX_ICACHE_Init();

  /* USER CODE BEGIN 2 */
  printf("Welcome to STM32 world !\r\n");
  printf("Touch keypad I2C address (HAL format): 0x%02X\r\n", (unsigned)TOUCH_KEYPAD_I2C_ADDR);
  /* USER CODE END 2 */

  /* USER CODE BEGIN WHILE */


  while (1)
  {
    /* USER CODE BEGIN 3 */

    //printf("count: %d\r\n", counter++);

    /* PB5 is the interrupt output from the touch module (often active LOW). */
	  printf("PB5=%d\r\n", (int)HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_5));
	  HAL_Delay(200);
	 if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_5) == GPIO_PIN_RESET)
	  {
	    HAL_Delay(KEYPAD_READ_DELAY_MS);

	    KeypadKey_t key = TouchKeypad_GetSingleKey();

	    if (key != KEY_NONE)
	    {
	      TouchKeypad_PrintKeyEnum(key);
	    }
	  }
    HAL_Delay(KEYPAD_POLL_MS);

    /* USER CODE END 3 */
  }
  /* USER CODE END WHILE */
}
/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE0) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_MSI;
  RCC_OscInitStruct.MSIState = RCC_MSI_ON;
  RCC_OscInitStruct.MSICalibrationValue = RCC_MSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.MSIClockRange = RCC_MSIRANGE_6;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_MSI;
  RCC_OscInitStruct.PLL.PLLM = 1;
  RCC_OscInitStruct.PLL.PLLN = 55;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV7;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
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

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C2_Init(void)
{

  /* USER CODE BEGIN I2C2_Init 0 */

  /* USER CODE END I2C2_Init 0 */

  /* USER CODE BEGIN I2C2_Init 1 */

  /* USER CODE END I2C2_Init 1 */
  hi2c2.Instance = I2C2;
  hi2c2.Init.Timing = 0x60514452;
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
  /* USER CODE BEGIN I2C2_Init 2 */

  /* USER CODE END I2C2_Init 2 */

}

/**
  * @brief ICACHE Initialization Function
  * @param None
  * @retval None
  */
static void MX_ICACHE_Init(void)
{

  /* USER CODE BEGIN ICACHE_Init 0 */

  /* USER CODE END ICACHE_Init 0 */

  /* USER CODE BEGIN ICACHE_Init 1 */

  /* USER CODE END ICACHE_Init 1 */

  /** Enable instruction cache (default 2-ways set associative cache)
  */
  if (HAL_ICACHE_Enable() != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ICACHE_Init 2 */

  /* USER CODE END ICACHE_Init 2 */

}

/**
  * @brief LPUART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_LPUART1_UART_Init(void)
{

  /* USER CODE BEGIN LPUART1_Init 0 */

  /* USER CODE END LPUART1_Init 0 */

  /* USER CODE BEGIN LPUART1_Init 1 */

  /* USER CODE END LPUART1_Init 1 */
  hlpuart1.Instance = LPUART1;
  hlpuart1.Init.BaudRate = 115200;
  hlpuart1.Init.WordLength = UART_WORDLENGTH_8B;
  hlpuart1.Init.StopBits = UART_STOPBITS_1;
  hlpuart1.Init.Parity = UART_PARITY_NONE;
  hlpuart1.Init.Mode = UART_MODE_TX_RX;
  hlpuart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  hlpuart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  hlpuart1.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  hlpuart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  hlpuart1.FifoMode = UART_FIFOMODE_DISABLE;
  if (HAL_UART_Init(&hlpuart1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&hlpuart1, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&hlpuart1, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&hlpuart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN LPUART1_Init 2 */

  /* USER CODE END LPUART1_Init 2 */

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
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOG_CLK_ENABLE();
  HAL_PWREx_EnableVddIO2();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin : PB5 */
  GPIO_InitStruct.Pin = GPIO_PIN_5;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;   /* Interrupt line is often open-drain */
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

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
