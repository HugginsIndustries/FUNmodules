# PolyQuanta: cents-table quantizer + Scala `.scl` support

Revised 2026-12-04 against the [PolyQuanta audit](reports/polyquanta-audit.md).
Finding IDs (P1–P18) and recommendation IDs (R1–R15) refer to that report.
Line references are to `main` at `db0f7e7`. Phase 1 moves the latch block out of
`PolyQuanta.cpp`, so after it lands the `PolyQuanta.cpp:2531–2862` references
point at the original location of code that then lives in `src/core`.

## Status

| Phase | Title | Status | Commit |
|---|---|---|---|
| 1 | Move the per-channel latch into core | Done, in review (uncommitted) | — |
| 2 | Fix the latch (P1–P4, P12, P13) | Not started | — |
| 3 | Data fixes and dead-code removal | Not started | — |
| 4 | `TuningTable`, generators and table lookups | Not started | — |
| 5 | Pointwise differential harness | Not started | — |
| 6 | Cut over to table lookups | Not started | — |
| 7 | Move the latch into cents space | Not started | — |
| 8 | Enable unequal tables | Not started | — |
| 9 | `.scl` parser | Not started | — |
| 10 | UI and built-in unequal presets | Not started | — |

Every phase that changes code ends with the `AGENTS.md` checks: `make quick`,
`make core_tests`, and a CHANGELOG entry.

## Goal

Replace the step-index representation with a **sorted cents table plus a period**
as the single internal tuning format. EDO, TET, MOS, and `.scl` become table
*generators* feeding one quantizer path.

**Non-goals:** `.kbm` keyboard mapping, bundling the Scala archive, retuning
oscillators.

## What the audit changed

1. `snapEDO` is pure and stateless (`PolyQuantaCore.cpp:41–93`), but it is not
   where `process()` decides pitch. The decisions come from `nearestAllowedStep`
   (`PolyQuantaCore.cpp:122–132`), the Schmitt latch, and `nextAllowedStep`
   (`114–121`). `snapEDO` only converts the latched step back to volts and serves
   the Pre nudges. Pointwise tests of `snapEDO` alone don't cover the quantizer
   output (report §1.1).
2. All latching lives in `PolyQuanta.cpp::process()` — Pre at 2531–2697, Post at
   2739–2862 — where `core_tests` can't reach it. Phase 1 moves it into core.
3. The hysteresis is off today (P1): every channel's latch is re-seeded on every
   sample. Fixing that alone exposes a latent Post threshold bug (P4), and the
   default Post + Directional mode plays wrong notes for off-grid input (P2, P3).
   Phase 2 fixes P1–P4 together.
4. The mask convention is **already consistent**: every live writer stores
   root-relative masks (report §1.2). Only the Degrees menu labels are wrong (P5).
   The convention is settled; Phase 3 fixes the labels.
5. The Post `posWithin` unit mismatch has no effect: the result of
   `pickRoundingTarget` is discarded in both paths (`2669`, `2828`). Phase 3
   deletes the dead calls (R13); nothing is preserved.

Performance is a real problem (report §3). With 16 channels at 120-EDO and a
7-note scale, `process()` takes about 75% of a 48 kHz sample period, and more
than 100% in Pre/Nearest. Most of it is `nearestAllowedStep`, which scans
`2(N+1)` candidates and runs 16–32 times per sample only because of P1. Phase 2
removes those calls; Phases 4 and 6 serve the remaining step searches from
tables built off the audio thread (R5, R6).

---

## Phase 1 — Move the per-channel latch into core (R4)

Move the per-channel quantizer block **verbatim** into `src/core` as a stateful
struct (for example `QuantChannel` with `process(yRel, ...)`), and have
`PolyQuanta::process()` call it:

- Pre: `PolyQuanta.cpp:2535–2694` (config build, change detector, latch,
  rounding and nudges). Post: `2743–2854`.
- Move the per-channel state with it: `latchedStep`, `latchedInit`, `lastFs`,
  `lastDir`, `prevYRel`.
- The change detector (`prevRootNote` … `prevUseCustomScale`) is shared across
  channels and resets all 16 latches (`2559`, `2770`). Keep that shared behavior
  exactly; it is part of P1 and is fixed in Phase 2.
