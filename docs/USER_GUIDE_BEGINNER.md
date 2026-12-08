# PRW 零基础用户指南

> 面向第一次使用电脑音乐软件、第一次接触 DAW（数字音频工作站）的读者。
> 你不需要懂乐理、不需要会录音，只需要会：双击图标、点鼠标、按键盘。
>
> 适用版本：PRW 0.5.1（2026-12-07 构建）

---

## 0. 先读这一页

### 0.1 PRW 是什么

PRW（Private Rhythm Workstation）是一个 Windows 11 电脑上的“音乐制作台”。你可以用它：

- 播放和编辑鼓点、旋律；
- 给不同轨道换音色（钢琴、小提琴、大提琴、长笛、二胡等）；
- 混音（音量、声像、静音、独奏、发送、效果）；
- 录音（MIDI 键盘或音频输入）；
- 导出 WAV / FLAC / MIDI 文件；
- 加载 VST3 插件；
- 保存工程，下次打开继续做。

### 0.2 当前版本要知道的限制

这些限制会影响你怎么用，请先看：

1. **Arrangement（时间线）用于编排段落位置**：`File → Import Audio Clip...` 导入的 WAV/FLAC 音频片段会在时间线上播放；各轨的 MIDI 片段也会在时间线播放。旋律与鼓的主要编辑仍在 `Piano` / `Session` / `Steps` 中进行，实时录音也会落成片段。
2. **默认 4 条轨道是 Drums / Bass / Keys / Strings**，分别使用鼓组、贝斯、电钢、弦乐音色；可在 `Instruments` 菜单换音色。
3. **VST3 插件**需要你电脑上已经安装。PRW 可以加载、编辑、旁路、保存插件状态，但不负责下载第三方插件。
4. 示例曲目是**完整公版转录**，来源/许可/SHA256 见 `Assets/examples/manifest.json`。

> 顶部按钮已按功能收进下拉菜单（`File` / `View` / `Instruments` / `Recording` / `Tracks` / `Help`），
> 找不到按钮时请看第 5.0 节的“菜单地图”。

### 0.3 0.5.1 新增功能（中文界面、缩放、状态栏、无障碍、偏好设置）

如果你用过更早的版本，这几项是 0.5.1 新加或增强的，先了解一下：

1. **中文界面**：菜单 `View → Language: 中文 / English` 点一下即可中英文切换；也可以在 `View → Preferences...` 里改。选择会被记住，下次启动保持。
2. **界面缩放**：菜单 `View → UI Scale` 选 `100% / 125% / 150% / 200%`。高分屏上字太小，就用它放大。
3. **偏好设置**：菜单 `View → Preferences...` 集中管理语言、界面缩放、启动时扫描 VST3、自动保存间隔、VST3 搜索目录、音色目录；里面有 `Audio Device...` 按钮可切换声卡 / 采样率 / 缓冲。
4. **底部状态栏**：窗口最底部一条细条，显示当前状态；出错时显示 `Error: ...`，并同时写入日志文件。
5. **无障碍**：按 `空格` 播放/停止；按 `Tab` 在控件间移动，当前焦点有高亮框；鼠标悬停会显示控件说明。

---

## 1. 安装、启动、第一次发声

### 1.1 安装版（推荐）

1. 双击 `PRW-0.5.1-setup.exe`。
2. 如果 Windows 弹出“是否允许此应用更改设备”，点“是”。
3. 一路点“下一步”。建议保留：
   - “创建桌面快捷方式”
   - “安装随包 VST3 插件”（如果安装包里有）
   - “配置 PRW VST3 搜索目录”
4. 安装完成后勾选“启动 PRW”，点“完成”。

### 1.2 便携版（不安装）

1. 右键 `PRW-0.5.1-win64.zip` → “全部解压缩”。
2. 进入解压后的文件夹，双击 `PRW.exe`。
3. 不要把 `PRW.exe` 单独拖到桌面；它需要同目录的 DLL、`soundfonts`、`examples` 文件夹。

### 1.3 第一次启动

- 窗口标题是 `PRW`。
- 如果听到声音，说明音频设备正常。
- 如果没声音：
  1. 看窗口顶部是否有 `No audio device` 之类的提示（如果有，说明没找到声卡）。
  2. 检查 Windows 右下角音量图标，确认输出设备正确、没有静音。
  3. 关闭其他占用声卡的软件（某些会议/直播软件会独占设备）。
  4. 重新启动 PRW。

### 1.4 日志在哪里

如果程序异常，日志在：

```
C:\Users\<你的用户名>\AppData\Roaming\PRW\PRW.log
```

工程自动保存在：

```
C:\Users\<你的用户名>\AppData\Roaming\PRW\Autosave
```

---

## 2. 认识窗口

