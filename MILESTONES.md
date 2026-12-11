# FUNmodules Milestones

Planned work, release by release, with each milestone's scope, acceptance criteria, and evidence. Its format and upkeep rules are in the tracker skill.

## v2.3.0 — Expressive Voices 2: Electric Boogaloo

PolyQuanta's new 8-channel panel, with each channel's settings on its own knobs, CV for every knob through its MOD inputs, a trigger on each note change, and its randomize section removed.

### M3c1 - Remove the Global Settings

- **Status**: ⏳ Planned
- **Goal**: PolyQuanta has no global settings over its channels' own: the global quantize strength, the attenuverter, slew add, the global offset and the Range stage with its offset go, with their params, switches, menus and patch keys, and so do the module menu's items for every channel at once.
- **Design**: **Global strip**, **Quantize strength**, **Offsets in steps**, **Raw voices at 0%**, **Batch menus** and **Module menu order** in `docs/design.md`.

#### Decisions

- It starts with a read-only report on the per-sample path, the latch and the patch JSON it changes, as `CLAUDE.md`'s risky areas ask, before any change.
- The global rise and fall shapes stay until Channel Knobs replaces them with each channel's curves.

#### Open questions

- Whether the soft clip, which acts in the Range stage's Clip mode and at the output, stays at the output alone.

#### Scope

- Remove the global quantize strength, `QuantizerSettings::strength`, with the Quantization section's Quantize strength slider and the engine's multiply, so each channel's strength alone blends its note, as **Quantize strength** says.
- Remove the Global slew and Global offset knobs, `GLOBAL_SLEW_PARAM` and `GLOBAL_OFFSET_PARAM`, their mode switches, `GLOBAL_SLEW_MODE_PARAM` and `GLOBAL_OFFSET_MODE_PARAM`, `DualBank`, `syncDualKnob`, `GlobalSlewDualQuantity`, `GlobalOffsetDualQuantity` and `GlobalKnobSettings` with its four always-on settings, so the attenuverter, slew add, the global offset and the Range offset go.
- Remove the Range stage: its clip or scale and its window in the engine and the latch, `rangeOffsetVolts`, and the Output section's Range (Vpp) and Range mode menus.
- `keepOffsetShares` keeps only the channels' offsets, as **Offsets in steps** says.
- Remove their patch keys: `quantStrength`, `globalSlewMode`, `globalSlewBank0`, `globalSlewBank1`, `globalOffsetMode`, `globalOffsetBank0`, `globalOffsetBank1`, `attenuverterAlwaysOn`, `slewAddAlwaysOn`, `globalOffsetAlwaysOn`, `rangeOffsetAlwaysOn`, `clipVppIndex` and `rangeMode`.
- Remove the module menu's items for every channel at once, "Set all slews to 0", "Batch: Slew processing", "Set all offsets to 0" and the reset of every shift, "Reset all oct shifts" or "Reset all period shifts", with `appendChannelBatchMenu`, `appendChannelBatchItems` and their checks, since each knob's own "Apply to ▸" replaces them, as **Batch menus** says.
- The module menu lists Quantization first, then Output, then Panel, as **Module menu order** says, with the Controls section's Randomize submenu before Panel until Remove Randomize removes it.
- Group `ParamId` as **The panel's sections** says.
- Re-record the goldens, each changed line traced to a removed stage.
- Run the benchmark and update `docs/performance.md`.
- Update `README.md`, `docs/architecture.md`, `docs/dev-setup.md`'s `module-check` bullets on the Range offset, the global offsets, the global strength, the knobs' modes and the switches a load sets, `tests/README.md`'s output-golden scenarios, `src/PolyQuanta.cpp`'s header comment, and `CHANGELOG.md`'s `[Unreleased]`.

#### Traps

- Each dual knob holds two values in a `DualBank`, and with every always-on item on, the default, all four values play whatever the switch says (read in `src/core/QuantaEngine.cpp`).
- The global strength is `QuantizerSettings::strength`, which the engine multiplies each channel's by, and at 0% it releases every channel's latch (read in `src/core/QuantaEngine.cpp`).
- The latch keeps the Range stage's window, `clipLimit` and `rangeOffset`, for Every note and Pre's Up and Down (read in `src/core/QuantLatch.hpp`).
- `softClip` acts in the Range stage's Clip mode and at the output (read in `src/core/QuantaEngine.cpp`).
- The output goldens include the Range stage and its offset and the Global knobs' modes and banks (read in `tests/README.md`), so those scenarios go and the rest are re-recorded.
- `module-check` drives the Range offset, the global offsets across a tuning change and the global strength's latch release (`checkRangeOffset`, `checkGlobalOffsetsAcrossTuningChange` and `checkGlobalStrengthReseeds`), and the Global knobs' displays, typing and fields, which go.
- `module-check` drives the items for every channel at once in `checkBatchMenus` and `checkOnOffBatch`, and the shifts' reset in `checkPeriodShift` and `checkShiftWordsFollowUndo` (read in `tests/harness/module_check.cpp`), so those checks go or lose their reset's part.
- Comments in `src/core`, `src/PolyQuanta.cpp` and `module_check` cite **Range in volts**, which `docs/design.md` no longer has; they go with the Range stage.
- Rack saves params apart from `dataToJson`, while the patch goldens hold only what `dataToJson` writes (read in `tests/harness/patch_saves.hpp`).

#### Acceptance

- Each channel plays from its own settings alone, with no global strength, attenuverter, slew add, offset or Range stage: the output goldens, re-recorded, and `golden-check`.
- The removed keys are gone from a new module's patch and a loaded one's: `module-check` and the patch goldens.
- The module menu has no Quantize strength, Range (Vpp) or Range mode item and no items for every channel at once, and lists Quantization first, then Output, then Panel: `module-check`.
- The benchmark, with old and new builds run alternately, has its figures in `docs/performance.md`.
- `make quick` and `make core_tests` pass.
- Spot check: the developer plays a patch through PolyQuanta and hears each channel as its block sets it.

#### Not included

- The global rise and fall shapes, which is Channel Knobs.

### M3c2 - Remove Randomize

- **Status**: ⏳ Planned
- **Goal**: PolyQuanta has no randomizing of its own: PUSH ME, TRIG, Amount, Chance, the timer and clock sync with Auto and Sync, the Amount and Chance CV inputs and each knob's Randomize section go, with their params, inputs, menus and patch keys.
- **Design**: **No randomizing on PolyQuanta**, **Channel menu sections**, **Copy a channel**, **Rise and fall per channel** and **Module menu order** in `docs/design.md`.

#### Decisions

- It starts with a read-only report on the patch JSON it changes, as `CLAUDE.md`'s risky areas ask, before any change.
- It comes before Eight Channels and Channel Knobs, so neither carries Randomize sections to 8 channels or to the new knobs.

#### Open questions

- What Rack's own Randomize does on PolyQuanta afterwards, as **Rack's Randomize on PolyQuanta** in `docs/design.md` asks.
- Whether the core randomizer, `src/core/Randomizer.*`, stays for PolyQuantaXL's **Randomized routing** and the randomizer module, or goes now and comes back when they're built.

#### Scope

- Remove PUSH ME, the Time knob, Amount, Auto and Sync, `RND_PARAM`, `RND_TIME_PARAM`, `RND_AMT_PARAM`, `RND_AUTO_PARAM` and `RND_SYNC_PARAM`, the TRIG, Amount CV and Chance CV inputs, `RND_TRIG_INPUT`, `AMOUNT_CV_INPUT` and `CHANCE_CV_INPUT`, and the quantize-button placeholders, `QZ1_PARAM` to `QZ16_PARAM`, and group `ParamId` and `InputId` as **The panel's sections** says.
- Remove the timer, the clock measurement, its ratios and their scheduler from `process()`, with `rndBtnTrig`, `rndGateTrig`, `hi::dsp::rndtime` in `src/core/KnobMaps.hpp` with its core tests, `RandomTimeQuantity` and `RandomizeTiming`. Clocks and Gates brings the measurement and ratios back from git history for PolyFlux.
- Remove each knob's Randomize section, the module menu's Randomize submenu and `src/core/ui/RandomizeMenus.*`, so "Apply all settings to ▸" copies none, as **Copy a channel** says. The Controls section goes with its last item, leaving Quantization, Output and Panel, as **Module menu order** says.
- Remove every patch key starting `rnd`, from `rndAutoEnabled` to the knobs' `rndSlew`, `rndOffset` and `rndShape` sections, which `tests/harness/patch_keys.hpp` lists.
- `onRandomize` does what its open question settles.
- The core randomizer stays or goes as its open question settles. If it goes, the plans of Randomized Routing and Chance on Every Pulse, which draw from it, say what they build.
- Fixes **TRIG stops firing when its low sits above 0 V** in `ISSUES.md` by removing TRIG.
- Re-record the patch goldens, each changed line a removed key.
- Run the benchmark and update `docs/performance.md`.
- Update `README.md`, `docs/architecture.md`, `docs/dev-setup.md`'s `module-check` bullets, `tests/README.md`, `src/core/ui/README.md`, `src/PolyQuanta.cpp`'s header comment, and `CHANGELOG.md`'s `[Unreleased]`.

#### Traps

- Rack's default `Module::onRandomize` randomizes every param (read in the Rack SDK's `include/engine/Module.hpp`), and PolyQuanta's moves only the knobs in `randomizedKnobs` (read in `src/PolyQuanta.cpp`).
- `process()` reads PUSH ME and TRIG through `rndBtnTrig` and `rndGateTrig`, and the timer's settings through `settings.randomizeTiming` (read in `src/PolyQuanta.cpp`).
- The randomizer's settings are core code: `KnobRandomize` and `KnobRandomizeSettings` in `src/core/Randomizer.hpp`, `RandomizeTiming` in `src/core/QuantaSettings.hpp`, and their JSON in `src/core/SettingsJson.cpp` (read).
- `tests/RandomizerTests.cpp`, `module_check`'s randomize checks and the patch goldens cover the randomizer and its keys (read), so they go with it, or stay with the core randomizer.
- Comments, tests and docs cite the Randomize entries in `docs/design.md`, which describe a randomize section in general rather than PolyQuanta's, so the citations go with the code they describe.
- Rack saves params apart from `dataToJson`, while the patch goldens hold only what `dataToJson` writes (read in `tests/harness/patch_saves.hpp`).

#### Acceptance

