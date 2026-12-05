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

Measured 2026-12-05 on an AMD Ryzen 9 7950X.

| Scenario | ns/sample | % of budget |
|---|---:|---:|
| Quantize off (slew and offset only) | 340 | 1.6% |
| 12-EDO chromatic, LFO | 722 | 3.5% |
| 12-EDO major, LFO | 775 | 3.7% |
| 12-EDO major, LFO, Post/Nearest | 726 | 3.5% |
| 12-EDO major, LFO, Pre/Directional | 982 | 4.7% |
| 12-EDO major, held | 713 | 3.4% |
| 31-EDO 7-note, LFO | 1,132 | 5.4% |
| 53-EDO 7-note, LFO | 1,543 | 7.4% |
| 120-EDO 7-note, LFO | 3,028 | 14.5% |
| 120-EDO 7-note, LFO, Post/Nearest | 2,378 | 11.4% |
| 120-EDO 7-note, LFO, Pre/Directional | 4,859 | 23.3% |
| 120-EDO 7-note, LFO, Pre/Nearest | 2,414 | 11.6% |
| 120-EDO 7-note, LFO, slew off | 2,937 | 14.1% |
| 120-EDO 7-note, held | 2,253 | 10.8% |
| 120-EDO 7-note, seq | 2,293 | 11.0% |
| 120-EDO chromatic, LFO | 753 | 3.6% |

- Each quantized channel looks up the allowed steps either side of its latched step on every sample, and Post's Up, Down and Directional look up one more when they play a neighbour, so the cost grows with the size of the scale's gaps in steps. Chromatic scales stay cheap at any N.
- At 120-EDO with a 7-note scale, `nextAllowedStep` takes most of the time in Post and in Pre/Nearest: 32–40 calls per sample at about 55 ns each.
- Pre/Directional also re-snaps its nudges: about 8 more `snapEDO` calls per sample on values off the scale, at about 300 ns each at 120-EDO with a 7-note scale, which cost more than its `nextAllowedStep` calls.
- `nearestAllowedStep` runs only when a latch re-seeds or switches.

## Calls per `process()`

Measured 2026-12-05.

| Scenario | `nearestAllowedStep` | `nextAllowedStep` | `isAllowedStep` | `snapEDO` |
|---|---:|---:|---:|---:|
| Post/Directional, LFO (any N) | 0–0.1 | 40–46 | 16 | 16 |
| Post/Directional, held or seq | 0 | 32 | 16 | 16 |
| Post/Nearest | 0 | 32 | 16 | 16 |
| Pre/Directional | 0 | 32 | 16 | 24 |
| Pre/Nearest | 0 | 32 | 16 | 16 |

## Cost per call

Measured 2026-12-05 on an AMD Ryzen 9 7950X, over 2 million calls with random inputs within ±2 octaves.

| N, 7-note scale | `nearestAllowedStep` | `nextAllowedStep` | `snapEDO` |
|---|---:|---:|---:|
| 12 | 48 ns | 11 ns | 26 ns |
| 31 | 180 ns | 24 ns | 76 ns |
| 53 | 331 ns | 30 ns | 130 ns |
| 120 | 810 ns | 55 ns | 298 ns |

- With a chromatic scale, each of these takes about 4–5 ns at any N.
- `isAllowedStep` takes about 3.4 ns, and `knobToSec`, a `powf`, 3.4 ns.
