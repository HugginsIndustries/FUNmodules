# FUNmodules Architecture

A map of how the code works now: its layers, conventions, systems, and data layouts. A part that needs more has a README in its own folder. Planned technical design is in the milestone entries that build it.

## Layers

- `src/plugin.cpp` and `plugin.json`: the plugin's entry point and its module list. PolyQuanta is the only module.
- `src/PolyQuanta.cpp` and `PolyQuanta.hpp`: the module, its panel widget, and its context menus, which it builds from the core's menus in `src/core/ui/`.
  - The module holds its settings in core: `settings`, a `QuantaSettings`, and `tuning`, a `TuningModel`. The menus and the knobs' quantities read and write them directly, `process()` writes the knobs' copies, and the engine only reads them.
  - Its per-sample chain is core's, `engine`, a `QuantaEngine`. `process()` reads the ports and knobs into the engine's per-call struct, calls it once per sample, and writes the output and the channel lights from what it returns.
  - It keeps what binds to Rack: its params and ports, the Scala import's file dialog and reading the file for `importScala`, the Global knobs' "Set all slews to 0" and "Set all offsets to 0", which write the knobs, setting the Global knobs, their mode switches and the Randomize controls from a loaded patch, writing a dual-mode knob's other bank back on a mode change, and `doRandomize`'s knob writes.
  - The file's header comment maps its parts: params and ports, `process()`, `dataToJson()` and `dataFromJson()`, the widget, and each menu section.
  - Menu actions run on Rack's UI thread; `process()` runs on the audio thread.
