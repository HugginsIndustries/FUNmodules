# FUNmodules Milestones

Planned and active work, with each milestone's scope, acceptance criteria, and evidence. Its format and upkeep rules are in the tracker skill.

## Planned Releases

An outline of upcoming releases and the milestones each one ships, in order. Each release becomes a new `M*` series when it is promoted.

- **v2.1.0 — Scala Tunings**: PolyQuanta plays the right notes with working stickiness and far less CPU, and loads Scala scale files and other unequal tunings. M1a, M1b, M1c, M1d, M1e, M1f, M1g.

## Active Milestones

Last milestone completed: none

### M1a - Quantizer Latch Fixes

- **Status**: ⏳ Planned
- **Goal**: PolyQuanta plays the nearest allowed note in every mode, stickiness holds notes at scale boundaries again, and 16 channels at large EDOs use far less CPU.

#### Scope

- The latch's config-change detector stops firing on every sample: it records the custom-scale flag it compares, includes a mask revision counter that every mask writer bumps, so a mask edit resets the latches once, and runs once per `process()` call instead of once per channel.
- Post builds its Schmitt thresholds from both neighbours: the up threshold at the midpoint between the latched step and the next allowed step up, plus the stickiness, and the down threshold at the midpoint with the next allowed step down, minus the stickiness.
- Post Directional Snap holds the latched step while the input is static, and moves one allowed degree only when the input moves in the same direction as its difference from the latched step, as Post Up and Down already do.
- Pre converts stickiness from cents to steps with the period, `Hc·N / (1200·periodOct)`, in `QuantLatch` and in the test replica in `PolyQuantaCore.cpp`.
- The status line's stickiness maximum shows the effective cap, `min(20, 0.4·stepCents)` cents, with the same `tetPeriodOct` fallback as the other call sites.
- The latch trajectory goldens are regenerated with `make -C tests/harness golden`.
- `docs/performance.md` gets the new numbers.

#### Traps

- The fixes land together. With only the detector fixed, Post plays one step behind on every sequencer step, because its up threshold sits at the next note plus the stickiness instead of the midpoint: C E G C G E C in C major plays C D F B A F D in Post/Nearest (measured before promotion).
- The detector compares `prevUseCustomScale`, which nothing assigns, while `useCustomScale` is always on, so every quantized channel resets all 16 latches on every sample. Stickiness does nothing, and in Pre the direction is always 0.
- Mask contents aren't part of the detector, so a mask edit doesn't reset the latches.
- Post's down threshold is built from the gap above (`HystSpec{(vUp - center) * 2, H_V}`), and the next step down is never used for it. With the "Chord: Major 7" preset and input A4+20¢, Post/Nearest plays G4 instead of B4 (measured before promotion).
- In the default mode, Post with Directional Snap, a held input slightly off the grid plays the scale degree below the nearest one: C4+1¢ plays B3 (measured before promotion). The Directional branch treats a static input as falling and ignores the sign of the difference.
- Patches saved without the `useCustomScale` key load with it off, so on them the detector already stays quiet and the latch holds. The goldens' scenarios for those patches pin today's thresholds.
- In TET with Pre, a stickiness of 20¢ is applied as 31.7¢ in Bohlen-Pierce and 11.7¢ in Carlos Alpha.
- The status line's maximum reads 40¢ in 12-EDO and 96¢ in 5-EDO, while the effective cap is 20¢.
- The goldens compare the latched step exactly and the output within 1e-5 V, because the plugin builds with `-O3 -funsafe-math-optimizations` and `core_tests` doesn't.
- `makeQuantConfig` must stay inline: out of line, GCC's reciprocal pass rewrites Post's divisions by N and moves some outputs by 1 ulp (measured before promotion).
- With the detector fix emulated from outside the module, 120-EDO with a 7-note scale and a moving input took about 3.4 µs per sample in Post/Directional and 5.3 µs in Pre/Directional, against 15.6 µs and 15.0 µs without it (measured before promotion).

#### Acceptance

