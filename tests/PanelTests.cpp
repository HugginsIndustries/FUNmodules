// The panel every module shares, without Rack: where its screws go by its width (Panel screws in docs/design.md) and in
// a set of joined panels, and which modules side by side join into a set (Joined panels), the
// theme's colors and modes with their names and words, the theme a module's pick shows by the plugin's default and
// Rack's dark panel setting, "Theme ▸"'s text for a pick, the plugin's default, which starts as Orange in Auto (Panel
// theme), the pick a module joined to a main module shows (Joined panels), the nine panel colors, the look each theme shown draws in, and the color each knob,
// jack and screw takes from a look (Component art), and Rainbow's arch, its shape by its set's width, the band behind a
// point and a part, and its colors (Rainbow theme). PatchJsonTests checks the default in the plugin's settings JSON, and module_check
// drives the Theme item and the real settings callbacks through the modules.
#include "../src/core/PanelArch.hpp"
#include "../src/core/PanelScrews.hpp"
#include "../src/core/PanelSets.hpp"
#include "../src/core/PanelTheme.hpp"
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    if (!ok) { std::fprintf(stderr, "  Panel test failed: %s\n", what.c_str()); ++failures; }
}

using hi::ui::Theme;
using hi::ui::ThemeColor;
using hi::ui::ThemeMode;

// A theme's name, such as "Orange Dark", for a check's message
std::string nameOf(Theme t) { return std::string(hi::ui::themeColorName(t.color)) + " " + hi::ui::themeModeName(t.mode); }

// Each width's screws, by Panel screws: 1 HP one at the top and one at the bottom, in line; 2 to 8 HP top left and
// bottom right; 9 to 13 HP each corner; 14 HP and wider four, each 1 HP in from the side edges. Every centre is on a
// half HP, over one of the rail's holes.
void testScrewPlaces() {
    struct Case { int hp; std::vector<hi::ui::ScrewPlace> screws; };
    const Case cases[] = {
        {1, {{0.5f, true}, {0.5f, false}}},
        {2, {{0.5f, true}, {1.5f, false}}},
        {8, {{0.5f, true}, {7.5f, false}}},
        {9, {{0.5f, true}, {8.5f, true}, {0.5f, false}, {8.5f, false}}},
        {13, {{0.5f, true}, {12.5f, true}, {0.5f, false}, {12.5f, false}}},
        {14, {{1.5f, true}, {12.5f, true}, {1.5f, false}, {12.5f, false}}},
        {50, {{1.5f, true}, {48.5f, true}, {1.5f, false}, {48.5f, false}}},
    };
    for (const Case& c : cases) {
        const std::vector<hi::ui::ScrewPlace> got = hi::ui::screwPlaces(c.hp);
        bool same = got.size() == c.screws.size();
        for (size_t i = 0; same && i < got.size(); ++i)
            same = got[i].xHp == c.screws[i].xHp && got[i].top == c.screws[i].top;
        check(same, std::to_string(c.hp) + " HP places its screws by the rule");
    }
}

