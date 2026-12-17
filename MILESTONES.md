# FUNmodules Milestones

Planned work, release by release, with each milestone's scope, acceptance criteria, and evidence. Its format and upkeep rules are in the tracker skill.

## v2.3.0 — Expressive Voices 2: Electric Boogaloo

PolyQuanta's new 8-channel panel, with knobs, CV, colors and a change gate for each channel, readouts in Hertz or cents, MOS scales and a reference pitch for every tuning, and a resizable Blank panel.

### M3m - Theme Files

- **Status**: 🚧 In Progress
- **Goal**: The plugin's own themes ship as theme files and users' theme files list beside them, so anyone ships and shares a theme without a code change.
- **Design**: **Themes users build**, **Panel theme**, **Rainbow theme**, **Component art** and **Lit displays** in `docs/design.md`.

#### Decisions

- The plugin's own themes ship as theme files, and users load theirs as theme files too, so the developer and anyone else share and ship themes without touching code (**Themes users build**; the developer's: "definitely the ability to save themes as files. so both me and anyone else could build their own themes and share/ship them without touching any code.").
- Theme files are a milestone of their own, apart from Panel Design (the developer's: "a, but in it's own milestone"). It builds the proposal in `artifacts/scratch/panel-design/theme-files/proposal.md` as the developer's answers below change it, the shipped theme files and users' themes, and Theme Builder builds its builder, split from it (the developer's: "1 is fine for now, the theme files will likely change with the builder milestone but that's fine.").
- A theme file names its colors by the nine panel colors' words, never by hex values, since every component color is shaded SVG art (**Themes users build**; the developer's: "a").
- A theme file's picks for single parts are keyed by the module's slug and the part's label, as the builder lists them (**Themes users build**; the developer's: "a is probably fine for now. it might change once there are a few modules.").
- A theme file's picks for single parts are read, checked and written here, and drawn once Theme Builder settles how its parts are labelled (the developer's: "1 is fine for now, the theme files will likely change with the builder milestone but that's fine.").
- Nothing reads older theme files' formats until the full release, so the format can change while it settles (the developer's: "we don't have to worry about supporting old theme files yet.").
- A theme file is JSON, with `.json` as its extension (**Themes users build**; the developer's: "a").
- A module whose theme file is missing shows the plugin default's color, and its menu marks the theme missing, rather than a patch holding a copy of each theme (**Themes users build**; the developer's: "a").

#### Slices

| Slice | Status | Delivers |
| --- | --- | --- |
| Shipped theme files | ✅ Complete | The plugin's nine themes as theme files in `res/themes/`, read at its start in place of the themes in code, each looking as it does now |
| User themes | ⏳ Planned | Users' theme files in Rack's user folder, listed in "Color ▸", "Import theme file…", and a missing theme's fallback |

#### Shipped theme files slice

**Scope**

- `res/themes/`, one theme file for each of White, Red, Orange, Yellow, Green, Blue, Indigo, Violet and Rainbow, each spelling out its Light and Dark looks as the themes in code draw them, and `res/themes/index.json`, listing them in the order "Color ▸" shows them, so a new theme is a file and a line there (**Themes users build**).
- A theme file holds:
  - `name`, which the menus show;
  - `light` and `dark`, each a `panel` and a `silkscreen` paint, one of the nine colors' words or `"arch"`, and its component picks, by group, `knobs`, `inputs`, `outputs`, `screws` and `screwCorners`, and by single part under `modules`, by the module's slug and the part's label;
  - `arch`, while either look paints one: its `shape`, `"arch"`, the shape in `src/core/PanelArch.*`, and its seven `bands`, outermost first, each a color's word but Black's, each band's display color the display color of its name;
  - `match`, the display color Match theme lights in, in Light and Dark alike, one of the eight display colors' words or `"arch"` for each display's band's.
- A theme's id is its file's name without `.json`, so the shipped themes keep today's words, such as `orange` and `rainbow`, and a patch's `"themeColor"` and Rack's settings' `"defaultThemeColor"` keep naming them.
- A Rack-free reader and writer in `src/core`, through jansson.
- `ThemeColor` gives way to a theme's id through `PanelTheme`, `LitColors`, `SettingsJson`, `PanelMenus`, `PanelLayout`, `PanelExport`, PolyQuanta's widget and the panel preview, and `themeLook`, `themePaint` and `themeDisplayColor` read the loaded themes.
- The plugin reads the shipped themes once, at its start, before the module browser draws a preview.
- The nine panel colors and their component SVGs, the eight display colors, the arch's shape, the rules every theme draws by (**Panel theme**, **Rainbow theme**, **Component art**) and Orange in Auto as the plugin's first default stay in code.
- The move leaves the theme code cleaner in two ways:
  - one mapping from a theme to its colors, where `themeDisplayColor` in `src/core/LitColors.cpp` repeats `themePaint`'s switch on `ThemeColor`;
  - a one-way dependency between the arch and the display colors, where `PanelArch.hpp` includes `LitColors.hpp` for each band's display color and `LitColors.cpp` includes `PanelArch.hpp` for Match theme's band.
- Users see no change.

**Traps**

- The core tests already link jansson, through `tests/Makefile`'s `LDLIBS`, so the reader builds without Rack.
- The package already carries `res/`, through the Makefile's `DISTRIBUTABLES`, so `res/themes/` ships with no Makefile change.
- A preset the PRESET box saves leaves the theme out (`dropNonPresetKeys`), so the shipped presets don't change.

**Acceptance**

- Each shipped file gives the look, the components' colors and Match theme's colors the theme in code gives, in Light and Dark, before that code goes: `make core_tests`.
- A file that doesn't parse, lacks a look or names an unknown color is refused: `make core_tests`.
- A patch's and Rack's settings' theme words recall the same themes as before: `make core_tests`.
- "Color ▸" and "Default color ▸" list the shipped themes in the index's order: `module-check`.
- `make quick`, `make core_tests`, `make -C tests/harness golden-check`, `module-check` and `check-docs.ps1` pass.

**Evidence**

- Measured 2026-12-16 on the CachyOS desktop. The developer doesn't test this slice, since users see no change, so the version stays as it was.
- `testShippedThemes` in `tests/ThemeFilesTests.cpp` locks each shipped file to a table in the test: its id and name in `index.json`'s order, its Light and Dark looks, its components' colors by role, no picks, and Match theme's color over every band.
  - Before the themes in code went, a second test compared each file with them, and both passed. With Orange's Dark look, Blue's Match theme and Rainbow's bands changed in their files, both failed, 13 checks in all (`artifacts/scratch/shipped-theme-files/lock-test-fails-on-wrong-files.txt`), and passed again with the files restored. The comparison then went with the code it read.
- `testRefusals` refuses each kind of file the reader turns away, with its reason, among them a file that isn't JSON, one without a look, and one naming an unknown color, and leaves a key it doesn't know out. `testRoundTrip` and `testLoading` check the writer and the index's loading.
- `testPanelTheme` and `testDefaultTheme` in `tests/PatchJsonTests.cpp` load "default" and each of the nine ids, with each mode, from a patch and from Rack's settings, and save each again as the same words; "purple", an empty word and the old capitalized words keep the pick.
  - With `themeFromWord` taking any word and `themeWord` saving Default's empty id, they failed in 10 checks of each build (`artifacts/scratch/shipped-theme-files/break-theme-words.txt`).
- `checkThemePicks` in `module_check` checks "Color ▸" and "Default color ▸" list `index.json`'s nine themes by their files' names, in its order, and that the plugin's start read all nine. With `init` reading a missing folder, `module-check` failed (`artifacts/scratch/shipped-theme-files/break-init-load.txt`).
- Users see no change: `make -C tests/harness preview`, run on this branch and on a copy of main, drew all 22 panel SVGs and their PNGs byte-identical (`artifacts/scratch/shipped-theme-files/notes.md`), and `patch_goldens.txt` is unchanged.
- Differences from the Scope:
  - `themePaint` went rather than reading the loaded themes, since `themeLook` gives a theme's two paints from its file, and `ArchColors` and `kRainbowArch` went from `PanelArch`, which keeps the shape alone; a `Paint` holds an arch's bands by value, so nothing points into a theme read.
  - `ScrewCorner` moved into `src/core/PanelScrews.hpp`, so a theme file's `screwCorners` and the panel share one order.
  - A theme file's group picks are drawn, under the theme builder's picks. Its picks for single parts, under `modules`, are read, checked and written, and drawn in Theme Builder, which settles how a module's parts are labelled.
  - `checkThemeFilePicks` in `module_check` checks a theme file's group picks color the knobs, jacks and screws in their look, a corner's screw over every screw's, under the builder's picks, and a single part's pick isn't drawn. With the panel ignoring the theme's picks, it failed in 3 checks (`artifacts/scratch/shipped-theme-files/break-theme-picks.txt`).
- The review's fixes:
  - The plugin reads and writes every file through Rack, `src/core/ui/RackFiles.*`, which takes a path as UTF-8 on Windows too, where jansson's file functions and the standard library's take Windows's code page: the theme files, the PRESET box's recall and save, and the layout export, and the Scala import and the export's art read, which called Rack's own function, share it. `checkFilesOpenThroughRack` in `module_check` failed on the eight places before the fix (`artifacts/scratch/shipped-theme-files/files-scan-before-fix.txt`) and passes after, and it catches `freopen` and `filebuf` too, failing on each in a planted comment (`artifacts/scratch/shipped-theme-files/scan-widened-before-fix.txt`).
  - `make -C tests/harness presets` writes the 15 shipped presets identical to `presets/PolyQuanta/` but for each one's plugin version line (`artifacts/scratch/shipped-theme-files/notes.md`), so a save through Rack writes the same bytes.
  - `ThemeLibrary` holds the themes read and every lookup of them, and `ThemeFiles` the format alone, reading and writing text. `DisplayColors` moved out of `LitColors`, since it resolves Match theme through the library, so `PanelTheme` and `LitColors` depend on neither.
  - `shipped_presets` starts the plugin with its folder the repo, so it reads the shipped themes, as `module_check` and `panel_preview` do.
