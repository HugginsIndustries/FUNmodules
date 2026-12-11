#include "Quantities.hpp"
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
}} // namespace hi::ui
