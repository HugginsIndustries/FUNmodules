# PolyQuanta audit before the tuning-table overhaul

Date: 2026-12-04. Code audited: `main` at `db0f7e7`, clean tree. Read-only: no source, test, build or doc file was changed except this report.

Evidence tags used below:
- **[measured]**: produced by a harness that compiles the real `src/PolyQuanta.cpp` with the plugin's SDK flags (`-O3 -funsafe-math-optimizations -march=nehalem`, C++11), links the SDK's `libRack.so` and calls `PolyQuanta::process()` directly. The harness sources live in `tests/audit/` and build into the git-ignored `build/audit/` (see the appendix).
- **[computed]**: arithmetic or a script over the source, with no module run.
- **[reading]**: from reading the code only.

"Fix emulated" means the harness set `m->prevUseCustomScale = true` from outside the module before running, which has the same effect as the missing one-line update described in finding P1. No source was changed.

---

## Verdict

1. **The plan's line references are accurate, but four of its premises are wrong.**
   - The mask convention is already consistent. Every live writer stores root-relative masks. Only the Degrees menu *labels* are wrong.
   - The Post "unit bug" has no effect on output, so there is nothing to preserve.
   - Performance is a real problem.
   - The hot path is `nearestAllowedStep`/`nextAllowedStep`, not `snapEDO`, so cutting `snapEDO` over (Phase 3) will not reduce CPU.
2. **The hysteresis has been switched off since commit `87f5512`.** That commit removed the line `prevUseCustomScale = useCustomScale;`. Since then the config-change detector fires on every sample for every quantized channel, so each channel's latch is re-seeded to the nearest step on every sample.
   - Stickiness does nothing.
   - This is also the single biggest CPU cost: at 120-EDO, 16 channels use 15.6 µs per sample, which is 75% of a 48 kHz sample period. Pre/Nearest uses 119%. Emulating the one-line fix cuts this to 3.4 µs [measured].
3. **The fix cannot land on its own.** With the reset removed, the Post latch (the default signal-chain position) plays one scale step behind on every sequencer step, because its thresholds sit at the next note instead of the midpoint [measured].
4. **Wrong notes today.**
   - Post with Directional Snap is the module's default. In that mode, any held input that is not exactly on a scale step plays the scale degree *below* the nearest one. For example, C4+1¢ plays B3 [measured].
   - The Post latch's lower threshold uses the size of the step above. When the gap below a note is more than twice the gap above it, the module plays the note below instead of the nearest one. Example: the "Chord: Major 7" preset with input A4+20¢ plays G4 instead of B4 [measured].
5. **What works.**
   - Root transposition and scale membership hold for every root, tuning and mode tested: 0 off-scale outputs in about 6 million sweep samples [measured].
   - Exact 12-TET sequencer voltages quantize correctly in every mode.
   - Post Up and Post Down are correct.
   - EDO-change resampling is fine for the common targets.
6. **Data defects.**
   - Two scale tables declare more entries than they contain (17-EDO and 24-EDO), so the menu reads out of bounds, which is undefined behaviour.
   - Several 53-EDO and 31-EDO masks are malformed.
   - MOS detection misses most modes, including the major scale.
   - The Degrees labels name the wrong notes for 10 of the 12 roots in 12-EDO.

Recommended order: add a new **Phase 0a** that extracts the per-channel latch into the core library, fixes P1 to P4 together under trajectory tests, and fixes the small data bugs. Then re-aim Phases 1 and 3 at `nearestAllowedStep`/`nextAllowedStep`. Details are in section 4.

---

## 1. Plan accuracy

Line numbers below refer to the current tree. "Plan" means `docs/polyquanta-tuning-table-plan.md`.

### 1.1 Claims in "What the recon changed"

| # | Plan claim | Status | Evidence |
|---|---|---|---|
| 1 | `snapEDO` is pure and stateless (`PolyQuantaCore.cpp:41–93`) | **Confirmed**, but the conclusion drawn from it is wrong | `PolyQuantaCore.cpp:41-93` has no statics and reads only `qc`. However, `process()` does not make its pitch decisions with `snapEDO`. It picks steps with `nearestAllowedStep` (`PolyQuantaCore.cpp:122-132`, called at `PolyQuanta.cpp:2572, 2605, 2622, 2778, 2782`), the Schmitt latch, and `nextAllowedStep` (`2615, 2617, 2793-2794, 2832-2845`). `snapEDO` only turns the already-allowed latched step back into volts (`2644, 2811`) and serves the Pre nudges (`2674-2687` via `quantizeToScale`, `860-895`). Pointwise tests of `snapEDO` therefore do not cover the quantizer's output. |
| 2 | All latching is in `process()`: Pre `2531–2694`, Post `2739–2854`; the Pre latch works in fractional steps, `fs = yRel*N/period`, thresholds `±0.5+Hs` | **Confirmed** (Pre `2531-2697`, Post `2739-2862`, `fs` at `2569`, thresholds `2633-2634`), with three omissions | (a) The latch never holds; see P1. (b) The Pre latch moves to `latchedStep±1`, a raw chromatic step that may be outside the scale (`2637-2640`). The next sample snaps it back to an allowed step (`2604-2605`). (c) `Hs = Hc*N/1200` (`2588, 2631`) ignores the period, so in TET mode the Pre stickiness is `Hc × periodOct` cents (P13). |
| 3 | The mask convention is inconsistent between lookup and several writers | **Wrong** | Every live writer stores bit *i* = "*i* steps above the root", which is what the lookup reads. See the table in 1.2. The only inconsistency is the Degrees **label** (P5). |
| 4 | The Post path has a unit bug (`posWithin` in semitones) that must be preserved through the refactor | **Wrong: it has no effect** | The units do differ (`2814-2816, 2827`), but `pickRoundingTarget`'s result is discarded with `(void)` in both paths (`2669, 2828`). `diff` is otherwise only used for sign tests and a `1e-5` epsilon (`2831, 2838, 2844`). The real Post defects are the threshold construction at `2799` (P3, P4) and the Directional branch at `2832-2833` (P2). |
| 5 | "Performance is a non-issue", because `_nearestAllowedStepRoot` is an O(edo) ring search | **Wrong** | 16 channels at 120-EDO with a 7-note scale take 15.6 µs per sample, 75% of the 48 kHz budget; Pre/Nearest takes 24.7 µs (119%) [measured]. The cost is in `nearestAllowedStep` (`PolyQuantaCore.cpp:122-132`), not `_nearestAllowedStepRoot`. See section 3. |