// A set of joined panels places its screws as one panel of its whole width, and each panel shows those on its own HPs,
// from its own left edge: a 2 HP Blank each side of PolyQuanta's 50 HP holds them in its inner corners, the left one's
// right and the right one's left, and PolyQuanta none; a 1 HP Blank each side holds none, and PolyQuanta all four, in
// its corners; two 1 HP Blanks, 2 HP, the top left on the left one and the bottom right on the right one. A panel alone
// shows its own width's screws.
void testJoinedScrewPlaces() {
    using Places = std::vector<hi::ui::ScrewPlace>;
    struct Case { const char* what; int setHp, offsetHp, ownHp; Places screws; };
    const Case cases[] = {
        {"the left 2 HP Blank beside PolyQuanta", 54, 0, 2, {{1.5f, true}, {1.5f, false}}},
        {"PolyQuanta between 2 HP Blanks", 54, 2, 50, {}},
        {"the right 2 HP Blank beside PolyQuanta", 54, 52, 2, {{0.5f, true}, {0.5f, false}}},
        {"the left 1 HP Blank beside PolyQuanta", 52, 0, 1, {}},
        {"PolyQuanta between 1 HP Blanks", 52, 1, 50, {{0.5f, true}, {49.5f, true}, {0.5f, false}, {49.5f, false}}},
        {"the right 1 HP Blank beside PolyQuanta", 52, 51, 1, {}},
        {"the left of two 1 HP Blanks", 2, 0, 1, {{0.5f, true}}},
        {"the right of two 1 HP Blanks", 2, 1, 1, {{0.5f, false}}},
    };
    for (const Case& c : cases) {
        const Places got = hi::ui::joinedScrewPlaces(c.setHp, c.offsetHp, c.ownHp);
        bool same = got.size() == c.screws.size();
        for (size_t i = 0; same && i < got.size(); ++i)
            same = got[i].xHp == c.screws[i].xHp && got[i].top == c.screws[i].top;
        check(same, std::string(c.what) + " shows its screws of the joined panel");
    }
    for (int hp : {1, 2, 8, 9, 13, 14, 50}) {
        const Places alone = hi::ui::joinedScrewPlaces(hp, 0, hp), own = hi::ui::screwPlaces(hp);
        bool same = alone.size() == own.size();
        for (size_t i = 0; same && i < own.size(); ++i) same = alone[i].xHp == own[i].xHp && alone[i].top == own[i].top;
        check(same, std::to_string(hp) + " HP alone shows its own width's screws");
    }
}

// Which modules side by side join into one panel's set, by Joined panels: a row spelled a letter a module, P for
// PolyQuanta, O another main module, Q a main module no expander fits, B a Blank, C and V expanders of two kinds that
// fit PolyQuanta, and X one that fits only O, gives each module's set, a digit each, numbered from the left.
void testPanelSets() {
    using hi::ui::PanelJoin;
    const int kOther = 1, kChordMorph = 0, kCvInput = 1, kOtherExpander = 2;
    const uint32_t fitsPolyQuanta = hi::ui::panelKindBit(hi::ui::kPolyQuantaPanelKind);
    const auto join = [&](char c) {
        switch (c) {
            case 'P': return PanelJoin::main(hi::ui::kPolyQuantaPanelKind);
            case 'O': return PanelJoin::main(kOther);
            case 'Q': return PanelJoin::main(hi::ui::kNoPanelKind);
            case 'C': return PanelJoin::expander(kChordMorph, fitsPolyQuanta);
            case 'V': return PanelJoin::expander(kCvInput, fitsPolyQuanta);
            case 'X': return PanelJoin::expander(kOtherExpander, hi::ui::panelKindBit(kOther));
            default: return PanelJoin::blank();
        }
    };
    struct Case { const char* what; const char* row; const char* sets; };
    const Case cases[] = {
        {"the developer's first set", "BPBCB", "00000"},
        {"the developer's second set", "BCPB", "0000"},
        {"the developer's third set", "BVCPB", "00000"},
        {"the developer's fourth set", "BVPCB", "00000"},
        {"the developer's two sets side by side, the Blank between them joining the left one", "BCPBOB", "000011"},
        {"two main modules", "PP", "01"},
        {"two Blanks", "BB", "01"},
        {"a Blank between two main modules", "PBP", "001"},
        {"two Blanks between two main modules, each joining the one it touches", "PBBP", "0011"},
        {"two Blanks before a main module, the first standing alone", "BBP", "011"},
        {"an expander of a kind either side of a main module, the right one joining", "CPC", "011"},
        {"a Blank past the left one of an expander of a kind either side of a main module", "BCPC", "0122"},
        {"an expander of another kind between the left duplicate and the main module", "CVPC", "0111"},
        {"a second expander of a kind after a main module, joining the next", "PCCP", "0011"},
        {"an expander that doesn't fit the main module", "PX", "01"},
        {"a Blank between PolyQuanta and an expander that doesn't fit it", "XBP", "011"},
        {"a Blank that could join a set on either side, joining the left one", "OXBP", "0001"},
        {"expanders and Blanks with no main module", "BCB", "012"},
        {"a main module no expander fits", "QCB", "012"},
        {"a Blank beside a main module no expander fits", "BQB", "000"},
        {"expanders on through Blanks", "PBCBV", "00000"},
        {"one module", "B", "0"},
    };
    for (const Case& c : cases) {
        const std::string row = c.row;
        std::vector<PanelJoin> joins;
        for (char m : row) joins.push_back(join(m));
        std::vector<int> sets(row.size(), -7);
        hi::ui::panelSets(joins.data(), (int)joins.size(), sets.data());
        std::string got;
        for (int s : sets) got += s >= 0 && s <= 9 ? (char)('0' + s) : '?';
        check(got == c.sets, std::string(c.what) + ", " + c.row + ", joins as " + c.sets + ", not " + got);
    }
    hi::ui::panelSets(nullptr, 0, nullptr);
}

