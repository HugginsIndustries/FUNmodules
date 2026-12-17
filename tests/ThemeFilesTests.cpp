// Theme files, without Rack (Themes users build in docs/design.md): the plugin's own themes in res/themes/, each locked to
// the look its theme gives, Light and Dark, the components' colors and Match theme's, in index.json's order; a theme
// file's id; the files the reader refuses; a theme written and read back the same; the theme library's loading, which
// leaves out a file it can't read and names it; the user's themes, listed by name, a reserved id refused; and a missing
// theme's fallback. PanelTests checks the looks the panel draws from the themes, and LitDisplaysTests Match theme's
// colors.
#include "../src/core/LitColors.hpp"
#include "../src/core/PanelArch.hpp"
#include "../src/core/PanelTheme.hpp"
#include "../src/core/ThemeFiles.hpp"
#include "../src/core/ThemeLibrary.hpp"
#include "TestFiles.hpp"
#include <cstdio>
#include <map>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    if (!ok) { std::fprintf(stderr, "  Theme files test failed: %s\n", what.c_str()); ++failures; }
}

using hi::ui::ComponentRole;
using hi::ui::LitColor;
using hi::ui::PanelColor;
using hi::ui::Paint;
using hi::ui::PanelLook;
using hi::ui::ThemeFile;
using hi::ui::ThemeMode;

// Rainbow's arch's bands, Red outermost to Violet innermost, and each band's display color, the display color of its
// name (Rainbow theme in docs/design.md)
const PanelColor kRainbowBands[hi::ui::kArchBands] = {PanelColor::Red, PanelColor::Orange, PanelColor::Yellow,
                                                      PanelColor::Green, PanelColor::Blue, PanelColor::Indigo,
                                                      PanelColor::Violet};
const LitColor kRainbowLit[hi::ui::kArchBands] = {LitColor::Red, LitColor::Orange, LitColor::Yellow, LitColor::Green,
                                                  LitColor::Blue, LitColor::Indigo, LitColor::Violet};

// Each of the plugin's own themes as Panel theme and Rainbow theme draw it, in the order "Color ▸" lists them: its id,
// its name, and its color, the paint Light draws the panel in and Dark prints in, each of the eight its own panel color
// with Match theme in its own display color, and Rainbow the arch, Match theme in each band's.
struct Shipped {
    const char* id;
    const char* name;
    bool arch;
    PanelColor color;
    LitColor match;
};
const Shipped kShipped[] = {
    {"white", "White", false, PanelColor::White, LitColor::White},
    {"red", "Red", false, PanelColor::Red, LitColor::Red},
    {"orange", "Orange", false, PanelColor::Orange, LitColor::Orange},
    {"yellow", "Yellow", false, PanelColor::Yellow, LitColor::Yellow},
    {"green", "Green", false, PanelColor::Green, LitColor::Green},
    {"blue", "Blue", false, PanelColor::Blue, LitColor::Blue},
    {"indigo", "Indigo", false, PanelColor::Indigo, LitColor::Indigo},
    {"violet", "Violet", false, PanelColor::Violet, LitColor::Violet},
    {"rainbow", "Rainbow", true, PanelColor::Black, LitColor::White},
};

// The paint of `s`'s color
Paint paintOf(const Shipped& s) { return s.arch ? Paint(kRainbowBands) : Paint(s.color); }
// `s`'s look in `mode`: Light its paint with Black print, and Dark a Black panel printed in its paint (Panel theme)
PanelLook lookOf(const Shipped& s, ThemeMode mode) {
    return mode == ThemeMode::Dark ? PanelLook{PanelColor::Black, paintOf(s)} : PanelLook{paintOf(s), PanelColor::Black};
}
// The display color Match theme lights a part over band `band` in on `s`
LitColor matchOf(const Shipped& s, int band) { return s.arch ? kRainbowLit[band] : s.match; }

const ComponentRole kRoles[] = {ComponentRole::Knob, ComponentRole::InputJack, ComponentRole::OutputJack, ComponentRole::Screw};
const ThemeMode kLooks[] = {ThemeMode::Light, ThemeMode::Dark};

