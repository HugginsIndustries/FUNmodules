# FUNmodules Performance

PolyQuanta's current CPU use with its 8 channels. Each figure gives the date and machine it was measured on, and a new measurement replaces the old one.

## How it's measured

- `make -C tests/harness run` runs the benchmark pinned to core 4, and the call counter, in the harness that `docs/dev-setup.md` describes.
- The sample rate is 48 kHz, so the budget is 20,833 ns per sample.
- Each figure is the median of 3 invocations of the benchmark, unless its section's Measured line says otherwise. Each invocation reports the best of 3 runs of 192,000 samples, minus its measured harness overhead of 2–3 ns, and for the MOD row also the overhead of writing its CV.
- Settings: Post, Directional, stickiness 5¢, every STRENGTH knob at 100%, each channel's rise and fall TIME knobs at 0.2 ms/oct and its CURVE knobs at 0, its vibrato Rate at 0 and both slew options off, Constant time included, which a new module has on, 8 channels from one poly cable in POLY IN, and no MOD jack patched, unless a row says otherwise. At a CURVE of 0 the slew takes no `pow`, and a settled channel's slew does nothing.
- Inputs: "LFO" is a different slow sine per channel, 1.2 V in amplitude around a centre from -0.8 to -0.1 V, so together they span about -2.0 to +1.1 V; "held" is exact scale notes; "seq" is a new random scale note every 250 ms, and "fast seq" one every 5 ms, each raising its channel's CHANGE gate; "offsets" sets every channel's STEP knob 1 to 4 steps up or down; "MOD" patches MOD 1–8 and MOD ALL with 16-channel cables, each channel a fixed voltage from -0.3 to 0.3 V plus a 0.7 Hz sine of 0.2 V they share, so every knob of every channel moves on every sample, by a few percent of its travel.
- "From IN 1–8" feeds the same 8 inputs through 8 mono cables, one in each channel's own IN, in place of POLY IN.
- "7-note" is 12-EDO major, or in other EDOs a 7-note MOS scale from `findBestGenerator(N, 7)`.

## Time per sample

Measured 2026-12-13 on an AMD Ryzen 9 7950X while other apps ran on the desktop, VCV Rack among them, each figure the median of 30 invocations, alternated with invocations of the build before the reference pitch, which adds its shift to each channel's note: every row ran within 5 ns of that build, and the two MOD rows 8 and 16 ns faster, which is code layout (inferred).