### 1.2 The Phase 0 mask-convention table

| Plan row | Plan says | Actual | Evidence |
|---|---|---|---|
| `_isAllowedStepRootRel` (`16–24`) | root-relative | **Confirmed** | `PolyQuantaCore.cpp:16-24`: `pcRel = (step - root) mod N`. The mask is used only if `len == N`, otherwise everything is allowed (line 22). |
| `isAllowedStep` (`95–112`) | root-relative | **Confirmed** (`95-113`) | `idxBit = (pc - root) mod N`. It falls back to chromatic when `len < N` (line 109). A mask longer than N is accepted and only its first N entries are used, so the length check is slightly looser than the line-22 check. This doesn't matter in practice because the module only passes masks with `size == N` (`2547, 2756`). |
| `setDeg` (`PolyQuanta.cpp:4726–4730`) | root-relative | **Confirmed** | `bit = (degAbs - root) mod N`. Its caller passes `degAbs = root + d`, so bit = d. One semantic issue (P14): "aligned" is judged relative to the root, not to C. |
| Degrees submenu (`4813–4820`, `4914–4926`) | **absolute** `mask[i]` | **Wrong** | Row *i* reads and toggles `mask[i]`, which means degree *i* above the root. That matches the lookup. What is wrong is the *label*: `deg = (i - root + N) % N` (`4810, 4830, 4850, 4876, 4896, 4915`) rotates the wrong way, and `getNoteName` (`4770-4772`) assumes an octave period. See P5. |
| MOS preset fill (`4649–4651`) | **absolute**, from 0 | **Wrong** (lines confirmed: `4644-4653`) | `generateCycle(N,g,m)` starts at 0, and index 0 is the root in the root-relative convention. The comment at `4646-4648` says exactly that. |
| `buildMaskFromCycle` (`3198–3204`) | **absolute** | **Dead code** | Declared at `174` and defined at `3191-3206`, but nothing calls it. It can be deleted. |
| *(missing)* `selectPresetScale` | — | root-relative | `4540-4543` copies `scales[i].mask`, whose bit 0 is the root (`ScaleDefs.hpp:13`), and pads or truncates it to N. |
| *(missing)* Select/Clear/Invert | — | root-relative | `4697-4718` operate on whole masks. |
| *(missing)* EDO change | — | root-relative | `4354-4381, 4396-4410` resample the mask and scale the root separately, which stays consistent. |
| *(missing)* `detectCurrentMOS` | — | root-relative | `rotateBy = 0` (`3281`). |

"With `root != 0` these disagree; the Degrees UI papers over it" is **wrong**. The writers agree with each other. The rotation in the Degrees label *causes* wrong names rather than compensating for anything. With the major mask and root D, row 1 is labelled "1 (A#)" but toggles D [measured].

### 1.3 Other claims

