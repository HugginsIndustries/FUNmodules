# FUNmodules Milestones

Planned work, release by release, with each milestone's scope, acceptance criteria, and evidence. Its format and upkeep rules are in the tracker skill.

## v2.2.0 — Quantizer Modes

PolyQuanta's quantizer gains chords, glissando, vibrato and per-channel strength, on settings and an engine shared through the core.

### M2a - Settings in the Core

- **Status**: 🚧 In Progress
- **Goal**: PolyQuanta's settings, tuning model, patch JSON and quantizer menus live in `src/core`, where another module can share them, with nothing a user notices beyond the batch menus' wording.
- **Design**: **Features shared through the core** in `docs/design.md`.

#### Decisions

- Every patch key keeps its name and meaning, so patches don't change. The keys this release adds or removes change in the milestones that build their features.
- The core settings are the module's live state: `CoreState`, a save-format snapshot built on the stack and copied by an 80-line glue, gives way to settings the module and its menus use directly.
- The Rack-bound edges stay in the module: the file dialog, `system::readFile`, writing a dual-mode knob back on a mode change, and `doRandomize`'s param writes.
- Menus write settings on the UI thread while `process()` reads them, as now, and the `TablePublisher` stays the one hand-off that needs ordering.

#### Slices

| Slice | Status | Delivers |
| --- | --- | --- |
| Round trips | ✅ Complete | Patch round-trip tests for every key the module writes, against today's code |
| Settings | ✅ Complete | The tuning model, per-channel and module-wide settings, and their JSON in core |
| Menus | ⏳ Planned | The quantizer menus in `src/core/ui/`, and every batch menu on one helper |

#### Round trips slice

**Scope**

- `tests/harness/patch_keys.hpp` lists every key `dataToJson` writes, by name, with the value it writes there read from the module's fields, in today's JSON type: besides `CoreState`'s keys, strum, randomize scope, the 68 lock and allow keys, `preScale` and `preOffset`, `slewDisabledMask`, the snap modes, the dual-mode banks, the output settings and `quantizerPos`.
- `tests/harness/patch_saves.hpp` saves six tuning setups, one of each kind of tuning and an EDO without a scale, each in eight runs. Every switch, and every setting of two or three values, takes both its values by a code of its own, and every other number a value of its own, so every setting is away from its default in some run and any two keys of one JSON type differ in some run of each setup.
- Each code is fixed to its setting, so removing `pitchSafeGlide`'s setter, or regrouping the settings, leaves every other value in the golden as it was.
- `module_check` checks that each saved patch holds exactly the table's keys, each with its setting's value, so a key renamed or swapped in both saving and loading fails. The patch loads into a new module, as opening a patch does, and into another setup's module, as a preset, undo and redo do, and each must then hold every setting, the unequal tuning, the table, the Tuning header, and the knobs and switches `dataFromJson` sets, as saved.
- `module_check` checks that Initialize (`onReset`) resets each channel's `preScale` and `preOffset` to a new module's, and no other setting a patch holds.
- `tests/golden/patch_goldens.txt`, recorded by `tests/harness/patch_golden.cpp`, pins every saved patch, so a change to saving that the table follows still fails `golden-check`, and a new module's patch, before any setting changes, so a changed default fails it too.
- The core tests and the harness share one `sameTable`, in `tests/TableCompare.hpp`, which compares every field of the table.

**Acceptance**

- `module-check` saves patches that between them set every key away from its default and tell any two keys of one JSON type apart, finds each key under its name with its setting's value and no other key, and loads each into a new module and into another setup's module with every value equal, on today's code.
- `module-check` finds each saved module's patch after Initialize unchanged but for `preScale` and `preOffset`, on today's code.
- `make -C tests/harness golden-check` compares a new module's patch and every saved patch with `tests/golden/patch_goldens.txt`, and passes on today's code.

**Evidence**

- `make -C tests/harness module-check` passes on today's code, over 48 saved patches, with 149 keys in the table: 45 written through `CoreState` and 104 by the module itself (measured).
- `make -C tests/harness golden-check` passes with `tests/golden/patch_goldens.txt`, a new module's patch and the 48 saved ones in 7,266 lines (measured).
- Read against a new module's patch, the golden has every key away from its default in some patch, and every two keys of one JSON type differing in some run of every setup. Two numbers share a value in one patch only where a setting has two or three values or is a period shift, within its ±5 (measured).
- Shown failing first, with faults in `src/PolyQuanta.cpp`, `src/core/CoreState.cpp` and the table, restored from copies after each build (measured):
  - a dropped read, a key renamed in both saving and loading, two per-channel lock keys swapped in both, a channel off by one on loading, a key's type changed from integer to real, a dropped knob restore, and the `CoreState` glue dropping the preset index failed 720 checks, each naming its key, in all 48 patches;
  - `sumToMonoOut` and `pitchSafeGlide`, `strumType` and `quantizerPos`, and `quantRoundMode` and `scaleIndex`, each swapped in both saving and loading, and an empty scale saved as `[]`, each failed in every setup;
  - `polyFadeSec` renamed in saving, loading and the table together passed `module-check` and failed `golden-check` on `tests/golden/patch_goldens.txt`;
  - `strumType`'s default changed from 1 to 0 passed `module-check` and failed `golden-check`, on the new module's `strumType` line alone;
  - a load that reads in place, keeping the module's unequal tuning and scale when the patch lacks them, failed for the Bohlen-Pierce patch loaded into Vallotti's module and the scale-less patch loaded into 19-EDO's, in every run;
  - Initialize also resetting each channel's quantize switch and period shift failed in every setup and run, naming each key;
  - the Latin-1 setup reading a missing file, a repeated code, and a code of 255 each stopped the check, saying why.
- The renamed and the swapped keys failed only the check of the patch's keys, since a round trip alone passes them (measured).
- The golden stayed byte-identical when the codes became fixed, and deleting `pitchSafeGlide`'s setter then changed its 12 lines that were on and nothing else (measured).
- `make quick` and `make core_tests` pass, and `docs/dev-setup.md` and `docs/architecture.md` describe the checks and the golden.

#### Settings slice

**Scope**

- A core tuning and scale model holds the tuning, root, mask and preset index, the `TablePublisher`, the MOS and preset caches, and every writer: `changeTuning`, `changeToUnequal`, `setScaleMask` and parsing a Scala file's text. Every write rebuilds and publishes the table, so no writer can skip `scaleChanged()`.
- One per-channel settings struct holds quantize on, slew on, the offset snap mode, the period shift, and the pre-range scale and offset.
- Module-wide settings hold the quantizer's position, strength, round mode and stickiness; strum; output and range (Vpp, mode, soft clip, sum, average and fade); the global knobs' banks and always-on flags; and the channel count.
- Their JSON is in core: Jansson-free settings headers, with the JSON in separate files, as `CoreState.hpp` and `CoreState.cpp` are now, covering every key the module writes. The glue is deleted.
- `pitchSafeGlide` is deleted with its key: nothing sets or reads it, and its only effect is re-assigning strum delays when it changes.
- The comment naming `scales12()` and `scales24()`, which don't exist, and the one saying `onReset` keeps user options, while it resets `preScale` and `preOffset`, are corrected where their code lands.
- The harness programs and tests use the core settings instead of the module's members.

**Traps**

- About 460 member and method lines regroup, and about 330 JSON lines move with a type change (inferred).
- The harness programs read members such as `qzEnabled`, `slewEnabled` and `quantizerPos` directly.
- `tests/harness/patch_keys.hpp` reads every saved setting from the module's members, and `tests/harness/patch_saves.hpp` writes them.
- `onReset` resets each channel's `preScale` and `preOffset` and no other saved setting, which `module_check` checks, so resetting the whole per-channel struct fails it.
- The module saves `quantizerPos` itself, outside `CoreState`.
- The Global offset knob's unit comes from `snapOffsetMode`, while `process()` snaps by each channel's own mode, so the two can differ. Offsets in Steps removes both modes, so this slice moves them as they are.

**Acceptance**

- The Round trips slice's keys and values pass against the moved code, read from the core settings instead of the module's members, with only `pitchSafeGlide`'s key gone.
- `tests/golden/patch_goldens.txt` changes only by losing `pitchSafeGlide`'s key.
- `make quick`, `make core_tests`, `make -C tests/harness golden-check` and `make -C tests/harness module-check` pass.

**Evidence**

- Built as `src/core/QuantaSettings.hpp`, with `ChannelSettings` and the module-wide groups, `src/core/TuningSettings.hpp`, `src/core/TuningModel.hpp` and `.cpp`, and `src/core/SettingsJson.hpp` and `.cpp`, as `docs/architecture.md` describes; `CoreState` and its glue are deleted.
- `SettingsJson` has a pair for each group of `QuantaSettings` and one for `TuningSettings`, so a module saves only the groups it has; `settingsToJson` and `settingsFromJson` take every group.
- Beyond the Scope's list, the randomize settings, the scope, locks and allows, amount, Auto, Sync and the time knob's two values, went into a core `RandomizeSettings` group with their JSON, since the JSON covers every key the module writes.
- `dataFromJson` loads every setting into new settings and then replaces the module's, as it loaded the tuning before, where the module's own keys loaded in place. This differs only for a patch that lacks keys, which no release writes.
- Booleans and integers load only from their own JSON type, and reals from any number, where a few of the module's keys read before without a type check. This differs only for a patch that holds another type, which no release writes.
- The tuning model's caches keep only a valid flag, since every writer clears them, and `playingPreset` and `mos` are const.
- The Scale menu's preset pick is the tuning model's `pickPreset`.
- The `RND_*_PARAM < PARAMS_LEN` guards, always true, went with the code that moved.
- `make quick`, `make core_tests`, `make -C tests/harness golden-check` and `make -C tests/harness module-check` pass, with no compiler warnings (measured).
- `tests/golden/patch_goldens.txt` lost exactly its 49 `pitchSafeGlide` lines, one in each patch, and nothing else; the latch and slew goldens stayed byte-identical (measured).
- `module-check` passes over the same 48 patches with 148 keys in the table, the Round trips slice's 149 less `pitchSafeGlide`, read from the core settings; `sumToMonoOut` and `softClipOut` swapped in both saving and loading in `SettingsJson`, with `preOffset`'s read dropped, failed 120 checks, each naming its key (measured).
- `module-check` loads each saved patch without ten of its settings' keys into another setup's module whose settings are away from their defaults, and finds each missing key's setting at a new module's value and every other as saved. Shown failing first: `dataFromJson` loading in place failed 438 checks, each naming a missing key, restored from a copy after the build (measured).
- `tests/TuningModelTests.cpp` checks every writer publishes the settings' table and the Scale menu's preset and MOS follow it. Shown failing first: `setRoot` without its publish failed 2 checks, and the writers without clearing the caches 19, restored from copies after each build (measured).
- The benchmark, 8 invocations each, alternating with main's build on 2026-12-07 on a Ryzen 9 7950X, put each row's median from -3.7% to +2.0% of main's, with pairs differing by -30 to +17 ns, within run-to-run noise; `docs/performance.md` takes the new time per sample and cost per call (measured).
- `docs/architecture.md` describes the settings, the tuning model and the JSON, `docs/performance.md` the new numbers, and `check-docs.ps1` passes.

#### Menus slice

**Scope**