PRW 窗口从上到下分四层：

1. **菜单条**（最上面一行）：`File` / `View` / `Instruments` / `Recording` / `Tracks` / `Help`
   六个下拉菜单，右侧是最近工程下拉、工程名和走带位置读数。
2. **走带条**（第二行）：`Play` / `Record`、`Tempo`、拍号下拉、`Click`（节拍器）及其音量/`Emph` 重音、`Count-in`、`Input`。
3. **工作区**：
   - 上半部分：`Arrangement` 时间线 或 `Session` 网格；
   - 下半部分：`Mixer` 混音台 / `Steps` 步进鼓机 / `Piano` 钢琴卷帘。
4. **状态栏**（最下面一条细条）：显示当前运行状态；出错时显示 `Error: ...`，同时写入日志。

> 每个菜单里有哪些项，见下面第 5.0 节“菜单地图”。所有按钮的详细解释在第 5 节。

---

## 3. 10 分钟快速上手

### 3.1 先听一遍

1. 点击顶部 `Play`。
2. 你会听到内置的钢琴/鼓点循环。
3. 再点一次 `Stop` 停止。

### 3.2 打开示例曲（最快听到交响效果）

1. 点击菜单 `File → Examples ▸`。
2. 选择：
   - `Winter - Vivaldi (Mvt. I, complete)` —— 冬 第一乐章完整
   - `Ruslan and Lyudmila - Glinka (Overture, complete)` —— 鲁斯兰与柳德米拉序曲完整
3. 点击后直接加载（不再需要确认框）。
4. 点 `Play`。示例会自动循环整首。
5. 点 `Stop` 停止；`File → Examples ▸ → Open Examples Folder...` 可打开示例文件夹。

### 3.3 改一个音色（例如换成定音鼓）

1. 点击菜单 `Instruments → Browse Presets...`。
2. `Track` 选择要改的轨道（例如 `Timpani` 那条）。
3. 在 `Search` 输入 `timpani`（或 `violin`、`flute`）过滤。
4. 在 `Preset` 列表里选中 `0:47 Timpani` 之类的条目。
5. 点 `Apply`，再点 `Play` 听变化。
6. 停止后再次 `Play`，音色会**保持**为定音鼓；保存工程后重开也仍然保持。

> 也可以点菜单 `Instruments → Instrument (SF2/SFZ)...` 手动选 `Source` / `Preset`。

### 3.4 改一个钢琴音符

1. 点击菜单 `View → Piano`。
2. 在钢琴卷帘上方的 `Piano → 轨道名` 下拉框选择轨道。
3. 在右侧网格空白处单击：新增一个 1 拍音符。
4. 按住音符拖动：改变音高/位置。
5. 拖动音符的**右边缘**：加长/缩短音符（按 1/4 拍吸附，最短 0.25 拍）。
6. 右键点音符：删除。
7. 在底部“力度条”上上下拖动：改力度。
8. 鼠标滚轮：横向缩放。
9. 点 `Play` 听。

### 3.5 导出音频

1. 点击菜单 `File → Export...`。
2. `Format` 选 `WAV`。
3. `WAV bit depth` 选 `24-bit`。
4. `Sample rate` 选 `48 kHz`。
5. `Master` 选 `Master FX on`。
6. `Start` 填 `0`，`End` 留空（导整首）。
7. 点 `Export`，选择保存位置。
8. 等候进度条完成。

---

## 4. 必须懂的 10 个词

| 词 | 通俗解释 |
|---|---|
| 工程（Project） | 一首曲子的“文件”，保存后是 `.prw.json`。 |
| 轨道（Track） | 一条“乐器线”。比如第 1 轨放鼓，第 2 轨放小提琴。 |
| 片段（Clip） | 时间线上的一块内容。当前版本时间线片段多为视觉标记。 |
| 小节（Bar） | 音乐的分组，4/4 拍时 1 小节 = 4 拍。 |
| 拍（Beat） | 数拍子的单位，`1、2、3、4` 就是 4 拍。 |
| BPM / Tempo | 速度，每分钟多少拍。示例曲会自动设定。 |
| MIDI | 电脑记录“哪个音、什么时候按、多大力”的指令，不是录音文件。 |
| 音色 / Preset | 乐器声音，例如钢琴、弦乐、长笛。 |
| SF2 / SFZ | 两种常见音色库格式，PRW 自带 GeneralUser GS（SF2）。 |
| VST3 | 第三方插件格式，可以给轨道加效果或乐器。 |

---

## 5. 菜单与控件详细说明

### 5.0 菜单地图（找不到按钮就看这里）

顶部六个下拉菜单把按钮按用途分了类：

**File（文件 / 工程）**