- `src/core/`: the module's logic that `core_tests` builds and tests without Rack.
  - `PolyQuantaCore`: MOS helpers, poly width, range and clip helpers, `hi::dsp::clamp`, which limits a value as `rack::clamp` does, `hi::util::isDevVersion`, which tells a dev build's version by its `-dev` suffix, and the core unit tests under `UNIT_TESTS`.
  - `QuantaSettings`: every setting of a module but its tuning, as plain data in groups: the quantizer (its signal chain, strength, round mode and stickiness), strum, the output and Range stage with the channel count, the Global knobs' banks (`DualBank`), always-on flags and the Global offset knob's unit, randomize, and each channel's `ChannelSettings`. Menus write them on the UI thread while the engine reads them.
    - The module's `process()` writes only the copies of knobs and switches kept for their patch keys: each Global knob's banks and mode, from the knob and its mode switch, and Randomize's amount, Auto, Sync and the Time knob's value in its mode.
  - `TuningSettings`: the tuning, root and scale as plain data, and `tableForSettings`, the table they play.
  - `TuningModel`: a `TuningSettings` kept private with the `TablePublisher` and the Scale menu's caches, so every write goes through a writer that publishes the table, as the Quantizer section says.
  - `SettingsJson`: every key a patch holds, with a JSON pair for each group of `QuantaSettings` and one for `TuningSettings`, as the Persistence section says. It's the only one of these that includes Jansson.
  - `QuantaEngine`: the per-sample chain for up to 16 channels, which any module can run, as **Features shared through the core** in `docs/design.md` says. The signal path section below gives its order.
    - It owns the slews and their knob times, the latches, strum's state, the width and its fade, and each channel's last output. It takes the settings, and the table the module acquired, as const, and never writes them.
    - The module gives it a random generator at construction, which Random strum draws from, so the engine has no Rack dependency. PolyQuanta gives it `rack::random::uniform`.
    - The module fills its `Inputs` each sample: the input's connection and channel count, each channel's input volts, with a mono input on every channel, each channel's offset and slew knob, the shape knobs, and the sample time and rate. A module with several inputs passes their merged connection and channel count.
    - Every field of `Inputs` and `Outputs` has a default, so a field a module or the engine never sets holds its default. PolyQuanta keeps both as members, since setting their defaults on every sample costs a few percent.
    - A per-sample value a module adds, such as a CV input's, goes in `Inputs`, never into the settings, so the menus and patches keep the base values.
    - It reads the Global knobs from their banks, which the module copies the knobs into before the call, so the engine needs no knob of theirs.
    - Its `Outputs` give the output's voltages and widths. The module sets the port's channel count, writes the channels the sample wrote, leaving the others as they were, then sets the count after the sample, which a finished fade-out switches.
    - Each sample's loop is one function, `QuantaEngine::process`, compiled once in `QuantaEngine.cpp`, so every module calls the same code. Under the plugin's `-O3 -funsafe-math-optimizations`, moving part of it into a helper of its own, or inlining the latch's calls into it, can change outputs by an ulp, which the goldens catch.
  - `QuantLatch`: each channel's quantizer latch, with Pre and Post paths and the config-change detector shared by all 16 channels.
  - `ScaleDefs`: the built-in scale tables for each EDO, each table's count taken from its array.
  - `TuningPresets`: the non-octave presets and the built-in just-intonation and historical tunings, in the Tuning menu's order, each built from its published definition, such as ratios or a chain of tempered fifths, with its source cited beside it, which implements **Built-in tunings follow their sources** in `docs/design.md`. It also lists every built-in unequal tuning (`unequalPresets`), finds the preset a non-octave or unequal tuning is, which the menu ticks and names, an unequal one within a millionth of a cent so a patch saved on another system still names it, and names Carlos Alpha the default non-octave preset, which `TuningSettings` start from.
  - `ScaleMask`: the scale mask's writers, which the Scale and Tuning menus call, and whether an edit keeps a note; the scale carried across a tuning change; the 12-EDO notes its degrees and the Root's steps name, and `noteLabel`, the label every Degrees row shows, and every Root row in EDO and non-octave tunings, which implements **Notes named in 12-EDO** in `docs/design.md`; and the preset a mask is named after.
    - A note halfway between two 12-EDO notes takes the upper one's name within 1e-9 semitones, so the plugin's `-funsafe-math-optimizations` can't flip one.
  - `CentsText`: `centsText`, every cents value the menus and readings show, to two decimals, and `floorToHundredth`, which rounds the Stickiness limit down, which implements **Cents to two decimals** in `docs/design.md`. `ScaleMask`, the menus and the per-channel readings use it.
  - `Slew`: each channel's slew stage, the slew-time knob taper, and the shape knobs' rate multiplier.
  - `KnobMaps`: the Global slew knob's attenuverter gain (`hi::dsp::attenuverter`), the Range offset the Global offset knob plays, limited to ±5 V (`hi::dsp::rangeOffsetVolts`), and the Randomize time knob's free-mode taper and sync-mode clock ratios (`hi::dsp::rndtime`). They're inline, so the engine and `process()` compile them in place, and the knobs' quantities read the knobs through them too.
  - `TuningTable`: a tuning's notes in cents with its period, and its scale as per-note arrays: which notes are allowed, at least one, how far the next allowed note is either way, the midpoints to those notes, which the latch's thresholds start from, and the most stickiness each of those boundaries holds.
    - `makeEqualTable` builds EDO and non-octave tunings, `unequalTable` an unequal tuning's listed notes and period, and `checkTable` checks a table's invariants.
    - `originCents` is the pitch of note 0, which every note and midpoint counts from: 0 in EDO and non-octave tunings, and Root's 12-EDO pitch in an unequal tuning, which implements **Root moves unequal tunings** in `docs/design.md`. An origin of 0 changes no bit of an EDO or non-octave lookup.
    - A note is a `TableNote`, an entry and its period, ordered by pitch. `noteNumber` and `noteOfNumber` convert it to and from its number across periods, which is its step in an equal tuning.
    - `noteCents` and `noteVolts` give a note's pitch, `nextAllowedNote` its allowed neighbour, and `nearestAllowedNote` the allowed note nearest an input, in cents, in O(log n).
    - `noteBounds` finds the notes within a range window, a limit around a center, and `boundNote` keeps a note between them, for Pre's round modes.
  - `TablePublisher`: hands tables from the UI thread to `process()` without a lock or allocation on the audio thread, and frees each table once `process()` has acquired a newer one.
  - `ScalaParser`: `parseScala` reads a Scala `.scl` file's text into a `TuningTable` of its notes and period, named after its description, with every note allowed, or rejects it with a `ScalaError`, the file's line and a reason in words. The tuning model's `playScala` calls it.
    - It reads the format as its description, https://www.huygens-fokker.org/scala/scl_format.html, gives it: `!` comment lines, the description, the note count, then one value per line, cents when it has a `.`, otherwise a ratio `n/d` with one slash, or `n`, with anything after a value ignored.
    - Text that isn't valid UTF-8 is read as Latin-1 and converted, so the name, and the reasons that quote the file, are always UTF-8, which Jansson's `json_string` needs to save the name, and which implements **Scala files in Latin-1** in `docs/design.md`.
    - Where that description says nothing, it drops a UTF-8 BOM, reads LF or CRLF, skips blank lines after the description, which may itself be blank, and ignores text after the count and lines past it. It rejects a count of 0, which the description allows, since a tuning needs a period.
    - Numbers are read digit by digit into doubles, so long numerators don't overflow and the process's locale doesn't change them.
    - The last value is the period, after the implicit 1/1. A period whose octaves overflow a float is too large, as `checkTable` also holds. The notes are checked in file order, as **Descending Scala files are rejected** in `docs/design.md` says, never sorted, and `checkTable` checks the result.
  - `Strum`: strum's delays across the channels, and their countdown in start-delay mode. Random draws from the generator the engine passes it, one draw per channel in channel order, so `core_tests` run it as the plugin does.
  - `ChannelSets`: the sets of channels a batch menu or "Apply to ▸" changes, as masks with bit *c* for channel *c* counted from 0, so the panel's odd channels are the even bits; any mask is a chosen set. `forEachChannel` applies a setting to each channel of a set below a channel count, so every batch changes exactly its set.
  - `src/core/ui/`: shared menu helpers, the quantizer's and the channels' menus, parameter quantities, such as the slew-time quantity, and the panel layout export. These use Rack, so `core_tests` doesn't build them.
    - Every knob's quantity gives Rack the knob's label (`getLabel`), its number (`getDisplayValue` and `setDisplayValue`) and its unit (`getUnit`), and leaves formatting the number and reading typed text to Rack's `ParamQuantity`, which implements **Knobs read like Rack's** and **Knobs take plain numbers** in `docs/design.md`.
      - Rack formats the number to `displayPrecision`, 5 significant digits, and reads typed text as a math expression with tinyexpr, so text it can't read changes nothing; its menu's first line and tooltip show `getString`, and its field `getDisplayValueString`, as Rack 2.6.6's https://github.com/VCVRack/Rack/blob/v2.6.6/src/Quantity.cpp and https://github.com/VCVRack/Rack/blob/v2.6.6/src/app/ParamWidget.cpp show.
      - `Quantities` holds the offset knobs' `SemitoneVoltQuantity` and the slew knobs' `SlewTimeQuantity`, with `shownTime`, `typedTime` and `timeUnit`, which show a time in ms below 1 s and in s from 1 s and read a typed number in the unit shown.
      - `GlobalSlewDualQuantity` and `GlobalOffsetDualQuantity` read their mode through a pointer to their knob's `DualBank` mode, which the module sets. The Randomize time quantity reads the module's Sync mode, so it's defined in the module's constructor. The shapes and the Randomize amount use Rack's plain `ParamQuantity`, the amount with a display multiplier of 100 and "%".
      - The Randomize time in sync mode shows and reads its clock ratio itself, since a ratio isn't a number. Its taper and ratios, and the Global slew's attenuverter gain, are in core's `KnobMaps`, which the engine and `process()` also read, so the knob shows what plays.
      - The two mode switches and the Randomize Auto and Sync switches are `configSwitch` switches with their choices' labels.
    - `MenuHelpers`' `StayOpenItem` is the menu item for every setting and submenu in PolyQuanta's menus, which implements **Menus stay open** in `docs/design.md`.
      - Rack closes a menu when an item's action event is still consumed after `onAction`. `StayOpenItem::onAction` runs the action and unconsumes it; a Ctrl-click, which Rack doesn't consume, stays open too.
      - Its `step()` reads its text, right-hand text, tick and enabled state from functions every frame. A disabled item shows its reason, if any, as its right-hand text, and Rack ignores clicks on it.
      - `createItem`, `createCheckItem`, `createBoolPtrItem` and `createSubmenuItem` mirror Rack's helpers. `enabledWhen` adds the enabled state and its reason, and `withValue` gives a submenu's parent the value its submenu picks, in the short form its ticked row shows.
      - Rack builds a submenu again each time its parent item is hovered, so a submenu that lists something set elsewhere in the menu, such as the Degrees rows after an EDO change, is current when it opens.
      - Rack places a submenu beside its parent item once, as it opens, so the parent item keeps it there every frame when a change resizes the open menu.
      - `addRowsInSubmenus` splits a long list, such as the Root and Degrees rows, into submenus titled with their rows' numbers, counted from 0.
      - A one-off action outside the module, such as the panel export or the Scala import, is Rack's own item, which closes the menu.
      - `channelSets` gives All, Odd and Even, named `ChannelSet`s in the order **Batch menus** in `docs/design.md` sets, and `addChannelSetRows` adds a row for each set that applies a function to its channels through `forEachChannel`. The Global knobs' batch menus in `ChannelMenus` build `channelSets` themselves.
      - `createOnOffBatchItem` builds an on/off batch menu from those rows, each set's "on" row, then each set's "off" row, and `createApplyToItem` builds "Apply to ▸", whose rows give a channel's value to each channel of their set through the function its menu passes. Both take the list of sets, so a module with more sets passes a longer list. No menu offers "Apply to ▸".
    - `QuantizerMenus`: the module menu's Quantization section, the Signal chain, Tuning, Root, Scale, Round, Stickiness and Strum menus and the Quantize strength slider, as free functions taking the tuning model and the settings groups they set. The Tuning menu takes its import as a callback, the module's file dialog.
    - `ChannelMenus`: the knobs' items for the channels' settings, as free functions: a channel's slew item, and its offset knob's pre-range sliders, snap mode, Quantize to scale and period shift items, from its `ChannelSettings`; the Global knobs' always-on items, batch menus and reset of every shift, from `GlobalKnobSettings` and every channel's settings with their count; and the knob resets as callbacks.
      - The module's `appendKnobMenu` builds each knob's items from them, after Rack's own, with the randomize lock and allow items, so the harness builds any knob's menu.
    - `PanelExport`: the panel layout export, the panel's artwork with each control drawn over it, which logs the file it wrote or why it couldn't. The module's menu offers it only in a dev build, by `isDevVersion` on the plugin's version, which implements **Dev-build tools** in `docs/design.md`.
