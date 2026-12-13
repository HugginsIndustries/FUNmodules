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

    namespace {
        // Adds a row for each of the eight colors to `sub`, the one `isPicked` names ticked, and `pick` picking it
        void addColorRows(rack::ui::Menu* sub, std::function<bool(hi::ui::LitColor)> isPicked, std::function<void(hi::ui::LitColor)> pick) {
            for (hi::ui::LitColor c : hi::ui::kLitColors)
                sub->addChild(hi::ui::menu::createCheckItem(hi::ui::litColorName(c), "",
                    [isPicked, c]{ return isPicked(c); },
                    [pick, c]{ pick(c); }));
        }
    }

    hi::ui::menu::StayOpenItem* createColorPickItem(const std::string& title, hi::ui::ColorPick* pick, const hi::ui::PickRules& rules) {
        return hi::ui::menu::createSubmenuItem(title, [pick, rules](rack::ui::Menu* sub) {
            for (hi::ui::ColorPick rule : rules)
                sub->addChild(hi::ui::menu::createCheckItem(hi::ui::colorPickName(rule), "",
                    [pick, rule]{ return *pick == rule; },
                    [pick, rule]{ *pick = rule; }));
            sub->addChild(new rack::ui::MenuSeparator);
            addColorRows(sub, [pick](hi::ui::LitColor c){ return *pick == hi::ui::pickOf(c); },
                              [pick](hi::ui::LitColor c){ *pick = hi::ui::pickOf(c); });
        })->withValue([pick]{ return std::string(hi::ui::colorPickName(*pick)); });
    }

    hi::ui::menu::StayOpenItem* createDisplayColorItem(const std::string& title, hi::ui::GlobalColors* colors) {
        return hi::ui::menu::createSubmenuItem(title, [colors](rack::ui::Menu* sub) {
            addColorRows(sub, [colors](hi::ui::LitColor c){ return colors->display == c; },
                              [colors](hi::ui::LitColor c){ colors->display = c; });
            sub->addChild(new rack::ui::MenuSeparator);
            sub->addChild(createColorPickItem("Channels", &colors->channels, hi::ui::kGlobalChannelPicks));
            sub->addChild(createColorPickItem("CV", &colors->cv, hi::ui::kGlobalCvPicks));
        })->withValue([colors]{ return std::string(hi::ui::litColorName(colors->display)); });
    }

    hi::ui::menu::StayOpenItem* createOutputUnitsItem(const std::string& title, hi::ui::OutputUnits* pick) {
        return hi::ui::menu::createSubmenuItem(title, [pick](rack::ui::Menu* sub) {
            for (hi::ui::OutputUnits units : hi::ui::kOutputUnitsPicks)
                sub->addChild(hi::ui::menu::createCheckItem(hi::ui::outputUnitsName(units), "",
                    [pick, units]{ return *pick == units; },
                    [pick, units]{ *pick = units; }));
        })->withValue([pick]{ return std::string(hi::ui::outputUnitsName(*pick)); });
    }
}} // namespace hi::ui