| Claim (plan section) | Status | Evidence |
|---|---|---|
| `customFollowsRoot` is never read at runtime (`hpp:80`, set at `878`, `2753`) | **Confirmed** | Declared at `PolyQuantaCore.hpp:80` and set at `PolyQuanta.cpp:878, 2753`. The Pre path doesn't set it (`2535-2551`). It is only *read* by test code, at `PolyQuantaCore.cpp:248` (`_genericMaskTest`), and test code sets it at `239, 510, 529, 657, 741, 784, 866, 890, 916`. Deleting it means editing that test too. |
| Post `posWithin` unit mismatch (`2814–2816`) | **Confirmed but inert** | See 1.1 #4. |
| Stickiness clamped to [0, 20]¢ (`2627, 2787, 2585`), then to `0.4*stepCents` (`2628–2630, 2785–2789`); the 40% cap only binds above 24-EDO | **Confirmed** for EDO [computed] | `0.4·1200/N < 20` ⟺ `N > 24`. For TET it binds when `N > 24·periodOct`. The plan misses two things: Pre converts cents to steps ignoring the period (P13), and the status line's "max" ignores the 20¢ cap (P12). |
| Status line at `4242–4245` | **Confirmed** | `4243-4245`. `maxStick` at `4221` is `floor(0.4·stepCents)`. |
| MOS detection limited to `2 <= N <= 24` (`3220–3222`) | **Confirmed**, and narrower than stated | It also matches only the mode whose generator chain starts at the root (`3297-3308`, `cyc == pcs`). 12-EDO major, Dorian and Aeolian, 12-EDO minor pentatonic, and the 19- and 31-EDO meantone major scales are not detected, while Lydian and Locrian are [measured]. See P7. |
| JSON double-write: `qzEnabled*` and `postOctShift*` written at `1514–1522` and again via `coreToJson` (`372–377`) | **Confirmed** | Written at `1514-1523` and `PolyQuantaCore.cpp:372-378`. The second `json_object_set_new` replaces the first, so this is harmless. Reads are duplicated the same way (`1737-1746` and `PolyQuantaCore.cpp:408-415`). The plan misses that `CoreState`'s defaults (`useCustomScale=false`, `tetPeriodOct=0`, `PolyQuantaCore.hpp:107-108`) differ from the module's (`PolyQuanta.cpp:632, 640`), so a patch without those keys loads as chromatic (P18). |
| JSON helpers are compiled out under `UNIT_TESTS` (`349, 420`) | **Confirmed** | `PolyQuantaCore.cpp:349, 420` |
| A wrong-size mask silently becomes chromatic (`PolyQuantaCore.cpp:22, 109–110`) | **Confirmed** | Also at `PolyQuanta.cpp:883-890, 2547-2550, 2756-2759`. One way to trigger it: choose a TET preset after picking a 12-EDO scale; the result has 9 of 9 steps allowed [measured, P8]. |
| `boundToLimit` fallback at `70–88` | **Confirmed** | Only the Pre nudges call it with `true` (`2674-2687`, bound = clip limit). |
| Dead `nearestAllowedStep` lambda and its `(void)` (`52–62`) | **Confirmed** | `PolyQuantaCore.cpp:52-61` |
| Phase 3: build the table where `latchedInit` is reset (`2558–2561`, `2769–2772`) | **Lines confirmed; the location is unsafe** | That detector currently fires on every sample, once per quantized channel (P1), so building a table there would allocate on the audio thread 16 times per sample. Mask *edits* don't trigger the detector at all, because mask contents aren't part of it (`2554-2557`). |
| Phase 4 refs: `fs` at `2569`, `d` at `2590`, Schmitt at `2632–2634`, `lastFs` double at `769`, Post thresholds `2795–2808`, `computeHysteresis` `191–220`, `dV` `2785–2789` | **Confirmed** | `computeHysteresis` is `191-196`; `197-224` is `pickRoundingTarget`. |
| Phase 5 `shiftSteps` call sites `2674, 2677, 2682, 2687, 2644, 2811` | **Confirmed, and all pass 0** | `quantizeToScale(..., 0, ...)` at `2674-2687`, and `snapEDO(..., 0)` at `2644, 2811`. No caller uses a non-zero `shiftSteps`, so the parameter can be dropped instead of redefined. |
| `resampleMask` `4284–4294`, scale submenu `4523`, pre-quant offset `2366–2384`, `coreToJson`/`coreFromJson` `351–418` with no schema version | **Confirmed** | |
| Remove "Harmonic Series (16-tone)" and "(32-tone)"; they are octave EDOs | **Confirmed** | `EdoTetPresets.cpp`: `{16, log2(2.0f)}` and `{32, log2(2.0f)}` |
| The otonal and utonal presets' tightest interval is 111.73¢ (16/15) | **Confirmed** [computed] | Otonal 8–16 steps: 203.9, 182.4, 165.0, 150.6, 138.6, 128.3, 119.4 and 111.7¢. Utonal is the mirror image. |

---

## 2. What works and what doesn't

### 2.1 Works [measured unless noted]

- **Scale membership for every root.** Sweep: input −1.2 to +1.2 V in 1/16-step increments, every root, all four round modes, both Pre and Post, slew off. Tunings: 12-EDO major and minor pentatonic; 7-note MOS scales in 19-, 24-, 31-, 53- and 120-EDO; TET Carlos Alpha with a 5-note mask and Bohlen-Pierce with the lambda mask. Result: **0 off-scale outputs** in about 6 million samples. Root transposition is right everywhere, so the invariant "root-relative masks, no chromatic leakage" holds.
- **Pre/Nearest** matches a reference nearest-step quantizer on every system and root.
- **Exact sequencer voltages.** A sequence of C4 E4 G4 C5 G4 E4 C4 at exact 12-TET volts comes out right in all 8 position × mode combinations.
- **Post Up and Post Down** produce correct ceil and floor. In C major, F4+20¢ goes to G4 (Up) and F4 (Down).
- **EDO-change resampling.** The major scale moved from 12-EDO to 7, 10, 17, 19, 22, 24, 31, 41, 53, 72 or 120-EDO keeps 7 of 7 notes. The largest pitch move is the target EDO's own rounding error: 26¢ at 19, 16¢ at 31, 9¢ at 53, 0¢ at 24, 72 and 120. Going 12 → 19 → 12 returns the identical mask. The root is scaled with the same rounding (`4371, 4404`).
- **TET presets.** Carlos Alpha, Beta and Gamma use 9, 11 and 20 steps of `log2(3/2)`; Bohlen-Pierce uses 13 steps of `log2 3`; the golden-ratio presets use `log2 1.618` [reading].
- **Audio thread hygiene.** `process()` (`2027-3023`) and `doRandomize` contain no allocations, strings, locks, hashing or logging [reading, grep]. The MOS hash and the scale detection run only when a menu is built.