- The module has no randomize params, inputs or menus, and no Controls section, and Rack's Randomize does what its open question settles: `module-check`.
- The removed keys are gone from a new module's patch and a loaded one's: `module-check` and the patch goldens.
- The module plays as before: `golden-check`, its output goldens unchanged.
- The benchmark, with old and new builds run alternately, has its figures in `docs/performance.md`.
- `make quick` and `make core_tests` pass.
- Spot check: the developer plays a patch through PolyQuanta and finds no randomize items in its menus.

#### Not included

- The randomizer module, whose design pass comes once the developer has played the new PolyQuanta, as **Randomizer module's form** in `docs/design.md` asks.

### M3d1 - Eight Channels

- **Status**: ⏳ Planned
- **Goal**: PolyQuanta plays up to 8 channels, each from its own IN and to its own OUT, or through POLY IN and POLY OUT, and its knobs, menus and patches hold 8.
- **Design**: **Eight channels** and **Batch menus** in `docs/design.md`.

#### Open questions

- What the Channels menu's Auto counts with IN 1–8 and POLY IN, as **Auto with per-channel inputs** in `docs/design.md` asks.
- What IN 1–8 do with a poly cable, as **Poly cables in IN 1–8** in `docs/design.md` asks.
- What a channel plays when POLY IN has fewer voices than the channels playing, as **POLY IN with fewer voices** in `docs/design.md` asks.

#### Scope

- The core keeps `kChannelCount` at 16 as the most channels a module can have, so PolyQuantaXL can still have 16, and the engine takes the module's own channel count, 8 for PolyQuanta:
  - a POLY IN cable of 9 to 16 channels plays its first 8;
  - POLY OUT carries at most 8;
  - a channel count forced from the menu is at most 8.
- The Channels menu offers "Auto (match input)" and 1–8, Auto counting as its open question settles.
- IN 1–8 and OUT 1–8 play, as **Eight channels** says:
  - a channel plays its own IN when one is plugged in, otherwise POLY IN's matching voice, a mono cable there feeding every channel as today's input does, and otherwise, with channel spreading on, the nearest plugged IN above it;
  - OUT n carries channel n, and POLY OUT every channel playing, as today's output does.
- "Channel spreading" in the Channels submenu, off by default and saved with the patch, a stay-open item that's one undo step.
- Every menu that counts channels takes the module's count: each "Apply to ▸" lists "Ch. 1" to "Ch. 8".
- Remove channels 9–16's slew and offset params and their lights, and group `ParamId` as **The panel's sections** says.
- Patches save and load 8 channels' settings, through `SettingsJson` taking the module's count.
- Run the benchmark with 8 channels, from POLY IN's cable and from 8 mono inputs, and update `docs/performance.md`.
- Update `README.md`, `docs/architecture.md`, `src/core/ui/README.md`'s "Ch. 1" to "Ch. 16", `src/PolyQuanta.cpp`'s header comment, and `CHANGELOG.md`'s `[Unreleased]`.

#### Traps

- `kChannelCount` appears on 67 lines in `src/` (measured): it sizes every per-channel array of the engine, settings and randomizer, and bounds the engine's width through `poly::processWidth(inConn, inCh, kChannelCount)` and `clamp(out.forcedChannels, 1, kChannelCount)` (read in `src/core/QuantaEngine.cpp`).
- The channel menus take a `count` (read in `src/core/ui/ChannelMenus.hpp`).
- `channelsToJson` and `channelsFromJson` loop over `kChannelCount` (read in `src/core/SettingsJson.cpp`).
- The patch goldens hold every key a new module and each `module_check` save write, and `tests/harness/patch_keys.hpp` lists the keys, so both change.
- The output goldens include forced channels, a narrower input and a channel coming back (read in `tests/README.md`), which change past channel 8.
- `docs/performance.md`'s figures are for 16 channels, and `CLAUDE.md` describes it so; the advisor changes `CLAUDE.md`.
- Rack's cables carry up to 16 channels (https://vcvrack.com/manual/Polyphony).
- VCV 8vert's inputs follow the input above them, and its top input is normalled to 10 V (https://vcvrack.com/Fundamental#8vert); with spreading on, a PolyQuanta channel with no plugged IN above it and no POLY IN reads 0 V instead, as today's unpatched input does.
- The engine takes one input's connection and channel count, and a module with several inputs passes their merged connection and count (read in `docs/architecture.md`), so the normalling sits in the module's `process()` or a core helper before the engine.
- New Panel Layout registers IN 1–8 as `CH_INPUT` and OUT 1–8 as `CH_OUTPUT`, after the ids the module had, which POLY IN, `IN_INPUT`, and POLY OUT, `OUT_OUTPUT`, keep (read in `src/PolyQuanta.cpp`).

#### Acceptance

- A 16-channel cable at POLY IN plays its first 8 channels and POLY OUT carries 8, and a forced count of 1 to 8 holds: the output goldens, re-recorded, and `golden-check`.
- A channel plays its own IN over POLY IN's voice, POLY IN's voice with its IN unplugged, and with spreading on the nearest plugged IN above it, so IN 1 alone feeds every channel and IN 1 with IN 5 feeds channels 1–4 and 5–8; with spreading off, IN 1 alone plays only channel 1; and OUT n carries channel n: the output goldens and `module-check`.
- Channel spreading is off in a new module and comes back from a patch, and each change is one undo step: `module-check` and the patch goldens.
- The Channels menu offers Auto and 1–8, and every "Apply to ▸" lists the other 7 channels: `module-check`.
- Patches restore 8 channels' settings: `module-check` and the patch goldens.
- The benchmark, with old and new builds run alternately, has its 8-channel figures in `docs/performance.md`.
- `make quick` and `make core_tests` pass.
- Spot check: the developer patches 4 to 7 voices into IN 1–7 and out of OUT 1–7, and plays them as before.

### M3d2 - Channel Names

- **Status**: ⏳ Planned
- **Goal**: Each PolyQuanta channel's name, typed into its block's name box, is saved with the patch and names its IN and OUT jacks, so each cable's tooltip says which voice it carries, and a right click on the name box offers "Copy settings to ▸".
- **Design**: **Channel names**, **Copy a channel**, **Channel menu sections** and **Menu changes undo** in `docs/design.md`.

#### Open questions

- Whether renaming a channel is one undo step, as a menu change is (**Menu changes undo**).
- What an emptied name box shows and names its jacks: such as its channel's default name.
- What a jack's name shows while its channel keeps its default name, so IN 1 doesn't read "CHANNEL 01 input": such as its own label, "IN 1", until the channel is renamed.

#### Scope

- Each channel's name as module state, "CHANNEL 01" to "CHANNEL 08" by default, with its patch key, which the name boxes read and write in place of the widget's names.
- Each channel's IN and OUT jacks named after it, as its name changes and when a patch loads, so their tooltips read such as "BASS input".
- The name box's right-click menu gains "Copy settings to ▸" after its text items, Cut, Copy and Paste, which copies every setting the channel has, as **Copy a channel** says, and "Apply all settings to ▸" leaves the STEP knob's menu, as **Channel menu sections** says. `module-check` drives the new item.
- Update `README.md`, `docs/architecture.md`, `docs/dev-setup.md`'s `module-check` bullets, and `CHANGELOG.md`'s `[Unreleased]`.

#### Traps

- Rack's tooltip for a jack is its `PortInfo::getFullName`, its name with " input" or " output" added, and `PortInfo::name` asks for no "input" or "output" in it (read in the Rack SDK's `include/engine/PortInfo.hpp`).
- New Panel Layout's name boxes are `ui::TextField`s whose text the widget keeps, never saved, whose `onChange` takes back a change that `nameFits` says passes 10 characters (read in `src/PolyQuanta.cpp`).
- A right click on a `ui::TextField` opens its menu of Cut, Copy and Paste through `createContextMenu`, which isn't virtual (read in the Rack SDK's `include/ui/TextField.hpp`), so the name box opens its own menu from `onButton`, with those items and "Copy settings to ▸".
- A pasted line break goes into a name, since Rack's `TextField::insertText` strips only "\r" (read in the Rack SDK's `include/ui/TextField.hpp`), so a saved name, and the jacks' names from it, can hold one.
- `module_check`'s `checkJackLabels` checks that each strip jack's port name is its panel label (read in `tests/harness/module_check.cpp`), which a renamed channel's jacks change, so it checks a renamed channel's jacks against the name instead.
- Names are written on the UI thread and `process()` never reads them (inferred), so they need no hand-off to the audio thread.
- The patch goldens hold every key a new module and each `module_check` save write, and `tests/harness/patch_keys.hpp` lists the keys, so both change.

#### Acceptance

- A new module's names read "CHANNEL 01" to "CHANNEL 08", a typed name comes back from a patch, and its key is in the patch goldens: `module-check` and the patch goldens.
- Each channel's IN and OUT jacks are named after it, after a rename and after a load: `module-check`.
- The name box's "Copy settings to ▸" copies every setting of its channel to exactly the channels picked as one undo step, and the STEP knob's menu has no "Apply all settings to ▸": `module-check`.
- `make quick`, `make core_tests` and `make -C tests/harness golden-check` pass.
- Spot check: the developer names channel 1 "BASS", hovers IN 1 and OUT 1, then saves and reopens the patch.

### M3e1 - Change Triggers

- **Status**: ⏳ Planned
- **Goal**: CHANGE 1–8 each send a trigger when their channel's note changes, and CHANGES sends all 8 on one poly cable.
- **Depends on**: Eight Channels, whose 8 channels the outputs follow.
- **Design**: **Change triggers**, **Glissando and portamento**, **Strum delays the start** and **Vibrato** in `docs/design.md`.

#### Decisions

- The pulses are a core piece, without Rack, holding each channel's pulse as Rack's `dsp::PulseGenerator` does, so PolyQuantaXL's trigger out and PolyFlux's GATE reuse it.
- The engine reports each channel's note change through its per-call struct at the sample its output starts moving, after any strum delay, the sample its vibrato restarts.
- Each note a Slew → Quantize glide steps through fires a trigger, as **Change triggers** says.

#### Scope

- The core's pulses and the engine's report of each channel's note changes.
- CHANGE 1–8 and CHANGES written in `process()`, CHANGES with 8 channels, and their descriptions no longer saying they do nothing.
- Add a scenario with notes changing on every channel to the benchmark, and update `docs/performance.md`.
- Update `README.md`, `docs/architecture.md` and `CHANGELOG.md`'s `[Unreleased]`.

#### Traps