| Scenario | ns/sample | % of budget |
|---|---:|---:|
| Quantize strength 0% (slew and offset only) | 114 | 0.5% |
| 12-EDO chromatic, LFO | 168 | 0.8% |
| 12-EDO major, LFO | 167 | 0.8% |
| 12-EDO major, LFO, Post/Nearest | 165 | 0.8% |
| 12-EDO major, LFO, Pre/Directional | 162 | 0.8% |
| 12-EDO major, held | 152 | 0.7% |
| 31-EDO 7-note, LFO | 168 | 0.8% |
| 53-EDO 7-note, LFO | 168 | 0.8% |
| 120-EDO 7-note, LFO | 168 | 0.8% |
| 120-EDO 7-note, LFO, Post/Nearest | 164 | 0.8% |
| 120-EDO 7-note, LFO, Pre/Directional | 161 | 0.8% |
| 120-EDO 7-note, LFO, Pre/Nearest | 153 | 0.7% |
| 120-EDO 7-note, LFO, TIME knobs at 0 | 161 | 0.8% |
| 120-EDO 7-note, held | 151 | 0.7% |
| 120-EDO 7-note, seq | 155 | 0.7% |
| 120-EDO chromatic, LFO | 180 | 0.9% |
| 5-limit just major, LFO, offsets | 246 | 1.2% |
| 12-EDO major, seq, 200 ms/oct slews, curves ±0.5 | 281 | 1.3% |
| 12-EDO major, seq, 200 ms/oct slews, curves fully left | 285 | 1.4% |
| 12-EDO major, fast seq | 171 | 0.8% |
| 12-EDO major, LFO, every channel's vibrato at 5 Hz | 209 | 1.0% |
| 12-EDO major, LFO, Pre/Directional, every channel's vibrato at 5 Hz | 203 | 1.0% |
| 12-EDO major, LFO, every channel's vibrato at 5 Hz, its shape knobs turned | 204 | 1.0% |
| 12-EDO major, LFO, every channel's vibrato at 5 Hz, its Depth 1 step of the scale | 228 | 1.1% |
| 12-EDO major, LFO, every channel's Constant time on, as in a new module | 162 | 0.8% |
| 12-EDO major, seq, 200 ms/oct slews, curves ±0.5, every channel's Every note on | 327 | 1.6% |
| 12-EDO major, seq, 200 ms slews, curves ±0.5, every channel's Constant time on | 177 | 0.8% |
| 12-EDO major, seq, 200 ms slews, curves ±0.5, Pre/Directional, every channel's Constant time on | 177 | 0.8% |
| 12-EDO major, seq, 200 ms slews, curves ±0.5, both slew options on | 231 | 1.1% |
| 12-EDO major, LFO, every channel's vibrato at 5 Hz, MOD moving every knob of every channel | 507 | 2.4% |
| 12-EDO major, seq, 200 ms slews, curves ±0.5, every channel's Constant time on, MOD moving every knob of every channel | 523 | 2.5% |
| Quantize strength 0%, from IN 1–8 | 113 | 0.5% |
| 12-EDO major, LFO, from IN 1–8 | 167 | 0.8% |
| 12-EDO major, LFO, Pre/Directional, from IN 1–8 | 161 | 0.8% |
| 120-EDO 7-note, LFO, from IN 1–8 | 167 | 0.8% |

- Each row ran 17–38 ns slower than the build before each channel's knobs and its CHANGE gates, in 30 invocations of each alternated on 2026-12-11: 170 against 137 ns for 12-EDO major with LFOs, and 108 against 91 ns at 0% strength. `process()` copies each channel's 16 knobs into the engine on every sample, and the engine reads them for each channel, where that build read a slew and an offset knob a channel.
  - The note-change detector and the CHANGE jacks' pulses take about 5–10 ns of it: their branch alone, with 1 ms triggers, ran 2–15 ns slower than the build before them, in 2 alternated invocations each (measured 2026-12-11), and the knobs the rest (inferred).
  - Each CURVE knob's power, `shapePower`, is cached with its Constant time curve and recomputed only when the knob moves: working it out for each channel on every sample, an out-of-line call that itself calls `fminf` and `fmaxf`, made every row 50–60 ns slower (measured 2026-12-11, 2 invocations each).
- The build with 16 channels took about twice as long as the 8-channel build before each channel's knobs, alternated with it on 2026-12-11: 285 against 146 ns for 12-EDO major with LFOs, and 179 against 98 ns at 0% strength.
- 8 mono cables in IN 1–8 cost within 2 ns of one poly cable in POLY IN, which `routeChannelInputs` reads each sample.
- A figure dated before 2026-12-11 below was measured with 16 channels, and is kept for the choice it settled.
- The latch compares its input in cents with the tuning table's midpoints, clamping the stickiness to each boundary's limit, and calls nothing out of line on most samples, so a quantized channel costs the same at any EDO and in any scale: every quantized row with its CURVE knobs at 0, the vibrato and the slew options off takes about 150–180 ns, but for offsets in an unequal tuning.
- Pre runs 5–11 ns faster than Post: 162 against 167 ns with Directional in 12-EDO, and 153 against 164 ns with Nearest in 120-EDO.
- `hi::dsp::clamp` compiles to calls to `fminf` and `fmaxf` under the plugin's flags, so the engine reads each channel's strength as its STRENGTH knob limits it, within 0–1, rather than limiting it on every channel's pass.
  - Limiting each channel's strength on every channel's pass cost 54–68 ns a sample on the quantized rows with the shapes at 0, against the same build without that limit, both blending as the engine does (measured 2026-12-08, 5 alternated invocations each).
