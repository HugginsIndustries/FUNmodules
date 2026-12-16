#include "ThemeLibrary.hpp"
#include <cstring>

namespace hi { namespace ui {
    namespace {
        // The plugin's own themes, as loadShippedThemes last read them
        std::vector<ThemeFile> shipped;
    }

    std::vector<std::string> loadShippedThemes(const std::string& folder, ReadText read) {
        shipped.clear();
        std::vector<std::string> reasons;
        std::string indexText;
        json_t* index = read(folder + "/index.json", indexText) ? json_loads(indexText.c_str(), 0, nullptr) : nullptr;
        const json_t* ids = json_object_get(index, "themes");
        if (!json_is_array(ids)) reasons.push_back("index.json doesn't list the themes");
        for (size_t i = 0; json_is_array(ids) && i < json_array_size(ids); ++i) {
            const char* id = json_string_value(json_array_get(ids, i));
            if (!id) {
                reasons.push_back("index.json lists something not a theme's id");
                continue;
            }
            const std::string file = std::string(id) + ".json";
            std::string text, reason;
            ThemeFile theme;
            if (!read(folder + "/" + file, text)) reasons.push_back(file + ": it can't be read");
            else if (themeFromText(text, id, theme, reason)) shipped.push_back(theme);
            else reasons.push_back(file + ": " + reason);
        }
        if (index) json_decref(index);
        return reasons;
    }

    const std::vector<ThemeFile>& shippedThemes() { return shipped; }

    const ThemeFile* findTheme(const std::string& id) {
        for (const ThemeFile& theme : shipped)
            if (theme.id == id) return &theme;
        return nullptr;
    }

    const ThemeFile& themeOf(const std::string& id) {
        static const ThemeFile none;
        const ThemeFile* theme = id.empty() ? nullptr : findTheme(id);
        if (!theme) theme = findTheme(defaultTheme().id);
        return theme ? *theme : none;
    }

    std::string themeName(const std::string& id) {
        if (id.empty()) return "Default";
        const ThemeFile* theme = findTheme(id);
        return theme ? theme->name : id;
    }

    std::string themeText(const Theme& pick, const Theme& pluginDefault) {
        const std::string theme = pick.id.empty() ? "Default " + themeName(pluginDefault.id) : themeName(pick.id);
        const std::string mode = pick.mode == ThemeMode::Default
            ? std::string("Default ") + themeModeName(pluginDefault.mode) : std::string(themeModeName(pick.mode));
        return theme + ", " + mode;
    }

    std::string themeWord(const std::string& id) { return id.empty() ? "default" : id; }

    bool themeFromWord(const char* word, std::string& id) {
        if (!word) return false;
        if (std::strcmp(word, "default") == 0) {
            id.clear();
            return true;
        }
        if (!findTheme(word)) return false;
        id = word;
        return true;
    }

    PanelLook themeLook(const Theme& shown) { return themeOf(shown.id).look(shown.mode).paints; }

    LitColor themeDisplayColor(const std::string& id, int band) { return themeOf(id).matchColor(band); }

    LitColor defaultDisplayColor(int band) { return themeDisplayColor(std::string(), band); }
}} // namespace hi::ui
