// Which input each channel plays, and Auto's width (ChannelInputs.hpp).
#include "ChannelInputs.hpp"
#include <algorithm>

namespace hi { namespace dsp {

int routeChannelInputs(const ChannelJacks& jacks, int channels, float in[kChannelCount]) {
    const int count = std::min(std::max(channels, 1), kChannelCount);
    const bool polyMono = jacks.polyChannels == 1;
    int above = -1;                 // the nearest plugged IN above the channel, -1 for none
    for (int c = 0; c < count; ++c) {
        float v = 0.f;
        if (jacks.plugged[c]) {
            v = jacks.own[c];
            above = c;
        } else if (polyMono) {
            v = jacks.polyVolts[0];
        } else if (c < jacks.polyChannels) {
            v = jacks.polyVolts[c];
        } else if (jacks.spreading && above >= 0) {
            v = jacks.own[above];
        }
        in[c] = v;
    }

    // Auto: the highest channel with something to play, or every channel with nothing plugged
    if (above < 0 && jacks.polyChannels <= 0) return count;
    if (jacks.spreading && above >= 0) return count;
    return std::min(std::max(jacks.polyChannels, above + 1), count);
}

}} // namespace hi::dsp
