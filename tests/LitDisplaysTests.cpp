// The lit displays' colors and the knob rings' light strips, without Rack (Lit displays and Knob rings in
// docs/design.md): the eight colors' order, menu names and patch words, Orange's, Green's, Indigo's and Violet's red,
// green and blue, and a display's background at a fifth of its color; the picks a color
// setting holds, their names and words and which rules each setting offers; how a module's display colors resolve into
// each channel's color and CV color, from a new module's display color through every rule; each panel theme's display
// color, which Match theme follows from the module's theme or, with no module, the plugin's default; a channel's two picks copied to
// another; and which parts of a strip light in the channel's color and which in its CV color as CV raises and lowers a
// knob, on a knob that starts at its left end and on one centred on 0, and on a channel whose two colors are the same.
// PatchJsonTests checks the colors' keys, and module_check the displays, the rings and the colors' menus through the
// module.
#include "../src/core/LitColors.hpp"
#include "../src/core/PanelArch.hpp"
#include "../src/core/LightStrip.hpp"
#include <cstdio>
#include <set>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    if (!ok) { std::fprintf(stderr, "  Lit displays test failed: %s\n", what.c_str()); ++failures; }
}

using hi::ui::LitColor;
using hi::ui::ColorPick;
using hi::ui::pickOf;

// The eight colors, listed in the order the developer gave them, each with its menu name and its patch word, which
// reads back as the color; a word that isn't one of the eight, a rule's included, leaves the color as it was. Orange is
// the logo's #EF7F22, and no two colors light the same.
void testColors() {
    const struct { LitColor color; const char* name; const char* word; } colors[] = {
        {LitColor::White, "White", "white"}, {LitColor::Red, "Red", "red"}, {LitColor::Orange, "Orange", "orange"},
        {LitColor::Yellow, "Yellow", "yellow"}, {LitColor::Green, "Green", "green"}, {LitColor::Blue, "Blue", "blue"},
        {LitColor::Indigo, "Indigo", "indigo"}, {LitColor::Violet, "Violet", "violet"}};
    int listed = 0;
    for (LitColor c : hi::ui::kLitColors) {
        check(listed < 8 && c == colors[listed].color, std::string(listed < 8 ? colors[listed].name : "a ninth") + " is listed in its place");
        ++listed;
    }
    check(listed == 8 && hi::ui::kLitColorCount == 8, "eight colors are listed");
    std::set<int> lit;
    for (const auto& c : colors) {
        check(std::string(hi::ui::litColorName(c.color)) == c.name, std::string(c.name) + " is named " + c.name);
        check(std::string(hi::ui::litColorWord(c.color)) == c.word, std::string(c.name) + " saves as " + c.word);
        LitColor read = c.color == LitColor::Red ? LitColor::Green : LitColor::Red;
        check(hi::ui::litColorFromWord(c.word, read) && read == c.color, std::string(c.word) + " reads back as " + c.name);
        const hi::ui::Rgb rgb = hi::ui::litColorRgb(c.color);
        lit.insert(rgb.r << 16 | rgb.g << 8 | rgb.b);
    }
    check(lit.size() == 8, "no two colors light the same");
    for (const char* other : {"Orange", "purple", "", "orange ", "matchGlobal", "rainbow"}) {
        LitColor read = LitColor::Green;
        check(!hi::ui::litColorFromWord(other, read) && read == LitColor::Green, std::string("\"") + other + "\" names no color");
    }
    LitColor read = LitColor::White;
    check(!hi::ui::litColorFromWord(nullptr, read) && read == LitColor::White, "no word names no color");
    const hi::ui::Rgb orange = hi::ui::litColorRgb(LitColor::Orange);
    check(orange.r == 0xEF && orange.g == 0x7F && orange.b == 0x22, "Orange is the logo's #EF7F22");
    const struct { LitColor color; unsigned rgb; const char* what; } ownShades[] = {
        {LitColor::Green, 0x4DD542, "Green is #4DD542"}, {LitColor::Indigo, 0x7779FC, "Indigo is #7779FC"},
        {LitColor::Violet, 0xBB5BFF, "Violet is #BB5BFF"}};
    for (const auto& d : ownShades) {
        const hi::ui::Rgb rgb = hi::ui::litColorRgb(d.color);
        check((unsigned)(rgb.r << 16 | rgb.g << 8 | rgb.b) == d.rgb, d.what);
    }
}

