// TuningModel's writers: after each one, the newest published table is the one the settings play, and the preset
// that names the scale and its MOS follow the write, so no writer can leave process() or the Scale menu on an old
// tuning; a Scala file that fails to parse changes nothing.
#include "../src/core/TuningModel.hpp"
#include "../src/core/PolyQuantaCore.hpp"
#include "../src/core/SettingsJson.hpp"
#include "TableCompare.hpp"
#include "TuningLookups.hpp"
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    if (!ok) { std::fprintf(stderr, "  Tuning model test failed: %s\n", what.c_str()); ++failures; }
}

std::vector<uint8_t> maskOf(int N, std::initializer_list<int> steps) {
    std::vector<uint8_t> mask((size_t)N, 0);
    for (int s : steps) mask[(size_t)s] = 1;
    return mask;
}

// That the model plays its settings and names them as the Scale menu would, worked out afresh: the newest table is
// the settings' table, the named preset is the one that holds the scale, and the MOS is the scale's.
void checkFollows(hi::dsp::TuningModel& model, const std::string& after) {
    const hi::dsp::TuningSettings& s = model.settings();
    check(pqtests::sameTable(model.latest(), hi::dsp::tableForSettings(s)), "after " + after + ", the newest table is the settings' table");
    const int N = model.scaleSteps();
    const hi::music::scale::PresetScales presets = model.presetScales();
    const hi::music::Scale* preset =
        hi::music::scale::detectMatchingScale(hi::music::mask::current(s.mask, N), presets.scales, presets.count, s.scaleIndex);
    check(model.playingPreset() == preset, "after " + after + ", the named preset holds the scale");
    int m = 0, g = 0, wantM = 0, wantG = 0;
    const bool want = s.tuningMode != hi::dsp::kTuningUnequal && N >= 2 &&
                      hi::music::mos::findMOS(hi::music::mask::current(s.mask, N), N, wantM, wantG);
    const bool found = model.mos(m, g);
    check(found == want && (!want || (m == wantM && g == wantG)), "after " + after + ", the MOS is the scale's");
}

// Each writer, on a model whose caches have just been read, changes the table it plays.
void testEveryWriterPublishes() {
    hi::dsp::TuningModel model;
    checkFollows(model, "construction");
    const std::vector<uint8_t> major = maskOf(12, {0, 2, 4, 5, 7, 9, 11});
    struct Write { const char* name; std::function<void()> write; };
    const Write writes[] = {
        {"setScaleMask", [&] { model.setScaleMask(major); }},
        {"setRoot", [&] { model.setRoot(2); }},
        {"setScaleMask to a scale that is no MOS", [&] { model.setScaleMask(maskOf(12, {0, 1, 2, 7})); }},
        {"changeTuning to 53-EDO", [&] { model.changeTuning(hi::dsp::kTuningEdo, 53, 1.f); }},
        {"pickPreset", [&] {
            const hi::music::scale::PresetScales presets = model.presetScales();
            for (int i = 0; i < presets.count; ++i)
                if (std::string(presets.scales[i].name) == "Maqām: Ajam") model.pickPreset(i);
        }},
        {"changeTuning to Bohlen-Pierce", [&] {
            const hi::music::NonOctavePreset& bp = pqtests::nonOctavePreset("Bohlen-Pierce");
            model.changeTuning(hi::dsp::kTuningNonOctave, bp.steps, bp.periodOct);
        }},
        {"changeToUnequal", [&] { model.changeToUnequal(pqtests::builtIn("Werckmeister III")); }},
        {"playScala", [&] { check(model.playScala("! a test\nThirds\n2\n5/4\n2/1\n", "fallback").empty(), "a two-note file plays"); }},
        {"load", [&] {
            hi::dsp::TuningSettings t;
            t.edo = 19; t.rootNote = 5; t.mask = maskOf(19, {0, 3, 6, 8, 11, 14, 17});
            model.load(t);
        }},
    };
    for (const Write& w : writes) {
        const hi::dsp::TuningTable before = model.latest();
        model.playingPreset();       // reading the caches before the write, as the open Scale menu does
        int m = 0, g = 0;
        model.mos(m, g);
        w.write();
        check(!pqtests::sameTable(model.latest(), before), std::string(w.name) + " changes the table");
        checkFollows(model, w.name);
    }
    check(model.settings().unequal.name.empty() && model.settings().tuningMode == hi::dsp::kTuningEdo,
          "load replaces every setting, the unequal tuning included");
}

