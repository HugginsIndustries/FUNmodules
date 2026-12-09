# FUNmodules Performance

PolyQuanta's current CPU use with 16 channels. Each figure gives the date and machine it was measured on, and a new measurement replaces the old one.

## How it's measured

- `make -C tests/harness run` runs the benchmark pinned to core 4, and the call counter, in the harness that `docs/dev-setup.md` describes.
- The sample rate is 48 kHz, so the budget is 20,833 ns per sample.
- Each figure is the median of 3 invocations of the benchmark, unless its section's Measured line says otherwise. Each invocation reports the best of 3 runs of 192,000 samples, minus its measured harness overhead of 2–3 ns.
- Settings: Post, Directional, stickiness 5¢, every quantize strength at 100%, slew on with each channel's knob at 0.2 ms/oct and the shapes at 0, the vibrato and both slew options off, Constant time included, which a new module has on, and 16 channels, unless a row says otherwise. At a shape of 0 the slew takes no `pow`, and a settled channel's slew does nothing.
- Inputs: "LFO" is a different slow sine per channel, 1.2 V in amplitude around a centre from -0.8 to +0.7 V, so together they span about -2.0 to +1.9 V; "held" is exact scale notes; "seq" is a new random scale note every 250 ms; "offsets" sets every channel's offset knob 1 to 4 steps up or down.
- "7-note" is 12-EDO major, or in other EDOs a 7-note MOS scale from `findBestGenerator(N, 7)`.

## Time per sample

Measured 2026-12-09 on an AMD Ryzen 9 7950X while other apps ran on the desktop, each figure the median of 30 invocations, alternated with invocations of the previous build.

| Scenario | ns/sample | % of budget |
|---|---:|---:|
| Quantize strength 0% (slew and offset only) | 198 | 1.0% |
| 12-EDO chromatic, LFO | 299 | 1.4% |
| 12-EDO major, LFO | 294 | 1.4% |
| 12-EDO major, LFO, Post/Nearest | 286 | 1.4% |
| 12-EDO major, LFO, Pre/Directional | 296 | 1.4% |
| 12-EDO major, held | 278 | 1.3% |
| 31-EDO 7-note, LFO | 294 | 1.4% |
| 53-EDO 7-note, LFO | 294 | 1.4% |
| 120-EDO 7-note, LFO | 292 | 1.4% |
| 120-EDO 7-note, LFO, Post/Nearest | 282 | 1.4% |
| 120-EDO 7-note, LFO, Pre/Directional | 296 | 1.4% |
| 120-EDO 7-note, LFO, Pre/Nearest | 272 | 1.3% |
| 120-EDO 7-note, LFO, slew off | 288 | 1.4% |
| 120-EDO 7-note, held | 276 | 1.3% |
| 120-EDO 7-note, seq | 280 | 1.3% |
| 120-EDO chromatic, LFO | 310 | 1.5% |
| 5-limit just major, LFO, offsets | 442 | 2.1% |
| 12-EDO major, seq, 200 ms/oct slews, shapes ±0.5 | 542 | 2.6% |
| 12-EDO major, seq, 200 ms/oct slews, shapes fully left | 542 | 2.6% |
| 12-EDO major, LFO, every channel's vibrato on | 329 | 1.6% |
| 12-EDO major, LFO, Pre/Directional, every channel's vibrato on | 332 | 1.6% |
| 12-EDO major, LFO, every channel's Constant time on, as in a new module | 300 | 1.4% |
| 12-EDO major, seq, 200 ms/oct slews, shapes ±0.5, every channel's Every note on | 662 | 3.2% |
| 12-EDO major, seq, 200 ms slews, shapes ±0.5, every channel's Constant time on | 324 | 1.6% |
| 12-EDO major, seq, 200 ms slews, shapes ±0.5, Pre/Directional, every channel's Constant time on | 311 | 1.5% |
| 12-EDO major, seq, 200 ms slews, shapes ±0.5, both slew options on | 436 | 2.1% |

- The latch compares its input in cents with the tuning table's midpoints, clamping the stickiness to each boundary's limit, and calls nothing out of line on most samples, so a quantized channel costs the same at any EDO and in any scale: every quantized row at a shape of 0 with the vibrato and the slew options off takes about 270–310 ns, but for offsets in an unequal tuning.
- Pre and Post take about the same: 296 against 294 ns with Directional in 12-EDO, and 272 against 282 ns with Nearest in 120-EDO.
- `hi::dsp::clamp` compiles to calls to `fminf` and `fmaxf` under the plugin's flags, so the engine limits the global quantize strength once a sample and reads each channel's strength as its slider limits it, within 0–1.
  - Limiting each channel's strength on every channel's pass cost 54–68 ns a sample on the quantized rows with the shapes at 0, against the same build without that limit, both blending as the engine does (measured 2026-12-08, 5 alternated invocations each).