- Every golden trajectory that changes is explained by one of this milestone's fixes, and no other changes, with `core_tests` passing on the regenerated goldens.
- Sequencer steps C4 E4 G4 C5 G4 E4 C4 in C major play exactly those notes in Pre and Post with every round mode, in the goldens.
- A held off-grid input stays on the nearest allowed degree, or on the latched one, in Post/Directional, in the goldens.
- Boundary chatter, C4+50¢ ± 3¢, makes no output flips at stickiness 5¢ and 20¢ in Pre and Post, in the goldens.
- "Chord: Major 7" with A4+20¢ plays B4 in Post, in the goldens.
- A config change resets every channel's latch once, not on every sample, and a mask edit resets them through the revision counter, in core tests with several channels.
- Pre stickiness in TET follows the period, in a core test.
- 120-EDO with a 7-note scale and a moving input takes no more than the emulated-fix figures above, measured with old and new builds run alternately, and `docs/performance.md` holds the new numbers.
- Spot check: a sequencer into PolyQuanta at default settings plays the scale notes it's sent, and a held note doesn't wobble.

#### Release checks

- Manual: A sequencer through PolyQuanta at default settings plays the notes it's sent, in Pre and in Post.
- Manual: Stickiness holds a note steady while the input wavers near a scale boundary.

#### Not included

- Pre Up, Down, and Directional across gaps wider than one step, which is Quantizer Latch in Cents.
- The slew stopping short of its target in Post, which is Slew Fixes.

### M1b - Scale Data Fixes

- **Status**: ⏳ Planned
- **Goal**: Every scale menu, Degrees label, and status-line name is right for every EDO and root, and the quantizer's dead code is gone.

#### Decisions

- Every mask writer keeps its behavior: each already stores masks the way the lookup reads them, by the root-relative mask rule in `CLAUDE.md`.
- "Select aligned 12-EDO notes" stays relative to the root, as every preset follows the root: with 24-EDO and root 1 it selects the odd steps.

#### Slices

| Slice | Status | Delivers |
| --- | --- | --- |
| Scale tables | ⏳ Planned | Scale tables with correct counts and masks, and a test of their sizes |
| Degree labels | ⏳ Planned | Degrees menu labels that name the note each row toggles |
| MOS detection | ⏳ Planned | MOS detection that finds every mode of a scale |
| Mask writers | ⏳ Planned | Each mask writer's computation in core, with a per-root test |
| Dead code | ⏳ Planned | Dead code and an unused parameter removed |

#### Scale tables slice

**Scope**

- `NUM_SCALES_17EDO` and `NUM_SCALES_24EDO` in `ScaleDefs.cpp` match their arrays, preferably derived from the arrays' sizes.
- The 53-EDO masks are fixed: "Scale: Bhairavi (Thaat)" has 52 entries, and "5-limit Major", "5-limit Minor", "7-limit Major", "Harmonic Series" and "Pythagorean Major" have 27–28 notes in alternating patterns, three of them identical.
- The 31-EDO "Raga Yaman" (16 notes) and "Raga Bhairav" (17 notes) masks are fixed.

**Traps**

- `NUM_SCALES_17EDO` is 6 while its array has 1 entry, and `NUM_SCALES_24EDO` is 21 while its array has 12, so the Scale menu and scale detection read past the arrays, which is undefined behavior. The 17-EDO menu lists "16-EDO Chromatic" and "Chord: 7sus4" (measured before promotion).
- Three different 53-EDO presets show as "5-limit Major" on the status line, because their masks are identical.
- The right notes for the broken scales come from the scales' definitions, not from the current masks (inferred).

**Acceptance**

- Each table's count equals its array size and every mask's length equals its EDO, in a core test.
- Each repaired mask holds its scale's notes, in a core test.

#### Degree labels slice

**Scope**

- Each Degrees submenu labels row *i* with `(i + rootNote) % N` instead of `(i - rootNote + N) % N`.
- `getNoteName` uses the period, so TET tunings get the right note names.

**Traps**

