# PRW 用户手册 / User Guide

PRW（Private Rhythm Workstation）是 Windows 11 x64 上的 C++20 / JUCE 8 + Tracktion Engine 数字音频工作站，聚焦鼓点创作、自动鼓、弦乐编曲与导出。

PRW (Private Rhythm Workstation) is a Windows 11 x64 digital audio workstation built with C++20, JUCE 8 and Tracktion Engine, focused on drum programming, auto-drum, string arrangement and export.

> 零基础用户请先读完整版：`USER_GUIDE_BEGINNER.md`（含每一个按钮、快捷键和两首示例曲）。
> Absolute beginners: start with `USER_GUIDE_BEGINNER.md` (every button, shortcuts and two example songs).
>
> 适用版本 / Applies to：**PRW 0.5.1**（2026-12-07 构建）。

---

## 中文

### 1. 运行 / 安装
1. 安装版：运行 `PRW-<版本>-setup.exe`，按向导安装；可勾选桌面快捷方式、安装随包 VST3、写入 VST3 搜索目录配置。
2. 便携版：解压 `PRW-<版本>-win64.zip` 到任意目录，双击 `PRW.exe`。请确保 `sfizz.dll`、`libfluidsynth-3.dll`、`SDL3.dll`、`sndfile.dll` 与 `PRW.exe` 在同一目录。
3. 需要 Windows 11 x64；若系统缺少 MSVC 运行库，安装程序会提示（或随包 `redist\vc_redist.x64.exe` 自动安装）。

### 2. 界面
- 顶部菜单：`File` / `View` / `Instruments` / `Recording` / `Tracks` / `Help`（分类下拉）；`Help` 可打开零基础/完整手册、文档/日志目录和 About，`F1` 直接打开零基础手册。走带条保留 `Play` / `Record` / `Tempo` / `Click` / `Count-in` / `Input` 与位置读数。
- **View** 菜单：`Arrangement` / `Session` 切换主视图；`Mixer` / `Steps` / `Piano` 切换底部编辑器；`Zoom Timeline In/Out`、`Reset Timeline Zoom`、`Follow Playhead`、`Note Preview in Clips`、`Track Pitch Ruler` 控制时间线；`Master Effects...`、`Automation...` / `Automation Write` / `Automation Lanes...` 打开主控效果与自动化；`Language: 中文 / English` 切换界面语言；`UI Scale` 选 100/125/150/200%；`Preferences...` 打开偏好设置。
- **Arrangement**：时间线编排区，标尺显示播放头；导入的音频片段与各轨 MIDI 片段在此播放，声音仍主要来自 Piano/Session/Steps 与导入内容。支持缩放/滚动/跟随、片段拖拽裁剪循环淡入淡出、框选批量操作与撤销重做。
- **Session**：场景网格，显示每个 Clip 及其激活状态。
- **底部编辑器**：混音台、步进音序器、钢琴卷帘。
- **底部状态栏**：窗口最底部一条细条显示运行状态，出错时显示 `Error: ...` 并写入日志。
- **本地化 / 缩放 / 无障碍**：`View → Language` 切换中英文并持久保存；`View → UI Scale` 放大界面；按 `空格` 播放/停止，`Tab` 移动焦点（有高亮框），各控件带无障碍说明。
- **Preferences（`View → Preferences...`）**：集中设置语言、界面缩放、启动时扫描 VST3、自动保存间隔、VST3 搜索目录、音色目录，并可用 `Audio Device...` 切换声卡/采样率/缓冲。
- 主题：深色背景 + TR-909 灰面板 + 橙色高亮（统一由 `PrwLookAndFeel` 绘制）。

### 3. 鼓与节奏
- 步进音序器：默认 16 步 = 1 小节 4/4；每步含鼓件、力度、概率、微时序。
- 生成器：按风格（四踩/摇滚/放克/电子/Hip-Hop/拉丁/爵士）、强度、复杂度、seed 生成可编辑 Pattern。
- 推子节奏：每条鼓轨 12 档，相邻档可 morph。
- 节拍库：预设保存在 `%APPDATA%\PRW\Grooves`。
- 自动鼓：用段落（Intro/Verse/Chorus/Bridge/Fill/Outro）驱动虚拟鼓手；生成结果可锁定后继续编辑。