// The colors and the modes in their menus' order, Default first among a module's picks and left out of the plugin's
// defaults, each with its menu name and its word, which reads back as it; a word that isn't one, such as a theme
// word no theme has now, leaves the pick as it was.
void testThemeWords() {
    const struct { ThemeColor color; const char* name; const char* word; } colors[] = {
        {ThemeColor::Default, "Default", "default"}, {ThemeColor::White, "White", "white"}, {ThemeColor::Red, "Red", "red"},
        {ThemeColor::Orange, "Orange", "orange"}, {ThemeColor::Yellow, "Yellow", "yellow"}, {ThemeColor::Green, "Green", "green"},
        {ThemeColor::Blue, "Blue", "blue"}, {ThemeColor::Indigo, "Indigo", "indigo"}, {ThemeColor::Violet, "Violet", "violet"},
        {ThemeColor::Rainbow, "Rainbow", "rainbow"}};
    const struct { ThemeMode mode; const char* name; const char* word; } modes[] = {
        {ThemeMode::Default, "Default", "default"}, {ThemeMode::Light, "Light", "light"}, {ThemeMode::Dark, "Dark", "dark"},
        {ThemeMode::Auto, "Auto", "auto"}};
    int listed = 0;
    for (ThemeColor c : hi::ui::kThemeColorPicks)
        check(listed < 10 && c == colors[listed++].color, "a module's colors are listed Default first, then White to Violet, then Rainbow");
    check(listed == 10, "a module picks from ten colors, Default included");
    listed = 0;
    for (ThemeColor c : hi::ui::kThemeColors) check(listed < 9 && c == colors[1 + listed++].color, "the default's colors are listed White to Violet, then Rainbow");
    check(listed == 9, "the plugin's default takes nine colors, not Default");
    listed = 0;
    for (ThemeMode m : hi::ui::kThemeModePicks) check(listed < 4 && m == modes[listed++].mode, "a module's modes are listed Default, Light, Dark, Auto");
    check(listed == 4, "a module picks from four modes, Default included");
    listed = 0;
    for (ThemeMode m : hi::ui::kThemeModes) check(listed < 3 && m == modes[1 + listed++].mode, "the default's modes are listed Light, Dark, Auto");
    check(listed == 3, "the plugin's default takes three modes, not Default");
    for (const auto& c : colors) {
        ThemeColor back = c.color == ThemeColor::Red ? ThemeColor::Blue : ThemeColor::Red;
        check(std::string(hi::ui::themeColorName(c.color)) == c.name && std::string(hi::ui::themeColorWord(c.color)) == c.word &&
                  hi::ui::themeColorFromWord(c.word, back) && back == c.color,
              std::string(c.name) + " is named " + c.name + " and saves as " + c.word + ", which reads back");
    }
    for (const auto& m : modes) {
        ThemeMode back = m.mode == ThemeMode::Dark ? ThemeMode::Light : ThemeMode::Dark;
        check(std::string(hi::ui::themeModeName(m.mode)) == m.name && std::string(hi::ui::themeModeWord(m.mode)) == m.word &&
                  hi::ui::themeModeFromWord(m.word, back) && back == m.mode,
              std::string(m.name) + " is named " + m.name + " and saves as " + m.word + ", which reads back");
    }
    for (const char* other : {"black", "Orange", "", "auto "}) {
        ThemeColor color = ThemeColor::Green;
        check(!hi::ui::themeColorFromWord(other, color) && color == ThemeColor::Green, std::string("\"") + other + "\" names no color");
    }
    for (const char* other : {"orange", "Dark", "", "light "}) {
        ThemeMode mode = ThemeMode::Auto;
        check(!hi::ui::themeModeFromWord(other, mode) && mode == ThemeMode::Auto, std::string("\"") + other + "\" names no mode");
    }
    ThemeColor color = ThemeColor::Green;
    ThemeMode mode = ThemeMode::Auto;
    check(!hi::ui::themeColorFromWord(nullptr, color) && color == ThemeColor::Green && !hi::ui::themeModeFromWord(nullptr, mode) &&
              mode == ThemeMode::Auto, "no word names no color and no mode");
}