- `res/`: panel SVGs and images.
- `template/`: a starting point for a new module, with its own README. `helpers/`: the scale converter tool, with its own README.

## PolyQuanta's signal path

- Per channel: input → global attenuverter → channel and Global offsets, with their snap → the channel's scale and post-scale offset → slew, in Slew → Quantize → Range Clip or Scale around 0 V → Range offset and period shift → latch and round mode → strength blend → slew, in Quantize → Slew → output limit.
  - The Range offset and the period shift come before the latch, so every note played is quantized within the range window they move, which implements **Range in volts** in `docs/design.md`. The period shift moves a channel by whole periods of the playing tuning, the table's `periodOct` in volts, which implements **Period shift** in `docs/design.md`.
- Up to 16 channels, with the width forced or following the input. Width changes fade to avoid clicks.
- `process()` and the engine allocate nothing and take no locks.
- The channel lights update every 16 samples from the engine's last outputs, through a `ClockDivider`, smoothing over that time.

## Slew

- Each channel's slew, `glide::Slew`, is an exponential approach: each sample moves the distance left times dt over the glide time, so the rate comes from the slew's own value.
  - Post slews the target before the quantizer; Pre slews the quantized blend after it.
  - Its value is a double, so a long glide lands exactly on its target instead of stopping where a sample's step falls below half a float ulp.
