# FUNmodules Milestones

Planned and active work, with each milestone's scope, acceptance criteria, and evidence. Its format and upkeep rules are in the tracker skill.

## Planned Releases

An outline of upcoming releases and the milestones each one ships, in order. Each release becomes a new `M*` series when it is promoted.

- **v2.1.0 — Scala Tunings**: PolyQuanta plays the right notes with working stickiness and far less CPU, and loads Scala scale files and other unequal tunings. M1a, M1b, M1c, M1d, M1e, M1f, M1g.

## Active Milestones

Last milestone completed: M1f

### M1g - Scala Import

- **Status**: 🚧 In Progress
- **Goal**: Users pick every tuning from one Tuning menu, play built-in just-intonation and historical tunings, and load Scala `.scl` files.
- **Depends on**: Unequal Tunings, whose tables and saving the imported scales use.
- **Design**: Tunings on their own terms, One Tuning menu, Root moves unequal tunings, Descending Scala files are rejected, Failed imports keep the current tuning, Imported tunings show their description, Imported tunings can be left, Scales keep their shape across tunings, Built-in tunings follow their sources, Scale presets in unequal tunings, Notes named in 12-EDO, and Cents to two decimals, in `docs/design.md`.

#### Slices

| Slice | Status | Delivers |
| --- | --- | --- |
| Parser | ✅ Complete | A headless `.scl` parser that builds a table or rejects the file with a reason |
| Presets | ✅ Complete | One Tuning menu with built-in just-intonation and historical tunings, the non-octave presets corrected, and the redundant Harmonic Series presets removed |
| Import menu | ⏳ Planned | "Import Scala scale (.scl)…" in the Tuning menu, every Root and Degrees row named by its nearest 12-EDO note, and every cents value to two decimals |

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

#### Presets slice

**Scope**

- One Tuning menu replaces "Tuning system", "EDO" and "TET presets (non-octave)", as **One Tuning menu** in `docs/design.md` says: its EDO submenu holds today's EDO menu, Non-octave the TET presets, and Just intonation and Historical temperaments the built-in tunings below.
- Built-in just presets: Otonal 8–16 (2/1: 1/1 9/8 5/4 11/8 3/2 13/8 7/4 15/8), Utonal 16–8 (2/1: 1/1 16/15 8/7 16/13 4/3 16/11 8/5 16/9), and Odd harmonics in tritave (3/1: 1/1 5/3 7/3).
- The "Harmonic Series (16-tone)" and "(32-tone)" TET presets are removed: they are equal divisions of the octave that N-EDO already covers.
- Carlos Alpha and Carlos Beta take their published step sizes, found in a source and cited in the code, instead of exactly 9 and 11 steps per 3:2.
- The Golden Ratio and Fibonacci presets divide exact φ (1.6180339887…) instead of 1.618.
- Built-in 12-note tunings: Pythagorean and 5-limit just intonation under Just intonation, and quarter-comma meantone, Werckmeister III and Vallotti under Historical temperaments, with their values taken from published sources and cited in the code. Being 12-note, they work with the 12-EDO scale presets, so Pythagorean with Major plays Pythagorean major.
- The built-in just and historical tunings play as unequal tunings, in the tuning mode imported tunings use, and Root moves them, as **Root moves unequal tunings** says.
- Switching to or from an unequal tuning carries the scale and the root over, as **Scales keep their shape across tunings** and **Imported tunings can be left** say.
- Names follow the menu: tuning mode 2 and everything named for imports (`kTuningImported`, `ImportedTuning`, `importedTable`, and the `importedNotes`, `importedPeriodCents` and `importedName` patch keys) are renamed for unequal tunings, and TET for non-octave tunings, through code, tests, golden files, docs and labels such as the offset knob's "Semitones (EDO/TET accurate)". Patches saved by dev builds lose the renamed keys, as **Old patches** allows.

**Traps**

- Patches save a non-octave preset as its step count and period, never its place in the list, so removing presets moves no other patch's tuning (inferred).
- Carlos Alpha is 77.995¢ per step today against a published value of about 77.965¢, and Carlos Beta 63.81¢ against about 63.83¢, so the error reaches about 2¢ over five octaves. The published values are from memory (inferred).
- Carlos Gamma (20 steps per 3:2, 35.10¢) and Bohlen-Pierce (13 steps per 3:1) already match their definitions.
- `changeTuning` returns at once while tuning mode 2 plays, so today every tuning item does nothing there.
- `mask::retuned` counts equal steps and treats the root as a step, so switching to or from an unequal tuning needs positions from its offsets and its root's note name converted (inferred).
- The root, a step in EDO and non-octave tunings, becomes the 12-EDO note an unequal tuning reads mod 12, so a root above 11 left by a finer EDO lands on another note unless the switch sets it, such as to the note nearest the old root's pitch.
- The Degrees rows name their notes as equal steps (`degreeNote`), so an unequal tuning's rows show wrong note names (inferred).
- MOS detection, the Scale header's preset name and the MOS presets run on tuning mode 2 as on an EDO of its note count, and the Scale menu lists the TET's presets for it (`scaleValueText`, `detectCurrentMOS`, the Scale submenu) (inferred).

