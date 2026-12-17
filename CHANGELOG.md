# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added

- **Blank**: A new module, a plain panel in the plugin's theme for filling gaps in the rack. It's added 1 HP wide, and dragging either edge resizes it a whole HP at a time, from 1 HP up with no limit, as one undo step. The patch saves its width, and its screws follow it.
- **Joined panels**: FUNmodules modules side by side in a row join into sets that read as one panel: the border line between them goes, with no seam at any zoom, and their screws sit where one panel of the set's width would have them, following at once as modules are moved, added, removed or resized. A set holds one main module, such as PolyQuanta, with the Blanks beside it: two Blanks never join each other, two PolyQuantas never join, and a Blank between two PolyQuantas joins the left one. A module of another brand beside them keeps its border.
  - A Blank joined to PolyQuanta takes PolyQuanta's theme, following a change of it at once, and goes back to its own when it leaves the set. Its own "Color", "Mode" and "Import theme file…" are greyed while it's joined, with "Follows PolyQuanta" beside them.
- **Bypass**: A bypassed FUNmodules module looks switched off: its panel stays as it is, where Rack fades it, and its displays, knob strips and lights go dark.
- **Panel theme**: Each module's Panel section's "Theme" picks its panel's color, one of White, Red, Orange, Yellow, Green, Blue, Indigo and Violet, or Rainbow, and its mode: Light, the color's panel with black print, Dark, a black panel printed in the color, or Auto, which follows Rack's dark panel setting. Each follows the plugin's default on Default, a new module's pick, set from the same menu by "Default color" and "Default mode", Orange in Auto at first, which changes every module following it at once, the module browser's previews included, and is kept for every patch. "Theme" names the module's theme, such as "Default Orange, Default Auto" or "Red, Dark". The patch saves each module's picks, and each pick is an undo step.
  - Rainbow paints an arch of seven bands, Red outside to Violet inside, across the panel. In Light the bands show under black print, with the output jacks and screws in their bands' colors. In Dark the panel is black, its outlines and output strips show the bands, and the title, labels, knobs and input jacks each take the band behind them. One arch spans a set of joined modules, and on "Match theme" each display lights in its band's color.
  - Themes of your own: theme files in the plugin's themes folder in Rack's user folder are listed in "Color" and "Default color" after the plugin's own, by name, and show without restarting Rack. "Theme"'s "Import theme file…" copies a theme file into that folder and picks it for the module as one undo step, so a theme is shared by sending its file. A module whose theme file has gone shows the default's color, its menu marking the theme missing, and gets its theme back once the file returns.
- **Change gates**: CHANGE 1–8 each give a 10 V gate whenever their channel plays a new note, as its output starts moving to it, after any strum delay, and CHANGES carries all 8 on one poly cable. Each channel's gate lasts its own length, 200 ms in a new module, from 1 ms to 2 s, set by "Length" in the menu a right click on its display opens, with its own "Apply to", and a new note while the gate is high drops it for 1 ms and raises it again. In Slew → Quantize a glide fires at each note it steps through. A channel fires once when a change of count adds it, as its OUT starts carrying it, while a patch's load and Initialize fire nothing, and a channel at 0% strength fires nothing.
- **Vibrato shapes**: Each channel's vibrato Offset, Swell, Wave, Width and Drift knobs shape its wobble. Offset moves it below, around or above the note, as a bend, Depth staying the farthest it goes from the note, so at its top it runs from the note up to the depth. Swell grows it in from nothing over up to 2 s once the delay has passed, as a singer's comes in. Wave picks a sine, a triangle or a square, which trills between two pitches. Width sets how much of each cycle the climb takes, leaning the sine, turning the triangle into a ramp up or down, and setting the square's pulse width. Drift varies each cycle's length at random, up to 50% either way, so voices at one rate drift apart. Each new note's vibrato starts on the note's own pitch, and each of these knobs' menus has "Apply to". At their defaults the vibrato plays as before.
- **Vibrato depth in steps**: Each channel's vibrato Depth reaches 300 cents, on a taper that keeps the usual vibrato depths in the knob's first half. "Depth in steps" in its menu reads it in the tuning's steps instead, 0 to 3 in eighth steps, so a bend lands on a note in any tuning: each step reaches the tuning's next note up or down from the note playing, so in a just tuning the wobble's top and bottom can differ, and "Steps stay in scale" counts the scale's notes instead, so 1 step in C major is a whole tone up from C. Turning Depth while it's on clicks from one eighth step to the next. Switching it converts the depth, a double-click on Depth while it's on gives 0.25 steps, and Depth's "Apply to" gives both settings with it.
- **MOD inputs**: MOD 1–8 each add CV to their channel's 16 knobs, a poly cable's channel 1 to Step, 2 to Octave and so on in the block's reading order, which each jack's tooltip lists, and MOD ALL adds to every channel's knobs, on top of each channel's own. 10 V spans a knob's full travel, so ±5 V sweeps a knob centred on 0 to either end, and a value stops at the knob's ends. A cable moves only the knobs it has channels for, so a mono cable moves only Step. CV never turns the knobs themselves, so menus and the patch keep their settings, and each knob's ring shows in its channel's CV color where CV moves it. A Rate that CV raises from 0 restarts the vibrato, as the knob does.
- **Presets**: The Preset box opens PolyQuanta's presets, which are Rack's own module presets, so Rack's Preset menu lists the same ones. "User presets" lists your own and "Factory presets" the 15 that ship with PolyQuanta, in four groups: Chords, Glides and strums, Vibrato, and Tunings. A preset holds every knob and setting, the tuning, root and scale, and the channels' names and colors, and one saved from the Preset box leaves the panel's theme, its display colors and its readouts' units as they are. Picking one recalls it as one undo step, with the menu staying open, so presets can be tried one after another.
  - Save writes over your preset picked, "Save as…" saves a new one, and "Open presets folder" opens the folder of your presets, to rename or delete them.
  - The box shows the preset's name, with a * before it once anything has changed since, and Initialize sets it back to "SELECT PRESET".
