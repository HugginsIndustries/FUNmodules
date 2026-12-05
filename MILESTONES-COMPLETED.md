# FUNmodules Completed Milestones

The archive of finished milestones, moved here from `MILESTONES.md` as-is. Its rules are in the tracker skill.

## Completed Milestones

Latest completions first:

### M1a - Quantizer Latch Fixes

- **Status**: ✅ Complete
- **Goal**: PolyQuanta plays the nearest allowed note in every mode, stickiness holds notes at scale boundaries again, and 16 channels at large EDOs use far less CPU.

#### Scope

- The latch's config-change detector, `QuantLatch::checkConfig`, runs once per `process()` call and records everything it compares: tuning mode, EDO, TET steps and period, root, scale index, `useCustomScale`, and a scale revision.
- `scaleChanged()` replaces `invalidateMOSCache()`: it also bumps the scale revision, so every mask writer resets the latches once. `dataFromJson` calls it too.
- Pre and Post share one Schmitt latch, `schmittStep`: it leaves the latched step once the input passes the midpoint to the next allowed step up or down by more than the stickiness, then goes straight to the allowed step nearest the input. Its comparisons are strict.
- Round modes act only after the latch: Pre's nudges, and Post's choice of the allowed neighbour. Pre's direction tracker, with `lastFs`, `lastDir`, its direction hysteresis and its Directional target, is deleted.
- Post Directional plays the next allowed step only while the input moves in the direction of its difference from the latched step, as Post Up and Down already do, and holds the latched step otherwise.
- Directional takes its direction of travel from a per-channel tracker, `QuantLatch::trackDirection`, shared by Pre and Post. The direction is set once the input moves 1e-5 V from where it last moved, kept until the input moves that far back or stays put for 10 ms, and cleared by a jump: a change in one sample of more than half a step of the tuning or 50 cents, whichever is smaller. `LatchSettings` carries the sample rate for the hold.
- `process()` releases every channel it doesn't quantize, those beyond the poly width included, so the channel's latch and direction re-seed from its input when it is quantized again.
- Stickiness converts from cents to steps with the period, `Hc·N / (1200·periodOct)`, capped by `stickinessCapCents` at 20 cents or 40% of a step, whichever is smaller.
- The status line's stickiness maximum shows the same cap, from `makeQuantConfig`'s step count and period.
- The dead rounding and hysteresis helpers are deleted: `pickRoundingTarget`, `RoundPolicy`, `RoundMode`, `computeHysteresis`, `HystSpec` and `HystThresholds`, and the `_test_schmittLatch` copy of the latch, whose tests now call `schmittStep`.
- New golden groups cover whole-tone boundary chatter, 120-EDO chromatic jumps, and a cleared mask, and the latch trajectory goldens are regenerated with `make -C tests/harness golden`.
- `docs/performance.md` gets the new numbers.

#### Traps

