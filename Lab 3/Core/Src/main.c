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
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "timers.h"
#include <limits.h>
#include "lcd.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef enum { STOP, CW, CCW } MotorState_t;

// Event bitmasks for Task Notifications
#define EVENTBTNCYCLE (1 << 0)
#define EVENTTOUCHPAD (1 << 1)
#define EVENTESTOP (1 << 2)

// Touch sensor
#define TOUCHSENSORADDR (0x5A << 1)
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

ADC_HandleTypeDef hadc1;

I2C_HandleTypeDef hi2c2;

TIM_HandleTypeDef htim1;

/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .priority = (osPriority_t) osPriorityNormal,
  .stack_size = 128 * 4
};
/* Definitions for MotorTask */
osThreadId_t MotorTaskHandle;
const osThreadAttr_t MotorTask_attributes = {
  .name = "MotorTask",
  .priority = (osPriority_t) osPriorityHigh,
  .stack_size = 128 * 4
};
/* Definitions for ControlTask */
osThreadId_t ControlTaskHandle;
const osThreadAttr_t ControlTask_attributes = {
  .name = "ControlTask",
  .priority = (osPriority_t) osPriorityLow,
  .stack_size = 128 * 4
};
/* Definitions for ADCTask */
osThreadId_t ADCTaskHandle;
const osThreadAttr_t ADCTask_attributes = {
  .name = "ADCTask",
  .priority = (osPriority_t) osPriorityLow,
  .stack_size = 128 * 4
};
/* USER CODE BEGIN PV */
volatile MotorState_t currentMotorState = STOP;
volatile uint32_t currentPWMDutyCycle = 0;
TimerHandle_t BuzzerTimer;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_ADC1_Init(void);
static void MX_TIM1_Init(void);
static void MX_I2C2_Init(void);
void StartDefaultTask(void *argument);
void MotorTask1(void *argument);
void ControlTask01(void *argument);
void ADCTask01(void *argument);