// A display's background is its color at a fifth of its brightness, each channel rounded, so Orange's is #301907, and
// White's #333333.
void testDisplayBackgrounds() {
    const struct { LitColor color; unsigned rgb; } cases[] = {{LitColor::Orange, 0x301907}, {LitColor::White, 0x333333},
                                                               {LitColor::Green, 0x0F2B0D}, {LitColor::Violet, 0x251233}};
    for (const auto& c : cases) {
        const hi::ui::Rgb rgb = hi::ui::displayBackground(c.color);
        check((unsigned)(rgb.r << 16 | rgb.g << 8 | rgb.b) == c.rgb,
              std::string(hi::ui::litColorName(c.color)) + "'s display background is its color at a fifth");
    }
}

// Each rule has its menu name and its patch word, and each color's pick its color's; each setting offers its own
// rules, in its menu's order, and the eight colors, and reads back only the words of what it offers, so a rule another
// setting offers, such as "rainbow" for a channel's color, leaves the pick as it was.
void testPicks() {
    for (LitColor color : hi::ui::kLitColors) {
        LitColor back = color == LitColor::Red ? LitColor::Green : LitColor::Red;
        check(hi::ui::pickedColor(pickOf(color), back) && back == color &&
                  std::string(hi::ui::colorPickName(pickOf(color))) == hi::ui::litColorName(color) &&
                  std::string(hi::ui::colorPickWord(pickOf(color))) == hi::ui::litColorWord(color),
              std::string("the pick of ") + hi::ui::litColorName(color) + " is that color, by its name and word");
    }
    const struct { ColorPick rule; const char* name; const char* word; } rules[] = {
        {ColorPick::MatchGlobal, "Match global", "matchGlobal"}, {ColorPick::MatchChannel, "Match channel", "matchChannel"},
        {ColorPick::Rainbow, "Rainbow", "rainbow"}, {ColorPick::Reverse, "Reverse", "reverse"},
        {ColorPick::MatchTheme, "Match theme", "matchTheme"}};
    for (const auto& r : rules) {
        LitColor none = LitColor::Blue;
        check(!hi::ui::pickedColor(r.rule, none) && none == LitColor::Blue, std::string(r.name) + " is a rule, not a color");
        check(std::string(hi::ui::colorPickName(r.rule)) == r.name && std::string(hi::ui::colorPickWord(r.rule)) == r.word,
              std::string(r.name) + " is named " + r.name + " and saves as " + r.word);
    }
    const struct { const char* name; const hi::ui::PickRules& picks; std::vector<ColorPick> rules; } settings[] = {
        {"the display color", hi::ui::kGlobalDisplayPicks, {ColorPick::MatchTheme}},
        {"a channel's color", hi::ui::kChannelColorPicks, {ColorPick::MatchGlobal}},
        {"a channel's CV color", hi::ui::kChannelCvPicks, {ColorPick::MatchGlobal, ColorPick::MatchChannel}},
        {"Channels", hi::ui::kGlobalChannelPicks, {ColorPick::MatchGlobal, ColorPick::Rainbow}},
        {"CV", hi::ui::kGlobalCvPicks, {ColorPick::MatchChannel, ColorPick::Reverse}}};
    for (const auto& setting : settings) {
        check(std::vector<ColorPick>(setting.picks.begin(), setting.picks.end()) == setting.rules,
              std::string(setting.name) + " offers its own rules, in its menu's order");
        for (const auto& r : rules) {
            bool offered = false;
            for (ColorPick own : setting.rules) offered = offered || own == r.rule;
            ColorPick read = ColorPick::Violet;
            const bool reads = hi::ui::colorPickFromWord(r.word, setting.picks, read);
            check(setting.picks.offers(r.rule) == offered && reads == offered && read == (offered ? r.rule : ColorPick::Violet),
                  std::string(setting.name) + (offered ? " offers " : " doesn't offer ") + r.name + ", and reads " + r.word + (offered ? " back" : " as nothing"));
        }
        for (LitColor color : hi::ui::kLitColors) {
            ColorPick read = color == LitColor::Red ? ColorPick::Green : ColorPick::Red;
            check(setting.picks.offers(pickOf(color)) && hi::ui::colorPickFromWord(hi::ui::litColorWord(color), setting.picks, read) && read == pickOf(color),
                  std::string(setting.name) + " offers " + hi::ui::litColorName(color) + " and reads it back");
        }
        for (const char* other : {"Rainbow", "match", "", "blue "}) {
            ColorPick read = ColorPick::Green;
            check(!hi::ui::colorPickFromWord(other, setting.picks, read) && read == ColorPick::Green,
                  std::string("\"") + other + "\" names nothing " + setting.name + " offers");
        }
        ColorPick read = ColorPick::White;
        check(!hi::ui::colorPickFromWord(nullptr, setting.picks, read) && read == ColorPick::White, std::string("no word names nothing ") + setting.name + " offers");
    }
}

