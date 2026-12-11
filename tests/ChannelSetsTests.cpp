// The channel sets of "Apply to ▸": applying a setting through forEachChannel to All, Odd, Even or a chosen set of
// channels changes exactly the channels of that set, by the panel's numbers, and none past the channel count.
#include "../src/core/ChannelSets.hpp"
#include "../src/core/QuantaSettings.hpp"
#include <cstdio>
#include <initializer_list>
#include <string>

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    if (!ok) { std::fprintf(stderr, "  Channel sets test failed: %s\n", what.c_str()); ++failures; }
}

// Turns the rise's Constant time off through forEachChannel on 16 channels that all have it on, and checks that exactly
// the channels `panel` lists, numbered from 1 as on the panel, turned off.
void checkChanges(const char* name, hi::dsp::ChannelMask set, int count, std::initializer_list<int> panel) {
    hi::dsp::ChannelSettings channels[16];
    hi::dsp::forEachChannel(set, count, [&channels](int c) { channels[c].constantTime[hi::dsp::kRise] = false; });
    bool expected[16] = {};
    for (int n : panel) expected[n - 1] = true;
    for (int c = 0; c < 16; ++c)
        check(channels[c].constantTime[hi::dsp::kRise] == !expected[c],
              std::string(name) + ": channel " + std::to_string(c + 1) + (expected[c] ? " changes" : " stays as it was"));
}

void testSetsChangeExactlyTheirChannels() {
    using namespace hi::dsp;
    checkChanges("All of 16", allChannels(16), 16, {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16});
    checkChanges("Odd of 16", oddChannels(16), 16, {1, 3, 5, 7, 9, 11, 13, 15});
    checkChanges("Even of 16", evenChannels(16), 16, {2, 4, 6, 8, 10, 12, 14, 16});
    // A chosen set, as a Channels submenu ticks it: channels 3, 6 and 10
    checkChanges("Channels 3, 6 and 10", (1u << 2) | (1u << 5) | (1u << 9), 16, {3, 6, 10});
    // A smaller channel count limits every set, even a mask that names channels past it
    checkChanges("All of 5", allChannels(5), 5, {1, 2, 3, 4, 5});
    checkChanges("Odd of 5", oddChannels(5), 5, {1, 3, 5});
    checkChanges("Even of 5", evenChannels(5), 5, {2, 4});
    checkChanges("All of 16, applied to 8", allChannels(16), 8, {1, 2, 3, 4, 5, 6, 7, 8});
    checkChanges("No channels", allChannels(0), 16, {});
}

} // namespace

namespace pqtests {
// Returns 0 when every channel sets test passes.
int run_channel_sets_tests() {
    failures = 0;
    testSetsChangeExactlyTheirChannels();
    if (failures) std::fprintf(stderr, "Channel sets tests FAILED: %d check(s)\n", failures);
    return failures ? 1 : 0;
}
}
