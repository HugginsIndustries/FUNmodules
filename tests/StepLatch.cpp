// The step latch, the latch comparison tests' reference; see StepLatch.hpp.
#include "StepLatch.hpp"
#include "../src/core/QuantLatch.hpp"
#include <algorithm>
#include <cmath>

namespace steplatch {

namespace {

// The stickiness cap the step latch applied: 20 cents, or 40% of the tuning's average step when that is
// smaller, with rack::clamp's definition.
float clampf(float x, float a, float b) { return std::fmax(std::fmin(x, b), a); }
float stickinessCapCents(int N, float periodOct) {
    const float capOfStep = 0.4f * 1200.f * (periodOct / (float)N);
    return capOfStep < 20.f ? capOfStep : 20.f;
}

int nearestStep(float fs, const linear::Config& qc) { return linear::nearestAllowedStep((int)std::round(fs), fs, qc); }

int schmittStep(int latched, double fs, float hysteresisSteps, const linear::Config& qc) {
    const int up = linear::nextAllowedStep(latched, +1, qc);
    const int dn = linear::nextAllowedStep(latched, -1, qc);
    if (up != latched && fs > 0.5 * (double)(latched + up) + (double)hysteresisSteps)
        return std::max(up, nearestStep((float)fs, qc));
    if (dn != latched && fs < 0.5 * (double)(latched + dn) - (double)hysteresisSteps)
        return std::min(dn, nearestStep((float)fs, qc));
    return latched;
}

} // namespace

float stickinessSteps(float stickinessCents, int N, float periodOct) {
    const float cents = clampf(stickinessCents, 0.f, stickinessCapCents(N, periodOct));
    return (cents * (float)N) / (1200.f * periodOct);
}

int Latch::nearest(float volts) const {
    return nearestStep((float)((double)volts * (double)qc.edo / (double)qc.periodOct), qc);
}

double Latch::threshold(int latched, int dir) const {
    const int next = linear::nextAllowedStep(latched, dir, qc);
    return 0.5 * (double)(latched + next) + (dir > 0 ? (double)hysteresisSteps : -(double)hysteresisSteps);
}

void Latch::beginCall(const Settings& s) {
    settings = s;
    const hi::dsp::TuningTable& t = *s.table;
    // The table's scale has the root applied, so the linear searches read it with root 0
    qc.edo = t.size(); qc.periodOct = t.periodOct; qc.root = 0;
    qc.customMaskGeneric = t.allowed.data(); qc.customMaskLen = t.size();
    const int N = qc.edo;
    const float period = qc.periodOct;
    hysteresisSteps = stickinessSteps(s.stickinessCents, N, period);
    const double stepsPerVolt = (double)N / (double)period;
    moveSteps = (double)hi::dsp::kDirectionMoveVolts * stepsPerVolt;
    jumpSteps = std::min(hi::dsp::kDirectionJumpSteps, hi::dsp::kDirectionJumpVolts * stepsPerVolt);
    holdSamples = (int)(hi::dsp::kDirectionHoldSec * s.sampleRate);
    const float rawStepVolts = (N > 0 && period > 0.f) ? (period / static_cast<float>(N)) : 0.f;
    voltsPerStep = (rawStepVolts > 0.f) ? rawStepVolts : (1.f / 12.f);
    nudgeVolts = voltsPerStep * 0.51f;
    stepTolVolts = std::max(1e-5f, voltsPerStep * 1e-3f);
    stepTolSteps = stepTolVolts / voltsPerStep;
    if (s.table == prevTable) return;
    ch.latchedInit = false; ch.directionInit = false;
    prevTable = s.table;
}

int Latch::trackDirection(double fs) {
    Channel& k = ch;
    const double moved = fs - k.prevFs;
    k.prevFs = fs;
    if (!k.directionInit || std::fabs(moved) > jumpSteps) {
        k.directionInit = true;
        k.directionAnchor = fs; k.direction = 0; k.stillSamples = 0;
        return 0;
    }
    const double d = fs - k.directionAnchor;
    if (d > moveSteps)       { k.direction = +1; k.directionAnchor = fs; k.stillSamples = 0; }
    else if (d < -moveSteps) { k.direction = -1; k.directionAnchor = fs; k.stillSamples = 0; }
    else if (k.direction != 0 && ++k.stillSamples > holdSamples) { k.direction = 0; k.stillSamples = 0; }
    return k.direction;
}

int Latch::updateLatch(double fs) {
    if (!ch.latchedInit) {
        ch.latchedStep = nearestStep((float)fs, qc);
        ch.latchedInit = true;
    }
    ch.latchedStep = schmittStep(ch.latchedStep, fs, hysteresisSteps, qc);
    return ch.latchedStep;
}

float Latch::processPre(float yRel) {
    const int N = qc.edo;
    const float period = qc.periodOct;
    const double fs = (double)yRel * (double)N / (double)period;
    const int moving = trackDirection(fs);
    const int latched = updateLatch(fs);
    float yQRel = linear::snapEDO((latched / (float)N) * period, qc, 10.f, false);
    nudgeDir = 0;
    if (settings.quantRoundMode != 1) {
        const float diffSteps = (yRel - yQRel) / voltsPerStep;
        if (settings.quantRoundMode == 0) {
            nudgeDir = (moving > 0 && diffSteps > 0.f) ? +1 : (moving < 0 && diffSteps < 0.f) ? -1 : 0;
            if (moving > 0 && diffSteps > 0.f) {
                const float nudged = linear::snapEDO(yQRel + nudgeVolts, qc, settings.clipLimit, true);
                if (nudged > yQRel + stepTolVolts) yQRel = nudged;
            } else if (moving < 0 && diffSteps < 0.f) {
                const float nudged = linear::snapEDO(yQRel - nudgeVolts, qc, settings.clipLimit, true);
                if (nudged < yQRel - stepTolVolts) yQRel = nudged;
            }
        } else if (settings.quantRoundMode == 2) {
            if (diffSteps > stepTolSteps) nudgeDir = +1;
            if (diffSteps > stepTolSteps) {
                const float nudged = linear::snapEDO(yQRel + nudgeVolts, qc, settings.clipLimit, true);
                if (nudged > yQRel + stepTolVolts) yQRel = nudged;
            }
        } else if (settings.quantRoundMode == 3) {
            if (diffSteps < -stepTolSteps) nudgeDir = -1;
            if (diffSteps < -stepTolSteps) {
                const float nudged = linear::snapEDO(yQRel - nudgeVolts, qc, settings.clipLimit, true);
                if (nudged < yQRel - stepTolVolts) yQRel = nudged;
            }
        }
    }
    return yQRel;
}

float Latch::processPost(float yRel) {
    const int N = qc.edo;
    const float period = qc.periodOct;
    const double fs = (double)yRel * (double)N / (double)period;
    const int moving = trackDirection(fs);
    const int latched = updateLatch(fs);
    float yqRel = linear::snapEDO((latched / (float)N) * period, qc, 10.f, false);
    if (settings.quantRoundMode != 1) {
        const float diff = yRel * 12.f - yqRel * 12.f;
        int dir = 0;
        if (settings.quantRoundMode == 0) {
            if (moving > 0 && diff > 1e-5f) dir = +1;
            else if (moving < 0 && diff < -1e-5f) dir = -1;
        } else if (settings.quantRoundMode == 2) {
            if (diff > 1e-5f) dir = +1;
        } else if (settings.quantRoundMode == 3) {
            if (diff < -1e-5f) dir = -1;
        }
        if (dir != 0) {
            const int targetStep = linear::nextAllowedStep(latched, dir, qc);
            if (targetStep != latched) yqRel = (targetStep / (float)N) * period;
        }
    }
    return yqRel;
}

} // namespace steplatch