// The colors channel c of an 8-channel module's colors `d` lights in, its color and CV color, as names, such as
// "Red/Orange", for a check's message
std::string litAs(const hi::ui::DisplayColors& d, int c) {
    return std::string(hi::ui::litColorName(d.channelColor(c, 0))) + "/" + hi::ui::litColorName(d.cvColor(c, 0));
}

// A module's display colors resolve into each channel's color and CV color (Lit displays, Knob rings): a new module's
// picks, Match global, give every channel the display color, Match theme's Orange on the plugin's default theme,
// under its Channels, Match global, with its CV in
// the same color, Match channel, and Rainbow gives channel n the n-th color. A channel's color on Match global takes
// "Channels ▸"'s, a fixed color or the display color on Match global, and only it follows a change there, not a channel
// picked the same color; a CV color takes its own pick, its channel's on Match channel, or
// "CV ▸"'s on Match global: its channel's on Match channel, a fixed color, or on Reverse the color channel 9 - n lights
// in, that channel's own pick included.
void testResolve() {
    const hi::ui::DisplayColors fresh(8);
    hi::ui::DisplayColors rainbow(8);
    rainbow.global.channels = ColorPick::Rainbow;
    bool orange = true, picks = true, inRainbow = true;
    for (int c = 0; c < 8; ++c) {
        orange = orange && fresh.channelColor(c, 0) == LitColor::Orange && fresh.cvColor(c, 0) == LitColor::Orange;
        picks = picks && fresh.colors[c] == ColorPick::MatchGlobal && fresh.cvColors[c] == ColorPick::MatchGlobal;
        inRainbow = inRainbow && rainbow.channelColor(c, 0) == hi::ui::kLitColors[c] && rainbow.cvColor(c, 0) == hi::ui::kLitColors[c];
    }
    check(fresh.global.display == ColorPick::MatchTheme && fresh.global.channels == ColorPick::MatchGlobal && fresh.global.cv == ColorPick::MatchChannel,
          "a new module's display color is Match theme, its Channels Match global and its CV Match channel");
    check(picks, "a new module's channels' colors and CV colors are Match global");
    check(orange, "a new module lights every channel, and its CV, in the display color, Orange");
    check(inRainbow, "with Channels Rainbow, channel n, and its CV, light the n-th color, White to Violet");

    // Channels fixed on Green against Rainbow, then Match global, the display color, following it; channel 2 picked
    // Green itself, which a change of Channels leaves
    hi::ui::DisplayColors d(8);
    d.colors[1] = pickOf(LitColor::Green);
    d.global.channels = pickOf(LitColor::Green);
    check(d.channelColor(0, 0) == LitColor::Green && d.channelColor(1, 0) == LitColor::Green && d.channelColor(5, 0) == LitColor::Green,
          "with Channels Green, every channel on Match global lights Green, not its Rainbow color");
    d.global.channels = pickOf(LitColor::Violet);
    check(d.channelColor(0, 0) == LitColor::Violet && d.channelColor(1, 0) == LitColor::Green,
          "Channels changed to Violet changes channel 1's color, on Match global, and not channel 2's, picked Green, not " + litAs(d, 0) + " and " + litAs(d, 1));
    d.global.channels = ColorPick::MatchGlobal;
    d.global.display = pickOf(LitColor::Indigo);
    check(d.channelColor(0, 0) == LitColor::Indigo && d.channelColor(7, 0) == LitColor::Indigo && d.channelColor(1, 0) == LitColor::Green,
          "with Channels Match global, every channel on Match global lights the display color, Indigo");
    d.global.display = pickOf(LitColor::Yellow);
    check(d.channelColor(0, 0) == LitColor::Yellow, "with Channels Match global, a channel follows the display color to Yellow");

    // The CV colors on Rainbow channels, channel 8 picked Orange itself: CV Match channel, then Reverse, then fixed on
    // Blue, with channel 3's own CV pick Red, and channel 4's Match channel, through each
    hi::ui::DisplayColors r(8);
    r.global.channels = ColorPick::Rainbow;
    r.colors[7] = pickOf(LitColor::Orange);
    r.cvColors[2] = pickOf(LitColor::Red);
    r.cvColors[3] = ColorPick::MatchChannel;
    check(r.cvColor(0, 0) == LitColor::White && r.cvColor(5, 0) == LitColor::Blue && r.cvColor(7, 0) == LitColor::Orange,
          "with CV Match channel, a CV color on Match global lights its channel's color, not " + litAs(r, 0) + ", " + litAs(r, 5) + " and " + litAs(r, 7));
    r.global.cv = ColorPick::Reverse;
    check(r.cvColor(0, 0) == LitColor::Orange && r.cvColor(1, 0) == LitColor::Indigo && r.cvColor(4, 0) == LitColor::Yellow && r.cvColor(7, 0) == LitColor::White,
          "with CV Reverse, channel n's CV lights channel 9 - n's color, channel 8's own Orange for channel 1, not " +
              litAs(r, 0) + ", " + litAs(r, 1) + ", " + litAs(r, 4) + " and " + litAs(r, 7));
    check(r.cvColor(2, 0) == LitColor::Red && r.cvColor(3, 0) == LitColor::Yellow, "with CV Reverse, a CV picked Red, and one on Match channel, keep theirs");
    r.global.cv = pickOf(LitColor::Blue);
    check(r.cvColor(0, 0) == LitColor::Blue && r.cvColor(7, 0) == LitColor::Blue && r.cvColor(2, 0) == LitColor::Red && r.cvColor(3, 0) == LitColor::Yellow,
          "with CV Blue, every CV on Match global lights Blue, and the CVs with their own picks keep theirs");
}

