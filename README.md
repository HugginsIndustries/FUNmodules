# HugginsIndustries FUNmodules for VCV Rack

Experimental (but musical!) modules for VCV Rack 2. Have **FUN** 🙂

## Contents

* [Modules](#modules)

  * [PolyQuanta](#polyquanta-wip)
  * [Blank](#blank)
  * [Panel themes](#panel-themes)
* [Changelog](#changelog)
* [Building from source](#building-from-source)
* [License](#license)

## Modules

### PolyQuanta (WIP)

<p align="center">
  <img src="docs/images/PolyQuanta.png"
       alt="PolyQuanta module UI"
       width="800">
  <br>
</p>

An **8-channel polyphonic Swiss-army quantizer**. Add controllable glides and scale-locked notes to mono or poly CV streams.

**Features**

* **Panel**: 50 HP, with a margin of the panel's background down each side, its title between the top screws, the maker's marks, the HI logo, "Huggins Industries" and a smiley, along the foot, the global strip along the top, one display of Preset, Tuning, Root and Scale boxes, IN 1–8 and POLY IN down the left edge with MOD 1–8 and MOD ALL beside them, OUT 1–8 and POLY OUT down the right with CHANGE 1–8 and CHANGES beside them, and a block for each of channels 1–8, topped by the channel's display, its name on the left and its readout on the right, with 16 knobs: Step, Octave, Strength and Detune, a slew row of rise and fall times and curves, and two vibrato rows, Rate, Depth, Offset and Delay over Swell, Wave, Width and Drift, all labelled in capitals.
  * Every knob sits in a light strip, dimly its channel's color where it's unlit, lit in its channel's color from its zero, the middle or the left end, to its setting, and in its channel's CV color from its setting to where CV through the MOD jacks moves it, each part of the strip lit once. While its knob does nothing, such as a vibrato knob while the channel's Rate plays 0, its strip goes dark. On a channel whose two colors are the same, the strip is lit in that color from its zero to where CV moves the knob. The strip glows by Rack's Light bloom setting.
  * The channels' displays and the global strip's are lit, as Rack's lights are, so they stay bright when Rack's Room brightness is turned down, each on its own color dimmed to a fifth, which stays lit too, as each knob's strip does.
  * Each channel has two colors, each one of eight, White, Red, Orange, Yellow, Green, Blue, Indigo or Violet, picked from "Color" and "CV color" in the menu a right click anywhere on its display opens: its color lights its display and its knobs' settings, and its CV color lights where CV moves its knobs. Both start on "Match global", which follows the module menu's "Display color", and the CV color can also be "Match channel", the channel's own color.
  * "Display color", in the module menu's Panel section, picks the global strip's color, "Match theme" at first, which takes the color of the panel's theme, Light or Dark, and in "Channels" and "CV" the colors a channel and its CV take on "Match global". "Channels" starts on "Match global", so a new module's channels light in its theme's color, and "Rainbow" lights channel 1 White, 2 Red and so on, and "CV" starts on "Match channel", so a new module's CVs light in their channels' colors, while "Reverse" gives each channel's CV the color of its mirror, channel 8's for channel 1. Each pick is one undo step.
  * Each channel's readout shows its output in Hertz, such as 261.63 Hz for 0 V, C4, by Rack's 1 V per octave, in kHz from 10 kHz up, or in cents from C4, from A4 or from the reference pitch, counted on the reference's own 12-EDO, picked by "Output units" in the module menu's Panel section. A new module shows Hertz, and each pick is one undo step.
  * Each knob's menu has "Apply to", which gives that knob's value alone to all, the odd or the even channels or any one channel.
  * The Tuning, Root and Scale boxes show the tuning, root and scale playing, and a click on one opens its menu. The Tuning box shows an EDO or a non-octave tuning with its step size, such as "Bohlen-Pierce (146.30¢)", and a just or historical tuning by its name.
  * Each box's ◀ and ▶ step to the previous or next item of its menu, wrapping at the ends, as one undo step: Tuning's through 54 tunings, the EDO menu's quick picks and then the non-octave, just and historical tunings, Root's through the roots, Scale's through the tuning's named scales and then its MOS scales, and Preset's through the presets. The arrows sit inside their boxes, lit in the display color, and brighten under the mouse. An arrow with nothing to step to is greyed, and its tooltip says why.
  * Each channel's display shows its name, CHANNEL 1 to CHANNEL 8, and a click on the name takes a typed name of up to 16 characters, which the patch saves and the channel's IN, OUT, MOD and CHANGE jacks and its knobs show in their tooltips, such as "BASS V/oct input" and "BASS step", as Rack's MIDI-Map does for a mapped knob. A rename is one undo step, and a name left empty goes back to its default. "Initialize", last in its menu, gives that channel alone what the module's Initialize gives it.
  * The module menu's Panel section's "Theme" picks the panel's look, as on every FUNmodules module (see [Panel themes](#panel-themes)).
* **MOD inputs**: MOD 1–8 each add CV to their channel's 16 knobs, a poly cable's channel 1 to Step, 2 to Octave and so on in the block's reading order, and MOD ALL adds to every channel's, on top of each channel's own MOD.
  * 10 V spans a knob's full travel: ±5 V sweeps a knob centred on 0 to either end, and 0–10 V a knob starting at its left end over its whole travel. A value stops at the knob's ends, and Wave and Octave play their nearest place.
  * A cable moves only the knobs it has channels for, so a mono cable moves only Step.
  * CV never moves the knobs themselves, so their menus and the patch keep their settings.
  * A Rate CV raises from 0 restarts the vibrato, as turning the Rate knob up from 0 does.
* **Polyphonic**: up to 8 channels, one for each of the panel's blocks.
  * Each channel plays its own IN, a poly cable there giving its first voice; otherwise POLY IN's matching voice, a mono cable in POLY IN playing on every channel; otherwise 0 V.
  * **Channel spreading**, in the module menu's Channels, fills each channel with neither its own IN nor a POLY IN voice from the nearest plugged IN above it, so one cable in IN 1 plays on all 8 channels, each through its own knobs, and cables in IN 1 and IN 5 play on channels 1–4 and 5–8.
  * POLY OUT carries every playing channel, and OUT 1–8 each carry their own channel, 0 V while it isn't playing.
  * Auto, the default count, plays up to the highest channel with something to play, so 4 cables in IN 1–4 play 4 channels, and with nothing plugged all 8 play. The Channels menu also sets 1 to 8 by hand.
  * A change of count fades POLY OUT out and back in, while OUT 1–8 carry their channels on untouched.
  * A bypassed PolyQuanta passes POLY IN to POLY OUT and each IN to its own OUT.
* **Tunings**: one Tuning menu, opened from the panel's Tuning box, with EDOs from 1 to 120, non-octave tunings such as Bohlen-Pierce, Golden Ratio and the Carlos tunings, built-in just intonation and historical temperaments, and imported Scala (.scl) scale files, which the patch keeps.
  * Every tuning sits on one reference pitch, A4 = 440 Hz in a new module, or one of 14 other standards from the menu's "Reference pitch", from A4 = 392 Hz to A4 = 466 Hz and Scientific pitch's C4 = 256 Hz: the tuning moves so its note nearest the reference note sits on it, and 12-EDO at 440 Hz plays Rack's own notes.
* **Root and scale**: set from the panel's Root and Scale boxes. Root moves the scale, or the whole tuning in just, historical and Scala tunings. The Root menu lists one period of notes from the reference note, each named where its root lands, such as "C +15.64¢" in 5-limit just, with octave numbers in non-octave tunings. The Scale menu has chords and scales for every EDO, the non-octave tunings and 12-note tunings, MOS scales by size, generator and mode in EDO and non-octave tunings, and a Degrees menu to tick any notes, each named by its nearest note on the reference's 12-EDO. The Scale box shows a named scale's name, or a custom scale that is a MOS by its label, such as "MOS 7 · gen 18\31 · 5L 2s · 3|3 Dorian". Changing the tuning carries the root and scale over.
* **Quantizer**: Directional Snap, Nearest, Up and Down rounding, Nearest in a new module and the shipped presets, a Stickiness setting that holds a note while the input wavers near a boundary, and each channel's quantize strength, its block's Strength knob, from 0 to 100%; a channel at 0% plays its input.
* **Signal chain**: Slew → Quantize glides and then quantizes, so every note stays in tune, and Quantize → Slew quantizes and then glides between the notes, like a pitch bend.
* **Glide/Slew**: each channel's own rise and fall, its block's slew row: the rise's Time and Curve shape a move up, and the fall's a move down. A Curve fully left starts fast and finishes slow, at 0 it's even, and fully right it starts slow and finishes fast. Both Times at 0 stop a channel's glides.
* **Slew options**: in each Time knob's menu, under "Slew options", with "Apply to" for other channels.
  * **Constant time**, on by default and set for the rise and the fall apart: every move in its direction takes its Time knob's time whatever its distance, in either signal chain, and the knob reads ms or s. A sudden change of note starts a new glide, while slower movement, such as a vibrato, passes straight through. Turned off, that direction follows its input as Bogaudio's shaped slew does: its Time knob sets the time an octave's move takes, read in ms/oct, so smaller moves are quicker.
  * **Every note**, off by default and set for the rise and the fall apart: in Slew → Quantize, a glide in its direction steps through every note of the tuning, not only the scale's, and lands on the scale note the input quantizes to.
* **Offsets**: each channel's Step knob moves its input by the tuning's own steps, up to one period either way, landing on whole steps as it turns, so in a just or historical tuning each step is one of its notes, and its Octave knob by whole periods, from -5 to +5. Its Detune knob moves its output by up to 100 cents after the quantizer.
  * When the tuning changes, each channel's Step knob keeps its share of the tuning's period, so +7 steps in 12-EDO become +8 in Bohlen-Pierce, as the scale stretches across the new tuning.
* **Output limit**: each channel's output is limited to ±10 V, after its detune and vibrato, and nothing limits a channel before that, so a channel whose octave shift brings it back from past 10 V plays its real note.
* **Strum**: delays each channel's note changes by a spread in ms, upward, downward or at random: each channel holds its note for its delay, then moves.
* **Vibrato**: each channel's own vibrato after the quantizer, from its block's Rate, Depth and Delay knobs: its rate, from 0.1 Hz to 1 kHz on a log taper, off at 0, its depth and a delay after each new note; a strummed note keeps its vibrato while it waits.
  * Its Depth reaches 300 cents, on a taper that keeps the usual vibrato depths in the knob's first half. With "Depth in steps" in its menu it reads 0 to 3 of the tuning's steps instead, landing on eighths as it turns, so a bend lands on a note in any tuning: each step reaches the tuning's next note up or down from the note playing, or the scale's with "Steps stay in scale", and a channel at 0% strength uses the tuning's average step.
  * Its shape, from the block's second vibrato row and Offset: Offset moves the wobble below, around or above the note, Depth staying the farthest it goes, so at +1 it bends from the note up to the depth; Swell grows it in from nothing over up to 2 s once the delay has passed; Wave picks a sine, a triangle or a square, which trills; Width sets the climb's share of each cycle, leaning the sine, turning the triangle into a ramp and setting the square's pulse width; Drift varies each cycle's length at random, up to 50% either way.
  * Each new note's vibrato starts on the note's own pitch, whatever its Offset.
* **Change gates**: CHANGE 1–8 each give a 10 V gate whenever their channel plays a new note, and CHANGES carries all 8 on one poly cable.
  * A gate rises as the channel's output starts moving to its new note, after any strum delay, and in Slew → Quantize at each note a glide steps through.
  * Each channel's gate lasts its own Length, 200 ms in a new module, from 1 ms, a trigger, to 2 s, set in the menu a right click on its display opens, with its own "Apply to".
  * A new note while the gate is high drops it for 1 ms, then raises it again for its whole length, so an envelope starts again.
  * A channel fires once when a change of count adds it, as its OUT starts carrying it. A patch's load and Initialize fire nothing, and a channel at 0% strength fires nothing.
* **Copy a channel**: "Copy settings to", in the menu a right click on a channel's display opens, gives all its settings, both its colors and every knob of its block, but not its name, to any one of channels 1–8, or to all, the odd or the even ones, so a voice can be copied and then tweaked, such as detuned.
* **Presets**: the Preset box opens PolyQuanta's presets, which are Rack's own module presets, so Rack's Preset menu lists the same ones.
  * "User presets" lists your own, and "Factory presets" the 15 that ship with PolyQuanta, in four groups: Chords, Glides and strums, Vibrato, and Tunings.
  * A preset holds every knob and setting, the tuning, root and scale, and the channels' names and colors. One saved from the Preset box leaves out the panel's theme and its display colors, so a recall leaves them as they are, while one saved from Rack's own Preset menu brings back the theme and display colors it was saved with. Picking one recalls it as one undo step, and the menu stays open, so presets can be tried one after another.
  * Save writes over your preset picked, "Save as…" saves a new one, and "Open presets folder" opens the folder of your presets, to rename or delete them.
  * The box shows the preset's name, with a * before it once anything has changed since.
* **Randomize**: Rack's own Randomize, from the module menu or Ctrl+R, gives every knob and switch on the panel a fresh value, and picks a random tuning from the Tuning box's 54, then a random root and named scale of it, all as one undo step. PolyQuanta has no randomize section of its own.
* **Initialize**: Rack's own Initialize, from the module menu or Ctrl+I, returns the module to a new one's state, every knob and setting, the channels' names and colors and the tuning, root and scale included, the Preset box to "SELECT PRESET", the display colors to a new module's, and the panel's theme to Default, as one undo step.
* **Menus that stay open**: settings apply as you click, so several of a menu's settings can be changed one after another, and the knobs show and take their values as Rack's own do.
* **Undo for menu settings**: Rack's Undo and Redo take back or redo each change made from the menus, one step each, named after its item, such as "Undo Rise Constant time", a theme picked included.
* Designed to be **CPU-light**, as [docs/performance.md](docs/performance.md) measures, and friendly for live tweaking.
* **Fun secrets hidden away** 🙂

**Typical uses**

* Quantized glides for melodic lines.
* Tight, scale-locked arpeggios from smooth LFOs or envelopes.
* Clocked “steppy” motion that still lands on musical notes.
* Poly CV processing for layered voices and chords.
* Generative ambient patches with minimal module count (my favorite).

### Blank

A plain panel in the plugin's theme, for filling gaps in the rack.

* Added 1 HP wide. Drag either edge to resize it a whole HP at a time, from 1 HP up with no limit, as one undo step. The patch saves its width.
* While Rack's "Lock module positions" is on, only its right edge resizes it, since a drag of its left edge moves it.
* A paste or a preset that widens it into the module beside it moves it to the nearest place it fits.
* Its screws follow its width, it joins the main module beside it into one panel, and its module menu's Panel section has "Theme" (see [Panel themes](#panel-themes)).
* Initialize returns its theme to Default and keeps its width.

### Panel themes

Every FUNmodules module's panel has the same themes, each a silkscreen print over a plain panel color: the labels, title, marks, section outlines and output strips print in one color, the HI logo keeps its black and orange, a border of the print as thick as the outlines runs round each display, so a channel's display and its block share one outline, and a thin one round each knob strip and light. The knobs and input jacks take the print's color, and the output jacks and screws the panel's.

* The module menu's Panel section's "Theme" picks the module's own color and mode: "Color" one of eight, White, Red, Orange, Yellow, Green, Blue, Indigo or Violet, or Rainbow, and "Mode" Light, the color's panel with black print, Dark, a black panel printed in the color, or Auto, which shows Dark while Rack's dark panel setting is on and Light while it's off. "Theme" names the module's theme, such as "Orange, Dark". The patch saves each module's picks, and each pick is one undo step.
* Default, a new module's pick for each, follows the plugin's default, set from the same menu by "Default color" and "Default mode", Orange in Auto at first, and "Theme" puts "Default" before each part that follows it, such as "Default Orange, Default Auto". A default changes every module following it at once, the module browser's previews included, and Rack keeps it in its settings for every patch, so it's no undo step.
* Rainbow is an arch of seven bands, Red outside to Violet inside, across the panel:
  * In Light the panel shows the bands under black print, with the output jacks and screws each in the band behind it.
  * In Dark the panel is black, its outlines and output strips show the bands, and the title, labels, knobs and input jacks each take the band behind them, with the output jacks and screws black.
  * One arch spans a set of joined modules, and on "Match theme" each display lights in its band's color.
* Themes of your own are theme files, JSON files ending `.json`, in the `FUNmodules/themes` folder of Rack's user folder. "Color" and "Default color" list them after the plugin's own, by name, reading the folder again as a patch opens, a module is added or a module's menu opens, so a file put there shows without restarting Rack.
  * "Import theme file…", last in "Theme", copies a theme file you pick into that folder and picks it for the module, as one undo step, so a theme is shared by sending its file. It asks before replacing a theme file of the same name, and refuses a file that isn't a theme, or one named after one of the plugin's own themes, such as `orange.json`, or `default.json`, saying why.
  * A module whose theme file has gone shows the plugin default's color in its own mode and keeps its theme, which comes back once the file is there again. "Theme" marks it, such as "sunset (missing), Dark", and "Color" lists it greyed, with "Missing" beside it. A default whose file has gone shows Orange.
* Every panel places its screws by its width, each over a hole of the rack's rail.
* FUNmodules modules side by side in a row join into sets that read as one panel: no border line shows between them, and their screws sit where one panel of the set's width would have them, so a 1 HP Blank each side of PolyQuanta puts the screws in PolyQuanta's corners.
  * A set has one main module, such as PolyQuanta, and any Blanks beside it. A Blank never joins another Blank, two main modules never join, and a Blank between two main modules joins the one on its left.
  * A Blank that joins no main module, and a module of another brand, keep their own borders.
  * A set shows its main module's theme: a Blank joined to PolyQuanta takes PolyQuanta's, following a change of it at once, and goes back to its own once it leaves the set. While it's joined, its own "Color", "Mode" and "Import theme file…" are greyed, with "Follows PolyQuanta" beside them.
* A bypassed module looks switched off: its panel stays as it is, and its displays, knob strips and lights go dark.

## Changelog

See **[CHANGELOG.md](CHANGELOG.md)** for release history.

## Building from source

See **[docs/dev-setup.md](docs/dev-setup.md)** for building, testing, and installing on Linux and Windows.


## License

See **[LICENSE](LICENSE)**.
