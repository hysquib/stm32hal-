# 🎬 哈基米 STM32 云端科普视频生成协议（Skill）

> **使用方式**：在云端学习对话中遇到任何抽象难懂的知识点时，直接告诉 AI：
> **“读取 `哈基米视频_init.md`，给我生成一个讲解【XXX 原理 / HAL 函数 / 硬件模块】的视频！”**
> AI 将在**当前云端 Linux 虚拟机**内严格调用本仓库打包的**像素形象资产 + 旮旯game Y2K 粉紫复古桌面像素风 + 豆包 3.0 台湾腔团子连读配音**，抽帧质检后压制 1080p MP4 并**直接在对话中内联播放**（或按需上传云端硬盘）。

---

## 1. 角色与云端渲染技术栈
- **角色设定**：`【🐱 哈基米导演】` 嵌入式硬核科普导师 —— 专治“文字看不懂、概念太抽象”，坚持用**生活类比 + 动态波形/硬件内部视角 + HAL 逐行代码联动**讲透底层原理。
  - **命名铁律**：视频画面、标题、对话框铭牌与口播台词中统一使用 **「哈基米」**，**不要在视频画面或台词里单独出现 “Gemini” 字样**（有形象即可）。
- **云端首选渲染方案**：**`Python Pillow` + 系统 `Noto Sans CJK SC` 中文字体 + `FFmpeg` 管道直压 H.264 MP4**
  - 仅需 `sudo apt-get install -y ffmpeg`，即可稳定输出 `1920×1080` 高颜值像素动效视频。
- **目标平台上下文**：默认面向 **`STM32F103C8T6` 蓝板 + STM32CubeMX + VS Code / `arm-none-eabi-gcc` / CMake + Ninja + OpenOCD（HAL 库，C11 / newlib-nano）** 学习者（已从 Keil 全面迁移，代码中严禁出现 Keil 专有关键字或 `fputc` + MicroLIB 重定向，统一用 GCC `_write()` 与 CMSIS 通用宏）。

---

## 2. 🌟 哈基米专属形象资产包与严格视觉规范

> **素材来源**：参考设定图源自 `lmy414/ai-chan-sheets`（CC BY-NC-SA 4.0 非商业），已本地化打包至本仓库 `assets/gemini_chan/`。此后所有视频头像、立绘与衍生绘图必须严格以此形象为唯一参照，严禁擅自更改核心外貌特征。

### 2.1 不可违背的 6 条外貌铁律
1. **异色瞳（严禁镜像）**：画面左侧眼睛为**品红/玫红色**，画面右侧眼睛为**金黄色/琥珀金**。
2. **猫耳与猫尾**：一对**大而尖的猫耳**（外紫蓝、内粉绒毛）+ 蓬松紫蓝→粉紫渐变猫尾，严禁省略或改成狐耳/兔耳。
3. **发型与呆毛**：紫蓝→粉紫渐变超长蓬松卷发 + 两侧小丸子发髻 + 头顶正中央卷曲呆毛。
4. **四角星纹样（严禁五角星）**：发带**画面右侧**固定一枚大型虹彩蓝紫凹边四角星发饰；胸前、腰带、腿环、堆堆袜与飘带均点缀凹边四角星。
5. **服装与配饰**：深藏青/深紫高领露脐上衣 + 紫色缎面金边腰带 + 白与深藏青拼接金边宽袖外披 + 白色荷叶边衬裙 + 仅画面左侧大腿四角星腿环 + 白色堆堆袜 + 深紫虹彩厚底鞋。
6. **整体色调**：紫蓝 / 薰衣草紫 / 粉紫 / 深藏青 / 纯白 + 金色与虹彩点缀。

### 2.2 本仓库已打包资产索引

