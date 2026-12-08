# PRW QA Checklist (0.5.1)

## Build and automated tests
- [ ] `cmake -S . -B build -G "Visual Studio 17 2022" -A x64`
- [ ] `cmake --build build --config Debug`
- [ ] `ctest --test-dir build -C Debug --output-on-failure` (315/315 baseline)
- [ ] `cmake --build build --config Release`
- [ ] `ctest --test-dir build -C Release --output-on-failure`

## Release package
- [ ] `powershell -ExecutionPolicy Bypass -File scripts/package-release.ps1 -Version 0.5.1` completes and its built-in `verify-package.ps1` step reports `PASSED`.
- [ ] `powershell -ExecutionPolicy Bypass -File scripts/verify-package.ps1 -PackagePath dist/PRW-0.5.1-win64 -Version 0.5.1` passes (files, PE, version).
- [ ] Portable `PRW.exe` starts and closes; `README.txt` lists the runtime DLLs and soundfonts.

## Menu / UI (2026-12-05)
- [ ] Top menus `File` / `View` / `Instruments` / `Recording` / `Tracks` / `Help` each open their dropdown; items open the correct dialogs/views.
- [ ] `Help → Quick Start` and `F1` open `USER_GUIDE_BEGINNER.md`; `Help → User Guide` opens `USER_GUIDE.md`; `Open Docs/Log Folder` works; `About PRW...` shows version/license.
- [ ] Transport row shows `Play` / `Record` / `Tempo` / `Click` / `Count-in` / `Input` + position readout; editing `Tempo` changes speed and persists in the project.
- [ ] Arrangement shows the "markers only" ruler hint and a moving playhead; dragging a clip does not change sound (expected) while Piano/Session/Steps still play.

## UI feedback regression (2026-12-05)
- [ ] No mojibake: the Piano/editor track selector shows readable ASCII text (no `â□?`), and no other UI label is garbled.
- [ ] The shipped `PRW.exe` shows the five menus `File` / `View` / `Recording` / `Instruments` / `Tracks` and not the old flat top-button row.
- [ ] Session has a visible `Arrangement | Session` switcher or `← Arrangement` control; one click returns to Arrangement.
- [ ] Session shows track column headers (name + instrument), scene row headers with launch/stop, and an empty-slot hint; hovering a cell explains its action.
- [ ] Clicking different demo Session clips produces audibly different instruments/parts (not the same piano sound).
- [ ] The Piano track selector includes the current instrument and matches the Session/Arrangement track.
- [ ] `File → Examples ▸` is discoverable and lists both example titles; a missing folder error shows the searched paths.

## Arrangement follow, colours and pitch preview (2026-12-06)
- [ ] Stop the transport, drag the horizontal scrollbar or scroll the wheel to the right: the view stays put (no snap back to the playhead).
- [ ] Play from bar 1, manually scroll right, then keep playing: the view is not pulled back to the left; auto-follow resumes only when the playhead passes the right edge.
- [ ] `View → Follow Playhead` toggles follow; stopped/manual scrolling is never overridden.
- [ ] `Tracks → Track Manager... → Colour...` offers 16 preset swatches and a custom colour picker; the chosen colour appears in the Arrangement header/clip, Mixer strip and Session column.
- [ ] `Reset to Auto/Group` restores group colour; colour survives Save → reopen and undo/redo.
- [ ] Import the Winter example: both Harpsichord tracks use program 6; pitched parts show note contours inside Arrangement clips and a header pitch ruler with C2/C4/C6 marks.
- [ ] `View → Note Preview in Clips` and `View → Track Pitch Ruler` toggle the preview; tracks with no pitched data show `no pitch data` instead of fake notes.
- [ ] Zoom/scroll/drag clips after enabling preview: note blocks stay aligned to the clip; 100% and 150% DPI look correct.

## Open-source sounds and 4OSC (2026-12-06)
- [ ] `scripts/fetch-soundfonts.ps1 -IncludeSynth` downloads all FreePats CC0 SF2 banks, verifies SHA-256, and `Instruments → Browse Presets...` lists them.
- [ ] `scripts/fetch-soundfonts.ps1 -IncludeGmBanks` downloads FluidR3_GM and MuseScore_General, verifies SHA-256, and both banks load.
- [ ] `Instruments → Synth (4OSC)...` applies each built-in preset on a track; playback produces the expected timbre.
- [ ] `Apply & Edit` opens parameter sliders; changes are audible and persist after Save → reopen and undo/redo.
- [ ] Switching a track between 4OSC and an SF2/SFZ instrument removes the previous instrument (no double sound).
- [ ] `Help → Available Sounds...` opens `AVAILABLE_SOUNDS.md`; the release package contains it at the root.
- [ ] `Help → Installed Sounds...` opens `INSTALLED_SOUNDS.md`; it lists only installed/built-in sounds, with Summary counts, family-sorted table, and A-Z name index; the release package contains it at the root.
- [ ] `scripts/generate-sound-list.ps1` reports every installed SF2 preset plus all built-in 4OSC presets, with license/source/status columns.
- [ ] Optional GM banks not installed still appear in the list as `optional / not installed` and do not block startup.