### 2.2 Problems

Severity: **High** = wrong pitch or broken feature in default use. **Med** = wrong in common non-default use, or undefined behaviour. **Low** = cosmetic or edge case. Unless stated otherwise, repros use 12-EDO, root C, stickiness 5¢ and per-channel slew off.

| ID | Sev | What the user sees | Repro | Cause and evidence |
|---|---|---|---|---|
| **P1** | High | The Stickiness menu has no effect. Notes chatter at scale boundaries at any setting. CPU is high (section 3). | Post/Nearest, chromatic, input C4+50¢ ± 3¢ sine: 19 output flips in 4800 samples at stickiness 0, 5 and 20 alike. Pre/Nearest behaves the same (19 flips). With the fix emulated, Pre/Nearest at 5¢ or 20¢ gives **0 flips** [measured]. | `cfgChanged` compares `prevUseCustomScale != useCustomScale` (`2557, 2768`), but `prevUseCustomScale` (`796`, initially `false`) is never assigned. Commit `87f5512` deleted the update at both sites. `useCustomScale` is always `true` (`640`; every scale action sets it). So every quantized channel resets **all 16** `latchedInit` flags on every sample (`2559, 2770`), and each latch is re-seeded from `nearestAllowedStep` (`2572, 2778`). In Pre, `lastFs` and `lastDir` are re-seeded as well (`2573-2574`), so `dir` is always 0. |
| **P2** | High | Default settings (Post + Directional Snap): a held note that is even slightly off the grid plays one scale degree low. Moving input jumps by ±1 degree around the true note. | Held C4+1¢ → **B3**; C4+10¢ → B3; C4−10¢ → B3; C4+40¢ → B3. C major, held F4+20¢ → **E4** for all 12 roots (the input transposed with the root). C4+50¢ ± 3¢ → outputs B3, C4, C#4, D4 (4 distinct notes, 39 changes in 4800 samples). A step from C4 to the off-scale D#4 plays F4 for 1 sample, then D4 [measured]. | `2831-2837`: `targetStep = (slopeDir > 0) ? next(+1) : next(-1)` runs whenever `|diff| > 1e-5`. A static input (`slopeDir == 0`) is therefore treated as falling, and the sign of `diff` is ignored, so even rising input below the nearest step moves up a degree. Exact-grid inputs escape because `diff ≈ 0`. |
| **P3** | Med | Post, any round mode: the note below the nearest one plays when the scale gap below a note is more than about twice the gap above. This hits chord presets and large-EDO scales. | Preset "Chord: Major 7" {0,4,7,11}, Post/Nearest, input A4+20¢ (0.7667 V) → **G4**; nearest chord tone is B4; Pre gives B4. Same with roots D and G (transposed). Sweep with Post/Nearest: 53-EDO 7-note MOS wrong at 1.2% of points, 120-EDO 7-note MOS at 9.3% [measured]. | `2799`: `HystSpec hs{ (vUp - center) * 2.f, H_V }`. That makes `T_down = center − (vUp−center) − H`, built from the *up* gap; `dnStep` is never used for the threshold. Combined with P1's per-sample nearest seed, any input below `T_down` jumps to `dnStep`. |
| **P4** | High once P1 is fixed (latent today) | Restoring the flag alone makes Post one step behind on every move. | Sequencer C E G C G E C in C major, fix emulated: Post/Nearest plays **C D F B A F D**; Post/Directional plays C C E A G E C; Post/Down plays C D F B G E C. Pre is correct [measured]. | Same `2799`: `T_up = vUp + H` (the next note plus stickiness) instead of `midpoint + H`, and the latch moves one degree per sample (`2805-2808`). P1 currently hides this. |
| **P5** | Med | The Degrees menu names the wrong notes whenever the root isn't C (or F# in 12-EDO); the boxes still toggle the right degrees. | 12-EDO: names wrong for 10 of 12 roots (120 of 144 named rows). Root D, major mask: rows are labelled A# B C C# D D# E F F# G G# A, but they toggle D D# E F F# G G# A A# B C C#. 24-EDO: wrong for 22 of 24 roots. TET Carlos Alpha: 26 of 27 named rows wrong, because the label assumes an octave [measured]. | `deg = (i - rootNote + N) % N` at `4810, 4830, 4850, 4876, 4896, 4915` should be `(i + rootNote) % N`. `getNoteName` computes `actualPC*12/N` (`4772`) with no `periodOct`. Also, the numbering restarts at 1 in each submenu for N > 36 (`displayIndex`). |
| **P6** | Med (undefined behaviour) | 17-EDO and 24-EDO Scale menus list entries borrowed from other EDOs ("16-EDO Chromatic", "Chord: 7sus4", and so on); picking one loads a wrong-length mask. The status line shows "Custom" for some presets, and three different 53-EDO presets all show as "5-limit Major". | Harness: the 17-EDO menu returns "16-EDO Chromatic", "15-EDO…", "14-EDO…", "13-EDO…" and "Chord: 7sus4", with mask lengths 12–16 [measured]. | `NUM_SCALES_17EDO = 6` (`ScaleDefs.cpp:183`) but the array has 1 entry; `NUM_SCALES_24EDO = 21` (`225`) but the array has 12. The loops at `PolyQuanta.cpp:4551` and `3380` therefore read past the end of the arrays [computed]. In 53-EDO, "Scale: Bhairavi (Thaat)" has a 52-entry mask. "5-limit Major", "5-limit Minor", "7-limit Major", "Harmonic Series" and "Pythagorean Major" have 27–28 notes in alternating patterns, and three of those masks are identical. In 31-EDO, "Raga Yaman" (16 notes) and "Raga Bhairav" (17 notes) look wrong [computed by script]. |
| **P7** | Med | The status line shows no MOS for the major scale and most other MOS modes. | 12-EDO Ionian, Dorian, Phrygian, Mixolydian, Aeolian and minor pentatonic, and the 19- and 31-EDO meantone major scales: "not detected" even though `isMOS()` is true. Lydian (gen 7), Locrian (gen 5) and major pentatonic are detected [measured]. | `3297-3308` compares only the chain starting at 0. It doesn't try the other starting offsets (modes). N is limited to 24 at `3220`. |
| **P8** | Med | Switching to TET, or picking a TET preset after choosing a scale, silently makes the scale chromatic. | 12-EDO major, then TET preset Carlos Alpha: all 9 of 9 steps are output [measured]. | The tuning-mode items (`4252-4258`) and TET presets (`4946-4952`) don't resample the mask; with a length mismatch the code falls back to chromatic (`2547`, `PolyQuantaCore.cpp:22`). |
| **P9** | Low–Med | Pre mode: Up, Down and Directional behave like Nearest whenever the next scale note is more than one chromatic step away. | C major, Pre/Up, F4+20¢ → F4 (ceil would be G4); Pre/Down, D#4 → E4 (floor would be D4) [measured]. | The nudge is `quantizeToScale(yQ ± 0.51 step)` (`2655, 2674-2688`), which re-snaps back to `yQ` across a whole-tone gap. |
| **P10** | Low–Med | Post: the slew stops short of its target. The output is right while held, but the quantizer is left reading a stale off-grid value: a later round-mode, scale or strength change re-quantizes from the wrong place, and the slow scan keeps running (section 3). | C major, held A3 (−0.25 V): slew state stays at −0.043 V with Directional and −0.174 V with Nearest; the output is −0.25 V [measured]. | The slew rate comes from `|target − lastOut|` (`2451-2454, 2493-2495`), and `lastOut` is the *quantized* output. When the quantized output reaches the target, the rate becomes 0 and the slew freezes. |
| **P11** | Low | An EDO change to a coarser EDO can move the top degree the wrong way and drop notes. | 12 → 5: B (1100¢) maps to 960¢ instead of wrapping to the octave. The major scale keeps 5 of 7 notes, and a 12 → 5 → 12 round trip keeps 5 of 7 [measured]. | `4291`: `if (j >= Ndst) j = Ndst - 1` clamps where it should wrap to 0. Collisions merge notes. |
| **P12** | Low | The status line reports "Stickiness … (max 40¢)" in 12-EDO, but the effective cap is 20¢. | 5-EDO says max 96¢, 12-EDO says 40¢; the effective maximum is 20¢ [computed]. | `4221` ignores the 20¢ cap. `4217` uses `tetPeriodOct` without the fallback that other call sites have. |
| **P13** | Low (latent) | In TET with Pre position, stickiness is scaled by the period. | Bohlen-Pierce: 20¢ is applied as 31.7¢. Carlos Alpha: 20¢ is applied as 11.7¢ [computed]. | `Hs = Hc*N/1200` (`2588, 2631`); the correct value is `Hc*N/(1200*periodOct)`. The test-only replica copies the same formula (`PolyQuantaCore.cpp:441`). |
| **P14** | Low | "Select aligned 12-EDO notes" selects notes relative to the root, not to C. | 24-EDO, root 1 (C+50¢): it selects only odd steps, i.e. only quarter tones [computed]. | `4733-4744` decides alignment from `d` (steps above the root). |
| **P15** | Low | With every slew knob at 0, outputs still glide. Pre mode plays off-scale pitches for about 0.5 ms after each note change. | A 0 → 1 V jump takes 28 samples to settle; Pre sample-1 and sample-2 outputs are C4+42¢ and C#4−21¢ on the way to E4 [measured]. | The per-channel time plus the global "slew add" time is `2×knobToSec(0) = 0.2 ms`, which exceeds `MIN_SEC = 0.1 ms` (`2460-2476`). The rate is recomputed from the remaining distance every sample (`2493-2495`), so the slew is a one-pole exponential, not a fixed-time glide. |
| **P16** | Med (rare crash) | Rare crashes or garbage pitches while editing scales during playback. | Not reproduced; [reading]. | Menu actions run on the UI thread and replace `customMaskGeneric` (`assign`/`resize`/`=` at `4540, 4644, 4697-4718, 4729, 4282`) while `process()` holds `customMaskGeneric.data()` (`2548, 2757`). A vector reallocation can free that buffer mid-read. Rack doesn't lock the engine for menu callbacks. |
| **P17** | Info | A PolyQuanta with nothing patched still processes, and outputs, 16 channels. | Unpatched module: `curProcN = 16` [measured]. | `processWidth(false, false, 0, 16)` returns `maxCh` (`PolyQuantaCore.cpp:182-185`, called at `2039`). |
| **P18** | Low | Older patches without the `useCustomScale` key load as chromatic. On those patches the latch also works, which exposes P4. | [reading] | `CoreState` defaults `useCustomScale=false` (`PolyQuantaCore.hpp:108`) are applied to every key missing from the JSON (`applyCoreStateToModule`, `3083-3118`). |