- The boxes already toggle the right degrees; only the labels are wrong. With root D and the major mask, row 1 is labelled "1 (A#)" but toggles D (measured before promotion).
- In 12-EDO the labels are wrong for 10 of the 12 roots, and in Carlos Alpha for 26 of 27 named rows (measured before promotion).
- `getNoteName` is a lambda inside the menu code, so a test needs it moved into core (inferred).

**Acceptance**

- Each row's label names the sounding note for every root in 12- and 24-EDO and in a TET tuning, in a core test.
- Spot check: with root D, the Degrees menu's first row names D.

#### MOS detection slice

**Scope**

- `detectCurrentMOS` tries every rotation of the generator chain, so it finds every mode of a MOS scale.

**Traps**

- It compares only the chain that starts at the root, so 12-EDO Ionian, Dorian, Phrygian, Mixolydian, Aeolian and minor pentatonic, and the 19- and 31-EDO meantone major scales, show no MOS, while Lydian, Locrian and major pentatonic are found (measured before promotion).
- It only runs for 2 ≤ N ≤ 24.

**Acceptance**

- The major scale and its modes in 12-EDO, and the meantone major scales in 19- and 31-EDO, are detected with their generators, in a core test.

#### Mask writers slice

**Scope**

- Each mask writer's computation moves out of the menu lambdas in `PolyQuanta.cpp` into a pure core helper: preset select, MOS preset, "Select aligned 12-EDO notes", the Degrees toggle, Select, Clear and Invert, and the resample on an EDO change.
- The mask rule is documented at `_isAllowedStepRootRel` in `PolyQuantaCore.cpp`.

**Acceptance**

- For each root from 0 to N−1, setting a known scale through each writer gives the expected allowed pitch classes, in a core test.
- The latch goldens are unchanged.

#### Dead code slice

**Scope**

- The `(void)pickRoundingTarget` calls and `posWithin` in `QuantLatch` are deleted.
- The unused `shiftSteps` parameter of `snapEDO` and `quantizeToScale` is removed.
- `buildMaskFromCycle` in `PolyQuanta.cpp` is deleted.
- The dead `nearestAllowedStep` lambda in `snapEDO` and its `(void)` are deleted.
- `customFollowsRoot` is deleted from `QuantConfig`, with the test that reads it and every assignment.

**Traps**

- `pickRoundingTarget`'s result is discarded in both paths, so deleting the calls changes nothing.
- Every caller passes 0 for `shiftSteps`.
- `buildMaskFromCycle` is declared and defined but never called.
- `customFollowsRoot` is set in `makeQuantConfig` and read only by a test.

**Acceptance**

- The latch goldens are unchanged and `core_tests` passes.
- `git grep` finds none of the removed names.

#### Release checks

- Manual: The 17-EDO and 24-EDO Scale menus list only their own scales.
- Manual: With a root other than C, the Degrees menu names the notes that sound.

### M1c - Slew Fixes

- **Status**: ⏳ Planned
- **Goal**: With every slew knob at 0 the output doesn't glide, and in Post the slew always reaches its target.
- **Depends on**: Quantizer Latch Fixes, whose fixed latch the Post slew feeds.

#### Scope

- Knobs at 0 mean no slew.
- Post takes the slew rate from the slew limiter's own state instead of `lastOut`, the quantized output.

#### Traps

- The per-channel time plus the global "slew add" time is `2 × knobToSec(0)` = 0.2 ms, above `MIN_SEC` (0.1 ms), so knobs at 0 still glide. A 0 → 1 V jump takes 28 samples to settle, and in Pre the first two samples are off the scale, C4+42¢ and C#4−21¢ on the way to E4 (measured before promotion).
- In Post the rate comes from the distance between the target and `lastOut`. Once the quantized output reaches the target the rate is 0 and the slew stops short: a held A3 leaves the slew at −0.043 V with Directional and −0.174 V with Nearest while the output is −0.25 V (measured before promotion). A later round-mode, scale or strength change then quantizes from that stale value.
- The rate is recomputed from the remaining distance every sample, so the glide is a one-pole exponential approach, not a fixed-time glide.

#### Acceptance

