# FUNmodules Testing Checklist

The release pass: automated checks, a short smoke test, checks for this release's changes, and the release flow. Its rules are in the tracker skill, and `pwsh ~/.claude/skills/tracker/scripts/reset-checklist.ps1` resets it before a new pass.

## Test Run Metadata

- Test date/time: 2026-12-09 15:05:03
- Tester: Christian Huggins
- Release version: v2.2.0
- Environment (OS + device(s) + browser(s)): CachyOS desktop with VCV Rack Pro 2.6.6, PolyQuanta v2.2.0-dev.9

---

## Automated Checks

An agent runs these and ticks them.

- [x] `make quick` builds the plugin against the official Rack SDK.
- [x] `make core_tests` passes.
- [x] `make -C tests/harness golden-check` passes.
- [x] `make -C tests/harness module-check` passes.
- [x] `build.yml`'s latest run on main passes: the core tests and the Linux, Windows, Intel Mac and Apple Silicon Mac packages.
- [x] `pwsh ~/.claude/skills/tracker/scripts/check-milestones.ps1 -BaseRef v2.2.0 -Release` passes.
- [x] `pwsh ~/.claude/skills/tracker/scripts/check-docs.ps1` passes.
- [x] Docs review: the current-state docs match current behavior.
- [x] Docs review: the changelog section being released and the release notes entry follow their style rules.
- [x] Docs review: this checklist matches current features and workflows.

## Smoke

- [x] In VCV Rack, PolyQuanta quantizes a polyphonic sequence to the chosen tuning, root, and scale.
- [x] A patch saved with PolyQuanta reopens with its settings.

## Release Specific

> Checks for this release's changes. They are cleared when the next release starts. A check that should run every release becomes an automated test.

### Agent checks

An agent verifies these from the repo, its docs, or the release workflow's runs during the pass, and ticks them.

### Manual checks

These need a person, real devices, or a VM.

- [ ] In VCV Rack, switching from 12-EDO to Bohlen-Pierce turns an offset of +7 st to +8 st, and Undo brings back 12-EDO with +7 st.
- [ ] In VCV Rack, a Blank drops in at 1 HP, resizes from either edge, and follows the plugin's default theme along with PolyQuanta.
- [ ] In VCV Rack, Blanks beside PolyQuanta read as one panel with it, with no line or seam between them at any zoom and the screws placed for the whole set, and two PolyQuantas side by side keep the line between them.
- [ ] In VCV Rack, with the room dimmed, PolyQuanta's displays and knob rings stay lit, each channel's in its colors.
- [ ] In VCV Rack, PolyQuanta's new panel shows its title, the global strip's preset, tuning, root and scale boxes, each channel's block with its knobs, rings and labels, its readout in Hertz, and IN 1–8, MOD 1–8, CHANGE 1–8 and OUT 1–8 with their poly jacks.
- [ ] In VCV Rack, 31-EDO's Scale ▸ MOS scales ▸ MOS 7 offers meantone's 5L 2s with its seven modes.
- [ ] In VCV Rack, a 12-EDO PolyQuanta at A4 = 415 Hz playing A reads 415.00 Hz.
- [ ] In the Windows VM, "Import theme file…" opens the system's file dialog, imports a theme file, and "Color ▸" lists it.

## Release Flow

- [x] The dev build from main, installed over the earlier build, shows its dev version in PolyQuanta's right-click menu.

When finishing the release, an agent ticks these:

- [x] The final version is set.
- [x] The changelog is cut, with fresh empty headings under `[Unreleased]`.
- [x] The changelog's footer compare links are updated.
- [x] The release notes entry is complete, with its Verification section.

After the merge:

- `build.yml` passes on the merge commit, building the Linux, Windows, Intel Mac and Apple Silicon Mac packages.

After publishing:

- `build.yml`'s run on the release's tag passes and attaches the Linux, Windows, Intel Mac and Apple Silicon Mac `.vcvplugin` packages to the release.
- The Linux package, installed over the dev build, shows the release's version in PolyQuanta's right-click menu.

## Sign-Off

- Overall result:
  - [x] PASS
  - [ ] FAIL
- [x] All failures and skipped checks documented.
- [x] Ready to publish.