- `make quick` with no warnings, `make core_tests`, `make -C tests/harness golden-check`, `module-check`, `check-docs.ps1` and the milestone checker pass. No benchmark: no `process()` changed.
- Docs updated: `docs/architecture.md`, `docs/design.md`, `docs/dev-setup.md`, `src/core/ui/README.md`, `tests/README.md` and `template/README.md`.

#### User themes slice

**Scope**

- Users' theme files in `<Rack user folder>/FUNmodules/themes/`, through Rack's `asset::user`, beside the layout export's `FUNmodules/overlays/` (**Themes users build**).
- "Color ▸" and "Default color ▸" list them after the shipped themes, by name, reading the folder again each time the menu opens, as Rack's Preset menu reads its folders. A file that doesn't parse, lacks a look or names an unknown color isn't listed.
- A shipped theme's id is reserved, and so is `default`, the word a patch saves for a module following the plugin's default: a user theme saved or imported under one is refused, with a warning that names it.
- "Import theme file…" in "Theme ▸" opens the system file dialog, copies the file chosen into the themes folder and picks it for the module as one undo step. It asks before replacing a user theme of the same name, and a file it refuses shows a warning naming the file and why.
- A module whose theme file is missing shows the plugin default's color in its own mode, keeps the theme's id and saves it back, so the theme shows again once its file is there.
  - "Color ▸" lists the missing theme ticked and greyed, with "Missing" as its right-hand text, and "Theme ▸"'s right-hand text marks it, such as "Sunset (missing), Dark".
  - A plugin default naming a missing theme shows Orange.
- Renaming and deleting theme files are the file manager's.

**Traps**

- The module harness opens no dialogs, and builds the module menu without the layout export's file writing (`appendPanelMenu`'s `exportLayout`).
- The PRESET box's "Save as…" already opens the system dialog in a folder of Rack's user folder, `saveAsStart` in `src/core/ui/PresetMenus.*`, and the Scala import opens one through `osdialog`.
- `themeFromWord` takes only the id of a theme read, and Rack calls `settingsFromJson` at its start, before any menu opens, so a user theme picked as the default, or named by a patch, would be dropped at Rack's start and saved over unless the user themes are read by then. The plan names the cases of `"purple"` keeping the pick in `tests/PatchJsonTests.cpp`'s `testPanelTheme` and `testDefaultTheme` that change.
- `ThemedPanel::step` and `LayoutDrawing::step` in `src/core/ui/PanelLayout.cpp` draw again only when the shown theme's id or mode changes, so a theme read again or saved again under the same id keeps its old colors in the banded print and the module browser's preview.
- Core can't list a folder, since `core_tests` builds it without Rack, so the ui layer lists the user's themes folder, reads each file through `RackFiles` and hands `ThemeLibrary` the themes it parses. A re-read replaces the themes read, so nothing may keep a `findTheme` pointer or a `themeOf` reference across one.

**Acceptance**

- User themes show after the shipped ones, by name, and a file added since the menu last opened shows: `module-check`.
- Import copies a file and picks it as one undo step, and refuses a shipped theme's name, `default`, and a bad file: `module-check`.
- A missing theme shows the plugin default's color, its rows in "Color ▸" and "Theme ▸", and its id saved back, and a default naming one shows Orange: `module-check`, and the fallback's rule in `make core_tests`.
- `make quick`, `make core_tests`, `make -C tests/harness golden-check`, `module-check` and `check-docs.ps1` pass.
- Spot check: in VCV Rack, the developer imports a theme file the session made and picks it on PolyQuanta, then moves the file out of the themes folder and reopens the patch.

### M3n - Theme Builder

- **Status**: ⏳ Planned
- **Goal**: Users build themes in a theme builder in every module and save them as theme files.
- **Depends on**: Theme Files, which reads and writes the theme files the builder saves and lists users' themes.
- **Design**: **Themes users build**, **Dev-build tools**, **Panel theme**, **Rainbow theme**, **Component art**, **Lit displays** and **Joined panels** in `docs/design.md`.

#### Decisions

- Users build their own themes in the theme builder and save them as theme files (**Themes users build**; the developer's: "b, we'll have to settle the final UI for building themes. the existing builder is close, but needs some work."). The builder stays a dev-build tool until then (**Dev-build tools**).
- This milestone builds the builder from the proposal in `artifacts/scratch/panel-design/theme-files/proposal.md` as the developer's answers below change it, changing the theme file's format where the builder needs it (the developer's: "1 is fine for now, the theme files will likely change with the builder milestone but that's fine.").
- Nothing reads older theme files' formats until the full release, so the format can change while it settles (the developer's: "we don't have to worry about supporting old theme files yet.").
- The theme builder is in every module's "Theme ▸" (**Themes users build**; the developer's: "a").
- The builder edits either a module's theme, shown on the module and its joined set, or a draft shown on every panel in the patch (**Themes users build**; the developer's: "it has to support both. just like changing one modules theme vs changing the default. you'd want the ability to design themes on an entire patch at once.").
- Everything a theme file holds is picked in the builder, its arch's bands and its Match theme color included, and it gains group picks for knobs, such as every even or odd channel's, and picks for single knobs (**Themes users build**; the developer's: "a, nothing should require editing the file.", and "setting all even/odd channels knobs at once. and also the ability to recolor specific knobs instead of just a whole channel or all of them at once.").
- A theme file names each channel display's color, and a "Match theme" pick, a new module's default, lights each channel in its theme's color (**Themes users build**; the developer's: "channel displays should be able to be specified in the theme as well. with a "Match theme" setting as the new default. it'll be needed for themes that use the colors in the displays. otherwise you couldn't recreate the rainbow theme for example. but that can come in the next milestone.").
- The README's image is retaken last, once the panel's look is final, in place of Reference Pitch's retake, so it waits for the builder before it.

#### Open questions

