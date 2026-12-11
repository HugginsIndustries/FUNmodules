# HugginsIndustries FUNmodules for VCV Rack

Experimental (but musical!) modules for VCV Rack 2. Have **FUN** 🙂

## Contents

* [Modules](#modules)

  * [PolyQuanta](#polyquanta-wip)
* [Changelog](#changelog)
* [Building from source](#building-from-source)
* [License](#license)

## Modules

### PolyQuanta (WIP)

<p align="center">
  <img src="res/images/PolyQuanta.png"
       alt="PolyQuanta module UI"
       width="480">
  <br>
</p>

An **8-channel polyphonic Swiss-army quantizer**. Add controllable glides and scale-locked notes to mono or poly CV streams.

**Features**

* **Panel**: 48 HP, with its title between the top screws, the global strip of Preset, Tuning, Root and Scale boxes along the top, IN 1–8 and POLY IN down the left edge with MOD 1–8 and MOD ALL beside them, OUT 1–8 and POLY OUT down the right with CHANGE 1–8 and CHANGES beside them, and a dark block for each of channels 1–8 with 16 knobs: Step, Octave, Strength and Detune, a slew row of rise and fall times and curves, and two vibrato rows, Rate, Depth, Offset and Delay over Swell, Wave, Width and Drift, all labelled in light capitals.
  * The MOD and CHANGE jacks and the knobs new to the panel, such as each block's Octave, Strength, Detune and vibrato knobs, do nothing yet.
  * Every knob sits in a ring of dots, with a light grey arc from its zero, the middle or the left end, to its setting.
  * Each block's Step knob is its channel's offset, and its rise Time knob its channel's slew time for now, setting the rise and the fall alike; the curves and the fall Time do nothing yet.
  * The Tuning, Root and Scale boxes show the tuning, root and scale playing, and a click on one opens its menu. The Preset box and the arrows do nothing yet.
  * Each block's name box, which reads CHANNEL 01 to CHANNEL 08, takes a typed name of up to 10 characters, which the patch saves and the channel's IN, OUT, MOD and CHANGE jacks and its knobs show in their tooltips, such as "BASS V/oct input" and "BASS step", as Rack's MIDI-Map does for a mapped knob. A rename is one undo step, and a box left empty goes back to its default name.
  * The module menu's Panel section's "Theme" picks the panel's background: Orange, the default, Dark, or Auto, which follows Rack's dark panel setting. The title reads black on Orange and light on Dark.
  * The Panel section's "Sample CV arcs" draws an orange sample of where CV will move each knob.
* **Polyphonic**: up to 8 channels, one for each of the panel's blocks.
  * Each channel plays its own IN, a poly cable there giving its first voice; otherwise POLY IN's matching voice, a mono cable in POLY IN playing on every channel; otherwise 0 V.
  * **Channel spreading**, in the module menu's Channels, fills each channel with neither its own IN nor a POLY IN voice from the nearest plugged IN above it, so one cable in IN 1 plays on all 8 channels, each through its own knobs, and cables in IN 1 and IN 5 play on channels 1–4 and 5–8.
  * POLY OUT carries every playing channel, and OUT 1–8 each carry their own channel, 0 V while it isn't playing.
  * Auto, the default count, plays up to the highest channel with something to play, so 4 cables in IN 1–4 play 4 channels, and with nothing plugged all 8 play. The Channels menu also sets 1 to 8 by hand.
  * A change of count fades POLY OUT out and back in, while OUT 1–8 carry their channels on untouched.
  * A bypassed PolyQuanta passes POLY IN to POLY OUT and each IN to its own OUT.
* **Tunings**: one Tuning menu, opened from the panel's Tuning box, with EDOs from 1 to 120, non-octave tunings such as Bohlen-Pierce, Golden Ratio and the Carlos tunings, built-in just intonation and historical temperaments, and imported Scala (.scl) scale files, which the patch keeps.
* **Root and scale**: set from the panel's Root and Scale boxes. Root moves the scale, or the whole tuning in just, historical and Scala tunings. The Scale menu has chords and scales for every EDO, the non-octave tunings and 12-note tunings, MOS presets in EDO and non-octave tunings, and a Degrees menu to tick any notes, each named by its nearest 12-EDO note. Changing the tuning carries the root and scale over.
* **Quantizer**: Directional Snap, Nearest, Up and Down rounding, a Stickiness setting that holds a note while the input wavers near a boundary, and a quantize strength from 0 to 100%. Each channel's strength is in its offset knob's menu, with "Apply to" to give it to all, the odd or the even channels or any one channel; a channel at 0% plays its input. The panel shows channels 1–8's outputs in cents.
* **Signal chain**: Slew → Quantize glides and then quantizes, so every note stays in tune, and Quantize → Slew quantizes and then glides between the notes, like a pitch bend.
* **Glide/Slew**: a slew time per channel, set by its block's rise Time knob for now. Slew turns on or off per channel, in its slew knob's menu, with "Apply to" for other channels. The rise and fall shapes, fast then slow, even, or slow then fast, have left the panel, and a patch saved with v2.2.0 loads its channel 9 and 10 slew knobs as them, so they stay even unless those knobs were turned.
* **Slew options**: two per-channel items in each slew knob's menu, with "Apply to" for other channels.
  * **Constant time**, on by default: every move takes the slew knob's time whatever its distance, in either signal chain, and the knob reads ms or s. A sudden change of note starts a new glide, while slower movement, such as a vibrato, passes straight through. Turned off, the slew follows its input as Bogaudio's shaped slew does: the knob sets the time an octave's move takes, read in ms/oct, so smaller moves are quicker.
  * **Every note**, off by default: in Slew → Quantize, a glide steps through every note of the tuning, not only the scale's, and lands on the scale note the input quantizes to.
* **Offsets**: an offset knob per channel, in the tuning's own steps, so in a just or historical tuning each step is one of its notes, and in its menu an attenuverter on the input before the offset, an octave shift, which moves by the tuning's period, and a detune of up to 100 cents after the quantizer, which can be applied to all, the odd or the even channels or any one channel.
  * When the tuning changes, each channel's offset keeps its share of the tuning's period, so +7 steps in 12-EDO become +8 in Bohlen-Pierce, as the scale stretches across the new tuning.
* **Output limit**: each channel's output is limited to ±10 V, after its detune and vibrato, and nothing limits a channel before that, so a channel whose octave shift brings it back from past 10 V plays its real note.
* **Strum**: delays each channel's note changes by a spread in ms, upward, downward or at random: each channel holds its note for its delay, then moves.
* **Vibrato**: each channel's own vibrato after the quantizer, set in its offset knob's menu, with its rate in Hz, its depth in cents and a delay after each new note, and "Apply to" to give it to all, the odd or the even channels or any one channel; a strummed note keeps its vibrato while it waits.
* **Copy a channel**: "Copy settings to", in the menu a right click on a channel's name box opens, gives all its settings and every knob of its block, but not its name, to any one of channels 1–8, or to all, the odd or the even ones, so a voice can be copied and then tweaked, such as detuned.
* **Randomize**: Rack's own Randomize, from the module menu or Ctrl+R, gives every knob and switch on the panel a fresh value and leaves the controls off the panel as they were. PolyQuanta has no randomizing of its own.
* **Initialize**: Rack's own Initialize, from the module menu or Ctrl+I, returns the module to a new one's state, every knob and setting, the channels' names and the tuning, root and scale included, as one undo step.
* **Menus that stay open**: settings apply as you click, so several of a menu's settings can be changed one after another, and the knobs show and take their values as Rack's own do.
* **Undo for menu settings**: Rack's Undo and Redo take back or redo each change made from the menus, one step each, named after its item, such as "Undo Detune". The Panel section's choices only change how the panel looks, so they're no step and a patch doesn't save them.
* Designed to be **CPU-light**, as [docs/performance.md](docs/performance.md) measures, and friendly for live tweaking.
* **Fun secrets hidden away** 🙂

**Typical uses**

* Quantized glides for melodic lines.
* Tight, scale-locked arpeggios from smooth LFOs or envelopes.
* Clocked “steppy” motion that still lands on musical notes.
* Poly CV processing for layered voices and chords.
* Generative ambient patches with minimal module count (my favorite).

## Changelog

See **[CHANGELOG.md](CHANGELOG.md)** for release history.

## Building from source

See **[docs/dev-setup.md](docs/dev-setup.md)** for building, testing, and installing on Linux and Windows.


## License

See **[LICENSE](LICENSE)**.
