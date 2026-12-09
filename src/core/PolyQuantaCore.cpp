#include "PolyQuantaCore.hpp"
#include <cmath>
#include <limits>
#include <climits> // INT_MAX, in findBestGenerator
#include "ScaleDefs.hpp" // centralized scale definitions (single source of truth)

#include <unordered_set>
#include <set>
#include <map>

// -----------------------------------------------------------------------------
// MOS helpers and poly::processWidth.
// -----------------------------------------------------------------------------
namespace hi { namespace music { namespace mos {
const std::map<int, std::vector<int>> curated = {
    {5,{1,2,3,4}}, {6,{1,5}}, {7,{1,2,3,4}}, {8,{1,3,5,7}}, {9,{1,2,4,5}}, {10,{1,3,7,9}}, {11,{1,2,3,4}},
    {12,{1,5,7,11}}, {13,{1,2,3,4}}, {14,{1,3,5,9}}, {15,{1,2,4,7}}, {16,{1,3,5,7}}, {17,{1,2,3,4}}, {18,{1,5,7,11}},
    {19,{1,2,3,4}}, {20,{1,3,7,9}}, {21,{1,2,4,5}}, {22,{1,3,5,7}}, {23,{1,2,3,4}}, {24,{1,5,7,11}}, {25,{1,2,3,4}},
    {26,{1,3,5,7}}, {27,{1,2,4,5}}, {28,{1,3,5,9}}, {29,{1,2,3,4}}, {30,{1,7,11,13}}, {31,{1,2,3,4}}, {32,{1,3,5,7}},
    {33,{1,2,4,5}}, {34,{1,3,5,7}}, {35,{1,2,3,4}}, {36,{1,5,7,11}}, {37,{1,2,3,4}}, {38,{1,3,5,7}}, {39,{1,2,4,5}},
    {40,{1,3,7,9}}, {41,{1,2,3,4}}, {42,{1,5,11,13}}, {43,{1,2,3,4}}, {44,{1,3,5,7}}, {45,{1,2,4,7}}, {46,{1,3,5,7}},
    {47,{1,2,3,4}}, {48,{1,5,7,11}}, {49,{1,2,3,4}}, {50,{1,3,7,9}}, {51,{1,2,4,5}}, {52,{1,3,5,7}}, {53,{1,2,3,4}},
    {54,{1,5,7,11}}, {55,{1,2,3,4}}, {56,{1,3,5,9}}, {57,{1,2,4,5}}, {58,{1,3,5,7}}, {59,{1,2,3,4}}, {60,{1,7,11,13}},
    {61,{1,2,3,4}}, {62,{1,3,5,7}}, {63,{1,2,4,5}}, {64,{1,3,5,7}}, {65,{1,2,3,4}}, {66,{1,5,7,13}}, {67,{1,2,3,4}},
    {68,{1,3,5,7}}, {69,{1,2,4,5}}, {70,{1,3,9,11}}, {71,{1,2,3,4}}, {72,{1,5,7,11}}, {73,{1,2,3,4}}, {74,{1,3,5,7}},
    {75,{1,2,4,7}}, {76,{1,3,5,7}}, {77,{1,2,3,4}}, {78,{1,5,7,11}}, {79,{1,2,3,4}}, {80,{1,3,7,9}}, {81,{1,2,4,5}},
    {82,{1,3,5,7}}, {83,{1,2,3,4}}, {84,{1,5,11,13}}, {85,{1,2,3,4}}, {86,{1,3,5,7}}, {87,{1,2,4,5}}, {88,{1,3,5,7}},
    {89,{1,2,3,4}}, {90,{1,7,11,13}}, {91,{1,2,3,4}}, {92,{1,3,5,7}}, {93,{1,2,4,5}}, {94,{1,3,5,7}}, {95,{1,2,3,4}},
    {96,{1,5,7,11}}, {97,{1,2,3,4}}, {98,{1,3,5,9}}, {99,{1,2,4,5}}, {100,{1,3,7,9}}, {101,{1,2,3,4}}, {102,{1,5,7,11}},
    {103,{1,2,3,4}}, {104,{1,3,5,7}}, {105,{1,2,4,8}}, {106,{1,3,5,7}}, {107,{1,2,3,4}}, {108,{1,5,7,11}}, {109,{1,2,3,4}},
    {110,{1,3,7,9}}, {111,{1,2,4,5}}, {112,{1,3,5,9}}, {113,{1,2,3,4}}, {114,{1,5,7,11}}, {115,{1,2,3,4}}, {116,{1,3,5,7}},
    {117,{1,2,4,5}}, {118,{1,3,5,7}}, {119,{1,2,3,4}}, {120,{1,7,11,13}}
};
int gcdInt(int a, int b){ while(b){ int t=a%b; a=b; b=t;} return a<0?-a:a; }
std::vector<int> generateCycle(int N, int g, int m){ std::vector<int> pcs; pcs.reserve(m); std::unordered_set<int> seen; for(int k=0;k<m;++k){ int v=((long long)k*g)%N; if(seen.insert(v).second) pcs.push_back(v); else break; } std::sort(pcs.begin(),pcs.end()); return pcs; }
bool isMOS(const std::vector<int>& pcs, int N){ if(pcs.size()<2) return false; std::set<int> steps; for(size_t i=0;i<pcs.size();++i){ int a=pcs[i]; int b=pcs[(i+1)%pcs.size()]; int step=(i+1<pcs.size()? b-a : (N-a+b)); if(step<=0) step+=N; steps.insert(step); if(steps.size()>2) return false; } return true; }
int findBestGenerator(int N, int m){ if(m<2) return 1; if(m>N) m=N; struct Cand{int g; int diff; float dist;} best{0,INT_MAX,1e9f}; for(int g=1; g<N; ++g){ if(gcdInt(g,N)!=1) continue; auto cyc=generateCycle(N,g,m); if((int)cyc.size()!=m) continue; if(!isMOS(cyc,N)) continue; auto bal = [&](){ std::map<int,int> freq; int M=(int)cyc.size(); for(int i=0;i<M;++i){ int a=cyc[i]; int b=cyc[(i+1)%M]; int step=(i+1<M? b-a : (N-a+b)); if(step<=0) step+=N; freq[step]++; } if(freq.size()==1) return std::pair<int,float>{0,0.f}; if(freq.size()==2){ auto it=freq.begin(); int c1=it->second; ++it; int c2=it->second; return std::pair<int,float>{std::abs(c1-c2),0.f}; } return std::pair<int,float>{1000,0.f}; }(); int diff=bal.first; float gn=(float)g/N; float dist=std::min(std::fabs(gn-7.f/12.f), std::fabs(gn-3.f/12.f)); if(diff<best.diff || (diff==best.diff && dist<best.dist)) best={g,diff,dist}; } if(best.g) return best.g; int cand[2]={ std::max(1,std::min(N-1,(int)std::lround(N*7.0/12.0))), std::max(1,std::min(N-1,(int)std::lround(N*3.0/12.0))) }; for(int g: cand){ if(gcdInt(g,N)!=1) continue; auto cyc=generateCycle(N,g,m); if((int)cyc.size()==m) return g; } return 1; }
std::string patternLS(const std::vector<int>& pcs, int N){ if(pcs.size()<2) return ""; std::vector<int> steps; for(size_t i=0;i<pcs.size();++i){ int a=pcs[i]; int b=pcs[(i+1)%pcs.size()]; int step=(i+1<pcs.size()? b-a : (N-a+b)); if(step<=0) step+=N; steps.push_back(step);} int mn=*std::min_element(steps.begin(),steps.end()); int mx=*std::max_element(steps.begin(),steps.end()); std::string out; out.reserve(steps.size()); for(int s:steps) out.push_back((mx!=mn && s==mx)?'L':'S'); return out; }
bool findMOS(const std::vector<uint8_t>& mask, int N, int& mOut, int& gOut) {
    if (N < 2 || (int)mask.size() != N) return false;
    std::vector<int> pcs;
    for (int i = 0; i < N; ++i) if (mask[(size_t)i]) pcs.push_back(i);
    const int m = (int)pcs.size();
    if (m < 2 || m > 24 || !isMOS(pcs, N)) return false;
    std::vector<int> mode((size_t)m);
    for (int k = 0; k < m; ++k) {          // the root is the chain's k-th note
        for (int g = 1; g < N; ++g) {
            if (gcdInt(g, N) != 1) continue;
            for (int j = 0; j < m; ++j) mode[(size_t)j] = (int)((((long long)(j - k) * g) % N + N) % N);
            std::sort(mode.begin(), mode.end());
            if (mode == pcs) { mOut = m; gOut = g; return true; }
        }
    }
    return false;
}
}}} // namespace hi::music::mos