- The Tuning, Root, Scale and Stickiness menus move to `src/core/ui/` as free functions taking the tuning model, so `module_check` drives them as it does now.
- The channel menus' builders take settings pointers and a channel count, and the global knobs' quantities take mode pointers.
- One batch helper applies a per-channel setting to a channel set: All, Odd, Even, or a chosen set. It replaces the hand-written loops in `LockableTrimpot` and `appendContextMenu`.
- The helper's "Apply to ▸" item is a submenu of All, Odd and Even that applies a value to those channels, made so that a channel's slider settings and each knob's randomize settings can both use it.
- Every batch menu uses the helper, with one wording and one order.

**Traps**

- About 430 menu lines move with a type change (inferred).
- Today the batch snap menu says "Voltage (±10 V)" and the channel's "Voltages", and slew's batch runs All, Odd, Even while quantize's runs All, Even, Odd.
- Every item stays a shared `hi::ui::menu` item, so a setting keeps the menu open, as `CLAUDE.md`'s Menus rule says.

**Acceptance**

- `core_tests` show the batch helper changing exactly All, Odd, Even or a chosen set of channels.
- `module-check` drives the moved menus and every batch menu, each changing exactly its channels.
- `make quick` passes.

### M2b - Engine in the Core

- **Status**: ⏳ Planned
- **Goal**: PolyQuanta's per-sample chain runs in one core type another module can share, with every output unchanged.
- **Depends on**: Settings in the Core, whose settings the engine reads.
- **Design**: **Features shared through the core** in `docs/design.md`.

#### Slices

| Slice | Status | Delivers |
| --- | --- | --- |
| Goldens | ⏳ Planned | Goldens, from today's `process()`, for what no golden pins yet |
| Engine | ⏳ Planned | The per-sample chain in `hi::dsp::QuantaEngine` |

#### Goldens slice

**Scope**

- New goldens, recorded from today's `process()` before anything moves, pin sum to mono and average, time-stretch strum, the Range Clip and Scale modes, the Range offset, the dual-mode banks, and each channel's scale and post-scale offset, in `tests/harness/` and `tests/golden/`.

**Traps**

- The latch trajectories pin channel 0 in 120 scenarios, and the slew goldens one channel through slew settings and width changes, with one start-delay strum scenario.

**Acceptance**

- `make -C tests/harness golden-check` records and compares the new goldens, and passes on today's code.

#### Engine slice

**Scope**

- One core type, `hi::dsp::QuantaEngine`, runs both passes, strum, the poly width fades and seeding, and the sum to mono with its ramp, from a per-call struct the module fills with each channel's input volts, the knob values and the sample time. It writes 16 values and the widths, and owns the slews, the latch, strum's state, the `KnobTime`s and `seedFromTarget`.
- PolyQuanta's `process()` reads its ports and knobs, restores a dual-mode knob, runs the randomize timing, calls the engine, and writes its ports and lights.
- Before calling the engine, the module copies its knobs and switches into the settings' copies of them, kept for their patch keys: the Global knobs' banks and modes, and Randomize's amount, Auto, Sync and Time values. The engine takes the settings as const.
- A per-sample value a module adds later, such as a CV input's, goes in the per-call struct and never writes settings, so menus and patches keep showing the base values.
- Strum's delay comments, which say ms where the values are seconds, and `Strum.hpp`'s narration of its move from the module file, say what the code does.

**Traps**

- When the latch moved into core, GCC under `-O3 -funsafe-math-optimizations` changed Slew → Quantize's outputs by 1 ulp in 13 trajectories once a helper went out of line. Making it inline restored them, and forcing the latch calls inline broke them again (measured). Keep each sample's loop in one function.
- The latch's out-of-line calls cost 3.3–5.1% on 4 of 18 benchmark rows, 47–69 ns per sample (measured).
- About 420 of `process()`'s 606 lines move (inferred).

**Acceptance**

- `make -C tests/harness golden-check` passes byte-identical, the new goldens included.
- The benchmark, run alternately against main, is within run-to-run noise, and `docs/performance.md` takes the new numbers.
- `make quick`, `make core_tests` and `make -C tests/harness module-check` pass.

### M2c1 - Offsets in Steps

- **Status**: ⏳ Planned
- **Goal**: Every offset moves PolyQuanta's input by the tuning's steps, and a per-channel detune moves its output by cents.
- **Depends on**: Settings in the Core and Engine in the Core, whose settings and engine this changes.
- **Design**: **Offsets in steps** and **Detune** in `docs/design.md`.

#### Slices

| Slice | Status | Delivers |
| --- | --- | --- |
| Steps | ⏳ Planned | The offset knobs, the post-scale offset and the Global offset in steps only |
| Detune | ⏳ Planned | A detune in cents for each channel, after the quantizer |

#### Steps slice

**Scope**

- The channel offset knobs, each channel's post-scale offset and the Global offset play only in the playing tuning's steps, as **Offsets in steps** says. Each keeps its value in volts and plays the step nearest it, as the Semitones snap mode does now, so their keys stay.
- The snap modes go: each channel's "Offset knob snap mode" submenu, the Global offset knob's batch snap submenu, and their settings and keys.
- The post-scale offset's slider shows steps, as the knobs do.
- `SemitoneVoltQuantity` becomes `StepOffsetQuantity` through its uses and tests.
- The Range offset keeps its volts, as **Range in volts** says.

**Traps**

- In an unequal tuning a step is the period over its number of notes (`hi::dsp::stepsPerOctave`), so a step offset can land between the tuning's notes, and the quantizer picks the note.
- The channel's scale multiplies the offsets before the post-scale offset is added, so a scaled offset isn't whole steps.
- The default snap mode is Voltage, so a patch with an offset between steps plays a step from now on.
- `module_check`'s offset cases drive each unit (`channelOffsetIn` and `globalOffsetIn`), and **Knob fields keep their value** is tested in each of the knob's modes.

**Acceptance**

- `module-check` shows each offset playing whole steps in 12-EDO, 19-EDO and Bohlen-Pierce, its knob reading steps, and an offset keeping its pitch, as near as the new steps allow, across a tuning change.
- `make -C tests/harness golden-check`, `make quick` and `make core_tests` pass.

#### Detune slice

**Scope**

- Each channel's offset-knob menu gets a "Detune" slider, ±100.00¢ and 0 by default, added to the channel's output after every other stage, just before the output limit, as **Detune** says. Its keys are `detuneCents1` to `detuneCents16`.
- An "Apply to ▸" submenu, Settings in the Core's batch item, applies the channel's detune to All, Odd or Even channels.

**Traps**

- The channel readouts show the output, so they include the detune, as **Readouts show the output** says.

**Acceptance**

- `module-check` shows a detune of +25¢ moving a note's output by 25.00¢ in both signal chains, "Apply to ▸" applying it to the chosen channels, and its keys round-tripping.
- `make -C tests/harness golden-check` passes unchanged with every detune at 0.
- The benchmark, run alternately against main, is within run-to-run noise, and `docs/performance.md` takes the new numbers.

### M2c2 - Shape Knob Curves

- **Status**: ⏳ Planned
- **Goal**: The Rise and Fall shape knobs curve each glide instead of changing its time.
- **Depends on**: Engine in the Core, whose slew stage this changes.
- **Design**: **Shape curves** in `docs/design.md`.

#### Open questions

- How a glide follows a target that moves during it, such as a slow LFO in Slew → Quantize or a new note mid-glide: a jump of the target starts a new curve from the output and between jumps the curve's end follows the target (recommended), every change restarts the curve, or a rate limit in time per volt.

#### Scope

- Fixes **Shape knobs scale the glide time instead of curving it**, from `ISSUES.md`.
- `glide::Slew` follows a curve from the value where the glide started to its target over the slew's time, as **Shape curves** says. The Rise shape curves upward glides and the Fall shape downward ones.
- `glide::shapeRateMul` goes, and the panel comments in `src/PolyQuanta.cpp` that call the shape knobs a curve describe the real one.
- The slew goldens are re-recorded, and each changed trajectory comes from the curve.

#### Traps

- Today's slew is an exponential approach that moves the distance left times dt over the time, so a step is about 63% of the way at the knob's time. A straight line ends there, so every glide at shape 0 changes.
- On a 100 ms glide today, -1 reaches halfway in 8 samples instead of 3,326, and +1 in 5,822 (measured).
- The slew runs in double: in float a long glide's step falls below half an ulp of the value and stops short of its target.
- **Zero slew** holds, and strum's time-stretch adds its delay to the glide's time.
- If every change of the target restarted the curve, a moving input at +1 would barely move, since a slow start's first steps are near zero (inferred).
- A curve that needs `exp` or `pow` each sample costs more than today's one multiply, so compute what a glide needs when it starts (inferred).

#### Acceptance

- `core_tests` show a glide reaching its target at the slew's time at shapes -1, 0 and 1, halfway at half the time at 0, before then at -1 and after then at +1.
- `make -C tests/harness golden-check` passes against the re-recorded goldens, with each changed trajectory explained by the curve.
- The benchmark, run alternately against main, is within run-to-run noise, and `docs/performance.md` takes the new numbers.
- `make quick` passes.
- Spot check: in the developer's test, glides at -1, 0 and 1 sound like their curves.

### M2c3 - Vibrato

- **Status**: ⏳ Planned
- **Goal**: Every channel can play a vibrato after the quantizer, with a set rate, depth and onset delay.
- **Depends on**: Settings in the Core and Engine in the Core, whose settings, menus and engine this extends.
- **Design**: **Vibrato**, **Strum holds the note** and **Readouts show the output** in `docs/design.md`.

#### Scope

- A "Vibrato" submenu in the main menu, a free function in `src/core/ui/`, holds On, off by default, and sliders for Rate, about 0.1–20 Hz, Depth, 0–100.00¢, and Delay, 0–2 s. The developer's test refines the ranges and defaults. Its keys are `vibratoOn`, `vibratoRateHz`, `vibratoDepthCents` and `vibratoDelaySec`.
- A core `Vibrato` holds each channel's onset delay over a core oscillator that keeps each channel's phase and its sine apart from the delay, so PolyFlux's LFO can grow from the same oscillator. The vibrato is added with the detune after every other stage, just before the output limit, on every channel, and each note change restarts its cycle and its delay, as **Vibrato** says.
- During a strum start delay the channel holds its note and its vibrato keeps running on top, as **Strum holds the note** says.
- The readouts keep showing each channel's output, vibrato included, as **Readouts show the output** says.
- With Sum to mono on, each voice's vibrato goes into the sum.

#### Traps

- A strum start delay today repeats the channel's last output, which would freeze a vibrato mid-swing.
- Core builds without the Rack SDK, so the sine is core's own polynomial, not the SDK's `rack::simd::sin`.
- A sine for 16 channels costs about 15 ns per sample with a short polynomial and up to about 80 ns with `std::sin`, and nothing with vibrato off (inferred).
- The readouts change every frame while a vibrato plays.
- A channel at 0% strength has no latched note, so its vibrato never restarts (inferred).

#### Acceptance

- `core_tests` show the vibrato's rate, depth and delay, and its restart at a note change.
- `module-check` drives the Vibrato menu, shows a strum start delay holding the note while the vibrato keeps moving, and round-trips the keys.
- `make -C tests/harness golden-check` passes unchanged with vibrato off.
- The benchmark, run alternately against main with vibrato off and on, is within run-to-run noise when off, and `docs/performance.md` takes the new numbers, with a vibrato row.
- `make quick` and `make core_tests` pass.

### M2d1 - Quantize Strength per Channel

- **Status**: ⏳ Planned
- **Goal**: Each channel has its own quantize strength under the global one, and a channel at 0% replaces the switch that took it out of the quantizer.
- **Depends on**: Settings in the Core and Engine in the Core, whose per-channel settings, batch helper and engine this uses.
- **Design**: **Quantize strength** and **Raw voices at 0%** in `docs/design.md`.

