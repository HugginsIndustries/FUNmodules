#pragma once
// Randomizer: each knob's Randomize settings, as plain data the menus write and the module reads, the step that bounces
// off a knob's range, each knob's chance draw, and the generator they draw from, so any module can randomize its own
// knobs through it (Features shared through the core in docs/design.md). Rack-free and Jansson-free: the settings'
// patch keys are in SettingsJson, and the module reads its knobs into RandomizedKnobs and writes them back.
#include "QuantaSettings.hpp"
#include "TuningTable.hpp"
#include <cstdint>

namespace hi { namespace dsp {

// One knob's Randomize section (Randomize per knob in docs/design.md), by Randomize defaults: unticked, so a randomize
// changes nothing until a knob is ticked, with its Amount and Chance at 100%.
struct KnobRandomize {
    bool  on = false;             // "Please randomize me :)": an unticked knob never randomizes
    float amount = 1.f;           // 0 to 1, times the amount the knob is given
    float chance = 1.f;           // 0 to 1, times the chance the knob is given
    float min = 0.f;              // its range, min ≤ max, in the knob's stored unit within its travel, or an offset's in
    float max = 1.f;              // periods of the tuning, so a tuning change keeps its share of the period
    KnobRandomize() {}
    KnobRandomize(float lo, float hi) : min(lo), max(hi) {}
};

// A kind of knob's travel, in its stored unit.
struct KnobTravel {
    float min;
    float max;
};
const KnobTravel kSlewTravel = {0.f, 1.f};       // a slew knob's travel, which glide::knobToSec maps to its time
const KnobTravel kOffsetTravel = {-10.f, 10.f};  // an offset knob's volts
const KnobTravel kShapeTravel = {-1.f, 1.f};     // a rise or fall shape

// How far an offset's range reaches each way by default, in periods of the tuning (Randomize defaults in
// docs/design.md): ±24 steps in 12-EDO and ±26 in Bohlen-Pierce.
const float kOffsetRangePeriods = 2.f;

// The rise and fall shapes' places in KnobRandomizeSettings::shapes and RandomizedKnobs::shapes.
const int kRiseShape = 0;
const int kFallShape = 1;
const int kShapeCount = 2;

// The Randomize sections of a module's 16 slew knobs, 16 offset knobs and two shapes, by Randomize defaults: a
// slew's and a shape's range is its whole travel, and an offset's ±2 periods of the tuning, which keeps its share of
// the period across a tuning change, as the offset knobs keep theirs (Randomize ranges in docs/design.md).
struct KnobRandomizeSettings {
    KnobRandomize slews[kChannelCount];      // "rndSlewOn", "rndSlewAmount", "rndSlewChance", "rndSlewMin", "rndSlewMax"
    KnobRandomize offsets[kChannelCount];    // "rndOffsetOn" … "rndOffsetChance", "rndOffsetMinPeriods" and
                                             // "rndOffsetMaxPeriods"
    KnobRandomize shapes[kShapeCount];       // "rndShapeOn" … "rndShapeMax", rise then fall
    KnobRandomizeSettings();
};

// Gives channel `from`'s slew and offset knobs' Randomize sections to channel `to`'s, both counted from 0, as
// "Apply all settings to ▸" does (Copy a channel in docs/design.md).
inline void copyChannelRandomize(KnobRandomizeSettings& s, int from, int to) {
    s.slews[to] = s.slews[from];
    s.offsets[to] = s.offsets[from];
}

// The values of the knobs a randomize moves, as the module reads them from its knobs and writes them back: each
// slew's travel, each offset's volts, and the rise and fall shapes.
struct RandomizedKnobs {
    float slews[kChannelCount];
    float offsets[kChannelCount];
    float shapes[kShapeCount];
};

// The step of Steps bounce off the range in docs/design.md, for a knob at `value` with the range [min, max], given
// `amount` from 0 to 1 and a uniform draw `u` in [0, 1): the value moves into the range first, then by
// (2u - 1) × amount × (max - min), and a step past an end comes back off it. A step is never wider than the range,
// so one bounce lands inside it, and at an amount of 1 the result is a fresh pick anywhere in the range.
float bounceStep(float value, float min, float max, float amount, double u);

// An offset range's ends in whole steps of the tuning `t`: its periods times the tuning's notes, rounded, and limited
// to the whole steps the knob plays within its travel.
struct StepRange {
    int lo;
    int hi;
};
StepRange offsetStepRange(float minPeriods, float maxPeriods, const TuningTable& t);

// An offset knob's step in whole steps of the tuning `t`, counted as the knob counts them (offsetSteps): its volts in
// steps, bounced within half a step past each end of its range in steps and rounded, so at an amount of 1 every step
// of the range comes up equally often, and returned in volts.
float bounceOffsetSteps(float volts, float minPeriods, float maxPeriods, const TuningTable& t, float amount, double u);

// Draws a module's randomize events: each knob's chance and step, from its own generator, xoroshiro128+
// (https://prng.di.unimi.it/), exactly as Rack's rack::random::Xoroshiro128Plus, since core code can't include Rack.
// The module seeds it from Rack's random numbers, and the core tests from a fixed seed. Not thread-safe: PolyQuanta
// draws from it in process() and in onRandomize, which Rack runs under the engine's exclusive lock.
class Randomizer {
public:
    // Seeds the generator, then runs it once, as Rack's seed does, since a bad seed gives a bad first result.
    void seed(uint64_t s0, uint64_t s1);
    // The generator's next 64 bits, as Rack's operator() returns them.
    uint64_t next();
    // A uniform draw in [0, 1), from the top 53 bits.
    double uniform();
    // Whether knob `k` passes its chance draw, its Chance × `chance`: a draw below it passes, so 100% always does and
    // 0% never.
    bool passes(const KnobRandomize& k, float chance);

    // How an event draws each knob's chance: a trigger's, a clock's or the Auto timer's draws it, and PUSH ME skips
    // it (PUSH ME always randomizes in docs/design.md).
    enum Chance { DrawChance, SkipChance };

    // One randomize event over `knobs`: every ticked knob, through its chance draw unless `chance` skips it, takes its
    // step, up to its Amount × `amount` times its range's width, an offset's in whole steps of the playing tuning `t`.
    // Unticked knobs and those that fail their draw keep their values. Allocates nothing and takes no locks, so it
    // runs on the audio thread.
    void randomize(RandomizedKnobs& knobs, const KnobRandomizeSettings& s, float amount, Chance chance, const TuningTable& t);

    // Rack's Randomize: every ticked knob a fresh pick within its range, without chance, whatever its Amount, and
    // every other knob as it was (Rack's Randomize follows the ticks in docs/design.md).
    void pick(RandomizedKnobs& knobs, const KnobRandomizeSettings& s, const TuningTable& t);

private:
    // Moves every ticked knob that fires: `amount` times each knob's own Amount, or `amount` alone without
    // `knobAmounts`, and through each knob's chance draw unless `chance` skips it.
    void move(RandomizedKnobs& knobs, const KnobRandomizeSettings& s, float amount, bool knobAmounts, Chance chance,
              const TuningTable& t);
    uint64_t state[2] = {0, 0};
};

}} // namespace hi::dsp
