#include "PanelMenus.hpp"

namespace hi { namespace ui {
    namespace {
        // "Theme ▸", for the module of the ModuleScope it's built in, as appendPanelSection describes it
        hi::ui::menu::StayOpenItem* createThemeItem(Theme* pick) {
            return hi::ui::menu::createSubmenuItem(kThemeTitle, [pick](rack::ui::Menu* sub) {
                for (Theme theme : kThemePicks)
                    sub->addChild(hi::ui::menu::createCheckItem(themeName(theme), "",
                        [pick, theme]{ return *pick == theme; },
                        [pick, theme]{ *pick = theme; }));
                sub->addChild(new rack::ui::MenuSeparator);
                for (Theme theme : kThemeDefaults)
                    sub->addChild(hi::ui::menu::createCheckItem(std::string("Default to ") + themeName(theme), "",
                        [theme]{ return defaultTheme() == theme; },
                        [theme]{ setDefaultTheme(theme); }));
            })->withValue([pick]{ return std::string(themeName(*pick)); });
        }
    }

    void appendPanelSection(rack::ui::Menu* menu, rack::engine::Module* module, ThemePick* pick) {
        hi::ui::menu::ModuleScope owner(module);
        hi::ui::menu::addSection(menu, "Panel");
        menu->addChild(createThemeItem(&pick->panelTheme));
    }
}} // namespace hi::ui
