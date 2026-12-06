# FUNmodules Milestones

Planned and active work, with each milestone's scope, acceptance criteria, and evidence. Its format and upkeep rules are in the tracker skill.

## Planned Releases

An outline of upcoming releases and the milestones each one ships, in order. Each release becomes a new `M*` series when it is promoted.

- **v2.1.0 — Scala Tunings**: PolyQuanta plays the right notes with working stickiness and far less CPU, and loads Scala scale files and other unequal tunings. M1a, M1b, M1c, M1d, M1e, M1f, M1g.

## Active Milestones

Last milestone completed: M1e

### M1f - Unequal Tunings

- **Status**: ⏳ Planned
- **Goal**: The quantizer handles tables with uneven intervals, tuning changes keep the scale, and patches save every kind of table.
- **Depends on**: Quantizer Latch in Cents, whose cents latch handles uneven intervals.
- **Design**: Root moves unequal tunings, 1 V/oct from middle C, Scales keep their shape across tunings, Patches hold their tunings and Old patches, in `docs/design.md`.

#### Slices

| Slice | Status | Delivers |
| --- | --- | --- |
| Stickiness | ⏳ Planned | Stickiness clamped per boundary, and the Stickiness menu's header names the binding limit |
| Tuning changes | ⏳ Planned | Tuning-mode and TET preset changes keep the scale |
| Persistence | ⏳ Planned | Saved tables, and patch JSON without code for older patches |

#### Stickiness slice

**Scope**

- Stickiness is clamped per boundary: between entries i and i+1 it stays strictly below half their interval.
- The Stickiness menu's header shows the binding limit in the same form as in equal tunings, for example "5¢ (max 12.4¢)".

**Traps**

- Today stickiness is clamped to 0–20¢, then to 0.4·stepCents, and that 40% cap only binds above 24-EDO.
- The tightest interval of the otonal and utonal presets is 111.73¢ (16/15), so the 20¢ ceiling rarely binds for built-in tables. It matters for dense imported scales.
- The 40% stickiness cap counts in the table's average step, its period over its note count, which is a step only in an equal tuning.
- `nearestAllowedNote`'s tie rule, the lower note below 0 V between notes an odd number of notes apart, is the step quantizer's rounding of half steps away from 0, which only means something in an equal tuning.

**Acceptance**

- At maximum stickiness every entry of every table is reachable from both directions, in a property test.

#### Tuning changes slice

**Scope**

- Changing the tuning mode or picking a TET preset resamples the mask by each note's position in the period.
- The resample wraps a degree that rounds to the target size to 0 instead of clamping it to the top step.
- In a tuning with uneven steps, Root moves the tuning: the table gains a pitch origin, the root's 12-EDO pitch, which its notes and midpoints count from, and the Root menu lists the 12 note names.

**Traps**

- With 12-EDO major, picking the Carlos Alpha preset outputs all 9 of its 9 steps, because a mask of the wrong length falls back to chromatic (measured before promotion).
- Going from 12- to 5-EDO maps B (1100¢) to 960¢ instead of wrapping it to the octave, and the major scale keeps 5 of its 7 notes (measured before promotion).
- `changeEdo` in TET mode resamples the mask and the root from the stale `edo`, not the TET's step count, so leaving a TET for an EDO doesn't keep the scale (inferred).
- With a pitch origin, an uneven tuning usually has no note at 0 V. `offsets[0] == 0`, which `noteAtOrBelow`'s period search and the midpoint arrays, counted from each note's period, rely on, then holds only when counted from the origin (inferred).

**Acceptance**

- Switching to TET, or picking a TET preset, keeps the scale's shape, in a core test.
- A degree that rounds past the top step wraps to 0, in a core test.
- With Root D, a just major table's first note plays 200¢ above middle C and the others keep their ratios to it, in a core test.

#### Persistence slice

**Scope**

