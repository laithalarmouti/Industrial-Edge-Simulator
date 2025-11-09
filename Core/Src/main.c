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
#include <string.h>
#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"
#include <stdarg.h>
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
DMA_HandleTypeDef hdma_adc1;

CAN_HandleTypeDef hcan1;

TIM_HandleTypeDef htim3;

UART_HandleTypeDef huart2;


/* USER CODE BEGIN PV */
	osThreadId_t hearbeatTaskHandle;
	const	osThreadAttr_t heartbeatTaskAttributres = {
			.name = "heartbeatTask",
			.stack_size = 256 * 4,
			.priority = (osPriority_t)osPriorityBelowNormal
	};

	osThreadId_t LoggerTaskHandle;
	const osThreadAttr_t LoggerTaskAttributes = {
			.name = "LoggerTask",
			.stack_size = 512,
			.priority = (osPriority_t)osPriorityAboveNormal
	};

	osThreadAttr_t txAttr = {.name="CanTx", .stack_size=512, .priority=osPriorityNormal};
	osThreadAttr_t rxAttr = {.name="CanRx", .stack_size=512, .priority=osPriorityAboveNormal};


	osThreadId_t CliTaskHandle;
	const osThreadAttr_t CliTaskAttributes = {
	  .name = "CliTask",
	  .stack_size = 512,
	  .priority = (osPriority_t)osPriorityNormal
	};

	typedef struct {
	  CAN_RxHeaderTypeDef hdr;
	  uint8_t data[8];
	} CanMsg_t;




	typedef struct {
	    uint16_t len;
	    char buf[96];
	} LogMsg_t;

	osMessageQueueId_t logQ;
	osMessageQueueId_t canRxQ;
	osMessageQueueId_t rxByteQ;

	/* === UART RX byte for IRQ re-arming === */
	static volatile uint8_t uart_rx_byte;

	/* === Basic CAN counters for status === */
	static volatile uint32_t g_can_tx_cnt = 0;
	static volatile uint32_t g_can_rx_cnt = 0;
	static volatile uint32_t g_can_err_cnt = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_ADC1_Init(void);
static void MX_CAN1_Init(void);
static void MX_TIM3_Init(void);


