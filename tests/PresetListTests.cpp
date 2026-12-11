// The presets' lists (PresetList), as Rack's own Preset menu lists a folder: which files are listed, the names shown,
// each folder's order and its subfolders, and where PRESET's arrows go across the user's and the factory's presets.
// module_check checks the menu and the arrows through the module, with preset files in a test folder.
#include "../src/core/PresetList.hpp"
#include <cstdio>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    if (!ok) { std::fprintf(stderr, "  Preset list test failed: %s\n", what.c_str()); ++failures; }
}

using hi::dsp::PresetEntry;
using hi::dsp::PresetPick;

// A preset's name drops its extension and a leading number and `_`, as Rack's menu shows it, and nothing else.
void testNames() {
    struct Name { std::string path; std::string name; };
    const Name cases[] = {
        {"01_Major triad.vcvm", "Major triad"}, {"02_Chords/01_Major triad.vcvm", "Major triad"}, {"02_Chords", "Chords"},
        {"My pad.vcvm", "My pad"}, {"2026 song.vcvm", "2026 song"}, {"_Odd.vcvm", "_Odd"}, {"12_.vcvm", ""},
        {"v1.2 pad.vcvm", "v1.2 pad"},
    };
    for (const Name& n : cases)
        check(hi::dsp::presetName(n.path) == n.name, "\"" + n.path + "\" shows as \"" + hi::dsp::presetName(n.path) + "\", not \"" + n.name + "\"");
}

// Only `.vcvm` files are listed, and never Rack's default preset, template.vcvm, at any level.
void testListed() {
    struct Listed { std::string path; bool listed; };
    const Listed cases[] = {
        {"Pad.vcvm", true}, {"Chords/Pad.vcvm", true}, {"template.vcvm", false}, {"Chords/template.vcvm", false},
        {"Pad.json", false}, {"Pad.VCVM", false}, {"readme.txt", false}, {".vcvm", false},
    };
    for (const Listed& l : cases) check(hi::dsp::isListedPreset(l.path) == l.listed, "\"" + l.path + "\" is " + (l.listed ? "" : "not ") + "listed");
}

// A menu's entry names, a subfolder's in brackets after its name.
std::string menuText(const std::vector<PresetEntry>& menu) {
    std::string text;
    for (const PresetEntry& e : menu) {
        if (!text.empty()) text += ", ";
        text += e.name;
        if (e.folder) text += " [" + menuText(e.entries) + "]";
    }
    return text;
}

// A folder's menu holds its presets and each subfolder holding one, at any depth, every level sorted byte by byte as
// Rack sorts a folder: numbers before capitals before small letters, and a folder before a file whose name it starts.
void testMenu() {
    const std::vector<std::string> files = {
        "02_Chords/02_Minor seventh.vcvm", "01_Glides/01_Portamento.vcvm", "02_Chords/01_Major triad.vcvm", "My pad.vcvm",
        "template.vcvm", "readme.txt", "Empty/notes.txt", "apple.vcvm", "Zed.vcvm", "Deep/Deeper/Low.vcvm", "Deep x.vcvm",
        "My pad.vcvm",
    };
    const std::string want = "Glides [Portamento], Chords [Major triad, Minor seventh], Deep [Deeper [Low]], Deep x, My pad, Zed, apple";
    const std::string text = menuText(hi::dsp::presetMenu(files));
    check(text == want, "the menu reads \"" + text + "\", not \"" + want + "\"");
    check(hi::dsp::presetMenu(std::vector<std::string>()).empty(), "an empty folder has an empty menu");
}

// The order the arrows step through is the menu's, each subfolder's presets in its place.
void testOrder() {
    const std::vector<std::string> order = hi::dsp::presetOrder(hi::dsp::presetMenu({"b.vcvm", "A/2.vcvm", "a.vcvm", "A/1.vcvm"}));
    const std::vector<std::string> want = {"A/1.vcvm", "A/2.vcvm", "a.vcvm", "b.vcvm"};
    check(order == want, "the presets run through the subfolder first, then the folder's own");
}

PresetPick pick(int folder, const std::string& file) {
    PresetPick p;
    p.folder = folder;
    p.file = file;
    return p;
}

std::string pickText(const PresetPick& p) {
    return p.picked() ? std::string(p.folder == hi::dsp::kUserPresets ? "user " : "factory ") + p.file : "none";
}

// PRESET's arrows run through the user's presets, then the factory's, wrapping, and from none picked, or a preset
// that's gone, start at either end; with no presets at all they pick none.
void testStep() {
    const std::vector<PresetEntry> user = hi::dsp::presetMenu({"b.vcvm", "a.vcvm"});
    const std::vector<PresetEntry> factory = hi::dsp::presetMenu({"02_Y.vcvm", "01_X/1.vcvm"});
    struct Step { std::string what; PresetPick from; int direction; std::string to; };
    PresetPick changedB = pick(hi::dsp::kUserPresets, "b.vcvm");
    changedB.fingerprint = 42;
    const Step steps[] = {
        {"none", PresetPick(), 1, "user a.vcvm"}, {"none", PresetPick(), -1, "factory 02_Y.vcvm"},
        {"user a", pick(hi::dsp::kUserPresets, "a.vcvm"), 1, "user b.vcvm"},
        {"user b, with its fingerprint", changedB, 1, "factory 01_X/1.vcvm"},
        {"factory Y", pick(hi::dsp::kFactoryPresets, "02_Y.vcvm"), 1, "user a.vcvm"},
        {"user a", pick(hi::dsp::kUserPresets, "a.vcvm"), -1, "factory 02_Y.vcvm"},
        {"a user preset that's gone", pick(hi::dsp::kUserPresets, "gone.vcvm"), 1, "user a.vcvm"},
        {"a factory preset named as a user one", pick(hi::dsp::kFactoryPresets, "a.vcvm"), -1, "factory 02_Y.vcvm"},
    };
    for (const Step& s : steps) {
        const PresetPick to = hi::dsp::stepPreset(user, factory, s.from, s.direction);
        check(pickText(to) == s.to && to.fingerprint == 0,
              std::string(s.direction > 0 ? "▶" : "◀") + " from " + s.what + " goes to " + pickText(to) + ", not " + s.to + ", with no fingerprint yet");
    }
    check(pickText(hi::dsp::stepPreset(std::vector<PresetEntry>(), factory, PresetPick(), 1)) == "factory 01_X/1.vcvm",
          "with no user presets, ▶ from none goes to the first factory preset");
    check(!hi::dsp::stepPreset(std::vector<PresetEntry>(), std::vector<PresetEntry>(), PresetPick(), 1).picked(),
          "with no presets at all, ▶ picks none");
}

} // namespace

namespace pqtests {
int run_preset_list_tests() {
    failures = 0;
    testNames();
    testListed();
    testMenu();
    testOrder();
    testStep();
    if (failures) std::fprintf(stderr, "Preset list tests FAILED: %d check(s)\n", failures);
    return failures ? 1 : 0;
}
}
