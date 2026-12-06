// Per-channel quantizer latch for PolyQuanta's Pre and Post positions, and the config-change
// detector the 16 channels share. The trajectory goldens in tests/golden/ pin its output, and
// tests/golden/latch_scenarios.hpp says what each scenario shows.
#include "QuantLatch.hpp"
#include <algorithm>

namespace hi { namespace dsp {

float stickinessSteps(float stickinessCents, int N, float periodOct) {
    const float cents = clampf(stickinessCents, 0.f, stickinessCapCents(N, periodOct));
    return (cents * (float)N) / (1200.f * periodOct);
}

int schmittStep(int latched, double fs, float hysteresisSteps, const QuantConfig& qc) {
    const int up = nextAllowedStep(latched, +1, qc);
    const int dn = nextAllowedStep(latched, -1, qc);
    if (up != latched && fs > 0.5 * (double)(latched + up) + (double)hysteresisSteps)
        return std::max(up, nearestAllowedStep((float)fs, qc));
    if (dn != latched && fs < 0.5 * (double)(latched + dn) - (double)hysteresisSteps)
        return std::min(dn, nearestAllowedStep((float)fs, qc));
    return latched;
}

void QuantLatch::beginCall(const LatchSettings& s) {
    call.settings = s;
    call.qc = quantConfig(*s.table);
    const int N = call.qc.edo;
    const float period = call.qc.periodOct;
    call.hysteresisSteps = stickinessSteps(s.stickinessCents, N, period);
    call.direction = directionSizes((double)N / (double)period, s.sampleRate);
    const float rawStepVolts = (N > 0 && period > 0.f) ? (period / static_cast<float>(N)) : 0.f;
    call.voltsPerStep = (rawStepVolts > 0.f) ? rawStepVolts : (1.f / 12.f);
    call.nudgeVolts = call.voltsPerStep * 0.51f;
    call.stepTolVolts = std::max(1e-5f, call.voltsPerStep * 1e-3f);   // ~0.1% of a step
    call.stepTolSteps = call.stepTolVolts / call.voltsPerStep;

    if (s.table == prevTable) return;
    for (int k = 0; k < 16; ++k) ch[k].reseed();
    prevTable = s.table;
}

int QuantLatch::trackDirection(int c, double fs, const DirectionSizes& sizes) {
    QuantChannel& k = ch[c];
    const double moved = fs - k.prevFs;
    k.prevFs = fs;
    if (!k.directionInit || std::fabs(moved) > sizes.jumpSteps) {     // first call, or a jump
        k.directionInit = true;
        k.directionAnchor = fs; k.direction = 0; k.stillSamples = 0;
        return 0;
    }
    const double d = fs - k.directionAnchor;
    if (d > sizes.moveSteps)       { k.direction = +1; k.directionAnchor = fs; k.stillSamples = 0; }
    else if (d < -sizes.moveSteps) { k.direction = -1; k.directionAnchor = fs; k.stillSamples = 0; }
    else if (k.direction != 0 && ++k.stillSamples > sizes.holdSamples) { k.direction = 0; k.stillSamples = 0; }
    return k.direction;
}

int QuantLatch::updateLatch(int c, double fs) {
    QuantChannel& k = ch[c];
    const QuantConfig& qc = call.qc;
    if (!k.latchedInit) {                              // first call since a reset: nearest allowed step
        k.latchedStep = nearestAllowedStep((float)fs, qc);
        k.latchedInit = true;
    }
    // A latched step outside the scale, as when every note is cleared, re-seeds from the input.
    if (!isAllowedStep(k.latchedStep, qc))
        k.latchedStep = nearestAllowedStep((float)fs, qc);
    k.latchedStep = schmittStep(k.latchedStep, fs, call.hysteresisSteps, qc);
    return k.latchedStep;
}

// Pre position (Quantize -> Mix Strength -> Slew): latch, then the round mode's nudge.
float QuantLatch::processPre(int c, float yRel) {
    const QuantConfig& qc = call.qc;
    const LatchSettings& s = call.settings;
    const int N = qc.edo;
    const float period = qc.periodOct;
    const double fs = (double)yRel * (double)N / (double)period;   // input in fractional steps
    const int moving = trackDirection(c, fs, call.direction);
    const int latched = updateLatch(c, fs);

    // Latched step back to volts, snapped onto the scale. The goldens pin this division's float result;
    // see processPost.
    float yQRel = snapEDO((latched / (float)N) * period, qc, 10.f, false);

    // Up, Down and Directional nudge the output half a step (51%) and re-snap it
    if (s.quantRoundMode != 1) {
        const float voltsPerStep = call.voltsPerStep;
        const float nudgeVolts = call.nudgeVolts;
        const float stepTolVolts = call.stepTolVolts;
        const float stepTolSteps = call.stepTolSteps;
        const float diffSteps = (yRel - yQRel) / voltsPerStep;            // input minus output, in steps

        if (s.quantRoundMode == 0) {                       // Directional: nudge in the direction of travel
            if (moving > 0 && diffSteps > 0.f) {
                const float nudged = snapEDO(yQRel + nudgeVolts, qc, s.clipLimit, true);
                if (nudged > yQRel + stepTolVolts) yQRel = nudged;
            } else if (moving < 0 && diffSteps < 0.f) {
                const float nudged = snapEDO(yQRel - nudgeVolts, qc, s.clipLimit, true);
                if (nudged < yQRel - stepTolVolts) yQRel = nudged;
            }
        } else if (s.quantRoundMode == 2) {                // Up
            if (diffSteps > stepTolSteps) {
                const float nudged = snapEDO(yQRel + nudgeVolts, qc, s.clipLimit, true);
                if (nudged > yQRel + stepTolVolts) yQRel = nudged;
            }
        } else if (s.quantRoundMode == 3) {                // Down
            if (diffSteps < -stepTolSteps) {
                const float nudged = snapEDO(yQRel - nudgeVolts, qc, s.clipLimit, true);
                if (nudged < yQRel - stepTolVolts) yQRel = nudged;
            }
        }
    }
    return yQRel;
}

// Post position (Slew -> Quantize): latch, then the round mode's choice of neighbour.
// The module passes yRel = ySlewed - rangeOffset.
float QuantLatch::processPost(int c, float yRel) {
    const QuantConfig& qc = call.qc;
    const LatchSettings& s = call.settings;
    const int N = qc.edo;
    const float period = qc.periodOct;
    const double fs = (double)yRel * (double)N / (double)period;   // input in fractional steps
    const int moving = trackDirection(c, fs, call.direction);
    const int latched = updateLatch(c, fs);

    // Latched step back to volts, snapped onto the scale. Keep this division by N, the neighbour's below and
    // Pre's as written: the goldens pin their float results, and under the plugin's -funsafe-math GCC's
    // reciprocal pass can turn divisions by one value into one reciprocal, moving some outputs by 1 ulp.
    float yqRel = snapEDO((latched / (float)N) * period, qc, 10.f, false);

    // Up and Down play the next allowed step above or below when the input is past the latched
    // step; Directional does the same only while the input travels that way, and holds otherwise.
    if (s.quantRoundMode != 1) {
        const float diff = yRel * 12.f - yqRel * 12.f;            // input minus output, in semitones
        int dir = 0;                                               // neighbour to play: +1 up, -1 down
        if (s.quantRoundMode == 0) {
            if (moving > 0 && diff > 1e-5f) dir = +1;
            else if (moving < 0 && diff < -1e-5f) dir = -1;
        } else if (s.quantRoundMode == 2) {
            if (diff > 1e-5f) dir = +1;
        } else if (s.quantRoundMode == 3) {
            if (diff < -1e-5f) dir = -1;
        }
        if (dir != 0) {
            const int targetStep = nextAllowedStep(latched, dir, qc);
            if (targetStep != latched) yqRel = (targetStep / (float)N) * period;
        }
    }
    return yqRel;
}

}} // namespace hi::dsp
