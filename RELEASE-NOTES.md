<!-- markdownlint-disable MD024 -->
# Release Notes

The notes published with each release, newest first. Their format and style are in the release skill.

---

## v2.2.0 — Expressive Voices

Every voice in PolyQuanta now gets a character of its own: how tightly it sticks to the scale, how far off pitch it sits, and how it wobbles. Glides land right on time, and anything you change in the menus can be undone.

### What's New

**Each voice its own.** Every channel has its own quantize strength, detune and vibrato. Keep the bass locked to the scale while a lead at 70% keeps some of its bend, nudge one voice a few cents off for a thicker chord, and give each its own vibrato, with a rate, a depth and a delay before it starts. The main menu's Quantize strength is a master over them all, and each channel's readout shows what it really plays.

**Glides that land on time.** Constant time, on by default, makes every note change take exactly the slew knob's time, whether it's a semitone or two octaves, so sequences and generative patches glide evenly. The Rise and Fall knobs now truly curve each glide, from fast-then-slow to slow-then-fast. In Slew → Quantize, turn on Every note for a glissando through every note of the tuning, chromatic in 12-EDO, that still lands on your scale. Turn Constant time off for a classic slew, where the knob sets an octave's time and small moves are quicker.

**Offsets in your tuning's steps.** The offset knobs now count in the tuning's own steps, so in a just tuning +4 steps lands on a real note of it, like the 3/2 in Otonal 8–16. Each channel's Scale now comes before the offsets, so they stay whole steps.

**Copy a voice, then tweak it.** "Apply all settings to" copies a channel's every setting and its knobs to another channel, or to all, the odd or the even ones. Each of a channel's slew, strength, detune and vibrato settings has its own "Apply to", which reaches any single channel too.

**Undo for every menu change.** Change anything in PolyQuanta's menus and Rack's Undo takes it back, one step per change, even an "Apply to" that touched fifteen channels. The Edit menu names each step, such as "Undo Detune", and your patch shows as modified.

### Also in This Release

- A new PolyQuanta quantizes every channel from the start.
- The Strum item shows its settings, such as "Up, 100 ms".
- The octave shift items sit under Controls, beside the Scale slider.
- "Batch: Slew processing" replaces "Batch: Slew enable/disable", with rows such as "All on".
- Undoing the add of a PolyQuanta while one of its menus is open no longer risks crashing Rack.
- Gone: each channel's "Quantize to scale", since a strength of 0% plays the input untouched; the offset snap modes and the post-scale offset; strum's Time-stretch; and Sum to mono and Average when summing, which a sum module such as VCV's Sum does better.

### What's Coming

- Randomizing that stays musical: each knob gets its own range, amount and chance, driven per channel by poly triggers and CV, on a redesigned panel.
- PolyQuantaXL: a bigger PolyQuanta with a signal chain per channel, assignable CV inputs, input-to-output mixing, scale morph and chord progressions.
- PolyFlux: a 16-channel clock, LFO and random sequencer with chance on every pulse, made to drive PolyQuanta.

### Verification

Played on Linux, in VCV Rack Pro 2.6.6 on a CachyOS desktop, with test builds of each feature as it was built. Sequences quantized to the chosen tuning, root and scale, saved patches reopened with their settings, and each voice's quantize strength, detune and vibrato, "Apply to" and "Apply all settings to", Constant time and Every note, offsets in steps in an EDO and a just tuning, and Undo and Redo of menu changes all worked as described. Nothing failed and nothing was skipped.

Behind that, automated tests drive the real module through its menus, knobs, undo steps and patch saving, and check its notes and glides step by step against recorded results. The Windows and macOS packages are built from the same code, but weren't played by hand.

### Notes

- **Patches from v2.1.0**: They load with some settings changed. Every channel glides with Constant time on, so glides take the slew knob's time per note rather than slowing as they go; an offset between steps plays the step it reads; a channel with both an offset and a Scale other than 1× plays different notes; post-scale offsets are gone; a channel with quantizing off now quantizes; a Time-stretch strum plays as start delays; and Sum to mono outputs every voice. Check a patch's slews and offsets after loading it.

---

## v2.1.0 — Beyond Twelve

PolyQuanta isn't limited to equal steps anymore: load a Scala file or pick a just or historical tuning, and your root and scale follow. Underneath, it now plays the note you meant, and it barely touches your CPU.

### What's New

**Any tuning you like.** One Tuning menu now holds them all: EDOs from 1 to 120, non-octave tunings like Bohlen-Pierce, Golden Ratio and the Carlos tunings, and built-in just intonation and historical temperaments, from Pythagorean and 5-limit just to Werckmeister III and Vallotti. Root moves the whole tuning, so 5-limit just with Major and Root D plays just major on D, and the 12-note tunings play every 12-EDO scale.

