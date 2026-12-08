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
- **How much it matters**: Any slow LFO into Directional, the default rounding, gets a burst of audible note changes at each peak and trough: a short one at 0.05 Hz and a long one at 0.01 Hz. Faster sources pass through that speed too quickly to trigger it.
- **Since**: v2.0.0, where Directional took its direction from one sample's change and flickered below about 58¢ per second at 48 kHz (inferred).
- **Where**: `QuantLatch::trackDirection` in `src/core/QuantLatch.cpp`: the direction lapses when the input moves less than `kDirectionMoveVolts` (1e-5 V) within `kDirectionHoldSec` (10 ms).

## Slew

### Shape knobs scale the glide time instead of curving it

- **What goes wrong**: The Rise and Fall shape knobs only change how long a glide takes; they don't curve it. The progress the shape was meant to use was the remaining distance over itself, always 1, so each shape setting is a constant rate multiplier and every glide stays an exponential approach.
- **How to make it happen**: Turn up a slew knob, turn the Rise shape knob away from 0, and glide up between two notes. On a 100 ms glide, -1 (Log) reaches halfway in 8 samples instead of 3,326, and 1 (Exp) in 5,822 (measured).
- **How much it matters**: Every patch that uses the shape knobs: no setting gives a logarithmic or exponential curve, and settings below 0 (Log) make glides far shorter than the slew knob shows, about 370 times at -1.
- **Since**: v2.0.2, which computed the progress the same way.
- **Where**: `glide::shapeRateMul` in `src/core/Slew.cpp`, and the panel comments in `src/PolyQuanta.cpp` that call the shape knobs a curve.

## Output

### Sum to mono's fade-out jumps and holds voltages

- **What goes wrong**: Turning Sum to mono on starts the channel-count fade, but the output's first channel jumps at once to the full sum and fades out from there, while its other channels hold their last voltages until the fade-out ends. Turning it off jumps the first channel from the sum to its own voltage.
- **How to make it happen**: Play 3 channels, C4, E4 and G4, and turn on Sum to mono with a 5 ms fade. The first channel jumped from 0 V to 0.917 V, the sum, and channels 2 and 3 held 0.333 V and 0.583 V for the 240 samples of the fade-out, before the output dropped to 1 channel and faded in (measured, the `sumOn/Post` scenario in `tests/golden/output_goldens.txt`). Turning it off with E4, G4 and C5 jumped the first channel from the sum, 1.917 V, to its own 0.333 V, and when the fade-out ended channels 2 and 3 appeared with the values written past the port's 1 channel (measured, the `sumOff/Post` scenario).
- **How much it matters**: Only when Sum to mono is switched while playing, for the fade time, 100 ms by default: whatever the poly cable feeds hears the first voice jump and the others freeze.
- **Since**: v2.0.0.
- **Where**: the output stage at the end of `QuantaEngine::process` in `src/core/QuantaEngine.cpp`, which writes only the first channel while summing, though the output keeps the old channel count through the fade-out.

## Randomize

### TRIG stops firing when its low sits above 0 V

- **What goes wrong**: TRIG randomizes on the first pulse and never again while the signal between pulses stays above 0 V, since it re-arms only at 0 V or below.
- **How to make it happen**: Send TRIG 10 V pulses whose low level sits at 0.01 V or more, such as a gate through a VCA that doesn't close fully. With the low at 0.01, 0.05, 0.1 or 0.5 V, only the first of 10 pulses randomized, and with it at 0 V all 10 did (measured).
- **How much it matters**: Rare, since most trigger sources fall to 0 V, but with a source whose low stays above it, TRIG works only once (inferred).
- **Since**: v2.0.0.
- **Where**: `process()` in `src/PolyQuanta.cpp` reads TRIG with `rndGateTrig.process`, whose `dsp::SchmittTrigger` defaults are a 0 V low threshold and a 1 V high one.
- **Intended fix**: Read TRIG with a low threshold of 0.1 V and a high one of 1 V, as **Trigger thresholds** in `docs/design.md` says.
