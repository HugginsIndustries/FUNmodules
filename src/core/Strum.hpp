#pragma once
// Strum: the delays that spread a strum's channels apart, and their countdown in start-delay mode (QuantaEngine).
// Random draws from the generator the module gives, so strum needs no Rack.
#include "QuantaSettings.hpp" // kChannelCount
namespace hi { namespace dsp { namespace strum {
    // The order the delays rise in across the channels
    enum class Mode { Up = 0, Down = 1, Random = 2 };
    // A uniform random float in [0, 1), from the module's generator, such as Rack's rack::random::uniform
    typedef float (*Uniform)();
    // Writes the first N channels' delays, in seconds, to outDelaySec, for spreadMs milliseconds between neighbours:
    // Up delays channel c by c spreads and Down by N - 1 - c, and Random draws each a time below one spread from
    // uniform, one draw per channel in channel order. A spread at or below 0 gives every channel 0.
    void assign(float spreadMs, int N, Mode mode, float outDelaySec[kChannelCount], Uniform uniform);
    // Counts the first N channels' delays left down by dt seconds, stopping at 0.
    void tickStartDelays(float dt, int N, float delaysLeft[kChannelCount]);
}}} // namespace hi::dsp::strum
