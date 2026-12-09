# FUNmodules Performance

PolyQuanta's current CPU use with 16 channels. Each figure gives the date and machine it was measured on, and a new measurement replaces the old one.

## How it's measured

- `make -C tests/harness run` runs the benchmark pinned to core 4, and the call counter, in the harness that `docs/dev-setup.md` describes.
- The sample rate is 48 kHz, so the budget is 20,833 ns per sample.
- Each figure is the median of 3 invocations of the benchmark, unless its section's Measured line says otherwise. Each invocation reports the best of 3 runs of 192,000 samples, minus its measured harness overhead of 2–3 ns.
- Settings: Post, Directional, stickiness 5¢, slew on with each channel's knob at 0.2 ms/oct and the shapes at 0, the vibrato off, and 16 channels, unless a row says otherwise. At a shape of 0 the slew takes no `pow`, and a settled channel's slew does nothing.
- Inputs: "LFO" is a different slow sine per channel, 1.2 V in amplitude around a centre from -0.8 to +0.7 V, so together they span about -2.0 to +1.9 V; "held" is exact scale notes; "seq" is a new random scale note every 250 ms; "offsets" sets every channel's offset knob 1 to 4 steps up or down.
- "7-note" is 12-EDO major, or in other EDOs a 7-note MOS scale from `findBestGenerator(N, 7)`.

## Time per sample

Measured 2026-12-08 on an AMD Ryzen 9 7950X while other apps ran on the desktop, each figure the median of 30 invocations, alternated with invocations of the previous build.

| Scenario | ns/sample | % of budget |
|---|---:|---:|
| Quantize off (slew and offset only) | 186 | 0.9% |
| 12-EDO chromatic, LFO | 342 | 1.6% |
| 12-EDO major, LFO | 337 | 1.6% |
| 12-EDO major, LFO, Post/Nearest | 323 | 1.6% |
| 12-EDO major, LFO, Pre/Directional | 354 | 1.7% |
| 12-EDO major, held | 319 | 1.5% |
| 31-EDO 7-note, LFO | 337 | 1.6% |
| 53-EDO 7-note, LFO | 336 | 1.6% |
| 120-EDO 7-note, LFO | 334 | 1.6% |
| 120-EDO 7-note, LFO, Post/Nearest | 323 | 1.6% |
| 120-EDO 7-note, LFO, Pre/Directional | 352 | 1.7% |
| 120-EDO 7-note, LFO, Pre/Nearest | 340 | 1.6% |
| 120-EDO 7-note, LFO, slew off | 329 | 1.6% |
| 120-EDO 7-note, held | 320 | 1.5% |
| 120-EDO 7-note, seq | 321 | 1.5% |
| 120-EDO chromatic, LFO | 356 | 1.7% |
| 5-limit just major, LFO, offsets | 487 | 2.3% |
| 12-EDO major, seq, 200 ms/oct slews, shapes ±0.5 | 548 | 2.6% |
| 12-EDO major, seq, 200 ms/oct slews, shapes fully left | 558 | 2.7% |
| 12-EDO major, LFO, every channel's vibrato on | 364 | 1.7% |
| 12-EDO major, LFO, Pre/Directional, every channel's vibrato on | 382 | 1.8% |

- The latch compares its input in cents with the tuning table's midpoints, clamping the stickiness to each boundary's limit, and calls nothing out of line on most samples, so a quantized channel costs the same at any EDO and in any scale: every quantized row at a shape of 0 with the vibrato off takes about 320–355 ns.
- Pre takes about 15 ns more than Post: 354 against 337 ns with Directional in 12-EDO, and 340 against 323 ns with Nearest in 120-EDO.
- Offsets that move every channel through an unequal tuning's notes add about 150 ns, a search of a period's notes for each channel with an offset: 487 ns in 5-limit just against 337 ns for 12-EDO major. With no offset set, or in an equal tuning, the move makes no call.
- A shape other than 0 takes two `pow`s for each moving channel: with every channel moving most of the time at 200 ms/oct, 548 ns with the shapes at ±0.5 and 558 ns fully left.
- Each channel's vibrato adds under 2 ns while on, one sine: with every channel's on, 364 ns in Post and 382 ns in Pre, 27 and 28 ns more than off. A channel's vibrato costs nothing measurable while off: with the vibrato's code taken out of the chain, Post ran 15 ns slower and Pre 12 ns faster, which is code layout rather than work (inferred).
- `nearestAllowedNote` runs only when a latch seeds or crosses a threshold, most often in 120-EDO chromatic with an LFO, and `boundNote` only for a Pre neighbour past the range window.

## Calls per `process()`

Measured 2026-12-08 on an AMD Ryzen 9 7950X while other apps ran on the desktop.

| Scenario | `nearestAllowedNote` | `boundNote` |
|---|---:|---:|
| Post/Directional, LFO, 7-note or 12-EDO chromatic | 0.01 | 0 |
| Post/Directional, LFO, 120-EDO chromatic | 0.13 | 0 |
| Post/Directional, held or seq | 0–0.01 | 0 |
| Post/Nearest | 0.01 | 0 |
| Pre/Directional | 0.01 | 0 |
| Pre/Nearest | 0.01 | 0 |
| Offsets in 5-limit just, shaped slews, or the vibrato on | 0.01 | 0 |

## Cost per call

Measured 2026-12-08 on an AMD Ryzen 9 7950X while other apps ran on the desktop, each figure the median of 30 invocations, over 2 million calls with random inputs within ±2 octaves.

| N, 7-note scale | `nearestAllowedNote` | `boundNote` |
|---|---:|---:|
| 12 | 27.8 ns | 11.9 ns |
| 31 | 33.5 ns | 12.1 ns |
| 53 | 35.5 ns | 12.1 ns |
| 120 | 39.3 ns | 12.1 ns |

- `nearestAllowedNote` searches the period's notes, counted from the table's pitch origin, in O(log n): 31–43 ns with a chromatic scale, from 12- to 120-EDO.
- `boundNote`'s time includes converting the input to a note; the latch calls it only past the range window, after checking the window inline.
- `knobToSec`, a `powf`, takes 3.5 ns; the engine runs it only when a slew knob moves.
