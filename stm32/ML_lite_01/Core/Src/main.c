/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
 #include <string.h>
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "network.h"
#include "ai_platform.h"
#include "network_data.h"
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

COM_InitTypeDef BspCOMInit;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
AI_ALIGNED(4) static ai_u8 activations[AI_NETWORK_DATA_ACTIVATIONS_SIZE];
AI_ALIGNED(4) static ai_float input_data[AI_NETWORK_IN_1_SIZE];
AI_ALIGNED(4) static uint8_t image_buffer[96 * 96 * 3];
AI_ALIGNED(4) static ai_float output_data[AI_NETWORK_OUT_1_SIZE];
/* USER CODE END PV */
/* USER CODE BEGIN PV */

EXTI_HandleTypeDef H_EXTI_13;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void SystemPower_Config(void);
static void MX_GPIO_Init(void);
static void MX_ICACHE_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */
// Redirection de printf vers l'UART
int _write(int file, char *ptr, int len)
{
    HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t *)ptr, len, HAL_MAX_DELAY);
    return len;
}

// Stubs pour l'éditeur de liens
int _close(int file) { return -1; }
int _fstat(int file, struct stat *st) { st->st_mode = S_IFCHR; return 0; }
int _isatty(int file) { return 1; }
int _lseek(int file, int ptr, int dir) { return 0; }
int _read(int file, char *ptr, int len) { return 0; }
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static ai_handle network = AI_HANDLE_NULL;

static bool ai_app_init(void)
{
    ai_error err;
    ai_buffer activations_buffer = AI_NETWORK_DATA_ACTIVATIONS(activations);
    ai_buffer weights_buffer = AI_NETWORK_DATA_WEIGHTS(ai_network_data_weights_get());
    err = ai_network_create_and_init(&network,
                                     (const ai_handle *)&activations_buffer,
                                     (const ai_handle *)&weights_buffer);
    if (err.type != AI_ERROR_NONE) {
        printf("AI init error: type=0x%X code=0x%X\n", err.type, err.code);
        return false;
    }
    return true;
}

void prepare_input_from_uint8(void)
{
    for (size_t i = 0; i < sizeof(image_buffer); i++) {
        input_data[i] = (ai_float)image_buffer[i] / 255.0f;
    }
}

void run_inference_on_received_data(void)
{
    if (network == AI_HANDLE_NULL) {
        printf("Network not initialized!\n");
        return;
    }

    ai_buffer *in  = ai_network_inputs_get(network, NULL);
    ai_buffer *out = ai_network_outputs_get(network, NULL);

    in[0].data  = AI_HANDLE_PTR(input_data);
    out[0].data = AI_HANDLE_PTR(output_data);

    ai_i32 n_batch = ai_network_run(network, &in[0], &out[0]);
    if (n_batch != 1) {
        printf("Inference error\n");
        return;
    }

    uint32_t best = 0;
    ai_float best_p = output_data[0];

    for (uint32_t i = 1; i < AI_NETWORK_OUT_1_SIZE; ++i) {
        if (output_data[i] > best_p) {
            best   = i;
            best_p = output_data[i];
        }
    }

    // Inside run_inference_on_received_data() function, AFTER ai_network_run()
    HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)"[DEBUG] Inference complete.\r\n", strlen("[DEBUG] Inference complete.\r\n"), HAL_MAX_DELAY);

    // Instead of the complex snprintf call, send a simple message
    char class_msg[10];
    snprintf(class_msg, sizeof(class_msg), "%u\n", (unsigned int)best);
    HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)class_msg, strlen(class_msg), HAL_MAX_DELAY);
}

#include <string.h> // Ensure this is included at the top of main.c

