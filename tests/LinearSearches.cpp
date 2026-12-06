// The quantizer's linear step searches before the tuning tables, kept as the differential tests'
// reference; see LinearSearches.hpp.
#include "LinearSearches.hpp"
#include <cmath>
#include <limits>

namespace linear {
// FIX: robust modulo for negatives (pitch-class math)
static inline int _modWrap(int x, int m) {
  int r = x % m;
  return (r < 0) ? r + m : r;
}

// The mask rule, which every lookup reads and every writer in ScaleMask.hpp stores: a mask is
// root-relative, so entry i allows the step i steps above the root, in every period. A mask whose
// length isn't the step count allows every step.
static inline bool _isAllowedStepRootRel(int step, const Config& qc) {
  const int edo = (qc.edo > 0 ? qc.edo : 12);
  const int rootShift = qc.root; // Always follow selected root for custom masks
  const int pcRel = _modWrap(step - rootShift, edo);
  
  // Always use custom mask path (unified scale selection)
  if (qc.customMaskGeneric && qc.customMaskLen == edo) return qc.customMaskGeneric[pcRel] != 0;
  return true; // no custom mask set ⇒ chromatic
}

// FIX: strictly choose nearest ALLOWED degree (never chromatic)
static int _nearestAllowedStepRoot(int sGuess, float fs, const Config& qc) {
  if (_isAllowedStepRootRel(sGuess, qc)) return sGuess;
  const int maxScan = (qc.edo > 0 ? qc.edo : 12) + 1;
  int best = sGuess; float bestDist = std::numeric_limits<float>::infinity();
  for (int d = 1; d <= maxScan; ++d) {
    int up = sGuess + d, dn = sGuess - d;
    if (_isAllowedStepRootRel(up, qc)) { float du = fabsf((float)up - fs); if (du < bestDist) { bestDist = du; best = up; } }
    if (_isAllowedStepRootRel(dn, qc)) { float dd = fabsf(fs - (float)dn); if (dd < bestDist) { bestDist = dd; best = dn; } }
    if (bestDist == 0.f) break;
  }
  return best;
}

// (Verbatim moved from PolyQuanta.cpp; formatting and logic preserved)
float snapEDO(float volts, const Config& qc, float boundLimit, bool boundToLimit) {
    const int edo = qc.edo;
    const float periodSize = qc.periodOct; // Typically 1.f (octave) but can differ.

    // Convert volts to a step index; the mask handles the root.
    const float stepsPerVolt = (float)edo / periodSize; // number of EDO steps per volt span
    float rawSteps = volts * stepsPerVolt;
    int baseStep = (int)std::round(rawSteps); // halves round away from zero
    // FIX: nearest ALLOWED step (root-relative), then feed hysteresis
    int quantStep = _nearestAllowedStepRoot(baseStep, rawSteps, qc);

    // Bound quantized step within a symmetric range if requested.
    if (boundToLimit) {
        // Compute min/max step that map inside ±boundLimit volts.
        int maxStep = (int)std::floor(boundLimit * stepsPerVolt);
        int minStep = -maxStep;
        if (quantStep > maxStep) {
            bool found = false;
            for (int step = maxStep; step >= minStep; --step) {
                if (_isAllowedStepRootRel(step, qc)) { quantStep = step; found = true; break; }
            }
            if (!found) quantStep = maxStep; // fallback: behave like legacy clamp
        } else if (quantStep < minStep) {
            bool found = false;
            for (int step = minStep; step <= maxStep; ++step) {
                if (_isAllowedStepRootRel(step, qc)) { quantStep = step; found = true; break; }
            }
            if (!found) quantStep = minStep; // fallback: behave like legacy clamp
        }
    }

    // Map steps back to volts, accounting for period size; the pitch stays absolute.
    float snapped = (float)quantStep / stepsPerVolt;
    return snapped;
}
// Return whether pitch-class step s is allowed under qc (root/mask aware)
bool isAllowedStep(int s, const Config& qc) {
    int N = (qc.edo <= 0) ? 12 : qc.edo; 
    if (N <= 0) return true; 
    
    int root = qc.root % N; 
    if (root < 0) root += N;
    
    int pc = s % N; 
    if (pc < 0) pc += N;
    
    int idxBit = (pc - root) % N; 
    if (idxBit < 0) idxBit += N;
    
    // Always use custom mask path (unified scale selection)
    if (!qc.customMaskGeneric || qc.customMaskLen < N) {
        return true; // no custom mask set ⇒ chromatic
    }
    return qc.customMaskGeneric[idxBit] != 0;
}
int nextAllowedStep(int start, int dir, const Config& qc) {
    int N = (qc.edo <= 0) ? 12 : qc.edo; if (N <= 0) return start; if (dir == 0) return start; // invalid dir
    for (int k = 1; k <= N; ++k) {
        int s = start + dir * k;
        if (isAllowedStep(s, qc)) return s;
    }
    return start;
}
int nearestAllowedStep(int sGuess, float fs, const Config& qc) {
    int N = (qc.edo <= 0) ? 12 : qc.edo; if (N <= 0) return 0; int s0 = (int)std::round(fs); int best = s0; float bestDist = 1e9f;
    for (int d = 0; d <= N; ++d) {
        int c1 = s0 + d, c2 = s0 - d; if (isAllowedStep(c1, qc)) { float dist = std::fabs(fs - (float)c1); if (dist < bestDist) { bestDist = dist; best = c1; if (d == 0) break; } }
        // On exact ties the first candidate (upward search) remains best.
        if (d > 0 && isAllowedStep(c2, qc)) { float dist = std::fabs(fs - (float)c2); if (dist < bestDist) { bestDist = dist; best = c2; } }
        if (bestDist < 1e-6f) break;
    }
    return best;
}

} // namespace linear