/* USER CODE BEGIN PFP */
static void HeartbeatTask(void *argument);
static void LoggerTask(void *argument);
static void CanTxTask(void *argument);
static void CanRxTask(void *argument);
static void CliTask(void *argument);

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
  MX_DMA_Init();
  MX_USART2_UART_Init();
  MX_ADC1_Init();
  MX_CAN1_Init();
  MX_TIM3_Init();
  /* USER CODE BEGIN 2 */
  HAL_UART_Transmit(&huart2, (uint8_t *)"UART OK\r\n", 9, HAL_MAX_DELAY);
  HAL_UART_Receive_IT(&huart2, (uint8_t*)&uart_rx_byte, 1);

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
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  logQ = osMessageQueueNew(64, sizeof(LogMsg_t), NULL);
  if (logQ == NULL) Error_Handler();

  canRxQ = osMessageQueueNew(32, sizeof(CanMsg_t), NULL);
  if (!canRxQ) Error_Handler();

  rxByteQ = osMessageQueueNew(256, sizeof(uint8_t), NULL);
  if (!rxByteQ) Error_Handler();

  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */


  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  hearbeatTaskHandle = osThreadNew(HeartbeatTask, NULL,&heartbeatTaskAttributres);
  LoggerTaskHandle = osThreadNew(LoggerTask, NULL, &LoggerTaskAttributes);
  //osThreadNew(CanTxTask, NULL, &txAttr);
  osThreadNew(CanRxTask, NULL, &rxAttr);
  CliTaskHandle = osThreadNew(CliTask, NULL, &CliTaskAttributes);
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
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 16;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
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
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_RISING;
  hadc1.Init.ExternalTrigConv = ADC_EXTERNALTRIGCONV_T3_TRGO;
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
  sConfig.Channel = ADC_CHANNEL_TEMPSENSOR;
  sConfig.Rank = 1;
  sConfig.SamplingTime = ADC_SAMPLETIME_480CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief CAN1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_CAN1_Init(void)
{
  /* USER CODE BEGIN CAN1_Init 0 */
  /* USER CODE END CAN1_Init 0 */

  /* USER CODE BEGIN CAN1_Init 1 */
  /* USER CODE END CAN1_Init 1 */

  hcan1.Instance = CAN1;
  hcan1.Init.Prescaler = 6;                 // ~500 kbps with APB1=42MHz
  hcan1.Init.Mode = CAN_MODE_LOOPBACK;      // internal loopback
  hcan1.Init.SyncJumpWidth = CAN_SJW_1TQ;
  hcan1.Init.TimeSeg1 = CAN_BS1_11TQ;
  hcan1.Init.TimeSeg2 = CAN_BS2_2TQ;
  hcan1.Init.TimeTriggeredMode = DISABLE;
  hcan1.Init.AutoBusOff = DISABLE;
  hcan1.Init.AutoWakeUp = DISABLE;
  hcan1.Init.AutoRetransmission = ENABLE;
  hcan1.Init.ReceiveFifoLocked = DISABLE;
  hcan1.Init.TransmitFifoPriority = DISABLE;

  if (HAL_CAN_Init(&hcan1) != HAL_OK) {
    Error_Handler();
  }

  /* USER CODE BEGIN CAN1_Init 2 */
  // Accept-all filter → FIFO0
  CAN_FilterTypeDef f = {0};
  f.FilterBank = 0;
  f.FilterMode = CAN_FILTERMODE_IDMASK;
  f.FilterScale = CAN_FILTERSCALE_32BIT;
  f.FilterIdHigh = 0x0000;
  f.FilterIdLow  = 0x0000;
  f.FilterMaskIdHigh = 0x0000;   // mask 0 => accept all IDs
  f.FilterMaskIdLow  = 0x0000;
  f.FilterFIFOAssignment = CAN_FILTER_FIFO0;
  f.FilterActivation = ENABLE;
  f.SlaveStartFilterBank = 14;   // F446 split: 0–13 CAN1, 14–27 CAN2

  if (HAL_CAN_ConfigFilter(&hcan1, &f) != HAL_OK) {
    HAL_UART_Transmit(&huart2, (uint8_t*)"CAN FILTER ERR\r\n", 16, HAL_MAX_DELAY);
    Error_Handler();
  }

  // Start once; if it fails, print WHY and return (don’t trap before printing)
  HAL_StatusTypeDef s = HAL_CAN_Start(&hcan1);
  if (s != HAL_OK) {
    uint32_t err = HAL_CAN_GetError(&hcan1);
    uint32_t msr = hcan1.Instance->MSR;  // INAK bit shows if still in init mode
    char buf[80];
    int n = snprintf(buf, sizeof(buf),
                     "START ERR s=%d err=0x%08lX msr=0x%08lX\r\n",
                     (int)s, (unsigned long)err, (unsigned long)msr);
    HAL_UART_Transmit(&huart2, (uint8_t*)buf, n, HAL_MAX_DELAY);
    return; // allow UART message to be seen
  }

  if (HAL_CAN_ActivateNotification(&hcan1,
        CAN_IT_RX_FIFO0_MSG_PENDING | CAN_IT_ERROR | CAN_IT_BUSOFF | CAN_IT_LAST_ERROR_CODE) != HAL_OK) {
    HAL_UART_Transmit(&huart2, (uint8_t*)"CAN NOTIF ERR\r\n", 15, HAL_MAX_DELAY);
    Error_Handler();
  }

  HAL_UART_Transmit(&huart2, (uint8_t*)"CAN INIT OK\r\n", 13, HAL_MAX_DELAY);
  /* USER CODE END CAN1_Init 2 */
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

  /* USER CODE BEGIN TIM3_Init 1 */

  /* USER CODE END TIM3_Init 1 */
  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 8399;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 65535;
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
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_UPDATE;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM3_Init 2 */

  /* USER CODE END TIM3_Init 2 */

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
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA2_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA2_Stream0_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA2_Stream0_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(DMA2_Stream0_IRQn);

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
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LD2_Pin */
  GPIO_InitStruct.Pin = LD2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LD2_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
static void HeartbeatTask(void *argument)
{
    LogMsg_t msg;
    for (;;)
    {
//        msg.len = (uint16_t)snprintf(msg.buf, sizeof(msg.buf),
//                                     "HB %lu\r\n", (unsigned long)HAL_GetTick());
//
//        /* queue send, wait up to 50 ms if full */
//        osMessageQueuePut(logQ, &msg, 0, 50);
//
//        osDelay(5000);
    }
}



static void LoggerTask(void *argument)
{
	    LogMsg_t msg;
	    for(;;)
	    {
	      /* Wait forever for a line to show up */
	      if (osMessageQueueGet(logQ, &msg, NULL, osWaitForever) == osOK)
	      {
	        /* Only this task accesses UART TX */
	        HAL_UART_Transmit(&huart2, (uint8_t*)msg.buf, msg.len, HAL_MAX_DELAY);
	      }
	    }
}

void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
  if (hcan != &hcan1) return;
  CanMsg_t m;
  if (HAL_CAN_GetRxMessage(&hcan1, CAN_RX_FIFO0, &m.hdr, m.data) == HAL_OK) {
    (void)osMessageQueuePut(canRxQ, &m, 0, 0);  // drop if full (non-blocking in ISR)
  }
}