### 4. 弦乐与音源
- 支持 FluidSynth（SF2）与 sfizz（SFZ，内置真实后端）。
- 乐器按引擎类型注册；奏法（Sustain/Legato/Staccato/Pizzicato/Tremolo）映射到 keyswitch，力度映射到力度层。
- 弦乐目录 `Assets/soundfonts/catalog.json` 带许可门控；发布构建仅加载 `redistributable=true` 条目。
- 内置音色：`Assets/soundfonts/GeneralUser-GS.sf2`（GM，含钢琴/弦乐/管乐/民族/拨弦；许可见 `GeneralUser-GS-LICENSE.txt`）；同时自动检测 Windows `C:\Windows\System32\drivers\gm.dls`。
- `Instruments` 菜单：`Browse Presets...` 搜索并应用音色（换非默认音色后停止/再播仍保持）；`Catalog...` 浏览 catalog 乐器（缺失条目会标注 `(missing)`，Apply 时弹出文件定位）；`Instrument (SF2/SFZ)...` 选择引擎与奏法。
- `Instruments → Articulation Map...`（原 `Map`）编辑每轨 keyswitch、力度边界与「力度层强度」（0–100%）：强度越大，音符力度越靠近所在力度层的中心，便于突出分层音色；Piano/Steps 编辑器会显示力度层参考线或色条。
- `View → Piano`：顶部轨道下拉选择轨道；左键加音符、拖动改音高/位置、拖动右边缘改长度、右键删除、力度条改力度；修改会自动生成/更新该轨 MIDI Clip 并可播放。
- `File` 菜单：`Import MIDI...` 导入 `.mid`；`Examples ▸` 加载内置完整公版示例（Vivaldi《冬》第一乐章、Glinka《鲁斯兰》序曲）或打开示例文件夹；来源/许可/SHA256 见 `Assets/examples/manifest.json`。
- 资源获取：`powershell -ExecutionPolicy Bypass -File scripts/fetch-soundfonts.ps1`（可选 `-IncludeErhu` 下载 CC0 二胡，约 90 MB；Catalog 提供 Keyswitch 程序（45–48）与 Long/Short/Marcato/Sul Tasto 四个独立奏法）。
- 测试音色：`Assets/test/VintageDreamsWaves-v2.sf2`、`Assets/test/minimal.sfz`。

### 5. 混音 / 效果
- 混音：音量（-60..+12 dB）、声像、静音/独奏、4 路发送、峰值表。
- 内置效果：EQ、滤波、压缩、延迟、混响、饱和、颤音（已注册为 Tracktion 插件，可经插件缓存创建）。

### 6. 录制 / 播放 / 导出
- Session 触发会把激活场景同步为 Engine Clip；录制的 Pattern 可落成 MIDI Clip。
- 离线导出：WAV（16/24/32-bit）/ FLAC（范围选择）与多轨 MIDI（SMF）；也可从 Tracktion `Edit` 离线渲染 WAV。
- VST3：扫描标准目录（`C:\Program Files\Common Files\VST3` 与每用户目录）。`Instruments → Load VST3...` 加载到轨道，`Instruments → Plugins / Effects...` 打开编辑器/切换旁路/移除；工程保存插件描述、参数/内部 state 与旁路状态。`Install...` 可把 `.vst3` 安装到每用户 VST3 目录；`Folders...` 配置搜索目录。

