# 🎬 STM32F103C8T6 HAL 库零基础科普动画合集（Y2K 像素风 哈基米 主持）

> 专为 STM32 初学者打造的 **1080p 旮旯game Y2K 粉紫复古桌面像素风 + 豆包 3.0 台湾腔团子连读配音** 深度精讲系列！
> 每一集均包含：**痛点引入 → 硬件底层动画/示波器拆解 → 高频避坑对比 → HAL 核心代码逐行精讲 → 通关打卡总结**。
>
> 💡 **画质说明**：本仓库 `videos/` 内提供适配 GitHub 单文件体积限制的 1080p 高效压缩版，方便直接克隆/下载；完整高码率原片同步存档于 Google Drive `STM32_HAL_哈基米科普视频合集`。

## 📺 全系列深度精讲清单（EP00 ~ EP09 全覆盖）

| 集数 | 视频文件 | 核心主题 | 时长 |
| :---: | :--- | :--- | :---: |
| **EP00** | [ep00_hal_architecture_y2k_deep_dive.mp4](./ep00_hal_architecture_y2k_deep_dive.mp4) | 芯片基础、C8T6 家底、四大开发流派、轮询/`_IT`/`_DMA`、句柄、CubeMX 保护注释与防变砖 SWD、`main()` 四步骨架 | 12m43s |
| **EP01-A** | [ep01a_gpio_output_led_y2k_deep_dive.mp4](./ep01a_gpio_output_led_y2k_deep_dive.mp4) | GPIO 输出与点亮 PC13 LED（低电平灌电流、推挽 PP vs 开漏 OD、8 大模式、BSRR 原子操作、3mA 限制） | 13m43s |
| **EP01-B** | [ep01b_gpio_input_debounce_y2k_deep_dive.mp4](./ep01b_gpio_input_debounce_y2k_deep_dive.mp4) | GPIO 输入与按键消抖（上拉/下拉/浮空、示波器 5~15ms 弹片抖动、阻塞 → `HAL_GetTick` → 10ms 状态机演进） | 11m47s |
| **EP02** | [ep02_rcc_clock_systick_y2k_deep_dive.mp4](./ep02_rcc_clock_systick_y2k_deep_dive.mp4) | 时钟树（RCC）与滴答定时器（四大时钟源、8MHz→72MHz 起飞五步曲、APB1 定时器 ×2 规则、SysTick 无符号减法防溢出） | 13m28s |
| **EP03** | [ep03_exti_nvic_y2k_deep_dive.mp4](./ep03_exti_nvic_y2k_deep_dive.mp4) | 外部中断（EXTI）与 NVIC（上升/下降沿、16 线同号冲突、HAL 三步回调与 `__weak`、严禁中断内 `HAL_Delay` 死锁） | 14m21s |
| **EP04-A** | [ep04a_tim_base_pwm_y2k_deep_dive.mp4](./ep04a_tim_base_pwm_y2k_deep_dive.mp4) | 定时器（TIM）底层计数与 PWM 实战（`PSC/CNT/ARR/CCR` 跑道、1s 定时中断、呼吸灯 `<=0` 防爆闪、18kHz 静音电机与共地） | 15m12s |
| **EP04-B** | [ep04b_pwm_servo_buzzer_ic_y2k_deep_dive.mp4](./ep04b_pwm_servo_buzzer_ic_y2k_deep_dive.mp4) | **专题加餐**：PWM 进阶实战（50Hz SG90 舵机平滑缓动、无源蜂鸣器动态 `ARR` 音乐盒、TIM 输入捕获测距、硬件编码器四倍频） | 12m37s |
| **EP05** | [ep05_usart_printf_y2k_deep_dive.mp4](./ep05_usart_printf_y2k_deep_dive.mp4) | 串口通信（USART）与 `printf` 重定向深度精讲（帧格式、波特率、轮询/中断/DMA 收发、空闲中断不定长接收） | 09m22s |
| **EP06** | [ep06_adc_dac_y2k_deep_dive.mp4](./ep06_adc_dac_y2k_deep_dive.mp4) | 模数转换（ADC）与 DAC 平替（12 位 SAR 逐次逼近天平、采样时间与自校准、多通道 DMA、PWM + RC 低通滤波平替 DAC） | 14m11s |
| **EP07** | [ep07_dma_y2k_deep_dive.mp4](./ep07_dma_y2k_deep_dive.mp4) | DMA 直接内存访问（搬运四要素、DMA1 七大通道固定映射、Normal vs Circular、HT/TC 双缓冲乒乓机制、M2M 与防野指针） | 12m51s |
| **EP08-A** | [ep08a_i2c_oled_eeprom_y2k_deep_dive.mp4](./ep08a_i2c_oled_eeprom_y2k_deep_dive.mp4) | **单独精讲**：I2C 总线深度精讲（开漏上拉线与、START/STOP/ACK 波形、7 位地址左移、总线扫描器、SSD1306 OLED 与 AT24C02 页写入） | 13m45s |
| **EP08-B** | [ep08b_spi_flash_lcd_y2k_deep_dive.mp4](./ep08b_spi_flash_lcd_y2k_deep_dive.mp4) | **单独精讲**：SPI 高速总线深度精讲（四线全双工移位交换、CPOL/CPHA 四模式、W25Q64 Flash 擦写、ST7735 彩屏 18MHz + DMA） | 13m52s |
| **EP09** | [ep09_project_state_machine_y2k_deep_dive.mp4](./ep09_project_state_machine_y2k_deep_dive.mp4) | **终章实战**：综合小项目与嵌入式非阻塞状态机架构（融合项目 01~04、C8T6 零冲突引脚规划、`enum+switch` FSM、时间片调度与 EMA 滤波） | 14m15s |

---

## 🛠️ 独立实战专题视频

| 专题 | 视频文件 | 核心主题 | 时长 |
| :---: | :--- | :--- | :---: |
| **专题 01** | [stm32_adc_8ch_mux_guide.mp4](./stm32_adc_8ch_mux_guide.mp4) | 八路模拟循迹/多路复用 ADC 采集实战指南 | 01m16s |
| **专题 02** | [stm32_pid_line_follower.mp4](./stm32_pid_line_follower.mp4) | STM32 PID 循迹小车闭环控制原理与调参指南 | 02m40s |
| **专题 03** | [stm32_tim_ic_pwmi_registers_silent.mp4](./stm32_tim_ic_pwmi_registers_silent.mp4) | **纯无声字幕版**：TIM 输入捕获与 PWMI 寄存器底层原理深度精讲（`PA6` 单线交叉、`PSC/CNT/ARR`、`CCR1/2`、`SMCR` 禁双清零、16 位溢出与 `pwmi_ic` 映射） | 03m31s |

---

> 💡 **如何继续扩展本系列？**
> 每次遇到新知识点或实战专题，只需告诉云端 AI 读取仓库根目录的 [哈基米视频_init.md](../哈基米视频_init.md)，即可按默认 Y2K 像素风格 + 豆包 3.0 台湾腔团子配音自动生成下一集 1080p 科普视频！