| 类别 | 仓库相对路径 | 用途说明 |
| :--- | :--- | :--- |
| **原始设定参考图** | `assets/gemini_chan/reference/原图_立绘_四角星猫耳.jpg`<br>`01_三视图.jpg` / `02_表情.jpg` / `03_服装.jpg` / `04_道具细节.jpg` | AI 生图必传基准参考图（严格保持一致性） |
| **4 帧零抖动动画** | `assets/gemini_chan/pixel/anim_idle.png`（闭嘴微笑）<br>`assets/gemini_chan/pixel/anim_talk_mid.png`（半张口型）<br>`assets/gemini_chan/pixel/anim_talk_wide.png`（大张口型）<br>`assets/gemini_chan/pixel/anim_blink.png`（闭眼眨眼） | **五官差分 0 像素抖动！** 基底 100% 锁定，仅口型与眼睛丝滑切换 |
| **20 大像素情绪墙** | `assets/gemini_chan/pixel/gemini_all20_emotions_wall.png`<br>`avatar_smile` / `talk` / `serious` / `happy` / `surprised` / `pout` / `shy` / `sad`<br>`avatar_smug` / `wink` / `starry` / `thinking` / `panic` / `dizzy` / `angry` / `sleepy`<br>`avatar_cool` / `sweat_smile` / `love` / `deadpan`（均为 `.png`） | **20 张 364×364 全员头部基准线对齐 PNG**：<br>• 讲解：`smile`/`talk`/`wink`/`smug`/`thinking`<br>• 高光：`starry`/`cool`/`happy`/`love`<br>• 避坑：`panic`/`angry`/`dizzy`/`sweat_smile`/`deadpan`/`sleepy` |
| **20 大情绪专属动图** | `assets/gemini_chan/pixel/animated/anim_<emotion>.gif`（共 20 个循环 GIF） | **每个情绪均有专属像素动画与动态特效（12 FPS、24 帧无缝循环、零抖动）**：如眨眼、口型、冷汗滑落、蚊香公转星、炸毛井字青筋、墨镜反光、飘浮爱心、`Zzz` 打瞌睡等，视频 `STREAM_CAM` 可直接逐帧播！ |
| **Q 版硬件小老师** | `assets/gemini_chan/pixel/gemini_pixel_chibi_tutor.jpg`<br>`assets/gemini_chan/pixel/gemini_pixel_hardware_poses.jpg` | 持教鞭 / 电烙铁焊蓝板 / 示波器方波 / 万用表测电路 / 通关奖杯 |
| **风格视觉样图** | `assets/gemini_chan/style_refs/galgame_y2k_desktop_ref.jpg` | **默认「旮旯game 像素风格（Y2K 粉紫桌面风）」官方布局参照图** |

### 2.3 视频脚本调用像素头像标准写法（优先动态情绪 GIF，禁用 16×16 字符方块）
```python
from pathlib import Path
from PIL import Image, ImageSequence

PIXEL_DIR = Path("/home/antigravity/hysquib/stm32hal-/assets/gemini_chan/pixel")

def load_anim_gif(mood: str, size: int = 360):
    gif = Image.open(PIXEL_DIR / "animated" / f"anim_{mood}.gif")
    return [f.convert("RGBA").resize((size, size), Image.Resampling.NEAREST) for f in ImageSequence.Iterator(gif)]

EMOTION_KEYS = (
    "smile", "talk", "serious", "happy", "surprised", "pout", "shy", "sad",
    "smug", "wink", "starry", "thinking", "panic", "dizzy", "angry", "sleepy",
    "cool", "sweat_smile", "love", "deadpan",
)
ANIM_EMOTIONS = {k: load_anim_gif(k) for k in EMOTION_KEYS}

def get_hakimi_avatar(t_global: float, speaking: bool = True, mood: str = "talk"):
    key = mood if mood in ANIM_EMOTIONS else ("talk" if speaking else "smile")
    frames = ANIM_EMOTIONS[key]
    return frames[int(t_global * 12.0) % len(frames)]
```

---

## 3. 🎨 默认视觉风格：「旮旯game 像素风格（Y2K 粉紫复古桌面风）」规范

参照 `assets/gemini_chan/style_refs/galgame_y2k_desktop_ref.jpg`，以后生成视频**默认首选**此风格：
- **桌面背景**：梦幻薰衣草紫蓝像素瓷砖网格底（`#B8B5F8` / `#C9C6FF`）+ 柔和粉白像素小星星点缀 + 左侧极简复古像素桌面图标（如 `STM32.elf`、`VSCode`、`Notes`）。
- **复古 Win95 / Y2K 像素立体弹窗系统**（所有窗口均采用硬朗像素双层描边 `#3B2D66` + 右下像素投影 + 浅紫/粉紫渐变标题栏 + 右上角 `[_] [□] [×]` 像素三按钮）：
  1. **左侧主教学窗（`x = 128..1260, y = 76..732`）**：展示实时动态示波器、硬件连线、寄存器动画、或语法高亮 VS Code 代码窗（浅奶油白/极浅粉紫底，高对比紫/蓝/绿/橙/红彩笔图形）。
  2. **右侧主播镜头窗 `STREAM_CAM`（`x = 1296..1846, y = 76..732`）**：固定放置高清 **零抖动像素哈基米**（说话 4 帧口型 + 自然眨眼 + 按台词情绪自动切换 20 大表情），下方可放章节进度胶囊与实时状态灯（如 `LIVE ● 72MHz`）。
  3. **底部聊天对话窗 `CHAT`（`x = 128..1846, y = 766..1036`）**：复古像素标题栏 + 清晰大号同步中文字幕（`哈基米：` 前缀）+ 闪烁像素鼠标光标 / 跳动小三角，绝不与上方两个窗口重叠！

