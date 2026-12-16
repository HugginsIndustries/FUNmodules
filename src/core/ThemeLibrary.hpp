#pragma once
/*
 * ThemeLibrary.hpp — the themes the plugin has read and every lookup of them (Themes users build in docs/design.md):
 * the plugin's own, res/themes/<id>.json, read once at its start in the order res/themes/index.json lists them; a
 * theme's name, the words a patch and Rack's settings name it by, its looks and its Match theme color, each by its id;
 * and the theme a panel shows for an id no theme read has. Files are read through the reader its caller gives, Rack's
 * in the plugin (ui/RackFiles.hpp), and parsed by ThemeFiles. PanelTheme and LitColors know no theme read, so the
 * themes read change only here. Rack-free, so the core tests check it. UI thread only.
 */
#include "LitColors.hpp"
#include "PanelTheme.hpp"
#include "ThemeFiles.hpp"
#include <string>
#include <vector>

namespace hi { namespace ui {
    // Reads the whole file at `path` into `text`, and whether it could.
    typedef bool (*ReadText)(const std::string& path, std::string& text);

    // Reads the plugin's own themes from `folder`, res/themes/, through `read`: the ids its index.json lists under
    // "themes", in that order, each from <id>.json, in place of any read before. A theme that can't be read is left
    // out, and the reasons, each naming its file, are what it returns.
    std::vector<std::string> loadShippedThemes(const std::string& folder, ReadText read);
    // The plugin's own themes, in the order "Color ▸" lists them.
    const std::vector<ThemeFile>& shippedThemes();
    // The theme whose id is `id`, or null while none read has it.
    const ThemeFile* findTheme(const std::string& id);
    // The theme a panel shows for theme `id`: the theme read with that id, or for Default's, empty, and an id no theme
    // read has, the plugin default's (hi::ui::defaultTheme), or while no theme is read at all, one of two black looks.
    const ThemeFile& themeOf(const std::string& id);

    // The name a menu row shows for the theme `id` names: the name its theme file gives, such as "Orange", "Default"
    // for Default's, and the id itself while no theme read has it.
    std::string themeName(const std::string& id);
    // "Theme ▸"'s right-hand text for the pick `pick`: its theme's and its mode's names, with "Default" before each that
    // follows `pluginDefault`, such as "Default Orange, Default Auto", "Red, Default Auto" or "Orange, Dark".
    std::string themeText(const Theme& pick, const Theme& pluginDefault);
    // The word a patch and Rack's settings save the theme `id` names as: its id, such as "orange", or "default" for
    // Default's, an id no theme takes.
    std::string themeWord(const std::string& id);
    // Whether `word` is "default" or the id of a theme read, and if so the theme it names, empty for Default's.
    bool themeFromWord(const char* word, std::string& id);

    // The look of a theme shown, its theme's Light or Dark look (themeOf), such as Orange's: Light an Orange panel with
    // Black print, and Dark a Black panel printed in Orange.
    PanelLook themeLook(const Theme& shown);
    // A panel theme's own display color for a part lit over band `band` of an arch (hi::ui::archBandAt), the band a
    // display, a part of it or a knob's ring takes (Lit displays, Panel theme, Rainbow theme in docs/design.md): the
    // color Match theme lights in on theme `id`, in Light and Dark alike, as its theme file gives it, so White and Dark
    // White show White and Dark Orange Orange, and on an arch each band's display color, so Rainbow lights each display
    // and ring in the band behind it, and Default's the plugin default theme's (themeOf).
    LitColor themeDisplayColor(const std::string& id, int band);
    // The display color a new module's part lit over band `band` shows, Match theme on the plugin's default theme,
    // which a display with no module, as in the module browser, shows.
    LitColor defaultDisplayColor(int band);
}} // namespace hi::ui
