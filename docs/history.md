# FUNmodules History

What landed on main, by date, newest first: what changed and why, the decisions made, and the numbers worth keeping. Its format is in the tracker skill. The full entries of milestones completed before this history began are in `git show 2deafb7:MILESTONES-COMPLETED.md`, and converted entries mark the developer's decisions only where the record of their round named them.

## 2026-12-16

### M3m - Theme Files

- Theme Files is complete: the plugin's nine themes ship as theme files, and users' own theme files in the plugin's themes folder in Rack's user folder list beside them in "Color ▸" and "Default color ▸", with "Import theme file…" in "Theme ▸", so anyone shares a theme by sending its file.
- A patch or the plugin's default naming a theme whose file has gone keeps its name and saves it back, showing the default's color, or Orange for the default itself, with its menu marking it missing, so the theme shows again once its file returns.
- The folder is read again as a patch opens, a module is added or the module menu opens, not only when "Theme ▸" opens as planned, since a file copied in with a patch open would otherwise show missing until the menu opened and then recolor the panel.
- The review's fixes moved the Scala import's, the presets' and the theme import's system dialogs into one shared set, and made every test compare a reason with the code's own rather than retyped text; a re-import whose file name differs only in letter case on Windows or macOS was left, since it doesn't come up in normal use.
- The spot-check theme, Citrus Grove, reproduces a look the developer built in the theme builder, all but its knobs alternating by channel, which only Theme Builder's per-channel picks can draw (the developer's: "have it make the spot check theme file reproduce this theme").
- The developer tested `v2.3.0-dev.37` on the CachyOS desktop on 2026-12-16, importing Citrus Grove and seeing it on PolyQuanta and a joined Blank: "the test theme loaded fine." The missing-file case rests on `module-check`.

### Docs: Plan channel display colors in theme files in M3n

- Theme Builder gains theme files that name each channel display's color, with a "Match theme" pick as a new module's default, so a theme whose look uses the display colors carries them (the developer's: "channel displays should be able to be specified in the theme as well. with a "Match theme" setting as the new default. it'll be needed for themes that use the colors in the displays. otherwise you couldn't recreate the rainbow theme for example. but that can come in the next milestone."); where the pick sits stays an open question for the milestone (the developer's: "we'll decide in the milestone. leave it open.").

### M3m: The plugin's nine themes ship as theme files, read at its start

- The nine themes moved from code into JSON theme files in `res/themes/`, read at the plugin's start, so a new theme is a file and a line in the index, the first part of letting users build and share themes without code; panels render byte-identical to main's, and patches and Rack's settings save the same theme words.
- A theme file's picks for single parts are read, checked and written but not drawn yet, since the builder settles how each part is labelled.
- The review found that jansson's own file functions can't open a path with a character outside Windows's code page, such as an accented letter in the user's name, so every file the plugin reads or writes, the theme files, presets, the Scala import and the layout export, now goes through Rack's, and a module check scans the source to keep it so.
- The theme code was split so each part depends one way: the theme file format, one library holding the loaded themes and every lookup of them, and the display colors in a file of their own.
- M3m had started with its two open questions on the builder's UI unsettled, so the theme builder and the README's new image moved to a new milestone, M3n - Theme Builder, where they stay open until it starts; the theme file format is expected to change with the builder.
- Two review rounds; every new test was shown failing first, and all 45 panel preview renders matched main's (2026-12-16, CachyOS desktop).

### M3l - Panel Design

- Every panel became a silkscreen print over a plain panel color, one of nine, replacing the four themes matched to Bogaudio's; the developer asked for the milestone while testing MOS Scales and Reference Pitch ("we should add custom components. various knobs, switches, jacks, lights, screws, etc.") and set the look: "basically like a silkscreen design over various panel base colors, with matching components."
- The knob, jack and screw are the plugin's own shaded SVGs in all nine colors, picked after comparing drawn and SVG parts in Rack (the developer's: "i'd prefer SVG components so we can do proper shading to make them look somewhat realistic"), each readable on a panel of its own color ("i should be able to put orange screws, jacks, or knobs on an orange panel and still be able to tell they're there"); the switch and button stay placeholders, the first parts the new maker replaces.
- Each module's theme is a color and a mode, Light, Dark or Auto, defaulting to Orange in Auto (the developer's: "orange, that's the signature look."), and Rainbow, the developer's own design of seven bands drawn as one arch across a joined set, is the first extra theme (the developer's: "this milestone isn't done until the theme builder system is fully built and there's at least one extra color setting.").
- Each channel's name and reading became one display at the top of its block, and the strip's four boxes one display with its arrows lit inside, in place of the channel lights (the developer's: "i think that'll be a much cleaner design and look a bit more realistic"), with display and ring backgrounds on the light layer so the panel still reads with Room brightness down ("the whole point was so they look like light bleed from the displays").
- A joined Blank follows its main module's theme, and a bypassed module looks switched off, its light layer dark and nothing faded, both by the developer's rules, now **Joined panels** and **Bypass** (the developer's: "it's a nice detail to have that adds a lot to the realism.").
- Theme files, the theme builder for users and the README's new image moved to M3m - Theme Files so the settled panel could land (the developer's: "a, but in it's own milestone", and "the panel design is pretty much settled at this point."), and CLAUDE.md's docs list names the component SVG maker's README (the developer's: "ok, the CLAUDE.md edit at landing is fine too").
- Removing the channel lights made every benchmark row 2–8 ns faster (measured 2026-12-15 on the AMD Ryzen 9 7950X).
- Spot checks passed on each slice from v2.3.0-dev.25 to dev.36, the last Rainbow Light and Dark with a joined Blank and the module browser's preview ("1 - looks good 2 - looks good 3 - looks good"); the advisor's review before landing found two dev-build menus that read a removed module, fixed with a module check.

## 2026-12-14

### Docs: Let the harness's preview target run without approval

- CLAUDE.md's commands that run without approval now include `make -C tests/harness preview`, so each Panel Design round can render its looks for the developer without asking first (the developer's: "yes, add it.").

### Docs: Name the panel text outliner and src/core/ui's file map in CLAUDE.md's docs list

- CLAUDE.md's docs list names `helpers/outline_text.py`, the panel text outliner, beside the scale converter, and `src/core/ui/README.md`'s map of the folder's files, which moved there from the architecture doc.

### Docs: Plan the strip arrows inside their display boxes in M3l, lit with a hover level

- The strip's arrows move inside their display boxes, lit in the display color, dim while greyed, brighter at rest and full on hover, in place of a hover tint picked per theme (the developer's: "or we put the arrows within the display boxes so they use the display color and then make their brightness use different levels for disabled/normal/hover which might be nicer.", then "1 - b"), built in Panel Design rather than on Reference Pitch's testing branch ("2 - a").
- Panel Design also gives the module template the plugin's own jacks and screws, which a review of Reference Pitch noticed still uses Rack's plain jack.

### M3k2 - Reference Pitch

