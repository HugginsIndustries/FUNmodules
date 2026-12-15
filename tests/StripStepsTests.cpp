// The global strip's arrows (StripSteps): the tunings TUNING's arrows stop at, in the Tuning menu's order, where each
// arrow goes from a tuning on the list and from one off it, ROOT's steps, the scales SCALE's arrows stop at, the named
// scales and then the MOS modes, and their steps, every list wrapping at its ends, when ROOT's and SCALE's arrows are
// greyed, and Rack's Randomize's picks of a tuning, a root and a scale. module_check checks the arrows' clicks through
// the module.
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

using hi::music::ScaleStop;

// A tuning of `edo` steps on a fresh model.
void playEdo(hi::dsp::TuningModel& model, int edo) { model.changeTuning(hi::dsp::kTuningEdo, edo, 1.f); }

// SCALE's stops are the tuning's named scales, then the rows of "MOS scales ▸" in the menu's order, by size, then
// generator, then mode, brightest first, but the modes a named scale matches, which come as those, so each scale comes
// once and a MOS stop plays as a MOS, never as a named scale. In 12-EDO that leaves out the diatonic modes and two
// pentatonics, and in 31-EDO Raga Yaman's Lydian; 19-EDO's one named scale, its chromatic, leaves out none.
void testScaleStops() {
    struct Case { int edo; bool leavesOut; };
    for (const Case& c : {Case{12, true}, Case{31, true}, Case{19, false}}) {
        hi::dsp::TuningModel model;
        playEdo(model, c.edo);
        const std::string where = std::to_string(c.edo) + "-EDO";
        const std::vector<ScaleStop> stops = hi::music::scaleStops(model);
        const int named = model.presetScales().count;
        bool namedFirst = (int)stops.size() >= named;
        for (int i = 0; namedFirst && i < named; ++i) namedFirst = stops[(size_t)i].preset == i;
        check(namedFirst, "in " + where + ", SCALE's stops start with the named scales, in order");
        // The menu's MOS rows, each the next stop or a mode that plays as a named scale
        size_t at = (size_t)named;
        int leftOut = 0;
        bool menuOrder = true, onceEach = true;
        for (const hi::music::mos::MosScale& scale : model.mosScales()) {
            for (const hi::music::mos::Mode& mode : hi::music::mos::modesOf(scale, c.edo)) {
                hi::dsp::TuningModel played;
                playEdo(played, c.edo);
                played.setScaleMask(hi::music::mask::fromSteps(mode.notes, c.edo));
                const bool isStop = at < stops.size() && stops[at].preset < 0 && stops[at].scale == scale &&
                                    stops[at].mode.notes == mode.notes;
                if (isStop) {
                    onceEach = onceEach && !played.playingPreset() && played.mos();
                    ++at;
                } else {
                    menuOrder = menuOrder && played.playingPreset();
                    ++leftOut;
                }
            }
        }
        check(menuOrder && at == stops.size(), "in " + where + ", SCALE's MOS stops are the menu's MOS rows in order, but those a named scale matches");
        check(onceEach, "in " + where + ", each MOS stop plays as a MOS, not as a named scale");
        check(c.leavesOut ? leftOut > 0 : leftOut == 0,
              "in " + where + ", " + std::to_string(leftOut) + " MOS modes come as named scales");
    }
}

