#pragma once
// Vibrato: each channel's vibrato, added to its output after the quantizer (Vibrato in docs/design.md), with no Rack
// dependency, so core_tests checks it. It holds each channel's onset delay, swell and Drift over an Oscillator, which
// keeps the phase and reads its wave, and the engine restarts it at each of the channel's note changes (QuantaEngine).
// Inline, since the engine runs it for every channel on every sample while vibrato is on.
#include <algorithm>
#include <cmath>
#include <limits>
#include "ChannelKnobs.hpp"
#include "Oscillator.hpp"
#include "QuantaSettings.hpp"
#include "TuningTable.hpp"
#include "Uniform.hpp"

namespace hi { namespace dsp {

// The RATE knob's taper (Vibrato in docs/design.md): its value is its turn, 0 to 1. At 0 the vibrato is off, and above
// it the rate rises on a log taper, as a TIME knob's time does, from kMinRateHz just above 0 to kMaxRateHz at 1, a
// decade each quarter turn, so 1 Hz sits at a quarter turn, 5 Hz near 42% and 20 Hz near 58%, and the MOD inputs,
// which add to a knob's turn, move it by equal ratios. The knob's readout and typing read it through these.
constexpr float kMinRateHz = 0.1f;
constexpr float kMaxRateHz = 1000.f;
constexpr float kRateDecades = 4.f;                 // log10(kMaxRateHz / kMinRateHz)
inline float rateKnobHz(float turn) {
    if (turn <= 0.f) return 0.f;
    return kMinRateHz * std::pow(10.f, kRateDecades * std::min(turn, 1.f));
}
// The turn that plays `hz`, held to the knob's range: 0 for a rate at or below 0, which is off, and the smallest
// positive turn, which plays kMinRateHz, for a rate above 0 up to kMinRateHz, so only 0 turns the vibrato off.
inline float rateHzTurn(float hz) {
    if (hz <= 0.f) return 0.f;
    const float turn = std::log10(std::min(hz, kMaxRateHz) / kMinRateHz) / kRateDecades;
    return std::max(turn, std::numeric_limits<float>::min());
}

// The DEPTH knob's taper (Vibrato in docs/design.md): its value is its turn, 0 to 1, which plays kMaxDepthCents times
// its square in cents, so the usual vibrato depths sit in its first half, or with its channel's Depth in steps
// kMaxDepthSteps times it in the tuning's steps, the nearest kDepthStepDivisions-th of a step. The knob's readout and
// typing read it through these, and the MOD inputs add to its turn, so they move it the same way in both.
constexpr float kMaxDepthCents = 300.f;
constexpr float kMaxDepthSteps = 3.f;
constexpr float kDepthStepDivisions = 8.f;          // eighth steps, so a subtle depth plays in steps too
// DEPTH's default with Depth in steps on, what its 20 cents in cents convert to in 12-EDO, which its knob's reset gives;
// in cents its default is ChannelKnob::defaultValue's turn, 20 cents
constexpr float kDefaultDepthSteps = 0.25f;
inline float depthKnobCents(float turn) { return kMaxDepthCents * turn * turn; }
inline float depthKnobSteps(float turn) {
    return std::round(turn * (kMaxDepthSteps * kDepthStepDivisions)) * (1.f / kDepthStepDivisions);
}
// The turn that plays `cents` or `steps`, each held to the knob's range.
inline float depthCentsTurn(float cents) {
    return std::sqrt(std::min(std::max(cents, 0.f), kMaxDepthCents) / kMaxDepthCents);
}
inline float depthStepsTurn(float steps) { return std::min(std::max(steps, 0.f), kMaxDepthSteps) / kMaxDepthSteps; }
// DEPTH's turn as Depth in steps is switched on (`toSteps`) or off: its depth converted by `stepCents`, the tuning's
// average step, to the other range's nearest value it plays, stopping at that range's end.
inline float depthTurnSwitched(float turn, bool toSteps, double stepCents) {
    if (toSteps) return depthStepsTurn(depthKnobSteps(depthStepsTurn((float)(depthKnobCents(turn) / stepCents))));
    return depthCentsTurn((float)(depthKnobSteps(turn) * stepCents));
}

// A depth in cents on each side of the note: up, for the wobble above it, and down, below it.
struct DepthCents {
    float up = 0.f;
    float down = 0.f;
};
// A depth of `steps` from note k of table t, 0 to kMaxDepthSteps (Vibrato in docs/design.md): each whole step is the
// way to the next note of the tuning, or with `inScale` to the scale's next note, from a note outside it as from one
// in it, and a fraction of a step goes that share of the way on to the note after, up and down each on its own side.
DepthCents stepDepthCents(TableNote k, float steps, const TuningTable& t, bool inScale);
// A depth of `steps` of the tuning's average step (averageStepCents), both ways, for a channel playing no note, at 0%
// strength.
inline DepthCents averageStepDepthCents(float steps, const TuningTable& t) {
    const float cents = (float)((double)steps * averageStepCents(t));
    DepthCents d;
    d.up = cents;
    d.down = cents;
    return d;
}

// One channel's vibrato knobs this sample (ChannelKnob), which the engine runs only while the Rate is above 0.
struct VibratoKnobs {
    float rateHz = rateKnobHz(ChannelKnob::defaultValue(ChannelKnob::Rate)); // in Hz
    // The farthest it moves the pitch from the note, at any offset, in cents: above the note and below it, which steps
    // in an unequal tuning or a scale can make differ
    float depthUpCents = depthKnobCents(ChannelKnob::defaultValue(ChannelKnob::Depth));
    float depthDownCents = depthKnobCents(ChannelKnob::defaultValue(ChannelKnob::Depth));
    float offset = ChannelKnob::defaultValue(ChannelKnob::Offset);        // where the wobble sits, -1 to 1: from
                                                                          // around the note at 0 to above it at +1
    float delaySec = ChannelKnob::defaultValue(ChannelKnob::Delay);       // its onset after each note change, in seconds
    float swellSec = ChannelKnob::defaultValue(ChannelKnob::Swell);       // its time to grow to its full depth once
                                                                          // the delay has passed, in seconds
    Wave wave = Wave::Sine;                                               // its wave
    float width = ChannelKnob::defaultValue(ChannelKnob::Width);          // its climb's share of each cycle (WidthBend)
    float drift = ChannelKnob::defaultValue(ChannelKnob::Drift);          // the most each cycle's length varies at
                                                                          // random either way, as a share of it
};

struct Vibrato {
    // `uniform` is the module's random generator, which Drift draws each cycle's length from.
    explicit Vibrato(Uniform uniform) : uniform(uniform) {}

