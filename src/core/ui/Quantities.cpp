#include "Quantities.hpp"
namespace hi { namespace ui {
    static bool showsMs(float sec) { return sec < 1.f; }
    float shownTime(float sec) { return showsMs(sec) ? sec * 1000.f : sec; }
    float typedTime(float shown, float sec) { return showsMs(sec) ? shown / 1000.f : shown; }
    std::string timeUnit(float sec) { return showsMs(sec) ? " ms" : " s"; }

    float SlewTimeQuantity::getDisplayValue() { return shownTime(hi::dsp::glide::knobToSec(getValue())); }
    void SlewTimeQuantity::setDisplayValue(float shown) {
        setValue(hi::dsp::glide::secToKnob(typedTime(shown, hi::dsp::glide::knobToSec(getValue()))));
    }
    std::string SlewTimeQuantity::getUnit() {
        return timeUnit(hi::dsp::glide::knobToSec(getValue())) + (constantTime && *constantTime ? "" : "/oct");
    }

    float StepOffsetQuantity::getDisplayValue() { return (float)hi::dsp::offsetSteps(getValue(), stepsPerOctave()); }
    void StepOffsetQuantity::setDisplayValue(float shown) { setValue(shown / stepsPerOctave()); }
    std::string StepOffsetQuantity::getUnit() { return " st"; }

    std::string GlobalSlewDualQuantity::getLabel() { return attenuverter() ? "Attenuverter" : "Slew add"; }
    std::string GlobalSlewDualQuantity::getUnit() {
        return attenuverter() ? " ×" : timeUnit(hi::dsp::glide::knobToSec(getValue()));
    }
    float GlobalSlewDualQuantity::getDisplayValue() {
        return attenuverter() ? hi::dsp::attenuverter::rawToGain(getValue()) : SlewTimeQuantity::getDisplayValue();
    }
    void GlobalSlewDualQuantity::setDisplayValue(float shown) {
        if (attenuverter()) setValue(hi::dsp::attenuverter::gainToRaw(shown));
        else SlewTimeQuantity::setDisplayValue(shown);
    }
    float GlobalSlewDualQuantity::getDefaultValue() { return attenuverter() ? hi::dsp::attenuverter::gainToRaw(1.f) : 0.f; }

    std::string GlobalOffsetDualQuantity::getLabel() { return rangeOffset() ? "Range offset" : "Global offset"; }
    std::string GlobalOffsetDualQuantity::getUnit() { return rangeOffset() ? " V" : StepOffsetQuantity::getUnit(); }
    float GlobalOffsetDualQuantity::getDisplayValue() {
        return rangeOffset() ? hi::dsp::rangeOffsetVolts(getValue()) : StepOffsetQuantity::getDisplayValue();
    }
    void GlobalOffsetDualQuantity::setDisplayValue(float shown) {
        if (rangeOffset()) setValue(hi::dsp::rangeOffsetVolts(shown));
        else StepOffsetQuantity::setDisplayValue(shown);
    }
}} // namespace hi::ui