- Rack's voltage standards give a trigger's level and length (https://vcvrack.com/manual/VoltageStandards).
- Rack's `dsp::PulseGenerator` holds one float of state, the pulse's time left (read in the Rack SDK's `include/dsp/digital.hpp`), and core code can't include Rack.
- Strum delays a channel's output after its input changes note, as **Strum on note changes** says, so the note change and the output's move apart while a strum delay runs.
- The core's `Vibrato` restarts a channel when the note it's given changes (read in `src/core/Vibrato.hpp`), so the engine already finds the sample a trigger fires at (inferred).
- A channel at 0% strength skips the latch, as **Raw voices at 0%** says, so it has no note to change (inferred).

#### Acceptance

- A note change gives one trigger on its channel, 10 V for 1 ms, when its output starts moving, after any strum delay, each note of a Slew → Quantize glide gives one, and a held note none: core tests of the engine's report and the pulses.
- CHANGE 1–8 and CHANGES carry each channel's triggers: `module-check`.
- The goldens stay unchanged: `golden-check`.
- The benchmark, with old and new builds run alternately, has its figures in `docs/performance.md`.
- `make quick` and `make core_tests` pass.
- Spot check: CHANGE 1 into an envelope plays on each new note of channel 1.

### M3e2 - Channel Knobs

- **Status**: ⏳ Planned
- **Goal**: Each channel's Octave, Strength, Detune and vibrato Rate, Depth and Delay knobs set what its offset knob's menu set before, those items leave the menu, its own rise and fall times and curves replace its slew knob and the global shapes, and its STEP knob spans ±1 period.
- **Depends on**: Eight Channels, whose 8 channels the knobs belong to.
- **Design**: **Quantize strength**, **Detune**, **Vibrato**, **Period shift**, **Offsets in steps**, **Rise and fall per channel**, **Shape curves**, **Batch menus**, **Channel menu sections** and **Copy a channel** in `docs/design.md`.

#### Open questions

- Which knob's menu holds a channel's slew on or off, Every note and Constant time, which its slew knob's menu holds today, and whether the slew's on or off is needed at all, as **The slew's on or off and its options' menu** in `docs/design.md` asks.
- Whether Constant time off makes both the rise and the fall time per octave, as it does the slew knob's today, as **Constant time off with a rise and a fall** in `docs/design.md` asks.

#### Scope

- Each channel's knobs, read into the engine's per-call struct each sample:
  - Strength, 0–100%, with a default of 100%;
  - Detune, ±100¢, with a default of 0;
  - Rate, 0–20 Hz, with a default of 0, reading "Off" at 0;
  - Depth, 0–100¢, with a default of 20¢;
  - Delay, 0–2 s, with a default of 0.
- The OCTAVE knob, -5 to +5 periods with a default of 0, sets the channel's shift, whose items leave the offset knob's menu, as **Period shift** says.
- The STEP knob spans ±1 period in every tuning, counted in periods as OCTAVE is, and plays the nearest whole step, as **Offsets in steps** says, in place of its ±10 V.
- Each channel's rise time and curve and fall time and curve, the slew row's knobs, set its slew, as **Rise and fall per channel** and **Shape curves** say, in place of its slew knob, `SL_PARAM`, and the global `RISE_SHAPE_PARAM` and `FALL_SHAPE_PARAM`, so the interim mapping that puts the slew knob at the rise TIME place ends, and the knob there is named "Ch 1 slew rise time" to "Ch 8 slew rise time".
- Each slew row knob's menu has "Apply to ▸", as the other new knobs' do, with no Randomize section, as **No randomizing on PolyQuanta** says.
- Remove `ChannelSettings`' quantize strength, detune, vibrato and period shift, with their keys, from `quantStrength1`, `detuneCents1` and `periodShift1` to the vibrato's `vibratoOn`, `vibratoRateHz`, `vibratoDepthCents` and `vibratoDelaySec`, since Rack saves the params.
- "Vibrato On" goes: a Rate of 0 Hz is off, and raising it from 0 restarts the vibrato, as turning it on did (**Vibrato**).
- The offset knob's menu loses its Quantization, Detune and Vibrato sections, as **Channel menu sections** says.
- Each of the 11 knobs it wires, STEP, OCTAVE, STRENGTH, DETUNE, the slew row's four and the vibrato's RATE, DEPTH and DELAY, has its own "Apply to ▸" in its menu, which gives that knob's value alone to the chosen channels as one undo step, as **Batch menus** and **Vibrato** say; Vibrato Shapes gives the block's other 5 theirs.
- The name box's "Copy settings to ▸" copies the new knobs too, through the module's callback, so they move on the panel.
- Remove `CentsMenuQuantity`, which only the Detune and Depth sliders use.
- Update `README.md`, `docs/architecture.md`, `docs/dev-setup.md`'s `module-check` bullets on the vibrato's items and turning it on, each channel's quantize strength, its shift, its slew and "Copy settings to ▸", `src/core/ui/README.md`'s `CentsMenuQuantity` and its "Vibrato On" and "Apply detune to" step names, and `CHANGELOG.md`'s `[Unreleased]`.

#### Traps

- The engine reads strength, detune and vibrato from `settings.channels`, and the knobs through its per-call struct (read in `src/core/QuantaEngine.hpp`).
- The vibrato restarts when it's turned on, through `vibratoWasOn` (read in `src/core/QuantaEngine.hpp`), which becomes the Rate rising from 0.
- The engine reads each channel's strength without limiting it, so the knob's range is what keeps it within 0–1.
- `copyChannelSettings` copies the whole `ChannelSettings`, and the module's callback copies the offset and slew knobs (read in `src/core/QuantaSettings.hpp` and `src/PolyQuanta.cpp`).
- A quantity that shows "Off" at 0 still has to read a typed "0" as 0, as **Knobs take plain numbers** says.
- The output goldens set detune, strength and vibrato through the settings (inferred), so those scenarios set the knobs instead.
- Rack saves params apart from `dataToJson`, while the patch goldens hold only what `dataToJson` writes (read in `tests/harness/patch_saves.hpp`), so they don't record the knobs' defaults.
- `CentsMenuQuantity` is used only by the Detune and Depth sliders (read in `src/core/ui/ChannelMenus.cpp`).
- New Panel Layout registered the OCTAVE knob, `CH_OCTAVE_PARAM`, with `PeriodShiftQuantity`, whose label and unit follow the tuning's period, and the slew row's rise curve, fall time and fall curve, `CH_RISE_SHAPE_PARAM`, `CH_FALL_TIME_PARAM` and `CH_FALL_SHAPE_PARAM`, while the rise time's place holds `SL_PARAM` (read in `src/PolyQuanta.cpp`).
- The engine takes one rise shape and one fall shape for every channel through its per-call struct, `riseShape` and `fallShape`, and caches each one's curve (read in `src/core/QuantaEngine.hpp`).
- STEP is registered as ±10 V and plays `offsetSteps`, round(volts × steps per octave), so its ±10 V is ±10 octaves in every tuning, which is ±10 periods only when the period is an octave (read in `src/PolyQuanta.cpp` and `src/core/TuningTable.hpp`).
- `keepOffsetShares` rescales each STEP knob's volts at a tuning change that moves the period (read in `src/PolyQuanta.cpp`), while a knob in periods already holds its share of the period, so only its nearest step changes (inferred).

#### Acceptance

- Each knob sets only its own channel's value: the output goldens, re-recorded, and `golden-check`.
- A Rate of 0 is off, and raising it restarts the vibrato: core tests and the output goldens.
- Each of the 11 knobs' "Apply to ▸" gives only its own value to exactly its set as one undo step, and the name box's "Copy settings to ▸" copies the knobs: `module-check`.
- The OCTAVE knob shifts only its channel by whole periods, and each channel's rise and fall times and curves shape only its own glides: the output goldens and the slew goldens, re-recorded.
- STEP spans ±1 period, ±12 steps in 12-EDO and ±13 in Bohlen-Pierce, playing the nearest whole step: `module-check` and the output goldens.
- Each knob reads its label, number and unit, and the Rate reads "Off" at 0 and takes a typed 0, as **Knobs read like Rack's** and **Knobs take plain numbers** say: `module-check`.
- The knobs come back from a patch, a new module's knobs start at their defaults, and the removed keys are gone: `module-check` and the patch goldens.
- The benchmark, with old and new builds run alternately, has its figures in `docs/performance.md`.
- `make quick` and `make core_tests` pass.
- Spot check: the developer detunes two voices, gives them vibrato and an octave apart from their knobs, and sets each one's rise and fall.

### M3f - Vibrato Shapes

- **Status**: ⏳ Planned
- **Goal**: Each channel's vibrato OFFSET, SWELL, WAVE, WIDTH and DRIFT knobs shape its wobble, as **Vibrato** says.
- **Depends on**: Channel Knobs, which wires the vibrato's Rate, Depth and Delay knobs the shapes work with.
- **Design**: **Vibrato** in `docs/design.md`.

#### Decisions

- The shapes are in the core's `Vibrato`, read from the engine's per-call struct each sample as the Rate, Depth and Delay are.
- The waves, Sine, Triangle and Square with their Width, are built in the core's `Oscillator` (`src/core/Oscillator.hpp`), where LFOs builds on them for PolyFlux rather than building them again.
- The knobs keep the ranges and defaults New Panel Layout registered them with, and at those defaults, Offset 0, Swell 0, Wave Sine, Width 50% and Drift 0, the vibrato plays as before.
- Each of its 5 knobs' menus has "Apply to ▸", as the Rate's, Depth's and Delay's do, so with Channel Knobs' 11 every one of a block's 16 knobs has one (**Vibrato**, **Batch menus**).

#### Scope

- Offset, Swell, Wave, Width and Drift in the core's `Vibrato`, as **Vibrato** says, the waves and Width in its `Oscillator`, and each knob's "Apply to ▸".
- Update `README.md`, `docs/architecture.md`, `docs/dev-setup.md`'s `module-check` bullets and `CHANGELOG.md`'s `[Unreleased]`.

#### Traps

- The vibrato starts at full depth once its delay passes, and restarts its cycle at each note change (read in `src/core/Vibrato.hpp`), so the swell counts from the delay's end and starts over at each note change.
- The core's `Oscillator` keeps each channel's phase and reads its sine (read in `src/core/Vibrato.hpp`), so the other waves and Width read the same phase.
- Drift draws a length for each cycle on the audio thread, so its random source allocates nothing and takes no lock, as **Audio thread** in `CLAUDE.md` says.
- A cycle whose length changes keeps its phase continuous, or the pitch jumps at the cycle's start (inferred).

#### Acceptance

- The wobble grows from nothing to its full depth over the swell after the delay, Offset moves it below, around or above the note, each Wave and Width gives its shape, and Drift varies each cycle's length within its amount: core tests.
- At the defaults the vibrato plays as before: `golden-check` passes unchanged.
- Each new knob's "Apply to ▸" gives its value alone to the chosen channels as one undo step: `module-check`.
- The benchmark, with old and new builds run alternately, has its figures in `docs/performance.md`.
- `make quick` and `make core_tests` pass.
- Spot check: a held note's vibrato swells in, and a square WAVE trills.

### M3g1 - Mod Inputs

- **Status**: ⏳ Planned
- **Goal**: PolyQuanta's MOD 1–8 add CV to their channel's 16 knobs, poly channel k to knob k, MOD ALL adds to every channel's, and each knob's ring shows where CV moves it.
- **Depends on**: Channel Knobs and Vibrato Shapes, which wire the knobs the inputs move.
- **Design**: **MOD inputs**, **CV through the MOD inputs** and **Knob rings** in `docs/design.md`.

#### Decisions

- The CPU cost comes first: before the rest is built, a build that reads MOD 1–8 and MOD ALL and adds their values to every channel's 16 knob values each sample runs in the benchmark against main's, old and new alternately, and its figures go to the developer.
- MOD 1–8 and MOD ALL work as **MOD inputs** says, with no menus, depths or attenuverters.
- A cable moves only the knobs it has channels for, so a mono cable into MOD n moves only channel n's STEP, and into MOD ALL every channel's STEP, as **MOD inputs** says.
- The engine adds each channel's modulation to its knob values through its per-call struct every sample, and never writes the settings or the params.
- A modulated value stops at its knob's ends, and a modulated WAVE snaps as its knob does.
- Each ring's CV arc runs from its knob's setting to its modulated value, and "Sample CV arcs" leaves the Panel section.

#### Open questions

- Whether a modulated Rate that crosses 0 Hz restarts the vibrato, as raising the Rate knob from 0 does (**Vibrato**).

#### Scope

- The engine's modulation of each channel's 16 knob values, and `process()` reading MOD 1–8 and MOD ALL with `getVoltage(k)` for each knob k below the cable's `getChannels()`, so a knob past its count stays unmodulated.
- The rings' CV arcs from each knob's modulated value, and the Panel section without "Sample CV arcs".
- The ports' descriptions no longer saying they do nothing.
- Add a scenario with every MOD input patched to the benchmark, and update `docs/performance.md`.
- Update `README.md`, `docs/architecture.md`, `docs/dev-setup.md`'s `module-check` bullets, and `CHANGELOG.md`'s `[Unreleased]`.

#### Traps

- `Port::getPolyVoltage` gives a mono cable's voltage for every channel and 0 V for a channel a poly cable lacks, since `Port::setChannels` clears the channels above the count (read in the Rack SDK's `engine/Port.hpp`), as Rack's polyphony standard asks (https://vcvrack.com/manual/VoltageStandards), so it would move every knob from a mono cable.
- Every channel's 16 knob values, each with its limit, are 128 sums and limits a sample, so the cost is measured before the rest is built (inferred).
- Modulating a channel's rise and fall times bypasses the `KnobTime` cache, which runs `knobToSec`, a `powf`, only when a knob moves, so modulating all 8 channels adds up to 16 calls a sample (inferred).
- Menus write settings on the UI thread while `QuantaEngine::process` reads them, and the `TablePublisher` is the only hand-off that needs ordering, so modulation kept inside the engine adds none (inferred).
- A channel at 0% strength skips and releases its latch, and starts again from its input when raised, so a CV sweeping a channel's strength through 0% re-seeds its latch each time (inferred).
- Limiting a value with `hi::dsp::clamp` takes two calls to `fminf` and `fmaxf` under the plugin's flags, so an inline limit is cheaper, as `TODO.md`'s Engine line says.
- Rack's `Light` keeps its value as a plain float that the module writes and its widget reads each frame (read in the Rack SDK's `include/engine/Light.hpp`), so a knob's modulated value can reach its ring the same way.

