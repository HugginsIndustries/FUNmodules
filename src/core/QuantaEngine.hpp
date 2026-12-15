#pragma once
// QuantaEngine: a quantizer module's per-sample chain for up to 16 channels, its own count given at construction, with
// no Rack dependency, so any module can run it (Features shared through the core in docs/design.md) and core_tests
// builds it. The module reads its ports and knobs into Inputs, picking each channel's input with ChannelInputs, calls
// process() once per sample, and writes Outputs to its ports, its lights and its gates (Gate). The
// trajectory, slew and output goldens in tests/golden/ pin what it plays through PolyQuanta, and docs/architecture.md's
// signal path section gives each channel's order.
#include "ChannelKnobs.hpp"
#include "PolyQuantaCore.hpp"
#include "QuantaSettings.hpp"
#include "QuantLatch.hpp"
#include "Slew.hpp"
#include "Strum.hpp"
#include "TuningTable.hpp"
#include "Uniform.hpp"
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
        // Each channel's 16 knobs, knob[c][k] in its block's reading order (ChannelKnob), each its setting, before CV
        // moves it, and a new module's by default
        float knob[kChannelCount][ChannelKnob::Count];
        // Each channel's CV in volts for each of its knobs, knobCv[c][k] for knob k of channel c, which the engine adds
        // to the knob's setting, 10 V its full travel, stopping at its ends (ChannelKnob::withCv), while knobCvPatched
        // is set
        float knobCv[kChannelCount][ChannelKnob::Count] = {};
        // Whether the module has CV for the knobs, with a CV input patched: the engine adds knobCv only while it's set,
        // so a module with none patched, or with no CV inputs, plays its knobs as they are, and needn't fill knobCv
        bool knobCvPatched = false;
        float sampleTime = 1.f / 48000.f;   // seconds
        float sampleRate = 48000.f;         // Hz

        Inputs() {
            for (int c = 0; c < kChannelCount; ++c)
                for (int k = 0; k < ChannelKnob::Count; ++k) knob[c][k] = ChannelKnob::defaultValue(k);
        }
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
        // Whether each channel's note changed on this sample, or it joined the count, which fires its gate (Change
        // gates in docs/design.md): written on every call for every channel up to the module's count, false past
        // the width. A module fires only the playing channels', as their own jacks carry only theirs.
        bool noteChanged[kChannelCount] = {};
    };

    // uniform is the module's random generator, which Random strum draws its delays from (strum::assign) and the
    // vibrato's Drift its cycles' lengths, such as Rack's rack::random::uniform. channelCount is the module's count of channels, 1 to kChannelCount, which bounds
    // the width, such as PolyQuanta's 8.
    QuantaEngine(Uniform uniform, int channelCount)
        : uniform(uniform), channelCount(std::min(std::max(channelCount, 1), kChannelCount)), vibrato(uniform) {
        for (int k = 0; k < ChannelKnob::Count; ++k) {
            knobMin[k] = ChannelKnob::minValue(k);
            knobMax[k] = ChannelKnob::maxValue(k);
            knobPerVolt[k] = ChannelKnob::perVolt(k);
            for (int c = 0; c < kChannelCount; ++c) playedKnobs[c][k] = ChannelKnob::defaultValue(k);
        }
    }

    // Runs one sample of the chain on the settings and the tuning tables the module acquired for this call, which
    // stay as they are: the engine never writes them.
    void process(const QuantaSettings& settings, const QuantizerTables& tables, const Inputs& inputs, Outputs& outputs);

    // Rack's Initialize: clears each channel's last output and chain value, strum's delays and change detector, the
    // latches and the note each channel last played, so no note change fires, and restarts each channel's vibrato. The
    // width and its fade, the slews and the knob times carry on.
    void initialize();

    // Channel c's output on its last pass, its vibrato included, before the width fade's gain, which the per-channel
    // readouts and lights show (Readouts show the output in docs/design.md).
    float lastOut(int c) const { return lastOuts[c]; }
    // The channels processed now: the last sample's Outputs::width, or the new count once a fade-out has ended.
    int processedChannels() const { return polyTrans.curProcN; }
    // The channels' quantizer latches.
    const QuantLatch& latch() const { return quantLatch; }
    // Whether the last call added CV to the knobs (Inputs::knobCvPatched), and while it did, knob k of channel c as it
    // played it, its CV added, stopping at its ends and snapped for a knob that snaps (ChannelKnob::withCv), for every
    // channel of the module's count, playing or not. A module's widgets may read them from the UI thread each frame
    // without synchronisation, as Rack's Light's value is read.
    bool modulated() const { return lastModulated; }
    float playedKnob(int c, int k) const { return ChannelKnob::snapped(k, playedKnobs[c][k]); }

