// Checks the real module where the core tests can't reach it: tuning switches through changeTuning and
// changeToUnequal, the Tuning and Scale menus driven through their own items, the Scale menu's presets in each
// kind of tuning, the offset knobs' Semitones, and a patch saved by dataToJson and loaded by dataFromJson into a
// new module. `make -C tests/harness module-check` builds and runs it, and it prints "Module checks passed." or
// each failed check.
#include "harness_common.hpp"
#include "../TuningLookups.hpp"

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

std::vector<int> stepsOf(const std::vector<uint8_t>& mask) {
    std::vector<int> out;
    for (size_t i = 0; i < mask.size(); ++i) if (mask[i]) out.push_back((int)i);
    return out;
}

bool sameTable(const hi::dsp::TuningTable& a, const hi::dsp::TuningTable& b) {
    return a.offsets == b.offsets && a.periodCents == b.periodCents && a.originCents == b.originCents && a.allowed == b.allowed &&
           a.midUp == b.midUp && a.midDn == b.midDn && a.maxStickUp == b.maxStickUp && a.name == b.name;
}

using pqtests::builtIn;
using pqtests::nonOctavePreset;

// Switching a non-octave tuning to an EDO, as an EDO row does, carries the root and the scale from the
// non-octave tuning's step count, not from the EDO setting left from before, and publishes the table that
// plays it.
void checkNonOctaveToEdo() {
    PolyQuanta* m = new PolyQuanta();
    m->tuningMode = hi::dsp::kTuningNonOctave; m->nonOctaveSteps = 9; m->nonOctavePeriodOct = std::log2(1.5f);
    m->edo = 31;                                   // the EDO the module last had
    m->rootNote = 2; m->customMaskGeneric = degrees(9, {0, 2, 3, 4, 5, 7, 8});
    m->scaleChanged();
    const std::vector<uint8_t> mask = m->customMaskGeneric;
    m->changeTuning(hi::dsp::kTuningEdo, m->edo, 1.f);
    const hi::music::mask::Retuned fromNonOctave = hi::music::mask::retuned(mask, 2, 9, 31);
    const hi::music::mask::Retuned fromStaleEdo = hi::music::mask::retuned(mask, 2, 31, 31);
    check(fromNonOctave.mask != fromStaleEdo.mask, "the check tells the non-octave step count from the stale EDO's");
    check(m->tuningMode == hi::dsp::kTuningEdo && m->edo == 31, "the switch lands on the EDO");
    check(m->customMaskGeneric == fromNonOctave.mask && m->rootNote == fromNonOctave.root, "the scale and root come from the 9 non-octave steps");
    check(sameTable(m->tables.latest(), hi::dsp::tableForSettings(hi::dsp::kTuningEdo, 31, 9, 0.f, {}, fromNonOctave.root, fromNonOctave.mask)),
          "the published table plays the carried scale");
    delete m;
}

