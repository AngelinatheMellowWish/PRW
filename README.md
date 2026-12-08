# PRW (Private Rhythm Workstation)

Windows 11 x64 DAW · C++20 / JUCE 8 / Tracktion Engine 3.2.0 · AGPL-3.0-or-later
Drum programming · auto-drum · string arrangement · recording/mixing/export · VST3

Repository: https://github.com/AngelinatheMellowWish/PRW

---

## 中文

### 简介
PRW 是一个 Windows 11 x64 数字音频工作站，主打鼓编程、自动鼓、弦乐编配、录音/混音/导出与 VST3 插件托管，采用 AGPL-3.0-or-later 开源。

### 状态
- 当前版本：**0.5.1**；自动化测试 **315/315**（Debug）。
- 里程碑 M0–M7 与路线图 N1–N8 已完成；P2（体验/可靠性）进行中。
- 2026-12-07 新增：中文本地化（`Assets/i18n/zh.json` 356 条）、底部状态栏与错误日志、无障碍（焦点环/控件描述/空格播放）、Preferences（音频设备选择、自动保存间隔、语言、UI 缩放、VST3 目录）、统一 `PrwLookAndFeel`、Arrangement 垂直滚动、离线音频回归测试。
- **纯本地软件**：不提供在线自动更新，也不做云端崩溃上报。

### 主要功能
- **引擎/音频**：Tracktion `Edit`、ASIO + WASAPI/DirectSound、走带、FluidSynth SF2/DLS 与 sfizz SFZ、每轨音色/奏法/力度层、内置 4OSC 合成器。
- **Session**：每格独立 Pattern、实时启动/停止、动态轨道与场景、真实 Aux 发送/返回。
- **编辑**：4 行步进器、每轨钢琴卷帘、Arrangement（M/S/Arm/乐器头、轨道颜色、分组、缩放/滚动/跟随、片段拖拽/裁剪/循环/淡入淡出、框选与批量操作、撤销重做）、FL-lite 音高预览、MIDI 导入。
- **混音**：推子/声像/M/S、S1–S4 发送、主控、实时电平、内置效果链与参数面板、Aux 返回条。
- **工程**：schema-v3 JSON、新建/打开/保存/另存/最近、脏标记、自动保存与崩溃恢复、全局撤销、WAV/FLAC/MIDI 导出、VST3 扫描/加载/状态持久化/黑名单。
- **录音**：MIDI 与多轨音频输入、Punch、Count-in、监听/增益、录音预备、Take 管理。
- **界面**：Arrangement/Session 双视图 + Mixer/Steps/Piano 编辑器；分类菜单（File/View/Recording/Instruments/Tracks/Help，F1 快速开始）；顶部走带条。

### 构建与测试
```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure   # 315/315
```

### 发布包与安装器
```powershell
powershell -ExecutionPolicy Bypass -File scripts/package-release.ps1 -Version 0.5.1
powershell -ExecutionPolicy Bypass -File scripts/build-installer.ps1 -Version 0.5.1   # 需要 Inno Setup 6
powershell -ExecutionPolicy Bypass -File scripts/verify-package.ps1 -PackagePath dist/PRW-0.5.1-win64 -Version 0.5.1
```
- 产物：`dist/PRW-0.5.1-win64/`、`dist/PRW-0.5.1-win64.zip`、`dist/PRW-0.5.1-setup.exe`
- 0.5.1 zip：357,844,220 B，SHA256 `9574F82A1AD2872591F9F3DA559256A6C51A859412E55AD11124F52CD9A502D3`
- 0.5.1 setup：321,754,793 B，SHA256 `06F509C7BBE7CD7137E6640BD867CA46B644DCA3958E876488E75BC278593629`
- 可随包 VST3：`-Vst3Source <folder>` 或把 `.vst3` 放到 `Assets/vst3`，安装器会复制到用户 VST3 目录。

### 依赖与音色
```powershell
powershell -ExecutionPolicy Bypass -File scripts/fetch-soundfonts.ps1             # 必需：GeneralUser GS
powershell -ExecutionPolicy Bypass -File scripts/fetch-soundfonts.ps1 -IncludeSynth  # 可选：FreePats CC0 合成器包
powershell -ExecutionPolicy Bypass -File scripts/fetch-soundfonts.ps1 -IncludeErhu   # 可选：CC0 二胡
```
- 音色资源不入 git；首次 clone 后运行上面的脚本站（固定 commit + SHA-256 校验）。
- 依赖：FluidSynth 2.6.3、sfizz 1.2.3、ASIO SDK 2.3.4（可 `-DPRW_ENABLE_ASIO=OFF` 仅 WASAPI）。
- 许可与来源：见 `docs/licenses.md`。

### 文档
- 中英双语手册：`docs/USER_GUIDE.md`
- 零基础指南：`docs/USER_GUIDE_BEGINNER.md`
- QA 清单：`docs/QA_CHECKLIST.md`
- 变更记录：`CHANGELOG.md`
- 音色清单：`docs/AVAILABLE_SOUNDS.md`、`docs/INSTALLED_SOUNDS.md`