#### Scope

- Each channel's offset-knob menu gets a "Quantize strength" slider, 0–100% and 100% by default, multiplied by the global strength, as **Quantize strength** says. Its keys are `quantStrength1` to `quantStrength16`, and the global `quantStrength` key stays.
- An "Apply to ▸" submenu applies the channel's strength to All, Odd or Even channels.
- The blend is one core helper that both chains call, written `note + (raw − note) × (1 − strength)`, so 100% plays the note exactly.
- A channel at 0% effective strength skips the latch and plays its input exactly. It releases its latch as turning Quantize to scale off does now, so it starts from its input when raised.
- Quantize to scale goes, as **Raw voices at 0%** says: the channel's item, the Global offset knob's "Batch: Quantize to scale", the per-channel setting and its keys `qzEnabled1` to `qzEnabled16`.
- The benchmark's "Quantize off" scenario becomes a strength-0% scenario.

#### Traps

- At 100% the blend today, `raw + (note − raw) × 1`, can miss the note by one float step when the raw value and the note are more than a factor of two apart, as near 0 V: a Directional glide made 34 output changes for 7 notes, all within 1e-4¢ of a note (measured).
- So the new blend can move golden values by a float step where today's missed the note: each changed value is then the note itself (inferred).
- `bench.cpp`, `module_check.cpp` and `slew_golden.cpp` turn quantize off through `ChannelSettings::quantize`, which `slew_golden.cpp` does on channel 2 so the output shows the ramp.

#### Acceptance

- `core_tests` show the blend helper playing the note exactly at 100% and the raw value exactly at 0%.
- `module-check` shows a channel at 50% under a global 50% blending at 25%, "Apply to ▸" applying a strength to the chosen channels, and the new keys round-tripping.
- `make -C tests/harness golden-check` passes, with each changed value the note itself, and the slew golden that turned quantize off playing the same ramp at strength 0%.
- The benchmark, run alternately against main, is within run-to-run noise, and `docs/performance.md` takes the new numbers, with the strength-0% row.
- `make quick` and `make core_tests` pass.

### M2d2 - Chord Mode

- **Status**: ⏳ Planned
- **Goal**: A melody into PolyQuanta comes out as chords in its scale, one voice per channel.
- **Depends on**: Settings in the Core and Engine in the Core, whose settings, menus and engine this extends.
- **Design**: **Chord mode** and **Chord tones** in `docs/design.md`.

#### Scope

- A "Chord" submenu in the main menu, a free function in `src/core/ui/` that `module_check` drives, holds Stack (Off, Seconds, Thirds, Fourths and Fifths) and Inversion (Root, 1st, 2nd and 3rd). Its value shows the stack and the number of voices playing, such as "Thirds, 3 voices". Its keys are `chordStack` and `chordInversion`.
- A core `Chord` turns the stack and inversion into each voice's move. Channel n moves (n − 1) × k allowed notes, where k is 1 for Seconds up to 4 for Fifths. Inversion r moves the lowest r voices up a period, and an inversion of at least the number of voices carries on by whole periods.
- The move by allowed notes sits in `TuningTable`, next to `nextAllowedNote`.
- In both chains the latch picks a note, a `TableNote`, and turns it into volts after the round mode and the chord's move.
- Chord tones are held only to the output limit, not to Quantize → Slew's neighbour limit, and the chord is inside the strength, as **Chord tones** says.

#### Traps

- Fixed semitone offsets give the scale's chord tone only part of the time, since the latch holds its note at a halfway point. In a walk up and down C major, +3 semitones gave the scale's third 13 times of 14, +4 semitones 9 times, and +7 the fifth 12 times (measured).
- PolyQuanta copies a mono input to every channel, so with Channels on Auto a mono input plays one voice.
- Each channel has its own latch on its own input, so with a poly input each channel stacks on its own note.
- In a scale of one note every move is whole periods, so the chord is octaves of that note, as **Scales keep a note** allows.
- Each voice's move is up to k inline table steps, or a fixed cost with an index of the allowed notes: 0–50 ns with 16 voices, and none with chords off (inferred).

#### Acceptance

- `core_tests` show the moves: Thirds in C major on C, D and B play C–E–G, D–F–A and B–D–F; each inversion; a pentatonic scale; 19-EDO; Bohlen-Pierce, where an inversion moves a tritave; and a one-note scale.
- `module-check` drives the Chord menu and shows Stack and Inversion playing in both chains, a channel at 0% strength playing its input, and the keys round-tripping.
- `make -C tests/harness golden-check` passes unchanged with chords off.
- The benchmark, run alternately against main with chords off and on, is within run-to-run noise when off, and `docs/performance.md` takes the new numbers, with a chord row.
- `make quick` and `make core_tests` pass.

### M2e - Glissando

- **Status**: ⏳ Planned
- **Goal**: A Quantize → Glissando signal chain steps each note change through the scale or through every note, over the slew knob's time.
- **Depends on**: Shape Knob Curves, whose curve times the steps, and Chord Mode, whose note-first latch the steps start from.
- **Design**: **Glissando** in `docs/design.md`.

#### Scope

- The Signal chain submenu gets "Quantize → Glissando", saved as `quantizerPos` 2.
- The latch picks the note from the unslewed input, as in Quantize → Slew, followed by the round mode and the chord's move. A core `Glissando`, a per-channel stepper over the table's notes like `Slew`, then moves the output one note at a time to that note.
- A "Glissando notes" submenu beside the Signal chain submenu picks Scale or Every note, every note of the tuning, saved as `glissNotes`. In the other chains it's greyed with the reason "Needs Quantize → Glissando", as Average is when not summing.
- The slew knob's time, with Slew add and strum's time-stretch, is the whole glissando's time, and its steps follow Shape Knob Curves' curve, counted in notes, so at shape 0 they're evenly spaced.
- A new note during a glissando starts a new one from the note playing, over the whole time. A knob at 0, or a channel with its slew off, jumps to the note, as **Zero slew** says.
- In that chain the slew knobs read "Glissando", as **Knobs read like Rack's** says.
- After a width or table change the stepper starts on the latched note, as the slew starts on its target.
- New slew golden scenarios pin the glissando.

#### Traps

- Slew → Quantize with a slew already steps through the scale, with the slew's timing: a C4 to C5 step in C major with a 100 ms slew changed note at 9, 29, 48, 70, 111, 182 and 328 ms (measured).
- With Directional, a wobble across a boundary flips the note, as **Directional and wobble** says, so it becomes a one-step glissando.
- Every note in 120-EDO is 120 steps an octave, close to a slide, and an unequal tuning steps through its own notes.
- A start-delay strum holds the note and then starts the glissando, so **Strum on note changes** holds.
- The stepper's countdown replaces the slew's arithmetic, about 0 ns net (inferred).

#### Acceptance

- `core_tests` show a glissando playing each scale note, or every note, between the two notes, evenly spaced at shape 0 and over the slew's time, and a new note mid-glissando starting from the note playing.
- `module-check` drives the Signal chain and Glissando notes submenus, shows the greyed item's reason and the slew knobs' "Glissando" label, and round-trips the keys.
- `make -C tests/harness golden-check` passes with the new scenarios, and the others unchanged.
- The benchmark, run alternately against main, is within run-to-run noise, and `docs/performance.md` takes the new numbers, with a glissando row.
- `make quick` and `make core_tests` pass.

## v2.3.0 — Chance

Randomizing that stays musical: each knob's own range, amount and chance, driven per channel by poly triggers and CV.

### M3a - Randomize Settings per Knob

- **Status**: ⏳ Planned
- **Goal**: Each slew, offset and shape knob randomizes within its own range, by its own amount and chance, set in its menu, and Rack's Randomize follows those settings.
- **Depends on**: Settings in the Core, whose settings, patch JSON, menus and "Apply to ▸" batch helper the randomizer joins, and Offsets in Steps, whose offsets in steps the offset ranges use.
- **Design**: **Randomize per knob**, **Apply to**, **Randomize defaults**, **Batch ticks**, **Randomize ranges**, **Steps bounce off the range**, **PUSH ME always randomizes**, **Rack's Randomize follows the ticks** and **Features shared through the core** in `docs/design.md`.

#### Decisions

- The randomizer lives in `src/core/Randomizer.hpp` and `.cpp`, as **Features shared through the core** asks, so PolyQuantaXL and PolyFlux can use it with their own knobs.
- It holds each knob's settings as plain data, the bouncing step, each knob's chance draw, and its own xoroshiro128+ generator (https://prng.di.unimi.it/), the one Rack uses, since core code can't include Rack.
- The module seeds the generator from Rack's random numbers, and the core tests from a fixed seed.
- The module keeps the Rack side: reading the knobs into the randomizer and writing back the knobs it moved, as `doRandomize`'s param writes stay in the module under Settings in the Core.
- The randomizer's header is Jansson-free, with its JSON in a separate file beside the core settings' JSON, as Settings in the Core lays them out.
- The randomizer's per-knob settings and "Shapes follow channel 1" replace `RandomizeSettings`' scope flags, locks, allows and `amount` in `src/core/QuantaSettings.hpp`, and their keys, `randSlew`, `randOffset`, `randShapes`, `randMaxPct` and the lock and allow keys, leave `SettingsJson`'s randomize pair. The randomizer's own JSON pair saves its keys, and the module's `dataToJson` and `dataFromJson` call it beside `settingsToJson` and `settingsFromJson`. `RandomizeSettings` keeps Auto, Sync and the Time knob's values, with their keys, until New Panel with Chance and Poly Inputs removes them.
- The Randomize menus are built in `src/core/ui/` beside Settings in the Core's menus, taking the randomizer's settings, and their "Apply to ▸" is that milestone's batch helper.
- Patches save each kind's settings as arrays with one entry per knob, and "Shapes follow channel 1" as one value.

#### Slices

| Slice | Status | Delivers |
| --- | --- | --- |
| Randomizer core | ⏳ Planned | Each knob's settings, the bouncing step, the chance draw and the generator in `src/core`, with core tests |
| Knob menus and patches | ⏳ Planned | Each knob's Randomize section, Apply to, the batch ticks, the module randomizing through the core, its patch keys, and Rack's Randomize |

#### Randomizer core slice

**Scope**

- Add `src/core/Randomizer.hpp` and `.cpp`, with the settings of 16 slew, 16 offset and 2 shape knobs: the tick, Amount, Chance, and the range's min and max in each knob's stored unit, plus "Shapes follow channel 1". An offset's range is stored in volts, as Offsets in Steps keeps the offset knobs, and its step and range work in whole steps of the tuning playing.
- Give the settings the values of **Randomize defaults**; an offset range's default is ±2 periods in steps of the tuning playing when the setting takes it.
- Add the step of **Steps bounce off the range**, taking the knob's value, its range, and the product of the amounts it's given.
- Add each knob's chance draw, its Chance times the chance it's given, which counts as 100% until New Panel with Chance and Poly Inputs passes the channel's CV.
- Add the settings' JSON in a separate file beside the core settings' JSON, giving the defaults for missing keys.
- Add the new source to `tests/Makefile`'s list of core sources, and its tests as `tests/RandomizerTests.cpp`.

**Traps**

- Today's step is clamped at the knob's ends, which at the default 100% Amount leaves 50.0% of the offsets on ±10 V, 50.1% of the slews at an end and 50.5% of the shapes on ±1 (measured, 4,000 presses per Amount on the real module).
- Bouncing a step of up to ± the range's width spreads values evenly at every Amount: 1.0% of values within 0.5% of an end at both 100% and 10% Amount, against 50.4% and 8.2% for clamping, with median steps of 0.29 and 0.047 of the range (measured on the formulas, 200,000 events per row).
- A step is never wider than its range, so one bounce always lands inside it (inferred).
- Rounding an even pick to whole steps gives the two end steps half the chance of the others; bouncing within half a step past each end before rounding keeps every step equally likely (inferred).
- An offset knob keeps its value in volts and plays the step nearest it, and in an unequal tuning a step is the period over its number of notes, so a step can land between the tuning's notes, as Offsets in Steps says.
- Core code compiles as C++11 without Rack, and `core_tests` builds as C++17 without the plugin's `-funsafe-math-optimizations`.
- Rack's `Xoroshiro128Plus::seed` runs the generator once after seeding, since a bad seed gives a bad first result (read in the Rack SDK's `random.hpp`).

