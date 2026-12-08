# PRW 许可审计（License Audit）

- 日期：2026-12-01
- 目标：确认 PRW（拟以 GPLv3/AGPLv3 开源发布）所用依赖与音频素材的许可证，并明确可否再分发。
- 规则：**未亲自阅读许可原文的条目一律标记为「待核验」，不得据此宣称合规。**

---

## 1. 代码依赖（已核验）

| 依赖 | 版本/来源 | 许可 | 再分发 | 合规动作 | 来源 URL |
|---|---|---|---|---|---|
| JUCE | juce-framework/JUCE | AGPLv3 / 商业双授权 | 是（AGPLv3 条款下） | 组合作品须按 AGPLv3 发布，或购买 JUCE 商业授权 | https://raw.githubusercontent.com/juce-framework/JUCE/master/LICENSE.md |
| Tracktion Engine | Tracktion/tracktion_engine | GPLv3+ / 商业双授权 | 是（GPLv3 条款下） | 以 GPLv3 使用，保留版权与许可 | https://raw.githubusercontent.com/Tracktion/tracktion_engine/master/LICENSE.md |
| FluidSynth | FluidSynth/fluidsynth | LGPL-2.1+ | 是 | 动态链接，附 LGPL 文本与源码获取说明 | https://raw.githubusercontent.com/FluidSynth/fluidsynth/master/LICENSE |
| sfizz | sfztools/sfizz | BSD-2-Clause | 是 | 保留版权声明、许可文本与免责声明 | https://raw.githubusercontent.com/sfztools/sfizz/develop/LICENSE |
| Steinberg VST3 SDK | steinbergmedia/vst3sdk | MIT | 是 | 保留版权与许可声明（2025 起改为 MIT） | https://raw.githubusercontent.com/steinbergmedia/vst3sdk/master/LICENSE.txt |
| Steinberg ASIO SDK | 2.3.4（2025-10-15） | 双许可：GPLv3 / 专有 | 是（GPLv3 条款下；本项目采用 GPLv3 开源变体，构建期仅取头文件） | 本项目按 AGPLv3 发布，GPLv3 的 ASIO 变体向上兼容；构建只需 `common/asio.h`、`common/iasiodrv.h` 等头文件，不随包分发 SDK | https://www.steinberg.net/developers/asiosdk-open/ |
| Catch2 | catchorg/Catch2 | BSL-1.0 | 是（仅测试） | 保留许可 | https://github.com/catchorg/Catch2 |

### 1.1 随包分发的运行时 DLL（FluidSynth 2.6.3 预编译包）

| 文件 | 版本/来源 | 许可 | 再分发 | 合规动作 | 来源 URL |
|---|---|---|---|---|---|
| libfluidsynth-3.dll | FluidSynth 2.6.3（win10-x64-cpp11） | LGPL-2.1+ | 是（动态链接） | 附 LGPL 全文与源码获取/书面 offer | https://github.com/FluidSynth/fluidsynth/blob/master/LICENSE |
| SDL3.dll | SDL 3（FluidSynth 预编译包附带） | zlib | 是 | 保留版权与许可声明 | https://github.com/libsdl-org/SDL/blob/main/LICENSE.txt |
| sndfile.dll | libsndfile（FluidSynth 预编译包附带） | LGPL-2.1+ | 是（动态链接） | 附 LGPL 全文与源码获取/书面 offer | https://github.com/libsndfile/libsndfile/blob/master/COPYING |
| sfizz.dll | sfizz 1.2.3（win64 预编译） | BSD-2-Clause | 是 | 保留版权与许可文本；构建经国内镜像 `ghfast.top` 下载并 SHA-256 校验 | https://github.com/sfztools/sfizz |

> 完整的 LGPL 文本与书面源码获取 offer 将随安装包分发（M7）。

---

## 2. 关键合规结论

### 2.1 协议定稿：AGPLv3（2026-12-02 决策）

