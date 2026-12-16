#include "PanelTheme.hpp"
#include "PanelArch.hpp"
#include <cstring>

namespace hi { namespace ui {
    namespace {
        // The plugin's default, which starts as Orange in Auto (Panel theme in docs/design.md)
        Theme pluginDefault(ThemeColor::Orange, ThemeMode::Auto);
    }

    const char* themeColorName(ThemeColor color) {
        switch (color) {
            case ThemeColor::Default: return "Default";
            case ThemeColor::White: return "White";
            case ThemeColor::Red: return "Red";
            case ThemeColor::Orange: return "Orange";
            case ThemeColor::Yellow: return "Yellow";
            case ThemeColor::Green: return "Green";
            case ThemeColor::Blue: return "Blue";
            case ThemeColor::Indigo: return "Indigo";
            case ThemeColor::Violet: return "Violet";
            case ThemeColor::Rainbow: return "Rainbow";
        }
        return "";
    }

    const char* themeModeName(ThemeMode mode) {
        switch (mode) {
            case ThemeMode::Default: return "Default";
            case ThemeMode::Light: return "Light";
            case ThemeMode::Dark: return "Dark";
            case ThemeMode::Auto: return "Auto";
        }
        return "";
    }

    const char* themeColorWord(ThemeColor color) {
        switch (color) {
            case ThemeColor::Default: return "default";
            case ThemeColor::White: return "white";
            case ThemeColor::Red: return "red";
            case ThemeColor::Orange: return "orange";
            case ThemeColor::Yellow: return "yellow";
            case ThemeColor::Green: return "green";
            case ThemeColor::Blue: return "blue";
            case ThemeColor::Indigo: return "indigo";
            case ThemeColor::Violet: return "violet";
            case ThemeColor::Rainbow: return "rainbow";
        }
        return "";
    }

    const char* themeModeWord(ThemeMode mode) {
        switch (mode) {
            case ThemeMode::Default: return "default";
            case ThemeMode::Light: return "light";
            case ThemeMode::Dark: return "dark";
            case ThemeMode::Auto: return "auto";
        }
        return "";
    }

    bool themeColorFromWord(const char* word, ThemeColor& color) {
        if (!word) return false;
        for (ThemeColor c : kThemeColorPicks) {
            if (std::strcmp(word, themeColorWord(c)) != 0) continue;
            color = c;
            return true;
        }
        return false;
    }

    bool themeModeFromWord(const char* word, ThemeMode& mode) {
        if (!word) return false;
        for (ThemeMode m : kThemeModePicks) {
            if (std::strcmp(word, themeModeWord(m)) != 0) continue;
            mode = m;
            return true;
        }
        return false;
    }

    Theme shownTheme(Theme pick, Theme pluginDefault, bool preferDark) {
        Theme shown;
        shown.color = pick.color == ThemeColor::Default ? pluginDefault.color : pick.color;
        shown.mode = pick.mode == ThemeMode::Default ? pluginDefault.mode : pick.mode;
        if (shown.mode == ThemeMode::Auto) shown.mode = preferDark ? ThemeMode::Dark : ThemeMode::Light;
        return shown;
    }

    std::string themeText(Theme pick, Theme pluginDefault) {
        const std::string color = pick.color == ThemeColor::Default
            ? std::string("Default ") + themeColorName(pluginDefault.color) : std::string(themeColorName(pick.color));
        const std::string mode = pick.mode == ThemeMode::Default
            ? std::string("Default ") + themeModeName(pluginDefault.mode) : std::string(themeModeName(pick.mode));
        return color + ", " + mode;
    }

    Theme defaultTheme() { return pluginDefault; }

    void setDefaultTheme(Theme theme) {
        if (theme.color != ThemeColor::Default) pluginDefault.color = theme.color;
        if (theme.mode != ThemeMode::Default) pluginDefault.mode = theme.mode;
    }

    const char* panelColorName(PanelColor color) {
        switch (color) {
            case PanelColor::White: return "White";
            case PanelColor::Black: return "Black";
            case PanelColor::Red: return "Red";
            case PanelColor::Orange: return "Orange";
            case PanelColor::Yellow: return "Yellow";
            case PanelColor::Green: return "Green";
            case PanelColor::Blue: return "Blue";
            case PanelColor::Indigo: return "Indigo";
            case PanelColor::Violet: return "Violet";
        }
        return "";
    }

    const char* panelColorWord(PanelColor color) {
        switch (color) {
            case PanelColor::White: return "white";
            case PanelColor::Black: return "black";
            case PanelColor::Red: return "red";
            case PanelColor::Orange: return "orange";
            case PanelColor::Yellow: return "yellow";
            case PanelColor::Green: return "green";
            case PanelColor::Blue: return "blue";
            case PanelColor::Indigo: return "indigo";
            case PanelColor::Violet: return "violet";
        }
        return "";
    }

    unsigned panelColorRgb(PanelColor color) {
        switch (color) {
            case PanelColor::White: return 0xF2F2F2;
            case PanelColor::Black: return 0x000000;
            case PanelColor::Red: return 0xF1453F;
            case PanelColor::Orange: return 0xEF7F22;
            case PanelColor::Yellow: return 0xF5C40D;
            case PanelColor::Green: return 0x3FBE4D;
            case PanelColor::Blue: return 0x33A7F3;
            case PanelColor::Indigo: return 0x7676F8;
            case PanelColor::Violet: return 0xBE6DF2;
        }
        return 0;
    }

    PanelColor Paint::at(int band) const {
        return arch ? arch->paint[band < 0 ? 0 : band >= kArchBands ? kArchBands - 1 : band] : color;
    }

    Paint themePaint(ThemeColor color) {
        switch (color == ThemeColor::Default ? pluginDefault.color : color) {
            case ThemeColor::White: return PanelColor::White;
            case ThemeColor::Red: return PanelColor::Red;
            case ThemeColor::Yellow: return PanelColor::Yellow;
            case ThemeColor::Green: return PanelColor::Green;
            case ThemeColor::Blue: return PanelColor::Blue;
            case ThemeColor::Indigo: return PanelColor::Indigo;
            case ThemeColor::Violet: return PanelColor::Violet;
            case ThemeColor::Rainbow: return Paint(&kRainbowArch);
            default: return PanelColor::Orange;
        }
    }

    PanelLook themeLook(Theme shown) {
        const Paint paint = themePaint(shown.color);
        return shown.mode == ThemeMode::Dark ? PanelLook{PanelColor::Black, paint} : PanelLook{paint, PanelColor::Black};
    }

    Paint roleColor(const PanelLook& look, ComponentRole role) {
        return role == ComponentRole::Knob || role == ComponentRole::InputJack ? look.silkscreen : look.panel;
    }
}} // namespace hi::ui
