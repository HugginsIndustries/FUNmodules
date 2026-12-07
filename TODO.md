# FUNmodules To Do

Small work that isn't a bug and is too small to be a milestone, and continuing work such as tuning, art, and audio, one line each, by area. Its rules are in the tracker skill.

## Release

- Save a clean screenshot of the current panel over `res/images/PolyQuanta.png`, the README's image, before v2.1.0, since it shows an older layout.

## CI

- Package the plugin for Intel Macs, and build the arm64 package against its own SDK: in `build.yml`'s `build-unix` matrix, the `macos-latest` entry runs on arm64, so it takes `sdk_suffix: mac-arm64`, and a new entry on `macos-15-intel` takes `mac-x64`, with the macOS install step's `if` covering both; GitHub's runner labels are at https://docs.github.com/en/actions/reference/runners/github-hosted-runners. Today the job downloads the x64 SDK on arm64, links nothing from it, and packages only `mac-arm64`.
- Move the Windows build off MSYS2's MINGW64, which CI's Windows job warns is deprecated, to UCRT64 or CLANG64, whichever matches the C runtime Rack's own Windows build uses: `msystem` and the `mingw-w64-x86_64-*` packages in `build.yml`, and the same shell and packages in `docs/dev-setup.md`'s Windows setup, `scripts/msys2_env.sh`, `scripts/win_msys_build.cmd`, `scripts/win_msys_core_tests.cmd`, and `.vscode/settings.json` and `tasks.json`.

## Scales and tunings

- Add more built-in scales for EDOs other than 12, in `src/core/ScaleDefs.cpp`.
- Add more non-octave tunings, each defined as a published source gives it, in `src/core/TuningPresets.cpp`, as **Built-in tunings follow their sources** in `docs/design.md` says.
