#pragma once
// QuantLatch: PolyQuanta's per-channel quantizer latch and the config-change detector the 16
// channels share, with no Rack dependency so core_tests can drive it. The trajectory goldens in
// tests/golden/ pin its output.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "PolyQuantaCore.hpp"
#include "TuningTable.hpp"

namespace hi { namespace dsp {

// Same definition as rack::clamp(float, float, float) in the Rack SDK's math.hpp, so core code
// computes identical values without including Rack.
inline float clampf(float x, float a, float b) {
    return std::fmax(std::fmin(x, b), a);
}

// The quantizer's view of the published table for one call.
inline QuantConfig quantConfig(const TuningTable& t) {
    QuantConfig qc;
    qc.edo = t.size();
    qc.periodOct = t.periodOct;
    qc.table = &t;
    return qc;
}

// Module settings the latch reads on every call (filled from PolyQuanta members).
struct LatchSettings {
    const TuningTable* table = nullptr;    // the tuning and scale process() acquired; must be set
    int quantRoundMode = 0;                // 0 Directional, 1 Nearest, 2 Up, 3 Down
    float stickinessCents = 5.f;           // hysteresis in cents
    float clipLimit = 10.f;                // Pre nudges stay within +-clipLimit volts
    float sampleRate = 48000.f;            // for the direction tracker's hold time
};

// Direction tracker for Directional Snap (QuantLatch::trackDirection).
constexpr float kDirectionMoveVolts = 1e-5f;  // movement that counts as travel, about 0.012 cents
constexpr float kDirectionHoldSec = 0.01f;    // a direction lasts this long after the input stops moving
constexpr double kDirectionJumpSteps = 0.5;   // a change of more than half a step in one sample is a jump,
constexpr double kDirectionJumpVolts = 1.0 / 24.0;  // or of more than 50 cents, whichever is smaller

// The direction tracker's sizes for a tuning of stepsPerVolt steps per volt at sampleRate.
struct DirectionSizes {
    double moveSteps = 0.0;                // kDirectionMoveVolts, in steps
    double jumpSteps = 0.0;                // kDirectionJumpSteps, or kDirectionJumpVolts in steps when smaller
    int holdSamples = 0;                   // kDirectionHoldSec, in samples
};
inline DirectionSizes directionSizes(double stepsPerVolt, float sampleRate) {
    DirectionSizes d;
    d.moveSteps = (double)kDirectionMoveVolts * stepsPerVolt;
    d.jumpSteps = std::min(kDirectionJumpSteps, kDirectionJumpVolts * stepsPerVolt);
    d.holdSamples = (int)(kDirectionHoldSec * sampleRate);
    return d;
}

// Largest stickiness the latch applies, in cents: 20 cents, or 40% of one step when that is
// smaller. The module's Stickiness menu header shows the same cap.
inline float stickinessCapCents(int N, float periodOct) {
    const float capOfStep = 0.4f * 1200.f * (periodOct / (float)N);
    return capOfStep < 20.f ? capOfStep : 20.f;
}

// Stickiness in steps of a tuning with N steps per periodOct octaves: the setting in cents,
// clamped to 0..stickinessCapCents().
float stickinessSteps(float stickinessCents, int N, float periodOct);

// One update of the Schmitt latch, in steps (fs is the input in fractional steps). The latch
// leaves `latched` once the input passes the midpoint to the next allowed step up or down by
// more than hysteresisSteps, and then goes straight to the allowed step nearest the input.
// Comparisons are strict, so an input parked on a midpoint holds the latched step.
int schmittStep(int latched, double fs, float hysteresisSteps, const QuantConfig& qc);

// Per-channel latch and direction state.
struct QuantChannel {
    int    latchedStep = 0;                // current latched step index
    bool   latchedInit = false;            // false = seed the latch from the input on the next call
    double prevFs = 0.0;                   // previous input in fractional steps, for the jump test
    double directionAnchor = 0.0;          // input, in fractional steps, where the tracker last saw it move
    int    direction = 0;                  // direction of travel: +1 rising, -1 falling, 0 still
    int    stillSamples = 0;               // calls since the input last moved, while it has a direction
    bool   directionInit = false;          // false = anchor the direction tracker on the next call

    // Re-seed the latch and the direction tracker from the input on the next call.
    void reseed() { latchedInit = false; directionInit = false; }
};

// What every channel shares in one process() call, computed once by QuantLatch::beginCall().
struct LatchCall {
    LatchSettings settings;
    QuantConfig qc;                        // the quantizer's view of settings.table
    float hysteresisSteps = 0.f;           // the stickiness in steps (stickinessSteps())
    DirectionSizes direction;              // the direction tracker's sizes for this tuning
    // Pre's nudge: a step in volts, the nudge of 51% of it, and the tolerance that counts as past a
    // step, in volts and in steps
    float voltsPerStep = 1.f / 12.f;
    float nudgeVolts = 0.f;
    float stepTolVolts = 0.f;
    float stepTolSteps = 0.f;
};

// The 16 channel latches, the config-change detector they share, and what they share in one call.
struct QuantLatch {
    QuantChannel ch[16];

    // The table at the detector's last run
    const TuningTable* prevTable = nullptr;

    // Runs once per process() call before any channel: computes what the channels share from `s`, and
    // runs the config-change detector. When the table differs from the last call's, as after any change
    // to the tuning, root or scale, the detector records it and resets every channel's latch, so each
    // latch re-seeds from its input on its next call. Comparing pointers is safe with TablePublisher:
    // it never frees the table process() last acquired, so a new table can't take its address.
    void beginCall(const LatchSettings& s);

    // Channel c isn't quantized this call: its latch and direction re-seed from the input when it
    // is quantized again.
    void release(int c) { ch[c].reseed(); }

    // Updates channel c's direction of travel from its input fs, in fractional steps, and returns it:
    // +1 rising, -1 falling, 0 still. The direction is set once the input has moved more than
    // sizes.moveSteps from where the tracker last saw it move, and kept until the input moves that far
    // the other way or stays put for sizes.holdSamples. A change in one call of more than
    // sizes.jumpSteps is a jump, not travel, and clears the direction.
    int trackDirection(int c, double fs, const DirectionSizes& sizes);

    // Pre position (quantize, then slew): returns channel c's quantized relative volts. The
    // latch picks the step, then Up, Down and Directional nudge the output and re-snap it.
    float processPre(int c, float yRel);
    // Post position (slew, then quantize): returns channel c's quantized relative volts. The
    // latch picks the step, then Up, Down and Directional may play its allowed neighbour.
    float processPost(int c, float yRel);

private:
    LatchCall call;                        // set by beginCall()

    // Seeds channel c's latch after a reset, then runs schmittStep(); returns the latched step, which
    // is always in the scale, since a table's scale always has a note.
    int updateLatch(int c, double fs);
};

}} // namespace hi::dsp
