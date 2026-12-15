#pragma once
/*
 * Quantities.hpp — the knobs' ParamQuantity subclasses, and a menu slider's quantity for a time. Each gives Rack the knob's label, number and unit, and leaves
 * formatting the number, to Rack's 5 significant digits, and reading typed text to Rack's ParamQuantity, so the knobs
 * read as Rack's own do (Knobs read like Rack's and Knobs take plain numbers in docs/design.md). Rack formats
 * getDisplayValue to 5 significant digits and reads typed text with tinyexpr before calling setDisplayValue, so text
 * it can't read changes nothing, as https://github.com/VCVRack/Rack/blob/v2.6.6/src/Quantity.cpp shows, and a knob's
 * menu's first line and its tooltip show getString, and its field getDisplayValueString, as
 * https://github.com/VCVRack/Rack/blob/v2.6.6/src/app/ParamWidget.cpp shows. The slew-time taper they show is
 * hi::dsp::glide::knobToSec in core (Slew.hpp).
 */
#include "../../plugin.hpp" // project plugin header (provides <rack.hpp> & using namespace rack)
#include "../Slew.hpp" // glide::knobToSec and secToKnob
#include "../TuningModel.hpp" // the playing table, whose steps the STEP knobs count
#include "../Vibrato.hpp" // the DEPTH knobs' taper
#include <cmath>
#include <string>
namespace hi { namespace ui {
    // A knob's time as it shows it: in milliseconds below 1 s and in seconds from 1 s. A number typed into the knob is
    // read in the unit shown for `sec`, the knob's time when it's typed.
    float shownTime(float sec);
    float typedTime(float shown, float sec);
    std::string timeUnit(float sec);
    // A slew time's unit as a TIME knob shows it: timeUnit's, per octave, since the knob sets an octave's move, unless
    // its direction's Constant time is on, when its time is every move's (Slew options in docs/design.md).
    std::string slewTimeUnit(float sec, bool constantTime);
    // The playing tuning's notes per period, which a STEP knob counts, or 12 without a tuning.
    int notesPerPeriodOf(const hi::dsp::TuningModel* tuning);

    // Slew-time quantity, a RISE TIME or FALL TIME knob: the knob's hi::dsp::glide::knobToSec time, 0 at the knob's
    // minimum and exponential from hi::consts::MIN_SEC to MAX_SEC above it, shown and typed as shownTime says, per
    // octave, since it's the time an octave's move takes (glide::Slew), or with its direction's Constant time on its
    // plain time, the time every move takes (Slew options in docs/design.md).
    struct SlewTimeQuantity : rack::engine::ParamQuantity {
        const bool* constantTime = nullptr; // its direction's ChannelSettings::constantTime, which the module sets;
                                            // read on the UI thread
        float getDisplayValue() override;
        void setDisplayValue(float shown) override;
        std::string getUnit() override;
    };

    // A knob's quantity whose drag and scroll land on the places it plays, rather than on Rack's whole values, the only
    // ones Rack's knob snaps to (Offsets in steps and Vibrato in docs/design.md): landing(v) is the place v plays. While
    // its knob moves it (KnobMove), getValue and setValue read and write where the move has reached, `reached`, so
    // Rack's knob adds its move to that, and the param lands on the place nearest it, so the knob sits where it reads.
    // At any other time they are ParamQuantity's own, so typing, a reset and a tuning change leave the knob where they
    // put it.
    struct LandingQuantity : rack::engine::ParamQuantity {
        float reached = NAN;
        virtual float landing(float value) { return value; }
        float getValue() override;
        void setValue(float value) override;
    };

    // A drag's or a scroll's place between a knob's landings (LandingQuantity), which the knob keeps, since Rack's knob
    // keeps its own in private (https://github.com/VCVRack/Rack/blob/v2.6.6/src/app/Knob.cpp): each of Rack's moves,
    // `rackMove`, runs on where the drag or scroll has reached, from the knob's value at its first move, or again once
    // something else has set the knob, so a slow drag still passes each place. Rack's knob records the drag's or
    // scroll's one undo step, from its value at the start to the place it landed on. stop() ends it, at a drag's start
    // and end and as the pointer leaves the knob, where Rack's knob records a scroll's step.
    struct KnobMove {
        float reached = NAN;   // where the drag or scroll has reached, NAN between them
        float landed = NAN;    // where its last move landed the knob
        template <typename F> void move(rack::engine::ParamQuantity* quantity, F rackMove) {
            LandingQuantity* q = dynamic_cast<LandingQuantity*>(quantity);
            if (!q) {
                rackMove();
                return;
            }
            const float now = q->getValue();
            if (std::isnan(reached) || now != landed) reached = now;
            q->reached = reached;
            rackMove();
            reached = q->reached;
            q->reached = NAN;
            landed = q->getValue();
        }
        void stop() { reached = NAN; }
    };