- What "Save" and "Save as…" do in each of the builder's scopes, the module's theme and the draft on every panel in the patch, for the Theme builder slice's plan (**Theme builder UI** in `docs/design.md`'s Open questions).
- The full list of the builder's group picks, every even and odd channel's knobs and single knobs among them, for the Theme builder slice's plan (**Theme builder UI** in `docs/design.md`'s Open questions).
- Where the channels' "Match theme" pick sits, in "Display color ▸ Channels ▸" or in each channel's own "Color ▸", and how a theme file keys a channel's display, for the Theme builder slice's plan (**Theme channel colors** in `docs/design.md`'s Open questions).

#### Slices

| Slice | Status | Delivers |
| --- | --- | --- |
| Theme builder | ⏳ Planned | The theme builder in every module's "Theme ▸" in release builds, editing a module's theme or a draft on every panel, saved as theme files |
| README image | ⏳ Planned | The README's panel image retaken in the final look |

#### Theme builder slice

**Scope**

- "Theme builder ▸" moves into every module's "Theme ▸", in release builds too, each module listing its own parts, so a Blank's lists its screws (**Themes users build**, **Dev-build tools**).
- It edits either the module's theme, shown on the module and its joined set, or a draft shown on every panel in the patch, and a pick edits the look of the mode the panel shows.
- "Clear picks" becomes "Discard changes", and "Save" and "Save as…" write theme files into the user's themes folder, as **Theme builder UI** in `docs/design.md`'s Open questions settles for each scope, the module's theme and the draft on every panel in the patch.
- Everything a theme file holds is picked in it: the panel and silkscreen paints, the arch's bands ("Arch bands ▸"), Match theme's color ("Match color ▸"), and the components' group picks, as **Theme builder UI** settles their full list, every even and odd channel's knobs among them, beside today's single picks for a channel's knobs, a jack and a screw, with picks for single knobs.
- A theme file names each channel display's color, picked in the builder, and a channel on "Match theme", a new module's default, lights in its theme's color for it, or in Match theme's color where the theme names none, so the plugin's own themes look as they do, with the pick where **Theme channel colors** in `docs/design.md`'s Open questions settles it.
- Picks record no undo step and aren't saved in the patch, as today's aren't, and "Save as…" picking the theme it saved for the module is one undo step.
- A theme file's picks for single parts, under `modules`, which the theme files read and write already, are drawn on the panels, keyed by the labels the builder lists.
- The switches' and buttons' looks stay in dev builds only (**Dev-build tools**).

**Traps**

- `ThemedPanel::step` and `LayoutDrawing::step` in `src/core/ui/PanelLayout.cpp` draw again only when the shown theme's id or mode changes, so a theme saved again under the same id keeps its old colors in the banded print and the module browser's preview.
- `DisplayColors` resolves Match theme and the arch's bands in core, through `ThemeLibrary`, and never sees the builder's picks, `themeBuilder`, which only the ui layer draws. So the builder's draft is held in the theme library, which `themeOf` returns for the scope the draft covers, and the displays' Match theme and band picks follow it.

**Acceptance**

- Each module's "Theme ▸" shows the builder in release builds, listing that module's parts: `module-check`.
- A pick in the module's scope shows on the module and its joined set only, and one in the patch's scope on every panel: `module-check`.
- "Save as…" writes every pick into a file that reads back the same, and picks it as one undo step: `module-check`, `make core_tests`.
- "Discard changes" shows each panel's own theme again: `module-check`.
- A channel on "Match theme" lights in the color its theme names for it, and in Match theme's color where the theme names none: `module-check`.
- `make quick`, `make core_tests`, `make -C tests/harness golden-check`, `module-check` and `check-docs.ps1` pass.
- Spot check: in VCV Rack, the developer builds a theme in PolyQuanta's builder, saves it, and picks it on a second PolyQuanta.

#### README image slice

**Scope**

- The README's image, `docs/images/PolyQuanta.png`, retaken from the developer's screenshot of a new PolyQuanta in the final look and cropped with `artifacts/scratch/output-units/crop_panel.py`.

**Acceptance**

- `check-docs.ps1` passes.
- Spot check: the developer approves the README's new image.

## v2.4.0 — Scales in Motion

A scale expander that joins PolyQuanta to morph between scales and step through chord progressions, and a signal chain for each channel.

### M4a - Scale Expander Layout Module

- **Status**: ⏳ Planned
- **Goal**: The scale expander is registered in the plugin as a layout module, with its box, knob, jacks and light in place on a plain panel and doing nothing, for the developer to try in Rack beside PolyQuanta.
- **Design**: **Expanders**, **Scale expander**, **Joined panels**, **Bypass**, **Side margins**, **Panel theme**, **Lit displays**, **Knob rings** and **Labels drawn by the module** in `docs/design.md`.

#### Decisions

- Expanders beside PolyQuanta replace PolyQuantaXL's plan. The developer first asked for them: "i do want to create some extension modules that snap onto the main modules to expand their functionality. that might honestly replace the XL module plan if we can get that working." Then they settled it in their answer to the expanders report's first question: "1 - a".
- This release's one expander is the scale expander, a list of scales that POSITION morphs through and ADV and RESET step through (**Scale expander**). The developer chose it in their answer to the report's third question: "3 - a, but is it possible to let the expander be on either side?"
- The expander works on either side of PolyQuanta, as the developer asked in that same answer, joining PolyQuanta's set of modules by their rules for joining, quoted in Expander Link's Decisions (**Joined panels**, **Expanders**).
- Its controls are its list, POSITION, ADV and RESET alone, with no STICKINESS knob or ROOT CV. The developer's answer to the report's sixth question: "6 - none for now, but some might be added once we get it working. or that might become it's own "input expander" module."
- It starts as a layout module, as `CLAUDE.md`'s override **Layout modules instead of sketches** says, and the release's later milestones fill it in.
- Its width, box, knob and jacks are starting points: each later milestone's plan is checked against the layout as the developer leaves it.
- Its module file holds only its Rack wiring: its params, ports, lights, widget and menus. What it does is PolyQuanta's and the core's, since PolyQuanta reads its knob and jacks (**Expanders**, **Features shared through the core**).
- Its params, ports and lights are grouped by section, with no placeholders, since it has no older patches to load.

#### Open questions

- The expander's name in Rack's module browser and its slug, which can't change once released, since "scale expander" is a working name.

#### Slices

| Slice | Status | Delivers |
| --- | --- | --- |
| Registration | ⏳ Planned | The expander registered and built into the harness, an "Adding a module" section, and PolyQuantaXL's leftovers removed |
| Layout | ⏳ Planned | The expander's plain panel with its box, knob, jacks, light and menus, doing nothing |

#### Registration slice

**Scope**

- `plugin.json` gains the expander's entry with its slug, name, description and tags.
- `src/plugin.cpp` and `src/plugin.hpp` register its model, from a new module file in `src/` started as a copy of `template/TemplateModule.cpp`, so it has the shared panel, screws and Panel section from the start.
- `tests/harness/harness_common.hpp` `#include`s the expander's module file beside `src/PolyQuanta.cpp` and `src/Blank.cpp`, so every harness program links the three module files.
- `docs/dev-setup.md` gains an "Adding a module" section: a copy of `template/`'s module, the registration in `src/plugin.cpp` and `src/plugin.hpp`, `plugin.json`'s entry, the `#include` in `tests/harness/harness_common.hpp`, and `tests/Makefile`'s source list for any new core file.
- The commented-out `modelPolyQuantaXL` lines in `src/plugin.cpp` and `src/plugin.hpp` go, and so does `res/PolyQuantaXL.svg`, the old placeholder.
- `docs/architecture.md` describes the expander's module file beside PolyQuanta's and Blank's, and its `res/` bullet drops `PolyQuantaXL.svg`.

**Traps**

- Registering the expander's model in `src/plugin.cpp` alone makes every harness program's link fail with an undefined reference, since each one `#include`s the module files through `tests/harness/harness_common.hpp` and links `src/plugin.cpp`'s object, as registering PolyQuantaXL alone once did (measured for XL).
- Module files with namespace-scope helpers of the same name and external linkage break the one-definition rule once the harness links them all (inferred), so such helpers go in the core or are `static`.
- A module's slug never changes after its release, while its name may (https://vcvrack.com/manual/Manifest).
- The manifest's tags must match its list of tag names, case-insensitive (https://vcvrack.com/manual/Manifest).
- `tests/Makefile` lists the core sources by hand, while the plugin's `Makefile` and CI's builds pick up `src/` by wildcard.
- `res/` ships in the plugin's package (`DISTRIBUTABLES += res` in `Makefile`), so the placeholder ships until it goes.

**Acceptance**

- The plugin builds with its three modules: `make quick`.
- Every harness program links with the three modules registered, and the goldens and the module checks still pass: `make -C tests/harness`, `golden-check` and `module-check`.
- `make core_tests` passes.
- The docs stay within their limits: `pwsh ~/.claude/skills/tracker/scripts/check-docs.ps1`.

#### Layout slice

**Scope**

- A plain panel in its theme with its screws, starting at 8 HP, whose width the developer settles on it, joining PolyQuanta's set by its `PanelJoin`: an expander of a kind of its own that fits PolyQuanta (**Joined panels**).
- A margin of 1 HP down each side, as PolyQuanta's and the template's, counted in its width, so its controls sit in the 6 HP between (**Side margins**).
- Its name at the top, in the labels' capitals.
- The list's box, black with lit text, as the global strip's boxes are (**Lit displays**), showing the entry the expander would play. A click on it opens the list's menu.
- The POSITION knob in a light-strip ring (**Knob rings**).
- The POSITION CV, ADV and RESET inputs.
- A light that shows the expander is linked.
- The list's menu in place, showing its items without effect: adding an entry from the Scale menu's named scales and chord presets or PolyQuanta's scale as it is, setting an entry's root, removing an entry, and moving one.
- "Theme ▸" in its menu's Panel section, as every module has (**Panel theme**), and "Display color ▸" beside it for its box and ring, Match theme in a new module, as the global strip's color is picked (**Lit displays**).
- While it's joined, its box and ring show the main module's display color, keeping its own pick, as its theme follows the main module's (**Joined panels**).
- Its widget derives from the shared module widget, so it looks switched off while bypassed, its light and its box's and ring's light dark (**Bypass**).
- Each control's label drawn in code (**Labels drawn by the module**), so the layout reads in Rack without hovering.
- A harness module check for the expander.
- The expander's kind in `src/core/PanelSets` named for it, and the stand-in expander kinds in `tests/PanelTests.cpp` and `PanelSets.hpp`'s comment renamed from ChordMorph and CvInput to the scale and input expanders, as **Joined panels**' examples name them.
- First passes for the developer to judge in VCV Rack:
  - the width;
  - the knob's size;
  - the jacks' order;
  - the box without arrows, since the list's entries play by POSITION and ADV rather than being picked;
  - "Display color ▸".

**Traps**

- Rack's panels are 128.5 mm tall and a multiple of 5.08 mm wide (https://vcvrack.com/manual/Panel), so 8 HP is 40.64 mm.
- Rack draws no SVG `<text>`, so labels are drawn by the module, as PolyQuanta's are (read in the Rack SDK's `dep/include/nanosvg.h` and `src/PolyQuanta.cpp`).
- **Panel screws** puts a 2 to 8 HP panel's screws at the top left and bottom right, and a 9 to 13 HP panel's in each corner, so the name and the box keep clear of them.
- A set places its screws as one panel of its whole width (**Joined panels**), so the expander's screws move with its set.
- A module's `ThemedPanel` takes its `PanelJoin`: its role, its kind, numbered from 0 below `kMaxPanelKinds` with expanders numbered apart from main modules, and an expander's `fits`, a bit for each main module's kind, here `panelKindBit(kPolyQuantaPanelKind)` (read in `src/core/PanelSets.hpp` and `src/core/ui/PanelLayout.hpp`).
- A box and a ring are the shared `MenuBox` and `KnobRing` in `src/core/ui/PanelLayout`, with the lit text and the light strip that Lit Displays and Knob Rings adds to them.
- About 10 mm between jacks fits a knob and three jacks in a column within the 6 HP an 8 HP panel keeps between its margins (inferred).
- Beside PolyQuanta, each keeps its own margin, so 2 HP of background runs between PolyQuanta's frames and the expander's controls (**Side margins**).

**Acceptance**

- No control overlaps another or sits off the panel, and every control sits at least 1 HP in from the panel's side edges (**Side margins**): the expander's module check.
- Its theme and display color picks are each one undo step, saved with its patch and reset by Initialize: the expander's module check.
- `make quick` and `make -C tests/harness module-check` pass.
- Spot check: the developer installs the build, puts the expander beside PolyQuanta, and tries its box, knob, jacks and menus.

#### Not included

- PolyQuanta reading the expander's knob and jacks, which is Expander Link.
- The list, the morph and the stepping, which is Scale List and Morph.
- The expander's look pass, which is Scale Expander Panel Art.
- CV for PolyQuanta's settings that have no knob, such as the stickiness and the root, which **Input expander** in `docs/design.md` leaves open.

