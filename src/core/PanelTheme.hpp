#pragma once
/*
 * PanelTheme.hpp — every module's panel theme (Panel theme in docs/design.md): a theme, named by the id of a theme
 * file, and a mode, Light, Dark or Auto, each the module's own pick or Default, which follows the plugin's default for
 * every module, which Rack keeps in its settings through the plugin's settings callbacks, by SettingsJson's
 * defaultThemeToJson and defaultThemeFromJson; and what a look is made of, a panel paint and a silkscreen paint, each
 * one of the nine panel colors or an arch of them (PanelArch.hpp), with the paint each knob, jack and screw takes from
 * it. It knows no theme file: ThemeLibrary looks a theme's looks, name and words up among those read. Rack-free, so the
 * core tests check it. The "Theme ▸" item is in ui/PanelMenus, and the theme a panel shows under Rack's own setting,
 * and its drawing, in ui/PanelLayout.
 */
#include "PanelArch.hpp"
#include <functional>
#include <string>

namespace hi { namespace ui {
    // A theme's mode: Light, its theme's Light look, such as a color's panel with black print, Dark, its Dark look, such
    // as a black panel printed in the color, or Auto, which shows Light or Dark by Rack's dark panels setting, or
    // Default, which follows the plugin's default.
    enum class ThemeMode { Default, Light, Dark, Auto };

    // A theme: a module's pick, each part its own or Default, apart from each other; the plugin's default, neither
    // part Default; or the theme a panel shows, its mode Light or Dark. Its theme is the id of a theme file, such as
    // "orange" or "rainbow" (ThemeFiles.hpp), whether a theme read has it or it's a missing theme's, whose file has
    // gone, or empty, Default.
    struct Theme {
        std::string id;
        ThemeMode mode = ThemeMode::Default;
        Theme() {}
        Theme(const std::string& id, ThemeMode mode) : id(id), mode(mode) {}
        bool operator==(const Theme& o) const { return id == o.id && mode == o.mode; }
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
    inline const Theme& themePickOf(const ThemePick* module) {
        static const Theme none;
        if (!module) return none;
        const ThemePick* main = joinedMainOf(module);
        return main ? main->panelTheme : module->panelTheme;
    }

    // The modes in the order "Theme ▸"'s submenus list them: a module's picks, Default first, then those the plugin's
    // default takes. Its themes are the theme files', in their order (ThemeLibrary's shippedThemes).
    const ThemeMode kThemeModePicks[] = {ThemeMode::Default, ThemeMode::Light, ThemeMode::Dark, ThemeMode::Auto};
    const ThemeMode kThemeModes[] = {ThemeMode::Light, ThemeMode::Dark, ThemeMode::Auto};

    // The name a menu row shows, such as "Default" or "Auto".
    const char* themeModeName(ThemeMode mode);
    // The word a patch and Rack's settings save it as, such as "default" or "auto".
    const char* themeModeWord(ThemeMode mode);
    // Whether `word` is one of those words, and if so the mode it names.
    bool themeModeFromWord(const char* word, ThemeMode& mode);

    // The theme a panel shows for the pick `pick`: each part on Default takes `pluginDefault`'s, and Auto shows Dark
    // while `preferDark`, Rack's dark panels setting, is on and Light while it's off.
    Theme shownTheme(const Theme& pick, const Theme& pluginDefault, bool preferDark);

    // The theme the plugin's default starts on, Orange, the plugin's signature look, which a panel also shows while the
    // default names a missing theme (Panel theme and Themes users build in docs/design.md).
    constexpr const char* kFirstDefaultTheme = "orange";
    // The plugin's default, one for every module of the plugin, Orange (kFirstDefaultTheme) and Auto until set. UI
    // thread only.
    Theme defaultTheme();
    // Sets each part of the plugin's default that isn't Default, since Default isn't a default.
    void setDefaultTheme(const Theme& theme);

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
    // Whether `word` is one of those words, and if so the color it names, in `color`.
    bool panelColorFromWord(const char* word, PanelColor& color);
    // Its red, green and blue as 0xRRGGBB.
    unsigned panelColorRgb(PanelColor color);

    // What a panel or its print is painted in: one of the nine colors, or an arch's seven bands (PanelArch.hpp), each
    // one of the nine but Black, the outermost first, each part of one color on it taking the band behind the part
    // (Rainbow theme in docs/design.md). An arch holds its bands' colors itself, so a paint never points into the theme
    // it came from.
    struct Paint {
        PanelColor color = PanelColor::Black;     // its color, while it isn't an arch
        bool arch = false;                        // whether it's an arch
        PanelColor bands[kArchBands] = {};        // its arch's bands, the outermost first, while it's an arch
        Paint() {}
        Paint(PanelColor color) : color(color) {}
        explicit Paint(const PanelColor (&archBands)[kArchBands]);
        bool isArch() const { return arch; }
        // Its color behind a part on band `band` of its arch (hi::ui::archBandAt), or its own color
        PanelColor at(int band) const;
        bool operator==(const Paint& o) const;
        bool operator!=(const Paint& o) const { return !(*this == o); }
    };

    // What a panel draws in (Panel theme): its panel paint, its background's and its sections', and its silkscreen
    // paint, everything printed on it.
    struct PanelLook {
        Paint panel, silkscreen;
        bool operator==(const PanelLook& o) const { return panel == o.panel && silkscreen == o.silkscreen; }
        bool operator!=(const PanelLook& o) const { return !(*this == o); }
    };

    // A component's place on a panel, which picks its color from the panel's look: a knob, a jack an input or an
    // output, or a screw.
    enum class ComponentRole { Knob, InputJack, OutputJack, Screw };
    // The paint a component takes in look `look` (Component art in docs/design.md): a knob and an input jack the
    // silkscreen paint, so it stands out on the panel, and an output jack, which sits on an output strip printed in
    // the silkscreen paint, and a screw, which blends in, the panel paint. On an arch, it takes the band behind its
    // centre.
    Paint roleColor(const PanelLook& look, ComponentRole role);
}} // namespace hi::ui