- With every slew knob at 0, a step input reaches its target on the next sample, in a test of the slew stage.
- In Post, the slew reaches the target of a held note, in a test of the slew stage.
- Spot check: with every slew knob at 0, notes change without a glide.

#### Release checks

- Manual: With every slew knob at 0 notes change at once, and with slew turned up glides land on the target note.

#### Not included

- A fixed-time glide in place of the exponential approach.

### M1d - Tuning Tables

- **Status**: ⏳ Planned
- **Goal**: The quantizer looks up allowed steps in tables built off the audio thread, so its CPU use no longer grows with the EDO.

#### Decisions

- A tuning is a sorted cents table plus a period: `TuningTable { periodCents, offsets, name }`, with ascending offsets, `offsets[0] == 0`, and every offset below `periodCents`. EDO, TET, MOS and Scala files are generators that feed it.
- Tables are built on the UI side when the tuning changes, on menu actions, `dataFromJson` and `onReset`, and published to `process()` by swapping a pointer to an immutable table. `process()` never allocates or builds a table.
- Lookups keep today's tie rule: on an exact tie the upward candidate wins.

#### Slices

| Slice | Status | Delivers |
| --- | --- | --- |
| Tables | ⏳ Planned | Tables, the equal-tuning generator, and fast lookups, used only by tests |
| Differential tests | ⏳ Planned | Tests that the tables match today's functions across every tuning |
| Cut-over | ⏳ Planned | `process()` reads the published table, and the linear searches are gone |
| Hoisted invariants | ⏳ Planned | Per-sample constants computed once per call, and lights updated less often |

#### Tables slice

**Scope**

- `TuningTable` and `makeEqualTable(n, periodCents, mask, maskLen, root)` in `src/core`, covering EDO (`periodCents` = 1200) and TET (`1200 · tetPeriodOct`). The mask feeds the generator, with its meaning unchanged.
- The generator checks the invariants once: ascending, first entry exactly 0, last entry below `periodCents`, `periodCents` above 0, and no two entries within 0.01¢.
- `snapTable(volts, table, boundLimit, boundToLimit)`: cents = volts·1200, period index = floor(cents / periodCents), the nearest entry to the remainder including the next period's first entry, and output = (period index · periodCents + entry) / 1200.
- Lookups that replace `nearestAllowedStep`, using the sorted entries, and `nextAllowedStep`, using per-degree `nextUp` and `nextDn` arrays, each O(1) or O(log n).
- The publication path that builds tables on the UI side and swaps them in.
- New sources are added to `tests/Makefile`.

**Traps**

- The wrap to the next period's first entry is required: near the top of a period it is often closer than the last entry, and leaving it out gives an error at every period boundary.
- `boundToLimit` must reproduce `snapEDO`'s fallback, including clamping to the bound when no allowed step is in range.
- The per-sample change detector runs on the audio thread, so it can't build tables.
- `nearestAllowedStep` has no early exit: whenever the rounded step is outside the scale it probes 2(N+1) candidates, each with three integer `%`. `docs/performance.md` has its cost per call and calls per sample.

**Acceptance**

- Generated tables hold the invariants for every EDO from 1 to 120 and for the TET presets, in core tests.
- Nothing in `process()` uses the tables yet, and the latch goldens are unchanged.

#### Differential tests slice

**Scope**

- Core tests that compare `snapTable` with `snapEDO`, and the table lookups with `nearestAllowedStep` and `nextAllowedStep`, over EDO 1–120, every root, masks (all on, each MOS preset, about 20 seeded random, single note, empty), `periodOct` of 1, log2(3/2), log2(3) and 0.5, and `boundToLimit` off and on with bounds of 10, 2 and 0.5 V.
- Sample points: the midpoint of each adjacent allowed pair and the midpoint ± 1e-9, 1e-7 and 1e-5, a few hundred seeded random points per configuration, and exactly ±10 V and 0.

**Traps**

- Uniform sweeps spend their points mid-step, where both always agree.

**Acceptance**