// Each theme's display color is its color's, the lit color of the same name, in Light and Dark alike, and Default's
// the plugin default's. Match theme lights a module's display color, and so its channels and CVs on Match global, in
// its theme's display color, its own color or, on Default, the plugin default's, whatever its mode; a display color
// picked ignores the theme; a display with no module shows the plugin default's; takePicks takes another's picks,
// keeping the module whose theme it follows; and a module joined to a main module follows the main module's theme
// (Joined panels).
void testMatchTheme() {
    using hi::ui::Theme;
    using hi::ui::ThemeColor;
    using hi::ui::ThemeMode;
    for (ThemeColor c : hi::ui::kThemeColors)
        if (c != ThemeColor::Rainbow)
            check(std::string(hi::ui::litColorName(hi::ui::themeDisplayColor(c, 0))) == hi::ui::themeColorName(c),
                  std::string(hi::ui::themeColorName(c)) + "'s display color is " + hi::ui::themeColorName(c));
    hi::ui::ThemePick module;
    hi::ui::DisplayColors d(8, &module);
    module.panelTheme.color = ThemeColor::Red;
    module.panelTheme.mode = ThemeMode::Dark;
    check(d.displayColor(0) == LitColor::Red && d.channelColor(0, 0) == LitColor::Red && d.cvColor(7, 0) == LitColor::Red,
          "on Match theme, a module on Red Dark lights its display color, its channels and its CVs Red");
    module.panelTheme.mode = ThemeMode::Light;
    check(d.displayColor(0) == LitColor::Red, "on Match theme, Red Light lights Red too");
    module.panelTheme.color = ThemeColor::Default;
    check(d.displayColor(0) == LitColor::Orange && hi::ui::themeDisplayColor(ThemeColor::Default, 0) == LitColor::Orange,
          "on Match theme, a module on the default color lights the default's, Orange");
    hi::ui::setDefaultTheme(Theme(ThemeColor::Blue, ThemeMode::Default));
    const hi::ui::DisplayColors browser(8);
    check(d.displayColor(0) == LitColor::Blue && browser.displayColor(0) == LitColor::Blue && hi::ui::defaultDisplayColor(0) == LitColor::Blue &&
              hi::ui::displayColorOf(nullptr, 0) == LitColor::Blue,
          "with the default's color Blue, a module on the default color, colors with no module and a display with none light Blue");
    module.panelTheme.color = ThemeColor::Violet;
    check(d.displayColor(0) == LitColor::Violet && hi::ui::displayColorOf(&d, 0) == LitColor::Violet, "a module's own Violet wins over the default's Blue");
    d.global.display = pickOf(LitColor::Green);
    check(d.displayColor(0) == LitColor::Green && d.channelColor(3, 0) == LitColor::Green, "a display color picked Green ignores the theme");
    hi::ui::DisplayColors other(8);
    other.global.display = ColorPick::MatchTheme;
    other.global.channels = ColorPick::Rainbow;
    other.colors[2] = pickOf(LitColor::Yellow);
    d.takePicks(other);
    check(d.themePick == &module && d.global.display == ColorPick::MatchTheme && d.global.channels == ColorPick::Rainbow &&
              d.colors[2] == pickOf(LitColor::Yellow) && d.displayColor(0) == LitColor::Violet,
          "takePicks takes the other's picks and keeps following its own module's theme, Violet");
    hi::ui::ThemePick main;
    main.panelTheme.color = ThemeColor::Yellow;
    module.joinedMain = [&main]{ return &main; };
    check(d.displayColor(0) == LitColor::Yellow, "on Match theme, a module joined to a main module on Yellow lights Yellow, its main module's theme");
    module.joinedMain = nullptr;
    hi::ui::setDefaultTheme(Theme(ThemeColor::Orange, ThemeMode::Default));
}

