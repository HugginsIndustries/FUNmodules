# FUNmodules Milestones

Planned work, release by release, with each milestone's scope, acceptance criteria, and evidence. Its format and upkeep rules are in the tracker skill.

## v2.3.0 — Expressive Voices 2: Electric Boogaloo

PolyQuanta's new 8-channel panel, with each channel's settings on its own knobs, CV for every knob, lit displays and knob rings in each channel's color, a gate on each note change, and a resizable Blank panel.

### M3h - Blank Panel

- **Status**: ⏳ Planned
- **Goal**: FUNmodules gains Blank, a plain panel resizable from 1 HP, and every module shares one theme system, with each module's pick and a plugin-wide default, and one rule for placing its screws.
- **Design**: **Blank panel**, **Panel theme**, **Panel screws** and **Initialize** in `docs/design.md`.

#### Decisions

- The developer settled the design, asked as one numbered set: "1 - a / 2 - a / 3 - b, 1 HP so you can easily insert it into a 1 HP gap without having to resize and drag it in. / 4 - a".
  - 1: the plugin's default starts as Orange (**Panel theme**).
  - 2: the module is named Blank in Rack's module browser, with the slug `Blank`, which can't change once released.
  - 3, not the recommendation of 4 HP: a new Blank is 1 HP wide (**Blank panel**).
  - 4: Initialize returns a module's theme to Default and keeps a Blank's width (**Initialize**).
- The theme, the plugin's default and the screws are shared code in `src/core/ui`, which PolyQuanta, Blank and the module template use, so every later module starts with them: a module's pick saved with its patch, the plugin's default kept in Rack's settings through the plugin's settings callbacks, the "Theme ▸" submenu built from the shared `hi::ui::menu` items, and each screw's place worked out from the panel's width in HP.
- Saving each module's theme changes patch JSON, so the work starts with the read-only report `CLAUDE.md`'s For the advisor asks for there.
- Blank is built whole in this milestone, since it has no controls to lay out, so the layout module `CLAUDE.md`'s **Layout modules instead of sketches** asks for would be Blank itself.

#### Scope

- The shared theme: each module's pick, Default, Orange, Dark or Auto, saved with the patch, the plugin's default, Orange, Dark or Auto, saved in Rack's settings, and the "Theme ▸" submenu listing both, as **Panel theme** says, in place of PolyQuanta's widget-owned `PolyQuantaPanelChoices`.
- The shared screw rule, as **Panel screws** says, placing PolyQuanta's screws 1 HP in from its side edges.
- Blank: a new module registered in `plugin.json`, its width saved with the patch and resized by dragging either edge, a whole HP at a time, as one undo step, and drawn in its theme with its screws.
- The module template, `template/`, using the shared theme and screws.
- Update `README.md`, `docs/architecture.md`, `docs/dev-setup.md`'s `module-check` bullets, `src/core/ui/README.md`, `tests/README.md` and `CHANGELOG.md`'s `[Unreleased]`.

#### Traps