### M4b - Expander Link

- **Status**: ⏳ Planned
- **Goal**: PolyQuanta finds the scale expander in its set of joined modules, on either side and through Blanks, and reads its knob and jacks on the same sample as its own inputs, the expander's light shows it's linked, PolyQuanta's menu adds the expander beside it, and each module's side margins can be turned off toward a joined module.
- **Depends on**: Scale Expander Layout Module, which registers the expander whose knob and jacks PolyQuanta reads, with its `PanelJoin`.
- **Design**: **Expanders**, **Add Expander**, **Joined panels**, **Bypass** and **Side margins** in `docs/design.md`.

#### Decisions

- PolyQuanta reads the expander's knob and jacks itself, so a chord change and a note on the same clock line up exactly. The developer chose it in their answer to the expanders report's fifth question: "5 - a".
- The developer's rules for joining settle which modules are in PolyQuanta's set, the expander included, and their home is **Joined panels**:
  - "blanks can connect to main modules and expanders, not to each other."
  - "main modules can connect to blanks and one of each of compatible expanders"
  - "expanders can connect to 1 compatible main modules, other compatible expanders and blanks"
  - "the blanks are basically treated like expanders that do nothing, except you can have more than 1 connected to 1 main module."
  - "so then each connected module set does not connect to another set next to it."
  - Of a Blank between two sets: "the blank chooses the left module set since expanders favor the module to the left".
- So a Blank between PolyQuanta and its expander passes the link through, and an expander between two PolyQuantas joins the left one's set.
- A Blank or expander with no main module in its set stands alone, with its own border and screws. The developer's answer to the advisor's first question on joining: "1 - a".
- The whole set rule, expanders included, is one core function with core tests, `hi::ui::panelSets(const PanelJoin* row, int count, int* sets)` in `src/core/PanelSets`, so the link uses it rather than a rule of its own. The developer's answer to the second question: "2 - a".
  - It allocates nothing, takes no lock and builds no string, writing each module's set into the caller's `sets`, so PolyQuanta can call it on the engine thread.
  - Each module's `PanelJoin` gives its role, `Main`, `Expander` or `Blank`, its kind, a small int below `kMaxPanelKinds`, and an expander's `fits`, a bitmask of the main-module kinds it fits.
  - It lets a set hold one expander of each kind, so no counting function of the link's own sits beside it.
- With two expanders of one kind, one on each side of a main module, the right one joins: a main module favours the expander on its right, as a Blank or expander favours the main module on its left. The developer's answer to the third question: "3 - b, the "favor the left" is for the expanders/blanks, which matches the main modules "favor the right". so the rules are consistent with each other."
- The walk that gathers the row for `panelSets` is shared code in `src/core/ui`: on the UI thread, joined panels' own walk, and in `process()`, a walk through `Expander::module` into fixed-capacity arrays.
- The link is shared by every expander and main module, so a later expander joins with its kind alone, and a later main module with its list of expanders.
- A main module's menu adds the expanders that fit it and shows which are attached (**Add Expander**). The developer asked for it after the expanders report, with a screenshot of Path Set's "Add Expander ▸", which marks each expander in place as already attached: "also, an addition to the expander plan. we'll add a menu like the path set modules have that allow adding expanders (and showing which are already attached) to any module that is compatible with those expanders. as you said, only one of each compatible expander is allowed per main module."
- The Add Expander menu is shared code in `src/core/ui`, given the main module's widget and the models of the expanders that fit it, so PolyFlux or a later main module lists its own by passing its list. Which are attached comes from `panelSets`, as PolyQuanta's link does.
- Each side's margin is a toggle, which the developer asked for after the margins were planned: "could that be a setting per-side in the Panel section of the menu? like a Margins -> Left, Right toggle options. both default on so it looks right when standing alone, but you can remove either sides margin when adding expanders." Of the four points the advisor raised, the developer took every recommendation: "All recommended" (**Side margins**).
  - 1: "Margins ▸", with Left and Right, on every module with controls, both on in a new module.
  - 2: it's built here, beside Add Expander's code that pushes modules aside, since until an expander exists nothing joins a module where a margin is in the way.
  - 3: a toggle keeps the module's controls where they are on screen, and the modules joined on that side move with its edge, so the set stays joined.
  - 4: a preset from the PRESET box and Initialize leave the margins as they are, as Initialize leaves a Blank's width.
- The work adds to PolyQuanta's `process()` and saves the margins in its patch JSON, both risky areas by `CLAUDE.md`'s For the advisor, so it starts with the read-only report it asks for.
- First passes for the developer to judge in VCV Rack:
  - an expander left out of PolyQuanta's set beside it, because the set holds one of its kind already, reading "Another is attached", with its list menu's items greyed with that reason;
  - a picked expander added touching the main module on its right, with the modules already there pushed right to make room, as one undo step;
  - an expander already attached greyed, with "Already attached" as its right-hand text, by `CLAUDE.md`'s override **A disabled control's reason**, rather than Path Set's changed wording;
  - a pick closing the menu, as a one-off action does (**Menus stay open**);
  - "Add Expander ▸" in the module menu's Panel section.

#### Scope

- Each sample, PolyQuanta's `process()` gathers its row through Rack's links into fixed-capacity arrays, each module's `PanelJoin` from its Module, and when the row changes, finds its set with `panelSets` (**Joined panels**). The scale expander in its set is linked, unless it's bypassed (**Expanders**).
- PolyQuanta reads the linked scale expander's POSITION knob and its POSITION CV, ADV and RESET inputs into its own fields each sample, for Scale List and Morph to play.
- The expander's light shows while it's linked. While it isn't, its box reads "Needs PolyQuanta beside it", and the items of its list's menu are greyed with that reason (`CLAUDE.md`'s override **A disabled control's reason**).
- An expander left out of PolyQuanta's set beside it, because the set holds one of its kind already, reads "Another is attached" in its box and greys its list menu's items with it.
- "Add Expander ▸" in PolyQuanta's module menu lists each expander that fits PolyQuanta, the scale expander alone in this release, by its name in Rack's module browser.
- A kind the module's set holds already (**Joined panels**) is greyed with "Already attached". The menu reads it each frame from `panelSets`, fed by joined panels' walk on the UI thread.
- Picking an expander adds it as Rack's module browser adds a module, then places it touching the main module on its right, with the modules already there pushed right to make room.
- The add and the moves are one undo step, which Undo takes back whole, putting the pushed modules back.
- Each row is a shared closing item, greyed through its `enabledWhen`, so a pick closes the menu as a one-off action does (**Menus stay open**). Its action pushes Rack's own add and moves to Rack's history, rather than a step recorded on the module.
- "Margins ▸" with Left and Right in the Panel section of PolyQuanta's, the scale expander's and the template's module menus, both on in a new module, each a shared menu item that keeps the menu open (**Menus stay open**).
- Turning a side's margin off narrows the module by 1 HP on that side and turning it on widens it, with its controls kept where they are on screen and the modules joined on that side moved 1 HP with its edge, so the set stays joined. The toggle and the moves are one undo step.
- Each module's patch saves its margins. `dropNonPresetKeys` drops them from a preset saved from the PRESET box, and Initialize keeps them (**Initialize**).
- Update `docs/architecture.md` and `src/core/ui/README.md`.

#### Traps

