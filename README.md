# HugginsIndustries FUNmodules for VCV Rack

Experimental (but musical!) modules for VCV Rack 2. Have **FUN** 🙂

## Contents

* [Modules](#modules)

  * [PolyQuanta](#polyquanta)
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

* **Polyphonic**: up to 16 channels, auto or manual channel selection (mono-to-poly/poly-to-mono options).
* **Glide/Slew**: both per-channel and global settings. enable/disable for each channel.
* **Attenuverter**: both per-channel and global settings in the offset knob context menus.
* **Quantizer**: one Tuning menu with EDOs from 1 to 120, non-octave tunings such as the Carlos scales and Bohlen-Pierce, built-in just intonation and historical temperaments, and imported Scala (.scl) scale files, plus many built-in scales and custom scale masks (root-relative). cents output displayed per channel. Toggle quantize mode per channel (with batch actions for ALL/EVEN/ODD). Fully adjustable global quantize strength with menu slider.
* **Snap modes**: Nearest / Up / Down / **Directional** (with stable, center-anchored hysteresis).
* **Clocked randomization**: nudge settings at a set time interval (int/ext clock with div/mult) or on trigger. selectable amount globally.
* Designed to be **CPU-light** and friendly for live tweaking.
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