- 决策：PRW 以 **AGPLv3**（`AGPL-3.0-or-later`）发布，全文见仓库根 `LICENSE`。
- 原因：JUCE 开源授权为 **AGPLv3**（非 GPLv3），组合作品须整体受 AGPLv3 约束；采用开源授权无需购买 JUCE 商业授权。
- 兼容性：Tracktion Engine（GPLv3+）与 AGPLv3 组合无冲突；ASIO SDK 采用其 **GPLv3 开源变体**，同样兼容。
- 后续动作：源码文件头统一写 `SPDX-License-Identifier: AGPL-3.0-or-later`（M7 打包前完成）。
- 该决策已同步到设计规格 §15/§16 与 README。

### 2.2 其他依赖

- Tracktion Engine（GPLv3+）：与 AGPLv3 组合无冲突（AGPLv3 为其超集方向）。
- FluidSynth（LGPL-2.1+）：动态链接即可，满足 LGPL 要求；附许可与源码获取方式。
- sfizz（BSD-2）：宽松许可，仅需保留声明。
- VST3 SDK（MIT）：宽松许可，保留声明。
- 音频素材：**各自许可**，必须逐个核验，仅收录允许再分发者。

---

## 3. SoundFont / 采样素材（待核验）

> 以下为候选清单。**在阅读官方许可原文前，全部状态视为「待核验，禁止随安装包分发」**。
> 核验完成后把 `状态` 改为「可再分发 / 仅本地使用 / 禁止」，并附证据 URL。

### 3.1 GM 综合音色库

| 素材 | 覆盖 | 许可（待核验） | 可再分发 | 来源 URL | 状态 |
|---|---|---|---|---|---|
| GeneralUser GS | GM 全套（含鼓组、弦乐/管乐/民族） | GeneralUser GS License v2.0（自定义宽松许可） | 是（许可明确允许用于软件项目与修改） | https://raw.githubusercontent.com/mrbumpy409/GeneralUser-GS/main/documentation/LICENSE.txt | **已核验**（注：作者声明部分采样来源不完全可追溯） |
| FluidR3_GM | GM 全套 | 待核验 | 待核验 | 见上游发布页 | 待核验 |

**已随包分发的 GeneralUser GS 文件（2026-12-03）**

- 文件：`Assets/soundfonts/GeneralUser-GS.sf2`
- 大小：`32,319,396` 字节
- SHA-256：`9575028C7A1F589F5770FCCC8CFF2734566AF40CD26ED836944E9A5152688CFE`
- 来源（固定 commit）：`https://raw.githubusercontent.com/mrbumpy409/GeneralUser-GS/97049183643d5fc5a9322a69c5b09efb667c6c3a/GeneralUser-GS.sf2`
- 许可全文：`Assets/soundfonts/GeneralUser-GS-LICENSE.txt`（同 commit 的 `documentation/LICENSE.txt`）
- 发布包会同时携带 SF2 与许可文本；音乐作品可商用，软件再分发遵循 GeneralUser GS License v2.0。
| MuseScore_General (.sf3) | GM 全套 | 待核验（第三方描述称 MIT，未见官方原文） | 待核验 | 官方仓库未能定位（musescore/MuseScore_General 404） | 待核验 |

**测试夹具（FluidSynth 单元测试）**

| 素材 | 覆盖 | 许可 | 可再分发 | 来源 URL | 状态 |
|---|---|---|---|---|---|
| Vintage Dreams Waves v2.0（`VintageDreamsWaves-v2.sf2`，314640 字节，SHA256 `52132B2B83994F0067D3A66B93B4F1B67D53FF8C0D3BE90D39F23F92B4585CDD`） | FluidSynth 渲染测试 | Freeware（Ian Wilson, 1996） | 是（须不修改/不转换格式，并随附版权声明，见 `Assets/test/COPYRIGHT.txt`） | https://github.com/FluidSynth/fluidsynth/blob/v2.6.3/sf2/VintageDreamsWaves-v2.sf2 | **已核验**（2026-12-01，仓库副本保持原始文件名与字节） |

### 3.2 管弦 / 拨弦 / 键盘弦乐