- **Strip arrows**: Each of the global strip's ◀ and ▶ arrows steps its box to the previous or next item of its menu, wrapping at the ends, as one undo step: the Tuning box's through 54 tunings, the EDO menu's quick picks and then the non-octave, just and historical tunings, the Root box's through the roots, the Scale box's through the tuning's named scales and then its MOS scales, and the Preset box's through your presets and then the shipped ones. The arrows sit inside their boxes, lit in the display color, so they stay bright when Room brightness is turned down, and brighten under the mouse. An arrow with nothing to step to is greyed, and hovering it says why.
- **Display colors**: The channels' displays and the global strip's are lit, as Rack's lights are, so they stay bright when Rack's Room brightness is turned down.
  - Each channel has two colors, each one of eight, White, Red, Orange, Yellow, Green, Blue, Indigo or Violet, picked from "Color" and "CV color" in its display's menu: its color lights its display and its knobs' settings, and its CV color lights where CV moves its knobs. Both start on "Match global", which follows the module menu's "Display color", and the CV color can also be "Match channel", the channel's own color.
  - "Display color", in the module menu's Panel section, picks the global strip's color, "Match theme" at first, which takes the color of the panel's theme, and in "Channels" and "CV" the colors a channel and its CV take on "Match global": a new module's channels light in the strip's color, each CV in its channel's color, "Rainbow" lights channel 1 White, 2 Red and so on, and "Reverse" gives each channel's CV the color of its mirror, channel 8's for channel 1.
  - Each display sits on its own color dimmed to a fifth, such as a dark brown behind Orange, and each knob's strip on its channel's, both lit, so they stay at that level when Rack's Room brightness is turned down, like light bleeding from the displays, and every knob can be found in a dark room. Green, Indigo and Violet are the plugin's own shades, truer to their names than Rack's lime green and magenta purple.
  - Each pick is one undo step.
- **Output units**: Each channel's readout shows its output in Hertz, where it showed cents, by Rack's 1 V per octave from C4 at 0 V, so 0 V reads 261.63 Hz, and from 10 kHz in kHz, up to 267.90 kHz at 10 V. "Output units" in the module menu's Panel section switches the readouts to cents from C4, from A4 or from the reference pitch, each counted on the reference's own 12-EDO, so at A4 = 415 Hz a 415 Hz output reads 0.00 cents from A4, and back, as one undo step, and the patch keeps the pick.
- **Reference pitch**: Every tuning now sits on one reference pitch, A4 = 440 Hz in a new module, or one of 14 other standards from the Tuning menu's "Reference pitch", from A4 = 392 Hz to A4 = 466 Hz and Scientific pitch's C4 = 256 Hz: the whole tuning moves so its note nearest the reference note sits exactly on it, so 13-EDO, Bohlen-Pierce, the just and historical tunings and imported Scala files share one pitch standard with 12-EDO, which plays as before at 440 Hz. An unequal tuning's root still picks the note it starts on before the tuning moves, so 5-limit just on C plays its C 15.64 cents above 12-EDO's. A pick is one undo step, the patch and presets keep the reference, and Initialize puts it back to A4 = 440 Hz.
  - The Root menu lists one period of the tuning's notes from the reference note, A, or C at C4 = 256 Hz, each named where its root lands, such as "C +15.64¢" in 5-limit just, without its step number, and every Root and Degrees row names its note on the reference's own 12-EDO. A non-octave tuning's rows carry octave numbers, such as Bohlen-Pierce's "A#4 +46.30¢", and a large EDO's Root submenus are titled by their first and last notes, such as "A–D#", the one holding the root showing it.
- **Channel spreading**: The Channels menu's "Channel spreading" fills each channel with neither its own IN nor a POLY IN voice from the nearest plugged IN above it, so one cable in IN 1 plays on all 8 channels, each through its own knobs, and cables in IN 1 and IN 5 play on channels 1–4 and 5–8. It's off in a new module, and the patch keeps it.

### Changed

- **Eight channels**: PolyQuanta plays up to 8 channels, one for each of the panel's blocks, where it played up to 16. A 16-voice cable in POLY IN plays its first 8, POLY OUT carries at most 8, the Channels menu offers 1–8 and Auto, now named "Auto (match inputs)", and with nothing plugged 8 channels play, each its Step knob's note. A patch keeps channels 1–8's settings only, and PolyQuanta's description in Rack's module browser now reads "8-channel expressive polyphonic quantizer".
  - Auto plays up to the highest channel with something to play, POLY IN's voices or the highest plugged IN, so 4 cables in IN 1–4 play 4 channels, and a 3-voice POLY IN with a cable in IN 4 plays 4.
  - A change of channel count fades only POLY OUT, and a channel already playing carries on through the fade, its glide included, where it used to jump to its note while POLY OUT was silent. A channel the change drops stops its OUT at once, and one it adds starts on its own note once POLY OUT's fade-out ends.
- **New panel**: PolyQuanta's panel is now 50 HP, with a plain background, which shows down each side as well as above and below, and its title, "PolyQuanta: Expressive Polyphonic Quantizer", between the top screws, with the HI logo, "Huggins Industries" and a smiley along the foot: the global strip's display along the top, and a section for each of channels 1–8 topped by its display, its name aligned to the left and its readout to the right, so a reading's unit stays put as it changes, over 16 knobs, its Step, Octave, Strength and Detune, a row of rise and fall times and curves, and two rows of vibrato knobs, Rate, Depth, Offset and Delay over Swell, Wave, Width and Drift, all labelled in capitals.
  - The panel reads as a silkscreen print over its color: the labels, the title, "Huggins Industries", the smiley, the sections' outlines and the output strips print in one color at full strength, the HI logo keeps its black and orange, a border of the print as thick as the outlines runs round each display, its four corners rounded, so a channel's display and its section share one outline, and a thin one round each knob strip. The knobs, jacks and screws are the plugin's own, shaded like real parts, the knobs and input jacks in the print's color and the output jacks and screws in the panel's.
  - Every knob sits in a light strip, dimly its channel's color where it's unlit, lit in its channel's color from its zero, the middle or the left end, to its setting, and in its CV color on to where CV through the MOD jacks moves it. The strip glows by Rack's Light bloom setting.
  - The channel lights v2.2.0 had are gone: each channel's readout shows what it outputs, and nothing while the channel isn't playing.
  - Each channel's offset knob is now its Step knob, and its slew knob and the Rise and Fall shape knobs are now its rise and fall Time and Curve knobs.
