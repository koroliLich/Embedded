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
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include "led_driver.h"
#include "queue.h"
#include <string.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

typedef enum {
	CMD_NONE,
    CMD_ON,
	CMD_OFF,
	CMD_FLASH,
	CMD_BLINK
} CommandType_e;

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define TIMER_PERIOD_MS 10

#define UART_TIMEOUT 100

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
UART_HandleTypeDef huart3;

/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for TaskUART */
osThreadId_t TaskUARTHandle;
const osThreadAttr_t TaskUART_attributes = {
  .name = "TaskUART",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for TaskLED */
osThreadId_t TaskLEDHandle;
const osThreadAttr_t TaskLED_attributes = {
  .name = "TaskLED",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for QueueLEDCommands */
osMessageQueueId_t QueueLEDCommandsHandle;
const osMessageQueueAttr_t QueueLEDCommands_attributes = {
  .name = "QueueLEDCommands"
};
/* Definitions for BinarySemUART */
osSemaphoreId_t BinarySemUARTHandle;
const osSemaphoreAttr_t BinarySemUART_attributes = {
  .name = "BinarySemUART"
};
/* USER CODE BEGIN PV */

LedSettings_t myLeds[] = {
		{GPIOD, GPIO_PIN_12},
		{GPIOD, GPIO_PIN_13},
		{GPIOD, GPIO_PIN_14},
		{GPIOD, GPIO_PIN_15}
};

osTimerId_t ledTimerHandle;

uint8_t rx_byte;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART3_UART_Init(void);
void StartDefaultTask(void *argument);
void StartTaskUART(void *argument);
void StartTaskLED(void *argument);

/* USER CODE BEGIN PFP */

void LedTimer_Callback(void *argument);

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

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

  LedDriver_Init(myLeds, 4);

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USART3_UART_Init();
  /* USER CODE BEGIN 2 */

  const osTimerAttr_t ledTimer_attributes = {
		  .name = "LEDTimer"
  };

  ledTimerHandle = osTimerNew(LedTimer_Callback, osTimerPeriodic, NULL, &ledTimer_attributes);

  if (ledTimerHandle != NULL) {
          osTimerStart(ledTimerHandle, TIMER_PERIOD_MS);
  }

  /* USER CODE END 2 */

  /* Init scheduler */
  osKernelInitialize();

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* Create the semaphores(s) */
  /* creation of BinarySemUART */
  BinarySemUARTHandle = osSemaphoreNew(1, 1, &BinarySemUART_attributes);

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* Create the queue(s) */
  /* creation of QueueLEDCommands */
  QueueLEDCommandsHandle = osMessageQueueNew (5, sizeof(uint16_t), &QueueLEDCommands_attributes);

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* creation of TaskUART */
  TaskUARTHandle = osThreadNew(StartTaskUART, NULL, &TaskUART_attributes);

  /* creation of TaskLED */
  TaskLEDHandle = osThreadNew(StartTaskLED, NULL, &TaskLED_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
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
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief USART3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART3_UART_Init(void)
{

  /* USER CODE BEGIN USART3_Init 0 */

  /* USER CODE END USART3_Init 0 */

  /* USER CODE BEGIN USART3_Init 1 */

  /* USER CODE END USART3_Init 1 */
  huart3.Instance = USART3;
  huart3.Init.BaudRate = 115200;
  huart3.Init.WordLength = UART_WORDLENGTH_8B;
  huart3.Init.StopBits = UART_STOPBITS_1;
  huart3.Init.Parity = UART_PARITY_NONE;
  huart3.Init.Mode = UART_MODE_TX_RX;
  huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart3.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart3) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART3_Init 2 */

  /* USER CODE END USART3_Init 2 */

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
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12|GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15, GPIO_PIN_RESET);

  /*Configure GPIO pins : PD12 PD13 PD14 PD15 */
  GPIO_InitStruct.Pin = GPIO_PIN_12|GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

void LedTimer_Callback(void *argument) {
    LedDriver_TimerTask();
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    if (huart->Instance == USART3) {
        osSemaphoreRelease(BinarySemUARTHandle);
    }
}

/* USER CODE END 4 */

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN 5 */
  /* Infinite loop */
  for(;;)
  {
	  osDelay(1);
  }
  /* USER CODE END 5 */
}

/* USER CODE BEGIN Header_StartTaskUART */
/**
* @brief Function implementing the myTaskUART thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTaskUART */
void StartTaskUART(void *argument)
{
  /* USER CODE BEGIN StartTaskUART */

	uint8_t current_byte;

	uint8_t menu_level = 0; // 0 - choice led, 1 - choice mode for leds
	uint8_t selected_led_index = 0;

	const char *leds_msg = 	"\r\n-----Main menu-----"
							"\r\nChoice LED:"
							"\r\n1. Green"
							"\r\n2. Orange"
							"\r\n3. Red"
							"\r\n4. Blue\r\n";

	const char *mode_msg = 	"\r\n\r\nSet mode for LED:"
							"\r\n1. ON"
							"\r\n2. OFF"
							"\r\n3. Flash"
							"\r\n4. Blink\r\n";

	const char *error_msg = "\r\nUnknown Command (use 1-4 to control)\r\n";

	const char *status_msg;


	HAL_UART_Transmit(&huart3, (uint8_t*)leds_msg, strlen(leds_msg), UART_TIMEOUT);

	HAL_UART_Receive_IT(&huart3, &rx_byte, 1);

  /* Infinite loop */
  for(;;)
  {
	  if (osSemaphoreAcquire(BinarySemUARTHandle, osWaitForever) == osOK) {
		  current_byte = rx_byte;

		  HAL_UART_Receive_IT(&huart3, &rx_byte, 1);

		  if (current_byte == 0 || current_byte == 0xFF) continue;

		  if (current_byte == 0x08) { // 0x08 - backspace
			  if (menu_level == 1) {
				  menu_level = 0;
				  HAL_UART_Transmit(&huart3, (uint8_t*)"<< Back\r\n", 9, UART_TIMEOUT);
				  HAL_UART_Transmit(&huart3, (uint8_t*)leds_msg, strlen(leds_msg), UART_TIMEOUT);
			  }
			  continue;
		  }

		  HAL_UART_Transmit(&huart3, &current_byte, 1, 10);

		  if (menu_level == 0) {
			  if (current_byte >= '1' && current_byte <= '4') {
				  selected_led_index = current_byte - '1';

				  menu_level = 1;
				  HAL_UART_Transmit(&huart3, (uint8_t*)mode_msg, strlen(mode_msg), UART_TIMEOUT);
			  }

			  else {
				  HAL_UART_Transmit(&huart3, (uint8_t*)error_msg, strlen(error_msg), UART_TIMEOUT);
				  HAL_UART_Transmit(&huart3, (uint8_t*)leds_msg, strlen(leds_msg), UART_TIMEOUT);
			  }
		  }

		  else if (menu_level == 1) {

			  CommandType_e cmd = CMD_NONE;

			  switch (current_byte) {
			  	  case '1':
					  cmd = CMD_ON;
					  status_msg = " -> SET ON\r\n";
					  break;
			  	  case '2':
			  		  cmd = CMD_OFF;
			  		  status_msg = " -> SET OFF\r\n";
			  		  break;
			  	  case '3':
			  		  cmd = CMD_FLASH;
			  		  status_msg = " -> SET FLASH\r\n";
			  		  break;
			  	  case '4':
			  		  cmd = CMD_BLINK;
			  		  status_msg = " -> SET BLINK\r\n";
			  		  break;
			  	  default:
			  		  cmd = CMD_NONE;
			  		  status_msg = error_msg;
			  		  break;
			  }
			  HAL_UART_Transmit(&huart3, (uint8_t*)status_msg, strlen(status_msg), UART_TIMEOUT);

			  if (cmd != CMD_NONE) {
				  uint16_t group_package = (selected_led_index << 8) | cmd; //grouping
				  xQueueSend(QueueLEDCommandsHandle, &group_package, 0);
			  }
		  }
	  }
  }
  /* USER CODE END StartTaskUART */
}

/* USER CODE BEGIN Header_StartTaskLED */
/**
* @brief Function implementing the TaskLED thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTaskLED */
void StartTaskLED(void *argument)
{
  /* USER CODE BEGIN StartTaskLED */

	uint16_t received_package;
	uint8_t target_led;
	uint8_t cmd_raw;

  /* Infinite loop */
  for(;;)
  {
	  if (xQueueReceive(QueueLEDCommandsHandle, &received_package, portMAX_DELAY) == pdPASS) {

		  //regrouping
		  target_led = (received_package >> 8) & 0xFF;
		  cmd_raw = received_package & 0xFF;

		  LedState_t newState = LED_STATE_OFF;

		  switch (cmd_raw) {
		  	  case CMD_ON:
		  		  newState = LED_STATE_ON;
		  		  break;
		  	  case CMD_OFF:
		  		  newState = LED_STATE_OFF;
		  		  break;
		  	  case CMD_FLASH:
		  		  newState = LED_STATE_FLASH;
		  		  break;
		  	  case CMD_BLINK:
		  		  newState = LED_STATE_BLINK;
		  		  break;
		  }

		  LedDriver_SetState(target_led, newState);
	  }
  }
  /* USER CODE END StartTaskLED */
}

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM1 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM1)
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