// SCALE's ▶ and ◀ step through the stops from the one playing, from the named scales into the MOS modes and back,
// wrapping; from a scale that is no stop, a MOS the menu doesn't offer included, they step from the named scale last
// picked; and in a tuning with no stop they have nowhere to go.
void testStepScaleStop() {
    hi::dsp::TuningModel model;
    std::vector<ScaleStop> stops = hi::music::scaleStops(model);
    model.pickPreset(5);
    check(hi::music::stepScaleStop(model, stops, 1) == 6 && hi::music::stepScaleStop(model, stops, -1) == 4,
          "in 12-EDO, the stops after and before the 6th named scale are the 7th and 5th");
    model.pickPreset(5);
    model.setScaleMask(maskOf(12, {0, 1, 2}));
    check(model.playingPreset() == nullptr && hi::music::scaleStopOf(model, stops) == -1, "a cluster of three steps is no stop");
    check(hi::music::stepScaleStop(model, stops, 1) == 6 && hi::music::stepScaleStop(model, stops, -1) == 4,
          "from a custom scale, the arrows step from the named scale last picked");

    playEdo(model, 31);
    stops = hi::music::scaleStops(model);
    const int named = model.presetScales().count, n = (int)stops.size();
    check(named > 1 && n > named + 4, "31-EDO has named scales and more MOS stops");
    if (named <= 1 || n <= named + 4) return;
    model.pickPreset(named - 1);
    check(hi::music::stepScaleStop(model, stops, 1) == named && stops[(size_t)named].preset < 0,
          "▶ from 31-EDO's last named scale goes to its first MOS mode");
    hi::music::playScaleStop(model, stops[(size_t)named]);
    check(hi::music::stepScaleStop(model, stops, -1) == named - 1, "◀ from 31-EDO's first MOS mode goes to its last named scale");
    hi::music::playScaleStop(model, stops.back());
    check(hi::music::stepScaleStop(model, stops, 1) == 0, "▶ from 31-EDO's last MOS mode wraps to its first named scale");
    model.pickPreset(0);
    check(hi::music::stepScaleStop(model, stops, -1) == n - 1, "◀ from 31-EDO's first named scale wraps to its last MOS mode");
    model.pickPreset(1);
    hi::music::playScaleStop(model, stops[(size_t)named + 3]);
    check(model.mos() && !model.playingPreset() && hi::music::scaleStopOf(model, stops) == named + 3,
          "a MOS mode the menu offers plays as its own stop");
    check(hi::music::stepScaleStop(model, stops, 1) == named + 4 && hi::music::stepScaleStop(model, stops, -1) == named + 2,
          "a MOS mode playing steps from its own row, not from the named scale last picked");
    model.pickPreset(1);
    model.setScaleMask(maskOf(31, {0, 1, 2, 3}));
    check(model.mos() && hi::music::scaleStopOf(model, stops) == -1, "a cluster of four steps is a MOS the menu doesn't offer");
    check(hi::music::stepScaleStop(model, stops, 1) == 2 && hi::music::stepScaleStop(model, stops, -1) == 0,
          "from a MOS the menu doesn't offer, the arrows step from the named scale last picked");

    playEdo(model, 19);
    stops = hi::music::scaleStops(model);
    model.pickPreset(0);
    check(model.presetScales().count == 1 && hi::music::stepScaleStop(model, stops, 1) == 1 && stops.size() > 1 &&
          stops[1].preset < 0 && hi::music::stepScaleStop(model, stops, -1) == (int)stops.size() - 1,
          "in 19-EDO playing its one named scale, ▶ goes to its first MOS mode and ◀ to its last");
    const hi::dsp::UnequalTuning* otonal = hi::music::findUnequalPreset("Otonal 8–16");
    if (!otonal) return;
    model.changeToUnequal(*otonal);
    stops = hi::music::scaleStops(model);
    check(stops.empty() && hi::music::stepScaleStop(model, stops, 1) == -1, "an unequal tuning of 8 notes has no scale to step to");
}

// A step of SCALE's to stop `index` of `stops` plays that stop as its row in the Scale menu does: a named scale's pick,
// or a MOS mode written from the root, which the SCALE box then shows by its MOS label.
void testPlayScaleStop() {
    hi::dsp::TuningModel model;
    playEdo(model, 31);
    const std::vector<ScaleStop> stops = hi::music::scaleStops(model);
    bool every = true;
    for (size_t i = 0; i < stops.size(); ++i) {
        hi::music::playScaleStop(model, stops[i]);
        every = every && hi::music::scaleStopOf(model, stops) == (int)i &&
                (stops[i].preset >= 0 ? model.settings().scaleIndex == stops[i].preset
                                      : model.mos() && model.mos()->scale == stops[i].scale && model.mos()->mode.notes == stops[i].mode.notes);
    }
    check(every, "playing each of 31-EDO's stops makes it the stop playing");
}