- **Global strip**: The Tuning, Root and Scale boxes along the panel's top show the tuning, root and scale playing, and a click on one opens its menu, which has left the module menu. The Tuning box shows an EDO or a non-octave tuning with its step size, such as "Bohlen-Pierce (146.30¢)", and a just or historical tuning by its name alone, since its steps vary. The Scale box shows a named scale by its name alone, and a custom scale that is a MOS by its label from "MOS scales", such as "MOS 7 · gen 18\31 · 5L 2s · 3|3 Dorian". Each pick undoes in one step, as from the menu. Tuning, Root and Scale are each as wide as the longest value they show, Preset takes the rest of the strip, and a dim line divides each two.
- **A jack for each channel**: IN 1–8 run down the panel's left edge with POLY IN at their foot, and OUT 1–8 down its right, on a strip in the panel's print color, with POLY OUT at theirs. POLY IN and POLY OUT are the old IN and OUT.
  - A cable in IN n plays channel n in place of POLY IN's voice n, a poly cable its first voice, and OUT n carries channel n on its own, at 0 V while channel n isn't playing.
  - A bypassed PolyQuanta passes each IN to its OUT, as it passes POLY IN to POLY OUT.
  - MOD 1–8 and MOD ALL run beside the inputs, and CHANGE 1–8 and CHANGES beside the outputs, on a strip of the print color. The MOD jacks give **MOD inputs**, and the CHANGE jacks give **Change gates**.
- **Knobs for each channel's settings**: Each channel's Octave, Strength, Detune and vibrato Rate, Depth and Delay knobs set what its offset knob's menu set, and those items have left the menu. A Rate of 0 Hz turns the vibrato off, in place of "Vibrato On", and a new module's vibrato starts there. While a channel's Rate is at 0, set by its knob or brought there by CV, the rings of its other vibrato knobs go dark, so it's clear its vibrato is off. The Rate knob runs from 0.1 Hz to 1 kHz on a log taper, so the usual vibrato rates sit in its first half and audio rates above them, for effects that buzz and growl. Each of these knobs' menus, and the Step and the rise and fall knobs', has "Apply to", which gives that knob's value alone to all, the odd or the even channels, or any one channel, in one undo step.
- **Rise and fall**: Each channel's rise and fall Time and Curve knobs replace its slew knob and the Rise and Fall shape knobs, so each channel glides up and down at its own times and curves. Constant time and Every note are now set for the rise and the fall apart, each in its Time knob's menu under "Slew options", so a glide up can run through every note while a glide down steps through only the scale's, and each Time knob reads its time in "ms" or "ms/oct" by its own direction's Constant time, so a rise can take a set time while a fall follows per octave. A Curve knob's ring goes dark while its Time is at 0, since a glide that takes no time has no curve.
- **Step over one period**: Each channel's Step knob now spans one period of the tuning either way, 12 steps in 12-EDO and 13 in Bohlen-Pierce, where it reached 10 octaves, and the Octave knob moves whole periods. Turning it clicks from step to step, so the knob points at the step it reads and plays.
- **Patches from v2.2.0**: With channels 9–16's knobs and the global and randomize controls gone, and each channel's 16 knobs now together, a patch saved with v2.2.0 loads its knobs on other knobs: its slew and offset knobs and its controls after them land on channels 1–4's knobs, and channels 5–8's start at their defaults. Its cables move to other jacks: its IN cable plugs into IN 1, so it plays only channel 1, a cable in its TRIG input into IN 2, and its OUT cable into CHANGE 1, so it carries channel 1's gates rather than its notes. Its channels' quantize strength, detune, vibrato, octave shift, input scale, slew on or off, Constant time and Every note are gone, and every other menu setting loads as saved, so such a patch needs its knobs set and its cables plugged again.
- **Panel screws**: Every panel places its screws by its width, each over a hole of the rack's rail, so PolyQuanta's four sit 1 HP in from its sides.
- **Channel names**: Each channel's display shows its name, CHANNEL 1 to CHANNEL 8, and a click on the name takes a typed name of up to 16 characters, which the patch saves. The channel's IN, OUT, MOD and CHANGE jacks carry its name in their tooltips, such as "BASS V/oct input", so hovering a jack, or the jack at a cable's other end, shows which voice the cable carries, and so does every knob of its block, such as "CHANNEL 1 step" or "BASS step", in its tooltip and in Rack's MIDI-Map. POLY IN's and POLY OUT's tooltips read "POLY V/oct input" and "POLY V/oct output". A rename undoes in one step, and a name left empty goes back to its default.
- **Copy a channel**: "Apply all settings to" has moved from a channel's offset knob menu to the menu a right click anywhere on its display opens, as "Copy settings to", beside Cut, Copy, Paste and Select all. It copies every knob of the channel's block, where it used to copy only its offset and slew knobs, and both its colors, and leaves the channel's name.
- **Initialize**: Rack's Initialize now returns PolyQuanta to a new module's state, its menu settings, the channels' names and colors, the tuning, root and scale, the display colors, and the panel's theme, which goes back to Default, included, where it used to reset only the knobs and each channel's input scale. Undo brings everything back. Each channel's display menu also has its own "Initialize", which does the same for that channel alone, its name included.
- **MOS scales**: The Scale menu's "MOS scales" replaces "MOS presets (current EDO)" in EDO and non-octave tunings, offering the tuning's real MOS scales of 4 to 24 notes, from the generators nearest ten just intervals such as the fifth and the major third, so 31-EDO offers meantone and 22-EDO magic and porcupine. They run by size, then generator, then mode, such as "MOS 7", "gen 7\12 · 5L 2s" and "3|3  LsLLLsL", each generator showing its size in cents and the interval it's nearest, and 5L 2s's modes their church names. Every mode is offered, brightest first, with its first note on the root, so Dorian with Root on D plays D Dorian, and the mode playing is ticked. A tuning with no MOS scales, such as 5-EDO, doesn't show the item.
- **Scale menu**: The Scale menu shows the scale playing by its name alone, where it added the MOS it found in it, such as "Dorian, MOS 7/gen 5", and a custom scale that is a MOS by its label from "MOS scales". Inside the menu, each row that opens a list of scales shows the one playing in that list: the named scales' row its name, "MOS scales" its label, the row of its size the rest of the label, such as "gen 18\31 · 5L 2s · 3|3 Dorian", and the row of its generator a tick.
- **Tuning names**: The Tuning menu shows a non-octave tuning with its step size, as it shows an EDO, such as "Bohlen-Pierce (146.30¢)", and the Fibonacci tunings are renamed "Fibonacci 5-tone" and "Fibonacci 8-tone", so their step sizes don't follow a second set of parentheses.
- **Maqām names**: 24-, 53- and 72-EDO's Maqām Kurd, Ajam, Nahawand, Hijaz and Hijazkar also name the Western scale each matches, such as "Maqām: Kurd (Phrygian)" and "Maqām: Hijazkar (Double Harmonic Major)".
- **Rack's Randomize**: Rack's own Randomize (Ctrl+R) also picks a random tuning from the Tuning box's 54, then a random root and named scale of it, and Undo puts them back with the knobs, in one step.
- **Offsets across tuning changes**: When a tuning change changes the period, each channel's offset keeps its share of the period, so +7 steps in 12-EDO become +8 in Bohlen-Pierce, where it used to keep its pitch and become +5. The Step knob stays where it is, and the step it plays follows the new tuning.
- **Output limit**: Each channel's output is limited to ±10 V only at the output, after its detune and vibrato, so a channel whose octave shift brings it back from past 10 V plays its real note, where it used to play 10 V shifted by the octave, since the Range stage held its input at 10 V before the shift.
- **Nearest by default**: New PolyQuanta modules round to Nearest, where they used Directional Snap, and so do Initialize and the factory presets. A saved patch keeps its rounding. The Round and Channel switch fade time menus no longer mark their defaults, as no other menu does.

