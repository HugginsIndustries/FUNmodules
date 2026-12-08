#pragma once
// QuantaEngine: a quantizer module's per-sample chain for up to 16 channels, with no Rack dependency, so any module
// can run it (Features shared through the core in docs/design.md) and core_tests builds it. The module reads its
// ports and knobs into Inputs, calls process() once per sample, and writes Outputs to its port and lights. The
// trajectory, slew and output goldens in tests/golden/ pin what it plays through PolyQuanta, and docs/architecture.md's
// signal path section gives each channel's order.
#include "PolyQuantaCore.hpp"
#include "QuantaSettings.hpp"
#include "QuantLatch.hpp"
#include "Slew.hpp"
#include "Strum.hpp"
#include "TuningTable.hpp"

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
    int curProcN = 0;       // the channels processed
    int curOutN = 0;        // the output's channel count
    int pendingProcN = 0;   // the channels processed once the fade-out ends
    int pendingOutN = 0;    // the output's channel count once the fade-out ends
    float polyRamp = 1.f;   // the fade's gain: 0 silent, 1 full
    Phase transPhase = TRANS_STABLE;
};
} // namespace polytrans

struct QuantaEngine {
    // What a module reads for one sample. A per-sample value a module adds, such as a CV input's, goes here and never
    // into the settings, so the menus and patches keep the base values. The Global slew and offset knobs come from
    // their banks in the settings (GlobalKnobSettings), which the module copies the knobs into before the call. A module
    // with several inputs passes their merged connection and channel count, and each channel's input after the merge.
    // Every field has a default, so one a module never sets holds its default, never garbage.
    struct Inputs {
        bool inputConnected = false;        // whether the input is patched; with its channel count, sets the width
        int inputChannels = 0;              // the input's channel count, 0 when unpatched
        float in[kChannelCount] = {};       // each channel's input in volts: a mono input on every channel, and 0 V
                                            // past a narrower input's channels
        float offsetKnob[kChannelCount] = {};  // each channel's offset knob, in volts
        float slewKnob[kChannelCount] = {};    // each channel's slew knob, 0 to 1 (glide::knobToSec)
        float riseShape = 0.f;              // the rise and fall shape knobs, -1 to 1 (glide::shapeRateMul)
        float fallShape = 0.f;
        float sampleTime = 1.f / 48000.f;   // seconds
        float sampleRate = 48000.f;         // Hz
    };

    // What one sample plays. The module sets the output's channel count to width, writes volts[0] to
    // volts[written - 1] and leaves its other channels as they are, then sets the count to widthAfter.
    struct Outputs {
        float volts[kChannelCount] = {};    // the output's voltages, after the width fade's gain and the sum to mono
        int written = 0;                    // the channels this sample wrote: 1 when summing to mono, otherwise processed
        int processed = 0;                  // the channels the chain ran, whose lights show their lastOut()
        int width = 0;                      // the output's channel count while this sample's voltages are written
        int widthAfter = 0;                 // the output's channel count after the sample: a finished fade-out switches it
    };

    // uniform is the module's random generator, which Random strum draws its delays from (strum::assign), such as
    // Rack's rack::random::uniform.
    explicit QuantaEngine(strum::Uniform uniform) : uniform(uniform) {}

    // Runs one sample of the chain on the settings and the tuning table the module acquired for this call, which
    // stay as they are: the engine never writes them.
    void process(const QuantaSettings& settings, const TuningTable& table, const Inputs& inputs, Outputs& outputs);

    // Rack's Initialize: clears each channel's last output, strum's delays and change detector, and the latches. The
    // width and its fade, the slews and the knob times carry on.
    void initialize();

    // Channel c's output on its last pass, before the width fade's gain and the sum, which the per-channel readouts and
    // lights show.
    float lastOut(int c) const { return lastOuts[c]; }
    // The channels processed now: the last sample's Outputs::processed, or the new count once a fade-out has ended.
    int processedChannels() const { return polyTrans.curProcN; }
    // The channels' quantizer latches.
    const QuantLatch& latch() const { return quantLatch; }

private:
    strum::Uniform uniform;                     // the module's random generator, for Random strum
    glide::Slew slews[kChannelCount];          // each channel's slew stage
    // Each slew knob's glide time and the Global slew add's, recomputed only when the knob moves
    glide::KnobTime slewKnobTime[kChannelCount];
    glide::KnobTime slewAddKnobTime;
    QuantLatch quantLatch;                      // each channel's latch and the config-change detector they share
    float lastOuts[kChannelCount] = {0};        // each channel's last output
    // Set after a width change: the channel's next pass starts its last output, strum change detector and slew from
    // its target instead of from stale values
    bool seedFromTarget[kChannelCount] = {false};

    // Strum's state, which patches don't save
    float strumDelayAssigned[kChannelCount] = {0};  // the delay each channel was given at its last target change, s
    float strumDelayLeft[kChannelCount] = {0};      // the start delay each channel has left, s
    float strumPrevTarget[kChannelCount] = {0.f};   // each channel's target on its last pass, for strum's change detector
    bool  strumPrevInit[kChannelCount] = {false};   // whether strumPrevTarget holds a target yet
    static constexpr float STRUM_TARGET_TOL = 1e-4f; // a target moving more than this, in volts, is a change

    polytrans::State polyTrans;                 // the width and its fade

    // A width change switched the channel count: channels from..to-1 start from their targets on their next pass
    void seedChannelsFromTargets(int from, int to) {
        for (int c = std::max(from, 0); c < std::min(to, kChannelCount); ++c) seedFromTarget[c] = true;
    }
};

}} // namespace hi::dsp
