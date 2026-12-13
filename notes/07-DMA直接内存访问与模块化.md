# 07. DMA 直接内存访问与 VS Code 云端模块化开发

> **核心定位**：把「高频、大批量、机械重复搬运数据」的脏活累活全部外包给硬件搬运管家 **DMA1**，让 Cortex-M3 CPU 彻底腾出手来专心跑 PID 控制、状态机与业务逻辑。

---

## 1. 一句话生活类比：大厨（CPU）与搬运管家（DMA）

- **没有 DMA（轮询 / 逐字节中断）**：CPU 是餐厅大厨，每来 1 个串口字节就得关火、放下锅铲、跑去门口搬 1 字节进 SRAM 再回来炒菜；一帧 64 字节要被打断 **64 次**，主循环卡顿。
- **开启 DMA（Direct Memory Access）**：CPU 只需提前签一张**搬运工单**；之后外设每准备好 1 个数据，直接硬件触发 `DMA Request`，DMA 走芯片内部 **AHB 高速通道**把数据直接从外设寄存器搬进 SRAM 数组，**全程 CPU 零打扰**；整批搬完（或串口空闲）才敲一次门通知 CPU！

---

## 2. DMA 最经典的 4 大实战场景

| 实战场景 | 典型组合 | 核心收益 |
| :--- | :--- | :--- |
| **1. 串口不定长数据包收发** 🏆 | `USART + DMA + 空闲中断 IDLE` | 一次收完任意长度指令（如 `"KP=12.5,KD=3.2\n"`）只打断 CPU 1 次；`Transmit_DMA` 非阻塞发送不卡主循环 |
| **2. 多路 ADC 后台持续采样** | `ADC1 + DMA (Circular)` | 开机启动 1 次，DMA 24 小时后台自动覆盖刷新 `adc_buf[]`，主循环直接读数组就是最新电压 |
| **3. 屏幕刷帧 / 幻彩灯带** | `SPI / I2C / TIM + DMA` | 后台高速搬运显存或 PWM 占空比序列，刷屏不卡控制算法 |
| **4. 高速上报上位机波形** | `USART_TX + DMA` | 毫秒级高频发送 PID 调试波形（如 VOFA+）不拖慢控制周期 |

---

## 3. 给 DMA 管家签「搬运工单」的 5 个硬件要素（STM32F103C8T6）

STM32F103C8T6 内部只有 **1 个独立控制器 `DMA1`**，共 **7 条通道（`Channel 1 ~ 7`）**。配置 HAL 库本质上是在填写 5 个底层要素：

1. **方向与起终点（`CPAR` / `CMAR`）**：
   - 外设到内存（`P2M`）：如 `USART1->DR` → `rxBuf[]`、`ADC1->DR` → `adcBuf[]`
   - 内存到外设（`M2P`）：如 `txBuf[]` → `USART1->DR`
   - 内存到内存（`M2M`）：高速数组拷贝（只能在 CubeMX 的 `System Core → DMA` 里添加）
2. **地址自增（`PINC` / `MINC`）**：
   - 外设数据寄存器永远只有 1 个固定地址 → **`PINC = Disable`**；
   - 内存数组是连续一排格子 → **`MINC = Enable`（每搬 1 次自动指向下一格）**。
3. **数据宽度（`PSIZE` / `MSIZE`）**：
   - `USART` 为 8 位 → **`Byte`**；
   - `ADC1` 为 12 位结果 → **`Half Word`（16 位 `uint16_t`）**。
4. **倒计时计数器（`CNDTR`）**：
   - 每搬 1 次硬件自动 `-1`；搬到一半置位 **`HT`（Half Transfer 半满）**，减到 `0` 置位 **`TC`（Transfer Complete 全满）**。
5. **工作模式（`Normal` vs `Circular`）**：
   - **`Normal`（单次模式）**：`CNDTR` 归 `0` 自动停手，下次需重新启动（适合串口收发）。
   - **`Circular`（循环模式）**：`CNDTR` 归 `0` 瞬间自动重载回初值、内存指针回卷到 `[0]` 覆盖写入（适合 ADC 连续采样）。

---

## 4. 打破砂锅问到底：2 个核心底层机制

### Q1：DMA 通道为什么在 CubeMX 的 `USART1 → DMA Settings` 里面配？
- **硬件真相**：`DMA1` 是芯片里独立的公共外设，并不在 USART 内部；但 STM32F103 各外设的 DMA 请求线是**出厂物理焊死在固定通道上**的：
  - `ADC1` ↔ `DMA1_Channel1`
  - `USART1_TX` ↔ `DMA1_Channel4`
  - `USART1_RX` ↔ `DMA1_Channel5`
  - `USART2_RX` ↔ `DMA1_Channel6`、`USART2_TX` ↔ `DMA1_Channel7`
