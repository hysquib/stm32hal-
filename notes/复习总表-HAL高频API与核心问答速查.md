# 复习总表：STM32F103 HAL 库核心速查与自测（00 ~ 04 课）

> 专为快速复习打造的「一页纸精华版」，涵盖前 5 关全部高频 API、避坑铁律与自测问答。

---

## 1. HAL 库高频 API 速查表

| 所属模块 | 函数 / 宏 | 一句话作用 | 常见注意事项 |
| :--- | :--- | :--- | :--- |
| **GPIO 输出** | `HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET)` | 设置引脚高/低电平 | 板载 `PC13` LED **低电平点亮** |
| **GPIO 输出** | `HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13)` | 翻转输出引脚电平 | 仅对输出模式有效；支持 `\|` 合并多引脚 |
| **GPIO 输入** | `HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0)` | 读取引脚当前电平 | 按键接 GND 时配 **上拉输入（Pull-up）** |
| **系统/时钟** | `HAL_Delay(ms)` | 毫秒级阻塞延时 | ⚠️ **严禁在中断回调函数中调用！** |
| **系统/时钟** | `HAL_GetTick()` | 获取开机至今的毫秒数 | 写非阻塞定时：`HAL_GetTick() - last >= 500` |
| **系统/时钟** | `HAL_RCC_GetSysClockFreq()` | 查询当前系统时钟（Hz） | 满血配置返回 `72000000` |
| **外部中断** | `HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)` | 外部中断回调函数（重写） | 需在 CubeMX 勾选 **NVIC**；只写定义不手调 |
| **定时器中断** | `HAL_TIM_Base_Start_IT(&htim2)` | 启动定时器并开启溢出中断 | `Init` 不会启动，必须手写 `Start_IT` |
| **定时器中断** | `HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)` | 定时溢出回调函数（重写） | 必须判断 `if (htim->Instance == TIM2)` |
| **PWM 输出** | `HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1)` | 启动指定通道 PWM 输出 | 硬件自动翻转引脚，不占 CPU |
| **PWM 输出** | `__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, ccr)` | 运行时动态修改 `CCR` 占空比 | 占空比 = `CCR / (ARR + 1)` |

---

## 2. 新手十大避坑铁律（考前/写代码前必看）

1. **保护注释**：所有手写代码必须放在 `/* USER CODE BEGIN ... */` 和 `/* USER CODE END ... */` 之间，否则 CubeMX 重新生成会清空。
2. **防变砖**：CubeMX 的 `SYS -> Debug` 永远选 **`Serial Wire`**。
3. **PC13 限制**：`PC13` 最大灌电流仅 **3 mA**，且不支持硬件定时器 PWM 输出。
4. **72MHz 黄金时钟**：`RCC -> HSE (Crystal)` → `PLL ×9` → `HCLK = 72MHz`、`APB1 = 36MHz (÷2)`、`APB2 = 72MHz`。
5. **APB1 定时器 ×2 规则**：虽然 APB1 = 36MHz，但只要 APB1 分频 ≠ 1，喂给 TIM2/3/4 的时钟自动 ×2 = **72MHz**。
6. **中断防死锁**：中断回调必须快进快出，**绝对不能放 `HAL_Delay()` 或 `while` 死等**。
7. **NVIC 开关**：配完 EXTI 或 TIM 中断，务必去 `NVIC` 页面打勾启用中断通道！
8. **16 位定时器减 1**：`PSC` 和 `ARR` 实际值都要 `+1`，且最大值均不能超过 **65535**。
9. **无符号减法防溢出**：非阻塞定时写 `HAL_GetTick() - last >= T`，绝不写 `HAL_GetTick() >= last + T`。
10. **中断共享变量加 `volatile`**：在中断里修改、在 `while(1)` 里读取的全局变量，记得加 `volatile` 防编译器优化。

---

## 3. 灵魂自测 6 问（点击展开核对答案）

<details>
<summary><b>Q1：推挽输出（PP）和开漏输出（OD）的本质区别是什么？</b></summary>

- **推挽（PP）**：有 P-MOS + N-MOS，能主动输出高电平（3.3V）和低电平（0V），驱动能力强，CubeMX 默认模式。
- **开漏（OD）**：只有 N-MOS，输出 0 拉低到 GND，输出 1 呈**高阻态（Hi-Z）**，需外部上拉电阻才能得到高电平（常用于 I2C 总线）。
</details>

<details>
<summary><b>Q2：为什么 72MHz 下 TIM2 配 1 秒定时要填 PSC=7199、ARR=9999？</b></summary>

- 公式：$T = \frac{(PSC+1)(ARR+1)}{72\text{MHz}} = \frac{7200 \times 10000}{72,000,000} = 1\text{ s}$。
- 因为硬件从 0 开始数所以都要减 1；且 TIM2 是 16 位寄存器（上限 65535），必须拆成 PSC 和 ARR 配合。
</details>

<details>
<summary><b>Q3：用内部 HSI (8MHz) 进 PLL 倍频 ×9，SYSCLK 是多少？</b></summary>

- **36 MHz**！因为 F103 的 HSI 进入 PLL 前必须先固定 ÷2 变成 4MHz，$4 \times 9 = 36\text{ MHz}$。
</details>

<details>
<summary><b>Q4：为什么 HAL 库函数要传 `&htim2`（地址）而不是 `htim2`？</b></summary>

- ① 函数内部要修改句柄原件的运行状态（`State` 等）；② 传 4 字节指针省内存速度快；③ 一套函数通过不同句柄地址复用所有定时器。
</details>

<details>
<summary><b>Q5：什么是回调函数（Callback）？我需要自己调用它吗？</b></summary>

- 不需要自己调用！它就像“点外卖留手机号”，你提前把处理逻辑写在 `__weak` 回调函数里，事件（按键/定时溢出）发生时 HAL 中断系统会自动“回拨”执行它。
</details>

<details>
<summary><b>Q6：用一句话说清 PWM 里 CNT、ARR、CCR 的关系？</b></summary>

- `CNT` 不断从 `0` 递增到 `ARR` 再归零重来（`ARR` 决定周期/频率）；`CCR` 是触发阈值，`CNT < CCR` 输出高电平，达到 `CCR` 翻转成低电平，因此 `CCR` 决定了高电平占比（占空比）。
</details>
