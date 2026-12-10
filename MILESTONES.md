# FUNmodules Milestones

Planned work, release by release, with each milestone's scope, acceptance criteria, and evidence. Its format and upkeep rules are in the tracker skill.

## v2.3.0 — New Panel & Chance

PolyQuanta's new 8-channel panel, with each channel's settings on its own knobs, and randomizing driven per channel by poly triggers and CV.

### M3b - New Panel Layout

- **Status**: ⏳ Planned
- **Goal**: PolyQuanta's new 32 HP panel, with 8 framed channel blocks, a global section, and every new knob and jack in place doing nothing, is laid out on a plain panel for the developer to try and approve in Rack.
- **Design**: **Channels grouped on the panel**, **The panel's sections**, **Small knobs**, **Global knobs**, **The randomize panel** and **The panel keeps its art** in `docs/design.md`.

#### Decisions

- The redesign starts as a layout on a plain panel, as **Layout modules instead of sketches** in `CLAUDE.md` says. The milestones after it wire the new controls, and the art is drawn over the approved layout last, in New Panel Art.
- The panel is 32 HP, 162.56 mm, unless the developer settles another width while trying the layout. Every position is a mm constant in one table, so the later milestones and the art follow the approved layout.
- The layout keeps every param, input, output and light id the module has and appends the new ones, so the module plays as before through the controls it shows.
- Each later milestone that retires params removes them and leaves `ParamId`, `InputId`, `OutputId` and `LightId` grouped by section, each channel's together in channel order, with no placeholders.
  - Ids shift with each, which **Old patches** allows, so a patch saved while testing one milestone can load wrongly in the next.
- Each new control is registered with the name, range, default and unit it will have, so its tooltip already reads right, and does nothing until the milestone that wires it.
- The layout's look choices, "Label font ▸" and "Randomize knobs ▸", are the widget's, not the module's: they're kept until the patch reloads and never saved. They're the shared stay-open items, so the developer can flip between fonts without reopening the menu, and since the module's JSON doesn't change, they record no undo step.

#### Scope

- A plain 32 HP panel, `res/PolyQuantaLayout.svg`, of one flat colour, loaded in place of `res/PolyQuanta.svg`, which stays in the repo for New Panel Art.
- Faint frames, drawn in code, around each channel block and each section of the top and bottom bands, as **The panel's sections** says.
- Eight framed channel blocks, in 4 columns × 2 rows, channels 1–4 over 5–8, as **Channels grouped on the panel** says, each holding:
  - a header row: the channel's number, its light and its readout, such as "1 ● +1000.00¢";
  - a knob row: Slew and Offset, today's slew and offset params of that channel, then Strength and Detune, which are new;
  - a knob row: the vibrato's Rate, Depth and Delay, which are new, with the fourth place left empty for Vibrato Fades;
  - a knob row: the offset's randomize Amount, Chance, Min and Max, which are new, and which a layout choice hides.
- The top band: room for the logo, title and smiley, the Rise and Fall knobs, and the global knobs, as **Global knobs** says:
  - Quantize strength, Attenuverter and Range offset, which are new;
  - Slew add, today's Global slew knob;
  - Global offset, today's Global offset knob.
- The bottom band, holding today's controls and these new ones:
  - PUSH ME, today's;
  - the Chance knob's place, holding today's Time knob;
  - Amount and TRIG, today's;
  - the Amount CV and Chance CV inputs, which are new;
  - MOD 1–4, each with an attenuverter knob and a light, which are new;
  - IN and OUT.
- Left off the panel but still registered: channels 9–16's slew and offset knobs, the two Global mode switches, Auto and Sync, and the quantize-button placeholders.
- Every knob is Rack's `Trimpot`, as **Small knobs** says.
- Each control's label, drawn in code beside it, in the font the layout's menu choice picks.
- A Layout section at the end of the module menu, with the shared stay-open items:
  - "Label font ▸": DejaVu Sans, Nunito Bold and Share Tech Mono, Rack's own fonts;
  - "Randomize knobs ▸": Shown and Hidden.
- The widget places every control, label and frame from one table of positions and sizes in mm, built by a free function, so `module-check` checks the geometry without a window. Each label's box in the table is sized for its text in the widest of the three fonts.
- "Export layout SVG (user folder)" exports the new layout over the plain panel.
- Update `docs/architecture.md` with the layout table and `docs/dev-setup.md`'s `module-check` bullet with the geometry check, and add the new panel to `CHANGELOG.md`'s `[Unreleased]`.
- Record the approved layout, with each control's place in mm, and the chosen font in the Evidence.

#### Traps