- The Pre nudges call the module member `quantizeToScale` (`860–895`); move its
  `QuantConfig` construction into a core helper. Replace `rack::clamp` with a
  core helper that has the same definition.

Then add trajectory tests that pin **today's** output, bugs included. Generate
the golden sequences from the unmodified module before the move (the audit
harness in `tests/audit/` drives the real `process()`; build it with
`make -C tests/audit`, see the report's appendix) and commit them as test data.
Cover at least the report's repros:

- sequencer steps C E G C G E C in C major (section I)
- held off-grid input in Post/Directional (P2)
- "Chord: Major 7" with input A4+20¢ (P3)
- boundary chatter at stickiness 0, 5, 20 (P1)
- 53- and 120-EDO MOS sweeps (P3)
- Pre Up/Down in a sparse scale (P9)
- a TET tuning (P13)

each across Pre/Post × the four round modes.

The plugin builds with `-O3 -funsafe-math-optimizations`; `core_tests` does not.
Either compile the extracted file with the plugin's float flags in
`tests/Makefile`, or compare quantized step indices plus a small voltage
tolerance, so the goldens don't fail on last-bit differences.

**Exit criteria:** the module's output is unchanged (rerun the audit harness and
diff its output before and after), the trajectory tests pass against the core
struct, existing tests green.

**Result (2026-12-04, in review).** The latch is `hi::dsp::QuantLatch` in
`src/core/QuantLatch.{hpp,cpp}`: 16 `QuantChannel` states plus the shared change
detector, called through `processPre` and `processPost`. P1–P4, P9 and P13 are
unchanged.

- Goldens: `tests/golden/latch_trajectories.txt`, 120 trajectories (15 scenario
  groups in `tests/golden/latch_scenarios.hpp` × Pre/Post × four round modes).
  Besides the repros above, five groups use `useCustomScale = false` (P18), where
  the latch really holds, so today's Schmitt thresholds are pinned too.
  `make -C tests/audit golden` regenerates them from `process()`;
  `core_tests` checks them (`tests/LatchTrajectoryTests.cpp`).
- Float flags: second option. The latched step must match exactly, and the
  output within 1e-5 V. Compiling with the plugin's flags would not make the
  goldens exact, because the module output also passes through the strength
  blend. At -O2 every step matches, the largest voltage difference is 3.7e-8 V,
  and 98.65% of samples are bit-exact.
- `makeQuantConfig` must stay inline (see its comment). Out of line, GCC's
  reciprocal pass rewrites Post's divisions by N and moves some outputs by 1 ulp.
- Harness: `behave.out`, `repro.out`, `bench_count.out` and the goldens are
  byte-identical before and after. Bench, old and new run alternately: 15 of 18
  rows within 2% (120-EDO within 1%). Chromatic LFO (12- and 120-EDO) and Pre
  Dir 12 major are 4.5–5.1% slower, about 50–70 ns per sample, which is the cost
  of calling out of line 16 times per sample. Forcing the call inline changed
  the output by 1 ulp again.

---

## Phase 2 — Fix the latch (P1–P4, P12, P13)

These land **together**. Fixing P1 alone makes Post play one step behind on
every sequencer step (P4).

- **R1 (P1):** assign `prevUseCustomScale` in both detectors. Add a mask revision
  counter that every mask writer bumps and include it in the detector, so mask
  edits reset the latches. Evaluate the detector once per `process()`, not once
  per channel.
- **R2 (P3, P4):** build the Post thresholds from both neighbours:
  `T_up = midpoint(center, vUp) + H`, `T_down = midpoint(center, vDn) − H`, using
  `dnStep` for the lower side (today `2799`).
- **R3 (P2):** in Post/Directional, hold the latched step when `slopeDir == 0`;
  when moving, advance only if `diff` has the same sign as `slopeDir`. Post
  Up/Down already do this correctly (`2838–2849`).
- **R15 (P13, P12):** convert stickiness to steps with the period,
  `Hs = Hc·N/(1200·periodOct)` (`2588`, `2631`, and the test replica at
  `PolyQuantaCore.cpp:441`). Make the status line's "max" show
  `min(20, 0.4·stepCents)` and use the `tetPeriodOct` fallback (`4217`, `4221`).

