// The global strip's arrows (StripSteps): the tunings TUNING's arrows stop at, in the Tuning menu's order, where each
// arrow goes from a tuning on the list and from one off it, ROOT's and SCALE's steps, every list wrapping at its ends,
// when ROOT's and SCALE's arrows are greyed, and Rack's Randomize's picks of a tuning, a root and a scale. module_check checks the arrows' clicks through the module.
#include "../src/core/StripSteps.hpp"
#include <cstdio>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    if (!ok) { std::fprintf(stderr, "  Strip steps test failed: %s\n", what.c_str()); ++failures; }
}

using hi::music::TuningStop;

// A stop as a test names it: its EDO, or its preset's name.
std::string stopName(const TuningStop& s) {
    if (s.mode == hi::dsp::kTuningNonOctave) return s.nonOctave->name;
    if (s.mode == hi::dsp::kTuningUnequal) return s.unequal->name;
    return std::to_string(s.edo) + "-EDO";
}

hi::dsp::TuningSettings edo(int e) {
    hi::dsp::TuningSettings t;
    t.edo = e;
    return t;
}

hi::dsp::TuningSettings unequal(const hi::dsp::UnequalTuning& u) {
    hi::dsp::TuningSettings t;
    t.tuningMode = hi::dsp::kTuningUnequal;
    t.unequal = u;
    return t;
}

std::vector<uint8_t> maskOf(int N, std::initializer_list<int> steps) {
    std::vector<uint8_t> mask((size_t)N, 0);
    for (int s : steps) mask[(size_t)s] = 1;
    return mask;
}

// The stops are the EDO quick picks, then the non-octave presets, then the just-intonation and historical tunings, as
// the Tuning menu lists them.
void testStops() {
    const std::vector<TuningStop>& stops = hi::music::tuningStops();
    const size_t picks = hi::music::edoQuickPicks().size(), nonOctave = hi::music::nonOctavePresets().size();
    check(stops.size() == picks + nonOctave + hi::music::unequalPresets().size(),
          "the stops are the quick picks, the non-octave presets and the unequal tunings, " + std::to_string(stops.size()) + " in all");
    bool inOrder = stops.size() == picks + nonOctave + hi::music::unequalPresets().size();
    for (size_t i = 0; inOrder && i < stops.size(); ++i) {
        const TuningStop& s = stops[i];
        if (i < picks)
            inOrder = s.mode == hi::dsp::kTuningEdo && s.edo == hi::music::edoQuickPicks()[i].edo && s.quickPick == &hi::music::edoQuickPicks()[i];
        else if (i < picks + nonOctave) inOrder = s.mode == hi::dsp::kTuningNonOctave && s.nonOctave == &hi::music::nonOctavePresets()[i - picks];
        else inOrder = s.mode == hi::dsp::kTuningUnequal && s.unequal == hi::music::unequalPresets()[i - picks - nonOctave];
    }
    check(inOrder, "the stops follow the Tuning menu's order");
}

// From a stop, each arrow goes to its neighbour, across the kinds of tuning and around the ends.
void testStepOnTheList() {
    struct Step { std::string what; hi::dsp::TuningSettings from; int direction; std::string to; };
    const hi::dsp::UnequalTuning& last = *hi::music::unequalPresets().back();
    const Step steps[] = {
        {"12-EDO", edo(12), 1, "13-EDO"}, {"12-EDO", edo(12), -1, "11-EDO"},
        {"14-EDO", edo(14), 1, "16-EDO"},
        {"120-EDO", edo(120), 1, hi::music::nonOctavePresets().front().name},
        {"the last tuning", unequal(last), 1, "5-EDO"}, {"5-EDO", edo(5), -1, last.name},
    };
    for (const Step& s : steps) {
        const std::string to = stopName(hi::music::stepTuning(s.from, s.direction));
        check(to == s.to, std::string(s.direction > 0 ? "▶" : "◀") + " from " + s.what + " goes to " + to + ", not " + s.to);
    }
    hi::dsp::TuningSettings carlos;
    carlos.tuningMode = hi::dsp::kTuningNonOctave;
    check(stopName(hi::music::stepTuning(carlos, -1)) == "120-EDO", "◀ from the first non-octave tuning goes to 120-EDO");
}

