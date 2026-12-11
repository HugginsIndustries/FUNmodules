# Tests

What the core tests, the golden files and the module harness check, and how. `docs/architecture.md`'s Tests section gives the order `tests/main.cpp` runs the core tests in, and `docs/dev-setup.md` the targets that build and run them.

## Core tests

- `tests/LinearSearches.cpp` keeps the quantizer's linear step searches from before the tuning tables, as the differential tests' reference, and `tests/StepLatch.cpp` the latch from before it moved to cents, on those searches and with its stickiness cap of 40% of the average step, as the latch comparison tests' reference.
- The latch's unit tests check that at the most stickiness every allowed note is reachable from both directions, in every EDO and non-octave preset with every note and with seeded random scales, in just major and the built-in unequal tunings, and in seeded random tables with intervals down to the 0.01-cent minimum, in the periods at 0 V and at ±10 V.
- The table differential tests compare the tables' lookups with the quantizer's linear searches, about 26 million checks:
  - every EDO from 1 to 120 with all notes, one, each MOS preset and 6 seeded random masks, at every root up to 12-EDO and one seeded root above, and each other period (log2(3/2), log2(3) and 0.5 octaves) with fewer masks;
  - points at every midpoint between allowed notes near 0 and near ±10 V, each ±1e-9, 1e-7 and 1e-5 V off, plus seeded random points;
  - `nearestAllowedNote` must pick the linear search's note except within one float ulp of a midpoint, by its own rule there;
  - a note's voltage from cents must be the step quantizer's exactly in periods that are a power of 2 octaves, and within one float ulp in others;
  - the table's midpoints must put every float within 2 ulps of each on the side the linear steps' midpoints do;
  - `nearestAllowedNote` plays allowed notes, never falls as its input rises, snaps a snapped value to itself, and moves one period with its input.
- The latch comparison tests run the step latch and `QuantLatch` side by side over whole input sequences, in 12-, 13-, 31- and 120-EDO and a non-octave tuning of 9 steps per just fifth, with several scales, two roots, 0, 5 and 20 cents, Pre and Post, and every round mode:
  - the sequences are slow ramps over several periods, ramps reversing just inside and outside each threshold, a seeded random walk, steps larger than a period, the input parked on each threshold and dithered by one float ulp, the tuning's whole and half steps as floats, scrambled and then a half step either side of each note, and a walk whose root changes halfway;
  - the latched notes must match, except a threshold decision on an input within 2e-6 cents of the step latch's threshold, which it placed with the stickiness rounded to float steps, and a decision on an input at a midpoint between two scale notes, where the step latch's float steps decided: there a cents latch already on either note must hold it, and one that seeded or arrived from elsewhere must be on its own lookup's note; after either, the step latch follows the cents latch;
  - while the notes match, the outputs must be identical in periods that are a power of 2 octaves and within one float ulp in others;
  - where the step latch's Pre tried to play a neighbour across a gap wider than one step, which its re-snap undid, `QuantLatch` must play the next allowed note that way, wherever it is.
- The Scala parser's tests parse the hand-written `.scl` files in `tests/scala/`, six tunings, one with a Latin-1 description and one with none, and four malformed files, against each one's expected table or error and line, and each edge case of the format from strings. `module_check` imports some of the same files.

## Goldens

- The latch trajectory tests replay recorded input through `QuantLatch` and compare each sample with `tests/golden/latch_trajectories.txt`: the latched note exactly and the output within 1e-5 V.
  - The scenarios are in `tests/golden/latch_scenarios.hpp`.
  - The goldens are recorded from the real `process()` by `tests/harness/golden.cpp`.
- The slew goldens, `tests/golden/slew_goldens.txt`, pin how `process()` wires the slew stage: one channel's output in scenarios such as every knob at 0, slew turned off and on, width changes, and each slew option, plus what typing into the slew-time fields sets.
  - They are recorded from the real module by `tests/harness/slew_golden.cpp`. `docs/dev-setup.md` gives the targets that record and check the golden files.
- The output goldens, `tests/golden/output_goldens.txt`, pin what `process()` writes to the output port: its channel count and every channel's voltage, after the poly-width ramp, in scenarios the latch trajectory and slew goldens leave out.
  - The scenarios cover the width fades, a narrower input and a channel coming back, forced channels and the inputs, the output limit, a channel its period shift brings back from past 10 V, each channel's offset in steps, in an unequal tuning too, its period shift, scale and detune, the chain's arithmetic at 0% strength, the quantize strength and 0% and back, the glide shapes, each strum direction, a strum holding a detuned note, the vibrato under a start-delay strum, and Initialize.
  - Each scenario ends with the lights and each channel's last output. Rack's random generator is seeded before each one, so Random strum draws the same delays every run.
  - They are recorded from the real module by `tests/harness/output_golden.cpp`.
