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

A **16-channel polyphonic Swiss-army quantizer**. Add controllable glides, scale-locked notes, and clocked/random motion to mono or poly CV streams.

**Features**

* **Polyphonic**: up to 16 channels, matching the input or set by hand, with a short fade when the count changes.
* **Tunings**: one Tuning menu with EDOs from 1 to 120, non-octave tunings such as Bohlen-Pierce, Golden Ratio and the Carlos tunings, built-in just intonation and historical temperaments, and imported Scala (.scl) scale files, which the patch keeps.
* **Root and scale**: Root moves the scale, or the whole tuning in just, historical and Scala tunings. The Scale menu has chords and scales for every EDO, the non-octave tunings and 12-note tunings, MOS presets in EDO and non-octave tunings, and a Degrees menu to tick any notes, each named by its nearest 12-EDO note. Changing the tuning carries the root and scale over.
* **Quantizer**: Directional Snap, Nearest, Up and Down rounding, a Stickiness setting that holds a note while the input wavers near a boundary, and a quantize strength from 0 to 100%. Each channel's strength is in its offset knob's menu, with "Apply to" to give it to all, the odd or the even channels or any one channel, and is multiplied by the global strength in the main menu; a channel at 0% plays its input. The panel shows each channel's output in cents.
* **Signal chain**: Slew → Quantize glides and then quantizes, so every note stays in tune, and Quantize → Slew quantizes and then glides between the notes, like a pitch bend.
* **Glide/Slew**: a slew knob per channel and a Global slew knob that adds to them all, and Rise and Fall shape knobs that shape rising and falling moves: fast then slow, even, or slow then fast. Slew turns on or off per channel, with batch actions.
* **Slew options**: two per-channel items in each slew knob's menu, with "Apply to" for other channels.
  * **Constant time**, on by default: every move takes the slew knob's time whatever its distance, in either signal chain, and the knob reads ms or s. A sudden change of note starts a new glide, while slower movement, such as a vibrato, passes straight through. Turned off, the slew follows its input as Bogaudio's shaped slew does: the knob sets the time an octave's move takes, read in ms/oct, so smaller moves are quicker.
  * **Every note**, off by default: in Slew → Quantize, a glide steps through every note of the tuning, not only the scale's, and lands on the scale note the input quantizes to.
* **Offsets and range**: an offset knob per channel, in the tuning's own steps, so in a just or historical tuning each step is one of its notes, and in its menu an attenuverter on the input before the offset, an octave shift, which moves by the tuning's period, and a detune of up to 100 cents after the quantizer, which can be applied to all, the odd or the even channels or any one channel. A Global offset knob adds its steps to every channel's, and a Range stage clips or scales the signal to a set Vpp, with optional soft clipping.
  * When the tuning changes, each channel's offset and the Global offset keep their share of the tuning's period, so +7 steps in 12-EDO become +8 in Bohlen-Pierce, as the scale stretches across the new tuning. The Range offset stays in volts.
* **Dual-mode global knobs**: a switch turns the Global slew knob into a global attenuverter, and the Global offset knob into the Range offset, which moves the range; each knob's menu can keep both of its modes on.
* **Strum**: delays each channel's note changes by a spread in ms, upward, downward or at random: each channel holds its note for its delay, then moves.
* **Vibrato**: each channel's own vibrato after the quantizer, set in its offset knob's menu, with its rate in Hz, its depth in cents and a delay after each new note, and "Apply to" to give it to all, the odd or the even channels or any one channel; a strummed note keeps its vibrato while it waits.
* **Copy a channel**: "Apply all settings to" in a channel's offset knob menu gives all its settings and its offset and slew knobs to any one channel, or to all, the odd or the even channels, so a voice can be copied and then tweaked, such as detuned.
* **Randomize**: PUSH ME, or a trigger at TRIG while Sync is off, moves the slews, offsets and shapes within their ranges, up to the Amount knob. With Auto on it also randomizes on a timer from 1 ms to 10,000 s, or, with Sync on, at a ratio of the clock at TRIG, from ÷64 to ×64.
  * Every knob starts unticked, so randomizing changes nothing until you tick the knobs you want.
  * Each slew, offset and shape knob's menu sets whether it randomizes, its own Amount and Chance, and its range, an offset's in the tuning's steps, two octaves or periods of the tuning either way by default, and "Apply to" gives them to other channels, or "Apply to both shapes" to the other shape. PUSH ME ignores the Chance.
  * Each move bounces off its range's ends, so knobs spread evenly over the range rather than piling up at its ends.
  * The main menu's Randomize turns randomizing on or off for all, the odd or the even channels' slews or offsets, or both shapes, at once, and Rack's own Randomize gives each ticked knob a fresh value within its range and leaves every other control alone.
* **Menus that stay open**: settings apply as you click, so the tuning, root and scale can be changed one after another, and the knobs show and take their values as Rack's own do.
* **Undo for menu settings**: Rack's Undo and Redo take back or redo each change made from the menus, one step each, named after its item, such as "Undo Detune".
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
