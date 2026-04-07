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
#include <stdio.h>
#include "lcd.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef enum {
    EVENT_NONE = 0,
    EVENT_BLUE_BUTTON,
    EVENT_TOUCHPAD
} SystemEvent_t;

// State Machine enum (you already have this, just ensuring it matches)
typedef enum {
    STATE_STOP,
    STATE_CW,
    STATE_CCW,
    STATE_EMERGENCY
} MotorState_t;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define TOUCH_EN_GPIO_Port GPIOB
#define TOUCH_EN_Pin       GPIO_PIN_5

#define TOUCH_AT42QT1070_ADDR         (0x1BU << 1)
#define TOUCH_AT42QT1070_CHIP_ID_REG  0x00U
#define TOUCH_AT42QT1070_KEY_REG      0x03U
#define TOUCH_AT42QT1070_CHIP_ID      0x2EU

#define TOUCH_MPR121_TOUCH_STATUS_REG 0x00U
#define TOUCH_MPR121_SOFTRESET_REG    0x80U
#define TOUCH_MPR121_ECR_REG          0x5EU
#define TOUCH_MPR121_DEBOUNCE_REG     0x5BU
#define TOUCH_MPR121_CONFIG1_REG      0x5CU
#define TOUCH_MPR121_CONFIG2_REG      0x5DU
#define TOUCH_MPR121_THRESHOLD_BASE   0x41U
#define TOUCH_MPR121_SOFTRESET_CMD    0x63U
#define TOUCH_MPR121_ECR_RUN_12ELE    0x8CU

#define TOUCH_MPR121_ADDR_0           (0x5AU << 1)
#define TOUCH_MPR121_ADDR_1           (0x5BU << 1)

typedef enum {
    TOUCH_PROTO_NONE = 0,
    TOUCH_PROTO_AT42QT1070,
    TOUCH_PROTO_MPR121
} TouchProtocol;
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

ADC_HandleTypeDef hadc1;

I2C_HandleTypeDef hi2c2;

UART_HandleTypeDef hlpuart1;

TIM_HandleTypeDef htim1;

/* Definitions for Task1 */
osThreadId_t Task1Handle;
const osThreadAttr_t Task1_attributes = {
  .name = "Task1",
  .priority = (osPriority_t) osPriorityNormal,
  .stack_size = 128 * 4
};
/* Definitions for MotorTask */
osThreadId_t MotorTaskHandle;
const osThreadAttr_t MotorTask_attributes = {
  .name = "MotorTask",
  .priority = (osPriority_t) osPriorityNormal,
  .stack_size = 128 * 4
};
/* Definitions for UITask */
osThreadId_t UITaskHandle;
const osThreadAttr_t UITask_attributes = {
  .name = "UITask",
  .priority = (osPriority_t) osPriorityNormal,
  .stack_size = 128 * 4
};
/* Definitions for Lab3Control */
osThreadId_t Lab3ControlHandle;
const osThreadAttr_t Lab3Control_attributes = {
  .name = "Lab3Control",
  .priority = (osPriority_t) osPriorityHigh,
  .stack_size = 128 * 4
};
/* USER CODE BEGIN PV */


osMutexId_t i2cLockHandle;
const osMutexAttr_t i2cLock_attributes = { "i2cLock", osMutexRecursive, NULL, 0 };
volatile int32_t lastPulseSample = 0;
osMessageQueueId_t eventQueueHandle;
volatile MotorState_t currentMotorState = STATE_STOP;
volatile uint16_t currentPWMDuty = 0;
uint32_t countTask1 = 0;
uint32_t countTask2 = 0;
uint32_t countTask3 = 0;
uint32_t countInWhile = 0;
osTimerId_t buzzerTimerHandle;
volatile uint32_t encoderEdgeCount = 0;
static GPIO_PinState lastEncA = GPIO_PIN_RESET;

static TouchProtocol touchProtocol = TOUCH_PROTO_NONE;
static uint16_t touchI2cAddr = 0U;
static bool touchEnableActiveHigh = true;
static uint16_t touchLastMask = 0xFFFFU;

volatile int32_t encoderPulses = 0; // Tracks pulses from Channel A/B
volatile uint32_t targetRPM = 0;             // The desired speed preset
volatile float actualRPM = 0.0f;              // The calculated real-time speed