- A Rack panel is 128.5 mm high and 5.08 mm per HP, so 32 HP is 162.56 mm (https://vcvrack.com/manual/Panel).
- At Rack's 75 px per inch (`SVG_DPI` in the SDK's `window/Svg.hpp`), a `Trimpot` is 6.05 mm across, a `PJ301M` jack 8.03 mm, a `VCVButton` 6.10 mm and a `CKSS` switch 4.74 × 6.99 mm (the v2.6.6 SVGs in https://github.com/VCVRack/Rack/tree/v2.6.6/res/ComponentLibrary).
- Four block columns in 162.56 mm leave about 39 mm a block, so a block's four knobs sit about 9.5 mm apart (inferred).
- Two block rows of a header and three knob rows with labels take about 75 mm, which leaves about 45 mm for the two bands and the margins (inferred).
- The bottom band holds 9 jacks, 2 knobs, a button, 4 attenuverters and 4 lights: about 16 places at 10 mm, 160 mm, with the lights beside their jacks, against 162.56 mm, so it takes two rows (inferred).
- A readout such as "-2400.00¢" in today's 9 px Share Tech Mono is about 15 mm wide (inferred).
- Rack draws no SVG `<text>`, so the labels are widgets drawing text with NanoVG, as `CentsDisplay` does with a font from `APP->window->loadFont` (read in `src/PolyQuanta.cpp`).
- Rack 2.6.6 ships `DejaVuSans.ttf`, `Nunito-Bold.ttf` and `ShareTechMono-Regular.ttf` in its `res/fonts`, read with `asset::system` (https://github.com/VCVRack/Rack/tree/v2.6.6/res/fonts).
- The module harness builds no widgets: it builds the menus through free functions and drives `process()` (read in `tests/harness/module_check.cpp`), so its geometry check reads the layout's table.
- `PanelExport::exportPanelSnapshot` takes the panel SVG's path (read in `src/PolyQuanta.cpp`), so it's given the plain panel's.
- Each channel's light is a `SmallLight<GreenRedLight>`, two lights of `CH_LIGHT` per channel (read in `src/PolyQuanta.cpp`).
- `onRandomize` moves only the knobs in `randomizedKnobs` and doesn't call `Module::onRandomize` (read in `src/PolyQuanta.cpp`), so Rack's Randomize leaves the new knobs alone.
- With the mode switches off the panel, the knobs placed as Slew add and Global offset are still today's dual knobs, which `syncDualKnob` copies into whichever bank the saved switch selects, so a patch saved in Attenuverter or Range offset mode turns that value until Global Knobs (read in `src/PolyQuanta.cpp`).
- A stay-open item records an undo step only when the module's JSON changes, through `recordChange` (read in `src/core/ui/MenuHelpers.hpp`), so a choice kept in the widget records none.
- The harness measures no font, so the table's label boxes are what its geometry check sees (inferred).

#### Acceptance

- No two controls or label boxes overlap, no two frames overlap, and each sits within the panel, with the randomize knobs shown and hidden: `module-check`, on the layout table, whose label boxes are sized for the widest of the three fonts.
- The module plays as before: `make -C tests/harness golden-check` passes with no golden changed.
- `make quick`, `make core_tests` and `make -C tests/harness module-check` pass.
- Spot check: the developer installs the build, tries the panel in a patch with each label font and with the randomize knobs shown and hidden, and approves the layout or asks for changes.

#### Not included

- Dropping channels 9–16, which is Eight Channels.
- Wiring the global knobs, which is Global Knobs.
- Wiring the channel knobs, which is Channel Knobs.
- Wiring the Chance knob and the Amount and Chance CV inputs, which is Poly Triggers and Chance CV.
- Wiring MOD 1–4, which is Assignable CV Inputs on PolyQuanta.
- The panel's art, which is New Panel Art.

### M3c - Eight Channels

- **Status**: ⏳ Planned
- **Goal**: PolyQuanta plays up to 8 channels, and its knobs, menus and patches hold 8.
- **Depends on**: New Panel Layout, whose panel shows the 8 channels.
- **Design**: **Eight channels** and **Batch menus** in `docs/design.md`.

#### Scope

- The core keeps `kChannelCount` at 16 as the most channels a module can have, so PolyQuantaXL can still have 16, and the engine takes the module's own channel count, 8 for PolyQuanta:
  - an input of 9 to 16 channels plays its first 8;
  - OUT carries at most 8;
  - a channel count forced from the menu is at most 8.
- The Channels menu offers "Auto (match input)" and 1–8.
- Every menu that counts channels takes the module's count: each "Apply to ▸" lists "Ch. 1" to "Ch. 8", and the Randomize submenu's batch rows reach 8 channels.
- Remove channels 9–16's slew and offset params and their lights, and group `ParamId` as New Panel Layout's Decisions say.
- Patches save and load 8 channels' settings and Randomize sections, through `SettingsJson` taking the module's count.
- Run the benchmark with 8 channels, and update `docs/performance.md`.
- Update `README.md`, `docs/architecture.md`, `src/core/ui/README.md`'s "Ch. 1" to "Ch. 16", `src/PolyQuanta.cpp`'s header comment, and `CHANGELOG.md`'s `[Unreleased]`.

#### Traps

- `kChannelCount` appears on 67 lines in `src/` (measured): it sizes every per-channel array of the engine, settings and randomizer, and bounds the engine's width through `poly::processWidth(inConn, inCh, kChannelCount)` and `clamp(out.forcedChannels, 1, kChannelCount)` (read in `src/core/QuantaEngine.cpp`).
- The channel menus take a `count`, while `appendRandomizeMenu` uses `kChannelCount` directly (read in `src/core/ui/ChannelMenus.hpp` and `src/core/ui/RandomizeMenus.cpp`).
- `channelsToJson`, `channelsFromJson` and the Randomize sections' JSON loop over `kChannelCount` (read in `src/core/SettingsJson.cpp`).
- The patch goldens hold every key a new module and each `module_check` save write, and `tests/harness/patch_keys.hpp` lists the keys, so both change.
- The output goldens include forced channels, a narrower input and a channel coming back (read in `tests/README.md`), which change past channel 8.
- `docs/performance.md`'s figures are for 16 channels, and `CLAUDE.md` describes it so; the advisor changes `CLAUDE.md`.
- Rack's cables carry up to 16 channels (https://vcvrack.com/manual/Polyphony).

#### Acceptance

- A 16-channel input plays its first 8 channels and OUT carries 8, and a forced count of 1 to 8 holds: the output goldens, re-recorded, and `golden-check`.
- The Channels menu offers Auto and 1–8, and every "Apply to ▸" lists the other 7 channels: `module-check`.
- Patches restore 8 channels' settings and Randomize sections: `module-check` and the patch goldens.
- The benchmark, with old and new builds run alternately, has its 8-channel figures in `docs/performance.md`.
- `make quick` and `make core_tests` pass.
- Spot check: the developer plays a patch of 4 to 7 voices as before.

### M3d - Global Knobs

- **Status**: ⏳ Planned
- **Goal**: The panel's five global knobs, Quantize strength, Attenuverter, Slew add, Global offset and Range offset, each set one value for every channel and always play.
- **Depends on**: New Panel Layout, which places the knobs.
- **Design**: **Global knobs**, **Quantize strength** and **Module menu order** in `docs/design.md`.

#### Scope

- Attenuverter, Slew add, Global offset and Range offset each have their own param and always apply, and reach the engine through its per-call struct, as the channel knobs do.
- Remove `GLOBAL_SLEW_MODE_PARAM` and `GLOBAL_OFFSET_MODE_PARAM`, `DualBank`, `syncDualKnob`, `GlobalSlewDualQuantity` and `GlobalOffsetDualQuantity`, and `GlobalKnobSettings`' four always-on settings with their menu items.
- Remove their patch keys: `globalSlewMode`, `globalSlewBank0`, `globalSlewBank1`, `globalOffsetMode`, `globalOffsetBank0`, `globalOffsetBank1`, `attenuverterAlwaysOn`, `slewAddAlwaysOn`, `globalOffsetAlwaysOn` and `rangeOffsetAlwaysOn`.
- Each knob has its own quantity: Slew add's plain time, Attenuverter's " ×", Global offset's steps and Range offset's volts, as **Knobs read like Rack's** says.
- The global Quantize strength knob, 0–100% with a default of 100%, replaces the Quantization section's slider, and its `quantStrength` key goes, since Rack saves the param.
- Slew add's menu keeps "Set all slews to 0" and "Batch: Slew processing", and Global offset's keeps "Set all offsets to 0" and "Reset all octave shifts".
- `keepOffsetShares` keeps the Global offset knob's share directly, and the Range offset stays in volts, as **Range in volts** says.
- The module menu lists Quantization first, then Output, then Controls, as **Module menu order** says.
- Update `README.md`, `docs/architecture.md`, `docs/dev-setup.md`'s `module-check` bullets on the knobs' modes, the switches' choices, the Quantize strength menu and the switches a load sets, `tests/README.md`'s output-golden scenarios on the Global knobs' modes and banks, and `CHANGELOG.md`'s `[Unreleased]`.

#### Traps

- Each dual knob holds two values in a `DualBank`, and with every always-on item on, the default, all four values play whatever the switch says (read in `src/core/QuantaEngine.cpp`).
- The Attenuverter's gain is `attenuverter::rawToGain` of its 0–1 raw value, unity at the bank's default of 0.55, and the Range offset is `rangeOffsetVolts` of its value, ±5 V (read in `src/core/QuantaSettings.hpp` and `src/core/QuantaEngine.cpp`).
- The global strength is `QuantizerSettings::strength`, which the engine multiplies each channel's by (**Quantize strength**).
- The output goldens include the Global knobs' modes and banks (read in `tests/README.md`), so those scenarios are re-recorded with the four knobs.
- `module-check` drives the always-on items and the dual knobs' menus, which go.
- Rack saves params apart from `dataToJson`, while the patch goldens hold only what `dataToJson` writes (read in `tests/harness/patch_saves.hpp`), so they don't record the knobs' defaults.

#### Acceptance

- Each of the four knobs plays its value whatever the others are set to: the output goldens, re-recorded, and `golden-check`.
- The global Quantize strength knob scales every channel's strength: the output goldens.
- The knobs' values come back from a patch, a new module's knobs start at their defaults, and the removed keys are gone: `module-check` and the patch goldens.
- Each knob reads its label, number and unit, and takes a typed number in that unit, as **Knobs read like Rack's** and **Knobs take plain numbers** say: `module-check`.
- The benchmark, with old and new builds run alternately, has its figures in `docs/performance.md`.
- `make quick` and `make core_tests` pass.
- Spot check: the developer turns each global knob in a patch and hears it act, and finds the module menu's Quantization section first.

### M3e - Channel Knobs

- **Status**: ⏳ Planned
- **Goal**: Each channel's Strength, Detune and vibrato Rate, Depth and Delay knobs set what its offset knob's menu set before, and those sliders leave the menu.
- **Depends on**: Eight Channels, whose 8 channels the knobs belong to.
- **Design**: **Quantize strength**, **Detune**, **Vibrato**, **Channel menu sections** and **Copy a channel** in `docs/design.md`.

#### Scope

- Each channel's knobs, read into the engine's per-call struct each sample:
  - Strength, 0–100%, with a default of 100%;
  - Detune, ±100¢, with a default of 0;
  - Rate, 0–20 Hz, with a default of 0, reading "Off" at 0;
  - Depth, 0–100¢, with a default of 20¢;
  - Delay, 0–2 s, with a default of 0.
- Remove `ChannelSettings`' quantize strength, detune and vibrato, with their keys, from `quantStrength1` and `detuneCents1` to the vibrato's `vibratoOn`, `vibratoRateHz`, `vibratoDepthCents` and `vibratoDelaySec`, since Rack saves the params.
- "Vibrato On" goes: a Rate of 0 Hz is off, and raising it from 0 restarts the vibrato, as turning it on did (**Vibrato**).
- The offset knob's menu loses its Quantization, Detune and Vibrato sections, as **Channel menu sections** says.
- Each new knob's menu has "Apply to ▸", which gives that knob's value alone to the chosen channels as one undo step, the vibrato's Rate, Depth and Delay included, as **Vibrato** says.
- "Apply all settings to ▸" copies the new knobs too, through the module's callback, so they move on the panel.
- Remove `CentsMenuQuantity`, which only the Detune and Depth sliders use.
- Update `README.md`, `docs/architecture.md`, `docs/dev-setup.md`'s `module-check` bullets on the vibrato's items and turning it on, each channel's quantize strength and "Apply all settings to ▸", `src/core/ui/README.md`'s `CentsMenuQuantity` and its "Vibrato On" and "Apply detune to" step names, and `CHANGELOG.md`'s `[Unreleased]`.

#### Traps

- The engine reads strength, detune and vibrato from `settings.channels`, and the knobs through its per-call struct (read in `src/core/QuantaEngine.hpp`).
- The vibrato restarts when it's turned on, through `vibratoWasOn` (read in `src/core/QuantaEngine.hpp`), which becomes the Rate rising from 0.
- The engine reads each channel's strength without limiting it, so the knob's range is what keeps it within 0–1.
- `copyChannelSettings` copies the whole `ChannelSettings`, and the module's callback copies the offset and slew knobs (read in `src/core/QuantaSettings.hpp` and `src/PolyQuanta.cpp`).
- A quantity that shows "Off" at 0 still has to read a typed "0" as 0, as **Knobs take plain numbers** says.
- The output goldens set detune, strength and vibrato through the settings (inferred), so those scenarios set the knobs instead.
- Rack saves params apart from `dataToJson`, while the patch goldens hold only what `dataToJson` writes (read in `tests/harness/patch_saves.hpp`), so they don't record the knobs' defaults.
- `CentsMenuQuantity` is used only by the Detune and Depth sliders (read in `src/core/ui/ChannelMenus.cpp`).

#### Acceptance

- Each knob sets only its own channel's value: the output goldens, re-recorded, and `golden-check`.
- A Rate of 0 is off, and raising it restarts the vibrato: core tests and the output goldens.
- Each knob's "Apply to ▸" gives only its own value to exactly its set as one undo step, and "Apply all settings to ▸" copies the knobs: `module-check`.
- Each knob reads its label, number and unit, and the Rate reads "Off" at 0 and takes a typed 0, as **Knobs read like Rack's** and **Knobs take plain numbers** say: `module-check`.
- The knobs come back from a patch, a new module's knobs start at their defaults, and the removed keys are gone: `module-check` and the patch goldens.
- The benchmark, with old and new builds run alternately, has its figures in `docs/performance.md`.
- `make quick` and `make core_tests` pass.
- Spot check: the developer detunes two voices and gives them vibrato from their knobs.

### M3f - Poly Triggers and Chance CV

- **Status**: ⏳ Planned
- **Goal**: Poly triggers, the panel's Chance knob and the Amount and Chance CV inputs choose for each channel whether its knobs randomize and how far, in place of the built-in timer and clock sync, and a knob's Amount of 0% replaces its tick.
- **Depends on**: New Panel Layout, which places the Chance knob and the Amount and Chance CV inputs.
- **Design**: **Randomize per knob**, **Randomize defaults**, **Batch amounts**, **Randomize ranges**, **Apply to**, **Two chance gates**, **Poly trigger and CV**, **Trigger thresholds**, **Shapes ride channel 1**, **PUSH ME always randomizes**, **Rack's Randomize follows the Amounts** and **No built-in clock** in `docs/design.md`.

#### Open questions

- Whether each block's randomize row becomes knobs for its offset's randomize Amount, Chance, Min and Max, or leaves the panel, decided once the developer has tried the layout, as **Randomize knobs on the panel** in `docs/design.md` asks.

#### Slices

| Slice | Status | Delivers |
| --- | --- | --- |
| Amount instead of the tick | ⏳ Planned | A knob randomizes while its Amount is above 0%, which starts at 0%, the batch rows set Amounts, and the randomize row as settled |
| Triggers, gates and CV | ⏳ Planned | The poly TRIG, the Chance knob's gate, the Amount and Chance CV inputs, and the clock's removal |

#### Amount instead of the tick slice

**Scope**

- Remove "Please randomize me :)", `KnobRandomize::on` and its keys `rndSlewOn`, `rndOffsetOn` and `rndShapeOn`.
- A knob randomizes while its Amount is above 0%, and each Amount starts at 0%, as **Randomize per knob** and **Randomize defaults** say.
- The Amount slider's reset default becomes 0%.
- The Randomize submenu's batch rows set Amounts, and its items read them, as **Batch amounts** says: an "on" row raises only the Amounts at 0% to 100%, and a click on a row already in effect changes nothing.
- The randomize row as its open question settles it: each channel's offset's Amount, Chance, Min and Max become knobs in place of its Randomize section's sliders, or the row leaves the panel. Either way the layout's "Randomize knobs ▸" choice goes.
- PUSH ME, a trigger and Rack's Randomize move every knob whose Amount is above 0%, as **PUSH ME always randomizes** and **Rack's Randomize follows the Amounts** say.
- Update the comments, tests and `docs/architecture.md` lines that cite **Batch ticks** and **Rack's Randomize follows the ticks** to the entries' new names.
- Update `README.md`, `docs/architecture.md`, `docs/dev-setup.md`'s `module-check` bullets on ticked knobs and the Randomize section's items, and `CHANGELOG.md`'s `[Unreleased]`.

**Traps**

- `Randomizer::randomize` fires a knob only while `k.on` is set (read in `src/core/Randomizer.cpp`).
- A knob's step is the panel Amount × its channel's Amount CV × the knob's Amount × its range's width (**Steps bounce off the range**), so at an Amount of 0% a trigger never moves it, while Rack's Randomize, which picks afresh without an amount, needs the Amount check (inferred).
- `tests/RandomizerTests.cpp` and `module_check` tick knobs to randomize them (read).
- The Amount slider is a `PercentMenuQuantity` with a reset default of 100% (read in `src/core/ui/RandomizeMenus.cpp`).
- A range's min never passes its max, since each slider stops at the other's value, and offset ranges are kept as shares of the period across a tuning change (**Randomize ranges**), so Min and Max knobs would need the same stops, and a tuning change would move them as `keepOffsetShares` moves the offset knobs (inferred).
- A knob's "Apply to ▸" copies its Randomize section (**Apply to**), and "Apply all settings to ▸" copies it through `copyChannelRandomize`, so Amount, Chance, Min and Max knobs would be copied through their params, as the module's callback copies the offset and slew knobs (inferred).
- Rack saves params apart from `dataToJson`, while the patch goldens hold only what `dataToJson` writes (read in `tests/harness/patch_saves.hpp`), so if the Amounts become knobs, the patch goldens don't record their default of 0%, and `module-check` checks it.

**Acceptance**

- A knob whose Amount is 0% never moves on PUSH ME, a trigger or Rack's Randomize, and one above 0% does: core tests and `module-check`.
- A new module has every Amount at 0%: the patch goldens, or `module-check` for Amounts that are knobs.
- An "on" row raises only the Amounts at 0% to 100%, an "off" row sets its Amounts to 0%, a click on a row already in effect records no undo step, and each item reads "On", "Some" or "Off": `module-check`.
- The randomize row works as its open question settled it, its knobs, if any, copied by "Apply to ▸" and "Apply all settings to ▸" and kept as shares of the period across a tuning change: `module-check`.
- `make quick`, `make core_tests`, `golden-check` and `module-check` pass.

#### Triggers, gates and CV slice

**Scope**

- Rename `RND_TIME_PARAM` to the Chance knob's param, labelled "Chance", 0 to 100% with a default of 100%, and remove `RandomTimeQuantity`.
- Remove `RND_AUTO_PARAM`, `RND_SYNC_PARAM` and the quantize-button placeholders `QZ1_PARAM` to `QZ16_PARAM` from `ParamId`, with the placeholders' comment, and group it as New Panel Layout's Decisions say.
- Read every channel of TRIG: a mono cable is one trigger with one first-gate draw for every channel, and a poly cable's channel N triggers channel N's slew and offset knobs through its own draw.
- Read TRIG with a low threshold of 0.1 V and a high one of 1 V, as **Trigger thresholds** says, which fixes TRIG stops firing when its low sits above 0 V.
- Randomize the shapes on channel 1's trigger, as **Shapes ride channel 1** says.
- Add "Shapes follow channel 1" to the module menu's Randomize submenu, off by default, with its field in the randomizer's settings and one key of its own beside their arrays, so the shapes take channel 1's Amount and Chance CV only while it's on, as **Shapes ride channel 1** and **Batch amounts** say.
- Read channel N's Amount and Chance CV, from the inputs New Panel Layout placed, only at a trigger that fires channel N, with `getNormalPolyVoltage(10.f, N)`, 0–10 V as 0–100%, clamped, and pass them to the core's step and chance draw.
- Remove the free timer, the clock measurement, its ratios and their scheduler from `process()`, `hi::dsp::rndtime` from `src/core/KnobMaps.hpp` with its core tests, and the keys `rndAutoEnabled`, `rndSyncMode`, `rndTimeRawFree` and `rndTimeRawSync` with `RandomizeTiming`, which holds them.
- Delete with the clock code `rndPrevRatioIdx` and `rndNextFireTime`, which nothing reads.
- Add a poly-trigger scenario to the harness's benchmark, and update `docs/performance.md`.
- Update `README.md`, `docs/architecture.md`, `docs/dev-setup.md` where it names the benchmark's scenarios, and `src/PolyQuanta.cpp`'s header comment, and add the change to `CHANGELOG.md`'s `[Unreleased]`.

**Traps**

- TRIG/CLK reads only channel 1 today: pulses on channel 2 of a poly cable fired nothing (measured).
- Today, with Auto off and the switch at Sync, TRIG/CLK fires nothing: 0 events in 4 s of 10 Hz pulses, against 40 at Trig, 44 with Auto on at Trig and 39 with Auto on at Sync (measured).
- `Port::getPolyVoltage` gives a mono cable's voltage for every channel and 0 V for a channel a poly cable lacks, since `Port::setChannels` clears the channels above the count, and `getNormalPolyVoltage` gives its normal voltage for an unpatched input, which is what **Poly trigger and CV** asks for (read in the Rack SDK's `engine/Port.hpp`).
- Rack's manual asks for a low threshold of about 0.1 V and a high one of about 1 to 2 V (https://vcvrack.com/manual/VoltageStandards), while `dsp::SchmittTrigger` defaults to 0 V and 1 V and goes back to low only at or below its low threshold (read in the Rack SDK's `include/dsp/digital.hpp`).
- With TRIG's low level at 0.01, 0.05, 0.1 or 0.5 V between 10 V pulses, only the first of 10 pulses randomizes today, and at 0 V all 10 do (measured).
- Up to 8 Schmitt triggers run every sample while a poly cable is in TRIG, about 5 to 15 ns per sample, small beside `docs/performance.md`'s figures, and Rack's 4-wide `dsp::TSchmittTrigger<float_4>` may cost less (inferred).
- A session that measures timing runs alone, and the benchmark takes a few minutes.

