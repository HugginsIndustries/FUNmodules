#pragma once
// ChannelSets: the sets of channels an "Apply to ▸" changes at once, and applying a setting to each
// channel of one. A module's menus name the sets (hi::ui::menu::ChannelSet); this part is Rack-free, so the core
// tests check it.
#include <cstdint>

namespace hi { namespace dsp {

// A set of channels: bit c holds channel c, counted from 0, so the panel's channel 1 is bit 0. Any mask is a
// chosen set.
typedef uint32_t ChannelMask;

// Every channel of `count`, at most 32.
inline ChannelMask allChannels(int count) {
    if (count <= 0) return 0u;
    return count >= 32 ? ~0u : ((1u << count) - 1u);
}
// The panel's odd channels of `count`, 1, 3, 5…, which are bits 0, 2, 4….
inline ChannelMask oddChannels(int count) { return allChannels(count) & 0x55555555u; }
// The panel's even channels of `count`, 2, 4, 6…, which are bits 1, 3, 5….
inline ChannelMask evenChannels(int count) { return allChannels(count) & 0xAAAAAAAAu; }

// Calls apply(c) for each channel c of `set` below `count`, from the lowest, so an "Apply to ▸" row changes exactly its
// set.
template <typename Apply>
void forEachChannel(ChannelMask set, int count, Apply apply) {
    for (int c = 0; c < count && c < 32; ++c)
        if (set & (1u << c)) apply(c);
}

}} // namespace hi::dsp
