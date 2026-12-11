#pragma once
// QuantaEngine: a quantizer module's per-sample chain for up to 16 channels, its own count given at construction, with
// no Rack dependency, so any module can run it (Features shared through the core in docs/design.md) and core_tests
// builds it. The module reads its ports and knobs into Inputs, picking each channel's input with ChannelInputs, calls
// process() once per sample, and writes Outputs to its ports and lights. The
// trajectory, slew and output goldens in tests/golden/ pin what it plays through PolyQuanta, and docs/architecture.md's
// signal path section gives each channel's order.
#include "PolyQuantaCore.hpp"
#include "QuantaSettings.hpp"
#include "QuantLatch.hpp"
#include "Slew.hpp"
#include "Strum.hpp"
#include "TuningTable.hpp"
#include "Vibrato.hpp"

namespace hi { namespace dsp {

// The width fade: a change of channel count fades the output out, switches the count while it's silent, and fades it
// back in, so the change doesn't click.
namespace polytrans {
enum Phase {
    TRANS_STABLE = 0,       // no change in progress
    TRANS_FADE_OUT,         // fading out before switching the count
    TRANS_FADE_IN           // fading in after it
};

struct State {
    int curProcN = 0;       // the channels processed, and the output's channel count
    int pendingProcN = 0;   // the channels processed once the fade-out ends
    float polyRamp = 1.f;   // the fade's gain: 0 silent, 1 full
    Phase transPhase = TRANS_STABLE;
};
} // namespace polytrans

struct QuantaEngine {
    // What a module reads for one sample. A per-sample value a module adds, such as a CV input's, goes here and never
    // into the settings, so the menus and patches keep the base values. Every field has a default, so one a module
    // never sets holds its default, never garbage.
    struct Inputs {
        int autoWidth = kChannelCount;      // the channels the Channels menu's Auto plays, 1 or more, at most the
                                            // engine's count; by default every channel (routeChannelInputs)
        float in[kChannelCount] = {};       // each channel's input in volts, as the module picked it from its jacks
                                            // (routeChannelInputs)
        float offsetKnob[kChannelCount] = {};  // each channel's offset knob, in volts, which plays its steps (offsetSteps)
        float slewKnob[kChannelCount] = {};    // each channel's slew knob, 0 to 1 (glide::knobToSec)
        float riseShape = 0.f;              // the rise and fall shape knobs, -1 to 1 (glide::shapePower and glide::Curve)
        float fallShape = 0.f;
        float sampleTime = 1.f / 48000.f;   // seconds
        float sampleRate = 48000.f;         // Hz
    };

    // What one sample plays. The module sets POLY OUT's channel count to width, writes volts[0] to volts[width - 1],
    // then sets the count to widthAfter. A playing channel's own output jack carries lastOut(), which no width fade
    // touches, and the others 0 V.
    struct Outputs {
        float volts[kChannelCount] = {};    // each channel's voltage on POLY OUT, after the width fade's gain
        int width = 0;                      // the channels the chain ran, whose lights show their lastOut(), and the
                                            // output's channel count while their voltages are written
        int widthAfter = 0;                 // the output's channel count after the sample: a finished fade-out switches it
        int playing = 0;                    // the channels whose own jacks carry their lastOut(): the width, but during a
                                            // fade-out to fewer channels the new count, so a channel leaving stops at once
                                            // while one joining waits for the switch (Eight channels in docs/design.md)
    };

    // uniform is the module's random generator, which Random strum draws its delays from (strum::assign), such as
    // Rack's rack::random::uniform. channelCount is the module's count of channels, 1 to kChannelCount, which bounds
    // the width, such as PolyQuanta's 8.
    QuantaEngine(strum::Uniform uniform, int channelCount)
        : uniform(uniform), channelCount(std::min(std::max(channelCount, 1), kChannelCount)) {}

    // Runs one sample of the chain on the settings and the tuning tables the module acquired for this call, which
    // stay as they are: the engine never writes them.
    void process(const QuantaSettings& settings, const QuantizerTables& tables, const Inputs& inputs, Outputs& outputs);

    // Rack's Initialize: clears each channel's last output and chain value, strum's delays and change detector, and
    // the latches, and restarts each channel's vibrato. The width and its fade, the slews and the knob times carry on.
    void initialize();

    // Channel c's output on its last pass, its vibrato included, before the width fade's gain, which the per-channel
    // readouts and lights show (Readouts show the output in docs/design.md).
    float lastOut(int c) const { return lastOuts[c]; }
    // The channels processed now: the last sample's Outputs::width, or the new count once a fade-out has ended.
    int processedChannels() const { return polyTrans.curProcN; }
    // The channels' quantizer latches.
    const QuantLatch& latch() const { return quantLatch; }

private:
    strum::Uniform uniform;                     // the module's random generator, for Random strum
    const int channelCount;                     // the module's count of channels, the most the width can be
    glide::Slew slews[kChannelCount];          // each channel's slew stage
    // Each slew knob's slew time, recomputed only when the knob moves
    glide::KnobTime slewKnobTime[kChannelCount];
    // The rise and fall shape knobs' Constant time curves, recomputed only when the knob moves
    glide::ShapeCurve riseShapeCurve;
    glide::ShapeCurve fallShapeCurve;
    QuantLatch quantLatch;                      // each channel's latch and the config-change detector they share
    float lastOuts[kChannelCount] = {0};        // each channel's last output
    // Each channel's value from its chain on its last pass, before its detune, its vibrato and the output limit, which
    // a strum start delay holds, so the detune is added once and the vibrato keeps running on top whether the channel
    // holds or not (Strum holds the note in docs/design.md)
    float chainOuts[kChannelCount] = {0};
    Vibrato vibrato;                            // each channel's vibrato
    // Whether each channel's vibrato was on on its last pass, so turning it on restarts it
    bool vibratoWasOn[kChannelCount] = {};
    // Set when a channel starts playing: its next pass starts its last output, strum change detector and slew from its
    // target instead of from stale values, and restarts its vibrato
    bool seedFromTarget[kChannelCount] = {false};

    // Strum's state, which patches don't save
    float strumDelayLeft[kChannelCount] = {0};      // the start delay each channel has left, s
    float strumPrevTarget[kChannelCount] = {0.f};   // each channel's target on its last pass, for strum's change detector
    bool  strumPrevInit[kChannelCount] = {false};   // whether strumPrevTarget holds a target yet
    static constexpr float STRUM_TARGET_TOL = 1e-4f; // a target moving more than this, in volts, is a change

    polytrans::State polyTrans;                 // the width and its fade

    // A width change switched the channel count: channels from..to-1 start from their targets on their next pass
    void seedChannelsFromTargets(int from, int to) {
        for (int c = std::max(from, 0); c < std::min(to, channelCount); ++c) seedFromTarget[c] = true;
    }
};

}} // namespace hi::dsp
