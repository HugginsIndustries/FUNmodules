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
| Quantize off (slew and offset only) | 198 | 1.0% |
| 12-EDO chromatic, LFO | 433 | 2.1% |
| 12-EDO major, LFO | 429 | 2.1% |
| 12-EDO major, LFO, Post/Nearest | 409 | 2.0% |
| 12-EDO major, LFO, Pre/Directional | 503 | 2.4% |
| 12-EDO major, held | 399 | 1.9% |
| 31-EDO 7-note, LFO | 430 | 2.1% |
| 53-EDO 7-note, LFO | 430 | 2.1% |
| 120-EDO 7-note, LFO | 432 | 2.1% |
| 120-EDO 7-note, LFO, Post/Nearest | 410 | 2.0% |
| 120-EDO 7-note, LFO, Pre/Directional | 507 | 2.4% |
| 120-EDO 7-note, LFO, Pre/Nearest | 401 | 1.9% |
| 120-EDO 7-note, LFO, slew off | 393 | 1.9% |
| 120-EDO 7-note, held | 407 | 2.0% |
| 120-EDO 7-note, seq | 412 | 2.0% |
| 120-EDO chromatic, LFO | 452 | 2.2% |

- The quantizer's step lookups read its tuning table in O(1), so a quantized channel costs the same at any EDO and in any scale: every quantized row takes 390–510 ns.
- Pre/Directional also re-snaps its nudges: about 8 more `snapEDO` calls per sample, at about 16 ns each.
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
| 12 | 8.9 ns | 2.4 ns | 15.8 ns |
| 31 | 6.4 ns | 2.4 ns | 17.5 ns |
| 53 | 5.4 ns | 2.4 ns | 16.8 ns |
| 120 | 4.6 ns | 2.4 ns | 16.2 ns |

- With a chromatic scale, `nearestAllowedStep` and `nextAllowedStep` take about 2.4 ns and `snapEDO` about 4 ns at any N.
- `isAllowedStep` takes about 2.4 ns, and `knobToSec`, a `powf`, 3.4 ns; `process()` runs it only when a slew knob moves.
