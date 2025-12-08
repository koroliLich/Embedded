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
    SIG_IGNORE,  // in the start program
    SIG_NUM_1,   // pressed 1
    SIG_NUM_2,   // pressed 2
    SIG_NUM_3,   // pressed 3
    SIG_NUM_4,   // pressed 4
    SIG_BACK,    // pressed backspace
    SIG_UNKNOWN
} UserSignal_e;

typedef enum {
    STATE_MAIN_MENU,
    STATE_MODE_SELECT
} MenuState_e;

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
ADC_HandleTypeDef hadc1;

TIM_HandleTypeDef htim4;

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
		{TIM_CHANNEL_1},
		{TIM_CHANNEL_2},
		{TIM_CHANNEL_3},
		{TIM_CHANNEL_4}
};

osTimerId_t ledTimerHandle;
osTimerId_t adcTimerHandle;

uint8_t rx_byte;

volatile uint16_t global_brightness;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART3_UART_Init(void);
static void MX_ADC1_Init(void);
static void MX_TIM4_Init(void);
void StartDefaultTask(void *argument);
void StartTaskUART(void *argument);
void StartTaskLED(void *argument);

/* USER CODE BEGIN PFP */

void LedTimer_Callback(void *argument);
void ADCTimer_Callback(void *argument);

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
  MX_ADC1_Init();
  MX_TIM4_Init();
  /* USER CODE BEGIN 2 */

  const osTimerAttr_t ledTimer_attributes = {
		  .name = "LEDTimer"
  };

  ledTimerHandle = osTimerNew(LedTimer_Callback, osTimerPeriodic, NULL, &ledTimer_attributes);

  if (ledTimerHandle != NULL) {
          osTimerStart(ledTimerHandle, TIMER_PERIOD_MS);
  }

  const osTimerAttr_t adcTimer_attributes = {
  		  .name = "ADCTimer"
  };

  adcTimerHandle = osTimerNew(ADCTimer_Callback, osTimerPeriodic, NULL, &adcTimer_attributes);

  if (adcTimerHandle != NULL) {
          osTimerStart(adcTimerHandle, TIMER_PERIOD_MS);
  }

  HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_2);
  HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_3);
  HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_4);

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

  /** Configure the global features of the ADC (Clock, Resolution, Data Alignment and number of conversion)
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV2;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 1;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_0;
  sConfig.Rank = 1;
  sConfig.SamplingTime = ADC_SAMPLETIME_3CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief TIM4 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM4_Init(void)
{

  /* USER CODE BEGIN TIM4_Init 0 */

  /* USER CODE END TIM4_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM4_Init 1 */

  /* USER CODE END TIM4_Init 1 */
  htim4.Instance = TIM4;
  htim4.Init.Prescaler = 83;
  htim4.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim4.Init.Period = 999;
  htim4.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim4.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim4) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim4, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim4) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim4, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim4, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim4, &sConfigOC, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim4, &sConfigOC, TIM_CHANNEL_3) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim4, &sConfigOC, TIM_CHANNEL_4) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM4_Init 2 */

  /* USER CODE END TIM4_Init 2 */
  HAL_TIM_MspPostInit(&htim4);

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
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

UserSignal_e DecodeSignal(uint8_t byte) {
    if (byte == 0 || byte == 0xFF) {
        return SIG_IGNORE;
    }

    if (byte == 0x08 || byte == 0x7F) {
        return SIG_BACK;
    }

    switch (byte) {
        case '1': return SIG_NUM_1;
        case '2': return SIG_NUM_2;
        case '3': return SIG_NUM_3;
        case '4': return SIG_NUM_4;
        default:  return SIG_UNKNOWN;
    }
}

void LedTimer_Callback(void *argument) {
    LedDriver_TimerTask();
}

void ADCTimer_Callback(void *argument) {
    HAL_ADC_Start(&hadc1);

    if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK) {
    	global_brightness = HAL_ADC_GetValue(&hadc1);
    }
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

	MenuState_e current_state = STATE_MAIN_MENU;
	UserSignal_e sig;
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

		  // changed to decoding signal
		  sig = DecodeSignal(current_byte);
		  if (sig == SIG_IGNORE) continue;

		  HAL_UART_Transmit(&huart3, &current_byte, 1, 10);

		  switch (current_state) {
		  case STATE_MAIN_MENU:
			  if (sig >= SIG_NUM_1 && sig <= SIG_NUM_4) {
				  selected_led_index = sig - SIG_NUM_1;
				  current_state = STATE_MODE_SELECT;
				  HAL_UART_Transmit(&huart3, (uint8_t*)mode_msg, strlen(mode_msg), UART_TIMEOUT);
			  }
			  else if (sig == SIG_UNKNOWN) {
				  HAL_UART_Transmit(&huart3, (uint8_t*)error_msg, strlen(error_msg), UART_TIMEOUT);
				  HAL_UART_Transmit(&huart3, (uint8_t*)leds_msg, strlen(leds_msg), UART_TIMEOUT);
			  }
			  break;
		  case STATE_MODE_SELECT:
			  if (sig == SIG_BACK) {
				  current_state = STATE_MAIN_MENU;
				  HAL_UART_Transmit(&huart3, (uint8_t*)"<< Back\r\n", 9, UART_TIMEOUT);
				  HAL_UART_Transmit(&huart3, (uint8_t*)leds_msg, strlen(leds_msg), UART_TIMEOUT);
			  }
			  else if (sig >= SIG_NUM_1 && sig <= SIG_NUM_4) {
				  CommandType_e cmd = CMD_NONE;
				  switch (sig) {
				  case SIG_NUM_1: cmd = CMD_ON;    status_msg = " -> SET ON\r\n"; break;
				  case SIG_NUM_2: cmd = CMD_OFF;   status_msg = " -> SET OFF\r\n"; break;
				  case SIG_NUM_3: cmd = CMD_FLASH; status_msg = " -> SET FLASH\r\n"; break;
				  case SIG_NUM_4: cmd = CMD_BLINK; status_msg = " -> SET BLINK\r\n"; break;
				  default: break;
				  }
				  HAL_UART_Transmit(&huart3, (uint8_t*)status_msg, strlen(status_msg), UART_TIMEOUT);
				  if (cmd != CMD_NONE) {
					  uint16_t pkg = (selected_led_index << 8) | cmd;
					  xQueueSend(QueueLEDCommandsHandle, &pkg, 0);
				  }
			  }
			  else if (sig == SIG_UNKNOWN) {
				  HAL_UART_Transmit(&huart3, (uint8_t*)error_msg, strlen(error_msg), UART_TIMEOUT);
			  }
			  break;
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
