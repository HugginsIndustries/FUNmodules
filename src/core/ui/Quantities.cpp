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

    std::string GlobalSlewDualQuantity::getLabel() { return attenuverter() ? "Attenuverter" : "Slew add"; }
    std::string GlobalSlewDualQuantity::getUnit() { return attenuverter() ? " ×" : SlewTimeQuantity::getUnit(); }
    float GlobalSlewDualQuantity::getDisplayValue() {
        return attenuverter() ? hi::dsp::attenuverter::rawToGain(getValue()) : SlewTimeQuantity::getDisplayValue();
    }
    void GlobalSlewDualQuantity::setDisplayValue(float shown) {
        if (attenuverter()) setValue(hi::dsp::attenuverter::gainToRaw(shown));
        else SlewTimeQuantity::setDisplayValue(shown);
    }
    float GlobalSlewDualQuantity::getDefaultValue() { return attenuverter() ? hi::dsp::attenuverter::gainToRaw(1.f) : 0.f; }

    std::string GlobalOffsetDualQuantity::getLabel() { return rangeOffset() ? "Range offset" : "Global offset"; }
    std::string GlobalOffsetDualQuantity::getUnit() { return rangeOffset() ? " V" : SemitoneVoltQuantity::getUnit(); }
    float GlobalOffsetDualQuantity::getDisplayValue() {
        return rangeOffset() ? hi::dsp::rangeOffsetVolts(getValue()) : SemitoneVoltQuantity::getDisplayValue();
    }
    void GlobalOffsetDualQuantity::setDisplayValue(float shown) {
        if (rangeOffset()) setValue(hi::dsp::rangeOffsetVolts(shown));
        else SemitoneVoltQuantity::setDisplayValue(shown);
    }
}} // namespace hi::ui