Flip the Phase 1 goldens: each changed golden cites the finding it fixes, and no
golden changes for any other reason. Expected after the fix: the sequencer test
plays C E G C G E C in every mode, held off-grid input stays on the nearest (or
latched) degree, the chatter tests show no flips at stickiness ≥ 5¢ in Pre and
Post, and "Chord: Major 7" with A4+20¢ plays B4.

Re-measure CPU with the report's benchmark (`tests/audit/bench.cpp`; run
`make -C tests/audit run` and read `build/audit/bench.out`) and record the
result here. Compare against report §3: the 120-EDO 7-note rows should drop to
roughly the "+fix" rows.

**Exit criteria:** the `AGENTS.md` quantizer invariants hold (center-anchored
Schmitt hysteresis, Directional Snap from the latched step), flipped goldens all
trace to P1–P4, P12 or P13, CPU recorded.

---

## Phase 3 — Data fixes and dead-code removal (R8, R13)

**Settled:** masks are root-relative (bit *i* = *i* steps above the root). Every
live writer already stores them that way and every lookup reads them that way
(report §1.2), so no writer changes. Document the convention at
`_isAllowedStepRootRel` (`PolyQuantaCore.cpp:16–24`).

Keep the per-root writer test as a guard: for each root 0..N-1, set a known
scale through *each* writer (preset select, MOS preset, "Select aligned 12-EDO
notes", Degrees toggle, Select/Clear/Invert, EDO-change resample) and assert the
resulting allowed pitch classes. The writers are menu lambdas in
`PolyQuanta.cpp`; move each one's mask computation into a pure core helper so the
test can call it.

**Settled (P14):** "Select aligned 12-EDO notes" stays relative to the root,
consistent with every preset following the root. The per-root writer test
encodes that: with 24-EDO and root 1, it selects the odd steps.

R8:

- Degrees labels (P5): use `(i + rootNote) % N` instead of `(i - rootNote + N) % N`
  (`4810`, `4830`, `4850`, `4876`, `4896`, `4915`), and make `getNoteName`
  period-aware (`4770–4772`).
- Scale tables (P6): fix `NUM_SCALES_17EDO` (`ScaleDefs.cpp:183`) and
  `NUM_SCALES_24EDO` (`225`), the 52-entry 53-EDO "Bhairavi (Thaat)" mask, the
  27–28-note 53-EDO masks, and the 31-EDO "Raga Yaman" and "Raga Bhairav" masks.
  Add a test that each table's count equals its array size and every mask's
  length equals N.

R13 (all dead or inert):

- delete the `(void)pickRoundingTarget` calls and `posWithin` (`2669`, `2827–2828`)
- remove the unused `shiftSteps` parameter from `snapEDO` and `quantizeToScale`;
  every caller passes 0 (`2644`, `2674–2687`, `2811`)
- delete `buildMaskFromCycle` (declared `174`, defined `3191–3206`, never called)
- delete the dead `nearestAllowedStep` lambda and its `(void)` silencer
  (`PolyQuantaCore.cpp:52–61`)
- delete `customFollowsRoot` (`PolyQuantaCore.hpp:80`, set at `878`, `2753`),
  including the test that reads it (`PolyQuantaCore.cpp:248`) and the test
  assignments

Labels left by the earlier extraction refactor (comments and names only):

- remove the "Phase 2A/2D/3B/3C/3D/4A" labels from `src/core` comments
  (`PolyQuantaCore.hpp:12, 21, 67, 94, 125, 144`;
  `PolyQuantaCore.cpp:150, 189, 263, 342, 423, 453`; `EdoTetPresets.hpp:9`;
  `EdoTetPresets.cpp:6`) and say what the code does instead
- rename `_phase3b_selftest`, `_Phase3BSelfTestInvoker` and
  `_phase3bSelfTestInvoker` (`PolyQuantaCore.cpp:226–234`)

**Exit criteria:** convention documented and asserted per root for every writer,
Degrees labels name the sounding note for every root and for TET, table-size test
green, dead code gone, Phase 2 trajectory goldens unchanged.

---

## Phase 4 — `TuningTable`, generators and table lookups (R5, R6)

```cpp
struct TuningTable {
    double periodCents;           // 1200.0 octave, 1901.955 for 3/1, etc.
    std::vector<double> offsets;  // ascending, offsets[0]==0, all < periodCents
    std::string name;             // .scl description or generated label
};

TuningTable makeEqualTable(int n, double periodCents,
                           const uint8_t* mask, int maskLen, int root);
```

Invariants to assert at generation time (and never again): ascending, first
entry exactly 0, last entry `< periodCents`, `periodCents > 0`, no two entries
within 0.01¢.

`makeEqualTable` covers EDO (`periodCents = 1200`) and TET
(`periodCents = 1200 * tetPeriodOct`). The degree mask feeds the generator
instead of the DSP; mask semantics are unchanged for equal tunings.

```cpp
float snapTable(float volts, const TuningTable& t,
                float boundLimit = 10.f, bool boundToLimit = false);
```

Quantization:

```
cents      = volts * 1200
periodIdx  = floor(cents / periodCents)
residual   = cents - periodIdx * periodCents        // in [0, periodCents)
idx        = nearest entry to residual, considering wrap to offsets[0]
             of the next period
out        = (periodIdx * periodCents + offsets[idx]) / 1200
```

The wrap case is mandatory: for a residual near `periodCents`, `offsets[0]` of
the next period is often closer than `offsets.back()` of this one. Omitting it
produces a systematic error at every period boundary.

`boundToLimit` must reproduce the existing fallback behavior at
`PolyQuantaCore.cpp:70–88`, including the "no allowed step in range ⇒ clamp to
the bound" case.

**Lookups (R5).** The table must also serve the queries `process()` actually
makes: the nearest allowed step to a fractional position (replaces
`nearestAllowedStep`) and the next allowed step up or down from a step (replaces
`nextAllowedStep`). Precompute per-degree arrays (`nextUp[pc]`, `nextDn[pc]`)
and use the sorted entry list for nearest, so each lookup is O(1) or O(log n)
instead of today's O(N) scans with three integer `%` per probe. Keep today's
tie rule: on an exact tie the upward candidate wins
(`PolyQuantaCore.cpp:125–129`).

**Build off the audio thread (R6).** Tables are built on the UI side when the
tuning changes (menu actions, `dataFromJson`, `onReset`) and published to
`process()` by swapping a pointer to an immutable table (double buffer or atomic
pointer). `process()` never allocates and never builds a table. Not the
per-sample change detector: until Phase 2 it fired every sample, and it runs on
the audio thread regardless. Because `process()` will no longer read
`customMaskGeneric`, this also removes the mask race (P16).

Nothing in `process()` uses the tables yet. Add new `.cpp` files to the main
`Makefile` and `tests/Makefile`.

**Exit criteria:** compiles, existing tests green, table code referenced only
from tests.

---

## Phase 5 — Pointwise differential harness

`snapEDO`, `nearestAllowedStep` and `nextAllowedStep` are all pure, so this is
straightforward and complete.

Add to the `#ifdef UNIT_TESTS` block in `PolyQuantaCore.cpp`, following the
existing pattern (`506–523`).

Matrix:

- `edo` ∈ {1..120}
- `root` ∈ {0..edo-1}
- mask ∈ {all-on, each MOS preset, ~20 seeded pseudorandom, single-note, empty}
- `periodOct` ∈ {1.0, log2(3/2), log2(3), 0.5}
- `boundToLimit` ∈ {false, true} with `boundLimit` ∈ {10.f, 2.f, 0.5f}

Assert:

- `snapTable(v) == snapEDO(v)` within 1e-9 V
- the table's nearest lookup equals `nearestAllowedStep` and its next up/down
  lookups equal `nextAllowedStep`, including the tie rule

Sampling: uniform sweeps waste effort mid-step. For each adjacent allowed pair,
test the midpoint and midpoint ± {1e-9, 1e-7, 1e-5}, plus a few hundred seeded
random points per configuration, plus exact voltages at ±10 V and 0.

Properties (assert for both):

- output always in the allowed set
- non-decreasing input ⇒ non-decreasing output
- idempotence: `snap(snap(x)) == snap(x)`
- adding exactly one period to input shifts output by exactly one period

**Exit criteria:** full matrix green.

---

## Phase 6 — Cut over to table lookups (R5, R6)

Serve `nearestAllowedStep`, `nextAllowedStep` and `snapEDO` from the published
table, keeping their signatures (the core latch from Phase 1 is their only
caller in `process()`). `process()` reads the current table pointer once per
call; tables are built only by the Phase 4 publication path.

Measure with the report's benchmark (`tests/audit/bench.cpp` via
`make -C tests/audit run`: 16 channels, 120-EDO 7-note scale, moving input)
and compare against the report's "+fix" rows in §3 (Post/Directional and
Pre/Directional). R5 estimates about 1 µs per sample for
Post.