// Whether looks `a` and `b` paint each component role the same over every band
bool sameComponents(const PanelLook& a, const PanelLook& b) {
    for (ComponentRole role : kRoles)
        for (int band = 0; band < hi::ui::kArchBands; ++band)
            if (hi::ui::roleColor(a, role).at(band) != hi::ui::roleColor(b, role).at(band)) return false;
    return true;
}

// res/themes/ reads with no file refused, in index.json's order, and each theme gives the look its theme draws, Light
// and Dark, the same components' colors, by their roles, with no picks of its own, and Match theme's display color over
// every band.
void testShippedThemes() {
    const std::vector<std::string> reasons = hi::ui::loadShippedThemes(PQ_THEME_FILES, pqtests::readTestFile);
    for (const std::string& reason : reasons) check(false, "res/themes/ reads: " + reason);
    const std::vector<ThemeFile>& themes = hi::ui::shippedThemes();
    const size_t count = sizeof(kShipped) / sizeof(kShipped[0]);
    check(themes.size() == count, "res/themes/ holds the plugin's nine themes");
    for (size_t i = 0; i < count && i < themes.size(); ++i) {
        const Shipped& s = kShipped[i];
        const ThemeFile& t = themes[i];
        check(t.id == s.id && t.name == s.name, std::string(s.name) + " is theme " + std::to_string(i + 1) + ", " + s.id + ".json");
        check(hi::ui::findTheme(s.id) == &t, std::string(s.name) + " is found by its id");
        for (ThemeMode mode : kLooks) {
            const std::string what = std::string(s.name) + " " + hi::ui::themeModeName(mode);
            const PanelLook look = t.look(mode).paints;
            check(look == lookOf(s, mode), what + " draws its theme's look");
            check(t.look(mode).picks == hi::ui::ComponentPicks() && sameComponents(look, lookOf(s, mode)),
                  what + "'s components take their roles' colors");
        }
        bool match = true;
        for (int band = 0; band < hi::ui::kArchBands; ++band) match = match && t.matchColor(band) == matchOf(s, band);
        check(match, std::string(s.name) + "'s Match theme lights in its display color over every band");
    }
}

// A theme file is a file whose name ends ".json", and its id is its file's name without it.
void testThemeIds() {
    check(hi::ui::themeIdOf("/plugins/FUNmodules/res/themes/orange.json") == "orange", "a theme's id is its file's name");
    check(hi::ui::themeIdOf("C:\\Rack\\FUNmodules\\themes\\Sunset.json") == "Sunset", "a Windows path's theme takes its file's name");
    check(hi::ui::themeIdOf("rainbow.json") == "rainbow", "a bare file's theme takes its name");
    check(hi::ui::isThemeFile("C:\\Rack\\FUNmodules\\themes\\Sunset.json") && !hi::ui::isThemeFile("themes/notes.txt") &&
              !hi::ui::isThemeFile("themes/.json"),
          "a theme file's name ends .json after a name of its own");
}

// A theme with every field: an arch, its Dark look printed in it, both looks' every group pick, two corners' and two
// modules' parts, and Match theme on the arch
ThemeFile fullTheme() {
    ThemeFile t;
    t.id = "sunset";
    t.name = "Sunset – Ünïcode";
    t.hasArch = true;
    const PanelColor bands[hi::ui::kArchBands] = {PanelColor::Violet, PanelColor::Red, PanelColor::Orange,
                                                  PanelColor::Yellow, PanelColor::White, PanelColor::Yellow,
                                                  PanelColor::Orange};
    for (int b = 0; b < hi::ui::kArchBands; ++b) t.archBands[b] = bands[b];
    t.light.paints = PanelLook{PanelColor::Yellow, PanelColor::Black};
    t.light.picks.knobs = PanelColor::White;
    t.light.picks.inputs = PanelColor::Black;
    t.light.picks.outputs = PanelColor::Red;
    t.light.picks.screws = PanelColor::Indigo;
    t.light.picks.screwCorners[(int)hi::ui::ScrewCorner::TopLeft] = PanelColor::Red;
    t.light.picks.screwCorners[(int)hi::ui::ScrewCorner::BottomRight] = PanelColor::Green;
    t.light.picks.modules["PolyQuanta"]["CHANGE 1"] = PanelColor::Red;
    t.light.picks.modules["PolyQuanta"]["Channel 2"] = PanelColor::Blue;
    t.light.picks.modules["Blank"]["Top left screw"] = PanelColor::Violet;
    t.dark.paints = PanelLook{PanelColor::Black, Paint(t.archBands)};
    t.dark.picks.outputs = PanelColor::White;
    t.match.arch = true;
    return t;
}

