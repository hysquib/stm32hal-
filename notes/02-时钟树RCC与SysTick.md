# 02. 时钟树（RCC）与滴答定时器（SysTick）

> 时钟是单片机的“心脏”。STM32 为了省电，**所有外设默认都是断电（关闭时钟）的**，用哪个外设就必须先开它的时钟（CubeMX 会自动帮我们生成）。

---

## 1. 为什么需要时钟树？72MHz 是怎么来的？

STM32F103C8T6 最小系统板上焊了一颗 **8 MHz** 的外部高速晶振（**HSE**），但芯片最高主频是 **72 MHz**。
在 CubeMX 的 `Clock Configuration` 中，最经典的满血配置路径是：

```text
HSE 外部晶振 (8 MHz) ──▶ PLL 锁相环 (×9 倍频) ──▶ SYSCLK 系统时钟 (72 MHz)
                                                       │
                          ┌────────────────────────────┼────────────────────────────┐
                          ▼                            ▼                            ▼
                    AHB / HCLK                   APB2 (高速外设)              APB1 (低速外设)
                     (72 MHz)                     (72 MHz, ÷1)                 (36 MHz, ÷2)
                  CPU、内存、DMA              GPIOA~C、USART1、TIM1       TIM2/3/4、USART2/3、I2C
```

> ⚠️ **两条铁律**：
> 1. **APB1 总线最高只能跑 36 MHz**（超过会标红报错），所以当 `SYSCLK = 72 MHz` 时，APB1 必须设为 **÷2 分频**。
> 2. **HSI（内部 8MHz RC 振荡器）** 虽然不用外部晶振，但精度较差，且进入 PLL 前固定 ÷2（最高只能倍频到 64MHz），所以有外部晶振时优先选 **HSE**。

### CubeMX 配置 72MHz 三步走
1. `Pinout & Configuration` → `System Core` → `RCC` → 将 **High Speed Clock (HSE)** 选为 **`Crystal/Ceramic Resonator`**（启用外部 8MHz 晶振）。
2. 切换到顶部 **`Clock Configuration`** 标签页。
3. 直接在 `HCLK (MHz)` 输入框里敲 **`72`** 然后按回车，CubeMX 会自动帮你算好 `HSE → PLL ×9 → 72MHz` 和 `APB1 ÷2 = 36MHz`！

---

## 2. 滴答定时器（SysTick）与 `HAL_GetTick()` 非阻塞定时

`HAL_Init()` 会自动把 Cortex-M3 内核自带的 **SysTick** 配置成每 **1 ms** 产生一次中断，并让全局变量 `uwTick` 加 1。

- `HAL_Delay(500)`：本质是死等 `uwTick` 增加 500，期间 CPU **什么别的都干不了（阻塞）**。
- `HAL_GetTick()`：直接返回当前的 `uwTick`（开机至今的毫秒数），用来写 **非阻塞定时**，让 CPU 一边等 LED 闪烁、一边还能灵敏响应按键！

### 非阻塞闪烁 LED 代码模板（告别 `HAL_Delay` 卡死！）
```c
  /* USER CODE BEGIN 2 */
  uint32_t last_tick = 0; // 记录上次翻转 LED 的时刻
  /* USER CODE END 2 */

  /* USER CODE BEGIN WHILE */
  while (1)
  {
    // 每隔 500ms 翻转一次 PC13，全程不阻塞 CPU！
    if (HAL_GetTick() - last_tick >= 500)
    {
      last_tick = HAL_GetTick();
      HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
    }

    // 这里可以同时放其他任务（比如按键扫描），完全不会被 500ms 卡住！
    /* USER CODE END WHILE */
  }
```
> 💡 用 `HAL_GetTick() - last_tick >= 500`（无符号减法）即使 `uint32_t` 在约 49.7 天后溢出回零，依然能准确计时，是嵌入式经典写法！

---

## 3. HAL 库高频系统与时钟函数百宝箱

