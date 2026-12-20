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

---

## 6. 底层进阶补全（江科大 `[5-1]` 核心细节）

### 6.1 AFIO 外部中断道岔与同号引脚互斥
- STM32F103 只有 **16 根外部中断线（`EXTI0 ~ EXTI15`）**，通过 **AFIO 多路选择器**（寄存器 `AFIO_EXTICR1 ~ 4`）从 `PA / PB / PC ...` 各组同号引脚中**多选一**。
- **同号互斥**：`PA0`、`PB0`、`PC0` 不能同时配置为外部中断（都抢 `EXTI0`）；`PA5` 与 `PB5` 同理不能同时开 EXTI。
- **异号并行**：`PA0`（`EXTI0`）与 `PB1`（`EXTI1`）编号不同，互不干扰，可同时启用。
- **不影响其他功能**：`PA0` 占用 `EXTI0` 后，未选为中断的 `PB0` / `PC0` 仍可正常作为普通 GPIO、ADC 或定时器引脚使用。

### 6.2 16 根 EXTI 线 → 7 个 NVIC 通道（独享 VIP 与拼车大巴）

| EXTI 线 | 对应 NVIC 中断向量 | 通道属性 | 实战后果 |
| :---: | :--- | :---: | :--- |
| `EXTI0 ~ EXTI4` | `EXTI0_IRQn` ~ `EXTI4_IRQn` | **5 个独享 VIP** | 可各自独立设置抢占优先级 |
| `EXTI5 ~ EXTI9` | **`EXTI9_5_IRQn`** | **拼车大巴 A** | 这 5 根线**共用同一个优先级槽位**，无法分别设高低 |
| `EXTI10 ~ EXTI15` | **`EXTI15_10_IRQn`** | **拼车大巴 B** | 这 6 根线**共用同一个优先级槽位**，无法分别设高低 |

- **底层分流流程**：拼车中断进入同一个 `EXTI9_5_IRQHandler()` 后，由 `HAL_GPIO_EXTI_IRQHandler()` 逐一检查 **`EXTI->PR`** 挂起寄存器区分来源并清标志，再统一调用唯一的 `HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)`，因此**回调里必须用 `if (GPIO_Pin == GPIO_PIN_x)` 判断来源**。

### 6.3 NVIC 优先级分组（`Group 0 ~ 4`）
- Cortex-M3 优先级理论为 8 bit，STM32F103 仅使用**高 4 位（`Bit7 ~ Bit4`）**，通过 `HAL_NVIC_SetPriorityGrouping()` 划分为「抢占优先级（能否半路打断嵌套）」和「响应优先级（同时到达时谁先排队，不能打断）」，**数值越小优先级越高**。

| 分组 | 抢占位（范围） | 响应位（范围） | 说明 |
| :---: | :---: | :---: | :--- |
| `Group 0` | 0 位（无） | 4 位（`0~15`） | 全员不能互相打断嵌套 |
| `Group 1` | 1 位（`0~1`） | 3 位（`0~7`） | 仅 2 级抢占 |
| `Group 2` | 2 位（`0~3`） | 2 位（`0~3`） | 江科大常用，均衡 |
| `Group 3` | 3 位（`0~7`） | 1 位（`0~1`） | 偏重抢占嵌套 |
| **`Group 4`** | **4 位（`0~15`）** | **0 位（无）** | **CubeMX HAL 默认（FreeRTOS 强制要求）** |

- **判定铁律**：仅当新中断的**抢占优先级数值严格更小**时才能半路打断嵌套；抢占值相同时，响应优先级只能决定**同时到达时的排队顺序**；若抢占与响应完全相同，按硬件中断向量表编号兜底。

---

## 7. 随堂复盘与一站式综合复习例程（三键 EXTI + NVIC + `oled_debug`）

### 7.1 随堂自测复盘
1. **Q1：`PA5` 和 `PB5` 能同时配外部中断吗？`PA5` 和 `PB6` 呢？后者能设成不同的抢占优先级吗？**
   - `PA5` 与 `PB5` **不能**（同号 `EXTI5`，AFIO 互斥）；
   - `PA5` 与 `PB6` **可以同时配**（异号 `EXTI5` vs `EXTI6`）；
   - 但两者**不能设成不同的抢占优先级**——因为同属 `EXTI9_5_IRQn` 拼车大巴，硬件只分配了 1 个优先级槽位（CubeMX NVIC 中只有合并的 `EXTI line[9:5] interrupts` 一行）。若需不同优先级，应拆到 `EXTI0~4` 或 `EXTI15_10`。
2. **Q2：`Group 2` 下，中断 A（抢占=1, 响应=2）执行时，中断 B（抢占=1, 响应=0）到达，B 能打断 A 吗？**
   - **不能！** 响应优先级只管“同时到达时排队插队”，不能半路打断同抢占优先级的中断。

### 7.2 综合复习例程：三键 EXTI + NVIC（兼容免 CubeMX `oled_debug`）

#### 硬件引脚与知识点分工（零冲突）