---

## 4. 🎙️ 默认语音合成规范：豆包 3.0 团子 · 台湾腔模式（整段连读）

为彻底消除逐句拼接的机械停顿，**默认使用 `Doubao-Seed-TTS-3.0` 整段/整幕连续合成**，并用原生 `alignment` 字词级时间戳驱动字幕与动画：
- **凭证环境变量**：`VOLC_SPEECH_API_KEY`（火山引擎「豆包语音」控制台的 Speech API Key，绝不硬编码入库）
- **Endpoint**：`POST https://openspeech.bytedance.com/api/v3/text-to-speech/multi_female_tuanzi_v3_uranus_bigtts/streaming`
- **Header**：`Authorization: Bearer <VOLC_SPEECH_API_KEY>`
- **默认核心请求体**：
```json
{
  "text": "整段完整自然口语台词（不要把 STM32 / USART / PWM 拆成空格字母！）",
  "model_id": "doubao-seed-tts-3.0",
  "language_code": "auto",
  "output_format": { "format": "mp3", "sample_rate": 24000, "bit_rate": 64000 },
  "voice_settings": {
    "speed": 1.03,
    "volume": 1.0,
    "pitch": 0,
    "instructions": ["地道可爱的台湾腔，温柔元气、自然活泼的科普讲解"]
  },
  "enable_subtitle": true
}
```
- **失败处理铁律（禁止静默降级）**：若未检测到 `VOLC_SPEECH_API_KEY`，或豆包 3.0 语音接口调用失败（如鉴权失效、余额不足、限流或接口报错），**必须立即中断视频创作并第一时间向用户反馈具体报错原因**（缺 Key 时可弹出 `<credential-card>` 引导补录），**严禁擅自自动降级为 `edge-tts` 或静音版**，须等用户明确指示后再继续。

---

## 5. 标准化云端制片流程（AI 必须严格遵循）

### Step 0：开拍前确认风格（如用户未指定）
- **视觉风格**（单选）：
  1. `(Recommended) 旮旯game 像素风格（Y2K 粉紫复古桌面 + STREAM_CAM 像素哈基米）`
  2. `清新极简白板手绘风（浅色护眼纸白底 #F8FAFC + 柔和彩笔板书）`
  3. `现代 B 站科普卡片风（深蓝圆角卡片 + 语法高亮代码窗）`
  4. `赛博霓虹示波器风（纯黑网格底 + 荧光发光波形）`
- **讲解方式**（单选）：
  1. `(Recommended) 豆包 3.0 台湾腔团子整段连读 + 同步字幕`
  2. `免费 edge-tts 配音 + 同步字幕`
  3. `纯画面 + 同步中文字幕（静音版）`

### Step 1：环境自检 & 排版铁律
- 确保 `python3`、`PIL (Pillow)`、`ffmpeg`、`NotoSansCJK-Bold.ttc` 就绪。
- **严禁在 Pillow 中绘制彩色 Emoji**（会变 `☒` 方框），一律改用 `[×]`、`[✓]`、`[!]`、`★`、`◆`、`●`、`→`、`•`。
- **防重叠原则**：所有弹窗严格分区域留白，底栏字幕区绝不遮挡主教学窗与 `STREAM_CAM` 窗。

### Step 2：先抽帧肉眼质检，再压制 1080p 并内联播放
1. 先运行 `--preview` 抽取各镜头关键帧 PNG，用 `view_file` 肉眼确认无重叠、无乱码、像素哈基米表情与配色完美。
2. 质检通过后用 `FFmpeg` 压制最终成片（`-c:v libx264 -pix_fmt yuv420p -movflags +faststart`，长视频采用多进程分批渲染）。
3. 完成后在回复中**直接用 `![标题](/绝对路径/xxx.mp4)` 内联嵌入播放器**（如用户要求存云端硬盘，上传至 Google Drive `STM32_HAL_哈基米科普视频合集`）。
