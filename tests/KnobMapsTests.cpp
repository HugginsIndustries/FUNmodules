// Unit tests for hi::dsp's knob maps in KnobMaps.hpp, which process() and the knobs' displays share: the Global slew's
// attenuverter gain, the Global offset's Range offset, and the Randomize time's free-mode taper and sync-mode clock
// ratios.
#include "../src/core/KnobMaps.hpp"
#include <cmath>
#include <cstdio>
#include <string>

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    if (!ok) { std::fprintf(stderr, "  Knob map test failed: %s\n", what.c_str()); ++failures; }
}

// The gain runs from -10 at 0 to 10 at 1, with unity exactly 1 at 0.55, and a knob or gain past its ends reads as the
// end.
void testAttenuverterGain() {
    using namespace hi::dsp::attenuverter;
    // The knob read at run time, as the engine reads it, so a build that fuses the gain's multiply and add is checked on
    // its own arithmetic rather than on a value the compiler worked out
    volatile float unity = 0.55f;
    check(rawToGain(0.f) == -10.f && rawToGain(1.f) == 10.f, "the knob's ends are -10 and 10");
    check(rawToGain(unity) == 1.f && gainToRaw(1.f) == 0.55f, "unity gain is exactly 1, at 0.55");
    check(gainToRaw(-10.f) == 0.f && gainToRaw(10.f) == 1.f, "-10 and 10 are the knob's ends");
    check(rawToGain(-0.5f) == -10.f && rawToGain(1.5f) == 10.f, "a knob past its ends reads as the end");
    check(gainToRaw(-20.f) == 0.f && gainToRaw(20.f) == 1.f, "a gain past -10 or 10 sets the knob's end");
}

// The Range offset plays the knob's volts within ±5 V, and the limit past it.
void testRangeOffset() {
    using hi::dsp::rangeOffsetVolts;
    check(rangeOffsetVolts(2.5f) == 2.5f && rangeOffsetVolts(-5.f) == -5.f && rangeOffsetVolts(5.f) == 5.f, "within ±5 V the knob's volts play");
    check(rangeOffsetVolts(8.f) == 5.f && rangeOffsetVolts(-10.f) == -5.f, "past ±5 V the limit plays");
}

// The free-mode taper runs from 1 ms at 0 to 10000 s at 1, on a log scale, and secToRaw undoes it, holding a time past
// either end at the end.
void testRandomizeTaper() {
    using namespace hi::dsp::rndtime;
    check(std::fabs(rawToSec(0.f) - 0.001f) < 1e-7f && std::fabs(rawToSec(1.f) - 10000.f) < 0.01f, "the knob's ends are 1 ms and 10000 s");
    check(std::fabs(rawToSec(0.5f) - std::sqrt(10.f)) < 1e-4f, "the middle is the log scale's middle, 10^0.5 s");
    check(rawToSec(-1.f) == rawToSec(0.f) && rawToSec(2.f) == rawToSec(1.f), "a knob past its ends reads as the end");
    bool roundTrip = true;
    for (int i = 0; i <= 100; ++i) roundTrip = roundTrip && std::fabs(secToRaw(rawToSec(i / 100.f)) - i / 100.f) < 1e-5f;
    check(roundTrip, "secToRaw undoes rawToSec across the knob");
    check(secToRaw(0.f) == 0.f && std::fabs(secToRaw(1e6f) - 1.f) < 1e-6f, "a time past 1 ms or 10000 s sets the knob's end");
}

// The sync-mode knob has 127 ratios, ÷64 through ÷2, 1× and ×2 through ×64, each of which rawOf finds again, and rawOf
// reads a factor of 1 as 1× and one past 64 as ÷64 or ×64.
void testRandomizeRatios() {
    using namespace hi::dsp::rndtime;
    check(ratioAt(0).divide == 64 && ratioAt(0).multiply == 1, "the knob's start is ÷64");
    check(ratioAt(kUnity).divide == 1 && ratioAt(kUnity).multiply == 1, "the middle is 1×");
    check(ratioAt(2 * kUnity).divide == 1 && ratioAt(2 * kUnity).multiply == 64, "the knob's end is ×64");
    bool everyRatio = true;
    for (int index = 0; index <= 2 * kUnity; ++index) {
        const Ratio r = ratioAt(index);
        everyRatio = everyRatio && (r.divide == 1 || r.multiply == 1) && indexOf(rawOf(r)) == index;
    }
    check(everyRatio, "every index's ratio has one factor of 1, and rawOf finds its index again");
    check(indexOf(0.f) == 0 && indexOf(1.f) == 2 * kUnity && indexOf(-1.f) == 0 && indexOf(2.f) == 2 * kUnity,
          "the knob's ends, and past them, are the first and last ratios");
    check(rawOf(Ratio{100, 1}) == rawOf(Ratio{64, 1}) && rawOf(Ratio{1, 100}) == rawOf(Ratio{1, 64}), "a factor past 64 reads as 64");
    check(indexOf(rawOf(Ratio{1, 1})) == kUnity, "a factor of 1 is 1×");
}

} // namespace

namespace pqtests {

int run_knob_maps_tests() {
    testAttenuverterGain();
    testRangeOffset();
    testRandomizeTaper();
    testRandomizeRatios();
    if (failures) std::fprintf(stderr, "Knob map tests FAILED: %d check(s)\n", failures);
    return failures ? 1 : 0;
}

} // namespace pqtests