### 2.3 Feature-by-feature summary

- **Pitch for every root:** correct scale membership for every root, tuning and mode [measured]. Specific wrong-note cases are P2 and P3 (Post) and P9 (Pre Up, Down and Directional).
- **EDO, TET and MOS presets:** period values are correct. MOS preset masks are root-relative and correct. The 17-EDO and 24-EDO scale tables are corrupt and some 53-EDO masks are malformed (P6). Switching TET mode drops the scale (P8).
- **Degrees menu:** the toggles act on the correct degrees, but the labels are wrong for most roots and for all TET tunings (P5).
- **Scale detection and the status line:** names collide or show "Custom" (P6); MOS detection is mode-blind (P7); the "max" stickiness is misleading (P12).
- **Resampling on EDO change:** fine for refinements; coarsening clamps instead of wrapping and merges notes (P11).
- **Pre vs Post:** Pre is right for Nearest, and right for Up and Down only in chromatic-step gaps (P9). Post Up and Down are right; Post Nearest fails on asymmetric scales (P3); Post Directional is wrong for any non-grid input (P2).
- **Snap modes and hysteresis:** hysteresis is non-functional (P1). The Post thresholds are wrong (P3, P4). Today the "center-anchored Schmitt" invariant in AGENTS.md doesn't hold for either path, and the "directional snap from the latched step" invariant holds only by accident, because the latch is re-seeded every sample.
- **Tests:** `make core_tests` passes, but no test drives `process()`. The latch tests use a test-only replica (`_test_schmittLatch`, `PolyQuantaCore.cpp:435-449`). "Hysteresis_BoundaryStability" (`542-558`) calls the stateless `snapEDO`, so it can't detect P1. This is how P1 to P4 got past the suite.

