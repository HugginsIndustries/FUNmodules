# FUNmodules Milestones

Planned work, release by release, with each milestone's scope, acceptance criteria, and evidence. Its format and upkeep rules are in the tracker skill.

## v2.1.0 — Scala Tunings

PolyQuanta plays the right notes with working stickiness and far less CPU, and loads Scala scale files and other unequal tunings.

### M1h - Signal Path and Panel Fixes

- **Status**: ⏳ Planned
- **Goal**: PolyQuanta quantizes its Range offset, shifts each channel by the tuning's period, and shows every control in the module browser, before v2.1.0 ships.
- **Design**: **Range in volts** and **Period shift** in `docs/design.md`.

#### Slices

| Slice | Status | Delivers |
| --- | --- | --- |
| Range offset | ⏳ Planned | The Range offset applies before the quantizer, and Quantize → Slew's neighbour limit follows the range window |
| Period shift | ⏳ Planned | Each channel's octave shift moves by the tuning's period, and is named for it |
| Panel tools | ⏳ Planned | The browser preview shows every control, and the layout export is a dev-build tool |

#### Range offset slice

**Scope**

- Fixes **Range offset isn't quantized** and **Up and Down lose their neighbour on an octave-shifted channel**, from `ISSUES.md`.
- The Range offset is added after the Range stage and before the latch, in both signal chains, so every note it plays is on the scale, as **Range in volts** says. `process()` in `src/PolyQuanta.cpp` no longer subtracts it before `QuantLatch::processPre` and `processPost` and adds it back after.
- Quantize → Slew's neighbour limit, `noteBounds` in `src/core/QuantLatch.cpp`, is the range window as the Range offset and the channel's period shift move it, so Up, Down and Directional keep their neighbour on a shifted channel.
- `docs/architecture.md`'s signal-path line and `src/PolyQuanta.cpp`'s header comment give the real stage order: input, global attenuverter, channel and Global offsets with their snap, the channel's scale and post-scale offset, slew in Slew → Quantize, Range Clip or Scale, Range offset and period shift, latch and round mode, strength blend, slew in Quantize → Slew, output limit.

**Traps**

- Today 0.05 V of Range offset on E4 in C major plays 460.00¢, while the same 0.05 V of Global offset plays F, 500.00¢ (measured).
- Today Quantize → Slew with Up, a 2 Vpp range and the octave shift at +2 plays C4+30¢ as 2400.00¢ instead of 2600.00¢. With a 20 Vpp range, or in Slew → Quantize, it plays 2600.00¢ (measured).
- Once the latch's input includes the Range offset, a Range offset past the window loses the neighbour the same way unless the limit moves with it (inferred).
- `QuantLatch::beginCall` finds `noteBounds` once per call for every channel, only when the table or the limit changes. A period shift moves a `TableNote` by whole periods exactly, while a Range offset in volts needs the search again when it moves.
- `rangeOffsetAlwaysOn` is on by default with the Range offset's bank at 0 V, so the goldens' scenarios add 0 V and should be unchanged (inferred).
- No golden pins the Range offset.

**Acceptance**

- A `module-check` case drives the Range offset in both signal chains: 0.05 V on E4 in C major plays F, as the Global offset does.
- A `core_tests` or `module-check` case shows Up keeping its neighbour in Quantize → Slew on a channel shifted two periods past a 2 Vpp window, and with the window moved by the Range offset.
- `make -C tests/harness golden-check` passes unchanged, and `make quick` and `make core_tests` pass.
- The benchmark, run alternately against main, is within run-to-run noise, and `docs/performance.md` takes the new numbers.

#### Period shift slice

**Scope**

- Fixes **Octave shift moves 1 V in non-octave tunings**, from `ISSUES.md`.
- Each channel's shift moves its input by whole periods of the playing tuning, as **Period shift** says.
- `postOctShift` becomes `periodShift` through the code, `CoreState`, the patch keys `periodShift1` to `periodShift16`, the harness and the tests, since it is applied before the quantizer and counts periods.
- Its submenu reads "Octave shift", with items such as "+1 oct", when the tuning's period is an octave (2/1), and "Period shift", with items such as "+1 period", in other tunings. "Reset this channel's oct shift" and "Reset all oct shifts" follow the same rule.
- The comments that call it a post-quantization octave shift, at its member and in the file header, say what it does.

