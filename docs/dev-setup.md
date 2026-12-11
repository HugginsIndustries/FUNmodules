# FUNmodules Development Setup

## Setup

### Linux

Tested on Arch-based distros (Arch, CachyOS); other distros need the equivalent packages.

- Install the toolchain: `sudo pacman -S --needed base-devel git jq zip unzip zstd jansson`. The core tests link Jansson. Add `bear` for `make compiledb`.
- Get the official Rack SDK for your Rack version from [vcvrack.com/downloads](https://vcvrack.com/downloads), for example `Rack-SDK-2.6.6-lin-x64.zip` unzipped to `~/dev/Rack-SDK`.
- Copy `.env.example` to `.env` and set `RACK_DIR` and `RACK_SDK` to the SDK's absolute path.
  - `.env` uses Make syntax: absolute paths, no `~`, no quotes.
  - The `Makefile` includes `.env`, so its values override the shell environment, and `make RACK_DIR=...` on the command line overrides both.
  - `RACK_USER_DIR` is optional; `make install` defaults to `~/.local/share/Rack2`.
  - `.env` is git-ignored.
- Build with `make quick`, test with `make core_tests`, and install with `make install`, then restart Rack.
- `make -pn | grep '^RACK_DIR'` shows which SDK the build picks up.

### Windows (MSYS2)

- Install MSYS2, open a MINGW64 shell, and run `pacman -S --needed base-devel make zip unzip jq mingw-w64-x86_64-toolchain mingw-w64-x86_64-jansson`.
- Set the SDK's folder once, in PowerShell, then open a new shell: `setx RACK_SDK "C:\dev\Rack-SDK"`. A `.env` with `RACK_DIR`, as on Linux, takes precedence over it.
  - `RACK_USER_DIR` is optional; `make install` defaults to `%LOCALAPPDATA%/Rack2`. Set it with `setx` too to install elsewhere.
- In a MINGW64 shell, run `source scripts/msys2_env.sh` from the repo, which sets `RACK_DIR`, the SDK path the `Makefile` reads, from `.env` or else `RACK_SDK`. Then build with `make -j"$(nproc)"` and install with `make install`.
  - If neither names a folder holding the SDK's `plugin.mk`, it prints what to set and returns an error.
- `uname -s` shows `MINGW64_NT-...` in the right shell.
- The MSYS2 helpers are in `scripts/`: `msys2_env.sh`; `win_msys_build.cmd`, which builds from a Command Prompt in the repo through `msys2_env.sh`; and `win_msys_core_tests.cmd`, which runs `make core_tests` from a Command Prompt and needs no SDK.

### Editors

- VS Code, Cursor, and Windsurf get the tasks in `.vscode/tasks.json`. On Windows, the tasks and the integrated terminal run MSYS2's MINGW64 bash, with `RACK_DIR` set from `RACK_SDK`.
- `.vscode/extensions.json` suggests clangd, CodeLLDB, DotENV, GitLens, TODO Tree, GitHub Pull Requests, and GitHub Actions.
- clangd reads `compile_commands.json`, which `make compiledb` generates. It's machine-specific and git-ignored.

## Scripts and commands

- `make` or `make -j"$(nproc)" all`: builds `plugin.so` (`plugin.dll` on Windows) in the repo root.
- `make quick`: the same build, in parallel on every core.
- `make core_tests`: builds the core tests twice through `tests/Makefile`, both at once, without the Rack SDK, linking the system's Jansson for the patch JSON round trips, then runs both. `make -C tests run` does the same, building them one after the other.
  - `build/core_tests` builds with the compiler's defaults, and `build/core_tests_fma` at `-march=x86-64-v3` with every multiply-add fused, as CI's GCC and the Apple Silicon package compile them, so a result that holds only when a product rounds before its sum fails locally too. The second needs an x86-64 CPU with AVX2 and FMA.
  - Each build runs in full, then success prints `All core tests passed.` once both have passed, or a line names each build that failed.
- `make dist`: packages the plugin into `dist/` as a `.vcvplugin`.
- `make install`: packages, then copies the package into Rack's user plugins folder.
- `make clean`: removes `build/`, the plugin library, and `dist/`. To force a rebuild without losing `dist/`, remove `build/` instead.
- `make compiledb`: removes `build/` and rebuilds under `bear` to regenerate `compile_commands.json`.
- `make -C tests/harness`: builds the harness in `build/harness/`. It compiles the real `src/PolyQuanta.cpp` with the plugin's flags and links the SDK's `libRack`, so it needs `.env`. Linux x64 only.
  - `make -C tests/harness golden`: records the latch trajectory goldens from `process()` to `build/harness/latch_trajectories.txt`, the slew goldens to `build/harness/slew_goldens.txt`, the output goldens to `build/harness/output_goldens.txt`, and a new module's patch and every patch `module-check` saves to `build/harness/patch_goldens.txt`. The committed copies are in `tests/golden/`.
  - `make -C tests/harness golden-check`: records all four again and fails, naming the file, if any differs from its committed copy.
  - `make -C tests/harness module-check`: checks the real module's tuning switches, from a non-octave tuning to an EDO and into and out of unequal tunings, importing Scala files from `tests/scala/`, the Tuning, Root and Stickiness menus and the Scale menu's Degrees rows driven through their own items, the Scale menu's presets in each kind of tuning, the module menu's sections and their order, the Signal chain, Round and Strum menus, the STEP knobs' steps in each kind of tuning, a knob staying where it is across a tuning change while the step it plays follows, the DETUNE and OCTAVE knobs and each channel's rise and fall through `process()`, and OCTAVE's names following the period.
    - It checks every knob's label, number and unit in each of its modes and how it reads typed text, the OCTAVE knob's following the tuning's period, the switches' choices, and the new panel's knobs' ranges and defaults.
    - It checks the panel's layout table: no two controls, knob rings, lights, readouts, name boxes, strip boxes, arrows, dividers, labels or screws overlap, but a ring and its own knob, labels sit at least 0.6 mm from each other, from the dividers and from every section, no two frames overlap or cover a screw, everything has a size and sits within the panel and within its frame, the title is the one label on the panel's background, its capitals centred between the panel's top and the strip's, each strip box sits between a left and a right arrow, every label is in capitals, each label's box is `textWidthMM`'s width for it, the panel shows each control it should, once, each knob in its own ring, and each block's 16 knobs read in the MOD inputs' order, STEP first.
    - It checks each ring's arcs: the setting's from the middle for a knob centred on 0 and from the left end for the rest, and the CV arc only while "Sample CV arcs" is on.
    - It checks three labels' widths against a model of fontstash's rounding worked out apart from `textWidthMM`, the label below each jack against that jack, each name box's default name and size, the name boxes' length rule and handlers, and that each panel SVG is the panel's size.
    - It checks each channel's jacks' names, which follow its name in a new module, after a rename and after a load, and their descriptions, and its knobs' names, as MIDI-Map shows them, and labels, which follow it through a rename, Undo and Redo, a load, a tuning change and its Undo, and Initialize, and drives a name box's rename: one undo step however many edits it holds, an emptied box going back to its default, a name trimmed, a paste's line breaks dropped, the box following an undo and a load, and Ctrl+Z or Ctrl+Shift+Z while typing recording the rename before Rack's undo or redo. It checks the name box menu's items, its Select all selecting the box and doing nothing once the module is gone.
    - It checks the global strip: each box holds the longest value it shows for every built-in tuning, root and scale, and the boxes, built from the table as the widget builds them, show the PRESET box's prompt and the TUNING, ROOT and SCALE items' values, a new module's in the module browser, and open their menus, each pick one undo step that the box follows, a box's open menu built again after an undo, the PRESET box opening nothing, and a box's left click opening its menu while a right click goes on to the module.
    - It drives the Panel section's items, which change the widget's choices and record no undo step, and the layout export, given a stand-in export, which it never runs, and checks the theme, the background swap and the title's colour each theme shows, Auto's under Rack's dark panel setting off and on.
    - It drives each knob's menu items, every one of a block's 16 knobs having an Apply to, and each Apply to's rows, each other channel's included, which must change exactly their channels, and checks Apply to's rows come in their order.
    - It also saves patches in each kind of tuning, in runs that between them set every setting away from its default, and checks that each holds exactly the keys in `tests/harness/patch_keys.hpp`, each under its name with its setting's value, and loads into a new module, and into a module already set up for another tuning, with every setting and the table as saved.
    - It checks each menu change as one step in Rack's undo history, named after its item, which Undo and Redo load, a menu slider's drag through Rack's drag events, the open menus following the tuning an undo puts back, and a menu's items doing nothing once the engine no longer has their module.
    - It checks that Initialize leaves each saved patch's module with a new module's patch and knobs, as one undo step that puts every setting, name and knob back.
    - It checks that a patch lacking keys loads each missing setting's default, whatever the module held.
    - It checks each TIME knob's Slew options, that direction's Every note and Constant time, ticked as a new module sets them, each flipping only its channel's option in its own direction, Every note greyed with its reason in Quantize → Slew, the section's Apply to giving both of its direction's options and none of the other's, and each TIME knob's unit following its own direction's Constant time.
    - It checks DEPTH's Depth in steps and Steps stay in scale, off in a new module and right after DEPTH's Apply to: Depth in steps converting the knob to the playing tuning's average step in the same undo step, in 12-EDO and Bohlen-Pierce, Steps stay in scale greyed with its reason while it's off, each flipping only its channel's, DEPTH's reset giving 0.25 steps while Depth in steps is on and 20 cents while it's off, and DEPTH's Apply to giving both with its knob.
    - It checks that the Strum item's summary follows its settings.
    - It checks that Rack's Randomize gives every knob and switch a fresh value and leaves what `dataToJson` writes as it was.
    - It drives each channel's vibrato knobs through `process()` in both signal chains, with channels on their own vibratos or none, its delay and each of its restarts, at a new note, on raising its Rate from 0 and for a channel joining, with a strum start delay holding the note under it and a detune on the same channel, and checks that the readouts include it.
    - It drives each channel's STRENGTH knob through `process()` in both signal chains: half of the way from the input to its note at 50%, a note far from its input played exactly at 100%, the input played exactly at 0%, and the vibrato restarting on a new note at 50% and carrying on when the channel is turned to 0%.
    - It drives each row of a channel's "Copy settings to ▸", in its name box's menu, which must give the channel's every setting and every knob of its block to exactly that row's channels, leaving every name, and checks through `process()`, in both signal chains, that a copied channel plays the same as its source on every sample.
    - It drives the Channels menu: Auto, 1 to 8 and no more, each ticked as it plays and one undo step, and Channel spreading, off in a new module, one step each way and kept by a patch.
    - It checks each channel's input through `process()` with jacks patched: its own IN over POLY IN's voice, a poly cable's first voice, a mono or narrower POLY IN, channel spreading on and off, a 16-voice POLY IN and each forced count, with POLY OUT and OUT 1–8 carrying each playing channel and OUT n 0 V past the count, and Auto's width in each case.
    - It checks that a faded change of count fades only POLY OUT: OUT 1 carries a gliding channel and its vibrato exactly as a module whose count stays does, the added channel starts on its own note at the switch, and a channel the change drops reads 0 V on its OUT from the next sample.
    - It checks CHANGE 1–8 and CHANGES through `process()`: CHANGES always of 8 channels, nothing fired while the notes hold, a note change's 200 ms gate from the sample its OUT plays the note, a new note once it has fallen raising it at once and one while it's high dropping it for 1 ms and raising it for a whole length, each channel's own length, a pulled IN's CHANGE dropping with its OUT, a channel a change of count adds firing once as its OUT starts, and Initialize ending a gate, firing none and putting every length back to 200 ms.
    - It drives a channel's name box's Change gate section, which comes before Copy settings, last in the menu: its Length slider from 1 ms to 2 s on a log taper, 200 ms in a new module and shown in ms below 1 s, and its Apply to, each one undo step.
    - It checks that Rack's bypass passes POLY IN to POLY OUT and each IN to its own OUT.
  - `make -C tests/harness run`: runs the CPU benchmark pinned to core 4 and the call counter, writing `build/harness/*.out`. It takes a few minutes.
  - `make -C tests/harness clean`: removes `build/harness/`.
- `scripts/set-version.sh v2.<minor>.<patch>[-dev.<N>]`, such as `scripts/set-version.sh v2.1.0-dev.1`: sets the plugin's version, and is the only thing that writes it. Runs on Linux and in MSYS2.
  - It writes the version as given to `.version`, which `~/.claude/skills/tracker/scripts/reset-checklist.ps1` reads when a release pass resets the testing checklist, and without the `v` to `plugin.json`'s `version`, which Rack and `make dist` read. Only that line of `plugin.json` changes.
  - It accepts only major version 2, since Rack refuses to load a plugin whose major version isn't its own, and dev numbers start at 1.
- `helpers/`: the scale converter, built with its own `Makefile`; see `helpers/README.md`.
- Doc checks, from the tracker skill in `~/.claude`, outside the repo. Both only read.
  - `pwsh ~/.claude/skills/tracker/scripts/check-milestones.ps1 -BaseRef HEAD`: checks `MILESTONES.md` and `docs/history.md` against the tracker's format, and that the history only grew at the top. On a branch, `-BaseRef $(git merge-base main HEAD)`.
  - `pwsh ~/.claude/skills/tracker/scripts/check-docs.ps1`: checks that no line of a tracked current-state doc is over 800 characters, outside code blocks and tables, and that `docs/architecture.md` is within 50,000 characters. The planning and history docs are left out.
- Editor tasks: Build, Install, Clean, Build & Install, Clean → Build & Install (the default build task), Build (make quick), Core tests (make), Generate module.cpp from SVG (runs the SDK's `helper.py`), Generate → Build & Install, and two Git commit-and-push tasks.
- CI: `.github/workflows/build.yml` runs the core tests, then builds and packages the plugin on every push and pull request, and when started by hand, against the Rack SDK its `SDK_VER` names.
  - Each platform builds on a runner with its own CPU, against the SDK for that platform: `lin-x64` on `ubuntu-latest`, `win-x64` on `windows-latest`, `mac-x64` on the Intel runner `macos-26-intel`, and `mac-arm64` on `macos-latest`, which is Apple Silicon. `make dist` names the package after the compiler's target, so the runner's CPU sets its platform.
  - A build job fails if `make dist` can't package the plugin.
  - Each run keeps one artifact per platform, `dist-{platform}-FUNmodules-v{version}`, holding `dist/` with that platform's `.vcvplugin`.
  - On a `v*` tag, which creating a GitHub release pushes, a last job, `release-packages`, attaches the four `.vcvplugin` packages to that release with `gh release upload --clobber`, after the build jobs pass. It fails if the tag differs from `.version`, if no release for the tag appears within about a minute, or if it doesn't find exactly the four packages for that version. It alone can write to the repository's contents.
