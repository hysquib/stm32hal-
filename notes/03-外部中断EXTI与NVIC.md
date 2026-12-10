# 03. 外部中断（EXTI）与 NVIC

> 中断让 CPU 不再“死盯”按键：平时安心在 `while(1)` 里干别的，引脚电平一跳变，硬件立刻“拍 CPU 肩膀”优先处理。

---

## 1. 上升沿（Rising）vs 下降沿（Falling）

- **上升沿（Rising Edge）**：电平从 **低（0V）→ 高（3.3V）** 跳变的瞬间。
  - 适用：按键一端接 `3.3V`、引脚配置为 **下拉输入（Pull-down）**。
- **下降沿（Falling Edge）**：电平从 **高（3.3V）→ 低（0V）** 跳变的瞬间。
  - 适用：按键一端接 `GND`、引脚配置为 **上拉输入（Pull-up）**（最常见！）。
- **双边沿（Rising/Falling）**：按下和松开都会触发中断。

---

## 2. HAL 库中断的“三步接力”回调机制

很多初学者看不懂 HAL 库为什么不在 `EXTI0_IRQHandler()` 里直接写代码，其实 HAL 帮你做了非常优雅的封装：

```text
① PA0 按键按下（下降沿）
      ▼
② 硬件自动跳转到 stm32f1xx_it.c 里的 EXTI0_IRQHandler()
      ▼  (里面调用 HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_0)，自动清除中断标志位！)
③ 自动调用回调函数 HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
```

- HAL 库源码里给 `HAL_GPIO_EXTI_Callback` 加了 **`__weak`（弱定义）** 修饰符，默认是个空函数。
- 你只要在 `main.c` 里**重写一个一模一样名字的函数**，编译器就会自动用你写的版本顶替默认空函数！
- **好处**：不用自己查寄存器清中断标志位，而且代码全留在 `main.c` 里，CubeMX 重新生成工程也不会丢。

---

## 3. NVIC 中断优先级（谁先插队？）

**NVIC（嵌套向量中断控制器）** 负责管理所有中断的轻重缓急。STM32 有两个优先级概念（**数字越小，优先级越高！**）：

1. **抢占优先级（Preemption Priority）**：能不能**打断别人**。高抢占优先级的中断可以打断正在执行的低抢占优先级中断（中断嵌套）。
2. **响应优先级（Subpriority）**：如果两个中断**同时到达**且抢占优先级相同，谁先排队执行（不能互相打断）。

> ⚠️ **新手头号避坑**：
> SysTick 滴答定时器的默认抢占优先级是 **15（最低）**。如果你在外部中断回调函数里调用了 **`HAL_Delay()`**，由于外部中断抢占优先级比 SysTick 高，SysTick 永远抢不到 CPU，`uwTick` 不会加 1，程序就会**永久死锁卡死**！
> **铁律：中断回调函数里只置标志位或翻转引脚，绝对不放 `HAL_Delay()`！**

---

## 4. STM32CubeMX + VS Code (CMake) 实战：`PA0` 外部中断控制 `PC13` LED

### CubeMX 配置 3 步走
1. 点 `PA0` → 选择 **`GPIO_EXTI0`**。
2. 左侧 `System Core -> GPIO` → 点 `PA0`：
   - `GPIO mode`：选择 **`External Interrupt Mode with Falling edge trigger detection`**（下降沿触发）
   - `GPIO Pull-up/Pull-down`：选择 **`Pull-up`**（上拉）
3. 左侧 `System Core -> NVIC` → 勾选 **`EXTI line0 interrupt`**（**最容易忘的一步！不勾选中断不会生效！**）。

### VS Code 核心代码（写在 `Core/Src/main.c` 最底部的 `USER CODE BEGIN 4` 区域）
```c
/* USER CODE BEGIN 4 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  // 判断是不是 PA0 触发的中断（因为多个引脚可能共用同一个回调函数）
  if (GPIO_Pin == GPIO_PIN_0)
  {
    HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13); // 翻转板载 LED（快进快出！）
  }
}
/* USER CODE END 4 */
```

---

## 5. 本关 HAL 库高频中断函数百宝箱

| 函数 | 作用说明 |
| :--- | :--- |
| `HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)` | **最常用**：用户重写的外部中断回调函数 |
| `HAL_NVIC_SetPriority(IRQn, Preempt, Sub)` | 设置某个中断的抢占优先级和响应优先级（CubeMX 自动生成） |
| `HAL_NVIC_EnableIRQ(IRQn)` | 使能某个中断通道（如 `EXTI0_IRQn`） |
| `HAL_NVIC_DisableIRQ(IRQn)` | 临时关闭某个中断通道（进入关键临界区时常用） |
