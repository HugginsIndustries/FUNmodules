#pragma once
/*
 * LitColors.hpp — the colors every lit display's text and every knob ring's lights take (Lit displays in
 * docs/design.md): the eight colors, White, Red, Orange, Yellow, Green, Blue, Indigo and Violet, with the name each
 * menu row shows, the word a patch saves, and each one's red, green and blue; the picks a color setting holds, a color
 * or a rule such as Match global; each panel theme's own display color; and a module's display colors, the global ones
 * under "Display color ▸" and each channel's two picks, with the one place they resolve into the colors each channel
 * lights in. Rack-free, so the core tests check it. Their patch keys are in SettingsJson, drawing them in ui/LitDisplays, and their menu items in
 * ui/PanelMenus.
 */
#include "PanelTheme.hpp"
#include "QuantaSettings.hpp"
#include <cstdint>

namespace hi { namespace ui {
    // The eight colors, in the order every menu lists them, the order Rainbow gives the channels.
    enum class LitColor { White, Red, Orange, Yellow, Green, Blue, Indigo, Violet };
    const LitColor kLitColors[] = {LitColor::White, LitColor::Red, LitColor::Orange, LitColor::Yellow,
                                   LitColor::Green, LitColor::Blue, LitColor::Indigo, LitColor::Violet};
    const int kLitColorCount = 8;

    // The name a menu row shows, such as "Orange".
    const char* litColorName(LitColor color);
    // The word a patch saves it as, such as "orange".
    const char* litColorWord(LitColor color);
    // Whether `word` is one of those words, and if so the color it names, in `color`.
    bool litColorFromWord(const char* word, LitColor& color);

    // A color's red, green and blue, 0 to 255, so a display lights as Rack's lights do: Orange the logo's #EF7F22;
    // White, Red, Yellow and Blue Rack's own light colors, SCHEME_WHITE, SCHEME_RED, SCHEME_YELLOW and SCHEME_BLUE in the
    // Rack SDK's componentlibrary.hpp; and Green #4DD542, Indigo #7779FC and Violet #BB5BFF, chosen to match their
    // names, since Rack's green reads as lime and its purple as magenta, Indigo bright enough for its text to read on
    // its dark box.
    struct Rgb { uint8_t r, g, b; };
    Rgb litColorRgb(LitColor color);
    // The share of a display color's brightness its display's background and a knob ring's track take (Lit displays
    // and Knob rings in docs/design.md), each channel's and box's own.
    const float kDisplayBackgroundLevel = 0.2f;
    // A display's background in `color`: its red, green and blue at kDisplayBackgroundLevel, each rounded, so Orange's
    // is a dark brown, #301907.
    Rgb displayBackground(LitColor color);

    // What a color setting holds: one of the eight colors, or a rule that works one out (Lit displays). Each setting
    // offers its own rules (PickRules): Match global takes the setting above it, Match channel a channel's own color,
    // Rainbow channel n the n-th color, Reverse channel n the color of channel 9 - n of 8, and Match theme the module's
    // panel theme's own display color where the part it lights sits (themeDisplayColor). The colors follow the rules in
    // LitColor's order.
    enum class ColorPick { MatchGlobal, MatchChannel, Rainbow, Reverse, MatchTheme, White, Red, Orange, Yellow, Green, Blue, Indigo, Violet };

    // The pick of `color`.
    ColorPick pickOf(LitColor color);
    // Whether `pick` is a color, not a rule, and if so the color, in `color`.
    bool pickedColor(ColorPick pick, LitColor& color);
    // The name a menu row shows: "Match global", "Match channel", "Rainbow", "Reverse", "Match theme", or the color's.
    const char* colorPickName(ColorPick pick);
    // The word a patch saves it as: "matchGlobal", "matchChannel", "rainbow", "reverse", "matchTheme", or the color's.
    const char* colorPickWord(ColorPick pick);

    // The rules one setting offers above its eight colors, in its menu's order.
    struct PickRules {
        const ColorPick* first;
        int count;
        const ColorPick* begin() const { return first; }
        const ColorPick* end() const { return first + count; }
        // Whether the setting offers `pick`: one of the eight colors or one of its rules
        bool offers(ColorPick pick) const;
    };
    // A channel's "Color ▸": Match global, the "Channels ▸" setting
    const ColorPick kChannelColorRules[] = {ColorPick::MatchGlobal};
    const PickRules kChannelColorPicks = {kChannelColorRules, 1};
    // A channel's "CV color ▸": Match global, the "CV ▸" setting, and Match channel, the channel's color
    const ColorPick kChannelCvRules[] = {ColorPick::MatchGlobal, ColorPick::MatchChannel};
    const PickRules kChannelCvPicks = {kChannelCvRules, 2};
    // "Display color ▸": Match theme, the module's panel theme's display color
    const ColorPick kGlobalDisplayRules[] = {ColorPick::MatchTheme};
    const PickRules kGlobalDisplayPicks = {kGlobalDisplayRules, 1};
    // "Display color ▸ Channels ▸": Match global, the display color, and Rainbow
    const ColorPick kGlobalChannelRules[] = {ColorPick::MatchGlobal, ColorPick::Rainbow};
    const PickRules kGlobalChannelPicks = {kGlobalChannelRules, 2};
    // "Display color ▸ CV ▸": Match channel, each channel's color, and Reverse
    const ColorPick kGlobalCvRules[] = {ColorPick::MatchChannel, ColorPick::Reverse};
    const PickRules kGlobalCvPicks = {kGlobalCvRules, 2};

