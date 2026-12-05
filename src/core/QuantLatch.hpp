#pragma once
// QuantLatch: the per-channel quantizer latch, moved verbatim out of PolyQuanta::process()
// so core_tests can drive it headlessly (no Rack dependency). Output is unchanged, known bugs
// included; tests/golden/latch_scenarios.hpp describes them, and the trajectory goldens next to
// it pin that output.
#include <cmath>
#include <cstdint>
#include <vector>
#include "PolyQuantaCore.hpp"

namespace hi { namespace dsp {

// Same definition as rack::clamp(float, float, float) in the Rack SDK's math.hpp, so the
// moved code computes identical values without including Rack.
inline float clampf(float x, float a, float b) {
    return std::fmax(std::fmin(x, b), a);
}

// Build the QuantConfig for the module's tuning, root and scale (verbatim from
// PolyQuanta::quantizeToScale(); the Pre and Post blocks built the same config inline).
// Inline on purpose: the moved Pre/Post code must see the config built in place, as it was
// in process(). Out of line, GCC's -funsafe-math reciprocal pass turns Post's divisions by
// N into one reciprocal and changes some outputs by 1 ulp.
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
};

// Per-channel latch state (formerly PolyQuanta::prevYRel[], lastFs[], lastDir[],
// latchedStep[] and latchedInit[]).
struct QuantChannel {
    float  prevYRel = 0.f;                 // previous relative voltage for directional snap
    double lastFs = 0.0;                   // last fractional step position (Pre Directional)
    int    lastDir = 0;                    // last movement direction: -1 down, 0 hold, +1 up
    int    latchedStep = 0;                // current latched step index
    bool   latchedInit = false;            // false = seed the latch from the input on the next call
};

// The 16 channel latches and the config-change detector they share. The detector runs on
// every quantized call and resets all 16 latches when it fires. prevUseCustomScale is never
// assigned, so with useCustomScale on it fires on every call and stickiness has no effect.
struct QuantLatch {
    QuantChannel ch[16];

    // Previous quantizer configuration (formerly PolyQuanta::prevRootNote ... prevUseCustomScale)
    int prevRootNote = -999;               // previous root note setting
    int prevScaleIndex = -999;             // previous scale selection index
    int prevEdo = -999;                    // previous EDO division count
    int prevTetSteps = -999;               // previous TET step count
    float prevTetPeriodOct = -999.f;       // previous TET period size
    int prevTuningMode = -999;             // previous tuning system mode
    bool prevUseCustomScale = false;       // previous custom scale usage flag

    // Pre position (quantize, then slew): returns channel c's quantized relative volts.
    float processPre(int c, float yRel, const LatchSettings& s);
    // Post position (slew, then quantize): returns channel c's quantized relative volts.
    float processPost(int c, float yRel, const LatchSettings& s);
};

}} // namespace hi::dsp