### Deprecated

### Removed

- **Global settings**: The Global slew knob, with its Slew add and its attenuverter mode, the Global offset knob, with its global offset and Range offset modes, their mode switches, and the main menu's Quantize strength have gone, so each channel plays only its own settings. A patch saved with them set plays without them.
- **Range and soft clip**: The Output section's Range (Vpp) and Range mode, which clipped or scaled the signal to a set Vpp, and its soft clip have gone: every output stops at ±10 V, since a soft clip only pulls the notes near the limit off their pitch.
- **Batch resets**: "Set all slews to 0", "Batch: Slew processing", "Set all offsets to 0" and "Reset all oct shifts", or "Reset all period shifts" in a non-octave tuning, have gone with the global knobs whose menus held them. Each channel's knob menus set its own, and "Apply to" and the channel display's "Copy settings to" give a channel's settings to others.
- **Input scale**: Each channel's "Scale (attenuverter)" has gone from its offset knob's menu, so each channel plays its input as it comes, then moves it by its Step and Octave knobs. A patch saved with a channel's scale set plays its input unscaled.
- **Slew on or off**: Each channel's "Slew processing enabled" has gone: turning both its Time knobs to 0 stops a channel's glides, and a time of 0 in one direction leaves the other's glides.
- **Randomize**: PolyQuanta's randomize section is gone: its PUSH ME button, TRIG input, Time and Amount knobs, Auto and Sync switches, each knob's "Don't randomize me :(" lock and the main menu's Randomize Scope. A patch saved with them loads without them. Rack's own Randomize (Ctrl+R) gives every knob and switch a fresh value, as on Rack's own modules.

### Fixed

- **MOS detection**: A custom scale is named as a MOS only when it is a real one: a scale whose steps are all one size, such as every note, is none, as is one whose intervals come in three sizes, and a MOS whose generator shares a factor with the tuning's steps, such as 24-EDO's 5L 2s from 14 steps, is found.

### Security

---

## [2.2.0] — Expressive Voices (2026-12-09)

### Added

- **Quantize strength per channel**: Each PolyQuanta channel's offset-knob menu has its own Quantize strength, from 0 to 100%, and the main menu's Quantize strength now sets how much of each channel's strength plays, so a bass voice can stay fully quantized while a lead at 70% keeps some of its bend. A channel at 0% plays its input untouched.
- **Detune per channel**: Each channel's offset-knob menu has a Detune slider, up to 100 cents either way, which moves the channel's output between the tuning's notes after the quantizer. The channel's readout includes it.
- **Vibrato per channel**: Each channel's offset-knob menu has a Vibrato section, which adds the channel's own vibrato after the quantizer, with its rate in Hz, its depth in cents each way and a delay before it starts. Each new note starts it again from its delay, a strummed note keeps its vibrato while it waits to change, and the channel's readout includes it.
- **Slew options**: Each channel's slew-knob menu has "Constant time" and "Every note". Constant time, on by default, makes every note change take the slew knob's time however far it goes, in either signal chain, while slower movement, such as a slow LFO, passes straight through. Every note, off by default, makes a glide in Slew → Quantize step through every note of the tuning on its way, a chromatic glissando in 12-EDO, and still land on the scale's note; it's greyed in Quantize → Slew, which glides smoothly.
- **Apply to any channel**: A channel's slew settings, quantize strength, detune and vibrato each end with "Apply to", which gives them to all, the odd or the even channels, or any one channel.
- **Copy a channel**: Each channel's offset-knob menu ends with "Apply all settings to", which gives the channel's every setting and its offset and slew knob positions to another channel, or to all, the odd or the even channels, so from the next note they share, both play the same until you tweak one, such as detuning it.
- **Undo for menu settings**: Every setting changed from PolyQuanta's menus can be undone and redone with Rack's Undo and Redo, as a knob move can. Each change is one step, so an "Apply to" or "Apply all settings to" undoes in one go, a slider's whole drag undoes at once, and a Scala import undoes back to the tuning before it. Rack's Edit menu names each step after its item, such as "Undo Detune", and a menu change now shows the patch as modified, as a knob move does.

