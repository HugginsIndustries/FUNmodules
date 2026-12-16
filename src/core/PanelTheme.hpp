#pragma once
/*
 * PanelTheme.hpp — every module's panel theme (Panel theme in docs/design.md): a color, one of nine, and a mode,
 * Light, Dark or Auto, each the module's own pick or Default, which follows the plugin's default for every module,
 * which Rack keeps in its settings through the plugin's settings callbacks, by SettingsJson's defaultThemeToJson and
 * defaultThemeFromJson; and the look each theme shown draws in, a panel paint and a silkscreen paint, each one of the
 * nine panel colors or an arch of them (PanelArch.hpp), with the paint each knob, jack and screw takes from it.
 * Rack-free, so the core tests check it. The
 * "Theme ▸" item is in ui/PanelMenus, and the theme a panel shows under Rack's own setting, and its drawing, in
 * ui/PanelLayout.
 */
#include <functional>
#include <string>

namespace hi { namespace ui {
    // A theme's color, Default for a module's pick that follows the plugin's default, and its mode: Light, the color's
    // panel with black print, Dark, a black panel printed in the color, or Auto, which shows Light or Dark by Rack's
    // dark panels setting, or Default. Rainbow's color is an arch of the seven colors (Rainbow theme in docs/design.md).
    enum class ThemeColor { Default, White, Red, Orange, Yellow, Green, Blue, Indigo, Violet, Rainbow };
    enum class ThemeMode { Default, Light, Dark, Auto };

    // A theme: a module's pick, each part its own or Default, apart from each other; the plugin's default, neither
    // part Default; or the theme a panel shows, its color one of the nine and its mode Light or Dark.
    struct Theme {
        ThemeColor color = ThemeColor::Default;
        ThemeMode mode = ThemeMode::Default;
        Theme() {}
        Theme(ThemeColor color, ThemeMode mode) : color(color), mode(mode) {}
        bool operator==(const Theme& o) const { return color == o.color && mode == o.mode; }
        bool operator!=(const Theme& o) const { return !(*this == o); }
    };

    // A module's own pick of its panel's theme, Default and Default until picked, which a module with the shared panel
    // derives from beside rack::engine::Module: its patch saves it (SettingsJson's panelThemeToJson), its panel and its
    // Panel section reach it from the module, and the module browser's widget, which has no module, shows Default.
    // - While the module is a Blank or an expander joined into a main module's set (Joined panels in docs/design.md),
    //   `joinedMain` returns the main module's pick, which it shows in place of its own, looking the main module up by
    //   its id each time it's called, so a main module removed since is never read, and `joinedName` is the main
    //   module's name, such as "PolyQuanta", which its Panel section gives as the reason its own picks are greyed. Its
    //   panel sets both as its set changes (ui/PanelLayout's ThemedPanel), and clears them once it stands alone, so
    //   nothing saves them and its own pick is there again when it leaves the set. A main module's are always clear.
    // UI thread only.
    struct ThemePick {
        Theme panelTheme;
        std::function<const ThemePick*()> joinedMain;
        std::string joinedName;
    };

    // The pick of the main module whose set `module` is joined into, looked up now (ThemePick::joinedMain), or null
    // while it stands alone, while it's a main module, once its main module has gone, and in the module browser.
    inline const ThemePick* joinedMainOf(const ThemePick* module) {
        return module && module->joinedMain ? module->joinedMain() : nullptr;
    }

    // The pick `module` shows: its joined main module's (joinedMainOf), or its own, or Default and Default in the
    // module browser, where it's null.
    inline Theme themePickOf(const ThemePick* module) {
        if (!module) return Theme();
        const ThemePick* main = joinedMainOf(module);
        return main ? main->panelTheme : module->panelTheme;
    }

    // The colors and the modes in the order "Theme ▸"'s submenus list them: a module's picks, Default first, then
    // those the plugin's default takes.
    const ThemeColor kThemeColorPicks[] = {ThemeColor::Default, ThemeColor::White, ThemeColor::Red, ThemeColor::Orange,
                                           ThemeColor::Yellow, ThemeColor::Green, ThemeColor::Blue, ThemeColor::Indigo,
                                           ThemeColor::Violet, ThemeColor::Rainbow};
    const ThemeColor kThemeColors[] = {ThemeColor::White, ThemeColor::Red, ThemeColor::Orange, ThemeColor::Yellow,
                                       ThemeColor::Green, ThemeColor::Blue, ThemeColor::Indigo, ThemeColor::Violet,
                                       ThemeColor::Rainbow};
    const ThemeMode kThemeModePicks[] = {ThemeMode::Default, ThemeMode::Light, ThemeMode::Dark, ThemeMode::Auto};
    const ThemeMode kThemeModes[] = {ThemeMode::Light, ThemeMode::Dark, ThemeMode::Auto};

