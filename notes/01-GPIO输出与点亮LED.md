# 01. GPIO 输出与点亮第一颗 LED（PC13）

> 本节结合 STM32F103C8T6 最小系统板（板载 LED 接 `PC13`），掌握 HAL 库 GPIO 输出的核心原理、推挽 vs 开漏区别，以及 CubeMX + VS Code（CMake + GCC）的实战流程。

---

## 1. 板载 LED 为什么是低电平点亮？

STM32F103C8T6 最小系统板的板载 LED 采用**灌电流（低电平有效）**接法：
- **LED 正极（阳极）** → 限流电阻 → **3.3V 电源**
- **LED 负极（阴极）** → **PC13 引脚**

因此：
- 当 `PC13` 输出 **低电平（0V，`GPIO_PIN_RESET`）**：两端产生 3.3V 压差，电流导通 → **LED 点亮**
- 当 `PC13` 输出 **高电平（3.3V，`GPIO_PIN_SET`）或高阻态**：无电流回路 → **LED 熄灭**

---

## 2. 推挽输出（Push-Pull）vs 开漏输出（Open-Drain）

| 模式 | HAL 宏定义 | 内部结构与电气特性 | 常见应用场景 |
| :--- | :--- | :--- | :--- |
| **推挽输出** | `GPIO_MODE_OUTPUT_PP` | 同时拥有 P-MOS 和 N-MOS，能主动输出 **高电平（3.3V）** 和 **低电平（0V）**，驱动能力强 | **CubeMX 默认模式**，驱动 LED、蜂鸣器、普通数字信号输出 |
| **开漏输出** | `GPIO_MODE_OUTPUT_OD` | 只有 N-MOS：输出 0 时拉低到 GND；输出 1 时呈**高阻态（Hi-Z）**，必须靠外部上拉电阻拉高 | **I2C 总线**（支持“线与”）、电平转换（配合 5V 容忍引脚驱动 5V 器件） |

> 💡 **小贴士**：对于阳极接 3.3V 的 PC13 板载 LED，**推挽和开漏都能正常控制亮灭**；但平时常规输出首选 **推挽输出（PP）**。

> ⚠️ **STM32F103C8T6 `PC13` 硬件注意事项**：
> 根据官方 Datasheet，PC13~PC15 位于备份电源域，驱动能力较弱（最大灌电流仅 **3 mA**，翻转速度建议 ≤ 2 MHz），适合点亮板载小 LED，不要直接驱动大电流负载。

---

## 3. HAL 库 GPIO 输出常用 API

```c
// 1. 直接设置引脚高/低电平
HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET); // 拉低，PC13 LED 亮
HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);   // 拉高，PC13 LED 灭

// 2. 翻转引脚电平（做闪烁灯最方便！）
HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);

// 3. 毫秒级阻塞延时（基于 SysTick，1ms 节拍）
HAL_Delay(500); // 延时 500ms
```

---

## 4. STM32CubeMX + VS Code (CMake) 实战：让 PC13 每 0.5 秒闪烁一次

### CubeMX 配置步骤
1. **防变砖必做**：`System Core -> SYS -> Debug` 选择 **`Serial Wire`**。
2. **配置引脚**：在芯片图上左键点击 **`PC13`** → 选择 **`GPIO_Output`**（默认推挽输出）。
3. **生成 CMake 工程**：`Project Manager -> Toolchain / IDE` 选择 **`CMake`**，勾选 `Generate peripheral initialization as a pair of '.c/.h' files per peripheral`（可选，代码更清爽），点击 `GENERATE CODE`，然后用 **VS Code** 打开并用 `cmake --preset Debug && cmake --build --preset Debug` 编译、`OpenOCD` 烧录。

### VS Code 核心代码（写在 `Core/Src/main.c` 的 `while (1)` 中）
```c
  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13); // 翻转 PC13 电平
    HAL_Delay(500);                         // 延时 500ms
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
```

---

## 5. 问答复盘记录
- **Q1**：CubeMX 代码写在 `USER CODE BEGIN/END` 之外会怎样？
  - **A**：重新生成代码时会被清空覆盖。
- **Q2**：不开启 `SYS -> Debug -> Serial Wire` 会怎样？
  - **A**：烧录一次后 PA13/PA14 调试口失效，下次 ST-Link 无法连接（按住 Reset 点下载再松手可救回）。
- **Q3**：PC13 点亮 LED 应该用 `RESET` 还是 `SET`？推挽和开漏的区别是什么？
  - **A**：用 `GPIO_PIN_RESET`（低电平）点亮；推挽有高低电平驱动能力，开漏只有低电平和高阻态。

---

## 6. 补充细节：`HAL_GPIO_TogglePin` 底层机制
- `HAL_GPIO_TogglePin(GPIOx, GPIO_Pin)` 只对**输出模式**引脚有效，底层通过读取 `ODR`（输出数据寄存器）并写 `BSRR` 实现原子翻转。
- 支持一次同时翻转同一端口的多个引脚：
  ```c
  HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13 | GPIO_PIN_14);
  ```