**Traps**

- `process()` adds `postOctShift[c] * 1.f` in both chains, so in Bohlen-Pierce a shift of +1 moves 1 V, not a tritave.
- A Scala file's period is its last note, so an unequal tuning's period can be other than an octave; a 2/1 period computes to 1200¢ only within rounding (inferred).
- The slew goldens set the shift to +1 in Quantize → Slew scenarios in 12-EDO, whose period is exactly 1 V, so they should be unchanged (inferred).
- `tests/PatchJsonTests.cpp` and `module_check` round-trip the shift's keys, which change with the rename.

**Acceptance**

- A `module-check` case shows a shift of +1 playing a tritave higher in Bohlen-Pierce and an octave higher in 12-EDO and 5-limit just intonation.
- `module-check` shows the submenu reading "Octave shift" in 12-EDO and 5-limit just intonation, and "Period shift" in Bohlen-Pierce.
- `module-check` and `core_tests` round-trip `periodShift1` to `periodShift16`.
- `make -C tests/harness golden-check` passes unchanged.

#### Panel tools slice

**Scope**

- Fixes **The module browser's preview leaves out four randomize controls**, from `ISSUES.md`: the widget creates the Randomize time and amount knobs and the Auto and Sync switches with or without a module, as it does every other param, and the `if (module)` guard goes.
- "Export layout SVG (user folder)" shows only in a dev build, one whose version has a `-dev` suffix, and logs the path it wrote or why it failed.
- The unused `PanelExport::exportOverlay`, `hi::ui::overlay` and its forwarder are deleted.
- `PanelExport`'s comments that narrate its move from the module file say what it does instead.

**Traps**

- Every other param is created with a null module in the browser, so the guard isn't needed (inferred).
- The export writes into Rack's user folder, which sessions never touch, so only the developer tries it.
- `git grep` finds no caller of `exportOverlay` or `hi::ui::overlay`.

**Acceptance**

- `make quick` and `make core_tests` pass with the dead code gone.
- Spot check: in the developer's test, the module browser's preview shows the randomize knobs and switches, and the dev build's menu has the export item.

#### Release checks

- Manual: The module browser's preview of PolyQuanta shows every knob and switch.
- Agent: The export item is shown only for a version with a `-dev` suffix, and the release version has none.

## v2.2.0 — Quantizer Modes

PolyQuanta's quantizer gains chords, glissando, vibrato and per-channel strength, on settings and an engine shared through the core.

### M2a - Settings in the Core

- **Status**: ⏳ Planned
- **Goal**: PolyQuanta's settings, tuning model, patch JSON and quantizer menus live in `src/core`, where another module can share them, with nothing a user notices beyond the batch menus' wording.
- **Depends on**: Signal Path and Panel Fixes, whose renamed period shift and Range offset code this moves.
- **Design**: **Features shared through the core** in `docs/design.md`.

#### Decisions

- Every patch key keeps its name and meaning, so patches don't change. The keys this release adds or removes change in the milestones that build their features.
- The core settings are the module's live state: `CoreState`, a save-format snapshot built on the stack and copied by an 80-line glue, gives way to settings the module and its menus use directly.
- The Rack-bound edges stay in the module: the file dialog, `system::readFile`, writing a dual-mode knob back on a mode change, and `doRandomize`'s param writes.
- Menus write settings on the UI thread while `process()` reads them, as now, and the `TablePublisher` stays the one hand-off that needs ordering.

#### Slices

| Slice | Status | Delivers |
| --- | --- | --- |
| Round trips | ⏳ Planned | Patch round-trip tests for every key the module writes, against today's code |
| Settings | ⏳ Planned | The tuning model, per-channel and module-wide settings, and their JSON in core |
| Menus | ⏳ Planned | The quantizer menus in `src/core/ui/`, and every batch menu on one helper |