**Bring your own Scala files.** Import a .scl file from the Tuning menu and it plays just like a built-in tuning. Your patch keeps the tuning itself, so it opens anywhere without the file. If a file can't be used, PolyQuanta tells you why and leaves your tuning alone.

**Your scale comes with you.** Switch tunings and the root and scale carry over, keeping their shape. There's one scale now, with no "Use custom scale" toggle: pick a preset or tick notes under Degrees, and that's what plays. The Scale menu names your scale whenever it matches a preset, and every Root and Degrees row shows its nearest 12-EDO note and how many cents off it sits. Degrees rows now count from 0, like Root, so a row's number is its steps above the root.

**The note you meant.** PolyQuanta now lands on the note you'd expect. With Slew → Quantize, sequencer notes no longer come out one note behind, and Directional Snap, the default, holds steady inputs and follows slow LFOs without flickering. Stickiness holds at every scale boundary, Up, Down and Directional Snap reach the next scale note across any gap, big jumps land at once, and glides end exactly on their note. Each channel's octave shift now moves by the tuning's own period, a tritave in Bohlen-Pierce, and the Range offset keeps every note on the scale.

**Light on CPU.** Sixteen channels at 48 kHz take under 2% of one core on a modern desktop CPU, whatever the tuning, scale or quantizer setting, even 120-EDO with a sparse scale.

**Menus that stay open.** Change the tuning, root and scale one after another without the menu closing on you. Each setting's submenu shows its current choice next to its name.

### Also in This Release

- Many more scales and chords: every EDO has a Chords & Scales menu, with new sets for 7-, 12-, 24-, 31-, 53- and 72-EDO, and the MOS presets now cover every EDO from 5 to 120 and the non-octave tunings.
- Carlos Alpha, Beta and Gamma use their published step sizes.
- A scale can't be left empty anymore: "Clear All Notes" is now "Clear to Root".
- The Stickiness menu shows the real limit for your tuning, and the Scale menu spots a MOS scale in every mode.
- Cents show two decimals throughout the menus.
- Knobs show their values like Rack's own, and a number typed into one is read in the unit it shows. Units such as "5 ms" are no longer read, and text that isn't a number leaves the knob alone.
- Strum plays at the spread you set, evenly spaced, and a voice waiting its turn holds its note.
- Randomizing on a clock or timer keeps time however long Rack runs, where multiplied clock pulses used to stop after about 8 minutes.
- Changing the tuning or scale while playing no longer risks a crash.
- A slew knob at 0 means no glide at all, and turning slew back on carries on from the note playing.
- The panel is now 14 HP, up from 12, and the module browser's preview shows every control.
- There's a package for Intel Macs now, alongside Apple Silicon Macs, Linux and Windows.
- Gone: the "Export layout SVG" developer tool, the "Select 12-EDO scale" menu in multiples of 12, and 24-EDO's Chromatic Blues and Quarter-tone Whole-tone presets. "Select aligned 12-EDO notes" is still there.

### What's Coming

- Chords, glissando and vibrato, and a quantize strength for each channel.
- Every offset moving by the tuning's own steps, plus a per-channel detune in cents.
- Rise and Fall shapes that truly curve each glide.
- Randomizing that stays musical: each knob gets its own range, amount and chance, driven per channel by poly triggers and CV, on a redesigned panel.
- PolyQuantaXL: a bigger PolyQuanta with a signal chain per channel, assignable CV inputs, input-to-output mixing and scale morph.
- PolyFlux: a 16-channel clock, LFO and random sequencer with chance on every pulse, made to drive PolyQuanta.

### Verification

Played on Linux, in VCV Rack Pro 2.6.6 on a CachyOS desktop, with a test build that has the same code as this release. Sequences quantized to the chosen tuning, root and scale in both signal chain orders, saved patches reopened with their settings, and stickiness, slew, the Up and Down modes, the note names in the Root and Degrees menus, the just and historical tunings, Scala import and the module browser's preview all worked as described. Nothing failed and nothing was skipped.

Behind that, automated tests drive the real module through its menus, knobs and patch saving, and check its notes and glides step by step against recorded results. The Windows and macOS packages are built from the same code, but weren't played by hand.

### Notes

- **Older patches**: Patches saved with v2.0.2 or earlier load with some settings changed. In 12- and 24-EDO the scale loads as every note, in other EDOs any ticked degrees now play, a non-octave tuning loads as Carlos Alpha, and every channel's octave shift resets to 0. Keep a copy of a patch before saving over it, and check its scale and tuning after loading it.
- **Shape knobs**: The Rise and Fall shape knobs still change how fast a glide goes rather than its curve, and below 0 they make glides much shorter than the slew knob says.
