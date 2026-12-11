// Checks the real module where the core tests can't reach it: tuning switches through changeTuning and changeToUnequal,
// importing Scala files through importScala, the Quantization section's menus driven through their own items, each
// knob's menu items and Apply to's rows, each changing exactly its channels, the name box's menu, its Copy settings to
// copying a channel's settings and knobs, with a copy playing the same through process(), each name box's rename as
// one undo step, and the jacks' names following the channels' names, the Scale menu's presets in each kind of tuning,
// the offsets' steps and their shares of the period across a tuning change, Rack's Randomize, the detune and the period
// shift through process(), the period shift's menu, the module menu's sections, every knob's label, number and unit and
// how it reads typed text, the switches' choices, the vibrato through process() with strum holding its note and each
// of its restarts, the menu sliders owning their quantities, the patches of patch_saves.hpp saved by dataToJson and
// loaded by dataFromJson into a new module and into one already set up, with every key in patch_keys.hpp by name and
// value, a patch lacking keys loading their defaults, Initialize returning the module to a new one's, each menu change as one step in
// Rack's undo history, named after its item, which Undo and Redo load, with the Root and Scale submenus following the
// tuning an undo puts back, and a menu's items doing nothing once the engine no longer has their module.
// `make -C tests/harness module-check` builds and runs it, and it prints "Module checks passed." or each failed check.
#include "harness_common.hpp"
#include <cstring>
#include <new>
#include <set>
#include <type_traits>
#include "../../src/core/ScaleDefs.hpp"
#include "../../src/core/ScaleMask.hpp"
#include "../../src/core/TuningPresets.hpp"
#include "patch_keys.hpp"
#include <nanosvg.h>
#include "patch_saves.hpp"
#include "../TableCompare.hpp"
#include "../TuningLookups.hpp"

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    if (!ok) { std::fprintf(stderr, "  Module check failed: %s\n", what.c_str()); ++failures; }
}

std::vector<int> stepsOf(const std::vector<uint8_t>& mask) {
    std::vector<int> out;
    for (size_t i = 0; i < mask.size(); ++i) if (mask[i]) out.push_back((int)i);
    return out;
}

using pqtests::builtIn;
using pqtests::nonOctavePreset;
using pqtests::sameTable;

// Switching a non-octave tuning to an EDO, as an EDO row does, carries the root and the scale from the
// non-octave tuning's step count, not from the EDO setting left from before, and publishes the table that
// plays it.
void checkNonOctaveToEdo() {
    PolyQuanta* m = new PolyQuanta();
    setTuning(*m, [](hi::dsp::TuningSettings& t) {
        t.tuningMode = hi::dsp::kTuningNonOctave; t.nonOctaveSteps = 9; t.nonOctavePeriodOct = std::log2(1.5f);
        t.edo = 31;                                // the EDO the module last had
        t.rootNote = 2; t.mask = maskFrom(9, {0, 2, 3, 4, 5, 7, 8});
    });
    const std::vector<uint8_t> mask = m->tuning.settings().mask;
    m->tuning.changeTuning(hi::dsp::kTuningEdo, m->tuning.settings().edo, 1.f);
    const hi::music::mask::Retuned fromNonOctave = hi::music::mask::retuned(mask, 2, 9, 31);
    const hi::music::mask::Retuned fromStaleEdo = hi::music::mask::retuned(mask, 2, 31, 31);
    check(fromNonOctave.mask != fromStaleEdo.mask, "the check tells the non-octave step count from the stale EDO's");
    check(m->tuning.settings().tuningMode == hi::dsp::kTuningEdo && m->tuning.settings().edo == 31, "the switch lands on the EDO");
    check(m->tuning.settings().mask == fromNonOctave.mask && m->tuning.settings().rootNote == fromNonOctave.root, "the scale and root come from the 9 non-octave steps");
    check(sameTable(m->tuning.latest(), hi::dsp::tableForSettings(hi::dsp::kTuningEdo, 31, 9, 0.f, {}, fromNonOctave.root, fromNonOctave.mask)),
          "the published table plays the carried scale");
    delete m;
}

// An unequal tuning can be left and entered like any other (Imported tunings can be left, Scales keep their
// shape across tunings): 12-EDO D major into Pythagorean plays Pythagorean major on D, back to 12-EDO plays
// D major again, and Pythagorean major into 53-EDO plays 53-EDO's Pythagorean Major, each publishing its table.
void checkUnequalTuningsCarryTheScale() {
    PolyQuanta* m = new PolyQuanta();
    const std::vector<uint8_t> major = maskFrom(12, {0, 2, 4, 5, 7, 9, 11});
    setTuning(*m, [&major](hi::dsp::TuningSettings& t) { t.tuningMode = hi::dsp::kTuningEdo; t.edo = 12; t.rootNote = 2; t.mask = major; });
    const hi::dsp::UnequalTuning& pythagorean = builtIn("Pythagorean");
    m->tuning.changeToUnequal(pythagorean);
    check(m->tuning.settings().tuningMode == hi::dsp::kTuningUnequal && m->tuning.settings().unequal.name == "Pythagorean", "picking Pythagorean plays it");
    check(m->tuning.settings().rootNote == 2 && m->tuning.settings().mask == major, "12-EDO D major carries into Pythagorean as major on D");
    check(sameTable(m->tuning.latest(), hi::dsp::unequalTable(pythagorean, 2, major.data(), 12)), "the published table plays Pythagorean major on D");
    m->tuning.changeTuning(hi::dsp::kTuningEdo, 12, 1.f);
    check(m->tuning.settings().tuningMode == hi::dsp::kTuningEdo && m->tuning.settings().rootNote == 2 && m->tuning.settings().mask == major,
          "leaving Pythagorean for 12-EDO plays D major again");
    m->tuning.setRoot(0);
    m->tuning.changeToUnequal(pythagorean);
    m->tuning.changeTuning(hi::dsp::kTuningEdo, 53, 1.f);
    const hi::music::Scale* scales53 = hi::music::scalesEDO(53);
    const hi::music::Scale* pythagoreanMajor = nullptr;
    for (int i = 0; i < hi::music::numScalesEDO(53); ++i) if (std::string(scales53[i].name) == "Pythagorean Major") pythagoreanMajor = &scales53[i];
    check(pythagoreanMajor && m->tuning.settings().mask == pythagoreanMajor->mask && m->tuning.playingPreset() == pythagoreanMajor,
          "Pythagorean major in 53-EDO is 53-EDO's Pythagorean Major, which the Scale menu names");
    // 12-EDO C major into Otonal 8–16 plays the harmonics nearest its notes
    m->tuning.changeTuning(hi::dsp::kTuningEdo, 12, 1.f);
    m->tuning.setRoot(0); m->tuning.setScaleMask(major);
    m->tuning.changeToUnequal(builtIn("Otonal 8–16"));
    check(m->tuning.settings().rootNote == 0 && stepsOf(m->tuning.settings().mask) == std::vector<int>({0, 1, 2, 3, 4, 5, 7}),
          "12-EDO C major carries into Otonal 8–16 as its nearest harmonics");
    delete m;
}

// The Scale menu's presets follow the tuning: an EDO's own, 12-EDO's for a 12-note unequal tuning of an
// octave, where picking Major plays the tuning's major and no MOS shows, and none for other unequal tunings.
void checkScalePresetsFollowTheTuning() {
    PolyQuanta* m = new PolyQuanta();
    check(m->tuning.presetScales().scales == hi::music::scalesEDO(12) && m->tuning.presetScales().count == hi::music::numScalesEDO(12),
          "12-EDO lists its own presets");
    m->tuning.changeToUnequal(builtIn("Werckmeister III"));
    const hi::music::scale::PresetScales twelve = m->tuning.presetScales();
    check(twelve.scales == hi::music::scalesEDO(12) && twelve.count == hi::music::numScalesEDO(12), "Werckmeister III lists 12-EDO's presets");
    int majorIndex = -1;
    for (int i = 0; i < twelve.count; ++i) if (std::string(twelve.scales[i].name) == "Scale: Major") majorIndex = i;
    if (majorIndex < 0) { check(false, "12-EDO has a preset named Scale: Major"); delete m; return; }
    m->tuning.pickPreset(majorIndex);
    check(m->tuning.playingPreset() == &twelve.scales[majorIndex], "Major picked in Werckmeister III is named Major");
    check(stepsOf(m->tuning.latest().allowed) == std::vector<int>({0, 2, 4, 5, 7, 9, 11}), "Major in Werckmeister III plays its notes 0 2 4 5 7 9 11");
    int mosM = 0, mosG = 0;
    check(!m->tuning.mos(mosM, mosG), "no MOS shows in an unequal tuning, though Major is one in 12-EDO");
    // From 8-EDO with every note, named 8-EDO Chromatic, to Otonal 8–16 with the same 8 notes: no name
    m->tuning.changeTuning(hi::dsp::kTuningEdo, 8, 1.f);
    m->tuning.setScaleMask(hi::music::mask::full(8));
    check(m->tuning.playingPreset() == &hi::music::scalesEDO(8)[0], "8-EDO with every note is named 8-EDO Chromatic");
    m->tuning.changeToUnequal(builtIn("Otonal 8–16"));
    check(m->tuning.presetScales().scales == nullptr && m->tuning.playingPreset() == nullptr, "Otonal 8–16 lists no presets and names none");
    delete m;
}

// Each offset plays whole steps of the playing tuning, as its knob reads them, in every kind of tuning (Offsets in
// steps): typing 3 sets 3 steps, the knob between steps 3 and 4 reads 3, and 0 V plays the note 3 steps up; and the
// channel's Scale scales the input and not the offsets (Channel scale before the offsets), so x2 of a period with +2
// steps plays the note 2 steps above two periods. In Pythagorean and Otonal 8–16, unequal tunings, a step is one of
// their notes.
void checkOffsetSteps() {
    struct Case { const char* name; void (*set)(PolyQuanta&); };
    const Case cases[] = {
        {"12-EDO", [](PolyQuanta& m) { m.tuning.changeTuning(hi::dsp::kTuningEdo, 12, 1.f); }},
        {"19-EDO", [](PolyQuanta& m) { m.tuning.changeTuning(hi::dsp::kTuningEdo, 19, 1.f); }},
        {"Carlos Alpha", [](PolyQuanta& m) {
            const hi::music::NonOctavePreset& p = nonOctavePreset("Carlos Alpha");
            m.tuning.changeTuning(hi::dsp::kTuningNonOctave, p.steps, p.periodOct); }},
        {"Bohlen-Pierce", [](PolyQuanta& m) {
            const hi::music::NonOctavePreset& p = nonOctavePreset("Bohlen-Pierce");
            m.tuning.changeTuning(hi::dsp::kTuningNonOctave, p.steps, p.periodOct); }},
        {"Pythagorean", [](PolyQuanta& m) { m.tuning.changeToUnequal(builtIn("Pythagorean")); }},
        {"Otonal 8–16", [](PolyQuanta& m) { m.tuning.changeToUnequal(builtIn("Otonal 8–16")); }},
    };
    for (const Case& c : cases) {
        H h(1);
        c.set(*h.m);
        h.noSlew();
        h.m->settings.channels[0].quantizeStrength = 0.f;
        auto* q = dynamic_cast<hi::ui::StepOffsetQuantity*>(h.m->paramQuantities[PolyQuanta::OFF_PARAM[0]]);
        if (!q) { check(false, std::string(c.name) + ": the offset knob counts steps"); continue; }
        const hi::dsp::TuningTable& table = h.m->tuning.latest();
        const float spo = hi::dsp::stepsPerOctave(table);
        const int n = table.size();
        auto note = [&table](int number) { return hi::dsp::noteVolts(hi::dsp::noteOfNumber(number, table), table); };
        auto plays = [&h](float in) {
            h.m->inputs[PolyQuanta::POLY_INPUT].setVoltage(in, 0);
            for (int i = 0; i < 4; ++i) h.step();
            return h.m->outputs[PolyQuanta::POLY_OUTPUT].getVoltage(0);
        };
        const std::string where = std::string(c.name) + ": ";
        q->setDisplayValueString("3");
        check(std::fabs(h.m->params[PolyQuanta::OFF_PARAM[0]].getValue() - 3.f / spo) < 1e-6f, where + "typing 3 sets 3 of the tuning's steps");
        h.m->params[PolyQuanta::OFF_PARAM[0]].setValue(3.3f / spo);
        check(q->getDisplayValueString() == "3" && q->getUnit() == " st", where + "the knob between steps 3 and 4 reads the step it plays, 3 st");
        check(std::fabs(plays(0.f) - note(3)) < 1e-5f, where + "0 V plays the note 3 steps up");
        h.m->params[PolyQuanta::OFF_PARAM[0]].setValue(2.f / spo);
        h.m->settings.channels[0].preScale = 2.f;
        check(std::fabs(plays(note(n)) - note(2 * n + 2)) < 1e-5f, where + "x2 of a period with +2 steps plays the note 2 steps above two periods");
    }
}

// An offset keeps its share of the tuning's period across a tuning change, on the new tuning's nearest step, counting
// an unequal tuning's steps by their average (Offsets in steps): 7 steps of 12-EDO read 11 steps in 19-EDO, whose period
// is the octave too, and play within half a step of 700 cents; read 8 in Bohlen-Pierce, 7/12 of its 13 steps, and play
// within half a step of 7/12 of its tritave, where keeping the pitch would read 5; read 5 in Otonal 8–16, 7/12 of its
// 8 notes, where they play the note 5 notes up; and read 7 again back in 12-EDO.
void checkOffsetAcrossTuningChange() {
    H h(1);
    h.noSlew();
    h.m->settings.channels[0].quantizeStrength = 0.f;
    rack::engine::ParamQuantity* q = h.m->paramQuantities[PolyQuanta::OFF_PARAM[0]];
    q->setDisplayValueString("7");
    struct Step { const char* name; void (*set)(PolyQuanta&); const char* reads; bool equal; };
    const Step steps[] = {
        {"19-EDO", [](PolyQuanta& m) { m.tuning.changeTuning(hi::dsp::kTuningEdo, 19, 1.f); }, "11", true},
        {"Bohlen-Pierce", [](PolyQuanta& m) {
            const hi::music::NonOctavePreset& p = nonOctavePreset("Bohlen-Pierce");
            m.tuning.changeTuning(hi::dsp::kTuningNonOctave, p.steps, p.periodOct); }, "8", true},
        {"Otonal 8–16", [](PolyQuanta& m) { m.tuning.changeToUnequal(builtIn("Otonal 8–16")); }, "5", false},
        {"12-EDO", [](PolyQuanta& m) { m.tuning.changeTuning(hi::dsp::kTuningEdo, 12, 1.f); }, "7", true},
    };
    for (const Step& st : steps) {
        st.set(*h.m);
        h.m->inputs[PolyQuanta::POLY_INPUT].setVoltage(0.f, 0);
        for (int i = 0; i < 4; ++i) h.step();
        const hi::dsp::TuningTable& table = h.m->tuning.latest();
        const int reads = std::atoi(st.reads);
        const float out = h.m->outputs[PolyQuanta::POLY_OUTPUT].getVoltage(0);
        const std::string where = std::string("7 steps of 12-EDO, then ") + st.name + ": ";
        check(q->getDisplayValueString() == st.reads, where + "the knob reads " + st.reads + " steps, not " + q->getDisplayValueString());
        check(std::fabs(out - hi::dsp::noteVolts(hi::dsp::noteOfNumber(reads, table), table)) < 1e-5f,
              where + "0 V plays the note " + st.reads + " notes up");
        if (st.equal) {
            const float halfStep = 0.5f / hi::dsp::stepsPerOctave(table);
            check(std::fabs(out - 7.f / 12.f * table.periodOct) <= halfStep, where + "it plays within half a step of 7/12 of the period");
        }
    }
}

// A patch's load keeps every knob as saved: a 12-EDO patch with an offset of 7 steps loaded into a module playing
// Bohlen-Pierce reads 7 steps of 12-EDO, its volts exactly as saved.
void checkLoadKeepsOffsetVolts() {
    const hi::music::NonOctavePreset& bp = nonOctavePreset("Bohlen-Pierce");
    const float sevenSteps = 7.f / 12.f;
    // Modules of the model, as Rack loads a patch's, whose JSON names its plugin and model
    PolyQuanta* saved = dynamic_cast<PolyQuanta*>(modelPolyQuanta->createModule());
    saved->params[PolyQuanta::OFF_PARAM[0]].setValue(sevenSteps);
    json_t* patch = saved->toJson();
    PolyQuanta* loaded = dynamic_cast<PolyQuanta*>(modelPolyQuanta->createModule());
    loaded->tuning.changeTuning(hi::dsp::kTuningNonOctave, bp.steps, bp.periodOct);
    loaded->fromJson(patch);
    check(loaded->params[PolyQuanta::OFF_PARAM[0]].getValue() == sevenSteps && loaded->tuning.periodOct() == 1.f,
          "a 12-EDO patch loaded into a module playing Bohlen-Pierce keeps its offset's volts as saved");
    json_decref(patch);
    delete saved; delete loaded;
}

// Channel 0's output after a few calls of 12-EDO C major, every slew off, in signal chain `pos`, round mode `round`
// and 0 cents of stickiness, with `in` at the input and `set` setting the rest.
float playsInCMajor(int pos, int round, float in, const std::function<void(PolyQuanta&)>& set) {
    H h(1);
    h.cfgEDO(12, 0, maskFrom(12, {0, 2, 4, 5, 7, 9, 11}));
    h.noSlew(); h.mode(pos, round, 0.f);
    set(*h.m);
    h.m->inputs[PolyQuanta::POLY_INPUT].setVoltage(in, 0);
    for (int i = 0; i < 4; ++i) h.step();
    return h.m->outputs[PolyQuanta::POLY_OUTPUT].getVoltage(0);
}

const int kPost = (int)hi::dsp::QuantizerSettings::Post, kPre = (int)hi::dsp::QuantizerSettings::Pre;
std::string chainName(int pos) { return pos == kPost ? "Slew -> Quantize: " : "Quantize -> Slew: "; }