| 素材 | 覆盖 | 许可（待核验） | 可再分发 | 来源 URL | 状态 |
|---|---|---|---|---|---|
| Sonatina Symphonic Orchestra | 管弦（含弦乐组） | Creative Commons Sampling Plus 1.0 | 是（需遵循 CC Sampling+ 条款） | https://raw.githubusercontent.com/peastman/sso/master/LICENSE | **已核验** |
| VSCO 2 Community Edition | 管弦/民族 | 待核验 | 待核验 | 上游发布页 | 待核验 |
| Salamander Grand Piano | 钢琴 | 待核验 | 待核验 | 上游发布页 | 待核验 |
| University of Iowa MIS | 多种乐器采样 | 待核验 | 待核验 | 上游发布页 | 待核验 |
| Philharmonia Orchestra samples | 管弦 | 待核验 | 待核验 | 上游发布页 | 待核验 |

### 3.3 中国民族弦乐

| 素材 | 覆盖 | 许可（待核验） | 可再分发 | 来源 URL | 状态 |
|---|---|---|---|---|---|
| 二胡（sfzinstruments/aliexpress-erhu，SFZ） | 二胡（长音/短音/sul tasto/重音） | CC0-1.0 | 是 | https://github.com/sfzinstruments/aliexpress-erhu | **已核验**（含 Samples/Programs） |
| 中胡 / 板胡 | 民族拉弦 | 待核验 | 待核验 | 待收集（可尝试 sfzinstruments 组织） | 缺口 |
| 古筝 / 琵琶 / 扬琴 | 民族弹拨 | 待核验 | 待核验 | 待收集 | 缺口 |
| 中阮 / 柳琴 / 箜篌 | 民族弹拨 | 待核验 | 待核验 | 待收集 | 缺口 |

> 若最终无可商用开源的民族弦乐音色：先用合成/物理建模占位（代码许可干净），并在 UI 中标注「合成占位音色」，避免误用未授权采样。

### 3.4 调研结论（截至 2026-12-01）

**可立即纳入测试/打包（已核验）**

- **GeneralUser GS** — GM 全套（261 音色 + 13 鼓组），GS/GM 兼容，FluidSynth 原生友好；自定义宽松许可，允许用于软件项目与修改。注意作者声明部分采样来源不可完全追溯。已随包分发 SF2 + 许可全文（§3.1），用于钢琴、弦乐、管乐与部分民族/拨弦音色。
- **Sonatina Symphonic Orchestra** — 管弦弦乐组（小提琴/中提琴/大提琴/低音提琴等）SFZ；CC Sampling Plus 1.0。（§3.2）
- **sfzinstruments/aliexpress-erhu** — 二胡 SFZ，CC0-1.0，含长音/短音/sul tasto/重音；证明可找到合规开源民族弦乐样本。（§3.3）

**仍需逐个核验（不得直接打包）**

- FluidR3_GM：许可未从官方原文确认。
- MuseScore_General：官方仓库暂未定位，第三方称 MIT，待官方原文确认。
- 中胡/板胡/古筝/琵琶/扬琴/中阮/柳琴/箜篌：尚未找到可核验的开源音色，暂列缺口。
- Salamander / Iowa MIS / Philharmonia / VSCO 2：候选，需按各官方许可确认。

**下一步**

1. 用 `sfzinstruments` 组织继续找民族弹拨（古筝/琵琶等）。
2. 优先让 M4 的 `StringCatalog` 只收录「已核验」条目，其余标记 `redistributable=false`。
3. 二胡可直接作为第一个真实民族弦乐测试样本。

---

## 4. 发布合规流程

1. 每个依赖/素材登记：名称、版本、许可、来源 URL、是否可再分发。
2. 安装包内附 `THIRD_PARTY_LICENSES.txt` 与各许可全文。
3. FluidSynth 以动态库分发，附源码获取说明。
4. 音色素材仅打包「可再分发」条目；其余由用户自行导入。
5. 发布前由维护者复核本文件，任何「待核验」都不得进入安装包。

---

## 5. 资源获取与校验（2026-12-04）

`Assets/soundfonts/` 下的二进制资源不纳入 git（见 `.gitignore`），新 clone 后运行：