**Acceptance**

- With a fixed seed, values spread evenly over the range at 100%, 50% and 10% Amount within a tolerance, and no step is wider than the amounts × the range's width: core tests in `tests/RandomizerTests.cpp`.
- A knob outside its range lands inside it after one step, and a range whose min equals its max holds the knob there: core tests.
- At 100% Amount every whole step of an offset range comes up equally often within a tolerance: core tests.
- A knob's chance passes at its rate within a tolerance, and an unticked knob never changes: core tests.
- The settings round-trip through JSON, and missing keys give the defaults: core tests.
- `make quick` and `make core_tests` pass.

#### Knob menus and patches slice

**Scope**

- Replace each slew, offset and shape knob's lock or allow item with the Randomize section of **Randomize per knob** and **Apply to**, built in `src/core/ui/` from the shared `hi::ui::menu` items and slider quantities in `MenuHelpers.hpp`, with "Apply to ▸" from Settings in the Core's batch helper.
- Show each range in its knob's unit: an offset's in tuning steps, as `StepOffsetQuantity` shows the knob, snapping to whole steps; a slew's as times, as the slew knobs show them; and a shape's from -1 to 1.
- Stop each range slider at the other's value, as **Randomize ranges** says.
- Replace the module menu's "Randomize Scope" with a "Randomize" submenu holding the batch ticks and "Shapes follow channel 1".
- Make `doRandomize()` call the core for each event: PUSH ME skips each knob's chance, and TRIG/CLK's and the Auto timer's events pass through it.
- Override `onRandomize` so Rack's Randomize gives each ticked knob a fresh pick within its range and changes nothing else.
- Save and load the settings through the core's helpers in `dataToJson` and `dataFromJson`, and drop the keys `randSlew`, `randOffset`, `randShapes`, `randMaxPct`, `lockSlew1` to `lockSlew16`, `lockOffset1` to `lockOffset16`, `allowSlew1` to `allowSlew16`, `allowOffset1` to `allowOffset16`, and the shapes' lock and allow keys.
- Remove the scope flags, the lock and allow arrays, `randSpanClamp`, and `RandomizeSettings::amount`, saved as `randMaxPct`, which repeats the Amount knob.
- Update `README.md`, `docs/architecture.md` and `src/PolyQuanta.cpp`'s header comment, and add the change to `CHANGELOG.md`'s `[Unreleased]`.

**Traps**

- Rack's Randomize ignores today's locks: with all 34 locks set it changed all 34 knobs, plus Time, Amount, both randomize switches, both global knobs and their mode switches, and the 16 quantize-button placeholders (measured, 200 runs in the harness).
- Rack's default `Module::onRandomize` randomizes every param, so an override that doesn't call it leaves the rest alone (read in the Rack SDK's `engine/Module.hpp`).
- Rack's menu sliders, `rack::ui::Slider`, can only be dragged or double-clicked to reset, never typed into, so snapping is what makes exact offset ranges reachable.
- An offset range can span the offset knob's whole ±10 V, which is hundreds of steps in a large EDO, so a drag must still be able to land on one step (inferred).
- The knobs' menus are built in their widgets' `appendContextMenu`, which today shows the lock or the allow item by the kind's scope.
- `doRandomize()` runs on the audio thread and writes the knobs itself, and `process()` allocates nothing and takes no locks.
- The harness programs never call `rack::random::init()`: without it, 10 TRIG pulses moved no slew knob in a throwaway harness driver, and with it each pulse did (measured), so `module-check` seeds Rack's random numbers before the module seeds the core's generator from them.
- Settings in the Core's round-trip case in `module-check` covers every key the module writes, the randomize scope, lock and allow keys included, so it changes with the keys this slice replaces.

**Acceptance**

- Each slew, offset and shape knob's menu offers the tick, Amount, Chance, the range's min and max, and Apply to with All, Odd and Even, or Apply to both shapes on a shape knob: `module-check`.
- Apply to copies the tick, Amount, Chance and range to the chosen knobs of the same kind and to no other knob: `module-check`.
- A batch tick ticks or unticks every knob of its kind, and shows ticked only while all of them are: `module-check`.
- A range's min slider can't pass its max, nor its max its min: `module-check`.
- PUSH ME moves every ticked knob within its range even at a knob Chance of 0%, and no unticked knob: `module-check`.
- Rack's Randomize puts every ticked knob within its range and leaves every other param unchanged: `module-check`.
- The settings survive a patch save and load, in the round-trip case: `module-check`.
- `make quick`, `make core_tests`, `make -C tests/harness golden-check` and `make -C tests/harness module-check` pass, and the benchmark, with old and new builds run alternately, shows no change beyond run-to-run noise.
- Spot check: with an offset range of 0 to +7 steps, a few presses of PUSH ME keep every offset within it.

#### Release checks

- Manual: in VCV Rack, setting a narrow range on an offset knob and applying it to all offsets keeps randomized notes in that range.

#### Not included

- Poly triggers, the panel's Chance knob and the Amount and Chance CV inputs, which is New Panel with Chance and Poly Inputs.

### M3b - New Panel with Chance and Poly Inputs

- **Status**: ⏳ Planned
- **Goal**: A new panel keeps each channel's controls together, and poly triggers, the panel's Chance knob, and Amount and Chance CV choose for each channel whether its knobs randomize and how far, in place of the built-in timer and clock sync.
- **Depends on**: Randomize Settings per Knob, whose core draws each knob's chance and step.
- **Design**: **Two chance gates**, **Poly trigger and CV**, **Trigger thresholds**, **Shapes ride channel 1**, **PUSH ME always randomizes**, **No built-in clock**, **Channels grouped on the panel**, **The panel keeps its art** and **The randomize panel** in `docs/design.md`, and the layout approved in this milestone's first slice.

#### Decisions

- The Time knob becomes the Chance knob, from 0 to 100% with a default of 100%, and the Amount knob stays as the master amount.
- The Auto and Sync switches give way to the Amount and Chance CV inputs, and TRIG/CLK becomes TRIG.
- The redesign starts as a layout on a plain panel that the developer tries in Rack, as **Layout modules instead of sketches** in `CLAUDE.md` says, and the panel's art is drawn over the approved layout last, keeping only what **The panel keeps its art** names from today's `res/PolyQuanta.svg`.
- The Panel layout slice places the Chance knob and the Amount and Chance CV inputs, and the Triggers, gates and CV slice makes them work.

#### Slices

| Slice | Status | Delivers |
| --- | --- | --- |
| Panel layout | ⏳ Planned | PolyQuanta's controls moved to the grouped layout on a plain panel with code-drawn labels, with lettering and look options as a menu choice, approved by the developer in Rack |
| Triggers, gates and CV | ⏳ Planned | The poly TRIG, the Chance knob's gate, the Amount and Chance CV inputs, and the clock's removal |
| Panel art | ⏳ Planned | `res/PolyQuanta.svg` drawn over the approved layout, and the README's panel image replaced |

#### Panel layout slice

**Scope**

- In its own session, with the developer, move every control of `PolyQuantaWidget` to a new layout on a plain panel, 14 HP wide unless the developer chooses a wider one while trying it, for them to install and try in Rack, as **Layout modules instead of sketches** in `CLAUDE.md` says.
- Group each channel's slew knob, offset knob, cents readout and light, as **Channels grouped on the panel** says.
- Place every other control: the rise and fall shapes, the global slew and offset knobs with their mode switches, IN and OUT, and the randomize section of **The randomize panel**, with the Time knob in the Chance knob's place.
- Add the Amount CV and Chance CV inputs in their places, read by nothing until the Triggers, gates and CV slice, and leave the Auto and Sync switches off the panel.
- Remove and renumber no param, input or output, so the module plays as before.
- Show each control's label on the plain panel, drawn in code, so the layout reads in Rack without hovering over each control.
- Offer the lettering and look options that can't be judged on a plain panel as a menu choice that switches between them.
- Record the approved layout, with each control's place in mm, and the chosen lettering and look in this slice's Evidence.

**Traps**

- The panel is 128.5 mm high, as every Rack panel is, and 71.12 mm (14 HP) wide, at 5.08 mm per HP (https://vcvrack.com/manual/Panel).
- Today's grid has 8 rows of two channels, each with both channels' slew knobs on the left, their lights and cents readouts in the middle, and their offset knobs on the right (read in `PolyQuantaWidget` in `src/PolyQuanta.cpp`).
- Today's bottom rows hold IN, the Auto switch, TRIG/CLK, the Sync switch and OUT at y = 122 mm, the Time and Amount knobs at y = 114 mm, and PUSH ME at y = 106 mm (read in the widget's constants).
- A jack is wider than a switch, so the two CV inputs take more room than the switches they replace (inferred).
- v2.2.0 adds no panel control, since its features are set from menus and the slew knobs, as **Quantizer features take no CV** says.
- Rack draws no SVG `<text>`, so the labels are widgets, such as Rack's `ui::Label`, which draws a text with a font size, colour and alignment (read in the Rack SDK's `include/ui/Label.hpp`), or a small text widget; the tooltips still name each control, from `configParam`, `configInput` and `configOutput`.
- Rack's `SvgPanel::setBackground` swaps a panel's SVG while the module is in the patch (read in the Rack SDK's `app/SvgPanel.hpp`), so a menu choice can switch between panel variants.

**Acceptance**

- `make quick` and `make core_tests` pass.
- Spot check: the developer approves the layout, its lettering and its look in Rack.

#### Triggers, gates and CV slice

**Scope**

- Rename `RND_TIME_PARAM` to the Chance knob's param, labelled "Chance", 0 to 100% with a default of 100%, and remove `RandomTimeQuantity`.
- Remove `RND_AUTO_PARAM`, `RND_SYNC_PARAM` and the quantize-button placeholders `QZ1_PARAM` to `QZ16_PARAM` from `ParamId`, with the placeholders' comment.
- Read every channel of TRIG: a mono cable is one trigger with one first-gate draw for every channel, and a poly cable's channel N triggers channel N's slew and offset knobs through its own draw.
- Read TRIG with a low threshold of 0.1 V and a high one of 1 V, as **Trigger thresholds** says, which fixes TRIG stops firing when its low sits above 0 V.
- Randomize the shapes on channel 1's trigger, as **Shapes ride channel 1** says.
- Read channel N's Amount and Chance CV, from the inputs the Panel layout slice placed, only at a trigger that fires channel N, with `getNormalPolyVoltage(10.f, N)`, 0–10 V as 0–100%, clamped, and pass them to the core's step and chance draw.
- Remove the free timer, the clock measurement, its ratios and their scheduler from `process()`, `hi::dsp::rndtime` from `src/core/KnobMaps.hpp` with its core tests, and the keys `rndAutoEnabled`, `rndSyncMode`, `rndTimeRawFree` and `rndTimeRawSync` with their `RandomizeSettings` fields.
- Delete with the clock code `rndPrevRatioIdx` and `rndNextFireTime`, which nothing reads.
- Add a poly-trigger scenario to the harness's benchmark, and update `docs/performance.md`.
- Update `README.md`, `docs/architecture.md`, `docs/dev-setup.md` where it names the benchmark's scenarios, and `src/PolyQuanta.cpp`'s header comment, and add the change to `CHANGELOG.md`'s `[Unreleased]`.

**Traps**

- TRIG/CLK reads only channel 1 today: pulses on channel 2 of a poly cable fired nothing (measured).
- Today, with Auto off and the switch at Sync, TRIG/CLK fires nothing: 0 events in 4 s of 10 Hz pulses, against 40 at Trig, 44 with Auto on at Trig and 39 with Auto on at Sync (measured).
- `Port::getPolyVoltage` gives a mono cable's voltage for every channel and 0 V for a channel a poly cable lacks, since `Port::setChannels` clears the channels above the count, and `getNormalPolyVoltage` gives its normal voltage for an unpatched input, which is what **Poly trigger and CV** asks for (read in the Rack SDK's `engine/Port.hpp`).
- Rack's manual asks for a low threshold of about 0.1 V and a high one of about 1 to 2 V (https://vcvrack.com/manual/VoltageStandards), while `dsp::SchmittTrigger` defaults to 0 V and 1 V and goes back to low only at or below its low threshold (read in the Rack SDK's `include/dsp/digital.hpp`).
- With TRIG's low level at 0.01, 0.05, 0.1 or 0.5 V between 10 V pulses, only the first of 10 pulses randomizes today, and at 0 V all 10 do (measured).
- Up to 16 Schmitt triggers run every sample while a poly cable is in TRIG, about 10 to 30 ns per sample, small beside `docs/performance.md`'s 16-channel numbers, and Rack's 4-wide `dsp::TSchmittTrigger<float_4>` may cost less (inferred).
- A session that measures timing runs alone, and the benchmark takes a few minutes.

