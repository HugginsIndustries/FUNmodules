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

A **16-channel polyphonic Swiss-army quantizer**. Add controllable portamento, scale-locked notes, and clocked/random motion to mono or poly CV streams.

**Features**

* **Polyphonic**: up to 16 channels, matching the input or set by hand, with a short fade when the count changes, and an option to sum every channel to mono, averaged or not.
* **Tunings**: one Tuning menu with EDOs from 1 to 120, non-octave tunings such as Bohlen-Pierce, Golden Ratio and the Carlos tunings, built-in just intonation and historical temperaments, and imported Scala (.scl) scale files, which the patch keeps.
* **Root and scale**: Root moves the scale, or the whole tuning in just, historical and Scala tunings. The Scale menu has chords and scales for every EDO, the non-octave tunings and 12-note tunings, MOS presets in EDO and non-octave tunings, and a Degrees menu to tick any notes, each named by its nearest 12-EDO note. Changing the tuning carries the root and scale over.
* **Quantizer**: Directional Snap, Nearest, Up and Down rounding, a Stickiness setting that holds a note while the input wavers near a boundary, and a quantize strength from 0 to 100%. Quantizing turns on or off per channel, with batch actions for all, odd or even channels, and the panel shows each channel's output in cents.
* **Signal chain**: Slew → Quantize glides and then quantizes, so every note stays in tune, and Quantize → Slew quantizes and then glides between the notes, like a pitch bend.
* **Glide/Slew**: a slew knob per channel and a Global slew knob that adds to them all, with Rise and Fall shape knobs. Slew turns on or off per channel, with batch actions.
* **Offsets and range**: an offset knob per channel, in volts, tuning steps or cents, and in its menu an attenuverter, an offset and an octave shift, which moves by the tuning's period. A Global offset knob moves every channel, and a Range stage clips or scales the signal to a set Vpp, with optional soft clipping.
* **Dual-mode global knobs**: a switch turns the Global slew knob into a global attenuverter, and the Global offset knob into the Range offset, which moves the range; each knob's menu can keep both of its modes on.
* **Strum**: delays each channel's note changes by a spread in ms, upward, downward or at random, as a start delay or a longer glide.
* **Randomize**: PUSH ME, or a trigger at TRIG while Sync is off, nudges the slews, offsets and shapes by the Amount knob. With Auto on it also randomizes on a timer from 1 ms to 10,000 s, or, with Sync on, at a ratio of the clock at TRIG, from ÷64 to ×64. Each knob can be kept out from its menu.
* **Menus that stay open**: settings apply as you click, so the tuning, root and scale can be changed one after another, and the knobs show and take their values as Rack's own do.
* Designed to be **CPU-light**, as [docs/performance.md](docs/performance.md) measures, and friendly for live tweaking.
* **Fun secrets hidden away** 🙂

**Typical uses**

* Quantized portamento for melodic lines.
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