### 7. 工程与恢复
- `File` 菜单：`New` / `Open...` / `Save` / `Save As...` / `Recover Autosave` / `Import MIDI...` / `Import Audio Clip...`（WAV/AIFF/FLAC）/ `Locate Missing Assets...`（重新定位缺失音频）/ `Recent Projects ▸`；标题显示工程名与 `*` 脏标记。
- 轨道管理：`Tracks → Add Track` / `Remove Last Track` / `Add Scene` / `Remove Scene`；`Batch Edit Selected Tracks...` 可先 Ctrl/Shift 点选轨道再批量设置分组/颜色或删除；双击轨道名打开重命名/排序/删除。
- 工程为 JSON schema v3：保存 Arrangement、Session/Pattern、Steps、Piano（每轨）、混音、每轨音色/奏法/映射/力度层、VST3 插件状态。
- 快捷键：`Ctrl+S` 保存、`Ctrl+Shift+S` 另存、`Ctrl+N` 新建、`Ctrl+O` 打开、`Ctrl+Z` 撤销、`Ctrl+Shift+Z`/`Ctrl+Y` 重做。
- 自动保存：30 秒（仅脏状态）保留最近 5 份快照；异常退出后下次启动可用 `Recover` 恢复。
- 关闭窗口时如未保存会提示 Save / Discard / Cancel。

### 8. 构建（开发者）
```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```
- ASIO 默认启用（`-DPRW_ENABLE_ASIO=OFF` 关闭）。
- sfizz 预编译包默认从国内镜像 `ghfast.top` 下载并 SHA-256 校验（`-DPRW_SFIZZ_URL` 可换源，`-DPRW_ENABLE_SFIZZ=OFF` 关闭）。
- 打包：`powershell -ExecutionPolicy Bypass -File scripts/package-release.ps1`。

### 9. 许可
AGPL-3.0-or-later，见 `LICENSE` 与 `docs/licenses.md`。

---

## English

### 1. Run / install
1. Installer: run `PRW-<version>-setup.exe`. Optional tasks install bundled VST3 plugins and write the VST3 search-folder configuration.
2. Portable: extract `PRW-<version>-win64.zip` to any folder and double-click `PRW.exe`. Keep `sfizz.dll`, `libfluidsynth-3.dll`, `SDL3.dll`, `sndfile.dll` next to `PRW.exe`.
3. Windows 11 x64 is required. The installer warns when the MSVC runtime is missing, or installs `redist\vc_redist.x64.exe` when bundled.

### 2. Interface
- Top menus: `File` / `View` / `Instruments` / `Recording` / `Tracks` / `Help` (categorized dropdowns). `Help` opens the beginner/full guides, docs/log folders and About; `F1` opens the beginner guide. A compact transport row keeps `Play` / `Record` / `Tempo` / time signature / `Click` with level + `Emph` / `Count-in` / `Input` and a position readout.
- **View** menu: `Arrangement` / `Session` switch the main view; `Mixer` / `Steps` / `Piano` switch the bottom editor; `Zoom Timeline In/Out`, `Reset Timeline Zoom`, `Follow Playhead`, `Note Preview in Clips`, `Track Pitch Ruler` control the timeline; `Master Effects...`, `Automation...` / `Automation Write` / `Automation Lanes...` open master effects and automation; `Language: 中文 / English` switches the UI language; `UI Scale` selects 100/125/150/200%; `Preferences...` opens preferences.
- **Arrangement**: an arrangement timeline with a playhead and a bar/beat ruler; imported audio clips and per-track MIDI clips play here, while most editing still happens in Piano/Session/Steps. Zoom with the ruler `-`/`+`/`1:1` buttons, `Ctrl+wheel` (anchored at the mouse), or the `View` menu; plain wheel scrolls, middle-drag pans, the bottom scrollbar shows a draggable thumb. Auto-follow runs only while playing and only when the playhead passes the right edge; manual scrolling/panning while stopped or playing is never pulled back (`View → Follow Playhead`). Each track header has `M`/`S`/`A`/`I` (mute/solo/record-arm/instrument); drag a header to reorder tracks, or double-click the track name for rename/reorder/delete. Track manager `Colour...` offers 16 preset swatches plus a custom picker (Arrangement header/clip, Mixer strip and Session column all update; `Reset to Auto/Group` restores the group colour). Track manager `Group...` assigns a color-coded group shown in both Arrangement and Mixer; `Mute Group`/`Solo Group`/`Select Clips` act on the whole group, dragging one grouped fader links the group volume, and the group label toggles a collapse state saved with the project.
- **Pitch preview**: `View → Note Preview in Clips` draws a mini piano roll inside each clip (velocity = brightness, colour = track colour); `View → Track Pitch Ruler` adds the header range bar with C2/C4/C6 marks and faint lane octave lines. Tracks without pitched data show `no pitch data` instead of fake notes.
- **Session**: scene grid with track headers (name + instrument), Scene row launch buttons, `Stop All`, `< Arrangement` back button/Esc, empty-slot hints and hover help. Default demo tracks use distinct GM programs (Drums kit, Bass, Keys, Strings); melodic Session clips still use drum-derived Patterns for now. The bundled Examples are complete public-domain transcriptions (Vivaldi Winter Mvt. I; Glinka Ruslan Overture).
- **Bottom editors**: mixer, step sequencer, piano roll.
- **Status bar**: a thin strip at the very bottom shows the current status; errors appear as `Error: ...` and are also written to the log.
- **Localisation / scale / accessibility**: `View → Language` toggles Chinese/English and persists; `View → UI Scale` enlarges the UI; `Space` play/stop, `Tab` moves focus with a visible ring, and controls carry accessibility descriptions.
- **Preferences (`View → Preferences...`)**: language, UI scale, scan VST3 on startup, autosave interval, VST3 search folders, soundfont folder, plus an `Audio Device...` selector for device/sample-rate/buffer.
- Theme: dark background, TR-909 grey panels, orange accent (drawn consistently by `PrwLookAndFeel`).