// From a tuning that is no stop: an EDO between two quick picks goes to them, one below the first quick pick wraps
// back to the last stop, and an imported tuning, or a non-octave tuning that is no preset, goes to the first or last.
void testStepOffTheList() {
    const std::string last = hi::music::unequalPresets().back()->name;
    check(hi::music::tuningStopOf(edo(15)) == -1, "15-EDO is no stop");
    check(stopName(hi::music::stepTuning(edo(15), 1)) == "16-EDO", "▶ from 15-EDO goes to 16-EDO");
    check(stopName(hi::music::stepTuning(edo(15), -1)) == "14-EDO", "◀ from 15-EDO goes to 14-EDO");
    check(stopName(hi::music::stepTuning(edo(3), 1)) == "5-EDO", "▶ from 3-EDO goes to 5-EDO");
    check(stopName(hi::music::stepTuning(edo(3), -1)) == last, "◀ from 3-EDO wraps to the last stop");
    hi::dsp::UnequalTuning imported;
    imported.name = "Imported";
    imported.offsets = {0.0, 150.0, 400.0, 700.0};
    imported.periodCents = 1200.0;
    check(hi::music::tuningStopOf(unequal(imported)) == -1, "an imported tuning is no stop");
    check(stopName(hi::music::stepTuning(unequal(imported), 1)) == "5-EDO", "▶ from an imported tuning goes to the first stop");
    check(stopName(hi::music::stepTuning(unequal(imported), -1)) == last, "◀ from an imported tuning goes to the last stop");
    hi::dsp::TuningSettings odd;
    odd.tuningMode = hi::dsp::kTuningNonOctave;
    odd.nonOctaveSteps = 10;
    odd.nonOctavePeriodOct = 1.5f;
    check(stopName(hi::music::stepTuning(odd, 1)) == "5-EDO", "▶ from a non-octave tuning that is no preset goes to the first stop");
}

// Playing each stop makes the tuning that stop, so the arrows step through the whole list.
void testPlayEveryStop() {
    hi::dsp::TuningModel model;
    const std::vector<TuningStop>& stops = hi::music::tuningStops();
    for (size_t i = 0; i < stops.size(); ++i) {
        hi::music::playTuningStop(model, stops[i]);
        check(hi::music::tuningStopOf(model.settings()) == (int)i, "playing " + stopName(stops[i]) + " makes it the stop playing");
    }
}

// ROOT steps through the tuning's steps, or an unequal tuning's 12 notes, wrapping.
void testStepRoot() {
    hi::dsp::TuningModel model;
    check(hi::music::stepRoot(model, 1) == 1 && hi::music::stepRoot(model, -1) == 11, "in 12-EDO, ▶ from C goes to step 1 and ◀ to step 11");
    model.changeTuning(hi::dsp::kTuningEdo, 31, 1.f);
    model.setRoot(30);
    check(hi::music::stepRoot(model, 1) == 0, "in 31-EDO, ▶ from step 30 wraps to 0");
    const hi::dsp::UnequalTuning* otonal = hi::music::findUnequalPreset("Otonal 8–16");
    check(otonal != nullptr, "Otonal 8–16 is a built-in tuning");
    if (!otonal) return;
    model.changeToUnequal(*otonal);
    model.setRoot(11);
    check(hi::music::rootCount(model) == 12 && hi::music::stepRoot(model, 1) == 0, "in an unequal tuning of 8 notes, the root steps through 12 notes");
}

// SCALE steps through the tuning's preset scales from the one playing, or from a custom scale from the preset last
// picked, wrapping; a tuning with only its chromatic scale stays on it, and one with none has nowhere to go.
void testStepScale() {
    hi::dsp::TuningModel model;
    const int count = model.presetScales().count;
    model.pickPreset(5);
    check(hi::music::stepScale(model, 1) == 6 && hi::music::stepScale(model, -1) == 4, "in 12-EDO, the preset after and before the 6th are the 7th and 5th");
    model.pickPreset(count - 1);
    check(hi::music::stepScale(model, 1) == 0, "▶ from 12-EDO's last preset wraps to its first");
    model.pickPreset(5);
    model.setScaleMask(maskOf(12, {0, 1, 2}));
    check(model.playingPreset() == nullptr, "a cluster of three steps is no preset");
    check(hi::music::stepScale(model, 1) == 6 && hi::music::stepScale(model, -1) == 4, "from a custom scale, the arrows step from the preset last picked");
    model.changeTuning(hi::dsp::kTuningEdo, 19, 1.f);
    check(model.presetScales().count == 1 && hi::music::stepScale(model, 1) == 0, "in 19-EDO, ▶ picks its one preset, its chromatic scale");
    const hi::dsp::UnequalTuning* otonal = hi::music::findUnequalPreset("Otonal 8–16");
    if (!otonal) return;
    model.changeToUnequal(*otonal);
    check(hi::music::stepScale(model, 1) == -1, "an unequal tuning of 8 notes has no preset scale to step to");
}