#### Acceptance

- The engine adds each MOD input's channel k to knob k of its channel, and MOD ALL's to every channel's, 10 V a knob's full travel, stopping at its ends: core tests.
- A poly cable into MOD n moves channel n's knobs in the engine, a cable with fewer channels leaves the rest unmodulated, so a mono cable moves only STEP, and each ring's CV arc follows: `module-check`.
- Modulation leaves the saved settings and knob values at their base: `module-check`.
- The goldens stay unchanged with nothing patched into the MOD inputs: `golden-check`.
- The benchmark, run first for the cost and again with every MOD input patched, old and new builds alternately, has its figures in `docs/performance.md`.
- `make quick` and `make core_tests` pass.
- Spot check: a poly LFO into MOD 1 moves channel 1's knobs' orange arcs and its sound.

### M3g2 - Presets

- **Status**: ⏳ Planned
- **Goal**: PolyQuanta saves and recalls whole-module presets of its own from the global strip's PRESET box, the user's and some shipped with it, and each strip box's ◀ and ▶ step through its choices.
- **Depends on**: Remove the Global Settings, Remove Randomize, Eight Channels, Channel Names, Channel Knobs and Vibrato Shapes, which settle the settings and knobs a preset holds.
- **Design**: **Presets of its own** and **Global strip** in `docs/design.md`.

#### Decisions

- It starts with a design pass with the developer that settles **Presets** in `docs/design.md`, before any code.

#### Open questions

- Where the user's presets are stored, what a preset holds, how the shipped presets are grouped, and what each box's arrows step through, as **Presets** in `docs/design.md` asks.

#### Scope

- The PRESET box's menu of the user's and the shipped presets, saving the module as a preset and recalling one, as the design pass settles, with the box showing the preset picked.
- The ◀ and ▶ arrows on all four boxes, each a widget stepping through its box's choices.
- The shipped presets.
- Update `README.md`, `docs/architecture.md`, `docs/dev-setup.md`'s `module-check` bullets, `src/core/ui/README.md` if the presets' items are shared, and `CHANGELOG.md`'s `[Unreleased]`.

#### Traps

- The arrows are table items that `LayoutDrawing` draws, with no widget, so a click on one reaches the module widget (read in `src/PolyQuanta.cpp`).
- Sessions never read or write Rack's user folder, `~/.local/share/Rack2`, as `CLAUDE.md` says, so the module harness saves and reads presets in a test temp folder.
- The PRESET box is a `hi::ui::layout::MenuBox` whose value reads "SELECT PRESET" and whose click opens nothing (read in `src/PolyQuanta.cpp`).
- Each milestone that retires params shifts the ids after them, as **The panel's sections** says, so the shipped presets are made once the ids are final, after the milestones this depends on, or a preset recalls its knobs into the wrong params (inferred).

#### Acceptance

- A preset saved from the module recalls what the design pass says it holds, as one undo step: `module-check`.
- The shipped presets load and play: `module-check`.
- Each box's arrows step through its choices as the design pass settles: `module-check`.
- `make quick` and `make core_tests` pass.
- Spot check: the developer saves a preset, changes the module, and recalls it from the PRESET box.

### M3h - New Panel Art

- **Status**: ⏳ Planned
- **Goal**: PolyQuanta's finished panel gets its final look pass: each module's theme saved with the patch, the README's panel image, and the polish the developer asks for once every control works.
- **Depends on**: Mod Inputs and Presets, which make the last changes to what the panel shows: the rings' CV arcs, the PRESET box and the strip's arrows.
- **Design**: **Title between the screws**, **Panel theme**, **Global strip**, **Labels drawn by the module**, **The panel's sections** and **Channels grouped on the panel** in `docs/design.md`, and the layout approved in New Panel Layout.

#### Decisions

- Each module's theme, Dark, Orange or Auto, becomes a menu setting the patch saves, with its undo step, as **Panel theme** and **Menu changes undo** say, and both backgrounds' SVGs stay. That changes patch JSON, so the work starts with the read-only report `CLAUDE.md`'s For the advisor asks for there.

#### Scope

- The look changes the developer asks for after living with the panel, such as label sizes, colours, spacing or the title, in the layout table's constants.
- The Panel section's "Theme ▸" saved with the patch, in place of the widget's own choice: a pick is one undo step, and a patch loads in the theme it was saved with.
- Replace `res/images/PolyQuanta.png`, the README's panel image, with an image of the new panel.
- Add any look change users would notice to `CHANGELOG.md`'s `[Unreleased]` entry for the new panel.

#### Traps

- Rack draws only an SVG's paths, shapes and gradients, never its `<text>` or `<image>` elements (read in the Rack SDK's `dep/include/nanosvg.h`), so any lettering added to the art is converted to paths, as Rack's panel guide asks (https://vcvrack.com/manual/Panel).
- Labels, sections, the title, the strip's boxes and its arrows are drawn by the module from the layout table, and the panel SVGs hold only a plain background (read in `src/PolyQuanta.cpp`).
- "Export layout SVG (user folder)", in dev builds only, writes the layout into Rack's user folder, which sessions never touch, so only the developer runs it.
- Until this milestone the theme is the widget's `PolyQuantaPanelChoices`, which a module has no access to (read in `src/PolyQuanta.cpp`), so saving it moves it into the module, where `dataToJson` and `dataFromJson` reach it, and the widget reads it from there, or Orange in the module browser, which has no module.

#### Acceptance

- A Theme pick is one undo step, and a saved patch loads in its theme: `module-check`.
- `make quick`, `make core_tests` and `module-check` pass.
- Spot check: in VCV Rack, the developer looks over the finished panel and approves its look.

#### Release checks

- Manual: in VCV Rack, PolyQuanta's new panel shows its title, the global strip's preset, tuning, root and scale boxes, each channel's block with its knobs, rings and labels, and IN 1–8, MOD 1–8, CHANGE 1–8 and OUT 1–8 with their poly jacks.

## v2.4.0 — PolyQuantaXL

PolyQuantaXL, a larger PolyQuanta with per-channel signal chains, assignable CV inputs, input-to-output mixing and scale morph.

### M4a - PolyQuantaXL Layout Module

- **Status**: ⏳ Planned
- **Goal**: PolyQuantaXL is registered in the plugin as a layout module, with its starting jacks, controls, lights and menus in place on a plain panel and doing nothing, for the developer to try in Rack.
- **Design**: **PolyQuantaXL**, **Channels grouped on the panel** and **Features shared through the core** in `docs/design.md`.

#### Decisions

