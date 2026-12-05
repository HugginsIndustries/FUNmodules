# FUNmodules Architecture

How the code works now: its layers, conventions, systems, and data layouts. Planned technical changes are marked as planned.

## Layers

- `src/plugin.cpp` and `plugin.json`: the plugin's entry point and its module list. PolyQuanta is the only module.
- `src/PolyQuanta.cpp` and `PolyQuanta.hpp`: the module, its panel widget, and its context menus.
  - The file's header comment maps its parts: params and ports, `process()`, `dataToJson()` and `dataFromJson()`, the widget, and each menu section.
  - Menu actions run on Rack's UI thread; `process()` runs on the audio thread.
- `src/core/`: the module's logic that `core_tests` builds and tests without Rack.
  - `PolyQuantaCore`: the quantizer's pure functions (`snapEDO`, `nearestAllowedStep`, `nextAllowedStep`, `isAllowedStep`), MOS helpers, poly width, `CoreState` with its JSON helpers, and the core unit tests under `UNIT_TESTS`.
  - `QuantLatch`: each channel's quantizer latch, with Pre and Post paths and the config-change detector shared by all 16 channels.
  - `ScaleDefs`: the built-in scale tables for each EDO, each table's count taken from its array. `EdoTetPresets`: the TET presets.
  - `ScaleMask`: the scale mask's writers, which the Scale and EDO menus call; the 12-EDO notes its degrees name, which the Degrees and Root menus and the status line show; and the preset a mask is named after.
  - `Slew`: each channel's slew stage, the slew-time knob taper, and the shape knobs' rate multiplier.
  - `Strum`: strum timing. `PanelExport`: the panel snapshot export.
  - `src/core/ui/`: shared menu helpers and parameter quantities, such as the slew-time quantity. These use Rack.
- `res/`: panel SVGs and images.
- `template/`: a starting point for a new module, with its own README. `helpers/`: the scale converter tool, with its own README.

## PolyQuanta's signal path

- Per channel: input → range scale and offset → global attenuverter → slew → quantizer (Pre or Post the slew, blended by strength) → global and range offsets → output limiting.
- Up to 16 channels, with the width forced or following the input. Width changes fade to avoid clicks.
- `process()` allocates nothing and takes no locks.

## Slew

- Each channel's slew, `glide::Slew`, is an exponential approach: each sample moves the distance left times dt over the glide time, so the rate comes from the slew's own value.
  - Post slews the target before the quantizer; Pre slews the quantized blend after it.
  - Its value is a double, so a long glide lands exactly on its target instead of stopping where a sample's step falls below half a float ulp.
- The glide time is the channel's knob plus the global slew add, plus the strum delay in time-stretch mode.
  - `knobToSec` maps a knob at 0 to 0 s, which implements **Zero slew** in `docs/design.md`, and above 0 runs exponentially from 0.1 ms to 10 s.
  - At or below 0.1 ms, or with the channel's slew turned off, there is no glide, and the slew follows its target, so a glide turned on later starts from the current value.
- The rise and fall shape knobs scale the rate in their direction by `shapeRateMul`, so they change the glide time, not its curve.
- Strum assigns a channel a delay only when its target moves more than 1e-4 V from the previous sample's, or the pitch-safe flag that patches carry changes, which implements **Strum on note changes** in `docs/design.md`. During a start delay the slew isn't advanced, and the output holds.
- A channel that starts playing is seeded from its target on its next pass, through its `seedFromTarget` flag, instead of gliding from stale values:
  - the channels a width change without a fade adds, every channel after a faded width change, since all are silent then, and every channel on the first call, as when a patch loads;
  - its strum change detector starts from the target that pass computes, so joining isn't a target change, and its slew from the value its chain slews: the target in Post, the quantized blend in Pre;
  - in a strum start delay, the seeded pass plays its chain's value, which the delay then holds.

## Quantizer