// themeFromJson of the JSON `text`, which should be refused, leaving the theme read into as it was, with a reason
void checkRefused(const char* text, const std::string& what) {
    json_error_t error;
    json_t* root = json_loads(text, 0, &error);
    check(root != nullptr, what + ": the test's JSON parses");
    ThemeFile theme = fullTheme(), before = theme;
    std::string reason;
    check(!hi::ui::themeFromJson(root, "bad", theme, reason) && theme == before && !reason.empty(), what + " is refused, with a reason");
    if (root) json_decref(root);
}

// A file that isn't a theme is refused, with a reason: one that isn't an object, lacks a name, a look or either of a
// look's paints, names something not a color anywhere, names Black as a band or as Match theme's color, or names the
// arch without one; and text that isn't JSON. A key the reader doesn't know is left out.
void testRefusals() {
    const char* look = "{\"panel\": \"orange\", \"silkscreen\": \"black\"}";
    const std::string looks = std::string("\"light\": ") + look + ", \"dark\": " + look;
    const std::string arch = "\"arch\": {\"shape\": \"arch\", \"bands\": [\"red\", \"orange\", \"yellow\", \"green\", \"blue\", \"indigo\", \"violet\"]}";
    struct Case { std::string text, what; };
    const std::vector<Case> cases = {
        {"[\"orange\"]", "a list"},
        {"{" + looks + ", \"match\": \"orange\"}", "a theme with no name"},
        {"{\"name\": \"\", " + looks + ", \"match\": \"orange\"}", "a theme with an empty name"},
        {"{\"name\": 7, " + looks + ", \"match\": \"orange\"}", "a theme whose name isn't text"},
        {std::string("{\"name\": \"X\", \"dark\": ") + look + ", \"match\": \"orange\"}", "a theme with no Light look"},
        {std::string("{\"name\": \"X\", \"light\": ") + look + ", \"match\": \"orange\"}", "a theme with no Dark look"},
        {std::string("{\"name\": \"X\", \"light\": \"orange\", \"dark\": ") + look + ", \"match\": \"orange\"}", "a look that isn't an object"},
        {std::string("{\"name\": \"X\", \"light\": {\"silkscreen\": \"black\"}, \"dark\": ") + look + ", \"match\": \"orange\"}", "a look with no panel color"},
        {std::string("{\"name\": \"X\", \"light\": ") + look + ", \"dark\": {\"panel\": \"black\"}, \"match\": \"orange\"}", "a look with no silkscreen color"},
        {std::string("{\"name\": \"X\", \"light\": {\"panel\": \"pink\", \"silkscreen\": \"black\"}, \"dark\": ") + look + ", \"match\": \"orange\"}", "an unknown panel color"},
        {std::string("{\"name\": \"X\", \"light\": {\"panel\": 3, \"silkscreen\": \"black\"}, \"dark\": ") + look + ", \"match\": \"orange\"}", "a panel color that isn't a word"},
        {std::string("{\"name\": \"X\", \"light\": ") + look + ", \"dark\": {\"panel\": \"black\", \"silkscreen\": \"Orange\"}, \"match\": \"orange\"}", "a color's word in capitals"},
        {std::string("{\"name\": \"X\", \"light\": {\"panel\": \"arch\", \"silkscreen\": \"black\"}, \"dark\": ") + look + ", \"match\": \"orange\"}", "a paint on the arch with no arch"},
        {std::string("{\"name\": \"X\", \"light\": {\"panel\": \"orange\", \"silkscreen\": \"black\", \"knobs\": \"pink\"}, \"dark\": ") + look + ", \"match\": \"orange\"}", "an unknown knobs' color"},
        {std::string("{\"name\": \"X\", \"light\": {\"panel\": \"orange\", \"silkscreen\": \"black\", \"inputs\": \"arch\"}, \"dark\": ") + look + ", " + arch + ", \"match\": \"orange\"}", "a component on the arch"},
        {std::string("{\"name\": \"X\", \"light\": ") + look + ", \"dark\": {\"panel\": \"black\", \"silkscreen\": \"orange\", \"outputs\": \"gold\"}, \"match\": \"orange\"}", "an unknown outputs' color"},
        {std::string("{\"name\": \"X\", \"light\": {\"panel\": \"orange\", \"silkscreen\": \"black\", \"screws\": \"\"}, \"dark\": ") + look + ", \"match\": \"orange\"}", "an empty screws' color"},
        {std::string("{\"name\": \"X\", \"light\": {\"panel\": \"orange\", \"silkscreen\": \"black\", \"screwCorners\": {\"topRight\": \"pink\"}}, \"dark\": ") + look + ", \"match\": \"orange\"}", "an unknown screw corner's color"},
        {std::string("{\"name\": \"X\", \"light\": {\"panel\": \"orange\", \"silkscreen\": \"black\", \"screwCorners\": \"red\"}, \"dark\": ") + look + ", \"match\": \"orange\"}", "screw corners that aren't an object"},
        {std::string("{\"name\": \"X\", \"light\": {\"panel\": \"orange\", \"silkscreen\": \"black\", \"modules\": {\"PolyQuanta\": {\"CHANGE 1\": \"pink\"}}}, \"dark\": ") + look + ", \"match\": \"orange\"}", "an unknown part's color"},
        {std::string("{\"name\": \"X\", \"light\": {\"panel\": \"orange\", \"silkscreen\": \"black\", \"modules\": {\"PolyQuanta\": \"red\"}}, \"dark\": ") + look + ", \"match\": \"orange\"}", "a module's parts that aren't an object"},
        {std::string("{\"name\": \"X\", \"light\": {\"panel\": \"orange\", \"silkscreen\": \"black\", \"modules\": [\"PolyQuanta\"]}, \"dark\": ") + look + ", \"match\": \"orange\"}", "modules that aren't an object"},
        {"{\"name\": \"X\", " + looks + ", \"arch\": {\"shape\": \"circle\", \"bands\": [\"red\", \"orange\", \"yellow\", \"green\", \"blue\", \"indigo\", \"violet\"]}, \"match\": \"orange\"}", "an arch of another shape"},
        {"{\"name\": \"X\", " + looks + ", \"arch\": {\"bands\": [\"red\", \"orange\", \"yellow\", \"green\", \"blue\", \"indigo\", \"violet\"]}, \"match\": \"orange\"}", "an arch with no shape"},
        {"{\"name\": \"X\", " + looks + ", \"arch\": {\"shape\": \"arch\", \"bands\": [\"red\", \"orange\", \"yellow\", \"green\", \"blue\", \"indigo\"]}, \"match\": \"orange\"}", "an arch of six bands"},
        {"{\"name\": \"X\", " + looks + ", \"arch\": {\"shape\": \"arch\", \"bands\": [\"red\", \"orange\", \"yellow\", \"green\", \"blue\", \"indigo\", \"violet\", \"red\"]}, \"match\": \"orange\"}", "an arch of eight bands"},
        {"{\"name\": \"X\", " + looks + ", \"arch\": {\"shape\": \"arch\", \"bands\": [\"red\", \"orange\", \"yellow\", \"black\", \"blue\", \"indigo\", \"violet\"]}, \"match\": \"orange\"}", "a Black band"},
        {"{\"name\": \"X\", " + looks + ", \"arch\": {\"shape\": \"arch\", \"bands\": [\"red\", \"orange\", \"yellow\", \"green\", \"blue\", \"indigo\", \"pink\"]}, \"match\": \"orange\"}", "an unknown band color"},
        {"{\"name\": \"X\", " + looks + "}", "a theme with no Match theme color"},
        {"{\"name\": \"X\", " + looks + ", \"match\": \"black\"}", "Match theme in Black"},
        {"{\"name\": \"X\", " + looks + ", \"match\": \"pink\"}", "Match theme in an unknown color"},
        {"{\"name\": \"X\", " + looks + ", \"match\": \"arch\"}", "Match theme on the arch with no arch"},
    };
    for (const Case& c : cases) checkRefused(c.text.c_str(), c.what);

    // Text that isn't JSON is refused, and a key the reader doesn't know is left out
    ThemeFile theme = fullTheme(), before = theme;
    std::string reason;
    check(!hi::ui::themeFromText("{\"name\": \"Broken\", ", "broken", theme, reason) && theme == before && !reason.empty(),
          "a file that isn't JSON is refused, with a reason");
    json_t* extra = json_loads(("{\"name\": \"X\", \"author\": \"someone\", " + looks + ", \"match\": \"orange\"}").c_str(), 0, nullptr);
    check(hi::ui::themeFromJson(extra, "x", theme, reason) && theme.name == "X", "a key the reader doesn't know is left out");
    json_decref(extra);
}

