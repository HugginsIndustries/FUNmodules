#pragma once
// ChannelNames: each channel's name (Channel names in docs/design.md), which a module's channel displays show and its
// channels' jacks are named after. The engine never reads the names, so they stay apart from QuantaSettings, and
// copyChannelSettings, which copies a channel's whole ChannelSettings, leaves them (Copy a channel). UI thread only.
// Rack-free, so the core tests test them.
#include "QuantaSettings.hpp"
#include <string>

namespace hi { namespace dsp {

// The most characters a name holds, which a channel display's name part holds in its font.
const int kChannelNameLength = 16;

// Channel `c`'s name until it's renamed, counted from 0: "CHANNEL 1" to "CHANNEL 16".
std::string defaultChannelName(int c);

// Whether `name` holds at most kChannelNameLength characters, counting a UTF-8 character's bytes as one.
bool channelNameFits(const std::string& name);

// The name `typed` into channel c's name field gives the channel: the text without the spaces at either end, or the
// channel's default name when that leaves nothing, so an emptied field goes back to its default.
std::string keptChannelName(const std::string& typed, int c);

// Every channel's name, each starting as its default.
struct ChannelNames {
    std::string names[kChannelCount];
    ChannelNames();
};

}} // namespace hi::dsp
