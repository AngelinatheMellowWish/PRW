# Changelog

All notable changes to PRW are documented here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project uses
[Semantic Versioning](https://semver.org/).

> Earlier releases (0.1.0–0.2.x) predate this changelog; see `git log` and the
> `HANDOFF-2026-12-*.md` / `docs/dev-log/` history for details.

## [0.5.1] - 2026-12-07

### Added
- First-pass Chinese localisation: `Assets/i18n/zh.json` (356 entries), `View → Language`,
  persisted to `%APPDATA%/PRW/settings.json`; standalone dialogs, MainComponent dialogs,
  Arrangement/Session/Mixer/Steps view labels and tooltips, About/Help text, runtime
  transport button states, and `Localisation::loadTranslationsFrom(File)`.
- `View → UI Scale` 100/125/150/200%, persisted and restored at startup.
- Bottom status bar showing runtime status and `Error: ...`; `showProjectError` also writes
  to the app log; project/transport readouts and common `AppRuntime` errors localised.
- Accessibility: titles/descriptions on the main views, explicit focus order for
  menu/transport/view buttons, Space toggles playback, focus rings on the custom views,
  and descriptions on the main transport/view controls.
- Preferences (View → Preferences): audio device info, soundfont folder, language,
  UI scale, VST3 auto-scan/search folders, an **Audio Device...** selector
  (`AudioDeviceSelectorComponent`, editable device/sample-rate/buffer) and an
  **Autosave interval** setting persisted in `settings.json`.
- `PrwLookAndFeel`: dark colour scheme with consistent button hover/focus/disabled states
  and themed combo/menu/slider/editor colours.
- Arrangement view vertical scrolling (mouse wheel + vertical scrollbar).
- `Tests/AudioRegressionTests.cpp`: offline render is non-silent, deterministic across
  independent runs, and responds to MIDI content.

### Notes
- P1 completion: automation (track volume/pan, effect/synth parameters), track group
  batch editing, 4OSC presets with Program Change, audio clip playback.
- Tests: **315/315** (Debug).
- Fully local product: online auto-update and cloud crash reporting are out of scope.
- Release artifacts: `PRW-0.5.1-win64.zip` and `PRW-0.5.1-setup.exe` (SHA-256 in README).
- 2026-12-08: user guides (`USER_GUIDE.md`, `USER_GUIDE_BEGINNER.md`) and `QA_CHECKLIST.md` synced to the
  0.5.1 feature set; package and installer rebuilt with the updated docs (new hashes in README).

## [0.5.0] - 2026-12-06

### Added
- Automation model and write mode, graphic automation lanes.
- Track multi-select and batch M/S/A/Group/Colour/Delete; cross-view group collapse.
- 4OSC: 30 CC0 presets, search, reset, parameter automation,
  MIDI Program Change → preset.
- Optional Karoryfer Cowsynth (CC0) download; Surge XT / Dexed licence audit.

## [0.4.0] - 2026-12-06

### Added
- Built-in 4OSC synth with presets and full `stateXml` persistence.
- FreePats CC0 synth SF2 pack; optional MIT GM banks (FluidR3_GM, MuseScore_General).
- Generated `docs/AVAILABLE_SOUNDS.md` / `INSTALLED_SOUNDS.md`, shipped in releases.

### Notes
- Debug/Release tests: 296/296.

## [0.3.2] - 2026-12-06

### Added
- Playback-only Arrangement auto-follow with a manual-scroll hold.
- MIDI import channel→program backfill and `(channel, program)` track splitting.
- Per-track custom colours (presets + colour picker).
- FL-lite pitch preview inside clips and a track pitch ruler.

### Fixed
- Arrangement clips no longer draw over the track headers when scrolled.

### Notes
- Debug/Release tests: 294/294.

## [0.3.1] - 2026-12-06

### Fixed
- Arrangement clip trimming/clipping to the timeline region.

## [0.3.0] - 2026-12-05

### Added
- Categorised Help menu (Quick Start/F1, guides, docs/log folders, About).
- Session `< Arrangement` return, `Stop All`, scene launching, track column headers.
- Different default GM timbres for demo tracks.
- Complete public-domain example MIDI (Vivaldi "Winter" Mvt. I, Glinka "Ruslan"
  Overture) with source/licence/SHA-256 manifest.