| 菜单项 | 作用 |
|---|---|
| `New` | 新建空白工程（会问是否保存当前修改）。 |
| `Open...` | 打开 `.prw.json` 工程。 |
| `Save` / `Save As...` | 保存 / 另存为。 |
| `Recover Autosave` | 崩溃后恢复自动保存快照。 |
| `Import MIDI...` | 导入 `.mid` / `.midi`。 |
| `Import Audio Clip...` | 把 WAV / AIFF / FLAC 音频导入为时间线片段（放在当前选中轨道与播放头处；工程已保存时复制进工程 `Assets/Audio`）。 |
| `Locate Missing Assets...` | 当工程里的音频片段找不到源文件时，逐个重新定位。 |
| `Examples ▸` | 加载内置完整示例（Vivaldi《冬》第一乐章、Glinka《鲁斯兰》序曲）或打开示例文件夹。 |
| `Export...` | 导出 WAV / FLAC / MIDI。 |
| `Recent Projects ▸` | 最近打开的工程列表。 |

**View（视图）**

| 菜单项 | 作用 |
|---|---|
| `Arrangement` / `Session` | 上半区切换时间线 / 场景网格。 |
| `Mixer` / `Steps` / `Piano` | 下半区切换混音台 / 步进鼓机 / 钢琴卷帘。 |
| `Zoom Timeline In` / `Zoom Timeline Out` / `Reset Timeline Zoom` | 时间线放大 / 缩小 / 复位。 |
| `Follow Playhead` | 播放时视图自动跟随播放头（开关）。 |
| `Note Preview in Clips` | 在片段内绘制音高缩略图（开关）。 |
| `Track Pitch Ruler` | 轨道头显示音高标尺（开关）。 |
| `Master Effects...` | 打开主控效果链面板。 |
| `Automation...` / `Automation Write` / `Automation Lanes...` | 自动化编辑 / 写入模式开关 / 自动化轨道显示。 |
| `Language: 中文 / English` | 中英文界面切换（点击即切换并保存）。 |
| `UI Scale ▸` | 界面缩放 100% / 125% / 150% / 200%。 |
| `Preferences...` | 打开偏好设置（语言、缩放、VST3、自动保存、音频设备）。 |

**Recording（录音）**

| 菜单项 | 作用 |
|---|---|
| `Start/Stop Recording` | 同走带条 `Record`。 |
| `Punch In/Out` | 只在循环/区间内录音。 |
| `Punch Range...` | 按拍设置录音进出点。 |
| `Input Monitor` | 输入监听（小心啸叫）。 |
| `Input Gain...` | 输入增益 -60…+24 dB。 |
| `Record Arm...` | 选择录音轨道（空=全部）。 |
| `Takes...` | 录音片段重命名 / 删除 / 批量删除。 |
| `Click Only While Recording` | 节拍器只在录音时响。 |
| `Metronome Output` | 选择节拍器独立输出设备（`Default Output` 为默认）。 |

**Instruments（音色 / 插件）**

| 菜单项 | 作用 |
|---|---|
| `Instrument (SF2/SFZ)...` | 选引擎、SF2 预设、奏法、SFZ 路径。 |
| `Browse Presets...` | 搜索并应用预设（如搜 `timpani`）。音色会立即生效并持久保存。 |
| `Catalog...` | 按家族浏览音色目录；缺失文件可定位。 |
| `Articulation Map...` | 每轨 keyswitch / 力度边界 / 力度层强度。 |
| `Synth (4OSC)...` | 在轨道上放置内置 4OSC 合成器并选 CC0 预设。 |
| `Load VST3...` | 加载 / 安装 `.vst3`。 |
| `Plugins / Effects...` | 编辑 / 旁路 / 移除已加载 VST3。 |

**Tracks（轨道 / 场景）**

| 菜单项 | 作用 |
|---|---|
| `Add Track` | 增加轨道（同时增加混音通道和 Session 列）。 |
| `Remove Last Track` | 删除最后一条轨道。 |
| `Add Scene` / `Remove Scene` | 增减 Session 场景行。 |
| `Batch Edit Selected Tracks...` | 先 Ctrl/Shift + 点选多条轨道，再批量设置分组、颜色或删除。 |
| 重命名 / 排序 / 删除任意轨 | **双击左侧轨道名**打开 Track 管理器（Rename / Move Up / Move Down / Delete）。 |

**Help（帮助）**

| 菜单项 | 作用 |
|---|---|
| `Quick Start (Beginner Guide)` / `F1` | 打开零基础手册 `USER_GUIDE_BEGINNER.md`。 |
| `User Guide (Chinese / English)` | 打开完整用户指南 `USER_GUIDE.md`。 |
| `Available Sounds...` | 打开可用音色完整清单（`AVAILABLE_SOUNDS.md`）。 |
| `Installed Sounds...` | 打开已安装音色清单（`INSTALLED_SOUNDS.md`）。 |
| `Open Docs Folder...` | 打开手册所在文件夹。 |
| `Open Log Folder...` | 打开 `%APPDATA%/PRW`（日志/自动保存）。 |
| `About PRW...` | 显示版本、许可证与快捷键提示。 |

