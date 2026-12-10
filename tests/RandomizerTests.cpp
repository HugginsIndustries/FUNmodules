// The randomizer (src/core/Randomizer.hpp), from fixed seeds: the bouncing step spreads a knob evenly over its range
// at every Amount and never steps further than the Amount allows, a knob outside its range lands inside it, an offset
// range's whole steps come up equally often, each knob's chance passes at its rate, and an event moves only ticked
// knobs, PUSH ME's at any Chance (Steps bounce off the range, Randomize per knob and PUSH ME always randomizes in
// docs/design.md).
#include "../src/core/Randomizer.hpp"
#include "../src/core/TuningTable.hpp"
#include "TuningLookups.hpp"
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    if (!ok) { std::fprintf(stderr, "  Randomizer test failed: %s\n", what.c_str()); ++failures; }
}

std::string pct(double share) {
    char text[32];
    std::snprintf(text, sizeof text, "%.2f%%", share * 100.0);
    return text;
}

// An equal tuning of `n` steps per period of `periodOct` octaves, every note in its scale.
hi::dsp::TuningTable equalTuning(int n, double periodOct = 1.0) { return hi::dsp::makeEqualTable(n, 1200.0 * periodOct, nullptr, 0, 0); }

hi::dsp::Randomizer seeded() {
    hi::dsp::Randomizer r;
    r.seed(0x0123456789abcdefull, 0xfedcba9876543210ull);
    return r;
}

// The generator is Rack's xoroshiro128+, with its shifts of 55, 14 and 36 and its run once after seeding: its first
// outputs after this seed, worked out by a separate implementation of the algorithm.
void testGeneratorSequence() {
    hi::dsp::Randomizer r = seeded();
    const uint64_t expected[] = {0xf78091a2b3c4ea18ull, 0xa2c55b7be0125d67ull, 0x7c6d01f000fa97b9ull, 0x92de53f80ea0d16dull};
    bool same = true;
    for (uint64_t e : expected) same = same && r.next() == e;
    check(same, "the generator gives xoroshiro128+'s outputs, as Rack's Xoroshiro128Plus does, after the same seed");
    hi::dsp::Randomizer u = seeded();
    bool inRange = true;
    for (int i = 0; i < 100000; ++i) { const double x = u.uniform(); inRange = inRange && x >= 0.0 && x < 1.0; }
    check(inRange, "every uniform draw is in [0, 1)");
}

// A knob walked by 2,000,000 steps within a range of 0.2 to 0.7 spends an even share of its time in each twentieth of
// it, within 0.75 points of 5%, at 100%, 50% and 10% Amount, its ends included, and no step moves it further than the
// Amount × the range's width.
void testSpreadAtEveryAmount() {
    const float lo = 0.2f, hi = 0.7f;
    const int bins = 20, steps = 2000000;
    for (float amount : {1.f, 0.5f, 0.1f}) {
        hi::dsp::Randomizer r = seeded();
        std::vector<long> count(bins, 0);
        float value = 0.45f;
        double widest = 0.0;
        for (int i = 0; i < steps; ++i) {
            const float next = hi::dsp::bounceStep(value, lo, hi, amount, r.uniform());
            widest = std::fmax(widest, std::fabs((double)next - value));
            value = next;
            int bin = (int)((value - lo) / (hi - lo) * bins);
            if (bin == bins) bin = bins - 1;
            ++count[(size_t)bin];
        }
        const std::string at = "at " + pct(amount) + " Amount: ";
        for (int b = 0; b < bins; ++b) {
            const double share = (double)count[(size_t)b] / steps;
            check(std::fabs(share - 1.0 / bins) < 0.0075, at + "twentieth " + std::to_string(b + 1) + " of the range holds " + pct(share) + ", not about 5%");
        }
        check(widest <= amount * (hi - lo) * (1.0 + 1e-6), at + "no step is wider than the Amount × the range's width");
    }
}

