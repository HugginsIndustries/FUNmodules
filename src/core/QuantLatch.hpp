#pragma once
// QuantLatch: PolyQuanta's per-channel quantizer latch, in cents against the tuning table's notes, and
// the config-change detector the 16 channels share, with no Rack dependency so core_tests can drive it.
// The trajectory goldens in tests/golden/ pin its output.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "PolyQuantaCore.hpp"
#include "TuningTable.hpp"

namespace hi { namespace dsp {

// Module settings the latch reads on every call (filled from PolyQuanta members).
struct LatchSettings {
    const TuningTable* table = nullptr;    // the tuning and scale process() acquired; must be set
    int quantRoundMode = 0;                // 0 Directional, 1 Nearest, 2 Up, 3 Down
    float stickinessCents = 5.f;           // hysteresis in cents
    // The range window: the Range stage's limit, +-clipLimit volts, moved by the Range offset in volts. Pre's
    // neighbours stay within it, moved further by the channel's period shift.
    float clipLimit = 10.f;
    float rangeOffset = 0.f;
    float sampleRate = 48000.f;            // for the direction tracker's hold time
};

// Direction tracker for Directional Snap (QuantLatch::trackDirection).
constexpr float kDirectionMoveVolts = 1e-5f;  // movement that counts as travel, about 0.012 cents
constexpr float kDirectionHoldSec = 0.01f;    // a direction lasts this long after the input stops moving
constexpr double kDirectionJumpSteps = 0.5;   // a change of more than half a step in one sample is a jump,
constexpr double kDirectionJumpVolts = 1.0 / 24.0;  // or of more than 50 cents, whichever is smaller

// The direction tracker's sizes, in cents, for a tuning whose average step is stepCents (its period over its
// note count, which is its step in an equal tuning) at sampleRate.
struct DirectionSizes {
    double moveCents = 0.0;                // kDirectionMoveVolts, in cents
    double jumpCents = 0.0;                // kDirectionJumpSteps of a step, or kDirectionJumpVolts in cents when smaller
    int holdSamples = 0;                   // kDirectionHoldSec, in samples
};
inline DirectionSizes directionSizes(double stepCents, float sampleRate) {
    DirectionSizes d;
    d.moveCents = (double)kDirectionMoveVolts * 1200.0;
    d.jumpCents = std::min(kDirectionJumpSteps * stepCents, kDirectionJumpVolts * 1200.0);
    d.holdSamples = (int)(kDirectionHoldSec * sampleRate);
    return d;
}

// One update of the Schmitt latch for an input of `volts`, in cents (volts * 1200, exact in double).
// The latch leaves `latched` once the input passes the midpoint to the next allowed note up or down
// (the table's midUp and midDn) by more than the stickiness, and then goes straight to the allowed note
// nearest the input. The stickiness is stickinessCents, at least 0, clamped at each boundary to the most
// it holds (the table's maxStickUp and maxStickDn). Comparisons are strict, so an input parked on a
// threshold holds the latched note, and so does an input on the midpoint itself (onMidpoint in
// TuningTable.hpp).
TableNote schmittStep(TableNote latched, float volts, double stickinessCents, const TuningTable& t);

// Per-channel latch and direction state.
struct QuantChannel {
    TableNote latched;                     // the latched note, an entry and its period
    bool   latchedInit = false;            // false = seed the latch from the input on the next call
    double prevCents = 0.0;                // previous input in cents, for the jump test
    double directionAnchor = 0.0;          // input, in cents, where the tracker last saw it move
    int    direction = 0;                  // direction of travel: +1 rising, -1 falling, 0 still
    int    stillSamples = 0;               // calls since the input last moved, while it has a direction
    bool   directionInit = false;          // false = anchor the direction tracker on the next call

    // Re-seed the latch and the direction tracker from the input on the next call.
    void reseed() { latchedInit = false; directionInit = false; }
};

// What every channel shares in one process() call, computed once by QuantLatch::beginCall().
struct LatchCall {
    LatchSettings settings;
    double stickinessCents = 0.0;          // the setting, at least 0; schmittStep() clamps it at each boundary
    DirectionSizes direction;              // the direction tracker's sizes for this tuning
    // Pre's round modes: the table's average step in volts (its period over its note count, a step in an
    // equal tuning), how far past the latched note, in those steps, Up and Down count as past it, and the
    // notes within the range window, before a channel's period shift moves them
    float voltsPerStep = 1.f / 12.f;
    float stepTolSteps = 0.f;
    NoteBounds bounds;
};

// The 16 channel latches, the config-change detector they share, and what they share in one call.
struct QuantLatch {
    QuantChannel ch[16];

    // The table at the detector's last run, and the range window call.bounds was found for
    const TuningTable* prevTable = nullptr;
    float boundsLimit = -1.f;
    float boundsOffset = 0.f;

    // Runs once per process() call before any channel: computes what the channels share from `s`, and
    // runs the config-change detector. When the table differs from the last call's, as after any change
    // to the tuning, root or scale, the detector records it and resets every channel's latch, so each
    // latch re-seeds from its input on its next call. Comparing pointers is safe with TablePublisher:
    // it never frees the table process() last acquired, so a new table can't take its address.
    void beginCall(const LatchSettings& s);

    // Channel c isn't quantized this call: its latch and direction re-seed from the input when it
    // is quantized again.
    void release(int c) { ch[c].reseed(); }

    // Updates channel c's direction of travel from its input, in cents, and returns it: +1 rising,
    // -1 falling, 0 still. The direction is set once the input has moved more than sizes.moveCents from
    // where the tracker last saw it move, and kept until the input moves that far the other way or stays
    // put for sizes.holdSamples. A change in one call of more than sizes.jumpCents is a jump, not travel,
    // and clears the direction.
    int trackDirection(int c, double cents, const DirectionSizes& sizes);

    // Pre position (quantize, then slew): returns the note channel c plays for an input of `volts`, its
    // pitch after the Range offset and its period shift. The latch picks the note, then Up, Down and
    // Directional may play its allowed neighbour, within the range window moved by periodShift periods.
    float processPre(int c, float volts, int periodShift);
    // Post position (slew, then quantize): returns the note channel c plays for an input of `volts`. The
    // latch picks the note, then Up, Down and Directional may play its allowed neighbour.
    float processPost(int c, float volts);


private:
    LatchCall call;                        // set by beginCall()

    // Seeds channel c's latch after a reset, then runs schmittStep(); returns the latched note, which
    // is always in the scale, since a table's scale always has a note.
    TableNote updateLatch(int c, float volts);
};

}} // namespace hi::dsp