### Changed

- **Offsets in the tuning's steps**: PolyQuanta's offset knobs and the Global offset now move the input by whole steps of the playing tuning, and read in steps. In a just or historical tuning a step is one of its notes, so +4 steps from the root of Otonal 8–16 plays its 3/2. Each channel's "Scale (attenuverter)" now scales its input alone, before the offsets, so they stay whole steps. A knob keeps its pitch across a tuning change, as near as the new tuning's steps allow.
- **Glides land at the knob's time**: With Constant time on, as it is in a new module and in older patches, every glide reaches its note at the slew knob's time, where before it slowed as it went and was only about two thirds of the way there at the knob's time. With Constant time off, the slew knob sets the time an octave's move takes, so smaller moves are quicker. The slew knobs read their time in ms or s, or in ms/oct or s/oct with Constant time off.
- **A new PolyQuanta quantizes**: Every channel of a new PolyQuanta now quantizes at 100% from the start, where before each channel's quantizing started off.
- **Slew batch menu**: The Global slew knob's batch menu is now "Batch: Slew processing", named to match each channel's "Slew processing enabled", and its rows read "All on" or "Odd off".
- **Octave shift in Controls**: In each channel's offset-knob menu, the octave shift items now sit under Controls beside the Scale slider, and on the Global offset knob "Reset all oct shifts" sits beside "Set all offsets to 0".
- **Strum shows its settings**: PolyQuanta's Strum menu item shows whether strum is off, or its direction and spread, such as "Up, 100 ms", as the other menus show their values.
- **Patches from v2.1.0**: Patches saved by v2.1.0 load with some of PolyQuanta's settings changed: every channel glides with Constant time on, an offset between steps plays the step it reads, a channel with both an offset and a Scale other than 1× plays different notes, post-scale offsets are gone, a channel with its quantizing off quantizes at 100%, a Time-stretch strum plays as start delays, and Sum to mono outputs every voice.

### Removed

- **Quantize to scale**: Each channel's "Quantize to scale" item and the Global offset knob's "Batch: Quantize to scale" are gone, since a channel at 0% quantize strength plays its input.
- **Offset snap modes and the post-scale offset**: The "Offset knob snap mode" menus, with their Voltage and Cents choices, and each channel's "Offset (post-scale)" slider are gone, since every offset now plays the tuning's steps and the offset knob does what the post-scale offset did.
- **Strum's Time-stretch**: PolyQuanta's Strum menu no longer has a Behavior choice, so strum always delays each voice's start. Time-stretch lengthened each voice's glide by its delay instead.
- **Sum to mono**: PolyQuanta's Output menu no longer has "Sum to mono" or "Average when summing", so the output always carries each voice on its own channel. As a pitch, a sum or an average of voices isn't a note in the scale, and to mix voices as a modulation, a sum module such as VCV's Sum does it better.

### Fixed

- **Shape knobs curve each move**: PolyQuanta's Rise and Fall knobs now shape the slew's rising and falling moves, from fast then slow turned fully left, through an even rate in the middle, to slow then fast turned fully right. Before, they only changed how long a move took, and left of the middle they made moves far shorter than the slew knob showed.
- **Menus of a removed PolyQuanta**: If Rack's Undo takes back adding a PolyQuanta while one of its menus is still open, that menu's items now grey out and do nothing. Before, they kept reading and changing the removed module, which could crash Rack.

---

## [2.1.0] — Beyond Twelve (2026-12-07)

### Added

- **Just intonation and historical temperaments**: PolyQuanta's Tuning menu has built-in Pythagorean, 5-limit just, Otonal 8–16, Utonal 16–8 and Odd harmonics tunings, and quarter-comma meantone, Werckmeister III and Vallotti temperaments. Root moves the whole tuning, so 5-limit just with Major and Root D plays just major on D, and the 12-note ones work with the 12-EDO scales, so Pythagorean with Major plays Pythagorean major.
- **Scala scale files**: PolyQuanta's Tuning menu can import a Scala (.scl) scale file, which then plays like the built-in just tunings: Root moves it, the scale carries over, and the patch keeps the tuning, so it loads without the file. The Tuning menu shows the file's description, or its name when it has none. A file that can't be used shows why, and the tuning stays as it was.
- **More non-octave tunings**: Bohlen-Pierce, Golden Ratio, and 5- and 8-tone Fibonacci tunings join the Carlos tunings.
- **More scales and chords**: Every EDO's Scale menu has a Chords & Scales submenu, with at least its chromatic scale. 12-EDO gains many more scales and a set of chords, and 7-, 24-, 31-, 53- and 72-EDO gain scales of their own, such as maqāms in 24- and 53-EDO.
- **Intel Macs**: The release now includes a package for Intel Macs, alongside Apple Silicon Macs, Linux and Windows.

### Changed

