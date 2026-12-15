#include "MosScales.hpp"
#include <algorithm>
#include <climits> // INT_MAX, in findBestGenerator
#include <cmath>
#include <cstdlib>
#include <map>

namespace hi { namespace music { namespace mos {

namespace {

// The chain of `m` notes 0, g, 2g, ... in N steps, sorted, or none when two of them fall on one step.
std::vector<long long> chainNotes(long long N, long long g, int m) {
    std::vector<long long> notes;
    notes.reserve((size_t)m);
    for (long long j = 0; j < m; ++j) notes.push_back(((j * g) % N + N) % N);
    std::sort(notes.begin(), notes.end());
    if (std::adjacent_find(notes.begin(), notes.end()) != notes.end()) return std::vector<long long>();
    return notes;
}

// The steps between sorted notes in N steps, from the lowest up, the last one closing the period.
std::vector<long long> stepsBetween(const std::vector<long long>& notes, long long N) {
    std::vector<long long> steps;
    for (size_t i = 0; i < notes.size(); ++i) steps.push_back((i + 1 < notes.size() ? notes[i + 1] : N + notes[0]) - notes[i]);
    return steps;
}

// How many sizes `steps` come in, counting no further than 3.
int sizeCount(const std::vector<long long>& steps) {
    std::vector<long long> sizes;
    for (long long s : steps) {
        if (std::find(sizes.begin(), sizes.end(), s) == sizes.end()) sizes.push_back(s);
        if (sizes.size() > 2) break;
    }
    return (int)sizes.size();
}

// The bright generator of the MOS of `m` notes of generator `g` in N steps: of g and its inverse N - g, the one whose
// chain stacked up from the root gives the higher notes, which is the scale's brightest mode. Which one it is depends
// on the size: porcupine's 1L 6s and 7L 1s have opposite bright generators.
int brightOf(int N, int g, int m) {
    long long up = 0, down = 0;
    for (long long j = 0; j < m; ++j) {
        up += (j * g) % N;
        down += ((-j * g) % N + N) % N;
    }
    return up > down ? g : N - g;
}

// The MOS of `m` notes of generator `g` in N steps, which isMOS says is one: its bright generator, of g and its inverse,
// and its steps.
MosScale chainScale(int N, int g, int m) {
    const std::vector<long long> steps = stepsBetween(chainNotes(N, g, m), N);
    MosScale scale;
    scale.notes = m;
    scale.large = (int)*std::max_element(steps.begin(), steps.end());
    scale.small = (int)*std::min_element(steps.begin(), steps.end());
    scale.largeCount = (int)std::count(steps.begin(), steps.end(), (long long)scale.large);
    scale.smallCount = m - scale.largeCount;
    scale.bright = brightOf(N, g, m);
    return scale;
}

// The mode of `scale` in N steps whose root lies `down` bright generators above its chain's lowest note.
Mode modeOf(const MosScale& scale, int N, int down) {
    const int m = scale.notes;
    Mode mode;
    mode.up = m - 1 - down;
    mode.down = down;
    for (int j = 0; j < m; ++j) mode.notes.push_back((int)((((long long)(j - down) * scale.bright) % N + N) % N));
    std::sort(mode.notes.begin(), mode.notes.end());
    for (int i = 0; i < m; ++i)
        mode.pattern += ((i + 1 < m ? mode.notes[(size_t)i + 1] : N) - mode.notes[(size_t)i]) == scale.large ? 'L' : 's';
    return mode;
}

const int kIntervalCount = 10;   // the ten just intervals MOS scales take their generators from

// The ten just intervals (MOS scales in docs/design.md), then their inverses in the octave, in the same order.
const std::vector<JustInterval>& justIntervals() {
    static const std::vector<JustInterval> intervals = []{
        static const struct { const char* ratio; const char* inverse; int a, b; } kRatios[kIntervalCount] = {
            {"3/2", "4/3", 3, 2},    {"5/4", "8/5", 5, 4},     {"6/5", "5/3", 6, 5},     {"7/6", "12/7", 7, 6},
            {"8/7", "7/4", 8, 7},    {"9/8", "16/9", 9, 8},    {"10/9", "9/5", 10, 9},   {"11/9", "18/11", 11, 9},
            {"9/7", "14/9", 9, 7},   {"15/14", "28/15", 15, 14},
        };
        std::vector<JustInterval> out;
        for (const auto& r : kRatios) out.push_back(JustInterval{r.ratio, 1200.0 * std::log2((double)r.a / r.b)});
        for (const auto& r : kRatios) out.push_back(JustInterval{r.inverse, 1200.0 * std::log2(2.0 * r.b / r.a)});
        return out;
    }();
    return intervals;
}

// How far `cents` lies from its nearest interval.
double intervalDistance(double cents) { return std::fabs(nearestInterval(cents).cents - cents); }

} // namespace

int gcdInt(int a, int b) { while (b) { int t = a % b; a = b; b = t; } return a < 0 ? -a : a; }

bool isMOS(int N, int g, int m) {
    if (N < 2 || m < 2 || g <= 0 || g >= N) return false;
    if (sizeCount(stepsBetween(chainNotes(N, g, m), N)) != 2) return false;
    const long long k = 2LL * m, nudgedN = (long long)N * k;
    for (long long nudged : {(long long)g * k + 1, (long long)g * k - 1})
        if (sizeCount(stepsBetween(chainNotes(nudgedN, nudged, m), nudgedN)) != 2) return false;
    return true;
}

std::vector<MosScale> scalesOf(int N, double periodCents) {
    std::vector<MosScale> out;
    if (N < 5 || !(periodCents > 0.0)) return out;   // fewer than 5 steps hold no scale of 4 notes and fewer than N
    const double step = periodCents / N;
    // Each interval's generator pair, by its smaller generator
    std::vector<int> pairs;
    for (int i = 0; i < kIntervalCount; ++i) {
        const double cents = justIntervals()[(size_t)i].cents;
        if (cents >= periodCents) continue;
        int g = (int)(std::lround(cents / step) % N);
        g = std::min(g, N - g);
        if (g <= 0 || g == gcdInt(g, N)) continue;   // one step of N, or of N / gcd
        if (std::find(pairs.begin(), pairs.end(), g) == pairs.end()) pairs.push_back(g);
    }
    std::sort(pairs.begin(), pairs.end());
    for (int m = 4; m <= std::min(24, N - 1); ++m) {
        for (int g : pairs) {
            if (!isMOS(N, g, m)) continue;
            const MosScale scale = chainScale(N, g, m);
            if (scale.large <= 6 * scale.small) out.push_back(scale);
        }
    }
    return out;
}

std::vector<Mode> modesOf(const MosScale& scale, int N) {
    std::vector<Mode> modes;
    for (int down = 0; down < scale.notes; ++down) modes.push_back(modeOf(scale, N, down));
    return modes;
}

const char* churchName(const MosScale& scale, const Mode& mode) {
    static const char* const kNames[7] = {"Lydian", "Ionian", "Mixolydian", "Dorian", "Aeolian", "Phrygian", "Locrian"};
    if (scale.largeCount != 5 || scale.smallCount != 2 || mode.down < 0 || mode.down > 6) return nullptr;
    return kNames[mode.down];
}

const JustInterval& nearestInterval(double cents) {
    const std::vector<JustInterval>& intervals = justIntervals();
    size_t best = 0;
    for (size_t i = 1; i < intervals.size(); ++i)
        if (std::fabs(intervals[i].cents - cents) < std::fabs(intervals[best].cents - cents)) best = i;
    return intervals[best];
}

int namedGenerator(const MosScale& scale, int N, double periodCents) {
    const double step = periodCents / N;
    // In an octave the two distances are equal but for rounding, far under a millionth of a cent
    return intervalDistance(scale.dark(N) * step) < intervalDistance(scale.bright * step) - 1e-6 ? scale.dark(N) : scale.bright;
}

bool findMOS(const std::vector<uint8_t>& mask, int N, MosMode& out) {
    if (N < 2 || (int)mask.size() != N) return false;
    int m = 0;
    for (uint8_t on : mask) m += on ? 1 : 0;
    if (m < 2 || m > 24 || !mask[0]) return false;
    // The first generator whose chain through the root the scale is, if it's a MOS of it. A generator and its inverse
    // walk one chain, so either names the scale by its bright generator, and the mode by how many of those lie below
    // the root.
    for (int g = 1; g < N; ++g) {
        if (N / gcdInt(g, N) <= m) continue;   // its chain holds m different notes only within a longer cycle
        int down = 0, up = 0;
        while (down < m && mask[(size_t)((((long long)-(down + 1) * g) % N + N) % N)]) ++down;
        while (up < m && mask[(size_t)(((long long)(up + 1) * g) % N)]) ++up;
        if (down + up + 1 != m || !isMOS(N, g, m)) continue;
        out.scale = chainScale(N, g, m);
        out.mode = modeOf(out.scale, N, out.scale.bright == g ? down : up);
        return true;
    }
    return false;
}

std::string generatorLabel(const MosScale& scale, int N) {
    return "gen " + std::to_string(scale.bright) + "\\" + std::to_string(N) + " · " +
           std::to_string(scale.largeCount) + "L " + std::to_string(scale.smallCount) + "s";
}

std::string modeLabel(const MosScale& scale, const Mode& mode) {
    std::string label = std::to_string(mode.up) + "|" + std::to_string(mode.down);
    if (const char* church = churchName(scale, mode)) label += std::string(" ") + church;
    return label;
}

std::string mosLabel(const MosMode& mos, int N) {
    return "MOS " + std::to_string(mos.scale.notes) + " · " + generatorLabel(mos.scale, N) + " · " + modeLabel(mos.scale, mos.mode);
}

int findBestGenerator(int N, int m) {
    if (m < 2) return 1;
    if (m > N) m = N;
    struct Cand { int g; int diff; float dist; } best{0, INT_MAX, 1e9f};
    for (int g = 1; g < N; ++g) {
        if (gcdInt(g, N) != 1) continue;
        const std::vector<long long> chain = chainNotes(N, g, m);
        if ((int)chain.size() != m) continue;
        const std::vector<long long> steps = stepsBetween(chain, N);
        if (sizeCount(steps) > 2) continue;
        // How evenly its two step sizes are spread: the difference of their counts, 0 for one size
        std::map<long long, int> freq;
        for (long long s : steps) freq[s]++;
        const int diff = freq.size() == 1 ? 0 : std::abs(freq.begin()->second - freq.rbegin()->second);
        const float gn = (float)g / N;
        const float dist = std::min(std::fabs(gn - 7.f / 12.f), std::fabs(gn - 3.f / 12.f));
        if (diff < best.diff || (diff == best.diff && dist < best.dist)) best = {g, diff, dist};
    }
    if (best.g) return best.g;
    const int cand[2] = {std::max(1, std::min(N - 1, (int)std::lround(N * 7.0 / 12.0))),
                         std::max(1, std::min(N - 1, (int)std::lround(N * 3.0 / 12.0)))};
    for (int g : cand) {
        if (gcdInt(g, N) != 1) continue;
        if ((int)chainNotes(N, g, m).size() == m) return g;
    }
    return 1;
}

}}} // namespace hi::music::mos
