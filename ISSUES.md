# FUNmodules Known Issues

Known bugs: things that behave wrong. Improvements are planned work and go in `MILESTONES.md`. Its format is in the tracker skill.

## Quantizer

### Directional Snap flickers on very slow input

- **What goes wrong**: With Directional rounding, an input that rises or falls very slowly switches between the next note and the latched one many times instead of changing once.
- **How to make it happen**: Send PolyQuanta an input moving slower than about 1.2¢ per second, such as a 0.001 Hz LFO at a small amplitude, with Directional rounding. Rising from E4+1¢ for 10 s at 0.48¢ and 1¢ per second changed the output 798 and 1,663 times in both signal chains, and at 1.5¢ and 2.4¢ per second once (measured).
- **How much it matters**: Rare, since common slow sources move much faster: a 0.01 Hz triangle of 2 Vpp moves about 48¢ per second. While it happens, each switch is an audible note change.
- **Since**: v2.0.0, where Directional took its direction from one sample's change and flickered below about 58¢ per second at 48 kHz (inferred).
- **Where**: `QuantLatch::trackDirection` in `src/core/QuantLatch.cpp`: the direction lapses when the input moves less than `kDirectionMoveVolts` (1e-5 V) within `kDirectionHoldSec` (10 ms).