### 许可
GNU Affero General Public License v3.0 or later（AGPL-3.0-or-later）；见 `LICENSE` 与 `docs/licenses.md`。JUCE 以 AGPLv3 开源选项使用。

---

## English

### Overview
PRW (Private Rhythm Workstation) is a Windows 11 x64 digital audio workstation focused on drum programming, auto-drum, string arrangement, recording/mixing/export and VST3 hosting. It is released under AGPL-3.0-or-later.

### Status
- Version: **0.5.1**; automated tests **315/315** (Debug).
- Milestones M0–M7 and roadmap N1–N8 are complete; P2 (experience/reliability) is in progress.
- 2026-12-07 additions: Chinese localisation (`Assets/i18n/zh.json`, 356 entries), bottom status bar and error log, accessibility (focus rings, control descriptions, Space to play/stop), Preferences (audio device selector, autosave interval, language, UI scale, VST3 folders), unified `PrwLookAndFeel`, Arrangement vertical scrolling, and offline audio regression tests.
- **Fully local**: no online auto-update and no cloud crash reporting.

### What works
- **Engine/audio**: Tracktion `Edit`, ASIO + WASAPI/DirectSound, transport, FluidSynth SF2/DLS and sfizz SFZ, per-track instrument/articulation/velocity layers, built-in 4OSC synth.
- **Session**: per-cell Patterns, live launch/stop, dynamic tracks/scenes, real aux send/return buses.
- **Editing**: 4-row step sequencer, per-track piano roll, Arrangement (M/S/Arm/Instrument headers, track colours, groups, zoom/scroll/follow, clip drag/trim/loop/fades, marquee select and batch edits, undo/redo), FL-lite pitch preview, MIDI import.
- **Mixer**: faders/pan/M/S, sends S1–S4, master, live meters, built-in effect chain with parameter panel, aux returns.
- **Project**: schema-v3 JSON, New/Open/Save/Save As/recent, dirty tracking, autosave and crash recovery, global undo, WAV/FLAC/MIDI export, VST3 scan/load/state persistence/blacklist.
- **Recording**: MIDI and multi-track audio input, punch, count-in, monitoring/gain, record-arm, take management.
- **UI**: Arrangement/Session views plus Mixer/Steps/Piano editors; categorised menus (File/View/Recording/Instruments/Tracks/Help, F1 quick start); compact transport row.

### Build and test
```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure   # 315/315
```

### Release package and installer
```powershell
powershell -ExecutionPolicy Bypass -File scripts/package-release.ps1 -Version 0.5.1
powershell -ExecutionPolicy Bypass -File scripts/build-installer.ps1 -Version 0.5.1   # requires Inno Setup 6
powershell -ExecutionPolicy Bypass -File scripts/verify-package.ps1 -PackagePath dist/PRW-0.5.1-win64 -Version 0.5.1
```
- Output: `dist/PRW-0.5.1-win64/`, `dist/PRW-0.5.1-win64.zip`, `dist/PRW-0.5.1-setup.exe`
- 0.5.1 zip: 357,844,220 B, SHA256 `9574F82A1AD2872591F9F3DA559256A6C51A859412E55AD11124F52CD9A502D3`
- 0.5.1 setup: 321,754,793 B, SHA256 `06F509C7BBE7CD7137E6640BD867CA46B644DCA3958E876488E75BC278593629`
- Bundled VST3: pass `-Vst3Source <folder>` or place `.vst3` bundles under `Assets/vst3`; the installer copies them to the per-user VST3 folder.

### Dependencies and sounds
```powershell
powershell -ExecutionPolicy Bypass -File scripts/fetch-soundfonts.ps1             # required: GeneralUser GS
powershell -ExecutionPolicy Bypass -File scripts/fetch-soundfonts.ps1 -IncludeSynth  # optional: FreePats CC0 synth pack
powershell -ExecutionPolicy Bypass -File scripts/fetch-soundfonts.ps1 -IncludeErhu   # optional: CC0 erhu
```
- Sound resources are not tracked in git; run the scripts after cloning (pinned commits + SHA-256).
- Dependencies: FluidSynth 2.6.3, sfizz 1.2.3, ASIO SDK 2.3.4 (`-DPRW_ENABLE_ASIO=OFF` builds WASAPI-only).
- Licences and sources: `docs/licenses.md`.

### Docs
- Bilingual manual: `docs/USER_GUIDE.md`
- Beginner guide: `docs/USER_GUIDE_BEGINNER.md`
- QA checklist: `docs/QA_CHECKLIST.md`
- Changelog: `CHANGELOG.md`
- Sound lists: `docs/AVAILABLE_SOUNDS.md`, `docs/INSTALLED_SOUNDS.md`

### License
GNU Affero General Public License v3.0 or later (AGPL-3.0-or-later); see `LICENSE` and `docs/licenses.md`. JUCE is used under its AGPLv3 open-source option.
