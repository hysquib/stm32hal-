# 05. 串口通信（USART）与 `printf` 重定向

> **学习平台**：STM32F103C8T6（蓝板）+ STM32CubeMX + Keil MDK  
> **状态**：核心原理 + 硬件寄存器 ↔ HAL 源码全链条已打通 ✅；CubeMX + Keil 实操代码模板已备好，待接 USB 转 TTL 模块上板验收

---

## 1. 硬件连线与异步 8N1 数据帧

### 1.1 3 根灵魂线（交叉相连 + 共地）
- **`TX`（发） ↔ `RX`（收）**：STM32 `USART1` 默认引脚为 **`PA9 (TX)`**、**`PA10 (RX)`**，接 USB 转 TTL 模块时必须交叉：
  - `PA9 (TX)` → 模块 `RXD`
  - `PA10 (RX)` → 模块 `TXD`
  - `GND` → 模块 `GND`（**必须共地**，统一 0V 参考点；若 ST-Link 已供电，模块 `3.3V/5V` 可不接以防电源冲突）
- **为什么叫“异步（Asynchronous）”？**  
  没有时钟线，双方提前约定好同一节拍——**波特率（Baud Rate）**，最常用 **`115200 bps`**（1 bit ≈ `8.68 µs`）。

### 1.2 经典 `8N1` 一帧（发 1 字节 = 传 10 bit）
1. **空闲态**：电线保持高电平 `1`（3.3V）。
2. **起始位（Start）**：拉低 `0` 持续 1 bit，提醒接收端开始计时。
3. **数据位（8 bit）**：**LSB 低位先发**（从 `D0` 发到 `D7`），无校验位（`N` = None）。
4. **停止位（Stop）**：拉高 `1` 持续 1 bit 收尾。
- 接收端在检测到起始位下降沿后，按波特率节拍在每个 bit 的**正中间**采样电平。

---

## 2. 发送方向：`HAL_UART_Transmit` 硬件寄存器 ↔ HAL 源码映射

### 2.1 硬件 4 大核心零件
- **`USART1->DR`（物理双抽屉）**：虽然只有一个寄存器地址，但**写 `DR`** 走发送抽屉 `TDR`，**读 `DR`** 走接收抽屉 `RDR`，因此支持**全双工**同时收发。
- **发送移位寄存器（接 `PA9`）**：自动把 `TDR` 里的字节吸走，加上起始位/停止位，按 `USART1->BRR` 波特率节拍逐 bit 推出。
- **`USART1->SR` 的 `TXE` 位**：`TDR` 抽屉空了硬件自动置 `1`；CPU 写 `DR` 自动清 `0`。
- **`USART1->SR` 的 `TC` 位**：`TDR` 空 **且** 移位寄存器把最后一位停止位也彻底推出后，硬件才置 `1`。

### 2.2 源码 ↔ 硬件执行流程
```c
// HAL_UART_Transmit(&huart1, pData, Size, Timeout) 核心逻辑：
while (huart->TxXferCount > 0U)
{
    // 1. 等硬件 SR.TXE == 1（TDR 空了立刻塞下一个字节，实现字节间无缝衔接）
    UART_WaitOnFlagUntilTimeout(huart, UART_FLAG_TXE, RESET, tickstart, Timeout);
    // 2. 写 USART1->DR（即 TDR），硬件自动清 TXE 并移位发送
    huart->Instance->DR = (*pData++ & 0xFF);
    huart->TxXferCount--;
}
// 3. 全部塞完后，等硬件 SR.TC == 1（确认最后 1 bit 彻底离开 PA9，防止截断）
UART_WaitOnFlagUntilTimeout(huart, UART_FLAG_TC, RESET, tickstart, Timeout);
```

### 2.3 `printf` 重定向（劫持 `fputc`）
- `printf` 负责格式化拼接字符串，每拼好一个字符就交给底层 `fputc()` 投递。
- 重写 `fputc` 调用 `HAL_UART_Transmit`，即可把 `printf` 重定向到 `USART1`。
- ⚠️ **Keil 必避深坑**：必须在魔术棒（Options for Target）→ `Target` 页勾选 **`Use MicroLIB`**，否则标准 C 库会触发半主机模式（Semihosting）导致程序卡死！

---

## 3. 接收方向：`HAL_UART_Receive_IT` 硬件寄存器 ↔ HAL 源码映射

### 3.1 硬件 4 大核心零件（门铃机制）
- **接收移位寄存器（接 `PA10`）**：把串行波形拼成 1 字节，倒进 `USART1->DR`（接收抽屉 `RDR`）。
- **`USART1->SR` 的 `RXNE` 位**：`DR` 一进货硬件自动置 `1`；CPU 读走 `DR` 硬件自动清 `0`。
- **`USART1->CR1` 的 `RXNEIE` 位**：接收非空中断总开关（门铃开关）。

### 3.2 源码 ↔ 硬件 5 步全流程
1. **`main()` 中调用 `HAL_UART_Receive_IT(&huart1, &rxByte, 1)`**：
   - 记录缓冲区地址 `&rxByte` 和倒计时 `RxXferCount = 1`；
   - 执行 `__HAL_UART_ENABLE_IT(huart, UART_IT_RXNE)` → 把 **`USART1->CR1` 的 `RXNEIE` 置 `1`**（打开门铃），随后立刻返回。
