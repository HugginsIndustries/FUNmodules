// Which input each channel plays and the width Auto plays (routeChannelInputs), as Eight channels in docs/design.md
// says: a channel's own IN over POLY IN's voice, a mono POLY IN on every channel, spreading from the nearest plugged IN
// above a channel with nothing of its own, 0 V otherwise, and Auto up to the highest channel with something to play.
#include "../src/core/ChannelInputs.hpp"
#include <cstdio>
#include <initializer_list>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    if (!ok) { std::fprintf(stderr, "  Channel inputs test failed: %s\n", what.c_str()); ++failures; }
}

const int kChannels = 8;   // PolyQuanta's

// A patch of jacks: POLY IN's voices, each at 1 V more than the last from 0.1 V, and the INs plugged, IN n at n V and
// its panel number, so each channel's input says where it came from.
struct Patch {
    std::vector<float> poly;
    hi::dsp::ChannelJacks jacks;
    Patch(int polyVoices, std::initializer_list<int> ins, bool spreading = false) {
        for (int v = 0; v < polyVoices; ++v) poly.push_back(0.1f + (float)v);
        jacks.polyChannels = polyVoices;
        jacks.polyVolts = poly.empty() ? nullptr : poly.data();
        for (int n : ins) { jacks.plugged[n - 1] = true; jacks.own[n - 1] = (float)n; }
        jacks.spreading = spreading;
    }
};

const float kZero = 0.f;
float poly(int voice) { return 0.1f + (float)(voice - 1); }   // POLY IN's voice, numbered from 1
float in(int n) { return (float)n; }                          // IN n

// Routes `patch` and checks each channel's input, channel 1 first, and Auto's width.
void checkRoute(const std::string& name, const Patch& patch, std::initializer_list<float> wanted, int width) {
    float got[hi::dsp::kChannelCount] = {};
    for (float& v : got) v = -99.f;
    const int auto_ = hi::dsp::routeChannelInputs(patch.jacks, kChannels, got);
    int c = 0;
    for (float w : wanted) {
        check(got[c] == w, name + ": channel " + std::to_string(c + 1) + " plays " + std::to_string(got[c]) +
                           ", not " + std::to_string(w));
        ++c;
    }
    check(c == kChannels, name + ": the test names every channel");
    check(got[kChannels] == -99.f, name + ": nothing past the module's channels is written");
    check(auto_ == width, name + ": Auto plays " + std::to_string(auto_) + " channels, not " + std::to_string(width));
}

void testOwnInputsAndPolyIn() {
    const float z = kZero;
    checkRoute("nothing plugged", Patch(0, {}), {z, z, z, z, z, z, z, z}, 8);
    checkRoute("a 4-voice POLY IN", Patch(4, {}), {poly(1), poly(2), poly(3), poly(4), z, z, z, z}, 4);
    checkRoute("a mono POLY IN", Patch(1, {}), {poly(1), poly(1), poly(1), poly(1), poly(1), poly(1), poly(1), poly(1)}, 1);
    checkRoute("a 16-voice POLY IN", Patch(16, {}),
               {poly(1), poly(2), poly(3), poly(4), poly(5), poly(6), poly(7), poly(8)}, 8);
    checkRoute("IN 1 to 4", Patch(0, {1, 2, 3, 4}), {in(1), in(2), in(3), in(4), z, z, z, z}, 4);
    checkRoute("IN 1 and IN 3 over a 4-voice POLY IN", Patch(4, {1, 3}),
               {in(1), poly(2), in(3), poly(4), z, z, z, z}, 4);
    checkRoute("a 3-voice POLY IN and IN 4", Patch(3, {4}), {poly(1), poly(2), poly(3), in(4), z, z, z, z}, 4);
    checkRoute("a 3-voice POLY IN and IN 6", Patch(3, {6}), {poly(1), poly(2), poly(3), z, z, in(6), z, z}, 6);
    checkRoute("a mono POLY IN and IN 3", Patch(1, {3}),
               {poly(1), poly(1), in(3), poly(1), poly(1), poly(1), poly(1), poly(1)}, 3);
    checkRoute("IN 8 alone", Patch(0, {8}), {z, z, z, z, z, z, z, in(8)}, 8);
}

void testSpreading() {
    const float z = kZero;
    checkRoute("IN 1 alone, spreading off", Patch(0, {1}), {in(1), z, z, z, z, z, z, z}, 1);
    checkRoute("IN 1 alone, spreading on", Patch(0, {1}, true),
               {in(1), in(1), in(1), in(1), in(1), in(1), in(1), in(1)}, 8);
    checkRoute("IN 1 and IN 5, spreading off", Patch(0, {1, 5}), {in(1), z, z, z, in(5), z, z, z}, 5);
    checkRoute("IN 1 and IN 5, spreading on", Patch(0, {1, 5}, true),
               {in(1), in(1), in(1), in(1), in(5), in(5), in(5), in(5)}, 8);
    // A channel above every plugged IN has nothing to follow
    checkRoute("IN 3 alone, spreading on", Patch(0, {3}, true), {z, z, in(3), in(3), in(3), in(3), in(3), in(3)}, 8);
    // A channel past a narrower POLY IN's voices follows the nearest plugged IN above it
    checkRoute("a 3-voice POLY IN and IN 4, spreading on", Patch(3, {4}, true),
               {poly(1), poly(2), poly(3), in(4), in(4), in(4), in(4), in(4)}, 8);
    checkRoute("IN 1 and a 3-voice POLY IN, spreading on", Patch(3, {1}, true),
               {in(1), poly(2), poly(3), in(1), in(1), in(1), in(1), in(1)}, 8);
    // POLY IN alone gives nothing to spread, and a mono POLY IN already feeds every channel
    checkRoute("a 4-voice POLY IN, spreading on", Patch(4, {}, true), {poly(1), poly(2), poly(3), poly(4), z, z, z, z}, 4);
    checkRoute("a mono POLY IN and IN 3, spreading on", Patch(1, {3}, true),
               {poly(1), poly(1), in(3), poly(1), poly(1), poly(1), poly(1), poly(1)}, 8);
}

void testModuleCount() {
    // A module of 16 channels plays a 16-voice POLY IN whole, and a count past kChannelCount is held to it
    Patch p(16, {});
    float got[hi::dsp::kChannelCount] = {};
    check(hi::dsp::routeChannelInputs(p.jacks, 16, got) == 16 && got[15] == poly(16), "16 channels play all 16 voices");
    check(hi::dsp::routeChannelInputs(p.jacks, 99, got) == hi::dsp::kChannelCount, "a count past kChannelCount plays kChannelCount");
}

} // namespace

namespace pqtests {
// Returns 0 when every channel inputs test passes.
int run_channel_inputs_tests() {
    failures = 0;
    testOwnInputsAndPolyIn();
    testSpreading();
    testModuleCount();
    if (failures) std::fprintf(stderr, "Channel inputs tests FAILED: %d check(s)\n", failures);
    return failures ? 1 : 0;
}
}