**Acceptance**

- A mono trigger randomizes every channel's ticked knobs, a pulse on a poly cable's channel 2 only channel 2's slew and offset, and a channel the cable lacks never triggers: `module-check`.
- Pulses whose low level sits at 0.05 V fire on every pulse: `module-check`.
- The Chance knob at 0% stops every trigger but not PUSH ME, and at 50% passes about half of them within a tolerance, with one draw per trigger channel: core tests and `module-check`.
- Channel N's Chance CV at 0 V stops its knobs, a mono CV drives every channel, a channel a poly CV cable lacks counts as 0%, and an unpatched input as 100%: core tests and `module-check`.
- Channel N's Amount CV scales its knobs' steps, 0 V holding them and 10 V giving the full step: core tests.
- The shapes change only on channel 1's trigger, and take channel 1's CV only with "Shapes follow channel 1" on: `module-check`.
- Rack's Randomize leaves the Chance and Amount knobs unchanged: `module-check`.
- `make quick`, `make core_tests`, `make -C tests/harness golden-check` and `make -C tests/harness module-check` pass, and the benchmark, with old and new builds run alternately and the poly-trigger scenario, has its numbers in `docs/performance.md`.
- Spot check: a 4-channel random gate pattern into TRIG re-rolls channels 1 to 4 each on its own.

#### Panel art slice

**Scope**

- Draw `res/PolyQuanta.svg` over the approved layout, with its chosen lettering and look, keeping the background, the HI logo and the hand-drawn smiley from today's file, and load it in place of the plain panel.
- Remove the layout's code-drawn labels, and its lettering and look menu choice with the panel variants it switched between.
- Replace `res/images/PolyQuanta.png`, the README's panel image, with an image of the new panel.
- Add the new panel to `CHANGELOG.md`'s `[Unreleased]`.

**Traps**

- Rack draws only an SVG's paths, shapes and gradients, never its `<text>` or `<image>` elements (read in the Rack SDK's `dep/include/nanosvg.h`), so every label is converted to paths, as Rack's panel guide asks (https://vcvrack.com/manual/Panel).
- Today's `res/PolyQuanta.svg` holds a hidden `components` layer, `display:none`, of component markers at the 12 HP panel's positions, which Rack doesn't draw, so the redraw drops it (read in the file).
- The art is drawn to the widget's mm constants, which are kept in step with it by hand.

**Acceptance**

- `make quick` and `make core_tests` pass.
- Spot check: in VCV Rack, every knob, button, jack, readout and light sits on its drawn place and label, with each channel's controls together.

#### Release checks

- Manual: in VCV Rack, PolyQuanta's new panel shows each channel's controls together, and the Chance knob and the Amount and Chance CV inputs with their labels.

#### Not included

- A timer or clock of PolyQuanta's own, as **No built-in clock** says.

## v2.4.0 — PolyQuantaXL

PolyQuantaXL, a larger PolyQuanta with per-channel signal chains, assignable CV inputs, input-to-output mixing and scale morph.

### M4a - PolyQuantaXL Layout Module

- **Status**: ⏳ Planned
- **Goal**: PolyQuantaXL is registered in the plugin as a layout module, with its starting jacks, controls, lights and menus in place on a plain panel and doing nothing, for the developer to try in Rack.
- **Depends on**: Settings in the Core, whose menus in `src/core/ui/` XL's layout shows, and New Panel with Chance and Poly Inputs, whose grouped layout and randomize section XL's layout copies.
- **Design**: **PolyQuantaXL**, **Channels grouped on the panel**, **The randomize panel** and **Features shared through the core** in `docs/design.md`.

#### Decisions

- XL starts as a layout module, as `CLAUDE.md`'s override **Layout modules instead of sketches** says, and its feature milestones fill it in.
- The width, jacks, controls and menus planned for XL are starting points: each later milestone's plan is checked against the layout as the developer leaves it.
- XL's module file holds only its Rack wiring: its params and ports, its widget, and which core menus it shows. Its logic is the core's, as **Features shared through the core** says.
- XL's params, ports and lights are grouped by section, with no placeholders, since XL has no older patches to load.
- Nothing of XL's comes back to PolyQuanta in this release, so PolyQuanta's panel and menus stay as the releases before leave them.

#### Slices

| Slice | Status | Delivers |
| --- | --- | --- |
| Second module | ⏳ Planned | XL registered, the harness linking two modules, and `template/` replaced by the SDK's `helper.py createmodule` |
| Layout | ⏳ Planned | XL's starting panel, jacks, controls, lights and menus, doing nothing, with the mixing models as a menu choice |

#### Second module slice

**Scope**

- `plugin.json` gains XL's entry with the slug `PolyQuantaXL`, its name, description and tags.
- `src/plugin.cpp` and `src/plugin.hpp` register `modelPolyQuantaXL`, from a new `src/PolyQuantaXL.cpp`.
- `tests/harness/Makefile` builds and links both module files into every harness program.
- `template/` is deleted, and `docs/dev-setup.md` gains an "Adding a module" section: `helper.py createmodule`, the registration in `src/plugin.cpp` and `src/plugin.hpp`, the harness, and `tests/Makefile`'s source list.
- `docs/architecture.md` describes two modules sharing the core.

**Traps**

- Registering `modelPolyQuantaXL` in `src/plugin.cpp` alone makes every harness program's link fail with `undefined reference to 'modelPolyQuantaXL'`, since each one `#include`s `src/PolyQuanta.cpp` and links `src/plugin.cpp`'s object (measured).
- Two module files with namespace-scope helpers of the same name and external linkage break the one-definition rule once the harness links both (inferred), so such helpers go in the core or are `static`.
- A module's slug never changes after its release, while its name may (https://vcvrack.com/manual/Manifest).
- The SDK's `helper.py createmodule` adds a module's `plugin.json` entry and its source file from a panel SVG's components layer (https://vcvrack.com/manual/PluginDevelopmentTutorial).
- `template/` is out of date: its README lists `plugin_template.cpp` and `.hpp`, which don't exist, its overview names Rack 2.6.4, and its 128 × 380 px panel, labelled 4 HP, is about 8.5 HP wide in Rack.
- `tests/Makefile` lists the core sources by hand, while the plugin's `Makefile` and CI's builds pick up `src/` by wildcard.
- `CLAUDE.md` names `template/` and its docs and calls PolyQuanta the plugin's one module; the advisor changes it, since the project's rule file is the advisor's.

**Acceptance**

- The plugin builds with both modules: `make quick`.
- Every harness program links with both modules registered, and PolyQuanta's goldens and module check still pass: `make -C tests/harness`, `golden-check` and `module-check`.
- The core tests pass: `make core_tests`.
- The docs stay within their limits: `pwsh ~/.claude/skills/tracker/scripts/check-docs.ps1`.

#### Layout slice

**Scope**

- A plain panel, starting at 36 HP, whose width the developer settles between 36 and 48 HP on it.
- PolyQuanta's controls, jacks and lights as its new panel places them: each channel's controls together, as **Channels grouped on the panel** says, and the randomize section of **The randomize panel**, with IN and OUT as IN A and OUT 1.
- IN B, OUT 2–4, MOD 1–4 each with an attenuverter and a light, and a poly trigger out for each channel's note changes.
- Knobs for the morph position, the global strength and the stickiness.
- XL's menus in place, ticking and showing their settings without effect: PolyQuanta's menus from the core, each channel's signal chain and strum items, the Channels submenu and the wider "Apply to ▸" sets of **Channel sets**, and each MOD input's targets and depths.
- A "Mixing model" menu choice that shows each model's controls in turn: channel groups, with IN B's level knob and an output split switch; a mix matrix, with a level knob for each input and output; and a per-channel routing table, in menus only.
- Each control's label drawn in code on the plain panel, as PolyQuanta's new panel was laid out, so the layout reads in Rack without hovering.
- A harness module check for XL.

**Traps**

- `res/PolyQuantaXL.svg` is a placeholder from September 2025: a 78 HP canvas with PolyQuanta's 12 HP-era art centred on it, a hidden components layer of 50 markers and no text (measured).
- Rack's panels are 128.5 mm tall and a multiple of 5.08 mm wide (https://vcvrack.com/manual/Panel).
- Rack draws no SVG `<text>`, so the labels are widgets, such as Rack's `ui::Label` (read in the Rack SDK's `include/ui/Label.hpp`), and the tooltips name each control from `configParam`, `configInput` and `configOutput`.
- One HP is 15 px at Rack's 100% zoom, where a module is 380 px tall (`RACK_GRID_WIDTH` and `RACK_GRID_HEIGHT` in the SDK's `app/common.hpp`), so 36 HP is 540 px and 48 HP is 720 px.
- 36 HP comes from about 10 mm between jacks: a 4 HP column holds 2 jacks across and about 9 rows (inferred).

**Acceptance**

- No control overlaps another or sits off the panel, in each mixing model: XL's module check.
- The plugin builds and XL's module check passes: `make quick` and `make -C tests/harness module-check`.
- Spot check: the developer installs the build, puts XL beside a patch, and tries its knobs, jacks and menus, and each mixing model from its menu.

#### Not included

- What XL's controls do, which is PolyQuantaXL on the Shared Engine.
- XL's panel art, which is PolyQuantaXL Panel Art.