// A channel's period shift moves its input before the quantizer (Period shift), so Up plays the neighbour above the
// shifted input in both signal chains (Up and Down): with the shift at +2, C4+30 cents plays D6, 2600 cents.
void checkShiftedNeighbour() {
    const float c4Up30 = 30.f / 1200.f, d6 = 26.f / 12.f;
    for (int pos : {kPost, kPre}) {
        check(std::fabs(playsInCMajor(pos, 2, c4Up30, [](PolyQuanta& m) { m.settings.channels[0].periodShift = 2; }) - d6) < 1e-6f,
              chainName(pos) + "Up with the period shift at +2: C4+30 cents plays D6");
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
// The menu's stay-open item whose text is exactly `text`.
hi::ui::menu::StayOpenItem* itemNamed(rack::ui::Menu* menu, const std::string& text) {
    for (hi::ui::menu::StayOpenItem* item : itemsOf(menu))
        if (item->getText() == text) return item;
    return nullptr;
}
// The first stay-open item of the menu's section labelled `section` whose text starts with `text`, such as the "Apply
// to" of the Detune section.
hi::ui::menu::StayOpenItem* itemInSection(rack::ui::Menu* menu, const std::string& section, const std::string& text) {
    bool inSection = false;
    for (rack::widget::Widget* w : menu->children) {
        if (auto* label = dynamic_cast<rack::ui::MenuLabel*>(w)) inSection = label->text == section;
        else if (auto* item = dynamic_cast<hi::ui::menu::StayOpenItem*>(w))
            if (inSection && item->getText().compare(0, text.size(), text) == 0) return item;
    }
    return nullptr;
}
// The item of Rack's own, which closes the menu, in the menu's section labelled `section` whose text is `text`.
rack::ui::MenuItem* closingItemInSection(rack::ui::Menu* menu, const std::string& section, const std::string& text) {
    bool inSection = false;
    for (rack::widget::Widget* w : menu->children) {
        if (auto* label = dynamic_cast<rack::ui::MenuLabel*>(w)) inSection = label->text == section;
        else if (auto* item = dynamic_cast<rack::ui::MenuItem*>(w))
            if (inSection && !dynamic_cast<hi::ui::menu::StayOpenItem*>(item) && item->text == text) return item;
    }
    return nullptr;
}
std::vector<std::string> textsOf(rack::ui::Menu* menu) {
    std::vector<std::string> out;
    for (hi::ui::menu::StayOpenItem* item : itemsOf(menu)) out.push_back(item->getText());
    return out;
}

// A Tuning menu's import that opens no file dialog and imports nothing.
void noImport(const hi::ui::menu::RecordStep&) {}

// The Tuning item's value, as the TUNING box shows it.
std::string tuningHeader(PolyQuanta* m) {
    rack::ui::Menu* menu = new rack::ui::Menu;
    menu->addChild(hi::ui::createTuningItem(m->tuning, noImport));
    hi::ui::menu::StayOpenItem* tuning = itemStarting(menu, "Tuning");
    const std::string header = tuning ? tuning->getRightText() : std::string("(no Tuning item)");
    delete menu;
    return header;
}

// The Tuning menu (One Tuning menu), built by createTuningItem and driven through its items' own text, value,
// tick and action, since MenuItem::step needs a window: it offers each group's tunings, picking one plays it,
// the header names it, and only the playing group shows a pick.
void checkTuningMenu() {
    PolyQuanta* m = new PolyQuanta();
    const std::vector<uint8_t> major = maskFrom(12, {0, 2, 4, 5, 7, 9, 11});
    rack::ui::Menu* menu = new rack::ui::Menu;
    menu->addChild(hi::ui::createTuningItem(m->tuning, noImport));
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
    hi::ui::menu::StayOpenItem* alphaRow = itemStarting(nonOctaveMenu, "Carlos Alpha");
    check(alphaRow && alphaRow->getText() == "Carlos Alpha — 9 steps / period (77.96¢)",
          "Carlos Alpha's row shows its steps and its step to two decimals");
    // The import, after the groups, closes the menu: Rack's own item, not a stay-open one
    rack::ui::MenuItem* importItem = nullptr;
    for (rack::widget::Widget* w : groups->children)
        if (auto* item = dynamic_cast<rack::ui::MenuItem*>(w))
            if (item->text == "Import Scala scale (.scl)…") importItem = item;
    check(importItem && !dynamic_cast<hi::ui::menu::StayOpenItem*>(importItem),
          "the Tuning menu offers \"Import Scala scale (.scl)…\", which closes the menu");
    rack::ui::Menu* justMenu = justItem->createChildMenu();
    check(textsOf(justMenu) == std::vector<std::string>({"Pythagorean", "5-limit just", "Otonal 8–16", "Utonal 16–8", "Odd harmonics"}),
          "Just intonation offers its five tunings");
    rack::ui::Menu* historicalMenu = historicalItem->createChildMenu();
    check(textsOf(historicalMenu) == std::vector<std::string>({"Quarter-comma meantone", "Werckmeister III", "Vallotti"}),
          "Historical temperaments offers its three tunings");

    // Picking a tuning through its row plays it, ticks it, and names it in the header and its group only. The
    // first pick starts from 24-EDO D major, step 4, so carrying it changes both the root's number and the scale.
    m->tuning.changeTuning(hi::dsp::kTuningEdo, 24, 1.f);
    m->tuning.setRoot(4); m->tuning.setScaleMask(maskFrom(24, {0, 4, 8, 10, 14, 18, 22}));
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
            check(m->tuning.settings().rootNote == 2 && m->tuning.settings().mask == major, "picking Pythagorean from 24-EDO D major plays Pythagorean major on D");
    }
    check(m->tuning.settings().tuningMode == hi::dsp::kTuningEdo && m->tuning.settings().edo == 19, "the last pick, 19 from EDO, plays 19-EDO");

    // A non-octave tuning that is no preset, which no menu sets, names nothing
    setTuning(*m, [](hi::dsp::TuningSettings& t) {
        t.tuningMode = hi::dsp::kTuningNonOctave; t.nonOctaveSteps = 9; t.nonOctavePeriodOct = std::log2(1.5f);
    });
    check(tuning->getRightText().empty() && nonOctaveItem->getRightText().empty(), "a non-octave tuning that is no preset names nothing");

    // The Scale menu's Degrees rows in 5-limit just with Root C: row 4, the 5/4, names E, 13.69 cents flat
    hi::ui::menu::StayOpenItem* fiveLimit = itemStarting(justMenu, "5-limit just");
    if (fiveLimit) fiveLimit->action();
    m->tuning.setRoot(0); m->tuning.setScaleMask(maskFrom(12, {0, 2, 4, 5, 7, 9, 11}));
    rack::ui::Menu* scaleMenu = new rack::ui::Menu;
    scaleMenu->addChild(hi::ui::createScaleItem(m->tuning));
    hi::ui::menu::StayOpenItem* scaleItem = itemStarting(scaleMenu, "Scale");
    rack::ui::Menu* scaleSub = scaleItem ? scaleItem->createChildMenu() : nullptr;
    hi::ui::menu::StayOpenItem* degreesItem = scaleSub ? itemStarting(scaleSub, "Degrees") : nullptr;
    rack::ui::Menu* degreesMenu = degreesItem ? degreesItem->createChildMenu() : nullptr;
    hi::ui::menu::StayOpenItem* row4 = degreesMenu ? itemStarting(degreesMenu, "4 (") : nullptr;
    check(m->tuning.settings().unequal.name == "5-limit just" && row4 && row4->getText() == "4 (E -13.69¢)", "5-limit just's Degrees row 4 on C names E -13.69¢");

    for (rack::ui::Menu* sub : ranges) delete sub;
    for (rack::ui::Menu* sub : {degreesMenu, scaleSub, scaleMenu, edoMenu, nonOctaveMenu, justMenu, historicalMenu, groups, menu}) delete sub;
    delete m;
}

// The rows of a Root or Degrees menu, through any submenus addRowsInSubmenus split it into.
std::vector<std::string> rowsOf(rack::ui::Menu* menu) {
    std::vector<std::string> out;
    for (hi::ui::menu::StayOpenItem* item : itemsOf(menu)) {
        if (item->buildSubmenu) {
            rack::ui::Menu* sub = item->createChildMenu();
            for (const std::string& row : rowsOf(sub)) out.push_back(row);
            delete sub;
        } else {
            out.push_back(item->getText());
        }
    }
    return out;
}

// The Root menu's rows and value, and the Degrees menu's rows, as createRootItem and createScaleItem build them.
struct NoteRows {
    std::vector<std::string> root, degrees;
    std::string rootValue;
};
NoteRows noteRowsOf(PolyQuanta* m) {
    NoteRows out;
    rack::ui::Menu* rootMenu = new rack::ui::Menu;
    rootMenu->addChild(hi::ui::createRootItem(m->tuning));
    if (hi::ui::menu::StayOpenItem* root = itemStarting(rootMenu, "Root")) {
        rack::ui::Menu* sub = root->createChildMenu();
        out.root = rowsOf(sub);
        out.rootValue = root->getRightText();
        delete sub;
    }
    rack::ui::Menu* scaleMenu = new rack::ui::Menu;
    scaleMenu->addChild(hi::ui::createScaleItem(m->tuning));
    if (hi::ui::menu::StayOpenItem* scale = itemStarting(scaleMenu, "Scale")) {
        rack::ui::Menu* scaleSub = scale->createChildMenu();
        if (hi::ui::menu::StayOpenItem* degrees = itemStarting(scaleSub, "Degrees")) {
            rack::ui::Menu* sub = degrees->createChildMenu();
            out.degrees = rowsOf(sub);
            delete sub;
        }
        delete scaleSub;
    }
    delete rootMenu;
    delete scaleMenu;
    return out;
}

// Every Root and Degrees row names its note's nearest 12-EDO note, with its offset to two decimals, in every kind
// of tuning, both counting from 0 (Notes named in 12-EDO); an unequal tuning's Root rows are the 12 plain names.
void checkNoteRows() {
    PolyQuanta* m = new PolyQuanta();
    m->tuning.changeTuning(hi::dsp::kTuningEdo, 12, 1.f);
    m->tuning.setRoot(0); m->tuning.setScaleMask(maskFrom(12, {0, 2, 4, 5, 7, 9, 11}));
    NoteRows rows = noteRowsOf(m);
    check(rows.degrees.size() == 12 && rows.degrees[0] == "0 (C)" && rows.degrees[4] == "4 (E)" && rows.degrees[7] == "7 (G)",
          "12-EDO's Degrees rows on C count from 0 and name C, E and G without offsets");
    check(rows.root.size() == 12 && rows.root[0] == "0 (C)" && rows.rootValue == "0 (C)", "12-EDO's Root rows count from 0, and Root shows 0 (C)");

    m->tuning.changeTuning(hi::dsp::kTuningEdo, 13, 1.f);
    m->tuning.setRoot(0); m->tuning.setScaleMask(hi::music::mask::full(13));
    rows = noteRowsOf(m);
    check(rows.degrees.size() == 13 && rows.degrees[2] == "2 (D -15.38¢)", "13-EDO's Degrees row 2 on C names D -15.38¢");
    check(rows.root.size() == 13 && rows.root[1] == "1 (C# -7.69¢)" && rows.degrees[1] == rows.root[1],
          "13-EDO's Root row 1 and, on C, Degrees row 1 both name C# -7.69¢");
    m->tuning.setRoot(1);
    rows = noteRowsOf(m);
    check(rows.rootValue == "1 (C# -7.69¢)" && rows.degrees[0] == "0 (C# -7.69¢)", "on root 1, Root shows it and Degrees row 0 names it");

    m->tuning.changeTuning(hi::dsp::kTuningEdo, 24, 1.f);
    m->tuning.setRoot(0);
    rows = noteRowsOf(m);
    int halfway = 0;
    for (int step = 1; step < 24 && rows.root.size() == 24 && rows.degrees.size() == 24; step += 2) {
        const std::string upper = std::to_string(step) + " (" + hi::music::noteName((step + 1) / 2) + " -50.00¢)";
        halfway += rows.root[(size_t)step] == upper && rows.degrees[(size_t)step] == upper;
    }
    check(halfway == 12, "24-EDO's odd Root and Degrees rows on C take the upper note's name, -50.00¢, in the plugin's build");

    const hi::music::NonOctavePreset& bp = nonOctavePreset("Bohlen-Pierce");
    m->tuning.changeTuning(hi::dsp::kTuningNonOctave, bp.steps, bp.periodOct);
    m->tuning.setRoot(0);
    rows = noteRowsOf(m);
    check(rows.root.size() == 13 && rows.root[1] == "1 (C# +46.30¢)", "Bohlen-Pierce's Root row 1 names C# +46.30¢");

    m->tuning.changeToUnequal(builtIn("5-limit just"));
    m->tuning.setRoot(0);
    rows = noteRowsOf(m);
    check(rows.root == std::vector<std::string>({"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"}) && rows.rootValue == "C",
          "5-limit just's Root menu lists the 12 plain note names");
    check(rows.degrees.size() == 12 && rows.degrees[0] == "0 (C)" && rows.degrees[4] == "4 (E -13.69¢)",
          "5-limit just's Degrees rows on C name C and, for the 5/4, E -13.69¢");

    // 53 rows split into two submenus, titled by their rows' numbers from 0
    m->tuning.changeTuning(hi::dsp::kTuningEdo, 53, 1.f);
    rack::ui::Menu* scaleMenu = new rack::ui::Menu;
    scaleMenu->addChild(hi::ui::createScaleItem(m->tuning));
    rack::ui::Menu* scaleSub = itemStarting(scaleMenu, "Scale")->createChildMenu();
    rack::ui::Menu* degreesSub = itemStarting(scaleSub, "Degrees")->createChildMenu();
    check(textsOf(degreesSub) == std::vector<std::string>({"0..26", "27..52"}), "53-EDO's Degrees submenus are titled from row 0");
    delete degreesSub; delete scaleSub; delete scaleMenu;
    delete m;
}

// The Stickiness menu's items and header show cents to two decimals, the header's limit rounded down to a
// hundredth (Stickiness limit, Cents to two decimals), and picking an item sets it and keeps the header current.
void checkStickinessMenu() {
    PolyQuanta* m = new PolyQuanta();
    m->tuning.changeTuning(hi::dsp::kTuningEdo, 31, 1.f);
    m->settings.quantizer.stickinessCents = 5.f;
    rack::ui::Menu* menu = new rack::ui::Menu;
    hi::ui::appendStickinessMenu(menu, m->settings.quantizer, m->tuning);
    hi::ui::menu::StayOpenItem* stickiness = itemStarting(menu, "Stickiness");
    if (!stickiness) { check(false, "the menu has a Stickiness item"); delete menu; delete m; return; }
    check(stickiness->getRightText() == "5.00¢ (max 15.48¢)", "31-EDO's Stickiness header shows 5.00¢ and its limit, 15.48¢");
    rack::ui::Menu* sub = stickiness->createChildMenu();
    check(textsOf(sub) == std::vector<std::string>({"0.00¢", "2.00¢", "5.00¢", "7.00¢", "10.00¢", "15.00¢", "20.00¢"}),
          "the Stickiness items show two decimals");
    hi::ui::menu::StayOpenItem* seven = itemStarting(sub, "7.00¢");
    if (seven) seven->action();
    check(m->settings.quantizer.stickinessCents == 7.f && seven && seven->isChecked() && stickiness->getRightText() == "7.00¢ (max 15.48¢)",
          "picking 7.00¢ sets it, ticks it, and the header follows");
    m->tuning.changeTuning(hi::dsp::kTuningEdo, 27, 1.f);
    check(stickiness->getRightText() == "7.00¢ (max 17.77¢)", "27-EDO's limit, 17.7778 cents, is rounded down to 17.77¢");
    m->tuning.changeTuning(hi::dsp::kTuningEdo, 120, 1.f);
    check(stickiness->getRightText() == "7.00¢ (max 4.00¢)", "120-EDO's limit, 4 cents, shows 4.00¢");
    delete sub; delete menu; delete m;
}

// Each channel's shift moves it by whole periods of the playing tuning (Period shift): +1 plays an octave higher in
// 12-EDO and 5-limit just and a tritave higher in Bohlen-Pierce, in both signal chains, and its items read "Octave
// shift" with "+1 oct" in the first two and "Period shift" with "+1 period" in Bohlen-Pierce.
void checkPeriodShift() {
    struct Case { const char* name; void (*set)(PolyQuanta&); bool octave; };
    const Case cases[] = {
        {"12-EDO", [](PolyQuanta& m) { m.tuning.changeTuning(hi::dsp::kTuningEdo, 12, 1.f); }, true},
        {"5-limit just", [](PolyQuanta& m) { m.tuning.changeToUnequal(builtIn("5-limit just")); }, true},
        {"Bohlen-Pierce", [](PolyQuanta& m) {
            const hi::music::NonOctavePreset& p = nonOctavePreset("Bohlen-Pierce");
            m.tuning.changeTuning(hi::dsp::kTuningNonOctave, p.steps, p.periodOct); }, false},
    };
    for (const Case& c : cases) {
        const std::string where = std::string(c.name) + ": ";
        for (int pos : {kPost, kPre}) {
            H h(1);
            c.set(*h.m);
            h.noSlew(); h.mode(pos, 1, 0.f);
            h.m->settings.channels[0].periodShift = 1;
            h.m->inputs[PolyQuanta::POLY_INPUT].setVoltage(0.f, 0);   // the tuning's first note, at middle C
            for (int i = 0; i < 4; ++i) h.step();
            const float period = (float)(h.m->tuning.latest().periodCents / 1200.0);
            check(std::fabs(h.m->outputs[PolyQuanta::POLY_OUTPUT].getVoltage(0) - period) < 1e-6f,
                  where + chainName(pos) + "a shift of +1 plays a period higher, " + (c.octave ? "an octave" : "a tritave"));
        }
        PolyQuanta* m = new PolyQuanta();
        c.set(*m);
        rack::ui::Menu* menu = new rack::ui::Menu;
        hi::ui::appendPeriodShiftItems(menu, m->settings.channels[3], m->tuning);
        hi::ui::menu::StayOpenItem* reset = itemStarting(menu, c.octave ? "Reset this channel's oct shift" : "Reset this channel's period shift");
        hi::ui::menu::StayOpenItem* shift = itemStarting(menu, c.octave ? "Octave shift" : "Period shift");
        check(reset && shift, where + (c.octave ? "the items read Octave shift" : "the items read Period shift"));
        if (!reset || !shift) { delete menu; delete m; continue; }
        rack::ui::Menu* sub = shift->createChildMenu();
        hi::ui::menu::StayOpenItem* plusOne = itemStarting(sub, c.octave ? "+1 oct" : "+1 period");
        if (plusOne) plusOne->action();
        check(plusOne && m->settings.channels[3].periodShift == 1 && plusOne->isChecked() && shift->getRightText() == (c.octave ? "+1 oct" : "+1 period"),
              where + "picking +1 sets channel 4's shift, ticks it, and the submenu shows it");
        check(itemStarting(sub, c.octave ? "-2 oct" : "-2 periods") != nullptr, where + "-2 reads in the tuning's unit");
        reset->action();
        check(m->settings.channels[3].periodShift == 0 && shift->getRightText() == "0", where + "the reset sets the shift to 0");
        delete sub; delete menu; delete m;
    }
}

// A PolyQuanta created from its model and added to the engine, as Rack adds one, so its JSON names its plugin and
// model, which loading it checks, Undo finds it by its id, and its menus' items find it there.
PolyQuanta* addedModule() {
    PolyQuanta* m = dynamic_cast<PolyQuanta*>(modelPolyQuanta->createModule());
    APP->engine->addModule(m);
    return m;
}
void removeModule(PolyQuanta* m) {
    APP->engine->removeModule(m);
    delete m;
}

// A knob's own menu items, as its menu shows them after Rack's (appendKnobMenu), for a module in the engine, as every
// module whose menu Rack shows is, since its items do nothing once the engine no longer has it.
rack::ui::Menu* knobMenu(PolyQuanta* m, int paramId) {
    rack::ui::Menu* menu = new rack::ui::Menu;
    appendKnobMenu(menu, m, paramId);
    return menu;
}

// The menu's sliders' quantities, by their labels.
std::map<std::string, rack::Quantity*> slidersOf(rack::ui::Menu* menu) {
    std::map<std::string, rack::Quantity*> out;
    for (rack::widget::Widget* w : menu->children)
        if (auto* slider = dynamic_cast<rack::ui::Slider*>(w)) out[slider->quantity->getLabel()] = slider->quantity;
    return out;
}

// The channel sets every "Apply to ▸" offers, with their channels by the panel's numbers (Batch menus).
struct PanelSet { std::string name; std::vector<int> channels; };
const std::vector<PanelSet>& panelSets() {
    static const std::vector<PanelSet> sets = {
        {"All", {1, 2, 3, 4, 5, 6, 7, 8}},
        {"Odd", {1, 3, 5, 7}},
        {"Even", {2, 4, 6, 8}},
    };
    return sets;
}
bool inSet(const PanelSet& set, int c) { return std::find(set.channels.begin(), set.channels.end(), c + 1) != set.channels.end(); }

// The texts of a menu's items, sorted, to compare which items it offers.
std::vector<std::string> sortedTextsOf(rack::ui::Menu* menu) {
    std::vector<std::string> out = textsOf(menu);
    std::sort(out.begin(), out.end());
    return out;
}

// The rows of channel `self`'s "Apply to ▸", counted from 0, with their channels by the panel's numbers: the sets,
// then each other channel alone, as "Ch. 1" to "Ch. 8" (Batch menus).
std::vector<PanelSet> applyToRows(int self) {
    std::vector<PanelSet> rows = panelSets();
    for (int c = 0; c < PolyQuanta::kChannels; ++c)
        if (c != self) rows.push_back({"Ch. " + std::to_string(c + 1), {c + 1}});
    return rows;
}

// The rows' names, in their order.
std::vector<std::string> namesOf(const std::vector<PanelSet>& rows) {
    std::vector<std::string> out;
    for (const PanelSet& row : rows) out.push_back(row.name);
    return out;
}

// The rows' names, sorted, to compare with the sorted texts of the menu offering them.
std::vector<std::string> sortedNames(const std::vector<PanelSet>& rows) {
    std::vector<std::string> out = namesOf(rows);
    std::sort(out.begin(), out.end());
    return out;
}

// "Apply to ▸" in channel 4's menu offers All, Odd and Even, then each other channel from Ch. 1 up, in that order
// (Batch menus), and each row gives a channel's value to exactly its set's channels: here channel 4's period shift,
// through the apply function a menu passes it.
void checkApplyTo() {
    for (const PanelSet& set : applyToRows(3)) {
        PolyQuanta* m = new PolyQuanta();
        hi::dsp::ChannelSettings* channels = m->settings.channels;
        channels[3].periodShift = 2;
        hi::ui::menu::StayOpenItem* applyTo = hi::ui::menu::createApplyToItem("Apply to", hi::ui::menu::channelSets(PolyQuanta::kChannels),
            PolyQuanta::kChannels, 3, [channels](int c){ channels[c].periodShift = channels[3].periodShift; });
        rack::ui::Menu* sub = applyTo->createChildMenu();
        check(applyTo->getText() == "Apply to" && textsOf(sub) == namesOf(applyToRows(3)),
              "Apply to offers All, Odd and Even, then each other channel from Ch. 1 up");
        hi::ui::menu::StayOpenItem* row = itemNamed(sub, set.name);
        if (row) row->action();
        for (int c = 0; c < PolyQuanta::kChannels; ++c)
            check(row && channels[c].periodShift == (inSet(set, c) || c == 3 ? 2 : 0),
                  "Apply to \"" + set.name + "\" " + (inSet(set, c) ? "gives" : "doesn't give") + " channel 4's value to channel " + std::to_string(c + 1));
        delete sub; delete applyTo; delete m;
    }
}

// Each channel's detune moves its output by cents after every other stage (Detune): +25¢ on E4 in C major plays 25.00¢
// above E4 in both signal chains, and the channel's readout shows it (Readouts show the output). During a strum start
// delay the channel holds its value and plays the detune on it once, and its "Apply to ▸" gives channel 4's detune to
// exactly the channels of the set picked.
void checkDetune() {
    auto detune = [](PolyQuanta& m) { m.settings.channels[0].detuneCents = 25.f; };
    const float e4 = 4.f / 12.f;
    for (int pos : {kPost, kPre}) {
        H h(1);
        h.cfgEDO(12, 0, maskFrom(12, {0, 2, 4, 5, 7, 9, 11}));
        h.noSlew(); h.mode(pos, 1, 0.f);
        detune(*h.m);
        h.m->inputs[PolyQuanta::POLY_INPUT].setVoltage(e4 + 0.01f, 0);
        for (int i = 0; i < 4; ++i) h.step();
        const float out = h.m->outputs[PolyQuanta::POLY_OUTPUT].getVoltage(0);
        check(rack::string::f("%.2f", (out - e4) * 1200.f) == "25.00", chainName(pos) + "+25 cents plays 25.00 cents above E4");
        check(h.m->engine.lastOut(0) == out, chainName(pos) + "the readout shows the detuned output");
    }
    {
        // Start-delay strum, Up, 5 ms apart: channel 2 waits 240 samples after each change, its first note included
        H h(2);
        h.noSlew(); h.mode(kPost, 1, 0.f);
        hi::dsp::StrumSettings& strum = h.m->settings.strum;
        strum.enabled = true; strum.direction = 0; strum.spreadMs = 5.f;
        h.m->settings.channels[1].detuneCents = 25.f;
        auto play = [&h](float a, float b, int samples) {
            h.m->inputs[PolyQuanta::POLY_INPUT].setVoltage(a, 0);
            h.m->inputs[PolyQuanta::POLY_INPUT].setVoltage(b, 1);
            for (int i = 0; i < samples; ++i) h.step();
            return h.m->outputs[PolyQuanta::POLY_OUTPUT].getVoltage(1);
        };
        const float g4 = 7.f / 12.f, c5 = 1.f, cents25 = 25.f / 1200.f;
        play(0.f, g4, 300);
        check(std::fabs(play(e4, c5, 120) - (g4 + cents25)) < 1e-6f, "a strum start delay holds G4 detuned by 25 cents, once");
        check(std::fabs(play(e4, c5, 200) - (c5 + cents25)) < 1e-6f, "after the delay, C5 plays detuned by 25 cents");
    }
    for (const PanelSet& set : applyToRows(3)) {
        PolyQuanta* m = addedModule();
        m->settings.channels[3].detuneCents = 12.5f;
        rack::ui::Menu* menu = knobMenu(m, PolyQuanta::OFF_PARAM[3]);
        hi::ui::menu::StayOpenItem* applyTo = itemInSection(menu, "Detune", "Apply to");
        rack::ui::Menu* sub = applyTo ? applyTo->createChildMenu() : nullptr;
        check(sub && sortedTextsOf(sub) == sortedNames(applyToRows(3)), "the detune's Apply to offers All, Odd, Even and each other channel");
        hi::ui::menu::StayOpenItem* row = sub ? itemNamed(sub, set.name) : nullptr;
        if (row) row->action();
        for (int c = 0; c < PolyQuanta::kChannels; ++c)
            check(row && m->settings.channels[c].detuneCents == (inSet(set, c) || c == 3 ? 12.5f : 0.f),
                  "the detune's Apply to \"" + set.name + "\" " + (inSet(set, c) ? "gives" : "doesn't give") + " channel 4's detune to channel " + std::to_string(c + 1));
        delete sub; delete menu; removeModule(m);
    }
}

// Each channel's quantize strength blends its input with its note (Quantize strength), in both signal chains: E4 +
// 0.04 V in C major, its note E4, plays half of the way from the input to E4 at 50%. With Up, an input from 0.001 V to
// 0.08 V plays D4, a note more than a factor of two from it, where a blend can miss by a float step, as input + (note −
// input) × 1 does from 0.019 V: at 100% each plays D4 exactly, and 0.01 V at 0% plays the input exactly (Raw voices at
// 0%). The Quantization section's "Apply to ▸" in channel 4's offset-knob menu gives its strength to exactly the
// channels of the set picked.
void checkQuantizeStrength() {
    const float e4 = 4.f / 12.f, in = e4 + 0.04f, nearZero = 0.01f;
    float d4 = 0.f;
    {
        H h(1);
        const hi::dsp::TuningTable& table = h.m->tuning.latest();
        d4 = hi::dsp::noteVolts(hi::dsp::noteOfNumber(2, table), table);
    }
    const int up = 2;
    for (int pos : {kPost, kPre}) {
        const float half = playsInCMajor(pos, 1, in, [](PolyQuanta& m) { m.settings.channels[0].quantizeStrength = 0.5f; });
        check(std::fabs(half - (in + (e4 - in) * 0.5f)) < 1e-6f, chainName(pos) + "a channel at 50% plays half of the way from its input to its note");
        {
            H h(1);
            h.cfgEDO(12, 0, maskFrom(12, {0, 2, 4, 5, 7, 9, 11}));
            h.noSlew(); h.mode(pos, up, 0.f);
            int missed = 0;
            for (int k = 1; k <= 80; ++k) {
                h.m->inputs[PolyQuanta::POLY_INPUT].setVoltage(0.001f * (float)k, 0);
                for (int i = 0; i < 4; ++i) h.step();
                if (h.m->outputs[PolyQuanta::POLY_OUTPUT].getVoltage(0) != d4) ++missed;
            }
            check(missed == 0, chainName(pos) + "Up, at 100%, every input from 0.001 V to 0.08 V plays D4 exactly");
        }
        check(playsInCMajor(pos, up, nearZero, [](PolyQuanta& m) { m.settings.channels[0].quantizeStrength = 0.f; }) == nearZero,
              chainName(pos) + "Up, a channel at 0% plays 0.01 V exactly, though its note would be D4");
    }
    for (const PanelSet& set : applyToRows(3)) {
        PolyQuanta* m = addedModule();
        m->settings.channels[3].quantizeStrength = 0.4f;
        rack::ui::Menu* menu = knobMenu(m, PolyQuanta::OFF_PARAM[3]);
        hi::ui::menu::StayOpenItem* applyTo = itemInSection(menu, "Quantization", "Apply to");
        rack::ui::Menu* sub = applyTo ? applyTo->createChildMenu() : nullptr;
        check(sub && sortedTextsOf(sub) == sortedNames(applyToRows(3)), "the strength's Apply to offers All, Odd, Even and each other channel");
        hi::ui::menu::StayOpenItem* row = sub ? itemNamed(sub, set.name) : nullptr;
        if (row) row->action();
        for (int c = 0; c < PolyQuanta::kChannels; ++c)
            check(row && m->settings.channels[c].quantizeStrength == (inSet(set, c) || c == 3 ? 0.4f : 1.f),
                  "the strength's Apply to \"" + set.name + "\" " + (inSet(set, c) ? "gives" : "doesn't give") + " channel 4's strength to channel " + std::to_string(c + 1));
        delete sub; delete menu; removeModule(m);
    }
}

// A channel's knobs' items reach only that channel: channel 6's slew item, its Scale, Quantize strength, Detune and
// vibrato sliders and its shift.
void checkChannelItems() {
    const int ch = 5;
    auto onlyChannel = [ch](PolyQuanta* m, std::function<bool(const hi::dsp::ChannelSettings&)> changed) {
        bool only = changed(m->settings.channels[ch]);
        for (int c = 0; c < PolyQuanta::kChannels; ++c) if (c != ch) only = only && !changed(m->settings.channels[c]);
        return only;
    };
    {
        PolyQuanta* m = addedModule();
        rack::ui::Menu* menu = knobMenu(m, PolyQuanta::SL_PARAM[ch]);
        hi::ui::menu::StayOpenItem* slew = itemStarting(menu, "Slew processing enabled");
        if (slew) slew->action();
        check(slew && onlyChannel(m, [](const hi::dsp::ChannelSettings& s) { return !s.slew; }) && !slew->isChecked(),
              "channel 6's slew item turns off only channel 6's slew, and unticks");
        delete menu; removeModule(m);
    }
    {
        PolyQuanta* m = addedModule();
        rack::ui::Menu* menu = knobMenu(m, PolyQuanta::OFF_PARAM[ch]);
        std::map<std::string, rack::Quantity*> sliders = slidersOf(menu);
        check(sliders.count("Quantize strength") && sliders["Quantize strength"]->getValue() == 100.f,
              "channel 6's Quantize strength shows a new module's 100 %");
        if (sliders.count("Scale (attenuverter)")) sliders["Scale (attenuverter)"]->setValue(-2.f);
        if (sliders.count("Quantize strength")) sliders["Quantize strength"]->setValue(40.f);
        if (sliders.count("Detune")) sliders["Detune"]->setValue(25.f);
        if (sliders.count("Rate")) sliders["Rate"]->setValue(7.5f);
        check(sliders.size() == 6 && onlyChannel(m, [](const hi::dsp::ChannelSettings& s) {
                  return s.preScale == -2.f && std::fabs(s.quantizeStrength - 0.4f) < 1e-6f && s.detuneCents == 25.f &&
                         s.vibrato.rateHz == 7.5f;
              }),
              "channel 6's Scale, Quantize strength, Detune and vibrato sliders set only channel 6's");
        check(sliders.count("Detune") && sliders["Detune"]->getString() == "Detune: 25.00¢", "the Detune slider reads \"Detune: 25.00¢\"");
        hi::ui::menu::StayOpenItem* shift = itemStarting(menu, "Octave shift");
        rack::ui::Menu* shiftSub = shift ? shift->createChildMenu() : nullptr;
        hi::ui::menu::StayOpenItem* up = shiftSub ? itemStarting(shiftSub, "+1 oct") : nullptr;
        if (up) up->action();
        check(up && onlyChannel(m, [](const hi::dsp::ChannelSettings& s) { return s.periodShift == 1; }), "channel 6's shift sets only channel 6's");
        delete shiftSub; delete menu; removeModule(m);
    }
}

// The Quantization section's other menus set their settings and show them: Signal chain, Round and Strum.
void checkQuantizationMenus() {
    PolyQuanta* m = new PolyQuanta();
    rack::ui::Menu* menu = new rack::ui::Menu;
    hi::ui::appendSignalChainMenu(menu, m->settings.quantizer);
    hi::ui::appendRoundMenu(menu, m->settings.quantizer);
    hi::ui::appendStrumMenu(menu, m->settings.strum);

    hi::ui::menu::StayOpenItem* chain = itemStarting(menu, "Signal chain");
    rack::ui::Menu* chainSub = chain ? chain->createChildMenu() : nullptr;
    hi::ui::menu::StayOpenItem* pre = chainSub ? itemStarting(chainSub, "Pitch-bend: Quantize → Slew") : nullptr;
    if (pre) pre->action();
    check(pre && m->settings.quantizer.position == hi::dsp::QuantizerSettings::Pre && pre->isChecked() && chain->getRightText() == "Quantize → Slew",
          "Signal chain: Quantize → Slew sets the chain, ticks it and shows it");

    hi::ui::menu::StayOpenItem* round = itemStarting(menu, "Round");
    rack::ui::Menu* roundSub = round ? round->createChildMenu() : nullptr;
    hi::ui::menu::StayOpenItem* up = roundSub ? itemNamed(roundSub, "Up") : nullptr;
    if (up) up->action();
    check(up && m->settings.quantizer.roundMode == 2 && up->isChecked() && round->getRightText() == "Up", "Round: Up sets the round mode, ticks it and shows it");

    hi::ui::menu::StayOpenItem* strum = itemStarting(menu, "Strum");
    rack::ui::Menu* strumSub = strum ? strum->createChildMenu() : nullptr;
    hi::ui::menu::StayOpenItem* enabled = strumSub ? itemStarting(strumSub, "Enabled") : nullptr;
    // The Strum item shows a summary of its settings in each state, as strumValueText writes it (Menus stay open)
    std::vector<std::string> strumShown;
    auto strumShows = [&](const std::string& state) {
        const std::string shown = strum ? strum->getRightText() : std::string();
        check(strum && shown == hi::ui::strumValueText(m->settings.strum), "Strum: its item shows its settings " + state);
        strumShown.push_back(shown);
    };
    strumShows("while off");
    if (enabled) enabled->action();
    check(enabled && m->settings.strum.enabled && m->settings.strum.spreadMs == 100.f, "Strum: Enabled turns strum on with a 100 ms spread");
    strumShows("once on");
    struct Pick { const char* submenu; const char* row; std::function<bool()> set; };
    const Pick picks[] = {
        {"Direction", "Random", [m]{ return m->settings.strum.direction == 2; }},
        {"Spread (ms)", "20", [m]{ return m->settings.strum.spreadMs == 20.f; }},
    };
    for (const Pick& p : picks) {
        hi::ui::menu::StayOpenItem* item = strumSub ? itemStarting(strumSub, p.submenu) : nullptr;
        rack::ui::Menu* sub = item ? item->createChildMenu() : nullptr;
        hi::ui::menu::StayOpenItem* row = sub ? itemNamed(sub, p.row) : nullptr;
        if (row) row->action();
        check(row && p.set() && row->isChecked() && item->getRightText() == p.row,
              std::string("Strum: ") + p.submenu + " " + p.row + " sets it, ticks it and shows it");
        strumShows(std::string("after ") + p.submenu + " " + p.row);
        delete sub;
    }
    if (enabled) enabled->action();
    check(enabled && !m->settings.strum.enabled && m->settings.strum.spreadMs == 0.f, "Strum: Enabled again turns strum off");
    strumShows("off again");
    check(strumShown.size() == 5 && strumShown[4] == strumShown[0] &&
              std::set<std::string>(strumShown.begin(), strumShown.begin() + 4).size() == 4,
          "Strum: its item's value changes with each setting, and is off's again once off");
    delete strumSub; delete roundSub; delete chainSub; delete menu; delete m;
}

// Whether two channels' vibratos hold the same four settings.
bool sameVibrato(const hi::dsp::VibratoSettings& a, const hi::dsp::VibratoSettings& b) {
    return a.on == b.on && a.rateHz == b.rateHz && a.depthCents == b.depthCents && a.delaySec == b.delaySec;
}

// Each channel's offset-knob menu has its own Vibrato section (Vibrato): channel 4's On turns its vibrato on and
// ticks, and its Rate, Depth and Delay sliders set its settings, the Depth showing cents to two decimals (Cents to two
// decimals), leaving every other channel's as they were. Its "Apply to ▸" gives all four to exactly the channels of
// the set picked.
void checkVibratoMenu() {
    PolyQuanta* m = addedModule();
    rack::ui::Menu* menu = knobMenu(m, PolyQuanta::OFF_PARAM[3]);
    const hi::dsp::VibratoSettings defaults;
    hi::dsp::VibratoSettings& v = m->settings.channels[3].vibrato;
    hi::ui::menu::StayOpenItem* on = itemNamed(menu, "On");
    check(on && !on->isChecked(), "Vibrato: channel 4's On starts unticked");
    if (on) on->action();
    check(on && v.on && on->isChecked(), "Vibrato: channel 4's On turns its vibrato on and ticks");
    std::map<std::string, rack::Quantity*> sliders = slidersOf(menu);
    check(sliders.count("Depth") && sliders["Depth"]->getString() == "Depth: 20.00¢", "Vibrato: Depth shows a new module's 20.00¢");
    if (sliders.count("Rate")) sliders["Rate"]->setValue(7.5f);
    if (sliders.count("Depth")) sliders["Depth"]->setValue(35.25f);
    if (sliders.count("Delay")) sliders["Delay"]->setValue(0.5f);
    check(v.rateHz == 7.5f && v.depthCents == 35.25f && v.delaySec == 0.5f, "Vibrato: Rate, Depth and Delay set channel 4's rate, depth and delay");
    check(sliders.count("Depth") && sliders["Depth"]->getString() == "Depth: 35.25¢", "Vibrato: Depth shows 35.25¢");
    bool othersKept = true;
    for (int c = 0; c < PolyQuanta::kChannels; ++c) othersKept = othersKept && (c == 3 || sameVibrato(m->settings.channels[c].vibrato, defaults));
    check(othersKept, "Vibrato: channel 4's menu leaves every other channel's vibrato as it was");
    delete menu; removeModule(m);

    for (const PanelSet& set : applyToRows(3)) {
        PolyQuanta* pm = new PolyQuanta();
        hi::dsp::VibratoSettings& four = pm->settings.channels[3].vibrato;
        four.on = true; four.rateHz = 7.5f; four.depthCents = 35.25f; four.delaySec = 0.5f;
        rack::ui::Menu* vibratoMenu = new rack::ui::Menu;
        hi::ui::appendVibratoItems(vibratoMenu, pm->settings.channels, PolyQuanta::kChannels, 3);
        hi::ui::menu::StayOpenItem* applyTo = itemStarting(vibratoMenu, "Apply to");
        rack::ui::Menu* sub = applyTo ? applyTo->createChildMenu() : nullptr;
        check(sub && sortedTextsOf(sub) == sortedNames(applyToRows(3)), "the vibrato's Apply to offers All, Odd, Even and each other channel");
        hi::ui::menu::StayOpenItem* row = sub ? itemNamed(sub, set.name) : nullptr;
        if (row) row->action();
        for (int c = 0; c < PolyQuanta::kChannels; ++c)
            check(row && sameVibrato(pm->settings.channels[c].vibrato, inSet(set, c) || c == 3 ? four : defaults),
                  "the vibrato's Apply to \"" + set.name + "\" " + (inSet(set, c) ? "gives" : "doesn't give") + " channel 4's vibrato to channel " + std::to_string(c + 1));
        delete sub; delete vibratoMenu; delete pm;
    }
}

// A module of `channels` channels in 12-EDO C major, every slew off, in signal chain `pos`, Nearest with no
// stickiness, with every channel's vibrato on at 5 Hz and 50 cents each way after a `delaySec` delay.
H* vibratoModule(int channels, int pos, float delaySec) {
    H* h = new H(channels);
    h->cfgEDO(12, 0, maskFrom(12, {0, 2, 4, 5, 7, 9, 11}));
    h->noSlew(); h->mode(pos, 1, 0.f);
    for (int c = 0; c < PolyQuanta::kChannels; ++c) {
        hi::dsp::VibratoSettings& v = h->m->settings.channels[c].vibrato;
        v.on = true; v.rateHz = 5.f; v.depthCents = 50.f; v.delaySec = delaySec;
    }
    return h;
}

// Channel c's output over the next n samples.
std::vector<float> outputsOver(H& h, int c, int n) {
    std::vector<float> out((size_t)n);
    for (int i = 0; i < n; ++i) { h.step(); out[(size_t)i] = h.m->outputs[PolyQuanta::POLY_OUTPUT].getVoltage(c); }
    return out;
}

// The first of `out` that isn't `note`, or -1.
int firstOff(const std::vector<float>& out, float note) {
    for (size_t i = 0; i < out.size(); ++i) if (out[i] != note) return (int)i;
    return -1;
}

// Whether every one of `out` from `from` on is within `cents` of `note`, and they span at least `spanCents`.
bool wobblesAround(const std::vector<float>& out, size_t from, float note, float cents, float spanCents) {
    if (from >= out.size()) return false;
    float bottom = out[from], top = out[from];
    for (size_t i = from; i < out.size(); ++i) {
        if (std::fabs(out[i] - note) > cents / 1200.f + 1e-6f) return false;
        bottom = std::min(bottom, out[i]); top = std::max(top, out[i]);
    }
    return top - bottom >= spanCents / 1200.f;
}

// The vibrato through process() in both signal chains (Vibrato): turned on, a note plays exactly for its 0.1 s delay
// and then wobbles 50 cents each way around it; a new note plays exactly from its first sample and restarts the
// delay; turned off, the note plays exactly; and the readouts show each output, vibrato included (Readouts show the
// output).
void checkVibratoThroughProcess() {
    const float e4 = 4.f / 12.f;
    for (int pos : {kPost, kPre}) {
        H* h = vibratoModule(1, pos, 0.1f);
        std::vector<float> out = outputsOver(*h, 0, 24000);
        const int onset = firstOff(out, 0.f);
        check(onset >= 4801 && onset <= 4803, chainName(pos) + "C4 plays exactly for the vibrato's 0.1 s delay");
        check(onset > 0 && wobblesAround(out, (size_t)onset, 0.f, 50.f, 99.f), chainName(pos) + "then it wobbles 50 cents each way");
        check(h->m->engine.lastOut(0) == out.back(), chainName(pos) + "the readout shows the output, vibrato included");
        h->m->inputs[PolyQuanta::POLY_INPUT].setVoltage(e4, 0);
        out = outputsOver(*h, 0, 24000);
        const int restart = firstOff(out, e4);
        check(out[0] == e4 && restart >= 4801 && restart <= 4803, chainName(pos) + "E4 plays exactly from its first sample through the restarted delay");
        check(restart > 0 && wobblesAround(out, (size_t)restart, e4, 50.f, 99.f), chainName(pos) + "then E4 wobbles 50 cents each way");
        h->m->settings.channels[0].vibrato.on = false;
        out = outputsOver(*h, 0, 100);
        check(firstOff(out, e4) < 0, chainName(pos) + "with vibrato off, E4 plays exactly");
        delete h;
    }
}

// vibratoModule's vibrato `samples` after its cycle started, in volts: 50 cents times sin(2π × 5 Hz × time), at the
// harness's sample time.
double vibratoAt(long samples, double hz = 5.0, double cents = 50.0) {
    return cents / 1200.0 * std::sin(6.283185307179586 * hz * (double)samples * (double)(1.f / 48000.f));
}

// Whether out[from] to out[to - 1] each play `note` plus vibratoModule's vibrato, its cycle `phaseSamples` in at
// `from`, within 1e-6 V.
bool followsVibrato(const std::vector<float>& out, size_t from, size_t to, float note, long phaseSamples, double hz = 5.0,
                    double cents = 50.0) {
    if (from >= to || to > out.size()) return false;
    for (size_t i = from; i < to; ++i)
        if (std::fabs(out[i] - (note + vibratoAt(phaseSamples + (long)(i - from), hz, cents))) > 1e-6) return false;
    return true;
}

// A strum start delay holds the note while its vibrato keeps running on top (Strum holds the note), and the new note
// restarts the vibrato when it's heard, in both signal chains: two channels at C4 and E4, their vibratos 0.75 of a
// cycle in, where a restart would show, move to D4 and F4, strummed upward 100 ms apart. Channel 1 plays D4 at once
// with its vibrato restarted; channel 2 holds E4 through its 100 ms start delay, its vibrato carrying on its cycle,
// then plays F4 with its vibrato restarted.
void checkStrumHoldsTheNote() {
    const float c4 = 0.f, d4 = 2.f / 12.f, e4 = 4.f / 12.f, f4 = 5.f / 12.f;
    const long warmUp = 26400;                         // 2.75 cycles at 5 Hz
    for (int pos : {kPost, kPre}) {
        H* h = vibratoModule(2, pos, 0.f);
        h->m->inputs[PolyQuanta::POLY_INPUT].setVoltage(c4, 0);
        h->m->inputs[PolyQuanta::POLY_INPUT].setVoltage(e4, 1);
        const std::vector<float> before = outputsOver(*h, 1, (int)warmUp);
        hi::dsp::StrumSettings& strum = h->m->settings.strum;
        strum.enabled = true; strum.direction = 0; strum.spreadMs = 100.f;
        h->m->inputs[PolyQuanta::POLY_INPUT].setVoltage(d4, 0);
        h->m->inputs[PolyQuanta::POLY_INPUT].setVoltage(f4, 1);
        std::vector<float> first, second;
        for (int i = 0; i < 9600; ++i) {
            h->step();
            first.push_back(h->m->outputs[PolyQuanta::POLY_OUTPUT].getVoltage(0));
            second.push_back(h->m->outputs[PolyQuanta::POLY_OUTPUT].getVoltage(1));
        }
        check(followsVibrato(before, 0, before.size(), e4, 0), chainName(pos) + "Strum: before the change, E4's vibrato runs from its start");
        check(followsVibrato(first, 0, first.size(), d4, 0), chainName(pos) + "Strum: the first channel plays D4 at once, its vibrato restarted");
        size_t heard = 0;
        while (heard < second.size() && second[heard] != f4) ++heard;
        check(heard >= 4799 && heard <= 4803, chainName(pos) + "Strum: the second channel's start delay holds it for 100 ms");
        check(followsVibrato(second, 0, heard, e4, warmUp),
              chainName(pos) + "Strum: through its start delay the second channel holds E4, its vibrato carrying on its cycle");
        check(followsVibrato(second, heard, second.size(), f4, 0), chainName(pos) + "Strum: then it plays F4, its vibrato restarted");
        delete h;
    }
}

// Turning the vibrato on, Initialize, and a channel joining after a width change each restart a playing vibrato, in
// both signal chains: after each, the note plays exactly for the vibrato's 0.1 s delay, then moves.
void checkVibratoRestarts() {
    const float c4 = 0.f, e4 = 4.f / 12.f;
    // The output of channel c plays `note` exactly for the delay, then moves.
    auto restarted = [](H& h, int c, float note) {
        const std::vector<float> out = outputsOver(h, c, 9600);
        const int moves = firstOff(out, note);
        return moves >= 4801 && moves <= 4803;
    };
    for (int pos : {kPost, kPre}) {
        H* h = vibratoModule(1, pos, 0.1f);
        h->m->inputs[PolyQuanta::POLY_INPUT].setVoltage(c4, 0);
        outputsOver(*h, 0, 24000);
        h->m->settings.channels[0].vibrato.on = false;
        outputsOver(*h, 0, 100);
        h->m->settings.channels[0].vibrato.on = true;
        check(restarted(*h, 0, c4), chainName(pos) + "turning the vibrato off and on mid-note restarts its delay");
        delete h;

        // Two channels, then one, then two again, with no fade, so only the channel that joins starts again
        H* w = vibratoModule(2, pos, 0.1f);
        w->m->settings.output.fadeSec = 0.f;
        w->m->inputs[PolyQuanta::POLY_INPUT].setVoltage(c4, 0);
        w->m->inputs[PolyQuanta::POLY_INPUT].setVoltage(e4, 1);
        outputsOver(*w, 1, 24000);
        w->m->inputs[PolyQuanta::POLY_INPUT].channels = 1;
        outputsOver(*w, 0, 4800);
        w->m->inputs[PolyQuanta::POLY_INPUT].channels = 2;
        w->m->inputs[PolyQuanta::POLY_INPUT].setVoltage(e4, 1);
        check(restarted(*w, 1, e4), chainName(pos) + "a channel joining after a width change restarts its vibrato's delay");
        delete w;
    }
}

// Each channel plays its own vibrato, in both signal chains: C4 at 5 Hz and 50 cents and E4 at 7 Hz and 20 cents, each
// on every sample its note plus its own vibrato from its start; and G4, its vibrato off beside them, plays exactly.
void checkVibratoPerChannel() {
    const float c4 = 0.f, e4 = 4.f / 12.f, g4 = 7.f / 12.f;
    for (int pos : {kPost, kPre}) {
        H* h = vibratoModule(3, pos, 0.f);
        h->m->settings.channels[1].vibrato.rateHz = 7.f;
        h->m->settings.channels[1].vibrato.depthCents = 20.f;
        h->m->settings.channels[2].vibrato.on = false;
        h->m->inputs[PolyQuanta::POLY_INPUT].setVoltage(c4, 0);
        h->m->inputs[PolyQuanta::POLY_INPUT].setVoltage(e4, 1);
        h->m->inputs[PolyQuanta::POLY_INPUT].setVoltage(g4, 2);
        std::vector<float> first, second, third;
        for (int i = 0; i < 12000; ++i) {
            h->step();
            first.push_back(h->m->outputs[PolyQuanta::POLY_OUTPUT].getVoltage(0));
            second.push_back(h->m->outputs[PolyQuanta::POLY_OUTPUT].getVoltage(1));
            third.push_back(h->m->outputs[PolyQuanta::POLY_OUTPUT].getVoltage(2));
        }
        check(followsVibrato(first, 0, first.size(), c4, 0), chainName(pos) + "channel 1 plays C4 with its vibrato at 5 Hz and 50 cents");
        check(followsVibrato(second, 0, second.size(), e4, 0, 7.0, 20.0), chainName(pos) + "channel 2 plays E4 with its vibrato at 7 Hz and 20 cents");
        check(firstOff(third, g4) < 0, chainName(pos) + "channel 3, its vibrato off, plays G4 exactly");
        delete h;
    }
}

// The vibrato restarts on a change of the note the quantizer plays at every strength above 0%, and at 0%, which plays
// no note, neither turning a channel down to it nor its input moving restarts it (Vibrato), in both signal chains. At
// 50% a channel on C4, its vibrato 0.75 of a cycle in, moves to 0.02 V above E4 and plays halfway from its input to
// E4, its vibrato restarted. A channel at 50% on E4, its vibrato 0.75 of a cycle in, turned to 0% as its input moves
// 0.02 V above E4, plays its input with its vibrato carrying on its cycle.
void checkVibratoAtHalfAndTurnedToZero() {
    const float c4 = 0.f, e4 = 4.f / 12.f, above = e4 + 0.02f;
    const long warmUp = 26400;                         // 2.75 cycles at 5 Hz
    for (int pos : {kPost, kPre}) {
        for (bool toZero : {false, true}) {
            H* h = vibratoModule(1, pos, 0.f);
            const float start = toZero ? e4 : c4;
            h->m->settings.channels[0].quantizeStrength = 0.5f;
            h->m->inputs[PolyQuanta::POLY_INPUT].setVoltage(start, 0);
            const std::vector<float> before = outputsOver(*h, 0, (int)warmUp);
            if (toZero) h->m->settings.channels[0].quantizeStrength = 0.f;
            h->m->inputs[PolyQuanta::POLY_INPUT].setVoltage(above, 0);
            const std::vector<float> after = outputsOver(*h, 0, 9600);
            const std::string where = chainName(pos) + "at 50%, ";
            check(followsVibrato(before, 0, before.size(), start, 0), where + (toZero ? "E4" : "C4") + " plays with its vibrato from its start");
            if (toZero)
                check(followsVibrato(after, 0, after.size(), above, warmUp),
                      where + "turned to 0% as its input moves above E4, it plays the input, its vibrato carrying on its cycle");
            else
                check(followsVibrato(after, 0, after.size(), hi::dsp::strengthBlend(e4, above, 0.5f), 0),
                      where + "the move above E4 plays halfway from its input to E4, its vibrato restarted");
            delete h;
        }
    }
}

// A channel's detune and its vibrato both play on top of its note, in both signal chains: C4 with a detune of +25
// cents and the vibrato at no delay plays, on every sample, C4 + 25 cents + the vibrato from its start.
void checkDetuneAndVibrato() {
    const float c4 = 0.f, detune = 25.f / 1200.f;
    for (int pos : {kPost, kPre}) {
        H* h = vibratoModule(1, pos, 0.f);
        h->m->settings.channels[0].detuneCents = 25.f;
        h->m->inputs[PolyQuanta::POLY_INPUT].setVoltage(c4, 0);
        const std::vector<float> out = outputsOver(*h, 0, 12000);
        check(followsVibrato(out, 0, out.size(), c4 + detune, 0), chainName(pos) + "a detune of +25 cents and the vibrato both play on C4");
        delete h;
    }
}

// Whether two channels hold the same settings, every field of ChannelSettings.
bool sameChannel(const hi::dsp::ChannelSettings& a, const hi::dsp::ChannelSettings& b) {
    return a.quantizeStrength == b.quantizeStrength && a.slew == b.slew && a.everyNote == b.everyNote &&
           a.constantTime == b.constantTime && a.periodShift == b.periodShift && a.preScale == b.preScale &&
           a.detuneCents == b.detuneCents && sameVibrato(a.vibrato, b.vibrato);
}

// Sets every setting of channel c, counted from 0, off its default, and moves its offset knob 2 steps of 12-EDO up and
// its slew knob to 0.3.
void setChannelOffDefaults(PolyQuanta* m, int c) {
    hi::dsp::ChannelSettings& s = m->settings.channels[c];
    s.quantizeStrength = 0.8f; s.slew = false; s.everyNote = true; s.constantTime = false; s.periodShift = 1;
    s.preScale = 0.5f; s.detuneCents = 12.5f;
    s.vibrato.on = true; s.vibrato.rateHz = 7.5f; s.vibrato.depthCents = 35.25f; s.vibrato.delaySec = 0.01f;
    m->params[(size_t)PolyQuanta::OFF_PARAM[c]].setValue(2.f / 12.f);
    m->params[(size_t)PolyQuanta::SL_PARAM[c]].setValue(0.3f);
}

// The name box's menu of channel `c`, counted from 0, as a right click on `box` builds it (appendNameBoxMenu), for a
// module in the engine, as every module whose menu Rack shows is.
rack::ui::Menu* nameBoxMenu(PolyQuanta* m, int c, rack::ui::TextField* box = nullptr) {
    rack::ui::Menu* menu = new rack::ui::Menu;
    appendNameBoxMenu(menu, m, c, box);
    return menu;
}

// A module whose channels each hold their own detune, name and knobs, every knob of each channel's block at a value
// of its own, which a knob that snaps to whole values holds as one, as a patch loads it, so a channel copied to can be
// told from one left alone, with channel `from`'s every other setting off its default.
PolyQuanta* copyModule(int from) {
    PolyQuanta* m = addedModule();
    for (int c = 0; c < PolyQuanta::kChannels; ++c) m->settings.channels[c].detuneCents = (float)c;
    setChannelOffDefaults(m, from);
    for (int c = 0; c < PolyQuanta::kChannels; ++c) {
        m->names.names[c] = "VOICE " + std::to_string(c + 1);
        for (int k = 0; k < PolyQuanta::kBlockKnobs; ++k) {
            const int id = PolyQuanta::blockKnob(c, k).id;
            const rack::engine::ParamQuantity* q = m->paramQuantities[(size_t)id];
            m->params[(size_t)id].setValue(q->snapEnabled ? q->minValue + (float)(c % (int)(q->maxValue - q->minValue + 1.f))
                                                          : q->minValue + (q->maxValue - q->minValue) * (0.1f + 0.05f * (float)k + 0.003f * (float)c));
        }
    }
    return m;
}

// Every param's value, by its id.
std::vector<float> knobValues(PolyQuanta* m) {
    std::vector<float> out;
    for (int id = 0; id < PolyQuanta::PARAMS_LEN; ++id) out.push_back(m->params[(size_t)id].getValue());
    return out;
}

// "Copy settings to ▸" in channel 4's name box menu offers All, Odd, Even and each other channel, and each row gives
// channel 4's every setting and every knob of its block to exactly that row's channels, leaving every other channel,
// every other knob and every channel's name as they were (Copy a channel).
void checkCopyChannel() {
    const int from = 3;
    for (const PanelSet& row : applyToRows(from)) {
        PolyQuanta* m = copyModule(from);
        hi::dsp::ChannelSettings before[PolyQuanta::kChannels];
        for (int c = 0; c < PolyQuanta::kChannels; ++c) before[c] = m->settings.channels[c];
        const std::vector<float> knobsBefore = knobValues(m);
        const hi::dsp::ChannelNames namesBefore = m->names;
        std::vector<float> knobsExpected = knobsBefore;
        for (int c = 0; c < PolyQuanta::kChannels; ++c)
            if (inSet(row, c))
                for (int k = 0; k < PolyQuanta::kBlockKnobs; ++k)
                    knobsExpected[(size_t)PolyQuanta::blockKnob(c, k).id] = knobsBefore[(size_t)PolyQuanta::blockKnob(from, k).id];
        rack::ui::Menu* menu = nameBoxMenu(m, from);
        hi::ui::menu::StayOpenItem* copy = itemNamed(menu, "Copy settings to");
        rack::ui::Menu* sub = copy ? copy->createChildMenu() : nullptr;
        check(sub && sortedTextsOf(sub) == sortedNames(applyToRows(from)),
              "Copy settings to offers All, Odd, Even and each other channel");
        hi::ui::menu::StayOpenItem* item = sub ? itemNamed(sub, row.name) : nullptr;
        if (item) item->action();
        for (int c = 0; c < PolyQuanta::kChannels; ++c) {
            const int expected = inSet(row, c) ? from : c;
            check(item && sameChannel(m->settings.channels[c], before[expected]),
                  "Copy settings to \"" + row.name + "\" " + (inSet(row, c) ? "gives" : "doesn't give") + " channel 4's settings to channel " + std::to_string(c + 1));
            check(m->names.names[c] == namesBefore.names[c],
                  "Copy settings to \"" + row.name + "\" leaves channel " + std::to_string(c + 1) + "'s name");
        }
        const std::vector<float> knobsAfter = knobValues(m);
        for (int id = 0; id < PolyQuanta::PARAMS_LEN; ++id)
            check(item && knobsAfter[(size_t)id] == knobsExpected[(size_t)id],
                  "Copy settings to \"" + row.name + "\" " + (knobsExpected[(size_t)id] != knobsBefore[(size_t)id] ? "gives channel 4's" : "leaves") +
                      " param " + std::to_string(id) + " (" + m->paramQuantities[(size_t)id]->getLabel() + ")");
        delete sub; delete menu; removeModule(m);
    }
}

// A copy plays the same (Copy a channel), in both signal chains: channel 1, with every setting off its default, its
// slew back on, and its offset and slew knobs moved, copied to channel 2, whose slew is off, through its name box's
// "Copy settings to ▸", then both fed the same notes in 12-EDO C major, plays the same output as channel 2 on every
// sample, through each note's glide and vibrato.
void checkCopyPlaysTheSame() {
    for (int pos : {kPost, kPre}) {
        H h(2);
        h.cfgEDO(12, 0, maskFrom(12, {0, 2, 4, 5, 7, 9, 11}));
        h.mode(pos, 1, 0.f);
        setChannelOffDefaults(h.m, 0);
        h.m->settings.channels[0].slew = true;
        h.m->settings.channels[1].slew = false;                 // so a copy that skipped the slew's on or off shows
        APP->engine->addModule(h.m);
        rack::ui::Menu* menu = nameBoxMenu(h.m, 0);
        hi::ui::menu::StayOpenItem* copy = itemNamed(menu, "Copy settings to");
        rack::ui::Menu* sub = copy ? copy->createChildMenu() : nullptr;
        hi::ui::menu::StayOpenItem* two = sub ? itemNamed(sub, "Ch. 2") : nullptr;
        if (two) two->action();
        int differing = 0, samples = 0;
        for (float in : {0.f, 0.45f, -0.3f}) {
            h.m->inputs[PolyQuanta::POLY_INPUT].setVoltage(in, 0);
            h.m->inputs[PolyQuanta::POLY_INPUT].setVoltage(in, 1);
            for (int i = 0; i < 3000; ++i, ++samples) {
                h.step();
                if (h.m->outputs[PolyQuanta::POLY_OUTPUT].getVoltage(0) != h.m->outputs[PolyQuanta::POLY_OUTPUT].getVoltage(1)) ++differing;
            }
        }
        check(two && differing == 0, chainName(pos) + "channel 1 copied to channel 2 plays the same on every sample (" +
                                         std::to_string(differing) + " of " + std::to_string(samples) + " differ)");
        delete sub; delete menu;
        APP->engine->removeModule(h.m);
    }
}

// addSlider's slider deletes its quantity with itself, once.
int countedQuantityDeletes = 0;
struct CountedQuantity : rack::Quantity {
    ~CountedQuantity() override { ++countedQuantityDeletes; }
};
void checkSliderOwnsItsQuantity() {
    rack::ui::Menu* menu = new rack::ui::Menu;
    hi::ui::menu::addSlider(menu, new CountedQuantity);
    delete menu;
    check(countedQuantityDeletes == 1, "addSlider's slider deletes its quantity once, with the menu");
}

// Mode setters for the knob checks below
namespace knobs {
void none(PolyQuanta&) {}
void constantTimeOff(PolyQuanta& m) { m.settings.channels[0].constantTime = false; }
// Bohlen-Pierce, whose period is a tritave, so the shifts read in periods, played as the Tuning menu plays it, which
// names the OCTAVE knobs for the period
void bohlenPierce(PolyQuanta& m) { m.tuning.changeTuning(hi::dsp::kTuningNonOctave, 13, std::log2(3.f)); }
// The steps an offset knob plays in 12-EDO
float playsSteps(float volts) { return (float)hi::dsp::offsetSteps(volts, 12.f); }
} // namespace knobs

// Every knob splits its value into a label, a number and a unit, as Rack's own knobs do, so its menu's first line and
// tooltip read "label: number unit" and its field shows only the number, to Rack's 5 significant digits; an octave
// knob's label names the tuning's period and so does its unit (Knobs read like Rack's, Period shift). In 12-EDO, where
// the offsets' steps are semitones, but where it says otherwise.
void checkKnobDisplays() {
    using namespace knobs;
    using hi::dsp::glide::secToKnob;
    struct Shown { const char* where; int paramId; std::function<void(PolyQuanta&)> mode; float value; const char* label; const char* number; const char* unit; };
    const Shown shown[] = {
        {"a channel's offset between steps 3 and 4", PolyQuanta::OFF_PARAM[0], none, 3.3f / 12.f, "CHANNEL 01 step", "3", " st"},
        {"a channel's offset at -12 steps", PolyQuanta::OFF_PARAM[0], none, -1.f, "CHANNEL 01 step", "-12", " st"},
        {"a channel's offset a little below 0", PolyQuanta::OFF_PARAM[0], none, -0.01f, "CHANNEL 01 step", "0", " st"},
        {"a new module's slew at 0", PolyQuanta::SL_PARAM[0], none, 0.f, "CHANNEL 01 slew (rise & fall)", "0", " ms"},
        {"a new module's slew below 1 s", PolyQuanta::SL_PARAM[0], none, secToKnob(0.005f), "CHANNEL 01 slew (rise & fall)", "5", " ms"},
        {"a new module's slew from 1 s", PolyQuanta::SL_PARAM[0], none, secToKnob(2.5f), "CHANNEL 01 slew (rise & fall)", "2.5", " s"},
        {"a channel's slew at 0 with Constant time off", PolyQuanta::SL_PARAM[0], constantTimeOff, 0.f, "CHANNEL 01 slew (rise & fall)", "0", " ms/oct"},
        {"a channel's slew below 1 s with Constant time off", PolyQuanta::SL_PARAM[0], constantTimeOff, secToKnob(0.005f), "CHANNEL 01 slew (rise & fall)", "5", " ms/oct"},
        {"a channel's slew from 1 s with Constant time off", PolyQuanta::SL_PARAM[0], constantTimeOff, secToKnob(2.5f), "CHANNEL 01 slew (rise & fall)", "2.5", " s/oct"},
        {"another channel's slew with channel 1's Constant time off", PolyQuanta::SL_PARAM[1], constantTimeOff, secToKnob(0.005f), "CHANNEL 02 slew (rise & fall)", "5", " ms"},
        {"Rise shape", PolyQuanta::RISE_SHAPE_PARAM, none, -0.35663f, "Rise shape", "-0.35663", ""},
        {"Fall shape", PolyQuanta::FALL_SHAPE_PARAM, none, 0.5f, "Fall shape", "0.5", ""},
        {"a channel's quantize strength", PolyQuanta::CH_STRENGTH_PARAM + 0, none, 0.5f, "CHANNEL 01 quantize strength", "50", "%"},
        {"a channel's detune", PolyQuanta::CH_DETUNE_PARAM + 1, none, -25.f, "CHANNEL 02 detune", "-25", "¢"},
        {"a channel's vibrato rate at 0", PolyQuanta::VIB_RATE_PARAM + 0, none, 0.f, "CHANNEL 01 vibrato rate", "Off", ""},
        {"a channel's vibrato rate", PolyQuanta::VIB_RATE_PARAM + 0, none, 5.5f, "CHANNEL 01 vibrato rate", "5.5", " Hz"},
        {"a channel's vibrato depth", PolyQuanta::VIB_DEPTH_PARAM + 0, none, 20.f, "CHANNEL 01 vibrato depth", "20", "¢"},
        {"a channel's vibrato delay below 1 s", PolyQuanta::VIB_DELAY_PARAM + 0, none, 0.25f, "CHANNEL 01 vibrato delay", "250", " ms"},
        {"a channel's vibrato delay from 1 s", PolyQuanta::VIB_DELAY_PARAM + 0, none, 1.5f, "CHANNEL 01 vibrato delay", "1.5", " s"},
        {"a channel's vibrato offset", PolyQuanta::VIB_OFFSET_PARAM + 0, none, -0.5f, "CHANNEL 01 vibrato offset", "-0.5", ""},
        {"a channel's vibrato swell below 1 s", PolyQuanta::VIB_SWELL_PARAM + 0, none, 0.25f, "CHANNEL 01 vibrato swell", "250", " ms"},
        {"a channel's vibrato swell from 1 s", PolyQuanta::VIB_SWELL_PARAM + 0, none, 1.5f, "CHANNEL 01 vibrato swell", "1.5", " s"},
        {"a channel's vibrato width", PolyQuanta::VIB_WIDTH_PARAM + 0, none, 0.25f, "CHANNEL 01 vibrato width", "25", "%"},
        {"a channel's vibrato drift", PolyQuanta::VIB_DRIFT_PARAM + 3, none, 0.1f, "CHANNEL 04 vibrato drift", "10", "%"},
        {"a channel's rise curve", PolyQuanta::CH_RISE_SHAPE_PARAM + 0, none, 0.5f, "CHANNEL 01 slew rise curve", "0.5", ""},
        {"a channel's octave knob at +2", PolyQuanta::CH_OCTAVE_PARAM + 0, none, 2.f, "CHANNEL 01 octave shift", "2", " oct"},
        {"a channel's octave knob at +1 in Bohlen-Pierce", PolyQuanta::CH_OCTAVE_PARAM + 2, bohlenPierce, 1.f, "CHANNEL 03 period shift", "1", " period"},
        {"a channel's octave knob at -2 in Bohlen-Pierce", PolyQuanta::CH_OCTAVE_PARAM + 2, bohlenPierce, -2.f, "CHANNEL 03 period shift", "-2", " periods"},
        {"a channel's fall time with Constant time off", PolyQuanta::CH_FALL_TIME_PARAM + 0, constantTimeOff, secToKnob(2.5f), "CHANNEL 01 slew fall time", "2.5", " s/oct"},
        {"a channel's fall curve", PolyQuanta::CH_FALL_SHAPE_PARAM + 7, none, -0.25f, "CHANNEL 08 slew fall curve", "-0.25", ""},
    };
    for (const Shown& s : shown) {
        H h(1);
        s.mode(*h.m);
        rack::engine::ParamQuantity* q = h.m->paramQuantities[(size_t)s.paramId];
        h.m->params[(size_t)s.paramId].setValue(s.value);
        const std::string label = q->getLabel(), number = q->getDisplayValueString(), unit = q->getUnit();
        check(label == s.label && number == s.number && unit == s.unit,
              std::string(s.where) + ": shows label \"" + label + "\", number \"" + number + "\" and unit \"" + unit + "\"");
    }
}

// Each switch is Rack's switch, whose menu lists its choices with a tick on the one set, and whose tooltip and
// menu line name the choice (Knobs read like Rack's).
void checkSwitchChoices() {
    struct Switch { const char* name; int paramId; std::vector<std::string> choices; };
    const Switch switches[] = {
        {"a channel's vibrato wave", PolyQuanta::VIB_WAVE_PARAM + 0, {"Sine", "Triangle", "Square"}},
    };
    H h(1);
    for (const Switch& sw : switches) {
        auto* q = dynamic_cast<rack::engine::SwitchQuantity*>(h.m->paramQuantities[(size_t)sw.paramId]);
        check(q && q->labels == sw.choices, std::string(sw.name) + ": is a switch offering its choices");
        if (!q) continue;
        for (size_t i = 0; i < sw.choices.size(); ++i) {
            h.m->params[(size_t)sw.paramId].setValue((float)i);
            check(q->getDisplayValueString() == sw.choices[i], std::string(sw.name) + ": at " + std::to_string(i) + " shows " + sw.choices[i]);
        }
    }
}

// The new panel's knobs, which do nothing yet, start at their defaults over their ranges, in their stored units: each
// channel's octave shift, quantize strength, detune, vibrato rate, depth, delay, offset, swell, wave, width and drift,
// and its slew row's rise and fall curves and fall time.
void checkNewKnobDefaults() {
    typedef PolyQuanta P;
    struct Knob { const char* name; int first; int count; float min, max, def; };
    const Knob knobs[] = {
        {"octave shift, in periods", P::CH_OCTAVE_PARAM, P::kChannels, -5.f, 5.f, 0.f},
        {"quantize strength", P::CH_STRENGTH_PARAM, P::kChannels, 0.f, 1.f, 1.f},
        {"detune, in cents", P::CH_DETUNE_PARAM, P::kChannels, -100.f, 100.f, 0.f},
        {"vibrato rate, in Hz", P::VIB_RATE_PARAM, P::kChannels, 0.f, 20.f, 0.f},
        {"vibrato depth, in cents", P::VIB_DEPTH_PARAM, P::kChannels, 0.f, 100.f, 20.f},
        {"vibrato delay, in seconds", P::VIB_DELAY_PARAM, P::kChannels, 0.f, 2.f, 0.f},
        {"vibrato offset", P::VIB_OFFSET_PARAM, P::kChannels, -1.f, 1.f, 0.f},
        {"vibrato swell, in seconds", P::VIB_SWELL_PARAM, P::kChannels, 0.f, 2.f, 0.f},
        {"vibrato wave, sine to square", P::VIB_WAVE_PARAM, P::kChannels, 0.f, 2.f, 0.f},
        {"vibrato width", P::VIB_WIDTH_PARAM, P::kChannels, 0.f, 1.f, 0.5f},
        {"vibrato drift", P::VIB_DRIFT_PARAM, P::kChannels, 0.f, 0.5f, 0.f},
        {"slew rise curve", P::CH_RISE_SHAPE_PARAM, P::kChannels, -1.f, 1.f, 0.f},
        {"slew fall time", P::CH_FALL_TIME_PARAM, P::kChannels, 0.f, 1.f, 0.f},
        {"slew fall curve", P::CH_FALL_SHAPE_PARAM, P::kChannels, -1.f, 1.f, 0.f},
    };
    H h(1);
    for (const Knob& k : knobs) {
        for (int i = 0; i < k.count; ++i) {
            rack::engine::ParamQuantity* q = h.m->paramQuantities[(size_t)(k.first + i)];
            check(std::fabs(q->getMinValue() - k.min) < 1e-6f && std::fabs(q->getMaxValue() - k.max) < 1e-6f,
                  std::string(k.name) + " " + std::to_string(i + 1) + ": its range");
            check(std::fabs(q->getDefaultValue() - k.def) < 1e-6f && std::fabs(h.m->params[(size_t)(k.first + i)].getValue() - k.def) < 1e-6f,
                  std::string(k.name) + " " + std::to_string(i + 1) + ": a new module starts it at its default");
        }
    }
}

// A number typed into a knob is read in the unit its menu line shows: an offset's steps, and a time's milliseconds or
// seconds as the knob shows them at that moment. Rack reads the typed text, so a number with a unit after it changes
// nothing, as on Rack's own knobs (Knobs take plain numbers, Knob fields keep their value). In 12-EDO, where a step is
// 100 cents.
void checkKnobTyping() {
    using namespace knobs;
    using hi::dsp::glide::secToKnob;
    struct Typed { const char* where; int paramId; std::function<void(PolyQuanta&)> mode; float from; const char* text; float value; };
    const Typed typed[] = {
        {"a channel's offset", PolyQuanta::OFF_PARAM[0], none, 0.f, "2", 2.f / 12.f},
        {"a channel's slew showing ms", PolyQuanta::SL_PARAM[0], none, secToKnob(0.25f), "5", secToKnob(0.005f)},
        {"a channel's slew showing s", PolyQuanta::SL_PARAM[0], none, secToKnob(2.5f), "2", secToKnob(2.f)},
        {"a channel's slew showing ms per octave with Constant time off", PolyQuanta::SL_PARAM[0], constantTimeOff, secToKnob(0.25f), "5", secToKnob(0.005f)},
        {"Rise shape", PolyQuanta::RISE_SHAPE_PARAM, none, 0.f, "-0.25", -0.25f},
        {"a channel's vibrato rate, \"0\"", PolyQuanta::VIB_RATE_PARAM + 0, none, 5.f, "0", 0.f},
        {"a channel's vibrato delay showing ms", PolyQuanta::VIB_DELAY_PARAM + 0, none, 0.25f, "500", 0.5f},
        {"a channel's vibrato delay showing s", PolyQuanta::VIB_DELAY_PARAM + 0, none, 1.5f, "2", 2.f},
        // A number with a unit after it isn't read
        {"a channel's offset, \"2 st\"", PolyQuanta::OFF_PARAM[0], none, 0.25f, "2 st", 0.25f},
        {"a channel's slew, \"5 ms\"", PolyQuanta::SL_PARAM[0], none, secToKnob(2.5f), "5 ms", secToKnob(2.5f)},
    };
    for (const Typed& t : typed) {
        H h(1);
        t.mode(*h.m);
        h.m->params[(size_t)t.paramId].setValue(t.from);
        h.m->paramQuantities[(size_t)t.paramId]->setDisplayValueString(t.text);
        const float value = h.m->params[(size_t)t.paramId].getValue();
        check(std::fabs(value - t.value) < 1e-5f,
              std::string(t.where) + ": typing \"" + t.text + "\" sets " + std::to_string(value) + ", not " + std::to_string(t.value));
    }
}

// Every knob's own field text, entered unchanged, keeps what the knob plays, in each of the knob's modes, and text
// Rack can't read as a number changes nothing, as on Rack's own knobs (Knob fields keep their value). The values are
// ones the field shows exactly, so entering the text gives the same value, except an offset between steps, which shows
// the step it plays.
void checkKnobFields() {
    using namespace knobs;
    H h(1);
    struct Field {
        const char* name; int paramId; std::function<void(PolyQuanta&)> mode; std::vector<float> values;
        std::function<float(float)> plays;          // what process() plays for a knob value, the value itself if empty
    };
    const float slewTimes[] = {0.f, hi::dsp::glide::secToKnob(0.005f), hi::dsp::glide::secToKnob(2.5f)};
    const std::vector<float> slews(std::begin(slewTimes), std::end(slewTimes));
    const std::vector<float> offsets = {0.25f, 3.3f / 12.f, -1.f / 12.f, -0.01f};
    const Field fields[] = {
        {"a channel's offset", PolyQuanta::OFF_PARAM[0], none, offsets, playsSteps},
        {"a channel's slew", PolyQuanta::SL_PARAM[0], none, slews},
        {"Rise shape", PolyQuanta::RISE_SHAPE_PARAM, none, {0.f, 0.5f, -0.3f}},
        {"Fall shape", PolyQuanta::FALL_SHAPE_PARAM, none, {0.f, 0.5f, -0.3f}},
        {"a channel's vibrato rate", PolyQuanta::VIB_RATE_PARAM + 0, none, {0.f, 5.5f, 20.f}},
        {"a channel's vibrato delay", PolyQuanta::VIB_DELAY_PARAM + 0, none, {0.f, 0.25f, 1.5f}},
    };
    for (const Field& f : fields) {
        f.mode(*h.m);
        rack::engine::ParamQuantity* q = h.m->paramQuantities[(size_t)f.paramId];
        for (float v : f.values) {
            h.m->params[(size_t)f.paramId].setValue(v);
            for (const std::string& entered : {q->getDisplayValueString(), std::string("abc")}) {
                h.m->params[(size_t)f.paramId].setValue(v);
                q->setDisplayValueString(entered);
                auto plays = [&f](float x) { return f.plays ? f.plays(x) : x; };
                check(std::fabs(plays(h.m->params[(size_t)f.paramId].getValue()) - plays(v)) < 1e-5f,
                      std::string(f.name) + ": entering \"" + entered + "\" keeps what " + std::to_string(v) + " plays");
            }
        }
    }
}

// Importing a Scala file plays it as an unequal tuning, carrying the scale and the root over, named after its
// description, or its file's name when that is empty (Imported tunings show their description); a file that
// fails leaves everything as it was and says why, naming the file (Failed imports keep the current tuning).
void checkImport() {
    const std::string folder = PQ_SCALA_FILES;
    PolyQuanta* m = new PolyQuanta();
    m->tuning.changeTuning(hi::dsp::kTuningEdo, 12, 1.f);
    m->tuning.setRoot(2); m->tuning.setScaleMask(maskFrom(12, {0, 2, 4, 5, 7, 9, 11}));
    check(m->importScala(folder + "/just-major.scl").empty(), "just-major.scl imports");
    std::vector<double> just = {0};
    for (double r : {9.0 / 8.0, 5.0 / 4.0, 4.0 / 3.0, 3.0 / 2.0, 5.0 / 3.0, 15.0 / 8.0}) just.push_back(1200.0 * std::log2(r));
    bool sameNotes = m->tuning.settings().unequal.offsets.size() == just.size();
    for (size_t i = 0; sameNotes && i < just.size(); ++i) sameNotes = std::fabs(m->tuning.settings().unequal.offsets[i] - just[i]) < 1e-9;
    check(m->tuning.settings().tuningMode == hi::dsp::kTuningUnequal && sameNotes && m->tuning.settings().unequal.periodCents == 1200.0,
          "the import plays the file's notes and period as an unequal tuning");
    check(tuningHeader(m) == "Just major scale, Ptolemy's intense diatonic", "the Tuning menu's header shows the file's description");
    check(m->tuning.settings().rootNote == 2 && stepsOf(m->tuning.settings().mask) == std::vector<int>({0, 1, 2, 3, 4, 5, 6}),
          "12-EDO D major carries into the 7-note file as every note on D");
    check(sameTable(m->tuning.latest(), hi::dsp::unequalTable(m->tuning.settings().unequal, 2, m->tuning.settings().mask.data(), 7)),
          "the published table plays the import on D");

    // Failures leave the tuning, scale and table as they were
    const hi::dsp::TuningTable before = m->tuning.latest();
    const hi::dsp::UnequalTuning tuningBefore = m->tuning.settings().unequal;
    const std::vector<uint8_t> maskBefore = m->tuning.settings().mask;
    for (const char* file : {"descending.scl", "missing-notes.scl", "no-such-file.scl"}) {
        const std::string failure = m->importScala(folder + "/" + file);
        check(!failure.empty() && failure.find(file) != std::string::npos, std::string(file) + " fails, saying why and naming the file");
        check(sameTable(m->tuning.latest(), before) && m->tuning.settings().unequal.offsets == tuningBefore.offsets &&
              m->tuning.settings().unequal.name == tuningBefore.name && m->tuning.settings().mask == maskBefore && m->tuning.settings().rootNote == 2,
              std::string(file) + " leaves the tuning, scale and table as they were");
    }
    check(m->importScala(folder + "/descending.scl").find("Line 7") != std::string::npos, "a malformed file's failure names its line");

    // An empty description names the tuning after the file, and one that isn't UTF-8 is read as Latin-1
    check(m->importScala(folder + "/no-description.scl").empty() && tuningHeader(m) == "no-description",
          "a file without a description is named after the file");
    check(m->importScala(folder + "/latin1-description.scl").empty() && m->tuning.settings().unequal.name == "Gr\xC3\xA9try's major third, in Latin-1",
          "the Latin-1 description is named in UTF-8");
    delete m;
}

// That `got` is `want`, both JSON values of one type or both nothing, naming `what` and both if not. Releases both.
void checkSameJson(json_t* got, json_t* want, const std::string& what) {
    if (want ? !(got && json_equal(got, want)) : got != nullptr)
        check(false, what + " " + patchsaves::jsonText(got) + ", not " + patchsaves::jsonText(want));
    if (got) json_decref(got);
    if (want) json_decref(want);
}

// That `loaded`, after loading `saved`'s patch, holds every setting as `saved` does, its unequal tuning too, reset
// when the patch holds none, plays the same table, and names the same tuning.
void checkLoadedAsSaved(PolyQuanta* saved, PolyQuanta* loaded, const std::vector<patchkeys::PatchKey>& keys, const std::string& where) {
    for (const patchkeys::PatchKey& k : keys) checkSameJson(k.value(*loaded), k.value(*saved), where + k.name + " loads as");
    check(loaded->tuning.settings().unequal.offsets == saved->tuning.settings().unequal.offsets && loaded->tuning.settings().unequal.periodCents == saved->tuning.settings().unequal.periodCents &&
          loaded->tuning.settings().unequal.name == saved->tuning.settings().unequal.name, where + "the unequal tuning loads as saved, or reset when the patch has none");
    check(sameTable(saved->tuning.latest(), loaded->tuning.latest()), where + "the loaded module plays the same table");
    check(tuningHeader(loaded) == tuningHeader(saved), where + "the Tuning menu's header names the same tuning");
}

// Each patch of patch_saves.hpp, each tuning setup in each run, written as Rack writes it. The patch holds every key
// of patch_keys.hpp under its name with its setting's value, and no other key. It loads as saved into a new module,
// as opening a patch does, and into a module of the next setup in the next run, as loading a preset, undo and redo do.
void checkSaveAndLoad() {
    const std::vector<patchkeys::PatchKey> keys = patchkeys::patchKeys();
    const std::vector<patchsaves::Setup> setups = patchsaves::tuningSetups();
    for (size_t s = 0; s < setups.size(); ++s) {
        for (int run = 0; run < patchsaves::kRuns; ++run) {
            const std::string where = std::string(setups[s].name) + ", run " + std::to_string(run + 1) + ": ";
            PolyQuanta* saved = patchsaves::savedModule(setups[s], run);
            json_t* patch = patchsaves::savedPatch(*saved);
            for (const patchkeys::PatchKey& k : keys) {
                json_t* got = json_object_get(patch, k.name.c_str());
                checkSameJson(got ? json_incref(got) : nullptr, k.value(*saved), where + "the patch's " + k.name + " holds");
            }
            const char* key;
            json_t* value;
            json_object_foreach(patch, key, value) {
                bool known = false;
                for (const patchkeys::PatchKey& k : keys) known = known || k.name == key;
                check(known, where + "the patch holds " + key + ", which patch_keys.hpp lacks");
            }

            PolyQuanta* fresh = new PolyQuanta();
            fresh->dataFromJson(patch);
            checkLoadedAsSaved(saved, fresh, keys, where + "in a new module, ");
            const patchsaves::Setup& other = setups[(s + 1) % setups.size()];
            const int otherRun = (run + 1) % patchsaves::kRuns;
            PolyQuanta* existing = patchsaves::savedModule(other, otherRun);
            existing->dataFromJson(patch);
            checkLoadedAsSaved(saved, existing, keys, where + "in " + other.name + " run " + std::to_string(otherRun + 1) + "'s module, ");
            json_decref(patch);
            delete saved;
            delete fresh;
            delete existing;
        }
    }
}

// A key a patch lacks loads its setting's default, whatever the module held (Old patches): each patch of
// patch_saves.hpp, without the keys below, loaded into a module of the next setup in the next run, holds a new
// module's value for each missing key, and the saved value for every other.
void checkMissingKeysLoadDefaults() {
    const std::vector<patchkeys::PatchKey> keys = patchkeys::patchKeys();
    const std::vector<patchsaves::Setup> setups = patchsaves::tuningSetups();
    // Numbers, arrays, a channel's own key, a switch and the names, each away from its default in the module loaded
    // into in some run
    const std::vector<std::string> missing = {"forcedChannels", "polyFadeSec", "stickinessCents", "strumMs", "preScale",
                                              "periodShift3", "detuneCents5", "quantStrength7", "strumEnabled", "everyNote2",
                                              "constantTime4", "channelNames"};
    auto isMissing = [&missing](const std::string& name) {
        for (const std::string& m : missing) if (m == name) return true;
        return false;
    };
    PolyQuanta* fresh = new PolyQuanta();
    std::vector<std::string> awayBeforeLoad;
    for (size_t s = 0; s < setups.size(); ++s) {
        for (int run = 0; run < patchsaves::kRuns; ++run) {
            PolyQuanta* saved = patchsaves::savedModule(setups[s], run);
            json_t* patch = patchsaves::savedPatch(*saved);
            for (const std::string& name : missing) json_object_del(patch, name.c_str());
            const patchsaves::Setup& other = setups[(s + 1) % setups.size()];
            const int otherRun = (run + 1) % patchsaves::kRuns;
            PolyQuanta* existing = patchsaves::savedModule(other, otherRun);
            for (const patchkeys::PatchKey& k : keys) {
                if (!isMissing(k.name)) continue;
                json_t* held = k.value(*existing);
                json_t* fallback = k.value(*fresh);
                if (!json_equal(held, fallback)) awayBeforeLoad.push_back(k.name);
                json_decref(held);
                json_decref(fallback);
            }
            existing->dataFromJson(patch);
            const std::string where = std::string(setups[s].name) + ", run " + std::to_string(run + 1) + ", loaded into " + other.name +
                                      " run " + std::to_string(otherRun + 1) + "'s module: ";
            for (const patchkeys::PatchKey& k : keys) {
                if (isMissing(k.name))
                    checkSameJson(k.value(*existing), k.value(*fresh), where + k.name + ", missing from the patch, loads as a new module's");
                else
                    checkSameJson(k.value(*existing), k.value(*saved), where + k.name + " loads as");
            }
            json_decref(patch);
            delete saved;
            delete existing;
        }
    }
    for (const std::string& name : missing)
        check(std::find(awayBeforeLoad.begin(), awayBeforeLoad.end(), name) != awayBeforeLoad.end(),
              name + " is away from its default in a module before a load");
    delete fresh;
}

// That patch `got` holds exactly `want`'s keys, each with `want`'s value, naming `what` and each key that differs.
void checkSamePatch(json_t* got, json_t* want, const std::string& what) {
    const char* key;
    json_t* value;
    json_object_foreach(want, key, value) {
        json_t* g = json_object_get(got, key);
        checkSameJson(g ? json_incref(g) : nullptr, json_incref(value), what + key + " holds");
    }
    json_object_foreach(got, key, value)
        if (!json_object_get(want, key)) checkSameJson(json_incref(value), nullptr, what + key + " holds");
}

// Undo (Menu changes undo): each menu change is one step in Rack's own history, holding the module's JSON before and
// after it, which Rack's Undo and Redo load into the module the engine has by the step's id.

// Clicks `item` as Rack does when the mouse is released on it.
void click(rack::ui::MenuItem* item) { item->doAction(); }

// The steps done, before Undo's next.
int stepsDone() { return APP->history->actionIndex; }

// That `change` changes the module as one step in Rack's history named `name`, which Undo takes back to the module
// as it was before, every setting and knob, and Redo to the module as it was after, naming `what`.
void checkOneStep(PolyQuanta* m, const std::string& name, const std::function<void()>& change, const std::string& what) {
    json_t* before = APP->engine->moduleToJson(m);
    const int done = stepsDone();
    change();
    json_t* after = APP->engine->moduleToJson(m);
    check(!json_equal(before, after), what + " changes the module");
    check(stepsDone() == done + 1, what + " is one step, not " + std::to_string(stepsDone() - done));
    check(APP->history->getUndoName() == name, what + "'s step is named \"" + name + "\", not \"" + APP->history->getUndoName() + "\"");
    APP->history->undo();
    json_t* undone = APP->engine->moduleToJson(m);
    check(json_equal(undone, before), "Undo puts the module back as it was before " + what);
    APP->history->redo();
    json_t* redone = APP->engine->moduleToJson(m);
    check(json_equal(redone, after), "Redo puts the module back as it was after " + what);
    for (json_t* j : {before, after, undone, redone}) json_decref(j);
}

// That `change` records no step, naming `what`.
void checkNoStep(const std::function<void()>& change, const std::string& what) {
    const int done = stepsDone();
    change();
    check(stepsDone() == done, what + " records no step");
}

// Initialize returns the module to a new module's state (Initialize): a module of each tuning setup in each run of
// patch_saves.hpp, every setting and name away from its default in some run and every knob at the end of its travel
// away from its default, holds exactly a new module's patch and knobs after Rack's Initialize. Rack records Initialize
// as one step holding the module's JSON before and after it, as ModuleWidget::resetAction does, and Undo puts back
// every setting, name and knob, and Redo the new module's.
void checkInitialize() {
    PolyQuanta* fresh = addedModule();
    json_t* newPatch = patchsaves::savedPatch(*fresh);
    const std::vector<float> newKnobs = knobValues(fresh);
    for (const patchsaves::Setup& setup : patchsaves::tuningSetups()) {
        for (int run = 0; run < patchsaves::kRuns; ++run) {
            const std::string where = std::string(setup.name) + ", run " + std::to_string(run + 1) + ": ";
            PolyQuanta* m = addedModule();
            setup.setUp(*m);
            patchsaves::setEverySetting(*m, run);
            for (int id = 0; id < PolyQuanta::PARAMS_LEN; ++id) {
                const rack::engine::ParamQuantity* q = m->paramQuantities[(size_t)id];
                m->params[(size_t)id].setValue(q->defaultValue != q->maxValue ? q->maxValue : q->minValue);
            }
            json_t* before = APP->engine->moduleToJson(m);
            const int done = stepsDone();
            rack::history::ModuleChange* h = new rack::history::ModuleChange;
            h->name = "initialize module";
            h->moduleId = m->id;
            h->oldModuleJ = json_deep_copy(before);
            APP->engine->resetModule(m);
            h->newModuleJ = APP->engine->moduleToJson(m);
            APP->history->push(h);
            json_t* after = APP->engine->moduleToJson(m);
            checkSamePatch(patchsaves::savedPatch(*m), json_incref(newPatch), where + "after Initialize, the patch's ");
            const std::vector<float> knobs = knobValues(m);
            for (int id = 0; id < PolyQuanta::PARAMS_LEN; ++id)
                check(knobs[(size_t)id] == newKnobs[(size_t)id], where + "Initialize gives param " + std::to_string(id) + " (" +
                                                                     m->paramQuantities[(size_t)id]->getLabel() + ") a new module's value");
            check(stepsDone() == done + 1, where + "Initialize is one step");
            APP->history->undo();
            json_t* undone = APP->engine->moduleToJson(m);
            check(json_equal(undone, before), where + "Undo puts back every setting, name and knob Initialize changed");
            APP->history->redo();
            json_t* redone = APP->engine->moduleToJson(m);
            check(json_equal(redone, after), where + "Redo initializes the module again");
            for (json_t* j : {before, after, undone, redone}) json_decref(j);
            removeModule(m);
        }
    }
    json_decref(newPatch);
    removeModule(fresh);
}

// The menu's slider whose quantity is labelled `label`.
hi::ui::menu::MenuSlider* sliderLabelled(rack::ui::Menu* menu, const std::string& label) {
    for (rack::widget::Widget* w : menu->children)
        if (auto* slider = dynamic_cast<hi::ui::menu::MenuSlider*>(w))
            if (slider->quantity->getLabel() == label) return slider;
    return nullptr;
}

// Channel 3's vibrato On, a check item whose text says nothing without its section, is one step named after the
// section and its text.
void checkUndoCheckItem() {
    PolyQuanta* m = addedModule();
    rack::ui::Menu* menu = knobMenu(m, PolyQuanta::OFF_PARAM[2]);
    hi::ui::menu::StayOpenItem* on = itemInSection(menu, "Vibrato", "On");
    if (on) {
        checkOneStep(m, "Vibrato " + on->getText(), [on]{ click(on); }, "turning channel 3's vibrato on");
        APP->history->undo();
        check(!m->settings.channels[2].vibrato.on, "Undo turns channel 3's vibrato off again");
    }
    check(on, "channel 3's menu has the vibrato's On");
    delete menu; removeModule(m);
}

// While it lives, APP->window is a stand-in for Rack's window, through which Rack's Slider locks the cursor at a
// left-button drag's start and unlocks it at every drag's end. With cursor lock off, as here, Window's cursorLock and
// cursorUnlock return before touching the window (Rack 2.6.6's
// https://github.com/VCVRack/Rack/blob/v2.6.6/src/window/Window.cpp), so nothing reads the stand-in, which the harness
// can't build, since Rack's window opens one on screen.
struct WindowStandIn {
    bool cursorLock;
    WindowStandIn() : cursorLock(rack::settings::allowCursorLock) {
        static std::aligned_storage<sizeof(rack::window::Window), alignof(rack::window::Window)>::type storage;
        rack::settings::allowCursorLock = false;
        APP->window = reinterpret_cast<rack::window::Window*>(&storage);
    }
    ~WindowStandIn() {
        APP->window = nullptr;
        rack::settings::allowCursorLock = cursorLock;
    }
};

// While it lives, APP->scene is a stand-in for Rack's scene, which a panel box's click opens its menu on
// (openSourcedMenu), reading the mouse's place from the scene and adding the menu's overlay to it, as Rack's createMenu
// does (the SDK's include/helpers.hpp): a plain widget, which Rack's scene starts with, since it derives from it
// through OpaqueWidget alone, in storage the size of a scene whose other members are zero, so the mouse is at the top
// left. The harness can't build Rack's scene, whose constructor Rack keeps to itself (PRIVATE in the SDK's
// include/app/Scene.hpp). The overlays added are deleted with it.
struct SceneStandIn {
    std::aligned_storage<sizeof(rack::app::Scene), alignof(rack::app::Scene)>::type storage;
    rack::widget::Widget* widget;
    rack::app::Scene* was;
    SceneStandIn() : was(APP->scene) {
        std::memset(&storage, 0, sizeof(storage));
        widget = new (&storage) rack::widget::Widget;
        APP->scene = reinterpret_cast<rack::app::Scene*>(&storage);
        check(static_cast<rack::widget::Widget*>(APP->scene) == widget, "Rack's scene is its widget at its start, as the stand-in has it");
    }
    ~SceneStandIn() {
        APP->scene = was;
        widget->~Widget();
    }
    // The sourced menu the last overlay added holds, or nullptr.
    hi::ui::menu::SourcedMenu* lastMenu() const {
        if (widget->children.empty()) return nullptr;
        rack::widget::Widget* overlay = widget->children.back();
        if (!dynamic_cast<rack::ui::MenuOverlay*>(overlay) || overlay->children.empty()) return nullptr;
        return dynamic_cast<hi::ui::menu::SourcedMenu*>(overlay->children.front());
    }
};

// Drags `slider` with mouse `button` through Rack's drag events, `moves` moves of `dx` pixels each.
void dragSlider(hi::ui::menu::MenuSlider* slider, int button, int moves, float dx) {
    WindowStandIn window;
    rack::widget::Widget::DragStartEvent start;
    start.button = button;
    slider->onDragStart(start);
    rack::widget::Widget::DragMoveEvent move;
    move.button = button;
    move.mouseDelta = rack::math::Vec(dx, 0.f);
    for (int i = 0; i < moves; ++i) slider->onDragMove(move);
    rack::widget::Widget::DragEndEvent end;
    end.button = button;
    slider->onDragEnd(end);
}

// Double-clicks `slider` as Rack does: a click, then a second one whose press sends the double-click after its drag
// starts and before it ends.
void doubleClickSlider(hi::ui::menu::MenuSlider* slider) {
    dragSlider(slider, GLFW_MOUSE_BUTTON_LEFT, 0, 0.f);
    WindowStandIn window;
    rack::widget::Widget::DragStartEvent start;
    start.button = GLFW_MOUSE_BUTTON_LEFT;
    slider->onDragStart(start);
    slider->onDoubleClick(rack::widget::Widget::DoubleClickEvent());
    rack::widget::Widget::DragEndEvent end;
    end.button = GLFW_MOUSE_BUTTON_LEFT;
    slider->onDragEnd(end);
}

// Channel 3's Detune slider, driven through Rack's drag events: a drag, however many moves it makes and whatever its
// mouse button, is one step named after the slider's label; a click without a move records none; and a double-click's
// reset is one.
void checkUndoSliderDrag() {
    PolyQuanta* m = addedModule();
    rack::ui::Menu* menu = knobMenu(m, PolyQuanta::OFF_PARAM[2]);
    hi::ui::menu::MenuSlider* detune = sliderLabelled(menu, "Detune");
    if (detune) {
        const std::string name = detune->quantity->getLabel();
        checkOneStep(m, name, [detune]{ dragSlider(detune, GLFW_MOUSE_BUTTON_LEFT, 5, 20.f); }, "a drag of channel 3's Detune slider");
        const float dragged = m->settings.channels[2].detuneCents;
        APP->history->undo();
        check(dragged != 0.f && m->settings.channels[2].detuneCents == 0.f, "one Undo takes back the whole drag");
        APP->history->redo();
        checkOneStep(m, name, [detune]{ dragSlider(detune, GLFW_MOUSE_BUTTON_RIGHT, 5, -20.f); },
                     "a right-button drag of channel 3's Detune slider");
        checkNoStep([detune]{ dragSlider(detune, GLFW_MOUSE_BUTTON_LEFT, 0, 0.f); }, "a click on the Detune slider without a move");
        checkOneStep(m, name, [detune]{ doubleClickSlider(detune); }, "a double-click on the Detune slider");
        check(m->settings.channels[2].detuneCents == 0.f, "a double-click on the Detune slider resets it");
    }
    check(detune, "channel 3's menu has the Detune slider");
    delete menu; removeModule(m);
}

// The Detune section's "Apply to ▸" row Odd, in channel 3's menu, is one step named after its item's step, which
// names the setting its text doesn't, and the row's own text, and Undo puts back every odd channel's detune.
void checkUndoApplyTo() {
    PolyQuanta* m = addedModule();
    for (int c = 0; c < PolyQuanta::kChannels; ++c) m->settings.channels[c].detuneCents = (float)c;
    m->settings.channels[2].detuneCents = 25.f;
    rack::ui::Menu* menu = knobMenu(m, PolyQuanta::OFF_PARAM[2]);
    hi::ui::menu::StayOpenItem* applyTo = itemInSection(menu, "Detune", "Apply to");
    rack::ui::Menu* sub = applyTo ? applyTo->createChildMenu() : nullptr;
    hi::ui::menu::StayOpenItem* odd = sub ? itemNamed(sub, "Odd") : nullptr;
    if (odd) {
        check(applyTo->stepName() != applyTo->getText(), "the Detune section's Apply to names its step after its setting, as its text doesn't");
        checkOneStep(m, applyTo->stepName() + " " + odd->getText(), [odd]{ click(odd); }, "giving channel 3's detune to the odd channels");
        APP->history->undo();
        bool back = true;
        for (int c = 0; c < PolyQuanta::kChannels; ++c) back = back && m->settings.channels[c].detuneCents == (c == 2 ? 25.f : (float)c);
        check(back, "Undo puts back every odd channel's detune");
    }
    check(odd, "channel 3's Detune section has Apply to ▸ Odd");
    delete sub; delete menu; removeModule(m);
}

// "Copy settings to ▸ Ch. 2" in channel 4's name box menu is one step named after its item and its row, and Undo puts
// back channel 2's settings and every knob of its block.
void checkUndoCopyChannel() {
    PolyQuanta* m = copyModule(3);
    const hi::dsp::ChannelSettings before = m->settings.channels[1];
    const std::vector<float> knobsBefore = knobValues(m);
    rack::ui::Menu* menu = nameBoxMenu(m, 3);
    hi::ui::menu::StayOpenItem* copy = itemNamed(menu, "Copy settings to");
    rack::ui::Menu* sub = copy ? copy->createChildMenu() : nullptr;
    hi::ui::menu::StayOpenItem* ch2 = sub ? itemNamed(sub, "Ch. 2") : nullptr;
    if (ch2) {
        checkOneStep(m, copy->getText() + " " + ch2->getText(), [ch2]{ click(ch2); }, "copying channel 4 to channel 2");
        APP->history->undo();
        check(sameChannel(m->settings.channels[1], before) && knobValues(m) == knobsBefore,
              "Undo puts back channel 2's settings and every knob of its block");
        APP->history->redo();
        bool knobsCopied = true;
        for (int k = 0; k < PolyQuanta::kBlockKnobs; ++k)
            knobsCopied = knobsCopied && m->params[(size_t)PolyQuanta::blockKnob(1, k).id].getValue() == m->params[(size_t)PolyQuanta::blockKnob(3, k).id].getValue();
        check(sameChannel(m->settings.channels[1], m->settings.channels[3]) && knobsCopied,
              "Redo copies channel 4's settings and knobs to channel 2 again");
    }
    check(ch2, "channel 4's name box menu has Copy settings to ▸ Ch. 2");
    delete sub; delete menu; removeModule(m);
}

// A menu holding the Tuning item, built for the module as the TUNING box builds it, with `importScala` for its import.
rack::ui::Menu* tuningMenuFor(PolyQuanta* m, std::function<void(const hi::ui::menu::RecordStep&)> importScala) {
    rack::ui::Menu* menu = new rack::ui::Menu;
    hi::ui::menu::ModuleScope owner(m);
    menu->addChild(hi::ui::createTuningItem(m->tuning, std::move(importScala)));
    return menu;
}

// The Tuning submenu's Scala import, Rack's own item, which closes the menu, or nullptr.
rack::ui::MenuItem* scalaImportItem(rack::ui::Menu* tuningSub) {
    for (rack::widget::Widget* w : tuningSub->children)
        if (auto* item = dynamic_cast<rack::ui::MenuItem*>(w))
            if (!dynamic_cast<hi::ui::menu::StayOpenItem*>(item) && item->text.find("Scala") != std::string::npos) return item;
    return nullptr;
}

// The Scala import, Rack's closing item at the end of the Tuning menu, is one step named after the Tuning item and its
// own text without its "…", and Undo puts the tuning back. Only the import is the step, not the file dialog's wait,
// so a knob that moves meanwhile keeps its new value through Undo, and a cancelled or failed import records none.
void checkUndoImport() {
    const std::string folder = PQ_SCALA_FILES;
    PolyQuanta* m = addedModule();
    std::string file;
    bool cancel = false;
    rack::engine::Param& knob = m->params[(size_t)PolyQuanta::OFF_PARAM[0]];
    rack::ui::Menu* menu = tuningMenuFor(m, [m, &file, &cancel, &knob](const hi::ui::menu::RecordStep& record){
        knob.setValue(knob.getValue() + 1.f);                    // a knob moving while the file dialog is open
        if (!cancel) record([m, &file]{ m->importScala(file); });
    });
    hi::ui::menu::StayOpenItem* tuning = itemStarting(menu, "Tuning");
    rack::ui::Menu* sub = tuning ? tuning->createChildMenu() : nullptr;
    rack::ui::MenuItem* import = sub ? scalaImportItem(sub) : nullptr;
    if (import) {
        file = folder + "/just-major.scl";
        const int done = stepsDone();
        click(import);
        const float moved = knob.getValue();
        const std::string text = import->text;
        check(stepsDone() == done + 1 && APP->history->getUndoName() == tuning->getText() + " " + text.substr(0, text.rfind("\xE2\x80\xA6")),
              "importing just-major.scl is one step, named after the Tuning item and the import's text without its \"…\", not \"" +
                  APP->history->getUndoName() + "\"");
        APP->history->undo();
        check(m->tuning.settings().tuningMode == hi::dsp::kTuningEdo && m->tuning.settings().edo == 12 && knob.getValue() == moved,
              "Undo puts 12-EDO back after an import, and leaves the knob moved during its dialog");
        APP->history->redo();
        check(m->tuning.settings().tuningMode == hi::dsp::kTuningUnequal, "Redo plays the import again");
        cancel = true;
        checkNoStep([import]{ click(import); }, "a cancelled import, during whose dialog a knob moves,");
        cancel = false;
        file = folder + "/descending.scl";
        checkNoStep([import]{ click(import); }, "an import that fails");
    }
    check(import, "the Tuning menu has the Scala import");
    delete sub; delete menu; removeModule(m);
}

// A step's name: a submenu row's is the text of the item it was opened from and its own, such as "Octave shift +1
// oct", and an EDO in "31-60" leaves that part of the list out. An item that changes nothing records no step.
void checkUndoStepNames() {
    PolyQuanta* m = addedModule();
    rack::ui::Menu* menu = knobMenu(m, PolyQuanta::OFF_PARAM[2]);
    hi::ui::menu::StayOpenItem* shift = itemStarting(menu, "Octave shift");
    rack::ui::Menu* shiftSub = shift ? shift->createChildMenu() : nullptr;
    hi::ui::menu::StayOpenItem* zero = shiftSub ? itemStarting(shiftSub, "0") : nullptr;
    hi::ui::menu::StayOpenItem* up = shiftSub ? itemStarting(shiftSub, "+1") : nullptr;
    if (zero && up) {
        checkNoStep([zero]{ click(zero); }, "picking the octave shift channel 3 already has");
        checkOneStep(m, shift->getText() + " " + up->getText(), [up]{ click(up); }, "shifting channel 3 up an octave");
    }
    check(zero && up, "channel 3's Octave shift offers 0 and +1");

    rack::ui::Menu* tuningMenu = tuningMenuFor(m, noImport);
    hi::ui::menu::StayOpenItem* tuning = itemStarting(tuningMenu, "Tuning");
    rack::ui::Menu* tuningSub = tuning ? tuning->createChildMenu() : nullptr;
    hi::ui::menu::StayOpenItem* edo = tuningSub ? itemStarting(tuningSub, "EDO") : nullptr;
    rack::ui::Menu* edoSub = edo ? edo->createChildMenu() : nullptr;
    hi::ui::menu::StayOpenItem* part = edoSub ? itemNamed(edoSub, "31-60") : nullptr;
    rack::ui::Menu* partSub = part ? part->createChildMenu() : nullptr;
    hi::ui::menu::StayOpenItem* edo31 = partSub ? itemStarting(partSub, "31 ") : nullptr;
    if (edo31)
        checkOneStep(m, tuning->getText() + " " + edo->getText() + " " + edo31->getText(), [edo31]{ click(edo31); },
                     "picking 31-EDO from its part of the list");
    check(edo31, "Tuning ▸ EDO ▸ 31-60 offers 31-EDO");
    delete partSub; delete edoSub; delete tuningSub; delete tuningMenu;
    delete shiftSub; delete menu; removeModule(m);
}

// Channel 6's slew options (Slew options): a new module has every channel's Constant time on and Every note off, which
// their items' ticks show, and each item flips only channel 6's setting and its tick, as one undo step named after the
// item. "Every note" is greyed with its reason, "Needs Slew → Quantize", while the signal chain is Quantize → Slew,
// following a change of chain while the menu is open.
void checkSlewOptionItems() {
    const int ch = 5;
    struct Option { const char* text; bool hi::dsp::ChannelSettings::* field; bool byDefault; };
    for (const Option& o : {Option{"Every note", &hi::dsp::ChannelSettings::everyNote, false},
                            Option{"Constant time", &hi::dsp::ChannelSettings::constantTime, true}}) {
        PolyQuanta* m = addedModule();
        const std::string what = std::string("channel 6's \"") + o.text + "\"";
        bool defaults = true;
        for (int c = 0; c < PolyQuanta::kChannels; ++c) defaults = defaults && m->settings.channels[c].*o.field == o.byDefault;
        rack::ui::Menu* menu = knobMenu(m, PolyQuanta::SL_PARAM[ch]);
        hi::ui::menu::StayOpenItem* item = itemInSection(menu, "Slew Processing", o.text);
        if (item) item->refresh();
        check(defaults && item && item->isChecked() == o.byDefault,
              std::string("a new module has every channel's ") + o.text + (o.byDefault ? " on" : " off") + ", and its item shows it");
        if (item) checkOneStep(m, o.text, [item]{ click(item); }, std::string("flipping channel 6's ") + o.text);
        bool only = true;
        for (int c = 0; c < PolyQuanta::kChannels; ++c) only = only && m->settings.channels[c].*o.field == (c == ch ? !o.byDefault : o.byDefault);
        if (item) item->refresh();
        check(item && only && item->isChecked() == !o.byDefault, what + " flips only channel 6's, and its tick");
        if (item) click(item);
        check(item && m->settings.channels[ch].*o.field == o.byDefault, what + " flips it back");
        delete menu; removeModule(m);
    }
    PolyQuanta* m = addedModule();
    m->settings.quantizer.position = hi::dsp::QuantizerSettings::Pre;
    rack::ui::Menu* menu = knobMenu(m, PolyQuanta::SL_PARAM[ch]);
    hi::ui::menu::StayOpenItem* every = itemInSection(menu, "Slew Processing", "Every note");
    hi::ui::menu::StayOpenItem* constant = itemInSection(menu, "Slew Processing", "Constant time");
    if (every && constant) {
        every->refresh(); constant->refresh();
        check(every->disabled && every->rightText == "Needs Slew → Quantize", "in Quantize → Slew, Every note is greyed with its reason");
        check(!constant->disabled, "in Quantize → Slew, Constant time is not greyed");
        m->settings.quantizer.position = hi::dsp::QuantizerSettings::Post;
        every->refresh();
        check(!every->disabled && every->rightText.empty(), "switched to Slew → Quantize while the menu is open, Every note is no longer greyed");
    }
    check(every && constant, "channel 6's slew knob menu has Every note and Constant time in its Slew Processing section");
    delete menu; removeModule(m);
}

// The Slew Processing section's "Apply to ▸" in channel 4's slew knob menu offers the rows of every "Apply to ▸", and
// each row gives channel 4's slew on or off and both its options to exactly its set's channels, leaving each other
// channel's as they were; it's one undo step named after the section, such as "Apply slew processing to Odd".
void checkSlewSectionApplyTo() {
    const int from = 3;
    for (const PanelSet& row : applyToRows(from)) {
        PolyQuanta* m = addedModule();
        for (int c = 0; c < PolyQuanta::kChannels; ++c) {
            m->settings.channels[c].slew = c != from;          // channel 4 the other way round from the rest, so a
            m->settings.channels[c].everyNote = c == from;     // swapped or missing setting shows
            m->settings.channels[c].constantTime = c != from;
        }
        rack::ui::Menu* menu = knobMenu(m, PolyQuanta::SL_PARAM[from]);
        hi::ui::menu::StayOpenItem* applyTo = itemInSection(menu, "Slew Processing", "Apply to");
        rack::ui::Menu* sub = applyTo ? applyTo->createChildMenu() : nullptr;
        check(sub && textsOf(sub) == namesOf(applyToRows(from)), "the slew section's Apply to offers All, Odd and Even, then each other channel");
        hi::ui::menu::StayOpenItem* item = sub ? itemNamed(sub, row.name) : nullptr;
        if (item) checkOneStep(m, "Apply slew processing to " + row.name, [item]{ click(item); }, "giving channel 4's slew settings to " + row.name);
        for (int c = 0; c < PolyQuanta::kChannels; ++c) {
            const bool given = inSet(row, c) || c == from;
            const hi::dsp::ChannelSettings& s = m->settings.channels[c];
            check(item && s.slew == !given && s.everyNote == given && s.constantTime == !given,
                  "the slew section's Apply to \"" + row.name + "\" " + (inSet(row, c) ? "gives" : "doesn't give") +
                      " channel 4's slew settings to channel " + std::to_string(c + 1));
        }
        delete sub; delete menu; removeModule(m);
    }
}

// Once the engine no longer has the module, as after Undo takes back its add while its menu is open, its menus' items
// neither read nor change it: an item stays disabled with what it last showed, whatever the module's memory now holds,
// and a click changes nothing and records no step; a submenu no longer opens; a slider lets go of its quantity, so a
// drag changes nothing; and the Scala import does nothing. The module itself is kept, so a change would show.
void checkGoneModuleMenus() {
    PolyQuanta* m = addedModule();
    rack::ui::Menu* menu = knobMenu(m, PolyQuanta::OFF_PARAM[2]);
    hi::ui::menu::StayOpenItem* on = itemInSection(menu, "Vibrato", "On");
    hi::ui::menu::StayOpenItem* applyTo = itemInSection(menu, "Detune", "Apply to");
    hi::ui::menu::MenuSlider* detune = sliderLabelled(menu, "Detune");
    rack::ui::Menu* tuningMenu = tuningMenuFor(m, [m](const hi::ui::menu::RecordStep& record){
        record([m]{ m->importScala(std::string(PQ_SCALA_FILES) + "/just-major.scl"); });
    });
    hi::ui::menu::StayOpenItem* tuning = itemStarting(tuningMenu, "Tuning");
    rack::ui::Menu* tuningSub = tuning ? tuning->createChildMenu() : nullptr;
    rack::ui::MenuItem* import = tuningSub ? scalaImportItem(tuningSub) : nullptr;
    if (on && applyTo && detune && import) {
        on->refresh();
        const std::string shown = on->rightText;
        APP->engine->removeModule(m);
        m->settings.channels[2].vibrato.on = true;            // what the module's memory might hold once freed
        on->refresh();
        check(on->disabled && on->rightText == shown, "once its module is gone, an item is disabled and keeps what it showed, reading nothing");
        m->settings.channels[2].vibrato.on = false;

        json_t* before = APP->engine->moduleToJson(m);
        const int done = stepsDone();
        click(on);
        detune->step();
        check(!detune->quantity, "once its module is gone, a slider lets go of its quantity");
        dragSlider(detune, GLFW_MOUSE_BUTTON_LEFT, 5, 20.f);
        doubleClickSlider(detune);
        rack::ui::Menu* applySub = applyTo->createChildMenu();
        check(!applySub, "once its module is gone, a submenu no longer opens");
        delete applySub;
        click(import);
        json_t* after = APP->engine->moduleToJson(m);
        check(json_equal(after, before) && stepsDone() == done,
              "once its module is gone, a click, a slider's drag and double-click and the Scala import change nothing and record no step");
        json_decref(before); json_decref(after);
    } else {
        check(false, "channel 3's menu has the vibrato's On, Detune's slider and Apply to, and the Tuning menu the Scala import");
        APP->engine->removeModule(m);
    }
    delete tuningSub; delete tuningMenu; delete menu;
    delete m;
}

// Picks Bohlen-Pierce, whose period is a tritave, from module m's Tuning menu, as a user does, and returns whether the
// menu offered it.
bool pickBohlenPierce(PolyQuanta* m) {
    rack::ui::Menu* tuningMenu = tuningMenuFor(m, noImport);
    hi::ui::menu::StayOpenItem* tuning = itemStarting(tuningMenu, "Tuning");
    rack::ui::Menu* tuningSub = tuning ? tuning->createChildMenu() : nullptr;
    hi::ui::menu::StayOpenItem* nonOctave = tuningSub ? itemStarting(tuningSub, "Non-octave") : nullptr;
    rack::ui::Menu* nonOctaveSub = nonOctave ? nonOctave->createChildMenu() : nullptr;
    hi::ui::menu::StayOpenItem* bohlenPierce = nonOctaveSub ? itemStarting(nonOctaveSub, "Bohlen-Pierce") : nullptr;
    if (bohlenPierce) click(bohlenPierce);
    delete nonOctaveSub; delete tuningSub; delete tuningMenu;
    return bohlenPierce != nullptr;
}

// A channel's shift items read the tuning every frame, so once an undo changes the tuning's period while their menus
// are open, they read, and name their steps, as menus built then do (Period shift, Menus stay open).
void checkShiftWordsFollowUndo() {
    PolyQuanta* m = addedModule();
    const bool bohlenPierce = pickBohlenPierce(m);
    rack::ui::Menu* menu = knobMenu(m, PolyQuanta::OFF_PARAM[2]);
    hi::ui::menu::StayOpenItem* shift = itemStarting(menu, "Period shift");
    rack::ui::Menu* shiftSub = shift ? shift->createChildMenu() : nullptr;
    hi::ui::menu::StayOpenItem* up = shiftSub ? itemStarting(shiftSub, "+1") : nullptr;
    if (up) {
        const std::vector<std::string> inPeriods = textsOf(menu);
        APP->history->undo();
        rack::ui::Menu* fresh = knobMenu(m, PolyQuanta::OFF_PARAM[2]);
        hi::ui::menu::StayOpenItem* freshShift = itemStarting(fresh, "Octave shift");
        rack::ui::Menu* freshSub = freshShift ? freshShift->createChildMenu() : nullptr;
        hi::ui::menu::StayOpenItem* freshUp = freshSub ? itemStarting(freshSub, "+1") : nullptr;
        check(textsOf(menu) != inPeriods && textsOf(menu) == textsOf(fresh),
              "after Undo puts 12-EDO back, the open offset knob's menu reads as a menu built then does");
        check(freshSub && textsOf(shiftSub) == textsOf(freshSub), "after Undo, the open shift submenu's rows read as rows built then do");
        if (freshUp) checkOneStep(m, freshShift->getText() + " " + freshUp->getText(), [up]{ click(up); }, "shifting channel 3 up after the Undo");
        check(freshUp, "a shift submenu built after the Undo offers +1");
        delete freshSub; delete fresh;
    }
    check(bohlenPierce && up, "Bohlen-Pierce plays from the Tuning menu, and the shift submenu offers +1 in periods");
    delete shiftSub; delete menu;
    removeModule(m);
}

// Opens `item`'s submenu beside `parent`, as hovering the item does, and returns it.
rack::ui::Menu* openSubmenu(rack::ui::Menu* parent, hi::ui::menu::StayOpenItem* item) {
    parent->activeEntry = item;
    parent->setChildMenu(item->createChildMenu());
    return parent->childMenu;
}

// The Root and Scale submenus, open while an undo or redo changes the tuning, are built again for the tuning it
// plays, so no row is left open for a step the tuning no longer has, while a change from their own rows leaves them
// open (Menus stay open).
void checkSubmenusFollowUndo() {
    PolyQuanta* m = addedModule();
    rack::widget::Widget* overlay = new rack::widget::Widget;    // what Rack's menu overlay is to its menus
    rack::ui::Menu* menu = new rack::ui::Menu;
    overlay->addChild(menu);
    {
        hi::ui::menu::ModuleScope owner(m);
        menu->addChild(hi::ui::createTuningItem(m->tuning, noImport));
        menu->addChild(hi::ui::createRootItem(m->tuning));
        menu->addChild(hi::ui::createScaleItem(m->tuning));
    }
    hi::ui::menu::StayOpenItem* tuning = itemStarting(menu, "Tuning");
    hi::ui::menu::StayOpenItem* root = itemStarting(menu, "Root");
    hi::ui::menu::StayOpenItem* scale = itemStarting(menu, "Scale");
    if (!tuning || !root || !scale) { check(false, "the menu has Tuning, Root and Scale"); return; }
    rack::ui::Menu* tuningSub = openSubmenu(menu, tuning);
    rack::ui::Menu* edoSub = openSubmenu(tuningSub, itemStarting(tuningSub, "EDO"));
    click(itemStarting(edoSub, "19 "));
    check(m->tuning.settings().edo == 19, "Tuning ▸ EDO ▸ 19 plays 19-EDO");

    // Scale ▸ Degrees open on 19-EDO's rows, then Undo puts 12-EDO back
    rack::ui::Menu* scaleSub = openSubmenu(menu, scale);
    rack::ui::Menu* degrees = openSubmenu(scaleSub, itemStarting(scaleSub, "Degrees"));
    check(itemsOf(degrees).size() == 19, "Scale ▸ Degrees opens 19-EDO's 19 rows");
    APP->history->undo();
    scale->followRows();
    scaleSub = menu->childMenu;
    check(scaleSub && !scaleSub->childMenu, "after Undo, the open Scale submenu is built again, without the 19 Degrees rows");
    degrees = scaleSub ? openSubmenu(scaleSub, itemStarting(scaleSub, "Degrees")) : nullptr;
    check(degrees && itemsOf(degrees).size() == 12, "Scale ▸ Degrees then opens 12-EDO's 12 rows");

    // Root open on 12-EDO's rows, then Redo plays 19-EDO again, and picking a root leaves the submenu open
    rack::ui::Menu* rootSub = openSubmenu(menu, root);
    check(itemsOf(rootSub).size() == 12, "Root opens 12-EDO's 12 rows");
    APP->history->redo();
    root->followRows();
    rootSub = menu->childMenu;
    check(rootSub && itemsOf(rootSub).size() == 19, "after Redo, the open Root submenu is built again with 19-EDO's 19 rows");
    if (rootSub) click(itemStarting(rootSub, "2 ("));
    root->followRows();
    check(m->tuning.settings().rootNote == 2 && menu->childMenu == rootSub, "picking a root leaves the Root submenu as it is");

    // Toggling a degree leaves Scale ▸ Degrees open
    scaleSub = openSubmenu(menu, scale);
    degrees = openSubmenu(scaleSub, itemStarting(scaleSub, "Degrees"));
    click(itemStarting(degrees, "1 ("));
    scale->followRows();
    check(!hi::music::mask::isOn(m->tuning.settings().mask, 19, 1) && menu->childMenu == scaleSub && scaleSub->childMenu == degrees,
          "toggling a degree leaves Scale ▸ Degrees as it is");

    menu->setChildMenu(nullptr);
    overlay->removeChild(menu);
    delete menu; delete overlay; removeModule(m);
}

// Rack's Randomize, as the module menu's item and Ctrl+R run it through the engine, gives every knob and switch on the
// panel a fresh value, and leaves every param off the panel and what dataToJson writes as they were (Rack's Randomize
// on PolyQuanta): over 20 randomizes, each param the layout table places changes, and no other param ever does. Rack's
// random numbers are seeded first, so every run draws the same values.
void checkRacksRandomize() {
    rack::random::local().seed(0x9e3779b97f4a7c15ull, 0xbf58476d1ce4e5b9ull);
    PolyQuanta* m = addedModule();
    std::set<int> placed;
    for (const hi::ui::layout::Item& it : polyQuantaLayout())
        if (it.kind == hi::ui::layout::Kind::Param) placed.insert(it.id);
    std::vector<float> start;
    for (int id = 0; id < PolyQuanta::PARAMS_LEN; ++id) start.push_back(m->params[(size_t)id].getValue());
    json_t* before = m->dataToJson();
    std::vector<bool> changed(PolyQuanta::PARAMS_LEN, false);
    for (int e = 0; e < 20; ++e) {
        APP->engine->randomizeModule(m);
        for (int id = 0; id < PolyQuanta::PARAMS_LEN; ++id)
            if (m->params[(size_t)id].getValue() != start[(size_t)id]) changed[(size_t)id] = true;
    }
    for (int id = 0; id < PolyQuanta::PARAMS_LEN; ++id) {
        const bool onPanel = placed.count(id) > 0;
        check(changed[(size_t)id] == onPanel, "Rack's Randomize " + std::string(onPanel ? "gives" : "leaves") + " param " +
                                                  std::to_string(id) + " (" + m->paramQuantities[(size_t)id]->getLabel() + ")" +
                                                  (onPanel ? " a fresh value" : ", off the panel, as it was"));
    }
    json_t* after = m->dataToJson();
    check(json_equal(before, after), "Rack's Randomize leaves what dataToJson writes as it was");
    json_decref(before);
    json_decref(after);
    removeModule(m);
}

// A tuning change from the Tuning menu is one step that keeps the offsets' shares of the period, and Undo brings the
// knobs back with the tuning (Menu changes undo, Offsets in steps).
void checkUndoTuningChange() {
    PolyQuanta* m = addedModule();
    m->params[PolyQuanta::OFF_PARAM[2]].setValue(7.f / 12.f);
    rack::ui::Menu* tuningMenu = tuningMenuFor(m, noImport);
    hi::ui::menu::StayOpenItem* tuning = itemStarting(tuningMenu, "Tuning");
    rack::ui::Menu* tuningSub = tuning ? tuning->createChildMenu() : nullptr;
    hi::ui::menu::StayOpenItem* nonOctave = tuningSub ? itemStarting(tuningSub, "Non-octave") : nullptr;
    rack::ui::Menu* nonOctaveSub = nonOctave ? nonOctave->createChildMenu() : nullptr;
    hi::ui::menu::StayOpenItem* bp = nonOctaveSub ? itemStarting(nonOctaveSub, "Bohlen-Pierce") : nullptr;
    if (bp) {
        checkOneStep(m, tuning->getText() + " " + nonOctave->getText() + " " + bp->getText(), [bp]{ click(bp); }, "picking Bohlen-Pierce");
        const float kept = m->params[PolyQuanta::OFF_PARAM[2]].getValue();
        check(hi::dsp::offsetSteps(kept, hi::dsp::stepsPerOctave(m->tuning.latest())) == 8, "picking Bohlen-Pierce turns channel 3's 7 steps of 12-EDO to 8");
        APP->history->undo();
        check(m->params[PolyQuanta::OFF_PARAM[2]].getValue() == 7.f / 12.f && m->tuning.periodOct() == 1.f,
              "Undo of the tuning change brings back 12-EDO and channel 3's offset of 7 steps");
        APP->history->redo();
        check(m->params[PolyQuanta::OFF_PARAM[2]].getValue() == kept, "Redo brings back its 8 steps of Bohlen-Pierce");
    }
    check(bp, "Tuning ▸ Non-octave offers Bohlen-Pierce");
    delete nonOctaveSub; delete tuningSub; delete tuningMenu; removeModule(m);
}

// The panel's layout table (hi::ui::layout): no two controls, lights, readouts, name boxes, strip boxes, arrows,
// dividers, labels or screws overlap, labels sit at least 0.6 mm from each other and from the dividers, no two frames
// overlap and none covers a screw, everything has a size and sits within the panel, and each control, light, readout,
// box, arrow and label within its frame, but the title, the one label on the panel's background, which keeps the
// labels' 0.6 mm from every section, reads "POLYQUANTA: EXPRESSIVE POLYPHONIC QUANTIZER", and has its capitals centred
// between the panel's top edge and the global strip's, the highest section (Title between the screws). The capitals'
// middle is worked out apart from capitalsMiddleMM, from Share Tech Mono's ascent, descent and cap height as fontTools
// reads them: 885, -242 and 700 units.
// Each label's box is its text's widest as Rack draws it (textWidthMM), since the harness measures no font, and every
// label is in capitals.
std::string layoutItemName(const hi::ui::layout::Item& it) {
    using hi::ui::layout::Kind;
    switch (it.kind) {
        case Kind::Screw: return "screw " + std::to_string(it.id);
        case Kind::Frame: return rack::string::f("the frame at %.2f, %.2f mm", it.x, it.y);
        case Kind::Divider: return rack::string::f("the divider at %.2f, %.2f mm", it.x, it.y);
        case Kind::Ring: return "param " + std::to_string(it.id) + "'s ring";
        case Kind::Param: return "param " + std::to_string(it.id);
        case Kind::Input: return "input " + std::to_string(it.id);
        case Kind::Output: return "output " + std::to_string(it.id);
        case Kind::Light: return "light " + std::to_string(it.id);
        case Kind::Readout: return "channel " + std::to_string(it.id + 1) + "'s readout";
        case Kind::NameBox: return "channel " + std::to_string(it.id + 1) + "'s name box";
        case Kind::MenuBox: return "the global strip's box " + std::to_string(it.id);
        case Kind::Arrow: return rack::string::f("the %s arrow at %.2f, %.2f mm", it.id == hi::ui::layout::kArrowLeft ? "left" : "right", it.x, it.y);
        case Kind::Label: return rack::string::f("the label \"%s\" at %.2f, %.2f mm", it.text.c_str(), it.x, it.y);
    }
    return "";
}
void checkPanelLayout() {
    using namespace hi::ui::layout;
    const float panelW = pqlayout::kWidth, panelH = kPanelHeightMM;
    const float labelClearance = 0.6f;
    // Whether a and b come closer than `gap`
    auto closer = [](const Item& a, const Item& b, float gap) {
        return a.left() < b.right() + gap && b.left() < a.right() + gap && a.top() < b.bottom() + gap && b.top() < a.bottom() + gap;
    };
    auto inside = [](const Item& a, const Item& outer) {
        return a.left() >= outer.left() && a.right() <= outer.right() && a.top() >= outer.top() && a.bottom() <= outer.bottom();
    };
    auto text = [](const Item& it) { return it.kind == Kind::Label; };
    const Table t = polyQuantaLayout();
    std::vector<std::string> unframed;
    for (const Item& it : t) if (it.kind == Kind::Label && it.frame < 0) unframed.push_back(it.text);
    check(unframed == std::vector<std::string>({"POLYQUANTA: EXPRESSIVE POLYPHONIC QUANTIZER"}),
          "the one label on the panel's background is the title, not " + std::to_string(unframed.size()) + " label(s)");
    float stripTop = panelH;
    for (const Item& it : t) if (it.kind == Kind::Frame) stripTop = std::min(stripTop, it.top());
    for (const Item& it : t) {
        if (it.kind != Kind::Label || it.frame >= 0) continue;
        const float capitalsMiddle = it.top() + pxToMM(it.textPx) * (885.f - 350.f) / (885.f + 242.f);
        check(std::fabs(capitalsMiddle - stripTop * 0.5f) < 1e-3f,
              rack::string::f("the title's capitals are centred at %.3f mm, between the panel's top and the strip's at %.3f mm, not at %.3f mm",
                              stripTop * 0.5f, stripTop, capitalsMiddle));
    }
    for (size_t i = 0; i < t.size(); ++i) {
        const Item& a = t[i];
        check(a.left() >= 0.f && a.right() <= panelW && a.top() >= 0.f && a.bottom() <= panelH, layoutItemName(a) + " sits within the panel");
        check(a.w > 0.f && a.h > 0.f, layoutItemName(a) + rack::string::f(" has a size, not %.2f x %.2f mm", a.w, a.h));
        const bool frameless = a.kind == Kind::Frame || a.kind == Kind::Screw;
        if (frameless || a.kind != Kind::Label)
            check(frameless == (a.frame < 0), layoutItemName(a) + (frameless ? " has no frame" : " has a frame"));
        if (a.kind == Kind::Label && a.frame < 0)
            for (const Item& f : t)
                if (f.kind == Kind::Frame) check(!closer(a, f, labelClearance), layoutItemName(a) + " keeps 0.6 mm from every section");
        if (a.frame >= 0 && a.frame < (int)t.size())
            check(t[(size_t)a.frame].kind == Kind::Frame && inside(a, t[(size_t)a.frame]), layoutItemName(a) + " sits within its frame");
        if (text(a))
            check(std::fabs(a.w - textWidthMM(a.text, a.textPx)) < 1e-4f, layoutItemName(a) + "'s box is its text's widest");
        if (a.kind == Kind::Label)
            check(std::none_of(a.text.begin(), a.text.end(), [](char c) { return c >= 'a' && c <= 'z'; }), layoutItemName(a) + " is in capitals");
        for (size_t j = i + 1; j < t.size(); ++j) {
            const Item& b = t[j];
            // A frame holds what sits in it, so a frame is compared only with the other frames and the screws
            const bool aFrame = a.kind == Kind::Frame, bFrame = b.kind == Kind::Frame;
            if (aFrame != bFrame && a.kind != Kind::Screw && b.kind != Kind::Screw) continue;
            // A ring is drawn around its own knob
            if ((a.kind == Kind::Ring && b.kind == Kind::Param && a.id == b.id) || (b.kind == Kind::Ring && a.kind == Kind::Param && a.id == b.id)) continue;
            // Labels, and a divider and a label, keep the labels' clearance, which the dividers are built at exactly, so
            // it's checked within a micrometre for the floats' rounding
            const bool clear = (text(a) || a.kind == Kind::Divider) && (text(b) || b.kind == Kind::Divider) && (text(a) || text(b));
            check(!closer(a, b, clear ? labelClearance - 1e-3f : 0.f),
                  layoutItemName(a) + " and " + layoutItemName(b) + (clear ? " are at least 0.6 mm apart" : " don't overlap"));
        }
    }
}

// A label's box is as wide as Rack draws it at its widest, at a zoom times pixel ratio from 0.75 to 2, where fontstash
// rounds each glyph's advance to whole pixels: "Attenuverter" at 7 px, a channel number and the widest readout at 9 px,
// against widths worked out apart from textWidthMM, in Python, from fontstash's rounding and Share Tech Mono's advance.
void checkLabelWidths() {
    struct Width { const char* text; float px; float mm; };
    const Width widths[] = {{"Attenuverter", 7.f, 16.0421f}, {"8", 9.f, 1.6321f}, {"-12000.00¢", 9.f, 16.3213f}};
    for (const Width& w : widths) {
        const float got = hi::ui::layout::textWidthMM(w.text, w.px);
        check(std::fabs(got - w.mm) < 1e-3f, rack::string::f("\"%s\" at %g px is %.4f mm wide as Rack draws it, not %.4f", w.text, w.px, w.mm, got));
    }
}

// Each theme's plain background is the table's panel size, which the widget draws it at, read with Rack's nanosvg.
void checkBackgroundSizes() {
    using hi::ui::layout::kPanelHeightMM;
    for (hi::ui::layout::Theme theme : {hi::ui::layout::Theme::Dark, hi::ui::layout::Theme::Orange}) {
        const char* file = themeFile(theme);
        const std::string path = std::string(PQ_REPO) + "/" + file;
        NSVGimage* image = nsvgParseFromFile(path.c_str(), "mm", 96.f);
        check(image != nullptr, std::string(file) + " reads");
        if (!image) continue;
        // nanosvg gives the image's size in pixels at the dpi given
        const float widthMM = image->width * 25.4f / 96.f, heightMM = image->height * 25.4f / 96.f;
        check(std::fabs(widthMM - pqlayout::kWidth) < 1e-3f && std::fabs(heightMM - kPanelHeightMM) < 1e-3f,
              rack::string::f("%s is the table's %.2f x %.2f mm, not %.2f x %.2f", file, pqlayout::kWidth, kPanelHeightMM, widthMM, heightMM));
        nsvgDelete(image);
    }
}

// The panel shows every output and every input once, IN 1-8, POLY IN, MOD 1-8, MOD ALL, CHANGE 1-8, CHANGES, OUT 1-8
// and POLY OUT, each channel block's light, name box and readout for channels 1-8, the global strip's four boxes once
// each, each between a left and a right arrow, and each param once, in its ring, but never the params left off the
// panel: the Rise and Fall shape knobs. Each block's 16 knobs read row by row
// from the left in the order a MOD input's poly channels follow, STEP first, so a mono cable moves the steps, then
// OCTAVE, STRENGTH, DETUNE, the slew row and the vibrato's two rows (MOD inputs in docs/design.md), which is
// PolyQuanta::blockKnob's.
void checkPanelControls() {
    using namespace hi::ui::layout;
    typedef PolyQuanta P;
    auto count = [](const Table& t, Kind kind, int id) {
        int n = 0;
        for (const Item& it : t) n += it.kind == kind && it.id == id;
        return n;
    };
    const std::set<int> offPanel = {P::RISE_SHAPE_PARAM, P::FALL_SHAPE_PARAM};
    {
        const Table t = polyQuantaLayout();
        for (int id = 0; id < P::PARAMS_LEN; ++id) {
            const int want = offPanel.count(id) ? 0 : 1;
            check(count(t, Kind::Param, id) == want, "the panel shows param " + std::to_string(id) + " " + std::to_string(want) + " time(s)");
            check(count(t, Kind::Ring, id) == want, "the panel shows param " + std::to_string(id) + "'s ring " + std::to_string(want) + " time(s)");
        }
        for (const Item& ring : t) {
            if (ring.kind != Kind::Ring) continue;
            for (const Item& knob : t)
                if (knob.kind == Kind::Param && knob.id == ring.id)
                    check(ringCentre(ring).minus(rack::math::Vec(knob.x, knob.y)).norm() < 1e-4f && ringRadiusMM(ring) > knob.w * 0.5f,
                          layoutItemName(ring) + " is drawn around its knob");
        }
        for (int c = 0; c < P::kChannels; ++c) {
            int block = -1;
            for (const Item& it : t) if (it.kind == Kind::NameBox && it.id == c) block = it.frame;
            std::vector<const Item*> knobs;
            for (const Item& it : t) if (it.kind == Kind::Param && it.frame == block) knobs.push_back(&it);
            std::sort(knobs.begin(), knobs.end(), [](const Item* a, const Item* b) {
                return std::fabs(a->y - b->y) > 1e-3f ? a->y < b->y : a->x < b->x;
            });
            std::vector<int> read, list;
            for (const Item* k : knobs) read.push_back(k->id);
            for (int k = 0; k < P::kBlockKnobs; ++k) list.push_back(P::blockKnob(c, k).id);
            const std::vector<int> want = {P::OFF_PARAM[c], P::CH_OCTAVE_PARAM + c, P::CH_STRENGTH_PARAM + c, P::CH_DETUNE_PARAM + c,
                                           P::SL_PARAM[c], P::CH_RISE_SHAPE_PARAM + c, P::CH_FALL_TIME_PARAM + c, P::CH_FALL_SHAPE_PARAM + c,
                                           P::VIB_RATE_PARAM + c, P::VIB_DEPTH_PARAM + c, P::VIB_OFFSET_PARAM + c, P::VIB_DELAY_PARAM + c,
                                           P::VIB_SWELL_PARAM + c, P::VIB_WAVE_PARAM + c, P::VIB_WIDTH_PARAM + c, P::VIB_DRIFT_PARAM + c};
            check(list == want, "channel " + std::to_string(c + 1) + "'s knobs take the MOD inputs' channels STEP first");
            check(read == want, "channel " + std::to_string(c + 1) + "'s block shows its 16 knobs in the MOD inputs' order");
        }
        for (int id = 0; id < P::INPUTS_LEN; ++id) check(count(t, Kind::Input, id) == 1, "the panel shows input " + std::to_string(id) + " once");
        for (int id = 0; id < P::OUTPUTS_LEN; ++id) check(count(t, Kind::Output, id) == 1, "the panel shows output " + std::to_string(id) + " once");
        for (int id = 0; id < P::LIGHTS_LEN; id += 2) check(count(t, Kind::Light, id) == 1, "the panel shows light " + std::to_string(id) + " once");
        for (int b = 0; b < kGlobalStripBoxes; ++b) check(count(t, Kind::MenuBox, b) == 1, "the global strip shows box " + std::to_string(b) + " once");
        for (const Item& box : t) {
            if (box.kind != Kind::MenuBox) continue;
            int left = 0, right = 0;
            for (const Item& a : t)
                if (a.kind == Kind::Arrow && a.frame == box.frame && std::fabs(a.y - box.y) < 1e-3f) {
                    const float gap = a.x < box.x ? box.left() - a.right() : a.left() - box.right();
                    if (gap >= 0.f && gap <= pqlayout::kArrowGap + 1e-3f) (a.x < box.x ? left : right) += a.id == (a.x < box.x ? kArrowLeft : kArrowRight);
                }
            check(left == 1 && right == 1, layoutItemName(box) + " sits between a left arrow and a right arrow");
        }
        check(count(t, Kind::Arrow, kArrowLeft) == kGlobalStripBoxes && count(t, Kind::Arrow, kArrowRight) == kGlobalStripBoxes,
              "the global strip has one left and one right arrow for each box");
        for (int c = 0; c < P::kChannels; ++c) {
            check(count(t, Kind::Readout, c) == 1, "channel " + std::to_string(c + 1) + "'s readout shows once");
            check(count(t, Kind::NameBox, c) == 1, "channel " + std::to_string(c + 1) + "'s name box shows once");
        }
    }
}

// Each channel's name box is its readout's size, beside it, and holds its default name, "CHANNEL 01" to "CHANNEL 08".
void checkNameBoxes() {
    using namespace hi::ui::layout;
    const Table t = polyQuantaLayout();
    for (const Item& name : t) {
        if (name.kind != Kind::NameBox) continue;
        for (const Item& readout : t)
            if (readout.kind == Kind::Readout && readout.id == name.id)
                check(std::fabs(name.w - readout.w) < 1e-4f && std::fabs(name.h - readout.h) < 1e-4f && std::fabs(name.y - readout.y) < 1e-4f,
                      "channel " + std::to_string(name.id + 1) + "'s name box is its readout's size, beside it");
        check(name.text == hi::dsp::defaultChannelName(name.id), "channel " + std::to_string(name.id + 1) + "'s name box starts with its default name");
        check(name.w >= textWidthMM(name.text, name.textPx), "channel " + std::to_string(name.id + 1) + "'s name box holds its name");
    }
}

// The label below each jack names that jack, so a jack placed over another's label fails: POLY IN on the input today's
// patches use, IN 1-8 on their own, MOD 1-8 and MOD ALL, CHANGE 1-8 and CHANGES, and OUT 1-8 and POLY OUT. MOD ALL's
// and CHANGES' labels are their ports' names too, which their tooltips show, while POLY IN and POLY OUT are named "POLY
// V/oct", to which Rack adds "input" or "output", so their tooltips repeat no word (Channel names).
void checkJackLabels() {
    using namespace hi::ui::layout;
    typedef PolyQuanta P;
    const std::map<std::pair<Kind, int>, std::string> ofNoChannel = {
        {{Kind::Input, P::POLY_INPUT}, "POLY IN"}, {{Kind::Output, P::POLY_OUTPUT}, "POLY OUT"},
        {{Kind::Input, P::MOD_ALL_INPUT}, "MOD ALL"}, {{Kind::Output, P::CHANGES_OUTPUT}, "CHANGES"},
    };
    const std::map<std::pair<Kind, int>, std::string> portNames = {
        {{Kind::Input, P::POLY_INPUT}, "POLY V/oct"}, {{Kind::Output, P::POLY_OUTPUT}, "POLY V/oct"},
        {{Kind::Input, P::MOD_ALL_INPUT}, "MOD ALL"}, {{Kind::Output, P::CHANGES_OUTPUT}, "CHANGES"},
    };
    std::map<std::pair<Kind, int>, std::string> want = ofNoChannel;
    for (int n = 1; n <= P::kChannels; ++n) {
        want[{Kind::Input, P::CH_INPUT + n - 1}] = "IN " + std::to_string(n);
        want[{Kind::Output, P::CH_OUTPUT + n - 1}] = "OUT " + std::to_string(n);
        want[{Kind::Input, P::MOD_INPUT + n - 1}] = "MOD " + std::to_string(n);
        want[{Kind::Output, P::CHANGE_OUTPUT + n - 1}] = "CHANGE " + std::to_string(n);
    }
    H h(1);
    const Table t = polyQuantaLayout();
    for (const Item& jack : t) {
        if (jack.kind != Kind::Input && jack.kind != Kind::Output) continue;
        const Item* below = nullptr;
        for (const Item& l : t)
            if (l.kind == Kind::Label && l.frame == jack.frame && std::fabs(l.x - jack.x) < 1e-3f && l.top() > jack.bottom() && l.top() - jack.bottom() < 1.f)
                below = &l;
        const auto expected = want.find({jack.kind, jack.id});
        check(expected != want.end() && below && below->text == expected->second,
              layoutItemName(jack) + "'s label reads \"" + (below ? below->text : std::string("(none)")) + "\", naming another jack or none");
        const auto portName = portNames.find({jack.kind, jack.id});
        if (portName != portNames.end()) {
            const std::string port = jack.kind == Kind::Input ? h.m->inputInfos[(size_t)jack.id]->getName() : h.m->outputInfos[(size_t)jack.id]->getName();
            check(port == portName->second, layoutItemName(jack) + "'s port is named \"" + port + "\", not \"" + portName->second + "\"");
        }
    }
}

// Each channel's jacks take its name (Channel names), its default included: IN 3 and OUT 3 are named "CHANNEL 03 V/oct",
// MOD 3 "CHANNEL 03 mod" and CHANGE 3 "CHANNEL 03 change", to which Rack's tooltip adds "input" or "output" through its
// translations, which the harness doesn't load, and they follow a rename and a patch's load at once. Each keeps the
// description it was given, which names its channel.
void checkJackNames() {
    typedef PolyQuanta P;
    PolyQuanta* m = new PolyQuanta();
    auto checkNames = [m](int c, const std::string& name, const std::string& when) {
        const std::vector<std::string> got = {m->inputInfos[(size_t)(P::CH_INPUT + c)]->getName(), m->outputInfos[(size_t)(P::CH_OUTPUT + c)]->getName(),
                                              m->inputInfos[(size_t)(P::MOD_INPUT + c)]->getName(), m->outputInfos[(size_t)(P::CHANGE_OUTPUT + c)]->getName()};
        const std::vector<std::string> want = {name + " V/oct", name + " V/oct", name + " mod", name + " change"};
        check(got == want, when + ", channel " + std::to_string(c + 1) + "'s jacks read \"" + got[0] + "\", \"" + got[1] + "\", \"" + got[2] +
                               "\" and \"" + got[3] + "\", not \"" + want[0] + "\" and so on");
    };
    for (int c = 0; c < P::kChannels; ++c) checkNames(c, rack::string::f("CHANNEL %02d", c + 1), "in a new module");
    for (int c = 0; c < P::kChannels; ++c) {
        rack::engine::PortInfo* const infos[] = {m->inputInfos[(size_t)(P::CH_INPUT + c)], m->outputInfos[(size_t)(P::CH_OUTPUT + c)],
                                                 m->inputInfos[(size_t)(P::MOD_INPUT + c)], m->outputInfos[(size_t)(P::CHANGE_OUTPUT + c)]};
        for (rack::engine::PortInfo* info : infos)
            check(info->description.find("hannel " + std::to_string(c + 1) + "'s") != std::string::npos,
                  "\"" + info->getName() + "\" keeps the description naming channel " + std::to_string(c + 1) + ", not \"" + info->description + "\"");
    }
    m->renameChannel(2, "BASS");                                    // as the name box renames it
    checkNames(2, "BASS", "renamed BASS");
    checkNames(3, "CHANNEL 04", "beside a rename");
    PolyQuanta* saved = new PolyQuanta();
    saved->names.names[7] = "LEAD";
    json_t* patch = saved->dataToJson();
    m->dataFromJson(patch);
    checkNames(7, "LEAD", "loaded as LEAD");
    checkNames(2, "CHANNEL 03", "after a load of a patch naming it so");
    json_decref(patch);
    delete saved;
    delete m;
}

// The Panel section offers the panel's theme, Dark, Orange or Auto, showing the one in effect as its value and
// ticking its row, "Sample CV arcs", unticked at first, and, given the export, as a dev build gives it, the layout
// export, Rack's own item, which closes the menu; a pick or a tick changes the widget's choice and records no undo
// step, since it's the widget's, which a patch doesn't save, and the export runs the export given, recording none. A
// new widget shows Orange with no sample arcs. Auto shows Dark while Rack's dark panel setting is on and Orange while
// it's off. The widget swaps its background once the theme shown changes, by a pick or by Rack's setting under Auto,
// and only then. The title, on the panel's background, reads black while Orange shows and light while Dark does, while
// a label in a section reads light on both. The export itself isn't run, since it writes into Rack's user folder.
void checkPanelMenu() {
    using namespace hi::ui::layout;
    PolyQuanta* m = addedModule();
    PolyQuantaPanelChoices choices;
    check(choices.look.theme == Theme::Orange, "a new panel's theme is Orange");
    const Table t = polyQuantaLayout();
    const Item* title = nullptr;
    const Item* inSection = nullptr;
    for (const Item& it : t) {
        if (it.kind != Kind::Label) continue;
        if (it.frame < 0) title = &it;
        else if (!inSection) inSection = &it;
    }
    auto same = [](NVGcolor a, NVGcolor b) { return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a; };
    const std::string exportText = "Export layout SVG (user folder)";
    int exports = 0;
    rack::ui::Menu* menu = new rack::ui::Menu;
    rack::ui::Menu* releaseMenu = new rack::ui::Menu;
    {
        hi::ui::menu::ModuleScope owner(m);
        appendPanelMenu(menu, choices, [&exports]{ ++exports; });
        appendPanelMenu(releaseMenu, choices, nullptr);
    }
    auto itemCount = [](rack::ui::Menu* in) {
        int n = 0;
        for (rack::widget::Widget* w : in->children) if (dynamic_cast<rack::ui::MenuItem*>(w)) ++n;
        return n;
    };
    hi::ui::menu::StayOpenItem* themeItem = itemInSection(menu, "Panel", "Theme");
    hi::ui::menu::StayOpenItem* sampleItem = itemInSection(menu, "Panel", "Sample CV arcs");
    rack::ui::MenuItem* exportItem = closingItemInSection(menu, "Panel", exportText);
    check(themeItem && sampleItem && exportItem && itemCount(menu) == 3,
          "the Panel section has Theme, Sample CV arcs and, given the export, the layout export, which closes the menu");
    check(itemInSection(releaseMenu, "Panel", "Theme") && itemInSection(releaseMenu, "Panel", "Sample CV arcs") && itemCount(releaseMenu) == 2,
          "without the export, as in a release build, the Panel section has Theme and Sample CV arcs only");
    if (exportItem) checkNoStep([exportItem]{ click(exportItem); }, "the layout export");
    check(exports == 1, "the layout export runs the export it's given, once, not " + std::to_string(exports) + " times");
    delete releaseMenu;
    check(!choices.look.sampleCvArcs && sampleItem && !sampleItem->isChecked(), "a new panel shows no sample CV arcs, unticked");
    for (bool on : {true, false}) {
        if (!sampleItem) break;
        checkNoStep([sampleItem]{ click(sampleItem); }, std::string("ticking Sample CV arcs ") + (on ? "on" : "off"));
        check(choices.look.sampleCvArcs == on && sampleItem->isChecked() == on, std::string("Sample CV arcs turns ") + (on ? "on" : "off"));
    }
    if (themeItem) {
        check(themeItem->getRightText() == "Orange", "Theme shows Orange at first");
        rack::ui::Menu* rows = themeItem->createChildMenu();
        check(sortedTextsOf(rows) == std::vector<std::string>({"Auto", "Dark", "Orange"}), "Theme offers Dark, Orange and Auto");
        const bool preferDark = rack::settings::preferDarkPanels;
        Theme drawn = shownTheme(choices.look.theme);           // the background a new widget loads
        // Each pick under Rack's dark panel setting off and on, and the theme it should show then
        const struct { const char* row; Theme theme; bool rackDark; Theme shown; } picks[] = {
            {"Dark", Theme::Dark, false, Theme::Dark}, {"Dark", Theme::Dark, true, Theme::Dark},
            {"Orange", Theme::Orange, false, Theme::Orange}, {"Orange", Theme::Orange, true, Theme::Orange},
            {"Auto", Theme::Auto, false, Theme::Orange}, {"Auto", Theme::Auto, true, Theme::Dark}};
        for (const auto& p : picks) {
            hi::ui::menu::StayOpenItem* row = itemNamed(rows, p.row);
            if (!row) continue;
            rack::settings::preferDarkPanels = p.rackDark;
            const std::string where = std::string(p.row) + (p.rackDark ? " with Rack's dark panels on" : " with Rack's dark panels off");
            checkNoStep([row]{ click(row); }, "picking " + where);
            check(choices.look.theme == p.theme && row->isChecked() && themeItem->getRightText() == p.row,
                  "picking " + where + " sets it, ticks it and shows it");
            const bool orange = p.shown == Theme::Orange;
            check(shownTheme(choices.look.theme) == p.shown, where + std::string(" shows ") + (orange ? "Orange" : "Dark"));
            const bool swaps = p.shown != drawn;
            const char* load = themeFileToLoad(choices.look.theme, drawn);
            check(std::string(load ? load : "") == (swaps ? themeFile(p.shown) : "") && drawn == p.shown,
                  where + (swaps ? std::string(" swaps the background for ") + (orange ? "Orange's" : "Dark's") : std::string(" keeps the background")));
            check(!themeFileToLoad(choices.look.theme, drawn), where + " swaps the background only once");
            check(title && same(labelColor(*title, choices.look.theme), orange ? nvgRGB(0, 0, 0) : lightText()),
                  std::string("the title reads ") + (orange ? "black" : "light") + " on " + where);
            check(inSection && same(labelColor(*inSection, choices.look.theme), lightText()), "a label in a section reads light on " + where);
        }
        rack::settings::preferDarkPanels = preferDark;
        check(std::string(themeFile(Theme::Dark)) != themeFile(Theme::Orange), "Dark and Orange show different backgrounds");
        delete rows;
    }
    delete menu;
    removeModule(m);
}

// The menu's section labels, in order.
std::vector<std::string> sectionLabels(rack::ui::Menu* menu) {
    std::vector<std::string> out;
    for (rack::widget::Widget* w : menu->children)
        if (auto* label = dynamic_cast<rack::ui::MenuLabel*>(w)) out.push_back(label->text);
    return out;
}
// Whether the menu's section labelled `section` offers exactly the items and sliders whose texts start with `starts`,
// one each, counting Rack's own items too; a slider's text is its quantity's label.
bool sectionOffers(rack::ui::Menu* menu, const std::string& section, const std::vector<std::string>& starts) {
    std::vector<std::string> texts;
    bool inSection = false;
    for (rack::widget::Widget* w : menu->children) {
        if (auto* label = dynamic_cast<rack::ui::MenuLabel*>(w)) inSection = label->text == section;
        else if (!inSection) continue;
        else if (auto* item = dynamic_cast<rack::ui::MenuItem*>(w)) {
            auto* stayOpen = dynamic_cast<hi::ui::menu::StayOpenItem*>(item);
            texts.push_back(stayOpen ? stayOpen->getText() : item->text);
        } else if (auto* slider = dynamic_cast<rack::ui::Slider*>(w))
            texts.push_back(slider->quantity ? slider->quantity->getLabel() : std::string());
    }
    if (texts.size() != starts.size()) return false;
    for (const std::string& start : starts) {
        int matches = 0;
        for (const std::string& text : texts) matches += text.compare(0, start.size(), start) == 0;
        if (matches != 1) return false;
    }
    return true;
}

// The module menu (appendModuleMenu), built as the widget builds it, runs its sections Quantization, Output and Panel,
// in that order (Module menu order in docs/design.md). Quantization offers Signal chain, Round, Stickiness
// and Strum, and Output only Channels, which holds the fade time.
void checkModuleMenu() {
    PolyQuanta* m = addedModule();
    PolyQuantaPanelChoices choices;
    rack::ui::Menu* menu = new rack::ui::Menu;
    appendModuleMenu(menu, m, choices, std::function<void()>());
    check(sectionLabels(menu) == std::vector<std::string>({"Quantization", "Output", "Panel"}),
          "the module menu's sections run Quantization, Output and Panel");
    check(sectionOffers(menu, "Quantization", {"Signal chain", "Round", "Stickiness", "Strum"}),
          "the Quantization section offers Signal chain, Round, Stickiness and Strum");
    check(sectionOffers(menu, "Output", {"Channels"}), "the Output section offers only Channels");
    delete menu;
    removeModule(m);
}

// Each knob's ring draws its setting's arc from the knob's zero, the middle for a knob whose range is centred on 0,
// such as OCTAVE, DETUNE or a curve, and the left end for the rest, such as STRENGTH or WAVE, to its setting, and its
// CV arc only while CV moves the knob: nothing gives CV yet, so only while the Panel section's "Sample CV arcs" is on,
// a quarter of the travel on from the setting, or back from one in the last quarter (Knob rings in docs/design.md).
// In the module browser a ring draws its dots alone.
void checkKnobRings() {
    using namespace hi::ui::layout;
    typedef PolyQuanta P;
    PolyQuanta* m = addedModule();
    const Table t = polyQuantaLayout();
    Look look;
    auto ringOf = [&t](int id) {
        Item ring;
        ring.kind = Kind::Ring;
        for (const Item& it : t) if (it.kind == Kind::Ring && it.id == id) ring = it;
        return ring;
    };
    const struct { const char* name; int id; float value; float from, to; } settings[] = {
        {"OCTAVE at +2", P::CH_OCTAVE_PARAM + 0, 2.f, 0.5f, 0.7f},
        {"DETUNE at -50 cents", P::CH_DETUNE_PARAM + 1, -50.f, 0.5f, 0.25f},
        {"a rise curve at +0.5", P::CH_RISE_SHAPE_PARAM + 2, 0.5f, 0.5f, 0.75f},
        {"STRENGTH at 50%", P::CH_STRENGTH_PARAM + 3, 0.5f, 0.f, 0.5f},
        {"WAVE at Triangle", P::VIB_WAVE_PARAM + 4, 1.f, 0.f, 0.5f},
        {"STRENGTH at 90%", P::CH_STRENGTH_PARAM + 5, 0.9f, 0.f, 0.9f},
    };
    for (const auto& k : settings) {
        m->params[(size_t)k.id].setValue(k.value);
        std::unique_ptr<KnobRing> ring(polyQuantaRing(ringOf(k.id), m, &look));
        const KnobRing::Arc setting = ring->settingArc();
        check(std::fabs(setting.from - k.from) < 1e-5f && std::fabs(setting.to - k.to) < 1e-5f,
              rack::string::f("%s's ring draws its setting from %.2f to %.2f of its travel, not %.2f to %.2f", k.name, k.from, k.to, setting.from, setting.to));
        look.sampleCvArcs = false;
        check(ring->cvArc().empty(), std::string(k.name) + "'s ring draws no CV arc while nothing gives CV");
        look.sampleCvArcs = true;
        const KnobRing::Arc cv = ring->cvArc();
        const float moved = k.to <= 0.75f ? k.to + 0.25f : k.to - 0.25f;
        check(std::fabs(cv.from - k.to) < 1e-5f && std::fabs(cv.to - moved) < 1e-5f,
              rack::string::f("%s's ring draws the sample CV arc from %.2f to %.2f, not %.2f to %.2f", k.name, k.to, moved, cv.from, cv.to));
    }
    std::unique_ptr<KnobRing> browser(polyQuantaRing(ringOf(P::CH_OCTAVE_PARAM), nullptr, &look));
    check(browser->settingArc().empty() && browser->cvArc().empty(), "a ring in the module browser draws no arcs");
    removeModule(m);
}

// Each global strip box is as wide as the longest value it shows, as Rack draws it (textWidthMM), plus its padding, so
// none is cut short with "…": the TUNING box's every EDO, non-octave preset and built-in unequal tuning, the ROOT box's
// every root of each, and the SCALE box's every preset scale of each, read through the boxes' own items
// (globalStripItem), and the PRESET box's "SELECT PRESET".
void checkStripBoxWidths() {
    using namespace hi::ui::layout;
    const Table t = polyQuantaLayout();
    float room[kGlobalStripBoxes] = {}, px[kGlobalStripBoxes] = {};
    for (const Item& it : t)
        if (it.kind == Kind::MenuBox && it.id >= 0 && it.id < kGlobalStripBoxes) { room[it.id] = it.w - 2.f * pqlayout::kBoxPadX; px[it.id] = it.textPx; }
    std::string widest[kGlobalStripBoxes];
    auto see = [&widest, &px](int box, const std::string& value) {
        if (textWidthMM(value, px[box]) > textWidthMM(widest[box], px[box])) widest[box] = value;
    };
    PolyQuanta* m = new PolyQuanta();
    std::unique_ptr<hi::ui::menu::StayOpenItem> tuning(globalStripItem(kTuningBox, m->tuning, nullptr));
    std::unique_ptr<hi::ui::menu::StayOpenItem> root(globalStripItem(kRootBox, m->tuning, nullptr));
    std::unique_ptr<hi::ui::menu::StayOpenItem> scale(globalStripItem(kScaleBox, m->tuning, nullptr));
    auto seeTuning = [&] {
        see(kTuningBox, tuning->getRightText());
        rack::ui::Menu* rootRows = root->createChildMenu();
        for (const std::string& row : rowsOf(rootRows)) see(kRootBox, row);
        delete rootRows;
        const hi::music::scale::PresetScales presets = m->tuning.presetScales();
        for (int i = 0; i < presets.count; ++i) {
            m->tuning.pickPreset(i);
            see(kScaleBox, scale->getRightText());
        }
    };
    for (int e = 1; e <= 120; ++e) { m->tuning.changeTuning(hi::dsp::kTuningEdo, e, 1.f); seeTuning(); }
    for (const hi::music::NonOctavePreset& p : hi::music::nonOctavePresets()) { m->tuning.changeTuning(hi::dsp::kTuningNonOctave, p.steps, p.periodOct); seeTuning(); }
    for (const hi::dsp::UnequalTuning* u : hi::music::unequalPresets()) { m->tuning.changeToUnequal(*u); seeTuning(); }
    see(kPresetBox, pqlayout::kPresetPrompt);
    for (int b = 0; b < kGlobalStripBoxes; ++b)
        check(!widest[b].empty() && textWidthMM(widest[b], px[b]) <= room[b] + 1e-4f,
              rack::string::f("the global strip's box %d holds its widest value, \"%s\", %.2f mm wide, in %.2f mm", b, widest[b].c_str(),
                              textWidthMM(widest[b], px[b]), room[b]));
    delete m;
}

// The global strip's boxes, built from the table as the widget builds them (polyQuantaStripBox, Global strip): the
// PRESET box shows its prompt and a click on it opens nothing yet, and the TUNING, ROOT and SCALE boxes show the values
// of the Tuning, Root and Scale items and a click opens that item's submenu as a menu of its own (SourcedMenu). A pick
// from the TUNING box's menu plays the tuning as one undo step, named after the item and the rows picked, and the box's
// value follows it, as the ROOT box's follows a root picked from its menu. In the module browser, which has no module,
// the boxes show a new module's values and a click opens nothing.
void checkStripBoxes() {
    using namespace hi::ui::layout;
    PolyQuanta* m = addedModule();
    const Table t = polyQuantaLayout();
    std::unique_ptr<hi::dsp::TuningModel> unused, browserTuning;
    std::unique_ptr<MenuBox> boxes[kGlobalStripBoxes], browserBoxes[kGlobalStripBoxes];
    for (const Item& it : t) {
        if (it.kind != Kind::MenuBox || it.id < 0 || it.id >= kGlobalStripBoxes) continue;
        boxes[it.id].reset(polyQuantaStripBox(it, m, unused));
        browserBoxes[it.id].reset(polyQuantaStripBox(it, nullptr, browserTuning));
    }
    bool all = true;
    for (int b = 0; b < kGlobalStripBoxes; ++b) all = all && boxes[b] && browserBoxes[b];
    check(all, "the table has each of the global strip's boxes");
    if (!all) { removeModule(m); return; }
    check(!unused, "a module's boxes show its own tuning, holding none for the module browser");

    check(!boxes[kPresetBox]->openMenu && !browserBoxes[kPresetBox]->openMenu, "a click on the PRESET box opens nothing");
    check(boxes[kPresetBox]->value() == pqlayout::kPresetPrompt && browserBoxes[kPresetBox]->value() == pqlayout::kPresetPrompt,
          "the PRESET box shows its prompt");
    {
        SceneStandIn scene;
        hi::ui::menu::SourcedMenu* opened[kGlobalStripBoxes] = {};
        std::unique_ptr<hi::ui::menu::StayOpenItem> items[kGlobalStripBoxes];
        for (int b : {kTuningBox, kRootBox, kScaleBox}) {
            {
                hi::ui::menu::ModuleScope owner(m);
                items[b].reset(globalStripItem(b, m->tuning, m));
            }
            const std::string name = items[b]->getText();
            check(boxes[b]->value() == items[b]->getRightText() && browserBoxes[b]->value() == items[b]->getRightText(),
                  name + "'s box shows the " + name + " item's value, a new module's in the module browser, not " + boxes[b]->value());
            check(!browserBoxes[b]->openMenu, "in the module browser a click on " + name + "'s box opens nothing");
            if (boxes[b]->openMenu) boxes[b]->openMenu();
            opened[b] = scene.lastMenu();
            rack::ui::Menu* own = items[b]->createChildMenu();
            check(opened[b] && own && !textsOf(opened[b]).empty() && textsOf(opened[b]) == textsOf(own),
                  "a click on " + name + "'s box opens the " + name + " item's submenu");
            delete own;
        }
        check(browserTuning != nullptr, "the module browser's boxes show a tuning of their own");
        check(boxes[kTuningBox]->value() == "12-EDO (100.00¢)", "a new module's TUNING box shows 12-EDO, not " + boxes[kTuningBox]->value());
        if (opened[kTuningBox] && opened[kRootBox]) {
            hi::ui::menu::StayOpenItem* edoItem = itemStarting(opened[kTuningBox], "EDO");
            rack::ui::Menu* edo = edoItem ? openSubmenu(opened[kTuningBox], edoItem) : nullptr;
            hi::ui::menu::StayOpenItem* nineteen = edo ? itemStarting(edo, "19 ") : nullptr;
            if (nineteen) checkOneStep(m, "Tuning " + edoItem->getText() + " " + nineteen->getText(), [nineteen]{ click(nineteen); }, "picking 19-EDO from the TUNING box");
            check(nineteen && m->tuning.settings().edo == 19 && boxes[kTuningBox]->value() == "19-EDO (63.16¢)",
                  "picking 19-EDO from the TUNING box plays it, and the box shows it, not " + boxes[kTuningBox]->value());
            check(browserBoxes[kTuningBox]->value() == "12-EDO (100.00¢)", "the module browser's TUNING box still shows 12-EDO");
            opened[kRootBox]->followRows();
            hi::ui::menu::StayOpenItem* two = itemStarting(opened[kRootBox], "2 (");
            if (two) click(two);
            check(two && m->tuning.settings().rootNote == 2 && boxes[kRootBox]->value() == two->getText(),
                  "picking root 2 from the ROOT box plays it, and the box shows it, not " + boxes[kRootBox]->value());
        }
        for (int b : {kTuningBox, kRootBox, kScaleBox}) if (opened[b]) opened[b]->setChildMenu(nullptr);
    }
    for (int b = 0; b < kGlobalStripBoxes; ++b) { boxes[b].reset(); browserBoxes[b].reset(); }
    removeModule(m);
}

// A global strip box's menu, open while an undo or redo changes the tuning, is built again for the tuning it plays,
// closing any submenu open in it, so no row is left for a step the tuning no longer has, while a change from its own
// rows leaves it as it is (Menus stay open).
void checkStripMenusFollowUndo() {
    PolyQuanta* m = addedModule();
    m->tuning.changeTuning(hi::dsp::kTuningEdo, 19, 1.f);
    rack::widget::Widget* overlay = new rack::widget::Widget;
    hi::ui::menu::SourcedMenu* scale = nullptr;
    hi::ui::menu::SourcedMenu* root = nullptr;
    rack::ui::Menu* tuningMenu = tuningMenuFor(m, noImport);
    hi::ui::menu::StayOpenItem* tuningItem = itemStarting(tuningMenu, "Tuning");
    {
        hi::ui::menu::ModuleScope owner(m);
        scale = new hi::ui::menu::SourcedMenu(globalStripItem(kScaleBox, m->tuning, m));
        root = new hi::ui::menu::SourcedMenu(globalStripItem(kRootBox, m->tuning, m));
    }
    overlay->addChild(scale);
    overlay->addChild(root);
    // 12-EDO picked from the Tuning menu, then the Scale menu's Degrees opened on its 12 rows, then Undo plays 19-EDO
    rack::ui::Menu* tuningSub = tuningItem ? tuningItem->createChildMenu() : nullptr;
    hi::ui::menu::StayOpenItem* edoItem = tuningSub ? itemStarting(tuningSub, "EDO") : nullptr;
    rack::ui::Menu* edoSub = edoItem ? edoItem->createChildMenu() : nullptr;
    hi::ui::menu::StayOpenItem* twelve = edoSub ? itemStarting(edoSub, "12 ") : nullptr;
    if (twelve) click(twelve);
    scale->followRows();
    root->followRows();
    rack::ui::Menu* degrees = openSubmenu(scale, itemStarting(scale, "Degrees"));
    check(twelve && m->tuning.settings().edo == 12 && itemsOf(degrees).size() == 12, "the SCALE box's Degrees opens 12-EDO's 12 rows");
    APP->history->undo();
    scale->followRows();
    check(m->tuning.settings().edo == 19 && !scale->childMenu, "after Undo, the SCALE box's menu is built again, without the 12 Degrees rows");
    degrees = openSubmenu(scale, itemStarting(scale, "Degrees"));
    check(itemsOf(degrees).size() == 19, "the SCALE box's Degrees then opens 19-EDO's 19 rows");
    root->followRows();
    check(rowsOf(root).size() == 19, "after Undo, the ROOT box's menu lists 19-EDO's 19 roots");
    // A root picked from the ROOT box's own menu leaves it as it is
    hi::ui::menu::StayOpenItem* two = itemStarting(root, "2 (");
    if (two) click(two);
    root->followRows();
    check(two && m->tuning.settings().rootNote == 2 && std::find(root->children.begin(), root->children.end(), two) != root->children.end(),
          "picking a root leaves the ROOT box's menu as it is");
    scale->setChildMenu(nullptr);
    delete edoSub; delete tuningSub; delete tuningMenu;
    delete overlay; removeModule(m);
}

// A strip box's left click opens its menu, and its other clicks go on to the module, so a right click opens the
// module's menu as it does on the rest of the panel.
void checkMenuBoxClicks() {
    hi::ui::layout::Item at;
    at.kind = hi::ui::layout::Kind::MenuBox;
    at.x = 20.f; at.y = 5.f; at.w = 20.f; at.h = 4.f; at.textPx = 9.f;
    hi::ui::layout::MenuBox box(at, pqlayout::kBoxPadX);
    int opens = 0;
    box.openMenu = [&opens]{ ++opens; };
    for (int button : {GLFW_MOUSE_BUTTON_LEFT, GLFW_MOUSE_BUTTON_RIGHT}) {
        rack::widget::EventContext context;
        rack::widget::Widget::ButtonEvent e;
        e.context = &context;
        e.button = button; e.action = GLFW_PRESS; e.mods = 0;
        e.pos = box.box.size.div(2.f);
        const int before = opens;
        box.onButton(e);
        const bool left = button == GLFW_MOUSE_BUTTON_LEFT;
        check((opens == before + 1) == left && (context.target == &box) == left,
              left ? "a left click on a strip box opens its menu" : "a right click on a strip box goes on to the module");
    }
}

// The layout table's name box of channel `c`, counted from 0, or nullptr.
const hi::ui::layout::Item* nameBoxItem(const hi::ui::layout::Table& t, int c) {
    for (const hi::ui::layout::Item& it : t)
        if (it.kind == hi::ui::layout::Kind::NameBox && it.id == c) return &it;
    return nullptr;
}

// Clicking into `box`, as Rack selects a text field, and out of it.
void selectBox(rack::ui::TextField* box) { APP->event->setSelectedWidget(box); }
void leaveBox() { APP->event->setSelectedWidget(nullptr); }

// A name box's handlers keep its name within 10 characters while it's typed in: an X typed into "CHANNEL 01" leaves it
// as it was, the cursor where it was, rather than pushing its end off, and a paste too long for the box leaves the
// name, cursor and selection as they were before it, whether it replaces a selection or fills an emptied box, or
// follows a change that fitted within the same frame. The box has no module, as in the module browser.
void checkNameBoxEdits() {
    const hi::ui::layout::Table t = polyQuantaLayout();
    const hi::ui::layout::Item* item = nameBoxItem(t, 0);
    check(item != nullptr, "channel 1 has a name box");
    if (!item) return;
    PolyQuantaWidget::NameBox box(*item, nullptr);
    selectBox(&box);
    box.cursor = box.selection = 8;
    box.step();
    rack::widget::Widget::SelectTextEvent typed;
    typed.codepoint = 'X';
    box.onSelectText(typed);
    check(box.text == "CHANNEL 01" && box.cursor == 8 && box.selection == 8, "an X typed before 01 in CHANNEL 01 leaves it, and the cursor, as they were, not \"" + box.text + "\"");
    box.setText("BASS");
    box.cursor = 1;
    box.selection = 3;
    box.step();
    box.insertText("LEAD SYNTHS!");
    check(box.text == "BASS" && box.cursor == 1 && box.selection == 3, "a 12-character paste over BASS's AS leaves BASS, its cursor and selection as they were, not \"" + box.text + "\"");
    box.selectAll();
    box.insertText("");
    box.step();
    box.insertText("LEAD SYNTHS!");
    check(box.text.empty() && box.cursor == 0 && box.selection == 0, "a 12-character paste into an emptied box leaves it empty, not \"" + box.text + "\"");
    box.insertText("LEAD SYNTH");
    check(box.text == "LEAD SYNTH", "a 10-character paste into an emptied box goes in");
    // A change that fits is kept at once, with no frame between it and the next, so an over-long one goes back to it
    box.setText("CHANNEL 1");
    box.cursor = box.selection = 9;
    box.step();
    box.insertText("0");
    box.insertText("LEAD");
    check(box.text == "CHANNEL 10" && box.cursor == 10 && box.selection == 10,
          "a 0 typed after CHANNEL 1, then an over-long paste with no frame between, leaves CHANNEL 10 and the cursor at its end, not \"" + box.text + "\"");
    leaveBox();
}

// A Ctrl+Z or Ctrl+Shift+Z pressed in a box, as Rack sends it to the selected widget, returning whether the box took
// it.
bool pressUndoKey(rack::ui::TextField* box, bool shift) {
    rack::widget::EventContext context;
    rack::widget::Widget::SelectKeyEvent e;
    e.context = &context;
    e.key = GLFW_KEY_Z;
    e.scancode = 0;
    e.keyName = "z";
    e.action = GLFW_PRESS;
    e.mods = RACK_MOD_CTRL | (shift ? GLFW_MOD_SHIFT : 0);
    box->onSelectKey(e);
    return e.isConsumed();
}

// A rename through channel 1's name box (Channel names): the box shows the channel's name, a rename from clicking into
// the box to leaving it is one undo step, "Rename channel 1", however many edits it holds, which Undo and Redo take
// back and forth, the box following them and a load; a click in and out records none. A box left empty gives the
// channel its default name, spaces at either end are trimmed, and a paste's line breaks and tabs are dropped, the
// cursor staying after the text pasted. Ctrl+Z or Ctrl+Shift+Z while typing leaves the box, which records the rename,
// and goes on to Rack, which undoes or redoes.
void checkNameBoxRename() {
    const hi::ui::layout::Table t = polyQuantaLayout();
    const hi::ui::layout::Item* item = nameBoxItem(t, 0);
    if (!item) { check(false, "channel 1 has a name box"); return; }
    PolyQuanta* m = addedModule();
    PolyQuantaWidget::NameBox box(*item, m);
    check(box.text == "CHANNEL 01", "channel 1's box shows its default name, not \"" + box.text + "\"");
    auto rename = [&box](const std::vector<std::string>& edits) {
        selectBox(&box);
        box.selectAll();
        for (const std::string& edit : edits) box.insertText(edit);
        leaveBox();
    };
    checkOneStep(m, "Rename channel 1", [&rename]{ rename({"", "B", "A", "S", "S"}); }, "renaming channel 1 to BASS, a letter at a time");
    check(m->names.names[0] == "BASS" && box.text == "BASS", "the rename names channel 1 BASS, which its box shows, not \"" + box.text + "\"");
    APP->history->undo();
    box.step();
    check(m->names.names[0] == "CHANNEL 01" && box.text == "CHANNEL 01", "Undo gives channel 1 its name back, which its box shows, not \"" + box.text + "\"");
    APP->history->redo();
    box.step();
    check(box.text == "BASS", "Redo names channel 1 BASS again, which its box shows, not \"" + box.text + "\"");
    checkNoStep([&box]{ selectBox(&box); leaveBox(); }, "a click into channel 1's box and out");

    checkOneStep(m, "Rename channel 1", [&rename]{ rename({""}); }, "emptying channel 1's box");
    check(m->names.names[0] == "CHANNEL 01" && box.text == "CHANNEL 01", "a box left empty gives its channel its default name, not \"" + box.text + "\"");
    rename({"  LEAD  "});
    check(m->names.names[0] == "LEAD" && box.text == "LEAD", "a name's spaces at either end are trimmed, not \"" + box.text + "\"");
    selectBox(&box);
    box.selectAll();
    box.insertText("PAD\n\t1");
    check(box.text == "PAD1" && box.cursor == 4 && box.selection == 4 && m->names.names[0] == "PAD1",
          "a paste's line break and tab are dropped, the cursor after the text pasted, not \"" + box.text + "\" at " + std::to_string(box.cursor));
    leaveBox();

    PolyQuanta* saved = new PolyQuanta();
    saved->names.names[0] = "KICK";
    json_t* patch = saved->dataToJson();
    m->dataFromJson(patch);
    box.step();
    check(box.text == "KICK", "a load's name shows in channel 1's box, not \"" + box.text + "\"");
    json_decref(patch);
    delete saved;

    for (bool shift : {false, true}) {
        const std::string key = shift ? "Ctrl+Shift+Z" : "Ctrl+Z";
        const int done = stepsDone();
        selectBox(&box);
        box.selectAll();
        box.insertText("HAT");
        const bool taken = pressUndoKey(&box, shift);
        check(APP->event->getSelectedWidget() == nullptr && !taken, key + " while typing leaves the box and goes on to Rack");
        check(stepsDone() == done + 1 && APP->history->getUndoName() == "Rename channel 1", key + " while typing records the rename first");
        APP->history->undo();
        box.step();
        check(m->names.names[0] == "KICK" && box.text == "KICK", "Rack's Undo after " + key + " takes the rename back, which the box shows, not \"" + box.text + "\"");
    }
    removeModule(m);
}

// Channel 4's name box menu (Channel names, Copy a channel) offers Rack's text items, Cut, Copy, Paste and Select all,
// and "Copy settings to ▸"; without a module, as in the module browser, it offers the text items alone. A text item
// selects the box before it acts, as Select all shows, so its change is part of the box's rename, and once the module
// is gone it does nothing.
void checkNameBoxMenu() {
    const hi::ui::layout::Table t = polyQuantaLayout();
    const hi::ui::layout::Item* item = nameBoxItem(t, 3);
    if (!item) { check(false, "channel 4 has a name box"); return; }
    auto itemTexts = [](rack::ui::Menu* menu) {
        std::vector<std::string> out;
        for (rack::widget::Widget* w : menu->children)
            if (auto* stayOpen = dynamic_cast<hi::ui::menu::StayOpenItem*>(w)) out.push_back(stayOpen->getText());
            else if (auto* menuItem = dynamic_cast<rack::ui::MenuItem*>(w)) out.push_back(menuItem->text);
        std::sort(out.begin(), out.end());
        return out;
    };
    auto textItem = [](rack::ui::Menu* menu, const std::string& text) -> rack::ui::MenuItem* {
        for (rack::widget::Widget* w : menu->children)
            if (auto* menuItem = dynamic_cast<rack::ui::MenuItem*>(w))
                if (!dynamic_cast<hi::ui::menu::StayOpenItem*>(menuItem) && menuItem->text == text) return menuItem;
        return nullptr;
    };
    const std::vector<std::string> textItems = {"Copy", "Cut", "Paste", "Select all"};

    PolyQuantaWidget::NameBox browserBox(*item, nullptr);
    rack::ui::Menu* browserMenu = nameBoxMenu(nullptr, 3, &browserBox);
    check(itemTexts(browserMenu) == textItems, "without a module, a name box's menu offers Cut, Copy, Paste and Select all alone");
    delete browserMenu;

    PolyQuanta* m = addedModule();
    PolyQuantaWidget::NameBox box(*item, m);
    rack::ui::Menu* menu = nameBoxMenu(m, 3, &box);
    std::vector<std::string> all = textItems;
    all.push_back("Copy settings to");
    std::sort(all.begin(), all.end());
    check(itemTexts(menu) == all, "channel 4's name box menu offers Cut, Copy, Paste, Select all and Copy settings to");
    rack::ui::MenuItem* selectAll = textItem(menu, "Select all");
    if (selectAll) {
        click(selectAll);
        check(APP->event->getSelectedWidget() == &box && box.selection == 0 && box.cursor == (int)box.text.size(),
              "Select all selects channel 4's box and all its name");
        leaveBox();
        APP->engine->removeModule(m);
        click(selectAll);
        check(APP->event->getSelectedWidget() == nullptr, "once its module is gone, Select all does nothing");
        APP->engine->addModule(m);
    }
    check(selectAll, "channel 4's name box menu has Select all");
    delete menu;
    removeModule(m);
}

// The Output section's Channels offers Auto, the counts 1 to 8 and no more, Channel spreading and the fade's submenu
// (Eight channels in docs/design.md). Each count ticks as it plays and is one step, and so is Auto. Spreading is off in
// a new module, each flip is one step, and a patch brings it back.
void checkChannelsMenu() {
    PolyQuanta* m = addedModule();
    PolyQuantaPanelChoices choices;
    rack::ui::Menu* menu = new rack::ui::Menu;
    appendModuleMenu(menu, m, choices, std::function<void()>());
    hi::ui::menu::StayOpenItem* channels = itemInSection(menu, "Output", "Channels");
    rack::ui::Menu* sub = channels ? channels->createChildMenu() : nullptr;
    std::vector<std::string> offered = {"Auto (match inputs)", "Channel spreading", "Channel switch fade time"};
    for (int n = 1; n <= PolyQuanta::kChannels; ++n) offered.push_back(std::to_string(n));
    std::sort(offered.begin(), offered.end());
    check(sub && sortedTextsOf(sub) == offered, "Channels offers Auto, 1 to 8, Channel spreading and the fade time, and no 9");
    if (sub) {
        check(channels->getRightText() == "Auto", "a new module's Channels shows Auto");
        for (int n = 1; n <= PolyQuanta::kChannels; ++n) {
            hi::ui::menu::StayOpenItem* count = itemNamed(sub, std::to_string(n));
            if (!count) continue;
            checkOneStep(m, "Channels " + std::to_string(n), [count]{ click(count); }, "picking " + std::to_string(n) + " channels");
            check(m->settings.output.forcedChannels == n && count->isChecked() && channels->getRightText() == std::to_string(n),
                  "picking " + std::to_string(n) + " channels sets it, ticks it, and Channels shows it");
        }
        hi::ui::menu::StayOpenItem* autoCount = itemNamed(sub, "Auto (match inputs)");
        if (autoCount) checkOneStep(m, "Channels Auto (match inputs)", [autoCount]{ click(autoCount); }, "picking Auto");
        check(autoCount && m->settings.output.forcedChannels == 0 && autoCount->isChecked(), "picking Auto plays Auto's count again");

        hi::ui::menu::StayOpenItem* spreading = itemNamed(sub, "Channel spreading");
        check(spreading && !m->settings.output.spreading && !spreading->isChecked(), "a new module's channel spreading is off");
        if (spreading) {
            checkOneStep(m, "Channels Channel spreading", [spreading]{ click(spreading); }, "turning channel spreading on");
            check(m->settings.output.spreading && spreading->isChecked(), "Channel spreading turns on and ticks");
            json_t* patch = m->dataToJson();
            PolyQuanta* loaded = new PolyQuanta();
            loaded->dataFromJson(patch);
            check(loaded->settings.output.spreading, "a patch saved with channel spreading on loads it on");
            delete loaded;
            json_decref(patch);
            checkOneStep(m, "Channels Channel spreading", [spreading]{ click(spreading); }, "turning channel spreading off");
            check(!m->settings.output.spreading && !spreading->isChecked(), "Channel spreading turns off again");
        }
    }
    delete sub; delete menu;
    removeModule(m);
}

// Each channel's input, through process() with jacks patched, every channel at 0% strength so it plays its input as
// it is (Eight channels in docs/design.md): its own IN, a poly cable's first voice, in place of POLY IN's voice;
// otherwise POLY IN's voice, or a mono POLY IN on every channel; otherwise, with channel spreading on, the nearest
// plugged IN above; otherwise 0 V. Auto plays up to the highest channel with something to play, at most 8. POLY OUT
// and OUT n carry each playing channel, and OUT n 0 V past the count.
void checkChannelInputs() {
    typedef PolyQuanta P;
    // A module with POLY IN's `poly` voices, at 0.1 V a voice from 0.1 V, and the fade off
    auto module = [](int poly) {
        H* h = new H(poly);
        h->noSlew();
        h->m->settings.output.fadeSec = 0.f;
        for (int c = 0; c < P::kChannels; ++c) h->m->settings.channels[c].quantizeStrength = 0.f;
        for (int v = 0; v < poly; ++v) h->m->inputs[P::POLY_INPUT].setVoltage(0.1f * (float)(v + 1), v);
        return h;
    };
    // After a few samples, whether POLY OUT plays `want`'s channels and each carries its value, as its own OUT does,
    // and the OUT jacks past them 0 V
    auto plays = [](H& h, const std::vector<float>& want, const std::string& what) {
        for (int i = 0; i < 4; ++i) h.step();
        bool same = h.polyOutChannels() == (int)want.size();
        for (int c = 0; c < P::kChannels; ++c) {
            const float expected = c < (int)want.size() ? want[(size_t)c] : 0.f;
            same = same && std::fabs(h.outJack(c) - expected) < 1e-6f;
            if (c < (int)want.size()) same = same && std::fabs(h.polyOut(c) - expected) < 1e-6f;
        }
        std::string shown;
        for (int c = 0; c < h.polyOutChannels(); ++c) shown += rack::string::f(" %g", h.polyOut(c));
        check(same, what + ": POLY OUT plays" + shown);
    };
    {
        H* h = module(4);
        plays(*h, {0.1f, 0.2f, 0.3f, 0.4f}, "a 4-voice POLY IN plays its 4 voices");
        h->plugIn(0); h->playIn(0, 1.5f);
        h->plugIn(2); h->playIn(2, 3.5f);
        plays(*h, {1.5f, 0.2f, 3.5f, 0.4f}, "IN 1 and IN 3 over a 4-voice POLY IN play in place of its voices 1 and 3");
        h->plugIn(2, 0);
        plays(*h, {1.5f, 0.2f, 0.3f, 0.4f}, "IN 3 pulled, channel 3 plays POLY IN's voice 3 again");
        h->plugIn(2, 3); h->playIn(2, 3.5f, 0); h->playIn(2, 7.f, 1); h->playIn(2, 8.f, 2);
        plays(*h, {1.5f, 0.2f, 3.5f, 0.4f}, "a 3-voice cable in IN 3 plays its first voice");
        h->plugIn(5); h->playIn(5, 6.5f);
        plays(*h, {1.5f, 0.2f, 3.5f, 0.4f, 0.f, 6.5f}, "IN 6 over a 4-voice POLY IN plays 6 channels, channel 5 at 0 V");
        delete h;
    }
    {
        H* h = module(1);
        plays(*h, {0.1f}, "a mono POLY IN plays 1 channel");
        h->plugIn(2); h->playIn(2, 3.5f);
        plays(*h, {0.1f, 0.1f, 3.5f}, "a mono POLY IN with IN 3 plays 3 channels, the mono cable on channels 1 and 2");
        delete h;
    }
    {
        H* h = module(16);
        plays(*h, {0.1f, 0.2f, 0.3f, 0.4f, 0.5f, 0.6f, 0.7f, 0.8f}, "a 16-voice POLY IN plays its first 8 voices");
        for (int n = 1; n <= P::kChannels; ++n) {
            h->m->settings.output.forcedChannels = n;
            std::vector<float> first;
            for (int c = 0; c < n; ++c) first.push_back(0.1f * (float)(c + 1));
            plays(*h, first, "a forced count of " + std::to_string(n) + " over a 16-voice POLY IN");
        }
        delete h;
    }
    {
        H* h = module(0);
        plays(*h, {0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f}, "nothing plugged plays 8 channels");
        h->plugIn(0); h->playIn(0, 1.5f);
        plays(*h, {1.5f}, "IN 1 alone, spreading off, plays 1 channel");
        h->m->settings.output.spreading = true;
        plays(*h, {1.5f, 1.5f, 1.5f, 1.5f, 1.5f, 1.5f, 1.5f, 1.5f}, "IN 1 alone, spreading on, plays it on 8 channels");
        h->plugIn(4); h->playIn(4, 5.5f);
        plays(*h, {1.5f, 1.5f, 1.5f, 1.5f, 5.5f, 5.5f, 5.5f, 5.5f}, "IN 1 and IN 5, spreading on, play on channels 1-4 and 5-8");
        h->m->settings.output.spreading = false;
        plays(*h, {1.5f, 0.f, 0.f, 0.f, 5.5f}, "IN 1 and IN 5, spreading off, play 5 channels, 2-4 at 0 V");
        delete h;
    }
    {
        H* h = module(3);
        h->m->settings.output.spreading = true;
        h->plugIn(3); h->playIn(3, 4.5f);
        plays(*h, {0.1f, 0.2f, 0.3f, 4.5f, 4.5f, 4.5f, 4.5f, 4.5f}, "a 3-voice POLY IN with IN 4, spreading on, spreads IN 4 past it");
        h->plugIn(3, 0); h->plugIn(0); h->playIn(0, 1.5f);
        plays(*h, {1.5f, 0.2f, 0.3f, 1.5f, 1.5f, 1.5f, 1.5f, 1.5f}, "IN 1 over a 3-voice POLY IN, spreading on, spreads IN 1 past POLY IN's voices");
        delete h;
    }
}

// A change of count fades only POLY OUT (Eight channels in docs/design.md): channel 1 gliding with its vibrato on, at 20
// ms an octave, while IN 3 is plugged and a 5 ms fade switches from 2 channels to 3, plays on OUT 1 exactly as in a
// module whose count stays, while POLY OUT dips, and channel 3 starts on its own note at the switch, with no glide.
void checkJacksDuringFade() {
    typedef PolyQuanta P;
    auto module = []() {
        H* h = new H(2);
        h->m->settings.output.fadeSec = 0.005f;
        for (int c = 0; c < P::kChannels; ++c) {
            h->m->settings.channels[c].quantizeStrength = 0.f;
            h->m->settings.channels[c].constantTime = false;
            h->m->params[P::SL_PARAM[c]].setValue(0.46f);           // 20 ms an octave
        }
        hi::dsp::VibratoSettings& v = h->m->settings.channels[0].vibrato;
        v.on = true; v.rateHz = 5.f; v.depthCents = 50.f;
        h->m->inputs[P::POLY_INPUT].setVoltage(0.f, 0);
        h->m->inputs[P::POLY_INPUT].setVoltage(0.5f, 1);
        for (int i = 0; i < 2000; ++i) h->step();                  // past any fade a new module starts with
        h->m->inputs[P::POLY_INPUT].setVoltage(1.f, 0);              // channel 1 glides an octave up
        return h;
    };
    H* fading = module();
    H* steady = module();
    fading->plugIn(2); fading->playIn(2, 0.75f);
    bool sameOut1 = true, dipped = false, silentBefore = true;
    int switchedAt = -1;
    float firstOut3 = 0.f;
    for (int i = 0; i < 1200; ++i) {
        const bool switched = fading->polyOutChannels() == 3;      // the count the last sample left POLY OUT at
        fading->step(); steady->step();
        sameOut1 = sameOut1 && fading->outJack(0) == steady->outJack(0);
        dipped = dipped || std::fabs(fading->polyOut(0)) < std::fabs(fading->outJack(0)) - 0.05f;
        if (!switched) silentBefore = silentBefore && fading->outJack(2) == 0.f;
        else if (switchedAt < 0) { switchedAt = i; firstOut3 = fading->outJack(2); }
    }
    check(sameOut1, "during a faded change of count, OUT 1 carries channel 1's glide and vibrato as with no change");
    check(dipped, "during a faded change of count, POLY OUT's channel 1 dips below OUT 1");
    check(switchedAt > 0 && silentBefore, "OUT 3 stays at 0 V until the fade-out ends and channel 3 plays");
    check(std::fabs(firstOut3 - 0.75f) < 1e-6f,
          "channel 3 starts on its own note at the switch, not gliding from where it last was: " + std::to_string(firstOut3));
    delete fading; delete steady;
}

// A channel leaving the count stops at once, while one joining waits for POLY OUT's fade-out (Eight channels): with
// Auto playing IN 1-5 and a fade time set, pulling IN 5 drops OUT 5 to 0 V on the next sample, rather than playing
// STEP 5's note from the 0 V left in its place, while POLY OUT still fades channel 5 out.
void checkOutDropsDuringFade() {
    typedef PolyQuanta P;
    H h(0);
    h.m->settings.output.fadeSec = 0.1f;
    h.m->params[P::OFF_PARAM[4]].setValue(7.f / 12.f);             // STEP 5 at +7
    for (int c = 0; c < 5; ++c) { h.plugIn(c); h.playIn(c, 1.f); }
    for (int i = 0; i < 20000; ++i) h.step();                      // past the fades the plugging starts
    check(h.polyOutChannels() == 5 && std::fabs(h.outJack(4) - (1.f + 7.f / 12.f)) < 1e-4f,
          "with IN 1-5 plugged, Auto plays 5 channels and OUT 5 plays C5 seven steps up: " + std::to_string(h.outJack(4)));
    h.plugIn(4, 0);
    h.step();
    check(h.outJack(4) == 0.f, "on the sample after IN 5 is pulled, OUT 5 reads 0 V, not " + std::to_string(h.outJack(4)));
    check(h.polyOutChannels() == 5 && std::fabs(h.polyOut(4) - 7.f / 12.f) < 1e-4f,
          "on the sample after IN 5 is pulled, POLY OUT still carries channel 5, whose fade-out starts: " + std::to_string(h.polyOut(4)));
    for (int i = 0; i < 100; ++i) h.step();
    check(h.outJack(4) == 0.f && h.polyOutChannels() == 5 && h.polyOut(4) > 0.f && h.polyOut(4) < 7.f / 12.f - 1e-3f,
          "100 samples on, OUT 5 stays at 0 V while POLY OUT fades channel 5 out: " + std::to_string(h.polyOut(4)));
    for (int i = 0; i < 10000; ++i) h.step();
    check(h.polyOutChannels() == 4 && h.outJack(4) == 0.f, "once the fade-out ends, POLY OUT carries 4 channels and OUT 5 stays at 0 V");
}

// Rack's bypass passes POLY IN to POLY OUT and each IN to its own OUT (Eight channels in docs/design.md).
void checkBypass() {
    typedef PolyQuanta P;
    H h(3);
    for (int v = 0; v < 3; ++v) h.m->inputs[P::POLY_INPUT].setVoltage(0.1f * (float)(v + 1), v);
    for (int c = 0; c < P::kChannels; ++c) { h.plugIn(c); h.playIn(c, 1.f + (float)c); }
    h.m->processBypass(h.args);
    check(h.polyOutChannels() == 3 && h.polyOut(0) == 0.1f && h.polyOut(1) == 0.2f && h.polyOut(2) == 0.3f,
          "a bypassed module passes POLY IN to POLY OUT");
    for (int c = 0; c < P::kChannels; ++c)
        check(h.outJack(c) == 1.f + (float)c, "a bypassed module passes IN " + std::to_string(c + 1) + " to OUT " + std::to_string(c + 1));
}

// Each channel's knobs take its name, its default included, as Rack's MIDI-Map shows a mapped knob by its
// ParamQuantity::name (Channel names): STEP 1 is "CHANNEL 01 step", OCTAVE 3 "CHANNEL 03 octave shift", and so for
// every knob of a channel's block, each its channel's name followed by the words it had, OCTAVE's "period shift" in a
// tuning whose period isn't an octave, as its tooltip reads (Period shift). They follow a rename through the name box,
// Undo and Redo, a patch's load, a tuning change and its Undo, and Initialize, and each knob's label, which its tooltip
// shows, reads its name. The Rise and Fall shapes, which are no channel's, keep theirs.
void checkKnobNames() {
    typedef PolyQuanta P;
    struct Knob { int id; int channel; std::string word; };
    std::vector<Knob> knobs;
    for (int c = 0; c < P::kChannels; ++c) {
        knobs.push_back({P::OFF_PARAM[c], c, "step"});
        knobs.push_back({P::SL_PARAM[c], c, "slew (rise & fall)"});
    }
    const std::vector<std::pair<int, std::string>> blockWords = {
        {P::CH_OCTAVE_PARAM, "octave shift"}, {P::CH_STRENGTH_PARAM, "quantize strength"}, {P::CH_DETUNE_PARAM, "detune"},
        {P::VIB_RATE_PARAM, "vibrato rate"}, {P::VIB_DEPTH_PARAM, "vibrato depth"}, {P::VIB_DELAY_PARAM, "vibrato delay"},
        {P::CH_RISE_SHAPE_PARAM, "slew rise curve"}, {P::CH_FALL_TIME_PARAM, "slew fall time"}, {P::CH_FALL_SHAPE_PARAM, "slew fall curve"},
        {P::VIB_OFFSET_PARAM, "vibrato offset"}, {P::VIB_SWELL_PARAM, "vibrato swell"}, {P::VIB_WAVE_PARAM, "vibrato wave"},
        {P::VIB_WIDTH_PARAM, "vibrato width"}, {P::VIB_DRIFT_PARAM, "vibrato drift"}};
    for (const auto& w : blockWords)
        for (int c = 0; c < P::kChannels; ++c) knobs.push_back({w.first + c, c, w.second});
    check((int)knobs.size() + 2 == P::PARAMS_LEN, "every param but the Rise and Fall shapes is a channel's knob");
    PolyQuanta* m = addedModule();
    // That every channel knob's name, and its label, reads its channel's name in `want`, or its default, each OCTAVE
    // knob's followed by `shift`, and the shapes keep theirs.
    auto checkNames = [m, &knobs](const std::map<int, std::string>& want, const std::string& when, const std::string& shift = "octave shift") {
        int wrong = 0;
        std::string first;
        for (const Knob& k : knobs) {
            const auto named = want.find(k.channel);
            const bool octave = k.id >= P::CH_OCTAVE_PARAM && k.id < P::CH_OCTAVE_PARAM + P::kChannels;
            const std::string expected = (named != want.end() ? named->second : rack::string::f("CHANNEL %02d", k.channel + 1)) + " " + (octave ? shift : k.word);
            rack::engine::ParamQuantity* q = m->paramQuantities[(size_t)k.id];
            const std::string label = q->getLabel();
            if (q->name != expected || label != expected) {
                if (!wrong++) first = "param " + std::to_string(k.id) + " is named \"" + q->name + "\" and labelled \"" + label + "\", not \"" + expected + "\"";
            }
        }
        check(wrong == 0, when + ", " + std::to_string(wrong) + " channel knobs' names or labels read wrong: " + first);
        check(m->paramQuantities[P::RISE_SHAPE_PARAM]->name == "Rise shape" && m->paramQuantities[P::FALL_SHAPE_PARAM]->name == "Fall shape",
              when + ", the Rise and Fall shapes keep their names");
    };
    checkNames({}, "in a new module");

    const hi::ui::layout::Table t = polyQuantaLayout();
    const hi::ui::layout::Item* item = nameBoxItem(t, 0);
    if (!item) { check(false, "channel 1 has a name box"); removeModule(m); return; }
    PolyQuantaWidget::NameBox box(*item, m);
    selectBox(&box);
    box.selectAll();
    box.insertText("BASS");
    checkNames({{0, "BASS"}}, "while channel 1 is typed as BASS");
    leaveBox();
    checkNames({{0, "BASS"}}, "once channel 1 is renamed BASS");
    APP->history->undo();
    checkNames({}, "after Undo of the rename");
    APP->history->redo();
    checkNames({{0, "BASS"}}, "after Redo of the rename");

    PolyQuanta* saved = new PolyQuanta();
    saved->names.names[2] = "LEAD";
    json_t* patch = saved->dataToJson();
    m->dataFromJson(patch);
    checkNames({{2, "LEAD"}}, "after a load naming channel 3 LEAD");
    json_decref(patch);
    delete saved;

    check(pickBohlenPierce(m), "Bohlen-Pierce plays from the Tuning menu");
    checkNames({{2, "LEAD"}}, "in Bohlen-Pierce", "period shift");
    APP->history->undo();
    checkNames({{2, "LEAD"}}, "after Undo of Bohlen-Pierce");

    APP->engine->resetModule(m);
    checkNames({}, "after Initialize");
    removeModule(m);
}

} // namespace

