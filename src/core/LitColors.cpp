#include "LitColors.hpp"
#include <cstring>

namespace hi { namespace ui {
    const char* litColorName(LitColor color) {
        switch (color) {
            case LitColor::White: return "White";
            case LitColor::Red: return "Red";
            case LitColor::Orange: return "Orange";
            case LitColor::Yellow: return "Yellow";
            case LitColor::Green: return "Green";
            case LitColor::Blue: return "Blue";
            case LitColor::Indigo: return "Indigo";
            case LitColor::Violet: return "Violet";
        }
        return "";
    }

    const char* litColorWord(LitColor color) {
        switch (color) {
            case LitColor::White: return "white";
            case LitColor::Red: return "red";
            case LitColor::Orange: return "orange";
            case LitColor::Yellow: return "yellow";
            case LitColor::Green: return "green";
            case LitColor::Blue: return "blue";
            case LitColor::Indigo: return "indigo";
            case LitColor::Violet: return "violet";
        }
        return "";
    }

    bool litColorFromWord(const char* word, LitColor& color) {
        if (!word) return false;
        for (LitColor c : kLitColors) {
            if (std::strcmp(word, litColorWord(c)) != 0) continue;
            color = c;
            return true;
        }
        return false;
    }

    Rgb litColorRgb(LitColor color) {
        switch (color) {
            case LitColor::White: return Rgb{0xFF, 0xFF, 0xFF};
            case LitColor::Red: return Rgb{0xED, 0x2C, 0x24};
            case LitColor::Orange: return Rgb{0xEF, 0x7F, 0x22};
            case LitColor::Yellow: return Rgb{0xFF, 0xD7, 0x14};
            case LitColor::Green: return Rgb{0x90, 0xC7, 0x3E};
            case LitColor::Blue: return Rgb{0x29, 0xB2, 0xEF};
            case LitColor::Indigo: return Rgb{0x7B, 0x68, 0xEE};
            case LitColor::Violet: return Rgb{0xD5, 0x2B, 0xED};
        }
        return Rgb{0, 0, 0};
    }

    ColorPick pickOf(LitColor color) {
        return static_cast<ColorPick>(static_cast<int>(ColorPick::White) + static_cast<int>(color));
    }

    bool pickedColor(ColorPick pick, LitColor& color) {
        const int index = static_cast<int>(pick) - static_cast<int>(ColorPick::White);
        if (index < 0 || index >= kLitColorCount) return false;
        color = kLitColors[index];
        return true;
    }

    const char* colorPickName(ColorPick pick) {
        LitColor color;
        if (pickedColor(pick, color)) return litColorName(color);
        switch (pick) {
            case ColorPick::MatchGlobal: return "Match global";
            case ColorPick::MatchChannel: return "Match channel";
            case ColorPick::Rainbow: return "Rainbow";
            case ColorPick::Reverse: return "Reverse";
            default: return "";
        }
    }

    const char* colorPickWord(ColorPick pick) {
        LitColor color;
        if (pickedColor(pick, color)) return litColorWord(color);
        switch (pick) {
            case ColorPick::MatchGlobal: return "matchGlobal";
            case ColorPick::MatchChannel: return "matchChannel";
            case ColorPick::Rainbow: return "rainbow";
            case ColorPick::Reverse: return "reverse";
            default: return "";
        }
    }

    bool PickRules::offers(ColorPick pick) const {
        LitColor color;
        if (pickedColor(pick, color)) return true;
        for (ColorPick rule : *this)
            if (rule == pick) return true;
        return false;
    }

    bool colorPickFromWord(const char* word, const PickRules& rules, ColorPick& pick) {
        if (!word) return false;
        LitColor color;
        if (litColorFromWord(word, color)) {
            pick = pickOf(color);
            return true;
        }
        for (ColorPick rule : rules) {
            if (std::strcmp(word, colorPickWord(rule)) != 0) continue;
            pick = rule;
            return true;
        }
        return false;
    }

    DisplayColors::DisplayColors(int count) : count(count) {
        for (ColorPick& c : colors) c = ColorPick::MatchGlobal;
        for (ColorPick& c : cvColors) c = ColorPick::MatchGlobal;
    }

    namespace {
        // The color "Channels ▸", `channels`, gives channel `c` on Match global: the display color, `display`, for
        // Match global, the c-th color for Rainbow, or its own
        LitColor globalChannelColor(const GlobalColors& global, int c) {
            LitColor color;
            if (pickedColor(global.channels, color)) return color;
            if (global.channels == ColorPick::Rainbow) return kLitColors[c % kLitColorCount];
            return global.display;
        }
    }

    LitColor DisplayColors::channelColor(int c) const {
        LitColor color;
        return pickedColor(colors[c], color) ? color : globalChannelColor(global, c);
    }

    LitColor DisplayColors::cvColor(int c) const {
        LitColor color;
        if (pickedColor(cvColors[c], color)) return color;
        if (cvColors[c] == ColorPick::MatchChannel) return channelColor(c);
        // Match global: "CV ▸"'s color for channel c. Reverse takes the color the mirrored channel lights in, its own
        // pick included, as channel 1's CV matching channel 8 reads
        if (pickedColor(global.cv, color)) return color;
        if (global.cv == ColorPick::Reverse) return channelColor(count - 1 - c);
        return channelColor(c);
    }
}} // namespace hi::ui