### 5.1 走带条（第二行）

| 控件 | 作用 | 细节 |
|---|---|---|
| `Play` / `Stop` | 播放 / 停止 | 播放时文字变 `Stop`。 |
| `Record` | 开始 / 停止录音 | 先在 `Recording` 菜单设置 `Input` / `Record Arm`。 |
| `Tempo` 数字框 | 速度 BPM | 20–300，改动随工程保存。 |
| 拍号下拉 | 每小节拍数 | 2/4、3/4、4/4、5/4、6/4、7/4、3/8、5/8、6/8、7/8、9/8、12/8，随工程保存。 |
| `Click` | 节拍器开关 | 打开后播放有提示音。 |
| 节拍器音量滑块 | 提示音大小 | 0.2–1.0，随工程保存。 |
| `Emph` | 小节首拍重音 | 打开后每小节第一拍更突出。 |
| `Count-in` 下拉 | 录音预备拍 | `Off` / `1 Beat` / `2 Beats` / `1 Bar` / `2 Bars`。 |
| `Input` 下拉 | 输入类型 | `MIDI` / `Audio` / `MIDI+Audio`。 |
| 右侧读数 | 走带位置 | `Bar` 小节 / `Beat` 拍（按当前拍号）/ 时间 / `BPM`。 |

### 5.2 视图切换

- 用 `View` 菜单切换 `Arrangement` / `Session` / `Mixer` / `Steps` / `Piano`。
- `Arrangement` 是编曲标记时间线；声音来自 `Piano` / `Session` / `Steps` / 导入 MIDI。

### 5.3 录音相关（都在 Recording 菜单里）

- 做旋律：`Recording → Record Arm...` 选轨道，`Input` 选 `MIDI`，点 `Record`。
- 录麦克风/线路：`Input` 选 `Audio`，需要时打开 `Input Monitor`、调 `Input Gain...`。
- 局部录音：`Recording → Punch Range...` 设区间，再 `Punch In/Out`。
- 管理录音：`Recording → Takes...` 重命名 / 删除。

### 5.4 音色选择（Inst / Browse / Catalog）

#### Inst

1. `Track` 选轨道。
2. `Source`：
   - `FluidSynth`：使用 SF2（GeneralUser GS）；
   - `SFZ`：使用 SFZ 音色文件。
3. `Preset`：SF2 音色列表，格式 `bank:preset 名称`。
   - 钢琴：`0:0 Acoustic Grand Piano`
   - 小提琴：`0:40 Violin`
   - 大提琴：`0:42 Cello`
   - 长笛：`0:73 Flute`
   - 弦乐合奏：`0:48 String Ensemble 1`
   - 小号：`0:56 Trumpet`
   - 定音鼓：`0:47 Timpani`
   - 鼓组：通常是 `128:0` 开头的鼓组（具体名称以列表为准）
4. `Articulation`：奏法（Sustain/Legato/Staccato/Pizzicato/Tremolo）。
5. `SFZ path`：只有 Source=SFZ 时才需要填。
6. `Apply` 应用。

> 初学建议：先把第 1 轨设成鼓组，再试 Steps；把第 2 轨设成贝斯（`0:33` 左右），第 3 轨钢琴，第 4 轨弦乐。

#### Browse

- 输入关键词，列表会实时过滤。
- 选中后点 `Apply`。
- 适合快速找 `piano`、`strings`、`flute`、`sitar`、`erhu`。

#### Catalog

- `Family` 按家族过滤：Orchestral / Plucked / Keyboard / Chinese。
- 搜索框输入关键词。
- 条目后面带 `(missing)` 表示文件不在本机；点 `Apply` 会弹出文件选择器让你定位。
- 如果完全没有资源，会提示改用 `Browse`。

### 5.5 Map（奏法/力度映射）

- `Track`：选择要编辑的轨道。
- `Sustain` / `Legato` / `Staccato` / `Pizzicato` / `Tremolo`：对应 keyswitch 的 MIDI 音高（0–127）。
- `Velocity boundaries`：力度分界，例如 `63, 95` 表示三层：0–63、64–95、96–127。
- `Velocity layer strength %`：0–100%。数值越大，音符力度越靠近所在层中心，分层音色更明显。
- 点 `Apply` 保存到该轨道。Piano/Steps 的力度层参考线会随 `Map` 更新。

### 5.6 Arrangement（时间线）操作