**Exit criteria:** old O(N) bodies gone, all tests green, no allocation in
`process()`, CPU at or below the report's "+fix" rows, and the 12-EDO and
chromatic rows no worse.

---

## Phase 7 — Move the latch into cents space

This is the hard phase. Nothing here is user-visible except R11 at the end; the
goal is identical behavior in a representation that generalizes. The baseline
is the fixed latch from Phase 2 (in core since Phase 1), not the pre-fix code.

### Pre path (originally `2531–2697`)

Currently `fs = yRel * N / period` (2569), directional delta `fs - lastFs` in
steps (2590), Schmitt latch `d = fs - latchedStep` against `±0.5 + Hs` (2632–2634).

Rewrite in cents:

- `centsRel = yRel * 1200`
- `latchedCents` replaces `latchedStep` (keep the entry index too, for the
  allowed-set logic)
- Schmitt thresholds become the **midpoints between adjacent table entries**,
  offset by `Hs` cents — on an equal table the midpoint is exactly the `±0.5`
  step boundary, which is what makes this a no-op for existing tunings
- directional delta compares `centsRel - lastCents` against `Hd` in cents

`lastFs[16]` (double) becomes `lastCents[16]` (double). `latchedStep[16]`
becomes `latchedIdx[16]` plus `latchedPeriod[16]`, since an entry index alone no
longer determines pitch.

