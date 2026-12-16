#pragma once
/*
 * PanelMenus.hpp — the menu items every module's panel shares: the module menu's Panel section with "Theme ▸" (Panel
 * theme in docs/design.md), the display colors' items, a channel's "Color ▸" and "CV color ▸", and "Display color
 * ▸" (Lit displays), and the readouts' "Output units ▸" (Output units). Free functions, so the module harness builds
 * them and drives their rows without a window.
 */
#include "MenuHelpers.hpp"
#include "../DisplayColors.hpp"
#include "../OutputUnits.hpp"
#include "../PanelTheme.hpp"
#include <string>

namespace hi { namespace ui {
    // The Theme item's title, with which its rows' undo step names start.
    constexpr const char* kThemeTitle = "Theme";

    // Adds the module menu's Panel section with "Theme ▸" (Panel theme in docs/design.md), its value the module's
    // theme, `pick`, with "Default" before each part that follows the plugin's default (hi::ui::themeText), such as
    // "Default Orange, Default Auto". Its submenu holds the module's own picks, "Color ▸", Default, a separator and the
    // plugin's themes, by their names, in their index's order (hi::ui::shippedThemes), and "Mode ▸", Default, a
    // separator, Light, Dark and Auto, then after a separator the plugin's defaults for every module
    // (hi::ui::defaultTheme), "Default color ▸", the plugin's themes, and "Default mode ▸", Light, Dark and Auto, each
    // its pick ticked and its value its pick's name. Every row is a stay-open item, so themes
    // can be compared without reopening the menu, and each panel shows its new theme from the next frame.
    // - While the module is a Blank or an expander joined into a main module's set, which shows the main module's theme
    //   (hi::ui::joinedMainOf, Joined panels in docs/design.md), "Theme ▸"'s value is "Follows" and the main module's
    //   name, such as "Follows PolyQuanta", and "Color ▸" and "Mode ▸" are greyed, opening nothing, with that as their
    //   right-hand text, while the plugin's defaults stay open to it. It builds them in a ModuleScope of `module` of its own, so a pick
    // is one undo step whatever menu it's added to, such as "Theme Color Red", since the patch saves the pick, while a
    // default is a preference Rack's settings keep, which leaves the module's patch as it was, so it records no step
    // (Menu changes undo). A module adds its own items to the section after it, such as PolyQuanta's layout export.
    void appendPanelSection(rack::ui::Menu* menu, rack::engine::Module* module, ThemePick* pick);
    // The same, for a module that holds its own pick, as each module with the shared panel does.
    template <class TModule>
    void appendPanelSection(rack::ui::Menu* menu, TModule* module) {
        appendPanelSection(menu, static_cast<rack::engine::Module*>(module), static_cast<ThemePick*>(module));
    }

    // A color setting's item, titled `title`, such as a channel's "Color ▸": a submenu of the rules `rules` offers, such
    // as Match global, then a separator and the eight colors, the pick `pick` points to ticked, its value the pick's
    // name, such as "Rainbow". Every row is a stay-open item, so colors can be compared without reopening the menu, and
    // a pick is one undo step for the module of the ModuleScope it's built in, named after its item's path and its row,
    // such as "Color Green" (Menu changes undo in docs/design.md).
    hi::ui::menu::StayOpenItem* createColorPickItem(const std::string& title, hi::ui::ColorPick* pick, const hi::ui::PickRules& rules);
    // "Display color ▸", titled `title`, the global display colors `colors` (Lit displays in docs/design.md): Match
    // theme, then a separator and the eight colors, which set the display color, its value, such as "Match theme", then
    // a separator, "Channels ▸" and "CV ▸", each a color setting's item, with Match global and Rainbow, and Match
    // channel and Reverse. Its rows are as createColorPickItem's, so "Channels ▸"'s Rainbow is the step "Display color
    // Channels Rainbow".
    hi::ui::menu::StayOpenItem* createDisplayColorItem(const std::string& title, hi::ui::GlobalColors* colors);
    // "Output units ▸", titled `title`, the readouts' units `pick` (Output units in docs/design.md): a submenu of
    // the four units in kOutputUnitsPicks' order, the pick ticked, its value the pick's name, such as "Hertz (Hz)".
    // Its rows are stay-open items, so the readouts can be compared without reopening the menu, and a pick is one
    // undo step for the module of the ModuleScope it's built in, named after its item and its row, such as "Output
    // units Cents from A4 (¢)" (Menu changes undo).
    hi::ui::menu::StayOpenItem* createOutputUnitsItem(const std::string& title, hi::ui::OutputUnits* pick);
}} // namespace hi::ui