// Match theme on Rainbow (Rainbow theme in docs/design.md) lights each part in the display color of the band of the arch
// behind it, in Light and Dark alike: the display color, a channel on Match global, and a CV on Match channel or
// Reverse, which takes the mirrored channel's color over this part's band; a color picked ignores the band; and with
// the default on Rainbow, a display with no module lights its band's.
void testMatchRainbow() {
    using hi::ui::Theme;
    using hi::ui::ThemeColor;
    using hi::ui::ThemeMode;
    hi::ui::ThemePick module;
    module.panelTheme = Theme(ThemeColor::Rainbow, ThemeMode::Dark);
    hi::ui::DisplayColors d(8, &module);
    bool bands = true;
    for (int band = 0; band < hi::ui::kArchBands; ++band) {
        const LitColor own = hi::ui::kRainbowArch.display[band];
        bands = bands && hi::ui::themeDisplayColor(ThemeColor::Rainbow, band) == own && d.displayColor(band) == own &&
                d.channelColor(3, band) == own && d.cvColor(5, band) == own;
    }
    check(bands, "on Match theme, a module on Rainbow lights each part in its band's display color, Red to Violet");
    module.panelTheme.mode = ThemeMode::Light;
    check(d.displayColor(4) == LitColor::Blue, "Rainbow Light lights a part on the Blue band Blue too");
    d.global.cv = ColorPick::Reverse;
    d.colors[7] = pickOf(LitColor::White);
    check(d.cvColor(0, 2) == LitColor::White && d.cvColor(1, 2) == LitColor::Yellow,
          "with CV Reverse, a CV takes its mirrored channel's color, its own pick or its band's");
    d.colors[3] = pickOf(LitColor::Violet);
    check(d.channelColor(3, 0) == LitColor::Violet && d.channelColor(3, 5) == LitColor::Violet, "a channel picked Violet ignores the band");
    hi::ui::setDefaultTheme(Theme(ThemeColor::Rainbow, ThemeMode::Default));
    check(hi::ui::defaultDisplayColor(1) == LitColor::Orange && hi::ui::displayColorOf(nullptr, 6) == LitColor::Violet,
          "with the default on Rainbow, a display with no module lights its band's color");
    hi::ui::setDefaultTheme(Theme(ThemeColor::Orange, ThemeMode::Default));
}

// A channel's copy gives its two picks to the other channel as they are, rules as rules, so a copy of Match global
// lights the channel copied to in its own color under Channels Rainbow, and leaves the rest.
void testCopyColors() {
    hi::ui::DisplayColors picked(8);
    picked.global.channels = ColorPick::Rainbow;
    for (int c = 0; c < hi::dsp::kChannelCount; ++c) {
        picked.colors[c] = pickOf(hi::ui::kLitColors[c % 8]);
        picked.cvColors[c] = pickOf(hi::ui::kLitColors[(c + 3) % 8]);
    }
    picked.colors[1] = ColorPick::MatchGlobal;
    picked.cvColors[1] = ColorPick::MatchChannel;
    hi::ui::DisplayColors copied = picked;
    hi::ui::copyChannelColors(copied, 2, 5);
    hi::ui::copyChannelColors(copied, 1, 4);
    bool othersKept = true;
    for (int c = 0; c < hi::dsp::kChannelCount; ++c)
        if (c != 4 && c != 5) othersKept = othersKept && copied.colors[c] == picked.colors[c] && copied.cvColors[c] == picked.cvColors[c];
    check(copied.colors[5] == pickOf(LitColor::Orange) && copied.cvColors[5] == pickOf(LitColor::Blue), "channel 3's copy gives channel 6 its picks, Orange and Blue");
    check(copied.colors[4] == ColorPick::MatchGlobal && copied.cvColors[4] == ColorPick::MatchChannel && copied.channelColor(4, 0) == LitColor::Green,
          "channel 2's copy gives channel 5 its picks, Match global and Match channel, which light channel 5 in its own Rainbow color, Green");
    check(othersKept, "channel 3's copy to channel 6 and channel 2's to channel 5 leave every other channel's picks");
}