**Acceptance**

- A mono trigger randomizes every channel's knobs whose Amount is above 0%, a pulse on a poly cable's channel 2 only channel 2's slew and offset, and a channel the cable lacks never triggers: `module-check`.
- Pulses whose low level sits at 0.05 V fire on every pulse: `module-check`.
- The Chance knob at 0% stops every trigger but not PUSH ME, and at 50% passes about half of them within a tolerance, with one draw per trigger channel: core tests and `module-check`.
- Channel N's Chance CV at 0 V stops its knobs, a mono CV drives every channel, a channel a poly CV cable lacks counts as 0%, and an unpatched input as 100%: core tests and `module-check`.
- Channel N's Amount CV scales its knobs' steps, 0 V holding them and 10 V giving the full step: core tests.
- The shapes change only on channel 1's trigger, and take channel 1's CV only with "Shapes follow channel 1" on: `module-check`.
- Rack's Randomize leaves the Chance and Amount knobs unchanged: `module-check`.
- `make quick`, `make core_tests`, `make -C tests/harness golden-check` and `make -C tests/harness module-check` pass, and the benchmark, with old and new builds run alternately and the poly-trigger scenario, has its numbers in `docs/performance.md`.
- Spot check: a 4-channel random gate pattern into TRIG re-rolls channels 1 to 4 each on its own.

