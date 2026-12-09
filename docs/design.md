# FUNmodules Design

The product's lasting design decisions: what it does and why. How the code does it is in `docs/architecture.md`, and when each decision was made is in `docs/history.md`. Entries follow the developer's writing rules: each has a bold name and states the decision as it stands now.

## Quantizer

- **Stickiness.** Every signal chain shares one latch: it holds the latched note until the input passes the midpoint to the next allowed note by more than the stickiness, then goes straight to the allowed note nearest the input, so a held note stays steady and a jump lands at once.
- **Stickiness limit.** The stickiness at each boundary between two scale notes is at most 20 cents, or 40% of the narrowest interval between neighbouring notes of the tuning from one to the other, whichever is smaller, so at the most stickiness every note can still be reached from either side, with room for the input's rounding. In an equal tuning that is 20 cents or 40% of a step everywhere. The Stickiness menu's header shows the smallest of those limits, rounded down to a hundredth of a cent so it never shows more than the quantizer applies, such as "5.00¢ (max 15.48¢)" in 31-EDO.
- **Directional Snap.** Directional plays the latched note's allowed neighbour while the input is past the latched note and moving that way, and the latched note otherwise. The direction comes from a short memory of the input's movement, not one sample's change, so a slow or stepped input changes note once.
- **Up and Down.** Up and Down play the latched note's allowed neighbour above or below it while the input is past the latched note, in every signal chain and across any gap in the scale.
- **Halfway inputs.** An input exactly halfway between two scale notes, as near as its voltage gets, is played by a rule rather than by how its voltage rounds, so a tuned input there, such as A# into C major, plays the same way in every octave and tuning. A seed or a jump onto it takes the upper note, except below 0 V between notes an odd number of the tuning's notes apart, where it takes the lower one, as rounding half steps away from 0 V did; a latch already on either note holds it, as stickiness would.
- **Directional and wobble.** A wobble across a note boundary flips Directional's output at any stickiness, since it follows the input's direction; Nearest, Up and Down hold through a wobble smaller than the stickiness.
- **Quantize strength.** Each channel's quantize strength is multiplied by the global strength, which acts as a master for every channel. The strength blends a channel's input with its note, and at 100% the channel plays its note exactly.
- **Raw voices at 0%.** Every channel goes through the quantizer, with no switch to take one out: a channel at 0% strength plays its input exactly, after its scale and offsets, the Range stage and its period shift, with its detune and vibrato added.
- **Chord mode.** Chord mode stacks a chord on the channels playing: the first plays the quantized note, and each next one the note a stack further up the scale, counted in the scale's notes as Seconds, Thirds, Fourths or Fifths, so every chord is in the scale, in any scale and tuning. An inversion moves the lowest voices up a period. The input and the Global offset set the chord's register, so it has no octave setting.
- **Chord tones.** Chord tones are held only to the output limit, not to Quantize → Slew's neighbour limit, which is for the input. The chord is part of the quantized note, so a channel's strength blends its input with its chord tone, and at 0% every voice plays its input.

## Offsets and range

- **Offsets in steps.** Each channel's offset knob and the Global offset move the input by the playing tuning's steps, before the quantizer, since volts and cents between notes mean little to a quantizer. In an unequal tuning a step is one of its notes, however wide: an input on a note moves to the note that many steps away, and one between two notes keeps its place between the two it moves to, so with every note in the scale the quantizer plays the note the offset counts to. Before the quantizer, an offset keeps its full size at every quantize strength and every voice stays in the scale. An offset keeps its pitch across a tuning change, as near as the new tuning's steps allow, counting an unequal tuning's steps by their average, the period over its number of notes.
- **Channel scale before the offsets.** Each channel's Scale scales its input alone, after the Global attenuverter and before the offsets, so every offset stays whole steps. A channel has one offset, its knob: an offset before the scale and another after it did nothing more, since (input + a) × scale + b is input × scale + (a × scale + b).
- **Detune.** Each channel's detune moves its output by cents after the quantizer, so a voice can sit between the tuning's notes; it's the only offset in cents.
- **Range in volts.** The Range stage limits or scales the input to a window set in Vpp, and the Range offset moves that window in volts, before the quantizer, so every note played is quantized within the range.
- **Period shift.** Each channel's shift moves its input by whole periods of the playing tuning, before the quantizer: octaves in an octave tuning and tritaves in Bohlen-Pierce. It reads "Octave shift" when the tuning's period is an octave, and "Period shift" in other tunings.