// A load publishes a table only when it changes the tuning, root or scale, so an undo that loads them unchanged leaves
// the latches as they are: the first load after construction publishes its tuning, the same settings again publish
// nothing, and a load with another scale publishes again; a new model loading a new model's settings publishes nothing.
void testLoadPublishesOnlyAChange() {
    hi::dsp::TuningModel model;
    const hi::dsp::TuningTable* first = &model.latest();
    hi::dsp::TuningSettings t;
    t.edo = 19; t.rootNote = 5; t.mask = maskOf(19, {0, 3, 6, 8, 11, 14, 17});
    model.load(t);
    const hi::dsp::TuningTable* loaded = &model.latest();
    check(loaded != first && pqtests::sameTable(model.latest(), hi::dsp::tableForSettings(t)),
          "the first load after construction publishes its tuning");
    model.load(t);
    check(&model.latest() == loaded, "loading the same settings again publishes nothing");
    t.mask = maskOf(19, {0, 3, 6, 8, 11, 14});
    model.load(t);
    check(&model.latest() != loaded && pqtests::sameTable(model.latest(), hi::dsp::tableForSettings(t)),
          "a load with another scale publishes it");
    checkFollows(model, "a load with another scale");
    hi::dsp::TuningModel fresh;
    const hi::dsp::TuningTable* freshFirst = &fresh.latest();
    fresh.load(hi::dsp::TuningSettings());
    check(&fresh.latest() == freshFirst, "a new model loading a new model's settings publishes nothing");
}

// Leaving an unequal tuning keeps none of it, as a patch keeps none: after 5-limit just, then 19-EDO, loading the
// settings a patch saves and loads back, as an Undo or Redo of a later change does, publishes nothing, so it resets
// no latch; loading the settings saved while 5-limit just played, as an Undo of the change to 19-EDO does, plays it
// again, and so does picking it.
void testLeftUnequalLoadsUnchanged() {
    // The settings a patch saves of `t` and loads back
    auto saveAndLoad = [](const hi::dsp::TuningSettings& t) {
        json_t* root = json_object();
        hi::dsp::tuningToJson(root, t);
        hi::dsp::TuningSettings loaded;
        hi::dsp::tuningFromJson(root, loaded);
        json_decref(root);
        return loaded;
    };
    hi::dsp::TuningModel model;
    model.changeToUnequal(pqtests::builtIn("5-limit just"));
    const hi::dsp::TuningSettings justSaved = saveAndLoad(model.settings());
    model.changeTuning(hi::dsp::kTuningEdo, 19, 1.f);
    check(model.settings().unequal == hi::dsp::UnequalTuning(), "19-EDO after 5-limit just keeps none of 5-limit just");
    const hi::dsp::TuningTable* before = &model.latest();
    model.load(saveAndLoad(model.settings()));
    check(&model.latest() == before, "loading 19-EDO's saved settings back publishes nothing");
    model.load(justSaved);
    check(model.settings().unequal == pqtests::builtIn("5-limit just") &&
          pqtests::sameTable(model.latest(), hi::dsp::tableForSettings(model.settings())),
          "loading the settings saved while 5-limit just played plays it again");
    model.changeTuning(hi::dsp::kTuningEdo, 19, 1.f);
    model.changeToUnequal(pqtests::builtIn("5-limit just"));
    check(model.settings().unequal == pqtests::builtIn("5-limit just") &&
          pqtests::sameTable(model.latest(), hi::dsp::tableForSettings(model.settings())), "5-limit just plays again once picked");
}