// A knob outside its range lands inside it after one step, from either side at any draw, and a range whose min equals
// its max holds the knob on it, in the knob's unit and in an offset's whole steps.
void testOutsideAndEmptyRanges() {
    bool inside = true;
    for (float start : {-0.5f, 0.05f, 0.95f, 3.f})
        for (double u : {0.0, 0.25, 0.5, 0.999999})
            for (float amount : {0.f, 0.1f, 1.f}) {
                const float v = hi::dsp::bounceStep(start, 0.2f, 0.4f, amount, u);
                inside = inside && v >= 0.2f && v <= 0.4f;
            }
    check(inside, "a knob outside its range lands inside it after one step, at every Amount");
    bool held = true;
    for (float start : {-0.5f, 0.3f, 0.95f})
        for (double u : {0.0, 0.5, 0.999999}) held = held && hi::dsp::bounceStep(start, 0.3f, 0.3f, 1.f, u) == 0.3f;
    check(held, "a range whose min equals its max holds the knob on it");
    const hi::dsp::TuningTable t = equalTuning(12);
    const float spo = 12.f;
    bool heldStep = true;
    for (float start : {-2.f, 0.25f, 5.f})
        for (double u : {0.0, 0.5, 0.999999})
            heldStep = heldStep && hi::dsp::offsetSteps(hi::dsp::bounceOffsetSteps(start, 0.25f, 0.25f, t, 1.f, u), spo) == 3;
    check(heldStep, "an offset range of one step, 3 steps of 12-EDO, holds the knob on that step");
    bool insideSteps = true;
    for (float start : {-9.f, 9.f})
        for (double u : {0.0, 0.5, 0.999999}) {
            const int s = hi::dsp::offsetSteps(hi::dsp::bounceOffsetSteps(start, -3.f / 12.f, 4.f / 12.f, t, 0.1f, u), spo);
            insideSteps = insideSteps && s >= -3 && s <= 4;
        }
    check(insideSteps, "an offset outside its range lands on one of its steps after one step");
}

// At 100% Amount every whole step of an offset range comes up equally often, its two ends too, within 4% of an even
// share over 160,000 picks, and each pick is a whole step: in 12-EDO from -3 to +4 steps, in Bohlen-Pierce, 13 steps a
// tritave, from -5 to +7 steps, and in Otonal 8–16, an unequal tuning of 8 notes an octave, from -3 to +4 of its
// average steps. At 50% a walk stays on whole steps within the range.
void testWholeStepsEquallyOften() {
    struct Case { const char* name; hi::dsp::TuningTable table; int lo, hi; };
    for (const Case& c : {Case{"12-EDO", equalTuning(12), -3, 4}, Case{"Bohlen-Pierce", equalTuning(13, std::log2(3.0)), -5, 7},
                          Case{"Otonal 8–16", hi::dsp::unequalTable(pqtests::builtIn("Otonal 8–16"), 0, nullptr, 0), -3, 4}}) {
        hi::dsp::Randomizer r = seeded();
        const hi::dsp::TuningTable& t = c.table;
        const float spo = hi::dsp::stepsPerOctave(t);
        const int n = c.hi - c.lo + 1, picks = 160000;
        std::vector<long> count((size_t)n, 0);
        const float minPeriods = (float)c.lo / t.size(), maxPeriods = (float)c.hi / t.size();
        bool whole = true;
        float volts = 0.f;
        for (int i = 0; i < picks; ++i) {
            volts = hi::dsp::bounceOffsetSteps(volts, minPeriods, maxPeriods, t, 1.f, r.uniform());
            const double steps = (double)volts * spo;
            whole = whole && std::fabs(steps - std::round(steps)) < 1e-3;
            const int s = hi::dsp::offsetSteps(volts, spo);
            if (s >= c.lo && s <= c.hi) ++count[(size_t)(s - c.lo)];
            else whole = false;
        }
        check(whole, std::string(c.name) + ": every pick is a whole step within the range");
        for (int s = c.lo; s <= c.hi; ++s) {
            const double share = (double)count[(size_t)(s - c.lo)] / picks;
            check(std::fabs(share * n - 1.0) < 0.04, std::string(c.name) + ": step " + std::to_string(s) + " comes up " + pct(share) +
                                                          " of the time, not 1 in " + std::to_string(n));
        }
        bool walk = true;
        for (int i = 0; i < 20000; ++i) {
            volts = hi::dsp::bounceOffsetSteps(volts, minPeriods, maxPeriods, t, 0.5f, r.uniform());
            const double steps = (double)volts * spo;
            const int s = hi::dsp::offsetSteps(volts, spo);
            walk = walk && std::fabs(steps - std::round(steps)) < 1e-3 && s >= c.lo && s <= c.hi;
        }
        check(walk, std::string(c.name) + ": at 50% Amount every step lands on a whole step within the range");
    }
}