| 函数 / 宏 | 作用说明 |
| :--- | :--- |
| `HAL_Init()` | 复位外设、初始化 Flash 接口与 1ms SysTick 滴答定时器（`main` 第一句） |
| `HAL_Delay(ms)` | 毫秒级阻塞延时（注意：**不要在中断回调函数里调用**，否则可能死锁！） |
| `HAL_GetTick()` | 获取系统启动以来的毫秒数（`uint32_t`），非阻塞定时神器 |
| `HAL_RCC_GetSysClockFreq()` | 运行时获取当前 `SYSCLK` 频率（单位 Hz，如 `72000000`） |
| `HAL_RCC_GetHCLKFreq()` | 获取 AHB (`HCLK`) 频率 |
| `HAL_RCC_GetPCLK1Freq()` | 获取 APB1 外设总线频率（如 `36000000`） |
| `HAL_RCC_GetPCLK2Freq()` | 获取 APB2 外设总线频率（如 `72000000`） |
| `__HAL_RCC_GPIOC_CLK_ENABLE()` | 开启指定外设的时钟（CubeMX 会在 `MX_GPIO_Init` 等函数里自动生成） |

---

## 4. 底层原理剥洋葱：时钟到底是怎么一层层运作起来的？

### 第一层（物理层）：时钟本质上是“极其规律的方波”
- 在电路里，时钟信号就是一根电线上不断在 **0V 和 3.3V 之间周期性跳变的方波**（`0 → 1 → 0 → 1`）。
- **8 MHz** 的意思是：这根线 **1 秒钟跳变 800 万次**；**72 MHz** 就是 **1 秒钟跳变 7200 万次**。
- **晶振（HSE）怎么产生方波？** 最小系统板上那颗银色金属小方块叫**石英晶振**。石英晶体有**压电效应**：给它通电，它就会像音叉一样以极其精准的物理固有频率（8 MHz）震动，芯片内部的起振电路把这种震动整形成方波。
- **内部 RC（HSI）是什么？** 芯片内部用电阻和电容拼出来的振荡电路，不用外接元件就能响，但受温度影响大（不准）。

### 第二层（数字电路层）：没有时钟，CPU 和寄存器根本“动不了”
- 单片机内部由数百万个 **触发器（Flip-Flop）** 和逻辑门组成。
- 触发器就像一台**只有在闪光灯亮起（上升沿 `0→1`）瞬间才拍照存盘的相机**：
  - 时钟每来一个上升沿，CPU 才把下一条指令从 Flash 搬出来、算一步加法、或者把数据写进 GPIO 寄存器。
  - **如果时钟停了，整个芯片的时间就“静止”了**（这就是单片机休眠/停机模式省电的原理）。
  - **为什么不是越快越好？** 电流在晶体管里跑需要时间。超过 72MHz，上一个门电路的电信号还没稳定，下一个时钟沿就来了，数据就会算错（超频蓝屏/跑飞）。

### 第三层（上电启动层）：从 0 到 72MHz 的“接力起飞”流程
刚通电时，外部晶振还没震稳，PLL 也没启动，STM32 是这样一步步起飞的（对应 `SystemClock_Config()` 源码）：
1. **默认安全起步**：上电瞬间，硬件强制先用 **内部 HSI (8 MHz)** 启动 CPU，保证代码能先跑起来。
2. **唤醒外部晶振**：代码写寄存器打开 **HSE**，然后 `while` 等待 `HSERDY` 标志位（等外部晶振震动稳定）。
3. **给 Flash 加等待周期**：Flash 闪存读取速度跟不上 72MHz，必须先设置 **Flash Latency = 2 Wait States**（否则一飙到 72MHz 读代码就死机）。
4. **启动 PLL 锁相环倍频**：把 8MHz 送进 PLL（内部用压控振荡器 VCO + 分频反馈闭环，把频率精准锁定在输入的 9 倍 = **72 MHz**），等待 `PLLRDY` 锁定标志位。
5. **切换总闸门**：配置好 AHB(÷1)、APB2(÷1)、APB1(÷2) 分频器，最后把 **SYSCLK 切换开关** 从 HSI 切到 PLL——全芯片正式进入 72MHz！

### 第四层（总线与功耗层）：为什么要做成一棵“树”？
- **不同外设“体质”不同**：CPU 和内存跑得快（72MHz，挂 **AHB**）；串口/定时器等外设没必要都跑 72MHz，分成高速 **APB2 (≤72MHz)** 和低速 **APB1 (≤36MHz)**，用**分频器**（本质是计数器，每收到 2 个脉冲才输出 1 个脉冲）把频率降下来。
- **独立水龙头（时钟门控）**：CMOS 电路只有在电平翻转时才耗电。STM32 给每个外设都装了一个“水龙头开关”（寄存器 `RCC_APB2ENR` 等），默认全关。用谁才开谁（如 `__HAL_RCC_GPIOC_CLK_ENABLE()`），既省电又防误操作。