static void CanTxTask(void *argument)
{
  CAN_TxHeaderTypeDef tx;
  tx.StdId = 0x123;
  tx.ExtId = 0;
  tx.IDE   = CAN_ID_STD;
  tx.RTR   = CAN_RTR_DATA;
  tx.DLC   = 8;
  tx.TransmitGlobalTime = DISABLE;

  uint8_t d[8] = { 'H','E','A','R','T','B','T','1' };
  uint32_t mbx;

  for (;;)
  {
    if (HAL_CAN_AddTxMessage(&hcan1, &tx, d, &mbx) == HAL_OK) {
      // (optional) bump a sent counter or post to logger
    }
    osDelay(1000); // 1 Hz
  }
}

//static void CanRxTask(void *argument)
//{
//  LogMsg_t log;
//  CanMsg_t m;
//  for (;;)
//  {
//    if (osMessageQueueGet(canRxQ, &m, NULL, osWaitForever) == osOK)
//    {
//      // format a log line and send to logger
//      log.len = (uint16_t)snprintf(log.buf, sizeof(log.buf),
//               "CAN RX ID=0x%03lX DLC=%lu data=%02X %02X %02X %02X %02X %02X %02X %02X\r\n",
//               (unsigned long)m.hdr.StdId,
//               (unsigned long)m.hdr.DLC,
//               m.data[0], m.data[1], m.data[2], m.data[3],
//               m.data[4], m.data[5], m.data[6], m.data[7]);
//
//      (void)osMessageQueuePut(logQ, &log, 0, 10);
//    }
//  }
//}

static void CanRxTask(void *argument)
{
  CanMsg_t m;
  uint32_t local_cnt = 0;           // for occasional reporting
  uint32_t last_report_ms = 0;

  for (;;)
  {
    if (osMessageQueueGet(canRxQ, &m, NULL, osWaitForever) == osOK)
    {
      // Just count; no long UART lines
      g_can_rx_cnt++;
      local_cnt++;

      // --- OPTIONAL: brief status every 50 frames or 1 s ---
      if (local_cnt >= 50 || (HAL_GetTick() - last_report_ms) > 1000) {
        LogMsg_t msg;
        msg.len = (uint16_t)snprintf(msg.buf, sizeof(msg.buf),
                   "CAN: TX=%lu RX=%lu ERR=%lu\r\n",
                   (unsigned long)g_can_tx_cnt,
                   (unsigned long)g_can_rx_cnt,
                   (unsigned long)g_can_err_cnt);
        (void)osMessageQueuePut(logQ, &msg, 0, 0); // non-blocking log
        local_cnt = 0;
        last_report_ms = HAL_GetTick();
      }
      // ------------------------------------------------------
    }
  }
}


void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart == &huart2) {
    uint8_t b = (uint8_t)uart_rx_byte;
    // push byte to queue (don’t block in ISR)
    (void)osMessageQueuePut(rxByteQ, &b, 0, 0);
    // re-arm next byte
    HAL_UART_Receive_IT(&huart2, (uint8_t*)&uart_rx_byte, 1);
  }
}