volatile uint8_t beepsRemaining = 0;
volatile bool buzzerStateOn = false;
volatile uint8_t pirTriggered = 0;
volatile uint8_t emergencyAlarmActive = 0;

// Callback function prototype
void BuzzerTimerCallback(void *argument);

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_ICACHE_Init(void);
static void MX_ADC1_Init(void);
static void MX_TIM1_Init(void);
static void MX_I2C2_Init(void);
static void MX_LPUART1_UART_Init(void);
void StartTask1(void *argument);
void StartMotorTask(void *argument);
void StartUITask(void *argument);
void ControlTask(void *argument);

/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static void Encoder_Poll(void)
{
    GPIO_PinState currentEncA = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0);

    // Count only rising edge: 0 -> 1
    if (lastEncA == GPIO_PIN_RESET && currentEncA == GPIO_PIN_SET) {
        encoderEdgeCount++;
    }

    lastEncA = currentEncA;
}
#include <stdbool.h>

void UpdateSystemUI(MotorState_t state)
{
    if (state == STATE_STOP) {
        BSP_LED_On(LED_RED);
        BSP_LED_Off(LED_GREEN);
        BSP_LED_Off(LED_BLUE);
    } else if (state == STATE_CW) {
        BSP_LED_Off(LED_RED);
        BSP_LED_On(LED_GREEN);
        BSP_LED_Off(LED_BLUE);
    } else if (state == STATE_CCW) {
        BSP_LED_Off(LED_RED);
        BSP_LED_Off(LED_GREEN);
        BSP_LED_On(LED_BLUE);
    } else if (state == STATE_EMERGENCY) {
        BSP_LED_On(LED_RED);
        BSP_LED_Off(LED_GREEN);
        BSP_LED_Off(LED_BLUE);
    }
}


void TriggerBuzzer(uint8_t numBeeps)
{
    if (numBeeps == 0) return;

    // Each beep has an ON phase and an OFF phase.
    // E.g., 2 beeps = ON, OFF, ON, OFF (4 transitions).
    // We do the first ON transition right now, so we subtract 1.
    if (beepsRemaining > 0) return;
    beepsRemaining = (numBeeps * 2) - 1;

    buzzerStateOn = true;
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_SET); // Turn ON

    // Start the timer for 100ms per phase so the beeps are distinct
    osTimerStart(buzzerTimerHandle, 100);
}

void StartEmergencyAlarm(void)
{
    emergencyAlarmActive = 1;
    beepsRemaining = 0;
    buzzerStateOn = false;
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_RESET);
    osTimerStart(buzzerTimerHandle, 100);
}

void StopEmergencyAlarm(void)
{
    emergencyAlarmActive = 0;
    beepsRemaining = 0;
    buzzerStateOn = false;
    osTimerStop(buzzerTimerHandle);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_RESET);
}

static void Touch_Enable(bool enable)
{
    GPIO_PinState asserted = touchEnableActiveHigh ? GPIO_PIN_SET : GPIO_PIN_RESET;
    GPIO_PinState deasserted = touchEnableActiveHigh ? GPIO_PIN_RESET : GPIO_PIN_SET;
    HAL_GPIO_WritePin(TOUCH_EN_GPIO_Port, TOUCH_EN_Pin, enable ? asserted : deasserted);
}
static bool Touch_Mpr121Init(uint16_t addr)
{
    // Use I2C_MEMADD_SIZE_8BIT instead of literal 1
    if (HAL_I2C_Mem_Write(&hi2c2, addr, TOUCH_MPR121_SOFTRESET_REG, I2C_MEMADD_SIZE_8BIT, (uint8_t[]){TOUCH_MPR121_SOFTRESET_CMD}, 1, 20) != HAL_OK) return false;
    if (HAL_I2C_Mem_Write(&hi2c2, addr, TOUCH_MPR121_ECR_REG, I2C_MEMADD_SIZE_8BIT, (uint8_t[]){0x00U}, 1, 20) != HAL_OK) return false;

    for (uint8_t i = 0; i < 12; i++) {
        uint8_t regs[2] = { 12U, 6U };
        if (HAL_I2C_Mem_Write(&hi2c2, addr, TOUCH_MPR121_THRESHOLD_BASE + i * 2U, I2C_MEMADD_SIZE_8BIT, regs, 2, 20) != HAL_OK) return false;
    }

    HAL_I2C_Mem_Write(&hi2c2, addr, TOUCH_MPR121_DEBOUNCE_REG, I2C_MEMADD_SIZE_8BIT, (uint8_t[]){0x11U}, 1, 20);
    HAL_I2C_Mem_Write(&hi2c2, addr, TOUCH_MPR121_CONFIG1_REG, I2C_MEMADD_SIZE_8BIT, (uint8_t[]){0x10U}, 1, 20);
    HAL_I2C_Mem_Write(&hi2c2, addr, TOUCH_MPR121_CONFIG2_REG, I2C_MEMADD_SIZE_8BIT, (uint8_t[]){0x20U}, 1, 20);
    HAL_I2C_Mem_Write(&hi2c2, addr, TOUCH_MPR121_ECR_REG, I2C_MEMADD_SIZE_8BIT, (uint8_t[]){TOUCH_MPR121_ECR_RUN_12ELE}, 1, 20);
    return true;
}