- `snapTable` equals `snapEDO` within 1e-9 V, and the lookups equal the old functions including the tie rule, across the whole matrix, in core tests.
- For old and new alike: the output is always an allowed step, non-decreasing input gives non-decreasing output, snapping twice equals snapping once, and adding exactly one period to the input moves the output by exactly one period, in core tests.

#### Cut-over slice

**Scope**

- `nearestAllowedStep`, `nextAllowedStep` and `snapEDO` are served from the published table, keeping their signatures, and their old linear bodies are deleted.
- `process()` reads the current table pointer once per call.
- `process()` no longer reads the mask vector the menu replaces.

**Traps**

- Menu actions run on the UI thread and replace `customMaskGeneric` while `process()` holds its `data()`, and Rack doesn't lock the engine for menu callbacks, so a reallocation can free the buffer mid-read.
- In Post, `snapEDO` is only called on allowed steps, so a table `snapEDO` alone barely changes Post's CPU use (measured before promotion).

**Acceptance**

- All tests pass and the latch goldens are unchanged.
- `process()` allocates nothing, checked in review.
- 120-EDO with a 7-note scale takes less time than the numbers in `docs/performance.md`, and the 12-EDO and chromatic rows are no slower, with old and new builds run alternately and the new numbers replacing the old.

#### Hoisted invariants slice

**Scope**

- `QuantConfig`, the stickiness clamps and the step size are built once per `process()` call, not per channel.
- `knobToSec` results are recomputed only when their knob moves.
- The lights update through a `ClockDivider`.

**Traps**

- `knobToSec` calls `powf` 17 times per sample; `docs/performance.md` has its cost.
- The expected gain is about 0.1–0.3 µs per sample (inferred).

**Acceptance**

- The latch goldens are unchanged, and no benchmark row is slower.

#### Not included

- An early exit in today's nearest-step search, since the table lookups replace it.

### M1e - Quantizer Latch in Cents

- **Status**: ⏳ Planned
- **Goal**: The latch works in cents against table entries, so it can handle unequal tunings with the same output for every existing tuning, and Pre's Up, Down, and Directional modes reach the next scale note across wide gaps.
- **Depends on**: Quantizer Latch Fixes and Tuning Tables, whose fixed latch is the baseline and whose table entries the latch reads.

#### Slices

| Slice | Status | Delivers |
| --- | --- | --- |
| Cents latch | ⏳ Planned | The latch's state and thresholds in cents, with identical output |
| Pre nudges | ⏳ Planned | Pre Up, Down, and Directional take the next table entry |

#### Cents latch slice

**Scope**

- Pre: `centsRel = yRel · 1200`. Each channel keeps an entry index and a period index in place of `latchedStep`, and `lastCents` (double) in place of `lastFs`. The Schmitt thresholds are the midpoints between adjacent entries, offset by the stickiness in cents, and the directional delta compares cents against the directional threshold in cents.
- Post: its thresholds, midpoints from both neighbours since Quantizer Latch Fixes, move to cents, and the local interval from the table replaces the `period / N` step size.
- Trajectory tests run the same input sequences through the current latch and the new one and compare whole output sequences: slow ramps across several periods, a ramp reversing just inside and just outside the stickiness threshold, a 10,000-sample seeded random walk, a step larger than a period, input parked on a boundary and dithered by ±1 LSB, a config change mid-sequence, and every round mode × stickiness 0, 5 and 20 × 12-, 13-, 31- and 120-EDO and a TET tuning with a 3/2 period.

**Traps**

- On an equal table each midpoint is exactly the ±0.5-step boundary, which is what keeps existing tunings unchanged.
- Pre's fractional-step Schmitt logic is the likeliest place for the output to drift.
- On an unequal table an entry index alone doesn't give the pitch, hence the period index.
- The cents path uses double throughout and converts to float only at the output; `lastFs` is already double.

**Acceptance**

- Output sequences are identical to the current latch's across the whole matrix, in core tests.
- The differential tests and the latch goldens still pass unchanged.

#### Pre nudges slice

**Scope**

- Pre's Up, Down, and Directional nudge takes the next table entry up or down from the latched step instead of re-quantizing the output ± 0.51 step.

**Traps**