- **One Tuning menu**: PolyQuanta's "Tuning system", "EDO" and "TET presets (non-octave)" menus are now one Tuning menu, before Root and Scale, with EDO, Non-octave, Just intonation and Historical temperaments submenus. Its header names the tuning playing, such as "12-EDO (100.00¢)" or "Bohlen-Pierce". Tunings that repeat at an interval other than the octave are now called non-octave rather than TET, which musicians also use for EDOs.
- **One scale, always playing**: The "Use custom scale" toggle is gone, so the Scale menu's presets and its Degrees ticks edit the one scale that plays, in every tuning. Before, outside 12- and 24-EDO, ticked degrees played only while the toggle was on. The Scale menu names the scale whenever its notes match a preset, instead of "Custom".
- **Scales follow tuning changes**: Changing the tuning, between EDO, non-octave, just and historical tunings, now carries the root and the scale over, so the scale keeps its shape in the new tuning, and a scale of every note stays every note. Before, the scale was kept only between EDOs with "Use custom scale" and "Remember custom scale" both on, and a non-octave tuning played every step. "Remember custom scale" is gone, since the scale always carries over.
- **Scales always keep a note**: PolyQuanta's scale can no longer be left empty. "Clear All Notes" is now "Clear to Root" and leaves only the root, and the Scale menu greys out anything that would leave no notes, with the reason.
- **MOS presets in every EDO**: The Scale menu's MOS presets now cover every EDO from 5 to 120, where only 36 of them had any before, and the non-octave tunings, grouped by generator, with the best 7-note scale marked ★.
- **Corrected Carlos tunings**: Carlos Alpha, Beta and Gamma now use the step sizes that best fit their pure fifths and thirds, as published, instead of exactly 9, 11 and 20 steps per pure fifth, so Alpha's notes are about 2 cents lower five octaves up.
- **PolyQuanta uses less CPU**: PolyQuanta's CPU use no longer grows with the size of the tuning or the gaps in the scale. With 16 channels at 48 kHz, every quantizer setting now takes under 2% of one CPU core, also in 120-EDO with a sparse scale.
- **PolyQuanta's menus stay open**: Clicking a setting in PolyQuanta's right-click menus, or in its knobs' menus, now applies it and keeps the menu open, so the tuning, root, scale and other settings can be changed one after another. Submenus that pick one setting, such as Round, Tuning, Root and Scale, show the current choice next to their name, and Scale adds its MOS when it is one, so the menu's status lines are gone. The EDO choices show their step size, such as "12 (100.00¢)". Ticks, choices and greyed-out items, which say why, update as you click. Rack's own items, such as Initialize, still close the menu.
- **Note names in the Root and Degrees menus**: Every Root and Degrees row names its note's nearest 12-EDO note, with its offset in cents, in every tuning, such as "14 (G)" in 24-EDO or "2 (D -15.38¢)" in 13-EDO. Degrees rows count from 0, as Root rows do, so a row's number is its steps above the root.
- **Cents to two decimals**: Every value in cents in PolyQuanta's menus now has two decimals, as the panel's per-channel cents readings do.
- **Knobs read like Rack's own**: PolyQuanta's knobs show their values as Rack's own knobs do: the tooltip and the menu's first line read like "Global offset: 0.25 V", and the field holds only the number. Times show milliseconds below 1 second and seconds above, and the rise and fall shapes show their value from -1 to 1 instead of "Log 36%" or "Exp 50%". The Global slew and Global offset mode switches, and the Auto and Sync switches, list their two choices with a tick in their menus.
- **Knobs take plain numbers**: A number typed into a PolyQuanta knob is read in the unit its menu line shows, such as volts, semitones or cents on an offset knob, or milliseconds or seconds on a slew or Randomize time knob, and math such as "1/3" works. As on Rack's own knobs, a unit typed after the number, such as "5 ms", is no longer read. Before, the slew and Randomize time fields read a plain number as seconds.
- **Wider panel**: PolyQuanta's panel is 14 HP, up from 12 HP, with its controls rearranged.
- **Patches from earlier versions**: Patches saved by earlier versions load with some of PolyQuanta's settings changed: in 12- and 24-EDO the scale loads as every note, in other EDOs the ticked degrees play even if "Use custom scale" was off, a non-octave tuning loads as Carlos Alpha, and every channel's octave shift loads at 0.

### Removed

- **Export layout SVG**: The "Export layout SVG (user folder)" menu item is gone from releases. It wrote the panel's layout for drawing panel art, a tool for developing the plugin.
- **Select 12-EDO scale**: The submenu that placed a 12-EDO scale, such as Major, on the matching notes of 24-, 36-EDO and the other multiples of 12 is gone, and so are 24-EDO's Chromatic Blues and Quarter-tone Whole-tone presets. "Select aligned 12-EDO notes" still ticks the notes that line up with 12-EDO.

### Fixed

