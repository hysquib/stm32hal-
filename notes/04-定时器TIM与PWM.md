# 04. 定时器（TIM）基础与 PWM 呼吸灯

> 定时器（Timer）是 STM32 最万能的外设：既能做**精准定时中断**（替代不准的软件延时），又能输出 **PWM 波** 控制 LED 亮度、舵机角度、直流电机转速。

---

## 1. STM32F103C8T6 定时器资源一览

| 定时器 | 类型 | 输入时钟（72MHz 系统） | 常见用途 |
| :--- | :--- | :--- | :--- |
| **TIM1** | 高级定时器（16位） | 72 MHz（APB2） | 三相电机、带死区互补 PWM |
| **TIM2 / TIM3 / TIM4** | 通用定时器（16位） | **72 MHz**（APB1 36MHz ×2） | **日常主力**：定时中断、PWM 呼吸灯/舵机、编码器测速 |

---

## 2. 定时器核心三兄弟：PSC、CNT、ARR

把定时器想象成一块**秒表**：
1. **`PSC`（预分频器 Prescaler）**：把 72MHz 降速，决定“秒表多久跳一格”。
   - 实际分频系数 = **`PSC + 1`**（因为硬件从 0 开始算）。
2. **`CNT`（计数器 Counter）**：当前数到了第几格（每来一个分频后的时钟脉冲就自动 +1）。
3. **`ARR`（自动重装载值 Auto-Reload Register）**：秒表的“终点线”。
   - 当 `CNT` 数到 `ARR` 时，**触发一次更新中断（溢出）**，然后 `CNT` 自动归零重新数！
   - 实际计数次数 = **`ARR + 1`**。

### 黄金公式（必背！）
$$T_{\text{溢出}} = \frac{(PSC + 1) \times (ARR + 1)}{72\text{ MHz}}, \qquad f_{\text{溢出}} = \frac{72\text{ MHz}}{(PSC + 1) \times (ARR + 1)}$$

### 72MHz 下最常用的“傻瓜参数表”（直接抄！）

| 目标定时周期 / 频率 | `PSC`（预分频） | 计数时钟 | `ARR`（重装载） | 典型用途 |
| :--- | :---: | :---: | :---: | :--- |
| **1 ms**（1 kHz） | `71` | 1 MHz (1μs/格) | `999` | PWM 呼吸灯（1kHz）、毫秒级任务 |
| **10 ms**（100 Hz） | `719` | 100 kHz | `999` | **非阻塞按键定时扫描** |
| **20 ms**（50 Hz） | `71` | 1 MHz (1μs/格) | `19999` | **SG90 舵机标准 50Hz PWM**（CCR 500~2500 对应 0°~180°） |
| **1 s**（1 Hz） | `7199` | 10 kHz | `9999` | 1 秒闪烁灯、秒级时钟 |

---

## 3. 实战一：TIM2 定时中断（精准 1 秒翻转 `PC13`）

### CubeMX 配置
1. `Timers -> TIM2` → `Clock Source` 选 **`Internal Clock`**。
2. `Parameter Settings`：`Prescaler (PSC)` 填 **`7199`**，`Counter Period (ARR)` 填 **`9999`**。
3. `NVIC Settings`：勾选 **`TIM2 global interrupt`** ✅。

### Keil MDK 核心代码
```c
  /* USER CODE BEGIN 2 */
  // ⚠️ 必须手动启动定时器中断，否则不会开始计数！
  HAL_TIM_Base_Start_IT(&htim2);
  /* USER CODE END 2 */
```
在 `main.c` 最底部重写定时溢出回调函数：
```c
/* USER CODE BEGIN 4 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  if (htim->Instance == TIM2) // 判断是 TIM2 溢出
  {
    HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13); // 精准每 1 秒翻转一次！
  }
}
/* USER CODE END 4 */
```

---

## 4. 实战二：PWM 呼吸灯原理与代码（以 `TIM2_CH1` -> `PA0` 为例）

- **PWM（脉冲宽度调制）**：保持周期（`ARR`）不变，通过改变 **`CCR`（比较寄存器）** 来调节高电平所占的比例（**占空比**）：
  $$\text{Duty} = \frac{CCR}{ARR + 1} \times 100\%$$
- 当 `CNT < CCR` 时引脚输出高电平；当 `CNT >= CCR` 时输出低电平。
- 当频率设为 **1000 Hz** 时，人眼有视觉暂留，看不出闪烁，只会感觉 LED 亮度随占空比平滑明暗变化（呼吸灯）！

> 💡 **注意**：板载 `PC13` 引脚**没有**硬件定时器 PWM 通道，所以做硬件 PWM 呼吸灯时，通常外接一颗 LED 到支持 PWM 的引脚（如 `PA0` = `TIM2_CH1` 或 `PA6` = `TIM3_CH1`）。

### CubeMX 配置（1 kHz PWM）
1. `Timers -> TIM2` → `Clock Source` 选 `Internal Clock`，`Channel1` 选 **`PWM Generation CH1`**（`PA0` 会自动变绿）。
2. `Prescaler` 填 **`71`**，`Counter Period (ARR)` 填 **`999`**（1kHz）。

### Keil MDK 呼吸灯代码
```c
  /* USER CODE BEGIN 2 */
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1); // 启动 TIM2 通道 1 的 PWM 输出
  uint16_t duty = 0;
  int8_t dir = 1;
  /* USER CODE END 2 */

  /* USER CODE BEGIN WHILE */
  while (1)
  {
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, duty); // 动态修改 CCR 占空比！
    duty += dir * 10;
    if (duty >= 1000) dir = -1;
    if (duty <= 0)    dir = 1;
    HAL_Delay(15);
  }
  /* USER CODE END WHILE */
```

---

## 5. 本关 HAL 库高频定时器函数百宝箱

| 函数 / 宏 | 作用说明 |
| :--- | :--- |
| `HAL_TIM_Base_Start_IT(&htim2)` | 启动定时器并开启更新中断（**最常用**） |
| `HAL_TIM_PeriodElapsedCallback(htim)` | 定时溢出回调函数（用户重写，记得判断 `htim->Instance == TIM2`） |
| `HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1)` | 启动指定通道的 PWM 输出 |
| `__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, val)` | **运行时动态修改 CCR**（改占空比/调亮度/转舵机神器！） |
| `__HAL_TIM_SET_AUTORELOAD(&htim2, arr)` | 运行时动态修改 ARR（改 PWM 频率，比如蜂鸣器弹音乐！） |
| `__HAL_TIM_GET_COUNTER(&htim2)` | 读取当前 `CNT` 计数值 |
