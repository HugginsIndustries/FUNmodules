#pragma once
// KnobMaps: the Global slew knob's attenuverter gain, the Global offset knob's Range offset, and the Randomize time
// knob's taper and clock ratios, which the engine, the module's randomize timing and the knobs' displays read the same
// way, so a knob shows what plays. No Rack dependency, so core_tests checks them; inline, so the engine and process()
// compile them in place.
#include <algorithm>
#include <cmath>
#include "PolyQuantaCore.hpp"

namespace hi { namespace dsp {

// The Global slew knob in Attenuverter mode: a gain from -10 at 0 to 10 at 1, so unity is at 0.55.
namespace attenuverter {
// The knob's unity position, which gainToRaw(1) gives.
static constexpr float kUnityRaw = 0.55f;
// Unity is exactly 1, so at its default the attenuverter passes the input unchanged on every build. 0.55 has no exact
// float, so -10 + 20 × 0.55f is 1 only when the product rounds before the sum: a build that fuses them into one
// multiply-add, as Apple Silicon's and GCC's at -march=x86-64-v3 do, gives 1 + 2^-22, and under
// -funsafe-math-optimizations the compiler can rewrite another arrangement of the sum back into that one.
inline float rawToGain(float raw) {
    raw = clamp(raw, 0.f, 1.f);
    if (raw == kUnityRaw) return 1.f;
    return -10.f + 20.f * raw;
}
inline float gainToRaw(float g) {
    float r = (g + 10.f) / 20.f;
    return clamp(r, 0.f, 1.f);
}
} // namespace attenuverter

// The Range offset a Global offset knob in Range offset mode plays: its volts, limited to ±5 V.
inline float rangeOffsetVolts(float knob) { return clamp(knob, -5.f, 5.f); }

// The Randomize time knob: in free mode a log scale from 1 ms at 0 to 10000 s at 1, and in sync mode 127 clock ratios,
// ÷64 through ÷2 from 0, 1× in the middle, and ×2 through ×64 up to 1.
namespace rndtime {
inline float rawToSec(float r) {
    const float mn = 0.001f, mx = 10000.f;
    float lmn = std::log10(mn), lmx = std::log10(mx);
    float lx = lmn + clamp(r, 0.f, 1.f) * (lmx - lmn);
    return std::pow(10.f, lx);
}
inline float secToRaw(float s) {
    const float mn = 0.001f, mx = 10000.f;
    s = clamp(s, mn, mx);
    float lmn = std::log10(mn), lmx = std::log10(mx);
    return (std::log10(s) - lmn) / (lmx - lmn);
}
const int kMaxFactor = 64;                         // the largest division and multiplication
const int kUnity = kMaxFactor - 1;                 // 1×'s index; ÷64 is at 0 and ×64 at 2 * kUnity
struct Ratio { int divide, multiply; };            // one of them is 1
inline int indexOf(float raw) { return (int)std::lround(clamp(raw, 0.f, 1.f) * (2 * kUnity)); }
inline Ratio ratioAt(int index) {
    if (index < kUnity) return {kMaxFactor - index, 1};
    return {1, index - kUnity + 1};
}
// The knob for a ratio, with a factor of 1 as 1× and one beyond 64 as ÷64 or ×64
inline float rawOf(Ratio r) {
    const int index = r.divide > 1 ? kMaxFactor - std::min(r.divide, kMaxFactor) : kUnity + std::min(r.multiply, kMaxFactor) - 1;
    return (float)index / (2 * kUnity);
}
} // namespace rndtime

}} // namespace hi::dsp