// An arrow is greyed when its step would leave its box as it is: ROOT's in a tuning of one root, and SCALE's in a tuning
// with no stop or whose one stop plays, such as 5-EDO, which offers no MOS scale, playing its chromatic. A tuning of one
// named scale with MOS scales, such as 19-EDO, has somewhere to go, and from a custom scale SCALE's go to a named one.
// hasOtherScaleStop counts rather than lists, so its answer is checked against the stops in every EDO and non-octave
// preset, from their first named scale and from a custom scale.
void testCanStep() {
    hi::dsp::TuningModel model;
    check(hi::music::canStepRoot(model, 1) && hi::music::canStepRoot(model, -1), "in 12-EDO, ROOT's arrows step");
    check(hi::music::hasOtherScaleStop(model), "in 12-EDO, SCALE's arrows step");
    playEdo(model, 1);
    check(!hi::music::canStepRoot(model, 1) && !hi::music::canStepRoot(model, -1), "in 1-EDO, ROOT's arrows are greyed");
    playEdo(model, 19);
    model.pickPreset(0);
    check(model.presetScales().count == 1 && hi::music::hasOtherScaleStop(model), "in 19-EDO playing its one named scale, SCALE's arrows step");
    playEdo(model, 5);
    model.pickPreset(0);
    check(model.presetScales().count == 1 && model.mosScales().empty() && !hi::music::hasOtherScaleStop(model),
          "in 5-EDO playing its one named scale, SCALE's arrows are greyed");
    model.setScaleMask(maskOf(5, {0, 1, 2}));
    check(hi::music::hasOtherScaleStop(model), "in 5-EDO with a custom scale, SCALE's arrows go to its named scale");
    const hi::dsp::UnequalTuning* otonal = hi::music::findUnequalPreset("Otonal 8–16");
    if (otonal) {
        model.changeToUnequal(*otonal);
        check(hi::music::canStepRoot(model, 1), "in an unequal tuning, ROOT's arrows step through 12 notes");
        check(!hi::music::hasOtherScaleStop(model), "in an unequal tuning of 8 notes, SCALE's arrows are greyed");
    }
    // Whether a step goes to a stop other than the scale playing, by the stops themselves
    auto stepsElsewhere = [](const hi::dsp::TuningModel& m) {
        const std::vector<ScaleStop> stops = hi::music::scaleStops(m);
        const int to = hi::music::stepScaleStop(m, stops, 1), back = hi::music::stepScaleStop(m, stops, -1);
        const int at = hi::music::scaleStopOf(m, stops);
        return to >= 0 && to != at && back >= 0 && back != at;
    };
    std::vector<std::string> disagree;
    auto compare = [&](hi::dsp::TuningModel& m, const std::string& where) {
        m.pickPreset(0);
        if (hi::music::hasOtherScaleStop(m) != stepsElsewhere(m)) disagree.push_back(where + " on its first named scale");
        m.setScaleMask(hi::music::mask::rootOnly(m.scaleSteps()));
        if (hi::music::hasOtherScaleStop(m) != stepsElsewhere(m)) disagree.push_back(where + " on its root alone");
    };
    for (int e = 1; e <= 120; ++e) {
        playEdo(model, e);
        compare(model, std::to_string(e) + "-EDO");
    }
    for (const hi::music::NonOctavePreset& p : hi::music::nonOctavePresets()) {
        model.changeTuning(hi::dsp::kTuningNonOctave, p.steps, p.periodOct);
        compare(model, p.name);
    }
    check(disagree.empty(), "hasOtherScaleStop agrees with the stops in every EDO and non-octave preset" +
                            (disagree.empty() ? std::string() : ", but not in " + disagree.front()));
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
    testScaleStops();
    testStepScaleStop();
    testPlayScaleStop();
    testCanStep();
    testRandomize();
    if (failures) std::fprintf(stderr, "Strip steps tests FAILED: %d check(s)\n", failures);
    return failures ? 1 : 0;
}
}
