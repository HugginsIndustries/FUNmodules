#include "Quantities.hpp"
#include <algorithm>
#include <cmath>
namespace hi { namespace ui {
    static bool showsMs(float sec) { return sec < 1.f; }
    float shownTime(float sec) { return showsMs(sec) ? sec * 1000.f : sec; }
    float typedTime(float shown, float sec) { return showsMs(sec) ? shown / 1000.f : shown; }
    std::string timeUnit(float sec) { return showsMs(sec) ? " ms" : " s"; }
    std::string slewTimeUnit(float sec, bool constantTime) { return timeUnit(sec) + (constantTime ? "" : "/oct"); }
    float stepsPerOctaveOf(const hi::dsp::TuningModel* tuning) { return tuning ? hi::dsp::stepsPerOctave(tuning->latest()) : 12.f; }

    float SlewTimeQuantity::getDisplayValue() { return shownTime(hi::dsp::glide::knobToSec(getValue())); }
    void SlewTimeQuantity::setDisplayValue(float shown) {
        setValue(hi::dsp::glide::secToKnob(typedTime(shown, hi::dsp::glide::knobToSec(getValue()))));
    }
    std::string SlewTimeQuantity::getUnit() {
        return slewTimeUnit(hi::dsp::glide::knobToSec(getValue()), constantTime && *constantTime);
    }

    float StepOffsetQuantity::getDisplayValue() { return (float)hi::dsp::offsetSteps(getValue(), stepsPerOctave()); }
    void StepOffsetQuantity::setDisplayValue(float shown) { setValue(shown / stepsPerOctave()); }
    std::string StepOffsetQuantity::getUnit() { return " st"; }

    float TimeQuantity::getDisplayValue() { return shownTime(getValue()); }
    void TimeQuantity::setDisplayValue(float shown) { setValue(typedTime(shown, getValue())); }
    std::string TimeQuantity::getUnit() { return timeUnit(getValue()); }

    std::string OffAtZeroQuantity::getDisplayValueString() {
        return getValue() == 0.f ? "Off" : ParamQuantity::getDisplayValueString();
    }
    std::string OffAtZeroQuantity::getUnit() { return getValue() == 0.f ? "" : ParamQuantity::getUnit(); }

    bool PeriodShiftQuantity::byOctave() const { return !tuning || hi::dsp::periodIsOctave(tuning->latest().periodCents); }
    std::string PeriodShiftQuantity::getLabel() {
        return rack::string::f("Ch %d %s shift", channel + 1, byOctave() ? "octave" : "period");
    }
    std::string PeriodShiftQuantity::getUnit() {
        if (byOctave()) return " oct";
        return std::fabs(getValue()) == 1.f ? " period" : " periods";
    }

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

    float SlewRangeQuantity::getDisplayValue() { return shownTime(hi::dsp::glide::knobToSec(getValue())); }
    std::string SlewRangeQuantity::getUnit() {
        return slewTimeUnit(hi::dsp::glide::knobToSec(getValue()), constantTime && *constantTime);
    }

    int OffsetRangeQuantity::wholeSteps() {
        const hi::dsp::StepRange r = hi::dsp::offsetStepRange(knob->min, knob->max, tuning->latest());
        return isMax ? r.hi : r.lo;
    }
    float OffsetRangeQuantity::getValue() {
        const int whole = wholeSteps();
        return (int)std::round(dragSteps) == whole ? dragSteps : (float)whole;
    }
    float OffsetRangeQuantity::getMinValue() { return (float)hi::dsp::offsetSteps(travel.min, stepsPerOctaveOf(tuning)); }
    float OffsetRangeQuantity::getMaxValue() { return (float)hi::dsp::offsetSteps(travel.max, stepsPerOctaveOf(tuning)); }
    float OffsetRangeQuantity::getDefaultValue() {
        const hi::dsp::StepRange r = hi::dsp::offsetStepRange(-hi::dsp::kOffsetRangePeriods, hi::dsp::kOffsetRangePeriods, tuning->latest());
        return (float)(isMax ? r.hi : r.lo);
    }
    // Holds the nearest whole step in periods, never past the other end's periods, so the range's periods stay in
    // order too.
    void OffsetRangeQuantity::place(float s) {
        const hi::dsp::TuningTable& t = tuning->latest();
        const hi::dsp::StepRange r = hi::dsp::offsetStepRange(knob->min, knob->max, t);
        dragSteps = hi::dsp::clamp(s, isMax ? (float)r.lo : getMinValue(), isMax ? getMaxValue() : (float)r.hi);
        const float periods = std::round(dragSteps) / (float)t.size();
        end() = isMax ? std::max(periods, knob->min) : std::min(periods, knob->max);
    }
    void OffsetRangeQuantity::setValue(float s) {
        const float at = getValue();
        place(at + (s - at) * std::min(1.f, 1000.f / getRange()));
    }
}} // namespace hi::ui
