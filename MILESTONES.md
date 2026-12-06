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
- **Design**: Tunings on their own terms, One Tuning menu, Root moves unequal tunings, Descending Scala files are rejected, Failed imports keep the current tuning, Imported tunings show their description, and Imported tunings can be left, in `docs/design.md`.

#### Slices

| Slice | Status | Delivers |
| --- | --- | --- |
| Parser | ✅ Complete | A headless `.scl` parser that builds a table or rejects the file with a reason |
| Presets | ⏳ Planned | One Tuning menu with built-in just-intonation and historical tunings, the non-octave presets corrected, and the redundant Harmonic Series presets removed |
| Import menu | ⏳ Planned | "Import Scala scale (.scl)…" in the Tuning menu |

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

- Patches save a TET preset as its step count and period, so patches that used the removed presets still load (inferred).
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
- Spot check: picking Pythagorean, then Major, plays Pythagorean major with the Tuning menu's header reading Pythagorean, and picking 19 from EDO then keeps the major scale's shape.

#### Import menu slice

**Scope**

- The Tuning menu gets "Import Scala scale (.scl)…", which opens the Rack SDK's file dialog, from the same `system::` family `PanelExport` uses.
- On success the table is built and published, the scale becomes custom, the MOS cache is cleared, and the Tuning menu's header shows the file's description.
- On failure the parse error is shown and the current tuning stays.
- The menu follows **Menus stay open** in `docs/design.md`: the import item opens a file dialog, so it's a closing item.

**Traps**

- The parser passes a file's description through unchanged.
- The Scala format allows 8-bit text, and the Scala archive's files are Latin-1 or ASCII (https://www.huygens-fokker.org/scala/scl_format.html), so a description may not be valid UTF-8; jansson's `json_string` returns NULL for invalid UTF-8, so saving a patch with that description could fail; `coreToJson` would then save no name, and the tuning would reload unnamed (inferred).
- The module plays an imported tuning as an unequal tuning, tuning mode 2, which patches save; an import copies `parseScala`'s offsets, period and name into it, sets the mode and calls `scaleChanged()`.
- An import carries the scale and the root over the way switching to a built-in unequal tuning does, with the file's notes as the positions.

**Acceptance**

- Importing a valid file sets the tuning and a malformed one leaves it unchanged, in tests of the import function.
- Spot check: importing a `.scl` file plays its notes, and the Scale menu's header shows its description.

#### Release checks

- Manual: Importing a Scala file plays its notes, and a malformed file shows why it failed.

#### Not included

- `.kbm` keyboard mapping.
- Bundling the Scala archive.
- Retuning oscillators.

## Planned Milestones