## Slew

- **Zero slew.** A slew knob at 0 adds no glide time, so with every slew knob at 0 notes change at once, in every signal chain.
- **Shape curves.** Each channel's slew is a real slew, a follower: every sample it moves its output toward its input by the law of Bogaudio's shaped slew, with a reference of 1 V, an octave, so the slew knob sets the time an octave's move takes. A glide from note to note over a set time, portamento, would be a feature of its own.
  - A move takes the slew's time times its distance in octaves raised to the shape's power, so an octave takes exactly the knob's time at every shape, and a smaller move less.
  - The power is 1 at a shape of 0, an even rate; 0.1 fully left, which starts fast and finishes slow; and 2 fully right, which starts slow and finishes fast, as the panel's LOG and EXP labels say. Rise sets it while the input is above the output, and Fall while it's below.
  - The slew keeps no record of where a move started, so it chases a moving input every sample, and a new note or a knob moved mid-move changes the rest of the move without a jump. How it follows a moving input depends on the shape:
    - at 0 it's a rate limit: an input slower than an octave per slew time passes exactly, and a faster one moves at that rate;
    - left of 0 the slow finish trails a moving input by a steady gap, which can change a note in Slew → Quantize: fully left at 100 ms an octave, 43¢ behind a ramp at half the slew's rate and up to 55¢ behind a 1 Hz LFO of ±1 V;
    - right of 0 a smooth input passes almost untouched, so mostly jumps are slewed: a 1 Hz LFO of ±1 V at 1 s an octave passes exactly at +0.5 and +1, where at 0 it lags 12.6 semitones. An input faster than the slew's slow start falls behind and crawls.
- **Glissando.** Quantize → Glissando is a third signal chain: the quantizer picks the note from the input, and the output steps to it one note at a time, through the scale's notes or through every note of the tuning, as Glissando notes sets. How the slew knobs time its steps is **Glissando timing**, in the open questions. A new note during a glissando starts a new one from the note playing. The option is "Every note", since "chromatic" doesn't fit 19-EDO or Bohlen-Pierce.

## Strum

- **Strum on note changes.** Strum delays a channel only when its input changes note, never while its output catches up with a moving input, so vibrato or a slow LFO on a strummed chord keeps playing.
- **Strum holds the note.** During a strum start delay a channel holds its note, and its vibrato keeps running on top, restarting when the new note is heard.
- **Strum delays the start.** Strum only delays each channel's start: the channel holds its note for its delay, then moves, with its slew if it has one. There's no time-stretch, which added the delay to the slew's time: since that time is an octave's (**Shape curves**), the added delay would shrink with the interval, while a start delay strums evenly for any interval.

## Vibrato

- **Vibrato.** Each channel has its own vibrato, which wobbles its pitch after the quantizer, at a rate in Hz and a depth in cents, how far it moves the pitch each way, starting a set delay after each note change, which also restarts its cycle from the note's own pitch. Its On, Rate, Depth and Delay are in the channel's offset-knob menu, whose "Apply to ▸" gives all four to all, the odd or the even channels, so voices can wobble apart or together. A note change is a change of the note the quantizer plays, its round mode's neighbour included, so a channel whose quantizer is off doesn't restart as its input changes. Turning a channel's vibrato on, the channel starting to play, and Initialize restart it too. Once started, it runs until the next note change, so a delay set while it plays applies from the next note. Being after the quantizer, stickiness never hides it, the round modes never see it, and it never starts a strum.

## Output

- **No sum to mono.** PolyQuanta outputs each voice on its own channel and never sums them, since as a pitch a sum or an average of voices isn't a note in the scale, and as a modulation CV a sum module, such as VCV's Sum, does it better.

## Randomize

