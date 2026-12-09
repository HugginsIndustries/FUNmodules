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
#include "../KnobMaps.hpp" // the attenuverter gain and the Range offset's volts
#include "../Slew.hpp" // glide::knobToSec and secToKnob
#include "../TuningModel.hpp" // the playing table, whose steps the offset knobs count
#include <string>
namespace hi { namespace ui {
    // A knob's time as it shows it: in milliseconds below 1 s and in seconds from 1 s. A number typed into the knob is
    // read in the unit shown for `sec`, the knob's time when it's typed.
    float shownTime(float sec);
    float typedTime(float shown, float sec);
    std::string timeUnit(float sec);

    // Slew-time quantity: the knob's hi::dsp::glide::knobToSec time, 0 at the knob's minimum and exponential from
    // hi::consts::MIN_SEC to MAX_SEC above it, shown and typed as shownTime says, per octave, since it's the time an
    // octave's move takes (glide::Slew), or with its channel's Constant time on its plain time, the time every move
    // takes (Slew options in docs/design.md).
    struct SlewTimeQuantity : rack::engine::ParamQuantity {
        const bool* constantTime = nullptr; // its channel's ChannelSettings::constantTime, which the module sets; read
                                            // on the UI thread
        float getDisplayValue() override;
        void setDisplayValue(float shown) override;
        std::string getUnit() override;
    };

    // An offset knob: its value in volts plays and reads as the whole steps of the playing tuning nearest it, counted
    // in the table's steps per octave as the engine counts them (hi::dsp::offsetSteps), so the field shows what plays
    // in every tuning (Offsets in steps in docs/design.md). A typed number is read in steps.
    struct StepOffsetQuantity : rack::engine::ParamQuantity {
        const hi::dsp::TuningModel* tuning = nullptr; // the module's tuning; read on the UI thread
        // The playing tuning's steps per octave, 12 without a module
        float stepsPerOctave() const { return tuning ? hi::dsp::stepsPerOctave(tuning->latest()) : 12.f; }
        float getDisplayValue() override;
        void setDisplayValue(float shown) override;
        std::string getUnit() override;
    };

    // The Global slew knob: in Slew add mode the added time, shown and typed as the channel slews' are, in its plain
    // unit, never per octave, since it adds to each channel's own time, every move's with its Constant time on and an
    // octave's with it off, and in Attenuverter mode the gain, -10 × to 10 ×, as a channel's Scale (attenuverter)
    // slider shows its gain. Its label is its mode's name, and each mode has its own default: no added time, or unity
    // gain (Knobs read like Rack's in docs/design.md).
    struct GlobalSlewDualQuantity : SlewTimeQuantity {
        const bool* attenuverterMode = nullptr; // the knob's DualBank::mode, true in Attenuverter mode
        bool attenuverter() const { return attenuverterMode && *attenuverterMode; }
        std::string getLabel() override;
        std::string getUnit() override;
        float getDisplayValue() override;
        void setDisplayValue(float shown) override;
        float getDefaultValue() override;
    };

    // The Global offset knob: in Global offset mode an offset in steps, as a channel's offset knob, and in Range offset
    // mode the range's offset in volts, limited to the ±5 V process() plays, which the knob shows past it, as the
    // offsets show the step they play. Its label is its mode's name (Knobs read like Rack's).
    struct GlobalOffsetDualQuantity : StepOffsetQuantity {
        const bool* rangeOffsetMode = nullptr;  // the knob's DualBank::mode, true in Range offset mode
        bool rangeOffset() const { return rangeOffsetMode && *rangeOffsetMode; }
        std::string getLabel() override;
        std::string getUnit() override;
        float getDisplayValue() override;
        void setDisplayValue(float shown) override;
    };
}} // namespace hi::ui