### 3. Drums and rhythm
- Step sequencer: 16 steps = 1 bar of 4/4 by default; each step has drum, velocity, probability and micro-timing.
- Generator: styles (Four-on-floor/Rock/Funk/Electronic/Hip-Hop/Latin/Jazz) with intensity, complexity and a reproducible seed.
- Fader rhythm: 12 slots per drum track with adjacent-slot morphing.
- Groove library: presets stored under `%APPDATA%\PRW\Grooves`.
- Auto-drum: sections (Intro/Verse/Chorus/Bridge/Fill/Outro) drive a virtual drummer; generated MIDI can be locked and edited.

### 4. Strings and instruments
- FluidSynth (SF2) and sfizz (SFZ, real backend included).
- Instruments are registered by engine type; articulations (Sustain/Legato/Staccato/Pizzicato/Tremolo) map to key switches and velocity layers.
- String catalog `Assets/soundfonts/catalog.json` is license-gated; release builds load only `redistributable=true` entries.
- Bundled instruments: `Assets/soundfonts/GeneralUser-GS.sf2` (GM with piano, strings, winds, ethnic/plucked; license in `GeneralUser-GS-LICENSE.txt`); Windows `C:\Windows\System32\drivers\gm.dls` is detected automatically.
- `Instruments` menu: `Browse Presets...` searches/applies presets (a non-default preset such as Timpani now persists across stop/replay); `Catalog...` lists catalog instruments (missing entries show `(missing)` and prompt for a file on Apply); `Instrument (SF2/SFZ)...` selects engine and articulation.
- `Instruments → Synth (4OSC)...` puts the built-in Tracktion 4OSC synthesizer on a track with CC0 presets (Init, Warm Pad, Bright Lead, Sub Bass, Pluck, Sweep Pad, Soft Keys, Hollow Lead, Noise Sweep). `Apply & Edit` exposes the automatable parameters; the full synth state is saved in the project and undo/redo.
- Optional open-source sound packs: `scripts/fetch-soundfonts.ps1 -IncludeSynth` installs the FreePats CC0 synthesizer SF2 pack; `-IncludeGmBanks` installs the MIT FluidR3_GM / MuseScore_General banks (large, optional). Every installed `.sf2` appears in `Browse Presets...`.
- `Help → Available Sounds...` opens `AVAILABLE_SOUNDS.md`, the generated complete list of catalog entries, installed SF2 presets and built-in 4OSC presets with license/source/status.
- `Instruments → Articulation Map...` edits per-track key switches, velocity boundaries and a 0–100% "velocity layer strength": higher values pull note velocity toward the layer centre, emphasising layered instruments. Piano/Steps editors draw layer guides and colour strips.
- `View → Piano` has a per-track selector; left-click adds notes, drag moves them, dragging the right edge resizes them, right-click deletes, the velocity lane edits velocity, and changes materialise into the selected track's playable MIDI clip.
- `File` menu: `Import MIDI...` imports a `.mid` file; `Examples ▸` loads the bundled complete public-domain transcriptions (Vivaldi Winter Mvt. I; Glinka Ruslan Overture) or opens the examples folder. Source URLs, licenses and SHA-256 values are in `Assets/examples/manifest.json`.
- Resource fetch: `powershell -ExecutionPolicy Bypass -File scripts/fetch-soundfonts.ps1` (add `-IncludeErhu` for the CC0 erhu, ~90 MB; the catalog exposes a keyswitch program (45–48) plus Long/Short/Marcato/Sul Tasto).
- Test instruments: `Assets/test/VintageDreamsWaves-v2.sf2`, `Assets/test/minimal.sfz`.

