# FUNmodules Testing Checklist

The release pass: automated checks, a short smoke test, checks for this release's changes, and the release flow. Its rules are in the tracker skill, and `pwsh ~/.claude/skills/tracker/scripts/reset-checklist.ps1` resets it before a new pass.

## Test Run Metadata

- Test date/time: 2026-12-07 16:06:22
- Tester: Christian Huggins
- Release version: v2.1.0
- Environment (OS + device(s) + browser(s)): CachyOS desktop with VCV Rack Pro 2.6.6, PolyQuanta v2.1.0-dev.12

---

## Automated Checks

An agent runs these and ticks them.

- [x] `make quick` builds the plugin against the official Rack SDK.
- [x] `make core_tests` passes.
- [x] `make -C tests/harness golden-check` passes.
- [x] `make -C tests/harness module-check` passes.
- [x] `build.yml`'s latest run on main passes: the core tests and the Linux, Windows, and macOS packages.
- [x] `pwsh ~/.claude/skills/tracker/scripts/check-milestones.ps1` passes.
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

- [ ] The export item is shown only for a version with a `-dev` suffix, and the release version has none.
  - Pending: the menu shows the item only when the plugin's version contains `-dev`, which the core tests check, but the version stays v2.1.0-dev.12 until finishing the release sets v2.1.0.

### Manual checks

These need a person, real devices, or a VM.

- [x] A sequencer through PolyQuanta at default settings plays the notes it's sent, in Quantize → Slew and in Slew → Quantize.
- [x] Stickiness holds a note steady while the input wavers near a scale boundary.
- [x] The 17-EDO and 24-EDO Scale menus list only their own scales.
- [x] With a root other than C, the Degrees menu names the notes that sound.
- [x] With every slew knob at 0 notes change at once, and with slew turned up glides land on the target note.
- [x] In Quantize → Slew with Up or Down, notes move to the next scale note across whole-tone gaps.
- [x] Picking a built-in just-intonation or historical tuning plays its notes, Root moves it, and picking an EDO afterwards keeps the scale.
- [x] Importing a Scala file plays its notes, and a malformed file shows why it failed.
- [x] The module browser's preview of PolyQuanta shows every knob and switch.

## Release Flow

- [ ] The dev build from main, installed over the earlier build, shows its dev version in PolyQuanta's right-click menu.

When finishing the release, an agent ticks these:

- [ ] The final version is set.
- [ ] The changelog is cut, with fresh empty headings under `[Unreleased]`.
- [ ] The changelog's footer compare links are updated.
- [ ] The release notes entry is complete, with its Verification section.

After the merge:

- `build.yml` passes on the merge commit.

After publishing:

- The GitHub release has the Linux, Windows, and macOS `.vcvplugin` packages, and the Linux one, installed over the dev build, shows the release's version in PolyQuanta's right-click menu.

## Sign-Off

- Overall result:
  - [ ] PASS
  - [ ] FAIL
- [ ] All failures and skipped checks documented.
- [ ] Ready to publish.