static void cli_print(const char *fmt, ...)
{
  LogMsg_t m;
  va_list ap;
  va_start(ap, fmt);
  m.len = (uint16_t)vsnprintf(m.buf, sizeof(m.buf), fmt, ap);
  va_end(ap);
  (void)osMessageQueuePut(logQ, &m, 0,0);
}

static void cli_handle_line(const char *line)
{
  // trim leading spaces
  while (*line==' ' || *line=='\t') line++;

  if (strcmp(line, "help") == 0) {
    cli_print("Commands:\r\n");
    cli_print("  help\r\n");
    cli_print("  status\r\n");
    cli_print("  can tx <id> <8 bytes hex>\r\n");
    return;
  }

  if (strcmp(line, "status") == 0) {
    size_t heap_free = xPortGetFreeHeapSize();

    // stack high-water (words) for your tasks
    UBaseType_t hb_hw = uxTaskGetStackHighWaterMark((TaskHandle_t)hearbeatTaskHandle);
    UBaseType_t lg_hw = uxTaskGetStackHighWaterMark((TaskHandle_t)LoggerTaskHandle);
    UBaseType_t cli_hw = uxTaskGetStackHighWaterMark((TaskHandle_t)CliTaskHandle);

    cli_print("Status:\r\n");
    cli_print("  Heap free: %u bytes\r\n", (unsigned)heap_free);
    cli_print("  Stack HW: HB=%u, LOG=%u, CLI=%u (words)\r\n",
              (unsigned)hb_hw, (unsigned)lg_hw, (unsigned)cli_hw);
    cli_print("  CAN: TX=%lu RX=%lu ERR=%lu\r\n",
              (unsigned long)g_can_tx_cnt,
              (unsigned long)g_can_rx_cnt,
              (unsigned long)g_can_err_cnt);
    return;
  }

  // can tx 0x123 01 02 03 04 05 06 07 08
  if (strncmp(line, "can tx", 6) == 0) {
    unsigned id;
    unsigned b[8];
    // allow 0x... or decimal for ID
    int n = sscanf(line + 6, "%i %x %x %x %x %x %x %x %x",
                   (int*)&id, &b[0], &b[1], &b[2], &b[3], &b[4], &b[5], &b[6], &b[7]);
    if (n == 9 && id <= 0x7FF) {
      CAN_TxHeaderTypeDef tx = {0};
      uint8_t d[8];
      for (int i=0;i<8;i++) d[i] = (uint8_t)b[i];

      tx.StdId = (uint32_t)id;
      tx.IDE   = CAN_ID_STD;
      tx.RTR   = CAN_RTR_DATA;
      tx.DLC   = 8;

      uint32_t mbx;
      if (HAL_CAN_AddTxMessage(&hcan1, &tx, d, &mbx) == HAL_OK) {
        g_can_tx_cnt++;
        cli_print("CAN TX queued: ID=0x%03X\r\n", id);
      } else {
        cli_print("CAN TX error\r\n");
      }
    } else {
      cli_print("Usage: can tx <id> <8 bytes>\r\n");
    }
    return;
  }

  cli_print("Unknown cmd. Type 'help'.\r\n");
}

static void CliTask(void *argument)
{
  char line[96];
  size_t idx = 0;

  cli_print("CLI ready. Type 'help'.\r\n");

  for (;;) {
    uint8_t ch;
    if (osMessageQueueGet(rxByteQ, &ch, NULL, osWaitForever) == osOK) {

      // optional echo:
      // HAL_UART_Transmit(&huart2, &ch, 1, HAL_MAX_DELAY);

      if (ch == '\r' || ch == '\n') {
        line[idx] = '\0';
        if (idx > 0) {
          cli_handle_line(line);
          idx = 0;
        }
      } else if (ch == 8 || ch == 127) { // backspace
        if (idx) idx--;
      } else if (idx < sizeof(line)-1) {
        line[idx++] = (char)ch;
      }
    }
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


/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM2 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM2)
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

#ifdef  USE_FULL_ASSERT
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
