#pragma once
/*
 * PanelTheme.hpp — every module's panel theme (Panel theme in docs/design.md): each module's own pick, Default, Orange,
 * Dark, Black or Auto, and the plugin's default, Orange, Dark, Black or Auto, which every module on Default shows and
 * which Rack keeps in its settings through the plugin's settings callbacks, by SettingsJson's defaultThemeToJson and
 * defaultThemeFromJson. Rack-free, so the core tests check it. The "Theme ▸" item is in ui/PanelMenus, and the theme a
 * panel shows under Rack's own setting in ui/PanelLayout.
 */

namespace hi { namespace ui {
    // A theme: a module's pick of any of the five, the plugin's default of Orange, Dark, Black or Auto, and the theme a
    // panel shows, Orange, Dark or Black.
    enum class Theme { Default, Orange, Dark, Black, Auto };

    // A module's own pick of its panel's theme, Default until picked, which a module with the shared panel derives from
    // beside rack::engine::Module: its patch saves it (SettingsJson's panelThemeToJson), its panel and its Panel section
    // reach it from the module, and the module browser's widget, which has no module, shows Default. UI thread only.
    struct ThemePick {
        Theme panelTheme = Theme::Default;
    };

    // The pick of `module`, which is null in the module browser, where it's Default.
    inline Theme pickOf(const ThemePick* module) { return module ? module->panelTheme : Theme::Default; }

    // The themes a module picks from, in the order "Theme ▸" lists them, and those the plugin's default takes, Default
    // left out.
    const Theme kThemePicks[] = {Theme::Default, Theme::Orange, Theme::Dark, Theme::Black, Theme::Auto};
    const Theme kThemeDefaults[] = {Theme::Orange, Theme::Dark, Theme::Black, Theme::Auto};

    // The name a menu row shows: "Default", "Orange", "Dark", "Black" or "Auto".
    const char* themeName(Theme theme);
    // The word a patch and Rack's settings save it as: "default", "orange", "dark", "black" or "auto".
    const char* themeWord(Theme theme);
    // Whether `word` is one of those words, and if so the theme it names, in `theme`.
    bool themeFromWord(const char* word, Theme& theme);

    // The theme a panel shows for the pick `pick`, Orange, Dark or Black: Default shows `pluginDefault`, and Auto, or a
    // default of Auto, shows Dark while `preferDark`, Rack's dark panels setting, is on and Orange while it's off.
    Theme shownTheme(Theme pick, Theme pluginDefault, bool preferDark);

    // The plugin's default, one for every module of the plugin, Orange until set. UI thread only.
    Theme defaultTheme();
    // Sets the plugin's default; Default isn't a default, so it changes nothing.
    void setDefaultTheme(Theme theme);
}} // namespace hi::ui