```powershell
powershell -ExecutionPolicy Bypass -File scripts/fetch-soundfonts.ps1
# 可选：同时下载二胡（约 80 MB）
powershell -ExecutionPolicy Bypass -File scripts/fetch-soundfonts.ps1 -IncludeErhu
```

- GeneralUser GS：固定 commit `97049183643d5fc5a9322a69c5b09efb667c6c3a`，下载后校验 SHA-256 `9575028C7A1F589F5770FCCC8CFF2734566AF40CD26ED836944E9A5152688CFE`，并保存同 commit 的 `documentation/LICENSE.txt`。
- 二胡：固定 commit `6615047b2fd06126877483e97b8bb4af9d00b080`（`sfzinstruments/aliexpress-erhu`，CC0-1.0）；脚本解压到 `Assets/soundfonts/erhu/`，`catalog.json` 直接引用 `Programs/02-erhu_long.sfz` 等四个奏法程序（样本路径相对 `Programs/`）。
- 发布脚本会在缺少 GeneralUser GS 时给出警告，并自动打包已获取的 `soundfonts/erhu/`。
- VST3：安装程序可把随包 `vst3/` 复制到系统 VST3 目录。任何随包 VST3 必须在 `docs/licenses.md` 登记来源/许可/再分发结论；未核验的插件不得放入 `Assets/vst3` 或发布包。

---

## 6. 2026-12-06 新增开源音色与内置 4OSC

### 6.1 FreePats 合成器包（CC0-1.0）

- 来源：https://freepats.zenvoid.org/
- 形式：SF2（每个音色一个文件），放在 `Assets/soundfonts/synth/<bank>/`，由
  `scripts/fetch-soundfonts.ps1 -IncludeSynth` 下载，固定 GitHub release URL + SHA-256。
- 许可：每个音色页明确标注 **Creative Commons CC0 1.0**；随包保留原始 `LICENSE.txt`/`README.txt`。
- 已接入：Lately Bass、Synth Bass 1/2、Synth Strings 1/2、Synth Brass 1/2、
  Synth Lead（Square/Calliope/Fifths/Bass+Lead）、Synth Pad（New Age/Sweep/Choir/Bowed）、
  Synth FX（Crystal/Soundtrack/Sci-Fi/Goblins）、FM Piano 1/2。
- 注意：只使用 FreePats 的**单个 CC0 音色页**；不要误用 FreePats General MIDI 整套
  （GPLv3 + special exception）。

### 6.2 MIT GM 音色库（可选下载）

| 音色库 | 许可 | 文件 | 来源 |
|---|---|---|---|
| FluidR3_GM | MIT | FluidR3_GM.sf2（148,398,306 B） | https://github.com/pianobooster/fluid-soundfont |
| MuseScore_General | MIT | MuseScore_General.sf2（215,614,036 B） | https://download.musescore.com/pub/musescore/soundfont/MuseScore_General/ |

- 两者均保留 MIT 版权/许可文本；FluidR3 原始作者 Frank Wen，MuseScore_General 由
  S. Christian Collins 适配。
- `scripts/fetch-soundfonts.ps1 -IncludeGmBanks` 下载到 `Assets/soundfonts/gm/`，校验 SHA-256。
- 体积较大，作为可选下载；未安装时 catalog 标记 `optional / not installed`。

### 6.3 内置 4OSC 合成器

- 使用 Tracktion Engine 自带 `FourOscPlugin`（GPLv3+ / commercial），不额外引入第三方音色。
- 内置预设 `Assets/synth/presets.json` 为 PRW 自制，许可 **CC0-1.0**；参数通过 FourOsc
  automatable parameters 应用，工程保存完整 `stateXml`。
- 4OSC 不依赖外部采样；`Instruments → Synth (4OSC)...` 可选择预设并编辑参数。

### 6.4 完整音色清单

- `docs/AVAILABLE_SOUNDS.md`：由 `PRW_SoundList` 扫描 catalog、已安装 SF2 预设和 4OSC 预设生成；
  发布包内复制为 `AVAILABLE_SOUNDS.md`，`Help → Available Sounds...` 可打开。