// An unequal tuning can be left and entered like any other (Imported tunings can be left, Scales keep their
// shape across tunings): 12-EDO D major into Pythagorean plays Pythagorean major on D, back to 12-EDO plays
// D major again, and Pythagorean major into 53-EDO plays 53-EDO's Pythagorean Major, each publishing its table.
void checkUnequalTuningsCarryTheScale() {
    PolyQuanta* m = new PolyQuanta();
    const std::vector<uint8_t> major = degrees(12, {0, 2, 4, 5, 7, 9, 11});
    m->tuningMode = hi::dsp::kTuningEdo; m->edo = 12; m->rootNote = 2; m->customMaskGeneric = major;
    m->scaleChanged();
    const hi::dsp::UnequalTuning& pythagorean = builtIn("Pythagorean");
    m->changeToUnequal(pythagorean);
    check(m->tuningMode == hi::dsp::kTuningUnequal && m->unequalTuning.name == "Pythagorean", "picking Pythagorean plays it");
    check(m->rootNote == 2 && m->customMaskGeneric == major, "12-EDO D major carries into Pythagorean as major on D");
    check(sameTable(m->tables.latest(), hi::dsp::unequalTable(pythagorean, 2, major.data(), 12)), "the published table plays Pythagorean major on D");
    m->changeTuning(hi::dsp::kTuningEdo, 12, 1.f);
    check(m->tuningMode == hi::dsp::kTuningEdo && m->rootNote == 2 && m->customMaskGeneric == major,
          "leaving Pythagorean for 12-EDO plays D major again");
    m->rootNote = 0; m->scaleChanged();
    m->changeToUnequal(pythagorean);
    m->changeTuning(hi::dsp::kTuningEdo, 53, 1.f);
    const hi::music::Scale* scales53 = hi::music::scalesEDO(53);
    const hi::music::Scale* pythagoreanMajor = nullptr;
    for (int i = 0; i < hi::music::numScalesEDO(53); ++i) if (std::string(scales53[i].name) == "Pythagorean Major") pythagoreanMajor = &scales53[i];
    check(pythagoreanMajor && m->customMaskGeneric == pythagoreanMajor->mask && m->playingPreset() == pythagoreanMajor,
          "Pythagorean major in 53-EDO is 53-EDO's Pythagorean Major, which the Scale menu names");
    // 12-EDO C major into Otonal 8–16 plays the harmonics nearest its notes
    m->changeTuning(hi::dsp::kTuningEdo, 12, 1.f);
    m->rootNote = 0; m->setScaleMask(major);
    m->changeToUnequal(builtIn("Otonal 8–16"));
    check(m->rootNote == 0 && stepsOf(m->customMaskGeneric) == std::vector<int>({0, 1, 2, 3, 4, 5, 7}),
          "12-EDO C major carries into Otonal 8–16 as its nearest harmonics");
    delete m;
}

// The Scale menu's presets follow the tuning: an EDO's own, 12-EDO's for a 12-note unequal tuning of an
// octave, where picking Major plays the tuning's major and no MOS shows, and none for other unequal tunings.
void checkScalePresetsFollowTheTuning() {
    PolyQuanta* m = new PolyQuanta();
    check(m->presetScales().scales == hi::music::scalesEDO(12) && m->presetScales().count == hi::music::numScalesEDO(12),
          "12-EDO lists its own presets");
    m->changeToUnequal(builtIn("Werckmeister III"));
    const hi::music::scale::PresetScales twelve = m->presetScales();
    check(twelve.scales == hi::music::scalesEDO(12) && twelve.count == hi::music::numScalesEDO(12), "Werckmeister III lists 12-EDO's presets");
    int majorIndex = -1;
    for (int i = 0; i < twelve.count; ++i) if (std::string(twelve.scales[i].name) == "Scale: Major") majorIndex = i;
    if (majorIndex < 0) { check(false, "12-EDO has a preset named Scale: Major"); delete m; return; }
    m->scaleIndex = majorIndex;
    m->setScaleMask(hi::music::mask::fromPreset(twelve.scales[majorIndex], m->scaleSteps()));
    check(m->playingPreset() == &twelve.scales[majorIndex], "Major picked in Werckmeister III is named Major");
    check(stepsOf(m->tables.latest().allowed) == std::vector<int>({0, 2, 4, 5, 7, 9, 11}), "Major in Werckmeister III plays its notes 0 2 4 5 7 9 11");
    int mosM = 0, mosG = 0;
    check(!hi::music::mos::detectCurrentMOS(m, mosM, mosG), "no MOS shows in an unequal tuning, though Major is one in 12-EDO");
    // From 8-EDO with every note, named 8-EDO Chromatic, to Otonal 8–16 with the same 8 notes: no name
    m->changeTuning(hi::dsp::kTuningEdo, 8, 1.f);
    m->setScaleMask(hi::music::mask::full(8));
    check(m->playingPreset() == &hi::music::scalesEDO(8)[0], "8-EDO with every note is named 8-EDO Chromatic");
    m->changeToUnequal(builtIn("Otonal 8–16"));
    check(m->presetScales().scales == nullptr && m->playingPreset() == nullptr, "Otonal 8–16 lists no presets and names none");
    delete m;
}