// Below 100% Amount an offset's walk still spends an even share of its time on each whole step of its range, its two
// ends too, within 10% of an even share over 2,000,000 steps, at 50% and 10% Amount, from -3 to +4 steps of 12-EDO.
void testWholeStepsSpreadAtEveryAmount() {
    const hi::dsp::TuningTable t = equalTuning(12);
    const int lo = -3, hi = 4, n = hi - lo + 1, steps = 2000000;
    for (float amount : {0.5f, 0.1f}) {
        hi::dsp::Randomizer r = seeded();
        std::vector<long> count((size_t)n, 0);
        float volts = 0.f;
        for (int i = 0; i < steps; ++i) {
            volts = hi::dsp::bounceOffsetSteps(volts, (float)lo / 12.f, (float)hi / 12.f, t, amount, r.uniform());
            const int s = hi::dsp::offsetSteps(volts, 12.f);
            if (s >= lo && s <= hi) ++count[(size_t)(s - lo)];
        }
        for (int s = lo; s <= hi; ++s) {
            const double share = (double)count[(size_t)(s - lo)] / steps;
            check(std::fabs(share * n - 1.0) < 0.1, "at " + pct(amount) + " Amount, step " + std::to_string(s) + " holds " + pct(share) +
                                                         " of the walk, not 1 in " + std::to_string(n));
        }
    }
}

// A knob passes its chance draw at its Chance × the chance it's given, within a point over 100,000 draws; 100% always
// passes and 0% never does.
void testChanceRates() {
    struct Case { float knob, given; };
    for (const Case& c : {Case{0.3f, 1.f}, Case{1.f, 0.5f}, Case{0.5f, 0.5f}, Case{1.f, 1.f}, Case{0.f, 1.f}, Case{1.f, 0.f}}) {
        hi::dsp::Randomizer r = seeded();
        hi::dsp::KnobRandomize k;
        k.chance = c.knob;
        const int draws = 100000;
        int passed = 0;
        for (int i = 0; i < draws; ++i) passed += r.passes(k, c.given) ? 1 : 0;
        const double rate = (double)passed / draws, want = (double)c.knob * c.given;
        const bool exact = want == 0.0 || want == 1.0;
        check(exact ? rate == want : std::fabs(rate - want) < 0.01,
              "a Chance of " + pct(c.knob) + " given " + pct(c.given) + " passes " + pct(rate) + " of draws, not " + pct(want));
    }
}

// Knob values in the middle of every default range.
hi::dsp::RandomizedKnobs middleKnobs() {
    hi::dsp::RandomizedKnobs v;
    for (int c = 0; c < hi::dsp::kChannelCount; ++c) { v.slews[c] = 0.5f; v.offsets[c] = 0.f; }
    for (int k = 0; k < hi::dsp::kShapeCount; ++k) v.shapes[k] = 0.f;
    return v;
}

// Calls `each(moved, ticked, name)` for every knob, whether its value differs between `a` and `b` and whether `s`
// ticks it.
template <typename Each>
void forEachKnob(const hi::dsp::RandomizedKnobs& a, const hi::dsp::RandomizedKnobs& b, const hi::dsp::KnobRandomizeSettings& s, Each each) {
    for (int c = 0; c < hi::dsp::kChannelCount; ++c) {
        each(a.slews[c] != b.slews[c], s.slews[c].on, "channel " + std::to_string(c + 1) + "'s slew");
        each(a.offsets[c] != b.offsets[c], s.offsets[c].on, "channel " + std::to_string(c + 1) + "'s offset");
    }
    for (int k = 0; k < hi::dsp::kShapeCount; ++k) each(a.shapes[k] != b.shapes[k], s.shapes[k].on, k == 0 ? "the rise shape" : "the fall shape");
}

