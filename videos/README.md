# 🎬 STM32F103C8T6 HAL 库零基础科普动画合集（像素风 哈基米·Gemini 主持）

> 专为 STM32 初学者打造的 **1080p 30fps** 现代 B 站科普卡片 + 像素风旮旯game（Galgame）对话框系列短视频！
> 每一集均包含：**痛点引入 → 硬件底层动画拆解 → 高频避坑对比 → HAL 核心代码逐行精讲**。

## 📺 全系列剧集清单（00 ~ 04 已学章节全覆盖）

| 集数 | 视频文件 | 核心主题 | 时长 |
| :---: | :--- | :--- | :---: |
| **EP00** | [ep00_hal_architecture.mp4](./ep00_hal_architecture.mp4) | 芯片基础与 HAL 库架构（轮询/`_IT`/`_DMA`、防变砖、保护注释、`main()` 骨架） | 64s |
| **EP01-A** | [ep01a_gpio_output_led.mp4](./ep01a_gpio_output_led.mp4) | GPIO 输出与点亮第一颗 LED（PC13 低电平灌电流、推挽 PP vs 开漏 OD、3mA 限制） | 64s |
| **EP01-B** | [ep01b_gpio_input_debounce.mp4](./ep01b_gpio_input_debounce.mp4) | GPIO 输入与按键消抖（上拉/下拉/浮空、5~15ms 抖动示波器、20ms 消抖与架构演进） | 64s |
| **EP02** | [ep02_rcc_clock_systick.mp4](./ep02_rcc_clock_systick.mp4) | 时钟树（RCC）与滴答定时器（8MHz→72MHz、APB1 36MHz / TIM ×2 规则、`HAL_GetTick` 非阻塞） | 64s |
| **EP03** | [ep03_exti_nvic.mp4](./ep03_exti_nvic.mp4) | 外部中断（EXTI）与 NVIC（下降沿触发、HAL 三步回调、`__weak`、严禁中断内 `HAL_Delay` 死锁） | 64s |
| **EP04** | [ep04_tim_pwm_motor.mp4](./ep04_tim_pwm_motor.mp4) | 定时器（TIM）与 PWM 实战（`PSC/CNT/ARR/CCR` 波形、1s/1kHz/18kHz 电机调速、`set <= 0` 防爆闪、驱动板共地） | 68s |

---

> 💡 **如何继续扩展本系列？**
> 每次学完新章节后，只需告诉云端 AI 读取仓库根目录的 [哈基米视频_init.md](../哈基米视频_init.md)，即可按相同架构自动生成下一集 1080p 科普视频！