---

## 3. CPU with 16 channels

**Setup [measured]:** Ryzen 9 7950X, harness pinned to one core (`taskset -c 4`). The module is compiled with the SDK's flags and linked to `libRack.so`. Sample rate 48 kHz, so the budget is 20,833 ns per sample. Each figure is the best of 3 runs of 192,000 samples, after subtracting 2.2 ns of harness overhead. Defaults: Post, Directional, stickiness 5¢, slew on (knobs at 0), 16 channels. Inputs:
- "LFO": a different slow sine per channel, about ±1.2 V.
- "held": exact scale notes.
- "seq": a new random scale note every 250 ms.

"7-note" means 12-EDO major, or a 7-note MOS from `findBestGenerator(N,7)` for the other EDOs.

| Scenario | ns/sample | % of 48 kHz budget |
|---|---:|---:|
| Quantize off (slew and offset only) | 591 | 2.8% |
| 12-EDO chromatic, LFO | 992 | 4.8% |
| 12-EDO major, LFO, Post/Dir | 1,617 | 7.8% |
| 12-EDO major, LFO, Post/Nearest | 1,477 | 7.1% |
| 12-EDO major, LFO, Pre/Dir | 1,513 | 7.3% |
| 12-EDO major, held | 1,293 | 6.2% |
| 31-EDO 7-note, LFO | 4,022 | 19.3% |
| 53-EDO 7-note, LFO | 6,814 | 32.7% |
| **120-EDO 7-note, LFO, Post/Dir** | **15,637** | **75.1%** |
| 120-EDO 7-note, LFO, Post/Nearest | 14,672 | 70.4% |
| 120-EDO 7-note, LFO, Pre/Dir | 15,022 | 72.1% |
| **120-EDO 7-note, LFO, Pre/Nearest** | **24,732** | **118.7%** |
| 120-EDO 7-note, held | 7,543 | 36.2% |
| 120-EDO 7-note, seq | 7,978 | 38.3% |
| 120-EDO chromatic, LFO | 987 | 4.7% |
| 120-EDO 7-note, LFO, slew off | 15,506 | 74.4% |
| 120-EDO 7-note, LFO, Post/Dir, **P1 fix emulated** | **3,371** | **16.2%** |
| 120-EDO 7-note, LFO, Pre/Dir, P1 fix emulated | 5,354 | 25.7% |

Cost grows with N times the fraction of input positions whose rounded step is outside the scale. Chromatic masks stay cheap at any N.

**Calls per `process()`** [measured by `-Wl,--wrap` counters around the core functions]:

| Scenario | `nearestAllowedStep` | `nextAllowedStep` | `isAllowedStep` | `snapEDO` |
|---|---:|---:|---:|---:|
| Post/Dir (any N, LFO) | 16 | 48 | 16 | 16 |
| Post/Nearest | 16 | 32 | 16 | 16 |
| Pre/Dir | 16 | 0 | 16 | 24 |
| Pre/Nearest | 32 | 0 | 16 | 16 |
| Post/Dir + P1 fix | **0** | 48 | 16 | 16 |

**Cost per call** [measured, 2 million random calls, inputs within ±2 octaves]:

| N | `nearestAllowedStep` | `nextAllowedStep` | `snapEDO` (7-note) |
|---|---:|---:|---:|
| 12 | 48.5 ns | 11.2 ns | 27 ns |
| 31 | 182 ns | 24 ns | 76 ns |
| 53 | 335 ns | 31 ns | 134 ns |
| 120 | **816 ns** | 55 ns | 297 ns |
| Any N, chromatic mask | about 5 ns | about 4 ns | about 4 ns |