// Each part of a pick on Default shows the plugin's default's, apart from the other, a part of its own shows itself,
// and Auto, the pick's or the default's, shows Dark while Rack's dark panel setting is on and Light while it's off,
// keeping the color.
void testShownTheme() {
    struct Case { Theme pick, pluginDefault; bool preferDark; Theme shown; };
    const Theme orangeAuto = Theme(ThemeColor::Orange, ThemeMode::Auto);
    const Case cases[] = {
        {Theme(), orangeAuto, false, Theme(ThemeColor::Orange, ThemeMode::Light)},
        {Theme(), orangeAuto, true, Theme(ThemeColor::Orange, ThemeMode::Dark)},
        {Theme(ThemeColor::Red, ThemeMode::Default), Theme(ThemeColor::Orange, ThemeMode::Light), true, Theme(ThemeColor::Red, ThemeMode::Light)},
        {Theme(ThemeColor::Default, ThemeMode::Dark), Theme(ThemeColor::Blue, ThemeMode::Auto), false, Theme(ThemeColor::Blue, ThemeMode::Dark)},
        {Theme(ThemeColor::Violet, ThemeMode::Auto), Theme(ThemeColor::Orange, ThemeMode::Light), true, Theme(ThemeColor::Violet, ThemeMode::Dark)},
        {Theme(ThemeColor::Violet, ThemeMode::Auto), Theme(ThemeColor::Orange, ThemeMode::Dark), false, Theme(ThemeColor::Violet, ThemeMode::Light)},
        {Theme(ThemeColor::White, ThemeMode::Light), Theme(ThemeColor::Orange, ThemeMode::Dark), true, Theme(ThemeColor::White, ThemeMode::Light)},
        {Theme(ThemeColor::White, ThemeMode::Dark), orangeAuto, false, Theme(ThemeColor::White, ThemeMode::Dark)},
    };
    for (const Case& c : cases)
        check(hi::ui::shownTheme(c.pick, c.pluginDefault, c.preferDark) == c.shown,
              nameOf(c.pick) + " with a default of " + nameOf(c.pluginDefault) +
              (c.preferDark ? " and dark panels on" : " and dark panels off") + " shows " + nameOf(c.shown));
}