static bool Touch_ReadCommandState(uint8_t *padOut)
{
    uint8_t data[2] = {0};
    uint16_t mask = 0;
    HAL_StatusTypeDef status;

    if (touchProtocol == TOUCH_PROTO_NONE) return false;

    if (touchProtocol == TOUCH_PROTO_AT42QT1070) {
        status = HAL_I2C_Mem_Read(&hi2c2, touchI2cAddr, TOUCH_AT42QT1070_KEY_REG,
                                  I2C_MEMADD_SIZE_8BIT, data, 1, 20);
        if (status != HAL_OK) {
            // REMOVED: touchLastMask = 0;
            // Do not wipe the state on a temporary I2C glitch!
            return false;
        }
        mask = data[0];
    } else if (touchProtocol == TOUCH_PROTO_MPR121) {
        status = HAL_I2C_Mem_Read(&hi2c2, touchI2cAddr, TOUCH_MPR121_TOUCH_STATUS_REG,
                                  I2C_MEMADD_SIZE_8BIT, data, 2, 20);
        if (status != HAL_OK) {
            // REMOVED: touchLastMask = 0;
            return false;
        }
        mask = (uint16_t)data[0] | ((uint16_t)data[1] << 8);
    }

    uint16_t newPressMask = mask & ~touchLastMask;
    touchLastMask = mask;

    if (newPressMask == 0) {
        return false;
    }

    if (newPressMask & (1U << 0)) { *padOut = 0; return true; }
    if (newPressMask & (1U << 1)) { *padOut = 1; return true; }
    if (newPressMask & (1U << 2)) { *padOut = 2; return true; }
    if (newPressMask & (1U << 3)) { *padOut = 3; return true; }

    return false;
}

static bool Touch_TryAutodetect(void)
{
    uint8_t data[2] = {0};

    // 1. Try AT42QT1070
    if (HAL_I2C_Mem_Read(&hi2c2, TOUCH_AT42QT1070_ADDR, TOUCH_AT42QT1070_CHIP_ID_REG, 1, data, 1, 20) == HAL_OK && data[0] == TOUCH_AT42QT1070_CHIP_ID) {
        touchProtocol = TOUCH_PROTO_AT42QT1070;
        touchI2cAddr = TOUCH_AT42QT1070_ADDR;
        printf("AT42QT1070 detected!\r\n");
        return true;
    }

    // 2. Try MPR121
    if (HAL_I2C_Mem_Read(&hi2c2, TOUCH_MPR121_ADDR_0, TOUCH_MPR121_TOUCH_STATUS_REG, 1, data, 2, 20) == HAL_OK) {
        touchProtocol = TOUCH_PROTO_MPR121;
        touchI2cAddr = TOUCH_MPR121_ADDR_0;
        Touch_Mpr121Init(touchI2cAddr);
        printf("MPR121 detected!\r\n");
        return true;
    }

    touchProtocol = TOUCH_PROTO_NONE;
    return false;
}

int _write(int file, char *ptr, int len)
{
  (void)file;
  //HAL_UART_Transmit(&hlpuart1, (uint8_t*)ptr, len, HAL_MAX_DELAY);
  return len;
}