- The glide time is the channel's knob plus the global slew add, plus the strum delay in time-stretch mode.
  - `knobToSec` maps a knob at 0 to 0 s, which implements **Zero slew** in `docs/design.md`, and above 0 runs exponentially from 0.1 ms to 10 s.
  - The engine keeps each slew knob's time, and Slew add's, in a `KnobTime`, which recomputes it only when the knob moves.
  - At or below 0.1 ms, or with the channel's slew turned off, there is no glide, and the slew follows its target, so a glide turned on later starts from the current value.
- The rise and fall shape knobs scale the rate in their direction by `shapeRateMul`, so they change the glide time, not its curve.
- Strum assigns a channel a delay only when its target moves more than 1e-4 V from the previous sample's, which implements **Strum on note changes** in `docs/design.md`. During a start delay the slew isn't advanced, and the output holds.
- A channel that starts playing is seeded from its target on its next pass, through its `seedFromTarget` flag, instead of gliding from stale values:
  - the channels a width change without a fade adds, every channel after a faded width change, since all are silent then, and every channel on the first call, as when a patch loads;
  - its strum change detector starts from the target that pass computes, so joining isn't a target change, and its slew from the value its chain slews: the target in Post, the quantized blend in Pre;
  - in a strum start delay, the seeded pass plays its chain's value, which the delay then holds.

## Quantizer

- A tuning is an EDO, a non-octave tuning of N steps per period of `nonOctavePeriodOct` octaves, or an unequal tuning (`hi::dsp::TuningMode`), with a root and a scale mask.
  - In EDO and non-octave tunings the root is a step, and the table rotates the mask onto it. In an unequal tuning it's a 12-EDO note, read mod 12, which moves the tuning (`originCents`), and the mask applies from the tuning's first note; the Root menu lists the 12 note names.
  - The tuning model keeps an unequal tuning's notes, period and name in an `hi::dsp::UnequalTuning`: a built-in one from the Tuning menu, or one a loaded patch holds.
