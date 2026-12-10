/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : STM32F103C8T6 蓝牙 Y2K 遥感控制 + 蓝牙调速 + 8路PD自动寻路双模版
  *
  * CubeMX 只需新增 1 个外设：
  *   Connectivity -> USART1:
  *     - Mode: Asynchronous (自动占用 PA9=TX, PA10=RX)
  *     - Baud Rate: 9600 Bits/s (HC-05 / JDY-23 / HC-08 出厂默认波特率)
  *     - NVIC Settings -> 勾选 [v] USART1 global interrupt
  *
  * 蓝牙接线：
  *   蓝牙 TXD -> 蓝板 PA10 (RX)
  *   蓝牙 RXD -> 蓝板 PA9  (TX)
  *   蓝牙 VCC -> 5V 或 3.3V（看模块背面丝印，常见带底板 HC-05/JDY-23 接 5V，裸片接 3.3V）
  *   蓝牙 GND -> 蓝板 GND（共地）
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdlib.h>
#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define RX_BUF_SIZE 32
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;

TIM_HandleTypeDef htim2;

UART_HandleTypeDef huart1;

/* USER CODE BEGIN PV */
/* ===== 1. 传感器标定参数（已按实测白2400/黑几百配好） ===== */
uint16_t adc_buf[8]    = {0};
uint8_t  a[8]          = {0};
uint16_t threshold     = 1500;
uint8_t  black_is_high = 0;

/* ===== 2. 蓝牙双模控制 & 调速参数 ===== */
volatile uint8_t car_mode   = 0;      // 0 = 蓝牙摇杆手动遥控（默认停车安全启动）, 1 = 自动8路PD寻路
volatile int     base_speed = 650;    // 蓝牙可实时调速 (250 ~ 1000)
volatile int     joy_x      = 0;      // 摇杆左右 (-100 ~ +100)
volatile int     joy_y      = 0;      // 摇杆前后 (-100 ~ +100)

/* ===== 3. PD 寻路参数 ===== */
int   min_speed  = 350;
float slow_k     = 40.0f;
float Kp         = 60.0f;
float Kd         = 120.0f;
float error      = 0.0f;
float last_error = 0.0f;
int   left_pwm   = 0;
int   right_pwm  = 0;

/* ===== 4. 蓝牙串口中断接收缓冲 ===== */
uint8_t  rx_byte = 0;
char     rx_line[RX_BUF_SIZE];
uint8_t  rx_idx = 0;
volatile uint8_t cmd_ready = 0;
char     cmd_copy[RX_BUF_SIZE];
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM2_Init(void);
static void MX_ADC1_Init(void);
static void MX_USART1_UART_Init(void);
/* USER CODE BEGIN PFP */
void Motor_Set(int left, int right);
void Parse_Bluetooth_Cmd(char *cmd);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void Motor_Set(int left, int right)
{
  if (left  >  1000) left  =  1000;
  if (left  < -1000) left  = -1000;
  if (right >  1000) right =  1000;
  if (right < -1000) right = -1000;

  /* 左轮：PA2/PA3 方向 + TIM2_CH1 (PA0) */
  if (left >= 0)
  {
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_2, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_3, GPIO_PIN_RESET);
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, left);
  }
  else
  {
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_2, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_3, GPIO_PIN_SET);
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, -left);
  }

  /* 右轮：PA4/PA5 方向 + TIM2_CH2 (PA1) */
  if (right >= 0)
  {
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, right);
  }
  else
  {
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, -right);
  }
}

/**
  * @brief  解析手机/电脑网页发来的蓝牙指令：
  *         - J:<x>,<y>  摇杆 (-100..100)
  *         - V:<spd>    蓝牙调速 (200..1000)
  *         - M:0 / M:1  切换 手动遥控(0) / 自动寻路(1)
  *         - S          紧急刹车
  */
void Parse_Bluetooth_Cmd(char *cmd)
{
  if (cmd[0] == 'J' && cmd[1] == ':')
  {
    char *comma = strchr(cmd + 2, ',');
    if (comma != NULL)
    {
      *comma = '\0';
      joy_x = atoi(cmd + 2);
      joy_y = atoi(comma + 1);
      if (joy_x >  100) joy_x =  100;
      if (joy_x < -100) joy_x = -100;
      if (joy_y >  100) joy_y =  100;
      if (joy_y < -100) joy_y = -100;
    }
  }
  else if (cmd[0] == 'V' && cmd[1] == ':')
  {
    int spd = atoi(cmd + 2);
    if (spd < 200)  spd = 200;
    if (spd > 1000) spd = 1000;
    base_speed = spd;
  }
  else if (cmd[0] == 'M' && cmd[1] == ':')
  {
    car_mode = (cmd[2] == '1') ? 1 : 0;
    if (car_mode == 0)
    {
      joy_x = 0;
      joy_y = 0;
      Motor_Set(0, 0);
    }
    else
    {
      last_error = 0.0f;
    }
  }
  else if (cmd[0] == 'S')
  {
    car_mode = 0;
    joy_x = 0;
    joy_y = 0;
    Motor_Set(0, 0);
  }
}