// Over 20 events, every Chance at 0% and every third knob unticked: a trigger's event, which draws each knob's chance,
// moves no knob; PUSH ME's, which skips it, moves every ticked knob and no unticked one; a ticked knob at 0% Amount
// stays; and Rack's Randomize moves every ticked knob, its Amount at 0% included, and no unticked one, each within its
// range.
void testEvents() {
    hi::dsp::KnobRandomizeSettings s;
    int i = 0;
    auto set = [&i](hi::dsp::KnobRandomize& k) { k.chance = 0.f; k.on = (i++ % 3) != 0; };
    for (int c = 0; c < hi::dsp::kChannelCount; ++c) { set(s.slews[c]); set(s.offsets[c]); }
    for (int k = 0; k < hi::dsp::kShapeCount; ++k) set(s.shapes[k]);
    const hi::dsp::TuningTable t = equalTuning(12);
    const float spo = 12.f;

    hi::dsp::Randomizer r = seeded();
    const hi::dsp::RandomizedKnobs start = middleKnobs();
    hi::dsp::RandomizedKnobs v = start;
    for (int e = 0; e < 20; ++e) r.randomize(v, s, 1.f, hi::dsp::Randomizer::DrawChance, t);
    forEachKnob(start, v, s, [](bool moved, bool, const std::string& name) {
        check(!moved, name + " doesn't move on a trigger at 0% Chance");
    });

    auto everyTickedMoves = [&](const char* what, void (*event)(hi::dsp::Randomizer&, hi::dsp::RandomizedKnobs&, const hi::dsp::KnobRandomizeSettings&)) {
        std::vector<bool> movedOnce(34, false), movedUnticked(34, false);
        hi::dsp::RandomizedKnobs w = start;
        for (int e = 0; e < 20; ++e) {
            const hi::dsp::RandomizedKnobs before = w;
            event(r, w, s);
            int n = 0;
            forEachKnob(before, w, s, [&](bool moved, bool ticked, const std::string&) {
                if (moved) (ticked ? movedOnce : movedUnticked)[(size_t)n] = true;
                ++n;
            });
        }
        int n = 0;
        forEachKnob(start, w, s, [&](bool, bool ticked, const std::string& name) {
            check(ticked ? (bool)movedOnce[(size_t)n] : !movedUnticked[(size_t)n],
                  name + (ticked ? " moves" : " never moves") + " on " + what + (ticked ? "" : ", unticked"));
            ++n;
        });
    };
    everyTickedMoves("PUSH ME at 0% Chance", [](hi::dsp::Randomizer& g, hi::dsp::RandomizedKnobs& w, const hi::dsp::KnobRandomizeSettings& st) {
        g.randomize(w, st, 1.f, hi::dsp::Randomizer::SkipChance, equalTuning(12));
    });

    hi::dsp::KnobRandomizeSettings still = s;
    for (int c = 0; c < hi::dsp::kChannelCount; ++c) { still.slews[c].amount = 0.f; still.offsets[c].amount = 0.f; }
    for (int k = 0; k < hi::dsp::kShapeCount; ++k) still.shapes[k].amount = 0.f;
    hi::dsp::RandomizedKnobs held = start;
    for (int e = 0; e < 20; ++e) r.randomize(held, still, 1.f, hi::dsp::Randomizer::SkipChance, t);
    forEachKnob(start, held, still, [](bool moved, bool, const std::string& name) {
        check(!moved, name + " stays at 0% Amount");
    });

    s = still;
    everyTickedMoves("Rack's Randomize at 0% Amount", [](hi::dsp::Randomizer& g, hi::dsp::RandomizedKnobs& w, const hi::dsp::KnobRandomizeSettings& st) {
        g.pick(w, st, equalTuning(12));
    });
    hi::dsp::RandomizedKnobs outside = start;
    for (int c = 0; c < hi::dsp::kChannelCount; ++c) {
        s.slews[c].min = 0.6f; s.slews[c].max = 0.7f;
        s.offsets[c].min = 3.f / 12.f; s.offsets[c].max = 5.f / 12.f;
    }
    r.pick(outside, s, t);
    for (int c = 0; c < hi::dsp::kChannelCount; ++c) {
        if (s.slews[c].on) check(outside.slews[c] >= 0.6f && outside.slews[c] <= 0.7f, "Rack's Randomize puts channel " + std::to_string(c + 1) + "'s slew within its range");
        const int steps = hi::dsp::offsetSteps(outside.offsets[c], spo);
        if (s.offsets[c].on) check(steps >= 3 && steps <= 5, "Rack's Randomize puts channel " + std::to_string(c + 1) + "'s offset on a step of its range");
    }
}