- Generated tables keep saving `edo`, `tuningMode`, `tetSteps`, `tetPeriodOct`, `customMaskGeneric` and `rootNote`, and are rebuilt on load.
- Imported tables save their full offsets and period.
- `qzEnabled*` and `postOctShift*` are written and read once, not by both `dataToJson`/`dataFromJson` and the core JSON helpers.
- Code that exists only for older patches goes: legacy keys written or read in `dataToJson`, `dataFromJson` and the core JSON helpers, their fallbacks, and comments that keep a table's or preset list's order for old patches, such as in `EdoTetPresets.hpp`.

**Traps**

- The JSON helpers are compiled out under `UNIT_TESTS`, so round-trip tests need their own build or a relaxed guard.
- The second write of `qzEnabled*` and `postOctShift*` replaces the first, so the duplicate is harmless today.
- A patch saved by v2.0.2 with a preset scale stored the preset's index in v2.0.2's own lists and no mask, so it loads chromatic; that's expected until the VCV Library release.

**Acceptance**

- A patch saves and loads its tuning, scale and root exactly, in a round-trip test.
- A patch with an imported table saves and loads it exactly, in a round-trip test.

#### Not included

- The direction tracker's jump size of half a step and Pre's 0.1%-of-a-step test of whether the input is past the latched note stay on the table's average step.

### M1g - Scala Import

- **Status**: 🚧 In Progress
- **Goal**: Users load Scala `.scl` files and built-in just-intonation presets as PolyQuanta tunings.
- **Depends on**: Unequal Tunings, whose tables and saving the imported scales use.
- **Design**: Descending Scala files are rejected, Failed imports keep the current tuning, Imported tunings show their description, and Tuning controls lock while imported, in `docs/design.md`.

#### Slices

| Slice | Status | Delivers |
| --- | --- | --- |
| Parser | ✅ Complete | A headless `.scl` parser that builds a table or rejects the file with a reason |
| Import menu | ⏳ Planned | "Import Scala scale (.scl)…" in the Scale menu |
| Presets | ⏳ Planned | Built-in just-intonation presets, the TET presets corrected, and the redundant Harmonic Series presets removed |

#### Parser slice

**Scope**

- A `.scl` parser in `src/core` with no Rack dependency, tested from strings. Lines starting with `!` are comments, removed before counting lines. The first other line is the description, which may be empty, the second is the note count, and then one interval per line. A value containing `.` is cents, otherwise a ratio `n/d`, and a bare `n` means `n/1`. Unison is implicit, and the last entry is the period.
- Normalizing: everything to cents, the last entry becomes `periodCents` and leaves the list, 0 is prepended, and entries are sorted, deduplicated at 0.01¢, and checked against the table invariants. A file that would give a malformed table is rejected with a reason.
- Golden files: a 12-TET major subset, a 19-EDO file, a ratio-based just-intonation scale, Bohlen-Pierce with a 3/1 period, and malformed files with their expected errors.

**Traps**

- A mask of the wrong length falls back to chromatic without a word today; the parser rejects instead of producing anything like it.

**Acceptance**

- Parser tests cover CRLF, a UTF-8 BOM, trailing whitespace, a declared count that exceeds the lines (rejected), negative cents, descending scales (rejected), near-duplicate entries (deduplicated), `n/0`, `0/1`, non-numeric text, single-entry files, huge numerators, and lines past the declared count (ignored), in `tests/ScalaParserTests.cpp`.
- Each golden file parses to its expected table or error, in core tests.

**Evidence**