- The patch goldens, `tests/golden/patch_goldens.txt`, pin a new module's patch, before any setting changes, and every patch `module_check` saves, each tuning setup in each run, one key per line in key order with its value as compact JSON.
  - They are recorded by `tests/harness/patch_golden.cpp`, so a change to what patches hold shows there even when `tests/harness/patch_keys.hpp` changes with it.

## Module harness

- `tests/harness/` drives the real module and its `process()` headlessly, built as `docs/dev-setup.md`'s harness bullet says.
  - It holds the golden recorders, the CPU benchmark, and `module_check`.
  - `module_check` drives the real module's settings, menus, knobs and patch save and load, as `docs/dev-setup.md`'s `module-check` bullet lists, importing Scala files through `importScala`.
  - It drives the menus through the functions that build them, read through their items' text, value, tick and action, since a menu item's `step()` needs a window: the Tuning, Root and Scale items, `createTuningItem`, `createRootItem` and `createScaleItem`, which the strip's boxes open, the Quantization section's other menus, such as `appendStickinessMenu`, and each knob's menu, `appendKnobMenu`. The import's file dialog can't run headless.
  - Each "Apply to ▸" row, picked while the other channels hold another value, must change exactly its set's channels, and each channel's knob items only that channel.
  - It checks the panel's layout table, built by `polyQuantaLayout`, for overlaps, items with a size, the gap between labels and between dividers and labels, the panel's and frames' edges, labels in capitals, the title on the panel's background with its capitals centred between the panel's top and the strip's, each strip box between its arrows, which controls show, each knob's ring around it and each block's knobs in the MOD inputs' order, STEP first. `checkKnobRings` checks the rings' setting and CV arcs. The harness measures no font, so each label's box comes from `textWidthMM`, from Share Tech Mono's metrics as constants in `PanelLayout`, and `checkLabelWidths` checks three strings' widths against a model of fontstash's rounding worked out apart from it.
  - It checks that the label below each jack names that jack, and its port's name too, that each block's name box first reads its channel's number at its readout's size, and `nameFits`, which keeps a name to 10 characters. It builds a name box from the table and drives its handlers: a typed character and an over-long paste leave the name, cursor and selection as they were.
  - It reads each background SVG with Rack's nanosvg and checks that it's the panel's size.
  - `checkStripBoxWidths` walks every EDO from 1 to 120, each non-octave and unequal preset tuning, every root and every scale preset through the real Tuning, Root and Scale items, and checks that each value fits its strip box at `textWidthMM`'s width, so a box is as wide as the longest value it shows.
  - It builds the strip's boxes from the table through `polyQuantaStripBox`, as the widget does, and drives them: each box's value is its item's, a new module's in the module browser, a left click opens its menu as a `SourcedMenu` holding the item's rows, a pick from one is one undo step its box follows, an undo rebuilds the open menu's rows, the PRESET box shows its prompt and opens nothing, and a right click passes through to the module.
    - A box opens its menu on Rack's scene, which the harness can't build, since Rack keeps the scene's constructor to itself, so `SceneStandIn` stands in for it: a plain widget in a scene's storage, which is all opening a menu reads and adds to.
  - It builds the module menu through `appendModuleMenu`, as the widget does, and checks its sections' order and the items its Quantization and Output sections offer.
  - It drives the Panel section's items, built by `appendPanelMenu`, which change the widget's choices and record no undo step, and the layout export, which it gives a stand-in export, since the real one writes into Rack's user folder. It checks the theme and the title's colour each pick shows, Auto's under Rack's dark panel setting off and on, and that `themeFileToLoad`, which the widget's `step` swaps the background by, swaps it once the theme shown changes and only then.
  - `tests/harness/patch_keys.hpp` lists every key a patch holds, by name, with the value `dataToJson` writes for it from the module's settings. `module_check` saves and loads the patches of `tests/harness/patch_saves.hpp` against it, so a key that changes its name, type or setting fails even when saving and loading change together.
  - `tests/harness/patch_saves.hpp` saves each tuning setup in eight runs. Every switch, and every setting of two or three values, takes both its values by a code of its own, so every setting is away from its default in some run, and any two keys of one JSON type differ in some run of each setup.
  - Each code is fixed to its setting, not counted in order, so removing or moving a setting leaves every other's values, and the patch goldens, as they were.
  - The harness links a Rack context with an engine, which a ParamQuantity's `setValue` goes through, and Rack's own `history::State`, which Undo and Redo load.
  - `module_check` also builds an event state, which deleting a menu needs, registers a `Plugin` and adds each module whose menus it builds to the engine, since Undo finds a module by its id and checks its plugin and model in the JSON, and a menu's items stop once the engine no longer has their module. Rack's `Slider` locks the cursor through `APP->window`, so its drag events run against a stand-in window with cursor lock off.
