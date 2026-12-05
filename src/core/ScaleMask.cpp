#include "ScaleMask.hpp"
#include <cmath>

namespace hi { namespace music {

static int wrapStep(int step, int N) {
    const int r = step % N;
    return r < 0 ? r + N : r;
}

NearestNote nearestNote(int step, int N, float periodOct) {
    const float semis = (float)step * 12.f * periodOct / (float)N;
    const int nearest = (int)std::round(semis);
    NearestNote out;
    out.pitchClass = wrapStep(nearest, 12);
    out.offsetSemis = semis - (float)nearest;
    return out;
}

NearestNote degreeNote(int row, int root, int N, float periodOct) {
    return nearestNote(wrapStep(row + root, N), N, periodOct);
}

namespace mask {
std::vector<uint8_t> current(const std::vector<uint8_t>& mask, int N) {
    return ((int)mask.size() == N) ? mask : std::vector<uint8_t>((size_t)N, 0);
}

std::vector<uint8_t> fromPreset(const Scale& scale, int N) {
    std::vector<uint8_t> out = scale.mask;
    out.resize((size_t)N, 0);
    return out;
}

std::vector<uint8_t> fromSteps(const std::vector<int>& steps, int N) {
    std::vector<uint8_t> out((size_t)N, 0);
    for (int s : steps) if (s >= 0 && s < N) out[(size_t)s] = 1;
    return out;
}

std::vector<uint8_t> aligned12(int N) {
    std::vector<uint8_t> out((size_t)N, 0);
    for (int d = 0; d < N; ++d) {
        bool aligned;
        if (N % 12 == 0) {
            aligned = (d % (N / 12)) == 0;
        } else {
            const float cents = 1200.0f * (float)d / (float)N;
            const float semitoneCents = 100.0f * std::round(cents / 100.0f);
            aligned = std::fabs(cents - semitoneCents) < 5.0f;
        }
        out[(size_t)d] = aligned ? 1 : 0;
    }
    return out;
}

std::vector<uint8_t> filled(int N, bool on) {
    return std::vector<uint8_t>((size_t)N, on ? 1 : 0);
}

std::vector<uint8_t> inverted(const std::vector<uint8_t>& mask, int N) {
    std::vector<uint8_t> out = current(mask, N);
    for (auto& bit : out) bit = 1 - bit;
    return out;
}

std::vector<uint8_t> toggled(const std::vector<uint8_t>& mask, int N, int row) {
    std::vector<uint8_t> out = current(mask, N);
    if (row >= 0 && row < N) out[(size_t)row] = 1 - out[(size_t)row];
    return out;
}

std::vector<uint8_t> resampled(const std::vector<uint8_t>& mask, int Nsrc, int Ndst) {
    const std::vector<uint8_t> src = current(mask, Nsrc);
    std::vector<uint8_t> out((size_t)Ndst, 0);
    for (int i = 0; i < Nsrc; ++i) if (src[(size_t)i]) {
        int j = (int)std::round((double)i * (double)Ndst / (double)Nsrc);
        if (j >= Ndst) j = Ndst - 1;
        out[(size_t)j] = 1;
    }
    return out;
}

int resampledRoot(int root, int Nsrc, int Ndst) {
    const int oldRoot = wrapStep(root, Nsrc);
    const int newRoot = (int)std::round((double)oldRoot * (double)Ndst / (double)Nsrc);
    return wrapStep(newRoot, Ndst);
}
} // namespace mask

namespace scale {
bool masksEqual(const std::vector<uint8_t>& mask1, const std::vector<uint8_t>& mask2) {
    if (mask1.size() != mask2.size()) return false;
    if (mask1.empty()) return true;
    const int N = (int)mask1.size();
    // Each mask rotated so its first note is at position 0
    auto normalizeMask = [N](const std::vector<uint8_t>& mask) {
        int rootOffset = 0;
        for (int i = 0; i < N; ++i) if (mask[(size_t)i] != 0) { rootOffset = i; break; }
        std::vector<uint8_t> normalized((size_t)N, 0);
        for (int i = 0; i < N; ++i) normalized[(size_t)i] = mask[(size_t)((i + rootOffset) % N)];
        return normalized;
    };
    return normalizeMask(mask1) == normalizeMask(mask2);
}

const Scale* detectMatchingScale(const std::vector<uint8_t>& customMask, int edo, int scaleIndex) {
    if (customMask.empty()) return nullptr;
    const Scale* scales = scalesEDO(edo);
    const int numScales = numScalesEDO(edo);
    if (!scales || numScales <= 0) return nullptr;
    if (scaleIndex >= 0 && scaleIndex < numScales && masksEqual(customMask, scales[scaleIndex].mask))
        return &scales[scaleIndex];
    for (int i = 0; i < numScales; ++i)
        if (masksEqual(customMask, scales[i].mask)) return &scales[i];
    return nullptr;
}
} // namespace scale

}} // namespace hi::music
