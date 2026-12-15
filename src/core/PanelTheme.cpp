#include "PanelTheme.hpp"
#include <cstring>

namespace hi { namespace ui {
    namespace {
        // The plugin's default, which starts as Orange (Panel theme in docs/design.md)
        Theme pluginDefault = Theme::Orange;
    }

    const char* themeName(Theme theme) {
        switch (theme) {
            case Theme::Default: return "Default";
            case Theme::Orange: return "Orange";
            case Theme::Dark: return "Dark";
            case Theme::Black: return "Black";
            case Theme::Auto: return "Auto";
        }
        return "";
    }

    const char* themeWord(Theme theme) {
        switch (theme) {
            case Theme::Default: return "default";
            case Theme::Orange: return "orange";
            case Theme::Dark: return "dark";
            case Theme::Black: return "black";
            case Theme::Auto: return "auto";
        }
        return "";
    }

    bool themeFromWord(const char* word, Theme& theme) {
        if (!word) return false;
        for (Theme t : kThemePicks) {
            if (std::strcmp(word, themeWord(t)) != 0) continue;
            theme = t;
            return true;
        }
        return false;
    }

    Theme shownTheme(Theme pick, Theme pluginDefault, bool preferDark) {
        const Theme theme = pick == Theme::Default ? pluginDefault : pick;
        if (theme == Theme::Orange || theme == Theme::Dark || theme == Theme::Black) return theme;
        return preferDark ? Theme::Dark : Theme::Orange;
    }

    Theme defaultTheme() { return pluginDefault; }

    void setDefaultTheme(Theme theme) {
        if (theme != Theme::Default) pluginDefault = theme;
    }
}} // namespace hi::ui