- The Tuning menu is `appendTuningMenu` in `QuantizerMenus`, a free function the context menu calls, so the module harness drives it headlessly. Its header and each group's value read the settings through `TuningPresets`' lookups, which implements **One Tuning menu** in `docs/design.md`.
  - The Root and Stickiness menus are free functions the same way, `appendRootMenu` and `appendStickinessMenu`, and so are each offset knob's period shift items, `appendPeriodShiftItems`, and the Global offset knob's reset of every shift, `appendResetAllShiftsItem`, in `ChannelMenus`.
  - The period shift's items read "Octave shift" and "+1 oct" when the newest table's period is an octave, by `periodIsOctave` in `TuningTable`, within 0.01 cents of 1200, and "Period shift" and "+1 period" otherwise, which implements **Period shift** in `docs/design.md`. The tuning can't change while a knob's menu is open, so they read it when the menu is built.
- The Tuning menu's last item, "Import Scala scale (.scl)…", is Rack's own closing item. It opens the system's file dialog through the Rack SDK's osdialog, as Rack's own Open dialog does, filtered to `.scl`, in the folder of the last file picked for import since Rack started, kept in a static, which implements **Imports start in the last folder** in `docs/design.md`.
  - The module's `importScala` reads the file with `rack::system::readFile`, and the tuning model's `playScala` parses it with `parseScala` and plays it through `changeToUnequal`, named after its description or its file's name without the extension. It returns "" or why it failed, naming the file, and on a failure changes nothing, which implements **Failed imports keep the current tuning** and **Imported tunings show their description** in `docs/design.md`.
  - A failure is shown in osdialog's warning dialog, as Rack shows its own load errors.
- Every tuning change goes through the tuning model's `changeTuning`, for EDO and non-octave tunings, or `changeToUnequal`, from any tuning, which implements **Imported tunings can be left** in `docs/design.md`. Both carry the scale with `mask::retuned`, given each tuning's notes, period and whether Root moves it (`mask::TuningShape`), which implements **Scales keep their shape across tunings** in `docs/design.md`:
  - Between EDO and non-octave tunings it moves the root to the new step nearest its position in the period, then each note of the scale to the step nearest its own position, root plus degree, so rounding the two apart can't add up.
  - Into or out of an unequal tuning, the root goes by its position: a step's pitch over its period, and an unequal tuning's root, one of the 12 notes, that many twelfths of its period, so it keeps its name between unequal tunings. Each note keeps its interval above the root, as a share of the period, landing on the new tuning's nearest step or note, so the root stays on an unequal tuning's first note. When a switch and its way back keep the root and the scale is in **Scales keep their shape across tunings**.
  - Ties, half way in exact arithmetic, go to the upper step or note within 1e-9, so the plugin's `-funsafe-math-optimizations` can't flip one.
  - A scale that plays every note plays every note of the new tuning.
- The Scale menu is `appendScaleMenu`, a free function like the Tuning menu's. It lists the presets `scale::presetScales` in `ScaleMask` gives: an EDO's own, a non-octave tuning's for its step count, under its preset's group, and 12-EDO's for an unequal tuning of 12 notes per octave. The tuning model's `playingPreset` names the scale from the same list, picked with `pickPreset`, and works it out again only after a write, as it does the header's MOS (`mos`). MOS detection and the MOS presets don't run in an unequal tuning, and its Degrees rows name each note's real pitch (`unequalDegreeNote`).
- Masks are root-relative: bit *i* is *i* steps above the root. Every mask writer, each a pure function in `ScaleMask` that the menus call, stores them that way, and every lookup reads them that way.
- A mask with no notes, or whose length doesn't match the tuning's step count, plays every step, which implements **Scales keep a note** in `docs/design.md`:
  - `playsEveryNote` in `TuningTable` holds the rule. `setScale` applies it to every table, so a table's scale always has a note and the lookups have no case for an empty one.
  - The scale editors, the Scale menu's checkmark, and its header's scale name and MOS read the mask through `mask::current`, by the same rule, so they show what plays and opening the Degrees menu writes nothing.
- No mask writer leaves the mask without a note: "Clear to Root" keeps the root, and `toggled` and `inverted` return the mask as it plays (`mask::current`) when they would empty it.
  - `canToggle` and `canInvert` disable the items **Scales keep a note** names, with the reason as right-hand text, since Rack's menu items have no tooltips. The menu reads them every frame, as it does the Degrees rows' ticks through `mask::isOn`, so they follow each edit while the menu stays open.
