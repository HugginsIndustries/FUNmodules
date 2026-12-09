# FUNmodules Performance

PolyQuanta's current CPU use with 16 channels. Each figure gives the date and machine it was measured on, and a new measurement replaces the old one.

## How it's measured

- `make -C tests/harness run` runs the benchmark pinned to core 4, and the call counter, in the harness that `docs/dev-setup.md` describes.
- The sample rate is 48 kHz, so the budget is 20,833 ns per sample.
- Each figure is the median of 3 invocations of the benchmark, unless its section's Measured line says otherwise. Each invocation reports the best of 3 runs of 192,000 samples, minus its measured harness overhead of 2–3 ns.
- Settings: Post, Directional, stickiness 5¢, every quantize strength at 100%, slew on with each channel's knob at 0.2 ms/oct and the shapes at 0, the vibrato off, and 16 channels, unless a row says otherwise. At a shape of 0 the slew takes no `pow`, and a settled channel's slew does nothing.
- Inputs: "LFO" is a different slow sine per channel, 1.2 V in amplitude around a centre from -0.8 to +0.7 V, so together they span about -2.0 to +1.9 V; "held" is exact scale notes; "seq" is a new random scale note every 250 ms; "offsets" sets every channel's offset knob 1 to 4 steps up or down.
- "7-note" is 12-EDO major, or in other EDOs a 7-note MOS scale from `findBestGenerator(N, 7)`.

## Time per sample

Measured 2026-12-08 on an AMD Ryzen 9 7950X while other apps ran on the desktop, each figure the median of 30 invocations, alternated with invocations of the previous build.

| Scenario | ns/sample | % of budget |
|---|---:|---:|
| Quantize strength 0% (slew and offset only) | 194 | 0.9% |
| 12-EDO chromatic, LFO | 305 | 1.5% |
| 12-EDO major, LFO | 303 | 1.5% |
| 12-EDO major, LFO, Post/Nearest | 288 | 1.4% |
| 12-EDO major, LFO, Pre/Directional | 310 | 1.5% |
| 12-EDO major, held | 288 | 1.4% |
| 31-EDO 7-note, LFO | 299 | 1.4% |
| 53-EDO 7-note, LFO | 302 | 1.4% |
| 120-EDO 7-note, LFO | 300 | 1.4% |
| 120-EDO 7-note, LFO, Post/Nearest | 289 | 1.4% |
| 120-EDO 7-note, LFO, Pre/Directional | 308 | 1.5% |
| 120-EDO 7-note, LFO, Pre/Nearest | 284 | 1.4% |
| 120-EDO 7-note, LFO, slew off | 294 | 1.4% |
| 120-EDO 7-note, held | 284 | 1.4% |
| 120-EDO 7-note, seq | 286 | 1.4% |
| 120-EDO chromatic, LFO | 320 | 1.5% |
| 5-limit just major, LFO, offsets | 467 | 2.2% |
| 12-EDO major, seq, 200 ms/oct slews, shapes ±0.5 | 562 | 2.7% |
| 12-EDO major, seq, 200 ms/oct slews, shapes fully left | 564 | 2.7% |
| 12-EDO major, LFO, every channel's vibrato on | 348 | 1.7% |
| 12-EDO major, LFO, Pre/Directional, every channel's vibrato on | 348 | 1.7% |

- The latch compares its input in cents with the tuning table's midpoints, clamping the stickiness to each boundary's limit, and calls nothing out of line on most samples, so a quantized channel costs the same at any EDO and in any scale: every quantized row at a shape of 0 with the vibrato off takes about 285–320 ns.
- Pre and Post take about the same: 310 against 303 ns with Directional in 12-EDO, and 284 against 289 ns with Nearest in 120-EDO.
- `hi::dsp::clamp` compiles to calls to `fminf` and `fmaxf` under the plugin's flags, so the engine limits the global quantize strength once a sample and reads each channel's strength as its slider limits it, within 0–1.
  - Limiting each channel's strength on every channel's pass cost 54–68 ns a sample on the quantized rows with the shapes at 0, against the same build without that limit, both blending as this build does (5 alternated invocations each).
  - Against the previous build, main 46905d7, which limited the global strength on every channel's pass, the quantized rows are 45–67 ns faster, likely for that limit, since blending as main did cost nothing measurable.
- A channel at 0% quantize strength skips the latch: 194 ns with every channel at 0%, against 303 ns at 100%.
- Offsets that move every channel through an unequal tuning's notes add about 165 ns, a search of a period's notes for each channel with an offset: 467 ns in 5-limit just against 303 ns for 12-EDO major. With no offset set, or in an equal tuning, the move makes no call.
- A shape other than 0 takes two `pow`s for each moving channel: with every channel moving most of the time at 200 ms/oct, 562 ns with the shapes at ±0.5 and 564 ns fully left.
- Each channel's vibrato adds under 3 ns while on, one sine: with every channel's on, 348 ns in Post and in Pre, 45 and 38 ns more than off. A channel's vibrato costs nothing measurable while off: with the vibrato's code taken out of the chain, Post ran 15 ns slower and Pre 12 ns faster, which is code layout rather than work (inferred).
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
| 12 | 28.3 ns | 12.2 ns |
| 31 | 34.0 ns | 12.4 ns |
| 53 | 36.1 ns | 12.4 ns |
| 120 | 40.2 ns | 12.4 ns |

- `nearestAllowedNote` searches the period's notes, counted from the table's pitch origin, in O(log n): 32–44 ns with a chromatic scale, from 12- to 120-EDO.
- `boundNote`'s time includes converting the input to a note; the latch calls it only past the range window, after checking the window inline.
- `knobToSec`, a `powf`, takes 3.5 ns; the engine runs it only when a slew knob moves.