void receive_and_infer(void)
{
    uint8_t start_byte;
    uint32_t data_len = 0;

    // Debug: Confirmer le début de la réception
    HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)"[DEBUG] Attente du byte de debut (STX)...\r\n",
                      strlen("[DEBUG] Attente du byte de debut (STX)...\r\n"), HAL_MAX_DELAY);

    if (HAL_UART_Receive(&hcom_uart[COM1], &start_byte, 1, 5000) != HAL_OK || start_byte != 0x02) {
        printf("Erreur: pas de STX\n");
        return;
    }

    // Debug: Confirmer la réception du STX
    HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)"[DEBUG] STX recu. Attente de la taille.\r\n",
                      strlen("[DEBUG] STX recu. Attente de la taille.\r\n"), HAL_MAX_DELAY);

    if (HAL_UART_Receive(&hcom_uart[COM1], (uint8_t*)&data_len, 4, 1000) != HAL_OK) {
        printf("Erreur: pas de LEN\n");
        return;
    }

    // Debug: Afficher la taille reçue pour confirmation
    char len_msg[50];
    snprintf(len_msg, sizeof(len_msg), "[DEBUG] Taille de donnees recue: %lu octets.\r\n", data_len);
    HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)len_msg, strlen(len_msg), HAL_MAX_DELAY);

    if (data_len != sizeof(image_buffer)) {
        printf("Erreur: taille inattendue (%lu vs %u)\n", data_len, (unsigned int)sizeof(image_buffer));
        __HAL_UART_FLUSH_DRREGISTER(&hcom_uart[COM1]);
        return;
    }

    // Debug: Confirmer le début de la réception des données de l'image
    HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)"[DEBUG] Attente des donnees de l'image...\r\n",
                      strlen("[DEBUG] Attente des donnees de l'image...\r\n"), HAL_MAX_DELAY);

    if (HAL_UART_Receive(&hcom_uart[COM1], image_buffer, data_len, 10000) != HAL_OK) {
        printf("Erreur: echec reception DATA\n");
        return;
    }

    // Debug: Confirmer la fin de la réception des données de l'image
    HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)"[DEBUG] Donnees de l'image recues. Attente du byte de fin.\r\n",
                      strlen("[DEBUG] Donnees de l'image recues. Attente du byte de fin.\r\n"), HAL_MAX_DELAY);

    uint8_t end_byte;
    if (HAL_UART_Receive(&hcom_uart[COM1], &end_byte, 1, 1000) != HAL_OK || end_byte != 0x03) {
        printf("Erreur: pas de ETX\n");
        return;
    }

    // Debug: Confirmer que toute la trame est reçue et correcte
    HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)"[DEBUG] ETX recu. Communication complete.\r\n",
                      strlen("[DEBUG] ETX recu. Communication complete.\r\n"), HAL_MAX_DELAY);

    printf("Image reçue. Début de l'inférence...\n");
    prepare_input_from_uint8();
    run_inference_on_received_data();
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

    // ... all your initialization code ...

    /* Initialize COM1 port */
    BspCOMInit.BaudRate   = 115200;
    BspCOMInit.WordLength = COM_WORDLENGTH_8B;
    BspCOMInit.StopBits   = COM_STOPBITS_1;
    BspCOMInit.Parity     = COM_PARITY_NONE;
    BspCOMInit.HwFlowCtl  = COM_HWCONTROL_NONE;
    if (BSP_COM_Init(COM1, &BspCOMInit) != BSP_ERROR_NONE)
    {
        Error_Handler();
    }

    // Transmit the ready signal here, after UART initialization
    HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)"ready\r\n", strlen("ready\r\n"), HAL_MAX_DELAY);

    /* Infinite loop */
    while (1){
        receive_and_infer();
    }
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
  if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_MSI;
  RCC_OscInitStruct.MSIState = RCC_MSI_ON;
  RCC_OscInitStruct.MSICalibrationValue = RCC_MSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.MSIClockRange = RCC_MSIRANGE_0;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_MSI;
  RCC_OscInitStruct.PLL.PLLMBOOST = RCC_PLLMBOOST_DIV4;
  RCC_OscInitStruct.PLL.PLLM = 3;
  RCC_OscInitStruct.PLL.PLLN = 10;
  RCC_OscInitStruct.PLL.PLLP = 2;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 1;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLLVCIRANGE_1;
  RCC_OscInitStruct.PLL.PLLFRACN = 0;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_PCLK3;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief Power Configuration
  * @retval None
  */
static void SystemPower_Config(void)
{
  HAL_PWREx_EnableVddIO2();

  /*
   * Disable the internal Pull-Up in Dead Battery pins of UCPD peripheral
   */
  HAL_PWREx_DisableUCPDDeadBattery();

  /*
   * Switch to SMPS regulator instead of LDO
   */
  if (HAL_PWREx_ConfigSupply(PWR_SMPS_SUPPLY) != HAL_OK)
  {
    Error_Handler();
  }
/* USER CODE BEGIN PWR */
/* USER CODE END PWR */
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

  /** Enable instruction cache in 1-way (direct mapped cache)
  */
  if (HAL_ICACHE_ConfigAssociativityMode(ICACHE_1WAY) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_ICACHE_Enable() != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ICACHE_Init 2 */

  /* USER CODE END ICACHE_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart2, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart2, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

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
  __HAL_RCC_GPIOG_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOG, GPIO_PIN_2, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_RESET);

  /*Configure GPIO pin : PC13 */
  GPIO_InitStruct.Pin = GPIO_PIN_13;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : PG2 */
  GPIO_InitStruct.Pin = GPIO_PIN_2;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);

  /*Configure GPIO pin : PC7 */
  GPIO_InitStruct.Pin = GPIO_PIN_7;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pins : PA9 PA10 */
  GPIO_InitStruct.Pin = GPIO_PIN_9|GPIO_PIN_10;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.Alternate = GPIO_AF7_USART1;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : PB7 */
  GPIO_InitStruct.Pin = GPIO_PIN_7;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI13_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI13_IRQn);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM17 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM17)
  {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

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