- A channel at 0% quantize strength skips the latch: 114 ns with every channel at 0%, against 167 ns at 100%.
- Offsets that move every channel through an unequal tuning's notes add about 80 ns, a search of a period's notes for each channel with an offset: 246 ns in 5-limit just against 167 ns for 12-EDO major. With no offset set, or in an equal tuning, the move makes no call.
- A CURVE other than 0 takes two `pow`s for each moving channel: with every channel moving most of the time at 200 ms/oct, 281 ns with the curves at ±0.5 and 285 ns fully left.
- A new scale note on every channel every 5 ms, each raising its CHANGE gate, takes 171 ns, 19 ns more than held notes in 12-EDO major: the latch's move to each new note, and its gate, which each note drops for 1 ms and raises again, since 5 ms is shorter than its 200 ms (inferred).
- Each channel's vibrato adds about 5 ns while on: with every channel's at 5 Hz and its shape knobs at their defaults, 209 ns in Post and 203 ns in Pre, 41–42 ns more than off. A channel's vibrato costs nothing measurable while off: with the vibrato's code taken out of the chain, Post ran 15 ns slower and Pre 12 ns faster than the same build with it, which is code layout rather than work (measured 2026-12-08 on the Ryzen 9 7950X; inferred as layout).
  - The shapes made it about 20 ns slower at their defaults than the build before them: 212 against 192 ns in Post and 200 against 178 ns in Pre, in 30 invocations of each alternated on 2026-12-11 on the Ryzen 9 7950X, for Offset's placing of the wave and the depth's taper and side, worked out on every sample (inferred).
  - RATE's taper costs nothing measurable, since each channel's rate is worked out only when the value it plays moves: the vibrato rows of a build without it, against the same build before the shapes on 2026-12-11 on the Ryzen 9 7950X, were within 1 ns of the shapes' build, at 211 and 201 ns.
  - The rows without the vibrato ran from 9 ns faster to 6 ns slower than the build before the shapes, in the same 30 alternated invocations on 2026-12-11 on the Ryzen 9 7950X, though none plays a vibrato: code layout (inferred).
  - With every shape knob turned, a triangle climbing for 30% of each cycle, Offset at 0.5, a 0.5 s Swell and 20% Drift, it takes 204 ns, less than the defaults' sine.
  - Depth in steps, at 1 step of the scale on every channel, takes 228 ns, 19 ns more than in cents: each channel works out its depth again only when its note, its steps or the tuning change, which adds 0.01 calls of `nearestAllowedNote` a sample with the LFOs. The build before the MOD inputs, alternated with it, ran 216 against 212 ns, though with no MOD jack patched both run the same work, so most of the 18 ns is code layout (inferred).
- The slew options:
  - A new module's slew, with Constant time on, costs about what the follower does when its input moves slower than a jump and passes straight through: 162 against 167 ns with the LFOs.
  - With every channel gliding most of the time at 200 ms, the curves at ±0.5, Every note adds about 45 ns, 327 against 281 ns: a second latch while the slew is behind, on the every-note table. Each glide's landing is kept until the scale latch's note, the target, the stickiness or the round mode changes, since working it out on every sample called `nearestAllowedNote` 8.5 times a sample and cost about 190 ns with 16 channels (measured 2026-12-09 on a build that did, one invocation).
  - Constant time, gliding the same, takes no `pow`: 177 ns against the follower's 281, and 177 ns in Pre. With Every note too, 231 ns.
- With 16 channels and both slew options off (measured 2026-12-09), every row ran within 7 ns of a build without the options, or faster, but the shapes at ±0.5 and fully left, 9–12 ns slower, which is code layout rather than work (inferred). Builds that left out parts of the options, each in 10 invocations alternated with one without them, showed it:
  - Without the Every note branch, Quantize → Slew, which never runs it, ran about 10 ns faster than with it, level with the build without the options.
  - The options' branches in the loop made the rows 2–16 ns slower. Hinting them cold with `__builtin_expect`, which moves their code out of the loop's hot path, brought most rows within 5 ns, leaving the rest as above.
  - The Post latch's round mode, shared with Every note's path, is a helper with internal linkage, since under the plugin's `-fPIC` a helper with external linkage isn't inlined, which cost about 13 ns.
  - Telling when Every note last ran on a channel by the latch's count of calls, rather than by a flag the engine checks for every channel on every sample, kept the rows 2–9 ns nearer the build without the options.