## Experience regression (0.5.1, 2026-12-07)
- [ ] `View → Language: 中文 / English` toggles the UI language immediately; the choice persists after restart; the project file is unaffected.
- [ ] `View → UI Scale` 100% / 125% / 150% / 200% resizes the layout without clipping (menu, transport, Arrangement headers, Mixer, Steps, Piano); the choice persists.
- [ ] `View → Preferences...` opens; changing language / UI scale / autosave interval / VST3 folders persists; `Scan VST3 on startup` toggles; `Add VST3 Folder...` and `Open Soundfont Folder` work.
- [ ] `Preferences → Audio Device...` opens the device selector and can switch device / sample rate / buffer; audio still plays afterwards.
- [ ] Bottom status bar shows runtime status; a triggered error shows `Error: ...` and is also appended to `PRW.log`.
- [ ] `Space` toggles play/stop; `Tab` moves focus with a visible focus ring; view/transport controls expose accessibility descriptions.
- [ ] `File → Import Audio Clip...` imports a WAV/FLAC onto the selected track at the playhead; it plays back in Arrangement; when the project is saved the audio is copied into `Assets/Audio`.
- [ ] `File → Locate Missing Assets...` reports "No missing audio assets." when all present, and relinks a deliberately moved audio file.
- [ ] `Tracks → Batch Edit Selected Tracks...` sets group/colour on Ctrl/Shift-selected tracks and deletes selected tracks; cancel leaves them untouched.

## Packaging and installer
- [ ] `powershell -ExecutionPolicy Bypass -File scripts/package-release.ps1 -Version 0.5.1`
- [ ] `dist\PRW-0.5.1-win64\PRW.exe` launches with DLLs and soundfonts.
- [ ] `powershell -ExecutionPolicy Bypass -File scripts/build-installer.ps1 -Version 0.5.1`
- [ ] Setup installs, creates shortcuts, uninstalls cleanly.
- [ ] With `redist\vc_redist.x64.exe` present, missing VC runtime is installed silently.

## VST3 auto-install and configuration
- [ ] Setup task "Install bundled VST3" copies `vst3\*.vst3` into `%LOCALAPPDATA%\Programs\Common\VST3`.
- [ ] Setup task "Configure PRW VST3 search folders" writes `%APPDATA%\PRW\vst3.json`.
- [ ] `Instruments → Load VST3...` scans shared/Local/Roaming/portable folders.
- [ ] `Install...` copies a selected `.vst3` bundle into the per-user VST3 folder and it appears after rescan.
- [ ] `Folders...` adds and persists a custom search folder.
- [ ] Loaded plugin: editor opens, bypass toggles, remove works.
- [ ] Load plugin → change a parameter/preset → Save → reopen: plugin is recreated, parameter/internal state and bypass are preserved (requires the plugin installed).
- [ ] After a plugin parameter edit, autosave/Recover and `Ctrl+Z`/`Ctrl+Y` keep the plugin state.

## Project and recovery
- [ ] New → edit Arrangement/Session/Steps/Piano/Mixer/instrument → Save As → reopen: state matches.
- [ ] Dirty `*` appears; Save clears it.
- [ ] Close with unsaved changes prompts Save / Discard / Cancel.
- [ ] 30 s autosave creates snapshots under `%APPDATA%\PRW\Autosave`.
- [ ] Kill the process, relaunch: `Recover` restores the latest snapshot.
- [ ] `Ctrl+Z` / `Ctrl+Shift+Z` / `Ctrl+Y` undo/redo whole-project changes.

## Piano, MIDI import and examples
- [ ] Piano track selector switches tracks; edits materialise into playable MIDI clips.
- [ ] Dragging a piano note's right edge resizes its length; the length persists through Save → reopen.
- [ ] Track notes persist through Save → reopen and undo/redo.
- [ ] `File → Import MIDI...` imports a `.mid`; tracks, GeneralUser GS programs, tempo and notes are created.
- [ ] `File → Examples ▸` loads Vivaldi *Winter* Mvt. I (complete) and Glinka *Ruslan and Lyudmila* Overture (complete); Play loops the full piece.
- [ ] `Assets/examples/manifest.json` SHA256 matches both MIDI files; `Tests/ExamplesTests` passes.
- [ ] `docs/USER_GUIDE_BEGINNER.md` steps can be followed without prior DAW knowledge (menu map matches the app).

## Instruments and audio
- [ ] **Preset persistence regression:** `Instruments → Browse Presets...` apply `0:47 Timpani` to a track → Play (hears Timpani) → Stop → Play again (still Timpani) → Save → reopen (still Timpani).
- [ ] GeneralUser GS loads; `Instruments → Browse Presets...` piano/strings/flute/sitar apply and sound.
- [ ] `Instruments → Catalog...` missing entry prompts for file location.
- [ ] `-IncludeErhu` installs erhu; five catalog entries load and sound.
- [ ] `Instruments → Articulation Map...` keyswitch/velocity boundaries/strength update Piano/Steps visualization.
- [ ] MIDI/audio input, monitor, gain, arm, punch, count-in, takes.
- [ ] Export WAV/FLAC/MIDI with range/track/sample-rate; cancel works.
