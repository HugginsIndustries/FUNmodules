#pragma once
/*
 * Quantities.hpp — Relocated ParamQuantity subclasses from PolyQuanta.cpp.
 * These UI helpers implement custom display/parse behavior for time, shape,
 * and voltage/semitone/cents presentation. The slew-time taper they show is
 * hi::dsp::glide::knobToSec in core (Slew.hpp). Added commentary documents intent.
 */
#include "../../plugin.hpp" // project plugin header (provides <rack.hpp> & using namespace rack)
#include "../Slew.hpp" // glide::knobToSec and secToKnob
#include "../TablePublisher.hpp" // the playing table, whose steps the Semitones display counts
#include "../CentsText.hpp" // the Cents display's two decimals
#include <cmath>
#include <cctype>
#include <string>
namespace hi { namespace ui {
    // Slew-time quantity: shows and parses the knob as hi::dsp::glide::knobToSec's seconds,
    // 0 at the knob's minimum and exponential from hi::consts::MIN_SEC to MAX_SEC above it. Text that
    // doesn't start with a number changes nothing.
    struct SlewTimeQuantity : rack::engine::ParamQuantity {
        float getDisplayValue() override { return hi::dsp::glide::knobToSec(getValue()); }
        void setDisplayValue(float disp) override { setValue(hi::dsp::glide::secToKnob(disp)); }
        std::string getDisplayValueString() override;
        void setDisplayValueString(std::string s) override;
    };

    // Shape quantity: interprets value in [-1,1] and produces human‑readable
    // labels for logarithmic / linear / exponential curves (verbatim logic).
    struct ShapeQuantity : rack::engine::ParamQuantity {
        std::string getDisplayValueString() override;
    };

    // Voltage / semitone / cent aware quantity. Uses module pointers to decide how to format and parse
    // values. Snap mode 1 = semitones, counted in the playing table's steps per octave, as process() snaps
    // them (hi::dsp::stepsPerOctave), so the display matches what plays in every tuning; mode 2 = cents
    // (1/1200 V), shown to two decimals, such as "5.00¢". Otherwise show volts. A typed number is read in the
    // mode's unit, text after it, such as a unit, isn't read, and text that doesn't start with a number changes
    // nothing.
    struct SemitoneVoltQuantity : rack::engine::ParamQuantity {
        const int* snapOffsetModePtr = nullptr; // 1=semitones, 2=cents
        const hi::dsp::TablePublisher* tables = nullptr; // the module's tables; read on the UI thread
        // The playing tuning's steps per octave, 12 without a module
        float stepsPerOctave() const { return tables ? hi::dsp::stepsPerOctave(tables->latest()) : 12.f; }
        std::string getDisplayValueString() override;
        void setDisplayValueString(std::string s) override;
    };
}} // namespace hi::ui
