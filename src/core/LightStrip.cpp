#include "LightStrip.hpp"
#include <cmath>

namespace hi { namespace ui {
    StripLights stripLights(float zero, float setting, float moved, bool sameColors) {
        StripLights lit;
        if (sameColors) {
            lit.setting = StripArc(zero, moved);
            return lit;
        }
        lit.cv = StripArc(setting, moved);
        // CV moves the knob back toward its zero when where it moves it lies on the zero's side of the setting
        const bool towardZero = (moved - setting) * (zero - setting) > 0.f;
        if (!towardZero) lit.setting = StripArc(zero, setting);
        else if (std::fabs(moved - setting) < std::fabs(zero - setting)) lit.setting = StripArc(zero, moved);
        else lit.setting = StripArc(zero, zero);
        return lit;
    }
}} // namespace hi::ui
