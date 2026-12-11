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
#include "../Randomizer.hpp" // the knobs' Randomize ranges, which the range sliders set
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

    // A channel's OCTAVE knob: its shift in whole periods of the playing tuning, which reads "Ch 1 octave shift" with
    // " oct" in a tuning whose period is an octave, and "Ch 1 period shift" with " period" or " periods" in others, as
    // its channel's shift items do (Period shift in docs/design.md).
    struct PeriodShiftQuantity : rack::engine::ParamQuantity {
        const hi::dsp::TuningModel* tuning = nullptr; // the module's tuning; read on the UI thread
        int channel = 0;                              // counted from 0
        // Whether the playing tuning's period is an octave, as it is without a module
        bool byOctave() const;
        std::string getLabel() override;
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

    // A menu slider for one end of a knob's Randomize range (Randomize ranges in docs/design.md), "Min" or "Max", in
    // the knob's stored unit over the knob's whole travel. It stops at the other end's value, so a min never passes
    // its max, and its default is its end of the travel.
    struct RangeEndQuantity : rack::Quantity {
        hi::dsp::KnobRandomize* knob;
        bool isMax;                              // the range's max, or its min
        hi::dsp::KnobTravel travel;
        RangeEndQuantity(hi::dsp::KnobRandomize* knob, bool isMax, hi::dsp::KnobTravel travel)
            : knob(knob), isMax(isMax), travel(travel) {}
        float& end() { return isMax ? knob->max : knob->min; }
        // The values this end can take: from the travel's end to the other end's value.
        float lowest() { return isMax ? knob->min : travel.min; }
        float highest() { return isMax ? travel.max : knob->max; }
        void setValue(float v) override { end() = hi::dsp::clamp(v, lowest(), highest()); }
        float getValue() override { return end(); }
        float getMinValue() override { return travel.min; }
        float getMaxValue() override { return travel.max; }
        float getDefaultValue() override { return isMax ? travel.max : travel.min; }
        std::string getLabel() override { return isMax ? "Max" : "Min"; }
    };

    // A slew knob's range end, shown as the knob shows its time: in ms below 1 s and s from 1 s, per octave unless its
    // channel's Constant time is on, which it reads through the pointer it's given.
    struct SlewRangeQuantity : RangeEndQuantity {
        const bool* constantTime;
        SlewRangeQuantity(hi::dsp::KnobRandomize* knob, bool isMax, const bool* constantTime)
            : RangeEndQuantity(knob, isMax, hi::dsp::kSlewTravel), constantTime(constantTime) {}
        float getDisplayValue() override;
        std::string getUnit() override;
    };

    // An offset knob's range end in whole steps of the playing tuning, as the knob shows its value (StepOffsetQuantity),
    // kept in periods of the tuning, so a tuning change keeps its share of the period, as the knob keeps its own
    // (Randomize ranges in docs/design.md). A drag snaps it to whole steps, at most one step a pixel, since Rack's
    // Slider moves 0.001 of the range a pixel with no finer mode and a ±10 V range is 2,400 steps in 120-EDO, and it
    // keeps the drag's fraction between pixels, so a drag lands on every step. Its default is ±2 periods (Randomize
    // defaults), and its travel the whole steps the knob plays within its ±10 V.
    struct OffsetRangeQuantity : RangeEndQuantity {
        const hi::dsp::TuningModel* tuning;      // the module's, which a menu always has
        float dragSteps = 0.f;                   // the drag's place in steps, whose nearest whole step the end holds
        OffsetRangeQuantity(hi::dsp::KnobRandomize* knob, bool isMax, const hi::dsp::TuningModel* tuning)
            : RangeEndQuantity(knob, isMax, hi::dsp::kOffsetTravel), tuning(tuning) {}
        int wholeSteps();                        // the whole step the end plays
        // The drag's place while its nearest whole step is the end's, otherwise the end's whole step.
        float getValue() override;
        // A drag's move: Rack's Slider sets the value moved by 0.001 of the range a pixel, through Quantity's
        // moveScaledValue, which isn't virtual, so this slows the move to at most one step a pixel.
        void setValue(float steps) override;
        float getMinValue() override;
        float getMaxValue() override;
        float getDefaultValue() override;
        float getDisplayValue() override { return (float)wholeSteps(); }
        // Places the end at `shown` steps, as a reset does.
        void setDisplayValue(float shown) override { place(shown); }
        void reset() override { place(getDefaultValue()); }
        std::string getUnit() override { return " st"; }
        // Places the end on the whole step nearest `steps`, stopping at the other end's whole step and the travel's.
        void place(float steps);
    };
}} // namespace hi::ui
