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

### VS Code 核心代码
```c
  /* USER CODE BEGIN 2 */
  // ⚠️ 必须手动启动定时器中断，否则不会开始计数！
  HAL_TIM_Base_Start_IT(&htim2);
  /* USER CODE END 2 */
```
在 `Core/Src/main.c` 最底部重写定时溢出回调函数：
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

### VS Code 呼吸灯代码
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

---

## 6. 灵魂总结：为什么每一步都要这么配？

1. **为什么 `Clock Source` 选 `Internal Clock`？**
   - 定时器默认关闭，选内部时钟就是把 72MHz 时钟树接进来推动 `CNT` 递增。
2. **为什么 1 秒要拆成 `PSC = 7199`、`ARR = 9999`？（为什么都减 1？）**
   - 寄存器从 **`0`** 开始数，所以 `0~7199` 是 7200 分频、`0~9999` 是 10000 格。
   - STM32F103 的 TIM2 是 **16 位寄存器**，最大值仅 **`65535`**，装不下 72,000,000，必须先用 `PSC` 降速再用 `ARR` 计数。
3. **为什么 `Init`、`Start`、`Start_IT` 不一样？**
   - `HAL_TIM_Base_Init(&htim2)`：只把参数写进寄存器（CubeMX 自动生成）。
   - `HAL_TIM_Base_Start(&htim2)`：只启动计数，**不开中断**。
   - `HAL_TIM_Base_Start_IT(&htim2)`：**启动计数 + 开启溢出中断**（我们要手写的是它！）。
4. **为什么所有 HAL 函数都要传地址 `&htim2`？**
   - ① HAL 内部要修改句柄原件里的运行状态（`State` 等），C 语言必须传指针；② 指针只占 4 字节省内存；③ 一套函数通过传不同句柄复用所有定时器（面向对象设计）。
5. **什么是回调函数（Callback）？**
   - 像点外卖留手机号：你提前写好 `HAL_TIM_PeriodElapsedCallback()`，**千万别手动调用它**；等定时溢出时，HAL 中断系统自动“回拨”执行它。因为 TIM1~4 共用同一个回调，内部必须判断 `if (htim->Instance == TIM2)`。
6. **PWM 的 `CNT`、`ARR`、`CCR` 跑道类比与占空比体现位置**：
   - `CNT` = 不断从 0 跑到 `ARR` 再归零的运动员；`ARR` = 跑道终点线（决定频率）；`CCR` = 跑道中间的开关阈值线（`CNT < CCR` 高电平，`CNT >= CCR` 低电平，决定**占空比**）。
   - **占空比在哪里改？**
     - CubeMX 开机初始占空比：`PWM Generation Channel 1` → **`Pulse`**（就是 `CCR`）。
     - 运行时动态改占空比：`__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, ccr);`。

---

## 7. 实战拓展：直流电机 PWM 调速与驱动板供电（已蓝板实操验收 ✅）

### ① 呼吸灯防爆闪经典 Bug：`set < 0` vs `set <= 0`
- 如果减步长判断写成 `if (set < 0) d = 10;`，当 `set == 0` 时会再减成负数（如 `-10`），传入无符号 `CCR` 寄存器时发生**下溢**变成 `65526`（远大于 `ARR = 999`），导致 LED 在最暗瞬间突然 **100% 爆闪**！
- **正确写法**：`if (set <= 0) d = 10;`，到 `0` 立刻掉头，绝不出现负数。

### ② 直流电机 PWM 调速参数（高频静音）
- **推荐参数**：`PSC = 3`（或 `7`），`ARR = 999` → 频率 **18 kHz**（超过人耳高频范围，避免电机发出“滋滋滋”电流啸叫）。
- **`__HAL_TIM_SET_COMPARE` 范围不变**：依然是 **`0 ~ 1000`**（占空比上限只由 `ARR` 决定，与 `PSC` 无关；真实电机因摩擦力通常在 `300 ~ 1000` 顺畅起转）。

### ③ 两线直流电机接线与供电安全红线
- **严禁直连**：STM32 引脚最大输出约 `20mA`，**绝对不能直接插电机**，必须通过电机驱动模块（如 **TB6612FNG** 或 **L298N**）。
- **两线电机接法**：直流电机 2 根线不分正负极，直接接驱动板输出口 **`AO1 / AO2`**（L298N 为 `OUT1 / OUT2`）。
- **控制信号（3 根线）**：STM32 的 `PWM` 引脚（如 `PA0`）接驱动板 `PWMA/ENA` 控速度；另用 2 个普通 `GPIO_Output` 接 `AIN1/AIN2` 控正反转。
- **电源与共地铁律**：
  1. **动力电（`VM` / `12V`）**：接独立电池或外部电源，切勿从 STM32 的 `3.3V` 或 ST-Link 取电带电机。
  2. **逻辑电**：TB6612 的 `VCC` 和 `STBY` 接 STM32 `3.3V`；L298N 板载 5V 降压（跳线帽插着时）无需外接逻辑电。
  3. **必须共地（`GND`）**：外部电源负极 + 驱动板 `GND` + STM32 `GND` 三者必须连在一起！