| 引脚 | 模式 / 触发 | 所属 NVIC 向量 | 抢占优先级 | 按下动作 | 复习重点 |
| :---: | :--- | :--- | :---: | :--- | :--- |
| **`PA0`** | `EXTI0` 下降沿 + 上拉 | `EXTI0_IRQn`（独享 VIP） | **`0`（最高）** | 计数清零 + 翻转 `PC13` | 独享向量可单独设高优先级 |
| **`PA5`** | `EXTI5` 下降沿 + 上拉 | `EXTI9_5_IRQn`（拼车） | **`2`** | 计数 `+1` | 异号并行 + 拼车共享优先级 |
| **`PB8`** | `EXTI8` 下降沿 + 上拉 | `EXTI9_5_IRQn`（拼车） | **`2`（共用）** | 计数 `-1` | 同车共用优先级 + `GPIO_Pin` 分流 |
| **`PC13`** | `GPIO_Output` | — | — | 随 `PA0` 翻转 | 板载 LED 心跳/急停指示 |
| `PB6/PB7` | 软件 I2C（免 CubeMX） | — | — | `oled_debug` 显示 | `#if __has_include` 零残留调试 |

> 💡 没有 3 个实体按键时，只需 **1 根杜邦线**：一头插蓝板 **`GND`**，另一头轻轻碰一下 `PA0` / `PA5` / `PB8` 即可产生下降沿中断！

#### CubeMX 4 步配置（VS Code + GCC + CMake）
1. `PC13` 设为 `GPIO_Output`；`PA0` → `GPIO_EXTI0`、`PA5` → `GPIO_EXTI5`、`PB8` → `GPIO_EXTI8`。
2. 左侧 `System Core -> GPIO`：把 `PA0`、`PA5`、`PB8` 全部设为 **`Falling edge trigger detection`** + **`Pull-up`**。
3. 左侧 `System Core -> NVIC`：保持默认 `Priority Group = 4 bits preemption`，勾选 **`EXTI line0 interrupt`**（`Preemption Priority = 0`）和 **`EXTI line[9:5] interrupts`**（`Preemption Priority = 2`），注意观察 **`PA5` 和 `PB8` 合并在同一行**，且 `Sub Priority` 灰显！
4. 重新生成 CMake 工程；如用 OLED 屏，在 VS Code「云端导模块」导入 `oled_debug` 即可（不导入也能 0 报错编译）。

#### `Core/Src/main.c` 保护区代码（纯 GCC / C11）
```c
/* USER CODE BEGIN Includes */
#if __has_include("oled_debug.h")
  #include "oled_debug.h"
#else
  #define OLED_Debug_Init()                 ((void)0)
  #define OLED_Debug_ShowString(r, c, s)    ((void)0)
  #define OLED_Debug_ShowSignedNum(r,c,n,l) ((void)0)
  #define OLED_Debug_Printf(r, c, ...)      ((void)0)
#endif
/* USER CODE END Includes */

/* USER CODE BEGIN PV */
volatile int32_t g_count = 0;               // 中断改、主循环读 -> 必加 volatile
volatile uint8_t g_dirty = 1U;              // 1 = 有新变化需要刷新显示
const char * volatile g_last_src = "INIT";  // 指针本身加 volatile，记录最近触发的中断源
/* USER CODE END PV */

/* USER CODE BEGIN 2 */
HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);
OLED_Debug_Init();
OLED_Debug_ShowString(0, 0, "EXTI+NVIC Demo");
OLED_Debug_ShowString(2, 0, "PA0:CLR PA5:+1 PB8:-1");
/* USER CODE END 2 */

/* USER CODE BEGIN WHILE */
while (1)
{
    if (g_dirty)
    {
        /* 临界区：短暂关中断快照多字节共享变量，防读取一半被高优先级中断改写 */
        __disable_irq();
        int32_t snap_cnt = g_count;
        const char *snap_src = g_last_src;
        g_dirty = 0U;
        __enable_irq();

        OLED_Debug_ShowString(4, 0, "Cnt:");
        OLED_Debug_ShowSignedNum(4, 4, snap_cnt, 4);
        OLED_Debug_Printf(6, 0, "Src:%-10s", snap_src);
    }
    /* USER CODE END WHILE */
    /* USER CODE BEGIN 3 */
}
/* USER CODE END 3 */

/* USER CODE BEGIN 4 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    /* 用只读 HAL_GetTick() 做 150ms 非阻塞消抖；严禁在中断里写 HAL_Delay()！ */
    uint32_t now = HAL_GetTick();
    static uint32_t last_pa0 = 0U, last_pa5 = 0U, last_pb8 = 0U;

    if (GPIO_Pin == GPIO_PIN_0)          // EXTI0_IRQn（独享 VIP，抢占优先级 0）
    {
        if (now - last_pa0 >= 150U)
        {
            last_pa0 = now;
            g_count = 0;
            g_last_src = "PA0(VIP)";
            g_dirty = 1U;
            HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
        }
    }
    else if (GPIO_Pin == GPIO_PIN_5)     // EXTI9_5_IRQn（拼车大巴，抢占优先级 2）
    {
        if (now - last_pa5 >= 150U)
        {
            last_pa5 = now;
            g_count++;
            g_last_src = "PA5(9_5)";
            g_dirty = 1U;
        }
    }
    else if (GPIO_Pin == GPIO_PIN_8)     // EXTI9_5_IRQn（与 PA5 同车共用优先级 2）
    {
        if (now - last_pb8 >= 150U)
        {
            last_pb8 = now;
            g_count--;
            g_last_src = "PB8(9_5)";
            g_dirty = 1U;
        }
    }
}
/* USER CODE END 4 */
```

