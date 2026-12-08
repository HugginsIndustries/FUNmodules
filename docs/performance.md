# FUNmodules Performance

PolyQuanta's current CPU use with 16 channels. Each figure gives the date and machine it was measured on, and a new measurement replaces the old one.

## How it's measured

- `make -C tests/harness run` runs the benchmark pinned to core 4, and the call counter, in the harness that `docs/dev-setup.md` describes.
- The sample rate is 48 kHz, so the budget is 20,833 ns per sample.
- Each figure is the median of 3 invocations of the benchmark. Each invocation reports the best of 3 runs of 192,000 samples, minus its measured harness overhead of 2–3 ns.
- Settings: Post, Directional, stickiness 5¢, slew on with each channel's knob at a 0.2 ms glide, and 16 channels, unless a row says otherwise. A 0.2 ms glide keeps every channel's slew stage working, which a knob at 0 skips.
- Inputs: "LFO" is a different slow sine per channel, 1.2 V in amplitude around a centre from -0.8 to +0.7 V, so together they span about -2.0 to +1.9 V; "held" is exact scale notes; "seq" is a new random scale note every 250 ms.
- "7-note" is 12-EDO major, or in other EDOs a 7-note MOS scale from `findBestGenerator(N, 7)`.

## Time per sample

Measured 2026-12-07 on an AMD Ryzen 9 7950X while other apps ran on the desktop, with each channel's shift still moving it 1 V rather than one period of the tuning.

| Scenario | ns/sample | % of budget |
|---|---:|---:|
| Quantize off (slew and offset only) | 184 | 0.9% |
| 12-EDO chromatic, LFO | 338 | 1.6% |
| 12-EDO major, LFO | 341 | 1.6% |
| 12-EDO major, LFO, Post/Nearest | 326 | 1.6% |
| 12-EDO major, LFO, Pre/Directional | 347 | 1.7% |
| 12-EDO major, held | 318 | 1.5% |
| 31-EDO 7-note, LFO | 346 | 1.7% |
| 53-EDO 7-note, LFO | 337 | 1.6% |
| 120-EDO 7-note, LFO | 335 | 1.6% |
| 120-EDO 7-note, LFO, Post/Nearest | 326 | 1.6% |
| 120-EDO 7-note, LFO, Pre/Directional | 343 | 1.6% |
| 120-EDO 7-note, LFO, Pre/Nearest | 320 | 1.5% |
| 120-EDO 7-note, LFO, slew off | 296 | 1.4% |
| 120-EDO 7-note, held | 333 | 1.6% |
| 120-EDO 7-note, seq | 330 | 1.6% |
| 120-EDO chromatic, LFO | 346 | 1.7% |

- The latch compares its input in cents with the tuning table's midpoints, clamping the stickiness to each boundary's limit, and calls nothing out of line on most samples, so a quantized channel costs the same at any EDO and in any scale: every quantized row takes about 300–350 ns.
- Pre/Directional costs the same as Post/Directional: its round modes play the latched note's neighbour, with no second lookup.
- `nearestAllowedNote` runs only when a latch seeds or crosses a threshold, most often in 120-EDO chromatic with an LFO, and `boundNote` only for a Pre neighbour past the range window.

## Calls per `process()`

Measured 2026-12-07 on an AMD Ryzen 9 7950X while other apps ran on the desktop, with each channel's shift still moving it 1 V rather than one period of the tuning.

| Scenario | `nearestAllowedNote` | `boundNote` |
|---|---:|---:|
| Post/Directional, LFO, 7-note or 12-EDO chromatic | 0.01 | 0 |
| Post/Directional, LFO, 120-EDO chromatic | 0.13 | 0 |
| Post/Directional, held or seq | 0–0.01 | 0 |
| Post/Nearest | 0.01 | 0 |
| Pre/Directional | 0.01 | 0 |
| Pre/Nearest | 0.01 | 0 |

## Cost per call

Measured 2026-12-07 on an AMD Ryzen 9 7950X while other apps ran on the desktop, with each channel's shift still moving it 1 V rather than one period of the tuning, over 2 million calls with random inputs within ±2 octaves.

| N, 7-note scale | `nearestAllowedNote` | `boundNote` |
|---|---:|---:|
| 12 | 27.8 ns | 11.9 ns |
| 31 | 33.5 ns | 12.1 ns |
| 53 | 35.5 ns | 12.1 ns |
| 120 | 39.4 ns | 12.0 ns |

- `nearestAllowedNote` searches the period's notes, counted from the table's pitch origin, in O(log n): 32–43 ns with a chromatic scale, from 12- to 120-EDO.
- `boundNote`'s time includes converting the input to a note; the latch calls it only past the range window, after checking the window inline.
- `knobToSec`, a `powf`, takes 3.4 ns; `process()` runs it only when a slew knob moves.