// The strip's lit parts (Knob rings): the setting's light from the zero to the setting and the CV's light on the CV's
// stretch, each part lit once, so lowering CV shows the CV color over what the setting lit, and on a channel whose two
// colors are the same, the setting's light from the zero to where CV moves the knob.
void testStripLights() {
    typedef hi::ui::StripArc A;
    const struct { const char* what; float zero, setting, moved; bool same; A settingLit, cvLit; } cases[] = {
        {"a knob from its left end with no CV", 0.f, 0.5f, 0.5f, false, A(0.f, 0.5f), A()},
        {"CV raising a knob from its left end", 0.f, 0.5f, 0.8f, false, A(0.f, 0.5f), A(0.5f, 0.8f)},
        {"CV lowering a knob from its left end", 0.f, 0.5f, 0.2f, false, A(0.f, 0.2f), A(0.5f, 0.2f)},
        {"CV lowering a knob to its left end", 0.f, 0.5f, 0.f, false, A(), A(0.5f, 0.f)},
        {"CV raising a centred knob set above 0", 0.5f, 0.75f, 0.9f, false, A(0.5f, 0.75f), A(0.75f, 0.9f)},
        {"CV lowering a centred knob set above 0", 0.5f, 0.75f, 0.6f, false, A(0.5f, 0.6f), A(0.75f, 0.6f)},
        {"CV lowering a centred knob set above 0 past its 0", 0.5f, 0.75f, 0.25f, false, A(0.5f, 0.5f), A(0.75f, 0.25f)},
        {"CV moving a centred knob set below 0 further down", 0.5f, 0.25f, 0.1f, false, A(0.5f, 0.25f), A(0.25f, 0.1f)},
        {"CV moving a centred knob set below 0 back up", 0.5f, 0.25f, 0.4f, false, A(0.5f, 0.4f), A(0.25f, 0.4f)},
        {"CV moving a centred knob set at 0", 0.5f, 0.5f, 0.7f, false, A(0.5f, 0.5f), A(0.5f, 0.7f)},
        {"a knob with no CV on a channel whose two colors are the same", 0.f, 0.5f, 0.5f, true, A(0.f, 0.5f), A()},
        {"CV raising a knob on a channel whose two colors are the same", 0.f, 0.5f, 0.8f, true, A(0.f, 0.8f), A()},
        {"CV lowering a knob on a channel whose two colors are the same", 0.f, 0.5f, 0.2f, true, A(0.f, 0.2f), A()},
        {"CV lowering a centred knob past its 0 on a channel whose two colors are the same", 0.5f, 0.75f, 0.25f, true, A(0.5f, 0.25f), A()},
    };
    for (const auto& c : cases) {
        const hi::ui::StripLights got = hi::ui::stripLights(c.zero, c.setting, c.moved, c.same);
        const bool settingRight = c.settingLit.empty() ? got.setting.empty() : got.setting.from == c.settingLit.from && got.setting.to == c.settingLit.to;
        const bool cvRight = c.cvLit.empty() ? got.cv.empty() : got.cv.from == c.cvLit.from && got.cv.to == c.cvLit.to;
        char lit[160];
        std::snprintf(lit, sizeof lit, ": setting %.2f to %.2f, CV %.2f to %.2f", got.setting.from, got.setting.to, got.cv.from, got.cv.to);
        check(settingRight && cvRight, std::string(c.what) + " lights its parts" + lit);
    }
}

} // namespace

namespace pqtests {
// Returns 0 when every lit displays test passes.
int run_lit_displays_tests() {
    failures = 0;
    testColors();
    testDisplayBackgrounds();
    testPicks();
    testResolve();
    testMatchTheme();
    testMatchRainbow();
    testCopyColors();
    testStripLights();
    if (failures) std::fprintf(stderr, "Lit displays tests FAILED: %d check(s)\n", failures);
    return failures ? 1 : 0;
}
}
