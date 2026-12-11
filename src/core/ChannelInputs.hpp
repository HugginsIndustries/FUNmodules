#pragma once
// ChannelInputs: which input each channel plays, from its own IN jack, POLY IN's cable or a spread, and the width the
// Channels menu's Auto plays, as Eight channels in docs/design.md says. A module reads its jacks into ChannelJacks each
// sample, before its engine runs (QuantaEngine), so the rules need no Rack and core_tests checks them. It allocates
// nothing, for the audio thread.
#include "QuantaSettings.hpp" // kChannelCount

namespace hi { namespace dsp {

// What a module's input jacks carry on one sample.
struct ChannelJacks {
    int polyChannels = 0;                   // POLY IN's channel count, 0 when unplugged
    const float* polyVolts = nullptr;       // POLY IN's voltages, polyChannels of them
    bool plugged[kChannelCount] = {};       // whether each channel's own IN is plugged
    float own[kChannelCount] = {};          // each plugged IN's first channel, in volts, as a poly cable there plays
    bool spreading = false;                 // the Channels menu's channel spreading
};

// Fills in[0] to in[channels - 1] with each channel's input: its own IN when plugged, otherwise POLY IN's matching
// voice, a mono cable on every channel, otherwise with spreading on the nearest plugged IN above it, otherwise 0 V.
// Returns the width Auto plays, from 1 to `channels`: up to the highest channel with something to play, POLY IN's
// channel count, a mono cable counting 1, the highest plugged IN, and with spreading on every channel once any IN is
// plugged; with nothing plugged, every channel. `channels` is the module's count, at most kChannelCount.
int routeChannelInputs(const ChannelJacks& jacks, int channels, float in[kChannelCount]);

}} // namespace hi::dsp