// The offset knob's Semitones display and typing count the playing tuning's steps per octave, as process()
// snaps the offset, in every kind of tuning: typing 3 sets 3 steps, the field shows the steps the knob plays,
// and the output plays them.
void checkOffsetSemitones() {
    struct Case { const char* name; void (*set)(PolyQuanta&); };
    const Case cases[] = {
        {"12-EDO", [](PolyQuanta& m) { m.changeTuning(hi::dsp::kTuningEdo, 12, 1.f); }},
        {"19-EDO", [](PolyQuanta& m) { m.changeTuning(hi::dsp::kTuningEdo, 19, 1.f); }},
        {"Carlos Alpha", [](PolyQuanta& m) {
            const hi::music::NonOctavePreset& p = nonOctavePreset("Carlos Alpha");
            m.changeTuning(hi::dsp::kTuningNonOctave, p.steps, p.periodOct); }},
        {"Bohlen-Pierce", [](PolyQuanta& m) {
            const hi::music::NonOctavePreset& p = nonOctavePreset("Bohlen-Pierce");
            m.changeTuning(hi::dsp::kTuningNonOctave, p.steps, p.periodOct); }},
        {"Pythagorean", [](PolyQuanta& m) { m.changeToUnequal(builtIn("Pythagorean")); }},
        {"Otonal 8–16", [](PolyQuanta& m) { m.changeToUnequal(builtIn("Otonal 8–16")); }},
    };
    for (const Case& c : cases) {
        H h(1);
        c.set(*h.m);
        h.noSlew();
        h.m->qzEnabled[0] = false;
        h.m->snapOffsetModeCh[0] = 1;
        auto* q = dynamic_cast<hi::ui::SemitoneVoltQuantity*>(h.m->paramQuantities[PolyQuanta::OFF_PARAM[0]]);
        if (!q) { check(false, std::string(c.name) + ": the offset knob has a Semitones quantity"); continue; }
        const float spo = hi::dsp::stepsPerOctave(h.m->tables.latest());
        const std::string where = std::string(c.name) + ": ";
        q->setDisplayValueString("3");
        check(std::fabs(h.m->params[PolyQuanta::OFF_PARAM[0]].getValue() - 3.f / spo) < 1e-6f, where + "typing 3 sets 3 of the tuning's steps");
        h.m->params[PolyQuanta::OFF_PARAM[0]].setValue(3.3f / spo);
        check(q->getDisplayValueString() == "3 st", where + "the knob between steps 3 and 4 shows the step it plays, 3");
        for (int i = 0; i < 4; ++i) h.step();
        check(std::fabs(h.m->outputs[PolyQuanta::OUT_OUTPUT].getVoltage(0) - 3.f / spo) < 1e-5f, where + "the output plays 3 steps");
    }
}

// The stay-open items of a menu, in order, and the first whose text starts with `text`.
std::vector<hi::ui::menu::StayOpenItem*> itemsOf(rack::ui::Menu* menu) {
    std::vector<hi::ui::menu::StayOpenItem*> out;
    for (rack::widget::Widget* w : menu->children)
        if (auto* item = dynamic_cast<hi::ui::menu::StayOpenItem*>(w)) out.push_back(item);
    return out;
}
hi::ui::menu::StayOpenItem* itemStarting(rack::ui::Menu* menu, const std::string& text) {
    for (hi::ui::menu::StayOpenItem* item : itemsOf(menu))
        if (item->getText().compare(0, text.size(), text) == 0) return item;
    return nullptr;
}
std::vector<std::string> textsOf(rack::ui::Menu* menu) {
    std::vector<std::string> out;
    for (hi::ui::menu::StayOpenItem* item : itemsOf(menu)) out.push_back(item->getText());
    return out;
}

