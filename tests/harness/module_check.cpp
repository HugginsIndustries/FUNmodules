// Checks the real module where the core tests can't reach it: tuning switches through changeTuning, and a
// patch saved by dataToJson and loaded by dataFromJson into a new module. `make -C tests/harness
// module-check` builds and runs it, and it prints "Module checks passed." or each failed check.
#include "harness_common.hpp"

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    if (!ok) { std::fprintf(stderr, "  Module check failed: %s\n", what.c_str()); ++failures; }
}

std::vector<uint8_t> degrees(int n, std::initializer_list<int> on) {
    std::vector<uint8_t> m((size_t)n, 0);
    for (int d : on) m[(size_t)d] = 1;
    return m;
}

bool sameTable(const hi::dsp::TuningTable& a, const hi::dsp::TuningTable& b) {
    return a.offsets == b.offsets && a.periodCents == b.periodCents && a.originCents == b.originCents && a.allowed == b.allowed &&
           a.midUp == b.midUp && a.midDn == b.midDn && a.maxStickUp == b.maxStickUp && a.name == b.name;
}

// Switching a TET to an EDO, as the Tuning system's EDO item does, carries the root and the scale from the
// TET's step count, not from the EDO setting left from before, and publishes the table that plays it.
void checkTetToEdo() {
    PolyQuanta* m = new PolyQuanta();
    m->tuningMode = hi::dsp::kTuningTet; m->tetSteps = 9; m->tetPeriodOct = std::log2(1.5f);
    m->edo = 31;                                   // the EDO the module last had
    m->rootNote = 2; m->customMaskGeneric = degrees(9, {0, 2, 3, 4, 5, 7, 8});
    m->scaleChanged();
    const std::vector<uint8_t> mask = m->customMaskGeneric;
    m->changeTuning(hi::dsp::kTuningEdo, m->edo, 1.f);
    const hi::music::mask::Retuned fromTet = hi::music::mask::retuned(mask, 2, 9, 31);
    const hi::music::mask::Retuned fromStaleEdo = hi::music::mask::retuned(mask, 2, 31, 31);
    check(fromTet.mask != fromStaleEdo.mask, "the check tells the TET's step count from the stale EDO's");
    check(m->tuningMode == hi::dsp::kTuningEdo && m->edo == 31, "the switch lands on the EDO");
    check(m->customMaskGeneric == fromTet.mask && m->rootNote == fromTet.root, "the scale and root come from the TET's 9 steps");
    check(sameTable(m->tables.latest(), hi::dsp::tableForSettings(hi::dsp::kTuningEdo, 31, 9, 0.f, {}, fromTet.root, fromTet.mask)),
          "the published table plays the carried scale");
    delete m;
}

// While an imported tuning plays, a tuning switch changes nothing (Tuning controls lock while imported):
// carrying its 12-EDO-note root and uneven notes as equal steps would turn just major on D into D# Lydian.
void checkImportedTuningIgnoresSwitches() {
    PolyQuanta* m = new PolyQuanta();
    m->tuningMode = hi::dsp::kTuningImported; m->rootNote = 2;
    for (double ratio : {1.0, 9.0 / 8.0, 5.0 / 4.0, 4.0 / 3.0, 3.0 / 2.0, 5.0 / 3.0, 15.0 / 8.0})
        m->importedTuning.offsets.push_back(1200.0 * std::log2(ratio));
    m->customMaskGeneric = degrees(7, {0, 1, 2, 3, 4, 5, 6});
    m->scaleChanged();
    const hi::dsp::TuningTable before = m->tables.latest();
    m->changeTuning(hi::dsp::kTuningEdo, 12, 1.f);
    m->changeTuning(hi::dsp::kTuningTet, 13, std::log2(3.f));
    check(m->tuningMode == hi::dsp::kTuningImported && m->rootNote == 2 && m->customMaskGeneric == degrees(7, {0, 1, 2, 3, 4, 5, 6}),
          "an imported tuning keeps its mode, root and scale through EDO and TET switches");
    check(sameTable(m->tables.latest(), before), "an imported tuning keeps its table through EDO and TET switches");
    delete m;
}