- The nudge re-snaps back across a whole-tone gap, so Pre Up, Down, and Directional act like Nearest there: in C major, Pre/Up with F4+20¢ plays F4, and Pre/Down with D#4 plays E4 (measured before promotion).
- The nudge's eight searches per sample cost about 2.4 µs at 120-EDO (measured before promotion).

**Acceptance**

- In C major, Pre/Up with F4+20¢ plays G4 and Pre/Down with D#4 plays D4, in the goldens.
- Only the goldens of Pre Up, Down, and Directional in scales with gaps wider than one step change.
- Spot check: in Pre with Up, a note between E and G in C major plays G.

#### Release checks

- Manual: In Pre with Up or Down, notes move to the next scale note across whole-tone gaps.

### M1f - Unequal Tunings

- **Status**: ⏳ Planned
- **Goal**: The quantizer handles tables with uneven intervals, tuning changes keep the scale, and patches save every kind of table.
- **Depends on**: Quantizer Latch in Cents, whose cents latch handles uneven intervals.

#### Decisions

- On an unequal table the root rotates the table's entries, as masks follow the root today. Transposing by cents is the pre-quantize offset's job.
- Generated tables (EDO, TET, MOS) are saved as their generator inputs and rebuilt on load. Imported tables save their full offsets and period, never a file path.
- Patch JSON gets a schema version.

#### Slices

| Slice | Status | Delivers |
| --- | --- | --- |
| Stickiness | ⏳ Planned | Stickiness clamped per boundary, and the status line names the binding limit |
| Tuning changes | ⏳ Planned | Tuning-mode and TET preset changes keep the scale |
| Persistence | ⏳ Planned | A schema version, saved tables, and matching defaults |

#### Stickiness slice

**Scope**

- Stickiness is clamped per boundary: between entries i and i+1 it stays strictly below half their interval.
- The status line shows the binding limit, for example "Stickiness 5.0¢ (max 12.4¢ at tightest interval)".

**Traps**

- Today stickiness is clamped to 0–20¢, then to 0.4·stepCents, and that 40% cap only binds above 24-EDO.
- The tightest interval of the otonal and utonal presets is 111.73¢ (16/15), so the 20¢ ceiling rarely binds for built-in tables. It matters for dense imported scales.

**Acceptance**

- At maximum stickiness every entry of every table is reachable from both directions, in a property test.

#### Tuning changes slice

**Scope**

- Changing the tuning mode or picking a TET preset resamples the mask.
- The resample wraps a degree that rounds to the target size to 0 instead of clamping it to the top step.

**Traps**

- With 12-EDO major, picking the Carlos Alpha preset outputs all 9 of its 9 steps, because a mask of the wrong length falls back to chromatic (measured before promotion).
- Going from 12- to 5-EDO maps B (1100¢) to 960¢ instead of wrapping it to the octave, and the major scale keeps 5 of its 7 notes (measured before promotion).

**Acceptance**

- Switching to TET, or picking a TET preset, keeps the scale's shape, in a core test.
- A degree that rounds past the top step wraps to 0, in a core test.

#### Persistence slice

**Scope**

- `coreToJson` and `coreFromJson` write and read a schema version.
- Generated tables keep saving `edo`, `tuningMode`, `tetSteps`, `tetPeriodOct`, `customMaskGeneric` and `rootNote`, and are rebuilt on load.
- Imported tables save their full offsets and period.
- `CoreState`'s defaults match the module's (`useCustomScale` on, `tetPeriodOct` = log2(3/2)), so a patch missing those keys loads as saved.
- `qzEnabled*` and `postOctShift*` are written and read once, not by both `dataToJson`/`dataFromJson` and the core JSON helpers.

**Traps**

- The JSON helpers are compiled out under `UNIT_TESTS`, so round-trip tests need their own build or a relaxed guard.
- Patches saved without `useCustomScale` load as chromatic today, because `CoreState` defaults it to off.
- The second write of `qzEnabled*` and `postOctShift*` replaces the first, so the duplicate is harmless today.

**Acceptance**