// A module joined into a main module's set shows the main module's pick in place of its own, follows a change of it at
// once, and keeps its own pick, which it shows again once its main module has gone or it stands alone (Joined panels in
// docs/design.md).
void testJoinedPick() {
    hi::ui::ThemePick main, blank;
    main.panelTheme = Theme(ThemeColor::Red, ThemeMode::Dark);
    blank.panelTheme = Theme(ThemeColor::Green, ThemeMode::Light);
    check(hi::ui::themePickOf(&blank) == blank.panelTheme, "a module standing alone shows its own pick, Green Light");
    const hi::ui::ThemePick* found = &main;   // what the joined module's lookup of its main module finds
    blank.joinedMain = [&found]{ return found; };
    check(hi::ui::joinedMainOf(&blank) == &main && hi::ui::themePickOf(&blank) == main.panelTheme, "a module joined to a main module on Red Dark shows Red Dark");
    main.panelTheme = Theme(ThemeColor::Default, ThemeMode::Auto);
    check(hi::ui::themePickOf(&blank) == main.panelTheme, "a joined module follows its main module's change to Default Auto at once");
    check(blank.panelTheme == Theme(ThemeColor::Green, ThemeMode::Light), "a joined module keeps its own pick, Green Light");
    found = nullptr;
    check(!hi::ui::joinedMainOf(&blank) && hi::ui::themePickOf(&blank) == Theme(ThemeColor::Green, ThemeMode::Light),
          "a module whose main module has gone shows its own pick again");
    found = &main;
    blank.joinedMain = nullptr;
    check(!hi::ui::joinedMainOf(&blank) && hi::ui::themePickOf(&blank) == Theme(ThemeColor::Green, ThemeMode::Light),
          "a module that leaves the set shows its own pick again");
    check(hi::ui::themePickOf(nullptr) == Theme(), "with no module, as in the module browser, the pick is Default and Default");
}

// "Theme ▸"'s text names each part of the pick, its own, or with "Default", the Default row's name, before the
// default's.
void testThemeText() {
    const Theme orangeAuto = Theme(ThemeColor::Orange, ThemeMode::Auto);
    const std::string onDefault = std::string(hi::ui::themeColorName(ThemeColor::Default)) + " ";
    const struct { Theme pick; std::string text; } cases[] = {
        {Theme(), onDefault + "Orange, " + onDefault + "Auto"},
        {Theme(ThemeColor::Red, ThemeMode::Default), "Red, " + onDefault + "Auto"},
        {Theme(ThemeColor::Default, ThemeMode::Light), onDefault + "Orange, Light"},
        {Theme(ThemeColor::Orange, ThemeMode::Dark), "Orange, Dark"}};
    for (const auto& c : cases)
        check(hi::ui::themeText(c.pick, orangeAuto) == c.text, nameOf(c.pick) + " on a default of Orange Auto reads " + c.text);
}

// The nine panel colors, listed in the order the builder gives them, each with its menu name, its word, which names its
// components' SVGs, and its color.
void testPanelColors() {
    using hi::ui::PanelColor;
    const struct { PanelColor color; const char* name; const char* word; unsigned rgb; } colors[] = {
        {PanelColor::White, "White", "white", 0xF2F2F2}, {PanelColor::Black, "Black", "black", 0x000000},
        {PanelColor::Red, "Red", "red", 0xF1453F}, {PanelColor::Orange, "Orange", "orange", 0xEF7F22},
        {PanelColor::Yellow, "Yellow", "yellow", 0xF5C40D}, {PanelColor::Green, "Green", "green", 0x3FBE4D},
        {PanelColor::Blue, "Blue", "blue", 0x33A7F3}, {PanelColor::Indigo, "Indigo", "indigo", 0x7676F8},
        {PanelColor::Violet, "Violet", "violet", 0xBE6DF2}};
    int listed = 0;
    for (PanelColor c : hi::ui::kPanelColors) {
        check(listed < 9 && c == colors[listed].color, std::string(listed < 9 ? colors[listed].name : "a tenth") + " is listed in its place");
        ++listed;
    }
    check(listed == 9 && hi::ui::kPanelColorCount == 9, "nine panel colors are listed");
    for (const auto& c : colors)
        check(std::string(hi::ui::panelColorName(c.color)) == c.name && std::string(hi::ui::panelColorWord(c.color)) == c.word &&
                  hi::ui::panelColorRgb(c.color) == c.rgb,
              std::string(c.name) + " is named " + c.name + ", its word " + c.word + ", in its color");
}