#### Not included

- A timer or clock of PolyQuanta's own, as **No built-in clock** says.

### M3g - Assignable CV Inputs on PolyQuanta

- **Status**: ⏳ Planned
- **Goal**: PolyQuanta's MOD 1–4 each modulate the kinds of channel knob ticked in its menu, each by its own depth, per channel from a poly cable and on every channel from a mono one.
- **Depends on**: New Panel Layout, which places MOD 1–4, and Channel Knobs, whose knobs are among the targets.
- **Design**: **Assignable CV inputs** and **CV through the MOD inputs** in `docs/design.md`.

#### Decisions

- MOD 1–4 work as **Assignable CV inputs** says, on PolyQuanta's 8 channels.
- The modulation is a core piece, which PolyQuantaXL's MOD inputs reuse: each input's targets and depths are settings with their JSON in the core, and the engine adds each channel's modulation to its targets' knob values through its per-call struct every sample.
- A modulated value stays within its knob's range.

#### Open questions

- Each target's depth: its unit and range, such as steps per volt for the offset, or a share of the knob's travel per 10 V for every target.
- Whether a modulated Rate that crosses 0 Hz restarts the vibrato, as raising the Rate knob from 0 does (**Vibrato**).

#### Scope

- The core's modulation settings and their JSON, the engine's sum of each input's targets per channel, and the module's menus for each input.
- MOD 1–4 read with `getPolyVoltage(c)` for each of the 8 channels, scaled by their attenuverters.
- Patches save each input's targets and depths.
- Add a scenario with every MOD input patched to the benchmark, and update `docs/performance.md`.
- Update `README.md`, `docs/architecture.md`, `docs/dev-setup.md`'s `module-check` bullets, and `CHANGELOG.md`'s `[Unreleased]`.