- `parseScala` in `src/core/ScalaParser.hpp` builds a table of the file's notes and period with every note allowed, or rejects the file with a `ScalaError`, its line and a reason; nothing calls it yet.
- Its reading rules were checked against the format's description, https://www.huygens-fokker.org/scala/scl_format.html: a ratio has one slash and a value with a point is cents, so `3/2/5` and `1.2.3` are rejected, and the description's own example values read as their values.
- The description allows a count of 0 and lists `-5.0` and `10/20` as values; the parser rejects a count of 0, since a tuning needs a period, and notes below 1/1, as **Descending Scala files are rejected** says.
- Where the description says nothing, the parser drops a UTF-8 BOM, reads CRLF, skips blank lines, ignores text after the count and lines past it, and takes the last value as the period.
- `checkTable` rejects a period whose octaves overflow a float, for every table, and the parser reports one as too large on its line.
- The notes aren't sorted, though the Scope says so: an order check replaces the sort, as **Descending Scala files are rejected** says, and that entry in `docs/design.md` says a note below 1/1 descends and near-duplicates merge.
- `tests/ScalaParserTests.cpp` parses the golden files in `tests/scala/` (12-TET major, 19-EDO, just major, just Bohlen-Pierce with a 3/1 period, and four malformed files) and every Acceptance edge case from strings.
- 30 copies of the parser, each with one rule broken, each failed at least one of the parser's tests, built with the core tests' compiler and run without the rest of the core tests; the worktree's parser was never edited (measured 2026-12-05).
- `make quick`, which compiles the parser as C++11 with the SDK's flags without warnings, and `make core_tests` pass.

#### Import menu slice

**Scope**

- The Scale submenu gets "Import Scala scale (.scl)…", which opens the Rack SDK's file dialog, from the same `system::` family `PanelExport` uses.
- On success the table is built and published, the scale becomes custom, the MOS cache is cleared, and the Scale menu's header shows the file's description.
- On failure the parse error is shown and the current tuning stays.
- The EDO and TET controls are greyed out while an imported scale is active.
- The menu follows **Menus stay open** in `docs/design.md`: the import item opens a file dialog, so it's a closing item, and the EDO and TET items it locks use `enabledWhen` with their reason.

**Traps**

- The parser passes a file's description through unchanged.
- The Scala format allows 8-bit text, and the Scala archive's files are Latin-1 or ASCII (https://www.huygens-fokker.org/scala/scl_format.html), so a description may not be valid UTF-8; jansson's `json_string` returns NULL for invalid UTF-8, so saving a patch with that description could fail (inferred).

**Acceptance**

- Importing a valid file sets the tuning and a malformed one leaves it unchanged, in tests of the import function.
- Spot check: importing a `.scl` file plays its notes, and the Scale menu's header shows its description.

#### Presets slice

**Scope**

- Built-in presets: Otonal 8–16 (2/1: 1/1 9/8 5/4 11/8 3/2 13/8 7/4 15/8), Utonal 16–8 (2/1: 1/1 16/15 8/7 16/13 4/3 16/11 8/5 16/9), and Odd harmonics in tritave (3/1: 1/1 5/3 7/3).
- The "Harmonic Series (16-tone)" and "(32-tone)" TET presets are removed: they are equal divisions of the octave that N-EDO already covers.
- Carlos Alpha and Carlos Beta take their published step sizes, found in a source and cited in the code, instead of exactly 9 and 11 steps per 3:2.
- The Golden Ratio and Fibonacci presets divide exact φ (1.6180339887…) instead of 1.618.

**Traps**

- Patches save a TET preset as its step count and period, so patches that used the removed presets still load (inferred).
- Carlos Alpha is 77.995¢ per step today against a published value of about 77.965¢, and Carlos Beta 63.81¢ against about 63.83¢, so the error reaches about 2¢ over five octaves. The published values are from memory (inferred).
- Carlos Gamma (20 steps per 3:2, 35.10¢) and Bohlen-Pierce (13 steps per 3:1) already match their definitions.

**Acceptance**

- Each preset's table matches its ratios, in a core test.
- Each TET preset's step size matches its published value, in a core test.
- Spot check: picking Otonal 8–16 plays the harmonic-series notes.

#### Release checks

- Manual: Importing a Scala file plays its notes, and a malformed file shows why it failed.

#### Not included

- `.kbm` keyboard mapping.
- Bundling the Scala archive.
- Retuning oscillators.

## Planned Milestones