// Each color shown in Light draws its paint with Black print, and in Dark a Black panel printed in its paint: the panel
// color of the same name, so Dark White is a Black panel with White print and Dark Orange one with Orange, and Rainbow's
// arch, whose bands are the seven colors, so Rainbow Light paints the panel with the arch and Rainbow Dark the print.
void testThemeLooks() {
    using hi::ui::PanelColor;
    for (ThemeColor c : hi::ui::kThemeColors) {
        const hi::ui::Paint own = hi::ui::themePaint(c);
        const std::string name = hi::ui::themeColorName(c);
        if (c == ThemeColor::Rainbow) check(own.isArch() && own.arch == &hi::ui::kRainbowArch, "Rainbow's paint is Rainbow's arch");
        else check(!own.isArch() && std::string(hi::ui::panelColorName(own.color)) == name, name + "'s paint is its own panel color");
        const hi::ui::PanelLook light = hi::ui::themeLook(Theme(c, ThemeMode::Light));
        const hi::ui::PanelLook dark = hi::ui::themeLook(Theme(c, ThemeMode::Dark));
        check(light.panel == own && light.silkscreen == PanelColor::Black, name + " Light draws its paint with Black print");
        check(dark.panel == PanelColor::Black && dark.silkscreen == own, name + " Dark draws a Black panel printed in its paint");
    }
    check(hi::ui::themePaint(ThemeColor::Default) == PanelColor::Orange, "Default's paint is the plugin default's, Orange");
    const Theme before = hi::ui::defaultTheme();
    hi::ui::setDefaultTheme(Theme(ThemeColor::Rainbow, ThemeMode::Default));
    check(hi::ui::themePaint(ThemeColor::Default).arch == &hi::ui::kRainbowArch, "Default's paint follows the plugin default to Rainbow's arch");
    hi::ui::setDefaultTheme(before);
    // A color is the same over every band, and an arch its band's
    for (int band = 0; band < hi::ui::kArchBands; ++band) {
        check(hi::ui::Paint(PanelColor::Blue).at(band) == PanelColor::Blue, "a color's paint is its color over every band");
        check(hi::ui::Paint(&hi::ui::kRainbowArch).at(band) == hi::ui::kRainbowArch.paint[band], "an arch's paint is its band's color");
    }
    check(hi::ui::Paint(PanelColor::Red) != hi::ui::Paint(&hi::ui::kRainbowArch), "an arch isn't its outermost band's color");
}

// Knobs and input jacks take the silkscreen paint and output jacks and screws the panel paint, in every look, an arch
// included.
void testRoleColors() {
    using hi::ui::ComponentRole;
    for (hi::ui::PanelColor panel : hi::ui::kPanelColors)
        for (hi::ui::PanelColor print : hi::ui::kPanelColors) {
            const hi::ui::PanelLook look{panel, print};
            const std::string on = std::string(" on ") + hi::ui::panelColorName(panel) + " with " + hi::ui::panelColorName(print) + " print";
            check(hi::ui::roleColor(look, ComponentRole::Knob) == print, "a knob takes the print's color" + on);
            check(hi::ui::roleColor(look, ComponentRole::InputJack) == print, "an input jack takes the print's color" + on);
            check(hi::ui::roleColor(look, ComponentRole::OutputJack) == panel, "an output jack takes the panel's color" + on);
            check(hi::ui::roleColor(look, ComponentRole::Screw) == panel, "a screw takes the panel's color" + on);
        }
    const hi::ui::Paint arch(&hi::ui::kRainbowArch);
    const hi::ui::PanelLook light{arch, hi::ui::PanelColor::Black}, dark{hi::ui::PanelColor::Black, arch};
    check(hi::ui::roleColor(light, ComponentRole::OutputJack) == arch && hi::ui::roleColor(light, ComponentRole::Screw) == arch &&
              hi::ui::roleColor(light, ComponentRole::Knob) == hi::ui::PanelColor::Black,
          "on Rainbow Light, output jacks and screws take the arch and knobs Black");
    check(hi::ui::roleColor(dark, ComponentRole::Knob) == arch && hi::ui::roleColor(dark, ComponentRole::InputJack) == arch &&
              hi::ui::roleColor(dark, ComponentRole::Screw) == hi::ui::PanelColor::Black,
          "on Rainbow Dark, knobs and input jacks take the arch and screws Black");
}

