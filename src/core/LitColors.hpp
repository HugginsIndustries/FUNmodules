#pragma once
/*
 * LitColors.hpp — the colors every lit display's text and every knob ring's lights take (Lit displays in
 * docs/design.md): the eight colors, White, Red, Orange, Yellow, Green, Blue, Indigo and Violet, with the name each
 * menu row shows, the word a patch saves, and each one's red, green and blue; and the picks a color setting holds, a
 * color or a rule such as Match global, with the rules each setting offers. Rack-free, so the core tests check it. A
 * module's picks and where they resolve are in DisplayColors, a theme's Match theme color in ThemeLibrary, their patch
 * keys in SettingsJson, drawing them in ui/LitDisplays, and their menu items in ui/PanelMenus.
 */
#include "PanelTheme.hpp"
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
    // The display color of panel color `color`'s name, such as Orange's for Orange, which an arch's band lights a
    // display in on Match theme (Rainbow theme in docs/design.md), and White's for White and for Black, which no band is.
    LitColor litColorOf(PanelColor color);
    // The share of a display color's brightness its display's background and a knob ring's track take (Lit displays
    // and Knob rings in docs/design.md), each channel's and box's own.
    const float kDisplayBackgroundLevel = 0.2f;
    // A display's background in `color`: its red, green and blue at kDisplayBackgroundLevel, each rounded, so Orange's
    // is a dark brown, #301907.
    Rgb displayBackground(LitColor color);

    // What a color setting holds: one of the eight colors, or a rule that works one out (Lit displays). Each setting
    // offers its own rules (PickRules): Match global takes the setting above it, Match channel a channel's own color,
    // Rainbow channel n the n-th color, Reverse channel n the color of channel 9 - n of 8, and Match theme the module's
    // panel theme's own display color where the part it lights sits (ThemeLibrary's themeDisplayColor). The colors
    // follow the rules in LitColor's order.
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
}} // namespace hi::ui
