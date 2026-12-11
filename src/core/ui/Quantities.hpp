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
#include "../TuningModel.hpp" // the playing table, whose steps the offset knobs count
#include <string>
namespace hi { namespace ui {
    // A knob's time as it shows it: in milliseconds below 1 s and in seconds from 1 s. A number typed into the knob is
    // read in the unit shown for `sec`, the knob's time when it's typed.
    float shownTime(float sec);
    float typedTime(float shown, float sec);
    std::string timeUnit(float sec);
    // A slew time's unit as a channel's slew knob shows it: timeUnit's, per octave, since the knob sets an octave's
    // move, unless the channel's Constant time is on, when its time is every move's (Slew options in docs/design.md).
    std::string slewTimeUnit(float sec, bool constantTime);
    // The playing tuning's steps per octave, which an offset counts, or 12 without a tuning.
    float stepsPerOctaveOf(const hi::dsp::TuningModel* tuning);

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
        float stepsPerOctave() const { return stepsPerOctaveOf(tuning); }
        float getDisplayValue() override;
        void setDisplayValue(float shown) override;
        std::string getUnit() override;
    };

    // A plain time in seconds, such as a vibrato's Delay, shown and typed as shownTime says.
    struct TimeQuantity : rack::engine::ParamQuantity {
        float getDisplayValue() override;
        void setDisplayValue(float shown) override;
        std::string getUnit() override;
    };

    // A knob whose 0 is off, such as a vibrato's Rate, which reads "Off" there, with no unit, since that's what plays,
    // and its number and unit elsewhere. A typed "0" still reads as 0, and its field's "Off", which Rack can't read as
    // a number, changes nothing (Knobs take plain numbers and Knob fields keep their value in docs/design.md).
    struct OffAtZeroQuantity : rack::engine::ParamQuantity {
        std::string getDisplayValueString() override;
        std::string getUnit() override;
    };

    // A channel's OCTAVE knob: its shift in whole periods of the playing tuning, in " oct" in a tuning whose period is
    // an octave, and " period" or " periods" in others, as its channel's shift items do (Period shift in
    // docs/design.md). The module names it after its channel with nameWords(), such as "CHANNEL 01 period shift"
    // (Channel names), and its label, which its tooltip shows, is that name.
    struct PeriodShiftQuantity : rack::engine::ParamQuantity {
        const hi::dsp::TuningModel* tuning = nullptr; // the module's tuning; read on the UI thread
        // Whether the playing tuning's period is an octave, as it is without a module
        bool byOctave() const;
        // The words after the channel's name in the knob's name: "octave shift" while the period is an octave, and
        // "period shift" in other tunings
        const char* nameWords() const;
        std::string getUnit() override;
    };
}} // namespace hi::ui