- The MOD inputs:
  - With no MOD jack patched, `process()` reads none and the engine adds nothing, so every row ran within -2 to +14 ns of the build before the MOD inputs, most within 5, and offsets and Depth in steps 14 and 11 ns slower, which is code layout, since no row runs the MOD work (inferred).
  - Working out every knob's CV on every sample, without that skip, cost 35–50 ns on every row with nothing patched, and 86–98 ns with each knob's limit written as comparisons, which GCC compiles to branches that keep it from vectorizing the 128 sums, where `std::min` and `std::max` vectorize (measured 2026-12-11, 10 alternated invocations each).
  - With every MOD input moving every knob of every channel on every sample and the vibrato at 5 Hz, a sample takes 507 ns, against 209 ns on the build before the MOD inputs, whose jacks do nothing, and 209 ns on this build with no MOD jack patched: about 45 ns for the sums, 80 ns for the 24 TIME and RATE `powf`s, 115 ns for the 16 CURVE knobs' `shapePower` and Constant time `expm1`, worked out again whenever the value they play moves, and 70 ns for the follower's `pow` once CV moves a curve off 0, which a curve turned by hand costs too (inferred from builds that worked the TIME, RATE and CURVE knobs out every 32 samples, 330 ns, or ignored the curves' CV, 336 ns, against 519 ns for the same row, in 10 alternated invocations each on 2026-12-11 on the Ryzen 9 7950X).
  - With Constant time gliding on curves at ±0.5 most of the time, and every MOD input moving every knob of every channel, its TIME and CURVE knobs included, mid-glide, a sample takes 523 ns, the costliest case measured, against 175 ns on the build before the MOD inputs and 177 ns on this build with no MOD jack patched: the CV adds 346 ns there, 48 ns more than on the vibrato row.
- `nearestAllowedNote` runs only when a latch seeds or crosses a threshold, most often with a new note on every channel every 5 ms, 0.23 times a sample, and next in 120-EDO chromatic with an LFO.

## Calls per `process()`

Measured 2026-12-13 on an AMD Ryzen 9 7950X while other apps ran on the desktop.

| Scenario | `nearestAllowedNote` |
|---|---:|
| Post/Directional, LFO, 7-note or 12-EDO chromatic | 0–0.01 |
| Post/Directional, LFO, 120-EDO chromatic | 0.05 |
| Post/Directional, held or seq | 0 |
| Post/Nearest | 0 |
| Pre/Directional | 0 |
| Pre/Nearest | 0 |
| Offsets in 5-limit just, shaped slews, or the vibrato on | 0 |
| The vibrato on, its Depth 1 step of the scale | 0.01 |
| Seq with shaped slews, Every note on, with or without Constant time | 0.01 |
| Seq with shaped slews, or the LFOs, Constant time on | 0 |
| Post/Directional, fast seq | 0.23 |
| From IN 1–8 | 0 |

## Cost per call

Measured 2026-12-13 on an AMD Ryzen 9 7950X while other apps ran on the desktop, VCV Rack among them, each figure the median of 30 invocations, over 2 million calls with random inputs within ±2 octaves.

| N, 7-note scale | `nearestAllowedNote` |
|---|---:|
| 12 | 27.4 ns |
| 31 | 33.1 ns |
| 53 | 35.0 ns |
| 120 | 38.7 ns |

- `nearestAllowedNote` searches the period's notes, counted from the table's pitch origin, in O(log n): 31–43 ns with a chromatic scale, from 12- to 120-EDO.
- `knobToSec`, a `powf`, takes 3.4 ns; the engine runs it only when the value a TIME knob plays moves, by its knob or MOD CV.
