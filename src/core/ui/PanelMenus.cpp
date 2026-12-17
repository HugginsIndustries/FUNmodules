#include "PanelMenus.hpp"
#include "UserThemes.hpp"
#include "../ThemeLibrary.hpp"
#include <vector>

namespace hi { namespace ui {
    namespace {
        // A mode setting's item titled `title`, "Mode ▸" or "Default mode ▸": a submenu of a row for each of `modes`, by
        // its name, the one `picked` gives ticked and `pick` picking it, with a separator after the first row, Default,
        // if `defaultFirst`, its value the picked mode's name
        template <size_t N>
        hi::ui::menu::StayOpenItem* createThemeModeItem(const char* title, const ThemeMode (&modes)[N], bool defaultFirst,
                                                        std::function<ThemeMode()> picked, std::function<void(ThemeMode)> pick) {
            const std::vector<ThemeMode> rows(modes, modes + N);
            return hi::ui::menu::createSubmenuItem(title, [rows, defaultFirst, picked, pick](rack::ui::Menu* sub) {
                for (size_t i = 0; i < rows.size(); ++i) {
                    const ThemeMode mode = rows[i];
                    sub->addChild(hi::ui::menu::createCheckItem(themeModeName(mode), "",
                        [picked, mode]{ return picked() == mode; },
                        [pick, mode]{ pick(mode); }));
                    if (defaultFirst && i == 0) sub->addChild(new rack::ui::MenuSeparator);
                }
            })->withValue([picked]{ return std::string(themeModeName(picked())); });
        }

        // A theme setting's item titled `title`, "Color ▸" or "Default color ▸" (Themes users build in docs/design.md):
        // a submenu of Default and a separator if `withDefault`, the plugin's themes in their index's order
        // (hi::ui::shippedThemes), then, while the user has any, a separator and theirs by name (hi::ui::userThemes),
        // each by its name, the one `picked` gives ticked and `pick` picking it, and last, while `picked` gives a
        // missing theme (hi::ui::themeMissing), that theme by its id, ticked and greyed, with "Missing" as its
        // right-hand text. Its value is the picked theme's name, and its open submenu is built again once its rows
        // change, as when an undo leaves the missing theme or a read changes the themes read.
        hi::ui::menu::StayOpenItem* createThemeColorItem(const char* title, bool withDefault, std::function<std::string()> picked,
                                                         std::function<void(const std::string&)> pick) {
            return hi::ui::menu::createSubmenuItem(title, [withDefault, picked, pick](rack::ui::Menu* sub) {
                const auto addRow = [sub, picked, pick](const std::string& id) {
                    sub->addChild(hi::ui::menu::createCheckItem(themeName(id), "",
                        [picked, id]{ return picked() == id; },
                        [pick, id]{ pick(id); }));
                };
                if (withDefault) {
                    addRow(std::string());
                    sub->addChild(new rack::ui::MenuSeparator);
                }
                for (const ThemeFile& theme : shippedThemes()) addRow(theme.id);
                if (!userThemes().empty()) sub->addChild(new rack::ui::MenuSeparator);
                for (const ThemeFile& theme : userThemes()) addRow(theme.id);
                const std::string missing = picked();
                if (themeMissing(missing))
                    sub->addChild(hi::ui::menu::createCheckItem(themeName(missing), "",
                        [picked, missing]{ return picked() == missing; }, []{})
                        ->enabledWhen([]{ return false; }, kMissingThemeReason));
            })->withValue([picked]{ return themeName(picked()); })
              ->rebuildsWhen([picked]{
                  const std::string id = picked();
                  return std::to_string(themesRevision()) + (themeMissing(id) ? " " + id : std::string());
              });
        }

        // "Theme ▸", for the module of the ModuleScope it's built in, whose picks `module` holds, as appendPanelSection
        // describes it
        hi::ui::menu::StayOpenItem* createThemeItem(ThemePick* module) {
            Theme* pick = &module->panelTheme;
            return hi::ui::menu::createSubmenuItem(kThemeTitle, [module, pick](rack::ui::Menu* sub) {
                const std::function<bool()> ownPicks = [module]{ return !joinedMainOf(module); };
                const std::string reason = followsText(module);
                sub->addChild(createThemeColorItem("Color", true,
                    [pick]{ return pick->id; }, [pick](const std::string& id){ pick->id = id; })->enabledWhen(ownPicks, reason));
                sub->addChild(createThemeModeItem("Mode", kThemeModePicks, true,
                    [pick]{ return pick->mode; }, [pick](ThemeMode m){ pick->mode = m; })->enabledWhen(ownPicks, reason));
                sub->addChild(new rack::ui::MenuSeparator);
                sub->addChild(createThemeColorItem("Default color", false,
                    []{ return defaultTheme().id; }, [](const std::string& id){ setDefaultTheme(Theme(id, ThemeMode::Default)); }));
                sub->addChild(createThemeModeItem("Default mode", kThemeModes, false,
                    []{ return defaultTheme().mode; }, [](ThemeMode m){ setDefaultTheme(Theme(std::string(), m)); }));
                sub->addChild(new rack::ui::MenuSeparator);
                sub->addChild(hi::ui::menu::createClosingItem("Import theme file…", "",
                    [pick](const hi::ui::menu::RecordStep& record){ importThemeFromDialog(&pick->id, record); })
                    ->enabledWhen(ownPicks, reason));
            })->withValue([module, pick]{ return joinedMainOf(module) ? followsText(module) : themeText(*pick, defaultTheme()); });
        }
    }

    std::string followsText(const ThemePick* module) { return "Follows " + module->joinedName; }

    void appendPanelSection(rack::ui::Menu* menu, rack::engine::Module* module, ThemePick* pick) {
        hi::ui::menu::ModuleScope owner(module);
        hi::ui::menu::addSection(menu, "Panel");
        readUserThemes();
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