- **左键拖动片段**：移动位置（吸附到 1/4 拍）。
- **拖动片段右边缘**：改变长度。
- **右键点片段**：切换循环标记。
- **Ctrl + 左键点片段**：多选/取消选择。
- **空白处拖动**：框选。
- **Ctrl+C / Ctrl+V**：复制/粘贴选中片段。
- **Ctrl+Z / Ctrl+Shift+Z / Ctrl+Y**：整工程撤销/重做。
- **标尺刻度**：顶部按当前拍号显示小节号和拍线，便于对齐。
- **缩放**：标尺右上角 `-` / `+` / `1:1`，或 `Ctrl+滚轮`（以鼠标位置为锚点）；`View` 菜单也有缩放项。
- **横向滚动**：普通滚轮左右滚动时间线；中键拖动可平移；底部有水平滚动条抓手；播放时默认自动跟随播放头（`View → Follow Playhead` 可关闭）。
- **轨道头**：左侧每轨有 `M`（静音）/ `S`（独奏）/ `A`（录音 Arm）/ `I`（乐器）；与混音台、录音设置联动。
- **拖动轨道头**：上下拖动可调整轨道顺序（VST3 会随轨移动）。
- **双击轨道名**：打开 Track 管理器（重命名 / 上移 / 下移 / 分组 / 删除）。
- **分组**：在 Track 管理器点 `Group...` 输入组名（留空清除）；时间线轨道头左侧出现组色条，混音台通道顶部也显示组色。
- **组级操作**：Track 管理器有 `Mute Group` / `Solo Group` / `Select Clips`（选中组内全部片段）；点击轨道头组名行（`+`/`-`）可折叠/展开整组，折叠状态随工程保存。
- **组音量联动**：拖动组内任一通道推子时，同组所有通道音量同步。

> 再次提醒：整体混音与旋律编辑仍以 Piano / Session / Steps 为主；Arrangement 上导入的音频片段与各轨 MIDI 片段可播放，拖动/裁剪片段会相应更新时间线布局与发声。

### 5.7 Session（场景网格）操作

- **返回 Arrangement**：Session 顶部 `< Arrangement` 按钮，或按 `Esc`。
- 默认演示：Drums 用 GM 鼓组、Bass/Keys/Strings 用不同 GM 音色；`Beat A/B` 在 Drums，`Bass A` 在 Bass，`Keys A` 在 Keys。
  当前 Session 片段由鼓件 Pattern 派生，真正的旋律 Session Clip 仍在开发。
- **列头**：顶部显示每条轨道的名称和当前乐器；**行头**：左侧 `Scene N >`，点击可启动该场景所有 Clip。
- **Stop All**：顶部一键停止所有 Session Clip。
- **有 Clip 的格子**：单击启动/停止；橙色表示正在播放，黄色边框表示排队中。
- **空槽**：虚线 + `empty`，表示可放置 Clip 的空位（当前版本尚不支持拖放）。
- 鼠标悬停时顶部会显示该格的 Track / Clip / 操作说明。

### 5.8 Mixer（混音台）操作

每个通道条从上到下：

| 区域 | 操作 |
|---|---|
| 名称 | 显示轨道名。 |
| 推子 | 上下拖动改音量（-60…+12 dB）。 |
| Pan | 左右拖动改声像（左/右）。 |
| `M` | 静音（红）。 |
| `S` | 独奏（橙）。 |
| `FX n` | 单击打开效果参数面板；右键切换旁路。 |
| `S1 0%` | 单击在 0/25/50/75/100% 之间循环发送量；右键切换到 S2/S3/S4。 |
| 右侧细条 | 实时电平表；红色圆点表示过载。 |

右侧还有：

- **Aux Return 1–4**：辅助返回通道，可调音量/声像/M/S/FX。
- **Master**：总音量。
- **效果面板**：点 `FX` 打开，可添加/删除/上下移动效果、调参数、旁路。

内置效果：EQ、滤波、压缩、延迟、混响、饱和、颤音。

#### 效果面板（点 `FX` 打开）

| 控件 | 作用 |
|---|---|
| 顶部类型下拉 | 选择要添加的效果：`eq` / `filter` / `compressor` / `delay` / `reverb` / `saturation` / `tremolo`。 |
| `Add` | 把选中的效果加到当前通道/辅助返回。 |
| 效果列表按钮 | 点选要编辑的效果。 |
| `Move Up` / `Move Down` | 调整效果顺序。 |
| `Remove` | 删除选中效果。 |
| `Close` | 关闭面板。 |
| 参数滑杆 | 调整选中效果的参数。 |

各效果的参数：

