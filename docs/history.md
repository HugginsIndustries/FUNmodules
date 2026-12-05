# FUNmodules History

What landed on main, by date, newest first: what changed and why, the decisions made, and the numbers worth keeping. Its format is in the tracker skill. The full entries of milestones completed before this history began are in `git show 2deafb7:MILESTONES-COMPLETED.md`, and converted entries mark the developer's decisions only where the record of their round named them.

## 2026-12-05

### Docs: Give branches tested together one dev version

- Branches tested together share one dev number, set on their testing branch, instead of one each (the developer's: "when multiple branches are working side-by-side and will be tested together they shouldn't take up multiple versions").

### Docs: Drop old-patch compatibility until the VCV Library release

- `CLAUDE.md` drops its override that kept every released version's patches loading, so the standard no-compatibility rule applies, and `docs/design.md`'s **Old patches** entry says compatibility starts with the first VCV Library release (the developer's: "this module set is not actually released to the VCV rack library so i'm not worried about it loading old patches correctly at this point").
- Unequal Tunings no longer loads v2.0.2 patches or adds a schema version, and its Persistence slice removes the code that exists only for older patches.

### Docs: Name the version command and when each test build gets its dev number

- `CLAUDE.md` names `scripts/set-version.sh` as the version command, and each branch the developer installs sets the next dev number before the test, with the advisor numbering branches tested at the same time.
- A conflict over the version keeps the higher dev number.

### Chore: Add the version command and set the first dev version of v2.1.0

- `scripts/set-version.sh` sets the version in `.version`, the standard's version file, and without the `v` in `plugin.json`, which Rack reads, so a test build shows which build is installed (the developer's: "I want dev versions while testing, so I can tell which build is installed").
- The version is `2.1.0-dev.1`, the first dev version of v2.1.0, and the developer's test on 2026-12-05 found it in PolyQuanta's right-click menu in VCV Rack Pro 2.6.6.

### Docs: Convert the completed milestones into a dated history and start the design doc

- `MILESTONES-COMPLETED.md` became this history, and `docs/design.md` took the product's lasting decisions: the quantizer rules from `CLAUDE.md`, and the product decisions of the active milestones, which now cite them by name.
- The root-relative mask rule left `CLAUDE.md`, since `docs/architecture.md` holds it, and `docs/architecture.md` now cites the latch's design entries instead of repeating them.

### M1a - Quantizer Latch Fixes

- PolyQuanta plays the nearest allowed note in every mode, stickiness holds notes at scale boundaries again, and 16 channels at large EDOs use far less CPU, as `docs/performance.md` records.
- The change detector compared a flag that nothing recorded, so every quantized channel reset all 16 latches on every sample and stickiness did nothing. That bug came after v2.0.2 and never shipped.
- v2.0.2's own latch played one step late in Slew → Quantize, sent a still input there under Directional to the degree below, and walked through the notes in between on a jump; the new latch fixes all three.
- Both signal chains share one latch, which switches at the midpoint to the next allowed note plus the stickiness and goes straight to the allowed note nearest the input (the developer's).
- A wobble across a note boundary flips Directional's output by design, so the no-flip criteria cover only Nearest, Up and Down (the developer's: "directional flipping with wobbling input is expected and not an issue").
- The developer's first test found Directional flickering between notes on a 0.01 Hz LFO, because it took its direction from one sample's change; it now takes its direction from a short memory of the input's movement (the developer's), held for 10 ms.
- Directional still flickers on input slower than about 1.2 cents per second, recorded in `ISSUES.md`.
- The developer's test passed on 2026-12-05, on the CachyOS desktop with VCV Rack Pro 2.6.6.