### 5. Mixer and effects
- Mixer: volume (-60..+12 dB), pan, mute/solo, 4 sends, peak meters.
- Built-in effects: EQ, filter, compressor, delay, reverb, saturation, tremolo (registered as Tracktion plugins).

### 6. Recording, playback, export
- Session launches sync active scenes to Engine clips; recorded patterns materialise into MIDI clips.
- Metronome: top-bar `Click`/level/`Emph`, plus `Recording → Click Only While Recording` and `Recording → Metronome Output` (default or a named device); settings save with the project.
- Offline export: WAV (16/24/32-bit) / FLAC (range selection) and multi-track MIDI (SMF); a Tracktion `Edit` can also be rendered to WAV.
- VST3: scans the standard folders (`C:\Program Files\Common Files\VST3` and per-user). `Instruments → Load VST3...` loads a plugin onto a track; `Instruments → Plugins / Effects...` opens the editor, toggles bypass or removes it. Projects save the plugin description, parameters/internal state and bypass state. `Install...` copies a `.vst3` into the per-user VST3 folder; `Folders...` configures search folders. A plugin that crashed the previous load is blacklisted and skipped; `Blacklist...` shows or clears that list. Folder scans run in a background helper process with a progress bar and cancel button, then are cached until a folder changes; a bundle that crashes the scan is blacklisted automatically.

### 7. Project and recovery
- `File` menu: `New` / `Open...` / `Save` / `Save As...` / `Recover Autosave` / `Import MIDI...` / `Import Audio Clip...` (WAV/AIFF/FLAC) / `Locate Missing Assets...` (relink missing audio) / `Recent Projects ▸`; the label shows the project name and `*` when dirty.
- Track management: `Tracks → Add Track` / `Remove Last Track` / `Add Scene` / `Remove Scene`; `Batch Edit Selected Tracks...` sets group/colour for Ctrl/Shift-selected tracks or deletes them; double-click a track name to rename/reorder/delete.
- JSON schema v3 projects save Arrangement, Session/Patterns, Steps, per-track Piano, mixer, per-track instrument/articulation/mapping/velocity-layer state and VST3 plugin state.
- Shortcuts: `Ctrl+S` save, `Ctrl+Shift+S` save as, `Ctrl+N` new, `Ctrl+O` open, `Ctrl+Z` undo, `Ctrl+Shift+Z`/`Ctrl+Y` redo, `F1` beginner guide, `Esc` leave Session.
- Autosave every 30 seconds when dirty (last 5 snapshots); `Recover` restores the latest snapshot after an unclean exit.
- Closing with unsaved changes prompts Save / Discard / Cancel.

### 8. Build (developers)
```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```
- ASIO is enabled by default (`-DPRW_ENABLE_ASIO=OFF` to disable).
- sfizz prebuilt is downloaded from the domestic mirror `ghfast.top` and SHA-256 verified (`-DPRW_SFIZZ_URL` to override, `-DPRW_ENABLE_SFIZZ=OFF` to disable).
- Package: `powershell -ExecutionPolicy Bypass -File scripts/package-release.ps1`.

### 9. License
AGPL-3.0-or-later; see `LICENSE` and `docs/licenses.md`.