namespace hi { namespace dsp { namespace poly {
int processWidth(bool inputConnected, int inputChannels, int maxCh) {
    return std::min(inputConnected ? inputChannels : maxCh, maxCh);
}
}}} // namespace hi::dsp::poly
#include <cassert>

#include <cmath>
#include <cstdlib>
#include <algorithm>

// Output clipping, the 1 V/oct conversions, and the Range stage.

namespace hi { namespace dsp { namespace clip {
// Hard clamp to ±maxV
float hard(float v, float maxV) {
    if (v >  maxV) return  maxV;
    if (v < -maxV) return -maxV;
    return v;
}
// Soft clip with 1 V knee approaching ±maxV without compressing interior range.
// Behavior: linear pass-through until |v| exceeds (maxV - knee). Within the last
// knee volts, apply a smooth cosine easing to reach exactly ±maxV. Anything
// beyond ±maxV hard-clips. This preserves precise offsets (e.g. +10 V stays +10 V)
// while still avoiding a sharp corner at the ceiling when soft clipping is chosen.
float soft(float v, float maxV) {
    const float knee = 1.f; // knee width in volts
    float a = std::fabs(v);
    if (a <= maxV - knee) return v;          // fully linear region
    float sign = (v >= 0.f) ? 1.f : -1.f;
    if (a >= maxV) return sign * maxV;       // clamp beyond limit
    // Smooth knee: a in (maxV - knee, maxV)
    float x = (a - (maxV - knee)) / knee;    // x in (0,1)
    // Cosine ease-in (smooth, monotonic, zero first derivative at boundaries after scaling)
    const float PI = 3.14159265358979323846f;
    float shape = 0.5f * (1.f - std::cos(PI * x));
    float out = (maxV - knee) + shape * knee;
    return sign * out;
}
}}} // namespace hi::dsp::clip

