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