### M4b - PolyQuantaXL on the Shared Engine

- **Status**: ⏳ Planned
- **Goal**: PolyQuantaXL plays as PolyQuanta does, through the core's settings, menus and engine, and its trigger out fires on each channel's note change.
- **Depends on**: PolyQuantaXL Layout Module, which registers XL and places its controls, and Engine in the Core, whose `hi::dsp::QuantaEngine` XL runs.
- **Design**: **PolyQuantaXL** and **Features shared through the core** in `docs/design.md`.

#### Open questions

- Whether a channel's trigger fires when its note changes or when its output starts toward the new note after its strum delay, and whether each glissando note fires one.

#### Slices

| Slice | Status | Delivers |
| --- | --- | --- |
| Shared engine | ⏳ Planned | XL's IN A, OUT 1 and PolyQuanta's controls run the core's engine, settings, menus and patch JSON |
| Note-change triggers | ⏳ Planned | The poly trigger out fires on each channel's note change |

#### Shared engine slice

**Scope**

- XL's `process()` fills `hi::dsp::QuantaEngine`'s per-call struct from IN A and its PolyQuanta controls, and writes OUT 1 and its lights, as PolyQuanta's does.
- XL's settings, menus and patch JSON are the core's, so XL saves and loads every setting PolyQuanta does.
- XL's knobs randomize through the core randomizer, from its PUSH ME, TRIG, Chance and Amount, as PolyQuanta's do.
- IN B, OUT 2–4 and MOD 1–4 do nothing until their milestones.
- A harness program runs XL and PolyQuanta through the golden scenarios on all 16 channels and compares them, and XL's module check saves and loads every setting.
- The benchmark runs XL too, and `docs/performance.md` gains its figures.
- `README.md` gains a PolyQuantaXL section, `docs/architecture.md` XL's signal path, `docs/dev-setup.md` XL's harness targets, and `CHANGELOG.md` an Added entry.

**Traps**

- When the latch moved into the core, GCC with `-O3 -funsafe-math-optimizations` changed Slew → Quantize's outputs by 1 ulp in 13 trajectories once a helper went out of line (measured), so XL and PolyQuanta can differ by an ulp where the compiler inlines the engine differently in each module file (inferred).
- PolyQuanta's latch goldens pin channel 0 and its slew goldens one channel, so only the comparison checks the other channels.
- `CLAUDE.md` describes `docs/performance.md` and the harness for PolyQuanta alone; the advisor changes it.

**Acceptance**

- XL's outputs match PolyQuanta's within a small tolerance on every golden scenario and channel: the harness comparison.
- XL restores every setting it saves: XL's module check.
- The plugin, the core tests and PolyQuanta's goldens pass: `make quick`, `make core_tests` and `golden-check`.
- XL's CPU use is measured: the benchmark, recorded in `docs/performance.md`.
- Spot check: the developer swaps XL in for PolyQuanta in a patch and hears the same voices.

#### Note-change triggers slice

**Scope**

- The engine reports each channel's note changes, and the trigger out sends a trigger on that channel for each.
- The per-channel trigger pulses are a core piece, without Rack, holding each channel's pulse as Rack's `dsp::PulseGenerator` does, so PolyFlux's GATE reuses it.

**Traps**

- Rack's voltage standards give a trigger's level and length (https://vcvrack.com/manual/VoltageStandards).
- Rack's `dsp::PulseGenerator` holds one float of state, the pulse's time left (read in the Rack SDK's `include/dsp/digital.hpp`), and core code can't include Rack.
- Strum delays a channel's output after its input changes note, as **Strum on note changes** says, so the note change and the output's move apart while a strum delay runs.
- A channel at 0% strength skips the latch, as **Raw voices at 0%** says, so it has no note to change (inferred).

**Acceptance**

- A channel's note change gives one trigger on that channel, and a held or gliding note none: core tests of the engine's note changes and the pulses, and XL's module check for the output.
- Spot check: the trigger out into an envelope plays a note on each change.

### M4c1 - Per-Channel Signal Chains

- **Status**: ⏳ Planned
- **Goal**: Each of PolyQuantaXL's channels has its own signal chain and strum switch, and XL's "Apply to ▸" submenus also reach channels 1–8, 9–16 and ticked channels.
- **Depends on**: Glissando, whose Quantize → Glissando a channel can pick, and PolyQuantaXL on the Shared Engine, which XL's channels run on.
- **Design**: **Per-channel signal chains** and **Channel sets** in `docs/design.md`.

#### Open questions

- Whether a channel with strum off keeps its place in the strum's order, leaving a gap, or is left out so the others close up.

#### Scope

- Each channel's menu picks its signal chain, Slew → Quantize, Quantize → Slew or Quantize → Glissando, and turns its strum on or off, beside the slew switch every channel has.
- XL's "Apply to ▸" submenus, from the core's batch helper, offer 1–8, 9–16 and Ticked channels besides All, Odd and Even, and a Channels submenu in XL's main menu ticks the channels, as **Channel sets** says. PolyQuanta's keep All, Odd and Even.
- The engine branches per channel where it now branches once, and PolyQuanta passes its one chain to every channel.
- XL's patches save each channel's chain and strum switch, and the ticked channels.

#### Traps

- PolyQuanta's signal chain is module-wide, saved as `quantizerPos`.
- Each channel already has a slew switch, saved as `slewDisabledMask`.
- The core's batch helper applies a per-channel setting to All, Odd, Even or a chosen set, and its "Apply to ▸" submenu offers All, Odd and Even.
- PolyQuanta's latch goldens pin channel 0 in 120 scenarios and its slew goldens one channel, so channels in different chains need goldens of their own.
- A branch per channel where there's one per sample now costs about nothing (inferred).
- `strum::assign` gives the channel at index `ch` of the `N` playing a delay of `spread × ch` going Up and `spread × (N − 1 − ch)` going Down.

#### Acceptance

- Each "Apply to ▸" set reaches exactly its channels, and the engine runs each channel in its own chain with its own strum switch: core tests.
- Channels in mixed chains play as recorded: new goldens, with `golden-check`.
- PolyQuanta's goldens stay byte-identical, and CPU use stays within run-to-run noise: `golden-check` and the benchmark.
- XL's menus set each channel's chain and strum switch and apply them to each set, and the settings and ticks are restored on load: XL's module check.
- Spot check: the developer gives a bass voice Slew → Quantize and the others Quantize → Slew, and hears each.

#### Not included

- A switch to take a channel out of the quantizer, since a channel at 0% strength plays its input, as **Raw voices at 0%** says.
- Offsets in volts or cents for a channel, since offsets move by steps, as **Offsets in steps** says.

### M4c2 - Assignable CV Inputs

- **Status**: ⏳ Planned
- **Goal**: PolyQuantaXL's MOD 1–4 each modulate the targets ticked in its menu by its own depth for each, per channel from a poly cable and on every channel from a mono one.
- **Depends on**: Quantize Strength per Channel, Vibrato and PolyQuantaXL on the Shared Engine, whose strength, vibrato and engine the MOD inputs modulate.
- **Design**: **Assignable CV inputs** in `docs/design.md`.

#### Scope

- Each MOD input's menu ticks its targets and sets a depth for each, and its attenuverter scales the whole input.
- The first targets: each channel's slew time, offset in the tuning's steps and quantize strength, and the vibrato's rate and depth.
- Modulation goes into `hi::dsp::QuantaEngine`'s per-call struct each sample and is added to each target's setting there, never written into the settings.
- Each MOD light shows its input.
- XL's patches save each input's targets and depths.

#### Traps

- `Port::getPolyVoltage` gives a mono cable's voltage for every channel and 0 V for a channel a poly cable lacks, since `Port::setChannels` clears the channels above the count (read in the Rack SDK's `engine/Port.hpp`), as Rack's polyphony standard asks (https://vcvrack.com/manual/VoltageStandards).
- Modulating a channel's slew time bypasses the `KnobTime` cache, which runs `knobToSec`, a 3.4 ns `powf` (measured), only when a knob moves: up to about 55 ns per sample with 16 channels, about 17% over `docs/performance.md`'s 330 ns and well under 1% of the 20,833 ns budget (inferred).
- Menus write settings on the UI thread while `process()` reads them, and the `TablePublisher` is the only hand-off that needs ordering, so modulation kept inside the engine adds none (inferred).
- A channel at 0% strength skips and releases its latch, and starts again from its input when raised, so a CV sweeping a channel's strength through 0% re-seeds its latch each time (inferred).
- The vibrato's rate and depth are module-wide settings, so a poly cable gives each channel its own rate and depth only inside the engine, where each channel keeps its own phase (inferred).
- Rack's knobs don't show modulation by themselves (inferred), so the MOD lights are what shows it.

#### Acceptance

- A mono and a poly cable modulate each target by its depth on the right channels, and a poly cable with fewer channels leaves the rest unmodulated: core tests.
- Modulation leaves the saved settings and knob values at their base, and targets and depths are restored on load: XL's module check.
- PolyQuanta's goldens stay byte-identical: `golden-check`.
- XL's CPU use with every MOD input patched is measured: the benchmark.
- Spot check: a poly LFO into MOD 1, ticked to slew time, gives each voice its own glide.

#### Not included

- The morph position as a target, which is Scale Morph.

### M4c3 - Mixing Inputs to Outputs

- **Status**: ⏳ Planned
- **Goal**: PolyQuantaXL mixes IN A and IN B into its channels and sends them to OUT 1–4, by the model the developer picks on the layout module.
- **Depends on**: PolyQuantaXL on the Shared Engine, which the inputs and outputs feed.

#### Open questions

- Which mixing model XL builds, after the developer tries each on the layout module, as **PolyQuantaXL's routing** in `docs/design.md` asks.

#### Scope

- The model picked, built as the core's channel maps: from each input's channels to the engine's, and from the engine's to each output's.
- The layout's other models and its "Mixing model" choice are removed.
- XL's patches save the routing settings.

#### Traps

- Rack's cables carry at most 16 channels (https://vcvrack.com/manual/Polyphony), so appending IN B's channels after IN A's drops any past the 16th.
- A mix matrix needs an engine for each output: about 1.3 µs per sample for four, 6% of the budget, from `docs/performance.md`'s 330 ns for 16 channels (inferred).

#### Acceptance

- Each routing setting maps the right channels: core tests of the channel maps.
- Routed outputs play as recorded: XL's routing goldens, with `golden-check`.
- The routing settings are restored on load: XL's module check.
- XL's CPU use is measured: the benchmark.
- Spot check: two sequences into IN A and IN B come out on the outputs as the model routes them.

### M4d1 - Scale Morph

- **Status**: ⏳ Planned
- **Goal**: PolyQuantaXL holds two scales and morphs between them one note at a time, by a morph position that a MOD input can drive.
- **Depends on**: PolyQuantaXL on the Shared Engine and Assignable CV Inputs, whose targets gain the morph position.
- **Design**: **Scale morph** in `docs/design.md`.

#### Open questions

- Whether PolyQuanta's scale edits keep latched notes too, since the latch is shared: a held note within the stickiness of a halfway point would stay instead of being picked again from the input.
- Whether Scale B has its own root, or both scales share one.
- How the Scale menu holds both scales, and what its header names while an in-between scale plays, beside **The picked preset names the scale**.

#### Scope

- A second scale, Scale B, with its presets and Degrees editor from the core's Scale menu, in the tuning Scale A plays.
- The morph position, from a Morph knob and any MOD input ticked to it, picks a step from Scale A to Scale B.
- The steps' tables are built on the UI thread whenever either scale or the tuning changes, and handed to the engine as one set, which it indexes by the morph position.
- The latch keeps its note through a step while the note stays in the scale, and Directional keeps its direction.
- `ScaleMask` gets the morph's order, `TuningTable` and `TablePublisher` the set of tables, and `QuantLatch` the rule for a scale change.
- XL's patches save Scale B.
- The Quantizer Modes report's section 5, in `artifacts/scratch/report-quantizer-modes/report.md`, is the starting point.

#### Traps

- Any table change resets every channel's latch and Directional's direction tracker, through the change detector, so each morph step would reset them.
- `process()` never builds a table: the tables are built on the UI thread.
- A 120-EDO tuning table holds 6,136 bytes (measured), so a 120-EDO morph set, at most one table per note plus one, takes about 725 KB when every note changes, and a 12-EDO set a few KB (inferred).
- At each step, each channel whose note left the scale picks a new one through `nearestAllowedNote`, 32–43 ns (measured); otherwise a morph costs about nothing per sample (inferred).

#### Acceptance

- The morph's order moves the smallest step first and adds a note before removing one, so every step is one note from the last and never empty, in EDO, non-octave and unequal tunings: core tests.
- The latch keeps a note that stays in the scale through a step and moves one that left to the nearest allowed note: core tests.
- PolyQuanta's goldens stay byte-identical, or change only as the settled scale-change rule says: `golden-check`.
- Scale B and the morph position are restored on load: XL's module check.
- A morph driven by a MOD input is measured: the benchmark.
- Spot check: C major as Scale A, C minor as Scale B, and a slow LFO into a MOD input ticked to the morph position drift between them one note at a time.

### M4d2 - Randomized Routing

- **Status**: ⏳ Planned
- **Goal**: PolyQuantaXL's routing can be randomized on a trigger, through the core randomizer.
- **Depends on**: Randomize Settings per Knob, whose core randomizer this draws from, and Mixing Inputs to Outputs, whose channel maps this randomizes.
- **Design**: **Randomized routing** in `docs/design.md`.

#### Open questions

- Its form, which follows the mixing model, such as a trigger that shuffles the channels across the outputs, or a chance per channel of taking IN B instead of IN A on each trigger, and which jack triggers it.

#### Scope

- Randomized routing as settled, drawing from the core randomizer in `src/core/Randomizer.hpp`.
- XL's patches save its settings.

#### Traps

- The core randomizer holds its own xoroshiro128+ generator, which the module seeds from Rack's random numbers and the core tests from a fixed seed.

#### Acceptance

- A seeded randomizer routes the channels as expected on each trigger: core tests.
- Its settings are restored on load: XL's module check.
- Spot check: a clock into the trigger reshuffles two sequences across the outputs.

### M4e - PolyQuantaXL Panel Art

- **Status**: ⏳ Planned
- **Goal**: PolyQuantaXL's panel art is drawn over its approved layout, in the look of PolyQuanta's new panel.
- **Depends on**: Mixing Inputs to Outputs and Scale Morph, which settle the routing and morph controls on the panel, and New Panel with Chance and Poly Inputs, whose lettering and look XL's art follows.
- **Starts when**: Once the developer approves XL's layout as its feature milestones leave it.

#### Scope

- A session draws `res/PolyQuantaXL.svg` over the layout's positions, in the lettering and look of PolyQuanta's new panel, with a label for every control and jack, replacing the placeholder, and loads it in place of the plain panel.
- The layout's code-drawn labels go.
- `README.md` gains XL's panel image.

#### Traps

- Rack draws only an SVG's paths, shapes and gradients, never its `<text>` or `<image>` elements (read in the Rack SDK's `dep/include/nanosvg.h`), so every label is converted to paths, as Rack's panel guide asks (https://vcvrack.com/manual/Panel).
- The art is drawn to the widget's mm constants, which are kept in step with it by hand.
- "Export layout SVG (user folder)", in dev builds only, writes the widget's positions into Rack's user folder, which sessions never touch, so only the developer runs it.