#### Traps

- `Port::getPolyVoltage` gives a mono cable's voltage for every channel and 0 V for a channel a poly cable lacks, since `Port::setChannels` clears the channels above the count (read in the Rack SDK's `engine/Port.hpp`), as Rack's polyphony standard asks (https://vcvrack.com/manual/VoltageStandards).
- Modulating a channel's slew time bypasses the `KnobTime` cache, which runs `knobToSec`, a `powf`, only when a knob moves, so modulating all 8 channels adds 8 calls a sample, well under 1% of the budget (inferred).
- Menus write settings on the UI thread while `QuantaEngine::process` reads them, and the `TablePublisher` is the only hand-off that needs ordering, so modulation kept inside the engine adds none (inferred).
- A channel at 0% strength skips and releases its latch, and starts again from its input when raised, so a CV sweeping a channel's strength through 0% re-seeds its latch each time (inferred).
- Limiting a value with `hi::dsp::clamp` takes two calls to `fminf` and `fmaxf` under the plugin's flags, so an inline limit is cheaper, as `TODO.md`'s Engine line says.
- Rack's knobs don't show modulation by themselves (inferred), so the MOD lights are what shows it.

#### Acceptance

- The engine adds each input's depth to each ticked target on each channel: core tests.
- A mono and a poly cable modulate each target by its depth on the right channels, and a poly cable with fewer channels leaves the rest unmodulated: `module-check`.
- Each change in a MOD input's menu is one undo step, named after its item: `module-check`.
- Modulation leaves the saved settings and knob values at their base, and targets and depths come back from a patch: `module-check`.
- The goldens stay unchanged with nothing patched into MOD 1–4: `golden-check`.
- The benchmark, with old and new builds run alternately and every MOD input patched, has its figures in `docs/performance.md`.
- `make quick` and `make core_tests` pass.
- Spot check: a poly LFO into MOD 1, ticked to the offset, moves each voice on its own.