// A new module's Randomize sections are Randomize defaults: unticked, so PUSH ME's event and Rack's Randomize move no
// knob, with Amount and Chance at 100%, a slew's and a shape's
// whole travel, and an offset's ±2 periods: ±24 steps in 12-EDO, ±26 in Bohlen-Pierce, ±16 in Otonal 8–16, an unequal
// tuning of 8 notes an octave, and in a tuning of 5 steps a period of 6 octaves the knob's whole ±10 V, ±8 steps. A range
// keeps its share of the period across a tuning change, so 0 to +7 steps of 12-EDO is 0 to +8 steps of Bohlen-Pierce,
// 7/12 of 13 rounded, 0 to +11 of 19-EDO and 0 to +5 of Otonal 8–16.
void testDefaults() {
    const hi::dsp::KnobRandomizeSettings s;
    bool ok = true;
    for (int c = 0; c < hi::dsp::kChannelCount; ++c) {
        ok = ok && !s.slews[c].on && s.slews[c].amount == 1.f && s.slews[c].chance == 1.f && s.slews[c].min == 0.f && s.slews[c].max == 1.f;
        ok = ok && !s.offsets[c].on && s.offsets[c].amount == 1.f && s.offsets[c].chance == 1.f && s.offsets[c].min == -2.f &&
             s.offsets[c].max == 2.f;
    }
    for (int k = 0; k < hi::dsp::kShapeCount; ++k)
        ok = ok && !s.shapes[k].on && s.shapes[k].amount == 1.f && s.shapes[k].chance == 1.f && s.shapes[k].min == -1.f && s.shapes[k].max == 1.f;
    check(ok, "a new module's Randomize sections are unticked, at 100% over their default ranges");
    hi::dsp::Randomizer r = seeded();
    const hi::dsp::RandomizedKnobs start = middleKnobs();
    hi::dsp::RandomizedKnobs v = start;
    for (int e = 0; e < 10; ++e) {
        r.randomize(v, s, 1.f, hi::dsp::Randomizer::SkipChance, equalTuning(12));
        r.pick(v, s, equalTuning(12));
    }
    forEachKnob(start, v, s, [](bool moved, bool, const std::string& name) {
        check(!moved, name + " doesn't move on a new module's PUSH ME or Rack's Randomize");
    });
    struct Case { const char* name; hi::dsp::TuningTable table; float minPeriods, maxPeriods; int lo, hi; };
    const hi::dsp::TuningTable bp = equalTuning(13, std::log2(3.0));
    const hi::dsp::TuningTable otonal = hi::dsp::unequalTable(pqtests::builtIn("Otonal 8–16"), 0, nullptr, 0);
    for (const Case& c : {Case{"12-EDO's default", equalTuning(12), -2.f, 2.f, -24, 24},
                          Case{"Bohlen-Pierce's default", bp, -2.f, 2.f, -26, 26},
                          Case{"a 6-octave period's default", equalTuning(5, 6.0), -2.f, 2.f, -8, 8},
                          Case{"0 to +7 steps of 12-EDO in Bohlen-Pierce", bp, 0.f, 7.f / 12.f, 0, 8},
                          Case{"0 to +7 steps of 12-EDO in 19-EDO", equalTuning(19), 0.f, 7.f / 12.f, 0, 11},
                          Case{"Otonal 8–16's default", otonal, -2.f, 2.f, -16, 16},
                          Case{"0 to +7 steps of 12-EDO in Otonal 8–16", otonal, 0.f, 7.f / 12.f, 0, 5}}) {
        const hi::dsp::StepRange r = hi::dsp::offsetStepRange(c.minPeriods, c.maxPeriods, c.table);
        check(r.lo == c.lo && r.hi == c.hi, std::string(c.name) + " runs from " + std::to_string(r.lo) + " to " + std::to_string(r.hi) +
                                                " steps, not " + std::to_string(c.lo) + " to " + std::to_string(c.hi));
    }
}

} // namespace

namespace pqtests {
// Returns 0 when every randomizer test passes.
int run_randomizer_tests() {
    failures = 0;
    testGeneratorSequence();
    testSpreadAtEveryAmount();
    testOutsideAndEmptyRanges();
    testWholeStepsEquallyOften();
    testWholeStepsSpreadAtEveryAmount();
    testChanceRates();
    testEvents();
    testDefaults();
    if (failures) std::fprintf(stderr, "Randomizer tests FAILED: %d check(s)\n", failures);
    return failures ? 1 : 0;
}
}
