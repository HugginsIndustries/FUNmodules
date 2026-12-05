# FUNmodules Known Issues

Known bugs: things that behave wrong. Improvements are planned work and go in `MILESTONES.md`. Its format is in the tracker skill.

## Quantizer

### Directional Snap flickers on very slow input

- **What goes wrong**: With Directional rounding, an input that rises or falls very slowly switches between the next note and the latched one many times instead of changing once.
- **How to make it happen**: Send PolyQuanta an input moving slower than about 1.2¢ per second, such as a 0.001 Hz LFO at a small amplitude, with Directional rounding. Rising from E4+1¢ for 10 s at 0.48¢ and 1¢ per second changed the output 798 and 1,663 times in both signal chains, and at 1.5¢ and 2.4¢ per second once (measured).
- **How much it matters**: Rare, since common slow sources move much faster: a 0.01 Hz triangle of 2 Vpp moves about 48¢ per second. While it happens, each switch is an audible note change.
- **Since**: v2.0.0, where Directional took its direction from one sample's change and flickered below about 58¢ per second at 48 kHz (inferred).
- **Where**: `QuantLatch::trackDirection` in `src/core/QuantLatch.cpp`: the direction lapses when the input moves less than `kDirectionMoveVolts` (1e-5 V) within `kDirectionHoldSec` (10 ms).

## Slew

### Shape knobs scale the glide time instead of curving it

- **What goes wrong**: The Rise and Fall shape knobs only change how long a glide takes; they don't curve it. The progress the shape was meant to use was the remaining distance over itself, always 1, so each shape setting is a constant rate multiplier and every glide stays an exponential approach.
- **How to make it happen**: Turn up a slew knob, turn the Rise shape knob away from Linear, and glide up between two notes. On a 100 ms glide, Log 100% reaches halfway in 8 samples instead of 3,326, and Exp 100% in 5,822 (measured).
- **How much it matters**: Every patch that uses the shape knobs: no setting gives a logarithmic or exponential curve, and Log settings make glides far shorter than the slew knob shows, about 370 times at Log 100%.
- **Since**: v2.0.2, which computed the progress the same way.
- **Where**: `glide::shapeRateMul` in `src/core/Slew.cpp`, and the panel comments in `src/PolyQuanta.cpp` that call the shape knobs a curve.