// An arrow is greyed when its step would leave its box as it is: ROOT's in a tuning of one root, and SCALE's in a tuning
// with no named scale or whose one named scale plays; from a custom scale SCALE's goes to a named one.
void testCanStep() {
    hi::dsp::TuningModel model;
    check(hi::music::canStepRoot(model, 1) && hi::music::canStepRoot(model, -1), "in 12-EDO, ROOT's arrows step");
    check(hi::music::canStepScale(model, 1) && hi::music::canStepScale(model, -1), "in 12-EDO, SCALE's arrows step");
    model.changeTuning(hi::dsp::kTuningEdo, 1, 1.f);
    check(!hi::music::canStepRoot(model, 1) && !hi::music::canStepRoot(model, -1), "in 1-EDO, ROOT's arrows are greyed");
    model.changeTuning(hi::dsp::kTuningEdo, 19, 1.f);
    model.pickPreset(0);
    check(!hi::music::canStepScale(model, 1) && !hi::music::canStepScale(model, -1), "in 19-EDO playing its one named scale, SCALE's arrows are greyed");
    model.setScaleMask(maskOf(19, {0, 1, 2}));
    check(hi::music::canStepScale(model, 1) && hi::music::canStepScale(model, -1), "in 19-EDO with a custom scale, SCALE's arrows go to its named scale");
    const hi::dsp::UnequalTuning* otonal = hi::music::findUnequalPreset("Otonal 8–16");
    if (!otonal) return;
    model.changeToUnequal(*otonal);
    check(hi::music::canStepRoot(model, 1), "in an unequal tuning, ROOT's arrows step through 12 notes");
    check(!hi::music::canStepScale(model, 1) && !hi::music::canStepScale(model, -1), "in an unequal tuning of 8 notes, SCALE's arrows are greyed");
}

// Draws for randomizeStrip, in order.
std::vector<float> draws;
size_t drawn = 0;
float nextDraw() { return drawn < draws.size() ? draws[drawn++] : 0.f; }

// The draw that picks index i of n.
float drawFor(int i, int n) { return ((float)i + 0.5f) / (float)n; }

// Rack's Randomize picks a tuning stop, then a root of that tuning, then a preset scale of it, each drawn from the
// module's generator; a draw just below 1 picks the last of each, and a tuning with no preset scale keeps the scale
// the tuning's change carried over and takes no third draw.
void testRandomize() {
    const std::vector<hi::music::TuningStop>& stops = hi::music::tuningStops();
    const int n = (int)stops.size();
    hi::dsp::TuningModel model;
    hi::dsp::TuningSettings edo31;
    edo31.edo = 31;
    const int at31 = hi::music::tuningStopOf(edo31);
    check(at31 >= 0, "31-EDO is a stop");
    if (at31 < 0) return;
    hi::dsp::TuningModel tuned31;
    tuned31.changeTuning(hi::dsp::kTuningEdo, 31, 1.f);
    const int count31 = tuned31.presetScales().count;
    draws = {drawFor(at31, n), 0.5f, 0.25f};
    drawn = 0;
    hi::music::randomizeStrip(model, nextDraw);
    check(model.settings().tuningMode == hi::dsp::kTuningEdo && model.settings().edo == 31, "a draw picks 31-EDO");
    check(model.settings().rootNote == 15, "a draw of 0.5 picks root 15 of 31-EDO's 31, not " + std::to_string(model.settings().rootNote));
    check(count31 > 0 && model.settings().scaleIndex == count31 / 4 && model.playingPreset() == &model.presetScales().scales[count31 / 4],
          "a draw of 0.25 picks the preset a quarter of the way down 31-EDO's list");
    draws = {0.99999994f, 0.99999994f, 0.99999994f};
    drawn = 0;
    hi::music::randomizeStrip(model, nextDraw);
    const int lastCount = model.presetScales().count;
    check(hi::music::tuningStopOf(model.settings()) == n - 1, "a draw just below 1 picks the last stop");
    check(model.settings().rootNote == hi::music::rootCount(model) - 1, "a draw just below 1 picks the last root");
    check(lastCount <= 0 || model.settings().scaleIndex == lastCount - 1, "a draw just below 1 picks the last preset");
    hi::dsp::TuningSettings otonalSettings;
    const hi::dsp::UnequalTuning* otonal = hi::music::findUnequalPreset("Otonal 8–16");
    if (!otonal) return;
    otonalSettings.tuningMode = hi::dsp::kTuningUnequal;
    otonalSettings.unequal = *otonal;
    const int atOtonal = hi::music::tuningStopOf(otonalSettings);
    check(atOtonal >= 0, "Otonal 8–16 is a stop");
    if (atOtonal < 0) return;
    hi::dsp::TuningModel expected;
    expected.load(model.settings());
    hi::music::playTuningStop(expected, stops[(size_t)atOtonal]);
    expected.setRoot(3);
    draws = {drawFor(atOtonal, n), 0.25f, 0.5f};
    drawn = 0;
    hi::music::randomizeStrip(model, nextDraw);
    check(model.settings().rootNote == 3 && model.settings().mask == expected.settings().mask && drawn == 2,
          "in a tuning with no preset scale, Randomize picks a root and keeps the scale carried over");
}

} // namespace

namespace pqtests {
int run_strip_steps_tests() {
    failures = 0;
    testStops();
    testStepOnTheList();
    testStepOffTheList();
    testPlayEveryStop();
    testStepRoot();
    testStepScale();
    testCanStep();
    testRandomize();
    if (failures) std::fprintf(stderr, "Strip steps tests FAILED: %d check(s)\n", failures);
    return failures ? 1 : 0;
}
}
