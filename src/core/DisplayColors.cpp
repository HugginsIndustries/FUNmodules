#include "DisplayColors.hpp"
#include "ThemeLibrary.hpp"

namespace hi { namespace ui {
    DisplayColors::DisplayColors(int count, const ThemePick* themePick) : count(count), themePick(themePick) {
        for (ColorPick& c : colors) c = ColorPick::MatchGlobal;
        for (ColorPick& c : cvColors) c = ColorPick::MatchGlobal;
    }

    void DisplayColors::takePicks(const DisplayColors& from) {
        global = from.global;
        for (int c = 0; c < hi::dsp::kChannelCount; ++c) {
            colors[c] = from.colors[c];
            cvColors[c] = from.cvColors[c];
        }
    }

    LitColor displayColorOf(const DisplayColors* colors, int band) {
        return colors ? colors->displayColor(band) : defaultDisplayColor(band);
    }

    LitColor DisplayColors::displayColor(int band) const {
        LitColor color;
        return pickedColor(global.display, color) ? color : themeDisplayColor(themePickOf(themePick).id, band);
    }

    namespace {
        // The color "Channels ▸" of `colors` gives channel `c` on Match global: the display color for Match global,
        // the c-th color for Rainbow, or its own
        LitColor globalChannelColor(const DisplayColors& colors, int c, int band) {
            LitColor color;
            if (pickedColor(colors.global.channels, color)) return color;
            if (colors.global.channels == ColorPick::Rainbow) return kLitColors[c % kLitColorCount];
            return colors.displayColor(band);
        }
    }

    LitColor DisplayColors::channelColor(int c, int band) const {
        LitColor color;
        return pickedColor(colors[c], color) ? color : globalChannelColor(*this, c, band);
    }

    LitColor DisplayColors::cvColor(int c, int band) const {
        LitColor color;
        if (pickedColor(cvColors[c], color)) return color;
        if (cvColors[c] == ColorPick::MatchChannel) return channelColor(c, band);
        // Match global: "CV ▸"'s color for channel c. Reverse takes the color the mirrored channel lights in, its own
        // pick included, as channel 1's CV matching channel 8 reads
        if (pickedColor(global.cv, color)) return color;
        if (global.cv == ColorPick::Reverse) return channelColor(count - 1 - c, band);
        return channelColor(c, band);
    }
}} // namespace hi::ui
