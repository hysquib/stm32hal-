# STM32F103C8T6 HAL 库学习笔记

本仓库记录从零开始学习 **STM32F103C8T6**（ARM Cortex-M3）与 **ST 官方 HAL 库** 的问答式学习笔记、核心知识点总结与常用代码模板。

- **开发环境**：VS Code + STM32CubeMX 6.12.1 + `arm-none-eabi-gcc 14.2.1`（`newlib-nano` / C11）+ CMake + Ninja + OpenOCD（工程与云端模块仓库：`hysquib/stm32halgit`，模块目录 `STM32_Modules/`）
- **硬件平台**：STM32F103C8T6 最小系统板 + ST-Link V2 调试器
- **新对话快速接力（Skill）**：[哈基米_init.md](./哈基米_init.md)（新开对话让 AI 读取此文件即可无缝延续 Galgame 问答风格、云端模块规范与当前进度）
- **科普视频生成（Skill）**：[哈基米视频_init.md](./哈基米视频_init.md)（遇到抽象概念时，直接在云端对话读取此文件即可现做现播 1080p 科普动画视频）
- **初学者科普动画合集**：[videos/README.md](./videos/README.md)（EP00 ~ EP09 全套 13 部 1080p Y2K 像素风哈基米深度精讲 + 2 部独立实战专题视频，可直接下载分享！）
- **一页纸复习总表**：[复习总表-HAL高频API与核心问答速查.md](./notes/复习总表-HAL高频API与核心问答速查.md)（含 00~04 课全部高频 API、十大避坑铁律与折叠自测题）
- **江科大 `10-1` 前查漏补缺清单**：[江科大STM32教程-10-1前查漏补缺清单.md](./notes/江科大STM32教程-10-1前查漏补缺清单.md)（对照江科大 `1-1 ~ 9-6` 全 30 集，含 10 项待解决攻坚清单）
- **考场离线代码手册（HTML v3）**：[STM32_HAL_离线考核速查代码手册.html](./STM32_HAL_离线考核速查代码手册.html)（**100% 离线零外链**，已全覆盖江科大 `1-1 ~ 9-6` / `10-1` 前全部内容：5 色 `main.c` 分块 + 免 CubeMX `oled_debug` + ETR / IC / PWMI / 编码器 / HEX & 文本数据包状态机 / 多通道 ADC / DMA M2M / BOOT0 ISP）
- **全套离线可视化网页文档站**：[html_docs/index.html](./html_docs/index.html)（将仓库全部 17 篇 Markdown 笔记/题库 + 考场代码手册统一打包为 18 个可互相跳转的离线 HTML 网页！）

---

## 1. STM32F103C8T6 核心参数速查

| 参数项 | 规格说明 |
| :--- | :--- |
| **内核** | 32 位 ARM Cortex-M3，最高主频 **72 MHz** |
| **存储** | **64 KB Flash**（程序存储）、**20 KB SRAM**（运行内存） |
| **供电电压** | 2.0 V ~ 3.6 V（典型值 **3.3 V**；部分数字 IO 支持 5V 容忍，标注 `FT`，模拟引脚不耐 5V） |
| **GPIO** | LQFP48 封装，共 **37 个** 通用 IO（PA0~PA15, PB0~PB15, PC13~PC15 等） |
| **定时器** | 1 个高级定时器（TIM1）+ 3 个通用定时器（TIM2/3/4）+ SysTick + 2 个看门狗（IWDG/WWDG） |
| **通信接口** | 3 × USART、2 × SPI、2 × I2C、1 × CAN、1 × USB 2.0 Full Speed |
| **ADC** | 2 × 12 位 ADC（共 10 个外部通道：PA0~PA7, PB0~PB1） |
| **DMA** | 1 个 DMA 控制器（DMA1，共 **7 个通道**） |
| **调试接口** | SWD（PA13 `SWDIO` / PA14 `SWCLK`）与 JTAG |

---

## 2. 学习路线图与进度

- [x] **00. 环境搭建与认知**：CubeMX + IDE 环境配置、[芯片基础与 HAL 库架构](./notes/00-芯片基础与HAL库架构.md)
- [x] **01. GPIO 输出与输入**：[GPIO 输出与点亮 LED（PC13）](./notes/01-GPIO输出与点亮LED.md)、[GPIO 输入与按键消抖](./notes/01b-GPIO输入与按键消抖.md)
- [x] **02. 时钟树（RCC）与滴答定时器**：[时钟树 RCC 与 SysTick](./notes/02-时钟树RCC与SysTick.md)
- [x] **03. 外部中断（EXTI）与 NVIC**：[外部中断 EXTI 与 NVIC](./notes/03-外部中断EXTI与NVIC.md)
- [x] **04. 定时器（TIM）基础与 PWM**：[定时器 TIM 与 PWM 呼吸灯](./notes/04-定时器TIM与PWM.md)（已蓝板实操验收 PWM 呼吸灯 + 直流电机调速 ✅）
- [x] **05. 串口通信（USART）**：[串口通信 USART 与 printf 重定向](./notes/05-串口通信USART与printf重定向.md)（已蓝板实操验收 GCC `_write()` 重定向、浮点打印与串口中断控灯 ✅）
- [x] **06. 模数转换（ADC）与寻路小车实战**：[ADC 与 DAC 原理预习](./notes/06-ADC与DAC原理预习.md)（已实车验收 8 路多路复用器 + ADC1 + TB6612 + PD 蓝牙寻路小车 ✅）
- [x] **07. DMA 直接内存访问与模块化开发**：[DMA 直接内存访问与模块化](./notes/07-DMA直接内存访问与模块化.md)（DMA 原理、`ReceiveToIdle_DMA` 空闲中断机制、VS Code「云端导模块」15 模块积木库已就绪 ✅；待蓝板实操验收）
- [ ] **08. I2C 与 SPI 总线**：驱动 OLED 屏幕（SSD1306）、EEPROM 或外部 Flash
- [ ] **09. 综合小项目实战**：结合多个外设完成完整应用

---

## 3. 阶段实战项目题库

- [ ] **项目 01**：[多模式状态指示灯（非阻塞状态机）](./projects/01-多模式状态指示灯.md) — `GPIO + RCC 72MHz + SysTick + EXTI`
- [ ] **项目 02**：[非阻塞按键识别器（短按 / 长按 / 双击）](./projects/02-非阻塞按键识别器.md) — `TIM 10ms 定时中断 + 按键状态机`
- [ ] **项目 03**：[智能无极调光台灯 + 系统心跳灯](./projects/03-智能无极调光台灯与心跳灯.md) — `TIM PWM + 非阻塞呼吸灯 + 双定时器协作`
- [ ] **项目 04**：[PWM 进阶玩法（音乐盒 / 舵机云台）](./projects/04-PWM进阶拓展_音乐盒与舵机云台.md) — `动态修改 ARR / 50Hz 舵机缓动`

---

## 4. 官方权威参考文档

- **Datasheet (数据手册)**：[STM32F103x8 / STM32F103xB Datasheet](https://www.st.com/resource/en/datasheet/stm32f103c8.pdf) — 查引脚定义、电气特性、外设资源
- **Reference Manual (参考手册)**：RM0008 — 查外设内部原理与寄存器详解
- **HAL/LL 手册**：[UM1850 - Description of STM32F1 HAL and low-layer drivers](https://www.st.com/resource/en/user_manual/um1850-description-of-stm32f1-hal-and-lowlayer-drivers-stmicroelectronics.pdf) — 查 HAL 库 API 函数说明