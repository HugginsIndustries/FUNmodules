#pragma once
/*
 * ThemeLibrary.hpp — the themes the plugin has read and every lookup of them (Themes users build in docs/design.md):
 * the plugin's own, res/themes/<id>.json, read once at its start in the order res/themes/index.json lists them; the
 * user's, from the files of their themes folder in Rack's user folder, which ui/UserThemes lists and reads at the
 * plugin's start, again at the first panel step after a module's panel is made, for a patch opened or a module added,
 * and again as a module menu opens, and after an import; a theme's name, the words a patch and Rack's settings name it by, its looks and its Match theme
 * color, each by its id; and the theme a panel shows for an id no theme read has, a missing theme's. Files are read
 * through the reader its caller gives, Rack's in the plugin (ui/RackFiles.hpp), and parsed by ThemeFiles. PanelTheme
 * and LitColors know no theme read, so the themes read change only here. A read replaces the themes read before, so
 * nothing keeps a findTheme pointer or a themeOf reference past the call it's taken in. Rack-free, so the core tests
 * check it. UI thread only.
 */
#include "LitColors.hpp"
#include "PanelTheme.hpp"
#include "ThemeFiles.hpp"
#include <string>
#include <vector>

namespace hi { namespace ui {
    // Reads the whole file at `path` into `text`, and whether it could.
    typedef bool (*ReadText)(const std::string& path, std::string& text);
    // Why a theme file that `read` couldn't read is left out or refused, as a clause to follow its file's name.
    constexpr const char* kUnreadableThemeReason = "it can't be read";

    // Reads the plugin's own themes from `folder`, res/themes/, through `read`: the ids its index.json lists under
    // "themes", in that order, each from <id>.json, in place of any read before. A theme that can't be read is left
    // out, and the reasons, each naming its file, are what it returns.
    std::vector<std::string> loadShippedThemes(const std::string& folder, ReadText read);
    // The plugin's own themes, in the order "Color ▸" lists them.
    const std::vector<ThemeFile>& shippedThemes();

    // Why a user's theme can't take the id `id`, as a clause to follow its file's name, such as "it takes the name of
    // the plugin's own Orange theme", or "" when it can: a shipped theme's id is reserved, so a patch's word always
    // names the plugin's own, and so is "default", the word a patch saves for Default (hi::ui::themeWord). The match is
    // exact, so a user's "Orange" is a theme of its own.
    std::string reservedThemeReason(const std::string& id);
    // Reads the user's themes from the files at `paths`, their themes folder's, through `read`, in place of any read
    // before: each theme file (isThemeFile) whose id isn't reserved (reservedThemeReason) and which is a theme
    // (themeFromText), in the order "Color ▸" lists them, by name, then by id. A file that can't be read or isn't a
    // theme, and one whose id is reserved, are left out, and the reasons, each naming its file, are what it returns.
    std::vector<std::string> loadUserThemes(const std::vector<std::string>& paths, ReadText read);
    // The user's themes, in the order "Color ▸" lists them, after the plugin's own.
    const std::vector<ThemeFile>& userThemes();
    // A count that goes up each time a read changes the themes read, so a panel whose drawing is kept, such as the
    // module browser's preview, draws again when a theme it shows is read again with other colors under the same id.
    unsigned themesRevision();

    // The theme whose id is `id`, among the plugin's own, then the user's, or null while none read has it.
    const ThemeFile* findTheme(const std::string& id);
    // Whether `id` names a theme no theme read has, a missing theme, such as a user's whose file has gone: never
    // Default's, empty.
    bool themeMissing(const std::string& id);
    // The theme a panel shows for theme `id`: the theme read with that id, or for Default's, empty, and a missing
    // theme's, the plugin default's (hi::ui::defaultTheme), or while that's missing too, the plugin's first default's,
    // Orange (hi::ui::kFirstDefaultTheme), or while no theme is read at all, one of two black looks.
    const ThemeFile& themeOf(const std::string& id);

    // The name a menu row shows for the theme `id` names: the name its theme file gives, such as "Orange", "Default"
    // for Default's, and for a missing theme its id, since only its file has its name.
    std::string themeName(const std::string& id);
    // "Theme ▸"'s right-hand text for the pick `pick`: its theme's and its mode's names, with "Default" before each that
    // follows `pluginDefault`, and "(missing)" after a missing theme's, such as "Default Orange, Default Auto", "Red,
    // Default Auto", "Orange, Dark" or "sunset (missing), Dark".
    std::string themeText(const Theme& pick, const Theme& pluginDefault);
    // The word a patch and Rack's settings save the theme `id` names as: its id, such as "orange", or "default" for
    // Default's, an id no theme takes.
    std::string themeWord(const std::string& id);
    // Whether `word` names a theme, and if so the theme it names: "default" Default's, empty, and any other word a
    // theme's id, whether a theme read has it or not, so a patch or Rack's settings naming a theme whose file has gone
    // keep it, saving it again (themeWord), and show it once its file is back (themeMissing). An empty word names none.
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
