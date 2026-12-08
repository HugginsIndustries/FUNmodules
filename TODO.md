# FUNmodules To Do

Small work that isn't a bug and is too small to be a milestone, and continuing work such as tuning, art, and audio, one line each, by area. Its rules are in the tracker skill.

## CI

- Move the Windows build off MSYS2's deprecated MINGW64 when VCV does: when Rack's Windows build and the `windows.defconfig` of VCV's plugin toolchain (https://github.com/VCVRack/rack-plugin-toolchain) switch from msvcrt to the Universal CRT, move to UCRT64 with that Rack SDK; if MSYS2 removes MINGW64's toolchain first, build the Windows package with that toolchain on a Linux runner instead. CLANG64 doesn't fit, since it uses libc++ and Rack's API is built with libstdc++. A UCRT64 move changes `build.yml`'s `build-windows` job (`msystem`, `suppress-deprecation-warnings` and the comment above it, and `mingw-w64-x86_64-toolchain`), the MINGW64 shell and packages in `docs/dev-setup.md`'s Windows and Editors sections, `MSYSTEM` and the `mingw64\bin` path in `scripts/win_msys_build.cmd` and `scripts/win_msys_core_tests.cmd`, `MSYSTEM` in `.vscode/tasks.json`, and `MSYSTEM` and the MINGW64 terminal profile in `.vscode/settings.json`.

## Scales and tunings

- Add more built-in scales for EDOs other than 12, in `src/core/ScaleDefs.cpp`.
- Add more non-octave tunings, each defined as a published source gives it, in `src/core/TuningPresets.cpp`, as **Built-in tunings follow their sources** in `docs/design.md` says.
