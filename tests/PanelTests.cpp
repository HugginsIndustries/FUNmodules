// The panel every module shares, without Rack: where its screws go by its width (Panel screws in docs/design.md) and in
// a set of joined panels, and which modules side by side join into a set (Joined panels), the
// theme a module's pick shows by the plugin's default and Rack's dark panel setting, and the plugin's default, which
// starts as Orange (Panel theme). PatchJsonTests checks the default in the plugin's settings JSON, and module_check
// drives the Theme item and the real settings callbacks through the modules.
#include "../src/core/PanelScrews.hpp"
#include "../src/core/PanelSets.hpp"
#include "../src/core/PanelTheme.hpp"
#include <cstdio>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    if (!ok) { std::fprintf(stderr, "  Panel test failed: %s\n", what.c_str()); ++failures; }
}

using hi::ui::Theme;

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

// Default shows the plugin's default, Orange, Dark and Black show themselves, and Auto, the pick's or the default's,
// shows Dark while Rack's dark panel setting is on and Orange while it's off.
void testShownTheme() {
    struct Case { Theme pick, pluginDefault; bool preferDark; Theme shown; };
    const Case cases[] = {
        {Theme::Orange, Theme::Dark, true, Theme::Orange}, {Theme::Dark, Theme::Orange, false, Theme::Dark},
        {Theme::Auto, Theme::Orange, false, Theme::Orange}, {Theme::Auto, Theme::Orange, true, Theme::Dark},
        {Theme::Default, Theme::Orange, true, Theme::Orange}, {Theme::Default, Theme::Dark, false, Theme::Dark},
        {Theme::Default, Theme::Auto, false, Theme::Orange}, {Theme::Default, Theme::Auto, true, Theme::Dark},
        {Theme::Black, Theme::Orange, false, Theme::Black}, {Theme::Black, Theme::Orange, true, Theme::Black},
        {Theme::Default, Theme::Black, true, Theme::Black},
    };
    for (const Case& c : cases)
        check(hi::ui::shownTheme(c.pick, c.pluginDefault, c.preferDark) == c.shown,
              std::string(hi::ui::themeName(c.pick)) + " with a default of " + hi::ui::themeName(c.pluginDefault) +
              (c.preferDark ? " and dark panels on" : " and dark panels off") + " shows " + hi::ui::themeName(c.shown));
}

// The plugin's default is Orange until set, and takes each default it's set to. Default isn't a default, so setting it
// changes nothing. Runs first, in a process where nothing has set the default yet.
void testPluginDefault() {
    check(hi::ui::defaultTheme() == Theme::Orange, "the plugin's default is Orange before its settings are read");
    for (Theme theme : hi::ui::kThemeDefaults) {
        hi::ui::setDefaultTheme(theme);
        check(hi::ui::defaultTheme() == theme, std::string("the plugin's default takes ") + hi::ui::themeName(theme));
    }
    hi::ui::setDefaultTheme(Theme::Dark);
    hi::ui::setDefaultTheme(Theme::Default);
    check(hi::ui::defaultTheme() == Theme::Dark, "setting the default to Default changes nothing");
    hi::ui::setDefaultTheme(Theme::Orange);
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
    testShownTheme();
    if (failures) std::fprintf(stderr, "Panel tests FAILED: %d check(s)\n", failures);
    return failures ? 1 : 0;
}
}