#### Not included

- The global knobs as targets.

### M3h - Vibrato Fades

- **Status**: ⏳ Planned
- **Goal**: A channel's vibrato fades in after its delay and out at a note change, rather than starting and stopping at once.
- **Depends on**: Channel Knobs, whose vibrato knobs the fade works with.
- **Design**: **Vibrato** and the open question **Vibrato fades** in `docs/design.md`.

#### Open questions

- How the fade is set: a knob in the empty fourth place of each block's vibrato row, or slew settings in the Rate and Depth knobs' menus, as **Vibrato fades** in `docs/design.md` asks.
- What fades: the wobble's size after the delay and at a note change, and whether turning the Rate or Depth glides too.

#### Scope

- The fade, as its open questions settle it, in the core's `Vibrato`, with its settings saved in patches.
- Update `README.md`, `docs/architecture.md` and `CHANGELOG.md`'s `[Unreleased]`.

#### Traps

- The vibrato starts at full depth once its delay passes, and restarts its cycle at each note change (read in `src/core/Vibrato.hpp`), so a fade-out at a note change keeps the cycle running through the fade, or the restart jumps (inferred).
- A knob in each block changes the panel, so this milestone comes before New Panel Art.

#### Acceptance

- The wobble's size rises over the fade after the delay and falls at a note change, without a jump: core tests.
- A fade of 0 plays as before: `golden-check` passes unchanged.
- The fade's settings come back from a patch: `module-check`.
- The benchmark, with old and new builds run alternately, has its figures in `docs/performance.md`.
- `make quick` and `make core_tests` pass.
- Spot check: a held note's vibrato swells in.

### M3i - New Panel Art

- **Status**: ⏳ Planned
- **Goal**: PolyQuanta's panel art is drawn over its approved layout, keeping today's background, HI logo and hand-drawn smiley.
- **Depends on**: Poly Triggers and Chance CV, which settles each block's randomize row, and Vibrato Fades, which may add a knob to each block.
- **Design**: **The panel keeps its art**, **The panel's sections** and **Channels grouped on the panel** in `docs/design.md`, and the layout approved in New Panel Layout.

#### Scope

- Draw `res/PolyQuanta.svg` over the approved layout, at its width, with its frames and the chosen lettering, keeping the background, the HI logo and the hand-drawn smiley from today's file, and load it in place of the plain panel, which is deleted.
- Remove the layout's code-drawn labels and frames, and its "Label font ▸" choice with the Layout section.
- Point "Export layout SVG (user folder)" back at `res/PolyQuanta.svg`.
- Replace `res/images/PolyQuanta.png`, the README's panel image, with an image of the new panel.
- Add the new panel's art to `CHANGELOG.md`'s `[Unreleased]` entry for the new panel.

#### Traps

- Rack draws only an SVG's paths, shapes and gradients, never its `<text>` or `<image>` elements (read in the Rack SDK's `dep/include/nanosvg.h`), so every label is converted to paths, as Rack's panel guide asks (https://vcvrack.com/manual/Panel).
- Today's `res/PolyQuanta.svg` is 14 HP, so its background is extended to the new width (inferred).
- Today's `res/PolyQuanta.svg` holds a hidden `components` layer, `display:none`, of component markers at the 12 HP panel's positions, which Rack doesn't draw, so the redraw drops it (read in the file).
- The art is drawn to the layout table's mm constants, which are kept in step with it by hand.
- "Export layout SVG (user folder)", in dev builds only, writes the layout into Rack's user folder, which sessions never touch, so only the developer runs it.

#### Acceptance

- `make quick`, `make core_tests` and `module-check` pass.
- Spot check: in VCV Rack, every knob, button, jack, readout and light sits on its drawn place and label, with each channel's block framed.

#### Release checks

- Manual: in VCV Rack, PolyQuanta's new panel shows each channel's block with its knobs and labels, the global section, and the randomize section's Chance knob and CV inputs.

## v2.4.0 — PolyQuantaXL

PolyQuantaXL, a larger PolyQuanta with per-channel signal chains, assignable CV inputs, input-to-output mixing and scale morph.

### M4a - PolyQuantaXL Layout Module