- XL starts as a layout module, as `CLAUDE.md`'s override **Layout modules instead of sketches** says, and its feature milestones fill it in.
- The width, jacks, controls and menus planned for XL are starting points: each later milestone's plan is checked against the layout as the developer leaves it.
- XL's module file holds only its Rack wiring: its params and ports, its widget, and which core menus it shows. Its logic is the core's, as **Features shared through the core** says.
- XL's params, ports and lights are grouped by section, with no placeholders, since XL has no older patches to load.
- Nothing of XL's comes back to PolyQuanta in this release, so PolyQuanta's panel and menus stay as the releases before leave them.

#### Open questions

- Which jacks and controls Chord Progressions needs on XL's panel, as **Chord progressions** in `docs/design.md` asks, so the layout places them.
- How XL's layout differs from PolyQuanta's new panel, which has 8 channels in framed blocks with knobs for each channel's settings, a global strip, MOD 1–8 and MOD ALL, CHANGE 1–8 and no randomize section, and whether XL keeps one, as **PolyQuantaXL after PolyQuanta's new panel** in `docs/design.md` asks.

#### Slices

| Slice | Status | Delivers |
| --- | --- | --- |
| Second module | ⏳ Planned | XL registered, the harness linking two modules, and `template/` replaced by the SDK's `helper.py createmodule` |
| Layout | ⏳ Planned | XL's starting panel, jacks, controls, lights and menus, doing nothing, with the mixing models as a menu choice |

#### Second module slice

**Scope**

- `plugin.json` gains XL's entry with the slug `PolyQuantaXL`, its name, description and tags.
- `src/plugin.cpp` and `src/plugin.hpp` register `modelPolyQuantaXL`, from a new `src/PolyQuantaXL.cpp`.
- `tests/harness/Makefile` builds and links both module files into every harness program.
- `template/` is deleted, and `docs/dev-setup.md` gains an "Adding a module" section: `helper.py createmodule`, the registration in `src/plugin.cpp` and `src/plugin.hpp`, the harness, and `tests/Makefile`'s source list.
- `docs/architecture.md` describes two modules sharing the core.

**Traps**

- Registering `modelPolyQuantaXL` in `src/plugin.cpp` alone makes every harness program's link fail with `undefined reference to 'modelPolyQuantaXL'`, since each one `#include`s `src/PolyQuanta.cpp` and links `src/plugin.cpp`'s object (measured).
- Two module files with namespace-scope helpers of the same name and external linkage break the one-definition rule once the harness links both (inferred), so such helpers go in the core or are `static`.
- A module's slug never changes after its release, while its name may (https://vcvrack.com/manual/Manifest).
- The SDK's `helper.py createmodule` adds a module's `plugin.json` entry and its source file from a panel SVG's components layer (https://vcvrack.com/manual/PluginDevelopmentTutorial).
- `template/` is out of date: its README lists `plugin_template.cpp` and `.hpp`, which don't exist, its overview names Rack 2.6.4, and its 128 × 380 px panel, labelled 4 HP, is about 8.5 HP wide in Rack.
- `tests/Makefile` lists the core sources by hand, while the plugin's `Makefile` and CI's builds pick up `src/` by wildcard.
- `CLAUDE.md` names `template/` and its docs and calls PolyQuanta the plugin's one module; the advisor changes it, since the project's rule file is the advisor's.

**Acceptance**

- The plugin builds with both modules: `make quick`.
- Every harness program links with both modules registered, and PolyQuanta's goldens and module check still pass: `make -C tests/harness`, `golden-check` and `module-check`.
- The core tests pass: `make core_tests`.
- The docs stay within their limits: `pwsh ~/.claude/skills/tracker/scripts/check-docs.ps1`.

#### Layout slice

**Scope**

- A plain panel, starting at 36 HP, whose width the developer settles between 36 and 48 HP on it.
- Each channel's controls together, as **Channels grouped on the panel** says, with the jacks, controls and lights the open question on **PolyQuantaXL after PolyQuanta's new panel** settles.
- IN A and IN B, OUT 1–4, and a poly trigger out for each channel's note changes, as **PolyQuantaXL** says.
- Knobs for the morph position and the stickiness.
- XL's menus in place, ticking and showing their settings without effect: PolyQuanta's menus from the core, each channel's signal chain and strum items, the Channels submenu and the wider "Apply to ▸" sets of **Channel sets**, and each MOD input's targets and depths.
- A "Mixing model" menu choice that shows each model's controls in turn: channel groups, with IN B's level knob and an output split switch; a mix matrix, with a level knob for each input and output; and a per-channel routing table, in menus only.
- Each control's label drawn in code on the plain panel, as PolyQuanta's new panel was laid out, so the layout reads in Rack without hovering.
- A harness module check for XL.

**Traps**

- `res/PolyQuantaXL.svg` is a placeholder from September 2025: a 78 HP canvas with PolyQuanta's 12 HP-era art centred on it, a hidden components layer of 50 markers and no text (measured).
- Rack's panels are 128.5 mm tall and a multiple of 5.08 mm wide (https://vcvrack.com/manual/Panel).
- Rack draws no SVG `<text>`, so the labels are widgets, such as Rack's `ui::Label` (read in the Rack SDK's `include/ui/Label.hpp`), and the tooltips name each control from `configParam`, `configInput` and `configOutput`.
- One HP is 15 px at Rack's 100% zoom, where a module is 380 px tall (`RACK_GRID_WIDTH` and `RACK_GRID_HEIGHT` in the SDK's `app/common.hpp`), so 36 HP is 540 px and 48 HP is 720 px.
- 36 HP comes from about 10 mm between jacks: a 4 HP column holds 2 jacks across and about 9 rows (inferred).

**Acceptance**

- No control overlaps another or sits off the panel, in each mixing model: XL's module check.
- The plugin builds and XL's module check passes: `make quick` and `make -C tests/harness module-check`.
- Spot check: the developer installs the build, puts XL beside a patch, and tries its knobs, jacks and menus, and each mixing model from its menu.

#### Not included

- What XL's controls do, which is PolyQuantaXL on the Shared Engine.
- XL's panel art, which is PolyQuantaXL Panel Art.

### M4b - PolyQuantaXL on the Shared Engine

- **Status**: ⏳ Planned
- **Goal**: PolyQuantaXL plays as PolyQuanta does, through the core's settings, menus and engine, and its trigger out fires on each channel's note change.
- **Depends on**: PolyQuantaXL Layout Module, which registers XL and places its controls, and Change Triggers, whose core pulses and note-change report XL's trigger out reuses.
- **Design**: **PolyQuantaXL** and **Features shared through the core** in `docs/design.md`.

#### Open questions

- Whether XL's trigger out fires as PolyQuanta's CHANGES does (**Change triggers**).

#### Slices

| Slice | Status | Delivers |
| --- | --- | --- |
| Shared engine | ⏳ Planned | XL's IN A, OUT 1 and PolyQuanta's controls run the core's engine, settings, menus and patch JSON |
| Note-change triggers | ⏳ Planned | The poly trigger out fires on each channel's note change |

#### Shared engine slice

**Scope**

- XL's `process()` fills `hi::dsp::QuantaEngine`'s per-call struct from IN A and its PolyQuanta controls, and writes OUT 1 and its lights, as PolyQuanta's does.
- XL's settings, menus and patch JSON are the core's, so XL saves and loads every setting PolyQuanta does.
- IN B, OUT 2–4 and MOD 1–4 do nothing until their milestones.
- A harness program runs XL and PolyQuanta through the golden scenarios and compares XL's channels 1–8 with PolyQuanta's 8, and XL's module check saves and loads every setting.
- The benchmark runs XL too, and `docs/performance.md` gains its figures.
- `README.md` gains a PolyQuantaXL section, `docs/architecture.md` XL's signal path, `docs/dev-setup.md` XL's harness targets, and `CHANGELOG.md` an Added entry.

**Traps**

- The engine's per-sample function, `QuantaEngine::process`, is compiled once, in `src/core/QuantaEngine.cpp`, and both modules call it out of line, so XL and PolyQuanta can't differ by an ulp through inlining.
- PolyQuanta's channel knobs each reach the engine through its per-call struct, and Remove the Global Settings leaves it no global settings, so XL fills the struct from its own knobs the same way.
- PolyQuanta's latch goldens pin channel 0 and its slew goldens one channel, so only the comparison checks the other channels.
- The Scala import's file dialog, `importScalaFromDialog`, with its last folder and its warning, is in `src/PolyQuanta.cpp`, so XL calling its own copy would keep a last folder of its own, against **Imports start in the last folder**: it moves into `src/core/ui/`, with one last folder for the plugin.
- `CLAUDE.md` describes `docs/performance.md` and the harness for PolyQuanta alone; the advisor changes it.

**Acceptance**

- XL's channels 1–8 match PolyQuanta's exactly on every golden scenario, since both run the one out-of-line `QuantaEngine::process`: the harness comparison.
- XL restores every setting it saves: XL's module check.
- The plugin, the core tests and PolyQuanta's goldens pass: `make quick`, `make core_tests` and `golden-check`.
- XL's CPU use is measured: the benchmark, recorded in `docs/performance.md`.
- Spot check: the developer swaps XL in for PolyQuanta in a patch and hears the same voices.

#### Note-change triggers slice

**Scope**

- The trigger out sends a trigger on each channel for each note change the engine reports, through the core's pulses, both of which Change Triggers builds.

**Traps**

- Change Triggers reports the note changes and holds the pulses for every channel the core has, `kChannelCount`, 16, while PolyQuanta plays 8 (inferred).

**Acceptance**

- A channel's note change gives one trigger on that channel, and a held note none: XL's module check.
- Spot check: the trigger out into an envelope plays a note on each change.

### M4c1 - Per-Channel Signal Chains

- **Status**: ⏳ Planned
- **Goal**: Each of PolyQuantaXL's channels has its own signal chain and strum switch, and XL's "Apply to ▸" submenus also reach channels 1–8, 9–16 and ticked channels.
- **Depends on**: PolyQuantaXL on the Shared Engine, which XL's channels run on.
- **Design**: **Per-channel signal chains** and **Channel sets** in `docs/design.md`.

#### Open questions

- Whether a channel with strum off keeps its place in the strum's order, leaving a gap, or is left out so the others close up.

#### Scope

- Each channel's menu picks its signal chain, Slew → Quantize or Quantize → Slew, and turns its strum on or off, beside the slew switch every channel has.
- XL's "Apply to ▸" submenus, from the core's batch helper, offer 1–8, 9–16 and Ticked channels besides All, Odd, Even and each other channel, and a Channels submenu in XL's main menu ticks the channels, as **Channel sets** says. PolyQuanta's keep All, Odd, Even and each other channel.
- The engine branches per channel where it now branches once, and PolyQuanta passes its one chain to every channel.
- XL's patches save each channel's chain and strum switch, and the ticked channels.