- **The nearest scale note with Slew → Quantize**: With Slew → Quantize, the default signal chain, notes now change halfway between two scale notes, plus the stickiness, instead of only once the input passes the next note. Sequencer notes no longer come out one scale note behind, and in scales with uneven gaps, such as harmonic minor, notes no longer fall to the scale note below.
- **Directional Snap holds a steady note**: With Slew → Quantize and the default Directional Snap mode, a steady input slightly off a scale note now settles on that note instead of the one below it.
- **Directional Snap follows slow movements**: A slowly rising or falling input, such as a slow LFO, now rounds steadily in its direction of travel instead of flickering between two notes, also when the input changes in small steps.
- **Stickiness with Quantize → Slew**: With Quantize → Slew, stickiness now holds a note at every scale boundary, also between scale notes more than one step apart, and in non-octave tunings it is the number of cents set. With Directional Snap, slow inputs now move through the scale instead of staying on one note.
- **Up, Down and Directional Snap with Quantize → Slew**: With Quantize → Slew, the Up, Down and Directional Snap round modes now move to the next scale note in any tuning, also where the scale skips notes, as they already did with Slew → Quantize. Before, they nudged by a fixed 12-EDO amount, so in other tunings they could stay put or skip a note, in C major Up held F for an input just above F instead of playing G, and at the edge of the range they could play a note off the scale.
- **Inputs halfway between two scale notes**: An input exactly halfway between two scale notes, such as A# into C major, now picks between them by one rule in every octave and tuning, instead of A in some octaves and B in others.
- **Large jumps land at once**: A large jump in the input now lands on its new note straight away instead of stepping through the notes in between, which in large EDOs sounded like a short glide.
- **Stickiness limit in the Stickiness menu**: The Stickiness menu now shows the real stickiness limit: 20¢, or less above 24-EDO, such as 15.48¢ in 31-EDO. Before, the status line showed 40% of a step, such as 40¢ in 12-EDO.
- **MOS detection finds every mode**: The Scale menu now shows MOS for every mode of a MOS scale, such as both major and natural minor, and in tunings with more than 24 steps.
- **Slew knobs at 0 don't glide**: With every slew knob at 0, notes now change at once instead of gliding for a fraction of a millisecond, which with Quantize → Slew passed through notes off the scale. A slew knob at 0 now reads 0 ms.
- **Glides land on their note**: Glides now end exactly on their target. Long glides no longer stop short, by more than a semitone for a 10-second glide to a high note, and with Slew → Quantize a held note's glide now reaches the note, so lowering the quantize strength or changing the rounding or scale no longer pulls a held note off pitch.
- **Turning slew on keeps the note**: Turning a channel's slew back on, or changing the number of channels, now continues from the note that is playing, and a patch with slew turned up starts on its notes when it loads. Before, the output jumped to an old voltage, often 0 V, and glided from there.
- **Changing the scale while playing**: Changing PolyQuanta's tuning, root or scale from its menus while it plays no longer risks crashing Rack or playing a wrong note for a moment.
- **Period shift in non-octave tunings**: Each channel's octave shift now moves it by whole periods of the tuning, so in Bohlen-Pierce +1 moves it a tritave higher, and outside octave tunings it reads "Period shift", with choices such as "+1 period". Before, it moved 1 V in every tuning, so in a non-octave tuning the channel landed on another note of the scale.
- **Range offset plays scale notes**: The Global offset knob's Range offset now moves the range window before the quantizer, so every note it plays is on the scale. Before, it was added after the quantizer and moved the output off the scale by its voltage, so 0.05 V on E4 in C major played E4 plus 60 cents instead of F.
- **Offset knobs in Semitones in non-octave tunings**: An offset knob set to Semitones now shows and takes its value in the playing tuning's steps, which is what the knob snaps to. Before, in a non-octave tuning its field counted the steps of the last EDO picked.
- **Knob fields without a number**: Entering text that isn't a number into a knob's field now leaves the knob unchanged, as Rack's own knobs do. Before, an offset knob was set to 0, and a channel slew's time was divided by 1000 when the text held an "m".
- **Module browser preview**: PolyQuanta's preview in Rack's module browser now shows the Randomize time and amount knobs and the Auto and Sync switches, so it looks like the module on the panel.
- **Strum keeps its timing**: Strum's start delays now play at the spread set, evenly spaced, instead of much faster than set and bunched at the start. A voice waiting for its strum now holds its note instead of drifting and re-triggering, which with Directional Snap made notes come late or keep changing.
- **Randomizing keeps time**: Randomizing on the clock or on a timer now keeps time however long Rack runs. Before, its timing drifted within minutes of loading a patch, and after about 8 minutes, or 4 at 96 kHz, multiplied clock pulses stopped.

---

## [v2.0.2] — 2025-09-16 ([diff][v2.0.2-diff])
### Added
- **Per-channel slew enable/disable toggles**: Each channel's slew knob context menu now includes "Slew processing enabled" toggle to bypass slew processing for that channel, even when Global slew add > 0 ms.
- **Batch slew enable/disable actions**: Global Slew knob context menu includes "Batch: Slew enable/disable" submenu with ALL/EVEN/ODD ON/OFF actions for quick channel group management.
- **`scripts/win_msys_build.cmd`**: batch script for building the project on Windows using MSYS2/MINGW64.
- **`scripts/win_msys_core_tests.cmd`**: batch script for running the core unit tests on Windows using MSYS2/MINGW64.
- **Per-channel pre-range scale/offset transforms**: Each channel's **Offset** knob context menu now includes **"Scale (attenuverter)"** (-10.00…10.00×, default 1.00×) and **"Offset (post-scale)"** (−10…+10 V, default 0.00 V) sliders. These multiply then offset the per-channel signal **before** the global **Range** (Clip/Scale + global range offset) stage and **before** quantization, letting you define octave windows per channel (bass/pads/melody) while keeping the global Range as the sole limiter. Settings persist in patch JSON; existing patches are unchanged by default. Supports double-click to reset.
- **EDO/TET multiples workflow**: New **"Select 12-EDO scale"** submenu (visible when EDO is a multiple of 12). Quickly seed a custom scale from standard 12-EDO sets, **without** removing the degree picker—so you can add extra notes immediately.
- **Root & scale persistence across EDO changes**: When **Use custom scale** is enabled, switching EDO now preserves intent:

  * **Root follows pitch** (maps to the nearest degree in the new EDO).
  * **Custom degree mask resamples** to the new grid (e.g., 24→36→48…), retaining selections.
- **Added EDO quick picks**: 27 & 29 EDOs have dedicated quick pick options.

### Changed
- **Refactor: rename "quantize" → "snap" for Offset knob modes & improve UI labels**: Offset knob context menu now uses **"Offset knob snap mode"** wording (previously "Quantize knob") to avoid confusion with the module's quantizer. Options have clearer labels: **"Voltages (±10 V)"**, **"Semitones (EDO/TET accurate)"**, **"Cents (1/1200 V)"**. Internal symbols updated for consistency; behavior and patch compatibility are unchanged.
- **Quantize strength: slider UI**: Replaced the discrete submenu (0/25/50/75/100) with a single **percent slider (0–100 %)** bound to the normalized `quantStrength` (0–1). Matches other context-menu sliders in width/behavior, supports double-click to reset (100 %), and preserves patch compatibility/JSON keys.
- **Degree menu (large EDOs)**: Split menus (halves/thirds) are rebuilt to avoid late-binding captures; all labels are generated with the same logic as the unsplit view for consistent names.
- **Degree labeling**: For multiples of 12, degrees aligned to 12-EDO show exact pitch-class names; near-matches show an approximate label with cents, e.g. `≈A# +3¢`.