// A theme with every field, written to JSON or to its file's text, reads back the same, its name's letters outside
// ASCII included; and each shipped theme, written and read back, is the same.
void testRoundTrip() {
    const ThemeFile full = fullTheme();
    json_t* root = hi::ui::themeToJson(full);
    ThemeFile read;
    std::string reason;
    check(hi::ui::themeFromJson(root, full.id, read, reason) && read == full, "a theme with every field reads back the same from its JSON");
    check(json_object_get(root, "id") == nullptr, "a theme's JSON doesn't hold its id, its file's name");
    json_decref(root);
    ThemeFile plain = full;
    plain.hasArch = false;
    plain.dark.paints.silkscreen = PanelColor::Yellow;
    plain.match = hi::ui::MatchColor();
    plain.match.color = LitColor::Yellow;
    root = hi::ui::themeToJson(plain);
    check(json_object_get(root, "arch") == nullptr, "a theme with no arch writes none");
    check(hi::ui::themeFromJson(root, plain.id, read, reason) && read == plain, "a theme with no arch reads back the same");
    json_decref(root);
    const std::string text = hi::ui::themeToText(full);
    read = ThemeFile();
    check(hi::ui::themeFromText(text, full.id, read, reason) && read == full, "a theme's file's text reads back the same");
    check(text.find("\n  \"light\": {") != std::string::npos, "a theme's file's text is indented by two spaces");
    for (const ThemeFile& t : hi::ui::shippedThemes()) {
        json_t* shipped = hi::ui::themeToJson(t);
        ThemeFile again;
        check(hi::ui::themeFromJson(shipped, t.id, again, reason) && again == t, t.name + " reads back the same once written");
        json_decref(shipped);
    }
}