int main() {
    // ParamQuantity's setValue goes through the engine, deleting a menu through the event state, and undo through
    // Rack's history, which loads a module's JSON only for a model of a plugin Rack has
    initRackContext();
    APP->event = new rack::widget::EventState;
    rack::plugin::Plugin* plugin = new rack::plugin::Plugin;
    plugin->slug = "FUNmodules";
    plugin->version = "harness";
    init(plugin);
    rack::plugin::plugins.push_back(plugin);
    checkNonOctaveToEdo();
    checkUnequalTuningsCarryTheScale();
    checkScalePresetsFollowTheTuning();
    checkSaveAndLoad();
    checkMissingKeysLoadDefaults();
    checkInitialize();
    checkTuningMenu();
    checkNoteRows();
    checkStickinessMenu();
    checkImport();
    checkOffsetSteps();
    checkOffsetAcrossTuningChange();
    checkLoadKeepsOffsetVolts();
    checkShiftedNeighbour();
    checkPeriodShift();
    checkApplyTo();
    checkChannelItems();
    checkSlewOptionItems();
    checkSlewSectionApplyTo();
    checkDetune();
    checkQuantizeStrength();
    checkQuantizationMenus();
    checkVibratoMenu();
    checkVibratoThroughProcess();
    checkStrumHoldsTheNote();
    checkVibratoRestarts();
    checkVibratoPerChannel();
    checkVibratoAtHalfAndTurnedToZero();
    checkDetuneAndVibrato();
    checkRacksRandomize();
    checkCopyChannel();
    checkCopyPlaysTheSame();
    checkSliderOwnsItsQuantity();
    checkKnobDisplays();
    checkSwitchChoices();
    checkNewKnobDefaults();
    checkKnobTyping();
    checkKnobFields();
    checkUndoCheckItem();
    checkUndoSliderDrag();
    checkUndoApplyTo();
    checkUndoCopyChannel();
    checkUndoImport();
    checkUndoTuningChange();
    checkUndoStepNames();
    checkSubmenusFollowUndo();
    checkGoneModuleMenus();
    checkShiftWordsFollowUndo();
    checkPanelLayout();
    checkLabelWidths();
    checkPanelControls();
    checkNameBoxes();
    checkJackLabels();
    checkJackNames();
    checkKnobNames();
    checkBackgroundSizes();
    checkStripBoxWidths();
    checkStripBoxes();
    checkStripMenusFollowUndo();
    checkMenuBoxClicks();
    checkKnobRings();
    checkNameBoxEdits();
    checkNameBoxRename();
    checkNameBoxMenu();
    checkPanelMenu();
    checkModuleMenu();
    checkChannelsMenu();
    checkChannelInputs();
    checkJacksDuringFade();
    checkOutDropsDuringFade();
    checkBypass();
    if (failures) { std::fprintf(stderr, "Module checks FAILED: %d check(s)\n", failures); return 1; }
    std::printf("Module checks passed.\n");
    return 0;
}