- `QuantLatch` picks each channel's note with one Schmitt latch, `schmittStep`, shared by Pre and Post, in cents against the table's notes, which implements **Stickiness** in `docs/design.md`:
  - Each channel keeps its latched note as a table entry and a period, since on a tuning with uneven intervals an entry alone doesn't give the pitch.
  - The input is its volts times 1200, exact in double. The thresholds are the table's midpoints to the next allowed note either way, counted from the start of the latched note's period, plus or minus the stickiness in cents.
  - Its threshold comparisons are strict, so an input parked exactly on a threshold holds the latched note, and so does an input on the midpoint itself, as `onMidpoint` reads it.
  - A seed, and a move past a threshold, go to `nearestAllowedNote`'s note, or to the neighbour when that is further.
  - The stickiness is clamped at each boundary to the table's `maxStickUp` or `maxStickDn`, which implements **Stickiness limit** in `docs/design.md`. `setScale` fills them, and `maxStickiness`, the smallest over the scale, which the Stickiness menu's header shows rounded down to a hundredth of a cent (`floorToHundredth`).
  - Every note plays one voltage, converted from its cents to float once by `noteVolts`, whether it's latched or played as a neighbour.
- `onMidpoint` counts an input that is the float nearest the midpoint of two neighbouring scale notes as on the midpoint, since a float can't hold most midpoints exactly. A seed or a jump onto a midpoint takes `nearestAllowedNote`'s tie rule, and a latch already on either neighbour holds it, as stickiness above 0 does, so the float's rounding never decides a note there: A# into C major after C plays B in every octave, also at 0 cents.
  - On the midpoint, `nearestAllowedNote`'s upper note wins, except below 0 V between notes an odd number of notes apart, where the lower one does: the step quantizer's tie rule, from its rounding of half steps away from 0.
  - It picks the step quantizer's notes except within one float ulp of a midpoint, where the step quantizer's rounding to float steps decided.
- The round mode acts after the latch, in Pre and Post alike. Up and Down play the allowed note above or below the latched one when the input is past it, and Directional follows **Directional Snap** in `docs/design.md`.
  - Each channel's direction tracker, `trackDirection`, sets the direction once the input moves 1e-5 V from where it last moved, and keeps it until the input moves that far back or stays put for 10 ms.
  - A change in one sample of more than half the tuning's average step (its period over its note count, a step in an equal tuning) or 50 cents, whichever is smaller, is a jump, not travel, and clears the direction, so a step onto a note settles at once.
  - Post counts the input as past the note beyond 1e-5 semitones in every round mode. Pre's Up and Down count it past beyond 0.1% of the tuning's average step, at least 1e-5 V, and Pre's Directional once it's past at all. Pre keeps the neighbour within the range window, the Range stage's limit around the Range offset, moved by the channel's period shift: it checks the window inline and calls `boundNote` only for a neighbour past it, which isn't played, except that from beyond the window a move back plays the allowed note within it nearest its edge.
- The quantizer reads only its tuning table, never the tuning settings or mask:
  - The tuning model keeps the tuning, root and scale private, so each change goes through one of its writers, and each writer builds a table from them and publishes it, `load`, which `dataFromJson` calls, included. Its constructor publishes the first table.
  - `process()` acquires the newest table once per call, before anything else, and the engine reads it until the next call, so a menu action that replaces the mask vector can't free memory the engine is reading. The latch and the offsets' Semitone snapping both read it.
  - The offsets' Semitone snapping steps by the table's `stepsPerOctave`, its note count over its period in octaves, and the offset knobs' Semitones display and typing count the same steps from the newest published table, so the field shows what plays: a step in EDO and non-octave tunings, an unequal tuning's average step.
  - The Stickiness menu's header reads the newest table for the stickiness limit.
- The engine calls the latch's `beginCall` once per call, which computes what every channel shares (the stickiness, the direction tracker's sizes and Pre's sizes, with the notes within the range window found again only when the table, the range limit or the Range offset changes; a channel's period shift moves them by whole periods without a search) and runs the config-change detector, then calls `processPre` or `processPost` for each quantized channel and `release` for every other channel, those beyond the poly width included, so its latch and direction re-seed when it is quantized again.
- The detector resets every channel's latch once when the table differs from its last run's, so any change to the tuning, root or scale resets the latches.

## Persistence