#### Traps

- PolyQuanta's signal chain is module-wide, saved as `quantizerPos`.
- Each channel already has a slew switch, saved as `slewDisabledMask`.
- The core's batch helper applies a per-channel setting to All, Odd, Even or a chosen set, and its "Apply to ▸" submenu offers All, Odd, Even and each channel but the menu's own.
- Each `hi::ui::menu::ChannelSet` holds a mask fixed when its submenu is built, so a Ticked set's rows must read the ticked channels when clicked, or ticks changed while the menu stays open apply to the old channels.
- PolyQuanta's latch goldens pin channel 0 in 120 scenarios and its slew goldens one channel, so channels in different chains need goldens of their own.
- A branch per channel where there's one per sample now costs about nothing (inferred).
- `strum::assign` gives the channel at index `ch` of the `N` playing a delay of `spread × ch` going Up and `spread × (N − 1 − ch)` going Down.

#### Acceptance

- Each "Apply to ▸" set reaches exactly its channels, and the engine runs each channel in its own chain with its own strum switch: core tests.
- Channels in mixed chains play as recorded: new goldens, with `golden-check`.
- PolyQuanta's goldens stay byte-identical, and CPU use stays within run-to-run noise: `golden-check` and the benchmark.
- XL's menus set each channel's chain and strum switch and apply them to each set, and the settings and ticks are restored on load: XL's module check.
- Spot check: the developer gives a bass voice Slew → Quantize and the others Quantize → Slew, and hears each.

#### Not included

- A switch to take a channel out of the quantizer, since a channel at 0% strength plays its input, as **Raw voices at 0%** says.
- Offsets in volts or cents for a channel, since offsets move by steps, as **Offsets in steps** says.

### M4c2 - Assignable CV Inputs

- **Status**: ⏳ Planned
- **Goal**: PolyQuantaXL's MOD 1–4 each modulate the targets ticked in its menu by its own depth for each, per channel from a poly cable and on every channel from a mono one.
- **Depends on**: PolyQuantaXL on the Shared Engine, whose engine the MOD inputs modulate, and Mod Inputs, whose engine adds CV to each channel's knob values.
- **Design**: **Assignable CV inputs** in `docs/design.md`.

#### Decisions

- The modulation is a core piece, which PolyFlux's MOD inputs reuse: each input's targets and depths are settings with their JSON in the core, and the engine adds each channel's modulation to its targets' knob values through the per-call struct, as Mod Inputs does.
- A modulated value stays within its knob's range.

#### Open questions

- Each target's depth: its unit and range, such as steps per volt for the offset, or a share of the knob's travel per 10 V for every target, as PolyQuanta's MOD inputs use (**MOD inputs**).

#### Scope

- The core's modulation settings and their JSON, the engine's sum of each input's targets per channel, and XL's menus for each input, with its attenuverter and its light, on XL's 16 channels.
- XL's patches save each input's targets and depths.

#### Traps

- Modulating a channel's slew time bypasses the `KnobTime` cache, which runs `knobToSec`, a `powf`, only when a knob moves, so modulating all 16 channels adds 16 calls a sample: 16 times `docs/performance.md`'s `knobToSec` cost, well under 1% of the budget (inferred).
- Menus write settings on the UI thread while `QuantaEngine::process` reads them, and the `TablePublisher` is the only hand-off that needs ordering, so modulation kept inside the engine adds none (inferred).

#### Acceptance

- The engine adds each input's depth to each ticked target on each channel: core tests.
- A poly cable modulates each of XL's 16 channels by its own channel, and a mono cable every channel: XL's module check.
- Each change in a MOD input's menu is one undo step, named after its item: XL's module check.
- Modulation leaves the saved settings and knob values at their base, and targets and depths are restored on load: XL's module check.
- PolyQuanta's goldens stay byte-identical: `golden-check`.
- XL's CPU use with every MOD input patched is measured: the benchmark.
- Spot check: a poly LFO into MOD 1, ticked to slew time, gives each voice its own glide.

#### Not included

- The morph position as a target, which is Scale Morph.

### M4c3 - Mixing Inputs to Outputs

- **Status**: ⏳ Planned
- **Goal**: PolyQuantaXL mixes IN A and IN B into its channels and sends them to OUT 1–4, by the model the developer picks on the layout module.
- **Depends on**: PolyQuantaXL on the Shared Engine, which the inputs and outputs feed.

#### Open questions

- Which mixing model XL builds, after the developer tries each on the layout module, as **PolyQuantaXL's routing** in `docs/design.md` asks.

#### Scope

- The model picked, built as the core's channel maps: from each input's channels to the engine's, and from the engine's to each output's.
- The layout's other models and its "Mixing model" choice are removed.
- XL's patches save the routing settings.

#### Traps

- Rack's cables carry at most 16 channels (https://vcvrack.com/manual/Polyphony), so appending IN B's channels after IN A's drops any past the 16th.
- A mix matrix needs an engine for each output, so four outputs cost about four times `docs/performance.md`'s 16-channel time per sample, under 10% of the budget (inferred).

#### Acceptance

- Each routing setting maps the right channels: core tests of the channel maps.
- Routed outputs play as recorded: XL's routing goldens, with `golden-check`.
- The routing settings are restored on load: XL's module check.
- XL's CPU use is measured: the benchmark.
- Spot check: two sequences into IN A and IN B come out on the outputs as the model routes them.

### M4d1 - Scale Morph

- **Status**: ⏳ Planned
- **Goal**: PolyQuantaXL holds two scales and morphs between them one note at a time, by a morph position that a MOD input can drive.
- **Depends on**: PolyQuantaXL on the Shared Engine and Assignable CV Inputs, whose targets gain the morph position.
- **Design**: **Scale morph** in `docs/design.md`.

#### Open questions

- Whether PolyQuanta's scale edits keep latched notes too, since the latch is shared: a held note within the stickiness of a halfway point would stay instead of being picked again from the input.
- Whether Scale B has its own root, or both scales share one.
- How the Scale menu holds both scales, and what its header names while an in-between scale plays, beside **The picked preset names the scale**.

#### Scope

- A second scale, Scale B, with its presets and Degrees editor from the core's Scale menu, in the tuning Scale A plays.
- The morph position, from a Morph knob and any MOD input ticked to it, picks a step from Scale A to Scale B.
- The steps' tables are built on the UI thread whenever either scale or the tuning changes, and handed to the engine as one set, which it indexes by the morph position.
- The latch keeps its note through a step while the note stays in the scale, and Directional keeps its direction.
- `ScaleMask` gets the morph's order, `TuningTable` and `TablePublisher` the set of tables, and `QuantLatch` the rule for a scale change.
- XL's patches save Scale B.
- The Quantizer Modes report's section 5, in `artifacts/scratch/report-quantizer-modes/report.md`, is the starting point.

#### Traps

- Any table change resets every channel's latch and Directional's direction tracker, through the change detector, so each morph step would reset them.
- `process()` never builds a table: the tables are built on the UI thread.
- A 120-EDO tuning table holds 6,136 bytes (measured), so a 120-EDO morph set, at most one table per note plus one, takes about 725 KB when every note changes, and a 12-EDO set a few KB (inferred).
- At each step, each channel whose note left the scale picks a new one through `nearestAllowedNote`, 32–43 ns (measured); otherwise a morph costs about nothing per sample (inferred).

#### Acceptance

- The morph's order moves the smallest step first and adds a note before removing one, so every step is one note from the last and never empty, in EDO, non-octave and unequal tunings: core tests.
- The latch keeps a note that stays in the scale through a step and moves one that left to the nearest allowed note: core tests.
- PolyQuanta's goldens stay byte-identical, or change only as the settled scale-change rule says: `golden-check`.
- Scale B and the morph position are restored on load: XL's module check.
- A morph driven by a MOD input is measured: the benchmark.
- Spot check: C major as Scale A, C minor as Scale B, and a slow LFO into a MOD input ticked to the morph position drift between them one note at a time.

### M4d2 - Randomized Routing

- **Status**: ⏳ Planned
- **Goal**: PolyQuantaXL's routing can be randomized on a trigger, through the core randomizer.
- **Depends on**: Mixing Inputs to Outputs, whose channel maps this randomizes.
- **Design**: **Randomized routing** in `docs/design.md`.

#### Open questions

- Its form, which follows the mixing model, such as a trigger that shuffles the channels across the outputs, or a chance per channel of taking IN B instead of IN A on each trigger, and which jack triggers it.

#### Scope

- Randomized routing as settled, drawing from the core randomizer in `src/core/Randomizer.hpp`.
- XL's patches save its settings.

#### Traps

- The core randomizer holds its own xoroshiro128+ generator, which the module seeds from Rack's random numbers and the core tests from a fixed seed.

#### Acceptance

- A seeded randomizer routes the channels as expected on each trigger: core tests.
- Its settings are restored on load: XL's module check.
- Spot check: a clock into the trigger reshuffles two sequences across the outputs.

### M4e - Chord Progressions

- **Status**: ⏳ Planned
- **Goal**: PolyQuantaXL steps through a chord progression on a trigger, and every output quantizes to the chord playing.
- **Depends on**: PolyQuantaXL on the Shared Engine, which XL's channels run on.
- **Design**: **Chords on PolyQuantaXL** in `docs/design.md`.

#### Open questions

- How a progression is chosen: presets such as I–IV–V–I built from the scale's degrees, or chords picked one by one from the Scale menu's chord presets, as **Chord progressions** in `docs/design.md` asks.
- Which jacks and controls it needs on XL's panel, such as advance and reset triggers, and what shows the chord playing.
- How it relates to Scale Morph, since both change which notes the quantizer allows.

#### Scope

- PolyQuantaXL holds a chord progression and moves to its next chord on each trigger, and every channel quantizes to the chord playing, as **Chords on PolyQuantaXL** says. The rest of its scope follows from its open questions.

#### Acceptance

- `core_tests` show a progression stepping on each trigger and starting over after its last chord, and every channel quantizing to the chord playing.
- `module-check` drives the progression's controls and menus, and round-trips its keys.
- `make -C tests/harness golden-check` passes unchanged with no progression playing.
- The benchmark, run alternately against main, is within run-to-run noise, and `docs/performance.md` takes the new numbers, with a progression row.
- `make quick` and `make core_tests` pass.

### M4f - PolyQuantaXL Panel Art