#define TOUCH_KEYPAD_I2C_ADDR (0x5Au << 1)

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
  MX_ICACHE_Init();
  MX_ADC1_Init();
  MX_TIM1_Init();
  MX_I2C2_Init();
  MX_LPUART1_UART_Init();
  /* USER CODE BEGIN 2 */
  lastEncA = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0);
  printf("[BOOT] Starting Lab 3\r\n");
    LCD_Init();
    LCD_DisplayText("STOP            ", FIRST_LINE);
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);

    // Attempt Autodetect with Active-High first
    touchEnableActiveHigh = true;
    Touch_Enable(true);
    HAL_Delay(50);

    if (!Touch_TryAutodetect()) {
        printf("[TOUCH] Failed AH, retrying with Active-Low...\r\n");
        Touch_Enable(false); // Turn off
        touchEnableActiveHigh = false;
        Touch_Enable(true); // Turn on with new polarity
        HAL_Delay(50);
        if(Touch_TryAutodetect()) {
            printf("[TOUCH] MPR121/AT42 detected on Active-Low\r\n");
        }
    }

  /* USER CODE END 2 */

  /* Init scheduler */
  osKernelInitialize();

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
   i2cLockHandle = osMutexNew(&i2cLock_attributes);
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  buzzerTimerHandle = osTimerNew(BuzzerTimerCallback, osTimerOnce, NULL, NULL);
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  // Create a queue capable of holding 10 SystemEvent_t items
  eventQueueHandle = osMessageQueueNew(10, sizeof(SystemEvent_t), NULL);
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of Task1 */
  Task1Handle = osThreadNew(StartTask1, NULL, &Task1_attributes);

  /* creation of MotorTask */
  MotorTaskHandle = osThreadNew(StartMotorTask, NULL, &MotorTask_attributes);

  /* creation of UITask */
  UITaskHandle = osThreadNew(StartUITask, NULL, &UITask_attributes);

  /* creation of Lab3Control */
  Lab3ControlHandle = osThreadNew(ControlTask, NULL, &Lab3Control_attributes);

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

  /*Configure GPIO pins : PB0 PB1 PB6 PB9 */
  GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_6|GPIO_PIN_9;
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

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI0_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(EXTI0_IRQn);

  HAL_NVIC_SetPriority(EXTI1_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(EXTI1_IRQn);

  HAL_NVIC_SetPriority(EXTI6_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(EXTI6_IRQn);

  HAL_NVIC_SetPriority(EXTI9_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(EXTI9_IRQn);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == GPIO_PIN_9) {
        pirTriggered = 1;
        return;
    }

    if (GPIO_Pin == GPIO_PIN_0 || GPIO_Pin == GPIO_PIN_1) {
        encoderPulses++;
        return;
    }

    if (osKernelGetState() != osKernelRunning || eventQueueHandle == NULL) {
        return;
    }

    SystemEvent_t event = EVENT_NONE;

    if (GPIO_Pin == GPIO_PIN_13) {
        event = EVENT_BLUE_BUTTON;
        osMessageQueuePut(eventQueueHandle, &event, 0, 0);
    }
    else if (GPIO_Pin == GPIO_PIN_6) {
        static uint32_t lastTouchTick = 0;
        if (HAL_GetTick() - lastTouchTick > 50) {
            event = EVENT_TOUCHPAD;
            osMessageQueuePut(eventQueueHandle, &event, 0, 0);
            lastTouchTick = HAL_GetTick();
        }
    }
}

void BuzzerTimerCallback(void *argument)
{
    if (emergencyAlarmActive) {
        buzzerStateOn = !buzzerStateOn;
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, buzzerStateOn ? GPIO_PIN_SET : GPIO_PIN_RESET);
        osTimerStart(buzzerTimerHandle, 100);
        return;
    }

    if (beepsRemaining > 0) {
        buzzerStateOn = !buzzerStateOn;
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, buzzerStateOn ? GPIO_PIN_SET : GPIO_PIN_RESET);

        beepsRemaining--;
        osTimerStart(buzzerTimerHandle, 100);
    } else {
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_RESET);
        buzzerStateOn = false;
    }
}

void CalculateActualRPM(void)
{
    static uint32_t lastCount = 0;

    uint32_t countNow = encoderEdgeCount;
    uint32_t delta = countNow - lastCount;
    lastCount = countNow;

    lastPulseSample = (int32_t)delta;

    // Rising edge only on one channel:
    // 374 pulses per revolution on output shaft
    // Measurement window = 100 ms = 0.1 s
    actualRPM = (float)delta * (60.0f / (374.0f * 0.1f));
}
/* USER CODE END 4 */

