#pragma once
/*
 * ThemeFiles.hpp — the theme file's format (Themes users build in docs/design.md): a theme's name, its Light look and
 * its Dark look, each a panel paint and a silkscreen paint with the components' picks, its arch's seven bands, and the
 * display color Match theme lights in; and reading a theme from its file's text and writing it as that text, through
 * jansson. A theme's id is its file's name without ".json", which a patch and Rack's settings name it by, such as
 * "orange". It reads and writes no file itself: the caller reads and writes the text through Rack (ui/RackFiles.hpp).
 * Rack-free, so the core tests check it. ThemeLibrary holds the themes read and every lookup of them.
 *
 * A theme file, every color one of the nine panel colors' words (panelColorWord):
 *   {
 *     "name": "Rainbow",                                      the name the menus show
 *     "light": {"panel": "arch", "silkscreen": "black"},      each look's two paints, a color's word or "arch"
 *     "dark": {"panel": "black", "silkscreen": "arch",
 *              "knobs": "white", "inputs": "white", "outputs": "black", "screws": "black",   group picks, any of them
 *              "screwCorners": {"topLeft": "red"},            a pick for each corner's screws, any of the four
 *              "modules": {"PolyQuanta": {"CHANGE 1": "red"}}},   single parts, by the module's slug and the part's label
 *     "arch": {"shape": "arch", "bands": ["red", "orange", "yellow", "green", "blue", "indigo", "violet"]},
 *     "match": "arch"                                         one of the eight display colors' words, or "arch"
 *   }
 * "arch" is there while a paint or "match" names it: its shape, "arch", the one in PanelArch.hpp, and its seven bands,
 * the outermost first, each a color but Black, each lighting in the display color of its name on Match theme.
 */
#include "LitColors.hpp"
#include "PanelArch.hpp"
#include "PanelScrews.hpp"
#include "PanelTheme.hpp"
#include <jansson.h>
#include <map>
#include <string>

namespace hi { namespace ui {
    // A component color a theme picks, or none, so the component takes its group's pick or its role's color
    // (roleColor).
    struct PartColor {
        bool picked = false;
        PanelColor color = PanelColor::Black;
        PartColor() {}
        PartColor(PanelColor color) : picked(true), color(color) {}
        // Its color, or `otherwise` while it has none
        PanelColor colorOr(PanelColor otherwise) const { return picked ? color : otherwise; }
        bool operator==(const PartColor& o) const { return picked == o.picked && (!picked || color == o.color); }
        bool operator!=(const PartColor& o) const { return !(*this == o); }
    };

    // A look's picks of its components' colors (Component art in docs/design.md): every knob's, every input jack's,
    // every output jack's and every screw's, each corner's screws', by ScrewCorner, and each module's single parts', by
    // its slug and the part's label, such as PolyQuanta's "CHANGE 1".
    struct ComponentPicks {
        PartColor knobs, inputs, outputs, screws;
        PartColor screwCorners[kScrewCornerCount];
        std::map<std::string, std::map<std::string, PanelColor>> modules;
        bool operator==(const ComponentPicks& o) const;
        bool operator!=(const ComponentPicks& o) const { return !(*this == o); }
    };

    // One of a theme's two looks: its panel and silkscreen paints, and its components' picks.
    struct ThemeLook {
        PanelLook paints;
        ComponentPicks picks;
        bool operator==(const ThemeLook& o) const { return paints == o.paints && picks == o.picks; }
        bool operator!=(const ThemeLook& o) const { return !(*this == o); }
    };

    // The display color Match theme lights a theme's displays and knob rings in, in Light and Dark alike (Lit displays
    // in docs/design.md): one of the eight, or on `arch` the display color of the name of its arch's band behind each
    // part (litColorOf).
    struct MatchColor {
        bool arch = false;
        LitColor color = LitColor::White;
        bool operator==(const MatchColor& o) const { return arch == o.arch && (arch || color == o.color); }
        bool operator!=(const MatchColor& o) const { return !(*this == o); }
    };

    // A theme, as its file gives it.
    struct ThemeFile {
        std::string id;                          // its file's name without ".json"
        std::string name;                        // the name the menus show
        ThemeLook light, dark;
        bool hasArch = false;                    // whether it has an arch
        PanelColor archBands[kArchBands] = {};   // its arch's bands, the outermost first, while it has one
        MatchColor match;
        // Its look in mode `mode`: Dark's, or Light's for any other
        const ThemeLook& look(ThemeMode mode) const { return mode == ThemeMode::Dark ? dark : light; }
        // The display color Match theme lights a part over band `band` of an arch in (hi::ui::archBandAt)
        LitColor matchColor(int band) const;
        bool operator==(const ThemeFile& o) const;
        bool operator!=(const ThemeFile& o) const { return !(*this == o); }
    };

    // The file's name in `path`, after its last folder, by either kind of slash, so a Windows path's too.
    std::string fileNameOf(const std::string& path);
    // Whether `path` names a theme file: whether its file's name ends ".json", after a name of its own.
    bool isThemeFile(const std::string& path);
    // The id of the theme file at `path`: its file's name without ".json", such as "orange" for res/themes/orange.json.
    std::string themeIdOf(const std::string& path);
    // Reads the theme whose JSON is `root` and whose id is `id` into `theme`, or, for JSON that isn't a theme, leaves
    // `theme` as it was and gives why in `reason`, a sentence such as "its Dark look has no panel color": one that lacks
    // a name, a look or either of a look's paints, names something not a color or a color where it can't be one, such as
    // a Black band, or names the arch without one. Keys it doesn't know are left out.
    bool themeFromJson(const json_t* root, const std::string& id, ThemeFile& theme, std::string& reason);
    // Reads the theme whose file's text is `text` and whose id is `id` as themeFromJson does, `reason` also saying when
    // the text isn't JSON.
    bool themeFromText(const std::string& text, const std::string& id, ThemeFile& theme, std::string& reason);
    // `theme` as its file holds it, which themeFromJson reads back the same: its paints and each pick it has, "arch"
    // only while it has one. Its id is its file's name, so it isn't in it. The caller owns the result.
    json_t* themeToJson(const ThemeFile& theme);
    // `theme` as its file's text, its JSON indented by two spaces.
    std::string themeToText(const ThemeFile& theme);
}} // namespace hi::ui
