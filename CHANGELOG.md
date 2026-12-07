# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]
### Added
- **Scale Converter Tool**: Added a utility program in `/helpers` that converts scale masks between any N-EDO systems using closest pitch matching. Enables accurate bidirectional conversion between any EDO values (e.g., 24-EDO to 53-EDO). Features startup menu for file input or manual entry, error handling, debug logging, and output formatted for ScaleDefs.cpp integration. Added modern web-based GUI with real-time preview, visual progress bars, and one-click actions. Works offline in any browser with no dependencies.
- **Module Template**: Complete template package for creating new VCV Rack 2 modules based on PolyQuanta architecture.
- **Just intonation and historical temperaments**: PolyQuanta's Tuning menu has built-in Pythagorean, 5-limit just, Otonal 8–16, Utonal 16–8 and Odd harmonics tunings, and quarter-comma meantone, Werckmeister III and Vallotti temperaments. Root moves the whole tuning, so a just major scale with Root D is just major on D, and the 12-note ones work with the 12-EDO scales, so Pythagorean with Major plays Pythagorean major.
- **Scala scale files**: PolyQuanta's Tuning menu can import a Scala (.scl) scale file, which then plays like the built-in just tunings: Root moves it, the scale carries over, and the patch keeps the tuning, so it loads without the file. The Tuning menu shows the file's description, or its name when it has none. A file that can't be used shows why, and the tuning stays as it was.