/* USER CODE BEGIN PFP */
void TriggerBuzzerBeep(void);
void BuzzerTimerCallback(TimerHandle_t xTimer);
void InitTouchKeypadI2C(void);
uint8_t ReadTouchKeypadI2C(void);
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

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_ADC1_Init();
  MX_TIM1_Init();
  MX_I2C2_Init();
  /* USER CODE BEGIN 2 */

    InitTouchKeypadI2C();

  InitTouchKeypadI2C();

  LCD_Init();

  /* USER CODE END 2 */

  /* Init scheduler */
  osKernelInitialize();

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  BuzzerTimer = xTimerCreate("BuzzerTmr", pdMS_TO_TICKS(50), pdFALSE, 0, BuzzerTimerCallback);
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* creation of MotorTask */
  MotorTaskHandle = osThreadNew(MotorTask1, NULL, &MotorTask_attributes);

  /* creation of ControlTask */
  ControlTaskHandle = osThreadNew(ControlTask01, NULL, &ControlTask_attributes);

  /* creation of ADCTask */
  ADCTaskHandle = osThreadNew(ADCTask01, NULL, &ADCTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

  /* Initialize leds */
  BSP_LED_Init(LED_GREEN);
  BSP_LED_Init(LED_BLUE);
  BSP_LED_Init(LED_RED);

  /* Initialize USER push-button, will be used to trigger an interrupt each time it's pressed.*/
  BSP_PB_Init(BUTTON_USER, BUTTON_MODE_EXTI);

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
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_MultiModeTypeDef multimode = {0};
  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Common config
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV1;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc1.Init.LowPowerAutoWait = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.NbrOfConversion = 1;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.Overrun = ADC_OVR_DATA_PRESERVED;
  hadc1.Init.OversamplingMode = DISABLE;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure the ADC multi-mode
  */
  multimode.Mode = ADC_MODE_INDEPENDENT;
  if (HAL_ADCEx_MultiModeConfigChannel(&hadc1, &multimode) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_1;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_2CYCLES_5;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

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
  * @brief TIM1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM1_Init(void)
{

  /* USER CODE BEGIN TIM1_Init 0 */

  /* USER CODE END TIM1_Init 0 */

  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};
  TIM_BreakDeadTimeConfigTypeDef sBreakDeadTimeConfig = {0};

  /* USER CODE BEGIN TIM1_Init 1 */

  /* USER CODE END TIM1_Init 1 */
  htim1.Instance = TIM1;
  htim1.Init.Prescaler = 0;
  htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim1.Init.Period = 65535;
  htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim1.Init.RepetitionCounter = 0;
  htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_PWM_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterOutputTrigger2 = TIM_TRGO2_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
  sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
  if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  sBreakDeadTimeConfig.OffStateRunMode = TIM_OSSR_DISABLE;
  sBreakDeadTimeConfig.OffStateIDLEMode = TIM_OSSI_DISABLE;
  sBreakDeadTimeConfig.LockLevel = TIM_LOCKLEVEL_OFF;
  sBreakDeadTimeConfig.DeadTime = 0;
  sBreakDeadTimeConfig.BreakState = TIM_BREAK_DISABLE;
  sBreakDeadTimeConfig.BreakPolarity = TIM_BREAKPOLARITY_HIGH;
  sBreakDeadTimeConfig.BreakFilter = 0;
  sBreakDeadTimeConfig.BreakAFMode = TIM_BREAK_AFMODE_INPUT;
  sBreakDeadTimeConfig.Break2State = TIM_BREAK2_DISABLE;
  sBreakDeadTimeConfig.Break2Polarity = TIM_BREAK2POLARITY_HIGH;
  sBreakDeadTimeConfig.Break2Filter = 0;
  sBreakDeadTimeConfig.Break2AFMode = TIM_BREAK_AFMODE_INPUT;
  sBreakDeadTimeConfig.AutomaticOutput = TIM_AUTOMATICOUTPUT_DISABLE;
  if (HAL_TIMEx_ConfigBreakDeadTime(&htim1, &sBreakDeadTimeConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM1_Init 2 */

  /* USER CODE END TIM1_Init 2 */
  HAL_TIM_MspPostInit(&htim1);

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
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOE_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOE, GPIO_PIN_15, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10|GPIO_PIN_11, GPIO_PIN_RESET);

  /*Configure GPIO pin : PA0 */
  GPIO_InitStruct.Pin = GPIO_PIN_0;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : PB2 */
  GPIO_InitStruct.Pin = GPIO_PIN_2;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : PE15 */
  GPIO_InitStruct.Pin = GPIO_PIN_15;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

  /*Configure GPIO pins : PB10 PB11 */
  GPIO_InitStruct.Pin = GPIO_PIN_10|GPIO_PIN_11;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : PB5 */
  GPIO_InitStruct.Pin = GPIO_PIN_5;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : PB6 */
  GPIO_InitStruct.Pin = GPIO_PIN_6;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI2_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(EXTI2_IRQn);

  HAL_NVIC_SetPriority(EXTI6_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(EXTI6_IRQn);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void BSP_PB_Callback(Button_TypeDef Button)
{
    if (Button == BUTTON_USER) {
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        xTaskNotifyFromISR(ControlTaskHandle, EVENTBTNCYCLE, eSetBits, &xHigherPriorityTaskWoken);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
	BaseType_t xHigherPriorityTaskWoken = pdFALSE;
	uint32_t eventToNotify = 0;

	if (GPIO_Pin == GPIO_PIN_13) {// Blue Button
		eventToNotify = EVENTBTNCYCLE;
	} else if (GPIO_Pin == GPIO_PIN_6) {// Touch Keypad Interrupt
	 	 eventToNotify = EVENTTOUCHPAD;
	} else if (GPIO_Pin == GPIO_PIN_2) {// E-Stop
		eventToNotify = EVENTESTOP;
	}

	if (eventToNotify != 0) {
		xTaskNotifyFromISR(ControlTaskHandle, eventToNotify, eSetBits, &xHigherPriorityTaskWoken);
		portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
	}
}

// Callback triggered when software timer expires
void BuzzerTimerCallback(TimerHandle_t xTimer) {
     HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_RESET); // Turn Buzzer OFF
}

// Called by ControlTask to initiate beep
void TriggerBuzzerBeep(void) {
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_SET); // Turn Buzzer ON
    xTimerStart(BuzzerTimer, 0); // Start 50ms software timer
}

uint8_t ReadTouchKeypadI2C(void) {
    uint8_t touchData[2] = {0};

    // Reading registers 0x00 and 0x01 automatically clears the MPR121 IRQ pin
    if (HAL_I2C_Mem_Read(&hi2c2, TOUCHSENSORADDR, 0x00, I2C_MEMADD_SIZE_8BIT, touchData, 2, 100) == HAL_OK) {
        uint16_t touchStatus = ((uint16_t)touchData[1] << 8) | touchData[0];

        if (touchStatus & (1 << 0)) return 0; // Touch 0 -> STOP
        if (touchStatus & (1 << 1)) return 1; // Touch 1 -> CW
        if (touchStatus & (1 << 2)) return 2; // Touch 2 -> CCW
    }

    return 0xFF; // No relevant touch or I2C failure
}

void InitTouchKeypadI2C(void) {
    uint8_t data = 0x00;

    // Put MPR121 into Standby Mode before writing configs
    HAL_StatusTypeDef status = HAL_I2C_Mem_Write(&hi2c2, TOUCHSENSORADDR, 0x5E, I2C_MEMADD_SIZE_8BIT, &data, 1, 100);
    if (status != HAL_OK) {
        __asm("NOP"); // <--- PUT BREAKPOINT HERE
    }

    // Set Baseline Filtering Control Registers
    data = 0x01; HAL_I2C_Mem_Write(&hi2c2, TOUCHSENSORADDR, 0x2B, I2C_MEMADD_SIZE_8BIT, &data, 1, 100);
    data = 0x01; HAL_I2C_Mem_Write(&hi2c2, TOUCHSENSORADDR, 0x2C, I2C_MEMADD_SIZE_8BIT, &data, 1, 100);
    data = 0x00; HAL_I2C_Mem_Write(&hi2c2, TOUCHSENSORADDR, 0x2D, I2C_MEMADD_SIZE_8BIT, &data, 1, 100);
    data = 0x00; HAL_I2C_Mem_Write(&hi2c2, TOUCHSENSORADDR, 0x2E, I2C_MEMADD_SIZE_8BIT, &data, 1, 100);
    data = 0x01; HAL_I2C_Mem_Write(&hi2c2, TOUCHSENSORADDR, 0x2F, I2C_MEMADD_SIZE_8BIT, &data, 1, 100);
    data = 0x01; HAL_I2C_Mem_Write(&hi2c2, TOUCHSENSORADDR, 0x30, I2C_MEMADD_SIZE_8BIT, &data, 1, 100);
    data = 0xFF; HAL_I2C_Mem_Write(&hi2c2, TOUCHSENSORADDR, 0x31, I2C_MEMADD_SIZE_8BIT, &data, 1, 100);
    data = 0x02; HAL_I2C_Mem_Write(&hi2c2, TOUCHSENSORADDR, 0x32, I2C_MEMADD_SIZE_8BIT, &data, 1, 100);

    // Set Touch and Release Thresholds for all 12 electrodes
    for (uint8_t i = 0; i < 12; i++) {
        data = 0x0F; HAL_I2C_Mem_Write(&hi2c2, TOUCHSENSORADDR, 0x41 + (2 * i), I2C_MEMADD_SIZE_8BIT, &data, 1, 100);
        data = 0x0A; HAL_I2C_Mem_Write(&hi2c2, TOUCHSENSORADDR, 0x42 + (2 * i), I2C_MEMADD_SIZE_8BIT, &data, 1, 100);
    }

    // Set Debounce
    data = 0x00; HAL_I2C_Mem_Write(&hi2c2, TOUCHSENSORADDR, 0x5B, I2C_MEMADD_SIZE_8BIT, &data, 1, 100);

    // -------------------------------------------------------------
    // Auto-Configuration to prevent Out-Of-Range lockups
    // -------------------------------------------------------------
    data = 0x10; HAL_I2C_Mem_Write(&hi2c2, TOUCHSENSORADDR, 0x5C, I2C_MEMADD_SIZE_8BIT, &data, 1, 100); // Filter/Global CDC
    data = 0x24; HAL_I2C_Mem_Write(&hi2c2, TOUCHSENSORADDR, 0x5D, I2C_MEMADD_SIZE_8BIT, &data, 1, 100); // Filter/Global CDT

    // Set USL, LSL, and Target Level (TL)
    data = 0xC8; HAL_I2C_Mem_Write(&hi2c2, TOUCHSENSORADDR, 0x7D, I2C_MEMADD_SIZE_8BIT, &data, 1, 100); // USL
    data = 0x82; HAL_I2C_Mem_Write(&hi2c2, TOUCHSENSORADDR, 0x7E, I2C_MEMADD_SIZE_8BIT, &data, 1, 100); // LSL
    data = 0xB4; HAL_I2C_Mem_Write(&hi2c2, TOUCHSENSORADDR, 0x7F, I2C_MEMADD_SIZE_8BIT, &data, 1, 100); // TL

    // Enable Auto-Config and Auto-Reconfig
    data = 0x0B; HAL_I2C_Mem_Write(&hi2c2, TOUCHSENSORADDR, 0x7B, I2C_MEMADD_SIZE_8BIT, &data, 1, 100);

    // -------------------------------------------------------------
    // Enable Electrodes and force immediate baseline calibration (CL=10)
    // -------------------------------------------------------------
    data = 0x8C; HAL_I2C_Mem_Write(&hi2c2, TOUCHSENSORADDR, 0x5E, I2C_MEMADD_SIZE_8BIT, &data, 1, 100);

    // Dummy read to clear IRQ pin before scheduler starts
    uint8_t dummy[2];
    HAL_I2C_Mem_Read(&hi2c2, TOUCHSENSORADDR, 0x00, I2C_MEMADD_SIZE_8BIT, dummy, 2, 100);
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

/* USER CODE BEGIN Header_MotorTask1 */
/**
* @brief Function implementing the MotorTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_MotorTask1 */
void MotorTask1(void *argument)
{
  /* USER CODE BEGIN MotorTask1 */
	const TickType_t xFrequency = pdMS_TO_TICKS(15);
	    TickType_t xLastWakeTime = xTaskGetTickCount();

	    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);

	    for(;;) {
	        switch (currentMotorState) {
	            case STOP:
	                __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0);
	                HAL_GPIO_WritePin(GPIOE, GPIO_PIN_15, GPIO_PIN_RESET); // Disable STB

	                HAL_GPIO_WritePin(GPIOA, GPIO_PIN_9, GPIO_PIN_SET);    // Red
	                HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, GPIO_PIN_RESET);  // Green
	                HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_RESET);  // Blue
	                break;
	            case CW:
	                HAL_GPIO_WritePin(GPIOE, GPIO_PIN_15, GPIO_PIN_SET);   // Enable STB
	                HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_SET);   // AI1 High
	                HAL_GPIO_WritePin(GPIOB, GPIO_PIN_11, GPIO_PIN_RESET); // AI2 Low
	                __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, currentPWMDutyCycle);

	                HAL_GPIO_WritePin(GPIOA, GPIO_PIN_9, GPIO_PIN_RESET);
	                HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, GPIO_PIN_SET);    // Green
	                HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_RESET);
	                break;
	            case CCW:
	                HAL_GPIO_WritePin(GPIOE, GPIO_PIN_15, GPIO_PIN_SET);
	                HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_RESET); // AI1 Low
	                HAL_GPIO_WritePin(GPIOB, GPIO_PIN_11, GPIO_PIN_SET);   // AI2 High
	                __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, currentPWMDutyCycle);

	                HAL_GPIO_WritePin(GPIOA, GPIO_PIN_9, GPIO_PIN_RESET);
	                HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, GPIO_PIN_RESET);
	                HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_SET);    // Blue
	                break;
	        }
	        vTaskDelayUntil(&xLastWakeTime, xFrequency);
	    }
  /* USER CODE END MotorTask1 */
}

