# 00. 芯片基础与 HAL 库架构

> 本篇为入门总览笔记，帮助建立 STM32CubeMX + HAL 库的整体认知框架。

---

## 1. 什么是 HAL 库？

**HAL（Hardware Abstraction Layer，硬件抽象层）** 是 ST 官方主推的嵌入式软件库（配合 STM32CubeMX 图形化配置工具使用）。

| 开发方式 | 特点 | 适合场景 |
| :--- | :--- | :--- |
| **寄存器开发** | 直接读写芯片内存地址，效率最高，但代码晦涩、换芯片几乎要重写 | 底层驱动极限优化、理解硬件原理 |
| **标准外设库（SPL）** | ST 早期库，已停止更新，仅支持 F1/F4 等老系列 | 维护老旧项目 |
| **HAL 库（当前主流）** | 高度封装、跨系列可移植性强、CubeMX 一键生成初始化代码 | **现代 STM32 开发首选、快速上手与工程落地** |
| **LL 库（Low-Layer）** | 轻量级寄存器封装，常与 HAL 混用 | 对时序或代码体积有极高要求的模块 |

---

## 2. HAL 库的三种外设工作模式

几乎所有带数据传输的外设（UART、ADC、SPI、I2C、TIM 等）在 HAL 库中都提供三套统一命名的 API：

1. **轮询模式（Polling，阻塞式）**
   - 函数名无后缀，例如：`HAL_UART_Transmit(&huart1, data, len, timeout)`
   - 特点：CPU 原地死等操作完成或超时，简单直观，适合初学者调试，但会阻塞其他任务。
2. **中断模式（Interrupt，非阻塞）**
   - 函数名带 `_IT` 后缀，例如：`HAL_UART_Transmit_IT(&huart1, data, len)`
   - 特点：启动后 CPU 立刻继续执行主循环，硬件完成时触发中断，并自动调用对应的 **回调函数（Callback）**（如 `HAL_UART_TxCpltCallback`）。
3. **DMA 模式（Direct Memory Access，非阻塞）**
   - 函数名带 `_DMA` 后缀，例如：`HAL_UART_Transmit_DMA(&huart1, data, len)`
   - 特点：由 DMA 硬件直接在内存和外设间搬运数据，全程几乎不占用 CPU，传输完成后再触发回调。

---

## 3. STM32CubeMX 生成工程的黄金法则

1. **代码必须写在保护注释之间**
   CubeMX 重新生成代码时，会覆盖保护区之外的所有修改！务必把自己的代码写在：
   ```c
   /* USER CODE BEGIN xxx */
   // 你的代码写在这里，重新生成工程时不会被覆盖！
   /* USER CODE END xxx */
   ```
2. **新手防“变砖”必做设置：开启 Debug SWD**
   在 CubeMX 的 `System Core -> SYS -> Debug` 中，**务必选择 `Serial Wire`**！
   如果不选，PA13/PA14 会被当成普通 GPIO 复用，导致下一次 ST-Link/DAP-Link 无法下载程序（此时需按住 Reset 或拉高 BOOT0 才能救回）。
3. **句柄（Handle）概念**
   HAL 库采用面向对象思想：每个外设实例都有一个结构体句柄，例如 `huart1`、`htim2`、`hadc1`，调用 API 时把句柄地址（如 `&huart1`）传进去即可。

---

## 4. `main()` 函数的标准启动流程

CubeMX 生成的 `main()` 通常遵循以下固定顺序：

```c
int main(void)
{
  HAL_Init();                // 1. 复位外设、初始化 Flash 接口与 1ms SysTick 滴答定时器
  SystemClock_Config();      // 2. 配置系统时钟（STM32F103 通常为 72 MHz）

  MX_GPIO_Init();            // 3. 初始化各外设（GPIO、UART、TIM 等）
  // ...

  while (1)
  {
    // 4. 主循环（嵌入式程序永不退出）
  }
}
```