### Post path (originally `2739–2862`)

Already in volts against `T_up`/`T_down` from `computeHysteresis`
(`PolyQuantaCore.cpp:191–196`, `2795–2808`); after Phase 2 these are midpoint
thresholds from both neighbours (R2). Convert to cents and replace the
`dV = period/N` step-size assumption (`2785–2789`) with the local interval from
the table.

### Trajectory tests

Stateful, so pointwise is insufficient. Run identical input *sequences* through
the Phase 2 latch and the new one and compare full output sequences:

- slow ramp up and down across several periods
- ramp reversing just inside and just outside the stickiness threshold
- seeded random walk, 10k samples
- step change larger than one period
- input parked on a boundary, dithered ±1 LSB
- config change mid-sequence (the `latchedInit` reset path)
- every round mode × {stickiness 0, 5, 20} × {12, 13, 31, 120}-EDO × TET 3/2

### Pre nudges (R11)

After the identical-trajectory refactor lands, replace the Pre nudge
(`quantizeToScale(yQ ± 0.51 step)`, `2655`, `2674–2688`) with the table's next
entry up or down from the latched step. This fixes P9 (Pre Up, Down and
Directional act like Nearest across whole-tone gaps) and removes up to 8 O(N)
scans per sample. Land it as its own commit; only the P9 goldens may change.

**Exit criteria:** trajectories identical to the Phase 2 latch before R11, full
Phase 5 matrix still green, R11's golden changes limited to P9 cases.

---

## Phase 8 — Enable unequal tables

### Stickiness clamping

Current: user value clamped to [0, 20]¢ (`2627`, `2787`, `2585`), then to
`0.4 * stepCents` where `stepCents = 1200 * period / N` (`2628–2630`,
`2785–2789`). The 40% cap only binds above 24-EDO, since below that
`0.4 * stepCents > 20`. Phase 2 (R15) makes the cents-to-steps conversion
period-correct.