### Changed
- **One Tuning menu**: PolyQuanta's "Tuning system", "EDO" and "TET presets (non-octave)" menus are now one Tuning menu, before Root and Scale, with EDO, Non-octave, Just intonation and Historical temperaments submenus. Its header names the tuning playing, such as "12-EDO (100.00¢)" or "Bohlen-Pierce". Tunings that repeat at an interval other than the octave are now called non-octave rather than TET, which musicians also use for EDOs. Patches saved by earlier versions with a non-octave tuning load with Carlos Alpha.
- **Corrected non-octave tunings**: Carlos Alpha, Beta and Gamma now use the step sizes that best fit their pure fifths and thirds, as published, instead of exactly 9, 11 and 20 steps per pure fifth, so Alpha's notes are about 2 cents lower five octaves up, and Golden Ratio and the Fibonacci tunings divide the exact golden ratio instead of 1.618.
- **PolyQuanta uses less CPU**: PolyQuanta's CPU use no longer grows with the size of the tuning or the gaps in the scale. With 16 channels at 48 kHz, every quantizer setting now takes under 2% of one CPU core, also in 120-EDO with a sparse scale.
- **Scales always keep a note**: PolyQuanta's scale can no longer be left empty. "Clear All Notes" is now "Clear to Root" and leaves only the root, and in the Scale menu the last ticked note under Degrees, and Invert Selection while every note is ticked, are greyed out with the reason. A patch whose scale has no notes plays every note. When the scale has the wrong number of notes, the Degrees menu shows every note ticked, which is what plays.
- **PolyQuanta's menus stay open**: Clicking a setting in PolyQuanta's right-click menus, or in its knobs' menus, now applies it and keeps the menu open, so the EDO, scale, root and other settings can be changed one after another without reopening the menu. Submenus that pick one setting, such as Round, Tuning, Root and Scale, now show the current choice next to their name, Scale shows the scale's name with its MOS, and Stickiness shows its limit, such as 15.48¢ in 31-EDO, so the menu's status lines are gone. The EDO choices read as their number and step size, such as "12 (100.00¢)". Ticks, those choices and greyed-out items update as you click, and "Average when summing" now says why it's greyed out. Rack's own items, such as Initialize, still close the menu.
- **Simplified EDO Scale Functions**: Replaced 120-case switch statements with elegant arrays of lambda functions. Reduced both functions from 100+ lines to 8 lines while maintaining functionality.
- **Note names in the Root and Degrees menus**: Every Root and Degrees row names its note's nearest 12-EDO note, with its offset in cents, in every tuning, such as "14 (G)" in 24-EDO or "2 (D -15.38¢)" in 13-EDO, for intuitive microtonal feedback. Degrees rows count from 0, as Root rows do, so a row's number is its steps above the root.
- **Cents to two decimals**: Every value in cents in PolyQuanta's menus now has two decimals, as the per-channel readings do: the Root and Degrees offsets, the Stickiness choices and limit, and the Non-octave tunings' step sizes.
- **Knobs read like Rack's own**: PolyQuanta's knobs show their values as Rack's own knobs do. The first line of a knob's menu and its tooltip read like "Global offset: 0.25 V", naming the mode on the Global slew and Global offset knobs, and the field holds only the number. Values show up to 5 significant digits, cents included, such as "5 ¢"; times show milliseconds below 1 second and seconds above, on the slew and Randomize Time knobs; the Attenuverter reads like "1 ×"; and the rise and fall shapes show their value from -1 to 1 instead of "Log 36%" or "Exp 50%". The mode, Auto and Sync switches' menus list their two choices with a tick, as Rack's own switches do.
- **Knobs take plain numbers**: A number typed into a PolyQuanta knob is read in the unit its menu line shows: volts, semitones or cents on an offset knob, and milliseconds or seconds on a slew or Randomize Time knob, whichever it shows. As on Rack's own knobs, text with a unit after the number, such as "5 ms", isn't read, and math such as "1/3" is. Before, the slew and Randomize Time fields read a plain number as seconds, and the channel slew, Randomize Time and offset fields read a unit typed after the number, such as "ms" or "st".
- **Smart Scale Detection**: Added intelligent scale detection that identifies when custom scales match predefined scales. The Scale menu shows the actual scale name instead of "Custom" and menu items display checkmarks for current selection.
- Extended pq core tests to cover range conditioning, clip limit bounds, glide shaping, and strum deterministic span expectations.
- **Additional Non-Octave Systems**: Added non-octave systems (Bohlen-Pierce, Golden Ratio, Fibonacci). (Note: non-octave tunings break certain features)
- **12-EDO Scale Equivalents for Multiples of 12**: Added 12-EDO scale equivalents for EDOs that are multiples of 12 (24, 36, 48, 60, 72, 84, 96, 108, 120 EDO) with familiar patterns and microtonal subdivisions. Updated base 12-EDO scales to match 16 available scales, added "(12-EDO)" suffix for clarity.
- **Comprehensive Chromatic Scale Support**: Added chromatic scale definitions for all EDOs from 1-120 without specific scales. Provides foundation for future additions and ensures every EDO has at least one scale option.
- **MOS Generator Presets**: Added comprehensive MOS (Moment of Symmetry) generator presets for all EDO options from 5 to 120 with mathematically correct generators for optimal scale generation in microtonal tuning systems.
- **Added More Scales**: Many more scale options available for multiple EDOs (WIP).
- **Added Chords**: Added basic implementation of chords under 12-EDO scales menu. Possibly to be expanded into it's own section (WIP).
- **PolyQuanta panel width**: Increased panel width from 12HP to 14HP and repositioned components for improved layout and usability.
- **Core test build is Rack-SDK optional**: `make core_tests` now proxies to a standalone `tests/Makefile`, so headless test builds succeed even when `plugin.mk` is unavailable (Codex/CI containers).
- **PolyQuanta header/implementation separation**: Created PolyQuanta.hpp header file and moved forward declarations and core includes from PolyQuanta.cpp to the header, following C++ best practices for cleaner code organization.
- **Unified Vector-Based Scale System**: Migrated from hybrid bitmask/vector system to unified vector-based system using `std::vector<uint8_t>` for all scale masks. Eliminates complexity of separate 12-EDO/24-EDO variables and provides consistent behavior across all EDOs 1-120.
- **Unified Scale Selection System**: Redesigned scale selection interface with unified submenu system for all scales. Removed confusing "Use custom scale" toggle and eliminated workflow confusion between preset and custom scales.
- **Automatic Scale Mask Preservation**: Changing the tuning, between EDO, non-octave, just and historical tunings, now carries the root and the scale over, so the scale keeps its shape in the new tuning, and a scale of every note stays every note. Before, switching to a non-octave tuning (then called TET) or picking a TET preset played every step of the new tuning, and leaving a TET for an EDO didn't keep the scale or the root.
- **Enhanced MOS Presets Menu**: Redesigned MOS presets menu with comprehensive access to all available scales. Shows generators as submenus with mode sizes and L/S patterns, with best options marked with stars (★). Fixed incorrect generators for all EDOs 5-120 to use proper coprime generators.
- **Older patches**: A patch that used a preset scale with "Use custom scale" off loads the custom scale saved beside it instead, or every note when there is none.

