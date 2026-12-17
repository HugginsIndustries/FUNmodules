#include "ThemeLibrary.hpp"
#include <algorithm>
#include <cctype>
#include <cstring>

namespace hi { namespace ui {
    namespace {
        // The plugin's own themes, as loadShippedThemes last read them, and the user's, as loadUserThemes last read them
        std::vector<ThemeFile> shipped, user;
        // themesRevision's count
        unsigned revision = 0;

        // `text` with its ASCII letters lower case, so names sort as a reader reads them, "apple" before "Banana"
        std::string folded(const std::string& text) {
            std::string out = text;
            for (char& c : out) c = (char)std::tolower((unsigned char)c);
            return out;
        }
    }

    std::vector<std::string> loadShippedThemes(const std::string& folder, ReadText read) {
        shipped.clear();
        ++revision;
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
            if (!read(folder + "/" + file, text)) reasons.push_back(file + ": " + kUnreadableThemeReason);
            else if (themeFromText(text, id, theme, reason)) shipped.push_back(theme);
            else reasons.push_back(file + ": " + reason);
        }
        if (index) json_decref(index);
        return reasons;
    }

    const std::vector<ThemeFile>& shippedThemes() { return shipped; }

    std::string reservedThemeReason(const std::string& id) {
        if (id == themeWord(std::string())) return "it takes the name \"" + id + "\", which a patch saves for Default";
        for (const ThemeFile& theme : shipped)
            if (theme.id == id) return "it takes the name of the plugin's own " + theme.name + " theme";
        return std::string();
    }

    std::vector<std::string> loadUserThemes(const std::vector<std::string>& paths, ReadText read) {
        std::vector<ThemeFile> themes;
        std::vector<std::string> reasons;
        for (const std::string& path : paths) {
            if (!isThemeFile(path)) continue;
            const std::string file = fileNameOf(path), id = themeIdOf(path), reserved = reservedThemeReason(id);
            std::string text, reason;
            ThemeFile theme;
            if (!reserved.empty()) reasons.push_back(file + ": " + reserved);
            else if (!read(path, text)) reasons.push_back(file + ": " + kUnreadableThemeReason);
            else if (themeFromText(text, id, theme, reason)) themes.push_back(theme);
            else reasons.push_back(file + ": " + reason);
        }
        std::sort(themes.begin(), themes.end(), [](const ThemeFile& a, const ThemeFile& b) {
            const std::string aName = folded(a.name), bName = folded(b.name);
            return aName != bName ? aName < bName : a.id < b.id;
        });
        if (themes != user) {
            user = themes;
            ++revision;
        }
        return reasons;
    }

    const std::vector<ThemeFile>& userThemes() { return user; }

    unsigned themesRevision() { return revision; }

    const ThemeFile* findTheme(const std::string& id) {
        for (const std::vector<ThemeFile>* themes : {&shipped, &user})
            for (const ThemeFile& theme : *themes)
                if (theme.id == id) return &theme;
        return nullptr;
    }

    bool themeMissing(const std::string& id) { return !id.empty() && !findTheme(id); }

    const ThemeFile& themeOf(const std::string& id) {
        static const ThemeFile none;
        const ThemeFile* theme = id.empty() ? nullptr : findTheme(id);
        if (!theme) theme = findTheme(defaultTheme().id);
        if (!theme) theme = findTheme(kFirstDefaultTheme);
        return theme ? *theme : none;
    }

    std::string themeName(const std::string& id) {
        if (id.empty()) return "Default";
        const ThemeFile* theme = findTheme(id);
        return theme ? theme->name : id;
    }

    std::string themeText(const Theme& pick, const Theme& pluginDefault) {
        const auto marked = [](const std::string& id) {
            return themeName(id) + (themeMissing(id) ? " (missing)" : "");
        };
        const std::string theme = pick.id.empty() ? "Default " + marked(pluginDefault.id) : marked(pick.id);
        const std::string mode = pick.mode == ThemeMode::Default
            ? std::string("Default ") + themeModeName(pluginDefault.mode) : std::string(themeModeName(pick.mode));
        return theme + ", " + mode;
    }

    std::string themeWord(const std::string& id) { return id.empty() ? "default" : id; }

    bool themeFromWord(const char* word, std::string& id) {
        if (!word || !*word) return false;
        id = std::strcmp(word, "default") == 0 ? std::string() : std::string(word);
        return true;
    }

    PanelLook themeLook(const Theme& shown) { return themeOf(shown.id).look(shown.mode).paints; }

    LitColor themeDisplayColor(const std::string& id, int band) { return themeOf(id).matchColor(band); }

    LitColor defaultDisplayColor(int band) { return themeDisplayColor(std::string(), band); }
}} // namespace hi::ui
