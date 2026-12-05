// Per-channel quantizer latch, moved verbatim from PolyQuanta::process(); output unchanged,
// known bugs included (tests/golden/latch_scenarios.hpp). Pre was PolyQuanta.cpp:2535-2694 and
// Post 2743-2854 at db0f7e7. Only names changed: module members are LatchSettings fields
// (s.*), the per-channel arrays are QuantChannel fields (ch[c].*), the inline QuantConfig
// builds are makeQuantConfig(), rack::clamp is clampf, and the Pre nudges call snapEDO()
// with the same config PolyQuanta::quantizeToScale() built.
#include "QuantLatch.hpp"
#include <algorithm>

namespace hi { namespace dsp {

// Pre position (Quantize -> Mix Strength -> Slew): latch and nudges for channel c.
float QuantLatch::processPre(int c, float yRel, const LatchSettings& s) {
    float yQRel = yRel;                                    // Will hold quantized relative volts
    // ───────────────────────────────────────────────────────────────────────────────────
    // Core Quantizer Configuration: Setup Scale and Tuning Parameters
    // ───────────────────────────────────────────────────────────────────────────────────
    // Quantizer config from the module's tuning, root and scale (same fields as before,
    // now built by makeQuantConfig)
    hi::dsp::QuantConfig qc = makeQuantConfig(s.tuningMode, s.edo, s.tetSteps, s.tetPeriodOct,
                                              s.rootNote, s.useCustomScale, s.scaleIndex,
                                              *s.customMaskGeneric);
    
    // Detect quantizer configuration changes and reset latched state
    bool cfgChanged = (prevRootNote != s.rootNote || prevScaleIndex != s.scaleIndex || 
                      prevEdo != qc.edo || prevTetSteps != s.tetSteps || 
                      prevTetPeriodOct != qc.periodOct || prevTuningMode != s.tuningMode || 
                      prevUseCustomScale != s.useCustomScale); 
    if (cfgChanged) { 
        for (int k = 0; k < 16; ++k) ch[k].latchedInit = false; // Reset all channels
        prevRootNote = s.rootNote; prevScaleIndex = s.scaleIndex; prevEdo = qc.edo; 
        prevTetSteps = s.tetSteps; prevTetPeriodOct = qc.periodOct; prevTuningMode = s.tuningMode; 
    }
    
    // ───────────────────────────────────────────────────────────────────────────────────
    // Step Calculation and Latched State Initialization
    // ───────────────────────────────────────────────────────────────────────────────────
    int N = qc.edo; 
    float period = qc.periodOct;
    double fs = (double)yRel * (double)N / (double)period; // Convert voltage to fractional steps
    
    if (!ch[c].latchedInit) {
        ch[c].latchedStep = hi::dsp::nearestAllowedStep((int)std::round(fs), (float)fs, qc);
        ch[c].lastFs = fs;                                // Seed direction state with current fs
        ch[c].lastDir = 0;                                // Start neutral so peaks don't mis-set direction
        ch[c].latchedInit = true;
    }
    
    // ───────────────────────────────────────────────────────────────────────────────────
    // Directional Snap: Hysteresis-Based Quantization with Direction Memory
    // ───────────────────────────────────────────────────────────────────────────────────
    int baseStep = (int)std::round(fs);                // Default for non-directional modes
    int dir = 0;                                       // Direction state for Directional Snap
    
    if (s.quantRoundMode == 0) {                         // Directional Snap mode
        float Hc = clampf(s.stickinessCents, 0.f, 20.f); // Hysteresis in cents
        const float maxAllowed = 0.4f * 1200.f * (period / (float)N); // Maximum reasonable hysteresis
        if (Hc > maxAllowed) Hc = maxAllowed;          // Clamp to reasonable range
        float Hs = (Hc * (float)N) / 1200.0f;         // Convert cents to steps
        float Hd = std::max(0.75f * Hs, 0.02f);       // Widen direction hysteresis slightly
        double d = fs - ch[c].lastFs;                     // Calculate step delta
        dir = ch[c].lastDir;                              // Get previous direction
        if (d > +Hd) dir = +1;                        // Moving up beyond hysteresis
        else if (d < -Hd) dir = -1;                   // Moving down beyond hysteresis
        // else: stay in current direction (hysteresis)
        
        if (dir > 0)      baseStep = (int)std::ceil(fs);  // Round up when moving up
        else if (dir < 0) baseStep = (int)std::floor(fs); // Round down when moving down
        else              baseStep = ch[c].latchedStep;       // Hold candidate at peak/valley
        ch[c].lastDir = dir;                              // Update direction state
        ch[c].lastFs = fs;                                // Update position state
    }
    
    // Ensure latched step is valid in current scale
    if (!hi::dsp::isAllowedStep(ch[c].latchedStep, qc)) { 
        ch[c].latchedStep = hi::dsp::nearestAllowedStep(ch[c].latchedStep, (float)fs, qc); 
    }
    
    // ───────────────────────────────────────────────────────────────────────────────────
    // Target Step Selection: Directional vs Standard Quantization
    // ───────────────────────────────────────────────────────────────────────────────────
    int targetStep;
    if (s.quantRoundMode == 0) {                         // Directional Snap mode
        int candidate = ch[c].latchedStep;                // Start with current latched step
        if (dir > 0)      
            candidate = hi::dsp::nextAllowedStep(ch[c].latchedStep, +1, qc); // Move to next higher allowed step
        else if (dir < 0) 
            candidate = hi::dsp::nextAllowedStep(ch[c].latchedStep, -1, qc); // Move to next lower allowed step
        // dir == 0: hold candidate at current latched step
        targetStep = candidate;
    } else {
        // Standard quantization modes: nearest, up, down
        targetStep = hi::dsp::nearestAllowedStep(baseStep, (float)fs, qc);
    }
    // ───────────────────────────────────────────────────────────────────────────────────
    // Schmitt Latch Logic: Center-Anchored Hysteresis for Stable Quantization
    // ───────────────────────────────────────────────────────────────────────────────────
    float Hc = clampf(s.stickinessCents, 0.f, 20.f);    // Hysteresis in cents
    float stepCents = 1200.f * (period / (float)N);        // Cents per step in current tuning
    const float maxAllowed = 0.4f * stepCents;             // Maximum reasonable hysteresis (40% of step)
    if (Hc > maxAllowed) Hc = maxAllowed;                  // Clamp to prevent excessive hysteresis
    float Hs = (Hc * (float)N) / 1200.0f;                 // Convert cents to steps
    float d = (float)(fs - (double)ch[c].latchedStep);        // Distance from latched center (in steps)
    float upThresh = +0.5f + Hs;                           // Upper switching threshold
    float downThresh = -0.5f - Hs;                         // Lower switching threshold
    
    // Switch latched step only when crossing thresholds and only by ±1 step
    if (targetStep > ch[c].latchedStep && d > upThresh) 
        ch[c].latchedStep = ch[c].latchedStep + 1;               // Move up one step
    else if (targetStep < ch[c].latchedStep && d < downThresh) 
        ch[c].latchedStep = ch[c].latchedStep - 1;               // Move down one step
    // else: hold at ch[c].latchedStep (within hysteresis zone)
    
    // Convert final latched step back to voltage with scale snapping
    yQRel = hi::dsp::snapEDO((ch[c].latchedStep / (float)N) * period, qc, 10.f, false, 0);
    
    // ───────────────────────────────────────────────────────────────────────────────────
    // Advanced Rounding Mode Processing: Directional Nudging and Scale-Aware Selection
    // ───────────────────────────────────────────────────────────────────────────────────
    if (s.quantRoundMode != 1) {
        // Step-aware rounding: derive the active tuning's volts-per-step so nudges follow the scale grid
        const float rawStepVolts = (N > 0 && period > 0.f)
                                     ? (period / static_cast<float>(N))
                                     : 0.f;
        const float voltsPerStep = (rawStepVolts > 0.f) ? rawStepVolts : (1.f / 12.f);
        const float nudgeVolts = voltsPerStep * 0.51f;          // Match legacy 51% bias, but scale by tuning
        const float stepTolVolts = std::max(1e-5f, voltsPerStep * 1e-3f); // ~0.1% of a step for hysteresis
        const float stepTolSteps = stepTolVolts / voltsPerStep;
        const float diffVolts = yRel - yQRel;
        const float diffSteps = diffVolts / voltsPerStep;
        float prev = ch[c].prevYRel;
        float dir = (yRel > prev + 1e-6f) ? 1.f : (yRel < prev - 1e-6f ? -1.f : 0.f);
        int slopeDir = (dir > 0.f) ? +1 : (dir < 0.f ? -1 : 0);

        // Map quantization mode to DSP rounding mode
        hi::dsp::RoundMode rm = (s.quantRoundMode == 0 ? hi::dsp::RoundMode::Directional :
                                (s.quantRoundMode == 2 ? hi::dsp::RoundMode::Ceil :
                                (s.quantRoundMode == 3 ? hi::dsp::RoundMode::Floor : hi::dsp::RoundMode::Nearest)));
        hi::dsp::RoundPolicy rp{rm};
        (void)hi::dsp::pickRoundingTarget(0, diffSteps, (int)slopeDir, rp);

        // Apply directional nudging based on rounding mode (step thresholds follow tuning scale)
        if (rm == hi::dsp::RoundMode::Directional) {
            if (slopeDir > 0 && diffSteps > 0.f) {
                float nudged = hi::dsp::snapEDO(yQRel + nudgeVolts, qc, s.clipLimit, true, 0);
                if (nudged > yQRel + stepTolVolts) yQRel = nudged;
            } else if (slopeDir < 0 && diffSteps < 0.f) {
                float nudged = hi::dsp::snapEDO(yQRel - nudgeVolts, qc, s.clipLimit, true, 0);
                if (nudged < yQRel - stepTolVolts) yQRel = nudged;
            }
        } else if (rm == hi::dsp::RoundMode::Ceil) {
            if (diffSteps > stepTolSteps) {
                float nudged = hi::dsp::snapEDO(yQRel + nudgeVolts, qc, s.clipLimit, true, 0);
                if (nudged > yQRel + stepTolVolts) yQRel = nudged;
            }
        } else if (rm == hi::dsp::RoundMode::Floor) {
            if (diffSteps < -stepTolSteps) {
                float nudged = hi::dsp::snapEDO(yQRel - nudgeVolts, qc, s.clipLimit, true, 0);
                if (nudged < yQRel - stepTolVolts) yQRel = nudged;
            }
        }
        ch[c].prevYRel = yRel;                                // Update previous value for direction tracking
    } else { 
        ch[c].prevYRel = yRel;                                // Update previous value even when not processing
    }
    return yQRel;
}

// Post position (Slew -> Quantize): latch and scale-aware rounding for channel c.
// The module passes yRel = ySlewed - rangeOffset, the value prevYRel used to store.
float QuantLatch::processPost(int c, float yRel, const LatchSettings& s) {
    // ───────────────────────────────────────────────────────────────────────────────────
    // Post-Mode Quantizer Logic: Operating on Already-Slewed Signal
    // ───────────────────────────────────────────────────────────────────────────────────
    // Quantizer config from the module's tuning, root and scale (same fields as before,
    // now built by makeQuantConfig)
    hi::dsp::QuantConfig qc = makeQuantConfig(s.tuningMode, s.edo, s.tetSteps, s.tetPeriodOct,
                                              s.rootNote, s.useCustomScale, s.scaleIndex,
                                              *s.customMaskGeneric);
    
    // Configuration change detection and state management
    int N = qc.edo; 
    float period = qc.periodOct; 
    bool cfgChanged = (prevRootNote != s.rootNote || prevScaleIndex != s.scaleIndex || 
                      prevEdo != qc.edo || prevTetSteps != s.tetSteps || 
                      prevTetPeriodOct != qc.periodOct || prevTuningMode != s.tuningMode || 
                      prevUseCustomScale != s.useCustomScale); 
    if (cfgChanged) { 
        for (int k = 0; k < 16; ++k) ch[k].latchedInit = false; // Reset all channels
        prevRootNote = s.rootNote; prevScaleIndex = s.scaleIndex; prevEdo = qc.edo; 
        prevTetSteps = s.tetSteps; prevTetPeriodOct = qc.periodOct; prevTuningMode = s.tuningMode; 
    }
    
    // Step calculation and latched state initialization
    float fs = yRel * (float)N / period;                   // Convert voltage to fractional steps
    if (!ch[c].latchedInit) { 
        ch[c].latchedStep = hi::dsp::nearestAllowedStep((int)std::round(fs), fs, qc); 
        ch[c].latchedInit = true; 
    } 
    if (!hi::dsp::isAllowedStep(ch[c].latchedStep, qc)) { 
        ch[c].latchedStep = hi::dsp::nearestAllowedStep(ch[c].latchedStep, fs, qc); 
    }
    // Hysteresis-based Schmitt latch for stable quantization
    float dV = period / (float)N;                          // Voltage per step
    float stepCents = 1200.f * dV;                         // Cents per step
    float Hc = clampf(s.stickinessCents, 0.f, 20.f);    // Clamp hysteresis to reasonable range
    float maxAllowed = 0.4f * stepCents;                   // Maximum hysteresis (40% of step size)
    if (Hc > maxAllowed) Hc = maxAllowed;                  // Prevent excessive hysteresis
    float H_V = Hc / 1200.f;                               // Convert cents to voltage
    
    // Calculate adjacent allowed steps for hysteresis boundaries
    int upStep = hi::dsp::nextAllowedStep(ch[c].latchedStep, +1, qc);
    int dnStep = hi::dsp::nextAllowedStep(ch[c].latchedStep, -1, qc);
    float center = (ch[c].latchedStep / (float)N) * period;   // Current step voltage
    float vUp = (upStep / (float)N) * period;              // Next step up voltage
    
    // Compute hysteresis thresholds around current step
    hi::dsp::HystSpec hs{ (vUp - center) * 2.f, H_V };
    auto th = hi::dsp::computeHysteresis(center, hs);
    float T_up = th.up;                                    // Upper threshold
    float T_down = th.down;                                // Lower threshold
    
    // Apply Schmitt latch logic for step transitions
    if (yRel >= T_up && upStep != ch[c].latchedStep) 
        ch[c].latchedStep = upStep;
    else if (yRel <= T_down && dnStep != ch[c].latchedStep) 
        ch[c].latchedStep = dnStep;
    
    // Snap to exact quantized voltage for current latched step
    float yqRel = hi::dsp::snapEDO((ch[c].latchedStep / (float)N) * period, qc, 10.f, false, 0);
    // Advanced rounding modes for fine-tuned quantization behavior
    if (s.quantRoundMode != 1) { 
        float rawSemi = yRel * 12.f;                           // Raw signal in semitones
        float snappedSemi = yqRel * 12.f;                      // Quantized signal in semitones
        float diff = rawSemi - snappedSemi;                    // Difference for rounding decisions
        float prev = ch[c].prevYRel;                              // Previous voltage for direction detection
        float dir = (yRel > prev + 1e-6f) ? 1.f : (yRel < prev - 1e-6f ? -1.f : 0.f);
        int slopeDir = (dir > 0.f) ? +1 : (dir < 0.f ? -1 : 0); // Direction: +1=up, -1=down, 0=static
        
        // Map quantRoundMode to DSP rounding mode
        hi::dsp::RoundMode rm = (s.quantRoundMode == 0 ? hi::dsp::RoundMode::Directional : 
                               (s.quantRoundMode == 2 ? hi::dsp::RoundMode::Ceil : 
                               (s.quantRoundMode == 3 ? hi::dsp::RoundMode::Floor : 
                                                     hi::dsp::RoundMode::Nearest)));
        hi::dsp::RoundPolicy rp{rm};
        float posWithin = diff;
        (void)hi::dsp::pickRoundingTarget(0, posWithin, slopeDir, rp); 
        
        // Scale-aware directional selection (replaces chromatic nudging)
        if (rm == hi::dsp::RoundMode::Directional && std::fabs(diff) > 1e-5f) { 
            int targetStep = (slopeDir > 0) ? hi::dsp::nextAllowedStep(ch[c].latchedStep, +1, qc) : 
                                             hi::dsp::nextAllowedStep(ch[c].latchedStep, -1, qc); 
            if (targetStep != ch[c].latchedStep) { 
                float targetV = (targetStep / (float)N) * period; 
                yqRel = targetV; 
            } 
        } else if (rm == hi::dsp::RoundMode::Ceil && diff > 1e-5f) { 
            int targetStep = hi::dsp::nextAllowedStep(ch[c].latchedStep, +1, qc); 
            if (targetStep != ch[c].latchedStep) { 
                float targetV = (targetStep / (float)N) * period; 
                yqRel = targetV; 
            } 
        } else if (rm == hi::dsp::RoundMode::Floor && diff < -1e-5f) { 
            int targetStep = hi::dsp::nextAllowedStep(ch[c].latchedStep, -1, qc); 
            if (targetStep != ch[c].latchedStep) { 
                float targetV = (targetStep / (float)N) * period; 
                yqRel = targetV; 
            } 
        }
        ch[c].prevYRel = yRel;                 // Track pre-quant slew for direction
    } else {
        ch[c].prevYRel = yRel;                 // Standard nearest mode tracking
    }
    return yqRel;
}

}} // namespace hi::dsp
