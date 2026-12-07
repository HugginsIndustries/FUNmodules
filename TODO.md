# FUNmodules To Do

Small work that isn't a bug and is too small to be a milestone, and continuing work such as tuning, art, and audio, one line each, by area. Its rules are in the tracker skill.

## Release

- Set up the release pass before v2.1.0: `RELEASE-NOTES.md`, `docs/checklists/testing-checklist.md`, and the Publishing steps in `CLAUDE.md`. The new checklist's Release Specific section gathers the Release checks of v2.1.0's milestones completed before it exists.
- Save a clean screenshot of the current panel over `res/images/PolyQuanta.png`, the README's image, before v2.1.0, since it shows an older layout.

## CI

- Raise `SDK_VER` in `.github/workflows/build.yml` from 2.6.4 to 2.6.6, the SDK the plugin builds against locally.

## Scales and tunings

- Add more built-in scales for EDOs other than 12, in `src/core/ScaleDefs.cpp`.
- Add more non-octave tunings, each defined as a published source gives it, in `src/core/TuningPresets.cpp`, as **Built-in tunings follow their sources** in `docs/design.md` says.