On an unequal table there is no single `stepCents`. Clamp **per boundary**: at
the boundary between entries `i` and `i+1`, effective stickiness must be
strictly less than half of `offsets[i+1] - offsets[i]`, otherwise entries become
unreachable.

For the built-in presets this rarely binds — the otonal scale's tightest
interval is 111.73¢, so half is 55.9¢, well above the 20¢ user ceiling. It
matters for dense imported JI scales, where 20¢ can exceed half of a small
interval. Add a property test: at maximum stickiness, every entry in every table
must be reachable from both directions.

Status line (`4243–4245`) should show the binding constraint, e.g.
`Stickiness 5.0¢ (max 12.4¢ at tightest interval)`.

### Root semantics

For equal tunings root is a step index. On an unequal table, "rotate the table
by N entries" (changes the interval pattern — mode-like) and "transpose by N
cents" (preserves it — key-like) are different operations.

Recommendation: keep entry rotation, matching current mask behavior. Users who
want transposition have the pre-quant offset stage (`2366–2384`).

### `shiftSteps`

Nothing to define: Phase 3 removes the parameter (R13), since no caller passed a
non-zero value.

### EDO and TET controls

`resampleMask` (`4284–4294`) is meaningless for an imported scale. Grey out the
EDO/TET controls while a `.scl` table is active — less surprising than silently
discarding the import.

For generated tables (R10):

- resample the mask when the tuning mode changes or a TET preset is chosen
  (`4252–4258`, `4946–4952`); today the scale silently becomes chromatic (P8)
- make `resampleMask` wrap a degree that rounds to `Ndst` to 0 instead of
  clamping it to `Ndst - 1` (`4291`, P11)

### Persistence

Add a **schema version field** — `coreToJson`/`coreFromJson` (`351–418`) have
none today.

- Generated tables: keep storing `edo`, `tuningMode`, `tetSteps`,
  `tetPeriodOct`, `customMaskGeneric`, `rootNote` and regenerate on load. Old
  patches keep working untouched.
- Imported tables: embed the full offsets list and period. Never store a path as
  the source of truth. A path may be kept purely as a convenience for a manual
  "reload" action.
- Make `CoreState`'s defaults match the module's (`useCustomScale = true`,
  `tetPeriodOct = log2(3/2)`; `PolyQuantaCore.hpp:107–108`), so a patch missing
  those keys loads as saved (R14, P18).

Note that JSON helpers are compiled out under `UNIT_TESTS` (`349`, `420`), so
round-trip tests need either a separate build target or the guard relaxed.

While here: `dataToJson` writes `qzEnabled*` and `postOctShift*` twice — once in
the module loop (`1514–1522`) and again via `coreToJson` (`372–377`). Harmless
but worth removing.

**Exit criteria:** unequal tables quantize correctly, all properties hold with
non-uniform spacing, pre-refactor patch JSON loads bit-identically.

---

## Phase 9 — `.scl` parser

Standalone, headless, no Rack dependencies, testable from strings.

Format rules:

- lines beginning with `!` are comments, stripped **before** positional logic
- first non-comment line is the description (may be empty — do not skip blanks)
- second is the note count
- then one interval per line
- a value containing `.` is **cents**; otherwise a ratio `n/d`, and a bare
  integer `n` means `n/1`
- unison is implicit and never listed
- **the last entry is the period** — which is why non-octave files work, and
  why you read the period from the file rather than needing a policy for it

Edge cases to test: CRLF, UTF-8 BOM, trailing whitespace, declared count
disagreeing with actual lines (reject with reason), negative cents, descending
scales (reject, documented), near-duplicate entries (dedupe at 0.01¢),
`n/0`, `0/1`, non-numeric garbage, single-entry files, huge numerators, extra
content past the declared count (ignore).

Normalize: everything to cents, last entry becomes `periodCents` and is removed
from the list, prepend 0, sort, dedupe, validate against the `TuningTable`
invariants. **Reject rather than emit a malformed table** — note that a
wrong-sized mask currently degrades silently to chromatic
(`PolyQuantaCore.cpp:22`, `109–110`), which is a confusing failure mode to
inherit.