---

## 5. STM32F103 完整时钟树结构图与核心分支原理

STM32F103 共有 **4 个独立时钟源**（2 高速 + 2 低速），通过 **多路选择器（MUX）**、**倍频器（PLL）** 和 **分频器（Prescaler）** 组成一棵完整的“时钟树”：

```mermaid
flowchart LR
    HSI["HSI 内部RC<br/>8 MHz"] -->|÷2 = 4MHz| PLLSRC{"PLLSRC<br/>多路选择"}
    HSI --> SW{"SW 系统时钟<br/>多路选择"}
    HSE["HSE 外部晶振<br/>4~16 MHz (板载8MHz)"] -->|÷1 或 ÷2| PLLSRC
    HSE --> SW
    PLLSRC --> PLLMUL["PLLMUL 倍频器<br/>×2 ~ ×16"]
    PLLMUL -->|最高 72MHz| SW

    SW --> SYSCLK["SYSCLK<br/>72 MHz"]
    SYSCLK --> AHB["AHB 预分频<br/>÷1 = 72 MHz (HCLK)"]

    AHB --> CORE["Cortex-M3 内核 / 内存 / DMA<br/>72 MHz"]
    AHB -->|÷8 或 ÷1| SYSTICK["SysTick 滴答定时器"]
    AHB --> APB1["APB1 预分频 (≤36MHz)<br/>÷2 = 36 MHz (PCLK1)"]
    AHB --> APB2["APB2 预分频 (≤72MHz)<br/>÷1 = 72 MHz (PCLK2)"]

    APB1 --> APB1_P["APB1 外设<br/>USART2/3, I2C1/2, SPI2, CAN"]
    APB1 -->|"若APB1分频≠1则×2"| TIM1_G["通用定时器 TIM2/3/4<br/>72 MHz!"]

    APB2 --> APB2_P["APB2 外设<br/>GPIOA~C, USART1, SPI1, TIM1"]
    APB2 -->|"÷6 = 12MHz (上限14MHz)"| ADC["ADC1 / ADC2"]

    LSI["LSI 内部低速 40kHz"] --> IWDG["独立看门狗 IWDG"]
    LSE["LSE 外部低速 32.768kHz"] --> RTC["实时时钟 RTC"]
```

### 时钟树上最容易踩坑的 4 个分支细节
1. **4 大时钟源分工**：
   - `HSE`（外部 8MHz 晶振）：高精度主时钟源，平时都用它倍频到 72MHz。
   - `HSI`（内部 8MHz RC）：上电默认起步用；如果外部晶振坏了，CSS（时钟安全系统）会自动切回 HSI 保命。
   - `LSE`（外部 32.768kHz 晶振）：专门给 **RTC 实时时钟** 用（因为 $2^{15} = 32768$，刚好 15 次二分频就是精准的 1 秒）。
   - `LSI`（内部 ~40kHz RC）：专门给 **独立看门狗（IWDG）** 用，主时钟死机了它还能独立计时复位芯片。
2. **定时器时钟 `×2` 的隐藏规则（面试 & 实战高频坑！）**：
   - 虽然 `APB1` 总线是 **36 MHz**，但 STM32 硬件规定：**只要 APB 分频系数 ≠ 1（比如 APB1 设了 ÷2），喂给该总线上定时器的时钟会自动 ×2**！
   - 所以 **TIM2 / TIM3 / TIM4 的实际输入时钟依然是 72 MHz**（不是 36 MHz！算 PWM 和定时周期时千万别算错）。
3. **ADC 时钟上限 14 MHz**：
   - `ADC` 挂在 `APB2 (72MHz)` 下，但 STM32F103 的 ADC 最高只能跑 **14 MHz**，所以必须经过 **÷6 分频 = 12 MHz**（或者 ÷8 = 9 MHz）。
4. **USB 时钟必须精准 48 MHz**：
   - 如果用到 USB，直接从 `PLL (72MHz)` 分出来一个 **÷1.5 分频**，刚好得到精准的 **48 MHz**。
