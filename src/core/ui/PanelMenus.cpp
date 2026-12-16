#include "PanelMenus.hpp"
#include <vector>

namespace hi { namespace ui {
    namespace {
        // A submenu titled `title` of a row for each of `values`, named by `name`, the one `picked` gives ticked and
        // `pick` picking it, with a separator after the first row, Default, if `defaultFirst`, its value the picked
        // row's name
        template <class T, size_t N>
        hi::ui::menu::StayOpenItem* createThemePartItem(const char* title, const T (&values)[N], bool defaultFirst,
                                                       const char* (*name)(T), std::function<T()> picked,
                                                       std::function<void(T)> pick) {
            const std::vector<T> rows(values, values + N);
            return hi::ui::menu::createSubmenuItem(title, [rows, defaultFirst, name, picked, pick](rack::ui::Menu* sub) {
                for (size_t i = 0; i < rows.size(); ++i) {
                    const T value = rows[i];
                    sub->addChild(hi::ui::menu::createCheckItem(name(value), "",
                        [picked, value]{ return picked() == value; },
                        [pick, value]{ pick(value); }));
                    if (defaultFirst && i == 0) sub->addChild(new rack::ui::MenuSeparator);
                }
            })->withValue([name, picked]{ return std::string(name(picked())); });
        }

        // What a joined module's "Theme ▸" and its greyed picks say, such as "Follows PolyQuanta"
        std::string followsText(const ThemePick* module) { return "Follows " + module->joinedName; }

        // "Theme ▸", for the module of the ModuleScope it's built in, whose picks `module` holds, as appendPanelSection
        // describes it
        hi::ui::menu::StayOpenItem* createThemeItem(ThemePick* module) {
            Theme* pick = &module->panelTheme;
            return hi::ui::menu::createSubmenuItem(kThemeTitle, [module, pick](rack::ui::Menu* sub) {
                const std::function<bool()> ownPicks = [module]{ return !joinedMainOf(module); };
                const std::string reason = followsText(module);
                sub->addChild(createThemePartItem<ThemeColor>("Color", kThemeColorPicks, true, themeColorName,
                    [pick]{ return pick->color; }, [pick](ThemeColor c){ pick->color = c; })->enabledWhen(ownPicks, reason));
                sub->addChild(createThemePartItem<ThemeMode>("Mode", kThemeModePicks, true, themeModeName,
                    [pick]{ return pick->mode; }, [pick](ThemeMode m){ pick->mode = m; })->enabledWhen(ownPicks, reason));
                sub->addChild(new rack::ui::MenuSeparator);
                sub->addChild(createThemePartItem<ThemeColor>("Default color", kThemeColors, false, themeColorName,
                    []{ return defaultTheme().color; }, [](ThemeColor c){ setDefaultTheme(Theme(c, ThemeMode::Default)); }));
                sub->addChild(createThemePartItem<ThemeMode>("Default mode", kThemeModes, false, themeModeName,
                    []{ return defaultTheme().mode; }, [](ThemeMode m){ setDefaultTheme(Theme(ThemeColor::Default, m)); }));
            })->withValue([module, pick]{ return joinedMainOf(module) ? followsText(module) : themeText(*pick, defaultTheme()); });
        }
    }

    void appendPanelSection(rack::ui::Menu* menu, rack::engine::Module* module, ThemePick* pick) {
        hi::ui::menu::ModuleScope owner(module);
        hi::ui::menu::addSection(menu, "Panel");
        menu->addChild(createThemeItem(pick));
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

    namespace {
        // Adds a row for each rule `rules` offers to `sub`, then a separator and the eight colors, `pick` ticked
        void addPickRows(rack::ui::Menu* sub, hi::ui::ColorPick* pick, const hi::ui::PickRules& rules) {
            for (hi::ui::ColorPick rule : rules)
                sub->addChild(hi::ui::menu::createCheckItem(hi::ui::colorPickName(rule), "",
                    [pick, rule]{ return *pick == rule; },
                    [pick, rule]{ *pick = rule; }));
            sub->addChild(new rack::ui::MenuSeparator);
            addColorRows(sub, [pick](hi::ui::LitColor c){ return *pick == hi::ui::pickOf(c); },
                              [pick](hi::ui::LitColor c){ *pick = hi::ui::pickOf(c); });
        }
    }

    hi::ui::menu::StayOpenItem* createColorPickItem(const std::string& title, hi::ui::ColorPick* pick, const hi::ui::PickRules& rules) {
        return hi::ui::menu::createSubmenuItem(title, [pick, rules](rack::ui::Menu* sub) { addPickRows(sub, pick, rules); })
            ->withValue([pick]{ return std::string(hi::ui::colorPickName(*pick)); });
    }

    hi::ui::menu::StayOpenItem* createDisplayColorItem(const std::string& title, hi::ui::GlobalColors* colors) {
        return hi::ui::menu::createSubmenuItem(title, [colors](rack::ui::Menu* sub) {
            addPickRows(sub, &colors->display, hi::ui::kGlobalDisplayPicks);
            sub->addChild(new rack::ui::MenuSeparator);
            sub->addChild(createColorPickItem("Channels", &colors->channels, hi::ui::kGlobalChannelPicks));
            sub->addChild(createColorPickItem("CV", &colors->cv, hi::ui::kGlobalCvPicks));
        })->withValue([colors]{ return std::string(hi::ui::colorPickName(colors->display)); });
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
