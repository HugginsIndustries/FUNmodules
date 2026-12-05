// Trajectory scenarios for the PolyQuanta per-channel latch (hi::dsp::QuantLatch).
//
// Shared by two programs:
//   - tests/harness/golden.cpp drives the real PolyQuanta::process() with these inputs and
//     writes tests/golden/latch_trajectories.txt (the goldens);
//   - tests/LatchTrajectoryTests.cpp (part of core_tests) feeds the same inputs to
//     hi::dsp::QuantLatch and compares against that file.
//
// The two programs are built with different float flags, so every input is made from
// integers (units of 2^-20 V) or exact float literals: both builds see bit-identical volts.
// No Rack or core dependencies; C++11 so the module harness can include it.
#pragma once
#include <cstdint>
#include <initializer_list>
#include <string>
#include <vector>

namespace pqgolden {

// One trajectory: a module configuration plus the quantizer input for every sample.
struct Scenario {
    std::string name;             // unique id: <group>/<Pre|Post>/<Dir|Nearest|Up|Down>
    std::string behavior;         // known behavior the group shows, in a few words (documentation only)
    int tuningMode = 0;           // 0 = EDO, 1 = TET
    int edo = 12;                 // EDO divisions (tuningMode 0)
    int tetSteps = 9;             // TET steps per period (tuningMode 1)
    float tetPeriodOct = 0.f;     // TET period in octaves (tuningMode 1)
    int root = 0;                 // root step
    bool useCustomScale = true;   // false = a patch saved without the key, which loads with it off: the mask is ignored and the quantizer is chromatic
    std::vector<uint8_t> mask;    // root-relative degree mask, size N
    int pos = 1;                  // 0 = Pre, 1 = Post
    int round = 0;                // quantRoundMode: 0 Directional, 1 Nearest, 2 Up, 3 Down
    float stick = 5.f;            // stickinessCents
    std::vector<float> in;        // quantizer input (yRel) per sample, volts
};

// Volts from an integer count of 2^-20 V: int->float is exact below 2^24 and the scale is
// a power of two, so the result is the same under any float flags.
inline float u20(int32_t k) { return (float)k * (1.f / 1048576.f); }

// Nearest 2^-20 V unit to a pitch given in millicents (integer arithmetic only).
inline int32_t mcToU20(int64_t milliCents) {
    const int64_t num = milliCents * 1048576;       // millicents * 2^20
    const int64_t den = 1200000;                    // millicents per volt
    return (int32_t)(num >= 0 ? (num + den / 2) / den : -((-num + den / 2) / den));
}

// Append n samples of a constant voltage.
inline void hold(std::vector<float>& in, float v, int n) { for (int i = 0; i < n; ++i) in.push_back(v); }

// Append n samples ramping linearly from k0 to k1 (2^-20 V units, both ends included).
inline void ramp(std::vector<float>& in, int32_t k0, int32_t k1, int n) {
    for (int i = 0; i < n; ++i) in.push_back(u20((int32_t)(k0 + (int64_t)(k1 - k0) * i / (n - 1))));
}

// Append n samples of a triangle wave centred on kc with amplitude ka (2^-20 V units),
// starting at its minimum; period in samples (even).
inline void tri(std::vector<float>& in, int32_t kc, int32_t ka, int period, int n) {
    const int half = period / 2;
    for (int i = 0; i < n; ++i) {
        const int p = i % period;
        const int up = (p < half) ? p : period - p;  // 0..half..0
        in.push_back(u20((int32_t)(kc - ka + (int64_t)2 * ka * up / half)));
    }
}

// Root-relative mask of size N with the listed degrees set.
inline std::vector<uint8_t> degMask(int N, std::initializer_list<int> degs) {
    std::vector<uint8_t> m((size_t)N, 0);
    for (int d : degs) m[(size_t)(((d % N) + N) % N)] = 1;
    return m;
}

// All scenarios, each group expanded over Pre/Post x the four round modes.
inline std::vector<Scenario> buildScenarios() {
    static const char* POS[2] = {"Pre", "Post"};
    static const char* RND[4] = {"Dir", "Nearest", "Up", "Down"};
    // Exact float values (round-trip literals): float(4/12), float(7/12), float(log2 1.5).
    const float E4 = 0.333333343f, G4 = 0.583333313f, ALPHA_PERIOD = 0.584962487f;
    const std::vector<uint8_t> major = degMask(12, {0, 2, 4, 5, 7, 9, 11});
    const std::vector<uint8_t> chromatic = std::vector<uint8_t>(12, 1);

    std::vector<Scenario> groups;
    auto add = [&](const char* name, const char* behavior) -> Scenario& {
        groups.push_back(Scenario()); groups.back().name = name; groups.back().behavior = behavior;
        return groups.back();
    };

    // Sequencer C4 E4 G4 C5 G4 E4 C4 at exact 12-TET volts, C major.
    {   Scenario& s = add("seq_cmajor", "sequencer notes play exactly, with no notes in between, in every mode");
        s.mask = major;
        for (float v : {0.f, E4, G4, 1.f, G4, E4, 0.f}) hold(s.in, v, 100); }

    // Held off-grid inputs, chromatic: +1c, +10c, -10c, +40c, each followed by C4.
    {   Scenario& s = add("held_chromatic", "held off-grid input: Nearest plays the nearest step, Up and Down the step above or below when the input is past it, Directional the step it moved towards, as each move is under half a step");
        s.mask = chromatic;
        hold(s.in, 0.f, 20);
        for (int mc : {1000, 10000, -10000, 40000}) { hold(s.in, u20(mcToU20(mc)), 50); hold(s.in, 0.f, 20); } }

    // Sparse scale, held: F4+20c, D#4 (off-scale, exact 0.25 V), A#4-20c, each followed by C4.
    // Pre Up/Down act like Nearest across whole-tone gaps: their nudge re-snaps back.
    {   Scenario& s = add("held_cmajor", "held input: Nearest and Pre play the nearest degree (Pre Up/Down snap back across whole-tone gaps); Post Up and Down the degree above or below; Post/Directional the nearest, as each move is a jump");
        s.mask = major;
        hold(s.in, 0.f, 20);
        for (float v : {u20(mcToU20(520000)), 0.25f, u20(mcToU20(980000))}) { hold(s.in, v, 50); hold(s.in, 0.f, 20); } }

    // Preset "Chord: Major 7" {0,4,7,11}: A4+20c, A4+50c, A4+90c, A#4+20c. The gaps either side
    // of the G4-B4 midpoint differ, and every input here is nearer B4.
    {   Scenario& s = add("chord_maj7", "uneven gaps: the nearest chord tone, B4, in every mode but Post/Down, which plays the tone below, G4");
        s.mask = degMask(12, {0, 4, 7, 11});
        hold(s.in, 0.f, 20);
        for (int mc : {920000, 950000, 990000, 1020000}) hold(s.in, u20(mcToU20(mc)), 50); }

    // Boundary chatter: C4+50c +-3c triangle, period 480 samples, 4800 samples. Directional
    // rounds up while the input rises and down while it falls, so it follows the wobble.
    for (int st : {0, 5, 20}) {
        Scenario& s = add(st == 0 ? "chatter_s0" : (st == 5 ? "chatter_s5" : "chatter_s20"),
                          st == 0 ? "no stickiness: the output follows the wobble"
                                  : "stickiness holds the note in Nearest, Up and Down; Directional follows the wobble");
        s.mask = chromatic; s.stick = (float)st;
        tri(s.in, mcToU20(50000), mcToU20(3000), 480, 4800); }

    // Whole-tone boundary chatter: C major, C#4 (the C-D midpoint) +-3c triangle, period 480
    // samples, 4800 samples.
    for (int st : {5, 20}) {
        Scenario& s = add(st == 5 ? "gap_chatter_s5" : "gap_chatter_s20", "stickiness holds the note at a whole-tone boundary; Post/Directional follows the wobble");
        s.mask = major; s.stick = (float)st;
        tri(s.in, mcToU20(100000), mcToU20(3000), 480, 4800); }

    // Octave-sized jumps in 120-EDO chromatic: 0, 1 V, -0.75 V, 1.5 V, 0 (exact floats, whole steps).
    {   Scenario& s = add("jump_edo120", "large jumps land in one sample");
        s.edo = 120; s.mask = std::vector<uint8_t>(120, 1);
        for (float v : {0.f, 1.f, -0.75f, 1.5f, 0.f}) hold(s.in, v, 50); }

    // Very slow rises from E4+10c towards F4 in C major (a semitone gap, so Pre's nudge reaches F4):
    // a ramp whose per-sample change alternates 1 and 2 units of 2^-20 V, either side of 1e-6 V like
    // a 0.01 Hz triangle of about 2.4 Vpp after float rounding; then steps of 400 units every 64
    // samples, like an input updated at control rate; then 2400 samples (50 ms) held.
    {   Scenario& s = add("slow_rise", "very slow and stepped rises: Directional keeps F4 while the input rises, then E4 10 ms after it stops");
        s.mask = major;
        int32_t k = mcToU20(410000);
        for (int i = 0; i < 480; ++i) { k += (i % 2) ? 2 : 1; s.in.push_back(u20(k)); }
        for (int st = 0; st < 16; ++st) { k += 400; hold(s.in, u20(k), 64); }
        hold(s.in, u20(k), 2400); }

    // Settling, chromatic: C4, then C4+10c (travel: under half a step) held past the 10 ms direction
    // hold, back to C4, then C4+60c (a jump: over half a step).
    {   Scenario& s = add("held_settle", "Directional keeps the next step for 10 ms after travel stops, then the nearest; a jump settles at once");
        s.mask = chromatic;
        hold(s.in, 0.f, 20);
        hold(s.in, u20(mcToU20(10000)), 1000);
        hold(s.in, 0.f, 1000);
        hold(s.in, u20(mcToU20(60000)), 600); }

    // Every note cleared ("Clear All Notes"): the quantizer rounds to the nearest EDO step, and Pre's
    // nudges move that one step.
    {   Scenario& s = add("cleared_mask", "no allowed notes: Post rounds to the nearest step in every mode; Pre's Up, Down and Directional nudge it one step");
        s.mask = std::vector<uint8_t>(12, 0);
        ramp(s.in, mcToU20(-120000), mcToU20(1320000), 2400);
        ramp(s.in, mcToU20(1320000), mcToU20(-120000), 2400); }

    // 7-note MOS sweeps, -0.1 V -> 1.1 V -> -0.1 V, with gaps of different sizes. Degrees are
    // generateCycle(53,31,7) and generateCycle(120,71,7).
    {   Scenario& s = add("mos53_sweep", "slow sweep, uneven gaps: each degree in turn, switching past the midpoints plus the stickiness");
        s.edo = 53; s.mask = degMask(53, {0, 9, 18, 27, 31, 40, 49});
        ramp(s.in, mcToU20(-120000), mcToU20(1320000), 2400);
        ramp(s.in, mcToU20(1320000), mcToU20(-120000), 2400); }
    {   Scenario& s = add("mos120_sweep", "slow sweep, uneven gaps: each degree in turn, switching past the midpoints plus the stickiness");
        s.edo = 120; s.mask = degMask(120, {0, 22, 44, 66, 71, 93, 115});
        ramp(s.in, mcToU20(-120000), mcToU20(1320000), 2400);
        ramp(s.in, mcToU20(1320000), mcToU20(-120000), 2400); }

    // TET Carlos Alpha (9 steps of log2 1.5) with a 5-note mask, stickiness 20c, sweep over
    // a period and a half and back.
    {   Scenario& s = add("tet_alpha_sweep", "TET sweep, 5-note mask: stickiness in cents in Pre and Post");
        s.tuningMode = 1; s.tetSteps = 9; s.tetPeriodOct = ALPHA_PERIOD; s.stick = 20.f;
        s.mask = degMask(9, {0, 2, 4, 5, 7});
        ramp(s.in, mcToU20(-60000), mcToU20(1050000), 2400);
        ramp(s.in, mcToU20(1050000), mcToU20(-60000), 2400); }

    // Patches saved without "useCustomScale" load with it off: the mask is ignored, so the
    // quantizer is chromatic, with the same latch.
    for (int st : {0, 5, 20}) {
        Scenario& s = add(st == 0 ? "legacy_chatter_s0" : (st == 5 ? "legacy_chatter_s5" : "legacy_chatter_s20"), "useCustomScale off: chromatic, same latch");
        s.useCustomScale = false; s.mask = chromatic; s.stick = (float)st;
        tri(s.in, mcToU20(50000), mcToU20(3000), 480, 4800); }
    {   Scenario& s = add("legacy_sweep", "useCustomScale off: chromatic, same latch");
        s.useCustomScale = false; s.mask = chromatic;
        ramp(s.in, mcToU20(-120000), mcToU20(1320000), 2400);
        ramp(s.in, mcToU20(1320000), mcToU20(-120000), 2400); }
    // Carlos Alpha step is 78c; +-15c around the first boundary (39c) stays inside 20c stickiness.
    {   Scenario& s = add("legacy_tet_alpha_chatter_s20", "useCustomScale off: +-15c around a TET boundary stays inside 20c stickiness");
        s.useCustomScale = false; s.tuningMode = 1; s.tetSteps = 9; s.tetPeriodOct = ALPHA_PERIOD;
        s.stick = 20.f; s.mask = std::vector<uint8_t>(9, 1);
        tri(s.in, mcToU20(39000), mcToU20(15000), 480, 4800); }

    // Expand every group over Pre/Post x round modes.
    std::vector<Scenario> out;
    for (const Scenario& g : groups)
        for (int pos = 0; pos < 2; ++pos)
            for (int rm = 0; rm < 4; ++rm) {
                Scenario s = g;
                s.pos = pos; s.round = rm;
                s.name = g.name + "/" + POS[pos] + "/" + RND[rm];
                out.push_back(s);
            }
    return out;
}

} // namespace pqgolden