    Oscillator osc;                         // each channel's cycle
    WidthBend bend[kChannelCount];          // each channel's Width
    double sinceRestart[kChannelCount] = {}; // seconds since the channel's last restart, while its delay counts
    bool started[kChannelCount] = {};       // whether the channel's delay has passed since its last restart
    double swell[kChannelCount] = {};       // the share of its full depth the channel's wobble has grown to, 0 to 1
    double speed[kChannelCount] = {};       // the speed of the channel's cycle, as Drift drew it: 1 at the rate

    // Starts channel c's delay again, and its cycle once the delay passes, so the note starts on pitch: process() sets
    // its phase then (startPhase).
    void restart(int c) {
        sinceRestart[c] = 0.0;
        started[c] = false;
    }
    void restartAll() { for (int c = 0; c < kChannelCount; ++c) restart(c); }

    // Channel c's vibrato for this sample, in volts, then one sample of sampleTime seconds on: 0 until its delay has
    // passed since its last restart, then its wave placed by its offset (placed), times its depth on that side of the
    // note, times its swell's share. Its cycle starts where the wobble meets the note (startPhase) and its swell from
    // nothing, growing evenly over the Swell's time; a Swell changed meanwhile sets how fast it grows from where it
    // is. Each cycle's length is the rate's, varied by Drift's draw at its start, which changes only the speed, so the
    // pitch stays continuous. Once started it runs until its next restart, so a longer delay set while it plays applies
    // from the next note.
    float process(int c, const VibratoKnobs& s, float sampleTime) {
        if (!started[c]) {
            if (sinceRestart[c] < (double)s.delaySec) {
                sinceRestart[c] += (double)sampleTime;
                return 0.f;
            }
            started[c] = true;
            bend[c].set(s.width);
            osc.phase[c] = startPhase(s.wave, s.offset, bend[c]);
            swell[c] = s.swellSec > 0.f ? 0.0 : 1.0;
            speed[c] = cycleSpeed(s.drift);
        }
        bend[c].set(s.width);
        float v = placed(osc.wave(c, s.wave, bend[c]), s.offset);
        if (swell[c] < 1.0) {
            v *= (float)swell[c];
            swell[c] = s.swellSec > 0.f ? std::min(swell[c] + (double)sampleTime / (double)s.swellSec, 1.0) : 1.0;
        }
        if (osc.advance(c, s.rateHz, speed[c], sampleTime)) speed[c] = cycleSpeed(s.drift);
        // The depth on the wobble's side of the note, times the scale to volts in one product, as the output goldens'
        // vibrato scenarios record under the plugin's flags (tests/golden/)
        const float depth = v > 0.f ? s.depthUpCents : s.depthDownCents;
        return v * depth * (1.f / 1200.f);
    }

    // A wave's value, -1 to 1, placed by an offset, in depths from the note: its middle moved by half the offset and
    // its size shrunk by as much, so the depth stays the farthest it goes from the note. At 0 it's the wave itself, ±1;
    // at +1 it runs from the note, 0, to 1 above, and at -1 from 1 below to the note. At 0 it gives the wave's own bits.
    static float placed(float wave, float offset) { return wave * (1.f - 0.5f * std::fabs(offset)) + 0.5f * offset; }

    // Where a cycle of `wave` starts, from 0 to 1: where the wobble meets the note on its climb, the wave's value that
    // placed() puts on the note, -offset / (2 - |offset|), so it starts on the note's own pitch at any offset. The
    // square, which passes the note only at an offset of ±1, starts on its pitch nearer the note: its low part for an
    // offset above 0, and its high part otherwise. A climb of no length, at a width of 0, is the ramp's jump, so the
    // cycle starts at its top.
    static double startPhase(Wave wave, float offset, const WidthBend& bend) {
        const double o = (double)std::min(std::max(offset, -1.f), 1.f);
        const double atNote = -o / (2.0 - std::fabs(o));                         // the wave's value on the note
        switch (wave) {
            case Wave::Triangle: return bend.climbPhase(atNote * 0.25);
            case Wave::Square: return offset > 0.f && bend.width < 1.f ? (double)bend.width : 0.0;
            default: return bend.climbPhase(std::asin(atNote) * (1.0 / 6.283185307179586));
        }
    }

private:
    Uniform uniform;                        // the module's random generator, for Drift

    // A cycle's speed: 1 / (1 + drift × r), for r drawn evenly from -1 to 1, so its length is up to `drift` of the
    // rate's either way; with no drift, exactly 1, drawing nothing.
    double cycleSpeed(float drift) const {
        if (drift <= 0.f) return 1.0;
        return 1.0 / (1.0 + (double)drift * (2.0 * (double)uniform() - 1.0));
    }
};

}} // namespace hi::dsp
