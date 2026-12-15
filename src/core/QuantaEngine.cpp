// A quantizer module's per-sample chain (QuantaEngine.hpp). Each sample's loop stays in the one function, process():
// under the plugin's -O3 -funsafe-math-optimizations, moving part of it into a helper of its own, or inlining the
// latch's calls into it, can change outputs by an ulp, which the goldens in tests/golden/ catch. Every note's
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
        hasNote[i] = false;                                         // no note change from the note it plays next
    }
    vibrato.restartAll();
}

void QuantaEngine::process(const QuantaSettings& settings, const QuantizerTables& tables, const Inputs& inputs, Outputs& outputs) {
    const TuningTable& table = tables.scale;
    const OutputSettings& out = settings.output;
    const StrumSettings& strum = settings.strum;
    const QuantizerSettings& quantizer = settings.quantizer;

    // ───────────────────────────────────────────────────────────────────────────────────────────────
    // The knobs the chain plays: while the module has CV for them, each channel's knobs with its CV added, 10 V a
    // knob's full travel, each stopping at its ends (MOD inputs in docs/design.md), worked out for every channel of the
    // module's count; otherwise the knobs as they are, at no cost. Each knob's figures sit in arrays, so the sums and
    // limits vectorize (ChannelKnob::moved). A knob that snaps is snapped where the chain reads it.
    // ───────────────────────────────────────────────────────────────────────────────────────────────
    lastModulated = inputs.knobCvPatched;
    const float (*played)[ChannelKnob::Count] = lastModulated ? playedKnobs : inputs.knob;
    if (lastModulated) for (int c = 0; c < channelCount; ++c) {
        const float* setting = inputs.knob[c];
        const float* cv = inputs.knobCv[c];
        float* knob = playedKnobs[c];
        for (int k = 0; k < ChannelKnob::Count; ++k)
            knob[k] = ChannelKnob::moved(setting[k], cv[k], knobPerVolt[k], knobMin[k], knobMax[k]);
    }

    // ───────────────────────────────────────────────────────────────────────────────────────────────
    // The width: forced or Auto's, at most the module's count, with a fade at each change
    // ───────────────────────────────────────────────────────────────────────────────────────────────
    const int desiredProcN = clamp(out.forcedChannels > 0 ? out.forcedChannels : inputs.autoWidth, 1, channelCount);

    // The first call: as at a width change, the channels start from their targets, so a patch loads without gliding
    // up from 0 V, but none of them joins, so a patch's load fires no note change
    if (polyTrans.curProcN <= 0) {
        seedChannelsFromTargets(0, desiredProcN, false);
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
            // Only the channels it adds start from their targets, joining: the playing ones carry on, since no fade
            // hides a jump
            seedChannelsFromTargets(polyTrans.curProcN, polyTrans.pendingProcN, true);
            polyTrans.curProcN = polyTrans.pendingProcN;
            polyTrans.transPhase = TRANS_STABLE;
            polyTrans.polyRamp = 1.f;
        }
    }

    // The output's channel count while this sample's voltages are written; during a fade-out, the old one. The channels
    // a fade-out drops have stopped playing, though POLY OUT fades them out.
    outputs.width = polyTrans.curProcN;
    outputs.playing = polyTrans.transPhase == TRANS_FADE_OUT ? std::min(polyTrans.curProcN, polyTrans.pendingProcN) : polyTrans.curProcN;

    // The STEP knobs play whole steps of the tuning, each the steps it reads (Offsets in steps in docs/design.md)
    const int notesPerPeriod = table.size();
    // The reference pitch's move, which joins the note the quantizer plays before the strength blend, so a channel at 0%
    // plays its input untouched (Reference pitch and Raw voices at 0% in docs/design.md): 0 at A4 = 440 Hz
    const float referenceShift = table.shiftVolts;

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

        // The channel's STEP knob, which moves its input through the tuning's notes
        targetArr[c] = moveBySteps(inputs.in[c], offsetSteps(played[c][ChannelKnob::Step], notesPerPeriod), table);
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
    // A new table, as after a change to the tuning, root or scale, has its own steps. Compared each call, as the
    // latch's detector is, since TablePublisher frees only tables older than the last call's.
    if (&table != stepDepthTable) {
        stepDepthTable = &table;
        for (int c = 0; c < kChannelCount; ++c) stepDepth[c].valid = false;
    }
    for (int c = 0; c < polyTrans.curProcN; ++c) {
        const ChannelSettings& ch = settings.channels[c];
        const float* knob = played[c];
        float target = targetArr[c];

        // The slew's rise and fall, each with its own TIME and CURVE knobs and its own Constant time: a time at or
        // below MIN_SEC doesn't glide (Rise and fall per channel, Zero slew and Slew options in docs/design.md)
        glide::Direction rise, fall;
        const glide::KnobCurve& riseCurveKnob = riseCurve[c].get(knob[ChannelKnob::RiseCurve]);
        const glide::KnobCurve& fallCurveKnob = fallCurve[c].get(knob[ChannelKnob::FallCurve]);
        rise.sec = riseKnobTime[c].get(knob[ChannelKnob::RiseTime]);
        rise.constant = ch.constantTime[kRise];
        rise.power = riseCurveKnob.power;
        rise.curve = riseCurveKnob.curve;
        fall.sec = fallKnobTime[c].get(knob[ChannelKnob::FallTime]);
        fall.constant = ch.constantTime[kFall];
        fall.power = fallCurveKnob.power;
        fall.curve = fallCurveKnob.curve;
        auto slew = [&](float to) { return slews[c].process(to, rise, fall, inputs.sampleTime); };

        // Slew → Quantize slews before the quantizer, except while a start delay holds the channel
        float yRaw = target;
        bool inStartDelay = (strum.enabled && strumDelayLeft[c] > 0.f);
        if (quantizer.position == QuantizerSettings::Post) {
            if (seedFromTarget[c]) slews[c].reset(target);         // after a width change, start at the target
            if (!inStartDelay) yRaw = slew(target);
        }

        // The OCTAVE knob moves the channel by whole periods of the tuning before the quantizer, so a value past the
        // output limit that it brings back plays its real note (Period shift and Output limit in docs/design.md)
        const float shift = ChannelKnob::snapped(ChannelKnob::Octave, knob[ChannelKnob::Octave]) * table.periodOct;
        const float yIn = yRaw + shift;

        // The channel's quantize strength, 0 to 1 as its knob sets it (Quantize strength in docs/design.md). At 0 the
        // channel skips the latch and plays its input (Raw voices at 0%), releasing its latch so it re-seeds from the
        // input when raised.
        const float strength = knob[ChannelKnob::Strength];
        const bool quantized = strength > 0.f;
        if (!quantized) quantLatch.release(c);

        float yFinal = yIn;                                        // the chain's value: the input at 0%
        float playedNote = 0.f;                                    // the note the latch plays, above 0%
        if (quantizer.position == QuantizerSettings::Pre) {
            // Quantize → Slew: the latch and the round mode's neighbour, the strength blend, then the slew
            float yMix = yIn;
            if (quantized) {
                playedNote = quantLatch.processPre(c, yIn) + referenceShift;
                yMix = strengthBlend(playedNote, yIn, strength);
            }

            yFinal = yMix;
            if (seedFromTarget[c]) slews[c].reset(yMix);           // after a width change, start at the blend
            if (!inStartDelay) {
                yFinal = slew(yMix);
            }
        } else if (quantized) {
            // Slew → Quantize: the input is already slewed, so the latch and the strength blend. With Every note on in
            // the slew's direction, the rise's while its target is above it and the fall's while below, or either once
            // it has caught up, while the slew is behind its target the glide plays every note of the tuning on its
            // way to the scale note the target quantizes to, which the latch works out from the target after the same
            // stages. A glide that turns into a direction with it off plays the scale's notes, so turning back starts
            // from the note playing. A start delay, which holds the note, plays the scale's, and holds Every note's
            // glide where it is, so the glide after the delay starts from the note held (Slew options in
            // docs/design.md)
            const bool anyEveryNote = ch.everyNote[kRise] || ch.everyNote[kFall];
            if (__builtin_expect(anyEveryNote && !inStartDelay, 0)
                && (target > yRaw ? ch.everyNote[kRise] : target < yRaw ? ch.everyNote[kFall] : true)) {
                const float landingIn = target + shift;
                playedNote = quantLatch.processPostEveryNote(c, yIn, landingIn, yRaw != target) + referenceShift;
            } else {
                if (__builtin_expect(anyEveryNote && inStartDelay, 0)) quantLatch.holdEveryNote(c);
                playedNote = quantLatch.processPost(c, yIn) + referenceShift;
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
        yOut += knob[ChannelKnob::Detune] / 1200.f;

        // The note change, which fires the channel's gate and restarts its vibrato (Change gates and Vibrato in
        // docs/design.md): a change of the note the latch plays, its round mode's neighbour included, or of the reference
        // pitch's move, which plays it at another pitch as a tuning change can, but not while a start delay holds the old
        // note, so a strummed channel's fires when its new note is heard. A channel at 0%
        // plays no note, so its input moving changes none, and raised again it compares with the note it played
        // before. A channel that starts playing starts over from its note, firing only when it joins the count.
        if (seedFromTarget[c]) hasNote[c] = false;
        bool noteChanged = false;
        if (quantized && !holding) {
            noteChanged = hasNote[c] ? playedNote != lastNote[c] : joining[c];
            lastNote[c] = playedNote;
            hasNote[c] = true;
        }
        outputs.noteChanged[c] = noteChanged;

        // The vibrato, on top of the note (Vibrato in docs/design.md): it's on while its Rate is above 0, and a note
        // change restarts it, and so does the channel starting to play or its Rate rising from 0, each starting its
        // delay. Its WAVE plays the wave nearest its value.
        const bool vibratoOn = knob[ChannelKnob::Rate] > 0.f;
        if (vibratoOn) {
            if (seedFromTarget[c] || !vibratoWasOn[c] || noteChanged) vibrato.restart(c);
            VibratoKnobs vib;
            vib.rateHz = rateHz[c].get(knob[ChannelKnob::Rate]);
            // DEPTH in cents, or with Depth in steps in the tuning's or the scale's steps from the note the channel
            // last played, or the tuning's average step while it plays none, worked out only when one of them changes
            if (__builtin_expect(ch.depthInSteps, 0)) {
                StepDepth& d = stepDepth[c];
                const float steps = depthKnobSteps(knob[ChannelKnob::Depth]);
                const bool playing = quantized && hasNote[c];
                const float note = playing ? lastNote[c] : 0.f;
                if (!d.valid || d.steps != steps || d.inScale != ch.stepsInScale || d.playing != playing || d.note != note) {
                    d.valid = true;
                    d.steps = steps;
                    d.inScale = ch.stepsInScale;
                    d.playing = playing;
                    d.note = note;
                    // The note the channel plays, without the reference's move, is a note of the tables
                    d.cents = playing
                        ? stepDepthCents(nearestAllowedNote(note - referenceShift, tables.everyNote), steps, table, ch.stepsInScale)
                        : averageStepDepthCents(steps, table);
                }
                vib.depthUpCents = d.cents.up;
                vib.depthDownCents = d.cents.down;
            } else {
                vib.depthUpCents = depthKnobCents(knob[ChannelKnob::Depth]);
                vib.depthDownCents = vib.depthUpCents;
            }
            vib.offset = knob[ChannelKnob::Offset];
            vib.delaySec = knob[ChannelKnob::Delay];
            vib.swellSec = knob[ChannelKnob::Swell];
            vib.wave = (Wave)std::min(std::max((int)ChannelKnob::snapped(ChannelKnob::Wave, knob[ChannelKnob::Wave]), 0),
                                       (int)Wave::Square);
            vib.width = knob[ChannelKnob::Width];
            vib.drift = knob[ChannelKnob::Drift];
            yOut += vibrato.process(c, vib, inputs.sampleTime);
        }
        vibratoWasOn[c] = vibratoOn;

        // The output limit (Output limit in docs/design.md)
        yOut = clamp(yOut, -consts::MAX_VOLT_CLAMP, consts::MAX_VOLT_CLAMP);

        lastOuts[c] = yOut;
        seedFromTarget[c] = false;                                 // seeded on this pass, if it was due
        joining[c] = false;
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
    // its input, and change no note
    for (int c = polyTrans.curProcN; c < channelCount; ++c) {
        quantLatch.release(c);
        outputs.noteChanged[c] = false;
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
            // their targets, joining: the playing ones carry on, since each channel's own jack never faded (Eight
            // channels in docs/design.md)
            seedChannelsFromTargets(polyTrans.curProcN, polyTrans.pendingProcN, true);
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