### Fixed
- **Module browser preview**: PolyQuanta's preview in Rack's module browser now shows the Randomize time and amount knobs and the Auto and Sync switches, so it looks like the module on the panel.
- **Period shift in non-octave tunings**: Each channel's octave shift now moves it by whole periods of the tuning, so in Bohlen-Pierce +1 moves it a tritave higher. In tunings whose period isn't an octave it reads "Period shift", with choices such as "+1 period", and in octave tunings "Octave shift", no longer "Octave shift (pre-quant)". Before, it moved 1 V in every tuning, so in a non-octave tuning the channel landed on another note of the scale. Patches saved by earlier versions load with every channel's shift at 0.
- **Range offset plays scale notes**: The Global offset knob's Range offset now moves the range window before the quantizer, so every note it plays is on the scale. Before, it was added after the quantizer and moved the output off the scale by its voltage, so 0.05 V on E4 in C major played E4 plus 60 cents instead of F.
- **Knob fields without a number**: Entering text that isn't a number into a knob's field now leaves the knob unchanged, as Rack's own knobs do. Before, an offset knob was set to 0, and a channel slew's time was divided by 1000 when the text held an "m".
- **Offset knobs in Semitones in other tunings**: An offset knob set to Semitones now shows and takes its value in the playing tuning's steps, or its average step in just and historical tunings, which is what the knob snaps to; before, outside EDOs its field counted the EDO's steps while the knob snapped to the tuning's own.
- **Up, Down and Directional with Quantize → Slew**: With the signal chain set to Quantize → Slew, the Up, Down and Directional round modes now move to the next scale note in any tuning, also where the scale skips notes, as they already did with Slew → Quantize. Before, they nudged by a fixed 12-EDO amount, which in other tunings could stay put or skip a note, and where the scale skipped notes they stayed on the nearest one: in C major, Up held F for an input just above F instead of playing G. They also move on a channel whose octave shift takes it outside a narrow range, where before they stayed on its note.
- **Inputs halfway between two scale notes**: An input exactly halfway between two notes of the scale, such as a note of the tuning that the scale skips, now picks between them by one rule in every octave, instead of by how its voltage happened to round. Before, with stickiness at 0¢, A# into C major played A in some octaves and B in others, and in tunings other than 12-EDO the same happened at any stickiness.
- **Changing the scale while playing**: Changing PolyQuanta's tuning, root or scale from its menus while it plays no longer risks crashing Rack or playing a wrong note for a moment.
- **PolyQuanta sync randomization precision**: Promoted the clock/multiplication timekeeping to double precision so long-running subdivisions keep firing on schedule.
- **Quantizer limit bounding respects scale masks**: When `boundToLimit` clamps voltages at the range edges, the quantizer now searches for the nearest allowed degree inside the window before falling back to the boundary, preventing masked steps from leaking through at the limits.
- **Strum start-delay timing**: start-delay countdown now ticks once per audio block, keeping subdivision spacing consistent.
- **Directional Snap + Strum stability**: Start-delay now holds only the **output** while the quantizer continues tracking, and strum assignment triggers only on **real target changes** (with a small tolerance, computed from the processed target). Together this removes runaway re-triggers/step-chasing and the rare crash when Directional Snap and Strum are enabled, while preserving pre-patch behavior when strum is disabled.
- **PolyQuanta plays the nearest scale note with Slew → Quantize**: With Slew → Quantize (S→Q), the default quantizer position, notes now change halfway between two scale notes, plus the stickiness, instead of only once the input passes the next note. Sequencer notes no longer come out one scale note behind, and in scales with uneven gaps, such as harmonic minor, notes no longer fall to the scale note below.
- **Directional Snap holds a steady note**: With Slew → Quantize and the default Directional Snap mode, a steady input slightly off a scale note now settles on that note instead of the one below it.
- **Directional Snap follows slow movements**: A slowly rising or falling input, such as a slow LFO, now rounds steadily in its direction of travel instead of flickering between two notes, also when the input changes in small steps.
- **Stickiness with Quantize → Slew**: With Quantize → Slew (Q→S), stickiness now holds a note at every scale boundary, also between scale notes more than one step apart, and in non-octave tunings it is the number of cents set. With Directional Snap, slow inputs now move through the scale instead of staying on one note.
- **Large jumps land at once**: A large jump in the input now lands on its new note straight away instead of stepping through the notes in between, which in large EDOs sounded like a short glide.
- **Stickiness limit in the Stickiness menu**: The Stickiness menu now shows the real stickiness limit: 20¢, or less in large EDOs.
- **MOS detection finds every mode**: The Scale menu now shows MOS for every mode of a MOS scale, such as both major and natural minor, and in tunings with more than 24 steps.
- **Slew knobs at 0 don't glide**: With every slew knob at 0, notes now change at once instead of gliding for a fraction of a millisecond, which with Quantize → Slew passed through notes off the scale. A slew knob at 0 now reads 0 ms.
- **Glides land on their note**: Glides now end exactly on their target. Long glides no longer stop short, by more than a semitone for a 10-second glide to a high note, and with Slew → Quantize a held note's glide now reaches the note, so lowering the quantize strength or changing the rounding or scale no longer pulls a held note off pitch.
- **Turning slew on keeps the note**: Turning a channel's slew back on, or changing the number of channels, now continues from the note that is playing, and a patch with slew turned up now loads on its notes. Before, the output jumped to an old voltage, often 0 V, and glided from there.


