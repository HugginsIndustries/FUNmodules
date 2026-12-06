#pragma once
// The quantizer latch as it was before it moved to cents, kept as the latch comparison tests'
// reference (LatchComparisonTests.cpp): its state and thresholds in steps of an equal tuning, on the
// linear step searches in LinearSearches.hpp. Its bodies are unchanged but for names, the config type,
// one channel in place of 16, and the record of which way Pre tried to nudge. Its Pre nudges its output
// half a step and re-snaps it, so across a gap wider than one step it lands back on the latched step.
#include "LinearSearches.hpp"
#include "../src/core/TuningTable.hpp"

namespace steplatch {

struct Settings {
    const hi::dsp::TuningTable* table = nullptr;   // an equal tuning; its scale is read through linear::Config
    int quantRoundMode = 0;                // 0 Directional, 1 Nearest, 2 Up, 3 Down
    float stickinessCents = 5.f;
    float clipLimit = 10.f;
    float sampleRate = 48000.f;
};

// The stickiness in steps, rounded to float, as the step latch applied it.
float stickinessSteps(float stickinessCents, int N, float periodOct);

struct Channel {
    int    latchedStep = 0;
    bool   latchedInit = false;
    double prevFs = 0.0;
    double directionAnchor = 0.0;
    int    direction = 0;
    int    stillSamples = 0;
    bool   directionInit = false;
};

// One channel's latch, with the config-change detector.
struct Latch {
    Channel ch;
    int nudgeDir = 0;                      // the way Pre's last call tried to nudge: +1 up, -1 down, 0 not
    const hi::dsp::TuningTable* prevTable = nullptr;

    void beginCall(const Settings& s);
    float processPre(float yRel);
    float processPost(float yRel);
    // The threshold the latch leaves step `latched` past, upward (dir > 0) or downward, in steps.
    double threshold(int latched, int dir) const;
    // The allowed step the latch takes as nearest `volts` on a seed or a jump.
    int nearest(float volts) const;

private:
    Settings settings;
    linear::Config qc;
    float hysteresisSteps = 0.f;
    double moveSteps = 0.0, jumpSteps = 0.0;
    int holdSamples = 0;
    float voltsPerStep = 1.f / 12.f, nudgeVolts = 0.f, stepTolVolts = 0.f, stepTolSteps = 0.f;

    int trackDirection(double fs);
    int updateLatch(double fs);
};

} // namespace steplatch
