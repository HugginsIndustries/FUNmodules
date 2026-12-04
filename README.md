# HugginsIndustries FUNmodules for VCV Rack

Experimental (but musical!) modules for VCV Rack 2. Have **FUN** 🙂

## Contents

* [Modules](#modules)

  * [PolyQuanta](#polyquanta)
  * [Planned modules](#planned-modules)
* [Changelog](#changelog)
* [Requirements](#requirements)
* [Quick start (Windows / MSYS2)](#quick-start-windows--msys2)
* [Quick start (Linux)](#quick-start-linux)
* [Build & run with Windsurf/VS Code](#build--run-with-windsurfvs-code)
* [Build from the terminal](#build-from-the-terminal)
* [Unit tests](#unit-tests)
* [Developer tips](#developer-tips)
* [Project layout](#project-layout)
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
* **Quantizer**: EDO/TET support (many built-in tunings/scales) and custom scale masks (root-relative). cents output displayed per channel. Toggle quantize mode per channel (with batch actions for ALL/EVEN/ODD). Fully adjustable global quantize strength with menu slider.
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

**WIP features**

* Add more scales for EDO/TET
  
  * Add more built-in scales for non-12 EDOs
  * Add more TET tunings
* Randomization: min/max range and amount per parameter or globally
* Signal chain control per channel (with batch settings)
* Mix inputs to multiple outputs (randomization?)
* CV input to multiple parameters (polyphonic?)
* Quantizer:

  * Glissando mode (scale based & chromatic tuning options)
  * Vibrato mode (with Hz and cents range settings)
  * Per-channel quantize strength
  * Scale morph: crossfade between two scale masks over time / CV.
  * Chord mode (with inversion and octave settings)
* Probability settings per channel/parameter (menus and/or CV inputs)

---

### Planned modules

* **PolyQuantaXL** – A larger take on PolyQuanta with more features, an expanded UI, and additional CV I/O for deeper modulation.
* **PolyFlux** – multichannel motion & chance. Sequencers, clock generators, LFOs, and more.

## Changelog

See **[CHANGELOG.md](CHANGELOG.md)** for release history and upcoming changes.

## Requirements

* **VCV Rack 2 SDK** (unzip somewhere simple)
* **Git** (any recent version is fine)

**Windows:** MSYS2 with the **MINGW64** toolchain. **Linux:** `gcc`/`g++`, `make`, `jq`, `zip`, `unzip`, `zstd` (tested on Arch-based distros; other distros may need equivalent packages).

## Quick start (Windows / MSYS2)

1. **Install deps** (in an MSYS2 MinGW 64-bit shell):

   ```bash
   pacman -S --needed base-devel make zip unzip jq mingw-w64-x86_64-toolchain
   ```

2. **Clone the repo**:

   ```bash
   git clone https://github.com/HugginsIndustries/FUNmodules.git
   cd FUNmodules
   ```

3. **Point builds at the Rack SDK** (for this shell session):

   ```bash
   export RACK_DIR=/c/dev/Rack-SDK
   export RACK_SDK=/c/dev/Rack-SDK
   ```

4. **Build & install to your Rack user folder**:

   ```bash
   make -j"$(nproc)"
   make install RACK_USER_DIR="/c/Users/<YOURNAME>/AppData/Local/Rack2"
   ```

5. Launch Rack and enjoy 🎛️

## Quick start (Linux)

*Linux build has only been tested on Arch-based distros (e.g. Arch, CachyOS).*

1. **Install deps** (Arch / pacman):

   ```bash
   sudo pacman -S --needed base-devel jq zip unzip zstd git
   ```

2. **Download & extract the Rack SDK** (use [vcvrack.com/downloads](https://vcvrack.com/downloads) for the current version):

   ```bash
   mkdir -p ~/dev
   cd ~/dev
   curl -L -o rack-sdk.zip "https://vcvrack.com/downloads/Rack-SDK-2.6.6-lin-x64.zip"
   unzip rack-sdk.zip
   # Adjust path below if your SDK extracted elsewhere
   ```

3. **Clone the repo**:

   ```bash
   git clone https://github.com/HugginsIndustries/FUNmodules.git
   cd FUNmodules
   ```

4. **Point builds at the Rack SDK** by copying `.env.example` to `.env` (the `Makefile` reads it automatically):

   ```bash
   cp .env.example .env
   # then edit .env: set RACK_DIR and RACK_SDK to your SDK's absolute path, e.g.
   # RACK_DIR=/home/YOURNAME/dev/Rack-SDK   (no ~ and no quotes: Make doesn't expand them)
   ```

   `.env` overrides any `RACK_DIR` already in your environment; `make RACK_DIR=...` still overrides `.env`.

5. **Build & install**:

   ```bash
   make -j"$(nproc)"
   make install RACK_USER_DIR="$HOME/.local/share/Rack2"
   ```

6. Launch Rack and enjoy 🎛️

## Build & run with Windsurf/VS Code

This repo ships **tasks** that work even in “assistant” mode (no direct Task API), and also give you a nice **Ctrl + Shift + B** workflow.

* **Default (Ctrl + Shift + B):** `Clean → Build & Install`
* **Other tasks:** `Build`, `Install`, `Clean`, `Quick`, `Build (core tests)`

> The tasks run in an integrated shell and inherit the environment. Set `RACK_DIR`/`RACK_SDK` once per session if not already set (see Quick start). On Windows, use an MSYS2 shell.

## Build from the terminal

If you prefer the command line (or you’re in a CI/assistant context), use the commands below:

**Windows (MSYS2 MinGW 64-bit shell):**

```bash
export RACK_DIR=/c/dev/Rack-SDK
export RACK_SDK=/c/dev/Rack-SDK
make -j"$(nproc)"
make install RACK_USER_DIR="/c/Users/<YOURNAME>/AppData/Local/Rack2"
make clean   # optional
```

**Linux:**

```bash
export RACK_DIR=/home/YOURNAME/dev/Rack-SDK   # use absolute path (no ~)
export RACK_SDK=/home/YOURNAME/dev/Rack-SDK
make -j"$(nproc)"
make install RACK_USER_DIR="$HOME/.local/share/Rack2"
make clean   # optional
```

## Unit tests

Core DSP tests can be built and executed headlessly, even without the Rack SDK present:

* **Windsurf/VS Code:** run the task **"Build (core tests)"**
* **Terminal:**

  ```bash
  # Build + run via the standalone tests Makefile
  make core_tests

  # Direct access to the tests Makefile (same binary, optional)
  make -C tests run
  ```

You should see `All core tests passed.` on success.

## Developer tips

* **IntelliSense / clangd:** the repo can generate `compile_commands.json`

  ```bash
  # Clean rebuild under Bear; writes compile_commands.json with all current build flags.
  # Needs `bear` installed. The file is machine-specific and git-ignored.
  make compiledb
  ```

  Open the folder in Windsurf/VS Code with the **clangd** and **Makefile Tools** extensions for accurate navigation, go-to-def, etc.

* **Recommended extensions:**
  `llvm-vs-code-extensions.vscode-clangd`, `eamodio.gitlens`, `mikestead.dotenv`, `github.vscode-pull-request-github`, `github.vscode-github-actions`, `vadimcn.vscode-lldb`, `Gruntfuggly.todo-tree` (see `.vscode/extensions.json`).

## Project layout

```text
src/
  core/                // DSP, scales, tests support
    ui/                // module panels & widgets
  PolyQuanta.cpp       // module implementation
tests/                 // unit-test harness (build via task or 'make core_tests')
Makefile               // standard Rack plugin build
```

## License

See **[LICENSE](LICENSE)**.