### Removed
- **Export layout SVG**: The "Export layout SVG (user folder)" menu item is gone from releases. It wrote the panel's layout for drawing panel art, a tool for developing the plugin.
- **Harmonic Series presets**: The "Harmonic Series (16-tone)" and "(32-tone)" tunings are gone: they were 16- and 32-EDO, which the EDO menu has.
- **Custom scales follow root toggle fully removed**: custom scales now always track the selected root; option and related state have been cleaned up for consistency.

### Deprecated
- _None._

### Security
- _None._

### Docs
- **README.md**: documented the Rack-free core test workflow and the new `tests/Makefile` entry point.


## [v2.0.2] — 2025-09-16 ([diff][v2.0.2-diff])
### Added
- **Per-channel slew enable/disable toggles**: Each channel's slew knob context menu now includes "Slew processing enabled" toggle to bypass slew processing for that channel, even when Global slew add > 0 ms.
- **Batch slew enable/disable actions**: Global Slew knob context menu includes "Batch: Slew enable/disable" submenu with ALL/EVEN/ODD ON/OFF actions for quick channel group management.
- **`scripts/win_msys_build.cmd`**: batch script for building the project on Windows using MSYS2/MINGW64.
- **`scripts/win_msys_core_tests.cmd`**: batch script for running the core unit tests on Windows using MSYS2/MINGW64.
- **Per-channel pre-range scale/offset transforms**: Each channel's **Offset** knob context menu now includes **"Scale (attenuverter)"** (-10.00…10.00×, default 1.00×) and **"Offset (post-scale)"** (−10…+10 V, default 0.00 V) sliders. These multiply then offset the per-channel signal **before** the global **Range** (Clip/Scale + global range offset) stage and **before** quantization, letting you define octave windows per channel (bass/pads/melody) while keeping the global Range as the sole limiter. Settings persist in patch JSON; existing patches are unchanged by default. Supports double-click to reset.
- **EDO/TET multiples workflow**: New **"Select 12-EDO scale"** submenu (visible when EDO is a multiple of 12). Quickly seed a custom scale from standard 12-EDO sets, **without** removing the degree picker—so you can add extra notes immediately.
- **Root & scale persistence across EDO changes**: When **Use custom scale** is enabled, switching EDO now preserves intent:

  * **Root follows pitch** (maps to the nearest degree in the new EDO).
  * **Custom degree mask resamples** to the new grid (e.g., 24→36→48…), retaining selections.