- A patch saved by v2.0.2 loads with the same tuning, scale and root, in a round-trip test.
- A patch with an imported table saves and loads it exactly, in a round-trip test.

#### Release checks

- Manual: A patch saved with v2.0.2 loads with its tunings and scales unchanged.

### M1g - Scala Import

- **Status**: ⏳ Planned
- **Goal**: Users load Scala `.scl` files and built-in just-intonation presets as PolyQuanta tunings.
- **Depends on**: Unequal Tunings, whose tables and saving the imported scales use.

#### Decisions

- A descending `.scl` file is rejected with a message, not sorted.
- A file that fails to parse is rejected with its reason, and the current tuning stays.
- MOS detection doesn't run on imported tables; the status area shows the file's description instead.
- While an imported scale is active, the EDO and TET controls are greyed out, rather than a change discarding the import.

#### Slices

| Slice | Status | Delivers |
| --- | --- | --- |
| Parser | ⏳ Planned | A headless `.scl` parser that builds a table or rejects the file with a reason |
| Import menu | ⏳ Planned | "Import Scala scale (.scl)…" in the Scale menu |
| Presets | ⏳ Planned | Built-in just-intonation presets, and the redundant Harmonic Series presets removed |

#### Parser slice

**Scope**

- A `.scl` parser in `src/core` with no Rack dependency, tested from strings. Lines starting with `!` are comments, removed before counting lines. The first other line is the description, which may be empty, the second is the note count, and then one interval per line. A value containing `.` is cents, otherwise a ratio `n/d`, and a bare `n` means `n/1`. Unison is implicit, and the last entry is the period.
- Normalizing: everything to cents, the last entry becomes `periodCents` and leaves the list, 0 is prepended, and entries are sorted, deduplicated at 0.01¢, and checked against the table invariants. A file that would give a malformed table is rejected with a reason.
- Golden files: a 12-TET major subset, a 19-EDO file, a ratio-based just-intonation scale, Bohlen-Pierce with a 3/1 period, and malformed files with their expected errors.

**Traps**

- A mask of the wrong length falls back to chromatic without a word today; the parser rejects instead of producing anything like it.

**Acceptance**

- Parser tests cover CRLF, a UTF-8 BOM, trailing whitespace, a declared count that disagrees with the lines (rejected), negative cents, descending scales (rejected), near-duplicate entries (deduplicated), `n/0`, `0/1`, non-numeric text, single-entry files, huge numerators, and lines past the declared count (ignored).
- Each golden file parses to its expected table or error, in core tests.

#### Import menu slice

**Scope**

- The Scale submenu gets "Import Scala scale (.scl)…", which opens the Rack SDK's file dialog, from the same `system::` family `PanelExport` uses.
- On success the table is built and published, the scale becomes custom, the MOS cache is cleared, and the status area shows the file's description.
- On failure the parse error is shown and the current tuning stays.
- The EDO and TET controls are greyed out while an imported scale is active.

**Acceptance**

- Importing a valid file sets the tuning and a malformed one leaves it unchanged, in tests of the import function.
- Spot check: importing a `.scl` file plays its notes, and the status line shows its description.

#### Presets slice

**Scope**

- Built-in presets: Otonal 8–16 (2/1: 1/1 9/8 5/4 11/8 3/2 13/8 7/4 15/8), Utonal 16–8 (2/1: 1/1 16/15 8/7 16/13 4/3 16/11 8/5 16/9), and Odd harmonics in tritave (3/1: 1/1 5/3 7/3).
- The "Harmonic Series (16-tone)" and "(32-tone)" TET presets are removed: they are equal divisions of the octave that N-EDO already covers.

**Traps**

- Patches save a TET preset as its step count and period, so patches that used the removed presets still load (inferred).

**Acceptance**

- Each preset's table matches its ratios, in a core test.
- Spot check: picking Otonal 8–16 plays the harmonic-series notes.

#### Release checks

- Manual: Importing a Scala file plays its notes, and a malformed file shows why it failed.

#### Not included

- `.kbm` keyboard mapping.
- Bundling the Scala archive.
- Retuning oscillators.

## Planned Milestones