**Acceptance**

- Each preset's table matches its ratios, in a core test.
- Each non-octave preset's step size matches its published value, in a core test.
- Each historical tuning's notes match their published values, in a core test.
- Switching between an unequal tuning and an EDO or non-octave tuning, both ways, carries the scale and the root over, in a core test.
- The Tuning menu offers each group's tunings, and its header names the tuning playing, in a test.
- Spot check: picking Otonal 8–16 plays the harmonic-series notes.
- Spot check: picking Pythagorean, then Major, plays Pythagorean major with the Tuning menu's header reading Pythagorean, and picking 53 from EDO then plays 53-EDO's Pythagorean Major.

**Evidence**

- The Tuning menu, `appendTuningMenu` in `src/PolyQuanta.cpp`, replaces "Tuning system", "EDO" and "TET presets (non-octave)" before Root and Scale, with EDO, Non-octave, Just intonation and Historical temperaments submenus; its header names the tuning playing, and only the playing group shows its pick.
- `src/core/TuningPresets.cpp` replaces `EdoTetPresets`, whose EDO lists nothing used: the non-octave presets and the built-in just and historical tunings, each built from its published definition with its source's URL beside it.
- The Carlos scales take the least-squares fit of their steps to 3:2, 5:4 and 6:5, which https://en.wikipedia.org/wiki/Wendy_Carlos_scales gives for beta as 63.832932576 cents, citing Benson; alpha's 77.964990 and gamma's 35.098542 cents come from the same formula (measured: computed), and all three round to Carlos's own 78.0, 63.8 and 35.1 (https://www.wendycarlos.com/resources/pitch.html). Gamma, which the Scope didn't list, moved from 35.097750 cents so the three share one source.
- 5-limit just is Wikipedia's asymmetric 12-note scale, with 9/8 and 9/5, the one it calls the justest.
- Quarter-comma meantone is built from fifths of 5^(1/4) in Kyle Gann's chain from E♭ to G♯ and matches his table to its tenth of a cent, except his G of 696.8, which disagrees with his own D and the 5^(1/4) fifth (696.578 cents); the test takes G from the definition and says why.
- The non-octave patch keys are renamed too, `tetSteps` and `tetPeriodOct` to `nonOctaveSteps` and `nonOctavePeriodOct`, though the Scope's "dev builds" wording implied only the imported tuning's, as **Old patches** allows; `CoreState`'s and the module's non-octave defaults are Carlos Alpha, so a patch without the keys loads a preset, and `tableForSettings` has no non-octave fallback of its own, so `TuningTable` doesn't depend on `TuningPresets`.
- A non-octave tuning that is no preset names nothing in the header or the Non-octave item, as before, rather than a "9-step non-octave" form.
- `mask::retuned` takes each tuning's notes, period and whether Root moves it; between EDO and non-octave tunings it is the step-count version, bit for bit. 12-EDO scales carry into each 12-note built-in note for note at every root and back unchanged (measured over 1,200 seeded scales).
- Into or out of an unequal tuning the root goes by position, an unequal tuning's root counting as r/12 of its period both ways, and each note keeps its interval above the root both ways. Placing notes by absolute position out of an unequal tuning had changed Pythagorean major through Bohlen-Pierce and back at 10 of 12 roots, and Carlos Alpha's scale through Pythagorean and back at 6, and the root's position by pitch had renamed roots through Odd harmonics, such as 12-EDO's G# coming back as C#; all now come back exact (measured).
- Ties in the carry, half way in exact arithmetic, go to the upper step or note within 1e-9, so the plugin's `-funsafe-math-optimizations` can't flip one; the tests nudge each tie a last bit low.
- The offset knobs' Semitones display and typing count the playing table's steps per octave (`stepsPerOctave`), as `process()` snaps the offset, where they had counted the EDO setting in every tuning.
- `scale::presetScales` in `ScaleMask` gives each tuning's Scale-menu presets, each non-octave preset naming its group, and the Scale menu is `appendScaleMenu`, so the module harness reads its Degrees rows; `unequalPresets` lists every built-in unequal tuning for the code and tests that loop over them, and `findUnequalPreset` matches notes within a millionth of a cent.
- The second spot check moved from 19 to 53: Pythagorean's major seventh, 1109.78 cents, lands nearer 19-EDO's step 18 than step 17, so 19 plays 0 3 6 8 11 14 18 by the nearest-pitch rule, while 53 plays its own Pythagorean Major (measured).
- In unequal tunings the Scale menu lists 12-EDO's presets for 12 notes per octave and none otherwise, with no MOS, and Degrees rows name each note's nearest 12-EDO note and offset, recorded as **Scale presets in unequal tunings** and **Notes named in 12-EDO** in `docs/design.md`.
- `tests/TuningPresetsTests.cpp` checks each just tuning against its ratios, each non-octave step against its published value, and each temperament against its published table; `tests/ScaleTests.cpp` the carry, its round trips and ties, the Scale presets and Degrees names; `tests/PatchJsonTests.cpp` a built-in's round trip; and `module_check` the Tuning menu through its own items, the Scale menu's Degrees row, the Scale presets, the offset knobs' Semitones, leaving and entering unequal tunings, and a saved Vallotti.
- Each new check failed with the code it guards broken, each break restored from a copy: 16 of the core and 9 of the module, then 9 of the core and 4 of the module for the review's fixes (measured 2026-12-06); a tenth, `presetScales`' guard for EDOs beyond 120, broke nothing because `scalesEDO` already returns none there, so the guard went.
- The latch goldens differ only in the two renamed scenarios' header lines, `tet_alpha_*` now `fifth9_*`, since they play 9 steps of an exact 3:2; the slew goldens are unchanged.
- `make quick` without warnings, `make core_tests`, `make -C tests/harness golden-check` and `make -C tests/harness module-check` pass.
- The developer's test of v2.1.0-dev.9 passed on 2026-12-06, on the CachyOS desktop with VCV Rack Pro 2.6.6: the Tuning menu, and F# Pentatonic Minor switched from 12-EDO to Pythagorean and back, then to 13-EDO and back, each time keeping its scale and root. It covers the same main path as the two spot checks, the Tuning menu and the carry into and out of a built-in unequal tuning, and stands in for them.