- **Added EDO quick picks**: 27 & 29 EDOs have dedicated quick pick options.

### Changed
- **Refactor: rename "quantize" → "snap" for Offset knob modes & improve UI labels**: Offset knob context menu now uses **"Offset knob snap mode"** wording (previously "Quantize knob") to avoid confusion with the module's quantizer. Options have clearer labels: **"Voltages (±10 V)"**, **"Semitones (EDO/TET accurate)"**, **"Cents (1/1200 V)"**. Internal symbols updated for consistency; behavior and patch compatibility are unchanged.
- **Quantize strength: slider UI**: Replaced the discrete submenu (0/25/50/75/100) with a single **percent slider (0–100 %)** bound to the normalized `quantStrength` (0–1). Matches other context-menu sliders in width/behavior, supports double-click to reset (100 %), and preserves patch compatibility/JSON keys.
- **Degree menu (large EDOs)**: Split menus (halves/thirds) are rebuilt to avoid late-binding captures; all labels are generated with the same logic as the unsplit view for consistent names.
- **Degree labeling**: For multiples of 12, degrees aligned to 12-EDO show exact pitch-class names; near-matches show an approximate label with cents, e.g. `≈A# +3¢`.

### Fixed
- **Clocked randomization: multiplication stuck at 1×**: Fixed a bug where ×2/×3… modes behaved like 1× because ratio changes were keyed to the raw index, repeatedly resetting the schedule on knob jitter. Scheduling now compares actual `(divide, multiply)` values and anchors to the measured clock edge, generating interior pulses at `period/mul` as expected. Division behavior unchanged; no patch compatibility impact.
- **Custom scale, root-relative correctness**: Selecting **degree 1** with a non-C root now yields the **root note** (e.g., F#) instead of C. Fix removes an extra add/subtract of root in the quantizer's EDO snap path.
- **EDO 24→36 mask loss**: Changing from one 12-multiple to another no longer clears the custom scale; selections persist via mask resampling.
- **Degree split submenu crash (>36 EDO)**: Eliminated a dangling-capture bug that could segfault when opening split degree submenus.
- **Degree labels wrong in split menus**: Labels now compute against the current root/EDO at open time, so names stay correct at 48/60/72/… EDO.

### Removed
- **Sync glides across channels** feature: eliminated cross-channel glide synchronization to simplify DSP and reduce complexity. Each channel now handles glides independently (as if sync was always disabled).
- **Glide normalization** feature: removed glide normalization enable toggle, mode selection (Volts-linear, Cent-linear, Step-safe), related DSP branches, JSON serialization, and UI menu entries. Module now uses equal-time glide behavior for all cases (preserves existing default behavior).
- **"Custom scales follow root" toggle**: Custom scales now **always** follow the selected root (the previous toggle caused inconsistent behavior and surprising note choices).

### Deprecated
- _None._

### Security
- _None._

### Docs
- **README.md**: updated PolyQuanta section to reflect changes in feature set and planned features. Added PolyFlux to planned modules.
- **PolyQuanta.cpp**: added comprehensive architectural documentation including detailed file header with @doxygen tags, complete feature overview covering all 8 major subsystems (DSP architecture, quantization, dual-mode controls, polyphony management, strum timing, randomization engine, slew processing, UI/UX design), signal flow diagrams, implementation index with line references, and extensive inline documentation throughout all major code sections. Documentation now serves as both user manual and developer architectural guide.


## [v2.0.1] — 2025-09-09 ([diff][v2.0.1-diff])
### Added
- Headless core tests for quantizer stability:
  - `PeakHold_NoChatter`
  - `DirSnap_NoSkip_AfterFlip`
  - `DirSnap_VeryLowFreq_PeakHold`
- Directional Snap internal state for robust direction detection (`lastFs[]`, `lastDir[]`).

### Changed
- Direction hysteresis for Directional Snap widened to `Hd = max(0.75·Hs, 0.02 steps)`.
- Directional target selection (Directional Snap only) now uses `nextAllowedStep(latched, ±1)` instead of nearest-to-`fs`.  
  *No UI/param changes; Nearest/Up/Down paths unchanged; negligible CPU impact.*

### Fixed
- **Scale leakage eliminated**: root-relative mask enforcement (honors `customFollowsRoot`) prevents chromatic notes when a scale is active.
- **Boundary flicker removed** under slow LFO: center-anchored Schmitt hysteresis around the latched step stabilizes edges.
- Directional Snap crest chatter substantially reduced; a rare <~0.1 Hz “peak jump” may still appear (tracked in a follow-up issue).

### Removed
- **Custom scale follow-root toggle removed**: custom scales now always track the selected root; option and related state have been cleaned up for consistency.

### Deprecated
- _None._

### Security
- _None._

### Docs
- Inline comments clarify the **candidate → target → latch** flow and mask semantics in `PolyQuanta.cpp` / `PolyQuantaCore.cpp`.
- Refresh **README.md**: new nested Contents and expanded **Modules → PolyQuanta** section (highlights, typical uses). Also clarifies quick-start, Windsurf/VS Code tasks, and terminal equivalents.
- Update **CONTRIBUTING.md**: streamlined **Windows/MSYS2** setup, `RACK_DIR`/PATH env notes, “Build & Install” mapping to `make` targets, and troubleshooting. Adds editor setup: **clangd** config (`settings.json`), `compile_commands.json` generation, and recommended extensions.
- Housekeeping: revise **tasks.json** (problemMatcher fix and terminal compatibility), recommend extensions in **.vscode/extensions.json**, and tidy **.gitignore** / **.gitattributes** for build artifacts and binary assets.


## [v2.0.0] — 2025-09-08
### Added
- Glide normalization master enable with modes: Volts-linear, Cent-linear (1 V/oct), Step-safe (EDO/TET period).
- Signal chain position switch (Pre quantize → Slew vs Post Slew → Quantize) for pitch stability during long glides.
- Headless core unit tests (glide normalization ratios, quantizer boundaries, mask parity, rounding & hysteresis).

### Changed
- Core refactor scaffolding: extracted `PanelExport`, `ScaleDefs`, `EdoTetPresets`, and `PolyQuantaCore` into dedicated core/ files for separation of UI and DSP concerns.

### Fixed
- Generic EDO custom mask handling (byte-per-step parity now accurate and matches API).
- (If applicable) Clock multiplier/divider scheduling robustness (edge timing stabilization) — include precise note when commit present.

### Removed
- Legacy standalone pitch-safe toggle in favor of unified normalization enable + mode submenu.
- Offset module (was just a test module)

### Deprecated
- Legacy implicit semitone glide key (`pitchSafe`) retained only for JSON backward compatibility (no longer written).

### Security
- _None._

### Docs
- Introduced this CHANGELOG following Keep a Changelog format. 

[Unreleased]: https://github.com/HugginsIndustries/FUNmodules/compare/v2.0.2...HEAD
[v2.0.2]:     https://github.com/HugginsIndustries/FUNmodules/releases/tag/v2.0.2
[v2.0.2-diff]:https://github.com/HugginsIndustries/FUNmodules/compare/v2.0.1...v2.0.2
[v2.0.1]:     https://github.com/HugginsIndustries/FUNmodules/releases/tag/v2.0.1
[v2.0.1-diff]:https://github.com/HugginsIndustries/FUNmodules/compare/v2.0.0...v2.0.1
[v2.0.0]:     https://github.com/HugginsIndustries/FUNmodules/releases/tag/v2.0.0