- The detector compared `prevUseCustomScale`, which nothing assigned, while `useCustomScale` is always on, so every quantized channel reset all 16 latches on every sample. Stickiness did nothing, and every latch was the nearest allowed step on every sample.
- That detector bug came after v2.0.2, whose detector records the flag, so v2.0.2's latch holds and its users meet the latch bugs below; the reset on every sample and its CPU cost never shipped.
- With only the detector fixed, Post plays one step behind on every sequencer step, because its up threshold sits at the next note plus the stickiness instead of the midpoint: C E G C G E C in C major plays C D F B A F D in Post/Nearest (measured before promotion).
- A latch that moves one step per sample walks through the notes in between on a jump: Pre moved one EDO step and Post one allowed degree per sample, so C4 to E4 played D4 for a sample, and a Pre octave jump in 120-EDO chromatic took 120 samples (measured).
- Pre's old direction tracker compared each sample's movement with a threshold sized in steps, so a slow input never set a direction, and Pre/Directional stayed on one note for a whole 53-EDO sweep (measured).
- Pre's old thresholds sat half an EDO step plus the stickiness from the latched step, inside any gap wider than one step: with C major, stickiness 20¢ and input C#4 ± 3¢, Pre/Nearest flipped 20 times and Post none (measured).
- Mask contents aren't among the detector's values, so only the scale revision makes a mask edit reset the latches.
- Post's down threshold was built from the gap above (`HystSpec{(vUp - center) * 2, H_V}`), and the next step down was never used for it. With the "Chord: Major 7" preset and input A4+20¢, Post/Nearest played G4 instead of B4 (measured before promotion).
- In the default mode, Post with Directional Snap, a held input slightly off the grid played the scale degree below the nearest one: C4+1¢ played B3 (measured before promotion). The Directional branch treated a static input as falling and ignored the sign of the difference.
- Directional rounds up while the input rises and down while it falls, so a wobble across a boundary flips its output at any stickiness: 19 flips in the ±3¢ chatter scenario, against 39 before this milestone (measured).
- Directional took its direction from one sample's change against a fixed 1e-6 V threshold. A 0.01 Hz triangle of about 2.4 Vpp changes by about that much per sample, and float rounding lands the changes either side of it, so the output flipped between the next note and the latched one every few samples: 134,354 reversals in one rising half-period with Slew → Quantize (measured).
- With that per-sample direction, an input updated in steps read as still between steps: one step every 16 samples at 10 Vpp gave 79,305 reversals with Slew → Quantize and 206,100 with Quantize → Slew (measured).
- v2.0.2's Post/Directional sent a still input to the note below, so at that threshold it flipped between the notes above and below.
- Post/Directional plays the next degree for as long as the input keeps travelling away from the latched step, as during a slewed glide onto an off-grid target, and for 10 ms after it stops.
- A move smaller than a jump counts as travel, so a held input reached that way keeps the next degree for 10 ms: C4+10¢ plays C#4 for 481 samples, then C4 (measured).
- The jump size scales with the tuning's step so fast LFOs keep their direction: a fixed 1e-3 V would make a 10 Vpp triangle faster than about 2.4 Hz a jump on every sample, and Directional would play Nearest.
- In tunings coarser than 12-EDO, half a step is more than a semitone, so with the jump at half a step a semitone keypress counted as travel, and Directional played the next note for 10 ms whenever the keypress landed above the note it settled on: four semitone keypresses in 5-EDO spent 962 samples off the settled note in Pre and Post, and none with the 50¢ cap (measured).
- Travel under about 1.2¢ per second, the 1e-5 V move threshold over the 10 ms hold, such as a 0.001 Hz LFO at a small amplitude, still flickers: the direction lapses between moves, so Directional alternates between the next note and the latched one. Rising from E4+1¢ for 10 s, 0.48¢ and 1¢ per second change the output 798 and 1,663 times in Pre and Post, and 1.5¢ and 2.4¢ per second once (measured).
- A longer hold would keep a noisy held input on the next note for longer (inferred).
- A channel beyond the poly width isn't processed, so without its release a channel dropped while rising kept its direction and played the next note for up to 10 ms when a width change brought it back (measured).
- The latch keeps re-seeding a step outside the scale from the input: with every note cleared, `nextAllowedStep` finds no neighbour, so without it the latch would never move (inferred).
- Patches saved without the `useCustomScale` key load with it off, so the mask is ignored and the quantizer is chromatic, with the same latch.
- In TET with Pre, a stickiness of 20¢ was applied as 31.7¢ in Bohlen-Pierce and 11.7¢ in Carlos Alpha.
- The status line's maximum read 40¢ in 12-EDO and 96¢ in 5-EDO, while the effective cap is 20¢.
- The goldens compare the latched step exactly and the output within 1e-5 V, because the plugin builds with `-O3 -funsafe-math-optimizations` and `core_tests` doesn't.
- `makeQuantConfig` must stay inline: out of line, GCC's reciprocal pass rewrites Post's divisions by N and moves some outputs by 1 ulp (measured before promotion).
- With the detector fix emulated from outside the module, 120-EDO with a 7-note scale and a moving input took about 3.4 µs per sample in Post/Directional and 5.3 µs in Pre/Directional, against 15.6 µs and 15.0 µs without it (measured before promotion).

#### Acceptance

- Every golden trajectory that changes is explained by one of this milestone's fixes, and no other changes, with `core_tests` passing on the regenerated goldens.
- Sequencer steps C4 E4 G4 C5 G4 E4 C4 in C major play exactly those notes, with no notes in between, in Pre and Post with every round mode, in the goldens.
- Jumps of an octave or more in 120-EDO chromatic land in one sample, in Pre and Post, in the goldens.
- A held off-grid input settles on the nearest allowed degree in Post/Directional, at once after a jump and 10 ms after travel stops, in the goldens.
- A very slow or stepped rise makes Directional round steadily in its direction, with no flips, in Pre and Post, in the goldens and in the harness with a 0.01 Hz triangle at 2 to 10 Vpp.
- The direction tracker keeps the direction of a very slow, a stepped and a fast LFO, clears it 10 ms after the input stops and at a jump, treats a semitone in 5-EDO as a jump, reverses when the input moves back, and restarts after a config change or a release, in core tests.
- Boundary chatter, C4+50¢ ± 3¢ in chromatic and C#4 ± 3¢ in C major, makes no output flips at stickiness 5¢ and 20¢ in Pre and Post with Nearest, Up and Down, in the goldens.
- "Chord: Major 7" with A4+20¢ plays B4 in Post, in the goldens.
- A config change resets every channel's latch once, not on every sample, and a mask edit resets them through the revision counter, in core tests with several channels.
- The latch holds inside the stickiness band, holds an input parked on a midpoint, moves straight to the nearest allowed step past the threshold, and visits every allowed step of a slow ramp in order, in core tests of `schmittStep`.
- Pre and Post stickiness in TET follows the period, in a core test.
- 120-EDO with a 7-note scale and a moving input takes no more than the emulated-fix figures above, measured with old and new builds run alternately, and `docs/performance.md` holds the new numbers.
- Spot check: a sequencer into PolyQuanta at default settings plays the scale notes it's sent, and a held note doesn't wobble.