/* 串口每收到 1 个字节自动触发一次中断回调 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART1)
  {
    if (rx_byte == '\n' || rx_byte == '\r')
    {
      if (rx_idx > 0)
      {
        rx_line[rx_idx] = '\0';
        memcpy(cmd_copy, rx_line, rx_idx + 1);
        cmd_ready = 1;
        rx_idx = 0;
      }
    }
    else if (rx_idx < RX_BUF_SIZE - 1)
    {
      rx_line[rx_idx++] = (char)rx_byte;
    }
    else
    {
      rx_idx = 0; // 防溢出重置
    }

    /* 重新挂起下一次 1 字节接收中断（必须写！） */
    HAL_UART_Receive_IT(&huart1, &rx_byte, 1);
  }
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

  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  MX_GPIO_Init();
  MX_TIM2_Init();
  MX_ADC1_Init();
  MX_USART1_UART_Init();

  /* USER CODE BEGIN 2 */
  HAL_ADCEx_Calibration_Start(&hadc1);

  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);
  Motor_Set(0, 0);

  /* 开启 USART1 蓝牙串口 1 字节中断接收 */
  HAL_UART_Receive_IT(&huart1, &rx_byte, 1);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  const int8_t weight[8] = {-7, -5, -3, -1, 1, 3, 5, 7};

  while (1)
  {
    /* 0. 如果收到完整的蓝牙指令，立即解析 */
    if (cmd_ready)
    {
      cmd_ready = 0;
      Parse_Bluetooth_Cmd(cmd_copy);
    }

    if (car_mode == 0)
    {
      /* ===== 模式 0：蓝牙摇杆手动遥控（差速混控） ===== */
      /* 如果摇杆左右反了，把下面两个 +/- joy_x 对调即可 */
      int spd = base_speed;
      left_pwm  = ((joy_y - joy_x) * spd) / 100;
      right_pwm = ((joy_y + joy_x) * spd) / 100;
      Motor_Set(left_pwm, right_pwm);
      HAL_Delay(5);
    }
    else
    {
      /* ===== 模式 1：8 路模拟量自动 PD 寻路 ===== */
      for (int i = 0; i < 8; i++)
      {
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, (i & 0x01)        ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, ((i >> 1) & 0x01) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, ((i >> 2) & 0x01) ? GPIO_PIN_SET : GPIO_PIN_RESET);

        for (volatile int d = 0; d < 200; d++);

        HAL_ADC_Start(&hadc1);
        if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK)
        {
          uint16_t raw = HAL_ADC_GetValue(&hadc1);
          adc_buf[i] = raw;
          a[i] = black_is_high ? ((raw > threshold) ? 1 : 0)
                               : ((raw < threshold) ? 1 : 0);
        }
      }

      int sum = 0, count = 0;
      for (int i = 0; i < 8; i++)
      {
        if (a[i] == 1)
        {
          sum += weight[i];
          count++;
        }
      }
      error = (count > 0) ? ((float)sum / count) : last_error;

      float abs_err = (error >= 0.0f) ? error : -error;
      int dyn_speed = base_speed - (int)(abs_err * slow_k);
      if (dyn_speed < min_speed) dyn_speed = min_speed;

      float turn = Kp * error + Kd * (error - last_error);
      last_error = error;

      left_pwm  = dyn_speed - (int)turn;
      right_pwm = dyn_speed + (int)turn;
      Motor_Set(left_pwm, right_pwm);

      HAL_Delay(2);
    }
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                              | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV6;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

static void MX_ADC1_Init(void)
{
  ADC_ChannelConfTypeDef sConfig = {0};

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

  sConfig.Channel = ADC_CHANNEL_6;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
}

static void MX_TIM2_Init(void)
{
  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 3;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 999;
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
  if (HAL_TIM_PWM_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim2, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim2, &sConfigOC, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
  HAL_TIM_MspPostInit(&htim2);
}

static void MX_USART1_UART_Init(void)
{
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 9600;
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
}

static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_5
                         | GPIO_PIN_7, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0 | GPIO_PIN_1, GPIO_PIN_RESET);

  GPIO_InitStruct.Pin = GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_5
                      | GPIO_PIN_7;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}

void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
  }
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint8_t *line)
{
}
#endif
