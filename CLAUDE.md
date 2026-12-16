# FUNmodules rules

Only what this project needs. The developer's standard rules, in `~/.claude/CLAUDE.md`, `~/.claude/rules/`, and the user-level skills, apply on top of this file, and this file overrides them where it says so. `AGENTS.md` is a symlink to this file, for agents other than Claude. This file holds rules: what each command, check and module does is in the docs it points to.

## Project

- FUNmodules is a VCV Rack 2 plugin, released on GitHub as `.vcvplugin` packages. `README.md` lists its modules.
- The developer plays it in VCV Rack Pro 2.6.6 on Linux and builds it against the official Rack SDK of the same version.
- `template/` is the starting point for new modules, and `helpers/` holds the scale converter tool, the panel text outliner and the component SVG maker.

## Docs

Each doc has one job. Move text found in the wrong doc.

- `README.md`: what the modules do, for Rack users, with a link to the development setup.
- `MILESTONES.md`, `ISSUES.md`, and `TODO.md`: the tracker, in the tracker skill's format.
- `docs/history.md`: what landed on main, by date, newest first, in the tracker skill's format.
- `docs/design.md`: the product's lasting design decisions: what it does and why.
- `docs/architecture.md`: how the code works now. Planned technical design is in the milestone entries that build it.
- `docs/dev-setup.md`: development setup on Linux and Windows, and every make target and editor task with what it covers.
- `CHANGELOG.md`: what users notice in each release. `plugin.json`'s `changelogUrl` points at it.
- `RELEASE-NOTES.md`: the notes published with each GitHub release, newest first, in the release skill's format.
- `docs/checklists/testing-checklist.md`: the release pass's checks, in the tracker skill's format.
- `docs/performance.md`: the modules' current CPU use, with the date and machine of each measurement.
- `src/core/ui/README.md`: the files in `src/core/ui/` and how the shared UI code is used, the menu items and their undo steps included.
- `tests/README.md`: what the core tests, the golden files and the module harness check, and how.
- `helpers/README.md`, `helpers/components/README.md`, `template/README.md`, and `template/TEMPLATE_OVERVIEW.md`: the scale converter, the panel text outliner, the component SVG maker and the method its parts follow, and the module template.

Current-state docs to keep in sync in the same change: `README.md`, `docs/architecture.md`, `docs/dev-setup.md`, and `docs/performance.md`.

## Commands

These run without approval. `docs/dev-setup.md` says what each one covers.

- `make quick`, `make core_tests`, `make dist`, and `make compiledb`.
- `make -C tests/harness` and its targets: `golden`, `golden-check`, `module-check`, `presets`, `preview`, which renders the panel into a scratch folder, and `run`, the benchmark, which takes a few minutes.
- `scripts/set-version.sh`, the version command in the Release section.
- `pwsh ~/.claude/skills/tracker/scripts/check-docs.ps1`.
- Never `make clean`: the SDK's clean also deletes `dist/`. To force a rebuild, remove `build/`.
- Always build locally against the official SDK, never in a container.

Checks for a change:

- `make quick` and `make core_tests`, for any code change.
- `make -C tests/harness golden-check`, for any change to code a golden records.
- `make -C tests/harness module-check`, for any change to code it checks, as `docs/dev-setup.md` lists.
- `make -C tests/harness presets`, after any change to a param's id or a setting's key, then a deliberate copy of its output into `presets/PolyQuanta/`, as `docs/dev-setup.md` says, so the shipped presets recall into the right params.
- The benchmark, with old and new builds run alternately, for any change that can move CPU use. The new numbers replace the old ones in `docs/performance.md`.
- `check-docs.ps1`, for any docs change.

## Data safety

- VCV Rack's user folder, `~/.local/share/Rack2`, holds the developer's patches, autosave, settings, and installed plugins. Never read it, write to it, or run anything against it.
- Never run `make install`. It copies the package into that folder through the SDK's `plugin.mk`, so the path never shows in the command and the real-data guard doesn't ask. Installing is the developer's step when testing a branch.

## Testing a branch