- **EQ**：`Cutoff`（截止频率）、`Gain`（增益）。
- **Filter**：`Cutoff`、`Resonance`（共振）、`Mode`（低通/高通）。
- **Compressor**：`Threshold`（阈值）、`Ratio`（压缩比）、`Attack`（起始）、`Release`（释放）。
- **Delay**：`Delay`（延迟时间）、`Feedback`（反馈）、`Mix`（干湿比）。
- **Reverb**：`Room`（房间大小）、`Damping`（阻尼）、`Mix`（干湿比）。
- **Saturation**：`Drive`（驱动）、`Mix`（干湿比）。
- **Tremolo**：`Rate`（速度）、`Depth`（深度）。

> 右键点通道条上的 `FX n` 可以快速旁路/恢复整条效果链。

### 5.9 Steps（步进鼓机）操作

- 每一行是一种鼓件，每一列是一步（默认 16 步 = 1 小节 4/4）。
- **左键点格子**：开/关这一步。
- **右键点格子**：每次增加 0.2 力度；到 1.0 后再点回到 0.3。
- **Shift + 右键**：循环改概率（25% → 50% → 75% → 100%）。
- 格子颜色深浅表示力度；底部细条表示概率。
- 表头显示 `Layers: N`（力度层数）和 swing 信息。

> 默认 Track 1 是钢琴音色，所以步进鼓机听起来会像钢琴。先把 Track 1 换成鼓组（bank 128）再听。

### 5.10 Piano（钢琴卷帘）操作

- 顶部 `Piano → 轨道名` 下拉：选择要编辑哪条轨道的旋律。
- **左键空白处**：新增 1 拍音符。
- **左键拖音符**：改音高/位置。
- **右键点音符**：删除。
- **底部力度条**：上下拖动改力度（1–127）。
- **鼠标滚轮**：横向缩放。
- 修改后会自动生成/更新该轨道的 MIDI Clip，点 `Play` 即可听到。
- 切换轨道时，每条轨道的钢琴内容会分别保存。
- 力度条上的横线与 `L1/L2…` 是 `Map` 里设置的力度层参考线。

### 5.11 导出对话框

| 控件 | 作用 |
|---|---|
| `Format` | `WAV` / `FLAC` / `MIDI`。 |
| `WAV bit depth` | 16/24/32-bit。 |
| `Sample rate` | 44.1/48/96 kHz。 |
| `Master` | 是否包含主控效果。 |
| `Tracks` | 全部/单轨。 |
| `Track #s` | 逗号分隔轨道号，例如 `1,3`，优先级高于 `Tracks`。 |
| `Preset` | 加载已保存的导出设置。 |
| `Save as preset` | 输入名字后导出，会记住设置。 |
| `Rename Preset` / `Delete Preset` | 管理预设。 |
| `Start` | 开始时间（秒）。 |
| `End` | 结束时间（秒），留空=整首。 |
| `Export` | 选择文件位置并导出。 |

### 5.12 其他对话框

- **Punch Range**：按拍设置录音进/出点。
- **Input Gain**：输入增益 -60…+24 dB。
- **Takes**：录音片段重命名/删除/批量删除。
- **Arm**：录音预备轨道，空=全部。
- **VST3**：加载/安装/配置 VST3。
- **FX**：已加载插件编辑/旁路/移除。
- **Preferences**：语言、界面缩放、启动扫描 VST3、自动保存间隔、VST3 搜索目录、音色目录；含 `Audio Device...`、`Add VST3 Folder...`、`Open Soundfont Folder`。
- **Audio Device**：选择声卡、采样率与缓冲大小。
- **Batch Tracks**：批量设置选中轨道的分组 / 颜色，或删除。
- **Project Assets**：由 `File → Locate Missing Assets...` 弹出，逐个重新定位缺失的音频文件。

---

## 6. 工程、自动保存、撤销

- **保存**：`Ctrl+S`；**另存**：`Ctrl+Shift+S`；**新建**：`Ctrl+N`；**打开**：`Ctrl+O`。
- 工程名后面有 `*` 表示未保存。
- 关闭窗口时如有未保存修改，会问 `Save / Discard / Cancel`。
- 每 30 秒（有修改时）自动保存快照；异常退出后，下次启动点 `Recover` 恢复。
- `Ctrl+Z` 撤销整工程；`Ctrl+Shift+Z` 或 `Ctrl+Y` 重做。
- `Ctrl+Alt+Z` 只撤销 Steps/Piano 编辑器内部操作。

---

## 7. 录音

### 7.1 MIDI 键盘录音（推荐做旋律）

1. 连接 MIDI 键盘。
2. `Input` 选 `MIDI`。
3. `Arm` 填要录的轨道号（例如 `1`）；留空=全部。
4. `Count-in` 选 `1 Bar`（一小节预备）。
5. 点 `Record`，开始弹奏。
6. 再点 `Record` 停止；录到的内容会变成 MIDI Clip。