    // The name a menu row shows, such as "Default", "Orange", "Rainbow" or "Auto".
    const char* themeColorName(ThemeColor color);
    const char* themeModeName(ThemeMode mode);
    // The word a patch and Rack's settings save it as, such as "default", "orange", "rainbow" or "auto".
    const char* themeColorWord(ThemeColor color);
    const char* themeModeWord(ThemeMode mode);
    // Whether `word` is one of those words, and if so the color or mode it names.
    bool themeColorFromWord(const char* word, ThemeColor& color);
    bool themeModeFromWord(const char* word, ThemeMode& mode);

    // The theme a panel shows for the pick `pick`: each part on Default takes `pluginDefault`'s, and Auto shows Dark
    // while `preferDark`, Rack's dark panels setting, is on and Light while it's off.
    Theme shownTheme(Theme pick, Theme pluginDefault, bool preferDark);
    // "Theme ▸"'s right-hand text for the pick `pick`: its color's and its mode's names, with "Default" before each that
    // follows `pluginDefault`, such as "Default Orange, Default Auto", "Red, Default Auto" or "Orange, Dark".
    std::string themeText(Theme pick, Theme pluginDefault);

    // The plugin's default, one for every module of the plugin, Orange and Auto until set. UI thread only.
    Theme defaultTheme();
    // Sets each part of the plugin's default that isn't Default, since Default isn't a default.
    void setDefaultTheme(Theme theme);

    // The nine colors a panel and its silkscreen take (Panel theme in docs/design.md), in the order the builder lists
    // them: White #F2F2F2, Black #000000, Red #F1453F, Orange #EF7F22, the logo's, Yellow #F5C40D, Green #3FBE4D, Blue
    // #33A7F3, Indigo #7676F8 and Violet #BE6DF2, each of the seven colors light enough for black print to read on it.
    enum class PanelColor { White, Black, Red, Orange, Yellow, Green, Blue, Indigo, Violet };
    const PanelColor kPanelColors[] = {PanelColor::White, PanelColor::Black, PanelColor::Red, PanelColor::Orange,
                                       PanelColor::Yellow, PanelColor::Green, PanelColor::Blue, PanelColor::Indigo,
                                       PanelColor::Violet};
    const int kPanelColorCount = 9;
    // The name a menu row shows, such as "Orange".
    const char* panelColorName(PanelColor color);
    // Its word, such as "orange", which names its knob's, jack's and screw's SVGs, such as res/components/jack-orange.svg.
    const char* panelColorWord(PanelColor color);
    // Its red, green and blue as 0xRRGGBB.
    unsigned panelColorRgb(PanelColor color);

    struct ArchColors;
    // What a panel or its print is painted in: one of the nine colors, or an arch of bands (PanelArch.hpp), each part
    // of one color on it taking the band behind the part (Rainbow theme in docs/design.md).
    struct Paint {
        PanelColor color = PanelColor::Black;     // its color, while it isn't an arch
        const ArchColors* arch = nullptr;         // its arch, or none
        Paint() {}
        Paint(PanelColor color) : color(color) {}
        explicit Paint(const ArchColors* arch) : arch(arch) {}
        bool isArch() const { return arch != nullptr; }
        // Its color behind a part on band `band` of its arch (hi::ui::archBandAt), or its own color
        PanelColor at(int band) const;
        bool operator==(const Paint& o) const { return arch == o.arch && (arch || color == o.color); }
        bool operator!=(const Paint& o) const { return !(*this == o); }
    };

    // What a panel draws in (Panel theme): its panel paint, its background's and its sections', and its silkscreen
    // paint, everything printed on it.
    struct PanelLook {
        Paint panel, silkscreen;
        bool operator==(const PanelLook& o) const { return panel == o.panel && silkscreen == o.silkscreen; }
        bool operator!=(const PanelLook& o) const { return !(*this == o); }
    };
    // The paint of a theme's color: the panel color of the same name, Rainbow's arch (hi::ui::kRainbowArch), and
    // Default's the plugin default's.
    Paint themePaint(ThemeColor color);
    // The look of a theme shown: Light its color's paint with Black print, and Dark a Black panel printed in its
    // color's paint, so Dark White is a Black panel with White print, Dark Orange one with Orange print and Dark
    // Rainbow one printed in Rainbow's arch.
    PanelLook themeLook(Theme shown);

    // A component's place on a panel, which picks its color from the panel's look: a knob, a jack an input or an
    // output, or a screw.
    enum class ComponentRole { Knob, InputJack, OutputJack, Screw };
    // The paint a component takes in look `look` (Component art in docs/design.md): a knob and an input jack the
    // silkscreen paint, so it stands out on the panel, and an output jack, which sits on an output strip printed in
    // the silkscreen paint, and a screw, which blends in, the panel paint. On an arch, it takes the band behind its
    // centre.
    Paint roleColor(const PanelLook& look, ComponentRole role);
}} // namespace hi::ui
