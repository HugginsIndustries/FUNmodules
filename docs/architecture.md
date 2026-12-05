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
  - `ScaleDefs`: the built-in scale tables for each EDO. `EdoTetPresets`: the TET presets.
  - `Strum`: strum timing. `PanelExport`: the panel snapshot export.
  - `src/core/ui/`: shared menu helpers and parameter quantities, such as the exponential slew-time quantity. These use Rack.
- `res/`: panel SVGs and images.
- `template/`: a starting point for a new module, with its own README. `helpers/`: the scale converter tool, with its own README.

## PolyQuanta's signal path

- Per channel: input → range scale and offset → global attenuverter → slew → quantizer (Pre or Post the slew, blended by strength) → global and range offsets → output limiting.
- Up to 16 channels, with the width forced or following the input. Width changes fade to avoid clicks.
- `process()` allocates nothing and takes no locks.

## Quantizer

- A tuning is an EDO, or a TET of N steps per period of `tetPeriodOct` octaves, with a root and a scale mask.
- Masks are root-relative: bit *i* is *i* steps above the root. Every mask writer stores them that way and every lookup reads them that way.
- A mask whose length doesn't match the tuning's step count is treated as chromatic.
- `QuantLatch` picks each channel's step with one Schmitt latch, `schmittStep`, shared by Pre and Post:
  - It leaves the latched step once the input passes the midpoint to the next allowed step up or down by more than the stickiness, then goes straight to the allowed step nearest the input.
  - Stickiness is set in cents and converted to steps with the period. It is capped at 20 cents or 40% of a step, whichever is smaller, and the status line shows that cap.
  - A latched step outside the scale, as when every note is cleared, re-seeds from the input on every call.
- The round mode acts after the latch. Up and Down play the allowed step above or below the latched one when the input is past it, and Directional does so only while the input travels that way.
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

- `tests/main.cpp` runs the core unit tests in `PolyQuantaCore.cpp`, then the latch's unit tests in `tests/QuantLatchTests.cpp`, then `tests/LatchTrajectoryTests.cpp`.
- The latch trajectory tests replay recorded input through `QuantLatch` and compare each sample with `tests/golden/latch_trajectories.txt`: the step exactly and the output within 1e-5 V.
  - The scenarios are in `tests/golden/latch_scenarios.hpp`.
  - The goldens are recorded from the real `process()` by `tests/harness/golden.cpp`.
- `tests/harness/` compiles the real `src/PolyQuanta.cpp` with the plugin's flags, links the SDK's `libRack`, and drives `process()` headlessly. It holds the golden recorder and the CPU benchmark. Linux x64 only.
- CI (`.github/workflows/build.yml`) runs `make core_tests`, then builds the plugin for Windows, Linux, and macOS.