- A channel at 0% quantize strength skips the latch: 198 ns with every channel at 0%, against 294 ns at 100%.
- Offsets that move every channel through an unequal tuning's notes add about 150 ns, a search of a period's notes for each channel with an offset: 442 ns in 5-limit just against 294 ns for 12-EDO major. With no offset set, or in an equal tuning, the move makes no call.
- A shape other than 0 takes two `pow`s for each moving channel: with every channel moving most of the time at 200 ms/oct, 542 ns with the shapes at ±0.5 and fully left.
- Each channel's vibrato adds under 3 ns while on, one sine: with every channel's on, 329 ns in Post and 332 ns in Pre, 35 and 36 ns more than off. A channel's vibrato costs nothing measurable while off: with the vibrato's code taken out of the chain, Post ran 15 ns slower and Pre 12 ns faster, which is code layout rather than work (measured 2026-12-08; inferred as layout).
- The slew options:
  - A new module's slew, with Constant time on, costs about what the follower does when its input moves slower than a jump and passes straight through: 300 against 294 ns with the LFOs.
  - With every channel gliding most of the time at 200 ms, the shapes at ±0.5, Every note adds about 120 ns, 662 against 542 ns: a second latch while the slew is behind, on the every-note table. Each glide's landing is kept until the scale latch's note, the target, the stickiness or the round mode changes, since working it out on every sample called `nearestAllowedNote` 8.5 times a sample and cost about 190 ns (measured on a build that did, one invocation).
  - Constant time, gliding the same, takes no `pow`: 324 ns against the follower's 542, and 311 ns in Pre. With Every note too, 436 ns.
- With both slew options off, every row runs within 7 ns of a build without the options, or faster, but the shapes at ±0.5 and fully left, 9–12 ns slower, which is code layout rather than work (inferred). Builds that left out parts of the options, each in 10 invocations alternated with one without them, showed it:
  - Without the Every note branch, Quantize → Slew, which never runs it, ran about 10 ns faster than with it, level with the build without the options.
  - The options' branches in the loop made the rows 2–16 ns slower. Hinting them cold with `__builtin_expect`, which moves their code out of the loop's hot path, brought most rows within 5 ns, leaving the rest as above.
  - The Post latch's round mode, shared with Every note's path, is a helper with internal linkage, since under the plugin's `-fPIC` a helper with external linkage isn't inlined, which cost about 13 ns.
  - Telling when Every note last ran on a channel by the latch's count of calls, rather than by a flag the engine checks for every channel on every sample, kept the rows 2–9 ns nearer the build without the options.
- `nearestAllowedNote` runs only when a latch seeds or crosses a threshold, most often in 120-EDO chromatic with an LFO, and `boundNote` only for a Pre neighbour past the range window.

## Calls per `process()`

Measured 2026-12-09 on an AMD Ryzen 9 7950X while other apps ran on the desktop.

| Scenario | `nearestAllowedNote` | `boundNote` |
|---|---:|---:|
| Post/Directional, LFO, 7-note or 12-EDO chromatic | 0.01 | 0 |
| Post/Directional, LFO, 120-EDO chromatic | 0.13 | 0 |
| Post/Directional, held or seq | 0–0.01 | 0 |
| Post/Nearest | 0.01 | 0 |
| Pre/Directional | 0.01 | 0 |
| Pre/Nearest | 0.01 | 0 |
| Offsets in 5-limit just, shaped slews, or the vibrato on | 0.01 | 0 |
| Seq with shaped slews, Every note on, with or without Constant time | 0.02–0.03 | 0 |
| Seq with shaped slews, or the LFOs, Constant time on | 0–0.01 | 0 |

## Cost per call

Measured 2026-12-09 on an AMD Ryzen 9 7950X while other apps ran on the desktop, each figure the median of 30 invocations, over 2 million calls with random inputs within ±2 octaves.

| N, 7-note scale | `nearestAllowedNote` | `boundNote` |
|---|---:|---:|
| 12 | 27.8 ns | 11.9 ns |
| 31 | 33.5 ns | 12.2 ns |
| 53 | 35.5 ns | 12.2 ns |
| 120 | 39.3 ns | 12.1 ns |

- `nearestAllowedNote` searches the period's notes, counted from the table's pitch origin, in O(log n): 32–43 ns with a chromatic scale, from 12- to 120-EDO.
- `boundNote`'s time includes converting the input to a note; the latch calls it only past the range window, after checking the window inline.
- `knobToSec`, a `powf`, takes 3.5 ns; the engine runs it only when a slew knob moves.