    // Whether `word` is the word of a pick `rules` offers, and if so the pick, in `pick`, so a word another setting's
    // rule saves, such as "rainbow" for a channel's color, names none.
    bool colorPickFromWord(const char* word, const PickRules& rules, ColorPick& pick);

    // A panel theme's own display color for a part lit over band `band` of an arch (hi::ui::archBandAt), the band a
    // display, a part of it or a knob's ring takes (Lit displays, Panel theme, Rainbow theme in docs/design.md): its
    // color's, in Light and Dark alike, so White and Dark White show White and Dark Orange Orange, an arch's band's own
    // display color, so Rainbow lights each display and ring in the band behind it, and Default's the plugin default
    // theme's (hi::ui::defaultTheme).
    LitColor themeDisplayColor(ThemeColor color, int band);

    // The display color a new module's part lit over band `band` shows, Match theme on the plugin's default theme,
    // which a display with no module, as in the module browser, shows. UI thread only.
    inline LitColor defaultDisplayColor(int band) { return themeDisplayColor(ThemeColor::Default, band); }

    // The global display colors, "Display color ▸"'s, which a module's patch saves and its PRESET-box presets leave out,
    // as the panel's look (Lit displays, Presets of its own): the display color itself, which lights the global strip,
    // Match theme in a new module; "Channels ▸", what a channel's color on Match global takes, Match global, so a new
    // module's channels all light the display color; and "CV ▸", what a channel's CV color on Match global takes, Match
    // channel.
    struct GlobalColors {
        ColorPick display = ColorPick::MatchTheme;
        ColorPick channels = ColorPick::MatchGlobal;
        ColorPick cv = ColorPick::MatchChannel;
    };

    // A module's display colors (Lit displays, Knob rings): the global ones and each of its `count` channels' two picks,
    // its color, which lights its name, its readout and its knobs' setting arcs, and its CV color, which lights its
    // knobs' CV arcs, both Match global in a new module. A patch and a preset save each channel's picks. UI thread only:
    // the engine never reads them.
    // - `themePick` is the module whose panel theme Match theme follows, set at construction, or none, as in the module
    //   browser, where it follows the plugin's default theme. An assignment would take another's module along with its
    //   picks, so there is none: takePicks takes the picks alone.
    // - Each color is asked for with `band`, the band of an arch behind the part it lights (themeDisplayColor), which
    //   only Match theme on an arch theme reads.
    struct DisplayColors {
        GlobalColors global;
        ColorPick colors[hi::dsp::kChannelCount];
        ColorPick cvColors[hi::dsp::kChannelCount];
        int count;
        const ThemePick* themePick;
        explicit DisplayColors(int count, const ThemePick* themePick = nullptr);
        DisplayColors(const DisplayColors&) = default;
        DisplayColors& operator=(const DisplayColors&) = delete;
        // Takes `from`'s global colors and its channels' picks, keeping its own module
        void takePicks(const DisplayColors& from);
        // The display color, which lights the global strip: "Display color ▸"'s, or on Match theme its module's theme's
        LitColor displayColor(int band) const;
        // The color channel `c`, counted from 0, lights in: its own pick's, or on Match global "Channels ▸"'s for it,
        // which on Match global is the display color
        LitColor channelColor(int c, int band) const;
        // The color channel `c`'s CV lights in: its own pick's, its channel's color on Match channel, or on Match
        // global "CV ▸"'s for it. With channelColor, the one place the picks resolve.
        LitColor cvColor(int c, int band) const;
    };
    // The display color a display of `colors` lights in over band `band`, its module's display colors, or with none, as
    // in the module browser, a new module's (defaultDisplayColor).
    inline LitColor displayColorOf(const DisplayColors* colors, int band) {
        return colors ? colors->displayColor(band) : defaultDisplayColor(band);
    }

    // Gives channel `from`'s two picks to channel `to`, both counted from 0, a rule as the rule, so Match global stays
    // Match global (Copy a channel).
    inline void copyChannelColors(DisplayColors& colors, int from, int to) {
        colors.colors[to] = colors.colors[from];
        colors.cvColors[to] = colors.cvColors[from];
    }
}} // namespace hi::ui