`knobToSec` (a `powf` call) costs 5.6 ns.

### Hotspots, ranked (reference scenario: 120-EDO 7-note, LFO, Post/Dir, 15.6 µs)

1. **`nearestAllowedStep`, `PolyQuantaCore.cpp:122-132`: about 13 µs, about 84% [measured: calls × per-call cost].** It has no early exit; the loop only stops on an exact hit, so it always probes `2(N+1)` candidates whenever `round(fs)` is outside the scale. Each probe calls `isAllowedStep`, which does 3 integer `%` operations (`99-106`). It runs 16 to 32 times per sample only because of P1 (`2572, 2778`, plus `2622` in Pre/Nearest). Fixing P1 alone takes the scenario from 15.6 to 3.4 µs [measured].
2. **`nextAllowedStep`, `114-121`: about 2.6 µs, and the top cost once P1 is fixed [measured].** Post makes 48 calls per sample: the up and down neighbours at `2793-2794` plus the Directional target at `2832`. Each is a linear walk over gaps of 17–27 steps at 120-EDO, with 3 `%` per probe.
3. **`snapEDO` → `_nearestAllowedStepRoot`, `27-38`: about 2.4 µs in Pre/Dir at 120-EDO [measured].** The Pre nudges add 8 `quantizeToScale` calls per sample (`2674-2687`), and each scans `2(N+1)` when the nudged point is off-scale. In Post it is called only on steps that are already allowed (`2811`), which is O(1) at about 4 ns, so replacing `snapEDO` (Phase 3) barely changes Post CPU.
4. **The non-quantizer per-channel path: 591 ns total [measured as quantize-off; split estimated].** It includes:
   - 17 `powf` per sample: 16 per-channel `knobToSec` at `2460` and 1 global at `2295`, about 95 ns;
   - the slew limiter and `shapeMul` (`2499-2509`);
   - 32 light updates (`2886`);
   - per-channel parameter reads.
5. **Per-sample config rebuild: under 50 ns [estimated].** The `QuantConfig` rebuild, the `cfgChanged` compare and the 16-store reset loop run per channel, i.e. 256 bool stores per sample (`2535-2562, 2743-2773`).
6. **Strum, when enabled: not measured, off by default [estimated].** `assignDelayFor` recomputes all 16 delays for each changed channel (`2417-2439`), up to 256 per sample; in Random mode that includes 256 `random::uniform()` calls.
7. **Auto-randomize, free mode: small [estimated].** `log10` plus `pow` once per sample (`2139-2143, 2236`).

**On the audio thread:** no allocations, locks, hashing, strings or UI work [reading]. **On the UI thread:** the mask writes race with `process()` (P16).

**Optional real-Rack check (not needed for the conclusions above):**
1. Add one PolyQuanta and leave its input unpatched, or patch VCV LFO → IN.
2. Right-click → enable quantize on all 16 channels.
3. Choose Scale → "Scale: Major".
4. Then EDO → N-EDO → 91-120 → 120-EDO. The major scale resamples to 7 notes.

Expected reading on this CPU: roughly 70–75% with a moving input, about 35% with a held input, and about 7–8% back at 12-EDO.

---

## 4. Recommendations

For each item: expected gain, risk to the AGENTS.md invariants, and where it fits in the plan.