2. **电脑发来 1 字节**：硬件自动收齐 → 倒进 `DR` → 拉高 `SR.RXNE = 1` → 触发 NVIC。
3. **进入 `USART1_IRQHandler()`** → 调用 `HAL_UART_IRQHandler(&huart1)` → `UART_Receive_IT(huart)`。
4. **HAL 源码读 `DR` + 关门铃 + 调回调**：
   - `*huart->pRxBuffPtr = (uint8_t)(huart->Instance->DR & 0xFF);`（读走字节，硬件自动清 `RXNE`）；
   - `--huart->RxXferCount == 0` 时，执行 **`__HAL_UART_DISABLE_IT(huart, UART_IT_RXNE)`**（将 `CR1.RXNEIE` 清 `0` 关掉门铃，防止溢出踩内存！）；
   - 调用 `__weak` 回调 `HAL_UART_RxCpltCallback(huart)`。
5. **在 `HAL_UART_RxCpltCallback` 中**：
   - **快进快出**：只做开关灯 + 置 `volatile uint8_t rxFlag = 1`，**严禁在中断里直接 `printf` 或 `HAL_Delay()`**；
   - **灵魂最后一行**：必须再次调用 `HAL_UART_Receive_IT(&huart1, &rxByte, 1)`，把 `CR1.RXNEIE` 重新置 `1`（门铃重新上膛），否则只能收到第 1 个字符！

---

## 4. CubeMX + Keil 实操清单与 `main.c` 代码模板

### 4.1 配置要点
1. **SYS**：`Debug` → `Serial Wire`；**RCC**：`HSE` → `72 MHz`；**GPIO**：`PC13` → `GPIO_Output`。
2. **Connectivity → USART1**：`Mode` → `Asynchronous`（`115200`, `8 Bits`, `None`, `1 Stop Bit`）；`NVIC Settings` → **勾选 `USART1 global interrupt`**。
3. **Keil**：魔术棒 → `Target` → **勾选 `Use MicroLIB`**。

### 4.2 `Core/Src/main.c` 保护区代码
```c
/* USER CODE BEGIN Includes */
#include <stdio.h>
/* USER CODE END Includes */

/* USER CODE BEGIN PV */
uint8_t rxByte = 0;
volatile uint8_t rxFlag = 0;
/* USER CODE END PV */

/* USER CODE BEGIN 2 */
HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET); // PC13 默认灭
printf("Hajimi STM32 USART1 Ready! Send '1'(ON) or '0'(OFF)\r\n");
HAL_UART_Receive_IT(&huart1, &rxByte, 1);            // 第 1 次打开接收中断门铃
/* USER CODE END 2 */

/* USER CODE BEGIN WHILE */
while (1)
{
    if (rxFlag == 1)
    {
        rxFlag = 0;
        if (rxByte == '1') {
            printf("CMD='1' -> PC13 LED ON!\r\n");
        } else if (rxByte == '0') {
            printf("CMD='0' -> PC13 LED OFF!\r\n");
        } else {
            printf("Unknown CMD: '%c' (0x%02X)\r\n", rxByte, rxByte);
        }
    }
    /* USER CODE END WHILE */
    /* USER CODE BEGIN 3 */
}
/* USER CODE END 3 */

/* USER CODE BEGIN 4 */
int fputc(int ch, FILE *f)
{
    HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
    return ch;
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        if (rxByte == '1') {
            HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET); // 低电平亮
        } else if (rxByte == '0') {
            HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);   // 高电平灭
        }
        rxFlag = 1;
        HAL_UART_Receive_IT(&huart1, &rxByte, 1); // 重新打开 CR1.RXNEIE 门铃！
    }
}
/* USER CODE END 4 */
```

---

## 5. 🧰 HAL 串口高频函数百宝箱

| 函数 | 模式 | 一句话用法 |
| :--- | :--- | :--- |
| `HAL_UART_Transmit(&huart1, buf, len, timeout)` | 轮询发送 | 阻塞等到发完或超时，`printf` 重定向最常用 |
| `HAL_UART_Transmit_IT(&huart1, buf, len)` | 中断发送 | 非阻塞，全发完触发 `HAL_UART_TxCpltCallback` |
| `HAL_UART_Transmit_DMA(&huart1, buf, len)` | DMA 发送 | 大批量高速发送零打扰 CPU |
| `HAL_UART_Receive(&huart1, buf, len, timeout)` | 轮询接收 | 阻塞死等，主循环少用 |
| `HAL_UART_Receive_IT(&huart1, &rxByte, 1)` | 中断接收 | 收到指定字节触发 `HAL_UART_RxCpltCallback`，**回调末尾必重调** |
| `HAL_UARTEx_ReceiveToIdle_DMA(&huart1, buf, maxLen)` | 空闲中断+DMA | 不定长字符串接收神器，线路空闲自动触发回调 |
