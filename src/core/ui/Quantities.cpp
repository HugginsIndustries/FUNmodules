#include "Quantities.hpp"
#include <cmath>
#include <utility>
namespace hi { namespace ui {
    static bool showsMs(float sec) { return sec < 1.f; }
    float shownTime(float sec) { return showsMs(sec) ? sec * 1000.f : sec; }
    float typedTime(float shown, float sec) { return showsMs(sec) ? shown / 1000.f : shown; }
    std::string timeUnit(float sec) { return showsMs(sec) ? " ms" : " s"; }
    std::string slewTimeUnit(float sec, bool constantTime) { return timeUnit(sec) + (constantTime ? "" : "/oct"); }
    int notesPerPeriodOf(const hi::dsp::TuningModel* tuning) { return tuning ? tuning->latest().size() : 12; }

    float SlewTimeQuantity::getDisplayValue() { return shownTime(hi::dsp::glide::knobToSec(getValue())); }
    void SlewTimeQuantity::setDisplayValue(float shown) {
        setValue(hi::dsp::glide::secToKnob(typedTime(shown, hi::dsp::glide::knobToSec(getValue()))));
    }
    std::string SlewTimeQuantity::getUnit() {
        return slewTimeUnit(hi::dsp::glide::knobToSec(getValue()), constantTime && *constantTime);
    }

    float LandingQuantity::getValue() { return std::isnan(reached) ? ParamQuantity::getValue() : reached; }
    void LandingQuantity::setValue(float value) {
        if (std::isnan(reached)) {
            ParamQuantity::setValue(value);
            return;
        }
        reached = rack::math::clampSafe(value, getMinValue(), getMaxValue());
        ParamQuantity::setValue(landing(reached));
    }

    float StepOffsetQuantity::landing(float value) {
        return (float)hi::dsp::offsetSteps(value, notesPerPeriod()) / (float)notesPerPeriod();
    }
    float StepOffsetQuantity::getDisplayValue() { return (float)hi::dsp::offsetSteps(getValue(), notesPerPeriod()); }
    void StepOffsetQuantity::setDisplayValue(float shown) { setValue(shown / (float)notesPerPeriod()); }
    std::string StepOffsetQuantity::getUnit() { return " st"; }

    float DepthQuantity::landing(float value) {
        return steps() ? hi::dsp::depthStepsTurn(hi::dsp::depthKnobSteps(value)) : value;
    }
    float DepthQuantity::getDefaultValue() {
        return steps() ? hi::dsp::depthStepsTurn(hi::dsp::kDefaultDepthSteps) : ParamQuantity::getDefaultValue();
    }
    float DepthQuantity::getDisplayValue() {
        return steps() ? hi::dsp::depthKnobSteps(getValue()) : hi::dsp::depthKnobCents(getValue());
    }
    void DepthQuantity::setDisplayValue(float shown) {
        setValue(steps() ? hi::dsp::depthStepsTurn(shown) : hi::dsp::depthCentsTurn(shown));
    }
    std::string DepthQuantity::getUnit() { return steps() ? " st" : "¢"; }

    float TimeQuantity::getDisplayValue() { return shownTime(getValue()); }
    void TimeQuantity::setDisplayValue(float shown) { setValue(typedTime(shown, getValue())); }
    std::string TimeQuantity::getUnit() { return timeUnit(getValue()); }

    std::string OffAtZeroQuantity::getDisplayValueString() {
        return getValue() == 0.f ? "Off" : ParamQuantity::getDisplayValueString();
    }
    std::string OffAtZeroQuantity::getUnit() { return getValue() == 0.f ? "" : ParamQuantity::getUnit(); }

    float RateQuantity::getDisplayValue() { return hi::dsp::rateKnobHz(getValue()); }
    void RateQuantity::setDisplayValue(float shown) { setValue(hi::dsp::rateHzTurn(shown)); }

    bool PeriodShiftQuantity::byOctave() const { return !tuning || hi::dsp::periodIsOctave(tuning->latest().periodCents); }
    const char* PeriodShiftQuantity::nameWords() const { return byOctave() ? "octave shift" : "period shift"; }
    std::string PeriodShiftQuantity::getUnit() {
        if (byOctave()) return " oct";
        return std::fabs(getValue()) == 1.f ? " period" : " periods";
    }

    LogTimeMenuQuantity::LogTimeMenuQuantity(float* s, float mn, float mx, float df, std::string lab)
        : sec(s), minSec(mn), maxSec(mx), defaultSec(df), label(std::move(lab)) {}
    float LogTimeMenuQuantity::positionOf(float s) const { return std::log(s / minSec) / std::log(maxSec / minSec); }
    float LogTimeMenuQuantity::timeAt(float position) const { return minSec * std::pow(maxSec / minSec, position); }
    void LogTimeMenuQuantity::setValue(float position) {
        *sec = rack::math::clamp(timeAt(rack::math::clamp(position, 0.f, 1.f)), minSec, maxSec);
    }
    float LogTimeMenuQuantity::getValue() { return positionOf(*sec); }
    float LogTimeMenuQuantity::getDefaultValue() { return positionOf(defaultSec); }
    float LogTimeMenuQuantity::getDisplayValue() { return shownTime(*sec); }
    void LogTimeMenuQuantity::setDisplayValue(float shown) { setValue(positionOf(typedTime(shown, *sec))); }
    std::string LogTimeMenuQuantity::getUnit() { return timeUnit(*sec); }
    void LogTimeMenuQuantity::reset() { *sec = defaultSec; }
}} // namespace hi::ui
