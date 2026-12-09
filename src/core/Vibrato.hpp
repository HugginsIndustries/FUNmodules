#pragma once
// Vibrato: each channel's vibrato, added to its output after the quantizer (Vibrato in docs/design.md), with no Rack
// dependency, so core_tests checks it. It holds each channel's onset delay and the note it last followed over a
// Oscillator, which keeps the phase and reads its sine. Inline, since the engine runs it for every channel on every
// sample while vibrato is on.
#include "Oscillator.hpp"
#include "QuantaSettings.hpp"

namespace hi { namespace dsp {

struct Vibrato {
    Oscillator osc;                         // each channel's cycle
    double sinceRestart[kChannelCount] = {}; // seconds since the channel's last restart, while its delay counts
    bool started[kChannelCount] = {};       // whether the channel's delay has passed since its last restart
    float note[kChannelCount] = {};         // the note the channel last followed, in volts
    bool hasNote[kChannelCount] = {};       // whether note[] holds one since the last restart

    // Starts channel c's delay again, and its cycle at 0 once the delay passes, so the note starts on pitch.
    void restart(int c) {
        osc.reset(c);
        sinceRestart[c] = 0.0;
        started[c] = false;
        hasNote[c] = false;
    }
    void restartAll() { for (int c = 0; c < kChannelCount; ++c) restart(c); }

    // Channel c plays `playing`, in volts, this sample: a note other than the one it last followed restarts it.
    void follow(int c, float playing) {
        if (hasNote[c] && playing != note[c]) restart(c);
        note[c] = playing;
        hasNote[c] = true;
    }

    // Channel c's vibrato for this sample, in volts, then one sample of sampleTime seconds on: 0 until its delay has
    // passed since its last restart, then the sine of its cycle at the rate, times the depth each way. Once started
    // it runs until its next restart, so a longer delay set while it plays applies from the next note.
    float process(int c, const VibratoSettings& s, float sampleTime) {
        if (!started[c]) {
            if (sinceRestart[c] < (double)s.delaySec) {
                sinceRestart[c] += (double)sampleTime;
                return 0.f;
            }
            started[c] = true;
        }
        const float v = osc.sine(c);
        osc.advance(c, s.rateHz, sampleTime);
        return v * s.depthCents * (1.f / 1200.f);
    }
};

}} // namespace hi::dsp