bool near(float a, float b) { return std::fabs(a - b) < 0.01f; }

// The arch's shape by its set's width (Rainbow theme): at 1 HP, 15 px, and at 50 HP, 750 px, its radii from the doc's
// formula and its centre in the middle, unstretched; at 59 HP, 885 px, 50 HP's radii, centred at 442.5 and stretched
// sideways by 885 / 750, 1.18.
void testArchShape() {
    const struct { float width, centre, stretch; float radii[6]; } sets[] = {
        {15.f, 7.5f, 1.f, {379.053f, 332.044f, 285.036f, 238.027f, 191.018f, 144.009f}},
        {750.f, 375.f, 1.f, {494.977f, 428.648f, 362.318f, 295.989f, 229.659f, 163.330f}},
        {885.f, 442.5f, 1.18f, {494.977f, 428.648f, 362.318f, 295.989f, 229.659f, 163.330f}}};
    for (const auto& set : sets) {
        const hi::ui::ArchShape arch = hi::ui::archShape(set.width);
        bool radii = true;
        for (int k = 0; k < 6; ++k) radii = radii && near(arch.radii[k], set.radii[k]);
        const std::string at = " at " + std::to_string((int)set.width) + " px";
        check(radii, "the arch's radii follow the formula" + at);
        check(near(arch.centreX, set.centre) && near(arch.centreY, 452.f) && near(arch.stretch, set.stretch),
              "the arch is centred under the set's middle, 452 px down, and stretched by its width over 750" + at);
    }
}

// The band behind a point (Rainbow theme): Red in a 50 HP set's top corners, outside every circle, Orange at its top
// middle, 452 px from the centre, Violet at its foot's middle, the band inside a circle starting at its edge, and a
// 59 HP set's points 1.18 times as far sideways take the bands 50 HP's take.
void testArchBands() {
    const hi::ui::ArchShape fifty = hi::ui::archShape(750.f), wide = hi::ui::archShape(885.f);
    check(hi::ui::archBandAt(fifty, 0.f, 0.f) == 0 && hi::ui::archBandAt(fifty, 750.f, 0.f) == 0, "a 50 HP set's top corners are Red");
    check(hi::ui::archBandAt(fifty, 375.f, 0.f) == 1, "a 50 HP set's top middle is Orange");
    check(hi::ui::archBandAt(fifty, 375.f, 380.f) == 6, "a 50 HP set's foot's middle is Violet");
    check(hi::ui::archBandAt(fifty, 375.f, 452.f - fifty.radii[1] - 0.01f) == 1 && hi::ui::archBandAt(fifty, 375.f, 452.f - fifty.radii[1] + 0.01f) == 2,
          "a point just outside Yellow's circle is Orange, and one just inside it Yellow");
    bool same = true;
    for (float x = 0.f; x <= 750.f; x += 25.f)
        for (float y = 0.f; y <= 380.f; y += 20.f)
            same = same && hi::ui::archBandAt(wide, 442.5f + (x - 375.f) * 1.18f, y) == hi::ui::archBandAt(fifty, x, y);
    check(same, "a 59 HP set's arch is 50 HP's stretched sideways by 1.18");
}

// The band behind a part from its nine points (Rainbow theme): the band most take; of two that tie, the one taking the
// point nearest the part's centre, whichever end the part runs from; and of two as near, the inner. A part with no
// width takes the band behind its centre.
void testArchSpans() {
    hi::ui::ArchShape arch;
    arch.centreX = arch.centreY = 0.f;
    const float evenRadii[6] = {100.f, 90.f, 80.f, 70.f, 60.f, 50.f};
    for (int k = 0; k < 6; ++k) arch.radii[k] = evenRadii[k];
    // Points 2.5 apart from 99 to 79: four Orange, four Yellow, the middle among them, and one Green
    check(hi::ui::archBandOfSpan(arch, 99.f, 79.f, 0.f) == 2 && hi::ui::archBandOfSpan(arch, 79.f, 99.f, 0.f) == 2,
          "of two bands four points each take, the one taking the middle point wins, from either end");
    check(hi::ui::archBandOfSpan(arch, 99.f, 89.f, 0.f) == 1, "the band most points take wins");
    check(hi::ui::archBandOfSpan(arch, 85.f, 85.f, 0.f) == 2, "a part with no width takes the band behind its centre");
    // Four Orange, the middle point alone on a thin Yellow, four Green: Orange and Green tie, as near the middle
    const float thinRadii[6] = {100.f, 90.f, 88.f, 70.f, 60.f, 50.f};
    for (int k = 0; k < 6; ++k) arch.radii[k] = thinRadii[k];
    check(hi::ui::archBandOfSpan(arch, 99.f, 79.f, 0.f) == 3, "of two bands as near the middle, the inner wins");
}