#### Round trips slice

**Scope**

- `module-check` round-trips every key `dataToJson` writes, written against today's code before anything moves: besides `CoreState`'s keys, strum, randomize scope, the 68 lock and allow keys, `preScale` and `preOffset`, `slewDisabledMask`, the snap modes, the dual-mode banks, the output settings and `quantizerPos`.

**Traps**

- `module_check`'s save and load compares only `CoreState`'s settings and `quantizerPos`, and `tests/PatchJsonTests.cpp` only `CoreState`'s, so about 100 of the module's keys have no round trip.

**Acceptance**

- `module-check` saves a patch with every key set away from its default and loads it into a new module with every value equal, on today's code.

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
- The module saves `quantizerPos` itself, outside `CoreState`.
- The Global offset knob's unit comes from `snapOffsetMode`, while `process()` snaps by each channel's own mode, so the two can differ. Offsets in Steps removes both modes, so this slice moves them as they are.

**Acceptance**

- The Round trips slice's cases pass unchanged against the moved code.
- `make quick`, `make core_tests`, `make -C tests/harness golden-check` and `make -C tests/harness module-check` pass.

#### Menus slice

**Scope**

- The Tuning, Root, Scale and Stickiness menus move to `src/core/ui/` as free functions taking the tuning model, so `module_check` drives them as it does now.
- The channel menus' builders take settings pointers and a channel count, and the global knobs' quantities take mode pointers.
- One batch helper applies a per-channel setting to a channel set: All, Odd, Even, or a chosen set. It replaces the hand-written loops in `LockableTrimpot` and `appendContextMenu`.
- The helper's "Apply to ▸" item is a submenu of All, Odd and Even that applies a value to those channels, made so that a channel's slider settings and each knob's randomize settings can both use it.
- Every batch menu uses the helper, with one wording and one order.
- `PanelExport` moves to `src/core/ui/`, since it uses Rack and `core_tests` doesn't build it.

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

### M2c - Offsets in Steps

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

### M2d - Quantize Strength per Channel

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
- `bench.cpp`, `module_check.cpp` and `slew_golden.cpp` turn quantize off through `qzEnabled`, which `slew_golden.cpp` does on channel 2 so the output shows the ramp.

#### Acceptance

- `core_tests` show the blend helper playing the note exactly at 100% and the raw value exactly at 0%.
- `module-check` shows a channel at 50% under a global 50% blending at 25%, "Apply to ▸" applying a strength to the chosen channels, and the new keys round-tripping.
- `make -C tests/harness golden-check` passes, with each changed value the note itself, and the slew golden that turned quantize off playing the same ramp at strength 0%.
- The benchmark, run alternately against main, is within run-to-run noise, and `docs/performance.md` takes the new numbers, with the strength-0% row.
- `make quick` and `make core_tests` pass.

### M2e - Shape Knob Curves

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

### M2f - Chord Mode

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

### M2g - Glissando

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

### M2h - Vibrato

- **Status**: ⏳ Planned
- **Goal**: Every channel can play a vibrato after the quantizer, with a set rate, depth and onset delay.
- **Depends on**: Settings in the Core and Engine in the Core, whose settings, menus and engine this extends.
- **Design**: **Vibrato**, **Strum holds the note** and **Readouts show the output** in `docs/design.md`.

#### Scope

- A "Vibrato" submenu in the main menu, a free function in `src/core/ui/`, holds On, off by default, and sliders for Rate, about 0.1–20 Hz, Depth, 0–100.00¢, and Delay, 0–2 s. The developer's test refines the ranges and defaults. Its keys are `vibratoOn`, `vibratoRateHz`, `vibratoDepthCents` and `vibratoDelaySec`.
- A core `Vibrato` holds each channel's phase and delay. It's added with the detune after every other stage, just before the output limit, on every channel, and each note change restarts its cycle and its delay, as **Vibrato** says.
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