    // A STEP knob: its value in periods of the tuning plays and reads as the whole step of the playing tuning nearest
    // it, counted in the table's notes per period as the engine counts them (hi::dsp::offsetSteps), so the field shows
    // what plays in every tuning, and its drag and scroll land on those steps (Offsets in steps in docs/design.md). A
    // typed number is read in steps.
    struct StepOffsetQuantity : LandingQuantity {
        const hi::dsp::TuningModel* tuning = nullptr; // the module's tuning; read on the UI thread
        // The playing tuning's notes per period, 12 without a module
        int notesPerPeriod() const { return notesPerPeriodOf(tuning); }
        float landing(float value) override;
        float getDisplayValue() override;
        void setDisplayValue(float shown) override;
        std::string getUnit() override;
    };

    // A DEPTH knob: its turn as the vibrato plays it, in cents on its taper (hi::dsp::depthKnobCents), or with its
    // channel's Depth in steps in the tuning's steps, the nearest eighth (depthKnobSteps), in " st" as a STEP knob
    // reads, so the field shows what plays (Vibrato in docs/design.md). With Depth in steps its drag and scroll land on
    // the eighth steps, and in cents they move it smoothly. A typed number is read in the unit shown.
    struct DepthQuantity : LandingQuantity {
        const bool* inSteps = nullptr;      // its channel's ChannelSettings::depthInSteps, which the module sets; read
                                            // on the UI thread
        bool steps() const { return inSteps && *inSteps; }
        float landing(float value) override;
        // Its reset, a double-click's or its menu's Initialize, gives kDefaultDepthSteps while its channel's Depth in
        // steps is on, and its cents default otherwise. The module's Initialize turns Depth in steps off before Rack
        // resets its knobs, so it gives the cents default.
        float getDefaultValue() override;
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

    // A RATE knob: its turn as the vibrato plays it, "Off" at 0 and above it in Hz on its log taper
    // (hi::dsp::rateKnobHz), so the field shows what plays and a typed number is read in Hz, "0" turning it off
    // (Vibrato in docs/design.md).
    struct RateQuantity : OffAtZeroQuantity {
        float getDisplayValue() override;
        void setDisplayValue(float shown) override;
    };

    // A channel's OCTAVE knob: its shift in whole periods of the playing tuning, in " oct" in a tuning whose period is
    // an octave, and " period" or " periods" in others (Period shift in docs/design.md). The module names it after its channel with nameWords(), such as "CHANNEL 01 period shift"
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

    // A menu slider's quantity for a time in seconds, bound to a float, on a log taper from minSec to maxSec, so each
    // tenfold of time gets the same share of the slider, as a channel's Change gate Length does (Change gates in
    // docs/design.md). Rack's Slider draws and drags Quantity::getScaledValue, which isn't virtual, so its value is the
    // slider's position, 0 to 1, and it reads and writes the time itself, shown as shownTime says. A reset, as a
    // double-click gives, writes the default time exactly, which the position's round trip might not.
    struct LogTimeMenuQuantity : rack::Quantity {
        float* sec;                         // the time it sets, in seconds
        float minSec, maxSec, defaultSec;
        std::string label;
        LogTimeMenuQuantity(float* sec, float minSec, float maxSec, float defaultSec, std::string label);
        // The slider's position for a time, and the time at a position
        float positionOf(float s) const;
        float timeAt(float position) const;
        void setValue(float position) override;
        float getValue() override;
        float getDefaultValue() override;
        float getMinValue() override { return 0.f; }
        float getMaxValue() override { return 1.f; }
        float getDisplayValue() override;
        void setDisplayValue(float shown) override;
        std::string getLabel() override { return label; }
        std::string getUnit() override;
        void reset() override;
    };
}} // namespace hi::ui
