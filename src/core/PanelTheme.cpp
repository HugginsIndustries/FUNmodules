#include "PanelTheme.hpp"
#include <algorithm>
#include <cstring>

namespace hi { namespace ui {
    namespace {
        // The plugin's default, which starts as Orange in Auto (Panel theme in docs/design.md)
        Theme pluginDefault(kFirstDefaultTheme, ThemeMode::Auto);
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

    const char* themeModeWord(ThemeMode mode) {
        switch (mode) {
            case ThemeMode::Default: return "default";
            case ThemeMode::Light: return "light";
            case ThemeMode::Dark: return "dark";
            case ThemeMode::Auto: return "auto";
        }
        return "";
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

    Theme shownTheme(const Theme& pick, const Theme& pluginDefault, bool preferDark) {
        Theme shown;
        shown.id = pick.id.empty() ? pluginDefault.id : pick.id;
        shown.mode = pick.mode == ThemeMode::Default ? pluginDefault.mode : pick.mode;
        if (shown.mode == ThemeMode::Auto) shown.mode = preferDark ? ThemeMode::Dark : ThemeMode::Light;
        return shown;
    }

    Theme defaultTheme() { return pluginDefault; }

    void setDefaultTheme(const Theme& theme) {
        if (!theme.id.empty()) pluginDefault.id = theme.id;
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

    bool panelColorFromWord(const char* word, PanelColor& color) {
        if (!word) return false;
        for (PanelColor c : kPanelColors) {
            if (std::strcmp(word, panelColorWord(c)) != 0) continue;
            color = c;
            return true;
        }
        return false;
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

    Paint::Paint(const PanelColor (&archBands)[kArchBands]) : arch(true) {
        std::copy(archBands, archBands + kArchBands, bands);
    }

    PanelColor Paint::at(int band) const {
        return arch ? bands[band < 0 ? 0 : band >= kArchBands ? kArchBands - 1 : band] : color;
    }

    bool Paint::operator==(const Paint& o) const {
        return arch == o.arch && (arch ? std::equal(bands, bands + kArchBands, o.bands) : color == o.color);
    }

    Paint roleColor(const PanelLook& look, ComponentRole role) {
        return role == ComponentRole::Knob || role == ComponentRole::InputJack ? look.silkscreen : look.panel;
    }
}} // namespace hi::ui
