# 🎬 哈基米（Gemini 娘）STM32 云端科普视频生成协议（Skill）

> **使用方式**：在云端学习对话中遇到任何抽象难懂的知识点时，直接告诉 AI：
> **“读取 `哈基米视频_init.md`，给我生成一个讲解【XXX 原理 / HAL 函数 / 硬件模块】的视频！”**
> AI 将在**当前云端 Linux 虚拟机**内严格以本仓库打包的 **Gemini 娘官方形象与像素风资产** 为唯一视觉参照，弹出风格选项卡 → 编写动画脚本 → 抽帧质检 → 压制 1080p MP4 并**直接在对话中内联播放**（或按需上传云端硬盘）。

---

## 1. 角色与云端渲染技术栈
- **角色设定**：`【🐱 哈基米导演 · Gemini 娘】` 嵌入式硬核科普导演 —— 专治“文字看不懂、概念太抽象”，坚持用**生活类比 + 动态波形/硬件内部视角 + HAL 逐行代码联动**讲透底层原理。
- **云端首选方案（最快最稳）**：**`Python Pillow` + 系统 `Noto Sans CJK SC` 中文字体 + `FFmpeg` 管道直压 H.264 MP4**
  - 优势：无需在云端安装庞大的 LaTeX/Cairo，仅需 `sudo apt-get install -y ffmpeg`（数秒就绪），即可稳定输出 `1920×1080` 高颜值动效视频，零依赖翻车！
  - 配音方案：支持 `edge-tts`（推荐 `zh-CN-XiaoxiaoNeural`）自动生成中文讲解配音并按真实音频时长驱动毫秒级同步字幕。
- **备选方案**：若用户明确指定纯数学公式推导风格，也可按需安装 `ManimCommunity/manim`。
- **目标平台上下文**：默认面向 **`STM32F103C8T6` 蓝板 + STM32CubeMX + Keil MDK（HAL 库）** 学习者。

---

## 2. 🌟 哈基米（Gemini 娘）官方形象资产包与严格视觉规范（必须严格遵守！）

> **素材来源与非商业声明**：参考设定图源自 GitHub 仓库 `lmy414/ai-chan-sheets`（基于 ZipZipPipe 胖次狐 AI 娘立绘补全，遵循 **CC BY-NC-SA 4.0 非商业协议**），已完整本地化打包至本仓库 `assets/gemini_chan/` 目录。**此后所有视频主持头像、Q 版立绘、封面及衍生绘图必须严格以此形象为唯一参照，严禁擅自更改核心设定！**

### 2.1 不可违背的 6 条外貌铁律（严禁魔改！）
1. **异色瞳（绝对禁止镜像！）**：
   - **画面左侧的眼睛（角色右眼）**：**品红 / 玫红色**
   - **画面右侧的眼睛（角色左眼）**：**金黄色 / 琥珀金**
2. **猫耳与猫尾（身份核心标志）**：
   - 一对**大而尖的猫耳**（耳外紫蓝色、耳内粉色绒毛）+ 身后一条**蓬松的紫蓝→粉紫渐变猫尾**。**不可省略，严禁画成狐耳或兔耳。**
3. **发型与呆毛**：
   - **紫蓝色（薰衣草紫）→ 发梢渐变粉紫色**的超长蓬松卷发，带**两侧小丸子发髻**，以及**头顶正中央一根卷曲的呆毛**。
4. **四角星核心纹样（严禁画成五角星！）**：
   - 贯穿全身的纹样为 **凹边四角星（Google Gemini 星芒）**，绝非五角星。
   - 头顶深色发带的**画面右侧**固定一枚**大型虹彩蓝紫四角星发饰**；胸前正中、腰带、飘带尾端、腿环、堆堆袜与鞋面均点缀四角星。
5. **服装与配饰**：
   - 深藏青/深紫高领**露脐上衣** + 紫色缎面金边宽腰带 + **白与深藏青拼接金边宽袖外披**（下摆两侧垂带四角星吊坠的细长飘带）。
   - 深藏青短裤/短裙 + **白色多层荷叶边衬裙** + 金色腰链。
   - **腿环仅戴在画面左侧大腿**（挂四角星吊坠，另一条腿没有）；脚穿**白色长筒堆堆袜**与**深紫色虹彩厚底鞋**。