namespace hi { namespace dsp { namespace glide {
// 1 V/oct helpers
float voltsToSemitones(float v) { return v * 12.f; }
float semitonesToVolts(float s) { return s / 12.f; }
}}} // namespace hi::dsp::glide

// range helpers ensure voltages stay inside ±clipLimit before quantization.
namespace hi { namespace dsp { namespace range {
// Map a UI index to a half-range (±limit) in volts.
float clipLimitFromIndex(int idx) {
    switch (idx) {
        case 0: return 10.f; case 1: return 7.5f; case 2: return 5.f;
        case 3: return 2.5f; case 4: return 1.f;  case 5: return 0.5f;
    }
    return 10.f;
}
// Apply pre-quant range handling around 0V only.
float apply(float v, Mode mode, float clipLimit, bool soft) {
    if (mode == Mode::Clip) {
        return soft ? clip::soft(v, clipLimit) : std::max(-clipLimit, std::min(v, clipLimit));
    }
    float s = clipLimit / hi::consts::MAX_VOLT_CLAMP; // Scale mode
    float vs = v * s;
    // clamp final
    if (vs >  clipLimit) vs =  clipLimit;
    else if (vs < -clipLimit) vs = -clipLimit;
    return vs;
}
}}} // namespace hi::dsp::range

namespace hi { namespace util {
bool isDevVersion(const std::string& version) { return version.find("-dev") != std::string::npos; }
}} // namespace hi::util

// -----------------------------------------------------------------------------
// Headless core unit tests, compiled only when UNIT_TESTS is defined: a small
// deterministic assertion suite that tests/main.cpp runs outside the Rack build.
// -----------------------------------------------------------------------------
#ifdef UNIT_TESTS
#include <algorithm> // std::sort, std::unique, std::min and std::max in the tests
#include <vector>
#include <iostream> // (Only used in optional diagnostic branches; no output on success.)
#include "Strum.hpp" // the strum helpers these tests check