#### Acceptance

- `make quick` and XL's module check pass.
- Spot check: in VCV Rack, every knob, button, jack, readout and light of XL's sits on its drawn place and label.

#### Release checks

- Manual: XL loads from the release's Linux and Windows packages, and its panel reads clearly at Rack's 100% zoom.

## v2.5.0 — PolyFlux

PolyFlux, a 16-channel clock, LFO and random sequencer with chance on every pulse, made to drive PolyQuanta and PolyQuantaXL.

### M5a - PolyFlux Layout Module

- **Status**: ⏳ Planned
- **Goal**: PolyFlux is registered in the plugin as a layout module, with its starting jacks, controls, lights, readouts and menus in place on a plain panel and doing nothing, for the developer to try in Rack.
- **Depends on**: Settings in the Core, New Panel with Chance and Poly Inputs and PolyQuantaXL Layout Module, whose menus, randomize section and second-module plumbing PolyFlux's layout uses.
- **Design**: **PolyFlux**, **Channels grouped on the panel**, **The randomize panel** and **Features shared through the core** in `docs/design.md`.

#### Decisions

- PolyFlux starts as a layout module, as `CLAUDE.md`'s override **Layout modules instead of sketches** says, and its feature milestones fill it in.
- The width, jacks, controls and menus planned for PolyFlux are starting points: each later milestone's plan is checked against the layout as the developer leaves it.
- PolyFlux's module file holds only its Rack wiring: its params and ports, its widget, and which core menus it shows. Its logic is the core's, as **Features shared through the core** says.
- PolyFlux's params, ports and lights are grouped by section, with no placeholders, since PolyFlux has no older patches to load.
- Its slug is `PolyFlux`.

#### Scope

- `plugin.json` gains PolyFlux's entry with the slug `PolyFlux`, its name, description and the tags "Clock generator", "Low-frequency oscillator", "Sequencer", "Random", "Polyphonic" and "Sample and hold", added with the SDK's `helper.py createmodule` as `docs/dev-setup.md`'s "Adding a module" section says.
- `src/plugin.cpp` and `src/plugin.hpp` register `modelPolyFlux`, from a new `src/PolyFlux.cpp`, and the harness builds and links it into every harness program.
- A plain panel, starting at 20 HP, whose width the developer settles between 16 and 24 HP on it.
- Each channel's ratio knob, Probability knob, light and ratio readout, together as **Channels grouped on the panel** says.
- The Tempo knob, the RUN button with its light, and the Length, Spread, Shape, Range and Mutate knobs.
- The randomize section of **The randomize panel**: PUSH ME, the Amount and Chance knobs, TRIG, and the Amount and Chance CV inputs.
- MOD 1 and 2, each with an attenuverter and a light.
- The CLOCK and RESET inputs, the GATE, LFO and STEP poly outputs, and the CLOCK and RESET outputs.
- PolyFlux's menus in place, ticking and showing their settings without effect: Channels, from 1 to 16; the LFO's range, ±5 V or 0–10 V; the loop length; each knob's Randomize section, with "Apply to ▸" and the sets of **Channel sets**; and each MOD input's targets and depths.
- Each control's label drawn in code on the plain panel, as PolyQuanta's and PolyQuantaXL's layouts are, so the layout reads in Rack without hovering.
- A harness module check for PolyFlux.

#### Traps

