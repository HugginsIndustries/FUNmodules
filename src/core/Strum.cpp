// Strum's delays and their countdown (Strum.hpp).
#include "Strum.hpp"

namespace hi { namespace dsp { namespace strum {
    void assign(float spreadMs, int N, Mode mode, float outDelaySec[kChannelCount], Uniform uniform) {
        float base = (spreadMs <= 0.f) ? 0.f : (spreadMs * 0.001f);
        for (int ch = 0; ch < N && ch < kChannelCount; ++ch) {
            float d = 0.f;
            switch (mode) {
                case Mode::Up:     d = base * ch; break;
                case Mode::Down:   d = base * (N - 1 - ch); break;
                case Mode::Random: d = base * uniform(); break;
            }
            outDelaySec[ch] = d;
        }
    }
    void tickStartDelays(float dt, int N, float delaysLeft[kChannelCount]) {
        for (int ch = 0; ch < N && ch < kChannelCount; ++ch) {
            if (delaysLeft[ch] > 0.f) {
                delaysLeft[ch] -= dt; if (delaysLeft[ch] < 0.f) delaysLeft[ch] = 0.f;
            }
        }
    }
}}} // namespace hi::dsp::strum
