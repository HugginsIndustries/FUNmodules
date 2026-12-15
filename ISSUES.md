# FUNmodules Known Issues

Known bugs: things that behave wrong. Improvements are planned work and go in `MILESTONES.md`. Its format is in the tracker skill.

## Quantizer

### Directional Snap flickers on slow input and at slow LFOs' peaks

- **What goes wrong**: With Directional rounding, an input that moves very slowly switches between the next note and the latched one several times instead of changing once. Every LFO slows to that speed for a moment at each peak and trough, so a slow LFO flickers there whenever the input is past the latched note at that moment.
- **How to make it happen**: Send PolyQuanta an input moving slower than about 1.2¢ per second with Directional rounding. Rising from E4+1¢ for 10 s at 0.48¢ and 1¢ per second changed the output 798 and 1,663 times in both signal chains, and at 1.5¢ and 2.4¢ per second once (measured). With a sine in C minor pentatonic and 10¢ stickiness, in both signal chains (measured 2026-12-07):
  - at 0.05 Hz and ±0.25 V, every peak and trough flips 2 to 4 extra times over about 40 ms;
  - at 0.01 Hz and ±0.25 V, each one flips about 100 extra times over about 2 s;
  - at 0.05 Hz and ±1 V, only a peak that goes just past a note flickers;
  - at 0.2 Hz, nothing flickers.
- **How much it matters**: Any slow LFO into Directional gets a burst of audible note changes at each peak and trough: a short one at 0.05 Hz and a long one at 0.01 Hz. Faster sources pass through that speed too quickly to trigger it. Nearest is the default rounding, so it happens only where Directional is picked, as it still is in patches saved while Directional was the default.
- **Since**: v2.0.0, where Directional took its direction from one sample's change and flickered below about 58¢ per second at 48 kHz (inferred).
- **Where**: `QuantLatch::trackDirection` in `src/core/QuantLatch.cpp`: the direction lapses when the input moves less than `kDirectionMoveVolts` (1e-5 V) within `kDirectionHoldSec` (10 ms).

### Directional Snap plays past a slewed glide's landing

- **What goes wrong**: With Slew → Quantize and Directional rounding, a rising glide whose target rests above the scale note it quantizes to plays the next scale note up once the slewed input passes that note, and drops back to it 10 ms after the glide stops. A falling glide whose target rests below its note does the same downward (inferred). With Every note on, the glide never passes the scale note its target quantizes to.
- **How to make it happen**: A rising slew in Slew → Quantize with Directional, to a target that sits above its scale note, as a 12-EDO input often does in an unequal tuning. In 12-EDO C minor pentatonic, a 0.5 s linear Constant time rise from C to 30¢ above G plays Bb from 479 ms to 510 ms, then G, and with Constant time off the Bb lasts about 23 ms; rising to 30¢ below G, or with Nearest, it lands on G without passing it (measured 2026-12-13, in a probe of the core's latch and slew).
- **How much it matters**: A blip of the next scale note, about 10 to 30 ms long, at the end of many rising glides with Directional, which patches saved while it was the default still play. It can sound good as an effect, so whether to fix it is open.
- **Since**: v2.0.0 (inferred).
- **Where**: `postNeighbour` and `QuantLatch::processPost` in `src/core/QuantLatch.cpp`, where `processPostEveryNote` holds Every note's glide to its landing.

## Strum

### Strum holds a fast-moving input

- **What goes wrong**: A strummed channel whose input moves faster than 1e-4 V a sample, 4.8 V/s at 48 kHz, gets its start delay assigned again on every such sample, so it holds its note while the input moves, and plays far fewer of the notes it passes. **Strum on note changes** in `docs/design.md` says a slow LFO on a strummed chord keeps playing. Its CHANGE gate waits with it, since a gate rises when the output moves.
- **How to make it happen**: Strum on with a spread, and a 1 Hz sine of ±1 V into a channel that isn't the first to play. Channel 3 of a 50 ms Up strum, whose delay is 100 ms, in 12-EDO chromatic, Nearest, both TIME knobs at 0 (measured 2026-12-11, in a probe of the core's engine):
  - at ±1 V, 20 note changes in 2 s against 96 without strum, holding up to 337 ms;
  - at ±2 V, 8 against 192, holding up to 481 ms;
  - at ±0.5 V and ±0.25 V, which never move 1e-4 V in a sample, exactly as without strum.
- **How much it matters**: Any LFO or ramp of a few volts a second on a strummed chord freezes every channel with a delay while it moves fastest. A sequencer's steps, which jump once, are unaffected. Telling a jump from movement for strum needs a design call on what counts as a change for a moving input.
- **Since**: v2.1.0, where strum started assigning a delay only when a channel's target moves more than 1e-4 V in one sample.
- **Where**: pass 1 of `QuantaEngine::process` in `src/core/QuantaEngine.cpp`, its target change test against `STRUM_TARGET_TOL` in `src/core/QuantaEngine.hpp`.
