# 01-B. GPIO 输入与按键消抖

> 本节学习 STM32F103C8T6 的 GPIO 输入模式（上拉 / 下拉 / 浮空）以及机械按键的软件消抖方法。

---

## 1. GPIO 的三种数字输入模式

| 输入模式 | CubeMX 选项 | 内部电路状态 | 适用场景 |
| :--- | :--- | :--- | :--- |
| **上拉输入** | `Pull-up` | 内部接弱上拉电阻（约 40kΩ）到 3.3V，悬空时默认读到 **高电平（1）** | **按键一端接引脚、另一端接 GND**（最常用！） |
| **下拉输入** | `Pull-down` | 内部接弱下拉电阻到 GND，悬空时默认读到 **低电平（0）** | 按键一端接引脚、另一端接 3.3V |
| **浮空输入** | `No pull-up and no pull-down` | 内部无上下拉，电平完全由外部电路决定；悬空时容易受电磁干扰乱跳 | 外部已有明确上下拉电阻或接其他芯片推挽输出（如串口 RX） |

---

## 2. 什么是按键抖动？如何消抖？

物理轻触按键内部是金属弹片，在**按下**或**松开**的瞬间会产生 **5~15 ms** 的机械弹跳，导致引脚电平在高低之间快速跳变多次。如果不消抖，按一次按键可能被 CPU 误判为按了 3~5 次。

**最经典的软件消抖三步法**：
1. 检测到按键按下（低电平）
2. 延时 `HAL_Delay(20)` 避开抖动期，再次确认仍为低电平
3. 执行动作（如翻转 LED），并用 `while` 等待按键松手（防止长按导致 LED 疯狂闪烁）

---

## 3. HAL 库按键读取实战代码（`PA0` 按键控制 `PC13` LED）

### CubeMX 配置
- `PC13`：`GPIO_Output`（推挽输出）
- `PA0`：`GPIO_Input`，并在左侧 `GPIO` 配置中将 `GPIO Pull-up/Pull-down` 设为 **`Pull-up`**

### Keil MDK 核心代码（`main.c` 的 `while (1)` 中）
```c
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    // 1. 检测到 PA0 被拉低（按键按下）
    if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_RESET)
    {
      HAL_Delay(20); // 2. 软件消抖：等待 20ms 避开机械抖动

      // 3. 再次确认确实按下了
      if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_RESET)
      {
        HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13); // 翻转板载 LED

        // 4. 等待按键松手（防长按连触发）
        while (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_RESET);
      }
    }
    /* USER CODE END WHILE */
  }
```

> 💡 **进阶伏笔**：上面用 `HAL_Delay(20)` 和 `while` 死等虽然简单，但会**阻塞主循环**。等我们学到 **第 03 课（外部中断 EXTI）** 和 **第 04 课（定时器 TIM）** 时，就能实现完全不阻塞 CPU 的优雅按键检测！
