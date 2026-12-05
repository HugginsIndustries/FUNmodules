#pragma once
// QuantLatch: PolyQuanta's per-channel quantizer latch and the config-change detector the 16
// channels share, with no Rack dependency so core_tests can drive it. The trajectory goldens in
// tests/golden/ pin its output.
#include <cmath>
#include <cstdint>
#include <vector>
#include "PolyQuantaCore.hpp"

namespace hi { namespace dsp {

// Same definition as rack::clamp(float, float, float) in the Rack SDK's math.hpp, so core code
// computes identical values without including Rack.
inline float clampf(float x, float a, float b) {
    return std::fmax(std::fmin(x, b), a);
}

// Build the QuantConfig for the module's tuning, root and scale; the latch, quantizeToScale()
// and the status line all use it. Inline on purpose: out of line, GCC's -funsafe-math
// reciprocal pass turns Post's divisions by N into one reciprocal and changes some outputs by
// 1 ulp.
inline QuantConfig makeQuantConfig(int tuningMode, int edo, int tetSteps, float tetPeriodOct,
                                   int rootNote, bool useCustomScale, int scaleIndex,
                                   const std::vector<uint8_t>& customMaskGeneric) {
    // Configure quantizer with current module settings
    hi::dsp::QuantConfig qc;
    
    // Set up tuning system parameters
    if (tuningMode == 0) {
        // EDO (Equal Division of Octave) mode
        qc.edo = (edo <= 0) ? 12 : edo;      // Use 12-EDO as fallback for invalid values
        qc.periodOct = 1.f;                  // Octave period (1.0 = 2:1 frequency ratio)
    } else {
        // TET (Equal Temperament) mode - non-octave repeating systems
        qc.edo = tetSteps > 0 ? tetSteps : 9;                                    // Use 9 steps as fallback
        qc.periodOct = (tetPeriodOct > 0.f) ? tetPeriodOct : std::log2(3.f/2.f); // Use perfect fifth as fallback
    }
    
    // Configure scale and root settings
    qc.root = rootNote;                      // Current root note (scale degree 0)
    qc.useCustom = useCustomScale;           // Use custom mask vs. preset scales
    qc.customFollowsRoot = true;             // Custom scales always follow root transposition
    qc.scaleIndex = scaleIndex;              // Preset scale selection index
    // Handle custom masks for all EDO sizes using unified vector system
    if (qc.useCustom) {
        // Validate mask size matches current EDO
        if ((int)customMaskGeneric.size() == qc.edo) {
            qc.customMaskGeneric = customMaskGeneric.data();    // Provide mask data pointer
            qc.customMaskLen = (int)customMaskGeneric.size();   // Set mask length
        } else {
            // Invalid or missing mask - disable custom scale
            qc.customMaskGeneric = nullptr;                     // No mask data
            qc.customMaskLen = 0;                               // Zero length
        }
    }
    
    return qc;
}

// Module settings the latch reads on every call (filled from PolyQuanta members).
struct LatchSettings {
    int tuningMode = 0;                    // 0 = EDO, 1 = TET
    int edo = 12;                          // EDO divisions
    int tetSteps = 9;                      // TET steps per period
    float tetPeriodOct = 0.f;              // TET period in octaves (<= 0 falls back to log2 1.5)
    int rootNote = 0;                      // root step
    int scaleIndex = 0;                    // preset scale index (change detector only)
    bool useCustomScale = true;            // use customMaskGeneric
    const std::vector<uint8_t>* customMaskGeneric = nullptr; // root-relative mask; must be set
    int quantRoundMode = 0;                // 0 Directional, 1 Nearest, 2 Up, 3 Down
    float stickinessCents = 5.f;           // hysteresis in cents
    float clipLimit = 10.f;                // Pre nudges stay within +-clipLimit volts
    uint32_t scaleRevision = 0;            // bumped whenever the scale changes, mask edits included
    float sampleRate = 48000.f;            // for the direction tracker's hold time
};

// Direction tracker for Directional Snap (QuantLatch::trackDirection).
constexpr float kDirectionMoveVolts = 1e-5f;  // movement that counts as travel, about 0.012 cents
constexpr float kDirectionHoldSec = 0.01f;    // a direction lasts this long after the input stops moving
constexpr double kDirectionJumpSteps = 0.5;   // a change of more than half a step in one sample is a jump,
constexpr double kDirectionJumpVolts = 1.0 / 24.0;  // or of more than 50 cents, whichever is smaller

// Largest stickiness the latch applies, in cents: 20 cents, or 40% of one step when that is
// smaller. The module's status line shows the same cap.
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

// The 16 channel latches and the config-change detector they share.
struct QuantLatch {
    QuantChannel ch[16];

    // Configuration at the detector's last run
    int prevRootNote = -999;               // previous root note setting
    int prevScaleIndex = -999;             // previous scale selection index
    int prevEdo = -999;                    // previous EDO division count
    int prevTetSteps = -999;               // previous TET step count
    float prevTetPeriodOct = -999.f;       // previous TET period size
    int prevTuningMode = -999;             // previous tuning system mode
    bool prevUseCustomScale = false;       // previous custom scale usage flag
    uint32_t prevScaleRevision = 0;        // previous scale revision

    // Config-change detector, run once per process() call before any channel: when the tuning,
    // root, scale or scale revision differs from the last call, records it and resets every
    // channel's latch, so each latch re-seeds from its input on its next call.
    void checkConfig(const LatchSettings& s);

    // Channel c isn't quantized this call: its latch and direction re-seed from the input when it
    // is quantized again.
    void release(int c) { ch[c].reseed(); }

    // Updates channel c's direction of travel from its input fs, in fractional steps of a tuning
    // with stepsPerVolt steps per volt, and returns it: +1 rising, -1 falling, 0 still. The
    // direction is set once the input has moved more than kDirectionMoveVolts from where the
    // tracker last saw it move, and kept until the input moves that far the other way or stays
    // put for kDirectionHoldSec. A change in one call of more than kDirectionJumpSteps or
    // kDirectionJumpVolts, whichever is smaller, is a jump, not travel, and clears the direction.
    int trackDirection(int c, double fs, double stepsPerVolt, float sampleRate);

    // Pre position (quantize, then slew): returns channel c's quantized relative volts. The
    // latch picks the step, then Up, Down and Directional nudge the output and re-snap it.
    float processPre(int c, float yRel, const LatchSettings& s);
    // Post position (slew, then quantize): returns channel c's quantized relative volts. The
    // latch picks the step, then Up, Down and Directional may play its allowed neighbour.
    float processPost(int c, float yRel, const LatchSettings& s);

private:
    // Seeds channel c's latch after a reset, re-seeds a step outside the scale, then runs
    // schmittStep(); returns the latched step.
    int updateLatch(int c, double fs, float stickinessCents, const QuantConfig& qc);
};

}} // namespace hi::dsp