/* USER CODE BEGIN Header_ControlTask01 */
/**
* @brief Function implementing the ControlTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_ControlTask01 */
void ControlTask01(void *argument)
{
  /* USER CODE BEGIN ControlTask01 */
	    uint32_t notifiedValue;
	    MotorState_t newState = STOP;
	    LCD_DisplayText("STOP            ", FIRST_LINE);
	    LCD_DisplayText("                ", SECOND_LINE);
	    for(;;) {
	        // Wait indefinitely for an event from an ISR
	        if (xTaskNotifyWait(0x00, ULONG_MAX, &notifiedValue, portMAX_DELAY) == pdTRUE) {

	            newState = currentMotorState;

	            // 1. Handle Highest Priority: E-STOP
	            if (notifiedValue & EVENTESTOP) {
	                newState = STOP;
	            }
	            // 2. Handle Touchpad overriding button cycles
	            else if (notifiedValue & EVENTTOUCHPAD) {
	                uint8_t touchVal = ReadTouchKeypadI2C();

	                if (touchVal == 0) newState = STOP;
	                else if (touchVal == 2) newState = CCW;
	                else if (touchVal == 1) newState = CW;
	            }
	            // 3. Handle Button Cycle
	            else if (notifiedValue & EVENTBTNCYCLE) {
	                if (currentMotorState == STOP) newState = CW;
	                else if (currentMotorState == CW) newState = CCW;
	                else if (currentMotorState == CCW) newState = STOP;
	            }

	            // Apply state change if altered
	            if (newState != currentMotorState) {
	                currentMotorState = newState;

	                // Update LCD
	                switch(currentMotorState) {
	                    case STOP:
	                    	setLCD_RGB(255, 0, 0);
	                        LCD_DisplayText("STOP            ", FIRST_LINE);
	                        break;
	                    case CW:
	                    	setLCD_RGB(0, 255, 0);
	                        LCD_DisplayText("CW              ", FIRST_LINE);
	                        break;
	                    case CCW:
	                    	setLCD_RGB(0, 0, 255);
	                        LCD_DisplayText("CCW             ", FIRST_LINE);
	                        break;
	                }

	                TriggerBuzzerBeep();
	            }
	        }
	    }
  /* USER CODE END ControlTask01 */
}

/* USER CODE BEGIN Header_ADCTask01 */
/**
* @brief Function implementing the ADCTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_ADCTask01 */
void ADCTask01(void *argument)
{
  /* USER CODE BEGIN ADCTask01 */

	const TickType_t xFrequency = pdMS_TO_TICKS(50);
	    TickType_t xLastWakeTime = xTaskGetTickCount();

	    for(;;) {
	    	uint8_t touchVal = ReadTouchKeypadI2C();
	    	    if (touchVal != 0xFF) {
	    	        __asm("NOP"); // <--- PUT BREAKPOINT HERE
	    	    }
	    	HAL_ADC_Start(&hadc1);
	        if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK) {
	            uint32_t adcValue = HAL_ADC_GetValue(&hadc1);
	            if(currentMotorState != STOP) {
	                currentPWMDutyCycle = (adcValue * 65535) / 4095;
	            } else {
	                currentPWMDutyCycle = 0;
	            }
	        }
	        HAL_ADC_Stop(&hadc1);
	        vTaskDelayUntil(&xLastWakeTime, xFrequency);
	    }
  /* USER CODE END ADCTask01 */
}

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM6 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM6)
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