| # | Change | Expected gain | Invariant risk | Fit |
|---|---|---|---|---|
| R1 | Fix P1: assign `prevUseCustomScale` in both detectors. Add a mask revision counter that every writer bumps, and use it in the detector. Evaluate the detector once per `process()`, not once per channel. | CPU: 15.6 → 3.4 µs (Post 120-EDO), 15.0 → 5.4 µs (Pre) [measured]. Stickiness works again. | **High behaviour change**: it restores the Schmitt invariant but exposes P4. It must ship together with R2 and R3. | **New Phase 0a**, before the plan's Phase 0. It must precede the Phase 4 trajectory baselines, or those baselines will freeze the broken behaviour. |
| R2 | Fix the Post thresholds (P3, P4): `T_up = midpoint(center, vUp) + H` and `T_down = midpoint(center, vDn) − H`, using `dnStep` for the lower side. | Removes the wrong notes in asymmetric scales and the one-step lag. | Implements the "center-anchored Schmitt" invariant correctly. Medium risk; cover it with the sequencer and chord repros in the appendix. | Phase 0a |
| R3 | Fix Post Directional (P2): hold the latched step when `slopeDir == 0`; when moving, advance only if `diff` has the same sign as `slopeDir`. Post Up and Down already do this correctly (`2838-2849`). | Removes off-grid wrong notes in the default mode. | Implements "Directional snap from the latched step, one degree per step". Low to medium risk. | Phase 0a |
| R4 | Before fixing anything, extract the per-channel latch and rounding block verbatim into `src/core` as a stateful `QuantChannel::process(yRel)`. Add headless trajectory tests that pin today's behaviour, bugs included, then flip the tests as R1–R3 land. | Makes Phase 4's "old vs new" trajectory tests possible: `core_tests` can't compile `PolyQuanta.cpp`. | None by itself; it is a verbatim move. | Phase 0a, step 1 |
| R5 | Make the step searches O(1) or O(log n): build per-configuration arrays `nextUp[pc]`, `nextDn[pc]` and a sorted allowed-degree list (or the plan's `TuningTable`) **on configuration change**, and serve `nearestAllowedStep`, `nextAllowedStep` and `snapEDO` from them. Until then, add an early exit to `nearestAllowedStep` once `d > bestDist + 0.5`. | After R1: about 3.4 → about 1 µs at 120-EDO [estimated: 64 lookups at about 5 ns plus the 591 ns base]. The early exit alone makes the cost scale with the gap instead of N. | Low, if equivalence tests keep the tie rule (an upward candidate wins ties, `125-129`). | Re-aim **Phases 1 and 3** at these functions, not only `snapEDO`. |
| R6 | Build tables and masks off the audio thread: double-buffer, or swap an atomic pointer to an immutable table built on the UI thread when a menu action runs. Don't build them in the per-sample detector, which is the location the plan currently proposes. | Removes the P16 race and any allocation in `process()`. | None | Phases 1 and 3 |
| R7 | Hoist per-sample invariants out of the channel loop: `QuantConfig`, the `Hc`/`Hs`/`H_V` clamps and `stepCents`, and the `knobToSec` results (recompute only when the parameter changes). Update lights through a `ClockDivider`. | About 0.1–0.3 µs [estimated] | None | Standalone |
| R8 | Fix the data bugs: correct the Degrees label sign and add the period (P5); fix `NUM_SCALES_17EDO`, `NUM_SCALES_24EDO` and the broken 53- and 31-EDO masks (P6); add a test asserting that each table's count equals the array size and each mask's length equals N (`sizeof(arr)/sizeof(arr[0])`). | Correct menus and status line; removes the undefined behaviour. | None | Standalone, now. This is most of what the plan's Phase 0 really needs. |
| R9 | Make MOS detection try every rotation of the chain (P7). | Major and minor scales get detected. | None | Phase 7 |
| R10 | Resample the mask when the tuning mode or a TET preset changes (P8), and make `resampleMask` wrap instead of clamp (P11). | No silent chromatic fallback. | None | Phase 5 ("EDO control") or standalone |
| R11 | Pre nudges: replace the `±0.51`-step re-quantize with `nextAllowedStep` from the latched step (P9). | Pre Up, Down and Directional become correct in sparse scales, and the 8 scans per sample go away (about 2.4 µs at 120-EDO) [measured component]. | Low | Phase 4 |
| R12 | Post slew: take the rate from the slew limiter's own state, not from `lastOut` (P10). | The quantizer input reaches its target, and held notes take the O(1) path. | Changes the glide feel in Post. Outside the invariants. | Standalone, after Phase 0a |
| R13 | Simplify instead of preserving: delete the `(void)pickRoundingTarget` calls and `posWithin`, drop the unused `shiftSteps` parameter, delete `buildMaskFromCycle`, delete the dead lambda (`52-61`) and `customFollowsRoot` (including the test at `248`). | Less surface for Phases 4 and 5. | None (all dead or inert) | Phases 0 and 4 |
| R14 | Make `CoreState` defaults match the module's (`useCustomScale=true`, `tetPeriodOct=log2 1.5`) when adding the schema version. | Old patches load as saved. | None | Phase 5 (persistence) |
| R15 | Fix the TET stickiness scaling (`Hc*N/(1200*p)`, P13) and the status "max" (P12). | Correct hysteresis in TET mode. | Touches Schmitt thresholds. Low risk. | Phase 0a or Phase 5 |

**Suggested phase order:**
1. **0a**: R4, then R1 + R2 + R3 together, with tests, then R15.
2. **0**: R8, R13, and the plan's per-root writer test, which will pass unchanged because the writers are already consistent.
3. **1–3**: R5 + R6, measuring CPU against the "+fix" rows in section 3.
4. **4**: R11.
5. **5–7**: R9, R10, R14 as planned.

---

## Appendix: harness and how to rerun

The sources are in `tests/audit/`, which `make core_tests` doesn't build. Its `Makefile` reads `RACK_DIR` from the repo's `.env` (as the top-level `Makefile` does), compiles with the plugin's SDK flags, links `$(RACK_DIR)/libRack.so`, and writes binaries and outputs to the git-ignored `build/audit/`. Linux x64 only. `make compiledb` and `make clean` delete `build/audit/`; rebuild it from `tests/audit/`.

- `harness_common.hpp`: `#include "PolyQuanta.cpp"` plus a small driver. It marks the ports as patched by setting `Port::channels` directly, because Rack 2 ignores `setChannels()` on an unpatched port.
- `behave.cpp` produces `behave.out`. Sections:
  - A: held inputs, all 8 position × mode combinations, current code and fix emulated;
  - B: root sweeps;
  - C: Degrees labels;
  - D: MOS detection;
  - E: scale tables;
  - F: resampling;
  - G: TET fallback;
  - H: chatter;
  - I: sequencer steps;
  - J: Post glides.
- `repro.cpp` produces `repro.out`: targeted repros R1–R10 (P2, P3, P5, P10, P13–P15, P17).
- `bench.cpp` produces `bench.out`; built with `-DCOUNT`, it produces `bench_count.out` (call counts via `-Wl,--wrap`).

To build:

```bash
make -C tests/audit
```

To build, run all four programs and write `build/audit/*.out` (a few minutes; the benchmark is pinned to core 4 with `taskset`):

```bash
make -C tests/audit run
```