### 7.2 音频录音（麦克风/吉他/线路）

1. `Input` 选 `Audio`（或 `MIDI+Audio`）。
2. 需要时打开 `Monitor`、调整 `Gain`。
3. `Arm` 选择录音轨道。
4. 需要局部录音时，`Punch Range` 设置区间并打开 `Punch`。
5. 点 `Record` 开始/停止。
6. 用 `Takes` 管理录到的片段。

---

## 8. 示例曲目：冬 & 鲁斯兰与柳德米拉

> 下面两首是**完整的公版转录**（来自 PDMX/ScoreBase 的公版 MusicXML/MIDI），使用 PRW 自带的 GeneralUser GS 音色；不是简化教学改编。
> 来源、许可与 SHA256 见 `Assets/examples/manifest.json` 和 `Assets/examples/README.md`。

### 8.1 一键加载

1. 点击菜单 `File → Examples ▸`，选择：
   - `Winter - Vivaldi (Mvt. I, complete)`
   - `Ruslan and Lyudmila - Glinka (Overture, complete)`
2. 程序会直接加载并设置循环范围。
3. 点 `Play`；程序会自动把循环范围设成整首长度。
4. 想改：点 `View → Piano`，用顶部轨道下拉切换声部，直接改音符。
5. 想导出：点 `File → Export...`，选 WAV/FLAC。
6. `File → Examples ▸ → Open Examples Folder...` 可打开示例文件夹。

### 8.2 示例一：冬（Vivaldi, The Four Seasons, Op. 8 No. 4, RV 297）

**作品信息**

- 乐章：I. Allegro non molto（**完整**，63 小节）
- 调性：F 小调；拍号：4/4；时长约 3:56
- 音色：GeneralUser GS 的弦乐/拨弦/大键琴（MIDI Program Change 自动映射）
- 声部：Violino principale、Violin I/II、Viola、Cello、Contrabass、Harpsichord

**怎么改**

- 用 `View → Piano` 选择声部，拖动音符/右边缘改长度；修改生成 per-track MIDI Clip。
- 走带条的 `Tempo` 数字框可改速度（随工程保存）。
- 想只保留片段：设置 Loop 范围并用 `Export` 选 Range。

### 8.3 示例二：鲁斯兰与柳德米拉（Glinka, Overture）

**作品信息**

- 乐章：Overture（**完整**，402 小节）
- 调性：G 大调；拍号：2/2；时长约 5:45
- 声部：Flute、Oboe、Clarinet、Bassoon、Contrabassoon、Horns、Trumpet、Trombones、Timpani、Violins、Violas、Cellos、Basses
- 音色：GeneralUser GS（MIDI Program Change 自动映射）

**怎么改**

- 用 `View → Piano` 修改任一声部；用 `Mixer` 调各声部音量/声像。
- 想更“交响”：给 Master 或弦乐加一点混响（Mixer 的 Aux Return 1 内置混响）。

### 8.4 来源与校验

1. `Assets/examples/manifest.json` 记录来源 URL、许可、源文件/最终文件 SHA256。
2. 校验现有文件：
   ```powershell
   powershell -ExecutionPolicy Bypass -File scripts/verify-example-midi.ps1
   ```
3. 重新下载/生成（需要 Python + `mido` + `music21`）：
   ```powershell
   python -m pip install mido music21
   powershell -ExecutionPolicy Bypass -File scripts/fetch-example-midi.ps1
   ```

### 8.5 导入自己的 MIDI

1. 点击菜单 `File → Import MIDI...`。
2. 选择 `.mid` / `.midi` 文件。
3. PRW 会：
   - 每条 MIDI 轨道建立一条 PRW 轨道；
   - 读取 MIDI 的 Program Change，自动选 GeneralUser GS 音色；
   - 读取 MIDI 的第一个速度标记并写入工程；
   - 通道 10 当作鼓，使用鼓组 bank；
   - 把音符放进每条轨道的 Piano 内容；
   - 在时间线上放一个视觉片段。
4. 点 `Play` 试听；点 `Piano` 修改。
5. 保存工程。

> 限制：SMPTE 时间格式的 MIDI 不支持；一个 MIDI 轨道内多通道/多乐器不会自动拆分。

---

## 9. 快捷键 / 鼠标速查