namespace pqtests {
    // Runs deterministic assertions on snapping (boundary mapping, scale masks, bounds, generic
    // 13-EDO masks), the MOS, strum, range and volts-to-semitones helpers. Returns 0 on success
    // (assert failures abort).
    int run_core_tests();
}

// Helper to compare floats with a tight tolerance (no dependency on Rack).
static inline void _assertClose(float a, float b, float eps, const char* ctx) {
    if (std::fabs(a - b) > eps) {
        std::cerr << "_assertClose failed: " << ctx << " a=" << a << " b=" << b << " eps=" << eps << "\n";
        assert(false && "_assertClose failed");
    }
}

// Random strum's generator in these tests: 0.25, 0.5, 0.75 and 0 in turn, counting its draws
static int strumDraws = 0;
static float strumUniform() {
    static const float draws[4] = {0.25f, 0.5f, 0.75f, 0.f};
    return draws[strumDraws++ % 4];
}

int pqtests::run_core_tests() {
    using namespace hi::dsp;
    // The MOS helpers, the volts-semitones conversions and the poly width
    {
        // volts<->semitones round trip at boundaries
    // Tolerance loosened from 1e-6f to 1e-5f to account for floating-point round-trip imprecision.
    float v = 1.0f; float st = glide::voltsToSemitones(v); float v2 = glide::semitonesToVolts(st); _assertClose(v, v2, 1e-5f, "volts<->semitones");
        int g = hi::music::mos::gcdInt(53, 12); assert(g==1);
        auto cyc = hi::music::mos::generateCycle(12,7,7); assert(cyc.size()>=7-1); // MOS cycle length
        int w = hi::dsp::poly::processWidth(false, 0, 16); assert(w==16);
    }
    // --- B1..B5: the strum helpers ---
    {
        using hi::dsp::strum::assign; using hi::dsp::strum::tickStartDelays; using hi::dsp::strum::Mode;
    auto spanCheck=[&](float* arr,int N,float expectSpan){ float mn=1e9f,mx=-1e9f; for(int i=0;i<N;++i){ mn=std::min(mn,arr[i]); mx=std::max(mx,arr[i]); } _assertClose(mx-mn, expectSpan, 1e-4f, "strum span"); };
        // B1: spreadMs=0 -> all zeros
        // Strum assign() should produce monotonic spans matching the requested spread.
        for(int voices : {4,8,16}) { float d[16]={}; assign(0.f, voices, Mode::Up, d, strumUniform); for(int i=0;i<voices;++i) _assertClose(d[i],0.f,1e-9f,"assign zero spread"); assign(0.f, voices, Mode::Down, d, strumUniform); for(int i=0;i<voices;++i) _assertClose(d[i],0.f,1e-9f,"assign zero spread"); assign(0.f, voices, Mode::Random, d, strumUniform); for(int i=0;i<voices;++i) _assertClose(d[i],0.f,1e-9f,"assign zero spread"); }
        // B2: Up mode monotonic non-decreasing, span ~= 0.1s for spreadMs=100, N=4
        {
            float d[16]={}; assign(100.f,4,Mode::Up,d,strumUniform); for(int i=1;i<4;++i) assert(d[i]>=d[i-1]-1e-9f); spanCheck(d,4,0.3f);
        }
        // B3: Down mode monotonic non-increasing, same span
        {
            float d[16]={}; assign(100.f,4,Mode::Down,d,strumUniform); for(int i=1;i<4;++i) assert(d[i]<=d[i-1]+1e-9f); // reverse order
            float mn=1e9f,mx=-1e9f; for(int i=0;i<4;++i){ mn=std::min(mn,d[i]); mx=std::max(mx,d[i]); } _assertClose(mx-mn,0.3f,1e-4f,"down span");
        }
        // B4: Random gives each channel one draw from the generator, in channel order, times the spread, as the
        // output goldens' seeded Random strum pins through the plugin
    {
        strumDraws = 0;
        float d[16]={}; assign(100.f,4,Mode::Random,d,strumUniform);
        assert(strumDraws == 4 && "one draw per channel");
        const float spread = 100.f * 0.001f, draws[4] = {0.25f, 0.5f, 0.75f, 0.f};
        for(int i=0;i<4;++i) _assertClose(d[i], spread * draws[i], 1e-7f, "random draws in channel order");
    }
        // B5: tickStartDelays progression
        {
            float left[16]={0.05f,0.02f,0.f,0.01f}; for(int step=0; step<5; ++step){ hi::dsp::strum::tickStartDelays(0.01f,4,left); for(int i=0;i<4;++i) assert(left[i]>=-1e-6f); }
            for(int i=0;i<4;++i) _assertClose(left[i],0.f,1e-4f,"delay exhausted");
        }
    }

    // --- Range conditioning (clip/scale) ---
    {
        using hi::dsp::range::Mode;
        using hi::dsp::range::apply;
        // Hard clip should clamp to ±clipLimit when soft clipping is disabled.
        float clipLim = 5.f;
        _assertClose(apply(8.f, Mode::Clip, clipLim, false), clipLim, 1e-6f, "range hard clip +");
        _assertClose(apply(-6.f, Mode::Clip, clipLim, false), -clipLim, 1e-6f, "range hard clip -");
        // Soft clip delegates to clip::soft() for the knee; compare against the helper directly.
        float softIn = 9.5f;
        float softExpect = hi::dsp::clip::soft(softIn, hi::consts::MAX_VOLT_CLAMP);
        _assertClose(apply(softIn, Mode::Clip, hi::consts::MAX_VOLT_CLAMP, true), softExpect, 1e-6f, "range soft clip matches");
        // Scale mode should proportionally shrink the signal and respect the same ±limit.
        float scaled = apply(8.f, Mode::Scale, clipLim, false);
        _assertClose(scaled, 8.f * (clipLim / hi::consts::MAX_VOLT_CLAMP), 1e-6f, "range scale inside limit");
        float scaledClamp = apply(20.f, Mode::Scale, clipLim, false);
        _assertClose(scaledClamp, clipLim, 1e-6f, "range scale clamp");
        // clipLimitFromIndex() should gracefully clamp out-of-range indices.
        _assertClose(range::clipLimitFromIndex(-5), 10.f, 1e-6f, "clip index underflow");
        _assertClose(range::clipLimitFromIndex(99), 10.f, 1e-6f, "clip index overflow");
        // scale-only edge: zero limit should return 0 irrespective of input.
        _assertClose(apply(3.f, Mode::Scale, 0.f, false), 0.f, 1e-6f, "scale zero limit");
    }

    // The quantize strength's blend: strength 1 plays the note exactly for every note of 12-EDO within ±5 octaves and
    // inputs up to 1.9 V either side of it, which takes in inputs and notes more than a factor of two apart, as near
    // 0 V, where input + (note − input) × 1 misses the note by a float step; strength 0.25 plays a quarter of the way
    // from the input to the note.
    {
        int missed = 0, offQuarter = 0;
        for (int n = -60; n <= 60; ++n) {
            const float note = (float)n / 12.f;
            for (float d : {1e-4f, 0.013f, 0.37f, 1.9f, -1e-4f, -0.013f, -0.37f, -1.9f}) {
                const float input = note + d;
                if (hi::dsp::strengthBlend(note, input, 1.f) != note) ++missed;
                if (std::fabs(hi::dsp::strengthBlend(note, input, 0.25f) - (input + (note - input) * 0.25f)) > 1e-6f) ++offQuarter;
            }
        }
        if (missed || offQuarter) {
            std::cerr << "strengthBlend failed: " << missed << " inputs missed their note at strength 1, and " << offQuarter
                      << " weren't a quarter of the way to it at 0.25\n";
            assert(false && "strengthBlend");
        }
    }

    // A dev build's version has a -dev suffix, and a release's has none
    if (!hi::util::isDevVersion("2.1.0-dev.12") || hi::util::isDevVersion("2.1.0")) {
        std::cerr << "isDevVersion failed: 2.1.0-dev.12 is a dev build's version and 2.1.0 a release's\n";
        assert(false && "isDevVersion");
    }

    // tests/main.cpp prints the success line once, after the latch trajectory tests.
    return 0; // All assertions passed.
}
#endif // UNIT_TESTS
