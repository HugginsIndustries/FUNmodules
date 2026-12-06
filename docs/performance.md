# FUNmodules Performance

PolyQuanta's current CPU use with 16 channels. Each figure gives the date and machine it was measured on, and a new measurement replaces the old one.

## How it's measured

- `make -C tests/harness run` runs the benchmark pinned to core 4, and the call counter. The harness compiles the real `src/PolyQuanta.cpp` with the plugin's flags and links the SDK's `libRack`.
- The sample rate is 48 kHz, so the budget is 20,833 ns per sample.
- Each figure is the median of 3 invocations of the benchmark. Each invocation reports the best of 3 runs of 192,000 samples, minus its measured harness overhead of 2–3 ns.
- Settings: Post, Directional, stickiness 5¢, slew on with each channel's knob at a 0.2 ms glide, and 16 channels, unless a row says otherwise. 0.2 ms is the glide every knob at 0 gave before a knob at 0 meant no glide, so older measurements compare.
- Inputs: "LFO" is a different slow sine per channel, about ±1.2 V; "held" is exact scale notes; "seq" is a new random scale note every 250 ms.
- "7-note" is 12-EDO major, or in other EDOs a 7-note MOS scale from `findBestGenerator(N, 7)`.

## Time per sample

Measured 2026-12-06 on an AMD Ryzen 9 7950X.

| Scenario | ns/sample | % of budget |
|---|---:|---:|
| Quantize off (slew and offset only) | 191 | 0.9% |
| 12-EDO chromatic, LFO | 349 | 1.7% |
| 12-EDO major, LFO | 347 | 1.7% |
| 12-EDO major, LFO, Post/Nearest | 339 | 1.6% |
| 12-EDO major, LFO, Pre/Directional | 349 | 1.7% |
| 12-EDO major, held | 343 | 1.6% |
| 31-EDO 7-note, LFO | 348 | 1.7% |
| 53-EDO 7-note, LFO | 349 | 1.7% |
| 120-EDO 7-note, LFO | 349 | 1.7% |
| 120-EDO 7-note, LFO, Post/Nearest | 340 | 1.6% |
| 120-EDO 7-note, LFO, Pre/Directional | 349 | 1.7% |
| 120-EDO 7-note, LFO, Pre/Nearest | 335 | 1.6% |
| 120-EDO 7-note, LFO, slew off | 318 | 1.5% |
| 120-EDO 7-note, held | 346 | 1.7% |
| 120-EDO 7-note, seq | 345 | 1.7% |
| 120-EDO chromatic, LFO | 368 | 1.8% |

- The latch compares its input in cents with the tuning table's midpoints, clamping the stickiness to each boundary's limit, and calls nothing out of line on most samples, so a quantized channel costs the same at any EDO and in any scale: every quantized row takes 300–370 ns.
- Pre/Directional costs the same as Post/Directional: its round modes play the latched note's neighbour instead of re-snapping a nudge.
- `nearestAllowedNote` runs only when a latch seeds or crosses a threshold, most often in 120-EDO chromatic with an LFO, and `boundNote` only for a Pre neighbour past the range limit.

## Calls per `process()`

Measured 2026-12-06.

| Scenario | `nearestAllowedNote` | `boundNote` |
|---|---:|---:|
| Post/Directional, LFO, 7-note or 12-EDO chromatic | 0.01 | 0 |
| Post/Directional, LFO, 120-EDO chromatic | 0.13 | 0 |
| Post/Directional, held or seq | 0–0.01 | 0 |
| Post/Nearest | 0.01 | 0 |
| Pre/Directional | 0.01 | 0 |
| Pre/Nearest | 0.01 | 0 |

## Cost per call

Measured 2026-12-06 on an AMD Ryzen 9 7950X, over 2 million calls with random inputs within ±2 octaves.

| N, 7-note scale | `nearestAllowedNote` | `boundNote` |
|---|---:|---:|
| 12 | 27.9 ns | 12.0 ns |
| 31 | 33.7 ns | 12.2 ns |
| 53 | 35.6 ns | 12.2 ns |
| 120 | 39.5 ns | 12.2 ns |

- `nearestAllowedNote` searches the period's notes, counted from the table's pitch origin, in O(log n): 32–44 ns with a chromatic scale, from 12- to 120-EDO.
- `boundNote`'s time includes converting the input to a note; the latch calls it only past the range limit, after checking the limit inline.
- `knobToSec`, a `powf`, takes 3.4 ns; `process()` runs it only when a slew knob moves.
