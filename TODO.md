# FUNmodules To Do

Small work that isn't a bug and is too small to be a milestone, one line each, by area. Its rules are in the tracker skill.

## Release

- Set up the release pass before v2.1.0: `RELEASE-NOTES.md`, `docs/checklists/testing-checklist.md`, version handling (the version lives in `plugin.json`, while `reset-checklist.ps1` reads `.version`), and the Publishing steps in `CLAUDE.md`. The new checklist's Release Specific section gathers the Release checks of v2.1.0's milestones completed before it exists.

## CI

- Raise `SDK_VER` in `.github/workflows/build.yml` from 2.6.4 to 2.6.6, the SDK the plugin builds against locally.