- A tuning is an EDO, or a TET of N steps per period of `tetPeriodOct` octaves, with a root and a scale mask.
- Masks are root-relative: bit *i* is *i* steps above the root. Every mask writer, each a pure function in `ScaleMask` that the menus call, stores them that way, and every lookup reads them that way.
- A mask whose length doesn't match the tuning's step count is treated as chromatic.
- `QuantLatch` picks each channel's step with one Schmitt latch, `schmittStep`, shared by Pre and Post, which implements **Stickiness** in `docs/design.md`:
  - Its threshold comparisons are strict, so an input parked exactly on a threshold holds the latched step.
  - Stickiness is set in cents and converted to steps with the period. It is capped at 20 cents or 40% of a step, whichever is smaller, and the status line shows that cap.
  - A latched step outside the scale, as when every note is cleared, re-seeds from the input on every call.
- The round mode acts after the latch. Up and Down play the allowed step above or below the latched one when the input is past it, and Directional follows **Directional Snap** in `docs/design.md`.
  - Each channel's direction tracker, `trackDirection`, sets the direction once the input moves 1e-5 V from where it last moved, and keeps it until the input moves that far back or stays put for 10 ms.
  - A change in one sample of more than half a step of the tuning or 50 cents, whichever is smaller, is a jump, not travel, and clears the direction, so a step onto a note settles at once.
  - Pre nudges its output half a step and re-snaps it; Post plays the latched step's allowed neighbour.
  - Across a gap wider than one step, Pre's re-snap lands back on the latched step, so its Up, Down and Directional act like Nearest there. Planned: the nudge takes the next allowed step instead.
- `process()` builds the latch's settings once per call, runs the config-change detector, `checkConfig`, then calls `processPre` or `processPost` for each quantized channel and `release` for every other channel, those beyond the poly width included, so its latch and direction re-seed when it is quantized again.
- The detector resets every channel's latch once when the tuning, root, scale index, custom-scale flag, or scale revision differs from its last run.
  - `scaleChanged()` bumps the scale revision. Every writer of the tuning, scale or mask calls it, `dataFromJson` included, so a mask edit resets the latches.
- `makeQuantConfig` stays inline: out of line, GCC's reciprocal pass rewrites Post's divisions by N and moves some outputs by 1 ulp.
- Planned: tables of allowed pitches in cents, built off the audio thread, replace the linear step searches, and the latch moves to cents, so unequal tunings and Scala files work.

## Persistence

- `dataToJson()` and `dataFromJson()` save the module's state in the patch. The tuning, scale, and quantizer settings go through `CoreState` and its JSON helpers.
- Keys that `CoreState` finds missing take its defaults.

## Tests

- `tests/main.cpp` runs the core unit tests in `PolyQuantaCore.cpp`, then the scale data tests in `tests/ScaleTests.cpp`, then the latch's unit tests in `tests/QuantLatchTests.cpp`, then `tests/LatchTrajectoryTests.cpp`, then the slew stage's tests in `tests/SlewTests.cpp`.
- The latch trajectory tests replay recorded input through `QuantLatch` and compare each sample with `tests/golden/latch_trajectories.txt`: the step exactly and the output within 1e-5 V.
  - The scenarios are in `tests/golden/latch_scenarios.hpp`.
  - The goldens are recorded from the real `process()` by `tests/harness/golden.cpp`.
- The slew goldens, `tests/golden/slew_goldens.txt`, pin how `process()` wires the slew stage: one channel's output in scenarios such as every knob at 0, slew turned off and on, and width changes, plus what typing into the slew-time fields sets.
  - They are recorded from the real module by `tests/harness/slew_golden.cpp`. `make -C tests/harness golden-check` records both golden files again and fails on any difference.
- `tests/harness/` compiles the real `src/PolyQuanta.cpp` with the plugin's flags, links the SDK's `libRack`, and drives `process()` headlessly. It holds the golden recorders and the CPU benchmark. Linux x64 only.
- CI (`.github/workflows/build.yml`) runs `make core_tests`, then builds the plugin for Windows, Linux, and macOS.