/* USER CODE BEGIN Header_StartTask1 */
/**
  * @brief  Function implementing the Task1 thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartTask1 */
void StartTask1(void *argument)
{
  /* USER CODE BEGIN 5 */
  /* Infinite loop */
  for(;;)
  {

	printf("From StartTask1: Welcome to STM32 world !\r\n");
	osDelay(500);
  }
  /* USER CODE END 5 */
}

/* USER CODE BEGIN Header_StartMotorTask */
/**
* @brief Function implementing the MotorTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartMotorTask */
void StartMotorTask(void *argument)
{
  /* USER CODE BEGIN StartMotorTask */
	uint32_t sampleCounter = 0;

	    for(;;) {
	        Encoder_Poll();

	        if (pirTriggered) {
	            pirTriggered = 0;
	            currentMotorState = STATE_EMERGENCY;
	            targetRPM = 0;
	            currentPWMDuty = 0;

	            __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0);
	            HAL_GPIO_WritePin(GPIOE, GPIO_PIN_15, GPIO_PIN_RESET);
	            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_RESET);
	            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_11, GPIO_PIN_RESET);

	            StartEmergencyAlarm();
	            UpdateSystemUI(STATE_EMERGENCY);
	        }

	        if (currentMotorState == STATE_EMERGENCY) {
	            currentPWMDuty = 0;
	            __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0);
	            HAL_GPIO_WritePin(GPIOE, GPIO_PIN_15, GPIO_PIN_RESET);
	            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_RESET);
	            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_11, GPIO_PIN_RESET);

	            vTaskDelay(pdMS_TO_TICKS(10));
	            continue;
	        }

	        sampleCounter += 10;

	        if (sampleCounter >= 100) {
	            sampleCounter = 0;
	            CalculateActualRPM();
	        }

	        if (currentMotorState == STATE_STOP) {
	            targetRPM = 0;
	            currentPWMDuty = 0;

	            __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0);
	            HAL_GPIO_WritePin(GPIOE, GPIO_PIN_15, GPIO_PIN_RESET);
	            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_RESET);
	            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_11, GPIO_PIN_RESET);

	            vTaskDelay(pdMS_TO_TICKS(10));
	            continue;
	        }

	        HAL_ADC_Start(&hadc1);
	        HAL_ADC_PollForConversion(&hadc1, 10);
	        uint32_t adcValue = HAL_ADC_GetValue(&hadc1);
	        HAL_ADC_Stop(&hadc1);

	        targetRPM = (adcValue * 300U) / 4095U;

	        if (targetRPM == 0) {
	            currentPWMDuty = 0;
	            __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0);

	            HAL_GPIO_WritePin(GPIOE, GPIO_PIN_15, GPIO_PIN_SET);
	            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_RESET);
	            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_11, GPIO_PIN_RESET);

	            vTaskDelay(pdMS_TO_TICKS(10));
	            continue;
	        }

	        HAL_GPIO_WritePin(GPIOE, GPIO_PIN_15, GPIO_PIN_SET);

	        if (currentMotorState == STATE_CW) {
	            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_SET);
	            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_11, GPIO_PIN_RESET);
	        } else if (currentMotorState == STATE_CCW) {
	            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_RESET);
	            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_11, GPIO_PIN_SET);
	        }

	        {
	            float Kp = 100.0f;
	            float error = (float)targetRPM - actualRPM;
	            int32_t pwmCmd = (int32_t)currentPWMDuty + (int32_t)(Kp * error);

	            if (pwmCmd > 65535) pwmCmd = 65535;
	            if (pwmCmd < 0) pwmCmd = 0;

	            currentPWMDuty = (uint16_t)pwmCmd;
	            __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, currentPWMDuty);
	        }

	        vTaskDelay(pdMS_TO_TICKS(10));
	    }
  /* USER CODE END StartMotorTask */
}