- `dataToJson()` and `dataFromJson()` save and load every setting through `SettingsJson`, which names each key, so another module that shares the settings saves them under the same keys.
  - Each group of `QuantaSettings` has its own pair, such as `quantizerToJson` and `quantizerFromJson`, so a module saves only the groups it has; `settingsToJson` and `settingsFromJson`, which PolyQuanta calls, take every group. `tuningToJson` and `tuningFromJson` save and load `TuningSettings`.
  - Booleans save as JSON booleans, counts and choices as integers, and other numbers as reals. Booleans and integers load only from their own type, and reals from any number; a key of another type loads as missing.
  - `dataFromJson()` loads into new settings and then replaces the module's, so the patch's settings come only from the patch, whatever the module held.
- EDO and non-octave tunings save their settings (`edo`, `nonOctaveSteps`, `nonOctavePeriodOct`) and are rebuilt on load; an unequal tuning also saves its notes (`unequalNotes`, in cents from its first note), its period (`unequalPeriodCents`) and its name (`unequalName`), which implements **Patches hold their tunings** in `docs/design.md`.
  - A loaded built-in keeps its notes bit for bit, so the Tuning menu names it again.
  - Rack writes patches with Jansson's default of 17 significant digits, so reals, the notes' cents included, load bit for bit.
- A key a patch lacks keeps its default, and no code reads keys that only earlier versions wrote, which implements **Old patches** in `docs/design.md`.
- `SettingsJson.hpp` is the only core header that includes Jansson: the Rack SDK's in the plugin, and the system's in the core tests, which link it. The settings' own headers don't, so code that only uses the settings doesn't bring it in.

## Tests

- `tests/main.cpp` runs the core tests in this order:
  - the core unit tests in `PolyQuantaCore.cpp`;
  - the scale data tests in `tests/ScaleTests.cpp`;
  - the latch's unit tests in `tests/QuantLatchTests.cpp`, then `tests/LatchTrajectoryTests.cpp` and `tests/LatchComparisonTests.cpp`;
  - the slew stage's tests in `tests/SlewTests.cpp`, and the knob maps' tests in `tests/KnobMapsTests.cpp`;
  - the tuning table and publisher tests in `tests/TuningTableTests.cpp`, whose publisher test runs a second thread;
  - the built-in tunings' tests in `tests/TuningPresetsTests.cpp`, which check each against its ratios or its published values, then `tests/TableDifferentialTests.cpp`;
  - the Scala parser's tests in `tests/ScalaParserTests.cpp`;
  - the tuning model's tests in `tests/TuningModelTests.cpp`, which check that after each writer the newest table is the settings' and the Scale menu's preset and MOS follow;
  - the patch JSON round trips in `tests/PatchJsonTests.cpp`, which write and read the tuning and the quantizer's settings through `SettingsJson` as Rack writes a patch;
  - the channel sets' tests in `tests/ChannelSetsTests.cpp`, which check that `forEachChannel` changes exactly All, Odd, Even or a chosen set of channels, within a channel count.
- `tests/LinearSearches.cpp` keeps the quantizer's linear step searches from before the tuning tables, as the differential tests' reference, and `tests/StepLatch.cpp` the latch from before it moved to cents, on those searches and with its stickiness cap of 40% of the average step, as the latch comparison tests' reference.
- The latch's unit tests check that at the most stickiness every allowed note is reachable from both directions, in every EDO and non-octave preset with every note and with seeded random scales, in just major and the built-in unequal tunings, and in seeded random tables with intervals down to the 0.01-cent minimum, in the periods at 0 V and at ±10 V.
- The table differential tests compare the tables' lookups with the quantizer's linear searches, about 48 million checks:
  - every EDO from 1 to 120 with all notes, one, each MOS preset and 6 seeded random masks, at every root up to 12-EDO and one seeded root above, and each other period (log2(3/2), log2(3) and 0.5 octaves) with fewer masks;
  - points at every midpoint between allowed notes near 0, near each bound and near ±10 V, each ±1e-9, 1e-7 and 1e-5 V off, plus seeded random points;
  - `nearestAllowedNote` must pick the linear search's note except within one float ulp of a midpoint, by its own rule there;
  - a note's voltage from cents must be the step quantizer's exactly in periods that are a power of 2 octaves, and within one float ulp in others;
  - the table's midpoints must put every float within 2 ulps of each on the side the linear steps' midpoints do;
  - `boundNote` must keep every allowed note near each bound where the linear `snapEDO`'s bound kept it;
  - `nearestAllowedNote` plays allowed notes, never falls as its input rises, snaps a snapped value to itself, and moves one period with its input.