private:
    Uniform uniform;                            // the module's random generator, for Random strum and the vibrato's Drift
    const int channelCount;                     // the module's count of channels, the most the width can be
    // Each knob's ends and its travel for a volt of CV (ChannelKnob), in arrays, so the knobs' sums and limits vectorize
    float knobMin[ChannelKnob::Count];
    float knobMax[ChannelKnob::Count];
    float knobPerVolt[ChannelKnob::Count];
    // Whether the last call added CV to the knobs, and each channel's knobs with it added, as that call played them,
    // before a knob that snaps is snapped (modulated() and playedKnob())
    bool lastModulated = false;
    float playedKnobs[kChannelCount][ChannelKnob::Count];
    glide::Slew slews[kChannelCount];          // each channel's slew stage
    // Each channel's rise and fall TIME knobs' times, and their CURVE knobs' powers and Constant time curves, each
    // recomputed when the value played moves, by its knob or its CV
    glide::KnobTime riseKnobTime[kChannelCount];
    glide::KnobTime fallKnobTime[kChannelCount];
    glide::KnobCurve riseCurve[kChannelCount];
    glide::KnobCurve fallCurve[kChannelCount];
    QuantLatch quantLatch;                      // each channel's latch and the config-change detector they share
    float lastOuts[kChannelCount] = {0};        // each channel's last output
    // Each channel's value from its chain on its last pass, before its detune, its vibrato and the output limit, which
    // a strum start delay holds, so the detune is added once and the vibrato keeps running on top whether the channel
    // holds or not (Strum holds the note in docs/design.md)
    float chainOuts[kChannelCount] = {0};
    Vibrato vibrato;                            // each channel's vibrato
    CachedKnob<rateKnobHz> rateHz[kChannelCount]; // each channel's RATE in Hz, recomputed when the value played moves
    // Whether each channel's vibrato Rate was above 0 on its last pass, so raising it from 0 restarts it
    bool vibratoWasOn[kChannelCount] = {};
    // Each channel's vibrato depth with Depth in steps, in cents up and down, and what it was worked out from, so it's
    // worked out again only when one of them changes (Vibrato in docs/design.md)
    struct StepDepth {
        bool valid = false;                     // false: work it out on the channel's next pass in steps
        float steps = 0.f;                      // the knob's steps
        bool inScale = false;                   // Steps stay in scale
        bool playing = false;                   // whether the channel played a note, or the tuning's average step
        float note = 0.f;                       // the note it played, in volts
        DepthCents cents;
    };
    StepDepth stepDepth[kChannelCount];
    const TuningTable* stepDepthTable = nullptr; // the table the depths were worked out on, as of the last call
    // The note change detector, which fires each channel's gate and restarts its vibrato (Change gates and
    // Vibrato in docs/design.md): the note the latch played on the channel's last pass that a start delay didn't hold,
    // with the reference pitch's move, and whether it holds one since the channel started playing
    float lastNote[kChannelCount] = {};
    bool hasNote[kChannelCount] = {};
    // Set when a channel starts playing: its next pass starts its last output, strum change detector, slew and note
    // change detector from its target instead of from stale values, and restarts its vibrato
    bool seedFromTarget[kChannelCount] = {false};
    // Set with seedFromTarget when the channel joins the count at a width change, rather than as the module starts:
    // its seeded pass is a note change (Change gates)
    bool joining[kChannelCount] = {false};

    // Strum's state, which patches don't save
    float strumDelayLeft[kChannelCount] = {0};      // the start delay each channel has left, s
    float strumPrevTarget[kChannelCount] = {0.f};   // each channel's target on its last pass, for strum's change detector
    bool  strumPrevInit[kChannelCount] = {false};   // whether strumPrevTarget holds a target yet
    static constexpr float STRUM_TARGET_TOL = 1e-4f; // a target moving more than this, in volts, is a change

    polytrans::State polyTrans;                 // the width and its fade

    // Channels from..to-1 start playing: they start from their targets on their next pass, and fire a note change there
    // when `join`, as at a width change, rather than as the module starts
    void seedChannelsFromTargets(int from, int to, bool join) {
        for (int c = std::max(from, 0); c < std::min(to, channelCount); ++c) {
            seedFromTarget[c] = true;
            joining[c] = join;
        }
    }
};

}} // namespace hi::dsp
