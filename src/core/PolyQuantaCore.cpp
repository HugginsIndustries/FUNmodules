#include "PolyQuantaCore.hpp"
#include <cmath>

namespace hi { namespace util {
bool isDevVersion(const std::string& version) { return version.find("-dev") != std::string::npos; }
}} // namespace hi::util

// -----------------------------------------------------------------------------
// Headless core unit tests, compiled only when UNIT_TESTS is defined: a small
// deterministic assertion suite that tests/main.cpp runs outside the Rack build.
// -----------------------------------------------------------------------------
#ifdef UNIT_TESTS
#include <algorithm> // std::sort, std::unique, std::min and std::max in the tests
#include <cassert>
#include <vector>
#include <iostream> // (Only used in optional diagnostic branches; no output on success.)
#include "Strum.hpp" // the strum helpers these tests check

namespace pqtests {
    // Runs deterministic assertions on the strum, strength blend and dev version
    // helpers. Returns 0 on success (assert failures abort).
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
