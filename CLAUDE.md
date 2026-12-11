# FUNmodules rules

Only what this project needs. The developer's standard rules, in `~/.claude/CLAUDE.md`, `~/.claude/rules/`, and the user-level skills, apply on top of this file, and this file overrides them where it says so. `AGENTS.md` is a symlink to this file, for agents other than Claude.

## Project

- FUNmodules is a VCV Rack 2 plugin, released on GitHub as `.vcvplugin` packages.
- Its one module, PolyQuanta, is an 8-channel polyphonic quantizer with slew and strum.
- The developer plays it in VCV Rack Pro 2.6.6 on Linux and builds it against the official Rack SDK of the same version.
- `template/` is a starting point for new modules, and `helpers/` holds the scale converter tool.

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
- `docs/performance.md`: PolyQuanta's current CPU use with 8 channels, with the date and machine of each measurement.
- `src/core/ui/README.md`: how the shared menu items in `MenuHelpers.*` work, their undo steps included, which `docs/architecture.md` links to.
- `tests/README.md`: what the core tests, the golden files and the module harness check, and how, which `docs/architecture.md`'s Tests section links to.
- `helpers/README.md`, `template/README.md`, and `template/TEMPLATE_OVERVIEW.md`: the scale converter and the module template.

Current-state docs to keep in sync in the same change: `README.md`, `docs/architecture.md`, `docs/dev-setup.md`, and `docs/performance.md`.

## Commands

These run without approval:

- `make quick`: the plugin build, in parallel, against the SDK that `.env` names.
- `make core_tests`: builds the headless core tests twice through `tests/Makefile`, with the compiler's defaults and at `-march=x86-64-v3` with fused multiply-adds, and runs both, without the SDK but linking the system's Jansson for the patch-saving tests. Success prints `All core tests passed.` once both pass; otherwise a line names each build that failed.
- `make -C tests/harness`, `make -C tests/harness golden`, `make -C tests/harness golden-check`, `make -C tests/harness module-check`, `make -C tests/harness presets`, and `make -C tests/harness run`: the harness that compiles the real `src/PolyQuanta.cpp` with the plugin's flags, links the SDK's `libRack`, and drives the module.
  - `golden` writes every golden to `build/harness/`, and `golden-check` records them all and fails on any difference from `tests/golden/`, as `docs/dev-setup.md` lists them.
  - `module-check` drives the module's tuning switches, its menus and knobs, its MOD inputs and knob rings, its presets and strip arrows, its period shift through `process()`, and its patch save and load, and checks the panel layout's geometry.
  - `presets` writes the shipped presets to `build/harness/presets/`.
  - `run` runs the CPU benchmark pinned to one core, which takes a few minutes.
- `make dist`, which packages the plugin into `dist/`, and `make compiledb`, which regenerates `compile_commands.json` with `bear`.
- `scripts/set-version.sh`, the version command in the Release section.
- `pwsh ~/.claude/skills/tracker/scripts/check-docs.ps1`: checks that no line of a tracked current-state doc is over 800 characters and that `docs/architecture.md` is within 50,000 characters.
- Never `make clean`: the SDK's clean also deletes `dist/`. To force a rebuild, remove `build/`.
- Always build locally against the official SDK, never in a container.

Checks for a change:

- `make quick` and `make core_tests`, for any code change.
- `make -C tests/harness golden-check`, for any change to code a golden records.
- `make -C tests/harness module-check`, for any change to patch JSON (`src/core/SettingsJson.*`), the tuning model and its switches, the menus in `src/core/ui/`, which only it covers, their undo steps included, the MOD inputs and the knob rings, the presets and the strip arrows, or the panel's layout, whose geometry only it checks.
- `make -C tests/harness presets`, after any change to a param's id or a setting's key, then a deliberate copy of its output into `presets/PolyQuanta/`, as `docs/dev-setup.md` says, so the shipped presets recall into the right params.
- The benchmark, with old and new builds run alternately, for any change that can move CPU use. The new numbers replace the old ones in `docs/performance.md`.
- `pwsh ~/.claude/skills/tracker/scripts/check-docs.ps1`, for any docs change.

## Data safety

- VCV Rack's user folder, `~/.local/share/Rack2`, holds the developer's patches, autosave, settings, and installed plugins. Never read it, write to it, or run anything against it.
- Never run `make install`. It copies the package into that folder through the SDK's `plugin.mk`, so the path never shows in the command and the real-data guard doesn't ask. Installing is the developer's step when testing a branch.

## Testing a branch

