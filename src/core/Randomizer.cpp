#include "Randomizer.hpp"
#include <cmath>

namespace hi { namespace dsp {

KnobRandomizeSettings::KnobRandomizeSettings() {
    for (int c = 0; c < kChannelCount; ++c) {
        slews[c] = KnobRandomize(kSlewTravel.min, kSlewTravel.max);
        offsets[c] = KnobRandomize(-kOffsetRangePeriods, kOffsetRangePeriods);
    }
    for (int k = 0; k < kShapeCount; ++k) shapes[k] = KnobRandomize(kShapeTravel.min, kShapeTravel.max);
}

namespace {

double clampTo(double x, double lo, double hi) { return x < lo ? lo : (x > hi ? hi : x); }

// The bounce in double: `x` into [lo, hi], moved by (2u - 1) × amount × (hi - lo), and reflected off the end it
// passes, which one reflection always undoes, since the move is never wider than the range. The last clamp only keeps
// a rounding at an end inside.
double bounce(double x, double lo, double hi, double amount, double u) {
    amount = clampTo(amount, 0.0, 1.0);
    x = clampTo(x, lo, hi);
    x += (2.0 * u - 1.0) * amount * (hi - lo);
    if (x > hi) x = 2.0 * hi - x;
    else if (x < lo) x = 2.0 * lo - x;
    return clampTo(x, lo, hi);
}

} // namespace

float bounceStep(float value, float min, float max, float amount, double u) {
    return (float)bounce(value, min, max, amount, u);
}

StepRange offsetStepRange(float minPeriods, float maxPeriods, const TuningTable& t) {
    const float spo = stepsPerOctave(t);
    const int travelLo = offsetSteps(kOffsetTravel.min, spo), travelHi = offsetSteps(kOffsetTravel.max, spo);
    const double notes = t.size();
    const int lo = (int)std::lround(minPeriods * notes), hi = (int)std::lround(maxPeriods * notes);
    return {(int)clampTo(lo, travelLo, travelHi), (int)clampTo(hi, travelLo, travelHi)};
}

float bounceOffsetSteps(float volts, float minPeriods, float maxPeriods, const TuningTable& t, float amount, double u) {
    const float spo = stepsPerOctave(t);
    const StepRange r = offsetStepRange(minPeriods, maxPeriods, t);
    const double steps = clampTo(std::round(bounce((double)volts * spo, r.lo - 0.5, r.hi + 0.5, amount, u)), r.lo, r.hi);
    return (float)clampTo(steps / spo, kOffsetTravel.min, kOffsetTravel.max);   // the travel's end plays its step
}

void Randomizer::seed(uint64_t s0, uint64_t s1) {
    state[0] = s0;
    state[1] = s1;
    next();
}

// Rack's Xoroshiro128Plus::operator(), in the Rack SDK's include/random.hpp: xoroshiro128+ with the shifts 55, 14 and 36.
uint64_t Randomizer::next() {
    const uint64_t s0 = state[0];
    uint64_t s1 = state[1];
    const uint64_t result = s0 + s1;
    s1 ^= s0;
    state[0] = ((s0 << 55) | (s0 >> 9)) ^ s1 ^ (s1 << 14);
    state[1] = (s1 << 36) | (s1 >> 28);
    return result;
}

double Randomizer::uniform() { return (double)(next() >> 11) * (1.0 / 9007199254740992.0); }

bool Randomizer::passes(const KnobRandomize& k, float chance) { return uniform() < (double)k.chance * chance; }

void Randomizer::randomize(RandomizedKnobs& knobs, const KnobRandomizeSettings& s, float amount, Chance chance,
                           const TuningTable& t) {
    move(knobs, s, amount, true, chance, t);
}

void Randomizer::pick(RandomizedKnobs& knobs, const KnobRandomizeSettings& s, const TuningTable& t) {
    move(knobs, s, 1.f, false, SkipChance, t);
}

// Each channel's slew, then its offset, then the rise and fall shapes, each drawing its chance before its step, so a
// seed draws the same events every run.
void Randomizer::move(RandomizedKnobs& knobs, const KnobRandomizeSettings& s, float amount, bool knobAmounts,
                      Chance chance, const TuningTable& t) {
    auto fires = [this, chance](const KnobRandomize& k) { return k.on && (chance == SkipChance || passes(k, 1.f)); };
    auto amountOf = [amount, knobAmounts](const KnobRandomize& k) { return knobAmounts ? amount * k.amount : amount; };
    for (int c = 0; c < kChannelCount; ++c) {
        const KnobRandomize& slew = s.slews[c];
        if (fires(slew)) knobs.slews[c] = bounceStep(knobs.slews[c], slew.min, slew.max, amountOf(slew), uniform());
        const KnobRandomize& offset = s.offsets[c];
        if (fires(offset))
            knobs.offsets[c] = bounceOffsetSteps(knobs.offsets[c], offset.min, offset.max, t, amountOf(offset), uniform());
    }
    for (int k = 0; k < kShapeCount; ++k) {
        const KnobRandomize& shape = s.shapes[k];
        if (fires(shape)) knobs.shapes[k] = bounceStep(knobs.shapes[k], shape.min, shape.max, amountOf(shape), uniform());
    }
}

}} // namespace hi::dsp
