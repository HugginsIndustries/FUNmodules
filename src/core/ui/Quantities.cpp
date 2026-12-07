#include "Quantities.hpp"
#include <cmath>
namespace hi { namespace ui {
    static bool showsMs(float sec) { return sec < 1.f; }
    float shownTime(float sec) { return showsMs(sec) ? sec * 1000.f : sec; }
    float typedTime(float shown, float sec) { return showsMs(sec) ? shown / 1000.f : shown; }
    std::string timeUnit(float sec) { return showsMs(sec) ? " ms" : " s"; }

    float SlewTimeQuantity::getDisplayValue() { return shownTime(hi::dsp::glide::knobToSec(getValue())); }
    void SlewTimeQuantity::setDisplayValue(float shown) {
        setValue(hi::dsp::glide::secToKnob(typedTime(shown, hi::dsp::glide::knobToSec(getValue()))));
    }
    std::string SlewTimeQuantity::getUnit() { return timeUnit(hi::dsp::glide::knobToSec(getValue())); }

    float SemitoneVoltQuantity::getDisplayValue() {
        const float v = getValue();
        switch (snapMode()) {
            case 1: return std::round(v * stepsPerOctave());   // the step it snaps to
            case 2: return std::round(v * 1200.f);             // the whole cent it snaps to
            default: return v;
        }
    }
    void SemitoneVoltQuantity::setDisplayValue(float shown) {
        const int mode = snapMode();
        setValue(mode == 1 ? shown / stepsPerOctave() : mode == 2 ? shown / 1200.f : shown);
    }
    std::string SemitoneVoltQuantity::getUnit() {
        switch (snapMode()) {
            case 1: return " st";
            case 2: return " ¢";
            default: return " V";
        }
    }
}} // namespace hi::ui