- Before the developer's test, the branch sets the next dev version, one above main's, with the version command, so each installed build shows its own version in PolyQuanta's right-click menu. The first branch tested in a release keeps the `-dev.1` that the last release's Part 3 set, since no tested build has used it. Branches tested together share one number, set on their testing branch. When branches tested apart are out at once, the advisor gives each its number.
- The developer installs the branch's build over their own and restarts VCV Rack: `make -C /home/christian/dev/FUNmodules/.claude/worktrees/<name> install`.
- After the merge, main's build is the tree that was tested. If the branch doesn't merge, the developer reinstalls main's: `make -C /home/christian/dev/FUNmodules install`.

## Code and product rules

- **Core:** `src/core` holds the module's pure logic, which `core_tests` tests without Rack. Anything `core_tests` compiles builds without the Rack SDK.
- **Compilers:** the plugin builds as C++11 with the SDK's flags (`-O3 -funsafe-math-optimizations`), while `core_tests` builds as C++17 without them, once with the compiler's defaults and once with fused multiply-adds, as CI's GCC and the Apple Silicon package compile. Core code must compile as C++11, a test comparing its output with the module's allows a small tolerance, and a value a test checks exactly must hold whether or not a product rounds before its sum.
- **Audio thread:** every module's `process()` and `QuantaEngine::process` (`src/core/QuantaEngine.cpp`) allocate nothing, take no locks, and build no strings or logs.
- **Menus:** every module's menu items are the shared `hi::ui::menu` items in `src/core/ui/MenuHelpers.hpp`, so a setting keeps the menu open and everything shown follows each change, as **Menus stay open** in `docs/design.md` says. A one-off action that closes the menu, such as importing a file, uses the shared `createClosingItem`, so a change it makes to the module is an undo step, as **Menu changes undo** says. Only an action that changes nothing in the module, such as exporting the panel layout, uses Rack's own closing item. A text field's own menu items, such as Cut and Paste in a name box, change its text through the field's own edit, which is already one undo step, so they use Rack's own items.

## Worktrees

- A new worktree has no `.env`, so copy the main checkout's before building: `cp /home/christian/dev/FUNmodules/.env <worktree>/.env`.
- The `.txt` files in `tests/golden/` are generated by `make -C tests/harness golden`, and any other file there is hand-written source that the goldens are recorded from. After resolving a conflict in a generated file, or in the code or source it records, regenerate the goldens, and check that each changed line comes from one side's change. Merge a conflict in a hand-written file like code.
- A conflict in `.version` or `plugin.json`'s version keeps the higher dev number: rerun the version command with it, so the two files agree.

## Release

- Version: `.version`, and `plugin.json`'s `version` without the `v`, both set with `scripts/set-version.sh v{VERSION}`, or `v{VERSION}-dev.N` for a dev build. The major version matches Rack's, 2. Then run `make quick`.
- Standard test environment: the CachyOS desktop with VCV Rack Pro 2.6.6.
- Publishing: by the release skill's flow. `build.yml` builds the Linux, Windows, Intel Mac and Apple Silicon Mac packages on every push, and its tag job attaches `FUNmodules-{VERSION}-lin-x64.vcvplugin`, `-win-x64.vcvplugin`, `-mac-x64.vcvplugin` and `-mac-arm64.vcvplugin` to the release.
- Part 2's publishing steps end with the command that installs the final version once Part 2 has merged, `make -C /home/christian/dev/FUNmodules install`, then a Rack restart, after which PolyQuanta's right-click menu shows the released version.

## For the advisor

- These areas are risky by default, so a read-only report comes before any change: the quantizer latch and the per-sample path in `QuantaEngine::process` and each module's `process()`, patch JSON (`dataToJson`, `dataFromJson` and `src/core/SettingsJson.*`), and the scale tables and mask writers.

## Overrides

- **A disabled control's reason** (`~/.claude/rules/ui-and-design.md`, "Block nonsense instead of supporting it"): Rack's menu items have no tooltips, so a greyed menu item shows its reason as its right-hand text, through the shared item's `enabledWhen`.
- **Layout modules instead of sketches** (the implement skill's New screens and the mockup-create skill): a new module, or a module's panel redesign, starts as a layout module: the module registered with its params, ports, lights, widgets and menus in place on a plain panel, doing nothing, which the developer installs and tries in Rack. Options to compare are a menu choice on it. Once it's approved, the module's feature milestones fill it in and its panel art is drawn over it last. A new module's layout module is its release's first milestone, so it never ships as a dummy.
