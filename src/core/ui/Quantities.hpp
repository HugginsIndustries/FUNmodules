#pragma once
/*
 * Quantities.hpp — the knobs' ParamQuantity subclasses. Each gives Rack the knob's label, number and unit, and leaves
 * formatting the number, to Rack's 5 significant digits, and reading typed text to Rack's ParamQuantity, so the knobs
 * read as Rack's own do (Knobs read like Rack's and Knobs take plain numbers in docs/design.md). Rack formats
 * getDisplayValue to 5 significant digits and reads typed text with tinyexpr before calling setDisplayValue, as
 * https://github.com/VCVRack/Rack/blob/v2.6.6/src/Quantity.cpp shows. The slew-time taper they show is
 * hi::dsp::glide::knobToSec in core (Slew.hpp).
 */
#include "../../plugin.hpp" // project plugin header (provides <rack.hpp> & using namespace rack)
#include "../Slew.hpp" // glide::knobToSec and secToKnob
#include "../TablePublisher.hpp" // the playing table, whose steps the Semitones display counts
#include <string>
namespace hi { namespace ui {
    // A knob's time as it shows it: in milliseconds below 1 s and in seconds from 1 s. A number typed into the knob is
    // read in the unit shown for `sec`, the knob's time when it's typed.
    float shownTime(float sec);
    float typedTime(float shown, float sec);
    std::string timeUnit(float sec);

    // Slew-time quantity: the knob's hi::dsp::glide::knobToSec time, 0 at the knob's minimum and exponential from
    // hi::consts::MIN_SEC to MAX_SEC above it, shown and typed as shownTime says.
    struct SlewTimeQuantity : rack::engine::ParamQuantity {
        float getDisplayValue() override;
        void setDisplayValue(float shown) override;
        std::string getUnit() override;
    };

    // Offset quantity: volts, or with the knob's snap mode at 1 the steps it snaps to, counted in the playing table's
    // steps per octave as process() snaps them (hi::dsp::stepsPerOctave), so the display matches what plays in every
    // tuning, or at 2 the whole cents (1/1200 V) it snaps to. A typed number is read in that unit.
    struct SemitoneVoltQuantity : rack::engine::ParamQuantity {
        const int* snapOffsetModePtr = nullptr; // 1=semitones, 2=cents
        const hi::dsp::TablePublisher* tables = nullptr; // the module's tables; read on the UI thread
        int snapMode() const { return snapOffsetModePtr ? *snapOffsetModePtr : 0; }
        // The playing tuning's steps per octave, 12 without a module
        float stepsPerOctave() const { return tables ? hi::dsp::stepsPerOctave(tables->latest()) : 12.f; }
        float getDisplayValue() override;
        void setDisplayValue(float shown) override;
        std::string getUnit() override;
    };
}} // namespace hi::ui
