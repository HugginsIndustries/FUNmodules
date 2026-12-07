# FUNmodules Testing Checklist

The release pass: automated checks, a short smoke test, checks for this release's changes, and the release flow. Its rules are in the tracker skill, and `pwsh ~/.claude/skills/tracker/scripts/reset-checklist.ps1` resets it before a new pass.

## Test Run Metadata

- Test date/time:
- Tester:
- Release version:
- Environment (OS + device(s) + browser(s)):

---

## Automated Checks

An agent runs these and ticks them.

- [ ] `make quick` builds the plugin against the official Rack SDK.
- [ ] `make core_tests` passes.
- [ ] `make -C tests/harness golden-check` passes.
- [ ] `make -C tests/harness module-check` passes.
- [ ] `build.yml`'s latest run on main passes: the core tests and the Linux, Windows, and macOS packages.
- [ ] `pwsh ~/.claude/skills/tracker/scripts/check-milestones.ps1` passes.
- [ ] `pwsh ~/.claude/skills/tracker/scripts/check-docs.ps1` passes.
- [ ] Docs review: the current-state docs match current behavior.
- [ ] Docs review: the changelog section being released and the release notes entry follow their style rules.
- [ ] Docs review: this checklist matches current features and workflows.

## Smoke

- [ ] In VCV Rack, PolyQuanta quantizes a polyphonic sequence to the chosen tuning, root, and scale.
- [ ] A patch saved with PolyQuanta reopens with its settings.

## Release Specific

> Checks for this release's changes. They are cleared when the next release starts. A check that should run every release becomes an automated test.

### Agent checks

An agent verifies these from the repo, its docs, or the release workflow's runs during the pass, and ticks them.

- [ ] The export item is shown only for a version with a `-dev` suffix, and the release version has none.

### Manual checks

These need a person, real devices, or a VM.

- [ ] A sequencer through PolyQuanta at default settings plays the notes it's sent, in Quantize → Slew and in Slew → Quantize.
- [ ] Stickiness holds a note steady while the input wavers near a scale boundary.
- [ ] The 17-EDO and 24-EDO Scale menus list only their own scales.
- [ ] With a root other than C, the Degrees menu names the notes that sound.
- [ ] With every slew knob at 0 notes change at once, and with slew turned up glides land on the target note.
- [ ] In Quantize → Slew with Up or Down, notes move to the next scale note across whole-tone gaps.
- [ ] Picking a built-in just-intonation or historical tuning plays its notes, Root moves it, and picking an EDO afterwards keeps the scale.
- [ ] Importing a Scala file plays its notes, and a malformed file shows why it failed.
- [ ] The module browser's preview of PolyQuanta shows every knob and switch.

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