- **Status**: ⏳ Planned
- **Goal**: PolyQuantaXL's panel art is drawn over its approved layout, in the look of PolyQuanta's new panel.
- **Depends on**: Mixing Inputs to Outputs, Scale Morph and Chord Progressions, which settle the routing, morph and progression controls on the panel, and New Panel Art, whose lettering and look XL's art follows.
- **Starts when**: Once the developer approves XL's layout as its feature milestones leave it.

#### Scope

- A session draws XL's panel in the look of PolyQuanta's new panel, replacing the placeholder: a plain background, with a title label centred between the top screws instead of a name badge, under the sections and labels the layout keeps drawing, as **Title between the screws** and **Labels drawn by the module** in `docs/design.md` say.
- `README.md` gains XL's panel image.

#### Traps

- Rack draws only an SVG's paths, shapes and gradients, never its `<text>` or `<image>` elements (read in the Rack SDK's `dep/include/nanosvg.h`), so any lettering added to the art is converted to paths, as Rack's panel guide asks (https://vcvrack.com/manual/Panel).
- The art is drawn to the widget's mm constants, which are kept in step with it by hand.
- "Export layout SVG (user folder)", in dev builds only, writes the widget's positions into Rack's user folder, which sessions never touch, so only the developer runs it.

#### Acceptance

- `make quick` and XL's module check pass.
- Spot check: in VCV Rack, every knob, button, jack, readout and light of XL's sits on its drawn place and label.

#### Release checks

- Manual: XL loads from the release's Linux and Windows packages, and its panel reads clearly at Rack's 100% zoom.

## v2.5.0 — PolyFlux

PolyFlux, a 16-channel clock, LFO and random sequencer with chance on every pulse, made to drive PolyQuanta and PolyQuantaXL.

### M5a - PolyFlux Layout Module

- **Status**: ⏳ Planned
- **Goal**: PolyFlux is registered in the plugin as a layout module, with its starting jacks, controls, lights, readouts and menus in place on a plain panel and doing nothing, for the developer to try in Rack.
- **Depends on**: PolyQuantaXL Layout Module, whose second-module plumbing PolyFlux's layout uses.
- **Design**: **PolyFlux**, **Channels grouped on the panel**, **The randomize panel** and **Features shared through the core** in `docs/design.md`.

#### Decisions

- PolyFlux starts as a layout module, as `CLAUDE.md`'s override **Layout modules instead of sketches** says, and its feature milestones fill it in.
- The width, jacks, controls and menus planned for PolyFlux are starting points: each later milestone's plan is checked against the layout as the developer leaves it.
- PolyFlux's module file holds only its Rack wiring: its params and ports, its widget, and which core menus it shows. Its logic is the core's, as **Features shared through the core** says.
- PolyFlux's params, ports and lights are grouped by section, with no placeholders, since PolyFlux has no older patches to load.
- Its slug is `PolyFlux`.

#### Open questions

- Whether PolyFlux keeps its randomize section, as **PolyFlux's randomize section** in `docs/design.md` asks, which its design pass settles before this milestone.

#### Scope

- `plugin.json` gains PolyFlux's entry with the slug `PolyFlux`, its name, description and the tags "Clock generator", "Low-frequency oscillator", "Sequencer", "Random", "Polyphonic" and "Sample and hold", added with the SDK's `helper.py createmodule` as `docs/dev-setup.md`'s "Adding a module" section says.
- `src/plugin.cpp` and `src/plugin.hpp` register `modelPolyFlux`, from a new `src/PolyFlux.cpp`, and the harness builds and links it into every harness program.
- A plain panel, starting at 20 HP, whose width the developer settles between 16 and 24 HP on it.
- Each channel's ratio knob, Probability knob, light and ratio readout, together as **Channels grouped on the panel** says.
- The Tempo knob, the RUN button with its light, and the Length, Spread, Shape, Range and Mutate knobs.
- The randomize section of **The randomize panel**, PUSH ME, the Amount and Chance knobs, TRIG, and the Amount and Chance CV inputs, if **PolyFlux's randomize section** keeps one.
- MOD 1 and 2, each with an attenuverter and a light.
- The CLOCK and RESET inputs, the GATE, LFO and STEP poly outputs, and the CLOCK and RESET outputs.
- PolyFlux's menus in place, ticking and showing their settings without effect: Channels, from 1 to 16; the LFO's range, ±5 V or 0–10 V; the loop length; each knob's Randomize section, with "Apply to ▸" and the sets of **Channel sets**, if it keeps a randomize section; and each MOD input's targets and depths.
- Each control's label drawn in code on the plain panel, as PolyQuanta's and PolyQuantaXL's layouts are, so the layout reads in Rack without hovering.
- A harness module check for PolyFlux.

#### Traps