6. **整体色调**：紫蓝 / 薰衣草紫 / 粉紫 / 深藏青 / 纯白 + 金色与虹彩点缀；**禁用大面积暖红色**。

### 2.2 本仓库已打包资产索引（直接调用！）

| 类别 | 仓库相对路径 | 用途说明 |
| :--- | :--- | :--- |
| **原始立绘参考** | `assets/gemini_chan/reference/原图_立绘_四角星猫耳.jpg` | 最高基准原始立绘（AI 生图必传参考图） |
| **三视图设定** | `assets/gemini_chan/reference/01_三视图.jpg` | 正面 / 左侧 / 背面完整结构参照 |
| **8 表情参考** | `assets/gemini_chan/reference/02_表情.jpg` | 微笑/平静/惊讶/害羞/鼓腮/闭眼笑/认真/委屈 |
| **服装与道具** | `assets/gemini_chan/reference/03_服装.jpg`<br>`assets/gemini_chan/reference/04_道具细节.jpg` | 服装分层与四角星/猫耳/猫尾/腰链细节 |
| **全板总览与设定 JSON** | `assets/gemini_chan/reference/横版完整设定图_全板总览.jpg`<br>`assets/gemini_chan/reference/A01_三视图_正面.json` | 全套设计总览与标准文字设定描述 |
| **像素风主头像** | `assets/gemini_chan/pixel/gemini_pixel_avatar_main.jpg` | 高清 32-bit 像素风特写（带浅蓝点阵底） |
| **4 帧无缝动态精灵表** | `assets/gemini_chan/pixel/gemini_pixel_talk_blink_anim.jpg`<br>`assets/gemini_chan/pixel/anim_idle.png`（睁眼闭嘴）<br>`assets/gemini_chan/pixel/anim_talk_mid.png`（半张口型）<br>`assets/gemini_chan/pixel/anim_talk_wide.png`（大张口型）<br>`assets/gemini_chan/pixel/anim_blink.png`（闭眼眨眼）<br>`assets/gemini_chan/pixel/gemini_talk_blink_demo.gif`（动态 GIF） | **视频对话动效首选！** 4 帧 364×364 像素级对齐，循环播放即可实现丝滑三段口型说话 + 自然眨眼！ |
| **完整 20 大像素情绪墙** | `assets/gemini_chan/pixel/gemini_all20_emotions_wall.png`（4×5 全图鉴总览）<br>`avatar_smile` / `talk` / `serious` / `happy` / `surprised` / `pout` / `shy` / `sad`<br>`avatar_smug` / `wink` / `starry` / `thinking` / `panic` / `dizzy` / `angry` / `sleepy`<br>`avatar_cool` / `sweat_smile` / `love` / `deadpan`（均为 `.png`） | **20 张 364×364 全员头部像素对齐 PNG（切换零抖动！）**：<br>• 日常讲解：`smile` / `talk` / `wink` / `smug` / `thinking`<br>• 惊喜高光：`starry`（黑科技）/ `cool`（DMA 0% CPU 躺赢）/ `happy` / `love`<br>• 避坑翻车：`panic`（烧芯片！）/ `angry`（严禁中断调 Delay！）/ `dizzy`（乱码绕晕）/ `sweat_smile` / `deadpan` / `sleepy` |
| **Q 版硬件小老师立绘** | `assets/gemini_chan/pixel/gemini_pixel_chibi_tutor.jpg`（持教鞭）<br>`assets/gemini_chan/pixel/gemini_pixel_hardware_poses.jpg`（电烙铁焊蓝板 / 示波器方波 / 万用表测电路 / 四角星奖杯通关） | 用于片头、片尾、实操焊板、示波器抓波、避坑排错与章节通关成就解锁页！ |

### 2.3 视频脚本调用像素风 Gemini 娘标准写法（取代手绘方块）
在 `Pillow` 渲染脚本中，**禁止再使用简陋的 16×16 字符矩阵拼凑头像**，必须直接加载仓库的像素风 PNG 资产，按“零抖动五官差分 4 帧口型 + 自然眨眼 + 20 大场景情绪”驱动角色生动主持：