// The files testLoading's reader holds, by path, in place of a folder's
std::map<std::string, std::string> fakeFiles;

// Reads `path`'s text from fakeFiles, as a reader of a folder's files does, and whether it's there
bool readFakeFile(const std::string& path, std::string& text) {
    const auto file = fakeFiles.find(path);
    if (file == fakeFiles.end()) return false;
    text = file->second;
    return true;
}

// Loading a folder's themes, each file read through the reader it's given, leaves out each file it can't read or
// that isn't a theme, naming it, and keeps the index's order; it reads in place of the themes read before.
void testLoading() {
    const std::string looks = "\"light\": {\"panel\": \"green\", \"silkscreen\": \"black\"}, \"dark\": {\"panel\": \"black\", \"silkscreen\": \"green\"}";
    fakeFiles = {{"themes/index.json", "{\"themes\": [\"moss\", \"broken\", \"gone\", \"fern\"]}"},
                 {"themes/moss.json", "{\"name\": \"Moss\", " + looks + ", \"match\": \"green\"}"},
                 {"themes/broken.json", "{\"name\": \"Broken\", "},
                 {"themes/fern.json", "{\"name\": \"Fern\", " + looks + ", \"match\": \"green\"}"}};
    const std::vector<std::string> reasons = hi::ui::loadShippedThemes("themes", readFakeFile);
    const std::vector<ThemeFile>& themes = hi::ui::shippedThemes();
    check(themes.size() == 2 && themes[0].id == "moss" && themes[1].id == "fern", "the themes read keep the index's order, without those refused");
    ThemeFile notRead;
    std::string brokenReason;
    hi::ui::themeFromText(fakeFiles["themes/broken.json"], "broken", notRead, brokenReason);
    check(reasons.size() == 2 && !brokenReason.empty() && reasons[0] == "broken.json: " + brokenReason &&
              reasons[1] == std::string("gone.json: ") + hi::ui::kUnreadableThemeReason,
          "each theme left out is named, with its reason: one that isn't JSON and one that isn't there");
    check(hi::ui::findTheme("orange") == nullptr && hi::ui::findTheme("moss") == &themes[0], "the themes read take the place of those read before");
    fakeFiles = {{"themes/index.json", "{\"list\": []}"}};
    check(hi::ui::loadShippedThemes("themes", readFakeFile).size() == 1 && hi::ui::shippedThemes().empty(), "an index that lists no themes is refused");
    fakeFiles.clear();
    check(hi::ui::loadShippedThemes("themes", readFakeFile).size() == 1 && hi::ui::shippedThemes().empty(), "a folder with no index reads no themes");
    // The shipped themes again, for the tests after these
    hi::ui::loadShippedThemes(PQ_THEME_FILES, pqtests::readTestFile);
}