- The latch comparison tests run the step latch and `QuantLatch` side by side over whole input sequences, in 12-, 13-, 31- and 120-EDO and a non-octave tuning of 9 steps per just fifth, with several scales, two roots, 0, 5 and 20 cents, Pre and Post, every round mode and a 2 V range limit:
  - the sequences are slow ramps over several periods, ramps reversing just inside and outside each threshold, a seeded random walk, steps larger than a period, the input parked on each threshold and dithered by one float ulp, the tuning's whole and half steps as floats, scrambled and then a half step either side of each note, and a walk whose root changes halfway;
  - the latched notes must match, except a threshold decision on an input within 2e-6 cents of the step latch's threshold, which it placed with the stickiness rounded to float steps, and a decision on an input at a midpoint between two scale notes, where the step latch's float steps decided: there a cents latch already on either note must hold it, and one that seeded or arrived from elsewhere must be on its own lookup's note; after either, the step latch follows the cents latch;
  - while the notes match, the outputs must be identical in periods that are a power of 2 octaves and within one float ulp in others;
  - where the step latch's Pre tried to play a neighbour across a gap wider than one step, which its re-snap undid, `QuantLatch` must play the next allowed note that way, kept within the limit.
- The latch trajectory tests replay recorded input through `QuantLatch` and compare each sample with `tests/golden/latch_trajectories.txt`: the latched note exactly and the output within 1e-5 V.
  - The scenarios are in `tests/golden/latch_scenarios.hpp`.
  - The goldens are recorded from the real `process()` by `tests/harness/golden.cpp`.
- The slew goldens, `tests/golden/slew_goldens.txt`, pin how `process()` wires the slew stage: one channel's output in scenarios such as every knob at 0, slew turned off and on, and width changes, plus what typing into the slew-time fields sets.
  - They are recorded from the real module by `tests/harness/slew_golden.cpp`. `docs/dev-setup.md` gives the targets that record and check the golden files.
- The output goldens, `tests/golden/output_goldens.txt`, pin what `process()` writes to the output port: its channel count and every channel's voltage, after the poly-width ramp and the sum to mono, in scenarios the latch trajectory and slew goldens leave out.
  - The scenarios cover the sum and average and turning them on and off, the width fades, a narrower input and a channel coming back, forced channels and the inputs, the output clip, the Range stage and its offset, the Global knobs' modes and banks, each channel's offset, period shift, scale and offset, the chain's arithmetic unquantized, the quantize strength and switch, the glide shapes, each strum behavior and direction, and Initialize.
  - Each scenario ends with the lights, each channel's last output, and the settings `process()` copies from the knobs. Rack's random generator is seeded before each one, so Random strum draws the same delays every run.
  - They are recorded from the real module by `tests/harness/output_golden.cpp`.
- The patch goldens, `tests/golden/patch_goldens.txt`, pin a new module's patch, before any setting changes, and every patch `module_check` saves, each tuning setup in each run, one key per line in key order with its value as compact JSON.
  - They are recorded by `tests/harness/patch_golden.cpp`, so a change to what patches hold shows there even when `tests/harness/patch_keys.hpp` changes with it.
- The Scala parser's tests parse the hand-written `.scl` files in `tests/scala/`, six tunings, one with a Latin-1 description and one with none, and four malformed files, against each one's expected table or error and line, and each edge case of the format from strings. `module_check` imports some of the same files.
- `tests/harness/` drives the real module and its `process()` headlessly, built as `docs/dev-setup.md`'s harness bullet says.
  - It holds the golden recorders, the CPU benchmark, and `module_check`.
  - `module_check` drives the real module's settings, menus, knobs and patch save and load, as `docs/dev-setup.md`'s `module-check` bullet lists, importing Scala files through `importScala`.
  - It drives the Quantization section's menus, built by their `append…Menu` functions, and each knob's menu, built by `appendKnobMenu`, read through their items' text, value, tick and action, since a menu item's `step()` needs a window. The import's file dialog can't run headless.
  - Each batch row, picked while every channel holds the other value, must change exactly its set's channels, and each channel's knob items only that channel.
  - `tests/harness/patch_keys.hpp` lists every key a patch holds, by name, with the value `dataToJson` writes for it from the module's settings. `module_check` saves and loads the patches of `tests/harness/patch_saves.hpp` against it, so a key that changes its name, type or setting fails even when saving and loading change together.
  - `tests/harness/patch_saves.hpp` saves each tuning setup in eight runs. Every switch, and every setting of two or three values, takes both its values by a code of its own, so every setting is away from its default in some run, and any two keys of one JSON type differ in some run of each setup.
  - Each code is fixed to its setting, not counted in order, so removing or moving a setting leaves every other's values, and the patch goldens, as they were.
  - The harness links a Rack context with an engine, which a ParamQuantity's `setValue` goes through, and an event state, which deleting a menu needs.