### Fixed
- **Clocked randomization: multiplication stuck at 1×**: Fixed a bug where ×2/×3… modes behaved like 1× because ratio changes were keyed to the raw index, repeatedly resetting the schedule on knob jitter. Scheduling now compares actual `(divide, multiply)` values and anchors to the measured clock edge, generating interior pulses at `period/mul` as expected. Division behavior unchanged; no patch compatibility impact.
- **Custom scale, root-relative correctness**: Selecting **degree 1** with a non-C root now yields the **root note** (e.g., F#) instead of C. Fix removes an extra add/subtract of root in the quantizer's EDO snap path.
- **EDO 24→36 mask loss**: Changing from one 12-multiple to another no longer clears the custom scale; selections persist via mask resampling.
- **Degree split submenu crash (>36 EDO)**: Eliminated a dangling-capture bug that could segfault when opening split degree submenus.
- **Degree labels wrong in split menus**: Labels now compute against the current root/EDO at open time, so names stay correct at 48/60/72/… EDO.

### Removed
- **Sync glides across channels** feature: eliminated cross-channel glide synchronization to simplify DSP and reduce complexity. Each channel now handles glides independently (as if sync was always disabled).
- **Glide normalization** feature: removed glide normalization enable toggle, mode selection (Volts-linear, Cent-linear, Step-safe), related DSP branches, JSON serialization, and UI menu entries. Module now uses equal-time glide behavior for all cases (preserves existing default behavior).
- **"Custom scales follow root" toggle**: Custom scales now **always** follow the selected root (the previous toggle caused inconsistent behavior and surprising note choices).

### Deprecated
- _None._

### Security
- _None._

### Docs
- **README.md**: updated PolyQuanta section to reflect changes in feature set and planned features. Added PolyFlux to planned modules.
- **PolyQuanta.cpp**: added comprehensive architectural documentation including detailed file header with @doxygen tags, complete feature overview covering all 8 major subsystems (DSP architecture, quantization, dual-mode controls, polyphony management, strum timing, randomization engine, slew processing, UI/UX design), signal flow diagrams, implementation index with line references, and extensive inline documentation throughout all major code sections. Documentation now serves as both user manual and developer architectural guide.


## [v2.0.1] — 2025-09-09 ([diff][v2.0.1-diff])
### Added
- Headless core tests for quantizer stability:
  - `PeakHold_NoChatter`
  - `DirSnap_NoSkip_AfterFlip`
  - `DirSnap_VeryLowFreq_PeakHold`
- Directional Snap internal state for robust direction detection (`lastFs[]`, `lastDir[]`).

### Changed
- Direction hysteresis for Directional Snap widened to `Hd = max(0.75·Hs, 0.02 steps)`.
- Directional target selection (Directional Snap only) now uses `nextAllowedStep(latched, ±1)` instead of nearest-to-`fs`.  
  *No UI/param changes; Nearest/Up/Down paths unchanged; negligible CPU impact.*

### Fixed
- **Scale leakage eliminated**: root-relative mask enforcement (honors `customFollowsRoot`) prevents chromatic notes when a scale is active.
- **Boundary flicker removed** under slow LFO: center-anchored Schmitt hysteresis around the latched step stabilizes edges.
- Directional Snap crest chatter substantially reduced; a rare <~0.1 Hz “peak jump” may still appear (tracked in a follow-up issue).

### Removed
- **Custom scale follow-root toggle removed**: custom scales now always track the selected root; option and related state have been cleaned up for consistency.

### Deprecated
- _None._

### Security
- _None._

### Docs
- Inline comments clarify the **candidate → target → latch** flow and mask semantics in `PolyQuanta.cpp` / `PolyQuantaCore.cpp`.
- Refresh **README.md**: new nested Contents and expanded **Modules → PolyQuanta** section (highlights, typical uses). Also clarifies quick-start, Windsurf/VS Code tasks, and terminal equivalents.
- Update **CONTRIBUTING.md**: streamlined **Windows/MSYS2** setup, `RACK_DIR`/PATH env notes, “Build & Install” mapping to `make` targets, and troubleshooting. Adds editor setup: **clangd** config (`settings.json`), `compile_commands.json` generation, and recommended extensions.
- Housekeeping: revise **tasks.json** (problemMatcher fix and terminal compatibility), recommend extensions in **.vscode/extensions.json**, and tidy **.gitignore** / **.gitattributes** for build artifacts and binary assets.


## [v2.0.0] — 2025-09-08
### Added
- Glide normalization master enable with modes: Volts-linear, Cent-linear (1 V/oct), Step-safe (EDO/TET period).
- Signal chain position switch (Pre quantize → Slew vs Post Slew → Quantize) for pitch stability during long glides.
- Headless core unit tests (glide normalization ratios, quantizer boundaries, mask parity, rounding & hysteresis).

### Changed
- Core refactor scaffolding: extracted `PanelExport`, `ScaleDefs`, `EdoTetPresets`, and `PolyQuantaCore` into dedicated core/ files for separation of UI and DSP concerns.

### Fixed
- Generic EDO custom mask handling (byte-per-step parity now accurate and matches API).
- (If applicable) Clock multiplier/divider scheduling robustness (edge timing stabilization) — include precise note when commit present.

### Removed
- Legacy standalone pitch-safe toggle in favor of unified normalization enable + mode submenu.
- Offset module (was just a test module)

### Deprecated
- Legacy implicit semitone glide key (`pitchSafe`) retained only for JSON backward compatibility (no longer written).

### Security
- _None._

### Docs
- Introduced this CHANGELOG following Keep a Changelog format. 

[Unreleased]: https://github.com/HugginsIndustries/FUNmodules/compare/v2.2.0...HEAD
[2.2.0]: https://github.com/HugginsIndustries/FUNmodules/compare/v2.1.0...v2.2.0
[2.1.0]: https://github.com/HugginsIndustries/FUNmodules/compare/v2.0.2...v2.1.0
[v2.0.2]:     https://github.com/HugginsIndustries/FUNmodules/releases/tag/v2.0.2
[v2.0.2-diff]:https://github.com/HugginsIndustries/FUNmodules/compare/v2.0.1...v2.0.2
[v2.0.1]:     https://github.com/HugginsIndustries/FUNmodules/releases/tag/v2.0.1
[v2.0.1-diff]:https://github.com/HugginsIndustries/FUNmodules/compare/v2.0.0...v2.0.1
[v2.0.0]:     https://github.com/HugginsIndustries/FUNmodules/releases/tag/v2.0.0