#### Evidence

- `make quick` builds with no compiler warnings, and `make core_tests` passes: the QuantLatch unit tests, and 168 trajectory scenarios with 603,392 samples matching the goldens.
- Each new test failed with its fix undone: the detector not recording `useCustomScale`, not recording or not comparing the scale revision, the latch walking one step per update, stickiness converted without the period, non-strict comparisons, and thresholds half an EDO step from the latched step.
- Each direction tracker test failed with its part undone: no jump test, the direction from one sample's change, no hold time, a jump size near 1e-3 V, no 50¢ cap, a 20¢ cap, a reset that keeps the direction, and a restart that keeps the old anchor.
- The goldens were first recorded from the unchanged module with the new groups added, then regenerated with `make -C tests/harness golden`: 73 of 152 trajectories are bit-identical, and each of the 79 that change traces to one fix.
  - The detector fix lets stickiness hold: `chatter_s5` and `chatter_s20` in every mode, `gap_chatter_*`, and the MOS and TET sweeps.
  - Post's midpoint thresholds: `chord_maj7/Post/*`, `legacy_chatter_s0/Post/*` and `legacy_sweep/Post/*`.
  - Post Directional's fix: every other changed Post/Directional trajectory.
  - The shared latch in Pre: `legacy_chatter_s0/Pre/Dir`, and `legacy_sweep/Pre/Dir`, which no longer stays on one note.
  - Pre stickiness with the period: `legacy_tet_alpha_chatter_s20/Pre/Nearest`, `Up` and `Down`, and `tet_alpha_sweep/Pre/*`; `legacy_tet_alpha_chatter_s20/Pre/Dir` is unchanged.
- In the goldens: the sequencer plays C4 E4 G4 C5 G4 E4 C4 exactly in all 8 modes, the 120-EDO jumps land in one sample, "Chord: Major 7" with A4+20¢ plays B4, and both chatter groups make no flips in Nearest, Up and Down. Directional makes 19 flips in `chatter_s5` and `chatter_s20` in Pre and Post, and in `gap_chatter_*` only in Post: Pre/Directional makes none there.
- Benchmark, 2026-12-04, AMD Ryzen 9 7950X, main's build and this branch's alternated three times on core 4, medians: 120-EDO 7-note LFO takes 3,272 ns in Post/Directional and 5,152 ns in Pre/Directional, against main's emulated-fix 3,360 ns and 5,456 ns; every row is faster than main.
- Benchmark for the direction tracker, 2026-12-05, same machine, the builds before and after it alternated three times on core 4, medians: rows move by −2.5% to +2.9%, and 120-EDO 7-note LFO takes 3,163 ns in Post/Directional and 4,980 ns in Pre/Directional, within the emulated-fix figures. `docs/performance.md` holds these numbers.
- `docs/architecture.md` describes the shared latch, the round modes after it, the direction tracker, and the detector with `scaleChanged()`.
- The developer's test of the branch found Directional flickering between notes on a 0.01 Hz LFO; the direction tracker fixes it.
  - `slow_rise` was recorded from the branch before the fix: 510 rows in Pre/Directional and Post/Directional, and 3 after it.
  - Regenerating the goldens for the tracker changes only Directional trajectories: `slow_rise`, `held_chromatic` (moves under half a step keep the next step through their 50-sample holds), `held_cmajor/Post/Dir` (no next note for a sample after its jumps), each scenario's first sample (the tracker anchors on its first call), and the sweeps' turning sample (one still sample keeps the direction). `held_settle` is new.
  - In the harness at default settings, a rising half-period of a 0.01 Hz triangle at 2, 2.4, 4, 6 and 10 Vpp, smooth or stepped every 16 or 64 samples, makes no reversals in either position, slew on or off, against 134,354 at 2.4 Vpp and 79,305 stepped before.
- The developer's test of the branch passed on 2026-12-05, on the CachyOS desktop with VCV Rack Pro 2.6.6. The first build played the notes it was sent in Pre and Post apart from that Directional flicker, and the build with the direction tracker played one clean change per note from a 0.01 Hz triangle LFO at default settings: Slew → Quantize, Directional, 12-EDO C major, stickiness 5¢.
- Review fixes after that test: the jump capped at 50¢, the release of channels beyond the poly width, and the tests of the direction restarting. The regenerated goldens are bit-identical to the committed ones, and `make quick` and `make core_tests` pass.
  - In the harness, a channel dropped by a width change while rising and brought back played the next note up for 480 samples on its return, with no fade and with the default 100 ms fade, and for none after the fix.

#### Release checks

- Manual: A sequencer through PolyQuanta at default settings plays the notes it's sent, in Pre and in Post.
- Manual: With Nearest rounding, stickiness holds a note steady while the input wavers near a scale boundary.

#### Not included

- Pre Up, Down, and Directional across gaps wider than one step, which is Quantizer Latch in Cents.
- The slew stopping short of its target in Post, which is Slew Fixes.
- A direction hysteresis for Directional Snap, so a wobble smaller than the stickiness doesn't flip its output.