- Every tuning sits on a reference pitch from 15 standards, A4 = 440 Hz in a new module, the Root menu lists one period from the reference note, and every note is named on the reference's own 12-EDO; the developer asked for it after Pythagorean's A4 read 438.51 Hz: "so that reference pitch is always that reference pitch."
- The shift joins the note the quantizer plays, before the strength blend, so 0% leaves the input as it is (the developer's: "turning strength down should produce out of tune notes"), and presets hold the reference with the tuning (the developer's: "the presets store the tuning right?").
- "Output units ▸" offers Hertz and cents from C4, from A4 and from the reference (the developer's: "i'd add a forth "Cents from reference (¢)" to automatically use whatever the selected reference pitch is").
- The panel's title and maker's marks became SVGs, a new Black theme joined, and the strip's boxes each became as wide as their widest value, PRESET taking the rest (the developer's: "every field should be sized to it's largest option and then the preset field can take the remaining space").
- Fixes from testing, v2.3.0-dev.16 to dev.24: Nearest as the default rounding, STEP and DEPTH landing on steps, a channel's own Initialize, rings going dark while their knob does nothing (the developer's: "the dimmed knob arcs should probably just be dimmed to 0% instead of 50%"), box text centred on its capitals, and SCALE's arrows stepping through the MOS modes after the named scales (the developer's: "the MOS scales exist but the arrows can't get to them"), skipping modes a named scale matches ("1a is fine for now").
- A dev-build-only "Theme builder ▸" recolours each part of the drawn panel (the developer's: "i want to try to build a few theme options"), and the harness's "preview" target renders the panel without Rack, with Share Tech Mono committed under its licence ("1 - a" to each).
- The README's new image and the strip arrows' hover look moved to Panel Design (the developer's: "perhaps we should land the current milestones and add a dedicated design milestone as the last milestone for this release where i'll get the final screenshot", and "1 - b", "2 - a").
- Tested with MOS Scales on one testing branch from v2.3.0-dev.16: dev.23 passed ("ok, seems fine mostly."), then the review before landing found tuning switches counting steps from each tuning's first note, which placement had moved, so dev.24 counts by pitch from middle C (the developer's: "sure, fix it now"), and it passed on 2026-12-14: "works, land it."

### M3k1 - MOS Scales

- The Scale menu's "MOS scales ▸" replaced "MOS presets (current EDO)", whose generators were each EDO's four smallest coprime ones, so only 366 of its 2100 items were MOS scales within 4:1 (the developer's: "i always felt the options didn't make a whole lot of sense").
- Each EDO and non-octave tuning offers its MOS scales of 4 to 24 notes, at most 6:1, from the generators nearest ten just intervals, every mode brightest first, by size, then generator, then mode ("1 - a", "4 - a", "5 - a"; the developer's: "6:1 and 4–24").
- The menu and the SCALE box share one MOS test in integers, since the plugin builds with -funsafe-math-optimizations; it agrees with the report's float test on all 162,196 chains of 2- to 120-EDO.
- The SCALE box shows a named scale by its name alone and a MOS by the menu's labels joined, with generators in backslash notation such as "gen 18\31" (the developer's: "mostly option 1", and "The usual way to write EDO steps uses a backslash").
- 47 of the 294 preset scales' MOS readings changed with the new test, such as every Chromatic losing its MOS.
- The table differential tests grew from 26.48 to 28.46 million checks, and make core_tests took 36.8 s against main's 34.9 s (measured 2026-12-13 on the CachyOS desktop).
- Built beside Reference Pitch and tested and landed with it (the developer's: "if both are running/testing together their milestones should be grouped first."); the spot check in 31-EDO passed on v2.3.0-dev.16, and the final build, dev.24, on 2026-12-14.

### Docs: Plan Panel Design in M3l, the plugin's own components and themes built in the theme builder

- v2.3.0 ends with a design milestone, after MOS Scales and Reference Pitch land with the theme builder still in the dev build (the developer's: "we should add custom components. various knobs, switches, jacks, lights, screws, etc. perhaps we should land the current milestones and add a dedicated design milestone as the last milestone for this release where i'll get the final screenshot. the theme builder gets it's fixes and stays for now.").
- The themes start as Light, Dark, Dark low contrast and Orange, each a set of the theme builder's picks, matched to Bogaudio's themes, which the developer plays beside, and more may join (the developer's: "1 - a mostly, i may end up adding more themes/colors potentially.").
- Each component is tried both drawn by the plugin's code and as light and dark SVG files, and the developer picks one way for each (the developer's: "we can try both options.").
- The README's final image moves here from Reference Pitch.

## 2026-12-13

### Docs: Name the Xenharmonic Wiki as the source for tuning facts

- `CLAUDE.md`'s **Tuning sources** has sessions read and cite the Xenharmonic Wiki for tuning facts, microtonal ones especially, which came up when the MOS labels took its backslash notation for a generator's steps (the developer's: "Xenharmonic Wiki is definitely the correct source for this information. i'd probably record that in the project instructions so sessions use that as a source when needed for anything related to tuning, particularly microtonal ones.").
- Its pages refuse the fetch tool, so sessions read them through web search results, which quote them.

### Docs: Record how maqams could play as more than their notes as an open question

- The maqam presets are fixed note sets, several of them a Western scale's, while a maqam is built from ajnas, resting notes and melodic direction (the developer's: "we might have to rethink how Maqam is implemented in the module, though"), so **Maqams** asks which of those a quantizer should play.

### Docs: Record Directional Snap playing past a slewed glide's landing

- A known issue records the blip of the next scale note at the end of a Slew → Quantize rise with Directional, found in the test of MOS Scales and Reference Pitch, and left unfixed for now since it can sound good as an effect (the developer's: "we'll leave it for now (it can sound nice as an effect so not sure if i want to fix it)").

### Docs: Group MOS Scales and Reference Pitch as M3k1 and M3k2, built at the same time and tested together

- MOS Scales and Reference Pitch become one group, built at the same time in two sessions, then tested and landed together, so both are ready for one test (the developer's: "was wondering if you could run both overnight so they're ready to test together when i get up." and "if both are running/testing together their milestones should be grouped first.").
- MOS Scales still takes the Scale header's "MOS 12/gen 1" fix from Reference Pitch.

### Docs: Plan MOS Scales in M3k, real MOS scales by size, generator and mode, before Reference Pitch, now M3l

- The Scale menu's MOS presets were never chosen: a 2025 overhaul read a table of note counts as generators and replaced it with each EDO's four smallest coprime generators, so of 2100 items 366 were MOS scales within 4:1, and only 7 EDOs offered their fifth (measured by the MOS presets report; the developer's: "i always felt the options didn't make a whole lot of sense.").
- "MOS scales ▸" will offer each tuning's real MOS scales of 4 to 24 notes whose generator is its nearest step to one of ten just intervals, 3/2 first, so every tuning offers its fifth's scales and the families musicians name.
- They run by size first, as the header reads (the developer's: "or should it be organized like it's displayed in the readout: "MOS 7 ▸ gen 4 (LSLSLSS)" instead of "Generator 4 ▸ 7-note (LSLSLSS)"?"), then generator, then every mode, brightest first.
- A scale's large step may be up to 6 times its small one, in place of the report's 4:1, keeping magic's 7- and 10-note scales (the developer's: "6:1 and 4–24").
- The header's detection takes the same test, so two step sizes alone no longer make a MOS, generators sharing a factor with the EDO count, and equal scales show none. That fix moves here from Reference Pitch, which becomes M3l.
- `TODO.md` gains a check of 29- and 34-EDO's "Superpyth" descriptions, whose fifths are 703.45¢ and 705.88¢.

### Docs: Trim the 0% strength cases from Reference pitch and Output units

- **Reference pitch** and **Output units** drop their sentences on what a 0% or lower strength does, since strength is mostly at 100% and a lower one pulling notes off the reference is expected (the developer's: "a majority of the time strength is going to be at 100%. turning it down is expected to usually produce out of tune notes generally.").

### Docs: Record keyboard mapping as an open question

- `docs/design.md`'s open questions gain **Keyboard mapping**, each key of a MIDI keyboard playing one step of the tuning or one note of the scale, as a pick on PolyQuanta or on an input expander (the developer's: "an option to map a MIDI keyboard to the chosen tuning. so like each key would play one step of the chosen tuning." and "or maybe that'd be better as an expander module to have more options for how you want it to map (like maybe map the chosen scale so every key is in the scale)?").

### Docs: Move the unused logo SVGs out of the packages in M3k's last slice

- `res/images/logo.svg` and `logo-1.svg`, about 205 KB each, ship in every package though nothing in the plugin uses them, so M3k's last slice moves them to `docs/images/` beside the README's image.

### Docs: Plan a reference pitch under every tuning in M3k, with the Root menu, the notes' names and the cents readouts counting from it

- Every tuning moves so its note nearest the reference note lands exactly on a reference pitch picked from 15 standards, A4 = 440 Hz in a new module (the developer's: "a concert-pitch setting (for doing 442, 444, 415, 432, etc - all the common ones) + spacing the tunings from A4 instead of C4. so that reference pitch is always that reference pitch."), each standard with its own note, so Scientific pitch is C4 = 256 Hz (the developer's: "might have to actually be able to choose the reference note itself too for certain options. notably Scientific pitch which is C4 = 256 Hz").
- The 15 standards are the developer's list, checked against published sources by the reference pitch report, which named 422.5 Hz Handel's fork and found the sources giving 452–457 Hz for American high pitch, where 456 Hz stays.
- Presets hold the reference with the tuning, in place of leaving it out with the panel's look (the developer's: ""presets saved from the PRESET box leave it out" doesn't make sense. the presets store the tuning right?").
- The input is read as notes of Rack's standard, and the shift joins the note the quantizer plays before the strength blend, in place of after it, so a channel at 0% plays its input untouched (the developer's: "generally i'm not inputting in-tune notes into the quantizer...that's kind of the whole point of the quantizer." and "turning strength down should produce out of tune notes.").
- The Root menu lists one period in pitch order from the reference note (the developer's: "the root menu now lists the notes in order starting with the reference note."), each row where its root lands, without step numbers (the developer's: "i'd probably just drop the numbering"), and with octave numbers only in non-octave tunings, whose notes' names change from one period to the next (the developer's: "yes, non-octave only").
- "Output units ▸" counts cents from C4, from A4 or from the reference, beside Hertz (the developer's: "i might actually want both of the options for the cents readings. i could see both being useful." and "i'd add a forth "Cents from reference (¢)" to automatically use whatever the selected reference pitch is.").
- At 440 Hz 12-EDO plays as before, while four shipped presets move: 31-EDO meantone +9.68¢, 5-limit just +15.64¢, Bohlen-Pierce +22.17¢ and Werckmeister III +11.73¢ (measured by the report's Python mirror of the code's arithmetic, on the CachyOS desktop).
- The fix for "MOS 12/gen 1" rides along, and Scale List and Morph's tables also rebuild when the reference changes.

### M3j - Output Units and Panel Art

- PolyQuanta's readouts show each channel's output in Hertz by default, by Rack's standard of 0 V at C4, 261.6256 Hz, or in cents, from "Output units ▸" in the Panel section. A patch saves the pick, presets saved from the PRESET box leave it out with the theme, and Initialize returns it to Hertz.
- Hertz reads to two decimals and in kHz from 10 kHz up, and its widest text, "267.90 kHz" at 10 V, fits the readout box unchanged, since Share Tech Mono draws every glyph it uses at one width.
- The README shows the developer's screenshot of the new 50 HP panel at 800 px wide, up from 480. The image moved from `res/images/` to `docs/images/`, since every package ships all of `res/`, so the Linux package drops to 385 KiB with no PNG (measured on the CachyOS desktop).
- The scale box's "MOS 12/gen 1" for every note of 12-EDO is an equal scale, with one step size, rather than a MOS, which has two. Its fix waits for the reference pitch milestone, which renames the same menus' notes and retakes the README's image.
- Tested on v2.3.0-dev.12: a new PolyQuanta's readouts showed Hertz, and "Output units ▸" switched them to cents and back (the developer's: "spot check passed.").

## 2026-12-12

### Docs: Plan Output units, Hertz or cents for the readouts, in M3j with the README's panel image

- In place of a look pass, M3j gains an "Output units ▸" pick in the Panel section, showing each channel's readout in Hertz or cents (the developer's: "panel is mostly fine. there's only one thing i've been thinking of changing: * add an option for "Output units" under the panel menu section. * options are "Cents (¢)" (current) and "Hertz (Hz)" (new) * add the conversion math to display the Hz output of each channel."), and becomes Output Units and Panel Art.
- A new module shows Hertz, by Rack's standard of 0 V at C4, 261.6256 Hz (the developer's: "make Hz the new default. i think it's more useful as a reading of the outputs."). The units are the panel's look, so presets saved from the PRESET box leave them out and Initialize resets them.

### Docs: Move M3j's shipped presets to TODO.md's ongoing work, and renumber New Panel Art to M3j

- Tweaks and Shipped Presets became TODO lines that never block a release (the developer's: "i think we'll take M3j - Tweaks and Shipped Presets and convert it to TODO items that can be done whenever and don't block the milestone completion."): tuning the shipped presets by ear is an ongoing line, and each tweak becomes its own line when the developer lists it. New Panel Art, now v2.3.0's last milestone, takes its ID (the developer's: "oh and M3k becomes M3j").
- TODO.md splits into an Ongoing section and a One-off section, each grouped by topic, a layout the tracker skill now gives every project's TODO.md (the developer's: "everything on the TODO that's ongoing work like that should move to an "Ongoing" section, and still organized by topic like "Scales and tunings", "Presets and defaults", etc.").

### M3i - Lit Displays and Knob Rings

- PolyQuanta's name boxes, readouts and global strip boxes draw their text on Rack's light layer, so it stays bright when the room is dimmed and on a bypassed module, in styles shared in the core for every later module (the developer's: "all the text displays (channel names, settings strip on top) should illuminate like the per-channel output readings. ideally using a shared style, possibly with the ability to select color for each channel/display." and "the shared styles go into the core for reuse on other modules.").
- Each knob's grey dots became a light strip, black where unlit and glowing by Rack's Light bloom, lit in the channel's color to the knob's setting and in its CV color on the stretch CV moves it (the developer's: "if possible, also make the knob arcs into light strips. change the grey dots to a black strip. then the knobs setting becomes white light, with the CV display using the channels color. default color should be orange to match the panel. should work with racks light bloom setting."). Since a light over another adds to it, each part of the strip is lit once, and a channel whose two colors are the same lights one arc to where CV moves the knob, a rule that began with the White channel (the developer's: "it would have to basically control the white illumination directly since you couldn't overlay the white over white when the CV reduces the set value.").
- The glow first followed Rack's halo rule, four times a light's radius, which made the 0.45 mm strip's glow 0.9 mm wide, reading as the strip's own blurred edge (the developer's: "the light bloom on the arcs looks kind of weird. like it doesn't spread out quite like how you would expect."). It became two ramps set in mm, a brighter one over 0.5 mm and a faint wash to 1.7 mm, about the widest that keeps neighbouring rings' glows apart, since their strips come 3.45 mm apart at the nearest.
- Each channel gained a CV color beside its color (the developer's: "maybe it'd be better to be able to set both the main channel color and the CV color." and "if both are set the same it uses the current system white on white uses."), which "Copy settings to ▸" copies with it (the developer's: "only one change: the channel main color and cv color should be copied with "Copy settings to ▸""), and a CV pick that follows the channel's color (the developer's: "add an auto/match option to the CV color that matches the channel color.").
- Eight colors, and "Strip color ▸" became "Display color ▸", with global "Channels ▸" and "CV ▸" picks, Rainbow and Reverse among them, that each channel's Match global follows (the developer's: "add color options so we have "White, Red, Orange, Yellow, Green, Blue, Indigo, Violet" so each channel can have it's own color." and ""Reverse" flips the channel colors so channel 1 CV matches channel 8, 2 matches 7, etc."). Reverse takes the color channel 9 − n shows, its own pick included, and presets from the PRESET box leave the three global picks out with the theme, so the shipped presets hold Match global. Indigo is CSS's mediumslateblue, #7B68EE, since true indigo, #4B0082, is too dark on a black box.
- A new module lights every channel and its CV in the display color, Orange, in place of the Rainbow first asked for, which stays a pick (the developer's: "make the default channels setting "Match global".").
- PolyQuanta grows from 48 to 50 HP with a 1 HP margin of background down each side, and the template keeps its controls inside the same margin, so in a patch saved before, a module touching PolyQuanta's right side needs moving.
- Tested on v2.3.0-dev.11 after each round: the glow and the CV color (the developer's: "looks better now."), the eight colors (the developer's: "everything works as expected"), and the new default (the developer's: "everything works, land it").

### Docs: Plan a toggle for each side's margin, built with the expander link

- Each module's left and right margins become toggles in its Panel section's "Margins ▸", both on in a new module, so a module joined to an expander can drop the background between their frames (the developer's: "could that be a setting per-side in the Panel section of the menu? like a Margins -> Left, Right toggle options. both default on so it looks right when standing alone, but you can remove either sides margin when adding expanders.").
- The developer took every recommendation: "All recommended". They're built with the expander link, beside Add Expander's code that pushes modules aside. A toggle keeps the module's controls in place on screen and moves the modules joined on that side with its edge, and presets from the PRESET box and Initialize leave the margins as they are.

### Docs: Name the stand-in expanders in the set rule's tests after the scale and input expanders when the scale expander is built

- The scale expander's layout module renames the stand-in ChordMorph and CvInput kinds in the set rule's tests and comment to the scale and input expanders, as **Joined panels**' examples now name them.

### Docs: Plan v2.4.0 as a scale expander beside PolyQuanta in place of PolyQuantaXL, with a signal chain for each channel

- v2.4.0 becomes Scales in Motion, built from expanders that join PolyQuanta's set rather than a second, wider PolyQuanta (the developer's: "i do want to create some extension modules that snap onto the main modules to expand their functionality. that might honestly replace the XL module plan if we can get that working.", then "1 - a"). XL's features that a module beside PolyQuanta can't use, such as its 16 channels and two-input mixing, are dropped (the developer's: "the XL plan was written a while ago so some of the planned features might just be dropped. whatever still makes sense as expander modules can replace it's current plan.").
- Its one expander holds a list of scales that POSITION morphs through and ADV and RESET step through as a progression, on either side of PolyQuanta (the developer's: "3 - a, but is it possible to let the expander be on either side?"), with no other inputs for now (the developer's: "6 - none for now, but some might be added once we get it working. or that might become it's own "input expander" module.").
- The list is PolyQuanta's setting, its first entry the home scale that the SCALE box, arrows and Scale menu set as they do now (the developer's: "4 - probably a, but how would it interact with the polyquanta scale menu?"). The plan's review found that chord presets are masks counted from the root, so each entry got its own root, kept as a distance from ROOT so moving ROOT transposes the list (the developer's: "1 - a"), and RESET clears ADV's steps rather than returning to the first entry, so the knob sets where a progression starts (the developer's: "3 - a").
- PolyQuanta reads the expander's knob and jacks itself, so a chord change and a note on one clock act on the same sample, and the link uses Blank's allocation-free set rule, so the right one of two expanders of a kind joins (the developer's: "3 - b, the "favor the left" is for the expanders/blanks, which matches the main modules "favor the right". so the rules are consistent with each other.").
- A main module's "Add Expander ▸" adds the expanders that fit it and shows those attached (the developer's: "we'll add a menu like the path set modules have that allow adding expanders (and showing which are already attached) to any module that is compatible with those expanders.").
- Each channel's signal chain and strum switch move into its name box's menu, since they need no panel room (the developer's: "2 - a"). PolyFlux depends on Lit Displays and Knob Rings instead of XL and takes Channel sets from XL's plan.

### Docs: Plan a margin of background down each side of every module, starting with PolyQuanta in Lit Displays and Knob Rings

- PolyQuanta grows from 48 to 50 HP, so its background shows down both sides of its sections, as it does above and below, and the template and every later module take the same margin (the developer's: "i think i'd like polyquanta to gain 1 HP on each side for the background. it looks much better with the border all the way around it. we'll make that the default look for the modules i think.").

### M3h - Blank Panel

- Blank, a plain panel registered as `Blank`, drops in at 1 HP and resizes from either edge a whole HP at a time with no upper limit, its width saved with the patch, and draws its background straight with nanovg each frame rather than through a framebuffer, so a very wide Blank costs nothing extra at a high zoom (the developer's: "i want to create a resizeable blank panel module (from 1 HP to infinite HP)", and on its new width, over the recommended 4 HP: "3 - b, 1 HP so you can easily insert it into a 1 HP gap without having to resize and drag it in.").
- Every module shares one theme system, as BogAudio's modules have theirs: its own pick, Default, Orange, Dark or Auto, saved with its patch and left out of presets saved from the PRESET box, and "Default to Orange", "Default to Dark" or "Default to Auto" as a plugin-wide default in Rack's settings, starting as Orange (the developer's: "same orange, dark grey, and auto options. but made similar to how bogaudio has it."). PolyQuanta's and the template's SVG panels went, so every panel is drawn in code (the developer's: "i think the panels will stay mostly/entirely drawn in code for faster development right now.").
- Screws follow one shared rule by width, each over a rail hole: one at the top and one at the bottom in line at 1 HP, top-left and bottom-right at 2–8 HP, the four corners at 9–13 HP, and four 1 HP in from the side edges from 14 HP, as PolyQuanta's now are, with the bottom ones on Rack's own row at 372.5 px (the developer's: "the screws must always align with Racks screw holes.").
- FUNmodules modules side by side form sets that read as one panel, with no border between them and their screws placed by the set's whole width (the developer's: "so they truly look like one expanded panel that follows the screw placement rules we just added."). A set has one main module, Blanks that never touch each other, and one expander of each kind, a Blank or expander joins the main module on its left and a main module counts the expander on its right, and a module with no main module stands alone (the developer's: "the "favor the left" is for the expanders/blanks, which matches the main modules "favor the right". so the rules are consistent with each other."). The rule is one allocation-free core function, expanders included, for the scale expander to use.
- A joint first showed a thin dark line at most zooms, since Rack clips each module at its box with nanovg's scissor, which fades across a device pixel: a model of it showed up to 48% of the rack behind showing through, at 20,310 of 22,560 zoom and position pairs. Each joined side now cuts on a device pixel edge, with nothing showing through at any zoom, where MindMeld's MixMaster paints 0.3 mm past its edge, which covers it only from about 113% zoom (the developer's: "there must be a way to fully close the gap since MixMaster and it's AuxSpander don't ever show a gap when connected.").
- The first review found no bugs. Its fixes gave every module a shared Panel section with its own undo scope, moved the Rack-free theme and screw code into `src/core`, and trimmed `docs/architecture.md` from 50,523 to about 43,300 characters by moving what didn't belong to its home rather than splitting it (the developer's: "i'll bet the architecture doc is cluttered with information that doesn't belong there per the doc rules. check that before creating a separate README doc."). A paste that widens a Blank moves it to the nearest free place, and its left edge won't drag while Rack's module positions are locked, two quirks of Rack's own Blank (the developer's: "2- b if possible"). PolyQuanta's description became "8-channel expressive polyphonic quantizer" (the developer's: "4 - a, but use "8-channel expressive polyphonic quantizer" matching the title."), and `TODO.md` holds Blank's later options (the developer's: "5 - c, the blank module will likely get other options later.").
- `addScrews` went once every panel placed its own screws, asked under the rule on unused core code, while the screw rule and its placement stay shared (the developer's: "2 - a, the layout code the chooses where the screws go is still shared, right?"). The joined panels' review found a stale neighbour link that an undo can bring back, now ignored unless the two modules touch, and a catch-up frame its test never needed, now tested (the developer's: "1 - a").
- Tested on v2.3.0-dev.10: Blank and its screws first (the developer's: "oh and the blank panel and screw placement both seem to work fine."), then the joined sets after the seam fix (the developer's: "everything seems to work as expected.").

### Docs: A knob ring lights each part of its strip once, and a White channel's ring shows where CV moves the knob

- Each knob ring lights the stretch CV moves over in its channel's color and the rest of the setting's stretch in white, since a light over white shows white, and on a White channel it lights white from the knob's zero to where CV moves it (the developer's: "it would have to basically control the white illumination directly since you couldn't overlay the white over white when the CV reduces the set value.", then "1 - a").

### Docs: Plan lit displays and knob rings in each channel's color, as the next milestone

- Plans Lit Displays and Knob Rings, asked for after the Blank test: lit text for the name boxes, readouts and global strip, in a color each channel picks from its name box, Orange by default with White, Green and Red, and knob rings as light strips glowing by Rack's Light bloom, in shared styles (the developer's: "the shared styles go into the core for reuse on other modules."). Presets hold the channels' colors and leave out the strip's (the developer's: "3 - probably option a / 4 - probably option a for now"), and the two milestones after it moved down a letter.

## 2026-12-11

### Docs: CLAUDE.md holds the project's rules and points to the docs for what each command, check and module does

- `CLAUDE.md` keeps only the project's rules and points to the docs for what each command, check and module does, and the project-setup skill's standard now says the same for every project (the developer's: "i feel like most of that is clutter in the rules files and the rules file should just point to the proper docs for those details. ideally the rules file should be written so it only needs minimal updates, mostly when rules change.").

### Docs: Plan Blank, a resizable panel, with a shared theme and screw rule for every module

- Plans Blank Panel, inserted ahead of the tweaks milestone: a resizable Blank, one theme system for every module with its own pick and a plugin-wide default, and one rule for placing screws by width (the developer's: "actually another small milestone i'd like to insert next and shift the rest down").

### Docs: Plan an open milestone for tweaks and tuning the shipped presets

- Plans Tweaks and Shipped Presets, an open milestone for the tweaks the developer asks for after playing the new PolyQuanta and for tuning the shipped presets by ear, as its own milestone ahead of New Panel Art (the developer's: "add the milestone but per the rules it gets it's own letter M3h since it's being worked on by itself and New Panel Art moves down a letter to M3i. the todo line for scales stays as an ongoing TODO item for now.").

### M3g1 - Mod Inputs

- MOD 1–8 add CV to their channel's 16 knobs, poly channel k to knob k in the block's reading order, and MOD ALL to every channel's, 10 V a knob's full travel, stopping at its ends, with WAVE and OCTAVE snapping as their knobs do, and a cable moves only the knobs it has channels for, so a mono cable moves only STEP.
- The engine adds the CV to its own copy of the knobs, so the settings, the knobs and saved patches keep their base values, and each knob's ring draws an orange arc from its setting to where CV moves it, hidden while the module is bypassed. "Sample CV arcs" left the Panel section.
- The cost came first: with CV moving every knob of every channel on every sample, the plain build took 572 ns a sample against main's 214, and 519 once its limit was written to vectorize. The engine skips the work while no MOD jack is patched, so an idle MOD strip costs nothing, and otherwise follows CV on every sample, since updating the TIME, RATE and CURVE knobs every 32 samples would have cut the worst case to 330 ns but made audio-rate CV on RATE alias.
- A Rate that CV raises from 0 restarts the vibrato from the note, after its delay and swell, as the knob raised from 0 does.
- The review before the test found the rings trailing a dragged knob, since Rack smooths a drag and the engine played the smoothed value, and freezing while bypassed, so each ring now draws its setting moved by its CV. Each knob's ends and snap got one home, shared by the module, the engine and the rings, and MOD ALL is folded into each channel's CV before the shared engine, which takes per-channel CV in volts for PolyQuantaXL and PolyFlux to reuse.
- Measured 2026-12-11 on a Ryzen 9 7950X with VCV Rack open, 30 runs each alternated with main's build: every row with nothing patched within -2 to +14 ns of main's, and every MOD input moving every knob 502 against 209 ns with the vibrato and 526 against 175 ns with Constant time glides, 2.5% of a sample's budget.
- `CLAUDE.md` names the MOD inputs and the rings among what `module-check` covers.
- Tested with Presets on v2.3.0-dev.9 (the developer's: "it's good enough for now").

### M3g2 - Presets

- The PRESET box keeps the user's presets in Rack's own preset folder for PolyQuanta, as `.vcvm` files that Rack's Preset menu lists too, and its menu lists the user's presets, or "(None)", and the factory presets by group, then Save, "Save as…" and "Open presets folder". A recall is one undo step.
- A preset holds everything the patch saves, the channel names included, as Rack's presets do (the developer's: "2 - b"). A preset saved from Rack's own Preset menu or as its default brings back the pick it was saved with, and a duplicated module keeps its pick, which the review found and Rack's v2.6.6 source confirmed (the developer's: "1 - b").
- The box shows the preset's name with a `*` while the module differs from it, by a fingerprint the patch saves, so the mark is right after an undo and a reload, and a patch saved with a pick reopens with the `*` after an update adds a knob or a setting.
- Each strip box's ◀ and ▶ wrap through its choices, greyed with a reason when there's nothing to step to: TUNING through a list of 54, the Tuning menu's 39 quick-pick EDOs and the non-octave, just and historical tunings, ROOT through every step, SCALE through the tuning's named scales, and PRESET through the user's then the factory presets. Only 6 tunings have more named scales than Chromatic, which `TODO.md` now aims at (the developer's: "6 - a, i'll probably add at least a few scales to every one of the quick picks eventually. this is an ongoing TODO.").
- Rack's Randomize gives the knobs fresh values, then picks a random tuning from TUNING's list and a random root and named scale of it, all undone in one step (the developer's: "9 - c").
- 15 presets ship in four groups, Chords, Glides and strums, Vibrato, and Tunings, written by `make -C tests/harness presets` from a table and copied into `presets/PolyQuanta/` by hand, which `CLAUDE.md` now lists. They're a first pass, to be tuned by ear next.
- The review before the test moved the arrows' rules and "Save as…"'s folder and name rules into shared code, gave the menu titles one home, and renamed the saved fingerprint's key while it hadn't shipped.
- Tested with Mod Inputs on v2.3.0-dev.9 (the developer's: "it's good enough for now").

### M3f - Vibrato Shapes

- Each channel's vibrato OFFSET, SWELL, WAVE, WIDTH and DRIFT knobs shape its wobble, each with its own "Apply to ▸": Offset moves the wobble below, around or above the note with Depth the farthest it goes from the note, a note's cycle starts on the note, Swell grows the wobble evenly after the delay, Width bends every wave, and Drift draws each cycle's length evenly within its amount. The waves live in the core's oscillator for PolyFlux's LFOs to reuse, and at the defaults the vibrato plays as before, its recordings moving by under 0.0001¢ through DEPTH's new taper (the developer's: "technically b i think is what people would expect with the name depth. what i expect to use the offset for most often is a kind of pitch bend effect.").
- DEPTH runs 0–300¢ on a square-law taper, with 50¢ at 41% of its turn, or with "Depth in steps" 0–3 of the tuning's steps, played as the nearest eighth, so a bend lands on a note in any tuning. A step reaches the tuning's real notes either side of the note last played, 112¢ up and 92¢ down from D in 5-limit just, and the average step at 0% strength. Switching converts by the tuning's average step, and a reset in steps gives 0.25 steps (the developer's: "i think a nice addition might be an option to lock the depth knob (per-knob) to steps that would be tied to the current tuning so it works regardless of tuning. raise the max depth to something like 300 cents or 3 steps", then "3 - b", "4 - a, but use eighth steps so you can still get a subtle vibrato in steps mode", and "1 - a makes sense. that's already what happens when you switch to steps mode.").
- "Steps stay in scale", just below "Depth in steps" and greyed while it's off, counts the scale's notes instead, so 1 step in C major is a whole tone up from C (the developer's: "6 - a, possibly with c as a second option on top. maybe call it "Steps stay in scale" just below "Depth in steps".").
- RATE runs from off up to 1 kHz on a log taper, 5 Hz at 42% of its turn, so the vibrato reaches audio-rate FM, where its square and ramps alias, left as any simple oscillator's (the developer's: "making the maximum vibrato rate higher to gain the ability to do some cool effects. probably with the knob being scaled so the low values stay reachable. opens up possibilities, especially with the mod CV input."). DEPTH's and RATE's params hold the knob's turn, so a patch from an earlier dev build loads them as other values.
- Each channel saves `depthInSteps1`–`depthInSteps8` and `stepsInScale1`–`stepsInScale8`, Copy settings and DEPTH's "Apply to ▸" carry both, and Initialize resets the settings before the knobs, since DEPTH's reset follows its channel's mode.
- `ChannelKnob::plays` and the oscillator's plain sine read went once nothing used them, asked under the rule on unused core code, while `Oscillator::reset` stays for later use (the developer's: "7 - a", "8 - a"). The random source moved into the core for Random strum and Drift to share, and the tuning's average step became one helper.
- With every channel's vibrato on, a sample takes 212 against main's 192 ns in Post and 200 against 178 ns in Pre, 200 ns with every shape knob turned and 217 ns with Depth in steps (2026-12-11, Ryzen 9 7950X, 30 alternated runs each).
- The review before the test found no bugs, and its fixes landed on the checks (the developer's: "2 - a", "Yes, send them"). The developer tried v2.3.0-dev.7, where the RATE range came up, then tested v2.3.0-dev.8 (the developer's: "test passed, land it"), and the last review's small fixes landed on the checks without another test.

### M3e1 - Change Gates

- CHANGE 1–8 each send a 10 V gate, as Rack's voltage standards give one (https://vcvrack.com/manual/VoltageStandards), at each of their channel's note changes, after any strum delay, and when a change of count adds the channel, and CHANGES carries all 8 on one cable. A patch's load, Initialize, an Undo that leaves the notes as they were, and a channel at 0% fire nothing, a channel joining at 0% included, the worker's call by **Raw voices at 0%**, and a leaving channel's gate ends with its OUT. One note-change detector in the engine finds the changes for every playing channel, and the vibrato now restarts from it rather than following the note itself.
- The jacks were built as 1 ms triggers and became gates in the developer's test of v2.3.0-dev.5, since an ADSR's envelope releases as its gate drops, so a 1 ms trigger barely plays it (the developer's: "i immediately notice that the change triggers actually need to be change gates, probably with a per-channel gate length (set in the channel name menu probably, with a reasonable default and range). the current triggers barely work on an ADSR module.").
- Each channel's gate length, 1 ms to 2 s on a log slider, 200 ms in a new module, is set in the name box menu's "Change gate" section with its own "Apply to ▸", above "Copy settings to ▸", which stays last. A patch saves it per channel as `changeGateSec1`–`changeGateSec8`, Copy settings copies it, and Initialize resets it (the developer's: "1 - a, but copy settings to stays at the bottom.", "2 - a sounds good. except 200 ms default. the ADSR i use has 0.2 s as the default attack.").
- A new note while the gate is high drops it for 1 ms, then raises it for a full length, so an envelope restarts on every note, a gap Rack's voltage standards leave open. A gate reads its length on every sample, so the slider acts on a gate already high. The gates were built on the testing branch rather than on this milestone's own, since they build on the settings, patch saving and menus Channel Knobs rewrote.
- Strum's start delay holding a fast-moving input went to `ISSUES.md` as **Strum holds a fast-moving input**, for a fix of its own: at ±1 V and 1 Hz in 12-EDO chromatic, 20 note changes in 2 s against 96, with notes held up to 337 ms (measured 2026-12-11).
- The review before the test found that every Undo republished the tuning and reset every latch, firing stray triggers, so a load now publishes only a changed tuning, and the review of the gates found that leaving an unequal tuning kept it, so the first Undo after still reset the latches, and a tuning change now clears it (the developer's: "2 - a", then "yes, send all four.").
- The benchmark's new row plays a new note on every channel every 5 ms, 175 ns a sample with gates against 172 with triggers (2026-12-11, Ryzen 9 7950X).
- Built beside Channel Knobs and tested with it on its testing branch, v2.3.0-dev.5 and then v2.3.0-dev.6 with the gates (the developer's: "otherwise, it seems fine. the change gates are a really nice addition to the module. sounds much better when doing glissando with slew -> quantize than triggering the envelope off the same gate used for the sequencer for the channel which is what i was doing before."). The last review's fixes landed on the checks without another test.

### M3e2 - Channel Knobs

- Each channel plays from its block's knobs, read into the engine every sample: STEP over one period of the tuning either way in its steps, OCTAVE in whole periods, STRENGTH, DETUNE, the rise's and fall's TIME and CURVE, and the vibrato's RATE, DEPTH and DELAY, a RATE of 0 turning it off. The menu items for quantize strength, detune, the vibrato and the octave shift go, and each knob gets its own "Apply to ▸". OFFSET, SWELL, WAVE, WIDTH and DRIFT do nothing yet.
- Each channel's rise and fall have their own time and curve, and their own Constant time and Every note, in a "Slew options" section with its own "Apply to ▸" in each TIME knob's menu, Every note greyed outside Slew → Quantize. The new `Slew` matches the old bit for bit when both directions share their settings, over 180 million samples (the developer's: "4 - a, but i'm curious. would the every note and constant time toggles apply separately to both rise and fall?", "5 - option b, and i guess that partially answers my question on #4", then "Per direction").
- The slew's on/off goes, since a time of 0 is no glide, and so does each channel's input Scale (the developer's: "7 - honestly, i think the per-channel scale can probably go. i pretty much never use it.").
- Each channel's 16 knobs take consecutive param ids, and the jacks take the panel's order left to right, POLY IN and POLY OUT after their strips, so a v2.2.0 patch loads its knobs on channels 1–4 and its IN, TRIG and OUT cables on IN 1, IN 2 and CHANGE 1, and a patch from this release's dev builds loads every knob and cable elsewhere, as **Old patches** allows (the developer's: "6 - option b, not worried about things moving around. i only have 1 testing patch currently and it's easy to fix. i'd rather have everything in the right order in code."). A patch saves `constantTimeRiseN`, `constantTimeFallN`, `everyNoteRiseN` and `everyNoteFallN`, and the strength, shift, detune, vibrato, slew on/off, input scale, Constant time and Every note keys go.
- Code in `src/core` that falls out of use stays unless the developer agrees to remove it, so the menu slider family, which this branch had removed, stays in the shared menu code, while `getFloatEntry`, `offsetKeepingShare` and `TuningModel::onPeriodChange`'s period arguments go, none useful any more (the developer's: "nothing in the core/shared code should be removed as dead code without asking me first. just because one specific thing (in this case this module) stops using something doesn't mean something later won't need it.", then "2 - b, unless you think any would be useful still").
- `docs/architecture.md` went from 49,932 to 34,901 characters by its own rules, details for one file moving into code comments and the core tests' notes into `tests/README.md`, rather than splitting it (the developer's: "before moving anything to it's own readme i'd first check it against the architecture doc guidelines. there's likely unneeded info that's bloated the doc over time.").
- Every row of the benchmark runs 17–38 ns a sample slower than main, 170 against 137 ns for 12-EDO major with LFOs, after caching each CURVE knob's power, which had cost 50–60 ns (2026-12-11, Ryzen 9 7950X, 30 alternated runs each).
- The review before the test found a strum hold reviving a broken Every note glide in one direction, fixed with a test (the developer's: "1 - a"). Tested with Change Gates on v2.3.0-dev.5 and v2.3.0-dev.6.

### M3d1 - Eight Channels

- PolyQuanta plays up to 8 channels, one for each panel block: channels 9–16's slew and step knobs and their lights go, the engine takes the module's channel count when it's built, and a patch saves and loads channels 1–8's settings only. `CLAUDE.md` calls PolyQuanta an 8-channel quantizer and `docs/performance.md` its 8-channel figures.
- Each channel plays its own IN jack, a poly cable there giving its first voice as Rack's voltage standards ask of a CV input, otherwise POLY IN's matching voice, otherwise with the Channels menu's new Channel spreading the nearest plugged IN above it, otherwise 0 V, through one core helper the core tests check without Rack. Spreading fills every channel with neither its own IN nor a POLY IN voice, so a channel past a narrower POLY IN cable's voices follows the IN above too (the developer's: "3 - a. wouldn't that be how it would work by the spreading rules anyway?").
- Auto, now "Auto (match inputs)", plays up to the highest channel with something to play: POLY IN's count, the highest plugged IN, and with spreading on all 8 once any IN is plugged. With nothing plugged all 8 play, each its STEP knob's note, as all 16 did, which the question put to the developer had left out and the developer confirmed in testing (the developer's: "when i have nothing plugged in it looks like every channel is active in auto mode. is that on purpose?", then "yeah, ok. that's fine.").
- OUT n carries channel n, and 0 V while it isn't playing. A change of the channel count fades only POLY OUT, and the switch starts only the channels it adds, so the voices playing on their own jacks carry on untouched, their glides included, while a channel leaving the count drops its OUT to 0 V at once, a gap the review before landing found. Rack's bypass passes each IN to its OUT.
- Removing channels 9–16's params moves every later param down 16 ids, so a v2.2.0 patch loads its channel 9 and 10 slews as the Rise and Fall shapes and its TRIG cable, on IN 1, now plays as channel 1, measured with `ids.py` against v2.2.0, as **Old patches** allows.
- Channels 1–8 play bit for bit as before in every golden scenario but the one that played past channel 8, and the patch goldens lost channels 9–16's 3,528 lines.
- With 8 channels PolyQuanta takes about half main's time a sample: 146 against 285 ns for 12-EDO major with LFOs, and 98 against 179 ns at 0% strength. 8 mono cables in IN 1–8 cost within 2 ns of one poly cable in POLY IN, and Pre is now only about 3 ns faster than Post, where it was about 20 ns with 16 (2026-12-11, Ryzen 9 7950X, 30 alternated runs each). After the review's fixes the major row measured 140 ns, the rows moving only by code layout.
- Built beside Channel Names and tested with it on one testing branch. The developer tested v2.3.0-dev.4 in VCV Rack (the developer's: "test passed, land it"). The review before landing then sized every per-channel list by the module's one count and renamed POLY IN's and POLY OUT's ids, and those fixes landed on the checks without another test (the developer's: "Yes, apply all").

### M3d2 - Channel Names

- Each channel's name is saved with the patch under one `channelNames` key, typed into its name box, where a rename is one undo step and an emptied box returns to its default, "CHANNEL 01" to "CHANNEL 08".
- Every one of a channel's jacks and knobs carries its name, the default included, so IN 1 reads "CHANNEL 01 V/oct input", CHANGE 3 "CHANNEL 03 change output" and channel 1's STEP knob "CHANNEL 01 step", and they follow each rename, load, undo and Initialize, through one routine that writes every jack's and knob's name, the OCTAVE knob's taking the period's word as its tooltip does (the developer's: "8 - b, always use the name, even the default. for consistency.", "9 - a, always using the name. so the default would read "CHANNEL 03 change"").
- The knobs took the name in testing, written into each knob's stored name since Rack's MIDI-Map shows that, while a mapping is kept by the knob's id, so a rename never breaks one (the developer's: "all of a channels knobs should get it's name. so by default instead of "Ch 1 step" you get "CHANNEL 01 step", etc. will make midi mapping much nicer if i want to do that.").
- IN n and OUT n took "V/oct" after the name in testing, and POLY IN and POLY OUT, whose tooltips read "POLY IN input", became "POLY V/oct", while the panel's printed labels stay (the developer's: "the inputs and outputs should probably be named "CHANNEL 01 V/oct input", "CHANNEL 01 V/oct output", etc.", then "Yes, rename them").
- A right click on the name box offers Rack's Cut, Copy, Paste and Select all, then "Copy settings to ▸", which copies every setting and every knob of the block but not the name, and replaces the STEP knob's "Apply all settings to ▸" (the developer's: "10 - a, probably keep the name out of the copying.").
- The box's Cut and Paste act through its own rename step, so they use Rack's own items, and `CLAUDE.md`'s Menus rule says so (the developer's: "ok, fair enough. go ahead.").
- Initialize returns PolyQuanta to a new module's state, every setting included: the names, the tuning, root and scale, and every menu setting, which **Initialize** in `docs/design.md` sets for every FUNmodules module, and Rack's undo of it puts them all back (the developer's: "11 - b, and the preset, tuning, root, scale, etc. should all initialize as when you create a new module. currently they don't."). So a channel at 0.26 V plays D#4 after Initialize, in 12-EDO's every note, where it played E4 in C major.
- Tested with Eight Channels on v2.3.0-dev.4 (the developer's: "test passed, land it").

### Docs: Ask whether Rack's Randomize picks the tuning, root and scale

- `docs/design.md` gains the open question **Randomizing the strip**, whether Rack's Randomize also picks PolyQuanta's tuning, root and scale so it moves everything the panel shows but the PRESET box, and Presets' design pass takes it up, since both draw from each strip box's list of choices (the developer's: "we might want to think about making it work for randomizing the tuning/root/scale too, then it would randomize everything you see on the panel besides preset which wouldn't make sense.", then "Yes, add it").

### Docs: Drop removed features from CLAUDE.md

- `CLAUDE.md` no longer describes PolyQuanta's randomizing, the Range offset that `module-check` drove, or the `dataFromJson` code that set knobs from a patch, all removed with the global settings and randomize section (the developer's: "1 - a" and "2 - a", then "Yes, drop it").

### M3c1 - Remove the Global Settings

- PolyQuanta has no global settings over its channels' own: the global quantize strength, the Global slew and offset knobs with their mode switches, so the attenuverter, slew add, global offset and Range offset, the Range stage and the soft clip go, so each channel plays from its own block alone.
- The module menu's items for every channel at once go with them, since each knob's own "Apply to ▸" replaces them, and the menu reads Quantization, Output, then Panel (the developer's: "this whole controls section is not needed anymore.").
- Only the output's ±10 V limit holds a channel now, after its detune and vibrato, so a note its OCTAVE knob brings back from past 10 V plays its real note, and the soft clip, which bent notes between 9 V and 10 V by up to 126 cents, is gone rather than kept at the output.
- At default settings every channel plays bit for bit as before, apart from a value past ±10 V before its OCTAVE shift: the goldens, re-recorded and traced scenario by scenario to the settings they stopped setting.
- Built beside Remove Randomize and tested with it on one testing branch, the first of v2.3.0's pairs (the developer's: "we'd have to give the milestones their grouped IDs first."). Each removed only its own params, and Channel Knobs regroups them once.
- The benchmark of the pair ran every row faster than main: Post by 6–16 ns a sample, Pre by 28–41 ns and Every note by 67 ns (2026-12-10, Ryzen 9 7950X).
- The developer tested v2.3.0-dev.3 in VCV Rack (the developer's: "test passed, land it").

### M3c2 - Remove Randomize

- PolyQuanta has no randomizing of its own: PUSH ME, TRIG, the timer and clock sync, the Amount and Chance CV inputs, each knob's Randomize section and the module menu's Randomize submenu go, with their params, inputs and `rnd*` patch keys, and the "Random" tag leaves `plugin.json`.
- Rack's own Randomize works as Rack's default does, on the knobs and switches the panel shows, while the params off the panel keep their values (the developer's: "3 - b, let it work normally. as you said, usually randomizing will be done properly through the randomize module, but might as well let racks randomize work in case someone wants to use it.").
- The core randomizer goes too, and Randomized Routing, Chance on Every Pulse and Random Sequences build their randomizing from scratch to their modules' design (the developer's: "4 - a, most likely will build from scratch based on the modules design.").
- A patch saved with v2.2.0 loads PolyQuanta's Rise and Fall shapes as even and a cable in TRIG on IN 1, since the removed ids shift those after them, as **Old patches** allows.
- Every output sample stays as before: only the randomize settings left the goldens.
- Tested with Remove the Global Settings on v2.3.0-dev.3 (the developer's: "test passed, land it").

## 2026-12-10

### Docs: Group v2.3.0's milestones to test in pairs

- v2.3.0's milestones are grouped by what can be built side by side and tested in one sitting, 6 test rounds instead of 10: Remove the Global Settings with Remove Randomize, Eight Channels with Channel Names, Change Triggers with Channel Knobs, then Vibrato Shapes, Mod Inputs with Presets, and New Panel Art. Only milestones that don't need each other's code share a group, so no build waits untested for another, and Channel Names moves ahead of Change Triggers (the developer's: "do you think any of this releases milestones can be grouped and run together to be tested at the same time?", then "we'd have to give the milestones their grouped IDs first.").

### Docs: Run module-check for changes to the panel layout

- `CLAUDE.md` lists the panel layout's geometry among what `module-check` checks, and asks for `module-check` after any change to the panel's layout, since the layout table's check is the only one on its geometry and every later milestone in v2.3.0 edits it (the developer's: "Yes, make the edit").

### M3b - New Panel Layout

- PolyQuanta's panel is 48 HP, every control placed from one table of positions in mm that `module-check` checks without a window: IN 1–8 and POLY IN with a MOD strip on the left, a CHANGE strip and OUT 1–8 and POLY OUT on the right, a global strip of PRESET, TUNING, ROOT and SCALE boxes under the title, and 8 channel blocks of 16 knobs. The new controls do nothing yet, so patches play as before, every golden unchanged. It grew from 32 HP through 42 HP (the developer's: "might want to push the panel size up to 42 HP.", then "increase panel to 48 HP").
- The module draws every label, section and the title in Share Tech Mono capitals, on dark grey sections with the outputs on black, over a plain background (the developer's: "i want to use Share Tech Mono font", and "each outlined section should have a dark background. maybe use a similar dark grey as the background on this module, with the output section black to match the typical VCV rack design spec of "output = black"."). The Panel section's Theme picks Dark, Orange or Auto, Orange by default with the title black on it, and New Panel Art will save it with the patch (the developer's: "i like being able to choose orange or black background and both work as long as the title switches to black for the orange theme. could add an Auto option for following racks dark panel preference. i'd still make orange the default since most of the panel is still dark either way.").
- The global knobs, the Range stage and the name badge leave the design: the title "POLYQUANTA: EXPRESSIVE POLYPHONIC QUANTIZER" sits between the top screws, and the tuning, root and scale move from the module menu onto the strip's boxes (the developer's: "with the ability to copy settings from a channel the global settings are now less useful and just complicate things. i also barely ever used them anyway.").
- Each block holds a name box, its light and its readout over STEP, OCTAVE, STRENGTH and DETUNE, the rise's and fall's times and curves under RISE, SLEW and FALL, and RATE, DEPTH, OFFSET, DELAY, SWELL, WAVE, WIDTH and DRIFT under VIBRATO, each knob in a MindMeld MixMaster-style ring that will show its CV (the developer's: "so there would now be 16 knobs on each channel, all controlable via CV.", "maybe replace the slew with swell?", and "kind of like how mixmaster shows its panning."). Every section sits 1 mm from the next, and each ring is 7.75 mm across around Rack's 6.05 mm trimpot (read in `PanelLayout.hpp`).
- MOD 1–8 will each carry a channel's 16 knobs on one poly cable in reading order, STEP first so a mono cable moves the steps, with 10 Vpp spanning each knob's travel and MOD ALL adding to every channel, and STEP narrows to ±1 period beside OCTAVE (the developer's: "i would not scale the CV. it should be the standard 10 Vpp (+/- 5V bipolar, 0V-10V unipolar) for full range.", and "±1 period makes the most sense"). CHANGE 1–8 will fire on each note change, each note of a Slew → Quantize glide included (the developer's: "a glissando/glide in slew -> quantize should send a change trigger for each note.").
- Randomize leaves PolyQuanta for a randomizer module that feeds the MOD inputs, its controls off the panel until Remove Randomize removes them (the developer's: "the randomizer might be better as it's own module that can feed into the mod CV inputs. it'd be able to do all the same things (and more) but in a dedicated format so this module doesn't have to grow any further."). The module menu's Controls section goes with it, each knob's "Apply to ▸" and a "Copy settings to ▸" on each channel's name box replacing its items (the developer's: "this whole controls section is not needed anymore.", then "On the name box").
- v2.3.0 is renamed Expressive Voices 2: Electric Boogaloo (the developer's: "let's make it "Expressive Voices 2: Electric Boogaloo" just for fun."), and its plan gains Remove Randomize, Change Triggers, Channel Names and Vibrato Shapes, Vibrato Shapes settling the vibrato's fade as SWELL, while Poly Triggers and Chance CV goes and PolyQuantaXL builds the assignable CV inputs.
- The developer tried v2.3.0-dev.2 in VCV Rack over twelve passes (the developer's: "layout approved, let's land it").

## 2026-12-09

### Docs: Plan PolyQuanta's new 8-channel panel as v2.3.0's milestones

- A design pass grew New Panel with Chance and Poly Inputs into a redesign of PolyQuanta, planned as v2.3.0 — New Panel & Chance's eight milestones, New Panel Layout to New Panel Art, with the decisions in `docs/design.md`. Patches saved by v2.2.0 will lose PolyQuanta's channel settings, channels 9–16 and the global knobs' values, as **Old patches** allows, and PolyQuantaXL gains an open question on how it differs now.
- PolyQuanta plays up to 8 channels on a 32 HP panel of framed channel blocks in 4 columns of 2 rows (the developer's: "limit to 8 channels max (i usually only use about 4-7)", "likely laid out in 4 columns and 2 rows.", then "we can try 32 HP to start.").
- Each channel's quantize strength, detune and vibrato move onto knobs in its block, each knob's "Apply to ▸" giving only its own value, and a vibrato Rate of 0 Hz is off (the developer's: "remove "vibrato on" and make the rate at 0Hz be disabled, 0Hz becomes default").
- A global section holds five knobs, each always playing one value, replacing the dual-mode knobs and their switches (the developer's: "definitely a global section on the panel so the controls you'd reach for most or want to automate would be available.", and "move global quant strength to a knob").
- A randomize Amount of 0% replaces the "Please randomize me :)" tick, and a batch "on" row raises only the Amounts at 0%, while the randomize settings stay in the menus until the developer has seen the layout (the developer's: "remove "Please randomize.." and make amount at 0% = off", then "probably leave them as-is in the menus for now and i'll think about it once i see the initial redesigned panel.").
- MOD 1–4 come in this release as its CV milestone, with their jacks reserved in the layout, built in the core for PolyQuantaXL and PolyFlux to reuse, so **Quantizer features take no CV** gives way to **CV through the MOD inputs** (the developer's: "if there's room, potentially some mappable poly CV input jacks.", then "probably b").
- The vibrato's fade in and out is its own milestone, its form left open (the developer's: "i was thinking b for a smooth fade in and out", then "let's hold off on this for now, and add it as a later milestone with the details to be decided then.").
- The layout has faint frames, Rack's small trimpots throughout, and a choice of three label fonts to compare (the developer's: "i do want faint frames to separate sections and i want to keep the small knobs. could add the font options, though.").

### Docs: List the tests README in CLAUDE.md

- `CLAUDE.md`'s Docs list names `tests/README.md`, which holds what the core tests, goldens and module harness check since M3a moved that detail out of the architecture doc (the developer's: "Yes, add and push").

### M3a - Randomize Settings per Knob

- Each slew, offset and shape knob randomizes within its own range, by its own Amount and Chance, set in a Randomize section of its menu with "Apply to ▸", through a core randomizer whose step bounces off the range's ends so values spread evenly. Its generator is Rack's xoroshiro128+. Rack's Randomize follows the ticks, and the knobs' old locks and allows are gone.
- Every knob's tick starts off, so nothing randomizes until a knob is chosen (the developer's: "everything should be disabled by default so a randomize does nothing unless you purposefully enable it. currently the randomize is just complete chaos by default.").
- The main menu's Randomize holds batch rows per kind, All, Odd and Even on or off, each showing On, Some or Off (the developer's: "the main menu randomize was supposed to be a batch action. kind of like the batch for slew processing.").
- Offset ranges are set in steps but kept as a share of the period, ±2 periods by default. The offset knobs and the Global offset now keep their share of the period on a tuning change, as scales stretch, so +7 st in 12-EDO becomes +8 st in Bohlen-Pierce, while the Range offset stays in volts (the developer's: "it should still show in steps since that's how you set it. but it scales by the period when changing tuning", then "the offset knobs should change to match that since that seems like the most intuitive way to handle tuning changes").
- "Shapes follow channel 1" moved to New Panel with Chance and Poly Inputs, since it does nothing without per-channel CV, and the architecture doc's test detail moved to `tests/README.md`.
- The benchmark ran 2–12 ns a sample faster than main (2026-12-09, Ryzen 9 7950X). The developer tested v2.3.0-dev.1 in VCV Rack (the developer's: "works pretty good overall", then "test passed, land it").

### Docs: Keep -dev.1 for the first branch tested in a release

- `CLAUDE.md`'s Testing a branch rule has the first branch tested in a release keep the `-dev.1` that Part 3 set, since no tested build has used it, so the first build the developer installs isn't numbered dev.2 (the developer's: "why did it bump the dev version?", then "Yes, keep dev.1").

### Docs: Mark New Panel with Chance and Poly Inputs for a design pass before it starts

- M3b gets an open question: its full scope is settled with the developer before it starts, since it grows into a larger redesign of the module, panel and menus, while Randomize Settings per Knob stands as written (the developer's: "i expect the milestone to grow into a larger redesign of the module, panel, and menus (likely with more slices), removing/adding more than the milestone currently describes. we'll settle all the details before starting the milestone. M3a should still be fine as written.").

### Docs: Tell the generated goldens from their hand-written sources in CLAUDE.md

- `CLAUDE.md`'s Worktrees rule says the `.txt` files in `tests/golden/` are generated and any other file there is hand-written source, merged like code before the goldens are regenerated, without naming or counting the files, so a new golden needs no rule change (the developer's: "not with that wording. i specifically removed naming/counting them so i wouldn't have to change the rule every time a new one is added.", then "Yes, apply it").

### Chore: Start v2.3.0 at v2.3.0-dev.1

- v2.2.0 "Expressive Voices" is published with its four packages, and v2.3.0 — Chance starts at v2.3.0-dev.1. The testing checklist drops v2.2.0's release checks, and its milestone checker runs from the fetched `v2.2.0` tag (the developer's: "published, start Part 3", then "Yes, fetch it").

### Chore: Finish v2.2.0 — Expressive Voices: set the release version, cut the changelog, and complete the release notes

- The version is v2.2.0, the changelog is cut as "2.2.0 — Expressive Voices", and v2.2.0's section leaves `MILESTONES.md`.
- The manual checks are ticked on the developer's own words from Part 1, and the release notes' Verification says the features were played on each feature's test build, since the last fix, Slew add's label, went in without a dev build by the developer's choice.
- The developer signed off the pass as passed and ready to publish (the developer's: "Yes, sign off").

### Docs: End Part 2's publishing steps with the command that installs the final version

- `CLAUDE.md`'s Release section has Part 2's publishing steps end with `make -C /home/christian/dev/FUNmodules install` once Part 2 has merged, then a Rack restart showing the released version (the developer's: "as part of part 2 in this repo, i should get a command to install the final version when it's ready.").

### Docs: Prepare v2.2.0 — Expressive Voices for release: consolidate the changelog, draft the release notes, and start the testing pass

- v2.2.0 is named "Expressive Voices" (the developer's: "Expressive Voices matches the style i use for my release titles now."). `[Unreleased]` says what it does compared with v2.1.0, checked against the code at both, and the release notes are drafted.
- The testing checklist is reset for v2.2.0 with five manual checks on the release's new features. The developer had already done them, the two smoke checks and the dev-build check in normal use while testing each milestone, so the manual pass has nothing left (the developer's: "already done all of them in normal use.").
- Slew add reads its plain time again, as in v2.1.0, since with Constant time on, the default, it adds to each whole move rather than an octave (the developer's: "option 2. for a small cosmetic fix like this, i don't need another dev build check.").
- Every automated check passed, and CI built all four packages on main before it. The developer reviewed the branch before it landed (the developer's: "Yes, land Part 1").

### Docs: Describe the fused-arithmetic core test build in CLAUDE.md

- `CLAUDE.md`'s `make core_tests` line names both builds and its success line, and its Compilers rule says a value a test checks exactly must hold whether or not a product rounds before its sum, after the second build was added (the developer's: "Yes, add it").

### Bugfix: Keep the Global attenuverter's unity gain exactly 1 on builds that fuse multiply-adds

- CI's core tests failed on M2g's landing: Ubuntu 26.04's GCC defaults to x86-64-v3 and fuses the attenuverter's -10 + 20 × 0.55 into one multiply-add, which gives 1 + 2^-22, so a channel at 0% strength never played its input exactly (inferred from the runner's packages; reproduced with GCC 16 and clang at x86-64-v3).
- The gain is now exactly 1 at the knob's unity position on every build. The Apple Silicon package, which also fused it, plays unity exactly, and the x64 packages and goldens are unchanged.
- `make core_tests` also builds and runs the tests at x86-64-v3 with fused multiply-adds, so this kind of bug fails locally too, taking a cold run from 22 s to 30 s on a Ryzen 9 7950X (2026-12-09) (the developer's: "Yes, add it").
- It changes nothing a user hears, so it landed after review without a developer test.

### M2g - Slew Options

- Each channel's slew knob menu has "Every note" and "Constant time", with a section "Apply to ▸" that also gives "Slew processing enabled", and "Apply all settings to ▸" copies them.
- Every note, in Slew → Quantize, steps a glide through every note of the tuning while the slew is behind its input, bounded so it never steps back from the note playing or past the scale note it lands on (the developer's: "Yes, bound it"). Once caught up it plays exactly what Every note off plays, Directional's 10 ms neighbour included.
- Constant time, in both chains, makes each move take the knob's time along the shape curve. A target jump faster than 40 V/s starts a new glide and slower movement passes straight through, and the knob reads plain ms.
- Constant time is on by default and Every note off, so a new module and a patch saved before this load with Constant time on (the developer's: "i think i might make constant time the default actually. generally it sounds much better musically. gives a much more consistent result, especially for generative patches. but leave every note off by default so it doesn't play out of scale unless you enable it.").
- With both options off, rows ran within 7 ns of main except the shaped follower's at 9–12 ns, taken as code layout and waived (the developer's: "accept it for now."). Every note costs 662 ns a sample with all 16 channels gliding, and Constant time 324 against the follower's 542 (2026-12-09, Ryzen 9 7950X).
- The developer tested v2.2.0-dev.8 and v2.2.0-dev.9 in VCV Rack (the developer's: "it's good", then "test passed, land it"). This completes v2.2.0's milestones.

### Docs: Settle Slew Options' design

- Every note and Constant time become on/off items for each channel in its slew knob's menu, with "Apply to ▸", and "Apply all settings to ▸" copies them.
- Every note works in Slew → Quantize: a glide passes every note of the tuning while the slew is behind its input and lands on the scale note, and it's greyed in Quantize → Slew, the smooth portamento.
- Constant time works in both chains: a target jump faster than 40 V/s starts a glide over the knob's time, slower movement passes straight through, and the knob reads plain " ms" while it's on (the developer's: "ok, fair enough. most of the time the input would be a sequencer (or multiple) anyway so that's fine.").
- "Slew processing enabled" stays for now, since its one remaining job is keeping a channel out of Slew add, and `TODO.md` holds the question (the developer's: "i think we'll leave it for now. i'll have to play around with it to see if it's actually useful.").
- `docs/design.md`'s new **Slew options** replaces the open question of that name.

### Docs: Cover the menu helpers' README, closing items and menu checks in CLAUDE.md

- `CLAUDE.md` lists `src/core/ui/README.md` among the docs, has a one-off menu action that changes the module use the shared `createClosingItem` so it records an undo step, leaving Rack's own closing item for an action that changes nothing in the module, and requires `module-check` for any change to the menus in `src/core/ui/` (the developer's: "Yes, make them").

### M2f - Undo for Menu Settings

- Every change made from PolyQuanta's menus is one step in Rack's undo history, holding the module's state before and after as Rack's Initialize does: each item, a whole slider drag with any mouse button, each "Apply to ▸" row, "Apply all settings to ▸" and a Scala import, while exporting the panel layout records none. A change also marks the patch as modified.
- The recording lives once in the shared menu items, so every menu built from them gains undo, and their details moved to `src/core/ui/README.md` to keep the architecture doc within its limit.
- Each step is named by its menu path, such as "Undo Strum Direction Up", keeping the menu's own capitals rather than Rack's lowercase style (the developer's: "As the menu shows").
- Open Root and Scale submenus, and the knob menu's shift wording, follow an undo that changes the tuning, as **Menus stay open** asks, since Ctrl+Z works with a menu open.
- A crash from v2.0.0 is fixed: undoing PolyQuanta's add with its menu open left the menu touching a freed module, and now it greys out instead (the developer's: "Yes, fix it here").
- Each recorded change saves the module's state twice, about 24 µs each on the UI thread (2026-12-08, Ryzen 9 7950X).
- The developer tested v2.2.0-dev.7 in VCV Rack (the developer's: "seems to work fine. a nice bonus is that rack shows the patch as modified when changing the menu settings now.").

## 2026-12-08

### Docs: Settle what Undo for Menu Settings covers and how its steps are named

- Every menu item that changes the module records an undo step, the Scala import included, and only exporting the panel layout stays out, since it changes nothing in the module (the developer's: "yeah i think the panel layout export is probably the only one to exclude.").
- Each step is named after its item, so Rack's Edit menu reads "Undo Detune", and **Menu changes undo** in `docs/design.md` records both, replacing the open question **Menu undo exceptions**.

### M2e - Copy Channel Settings

- Every "Apply to ▸" lists All, Odd and Even, then after a separator each of the 16 channels but its own as "Ch. 1" to "Ch. 16", so a setting can go to one channel.
- Each channel's offset-knob menu ends with a "Copy Channel" section whose "Apply all settings to ▸" copies every setting the channel has, its knobs' Randomize ticks, and its offset and slew knobs, so a voice can be copied and then tweaked. A vibrato or glide already under way falls into step at the next shared note.
- Rack records no undo step for a setting a plugin writes, so the copy has no undo until Undo for Menu Settings.
- The developer tested v2.2.0-dev.6 in VCV Rack, keeping the heading, the separator and the knobs' "Ch 4 offset" labels as built (the developer's: "looks good.").

### Docs: Plan Undo for Menu Settings in v2.2.0

- v2.2.0 gains M2f Undo for Menu Settings, before Slew Options, now M2g: every setting changed from the menus becomes one step in Rack's undo history, through the shared menu items, so "Apply all settings to ▸" ships without undo until then (the developer's: "i'd prefer if we could make all or most of the menu options work with undo if possible. probably as it's own milestone, though.", then "v2.2.0").
- `docs/design.md` records **Menu changes undo**, with the open question **Menu undo exceptions** on which items, if any, stay out.

### Docs: Plan Copy Channel Settings, with every channel in "Apply to ▸" and "Apply all settings to ▸"

- v2.2.0 gains M2e Copy Channel Settings, before Slew Options, now M2f: every "Apply to ▸" lists each channel, and each channel's offset-knob menu gets "Apply all settings to ▸", so a voice can be copied and then tweaked (the developer's: "all the \"apply to\" menus should list out all the channels (besides the current one i guess). and then each channel offset knob should get an \"Apply all settings to\" menu that applies all the channels settings at once the same way.").
- The lists show all 16 channels but the menu's own, the copy takes the offset and slew knobs too, and "Apply all settings to ▸" sits in a last section of the menu. The channels read "Ch. 1" to "Ch. 16" (the developer's: "abbreviate the channels as \"Ch. 1\", \"Ch. 2\", etc so the menu doesn't get that much wider.").
- `docs/design.md` records it in **Batch menus**, **Channel menu sections** and a new **Copy a channel**, and Randomize Settings per Knob will copy the knobs' Randomize settings too.

### M2d - Quantize Strength per Channel

- Each channel has its own quantize strength, 0–100% and 100% by default, in its offset-knob menu with "Apply to ▸", multiplied by the global strength. A channel at 0% plays its input exactly, and the per-channel Quantize to scale switch and its batch item are gone.
- A new module quantizes every channel at 100%, and a patch saved with a channel's quantizing off loads it at 100%, with no conversion.
- The blend now plays the note exactly at 100%, where a Directional glide across 0 V had left 543 of 86,400 samples a float step off on main.
- The engine limits the global strength once a sample and each channel's not at all, since its slider holds it in range, and the quantized rows ran 45–67 ns a sample faster than main (2026-12-08, Ryzen 9 7950X).
- The channel menu's octave-shift items moved up into Controls, so each section with "Apply to ▸" ends with it, and the main menu's slider keeps its label (the developer's: "keep it, it should be obvious since it's in the main module menu.").
- The developer tested v2.2.0-dev.5 in VCV Rack (the developer's: "it's nice. the combination of the per-channel vibrato, quantize strength, and detune opens up a lot of possibilities. menus read fine for now.").

### Docs: Drop the rule that a patch-format change is tested on a copy of a patch

- `CLAUDE.md`'s Testing a branch no longer has the developer test a branch that changes what patches save on a copy of a patch, since they test on a patch kept for testing (the developer's: "stop with the \"test on a copy\" thing. i just have a patch i'm playing around with while testing. i know that the changes will affect the patch. it's fine.").

### Docs: Plan Slew Options for glissando and portamento in place of a glissando chain

- Glissando stops being a third signal chain, since Slew → Quantize already plays a glissando and Quantize → Slew a portamento, as synthesizers name them (the developer's: "glissando i think will get another design pass because it's really just tweaking the way slew works.").
- It becomes M2e Slew Options, two slew options for what's missing, gliding through every note of the tuning and a constant time for each note change whatever its distance, with open questions for its design pass (the developer's: "playing every note in the selected tuning" and "playing it at a constant time for each note change that doesn't depend on the distance between notes", then "i'd probably rename the milestone to \"Slew Options\" naming glissando and portamento as the desired outcomes.").
- PolyQuantaXL's per-channel signal chains no longer offer or wait on a glissando chain.

### Docs: Move chord mode to PolyQuantaXL as chord progressions

- PolyQuanta gets no chord mode. Chords become PolyQuantaXL's chord progressions, stepped by a trigger with every output following the chord playing (the developer's: "i feel like chord mode might be a better feature for the XL module. the useful version would be selecting a chord progression and being able to trigger moving through the chord progression with every output following. like switching between the current chord options in the scale menu. but it would require a lot more panel space than this module has.", then "Yes, move it").
- v2.4.0 gains M4e Chord Progressions before Panel Art, now M4f, with open questions on how a progression is chosen, its jacks and controls, and how it relates to Scale Morph. XL's layout module gets the controls question, so the layout places them.
- Glissando takes over the latch handing back the note it picks, which it had borrowed from Chord Mode, and becomes M2e.

### Docs: Split Chord Mode from Quantize Strength per Channel until its input and output are designed

- Chord Mode no longer builds alongside Quantize Strength per Channel. It gets an open question on how it reads its notes and lays its voices on the output's channels, and `docs/design.md` gains the open question **Chord mode input and output** (the developer's: "i feel like the input/output needs different handling in chord mode." and "the feature needs more design work before implementation.").
- Quantize Strength per Channel becomes M2d, Chord Mode M2e and Glissando M2f. Strength waits to start until the developer says so (the developer's: "yes, split them. don't start strength yet, though.").

### M2c3 - Vibrato

- Each channel has its own vibrato after the quantizer, with On, Rate, Depth and Delay in its offset-knob menu and "Apply to ▸", off by default at 5 Hz, ±20.00¢ and no delay. A note change restarts it, a strum start delay holds the note while it keeps moving, and the readouts include it.
- It was built as one module-wide setting, as planned, then made per channel before the test, since the planning question hadn't said plainly that it would be one setting for every channel (the developer's: "per-channel, all four." and "vibrato makes way more sense as you describe your option 1.").
- Sum to mono and Average when summing were removed, since a sum or average of voices isn't a note of the scale and Rack's sum modules do it better for modulation, which also removed the known fade-out bug (the developer's: "yeah, i think it doesn't belong in this module. remove both.").
- The Strum item shows its settings, "Off" or its direction and spread (the developer's: "the strum and vibrato menus should show their current settings like the rest of them do.").
- Menu sliders now free their value with the slider, which ended a leak on every menu opened.
- Every channel's vibrato on costs 27–28 ns a sample, under 2 ns per channel (2026-12-08, Ryzen 9 7950X).
- The developer tested it with Offsets in Steps and Shape Knob Curves in v2.2.0-dev.4 in VCV Rack (the developer's: "test passed, land it").

### M2c2 - Shape Knob Curves

- The slew is a follower modelled on Bogaudio's shaped slew limiter: an octave's move takes the knob's time at every shape and smaller moves less, and the Rise and Fall shapes curve each move, from fast-then-slow fully left to slow-then-fast fully right, where before they only scaled the glide's time.
- It was first built as a glide over a set time along a curve, then replaced before the test (the developer's: "slew was always supposed to be a real slew, so Bogaudio's follower method. if i want portamento that'd be it's own thing."). The slew knobs read their time per octave.
- Fully left the slew trails a moving input, about 43¢ behind a ramp at half its rate at 100 ms/oct, and fully right smooth movement passes nearly untouched, so mostly jumps are slewed.
- Strum's time-stretch was removed, since a delay added to the per-octave time would shrink with the interval (the developer's: "probably remove the time-stretch. i don't think i'd actually use it.").
- Glissando's timing became an open question, with the dropped constant-time curve's method kept in its entry.
- Tested with Offsets in Steps and Vibrato in v2.2.0-dev.4.

### M2c1 - Offsets in Steps

- Each channel's offset knob and the Global offset play whole steps of the tuning, moving the input through an unequal tuning's own notes, so in Otonal 8–16 the root +4 steps plays 3/2, where the average step played 11/8. Each knob plays the step it shows, and the two add.
- Each channel's Scale moved before the offsets, and the post-scale offset and the offset snap modes were removed.
- Each channel has a detune of up to ±100.00¢, after every other stage.
- A strum start delay holds the channel's value from before the detune and the output limit, which also ended a drift where soft clip pulled a held output above 9 V to 9 V or 10 V.
- With no offset set the offsets cost 16–31 ns a sample. Inlining the move recovered 4–10 ns, and the rest was waived as under 2% of the budget (2026-12-08, Ryzen 9 7950X).
- Tested with Shape Knob Curves and Vibrato in v2.2.0-dev.4.

### Docs: Plan offsets in each tuning's own steps, after the channel's scale

- Offsets in Steps moves the input through an unequal tuning's own notes, so an offset of k steps plays the note k away, rather than adding the period over the note count, which a model of the built-in tables showed landing a note off in about 1 offset in 10 in Otonal 8–16 and Utonal 16–8 (the developer's: "could we not make the steps use the tunings actual steps?").
- The offsets stay before the quantizer, so quantize strength keeps them at full size and every voice stays in the scale. Moving them inside the quantizer would let strength blend them away, and moving them after it would let notes leave the scale and still need the move for pitches between notes (the developer's: "would it make sense for the offset to move to post quantize or even just part of the quantize?", then "ok, fair enough").
- Each channel's Scale moves before the offsets, scaling the input alone, so every offset is whole steps, and the post-scale offset goes, since one offset after the scale does all the two did (the developer's: "having two offsets per-channel is a bit confusing. your suggested order makes much more sense. then the offsets would actually be in actual steps which is what i'd want.").
- **Offsets in steps** and the new **Channel scale before the offsets** in `docs/design.md` record it, and Offsets in Steps' Steps slice and a trap in Randomize Settings per Knob follow.

### Docs: Name the core engine in CLAUDE.md's audio-thread rule and risky areas

- `CLAUDE.md`'s audio-thread rule covers `QuantaEngine::process` beside every module's `process()`, and its risky areas name the per-sample path in the engine and the patch JSON in `src/core/SettingsJson.*`, now that the per-sample chain and the JSON live in the core (the developer's: "Apply and push").

### M2b - Engine in the Core

- PolyQuanta's per-sample chain runs in the core's `hi::dsp::QuantaEngine`. One function, compiled once, takes the settings and the tuning table as const, so v2.2.0's features and PolyQuantaXL run on the same engine. PolyQuanta's `process()` keeps only the randomize timing, syncing its knobs, filling the engine's inputs, and writing its ports and lights.
- All four goldens matched byte for byte, the output goldens' 45 scenarios included, and deliberate breaks of the moved code were each caught. Two reviews found no behavior change.
- Random strum now draws from a generator the module passes in, so the core needs no Rack, and a core test checks its draws.
- Back-to-back benchmark pairs put the shared engine 0.7–4.4% slower per row than the module's own loop, 3 to 13 ns a sample. This was accepted as the cost of sharing the engine, since chasing it would mean shaping code around one compiler's layout.
- Nothing a user notices changed, so the milestone completed on review, without a developer test.

### Docs: Describe the goldens in CLAUDE.md without listing them

- `CLAUDE.md`'s harness commands, its check for `golden-check` and its worktree rule describe the goldens generically, as every golden in `tests/golden/` and the code they record, so adding a golden no longer means editing `CLAUDE.md`; `docs/dev-setup.md` keeps the list (the developer's: "it seems a bit silly to have to update CLAUDE.md every time for that. is that really necessary?", then "Yes, apply and push").

### M2b: Pin PolyQuanta's whole output through process() in output goldens, before its per-sample chain moves into core

- Before `process()`'s per-sample chain moves into the core, `tests/golden/output_goldens.txt` pins PolyQuanta's whole output through `process()` in 45 scenarios: the output port's channel count and every voltage after the fade and the sum, then the lights, the start-delay hold and the knob copies `process()` writes, with Rack's random numbers seeded so random strum is pinned too. `golden-check` compares it beside the latch, slew and patch goldens.
- It covers what no golden pinned: poly width changes and fades, mono and unplugged inputs, sum and average, the output and Range clips, every stage of the chain, the period shift, strength, strum Down and Random, Initialize, dropped channels' lights and latches, and the Range offset, period shift and pre-scale arithmetic unquantized.
- 37 one-path breaks of `process()` were each caught, in their own scenarios. A review found four paths still unpinned, each added and then shown failing.
- The recording found a bug present since v2.0.0, now in `ISSUES.md` as **Sum to mono's fade-out jumps and holds voltages**: switching Sum to mono while playing jumps the first channel and freezes the others for the fade. The golden pins it as it is.

## 2026-12-07

### M2a - Settings in the Core

- The Quantization section's menus and each knob's channel items, batch menus and shift resets live in `src/core/ui/`, taking the core settings and tuning model, so PolyQuantaXL can build its menus from them; channel sets come from a Rack-free helper that `core_tests` checks, with one core channel count.
- The batch menus share one wording and order, "All on", "Odd on", "Even on", then the same three "off", under "Batch: Slew processing", and a channel's snap mode reads "Voltage" as the batch's does, as **Batch menus** records. "Apply to ▸" is built and checked, though no menu offers it until per-channel detune and strength use it.
- Two reviews found no change beyond the batch wording, and their cleanup gave the menus one shared slider and left notes for PolyQuantaXL on ticked channel sets and the Scala import dialog.
- The developer tested v2.2.0-dev.2 in Rack with the batch wording as built (the developer's: "test passed, land it"), completing M2a: the settings, tuning model, patch JSON and menus all live in the core.

### Docs: Name the core settings code that module-check covers

- `CLAUDE.md`'s check for `module-check` names the code it now covers, the patch JSON in `src/core/SettingsJson.*`, the tuning model and its switches, and `dataFromJson`'s knob and switch restores, in place of the deleted `CoreState` copying code (the developer's: "Apply and push").

### M2a: Move PolyQuanta's settings, tuning and patch JSON into core as the module's live state

- PolyQuanta's settings now live in the core as the module's live state, in groups for the quantizer, strum, output and range, the Global knobs, randomize and each channel. The tuning, root and scale live in a tuning model whose every writer publishes the new table, and the patch JSON has a save and load pair per group, so a second module saves only the groups it has. `CoreState` and its glue are deleted.
- The unused `pitchSafeGlide` setting went with its key, and the patch golden lost exactly that key's 49 lines and nothing else. The latch and slew goldens stayed byte-identical, and the benchmark stayed within run-to-run noise.
- A load now fills fresh settings, so a patch missing a key loads that setting's default. Booleans and integers load only from their own JSON type, and reals from any number. Neither changes any patch a release writes, and a new `module-check` case covers the missing keys.
- Three reviews found no unintended change and shaped the code for the engine move and PolyQuantaXL: the per-group JSON, a plain tuning settings header, and the engine taking the settings as const.
- It changes what patches save, but the developer chose to land it after review, without a test on a copy of a patch (the developer's: "Land after review").

### Docs: Name the patch golden in CLAUDE.md

- `CLAUDE.md`'s harness commands, its checks for a change and its worktree rule name the new patch golden beside the latch and slew goldens: `golden-check` runs for any change to patch JSON too, and a conflict in the patch golden or the patch JSON code means regenerating the goldens and checking that each changed patch comes from one side's change (the developer's: "Yes, apply and push").

### M2a: Check every key a PolyQuanta patch saves, by name and value, and pin the saved patches before its settings move into core

- Before PolyQuanta's settings and patch JSON move into the core, `module-check` checks all 149 keys a patch saves, by name, JSON type and value, where only `CoreState`'s 45 and `quantizerPos` were checked; each setting takes a fixed code over eight runs in six tunings, so any two settings differ in some run and a swap or rename in both saving and loading fails.
- `tests/golden/patch_goldens.txt` pins a new module's patch and all 48 saved patches, so the move can be shown to change only the planned removal of `pitchSafeGlide`'s key, whatever the rewritten checks say; `golden-check` compares it with the latch and slew goldens.
- Each patch also loads into a module of another setup, as Rack's preset loads and undo do, and Initialize is checked to reset only each channel's pre-range scale and offset, since the move regroups exactly that code.
- Two reviews shaped it: the first found swaps that could pass and asked for the golden, and the second found the golden depended on the order the settings were set in, which the move would have changed. Each new check was shown failing with a matching fault before it passed.

### Docs: Group the milestones that can be built together

- Milestones that need only the same earlier work, and change separate parts of the code, are grouped to be built at the same time, tested together and landed together (the developer's: "let's go through the milestones doc and get any milestones that can run together grouped before continuing.", then "Yes, group them").
- v2.2.0 groups Offsets in Steps, Shape Knob Curves and Vibrato, three separate stages of the signal chain, then Quantize Strength per Channel and Chord Mode, which meet only where the chord applies inside the strength.
- v2.4.0 groups Per-Channel Signal Chains, Assignable CV Inputs and Mixing Inputs to Outputs, then Scale Morph and Randomized Routing, and v2.5.0 groups Chance on Every Pulse and LFOs.
- v2.3.0's two milestones stay apart, since its panel needs its randomizer, and features that reshape the same stage, such as chords and glissando, stay one after another.
- The groups take one letter each, numbered from 1, so v2.2.0 drops from eight test rounds to five, v2.4.0 from eight to five, and v2.5.0 from seven to six. Vibrato moved up in v2.2.0 to sit with its group.

### Docs: Record Directional Snap's flicker at slow LFOs' peaks

- GitHub issue 5, from v2.0.x, reported Directional Snap flickering at a slow sine's peaks and skipping a scale note after the slope reverses; the developer asked whether it still needs a fix (the developer's: "if so, it gets added to ISSUES. either way, i'll remove the github issue since i don't track them on there anymore.").
- Measured on today's module with the issue's settings, the skip no longer happens in either signal chain, across 50 runs and a sweep of 4,808 peaks. The flicker still does, from the cause `ISSUES.md` already recorded for very slow input, but at every peak and trough of a slow LFO rather than only for inputs that are always slow, so that entry now says so, with the figures, and is renamed **Directional Snap flickers on slow input and at slow LFOs' peaks**.
- A peak that goes just past a note plays that note briefly before stepping back, which **Directional Snap** asks for, and the probe and its output are in `artifacts/scratch/issue-5-directional/`.

### Docs: Cite the implement skill's New screens in the layout modules override

- `CLAUDE.md`'s **Layout modules instead of sketches** override cites the implement skill's New screens, since that skill now builds a big new screen in the app for the developer to judge rather than a throwaway sketch; the override itself is unchanged.

### Chore: Start v2.2.0 at v2.2.0-dev.1

- v2.1.0 — Beyond Twelve is published at tag `v2.1.0`, on main's `d414c6f`. The developer created the GitHub release, and CI's tag run attached its four packages: Linux, Windows, Intel Mac and Apple Silicon Mac (the developer's: "published, start Part 3").
- v2.2.0 starts at v2.2.0-dev.1: the testing checklist drops v2.1.0's release checks, and its milestone checker now runs against the `v2.1.0` tag.

### Bugfix: Ship the panel and logo SVGs without paths to files on the machine they were drawn on

- The panel and logo SVGs lose the hidden reference images and Inkscape export paths that named files on the machine they were drawn on, including a Windows user folder, since `res/` ships in every package (the developer's: "Yes, both"). Rack's SVG parser reads each file to the same shapes before and after, so nothing on the panels changes.

### Bugfix: Build on Windows with the documented Rack SDK setting, and keep CI on MINGW64 to match Rack's C runtime

- CI's Windows build stays on MSYS2's MINGW64 despite its deprecation, since Rack 2.6.6's Windows build and VCV's plugin toolchain use its C runtime, msvcrt; UCRT64 would mix C runtimes with Rack, where the Scala import frees memory Rack's file dialog allocated, and CLANG64 doesn't build against the SDK. `build.yml` acknowledges the warning with that reason, and `TODO.md` says when to move (the developer's: "1 - 1 2 - 1 3 - 2").
- The Windows build script, VS Code's terminal and its tasks no longer hard-code one machine's SDK and Rack folders, so the `RACK_SDK` setting `docs/dev-setup.md` describes applies, and `scripts/msys2_env.sh` stops with a plain error when no SDK is set; `RACK_USER_DIR` is optional on Windows, as on Linux.
- No Windows check in Rack joins v2.1.0's checklist.
- The scripts can't run here, so `msys2_env.sh`'s logic was tested in Linux bash with fake SDK folders, and the rest was checked by reading.

### Docs: Name the four release packages in CLAUDE.md

- `CLAUDE.md`'s Publishing line names the Intel Mac package beside the Linux, Windows and Apple Silicon Mac ones, now that CI builds it.

### Bugfix: Package the plugin for Intel Macs, and build the Apple Silicon package against its own SDK

- CI builds an Intel Mac package on `macos-26-intel` with Rack's `mac-x64` SDK, and the Apple Silicon package on `macos-latest` with the `mac-arm64` SDK, so a release attaches four packages; before, the job meant for Intel Macs ran on Apple Silicon with the x64 SDK, so no Intel Mac package was ever built, v2.0.2's included. The developer wanted it fixed before v2.1.0 is published (the developer's: "fix both first so the first proper release is good.").
- A failed `make dist` now fails its build job, rather than being hidden by `|| true`.
- Only CI can prove it, since there's no Mac to try it on: the first run after the push builds both Mac packages for the first time.

### Docs: Publish by the release skill's flow

- `CLAUDE.md`'s Publishing line now cites the release skill's flow and names what's FUNmodules' own: `build.yml`'s tag job and the three `.vcvplugin` packages it attaches (the developer's: "Apply all three").

### Chore: Finish v2.1.0 — Beyond Twelve

- The version is v2.1.0, the changelog's `[Unreleased]` is cut into its 2.1.0 section, v2.1.0's section leaves `MILESTONES.md`, and the release notes' Verification is written; the developer signed off the pass (the developer's: "Sign off and land").
- A GitHub release now gets its packages from CI: creating the release in GitHub's UI pushes its tag, and `build.yml`'s tag job checks the tag against `.version`, waits for the release, and attaches the three `.vcvplugin` packages, as the developer's ReelRoulette project does (the developer's: "i never tag manually with a commit. i tag when creating the release on GitHub which triggers the whole thing. the packages are automatically attached to that release when the build finishes."). The release skill now holds this flow for every project whose CI builds packages (the developer's: "this should be added to the standard workflow so all projects use this same release flow whenever it's packages are built in CI.").
- The tag job's scripts were tried against fake artifacts; its wait, download and upload first run on v2.1.0's own tag.

### Docs: Prepare v2.1.0 — Beyond Twelve for release

- v2.1.0's release pass begins: its changelog section is rewritten for Rack users and checked against v2.0.2's code, dropping entries for work that never shipped and recording removals that had none, and its release notes are drafted.
- The release is named "Beyond Twelve", as the release notes' rule asks for a creative name over a feature list (the developer's: "1-4 agreed for now").
- The release's docs review found 22 places where the README, the architecture, setup and performance docs, and the helper and template docs no longer matched the code, all corrected before release; the README's Features list now covers what PolyQuanta does.
- "Select 12-EDO scale", removed in an earlier scales overhaul, ships as a recorded removal, and `docs/design.md` holds its replacement as an open question (the developer's: "being able to use 12-EDO scales across all 12 multiples and other compatible tunings would be nice. then you could just change the root to get say a pentatonic minor scale based off a root note not available in 12-EDO.").
- No release checks were added for menus staying open, typed numbers or strum spacing, which automated tests and normal use cover; the smoke and release-specific manual checks passed in normal use on v2.1.0-dev.12 (the developer's: "pretty sure all of them have passed in normal use").

### Docs: Show the current panel in the README

- `res/images/PolyQuanta.png`, the README's image, is the developer's screenshot of the current panel, cropped to the panel alone, in place of an older layout, and its `TODO.md` line is done.

### Docs: Name the release notes and testing checklist, and write the publishing steps

- `CLAUDE.md`'s Docs list names `RELEASE-NOTES.md` and the testing checklist, and its Release section gives the publishing steps: tag the merge commit that finishes the release, then create the GitHub release by hand from that tag, with its release notes entry and the three `.vcvplugin` packages from CI (the developer's: "Yes, apply both").
- The release skill's Part 3 now moves the testing checklist's milestone checker to the tag just published, so no project needs a `TODO.md` line for it after each release.

### Chore: Set up v2.1.0's release pass, and build CI against Rack SDK 2.6.6 with current actions

- `RELEASE-NOTES.md` and `docs/checklists/testing-checklist.md` exist for v2.1.0's release pass. The checklist's Release Specific section gathers the release checks of v2.1.0's milestones completed before it existed, one agent check and nine manual ones, and its milestone checker runs with no base for this first release after the conversion, since v2.0.2's tag has no `MILESTONES.md`.
- GitHub releases attach the three `.vcvplugin` packages rather than CI's zip files, and the check after publishing installs only the Linux package.
- CI builds against Rack SDK 2.6.6, as local builds do, on `actions/checkout` v7, `actions/cache` v6 and `actions/upload-artifact` v7, which clears their Node 20 warnings.
- `changelog-check.yml`, which ran only on pull requests, is deleted, since the project lands branches without them.
- `TODO.md` gains two CI lines found along the way: CI packages no Intel Mac build, since its "mac-x64" job runs on arm64, and its Windows job uses MSYS2's deprecated MINGW64.

### Docs: Describe what module-check covers

- `CLAUDE.md`'s harness command line says `module-check` drives the module's menus and knobs and its Range offset and period shift through `process()`, besides its tuning switches and patch save and load, as `docs/dev-setup.md` lists in full.

### M1h: Quantize the Range offset, shift channels by the tuning's period, and fix the panel tools

- The Range offset moves the range window before the quantizer, so 0.05 V on E4 in C major plays F rather than 460.00¢, and each channel's shift moves by whole periods, so +1 in Bohlen-Pierce is a tritave rather than 1 V (1170.43¢); both measured before the fix.
- In Quantize → Slew, Up and Down keep their neighbour on a shifted channel: C4+30¢ with a 2 Vpp range and a shift of +2 plays 2600.00¢, where it played 2400.00¢.
- The shift reads "Octave shift" where the tuning's period is an octave and "Period shift" elsewhere, through one octave rule in the core; patches save it as `periodShift1` to `periodShift16`, so earlier patches load every shift at 0, as **Old patches** allows.
- The module browser's preview shows every control, and "Export layout SVG" shows only in dev builds, as **Dev-build tools** says.
- The benchmark, alternated with main, measured within run-to-run noise; `docs/performance.md`'s figures were taken while other apps ran on the desktop.
- Its release checks, for v2.1.0's testing checklist: "Manual: The module browser's preview of PolyQuanta shows every knob and switch." and "Agent: The export item is shown only for a version with a `-dev` suffix, and the release version has none."
- The developer tested v2.1.0-dev.12 in Rack with all three parts together (the developer's: "test passed, land it").

### Docs: Plan v2.5.0, PolyFlux, from its layout module to its panel art

- PolyFlux is planned as starting points for its layout module (the developer's: "Yes, go with all six for now."): one master clock with a ratio and a probability per channel, shown on GATE, LFO and STEP poly outputs, with a ratio and a probability knob per channel at about 20 HP, and no tuning or scale of its own, so PolyQuanta and PolyQuantaXL quantize its STEP output.
- Its first sequencer is a looping random sequence per channel with Mutate; the step row, envelopes, Euclidean fills, swing and ratchets are kept as an open question for later.
- Randomized routing stays PolyQuantaXL's, with PolyFlux's gates as one way to trigger it.
- PolyFlux's clock comes back from git history into the core after v2.3.0 removes PolyQuanta's, and Vibrato's oscillator and PolyQuantaXL's note-change pulses are planned as core pieces so PolyFlux reuses them.
- The planning measured a bug in PolyQuanta's TRIG: with its low level at 0.01 to 0.5 V, only the first of 10 pulses randomized, since Rack's default trigger re-arms only at 0 V. v2.3.0's TRIG rewrite fixes it with Rack's 0.1 V and 1 V thresholds, and `ISSUES.md` records it.

### Docs: Plan v2.4.0, PolyQuantaXL, from its layout module to its panel art

- PolyQuantaXL is planned as starting points, each checked against its layout module once the developer has tried it in Rack (the developer's: "a lot will probably change as i start working on it and playing around with it." and "it's a bit hard to plan all of this in detail before the module even exists.").
- Its width starts at 36 HP and stays open up to 48 HP (the developer's: "probably somewhere between 36-48 HP we'll leave that open until the sketch. 36 HP is an ok starting point, though."), with two inputs, four outputs, four assignable CV inputs, TRIG and a note-change trigger out (the developer's: "sure, sounds like a good starting place"), and no quantize button per channel, since every channel is quantized.
- Per-channel signal chains come first, then the assignable CV inputs (the developer's: "sounds fine" and "sounds fine as a starting place."); the mixing model stays open until each can be tried (the developer's: "idk, i'd have to see how each would look before deciding"), and randomized routing is tentatively XL's last feature (the developer's: "probably 2, but idk.").
- Scale morph, moved from v2.2.0, gets its second scale and CV on XL, and nothing from XL comes back to PolyQuanta in v2.4.0.
- The layout module replaces `template/` with the SDK's `helper.py createmodule` and an "Adding a module" section in `docs/dev-setup.md` (the developer's: "sure, makes sense").

### Docs: Plan v2.3.0 — Chance

- Each slew, offset and shape knob gets its own randomize settings in its menu, a tick, Amount, Chance and a range, with batch ticks in the module menu (the developer's: "the randomize scope can probably be a batch action, then each knob just has the "Please randomize me :)" toggle which then doesn't flip to "don't randomize"." and "chances and ranges should live on each knobs context menu in the randomize section.").
- A knob's random steps bounce off its range's ends (the developer's: "makes sense"), and an offset range starts at two periods each way (the developer's: "maybe to 2 periods/octaves up/down?").
- A trigger passes two Bernoulli gates: the panel Chance knob for each trigger channel, then each knob's own chance, with the CV multiplying the knob's chance and the amounts multiplying (the developer's: "the way i think of the global chance is it's own bernoulli gate. it decides if a trigger goes through or not. then each knobs chance is it's own bernoulli gate that decides whether it randomizes or not." and "a mono trigger is one bernoulli gate, then every channel is it's own bernoulli gate after.").
- The shapes randomize on channel 1's trigger, taking channel 1's CV only when set to (the developer's: "i'd make them always trigger off channel 1, but the setting determines if they use channel 1 poly cv inputs for amount and chance."), and PUSH ME skips both gates (the developer's: "it's a deliberate action so it'd be confusing if it didn't randomize.").
- The built-in clock goes, TRIG becomes polyphonic, the Time knob becomes the Chance knob, and the Auto and Sync switches give way to Amount and Chance CV inputs (the developer's: "i think i might change up that section of the module to remove the built in auto/clock sync. it feels like a bit too much for the module." and "the two switches auto and sync can probably go and be replaced by poly inputs for amount and chance."). A CV cable with fewer channels gives the missing ones 0 V, as Rack's polyphony standard says, and the switches go with the 16 quantize-button placeholders (the developer's: "2 - agreed 3 - agreed").
- The panel is mostly redone, starting as a layout module tried in Rack, with each channel's controls grouped (the developer's: "the panel art/layout should be mostly redone. i'd like to keep the background and my logo plus the hand drawn smiley face. the rest can be redone to make it look better. i think i'd also like to reorganize the middle section to organize the slew/offset knobs + the output cents reading and lights by channel so each channel is grouped instead of split across the panel.").

### Docs: Plan v2.1.0's signal path fixes and v2.2.0's quantizer modes

- v2.1.0 gains a fix milestone before it ships. The Range offset goes before the quantizer, and the global range stays in Vpp with its offset in volts (the developer's: "the global range still being vpp and it's offset in volts i think still makes sense since everything is quantized within that range."). Each channel's shift moves by the tuning's period, reading "Octave shift" where the period is an octave and "Period shift" elsewhere (the developer's: "the pre-quant octave shift either needs to be able to switch to periods seamlessly or disabled outside of octave tunings.", then "Yes, octave where octave"). The browser preview shows every control, and the layout export becomes a dev-build tool (the developer's: "agreed").
- The planning measured a new bug that the fix milestone also fixes: in Quantize → Slew, Up and Down lose their neighbour on a shifted channel, so C4+30¢ with a 2 Vpp range and a shift of +2 plays 2400.00¢ instead of 2600.00¢. `ISSUES.md` records the four bugs the milestone fixes.
- v2.2.0 opens by moving PolyQuanta's settings, patch JSON, menus and engine into the core, before its features, so they're built in the core rather than moved later (the developer's: "agreed").
- Offsets work only in the tuning's steps, with a per-channel detune in cents, and no channel is left unquantized; a channel's strength at 0% gives a raw voice (the developer's: "volts offsets don't make much sense for a quantizer module. i'd probably even consider removing the option to have unquantized channels at all…" and "a separate detune setting slider in cents could be potentially useful, though.").
- A channel's quantize strength is multiplied by the global strength, chords get Stack and Inversion with no octave setting (the developer's: "honestly, it's been so long since i've worked on this i don't remember what i meant by it."), glissando follows a fix that makes the shape knobs curve each glide (the developer's: "ok, makes sense"), and vibrato runs on every channel with the readouts showing exactly what's output (the developer's: "the readouts should still show exactly what is being output.").
- Scale morph moves to PolyQuantaXL, where it can have its second scale and CV, and these features take no CV on PolyQuanta.

### Docs: Mock up new modules and panel redesigns as layout modules in Rack

- A new module, or a module's panel redesign, starts as a layout module that the developer installs and tries in Rack, instead of an HTML sketch, as `CLAUDE.md`'s override **Layout modules instead of sketches** says (the developer's: "honestly, it might be a good idea to do a mockup for new modules. we could probably make them as dummy modules that have the layout/design but don't actually do anything, yeah?").
- Rack runs only on the desktop, so a layout module shows the real size, knobs and menus beside a real patch, and options such as PolyQuantaXL's mixing models can be tried as a menu choice on it.

### Docs: Replace the README's outdated panel image before v2.1.0

- `TODO.md`'s release to-dos gain a clean screenshot of the current panel for the README, whose image shows an older layout (the developer's: "that png you're looking at is outdated.").

## 2026-12-06

### Docs: Move the scale and tuning ideas to TODO.md, and group the feature ideas by release theme

- More built-in scales for EDOs other than 12, and more non-octave tunings, are continuing work in `TODO.md`, since each addition is small and never blocks a milestone.
- The feature ideas in `docs/design.md`'s open questions are grouped by the release each is meant for: quantizer modes for v2.2.0, chance for v2.3.0, and routing for PolyQuantaXL in v2.4.0, with PolyFlux in v2.5.0; each theme gets a report before its release and milestones go into `MILESTONES.md` (the developer's: "how about we go ahead and run the reports now?").
- Routing is developed on PolyQuantaXL first, and features are built mostly in the core so they can move between modules, as **Features shared through the core** records (the developer's: "developing them on the XL version first probably makes sense. then we can always take some of the features and put them into the smaller module. as long as they are developed mostly in the core library it should be easy to share features across modules.").

### Docs: Keep plans in the planning docs

- Plans live only in the planning docs, history docs hold only what happened, and every other doc describes what's built (the developer's: "plans only belong in the planning docs. todo, milestones, and issues. history docs hold history only, and everything else should be current state only.").
- `docs/design.md` is a planning doc too (the developer's: "it's planning as well. it'd be one of the first docs written in a new project.").
- `docs/architecture.md` is a map of the code now, and `CLAUDE.md`'s doc map says planned technical design is in the milestone entries that build it.
- The README's planned modules, PolyQuantaXL and PolyFlux, and PolyQuanta's list of feature ideas moved to `docs/design.md`, the modules as planned modules and the ideas as an open question, since none has a release or a settled design; they're to be sorted into milestones or `TODO.md` next (the developer's: "afterwards we should go through all of the planned stuff and get it into milestones or todo").

### Docs: Check the current-state docs' line and size limits

- `CLAUDE.md` lists `check-docs.ps1` as a command that runs without approval and as the check for any docs change, following the writing rules' new limits: no current-state doc line over 800 characters, and an architecture doc within 50,000 characters, kept as a map of the code.
- `docs/dev-setup.md` describes it beside the milestone checker, which it didn't list before.
- Its one problem, the `tests/harness/` bullet in `docs/architecture.md` at 925 characters, is split into sub-bullets with the same content; the doc is 29,275 characters.

### Improvement: Show PolyQuanta's knob values as Rack's own knobs do

- Every knob gives Rack its label, number and unit, so its menu line and tooltip read "label: number unit" and its field holds only the number, at Rack's 5 significant digits (the developer's: "labels are usually left out of the text field and only shown in the label, so there must be a way to have this module do the same").
- Knobs show cents at Rack's precision too, such as "5 ¢", while the menus and readings keep two decimals, so **Cents to two decimals** now covers only those (the developer's: "cents should instead use the default precision as well", and then, asked whether that meant knobs only: "knobs only").
- The rise and fall shapes show their plain value instead of "Log 36%" or "Exp 50%" (the developer's: "shapes can just use the same plain values seen here. the markings on the module show what is what").
- Rack's own parser reads typed text, so a unit after the number changes nothing and expressions work; the Randomize Time keeps its clock ratio in sync mode, the Attenuverter shows " ×" as the channels' Scale slider does, and the four panel switches list their choices.
- The review found that Range offset showed a voltage it didn't play past ±5 V, so it now shows the 5 V it plays; the Randomize Time's taper and ratios, the attenuverter gain and the Range offset's limit moved into a core header with core tests, shared by the knobs and `process()`.
- Sharing those formulas changed `process()`'s machine code; the benchmark, main and the branch run alternately on 2026-12-06 on the AMD Ryzen 9 7950X, differed by -14 to +12 ns per sample on 300 to 350, within run-to-run noise.
- The developer's test passed on 2026-12-06, on the CachyOS desktop with VCV Rack Pro 2.6.6, v2.1.0-dev.11.

### Docs: Group MILESTONES.md by planned release

- `MILESTONES.md` follows the tracker's new layout: one section per planned release, with one sentence and then its milestones in build order, in place of the Planned Releases outline and the Active and Planned Milestones lists.
- v2.1.0's section holds only its heading and sentence, since all its milestones have landed, and stays until the release ships.
- Each planned release has its own series number, and a milestone gets its ID in that series when it's added, so planned milestones no longer wait for promotion to get one (the developer's: "each planned release gets it's own first number").
- Starting the next release, once one is published, is now the release skill's last part, in place of promoting milestones (the developer's: "it becomes the last step in the `pre-release` skill after release is shipped").
- A landed milestone leaves every Depends on that names it, and a condition on starting that isn't a milestone gets its own Starts when bullet (the developer's: "so then milestones are clear whether they are ready to go or not without having to look through history and other milestones").

### M1g - Scala Import

- Scala Import is complete: every tuning is picked from one Tuning menu, built-in just and historical tunings play as unequal tunings that Root moves, and a Scala `.scl` file imports from the same menu and plays the same way, while a file that fails shows why and the tuning stays.
- Every Root and Degrees row names its nearest 12-EDO note and offset in every tuning, and Degrees rows count from 0, as Root rows do, since they're steps above the root rather than scale degrees (the developer's question: "is there a good reason the root menu starts from 0 while the degrees start from 1?").
- An empty description shows the file's name, the file dialog opens in the folder last picked from, and a long description shows whole, as the worker offered.
- A `.scl` file that isn't valid UTF-8 is read as Latin-1, as the format asks of the Scala archive's files, so an accented description survives a patch save.
- The offset knobs read a typed number in their own unit and no longer read typed units (the developer's: "i'd just get rid of the typing of units and just have them accept only numbers based on whatever mode the knob is in"), which also removed the review's bug of a "¢" typed on a Semitones knob setting steps.
- A knob's own field text entered unchanged now keeps its value, where the Global offset field set the knob to 0 and the Slew add field divided its time by 1000; the developer asked for the Global offset fix before testing, and the advisor widened it to every knob field.
- The developer's test passed on 2026-12-06, on the CachyOS desktop with VCV Rack Pro 2.6.6, v2.1.0-dev.10.

### Docs: Plan 12-EDO note names and two-decimal cents in Scala Import's Import menu slice

- Every Root and Degrees row will name its nearest 12-EDO note and offset in every tuning, as unequal tunings' Degrees rows already do, replacing the 5-cent cutoff and the "≈" (the developer's: "root and scale degrees should probably always show the closest 12-TET note and how far it's off from it"); **Notes named in 12-EDO** replaces **Degrees name unequal notes**.
- Every cents value the module shows will have two decimals, Stickiness and the offset knobs included (the developer's: "i'd probably make every cents display use 2 decimals like the modules per-channel output readings for consistency across the module"), as **Cents to two decimals** records.
- Both go into the Import menu slice, so one session and one test cover them with the Scala import.

### M1g: Put every PolyQuanta tuning in one Tuning menu, with built-in just and historical tunings

- Scala Import's Presets slice: one Tuning menu groups EDO, Non-octave, Just intonation and Historical temperaments, and eight built-in tunings play as unequal tunings that Root moves, so uneven tunings are playable before the Scala import itself lands.
- Switching into or out of an unequal tuning carries each note by its interval above the root, and the root as r/12 of the unequal tuning's period, both ways; between EDO and non-octave tunings the carry is unchanged, bit for bit.
- The review found that placing notes by absolute position out of an unequal tuning changed a scale on a round trip, such as Pythagorean major through Bohlen-Pierce and back at 10 of 12 roots, and that the offset knobs' Semitones counted the EDO setting in every tuning; both are fixed and tested.
- The Carlos scales take the least-squares fit that Benson gives, which rounds to Carlos's own published steps, the Golden Ratio and Fibonacci presets divide exact φ, and the Harmonic Series presets went, since they were 16- and 32-EDO.
- The non-octave patch keys were renamed with the unequal ones, so an older patch on a non-octave tuning loads Carlos Alpha, as **Old patches** allows.
- The developer's test passed on 2026-12-06, on the CachyOS desktop with VCV Rack Pro 2.6.6, v2.1.0-dev.9: F# Pentatonic Minor kept its notes and root from 12-EDO to Pythagorean and back, and through 13-EDO and back; they found the one menu much clearer, and Pythagorean a little nicer for their generative ambient music.

### Docs: Plan one Tuning menu, and settle Root in historical temperaments

- Root moves every unequal tuning, built-in or imported, historical temperaments included, so a temperament plays its best intervals in the root's key instead of keeping each key's colour; **Tunings on their own terms** records the principle and closes the open question (the developer's: "everything outside of EDO should be handled in whatever way makes the most sense and produces the best result").
- One Tuning menu replaces "Tuning system", "EDO" and "TET presets (non-octave)", grouped as EDO, Non-octave, Just intonation and Historical temperaments, with the Scala import there rather than in the Scale menu (the developer's: the menus "feel a bit confusing because "EDO" and "TET" are often used interchangeably").
- The built-in just and historical tunings play in the mode imported tunings use, so the Presets slice renames it and its patch keys for unequal tunings, and TET for non-octave tunings.
- Tuning controls no longer lock while a Scala file plays: the built-in unequal tunings need switching out of that mode anyway, and importing the file again undoes leaving it.

### Docs: Plan built-in historical tunings first in Scala Import, and name module-check in CLAUDE.md

- Scala Import's Presets slice now comes before its Import menu, and adds built-in historical 12-note tunings: Pythagorean, 5-limit just intonation, quarter-comma meantone, Werckmeister III and Vallotti (the developer's: "there should be at least some uneven tunings built in to the module without needing to import Scala").
- `docs/design.md` opens the question of whether Root moves a historical temperament or picks the key within it, to settle before that slice is built.
- `CLAUDE.md` lists `make -C tests/harness module-check` among its commands and its checks for patch JSON and tuning switches, and notes that the core tests link the system's Jansson.

### M1f - Unequal Tunings

- PolyQuanta handles tuning tables with uneven intervals: stickiness is limited per boundary between scale notes, tables carry a pitch origin so an imported tuning moves with Root, and patches save an imported tuning's notes, period and name; uneven tunings themselves arrive with Scala Import.
- Switching tunings carries the root and each scale note to the nearest new step by pitch, and a scale of every note stays every note; the review found that the first version rounded root and note separately and dropped a note in finer tunings.
- In equal tunings everything plays bit for bit as before, and the Stickiness header now shows its limit to a tenth of a cent.
- The core tests link the system's Jansson to round-trip patch saving, and a harness check drives the real module's tuning switches and save and load.
- Code that only loaded older patches is gone, as **Old patches** allows.
- The developer's test passed on 2026-12-06, on the CachyOS desktop with VCV Rack Pro 2.6.6, v2.1.0-dev.8, on a copy of a patch: Carlos Alpha from 12-EDO C major kept 7 of its 9 notes, and 31-EDO's Stickiness header read "max 15.4¢".

## 2026-12-05

### M1g: Parse Scala .scl files into tuning tables

- Scala Import's Parser slice: a Rack-free parser turns a `.scl` file's text into a tuning table or rejects it with its line and a reason; nothing calls it yet, so it landed after review without a test in Rack.
- It was built alongside Unequal Tunings, since it needs only the existing tables.
- Its reading rules were checked against the Scala program's own description of the format, https://www.huygens-fokker.org/scala/scl_format.html, the first lookup under the developer's new rule to use high-quality published sources and cite them; that found one difference, now fixed: a value with a second `/` or `.` is an error.
- Notes must ascend: a descending file, a note below 1/1 included, is rejected rather than sorted, per **Descending Scala files are rejected**.
- The review found an untested merge loop, a period too large for a float, and a cut that could split a UTF-8 character; all three are fixed and tested, and the Import menu slice now notes that an old file's description may not be valid UTF-8 for a patch.

### Docs: Settle how Root, the stickiness limit and tuning switches work in unequal tunings

- In a tuning with uneven steps, Root moves the whole tuning so its first note lands on the root, which needs a pitch origin in the table; Unequal Tunings builds it.
- Every output keeps Rack's 1 V/oct standard with 0 V at middle C, in every tuning (the developer's: "the only thing that should be tied to 0V is that it's where VCV racks 1v/oct is based on which equals Middle C").
- The Stickiness header names an uneven tuning's limit in the same form as in equal tunings, and switching tuning carries the scale over by position in the period.

### M1e - Quantizer Latch in Cents

- The latch compares its input in cents against the tuning table's midpoints between allowed notes, keeping each channel's note as a table entry and a period, so Unequal Tunings can build on it.
- Every existing tuning plays the same notes as before, except for inputs within a float rounding step of a threshold or of a midpoint; a comparison with the old step latch, which stays in the tests as reference, checks each such input.
- In Quantize → Slew, Up, Down and Directional move to the next scale note across gaps wider than one step, as in Slew → Quantize; in v2.0.2 they fell back to the latched note there.
- At 0¢ stickiness, an input exactly halfway between two scale notes now follows the tie rule, or holds the note the latch is on, in every octave, where float rounding had decided it differently by octave.
- In TET tunings each note plays one voltage, where the neighbour and the latched note had differed by a float rounding step.
- Two review rounds tightened the comparison's accepted cases and added a test for the halfway hold.
- The developer's test passed on 2026-12-05, on the CachyOS desktop with VCV Rack Pro 2.6.6, v2.1.0-dev.7: F4 + 20¢ with Up in Quantize → Slew played G4, and their own 12-EDO patches sounded as before.

### Docs: Plan the TET preset corrections with Scala Import's presets

- Carlos Alpha and Beta's step sizes and the Golden Ratio and Fibonacci presets' rounded φ are corrected in Scala Import's Presets slice, beside the Harmonic Series removal, rather than on their own branch now (the developer's: "i think we'll fix them when Unequal Tunings are actually fully supported").

### Docs: Make every module's menus use the shared stay-open items

- `CLAUDE.md` says every module's menu items are the shared `hi::ui::menu` items, and overrides the standard's tooltip rule: a greyed menu item shows its reason as right-hand text, since Rack's menus have no tooltips.

### Improvement: Keep PolyQuanta's menus open while its settings change

- Clicking a setting in PolyQuanta's menus applies it and keeps the menu open, so several can be changed at once (the developer's: "i think it should extend to most of the menu to make using it a better experience"); only the panel layout export and Rack's own items still close it.
- The stay-open item is shared in `src/core/ui`, so other modules can use it (the developer's: "i'd put it into core so it can be used on other modules too"), and the module template's menu example uses it.
- Everything an open menu shows follows each change: ticks, greyed items with their reasons, and submenu headers that show their current value, which the developer asked for.
- From the developer's tests, the status lines went: the Scale header shows the scale's name and MOS, EDO its step size, Stickiness its limit, and Signal chain its order in words, and the EDO options dropped "-EDO" (the developer's).
- `docs/design.md` follows the standard's new entry format, without statuses or marks of whose decision each was.
- The developer's test passed on 2026-12-05, on the CachyOS desktop with VCV Rack Pro 2.6.6, v2.1.0-dev.6.

### Improvement: Keep at least one note in PolyQuanta's scale

- A scale always keeps at least one note, as **Scales keep a note** in `docs/design.md` says, since an empty scale left a quantized channel nothing to play (the developer's: "\"no notes selected\" should probably not be allowed").
- "Clear to Root" replaces "Clear All Notes", and the last ticked Degrees row and Invert of a full scale are greyed out with the reason as right-hand text, since Rack's menus have no tooltips; the developer's test found that text fine.
- A scale with no notes, or one left with the wrong length by a tuning change, plays every step under one rule that the tables, editors, checkmark and status line share, so opening Degrees after a tuning change no longer clears the scale.
- The code that existed only for an empty scale is gone, which made every benchmark row 2–6% faster.
- Ctrl-click keeps Rack's menus open, so the Degrees and Invert actions check again on click and publish nothing when refused; while testing, the developer asked for most of the menu to stay open on a plain click, which comes next on its own branch.
- The developer's test passed on 2026-12-05, on the CachyOS desktop with VCV Rack Pro 2.6.6, v2.1.0-dev.4.

### M1d - Tuning Tables

- The quantizer looks up allowed steps in tuning tables built on the UI thread and handed to `process()` without a lock, so its CPU use no longer grows with the tuning's size or the scale's gaps; `docs/performance.md` has the numbers.
- `process()` no longer reads the scale mask a menu can reallocate, which since v2.0.2 could crash Rack or play a wrong note when the tuning or scale changed during play.
- Output stays bit for bit the same, as both golden files show, and differential tests compare the tables with the old linear searches, which stay in the tests as their reference.
- A table holds the tuning's notes, with 0 first, and the scale as per-note arrays, since a scale can leave out its root; the lookups keep today's tie rule exactly, including the step below at a half-step midpoint under 0 V.
- The full old-against-new comparison would have taken about 12 minutes, so it's sampled to keep the core tests near 10 seconds, every root up to 12-EDO and one above, with the table's own tests covering every root.
- Opening the Degrees submenu after a tuning change still clears the leftover scale here; the developer decided instead that a scale always keeps at least one note, built on its own branch (the developer's: "i feel like "no notes selected" should probably not be allowed because logically that would mean nothing reaches the output for quantized channels which makes no sense").
- The developer's test passed on 2026-12-05, on the CachyOS desktop with VCV Rack Pro 2.6.6: their own 16-channel 12-EDO patch sounded as before, with much lower CPU use.

### Docs: Remove the pull request template

- The pull request template described the pull-request workflow the project no longer uses, since branches land by squash merge on main.

### Docs: Check both golden files for latch and process() changes

- `CLAUDE.md`'s check for latch and `process()` changes is now `make -C tests/harness golden-check`, which covers the slew goldens as well as the latch trajectories, and its worktree rule regenerates both after a conflict.

### M1c - Slew Fixes

- With every slew knob at 0 notes change at once, and every glide lands exactly on its note: Post's slew took its rate from the quantized output and stopped short of held notes, and a float slew stalled long glides up to 130 cents away.
- Turning a channel's slew on, changing the channel count, or loading a patch starts the slew from its note instead of gliding from an old voltage, often 0 V; loading a patch was added after review (the developer's).
- Strum starts a delay only when a channel's target changes, which fixes a freeze on slowly moving strummed channels that exact landings made common (the developer's).
- Typed times in the global "Slew add" field now parse like the channel fields; before, "5 ms" was ignored and a bare "5" set 5 s.
- The Rise and Fall shape knobs only scale the glide time, as they did in v2.0.2; that's recorded in `ISSUES.md` rather than fixed here (the developer's).
- Two review rounds found the width-change seeding incomplete before the test, so slew goldens recorded from the real `process()`, checked by `make -C tests/harness golden-check`, now pin how the slew is wired.
- It was tested together with Scale Data Fixes and lands with it as one commit (the developer's: "change the workflow so multiple milestones can land as one commit if they're tested together").
- The developer's test passed on 2026-12-05, on the CachyOS desktop with VCV Rack Pro 2.6.6, in one build with Scale Data Fixes, v2.1.0-dev.2.

### M1b - Scale Data Fixes

- Every scale menu, Degrees label and status-line name is right for every EDO and root, and the quantizer's dead code is gone; the broken tables and labels came after v2.0.2 and never shipped.
- The repaired presets hold their scales' notes: 53-EDO 5-limit Major and Minor, Pythagorean Major, Harmonic Series, Bhairavi, Shruti and Saba, 24-EDO Saba, and 31-EDO Raga Yaman and Raga Bhairav.
- 7-limit Major keeps every major-scale note and adds 7/4 as an eighth note, so it stays a major scale (the developer's).
- Komal re is 16/15 in the six 53-EDO ragas that used a natural second for it: Bhairavi, Bhairav, Ahir Bhairav, Marwa, Poorvi and Todi (the developer's).
- Each TET's Scale menu lists the scales for its own step count, so "Fibonacci (8-tone)" no longer offers 5-EDO presets that leave 3 of its steps silent (the developer's).
- MOS detection finds every mode of a MOS scale and requires two step sizes, also above 24 steps, and when two presets share a mask the one last picked names it.
- The developer's test passed on 2026-12-05, on the CachyOS desktop with VCV Rack Pro 2.6.6, in one build with Slew Fixes, v2.1.0-dev.2.

### Docs: Give branches tested together one dev version

- Branches tested together share one dev number, set on their testing branch, instead of one each (the developer's: "when multiple branches are working side-by-side and will be tested together they shouldn't take up multiple versions").

### Docs: Drop old-patch compatibility until the VCV Library release

- `CLAUDE.md` drops its override that kept every released version's patches loading, so the standard no-compatibility rule applies, and `docs/design.md`'s **Old patches** entry says compatibility starts with the first VCV Library release (the developer's: "this module set is not actually released to the VCV rack library so i'm not worried about it loading old patches correctly at this point").
- Unequal Tunings no longer loads v2.0.2 patches or adds a schema version, and its Persistence slice removes the code that exists only for older patches.

### Docs: Name the version command and when each test build gets its dev number

- `CLAUDE.md` names `scripts/set-version.sh` as the version command, and each branch the developer installs sets the next dev number before the test, with the advisor numbering branches tested at the same time.
- A conflict over the version keeps the higher dev number.

### Chore: Add the version command and set the first dev version of v2.1.0

- `scripts/set-version.sh` sets the version in `.version`, the standard's version file, and without the `v` in `plugin.json`, which Rack reads, so a test build shows which build is installed (the developer's: "I want dev versions while testing, so I can tell which build is installed").
- The version is `2.1.0-dev.1`, the first dev version of v2.1.0, and the developer's test on 2026-12-05 found it in PolyQuanta's right-click menu in VCV Rack Pro 2.6.6.

### Docs: Convert the completed milestones into a dated history and start the design doc

- `MILESTONES-COMPLETED.md` became this history, and `docs/design.md` took the product's lasting decisions: the quantizer rules from `CLAUDE.md`, and the product decisions of the active milestones, which now cite them by name.
- The root-relative mask rule left `CLAUDE.md`, since `docs/architecture.md` holds it, and `docs/architecture.md` now cites the latch's design entries instead of repeating them.

### M1a - Quantizer Latch Fixes

- PolyQuanta plays the nearest allowed note in every mode, stickiness holds notes at scale boundaries again, and 16 channels at large EDOs use far less CPU, as `docs/performance.md` records.
- The change detector compared a flag that nothing recorded, so every quantized channel reset all 16 latches on every sample and stickiness did nothing. That bug came after v2.0.2 and never shipped.
- v2.0.2's own latch played one step late in Slew → Quantize, sent a still input there under Directional to the degree below, and walked through the notes in between on a jump; the new latch fixes all three.
- Both signal chains share one latch, which switches at the midpoint to the next allowed note plus the stickiness and goes straight to the allowed note nearest the input (the developer's).
- A wobble across a note boundary flips Directional's output by design, so the no-flip criteria cover only Nearest, Up and Down (the developer's: "directional flipping with wobbling input is expected and not an issue").
- The developer's first test found Directional flickering between notes on a 0.01 Hz LFO, because it took its direction from one sample's change; it now takes its direction from a short memory of the input's movement (the developer's), held for 10 ms.
- Directional still flickers on input slower than about 1.2 cents per second, recorded in `ISSUES.md`.
- The developer's test passed on 2026-12-05, on the CachyOS desktop with VCV Rack Pro 2.6.6.