// Rainbow's arch's colors (Rainbow theme): Red outermost to Violet innermost, each band's paint the panel color of its
// name and its display color the display color of its name, the doc's hexes.
void testRainbowColors() {
    const unsigned paint[7] = {0xF1453F, 0xEF7F22, 0xF5C40D, 0x3FBE4D, 0x33A7F3, 0x7676F8, 0xBE6DF2};
    const unsigned display[7] = {0xED2C24, 0xEF7F22, 0xFFD714, 0x4DD542, 0x29B2EF, 0x7779FC, 0xBB5BFF};
    for (int band = 0; band < hi::ui::kArchBands; ++band) {
        const hi::ui::Rgb lit = hi::ui::litColorRgb(hi::ui::kRainbowArch.display[band]);
        check(hi::ui::panelColorRgb(hi::ui::kRainbowArch.paint[band]) == paint[band] &&
                  ((unsigned)lit.r << 16 | (unsigned)lit.g << 8 | lit.b) == display[band],
              std::string("Rainbow's band ") + std::to_string(band) + " is " + hi::ui::panelColorName(hi::ui::kRainbowArch.paint[band]));
    }
}

// The plugin's default is Orange in Auto until set, and takes each color and mode it's set to, each part apart from
// the other. Default isn't a default, so a part set to it changes nothing. Runs first, in a process where nothing has
// set the default yet.
void testPluginDefault() {
    check(hi::ui::defaultTheme() == Theme(ThemeColor::Orange, ThemeMode::Auto), "the plugin's default is Orange in Auto before its settings are read");
    for (ThemeColor c : hi::ui::kThemeColors) {
        hi::ui::setDefaultTheme(Theme(c, ThemeMode::Default));
        check(hi::ui::defaultTheme() == Theme(c, ThemeMode::Auto), std::string("the plugin's default takes ") + hi::ui::themeColorName(c) + ", keeping Auto");
    }
    for (ThemeMode m : hi::ui::kThemeModes) {
        hi::ui::setDefaultTheme(Theme(ThemeColor::Default, m));
        check(hi::ui::defaultTheme() == Theme(ThemeColor::Rainbow, m), std::string("the plugin's default takes ") + hi::ui::themeModeName(m) + ", keeping Rainbow");
    }
    hi::ui::setDefaultTheme(Theme());
    check(hi::ui::defaultTheme() == Theme(ThemeColor::Rainbow, ThemeMode::Auto), "setting the default to Default and Default changes nothing");
    hi::ui::setDefaultTheme(Theme(ThemeColor::Orange, ThemeMode::Auto));
}

} // namespace

namespace pqtests {
// Returns 0 when every panel test passes.
int run_panel_tests() {
    failures = 0;
    testPluginDefault();
    testScrewPlaces();
    testJoinedScrewPlaces();
    testPanelSets();
    testThemeWords();
    testShownTheme();
    testJoinedPick();
    testThemeText();
    testPanelColors();
    testThemeLooks();
    testRoleColors();
    testArchShape();
    testArchBands();
    testArchSpans();
    testRainbowColors();
    if (failures) std::fprintf(stderr, "Panel tests FAILED: %d check(s)\n", failures);
    return failures ? 1 : 0;
}
}