// A theme file's text named `name`, its Light look a `color` panel with black print and its Dark look the reverse
std::string userThemeText(const std::string& name, const std::string& color) {
    return "{\"name\": \"" + name + "\", \"light\": {\"panel\": \"" + color + "\", \"silkscreen\": \"black\"}, " +
           "\"dark\": {\"panel\": \"black\", \"silkscreen\": \"" + color + "\"}, \"match\": \"" + color + "\"}";
}

// The ids of the user's themes read, in their order
std::vector<std::string> userIds() {
    std::vector<std::string> ids;
    for (const ThemeFile& theme : hi::ui::userThemes()) ids.push_back(theme.id);
    return ids;
}

// The user's themes, read from their folder's files (Themes users build in docs/design.md): each ".json" file that's a
// theme, by name, then by id, after the plugin's own, which keep their ids, so a file taking a shipped theme's id or
// "default" is left out, with its reason, as is one that isn't a theme or can't be read, and a file of another kind is
// passed over. A read takes the place of the one before, and the revision goes up only when the themes read change.
void testUserThemes() {
    fakeFiles = {{"user/zest.json", userThemeText("Zest", "yellow")},
                 {"user/banana.json", userThemeText("Banana", "yellow")},
                 {"user/apple.json", userThemeText("apple", "green")},
                 {"user/Orange.json", userThemeText("My Orange", "red")},
                 {"user/broken.json", "{\"name\": "},
                 {"user/orange.json", userThemeText("Fake Orange", "blue")},
                 {"user/default.json", userThemeText("Default", "blue")},
                 {"user/notes.txt", "not a theme"}};
    std::vector<std::string> paths;
    for (const auto& file : fakeFiles) paths.push_back(file.first);
    paths.push_back("user/gone.json");
    const unsigned before = hi::ui::themesRevision();
    const std::vector<std::string> reasons = hi::ui::loadUserThemes(paths, readFakeFile);
    check(userIds() == std::vector<std::string>({"apple", "banana", "Orange", "zest"}),
          "the user's themes read are listed by name, as a reader reads them, apple, Banana, My Orange and Zest");
    auto reasonFor = [&reasons](const std::string& file) {
        for (const std::string& r : reasons)
            if (r.compare(0, file.size() + 2, file + ": ") == 0) return r.substr(file.size() + 2);
        return std::string();
    };
    ThemeFile notRead;
    std::string brokenReason;
    hi::ui::themeFromText(fakeFiles["user/broken.json"], "broken", notRead, brokenReason);
    check(reasons.size() == 4 && !brokenReason.empty() && reasonFor("broken.json") == brokenReason &&
              reasonFor("orange.json") == hi::ui::reservedThemeReason("orange") &&
              reasonFor("default.json") == hi::ui::reservedThemeReason("default") &&
              reasonFor("gone.json") == hi::ui::kUnreadableThemeReason,
          "a file that isn't a theme, takes a shipped theme's id or \"default\", or can't be read is left out with its reason, "
          "and a file of another kind passed over");
    const ThemeFile* shippedOrange = hi::ui::findTheme("orange");
    const ThemeFile* userOrange = hi::ui::findTheme("Orange");
    check(shippedOrange && shippedOrange->name == "Orange" && userOrange && userOrange->name == "My Orange" &&
              hi::ui::reservedThemeReason("Orange").empty(),
          "a shipped theme's id keeps naming it, and a user's \"Orange\" is a theme of its own");
    check(hi::ui::themesRevision() != before, "reading the user's themes moves the revision on");
    const unsigned read = hi::ui::themesRevision();
    hi::ui::loadUserThemes(paths, readFakeFile);
    check(hi::ui::themesRevision() == read, "reading the same themes again leaves the revision as it was");
    fakeFiles["user/zest.json"] = userThemeText("Zest", "violet");
    hi::ui::loadUserThemes(paths, readFakeFile);
    const ThemeFile* zest = hi::ui::findTheme("zest");
    check(hi::ui::themesRevision() != read && zest && zest->light.paints.panel == Paint(PanelColor::Violet),
          "a theme read again with other colors under the same id moves the revision on and shows its new colors");
    hi::ui::loadUserThemes(std::vector<std::string>(), readFakeFile);
    check(hi::ui::userThemes().empty() && !hi::ui::findTheme("zest"), "a read of an empty folder takes the place of the themes read before");
}