Golden files: 12-TET major subset, a 19-EDO file, a ratio-based JI scale,
Bohlen-Pierce (`3/1` period), and several malformed files with expected errors.

---

## Phase 10 — UI and built-in unequal presets

- Scale submenu (`4523`) → "Import Scala scale (.scl)…", Rack SDK file dialog
  (same `system::` family as `PanelExport`)
- Success: build table, `useCustomScale = true`, `invalidateMOSCache()`, show
  the description line in the status area
- Failure: surface the parse error; leave the existing tuning intact
- MOS detection (R9, P7): today it only handles `2 <= N <= 24` (`3220–3222`)
  and only matches the mode whose generator chain starts at the root
  (`3297–3308`), so the major scale isn't detected. Make it try every rotation
  of the chain. Decide whether to attempt detection on imported tables at all
  (suggest: no, show the `.scl` description instead)

Ship presets so the feature is useful with no files:

| Preset | Period | Entries |
|---|---|---|
| Otonal 8–16 | 2/1 | 1/1 9/8 5/4 11/8 3/2 13/8 7/4 15/8 |
| Utonal 16–8 | 2/1 | 1/1 16/15 8/7 16/13 4/3 16/11 8/5 16/9 |
| Odd harmonics in tritave | 3/1 | 1/1 5/3 7/3 |

Remove the existing "Harmonic Series (16-tone)" and "(32-tone)" entries. Both
are octave-periodic equal divisions already covered by N-EDO (1–120), so
they are redundant regardless of what they're called.

---

## Standalone items

Not tied to a phase; each can land on its own when noted.

- **R7**, any time: hoist per-sample invariants out of the channel loop
  (`QuantConfig`, the stickiness clamps, `knobToSec` results) and update lights
  through a `ClockDivider`.
- **R12**, after Phase 2: take the Post slew rate from the slew limiter's own
  state instead of `lastOut`, so the quantizer input reaches its target (P10).
- **P15**, after Phase 2, together with R12 (same slew code, `2460–2509`): with
  every slew knob at 0 the output still glides, because the per-channel time and
  the global slew-add time are each `knobToSec(0)` = 0.1 ms and their sum exceeds
  `MIN_SEC`. Make knobs at 0 mean no slew. The rate is also recomputed from the
  remaining distance every sample, so the glide is a one-pole exponential rather
  than a fixed-time glide; decide whether that is intended. Both change the
  glide feel.
- **P17**, intended, no change: with nothing patched to IN the module still
  processes and outputs 16 channels, so it works as a voltage source from its
  offset knobs.
- **R5 interim**, any time after Phase 2, if Phase 6 is far off: add an early
  exit to `nearestAllowedStep` once `d > bestDist + 0.5`, with a test that its
  results are unchanged.

## Decisions to make before Phase 8

| Question | Options | Suggested |
|---|---|---|
| Canonical mask convention | root-relative / absolute | **Settled:** root-relative (Phase 3; report §1.2) |
| Root on unequal tables | rotate entries / transpose cents | rotate |
| EDO control with import active | grey out / discard import | grey out |
| `shiftSteps` on unequal tables | entry offsets / cents | **Settled:** parameter removed (Phase 3, R13) |
| Descending `.scl` files | reject / sort | reject, with message |
| MOS detection on imported tables | attempt / skip | skip |
| Path persistence | embed only / embed + path | embed only |

## Risk register

**Latch fix exposes latent bugs.** Fixing P1 alone makes Post play one step
behind (P4). Mitigated by landing R1–R3 together in Phase 2 against the goldens
pinned in Phase 1.

**Pre latch translation.** The fractional-step Schmitt logic is the most likely
source of behavioral drift. Mitigated by Phase 7's trajectory tests running
against the Phase 2 latch, which Phase 1 makes testable headlessly.

**Precision.** Use `double` throughout the cents path; convert to `float` only
at output. `lastFs` is already `double` (`769`), so this is consistent with
existing practice. The plugin and `core_tests` use different float flags; see
Phase 1.

**Patch compatibility.** Covered by keeping generator inputs in JSON. Add a test
that loads a saved pre-refactor patch and asserts the resulting table matches
old behavior exactly.