- A module's slug never changes after its release, while its name may (https://vcvrack.com/manual/Manifest).
- The manifest's tags must match its list of tag names, case-insensitive (https://vcvrack.com/manual/Manifest).
- PolyQuantaXL Layout Module links both module files into every harness program, since each one `#include`s `src/PolyQuanta.cpp` and links `src/plugin.cpp`'s object, so a third module file joins them or every link fails, as it did for XL (measured for XL).
- Two module files with namespace-scope helpers of the same name and external linkage break the one-definition rule once the harness links them all (inferred), so such helpers go in the core or are `static`.
- Rack's panels are 128.5 mm tall and a multiple of 5.08 mm wide (https://vcvrack.com/manual/Panel), so 20 HP is 101.6 mm.
- PolyQuanta's 14 HP panel before New Panel Layout held 16 channels' 32 trimpots in 8 rows 8.25 mm apart, from y = 41 to 99 mm (read in `PolyQuantaWidget`'s constants at 0e75772), a grid that fits PolyFlux's 16 channels of two knobs each.
- PolyFlux's jacks and global knobs fit a column of 4 to 6 HP beside such a grid, at about 10 mm between jacks (inferred).
- PolyQuanta's new panel frames each of its 8 channels in a block of its own, 4 columns of 2 rows at 48 HP (**Channels grouped on the panel**), which 16 channels of PolyFlux's would need about twice the room for (inferred).
- Rack draws no SVG `<text>`, so the labels are widgets, such as Rack's `ui::Label` (read in the Rack SDK's `include/ui/Label.hpp`), and the tooltips name each control from `configParam`, `configInput` and `configOutput`.
- Rack's polyphony page gives no rule for a generator's channel count, and its example, MIDI to CV, has the user set it in its menu (https://vcvrack.com/manual/Polyphony).
- `CLAUDE.md` describes the modules, the harness and `docs/performance.md` as PolyQuantaXL leaves them; the advisor changes it for a third module.

#### Acceptance

- No control overlaps another or sits off the panel: PolyFlux's module check.
- The plugin builds with its three modules, and every harness program links: `make quick` and `make -C tests/harness`.
- PolyQuanta's and XL's goldens and module checks still pass: `make -C tests/harness golden-check` and `make -C tests/harness module-check`.
- The docs stay within their limits: `pwsh ~/.claude/skills/tracker/scripts/check-docs.ps1`.
- Spot check: the developer installs the build, puts PolyFlux beside a patch, and tries its knobs, jacks and menus.

#### Not included

- What the clock's controls do, which is Clocks and Gates.
- PolyFlux's panel art, which is PolyFlux Panel Art.

### M5b - Clocks and Gates

- **Status**: ⏳ Planned
- **Goal**: Each of PolyFlux's channels pulses at its own ratio of one master clock, from the Tempo knob or CLOCK, on the poly GATE out, with RUN, RESET, and the CLOCK and RESET outs.
- **Depends on**: PolyFlux Layout Module, which registers PolyFlux and places its controls, and Change Triggers, whose core per-channel pulses GATE uses.
- **Design**: **One clock, three outputs**, **Clock and reset per channel**, **Trigger thresholds** and **Features shared through the core** in `docs/design.md`.

#### Decisions

- Each channel keeps a phase over its own period in the core, which GATE reads here and the LFO and STEP outputs read later, so the three outputs stay in step, as **One clock, three outputs** says.

#### Open questions

- The Channels menu's default, which the developer picks while trying the layout module.

#### Slices

| Slice | Status | Delivers |
| --- | --- | --- |
| Clock core | ⏳ Planned | The master clock, each channel's ratio and phase, RUN and RESET in `src/core`, restored from git history, with core tests |
| Gates | ⏳ Planned | The GATE, CLOCK and RESET outs, the ratio knobs and readouts, the Channels menu, the patch JSON and the benchmark |

#### Clock core slice

**Scope**

- A core clock in `src/core/`, without Rack: the master's period from the Tempo knob, or from CLOCK's measured edges; each channel's ratio, from ÷64 to ×64, dividing by counting edges and multiplying by scheduling between them; each channel's phase; RUN; and RESET.
- The measurement, the scheduling and the ratio map come back from git history rather than being rewritten. At 1ed1334 they are `src/PolyQuanta.cpp`'s `process()`, lines 1793–1895, and `hi::dsp::rndtime` in `src/core/KnobMaps.hpp`, with its tests in `tests/KnobMapsTests.cpp`.
- CLOCK and RESET are read per channel, each channel measuring its own clock's period, as **Clock and reset per channel** says.
- The new sources join `tests/Makefile`'s list of core sources, with their tests.

**Traps**

- Remove Randomize removes PolyQuanta's free timer, clock measurement, ratios and scheduler, `hi::dsp::rndtime` with its core tests, and `RandomTimeQuantity`.
- The history's free timer, at lines 1896–1912, isn't needed: the Tempo knob gives the master's period, so its multiplications are exact (inferred).
- The history's measurement moves its period a quarter of the way to each new one, so after a jump from 120 to 140 BPM it comes within 1% only at the 10th clock edge (inferred, from its formula), and meanwhile multiplied pulses bunch up or get cut at the next edge.
- Multiplying waits for two clock edges before its first measured period.
- ×64 of a clock above 750 Hz is more than one pulse per sample at 48 kHz (inferred).
- Core code compiles as C++11 without Rack, and `core_tests` builds as C++17 without the plugin's `-funsafe-math-optimizations`.

**Acceptance**

- Divisions, multiplications, the Tempo knob's period, RUN and RESET give the recorded pulse times for recorded clock sequences, on a mono and a poly clock: core tests.
- A clock trigger within 1 ms after a reset is ignored: core tests.
- `make quick` and `make core_tests` pass.

#### Gates slice

**Scope**

- PolyFlux's `process()` reads CLOCK, RESET and RUN into the core clock.
- GATE carries each channel's pulses, through the core's per-channel pulses, as 10 V gates whose length is Length's share of the channel's period, down to 1 ms triggers.
- The CLOCK and RESET outs carry the master's pulses and resets.
- Each channel's ratio knob shows and takes "÷4", "1×" and "×3", as `RandomTimeQuantity` did at 1ed1334, lines 1140–1182 of `src/PolyQuanta.cpp`.
- The lights show each channel's gate, and the readouts its ratio.
- The Channels menu sets how many channels the outputs carry.
- PolyFlux's patches save its settings.
- The benchmark runs PolyFlux, and `docs/performance.md` gains its figures.
- `README.md` gains a PolyFlux section, `docs/architecture.md` PolyFlux's clock, `docs/dev-setup.md` PolyFlux's harness check, and `CHANGELOG.md` an Added entry.

**Traps**

- Gates are 10 V while on, and triggers 10 V for 1 ms (https://vcvrack.com/manual/VoltageStandards).
- A module with CLOCK and RESET inputs ignores clock triggers for 1 ms after a reset, since each cable delays its signal by one sample (https://vcvrack.com/manual/VoltageStandards).
- `process()` allocates nothing, takes no locks, and builds no strings or logs.

**Acceptance**

- A mono clock drives every channel at its ratio, a poly clock's channel N drives channel N, and a channel the cable lacks never pulses: PolyFlux's module check.
- Every setting is restored on load: PolyFlux's module check.
- PolyFlux's CPU use is measured: the benchmark, recorded in `docs/performance.md`.
- `make quick`, `make core_tests` and `make -C tests/harness module-check` pass.
- Spot check: PolyFlux's GATE into a poly envelope plays each voice on its own ratio.

### M5c1 - Chance on Every Pulse

- **Status**: ⏳ Planned
- **Goal**: Each of PolyFlux's channels passes each pulse by its Probability knob, and, if **PolyFlux's randomize section** keeps one, PUSH ME, TRIG, Amount and Chance re-roll its ratio and Probability knobs within their ranges, through the core randomizer.
- **Depends on**: Clocks and Gates, whose pulses this thins.
- **Design**: **Probability per pulse**, **Randomize per knob**, **Two chance gates**, **PUSH ME always randomizes**, **Rack's Randomize follows the Amounts** and **PolyFlux's randomize section** in `docs/design.md`.

#### Decisions

- Its randomize parts, each knob's Randomize section, the re-rolls and Rack's Randomize following the Amounts, are built only if **PolyFlux's randomize section** keeps a randomize section; otherwise this milestone is the chance on every pulse alone.

#### Scope

- A draw for each channel's pulse, from the core randomizer's generator, which the module seeds from Rack's random numbers, so only the pulses that pass reach GATE and STEP.
- Each ratio and Probability knob's Randomize section, with "Apply to ▸" and the sets of **Channel sets**, from the core's menus.
- A ratio knob's range is in whole ratio positions.
- The randomize section re-rolls each knob whose Amount is above 0%, and Rack's Randomize follows the Amounts.
- PolyFlux's patches save each knob's randomize settings.

#### Traps

- The randomizer rounds an offset range to whole steps, bouncing within half a step past each end so every step is equally likely, and a ratio range in whole positions takes the same rule unchanged (inferred).
- Rack's default `Module::onRandomize` randomizes every param, so PolyFlux overrides it (read in the Rack SDK's `engine/Module.hpp`).
- The harness programs never call `rack::random::init()`, so PolyFlux's module check seeds Rack's random numbers before its randomize cases.

#### Acceptance

- With a fixed seed, each channel's pulses pass at its Probability within a tolerance, with one draw per pulse: core tests.
- PUSH ME moves every ratio and Probability knob whose Amount is above 0% within its range and none at 0%, and Rack's Randomize leaves every other param unchanged: PolyFlux's module check.
- The randomize settings are restored on load: PolyFlux's module check.
- `make quick`, `make core_tests` and `make -C tests/harness module-check` pass.
- Spot check: with every Probability at 50%, a steady clock thins each channel's gates on its own.

### M5c2 - LFOs

- **Status**: ⏳ Planned
- **Goal**: PolyFlux's LFO out carries a wave over each channel's period, with its shape, Spread and range set on the panel.
- **Depends on**: Clocks and Gates, whose phases the waves follow, and Vibrato Shapes, whose waves in the core's `Oscillator` the LFO builds on.
- **Design**: **One clock, three outputs** and **LFO shapes and spread** in `docs/design.md`.

#### Scope

- The LFO's waves come from the core `Oscillator` (`src/core/Oscillator.hpp`), which the vibrato and the LFO share: the sine, triangle and square with their Width that Vibrato Shapes builds there, each read from a channel's phase, and whatever the LFO's shapes need beyond them, such as its ramps.
- Spread offsets each channel's phase by its share of the channels, and RESET realigns the phases.
- The LFO's range is ±5 V or 0–10 V, from its menu.
- The benchmark's PolyFlux figures cover the LFO.

#### Traps

- Core builds without the Rack SDK, so the sine is core's own polynomial, not `rack::simd::sin`.
- A sine for 16 channels costs about 15 ns per sample with a short polynomial (inferred).
- A ratio change mid-cycle mustn't make the wave jump (inferred).
- Rack's CV ranges are ±5 V bipolar and 0–10 V unipolar (https://vcvrack.com/manual/VoltageStandards).

#### Acceptance

- Each shape, the phase and Spread give the recorded values: core tests.
- The vibrato's core tests and PolyQuanta's goldens are unchanged: `make core_tests` and `make -C tests/harness golden-check`.
- PolyFlux's CPU use with the LFO patched is measured: the benchmark, recorded in `docs/performance.md`.
- `make quick` and `make -C tests/harness module-check` pass.
- Spot check: the LFO into PolyQuantaXL's MOD 1, ticked to slew time, gives each voice its own glide.

### M5d - Random Sequences

- **Status**: ⏳ Planned
- **Goal**: PolyFlux's STEP out holds each channel's value from its looping random sequence, which steps on each pulse that passes and gives a step a new value by the Mutate chance.
- **Depends on**: Chance on Every Pulse, whose passed pulses and generator the sequences use.
- **Design**: **Looping random sequences** and **PolyFlux** in `docs/design.md`.

#### Open questions

- Whether PUSH ME and Rack's Randomize re-roll the loops as well as the knobs.

#### Scope

- A core looping random sequence: each channel's loop of up to 16 values in fixed arrays, its length from the menu, Mutate's chance for each step, and Range in volts, drawing from the core randomizer's generator.
- STEP outputs each channel's value from one passed pulse to the next.
- PolyFlux's patches save each channel's loop, so a kept loop plays again on load.

#### Traps

- 16 loops of 16 values are up to 256 values in a patch.
- `process()` allocates nothing, so the loops are fixed arrays.

#### Acceptance

- With a fixed seed, 0% Mutate repeats a loop exactly, and 100% gives a new value on every step: core tests.
- The loops are restored on load: PolyFlux's module check.
- PolyFlux's CPU use is measured again: the benchmark, recorded in `docs/performance.md`.
- `make quick`, `make core_tests` and `make -C tests/harness module-check` pass.
- Spot check: STEP into PolyQuanta's IN and GATE into envelopes play a repeating phrase on every voice, which drifts as Mutate rises.

#### Not included

- A step row of knobs read by 16 playheads, one of the candidates in `docs/design.md`'s open question **PolyFlux's later motion**.

### M5e - Assignable CV Inputs on PolyFlux

- **Status**: ⏳ Planned
- **Goal**: PolyFlux's MOD 1 and 2 each modulate the targets ticked in their menus by their own depth for each, per channel from a poly cable and on every channel from a mono one.
- **Depends on**: LFOs and Random Sequences, whose Spread and Mutate are among the targets, and Assignable CV Inputs, whose core this reuses.
- **Design**: **PolyFlux** and **Assignable CV inputs** in `docs/design.md`.

#### Scope

- MOD 1 and 2 use the core that Assignable CV Inputs builds for PolyQuantaXL: each input's menu ticks its targets and sets a depth for each, its attenuverter scales the whole input, and its light shows it.
- The first targets are the tempo, Spread, Length and Mutate, and each channel's Probability and ratio.
- Modulation is added each sample and never written to the settings, so knobs, menus and patches keep the base values.
- PolyFlux's patches save each input's targets and depths.

#### Traps

- A mono cable modulates every channel, a poly cable each channel's own value, and a channel a poly cable lacks reads 0 V (https://vcvrack.com/manual/VoltageStandards).
- A modulated ratio changes a channel's period mid-cycle, as turning its ratio knob does (inferred).

#### Acceptance

- A mono and a poly cable modulate each target by its depth on the right channels: core tests.
- Modulation leaves the saved settings and knob values at their base, and the targets and depths are restored on load: PolyFlux's module check.
- PolyFlux's CPU use with both MOD inputs patched is measured: the benchmark, recorded in `docs/performance.md`.
- `make quick` and `make core_tests` pass.
- Spot check: a slow LFO into MOD 1, ticked to the tempo, speeds and slows every channel together.

### M5f - PolyFlux Panel Art

- **Status**: ⏳ Planned
- **Goal**: PolyFlux's panel art is drawn over its approved layout, in the look of PolyQuanta's new panel.
- **Depends on**: Assignable CV Inputs on PolyFlux, which settles the last of PolyFlux's controls on the panel, and New Panel Art, whose lettering and look PolyFlux's art follows.
- **Starts when**: Once the developer approves PolyFlux's layout as its feature milestones leave it.

#### Scope

- A session draws PolyFlux's panel in the look of PolyQuanta's new panel: a plain background, with a title label centred between the top screws instead of a name badge, under the sections and labels the layout keeps drawing, as **Title between the screws** and **Labels drawn by the module** in `docs/design.md` say.
- `README.md` gains PolyFlux's panel image.

#### Traps

- Rack draws only an SVG's paths, shapes and gradients, never its `<text>` or `<image>` elements (read in the Rack SDK's `dep/include/nanosvg.h`), so any lettering added to the art is converted to paths, as Rack's panel guide asks (https://vcvrack.com/manual/Panel).
- The art is drawn to the widget's mm constants, which are kept in step with it by hand.

#### Acceptance

- `make quick` and PolyFlux's module check pass.
- Spot check: in VCV Rack, every knob, button, jack, readout and light of PolyFlux's sits on its drawn place and label.

#### Release checks

- Manual: PolyFlux loads from the release's Linux and Windows packages, and its panel reads clearly at Rack's 100% zoom.
