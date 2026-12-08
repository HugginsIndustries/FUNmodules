// A quantizer module's per-sample chain (QuantaEngine.hpp). Each sample's loop stays in the one function, process():
// under the plugin's -O3 -funsafe-math-optimizations, moving part of it into a helper of its own, or inlining the
// latch's calls into it, can change outputs by an ulp, which the goldens in tests/golden/ catch.
#include "QuantaEngine.hpp"
#include <algorithm>
#include <cmath>
#include "KnobMaps.hpp"

namespace hi { namespace dsp {

using namespace polytrans;

// What the latch reads on each call (QuantLatch): the quantizer's settings, the table the module acquired, the
// range window, its limit around the Range offset, which bounds Pre's neighbours, and the sample rate, which times
// the Directional Snap direction tracker.
static inline LatchSettings latchSettings(const QuantizerSettings& quantizer, const TuningTable& table, float clipLimit,
                                          float rangeOffset, float sampleRate) {
    LatchSettings s;
    s.table = &table;
    s.quantRoundMode = quantizer.roundMode; s.stickinessCents = quantizer.stickinessCents;
    s.clipLimit = clipLimit;
    s.rangeOffset = rangeOffset;
    s.sampleRate = sampleRate;
    return s;
}

void QuantaEngine::initialize() {
    for (int i = 0; i < kChannelCount; ++i) {
        lastOuts[i] = 0.f;
        strumDelayAssigned[i] = 0.f;
        strumDelayLeft[i] = 0.f;
        strumPrevTarget[i] = 0.f;
        strumPrevInit[i] = false;
        quantLatch.ch[i] = QuantChannel();                          // fresh latch and direction tracker
    }
}

void QuantaEngine::process(const QuantaSettings& settings, const TuningTable& table, const Inputs& inputs, Outputs& outputs) {
    const OutputSettings& out = settings.output;
    const StrumSettings& strum = settings.strum;
    const QuantizerSettings& quantizer = settings.quantizer;
    const GlobalKnobSettings& globals = settings.globals;

    // ───────────────────────────────────────────────────────────────────────────────────────────────
    // The width: forced or following the input, with a fade at each change
    // ───────────────────────────────────────────────────────────────────────────────────────────────
    const bool inConn = inputs.inputConnected;
    const int inCh = inputs.inputChannels;
    int desiredProcN = 0;
    if (out.forcedChannels > 0)
        desiredProcN = clamp(out.forcedChannels, 1, kChannelCount);
    else
        desiredProcN = poly::processWidth(inConn, inCh, kChannelCount);
    int desiredOutN = out.sumToMono ? 1 : desiredProcN;            // one channel when summing to mono

    // The first call: as at a width change, the channels start from their targets, so a patch loads without gliding
    // up from 0 V
    if (polyTrans.curProcN <= 0 && polyTrans.curOutN <= 0) {
        seedChannelsFromTargets(0, desiredProcN);
        polyTrans.curProcN = desiredProcN;
        polyTrans.curOutN = desiredOutN;
        polyTrans.transPhase = TRANS_STABLE;
        polyTrans.polyRamp = 1.f;
    }

    // A change of width starts the fade-out, or without a fade time switches at once
    bool widthChange = (desiredProcN != polyTrans.curProcN) || (desiredOutN != polyTrans.curOutN);
    if (widthChange && polyTrans.transPhase == TRANS_STABLE) {
        polyTrans.pendingProcN = desiredProcN;
        polyTrans.pendingOutN = desiredOutN;
        if (out.fadeSec > 0.f) {
            polyTrans.transPhase = TRANS_FADE_OUT;
        } else {
            // Only the channels it adds start from their targets: the playing ones carry on, since no fade hides a
            // jump
            seedChannelsFromTargets(polyTrans.curProcN, polyTrans.pendingProcN);
            polyTrans.curProcN = polyTrans.pendingProcN;
            polyTrans.curOutN = polyTrans.pendingOutN;
            polyTrans.transPhase = TRANS_STABLE;
            polyTrans.polyRamp = 1.f;
        }
    }

    // The output's channel count while this sample's voltages are written; during a fade-out, the old one
    outputs.width = polyTrans.curOutN;

    // ───────────────────────────────────────────────────────────────────────────────────────────────
    // What every channel shares this sample
    // ───────────────────────────────────────────────────────────────────────────────────────────────
    // Rise and fall shape knobs: each scales the glide's rate in its direction, so it changes the glide time
    const float riseMul = glide::shapeRateMul(inputs.riseShape);
    const float fallMul = glide::shapeRateMul(inputs.fallShape);

    // The Range stage's limit, half its Vpp, for clipping or scaling around 0 V
    float clipLimit = range::clipLimitFromIndex(out.rangeVppIndex);

    // The Global knobs, from their banks: each plays its mode's value, and its other mode's too when that mode is
    // always on
    const DualBank& gSlew = globals.slew;
    const DualBank& gOffset = globals.offset;
    float gsecAdd = 0.f;                                           // Slew add, in seconds
    float gGain = 1.f;                                             // the attenuverter's gain
    bool useSlewAdd = (!gSlew.mode) || globals.slewAddAlwaysOn;
    bool useAttv = (gSlew.mode) || globals.attenuverterAlwaysOn;
    if (useSlewAdd) gsecAdd = slewAddKnobTime.get(gSlew.a);
    if (useAttv) gGain = attenuverter::rawToGain(gSlew.b);         // -10 to +10

    float rangeOffset = 0.f;                                       // moves the range window, after the Range stage and before the quantizer
    float globalOffset = 0.f;                                      // added to each channel's offset
    bool useRangeOff = gOffset.mode || globals.rangeOffsetAlwaysOn;
    bool useGlobOff = (!gOffset.mode) || globals.globalOffsetAlwaysOn;
    if (useRangeOff) rangeOffset = rangeOffsetVolts(gOffset.b);    // ±5 V
    if (useGlobOff) globalOffset = clamp(gOffset.a, -10.f, 10.f);  // ±10 V

    // The Range stage limits or scales around 0 V; the Range offset then moves its window
    auto preRange = [&](float v) -> float {
        return range::apply(v, out.rangeMode == 0 ? range::Mode::Clip : range::Mode::Scale, clipLimit, out.softClip);
    };

    // ───────────────────────────────────────────────────────────────────────────────────────────────
    // Pass 1: each channel's target, and whether it changed, for strum
    // ───────────────────────────────────────────────────────────────────────────────────────────────
    float targetArr[kChannelCount] = {0};
    bool targetChangedArr[kChannelCount] = {false};

    // Whether any start delay is counting down, so the countdown ticks once per sample
    bool strumTickNeeded = false;

    for (int c = 0; c < polyTrans.curProcN; ++c) {
        if (strum.enabled && strum.behavior == 1 && strumDelayLeft[c] > 0.f) {
            strumTickNeeded = true;
        }

        float in = inputs.in[c];
        if (useAttv) in *= gGain;                                  // the Global attenuverter

        // The channel's offset and the Global offset, snapped to the tuning's steps or to cents
        float offCh = inputs.offsetKnob[c];
        float offTot = offCh + globalOffset;
        int qm = settings.channels[c].offsetSnap;
        if (qm == 1) {
            // The playing tuning's steps per octave, which the offset knob's Semitones display counts too
            float stepsPerOct = stepsPerOctave(table);
            offTot = std::round(offTot * stepsPerOct) / stepsPerOct;
        } else if (qm == 2) {
            offTot = std::round(offTot * 1200.f) / 1200.f;
        }

        float target = in + offTot;

        // The channel's scale and post-scale offset, before the Range stage
        targetArr[c] = target * settings.channels[c].preScale + settings.channels[c].preOffset;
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
        strumDelayAssigned[ch] = tmp[ch];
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
    // Pass 2: slew, the Range stage and the quantizer, with strum's timing
    // ───────────────────────────────────────────────────────────────────────────────────────────────
    const LatchSettings latchCfg = latchSettings(quantizer, table, clipLimit, rangeOffset, inputs.sampleRate);
    quantLatch.beginCall(latchCfg);                                // resets every latch once when the table changed
    for (int c = 0; c < polyTrans.curProcN; ++c) {
        const ChannelSettings& ch = settings.channels[c];
        float target = targetArr[c];

        float yPrev = lastOuts[c];                                 // the last output, held during a strum start delay

        // The glide time: the channel's knob, Slew add, and in time-stretch mode the channel's strum delay
        float sec = slewKnobTime[c].get(inputs.slewKnob[c]);
        float assignedDelay = (strum.enabled && polyTrans.curProcN > 1) ? strumDelayAssigned[c] : 0.f;
        if (strum.enabled && strum.behavior == 0) {
            sec += gsecAdd + assignedDelay;
        } else {
            sec += gsecAdd;
        }

        // A channel whose slew is turned off doesn't glide; neither does a time at or below MIN_SEC
        const float slewSec = ch.slew ? sec : 0.f;

        // Slew → Quantize slews before the quantizer, except while a start delay holds the channel
        float yRaw = target;
        bool inStartDelay = (strum.enabled && strum.behavior == 1 && strumDelayLeft[c] > 0.f);
        if (quantizer.position == QuantizerSettings::Post) {
            if (seedFromTarget[c]) slews[c].reset(target);         // after a width change, start at the target
            if (!inStartDelay) yRaw = slews[c].process(target, slewSec, riseMul, fallMul, inputs.sampleTime);
        }

        // The Range stage, then the Range offset, which moves the window, and the period shift, which moves the
        // channel by whole periods of the tuning, both before the quantizer, so every note played is quantized within
        // the range (Range in volts and Period shift in docs/design.md)
        float yPre = preRange(yRaw);
        const float yIn = yPre + rangeOffset + (float)ch.periodShift * table.periodOct;

        float yFinal = yIn;                                        // the chain's value: the input when not quantized
        if (quantizer.position == QuantizerSettings::Pre) {
            // Quantize → Slew: the latch, the strength blend, then the slew
            float yQ = yIn;                                        // the note, or the input when not quantized
            if (ch.quantize) {
                // The latch and the round mode's neighbour, within the range window moved by the period shift
                yQ = quantLatch.processPre(c, yIn, ch.periodShift);
            } else {
                quantLatch.release(c);                             // re-seed from the input when quantized again
            }

            float t = clamp(quantizer.strength, 0.f, 1.f);         // 0 plays the input, 1 its note
            float yMix = yIn + (yQ - yIn) * t;

            yFinal = yMix;
            if (seedFromTarget[c]) slews[c].reset(yMix);           // after a width change, start at the blend
            if (!inStartDelay) {
                yFinal = slews[c].process(yMix, slewSec, riseMul, fallMul, inputs.sampleTime);
            }
        } else {
            // Slew → Quantize: the input is already slewed, so the latch and the strength blend
            if (ch.quantize) {
                float yq = quantLatch.processPost(c, yIn);
                float t = clamp(quantizer.strength, 0.f, 1.f);
                yFinal = yIn + (yq - yIn) * t;                     // the slewed input + (its note - it) * strength
            } else {
                quantLatch.release(c);                             // re-seed from the input when quantized again
            }
        }

        // A start delay holds the last output, while the quantizer still tracks the input so Directional Snap
        // doesn't chase late. A channel seeded on this pass has no output of its own yet, so it plays its chain's
        // value.
        float yOut = (inStartDelay && !seedFromTarget[c]) ? yPrev : yFinal;

        // The output limit: soft clip or hard
        if (out.softClip)
            yOut = clip::soft(yOut, consts::MAX_VOLT_CLAMP);
        else
            yOut = clamp(yOut, -consts::MAX_VOLT_CLAMP, consts::MAX_VOLT_CLAMP);

        lastOuts[c] = yOut;
        seedFromTarget[c] = false;                                 // seeded on this pass, if it was due
    }

    // Count the start delays down after the pass, while any is still counting
    if (strumTickNeeded) {
        hi::dsp::strum::tickStartDelays(inputs.sampleTime, polyTrans.curProcN, strumDelayLeft);
    }

    // ───────────────────────────────────────────────────────────────────────────────────────────────
    // The output: the width fade's gain, and the sum to mono
    // ───────────────────────────────────────────────────────────────────────────────────────────────
    float ramp = clamp(polyTrans.polyRamp, 0.f, 1.f);              // 0 silent, 1 full
    if (out.sumToMono) {
        float sum = 0.f;
        for (int c = 0; c < polyTrans.curProcN; ++c)
            sum += lastOuts[c];
        if (out.average && polyTrans.curProcN > 0)
            sum /= (float)polyTrans.curProcN;
        outputs.volts[0] = clamp(sum * ramp, -consts::MAX_VOLT_CLAMP, consts::MAX_VOLT_CLAMP);
        outputs.written = 1;
    } else {
        for (int c = 0; c < polyTrans.curProcN; ++c)
            outputs.volts[c] = lastOuts[c] * ramp;
        outputs.written = polyTrans.curProcN;
    }
    outputs.processed = polyTrans.curProcN;

    // The channels past the width release their latches, so one that comes back after a width change re-seeds from
    // its input
    for (int c = polyTrans.curProcN; c < kChannelCount; ++c) {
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
            // The fade-out ended: switch the width while silent
            polyTrans.curProcN = polyTrans.pendingProcN;
            polyTrans.curOutN  = polyTrans.pendingOutN;
            seedChannelsFromTargets(0, kChannelCount);                        // every channel is silent: all start from their targets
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

    outputs.widthAfter = polyTrans.curOutN;
}

}} // namespace hi::dsp