- Before the developer's test, the branch sets the next dev version, one above main's, with the version command, so each installed build shows its own version in the modules' right-click menu. The first branch tested in a release keeps the `-dev.1` that the last release's Part 3 set, since no tested build has used it. Branches tested together share one number, set on their testing branch. When branches tested apart are out at once, the advisor gives each its number.
- The developer installs the branch's build over their own and restarts VCV Rack: `make -C /home/christian/dev/FUNmodules/.claude/worktrees/<name> install`.
- After the merge, main's build is the tree that was tested. If the branch doesn't merge, the developer reinstalls main's: `make -C /home/christian/dev/FUNmodules install`.

## Code and product rules

- **Core:** `src/core` holds the plugin's pure logic, which `core_tests` tests without Rack. Anything `core_tests` compiles builds without the Rack SDK.
- **Compilers:** the plugin builds as C++11 with the SDK's flags, and `core_tests` as C++17 without them, in the two builds `docs/dev-setup.md` describes. Core code must compile as C++11, a test comparing its output with the module's allows a small tolerance, and a value a test checks exactly must hold whether or not a product rounds before its sum.
- **Audio thread:** every module's `process()` and `QuantaEngine::process` allocate nothing, take no locks, and build no strings or logs.
- **Menus:** every module's menu items are the shared `hi::ui::menu` items, used as `src/core/ui/README.md` says, so a setting keeps the menu open and a change is an undo step (**Menus stay open** and **Menu changes undo** in `docs/design.md`). Rack's own items are only for an action that changes nothing in the module, and for a text field's own edit items, whose edit is already one undo step.
- **Tuning sources:** for a fact about tunings, microtonal ones especially, such as an EDO's intervals, a MOS scale, a temperament or a notation, read and cite the Xenharmonic Wiki, https://en.xen.wiki/. Its pages refuse the fetch tool, so read them through a web search, whose results quote them, and cite the page a result came from.

## Worktrees

- A new worktree has no `.env`, so copy the main checkout's before building: `cp /home/christian/dev/FUNmodules/.env <worktree>/.env`.
- The `.txt` files in `tests/golden/` are generated by `make -C tests/harness golden`, and any other file there is hand-written source that the goldens are recorded from. After resolving a conflict in a generated file, or in the code or source it records, regenerate the goldens, and check that each changed line comes from one side's change. Merge a conflict in a hand-written file like code.
- A conflict in `.version` or `plugin.json`'s version keeps the higher dev number: rerun the version command with it, so the two files agree.

## Release

- Version: `.version`, and `plugin.json`'s `version` without the `v`, both set with `scripts/set-version.sh v{VERSION}`, or `v{VERSION}-dev.N` for a dev build. The major version matches Rack's, 2. Then run `make quick`.
- Standard test environment: the CachyOS desktop with VCV Rack Pro 2.6.6.
- Publishing: by the release skill's flow. `build.yml` builds the Linux, Windows, Intel Mac and Apple Silicon Mac packages on every push, and its tag job attaches `FUNmodules-{VERSION}-lin-x64.vcvplugin`, `-win-x64.vcvplugin`, `-mac-x64.vcvplugin` and `-mac-arm64.vcvplugin` to the release.
- Part 2's publishing steps end with the command that installs the final version once Part 2 has merged, `make -C /home/christian/dev/FUNmodules install`, then a Rack restart, after which the modules' right-click menu shows the released version.

## For the advisor

- These areas are risky by default, so a read-only report comes before any change: the quantizer latch and the per-sample path in `QuantaEngine::process` and each module's `process()`, patch JSON (`dataToJson`, `dataFromJson` and `src/core/SettingsJson.*`), and the scale tables and mask writers.

## Overrides

- **A disabled control's reason** (`~/.claude/rules/ui-and-design.md`, "Block nonsense instead of supporting it"): Rack's menu items have no tooltips, so a greyed menu item shows its reason as its right-hand text, through the shared item's `enabledWhen`.
- **Layout modules instead of sketches** (the implement skill's New screens and the mockup-create skill): a new module, or a module's panel redesign, starts as a layout module: the module registered with its params, ports, lights, widgets and menus in place on a plain panel, doing nothing, which the developer installs and tries in Rack. Options to compare are a menu choice on it. Once it's approved, the module's feature milestones fill it in and its panel's final look comes last. A new module's layout module is its release's first milestone, so it never ships as a dummy.