- **Status**: ⏳ Planned
- **Goal**: PolyQuantaXL is registered in the plugin as a layout module, with its starting jacks, controls, lights and menus in place on a plain panel and doing nothing, for the developer to try in Rack.
- **Depends on**: New Panel Layout, whose grouped layout and randomize section XL's layout starts from.
- **Design**: **PolyQuantaXL**, **Channels grouped on the panel**, **The randomize panel** and **Features shared through the core** in `docs/design.md`.

#### Decisions

- XL starts as a layout module, as `CLAUDE.md`'s override **Layout modules instead of sketches** says, and its feature milestones fill it in.
- The width, jacks, controls and menus planned for XL are starting points: each later milestone's plan is checked against the layout as the developer leaves it.
- XL's module file holds only its Rack wiring: its params and ports, its widget, and which core menus it shows. Its logic is the core's, as **Features shared through the core** says.
- XL's params, ports and lights are grouped by section, with no placeholders, since XL has no older patches to load.
- Nothing of XL's comes back to PolyQuanta in this release, so PolyQuanta's panel and menus stay as the releases before leave them.

#### Open questions

- Which jacks and controls Chord Progressions needs on XL's panel, as **Chord progressions** in `docs/design.md` asks, so the layout places them.
- How XL's layout differs from PolyQuanta's new panel, which has 8 channels in framed blocks with knobs for each channel's settings, a global section and MOD 1–4, as **PolyQuantaXL after PolyQuanta's new panel** in `docs/design.md` asks.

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
- PolyQuanta's controls, jacks and lights as its new panel places them: each channel's controls together, as **Channels grouped on the panel** says, and the randomize section of **The randomize panel**, with IN and OUT as IN A and OUT 1.
- IN B, OUT 2–4, and a poly trigger out for each channel's note changes.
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
- **Depends on**: PolyQuantaXL Layout Module, which registers XL and places its controls.
- **Design**: **PolyQuantaXL** and **Features shared through the core** in `docs/design.md`.

#### Open questions

- Whether a channel's trigger fires when its note changes or when its output starts toward the new note after its strum delay, and whether each note a glide passes through in Slew → Quantize fires one.

#### Slices

| Slice | Status | Delivers |
| --- | --- | --- |
| Shared engine | ⏳ Planned | XL's IN A, OUT 1 and PolyQuanta's controls run the core's engine, settings, menus and patch JSON |
| Note-change triggers | ⏳ Planned | The poly trigger out fires on each channel's note change |

#### Shared engine slice

**Scope**

- XL's `process()` fills `hi::dsp::QuantaEngine`'s per-call struct from IN A and its PolyQuanta controls, and writes OUT 1 and its lights, as PolyQuanta's does.
- XL's settings, menus and patch JSON are the core's, so XL saves and loads every setting PolyQuanta does.
- XL's knobs randomize through the core randomizer, from its PUSH ME, TRIG, Chance and Amount, as PolyQuanta's do.
- IN B, OUT 2–4 and MOD 1–4 do nothing until their milestones.
- A harness program runs XL and PolyQuanta through the golden scenarios and compares XL's channels 1–8 with PolyQuanta's 8, and XL's module check saves and loads every setting.
- The benchmark runs XL too, and `docs/performance.md` gains its figures.
- `README.md` gains a PolyQuantaXL section, `docs/architecture.md` XL's signal path, `docs/dev-setup.md` XL's harness targets, and `CHANGELOG.md` an Added entry.

**Traps**

- The engine's per-sample function, `QuantaEngine::process`, is compiled once, in `src/core/QuantaEngine.cpp`, and both modules call it out of line, so XL and PolyQuanta can't differ by an ulp through inlining.
- PolyQuanta's five global knobs each reach the engine through its per-call struct, as Global Knobs leaves them, so XL fills them from its own knobs the same way.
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

- The engine reports each channel's note changes, and the trigger out sends a trigger on that channel for each.
- The per-channel trigger pulses are a core piece, without Rack, holding each channel's pulse as Rack's `dsp::PulseGenerator` does, so PolyFlux's GATE reuses it.

**Traps**