- 清单列包含名称、家族、引擎、许可、来源、路径/预设、随包/可选、安装状态。

---

## 7. 可选开源 VST3 合成器审计（2026-12-06）

结论：**不默认随安装包分发**；用户可自行安装，或用 `scripts/package-release.ps1 -Vst3Source <folder>`
/ `Assets/vst3` 生成带插件的可选包。默认安装包不包含第三方合成器二进制或工厂预设。

| 插件 | 代码许可 | 预设/内容许可 | P1 处理 |
|---|---|---|---|
| Surge XT | GPL-3.0-or-later | 工厂预设/第三方内容需逐包审计；不能默认整包再分发 | 可选安装；不默认打包 |
| Dexed | GPL-3.0；msfa 组件 Apache-2.0 | DX7 SYX/工厂 cart 许可混杂，不能默认整包再分发 | 可选安装；不默认打包 |

### 约束
- 不把 Surge XT / Dexed 的工厂预设或第三方预设放入 `Assets/vst3`。
- 如未来提供随包插件，必须固定版本/来源、附完整许可证与对应源码获取方式。
- 插件托管仍在主进程；扫描已子进程隔离并提供停滞超时（20 s 无进度 / 300 s 总超时）。
- 插件状态 Save/Load Preset 已支持，用户自带预设可保存为 `.prwvstpreset`/`.xml`。

### 可选安装方式
1. 用户从官方渠道安装 VST3。
2. 或在 `Assets/vst3/` 放入自己的 `.vst3` bundle。
3. 打包：`powershell -ExecutionPolicy Bypass -File scripts/package-release.ps1 -Vst3Source "C:\path\to\vst3"`
4. 安装器会把 `vst3/` 复制到用户 VST3 目录。

---

## 8. 依赖版本锁定与 CVE 审计（2026-12-07）

所有依赖通过 `cmake/Dependencies.cmake` 固定到具体 commit/tag，并使用 SHA-256
校验（FetchContent `URL_HASH` 与二进制下载均校验）。

| 依赖 | 固定版本 | 校验值（SHA-256 / commit） |
|---|---|---|
| Catch2 | v3.5.2 | `269543a49eb76f40b3f93ff231d4c24c27a7e16c90e47d2e45bcc564de470c6e` |
| JUCE | commit `19edd538429c93d277bf95b55aaa7e3eb545f951` | `5be3406ca3c7e4e757b1ca4d8e9083024563ce05a3a675597adadbcc8f334e82` |
| Tracktion Engine | commit `0a5f4e6a5f53d09c89b414a44386a12df7fa1ec6` | `06536e8d5d68a22100bab0c8db59402638eded4b7c7decce19d71b511d587238` |
| FluidSynth 预编译 | 2.6.3 win10-x64-cpp11 | `5522023a247de0e7d27c7678733d5abe7a591ef3b5fa400a520b8b50e0ae3791` |
| sfizz 预编译 | 1.2.3 win64 | `7431cbe9b7f2e71a9ff4b12fbbe82c766dbf75b1eedecca627e7506cb06a9fcc` |
| ASIO SDK | 2.3.4（2025-10-15） | `d5ebf0c20dd2c5f43771fd0c1418f4b361bf52434ee670097cfa6b3a335e2eca` |
| GeneralUser GS SF2 | 固定 commit `9704918...` | `9575028C7A1F589F5770FCCC8CFF2734566AF40CD26ED836944E9A5152688CFE` |

**CVE / 安全公告**

- 目前**未集成自动化 SCA / CVE 扫描**；发布前须人工核对上游安全公告，至少覆盖：
  JUCE、Tracktion Engine、FluidSynth（含随包 SDL3、libsndfile）、sfizz、ASIO SDK。
- 依赖升级时同步更新本表与 `cmake/Dependencies.cmake` 的固定值/校验值，
  并在 `CHANGELOG.md` 记录。
- ASIO SDK 仅构建期取头文件，不随包分发；FluidSynth 以动态库分发并附 LGPL 源码获取说明。


