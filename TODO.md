# FUNmodules To Do

Work that isn't a bug and needs no milestone, one line each: ongoing work, such as tuning, art, and audio, then small one-off work, each by topic. Its rules are in the tracker skill.

## Ongoing

### Presets and defaults

- Tune the shipped presets by ear in VCV Rack, adding or dropping presets as the developer decides: sessions never read Rack's user folder, so the developer copies each tuned preset into the scratch folder or gives its values, and the session carries it into the table in `tests/harness/shipped_presets.cpp`, remakes `presets/PolyQuanta/` with `make -C tests/harness presets`, and checks that they load and play with `module-check` (**Presets of its own** in `docs/design.md`).

### Scales and tunings

- Add at least a few named scales for every EDO among the Tuning menu's quick picks, in `src/core/ScaleDefs.cpp`, so the SCALE box's arrows and Rack's Randomize have scales to pick in each.
- Add more non-octave tunings, each defined as a published source gives it, in `src/core/TuningPresets.cpp`, as **Built-in tunings follow their sources** in `docs/design.md` says.

### Component art

- Replace the switch's and the button's SVGs in `res/components/`, kept as they are until then, with parts made by `helpers/components/make_parts.py`'s method, as `helpers/components/README.md` gives it, the first parts it replaces (**Switches and buttons** in `docs/design.md`).

## One-off

### CI

- Move the Windows build off MSYS2's deprecated MINGW64 when VCV does: when Rack's Windows build and the `windows.defconfig` of VCV's plugin toolchain (https://github.com/VCVRack/rack-plugin-toolchain) switch from msvcrt to the Universal CRT, move to UCRT64 with that Rack SDK; if MSYS2 removes MINGW64's toolchain first, build the Windows package with that toolchain on a Linux runner instead. CLANG64 doesn't fit, since it uses libc++ and Rack's API is built with libstdc++. A UCRT64 move changes `build.yml`'s `build-windows` job (`msystem`, `suppress-deprecation-warnings` and the comment above it, and `mingw-w64-x86_64-toolchain`), the MINGW64 shell and packages in `docs/dev-setup.md`'s Windows and Editors sections, `MSYSTEM` and the `mingw64\bin` path in `scripts/win_msys_build.cmd` and `scripts/win_msys_core_tests.cmd`, `MSYSTEM` in `.vscode/tasks.json`, and `MSYSTEM` and the MINGW64 terminal profile in `.vscode/settings.json`.

### Modules

- Give Blank options later, such as showing the HI logo and the smiley, as PolyQuanta's panel does along its foot (**Maker's marks**): their art is in `res/logo.svg` and `res/smiley.svg`, and the old name badge's, the logo as drawn and the smiley in #EF7F22, in `/home/christian/dev/FUNmodules/artifacts/scratch/new-panel-layout/art/PolyQuantaBadge.svg`, drawn by `make_badge.py` there.

### Scales and tunings

- Check the Tuning menu's EDO descriptions in `src/core/TuningPresets.cpp` against published sources: 29-EDO's "Superpyth temperament; wide fifths." and 34-EDO's "Superpyth double; enhanced precision." have fifths of 703.45¢ and 705.88¢, while Wikipedia's superpythagorean example is 22-EDO's 709.09¢ (https://en.wikipedia.org/wiki/22_equal_temperament).

### Engine

- Make `hi::dsp::clamp` in `src/core/PolyQuantaCore.hpp` cheaper: under the plugin's flags it compiles to calls to `fminf` and `fmaxf`, about 2 ns each, and `QuantaEngine::process` calls it on every channel's pass for the output limit, about 30 ns a sample with its 8 channels (inferred from the per-channel strength limit's cost in `docs/performance.md`). An inline `std::min` and `std::max` gives the same value for any number but NaN; check the goldens and run the benchmark alternately against main.
- Inline the latch's per-sample helpers: under the plugin's `-fPIC`, `QuantLatch::trackDirection` and `updateLatch` in `src/core/QuantLatch.cpp` have external linkage, so `processPre` and `processPost` call them on every channel's pass rather than inlining them, as Post's round-mode helper cost about 13 ns as a call (`docs/performance.md`). Make them internal helpers, or try building with `-fno-semantic-interposition`; check the goldens and run the benchmark alternately against main.