- Rack's voltage standards give a trigger's level and length (https://vcvrack.com/manual/VoltageStandards).
- Rack's `dsp::PulseGenerator` holds one float of state, the pulse's time left (read in the Rack SDK's `include/dsp/digital.hpp`), and core code can't include Rack.
- Strum delays a channel's output after its input changes note, as **Strum on note changes** says, so the note change and the output's move apart while a strum delay runs.
- A channel at 0% strength skips the latch, as **Raw voices at 0%** says, so it has no note to change (inferred).

**Acceptance**

- A channel's note change gives one trigger on that channel, and a held or gliding note none: core tests of the engine's note changes and the pulses, and XL's module check for the output.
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
- **Depends on**: PolyQuantaXL on the Shared Engine, whose engine the MOD inputs modulate, and Assignable CV Inputs on PolyQuanta, whose core modulation XL's MOD inputs use.
- **Design**: **Assignable CV inputs** in `docs/design.md`, and the Decisions of Assignable CV Inputs on PolyQuanta.

#### Scope

- XL's MOD 1–4 use the core modulation that Assignable CV Inputs on PolyQuanta builds, with each input's menu of targets and depths, its attenuverter and its light, on XL's 16 channels.
- XL's patches save each input's targets and depths.

#### Traps

- Modulating a channel's slew time bypasses the `KnobTime` cache, which runs `knobToSec`, a `powf`, only when a knob moves, so modulating all 16 channels adds 16 calls a sample: 16 times `docs/performance.md`'s `knobToSec` cost, well under 1% of the budget (inferred).

#### Acceptance

- A poly cable modulates each of XL's 16 channels by its own channel, and a mono cable every channel: XL's module check.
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

- A session draws `res/PolyQuantaXL.svg` over the layout's positions, in the lettering and look of PolyQuanta's new panel, with a label for every control and jack, replacing the placeholder, and loads it in place of the plain panel.
- The layout's code-drawn labels go.
- `README.md` gains XL's panel image.

#### Traps

- Rack draws only an SVG's paths, shapes and gradients, never its `<text>` or `<image>` elements (read in the Rack SDK's `dep/include/nanosvg.h`), so every label is converted to paths, as Rack's panel guide asks (https://vcvrack.com/manual/Panel).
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
- **Depends on**: New Panel Layout and PolyQuantaXL Layout Module, whose randomize section and second-module plumbing PolyFlux's layout uses.
- **Design**: **PolyFlux**, **Channels grouped on the panel**, **The randomize panel** and **Features shared through the core** in `docs/design.md`.

#### Decisions

- PolyFlux starts as a layout module, as `CLAUDE.md`'s override **Layout modules instead of sketches** says, and its feature milestones fill it in.
- The width, jacks, controls and menus planned for PolyFlux are starting points: each later milestone's plan is checked against the layout as the developer leaves it.
- PolyFlux's module file holds only its Rack wiring: its params and ports, its widget, and which core menus it shows. Its logic is the core's, as **Features shared through the core** says.
- PolyFlux's params, ports and lights are grouped by section, with no placeholders, since PolyFlux has no older patches to load.
- Its slug is `PolyFlux`.

#### Scope

- `plugin.json` gains PolyFlux's entry with the slug `PolyFlux`, its name, description and the tags "Clock generator", "Low-frequency oscillator", "Sequencer", "Random", "Polyphonic" and "Sample and hold", added with the SDK's `helper.py createmodule` as `docs/dev-setup.md`'s "Adding a module" section says.
- `src/plugin.cpp` and `src/plugin.hpp` register `modelPolyFlux`, from a new `src/PolyFlux.cpp`, and the harness builds and links it into every harness program.
- A plain panel, starting at 20 HP, whose width the developer settles between 16 and 24 HP on it.
- Each channel's ratio knob, Probability knob, light and ratio readout, together as **Channels grouped on the panel** says.
- The Tempo knob, the RUN button with its light, and the Length, Spread, Shape, Range and Mutate knobs.
- The randomize section of **The randomize panel**: PUSH ME, the Amount and Chance knobs, TRIG, and the Amount and Chance CV inputs.
- MOD 1 and 2, each with an attenuverter and a light.
- The CLOCK and RESET inputs, the GATE, LFO and STEP poly outputs, and the CLOCK and RESET outputs.
- PolyFlux's menus in place, ticking and showing their settings without effect: Channels, from 1 to 16; the LFO's range, ±5 V or 0–10 V; the loop length; each knob's Randomize section, with "Apply to ▸" and the sets of **Channel sets**; and each MOD input's targets and depths.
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
- PolyQuanta's new panel frames each of its 8 channels in a block of its own, 4 columns of 2 rows at 32 HP (**Channels grouped on the panel**), which 16 channels of PolyFlux's would need about twice the room for (inferred).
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
- **Depends on**: PolyFlux Layout Module, which registers PolyFlux and places its controls, and PolyQuantaXL on the Shared Engine, whose core per-channel pulses GATE uses.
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

- Poly Triggers and Chance CV removes PolyQuanta's free timer, clock measurement, ratios and scheduler, `hi::dsp::rndtime` with its core tests, and `RandomTimeQuantity`.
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
- Spot check: PolyFlux's GATE into PolyQuanta's TRIG re-rolls each voice on its own ratio.

### M5c1 - Chance on Every Pulse

- **Status**: ⏳ Planned
- **Goal**: Each of PolyFlux's channels passes each pulse by its Probability knob, and PUSH ME, TRIG, Amount and Chance re-roll its ratio and Probability knobs within their ranges, through the core randomizer.
- **Depends on**: Clocks and Gates, whose pulses this thins.
- **Design**: **Probability per pulse**, **Randomize per knob**, **Two chance gates**, **PUSH ME always randomizes** and **Rack's Randomize follows the Amounts** in `docs/design.md`.

#### Scope

- A draw for each channel's pulse, from the core randomizer's generator, which the module seeds from Rack's random numbers, so only the pulses that pass reach GATE and STEP.
- Each ratio and Probability knob's Randomize section, with "Apply to ▸" and the sets of **Channel sets**, from the core's menus.
- A ratio knob's range is in whole ratio positions, as an offset knob's is in whole steps of the tuning.
- The randomize section re-rolls each knob whose Amount is above 0%, as it does on PolyQuanta, and Rack's Randomize follows the Amounts.
- PolyFlux's patches save each knob's randomize settings.

#### Traps

- The randomizer rounds an offset range to whole steps, bouncing within half a step past each end so every step is equally likely, and a ratio range in whole positions takes the same rule unchanged (inferred).
- Rack's default `Module::onRandomize` randomizes every param, so PolyFlux overrides it, as PolyQuanta does (read in the Rack SDK's `engine/Module.hpp`).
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
- **Depends on**: Clocks and Gates, whose phases the waves follow.
- **Design**: **One clock, three outputs** and **LFO shapes and spread** in `docs/design.md`.

#### Scope

- The core `Oscillator` (`src/core/Oscillator.hpp`) grows into one that the vibrato and the LFO share: the vibrato's sine, and the LFO's sine, triangle, ramps and square, each read from a channel's phase.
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
- **Depends on**: LFOs and Random Sequences, whose Spread and Mutate are among the targets, and Assignable CV Inputs on PolyQuanta, whose core this reuses.
- **Design**: **PolyFlux** and **Assignable CV inputs** in `docs/design.md`.

#### Scope

- MOD 1 and 2 use the core of Assignable CV Inputs on PolyQuanta: each input's menu ticks its targets and sets a depth for each, its attenuverter scales the whole input, and its light shows it.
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

- A session draws `res/PolyFlux.svg` over the layout's positions, in the lettering and look of PolyQuanta's new panel, with a label for every control and jack, and loads it in place of the plain panel.
- The layout's code-drawn labels go.
- `README.md` gains PolyFlux's panel image.

#### Traps

- Rack draws only an SVG's paths, shapes and gradients, never its `<text>` or `<image>` elements (read in the Rack SDK's `dep/include/nanosvg.h`), so every label is converted to paths, as Rack's panel guide asks (https://vcvrack.com/manual/Panel).
- The art is drawn to the widget's mm constants, which are kept in step with it by hand.

#### Acceptance

- `make quick` and PolyFlux's module check pass.
- Spot check: in VCV Rack, every knob, button, jack, readout and light of PolyFlux's sits on its drawn place and label.

#### Release checks

- Manual: PolyFlux loads from the release's Linux and Windows packages, and its panel reads clearly at Rack's 100% zoom.
