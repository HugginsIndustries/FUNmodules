#pragma once
/*
 * PanelMenus.hpp — the menu section every module's panel shares: the module menu's Panel section with "Theme ▸" (Panel
 * theme in docs/design.md). A free function, so the module harness builds it and drives its rows without a window.
 */
#include "MenuHelpers.hpp"
#include "../PanelTheme.hpp"

namespace hi { namespace ui {
    // The Theme item's title, with which its rows' undo step names start.
    constexpr const char* kThemeTitle = "Theme";

    // Adds the module menu's Panel section with "Theme ▸", its value the module's pick, such as "Default": its submenu
    // lists the module's own pick, `pick`, Default, Orange, Dark or Auto, ticked, then the plugin's default for every
    // module, "Default to Orange", "Default to Dark" and "Default to Auto", ticked (hi::ui::defaultTheme). Every row is a
    // stay-open item, so themes can be compared without reopening the menu, and each panel shows its new theme from the
    // next frame. It builds them in a ModuleScope of `module` of its own, so a pick is one undo step whatever menu it's
    // added to, since the patch saves the pick, while the plugin's default is a preference Rack's settings keep, which
    // leaves the module's patch as it was, so it records no step (Menu changes undo). A module adds its own items to the
    // section after it, such as PolyQuanta's layout export.
    void appendPanelSection(rack::ui::Menu* menu, rack::engine::Module* module, ThemePick* pick);
    // The same, for a module that holds its own pick, as each module with the shared panel does.
    template <class TModule>
    void appendPanelSection(rack::ui::Menu* menu, TModule* module) {
        appendPanelSection(menu, static_cast<rack::engine::Module*>(module), static_cast<ThemePick*>(module));
    }
}} // namespace hi::ui