- Rack links two modules whose edges touch in the same row, with no gap, in `RackWidget::updateExpanders`, which runs when a module is added, removed or moved and when a patch loads, and sets only each module's `leftExpander.moduleId` and `rightExpander.moduleId` (Rack 2.6.6's https://github.com/VCVRack/Rack/blob/v2.6.6/src/app/RackWidget.cpp).
- At the start of each block of samples, `Engine::stepBlock` turns those ids into each `Expander::module` pointer, on the engine thread under its shared lock, and calls `onExpanderChange` when one changes (Rack 2.6.6's https://github.com/VCVRack/Rack/blob/v2.6.6/src/engine/Engine.cpp). So that callback keeps `process()`'s rules: it allocates nothing, takes no locks and builds no strings.
- A module's removal clears every neighbour's pointer under the engine's exclusive lock before the module is deleted, and no block runs meanwhile, so `process()` may follow the pointers it walks (Rack 2.6.6's `Engine.cpp`, `removeModule_NoLock`).
- `onExpanderChange` fires only for a module's own neighbours, so a change further along a walk is seen only by walking again, and a walk is a few pointer loads and model compares a sample (inferred).
- `process()` and `onExpanderChange` run on the engine thread, so they may call only allocation-free code: no allocation, no locks and no strings (`CLAUDE.md`'s Audio thread). `panelSets` takes the caller's arrays and allocates nothing (`src/core/PanelSets.hpp`), so they call it with fixed-capacity arrays, never the `std::vector`s joined panels' walk builds on the UI thread (`ThemedPanel::followSet` in `src/core/ui/PanelLayout.cpp`).
- Each frame, Rack runs every module's `process()`, on several threads in no set order, then copies outputs to inputs in `Engine_stepFrameCables`, the only stepping code that writes input voltages or channel counts, then flips expander messages (Rack 2.6.6's `Engine.cpp`, `Engine_stepFrame`).
- So the expander's inputs, read from PolyQuanta's `process()`, hold what the expander's own `process()` sees that frame, written in the same step as PolyQuanta's own inputs (inferred).
- That rests on Rack's frame order, which the SDK doesn't document as a contract. The SDK's documented way, double-buffered messages, is one sample late per hop (the SDK's `include/engine/Module.hpp`, the `Expander` struct's comment).
- A module writes only its own outputs and lights, since another module's `process()` may run at the same time on another thread (inferred). So the expander sets its own light, from its own walk or from which expander PolyQuanta took, which PolyQuanta keeps in plain fields.
- A bypassed module's `process()` doesn't run (Rack 2.6.6's https://github.com/VCVRack/Rack/blob/v2.6.6/src/engine/Module.cpp, `doProcess`), and `Module::isBypassed()` is public (the SDK's `include/engine/Module.hpp`), so PolyQuanta skips a bypassed expander rather than reading its panel.
- Rack saves `leftModuleId` and `rightModuleId` in each module's JSON, and replaces them from where the modules sit when a patch loads (Rack 2.6.6's `Module.cpp` and `RackWidget.cpp`), so the plugin saves nothing of the link.
- Joined panels walk the same links on the UI thread, in `ThemedPanel::followSet`, through each module's `leftExpander` and `rightExpander` ids and `RackWidget::getModule`, and call `panelSets` on the row (read in `src/core/ui/PanelLayout.cpp`), so a joined look and a link agree, through a Blank too.
- Joined panels read each neighbour's `PanelJoin` from its widget's `ThemedPanel` (`src/core/ui/PanelLayout.cpp`), which `process()` can't reach, so each FUNmodules module gives its `PanelJoin` from its Module too (inferred).
- A link can be stale: an undo of a module's change gives it the links of its old JSON without `updateExpanders`, until the next layout event, so joined panels count a neighbour only while their grid boxes touch (`touchingNeighbour` in `src/core/ui/PanelLayout.cpp`). The engine thread has no grid boxes, so `process()` either follows a stale link until then or takes the row the UI thread found, which the milestone's report settles (inferred).
- Main modules take their sets from the left, each its right side first, then its left side as far as the set on its left reaches (`src/core/PanelSets.hpp`), so PolyQuanta's walk can't stop at its first expander: it gathers the whole run of touching FUNmodules modules, as joined panels' walk does (inferred).
- BogAudio's expanders link only on the right and forward a position along a chain (read in https://raw.githubusercontent.com/bogaudio/BogaudioModules/master/src/expanders.hpp and `src/AddrSeqX.cpp`), so the either-side walk has no model there to copy.
- The module check drives Rack's own rack without a window and places modules beside each other to check joined panels (read in `docs/dev-setup.md`), so the link's tests can place modules the same way.
- Whether the harness's engine sets `Expander::module` is unknown, so if it doesn't, the tests set it as `stepBlock` does.
- Rack's own add from code is Duplicate's, `ModuleWidget::cloneAction` (Rack 2.6.6's https://github.com/VCVRack/Rack/blob/v2.6.6/src/app/ModuleWidget.cpp):
  - it makes the module with `Model::createModule`, adds it with `APP->engine->addModule`, and makes its widget with `Model::createModuleWidget`;
  - it calls `RackWidget::updateModuleOldPositions`, adds the widget with `RackWidget::addModule`, and places it at the source's right edge;
  - it pushes `RackWidget::getModuleDragAction`'s moves, then a `ModuleAdd` filled by `setModule`, into one `history::ComplexAction`, which it pushes to `APP->history`.
- The module browser's add, `Browser::chooseModel`, runs the same steps and also calls `ModuleWidget::loadTemplate()`, so a module it adds starts from the default the user saved for it in Rack's Preset menu, if any (Rack 2.6.6's https://github.com/VCVRack/Rack/blob/v2.6.6/src/app/Browser.cpp).
- `RackWidget::addModule` only adds the widget and updates the links: it moves no module and records no history. Its caller adds the module to the engine first, though the SDK's header comment says `addModule` does (Rack 2.6.6's https://github.com/VCVRack/Rack/blob/v2.6.6/src/app/RackWidget.cpp, the SDK's `include/app/RackWidget.hpp`).
- Duplicate places its copy with `squeezeModulePos`, Rack's own, when Rack's Squeeze modules setting, `settings::squeezeModules`, is on, and otherwise with `setModulePosNearest`, which moves no other module, so the copy may land in the nearest free spot rather than touching (Rack 2.6.6's `ModuleWidget.cpp`).
- `setModulePosForce` places a module where it's asked, pushing the other modules in its row left or right as needed, as a Ctrl-drag does (the SDK's `include/app/RackWidget.hpp`), so an expander placed with it always touches the main module.
- `setModulePosSqueeze` needs `updateModuleOldPositions` first, and its helper `squeezeModulePos` is `PRIVATE`, a compile error in a plugin built with GCC (the SDK's `include/app/RackWidget.hpp` and `include/rack.hpp`).
- `getModuleDragAction` returns a "move modules" `ComplexAction` holding a `ModuleMove` for each module whose position changed since `updateModuleOldPositions`, which the caller pushes only when it isn't empty (Rack 2.6.6's `RackWidget.cpp`).
- `ModuleAdd::setModule` keeps the module's model, id, position and JSON, so its undo removes the module and its redo makes it again where it was. `ModuleMove`'s undo and redo set a module's position and update the links (Rack 2.6.6's https://github.com/VCVRack/Rack/blob/v2.6.6/src/history.cpp).
- A `ComplexAction` undoes its actions backwards (the SDK's `include/history.hpp`), so one holding the moves, then the add, takes the expander away before putting the pushed modules back.
- None of `RackWidget`'s placement functions takes the engine's lock, so they run on the UI thread, where a menu item's action runs (inferred).
- On the UI thread the walk follows `leftExpander.moduleId` and `rightExpander.moduleId`, which `updateExpanders` sets there, rather than `Expander::module`, which the engine thread sets at a block's start (inferred).
- PolyQuanta's table of positions places its sections from the panel's width (read in `src/PolyQuanta.cpp`), with the side margin Lit Displays and Knob Rings gives it, so a margin toggled on the left moves every control, frame and label 1 HP within the module, while its box moves the other way to keep them in place on screen.
- Blank already changes its width at run time, in `followWidth`, which its widget's constructor also calls, so a Blank made from a patch takes its saved width before it's placed (read in `src/Blank.cpp`). A module's margins change its width the same way.
- Shrinking toward a joined module leaves a gap unless that side's joined modules move with the edge, and `setModulePosForce` pushes a row's other modules aside only to make room (the SDK's `include/app/RackWidget.hpp`), so the moves are the module's own, recorded with `getModuleDragAction` as Add Expander's are.
- A preset saved from Rack's own Preset menu and a pasted module hold everything the patch holds, so they carry the margins, as they carry a Blank's width, which a paste moves to the nearest free place (`src/Blank.cpp`).
- Path Set's own Add Expander code wasn't found, so the plan follows Rack's Duplicate and module browser instead.

#### Acceptance

- PolyQuanta links its expander on either side and through a Blank, links the right one of two placed one on each side and the nearest of two on one side, and leaves the other's light off, links none past another brand's module, and drops a bypassed or removed expander: PolyQuanta's and the expander's module checks.
- An expander between two PolyQuantas links to the left one: PolyQuanta's module check.
- An expander left out of PolyQuanta's set beside it, because the set holds one of its kind already, reads "Another is attached", and its list menu's items are greyed with that reason: the expander's module check.
- PolyQuanta reads the expander's knob and jacks on the sample it reads its own inputs: PolyQuanta's module check.
- With no PolyQuanta beside it, the expander's box reads "Needs PolyQuanta beside it", and its list menu's items are greyed with that reason: the expander's module check.
- "Add Expander ▸" lists the scale expander, greyed with "Already attached" while PolyQuanta's set holds one, on either side, and offered again once it's moved away: PolyQuanta's module check.
- Picking it adds the expander touching PolyQuanta's right edge, linked, with a module that touched there pushed right. One Undo removes the expander and puts the pushed module back, and Redo adds it again: PolyQuanta's module check.
- Turning each of PolyQuanta's margins off and on changes its width by 1 HP, keeps every control's place on screen, and moves the modules joined on that side with its edge, leaving the set joined, and one Undo puts the module and the moved modules back: PolyQuanta's module check.
- A patch reloads with each module's margins, a preset saved from the PRESET box leaves them out, and Initialize keeps them: PolyQuanta's module check and the patch JSON round trips in `core_tests`.
- The scale expander's and the template's "Margins ▸" change their widths as PolyQuanta's does: their module checks.
- PolyQuanta's audio goldens stay byte-identical, and the patch golden gains only the margins' keys: `make -C tests/harness golden-check`.
- `make -C tests/harness presets` writes files identical to the committed `presets/PolyQuanta/`, apart from the version line.
- CPU use with the expander linked stays within run-to-run noise: the benchmark, run alternately against main, recorded in `docs/performance.md`.
- `make quick` and `make core_tests` pass.
- Spot check: the developer adds the expander from PolyQuanta's "Add Expander ▸" and sees it land on PolyQuanta's right with its light on, then moves it to PolyQuanta's left and away, and sees the light follow, then puts it back on PolyQuanta's right and turns off PolyQuanta's right margin from "Margins ▸", and sees the expander follow PolyQuanta's edge.

### M4c - Per-Channel Signal Chains

- **Status**: ⏳ Planned
- **Goal**: Each of PolyQuanta's channels has its own signal chain and strum switch, set in its name box's menu.
- **Design**: **Per-channel signal chains**, **Strum per channel**, **Channel menu sections**, **Copy a channel** and **Slew options** in `docs/design.md`.

#### Decisions

- The per-channel chain and strum switch go on PolyQuanta's own channel menus, since they need no panel room. The developer chose this in their answer to the expanders report's second question: "2 - a".
- The chain and the strum switch sit in a section of their own in the name box's menu, ending with its own "Apply to ▸" (**Channel menu sections**). "Copy settings to ▸" gives them with the rest (**Copy a channel**).
- The module menu's Signal chain item goes, since the section's "Apply to ▸" All sets every channel at once (**Per-channel signal chains**). The developer's answer to the advisor's fourth question after the plan's review: "4 - a", the option "It goes. Each channel's name box sets its own, and that section's "Apply to ▸ All" sets every channel at once, as the other per-channel settings work."
- The Strum menu keeps strum's direction and spread, which order every channel.
- The engine branches per channel where it now branches once.
- The work touches the latch's path, `QuantaEngine::process` and patch JSON, risky areas by `CLAUDE.md`'s For the advisor, so it starts with the read-only report it asks for.
- First passes for the developer to judge in VCV Rack:
  - the section's place in the name box's menu, after Rack's text items and before the Change gate section;
  - every channel starting in Slew → Quantize with its strum on.

#### Open questions

- Whether a channel with strum off keeps its place in the strum's order, leaving a gap, or is left out so the others close up.

#### Scope

- Each channel's name box menu picks its signal chain, Slew → Quantize or Quantize → Slew, and turns its strum on or off, with the section's "Apply to ▸".
- The module menu's Signal chain item goes.
- The quantizer's module-wide chain in `QuantaSettings` becomes each channel's, in its `ChannelSettings`, and strum's switch joins it there.
- The engine runs each channel in its own chain, and starts no strum delay for a channel with strum off.
- Each channel's Every note greys with "Needs Slew → Quantize" by its own chain (**Slew options**).
- PolyQuanta's patches save each channel's chain and strum switch.
- The shipped presets remade with the `presets` target, since the chain's key changes.
- Update `docs/architecture.md`, `src/core/ui/README.md`, `README.md` where it describes the menus, `tests/README.md` and `CHANGELOG.md`'s `[Unreleased]`.

#### Traps

- PolyQuanta's signal chain is module-wide, the quantizer's `position` in `src/core/QuantaSettings.hpp`, saved as `quantizerPos` by `src/core/SettingsJson.cpp`.
- The Signal chain menu is one of the module menu's Quantization section's, in `src/core/ui/QuantizerMenus` (read in `docs/architecture.md`).
- "Copy settings to ▸" gives a channel's whole `ChannelSettings` through `copyChannelSettings`, so a setting added there is copied with no more code.
- PolyQuanta's latch goldens pin channel 0 in 120 scenarios and its slew goldens one channel, so channels in different chains need goldens of their own.
- A branch per channel where there's one per sample now costs about nothing (inferred).
- `strum::assign` gives the channel at index `ch` of the `N` playing a delay of `spread × ch` going Up and `spread × (N − 1 − ch)` going Down.
- The shipped presets hold each setting by its key, so they're remade with the `presets` target once the chain's key changes, as `CLAUDE.md` says.

#### Acceptance

- The engine runs each channel in its own chain with its own strum switch: core tests.
- Channels in mixed chains play as recorded: new goldens, with `make -C tests/harness golden-check`.
- PolyQuanta's existing goldens stay byte-identical, with every channel in one chain: `golden-check`.
- Each channel's chain and strum switch are set from its name box's menu and given by its "Apply to ▸" and by "Copy settings to ▸", each change one undo step, and restored on load: `module-check`.
- Each channel's Every note greys by its own chain: `module-check`.
- `make -C tests/harness presets` writes files identical to the committed `presets/PolyQuanta/`.
- CPU use stays within run-to-run noise: the benchmark, run alternately against main.
- `make quick` and `make core_tests` pass.
- Spot check: the developer gives a bass voice Slew → Quantize and the others Quantize → Slew, and hears each.

#### Not included

- A switch to take a channel out of the quantizer, since a channel at 0% strength plays its input, as **Raw voices at 0%** says.
- Offsets in volts or cents for a channel, since offsets move by steps, as **Offsets in steps** says.

### M4d - Scale List and Morph

- **Status**: ⏳ Planned
- **Goal**: The scale expander plays a list of scales in PolyQuanta's tuning: POSITION morphs between neighbouring entries one note at a time, and ADV and RESET step through them as a chord progression.
- **Depends on**: Expander Link, whose reads of the expander's knob and jacks this plays.
- **Design**: **Scale expander**, **Scale morph**, **Chords on the scale expander**, **Scales keep a note**, **Scales keep their shape across tunings**, **Reference pitch**, **Presets of its own**, **Initialize** and **Trigger thresholds** in `docs/design.md`.

#### Decisions

- One expander holds both the morph and the progressions. The developer chose it in their answer to the expanders report's third question: "3 - a".
- The list is PolyQuanta's setting, saved in its patch and its presets and cleared by Initialize, and the expander's box edits it. The developer's answer to the fourth question: "4 - probably a, but how would it interact with the polyquanta scale menu?"
- PolyQuanta's SCALE box, its arrows and its Scale menu set the home scale, the list's first entry, exactly as they set the scale now, and the home scale plays with no expander or with POSITION at the list's start. The expander's box shows the entry playing, and its menu edits the list: it adds an entry from the Scale menu's named scales and chord presets, and removes or moves one. While another entry plays, PolyQuanta's SCALE box still shows the home scale (**Scale expander**). The developer settled it in their answer to the advisor's question on how the list meets PolyQuanta's Scale menu: "2 - a".
- Every entry plays in PolyQuanta's tuning, on a root of its own kept as a distance from PolyQuanta's ROOT, so changing ROOT moves the whole list, as transposing a progression does (**Scale expander**). The developer chose it in their answer to the advisor's first question after the plan's review: "1 - a". Chord presets are masks counted from the root (`src/core/ScaleDefs.cpp`), so with one root for the whole list an entry could change only a chord's type, never its root.
- The list's menu can also add PolyQuanta's scale as it is, a custom one included, so a scale built on PolyQuanta joins the list, even in a tuning with no named scales. The developer's answer to the second question: "2 - a".
- RESET clears ADV's steps, so POSITION's knob sets where a progression starts. This replaces the expanders report's RESET, which returned the position to the first entry and which the developer first accepted. Their answer to the third question: "3 - a".
- The tables for every entry and every in-between step are built on the UI thread whenever the list, the tuning, the root or the reference pitch changes. They're handed to the engine as one set through `TablePublisher`, and the engine indexes the set by the position each sample (**Scale morph**). Every table of the set carries the reference's placement and its shift (**Reference pitch**).
- Through a step, the latch keeps its note while the note stays in the scale, and Directional keeps its direction (**Scale morph**).
- The work touches the latch, the scale tables and mask writers, patch JSON and PolyQuanta's `process()`, all risky areas by `CLAUDE.md`'s For the advisor, so it starts with the read-only report it asks for.
- The starting points are the Quantizer Modes report's section 5, in `artifacts/scratch/report-quantizer-modes/report.md`, and the expanders report, in `artifacts/scratch/expanders/report.md`.
- First passes for the developer to judge in VCV Rack:
  - a list of up to 8 entries;
  - POSITION's knob spanning the list from its first entry to its last;
  - the box showing the entry nearest the position;
  - ADV's steps starting over at a load;
  - the morph and ADV wrapping from the last entry to the first;
  - POSITION CV's span, 10 V across the list;
  - POSITION CV, ADV and RESET each reading a cable's first channel;
  - Rack's Randomize on PolyQuanta leaving the list as it is;
  - a new entry starting on ROOT, PolyQuanta's scale included, with its own root then set from its row in the list's menu, whose rows read as PolyQuanta's Root rows do (**Notes named in 12-EDO**), since moving ROOT to build an entry moves the whole list.

#### Open questions

- Whether PolyQuanta's own scale edits keep latched notes too, since the latch is shared: a held note within the stickiness of a halfway point would stay instead of being picked again from the input.
- Whether the list's menu also offers whole progressions built from the home scale's degrees, such as I–IV–V–I (**Chord progressions** in `docs/design.md`).

#### Slices

| Slice | Status | Delivers |
| --- | --- | --- |
| Scale list | ⏳ Planned | The list in PolyQuanta's settings, patch and presets, edited from the expander's box |
| Morph | ⏳ Planned | The in-between scales, the table set, the latch's rule for a step, and POSITION's knob and CV |
| Stepping | ⏳ Planned | ADV and RESET stepping through the list, with the expander's README section and changelog entry |

#### Scale list slice

**Scope**

- The list in PolyQuanta's settings: the home scale first, PolyQuanta's own scale on ROOT, set by its SCALE box, then up to 7 more entries, each a scale of the tuning's notes and a root kept as a distance from ROOT in the tuning's steps, with its JSON in `src/core/SettingsJson`.
- The list's menu, from the core's menus, opened from the expander's box: add an entry from the Scale menu's named scales and chord presets, or PolyQuanta's scale as it is, set an entry's root, remove an entry, and move one up or down. Each change is one undo step recorded on PolyQuanta (**Menu changes undo**).
- The expander's box shows the entry playing, on its root.
- Each entry's root and notes follow a tuning change as PolyQuanta's root and scale do (**Scales keep their shape across tunings**): the carry starts from the entry's own root, ROOT's step plus its distance, and the distance is then counted again from ROOT's new step.
- Rack's Randomize on PolyQuanta leaves the list as it is, as it leaves the settings in its menus (**Rack's Randomize on PolyQuanta**).
- The shipped presets remade with the `presets` target, each holding a list of its home scale alone.
- Update `docs/architecture.md` and `tests/README.md`.

**Traps**

- A preset saved from the PRESET box drops the keys in `dropNonPresetKeys`'s list (`src/core/SettingsJson.cpp`), so the list's key stays out of that list, and the preset fingerprint follows the list.
- The shipped presets are remade to hold the list's key, rather than resting on how a recall treats a key a preset lacks.
- The Scale menu's writers, and the scale's carry across a tuning change, are `ScaleMask`'s (read in `docs/architecture.md`).
- Named scales and chord presets are masks counted from the root (`src/core/ScaleDefs.cpp`), so an entry keeps its mask and its root's distance apart, as PolyQuanta keeps its scale and ROOT.
- A tuning change carries PolyQuanta's root and scale through the tuning model's `carryScaleTo`, which hands `mask::retuned` the mask, the root and each tuning's shape (`src/core/TuningModel.hpp`, `src/core/ScaleMask.hpp`), so an entry's carry can call it with the entry's own root.
- In an unequal tuning, ROOT moves the tuning rather than picking one of its steps (`mask::TuningShape::rootMovesTuning` in `src/core/ScaleMask.hpp`), so an entry's distance there counts the tuning's notes above ROOT, and its carry into or out of an unequal tuning needs a case of its own, which the milestone's report settles (inferred).
- The menus take the tuning model and the settings groups they set as free functions (read in `docs/architecture.md`), so the expander's box can open a menu over PolyQuanta's settings.

**Acceptance**

- The list's entries round-trip through a patch's JSON, and a preset saved from the PRESET box holds them: core tests.
- Adding, removing and moving an entry from the expander's box, and setting its root, are each one undo step on PolyQuanta, and the box shows the entry playing: the expander's module check.
- Adding PolyQuanta's scale, a custom one included, adds it as an entry: the expander's module check.
- Each entry's root follows ROOT: with ROOT moved from C to D, the entries C major, F major and G7 become D major, G major and A7: core tests.
- Each entry's root and notes keep their shape across a tuning change, in EDO, non-octave and unequal tunings: core tests.
- Initialize leaves the list holding its home scale alone: `module-check`.
- The patch golden gains only the list's key: `make -C tests/harness golden-check`.
- `make -C tests/harness presets` writes files identical to the committed `presets/PolyQuanta/`.
- `make quick` and `make core_tests` pass.

#### Morph slice

**Scope**

- The in-between scales between each pair of neighbouring entries, the last and the first included, each entry's notes counted from its own root, in `ScaleMask`'s morph order (**Scale morph**).
- `TuningTable` and `TablePublisher` carry the set of tables, built on the UI thread and published as one set.
- The position comes from POSITION's knob, spanning the list from its first entry to its last, plus its CV, 10 V spanning the list, wrapping past the last entry, and picks the table the engine plays each sample.
- `QuantLatch` keeps a note through a step while it stays in the scale, and Directional its direction, while a note that left moves to the nearest allowed note.
- POSITION's ring shows where CV moves it (**Knob rings**).

**Traps**

- Any table change resets every channel's latch and Directional's direction tracker through the config-change detector (`src/core/QuantLatch.hpp`), so without a rule of its own each morph step would reset them.
- `process()` never builds a table: the tables are built on the UI thread.
- A 120-EDO tuning table holds 6,136 bytes (measured).
  - A 120-EDO morph set, at most one table per note plus one, takes about 725 KB when every note changes (inferred).
  - A list of 8 entries in 120-EDO could take about 6 MB (inferred).
  - A 12-EDO set takes a few KB (inferred).
- Each published table carries its every-note copy, `QuantizerTables`, which Every note's glides play (read in `docs/architecture.md`), so the set holds both.
- At each step, each channel whose note left the scale picks a new one through `nearestAllowedNote`, 32–43 ns (measured). Otherwise the morph costs an index a sample (inferred).

**Acceptance**

- The morph's order moves the smallest step first and adds a note before removing one, so every step is one note from the last and never empty, in EDO, non-octave and unequal tunings: core tests.
- The latch keeps a note that stays in the scale through a step and moves one that left to the nearest allowed note: core tests.
- With POSITION on another entry, PolyQuanta's SCALE box shows the home scale, and its arrows and Scale menu change the home scale: PolyQuanta's module check.
- PolyQuanta's goldens stay byte-identical with the list holding its home scale alone: `make -C tests/harness golden-check`.
- A morph driven by POSITION's CV is measured: the benchmark, recorded in `docs/performance.md`.
- Spot check: with C major and C minor in the list, a slow LFO into POSITION drifts between them one note at a time.

#### Stepping slice

**Scope**

- ADV adds one entry to the position on each trigger, wrapping from the last entry to the first, and RESET clears ADV's steps, so POSITION's knob sets where a progression starts. Each reads its cable's first channel.
- ADV and RESET fire at 1 V and re-arm at 0.1 V (**Trigger thresholds**), and ADV ignores a trigger within 1 ms after RESET.
- The box shows the entry playing as the position steps.
- `README.md` gains a section on the scale expander, adding it from PolyQuanta's "Add Expander ▸" included, and `CHANGELOG.md`'s `[Unreleased]` an Added entry for it.
- Update `docs/architecture.md`.

**Traps**

- A module with CLOCK and RESET inputs ignores clock triggers for 1 ms after a reset, since each cable delays its signal by one sample (https://vcvrack.com/manual/VoltageStandards).
- A step changes the table as a morph step does, so notes that stay in the new chord hold, and each that moves is a note change that fires its CHANGE gate (**Change gates**) (inferred).
- PolyQuanta reads ADV on the sample its own IN jacks see a note sent on the same clock, as Expander Link reads the expander, so a step and a note on one clock fire one CHANGE gate (inferred).

**Acceptance**

- ADV steps the position by one entry and wraps, RESET returns it to the knob's, and ADV ignores a trigger within 1 ms after RESET: core tests.
- A step and a new note on the same sample fire one CHANGE gate, on the new chord's note: PolyQuanta's module check.
- A list of four chord presets steps on each ADV trigger, and the expander's box shows each: the expander's module check.
- `make quick`, `make core_tests`, `make -C tests/harness golden-check` and `module-check` pass.
- Spot check: the developer builds a progression from chord presets on their own roots, clocks ADV from a sequencer's bar clock, hears every voice follow the chords, then moves ROOT and hears the progression transposed.

#### Release checks

- Manual: in VCV Rack, the scale expander on either side of PolyQuanta morphs between two scales and steps through a progression.

### M4e - Scale Expander Panel Art

- **Status**: ⏳ Planned
- **Goal**: The scale expander's finished panel gets its look pass, in the look of PolyQuanta's finished panel.
- **Depends on**: Scale List and Morph, which settles the expander's controls.
- **Starts when**: Once the developer approves the expander's layout as its feature milestones leave it.
- **Design**: **Labels drawn by the module**, **Panel theme**, **Lit displays**, **Joined panels** and **Side margins** in `docs/design.md`.

#### Scope

- The look changes the developer asks for after living with the expander, such as label sizes, spacing or its name at the top, in its layout table's constants.
- `README.md` gains the expander's panel image.

#### Traps

- The expander's labels, name, box and ring are drawn by the module from its layout table over a plain background drawn in code, as every FUNmodules panel is (read in `docs/architecture.md`).
- A look change keeps the controls within the 1 HP side margins (**Side margins**), which the expander's module check guards.

#### Acceptance

- `make quick` and the expander's module check pass.
- Spot check: in VCV Rack, the developer looks over the expander beside PolyQuanta and approves its look.

#### Release checks

- Manual: the scale expander loads from the release's Linux and Windows packages, joins PolyQuanta's panel on either side, and reads clearly at Rack's 100% zoom.

## v2.5.0 — PolyFlux

PolyFlux, a 16-channel clock, LFO and random sequencer with chance on every pulse, made to drive PolyQuanta.

### M5a - PolyFlux Layout Module

- **Status**: ⏳ Planned
- **Goal**: PolyFlux is registered in the plugin as a layout module, with its starting jacks, controls, lights, readouts and menus in place on a plain panel and doing nothing, for the developer to try in Rack.
- **Design**: **PolyFlux**, **Channels grouped on the panel**, **Side margins**, **The randomize panel** and **Features shared through the core** in `docs/design.md`.

#### Decisions

- PolyFlux starts as a layout module, as `CLAUDE.md`'s override **Layout modules instead of sketches** says, and its feature milestones fill it in.
- The width, jacks, controls and menus planned for PolyFlux are starting points: each later milestone's plan is checked against the layout as the developer leaves it.
- PolyFlux's module file holds only its Rack wiring: its params and ports, its widget, and which core menus it shows. Its logic is the core's, as **Features shared through the core** says.
- PolyFlux's params, ports and lights are grouped by section, with no placeholders, since PolyFlux has no older patches to load.
- Its slug is `PolyFlux`.
- First pass for the developer to judge in VCV Rack: each "Apply to ▸" offering **Channel sets**' 1–8, 9–16 and ticked channels, kept from PolyQuantaXL's plan for PolyFlux's 16 channels.

#### Open questions

- Whether PolyFlux keeps its randomize section, as **PolyFlux's randomize section** in `docs/design.md` asks, which its design pass settles before this milestone.

#### Scope

- `plugin.json` gains PolyFlux's entry with the slug `PolyFlux`, its name, description and the tags "Clock generator", "Low-frequency oscillator", "Sequencer", "Random", "Polyphonic" and "Sample and hold", as `docs/dev-setup.md`'s "Adding a module" section says.
- `src/plugin.cpp` and `src/plugin.hpp` register `modelPolyFlux`, from a new `src/PolyFlux.cpp` started from `template/`, and the harness builds and links it into every harness program.
- A plain panel, starting at 20 HP, whose width the developer settles between 16 and 24 HP on it, with a margin of 1 HP down each side, as PolyQuanta's and the template's, counted in that width (**Side margins**).
- Each channel's ratio knob, Probability knob, light and ratio readout, together as **Channels grouped on the panel** says.
- The Tempo knob, the RUN button with its light, and the Length, Spread, Shape, Range and Mutate knobs.
- The randomize section of **The randomize panel**, PUSH ME, the Amount and Chance knobs, TRIG, and the Amount and Chance CV inputs, if **PolyFlux's randomize section** keeps one.
- MOD 1 and 2, each with an attenuverter and a light.
- The CLOCK and RESET inputs, the GATE, LFO and STEP poly outputs, and the CLOCK and RESET outputs.
- PolyFlux's menus in place, ticking and showing their settings without effect: Channels, from 1 to 16; the LFO's range, ±5 V or 0–10 V; the loop length; each knob's Randomize section, with "Apply to ▸" and the sets of **Channel sets**, if it keeps a randomize section; and each MOD input's targets and depths.
- Each control's label drawn in code on the plain panel, as PolyQuanta's and the scale expander's layouts are, so the layout reads in Rack without hovering.
- A harness module check for PolyFlux.

#### Traps

- A module's slug never changes after its release, while its name may (https://vcvrack.com/manual/Manifest).
- The manifest's tags must match its list of tag names, case-insensitive (https://vcvrack.com/manual/Manifest).
- Every harness program `#include`s the module files through `tests/harness/harness_common.hpp`, PolyQuanta's, Blank's and, after Scale Expander Layout Module, the expander's, and links `src/plugin.cpp`'s object, so a fourth module file joins them or every link fails, as it did for XL (measured for XL).
- Two module files with namespace-scope helpers of the same name and external linkage break the one-definition rule once the harness links them all (inferred), so such helpers go in the core or are `static`.
- Rack's panels are 128.5 mm tall and a multiple of 5.08 mm wide (https://vcvrack.com/manual/Panel), so 20 HP is 101.6 mm.
- PolyQuanta's 14 HP panel before New Panel Layout held 16 channels' 32 trimpots in 8 rows 8.25 mm apart, from y = 41 to 99 mm (read in `PolyQuantaWidget`'s constants at 0e75772), a grid that fits PolyFlux's 16 channels of two knobs each.
- PolyFlux's jacks and global knobs fit a column of 4 to 6 HP beside such a grid, at about 10 mm between jacks, within the 18 HP a 20 HP panel keeps between its margins (inferred).
- PolyQuanta's new panel frames each of its 8 channels in a block of its own, 4 columns of 2 rows at 50 HP, its side margins included (**Channels grouped on the panel**, **Side margins**), which 16 channels of PolyFlux's would need about twice the room for (inferred).
- Rack draws no SVG `<text>`, so the labels are widgets, such as Rack's `ui::Label` (read in the Rack SDK's `include/ui/Label.hpp`), and the tooltips name each control from `configParam`, `configInput` and `configOutput`.
- Rack's polyphony page gives no rule for a generator's channel count, and its example, MIDI to CV, has the user set it in its menu (https://vcvrack.com/manual/Polyphony).

#### Acceptance

- No control overlaps another or sits off the panel, and every control sits at least 1 HP in from the panel's side edges (**Side margins**): PolyFlux's module check.
- The plugin builds with its four modules, and every harness program links: `make quick` and `make -C tests/harness`.
- The goldens and the other modules' checks still pass: `make -C tests/harness golden-check` and `make -C tests/harness module-check`.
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
- **Design**: **Probability per pulse**, **Randomize per knob**, **Two chance gates**, **PUSH ME always randomizes**, **Rack's Randomize follows the Amounts**, **PolyFlux's randomize section** and **Channel sets** in `docs/design.md`.

#### Decisions

- Its randomize parts, each knob's Randomize section, the re-rolls and Rack's Randomize following the Amounts, are built only if **PolyFlux's randomize section** keeps a randomize section; otherwise this milestone is the chance on every pulse alone.

#### Scope

- A draw for each channel's pulse, built from scratch in the core, so only the pulses that pass reach GATE and STEP. It draws from the module's generator, Rack's random numbers, passed in as the engine's Random strum takes it, with a fixed one in core tests.
- Each ratio and Probability knob's Randomize section, with "Apply to ▸" and the sets of **Channel sets**, built from scratch in the core's menus to **Randomize per knob**.
- A submenu of PolyFlux's module menu ticks the channels of **Channel sets**' ticked set, and PolyFlux's patches save the ticks.
- A ratio knob's range is in whole ratio positions.
- The randomize section re-rolls each knob whose Amount is above 0%, and Rack's Randomize follows the Amounts.
- PolyFlux's patches save each knob's randomize settings.

#### Traps

- A range of whole ratio positions gives each position an equal chance only when a step bounces within half a position past each end before it rounds (inferred).
- Rack's default `Module::onRandomize` gives every bounded param whose `randomizeEnabled` is true a fresh value, a snapped one a whole value, so PolyFlux overrides it to follow the Amounts (read in Rack 2.6.6's https://github.com/VCVRack/Rack/blob/v2.6.6/src/engine/Module.cpp and src/engine/ParamQuantity.cpp).
- The harness programs call `rack::random::init()` (read in `tests/harness/rack_context.cpp`), which seeds Rack's random numbers anew each run (inferred), so PolyFlux's module check seeds them itself before its randomize cases.
- Each `hi::ui::menu::ChannelSet` holds a mask fixed when its submenu is built (`src/core/ui/MenuHelpers.hpp`), so the ticked set's rows read the ticked channels when clicked, or ticks changed while the menu stays open apply to the old channels.

#### Acceptance

- With a fixed seed, each channel's pulses pass at its Probability within a tolerance, with one draw per pulse: core tests.
- PUSH ME moves every ratio and Probability knob whose Amount is above 0% within its range and none at 0%, and Rack's Randomize leaves every other param unchanged: PolyFlux's module check.
- The randomize settings are restored on load: PolyFlux's module check.
- Each "Apply to ▸" set reaches exactly its channels, the ticked set included after its ticks change while the menu is open, and the ticks are restored on load: PolyFlux's module check.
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
- Spot check: PolyFlux's LFO into PolyQuanta's POLY IN gives each voice its own sweep through the scale.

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
- **Depends on**: LFOs and Random Sequences, whose Spread and Mutate are among the targets.
- **Design**: **PolyFlux** and **Assignable CV inputs** in `docs/design.md`.

#### Decisions

- The modulation is a core piece, so a later module can reuse it: each input's targets and depths are settings with their JSON in the core, and PolyFlux's engine adds each channel's modulation to its targets' values each sample.
- A modulated value stays within its knob's range.

#### Open questions

- Each target's depth: its unit and range, such as a share of the knob's travel per 10 V for every target, as PolyQuanta's MOD inputs use (**MOD inputs**), or a unit of the target's own.

#### Scope

- The core's modulation settings and their JSON, and the sum of each input's targets per channel, built in `src/core` with core tests.
- MOD 1 and 2 each have a menu that ticks their targets and sets a depth for each, an attenuverter that scales the whole input, and a light that shows it.
- The first targets are the tempo, Spread, Length and Mutate, and each channel's Probability and ratio.
- Modulation is added each sample and never written to the settings, so knobs, menus and patches keep the base values.
- PolyFlux's patches save each input's targets and depths.

#### Traps

- A mono cable modulates every channel, a poly cable each channel's own value, and a channel a poly cable lacks reads 0 V (https://vcvrack.com/manual/VoltageStandards).
- A modulated ratio changes a channel's period mid-cycle, as turning its ratio knob does (inferred).

#### Acceptance

- A mono and a poly cable modulate each target by its depth on the right channels: core tests.
- Modulation leaves the saved settings and knob values at their base, and the targets and depths are restored on load: PolyFlux's module check.
- Each change in a MOD input's menu is one undo step, named after its item: PolyFlux's module check.
- PolyFlux's CPU use with both MOD inputs patched is measured: the benchmark, recorded in `docs/performance.md`.
- `make quick` and `make core_tests` pass.
- Spot check: a slow LFO into MOD 1, ticked to the tempo, speeds and slows every channel together.

### M5f - PolyFlux Panel Art

- **Status**: ⏳ Planned
- **Goal**: PolyFlux's panel art is drawn over its approved layout, in the look of PolyQuanta's new panel.
- **Depends on**: Assignable CV Inputs on PolyFlux, which settles the last of PolyFlux's controls on the panel.
- **Starts when**: Once the developer approves PolyFlux's layout as its feature milestones leave it.

#### Scope

- A session draws PolyFlux's panel in the look of PolyQuanta's new panel: a plain background, with its title, outlined in Righteous by `helpers/outline_text.py`, centred between the top screws instead of a name badge, under the sections and labels the layout keeps drawing, within its side margins, as **Title between the screws**, **Labels drawn by the module** and **Side margins** in `docs/design.md` say.
- `README.md` gains PolyFlux's panel image.

#### Traps

- Rack draws only an SVG's paths, shapes and gradients, never its `<text>` or `<image>` elements (read in the Rack SDK's `dep/include/nanosvg.h`), so any lettering added to the art is converted to paths, as Rack's panel guide asks (https://vcvrack.com/manual/Panel).
- The art is drawn to the widget's mm constants, which are kept in step with it by hand.

#### Acceptance

- `make quick` and PolyFlux's module check pass.
- Spot check: in VCV Rack, every knob, button, jack, readout and light of PolyFlux's sits on its drawn place and label.

#### Release checks

- Manual: PolyFlux loads from the release's Linux and Windows packages, and its panel reads clearly at Rack's 100% zoom.
