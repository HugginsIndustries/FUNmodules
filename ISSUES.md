# FUNmodules Known Issues

Known bugs: things that behave wrong. Improvements are planned work and go in `MILESTONES.md`. Its format is in the tracker skill.

## Quantizer

### Directional Snap flickers on very slow input

- **What goes wrong**: With Directional rounding, an input that rises or falls very slowly switches between the next note and the latched one many times instead of changing once.
- **How to make it happen**: Send PolyQuanta an input moving slower than about 1.2¢ per second, such as a 0.001 Hz LFO at a small amplitude, with Directional rounding. Rising from E4+1¢ for 10 s at 0.48¢ and 1¢ per second changed the output 798 and 1,663 times in both signal chains, and at 1.5¢ and 2.4¢ per second once (measured).
- **How much it matters**: Rare, since common slow sources move much faster: a 0.01 Hz triangle of 2 Vpp moves about 48¢ per second. While it happens, each switch is an audible note change.
- **Since**: v2.0.0, where Directional took its direction from one sample's change and flickered below about 58¢ per second at 48 kHz (inferred).
- **Where**: `QuantLatch::trackDirection` in `src/core/QuantLatch.cpp`: the direction lapses when the input moves less than `kDirectionMoveVolts` (1e-5 V) within `kDirectionHoldSec` (10 ms).

### Range offset isn't quantized

- **What goes wrong**: The Range offset is added after the quantizer, so it moves the output off the scale, while its comments, a changelog entry and the "Range mode (pre‑quant)" menu say it comes before.
- **How to make it happen**: Set the Global offset knob to Range offset and turn it to 0.05 V. On E4 in C major it plays 460.00¢, while the same 0.05 V of Global offset plays F, 500.00¢, in both signal chains (measured).
- **How much it matters**: Every patch that uses the Range offset plays off the scale by the offset, unless the offset is a whole number of steps.
- **Since**: v2.0.0.
- **Where**: `process()` in `src/PolyQuanta.cpp` subtracts `rangeOffset` before `QuantLatch::processPre` and `processPost` and adds it back after.
- **Intended fix**: Add it before the quantizer, as **Range in volts** in `docs/design.md` says.

### Octave shift moves 1 V in non-octave tunings

- **What goes wrong**: Each channel's octave shift moves it 1 V for each octave set, in every tuning, so in a tuning whose period isn't an octave it doesn't move by the period.
- **How to make it happen**: Pick Bohlen-Pierce and set a channel's octave shift to +1: the channel moves 1 V, an octave, not a tritave.
- **How much it matters**: Every non-octave tuning: the shift lands the channel somewhere else in the period, and the quantizer then picks a different note of the scale.
- **Since**: v2.0.0, which had non-octave tunings as TET.
- **Where**: `process()` in `src/PolyQuanta.cpp` adds `postOctShift[c] * 1.f` in both signal chains.
- **Intended fix**: Shift by the tuning's period, as **Period shift** in `docs/design.md` says.

### Up and Down lose their neighbour on an octave-shifted channel

- **What goes wrong**: In Quantize → Slew, Up, Down and Directional play no neighbour on a channel whose octave shift moves it past the range window, since the neighbour is held within the window around 0 V.
- **How to make it happen**: Quantize → Slew, Up, C major, Range at 2 Vpp, and a channel's octave shift at +2: C4+30¢ plays 2400.00¢ instead of 2600.00¢. With a 20 Vpp range, or in Slew → Quantize, it plays 2600.00¢ (measured).
- **How much it matters**: Any channel shifted past a narrow range in Quantize → Slew: its round mode acts as Nearest.
- **Since**: v2.0.0, whose round modes held the neighbour within the range limit.
- **Where**: `QuantLatch::processPre` in `src/core/QuantLatch.cpp` bounds the neighbour by `noteBounds(clipLimit)`, around 0 V, while the module adds the octave shift to the latch's input.
- **Intended fix**: Hold the neighbour within the range window as the Range offset and the channel's shift move it.

## Panel

### The module browser's preview leaves out four randomize controls

- **What goes wrong**: PolyQuanta's preview in Rack's module browser has no Randomize time and amount knobs and no Auto and Sync switches.
- **How to make it happen**: Open Rack's module browser and look at PolyQuanta.
- **How much it matters**: Cosmetic: the preview doesn't show the panel as it is.
- **Since**: v2.0.0.
- **Where**: `PolyQuantaWidget`'s constructor in `src/PolyQuanta.cpp` creates the four controls only `if (module)`.
- **Intended fix**: Create them with or without a module, as every other control is.

## Slew

### Shape knobs scale the glide time instead of curving it

- **What goes wrong**: The Rise and Fall shape knobs only change how long a glide takes; they don't curve it. The progress the shape was meant to use was the remaining distance over itself, always 1, so each shape setting is a constant rate multiplier and every glide stays an exponential approach.
- **How to make it happen**: Turn up a slew knob, turn the Rise shape knob away from 0, and glide up between two notes. On a 100 ms glide, -1 (Log) reaches halfway in 8 samples instead of 3,326, and 1 (Exp) in 5,822 (measured).
- **How much it matters**: Every patch that uses the shape knobs: no setting gives a logarithmic or exponential curve, and settings below 0 (Log) make glides far shorter than the slew knob shows, about 370 times at -1.
- **Since**: v2.0.2, which computed the progress the same way.
- **Where**: `glide::shapeRateMul` in `src/core/Slew.cpp`, and the panel comments in `src/PolyQuanta.cpp` that call the shape knobs a curve.

## Randomize

### TRIG stops firing when its low sits above 0 V

- **What goes wrong**: TRIG randomizes on the first pulse and never again while the signal between pulses stays above 0 V, since it re-arms only at 0 V or below.
- **How to make it happen**: Send TRIG 10 V pulses whose low level sits at 0.01 V or more, such as a gate through a VCA that doesn't close fully. With the low at 0.01, 0.05, 0.1 or 0.5 V, only the first of 10 pulses randomized, and with it at 0 V all 10 did (measured).
- **How much it matters**: Rare, since most trigger sources fall to 0 V, but with a source whose low stays above it, TRIG works only once (inferred).
- **Since**: v2.0.0.
- **Where**: `process()` in `src/PolyQuanta.cpp` reads TRIG with `rndGateTrig.process`, whose `dsp::SchmittTrigger` defaults are a 0 V low threshold and a 1 V high one.
- **Intended fix**: Read TRIG with a low threshold of 0.1 V and a high one of 1 V, as **Trigger thresholds** in `docs/design.md` says.