| 操作 | 快捷键/鼠标 |
|---|---|
| 保存 | `Ctrl+S` |
| 另存 | `Ctrl+Shift+S` |
| 新建 | `Ctrl+N` |
| 打开 | `Ctrl+O` |
| 整工程撤销 | `Ctrl+Z` |
| 整工程重做 | `Ctrl+Shift+Z` 或 `Ctrl+Y` |
| Steps/Piano 局部撤销 | `Ctrl+Alt+Z` |
| 复制片段 | `Ctrl+C` |
| 粘贴片段 | `Ctrl+V` |
| 播放/停止 | `空格`，或点 `Play` / `Stop` |
| 加音符 | 在 Piano 网格左键 |
| 删音符 | 右键点音符 |
| 改音符位置/音高 | 左键拖音符 |
| 改力度 | 在力度条上下拖 |
| 缩放钢琴卷帘 | 鼠标滚轮 |
| 开关鼓步 | Steps 左键 |
| 改鼓力度 | Steps 右键 |
| 改鼓概率 | Steps `Shift`+右键 |
| 打开快速帮助 | `F1` |
| Session 返回 Arrangement | `Esc` 或 `< Arrangement` |
| 打开完整用户指南 | `Help → User Guide` |
| 多选片段 | `Ctrl`+左键 |
| 框选片段 | 时间线空白处拖动 |

---

## 10. 常见问题

### 10.1 没有声音

1. 看顶部有没有 `No audio device`。
2. 检查 Windows 输出设备和音量。
3. 点 `Play` 后看 Mixer 电平表是否在动。
4. 检查轨道是否静音（`M` 红）、总音量是否拉到底。
5. 检查音色是否正确（`Inst`）。
6. 看 `PRW.log`。

### 10.2 Steps 听起来像钢琴，不像鼓

默认 Track 1 是钢琴音色。打开 `Instruments → Instrument (SF2/SFZ)...` 或 `Instruments → Browse Presets...`，把 Track 1 换成鼓组（`128:...`）。

### 10.3 Piano 点了音符但没声音

1. 确认顶部 `Piano → 轨道名` 选中的轨道有音色。
2. 确认该轨道音量没有静音/拉到底。
3. 点 `Play`（不是只点音符）。
4. 看循环范围是否覆盖音符；示例会自动设置，手写时按最长轨道自动设置。

### 10.4 VST3 列表是空的

1. 确认插件已经安装到标准 VST3 目录。
2. 打开 `Instruments → Load VST3...`，点 `Folders...` 添加你的插件目录。
3. 或在同一个对话框点 `Install...` 选择 `.vst3` 文件夹安装到每用户目录。
4. 重新打开 `Instruments → Load VST3...`。首次/目录变化后会先弹出扫描进度条（可 `Cancel`），之后使用缓存。扫描在独立进程 `PRW_PluginScanHost.exe` 中进行；若某插件让扫描崩溃，会自动拉黑并继续其余插件。

### 10.5 打开工程后插件丢了

插件必须仍然安装在同一台电脑；PRW 保存的是插件描述与状态，不会把插件本身打包进工程。

### 10.6 导出失败

1. 确认保存路径有写权限（不要直接写 C 盘根目录）。
2. 确认没有其他程序占用目标文件。
3. 看 `PRW.log` 和导出错误提示。

### 10.7 程序崩溃后怎么办

1. 重新启动 PRW。
2. 工程条出现 `[recovery available]` 时点 `Recover`。
3. 另存为新工程，避免覆盖原文件。

### 10.8 加载某个 VST3 后反复崩溃

1. PRW 会在加载前写标记；若上次死在加载中，下次启动会自动把该插件加入黑名单并跳过。
2. 打开 `Instruments → Load VST3...`，点 `Blacklist...` 查看被拉黑的插件。
3. 确认插件已修复/更新后，可在同一处 `Clear All` 解除黑名单并重新扫描。

---

## 11. 术语小抄

- **DAW**：数字音频工作站，就是“电脑音乐制作软件”。
- **MIDI**：音符指令，不是声音文件。
- **SF2 / SFZ**：音色库格式。
- **GM**：General MIDI，一套标准乐器编号；GeneralUser GS 遵循它。
- **Keyswitch**：用某个低音键切换演奏法。
- **Velocity**：力度，决定音量和音色层。
- **Aux Send/Return**：把声音送到效果器再送回来，常用于混响/延迟。
- **Master**：总输出。
- **Bypass**：暂时绕过效果，但保留设置。

---

## 12. 接下来可以学什么

1. 用 `File → Examples ▸` 打开两首示例，逐个轨道静音/独奏，听每个声部的作用。
2. 在 Piano 里改几个音，再导出，比较变化。
3. 用 `MIDI` 导入一首简单 MIDI，练混音。
4. 学 `Map`，给弦乐设置 keyswitch 和力度层。
5. 学 `Mixer` 的 Aux Return 混响，让示例更“厅堂感”。
6. 学 `VST3`，给轨道加第三方效果。

---

> 本指南基于 PRW 0.5.1。若界面文字与截图/描述略有差异，以实际程序为准；也可以通过 `PRW.log` 和 `docs/QA_CHECKLIST.md` 排查问题。