// A module's patch, written as Rack writes it, loaded into a new module: the same table and settings.
void checkSaveAndLoad(const char* name, void (*setUp)(PolyQuanta&)) {
    PolyQuanta* saved = new PolyQuanta();
    setUp(*saved);
    saved->quantizerPos = PolyQuanta::QuantizerPos::Pre;
    saved->quantStrength = 0.73f; saved->quantRoundMode = 2; saved->stickinessCents = 7.5f;
    saved->scaleIndex = 3;
    for (int i = 0; i < 16; ++i) { saved->qzEnabled[i] = (i % 3) == 0; saved->postOctShift[i] = (i % 11) - 5; }
    saved->scaleChanged();
    json_t* patch = saved->dataToJson();
    char* text = json_dumps(patch, JSON_INDENT(2));      // as rack::patch::Manager::saveAutosave writes it
    json_decref(patch);
    json_error_t error;
    json_t* reread = json_loads(text, 0, &error);
    std::free(text);
    PolyQuanta* loaded = new PolyQuanta();
    loaded->dataFromJson(reread);
    json_decref(reread);
    const std::string where = std::string(name) + ": ";
    check(sameTable(saved->tables.latest(), loaded->tables.latest()), where + "the loaded module plays the same table");
    check(loaded->tuningMode == saved->tuningMode && loaded->edo == saved->edo && loaded->tetSteps == saved->tetSteps &&
          loaded->tetPeriodOct == saved->tetPeriodOct && loaded->rootNote == saved->rootNote &&
          loaded->customMaskGeneric == saved->customMaskGeneric && loaded->scaleIndex == saved->scaleIndex,
          where + "the tuning, root, scale and picked preset load as saved");
    check(loaded->importedTuning.offsets == saved->importedTuning.offsets && loaded->importedTuning.periodCents == saved->importedTuning.periodCents &&
          loaded->importedTuning.name == saved->importedTuning.name, where + "the imported tuning loads as saved");
    bool channels = true;
    for (int i = 0; i < 16; ++i) channels = channels && loaded->qzEnabled[i] == saved->qzEnabled[i] && loaded->postOctShift[i] == saved->postOctShift[i];
    check(channels, where + "each channel's quantize enable and octave shift load as saved");
    check(loaded->quantizerPos == saved->quantizerPos && loaded->quantStrength == saved->quantStrength &&
          loaded->quantRoundMode == saved->quantRoundMode && loaded->stickinessCents == saved->stickinessCents,
          where + "the quantizer's settings load as saved");
    delete saved;
    delete loaded;
}

} // namespace

int main() {
    checkTetToEdo();
    checkImportedTuningIgnoresSwitches();
    checkSaveAndLoad("19-EDO", [](PolyQuanta& m) {
        m.tuningMode = hi::dsp::kTuningEdo; m.edo = 19; m.rootNote = 5;
        m.customMaskGeneric = degrees(19, {0, 3, 6, 8, 11, 14, 17});
    });
    checkSaveAndLoad("Bohlen-Pierce", [](PolyQuanta& m) {     // a period other than the module's default fifth
        m.tuningMode = hi::dsp::kTuningTet; m.tetSteps = 13; m.tetPeriodOct = std::log2(3.f); m.rootNote = 2;
        m.customMaskGeneric = degrees(13, {0, 2, 3, 5, 6, 8, 9, 11, 12});
    });
    checkSaveAndLoad("imported just tritave", [](PolyQuanta& m) {
        m.tuningMode = hi::dsp::kTuningImported; m.rootNote = 2;
        for (double ratio : {1.0, 25.0 / 21.0, 9.0 / 7.0, 7.0 / 5.0, 5.0 / 3.0, 9.0 / 5.0, 15.0 / 7.0, 7.0 / 3.0, 25.0 / 9.0})
            m.importedTuning.offsets.push_back(1200.0 * std::log2(ratio));
        m.importedTuning.periodCents = 1200.0 * std::log2(3.0);
        m.importedTuning.name = "Just tritave";
        m.customMaskGeneric = degrees(9, {0, 2, 3, 5, 7, 8});
    });
    if (failures) { std::fprintf(stderr, "Module checks FAILED: %d check(s)\n", failures); return 1; }
    std::printf("Module checks passed.\n");
    return 0;
}
