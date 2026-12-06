# FUNmodules Design

The product's lasting design decisions: what it does and why. How the code does it is in `docs/architecture.md`, and when each decision was made is in `docs/history.md`. Entries follow the developer's writing rules: each has a bold name and states the decision as it stands now.

## Quantizer

- **Stickiness.** Both signal chains share one latch: it holds the latched note until the input passes the midpoint to the next allowed note by more than the stickiness, then goes straight to the allowed note nearest the input, so a held note stays steady and a jump lands at once.
- **Stickiness limit.** The stickiness at each boundary between two scale notes is at most 20 cents, or 40% of the narrowest interval between neighbouring notes of the tuning from one to the other, whichever is smaller, so at the most stickiness every note can still be reached from either side, with room for the input's rounding. In an equal tuning that is 20 cents or 40% of a step everywhere. The Stickiness menu's header shows the smallest of those limits, to a tenth of a cent, such as "5¢ (max 15.4¢)" in 31-EDO.
- **Directional Snap.** Directional plays the latched note's allowed neighbour while the input is past the latched note and moving that way, and the latched note otherwise. The direction comes from a short memory of the input's movement, not one sample's change, so a slow or stepped input changes note once.
- **Up and Down.** Up and Down play the latched note's allowed neighbour above or below it while the input is past the latched note, in both signal chains and across any gap in the scale.
- **Halfway inputs.** An input exactly halfway between two scale notes, as near as its voltage gets, is played by a rule rather than by how its voltage rounds, so a tuned input there, such as A# into C major, plays the same way in every octave and tuning. A seed or a jump onto it takes the upper note, except below 0 V between notes an odd number of the tuning's notes apart, where it takes the lower one, as rounding half steps away from 0 V did; a latch already on either note holds it, as stickiness would.
- **Directional and wobble.** A wobble across a note boundary flips Directional's output at any stickiness, since it follows the input's direction; Nearest, Up and Down hold through a wobble smaller than the stickiness.

## Slew

- **Zero slew.** A slew knob at 0 adds no glide time, so with every slew knob at 0 notes change at once, in both signal chains. Strum's time-stretch still adds its delay as glide time.

## Strum

- **Strum on note changes.** Strum delays a channel only when its input changes note, never while its output catches up with a moving input, so vibrato or a slow LFO on a strummed chord keeps playing.

## Scales

- **MOS detection.** The Scale menu's header shows any mode of a MOS scale of 2 to 24 notes, with its note count and generator, in any EDO or TET. Of a generator and its inverse it shows the one that stacks up from the root over most of the scale, and the smaller one when they tie, so in 12-EDO Ionian shows generator 7 and Aeolian generator 5.
- **The picked preset names the scale.** When two presets hold the same notes, as 53-EDO's Pythagorean Major and Maqām: Ajam do, the Scale menu's header and checkmark name the one last picked.
- **Scales keep a note.** A scale always has at least one note, since logically a scale with no notes would leave a quantized channel nothing to play. "Clear to Root" leaves only the root, and the Degrees menu's last ticked note, and Invert Selection while every note is ticked, are disabled with their reason. A mask with no notes plays every step, so stickiness and the round modes work. When the scale has the wrong number of notes, the Degrees menu shows every note ticked, which is what plays, and editing starts from there.
- **Aligned notes follow the root.** "Select aligned 12-EDO notes" picks the steps that line up with 12-EDO counted from the root, as every preset follows the root: with 24-EDO and root 1 it selects the odd steps.

## Tunings

- **Root moves unequal tunings.** In an imported tuning, whose steps may be uneven, Root moves the whole tuning so its first note lands on the root, so a just major scale with Root D is just major on D, and the Root menu lists the 12 note names at their 12-EDO pitches. In EDO and TET, Root moves the scale by steps instead. Transposing by cents is the pre-quantize offset's job.
- **1 V/oct from middle C.** Every output follows Rack's 1 V/oct standard with 0 V at middle C, in every tuning, so any oscillator plays the notes in tune; nothing else is tied to 0 V.
- **Scales keep their shape across tunings.** Switching tuning carries the root and the scale over by each note's position in the period, so its shape stretches to fit the new period; between tunings with the same period, notes land near their old pitches. A scale that plays every note plays every note of the new tuning.
- **Patches hold their tunings.** A patch saves an imported tuning's notes and period, never a file path, so it loads anywhere; EDO, TET and MOS tunings are saved as their settings and rebuilt on load.
- **Descending Scala files are rejected.** A `.scl` file whose notes descend is rejected with a message, not sorted. A note below 1/1, such as negative cents, descends from the implicit 1/1. A note within 0.01¢ of the one before it is the same note, so it's dropped rather than rejected, and one within 0.01¢ of the period is the next period's 1/1.
- **Failed imports keep the current tuning.** A file that fails to load is rejected with its reason, and the current tuning stays.
- **Imported tunings show their description.** MOS detection doesn't run on an imported tuning; the Scale menu's header shows the file's description instead.
- **Tuning controls lock while imported.** While an imported tuning is active, the EDO and TET controls are greyed out, so a change can't discard the import.

## Patches

- **Old patches.** Until FUNmodules is in the VCV Library, patches saved by earlier versions aren't kept working, and no code exists only to load them. From its first Library release on, patches saved by any release load as saved.

## Menus

- **Menus stay open.** A click on one of a module's own settings in its menus applies it and keeps the menu open, so several settings, such as the EDO, scale and root, can be changed without reopening it. A submenu's parent item that picks one value shows it, such as "Round  Nearest", and the Scale item shows the scale's name with its MOS, so the menu needs no status line. Everything the open menu shows follows each change: ticks, those values, and greyed items with their reasons. A one-off action of the module's that does something outside it, such as exporting the panel layout, closes the menu, and so do Rack's own items in the same menus, such as Initialize, Randomize and Bypass, and a knob's Initialize.

## Open questions

- **Root in historical temperaments.** A historical temperament, such as Werckmeister III or quarter-comma meantone, is tuned to the keyboard, with its pure and tempered intervals at fixed notes. Either Root moves the whole tuning, as it does an imported tuning, so the temperament's character follows the key, or Root picks the key within the fixed temperament, as on a keyboard tuned that way, so each key keeps its historical colour.