- **CubeMX 放在外设选项卡里的两大原因**：
  1. **防呆锁通道**：点 Add → `USART1_RX` 时自动锁定 `DMA1_Channel5`，无需翻手册查表（同时会自动同步到左侧 `System Core → DMA` 总表）。
  2. **自动牵红线（`__HAL_LINKDMA`）**：在 `HAL_UART_MspInit()` 中自动生成 `__HAL_LINKDMA(uartHandle, hdmarx, hdma_usart1_rx)`，让 `huart1.hdmarx` 与 DMA 句柄双向绑定。

### Q2：串口不定长收发 `HAL_UARTEx_ReceiveToIdle_DMA()` 原理与必避大坑
1. **为什么普通 `HAL_UART_Receive_DMA` 收不了不定长？** 它必须等 `CNDTR` 倒数到 `0`（收满整个数组）才会触发 `TC` 中断，短指令会一直卡住不通知 CPU。
2. **空闲中断（`IDLE`）怎么破局？** 当 RX 引脚收到一串字节后，线路恢复空闲超过 **1 个字节传输时间**（115200bps 下约 `87 μs`），硬件自动置位 `USART1->SR.IDLE` 触发中断（⚠️ **CubeMX 必须勾选 `USART1 global interrupt`**）。
3. **HAL 库自动算长度**：进入 `HAL_UARTEx_RxEventCallback(huart, Size)` 时，参数 `Size` 已经由底层用 **`总长度 - __HAL_DMA_GET_COUNTER(huart->hdmarx)`** 自动算好。
4. **三大避坑铁律**：
   - **关闭半满中断 `HT`**：`ReceiveToIdle_DMA` 默认在搬到 50% 时也会触发回调，启动后必须加一行 `__HAL_DMA_DISABLE_IT(huart->hdmarx, DMA_IT_HT);` 防止长包被拦腰截断。
   - **DMA 缓冲区严禁放栈上（局部变量）**：必须用 `static` 或全局变量，否则函数返回后栈被回收，DMA 后台搬运直接变乱码。
   - **ADC 循环缓冲建议加 `volatile`**：`static volatile uint16_t s_adc_buf[...]`，防止 `-O2` 优化下编译器缓存旧值而不重新读 SRAM。

---

## 5. HAL 库 DMA 高频函数百宝箱

| 场景 | HAL 函数 / 宏 | 作用说明 |
| :--- | :--- | :--- |
| **串口不定长接收** | `HAL_UARTEx_ReceiveToIdle_DMA(&huart1, buf, len)` | 启动 DMA 搬运 + 空闲中断检测（最常用！） |
| **关闭半满中断** | `__HAL_DMA_DISABLE_IT(huart->hdmarx, DMA_IT_HT)` | 防止收到一半触发 `RxEventCallback` |
| **串口接收回调** | `void HAL_UARTEx_RxEventCallback(huart, Size)` | 空闲或满缓冲时自动进入，`Size` 为实收字节数 |
| **串口非阻塞发送** | `HAL_UART_Transmit_DMA(&huart1, buf, len)` | 交给 DMA 后台发送，立刻返回不阻塞主循环 |
| **读取剩余计数** | `__HAL_DMA_GET_COUNTER(hdma)` | 读取硬件 `CNDTR` 寄存器当前剩余未搬运数量 |
| **ADC 循环采集** | `HAL_ADC_Start_DMA(&hadc1, (uint32_t *)buf, n)` | 启动 ADC 多通道连续采样 + DMA 循环覆盖写入 |
| **ADC 上电自校准** | `HAL_ADCEx_Calibration_Start(&hadc1)` | F103 启动 ADC 前必调，提高采样精度 |

---

## 6. VS Code + 云端模块化开发工作流（`STM32_Modules`）

利用 CubeMX **绝不覆盖根目录 `CMakeLists.txt`** 的特性，已建立跨工程可复用的云端积木库 `hysquib/stm32halgit/STM32_Modules/`：

### 标准化模块结构
```text
hysquib/stm32halgit/STM32_Modules/
└── <模块名>/
    ├── <模块名>.h     # 顶部写好 CubeMX 配置 + 可直接复制到 main.c 的使用示例
    ├── <模块名>.c     # 纯 GCC / C11 / UTF-8 实现（零 Keil 依赖）
    └── module.txt     # 一行简明中文介绍（供 VS Code「云端导模块」列表展示）
```

### 云端协作闭环
1. **云端写模块**：在云端对话中按上述三文件规范写入 `hysquib/stm32halgit/STM32_Modules/<模块名>/` 并提交推送。
2. **本地一键装入**：回到 VS Code 点击 **「云端导模块」**，勾选所需模块（如 `uart_dma`、`adc_dma`）即可直接装进当前板子工程并参与 CMake 编译！
3. **当前已入库 15 个模块**：`uart_dma`、`adc_dma`、`uart_rx`、`uart_printf`、`ringbuf`、`motor`、`pid`、`encoder`、`servo`、`hcsr04`、`oled_i2c`、`filter`、`key`、`delay_us`、`soft_timer`。
