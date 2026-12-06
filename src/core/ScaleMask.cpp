#include "ScaleMask.hpp"
#include "TuningTable.hpp"
#include <algorithm>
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
    return hi::dsp::playsEveryNote(mask.data(), (int)mask.size(), N) ? full(N) : mask;
}

bool isOn(const std::vector<uint8_t>& mask, int N, int row) {
    return hi::dsp::playsEveryNote(mask.data(), (int)mask.size(), N) || mask[(size_t)row] != 0;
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

std::vector<uint8_t> full(int N) {
    return std::vector<uint8_t>((size_t)N, 1);
}

std::vector<uint8_t> rootOnly(int N) {
    std::vector<uint8_t> out((size_t)N, 0);
    out[0] = 1;
    return out;
}

bool canInvert(const std::vector<uint8_t>& mask, int N) {
    const std::vector<uint8_t> cur = current(mask, N);
    return std::find(cur.begin(), cur.end(), 0) != cur.end();
}

std::vector<uint8_t> inverted(const std::vector<uint8_t>& mask, int N) {
    std::vector<uint8_t> out = current(mask, N);
    if (!canInvert(out, N)) return out;
    for (auto& bit : out) bit = bit ? 0 : 1;
    return out;
}

bool canToggle(const std::vector<uint8_t>& mask, int N, int row) {
    if (row < 0 || row >= N) return false;
    const std::vector<uint8_t> cur = current(mask, N);
    return !cur[(size_t)row] || std::count_if(cur.begin(), cur.end(), [](uint8_t b) { return b != 0; }) > 1;
}

std::vector<uint8_t> toggled(const std::vector<uint8_t>& mask, int N, int row) {
    std::vector<uint8_t> out = current(mask, N);
    if (canToggle(out, N, row)) out[(size_t)row] = out[(size_t)row] ? 0 : 1;
    return out;
}

Retuned retuned(const std::vector<uint8_t>& mask, int root, int Nsrc, int Ndst) {
    auto nearestStep = [Nsrc, Ndst](int step) { return (int)std::round((double)step * (double)Ndst / (double)Nsrc); };
    Retuned out;
    const int oldRoot = wrapStep(root, Nsrc);
    out.root = wrapStep(nearestStep(oldRoot), Ndst);
    const std::vector<uint8_t> src = current(mask, Nsrc);
    if (std::find(src.begin(), src.end(), 0) == src.end()) {   // every note plays
        out.mask = full(Ndst);
        return out;
    }
    // Each note from its own pitch, root + i, so rounding the root and the degree apart can't add their errors
    out.mask.assign((size_t)Ndst, 0);
    for (int i = 0; i < Nsrc; ++i) if (src[(size_t)i]) {
        out.mask[(size_t)wrapStep(nearestStep(oldRoot + i) - out.root, Ndst)] = 1;
    }
    return out;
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