- **Randomize per knob.** Each slew, offset and shape knob's menu has a Randomize section: a "Please randomize me :)" tick, Amount and Chance sliders from 0 to 100%, and its range's min and max in the knob's own unit. An unticked knob never randomizes; there are no locks, and the tick never turns into one.
- **Apply to.** A slew or offset knob's "Apply to ▸" copies its Randomize section, the tick, Amount, Chance and range, to all, the odd or the even channels' knobs of its kind, and a shape knob's "Apply to both shapes" copies it to the other shape.
- **Randomize defaults.** A knob starts ticked, with Amount and Chance at 100%, and its range the whole travel of a slew or shape knob, or ±2 periods of the tuning for an offset.
- **Batch ticks.** The module menu's Randomize submenu has a tick each for the slews, the offsets and the shapes, ticked while every knob of that kind is; a click ticks them all, or unticks them all when all are ticked. It also holds "Shapes follow channel 1", off by default.
- **Randomize ranges.** A range's min never passes its max, since each slider stops at the other's value. Offset ranges are whole steps of the tuning and follow a tuning change as the offset knobs do, and slew ranges show times as the slew knobs do.
- **Steps bounce off the range.** A knob's step is random, up to the panel Amount × its channel's Amount CV × the knob's Amount, times its range's width, and bounces off the range's ends rather than sticking to them, so values spread evenly over the range at every Amount and 100% is a fresh pick anywhere in it. A knob outside its range moves into it first. Randomizing turns the knobs themselves, so the panel shows what plays.
- **Two chance gates.** A trigger first passes the panel Chance knob's gate, then each ticked knob of its channel passes its own, its channel's Chance CV × the knob's Chance, drawn for each knob, so on one trigger some knobs move and the rest hold. A mono trigger draws the first gate once for every channel, and a poly trigger once per channel.
- **Poly trigger and CV.** The TRIG input and the Amount and Chance CV inputs are polyphonic: channel N drives channel N's slew and offset knobs. They follow Rack's polyphony standard (https://vcvrack.com/manual/VoltageStandards), as `Port::getPolyVoltage` does: a mono cable drives every channel, and a channel a poly cable lacks reads 0 V, so it never triggers and its CV is 0%. The CV inputs read 0–10 V as 0–100%, and an unpatched CV input counts as 100%.
- **Trigger thresholds.** Every trigger, gate and clock input of the plugin's modules, TRIG included, fires when it rises to 1 V and re-arms when it falls to 0.1 V, as Rack's voltage standards ask (https://vcvrack.com/manual/VoltageStandards), so a pulse whose low level sits a little above 0 V still fires every time.
- **Shapes ride channel 1.** The rise and fall shapes randomize on channel 1's trigger once it passes its first gate, each through its own second gate. With "Shapes follow channel 1" on, they also take channel 1's Amount and Chance CV; off, they take the panel Amount and their own Amount and Chance, with no CV.
- **PUSH ME always randomizes.** PUSH ME skips both gates, since pressing it is a deliberate action, and moves every ticked knob within its range by the same step a trigger would.
- **Rack's Randomize follows the ticks.** Rack's own Randomize gives each ticked knob a fresh pick within its range, without chance, and leaves every other knob, switch and button alone.
- **No built-in clock.** Randomizing fires only from PUSH ME, the TRIG input and Rack's Randomize, with its timing from the patch, so PolyQuanta has no timer or clock sync of its own.

## Scales

- **MOS detection.** The Scale menu's header shows any mode of a MOS scale of 2 to 24 notes, with its note count and generator, in any EDO or non-octave tuning. Of a generator and its inverse it shows the one that stacks up from the root over most of the scale, and the smaller one when they tie, so in 12-EDO Ionian shows generator 7 and Aeolian generator 5.
- **The picked preset names the scale.** When two presets hold the same notes, as 53-EDO's Pythagorean Major and Maqām: Ajam do, the Scale menu's header and checkmark name the one last picked.
- **Scales keep a note.** A scale always has at least one note, since logically a scale with no notes would leave a quantized channel nothing to play. "Clear to Root" leaves only the root, and the Degrees menu's last ticked note, and Invert Selection while every note is ticked, are disabled with their reason. A mask with no notes plays every step, so stickiness and the round modes work. When the scale has the wrong number of notes, the Degrees menu shows every note ticked, which is what plays, and editing starts from there.
- **Scale presets in unequal tunings.** An unequal tuning of 12 notes per octave lists 12-EDO's chords and scales, so Pythagorean with Major plays Pythagorean major; other unequal tunings list no presets. The MOS presets are for EDO and non-octave tunings only, as **MOS detection** is.
- **Notes named in 12-EDO.** In every tuning, every Root and Degrees row names its note's nearest 12-EDO note with its offset in cents, such as "4 (E -13.69¢)" for 5-limit just's 5/4 on C or "2 (D -15.38¢)" in 13-EDO, so the menus read the same in every tuning; the offset is left out when it rounds to 0.00, so 12-EDO's Degrees rows on C read "0 (C)", "4 (E)" and "7 (G)". Root and Degrees rows both count from 0, as steps above C or above the root. A note exactly halfway between two 12-EDO notes takes the upper one's name, such as "C# -50.00¢" in 24-EDO. In a non-octave tuning the names are those of the period starting at middle C. An unequal tuning's Root menu lists the 12 plain note names, as **Root moves unequal tunings** says.
- **Aligned notes follow the root.** "Select aligned 12-EDO notes" picks the steps that line up with 12-EDO counted from the root, as every preset follows the root: with 24-EDO and root 1 it selects the odd steps.

## Tunings

- **Tunings on their own terms.** EDO tunings are simple, since they divide the octave by definition. Every other kind of tuning is handled the way that makes the most sense for it and sounds best, and nothing is copied from a limit that only came from playing it on a 12-note keyboard, such as a historical temperament's key colours.
- **One Tuning menu.** The Tuning menu holds every tuning, grouped by kind in submenus: EDO, Non-octave, Just intonation and Historical temperaments, then "Import Scala scale (.scl)…". Its header names the tuning playing, such as "12-EDO (100.00¢)", "Bohlen-Pierce" or "Pythagorean", and each group's item shows its pick while that group plays. EDO keeps its name, the precise term, and equal tunings with another period are non-octave rather than TET, which musicians also use for EDO, as in 12-TET. Pythagorean, built from pure fifths, is just intonation. Just intonation, the historical temperaments and imported Scala files are unequal tunings, each a list of notes and a period.
- **Root moves unequal tunings.** In an unequal tuning, built-in or imported, Root moves the whole tuning so its first note lands on the root, so a just major scale with Root D is just major on D, and a historical temperament has its best intervals in the root's key. The Root menu lists the 12 note names at their 12-EDO pitches. In EDO and non-octave tunings, Root moves the scale by steps instead. Transposing by cents is the detune's job.
- **1 V/oct from middle C.** Every output follows Rack's 1 V/oct standard with 0 V at middle C, in every tuning, so any oscillator plays the notes in tune; nothing else is tied to 0 V.
- **Scales keep their shape across tunings.** Switching tuning carries the root and the scale over by each note's position in the period, so its shape stretches to fit the new period; between tunings with the same period, notes land near their old pitches. Into or out of an unequal tuning, which Root moves, its root, one of the 12 notes, counts as that many twelfths of its period, so it keeps its name between unequal tunings, and each note keeps its interval above the root, scaled to the new period, landing on the new tuning's nearest note, so the root stays on an unequal tuning's first note. A switch and its way back keep the root when the other tuning has at least as many root positions, 12 in an unequal tuning and its steps in another, and keep the scale when, besides, the other tuning has for each note of the scale a note nearer to it than to any other note of the first tuning, as 12-EDO and the 12-note built-in tunings have for each other. A scale that plays every note plays every note of the new tuning.
- **Patches hold their tunings.** A patch saves an unequal tuning's notes, period and name, built in or imported, never a file path, so it loads anywhere; EDO and non-octave tunings are saved as their settings and rebuilt on load.
- **Built-in tunings follow their sources.** Each built-in non-octave, just and historical tuning is defined as a published source gives it, which the code cites: the Carlos scales take the least-squares fit of their steps to 3:2, 5:4 and 6:5, Golden Ratio and Fibonacci divide exact φ, 5-limit just is the asymmetric 12-note scale, and the temperaments are built from their tempered fifths. Equal divisions of the octave are EDOs only, never non-octave presets. A non-octave tuning that isn't set plays Carlos Alpha.
- **Descending Scala files are rejected.** A `.scl` file whose notes descend is rejected with a message, not sorted. A note below 1/1, such as negative cents, descends from the implicit 1/1. A note within 0.01¢ of the one before it is the same note, so it's dropped rather than rejected, and one within 0.01¢ of the period is the next period's 1/1.
- **Failed imports keep the current tuning.** A file that fails to load is rejected with its reason, and the current tuning stays.
- **Scala files in Latin-1.** A `.scl` file is read as UTF-8 when it is valid UTF-8, and otherwise as Latin-1, which the format asks of the Scala archive's files, so an accented description reads right either way.
- **Imported tunings show their description.** The Tuning menu's header shows an imported file's description, or the file's name without its extension when the description is empty, as the format allows.
- **Imports start in the last folder.** The import's file dialog opens in the folder of the last file picked for import since Rack started, so files from one folder can be tried one after another; patches never hold the folder.
- **Imported tunings can be left.** Picking another tuning while an imported one plays switches to it, carrying the scale over as any tuning change does, and the imported tuning is gone until its file is imported again.

## Patches

- **Old patches.** Until FUNmodules is in the VCV Library, patches saved by earlier versions aren't kept working, and no code exists only to load them. From its first Library release on, patches saved by any release load as saved.

## Menus

- **Menus stay open.** A click on one of a module's own settings in its menus applies it and keeps the menu open, so several settings, such as the EDO, scale and root, can be changed without reopening it. A submenu's parent item that picks one value shows it, such as "Round  Nearest", one that holds several settings shows a short summary of them, such as "Strum  Up, 100 ms" or "Off", and the Scale item shows the scale's name with its MOS, so the menu needs no status line. Everything the open menu shows follows each change: ticks, those values, and greyed items with their reasons. A one-off action of the module's that does something outside it, such as exporting the panel layout or importing a Scala file, which reads a file from outside, closes the menu, and so do Rack's own items in the same menus, such as Initialize, Randomize and Bypass, and a knob's Initialize.
- **Batch menus.** A batch menu, which sets one setting on several channels at once, and "Apply to ▸", which gives a channel's setting to other channels, offer All, Odd and Even first, in that order, then any sets of the module's own (**Channel sets**), where the odd channels are 1, 3, 5… as the panel numbers them. A batch menu's rows name the set and the value, such as "Odd on", every set turning a setting on before every set turning it off, and its title and values use the words of the channel's own item, such as "Batch: Slew processing" for "Slew processing enabled".
- **Dev-build tools.** "Export layout SVG (user folder)", which writes the panel's layout for drawing its panel art, shows in the module's menu only in a dev build, one whose version has a `-dev` suffix, so a release offers users no developer's tool.

## Display

- **Cents to two decimals.** Every cents value in the module's menus and readings has two decimals, as the per-channel output readings do, such as "5.00¢": the Root and Degrees rows, Stickiness, the Detune and Vibrato Depth sliders, and the EDO and Non-octave step sizes, even where a value is always whole cents, so cents read the same throughout them. Knobs show cents as they show every value, as **Knobs read like Rack's** says.
- **Readouts show the output.** Each channel's readout shows exactly what it outputs, detune and vibrato included.

## Knobs

- **Knobs read like Rack's.** Every knob splits its value into a label, a number and a unit, as Rack's own knobs do, so its menu's first line and its tooltip read "label: number unit", such as "Global offset: 3 st", and its field shows only the number.
  - A knob with two modes takes its mode's name as its label: "Global offset" or "Range offset", "Slew add" or "Attenuverter", and the slew knobs read "Glissando" in Quantize → Glissando.
  - Numbers show Rack's default precision, 5 significant digits, steps included, so an offset knob reads "5 st".
  - Times show milliseconds below 1 s and seconds from 1 s. The slew knobs and Slew add show theirs per octave, " ms/oct" and " s/oct", such as "250 ms/oct", since each sets an octave's move (**Shape curves**).
  - The rise and fall shape knobs show their plain value, from -1 to 1, since the panel's markings say which way is which.
  - The Attenuverter's gain shows " ×", as each channel's Scale (attenuverter) slider does, such as "Attenuverter: 1 ×".
  - The switches are Rack's own switches, so a switch's menu lists its two choices, such as "Slew add" and "Attenuverter", with a tick on the one set.
- **Knobs take plain numbers.** A number typed into a knob is read in the unit its menu line shows, such as an offset's steps or the Range offset's volts, or a time's milliseconds or seconds as the knob shows them when it's typed. Rack reads the typed text, as on its own knobs, so a number with a unit after it changes nothing.
- **Knob fields keep their value.** A knob's own field text, such as "5" or "0.25", entered unchanged keeps its value, in each of the knob's modes, and text Rack can't read as a number changes nothing, as on Rack's own knobs.

## Panel

- **Quantizer features take no CV.** On PolyQuanta, quantize strength, detune, chord mode, glissando and vibrato are set from its menus and slew knobs, with no CV input, since their CV belongs to **PolyQuantaXL**.
- **Channels grouped on the panel.** Each channel's slew knob, offset knob, cents readout and light sit together on the panel, so a channel is set and read in one place.
- **The panel keeps its art.** The panel keeps its background, the HI logo and the hand-drawn smiley, whatever else on it changes.
- **The randomize panel.** The panel's randomize section has PUSH ME, the TRIG input, the Amount knob as the master amount, the Chance knob as the first gate, and the Amount and Chance CV inputs.

## Planned modules

- **PolyQuantaXL.** A larger take on PolyQuanta with more features, an expanded UI, and additional CV inputs and outputs for deeper modulation. New routing features are developed on it first, and some may later come to PolyQuanta, as **Features shared through the core** allows.
  - Its panel is 36 to 48 HP wide. One poly cable carries all 16 channels, so its width comes from its controls, not from a jack per channel.
  - It has PolyQuanta's controls and jacks, with IN as IN A and OUT as OUT 1, and adds IN B, OUT 2–4, MOD 1–4 with an attenuverter and a light each, a poly trigger out that fires on each channel's note change, and knobs for the morph position, the global strength and the stickiness.
  - It has no quantize button per channel, since every channel goes through the quantizer, as **Raw voices at 0%** says.
  - Its params are grouped by section, with no placeholders.
  - Its panel keeps each channel's controls together, as **Channels grouped on the panel** says, and its art follows PolyQuanta's look.
- **Per-channel signal chains.** On PolyQuantaXL each channel picks its own signal chain and turns its strum on or off, as it turns its slew on or off, so voices can be treated differently without a second module and Split and Merge around them.
- **Channel sets.** On PolyQuantaXL, every "Apply to ▸" submenu, which applies a channel's setting to other channels, offers 1–8, 9–16 and the channels ticked in a Channels submenu, besides All, Odd and Even.
- **Assignable CV inputs.** Each of PolyQuantaXL's MOD inputs modulates the targets ticked in its menu, each by its own depth, scaled by the input's attenuverter. A poly cable modulates each channel's own value, a mono cable every channel's, and a channel a poly cable lacks reads 0 V, as Rack's polyphony standard says (https://vcvrack.com/manual/VoltageStandards). Modulation is added in the engine and never written to the settings, so knobs, menus and patches keep the base values, and the MOD lights show the inputs. The targets are each channel's slew time, offset, quantize strength and vibrato rate and depth, and the morph position.
- **Scale morph.** PolyQuantaXL holds two scales in one tuning, Scale A and Scale B, and a morph position between them, which a MOD input can drive. The morph moves through in-between scales, each one note from the last, so every position plays a real scale: each note that leaves is paired with the nearest note that arrives, smallest move first, and each step adds a note before it removes one, so the scale keeps a note, as **Scales keep a note** requires. Through a step, a latched note that stays in the scale stays latched and Directional keeps its direction, while a latched note that left moves to the nearest allowed note.
- **Randomized routing.** PolyQuantaXL randomizes its own routing on a trigger, through the core randomizer, since the routing it shuffles is its own. PolyFlux routes no signal, and its gates are one way to trigger it.
- **PolyFlux.** Multichannel motion and chance for PolyQuanta and PolyQuantaXL to shape: 16 channels of clocks, LFOs and looping random sequences, each pulse passing by a chance. PolyFlux decides when things move and by how much, and PolyQuanta and PolyQuantaXL decide which notes they land on.
  - It has no tuning or scale: STEP is in volts, for PolyQuanta or PolyQuantaXL to quantize, and their Range stage scales it, as **Range in volts** says.
  - Its panel is 16 to 24 HP wide.
  - Each channel has a ratio knob, a Probability knob, a light and a readout of its ratio, together as **Channels grouped on the panel** says.
  - It has a Tempo knob, a RUN button, and Length, Spread, Shape, Range and Mutate knobs.
  - It has the randomize section of **The randomize panel**, which re-rolls its ratio and Probability knobs as PolyQuanta's re-rolls its slew and offset knobs.
  - Its MOD 1 and 2, each with an attenuverter and a light, work as **Assignable CV inputs** says.
  - Its inputs are CLOCK, RESET, TRIG, the Amount and Chance CV inputs, and MOD 1 and 2, and its outputs are GATE, LFO and STEP, which are polyphonic, and CLOCK and RESET.
  - Its outputs carry as many channels as its Channels menu sets, as Rack's MIDI to CV sets its own (https://vcvrack.com/manual/Polyphony).
  - Its params are grouped by section, with no placeholders.
- **One clock, three outputs.** Each of PolyFlux's channels runs at its own ratio of one master clock, from ÷64 to ×64, and keeps a phase over its own period, which three poly outputs show: GATE its pulses, LFO a wave over each period, and STEP a value held from one pulse to the next. So the outputs stay in step, and each carries one kind of signal on every channel. The master is the Tempo knob, 120 BPM by default, as Rack's manual asks of clock generators (https://vcvrack.com/manual/VoltageStandards), or CLOCK when it's patched. GATE's gates are 10 V and last Length's share of the channel's period, down to triggers of 10 V for 1 ms, Rack's levels.
- **Probability per pulse.** Each channel's pulse passes by its Probability knob's chance, drawn for each pulse, and only the pulses that pass reach GATE and step STEP, so a steady clock plays a thinned rhythm that changes. The knob is named Probability so that Chance stays the randomize section's, as **Two chance gates** names it.
- **Clock and reset per channel.** PolyFlux reads CLOCK and RESET as **Poly trigger and CV** reads TRIG: a mono cable drives every channel, a poly cable's channel N drives channel N, and a channel a poly cable lacks never clocks. A clock trigger within 1 ms after a reset is ignored, as Rack's voltage standards ask (https://vcvrack.com/manual/VoltageStandards), since each cable delays its signal by one sample.
- **LFO shapes and spread.** LFO's wave is a sine, triangle, ramp or square, picked by Shape, at ±5 V or 0–10 V, Rack's CV ranges (https://vcvrack.com/manual/VoltageStandards). Spread offsets each channel's phase by its share of the channels, so channels at one ratio rotate rather than move together, and RESET realigns them.
- **Looping random sequences.** Each channel's STEP loops up to 16 random values, one for each pulse that passes, and Mutate is the chance that a step takes a new random value: at 0% the loop repeats, and at 100% every step is new, as a sample and hold. Range sets the values' span in volts. Patches keep the loops, so a loop the user likes plays again on load.
- **Features shared through the core.** A module's features are built mostly in the plugin's core code, `src/core`, rather than in the module's own file, so a feature developed on one module can be added to another with little work.

## Open questions

- **Glissando timing.** How Quantize → Glissando times its steps, since the slew is a follower whose knob sets an octave's time (**Shape curves**): from the slew knobs' time per octave, as the slew moves, or over a set time for the whole glissando, as portamento would, and how the shape knobs bend it.
- **12-EDO scales in compatible tunings.** How 12-EDO's chords and scales are offered in every EDO that's a multiple of 12 and in other tunings that hold 12-EDO's notes, with Root able to move them to roots 12-EDO lacks, such as a minor pentatonic on a quarter-tone root in 24-EDO. Today only 12-note unequal tunings list them, as **Scale presets in unequal tunings** says, and **Aligned notes follow the root** ticks only the aligned notes, not a scale.
- **PolyQuantaXL's routing.** How PolyQuantaXL mixes its two inputs to its four outputs, which the developer picks after trying each on its layout module:
  - channel groups: IN B added to IN A channel by channel, or appended after its channels, and the channels split across OUT 1–4;
  - a mix matrix, each output a weighted mix of the inputs;
  - a routing table in menus, each channel picking its input and output.
- **PolyFlux's later motion.** What PolyFlux adds once the developer has played it:
  - a row of step knobs that each channel reads at its own ratio and from its own start, so one phrase plays as a canon;
  - an envelope per channel on each gate;
  - Euclidean fills, swing and ratchets.