#### Import menu slice

**Scope**

- The Tuning menu gets "Import Scala scale (.scl)…", which opens the Rack SDK's file dialog, from the same `system::` family `PanelExport` uses.
- On success the module plays the file through `changeToUnequal`, which carries the scale and the root over and publishes the table, and the Tuning menu's header shows the file's description.
- On failure the parse error is shown and the current tuning stays.
- The menu follows **Menus stay open** in `docs/design.md`: the import item opens a file dialog, so it's a closing item.
- Every Root and Degrees row, in every tuning, names its nearest 12-EDO note, as **Notes named in 12-EDO** in `docs/design.md` says: `rootLabel` and `degreeLabel` in `src/PolyQuanta.cpp` drop their 5-cent cutoff and the "≈", and share one form with `unequalDegreeLabel`.
- Every cents value the module shows has two decimals, as **Cents to two decimals** says: the Root and Degrees offsets; the Stickiness items and header, whose limit is rounded down to a hundredth; the Non-octave items, as "Carlos Alpha — 9 steps / period (77.96¢)", like the EDO items' "12 (100.00¢)"; and the offset knobs in Cents mode, as "5.00¢" rather than "5 ct", where a typed "¢" reads as cents, as "ct" and "cents" do. The per-channel output readings and the EDO items already have two decimals.

**Traps**

- The parser passes a file's description through unchanged.
- The Scala format allows 8-bit text, and the Scala archive's files are Latin-1 or ASCII (https://www.huygens-fokker.org/scala/scl_format.html), so a description may not be valid UTF-8; jansson's `json_string` returns NULL for invalid UTF-8, so saving a patch with that description could fail; `coreToJson` would then save no name, and the tuning would reload unnamed (inferred).
- The module plays an imported tuning as an unequal tuning, tuning mode 2, which patches save; an import passes `parseScala`'s offsets, period and name to the module's `changeToUnequal`, which carries the scale and the root over as picking a built-in unequal tuning does, sets the mode and publishes the table.
- The Tuning menu's header shows an unequal tuning's name, so an imported file's description shows there with no further code; an empty description shows an empty header (inferred).
- Root rows count from 0 and Degrees rows from 1, so with Root 0 13-EDO's Root row 1 and Degrees row 2 are the same note, C# -7.69¢.
- `process()` rounds a Cents-mode offset to the nearest cent, so the offset knobs' Cents display always ends in ".00".
- `SemitoneVoltQuantity::setDisplayValueString` reads "ct" or "cent" in a typed value as cents, but not "¢", so "5¢" typed while a knob shows volts would set 5 V.
- `module_check` reads the Degrees row "5 (E -14¢)", and `docs/architecture.md` says the Stickiness header floors its limit to a tenth of a cent.

**Acceptance**

- Importing a valid file sets the tuning and a malformed one leaves it unchanged, in tests of the import function.
- Every Root and Degrees row names its nearest 12-EDO note with a two-decimal offset, in an EDO, a non-octave and an unequal tuning, in a test.
- The Stickiness header, the Non-octave items and the offset knobs' Cents display show two decimals, in a test.
- Spot check: importing a `.scl` file plays its notes, and the Tuning menu's header shows its description.
- Spot check: in 13-EDO the Root and Degrees rows name their notes, such as Degrees row "3 (D -15.38¢)".

#### Release checks

- Manual: Picking a built-in just-intonation or historical tuning plays its notes, Root moves it, and picking an EDO afterwards keeps the scale.
- Manual: Importing a Scala file plays its notes, and a malformed file shows why it failed.

#### Not included

- `.kbm` keyboard mapping.
- Bundling the Scala archive.
- Retuning oscillators.

## Planned Milestones
