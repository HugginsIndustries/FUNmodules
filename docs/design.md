# FUNmodules Design

The product's lasting design decisions: what it does and why. How the code does it is in `docs/architecture.md`, and when each decision was made is in `docs/history.md`. Entries follow the developer's writing rules: each has a bold name and a status, and the developer's decisions are marked as theirs.

## Quantizer

- **Stickiness.** Both signal chains share one latch: it holds the latched note until the input passes the midpoint to the next allowed note by more than the stickiness, then goes straight to the allowed note nearest the input, so a held note stays steady and a jump lands at once. (decided, the developer's)
- **Directional Snap.** Directional plays the latched note's allowed neighbour while the input is past the latched note and moving that way, and the latched note otherwise. The direction comes from a short memory of the input's movement, not one sample's change, so a slow or stepped input changes note once. (decided, the developer's)
- **Directional and wobble.** A wobble across a note boundary flips Directional's output at any stickiness, since it follows the input's direction; Nearest, Up and Down hold through a wobble smaller than the stickiness. (decided, the developer's)

## Slew

- **Zero slew.** A slew knob at 0 adds no glide time, so with every slew knob at 0 notes change at once, in both signal chains. Strum's time-stretch still adds its delay as glide time. (decided)

## Strum

- **Strum on note changes.** Strum delays a channel only when its input changes note, never while its output catches up with a moving input, so vibrato or a slow LFO on a strummed chord keeps playing. (decided, the developer's)

## Scales

- **MOS detection.** The status line shows any mode of a MOS scale of 2 to 24 notes, with its note count and generator, in any EDO or TET. Of a generator and its inverse it shows the one that stacks up from the root over most of the scale, and the smaller one when they tie, so in 12-EDO Ionian shows generator 7 and Aeolian generator 5. (decided)
- **The picked preset names the scale.** When two presets hold the same notes, as 53-EDO's Pythagorean Major and Maqām: Ajam do, the status line and the Scale menu's checkmark name the one last picked. (decided)
- **Scales keep a note.** A scale always has at least one note, since logically a scale with no notes would leave a quantized channel nothing to play. "Clear to Root" leaves only the root, and the Degrees menu's last ticked note, and Invert Selection while every note is ticked, are disabled with their reason. A mask with no notes plays every step, so stickiness and the round modes work. When a tuning change leaves the scale with the wrong number of notes, the Degrees menu shows every note ticked, which is what plays, and editing starts from there. (decided, the developer's)
- **Aligned notes follow the root.** "Select aligned 12-EDO notes" picks the steps that line up with 12-EDO counted from the root, as every preset follows the root: with 24-EDO and root 1 it selects the odd steps. (decided)

## Tunings

- **The root rotates unequal tunings.** On a tuning with uneven intervals the root rotates the tuning's notes, as scales follow the root in EDO and TET. Transposing by cents is the pre-quantize offset's job. (decided)
- **Patches hold their tunings.** A patch saves an imported tuning's notes and period, never a file path, so it loads anywhere; EDO, TET and MOS tunings are saved as their settings and rebuilt on load. (decided)
- **Descending Scala files are rejected.** A `.scl` file whose notes descend is rejected with a message, not sorted. (decided)
- **Failed imports keep the current tuning.** A file that fails to load is rejected with its reason, and the current tuning stays. (decided)
- **Imported tunings show their description.** MOS detection doesn't run on an imported tuning; the status area shows the file's description instead. (decided)
- **Tuning controls lock while imported.** While an imported tuning is active, the EDO and TET controls are greyed out, so a change can't discard the import. (decided)

## Patches

- **Old patches.** Until FUNmodules is in the VCV Library, patches saved by earlier versions aren't kept working, and no code exists only to load them. From its first Library release on, patches saved by any release load as saved. (decided, the developer's)
