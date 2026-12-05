# FUNmodules Performance

PolyQuanta's current CPU use with 16 channels. Each figure gives the date and machine it was measured on, and a new measurement replaces the old one.

## How it's measured

- `make -C tests/harness run` runs the benchmark pinned to core 4, and the call counter. The harness compiles the real `src/PolyQuanta.cpp` with the plugin's flags and links the SDK's `libRack`.
- The sample rate is 48 kHz, so the budget is 20,833 ns per sample. Each figure is the best of 3 runs of 192,000 samples, minus 2.2 ns of harness overhead.
- Settings: Post, Directional, stickiness 5¢, slew on with every knob at 0, and 16 channels, unless a row says otherwise.
- Inputs: "LFO" is a different slow sine per channel, about ±1.2 V; "held" is exact scale notes; "seq" is a new random scale note every 250 ms.
- "7-note" is 12-EDO major, or in other EDOs a 7-note MOS scale from `findBestGenerator(N, 7)`.

## Time per sample

Measured 2026-12-04 on an AMD Ryzen 9 7950X.

| Scenario | ns/sample | % of budget |
|---|---:|---:|
| Quantize off (slew and offset only) | 597 | 2.9% |
| 12-EDO chromatic, LFO | 1,076 | 5.2% |
| 12-EDO major, LFO | 1,701 | 8.2% |
| 12-EDO major, LFO, Post/Nearest | 1,538 | 7.4% |
| 12-EDO major, LFO, Pre/Directional | 1,587 | 7.6% |
| 12-EDO major, held | 1,276 | 6.1% |
| 31-EDO 7-note, LFO | 4,076 | 19.6% |
| 53-EDO 7-note, LFO | 6,876 | 33.0% |
| 120-EDO 7-note, LFO | 15,701 | 75.4% |
| 120-EDO 7-note, LFO, Post/Nearest | 14,795 | 71.0% |
| 120-EDO 7-note, LFO, Pre/Directional | 15,169 | 72.8% |
| 120-EDO 7-note, LFO, Pre/Nearest | 24,931 | 119.7% |
| 120-EDO 7-note, LFO, slew off | 15,440 | 74.1% |
| 120-EDO 7-note, held | 7,662 | 36.8% |
| 120-EDO 7-note, seq | 8,110 | 38.9% |
| 120-EDO chromatic, LFO | 1,061 | 5.1% |

- The cost grows with N times the share of input positions whose rounded step is outside the scale, so chromatic scales stay cheap at any N.
- At 120-EDO with a 7-note scale, `nearestAllowedStep` takes most of the time: 16 calls per sample at about 811 ns each.

## Calls per `process()`

Measured 2026-12-04.

| Scenario | `nearestAllowedStep` | `nextAllowedStep` | `isAllowedStep` | `snapEDO` |
|---|---:|---:|---:|---:|
| Post/Directional, LFO (any N) | 16 | 48 | 16 | 16 |
| Post/Directional, held or seq | 16 | 39 | 16 | 16 |
| Post/Nearest | 16 | 32 | 16 | 16 |
| Pre/Directional | 16 | 0 | 16 | 24 |
| Pre/Nearest | 32 | 0 | 16 | 16 |

## Cost per call

Measured 2026-12-04 on an AMD Ryzen 9 7950X, over 2 million calls with random inputs within ±2 octaves.

| N, 7-note scale | `nearestAllowedStep` | `nextAllowedStep` | `snapEDO` |
|---|---:|---:|---:|
| 12 | 48 ns | 11 ns | 27 ns |
| 31 | 181 ns | 24 ns | 76 ns |
| 53 | 331 ns | 30 ns | 130 ns |
| 120 | 812 ns | 55 ns | 295 ns |

- With a chromatic scale, each of these takes about 4–8 ns at any N.
- `isAllowedStep` takes about 3.4 ns, and `knobToSec`, a `powf`, 5.6 ns.