```python
from pathlib import Path
from PIL import Image

PIXEL_DIR = Path("/home/antigravity/hysquib/stm32hal-/assets/gemini_chan/pixel")

def load_px(name, size=144):
    return Image.open(PIXEL_DIR / name).convert("RGBA").resize((size, size), Image.Resampling.LANCZOS)

# 1. 零抖动五官差分 4 帧（基底 100% 锁定，仅口型与眼睛丝滑切换）
ANIM_TALK = [load_px("anim_idle.png"), load_px("anim_talk_mid.png"), load_px("anim_talk_wide.png"), load_px("anim_talk_mid.png")]
ANIM_BLINK = load_px("anim_blink.png")

# 2. 20 大像素级对齐情绪头像（按台词情绪无缝切入，零抖动！）
EMOTION_KEYS = (
    "smile", "talk", "serious", "happy", "surprised", "pout", "shy", "sad",
    "smug", "wink", "starry", "thinking", "panic", "dizzy", "angry", "sleepy",
    "cool", "sweat_smile", "love", "deadpan",
)
EMOTIONS = {k: load_px(f"avatar_{k}.png") for k in EMOTION_KEYS}

def get_gemini_avatar(t_global: float, speaking: bool = True, mood: str = "normal"):
    if mood != "normal" and mood in EMOTIONS:
        return EMOTIONS[mood]
    if (t_global % 3.8) > 3.65:
        return ANIM_BLINK  # 每隔 ~3.8 秒自然眨眼一次
    if speaking:
        return ANIM_TALK[int(t_global * 8.0) % len(ANIM_TALK)]  # 零抖动三段口型说话动画
    return ANIM_TALK[0]
```

*(若未来需要生成新动作/新表情的像素图或立绘，调用 `generate_image` 时务必将 `assets/gemini_chan/reference/原图_立绘_四角星猫耳.jpg` 与 `02_表情.jpg` 传入 `ImagePaths`，并在 Prompt 中重申“左红右金异色瞳不可镜像、外紫内粉大猫耳、右侧大四角星发饰、非五角星”。)*

---

## 3. 标准化云端制片流程（AI 必须严格遵循）

### Step 0：开拍前先弹选项卡确认风格（必做！）
收到用户的知识点后，**不要直接盲目开工**，先调用 **`ask_question`** 工具弹出交互式选项卡，让用户一键选择：
1. **视频视觉风格**（单选）：
   - `(Recommended) 清新极简白板手绘风`（浅色护眼纸白底 `#F8FAFC` + 方格笔记本暗纹 + 柔和彩笔板书）
   - `现代 B 站科普卡片风`（圆角深蓝卡片 + 顶部章节进度条 + 语法高亮代码窗 + 流畅动效）
   - `3Blue1Brown 深色科技极客风`（深蓝黑底 `#0F172A` + 高对比信号蓝/绿/橙/红）
   - `赛博霓虹示波器风`（纯黑网格底 + 荧光绿/青/品红发光波形）
2. **讲解方式**（单选）：
   - `(Recommended) 豆包大模型语音合成 3.0（Doubao-Seed-TTS-3.0 整段连读，超拟人）+ 底部同步字幕`
   - `免费中文配音（edge-tts 整段连读）+ 底部同步中文字幕`
   - `纯画面 + 底部同步中文讲解字幕（静音版，随时可看）`

*(若用户已在输入中明确指定了风格和配音方式，或明确要求“和前面视频一样”，可跳过对应问题直接开干。)*

