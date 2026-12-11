#include "ChannelNames.hpp"
#include <cstdio>

namespace hi { namespace dsp {

std::string defaultChannelName(int c) {
    char text[24];                      // room for any int, so the compiler sees no truncation
    std::snprintf(text, sizeof text, "CHANNEL %02d", c + 1);
    return text;
}

bool channelNameFits(const std::string& name) {
    int characters = 0;
    for (unsigned char ch : name) if ((ch & 0xC0) != 0x80) ++characters;
    return characters <= kChannelNameLength;
}

std::string keptChannelName(const std::string& typed, int c) {
    const size_t first = typed.find_first_not_of(' ');
    if (first == std::string::npos) return defaultChannelName(c);
    return typed.substr(first, typed.find_last_not_of(' ') - first + 1);
}

ChannelNames::ChannelNames() {
    for (int c = 0; c < kChannelCount; ++c) names[c] = defaultChannelName(c);
}

}} // namespace hi::dsp