// The Tuning menu (One Tuning menu), built by appendTuningMenu and driven through its items' own text, value,
// tick and action, since MenuItem::step needs a window: it offers each group's tunings, picking one plays it,
// the header names it, and only the playing group shows a pick.
void checkTuningMenu() {
    PolyQuanta* m = new PolyQuanta();
    const std::vector<uint8_t> major = degrees(12, {0, 2, 4, 5, 7, 9, 11});
    rack::ui::Menu* menu = new rack::ui::Menu;
    appendTuningMenu(menu, m);
    hi::ui::menu::StayOpenItem* tuning = itemStarting(menu, "Tuning");
    if (!tuning) { check(false, "the menu has a Tuning item"); return; }
    check(tuning->getRightText() == "12-EDO (100.00¢)", "a new module's Tuning header names 12-EDO, with its step");
    rack::ui::Menu* groups = tuning->createChildMenu();
    check(textsOf(groups) == std::vector<std::string>({"EDO", "Non-octave", "Just intonation", "Historical temperaments"}),
          "the Tuning menu offers its four groups, in order");
    hi::ui::menu::StayOpenItem* edoItem = itemStarting(groups, "EDO");
    hi::ui::menu::StayOpenItem* nonOctaveItem = itemStarting(groups, "Non-octave");
    hi::ui::menu::StayOpenItem* justItem = itemStarting(groups, "Just intonation");
    hi::ui::menu::StayOpenItem* historicalItem = itemStarting(groups, "Historical temperaments");
    auto groupValues = [&]{
        return std::vector<std::string>({edoItem->getRightText(), nonOctaveItem->getRightText(), justItem->getRightText(),
                                         historicalItem->getRightText()});
    };
    check(groupValues() == std::vector<std::string>({"12 (100.00¢)", "", "", ""}), "only the EDO group shows its pick, 12");

    // EDO: the quick picks, then every EDO from 1 to 120 in four submenus
    rack::ui::Menu* edoMenu = edoItem->createChildMenu();
    std::vector<int> edos;
    std::vector<rack::ui::Menu*> ranges;
    for (const char* range : {"1-30", "31-60", "61-90", "91-120"}) {
        hi::ui::menu::StayOpenItem* rangeItem = itemStarting(edoMenu, range);
        if (!rangeItem) { check(false, std::string("the EDO menu has ") + range); continue; }
        ranges.push_back(rangeItem->createChildMenu());
        for (const std::string& row : textsOf(ranges.back())) edos.push_back(std::atoi(row.c_str()));
    }
    std::vector<int> oneTo120;
    for (int e = 1; e <= 120; ++e) oneTo120.push_back(e);
    check(edos == oneTo120, "the EDO menu offers every EDO from 1 to 120");
    hi::ui::menu::StayOpenItem* quick12 = itemStarting(edoMenu, "12 (100.00¢)");
    check(quick12 && quick12->isChecked(), "12-EDO's quick pick is ticked");

    // Non-octave, Just intonation and Historical temperaments offer their tunings
    rack::ui::Menu* nonOctaveMenu = nonOctaveItem->createChildMenu();
    std::vector<std::string> nonOctaveNames;
    for (const std::string& row : textsOf(nonOctaveMenu)) nonOctaveNames.push_back(row.substr(0, row.find(" — ")));
    check(nonOctaveNames == std::vector<std::string>({"Carlos Alpha", "Carlos Beta", "Carlos Gamma", "Bohlen-Pierce", "Golden Ratio",
                                                      "Fibonacci (5-tone)", "Fibonacci (8-tone)"}),
          "Non-octave offers the Carlos scales, Bohlen-Pierce, Golden Ratio and the Fibonacci tunings");
    rack::ui::Menu* justMenu = justItem->createChildMenu();
    check(textsOf(justMenu) == std::vector<std::string>({"Pythagorean", "5-limit just", "Otonal 8–16", "Utonal 16–8", "Odd harmonics"}),
          "Just intonation offers its five tunings");
    rack::ui::Menu* historicalMenu = historicalItem->createChildMenu();
    check(textsOf(historicalMenu) == std::vector<std::string>({"Quarter-comma meantone", "Werckmeister III", "Vallotti"}),
          "Historical temperaments offers its three tunings");

    // Picking a tuning through its row plays it, ticks it, and names it in the header and its group only. The
    // first pick starts from 24-EDO D major, step 4, so carrying it changes both the root's number and the scale.
    m->changeTuning(hi::dsp::kTuningEdo, 24, 1.f);
    m->rootNote = 4; m->setScaleMask(degrees(24, {0, 4, 8, 10, 14, 18, 22}));
    struct Pick { rack::ui::Menu* group; const char* row; const char* header; std::vector<std::string> values; };
    const Pick picks[] = {
        {justMenu, "Pythagorean", "Pythagorean", {"", "", "Pythagorean", ""}},
        {nonOctaveMenu, "Carlos Alpha", "Carlos Alpha", {"", "Carlos Alpha", "", ""}},
        {historicalMenu, "Vallotti", "Vallotti", {"", "", "", "Vallotti"}},
        {justMenu, "Odd harmonics", "Odd harmonics", {"", "", "Odd harmonics", ""}},
        {nonOctaveMenu, "Bohlen-Pierce", "Bohlen-Pierce", {"", "Bohlen-Pierce", "", ""}},
        {ranges.size() == 4 ? ranges[0] : edoMenu, "19 (", "19-EDO (63.16¢)", {"19 (63.16¢)", "", "", ""}},
    };
    for (const Pick& p : picks) {
        hi::ui::menu::StayOpenItem* row = itemStarting(p.group, p.row);
        if (!row) { check(false, std::string("a row named ") + p.row); continue; }
        row->action();
        check(row->isChecked(), std::string(p.row) + ": its row is ticked");
        int ticked = 0;
        for (rack::ui::Menu* g : {nonOctaveMenu, justMenu, historicalMenu})
            for (hi::ui::menu::StayOpenItem* item : itemsOf(g)) ticked += item->isChecked() ? 1 : 0;
        check(ticked == (p.group == nonOctaveMenu || p.group == justMenu || p.group == historicalMenu ? 1 : 0),
              std::string(p.row) + ": no other built-in row is ticked");
        check(tuning->getRightText() == p.header, std::string(p.row) + ": the header names it");
        check(groupValues() == p.values, std::string(p.row) + ": only its group shows its pick");
        if (std::string(p.row) == "Pythagorean")
            check(m->rootNote == 2 && m->customMaskGeneric == major, "picking Pythagorean from 24-EDO D major plays Pythagorean major on D");
    }
    check(m->tuningMode == hi::dsp::kTuningEdo && m->edo == 19, "the last pick, 19 from EDO, plays 19-EDO");

    // A non-octave tuning that is no preset, which no menu sets, names nothing
    m->tuningMode = hi::dsp::kTuningNonOctave; m->nonOctaveSteps = 9; m->nonOctavePeriodOct = std::log2(1.5f);
    m->scaleChanged();
    check(tuning->getRightText().empty() && nonOctaveItem->getRightText().empty(), "a non-octave tuning that is no preset names nothing");

    // The Scale menu's Degrees rows in 5-limit just with Root C: row 5, the 5/4, names E, 14 cents flat
    hi::ui::menu::StayOpenItem* fiveLimit = itemStarting(justMenu, "5-limit just");
    if (fiveLimit) fiveLimit->action();
    m->rootNote = 0; m->setScaleMask(degrees(12, {0, 2, 4, 5, 7, 9, 11}));
    rack::ui::Menu* scaleMenu = new rack::ui::Menu;
    appendScaleMenu(scaleMenu, m);
    hi::ui::menu::StayOpenItem* scaleItem = itemStarting(scaleMenu, "Scale");
    rack::ui::Menu* scaleSub = scaleItem ? scaleItem->createChildMenu() : nullptr;
    hi::ui::menu::StayOpenItem* degreesItem = scaleSub ? itemStarting(scaleSub, "Degrees") : nullptr;
    rack::ui::Menu* degreesMenu = degreesItem ? degreesItem->createChildMenu() : nullptr;
    hi::ui::menu::StayOpenItem* row5 = degreesMenu ? itemStarting(degreesMenu, "5 (") : nullptr;
    check(m->unequalTuning.name == "5-limit just" && row5 && row5->getText() == "5 (E -14¢)", "5-limit just's Degrees row 5 on C names E -14¢");

    for (rack::ui::Menu* sub : ranges) delete sub;
    for (rack::ui::Menu* sub : {degreesMenu, scaleSub, scaleMenu, edoMenu, nonOctaveMenu, justMenu, historicalMenu, groups, menu}) delete sub;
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
    check(loaded->tuningMode == saved->tuningMode && loaded->edo == saved->edo && loaded->nonOctaveSteps == saved->nonOctaveSteps &&
          loaded->nonOctavePeriodOct == saved->nonOctavePeriodOct && loaded->rootNote == saved->rootNote &&
          loaded->customMaskGeneric == saved->customMaskGeneric && loaded->scaleIndex == saved->scaleIndex,
          where + "the tuning, root, scale and picked preset load as saved");
    check(loaded->unequalTuning.offsets == saved->unequalTuning.offsets && loaded->unequalTuning.periodCents == saved->unequalTuning.periodCents &&
          loaded->unequalTuning.name == saved->unequalTuning.name, where + "the unequal tuning loads as saved");
    check(tuningValueText(loaded) == tuningValueText(saved), where + "the Tuning menu's header names the same tuning");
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
    // ParamQuantity's setValue goes through the engine, and deleting a menu through the event state
    initRackContext();
    APP->event = new rack::widget::EventState;
    checkNonOctaveToEdo();
    checkUnequalTuningsCarryTheScale();
    checkScalePresetsFollowTheTuning();
    checkSaveAndLoad("19-EDO", [](PolyQuanta& m) {
        m.tuningMode = hi::dsp::kTuningEdo; m.edo = 19; m.rootNote = 5;
        m.customMaskGeneric = degrees(19, {0, 3, 6, 8, 11, 14, 17});
    });
    checkSaveAndLoad("Bohlen-Pierce", [](PolyQuanta& m) {     // a period other than the default preset's
        m.tuningMode = hi::dsp::kTuningNonOctave; m.nonOctaveSteps = 13; m.nonOctavePeriodOct = nonOctavePreset("Bohlen-Pierce").periodOct;
        m.rootNote = 2;
        m.customMaskGeneric = degrees(13, {0, 2, 3, 5, 6, 8, 9, 11, 12});
    });
    checkSaveAndLoad("Vallotti", [](PolyQuanta& m) {
        m.changeToUnequal(builtIn("Vallotti"));
        m.rootNote = 9;
        m.customMaskGeneric = degrees(12, {0, 2, 3, 5, 7, 8, 10});
    });
    checkSaveAndLoad("unequal just tritave", [](PolyQuanta& m) {
        m.tuningMode = hi::dsp::kTuningUnequal; m.rootNote = 2;
        for (double ratio : {1.0, 25.0 / 21.0, 9.0 / 7.0, 7.0 / 5.0, 5.0 / 3.0, 9.0 / 5.0, 15.0 / 7.0, 7.0 / 3.0, 25.0 / 9.0})
            m.unequalTuning.offsets.push_back(1200.0 * std::log2(ratio));
        m.unequalTuning.periodCents = 1200.0 * std::log2(3.0);
        m.unequalTuning.name = "Just tritave";
        m.customMaskGeneric = degrees(9, {0, 2, 3, 5, 7, 8});
    });
    checkTuningMenu();
    checkOffsetSemitones();
    if (failures) { std::fprintf(stderr, "Module checks FAILED: %d check(s)\n", failures); return 1; }
    std::printf("Module checks passed.\n");
    return 0;
}