- The theme is the widget's `PolyQuantaPanelChoices`, which a module has no access to (read in `src/PolyQuanta.cpp`), so saving it moves it into the module, where `dataToJson` and `dataFromJson` reach it, and the widget reads it from there, or the plugin's default in the module browser, which has no module.
- A preset the PRESET box saves leaves out the pick by `dropNonPresetKeys`'s list (`src/core/SettingsJson.cpp`), so the theme's key goes in that list too, or a preset holds the theme and its fingerprint follows it, as **Presets of its own** says.
- Rack 2 keeps a plugin's own settings in `settings["pluginSettings"][pluginSlug]` through the plugin's `settingsToJson` and `settingsFromJson`, and calls `settingsFromJson` only once that property exists (read in the Rack SDK's `include/plugin/callbacks.hpp`), so the default holds Orange until the user first picks one.
- Rack's settings file is in its user folder, which sessions never read or write, as `CLAUDE.md` says, so tests call the settings callbacks directly.
- Auto follows `rack::settings::preferDarkPanels` (read in `src/core/ui/PanelLayout.cpp`'s `shownTheme`).
- Rack drags a module from any part of its panel that no child widget takes, so a 1 HP Blank, 15 px wide, needs its resize handles to leave room to drag it by (inferred).
- A panel drawn through a framebuffer is drawn into one texture of its size at the rack's zoom, which a very wide Blank at high zoom could take past the graphics card's limit, so how Blank draws its background decides how wide it can be shown (inferred).
- Each screw's place being on a whole HP is what puts it over a rail hole, so a Blank's screws follow its width as it's resized (inferred).

#### Acceptance

- A module's theme pick is one undo step, a saved patch loads in its pick, and a preset saved from the PRESET box leaves the pick out: `module-check`.
- A module on Default shows the plugin's default, and follows a change of it made from any module's menu: `module-check`.
- The plugin's default goes through the settings callbacks and back, and is Orange without them: core tests or `module-check`.
- Initialize returns the pick to Default and keeps a Blank's width: `module-check`.
- The screws' places for panels of 1, 2, 8, 9, 13, 14 and 48 HP follow **Panel screws**: core tests.
- A new Blank is 1 HP, a resize moves its width a whole HP at a time from 1 HP as one undo step, and a patch saves its width: `module-check`.
- The patch golden gains only the theme's key in each save: `make -C tests/harness golden-check`.
- `make quick` and `make core_tests` pass.
- Spot check: the developer adds a Blank, drags it wider, then picks "Default to Dark" on PolyQuanta, and both panels turn dark.

#### Release checks

- Manual: in VCV Rack, a Blank drops in at 1 HP, resizes from either edge, and follows the plugin's default theme along with PolyQuanta.

### M3i - Lit Displays and Knob Rings

- **Status**: ⏳ Planned
- **Goal**: PolyQuanta's text displays and knob rings light up as Rack's lights do, each channel in a color picked from its name box, in shared styles every later module uses.
- **Depends on**: Blank Panel, whose shared panel code in `src/core/ui` this milestone's styles join, in files both change.
- **Design**: **Lit displays**, **Knob rings**, **Global strip**, **Presets of its own** and **Initialize** in `docs/design.md`.

#### Decisions

- The developer asked for it after testing Blank, as the next milestone in this release:
  - "all the text displays (channel names, settings strip on top) should illuminate like the per-channel output readings. ideally using a shared style, possibly with the ability to select color for each channel/display. default orange. with white, green, and red options to start with."
  - "if possible, also make the knob arcs into light strips. change the grey dots to a black strip. then the knobs setting becomes white light, with the CV display using the channels color. default color should be orange to match the panel. should work with racks light bloom setting."
  - "the shared styles go into the core for reuse on other modules."
- The developer settled where the colors are picked and what a preset holds, asked as one numbered set: "3 - probably option a / 4 - probably option a for now."
  - 3: each channel has one color, picked from its name box's menu, which lights its name, its readout and its knobs' CV light, and the global strip has its own, picked in the module menu's Panel section (**Lit displays**).
  - 4: a preset holds the channels' colors with their names, and leaves out the strip's color with the theme (**Presets of its own**).
- The developer pointed out that a White channel's CV light can't show over the setting's white: "it would have to basically control the white illumination directly since you couldn't overlay the white over white when the CV reduces the set value." Of the options, the developer picked "1 - a": on a White channel, the strip is lit white from the knob's zero to where CV moves it (**Knob rings**).
  - The same overlap hides every color's CV light, since a light over white shows white, so every ring lights each part of its strip once: the channel's color between the setting and where CV moves it, and white on the rest from the zero to the setting (**Knob rings**).
- First passes for the developer to judge in VCV Rack: the lit text has no glow; the shades of White, Green and Red; and the menu labels "Color ▸" and "Strip color ▸".
- The shared styles go in `src/core/ui`, and the colors and anything else pure in `src/core`, where core tests reach them: the lit text, the colors and their menu, and the light strip.
- Saving the colors changes patch JSON, so the work starts with the read-only report `CLAUDE.md`'s For the advisor asks for there.

#### Scope

- Lit text in its color for each channel's name box and readout and the global strip's four boxes, the name box's text, cursor and selection while it's typed in included.
- Each channel's color and the strip's color, saved with the patch, with their menus, as **Lit displays** says, and kept by presets and reset by Initialize as **Presets of its own** and **Initialize** say.
- Each knob's ring as a light strip, glowing by Rack's Light bloom, as **Knob rings** says.
- The shipped presets remade with the `presets` target, so each holds the channels' colors.
- Update `docs/architecture.md`, `src/core/ui/README.md`, `tests/README.md`, `README.md` where it describes the panel, and `CHANGELOG.md`'s `[Unreleased]` entry for the new panel.

#### Traps

- Rack draws each module's light layer, layer 1, at full brightness however far the room is dimmed, which is how the readouts' text stays lit today while their boxes, drawn in `draw`, dim with the panel (read in `src/PolyQuanta.cpp`'s `CentsDisplay`).
- The name box is Rack's `ui::TextField`, which draws its text, cursor and selection in its own `draw` (inferred), so lighting it moves that drawing to the light layer while its editing stays as it is.
- Rack's lights draw their glow in `drawHalo`, scaled by `settings::haloBrightness`, skipped while drawn into a framebuffer such as the module browser's, and blended with `NVG_ONE_MINUS_DST_COLOR, NVG_ONE` (Rack 2.6.6's https://github.com/VCVRack/Rack/blob/v2.6.6/src/app/LightWidget.cpp), so the strip's glow follows the same rules to match them.
- The ring's colors are named functions today, `ringDotGrey`, `ringSettingGrey` and `ringCvOrange` in `src/core/ui/PanelLayout.hpp`, which the light strip replaces, so they're renamed or removed with their callers.
- A knob's ring reads its CV on the UI thread each frame (read in `src/PolyQuanta.cpp`), and its channel's color is read there too, so nothing new crosses to the audio thread.
- A preset saved from the PRESET box drops the keys in `dropNonPresetKeys`'s list (`src/core/SettingsJson.cpp`), so the strip's color key goes in that list and the channels' colors stay out of it, and the preset fingerprint follows the channels' colors.
- The shipped presets hold each setting by its key, so they're remade with the `presets` target once the colors' keys exist, as `CLAUDE.md` says.

#### Acceptance

- Each display and ring draws in its channel's color, or the strip's, and a new module's are Orange: `module-check`.
- Each color pick is one undo step, a saved patch loads its colors, Initialize returns them to Orange, and a preset saved from the PRESET box holds the channels' colors and leaves out the strip's: `module-check`.
- The ring's setting and CV arcs keep their places: the existing ring tests pass.
- A ring lights white from the zero to the setting less the CV's stretch and its channel's color on the CV's stretch, raising and lowering the value, and on a White channel white from the zero to where CV moves it: `module-check`.
- The patch golden gains only the colors' keys: `make -C tests/harness golden-check`.
- `make -C tests/harness presets` writes files identical to the committed `presets/PolyQuanta/`.
- `make quick` and `make core_tests` pass.
- Spot check: the developer turns Room brightness down in Rack's View menu and sees the names, the strip and the rings stay lit, then picks a color from a channel's name box and sees its name, readout and CV light take it.

#### Release checks

- Manual: in VCV Rack, with the room dimmed, PolyQuanta's displays and knob rings stay lit, each channel's in its color.

### M3j - Tweaks and Shipped Presets

- **Status**: ⏳ Planned
- **Goal**: PolyQuanta gets the tweaks the developer asks for after playing it, and its shipped presets are tuned by ear.
- **Starts when**: Once the developer has played the new PolyQuanta and has a list of tweaks.
- **Design**: **Presets of its own** in `docs/design.md`.

#### Decisions

- This milestone is open: each tweak is settled with the developer as it comes up, added to this entry's Scope with its acceptance before it's built, and recorded in `docs/design.md` when it changes a lasting decision.
- The developer tunes the shipped presets in VCV Rack, and the session carries each change into the presets table the harness's `presets` target writes them from, so the target reproduces the files that are copied into `presets/PolyQuanta/` (**Presets of its own**).

#### Scope

- The tweaks the developer lists after playing the module, each added here as it's settled.
- The shipped presets tuned by ear, with presets added or dropped as the developer decides, in the table in `tests/harness/shipped_presets.cpp`.
- Named scales for the tunings that lack them, if the developer picks some, from `TODO.md`'s ongoing line on named scales, which stays there.
- Update the docs each change touches, and `CHANGELOG.md`'s `[Unreleased]`.

#### Traps

- A preset the developer saves in VCV Rack goes to Rack's user folder, which sessions never read, as `CLAUDE.md` says, so the developer copies each tuned file into the scratch folder, or gives its values, for the session to carry into the table.
- The shipped presets hold each knob by its param's id and each setting by its key, so a tweak that changes an id or a key remakes them with the `presets` target, as `CLAUDE.md` says.

#### Acceptance

- The shipped presets load and play: `module-check`.
- `make -C tests/harness presets` writes files identical to the committed `presets/PolyQuanta/`: a diff of its output against them.
- Each tweak meets the acceptance added with it to this entry.
- `make quick`, `make core_tests`, `make -C tests/harness golden-check` and `make -C tests/harness module-check` pass.
- Spot check: the developer steps through the shipped presets with the PRESET box's ▶ and approves how each plays.

### M3k - New Panel Art

- **Status**: ⏳ Planned
- **Goal**: PolyQuanta's finished panel gets its final look pass: the README's panel image, and the polish the developer asks for once every control works.
- **Design**: **Title between the screws**, **Panel theme**, **Global strip**, **Labels drawn by the module**, **The panel's sections** and **Channels grouped on the panel** in `docs/design.md`, and the layout approved in New Panel Layout.

#### Scope

- The look changes the developer asks for after living with the panel, such as label sizes, colours, spacing or the title, in the layout table's constants.
- Replace `res/images/PolyQuanta.png`, the README's panel image, with an image of the new panel.
- Add any look change users would notice to `CHANGELOG.md`'s `[Unreleased]` entry for the new panel.

#### Traps

- Rack draws only an SVG's paths, shapes and gradients, never its `<text>` or `<image>` elements (read in the Rack SDK's `dep/include/nanosvg.h`), so any lettering added to the art is converted to paths, as Rack's panel guide asks (https://vcvrack.com/manual/Panel).
- Labels, sections, the title, the strip's boxes and its arrows are drawn by the module from the layout table, and the panel SVGs hold only a plain background (read in `src/PolyQuanta.cpp`).
- "Export layout SVG (user folder)", in dev builds only, writes the layout into Rack's user folder, which sessions never touch, so only the developer runs it.

#### Acceptance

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
- **Depends on**: PolyQuantaXL Layout Module, which registers XL and places its controls.
- **Design**: **PolyQuantaXL** and **Features shared through the core** in `docs/design.md`.

#### Open questions

- Whether XL's trigger out fires as PolyQuanta's CHANGES does (**Change gates**).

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

- The trigger out sends a trigger on each channel for each note change the engine reports, through the core's gates, both of which Change Gates builds.

**Traps**

- Change Gates reports the note changes and holds the gates for every channel the core has, `kChannelCount`, 16, while PolyQuanta plays 8 (inferred).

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

- Each channel's menu picks its signal chain, Slew → Quantize or Quantize → Slew, and turns its strum on or off.
- XL's "Apply to ▸" submenus, from the core's batch helper, offer 1–8, 9–16 and Ticked channels besides All, Odd, Even and each other channel, and a Channels submenu in XL's main menu ticks the channels, as **Channel sets** says. PolyQuanta's keep All, Odd, Even and each other channel.
- The engine branches per channel where it now branches once, and PolyQuanta passes its one chain to every channel.
- XL's patches save each channel's chain and strum switch, and the ticked channels.

#### Traps

- PolyQuanta's signal chain is module-wide, saved as `quantizerPos`.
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
- **Depends on**: PolyQuantaXL on the Shared Engine, whose engine the MOD inputs modulate.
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
- **Goal**: PolyQuantaXL's routing can be randomized on a trigger.
- **Depends on**: Mixing Inputs to Outputs, whose channel maps this randomizes.
- **Design**: **Randomized routing** in `docs/design.md`.

#### Open questions

- Its form, which follows the mixing model, such as a trigger that shuffles the channels across the outputs, or a chance per channel of taking IN B instead of IN A on each trigger, and which jack triggers it.

#### Scope

- Randomized routing as settled, its randomizing built from scratch in the core to **Randomized routing**, as **Features shared through the core** says.
- XL's patches save its settings.

#### Traps

- Core code can't include Rack, and the engine takes the module's random generator, Rack's `rack::random::uniform`, for Random strum, which the core tests give a fixed one (read in `src/core/QuantaEngine.hpp` and `src/core/Strum.hpp`).

#### Acceptance

- With a fixed generator, the channels are routed as expected on each trigger: core tests.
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
- **Depends on**: PolyFlux Layout Module, which registers PolyFlux and places its controls.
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
- GATE carries each channel's pulses, through the core's per-channel gates, as 10 V gates whose length is Length's share of the channel's period, down to 1 ms triggers.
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
- **Goal**: Each of PolyFlux's channels passes each pulse by its Probability knob, and, if **PolyFlux's randomize section** keeps one, PUSH ME, TRIG, Amount and Chance re-roll its ratio and Probability knobs within their ranges.
- **Depends on**: Clocks and Gates, whose pulses this thins.
- **Design**: **Probability per pulse**, **Randomize per knob**, **Two chance gates**, **PUSH ME always randomizes**, **Rack's Randomize follows the Amounts** and **PolyFlux's randomize section** in `docs/design.md`.

#### Decisions

- Its randomize parts, each knob's Randomize section, the re-rolls and Rack's Randomize following the Amounts, are built only if **PolyFlux's randomize section** keeps a randomize section; otherwise this milestone is the chance on every pulse alone.

#### Scope

- A draw for each channel's pulse, built from scratch in the core, so only the pulses that pass reach GATE and STEP. It draws from the module's generator, Rack's random numbers, passed in as the engine's Random strum takes it, with a fixed one in core tests, as Randomized Routing's Traps say.
- Each ratio and Probability knob's Randomize section, with "Apply to ▸" and the sets of **Channel sets**, built from scratch in the core's menus to **Randomize per knob**.
- A ratio knob's range is in whole ratio positions.
- The randomize section re-rolls each knob whose Amount is above 0%, and Rack's Randomize follows the Amounts.
- PolyFlux's patches save each knob's randomize settings.

#### Traps

- A range of whole ratio positions gives each position an equal chance only when a step bounces within half a position past each end before it rounds (inferred).
- Rack's default `Module::onRandomize` gives every bounded param whose `randomizeEnabled` is true a fresh value, a snapped one a whole value, so PolyFlux overrides it to follow the Amounts (read in Rack 2.6.6's https://github.com/VCVRack/Rack/blob/v2.6.6/src/engine/Module.cpp and src/engine/ParamQuantity.cpp).
- The harness programs call `rack::random::init()` (read in `tests/harness/rack_context.cpp`), which seeds Rack's random numbers anew each run (inferred), so PolyFlux's module check seeds them itself before its randomize cases.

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

- A core looping random sequence: each channel's loop of up to 16 values in fixed arrays, its length from the menu, Mutate's chance for each step, and Range in volts, drawing from Chance on Every Pulse's generator.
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