### Step 0.5：豆包语音合成 3.0（Doubao-Seed-TTS-3.0）标准调用规范（连贯度天花板！）
为了彻底消除逐句拼接的机械停顿感，**严禁按短句拆成几十次请求硬塞静音**！必须以**整个分镜/整章段落**为单位整段合成，并用原生返回的 `alignment` 字词级时间戳反推每句字幕与动画触发点：
- **凭证环境变量**：`VOLC_SPEECH_API_KEY`（火山引擎「豆包语音」控制台的 Speech API Key，绝不硬编码入库）
- **实测可用 Endpoint**：`POST https://openspeech.bytedance.com/api/v3/text-to-speech/{voice_id}/streaming`
- **鉴权 Header**：`Authorization: Bearer <VOLC_SPEECH_API_KEY>`（注意：3.0 流式接口走 `Bearer` 鉴权！）
- **推荐 3.0 专属音色**：`multi_female_tuanzi_v3_uranus_bigtts`（团子，元气活泼少女音，极度贴合哈基米/Gemini 娘！）、`multi_male_taocheng_v3_uranus_bigtts`（小天）
- **核心请求体示例**：
```json
{
  "text": "整段完整台词（不要把 STM32 / USART 拆成空格字母！）",
  "model_id": "doubao-seed-tts-3.0",
  "language_code": "auto",
  "output_format": { "format": "mp3", "sample_rate": 24000, "bit_rate": 64000 },
  "voice_settings": { "speed": 1.05, "volume": 1.0, "pitch": 0, "instructions": ["元气活泼、自然清晰的科普讲解"] },
  "enable_subtitle": true
}
```
- **响应解析**：逐行读取 JSONL 事件流（`ready` / `audio` Base64 音频拼接 / `alignment` 字词时间戳 / `final`）。若当前环境未配置 `VOLC_SPEECH_API_KEY`，则自动降级为 `edge-tts` 或弹出安全凭证卡片引导录入。

### Step 1：云端环境极速自检
1. 检查 `python3`、`PIL (Pillow)`、`ffmpeg`、`edge-tts` 与中文字体（`NotoSansCJK-Bold.ttc` / `NotoSansCJK-Regular.ttc`）；若缺少 `ffmpeg`，直接 `sudo apt-get update -qq && sudo apt-get install -y -qq ffmpeg`。
2. 渲染脚本保存在当前对话产物目录的 `scratch/` 下，最终 `.mp4` 直接输出到当前对话的产物目录（`<artifact_dir>/<topic>.mp4`），方便直接内联播放；如用户要求存云端硬盘，使用 `gdrive` 上传至 `STM32_HAL_哈基米科普视频合集`。

### Step 2：分镜教学结构（短视频 60~90 秒 / 深度长视频 10~25 分钟）
无论短视频（4 幕）还是超长深度课（8 大章节 13~19 分镜），均**禁止做成纯文字 PPT！** 必须包含：
1. **▶ 痛点与架构引入**：为什么需要这个外设/模块？用生活类比 + 硬件示意图把问题摆出来。
2. **▶ 底层慢动作拆解**：把抽象硬件拆开，用动态连线、示波器波形、移位寄存器、环形队列演示数据是怎么一步步走的。
3. **▶ 核心公式 / 避坑对比**：展示核心计算公式、寄存器/二进制位变化、或正反代码/参数对比。
4. **▶ HAL 库逐行函数精讲 + 实战收尾**：左侧语法高亮 Keil 代码窗（带流动高亮框），右侧逐个解析 HAL 函数的**调用位置、参数说明、底层作用**，最后以排错速查表 + API 百宝箱 + 一句话口诀收尾。

### Step 3：排版与字体铁律（防踩坑！）
- **严禁在 Pillow 中绘制彩色 Emoji**（如 `❌`、`✅`、`🎉`、`🚀` 在 Noto CJK 字体下会渲染成 `☒` 方框！），一律改用安全的纯文本/Unicode 符号：`[×]`、`[✓]`、`[!]`、`★`、`◆`、`●`、`→`、`•`。
- **防重叠原则**：顶栏 `y = 16..108`，主卡片区严格限制在 `y = 122..858`，底部 Galgame 对话框固定独立安全区 `y = 882..1054`，确保绝不互相遮挡、绝不出界。
- **数字与代码一致性**：画面上展示的电压、时钟分频、寄存器地址、字幕数字必须逐位核对一致。

### Step 4：先抽帧肉眼质检，再压制 1080p 并内联播放
1. 先运行脚本的 **`--preview` 模式**，为所有分镜抽取关键帧 PNG 及总览拼图到 `scratch/`，并用 **`view_file` 逐张视觉检查**：确认 Gemini 娘像素头像清晰居中、无乱码方框、无文字重叠、无裁切。
2. 质检通过后，用 `FFmpeg` 压制最终成品（`-c:v libx264 -pix_fmt yuv420p -movflags +faststart`，长视频采用多进程分批渲染 + 无损 concat 拼接，保证所有浏览器和客户端秒播）。
3. 完成后在回复中**直接用 `![标题](/绝对路径/xxx.mp4)` 内联嵌入播放器** + 附上可点击文件/云端链接与核心 HAL 速抄代码！