// A missing theme, one no theme read has, such as a user's whose file has gone (Themes users build in
// docs/design.md): a panel shows the plugin default's theme in its place, or Orange, the plugin's first default, while
// the default is missing too; its name is its id, and "Theme ▸" marks it missing.
void testMissingThemes() {
    using hi::ui::Theme;
    using hi::ui::ThemeMode;
    const Theme pluginDefault = hi::ui::defaultTheme();
    hi::ui::setDefaultTheme(Theme("blue", ThemeMode::Auto));
    check(hi::ui::themeMissing("sunset") && !hi::ui::themeMissing("orange") && !hi::ui::themeMissing(""),
          "a theme no theme read has is missing, a shipped one and Default's never");
    check(hi::ui::themeOf("sunset").id == "blue" && hi::ui::themeDisplayColor("sunset", 0) == hi::ui::themeDisplayColor("blue", 0),
          "a missing theme shows the plugin default's, its looks and its Match theme color");
    check(hi::ui::themeName("sunset") == "sunset" && hi::ui::themeText(Theme("sunset", ThemeMode::Dark), hi::ui::defaultTheme()) == "sunset (missing), Dark",
          "a missing theme is named by its id, and Theme ▸ marks it missing");
    hi::ui::setDefaultTheme(Theme("gone", ThemeMode::Default));
    check(hi::ui::themeOf("sunset").id == "orange" && hi::ui::themeOf("").id == "orange",
          "while the plugin's default is missing too, a missing theme and Default show Orange");
    check(hi::ui::themeText(Theme(), hi::ui::defaultTheme()) == "Default gone (missing), Default Auto",
          "Theme ▸ marks a missing default missing");
    hi::ui::setDefaultTheme(pluginDefault);
}

} // namespace

namespace pqtests {
// Returns 0 when every theme files test passes.
int run_theme_files_tests() {
    failures = 0;
    testShippedThemes();
    testThemeIds();
    testRefusals();
    testRoundTrip();
    testLoading();
    testUserThemes();
    testMissingThemes();
    if (failures) std::fprintf(stderr, "Theme files tests: %d failed\n", failures);
    return failures ? 1 : 0;
}
} // namespace pqtests