// Picking one of two presets that hold the same notes names that one (The picked preset names the scale).
void testPickedPresetNamesTheScale() {
    hi::dsp::TuningModel model;
    model.changeTuning(hi::dsp::kTuningEdo, 53, 1.f);
    const hi::music::scale::PresetScales presets = model.presetScales();
    int major = -1, ajam = -1;
    for (int i = 0; i < presets.count; ++i) {
        if (std::string(presets.scales[i].name) == "Pythagorean Major") major = i;
        if (std::string(presets.scales[i].name) == "Maqām: Ajam") ajam = i;
    }
    if (major < 0 || ajam < 0) { check(false, "53-EDO has Pythagorean Major and Maqām: Ajam"); return; }
    model.pickPreset(ajam);
    check(model.playingPreset() == &presets.scales[ajam], "picking Maqām: Ajam names it");
    const std::vector<uint8_t> ajamMask = model.settings().mask;
    model.pickPreset(major);
    check(model.settings().mask == ajamMask && model.playingPreset() == &presets.scales[major],
          "picking Pythagorean Major, with the same notes, names it");
}

// A file that fails to parse returns its reason and leaves every setting and the table as they were (Failed imports
// keep the current tuning).
void testFailedScalaChangesNothing() {
    hi::dsp::TuningModel model;
    model.changeTuning(hi::dsp::kTuningEdo, 19, 1.f);
    model.setRoot(3);
    model.setScaleMask(maskOf(19, {0, 3, 6, 8, 11, 14, 17}));
    const hi::dsp::TuningSettings before = model.settings();
    const hi::dsp::TuningTable table = model.latest();
    const std::string reason = model.playScala("Descending\n2\n700.0\n600.0\n", "fallback");
    const hi::dsp::TuningSettings& after = model.settings();
    check(!reason.empty(), "a descending file is rejected with its reason");
    check(after.tuningMode == before.tuningMode && after.edo == before.edo && after.rootNote == before.rootNote &&
          after.mask == before.mask && pqtests::sameTable(model.latest(), table),
          "a rejected file leaves the tuning, root, scale and table as they were");
}

// A tuning change that moves the period calls onPeriodChange once, after the new table is published, so a module can
// rename what follows the period's word (Period shift): 12-EDO to Bohlen-Pierce, and Bohlen-Pierce to an imported
// octave tuning. A change within one period, such as 12-EDO to 19-EDO or to Werckmeister III, and a patch's load call
// nothing.
void testPeriodChanges() {
    hi::dsp::TuningModel model;
    std::vector<float> calls;                      // the published table's period at each call
    model.onPeriodChange = [&calls, &model]{ calls.push_back(model.latest().periodOct); };
    const hi::music::NonOctavePreset& bp = pqtests::nonOctavePreset("Bohlen-Pierce");
    model.changeTuning(hi::dsp::kTuningEdo, 19, 1.f);
    model.changeToUnequal(pqtests::builtIn("Werckmeister III"));
    check(calls.empty(), "a tuning change within the octave calls nothing");
    model.changeTuning(hi::dsp::kTuningNonOctave, bp.steps, bp.periodOct);
    check(calls.size() == 1 && std::fabs(calls[0] - bp.periodOct) < 1e-6f,
          "Werckmeister III to Bohlen-Pierce calls once, with the tritave's table published");
    check(model.playScala("! a test\nThirds\n2\n5/4\n2/1\n", "fallback").empty() && calls.size() == 2 && calls[1] == 1.f,
          "an imported octave tuning calls once, with its octave's table published");
    hi::dsp::TuningSettings t;
    t.tuningMode = hi::dsp::kTuningNonOctave; t.nonOctaveSteps = bp.steps; t.nonOctavePeriodOct = bp.periodOct;
    model.load(t);
    check(calls.size() == 2, "a patch's load calls nothing, whatever its period");
}

} // namespace

namespace pqtests {
// Returns 0 when every tuning model test passes.
int run_tuning_model_tests() {
    failures = 0;
    testEveryWriterPublishes();
    testLoadPublishesOnlyAChange();
    testLeftUnequalLoadsUnchanged();
    testPickedPresetNamesTheScale();
    testFailedScalaChangesNothing();
    testPeriodChanges();
    if (failures) std::fprintf(stderr, "Tuning model tests FAILED: %d check(s)\n", failures);
    return failures ? 1 : 0;
}
}
