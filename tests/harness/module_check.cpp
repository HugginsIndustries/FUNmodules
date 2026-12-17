// Checks the real module where the core tests can't reach it: tuning switches through changeTuning and changeToUnequal,
// importing Scala files through importScala, the Quantization section's menus driven through their own items, each
// knob's Apply to and each TIME knob's slew options, each changing exactly its channels, the display's menu, its Copy
// settings to copying a channel's settings, colors and knobs, with a copy playing the same through process(), each name
// box's rename as one undo step, and the jacks' names following the channels' names, the Scale menu's presets in each
// kind of tuning and its MOS scales, the STEP knobs' steps in each tuning and across a tuning change, Rack's Randomize,
// the detune, the OCTAVE knob's shift and each channel's rise and fall through process(), the module menu's sections,
// every knob's range, default, label, number and unit and how it reads typed text, the switches' choices, the vibrato
// through process() with strum holding its note and each of its restarts, MOD 1-8 and MOD ALL through process() with
// the knobs' rings following their CV and lit in their channel's color and CV color, each channel's two color picks and
// the global display colors, the colors they resolve into and the displays lit in them, the side margins of
// PolyQuanta's panel and the module template's, CHANGE 1-8 and CHANGES through process(), the patches of
// patch_saves.hpp saved by dataToJson and loaded by dataFromJson into a new module and into one already set up, with
// every key in patch_keys.hpp by name and value, a patch lacking keys loading their defaults, Initialize returning the
// module to a new one's, each menu change as one step in Rack's undo history, named after its item, which Undo and Redo
// load, with the Root and Scale submenus following the tuning an undo puts back, a menu's items doing nothing once the
// engine no longer has their module, each module's panel theme and mode picked from its Theme menu and the
// plugin's default kept through its Rack settings callbacks, and Blank: its menu, its patch, its Initialize, and its resize in Rack's own
// rack, as one undo step, with its screws and handles following its width.
// `make -C tests/harness module-check` builds and runs it, and it prints "Module checks passed." or each failed check.
#include "harness_common.hpp"
#include <algorithm>
#include <cctype>
#include <cstring>
#include <fstream>
#include <iterator>
#include <new>
#include <map>
#include <set>
#include <type_traits>
#include "../../src/core/ScalaParser.hpp"
#include "../../src/core/ScaleDefs.hpp"
#include "../../src/core/ScaleMask.hpp"
#include "../../src/core/ThemeLibrary.hpp"
#include "../../src/core/ui/RackFiles.hpp"
#include "../../src/core/ui/SystemDialogs.hpp"
#include "../../src/core/ui/UserThemes.hpp"
#include "../../src/core/TuningPresets.hpp"
#include "patch_keys.hpp"
#include "patch_saves.hpp"
// The module template, which new modules start from, for its panel's side margins
#include "../../template/TemplateModule.cpp"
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

using hi::ui::ThemeMode;
using hi::ui::ScrewCorner;
using hi::ui::kScrewCornerCount;

// Rainbow's arch's bands, Red outermost to Violet innermost, and each band's display color, the display color of its
// name (Rainbow theme in docs/design.md)
const hi::ui::PanelColor kRainbowBands[hi::ui::kArchBands] = {
    hi::ui::PanelColor::Red, hi::ui::PanelColor::Orange, hi::ui::PanelColor::Yellow, hi::ui::PanelColor::Green,
    hi::ui::PanelColor::Blue, hi::ui::PanelColor::Indigo, hi::ui::PanelColor::Violet};
const hi::ui::LitColor kRainbowLit[hi::ui::kArchBands] = {
    hi::ui::LitColor::Red, hi::ui::LitColor::Orange, hi::ui::LitColor::Yellow, hi::ui::LitColor::Green,
    hi::ui::LitColor::Blue, hi::ui::LitColor::Indigo, hi::ui::LitColor::Violet};

// A theme's name, such as "Orange Dark", for a check's message
std::string themeName(const hi::ui::Theme& t) { return hi::ui::themeName(t.id) + " " + hi::ui::themeModeName(t.mode); }

// The names of the themes res/themes/index.json lists, in its order, each as its theme file names it, or its id for one
// not read
std::vector<std::string> indexThemeNames() {
    std::vector<std::string> names;
    json_t* index = json_load_file((std::string(PQ_REPO) + "/res/themes/index.json").c_str(), 0, nullptr);
    const json_t* ids = json_object_get(index, "themes");
    for (size_t i = 0; i < json_array_size(ids); ++i) {
        const char* id = json_string_value(json_array_get(ids, i));
        const hi::ui::ThemeFile* theme = id ? hi::ui::findTheme(id) : nullptr;
        names.push_back(theme ? theme->name : id ? id : "");
    }
    if (index) json_decref(index);
    return names;
}

// The eighteen themes a panel shows, each of the plugin's themes in Light and in Dark
std::vector<hi::ui::Theme> shownThemes() {
    std::vector<hi::ui::Theme> out;
    for (const hi::ui::ThemeFile& t : hi::ui::shippedThemes())
        for (ThemeMode mode : {ThemeMode::Light, ThemeMode::Dark}) out.push_back(hi::ui::Theme(t.id, mode));
    return out;
}

// A channel block's knobs, by name (hi::dsp::ChannelKnob)
typedef hi::dsp::ChannelKnob K;
// Knob k of channel c's block, both counted from 0
int knobId(int c, int k) { return PolyQuanta::blockParam(c, k); }

// Switching a non-octave tuning to an EDO, as an EDO row does, carries the root and the scale from the
// non-octave tuning's notes as they sit on the reference, not from the EDO setting left from before, and publishes
// the table that plays it.
void checkNonOctaveToEdo() {
    PolyQuanta* m = new PolyQuanta();
    setTuning(*m, [](hi::dsp::TuningSettings& t) {
        t.tuningMode = hi::dsp::kTuningNonOctave; t.nonOctaveSteps = 9; t.nonOctavePeriodOct = std::log2(1.5f);
        t.edo = 31;                                // the EDO the module last had
        t.rootNote = 2; t.mask = maskFrom(9, {0, 2, 3, 4, 5, 7, 8});
    });
    const std::vector<uint8_t> mask = m->tuning.settings().mask;
    // Each tuning as it plays, placed on the module's reference, A4 = 440 Hz
    const hi::music::mask::TuningShape nonOctave = hi::music::mask::shapeOf(hi::dsp::tableForSettings(m->tuning.settings()), false);
    const hi::music::mask::TuningShape edo31 = hi::music::mask::shapeOf(hi::dsp::tableForSettings(hi::dsp::kTuningEdo, 31, 9, 0.f, {}, 0, {}), false);
    m->tuning.changeTuning(hi::dsp::kTuningEdo, m->tuning.settings().edo, 1.f);
    const hi::music::mask::Retuned fromNonOctave = hi::music::mask::retuned(mask, 2, nonOctave, edo31);
    // The mask read as 31-EDO's, the stale EDO's, its rows past the 9 steps off
    std::vector<uint8_t> staleMask = mask;
    staleMask.resize(31, 0);
    const hi::music::mask::Retuned fromStaleEdo = hi::music::mask::retuned(staleMask, 2, edo31, edo31);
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
    check(sameTable(m->tuning.latest(), hi::dsp::tableForSettings(hi::dsp::kTuningUnequal, 12, 13, 1.f, pythagorean, 2, major)),
          "the published table plays Pythagorean major on D");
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
    check(!m->tuning.mos(), "no MOS shows in an unequal tuning, though Major is one in 12-EDO");
    // From 8-EDO with every note, named 8-EDO Chromatic, to Otonal 8–16 with the same 8 notes: no name
    m->tuning.changeTuning(hi::dsp::kTuningEdo, 8, 1.f);
    m->tuning.setScaleMask(hi::music::mask::full(8));
    check(m->tuning.playingPreset() == &hi::music::scalesEDO(8)[0], "8-EDO with every note is named 8-EDO Chromatic");
    m->tuning.changeToUnequal(builtIn("Otonal 8–16"));
    check(m->tuning.presetScales().scales == nullptr && m->tuning.playingPreset() == nullptr, "Otonal 8–16 lists no presets and names none");
    delete m;
}

// Each STEP knob, a period of the tuning either way, plays and reads the whole step of the playing tuning nearest it, in
// every kind of tuning (Offsets in steps): typing 3 sets 3 of the tuning's steps per period, the knob between steps 3
// and 4 reads 3 and an input on the tuning's step 0 plays the note 3 steps up, and its ends read and play a whole
// period's steps either way, 12 in 12-EDO and 13 in Bohlen-Pierce. In Pythagorean and Otonal 8–16, unequal tunings, a
// step is one of their notes.
void checkOffsetSteps() {
    struct Case { const char* name; void (*set)(PolyQuanta&); int steps; };
    const Case cases[] = {
        {"12-EDO", [](PolyQuanta& m) { m.tuning.changeTuning(hi::dsp::kTuningEdo, 12, 1.f); }, 12},
        {"19-EDO", [](PolyQuanta& m) { m.tuning.changeTuning(hi::dsp::kTuningEdo, 19, 1.f); }, 19},
        {"Carlos Alpha", [](PolyQuanta& m) {
            const hi::music::NonOctavePreset& p = nonOctavePreset("Carlos Alpha");
            m.tuning.changeTuning(hi::dsp::kTuningNonOctave, p.steps, p.periodOct); }, 9},
        {"Bohlen-Pierce", [](PolyQuanta& m) {
            const hi::music::NonOctavePreset& p = nonOctavePreset("Bohlen-Pierce");
            m.tuning.changeTuning(hi::dsp::kTuningNonOctave, p.steps, p.periodOct); }, 13},
        {"Pythagorean", [](PolyQuanta& m) { m.tuning.changeToUnequal(builtIn("Pythagorean")); }, 12},
        {"Otonal 8–16", [](PolyQuanta& m) { m.tuning.changeToUnequal(builtIn("Otonal 8–16")); }, 8},
    };
    for (const Case& c : cases) {
        H h(1);
        c.set(*h.m);
        h.knob(0, K::Strength, 0.f);
        auto* q = dynamic_cast<hi::ui::StepOffsetQuantity*>(h.m->paramQuantities[(size_t)knobId(0, K::Step)]);
        if (!q) { check(false, std::string(c.name) + ": the STEP knob counts steps"); continue; }
        const hi::dsp::TuningTable& table = h.m->tuning.latest();
        const int n = table.size();
        auto note = [&table](int number) { return hi::dsp::noteVolts(hi::dsp::noteOfNumber(number, table), table); };
        auto plays = [&h](float in) {
            h.m->inputs[PolyQuanta::POLY_INPUT].setVoltage(in, 0);
            for (int i = 0; i < 4; ++i) h.step();
            return h.m->outputs[PolyQuanta::POLY_OUTPUT].getVoltage(0);
        };
        const std::string where = std::string(c.name) + ": ";
        check(n == c.steps, where + "a period holds " + std::to_string(c.steps) + " steps, not " + std::to_string(n));
        q->setDisplayValueString("3");
        check(std::fabs(h.knob(0, K::Step) - 3.f / (float)n) < 1e-6f, where + "typing 3 sets 3 of the tuning's steps per period");
        h.knob(0, K::Step, 3.3f / (float)n);
        check(q->getDisplayValueString() == "3" && q->getUnit() == " st", where + "the knob between steps 3 and 4 reads the step it plays, 3 st");
        check(std::fabs(plays(note(0)) - note(3)) < 1e-5f, where + "step 0 plays the note 3 steps up");
        for (int end : {1, -1}) {
            h.knob(0, K::Step, (float)end);
            const std::string steps = std::to_string(end * c.steps);
            check(q->getDisplayValueString() == steps && std::fabs(plays(note(0)) - note(end * n)) < 1e-5f,
                  where + "the knob at its " + (end > 0 ? "top" : "bottom") + " reads " + q->getDisplayValueString() + " and plays " + steps +
                      " steps, a period " + (end > 0 ? "up" : "down"));
        }
    }
}

// A STEP knob stays where it is across a tuning change, a share of the period, and plays the new tuning's step nearest
// it, counting an unequal tuning's notes (Offsets in steps): 7 steps of 12-EDO, 7/12 of a period, read 11 steps in
// 19-EDO, whose period is the octave too, and play within half a step of 700 cents above an input on its step 0; read 8
// in Bohlen-Pierce, 7/12 of its 13 steps, and play within half a step of 7/12 of its tritave; read 5 in Otonal 8–16, 7/12
// of its 8 notes, where they play the note 5 notes up; and read 7 again back in 12-EDO.
void checkOffsetAcrossTuningChange() {
    H h(1);
    h.knob(0, K::Strength, 0.f);
    rack::engine::ParamQuantity* q = h.m->paramQuantities[(size_t)knobId(0, K::Step)];
    q->setDisplayValueString("7");
    const float sevenSteps = h.knob(0, K::Step);
    check(sevenSteps == 7.f / 12.f, "typing 7 in 12-EDO sets 7/12 of a period");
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
        const hi::dsp::TuningTable& table = h.m->tuning.latest();
        const float step0 = hi::dsp::noteVolts(hi::dsp::noteOfNumber(0, table), table);
        h.m->inputs[PolyQuanta::POLY_INPUT].setVoltage(step0, 0);
        for (int i = 0; i < 4; ++i) h.step();
        const int reads = std::atoi(st.reads);
        const float out = h.m->outputs[PolyQuanta::POLY_OUTPUT].getVoltage(0);
        const std::string where = std::string("7 steps of 12-EDO, then ") + st.name + ": ";
        check(h.knob(0, K::Step) == sevenSteps, where + "the knob stays at 7/12 of a period");
        check(q->getDisplayValueString() == st.reads, where + "the knob reads " + st.reads + " steps, not " + q->getDisplayValueString());
        check(std::fabs(out - hi::dsp::noteVolts(hi::dsp::noteOfNumber(reads, table), table)) < 1e-5f,
              where + "step 0 plays the note " + st.reads + " notes up");
        if (st.equal) {
            const float halfStep = 0.5f / hi::dsp::stepsPerOctave(table);
            check(std::fabs(out - step0 - 7.f / 12.f * table.periodOct) <= halfStep, where + "it plays within half a step of 7/12 of the period");
        }
    }
}

// A patch's load keeps every knob as saved: a 12-EDO patch with STEP at 7 steps, 7/12 of a period, loaded into a module
// playing Bohlen-Pierce holds 7/12 exactly.
void checkLoadKeepsOffsets() {
    const hi::music::NonOctavePreset& bp = nonOctavePreset("Bohlen-Pierce");
    const float sevenSteps = 7.f / 12.f;
    const size_t step = (size_t)knobId(0, K::Step);
    // Modules of the model, as Rack loads a patch's, whose JSON names its plugin and model
    PolyQuanta* saved = dynamic_cast<PolyQuanta*>(modelPolyQuanta->createModule());
    saved->params[step].setValue(sevenSteps);
    json_t* patch = saved->toJson();
    PolyQuanta* loaded = dynamic_cast<PolyQuanta*>(modelPolyQuanta->createModule());
    loaded->tuning.changeTuning(hi::dsp::kTuningNonOctave, bp.steps, bp.periodOct);
    loaded->fromJson(patch);
    check(loaded->params[step].getValue() == sevenSteps && loaded->tuning.periodOct() == 1.f,
          "a 12-EDO patch loaded into a module playing Bohlen-Pierce keeps its STEP knob as saved");
    json_decref(patch);
    delete saved; delete loaded;
}

// Channel 0's output after a few calls of 12-EDO C major, every TIME knob at 0, in signal chain `pos`, round mode `round`
// and 0 cents of stickiness, with `in` at the input and `set` setting the rest.
float playsInCMajor(int pos, int round, float in, const std::function<void(H&)>& set) {
    H h(1);
    h.cfgEDO(12, 0, maskFrom(12, {0, 2, 4, 5, 7, 9, 11}));
    h.noSlew(); h.mode(pos, round, 0.f);
    set(h);
    h.m->inputs[PolyQuanta::POLY_INPUT].setVoltage(in, 0);
    for (int i = 0; i < 4; ++i) h.step();
    return h.m->outputs[PolyQuanta::POLY_OUTPUT].getVoltage(0);
}

const int kPost = (int)hi::dsp::QuantizerSettings::Post, kPre = (int)hi::dsp::QuantizerSettings::Pre;
std::string chainName(int pos) { return pos == kPost ? "Slew -> Quantize: " : "Quantize -> Slew: "; }

// A channel's OCTAVE knob moves its input before the quantizer (Period shift), so Up plays the neighbour above the
// shifted input in both signal chains (Up and Down): with OCTAVE at +2, C4+30 cents plays D6, 2600 cents.
void checkShiftedNeighbour() {
    const float c4Up30 = 30.f / 1200.f, d6 = 26.f / 12.f;
    for (int pos : {kPost, kPre}) {
        check(std::fabs(playsInCMajor(pos, 2, c4Up30, [](H& h) { h.knob(0, K::Octave, 2.f); }) - d6) < 1e-6f,
              chainName(pos) + "Up with OCTAVE at +2: C4+30 cents plays D6");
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
// The texts of a menu's stay-open items and its separators, in order, each separator as "—".
std::vector<std::string> layoutOf(rack::ui::Menu* menu) {
    std::vector<std::string> out;
    for (rack::widget::Widget* w : menu->children) {
        if (dynamic_cast<rack::ui::MenuSeparator*>(w)) out.push_back("—");
        else if (auto* item = dynamic_cast<hi::ui::menu::StayOpenItem*>(w)) out.push_back(item->getText());
    }
    return out;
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

// The right-hand texts of a menu's stay-open items, in order, without the tick and the submenu arrow.
std::vector<std::string> rightTextsOf(rack::ui::Menu* menu) {
    std::vector<std::string> out;
    for (hi::ui::menu::StayOpenItem* item : itemsOf(menu)) out.push_back(item->getRightText ? item->getRightText() : std::string());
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
    check(textsOf(groups) == std::vector<std::string>({"EDO", "Non-octave", "Just intonation", "Historical temperaments", "Reference pitch",
                                                       "Import Scala scale (.scl)…"}),
          "the Tuning menu offers its four groups, in order, then Reference pitch and the Scala import");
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
                                                      "Fibonacci 5-tone", "Fibonacci 8-tone"}),
          "Non-octave offers the Carlos scales, Bohlen-Pierce, Golden Ratio and the Fibonacci tunings");
    hi::ui::menu::StayOpenItem* alphaRow = itemStarting(nonOctaveMenu, "Carlos Alpha");
    check(alphaRow && alphaRow->getText() == "Carlos Alpha — 9 steps / period (77.96¢)",
          "Carlos Alpha's row shows its steps and its step to two decimals");
    // The import, after the groups, closes the menu: the shared closing item
    check(dynamic_cast<hi::ui::menu::ClosingItem*>(itemNamed(groups, "Import Scala scale (.scl)…")) != nullptr,
          "the Tuning menu offers \"Import Scala scale (.scl)…\", which closes the menu");
    rack::ui::Menu* justMenu = justItem->createChildMenu();
    check(textsOf(justMenu) == std::vector<std::string>({"Pythagorean", "5-limit just", "Otonal 8–16", "Utonal 16–8", "Odd harmonics"}),
          "Just intonation offers its five tunings");
    rack::ui::Menu* historicalMenu = historicalItem->createChildMenu();
    check(textsOf(historicalMenu) == std::vector<std::string>({"Quarter-comma meantone", "Werckmeister III", "Vallotti"}),
          "Historical temperaments offers its three tunings");

    // Picking a tuning through its row plays it, ticks it, and names it in the header and its group only: an EDO and a
    // non-octave preset with their step size, and an unequal tuning, whose steps vary, by its name alone. The first
    // pick starts from 24-EDO D major, step 4, so carrying it changes both the root's number and the scale.
    m->tuning.changeTuning(hi::dsp::kTuningEdo, 24, 1.f);
    m->tuning.setRoot(4); m->tuning.setScaleMask(maskFrom(24, {0, 4, 8, 10, 14, 18, 22}));
    struct Pick { rack::ui::Menu* group; const char* row; const char* header; std::vector<std::string> values; };
    const Pick picks[] = {
        {justMenu, "Pythagorean", "Pythagorean", {"", "", "Pythagorean", ""}},
        {nonOctaveMenu, "Carlos Alpha", "Carlos Alpha (77.96¢)", {"", "Carlos Alpha (77.96¢)", "", ""}},
        {historicalMenu, "Vallotti", "Vallotti", {"", "", "", "Vallotti"}},
        {justMenu, "Odd harmonics", "Odd harmonics", {"", "", "Odd harmonics", ""}},
        {nonOctaveMenu, "Bohlen-Pierce", "Bohlen-Pierce (146.30¢)", {"", "Bohlen-Pierce (146.30¢)", "", ""}},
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

    // The Scale menu's Degrees rows in 5-limit just with Root C: row 4, the 5/4, names E, 1.96 cents sharp, since the
    // tuning's A, its 5/3, sits on A4 = 440 Hz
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
    check(m->tuning.settings().unequal.name == "5-limit just" && row4 && row4->getText() == "4 (E +1.96¢)", "5-limit just's Degrees row 4 on C names E +1.96¢");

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

// The ticked rows of a Root or Degrees menu, through any submenus addRowsInSubmenus split it into.
std::vector<std::string> tickedRowsOf(rack::ui::Menu* menu) {
    std::vector<std::string> out;
    for (hi::ui::menu::StayOpenItem* item : itemsOf(menu)) {
        if (item->buildSubmenu) {
            rack::ui::Menu* sub = item->createChildMenu();
            for (const std::string& row : tickedRowsOf(sub)) out.push_back(row);
            delete sub;
        } else if (item->isChecked()) {
            out.push_back(item->getText());
        }
    }
    return out;
}

// The Root menu's rows, its ticked rows, its value and its own items' texts and values, its submenus' titles and values
// when it has them, and the Degrees menu's rows, as createRootItem and createScaleItem build them.
struct NoteRows {
    std::vector<std::string> root, rootTicked, rootTitles, rootPartValues, degrees;
    std::string rootValue;
};
NoteRows noteRowsOf(PolyQuanta* m) {
    NoteRows out;
    rack::ui::Menu* rootMenu = new rack::ui::Menu;
    rootMenu->addChild(hi::ui::createRootItem(m->tuning));
    if (hi::ui::menu::StayOpenItem* root = itemStarting(rootMenu, "Root")) {
        rack::ui::Menu* sub = root->createChildMenu();
        out.root = rowsOf(sub);
        out.rootTicked = tickedRowsOf(sub);
        out.rootTitles = textsOf(sub);
        out.rootPartValues = rightTextsOf(sub);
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

// Every Root and Degrees row names its note's nearest 12-EDO note on the reference pitch's own 12-EDO, with its offset to
// two decimals, in every kind of tuning (Notes named in 12-EDO): the Root rows list one period from the reference note's
// row, each root where it lands, with no step number, ROOT's ▶ walks them in order, and the Degrees rows count the
// scale's notes from 0. A non-octave tuning's rows carry octave numbers, in the period from the reference note. A large
// EDO's Root submenus are titled by their first and last rows' note names, and its Degrees submenus by their numbers.
void checkNoteRows() {
    const std::vector<std::string> fromA = {"A", "A#", "B", "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#"};
    PolyQuanta* m = new PolyQuanta();
    NoteRows rows = noteRowsOf(m);
    check(rows.root == fromA && rows.rootTicked == std::vector<std::string>({"C"}) && rows.rootValue == "C",
          "a new module's 12-EDO Root rows run from A to G#, with C ticked and shown");
    m->tuning.setScaleMask(maskFrom(12, {0, 2, 4, 5, 7, 9, 11}));
    rows = noteRowsOf(m);
    check(rows.degrees.size() == 12 && rows.degrees[0] == "0 (C)" && rows.degrees[4] == "4 (E)" && rows.degrees[7] == "7 (G)",
          "12-EDO's Degrees rows on C count from 0 and name C, E and G without offsets");

    m->tuning.changeTuning(hi::dsp::kTuningEdo, 13, 1.f);
    m->tuning.setRoot(0); m->tuning.setScaleMask(hi::music::mask::full(13));
    rows = noteRowsOf(m);
    check(rows.root.size() == 13 && std::vector<std::string>(rows.root.begin(), rows.root.begin() + 4) ==
                                        std::vector<std::string>({"A", "A# -7.69¢", "B -15.38¢", "C -23.08¢"}),
          "13-EDO's Root rows run A, A# -7.69¢, B -15.38¢, C -23.08¢, its step on A4 = 440 Hz first");
    check(rows.rootValue == "C -23.08¢" && rows.rootTicked == std::vector<std::string>({"C -23.08¢"}) && rows.degrees.size() == 13 &&
              rows.degrees[0] == "0 (C -23.08¢)" && rows.degrees[2] == "2 (D -38.46¢)",
          "on 13-EDO's root 0, Root shows C -23.08¢, and its Degrees rows 0 and 2 name C -23.08¢ and D -38.46¢");
    // ROOT's ▶ steps the root by one, so it walks the rows in their order, wrapping from the last to the first
    {
        const std::vector<std::string> order = rows.root;
        size_t at = 3;                                  // C -23.08¢'s row
        bool walks = true;
        for (size_t k = 0; k < order.size(); ++k) {
            m->tuning.setRoot(hi::music::stepRoot(m->tuning, 1));
            at = (at + 1) % order.size();
            walks = walks && noteRowsOf(m).rootValue == order[at];
        }
        check(walks, "ROOT's ▶ walks 13-EDO's Root rows in their order, wrapping from G# +7.69¢ to A");
    }

    m->tuning.changeTuning(hi::dsp::kTuningEdo, 24, 1.f);
    m->tuning.setRoot(0); m->tuning.setScaleMask(hi::music::mask::full(24));
    rows = noteRowsOf(m);
    int halfway = 0;
    for (int step = 1; step < 24 && rows.root.size() == 24 && rows.degrees.size() == 24; step += 2) {
        const std::string upper = std::string(hi::music::noteName((step + 1) / 2)) + " -50.00¢";
        halfway += rows.root[(size_t)((step + 6) % 24)] == upper && rows.degrees[(size_t)step] == std::to_string(step) + " (" + upper + ")";
    }
    check(halfway == 12, "24-EDO's odd steps' Root rows, from A, and Degrees rows on C take the upper note's name, -50.00¢, in the plugin's build");

    // A new module's root carried into Bohlen-Pierce, its step nearest middle C
    {
        PolyQuanta* bp = new PolyQuanta();
        const hi::music::NonOctavePreset& preset = nonOctavePreset("Bohlen-Pierce");
        bp->tuning.changeTuning(hi::dsp::kTuningNonOctave, preset.steps, preset.periodOct);
        rows = noteRowsOf(bp);
        check(rows.root.size() == 13 && std::vector<std::string>(rows.root.begin(), rows.root.begin() + 3) ==
                                            std::vector<std::string>({"A4", "A#4 +46.30¢", "C5 -7.39¢"}),
              "Bohlen-Pierce's Root rows run A4, A#4 +46.30¢, C5 -7.39¢, named with their octaves from A4");
        check(bp->tuning.settings().rootNote == 0 && rows.rootValue == "G5 +24.13¢" && rows.rootTicked == std::vector<std::string>({"G5 +24.13¢"}),
              "a new module's root carried into Bohlen-Pierce, its step nearest middle C, reads G5 +24.13¢ in the period from A4");
        check(!rows.degrees.empty() && rows.degrees[0] == "0 (G5 +24.13¢)", "Bohlen-Pierce's Degrees rows carry octave numbers too");
        delete bp;
    }

    m->tuning.changeToUnequal(builtIn("5-limit just"));
    m->tuning.setRoot(0); m->tuning.setScaleMask(maskFrom(12, {0, 2, 4, 5, 7, 9, 11}));
    rows = noteRowsOf(m);
    check(rows.root.size() == 12 && rows.root[0] == "A" && rows.root[3] == "C +15.64¢" && rows.rootValue == "C +15.64¢" &&
              rows.rootTicked == std::vector<std::string>({"C +15.64¢"}),
          "5-limit just's Root rows run from A, root C where it lands, C +15.64¢, ticked and shown");
    check(rows.degrees.size() == 12 && rows.degrees[0] == "0 (C +15.64¢)" && rows.degrees[4] == "4 (E +1.96¢)",
          "5-limit just's Degrees rows on C name C +15.64¢ and, for the 5/4, E +1.96¢");
    m->tuning.changeToUnequal(builtIn("Otonal 8–16"));
    rows = noteRowsOf(m);
    check(rows.root.size() == 12 && rows.root[3] == "C# -40.53¢" && rows.root[4] == "C# -40.53¢",
          "Otonal 8–16's roots C and C# both land 59.47 cents above C, C# -40.53¢");

    // Other references: the rows start at the reference note's
    {
        PolyQuanta* other = new PolyQuanta();
        hi::dsp::ReferencePitch scientific;
        scientific.note = 0; scientific.hz = 256.0;
        other->tuning.setReference(scientific);
        rows = noteRowsOf(other);
        check(rows.root == std::vector<std::string>({"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"}) && rows.rootValue == "C",
              "at C4 = 256 Hz, 12-EDO's Root rows run from C");
        hi::dsp::ReferencePitch baroque;
        baroque.hz = 415.0;
        other->tuning.setReference(baroque);
        rows = noteRowsOf(other);
        check(rows.root == fromA, "at A4 = 415 Hz, 12-EDO's Root rows run from A, with no offsets");
        delete other;
    }

    // 53 rows split into two submenus: the Root rows' titled by their first and last rows' names, the Degrees rows' by
    // their numbers from 0
    m->tuning.changeTuning(hi::dsp::kTuningEdo, 53, 1.f);
    rows = noteRowsOf(m);
    check(rows.rootTitles == std::vector<std::string>({"A–D#", "D#–A"}),
          "53-EDO's Root submenus are titled by their first and last rows' names, A–D# and D#–A");
    // The Root submenu holding the root shows its row, and the other nothing, following a root in the other one
    const std::vector<hi::music::RootRow> rootRows = hi::music::rootRows(m->tuning.settings(), m->tuning.latest());
    for (int k : {3, 40}) {
        m->tuning.setRoot(rootRows[(size_t)k].root);
        rows = noteRowsOf(m);
        const std::vector<std::string> want = k < 27 ? std::vector<std::string>({rows.rootValue, ""})
                                                     : std::vector<std::string>({"", rows.rootValue});
        check(!rows.rootValue.empty() && rows.rootValue == rootRows[(size_t)k].label && rows.rootPartValues == want,
              "53-EDO's Root submenu holding row " + std::to_string(k) + ", " + rootRows[(size_t)k].label +
              ", shows it, and the other nothing");
    }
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

// Each channel's OCTAVE knob moves it by whole periods of the playing tuning (Period shift): at +1 an input on the
// tuning's first note plays an octave higher in 12-EDO and 5-limit just and a tritave higher in Bohlen-Pierce, in both
// signal chains, and its label and unit read "CHANNEL 1 octave shift" and " oct" in the first two and "CHANNEL 1
// period shift" and " period" in Bohlen-Pierce.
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
            h.knob(0, K::Octave, 1.f);
            const hi::dsp::TuningTable& table = h.m->tuning.latest();
            h.m->inputs[PolyQuanta::POLY_INPUT].setVoltage(hi::dsp::noteVolts(hi::dsp::noteOfNumber(0, table), table), 0);
            for (int i = 0; i < 4; ++i) h.step();
            const float periodUp = hi::dsp::noteVolts(hi::dsp::noteOfNumber(table.size(), table), table);
            check(std::fabs(h.m->outputs[PolyQuanta::POLY_OUTPUT].getVoltage(0) - periodUp) < 1e-6f,
                  where + chainName(pos) + "OCTAVE at +1 plays a period higher, " + (c.octave ? "an octave" : "a tritave"));
            rack::engine::ParamQuantity* q = h.m->paramQuantities[(size_t)knobId(0, K::Octave)];
            const std::string label = q->getLabel(), unit = q->getUnit();
            check(label == (c.octave ? "CHANNEL 1 octave shift" : "CHANNEL 1 period shift") && unit == (c.octave ? " oct" : " period"),
                  where + "OCTAVE at +1 reads \"" + label + "\" in \"" + unit + "\", the tuning's period");
        }
    }
}

// Each channel's rise and fall glide by their own TIME and CURVE knobs (Rise and fall per channel), in both signal
// chains, every channel at 0% strength so it plays its glide as it is: channel 1, its RISE TIME at 0.1 s and its FALL
// TIME at 0, glides up a volt over 0.1 s but jumps back down; channel 2, its knobs at 0 beside it, jumps both ways; and
// channels 3 and 4, their FALL TIME at 0.1 s and their RISE TIME at 0, jump up and glide down over 0.1 s, channel 3's
// fall CURVE at +0.5 shaping its glide away from channel 4's at 0.
void checkRiseAndFall() {
    const float glideSec = 0.1f;
    const int glide = 4800, half = 2400;                           // samples at 48 kHz
    for (int pos : {kPost, kPre}) {
        H h(4);
        h.mode(pos, 1, 0.f);
        for (int c = 0; c < 4; ++c) h.knob(c, K::Strength, 0.f);
        h.knob(0, K::RiseTime, hi::dsp::glide::secToKnob(glideSec));
        for (int c : {2, 3}) h.knob(c, K::FallTime, hi::dsp::glide::secToKnob(glideSec));
        h.knob(2, K::FallCurve, 0.5f);
        // Every channel's output after `samples` more samples of `in`
        auto playFor = [&h](float in, int samples) {
            for (int c = 0; c < 4; ++c) h.m->inputs[PolyQuanta::POLY_INPUT].setVoltage(in, c);
            for (int i = 0; i < samples; ++i) h.step();
            std::vector<float> out;
            for (int c = 0; c < 4; ++c) out.push_back(h.polyOut(c));
            return out;
        };
        playFor(0.f, 10);
        const std::string where = chainName(pos);
        std::vector<float> out = playFor(1.f, 1);
        check(out[0] > 0.f && out[0] < 0.01f, where + "channel 1 starts its rise of a volt, at " + std::to_string(out[0]));
        check(out[1] == 1.f && out[2] == 1.f && out[3] == 1.f, where + "channels 2, 3 and 4, their RISE TIME at 0, jump up a volt");
        out = playFor(1.f, half - 1);
        check(out[0] > 0.25f && out[0] < 0.75f, where + "halfway through 0.1 s, channel 1 is partway up, at " + std::to_string(out[0]));
        out = playFor(1.f, glide);
        check(std::fabs(out[0] - 1.f) < 1e-6f, where + "after 0.1 s, channel 1 has risen a volt");
        out = playFor(0.f, 1);
        check(out[0] == 0.f && out[1] == 0.f, where + "channels 1 and 2, their FALL TIME at 0, jump down");
        check(out[2] > 0.99f && out[2] < 1.f && out[3] > 0.99f && out[3] < 1.f, where + "channels 3 and 4 start their fall");
        out = playFor(0.f, half - 1);
        check(out[2] > 0.f && out[2] < 1.f && out[3] > 0.f && out[3] < 1.f, where + "halfway through 0.1 s, channels 3 and 4 are partway down");
        check(std::fabs(out[2] - out[3]) > 0.01f, where + "channel 3's fall CURVE shapes its fall away from channel 4's, at " +
                                                     std::to_string(out[2]) + " and " + std::to_string(out[3]));
        out = playFor(0.f, glide);
        check(std::fabs(out[2]) < 1e-6f && std::fabs(out[3]) < 1e-6f, where + "after 0.1 s, channels 3 and 4 have fallen a volt");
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

// Each channel's DETUNE knob moves its output by cents after every other stage (Detune): +25¢ on E4 in C major plays
// 25.00¢ above E4 in both signal chains, and the channel's readout shows it (Readouts show the output). During a strum
// start delay the channel holds its value and plays the detune on it once.
void checkDetune() {
    const float e4 = 4.f / 12.f;
    for (int pos : {kPost, kPre}) {
        H h(1);
        h.cfgEDO(12, 0, maskFrom(12, {0, 2, 4, 5, 7, 9, 11}));
        h.noSlew(); h.mode(pos, 1, 0.f);
        h.knob(0, K::Detune, 25.f);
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
        h.knob(1, K::Detune, 25.f);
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
}

// Each channel's STRENGTH knob blends its input with its note (Quantize strength), in both signal chains: E4 + 0.04 V in
// C major, its note E4, plays half of the way from the input to E4 at 50%. With Up, an input from 0.001 V to 0.08 V
// plays D4, a note more than a factor of two from it, where a blend can miss by a float step, as input + (note − input)
// × 1 does from 0.019 V: at 100% each plays D4 exactly, and 0.01 V at 0% plays the input exactly (Raw voices at 0%).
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
        const float half = playsInCMajor(pos, 1, in, [](H& h) { h.knob(0, K::Strength, 0.5f); });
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
        check(playsInCMajor(pos, up, nearZero, [](H& h) { h.knob(0, K::Strength, 0.f); }) == nearZero,
              chainName(pos) + "Up, a channel at 0% plays 0.01 V exactly, though its note would be D4");
    }
}

// The Quantization section's other menus set their settings and show them: Signal chain, Round and Strum. A new module
// rounds to Nearest (Nearest by default).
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
    hi::ui::menu::StayOpenItem* nearest = roundSub ? itemNamed(roundSub, "Nearest") : nullptr;
    check(m->settings.quantizer.roundMode == 1 && nearest && nearest->isChecked() && round->getRightText() == "Nearest",
          "Round: a new module rounds to Nearest, which the menu ticks and shows");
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

// A module of `channels` channels in 12-EDO C major, every TIME knob at 0, in signal chain `pos`, Nearest with no
// stickiness, with every channel's vibrato on, its RATE at 5 Hz and its DEPTH at 50 cents each way, after a DELAY of
// `delaySec`.
H* vibratoModule(int channels, int pos, float delaySec) {
    H* h = new H(channels);
    h->cfgEDO(12, 0, maskFrom(12, {0, 2, 4, 5, 7, 9, 11}));
    h->noSlew(); h->mode(pos, 1, 0.f);
    for (int c = 0; c < PolyQuanta::kChannels; ++c) {
        h->knob(c, K::Rate, hi::dsp::rateHzTurn(5.f));
        h->knob(c, K::Depth, hi::dsp::depthCentsTurn(50.f));
        h->knob(c, K::Delay, delaySec);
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

// The vibrato through process() in both signal chains (Vibrato): on, a note plays exactly for its 0.1 s delay and then
// wobbles 50 cents each way around it; a new note plays exactly from its first sample and restarts the delay; with its
// RATE turned to 0, off, the note plays exactly; and the readouts show each output, vibrato included (Readouts show the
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
        h->knob(0, K::Rate, 0.f);
        out = outputsOver(*h, 0, 100);
        check(firstOff(out, e4) < 0, chainName(pos) + "with RATE at 0, the vibrato off, E4 plays exactly");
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

// Turning the vibrato on, its RATE raised from 0, and a channel joining after a width change each restart a playing
// vibrato, in both signal chains: after each, the note plays exactly for the vibrato's 0.1 s delay, then moves.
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
        h->knob(0, K::Rate, 0.f);
        outputsOver(*h, 0, 100);
        h->knob(0, K::Rate, hi::dsp::rateHzTurn(5.f));
        check(restarted(*h, 0, c4), chainName(pos) + "turning RATE to 0 and back up mid-note restarts the vibrato's delay");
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

// Each channel plays its own vibrato from its own knobs, in both signal chains: C4 at 5 Hz and 50 cents and E4 at 7 Hz
// and 20 cents, each on every sample its note plus its own vibrato from its start; and G4, its RATE at 0 beside them,
// plays exactly.
void checkVibratoPerChannel() {
    const float c4 = 0.f, e4 = 4.f / 12.f, g4 = 7.f / 12.f;
    for (int pos : {kPost, kPre}) {
        H* h = vibratoModule(3, pos, 0.f);
        h->knob(1, K::Rate, hi::dsp::rateHzTurn(7.f));
        h->knob(1, K::Depth, hi::dsp::depthCentsTurn(20.f));
        h->knob(2, K::Rate, 0.f);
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
        check(firstOff(third, g4) < 0, chainName(pos) + "channel 3, its RATE at 0, plays G4 exactly");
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
            h->knob(0, K::Strength, 0.5f);
            h->m->inputs[PolyQuanta::POLY_INPUT].setVoltage(start, 0);
            const std::vector<float> before = outputsOver(*h, 0, (int)warmUp);
            if (toZero) h->knob(0, K::Strength, 0.f);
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

// A channel's DETUNE and its vibrato both play on top of its note, in both signal chains: C4 with DETUNE at +25 cents
// and the vibrato at no delay plays, on every sample, C4 + 25 cents + the vibrato from its start.
void checkDetuneAndVibrato() {
    const float c4 = 0.f, detune = 25.f / 1200.f;
    for (int pos : {kPost, kPre}) {
        H* h = vibratoModule(1, pos, 0.f);
        h->knob(0, K::Detune, 25.f);
        h->m->inputs[PolyQuanta::POLY_INPUT].setVoltage(c4, 0);
        const std::vector<float> out = outputsOver(*h, 0, 12000);
        check(followsVibrato(out, 0, out.size(), c4 + detune, 0), chainName(pos) + "a detune of +25 cents and the vibrato both play on C4");
        delete h;
    }
}

// Whether two channels hold the same settings, every field of ChannelSettings: each direction's slew options, the
// CHANGE gate's length, and DEPTH's Depth in steps and Steps stay in scale.
bool sameChannel(const hi::dsp::ChannelSettings& a, const hi::dsp::ChannelSettings& b) {
    if (a.changeGateSec != b.changeGateSec || a.depthInSteps != b.depthInSteps || a.stepsInScale != b.stepsInScale) return false;
    for (int d = 0; d < hi::dsp::kSlewDirections; ++d)
        if (a.everyNote[d] != b.everyNote[d] || a.constantTime[d] != b.constantTime[d]) return false;
    return true;
}

// Sets every setting of channel c, counted from 0, off its default: each direction's Every note on and its Constant
// time off, its CHANGE gate 50 ms long, and its DEPTH's Depth in steps and Steps stay in scale on.
void setChannelOffDefaults(PolyQuanta* m, int c) {
    hi::dsp::ChannelSettings& s = m->settings.channels[c];
    s.changeGateSec = 0.05f;
    s.depthInSteps = true;
    s.stepsInScale = true;
    for (int d = 0; d < hi::dsp::kSlewDirections; ++d) {
        s.everyNote[d] = true;
        s.constantTime[d] = false;
    }
}

// The display's menu of channel `c`, counted from 0, as a right click on `box` builds it (appendChannelDisplayMenu), for a
// module in the engine, as every module whose menu Rack shows is.
rack::ui::Menu* displayMenu(PolyQuanta* m, int c, rack::ui::TextField* box = nullptr) {
    rack::ui::Menu* menu = new rack::ui::Menu;
    appendChannelDisplayMenu(menu, m, c, box);
    return menu;
}

// Every param's value, by its id.
std::vector<float> knobValues(PolyQuanta* m) {
    std::vector<float> out;
    for (int id = 0; id < PolyQuanta::PARAMS_LEN; ++id) out.push_back(m->params[(size_t)id].getValue());
    return out;
}

// Sets every knob of every channel's block to a value of its own, which a knob that snaps to whole values holds as one,
// as a patch loads it, so a knob given channel `from`'s value can be told from one left alone. A knob that snaps to
// fewer values than there are channels, such as WAVE, gives channel `from` its top value alone, and the other channels
// the rest in turn.
void setDistinctKnobs(PolyQuanta* m, int from) {
    for (int c = 0; c < PolyQuanta::kChannels; ++c) {
        for (int k = 0; k < PolyQuanta::kBlockKnobs; ++k) {
            const int id = knobId(c, k);
            const rack::engine::ParamQuantity* q = m->paramQuantities[(size_t)id];
            const int values = (int)(q->maxValue - q->minValue + 1.f);
            m->params[(size_t)id].setValue(!q->snapEnabled ? q->minValue + (q->maxValue - q->minValue) * (0.1f + 0.05f * (float)k + 0.003f * (float)c)
                                           : values >= PolyQuanta::kChannels ? q->minValue + (float)(c % values)
                                           : c == from ? q->maxValue : q->minValue + (float)(c % (values - 1)));
        }
    }
}

// Gives each of module m's channels a pair of color picks of its own, its color and CV color always different: channel
// n the n-th color, White to Violet, and as its CV color the color three after it, so a mix-up of two channels or of a
// channel's two colors shows.
void distinctColors(PolyQuanta* m) {
    for (int c = 0; c < PolyQuanta::kChannels; ++c) {
        m->displayColors.colors[c] = hi::ui::pickOf(hi::ui::kLitColors[c]);
        m->displayColors.cvColors[c] = hi::ui::pickOf(hi::ui::kLitColors[(c + 3) % 8]);
    }
}

// The table item of the ring around PolyQuanta's knob `id`, which polyQuantaRing builds the ring from.
hi::ui::layout::Item ringItem(int id) {
    using namespace hi::ui::layout;
    Item ring;
    ring.kind = Kind::Ring;
    for (const Item& it : polyQuantaLayout()) if (it.kind == Kind::Ring && it.id == id) ring = it;
    return ring;
}

// A module whose channels each hold their own name and knobs, every knob at a value of its own (setDistinctKnobs), so a
// channel copied to can be told from one left alone, with channel `from`'s every setting off its default and each
// channel in a pair of colors of its own (distinctColors).
PolyQuanta* copyModule(int from) {
    PolyQuanta* m = addedModule();
    setChannelOffDefaults(m, from);
    for (int c = 0; c < PolyQuanta::kChannels; ++c) m->names.names[c] = "VOICE " + std::to_string(c + 1);
    distinctColors(m);
    setDistinctKnobs(m, from);
    return m;
}

// "Copy settings to ▸" in channel 4's display menu offers All, Odd, Even and each other channel, and each row gives
// channel 4's every setting, both directions' slew options, its color and CV color and every knob of its block to
// exactly that row's channels, leaving every other channel, every other knob and every channel's name as they were
// (Copy a channel). A rule copies as the rule, so a channel copied Match global lights in its own color.
void checkCopyChannel() {
    const int from = 3;
    for (const PanelSet& row : applyToRows(from)) {
        PolyQuanta* m = copyModule(from);
        hi::dsp::ChannelSettings before[PolyQuanta::kChannels];
        for (int c = 0; c < PolyQuanta::kChannels; ++c) before[c] = m->settings.channels[c];
        const std::vector<float> knobsBefore = knobValues(m);
        const hi::dsp::ChannelNames namesBefore = m->names;
        const hi::ui::DisplayColors colorsBefore = m->displayColors;
        std::vector<float> knobsExpected = knobsBefore;
        for (int c = 0; c < PolyQuanta::kChannels; ++c)
            if (inSet(row, c))
                for (int k = 0; k < PolyQuanta::kBlockKnobs; ++k)
                    knobsExpected[(size_t)knobId(c, k)] = knobsBefore[(size_t)knobId(from, k)];
        rack::ui::Menu* menu = displayMenu(m, from);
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
            check(item && m->displayColors.colors[c] == colorsBefore.colors[expected] && m->displayColors.cvColors[c] == colorsBefore.cvColors[expected],
                  "Copy settings to \"" + row.name + "\" " + (inSet(row, c) ? "gives" : "doesn't give") + " channel 4's colors to channel " + std::to_string(c + 1));
            check(m->names.names[c] == namesBefore.names[c], "Copy settings to \"" + row.name + "\" leaves channel " + std::to_string(c + 1) + "'s name");
        }
        const std::vector<float> knobsAfter = knobValues(m);
        for (int id = 0; id < PolyQuanta::PARAMS_LEN; ++id)
            check(item && knobsAfter[(size_t)id] == knobsExpected[(size_t)id],
                  "Copy settings to \"" + row.name + "\" " + (knobsExpected[(size_t)id] != knobsBefore[(size_t)id] ? "gives channel 4's" : "leaves") +
                      " param " + std::to_string(id) + " (" + m->paramQuantities[(size_t)id]->getLabel() + ")");
        delete sub; delete menu; removeModule(m);
    }
    // With Channels Rainbow, channel 4's color Match global and CV color Match channel, lighting it in its Rainbow color,
    // Yellow, copied to channel 2, whose ring then lights channel 2's Rainbow color, Red, where a copy of the Yellow it
    // showed wouldn't
    PolyQuanta* m = copyModule(from);
    m->displayColors.global.channels = hi::ui::ColorPick::Rainbow;
    m->displayColors.colors[from] = hi::ui::ColorPick::MatchGlobal;
    m->displayColors.cvColors[from] = hi::ui::ColorPick::MatchChannel;
    rack::ui::Menu* menu = displayMenu(m, from);
    hi::ui::menu::StayOpenItem* copy = itemNamed(menu, "Copy settings to");
    rack::ui::Menu* sub = copy ? copy->createChildMenu() : nullptr;
    hi::ui::menu::StayOpenItem* ch2 = sub ? itemNamed(sub, "Ch. 2") : nullptr;
    if (ch2) ch2->action();
    std::unique_ptr<hi::ui::layout::KnobRing> ring(polyQuantaRing(ringItem(knobId(1, K::Strength)), m));
    check(ch2 && m->displayColors.colors[1] == hi::ui::ColorPick::MatchGlobal && m->displayColors.cvColors[1] == hi::ui::ColorPick::MatchChannel &&
              ring->litColor() == hi::ui::LitColor::Red && ring->cvLitColor() == hi::ui::LitColor::Red,
          "Copy settings to \"Ch. 2\" from a channel on Match global and Match channel gives channel 2 those rules, which light it in its own color");
    ring.reset();
    delete sub; delete menu; removeModule(m);
}

// A copy plays the same (Copy a channel), in both signal chains: channel 1, with every setting off its default and
// every knob of its block moved but DRIFT, copied to channel 2, whose knobs stay a new module's, through its display's
// "Copy settings to ▸", then both fed the same notes in 12-EDO C major, plays the same output as channel 2 on every
// sample, through each note's glide and vibrato. DRIFT stays at 0, since it draws each channel's cycles at random, so
// copies with it drift apart (Vibrato), and checkCopyChannel checks its value is copied.
void checkCopyPlaysTheSame() {
    // Channel 1's knobs: two steps up, an octave up, 80% strength, a detune, a glide each way with its own curve, and
    // the vibrato, then its shape but DRIFT
    const float moved[PolyQuanta::kBlockKnobs] = {2.f / 12.f, 1.f, 0.8f, 12.5f, 0.3f, 0.4f, 0.35f, -0.3f,
                                                  7.5f, 35.25f, 0.25f, 0.01f, 0.5f, 1.f, 0.3f, 0.f};
    for (int pos : {kPost, kPre}) {
        H h(2);
        h.cfgEDO(12, 0, maskFrom(12, {0, 2, 4, 5, 7, 9, 11}));
        h.mode(pos, 1, 0.f);
        setChannelOffDefaults(h.m, 0);
        for (int k = 0; k < PolyQuanta::kBlockKnobs; ++k) h.knob(0, k, moved[k]);
        APP->engine->addModule(h.m);
        rack::ui::Menu* menu = displayMenu(h.m, 0);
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

// Mode setters for the knob checks below
namespace knobs {
void none(PolyQuanta&) {}
// Channel 1's rise's Constant time off, and its fall's
void riseConstantOff(PolyQuanta& m) { m.settings.channels[0].constantTime[hi::dsp::kRise] = false; }
void fallConstantOff(PolyQuanta& m) { m.settings.channels[0].constantTime[hi::dsp::kFall] = false; }
// Bohlen-Pierce, whose period is a tritave of 13 steps, so the shifts read in periods, played as the Tuning menu plays
// it, which names the OCTAVE knobs for the period
void bohlenPierce(PolyQuanta& m) { m.tuning.changeTuning(hi::dsp::kTuningNonOctave, 13, std::log2(3.f)); }
// The steps a STEP knob plays in 12-EDO
float playsSteps(float periods) { return (float)hi::dsp::offsetSteps(periods, 12); }
// Channel 1's Depth in steps on
void depthInSteps(PolyQuanta& m) { m.settings.channels[0].depthInSteps = true; }
} // namespace knobs

// Every knob splits its value into a label, a number and a unit, as Rack's own knobs do, so its menu's first line and
// tooltip read "label: number unit" and its field shows only the number, to Rack's 5 significant digits; an OCTAVE
// knob's label names the tuning's period and so does its unit (Knobs read like Rack's, Period shift). A TIME knob reads
// per octave unless its own direction's Constant time is on (Slew options). In 12-EDO, where a STEP knob's steps are
// semitones, but where it says otherwise.
void checkKnobDisplays() {
    using namespace knobs;
    using hi::dsp::glide::secToKnob;
    struct Shown { const char* where; int paramId; std::function<void(PolyQuanta&)> mode; float value; const char* label; const char* number; const char* unit; };
    const Shown shown[] = {
        {"a STEP knob between steps 3 and 4", knobId(0, K::Step), none, 3.3f / 12.f, "CHANNEL 1 step", "3", " st"},
        {"a STEP knob at its top", knobId(0, K::Step), none, 1.f, "CHANNEL 1 step", "12", " st"},
        {"a STEP knob at its bottom", knobId(0, K::Step), none, -1.f, "CHANNEL 1 step", "-12", " st"},
        {"a STEP knob at its top in Bohlen-Pierce", knobId(0, K::Step), bohlenPierce, 1.f, "CHANNEL 1 step", "13", " st"},
        {"a STEP knob at its bottom in Bohlen-Pierce", knobId(0, K::Step), bohlenPierce, -1.f, "CHANNEL 1 step", "-13", " st"},
        {"a STEP knob a little below 0", knobId(0, K::Step), none, -0.01f, "CHANNEL 1 step", "0", " st"},
        {"a new module's RISE TIME at 0", knobId(0, K::RiseTime), none, 0.f, "CHANNEL 1 slew rise time", "0", " ms"},
        {"a new module's RISE TIME below 1 s", knobId(0, K::RiseTime), none, secToKnob(0.005f), "CHANNEL 1 slew rise time", "5", " ms"},
        {"a new module's RISE TIME from 1 s", knobId(0, K::RiseTime), none, secToKnob(2.5f), "CHANNEL 1 slew rise time", "2.5", " s"},
        {"RISE TIME at 0 with the rise's Constant time off", knobId(0, K::RiseTime), riseConstantOff, 0.f, "CHANNEL 1 slew rise time", "0", " ms/oct"},
        {"RISE TIME below 1 s with the rise's Constant time off", knobId(0, K::RiseTime), riseConstantOff, secToKnob(0.005f), "CHANNEL 1 slew rise time", "5", " ms/oct"},
        {"RISE TIME from 1 s with the rise's Constant time off", knobId(0, K::RiseTime), riseConstantOff, secToKnob(2.5f), "CHANNEL 1 slew rise time", "2.5", " s/oct"},
        {"FALL TIME with the rise's Constant time off", knobId(0, K::FallTime), riseConstantOff, secToKnob(0.005f), "CHANNEL 1 slew fall time", "5", " ms"},
        {"FALL TIME with the fall's Constant time off", knobId(0, K::FallTime), fallConstantOff, secToKnob(0.005f), "CHANNEL 1 slew fall time", "5", " ms/oct"},
        {"FALL TIME from 1 s with the fall's Constant time off", knobId(0, K::FallTime), fallConstantOff, secToKnob(2.5f), "CHANNEL 1 slew fall time", "2.5", " s/oct"},
        {"RISE TIME with the fall's Constant time off", knobId(0, K::RiseTime), fallConstantOff, secToKnob(0.005f), "CHANNEL 1 slew rise time", "5", " ms"},
        {"another channel's RISE TIME with channel 1's rise's Constant time off", knobId(1, K::RiseTime), riseConstantOff, secToKnob(0.005f), "CHANNEL 2 slew rise time", "5", " ms"},
        {"a rise CURVE", knobId(0, K::RiseCurve), none, 0.5f, "CHANNEL 1 slew rise curve", "0.5", ""},
        {"a fall CURVE", knobId(7, K::FallCurve), none, -0.25f, "CHANNEL 8 slew fall curve", "-0.25", ""},
        {"a STRENGTH knob", knobId(0, K::Strength), none, 0.5f, "CHANNEL 1 quantize strength", "50", "%"},
        {"a DETUNE knob", knobId(1, K::Detune), none, -25.f, "CHANNEL 2 detune", "-25", "¢"},
        {"a RATE knob at 0", knobId(0, K::Rate), none, 0.f, "CHANNEL 1 vibrato rate", "Off", ""},
        {"a RATE knob", knobId(0, K::Rate), none, hi::dsp::rateHzTurn(5.5f), "CHANNEL 1 vibrato rate", "5.5", " Hz"},
        {"a RATE knob a quarter turned, on its taper", knobId(0, K::Rate), none, 0.25f, "CHANNEL 1 vibrato rate", "1", " Hz"},
        {"a RATE knob at its end", knobId(0, K::Rate), none, 1.f, "CHANNEL 1 vibrato rate", "1000", " Hz"},
        {"a RATE knob just above 0", knobId(0, K::Rate), none, 1e-6f, "CHANNEL 1 vibrato rate", "0.1", " Hz"},
        {"a DEPTH knob at 20 cents", knobId(0, K::Depth), none, hi::dsp::depthCentsTurn(20.f), "CHANNEL 1 vibrato depth", "20", "¢"},
        {"a DEPTH knob at its top", knobId(0, K::Depth), none, 1.f, "CHANNEL 1 vibrato depth", "300", "¢"},
        {"a DEPTH knob halfway, on its taper", knobId(0, K::Depth), none, 0.5f, "CHANNEL 1 vibrato depth", "75", "¢"},
        {"a DEPTH knob in steps", knobId(0, K::Depth), depthInSteps, hi::dsp::depthStepsTurn(1.5f), "CHANNEL 1 vibrato depth", "1.5", " st"},
        {"a DEPTH knob in steps between eighths", knobId(0, K::Depth), depthInSteps, 0.05f, "CHANNEL 1 vibrato depth", "0.125", " st"},
        {"a DEPTH knob in steps at its top", knobId(0, K::Depth), depthInSteps, 1.f, "CHANNEL 1 vibrato depth", "3", " st"},
        {"another channel's DEPTH with channel 1's in steps", knobId(1, K::Depth), depthInSteps, 0.5f, "CHANNEL 2 vibrato depth", "75", "¢"},
        {"a DELAY knob below 1 s", knobId(0, K::Delay), none, 0.25f, "CHANNEL 1 vibrato delay", "250", " ms"},
        {"a DELAY knob from 1 s", knobId(0, K::Delay), none, 1.5f, "CHANNEL 1 vibrato delay", "1.5", " s"},
        {"an OFFSET knob", knobId(0, K::Offset), none, -0.5f, "CHANNEL 1 vibrato offset", "-0.5", ""},
        {"a SWELL knob below 1 s", knobId(0, K::Swell), none, 0.25f, "CHANNEL 1 vibrato swell", "250", " ms"},
        {"a SWELL knob from 1 s", knobId(0, K::Swell), none, 1.5f, "CHANNEL 1 vibrato swell", "1.5", " s"},
        {"a WIDTH knob", knobId(0, K::Width), none, 0.25f, "CHANNEL 1 vibrato width", "25", "%"},
        {"a DRIFT knob", knobId(3, K::Drift), none, 0.1f, "CHANNEL 4 vibrato drift", "10", "%"},
        {"an OCTAVE knob at +2", knobId(0, K::Octave), none, 2.f, "CHANNEL 1 octave shift", "2", " oct"},
        {"an OCTAVE knob at +1 in Bohlen-Pierce", knobId(2, K::Octave), bohlenPierce, 1.f, "CHANNEL 3 period shift", "1", " period"},
        {"an OCTAVE knob at -2 in Bohlen-Pierce", knobId(2, K::Octave), bohlenPierce, -2.f, "CHANNEL 3 period shift", "-2", " periods"},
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
        {"a channel's vibrato WAVE", knobId(0, K::Wave), {"Sine", "Triangle", "Square"}},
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

// Every knob of every channel's block has its range and starts at its default, in its stored units, a new module's and
// an engine's nobody sets up alike (hi::dsp::ChannelKnob::defaultValue): STEP one period either way, OCTAVE ±5 periods,
// STRENGTH at 100%, the slew's TIME and CURVE knobs at 0, no glide, the vibrato's RATE at 0, off, its DEPTH at 20 cents
// and its WIDTH at half.
void checkNewKnobDefaults() {
    struct Knob { int k; const char* name; float min, max, def; };
    const Knob knobs[] = {
        {K::Step, "STEP, in periods", -1.f, 1.f, 0.f},
        {K::Octave, "OCTAVE, in periods", -5.f, 5.f, 0.f},
        {K::Strength, "STRENGTH", 0.f, 1.f, 1.f},
        {K::Detune, "DETUNE, in cents", -100.f, 100.f, 0.f},
        {K::RiseTime, "rise TIME", 0.f, 1.f, 0.f},
        {K::RiseCurve, "rise CURVE", -1.f, 1.f, 0.f},
        {K::FallTime, "fall TIME", 0.f, 1.f, 0.f},
        {K::FallCurve, "fall CURVE", -1.f, 1.f, 0.f},
        {K::Rate, "vibrato RATE, its turn, off", 0.f, 1.f, 0.f},
        {K::Depth, "vibrato DEPTH, its turn, 20 cents", 0.f, 1.f, hi::dsp::depthCentsTurn(20.f)},
        {K::Offset, "vibrato OFFSET", -1.f, 1.f, 0.f},
        {K::Delay, "vibrato DELAY, in seconds", 0.f, 2.f, 0.f},
        {K::Swell, "vibrato SWELL, in seconds", 0.f, 2.f, 0.f},
        {K::Wave, "vibrato WAVE, sine to square", 0.f, 2.f, 0.f},
        {K::Width, "vibrato WIDTH", 0.f, 1.f, 0.5f},
        {K::Drift, "vibrato DRIFT", 0.f, 0.5f, 0.f},
    };
    check(sizeof(knobs) / sizeof(knobs[0]) == (size_t)PolyQuanta::kBlockKnobs, "every knob of a block is checked");
    H h(1);
    for (const Knob& k : knobs) {
        check(std::fabs(K::defaultValue(k.k) - k.def) < 1e-6f, std::string(k.name) + ": an engine nobody sets up plays its default");
        for (int c = 0; c < PolyQuanta::kChannels; ++c) {
            const int id = knobId(c, k.k);
            rack::engine::ParamQuantity* q = h.m->paramQuantities[(size_t)id];
            check(std::fabs(q->getMinValue() - k.min) < 1e-6f && std::fabs(q->getMaxValue() - k.max) < 1e-6f,
                  std::string(k.name) + " " + std::to_string(c + 1) + ": its range");
            check(std::fabs(q->getDefaultValue() - k.def) < 1e-6f && std::fabs(h.m->params[(size_t)id].getValue() - k.def) < 1e-6f,
                  std::string(k.name) + " " + std::to_string(c + 1) + ": a new module starts it at its default");
        }
    }
}

// A number typed into a knob is read in the unit its menu line shows: a STEP knob's steps, a time's milliseconds or
// seconds as the knob shows them at that moment, a RATE knob's Hz and a DEPTH knob's cents or steps. Rack reads the typed text, so a number with a unit after it changes
// nothing, as on Rack's own knobs (Knobs take plain numbers, Knob fields keep their value). In 12-EDO, where a step is
// 100 cents.
void checkKnobTyping() {
    using namespace knobs;
    using hi::dsp::glide::secToKnob;
    struct Typed { const char* where; int paramId; std::function<void(PolyQuanta&)> mode; float from; const char* text; float value; };
    const Typed typed[] = {
        {"a STEP knob", knobId(0, K::Step), none, 0.f, "2", 2.f / 12.f},
        {"a STEP knob, \"7\"", knobId(0, K::Step), none, 0.f, "7", 7.f / 12.f},
        {"RISE TIME showing ms", knobId(0, K::RiseTime), none, secToKnob(0.25f), "5", secToKnob(0.005f)},
        {"RISE TIME showing s", knobId(0, K::RiseTime), none, secToKnob(2.5f), "2", secToKnob(2.f)},
        {"RISE TIME showing ms per octave with the rise's Constant time off", knobId(0, K::RiseTime), riseConstantOff, secToKnob(0.25f), "5", secToKnob(0.005f)},
        {"FALL TIME showing s per octave with the fall's Constant time off", knobId(0, K::FallTime), fallConstantOff, secToKnob(2.5f), "2", secToKnob(2.f)},
        {"a rise CURVE", knobId(0, K::RiseCurve), none, 0.f, "-0.25", -0.25f},
        {"a RATE knob, \"0\"", knobId(0, K::Rate), none, hi::dsp::rateHzTurn(5.f), "0", 0.f},
        {"a RATE knob, in Hz", knobId(0, K::Rate), none, 0.f, "5", hi::dsp::rateHzTurn(5.f)},
        {"a RATE knob past its end", knobId(0, K::Rate), none, 0.f, "2000", 1.f},
        {"a DELAY knob showing ms", knobId(0, K::Delay), none, 0.25f, "500", 0.5f},
        {"a DELAY knob showing s", knobId(0, K::Delay), none, 1.5f, "2", 2.f},
        {"a DEPTH knob, in cents", knobId(0, K::Depth), none, 0.f, "100", hi::dsp::depthCentsTurn(100.f)},
        {"a DEPTH knob in steps", knobId(0, K::Depth), depthInSteps, 0.f, "1.5", 0.5f},
        {"a DEPTH knob past its top", knobId(0, K::Depth), none, 0.f, "400", 1.f},
        // A number with a unit after it isn't read
        {"a STEP knob, \"2 st\"", knobId(0, K::Step), none, 0.25f, "2 st", 0.25f},
        {"RISE TIME, \"5 ms\"", knobId(0, K::RiseTime), none, secToKnob(2.5f), "5 ms", secToKnob(2.5f)},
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
    // A rate above 0 up to RATE's lowest, 0.1 Hz, types the smallest turn above 0, which plays 0.1 Hz, so only "0"
    // turns the vibrato off
    H h(1);
    rack::engine::ParamQuantity* rate = h.m->paramQuantities[(size_t)knobId(0, K::Rate)];
    rate->setDisplayValueString("0.05");
    check(h.m->params[(size_t)knobId(0, K::Rate)].getValue() > 0.f && rate->getDisplayValueString() == "0.1",
          "a RATE knob: typing \"0.05\" plays 0.1 Hz, reading \"" + rate->getDisplayValueString() + "\"");
}

// Every knob's own field text, entered unchanged, keeps what the knob plays, in each of the knob's modes, and text
// Rack can't read as a number changes nothing, as on Rack's own knobs (Knob fields keep their value). The values are
// ones the field shows exactly, so entering the text gives the same value, except a STEP knob between steps, which shows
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
    const std::vector<float> offsets = {0.25f, 3.3f / 12.f, -1.f / 12.f, -0.01f, 1.f, -1.f};
    const Field fields[] = {
        {"a STEP knob", knobId(0, K::Step), none, offsets, playsSteps},
        {"RISE TIME", knobId(0, K::RiseTime), none, slews},
        {"FALL TIME", knobId(0, K::FallTime), none, slews},
        {"RISE TIME with the rise's Constant time off", knobId(0, K::RiseTime), riseConstantOff, slews},
        {"a rise CURVE", knobId(0, K::RiseCurve), none, {0.f, 0.5f, -0.3f}},
        {"a fall CURVE", knobId(0, K::FallCurve), none, {0.f, 0.5f, -0.3f}},
        {"a RATE knob", knobId(0, K::Rate), none, {0.f, hi::dsp::rateHzTurn(5.5f), 0.5f, 1.f}},
        {"a DELAY knob", knobId(0, K::Delay), none, {0.f, 0.25f, 1.5f}},
        {"a DEPTH knob", knobId(0, K::Depth), none, {0.f, hi::dsp::depthCentsTurn(20.f), 0.5f, 1.f}, hi::dsp::depthKnobCents},
        {"a DEPTH knob in steps", knobId(0, K::Depth), depthInSteps, {0.f, 0.05f, hi::dsp::depthStepsTurn(1.5f), 1.f}, hi::dsp::depthKnobSteps},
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
    check(sameTable(m->tuning.latest(), hi::dsp::tableForSettings(hi::dsp::kTuningUnequal, 12, 13, 1.f, m->tuning.settings().unequal, 2,
                                                                   m->tuning.settings().mask)),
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
    std::string descending;
    hi::ui::readText(folder + "/descending.scl", descending);
    const hi::dsp::ScalaParse malformed = hi::dsp::parseScala(descending);
    check(malformed.line == 7 && !malformed.reason.empty() &&
              m->importScala(folder + "/descending.scl").find(malformed.reason) != std::string::npos,
          "a malformed file's failure gives the parser's reason, on its line, 7");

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
            check(fresh->displayColors.themePick == static_cast<const hi::ui::ThemePick*>(fresh) &&
                      existing->displayColors.themePick == static_cast<const hi::ui::ThemePick*>(existing),
                  where + "a load leaves each module's displays following its own theme");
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
    // Numbers, arrays, each kind of a channel's own key, a switch, the names and the reference pitch, each away from its
    // default in the module loaded into in some run
    const std::vector<std::string> missing = {"forcedChannels", "polyFadeSec", "stickinessCents", "strumMs", "strumEnabled",
                                              "everyNoteRise2", "everyNoteFall5", "constantTimeRise4", "constantTimeFall7",
                                              "changeGateSec3", "depthInSteps6", "stepsInScale2", "channelNames",
                                              "referenceNote", "referenceHz"};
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

// Whether `item`'s click leaves its action event consumed, which closes its menu, as Rack's MenuItem::doAction decides
// (https://github.com/VCVRack/Rack/blob/v2.6.6/src/ui/MenuItem.cpp).
bool clickCloses(rack::ui::MenuItem* item) {
    rack::widget::EventContext context;
    rack::widget::Widget::ActionEvent e;
    e.context = &context;
    e.consume(item);
    item->onAction(e);
    return context.consumed;
}

// The steps done, before Undo's next.
int stepsDone() { return APP->history->actionIndex; }

// That `change` changes the module as one step in Rack's history named `name`, which Undo takes back to the module
// as it was before, every setting and knob, and Redo to the module as it was after, naming `what`.
void checkOneStep(rack::engine::Module* m, const std::string& name, const std::function<void()>& change, const std::string& what) {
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

// "Initialize" in channel 4's display menu, its last item, gives channel 4 what Rack's Initialize gives it, as one undo
// step named "Initialize channel" (Initialize): its every setting and its two color picks as a new module's, every knob
// of its block at a new module's value, DEPTH at its cents default though Depth in steps was on, and its name, which its
// knobs and jacks follow, back to "CHANNEL 4", leaving every other channel's settings, colors, knobs and name.
void checkInitializeChannel() {
    const int c = 3;
    PolyQuanta* m = copyModule(c);
    PolyQuanta* fresh = addedModule();
    hi::dsp::ChannelSettings before[PolyQuanta::kChannels];
    for (int o = 0; o < PolyQuanta::kChannels; ++o) before[o] = m->settings.channels[o];
    const std::vector<float> knobsBefore = knobValues(m);
    const hi::dsp::ChannelNames namesBefore = m->names;
    const hi::ui::DisplayColors colorsBefore = m->displayColors;
    rack::ui::Menu* menu = displayMenu(m, c);
    const std::vector<hi::ui::menu::StayOpenItem*> items = itemsOf(menu);
    hi::ui::menu::StayOpenItem* init = items.empty() ? nullptr : items.back();
    check(init && init->getText() == "Initialize", "the display menu's last item is Initialize");
    if (init) checkOneStep(m, "Initialize channel", [init]{ click(init); }, "channel 4's Initialize");
    const std::vector<float> knobsAfter = knobValues(m), knobsFresh = knobValues(fresh);
    for (int o = 0; o < PolyQuanta::kChannels; ++o) {
        const bool own = o == c;
        const std::string which = own ? "gives channel 4 a new module's" : "leaves channel " + std::to_string(o + 1) + "'s";
        check(sameChannel(m->settings.channels[o], own ? fresh->settings.channels[o] : before[o]), "Initialize " + which + " settings");
        check(m->displayColors.colors[o] == (own ? fresh->displayColors.colors[o] : colorsBefore.colors[o]) &&
              m->displayColors.cvColors[o] == (own ? fresh->displayColors.cvColors[o] : colorsBefore.cvColors[o]),
              "Initialize " + which + " color picks");
        check(m->names.names[o] == (own ? hi::dsp::defaultChannelName(o) : namesBefore.names[o]), "Initialize " + which + " name");
        for (int k = 0; k < PolyQuanta::kBlockKnobs; ++k) {
            const size_t id = (size_t)knobId(o, k);
            check(knobsAfter[id] == (own ? knobsFresh[id] : knobsBefore[id]),
                  "Initialize " + which + " " + m->paramQuantities[id]->getLabel() + " knob");
        }
    }
    check(m->paramQuantities[(size_t)knobId(c, K::Step)]->getLabel() == fresh->paramQuantities[(size_t)knobId(c, K::Step)]->getLabel(),
          "channel 4's knobs are named after its name again");
    delete menu;
    removeModule(fresh);
    removeModule(m);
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
            check(m->displayColors.themePick == static_cast<const hi::ui::ThemePick*>(m), where + "after Initialize, the displays follow the module's own theme");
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
// left, and the overlays a click adds are its only children, which lastMenu reads back. The overlays added are deleted
// with it. Blank's checks, which need Rack's rack, build Rack's own scene instead (newRackScene).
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

// The menu's slider whose quantity is labelled `label`.
hi::ui::menu::MenuSlider* sliderLabelled(rack::ui::Menu* menu, const std::string& label) {
    for (rack::widget::Widget* w : menu->children)
        if (auto* slider = dynamic_cast<hi::ui::menu::MenuSlider*>(w))
            if (slider->quantity->getLabel() == label) return slider;
    return nullptr;
}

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


// A knob's own "Apply to ▸", the first item of its menu after Rack's, before any section.
hi::ui::menu::StayOpenItem* knobApplyTo(rack::ui::Menu* menu) {
    for (rack::widget::Widget* w : menu->children) {
        if (dynamic_cast<rack::ui::MenuLabel*>(w)) return nullptr;
        if (auto* item = dynamic_cast<hi::ui::menu::StayOpenItem*>(w))
            if (item->getText() == "Apply to") return item;
    }
    return nullptr;
}

// Every knob of a block, each with the words after its channel's name in its own name, which its "Apply to ▸" names
// its undo steps with.
struct BlockKnobWords { int k; const char* words; };
const std::vector<BlockKnobWords>& blockKnobWords() {
    static const std::vector<BlockKnobWords> knobs = {
        {K::Step, "step"}, {K::Octave, "octave shift"}, {K::Strength, "quantize strength"}, {K::Detune, "detune"},
        {K::RiseTime, "slew rise time"}, {K::RiseCurve, "slew rise curve"}, {K::FallTime, "slew fall time"},
        {K::FallCurve, "slew fall curve"}, {K::Rate, "vibrato rate"}, {K::Depth, "vibrato depth"},
        {K::Offset, "vibrato offset"}, {K::Delay, "vibrato delay"}, {K::Swell, "vibrato swell"}, {K::Wave, "vibrato wave"},
        {K::Width, "vibrato width"}, {K::Drift, "vibrato drift"}};
    return knobs;
}

// Every knob of a block has its own "Apply to ▸" after Rack's items (Batch menus): in channel 3's menu of each of STEP,
// OCTAVE, STRENGTH, DETUNE, the slew's rise and fall TIME and CURVE, and the vibrato's RATE, DEPTH, OFFSET, DELAY,
// SWELL, WAVE, WIDTH and DRIFT, it offers All, Odd and Even, then each other channel from Ch. 1 up, in that order, and
// each row, picked while every knob of every channel holds a value of its own, gives that knob's value to exactly its
// set's channels, changing no other knob and no setting but DEPTH's, whose Depth in steps and Steps stay in scale go
// with it, as one undo step named after the knob's words and the row, such as "Apply slew rise time to Odd", which Undo
// takes back and Redo gives again.
void checkApplyTo() {
    const int from = 2;
    check(blockKnobWords().size() == (size_t)PolyQuanta::kBlockKnobs, "every knob of a block is checked");
    for (const BlockKnobWords& p : blockKnobWords()) {
        const std::string knob = std::string("channel 3's ") + p.words;
        for (const PanelSet& row : applyToRows(from)) {
            PolyQuanta* m = addedModule();
            setDistinctKnobs(m, from);
            // DEPTH's number is another depth in the other mode, so its Apply to gives its two settings with it
            const bool depth = p.k == K::Depth;
            if (depth) m->settings.channels[from].depthInSteps = m->settings.channels[from].stepsInScale = true;
            const std::vector<float> before = knobValues(m);
            std::vector<float> expected = before;
            for (int c = 0; c < PolyQuanta::kChannels; ++c)
                if (inSet(row, c)) expected[(size_t)knobId(c, p.k)] = before[(size_t)knobId(from, p.k)];
            json_t* settingsBefore = m->dataToJson();
            rack::ui::Menu* menu = knobMenu(m, knobId(from, p.k));
            hi::ui::menu::StayOpenItem* applyTo = knobApplyTo(menu);
            rack::ui::Menu* sub = applyTo ? applyTo->createChildMenu() : nullptr;
            check(sub && textsOf(sub) == namesOf(applyToRows(from)), knob + "'s Apply to offers All, Odd and Even, then each other channel from Ch. 1 up");
            hi::ui::menu::StayOpenItem* item = sub ? itemNamed(sub, row.name) : nullptr;
            if (item) checkOneStep(m, std::string("Apply ") + p.words + " to " + row.name, [item]{ click(item); }, "giving " + knob + " to " + row.name);
            const std::vector<float> after = knobValues(m);
            int wrong = 0;
            std::string first;
            for (int id = 0; id < PolyQuanta::PARAMS_LEN; ++id)
                if (after[(size_t)id] != expected[(size_t)id] && !wrong++)
                    first = "param " + std::to_string(id) + " (" + m->paramQuantities[(size_t)id]->getLabel() + ") holds " +
                            std::to_string(after[(size_t)id]) + ", not " + std::to_string(expected[(size_t)id]);
            check(item && wrong == 0, knob + "'s Apply to \"" + row.name + "\" gives its value to exactly the set's channels and moves no other knob, but " +
                                          std::to_string(wrong) + " params differ: " + first);
            if (depth) {
                bool given = true;
                for (int c = 0; c < PolyQuanta::kChannels; ++c) {
                    hi::dsp::ChannelSettings& s = m->settings.channels[c];
                    given = given && s.depthInSteps == (c == from || inSet(row, c)) && s.stepsInScale == s.depthInSteps;
                    if (c != from) s.depthInSteps = s.stepsInScale = false;   // so the check below sees every other setting
                }
                check(item && given, knob + "'s Apply to \"" + row.name + "\" gives its Depth in steps and Steps stay in scale to exactly the set's channels");
            }
            json_t* settingsAfter = m->dataToJson();
            check(json_equal(settingsBefore, settingsAfter), knob + "'s Apply to \"" + row.name + "\" changes no " + (depth ? "other " : "") + "setting");
            json_decref(settingsBefore); json_decref(settingsAfter);
            delete sub; delete menu; removeModule(m);
        }
    }
}

// "Copy settings to ▸ Ch. 2" in channel 4's display menu is one step named after its item and its row, and Undo puts
// back channel 2's settings, its color and CV color and every knob of its block, each channel's two colors a pair of
// its own (distinctColors).
void checkUndoCopyChannel() {
    PolyQuanta* m = copyModule(3);
    const hi::dsp::ChannelSettings before = m->settings.channels[1];
    const std::vector<float> knobsBefore = knobValues(m);
    const hi::ui::DisplayColors colorsBefore = m->displayColors;
    // Whether channel 2's color picks are channel `c`'s in `colors`
    auto colorsAre = [m](const hi::ui::DisplayColors& colors, int c) {
        return m->displayColors.colors[1] == colors.colors[c] && m->displayColors.cvColors[1] == colors.cvColors[c];
    };
    rack::ui::Menu* menu = displayMenu(m, 3);
    hi::ui::menu::StayOpenItem* copy = itemNamed(menu, "Copy settings to");
    rack::ui::Menu* sub = copy ? copy->createChildMenu() : nullptr;
    hi::ui::menu::StayOpenItem* ch2 = sub ? itemNamed(sub, "Ch. 2") : nullptr;
    if (ch2) {
        checkOneStep(m, copy->getText() + " " + ch2->getText(), [ch2]{ click(ch2); }, "copying channel 4 to channel 2");
        APP->history->undo();
        check(sameChannel(m->settings.channels[1], before) && knobValues(m) == knobsBefore && colorsAre(colorsBefore, 1),
              "Undo puts back channel 2's settings, its colors and every knob of its block");
        APP->history->redo();
        bool knobsCopied = true;
        for (int k = 0; k < PolyQuanta::kBlockKnobs; ++k)
            knobsCopied = knobsCopied && m->params[(size_t)PolyQuanta::blockKnob(1, k).id].getValue() == m->params[(size_t)PolyQuanta::blockKnob(3, k).id].getValue();
        check(sameChannel(m->settings.channels[1], m->settings.channels[3]) && knobsCopied && colorsAre(colorsBefore, 3),
              "Redo copies channel 4's settings, colors and knobs to channel 2 again");
    }
    check(ch2, "channel 4's display menu has Copy settings to ▸ Ch. 2");
    delete sub; delete menu; removeModule(m);
}

// A menu holding the Tuning item, built for the module as the TUNING box builds it, with `importScala` for its import.
rack::ui::Menu* tuningMenuFor(PolyQuanta* m, std::function<void(const hi::ui::menu::RecordStep&)> importScala) {
    rack::ui::Menu* menu = new rack::ui::Menu;
    hi::ui::menu::ModuleScope owner(m);
    menu->addChild(hi::ui::createTuningItem(m->tuning, std::move(importScala)));
    return menu;
}

// The Tuning submenu's Scala import, the shared closing item, which closes the menu, or nullptr.
hi::ui::menu::ClosingItem* scalaImportItem(rack::ui::Menu* tuningSub) {
    for (hi::ui::menu::StayOpenItem* item : itemsOf(tuningSub))
        if (auto* closing = dynamic_cast<hi::ui::menu::ClosingItem*>(item))
            if (closing->getText().find("Scala") != std::string::npos) return closing;
    return nullptr;
}

// The Scala import, the closing item at the end of the Tuning menu, is one step named after the Tuning item and its
// own text without its "…", and Undo puts the tuning back. Only the import is the step, not the file dialog's wait,
// so a knob that moves meanwhile keeps its new value through Undo, and a cancelled or failed import records none. Once
// a change to 19-EDO leaves the imported tuning, which it keeps none of, Undo plays the imported tuning again.
void checkUndoImport() {
    const std::string folder = PQ_SCALA_FILES;
    PolyQuanta* m = addedModule();
    std::string file;
    bool cancel = false;
    rack::engine::Param& knob = m->params[(size_t)knobId(0, K::Step)];
    rack::ui::Menu* menu = tuningMenuFor(m, [m, &file, &cancel, &knob](const hi::ui::menu::RecordStep& record){
        knob.setValue(knob.getValue() + 1.f);                    // a knob moving while the file dialog is open
        if (!cancel) record([m, &file]{ m->importScala(file); });
    });
    hi::ui::menu::StayOpenItem* tuning = itemStarting(menu, "Tuning");
    rack::ui::Menu* sub = tuning ? tuning->createChildMenu() : nullptr;
    hi::ui::menu::ClosingItem* import = sub ? scalaImportItem(sub) : nullptr;
    if (import) {
        file = folder + "/just-major.scl";
        const int done = stepsDone();
        click(import);
        const float moved = knob.getValue();
        const hi::dsp::UnequalTuning imported = m->tuning.settings().unequal;
        const std::string text = import->getText();
        check(stepsDone() == done + 1 && APP->history->getUndoName() == tuning->getText() + " " + text.substr(0, text.rfind("\xE2\x80\xA6")),
              "importing just-major.scl is one step, named after the Tuning item and the import's text without its \"…\", not \"" +
                  APP->history->getUndoName() + "\"");
        APP->history->undo();
        check(m->tuning.settings().tuningMode == hi::dsp::kTuningEdo && m->tuning.settings().edo == 12 && knob.getValue() == moved,
              "Undo puts 12-EDO back after an import, and leaves the knob moved during its dialog");
        APP->history->redo();
        check(m->tuning.settings().tuningMode == hi::dsp::kTuningUnequal && m->tuning.settings().unequal == imported,
              "Redo plays the import again");
        hi::ui::menu::recordChange(hi::ui::menu::MenuModule(m), "Tuning 19-EDO", [m]{ m->tuning.changeTuning(hi::dsp::kTuningEdo, 19, 1.f); });
        APP->history->undo();
        check(m->tuning.settings().tuningMode == hi::dsp::kTuningUnequal && m->tuning.settings().unequal == imported &&
              sameTable(m->tuning.latest(), hi::dsp::tableForSettings(m->tuning.settings())),
              "Undo of a change to 19-EDO plays the imported tuning again, its notes, period and name");
        cancel = true;
        checkNoStep([import]{ click(import); }, "a cancelled import, during whose dialog a knob moves,");
        cancel = false;
        file = folder + "/descending.scl";
        checkNoStep([import]{ click(import); }, "an import that fails");
    }
    check(import, "the Tuning menu has the Scala import");
    delete sub; delete menu; removeModule(m);
}

// A step's name: a submenu row's is the text of the item it was opened from and its own, such as "Tuning EDO 31
// (38.71¢)", where an EDO in "31-60" leaves that part of the list out. An item that changes nothing records no step:
// STRENGTH's "Apply to ▸ All" in a new module, whose every channel is at 100% already.
void checkUndoStepNames() {
    PolyQuanta* m = addedModule();
    rack::ui::Menu* menu = knobMenu(m, knobId(2, K::Strength));
    hi::ui::menu::StayOpenItem* applyTo = knobApplyTo(menu);
    rack::ui::Menu* applySub = applyTo ? applyTo->createChildMenu() : nullptr;
    hi::ui::menu::StayOpenItem* all = applySub ? itemNamed(applySub, "All") : nullptr;
    if (all) checkNoStep([all]{ click(all); }, "giving channel 3's strength to every channel, each at 100% already,");
    check(all, "channel 3's STRENGTH offers Apply to ▸ All");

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
    delete applySub; delete menu; removeModule(m);
}

// A menu holding the Scale item, built for the module as the SCALE box builds it.
rack::ui::Menu* scaleMenuFor(PolyQuanta* m) {
    rack::ui::Menu* menu = new rack::ui::Menu;
    hi::ui::menu::ModuleScope owner(m);
    menu->addChild(hi::ui::createScaleItem(m->tuning));
    return menu;
}

// The Scale menu's "MOS scales ▸" in the tuning `m` plays, opened as the SCALE box opens it, or nullptr when it has none,
// with every menu it opened, to delete.
struct MosMenu {
    rack::ui::Menu* menu = nullptr;
    rack::ui::Menu* scaleSub = nullptr;
    rack::ui::Menu* mosSub = nullptr;
    hi::ui::menu::StayOpenItem* scale = nullptr;
    ~MosMenu() { delete mosSub; delete scaleSub; delete menu; }
};
void openMosMenu(PolyQuanta* m, MosMenu& out) {
    out.menu = scaleMenuFor(m);
    out.scale = itemStarting(out.menu, "Scale");
    out.scaleSub = out.scale ? out.scale->createChildMenu() : nullptr;
    hi::ui::menu::StayOpenItem* mos = out.scaleSub ? itemNamed(out.scaleSub, "MOS scales") : nullptr;
    out.mosSub = mos ? mos->createChildMenu() : nullptr;
}

// What the Scale menu's rows that group picks show (Menus stay open): the named scales' row's value, "MOS scales ▸"'s,
// each "MOS N ▸"'s by its size, and each generator row of size `notes` by its text, ticked or not.
struct ScaleRowsShown {
    std::string named, mos;
    std::map<std::string, std::string> sizes;
    std::map<std::string, bool> generators;
};
ScaleRowsShown scaleRowsShown(PolyQuanta* m, rack::ui::Menu* scaleSub, rack::ui::Menu* mosSub, int notes) {
    ScaleRowsShown out;
    if (hi::ui::menu::StayOpenItem* named = itemNamed(scaleSub, m->tuning.presetScales().label)) out.named = named->getRightText();
    if (hi::ui::menu::StayOpenItem* mos = itemNamed(scaleSub, "MOS scales")) out.mos = mos->getRightText();
    for (hi::ui::menu::StayOpenItem* size : itemsOf(mosSub)) {
        out.sizes[size->getText()] = size->getRightText();
        if (size->getText() != "MOS " + std::to_string(notes)) continue;
        rack::ui::Menu* gens = size->createChildMenu();
        for (hi::ui::menu::StayOpenItem* gen : itemsOf(gens)) out.generators[gen->getText()] = gen->isChecked && gen->isChecked();
        delete gens;
    }
    return out;
}

// Each "MOS N ▸" but `except` shows nothing, and each generator row but `ticked` has no tick.
bool othersBlank(const ScaleRowsShown& shown, const std::string& except, const std::string& ticked) {
    for (const auto& size : shown.sizes) if (size.first != except && !size.second.empty()) return false;
    for (const auto& gen : shown.generators) if (gen.first != ticked && gen.second) return false;
    return true;
}

// The Scale menu's "MOS scales ▸" (MOS scales): a row for each size the tuning offers, each size's generator rows from
// the smallest generator with their sizes and intervals on the right, and each scale's modes, brightest first, 5L 2s's
// with their church names, in 12-EDO, 31-EDO and Bohlen-Pierce, and no item in 5-EDO or an unequal tuning. A mode's pick
// is one undo step named after its path, which plays the mode from the root and ticks its row alone. The rows that group
// picks show the pick playing inside them and nothing otherwise (Menus stay open): the named scales' row its name,
// "MOS scales ▸" the MOS's label, its size its label's rest, and its generator row a tick. The Scale item, as the SCALE
// box, shows a named scale by its name alone, a custom MOS by its label, one the menu lists or not, and any other scale
// as "Custom" (MOS detection).
void checkMosScalesMenu() {
    PolyQuanta* m = addedModule();
    m->tuning.changeTuning(hi::dsp::kTuningEdo, 12, 1.f);
    m->tuning.setRoot(2);
    m->tuning.setScaleMask(hi::music::mask::full(12));
    {
        MosMenu twelve;
        openMosMenu(m, twelve);
        check(twelve.mosSub && textsOf(twelve.mosSub) == std::vector<std::string>({"MOS 5", "MOS 7"}),
              "12-EDO's MOS scales offer MOS 5 and MOS 7");
        hi::ui::menu::StayOpenItem* mos7 = twelve.mosSub ? itemNamed(twelve.mosSub, "MOS 7") : nullptr;
        rack::ui::Menu* mos7Sub = mos7 ? mos7->createChildMenu() : nullptr;
        check(mos7Sub && textsOf(mos7Sub) == std::vector<std::string>({"gen 7\\12 · 5L 2s"}) &&
              rightTextsOf(mos7Sub) == std::vector<std::string>({"700.00¢ ≈ 3/2"}),
              "12-EDO's MOS 7 holds 5L 2s from the fifth, 700.00¢ ≈ 3/2");
        ScaleRowsShown shown = scaleRowsShown(m, twelve.scaleSub, twelve.mosSub, 7);
        check(!m->tuning.mos() && m->tuning.playingPreset() && shown.named == twelve.scale->getRightText() && shown.mos.empty() &&
              othersBlank(shown, "", ""), "12-EDO's Chromatic shows on the named scales' row, and no MOS row shows anything");
        hi::ui::menu::StayOpenItem* diatonic = mos7Sub ? itemNamed(mos7Sub, "gen 7\\12 · 5L 2s") : nullptr;
        rack::ui::Menu* modes = diatonic ? diatonic->createChildMenu() : nullptr;
        check(modes && textsOf(modes) == std::vector<std::string>({"6|0  LLLsLLs", "5|1  LLsLLLs", "4|2  LLsLLsL", "3|3  LsLLLsL",
                                                                    "2|4  LsLLsLL", "1|5  sLLLsLL", "0|6  sLLsLLL"}) &&
              rightTextsOf(modes) == std::vector<std::string>({"Lydian", "Ionian", "Mixolydian", "Dorian", "Aeolian", "Phrygian", "Locrian"}),
              "12-EDO's 5L 2s lists its seven modes, brightest first, with their church names");
        hi::ui::menu::StayOpenItem* dorian = modes ? itemNamed(modes, "3|3  LsLLLsL") : nullptr;
        if (dorian) {
            checkOneStep(m, "Scale MOS scales MOS 7 gen 7\\12 · 5L 2s 3|3  LsLLLsL", [dorian]{ click(dorian); },
                         "picking 12-EDO's Dorian from MOS scales");
            std::vector<int> allowed;
            for (int s = 0; s < 12; ++s) if (m->tuning.latest().allowed[(size_t)s]) allowed.push_back(s);
            check(m->tuning.settings().rootNote == 2 && allowed == std::vector<int>({0, 2, 4, 5, 7, 9, 11}),
                  "Dorian on D plays D Dorian, the root left on D");
            int ticked = 0;
            for (hi::ui::menu::StayOpenItem* row : itemsOf(modes)) ticked += row->isChecked && row->isChecked();
            check(dorian->isChecked && dorian->isChecked() && ticked == 1, "the Dorian row alone is ticked");
            check(twelve.scale->getRightText() == "Dorian", "the Scale item names Dorian alone, a named scale, not \"" +
                  twelve.scale->getRightText() + "\"");
            shown = scaleRowsShown(m, twelve.scaleSub, twelve.mosSub, 7);
            check(shown.named == "Dorian" && shown.mos == "MOS 7 · gen 7\\12 · 5L 2s · 3|3 Dorian" &&
                  shown.sizes["MOS 7"] == "gen 7\\12 · 5L 2s · 3|3 Dorian" && shown.generators["gen 7\\12 · 5L 2s"] &&
                  othersBlank(shown, "MOS 7", "gen 7\\12 · 5L 2s"),
                  "with 12-EDO's Dorian playing, the named scales' row shows Dorian, MOS scales its label, MOS 7 its rest, its "
                  "generator row a tick, and MOS 5 nothing, not \"" + shown.mos + "\"");
        }
        check(dorian, "12-EDO's 5L 2s offers Dorian");
        delete modes; delete mos7Sub;
    }

    m->tuning.changeTuning(hi::dsp::kTuningEdo, 31, 1.f);
    {
        MosMenu thirtyOne;
        openMosMenu(m, thirtyOne);
        check(thirtyOne.mosSub && textsOf(thirtyOne.mosSub) == std::vector<std::string>({"MOS 4", "MOS 5", "MOS 6", "MOS 7", "MOS 8",
              "MOS 9", "MOS 10", "MOS 11", "MOS 12", "MOS 13", "MOS 14", "MOS 15", "MOS 16", "MOS 17", "MOS 19", "MOS 21", "MOS 22",
              "MOS 23", "MOS 24"}), "31-EDO's MOS scales offer its sizes from 4 to 24, but 18 and 20");
        hi::ui::menu::StayOpenItem* mos7 = thirtyOne.mosSub ? itemNamed(thirtyOne.mosSub, "MOS 7") : nullptr;
        rack::ui::Menu* mos7Sub = mos7 ? mos7->createChildMenu() : nullptr;
        check(mos7Sub && textsOf(mos7Sub) == std::vector<std::string>({"gen 28\\31 · 1L 6s", "gen 5\\31 · 6L 1s", "gen 9\\31 · 3L 4s",
                                                                       "gen 18\\31 · 5L 2s"}) &&
              rightTextsOf(mos7Sub) == std::vector<std::string>({"1083.87¢ ≈ 28/15", "193.55¢ ≈ 9/8", "348.39¢ ≈ 11/9", "696.77¢ ≈ 3/2"}),
              "31-EDO's MOS 7 holds four scales from the smallest generator, meantone's 5L 2s last, 696.77¢ ≈ 3/2");
        hi::ui::menu::StayOpenItem* meantone = mos7Sub ? itemNamed(mos7Sub, "gen 18\\31 · 5L 2s") : nullptr;
        rack::ui::Menu* modes = meantone ? meantone->createChildMenu() : nullptr;
        hi::ui::menu::StayOpenItem* dorian = modes ? itemNamed(modes, "3|3  LsLLLsL") : nullptr;
        if (dorian) click(dorian);
        ScaleRowsShown shown = scaleRowsShown(m, thirtyOne.scaleSub, thirtyOne.mosSub, 7);
        check(dorian && !m->tuning.playingPreset() && thirtyOne.scale->getRightText() == "MOS 7 · gen 18\\31 · 5L 2s · 3|3 Dorian" &&
              shown.named.empty() && shown.mos == "MOS 7 · gen 18\\31 · 5L 2s · 3|3 Dorian" &&
              shown.sizes["MOS 7"] == "gen 18\\31 · 5L 2s · 3|3 Dorian" && shown.generators["gen 18\\31 · 5L 2s"] &&
              othersBlank(shown, "MOS 7", "gen 18\\31 · 5L 2s"),
              "31-EDO's meantone Dorian, a custom scale, shows its MOS label in the Scale item and MOS scales, its rest on MOS 7 "
              "and a tick on its generator row alone, and nothing on the named scales' row, not \"" + thirtyOne.scale->getRightText() + "\"");
        // A MOS of 3 notes, which the menu doesn't list, shows on the Scale item alone
        m->tuning.setScaleMask(hi::music::mask::fromSteps({0, 1, 2}, 31));
        shown = scaleRowsShown(m, thirtyOne.scaleSub, thirtyOne.mosSub, 7);
        check(!m->tuning.playingPreset() && thirtyOne.scale->getRightText() == "MOS 3 · gen 30\\31 · 1L 2s · 0|2" && shown.named.empty() &&
              shown.mos.empty() && othersBlank(shown, "", ""),
              "31-EDO's three steps from the root show their MOS label, 1L 2s, on the Scale item alone, not \"" +
              thirtyOne.scale->getRightText() + "\"");
        // A custom scale that is no MOS, of three step sizes
        m->tuning.setScaleMask(hi::music::mask::fromSteps({0, 1, 3}, 31));
        shown = scaleRowsShown(m, thirtyOne.scaleSub, thirtyOne.mosSub, 7);
        check(!m->tuning.playingPreset() && !m->tuning.mos() && thirtyOne.scale->getRightText() == "Custom" && shown.named.empty() &&
              shown.mos.empty() && othersBlank(shown, "", ""), "31-EDO's custom scale of three step sizes reads Custom, and no row shows it");
        delete modes; delete mos7Sub;
    }

    const hi::music::NonOctavePreset& bp = nonOctavePreset("Bohlen-Pierce");
    m->tuning.changeTuning(hi::dsp::kTuningNonOctave, bp.steps, bp.periodOct);
    {
        MosMenu tritave;
        openMosMenu(m, tritave);
        check(tritave.mosSub && textsOf(tritave.mosSub) == std::vector<std::string>({"MOS 4", "MOS 5", "MOS 6", "MOS 7", "MOS 8", "MOS 9"}),
              "Bohlen-Pierce's MOS scales offer MOS 4 to MOS 9");
        hi::ui::menu::StayOpenItem* mos4 = tritave.mosSub ? itemNamed(tritave.mosSub, "MOS 4") : nullptr;
        rack::ui::Menu* mos4Sub = mos4 ? mos4->createChildMenu() : nullptr;
        check(mos4Sub && textsOf(mos4Sub) == std::vector<std::string>({"gen 11\\13 · 1L 3s", "gen 10\\13 · 1L 3s"}) &&
              rightTextsOf(mos4Sub) == std::vector<std::string>({"292.61¢ ≈ 6/5", "438.91¢ ≈ 9/7"}),
              "Bohlen-Pierce's 1L 3s rows name their smaller generators, nearer an interval than their bright ones");
        hi::ui::menu::StayOpenItem* mos9 = tritave.mosSub ? itemNamed(tritave.mosSub, "MOS 9") : nullptr;
        rack::ui::Menu* mos9Sub = mos9 ? mos9->createChildMenu() : nullptr;
        check(mos9Sub && textsOf(mos9Sub) == std::vector<std::string>({"gen 3\\13 · 4L 5s"}) &&
              rightTextsOf(mos9Sub) == std::vector<std::string>({"438.91¢ ≈ 9/7"}),
              "Bohlen-Pierce's MOS 9 holds the Lambda's 4L 5s from 3 steps, 438.91¢ ≈ 9/7");
        delete mos9Sub; delete mos4Sub;
    }

    m->tuning.changeTuning(hi::dsp::kTuningEdo, 5, 1.f);
    {
        MosMenu five;
        openMosMenu(m, five);
        check(five.scaleSub && !itemNamed(five.scaleSub, "MOS scales"), "5-EDO's Scale menu has no MOS scales");
    }
    m->tuning.changeToUnequal(builtIn("5-limit just"));
    {
        MosMenu just;
        openMosMenu(m, just);
        check(just.scaleSub && !itemNamed(just.scaleSub, "MOS scales"), "5-limit just's Scale menu has no MOS scales");
    }
    removeModule(m);
}

// A TIME knob of the slew row, by name, with its direction, the name its slew options' undo steps start with, and the
// word their "Apply to ▸" steps name it by.
struct SlewTime { int k; const char* name; hi::dsp::SlewDirection d; const char* way; const char* word; };
const SlewTime kSlewTimes[] = {{K::RiseTime, "RISE TIME", hi::dsp::kRise, "Rise", "rise"},
                               {K::FallTime, "FALL TIME", hi::dsp::kFall, "Fall", "fall"}};

// Each TIME knob's menu holds its own direction's slew options (Slew options): RISE TIME's "Slew options" section offers
// "Every note" and "Constant time", ticked as channel 6's rise has them, a new module's off and on, each click flipping
// only channel 6's rise option and its tick, leaving its fall's and every other channel's, as one undo step named after
// the direction and the item, "Rise Every note" or "Rise Constant time"; and FALL TIME's the same for the fall, "Fall
// Every note" and "Fall Constant time". "Every note" in each is greyed with its reason, "Needs Slew → Quantize", while
// the signal chain is Quantize → Slew, following a change of chain while the menu is open. No other knob's menu holds
// slew options.
void checkSlewOptionItems() {
    const int ch = 5;
    struct Option { const char* text; bool (hi::dsp::ChannelSettings::* field)[hi::dsp::kSlewDirections]; bool byDefault; };
    const Option options[] = {{"Every note", &hi::dsp::ChannelSettings::everyNote, false},
                              {"Constant time", &hi::dsp::ChannelSettings::constantTime, true}};
    for (const SlewTime& t : kSlewTimes) {
        const std::string knob = std::string("channel 6's ") + t.name;
        for (const Option& o : options) {
            PolyQuanta* m = addedModule();
            const std::string what = knob + "'s \"" + o.text + "\"";
            bool defaults = true;
            for (int c = 0; c < PolyQuanta::kChannels; ++c)
                for (int d = 0; d < hi::dsp::kSlewDirections; ++d) defaults = defaults && (m->settings.channels[c].*o.field)[d] == o.byDefault;
            rack::ui::Menu* menu = knobMenu(m, knobId(ch, t.k));
            hi::ui::menu::StayOpenItem* item = itemInSection(menu, "Slew options", o.text);
            if (item) item->refresh();
            check(defaults && item && item->isChecked() == o.byDefault,
                  std::string("a new module has every channel's ") + o.text + (o.byDefault ? " on" : " off") + " both ways, and " + what + " shows it");
            if (item) checkOneStep(m, std::string(t.way) + " " + o.text, [item]{ click(item); }, "flipping " + what);
            bool only = true;
            for (int c = 0; c < PolyQuanta::kChannels; ++c)
                for (int d = 0; d < hi::dsp::kSlewDirections; ++d)
                    only = only && (m->settings.channels[c].*o.field)[d] == (c == ch && d == t.d ? !o.byDefault : o.byDefault);
            if (item) item->refresh();
            check(item && only && item->isChecked() == !o.byDefault, what + " flips only channel 6's " + t.word + "'s, and its tick");
            if (item) click(item);
            check(item && (m->settings.channels[ch].*o.field)[t.d] == o.byDefault, what + " flips it back");
            delete menu; removeModule(m);
        }
        PolyQuanta* m = addedModule();
        m->settings.quantizer.position = hi::dsp::QuantizerSettings::Pre;
        rack::ui::Menu* menu = knobMenu(m, knobId(ch, t.k));
        hi::ui::menu::StayOpenItem* every = itemInSection(menu, "Slew options", "Every note");
        hi::ui::menu::StayOpenItem* constant = itemInSection(menu, "Slew options", "Constant time");
        if (every && constant) {
            every->refresh(); constant->refresh();
            check(every->disabled && every->rightText == hi::ui::kEveryNoteReason, "in Quantize → Slew, " + knob + "'s Every note is greyed with its reason");
            check(!constant->disabled, "in Quantize → Slew, " + knob + "'s Constant time is not greyed");
            m->settings.quantizer.position = hi::dsp::QuantizerSettings::Post;
            every->refresh();
            check(!every->disabled && every->rightText.empty(),
                  "switched to Slew → Quantize while the menu is open, " + knob + "'s Every note is no longer greyed");
        }
        check(every && constant, knob + "'s menu has Every note and Constant time in its Slew options section");
        delete menu; removeModule(m);
    }
    PolyQuanta* m = addedModule();
    for (int k = 0; k < PolyQuanta::kBlockKnobs; ++k) {
        if (k == K::RiseTime || k == K::FallTime) continue;
        rack::ui::Menu* menu = knobMenu(m, knobId(ch, k));
        bool section = false;
        for (rack::widget::Widget* w : menu->children)
            if (auto* label = dynamic_cast<rack::ui::MenuLabel*>(w)) section = section || label->text == "Slew options";
        check(!section && !itemNamed(menu, "Every note") && !itemNamed(menu, "Constant time"),
              std::string("channel 6's ") + PolyQuanta::blockKnob(ch, k).label + " holds no slew options");
        delete menu;
    }
    removeModule(m);
}

// Each TIME knob's slew options' "Apply to ▸", in channel 4's RISE TIME and FALL TIME menus, offers the rows of every
// "Apply to ▸", and each row gives both of channel 4's options in the knob's own direction, Every note and Constant
// time, and neither of the other direction's, to exactly its set's channels, leaving each other channel's as they were;
// it's one undo step named after the direction, "Apply rise slew options to Odd" or "Apply fall slew options to Odd".
void checkSlewSectionApplyTo() {
    const int from = 3;
    for (const SlewTime& t : kSlewTimes) {
        const std::string section = std::string("channel 4's ") + t.word + " slew options' Apply to";
        for (const PanelSet& row : applyToRows(from)) {
            PolyQuanta* m = addedModule();
            for (int c = 0; c < PolyQuanta::kChannels; ++c) {
                for (int d = 0; d < hi::dsp::kSlewDirections; ++d) {
                    m->settings.channels[c].everyNote[d] = c == from;      // channel 4 the other way round from the rest,
                    m->settings.channels[c].constantTime[d] = c != from;   // both ways, so a swapped or missing option shows
                }
            }
            rack::ui::Menu* menu = knobMenu(m, knobId(from, t.k));
            hi::ui::menu::StayOpenItem* applyTo = itemInSection(menu, "Slew options", "Apply to");
            rack::ui::Menu* sub = applyTo ? applyTo->createChildMenu() : nullptr;
            check(sub && textsOf(sub) == namesOf(applyToRows(from)), section + " offers All, Odd and Even, then each other channel");
            hi::ui::menu::StayOpenItem* item = sub ? itemNamed(sub, row.name) : nullptr;
            if (item)
                checkOneStep(m, std::string("Apply ") + t.word + " slew options to " + row.name, [item]{ click(item); },
                             std::string("giving channel 4's ") + t.word + " slew options to " + row.name);
            for (int c = 0; c < PolyQuanta::kChannels; ++c) {
                bool right = true;
                for (int d = 0; d < hi::dsp::kSlewDirections; ++d) {
                    const bool given = c == from || (d == t.d && inSet(row, c));
                    const hi::dsp::ChannelSettings& s = m->settings.channels[c];
                    right = right && s.everyNote[d] == given && s.constantTime[d] == !given;
                }
                check(item && right, section + " \"" + row.name + "\" " + (inSet(row, c) ? "gives" : "doesn't give") + " channel 4's " + t.word +
                                         " options, and neither of the other direction's, to channel " + std::to_string(c + 1));
            }
            delete sub; delete menu; removeModule(m);
        }
    }
}

// DEPTH's depth items (Vibrato): a new module has every channel's Depth in steps and Steps stay in scale off, and
// channel 6's DEPTH menu shows them right after its "Apply to ▸", Steps stay in scale greyed with its reason. Turning
// Depth in steps on is one undo step, "Depth in steps", that ticks it, converts the knob's 20 cents to the 12-EDO step's
// nearest eighth, 0.25 steps, and leaves every other channel as it was, so Undo puts back both; it un-greys Steps stay
// in scale, whose flip is one step of its own on channel 6 alone. DEPTH's reset, a double-click's or its Initialize's,
// gives 0.25 steps while Depth in steps is on, and 20 cents while it's off. Off again, 0.25 steps read 25 cents. The
// module's Initialize gives 20 cents whatever the mode (checkInitialize). In Bohlen-Pierce,
// whose average step is 146.3 cents, 1 step converts to that. No other knob's menu holds the items.
void checkDepthItems() {
    const int ch = 5;
    const int id = knobId(ch, K::Depth);
    PolyQuanta* m = addedModule();
    bool off = true;
    for (int c = 0; c < PolyQuanta::kChannels; ++c) off = off && !m->settings.channels[c].depthInSteps && !m->settings.channels[c].stepsInScale;
    check(off, "a new module has every channel's Depth in steps and Steps stay in scale off");
    rack::ui::Menu* menu = knobMenu(m, id);
    std::vector<std::string> texts;
    for (rack::widget::Widget* w : menu->children)
        if (auto* item = dynamic_cast<hi::ui::menu::StayOpenItem*>(w)) texts.push_back(item->getText());
    check(texts == std::vector<std::string>({"Apply to", "Depth in steps", "Steps stay in scale"}),
          "channel 6's DEPTH menu shows Apply to, then Depth in steps and Steps stay in scale");
    hi::ui::menu::StayOpenItem* steps = itemNamed(menu, "Depth in steps");
    hi::ui::menu::StayOpenItem* scale = itemNamed(menu, "Steps stay in scale");
    if (steps && scale) {
        steps->refresh(); scale->refresh();
        check(!steps->isChecked() && !steps->disabled, "Depth in steps shows unticked");
        check(scale->disabled && scale->rightText == hi::ui::kStepsInScaleReason && !scale->isChecked(),
              "Steps stay in scale is greyed with its reason while Depth in steps is off");
        rack::engine::ParamQuantity* q = m->paramQuantities[(size_t)id];
        const std::vector<float> knobsBefore = knobValues(m);
        checkOneStep(m, "Depth in steps", [steps]{ click(steps); }, "turning on channel 6's Depth in steps");
        steps->refresh(); scale->refresh();
        std::vector<float> expected = knobsBefore;
        expected[(size_t)id] = hi::dsp::depthStepsTurn(0.25f);
        bool others = true;
        for (int c = 0; c < PolyQuanta::kChannels; ++c)
            if (c != ch) others = others && !m->settings.channels[c].depthInSteps;
        check(steps->isChecked() && m->settings.channels[ch].depthInSteps && others, "Depth in steps ticks and turns on channel 6's alone");
        check(knobValues(m) == expected && q->getDisplayValueString() == "0.25" && q->getUnit() == " st",
              "and converts its 20 cents to 0.25 steps, moving no other knob: reads \"" + q->getDisplayValueString() + q->getUnit() + "\"");
        check(!scale->disabled && scale->rightText.empty(), "Depth in steps on un-greys Steps stay in scale");
        m->params[(size_t)id].setValue(1.f);
        q->reset();                                                 // what a double-click and its Initialize do
        check(m->params[(size_t)id].getValue() == hi::dsp::depthStepsTurn(hi::dsp::kDefaultDepthSteps) && q->getDisplayValueString() == "0.25",
              "with Depth in steps on, DEPTH's reset gives 0.25 steps: reads \"" + q->getDisplayValueString() + q->getUnit() + "\"");
        m->params[(size_t)id].setValue(hi::dsp::depthStepsTurn(0.25f));
        checkOneStep(m, "Steps stay in scale", [scale]{ click(scale); }, "turning on channel 6's Steps stay in scale");
        bool scaleOnly = true;
        for (int c = 0; c < PolyQuanta::kChannels; ++c) scaleOnly = scaleOnly && m->settings.channels[c].stepsInScale == (c == ch);
        check(scaleOnly, "Steps stay in scale turns on channel 6's alone");
        click(steps);
        check(!m->settings.channels[ch].depthInSteps && q->getDisplayValueString() == "25" && q->getUnit() == "¢",
              "Depth in steps off again reads 0.25 steps as \"" + q->getDisplayValueString() + q->getUnit() + "\", 25 cents");
        q->reset();
        check(m->params[(size_t)id].getValue() == q->defaultValue && q->getDisplayValueString() == "20",
              "with Depth in steps off, DEPTH's reset gives 20 cents: reads \"" + q->getDisplayValueString() + q->getUnit() + "\"");
        knobs::bohlenPierce(*m);
        m->params[(size_t)id].setValue(hi::dsp::depthCentsTurn(0.f));
        click(steps);
        m->params[(size_t)id].setValue(hi::dsp::depthStepsTurn(1.f));
        click(steps);
        check(q->getDisplayValueString() == "146.3" && q->getUnit() == "¢",
              "in Bohlen-Pierce, 1 step converts to its average step, 146.3 cents: reads \"" + q->getDisplayValueString() + q->getUnit() + "\"");
    }
    check(steps && scale, "channel 6's DEPTH menu has Depth in steps and Steps stay in scale");
    delete menu;
    for (int k = 0; k < PolyQuanta::kBlockKnobs; ++k) {
        if (k == K::Depth) continue;
        rack::ui::Menu* other = knobMenu(m, knobId(ch, k));
        check(!itemNamed(other, "Depth in steps") && !itemNamed(other, "Steps stay in scale"),
              std::string("channel 6's ") + PolyQuanta::blockKnob(ch, k).label + " holds no depth items");
        delete other;
    }
    removeModule(m);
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

// Channel 3's Change gate Length slider, in its display menu, driven through Rack's drag events: a drag, however many
// moves it makes and whatever its mouse button, is one step named "Change gate length"; a click without a move records
// none; and a double-click's reset to 200 ms, exactly, is one.
void checkUndoSliderDrag() {
    PolyQuanta* m = addedModule();
    rack::ui::Menu* menu = displayMenu(m, 2);
    hi::ui::menu::MenuSlider* length = sliderLabelled(menu, "Length");
    if (length) {
        const std::string name = "Change gate length";
        float& sec = m->settings.channels[2].changeGateSec;
        checkOneStep(m, name, [length]{ dragSlider(length, GLFW_MOUSE_BUTTON_LEFT, 5, 20.f); }, "a drag of channel 3's gate Length slider");
        const float dragged = sec;
        APP->history->undo();
        check(dragged != 0.2f && sec == 0.2f, "one Undo takes back the whole drag");
        APP->history->redo();
        checkOneStep(m, name, [length]{ dragSlider(length, GLFW_MOUSE_BUTTON_RIGHT, 5, -20.f); },
                     "a right-button drag of channel 3's gate Length slider");
        checkNoStep([length]{ dragSlider(length, GLFW_MOUSE_BUTTON_LEFT, 0, 0.f); }, "a click on the gate Length slider without a move");
        checkOneStep(m, name, [length]{ doubleClickSlider(length); }, "a double-click on the gate Length slider");
        check(sec == 0.2f, "a double-click on the gate Length slider resets it to exactly 200 ms");
    }
    check(length, "channel 3's display menu has the gate Length slider");
    delete menu; removeModule(m);
}

// Channel 4's display menu holds its Change gate section after Rack's text items and before "Copy settings to ▸",
// which comes just before the menu's last item, the channel's Initialize (Change gates, Copy a channel): the section's label, its Length slider and its "Apply to ▸". The slider is a log
// taper from 1 ms at its left end to 2 s at its right, each tenfold of time a third of 3.3 tenfolds, so 10 ms and
// 100 ms sit at 30% and 61% of its way, and a new channel's 200 ms at 70%, reading "200" in " ms". Its "Apply to ▸ Odd"
// gives channel 4's length to channels 1, 3, 5 and 7 alone, as one step named "Apply change gate length to Odd".
void checkChangeGateMenu() {
    PolyQuanta* m = addedModule();
    rack::ui::Menu* menu = displayMenu(m, 3);
    int at = 0, selectAll = -1, label = -1, slider = -1, applyTo = -1, copy = -1;
    for (rack::widget::Widget* w : menu->children) {
        if (auto* l = dynamic_cast<rack::ui::MenuLabel*>(w)) { if (l->text == "Change gate") label = at; }
        else if (auto* sl = dynamic_cast<hi::ui::menu::MenuSlider*>(w)) { if (sl->quantity->getLabel() == "Length") slider = at; }
        else if (auto* item = dynamic_cast<hi::ui::menu::StayOpenItem*>(w)) {
            if (item->getText() == "Apply to") applyTo = at;
            if (item->getText() == "Copy settings to") copy = at;
        }
        else if (auto* item = dynamic_cast<rack::ui::MenuItem*>(w)) { if (item->text == "Select all") selectAll = at; }
        ++at;
    }
    check(selectAll >= 0 && selectAll < label && label < slider && slider < applyTo && applyTo < copy,
          "the Change gate section's label, Length and Apply to sit after Select all and before Copy settings to");
    check(copy == (int)menu->children.size() - 2, "Copy settings to comes just before the menu's last item, Initialize");

    hi::ui::menu::MenuSlider* length = sliderLabelled(menu, "Length");
    float& sec = m->settings.channels[3].changeGateSec;
    if (length) {
        rack::Quantity* q = length->quantity;
        check(sec == 0.2f && std::fabs(q->getValue() - 0.69697f) < 1e-4f && q->getDisplayValueString() == "200" && q->getUnit() == " ms",
              "a new channel's gate Length is 200 ms, at 70% of the slider: " + q->getDisplayValueString() + q->getUnit());
        q->setValue(0.f);
        const float left = sec;
        q->setValue(1.f);
        const float right = sec;
        check(left == 1e-3f && std::fabs(right - 2.f) < 1e-6f, "the slider runs from 1 ms to 2 s: " + std::to_string(left) + " to " + std::to_string(right));
        q->setValue(0.30293f);
        const float ten = sec;
        q->setValue(0.60586f);
        const float hundred = sec;
        check(std::fabs(ten - 0.01f) < 1e-5f && std::fabs(hundred - 0.1f) < 1e-4f, "10 ms and 100 ms sit at 30% and 61% of the slider");
        sec = 0.75f;
        check(q->getDisplayValueString() == "750" && q->getUnit() == " ms", "750 ms reads 750 in ms");
        sec = 1.5f;
        check(q->getDisplayValueString() == "1.5" && q->getUnit() == " s", "1.5 s reads 1.5 in s");
    }
    check(length, "channel 4's display menu has the gate Length slider");

    sec = 0.05f;
    hi::ui::menu::StayOpenItem* apply = itemInSection(menu, "Change gate", "Apply to");
    rack::ui::Menu* sub = apply ? apply->createChildMenu() : nullptr;
    hi::ui::menu::StayOpenItem* odd = sub ? itemNamed(sub, "Odd") : nullptr;
    if (odd) {
        checkOneStep(m, "Apply change gate length to Odd", [odd]{ click(odd); }, "giving channel 4's gate length to the odd channels");
        bool right = true;
        for (int c = 0; c < PolyQuanta::kChannels; ++c)
            right = right && m->settings.channels[c].changeGateSec == (c % 2 == 0 || c == 3 ? 0.05f : 0.2f);
        check(right, "Apply to Odd gives channel 4's 50 ms to channels 1, 3, 5 and 7 alone");
    }
    check(odd, "the Change gate section's Apply to offers Odd");
    delete sub; delete menu; removeModule(m);
}

// Once the engine no longer has the module, as after Undo takes back its add while its menu is open, its menus' items
// neither read nor change it: an item stays disabled with what it last showed, whatever the module's memory now holds,
// and a click changes nothing and records no step; a submenu no longer opens; a slider lets go of its quantity, so a
// drag changes nothing; and the Scala import does nothing. The module itself is kept, so a change would show.
void checkGoneModuleMenus() {
    PolyQuanta* m = addedModule();
    rack::ui::Menu* menu = knobMenu(m, knobId(2, K::RiseTime));
    rack::ui::Menu* boxMenu = displayMenu(m, 2);
    hi::ui::menu::MenuSlider* length = sliderLabelled(boxMenu, "Length");
    hi::ui::menu::StayOpenItem* constant = itemInSection(menu, "Slew options", "Constant time");
    hi::ui::menu::StayOpenItem* applyTo = knobApplyTo(menu);
    hi::ui::menu::StayOpenItem* optionsApplyTo = itemInSection(menu, "Slew options", "Apply to");
    rack::ui::Menu* tuningMenu = tuningMenuFor(m, [m](const hi::ui::menu::RecordStep& record){
        record([m]{ m->importScala(std::string(PQ_SCALA_FILES) + "/just-major.scl"); });
    });
    hi::ui::menu::StayOpenItem* tuning = itemStarting(tuningMenu, "Tuning");
    rack::ui::Menu* tuningSub = tuning ? tuning->createChildMenu() : nullptr;
    hi::ui::menu::ClosingItem* import = tuningSub ? scalaImportItem(tuningSub) : nullptr;
    if (constant && applyTo && optionsApplyTo && length && import) {
        bool& held = m->settings.channels[2].constantTime[hi::dsp::kRise];
        constant->refresh();
        const std::string shown = constant->rightText;
        APP->engine->removeModule(m);
        held = !held;                                              // what the module's memory might hold once freed
        constant->refresh();
        check(constant->disabled && constant->rightText == shown, "once its module is gone, an item is disabled and keeps what it showed, reading nothing");
        held = !held;

        json_t* before = APP->engine->moduleToJson(m);
        const int done = stepsDone();
        click(constant);
        length->step();
        check(!length->quantity, "once its module is gone, a slider lets go of its quantity");
        dragSlider(length, GLFW_MOUSE_BUTTON_LEFT, 5, 20.f);
        doubleClickSlider(length);
        for (hi::ui::menu::StayOpenItem* parent : {applyTo, optionsApplyTo}) {
            rack::ui::Menu* sub = parent->createChildMenu();
            check(!sub, "once its module is gone, a submenu no longer opens");
            delete sub;
        }
        click(import);
        json_t* after = APP->engine->moduleToJson(m);
        check(json_equal(after, before) && stepsDone() == done,
              "once its module is gone, a click, a slider's drag and the Scala import change nothing and record no step");
        json_decref(before); json_decref(after);
    } else {
        check(false, "channel 3's RISE TIME menu has its Apply to and its slew options' Constant time and Apply to, its display menu the gate Length slider, and the Tuning menu the Scala import");
        APP->engine->removeModule(m);
    }
    delete tuningSub; delete tuningMenu; delete boxMenu; delete menu;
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

// A channel's OCTAVE knob reads the playing tuning's period as it's shown, so once an undo puts back a tuning of
// another period, its label and unit follow (Period shift): channel 3's OCTAVE at +1 reads "CHANNEL 3 period shift" in
// " period" in Bohlen-Pierce, picked from the Tuning menu, "CHANNEL 3 octave shift" in " oct" after Undo puts 12-EDO
// back, and the period's again after Redo.
void checkShiftWordsFollowUndo() {
    PolyQuanta* m = addedModule();
    m->params[(size_t)knobId(2, K::Octave)].setValue(1.f);
    const bool bohlenPierce = pickBohlenPierce(m);
    rack::engine::ParamQuantity* q = m->paramQuantities[(size_t)knobId(2, K::Octave)];
    auto reads = [q](const std::string& label, const std::string& unit, const std::string& when) {
        check(q->getLabel() == label && q->getUnit() == unit,
              when + ", channel 3's OCTAVE at +1 reads \"" + q->getLabel() + "\" in \"" + q->getUnit() + "\", not \"" + label + "\" in \"" + unit + "\"");
    };
    check(bohlenPierce, "Bohlen-Pierce plays from the Tuning menu");
    reads("CHANNEL 3 period shift", " period", "in Bohlen-Pierce");
    APP->history->undo();
    reads("CHANNEL 3 octave shift", " oct", "after Undo puts 12-EDO back");
    APP->history->redo();
    reads("CHANNEL 3 period shift", " period", "after Redo plays Bohlen-Pierce again");
    removeModule(m);
}

// Opens `item`'s submenu beside `parent`, as hovering the item does, and returns it.
rack::ui::Menu* openSubmenu(rack::ui::Menu* parent, hi::ui::menu::StayOpenItem* item) {
    parent->activeEntry = item;
    parent->setChildMenu(item->createChildMenu());
    return parent->childMenu;
}

// "Reference pitch ▸", in the Tuning menu after Historical temperaments (Reference pitch): it lists the 15 standards low
// to high, its value "A4 = 440 Hz" in a new module, whose row is the one ticked, and each pick plays its reference, shown
// as its value, as one undo step named after the rows on the way to it. A pick starts the latches again: IN 1 on A, 0.75
// V, plays 415 Hz once A4 = 415 Hz is picked and fires CHANGE 1, and Undo plays 0.75 V again.
void checkReferencePitchMenu() {
    typedef PolyQuanta P;
    freshHistory();
    PolyQuanta* m = addedModule();
    m->params[(size_t)knobId(0, K::RiseTime)].setValue(0.f);
    m->params[(size_t)knobId(0, K::FallTime)].setValue(0.f);
    rack::engine::Module::ProcessArgs args;
    args.sampleRate = 48000.f; args.sampleTime = 1.f / 48000.f; args.frame = 0;
    m->inputs[P::CH_INPUT].channels = 1;
    m->inputs[P::CH_INPUT].setVoltage(0.75f);
    auto play = [&](int n) { for (int i = 0; i < n; ++i) { m->process(args); args.frame++; } };
    play(24000);                                                    // past its first note's gate
    rack::ui::Menu* tuningMenu = tuningMenuFor(m, noImport);
    hi::ui::menu::StayOpenItem* tuning = itemStarting(tuningMenu, "Tuning");
    rack::ui::Menu* groups = tuning ? tuning->createChildMenu() : nullptr;
    hi::ui::menu::StayOpenItem* reference = groups ? itemStarting(groups, "Reference pitch") : nullptr;
    rack::ui::Menu* rowsMenu = reference ? reference->createChildMenu() : nullptr;
    if (!rowsMenu) { check(false, "the Tuning menu has Reference pitch"); delete groups; delete tuningMenu; removeModule(m); return; }
    check(reference->getRightText() == "A4 = 440 Hz", "a new module's Reference pitch shows A4 = 440 Hz");
    check(textsOf(rowsMenu) == std::vector<std::string>({"A4 = 392 Hz (French Baroque)", "A4 = 415 Hz (Baroque)", "A4 = 422.5 Hz (Handel's fork)",
                                                        "A4 = 430 Hz (Classical)", "C4 = 256 Hz (Scientific)", "A4 = 432 Hz (Verdi)",
                                                        "A4 = 435 Hz (Diapason normal)", "A4 = 439 Hz (New Philharmonic)",
                                                        "A4 = 440 Hz (Concert pitch)", "A4 = 442 Hz", "A4 = 443 Hz", "A4 = 444 Hz",
                                                        "A4 = 452.5 Hz (Old Philharmonic)", "A4 = 456 Hz (US high pitch)", "A4 = 466 Hz (Chorton)"}),
          "Reference pitch lists its 15 standards, low to high");
    std::vector<std::string> ticked;
    for (hi::ui::menu::StayOpenItem* row : itemsOf(rowsMenu)) if (row->isChecked()) ticked.push_back(row->getText());
    check(ticked == std::vector<std::string>({"A4 = 440 Hz (Concert pitch)"}), "a new module ticks A4 = 440 Hz (Concert pitch) alone");
    const std::vector<hi::music::ReferenceStandard>& standards = hi::music::referenceStandards();
    std::vector<hi::ui::menu::StayOpenItem*> rows = itemsOf(rowsMenu);
    for (size_t i = 0; i < rows.size() && i < standards.size(); ++i) {
        hi::ui::menu::StayOpenItem* row = rows[i];
        const std::string text = row->getText();
        checkOneStep(m, tuning->getText() + " " + reference->getText() + " " + text, [row]{ click(row); }, "picking " + text);
        check(m->tuning.settings().reference == standards[i].pitch && row->isChecked() && reference->getRightText() == hi::music::referenceText(standards[i].pitch),
              "picking " + text + " plays it, ticks its row and shows it, not " + reference->getRightText());
    }
    // A4 = 415 Hz, picked while IN 1 plays A at A4 = 440 Hz
    hi::ui::menu::StayOpenItem* concert = itemStarting(rowsMenu, "A4 = 440 Hz");
    hi::ui::menu::StayOpenItem* baroque = itemStarting(rowsMenu, "A4 = 415 Hz");
    if (!concert || !baroque) { check(false, "Reference pitch has A4 = 440 Hz and A4 = 415 Hz"); delete rowsMenu; delete groups; delete tuningMenu; removeModule(m); return; }
    click(concert);
    play(24000);
    click(baroque);
    play(1);
    const float moved = m->engine.lastOut(0);
    check(std::fabs(rack::dsp::FREQ_C4 * std::pow(2.f, moved) - 415.f) < 0.005f && m->outputs[P::CHANGE_OUTPUT].getVoltage() == 10.f,
          rack::string::f("a pick of A4 = 415 Hz moves IN 1's A to 415.00 Hz at once, firing CHANGE 1, not %.4f Hz", rack::dsp::FREQ_C4 * std::pow(2.f, moved)));
    APP->history->undo();
    play(1);
    check(m->engine.lastOut(0) == 0.75f, "Undo of the pick plays IN 1's A at 0.75 V again");
    delete rowsMenu; delete groups; delete tuningMenu;
    removeModule(m);
}

// The Root and Scale submenus, open while an undo or redo changes the tuning, are built again for the tuning it
// plays, so no row is left open for a step the tuning no longer has, while a change from their own rows leaves them
// open (Menus stay open). A reference pick builds an open Root submenu again too, since its rows start at the note
// on the reference.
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
    hi::ui::menu::StayOpenItem* rootTwo = rootSub ? itemNamed(rootSub, hi::music::rootLabel(2, m->tuning.settings(), m->tuning.latest())) : nullptr;
    check(rootTwo != nullptr, "19-EDO's Root rows hold root 2's");
    if (rootTwo) click(rootTwo);
    root->followRows();
    check(m->tuning.settings().rootNote == 2 && menu->childMenu == rootSub, "picking a root leaves the Root submenu as it is");

    // Toggling a degree leaves Scale ▸ Degrees open
    scaleSub = openSubmenu(menu, scale);
    degrees = openSubmenu(scaleSub, itemStarting(scaleSub, "Degrees"));
    click(itemStarting(degrees, "1 ("));
    scale->followRows();
    check(!hi::music::mask::isOn(m->tuning.settings().mask, 19, 1) && menu->childMenu == scaleSub && scaleSub->childMenu == degrees,
          "toggling a degree leaves Scale ▸ Degrees as it is");

    // A reference picked while Root is open names its rows again: at C4 = 256 Hz, 19-EDO's start at C
    rootSub = openSubmenu(menu, root);
    check(rootSub && !rowsOf(rootSub).empty() && rowsOf(rootSub)[0] == "A", "19-EDO's Root rows start at A, at A4 = 440 Hz");
    hi::dsp::ReferencePitch scientific;
    scientific.note = 0; scientific.hz = 256.0;
    m->tuning.setReference(scientific);
    root->followRows();
    rootSub = menu->childMenu;
    check(rootSub && !rowsOf(rootSub).empty() && rowsOf(rootSub)[0] == "C", "after a pick of C4 = 256 Hz, the open Root submenu is built again from C");

    menu->setChildMenu(nullptr);
    overlay->removeChild(menu);
    delete menu; delete overlay; removeModule(m);
}

// Rack's Randomize, as the module menu's item and Ctrl+R run it through the engine, gives every knob on the panel a
// fresh value, then plays a random tuning of TUNING's arrows' list with a random root and named scale of it, and leaves
// every other setting and the channels' names as they were (Rack's Randomize on PolyQuanta): over 20 randomizes,
// every param the layout table places changes, which is every param, each tuning is one of the arrows' with a named
// scale playing where it has one, and more than one tuning comes up. Recorded as Rack's randomizeAction records it,
// Undo puts the whole module back. Rack's random numbers are seeded first, so every run draws the same values.
void checkRacksRandomize() {
    rack::random::local().seed(0x9e3779b97f4a7c15ull, 0xbf58476d1ce4e5b9ull);
    PolyQuanta* m = addedModule();
    std::set<int> placed;
    for (const hi::ui::layout::Item& it : polyQuantaLayout())
        if (it.kind == hi::ui::layout::Kind::Param) placed.insert(it.id);
    check((int)placed.size() == PolyQuanta::PARAMS_LEN, "the panel places every param");
    std::vector<float> start;
    for (int id = 0; id < PolyQuanta::PARAMS_LEN; ++id) start.push_back(m->params[(size_t)id].getValue());
    auto keptSettings = [m]{
        json_t* j = json_object();
        hi::dsp::settingsToJson(j, m->settings, PolyQuanta::kChannels);
        hi::dsp::channelNamesToJson(j, m->names, PolyQuanta::kChannels);
        return j;
    };
    json_t* before = keptSettings();
    std::vector<bool> changed(PolyQuanta::PARAMS_LEN, false);
    std::set<int> tunings;
    for (int e = 0; e < 20; ++e) {
        APP->engine->randomizeModule(m);
        for (int id = 0; id < PolyQuanta::PARAMS_LEN; ++id)
            if (m->params[(size_t)id].getValue() != start[(size_t)id]) changed[(size_t)id] = true;
        const int stop = hi::music::tuningStopOf(m->tuning.settings());
        tunings.insert(stop);
        const std::string when = "after Rack's Randomize " + std::to_string(e + 1) + ", ";
        check(stop >= 0, when + "the tuning is one of TUNING's arrows'");
        check(m->tuning.settings().rootNote >= 0 && m->tuning.settings().rootNote < hi::music::rootCount(m->tuning), when + "the root is one of the tuning's");
        check(m->tuning.presetScales().count <= 0 || m->tuning.playingPreset() != nullptr, when + "a named scale of the tuning plays");
    }
    for (int id = 0; id < PolyQuanta::PARAMS_LEN; ++id)
        check(changed[(size_t)id], "Rack's Randomize gives param " + std::to_string(id) + " (" + m->paramQuantities[(size_t)id]->getLabel() + ") a fresh value");
    check(tunings.size() > 1, "Rack's Randomize picks more than one tuning in 20 tries");
    json_t* after = keptSettings();
    check(json_equal(before, after), "Rack's Randomize leaves every other setting and the names as they were");
    json_decref(before);
    json_decref(after);
    // Recorded as ModuleWidget::randomizeAction records it (https://github.com/VCVRack/Rack/blob/v2.6.6/src/app/ModuleWidget.cpp)
    json_t* whole = APP->engine->moduleToJson(m);
    rack::history::ModuleChange* h = new rack::history::ModuleChange;
    h->name = "randomize module";
    h->moduleId = m->id;
    h->oldModuleJ = APP->engine->moduleToJson(m);
    APP->engine->randomizeModule(m);
    h->newModuleJ = APP->engine->moduleToJson(m);
    APP->history->push(h);
    json_t* randomized = APP->engine->moduleToJson(m);
    check(!json_equal(whole, randomized), "Rack's Randomize changes the module");
    APP->history->undo();
    json_t* undone = APP->engine->moduleToJson(m);
    check(json_equal(whole, undone), "Undo of Rack's Randomize puts back every knob, the tuning, the root and the scale");
    for (json_t* j : {whole, randomized, undone}) json_decref(j);
    removeModule(m);
}

// A tuning change from the Tuning menu is one step that leaves every knob where it is, so a STEP knob plays the new
// tuning's nearest step, and Undo puts back only the tuning (Menu changes undo, Offsets in steps): channel 3's STEP at 7
// steps of 12-EDO, 7/12 of a period, stays there in Bohlen-Pierce, reading 8 of its 13 steps, and reads 7 again after
// Undo puts 12-EDO back.
void checkUndoTuningChange() {
    PolyQuanta* m = addedModule();
    rack::engine::ParamQuantity* q = m->paramQuantities[(size_t)knobId(2, K::Step)];
    q->setDisplayValueString("7");
    const float sevenSteps = q->getValue();
    rack::ui::Menu* tuningMenu = tuningMenuFor(m, noImport);
    hi::ui::menu::StayOpenItem* tuning = itemStarting(tuningMenu, "Tuning");
    rack::ui::Menu* tuningSub = tuning ? tuning->createChildMenu() : nullptr;
    hi::ui::menu::StayOpenItem* nonOctave = tuningSub ? itemStarting(tuningSub, "Non-octave") : nullptr;
    rack::ui::Menu* nonOctaveSub = nonOctave ? nonOctave->createChildMenu() : nullptr;
    hi::ui::menu::StayOpenItem* bp = nonOctaveSub ? itemStarting(nonOctaveSub, "Bohlen-Pierce") : nullptr;
    if (bp) {
        checkOneStep(m, tuning->getText() + " " + nonOctave->getText() + " " + bp->getText(), [bp]{ click(bp); }, "picking Bohlen-Pierce");
        check(q->getValue() == sevenSteps && q->getDisplayValueString() == "8",
              "picking Bohlen-Pierce leaves channel 3's STEP at 7/12 of a period, reading 8 steps, not " + q->getDisplayValueString());
        APP->history->undo();
        check(m->tuning.periodOct() == 1.f && q->getValue() == sevenSteps && q->getDisplayValueString() == "7",
              "Undo of the tuning change brings back 12-EDO, where channel 3's STEP, left where it was, reads 7 steps");
        APP->history->redo();
        check(m->tuning.periodOct() != 1.f && q->getValue() == sevenSteps, "Redo brings back Bohlen-Pierce, channel 3's STEP left where it was");
    }
    check(bp, "Tuning ▸ Non-octave offers Bohlen-Pierce");
    delete nonOctaveSub; delete tuningSub; delete tuningMenu; removeModule(m);
}

// The panel's layout table (hi::ui::layout): no two controls, lights, displays, names, readouts, strip boxes, arrows,
// dividers, labels, pieces of art or screws overlap, but a display and what sits in it, labels sit at least 0.6 mm from
// each other and from the dividers, no two sections, the frames and the global strip's display, overlap and none covers
// a screw, the sections sit exactly 1 mm apart across and down and exactly 1 HP and 1 mm in from the side edges (The
// panel's sections, Side margins), no two knob rings' glows overlap (Knob rings), everything has a size and sits
// within the panel, and each control, light, display, name, readout, box, arrow and label within the frame or display
// it sits in, but the art, the title and the maker's marks, on the panel's background, which keeps the labels' 0.6 mm
// from every section (Title between the screws, Maker's marks), and no label sits on the background. Every screw the panel
// can show joined with its neighbours (Joined panels), within 1 HP of a side edge, misses every other item, the art
// included.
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
        case Kind::Display: return it.id < 0 ? std::string("the global strip's display") : "channel " + std::to_string(it.id + 1) + "'s display";
        case Kind::Readout: return "channel " + std::to_string(it.id + 1) + "'s readout";
        case Kind::Name: return "channel " + std::to_string(it.id + 1) + "'s name";
        case Kind::MenuBox: return "the global strip's box " + std::to_string(it.id);
        case Kind::Arrow: return rack::string::f("the %s arrow at %.2f, %.2f mm", it.id == hi::ui::layout::kArrowLeft ? "left" : "right", it.x, it.y);
        case Kind::Label: return rack::string::f("the label \"%s\" at %.2f, %.2f mm", it.text.c_str(), it.x, it.y);
        case Kind::Art: return "the art " + it.text;
    }
    return "";
}
void checkPanelLayout() {
    using namespace hi::ui::layout;
    const float panelW = pqlayout::kWidth, panelH = kRackRowMM;   // the panel as Rack sizes it, a rack row tall
    const float labelClearance = 0.6f;
    // Whether a and b come closer than `gap`
    auto closer = [](const Item& a, const Item& b, float gap) {
        return a.left() < b.right() + gap && b.left() < a.right() + gap && a.top() < b.bottom() + gap && b.top() < a.bottom() + gap;
    };
    // Whether a sits within outer, within a micrometre for the floats' rounding, since a display sits flush with its
    // block and its parts with it
    auto inside = [](const Item& a, const Item& outer) {
        const float e = 1e-3f;
        return a.left() >= outer.left() - e && a.right() <= outer.right() + e && a.top() >= outer.top() - e && a.bottom() <= outer.bottom() + e;
    };
    auto text = [](const Item& it) { return it.kind == Kind::Label; };
    // A section: a frame, or a display on the panel's background, the global strip's
    auto section = [](const Item& it) { return it.kind == Kind::Frame || (it.kind == Kind::Display && it.frame < 0); };
    const Table t = polyQuantaLayout();
    int unframed = 0;
    for (const Item& it : t) if (it.kind == Kind::Label && it.frame < 0) ++unframed;
    check(unframed == 0, "no label sits on the panel's background, the title being art, not " + std::to_string(unframed) + " label(s)");
    for (size_t i = 0; i < t.size(); ++i) {
        const Item& a = t[i];
        check(a.left() >= 0.f && a.right() <= panelW && a.top() >= 0.f && a.bottom() <= panelH, layoutItemName(a) + " sits within the panel");
        check(a.w > 0.f && a.h > 0.f, layoutItemName(a) + rack::string::f(" has a size, not %.2f x %.2f mm", a.w, a.h));
        const bool frameless = a.kind == Kind::Frame || a.kind == Kind::Screw || a.kind == Kind::Art || (a.kind == Kind::Display && a.id < 0);
        if (frameless || a.kind != Kind::Label)
            check(frameless == (a.frame < 0), layoutItemName(a) + (frameless ? " has no frame" : " has a frame"));
        // The art is built exactly the clearance from the sections, so it's checked within a micrometre for the floats'
        // rounding, as the labels are below
        if ((a.kind == Kind::Label || a.kind == Kind::Art) && a.frame < 0)
            for (const Item& f : t)
                if (section(f)) check(!closer(a, f, labelClearance - 1e-3f), layoutItemName(a) + " keeps 0.6 mm from every section");
        if (a.frame >= 0 && a.frame < (int)t.size()) {
            const Item& in = t[(size_t)a.frame];
            check((in.kind == Kind::Frame || in.kind == Kind::Display) && inside(a, in), layoutItemName(a) + " sits within its frame or display");
        }
        if (text(a))
            check(std::fabs(a.w - textWidthMM(a.text, a.textPx)) < 1e-4f, layoutItemName(a) + "'s box is its text's widest");
        if (a.kind == Kind::Label)
            check(std::none_of(a.text.begin(), a.text.end(), [](char c) { return c >= 'a' && c <= 'z'; }), layoutItemName(a) + " is in capitals");
        for (size_t j = i + 1; j < t.size(); ++j) {
            const Item& b = t[j];
            // A section holds what sits in it, so a section is compared only with the other sections and the screws, and
            // a display holds its parts
            if (section(a) != section(b) && a.kind != Kind::Screw && b.kind != Kind::Screw) continue;
            if (b.frame == (int)i || a.frame == (int)j) continue;
            // A ring is drawn around its own knob
            if ((a.kind == Kind::Ring && b.kind == Kind::Param && a.id == b.id) || (b.kind == Kind::Ring && a.kind == Kind::Param && a.id == b.id)) continue;
            // A strip box's arrows sit inside it, as the layout check of the strip checks
            if ((a.kind == Kind::MenuBox && b.kind == Kind::Arrow && b.box == a.id) || (b.kind == Kind::MenuBox && a.kind == Kind::Arrow && a.box == b.id)) continue;
            // Labels, and a divider and a label, keep the labels' clearance, which the dividers are built at exactly, so
            // it's checked within a micrometre for the floats' rounding
            const bool clear = (text(a) || a.kind == Kind::Divider) && (text(b) || b.kind == Kind::Divider) && (text(a) || text(b));
            // A channel display's name and readout meet, as the display check checks, so they're checked within a
            // micrometre for the floats' rounding
            const bool parts = a.frame == b.frame && a.frame >= 0 && t[(size_t)a.frame].kind == Kind::Display && t[(size_t)a.frame].id >= 0;
            check(!closer(a, b, clear ? labelClearance - 1e-3f : parts ? -1e-3f : 0.f),
                  layoutItemName(a) + " and " + layoutItemName(b) + (clear ? " are at least 0.6 mm apart" : " don't overlap"));
        }
    }
    // Each section's nearest neighbour across, among the sections level with it, and down, among those under it, is
    // exactly 1 mm away, every gap the same, and a section with none on a side sits exactly 1 HP and 1 mm in from that
    // side edge
    std::vector<Item> frames;
    for (const Item& it : t) if (section(it)) frames.push_back(it);
    const float gap = 1.f, edge = kSideMarginMM + gap;
    for (const Item& a : frames) {
        float right = INFINITY, left = INFINITY, below = INFINITY;
        for (const Item& b : frames) {
            const bool level = a.top() < b.bottom() && b.top() < a.bottom(), under = a.left() < b.right() && b.left() < a.right();
            if (level && b.x > a.x) right = std::min(right, b.left() - a.right());
            if (level && b.x < a.x) left = std::min(left, a.left() - b.right());
            if (under && b.y > a.y) below = std::min(below, b.top() - a.bottom());
        }
        const std::string frame = layoutItemName(a);
        if (std::isinf(right)) check(std::fabs(panelW - a.right() - edge) < 1e-4f, frame + rack::string::f(" sits 1 HP and 1 mm in from the right edge, not %.3f mm", panelW - a.right()));
        else check(std::fabs(right - gap) < 1e-4f, frame + rack::string::f(" is 1 mm from its neighbour on its right, not %.3f mm", right));
        if (std::isinf(left)) check(std::fabs(a.left() - edge) < 1e-4f, frame + rack::string::f(" sits 1 HP and 1 mm in from the left edge, not %.3f mm", a.left()));
        else check(std::fabs(left - gap) < 1e-4f, frame + rack::string::f(" is 1 mm from its neighbour on its left, not %.3f mm", left));
        if (!std::isinf(below)) check(std::fabs(below - gap) < 1e-4f, frame + rack::string::f(" is 1 mm above its neighbour under it, not %.3f mm", below));
    }
    // No two knob rings' glows overlap: the nearest two rings' strips come is at least twice the glow's reach past a
    // strip's edge, worked out between points a degree apart along their middle lines, the strips' ends included, for
    // each two rings close enough that they could
    std::vector<std::pair<Item, std::vector<rack::math::Vec>>> strips;
    for (const Item& it : t) {
        if (it.kind != Kind::Ring) continue;
        std::vector<rack::math::Vec> points;
        for (int degree = 0; degree <= 270; ++degree) {
            const float a = ringAngle((float)degree / 270.f) - 0.5f * (float)M_PI;
            points.push_back(ringCentre(it).plus(rack::math::Vec(std::cos(a), std::sin(a)).mult(ringRadiusMM(it))));
        }
        strips.push_back(std::make_pair(it, points));
    }
    float nearest = INFINITY;
    for (size_t i = 0; i < strips.size(); ++i)
        for (size_t j = i + 1; j < strips.size(); ++j) {
            const Item& a = strips[i].first, & b = strips[j].first;
            if (ringCentre(a).minus(ringCentre(b)).norm() > (a.w + b.w) * 0.5f + 2.f * kGlowReachMM + 1.f) continue;
            for (const rack::math::Vec& p : strips[i].second)
                for (const rack::math::Vec& q : strips[j].second) nearest = std::min(nearest, p.minus(q).norm() - kRingLineMM);
        }
    check(nearest >= 2.f * kGlowReachMM - 1e-4f,
          rack::string::f("two knob rings' strips come %.3f mm apart at the nearest, at least twice the glow's %.2f mm reach", nearest, kGlowReachMM));
    // A set reaching 0 to 3 HP past each side edge puts the set's screws on each place they can fall on the panel
    for (int leftHp = 0; leftHp <= 3; ++leftHp)
        for (int rightHp = 0; rightHp <= 3; ++rightHp)
            for (const Item& s : screwItems(hi::ui::joinedScrewPlaces(leftHp + pqlayout::kWidthHp + rightHp, leftHp, pqlayout::kWidthHp))) {
                const std::string screw = rack::string::f("PolyQuanta's screw at %.2f, %.2f mm with %d HP joined on its left and %d HP on its right",
                                                          s.x, s.y, leftHp, rightHp);
                check(s.left() >= 0.f && s.right() <= panelW, screw + " sits within the panel");
                for (const Item& b : t)
                    if (b.kind != Kind::Screw) check(!closer(s, b, 0.f), screw + " misses " + layoutItemName(b));
            }
}

// The plain fill colour of each of `image`'s shapes, in their order, 0xRRGGBB, or 0x1000000 for a shape filled otherwise
std::vector<unsigned> shapeFills(const NSVGimage* image) {
    std::vector<unsigned> fills;
    for (const NSVGshape* s = image ? image->shapes : nullptr; s; s = s->next)
        fills.push_back(s->fill.type != NSVG_PAINT_COLOR ? 0x1000000u
                                                         : (s->fill.color & 0xFF) << 16 | (s->fill.color & 0xFF00) | (s->fill.color >> 16 & 0xFF));
    return fills;
}

// The fill colours the SVG file at `path` gives its shapes (shapeFills), parsed afresh in Rack's nanosvg, apart from
// Rack's cache, whose shared image the panel recolours
std::vector<unsigned> fileFills(const std::string& path) {
    NSVGimage* image = nsvgParseFromFile(path.c_str(), "px", 96.f);
    const std::vector<unsigned> fills = shapeFills(image);
    if (image) nsvgDelete(image);
    return fills;
}

// A box's text draws on the baseline that centres its capitals in the box (capsCentredBaseline), half the capitals'
// height below its middle, and a label below its line's top by the font's ascent (textAscent), by the metrics of
// Share Tech Mono's own file, the harness's copy of Rack's: its hhea ascent and descent, which nanovg's font size spans,
// and its OS/2 cap height (https://learn.microsoft.com/en-us/typography/opentype/spec/os2). The capitals' height
// (capHeightMM) is its cap height's, the strokes' thickness (strokeWidthMM) its H's stems', and each glyph's ink from
// its advance's ends (inkLeftMM and inkRightMM), from ! to ~ and the cent sign and middle dot, its glyph's xMin and its
// advance less its xMax, by its cmap, hmtx, loca and glyf tables
// (https://learn.microsoft.com/en-us/typography/opentype/spec/cmap, .../glyf).
void checkTextMetrics() {
    using namespace hi::ui::layout;
    const std::vector<uint8_t> font = rack::system::readFile(std::string(PQ_REPO) + "/tests/harness/assets/fonts/ShareTechMono-Regular.ttf");
    auto u16 = [&font](size_t at) { return at + 1 < font.size() ? (int)(font[at] << 8 | font[at + 1]) : 0; };
    auto s16 = [&u16](size_t at) { return (int)(int16_t)u16(at); };
    auto u32 = [&u16](size_t at) { return (size_t)u16(at) << 16 | (size_t)u16(at + 2); };
    size_t hhea = 0, os2 = 0;
    for (int i = 0, n = u16(4); i < n; ++i) {
        const size_t entry = 12 + 16 * (size_t)i;
        if (entry + 16 > font.size()) break;
        const std::string tag(font.begin() + (long)entry, font.begin() + (long)entry + 4);
        if (tag == "hhea") hhea = u32(entry + 8);
        if (tag == "OS/2") os2 = u32(entry + 8);
    }
    check(hhea && os2 && u16(os2) >= 2, "the labels' font has its hhea table and an OS/2 table with a cap height");
    if (!hhea || !os2 || u16(os2) < 2) return;
    const float ascent = (float)s16(hhea + 4), descent = (float)s16(hhea + 6), capHeight = (float)s16(os2 + 88);
    const float size = 9.f, middle = 10.f;   // text at 9 px in a box whose middle is 10 px down
    const float baseline = middle + 0.5f * capHeight * size / (ascent - descent);
    check(std::fabs(capsCentredBaseline(middle, size) - baseline) < 1e-4f,
          rack::string::f("a box's text at 9 px draws its capitals centred on its box's middle, on a baseline %.3f px below it, not %.3f px",
                          baseline - middle, capsCentredBaseline(middle, size) - middle));
    check(std::fabs(textAscent(size) - ascent * size / (ascent - descent)) < 1e-4f,
          rack::string::f("a line at 9 px has its baseline %.3f px below its top, not %.3f px", ascent * size / (ascent - descent), textAscent(size)));
    const float unitMM = textHeightMM(size) / (ascent - descent);   // one font unit at 9 px
    check(std::fabs(capHeightMM(size) - capHeight * unitMM) < 1e-5f, "the capitals at 9 px are the font's cap height tall");

    // The glyph tables
    size_t cmap = 0, hmtx = 0, loca = 0, glyf = 0, head = 0;
    for (int i = 0, n = u16(4); i < n; ++i) {
        const size_t entry = 12 + 16 * (size_t)i;
        if (entry + 16 > font.size()) break;
        const std::string tag(font.begin() + (long)entry, font.begin() + (long)entry + 4);
        if (tag == "cmap") cmap = u32(entry + 8);
        if (tag == "hmtx") hmtx = u32(entry + 8);
        if (tag == "loca") loca = u32(entry + 8);
        if (tag == "glyf") glyf = u32(entry + 8);
        if (tag == "head") head = u32(entry + 8);
    }
    // The Windows Unicode BMP subtable, format 4
    size_t unicode = 0;
    for (int i = 0, n = cmap ? u16(cmap + 2) : 0; i < n; ++i) {
        const size_t record = cmap + 4 + 8 * (size_t)i;
        if (u16(record) == 3 && u16(record + 2) == 1 && u16(cmap + u32(record + 4)) == 4) unicode = cmap + u32(record + 4);
    }
    check(hmtx && loca && glyf && head && unicode, "the labels' font has its cmap, hmtx, loca, glyf and head tables");
    if (!hmtx || !loca || !glyf || !head || !unicode) return;
    const int metrics = u16(hhea + 34);
    const bool longOffsets = s16(head + 50) == 1;
    auto glyphOf = [&](int cp) {
        const int segments = u16(unicode + 6) / 2;
        const size_t ends = unicode + 14, starts = ends + 2 * (size_t)segments + 2, deltas = starts + 2 * (size_t)segments,
                     ranges = deltas + 2 * (size_t)segments;
        for (int k = 0; k < segments; ++k) {
            if (cp > u16(ends + 2 * (size_t)k)) continue;
            if (cp < u16(starts + 2 * (size_t)k)) return 0;
            const int range = u16(ranges + 2 * (size_t)k);
            if (range == 0) return (cp + s16(deltas + 2 * (size_t)k)) & 0xFFFF;
            const int g = u16(ranges + 2 * (size_t)k + (size_t)range + 2 * (size_t)(cp - u16(starts + 2 * (size_t)k)));
            return g ? (g + s16(deltas + 2 * (size_t)k)) & 0xFFFF : 0;
        }
        return 0;
    };
    auto glyphAt = [&](int g) { return glyf + (longOffsets ? u32(loca + 4 * (size_t)g) : 2 * (size_t)u16(loca + 2 * (size_t)g)); };
    auto advanceOf = [&](int g) { return u16(hmtx + 4 * (size_t)std::min(g, metrics - 1)); };
    std::string wrong;
    std::vector<int> codepoints;
    for (int cp = 33; cp <= 126; ++cp) codepoints.push_back(cp);
    codepoints.push_back(0xA2);
    codepoints.push_back(0xB7);
    for (int cp : codepoints) {
        const int g = glyphOf(cp);
        const size_t at = glyphAt(g);
        const std::string text = cp < 0x80 ? std::string(1, (char)cp) : std::string{(char)0xC2, (char)cp};
        const float left = (float)s16(at + 2) * unitMM, right = (float)(advanceOf(g) - s16(at + 6)) * unitMM;
        if (wrong.empty() && (!g || std::fabs(inkLeftMM(text, size) - left) > 1e-5f || std::fabs(inkRightMM(text, size) - right) > 1e-5f))
            wrong = rack::string::f(": %s's are %.4f and %.4f mm, not %.4f and %.4f", text.c_str(), inkLeftMM(text, size), inkRightMM(text, size), left, right);
    }
    check(wrong.empty(), "each glyph's ink from its advance's ends at 9 px is the font's side bearings" + wrong);
    check(inkLeftMM("CHANNEL 1", size) == inkLeftMM("C", size) && inkRightMM("261.63 Hz", size) == inkRightMM("z", size) &&
              inkRightMM("-1200.00¢", size) == inkRightMM("¢", size),
          "a text's ink starts at its first glyph's and ends at its last's");
    // H's stems, from its outline's x coordinates: its least two and its greatest two
    const size_t h = glyphAt(glyphOf('H'));
    const int contours = s16(h);
    std::vector<int> xs;
    if (contours > 0) {
        const int points = u16(h + 10 + 2 * (size_t)(contours - 1)) + 1;
        size_t at = h + 10 + 2 * (size_t)contours;
        at += 2 + (size_t)u16(at);                            // past the instructions
        std::vector<int> flags;
        while ((int)flags.size() < points) {
            const int flag = font[at++];
            flags.push_back(flag);
            if (flag & 8)
                for (int r = font[at++]; r > 0; --r) flags.push_back(flag);
        }
        int x = 0;
        for (int flag : flags) {
            if (flag & 2) x += (flag & 16) ? font[at++] : -font[at++];
            else if (!(flag & 16)) { x += s16(at); at += 2; }
            xs.push_back(x);
        }
        std::sort(xs.begin(), xs.end());
        xs.erase(std::unique(xs.begin(), xs.end()), xs.end());
    }
    check(xs.size() == 4 && xs[1] - xs[0] == xs[3] - xs[2] && std::fabs(strokeWidthMM(size) - (float)(xs[1] - xs[0]) * unitMM) < 1e-5f,
          "a stroke at 9 px is as thick as the font's H's stems");
}

// The art on the panel's background (Title between the screws, Maker's marks): the title, centred on the panel's width
// in the strip above the sections, and the HI logo, the wordmark and the smiley, left to right, one row centred on the
// panel's width in the strip below them, each one of the repo's res/ SVGs, which Rack's own nanosvg parses into shapes,
// in a box with the file's proportions, filling its strip, between the sections and the panel's edge as the layout fits
// it, but for an equal small margin above and below, the marks 1.3 mm apart. The title and the wordmark, outlines at
// one height, are drawn at one height, so at one font size. All but the logo are drawn in the silkscreen color, every
// shape of each, over the art's band on Rainbow, on every theme shown, and the logo in its own colors on all of them.
void checkPanelArt() {
    using namespace hi::ui::layout;
    const Table t = polyQuantaLayout();
    const float panelW = pqlayout::kWidth;
    float sectionsTop = kPanelHeightMM, sectionsFoot = 0.f;
    for (const Item& it : t)
        if (it.kind == Kind::Frame || (it.kind == Kind::Display && it.frame < 0)) {
            sectionsTop = std::min(sectionsTop, it.top());
            sectionsFoot = std::max(sectionsFoot, it.bottom());
        }
    std::vector<Item> above, below;
    for (const Item& it : t)
        if (it.kind == Kind::Art) (it.y < sectionsTop ? above : below).push_back(it);
    std::sort(below.begin(), below.end(), [](const Item& a, const Item& b) { return a.x < b.x; });
    check(above.size() == 1 && above[0].text == "res/PolyQuantaTitle.svg" && above[0].id == kArtTitle,
          "the art above the sections is the title, in the title's one colour by the theme");
    check(below.size() == 3 && below[0].text == "res/logo.svg" && below[0].id == kArtLogo && below[1].text == "res/wordmark.svg" &&
              below[1].id == kArtMarks && below[2].text == "res/smiley.svg" && below[2].id == kArtMarks,
          "the art below the sections is the logo in its own colours, then the wordmark and the smiley in the marks' one colour by the theme");
    if (above.size() != 1 || below.size() != 3) return;
    const Item& title = above[0];
    const float margin = title.top();
    check(margin > 0.f && margin < 1.f, rack::string::f("the art's margin above the title is small, not %.3f mm", margin));
    auto fills = [margin](const Item& a, float stripTop, float stripFoot, const char* strip) {
        check(std::fabs(a.top() - stripTop - margin) < 1e-4f && std::fabs(stripFoot - a.bottom() - margin) < 1e-4f,
              layoutItemName(a) + rack::string::f(" fills the strip %s the sections, %.3f to %.3f mm, but for %.3f mm above and below, not %.3f and %.3f mm",
                                                  strip, stripTop, stripFoot, margin, a.top() - stripTop, stripFoot - a.bottom()));
    };
    fills(title, 0.f, sectionsTop, "above");
    for (const Item& a : below) fills(a, sectionsFoot, kPanelHeightMM, "below");
    check(std::fabs(title.x - panelW * 0.5f) < 1e-4f,
          rack::string::f("the title is centred on the panel's width, at %.3f mm, not %.3f mm", panelW * 0.5f, title.x));
    const float rowMiddle = (below[0].left() + below[2].right()) * 0.5f;
    check(std::fabs(rowMiddle - panelW * 0.5f) < 1e-4f,
          rack::string::f("the maker's marks are one row centred on the panel's width, at %.3f mm, not %.3f mm", panelW * 0.5f, rowMiddle));
    const float markGap = 1.3f;
    for (size_t i = 1; i < below.size(); ++i)
        check(std::fabs(below[i].left() - below[i - 1].right() - markGap) < 1e-4f,
              layoutItemName(below[i]) + rack::string::f(" sits %.3f mm right of %s, not %.3f mm", markGap,
                                                         layoutItemName(below[i - 1]).c_str(), below[i].left() - below[i - 1].right()));
    check(std::fabs(title.h - below[1].h) < 1e-4f,
          rack::string::f("the title and the wordmark are one height, so one font size, not %.3f and %.3f mm", title.h, below[1].h));

    std::vector<Item> art = above;
    art.insert(art.end(), below.begin(), below.end());
    for (const Item& a : art) {
        const std::string name = layoutItemName(a);
        std::shared_ptr<rack::window::Svg> svg = rack::window::Svg::load(std::string(PQ_REPO) + "/" + a.text);
        check(svg && svg->handle && svg->handle->shapes, name + " parses in Rack's nanosvg into shapes");
        if (!svg || !svg->handle || svg->handle->height <= 0.f) continue;
        const float fileRatio = svg->handle->width / svg->handle->height;
        check(std::fabs(a.w / a.h - fileRatio) < 1e-4f,
              name + rack::string::f("'s box keeps its file's proportions, %.4f, not %.4f", fileRatio, a.w / a.h));
        const std::vector<unsigned> own = fileFills(std::string(PQ_REPO) + "/" + a.text);
        if (a.id == kArtLogo) {
            std::vector<unsigned> colors = own;
            std::sort(colors.begin(), colors.end());
            colors.erase(std::unique(colors.begin(), colors.end()), colors.end());
            check(colors == std::vector<unsigned>({0x000000, 0xEF7F22}),
                  name + "'s file fills its shapes in #000000, its background, and #EF7F22, its letters, which it keeps on every panel");
        }
        for (const hi::ui::Theme theme : shownThemes()) {
            // Its print on a panel standing alone, the silkscreen paint over the art's band
            hi::ui::layout::SetPlace alone;
            alone.setHp = pqlayout::kWidthHp;
            const hi::ui::PanelColor print = hi::ui::themeLook(theme).silkscreen.at(bandOf(bandPlace(t, a), alone));
            recolorArt(svg->handle, a, colorOf(print));
            if (a.id == kArtLogo) {
                check(shapeFills(svg->handle) == own, name + " draws in its own colours on " + themeName(theme));
                continue;
            }
            const unsigned rgb = hi::ui::panelColorRgb(print);
            const unsigned packed = (rgb >> 16 & 0xFFu) | (rgb & 0xFF00u) | (rgb & 0xFFu) << 16 | 0xFFu << 24;
            bool all = true;
            for (NSVGshape* s = svg->handle->shapes; s; s = s->next) all = all && s->fill.type == NSVG_PAINT_COLOR && s->fill.color == packed;
            check(all, name + " draws every shape in its print's color, " + hi::ui::panelColorName(print) + ", on " + themeName(theme));
        }
    }
}

// A label's box is as wide as Rack draws it at its widest, at a zoom times pixel ratio from 0.75 to 2, where fontstash
// rounds each glyph's advance to whole pixels: "Attenuverter" at 7 px, a channel number and the widest readout at 9 px,
// and the SCALE box's widest MOS label at 8 px, its middle dots and backslash at the font's one advance, against widths
// worked out apart from textWidthMM, in Python, from fontstash's rounding and Share Tech Mono's advance.
void checkLabelWidths() {
    struct Width { const char* text; float px; float mm; };
    const Width widths[] = {{"Attenuverter", 7.f, 16.0421f}, {"8", 9.f, 1.6321f}, {"-12000.00¢", 9.f, 16.3213f},
                            {"MOS 7 · gen 59\\100 · 5L 2s · 4|2 Mixolydian", 8.f, 62.6351f}};
    for (const Width& w : widths) {
        const float got = hi::ui::layout::textWidthMM(w.text, w.px);
        check(std::fabs(got - w.mm) < 1e-3f, rack::string::f("\"%s\" at %g px is %.4f mm wide as Rack draws it, not %.4f", w.text, w.px, w.mm, got));
    }
}

// The panel shows every output and every input once, IN 1-8, POLY IN, MOD 1-8, MOD ALL, CHANGE 1-8, CHANGES, OUT 1-8
// and POLY OUT, each channel block's display, with its name and readout, for channels 1-8, the global strip's display
// and its four boxes once each, each between a left and a right arrow, and each param once, in its ring. Each block's 16 knobs, its channel's,
// read row by row from the left in the order a MOD input's poly channels follow, STEP first, so a mono cable moves the
// steps, then OCTAVE, STRENGTH, DETUNE, the slew row and the vibrato's two rows (MOD inputs in docs/design.md), each
// labelled below as PolyQuanta::blockKnob names it.
void checkPanelControls() {
    using namespace hi::ui::layout;
    typedef PolyQuanta P;
    auto count = [](const Table& t, Kind kind, int id) {
        int n = 0;
        for (const Item& it : t) n += it.kind == kind && it.id == id;
        return n;
    };
    {
        const Table t = polyQuantaLayout();
        for (int id = 0; id < P::PARAMS_LEN; ++id) {
            check(count(t, Kind::Param, id) == 1, "the panel shows param " + std::to_string(id) + " once");
            check(count(t, Kind::Ring, id) == 1, "the panel shows param " + std::to_string(id) + "'s ring once");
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
            for (const Item& it : t) if (it.kind == Kind::Display && it.id == c) block = it.frame;
            std::vector<const Item*> knobs;
            for (const Item& it : t) if (it.kind == Kind::Param && it.frame == block) knobs.push_back(&it);
            std::sort(knobs.begin(), knobs.end(), [](const Item* a, const Item* b) {
                return std::fabs(a->y - b->y) > 1e-3f ? a->y < b->y : a->x < b->x;
            });
            std::vector<int> read, want;
            std::vector<std::string> labels;
            for (const Item* k : knobs) {
                read.push_back(k->id);
                for (const Item& l : t)
                    if (l.kind == Kind::Label && l.frame == block && std::fabs(l.x - k->x) < 1e-3f && l.top() > k->bottom() && l.top() - k->bottom() < 1.f)
                        labels.push_back(l.text);
            }
            const int order[] = {K::Step, K::Octave, K::Strength, K::Detune, K::RiseTime, K::RiseCurve, K::FallTime, K::FallCurve,
                                 K::Rate, K::Depth, K::Offset, K::Delay, K::Swell, K::Wave, K::Width, K::Drift};
            for (int k : order) want.push_back(knobId(c, k));
            check(read == want, "channel " + std::to_string(c + 1) + "'s block shows its 16 knobs in the MOD inputs' order");
            const std::vector<std::string> named = {"STEP", "OCTAVE", "STRENGTH", "DETUNE", "TIME", "CURVE", "TIME", "CURVE",
                                                    "RATE", "DEPTH", "OFFSET", "DELAY", "SWELL", "WAVE", "WIDTH", "DRIFT"};
            check(labels == named, "channel " + std::to_string(c + 1) + "'s block labels each knob below it, STEP to DRIFT");
        }
        for (int id = 0; id < P::INPUTS_LEN; ++id) check(count(t, Kind::Input, id) == 1, "the panel shows input " + std::to_string(id) + " once");
        for (int id = 0; id < P::OUTPUTS_LEN; ++id) check(count(t, Kind::Output, id) == 1, "the panel shows output " + std::to_string(id) + " once");
        for (int b = 0; b < kGlobalStripBoxes; ++b) check(count(t, Kind::MenuBox, b) == 1, "the global strip shows box " + std::to_string(b) + " once");
        // Each strip box holds its own ◀ at its left end and ▶ at its right, inside it, each kArrowInset from the box's
        // end and centred on its middle, and clear of the box's text by the padding, after the box in the table, so the
        // widget adds it over the box (Global strip)
        for (size_t b = 0; b < t.size(); ++b) {
            const Item& box = t[b];
            if (box.kind != Kind::MenuBox) continue;
            int left = 0, right = 0;
            for (size_t i = 0; i < t.size(); ++i) {
                const Item& a = t[i];
                if (a.kind != Kind::Arrow || a.box != box.id) continue;
                const bool isLeft = a.id == kArrowLeft;
                const float end = isLeft ? a.left() - box.left() : box.right() - a.right();
                const float textClear = isLeft ? box.left() + pqlayout::kStripPadX - a.right() : a.left() - (box.right() - pqlayout::kStripPadX);
                const bool inside = a.frame == box.frame && i > b && a.top() >= box.top() - 1e-3f && a.bottom() <= box.bottom() + 1e-3f &&
                                    std::fabs(end - pqlayout::kArrowInset) < 1e-3f && std::fabs(a.y - box.y) < 1e-3f &&
                                    textClear >= pqlayout::kBoxPadX - 1e-3f;
                (isLeft ? left : right) += inside;
            }
            check(left == 1 && right == 1, layoutItemName(box) + " holds its own left arrow at its left end and right arrow at its right, "
                                           "inside it, after it in the table");
        }
        check(count(t, Kind::Arrow, kArrowLeft) == kGlobalStripBoxes && count(t, Kind::Arrow, kArrowRight) == kGlobalStripBoxes,
              "the global strip has one left and one right arrow for each box");
        check(count(t, Kind::Display, -1) == 1, "the global strip's display shows once");
        for (int c = 0; c < P::kChannels; ++c) {
            check(count(t, Kind::Display, c) == 1, "channel " + std::to_string(c + 1) + "'s display shows once");
            check(count(t, Kind::Readout, c) == 1, "channel " + std::to_string(c + 1) + "'s readout shows once");
            check(count(t, Kind::Name, c) == 1, "channel " + std::to_string(c + 1) + "'s name shows once");
        }
    }
}

// Each channel's display (Channels grouped on the panel in docs/design.md) is flush with its block's top and sides, its
// foot where the name and readout boxes' feet were, a 9 px text's height and kBoxPadY above and below it under the
// block's top plus kPad, so nothing under it moved, and its name and its readout sit in it, the name from its left edge
// and the readout to its right edge, meeting between them, the name starting as its default, "CHANNEL 1" to
// "CHANNEL 8" (Channel names). The name is left-aligned and the readout right-aligned, each with its ink the display's
// margin from the inside of its border, the gap from there to its capitals above and below them (Lit displays): the
// widest name, 16 characters, and the widest readout leave a gap between them, each within its part, and the parts
// meet halfway along it, and a readout's end stays put for every reading of one unit as its length changes.
void checkChannelDisplays() {
    using namespace hi::ui::layout;
    const Table t = polyQuantaLayout();
    const float textBoxH = textHeightMM(pqlayout::kDisplayTextPx) + 2.f * pqlayout::kBoxPadY;
    auto near = [](float a, float b) { return std::fabs(a - b) < 1e-4f; };
    int displays = 0;
    for (size_t d = 0; d < t.size(); ++d) {
        const Item& display = t[d];
        if (display.kind != Kind::Display || display.id < 0) continue;
        ++displays;
        const std::string ch = "channel " + std::to_string(display.id + 1);
        const Item* block = display.frame >= 0 ? &t[(size_t)display.frame] : nullptr;
        check(block && block->kind == Kind::Frame && near(display.left(), block->left()) && near(display.right(), block->right()) &&
                  near(display.top(), block->top()) && near(display.bottom(), block->top() + pqlayout::kPad + textBoxH),
              ch + "'s display is flush with its block's top and sides, its foot where its name and readout boxes' feet were");
        const Item* name = nullptr;
        const Item* readout = nullptr;
        for (const Item& it : t) {
            if (it.kind == Kind::Name && it.id == display.id) name = &it;
            if (it.kind == Kind::Readout && it.id == display.id) readout = &it;
        }
        check(name && readout && name->frame == (int)d && readout->frame == (int)d, ch + "'s name and readout sit in its display");
        if (!name || !readout) continue;
        check(near(name->left(), display.left()) && near(name->right(), readout->left()) && near(readout->right(), display.right()) &&
                  near(name->top(), display.top()) && near(name->bottom(), display.bottom()) && near(readout->top(), display.top()) &&
                  near(readout->bottom(), display.bottom()),
              ch + "'s name fills its display from its left edge and its readout to its right edge, meeting between them");
        check(name->text == hi::dsp::defaultChannelName(name->id), ch + "'s name starts with its default name");
        // The display's margin: the gap from the inside of its border to its capitals' ink, above and below them
        const float inside = kOutlineMM * 0.5f, margin = (display.h - capHeightMM(name->textPx)) * 0.5f - inside;
        const std::string widestName(hi::dsp::kChannelNameLength, 'W');
        const float nameInk = leftAlignedTextMM(*name, name->text) + inkLeftMM(name->text, name->textPx);
        const float readoutInk = rightAlignedTextMM(*readout, readout->text) - inkRightMM(readout->text, readout->textPx);
        check(near(nameInk, display.left() + inside + margin) && near(readoutInk, display.right() - inside - margin),
              rack::string::f("%s's name starts and its readout ends at the display's margin, %.3f mm from the inside of its border, "
                              "as its capitals are from its top and foot", ch.c_str(), margin));
        const float nameEnd = leftAlignedTextMM(*name, widestName) + textWidthMM(widestName, name->textPx);
        const float readoutStart = rightAlignedTextMM(*readout, readout->text) - textWidthMM(readout->text, readout->textPx);
        check(nameEnd < readoutStart && nameEnd <= name->right() && readoutStart >= readout->left() &&
                  near(name->right(), (nameEnd + readoutStart) * 0.5f),
              rack::string::f("%s's widest name, %d characters, and widest readout leave a gap of %.3f mm between them, each within its part, "
                              "the parts meeting halfway along it", ch.c_str(), hi::dsp::kChannelNameLength, readoutStart - nameEnd));
        check(near(rightAlignedTextMM(*readout, "261.63 Hz"), rightAlignedTextMM(*readout, "1046.50 Hz")) &&
                  near(rightAlignedTextMM(*readout, "+0.00¢"), rightAlignedTextMM(*readout, "-1200.00¢")),
              ch + "'s readout keeps its unit in place as a reading's length changes");
    }
    check(displays == PolyQuanta::kChannels, "each channel has a display");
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

// Each channel's jacks take its name (Channel names), its default included: IN 3 and OUT 3 are named "CHANNEL 3 V/oct",
// MOD 3 "CHANNEL 3 mod" and CHANGE 3 "CHANNEL 3 change", to which Rack's tooltip adds "input" or "output" through its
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
    for (int c = 0; c < P::kChannels; ++c) checkNames(c, hi::dsp::defaultChannelName(c), "in a new module");
    for (int c = 0; c < P::kChannels; ++c) {
        rack::engine::PortInfo* const infos[] = {m->inputInfos[(size_t)(P::CH_INPUT + c)], m->outputInfos[(size_t)(P::CH_OUTPUT + c)],
                                                 m->inputInfos[(size_t)(P::MOD_INPUT + c)], m->outputInfos[(size_t)(P::CHANGE_OUTPUT + c)]};
        for (rack::engine::PortInfo* info : infos)
            check(info->description.find("hannel " + std::to_string(c + 1) + "'s") != std::string::npos,
                  "\"" + info->getName() + "\" keeps the description naming channel " + std::to_string(c + 1) + ", not \"" + info->description + "\"");
    }
    m->renameChannel(2, "BASS");                                    // as the name field renames it
    checkNames(2, "BASS", "renamed BASS");
    checkNames(3, "CHANNEL 4", "beside a rename");
    PolyQuanta* saved = new PolyQuanta();
    saved->names.names[7] = "LEAD";
    json_t* patch = saved->dataToJson();
    m->dataFromJson(patch);
    checkNames(7, "LEAD", "loaded as LEAD");
    checkNames(2, "CHANNEL 3", "after a load of a patch naming it so");
    json_decref(patch);
    delete saved;
    delete m;
}

// The label under the jack of kind `kind` and id `id` on the panel laid out by `t`: the nearest label below it, in its
// strip, on its centre line, or "" if it has none
std::string labelUnderJack(const hi::ui::layout::Table& t, hi::ui::layout::Kind kind, int id) {
    using namespace hi::ui::layout;
    const Item* jack = nullptr;
    for (const Item& it : t)
        if (it.kind == kind && it.id == id) jack = &it;
    if (!jack) return std::string();
    const Item* under = nullptr;
    for (const Item& it : t)
        if (it.kind == Kind::Label && it.frame == jack->frame && std::fabs(it.x - jack->x) < 1e-3f && it.top() >= jack->bottom() &&
            (!under || it.top() < under->top()))
            under = &it;
    return under ? under->text : std::string();
}

// A theme builder pick of color `c`, its place among the nine (hi::ui::kPanelColors)
int builderPick(hi::ui::PanelColor c) {
    for (int i = 0; i < hi::ui::kPanelColorCount; ++i)
        if (hi::ui::kPanelColors[i] == c) return i;
    return hi::ui::layout::kFromTheme;
}

// The Panel section's theme builder in `menu`, PolyQuanta `m`'s menu given the export, and what a panel of layout `t`
// and its components draw by its picks, as checkPanelMenu describes them.
void checkThemeBuilder(rack::ui::Menu* menu, PolyQuanta* m, const hi::ui::layout::Table& t) {
    using namespace hi::ui::layout;
    using hi::ui::PanelColor;
    using hi::ui::ComponentRole;
    typedef PolyQuanta P;
    auto same = [](NVGcolor a, NVGcolor b) { return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a; };
    // A frame of each kind, in FrameKind's order, a label in each, a divider, the title, the marks and the logo
    const Item* frames[3] = {};
    const Item* labels[3] = {};
    const Item* divider = nullptr;
    const Item* title = nullptr;
    const Item* marks = nullptr;
    const Item* logo = nullptr;
    for (const Item& it : t)
        if (it.kind == Kind::Frame && !frames[(int)it.frameKind]) frames[(int)it.frameKind] = &it;
    for (const Item& it : t) {
        if (it.kind == Kind::Label && it.frame >= 0 && !labels[(int)t[(size_t)it.frame].frameKind]) labels[(int)t[(size_t)it.frame].frameKind] = &it;
        if (it.kind == Kind::Divider && !divider) divider = &it;
        if (it.kind == Kind::Art && it.id == kArtTitle) title = &it;
        if (it.kind == Kind::Art && it.id == kArtMarks && !marks) marks = &it;
        if (it.kind == Kind::Art && it.id == kArtLogo) logo = &it;
    }
    check(frames[0] && frames[1] && frames[2] && labels[0] && labels[1] && labels[2] && divider && title && marks && logo,
          "the layout has sections, input strips and output strips, each with labels, dividers, a title, marks and a logo");
    if (!frames[0] || !frames[1] || !frames[2] || !labels[0] || !labels[1] || !labels[2] || !divider || !title || !marks || !logo) return;
    check(divider->frame >= 0 && t[(size_t)divider->frame].frameKind == FrameKind::Section, "the first divider is in a section");
    const hi::ui::Theme pick = m->panelTheme;
    // Whether the panel draws in `panel` and prints in `print`: its background, sections and input strips in the
    // panel color, its output strips in the print color, every label, divider, title and mark in the print color at
    // full strength, but the output strips' labels in the panel color, and the logo in its own colors
    auto draws = [&](PanelColor panel, PanelColor print) {
        const NVGcolor p = colorOf(panel), s = colorOf(print), any = nvgRGB(0x12, 0x34, 0x56);
        return same(panelColor(pick, 0), p) && same(silkscreenColor(pick, 0), s) && frameFill(*frames[0], pick) == panel &&
               frameFill(*frames[1], pick) == panel && frameFill(*frames[2], pick) == print && printPaint(t, *labels[0], pick) == print &&
               printPaint(t, *labels[1], pick) == print && printPaint(t, *labels[2], pick) == panel && printPaint(t, *divider, pick) == print &&
               same(artShapeColor(*title, any, s), s) && same(artShapeColor(*marks, any, s), s) &&
               same(artShapeColor(*logo, nvgRGB(0, 0, 0), s), nvgRGB(0, 0, 0)) &&
               same(artShapeColor(*logo, nvgRGB(0xEF, 0x7F, 0x22), s), nvgRGB(0xEF, 0x7F, 0x22));
    };
    // Whether every knob, jack and screw, of any channel, id or corner, takes its color by the look's rule
    auto componentsByRule = [&]() {
        const hi::ui::PanelLook look = panelLook(pick);
        bool ok = true;
        for (int c = -1; c < kBuilderChannels; ++c) ok = ok && hi::ui::roleColor(look, ComponentRole::Knob) == knobColor(pick, c, 0);
        for (int id = -1; id <= kBuilderJacks; ++id)
            ok = ok && hi::ui::roleColor(look, ComponentRole::InputJack) == jackColor(pick, false, id, 0) &&
                 hi::ui::roleColor(look, ComponentRole::OutputJack) == jackColor(pick, true, id, 0);
        for (int c = 0; c <= kScrewCornerCount; ++c)
            ok = ok && hi::ui::roleColor(look, ComponentRole::Screw) == screwColor(pick, (ScrewCorner)c, 0);
        return ok;
    };
    // The module's theme's look, one of the colors, its paints' colors
    const hi::ui::PanelLook startLook = hi::ui::themeLook(shownTheme(pick));
    const struct { PanelColor panel, silkscreen; } start = {startLook.panel.at(0), startLook.silkscreen.at(0)};
    check(themeBuilder == ThemeBuilder() && draws(start.panel, start.silkscreen) && componentsByRule() &&
              themeBuilder.switches == ComponentLook::Rack && themeBuilder.buttons == ComponentLook::Rack,
          "at first, every panel draws in its theme's look, its knobs, jacks and screws by the look's rule, and the switches "
          "and buttons are Rack's");

    hi::ui::menu::StayOpenItem* builder = itemInSection(menu, "Panel", "Theme builder");
    rack::ui::Menu* rows = builder ? builder->createChildMenu() : nullptr;
    check(rows != nullptr, "the Panel section has Theme builder ▸");
    if (!rows) return;
    check(sortedTextsOf(rows) == std::vector<std::string>({"Buttons", "Clear picks", "Jacks", "Knobs", "Panel color", "Screws",
                                                           "Silkscreen color", "Switches"}),
          "Theme builder offers Clear picks, the panel and silkscreen colors, the knobs, jacks and screws, and the switches' "
          "and buttons' looks");
    // A click on row `row` of `sub`, `item`'s submenu, which ticks it and shows `value` as the item's, changes nothing
    // in the module and records no step
    auto pickRowOf = [&](hi::ui::menu::StayOpenItem* item, rack::ui::Menu* sub, const std::string& row, const std::string& value) {
        hi::ui::menu::StayOpenItem* r = itemNamed(sub, row);
        check(r != nullptr, item->getText() + " has " + row);
        if (!r) return;
        json_t* before = APP->engine->moduleToJson(m);
        checkNoStep([r]{ click(r); }, item->getText() + " " + row);
        json_t* after = APP->engine->moduleToJson(m);
        check(json_equal(before, after), item->getText() + " " + row + " changes nothing in the module");
        json_decref(before);
        json_decref(after);
        check(r->isChecked() && item->getRightText() == value, item->getText() + " " + row + " is ticked and shown as " + value);
    };
    // The nine colors' rows, and `unpicked` first
    auto colorRows = [](const std::string& unpicked) {
        std::vector<std::string> want = {unpicked};
        for (PanelColor c : hi::ui::kPanelColors) want.push_back(hi::ui::panelColorName(c));
        std::sort(want.begin(), want.end());
        return want;
    };
    // A color item named `name` in `holder`, opened, which offers `unpicked` and the nine colors and shows `unpicked`
    struct Opened {
        hi::ui::menu::StayOpenItem* item = nullptr;
        rack::ui::Menu* sub = nullptr;
        ~Opened() { delete sub; }
    };
    auto openColor = [&](rack::ui::Menu* holder, const std::string& name, const std::string& unpicked, Opened& o) {
        o.item = holder ? itemNamed(holder, name) : nullptr;
        o.sub = o.item ? o.item->createChildMenu() : nullptr;
        check(o.sub && sortedTextsOf(o.sub) == colorRows(unpicked) && o.item->getRightText() == unpicked,
              name + " offers " + unpicked + " and the nine colors, " + unpicked + " shown at first");
        return o.sub != nullptr;
    };
    auto name = [](PanelColor c) { return std::string(hi::ui::panelColorName(c)); };
    // Whether row `row` of `sub` is greyed with `reason` as its right-hand text
    auto greyed = [](rack::ui::Menu* sub, const std::string& row, const std::string& reason) {
        hi::ui::menu::StayOpenItem* r = itemNamed(sub, row);
        if (!r) return false;
        r->refresh();
        return r->disabled && r->rightText == reason;
    };
    // Whether no row of `sub` but `row` is greyed
    auto onlyGreyed = [&](rack::ui::Menu* sub, const std::string& row) {
        for (PanelColor c : hi::ui::kPanelColors) {
            hi::ui::menu::StayOpenItem* r = itemNamed(sub, name(c));
            if (!r) return false;
            r->refresh();
            if (r->disabled != (name(c) == row)) return false;
        }
        return true;
    };

    // The panel and silkscreen colors, each greyed on the other's, since the print would vanish
    {
        Opened panel, print;
        if (openColor(rows, "Panel color", "Theme's", panel) && openColor(rows, "Silkscreen color", "Theme's", print)) {
            check(greyed(panel.sub, name(start.silkscreen), "the print's") && onlyGreyed(panel.sub, name(start.silkscreen)),
                  "Panel color greys only the print's color, " + name(start.silkscreen) + ", saying so");
            check(greyed(print.sub, name(start.panel), "the panel's") && onlyGreyed(print.sub, name(start.panel)),
                  "Silkscreen color greys only the panel's color, " + name(start.panel) + ", saying so");
            pickRowOf(panel.item, panel.sub, "Red", "Red");
            check(draws(PanelColor::Red, start.silkscreen) && componentsByRule() && screwColor(pick, ScrewCorner::None, 0) == PanelColor::Red,
                  "Panel color Red draws the panel red with its print kept, its screws and output jacks red by the rule");
            check(greyed(print.sub, "Red", "the panel's") && onlyGreyed(print.sub, "Red"), "Silkscreen color then greys Red alone");
            pickRowOf(print.item, print.sub, "White", "White");
            check(draws(PanelColor::Red, PanelColor::White) && componentsByRule() && knobColor(pick, 0, 0) == PanelColor::White,
                  "Silkscreen color White prints white on the red panel, its knobs and input jacks white by the rule");
            pickRowOf(panel.item, panel.sub, "Theme's", "Theme's");
            pickRowOf(print.item, print.sub, "Theme's", "Theme's");
            check(draws(start.panel, start.silkscreen) && componentsByRule(), "Theme's for both draws the theme's look again");
        }
    }

    // The knobs, all of them and each channel's
    {
        hi::ui::menu::StayOpenItem* knobs = itemNamed(rows, "Knobs");
        rack::ui::Menu* sub = knobs ? knobs->createChildMenu() : nullptr;
        std::vector<std::string> want = {"All"};
        for (int c = 1; c <= P::kChannels; ++c) want.push_back("Channel " + std::to_string(c));
        std::sort(want.begin(), want.end());
        check(sub && sortedTextsOf(sub) == want, "Knobs offers All and each channel");
        Opened all, third;
        if (sub && openColor(sub, "All", "Theme's", all) && openColor(sub, "Channel 3", "All's", third)) {
            pickRowOf(all.item, all.sub, "Violet", "Violet");
            bool violet = true;
            for (int c = -1; c < P::kChannels; ++c) violet = violet && knobColor(pick, c, 0) == PanelColor::Violet;
            check(violet, "Knobs All Violet colors every knob violet");
            pickRowOf(third.item, third.sub, "White", "White");
            check(knobColor(pick, 2, 0) == PanelColor::White && knobColor(pick, 1, 0) == PanelColor::Violet && knobColor(pick, 3, 0) == PanelColor::Violet &&
                      knobColor(pick, -1, 0) == PanelColor::Violet,
                  "Knobs Channel 3 White colors channel 3's knobs white alone, the others keeping All's");
            pickRowOf(third.item, third.sub, "All's", "All's");
            pickRowOf(all.item, all.sub, "Theme's", "Theme's");
            check(componentsByRule(), "Theme's and All's put the knobs back on the rule");
        }
        delete sub;
    }

    // The jacks, the inputs and the outputs together, and each one by the label under it on the panel, in its section
    {
        hi::ui::menu::StayOpenItem* jacks = itemNamed(rows, "Jacks");
        rack::ui::Menu* sub = jacks ? jacks->createChildMenu() : nullptr;
        std::vector<std::string> want = {"Inputs", "Outputs"};
        bool inSections = sub != nullptr;
        for (int i = 0; i < P::INPUTS_LEN; ++i) {
            want.push_back(labelUnderJack(t, Kind::Input, i));
            inSections = inSections && !want.back().empty() && itemInSection(sub, "Inputs", want.back());
        }
        for (int i = 0; i < P::OUTPUTS_LEN; ++i) {
            want.push_back(labelUnderJack(t, Kind::Output, i));
            inSections = inSections && !want.back().empty() && itemInSection(sub, "Outputs", want.back());
        }
        std::sort(want.begin(), want.end());
        check(sub && sortedTextsOf(sub) == want && std::adjacent_find(want.begin(), want.end()) == want.end() && inSections,
              "Jacks offers Inputs, Outputs and each jack by its own panel label, the inputs under Inputs and the outputs under Outputs");
        Opened inputs, outputs, mod, change;
        const std::string modName = labelUnderJack(t, Kind::Input, P::MOD_INPUT), changeName = labelUnderJack(t, Kind::Output, P::CHANGE_OUTPUT);
        if (sub && openColor(sub, "Inputs", "Theme's", inputs) && openColor(sub, "Outputs", "Theme's", outputs) &&
            openColor(sub, modName, "Inputs'", mod) && openColor(sub, changeName, "Outputs'", change)) {
            const PanelColor outputRule = hi::ui::roleColor(panelLook(pick), ComponentRole::OutputJack).at(0);
            pickRowOf(inputs.item, inputs.sub, "Green", "Green");
            check(jackColor(pick, false, P::CH_INPUT, 0) == PanelColor::Green && jackColor(pick, false, P::MOD_INPUT, 0) == PanelColor::Green &&
                      jackColor(pick, true, P::CH_OUTPUT, 0) == outputRule,
                  "Jacks Inputs Green colors every input green, the outputs kept");
            pickRowOf(outputs.item, outputs.sub, "Blue", "Blue");
            check(jackColor(pick, true, P::CH_OUTPUT, 0) == PanelColor::Blue && jackColor(pick, false, P::CH_INPUT, 0) == PanelColor::Green,
                  "Jacks Outputs Blue colors every output blue");
            pickRowOf(mod.item, mod.sub, "Red", "Red");
            pickRowOf(change.item, change.sub, "Yellow", "Yellow");
            check(jackColor(pick, false, P::MOD_INPUT, 0) == PanelColor::Red && jackColor(pick, false, P::MOD_INPUT + 1, 0) == PanelColor::Green &&
                      jackColor(pick, true, P::CHANGE_OUTPUT, 0) == PanelColor::Yellow && jackColor(pick, true, P::CHANGE_OUTPUT + 1, 0) == PanelColor::Blue,
                  "a jack's own pick colors that jack alone, the others keeping their group's");
            pickRowOf(mod.item, mod.sub, "Inputs'", "Inputs'");
            pickRowOf(change.item, change.sub, "Outputs'", "Outputs'");
            pickRowOf(inputs.item, inputs.sub, "Theme's", "Theme's");
            pickRowOf(outputs.item, outputs.sub, "Theme's", "Theme's");
            check(componentsByRule(), "Theme's and the groups' rows put the jacks back on the rule");
        }
        delete sub;
    }

    // The screws, all of them and each corner's
    {
        hi::ui::menu::StayOpenItem* screws = itemNamed(rows, "Screws");
        rack::ui::Menu* sub = screws ? screws->createChildMenu() : nullptr;
        check(sub && sortedTextsOf(sub) == std::vector<std::string>({"All", "Bottom left", "Bottom right", "Top left", "Top right"}),
              "Screws offers All and each corner");
        Opened all, corner;
        if (sub && openColor(sub, "All", "Theme's", all) && openColor(sub, "Bottom right", "All's", corner)) {
            pickRowOf(all.item, all.sub, "Indigo", "Indigo");
            pickRowOf(corner.item, corner.sub, "White", "White");
            check(screwColor(pick, ScrewCorner::BottomRight, 0) == PanelColor::White && screwColor(pick, ScrewCorner::TopLeft, 0) == PanelColor::Indigo &&
                      screwColor(pick, ScrewCorner::None, 0) == PanelColor::Indigo,
                  "Screws All Indigo colors every screw indigo but the bottom right one, which its own White colors white");
            pickRowOf(corner.item, corner.sub, "All's", "All's");
            pickRowOf(all.item, all.sub, "Theme's", "Theme's");
            check(componentsByRule(), "Theme's and All's put the screws back on the rule");
        }
        delete sub;
    }

    // The switches' and the buttons' looks
    for (const auto& c : {std::make_pair(std::string("Switches"), &themeBuilder.switches), std::make_pair(std::string("Buttons"), &themeBuilder.buttons)}) {
        hi::ui::menu::StayOpenItem* item = itemNamed(rows, c.first);
        rack::ui::Menu* sub = item ? item->createChildMenu() : nullptr;
        check(sub && sortedTextsOf(sub) == std::vector<std::string>({"Rack's", "SVG dark", "SVG light"}) && item->getRightText() == "Rack's",
              c.first + " offers Rack's, shown at first, SVG light and SVG dark");
        if (sub) {
            const std::pair<std::string, ComponentLook> looks[] = {
                {"SVG light", ComponentLook::SvgLight}, {"SVG dark", ComponentLook::SvgDark}, {"Rack's", ComponentLook::Rack}};
            for (const auto& look : looks) {
                pickRowOf(item, sub, look.first, look.first);
                check(*c.second == look.second, c.first + " " + look.first + " picks that look");
            }
        }
        delete sub;
    }

    // Clear picks: greyed while nothing is picked, it clears both colors and every component pick, keeping the
    // switches' and buttons' looks, so the panel draws its theme's look again, changing nothing in the module and
    // recording no step
    hi::ui::menu::StayOpenItem* clear = itemNamed(rows, "Clear picks");
    check(clear && greyed(rows, "Clear picks", kNoBuilderPicksReason), "Clear picks is greyed, with its reason as its right-hand text, at first");
    if (clear) {
        themeBuilder.panel = builderPick(PanelColor::Red);
        themeBuilder.silkscreen = builderPick(PanelColor::White);
        themeBuilder.knobs = themeBuilder.screwCorners[0] = themeBuilder.inputJacks[0] = builderPick(PanelColor::Yellow);
        themeBuilder.switches = ComponentLook::SvgDark;
        themeBuilder.buttons = ComponentLook::SvgLight;
        clear->refresh();
        check(!clear->disabled, "Clear picks is enabled once a color is picked");
        json_t* before = APP->engine->moduleToJson(m);
        checkNoStep([clear]{ click(clear); }, "Theme builder Clear picks");
        json_t* after = APP->engine->moduleToJson(m);
        check(json_equal(before, after), "Clear picks changes nothing in the module");
        json_decref(before);
        json_decref(after);
        check(draws(start.panel, start.silkscreen) && componentsByRule() && themeBuilder.switches == ComponentLook::SvgDark &&
                  themeBuilder.buttons == ComponentLook::SvgLight && greyed(rows, "Clear picks", kNoBuilderPicksReason),
              "Clear picks draws the theme's look again, every component by the rule, keeps the switches' and buttons' looks, "
              "and is greyed again");
        themeBuilder.switches = themeBuilder.buttons = ComponentLook::Rack;
        check(themeBuilder == ThemeBuilder(), "the builder's picks are all as at first again");
    }
    delete rows;
}

// PolyQuanta's Panel section offers "Theme ▸" (Panel theme in docs/design.md), which checkThemePicks drives, "Display
// color ▸" (Lit displays) and "Output units ▸", and in a dev build "Theme builder ▸" and the layout export, Rack's own
// item, which closes the menu, runs the export given and records no step, while a release build offers neither, even
// given an export (Dev-build tools). The export itself isn't run, since it writes into Rack's user folder.
// - The theme builder belongs to no module, though the module's menu is built in the module's scope, so a pick reads
//   no module's JSON. It offers Clear picks, the panel and silkscreen colors, the knobs, all and each channel's, the jacks,
//   the inputs, the outputs and each jack, the screws, all and each corner's, and the switches' and buttons' looks,
//   each pick ticked and shown as its value, changing nothing in the module and recording no step. Every panel draws
//   in its theme's look at first, its components by the look's rule (Panel theme). The panel color greys the print's
//   color and the silkscreen color the panel's, with the reason as their right-hand text. A component's own pick wins
//   over its group's, which wins over the rule. Clear picks, greyed while nothing is picked, clears the colors and every
//   component pick, keeping the switches' and buttons' looks.
// - The panel draws each shown theme's look, Light its color's panel with black print and Dark a black panel printed
//   in its color, for each part of a pick on Default or its own, and Auto, under Rack's dark panel setting off and on,
//   with the plugin's default Orange in Auto: its background in the panel color, and the title, art on the panel's
//   background, and a label in a section in the print color.
void checkPanelMenu() {
    using namespace hi::ui::layout;
    using hi::ui::Theme;
    PolyQuanta* m = addedModule();
    const Table t = polyQuantaLayout();
    const Item* title = nullptr;
    const Item* inSection = nullptr;
    for (const Item& it : t) {
        if (it.kind == Kind::Art && it.text == "res/PolyQuantaTitle.svg") title = &it;
        else if (it.kind == Kind::Label && it.frame >= 0 && !inSection) inSection = &it;
    }
    auto same = [](NVGcolor a, NVGcolor b) { return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a; };
    const std::string exportText = "Export layout SVG (user folder)";
    int exports = 0;
    rack::ui::Menu* menu = new rack::ui::Menu;
    rack::ui::Menu* releaseMenu = new rack::ui::Menu;
    {
        hi::ui::menu::ModuleScope owner(m);
        appendPanelMenu(menu, m, true, [&exports]{ ++exports; });
        appendPanelMenu(releaseMenu, m, false, [&exports]{ ++exports; });
    }
    auto itemCount = [](rack::ui::Menu* in) {
        int n = 0;
        for (rack::widget::Widget* w : in->children) if (dynamic_cast<rack::ui::MenuItem*>(w)) ++n;
        return n;
    };
    hi::ui::menu::StayOpenItem* themeItem = itemInSection(menu, "Panel", "Theme");
    hi::ui::menu::StayOpenItem* displayItem = itemInSection(menu, "Panel", "Display color");
    hi::ui::menu::StayOpenItem* unitsItem = itemInSection(menu, "Panel", "Output units");
    rack::ui::MenuItem* exportItem = closingItemInSection(menu, "Panel", exportText);
    hi::ui::menu::StayOpenItem* builderItem = itemInSection(menu, "Panel", "Theme builder");
    check(themeItem && displayItem && unitsItem && exportItem && builderItem && itemCount(menu) == 5,
          "in a dev build, the Panel section has Theme, Display color, Output units, Theme builder and the layout export, "
          "which closes the menu");
    check(itemInSection(releaseMenu, "Panel", "Theme") && itemInSection(releaseMenu, "Panel", "Display color") &&
              itemInSection(releaseMenu, "Panel", "Output units") && itemCount(releaseMenu) == 3,
          "in a release build, given an export too, the Panel section has Theme, Display color and Output units only");
    check(themeItem && themeItem->owner.module == m && builderItem && builderItem->owner.module == nullptr,
          "the theme builder belongs to no module, though Theme belongs to the module whose menu it's in");
    if (exportItem) checkNoStep([exportItem]{ click(exportItem); }, "the layout export");
    check(exports == 1, "the layout export runs the export it's given, once, not " + std::to_string(exports) + " times");
    checkThemeBuilder(menu, m, t);
    delete releaseMenu;
    delete menu;

    const bool preferDark = rack::settings::preferDarkPanels;
    const Theme pluginDefault = hi::ui::defaultTheme();
    hi::ui::setDefaultTheme(hi::ui::Theme("orange", ThemeMode::Auto));
    // Each pick under Rack's dark panel setting off and on, with the plugin's default Orange in Auto, the theme it
    // shows, and that theme's panel and print colors
    using hi::ui::PanelColor;
    const struct { Theme pick; bool rackDark; Theme shown; PanelColor panel, print; } picks[] = {
        {Theme(), false, hi::ui::Theme("orange", ThemeMode::Light), PanelColor::Orange, PanelColor::Black},
        {Theme(), true, hi::ui::Theme("orange", ThemeMode::Dark), PanelColor::Black, PanelColor::Orange},
        {hi::ui::Theme("red", ThemeMode::Dark), false, hi::ui::Theme("red", ThemeMode::Dark), PanelColor::Black, PanelColor::Red},
        {hi::ui::Theme("red", ThemeMode::Dark), true, hi::ui::Theme("red", ThemeMode::Dark), PanelColor::Black, PanelColor::Red},
        {hi::ui::Theme("white", ThemeMode::Light), true, hi::ui::Theme("white", ThemeMode::Light), PanelColor::White, PanelColor::Black},
        {hi::ui::Theme("blue", ThemeMode::Auto), false, hi::ui::Theme("blue", ThemeMode::Light), PanelColor::Blue, PanelColor::Black},
        {hi::ui::Theme("blue", ThemeMode::Auto), true, hi::ui::Theme("blue", ThemeMode::Dark), PanelColor::Black, PanelColor::Blue},
        {hi::ui::Theme("violet", ThemeMode::Default), true, hi::ui::Theme("violet", ThemeMode::Dark), PanelColor::Black, PanelColor::Violet},
        {hi::ui::Theme("", ThemeMode::Light), true, hi::ui::Theme("orange", ThemeMode::Light), PanelColor::Orange, PanelColor::Black}};
    auto name = [](PanelColor c) { return std::string(hi::ui::panelColorName(c)); };
    for (const auto& p : picks) {
        m->panelTheme = p.pick;
        rack::settings::preferDarkPanels = p.rackDark;
        const std::string where = themeName(p.pick) + (p.rackDark ? " with Rack's dark panels on" : " with Rack's dark panels off");
        check(shownTheme(m->panelTheme) == p.shown, where + " shows " + themeName(p.shown));
        const NVGcolor panel = colorOf(p.panel), print = colorOf(p.print);
        check(same(panelColor(m->panelTheme, 0), panel), "the panel draws " + name(p.panel) + " on " + where);
        check(title && title->id == kArtTitle && same(silkscreenColor(m->panelTheme, 0), print), "the title reads " + name(p.print) + " on " + where);
        check(inSection && printPaint(t, *inSection, m->panelTheme) == p.print, "a label in a section reads " + name(p.print) + " on " + where);
    }
    m->panelTheme = Theme();
    rack::settings::preferDarkPanels = preferDark;
    hi::ui::setDefaultTheme(pluginDefault);
    removeModule(m);
}

// The menu's section labels, in order.
std::vector<std::string> sectionLabels(rack::ui::Menu* menu) {
    std::vector<std::string> out;
    for (rack::widget::Widget* w : menu->children)
        if (auto* label = dynamic_cast<rack::ui::MenuLabel*>(w)) out.push_back(label->text);
    return out;
}
// Whether the menu's section labelled `section` offers exactly the items whose texts start with `starts`, one each,
// counting Rack's own items too.
bool sectionOffers(rack::ui::Menu* menu, const std::string& section, const std::vector<std::string>& starts) {
    std::vector<std::string> texts;
    bool inSection = false;
    for (rack::widget::Widget* w : menu->children) {
        if (auto* label = dynamic_cast<rack::ui::MenuLabel*>(w)) inSection = label->text == section;
        else if (!inSection) continue;
        else if (auto* item = dynamic_cast<rack::ui::MenuItem*>(w)) {
            auto* stayOpen = dynamic_cast<hi::ui::menu::StayOpenItem*>(item);
            texts.push_back(stayOpen ? stayOpen->getText() : item->text);
        }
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
    rack::ui::Menu* menu = new rack::ui::Menu;
    appendModuleMenu(menu, m, false, std::function<void()>());
    check(sectionLabels(menu) == std::vector<std::string>({"Quantization", "Output", "Panel"}),
          "the module menu's sections run Quantization, Output and Panel");
    check(sectionOffers(menu, "Quantization", {"Signal chain", "Round", "Stickiness", "Strum"}),
          "the Quantization section offers Signal chain, Round, Stickiness and Strum");
    check(sectionOffers(menu, "Output", {"Channels"}), "the Output section offers only Channels");
    delete menu;
    removeModule(m);
}

// Rack's own scene, with its rack, for a check that builds module widgets, and Rack's own assets in the stand-in folder
// tests/harness/assets, for the screws' SVG, which the SDK doesn't ship, so a screw has a size and sits centred where
// it's placed, as in Rack. Both are put back as they were once it goes.
struct WidgetScene {
    rack::app::Scene* scene = newRackScene();
    rack::app::Scene* was = APP->scene;
    const std::string systemDir = rack::asset::systemDir;
    WidgetScene() {
        APP->scene = scene;
        rack::asset::systemDir = std::string(PQ_REPO) + "/tests/harness/assets";
    }
    ~WidgetScene() {
        APP->scene = was;
        deleteRackScene(scene);
        rack::asset::systemDir = systemDir;
    }
    WidgetScene(const WidgetScene&) = delete;
    WidgetScene& operator=(const WidgetScene&) = delete;
};

// A nanovg context that draws nothing and records the paint and the blend of each fill and stroke drawn through it,
// in their order, so a check can work out what a widget's paint comes to over any colour under it (blendedOver).
struct RecordingContext {
    struct Paint {
        bool stroke;
        NVGcolor color;                        // the paint's inner colour, as nanovg hands it to its back end
        NVGcompositeOperationState blend;
        float width;                           // a stroke's width, in px, or 0 for a fill
        // The shape's bounds, left, top, right and foot, in px: a fill's, as nanovg hands them to its back end, or a
        // stroke's middle line's, its outline's less half its width and its fringe
        float bounds[4];
    };
    std::vector<Paint> paints;
    NVGcontext* vg = nullptr;
    RecordingContext() {
        NVGparams params;
        std::memset(&params, 0, sizeof(params));
        params.userPtr = this;
        params.edgeAntiAlias = 1;
        params.renderCreate = [](void*, void*) { return 1; };
        params.renderCreateTexture = [](void*, int, int, int, int, const unsigned char*) { return 1; };
        params.renderDeleteTexture = [](void*, int) { return 1; };
        params.renderUpdateTexture = [](void*, int, int, int, int, int, const unsigned char*) { return 1; };
        params.renderGetTextureSize = [](void*, int, int* w, int* h) {
            *w = *h = 512;
            return 1;
        };
        params.renderViewport = [](void*, float, float, float) {};
        params.renderCancel = [](void*) {};
        params.renderFlush = [](void*) {};
        params.renderFill = [](void* self, NVGpaint* paint, NVGcompositeOperationState blend, NVGscissor*, float, const float* bounds,
                               const NVGpath*, int) {
            static_cast<RecordingContext*>(self)->paints.push_back({false, paint->innerColor, blend, 0.f, {bounds[0], bounds[1], bounds[2], bounds[3]}});
        };
        params.renderStroke = [](void* self, NVGpaint* paint, NVGcompositeOperationState blend, NVGscissor*, float fringe, float width,
                                 const NVGpath* paths, int npaths) {
            Paint p = {true, paint->innerColor, blend, width, {INFINITY, INFINITY, -INFINITY, -INFINITY}};
            for (int i = 0; i < npaths; ++i)
                for (int v = 0; v < paths[i].nstroke; ++v) {
                    const NVGvertex& at = paths[i].stroke[v];
                    p.bounds[0] = std::min(p.bounds[0], at.x); p.bounds[1] = std::min(p.bounds[1], at.y);
                    p.bounds[2] = std::max(p.bounds[2], at.x); p.bounds[3] = std::max(p.bounds[3], at.y);
                }
            const float half = (width + fringe) * 0.5f;
            p.bounds[0] += half; p.bounds[1] += half; p.bounds[2] -= half; p.bounds[3] -= half;
            static_cast<RecordingContext*>(self)->paints.push_back(p);
        };
        params.renderTriangles = [](void*, NVGpaint*, NVGcompositeOperationState, NVGscissor*, const NVGvertex*, int, float) {};
        params.renderDelete = [](void*) {};
        vg = nvgCreateInternal(&params, nullptr);
        // A fine device ratio, so no stroke is thinner than nanovg's fringe, which would fade its paint
        nvgBeginFrame(vg, 2000.f, 2000.f, 8.f);
    }
    ~RecordingContext() {
        nvgCancelFrame(vg);
        nvgDeleteInternal(vg);
    }
    RecordingContext(const RecordingContext&) = delete;
    RecordingContext& operator=(const RecordingContext&) = delete;
    // Draw arguments for it, clipping nothing, outside any framebuffer, as Rack draws the rack
    rack::widget::Widget::DrawArgs args() const {
        rack::widget::Widget::DrawArgs a;
        a.vg = vg;
        a.clipBox = rack::math::Rect(rack::math::Vec(-1e4f, -1e4f), rack::math::Vec(2e4f, 2e4f));
        a.fb = nullptr;
        return a;
    }
};

// The colour paint `src` comes to over opaque `dst` with blend `blend`, as nanovg's GL back end blends it, which
// premultiplies the paint by its alpha first
NVGcolor blendedOver(NVGcolor src, NVGcolor dst, NVGcompositeOperationState blend) {
    const float a = src.a, s[3] = {src.r * a, src.g * a, src.b * a}, d[3] = {dst.r, dst.g, dst.b};
    auto factor = [&](int f, int i) -> float {
        switch (f) {
            case NVG_ZERO: return 0.f;
            case NVG_ONE: return 1.f;
            case NVG_SRC_COLOR: return s[i];
            case NVG_ONE_MINUS_SRC_COLOR: return 1.f - s[i];
            case NVG_DST_COLOR: return d[i];
            case NVG_ONE_MINUS_DST_COLOR: return 1.f - d[i];
            case NVG_SRC_ALPHA: return a;
            case NVG_ONE_MINUS_SRC_ALPHA: return 1.f - a;
            case NVG_DST_ALPHA: return 1.f;
            case NVG_ONE_MINUS_DST_ALPHA: return 0.f;
            default: return 0.f;
        }
    };
    float out[3];
    for (int i = 0; i < 3; ++i) out[i] = rack::math::clamp(s[i] * factor(blend.srcRGB, i) + d[i] * factor(blend.dstRGB, i), 0.f, 1.f);
    return nvgRGBf(out[0], out[1], out[2]);
}
bool closeColors(NVGcolor a, NVGcolor b) {
    return std::fabs(a.r - b.r) < 1e-4f && std::fabs(a.g - b.g) < 1e-4f && std::fabs(a.b - b.b) < 1e-4f;
}
bool isLightBlend(NVGcompositeOperationState blend) {
    return blend.srcRGB == NVG_ONE_MINUS_DST_COLOR && blend.dstRGB == NVG_ONE;
}
// Whether `blend` is nanovg's usual one, which paints its colour over what's under it by its alpha
bool isNormalBlend(NVGcompositeOperationState blend) {
    return blend.srcRGB == NVG_ONE && blend.dstRGB == NVG_ONE_MINUS_SRC_ALPHA;
}
// A display's background in display color `color`, by the core's rule (hi::ui::displayBackground)
NVGcolor backgroundOf(hi::ui::LitColor color) {
    const hi::ui::Rgb rgb = hi::ui::displayBackground(color);
    return nvgRGB(rgb.r, rgb.g, rgb.b);
}

// The plugin's own SVG component `name` in its version `variant`, such as "black" or "light", and its frame `frame`, if
// any, from the repo
std::shared_ptr<rack::window::Svg> ownComponentSvg(const std::string& name, const std::string& variant, int frame = -1) {
    return rack::window::Svg::load(hi::ui::layout::componentSvgPath(name, variant, frame));
}
// Rack's component SVG `file`, one of the harness's stand-ins
std::shared_ptr<rack::window::Svg> rackComponentSvg(const std::string& file) {
    return rack::window::Svg::load(rack::asset::system("res/ComponentLibrary/" + file));
}
// Whether `fb`, marked drawn, is marked to draw again once `w` steps
bool redrawsOnStep(rack::widget::FramebufferWidget* fb, rack::widget::Widget* w) {
    fb->dirty = false;
    w->step();
    return fb->dirty;
}

// Points the plugin at the repo while it lives, where its own SVGs are, and back at the test folder after
struct PluginInRepo {
    rack::plugin::Plugin* plugin = modelPolyQuanta->plugin;
    const std::string testPath = plugin->path;
    PluginInRepo() { plugin->path = PQ_REPO; }
    ~PluginInRepo() { plugin->path = testPath; }
};

// Every SVG in res/components/ uses only what Rack draws, and draws it as the panel preview's rsvg-convert does, so the
// preview shows what Rack shows:
// - only the elements nanosvg reads, svg, defs, g, path, rect, circle, ellipse, line, polyline, polygon, linearGradient,
//   radialGradient and stop (nsvg__startElement in the SDK's dep/include/nanosvg.h), so no text, filter, mask, clip path,
//   use, image or pattern;
// - only the attributes the plugin's SVGs need among those nanosvg reads (nsvg__parseAttr and nsvg__parseGradient), so
//   no class, filter, mask or clip-path, which nanosvg skips, no style, which nanosvg reads but this check doesn't, so
//   no fill or stroke hides from it there, and no fx, fy, spreadMethod or dashes, which Rack's svgDraw skips
//   (https://github.com/VCVRack/Rack/blob/v2.6.6/src/window/Svg.cpp);
// - gradients of two stops at most, since svgDraw paints only a gradient's first and last;
// - no gradient stroke, which svgDraw doesn't paint;
// - fill-rule="evenodd" on a path of more than one sub-path, since svgDraw makes an inner sub-path a hole by crossing
//   parity whatever the rule, as evenodd does;
// - fill="none" on a line, which no SVG renderer fills, but nanosvg gives the black fill every shape has unless it
//   says otherwise (nsvg__createParser) and svgDraw fills any shape with a fill, open or not, so nanovg draws its
//   antialiased fringe along the line, solid black over whatever its stroke draws.
void checkComponentSvgsDrawable() {
    static const std::set<std::string> elements = {"svg", "defs", "g", "path", "rect", "circle", "ellipse", "line", "polyline",
                                                   "polygon", "linearGradient", "radialGradient", "stop"};
    static const std::set<std::string> attributes = {
        "xmlns", "width", "height", "viewBox", "id", "x", "y", "x1", "y1", "x2", "y2", "cx", "cy", "r", "rx", "ry", "d", "points",
        "fill", "fill-opacity", "fill-rule", "stroke", "stroke-width", "stroke-opacity", "stroke-linecap", "stroke-linejoin",
        "opacity", "transform", "offset", "stop-color", "stop-opacity", "gradientUnits", "gradientTransform"};
    const std::string folder = rack::system::join(PQ_REPO, "res/components");
    int files = 0;
    for (const std::string& path : rack::system::getEntries(folder)) {
        if (rack::system::getExtension(path) != ".svg") continue;
        ++files;
        std::ifstream in(path, std::ios::binary);
        const std::string svg((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        std::string problems;
        int stops = -1;   // the stops of the gradient open now, or -1 outside one
        for (size_t at = svg.find('<'); at != std::string::npos; at = svg.find('<', at + 1)) {
            if (svg.compare(at, 2, "<?") == 0 || svg.compare(at, 2, "<!") == 0) continue;
            const bool closing = svg.compare(at, 2, "</") == 0;
            size_t i = at + (closing ? 2 : 1);
            const size_t nameEnd = svg.find_first_of(" \t\r\n/>", i);
            const std::string name = svg.substr(i, nameEnd - i);
            if (closing) {
                if ((name == "linearGradient" || name == "radialGradient") && stops > 2)
                    problems += " a gradient of " + std::to_string(stops) + " stops,";
                if (name == "linearGradient" || name == "radialGradient") stops = -1;
                continue;
            }
            if (!elements.count(name)) problems += " <" + name + ">,";
            std::map<std::string, std::string> attrs;
            for (i = nameEnd; i < svg.size() && svg[i] != '>' && svg[i] != '/';) {
                if (std::isspace((unsigned char)svg[i])) {
                    ++i;
                    continue;
                }
                const size_t eq = svg.find('=', i), open = svg.find('"', eq), close = svg.find('"', open + 1);
                if (eq == std::string::npos || open == std::string::npos || close == std::string::npos) break;
                attrs[svg.substr(i, eq - i)] = svg.substr(open + 1, close - open - 1);
                i = close + 1;
            }
            const bool selfClosing = i < svg.size() && svg[i] == '/';
            for (const auto& a : attrs)
                if (!attributes.count(a.first)) problems += " " + a.first + " on <" + name + ">,";
            if (attrs.count("stroke") && attrs["stroke"].compare(0, 4, "url(") == 0) problems += " a gradient stroke,";
            if (name == "path" && std::count_if(attrs["d"].begin(), attrs["d"].end(), [](char c) { return c == 'M' || c == 'm'; }) > 1 &&
                attrs["fill-rule"] != "evenodd")
                problems += " a path of sub-paths without fill-rule=\"evenodd\",";
            if (name == "line" && attrs["fill"] != "none") problems += " a line without fill=\"none\",";
            if ((name == "linearGradient" || name == "radialGradient") && !selfClosing) stops = 0;
            if (name == "stop" && stops >= 0) ++stops;
        }
        check(problems.empty(), rack::system::getFilename(path) + " uses only what Rack draws as the preview draws it" +
                                    (problems.empty() ? std::string() : ", not" + problems.substr(0, problems.size() - 1)));
    }
    check(files > 0, "res/components/ holds the plugin's component SVGs to check");
}

// The plugin's code and the module template open files only through Rack (src/core/ui/RackFiles.hpp), whose file
// functions take a path as UTF-8 on every system, as Rack's own folders and the user's are. Jansson's file functions
// and the C and C++ libraries' own take a narrow path in Windows's code page, so a folder with a character outside it,
// such as an accented letter in the user's name, can't be read or written through them. It matches comments too, on
// purpose, so a comment naming one of them is reworded rather than the scan taught to skip comments.
void checkFilesOpenThroughRack() {
    const char* const opens[] = {"json_load_file", "json_dump_file", "json_loadf", "json_dumpf",
                                 "fopen", "freopen", "fstream", "filebuf"};
    std::string found;
    int sources = 0;
    for (const char* folder : {"src", "template"})
        for (const std::string& path : rack::system::getEntries(rack::system::join(PQ_REPO, folder), -1)) {
            const std::string extension = rack::system::getExtension(path);
            if (extension != ".cpp" && extension != ".hpp") continue;
            ++sources;
            std::ifstream in(path, std::ios::binary);
            std::string line;
            for (int number = 1; std::getline(in, line); ++number)
                for (const char* open : opens)
                    if (line.find(open) != std::string::npos)
                        found += " " + path.substr(std::string(PQ_REPO).size() + 1) + ":" + std::to_string(number) + " " + open + ",";
        }
    check(sources > 0 && found.empty(), "the plugin's code opens files only through Rack's file functions" +
                                            (found.empty() ? std::string() : ", not" + found.substr(0, found.size() - 1)));
}

// A theme file's component picks, every knob's, input jack's, output jack's and screw's, and a corner's screws', color
// those parts in the look that holds them, over their role's color, a corner's over every screw's, and under the theme
// builder's picks, while the other look, with none, colors each by its role (Themes users build and Component art in
// docs/design.md). Its picks for single parts aren't drawn. The check reads a theme of its own from a test folder of
// the build's in place of the shipped themes, and reads those again after.
void checkThemeFilePicks() {
    using namespace hi::ui::layout;
    using hi::ui::ComponentRole;
    using hi::ui::PanelColor;
    using hi::ui::ScrewCorner;
    using hi::ui::ThemeMode;
    const std::string folder = std::string(PQ_REPO) + "/build/harness/theme-picks-check";
    rack::system::removeRecursively(folder);
    rack::system::createDirectories(folder);
    hi::ui::ThemeFile theme = *hi::ui::findTheme("orange");
    theme.id = "picked";
    theme.name = "Picked";
    theme.light.picks.knobs = PanelColor::Blue;
    theme.light.picks.inputs = PanelColor::Green;
    theme.light.picks.outputs = PanelColor::Violet;
    theme.light.picks.screws = PanelColor::Red;
    theme.light.picks.screwCorners[(int)ScrewCorner::TopLeft] = PanelColor::Yellow;
    theme.light.picks.modules["PolyQuanta"]["Channel 1"] = PanelColor::White;
    const bool written = hi::ui::writeText(folder + "/picked.json", hi::ui::themeToText(theme)) &&
                         hi::ui::writeText(folder + "/index.json", "{\"themes\": [\"picked\"]}");
    const std::vector<std::string> reasons = hi::ui::loadShippedThemes(folder, hi::ui::readText);
    check(written && reasons.empty() && hi::ui::shippedThemes().size() == 1, "a theme file with component picks reads");

    const hi::ui::Theme light("picked", ThemeMode::Light), dark("picked", ThemeMode::Dark);
    check(knobColor(light, 0, 0) == PanelColor::Blue && knobColor(light, -1, 0) == PanelColor::Blue,
          "the theme's Light look colors every knob in its knobs' pick, channel 1's knobs too, whose single pick isn't drawn");
    check(jackColor(light, false, 0, 0) == PanelColor::Green && jackColor(light, true, 0, 0) == PanelColor::Violet,
          "the theme's Light look colors every input jack and every output jack in its pick for each");
    check(screwColor(light, ScrewCorner::TopLeft, 0) == PanelColor::Yellow && screwColor(light, ScrewCorner::TopRight, 0) == PanelColor::Red &&
              screwColor(light, ScrewCorner::BottomRight, 0) == PanelColor::Red && screwColor(light, ScrewCorner::None, 0) == PanelColor::Red,
          "the theme's Light look colors the top left screw in its corner's pick and every other screw in its screws' pick");
    const hi::ui::PanelLook darkLook = panelLook(dark);
    check(knobColor(dark, 0, 0) == hi::ui::roleColor(darkLook, ComponentRole::Knob).at(0) &&
              jackColor(dark, false, 0, 0) == hi::ui::roleColor(darkLook, ComponentRole::InputJack).at(0) &&
              jackColor(dark, true, 0, 0) == hi::ui::roleColor(darkLook, ComponentRole::OutputJack).at(0) &&
              screwColor(dark, ScrewCorner::TopLeft, 0) == hi::ui::roleColor(darkLook, ComponentRole::Screw).at(0),
          "the theme's Dark look, with no picks, colors every component by its role");

    themeBuilder.knobs = themeBuilder.screws = builderPick(PanelColor::Indigo);
    check(knobColor(light, 0, 0) == PanelColor::Indigo && screwColor(light, ScrewCorner::TopLeft, 0) == PanelColor::Indigo,
          "the theme builder's knobs' and screws' picks color over the theme's, a corner's screw too");
    themeBuilder = ThemeBuilder();

    const std::vector<std::string> shipped = hi::ui::loadShippedThemes(std::string(PQ_REPO) + "/res/themes", hi::ui::readText);
    check(shipped.empty() && hi::ui::shippedThemes().size() == 9, "the shipped themes read again after the check");
    rack::system::removeRecursively(folder);
}

// PolyQuanta's knobs, jacks and screws are the plugin's own SVGs (PanelComponents.hpp), each in the color its panel's
// look gives it by the rule, its knobs and input jacks in the silkscreen color and its output jacks and screws in the
// panel color (Panel theme in docs/design.md), or the theme builder's pick for it, from its next step on, its
// framebuffer marked to draw again once its color changes, at the same size in every color: a knob its knob-<color>
// knurl and pointer, turned to its value, over its knob-bg-<color> shading, a jack jack-<color> and a screw
// screw-<color>. A pick for one channel's knobs, one jack or one corner's screw colors that one alone, each of the four
// screws at its own corner.
void checkComponentColors() {
    using namespace hi::ui::layout;
    using hi::ui::PanelColor;
    typedef PolyQuanta P;
    WidgetScene widgetScene;
    PluginInRepo inRepo;
    PolyQuanta* m = addedModule();
    m->panelTheme = hi::ui::Theme("orange", ThemeMode::Light);
    rack::app::ModuleWidget* w = modelPolyQuanta->createModuleWidget(m);
    std::vector<PanelScrew*> screws;
    if (rack::widget::Widget* panel = w->getPanel())
        for (rack::widget::Widget* child : panel->children)
            if (auto* s = dynamic_cast<PanelScrew*>(child)) screws.push_back(s);
    PanelJack* in = dynamic_cast<PanelJack*>(w->getInput(P::CH_INPUT));
    PanelJack* mod = dynamic_cast<PanelJack*>(w->getInput(P::MOD_INPUT));
    PanelJack* out = dynamic_cast<PanelJack*>(w->getOutput(P::CH_OUTPUT));
    PanelKnob* knob = dynamic_cast<PanelKnob*>(w->getParam(knobId(0, K::Strength)));
    PanelKnob* second = dynamic_cast<PanelKnob*>(w->getParam(knobId(1, K::Strength)));
    check(screws.size() == 4 && in && mod && out && knob && second, "PolyQuanta's screws, jacks and knobs are the plugin's own");
    if (screws.size() != 4 || !in || !mod || !out || !knob || !second) {
        delete w;
        return;
    }
    check(knob->channel == 0 && second->channel == 1, "each knob knows its channel");
    // Each screw at its own corner, by its row and the side of the panel's middle it's on
    std::set<int> corners;
    bool cornersRight = true;
    for (PanelScrew* s : screws) {
        corners.insert((int)s->corner);
        const rack::math::Vec at = s->box.getCenter();
        const bool top = at.y < rack::app::RACK_GRID_HEIGHT * 0.5f, left = at.x < w->box.size.x * 0.5f;
        cornersRight = cornersRight && s->corner == (top ? (left ? ScrewCorner::TopLeft : ScrewCorner::TopRight)
                                                         : (left ? ScrewCorner::BottomLeft : ScrewCorner::BottomRight));
    }
    check(corners.size() == 4 && cornersRight, "PolyQuanta's four screws each know their own corner");
    PanelScrew* topLeft = nullptr;
    for (PanelScrew* s : screws)
        if (s->corner == ScrewCorner::TopLeft) topLeft = s;
    const rack::math::Vec screwSize = screws[0]->box.size, jackSize = in->box.size, knobSize = knob->box.size;
    auto word = [](PanelColor c) { return std::string(hi::ui::panelColorWord(c)); };
    auto knobShows = [&](PanelKnob* k, PanelColor c) {
        return k->shownColor() == c && k->sw->svg == ownComponentSvg("knob", word(c)) && k->bg->svg == ownComponentSvg("knob-bg", word(c)) &&
               k->box.size.equals(knobSize);
    };
    auto jackShows = [&](PanelJack* j, PanelColor c) { return j->shownColor() == c && j->sw->svg == ownComponentSvg("jack", word(c)) && j->box.size.equals(jackSize); };
    auto screwShows = [&](PanelScrew* s, PanelColor c) {
        return s->shownColor() == c && s->sw->svg == ownComponentSvg("screw", word(c)) && s->box.size.equals(screwSize);
    };
    // Whether every one steps to its color, its framebuffer marked to draw again only where its color changed
    struct Shown { rack::widget::FramebufferWidget* fb; rack::widget::Widget* w; std::function<PanelColor()> color; };
    std::vector<Shown> all = {{knob->fb, knob, [knob] { return knob->shownColor(); }}, {second->fb, second, [second] { return second->shownColor(); }},
                              {in->fb, in, [in] { return in->shownColor(); }}, {mod->fb, mod, [mod] { return mod->shownColor(); }},
                              {out->fb, out, [out] { return out->shownColor(); }}};
    for (PanelScrew* s : screws) all.push_back({s->fb, s, [s] { return s->shownColor(); }});
    auto stepAll = [&]() {
        bool redrawsOnChange = true;
        for (Shown& c : all) {
            const PanelColor before = c.color();
            const bool redraws = redrawsOnStep(c.fb, c.w);
            redrawsOnChange = redrawsOnChange && redraws == (c.color() != before);
        }
        return redrawsOnChange;
    };
    // A first step, at which Rack's knob draws again for its value, as its ParamWidget meets it
    for (Shown& c : all) c.w->step();
    // Some themes' looks, by the rule, Orange Light's last
    const struct { hi::ui::Theme theme; PanelColor panel, print; } themes[] = {
        {hi::ui::Theme("white", ThemeMode::Dark), PanelColor::Black, PanelColor::White},
        {hi::ui::Theme("orange", ThemeMode::Dark), PanelColor::Black, PanelColor::Orange},
        {hi::ui::Theme("violet", ThemeMode::Dark), PanelColor::Black, PanelColor::Violet},
        {hi::ui::Theme("red", ThemeMode::Light), PanelColor::Red, PanelColor::Black},
        {hi::ui::Theme("orange", ThemeMode::Light), PanelColor::Orange, PanelColor::Black}};
    for (const auto& t : themes) {
        m->panelTheme = t.theme;
        const bool redraws = stepAll();
        bool screwsShow = true;
        for (PanelScrew* s : screws) screwsShow = screwsShow && screwShows(s, t.panel);
        check(redraws && knobShows(knob, t.print) && knobShows(second, t.print) && jackShows(in, t.print) && jackShows(mod, t.print) &&
                  jackShows(out, t.panel) && screwsShow,
              "on " + themeName(t.theme) + ", the knobs and inputs show " + word(t.print) + " and the outputs and screws " +
                  word(t.panel) + " from their next step, drawn again where their color changed, their sizes kept");
    }
    // A knob turns to its value in its color
    rack::engine::ParamQuantity* pq = knob->getParamQuantity();
    pq->setValue(pq->getMaxValue());
    knob->step();
    check(std::fabs(knob->angle() - knob->maxAngle) < 1e-6f, "a knob turns to its value");
    pq->setValue(pq->getDefaultValue());
    knob->step();
    // One channel's knobs, one jack and one corner's screw
    themeBuilder.channelKnobs[1] = themeBuilder.inputJacks[P::CH_INPUT] = themeBuilder.screwCorners[(int)ScrewCorner::TopLeft] = builderPick(PanelColor::Green);
    const bool redraws = stepAll();
    bool othersKept = true;
    for (PanelScrew* s : screws)
        if (s != topLeft) othersKept = othersKept && screwShows(s, PanelColor::Orange);
    check(redraws && knobShows(second, PanelColor::Green) && knobShows(knob, PanelColor::Black) && jackShows(in, PanelColor::Green) &&
              jackShows(mod, PanelColor::Black) && topLeft && screwShows(topLeft, PanelColor::Green) && othersKept,
          "a pick for channel 2's knobs, IN 1 and the top left screw colors each of those alone green, drawn again");
    themeBuilder = ThemeBuilder();
    check(stepAll() && knobShows(second, PanelColor::Black) && jackShows(in, PanelColor::Black) && topLeft && screwShows(topLeft, PanelColor::Orange),
          "with the picks cleared, they take the rule's colors again");
    delete w;   // which removes its module from the engine and deletes it, as Rack's own removal does
}

// A module with one switch of each kind the plugin has, for its switches' checks
struct SwitchesModule : rack::engine::Module {
    SwitchesModule() {
        config(5, 0, 0, 0);
        configSwitch(0, 0.f, 1.f, 0.f, "Two upright");
        configSwitch(1, 0.f, 2.f, 0.f, "Three upright");
        configSwitch(2, 0.f, 1.f, 0.f, "Two sideways");
        configSwitch(3, 0.f, 2.f, 0.f, "Three sideways");
        configButton(4, "Button");
    }
};

// The plugin's switches, upright or turned (Switches and buttons in docs/design.md), show each look the theme builder
// picks with its frames: Rack's CKSS, CKSSThree or CKSSThreeHorizontal, or the plugin's light or dark SVGs, the light
// ones in Rack's look of the sideways two-position switch, since Rack has none, each from its next step, drawn again,
// at the same size in every look. A click
// steps each as Rack's Switch steps a switch that neither holds nor latches, a position on and round to the first
// from the last, its frame following each value, from its bottom, or its left, in every look. Rack's click reads the
// keyboard through its window, which the harness can't open, so each value is set as the click sets it. The button
// shows Rack's VCVButton or its SVG, its cap pressed while it's held, as a momentary button's value says, and it
// latches once set to.
void checkPanelSwitches() {
    using namespace hi::ui::layout;
    WidgetScene widgetScene;
    PluginInRepo inRepo;
    SwitchesModule module;
    std::unique_ptr<PanelSwitch> switches[] = {
        std::unique_ptr<PanelSwitch>(rack::createParam<PanelSwitch2>(rack::math::Vec(), &module, 0)),
        std::unique_ptr<PanelSwitch>(rack::createParam<PanelSwitch3>(rack::math::Vec(), &module, 1)),
        std::unique_ptr<PanelSwitch>(rack::createParam<PanelSideSwitch2>(rack::math::Vec(), &module, 2)),
        std::unique_ptr<PanelSwitch>(rack::createParam<PanelSideSwitch3>(rack::math::Vec(), &module, 3))};
    const char* rackFrames[] = {"CKSS_", "CKSSThree_", nullptr, "CKSSThreeHorizontal_"};
    for (int i = 0; i < 4; ++i) {
        PanelSwitch& s = *switches[i];
        const std::string name = std::string(s.positions == 2 ? "two" : "three") + "-position switch" + (s.sideways ? " turned sideways" : "");
        s.step();
        const rack::math::Vec size = s.box.size;
        check(s.sideways ? size.x > size.y : size.y > size.x, "the " + name + " is " + (s.sideways ? "wider than tall" : "taller than wide"));
        for (ComponentLook look : {ComponentLook::SvgLight, ComponentLook::SvgDark, ComponentLook::Rack}) {
            themeBuilder.switches = look;
            const bool redraws = redrawsOnStep(s.fb, &s);
            const bool rackLook = look == ComponentLook::Rack && rackFrames[i];
            const ComponentLook shown = look == ComponentLook::Rack && !rackFrames[i] ? ComponentLook::SvgLight : look;
            bool frames = (int)s.frames.size() == s.positions;
            for (int f = 0; f < s.positions && frames; ++f) {
                if (rackLook) frames = s.frames[(size_t)f] == rackComponentSvg(rackFrames[i] + std::to_string(f) + ".svg");
                else frames = s.frames[(size_t)f] && s.frames[(size_t)f] == ownComponentSvg(switchSvgName(s.positions, s.sideways),
                                                                                             shown == ComponentLook::SvgDark ? "dark" : "light", f);
            }
            const std::string lookName = look == ComponentLook::Rack ? "Rack's" : look == ComponentLook::SvgLight ? "the light SVG" : "the dark SVG";
            check(redraws && frames && s.shownLook() == shown && s.sw->visible && s.box.size.equals(size),
                  "the " + name + " shows " + lookName + (shown != look ? ", the light SVG since Rack has none," : "") +
                      " from its next step, drawn again, its size kept");
            // Each click's value, a position on and from the last round to the first, shows its position
            rack::engine::ParamQuantity* pq = s.getParamQuantity();
            std::string steps, want;
            for (int click = 1; click <= s.positions; ++click) {
                pq->setValue(pq->isMax() ? pq->getMinValue() : std::round(pq->getValue()) + 1.f);
                s.step();
                steps += std::to_string(s.position());
                want += std::to_string(click % s.positions);
            }
            check(!s.momentary && !s.latch && steps == want,
                  "clicks step the " + name + " in " + lookName + " through positions " + want + ", not " + steps);
        }
    }
    std::unique_ptr<PanelButton> button(rack::createParam<PanelButton>(rack::math::Vec(), &module, 4));
    button->step();
    rack::engine::ParamQuantity* buttonValue = button->getParamQuantity();
    const rack::math::Vec buttonSize = button->box.size;
    for (ComponentLook look : {ComponentLook::SvgLight, ComponentLook::SvgDark, ComponentLook::Rack}) {
        themeBuilder.buttons = look;
        const bool redraws = redrawsOnStep(button->fb, button.get());
        bool frames = button->frames.size() == 2;
        for (int f = 0; f < 2 && frames; ++f)
            frames = look == ComponentLook::Rack ? button->frames[(size_t)f] == rackComponentSvg("VCVButton_" + std::to_string(f) + ".svg")
                                                 : button->frames[(size_t)f] && button->frames[(size_t)f] == ownComponentSvg("button", look == ComponentLook::SvgDark ? "dark" : "light", f);
        buttonValue->setMax();
        button->step();
        const bool held = button->isPressed();
        buttonValue->setMin();
        button->step();
        const std::string lookName = look == ComponentLook::Rack ? "Rack's" : look == ComponentLook::SvgLight ? "the light SVG" : "the dark SVG";
        check(redraws && frames && button->sw->visible && held && !button->isPressed() && button->box.size.equals(buttonSize),
              "the button shows " + lookName + " from its next step, drawn again, its size kept, its cap pressed only while held");
    }
    check(button->momentary && !button->latch, "the button is momentary at first, for an action");
    button->setLatch(true);
    check(!button->momentary && button->latch, "the button latches once set to, for a setting that stays on");
    freshHistory();
}

// A knob ring draws nothing on the panel, and on the light layer, which keeps its level as the room dims, first its
// track, in its channel's color's background, the color at a fifth of its brightness, painted over what's under it
// (Knob rings in docs/design.md), then its lit arcs, which keep their own colour over it: each arc's paint and blend
// come to its own colour over the track, while its glow adds to what's under it with Rack's light blend.
void checkLitArcsOverTrack() {
    using namespace hi::ui::layout;
    H h;
    h.knob(0, K::Strength, 0.5f);
    h.step();
    std::unique_ptr<KnobRing> ring(polyQuantaRing(ringItem(knobId(0, K::Strength)), h.m));
    ring->step();
    const float halo = rack::settings::haloBrightness;
    rack::settings::haloBrightness = 0.25f;
    for (hi::ui::LitColor color : {hi::ui::LitColor::Orange, hi::ui::LitColor::White, hi::ui::LitColor::Violet}) {
        h.m->displayColors.colors[0] = hi::ui::pickOf(color);
        RecordingContext recording;
        const rack::widget::Widget::DrawArgs args = recording.args();
        ring->draw(args);
        const bool panelBare = recording.paints.empty();
        ring->drawLayer(args, 1);
        const NVGcolor under = backgroundOf(color);
        const std::string over = std::string("over ") + hi::ui::litColorName(color) + "'s track";
        check(panelBare && !recording.paints.empty() && recording.paints[0].stroke && closeColors(recording.paints[0].color, under) &&
                  isNormalBlend(recording.paints[0].blend),
              std::string("STRENGTH's track draws first on the light layer, in ") + hi::ui::litColorName(color) +
                  "'s background while its channel is " + hi::ui::litColorName(color) + ", and nothing on the panel");
        int arcs = 0, glows = 0;
        bool ownColors = true, glowsAdd = true;
        for (size_t i = 1; i < recording.paints.size(); ++i) {
            const RecordingContext::Paint& p = recording.paints[i];
            if (p.stroke) {
                ++arcs;
                ownColors = ownColors && closeColors(blendedOver(p.color, under, p.blend), p.color);
            } else {
                ++glows;
                glowsAdd = glowsAdd && isLightBlend(p.blend);
            }
        }
        check(arcs > 0 && ownColors, "STRENGTH's lit arc comes to its own colour " + over);
        check(glows > 0 && glowsAdd, "STRENGTH's glow adds to what's under it " + over + ", with Rack's light blend");
    }
    rack::settings::haloBrightness = halo;
}

// A panel's borders (drawBorders) are one stroke round each display, knob ring and light, in the silkscreen color at
// full strength (Panel theme in docs/design.md), on each theme and with a silkscreen color picked, a display's on its
// edges, kOutlineMM wide, as its section's outline is, so the two share one outline, over black filling the display to
// its edges, the border's middle, drawn just before it, so nothing but the border covers the black's edge and the
// background's edge blends with black, and a ring's and a light's kBorderMM, a ring's followed by black in its track's
// own shape, so each display and ring is a dark slot while the light layer draws nothing (Bypass). Each display's background
// (DisplayBackground) draws nothing on the panel and fills on the light layer, which keeps its level as the room dims,
// inside its border, with its display color's background, its color at a fifth of its brightness, painted over what's
// under it, which follows its color (Lit displays), channel 1's in Violet's once channel 1 is Violet. Each lit divider
// (LitDivider) draws nothing on the panel and fills its table item on the light layer as the strip's arrows light at
// rest, its display color at kRestArrowLevel (arrowColor). The names, readouts and strip boxes draw no box of their own, and with no window the harness has no
// font, so they draw nothing.
void checkSilkscreenDrawing() {
    using namespace hi::ui::layout;
    using hi::ui::Theme;
    const Table t = polyQuantaLayout();
    std::vector<const Item*> bordered;
    for (const Item& it : t)
        if (it.kind == Kind::Display || it.kind == Kind::Ring || it.kind == Kind::Light) bordered.push_back(&it);
    auto near = [](float a, float b) { return std::fabs(a - b) < 1e-2f; };   // within a hundredth of a pixel
    const float outline = rack::mm2px(kOutlineMM), border = rack::mm2px(kBorderMM);
    const struct { Theme theme; int silkscreen; const char* name; } cases[] = {
        {hi::ui::Theme("orange", ThemeMode::Light), kFromTheme, "Orange Light"},
        {hi::ui::Theme("white", ThemeMode::Dark), kFromTheme, "White Dark"},
        {hi::ui::Theme("green", ThemeMode::Dark), kFromTheme, "Green Dark"},
        {hi::ui::Theme("orange", ThemeMode::Light), builderPick(hi::ui::PanelColor::Violet), "Orange Light with a violet silkscreen picked"}};
    for (const auto& c : cases) {
        themeBuilder.silkscreen = c.silkscreen;
        RecordingContext recording;
        SetPlace alone;
        alone.setHp = pqlayout::kWidthHp;
        drawBorders(recording.vg, t, c.theme, alone, PrintPass::All, nullptr);
        const NVGcolor print = silkscreenColor(c.theme, 0), black = nvgRGB(0, 0, 0);
        // The edges of `it` are `p`'s bounds
        auto onItsEdges = [&near](const RecordingContext::Paint& p, const Item& it) {
            return near(p.bounds[0], rack::mm2px(it.left())) && near(p.bounds[1], rack::mm2px(it.top())) && near(p.bounds[2], rack::mm2px(it.right())) &&
                   near(p.bounds[3], rack::mm2px(it.bottom()));
        };
        size_t displays = 0, rings = 0;
        for (const Item* it : bordered) {
            displays += it->kind == Kind::Display;
            rings += it->kind == Kind::Ring;
        }
        bool printed = recording.paints.size() == bordered.size() + displays + rings, widths = printed, onEdges = printed, blackUnder = printed,
             blackTracks = printed;
        for (size_t i = 0, p = 0; printed && i < bordered.size(); ++i) {
            const Item& it = *bordered[i];
            if (it.kind == Kind::Display) {
                const RecordingContext::Paint& under = recording.paints[p++];
                blackUnder = blackUnder && !under.stroke && closeColors(under.color, black) && under.color.a == 1.f && isNormalBlend(under.blend) &&
                             onItsEdges(under, it);
            }
            const RecordingContext::Paint& stroke = recording.paints[p++];
            printed = stroke.stroke && closeColors(stroke.color, print) && stroke.color.a == 1.f;
            if (it.kind == Kind::Display) {
                widths = widths && near(stroke.width, outline);
                onEdges = onEdges && onItsEdges(stroke, it);
            } else {
                widths = widths && near(it.kind == Kind::Ring ? stroke.width - rack::mm2px(kRingLineMM) : stroke.width, it.kind == Kind::Ring ? 2.f * border : border);
            }
            if (it.kind == Kind::Ring) {
                // The black after the ring's border, and its track as its KnobRing draws it, in the panel's place
                const RecordingContext::Paint& slot = recording.paints[p++];
                KnobRing ring(it);
                RecordingContext drawn;
                nvgTranslate(drawn.vg, ring.box.pos.x, ring.box.pos.y);
                ring.drawLayer(drawn.args(), 1);
                bool sameShape = !drawn.paints.empty() && drawn.paints.front().stroke && near(slot.width, drawn.paints.front().width);
                for (int k = 0; sameShape && k < 4; ++k) sameShape = near(slot.bounds[k], drawn.paints.front().bounds[k]);
                blackTracks = blackTracks && slot.stroke && closeColors(slot.color, black) && slot.color.a == 1.f && isNormalBlend(slot.blend) && sameShape;
            }
        }
        check(printed, std::string("on ") + c.name + ", each of the " + std::to_string(bordered.size()) +
                           " displays, rings and lights has one border, in the silkscreen color at full strength, each display's over black, not " +
                           std::to_string(recording.paints.size()) + " paints");
        check(widths && onEdges, std::string("on ") + c.name + ", each display's border is kOutlineMM wide on its edges, and each ring's and light's kBorderMM");
        check(blackUnder, std::string("on ") + c.name + ", each display's border is drawn over black filling the display to its edges, the border's middle");
        check(blackTracks, std::string("on ") + c.name + ", each ring's border is followed by black in its track's own shape, as its ring draws the track");
    }
    themeBuilder.silkscreen = kFromTheme;

    WidgetScene widgetScene;
    PluginInRepo inRepo;
    PolyQuanta* m = addedModule();
    m->displayColors.colors[0] = hi::ui::pickOf(hi::ui::LitColor::Violet);
    rack::app::ModuleWidget* w = modelPolyQuanta->createModuleWidget(m);
    int displays = 0, violet = 0, displaysInTable = 0, dividers = 0, dividersInTable = 0;
    bool backgrounds = true, inside = true, noBoxes = true, dividersLit = true;
    for (const Item& it : t) {
        displaysInTable += it.kind == Kind::Display;
        dividersInTable += it.kind == Kind::LitDivider;
    }
    for (rack::widget::Widget* child : w->children) {
        const bool part = dynamic_cast<MenuBox*>(child) || dynamic_cast<PolyQuantaWidget::Readout*>(child) ||
                          dynamic_cast<PolyQuantaWidget::NameField*>(child);
        auto* divider = dynamic_cast<LitDivider*>(child);
        if (!part && !divider && !dynamic_cast<DisplayBackground*>(child)) continue;
        RecordingContext recording;
        child->draw(recording.args());
        const bool panelBare = recording.paints.empty();
        child->drawLayer(recording.args(), 1);
        if (part) {
            noBoxes = noBoxes && panelBare && recording.paints.empty();
            continue;
        }
        if (divider) {
            ++dividers;
            const Item* at = nullptr;
            for (const Item& it : t)
                if (it.kind == Kind::LitDivider && near(child->box.pos.x, rack::mm2px(it.left())) && near(child->box.pos.y, rack::mm2px(it.top())) &&
                    near(child->box.size.x, rack::mm2px(it.w)) && near(child->box.size.y, rack::mm2px(it.h)))
                    at = &it;
            const float* b = recording.paints.empty() ? nullptr : recording.paints[0].bounds;
            const NVGcolor arrowAtRest = arrowColor(m->displayColors.displayColor(0), kRestArrowLevel);
            dividersLit = dividersLit && at && panelBare && recording.paints.size() == 1 && !recording.paints[0].stroke &&
                          closeColors(recording.paints[0].color, arrowAtRest) && std::fabs(recording.paints[0].color.a - arrowAtRest.a) < 1e-4f &&
                          isNormalBlend(recording.paints[0].blend) && near(b[0], 0.f) && near(b[1], 0.f) && near(b[2], child->box.size.x) &&
                          near(b[3], child->box.size.y);
            continue;
        }
        const Item* display = nullptr;
        for (const Item& it : t)
            if (it.kind == Kind::Display && near(child->box.pos.x, rack::mm2px(it.left())) && near(child->box.pos.y, rack::mm2px(it.top())) &&
                near(child->box.size.x, rack::mm2px(it.w)) && near(child->box.size.y, rack::mm2px(it.h)))
                display = &it;
        if (!display) { backgrounds = false; continue; }
        ++displays;
        const hi::ui::LitColor color = display->id < 0 ? m->displayColors.displayColor(0) : m->displayColors.channelColor(display->id, 0);
        violet += display->id == 0 && color == hi::ui::LitColor::Violet;
        backgrounds = backgrounds && panelBare && recording.paints.size() == 1 && !recording.paints[0].stroke &&
                      closeColors(recording.paints[0].color, backgroundOf(color)) && isNormalBlend(recording.paints[0].blend);
        if (recording.paints.empty()) continue;
        const float* b = recording.paints[0].bounds;
        inside = inside && near(b[0], outline * 0.5f) && near(b[1], outline * 0.5f) && near(b[2], child->box.size.x - outline * 0.5f) &&
                 near(b[3], child->box.size.y - outline * 0.5f);
    }
    check(displays == displaysInTable && backgrounds && violet == 1,
          "each display's background fills on the light layer, and nothing on the panel, with its display color's background, "
          "channel 1's in Violet's once channel 1 is Violet");
    check(inside, "each display's background fills inside its border, half the outline in from its edges");
    check(noBoxes, "the names, readouts and strip boxes draw no box of their own");
    check(dividers == dividersInTable && dividers > 0 && dividersLit,
          "each lit divider fills its table item on the light layer, and nothing on the panel, lit as the strip's arrows are at rest");
    delete w;   // which removes its module from the engine and deletes it
}

// The plugin's lights are Rack's, which add their lit colour with Rack's light blend, and its button's light paints its
// lit colour over its cap with the normal blend in the plugin's SVG looks, so lit at full it keeps its own colour over a
// light cap, while in Rack's look it adds its colour with Rack's light blend, as Rack's lights do.
void checkLitLightsOverBody() {
    using namespace hi::ui::layout;
    WidgetScene widgetScene;
    PluginInRepo inRepo;
    const NVGcolor cap = nvgRGB(0xDD, 0xDD, 0xDD);
    ComponentSample lit;
    lit.kind = ComponentSample::Kind::Light;
    lit.x = lit.y = 0.f;
    lit.state = 1;
    ComponentSample litButton = lit;
    litButton.kind = ComponentSample::Kind::Button;
    std::unique_ptr<rack::widget::Widget> light(createSampleWidget(lit, rack::math::Vec(), nullptr));
    std::unique_ptr<rack::widget::Widget> button(createSampleWidget(litButton, rack::math::Vec(), nullptr));
    auto* buttonLight = dynamic_cast<PanelLightButton<rack::componentlibrary::GreenLight>*>(button.get());
    auto* panelLight = dynamic_cast<PanelLight<rack::componentlibrary::GreenLight>*>(light.get());
    check(panelLight && buttonLight, "a Blank's lit light and lit button samples are the plugin's light and button");
    if (!panelLight || !buttonLight) return;
    // What `l`'s light layer paints first, after `stepped` steps
    auto firstPaint = [](rack::app::LightWidget* l, rack::widget::Widget* stepped, RecordingContext::Paint& p) {
        stepped->step();
        RecordingContext recording;
        l->drawLayer(recording.args(), 1);
        if (recording.paints.empty() || recording.paints[0].stroke) return false;
        p = recording.paints[0];
        return true;
    };
    RecordingContext::Paint p;
    check(firstPaint(panelLight, panelLight, p) && isLightBlend(p.blend), "a lit light adds its colour with Rack's light blend");
    for (ComponentLook look : {ComponentLook::SvgLight, ComponentLook::SvgDark, ComponentLook::Rack}) {
        themeBuilder.buttons = look;
        const std::string lookName = look == ComponentLook::Rack ? "Rack's" : look == ComponentLook::SvgLight ? "the light SVG" : "the dark SVG";
        const bool painted = firstPaint(buttonLight->light, buttonLight, p);
        NVGcolor own = buttonLight->light->color;
        own.a = 1.f;
        if (look == ComponentLook::Rack)
            check(painted && isLightBlend(p.blend), "in Rack's look, a lit button's light adds its colour with Rack's light blend");
        else
            check(painted && closeColors(blendedOver(p.color, cap, p.blend), own),
                  "in " + lookName + ", a button's light lit at full comes to its own colour over a light cap");
    }
    themeBuilder.buttons = ComponentLook::Rack;
}

// A Blank created from its model and added to the engine, as Rack adds one, so Undo finds it by its id.
Blank* addedBlank() {
    Blank* b = dynamic_cast<Blank*>(modelBlank->createModule());
    APP->engine->addModule(b);
    return b;
}
void removeBlank(Blank* b) {
    APP->engine->removeModule(b);
    delete b;
}

// Blank's module menu, as its widget builds it (appendBlankMenu), in a release build unless `devBuild`.
rack::ui::Menu* blankMenu(Blank* b, bool devBuild = false) {
    rack::ui::Menu* menu = new rack::ui::Menu;
    appendBlankMenu(menu, b, devBuild);
    return menu;
}

// PolyQuanta's module menu, as its widget builds it in a release build (appendModuleMenu).
rack::ui::Menu* polyQuantaMenu(PolyQuanta* m) {
    rack::ui::Menu* menu = new rack::ui::Menu;
    appendModuleMenu(menu, m, false, std::function<void()>());
    return menu;
}

// Once the engine no longer has the module, as after Undo takes back its add while its menu is open, a dev build's
// menu items read nothing of it either: the theme builder's panel and silkscreen color rows, which belong to no module,
// grey none, the layout export does nothing, and Blank's "Test components" is disabled with what it last showed, and a
// click changes nothing. Each module is kept, its memory changed, so a read would show.
void checkGoneDevMenus() {
    using namespace hi::ui;
    layout::clearBuilderPicks();
    PolyQuanta* m = addedModule();
    m->panelTheme = Theme("red", ThemeMode::Dark);
    int exports = 0;
    rack::ui::Menu* menu = new rack::ui::Menu;
    {
        menu::ModuleScope owner(m);
        appendPanelMenu(menu, m, true, [&exports]{ ++exports; });
    }
    menu::StayOpenItem* builder = itemInSection(menu, "Panel", "Theme builder");
    rack::ui::Menu* builderSub = builder ? builder->createChildMenu() : nullptr;
    rack::ui::MenuItem* exportItem = closingItemInSection(menu, "Panel", "Export layout SVG (user folder)");
    std::vector<rack::ui::Menu*> rowMenus;
    std::vector<menu::StayOpenItem*> rows;
    for (const char* paint : {"Panel color", "Silkscreen color"}) {
        menu::StayOpenItem* item = builderSub ? itemNamed(builderSub, paint) : nullptr;
        rack::ui::Menu* sub = item ? item->createChildMenu() : nullptr;
        if (sub) rowMenus.push_back(sub);
        for (const char* color : {"Red", "Black", "Violet"})
            if (menu::StayOpenItem* row = sub ? itemNamed(sub, color) : nullptr) rows.push_back(row);
    }
    Blank* b = addedBlank();
    const int needed = layout::testComponentsHp();
    b->width = needed;
    rack::ui::Menu* blankDevMenu = blankMenu(b, true);
    menu::StayOpenItem* test = itemNamed(blankDevMenu, "Test components");
    if (rows.size() == 6 && exportItem && test) {
        test->refresh();
        const std::string shown = test->rightText;
        APP->engine->removeModule(m);
        APP->engine->removeModule(b);
        m->panelTheme = Theme("violet", ThemeMode::Dark);      // what the module's memory might hold once freed
        b->width = needed - 1;
        bool greyed = false;
        for (menu::StayOpenItem* row : rows) {
            row->refresh();
            greyed = greyed || row->disabled;
        }
        check(!greyed, "once its module is gone, the theme builder's panel and silkscreen color rows grey none, reading nothing");
        click(exportItem);
        check(exports == 0, "once its module is gone, the layout export does nothing");
        test->refresh();
        check(test->disabled && test->rightText == shown, "once its Blank is gone, Test components is disabled and keeps what it showed, reading nothing");
        click(test);
        check(!b->testComponents, "once its Blank is gone, a click on Test components changes nothing");
    } else {
        check(false, "a dev build's PolyQuanta menu has the theme builder's color rows and the layout export, and its Blank menu Test components");
        APP->engine->removeModule(m);
        APP->engine->removeModule(b);
    }
    for (rack::ui::Menu* sub : rowMenus) delete sub;
    delete builderSub; delete menu; delete blankDevMenu;
    delete m; delete b;
}

// A theme file's text named `name`, its Light look a `color` panel with black print, its Dark look a black panel
// printed in `color`, and Match theme in `color`
std::string userThemeFile(const std::string& name, const std::string& color) {
    return "{\"name\": \"" + name + "\", \"light\": {\"panel\": \"" + color + "\", \"silkscreen\": \"black\"}, " +
           "\"dark\": {\"panel\": \"black\", \"silkscreen\": \"" + color + "\"}, \"match\": \"" + color + "\"}";
}

// The user's themes folder (hi::ui::userThemesFolder), in the harness's test user folder, emptied, then holding
// `files`, each a file's name and its text, and read again, as the module menu reads it as it opens
void setUserThemeFiles(const std::map<std::string, std::string>& files) {
    const std::string folder = hi::ui::userThemesFolder();
    rack::system::removeRecursively(folder);
    rack::system::createDirectories(folder);
    for (const auto& file : files) hi::ui::writeText(rack::system::join(folder, file.first), file.second);
    hi::ui::readUserThemes();
}

// The plugin's start reads the user's themes folder after its own themes, before Rack loads its settings and any
// module, so a default or a patch naming a user's theme draws it from the first frame (Themes users build in
// docs/design.md): a theme in the folder as Rack starts is read, and the folder is emptied after.
void checkUserThemesAtStart() {
    const hi::ui::ThemeFile* dawn = hi::ui::findTheme("dawn");
    check(dawn && dawn->name == "Dawn" && hi::ui::userThemes().size() == 1, "the plugin's start reads a theme in the user's themes folder");
    setUserThemeFiles({});
}

// The plugin's default theme is kept in Rack's settings through the plugin's own settingsToJson and settingsFromJson
// (src/plugin.cpp), which Rack calls with settings["pluginSettings"]["FUNmodules"] (Panel theme in docs/design.md): it's
// Orange in Auto until Rack reads them, each default's theme and mode saved come back, a user's theme and a missing one
// included, and settings without them keep the default. Runs before any check that changes the default.
void checkPluginSettings() {
    using hi::ui::Theme;
    check(hi::ui::defaultTheme() == hi::ui::Theme("orange", ThemeMode::Auto),
          "the plugin's default theme is Orange in Auto until Rack's settings are read");
    for (const hi::ui::ThemeFile& t : hi::ui::shippedThemes())
        for (ThemeMode mode : hi::ui::kThemeModes) {
            const Theme theme = hi::ui::Theme(t.id, mode);
            hi::ui::setDefaultTheme(theme);
            json_t* saved = settingsToJson();
            hi::ui::setDefaultTheme(hi::ui::Theme(t.id == "red" ? "blue" : "red", mode == ThemeMode::Dark ? ThemeMode::Light : ThemeMode::Dark));
            settingsFromJson(saved);
            check(hi::ui::defaultTheme() == theme, "the plugin's default " + themeName(theme) + ", saved in Rack's settings, comes back");
            json_decref(saved);
        }
    json_t* none = json_object();
    hi::ui::setDefaultTheme(hi::ui::Theme("green", ThemeMode::Dark));
    settingsFromJson(none);
    check(hi::ui::defaultTheme() == hi::ui::Theme("green", ThemeMode::Dark), "Rack's settings without the plugin's default keep it");
    json_decref(none);
    // A user's theme, and one whose file has gone, which Rack's settings keep and give back the same (Themes users
    // build in docs/design.md)
    hi::ui::writeText(rack::system::join(hi::ui::userThemesFolder(), "sunset.json"), userThemeFile("Sunset", "yellow"));
    hi::ui::readUserThemes();
    for (const char* id : {"sunset", "gone"}) {
        const Theme theme(id, ThemeMode::Light);
        hi::ui::setDefaultTheme(theme);
        json_t* saved = settingsToJson();
        hi::ui::setDefaultTheme(hi::ui::Theme("red", ThemeMode::Dark));
        settingsFromJson(saved);
        check(hi::ui::defaultTheme() == theme, std::string("the plugin's default ") + id + (hi::ui::themeMissing(id) ? ", a missing theme," : ", a user's theme,") +
                                                   " saved in Rack's settings, comes back");
        json_decref(saved);
    }
    setUserThemeFiles({});
    hi::ui::setDefaultTheme(hi::ui::Theme("orange", ThemeMode::Auto));
}

// "Theme ▸"'s part named `part`, such as "Color" or "Default mode", in `rows`, Theme ▸'s submenu, opened: its item and
// its submenu.
struct ThemePart {
    hi::ui::menu::StayOpenItem* item = nullptr;
    rack::ui::Menu* sub = nullptr;
    ThemePart(rack::ui::Menu* rows, const std::string& part) {
        item = rows ? itemNamed(rows, part) : nullptr;
        sub = item ? item->createChildMenu() : nullptr;
    }
    ~ThemePart() { delete sub; }
    ThemePart(const ThemePart&) = delete;
    ThemePart& operator=(const ThemePart&) = delete;
};

// A module's "Theme ▸", in its module menu's Panel section (Panel theme in docs/design.md), for module `m` whose pick is
// `pick`, its menu built by `buildMenu`, naming the module `name`, with the plugin's default Orange in Auto: a new
// module is on Default for its color and its mode, which the item shows as "Default Orange, Default Auto". It lists
// "Color ▸" and "Mode ▸", a separator, "Default color ▸" and "Default mode ▸", each showing its value, then a separator
// and "Import theme file…" (checkImportThemeFile). "Color ▸"
// lists Default, a separator, and the plugin's themes by name in res/themes/index.json's order, and "Mode ▸" Default, a separator, Light, Dark and Auto, the
// module's own pick ticked alone. Each pick is one step, named after its path and row, such as "Theme Color Red",
// which Undo and Redo take back and forth, and the item shows each part as picked, or "Default" and the default's,
// and the panel shows it: a color in either mode, Light and Dark as picked, Auto Dark while Rack's dark panel setting
// is on and Light while it's off, and a part on Default the default's. "Default color ▸" lists the plugin's themes as "Color ▸" does, and
// "Default mode ▸" Light, Dark and Auto, the default's ticked; a pick of one changes nothing in the module, so it
// records no step, and the module, on Default, shows it at once.
void checkThemePicks(rack::engine::Module* m, hi::ui::Theme* pick, const std::function<rack::ui::Menu*()>& buildMenu, const std::string& name) {
    using hi::ui::Theme;
    using hi::ui::layout::shownTheme;
    const bool preferDark = rack::settings::preferDarkPanels;
    const Theme pluginDefault = hi::ui::defaultTheme();
    hi::ui::setDefaultTheme(hi::ui::Theme("orange", ThemeMode::Auto));
    check(*pick == Theme(), "a new " + name + " is on Default for its color and its mode");
    rack::ui::Menu* menu = buildMenu();
    hi::ui::menu::StayOpenItem* themeItem = itemInSection(menu, "Panel", "Theme");
    rack::ui::Menu* rows = themeItem ? themeItem->createChildMenu() : nullptr;
    check(rows != nullptr, name + "'s Panel section has Theme ▸");
    if (!rows) {
        delete menu;
        hi::ui::setDefaultTheme(pluginDefault);
        return;
    }
    check(themeItem->getRightText() == "Default Orange, Default Auto",
          name + "'s Theme shows Default Orange, Default Auto at first, not " + themeItem->getRightText());
    check(layoutOf(rows) == std::vector<std::string>({"Color", "Mode", "—", "Default color", "Default mode", "—", "Import theme file…"}),
          name + "'s Theme lists Color and Mode, a separator, Default color and Default mode, a separator, then Import theme file…");
    const std::vector<std::string> colors = indexThemeNames();
    check(colors.size() == 9 && hi::ui::shippedThemes().size() == 9,
          "res/themes/index.json lists the plugin's nine themes, and the plugin's start read each");
    std::vector<std::string> colorRows = {"Default", "—"};
    colorRows.insert(colorRows.end(), colors.begin(), colors.end());
    ThemePart color(rows, "Color"), mode(rows, "Mode"), defaultColor(rows, "Default color"), defaultMode(rows, "Default mode");
    const struct { const ThemePart* part; const char* title; std::vector<std::string> rows; const char* value; } parts[] = {
        {&color, "Color", colorRows, "Default"},
        {&mode, "Mode", {"Default", "—", "Light", "Dark", "Auto"}, "Default"},
        {&defaultColor, "Default color", colors, "Orange"},
        {&defaultMode, "Default mode", {"Light", "Dark", "Auto"}, "Auto"}};
    bool opened = true;
    for (const auto& p : parts) {
        std::string listed;
        for (const std::string& row : p.rows) listed += (listed.empty() ? "" : ", ") + row;
        check(p.part->sub && layoutOf(p.part->sub) == p.rows && p.part->item->getRightText() == p.value,
              name + "'s " + p.title + " lists " + listed + " alone, in that order, showing " + p.value + " at first");
        opened = opened && p.part->sub;
    }
    if (!opened) {
        delete rows;
        delete menu;
        hi::ui::setDefaultTheme(pluginDefault);
        return;
    }
    // Whether `part`'s row `row` is ticked alone among its rows, and the part shows it as its value
    auto tickedAlone = [](const ThemePart& part, const std::string& row) {
        int ticked = 0;
        bool own = false;
        for (hi::ui::menu::StayOpenItem* each : itemsOf(part.sub)) {
            ticked += each->isChecked() ? 1 : 0;
            own = own || (each->getText() == row && each->isChecked());
        }
        return own && ticked == 1 && part.item->getRightText() == row;
    };
    // The theme `name` shows under Rack's dark panel setting off and on
    auto checkShown = [pick, &name](Theme light, Theme dark, const std::string& where) {
        rack::settings::preferDarkPanels = false;
        check(shownTheme(*pick) == light, name + " shows " + themeName(light) + " " + where + " with Rack's dark panels off");
        rack::settings::preferDarkPanels = true;
        check(shownTheme(*pick) == dark, name + " shows " + themeName(dark) + " " + where + " with Rack's dark panels on");
    };
    // Each pick in turn, its part's row, the pick it leaves, Theme's text then, and what the panel shows, the last two
    // back on Default
    const struct { const ThemePart* part; const char* title; const char* row; Theme picked; const char* text; Theme light, dark; } picks[] = {
        {&color, "Color", "Rainbow", hi::ui::Theme("rainbow", ThemeMode::Default), "Rainbow, Default Auto",
         hi::ui::Theme("rainbow", ThemeMode::Light), hi::ui::Theme("rainbow", ThemeMode::Dark)},
        {&color, "Color", "Red", hi::ui::Theme("red", ThemeMode::Default), "Red, Default Auto",
         hi::ui::Theme("red", ThemeMode::Light), hi::ui::Theme("red", ThemeMode::Dark)},
        {&mode, "Mode", "Dark", hi::ui::Theme("red", ThemeMode::Dark), "Red, Dark",
         hi::ui::Theme("red", ThemeMode::Dark), hi::ui::Theme("red", ThemeMode::Dark)},
        {&mode, "Mode", "Light", hi::ui::Theme("red", ThemeMode::Light), "Red, Light",
         hi::ui::Theme("red", ThemeMode::Light), hi::ui::Theme("red", ThemeMode::Light)},
        {&mode, "Mode", "Auto", hi::ui::Theme("red", ThemeMode::Auto), "Red, Auto",
         hi::ui::Theme("red", ThemeMode::Light), hi::ui::Theme("red", ThemeMode::Dark)},
        {&color, "Color", "Default", hi::ui::Theme("", ThemeMode::Auto), "Default Orange, Auto",
         hi::ui::Theme("orange", ThemeMode::Light), hi::ui::Theme("orange", ThemeMode::Dark)},
        {&mode, "Mode", "Default", Theme(), "Default Orange, Default Auto",
         hi::ui::Theme("orange", ThemeMode::Light), hi::ui::Theme("orange", ThemeMode::Dark)}};
    for (const auto& p : picks) {
        hi::ui::menu::StayOpenItem* row = itemNamed(p.part->sub, p.row);
        const std::string what = std::string("picking ") + p.title + " " + p.row + " on " + name;
        check(row != nullptr, name + "'s " + p.title + " has " + p.row);
        if (!row) continue;
        checkOneStep(m, std::string("Theme ") + p.title + " " + p.row, [row]{ click(row); }, what);
        check(*pick == p.picked && tickedAlone(*p.part, p.row) && themeItem->getRightText() == p.text,
              what + " sets it, ticks it alone, shows it as " + p.title + "'s value and " + p.text + " as Theme's, not " +
                  themeItem->getRightText());
        checkShown(p.light, p.dark, "once " + std::string(p.title) + " " + p.row + " is picked");
    }
    // The plugin's default, each part picked in turn with the module on Default, Theme's text then, and what the
    // module shows, the last two back on Orange in Auto
    const struct { const ThemePart* part; const char* title; const char* row; Theme pluginDefault; const char* text; Theme light, dark; } defaults[] = {
        {&defaultColor, "Default color", "Rainbow", hi::ui::Theme("rainbow", ThemeMode::Auto), "Default Rainbow, Default Auto",
         hi::ui::Theme("rainbow", ThemeMode::Light), hi::ui::Theme("rainbow", ThemeMode::Dark)},
        {&defaultColor, "Default color", "Blue", hi::ui::Theme("blue", ThemeMode::Auto), "Default Blue, Default Auto",
         hi::ui::Theme("blue", ThemeMode::Light), hi::ui::Theme("blue", ThemeMode::Dark)},
        {&defaultMode, "Default mode", "Dark", hi::ui::Theme("blue", ThemeMode::Dark), "Default Blue, Default Dark",
         hi::ui::Theme("blue", ThemeMode::Dark), hi::ui::Theme("blue", ThemeMode::Dark)},
        {&defaultMode, "Default mode", "Light", hi::ui::Theme("blue", ThemeMode::Light), "Default Blue, Default Light",
         hi::ui::Theme("blue", ThemeMode::Light), hi::ui::Theme("blue", ThemeMode::Light)},
        {&defaultColor, "Default color", "Orange", hi::ui::Theme("orange", ThemeMode::Light), "Default Orange, Default Light",
         hi::ui::Theme("orange", ThemeMode::Light), hi::ui::Theme("orange", ThemeMode::Light)},
        {&defaultMode, "Default mode", "Auto", hi::ui::Theme("orange", ThemeMode::Auto), "Default Orange, Default Auto",
         hi::ui::Theme("orange", ThemeMode::Light), hi::ui::Theme("orange", ThemeMode::Dark)}};
    for (const auto& d : defaults) {
        hi::ui::menu::StayOpenItem* row = itemNamed(d.part->sub, d.row);
        const std::string what = std::string(d.title) + " " + d.row + " on " + name;
        check(row != nullptr, name + "'s " + d.title + " has " + d.row);
        if (!row) continue;
        json_t* before = APP->engine->moduleToJson(m);
        checkNoStep([row]{ click(row); }, what);
        json_t* after = APP->engine->moduleToJson(m);
        check(json_equal(before, after), what + " changes nothing in the module");
        json_decref(before);
        json_decref(after);
        check(hi::ui::defaultTheme() == d.pluginDefault && tickedAlone(*d.part, d.row) && *pick == Theme() &&
                  themeItem->getRightText() == d.text,
              what + " sets that part of the plugin's default, ticks it alone and shows it, and Theme shows " + d.text +
                  ", the module staying on Default, not " + themeItem->getRightText());
        checkShown(d.light, d.dark, "on Default once " + what + " is picked");
    }
    delete rows;
    delete menu;
    rack::settings::preferDarkPanels = preferDark;
    hi::ui::setDefaultTheme(pluginDefault);
}

// Each module's theme (Panel theme in docs/design.md): PolyQuanta's and Blank's picks, through their own menus, and
// the plugin's default shared by every module, each part apart: "Default color ▸ Red" picked from a PolyQuanta's menu
// shows Red on a Blank and on another PolyQuanta on Default, while a module with its own color, Violet, keeps it, and
// "Default mode ▸ Dark" picked from the Blank's menu shows Dark on every module on Default's mode, the one with its own
// color included, but not on one with its own Light; then the default back to Orange in Auto from each menu.
void checkThemes() {
    using hi::ui::Theme;
    using hi::ui::layout::shownTheme;
    freshHistory();
    PolyQuanta* m = addedModule();
    checkThemePicks(m, &m->panelTheme, [m]{ return polyQuantaMenu(m); }, "PolyQuanta");
    Blank* b = addedBlank();
    checkThemePicks(b, &b->panelTheme, [b]{ return blankMenu(b); }, "Blank");
    PolyQuanta* other = addedModule();
    PolyQuanta* own = addedModule();
    own->panelTheme = hi::ui::Theme("violet", ThemeMode::Default);
    PolyQuanta* light = addedModule();
    light->panelTheme = hi::ui::Theme("", ThemeMode::Light);
    const bool preferDark = rack::settings::preferDarkPanels;
    rack::settings::preferDarkPanels = false;
    const Theme pluginDefault = hi::ui::defaultTheme();
    hi::ui::setDefaultTheme(hi::ui::Theme("orange", ThemeMode::Auto));
    auto pickDefault = [](rack::ui::Menu* menu, const std::string& part, const std::string& row) {
        hi::ui::menu::StayOpenItem* themeItem = itemInSection(menu, "Panel", "Theme");
        rack::ui::Menu* rows = themeItem ? themeItem->createChildMenu() : nullptr;
        {
            ThemePart opened(rows, part);
            hi::ui::menu::StayOpenItem* item = opened.sub ? itemNamed(opened.sub, row) : nullptr;
            check(item != nullptr, "the Theme menu's " + part + " has " + row);
            if (item) click(item);
        }
        delete rows;
        delete menu;
    };
    pickDefault(polyQuantaMenu(m), "Default color", "Red");
    check(shownTheme(b->panelTheme) == hi::ui::Theme("red", ThemeMode::Light) &&
              shownTheme(other->panelTheme) == hi::ui::Theme("red", ThemeMode::Light),
          "Default color Red picked on a PolyQuanta shows Red on a Blank and another PolyQuanta on Default");
    check(shownTheme(own->panelTheme) == hi::ui::Theme("violet", ThemeMode::Light),
          "Default color Red leaves a module that picked Violet on Violet");
    pickDefault(blankMenu(b), "Default mode", "Dark");
    check(shownTheme(m->panelTheme) == hi::ui::Theme("red", ThemeMode::Dark) &&
              shownTheme(other->panelTheme) == hi::ui::Theme("red", ThemeMode::Dark) &&
              shownTheme(own->panelTheme) == hi::ui::Theme("violet", ThemeMode::Dark),
          "Default mode Dark picked on a Blank shows Dark on the PolyQuantas on Default's mode, Violet's included");
    check(shownTheme(light->panelTheme) == hi::ui::Theme("red", ThemeMode::Light),
          "Default mode Dark leaves a module that picked Light on Light, in the default's color");
    pickDefault(blankMenu(b), "Default color", "Orange");
    pickDefault(polyQuantaMenu(m), "Default mode", "Auto");
    check(hi::ui::defaultTheme() == hi::ui::Theme("orange", ThemeMode::Auto) &&
              shownTheme(other->panelTheme) == hi::ui::Theme("orange", ThemeMode::Light),
          "Default color Orange and Default mode Auto put the default back, and a module on Default shows Orange Light");
    rack::settings::preferDarkPanels = preferDark;
    hi::ui::setDefaultTheme(pluginDefault);
    for (PolyQuanta* p : {m, other, own, light}) removeModule(p);
    removeBlank(b);
}

// The rows of "Theme ▸"'s submenu `part`, such as "Color", in a module menu `buildMenu` builds, opened as a click opens
// them, the module menu reading the user's themes folder again as it's built
std::vector<std::string> themePartRows(const std::function<rack::ui::Menu*()>& buildMenu, const std::string& part) {
    rack::ui::Menu* menu = buildMenu();
    hi::ui::menu::StayOpenItem* themeItem = itemInSection(menu, "Panel", "Theme");
    rack::ui::Menu* rows = themeItem ? themeItem->createChildMenu() : nullptr;
    std::vector<std::string> out;
    {
        ThemePart opened(rows, part);
        if (opened.sub) out = layoutOf(opened.sub);
    }
    delete rows;
    delete menu;
    return out;
}

// "Color ▸"'s rows with the user's themes `user`, by name, after the plugin's own and a separator, while there are any
std::vector<std::string> colorRowsWith(const std::vector<std::string>& user) {
    std::vector<std::string> rows = {"Default", "—"};
    const std::vector<std::string> shipped = indexThemeNames();
    rows.insert(rows.end(), shipped.begin(), shipped.end());
    if (!user.empty()) rows.push_back("—");
    rows.insert(rows.end(), user.begin(), user.end());
    return rows;
}

// The users' themes (Themes users build in docs/design.md), theme files in their themes folder in Rack's user folder:
// "Color ▸" and "Default color ▸" list them after the plugin's own and a separator, by name, reading the folder again
// each time the module menu opens, so a file put there since shows. A file that isn't a theme, one taking a shipped theme's
// id and a file of another kind aren't listed. A pick of one is one step, its panel shows its look, and a panel showing
// it, inside the framebuffer the module browser draws its preview into, draws again once its file is read again with
// other colors.
void checkUserThemes() {
    using hi::ui::Theme;
    using hi::ui::Paint;
    using hi::ui::PanelColor;
    using hi::ui::layout::panelLook;
    WidgetScene widgetScene;
    freshHistory();
    const bool preferDark = rack::settings::preferDarkPanels;
    rack::settings::preferDarkPanels = false;
    const Theme pluginDefault = hi::ui::defaultTheme();
    hi::ui::setDefaultTheme(Theme("orange", ThemeMode::Auto));
    setUserThemeFiles({{"zest.json", userThemeFile("Zest", "yellow")}, {"apple.json", userThemeFile("apple", "green")},
                       {"broken.json", "{\"name\": "}, {"orange.json", userThemeFile("Fake Orange", "blue")},
                       {"notes.txt", "not a theme"}});
    PolyQuanta* m = addedModule();
    const std::function<rack::ui::Menu*()> menuOf = [m]{ return polyQuantaMenu(m); };
    const std::vector<std::string> colorRows = colorRowsWith({"apple", "Zest"});
    check(themePartRows(menuOf, "Color") == colorRows,
          "Color ▸ lists the user's themes after the plugin's own and a separator, by name, apple then Zest, leaving out the "
          "file that isn't a theme, the one taking Orange's id and the text file");
    check(themePartRows(menuOf, "Default color") == std::vector<std::string>(colorRows.begin() + 2, colorRows.end()),
          "Default color ▸ lists the user's themes after the plugin's own the same way");
    hi::ui::writeText(rack::system::join(hi::ui::userThemesFolder(), "banana.json"), userThemeFile("Banana", "violet"));
    check(themePartRows(menuOf, "Color") == colorRowsWith({"apple", "Banana", "Zest"}),
          "a theme file put in the folder since the module menu last opened shows the next time it opens, in its place by name");

    rack::ui::Menu* menu = polyQuantaMenu(m);
    hi::ui::menu::StayOpenItem* themeItem = itemInSection(menu, "Panel", "Theme");
    rack::ui::Menu* rows = themeItem ? themeItem->createChildMenu() : nullptr;
    {
        ThemePart color(rows, "Color");
        hi::ui::menu::StayOpenItem* zest = color.sub ? itemNamed(color.sub, "Zest") : nullptr;
        check(zest != nullptr, "Color ▸ has Zest");
        if (zest) checkOneStep(m, "Theme Color Zest", [zest]{ click(zest); }, "picking Color Zest");
        check(m->panelTheme.id == "zest" && panelLook(m->panelTheme).panel == Paint(PanelColor::Yellow),
              "picking Zest shows its Light look, a Yellow panel, under Default's Auto with Rack's dark panels off");
    }
    delete rows;
    delete menu;

    PolyQuanta* shown = addedModule();
    shown->panelTheme = Theme("zest", ThemeMode::Light);
    rack::widget::FramebufferWidget* preview = new rack::widget::FramebufferWidget;
    rack::app::ModuleWidget* w = modelPolyQuanta->createModuleWidget(shown);
    preview->addChild(w);
    w->step();
    preview->dirty = false;
    w->step();
    check(!preview->dirty, "a panel showing a user theme isn't drawn again while its theme stays");
    hi::ui::writeText(rack::system::join(hi::ui::userThemesFolder(), "zest.json"), userThemeFile("Zest", "red"));
    hi::ui::readUserThemes();
    w->step();
    check(preview->dirty && panelLook(shown->panelTheme).panel == Paint(PanelColor::Red),
          "a panel showing a user theme draws again in its new colors once its file is read again with other colors");
    delete preview;      // deleting the module's widget removes its module from the engine and deletes it

    removeModule(m);
    setUserThemeFiles({});
    rack::settings::preferDarkPanels = preferDark;
    hi::ui::setDefaultTheme(pluginDefault);
}

// "Import theme file…", last in "Theme ▸" after a separator (Themes users build in docs/design.md): it closes the menu,
// and the file picked in the system's file dialog, which opens in the folder of the last file picked for import, is
// copied as it is into the user's themes folder and picked for the module as one undo step named "Theme Import theme
// file", which Undo takes back, leaving the file. A file taking a shipped theme's id or "default", or that isn't a
// theme, is refused with a warning naming it and why, copying and picking nothing. A file of a user theme's name
// replaces it only once the user answers OK, and the panel then draws its new colors, and the folder's own file picks
// its theme without asking. A cancelled dialog does nothing. While the module follows a set's main module, the item is
// greyed, "Follows PolyQuanta".
void checkImportThemeFile() {
    using hi::ui::Theme;
    using hi::ui::Paint;
    using hi::ui::PanelColor;
    using hi::ui::layout::panelLook;
    freshHistory();
    setUserThemeFiles({});
    const std::string source = std::string(PQ_REPO) + "/build/harness/theme-import-source";
    rack::system::removeRecursively(source);
    rack::system::createDirectories(source);
    const std::string yellowSunset = userThemeFile("Sunset", "yellow"), violetSunset = userThemeFile("Sunset", "violet");
    const std::string broken = "{\"name\": \"Broken\", \"light\": {\"panel\": \"orange\"}}";
    hi::ui::writeText(source + "/sunset.json", yellowSunset);
    hi::ui::writeText(source + "/orange.json", userThemeFile("Fake Orange", "blue"));
    hi::ui::writeText(source + "/default.json", userThemeFile("Fake Default", "blue"));
    hi::ui::writeText(source + "/broken.json", broken);
    const std::string imported = rack::system::join(hi::ui::userThemesFolder(), "sunset.json");
    auto folderText = [](const std::string& path) {
        std::string text;
        return hi::ui::readText(path, text) ? text : std::string("(none)");
    };

    // The dialogs the harness answers in place of the system's: the file `chosen`, "" for a cancel, and `answer` to the
    // replace question, each call kept
    hi::ui::SystemDialogs& dialogs = hi::ui::systemDialogs();
    const hi::ui::SystemDialogs unexpected = dialogs;
    std::string chosen;
    bool answer = false;
    std::vector<std::string> starts, questions, warnings;
    dialogs.openFile = [&chosen, &starts](const std::string& start, const std::string&) { starts.push_back(start); return chosen; };
    dialogs.confirm = [&answer, &questions](const std::string& question) { questions.push_back(question); return answer; };
    dialogs.warn = [&warnings](const std::string& failure) { warnings.push_back(failure); };

    // Clicks the module menu's Theme ▸ Import theme file… for `module`, with `path` picked, and whether it closes the
    // menu, as Rack's own items do
    auto clickImport = [&chosen](const std::function<rack::ui::Menu*()>& buildMenu, const std::string& path) {
        chosen = path;
        rack::ui::Menu* menu = buildMenu();
        hi::ui::menu::StayOpenItem* themeItem = itemInSection(menu, "Panel", "Theme");
        rack::ui::Menu* rows = themeItem ? themeItem->createChildMenu() : nullptr;
        hi::ui::menu::StayOpenItem* item = rows ? itemNamed(rows, "Import theme file…") : nullptr;
        check(item != nullptr, "Theme ▸ has Import theme file…");
        const bool closes = item && clickCloses(item);
        delete rows;
        delete menu;
        return closes;
    };
    PolyQuanta* m = addedModule();
    const std::function<rack::ui::Menu*()> menuOf = [m]{ return polyQuantaMenu(m); };

    bool closes = false;
    checkOneStep(m, "Theme Import theme file", [&]{ closes = clickImport(menuOf, source + "/sunset.json"); }, "importing sunset.json");
    check(closes, "Import theme file… closes the menu");
    check(folderText(imported) == yellowSunset && m->panelTheme.id == "sunset" && warnings.empty() && questions.empty(),
          "importing sunset.json copies it into the themes folder as it is and picks Sunset");
    check(themePartRows(menuOf, "Color") == colorRowsWith({"Sunset"}), "Color ▸ then lists Sunset among the user's themes");
    APP->history->undo();
    check(m->panelTheme.id.empty() && folderText(imported) == yellowSunset, "Undo takes the pick back and leaves the file");
    APP->history->redo();

    // Refusals
    const struct { const char* file; std::string reason; } refused[] = {
        {"orange.json", hi::ui::reservedThemeReason("orange")},
        {"default.json", hi::ui::reservedThemeReason("default")},
        {"broken.json", [&broken]{ hi::ui::ThemeFile t; std::string reason; hi::ui::themeFromText(broken, "broken", t, reason); return reason; }()}};
    for (const auto& r : refused) {
        warnings.clear();
        checkNoStep([&]{ clickImport(menuOf, source + "/" + r.file); }, std::string("importing ") + r.file);
        check(warnings.size() == 1 && !r.reason.empty() && warnings[0].find(r.file) != std::string::npos &&
                  warnings[0].find(r.reason) != std::string::npos,
              std::string("importing ") + r.file + " warns, naming the file and why, not: " + (warnings.empty() ? "" : warnings[0]));
        check(!rack::system::exists(rack::system::join(hi::ui::userThemesFolder(), r.file)) && m->panelTheme.id == "sunset",
              std::string("importing ") + r.file + " copies nothing and keeps the module's pick");
    }
    check(!starts.empty() && starts.back() == source, "the import's dialog opens in the folder of the file last picked for import");

    // Replacing a user theme of the same name, declined, then accepted
    hi::ui::writeText(source + "/sunset.json", violetSunset);
    m->panelTheme = Theme("red", ThemeMode::Light);
    warnings.clear();
    answer = false;
    checkNoStep([&]{ clickImport(menuOf, source + "/sunset.json"); }, "importing sunset.json over the user's, declined");
    check(questions.size() == 1 && questions[0].find("sunset.json") != std::string::npos && folderText(imported) == yellowSunset &&
              m->panelTheme.id == "red" && warnings.empty(),
          "importing sunset.json over the user's asks first, naming it, and a declined replace copies and picks nothing");
    answer = true;
    checkOneStep(m, "Theme Import theme file", [&]{ clickImport(menuOf, source + "/sunset.json"); }, "importing sunset.json over the user's");
    check(questions.size() == 2 && folderText(imported) == violetSunset && m->panelTheme.id == "sunset" &&
              panelLook(m->panelTheme).panel == Paint(PanelColor::Violet),
          "a replace answered OK copies the new file over the user's, picks it, and the panel draws its new colors");
    m->panelTheme = Theme("red", ThemeMode::Light);
    checkOneStep(m, "Theme Import theme file", [&]{ clickImport(menuOf, imported); }, "importing the themes folder's own sunset.json");
    check(questions.size() == 2 && m->panelTheme.id == "sunset" && folderText(imported) == violetSunset,
          "importing the themes folder's own file picks its theme without asking to replace it");

    // A cancelled dialog
    const size_t asked = starts.size();
    checkNoStep([&]{ clickImport(menuOf, ""); }, "a cancelled import");
    check(starts.size() == asked + 1 && questions.size() == 2 && warnings.empty(), "a cancelled import asks and warns nothing");

    // While the module follows a set's main module
    Blank* b = addedBlank();
    b->joinedMain = [m]{ return static_cast<const hi::ui::ThemePick*>(m); };
    b->joinedName = "PolyQuanta";
    {
        rack::ui::Menu* menu = blankMenu(b);
        hi::ui::menu::StayOpenItem* themeItem = itemInSection(menu, "Panel", "Theme");
        rack::ui::Menu* rows = themeItem ? themeItem->createChildMenu() : nullptr;
        hi::ui::menu::StayOpenItem* item = rows ? itemNamed(rows, "Import theme file…") : nullptr;
        if (item) item->refresh();
        check(item && item->disabled && item->rightText == hi::ui::followsText(b),
              "a joined Blank's Import theme file… is greyed, Follows PolyQuanta");
        delete rows;
        delete menu;
    }
    removeBlank(b);

    dialogs = unexpected;
    removeModule(m);
    rack::system::removeRecursively(source);
    setUserThemeFiles({});
}

// A missing theme, one whose file has gone (Themes users build in docs/design.md): a module whose pick names one shows
// the plugin default's color in its own mode, "Theme ▸" reads "sunset (missing), Dark", "Color ▸" lists it last,
// ticked and greyed with "Missing", and the patch saves its id again, so the theme shows once its file is back, read as
// the module menu next opens, Theme ▸'s value naming it before Theme ▸ opens. Picking another theme drops its row from the open submenu, and Undo brings it back. A plugin
// default naming a missing theme shows Orange, "Default color ▸" listing it the same way, and a panel showing a missing
// theme draws again when the plugin's default changes, since it draws the default's.
void checkMissingTheme() {
    using hi::ui::Theme;
    using hi::ui::layout::panelLook;
    WidgetScene widgetScene;
    freshHistory();
    setUserThemeFiles({});
    const bool preferDark = rack::settings::preferDarkPanels;
    rack::settings::preferDarkPanels = false;
    const Theme pluginDefault = hi::ui::defaultTheme();
    hi::ui::setDefaultTheme(Theme("blue", ThemeMode::Auto));
    PolyQuanta* m = addedModule();
    m->panelTheme = Theme("sunset", ThemeMode::Dark);
    check(panelLook(m->panelTheme) == hi::ui::themeLook(Theme("blue", ThemeMode::Dark)),
          "a module on a missing theme shows the plugin default's color, Blue, in its own mode, Dark");
    json_t* saved = APP->engine->moduleToJson(m);
    const json_t* data = json_object_get(saved, "data");
    const char* color = json_string_value(json_object_get(data, "themeColor"));
    const char* mode = json_string_value(json_object_get(data, "themeMode"));
    check(color && mode && std::string(color) == "sunset" && std::string(mode) == "dark", "the patch saves a missing theme's id again");
    json_decref(saved);

    // Missing rows, which an open submenu drops and brings back as picks and undos leave and come back to the theme
    // Whether `sub`'s last row is the missing theme `id`, ticked and greyed with "Missing" as its right-hand text
    auto missingRowLast = [](rack::ui::Menu* sub, const std::string& id) {
        const std::vector<hi::ui::menu::StayOpenItem*> items = sub ? itemsOf(sub) : std::vector<hi::ui::menu::StayOpenItem*>();
        hi::ui::menu::StayOpenItem* row = items.empty() ? nullptr : items.back();
        if (row) row->refresh();
        return row && row->getText() == id && row->disabled && row->isChecked() && row->rightText.find(hi::ui::kMissingThemeReason) == 0;
    };
    rack::widget::Widget* overlay = new rack::widget::Widget;    // what Rack's menu overlay is to its menus
    rack::ui::Menu* menu = polyQuantaMenu(m);
    overlay->addChild(menu);
    hi::ui::menu::StayOpenItem* themeItem = itemInSection(menu, "Panel", "Theme");
    check(themeItem && themeItem->getRightText() == "sunset (missing), Dark",
          "Theme ▸ marks a missing theme missing, by its id, not " + (themeItem ? themeItem->getRightText() : std::string()));
    rack::ui::Menu* rows = themeItem ? openSubmenu(menu, themeItem) : nullptr;
    hi::ui::menu::StayOpenItem* colorItem = rows ? itemNamed(rows, "Color") : nullptr;
    rack::ui::Menu* colorSub = colorItem ? openSubmenu(rows, colorItem) : nullptr;
    std::vector<std::string> withMissing = colorRowsWith({});
    withMissing.push_back("sunset");
    check(colorSub && layoutOf(colorSub) == withMissing && missingRowLast(colorSub, "sunset") && colorItem->getRightText() == "sunset",
          "Color ▸ lists a missing theme last, by its id, ticked and greyed with Missing beside it");
    hi::ui::menu::StayOpenItem* red = colorSub ? itemNamed(colorSub, "Red") : nullptr;
    if (red) click(red);
    if (colorItem) colorItem->followRows();
    colorSub = rows ? rows->childMenu : nullptr;
    check(colorSub && layoutOf(colorSub) == colorRowsWith({}), "picking Red drops the missing theme's row from the open Color ▸");
    APP->history->undo();
    if (colorItem) colorItem->followRows();
    colorSub = rows ? rows->childMenu : nullptr;
    check(m->panelTheme.id == "sunset" && missingRowLast(colorSub, "sunset"), "Undo brings the missing theme back, and its row");
    delete overlay;

    // Its file back, read as the module menu next opens
    hi::ui::writeText(rack::system::join(hi::ui::userThemesFolder(), "sunset.json"), userThemeFile("Sunset", "yellow"));
    menu = polyQuantaMenu(m);
    themeItem = itemInSection(menu, "Panel", "Theme");
    check(themeItem && themeItem->getRightText() == "Sunset, Dark",
          "once its file is back, the module menu's Theme ▸ names the theme by its file's name as the menu opens, before "
          "Theme ▸ opens, not " + (themeItem ? themeItem->getRightText() : std::string()));
    delete menu;
    const std::function<rack::ui::Menu*()> menuOf = [m]{ return polyQuantaMenu(m); };
    check(themePartRows(menuOf, "Color") == colorRowsWith({"Sunset"}) &&
              panelLook(m->panelTheme) == hi::ui::themeLook(Theme("sunset", ThemeMode::Dark)),
          "then Color ▸ lists Sunset among the user's themes and the module shows its Dark look");

    // A missing default
    setUserThemeFiles({});
    hi::ui::setDefaultTheme(Theme("gone", ThemeMode::Default));
    PolyQuanta* onDefault = addedModule();
    check(panelLook(onDefault->panelTheme) == hi::ui::themeLook(Theme("orange", ThemeMode::Light)) &&
              panelLook(m->panelTheme) == hi::ui::themeLook(Theme("orange", ThemeMode::Dark)),
          "while the plugin's default names a missing theme, a module on Default and one on a missing theme show Orange");
    menu = polyQuantaMenu(onDefault);
    themeItem = itemInSection(menu, "Panel", "Theme");
    check(themeItem && themeItem->getRightText() == "Default gone (missing), Default Auto",
          "Theme ▸ marks a missing default missing, not " + (themeItem ? themeItem->getRightText() : std::string()));
    rows = themeItem ? themeItem->createChildMenu() : nullptr;
    {
        ThemePart defaultColor(rows, "Default color");
        check(missingRowLast(defaultColor.sub, "gone"), "Default color ▸ lists a missing default last, ticked and greyed with Missing beside it");
    }
    delete rows;
    delete menu;

    // A panel on a missing theme draws again once the default it shows in its place changes
    hi::ui::setDefaultTheme(Theme("blue", ThemeMode::Default));
    PolyQuanta* shown = addedModule();
    shown->panelTheme = Theme("sunset", ThemeMode::Light);
    rack::widget::FramebufferWidget* preview = new rack::widget::FramebufferWidget;
    rack::app::ModuleWidget* w = modelPolyQuanta->createModuleWidget(shown);
    preview->addChild(w);
    w->step();
    preview->dirty = false;
    hi::ui::setDefaultTheme(Theme("red", ThemeMode::Default));
    w->step();
    check(preview->dirty, "a panel on a missing theme draws again once the plugin's default it shows in its place changes");
    delete preview;      // deleting the module's widget removes its module from the engine and deletes it

    for (PolyQuanta* p : {m, onDefault}) removeModule(p);
    rack::settings::preferDarkPanels = preferDark;
    hi::ui::setDefaultTheme(pluginDefault);
}

// A module's panel asks for the user's themes folder to be read again as it's made, for a module added or each module
// of a patch opened, and the next panel step reads it, so a theme file put in the folder or taken out since it was last
// read shows on the panels without a menu opening (Themes users build in docs/design.md), and a step reads nothing while
// nothing asks.
void checkUserThemesReadAsModulesAdd() {
    using hi::ui::Theme;
    using hi::ui::Paint;
    using hi::ui::PanelColor;
    using hi::ui::layout::panelLook;
    WidgetScene widgetScene;
    setUserThemeFiles({});
    const bool preferDark = rack::settings::preferDarkPanels;
    rack::settings::preferDarkPanels = false;
    const Theme pluginDefault = hi::ui::defaultTheme();
    hi::ui::setDefaultTheme(Theme("blue", ThemeMode::Auto));
    const std::string dusk = rack::system::join(hi::ui::userThemesFolder(), "dusk.json");

    // A module of a patch naming a theme whose file was put in the folder since it was last read: its data loads before
    // its widget is made, as Rack 2.6.6's Engine::fromJson loads a module before RackWidget::fromJson makes its widget
    hi::ui::writeText(dusk, userThemeFile("Dusk", "violet"));
    PolyQuanta* m = addedModule();
    m->panelTheme = Theme("dusk", ThemeMode::Light);
    rack::widget::FramebufferWidget* frame = new rack::widget::FramebufferWidget;
    rack::app::ModuleWidget* w = modelPolyQuanta->createModuleWidget(m);
    frame->addChild(w);
    w->step();
    check(!hi::ui::themeMissing("dusk") && panelLook(m->panelTheme).panel == Paint(PanelColor::Violet),
          "a module added naming a theme file put in the folder since it was last read shows its theme from its first step, "
          "no menu opening");

    // No module added: a step reads nothing
    rack::system::remove(dusk);
    w->step();
    check(!hi::ui::themeMissing("dusk"), "a panel's step reads the folder again only once a module is added, not at each frame");

    // Another module added: the next panel step finds the file gone, and the panel on it draws the default's color
    frame->dirty = false;
    rack::app::ModuleWidget* other = modelBlank->createModuleWidget(addedBlank());
    w->step();
    check(hi::ui::themeMissing("dusk") && frame->dirty && panelLook(m->panelTheme).panel == Paint(PanelColor::Blue),
          "once another module is added, a theme file taken out of the folder shows missing at the next panel step, and the "
          "panel on it draws again in the default's Blue");
    delete other;        // deleting a module's widget removes its module from the engine and deletes it
    delete frame;

    setUserThemeFiles({});
    rack::settings::preferDarkPanels = preferDark;
    hi::ui::setDefaultTheme(pluginDefault);
}

// Blank's module menu has only its Panel section, with Theme ▸ (Blank panel in docs/design.md).
void checkBlankMenu() {
    Blank* b = addedBlank();
    rack::ui::Menu* menu = blankMenu(b);
    check(sectionLabels(menu) == std::vector<std::string>({"Panel"}), "Blank's module menu has only its Panel section");
    check(sectionOffers(menu, "Panel", {"Theme"}), "Blank's Panel section offers only Theme");
    delete menu;
    removeBlank(b);
}

// A dev build's Blank menu adds "Test components" to its Panel section (Dev-build tools in docs/design.md), greyed,
// with the width the samples need as its reason, while the Blank is narrower, and ticked once clicked, which records no
// step and changes nothing its patch saves. Its widget then shows a sample of each component, the knob, the jack and
// the screw in the Blank's look's colors and the rest in the theme builder's looks (Switches and buttons): a knob, a
// jack and a screw, two lights, unlit and lit, three buttons, up, lit, and lit
// and pressed, and the two- and three-position switches, upright and sideways, each in every position, all inside the
// panel, centred on it, and hides them while the tick is off or the Blank is narrower again.
void checkTestComponents() {
    using namespace hi::ui::layout;
    using Kind = ComponentSample::Kind;
    WidgetScene widgetScene;
    PluginInRepo inRepo;
    Blank* b = addedBlank();
    const int needed = testComponentsHp();
    rack::ui::Menu* menu = blankMenu(b, true);
    check(sectionOffers(menu, "Panel", {"Theme", "Test components"}), "a dev build's Blank's Panel section offers Theme and Test components");
    hi::ui::menu::StayOpenItem* item = itemNamed(menu, "Test components");
    if (!item) {
        delete menu;
        removeBlank(b);
        return;
    }
    b->width = needed - 1;
    item->refresh();
    check(item->disabled && item->rightText.find(std::to_string(needed)) != std::string::npos,
          rack::string::f("Test components is greyed on a %d HP Blank, its reason naming the %d HP it needs", needed - 1, needed));
    b->width = needed;
    item->refresh();
    check(!item->disabled && !item->isChecked(), rack::string::f("Test components is unticked and not greyed on a %d HP Blank", needed));
    json_t* before = APP->engine->moduleToJson(b);
    checkNoStep([item]{ click(item); }, "Test components");
    json_t* after = APP->engine->moduleToJson(b);
    item->refresh();
    check(item->isChecked() && b->testComponents && json_equal(before, after), "Test components ticks and changes nothing the patch saves");
    json_decref(before);
    json_decref(after);
    delete menu;

    BlankWidget* w = dynamic_cast<BlankWidget*>(modelBlank->createModuleWidget(b));
    w->step();
    check(w->samples && w->samples->visible, "a Blank wide enough with Test components on shows the samples");
    if (w->samples) {
        // Each sample's kind and state, and a switch's positions and turn
        std::map<std::string, int> shown;
        bool inside = true;
        const rack::math::Rect panel(rack::math::Vec(), w->box.size);
        for (rack::widget::Widget* s : w->samples->children) {
            const rack::math::Rect box(w->samples->box.pos.plus(s->box.pos), s->box.size);
            inside = inside && panel.contains(box);
            std::string key;
            if (dynamic_cast<PanelKnob*>(s)) key = "knob";
            else if (dynamic_cast<PanelJack*>(s)) key = "jack";
            else if (dynamic_cast<PanelScrew*>(s)) key = "screw";
            else if (auto* l = dynamic_cast<PanelLight<rack::componentlibrary::GreenLight>*>(s)) {
                l->step();
                key = l->color.a > 0.f ? "light lit" : "light unlit";
            } else if (auto* p = dynamic_cast<PanelLightButton<rack::componentlibrary::GreenLight>*>(s)) {
                p->step();
                key = std::string("button ") + (p->isPressed() ? "pressed " : "up ") + (p->light->color.a > 0.f ? "lit" : "unlit");
            } else if (auto* sw = dynamic_cast<PanelSwitch*>(s))
                key = rack::string::f("switch %d%s at %d", sw->positions, sw->sideways ? " sideways" : "", sw->position());
            ++shown[key];
        }
        std::map<std::string, int> want = {{"knob", 1}, {"jack", 1}, {"screw", 1}, {"light unlit", 1}, {"light lit", 1},
                                           {"button up unlit", 1}, {"button up lit", 1}, {"button pressed lit", 1}};
        for (int positions : {2, 3})
            for (bool sideways : {false, true})
                for (int p = 0; p < positions; ++p) want[rack::string::f("switch %d%s at %d", positions, sideways ? " sideways" : "", p)] = 1;
        std::string got;
        for (const auto& k : shown) got += rack::string::f(" %s ×%d,", k.first.c_str(), k.second);
        check(shown == want, "the samples are a knob, a jack, a screw, a light unlit and lit, a button up, lit, and pressed, and each "
                             "switch upright and sideways in each position, not" + got);
        check(inside && std::fabs(w->samples->box.getCenter().x - w->box.size.x * 0.5f) < 1e-3f, "the samples sit inside the panel, centred on it");
        // The knob, jack and screw samples take the Blank's look's colors, as its panel's own would
        PanelKnob* sampleKnob = nullptr;
        PanelJack* sampleJack = nullptr;
        PanelScrew* sampleScrew = nullptr;
        for (rack::widget::Widget* s : w->samples->children) {
            if (auto* k = dynamic_cast<PanelKnob*>(s)) sampleKnob = k;
            if (auto* j = dynamic_cast<PanelJack*>(s)) sampleJack = j;
            if (auto* sc = dynamic_cast<PanelScrew*>(s)) sampleScrew = sc;
        }
        const struct { hi::ui::Theme theme; hi::ui::PanelColor print, panel; } looks[] = {
            {hi::ui::Theme("yellow", ThemeMode::Dark), hi::ui::PanelColor::Yellow, hi::ui::PanelColor::Black},
            {hi::ui::Theme("orange", ThemeMode::Light), hi::ui::PanelColor::Black, hi::ui::PanelColor::Orange}};
        for (const auto& look : looks) {
            b->panelTheme = look.theme;
            w->step();
            check(sampleKnob && sampleJack && sampleScrew && sampleKnob->shownColor() == look.print && sampleJack->shownColor() == look.print &&
                      sampleScrew->shownColor() == look.panel,
                  "on a " + themeName(look.theme) + " Blank, the knob and jack samples show " +
                      hi::ui::panelColorWord(look.print) + " and the screw " + hi::ui::panelColorWord(look.panel));
        }
        b->panelTheme = hi::ui::Theme();
        // Wider, they stay centred
        b->width = needed + 4;
        w->step();
        check(w->samples->visible && std::fabs(w->samples->box.getCenter().x - w->box.size.x * 0.5f) < 1e-3f,
              "on a wider Blank the samples stay centred");
        b->width = needed - 1;
        w->step();
        check(!w->samples->visible, "the samples hide once the Blank is narrower than they need");
        b->width = needed;
        b->testComponents = false;
        w->step();
        check(!w->samples->visible, "the samples hide once Test components is off");
    }
    delete w;   // which removes its module from the engine and deletes it
}

// A Blank's patch holds its width and its theme, which a load brings back, and a patch without them keeps a new
// Blank's, 1 HP on Default; Rack's Initialize returns its theme to Default and keeps its width (Blank panel and
// Initialize in docs/design.md), as one step, which Undo takes back.
void checkBlankPatch() {
    using hi::ui::Theme;
    Blank* saved = addedBlank();
    saved->width = 7;
    saved->panelTheme = hi::ui::Theme("green", ThemeMode::Dark);
    json_t* patch = saved->dataToJson();
    Blank* loaded = addedBlank();
    loaded->dataFromJson(patch);
    check(loaded->width == 7 && loaded->panelTheme == hi::ui::Theme("green", ThemeMode::Dark),
          "a Blank's patch brings back its width and its theme and mode");
    json_t* empty = json_object();
    Blank* bare = addedBlank();
    bare->dataFromJson(empty);
    check(bare->width == Blank::kNewWidthHp && bare->panelTheme == Theme(), "a patch without a Blank's keys keeps a new Blank's, 1 HP on Default");
    json_decref(empty);
    json_decref(patch);

    freshHistory();
    json_t* before = APP->engine->moduleToJson(saved);
    rack::history::ModuleChange* h = new rack::history::ModuleChange;
    h->name = "initialize module";
    h->moduleId = saved->id;
    h->oldModuleJ = json_deep_copy(before);
    APP->engine->resetModule(saved);
    h->newModuleJ = APP->engine->moduleToJson(saved);
    APP->history->push(h);
    check(saved->panelTheme == Theme() && saved->width == 7, "Initialize returns a Blank's theme to Default and keeps its width");
    APP->history->undo();
    check(saved->panelTheme == hi::ui::Theme("green", ThemeMode::Dark) && saved->width == 7, "Undo of Initialize brings a Blank's theme back");
    json_decref(before);
    for (Blank* b : {saved, loaded, bare}) removeBlank(b);
}

// A Blank in Rack's own rack (Blank panel in docs/design.md): added 1 HP wide; a drag of either edge's handle with the
// left button resizes it to the nearest whole HP, at least 1 HP and with no upper limit, the left edge keeping its right
// edge where it was, so it moves; each drag is one undo step, "resize module", which Undo and Redo take back and forth,
// width and place; a drag that ends at its starting width records nothing, and so does one with the right button; the
// rack refuses a resize into a neighbour, as it refuses a move, keeping the width the drag last reached. Its handles
// take only the left button, so a right click goes on to the module and opens its menu, and they leave the middle half
// of the panel at every width, which Rack moves the module by; while Rack's module lock is on, the left edge's handle,
// whose drag moves the module, takes no click, and the right edge's still does. Its screws follow its width by the
// shared rule, and a Blank whose module is already wider, as a patch's load gives it, is as wide as its module with its
// screws from the start. A load onto it that widens it into a neighbour, such as a paste, moves it to the nearest place
// it fits, and one with room keeps its place. In the module browser, which has no module, it's 1 HP on Default, and a
// drag does nothing.
void checkBlankResize() {
    using hi::ui::Theme;
    WidgetScene widgetScene;
    rack::app::RackWidget* rackW = APP->scene->rack;
    freshHistory();
    const float hp = rack::app::RACK_GRID_WIDTH;
    auto addBlankWidget = [rackW](float xHp) {
        BlankWidget* w = dynamic_cast<BlankWidget*>(modelBlank->createModuleWidget(addedBlank()));
        w->box.pos = rack::math::Vec(xHp * rack::app::RACK_GRID_WIDTH, 0.f);
        rackW->addModule(w);
        return w;
    };
    auto widthOf = [](BlankWidget* w) { return dynamic_cast<Blank*>(w->module)->width; };
    // The mouse's place in the rack, which Rack keeps as the mouse hovers over it
    auto hoverAt = [rackW](rack::math::Vec pos) {
        rack::widget::EventContext context;
        rack::widget::Widget::HoverEvent e;
        e.context = &context;
        e.pos = pos;
        e.mouseDelta = rack::math::Vec();
        rackW->onHover(e);
    };
    // A drag of one of `w`'s handles with `button`, from its middle, through each of `moves`, in px from the start, as
    // Rack sends it: a start, a move each frame with the mouse at its new place, and an end. Then a frame, which the
    // widget follows its module's width in.
    auto drag = [&hoverAt](BlankWidget* w, bool right, const std::vector<float>& moves, int button) {
        BlankResizeHandle* handle = right ? w->rightHandle : w->leftHandle;
        const rack::math::Vec start = w->box.pos.plus(handle->box.getCenter());
        hoverAt(start);
        rack::widget::Widget::DragStartEvent s;
        s.button = button;
        handle->onDragStart(s);
        for (float dx : moves) {
            hoverAt(start.plus(rack::math::Vec(dx, 0.f)));
            rack::widget::Widget::DragMoveEvent m;
            m.button = button;
            m.mouseDelta = rack::math::Vec();
            handle->onDragMove(m);
        }
        rack::widget::Widget::DragEndEvent e;
        e.button = button;
        handle->onDragEnd(e);
        w->step();
    };
    const int left = GLFW_MOUSE_BUTTON_LEFT;

    BlankWidget* a = addBlankWidget(20.f);
    check(widthOf(a) == 1 && a->box.size.x == hp && a->box.size.y == rack::app::RACK_GRID_HEIGHT, "a new Blank is 1 HP wide");

    // Built from a module already 5 HP wide, as Rack builds a widget for a patch's module once the module has loaded,
    // before any frame
    {
        Blank* wide = addedBlank();
        wide->width = 5;
        BlankWidget* w = dynamic_cast<BlankWidget*>(modelBlank->createModuleWidget(wide));
        check(w->box.size.x == 5.f * hp && w->panel->box.size.x == 5.f * hp && w->rightHandle->box.getRight() == 5.f * hp,
              "a Blank built from a 5 HP module is 5 HP wide before its first frame, not " + std::to_string(w->box.size.x / hp) + " HP");
        const std::vector<hi::ui::layout::Item> places = hi::ui::layout::screwItems(hi::ui::screwPlaces(5));
        bool placed = w->panel->screws.size() == places.size();
        for (size_t i = 0; placed && i < places.size(); ++i)
            placed = w->panel->screws[i]->box.getCenter().minus(rack::mm2px(rack::math::Vec(places[i].x, places[i].y))).norm() < 1e-3f;
        check(placed, "a Blank built from a 5 HP module has a 5 HP panel's screws before its first frame");
        delete w;
    }

    // Its right edge, out to 4 HP and back by Undo and Redo
    checkOneStep(a->module, "resize module", [&]{ drag(a, true, {1.4f * hp, 3.4f * hp}, left); }, "a drag of a Blank's right edge");
    a->step();
    check(widthOf(a) == 4 && a->box.size.x == 4.f * hp && a->box.pos.x == 20.f * hp,
          "a drag of the right edge by 3.4 HP widens a Blank to 4 HP, in place, not " + std::to_string(widthOf(a)) + " HP");

    // Its left edge, out to 7 HP, moving it, and back by Undo and Redo, width and place
    const int done = stepsDone();
    drag(a, false, {-2.6f * hp}, left);
    check(widthOf(a) == 7 && a->box.size.x == 7.f * hp && a->box.pos.x == 17.f * hp,
          "a drag of the left edge by 2.6 HP widens a Blank from 4 HP to 7 HP, its right edge where it was");
    check(stepsDone() == done + 1 && APP->history->getUndoName() == "resize module", "a drag of the left edge is one step, \"resize module\"");
    APP->history->undo();
    a->step();
    check(widthOf(a) == 4 && a->box.size.x == 4.f * hp && a->box.pos.x == 20.f * hp, "Undo puts a Blank back at 4 HP in its place");
    APP->history->redo();
    a->step();
    check(widthOf(a) == 7 && a->box.size.x == 7.f * hp && a->box.pos.x == 17.f * hp, "Redo puts a Blank back at 7 HP in its new place");

    // At least 1 HP, from either edge
    drag(a, true, {-100.f * hp}, left);
    check(widthOf(a) == 1 && a->box.pos.x == 17.f * hp, "a drag of the right edge past the left stops at 1 HP");
    drag(a, true, {6.f * hp}, left);
    drag(a, false, {100.f * hp}, left);
    check(widthOf(a) == 1 && a->box.pos.x == 23.f * hp, "a drag of the left edge past the right stops at 1 HP, its right edge where it was");

    // No upper limit
    drag(a, true, {99.f * hp}, left);
    check(widthOf(a) == 100 && a->box.size.x == 100.f * hp, "a Blank widens to 100 HP, with no upper limit");
    drag(a, true, {-99.f * hp}, left);

    // A drag that ends at its starting width, and one with the right button, record nothing
    int before = stepsDone();
    drag(a, true, {3.f * hp, 0.f}, left);
    check(widthOf(a) == 1 && stepsDone() == before, "a drag that ends at its starting width records nothing");
    drag(a, true, {3.f * hp}, GLFW_MOUSE_BUTTON_RIGHT);
    check(widthOf(a) == 1 && stepsDone() == before, "a drag with the right button resizes nothing and records nothing");

    // A neighbour 2 HP to its left: the left edge reaches it and stops
    BlankWidget* b = addBlankWidget(20.f);
    before = stepsDone();
    drag(a, false, {-1.f * hp, -5.f * hp}, left);
    check(widthOf(a) == 2 && a->box.pos.x == 22.f * hp, "a resize into a neighbour is refused, keeping the width the drag last reached");
    check(stepsDone() == before + 1, "a drag stopped by a neighbour is one step");

    // The handles take the left button and let every other go on to the module
    for (int button : {GLFW_MOUSE_BUTTON_LEFT, GLFW_MOUSE_BUTTON_RIGHT}) {
        rack::widget::EventContext context;
        rack::widget::Widget::ButtonEvent e;
        e.context = &context;
        e.button = button;
        e.action = GLFW_PRESS;
        e.mods = 0;
        e.pos = a->rightHandle->box.size.div(2.f);
        a->rightHandle->onButton(e);
        const bool taken = context.consumed && context.target == a->rightHandle;
        check(button == left ? taken : !taken, button == left ? "a handle takes a left click" : "a handle lets a right click go on to the module");
    }

    // While Rack's module lock is on, a left click on the left edge's handle, whose drag moves the module, goes on to
    // the module, and one on the right edge's, which keeps it in place, still resizes
    const bool lockModules = rack::settings::lockModules;
    for (bool locked : {false, true}) {
        rack::settings::lockModules = locked;
        for (BlankResizeHandle* handle : {a->leftHandle, a->rightHandle}) {
            rack::widget::EventContext context;
            rack::widget::Widget::ButtonEvent e;
            e.context = &context;
            e.button = left;
            e.action = GLFW_PRESS;
            e.mods = 0;
            e.pos = handle->box.size.div(2.f);
            handle->onButton(e);
            const bool taken = context.consumed && context.target == handle;
            const bool leftEdge = handle == a->leftHandle;
            check(taken == (!locked || !leftEdge), std::string("with the module lock ") + (locked ? "on" : "off") + ", the " +
                  (leftEdge ? "left" : "right") + " edge's handle " + (taken ? "takes" : "lets go") + " a left click");
        }
    }
    rack::settings::lockModules = lockModules;

    // A paste onto a Blank, as Rack's own Paste on its menu loads one, that widens it into the Blank on its right moves it
    // to the nearest place it fits, 2 HP right, past its neighbour, and one with room keeps its place
    {
        BlankWidget* pasted = addBlankWidget(40.f);
        BlankWidget* neighbour = addBlankWidget(41.f);
        BlankWidget* roomy = addBlankWidget(60.f);
        auto pasteWidth = [](BlankWidget* w, int width) {
            json_t* moduleJ = w->toJson();
            json_object_set_new(json_object_get(moduleJ, "data"), "width", json_integer(width));
            w->pasteJsonAction(moduleJ);
            json_decref(moduleJ);
            w->step();
        };
        pasteWidth(pasted, 4);
        check(widthOf(pasted) == 4 && pasted->box.size.x == 4.f * hp, "a paste of a 4 HP Blank widens a 1 HP one to 4 HP");
        check(!pasted->box.intersects(neighbour->box) && pasted->box.pos.x == 42.f * hp && neighbour->box.pos.x == 41.f * hp,
              rack::string::f("a Blank widened into its neighbour moves to the nearest place it fits, at 42 HP, not %.0f HP", pasted->box.pos.x / hp));
        pasteWidth(roomy, 3);
        check(widthOf(roomy) == 3 && roomy->box.pos.x == 60.f * hp, "a Blank widened with room keeps its place");
        for (BlankWidget* w : {pasted, neighbour, roomy}) {
            rackW->removeModule(w);
            delete w;
        }
    }

    // The handles and screws at each width
    for (int width : {1, 2, 3, 8, 9, 13, 14, 48, 100}) {
        dynamic_cast<Blank*>(a->module)->width = width;
        a->step();
        const std::string at = " at " + std::to_string(width) + " HP";
        const rack::math::Rect l = a->leftHandle->box, r = a->rightHandle->box;
        check(l.pos.x == 0.f && r.pos.x + r.size.x == a->box.size.x && l.size.y == a->box.size.y && r.size.y == a->box.size.y,
              "a Blank's handles fill its left and right edges" + at);
        check(l.size.x + r.size.x <= a->box.size.x * 0.5f + 1e-3f && l.size.x > 0.f && l.size.x == r.size.x,
              "a Blank's handles leave the middle half of its panel" + at);
        const std::vector<hi::ui::layout::Item> places = hi::ui::layout::screwItems(hi::ui::screwPlaces(width));
        const std::vector<rack::widget::Widget*>& screws = a->panel->screws;
        bool placed = screws.size() == places.size();
        for (size_t i = 0; placed && i < places.size(); ++i)
            placed = screws[i]->box.getCenter().minus(rack::mm2px(rack::math::Vec(places[i].x, places[i].y))).norm() < 1e-3f;
        check(placed, "a Blank's screws sit by the shared rule" + at);
        size_t screwChildren = 0;
        for (rack::widget::Widget* child : a->panel->children) screwChildren += dynamic_cast<rack::componentlibrary::ScrewBlack*>(child) != nullptr;
        for (rack::widget::Widget* child : a->children) screwChildren += dynamic_cast<rack::componentlibrary::ScrewBlack*>(child) != nullptr;
        check(screwChildren == places.size(), "a Blank holds only its screws for the width" + at);
    }

    // In the module browser
    BlankWidget* browser = dynamic_cast<BlankWidget*>(modelBlank->createModuleWidget(nullptr));
    browser->step();
    check(browser->box.size.x == hp && browser->panel->screws.size() == 2 && !browser->panel->module && browser->panel->pick() == Theme(),
          "in the module browser, a Blank is 1 HP on Default, with a 1 HP panel's screws");
    check(!browser->panel->joinedLeft() && !browser->panel->joinedRight(), "in the module browser, a Blank keeps its whole border");
    for (bool right : {false, true}) {
        BlankResizeHandle* handle = right ? browser->rightHandle : browser->leftHandle;
        rack::widget::Widget::DragStartEvent s;
        s.button = left;
        handle->onDragStart(s);
        rack::widget::Widget::DragEndEvent e;
        e.button = left;
        handle->onDragEnd(e);
    }
    browser->step();
    check(browser->box.size.x == hp, "in the module browser, a drag does nothing");
    check(a->panel->module == static_cast<hi::ui::ThemePick*>(dynamic_cast<Blank*>(a->module)), "a Blank's panel shows its module's pick");
    delete browser;

    // Rack's own removal: the widget leaves the rack, and deleting it removes its module from the engine and deletes it
    for (BlankWidget* w : {a, b}) {
        rackW->removeModule(w);
        delete w;
    }
}

// PolyQuanta's panel and the drawing of its sections and labels show its module's own pick, and follow a change of it
// at once, and in the module browser, which has no module, Default (Panel theme in docs/design.md). The browser draws a
// module's preview once into a framebuffer, so a panel there marks it to draw again when the theme it shows changes,
// such as by a change of the plugin's default, and only then.
void checkPanelWidgets() {
    using hi::ui::Theme;
    using namespace hi::ui::layout;
    WidgetScene widgetScene;
    auto drawingOf = [](rack::app::ModuleWidget* w) {
        LayoutDrawing* drawing = nullptr;
        for (rack::widget::Widget* child : w->children)
            if (auto* d = dynamic_cast<LayoutDrawing*>(child)) drawing = d;
        return drawing;
    };

    PolyQuanta* m = dynamic_cast<PolyQuanta*>(modelPolyQuanta->createModule());
    APP->engine->addModule(m);
    rack::app::ModuleWidget* w = modelPolyQuanta->createModuleWidget(m);
    ThemedPanel* panel = dynamic_cast<ThemedPanel*>(w->getPanel());
    LayoutDrawing* drawing = drawingOf(w);
    const hi::ui::ThemePick* pick = m;
    check(panel && panel->module == pick, "PolyQuanta's panel shows its module's pick");
    check(drawing && drawing->module == pick, "PolyQuanta's sections and labels are drawn in its module's pick");
    m->panelTheme = hi::ui::Theme("indigo", ThemeMode::Dark);
    check(panel && drawing && panel->pick() == m->panelTheme && drawing->pick() == m->panelTheme, "PolyQuanta's panel and drawing follow a new pick at once");

    // Its screws sit over the rail's holes, centred on a half HP and 7.5 px from the panel's top or bottom edge, the rows
    // Rack's own panels place theirs on (Panel screws)
    int ownScrews = 0;
    for (rack::widget::Widget* child : w->children) ownScrews += dynamic_cast<rack::componentlibrary::ScrewBlack*>(child) != nullptr;
    check(ownScrews == 0, "PolyQuanta's screws are its panel's, which places them");
    int screws = 0;
    for (rack::widget::Widget* child : panel->children) {
        if (!dynamic_cast<rack::componentlibrary::ScrewBlack*>(child)) continue;
        ++screws;
        const rack::math::Vec at = child->box.getCenter();
        const float hpPlace = (at.x - 7.5f) / rack::app::RACK_GRID_WIDTH;
        const bool onRow = std::fabs(at.y - 7.5f) < 1e-3f || std::fabs(at.y - (rack::app::RACK_GRID_HEIGHT - 7.5f)) < 1e-3f;
        check(onRow && std::fabs(hpPlace - std::round(hpPlace)) < 1e-3f,
              rack::string::f("PolyQuanta's screw at %.3f, %.3f px sits over a hole of the rail", at.x, at.y));
    }
    check(screws == 4, "PolyQuanta has four screws, not " + std::to_string(screws));
    delete w;

    // In the module browser, inside the framebuffer Rack's browser draws its preview into
    rack::widget::FramebufferWidget* preview = new rack::widget::FramebufferWidget;
    rack::app::ModuleWidget* browser = modelPolyQuanta->createModuleWidget(nullptr);
    preview->addChild(browser);
    panel = dynamic_cast<ThemedPanel*>(browser->getPanel());
    drawing = drawingOf(browser);
    check(panel && drawing && !panel->module && !drawing->module && panel->pick() == Theme() && drawing->pick() == Theme(),
          "in the module browser, PolyQuanta shows Default");
    browser->step();
    check(panel && !panel->joinedLeft() && !panel->joinedRight() && panel->screws.size() == 4,
          "in the module browser, PolyQuanta keeps its whole border and its four screws");
    const Theme pluginDefault = hi::ui::defaultTheme();
    hi::ui::setDefaultTheme(hi::ui::Theme("orange", ThemeMode::Light));
    browser->step();
    preview->dirty = false;
    browser->step();
    check(!preview->dirty, "a preview isn't drawn again while its theme stays");
    hi::ui::setDefaultTheme(hi::ui::Theme("blue", ThemeMode::Default));
    browser->step();
    check(preview->dirty, "a preview is drawn again once a new default color changes its theme");
    preview->dirty = false;
    hi::ui::setDefaultTheme(hi::ui::Theme("", ThemeMode::Dark));
    browser->step();
    check(preview->dirty, "a preview is drawn again once a new default mode changes its theme");
    preview->dirty = false;
    themeBuilder.panel = builderPick(hi::ui::PanelColor::Red);
    browser->step();
    check(preview->dirty, "a preview is drawn again once the theme builder's picks change");
    preview->dirty = false;
    themeBuilder.screwCorners[0] = builderPick(hi::ui::PanelColor::White);
    browser->step();
    check(preview->dirty, "a preview is drawn again once one theme builder pick changes");
    themeBuilder = ThemeBuilder();
    hi::ui::setDefaultTheme(pluginDefault);
    delete preview;
}

// A pick's item, such as a color setting's or "Output units ▸": in the menu `build` builds, the item `itemOf` finds,
// then within its submenu the items named `nested` in turn, such as "Channels" in "Display color ▸". Its rows' steps are
// named `title` and the row's text.
struct PickMenu {
    std::function<rack::ui::Menu*()> build;
    std::function<hi::ui::menu::StayOpenItem*(rack::ui::Menu*)> itemOf;
    std::vector<std::string> nested;
    std::string title;
};

// A PickMenu's item, opened through its menus, which it keeps until it goes, as an open menu keeps the ones it was
// opened from; its item is nullptr if any is missing.
struct OpenedPickMenu {
    std::vector<rack::ui::Menu*> menus;
    hi::ui::menu::StayOpenItem* item = nullptr;
    explicit OpenedPickMenu(const PickMenu& at) {
        menus.push_back(at.build());
        item = at.itemOf(menus.back());
        for (const std::string& name : at.nested) {
            if (!item) break;
            menus.push_back(item->createChildMenu());
            item = itemNamed(menus.back(), name);
        }
    }
    ~OpenedPickMenu() { for (auto menu = menus.rbegin(); menu != menus.rend(); ++menu) delete *menu; }
    OpenedPickMenu(const OpenedPickMenu&) = delete;
    OpenedPickMenu& operator=(const OpenedPickMenu&) = delete;
};

// Picks the row `row` of `at`'s item, as a click on it does, and whether it has one.
bool pickRow(const PickMenu& at, const std::string& row) {
    OpenedPickMenu opened(at);
    rack::ui::Menu* sub = opened.item ? opened.item->createChildMenu() : nullptr;
    hi::ui::menu::StayOpenItem* r = sub ? itemNamed(sub, row) : nullptr;
    if (r) click(r);
    delete sub;
    return r != nullptr;
}

// A pick's item for `name`, `at`, picking module `m`'s setting `pick`, named by `nameOf`, such as a color setting's (Lit
// displays in docs/design.md) or the readouts' units (Output units): a new module's is `fresh`, which the item shows as
// its value. It lists exactly `rows`, in that order, a separator as "—", and each row that isn't a submenu is a pick,
// the one picked alone ticked, each one step named after its row, which Undo and Redo take back and forth. Its last pick
// is `fresh`, so the setting ends as it started.
template <class Pick>
void checkPicks(rack::engine::Module* m, Pick* pick, Pick fresh, const char* (*nameOf)(Pick), const std::vector<std::string>& rows,
                const PickMenu& at, const std::string& name) {
    const std::string freshName = nameOf(fresh);
    check(*pick == fresh, name + " is " + freshName + " in a new module");
    OpenedPickMenu opened(at);
    hi::ui::menu::StayOpenItem* item = opened.item;
    rack::ui::Menu* sub = item ? item->createChildMenu() : nullptr;
    check(sub != nullptr, "the menu of " + name + " has " + at.title + " ▸");
    if (sub) {
        check(item->getRightText() == freshName, at.title + " shows " + freshName + " at first, not " + item->getRightText());
        std::string listed;
        for (const std::string& row : rows) listed += (listed.empty() ? "" : ", ") + row;
        check(layoutOf(sub) == rows, at.title + " lists " + listed + " alone, in that order");
        std::vector<std::string> picks;
        for (const std::string& row : rows) {
            hi::ui::menu::StayOpenItem* r = row == "—" ? nullptr : itemNamed(sub, row);
            if (r && !r->buildSubmenu && row != freshName) picks.push_back(row);
        }
        picks.push_back(freshName);
        for (const std::string& row : picks) {
            hi::ui::menu::StayOpenItem* r = itemNamed(sub, row);
            check(r != nullptr, at.title + " has " + row);
            if (!r) continue;
            checkOneStep(m, at.title + " " + row, [r]{ click(r); }, "picking " + std::string(row) + " for " + name);
            int ticked = 0;
            for (hi::ui::menu::StayOpenItem* each : itemsOf(sub)) ticked += !each->buildSubmenu && each->isChecked() ? 1 : 0;
            check(nameOf(*pick) == row && r->isChecked() && ticked == 1 && item->getRightText() == row,
                  "picking " + row + " for " + name + " sets it, ticks it alone and shows it as " + at.title + "'s value");
        }
        delete sub;
    }
}

// Global display colors of `display`, "Channels ▸" `channels` and "CV ▸" `cv`.
hi::ui::GlobalColors globalColors(hi::ui::ColorPick display, hi::ui::ColorPick channels, hi::ui::ColorPick cv) {
    hi::ui::GlobalColors g;
    g.display = display;
    g.channels = channels;
    g.cv = cv;
    return g;
}

// Whether display colors `a` and `b` hold the same global colors and the same picks for every channel.
bool sameColors(const hi::ui::DisplayColors& a, const hi::ui::DisplayColors& b) {
    bool same = a.global.display == b.global.display && a.global.channels == b.global.channels && a.global.cv == b.global.cv;
    for (int c = 0; c < hi::dsp::kChannelCount; ++c) same = same && a.colors[c] == b.colors[c] && a.cvColors[c] == b.cvColors[c];
    return same;
}

// Each channel's color and CV color, from "Color ▸" and "CV color ▸" in its display's menu, and the global display
// colors, from "Display color ▸" in the module menu's Panel section, with its "Channels ▸" and "CV ▸" (Lit displays in
// docs/design.md), as checkPicks drives them, each with its rules above a separator and then the eight colors,
// White, Red, Orange, Yellow, Green, Blue, Indigo and Violet, in the developer's order, the display color's above a
// separator and its two submenus. A pick of one leaves every other. Each channel's display, its background, name and
// readout, is lit in its color, and its knob rings in its color and CV color, and the global strip's display, its
// background, its four boxes and its lit dividers, in the display color, as the module's colors resolve, following a pick at once. In a new module every one is lit in the display color, Match
// theme, its theme's color, in Light and Dark alike, following a pick of it at once, or on Default the plugin
// default's, following a new default; and in the module browser, which has no module, the plugin default's.
void checkColors() {
    using namespace hi::ui::layout;
    using hi::ui::ColorPick;
    using hi::ui::LitColor;
    typedef PolyQuanta P;
    freshHistory();
    PolyQuanta* m = addedModule();
    const std::vector<std::string> eight = {"White", "Red", "Orange", "Yellow", "Green", "Blue", "Indigo", "Violet"};
    auto withEight = [&eight](std::vector<std::string> rows) {
        rows.push_back("—");
        rows.insert(rows.end(), eight.begin(), eight.end());
        return rows;
    };
    const PickMenu colorAt{[m]{ return displayMenu(m, 3); }, [](rack::ui::Menu* menu) { return itemNamed(menu, "Color"); }, {}, "Color"};
    const PickMenu cvAt{[m]{ return displayMenu(m, 3); }, [](rack::ui::Menu* menu) { return itemNamed(menu, "CV color"); }, {}, "CV color"};
    auto displayItem = [](rack::ui::Menu* menu) { return itemInSection(menu, "Panel", "Display color"); };
    const PickMenu displayAt{[m]{ return polyQuantaMenu(m); }, displayItem, {}, "Display color"};
    const PickMenu channelsAt{[m]{ return polyQuantaMenu(m); }, displayItem, {"Channels"}, "Display color Channels"};
    const PickMenu globalCvAt{[m]{ return polyQuantaMenu(m); }, displayItem, {"CV"}, "Display color CV"};
    checkPicks(m, &m->displayColors.colors[3], ColorPick::MatchGlobal, hi::ui::colorPickName, withEight({"Match global"}), colorAt,
               "channel 4's color");
    checkPicks(m, &m->displayColors.cvColors[3], ColorPick::MatchGlobal, hi::ui::colorPickName, withEight({"Match global", "Match channel"}),
               cvAt, "channel 4's CV color");
    std::vector<std::string> displayRows = withEight({"Match theme"});
    displayRows.insert(displayRows.end(), {"—", "Channels", "CV"});
    checkPicks(m, &m->displayColors.global.display, ColorPick::MatchTheme, hi::ui::colorPickName, displayRows, displayAt, "the display color");
    checkPicks(m, &m->displayColors.global.channels, ColorPick::MatchGlobal, hi::ui::colorPickName, withEight({"Match global", "Rainbow"}),
               channelsAt, "the display's Channels");
    checkPicks(m, &m->displayColors.global.cv, ColorPick::MatchChannel, hi::ui::colorPickName, withEight({"Match channel", "Reverse"}),
               globalCvAt, "the display's CV");

    // A pick of each in turn leaves every other: what the module's colors should then be, from a new module's
    hi::ui::DisplayColors expected(P::kChannels);
    const struct { const PickMenu* at; const char* row; std::function<void()> sets; const char* what; } picks[] = {
        {&colorAt, "Green", [&]{ expected.colors[3] = hi::ui::pickOf(LitColor::Green); }, "Green for channel 4's color"},
        {&cvAt, "Match channel", [&]{ expected.cvColors[3] = ColorPick::MatchChannel; }, "Match channel for channel 4's CV color"},
        {&displayAt, "Indigo", [&]{ expected.global.display = hi::ui::pickOf(LitColor::Indigo); }, "Indigo for the display color"},
        {&channelsAt, "Violet", [&]{ expected.global.channels = hi::ui::pickOf(LitColor::Violet); }, "Violet for the display's Channels"},
        {&globalCvAt, "Reverse", [&]{ expected.global.cv = ColorPick::Reverse; }, "Reverse for the display's CV"},
    };
    for (const auto& p : picks) {
        const bool picked = pickRow(*p.at, p.row);
        p.sets();
        check(picked && sameColors(m->displayColors, expected), std::string(p.what) + " sets it and leaves every other color setting as it was");
    }

    // A new module's, every channel in the display color, Match theme's, then two passes whose colors tell every channel, each
    // channel's two colors and the strip apart: each channel's pair of its own (distinctColors), with the display color
    // Red; then channels 1-4 back on Match global under Channels Rainbow, so in their Rainbow colors, with their CVs on
    // Match global under Reverse, so in channels 8-5's own colors, and the display color White
    m->displayColors.takePicks(hi::ui::DisplayColors(P::kChannels));
    WidgetScene widgetScene;
    const Table t = polyQuantaLayout();
    int tableRings = 0, tableBoxes = 0, tableDisplays = 0, tableDividers = 0;
    for (const Item& it : t) {
        tableRings += it.kind == Kind::Ring ? 1 : 0;
        tableBoxes += it.kind == Kind::MenuBox ? 1 : 0;
        tableDisplays += it.kind == Kind::Display ? 1 : 0;
        tableDividers += it.kind == Kind::LitDivider ? 1 : 0;
    }
    // Each kind of lit part of `w`, how many there are, and whether each is lit in `colorOf` its channel's color, a ring
    // also in `cvColorOf` its channel's CV color, or the display color, `strip`, for the strip's display and its boxes,
    // naming the first that isn't
    auto checkLit = [&](rack::app::ModuleWidget* w, const std::function<LitColor(int)>& colorOf, const std::function<LitColor(int)>& cvColorOf,
                        LitColor strip, const std::string& where) {
        int readouts = 0, names = 0, rings = 0, boxes = 0, displays = 0, dividers = 0;
        std::string readout, name, ring, box, display, divider;
        auto see = [](std::string& wrong, bool ok, const std::string& what) { if (!ok && wrong.empty()) wrong = ": " + what + " isn't"; };
        for (rack::widget::Widget* child : w->children) {
            if (auto* d = dynamic_cast<PolyQuantaWidget::Readout*>(child)) {
                ++readouts;
                see(readout, d->litColor() == colorOf(d->ch), "channel " + std::to_string(d->ch + 1) + "'s");
            } else if (auto* n = dynamic_cast<PolyQuantaWidget::NameField*>(child)) {
                ++names;
                see(name, n->litColor() == colorOf(n->channel), "channel " + std::to_string(n->channel + 1) + "'s");
            } else if (auto* r = dynamic_cast<KnobRing*>(child)) {
                ++rings;
                // Its channel, from the knob of the table's ring where it sits
                int c = -1;
                for (const Item& it : t)
                    if (it.kind == Kind::Ring && r->box.pos.equals(rack::mm2px(rack::math::Vec(it.left(), it.top())))) c = P::blockChannel(it.id);
                if (c < 0) { see(ring, false, "one away from every ring of the table"); continue; }
                see(ring, r->litColor() == colorOf(c) && r->cvLitColor() == cvColorOf(c), "one of channel " + std::to_string(c + 1) + "'s");
            } else if (auto* b = dynamic_cast<MenuBox*>(child)) {
                ++boxes;
                see(box, b->litColor() == strip, "one");
            } else if (auto* l = dynamic_cast<LitDivider*>(child)) {
                ++dividers;
                see(divider, l->color && l->color(0) == strip, "one");
            } else if (auto* d = dynamic_cast<DisplayBackground*>(child)) {
                ++displays;
                // Its channel, from the table's display where it sits, or -1 for the global strip's
                const Item* at = nullptr;
                for (const Item& it : t)
                    if (it.kind == Kind::Display && d->box.pos.equals(rack::mm2px(rack::math::Vec(it.left(), it.top())))) at = &it;
                if (!at) { see(display, false, "one away from every display of the table"); continue; }
                see(display, d->color && d->color(0) == (at->id < 0 ? strip : colorOf(at->id)),
                    at->id < 0 ? std::string("the global strip's") : "channel " + std::to_string(at->id + 1) + "'s");
            }
        }
        check(displays == tableDisplays && display.empty(), where + ", every display's background is lit in its channel's color, the "
                                                                    "global strip's in the display color" + display);
        check(readouts == P::kChannels && readout.empty(), where + ", every readout is lit in its channel's color" + readout);
        check(names == P::kChannels && name.empty(), where + ", every name is lit in its channel's color" + name);
        check(rings == tableRings && ring.empty(), where + ", every knob's ring is lit in its channel's color and CV color" + ring);
        check(boxes == tableBoxes && box.empty(), where + ", every box of the global strip is lit in the display color" + box);
        check(dividers == tableDividers && tableDividers > 0 && divider.empty(),
              where + ", every lit divider of the global strip is lit in the display color" + divider);
    };
    // Every display in color `c`
    auto all = [](LitColor c) { return std::function<LitColor(int)>([c](int) { return c; }); };
    const hi::ui::Theme pluginDefault = hi::ui::defaultTheme();
    hi::ui::setDefaultTheme(hi::ui::Theme("orange", ThemeMode::Auto));
    rack::app::ModuleWidget* w = modelPolyQuanta->createModuleWidget(m);
    checkLit(w, all(LitColor::Orange), all(LitColor::Orange), LitColor::Orange, "in a new module, on the plugin's default Orange");
    m->panelTheme = hi::ui::Theme("blue", ThemeMode::Dark);
    checkLit(w, all(LitColor::Blue), all(LitColor::Blue), LitColor::Blue, "in a new module once its theme is Blue Dark");
    m->panelTheme = hi::ui::Theme("violet", ThemeMode::Light);
    checkLit(w, all(LitColor::Violet), all(LitColor::Violet), LitColor::Violet, "in a new module once its theme is Violet Light");
    m->panelTheme = hi::ui::Theme("", ThemeMode::Dark);
    hi::ui::setDefaultTheme(hi::ui::Theme("green", ThemeMode::Default));
    checkLit(w, all(LitColor::Green), all(LitColor::Green), LitColor::Green,
             "in a new module on the default color once the plugin's default is Green");
    m->panelTheme = hi::ui::Theme();
    hi::ui::setDefaultTheme(hi::ui::Theme("orange", ThemeMode::Auto));
    distinctColors(m);
    m->displayColors.global.display = hi::ui::pickOf(LitColor::Red);
    auto ownColor = [](int c) { return hi::ui::kLitColors[c]; };
    auto ownCv = [](int c) { return hi::ui::kLitColors[(c + 3) % 8]; };
    checkLit(w, ownColor, ownCv, LitColor::Red, "with each channel's two colors a pair of its own");
    for (int c = 0; c < 4; ++c) m->displayColors.colors[c] = m->displayColors.cvColors[c] = ColorPick::MatchGlobal;
    m->displayColors.global.channels = ColorPick::Rainbow;
    m->displayColors.global.cv = ColorPick::Reverse;
    m->displayColors.global.display = hi::ui::pickOf(LitColor::White);
    checkLit(w, ownColor, [&](int c) { return c < 4 ? ownColor(7 - c) : ownCv(c); }, LitColor::White,
             "once channels 1-4's colors and CV colors are Match global, with the display's Channels Rainbow and CV Reverse");
    delete w;   // and its module, which Rack's ModuleWidget removes from the engine and deletes
    rack::app::ModuleWidget* browser = modelPolyQuanta->createModuleWidget(nullptr);
    checkLit(browser, all(LitColor::Orange), all(LitColor::Orange), LitColor::Orange, "in the module browser, on the plugin's default Orange");
    hi::ui::setDefaultTheme(hi::ui::Theme("indigo", ThemeMode::Dark));
    checkLit(browser, all(LitColor::Indigo), all(LitColor::Indigo), LitColor::Indigo, "in the module browser once the plugin's default is Indigo");
    delete browser;
    hi::ui::setDefaultTheme(pluginDefault);
}

// Each channel's readout shows its output in the units "Output units ▸" picks, in the module menu's Panel section
// (Output units in docs/design.md): the item lists "Hertz (Hz)" and the three cents counts, Hertz in a new module, each
// pick one step, as checkPicks drives it. Each readout shows its channel's output as hi::ui::readoutText gives it in the
// units picked on the module's reference pitch, following a pick at once, Hertz by Rack's pitch standard from the Rack
// SDK's own C4, the output limit's 10 V included, and nothing for each channel not playing, as every readout does in
// the module browser, which has no module. A reference pick moves the cents counts onto its own 12-EDO at once. The
// widest text any unit shows over the output's ±10 V, on any reference, fits as kReadoutWidest does, which the
// readout's part of its display holds.
void checkReadouts() {
    using namespace hi::ui::layout;
    using hi::ui::OutputUnits;
    typedef PolyQuanta P;
    check((float)hi::ui::kFreqC4 == rack::dsp::FREQ_C4, "the core's C4 is the Rack SDK's dsp::FREQ_C4");
    check((float)hi::dsp::kRackA4Hz == rack::dsp::FREQ_A4, "the core's A4, from which every reference pitch is measured, is the Rack SDK's dsp::FREQ_A4");
    freshHistory();
    WidgetScene widgetScene;
    PolyQuanta* m = addedModule();
    const PickMenu unitsAt{[m]{ return polyQuantaMenu(m); }, [](rack::ui::Menu* menu) { return itemInSection(menu, "Panel", "Output units"); },
                           {}, "Output units"};
    checkPicks(m, &m->outputUnits, OutputUnits::Hertz, hi::ui::outputUnitsName,
               {"Hertz (Hz)", "Cents from C4 (¢)", "Cents from A4 (¢)", "Cents from reference (¢)"}, unitsAt, "the readouts' units");

    // Channels 1-4 play C4, C5 and C3, and 6 V raised 5 octaves, which the output limit holds at 10 V, unglided, and
    // channels 5-8 nothing
    const float played[] = {0.f, 1.f, -1.f, 6.f};
    const float outputs[] = {0.f, 1.f, -1.f, 10.f};
    const int playing = 4;
    m->inputs[P::POLY_INPUT].channels = playing;
    m->outputs[P::POLY_OUTPUT].channels = 1;
    for (int c = 0; c < playing; ++c) {
        m->params[(size_t)P::blockParam(c, K::RiseTime)].setValue(0.f);
        m->params[(size_t)P::blockParam(c, K::FallTime)].setValue(0.f);
        m->inputs[P::POLY_INPUT].setVoltage(played[c], c);
    }
    m->params[(size_t)P::blockParam(3, K::Octave)].setValue(5.f);
    rack::engine::Module::ProcessArgs args;
    args.sampleRate = 48000.f; args.sampleTime = 1.f / 48000.f; args.frame = 0;
    for (int i = 0; i < 8; ++i, ++args.frame) m->process(args);
    bool asPlayed = m->engine.processedChannels() == playing;
    for (int c = 0; c < playing; ++c) asPlayed = asPlayed && m->engine.lastOut(c) == outputs[c];
    check(asPlayed, "channels 1-4 output C4, C5, C3 and the output limit, 10 V, and no other channel plays");

    // Every readout of `w` shows its channel's output in `units`, or nothing for a channel not playing, or nothing at all
    // when `silent`, naming the first that doesn't
    auto checkTexts = [&](rack::app::ModuleWidget* w, OutputUnits units, bool silent, const std::string& where) {
        int readouts = 0;
        std::string wrong;
        for (rack::widget::Widget* child : w->children) {
            auto* d = dynamic_cast<PolyQuantaWidget::Readout*>(child);
            if (!d) continue;
            ++readouts;
            const std::string want = !silent && d->ch < playing ? hi::ui::readoutText(outputs[d->ch], units, hi::dsp::ReferencePitch()) : std::string();
            if (wrong.empty() && d->text() != want)
                wrong = rack::string::f(": channel %d's shows \"%s\", not \"%s\"", d->ch + 1, d->text().c_str(), want.c_str());
        }
        check(readouts == P::kChannels && wrong.empty(), where + wrong);
    };
    rack::app::ModuleWidget* w = modelPolyQuanta->createModuleWidget(m);
    checkTexts(w, OutputUnits::Hertz, false, "in a new module, each playing channel's readout shows its output in Hertz, and each other nothing");
    for (OutputUnits units : {OutputUnits::CentsFromC4, OutputUnits::CentsFromA4, OutputUnits::CentsFromReference}) {
        pickRow(unitsAt, hi::ui::outputUnitsName(units));
        checkTexts(w, units, false, std::string("once ") + hi::ui::outputUnitsName(units) + " is picked, each playing channel's readout shows its output in it at once");
    }
    pickRow(unitsAt, "Hertz (Hz)");
    checkTexts(w, OutputUnits::Hertz, false, "once Hertz is picked again, each playing channel's readout shows its output in Hertz at once");
    // At A4 = 415 Hz, channel 1's input, 0 V, Rack's C4, plays 415's own C4, 101.27 cents below it, which reads 0 cents
    // from 415's C4 and 900 below its A4, the reference
    {
        hi::dsp::ReferencePitch baroque;
        baroque.hz = 415.0;
        m->tuning.setReference(baroque);
        for (int i = 0; i < 8; ++i, ++args.frame) m->process(args);
        auto readoutOf = [w](int ch) {
            for (rack::widget::Widget* child : w->children)
                if (auto* d = dynamic_cast<PolyQuantaWidget::Readout*>(child)) if (d->ch == ch) return d->text();
            return std::string();
        };
        pickRow(unitsAt, "Cents from C4 (¢)");
        const std::string fromC4 = readoutOf(0);
        pickRow(unitsAt, "Cents from A4 (¢)");
        const std::string fromA4 = readoutOf(0);
        pickRow(unitsAt, "Cents from reference (¢)");
        const std::string fromReference = readoutOf(0);
        check(fromC4 == "+0.00¢" && fromA4 == "-900.00¢" && fromReference == "-900.00¢",
              "at A4 = 415 Hz, channel 1's C4 reads +0.00¢ from C4 and -900.00¢ from A4 and the reference, not " + fromC4 + ", " + fromA4 + " and " + fromReference);
        pickRow(unitsAt, "Hertz (Hz)");
        m->tuning.setReference(hi::dsp::ReferencePitch());
    }
    delete w;   // and its module, which Rack's ModuleWidget removes from the engine and deletes
    rack::app::ModuleWidget* browser = modelPolyQuanta->createModuleWidget(nullptr);
    checkTexts(browser, OutputUnits::Hertz, true, "in the module browser, every readout shows nothing");
    delete browser;

    // The widest text either unit shows, a hundredth of a volt apart from -10 V to 10 V, against kReadoutWidest, which
    // the readout's part of its display is checked to hold
    const Table t = polyQuantaLayout();
    const Item* readout = nullptr;
    for (const Item& it : t) if (it.kind == Kind::Readout && !readout) readout = &it;
    check(readout != nullptr, "the panel's table has a readout");
    if (!readout) return;
    float widest = 0.f;
    std::string widestText;
    for (const hi::music::ReferenceStandard& standard : hi::music::referenceStandards())
        for (int hundredths = -1000; hundredths <= 1000; ++hundredths) {
            for (OutputUnits units : hi::ui::kOutputUnitsPicks) {
                const std::string text = hi::ui::readoutText(hundredths / 100.0, units, standard.pitch);
                const float width = textWidthMM(text, readout->textPx);
                if (width > widest) { widest = width; widestText = text; }
            }
        }
    check(widest <= textWidthMM(readout->text, readout->textPx) + 1e-4f,
          "the widest readout from -10 V to 10 V in any unit on any reference, \"" + widestText + "\", fits the readout's part, as \"" + readout->text + "\" does");
}

// Every module with controls keeps a margin of its panel's background 1 HP wide down each side (Side margins in
// docs/design.md): PolyQuanta's panel is 50 HP, every item of its table but the screws, its sections' frames included,
// and every widget it places, its controls, rings, displays, boxes and arrows, sits at least 1 HP in from its side
// edges, and so does every control of the module template's, in a module and in the module browser.
void checkSideMargins() {
    using namespace hi::ui::layout;
    WidgetScene widgetScene;
    const float hp = rack::app::RACK_GRID_WIDTH;
    const Table t = polyQuantaLayout();
    const float widthMM = (float)pqlayout::kWidthHp * kHpMM;
    check(pqlayout::kWidthHp == 50, "PolyQuanta's panel is 50 HP, not " + std::to_string(pqlayout::kWidthHp));
    std::string outside;
    for (const Item& it : t) {
        if (it.kind == Kind::Screw || !outside.empty()) continue;
        if (it.left() < kSideMarginMM - 1e-3f || it.right() > widthMM - kSideMarginMM + 1e-3f)
            outside = rack::string::f(": an item of kind %d spans %.2f to %.2f mm", (int)it.kind, it.left(), it.right());
    }
    check(outside.empty(), "every item of PolyQuanta's table but the screws sits at least 1 HP in from its side edges" + outside);
    // Each widget of `w` but its panel and the drawing of its sections, which fill it, at least 1 HP in from its sides,
    // and how many there are
    auto checkWidgets = [hp](rack::app::ModuleWidget* w, const std::string& name, float widthHp) {
        check(std::fabs(w->box.size.x - widthHp * hp) < 1e-3f, name + rack::string::f(" is %g HP wide, not %g", widthHp, w->box.size.x / hp));
        int placed = 0;
        std::string wrong;
        for (rack::widget::Widget* child : w->children) {
            if (child == w->getPanel() || dynamic_cast<LayoutDrawing*>(child)) continue;
            ++placed;
            const float left = child->box.pos.x, right = child->box.pos.x + child->box.size.x;
            if (wrong.empty() && (left < hp - 1e-3f || right > (widthHp - 1.f) * hp + 1e-3f))
                wrong = rack::string::f(": a widget spans %.2f to %.2f HP", left / hp, right / hp);
        }
        check(placed > 0 && wrong.empty(), "every control of " + name + " sits at least 1 HP in from its side edges" + wrong);
    };
    // Each widget deleted with its module, which Rack's ModuleWidget removes from the engine and deletes
    rack::app::ModuleWidget* w = modelPolyQuanta->createModuleWidget(addedModule());
    checkWidgets(w, "PolyQuanta", (float)pqlayout::kWidthHp);
    delete w;
    rack::app::ModuleWidget* browser = modelPolyQuanta->createModuleWidget(nullptr);
    checkWidgets(browser, "PolyQuanta in the module browser", (float)pqlayout::kWidthHp);
    delete browser;
    rack::engine::Module* templateModule = modelTemplateModule->createModule();
    APP->engine->addModule(templateModule);
    rack::app::ModuleWidget* templateWidget = modelTemplateModule->createModuleWidget(templateModule);
    checkWidgets(templateWidget, "the module template", (float)TemplateModuleWidget::kWidthHp);
    delete templateWidget;
    rack::app::ModuleWidget* templateBrowser = modelTemplateModule->createModuleWidget(nullptr);
    checkWidgets(templateBrowser, "the module template in the module browser", (float)TemplateModuleWidget::kWidthHp);
    delete templateBrowser;
}

// A module of another brand: Rack's plain Module, with a plain 4 HP panel of its own, as any module whose panel isn't a
// FUNmodules ThemedPanel
struct OtherBrandWidget : rack::app::ModuleWidget {
    explicit OtherBrandWidget(rack::engine::Module* module) {
        setModule(module);
        rack::widget::Widget* panel = new rack::widget::Widget;
        panel->box.size = rack::math::Vec(4.f * rack::app::RACK_GRID_WIDTH, rack::app::RACK_GRID_HEIGHT);
        setPanel(panel);
    }
};
rack::plugin::Model* modelOtherBrand = rack::createModel<rack::engine::Module, OtherBrandWidget>("OtherBrand");

// FUNmodules modules side by side in a row, each touching the next, join into sets, each read as one panel (Joined
// panels in docs/design.md): each panel leaves out its border on a side where its set goes on, and the set places its
// screws by the shared rule as one panel of its whole width, each panel showing those on its own HPs. Rack's own links
// between neighbours decide who touches, so the sets are built in Rack's rack, and their screws follow each addition,
// resize, move and removal by the next frame: the developer's two cases, a 2 HP Blank each side of PolyQuanta, whose
// screws are in the left one's right corners and the right one's left corners, and a 1 HP Blank each side, whose screws
// are in PolyQuanta's corners. A module of another brand beside PolyQuanta leaves it its border, two Blanks side by side
// don't join, nor do two PolyQuantas, and a Blank between two PolyQuantas joins the left one. The core tests check the
// rest of the set rule, expanders included.
void checkJoinedPanels() {
    using hi::ui::ScrewPlace;
    using hi::ui::layout::ThemedPanel;
    WidgetScene widgetScene;
    rack::app::RackWidget* rackW = APP->scene->rack;
    const float hp = rack::app::RACK_GRID_WIDTH;
    auto placed = [rackW, hp](rack::app::ModuleWidget* w, float xHp) {
        w->box.pos = rack::math::Vec(xHp * hp, 0.f);
        rackW->addModule(w);
        return w;
    };
    auto blankAt = [&placed](float xHp, int width) {
        Blank* b = addedBlank();
        b->width = width;
        return dynamic_cast<BlankWidget*>(placed(modelBlank->createModuleWidget(b), xHp));
    };
    // A width set in the module, as an undo, a paste or a preset's load sets it, which the Blank's widget follows in its
    // own frame
    auto setWidth = [](BlankWidget* w, int width) { dynamic_cast<Blank*>(w->module)->width = width; };
    // A frame of the rack, twice, since a panel stepped before the one whose links or width changed follows it a frame
    // later, as PolyQuanta, added first, follows a Blank's width
    auto frames = [rackW]() {
        rackW->step();
        rackW->step();
    };
    auto panelOf = [](rack::app::ModuleWidget* w) { return dynamic_cast<ThemedPanel*>(w->getPanel()); };
    // Its border's joined sides and its screws, by their centres in HP from its left edge, in its order
    auto shows = [&panelOf, hp](rack::app::ModuleWidget* w, bool left, bool right, const std::vector<ScrewPlace>& want, const std::string& what) {
        ThemedPanel* panel = panelOf(w);
        check(panel->joinedLeft() == left && panel->joinedRight() == right,
              what + (left ? " leaves out" : " keeps") + " its left border and" + (right ? " leaves out" : " keeps") + " its right");
        bool same = panel->screws.size() == want.size();
        for (size_t i = 0; same && i < want.size(); ++i) {
            const rack::math::Vec at = panel->screws[i]->box.getCenter();
            same = std::fabs(at.x - want[i].xHp * hp) < 1e-3f && (at.y < rack::app::RACK_GRID_HEIGHT * 0.5f) == want[i].top;
        }
        check(same, what + " shows its screws of the joined panel, " +
              (panel->screws.size() == want.size() ? std::string("each in its place") : std::to_string(want.size()) + ", not " + std::to_string(panel->screws.size())));
    };
    // PolyQuanta's width in HP, from which every place below follows
    const float W = (float)pqlayout::kWidthHp;
    const std::vector<ScrewPlace> none, ownFour = {{1.5f, true}, {W - 1.5f, true}, {1.5f, false}, {W - 1.5f, false}};

    PolyQuanta* pq = dynamic_cast<PolyQuanta*>(modelPolyQuanta->createModule());
    APP->engine->addModule(pq);
    rack::app::ModuleWidget* pqW = placed(modelPolyQuanta->createModuleWidget(pq), 20.f);
    frames();
    shows(pqW, false, false, ownFour, "PolyQuanta alone");

    // Added: a 2 HP Blank each side
    BlankWidget* left = blankAt(18.f, 2);
    BlankWidget* right = blankAt(20.f + W, 2);
    frames();
    shows(left, false, true, {{1.5f, true}, {1.5f, false}}, "the 2 HP Blank left of PolyQuanta");
    shows(pqW, true, true, none, "PolyQuanta between 2 HP Blanks");
    shows(right, true, false, {{0.5f, true}, {0.5f, false}}, "the 2 HP Blank right of PolyQuanta");

    // Resized at the far end: the right Blank to 1 HP, whose set's right screws then fall on PolyQuanta
    setWidth(right, 1);
    frames();
    shows(left, false, true, {{1.5f, true}, {1.5f, false}}, "the 2 HP Blank left of PolyQuanta and a 1 HP Blank");
    shows(pqW, true, true, {{W - 0.5f, true}, {W - 0.5f, false}}, "PolyQuanta between a 2 HP Blank and a 1 HP one");
    shows(right, true, false, none, "the 1 HP Blank right of PolyQuanta and a 2 HP Blank");

    // Moved: the left Blank, resized to 1 HP, keeps its place, 1 HP clear of PolyQuanta, and then moves to touch it
    setWidth(left, 1);
    frames();
    shows(left, false, false, {{0.5f, true}, {0.5f, false}}, "a 1 HP Blank 1 HP clear of PolyQuanta");
    shows(pqW, false, true, {{1.5f, true}, {W - 0.5f, true}, {1.5f, false}, {W - 0.5f, false}}, "PolyQuanta with a 1 HP Blank on its right only");
    check(rackW->requestModulePos(left, rack::math::Vec(19.f * hp, 0.f)), "a 1 HP Blank moves to touch PolyQuanta");
    frames();
    shows(left, false, true, none, "the 1 HP Blank left of PolyQuanta");
    shows(pqW, true, true, {{0.5f, true}, {W - 0.5f, true}, {0.5f, false}, {W - 0.5f, false}}, "PolyQuanta between 1 HP Blanks");
    shows(right, true, false, none, "the 1 HP Blank right of PolyQuanta");

    // A stale link, as an undo of the Blank's change brings back the JSON it had while it touched PolyQuanta, through
    // Rack's Module::fromJson, without Rack's updateExpanders, doesn't join it to PolyQuanta once it's moved away
    json_t* touching = APP->engine->moduleToJson(left->module);
    check(rackW->requestModulePos(left, rack::math::Vec(10.f * hp, 0.f)), "a 1 HP Blank moves away from PolyQuanta");
    frames();
    APP->engine->moduleFromJson(left->module, touching);
    json_decref(touching);
    check(left->module->rightExpander.moduleId == pq->id, "an undo's JSON brings back the Blank's stale link to PolyQuanta");
    frames();
    shows(left, false, false, {{0.5f, true}, {0.5f, false}}, "a 1 HP Blank with a stale link to PolyQuanta, 9 HP clear of it");
    shows(pqW, false, true, {{1.5f, true}, {W - 0.5f, true}, {1.5f, false}, {W - 0.5f, false}}, "PolyQuanta beside a Blank's stale link");
    check(rackW->requestModulePos(left, rack::math::Vec(19.f * hp, 0.f)), "the 1 HP Blank moves back to touch PolyQuanta");
    frames();
    shows(pqW, true, true, {{0.5f, true}, {W - 0.5f, true}, {0.5f, false}, {W - 0.5f, false}}, "PolyQuanta between 1 HP Blanks again");

    // Removed, and replaced by a module of another brand, which leaves PolyQuanta its left border
    rackW->removeModule(left);
    delete left;
    rack::app::ModuleWidget* other = modelOtherBrand->createModuleWidget(modelOtherBrand->createModule());
    APP->engine->addModule(other->module);
    placed(other, 16.f);
    frames();
    check(pq->leftExpander.moduleId == other->module->id, "Rack links PolyQuanta to the module of another brand touching it");
    shows(pqW, false, true, {{1.5f, true}, {W - 0.5f, true}, {1.5f, false}, {W - 0.5f, false}}, "PolyQuanta beside a module of another brand");

    // Removed: PolyQuanta alone again
    rackW->removeModule(right);
    delete right;
    frames();
    shows(pqW, false, false, ownFour, "PolyQuanta alone again");

    // Two 1 HP Blanks side by side don't join, so each keeps its border and its own screws
    BlankWidget* first = blankAt(80.f, 1);
    BlankWidget* second = blankAt(81.f, 1);
    frames();
    shows(first, false, false, {{0.5f, true}, {0.5f, false}}, "the left of two 1 HP Blanks");
    shows(second, false, false, {{0.5f, true}, {0.5f, false}}, "the right of two 1 HP Blanks");

    // The developer's two sets side by side, with PolyQuanta for both main modules and no expanders: Blank, PolyQuanta,
    // Blank, then PolyQuanta and Blank, whose middle Blank joins the left set, so the two PolyQuantas don't join
    auto polyQuantaAt = [&placed](float xHp) {
        PolyQuanta* m = dynamic_cast<PolyQuanta*>(modelPolyQuanta->createModule());
        APP->engine->addModule(m);
        return placed(modelPolyQuanta->createModuleWidget(m), xHp);
    };
    BlankWidget* setStart = blankAt(99.f, 1);
    rack::app::ModuleWidget* leftPq = polyQuantaAt(100.f);
    BlankWidget* between = blankAt(100.f + W, 1);
    rack::app::ModuleWidget* rightPq = polyQuantaAt(101.f + W);
    BlankWidget* setEnd = blankAt(101.f + 2.f * W, 1);
    frames();
    shows(setStart, false, true, none, "the 1 HP Blank starting the left set");
    shows(leftPq, true, true, {{0.5f, true}, {W - 0.5f, true}, {0.5f, false}, {W - 0.5f, false}}, "the left set's PolyQuanta");
    shows(between, true, false, none, "a 1 HP Blank between two PolyQuantas");
    shows(rightPq, false, true, {{1.5f, true}, {W - 0.5f, true}, {1.5f, false}, {W - 0.5f, false}}, "the right set's PolyQuanta");
    shows(setEnd, true, false, none, "the 1 HP Blank ending the right set");

    // Two PolyQuantas side by side don't join: with the Blank between them gone, the right one moves to touch the left
    rackW->removeModule(between);
    delete between;
    check(rackW->requestModulePos(rightPq, rack::math::Vec((100.f + W) * hp, 0.f)), "a PolyQuanta moves to touch another");
    frames();
    shows(leftPq, true, false, {{0.5f, true}, {W - 1.5f, true}, {0.5f, false}, {W - 1.5f, false}}, "a PolyQuanta touching another on its right");
    shows(rightPq, false, false, ownFour, "a PolyQuanta touching another on its left");

    for (rack::app::ModuleWidget* w : {pqW, other, static_cast<rack::app::ModuleWidget*>(first), static_cast<rack::app::ModuleWidget*>(second),
                                       static_cast<rack::app::ModuleWidget*>(setStart), leftPq, rightPq, static_cast<rack::app::ModuleWidget*>(setEnd)}) {
        rackW->removeModule(w);
        delete w;
    }
}

// Gives `model` the name plugin.json gives it, through Rack's own Model::fromJson, as Rack names each model from the
// manifest at launch, which the harness's plugin doesn't load
void nameFromManifest(rack::plugin::Model* model) {
    json_error_t error;
    json_t* manifest = json_load_file((std::string(PQ_REPO) + "/plugin.json").c_str(), 0, &error);
    size_t i;
    json_t* entry;
    json_array_foreach(json_object_get(manifest, "modules"), i, entry)
        if (model->slug == json_string_value(json_object_get(entry, "slug"))) model->fromJson(entry);
    json_decref(manifest);
}

// A Blank joined into PolyQuanta's set shows PolyQuanta's theme as PolyQuanta shows it, on its panel and its screws, and
// follows a change of it at once, while its own pick stays as it was, which its patch saves. Once it leaves the set, or
// PolyQuanta is removed, it shows its own again, at once, without reading the removed module. A Blank between two
// PolyQuantas follows the left one, whose set it joins. While it's joined, its "Theme ▸" names the main module it
// follows, and its "Color ▸" and "Mode ▸" are greyed, with that as their reason, and open nothing, while "Default color
// ▸" and "Default mode ▸" stay open to it (Joined panels in docs/design.md).
void checkJoinedThemes() {
    using hi::ui::Theme;
    using hi::ui::layout::ThemedPanel;
    using hi::ui::layout::PanelScrew;
    WidgetScene widgetScene;
    nameFromManifest(modelPolyQuanta);
    const std::string mainName = modelPolyQuanta->name;
    check(!mainName.empty(), "PolyQuanta's model is named from plugin.json");
    rack::app::RackWidget* rackW = APP->scene->rack;
    const float hp = rack::app::RACK_GRID_WIDTH, W = (float)pqlayout::kWidthHp;
    auto placed = [rackW, hp](rack::app::ModuleWidget* w, float xHp) {
        w->box.pos = rack::math::Vec(xHp * hp, 0.f);
        rackW->addModule(w);
        return w;
    };
    auto polyQuantaAt = [&placed](float xHp, Theme theme) {
        PolyQuanta* m = dynamic_cast<PolyQuanta*>(modelPolyQuanta->createModule());
        APP->engine->addModule(m);
        m->panelTheme = theme;
        return placed(modelPolyQuanta->createModuleWidget(m), xHp);
    };
    auto blankAt = [&placed](float xHp, int width, Theme theme) {
        Blank* b = addedBlank();
        b->width = width;
        b->panelTheme = theme;
        return dynamic_cast<BlankWidget*>(placed(modelBlank->createModuleWidget(b), xHp));
    };
    auto frames = [rackW]() {
        rackW->step();
        rackW->step();
    };
    const Theme red = Theme("red", ThemeMode::Dark), green = Theme("green", ThemeMode::Light);
    // Whether Blank widget `w`'s module, its panel and its screws show `theme`, after a frame for the screws
    auto shows = [&frames](BlankWidget* w, Theme theme) {
        const ThemedPanel* panel = dynamic_cast<ThemedPanel*>(w->getPanel());
        bool screws = !panel->screws.empty();
        frames();
        for (rack::widget::Widget* screw : panel->screws) {
            const PanelScrew* s = dynamic_cast<PanelScrew*>(screw);
            screws = screws && s && s->shownColor() == hi::ui::layout::screwColor(theme, s->corner, 0);
        }
        return hi::ui::themePickOf(dynamic_cast<Blank*>(w->module)) == theme && panel->pick() == theme && screws;
    };
    // The Blank's own pick, as its patch saves it
    auto saved = [](Blank* b) {
        json_t* j = b->dataToJson();
        Theme t;
        hi::dsp::panelThemeFromJson(j, t);
        json_decref(j);
        return t;
    };

    rack::app::ModuleWidget* pqW = polyQuantaAt(20.f, red);
    PolyQuanta* pq = dynamic_cast<PolyQuanta*>(pqW->module);
    BlankWidget* bw = blankAt(20.f + W, 2, green);
    Blank* b = dynamic_cast<Blank*>(bw->module);
    frames();
    check(shows(bw, red), "a 2 HP Blank on Green Light joined to PolyQuanta on Red Dark shows Red Dark, on its panel and its screws");
    check(b->panelTheme == green && saved(b) == green, "a joined Blank keeps its own Green Light, which its patch saves");
    pq->panelTheme = Theme("blue", ThemeMode::Light);
    check(hi::ui::themePickOf(b) == pq->panelTheme, "a joined Blank follows PolyQuanta's change to Blue Light at once");
    check(shows(bw, pq->panelTheme), "a joined Blank's panel and screws follow PolyQuanta's change to Blue Light");

    // Its menu while joined
    {
        rack::ui::Menu* menu = blankMenu(b);
        hi::ui::menu::StayOpenItem* themeItem = itemInSection(menu, "Panel", "Theme");
        rack::ui::Menu* rows = themeItem ? themeItem->createChildMenu() : nullptr;
        check(rows != nullptr, "a joined Blank's Theme ▸ opens");
        if (rows) {
            themeItem->refresh();
            ThemePart color(rows, "Color"), mode(rows, "Mode"), defaultColor(rows, "Default color"), defaultMode(rows, "Default mode");
            check(themeItem->rightText.find(mainName) != std::string::npos, "a joined Blank's Theme ▸ names " + mainName + ", which it follows, not " + themeItem->rightText);
            for (const ThemePart* part : {&color, &mode}) {
                if (!part->item) continue;
                part->item->refresh();
                check(part->item->disabled && part->item->rightText.find(mainName) != std::string::npos && !part->sub,
                      "a joined Blank's " + part->item->getText() + " is greyed with " + mainName + " in its reason and opens nothing");
            }
            for (const ThemePart* part : {&defaultColor, &defaultMode}) {
                if (!part->item) continue;
                part->item->refresh();
                check(!part->item->disabled && part->sub, "a joined Blank's " + part->item->getText() + " isn't greyed and opens");
            }
            check(color.item && mode.item && defaultColor.item && defaultMode.item, "a joined Blank's Theme ▸ lists Color, Mode, Default color and Default mode");
        }
        delete rows;
        delete menu;
    }

    // Moved away from PolyQuanta, its own again, and its menu its own; moved back, PolyQuanta's again
    check(rackW->requestModulePos(bw, rack::math::Vec((30.f + W) * hp, 0.f)), "the Blank moves away from PolyQuanta");
    frames();
    check(shows(bw, green), "a Blank moved away from PolyQuanta shows its own Green Light again, on its panel and its screws");
    {
        rack::ui::Menu* menu = blankMenu(b);
        hi::ui::menu::StayOpenItem* themeItem = itemInSection(menu, "Panel", "Theme");
        rack::ui::Menu* rows = themeItem ? themeItem->createChildMenu() : nullptr;
        if (rows) {
            themeItem->refresh();
            ThemePart color(rows, "Color");
            if (color.item) color.item->refresh();
            check(themeItem->rightText.find(hi::ui::themeText(green, hi::ui::defaultTheme())) == 0 && color.item && !color.item->disabled && color.sub,
                  "a Blank standing alone names its own theme in Theme ▸, and its Color ▸ isn't greyed and opens");
        }
        delete rows;
        delete menu;
    }
    check(rackW->requestModulePos(bw, rack::math::Vec((20.f + W) * hp, 0.f)), "the Blank moves back to touch PolyQuanta");
    frames();
    check(shows(bw, pq->panelTheme), "a Blank moved back beside PolyQuanta shows PolyQuanta's theme again");

    // PolyQuanta removed: before any frame, the Blank shows its own pick, reading nothing of the removed module
    rackW->removeModule(pqW);
    delete pqW;
    check(hi::ui::themePickOf(b) == green, "once PolyQuanta is removed, the Blank shows its own Green Light at once");
    check(shows(bw, green), "once PolyQuanta is removed, the Blank's panel and screws show its own Green Light");

    // A Blank between two PolyQuantas joins the left one's set, and follows it
    rack::app::ModuleWidget* leftPq = polyQuantaAt(100.f, red);
    BlankWidget* between = blankAt(100.f + W, 1, green);
    rack::app::ModuleWidget* rightPq = polyQuantaAt(101.f + W, Theme("violet", ThemeMode::Light));
    frames();
    check(hi::ui::themePickOf(dynamic_cast<Blank*>(between->module)) == red, "a Blank between two PolyQuantas follows the left one's Red Dark");

    for (rack::app::ModuleWidget* w : {static_cast<rack::app::ModuleWidget*>(bw), leftPq, static_cast<rack::app::ModuleWidget*>(between), rightPq}) {
        rackW->removeModule(w);
        delete w;
    }
}

// Rainbow's arch on PolyQuanta in a rack (Rainbow theme in docs/design.md), alone, 50 HP, and joined to a 9 HP Blank on
// its right, a 59 HP set, by the doc's tables of which band each part takes: the top bar's display, each channel's,
// the CHANGE and OUT jacks and the screws, either band for a part on a band's edge. One arch spans the set, both panels
// placing it at the set's middle, so the two meet exactly at the join. Each display is one color, its name, readout,
// menu boxes, arrows and lit dividers taking its band, and each label its control's. Taken from alone to joined and
// back, in Light and in Dark, its screws, jacks and knobs pick their band again each time: each knob and jack whose
// color changes marks its framebuffer to draw again, as Dark's banded print does, and every screw, which the panel
// places anew for each set (Joined panels), is one to draw.
void checkRainbowPanels() {
    using namespace hi::ui::layout;
    using hi::ui::Theme;
    typedef PolyQuanta P;
    WidgetScene widgetScene;
    rack::app::RackWidget* rackW = APP->scene->rack;
    const float hp = rack::app::RACK_GRID_WIDTH;
    const int W = pqlayout::kWidthHp, blankHp = 9;
    const Table t = polyQuantaLayout();
    auto frames = [rackW]() {
        rackW->step();
        rackW->step();
    };
    PolyQuanta* m = dynamic_cast<PolyQuanta*>(modelPolyQuanta->createModule());
    APP->engine->addModule(m);
    m->panelTheme = Theme("rainbow", ThemeMode::Light);
    rack::app::ModuleWidget* pqW = modelPolyQuanta->createModuleWidget(m);
    pqW->box.pos = rack::math::Vec(20.f * hp, 0.f);
    rackW->addModule(pqW);
    Blank* b = addedBlank();
    b->width = blankHp;
    BlankWidget* bw = dynamic_cast<BlankWidget*>(modelBlank->createModuleWidget(b));
    bw->box.pos = rack::math::Vec(80.f * hp, 0.f);
    rackW->addModule(bw);
    frames();
    const ThemedPanel* panel = dynamic_cast<ThemedPanel*>(pqW->getPanel());
    const ThemedPanel* blankPanel = dynamic_cast<ThemedPanel*>(bw->getPanel());
    LayoutDrawing* drawing = nullptr;
    for (rack::widget::Widget* w : pqW->children)
        if (auto* d = dynamic_cast<LayoutDrawing*>(w)) drawing = d;
    check(panel && blankPanel && drawing, "PolyQuanta's panel and drawing, and the Blank's panel, are found");
    if (!panel || !blankPanel || !drawing) return;
    // A rule's band for a part, or either of two for a part on their edge
    struct Bands {
        int one, other;
        Bands(int band) : one(band), other(band) {}
        Bands(int a, int b) : one(a), other(b) {}
        bool has(int band) const { return band == one || band == other; }
    };
    // The doc's table for a set: the top bar's band, each channel's display's, each CHANGE's, CHANGES', each OUT's,
    // POLY OUT's, and the screws' at the top and at the bottom
    struct Rule { const char* set; Bands top; Bands channels[8]; Bands changes[8]; Bands allChanges; Bands outs[8]; Bands polyOut; int topScrews, footScrews; };
    const Rule alone = {"alone", 1, {1, 2, 2, 1, 3, 4, 4, 3}, {0, 1, 1, Bands(1, 2), 2, 2, 3, 3}, 3, {0, 0, 1, 1, 1, 2, 2, 2}, 3, 0, 3};
    const Rule joined = {"joined to a 9 HP Blank", 1, {1, 2, 2, 2, 3, 4, 4, 4}, {1, Bands(1, 2), 2, Bands(2, 3), 3, 3, 4, 4}, 5,
                         {1, 1, 2, 2, 3, 3, 3, 4}, 4, 0, 2};
    // The band a display widget `d` of PolyQuanta shows now, and whether its color is its band's on Match theme
    auto displayBand = [](const DisplayBackground* d, bool& colored) {
        const int band = bandOf(d->place, d);
        colored = d->color && d->color(band) == kRainbowLit[band];
        return band;
    };
    // Whether PolyQuanta's displays, jacks and screws take the rule's bands, in Light: the displays lit in their band's
    // display color, the outputs and screws in their band's paint; or in Dark, where the inputs are colored and the
    // outputs and screws black
    auto followsRule = [&](const Rule& rule, bool light) {
        const std::string on = std::string(" on Rainbow ") + (light ? "Light" : "Dark") + " " + rule.set;
        int displays = 0;
        for (rack::widget::Widget* w : pqW->children) {
            const DisplayBackground* d = dynamic_cast<DisplayBackground*>(w);
            if (!d) continue;
            const Item* at = nullptr;
            for (const Item& it : t)
                if (it.kind == Kind::Display && d->box.pos.equals(rack::mm2px(rack::math::Vec(it.left(), it.top())))) at = &it;
            if (!at) continue;
            ++displays;
            bool colored = false;
            const int band = displayBand(d, colored);
            const Bands want = at->id < 0 ? rule.top : rule.channels[at->id];
            const std::string name = at->id < 0 ? std::string("the top bar") : "channel " + std::to_string(at->id + 1) + "'s display";
            check(want.has(band), name + " takes band " + std::to_string(want.one) + on + ", not band " + std::to_string(band));
            check(colored, name + " is lit in its band's display color" + on);
        }
        check(displays == 9, "PolyQuanta has nine displays" + on);
        for (rack::app::PortWidget* port : pqW->getOutputs()) {
            const PanelJack* jack = dynamic_cast<PanelJack*>(port);
            const int id = port->portId;
            const Bands want = id == P::CHANGES_OUTPUT ? rule.allChanges : id == P::POLY_OUTPUT ? rule.polyOut
                               : id < P::CHANGE_OUTPUT + 8 ? rule.changes[id - P::CHANGE_OUTPUT] : rule.outs[id - P::CH_OUTPUT];
            bool ok = false;
            for (int band : {want.one, want.other}) ok = ok || (jack && jack->shownColor() == (light ? kRainbowBands[band] : hi::ui::PanelColor::Black));
            check(ok, labelUnderJack(t, Kind::Output, id) + (light ? " is in band " + std::to_string(want.one) + "'s paint" : " is black") + on);
        }
        for (rack::widget::Widget* w : panel->screws) {
            const PanelScrew* screw = dynamic_cast<PanelScrew*>(w);
            const bool top = screw && (screw->corner == ScrewCorner::TopLeft || screw->corner == ScrewCorner::TopRight);
            const int band = top ? rule.topScrews : rule.footScrews;
            check(screw && screw->shownColor() == (light ? kRainbowBands[band] : hi::ui::PanelColor::Black),
                  std::string(top ? "a top" : "a bottom") + " screw is " + (light ? "in band " + std::to_string(band) + "'s paint" : "black") + on);
        }
    };
    // PolyQuanta's knobs and jacks
    std::vector<rack::widget::FramebufferWidget*> buffers;
    std::vector<std::function<hi::ui::PanelColor()>> colors;
    for (rack::app::ParamWidget* p : pqW->getParams())
        if (auto* k = dynamic_cast<PanelKnob*>(p)) {
            buffers.push_back(k->fb);
            colors.push_back([k]{ return k->shownColor(); });
        }
    for (rack::app::PortWidget* p : pqW->getPorts())
        if (auto* j = dynamic_cast<PanelJack*>(p)) {
            buffers.push_back(j->fb);
            colors.push_back([j]{ return j->shownColor(); });
        }
    // Whether each knob, jack and screw shows the color its look gives it over the band of the arch behind its centre
    // on the set at `set`, from its centre's place in px
    auto pickedByCentre = [&](SetPlace set) {
        const hi::ui::ArchShape shape = archOf(set);
        const Theme pick = m->panelTheme;
        bool ok = true;
        for (rack::app::ParamWidget* p : pqW->getParams())
            if (auto* k = dynamic_cast<PanelKnob*>(p)) {
                const rack::math::Vec c = k->box.getCenter();
                ok = ok && k->shownColor() == knobColor(pick, k->channel, hi::ui::archBandAt(shape, c.x, c.y));
            }
        for (rack::app::PortWidget* p : pqW->getPorts())
            if (auto* j = dynamic_cast<PanelJack*>(p)) {
                const rack::math::Vec c = j->box.getCenter();
                ok = ok && j->shownColor() == jackColor(pick, j->type == rack::engine::Port::OUTPUT, j->portId, hi::ui::archBandAt(shape, c.x, c.y));
            }
        for (rack::widget::Widget* w : panel->screws)
            if (auto* s = dynamic_cast<PanelScrew*>(w)) {
                const rack::math::Vec c = s->box.getCenter();
                ok = ok && s->shownColor() == screwColor(pick, s->corner, hi::ui::archBandAt(shape, c.x, c.y));
            }
        return ok;
    };
    // A move of the Blank to `xHp`, after which every knob and jack whose color changed has marked its framebuffer to
    // draw again, and those whose didn't haven't, and at least one changed; every screw's is marked; and, in Dark, the
    // banded print's framebuffer is marked too
    auto moveBlank = [&](float xHp, const std::string& what) {
        for (rack::widget::Widget* w : panel->screws)
            if (auto* screw = dynamic_cast<PanelScrew*>(w)) screw->fb->dirty = false;
        std::vector<hi::ui::PanelColor> before;
        for (size_t i = 0; i < buffers.size(); ++i) {
            buffers[i]->dirty = false;
            before.push_back(colors[i]());
        }
        drawing->banded->dirty = false;
        check(rackW->requestModulePos(bw, rack::math::Vec(xHp * hp, 0.f)), "the Blank moves " + what);
        frames();
        bool marked = true;
        int changed = 0;
        for (size_t i = 0; i < buffers.size(); ++i) {
            const bool differs = colors[i]() != before[i];
            changed += differs ? 1 : 0;
            marked = marked && buffers[i]->dirty == differs;
        }
        const bool dark = bandedPrint(panelLook(m->panelTheme));
        check(changed > 0 && marked, "once the Blank moves " + what + ", the " + std::to_string(changed) +
                                         " knobs and jacks whose color changed, and none else, mark their framebuffers to draw again");
        bool screwsMarked = !panel->screws.empty();
        for (rack::widget::Widget* w : panel->screws) {
            const PanelScrew* screw = dynamic_cast<PanelScrew*>(w);
            screwsMarked = screwsMarked && screw && screw->fb->dirty;
        }
        check(screwsMarked, "once the Blank moves " + what + ", every one of PolyQuanta's screws marks its framebuffer to draw");
        if (dark) check(drawing->banded->dirty, "once the Blank moves " + what + ", Dark's banded print marks its framebuffer to draw again");
    };

    SetPlace own, whole, blankOwn, blankInSet;
    own.setHp = W;
    whole.setHp = blankInSet.setHp = W + blankHp;
    blankOwn.setHp = blankHp;
    blankInSet.offsetHp = W;
    check(panel->setPlace() == own && blankPanel->setPlace() == blankOwn, "PolyQuanta and the Blank apart are each a set of their own");
    check(pickedByCentre(own), "alone, each knob, jack and screw takes its look's color over the band behind its centre");
    followsRule(alone, true);

    // Each display one color, each label its control's
    bool oneColor = true, labels = true, smiley = false;
    for (const Item& it : t) {
        const bool part = it.kind == Kind::Name || it.kind == Kind::Readout || it.kind == Kind::MenuBox || it.kind == Kind::Arrow ||
                          it.kind == Kind::LitDivider;
        const BandPlace place = bandPlace(t, it);
        if (part) {
            const BandPlace display = it.frame >= 0 ? bandPlace(t, t[(size_t)it.frame]) : BandPlace();
            oneColor = oneColor && it.frame >= 0 && t[(size_t)it.frame].kind == Kind::Display && place.left == display.left &&
                       place.right == display.right && place.y == display.y;
        }
        if (it.matches >= 0) {
            const Item& control = t[(size_t)it.matches];
            const BandPlace want = bandPlace(t, control);
            const bool same = place.left == want.left && place.right == want.right && place.y == want.y;
            if (it.kind == Kind::Label) labels = labels && same && (control.kind == Kind::Param || control.kind == Kind::Input || control.kind == Kind::Output);
            if (it.kind == Kind::Art) smiley = same && control.kind == Kind::Art;
        }
    }
    check(oneColor, "each display's name, readout, menu boxes, arrows and lit dividers take its display's band");
    check(labels, "each knob's and jack's label takes its control's band");
    check(smiley, "the smiley takes the brand name's band");

    // Joined: one arch across the 59 HP set, meeting exactly at the join
    check(rackW->requestModulePos(bw, rack::math::Vec((20.f + (float)W) * hp, 0.f)), "the Blank moves to join PolyQuanta");
    frames();
    check(panel->setPlace() == whole && blankPanel->setPlace() == blankInSet,
          "joined, PolyQuanta is at the left of a 59 HP set and the Blank 50 HP into it");
    const hi::ui::ArchShape left = archOf(whole), right = archOf(blankInSet);
    bool meets = std::fabs(left.centreX - (right.centreX + (float)W * hp)) < 1e-3f && left.centreY == right.centreY && left.stretch == right.stretch;
    for (int k = 0; k < 6; ++k) meets = meets && left.radii[k] == right.radii[k];
    for (float y = 0.f; y <= rack::app::RACK_GRID_HEIGHT; y += 0.5f)
        meets = meets && hi::ui::archBandAt(left, (float)W * hp - 0.01f, y) == hi::ui::archBandAt(right, -0.01f, y) &&
                hi::ui::archBandAt(left, (float)W * hp + 0.01f, y) == hi::ui::archBandAt(right, 0.01f, y);
    check(meets && std::fabs(left.centreX - 442.5f) < 1e-3f && std::fabs(left.stretch - 1.18f) < 1e-4f,
          "the two panels place one arch at the set's middle, 442.5 px, stretched by 1.18, the same on each side of the join");
    check(pickedByCentre(whole), "joined, each knob, jack and screw takes its look's color over the band behind its centre on the set's arch");
    followsRule(joined, true);

    // Alone and joined again, in Light and in Dark, each move picking the bands again
    moveBlank(80.f, "away in Light");
    check(pickedByCentre(own), "apart again in Light, each knob, jack and screw takes its band on its own arch again");
    followsRule(alone, true);
    m->panelTheme = Theme("rainbow", ThemeMode::Dark);
    frames();
    check(pickedByCentre(own), "on Rainbow Dark apart, each knob, jack and screw takes its look's color over its band");
    followsRule(alone, false);
    moveBlank(20.f + (float)W, "to join PolyQuanta in Dark");
    check(pickedByCentre(whole), "joined in Dark, each knob, jack and screw takes its band on the set's arch");
    followsRule(joined, false);
    moveBlank(80.f, "away in Dark");
    check(pickedByCentre(own), "apart again in Dark, each knob, jack and screw takes its band on its own arch again");
    m->panelTheme = Theme("rainbow", ThemeMode::Light);
    frames();
    moveBlank(20.f + (float)W, "to join PolyQuanta in Light");
    check(pickedByCentre(whole), "joined again in Light, each knob, jack and screw takes its band on the set's arch again");

    for (rack::app::ModuleWidget* w : {pqW, static_cast<rack::app::ModuleWidget*>(bw)}) {
        rackW->removeModule(w);
        delete w;
    }
}

// Dark Rainbow's banded print, PolyQuanta's drawing's (Rainbow theme in docs/design.md), shown only while the look's
// print is an arch, as Rainbow Dark's is, and not Rainbow Light's or a color's. Its drawing draws each part of it by
// where it draws: over the screen, each in the band behind its middle, at normal blending; rendering its own
// framebuffer, every part in white, then the bands with nanovg's ATOP, which paints each only where the print is, the
// outermost over its whole box and each inside it an ellipse, Red to Violet; and inside another framebuffer, as the
// module browser draws its preview into one, never ATOP, which would paint the opaque panel under it, but that
// framebuffer's alpha as the print's mask: every paint but the bands keeps the colour there, the print's darkening it
// by the mask, the bands adding their colours by it, and the last setting the alpha back to opaque. The displays'
// borders are in the banded print, and each knob ring's and light's over it, in one paint, its control's band's, as
// the knobs are.
void checkBandedPrint() {
    using namespace hi::ui::layout;
    using hi::ui::Theme;
    WidgetScene widgetScene;
    PolyQuanta* m = dynamic_cast<PolyQuanta*>(modelPolyQuanta->createModule());
    APP->engine->addModule(m);
    rack::app::ModuleWidget* w = modelPolyQuanta->createModuleWidget(m);
    LayoutDrawing* drawing = nullptr;
    for (rack::widget::Widget* child : w->children)
        if (auto* d = dynamic_cast<LayoutDrawing*>(child)) drawing = d;
    check(drawing && drawing->banded && drawing->banded->children.size() == 1, "PolyQuanta's drawing has its banded print, with its drawing");
    if (!drawing || !drawing->banded || drawing->banded->children.size() != 1) {
        delete w;
        return;
    }
    const Theme rainbowDark("rainbow", ThemeMode::Dark);
    for (const Theme theme : {Theme("rainbow", ThemeMode::Light), Theme("orange", ThemeMode::Dark), rainbowDark}) {
        m->panelTheme = theme;
        drawing->step();
        check(drawing->banded->visible == (theme == rainbowDark),
              theme == rainbowDark ? std::string("the banded print shows on Rainbow Dark") : "the banded print is hidden on " + themeName(theme));
    }
    rack::widget::Widget* print = drawing->banded->children.front();
    // Whether `p` is in one of the arch's colors, its band's, `band`, if given
    auto inArch = [](const RecordingContext::Paint& p, int band) {
        for (int b = 0; b < hi::ui::kArchBands; ++b)
            if ((band < 0 || b == band) && closeColors(p.color, colorOf(kRainbowBands[b])) && p.color.a == 1.f) return true;
        return false;
    };
    auto blendIs = [](const RecordingContext::Paint& p, int srcRGB, int dstRGB, int srcAlpha, int dstAlpha) {
        return p.blend.srcRGB == srcRGB && p.blend.dstRGB == dstRGB && p.blend.srcAlpha == srcAlpha && p.blend.dstAlpha == dstAlpha;
    };
    const NVGcolor white = nvgRGB(0xFF, 0xFF, 0xFF);

    // Over the screen
    RecordingContext screen;
    print->draw(screen.args());
    const size_t parts = screen.paints.size();
    bool banded = parts > 0, normal = parts > 0;
    std::vector<bool> bandsSeen(hi::ui::kArchBands, false);
    for (const RecordingContext::Paint& p : screen.paints) {
        banded = banded && inArch(p, -1);
        normal = normal && isNormalBlend(p.blend);
        for (int b = 0; b < hi::ui::kArchBands; ++b) bandsSeen[(size_t)b] = bandsSeen[(size_t)b] || inArch(p, b);
    }
    const int seen = (int)std::count(bandsSeen.begin(), bandsSeen.end(), true);
    check(banded && normal && seen >= 5, rack::string::f("over the screen, the banded print draws its %d parts each in its band's color, %d bands among them, "
                                                         "at normal blending", (int)parts, seen));

    // Rendering its own framebuffer
    drawing->banded->rendering = true;
    RecordingContext own;
    print->draw(own.args());
    drawing->banded->rendering = false;
    bool ok = own.paints.size() == parts + (size_t)hi::ui::kArchBands;
    for (size_t i = 0; ok && i < parts; ++i) ok = closeColors(own.paints[i].color, white) && isNormalBlend(own.paints[i].blend);
    for (int b = 0; ok && b < hi::ui::kArchBands; ++b) {
        const RecordingContext::Paint& p = own.paints[parts + (size_t)b];
        ok = !p.stroke && inArch(p, b) && blendIs(p, NVG_DST_ALPHA, NVG_ONE_MINUS_SRC_ALPHA, NVG_DST_ALPHA, NVG_ONE_MINUS_SRC_ALPHA);
    }
    const bool wholeBox = ok && own.paints[parts].bounds[0] <= 0.f && own.paints[parts].bounds[1] <= 0.f &&
                          own.paints[parts].bounds[2] >= print->box.size.x && own.paints[parts].bounds[3] >= print->box.size.y;
    check(ok && wholeBox, rack::string::f("rendering its own framebuffer, the banded print draws its %d parts in white, then the seven bands ATOP, Red over its "
                                          "whole box first, not %d paints",
                                          (int)parts, (int)own.paints.size()));

    // Inside another framebuffer
    // Only whether there's one is read, so any address stands for it
    int outer = 0;
    RecordingContext nested;
    rack::widget::Widget::DrawArgs args = nested.args();
    args.fb = reinterpret_cast<NVGLUframebuffer*>(&outer);
    print->draw(args);
    ok = nested.paints.size() == parts + 3 + (size_t)hi::ui::kArchBands;
    bool noAtop = true;
    for (const RecordingContext::Paint& p : nested.paints) noAtop = noAtop && !(p.blend.srcRGB == NVG_DST_ALPHA && p.blend.dstRGB == NVG_ONE_MINUS_SRC_ALPHA);
    size_t at = 0;
    ok = ok && blendIs(nested.paints[at++], NVG_ZERO, NVG_ONE, NVG_ZERO, NVG_ZERO);
    for (size_t i = 0; ok && i < parts; ++i) ok = blendIs(nested.paints[at++], NVG_ZERO, NVG_ONE, NVG_ONE, NVG_ONE);
    ok = ok && blendIs(nested.paints[at++], NVG_ZERO, NVG_ONE_MINUS_DST_ALPHA, NVG_ZERO, NVG_ONE);
    for (int b = 0; ok && b < hi::ui::kArchBands; ++b) {
        const RecordingContext::Paint& p = nested.paints[at++];
        ok = inArch(p, b) && blendIs(p, NVG_DST_ALPHA, NVG_ONE, NVG_ZERO, NVG_ONE);
    }
    ok = ok && blendIs(nested.paints[at++], NVG_ZERO, NVG_ONE, NVG_ONE, NVG_ZERO);
    check(ok && noAtop, rack::string::f("inside another framebuffer, the banded print clears its alpha, draws its %d parts into it, darkens the colour under "
                                        "them, adds the seven bands by it and sets it opaque again, never ATOP, not %d paints",
                                        (int)parts, (int)nested.paints.size()));

    // The borders: the displays' in the banded print, the rings' and lights' over it in their controls' bands
    const Table t = polyQuantaLayout();
    SetPlace alone;
    alone.setHp = pqlayout::kWidthHp;
    RecordingContext inPrint, over;
    drawBorders(inPrint.vg, t, rainbowDark, alone, PrintPass::Banded, &white);
    drawBorders(over.vg, t, rainbowDark, alone, PrintPass::Over, nullptr);
    size_t displays = 0, overAt = 0;
    bool solid = true;
    for (const Item& it : t) {
        if (!hasBorder(it)) continue;
        if (it.kind == Kind::Display) {
            ++displays;
            continue;
        }
        const NVGcolor band = colorOf(kRainbowBands[bandOf(bandPlace(t, it), alone)]);
        solid = solid && overAt < over.paints.size() && over.paints[overAt].stroke && closeColors(over.paints[overAt].color, band);
        overAt += it.kind == Kind::Ring ? 2 : 1;
    }
    bool displaysInPrint = inPrint.paints.size() == displays;
    for (const RecordingContext::Paint& p : inPrint.paints) displaysInPrint = displaysInPrint && p.stroke && closeColors(p.color, white);
    check(displaysInPrint, rack::string::f("on Rainbow Dark, the banded print holds the %d displays' borders alone, not %d paints", (int)displays,
                                           (int)inPrint.paints.size()));
    check(solid && overAt == over.paints.size(), "on Rainbow Dark, each knob ring's and light's border is drawn over the banded print, in its control's band");
    delete w;
}

// Every module's widget is the shared one (SharedModuleWidget), which looks switched off while its module is bypassed
// (Bypass in docs/design.md): its children draw on the panel unfaded, at full opacity, where Rack's own
// ModuleWidget::draw fades a bypassed module's to kRackBypassAlpha, so the constant matches Rack's, and nothing draws
// on the light layer, which draws again once the module isn't bypassed. In the module browser, with no module, it's
// never bypassed. PolyQuanta draws its lit displays and rings on the light layer, so its bypass shows.
void checkBypassLook() {
    using hi::ui::SharedModuleWidget;
    WidgetScene widgetScene;
    for (rack::plugin::Model* model : {modelPolyQuanta, modelBlank, modelTemplateModule}) {
        rack::app::ModuleWidget* browser = model->createModuleWidget(nullptr);
        const SharedModuleWidget* shared = dynamic_cast<SharedModuleWidget*>(browser);
        check(shared && !shared->moduleBypassed(), model->slug + "'s widget is the shared module widget, never bypassed in the module browser");
        delete browser;
    }
    // A child that fills its box once on the panel and once on the light layer
    struct Painter : rack::widget::Widget {
        void fill(const DrawArgs& args) {
            nvgBeginPath(args.vg);
            nvgRect(args.vg, 0.f, 0.f, box.size.x, box.size.y);
            nvgFillColor(args.vg, nvgRGB(255, 255, 255));
            nvgFill(args.vg);
        }
        void draw(const DrawArgs& args) override { fill(args); }
        void drawLayer(const DrawArgs& args, int layer) override {
            if (layer == 1) fill(args);
        }
    };
    PolyQuanta* m = addedModule();
    SharedModuleWidget* w = new SharedModuleWidget;
    w->setModule(m);
    w->box.size = rack::math::Vec(4.f * rack::app::RACK_GRID_WIDTH, rack::app::RACK_GRID_HEIGHT);
    Painter* painter = new Painter;
    painter->box.size = rack::math::Vec(10.f, 10.f);
    w->addChild(painter);
    // The opacity of each paint the widget draws on the panel, through `draw`, or on the light layer
    auto opacities = [w](const std::function<void(const rack::widget::Widget::DrawArgs&)>& draw) {
        RecordingContext recording;
        draw(recording.args());
        std::vector<float> out;
        for (const RecordingContext::Paint& p : recording.paints) out.push_back(p.color.a);
        return out;
    };
    auto onPanel = [w](const rack::widget::Widget::DrawArgs& args) { w->draw(args); };
    auto onLights = [w](const rack::widget::Widget::DrawArgs& args) { w->drawLayer(args, 1); };
    auto rackOwn = [w](const rack::widget::Widget::DrawArgs& args) { w->rack::app::ModuleWidget::draw(args); };
    const auto full = [](const std::vector<float>& a) { return a.size() == 1 && std::fabs(a[0] - 1.f) < 1e-5f; };
    check(!w->moduleBypassed() && full(opacities(onPanel)) && full(opacities(onLights)),
          "a module not bypassed draws its children on the panel and on the light layer at full opacity");
    APP->engine->bypassModule(m, true);
    check(w->moduleBypassed(), "a bypassed module's widget knows it's bypassed");
    const std::vector<float> faded = opacities(rackOwn);
    check(faded.size() == 1 && std::fabs(faded[0] - hi::ui::kRackBypassAlpha) < 1e-5f,
          rack::string::f("Rack's own ModuleWidget::draw fades a bypassed module to kRackBypassAlpha, %g", hi::ui::kRackBypassAlpha));
    check(full(opacities(onPanel)), "a bypassed module draws its children on the panel unfaded, at full opacity");
    check(opacities(onLights).empty(), "a bypassed module draws nothing on the light layer");
    APP->engine->bypassModule(m, false);
    check(full(opacities(onLights)), "once the module isn't bypassed, it draws on the light layer again");
    delete w;

    PolyQuanta* pq = addedModule();
    rack::app::ModuleWidget* pqW = modelPolyQuanta->createModuleWidget(pq);
    check(!opacities([pqW](const rack::widget::Widget::DrawArgs& args) { pqW->drawLayer(args, 1); }).empty(),
          "PolyQuanta draws on the light layer while it isn't bypassed, so its bypass shows");
    APP->engine->bypassModule(pq, true);
    check(opacities([pqW](const rack::widget::Widget::DrawArgs& args) { pqW->drawLayer(args, 1); }).empty(),
          "a bypassed PolyQuanta draws nothing on the light layer");
    delete pqW;
}

// Each knob's ring draws its setting's arc from the knob's zero, the middle for a knob whose range is centred on 0,
// such as OCTAVE, DETUNE or a curve, and the left end for the rest, such as STRENGTH or WAVE, to its setting, and its
// CV arc only while CV moves the knob: none with no MOD jack patched, and with real CV through each block's own MOD,
// from the setting to where the CV moves the knob, stopping at its end, and snapped for WAVE and OCTAVE, which play
// their nearest place (Knob rings and MOD inputs in docs/design.md). MOD ALL's CV moves every channel's ring, adding to
// a channel's own. A knob dragged while process() still plays its old value, as Rack smooths a drag, draws its CV arc
// from where it's dragged, and none on a channel whose CV is 0 V. In the module browser a ring draws no arcs.
void checkKnobRings() {
    using namespace hi::ui::layout;
    typedef PolyQuanta P;
    H h;
    // Each case on a channel of its own, its knob set to `value`, and its MOD's voice for that knob at `volts`
    const struct { const char* name; int c, k; float value; float from, to; float volts; float cvTo; } settings[] = {
        {"OCTAVE at +2", 0, K::Octave, 2.f, 0.5f, 0.7f, 2.f, 0.9f},
        {"DETUNE at -50 cents", 1, K::Detune, -50.f, 0.5f, 0.25f, 5.f, 0.75f},
        {"a rise curve at +0.5", 2, K::RiseCurve, 0.5f, 0.5f, 0.75f, -5.f, 0.25f},
        {"STRENGTH at 50%", 3, K::Strength, 0.5f, 0.f, 0.5f, 2.5f, 0.75f},
        {"WAVE at Triangle", 4, K::Wave, 1.f, 0.f, 0.5f, 4.f, 1.f},
        {"STRENGTH at 90%", 5, K::Strength, 0.9f, 0.f, 0.9f, 5.f, 1.f},
        {"STEP at +0.5 of a period", 6, K::Step, 0.5f, 0.5f, 0.75f, -2.5f, 0.5f},
        {"OCTAVE at 0", 7, K::Octave, 0.f, 0.5f, 0.5f, 0.6f, 0.6f},
    };
    std::vector<std::unique_ptr<KnobRing>> rings;
    for (const auto& k : settings) {
        h.knob(k.c, k.k, k.value);
        rings.emplace_back(polyQuantaRing(ringItem(knobId(k.c, k.k)), h.m));
    }
    h.step();
    for (size_t i = 0; i < rings.size(); ++i) {
        const auto& k = settings[i];
        const KnobRing::Arc setting = rings[i]->settingArc();
        check(std::fabs(setting.from - k.from) < 1e-5f && std::fabs(setting.to - k.to) < 1e-5f,
              rack::string::f("%s's ring draws its setting from %.2f to %.2f of its travel, not %.2f to %.2f", k.name, k.from, k.to, setting.from, setting.to));
        check(rings[i]->cvArc().empty(), std::string(k.name) + "'s ring draws no CV arc with no MOD jack patched");
    }
    for (const auto& k : settings) {
        h.plugMod(k.c, P::kBlockKnobs);
        h.playMod(k.c, k.k, k.volts);
    }
    h.step();
    for (size_t i = 0; i < rings.size(); ++i) {
        const auto& k = settings[i];
        const KnobRing::Arc cv = rings[i]->cvArc();
        check(std::fabs(cv.from - k.to) < 1e-5f && std::fabs(cv.to - k.cvTo) < 1e-5f,
              rack::string::f("%s's ring draws %+g V of CV from %.2f to %.2f, not %.2f to %.2f", k.name, k.volts, k.to, k.cvTo, cv.from, cv.to));
    }
    // A drag Rack smooths: the knob shows where it's dragged at once, while process() plays its old value until the
    // engine's smoothing reaches it, which the harness never runs
    auto drag = [&h](int c, int k, float to) {
        rack::engine::ParamQuantity* q = h.m->paramQuantities[(size_t)knobId(c, k)];
        q->smoothEnabled = true;
        q->setValue(to);
        h.step();
        return q->getValue() == to && h.m->params[(size_t)knobId(c, k)].getValue() != to;
    };
    auto settle = [&h](int c, int k) {
        rack::engine::ParamQuantity* q = h.m->paramQuantities[(size_t)knobId(c, k)];
        q->setImmediateValue(q->getValue());
        q->smoothEnabled = false;
    };
    std::unique_ptr<KnobRing> noCv(polyQuantaRing(ringItem(knobId(0, K::Detune)), h.m));
    const bool dragging = drag(0, K::Detune, 50.f);
    check(dragging && noCv->cvArc().empty(), "DETUNE dragged on a channel whose CV for it is 0 V draws no CV arc");
    settle(0, K::Detune);
    const bool draggingOctave = drag(0, K::Octave, 3.f);
    const KnobRing::Arc dragged = rings[0]->cvArc();
    check(draggingOctave && std::fabs(dragged.from - 0.8f) < 1e-5f && std::fabs(dragged.to - 1.f) < 1e-5f,
          rack::string::f("OCTAVE dragged to +3 draws its +2 V of CV from 0.80 to 1.00, not %.2f to %.2f", dragged.from, dragged.to));
    settle(0, K::Octave);
    h.knob(0, K::Octave, 2.f);
    h.knob(0, K::Detune, 0.f);
    h.step();
    for (const auto& k : settings) h.plugMod(k.c, 0);
    h.step();
    bool none = true;
    for (const std::unique_ptr<KnobRing>& r : rings) none = none && r->cvArc().empty();
    check(none, "with the MOD jacks pulled, no ring draws a CV arc");
    // MOD ALL's +1 V on DETUNE's voice moves every channel's DETUNE 20 cents, and with MOD 2's +1 V 40 cents on channel
    // 2, whose DETUNE is at -50 cents
    std::vector<std::unique_ptr<KnobRing>> detunes;
    for (int c = 0; c < P::kChannels; ++c) detunes.emplace_back(polyQuantaRing(ringItem(knobId(c, K::Detune)), h.m));
    h.plugMod(P::kChannels, P::kBlockKnobs);
    h.playMod(P::kChannels, K::Detune, 1.f);
    h.plugMod(1, P::kBlockKnobs);
    for (int k = 0; k < P::kBlockKnobs; ++k) h.playMod(1, k, k == K::Detune ? 1.f : 0.f);
    h.step();
    bool everyChannel = true;
    std::string first;
    for (int c = 0; c < P::kChannels; ++c) {
        const float from = c == 1 ? 0.25f : 0.5f, to = c == 1 ? 0.45f : 0.6f;
        const KnobRing::Arc cv = detunes[(size_t)c]->cvArc();
        if (everyChannel && (std::fabs(cv.from - from) > 1e-5f || std::fabs(cv.to - to) > 1e-5f))
            first = rack::string::f(": channel %d's draws %.2f to %.2f, not %.2f to %.2f", c + 1, cv.from, cv.to, from, to);
        everyChannel = everyChannel && std::fabs(cv.from - from) < 1e-5f && std::fabs(cv.to - to) < 1e-5f;
    }
    check(everyChannel, "MOD ALL's +1 V moves every channel's DETUNE ring 20 cents, and with MOD 2's +1 V, 40" + first);
    h.plugMod(P::kChannels, 0);
    h.plugMod(1, 0);
    std::unique_ptr<KnobRing> browser(polyQuantaRing(ringItem(knobId(0, K::Octave)), nullptr));
    check(browser->settingArc().empty() && browser->cvArc().empty(), "a ring in the module browser draws no arcs");
}

// While a knob does nothing its ring goes dark, showing no lit arcs (Knob rings in docs/design.md): the vibrato's DEPTH,
// OFFSET, DELAY, SWELL, WAVE, WIDTH and DRIFT while their channel's RATE plays 0, as a new module's does, and a curve
// while its direction's TIME plays 0, each played as its setting plus its CV, so CV raising RATE or a TIME from 0 lights
// them and CV taking RATE to 0 turns them dark. RATE's,
// the TIMEs' and the top row's rings never go dark, and each ring follows its own channel.
void checkRingsGoDark() {
    using namespace hi::ui::layout;
    typedef PolyQuanta P;
    H h;
    const int vibrato[] = {K::Depth, K::Offset, K::Delay, K::Swell, K::Wave, K::Width, K::Drift};
    const int never[] = {K::Step, K::Octave, K::Strength, K::Detune, K::RiseTime, K::FallTime, K::Rate};
    auto dark = [&h](int c, int k) {
        std::unique_ptr<KnobRing> r(polyQuantaRing(ringItem(knobId(c, k)), h.m));
        return r->dark();
    };
    // Whether every vibrato ring but RATE's of channel c is dark as `isDark`
    auto vibratoDark = [&](int c, bool isDark) {
        for (int k : vibrato) if (dark(c, k) != isDark) return false;
        return true;
    };
    // Whether channel 1's DEPTH ring, its knob turned up so it has a setting's arc, shows that arc, or none at all
    auto depthShows = [&h](bool lit) {
        std::unique_ptr<KnobRing> r(polyQuantaRing(ringItem(knobId(0, K::Depth)), h.m));
        const hi::ui::StripLights shown = r->shownLights(), lights = r->lights();
        if (lights.setting.empty()) return false;
        return lit ? shown.setting.from == lights.setting.from && shown.setting.to == lights.setting.to && shown.cv.from == lights.cv.from &&
                         shown.cv.to == lights.cv.to
                   : shown.setting.empty() && shown.cv.empty();
    };
    h.knob(0, K::Depth, 0.5f);
    h.step();
    bool neverDark = true;
    for (int c = 0; c < P::kChannels; ++c)
        for (int k : never) neverDark = neverDark && !dark(c, k);
    check(vibratoDark(0, true) && dark(0, K::RiseCurve) && dark(0, K::FallCurve) && neverDark,
          "a new module's vibrato rings and curve rings are dark, its RATE and TIMEs at 0, and no other ring");
    check(depthShows(false), "a dark ring shows no lit arcs, though its knob is turned up");
    h.knob(0, K::Rate, 0.5f);
    h.knob(0, K::RiseTime, 0.5f);
    h.step();
    check(vibratoDark(0, false) && vibratoDark(1, true),
          "with channel 1's RATE turned up its vibrato rings light, and channel 2's stay dark");
    check(depthShows(true), "a lit ring shows its lit arcs in full");
    check(!dark(0, K::RiseCurve) && dark(0, K::FallCurve),
          "with channel 1's RISE TIME turned up its rise curve's ring lights, and its fall curve's stays dark");
    // MOD 2's +1 V raises channel 2's RATE and FALL TIME from 0 to 0.1, and MOD 1's -5 V takes channel 1's RATE to 0
    h.plugMod(1, P::kBlockKnobs);
    h.playMod(1, K::Rate, 1.f);
    h.playMod(1, K::FallTime, 1.f);
    h.plugMod(0, P::kBlockKnobs);
    h.playMod(0, K::Rate, -5.f);
    h.step();
    check(vibratoDark(1, false) && !dark(1, K::FallCurve) && dark(1, K::RiseCurve),
          "CV raising channel 2's RATE and FALL TIME from 0 lights its vibrato rings and its fall curve's");
    check(vibratoDark(0, true), "CV taking channel 1's RATE from 0.5 to 0 turns its vibrato rings dark");
    h.plugMod(0, 0);
    h.plugMod(1, 0);
}

// A stand-in for one of Rack's knob moves by `delta` of its value, as Rack's drag and scroll add theirs to the value its
// quantity gives and set the sum (https://github.com/VCVRack/Rack/blob/v2.6.6/src/app/Knob.cpp). Rack's own move can't
// run in the harness, since it reads the keyboard's modifiers from the X display.
void rackKnobMove(rack::engine::ParamQuantity* q, float delta) { q->setValue(q->getValue() + delta); }

// STEP's drag and scroll land on the playing tuning's whole steps, and DEPTH's on eighth steps while its channel's
// Depth in steps is on, through the module's own knob, so the knob sits where it reads (Offsets in steps and Vibrato in
// docs/design.md): a drag passes a step once it has gone half the way, however slowly, and is one undo step from where
// it started to the step it landed on, or none when it lands where it started; a scroll's ticks add up between
// landings, and start again from where something else has set the knob; a tuning change leaves the knob where it is,
// and its next move lands it on the new tuning's nearest step; and DEPTH in cents moves smoothly. A ring's CV arc ends
// on the step STEP plays, and on the eighth step DEPTH in steps plays.
void checkKnobsLand() {
    typedef PolyQuantaWidget::MenuKnob Knob;
    PolyQuanta* m = addedModule();
    WindowStandIn window;
    auto knobFor = [m](int k) {
        Knob* knob = rack::createParamCentered<Knob>(rack::math::Vec(), m, PolyQuanta::blockParam(0, k));
        knob->getParamQuantity()->smoothEnabled = false;   // as the harness runs no engine to smooth it
        return std::unique_ptr<Knob>(knob);
    };
    // A drag of `moves` moves by `delta` each, through the knob's own drag start, moves and end
    auto drag = [](Knob* knob, int moves, float delta) {
        rack::engine::ParamQuantity* q = knob->getParamQuantity();
        rack::widget::Widget::DragStartEvent start;
        start.button = GLFW_MOUSE_BUTTON_LEFT;
        knob->onDragStart(start);
        for (int i = 0; i < moves; ++i) knob->landingMove.move(q, [q, delta] { rackKnobMove(q, delta); });
        rack::widget::Widget::DragEndEvent end;
        end.button = GLFW_MOUSE_BUTTON_LEFT;
        knob->onDragEnd(end);
    };
    const std::string moveName = rack::string::translate("Knob.history.move");
    std::unique_ptr<Knob> step = knobFor(K::Step);
    rack::engine::ParamQuantity* q = step->getParamQuantity();
    checkNoStep([&] { drag(step.get(), 4, 0.01f); }, "a drag of STEP 0.48 of a 12-EDO step");
    check(q->getValue() == 0.f, "a drag of STEP 0.48 of a step leaves it on 0");
    checkOneStep(m, moveName, [&] { drag(step.get(), 5, 0.01f); }, "a drag of STEP 0.6 of a step");
    check(q->getValue() == 1.f / 12.f && q->getDisplayValue() == 1.f, "a drag of STEP 0.6 of a step lands it on +1 step");
    drag(step.get(), 30, 0.01f);
    check(q->getValue() == 5.f / 12.f && q->getDisplayValue() == 5.f, "a drag of STEP 3.6 steps on lands it on +5 steps");
    // Scroll ticks of 0.36 of a step: the first leaves STEP on +5, and the second, 0.72 of a step in all, lands it on +6
    step->landingMove.move(q, [q] { rackKnobMove(q, 0.03f); });
    const float afterOne = q->getValue();
    step->landingMove.move(q, [q] { rackKnobMove(q, 0.03f); });
    check(afterOne == 5.f / 12.f && q->getValue() == 6.f / 12.f, "two scroll ticks of 0.36 of a step add up to land STEP on +6 steps");
    q->setValue(0.f);
    step->landingMove.move(q, [q] { rackKnobMove(q, 0.03f); });
    check(q->getValue() == 0.f, "a scroll tick after STEP is set to 0 elsewhere moves it from 0, and leaves it there");
    step->landingMove.stop();
    q->setValue(5.f / 12.f);
    const hi::music::NonOctavePreset& bp = nonOctavePreset("Bohlen-Pierce");
    m->tuning.changeTuning(hi::dsp::kTuningNonOctave, bp.steps, bp.periodOct);
    check(q->getValue() == 5.f / 12.f, "a change to Bohlen-Pierce leaves STEP where it is");
    drag(step.get(), 1, 0.001f);
    check(q->getValue() == 5.f / 13.f && q->getDisplayValue() == 5.f, "STEP's next drag lands it on Bohlen-Pierce's nearest step, +5");

    std::unique_ptr<Knob> depth = knobFor(K::Depth);
    rack::engine::ParamQuantity* d = depth->getParamQuantity();
    const float cents = d->getValue();
    drag(depth.get(), 3, 0.01f);
    check(std::fabs(d->getValue() - (cents + 0.03f)) < 1e-6f, "in cents, a drag moves DEPTH smoothly");
    m->settings.channels[0].depthInSteps = true;
    d->setValue(hi::dsp::depthStepsTurn(0.75f));
    checkOneStep(m, moveName, [&] { drag(depth.get(), 3, 0.01f); }, "a drag of DEPTH in steps");
    check(d->getValue() == hi::dsp::depthStepsTurn(0.875f) && d->getDisplayValue() == 0.875f,
          "a drag of DEPTH in steps 0.72 of an eighth step from 0.75 lands it on 0.875 steps");
    step.reset();
    depth.reset();
    removeModule(m);

    // CV of 0.6 of a step on STEP, and of 0.6 of an eighth step on DEPTH in steps, as each ring draws it
    H h;
    h.m->settings.channels[1].depthInSteps = true;
    h.knob(1, K::Depth, hi::dsp::depthStepsTurn(0.75f));
    h.knob(2, K::Depth, hi::dsp::depthStepsTurn(0.75f));
    for (int c : {0, 1, 2}) h.plugMod(c, PolyQuanta::kBlockKnobs);
    h.playMod(0, K::Step, 0.25f);   // 0.05 of a period, STEP's 0.2 a volt
    h.playMod(1, K::Depth, 0.25f);  // 0.025 of DEPTH's turn, its 0.1 a volt, 0.6 of an eighth step's 1/24
    h.playMod(2, K::Depth, 0.25f);
    h.step();
    std::unique_ptr<hi::ui::layout::KnobRing> stepRing(polyQuantaRing(ringItem(knobId(0, K::Step)), h.m));
    std::unique_ptr<hi::ui::layout::KnobRing> stepsRing(polyQuantaRing(ringItem(knobId(1, K::Depth)), h.m));
    std::unique_ptr<hi::ui::layout::KnobRing> centsRing(polyQuantaRing(ringItem(knobId(2, K::Depth)), h.m));
    check(std::fabs(stepRing->cvArc().to - (1.f / 12.f + 1.f) / 2.f) < 1e-5f,   // on STEP's travel, -1 to 1
          rack::string::f("STEP's CV arc ends on +1 step, the step its CV of 0.6 of a step plays, not at %.4f", stepRing->cvArc().to));
    check(std::fabs(stepsRing->cvArc().to - hi::dsp::depthStepsTurn(0.875f)) < 1e-5f,
          rack::string::f("DEPTH in steps' CV arc ends on 0.875 steps, the eighth step it plays, not at %.4f", stepsRing->cvArc().to));
    check(std::fabs(centsRing->cvArc().to - (hi::dsp::depthStepsTurn(0.75f) + 0.025f)) < 1e-5f,
          "DEPTH in cents' CV arc ends where its CV moves it");
}

// Each ring's lit parts through process() (Knob rings in docs/design.md): its channel's color from the knob's zero to
// its setting, and its CV color over the stretch CV moves it, each part of the strip lit once, so CV toward the zero
// cuts the setting's light short and CV past it lights only the CV's; with no MOD jack patched, the setting's light
// alone; on a channel whose two colors are the same, whichever they are, its color from the zero to where CV moves the
// knob; and White no different from the other colors. A CV color of Match channel follows its channel's color, so the
// ring stays one arc once the color is picked again, where a CV color picked the same as it splits. A channel whose two
// picks are a new module's, Match global, lights one arc in the display color, and two once the display's CV is
// Reverse. In the module browser a ring lights nothing. Each
// channel has a pair of colors of its own, so a ring fed another channel's, or its two colors swapped, shows. The core tests check the rule itself (hi::ui::stripLights), and this that the
// rings feed it their channel's colors and the CV process() plays.
void checkRingLights() {
    using namespace hi::ui::layout;
    using hi::ui::LitColor;
    typedef PolyQuanta P;
    H h;
    // Each case on a channel of its own in its color and the CV color its CV arc lights in, its CV color Match channel
    // if `match`, its knob set to `value`, and its MOD's voice for that knob at `volts`, with the setting's and the CV's
    // lights then, and with no CV the setting's light alone
    const struct { const char* name; int c, k; LitColor color, cv; bool match; float value, volts; float settingFrom, settingTo, cvFrom, cvTo; } cases[] = {
        {"STRENGTH at 50% raised by CV", 0, K::Strength, LitColor::Orange, LitColor::Yellow, false, 0.5f, 2.5f, 0.f, 0.5f, 0.5f, 0.75f},
        {"STRENGTH at 90% lowered by CV", 1, K::Strength, LitColor::Green, LitColor::Blue, false, 0.9f, -5.f, 0.f, 0.4f, 0.9f, 0.4f},
        {"DETUNE at -50 cents moved past 0 by CV", 2, K::Detune, LitColor::Red, LitColor::Indigo, false, -50.f, 5.f, 0.5f, 0.5f, 0.25f, 0.75f},
        {"OCTAVE at +2 raised with both colors White", 3, K::Octave, LitColor::White, LitColor::White, false, 2.f, 2.f, 0.5f, 0.9f, 0.9f, 0.9f},
        {"OCTAVE at +2 moved past 0 with both colors Violet", 4, K::Octave, LitColor::Violet, LitColor::Violet, false, 2.f, -5.f, 0.5f, 0.2f, 0.2f, 0.2f},
        {"STRENGTH at 50% raised by CV on a White channel", 5, K::Strength, LitColor::White, LitColor::Orange, false, 0.5f, 2.5f, 0.f, 0.5f, 0.5f, 0.75f},
        {"OCTAVE at +2 lowered by CV with both colors Green", 6, K::Octave, LitColor::Green, LitColor::Green, false, 2.f, -1.f, 0.5f, 0.6f, 0.6f, 0.6f},
        {"STRENGTH at 50% raised by CV with its CV color Match channel", 7, K::Strength, LitColor::Orange, LitColor::Orange, true, 0.5f, 2.5f, 0.f, 0.75f, 0.75f, 0.75f},
    };
    auto same = [](const hi::ui::StripArc& a, float from, float to) {
        return (a.empty() && from == to) || (std::fabs(a.from - from) < 1e-5f && std::fabs(a.to - to) < 1e-5f);
    };
    std::vector<std::unique_ptr<KnobRing>> rings;
    for (const auto& k : cases) {
        h.m->displayColors.colors[k.c] = hi::ui::pickOf(k.color);
        h.m->displayColors.cvColors[k.c] = k.match ? hi::ui::ColorPick::MatchChannel : hi::ui::pickOf(k.cv);
        h.knob(k.c, k.k, k.value);
        rings.emplace_back(polyQuantaRing(ringItem(knobId(k.c, k.k)), h.m));
    }
    h.step();
    for (size_t i = 0; i < rings.size(); ++i) {
        const auto& k = cases[i];
        const hi::ui::StripLights lit = rings[i]->lights();
        const float setting = rings[i]->settingArc().to, zero = rings[i]->zero();
        check(rings[i]->litColor() == k.color && rings[i]->cvLitColor() == k.cv,
              rack::string::f("%s's ring is lit in its channel's color, %s, and CV color, %s", k.name, hi::ui::litColorName(k.color), hi::ui::litColorName(k.cv)));
        check(same(lit.setting, zero, setting) && lit.cv.empty(),
              rack::string::f("%s's ring lights its color from %.2f to %.2f alone with no MOD jack patched, not %.2f to %.2f and its CV color %.2f to %.2f",
                              k.name, zero, setting, lit.setting.from, lit.setting.to, lit.cv.from, lit.cv.to));
    }
    for (const auto& k : cases) {
        h.plugMod(k.c, P::kBlockKnobs);
        h.playMod(k.c, k.k, k.volts);
    }
    h.step();
    for (size_t i = 0; i < rings.size(); ++i) {
        const auto& k = cases[i];
        const hi::ui::StripLights lit = rings[i]->lights();
        check(same(lit.setting, k.settingFrom, k.settingTo) && same(lit.cv, k.cvFrom, k.cvTo),
              rack::string::f("%s's ring lights its color from %.2f to %.2f and its CV color from %.2f to %.2f, not %.2f to %.2f and %.2f to %.2f",
                              k.name, k.settingFrom, k.settingTo, k.cvFrom, k.cvTo, lit.setting.from, lit.setting.to, lit.cv.from, lit.cv.to));
    }
    // A pick of the channel's CV color shows at once: channel 1's ring, its CV color picked Orange, its color, lights
    // Orange to where CV moves it
    h.m->displayColors.cvColors[0] = hi::ui::pickOf(LitColor::Orange);
    const hi::ui::StripLights picked = rings[0]->lights();
    check(same(picked.setting, 0.f, 0.75f) && picked.cv.empty(), "channel 1's ring, once its CV color is picked the same as its color, lights its color from 0 to 0.75");
    // Match channel follows the channel's color, where a CV color picked the same doesn't: channel 8's ring, its CV
    // color Match channel, and channel 1's, its CV color Orange, each on an Orange channel lit one arc, once both
    // channels are Red
    h.m->displayColors.colors[0] = h.m->displayColors.colors[7] = hi::ui::pickOf(LitColor::Red);
    const hi::ui::StripLights matched = rings[7]->lights(), split = rings[0]->lights();
    check(rings[7]->cvLitColor() == LitColor::Red && same(matched.setting, 0.f, 0.75f) && matched.cv.empty(),
          "channel 8's ring, its CV color Match channel, lights Red alone from 0 to 0.75 once its color is picked Red");
    check(rings[0]->cvLitColor() == LitColor::Orange && same(split.setting, 0.f, 0.5f) && same(split.cv, 0.5f, 0.75f),
          "channel 1's ring, its CV color Orange, lights Red from 0 to 0.5 and Orange from 0.5 to 0.75 once its color is picked Red");
    // A new module's picks: channel 6, both its picks back on Match global, lights the display color, Orange, alone to
    // where CV moves it, and once the display's CV is Reverse, Orange to its setting and channel 3's Red over its CV
    h.m->displayColors.colors[5] = h.m->displayColors.cvColors[5] = hi::ui::ColorPick::MatchGlobal;
    const hi::ui::StripLights fresh = rings[5]->lights();
    check(rings[5]->litColor() == LitColor::Orange && rings[5]->cvLitColor() == LitColor::Orange && same(fresh.setting, 0.f, 0.75f) && fresh.cv.empty(),
          "channel 6's ring, both its picks Match global, lights the display color, Orange, alone from 0 to 0.75");
    h.m->displayColors.global.cv = hi::ui::ColorPick::Reverse;
    const hi::ui::StripLights reversed = rings[5]->lights();
    check(rings[5]->cvLitColor() == LitColor::Red && same(reversed.setting, 0.f, 0.5f) && same(reversed.cv, 0.5f, 0.75f),
          "channel 6's ring, its CV color Match global, lights Orange from 0 to 0.5 and channel 3's Red from 0.5 to 0.75 once the display's CV is Reverse");
    for (const auto& k : cases) h.plugMod(k.c, 0);
    std::unique_ptr<KnobRing> browser(polyQuantaRing(ringItem(knobId(0, K::Strength)), nullptr));
    const hi::ui::StripLights none = browser->lights();
    check(browser->litColor() == LitColor::Orange && browser->cvLitColor() == LitColor::Orange && none.setting.empty() && none.cv.empty(),
          "a ring of channel 1 in the module browser lights nothing, and is a new module's, Orange with an Orange CV color");
}

// MOD 1-8 and MOD ALL through process() (MOD inputs in docs/design.md): a 16-voice cable into MOD 3 moves each of
// channel 3's knobs, voice k knob k, a tenth of its travel a volt and stopping at its ends, and no other channel's; a
// 3-voice cable moves only its first 3 knobs, whatever its higher voices hold; a mono cable into MOD 5 moves only
// channel 5's STEP, a period at +5 V, which plays an octave up, and into MOD ALL every channel's STEP, adding to MOD 5's.
// Modulation leaves every knob's value and the saved patch at their base, and with every MOD jack pulled the engine
// plays the knobs as they are, and every output returns to what it played before.
void checkModInputs() {
    typedef PolyQuanta P;
    H h;
    h.noSlew();
    for (int c = 0; c < P::kChannels; ++c) h.m->inputs[P::POLY_INPUT].setVoltage(0.f, c);
    h.step();
    float unmodulated[P::kChannels];
    for (int c = 0; c < P::kChannels; ++c) unmodulated[c] = h.outJack(c);
    json_t* before = h.m->dataToJson();
    float params[P::kChannels][P::kBlockKnobs];
    for (int c = 0; c < P::kChannels; ++c) for (int k = 0; k < P::kBlockKnobs; ++k) params[c][k] = h.knob(c, k);
    // Knob k of channel c as `volts` of CV moves it from its value, by its range as the module registers it
    auto moved = [&h](int c, int k, float volts) {
        rack::engine::ParamQuantity* q = h.m->paramQuantities[(size_t)knobId(c, k)];
        const float lo = q->getMinValue(), hi = q->getMaxValue();
        const float v = std::min(std::max(q->getValue() + volts * (hi - lo) / 10.f, lo), hi);
        return q->snapEnabled ? std::round(v) : v;
    };
    // Whether every knob of every channel plays as `want` gives it, within float rounding
    auto plays = [&h](const std::function<float(int, int)>& want, const std::string& what) {
        bool same = h.m->engine.modulated();
        std::string first;
        for (int c = 0; c < P::kChannels; ++c) for (int k = 0; k < P::kBlockKnobs; ++k) {
            const float got = h.m->engine.playedKnob(c, k), w = want(c, k);
            if (std::fabs(got - w) > 1e-5f * std::max(1.f, std::fabs(w))) {
                if (same) first = rack::string::f(": channel %d's knob %d plays %g, not %g", c + 1, k + 1, got, w);
                same = false;
            }
        }
        check(same, what + first);
    };
    h.plugMod(2, P::kBlockKnobs);
    for (int k = 0; k < P::kBlockKnobs; ++k) h.playMod(2, k, k % 2 ? -3.f : 1.f);
    h.step();
    plays([&](int c, int k) { return c == 2 ? moved(c, k, k % 2 ? -3.f : 1.f) : h.knob(c, k); },
          "a 16-voice cable into MOD 3 moves each of channel 3's knobs by its voice, and no other channel's");
    h.plugMod(2, 3);
    h.step();
    plays([&](int c, int k) { return c == 2 && k < 3 ? moved(c, k, k % 2 ? -3.f : 1.f) : h.knob(c, k); },
          "a 3-voice cable into MOD 3 moves only its first 3 knobs, whatever its higher voices hold");
    h.plugMod(2, 0);
    h.plugMod(4, 1);
    h.playMod(4, 0, 5.f);
    h.step();
    plays([&](int c, int k) { return c == 4 && k == K::Step ? moved(c, k, 5.f) : h.knob(c, k); },
          "a mono cable into MOD 5 moves only channel 5's STEP");
    for (int i = 0; i < 4; ++i) h.step();
    check(std::fabs(h.outJack(4) - 1.f) < 1e-6f && std::fabs(h.outJack(3)) < 1e-6f,
          rack::string::f("MOD 5 at +5 V plays channel 5 a period up, %g V, and channel 4 at 0 V, %g V", h.outJack(4), h.outJack(3)));
    h.plugMod(P::kChannels, 1);
    h.playMod(P::kChannels, 0, -2.5f);
    h.step();
    plays([&](int c, int k) { return k == K::Step ? moved(c, k, c == 4 ? 2.5f : -2.5f) : h.knob(c, k); },
          "a mono cable into MOD ALL moves every channel's STEP, adding to MOD 5's on channel 5");
    bool base = true;
    for (int c = 0; c < P::kChannels; ++c) for (int k = 0; k < P::kBlockKnobs; ++k) base = base && h.knob(c, k) == params[c][k];
    json_t* during = h.m->dataToJson();
    check(base && json_equal(before, during), "modulation leaves every knob's value and the saved patch at their base");
    json_decref(during);
    json_decref(before);
    h.plugMod(4, 0);
    h.plugMod(P::kChannels, 0);
    for (int i = 0; i < 5; ++i) h.step();
    bool returned = true;
    for (int c = 0; c < P::kChannels; ++c) returned = returned && h.outJack(c) == unmodulated[c];
    check(!h.m->engine.modulated() && returned,
          rack::string::f("with every MOD jack pulled, the engine plays the knobs as they are, and channel 5 returns to "
                          "%g V, playing %g V", unmodulated[4], h.outJack(4)));
}

// The global strip's sizes (Global strip in docs/design.md): TUNING, ROOT and SCALE are each exactly as wide as the
// widest value they show, as Rack draws it (textWidthMM), plus their padding, so none is cut short with "…" and none
// has room to spare: the TUNING box's every EDO, non-octave preset and built-in unequal tuning, the ROOT box's every root
// of each on every reference pitch, and the SCALE box's every preset scale of each, read through the boxes' own items
// (globalStripItem), with every label of a MOS detection can find, of 2 to 24 notes of any generator in 2 to 120 steps
// (hi::music::mos::mosLabel), which the SCALE box shows for a custom scale, between its arrows (kStripPadX). The boxes
// are parts of the global strip's display, which takes the place a section had, a strip box's height and kPad above and
// below it, from kBandInset down, and each box is the display's height, the boxes kStripBoxGap apart, and PRESET takes
// the display's width left over, with room for "SELECT PRESET". The arrows at the display's ends, the first box's left
// and the last box's right, sit the panel's display margin in from the inside of its border (kDisplayMargin, Lit
// displays), as a channel display's text does, and a lit divider sits in each gap between two boxes, centred between
// the one's right arrow and the next one's left, centred on them, its ends 2 px at Rack's 100% from the inside of the
// display's border, and as thick as the boxes' text's strokes, and nowhere else.
void checkStripBoxWidths() {
    using namespace hi::ui::layout;
    const Table t = polyQuantaLayout();
    float room[kGlobalStripBoxes] = {}, px[kGlobalStripBoxes] = {};
    for (const Item& it : t)
        if (it.kind == Kind::MenuBox && it.id >= 0 && it.id < kGlobalStripBoxes) { room[it.id] = it.w - 2.f * pqlayout::kStripPadX; px[it.id] = it.textPx; }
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
        for (const hi::music::ReferenceStandard& standard : hi::music::referenceStandards()) {
            m->tuning.setReference(standard.pitch);
            rack::ui::Menu* rootRows = root->createChildMenu();
            for (const std::string& row : rowsOf(rootRows)) see(kRootBox, row);
            delete rootRows;
        }
        m->tuning.setReference(hi::dsp::ReferencePitch());
        const hi::music::scale::PresetScales presets = m->tuning.presetScales();
        for (int i = 0; i < presets.count; ++i) {
            m->tuning.pickPreset(i);
            see(kScaleBox, scale->getRightText());
        }
    };
    for (int e = 1; e <= 120; ++e) { m->tuning.changeTuning(hi::dsp::kTuningEdo, e, 1.f); seeTuning(); }
    for (const hi::music::NonOctavePreset& p : hi::music::nonOctavePresets()) { m->tuning.changeTuning(hi::dsp::kTuningNonOctave, p.steps, p.periodOct); seeTuning(); }
    for (const hi::dsp::UnequalTuning* u : hi::music::unequalPresets()) { m->tuning.changeToUnequal(*u); seeTuning(); }
    // Every MOS detection can find, each mode of its scale as detection names it
    for (int N = 2; N <= 120; ++N)
        for (int g = 1; g < N; ++g)
            for (int notes = 2; notes <= 24; ++notes) {
                if (N / hi::music::mos::gcdInt(g, N) <= notes || !hi::music::mos::isMOS(N, g, notes)) continue;
                std::vector<int> chain;
                for (int j = 0; j < notes; ++j) chain.push_back((int)(((long long)j * g) % N));
                std::sort(chain.begin(), chain.end());
                hi::music::mos::MosMode found;
                if (!hi::music::mos::findMOS(hi::music::mask::fromSteps(chain, N), N, found)) continue;
                for (const hi::music::mos::Mode& mode : hi::music::mos::modesOf(found.scale, N)) {
                    found.mode = mode;
                    see(kScaleBox, hi::music::mos::mosLabel(found, N));
                }
            }
    see(kPresetBox, pqlayout::kPresetPrompt);
    for (int b = 0; b < kGlobalStripBoxes; ++b) {
        const float need = textWidthMM(widest[b], px[b]);
        check(!widest[b].empty() && (b == kPresetBox ? need <= room[b] + 1e-4f : std::fabs(need - room[b]) < 1e-4f),
              rack::string::f("the global strip's box %d is as wide as its widest value, \"%s\", %.2f mm wide, in %.2f mm", b,
                              widest[b].c_str(), need, room[b]));
    }
    // The display, a section's place, and the boxes in it, in the strip's order, each its height, kStripBoxGap apart,
    // from its left edge to its right
    std::vector<const Item*> row;
    const Item* display = nullptr;
    for (const Item& it : t)
        if (it.kind == Kind::MenuBox) row.push_back(&it);
    std::sort(row.begin(), row.end(), [](const Item* a, const Item* b) { return a->x < b->x; });
    if (!row.empty() && row.front()->frame >= 0) display = &t[(size_t)row.front()->frame];
    const bool isDisplay = display && display->kind == Kind::Display && display->id < 0;
    check(isDisplay && std::fabs(display->top() - pqlayout::kBandInset) < 1e-4f &&
              std::fabs(display->h - (pqlayout::kStripBoxH + 2.f * pqlayout::kPad)) < 1e-4f,
          "the global strip's boxes sit in its display, which takes a section's place, a strip box's height and kPad above and below it");
    bool parts = row.size() == (size_t)kGlobalStripBoxes && isDisplay;
    for (size_t i = 0; parts && i < row.size(); ++i)
        parts = row[i]->frame == row.front()->frame && std::fabs(row[i]->top() - display->top()) < 1e-4f &&
                std::fabs(row[i]->bottom() - display->bottom()) < 1e-4f &&
                (i + 1 == row.size() || std::fabs(row[i + 1]->left() - row[i]->right() - pqlayout::kStripBoxGap) < 1e-3f);
    check(parts, "the global strip's boxes are each its display's height, kStripBoxGap apart");
    // Each box's arrows, by its place in the strip
    const Item* leftArrow[kGlobalStripBoxes] = {};
    const Item* rightArrow[kGlobalStripBoxes] = {};
    for (const Item& it : t)
        if (it.kind == Kind::Arrow && it.box >= 0 && it.box < kGlobalStripBoxes) (it.id == kArrowLeft ? leftArrow : rightArrow)[it.box] = &it;
    const float inside = kOutlineMM * 0.5f + pqlayout::kDisplayMargin;
    check(isDisplay && row.size() == (size_t)kGlobalStripBoxes && leftArrow[row.front()->id] && rightArrow[row.back()->id] &&
              std::fabs(leftArrow[row.front()->id]->left() - (display->left() + inside)) < 1e-4f &&
              std::fabs(rightArrow[row.back()->id]->right() - (display->right() - inside)) < 1e-4f,
          rack::string::f("the arrows at the global strip's ends sit the display's margin, %.3f mm, in from the inside of its border",
                          pqlayout::kDisplayMargin));
    std::vector<const Item*> dividers;
    for (const Item& it : t)
        if (it.kind == Kind::LitDivider) dividers.push_back(&it);
    std::sort(dividers.begin(), dividers.end(), [](const Item* a, const Item* b) { return a->x < b->x; });
    bool between = isDisplay && dividers.size() + 1 == row.size();
    for (size_t i = 0; between && i < dividers.size(); ++i) {
        const Item& d = *dividers[i];
        const Item* after = rightArrow[row[i]->id];
        const Item* before = leftArrow[row[i + 1]->id];
        between = after && before && d.frame == row.front()->frame && d.id < 0 && std::fabs(d.x - (after->right() + before->left()) * 0.5f) < 1e-4f &&
                  std::fabs(d.y - after->y) < 1e-4f && std::fabs(d.y - before->y) < 1e-4f &&
                  std::fabs(rack::mm2px(d.top() - (display->top() + kOutlineMM * 0.5f)) - 2.f) < 1e-3f &&
                  std::fabs(rack::mm2px(display->bottom() - kOutlineMM * 0.5f - d.bottom()) - 2.f) < 1e-3f &&
                  std::fabs(d.w - strokeWidthMM(row[i]->textPx)) < 1e-4f;
    }
    check(between, "a lit divider sits in each gap between the global strip's boxes, centred between their arrows and on them, its ends "
                   "2 px from the inside of the display's border, and as thick as the boxes' text's strokes, and nowhere else");
    delete m;
}

// The global strip's boxes, built from the table as the widget builds them (polyQuantaStripBox, Global strip): the
// PRESET box shows its prompt until a preset is picked, the TUNING, ROOT and SCALE boxes show the values of the Tuning,
// Root and Scale items, and a click on each opens its item's submenu as a menu of its own (SourcedMenu). A pick
// from the TUNING box's menu plays the tuning as one undo step, named after the item and the rows picked, and the box's
// value follows it, as the ROOT box's follows a root picked from its menu. In the module browser, which has no module,
// the boxes show a new module's values and a click opens nothing.
void checkStripBoxes() {
    using namespace hi::ui::layout;
    PolyQuanta* m = addedModule();
    const Table t = polyQuantaLayout();
    std::unique_ptr<hi::dsp::TuningModel> unused, browserTuning;
    const std::shared_ptr<hi::ui::PresetView> presets = polyQuantaPresetView(m), browserPresets = polyQuantaPresetView(nullptr);
    std::unique_ptr<MenuBox> boxes[kGlobalStripBoxes], browserBoxes[kGlobalStripBoxes];
    for (const Item& it : t) {
        if (it.kind != Kind::MenuBox || it.id < 0 || it.id >= kGlobalStripBoxes) continue;
        boxes[it.id].reset(polyQuantaStripBox(it, bandPlace(t, it), m, unused, presets));
        browserBoxes[it.id].reset(polyQuantaStripBox(it, bandPlace(t, it), nullptr, browserTuning, browserPresets));
    }
    bool all = true;
    for (int b = 0; b < kGlobalStripBoxes; ++b) all = all && boxes[b] && browserBoxes[b];
    check(all, "the table has each of the global strip's boxes");
    if (!all) { removeModule(m); return; }
    check(!unused, "a module's boxes show its own tuning, holding none for the module browser");

    check(boxes[kPresetBox]->value() == pqlayout::kPresetPrompt && browserBoxes[kPresetBox]->value() == pqlayout::kPresetPrompt,
          "the PRESET box shows its prompt");
    {
        SceneStandIn scene;
        hi::ui::menu::SourcedMenu* opened[kGlobalStripBoxes] = {};
        std::unique_ptr<hi::ui::menu::StayOpenItem> items[kGlobalStripBoxes];
        for (int b : {kPresetBox, kTuningBox, kRootBox, kScaleBox}) {
            {
                hi::ui::menu::ModuleScope owner(m);
                items[b].reset(globalStripItem(b, m->tuning, m));
            }
            const std::string name = items[b]->getText();
            if (b != kPresetBox)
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
            hi::ui::menu::StayOpenItem* two = itemNamed(opened[kRootBox], hi::music::rootLabel(2, m->tuning.settings(), m->tuning.latest()));
            if (two) click(two);
            check(two && m->tuning.settings().rootNote == 2 && boxes[kRootBox]->value() == two->getText(),
                  "picking root 2 from the ROOT box plays it, and the box shows it, not " + boxes[kRootBox]->value());
        }
        for (int b : {kPresetBox, kTuningBox, kRootBox, kScaleBox}) if (opened[b]) opened[b]->setChildMenu(nullptr);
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
    hi::ui::menu::StayOpenItem* two = itemNamed(root, hi::music::rootLabel(2, m->tuning.settings(), m->tuning.latest()));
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
    hi::ui::layout::MenuBox box(at, hi::ui::layout::spanPlace(at), pqlayout::kBoxPadX);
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

// The PRESET box's menu for module `m`, as a click on its box opens it (globalStripItem), read from the preset folders
// now.
rack::ui::Menu* presetMenu(PolyQuanta* m) {
    hi::ui::menu::ModuleScope owner(m);
    std::unique_ptr<hi::ui::menu::StayOpenItem> item(globalStripItem(kPresetBox, m->tuning, m));
    return item->createChildMenu();
}

// A menu's labels, in order.
std::vector<std::string> labelsOf(rack::ui::Menu* menu) {
    std::vector<std::string> out;
    for (rack::widget::Widget* w : menu->children)
        if (auto* label = dynamic_cast<rack::ui::MenuLabel*>(w)) out.push_back(label->text);
    return out;
}

// The menu's item of Rack's own, which closes the menu, whose text is `text`.
rack::ui::MenuItem* racksItemNamed(rack::ui::Menu* menu, const std::string& text) {
    for (rack::widget::Widget* w : menu->children)
        if (auto* item = dynamic_cast<rack::ui::MenuItem*>(w))
            if (!dynamic_cast<hi::ui::menu::StayOpenItem*>(item) && item->text == text) return item;
    return nullptr;
}

// The file at `path` as JSON, or nullptr.
json_t* readJson(const std::string& path) {
    json_error_t error;
    return json_load_file(path.c_str(), 0, &error);
}

// The arrow of global strip box `box` pointing `direction`, 1 for ▶ and -1 for ◀, built from the table as the widget
// builds it (polyQuantaArrow), with `presets` for the PRESET box's.
hi::ui::layout::ArrowButton* stripArrow(PolyQuanta* m, int box, int direction, const std::shared_ptr<hi::ui::PresetView>& presets) {
    const hi::ui::layout::Table t = polyQuantaLayout();
    for (const hi::ui::layout::Item& it : t)
        if (it.kind == hi::ui::layout::Kind::Arrow && it.box == box && it.id == (direction > 0 ? hi::ui::layout::kArrowRight : hi::ui::layout::kArrowLeft))
            return polyQuantaArrow(it, hi::ui::layout::bandPlace(t, it), m, presets);
    return nullptr;
}

// A press of `button` on `arrow`, as Rack sends it, returning whether the arrow took it.
bool pressArrow(hi::ui::layout::ArrowButton* arrow, int button = GLFW_MOUSE_BUTTON_LEFT) {
    rack::widget::EventContext context;
    rack::widget::Widget::ButtonEvent e;
    e.context = &context;
    e.button = button; e.action = GLFW_PRESS; e.mods = 0;
    e.pos = arrow->box.size.div(2.f);
    arrow->onButton(e);
    return context.target == arrow;
}

// The leaf rows of `menu` and of every submenu it opens, by their undo steps' names, each submenu kept in `made` to
// delete.
void rowsByStep(rack::ui::Menu* menu, std::map<std::string, hi::ui::menu::StayOpenItem*>& rows, std::vector<rack::ui::Menu*>& made) {
    for (hi::ui::menu::StayOpenItem* item : itemsOf(menu)) {
        if (item->buildSubmenu) {
            rack::ui::Menu* sub = item->createChildMenu();
            if (!sub) continue;
            made.push_back(sub);
            rowsByStep(sub, rows, made);
        } else if (item->action) {
            rows[item->stepName()] = item;
        }
    }
}

// Whether two modules play the same tuning, root and scale, by what their patches save of them.
bool sameTuning(PolyQuanta* a, PolyQuanta* b) {
    json_t* ja = json_object();
    json_t* jb = json_object();
    hi::dsp::tuningToJson(ja, a->tuning.settings());
    hi::dsp::tuningToJson(jb, b->tuning.settings());
    const bool same = json_equal(ja, jb);
    json_decref(ja);
    json_decref(jb);
    return same;
}

// That a click on the arrow of strip box `box` pointing `direction` on module `a` does what picking its row of the box's
// menu does on module `b`, which plays the same tuning, root and scale first: one step, named as a row of the menu,
// whose click then leaves `b` playing what `a` does (Strip arrows). Names the arrow's step `where`.
void checkArrowMatchesRow(PolyQuanta* a, PolyQuanta* b, int box, int direction, const std::string& where) {
    freshHistory();
    b->tuning.load(a->tuning.settings());
    std::unique_ptr<hi::ui::layout::ArrowButton> arrow(stripArrow(a, box, direction, polyQuantaPresetView(a)));
    if (!arrow) { check(false, where + ": the table has the arrow"); return; }
    check(arrow->isEnabled(), where + "'s arrow is enabled");
    const int done = stepsDone();
    pressArrow(arrow.get());
    check(stepsDone() == done + 1, where + " is one step, not " + std::to_string(stepsDone() - done));
    const std::string name = APP->history->getUndoName();
    std::unique_ptr<hi::ui::menu::StayOpenItem> item;
    {
        hi::ui::menu::ModuleScope owner(b);
        item.reset(globalStripItem(box, b->tuning, b));
    }
    rack::ui::Menu* menu = item->createChildMenu();
    std::map<std::string, hi::ui::menu::StayOpenItem*> rows;
    std::vector<rack::ui::Menu*> made;
    rowsByStep(menu, rows, made);
    auto row = rows.find(name);
    check(row != rows.end(), where + "'s step, \"" + name + "\", is named as a row of its box's menu");
    if (row != rows.end()) click(row->second);
    check(sameTuning(a, b), where + " plays what its row, \"" + name + "\", plays");
    for (rack::ui::Menu* sub : made) delete sub;
    delete menu;
}

// That the arrow of strip box `box` pointing `direction` on module `m` is greyed, with a reason as its tooltip, and a
// click on it changes nothing, naming it `where`.
void checkArrowGreyed(PolyQuanta* m, int box, int direction, const std::shared_ptr<hi::ui::PresetView>& presets, const std::string& where) {
    freshHistory();
    std::unique_ptr<hi::ui::layout::ArrowButton> arrow(stripArrow(m, box, direction, presets));
    if (!arrow) { check(false, where + ": the table has the arrow"); return; }
    check(!arrow->isEnabled() && arrow->reason && !arrow->reason().empty(), where + " is greyed, with a reason");
    checkNoStep([&arrow]{ pressArrow(arrow.get()); }, "a click on " + where);
}

// The TUNING, ROOT and SCALE boxes' arrows (Strip arrows): each click does what picking the next or previous row of
// its box's menu does, as one step named as that row, every list wrapping at its ends. TUNING's walk every stop of
// its list both ways, from 12-EDO back to it, and from an EDO off the list go to its neighbours on it. ROOT's walk
// 12-EDO's roots and wrap, and step 31-EDO's and an unequal tuning's. SCALE's walk 12-EDO's stops, its named scales and
// then its MOS modes, and wrap, and from a custom scale step from the one last picked. An arrow with nothing to step to
// is greyed with its reason, and a click on it does nothing: ROOT's in 1-EDO, SCALE's in 5-EDO, which offers no MOS
// scale, while its one named scale plays, but not once the scale is custom, and in a tuning with no named scale. 19-EDO's
// one named scale steps to its MOS modes.
void checkStripArrows() {
    PolyQuanta* a = addedModule();
    PolyQuanta* b = addedModule();
    const std::shared_ptr<hi::ui::PresetView> presets = polyQuantaPresetView(a);
    const int n = (int)hi::music::tuningStops().size();
    const int twelve = hi::music::tuningStopOf(a->tuning.settings());
    check(twelve >= 0, "12-EDO is one of TUNING's stops");
    for (int direction : {1, -1}) {
        for (int k = 1; k <= n; ++k) {
            checkArrowMatchesRow(a, b, kTuningBox, direction, rack::string::f("TUNING's %s from stop %d", direction > 0 ? "▶" : "◀", ((twelve + direction * (k - 1)) % n + n) % n));
            check(hi::music::tuningStopOf(a->tuning.settings()) == ((twelve + direction * k) % n + n) % n,
                  rack::string::f("TUNING's %s steps %d times to the stop %d along", direction > 0 ? "▶" : "◀", k, k));
        }
    }
    check(a->tuning.settings().tuningMode == hi::dsp::kTuningEdo && a->tuning.settings().edo == 12, "TUNING's arrows wrap back to 12-EDO each way");
    int offList = 0;
    for (int e = hi::music::edoQuickPicks().front().edo + 1; e <= 120 && !offList; ++e) {
        hi::dsp::TuningSettings t;
        t.edo = e;
        if (hi::music::tuningStopOf(t) < 0) offList = e;
    }
    for (int direction : {1, -1}) {
        a->tuning.changeTuning(hi::dsp::kTuningEdo, offList, 1.f);
        checkArrowMatchesRow(a, b, kTuningBox, direction, rack::string::f("TUNING's %s from %d-EDO, off the list", direction > 0 ? "▶" : "◀", offList));
        check(a->tuning.settings().tuningMode == hi::dsp::kTuningEdo && (direction > 0 ? a->tuning.settings().edo > offList : a->tuning.settings().edo < offList),
              rack::string::f("TUNING's %s from %d-EDO goes to the quick pick %s it", direction > 0 ? "▶" : "◀", offList, direction > 0 ? "above" : "below"));
    }

    a->tuning.changeTuning(hi::dsp::kTuningEdo, 12, 1.f);
    a->tuning.setRoot(0);
    for (int k = 1; k <= 12; ++k) checkArrowMatchesRow(a, b, kRootBox, 1, rack::string::f("ROOT's ▶ in 12-EDO, step %d", k));
    check(a->tuning.settings().rootNote == 0, "ROOT's ▶ walks 12-EDO's 12 roots back to the first");
    checkArrowMatchesRow(a, b, kRootBox, -1, "ROOT's ◀ from 12-EDO's first root");
    check(a->tuning.settings().rootNote == 11, "ROOT's ◀ from the first root wraps to the last");
    a->tuning.changeTuning(hi::dsp::kTuningEdo, 31, 1.f);
    a->tuning.setRoot(30);
    checkArrowMatchesRow(a, b, kRootBox, 1, "ROOT's ▶ from 31-EDO's last root");
    check(a->tuning.settings().rootNote == 0, "ROOT's ▶ from 31-EDO's last root wraps to the first");
    const hi::dsp::UnequalTuning* historical = hi::music::unequalPresets().back();
    a->tuning.changeToUnequal(*historical);
    checkArrowMatchesRow(a, b, kRootBox, 1, "ROOT's ▶ in " + historical->name);
    a->tuning.changeTuning(hi::dsp::kTuningEdo, 1, 1.f);
    for (int direction : {1, -1}) checkArrowGreyed(a, kRootBox, direction, presets, direction > 0 ? "ROOT's ▶ in 1-EDO" : "ROOT's ◀ in 1-EDO");

    a->tuning.changeTuning(hi::dsp::kTuningEdo, 12, 1.f);
    a->tuning.pickPreset(0);
    const int count = a->tuning.presetScales().count;
    const std::vector<hi::music::ScaleStop> twelveStops = hi::music::scaleStops(a->tuning);
    const int lap = (int)twelveStops.size();
    check(lap > count, "12-EDO's SCALE stops hold MOS modes after its named scales");
    for (int k = 1; k <= lap; ++k) {
        checkArrowMatchesRow(a, b, kScaleBox, 1, rack::string::f("SCALE's ▶ in 12-EDO, step %d", k));
        if (k == count)
            check(hi::music::scaleStopOf(a->tuning, twelveStops) == count && a->tuning.mos() && !a->tuning.playingPreset(),
                  "SCALE's ▶ from 12-EDO's last named scale plays its first MOS mode, which the box shows as a MOS");
    }
    check(a->tuning.settings().scaleIndex == 0 && a->tuning.playingPreset() == &a->tuning.presetScales().scales[0],
          "SCALE's ▶ walks 12-EDO's stops back to the first named scale");
    checkArrowMatchesRow(a, b, kScaleBox, -1, "SCALE's ◀ from 12-EDO's first named scale");
    check(hi::music::scaleStopOf(a->tuning, twelveStops) == lap - 1, "SCALE's ◀ from the first named scale wraps to the last MOS mode");
    a->tuning.pickPreset(3);
    std::vector<uint8_t> custom = a->tuning.settings().mask;
    custom[1] = custom[1] ? 0 : 1;
    a->tuning.setScaleMask(custom);
    check(a->tuning.playingPreset() == nullptr, "a degree toggled makes 12-EDO's scale custom");
    checkArrowMatchesRow(a, b, kScaleBox, 1, "SCALE's ▶ from a custom scale");
    check(a->tuning.settings().scaleIndex == 4, "SCALE's ▶ from a custom scale picks the named scale after the one last picked");
    a->tuning.changeTuning(hi::dsp::kTuningEdo, 19, 1.f);
    for (int direction : {1, -1}) {
        a->tuning.pickPreset(0);
        checkArrowMatchesRow(a, b, kScaleBox, direction, direction > 0 ? "SCALE's ▶ in 19-EDO playing its one named scale" : "SCALE's ◀ in 19-EDO playing its one named scale");
        check(a->tuning.mos() && !a->tuning.playingPreset(), rack::string::f("SCALE's %s from 19-EDO's one named scale goes to a MOS mode", direction > 0 ? "▶" : "◀"));
    }
    a->tuning.changeTuning(hi::dsp::kTuningEdo, 5, 1.f);
    a->tuning.pickPreset(0);
    for (int direction : {1, -1}) checkArrowGreyed(a, kScaleBox, direction, presets, direction > 0 ? "SCALE's ▶ in 5-EDO playing its one named scale" : "SCALE's ◀ in 5-EDO playing its one named scale");
    std::vector<uint8_t> custom5 = a->tuning.settings().mask;
    custom5[1] = custom5[1] ? 0 : 1;
    a->tuning.setScaleMask(custom5);
    checkArrowMatchesRow(a, b, kScaleBox, 1, "SCALE's ▶ in 5-EDO from a custom scale");
    const hi::dsp::UnequalTuning* otonal = hi::music::findUnequalPreset("Otonal 8–16");
    if (otonal) {
        a->tuning.changeToUnequal(*otonal);
        for (int direction : {1, -1}) checkArrowGreyed(a, kScaleBox, direction, presets, direction > 0 ? "SCALE's ▶ in Otonal 8–16" : "SCALE's ◀ in Otonal 8–16");
    }
    removeModule(a);
    removeModule(b);
}

// An arrow's own clicks, tooltip and light (hi::ui::layout::ArrowButton): a left click steps its box while it's enabled
// and does nothing while it's greyed, never reaching the module either way, and a right click goes on to the module.
// Hovered while greyed, it shows its reason as a tooltip in Rack's scene, until the mouse leaves; hovered while enabled,
// none. It's lit in its box's display color, Orange with none, as in the module browser, at its rest level, brighter
// under the mouse and dimmer while greyed, hovered or not (Global strip in docs/design.md).
void checkArrowButton() {
    hi::ui::layout::Item at;
    at.kind = hi::ui::layout::Kind::Arrow;
    at.id = hi::ui::layout::kArrowRight;
    at.x = 20.f; at.y = 5.f; at.w = 1.8f; at.h = 2.4f;
    hi::ui::layout::ArrowButton arrow(at, hi::ui::layout::spanPlace(at));
    bool enabled = true;
    int steps = 0;
    arrow.enabled = [&enabled]{ return enabled; };
    arrow.reason = []{ return std::string("reason"); };
    arrow.stepBox = [&steps]{ ++steps; };
    check(pressArrow(&arrow) && steps == 1, "a left click on an enabled arrow steps its box and goes no further");
    check(!pressArrow(&arrow, GLFW_MOUSE_BUTTON_RIGHT) && steps == 1, "a right click on an arrow goes on to the module");
    enabled = false;
    check(pressArrow(&arrow) && steps == 1, "a left click on a greyed arrow does nothing and goes no further");
    SceneStandIn scene;
    auto tooltips = [&scene]{
        std::vector<std::string> out;
        for (rack::widget::Widget* w : scene.widget->children)
            if (auto* tip = dynamic_cast<rack::ui::Tooltip*>(w)) out.push_back(tip->text);
        return out;
    };
    rack::widget::Widget::EnterEvent enter;
    arrow.onEnter(enter);
    arrow.step();
    check(tooltips() == std::vector<std::string>{"reason"}, "a greyed arrow hovered shows its reason as a tooltip");
    rack::widget::Widget::LeaveEvent leave;
    arrow.onLeave(leave);
    check(tooltips().empty(), "the tooltip goes once the mouse leaves the arrow");
    enabled = true;
    arrow.onEnter(enter);
    arrow.step();
    check(tooltips().empty(), "an enabled arrow hovered shows no tooltip");
    arrow.onLeave(leave);

    using namespace hi::ui::layout;
    auto same = [](NVGcolor a, NVGcolor b) { return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a; };
    check(kGreyedArrowLevel < kRestArrowLevel && kRestArrowLevel < kHoverArrowLevel && kHoverArrowLevel == 1.f,
          "an arrow's light is dimmest greyed, brighter at rest and full under the mouse");
    check(arrow.litColor() == hi::ui::LitColor::Orange && arrow.level() == kRestArrowLevel,
          "an arrow with no box's colors, as in the module browser, lights the plugin default's color, Orange, at rest");
    hi::ui::DisplayColors colors(1);
    colors.global.display = hi::ui::pickOf(hi::ui::LitColor::Green);
    arrow.colors = &colors;
    NVGcolor green = litColor(hi::ui::LitColor::Green);
    green.a *= kRestArrowLevel;
    check(arrow.litColor() == hi::ui::LitColor::Green && arrow.level() == kRestArrowLevel &&
              same(arrowColor(arrow.litColor(), arrow.level()), green),
          "an enabled arrow lights in its box's display color at its rest level");
    colors.global.display = hi::ui::pickOf(hi::ui::LitColor::Blue);
    check(arrow.litColor() == hi::ui::LitColor::Blue, "an arrow follows a change of its box's display color at once");
    arrow.onEnter(enter);
    check(arrow.isHovered() && arrow.level() == kHoverArrowLevel, "an enabled arrow under the mouse lights at full");
    enabled = false;
    check(arrow.level() == kGreyedArrowLevel, "a greyed arrow under the mouse stays at its greyed level");
    arrow.onLeave(leave);
    check(!arrow.isHovered() && arrow.level() == kGreyedArrowLevel, "a greyed arrow lights at its greyed level");
    enabled = true;
    check(arrow.level() == kRestArrowLevel, "an arrow the mouse has left lights at its rest level again");
}

// The global strip's boxes and arrows as PolyQuanta's widget places them (Global strip in docs/design.md): each arrow,
// inside its box, takes a left click on it and steps its box, opening no menu, and a left click on a box between its
// arrows, even at its display's top or foot, opens the box's menu, stepping nothing, while one in the gap between two
// boxes, over its lit divider, or between the display's end and the box nearest it goes on to the module. Each lights
// in the module's display color.
void checkStripClicks() {
    using namespace hi::ui::layout;
    WidgetScene widgetScene;
    PolyQuanta* m = addedModule();
    rack::app::ModuleWidget* w = modelPolyQuanta->createModuleWidget(m);
    std::vector<MenuBox*> boxes;
    std::vector<ArrowButton*> arrows;
    for (rack::widget::Widget* child : w->children) {
        if (auto* box = dynamic_cast<MenuBox*>(child)) boxes.push_back(box);
        if (auto* arrow = dynamic_cast<ArrowButton*>(child)) arrows.push_back(arrow);
    }
    check(boxes.size() == (size_t)kGlobalStripBoxes && arrows.size() == 2 * (size_t)kGlobalStripBoxes,
          "PolyQuanta's widget places the strip's four boxes and their eight arrows");
    int opens = 0, steps = 0;
    for (MenuBox* box : boxes) box->openMenu = [&opens]{ ++opens; };
    for (ArrowButton* arrow : arrows) {
        arrow->stepBox = [&steps]{ ++steps; };
        arrow->enabled = []{ return true; };
    }
    // A left press at `at`, in the widget's own place, as Rack hands it to the widget's children, from the last added,
    // and the widget that took it, or nullptr for one that goes on to the module
    auto press = [w](rack::math::Vec at) {
        rack::widget::EventContext context;
        rack::widget::Widget::ButtonEvent e;
        e.context = &context;
        e.button = GLFW_MOUSE_BUTTON_LEFT; e.action = GLFW_PRESS; e.mods = 0;
        e.pos = at;
        w->rack::widget::Widget::onButton(e);
        return context.target;
    };
    bool arrowsStep = true, boxesOpen = true;
    for (ArrowButton* arrow : arrows) {
        const int o = opens, st = steps;
        press(arrow->box.getCenter());
        arrowsStep = arrowsStep && steps == st + 1 && opens == o;
    }
    for (MenuBox* box : boxes) {
        const int o = opens, st = steps;
        press(box->box.getCenter());
        boxesOpen = boxesOpen && opens == o + 1 && steps == st;
    }
    check(arrowsStep, "a click on each strip arrow, inside its box, steps the box and opens no menu");
    check(boxesOpen, "a click on each strip box between its arrows opens its menu and steps nothing");
    // Half a pixel in from the display's top and foot on each box, and in the middle of the gap after each box but the
    // last
    float displayTop = 0.f, displayFoot = 0.f, displayLeft = 0.f, displayRight = 0.f;
    for (const Item& it : polyQuantaLayout())
        if (it.kind == Kind::Display && it.id < 0) {
            displayTop = rack::mm2px(it.top());
            displayFoot = rack::mm2px(it.bottom());
            displayLeft = rack::mm2px(it.left());
            displayRight = rack::mm2px(it.right());
        }
    bool edgesOpen = displayFoot > displayTop, gapsPass = true;
    std::sort(boxes.begin(), boxes.end(), [](const MenuBox* a, const MenuBox* b) { return a->box.pos.x < b->box.pos.x; });
    for (size_t i = 0; i < boxes.size(); ++i) {
        const rack::math::Rect& b = boxes[i]->box;
        for (float y : {displayTop + 0.5f, displayFoot - 0.5f}) {
            const int o = opens, st = steps;
            edgesOpen = edgesOpen && press(rack::math::Vec(b.getCenter().x, y)) == boxes[i] && opens == o + 1 && steps == st;
        }
        if (i + 1 == boxes.size()) continue;
        const int o = opens, st = steps;
        const float gap = (b.pos.x + b.size.x + boxes[i + 1]->box.pos.x) * 0.5f;
        gapsPass = gapsPass && press(rack::math::Vec(gap, b.getCenter().y)) == nullptr && opens == o && steps == st;
    }
    check(edgesOpen, "a click on each strip box at its display's top or foot opens its menu");
    check(gapsPass, "a click in the gap between two strip boxes, over its lit divider, opens nothing and goes on to the module");
    bool endsPass = !boxes.empty();
    if (endsPass) {
        const rack::math::Rect& first = boxes.front()->box;
        const rack::math::Rect& last = boxes.back()->box;
        const int o = opens, st = steps;
        endsPass = press(rack::math::Vec((displayLeft + first.pos.x) * 0.5f, first.getCenter().y)) == nullptr &&
                   press(rack::math::Vec((last.pos.x + last.size.x + displayRight) * 0.5f, last.getCenter().y)) == nullptr && opens == o &&
                   steps == st;
    }
    check(endsPass, "a click between the global strip's end and the box nearest it opens nothing and goes on to the module");
    m->displayColors.global.display = hi::ui::pickOf(hi::ui::LitColor::Violet);
    bool violet = true;
    for (ArrowButton* arrow : arrows) violet = violet && arrow->litColor() == hi::ui::LitColor::Violet;
    check(violet, "every strip arrow lights in the module's display color");
    delete w;
}

// PolyQuanta's presets (Presets of its own in docs/design.md), in main's test folders for Rack's user folder and the plugin's:
// - With none, each folder of the PRESET box's menu lists "(None)", Save is greyed with its reason, and the PRESET
//   arrows are greyed with theirs.
// - A preset saved, even while bypassed, holds the knobs, the settings and the channels' names and colors, but no ids,
//   bypass, pick, panel theme or global display colors, and a save outside the user's folder picks nothing.
// - The menu lists the factory presets in their group, in their files' order without their numbers, but not Rack's
//   template. A recall from a row is one step named as its row, playing what the preset holds, names and colors
//   included, and picks it, ticking its row and naming the PRESET box, while the module keeps its own theme and display
//   colors. A file Rack saved while bypassed doesn't bypass the module.
// - With one preset, picked and unchanged, the PRESET arrows are greyed; changed, ▶ recalls it again.
// - The box marks the preset changed with a "*" while a knob, a setting, a name or a channel's color or CV color
//   differs, and not once it's turned back or undone, nor for a theme or a display color picked.
// - Save is greyed while a factory preset is picked. "Save as…" into the user's folder is one step that picks the new
//   preset, which Undo takes back but leaves the file; Save then writes over it, as one step, clearing the mark.
// - "Save as…"'s dialog opens in the user's folder, or the picked user preset's subfolder, at the picked preset's file
//   name, a factory preset's name or "Untitled.vcvm", and the file it writes has ".vcvm" added to a name without it.
// - The PRESET arrows step through the user's presets, then the factory's, wrapping, each click one step named as its
//   row, and from none ▶ goes to the first and ◀ to the last.
// - A recall that fails, of a missing file or another module's preset, changes nothing, and from a row it shows why and
//   records no step. Initialize clears the pick.
// - A preset the PRESET box saved picks nothing wherever it's loaded, as Rack's own Preset menu loads it, while one saved
//   as Rack's own Preset menu saves one brings back the pick it was saved with.
// - A patch saved unchanged just after a recall reloads into a new module with the preset picked, unmarked, playing the
//   recalled tuning.
void checkPresets() {
    using hi::dsp::kUserPresets;
    using hi::dsp::kFactoryPresets;
    std::vector<std::string> failures;
    hi::ui::SystemDialogs& dialogs = hi::ui::systemDialogs();
    const hi::ui::SystemDialogs unexpected = dialogs;
    dialogs.warn = [&failures](const std::string& failure) { failures.push_back(failure); };
    const std::string userFolder = hi::ui::presetFolderPath(modelPolyQuanta, kUserPresets);
    const std::string factoryFolder = hi::ui::presetFolderPath(modelPolyQuanta, kFactoryPresets);
    const int stepKnob = knobId(2, K::Step);
    freshHistory();
    PolyQuanta* m = addedModule();
    const std::shared_ptr<hi::ui::PresetView> view = polyQuantaPresetView(m);
    auto boxText = [&view]{ view->read(); return view->text(); };

    {
        rack::ui::Menu* menu = presetMenu(m);
        check(labelsOf(menu) == std::vector<std::string>{"User presets", "(None)", "Factory presets", "(None)"},
              "with no presets, each folder of the PRESET menu lists (None)");
        hi::ui::menu::StayOpenItem* save = itemNamed(menu, "Save");
        if (save) save->refresh();
        check(save && save->disabled && !save->rightText.empty(), "Save is greyed with its reason while no user preset is picked");
        check(itemNamed(menu, "Save as…") != nullptr, "the PRESET menu has Save as…");
        check(racksItemNamed(menu, "Open presets folder") != nullptr, "the PRESET menu has Open presets folder, Rack's own item");
        delete menu;
    }
    check(boxText() == pqlayout::kPresetPrompt, "with none picked, the PRESET box shows its prompt");
    for (int direction : {1, -1}) checkArrowGreyed(m, kPresetBox, direction, view, direction > 0 ? "PRESET's ▶ with no presets" : "PRESET's ◀ with no presets");

    // The first factory preset, saved while bypassed, outside the user's folder
    PolyQuanta* first = addedModule();
    first->params[(size_t)stepKnob].setValue(0.25f);
    first->settings.quantizer.stickinessCents = 12.5f;
    first->renameChannel(0, "LEAD");
    first->panelTheme = hi::ui::Theme("red", ThemeMode::Dark);
    first->displayColors.colors[2] = hi::ui::pickOf(hi::ui::LitColor::Green);
    first->displayColors.cvColors[2] = hi::ui::ColorPick::MatchChannel;
    first->displayColors.global = globalColors(hi::ui::pickOf(hi::ui::LitColor::Red), hi::ui::ColorPick::MatchGlobal, hi::ui::ColorPick::Reverse);
    hi::dsp::ReferencePitch scientific;                    // C4 = 256 Hz, and a new module's A4 = 440 Hz
    scientific.note = 0; scientific.hz = 256.0;
    first->tuning.setReference(scientific);
    APP->engine->bypassModule(first, true);
    const std::string firstPath = factoryFolder + "/02_Group/01_First.vcvm";
    hi::dsp::PresetPick none;
    check(hi::ui::savePreset(first, none, firstPath).empty() && !none.picked(), "a save outside the user's folder writes its file and picks nothing");
    json_t* firstJ = readJson(firstPath);
    json_t* firstData = firstJ ? json_object_get(firstJ, "data") : nullptr;
    check(firstJ && json_object_get(firstJ, "plugin") && json_object_get(firstJ, "model") && json_object_get(firstJ, "params") && firstData,
          "a saved preset holds the plugin, the model, the knobs and the data");
    check(firstJ && !json_object_get(firstJ, "id") && !json_object_get(firstJ, "bypass"), "a preset saved while bypassed holds no id or bypass");
    check(firstData && json_object_get(firstData, "channelNames") && !json_object_get(firstData, "presetFolder") && !json_object_get(firstData, "presetFile"),
          "a saved preset holds the channels' names and no pick");
    check(firstData && json_integer_value(json_object_get(firstData, "referenceNote")) == 0 &&
              json_real_value(json_object_get(firstData, "referenceHz")) == 256.0,
          "a preset saved from the PRESET box holds the reference pitch");
    check(firstData && !json_object_get(firstData, "themeColor") && !json_object_get(firstData, "themeMode"),
          "a preset saved from the PRESET box leaves out the panel's theme");
    check(firstData && !json_object_get(firstData, "outputUnits"), "a preset saved from the PRESET box leaves out the readouts' units");
    check(firstData && json_object_get(firstData, "channelColors") && json_object_get(firstData, "channelCvColors") && !json_object_get(firstData, "displayColor") &&
              !json_object_get(firstData, "displayChannelsColor") && !json_object_get(firstData, "displayCvColor"),
          "a preset saved from the PRESET box holds the channels' color picks and leaves out the global display colors");
    hi::ui::savePreset(first, none, factoryFolder + "/template.vcvm");

    // One preset: recalled from its row, then the arrows with it picked
    rack::ui::Menu* menu = presetMenu(m);
    hi::ui::menu::StayOpenItem* group = itemNamed(menu, "Group");
    rack::ui::Menu* groupMenu = group ? group->createChildMenu() : nullptr;
    check(groupMenu && textsOf(groupMenu) == std::vector<std::string>{"First"}, "the factory preset lists in its group without its number, and template doesn't");
    hi::ui::menu::StayOpenItem* firstRow = groupMenu ? itemNamed(groupMenu, "First") : nullptr;
    m->panelTheme = hi::ui::Theme("blue", ThemeMode::Light);
    m->outputUnits = hi::ui::OutputUnits::CentsFromA4;      // and First's a new module's Hertz
    const hi::ui::GlobalColors ownGlobal = globalColors(hi::ui::pickOf(hi::ui::LitColor::White), hi::ui::pickOf(hi::ui::LitColor::Blue), hi::ui::pickOf(hi::ui::LitColor::Yellow));
    m->displayColors.global = ownGlobal;
    if (firstRow) checkOneStep(m, "Preset Group First", [firstRow]{ click(firstRow); }, "recalling First from its row");
    check(m->params[(size_t)stepKnob].getValue() == 0.25f && m->settings.quantizer.stickinessCents == 12.5f && m->names.names[0] == "LEAD",
          "a recall plays what the preset holds, the channels' names included");
    check(m->tuning.settings().reference == scientific && m->tuning.latest().shiftCents == hi::dsp::referenceShiftCents(scientific),
          "a recall sets the reference pitch the preset holds, and plays it");
    check(!m->isBypassed(), "a recall doesn't bypass the module");
    check(m->panelTheme == hi::ui::Theme("blue", ThemeMode::Light), "a recall keeps the module's own theme");
    check(m->outputUnits == hi::ui::OutputUnits::CentsFromA4, "a recall keeps the module's own readouts' units");
    check(m->displayColors.colors[2] == hi::ui::pickOf(hi::ui::LitColor::Green) && m->displayColors.colors[0] == hi::ui::ColorPick::MatchGlobal &&
              m->displayColors.cvColors[2] == hi::ui::ColorPick::MatchChannel && m->displayColors.cvColors[0] == hi::ui::ColorPick::MatchGlobal,
          "a recall gives the channels the color picks the preset holds");
    check(m->displayColors.global.display == ownGlobal.display && m->displayColors.global.channels == ownGlobal.channels && m->displayColors.global.cv == ownGlobal.cv,
          "a recall keeps the module's own global display colors");
    check(m->preset.folder == kFactoryPresets && m->preset.file == "02_Group/01_First.vcvm", "a recall picks its preset");
    if (firstRow) firstRow->refresh();
    check(firstRow && firstRow->rightText.find(CHECKMARK_STRING) != std::string::npos, "the picked preset's row is ticked");
    check(boxText() == "First", "the PRESET box shows the picked preset's name, not " + boxText());
    m->panelTheme = hi::ui::Theme("violet", ThemeMode::Dark);
    check(boxText() == "First", "a theme picked doesn't mark the preset changed, as \"" + boxText() + "\" does");
    m->displayColors.global = globalColors(hi::ui::pickOf(hi::ui::LitColor::Green), hi::ui::ColorPick::MatchGlobal, hi::ui::ColorPick::Reverse);
    check(boxText() == "First", "the display colors picked don't mark the preset changed, as \"" + boxText() + "\" does");
    m->outputUnits = hi::ui::OutputUnits::Hertz;
    check(boxText() == "First", "the readouts' units picked don't mark the preset changed, as \"" + boxText() + "\" does");
    m->displayColors.colors[2] = hi::ui::pickOf(hi::ui::LitColor::Red);
    check(boxText() == "*First", "a channel's color picked marks the preset changed, not " + boxText());
    m->displayColors.colors[2] = hi::ui::pickOf(hi::ui::LitColor::Green);
    check(boxText() == "First", "the channel's color put back clears the mark, not " + boxText());
    m->displayColors.cvColors[2] = hi::ui::pickOf(hi::ui::LitColor::Red);
    check(boxText() == "*First", "a channel's CV color picked marks the preset changed, not " + boxText());
    m->displayColors.cvColors[2] = hi::ui::ColorPick::MatchChannel;
    check(boxText() == "First", "the channel's CV color put back clears the mark, not " + boxText());
    delete groupMenu;
    delete menu;
    for (int direction : {1, -1}) checkArrowGreyed(m, kPresetBox, direction, view, direction > 0 ? "PRESET's ▶ with its one preset picked" : "PRESET's ◀ with its one preset picked");
    m->params[(size_t)stepKnob].setValue(0.5f);
    check(boxText() == "*First", "a knob turned marks the preset changed, not " + boxText());
    {
        std::unique_ptr<hi::ui::layout::ArrowButton> next(stripArrow(m, kPresetBox, 1, view));
        check(next && next->isEnabled(), "with its one preset changed, PRESET's ▶ is enabled");
        if (next) checkOneStep(m, "Preset Group First", [&next]{ pressArrow(next.get()); }, "PRESET's ▶ recalling its one preset again");
        check(m->params[(size_t)stepKnob].getValue() == 0.25f && boxText() == "First", "the preset recalled again plays as saved, unmarked");
    }
    m->renameChannel(1, "BASS");
    check(boxText() == "*First", "a channel renamed marks the preset changed");
    m->renameChannel(1, hi::dsp::defaultChannelName(1));
    check(boxText() == "First", "the name put back clears the mark");
    hi::ui::menu::recordChange(hi::ui::menu::MenuModule(m), "a setting", [m]{ m->settings.quantizer.stickinessCents = 3.f; });
    check(boxText() == "*First", "a setting changed marks the preset changed");
    APP->history->undo();
    check(boxText() == "First", "Undo back to the preset clears the mark");

    // A file Rack saved while bypassed
    json_object_set_new(firstJ, "bypass", json_true());
    const std::string bypassedPath = factoryFolder + "/99_Bypassed.vcvm";
    json_dump_file(firstJ, bypassedPath.c_str(), JSON_INDENT(2));
    check(hi::ui::recallPreset(m, m->preset, kFactoryPresets, "99_Bypassed.vcvm").empty() && !m->isBypassed(),
          "a preset Rack saved while bypassed doesn't bypass the module");
    rack::system::remove(bypassedPath);
    json_decref(firstJ);

    // The second factory preset, then Save as… and Save
    PolyQuanta* second = addedModule();
    second->tuning.changeTuning(hi::dsp::kTuningEdo, 31, 1.f);
    hi::ui::savePreset(second, none, factoryFolder + "/02_Group/02_Second.vcvm");
    hi::ui::recallPreset(m, m->preset, kFactoryPresets, "02_Group/01_First.vcvm");
    m->params[(size_t)stepKnob].setValue(0.75f);
    menu = presetMenu(m);
    hi::ui::menu::StayOpenItem* save = itemNamed(menu, "Save");
    if (save) save->refresh();
    check(save && save->disabled, "Save is greyed while a factory preset is picked");
    auto* saveAs = dynamic_cast<hi::ui::menu::ClosingItem*>(itemNamed(menu, "Save as…"));
    const std::string minePath = userFolder + "/Mine.vcvm";
    if (saveAs) {
        // The save dialog's file, without the dialog
        saveAs->closingAction = [m, minePath](const hi::ui::menu::RecordStep& record) {
            record([m, minePath]{ hi::ui::savePreset(m, m->preset, minePath); });
        };
        checkOneStep(m, "Preset Save as", [saveAs]{ click(saveAs); }, "Save as… into the user's folder");
    }
    check(saveAs && m->preset.folder == kUserPresets && m->preset.file == "Mine.vcvm" && boxText() == "Mine",
          "Save as… picks the new user preset, unmarked");
    check(rack::system::isFile(minePath), "Undo of Save as… leaves its file");
    delete menu;
    m->params[(size_t)stepKnob].setValue(1.f);
    check(boxText() == "*Mine", "a knob turned marks the user preset changed");
    menu = presetMenu(m);
    save = itemNamed(menu, "Save");
    if (save) save->refresh();
    check(save && !save->disabled, "Save is enabled while a user preset is picked");
    if (save) checkOneStep(m, "Preset Save", [save]{ click(save); }, "Save over the user preset");
    check(boxText() == "Mine", "Save clears the mark");
    json_t* mineJ = readJson(minePath);
    bool saved = false;
    size_t i;
    json_t* p;
    json_array_foreach(mineJ ? json_object_get(mineJ, "params") : nullptr, i, p)
        if (json_integer_value(json_object_get(p, "id")) == stepKnob) saved = json_number_value(json_object_get(p, "value")) == 1.0;
    check(saved, "Save writes the knob's new value over the user preset");
    json_decref(mineJ);
    check(labelsOf(menu) == std::vector<std::string>{"User presets", "Factory presets"} && !textsOf(menu).empty() && textsOf(menu)[0] == "Mine",
          "the user's preset lists under User presets");
    delete menu;

    // Where "Save as…"'s dialog opens, and the file it writes
    {
        auto startFor = [m](int folder, const std::string& file) {
            hi::dsp::PresetPick pick;
            pick.folder = folder;
            pick.file = file;
            return hi::ui::saveAsStart(m, pick);
        };
        const hi::ui::SaveAsStart fromNone = hi::ui::saveAsStart(m, hi::dsp::PresetPick());
        check(fromNone.folder == userFolder && fromNone.name == "Untitled.vcvm", "with none picked, Save as… opens in the user's folder at Untitled.vcvm");
        const hi::ui::SaveAsStart fromSub = startFor(kUserPresets, "Pads/02_Warm.vcvm");
        check(fromSub.folder == userFolder + "/Pads" && fromSub.name == "02_Warm.vcvm",
              "with a user preset in a subfolder picked, Save as… opens in its subfolder at its file name");
        const hi::ui::SaveAsStart fromFactory = startFor(kFactoryPresets, "02_Group/01_First.vcvm");
        check(fromFactory.folder == userFolder && fromFactory.name == "First.vcvm",
              "with a factory preset picked, Save as… opens in the user's folder at the preset's name");
        check(hi::ui::presetSavePath(userFolder + "/Pad") == userFolder + "/Pad.vcvm" &&
              hi::ui::presetSavePath(userFolder + "/Pad.vcvm") == userFolder + "/Pad.vcvm",
              "Save as… adds .vcvm to a name without it, and only then");
    }

    // The arrows through the user's presets, then the factory's, wrapping
    struct Expect { int folder; const char* file; const char* step; };
    const Expect order[] = {{kFactoryPresets, "02_Group/01_First.vcvm", "Preset Group First"},
                            {kFactoryPresets, "02_Group/02_Second.vcvm", "Preset Group Second"},
                            {kUserPresets, "Mine.vcvm", "Preset Mine"}};
    std::unique_ptr<hi::ui::layout::ArrowButton> next(stripArrow(m, kPresetBox, 1, view)), previous(stripArrow(m, kPresetBox, -1, view));
    menu = presetMenu(m);
    std::map<std::string, hi::ui::menu::StayOpenItem*> rows;
    std::vector<rack::ui::Menu*> made;
    rowsByStep(menu, rows, made);
    for (const Expect& e : order) {
        if (next) checkOneStep(m, e.step, [&next]{ pressArrow(next.get()); }, std::string("PRESET's ▶ to ") + e.file);
        check(m->preset.folder == e.folder && m->preset.file == e.file, std::string("PRESET's ▶ goes on to ") + e.file + ", wrapping from the last");
        check(rows.count(e.step) == 1, std::string("PRESET's ▶ step, \"") + e.step + "\", is named as its row");
    }
    APP->engine->resetModule(m);
    check(!m->preset.picked() && boxText() == pqlayout::kPresetPrompt, "Initialize clears the pick");
    if (next) pressArrow(next.get());
    check(m->preset.folder == kUserPresets && m->preset.file == "Mine.vcvm", "from none, PRESET's ▶ goes to the first preset");
    APP->engine->resetModule(m);
    if (previous) pressArrow(previous.get());
    check(m->preset.folder == kFactoryPresets && m->preset.file == "02_Group/02_Second.vcvm", "from none, PRESET's ◀ goes to the last preset");
    for (rack::ui::Menu* sub : made) delete sub;
    delete menu;

    // Failures, and a load as Rack's own Preset menu loads one
    json_t* before = APP->engine->moduleToJson(m);
    const hi::dsp::PresetPick pickBefore = m->preset;
    check(!hi::ui::recallPreset(m, m->preset, kUserPresets, "Missing.vcvm").empty(), "a missing preset fails to recall");
    const std::string otherPath = userFolder + "/Other.vcvm";
    json_t* otherJ = json_pack("{s:s, s:s, s:[], s:{}}", "plugin", "FUNmodules", "model", "Other", "params", "data");
    json_dump_file(otherJ, otherPath.c_str(), JSON_INDENT(2));
    json_decref(otherJ);
    check(!hi::ui::recallPreset(m, m->preset, kUserPresets, "Other.vcvm").empty(), "another module's preset fails to recall");
    json_t* after = APP->engine->moduleToJson(m);
    check(json_equal(before, after) && m->preset == pickBefore, "a recall that fails leaves the module and the pick as they were");
    json_decref(after);
    menu = presetMenu(m);
    hi::ui::menu::StayOpenItem* otherRow = itemNamed(menu, "Other");
    rack::system::remove(otherPath);
    if (otherRow) checkNoStep([otherRow]{ click(otherRow); }, "a row whose recall fails");
    check(otherRow && failures.size() == 1, "a row whose recall fails shows why");
    delete menu;
    json_t* asRack = readJson(firstPath);
    if (asRack) APP->engine->moduleFromJson(m, asRack);
    check(asRack && !m->preset.picked(), "a preset the PRESET box saved, loaded as Rack's own Preset menu loads it, picks nothing");
    json_decref(asRack);
    json_decref(before);

    // A preset saved as Rack's own Preset menu saves one: the module's whole JSON without its ids (Module::jsonStripIds in
    // https://github.com/VCVRack/Rack/blob/v2.6.6/src/engine/Module.cpp), its pick included
    check(hi::ui::recallPreset(m, m->preset, kUserPresets, "Mine.vcvm").empty(), "Mine recalls");
    const hi::dsp::PresetPick mine = m->preset;
    json_t* racksJ = APP->engine->moduleToJson(m);
    for (const char* key : {"id", "leftModuleId", "rightModuleId"}) json_object_del(racksJ, key);
    APP->engine->resetModule(m);
    APP->engine->moduleFromJson(m, racksJ);
    json_decref(racksJ);
    check(m->preset == mine && boxText() == "Mine",
          "a preset Rack's own Preset menu saved brings back the pick it was saved with, unmarked, not " + boxText());

    // A patch saved unchanged just after a recall, reloaded into a new module, as Rack loads a patch
    check(hi::ui::recallPreset(m, m->preset, kFactoryPresets, "02_Group/02_Second.vcvm").empty(), "Second recalls");
    json_t* patchJ = APP->engine->moduleToJson(m);
    PolyQuanta* reloaded = addedModule();
    APP->engine->moduleFromJson(reloaded, patchJ);
    json_decref(patchJ);
    const std::shared_ptr<hi::ui::PresetView> reloadedView = polyQuantaPresetView(reloaded);
    reloadedView->read();
    check(reloaded->preset == m->preset && reloadedView->text() == "Second",
          "a patch saved unchanged after a recall reloads with the preset picked, unmarked, not " + reloadedView->text());
    check(reloaded->tuning.latest().offsets.size() == 31, "a patch saved after a recall reloads playing the recalled tuning, 31-EDO");
    removeModule(reloaded);

    dialogs = unexpected;
    removeModule(first);
    removeModule(second);
    removeModule(m);
}

// A closing item's click runs its action and closes its menu, while a stay-open row's runs its action and leaves the menu
// open (Menus stay open in docs/design.md).
void checkClosingItems() {
    int ran = 0;
    std::unique_ptr<hi::ui::menu::ClosingItem> closing(
        hi::ui::menu::createClosingItem("Closing", "", [&ran](const hi::ui::menu::RecordStep&) { ++ran; }));
    check(clickCloses(closing.get()) && ran == 1, "a closing item's click runs its action and closes its menu");
    std::unique_ptr<hi::ui::menu::StayOpenItem> row(hi::ui::menu::createCheckItem("Row", "", []{ return false; }, [&ran]{ ++ran; }));
    check(!clickCloses(row.get()) && ran == 2, "a stay-open row's click runs its action and leaves its menu open");
}

// Every shipped preset, in the repo's presets/PolyQuanta/, recalls without failing, with each knob as its file says, and
// plays: with IN 1 moving between notes for a few seconds, every output stays within ±10 V and POLY OUT carries a
// channel. Read from the repo's folder, so a preset tuned by ear and copied in is checked as it ships.
void checkShippedPresets() {
    rack::plugin::Plugin* plugin = modelPolyQuanta->plugin;
    const std::string testPath = plugin->path;
    plugin->path = PQ_REPO;
    const std::string folder = hi::ui::presetFolderPath(modelPolyQuanta, hi::dsp::kFactoryPresets);
    const std::vector<std::string> files = hi::dsp::presetOrder(hi::ui::readPresetMenu(modelPolyQuanta, hi::dsp::kFactoryPresets));
    check(!files.empty(), "the repo's presets/PolyQuanta/ holds the shipped presets");
    for (const std::string& file : files) {
        PolyQuanta* m = addedModule();
        const std::string failure = hi::ui::recallPreset(m, m->preset, hi::dsp::kFactoryPresets, file);
        check(failure.empty(), "the shipped preset " + file + " recalls, not: " + failure);
        json_t* fileJ = readJson(folder + "/" + file);
        bool knobsAsSaved = fileJ != nullptr;
        size_t i; json_t* paramJ;
        json_array_foreach(fileJ ? json_object_get(fileJ, "params") : nullptr, i, paramJ) {
            const int id = (int)json_integer_value(json_object_get(paramJ, "id"));
            knobsAsSaved = knobsAsSaved && id >= 0 && id < (int)m->params.size() &&
                           m->params[(size_t)id].getValue() == (float)json_number_value(json_object_get(paramJ, "value"));
        }
        if (fileJ) json_decref(fileJ);
        check(knobsAsSaved, "the shipped preset " + file + " sets each knob as its file says");
        // IN 1 and every output patched, as Rack's engine marks a port, and IN 1 stepping through notes a fifth of a
        // second apart, so glides, strums and vibratos all run
        m->inputs[PolyQuanta::CH_INPUT].channels = 1;
        m->outputs[PolyQuanta::POLY_OUTPUT].channels = 1;
        for (int c = 0; c < PolyQuanta::kChannels; ++c) m->outputs[PolyQuanta::CH_OUTPUT + c].channels = 1;
        rack::engine::Module::ProcessArgs args;
        args.sampleRate = 48000.f; args.sampleTime = 1.f / 48000.f; args.frame = 0;
        const float notes[] = {0.f, 0.25f, -0.5f, 1.f, 0.583f, -1.25f, 0.75f, 0.f};
        bool inRange = true;
        for (int s = 0; s < 48000 * 8 / 5; ++s, ++args.frame) {
            m->inputs[PolyQuanta::CH_INPUT].setVoltage(notes[(s / 9600) % 8]);
            m->process(args);
            rack::engine::Output& poly = m->outputs[PolyQuanta::POLY_OUTPUT];
            for (int c = 0; c < poly.getChannels(); ++c)
                inRange = inRange && std::isfinite(poly.getVoltage(c)) && std::fabs(poly.getVoltage(c)) <= 10.f;
            for (int c = 0; c < PolyQuanta::kChannels; ++c) {
                const float v = m->outputs[PolyQuanta::CH_OUTPUT + c].getVoltage();
                inRange = inRange && std::isfinite(v) && std::fabs(v) <= 10.f;
            }
        }
        check(m->outputs[PolyQuanta::POLY_OUTPUT].getChannels() > 0 && inRange,
              "the shipped preset " + file + " plays IN 1 on POLY OUT, every output within ±10 V");
        removeModule(m);
    }
    plugin->path = testPath;
}

// The layout table's name of channel `c`, its display's left part, counted from 0, or nullptr.
const hi::ui::layout::Item* nameItem(const hi::ui::layout::Table& t, int c) {
    for (const hi::ui::layout::Item& it : t)
        if (it.kind == hi::ui::layout::Kind::Name && it.id == c) return &it;
    return nullptr;
}

// Clicking into `field`, as Rack selects a text field, and out of it.
void selectField(rack::ui::TextField* field) { APP->event->setSelectedWidget(field); }
void leaveField() { APP->event->setSelectedWidget(nullptr); }

// A name field's handlers keep its name within 16 characters while it's typed in: an X typed into "LEAD SYNTH LAYER"
// leaves it as it was, the cursor where it was, rather than pushing its end off, and a paste too long for the field
// leaves the name, cursor and selection as they were before it, whether it replaces a selection or fills an emptied
// field, or follows a change that fitted within the same frame. The field has no module, as in the module browser.
void checkNameEdits() {
    const hi::ui::layout::Table t = polyQuantaLayout();
    const hi::ui::layout::Item* item = nameItem(t, 0);
    check(item != nullptr, "channel 1 has a name");
    if (!item) return;
    PolyQuantaWidget::NameField field(*item, hi::ui::layout::spanPlace(*item), nullptr);
    selectField(&field);
    field.setText("LEAD SYNTH LAYER");
    check(field.text == "LEAD SYNTH LAYER", "a 16-character name fits the field, not \"" + field.text + "\"");
    if (field.text != "LEAD SYNTH LAYER") { leaveField(); return; }
    field.cursor = field.selection = 11;
    field.step();
    rack::widget::Widget::SelectTextEvent typed;
    typed.codepoint = 'X';
    field.onSelectText(typed);
    check(field.text == "LEAD SYNTH LAYER" && field.cursor == 11 && field.selection == 11,
          "an X typed before LAYER in LEAD SYNTH LAYER leaves it, and the cursor, as they were, not \"" + field.text + "\"");
    field.setText("BASS");
    field.cursor = 1;
    field.selection = 3;
    field.step();
    field.insertText("LEAD SYNTH LAYERS");
    check(field.text == "BASS" && field.cursor == 1 && field.selection == 3, "a 17-character paste over BASS's AS leaves BASS, its cursor and selection as they were, not \"" + field.text + "\"");
    field.selectAll();
    field.insertText("");
    field.step();
    field.insertText("LEAD SYNTH LAYERS");
    check(field.text.empty() && field.cursor == 0 && field.selection == 0, "a 17-character paste into an emptied field leaves it empty, not \"" + field.text + "\"");
    field.insertText("LEAD SYNTH LAYER");
    check(field.text == "LEAD SYNTH LAYER", "a 16-character paste into an emptied field goes in");
    // A change that fits is kept at once, with no frame between it and the next, so an over-long one goes back to it
    field.setText("LEAD SYNTH LAYE");
    field.cursor = field.selection = 15;
    field.step();
    field.insertText("R");
    field.insertText("S");
    check(field.text == "LEAD SYNTH LAYER" && field.cursor == 16 && field.selection == 16,
          "an R typed after LEAD SYNTH LAYE, then an S with no frame between, leaves LEAD SYNTH LAYER and the cursor at its end, not \"" + field.text + "\"");
    leaveField();
}

// A Ctrl+Z or Ctrl+Shift+Z pressed in a field, as Rack sends it to the selected widget, returning whether the field took
// it.
bool pressUndoKey(rack::ui::TextField* field, bool shift) {
    rack::widget::EventContext context;
    rack::widget::Widget::SelectKeyEvent e;
    e.context = &context;
    e.key = GLFW_KEY_Z;
    e.scancode = 0;
    e.keyName = "z";
    e.action = GLFW_PRESS;
    e.mods = RACK_MOD_CTRL | (shift ? GLFW_MOD_SHIFT : 0);
    field->onSelectKey(e);
    return e.isConsumed();
}

// A rename through channel 1's name field (Channel names): the field shows the channel's name, a rename from clicking
// into the field to leaving it is one undo step, "Rename channel 1", however many edits it holds, which Undo and Redo
// take back and forth, the field following them and a load; a click in and out records none. A field left empty gives
// the channel its default name, spaces at either end are trimmed, and a paste's line breaks and tabs are dropped, the
// cursor staying after the text pasted. Ctrl+Z or Ctrl+Shift+Z while typing leaves the field, which records the
// rename, and goes on to Rack, which undoes or redoes.
void checkRename() {
    const hi::ui::layout::Table t = polyQuantaLayout();
    const hi::ui::layout::Item* item = nameItem(t, 0);
    if (!item) { check(false, "channel 1 has a name"); return; }
    PolyQuanta* m = addedModule();
    PolyQuantaWidget::NameField field(*item, hi::ui::layout::spanPlace(*item), m);
    check(field.text == "CHANNEL 1", "channel 1's field shows its default name, not \"" + field.text + "\"");
    auto rename = [&field](const std::vector<std::string>& edits) {
        selectField(&field);
        field.selectAll();
        for (const std::string& edit : edits) field.insertText(edit);
        leaveField();
    };
    checkOneStep(m, "Rename channel 1", [&rename]{ rename({"", "B", "A", "S", "S"}); }, "renaming channel 1 to BASS, a letter at a time");
    check(m->names.names[0] == "BASS" && field.text == "BASS", "the rename names channel 1 BASS, which its field shows, not \"" + field.text + "\"");
    APP->history->undo();
    field.step();
    check(m->names.names[0] == "CHANNEL 1" && field.text == "CHANNEL 1", "Undo gives channel 1 its name back, which its field shows, not \"" + field.text + "\"");
    APP->history->redo();
    field.step();
    check(field.text == "BASS", "Redo names channel 1 BASS again, which its field shows, not \"" + field.text + "\"");
    checkNoStep([&field]{ selectField(&field); leaveField(); }, "a click into channel 1's field and out");

    checkOneStep(m, "Rename channel 1", [&rename]{ rename({""}); }, "emptying channel 1's field");
    check(m->names.names[0] == "CHANNEL 1" && field.text == "CHANNEL 1", "a field left empty gives its channel its default name, not \"" + field.text + "\"");
    rename({"  LEAD  "});
    check(m->names.names[0] == "LEAD" && field.text == "LEAD", "a name's spaces at either end are trimmed, not \"" + field.text + "\"");
    selectField(&field);
    field.selectAll();
    field.insertText("PAD\n\t1");
    check(field.text == "PAD1" && field.cursor == 4 && field.selection == 4 && m->names.names[0] == "PAD1",
          "a paste's line break and tab are dropped, the cursor after the text pasted, not \"" + field.text + "\" at " + std::to_string(field.cursor));
    leaveField();

    PolyQuanta* saved = new PolyQuanta();
    saved->names.names[0] = "KICK";
    json_t* patch = saved->dataToJson();
    m->dataFromJson(patch);
    field.step();
    check(field.text == "KICK", "a load's name shows in channel 1's field, not \"" + field.text + "\"");
    json_decref(patch);
    delete saved;

    for (bool shift : {false, true}) {
        const std::string key = shift ? "Ctrl+Shift+Z" : "Ctrl+Z";
        const int done = stepsDone();
        selectField(&field);
        field.selectAll();
        field.insertText("HAT");
        const bool taken = pressUndoKey(&field, shift);
        check(APP->event->getSelectedWidget() == nullptr && !taken, key + " while typing leaves the field and goes on to Rack");
        check(stepsDone() == done + 1 && APP->history->getUndoName() == "Rename channel 1", key + " while typing records the rename first");
        APP->history->undo();
        field.step();
        check(m->names.names[0] == "KICK" && field.text == "KICK", "Rack's Undo after " + key + " takes the rename back, which the field shows, not \"" + field.text + "\"");
    }
    removeModule(m);
}

// Channel 4's display menu (Channel names, Copy a channel, Lit displays) offers Rack's text items, Cut, Copy, Paste
// and Select all, "Color ▸" and "CV color ▸", which checkColors drives, and the Change gate section's "Apply to ▸" and
// "Copy settings to ▸"; without a module, as in the module browser, it offers the text items alone. A text item selects
// the field before it acts, as Select all shows, so its change is part of the field's rename, and once the module is gone
// it does nothing.
void checkChannelDisplayMenu() {
    const hi::ui::layout::Table t = polyQuantaLayout();
    const hi::ui::layout::Item* item = nameItem(t, 3);
    if (!item) { check(false, "channel 4 has a name"); return; }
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

    PolyQuantaWidget::NameField browserField(*item, hi::ui::layout::spanPlace(*item), nullptr);
    rack::ui::Menu* browserMenu = displayMenu(nullptr, 3, &browserField);
    check(itemTexts(browserMenu) == textItems, "without a module, a display's menu offers Cut, Copy, Paste and Select all alone");
    delete browserMenu;

    PolyQuanta* m = addedModule();
    PolyQuantaWidget::NameField field(*item, hi::ui::layout::spanPlace(*item), m);
    rack::ui::Menu* menu = displayMenu(m, 3, &field);
    std::vector<std::string> all = textItems;
    all.push_back("Color");
    all.push_back("CV color");
    all.push_back("Apply to");
    all.push_back("Copy settings to");
    all.push_back("Initialize");
    std::sort(all.begin(), all.end());
    check(itemTexts(menu) == all,
          "channel 4's display menu offers Cut, Copy, Paste, Select all, Color, CV color, the gate length's Apply to, Copy settings to and Initialize");
    rack::ui::MenuItem* selectAll = textItem(menu, "Select all");
    if (selectAll) {
        click(selectAll);
        check(APP->event->getSelectedWidget() == &field && field.selection == 0 && field.cursor == (int)field.text.size(),
              "Select all selects channel 4's field and all its name");
        leaveField();
        APP->engine->removeModule(m);
        click(selectAll);
        check(APP->event->getSelectedWidget() == nullptr, "once its module is gone, Select all does nothing");
        APP->engine->addModule(m);
    }
    check(selectAll, "channel 4's display menu has Select all");
    delete menu;
    removeModule(m);
}

// Clicks on channel 4's display as PolyQuanta's widget places it (Channel names, Copy a channel in docs/design.md):
// its name is the topmost widget across the display's left part, so a left click anywhere on that part types into it,
// as checkRename drives; a left click on its readout, the right part, goes on to the module, renaming nothing; and a
// right click on either part opens the channel's menu, whose Select all selects the name, so its text items act on it.
void checkChannelDisplayClicks() {
    using namespace hi::ui::layout;
    WidgetScene widgetScene;
    PolyQuanta* m = addedModule();
    rack::app::ModuleWidget* w = modelPolyQuanta->createModuleWidget(m);
    const int c = 3;
    const Table t = polyQuantaLayout();
    const Item* display = nullptr;
    for (const Item& it : t) if (it.kind == Kind::Display && it.id == c) display = &it;
    PolyQuantaWidget::NameField* name = nullptr;
    PolyQuantaWidget::Readout* readout = nullptr;
    for (rack::widget::Widget* child : w->children) {
        if (auto* n = dynamic_cast<PolyQuantaWidget::NameField*>(child)) if (n->channel == c) name = n;
        if (auto* r = dynamic_cast<PolyQuantaWidget::Readout*>(child)) if (r->ch == c) readout = r;
    }
    check(display && name && readout, "PolyQuanta's widget places channel 4's display, name and readout");
    if (!display || !name || !readout) { delete w; return; }
    // The topmost of the widget's children at `at`, the first, from the last added, that Rack hands a click there to
    auto topAt = [w](rack::math::Vec at) -> rack::widget::Widget* {
        for (auto it = w->children.rbegin(); it != w->children.rend(); ++it)
            if ((*it)->isVisible() && (*it)->box.contains(at)) return *it;
        return nullptr;
    };
    // A press of `button` at `at`, as Rack hands it to the widget's children, and the widget that took it, or nullptr
    // for one that goes on to the module
    auto press = [w](rack::math::Vec at, int button) {
        rack::widget::EventContext context;
        rack::widget::Widget::ButtonEvent e;
        e.context = &context;
        e.button = button; e.action = GLFW_PRESS; e.mods = 0;
        e.pos = at;
        w->rack::widget::Widget::onButton(e);
        return context.target;
    };
    // The menu a right click opened, the scene's last menu, which it closes, and whether it's the channel's, with
    // "Copy settings to ▸" and a Select all that selects the name
    auto channelMenuOpened = [name]() {
        rack::ui::MenuOverlay* overlay = nullptr;
        for (rack::widget::Widget* child : APP->scene->children)
            if (auto* o = dynamic_cast<rack::ui::MenuOverlay*>(child)) overlay = o;
        rack::ui::Menu* menu = overlay && !overlay->children.empty() ? dynamic_cast<rack::ui::Menu*>(overlay->children.front()) : nullptr;
        rack::ui::MenuItem* selectAll = nullptr;
        if (menu)
            for (rack::widget::Widget* item : menu->children)
                if (auto* menuItem = dynamic_cast<rack::ui::MenuItem*>(item))
                    if (menuItem->text == "Select all") selectAll = menuItem;
        const bool copy = menu && itemNamed(menu, "Copy settings to");
        if (selectAll) click(selectAll);
        const bool selects = APP->event->getSelectedWidget() == name;
        leaveField();
        if (overlay) {
            APP->scene->removeChild(overlay);
            delete overlay;
        }
        return copy && selects;
    };
    const float in = 0.5f;   // half a pixel in from a half's edges
    const rack::math::Rect left(rack::mm2px(rack::math::Vec(display->left(), display->top())), rack::mm2px(rack::math::Vec(display->w * 0.5f, display->h)));
    bool nameOnTop = true;
    for (const rack::math::Vec& at : {left.getCenter(), left.pos.plus(rack::math::Vec(in, in)), left.getTopRight().plus(rack::math::Vec(-in, in)),
                                      left.getBottomLeft().plus(rack::math::Vec(in, -in)), left.getBottomRight().plus(rack::math::Vec(-in, -in))})
        nameOnTop = nameOnTop && topAt(at) == name;
    check(nameOnTop, "channel 4's name is the topmost widget across its display's left part, so a left click there types into it");
    const std::string before = m->names.names[(size_t)c];
    check(press(readout->box.getCenter(), GLFW_MOUSE_BUTTON_LEFT) == nullptr && APP->event->getSelectedWidget() == nullptr &&
              m->names.names[(size_t)c] == before,
          "a left click on channel 4's readout goes on to the module, renaming nothing");
    check(press(readout->box.getCenter(), GLFW_MOUSE_BUTTON_RIGHT) == readout && channelMenuOpened(),
          "a right click on channel 4's readout opens the channel's menu, whose text items act on its name");
    check(press(name->box.getCenter(), GLFW_MOUSE_BUTTON_RIGHT) == name && channelMenuOpened(),
          "a right click on channel 4's name opens the channel's menu, whose text items act on its name");
    delete w;   // which removes its module from the engine and deletes it
}

// The Output section's Channels offers Auto, the counts 1 to 8 and no more, Channel spreading and the fade's submenu
// (Eight channels in docs/design.md). Each count ticks as it plays and is one step, and so is Auto. Spreading is off in
// a new module, each flip is one step, and a patch brings it back.
void checkChannelsMenu() {
    PolyQuanta* m = addedModule();
    rack::ui::Menu* menu = new rack::ui::Menu;
    appendModuleMenu(menu, m, false, std::function<void()>());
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
        for (int c = 0; c < P::kChannels; ++c) h->knob(c, K::Strength, 0.f);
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
// ms an octave each way, while IN 3 is plugged and a 5 ms fade switches from 2 channels to 3, plays on OUT 1 exactly as
// in a module whose count stays, while POLY OUT dips, and channel 3 starts on its own note at the switch, with no glide.
void checkJacksDuringFade() {
    typedef PolyQuanta P;
    auto module = []() {
        H* h = new H(2);
        h->m->settings.output.fadeSec = 0.005f;
        for (int c = 0; c < P::kChannels; ++c) {
            h->knob(c, K::Strength, 0.f);
            for (int d = 0; d < hi::dsp::kSlewDirections; ++d) h->m->settings.channels[c].constantTime[d] = false;
            h->knob(c, K::RiseTime, 0.46f);                         // 20 ms an octave
            h->knob(c, K::FallTime, 0.46f);
        }
        h->knob(0, K::Rate, hi::dsp::rateHzTurn(5.f));
        h->knob(0, K::Depth, hi::dsp::depthCentsTurn(50.f));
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
    h.knob(4, K::Step, 7.f / 12.f);                                 // STEP 5 at +7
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

// CHANGE 1-8 and CHANGES carry each playing channel's gates (Change gates in docs/design.md), with Auto playing IN 1-4
// and a 10 ms fade: held notes send none, and CHANGES carries 8 channels while 4 play; a step of IN 1 from C4 to E4
// sends CHANGE 1 and CHANGES' channel 1 10 V for 200 ms, a new channel's gate length, from the sample OUT 1 plays E4,
// while every other channel stays at 0 V; G4 once that gate has fallen raises it at once, and E4 100 ms into it drops it
// for 1 ms, then raises it for a whole 200 ms; with channel 1's length at 1 ms, a step sends a 1 ms trigger while
// channel 2's stays 200 ms; pulling IN 4 mid-gate drops CHANGE 4 to 0 V on the next sample, as its OUT; plugging IN 5
// raises CHANGE 5 once, on the sample OUT 5 starts carrying channel 5; and Initialize ends a gate in progress, fires
// none, and puts every channel's gate length back to 200 ms. CHANGES' channels read as CHANGE 1-8 on every sample.
void checkChangeGates() {
    typedef PolyQuanta P;
    PolyQuanta* m = addedModule();
    rack::engine::Module::ProcessArgs args;
    args.sampleRate = 48000.f; args.sampleTime = 1.f / 48000.f; args.frame = 0;
    m->outputs[P::CHANGES_OUTPUT].channels = 1;                     // patched, as Rack's engine marks a port
    m->settings.output.fadeSec = 0.01f;
    bool mismatched = false;
    auto change = [&](int c) { return m->outputs[P::CHANGE_OUTPUT + c].getVoltage(0); };
    auto changes = [&](int c) { return m->outputs[P::CHANGES_OUTPUT].getVoltage(c); };
    auto step = [&]() {
        m->process(args); args.frame++;
        for (int c = 0; c < P::kChannels; ++c)
            if (change(c) != changes(c) || (change(c) != 0.f && change(c) != 10.f)) mismatched = true;
    };
    auto plug = [&](int c, float v) { m->inputs[P::CH_INPUT + c].channels = 1; m->inputs[P::CH_INPUT + c].setVoltage(v); };
    // The next n samples of each channel's CHANGE, high or not
    auto record = [&](int n) {
        std::vector<std::vector<bool>> highs((size_t)P::kChannels);
        for (int i = 0; i < n; ++i) {
            step();
            for (int c = 0; c < P::kChannels; ++c) highs[(size_t)c].push_back(change(c) == 10.f);
        }
        return highs;
    };
    // The lengths of the runs of samples alike in `h`, from its first
    auto runs = [](const std::vector<bool>& h) {
        std::vector<int> r;
        for (size_t i = 0; i < h.size(); ++i) { if (i == 0 || h[i] != h[i - 1]) r.push_back(0); ++r.back(); }
        return r;
    };
    // Whether n samples at 48 kHz last `sec`: never shorter, at most a sample longer
    auto lasts = [](int n, double sec) { return n >= sec * 48000.0 - 1e-3 && n - 1 < sec * 48000.0 + 1e-3; };
    // Whether every channel but `except` stayed low through `h`
    auto othersSilent = [](const std::vector<std::vector<bool>>& h, int except) {
        for (size_t c = 0; c < h.size(); ++c)
            if ((int)c != except) for (bool b : h[c]) if (b) return false;
        return true;
    };
    const float e4 = 4.f / 12.f, g4 = 7.f / 12.f;
    for (int c = 0; c < 4; ++c) plug(c, 0.f);
    std::vector<std::vector<bool>> h = record(20000);               // past the fade the plugging starts
    check(othersSilent(h, -1) && m->outputs[P::CHANGES_OUTPUT].getChannels() == P::kChannels,
          "held notes send no gate, and CHANGES carries 8 channels while 4 play");

    plug(0, e4);
    step();
    check(change(0) == 10.f && std::fabs(m->outputs[P::CH_OUTPUT].getVoltage() - e4) < 1e-6f,
          "on the sample OUT 1 plays E4, CHANGE 1 reads 10 V");
    h = record(10000);
    std::vector<int> r = runs(h[0]);
    check(r.size() == 2 && h[0][0] && lasts(r[0] + 1, 0.2), "the gate lasts 200 ms, then CHANGE 1 reads 0 V: " +
          std::to_string(r[0] + 1) + " samples in " + std::to_string(r.size()) + " runs");
    check(othersSilent(h, 0), "every other channel's CHANGE stays at 0 V");

    plug(0, g4);
    step();
    const bool rose = change(0) == 10.f;
    for (int i = 0; i < 4800; ++i) step();                          // 100 ms into its gate
    plug(0, e4);
    h = record(12000);
    r = runs(h[0]);
    check(rose, "G4 once the gate has fallen raises it on its first sample");
    check(r.size() == 3 && !h[0][0] && lasts(r[0], 1e-3) && lasts(r[1], 0.2),
          "E4 100 ms into the gate drops it for 1 ms, then raises it for 200 ms: " + std::to_string(r.size()) + " runs of " +
          std::to_string(r[0]) + (r.size() > 1 ? " and " + std::to_string(r[1]) : std::string()) + " samples");

    m->settings.channels[0].changeGateSec = 1e-3f;
    plug(0, g4);
    plug(1, e4);
    h = record(10000);
    const std::vector<int> one = runs(h[0]), two = runs(h[1]);
    check(one.size() == 2 && h[0][0] && lasts(one[0], 1e-3), "with channel 1's length at 1 ms, its gate is a 1 ms trigger: " +
          std::to_string(one[0]) + " samples");
    check(two.size() == 2 && h[1][0] && lasts(two[0], 0.2), "while channel 2's lasts its own 200 ms: " + std::to_string(two[0]) + " samples");

    plug(3, g4);
    for (int i = 0; i < 10; ++i) step();
    const bool firing = change(3) == 10.f;
    m->inputs[P::CH_INPUT + 3].channels = 0;                        // IN 4 pulled mid-gate
    step();
    check(firing && change(3) == 0.f && changes(3) == 0.f && m->outputs[P::CH_OUTPUT + 3].getVoltage() == 0.f,
          "pulling IN 4 mid-gate drops CHANGE 4 and CHANGES' channel 4 to 0 V on the next sample, as OUT 4");
    for (int i = 0; i < 2000; ++i) step();                          // past the fade-out

    plug(4, g4);
    int rises = 0, firedAt = -1, outAt = -1;
    bool was = change(4) == 10.f;
    for (int i = 0; i < 2000; ++i) {
        step();
        const bool high = change(4) == 10.f;
        if (firedAt < 0 && high) firedAt = i;
        if (outAt < 0 && m->outputs[P::CH_OUTPUT + 4].getVoltage() != 0.f) outAt = i;
        rises += high && !was ? 1 : 0;
        was = high;
    }
    check(firedAt > 400 && firedAt == outAt && rises == 1,
          "plugging IN 5 raises CHANGE 5 once, on the sample OUT 5 starts carrying channel 5 after the fade-out: sample " +
          std::to_string(firedAt) + ", OUT 5 from " + std::to_string(outAt));

    m->settings.channels[3].changeGateSec = 0.5f;
    plug(1, g4);
    for (int i = 0; i < 10; ++i) step();
    const bool before = change(1) == 10.f;
    APP->engine->resetModule(m);
    h = record(200);
    bool lengthsReset = true;
    for (int c = 0; c < P::kChannels; ++c) lengthsReset = lengthsReset && m->settings.channels[c].changeGateSec == 0.2f;
    check(before && othersSilent(h, -1), "Initialize ends CHANGE 2's gate in progress, and fires none on any channel");
    check(lengthsReset, "Initialize puts every channel's gate length back to 200 ms");
    check(!mismatched, "CHANGES' channels read as CHANGE 1-8, 0 or 10 V, on every sample");
    removeModule(m);
}

// An undo that doesn't change the tuning leaves the latches as they are, so it fires no CHANGE: in 12-EDO with every
// note, Nearest and 20 cents of stickiness, IN 1 rising slowly from C4 holds C4 past C and C#'s midpoint, at 50 cents,
// until 70 cents; a menu change to the fade time, then its undo at 60 cents, with the input still rising, leave CHANGE
// 1 at 0 V, where a latch reset at the undo would move to C#4 and fire it.
void checkUndoFiresNoChange() {
    typedef PolyQuanta P;
    PolyQuanta* m = addedModule();
    rack::engine::Module::ProcessArgs args;
    args.sampleRate = 48000.f; args.sampleTime = 1.f / 48000.f; args.frame = 0;
    m->settings.quantizer.roundMode = 1;
    m->settings.quantizer.stickinessCents = 20.f;
    m->inputs[P::CH_INPUT].channels = 1;
    float cents = 0.f;
    int fired = 0;
    // n samples with IN 1 rising 0.01 cents a sample, counting the samples CHANGE 1 reads 10 V
    auto rise = [&](int n) {
        for (int i = 0; i < n; ++i) {
            m->inputs[P::CH_INPUT].setVoltage(cents / 1200.f);
            m->process(args); args.frame++;
            fired += m->outputs[P::CHANGE_OUTPUT].getVoltage() == 10.f ? 1 : 0;
            cents += 0.01f;
        }
    };
    rise(5500);                                                     // to 55 cents, past the midpoint
    const bool heldC4 = m->engine.lastOut(0) == 0.f;
    hi::ui::menu::recordChange(hi::ui::menu::MenuModule(m), "Channel switch fade time", [m]{ m->settings.output.fadeSec = 0.05f; });
    rise(500);                                                      // to 60 cents
    APP->history->undo();
    rise(500);                                                      // to 65 cents
    check(heldC4 && m->engine.lastOut(0) == 0.f && m->settings.output.fadeSec != 0.05f,
          "IN 1 rising past C and C#'s midpoint holds C4 through a menu change and its undo");
    check(fired == 0, "an undo that doesn't change the tuning fires no CHANGE: CHANGE 1 read 10 V for " + std::to_string(fired) + " samples");
    removeModule(m);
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
// ParamQuantity::name (Channel names): STEP 1 is "CHANNEL 1 step", OCTAVE 3 "CHANNEL 3 octave shift", and so for
// every knob of a channel's block, each its channel's name followed by the words it had, OCTAVE's "period shift" in a
// tuning whose period isn't an octave, as its tooltip reads (Period shift), and RISE TIME "CHANNEL 1 slew rise time".
// They follow a rename through the name field, Undo and Redo, a patch's load, a tuning change and its Undo, and
// Initialize, and each knob's label, which its tooltip shows, reads its name. Every param is a channel's knob.
void checkKnobNames() {
    typedef PolyQuanta P;
    struct Knob { int id; int channel; bool octave; std::string word; };
    const std::vector<std::pair<int, std::string>> blockWords = {
        {K::Step, "step"}, {K::Octave, "octave shift"}, {K::Strength, "quantize strength"}, {K::Detune, "detune"},
        {K::RiseTime, "slew rise time"}, {K::RiseCurve, "slew rise curve"}, {K::FallTime, "slew fall time"},
        {K::FallCurve, "slew fall curve"}, {K::Rate, "vibrato rate"}, {K::Depth, "vibrato depth"}, {K::Offset, "vibrato offset"},
        {K::Delay, "vibrato delay"}, {K::Swell, "vibrato swell"}, {K::Wave, "vibrato wave"}, {K::Width, "vibrato width"},
        {K::Drift, "vibrato drift"}};
    int misplaced = 0;
    for (int k = 0; k < P::kBlockKnobs; ++k) misplaced += P::blockKnob(0, k).knob != k ? 1 : 0;
    check(misplaced == 0, "each of the block's 16 rows of words is its own knob's, but " + std::to_string(misplaced) + " are another's");
    std::vector<Knob> knobs;
    for (const auto& w : blockWords)
        for (int c = 0; c < P::kChannels; ++c) knobs.push_back({knobId(c, w.first), c, w.first == K::Octave, w.second});
    std::set<int> ids;
    for (const Knob& k : knobs) ids.insert(k.id);
    check((int)ids.size() == P::PARAMS_LEN && *ids.begin() == 0 && *ids.rbegin() == P::PARAMS_LEN - 1, "every param is a channel's knob");
    PolyQuanta* m = addedModule();
    // That every knob's name, and its label, reads its channel's name in `want`, or its default, each OCTAVE knob's
    // followed by `shift`.
    auto checkNames = [m, &knobs](const std::map<int, std::string>& want, const std::string& when, const std::string& shift = "octave shift") {
        int wrong = 0;
        std::string first;
        for (const Knob& k : knobs) {
            const auto named = want.find(k.channel);
            const std::string expected = (named != want.end() ? named->second : hi::dsp::defaultChannelName(k.channel)) + " " + (k.octave ? shift : k.word);
            rack::engine::ParamQuantity* q = m->paramQuantities[(size_t)k.id];
            const std::string label = q->getLabel();
            if (q->name != expected || label != expected) {
                if (!wrong++) first = "param " + std::to_string(k.id) + " is named \"" + q->name + "\" and labelled \"" + label + "\", not \"" + expected + "\"";
            }
        }
        check(wrong == 0, when + ", " + std::to_string(wrong) + " channel knobs' names or labels read wrong: " + first);
    };
    checkNames({}, "in a new module");

    const hi::ui::layout::Table t = polyQuantaLayout();
    const hi::ui::layout::Item* item = nameItem(t, 0);
    if (!item) { check(false, "channel 1 has a name"); removeModule(m); return; }
    PolyQuantaWidget::NameField field(*item, hi::ui::layout::spanPlace(*item), m);
    selectField(&field);
    field.selectAll();
    field.insertText("BASS");
    checkNames({{0, "BASS"}}, "while channel 1 is typed as BASS");
    leaveField();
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
    // Rack's user folder, where the user's presets and themes are, in a test folder of the build's, emptied first, set
    // before the plugin starts, since its start reads the user's themes folder
    const std::string presetTest = std::string(PQ_REPO) + "/build/harness/preset-check";
    rack::system::removeRecursively(presetTest);
    rack::asset::userDir = presetTest + "/user";
    // A theme in the user's themes folder as Rack starts, which the plugin's start reads (checkUserThemesAtStart)
    rack::system::createDirectories(presetTest + "/user/FUNmodules/themes");
    hi::ui::writeText(presetTest + "/user/FUNmodules/themes/dawn.json", userThemeFile("Dawn", "red"));
    // The plugin's folder is the repo while it starts, so it reads its themes from res/themes/, as Rack's does from its
    // package
    plugin->path = PQ_REPO;
    init(plugin);
    rack::plugin::plugins.push_back(plugin);
    // The system's dialogs, each failing the checks if it opens, since a dialog opens a window: a check that expects one
    // swaps in its own (checkImportThemeFile, checkPresets)
    hi::ui::SystemDialogs& dialogs = hi::ui::systemDialogs();
    dialogs.openFile = [](const std::string&, const std::string&) { check(false, "no file dialog opens unless a check answers it"); return std::string(); };
    dialogs.saveFile = [](const std::string&, const std::string&, const std::string&) {
        check(false, "no save dialog opens unless a check answers it");
        return std::string();
    };
    dialogs.confirm = [](const std::string&) { check(false, "no question opens unless a check answers it"); return false; };
    dialogs.warn = [](const std::string&) { check(false, "no warning opens unless a check answers it"); };
    // The plugin's folder, where the factory's presets are, in the test folder too
    plugin->path = presetTest + "/plugin";
    checkUserThemesAtStart();
    checkNonOctaveToEdo();
    checkUnequalTuningsCarryTheScale();
    checkScalePresetsFollowTheTuning();
    checkSaveAndLoad();
    checkMissingKeysLoadDefaults();
    checkInitialize();
    checkTuningMenu();
    checkNoteRows();
    checkReferencePitchMenu();
    checkStickinessMenu();
    checkImport();
    checkOffsetSteps();
    checkOffsetAcrossTuningChange();
    checkLoadKeepsOffsets();
    checkShiftedNeighbour();
    checkPeriodShift();
    checkRiseAndFall();
    checkApplyTo();
    checkSlewOptionItems();
    checkSlewSectionApplyTo();
    checkDepthItems();
    checkDetune();
    checkQuantizeStrength();
    checkQuantizationMenus();
    checkVibratoThroughProcess();
    checkStrumHoldsTheNote();
    checkVibratoRestarts();
    checkVibratoPerChannel();
    checkVibratoAtHalfAndTurnedToZero();
    checkDetuneAndVibrato();
    checkRacksRandomize();
    checkCopyChannel();
    checkInitializeChannel();
    checkCopyPlaysTheSame();
    checkKnobDisplays();
    checkSwitchChoices();
    checkNewKnobDefaults();
    checkKnobTyping();
    checkKnobFields();
    checkUndoCopyChannel();
    checkUndoImport();
    checkUndoTuningChange();
    checkUndoStepNames();
    checkMosScalesMenu();
    checkSubmenusFollowUndo();
    checkGoneModuleMenus();
    checkGoneDevMenus();
    checkShiftWordsFollowUndo();
    checkPanelLayout();
    checkPanelArt();
    checkTextMetrics();
    checkLabelWidths();
    checkPanelControls();
    checkChannelDisplays();
    checkJackLabels();
    checkJackNames();
    checkKnobNames();
    checkStripBoxWidths();
    checkStripBoxes();
    checkStripMenusFollowUndo();
    checkMenuBoxClicks();
    checkArrowButton();
    checkStripArrows();
    checkStripClicks();
    checkClosingItems();
    checkPresets();
    checkShippedPresets();
    checkKnobRings();
    checkRingsGoDark();
    checkRingLights();
    checkKnobsLand();
    checkModInputs();
    checkNameEdits();
    checkRename();
    checkChannelDisplayMenu();
    checkChannelDisplayClicks();
    checkPluginSettings();
    checkPanelMenu();
    checkComponentSvgsDrawable();
    checkComponentColors();
    checkThemeFilePicks();
    checkFilesOpenThroughRack();
    checkPanelSwitches();
    checkLitArcsOverTrack();
    checkSilkscreenDrawing();
    checkLitLightsOverBody();
    checkThemes();
    checkUserThemes();
    checkImportThemeFile();
    checkMissingTheme();
    checkUserThemesReadAsModulesAdd();
    checkBlankMenu();
    checkTestComponents();
    checkBlankPatch();
    checkBlankResize();
    checkPanelWidgets();
    checkColors();
    checkReadouts();
    checkSideMargins();
    checkJoinedPanels();
    checkJoinedThemes();
    checkRainbowPanels();
    checkBandedPrint();
    checkBypassLook();
    checkModuleMenu();
    checkChannelsMenu();
    checkChannelInputs();
    checkJacksDuringFade();
    checkOutDropsDuringFade();
    checkChangeGates();
    checkChangeGateMenu();
    checkUndoSliderDrag();
    checkSliderOwnsItsQuantity();
    checkUndoFiresNoChange();
    checkBypass();
    if (failures) { std::fprintf(stderr, "Module checks FAILED: %d check(s)\n", failures); return 1; }
    std::printf("Module checks passed.\n");
    return 0;
}
