// A quantizer module's per-sample chain (QuantaEngine.hpp). Each sample's loop stays in the one function, process():
// under the plugin's -O3 -funsafe-math-optimizations, moving part of it into a helper of its own, or inlining the
// latch's calls into it, can change outputs by an ulp, which the goldens in tests/golden/ catch. The slew options'
// branches are hinted cold with __builtin_expect, which GCC and Clang, the plugin's compilers, both have, so their
// code sits outside the loop's hot path, where its layout slowed channels with both options off (docs/performance.md).
#include "QuantaEngine.hpp"
#include <algorithm>
#include <cmath>

namespace hi { namespace dsp {

using namespace polytrans;

// What the latch reads on each call (QuantLatch): the quantizer's settings, the tables the module acquired, and the
// sample rate, which times the Directional Snap direction tracker.
static inline LatchSettings latchSettings(const QuantizerSettings& quantizer, const QuantizerTables& tables,
                                          float sampleRate) {
    LatchSettings s;
    s.table = &tables.scale;
    s.everyNoteTable = &tables.everyNote;
    s.quantRoundMode = quantizer.roundMode; s.stickinessCents = quantizer.stickinessCents;
    s.sampleRate = sampleRate;
    return s;
}

void QuantaEngine::initialize() {
    for (int i = 0; i < kChannelCount; ++i) {
        lastOuts[i] = 0.f;
        chainOuts[i] = 0.f;
        strumDelayLeft[i] = 0.f;
        strumPrevTarget[i] = 0.f;
        strumPrevInit[i] = false;
        quantLatch.ch[i] = QuantChannel();                          // fresh latch and direction tracker
    }
    vibrato.restartAll();
}

void QuantaEngine::process(const QuantaSettings& settings, const QuantizerTables& tables, const Inputs& inputs, Outputs& outputs) {
    const TuningTable& table = tables.scale;
    const OutputSettings& out = settings.output;
    const StrumSettings& strum = settings.strum;
    const QuantizerSettings& quantizer = settings.quantizer;

    // ───────────────────────────────────────────────────────────────────────────────────────────────
    // The width: forced or Auto's, at most the module's count, with a fade at each change
    // ───────────────────────────────────────────────────────────────────────────────────────────────
    const int desiredProcN = clamp(out.forcedChannels > 0 ? out.forcedChannels : inputs.autoWidth, 1, channelCount);

    // The first call: as at a width change, the channels start from their targets, so a patch loads without gliding
    // up from 0 V
    if (polyTrans.curProcN <= 0) {
        seedChannelsFromTargets(0, desiredProcN);
        polyTrans.curProcN = desiredProcN;
        polyTrans.transPhase = TRANS_STABLE;
        polyTrans.polyRamp = 1.f;
    }

    // A change of width starts the fade-out, or without a fade time switches at once
    bool widthChange = desiredProcN != polyTrans.curProcN;
    if (widthChange && polyTrans.transPhase == TRANS_STABLE) {
        polyTrans.pendingProcN = desiredProcN;
        if (out.fadeSec > 0.f) {
            polyTrans.transPhase = TRANS_FADE_OUT;
        } else {
            // Only the channels it adds start from their targets: the playing ones carry on, since no fade hides a
            // jump
            seedChannelsFromTargets(polyTrans.curProcN, polyTrans.pendingProcN);
            polyTrans.curProcN = polyTrans.pendingProcN;
            polyTrans.transPhase = TRANS_STABLE;
            polyTrans.polyRamp = 1.f;
        }
    }

    // The output's channel count while this sample's voltages are written; during a fade-out, the old one. The channels
    // a fade-out drops have stopped playing, though POLY OUT fades them out.
    outputs.width = polyTrans.curProcN;
    outputs.playing = polyTrans.transPhase == TRANS_FADE_OUT ? std::min(polyTrans.curProcN, polyTrans.pendingProcN) : polyTrans.curProcN;

    // ───────────────────────────────────────────────────────────────────────────────────────────────
    // What every channel shares this sample
    // ───────────────────────────────────────────────────────────────────────────────────────────────
    // Rise and fall shape knobs: the slew law's power while the target is above the output and while it's below
    const float risePower = glide::shapePower(inputs.riseShape);
    const float fallPower = glide::shapePower(inputs.fallShape);

    // The offsets play whole steps of the tuning, each knob the steps it reads (Offsets in steps in docs/design.md)
    const float stepsPerOct = stepsPerOctave(table);

    // ───────────────────────────────────────────────────────────────────────────────────────────────
    // Pass 1: each channel's target, and whether it changed, for strum
    // ───────────────────────────────────────────────────────────────────────────────────────────────
    float targetArr[kChannelCount] = {0};
    bool targetChangedArr[kChannelCount] = {false};

    // Whether any start delay is counting down, so the countdown ticks once per sample
    bool strumTickNeeded = false;

    for (int c = 0; c < polyTrans.curProcN; ++c) {
        if (strum.enabled && strumDelayLeft[c] > 0.f) {
            strumTickNeeded = true;
        }

        // The channel's scale (Channel scale before the offsets), then its offset, which moves the input through the
        // tuning's notes
        const float in = inputs.in[c] * settings.channels[c].preScale;
        targetArr[c] = moveBySteps(in, offsetSteps(inputs.offsetKnob[c], stepsPerOct), table);
        float targetProcessed = targetArr[c];

        // A channel that starts playing isn't a target change: start the strum change detector here
        if (seedFromTarget[c]) {
            strumPrevTarget[c] = targetProcessed;
            strumPrevInit[c] = true;
        }

        // A target change for strum, skipping noise-level moves
        bool targetChanged = false;
        if (strumPrevInit[c]) {
            targetChanged = std::fabs(targetProcessed - strumPrevTarget[c]) > STRUM_TARGET_TOL;
        }
        strumPrevTarget[c] = targetProcessed;
        strumPrevInit[c] = true;
        targetChangedArr[c] = targetChanged;
    }

    // ───────────────────────────────────────────────────────────────────────────────────────────────
    // Strum: a delay for each channel whose target changed
    // ───────────────────────────────────────────────────────────────────────────────────────────────
    // Each call assigns delays to every channel and keeps channel ch's, so a Random strum draws one value per playing
    // channel for each channel that changed
    auto assignDelayFor = [&](int ch) {
        hi::dsp::strum::Mode mode = (strum.direction == 0 ? hi::dsp::strum::Mode::Up :
                                    (strum.direction == 1 ? hi::dsp::strum::Mode::Down :
                                     hi::dsp::strum::Mode::Random));
        float tmp[kChannelCount] = {0};
        hi::dsp::strum::assign(strum.spreadMs, polyTrans.curProcN, mode, tmp, uniform);
        strumDelayLeft[ch] = tmp[ch];
    };

    // Only on real target changes, so a held output that falls behind a moving input doesn't restart its own delay
    if (strum.enabled && strum.spreadMs > 0.f && polyTrans.curProcN > 1) {
        for (int c = 0; c < polyTrans.curProcN; ++c) {
            if (targetChangedArr[c])
                assignDelayFor(c);
        }
    }

    // ───────────────────────────────────────────────────────────────────────────────────────────────
    // Pass 2: slew and the quantizer, with strum's timing
    // ───────────────────────────────────────────────────────────────────────────────────────────────
    const LatchSettings latchCfg = latchSettings(quantizer, tables, inputs.sampleRate);
    quantLatch.beginCall(latchCfg);                                // resets every latch once when the table changed
    for (int c = 0; c < polyTrans.curProcN; ++c) {
        const ChannelSettings& ch = settings.channels[c];
        float target = targetArr[c];

        // The slew time, an octave's, from the channel's knob
        const float sec = slewKnobTime[c].get(inputs.slewKnob[c]);

        // A channel whose slew is turned off doesn't glide; neither does a time at or below MIN_SEC
        const float slewSec = ch.slew ? sec : 0.f;

        // The slew follows its target, or with Constant time on glides over the whole time along the shape knobs'
        // curves for upward and downward glides, which only it reads (Slew options in docs/design.md)
        auto slew = [&](float to) {
            if (__builtin_expect(!ch.constantTime, 1))
                return slews[c].process(to, slewSec, risePower, fallPower, inputs.sampleTime);
            return slews[c].processConstant(to, slewSec, riseShapeCurve.get(inputs.riseShape),
                                            fallShapeCurve.get(inputs.fallShape), inputs.sampleTime);
        };

        // Slew → Quantize slews before the quantizer, except while a start delay holds the channel
        float yRaw = target;
        bool inStartDelay = (strum.enabled && strumDelayLeft[c] > 0.f);
        if (quantizer.position == QuantizerSettings::Post) {
            if (seedFromTarget[c]) slews[c].reset(target);         // after a width change, start at the target
            if (!inStartDelay) yRaw = slew(target);
        }

        // The period shift moves the channel by whole periods of the tuning before the quantizer, so a value past
        // the output limit that it brings back plays its real note (Period shift and Output limit in docs/design.md)
        const float yIn = yRaw + (float)ch.periodShift * table.periodOct;

        // The channel's quantize strength, 0 to 1 as its slider sets it (Quantize strength in docs/design.md). At 0
        // the channel skips the latch and plays its input (Raw voices at 0%), releasing its latch so it re-seeds from
        // the input when raised.
        const float strength = ch.quantizeStrength;
        const bool quantized = strength > 0.f;
        if (!quantized) quantLatch.release(c);

        float yFinal = yIn;                                        // the chain's value: the input at 0%
        float playedNote = 0.f;                                    // the note the latch plays, above 0%
        if (quantizer.position == QuantizerSettings::Pre) {
            // Quantize → Slew: the latch and the round mode's neighbour, the strength blend, then the slew
            float yMix = yIn;
            if (quantized) {
                playedNote = quantLatch.processPre(c, yIn);
                yMix = strengthBlend(playedNote, yIn, strength);
            }

            yFinal = yMix;
            if (seedFromTarget[c]) slews[c].reset(yMix);           // after a width change, start at the blend
            if (!inStartDelay) {
                yFinal = slew(yMix);
            }
        } else if (quantized) {
            // Slew → Quantize: the input is already slewed, so the latch and the strength blend. With Every note on,
            // while the slew is behind its target the glide plays every note of the tuning on its way to the scale
            // note the target quantizes to, which the latch works out from the target after the same stages. A start
            // delay, which holds the note, plays the scale's, and holds Every note's glide where it is, so the glide
            // after the delay starts from the note held (Slew options in docs/design.md)
            if (__builtin_expect(ch.everyNote && !inStartDelay, 0)) {
                const float landingIn = target + (float)ch.periodShift * table.periodOct;
                playedNote = quantLatch.processPostEveryNote(c, yIn, landingIn, yRaw != target);
            } else {
                if (__builtin_expect(ch.everyNote, 0)) quantLatch.holdEveryNote(c);
                playedNote = quantLatch.processPost(c, yIn);
            }
            yFinal = strengthBlend(playedNote, yIn, strength);
        }

        // A start delay holds the channel's value from its chain, while the quantizer still tracks the input so
        // Directional Snap doesn't chase late. A channel seeded on this pass has no value of its own yet, so it plays
        // its chain's value.
        const bool holding = inStartDelay && !seedFromTarget[c];
        float yOut = holding ? chainOuts[c] : yFinal;
        chainOuts[c] = yOut;

        // The channel's detune, after every other stage (Detune in docs/design.md)
        yOut += ch.detuneCents / 1200.f;

        // The vibrato, on top of the note (Vibrato in docs/design.md): a change of the note the latch plays restarts
        // it, but not while a start delay holds the old note, so a strummed channel's restarts when its new note is
        // heard. A channel at 0% plays no note, so its input moving doesn't restart it. A channel that starts playing,
        // or whose vibrato is turned on, starts its delay.
        const VibratoSettings& vib = ch.vibrato;
        if (vib.on) {
            if (seedFromTarget[c] || !vibratoWasOn[c]) vibrato.restart(c);
            if (quantized && !holding) vibrato.follow(c, playedNote);
            yOut += vibrato.process(c, vib, inputs.sampleTime);
        }
        vibratoWasOn[c] = vib.on;

        // The output limit (Output limit in docs/design.md)
        yOut = clamp(yOut, -consts::MAX_VOLT_CLAMP, consts::MAX_VOLT_CLAMP);

        lastOuts[c] = yOut;
        seedFromTarget[c] = false;                                 // seeded on this pass, if it was due
    }

    // Count the start delays down after the pass, while any is still counting
    if (strumTickNeeded) {
        hi::dsp::strum::tickStartDelays(inputs.sampleTime, polyTrans.curProcN, strumDelayLeft);
    }

    // ───────────────────────────────────────────────────────────────────────────────────────────────
    // The output: the width fade's gain
    // ───────────────────────────────────────────────────────────────────────────────────────────────
    float ramp = clamp(polyTrans.polyRamp, 0.f, 1.f);              // 0 silent, 1 full
    for (int c = 0; c < polyTrans.curProcN; ++c)
        outputs.volts[c] = lastOuts[c] * ramp;

    // The channels past the width release their latches, so one that comes back after a width change re-seeds from
    // its input
    for (int c = polyTrans.curProcN; c < channelCount; ++c) {
        quantLatch.release(c);
    }

    // ───────────────────────────────────────────────────────────────────────────────────────────────
    // The width fade's next step
    // ───────────────────────────────────────────────────────────────────────────────────────────────
    if (polyTrans.transPhase == TRANS_FADE_OUT) {
        if (out.fadeSec <= 0.f) {
            polyTrans.polyRamp = 0.f;
        } else {
            polyTrans.polyRamp = std::max(0.f, polyTrans.polyRamp - inputs.sampleTime / out.fadeSec);
        }
        if (polyTrans.polyRamp <= 0.f + 1e-6f) {
            // The fade-out ended: switch the width while POLY OUT is silent. Only the channels it adds start from
            // their targets: the playing ones carry on, since each channel's own jack never faded (Eight channels in
            // docs/design.md)
            seedChannelsFromTargets(polyTrans.curProcN, polyTrans.pendingProcN);
            polyTrans.curProcN = polyTrans.pendingProcN;
            polyTrans.polyRamp = 0.f;                              // fade in from silence
            polyTrans.transPhase = TRANS_FADE_IN;
        }
    } else if (polyTrans.transPhase == TRANS_FADE_IN) {
        if (out.fadeSec <= 0.f) {
            polyTrans.polyRamp = 1.f;
        } else {
            polyTrans.polyRamp = std::min(1.f, polyTrans.polyRamp + inputs.sampleTime / out.fadeSec);
        }
        if (polyTrans.polyRamp >= 1.f - 1e-6f) {
            polyTrans.polyRamp = 1.f;
            polyTrans.transPhase = TRANS_STABLE;
        }
    } else {
        polyTrans.polyRamp = 1.f;
    }

    outputs.widthAfter = polyTrans.curProcN;
}

}} // namespace hi::dsp