/* USER CODE BEGIN Header_StartUITask */
/**
* @brief Function implementing the UITask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartUITask */
void StartUITask(void *argument)
{
  /* USER CODE BEGIN StartUITask */
    char line1[17];
    char line2[17];

    for(;;) {
        if (currentMotorState == STATE_EMERGENCY) {
            snprintf(line1, sizeof(line1), "EMERGENCY      ");
            snprintf(line2, sizeof(line2), "Key0 Rearm     ");
        } else if (currentMotorState == STATE_STOP) {
            snprintf(line1, sizeof(line1), "STOP T:%3lu    ", (unsigned long)targetRPM);
            snprintf(line2, sizeof(line2), "A:%3d SAFE     ", (int)actualRPM);
        } else if (currentMotorState == STATE_CW) {
            snprintf(line1, sizeof(line1), "CW T:%3lu      ", (unsigned long)targetRPM);
            snprintf(line2, sizeof(line2), "A:%3d SAFE     ", (int)actualRPM);
        } else {
            snprintf(line1, sizeof(line1), "CCW T:%3lu     ", (unsigned long)targetRPM);
            snprintf(line2, sizeof(line2), "A:%3d SAFE     ", (int)actualRPM);
        }

        if (osMutexAcquire(i2cLockHandle, 50) == osOK) {
            LCD_DisplayText(line1, FIRST_LINE);
            LCD_DisplayText(line2, SECOND_LINE);
            osMutexRelease(i2cLockHandle);
        }

        vTaskDelay(pdMS_TO_TICKS(200));
    }
  /* USER CODE END StartUITask */
}

/* USER CODE BEGIN Header_ControlTask */
/**
* @brief Function implementing the Lab3Control thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_ControlTask */
void ControlTask(void *argument)
{
  /* USER CODE BEGIN ControlTask */
	   SystemEvent_t receivedEvent;

	    UpdateSystemUI(STATE_STOP);
	    printf("[ControlTask] Started Lab 5 UI\r\n");

	    for (;;)
	    {
	        if (touchProtocol == TOUCH_PROTO_NONE || touchI2cAddr == 0U) {
	            osDelay(100);
	            continue;
	        }

	        bool checkTouch = false;

	        if (osMessageQueueGet(eventQueueHandle, &receivedEvent, NULL, 100) == osOK) {
	            if (receivedEvent == EVENT_TOUCHPAD) {
	                checkTouch = true;
	            }
	        } else {
	            checkTouch = true;
	        }

	        if (checkTouch)
	        {
	            static uint8_t i2cErrorCount = 0;
	            uint8_t padKey;
	            bool success = false;

	            osMutexAcquire(i2cLockHandle, osWaitForever);

	            if (HAL_I2C_IsDeviceReady(&hi2c2, touchI2cAddr, 1, 10) == HAL_OK) {
	                success = Touch_ReadCommandState(&padKey);
	                i2cErrorCount = 0;
	            }
	            else if (currentMotorState != STATE_STOP) {
	                i2cErrorCount++;
	                if (i2cErrorCount > 3) {
	                    printf("\r\n[WARNING] I2C Bus Hung! Restarting I2C...\r\n");
	                    HAL_I2C_DeInit(&hi2c2);
	                    MX_I2C2_Init();
	                    Touch_Mpr121Init(touchI2cAddr);
	                    i2cErrorCount = 0;
	                }
	            }

	            osMutexRelease(i2cLockHandle);

	            if (success)
	            {
	                if (currentMotorState == STATE_EMERGENCY) {
	                    if (padKey == 0) {
	                        StopEmergencyAlarm();
	                        targetRPM = 0;
	                        currentMotorState = STATE_STOP;
	                        TriggerBuzzer(1);
	                        UpdateSystemUI(STATE_STOP);
	                    }
	                    osDelay(pdMS_TO_TICKS(10));
	                    continue;
	                }

	                if (padKey == 1) {
	                    targetRPM = 0;
	                    currentMotorState = STATE_STOP;
	                    TriggerBuzzer(1);
	                } else if (padKey == 2) {
	                    currentMotorState = STATE_CW;
	                    TriggerBuzzer(1);
	                } else if (padKey == 3) {
	                    currentMotorState = STATE_CCW;
	                    TriggerBuzzer(1);
	                } else if (padKey == 0) {
	                    targetRPM = 0;
	                    currentMotorState = STATE_STOP;
	                    TriggerBuzzer(1);
	                }

	                UpdateSystemUI(currentMotorState);
	            }

	            osDelay(pdMS_TO_TICKS(10));
	        }
	    }
  /* USER CODE END ControlTask */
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