- A module's slug never changes after its release, while its name may (https://vcvrack.com/manual/Manifest).
- The manifest's tags must match its list of tag names, case-insensitive (https://vcvrack.com/manual/Manifest).
- PolyQuantaXL Layout Module links both module files into every harness program, since each one `#include`s `src/PolyQuanta.cpp` and links `src/plugin.cpp`'s object, so a third module file joins them or every link fails, as it did for XL (measured for XL).
- Two module files with namespace-scope helpers of the same name and external linkage break the one-definition rule once the harness links them all (inferred), so such helpers go in the core or are `static`.
- Rack's panels are 128.5 mm tall and a multiple of 5.08 mm wide (https://vcvrack.com/manual/Panel), so 20 HP is 101.6 mm.
- PolyQuanta's 14 HP panel holds a 16-channel grid of 32 trimpots in 8 rows 8.25 mm apart, from y = 41 to 99 mm (read in `PolyQuantaWidget`'s constants).
- PolyFlux has about 7 more jacks and 4 more knobs than PolyQuanta's new panel, which a column of 4 to 6 HP beside the grid holds, at about 10 mm between jacks (inferred).
- Rack draws no SVG `<text>`, so the labels are widgets, such as Rack's `ui::Label` (read in the Rack SDK's `include/ui/Label.hpp`), and the tooltips name each control from `configParam`, `configInput` and `configOutput`.
- Rack's polyphony page gives no rule for a generator's channel count, and its example, MIDI to CV, has the user set it in its menu (https://vcvrack.com/manual/Polyphony).
- `CLAUDE.md` describes the modules, the harness and `docs/performance.md` as PolyQuantaXL leaves them; the advisor changes it for a third module.

#### Acceptance

- No control overlaps another or sits off the panel: PolyFlux's module check.
- The plugin builds with its three modules, and every harness program links: `make quick` and `make -C tests/harness`.
- PolyQuanta's and XL's goldens and module checks still pass: `make -C tests/harness golden-check` and `make -C tests/harness module-check`.
- The docs stay within their limits: `pwsh ~/.claude/skills/tracker/scripts/check-docs.ps1`.
- Spot check: the developer installs the build, puts PolyFlux beside a patch, and tries its knobs, jacks and menus.

#### Not included

- What the clock's controls do, which is Clocks and Gates.
- PolyFlux's panel art, which is PolyFlux Panel Art.

### M5b - Clocks and Gates

- **Status**: ⏳ Planned
- **Goal**: Each of PolyFlux's channels pulses at its own ratio of one master clock, from the Tempo knob or CLOCK, on the poly GATE out, with RUN, RESET, and the CLOCK and RESET outs.
- **Depends on**: PolyFlux Layout Module, which registers PolyFlux and places its controls, and PolyQuantaXL on the Shared Engine, whose core per-channel pulses GATE uses.
- **Design**: **One clock, three outputs**, **Clock and reset per channel**, **Trigger thresholds** and **Features shared through the core** in `docs/design.md`.

#### Decisions

- Each channel keeps a phase over its own period in the core, which GATE reads here and the LFO and STEP outputs read later, so the three outputs stay in step, as **One clock, three outputs** says.

#### Open questions

- The Channels menu's default, which the developer picks while trying the layout module.

#### Slices

| Slice | Status | Delivers |
| --- | --- | --- |
| Clock core | ⏳ Planned | The master clock, each channel's ratio and phase, RUN and RESET in `src/core`, restored from git history, with core tests |
| Gates | ⏳ Planned | The GATE, CLOCK and RESET outs, the ratio knobs and readouts, the Channels menu, the patch JSON and the benchmark |

#### Clock core slice

**Scope**

- A core clock in `src/core/`, without Rack: the master's period from the Tempo knob, or from CLOCK's measured edges; each channel's ratio, from ÷64 to ×64, dividing by counting edges and multiplying by scheduling between them; each channel's phase; RUN; and RESET.
- The measurement, the scheduling and the ratio map come back from git history rather than being rewritten. At 1ed1334 they are `src/PolyQuanta.cpp`'s `process()`, lines 1793–1895, and `hi::dsp::rndtime` in `src/core/KnobMaps.hpp`, with its tests in `tests/KnobMapsTests.cpp`.
- CLOCK and RESET are read per channel, each channel measuring its own clock's period, as **Clock and reset per channel** says.
- The new sources join `tests/Makefile`'s list of core sources, with their tests.

**Traps**

- New Panel with Chance and Poly Inputs removes PolyQuanta's free timer, clock measurement, ratios and scheduler, `hi::dsp::rndtime` with its core tests, and `RandomTimeQuantity`.
- The history's free timer, at lines 1896–1912, isn't needed: the Tempo knob gives the master's period, so its multiplications are exact (inferred).
- The history's measurement moves its period a quarter of the way to each new one, so after a jump from 120 to 140 BPM it comes within 1% only at the 10th clock edge (inferred, from its formula), and meanwhile multiplied pulses bunch up or get cut at the next edge.
- Multiplying waits for two clock edges before its first measured period.
- ×64 of a clock above 750 Hz is more than one pulse per sample at 48 kHz (inferred).
- Core code compiles as C++11 without Rack, and `core_tests` builds as C++17 without the plugin's `-funsafe-math-optimizations`.

**Acceptance**

- Divisions, multiplications, the Tempo knob's period, RUN and RESET give the recorded pulse times for recorded clock sequences, on a mono and a poly clock: core tests.
- A clock trigger within 1 ms after a reset is ignored: core tests.
- `make quick` and `make core_tests` pass.

#### Gates slice

**Scope**

- PolyFlux's `process()` reads CLOCK, RESET and RUN into the core clock.
- GATE carries each channel's pulses, through the core's per-channel pulses, as 10 V gates whose length is Length's share of the channel's period, down to 1 ms triggers.
- The CLOCK and RESET outs carry the master's pulses and resets.
- Each channel's ratio knob shows and takes "÷4", "1×" and "×3", as `RandomTimeQuantity` did at 1ed1334, lines 1140–1182 of `src/PolyQuanta.cpp`.
- The lights show each channel's gate, and the readouts its ratio.
- The Channels menu sets how many channels the outputs carry.
- PolyFlux's patches save its settings.
- The benchmark runs PolyFlux, and `docs/performance.md` gains its figures.
- `README.md` gains a PolyFlux section, `docs/architecture.md` PolyFlux's clock, `docs/dev-setup.md` PolyFlux's harness check, and `CHANGELOG.md` an Added entry.

**Traps**

- Gates are 10 V while on, and triggers 10 V for 1 ms (https://vcvrack.com/manual/VoltageStandards).
- A module with CLOCK and RESET inputs ignores clock triggers for 1 ms after a reset, since each cable delays its signal by one sample (https://vcvrack.com/manual/VoltageStandards).
- `process()` allocates nothing, takes no locks, and builds no strings or logs.

**Acceptance**

- A mono clock drives every channel at its ratio, a poly clock's channel N drives channel N, and a channel the cable lacks never pulses: PolyFlux's module check.
- Every setting is restored on load: PolyFlux's module check.
- PolyFlux's CPU use is measured: the benchmark, recorded in `docs/performance.md`.
- `make quick`, `make core_tests` and `make -C tests/harness module-check` pass.
- Spot check: PolyFlux's GATE into PolyQuanta's TRIG re-rolls each voice on its own ratio.

### M5c1 - Chance on Every Pulse

- **Status**: ⏳ Planned
- **Goal**: Each of PolyFlux's channels passes each pulse by its Probability knob, and PUSH ME, TRIG, Amount and Chance re-roll its ratio and Probability knobs within their ranges, through the core randomizer.
- **Depends on**: Clocks and Gates, whose pulses this thins, and Randomize Settings per Knob, whose core randomizer, menus and chance draw this reuses.
- **Design**: **Probability per pulse**, **Randomize per knob**, **Two chance gates**, **PUSH ME always randomizes** and **Rack's Randomize follows the ticks** in `docs/design.md`.

#### Scope

- A draw for each channel's pulse, from the core randomizer's generator, which the module seeds from Rack's random numbers, so only the pulses that pass reach GATE and STEP.
- Each ratio and Probability knob's Randomize section, with "Apply to ▸" and the sets of **Channel sets**, from the core's menus.
- A ratio knob's range is in whole ratio positions, as an offset knob's is in whole steps of the tuning.
- The randomize section re-rolls the ticked knobs, as it does on PolyQuanta, and Rack's Randomize follows the ticks.
- PolyFlux's patches save each knob's randomize settings.

#### Traps

- The randomizer rounds an offset range to whole steps, bouncing within half a step past each end so every step is equally likely, and a ratio range in whole positions takes the same rule unchanged (inferred).
- Rack's default `Module::onRandomize` randomizes every param, so PolyFlux overrides it, as PolyQuanta does (read in the Rack SDK's `engine/Module.hpp`).
- The harness programs never call `rack::random::init()`, so PolyFlux's module check seeds Rack's random numbers before its randomize cases.

#### Acceptance

- With a fixed seed, each channel's pulses pass at its Probability within a tolerance, with one draw per pulse: core tests.
- PUSH ME moves every ticked ratio and Probability knob within its range and no unticked one, and Rack's Randomize leaves every other param unchanged: PolyFlux's module check.
- The randomize settings are restored on load: PolyFlux's module check.
- `make quick`, `make core_tests` and `make -C tests/harness module-check` pass.
- Spot check: with every Probability at 50%, a steady clock thins each channel's gates on its own.

### M5c2 - LFOs

- **Status**: ⏳ Planned
- **Goal**: PolyFlux's LFO out carries a wave over each channel's period, with its shape, Spread and range set on the panel.
- **Depends on**: Clocks and Gates, whose phases the waves follow, and Vibrato, whose core oscillator this grows.
- **Design**: **One clock, three outputs** and **LFO shapes and spread** in `docs/design.md`.

#### Scope

- Vibrato's core oscillator grows into one that the vibrato and the LFO share: the vibrato's sine, and the LFO's sine, triangle, ramps and square, each read from a channel's phase.
- Spread offsets each channel's phase by its share of the channels, and RESET realigns the phases.
- The LFO's range is ±5 V or 0–10 V, from its menu.
- The benchmark's PolyFlux figures cover the LFO.

#### Traps

- Core builds without the Rack SDK, so the sine is core's own polynomial, not `rack::simd::sin`.
- A sine for 16 channels costs about 15 ns per sample with a short polynomial (inferred).
- A ratio change mid-cycle mustn't make the wave jump (inferred).
- Rack's CV ranges are ±5 V bipolar and 0–10 V unipolar (https://vcvrack.com/manual/VoltageStandards).

#### Acceptance

- Each shape, the phase and Spread give the recorded values: core tests.
- Vibrato's core tests and PolyQuanta's goldens are unchanged: `make core_tests` and `make -C tests/harness golden-check`.
- PolyFlux's CPU use with the LFO patched is measured: the benchmark, recorded in `docs/performance.md`.
- `make quick` and `make -C tests/harness module-check` pass.
- Spot check: the LFO into PolyQuantaXL's MOD 1, ticked to slew time, gives each voice its own glide.

### M5d - Random Sequences

- **Status**: ⏳ Planned
- **Goal**: PolyFlux's STEP out holds each channel's value from its looping random sequence, which steps on each pulse that passes and gives a step a new value by the Mutate chance.
- **Depends on**: Chance on Every Pulse, whose passed pulses and generator the sequences use.
- **Design**: **Looping random sequences** and **PolyFlux** in `docs/design.md`.

#### Open questions

- Whether PUSH ME and Rack's Randomize re-roll the loops as well as the knobs.

#### Scope

- A core looping random sequence: each channel's loop of up to 16 values in fixed arrays, its length from the menu, Mutate's chance for each step, and Range in volts, drawing from the core randomizer's generator.
- STEP outputs each channel's value from one passed pulse to the next.
- PolyFlux's patches save each channel's loop, so a kept loop plays again on load.

#### Traps

- 16 loops of 16 values are up to 256 values in a patch.
- `process()` allocates nothing, so the loops are fixed arrays.

#### Acceptance

- With a fixed seed, 0% Mutate repeats a loop exactly, and 100% gives a new value on every step: core tests.
- The loops are restored on load: PolyFlux's module check.
- PolyFlux's CPU use is measured again: the benchmark, recorded in `docs/performance.md`.
- `make quick`, `make core_tests` and `make -C tests/harness module-check` pass.
- Spot check: STEP into PolyQuanta's IN and GATE into envelopes play a repeating phrase on every voice, which drifts as Mutate rises.

#### Not included

- A step row of knobs read by 16 playheads, one of the candidates in `docs/design.md`'s open question **PolyFlux's later motion**.

### M5e - Assignable CV Inputs on PolyFlux

- **Status**: ⏳ Planned
- **Goal**: PolyFlux's MOD 1 and 2 each modulate the targets ticked in their menus by their own depth for each, per channel from a poly cable and on every channel from a mono one.
- **Depends on**: LFOs and Random Sequences, whose Spread and Mutate are among the targets, and Assignable CV Inputs, whose core this reuses.
- **Design**: **PolyFlux** and **Assignable CV inputs** in `docs/design.md`.

#### Scope

- MOD 1 and 2 use the core of Assignable CV Inputs: each input's menu ticks its targets and sets a depth for each, its attenuverter scales the whole input, and its light shows it.
- The first targets are the tempo, Spread, Length and Mutate, and each channel's Probability and ratio.
- Modulation is added each sample and never written to the settings, so knobs, menus and patches keep the base values.
- PolyFlux's patches save each input's targets and depths.

#### Traps

- A mono cable modulates every channel, a poly cable each channel's own value, and a channel a poly cable lacks reads 0 V (https://vcvrack.com/manual/VoltageStandards).
- A modulated ratio changes a channel's period mid-cycle, as turning its ratio knob does (inferred).

#### Acceptance

- A mono and a poly cable modulate each target by its depth on the right channels: core tests.
- Modulation leaves the saved settings and knob values at their base, and the targets and depths are restored on load: PolyFlux's module check.
- PolyFlux's CPU use with both MOD inputs patched is measured: the benchmark, recorded in `docs/performance.md`.
- `make quick` and `make core_tests` pass.
- Spot check: a slow LFO into MOD 1, ticked to the tempo, speeds and slows every channel together.

### M5f - PolyFlux Panel Art

- **Status**: ⏳ Planned
- **Goal**: PolyFlux's panel art is drawn over its approved layout, in the look of PolyQuanta's new panel.
- **Depends on**: Assignable CV Inputs on PolyFlux, which settles the last of PolyFlux's controls on the panel, and New Panel with Chance and Poly Inputs, whose lettering and look PolyFlux's art follows.
- **Starts when**: Once the developer approves PolyFlux's layout as its feature milestones leave it.

#### Scope

- A session draws `res/PolyFlux.svg` over the layout's positions, in the lettering and look of PolyQuanta's new panel, with a label for every control and jack, and loads it in place of the plain panel.
- The layout's code-drawn labels go.
- `README.md` gains PolyFlux's panel image.

#### Traps

- Rack draws only an SVG's paths, shapes and gradients, never its `<text>` or `<image>` elements (read in the Rack SDK's `dep/include/nanosvg.h`), so every label is converted to paths, as Rack's panel guide asks (https://vcvrack.com/manual/Panel).
- The art is drawn to the widget's mm constants, which are kept in step with it by hand.

#### Acceptance

- `make quick` and PolyFlux's module check pass.
- Spot check: in VCV Rack, every knob, button, jack, readout and light of PolyFlux's sits on its drawn place and label.

#### Release checks

- Manual: PolyFlux loads from the release's Linux and Windows packages, and its panel reads clearly at Rack's 100% zoom.
