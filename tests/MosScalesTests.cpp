// Unit tests for the MOS scales (MOS scales and MOS detection in docs/design.md): the MOS test, the scales each tuning
// offers, their modes and the masks they write, the interval each generator row names, the SCALE box's MOS detection on
// the same test, and the labels both show.
#include "../src/core/MosScales.hpp"
#include "../src/core/ScaleMask.hpp"
#include "../src/core/TuningPresets.hpp"
#include "../src/core/TuningTable.hpp"
#include "TuningLookups.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace {

namespace mos = hi::music::mos;

int failures = 0;

void check(bool ok, const std::string& what) {
    if (!ok) { std::fprintf(stderr, "  MOS scales test failed: %s\n", what.c_str()); ++failures; }
}

std::string edoName(int edo) { return std::to_string(edo) + "-EDO"; }

std::vector<uint8_t> maskOf(int N, const std::vector<int>& steps) {
    std::vector<uint8_t> mask((size_t)N, 0);
    for (int s : steps) mask[(size_t)s] = 1;
    return mask;
}

std::string stepsText(const std::vector<int>& steps) {
    std::string out = "{";
    for (size_t i = 0; i < steps.size(); ++i) out += (i ? "," : "") + std::to_string(steps[i]);
    return out + "}";
}

// A scale's name, such as "5L 2s of 18/13".
std::string scaleName(const mos::MosScale& s, int N) {
    return std::to_string(s.largeCount) + "L " + std::to_string(s.smallCount) + "s of " + std::to_string(s.bright) + "/" +
           std::to_string(s.dark(N));
}

// The period of a non-octave preset in cents, as the Scale menu reads it from its table.
double periodCentsOf(const hi::music::NonOctavePreset& p) { return 1200.0 * (double)p.periodOct; }

// The scales `N` steps of `periodCents` offer of `notes` notes with the generator pair {g, N - g}.
std::vector<mos::MosScale> offered(int N, double periodCents, int notes, int g) {
    std::vector<mos::MosScale> out;
    for (const mos::MosScale& s : mos::scalesOf(N, periodCents))
        if (s.notes == notes && (s.bright == g || s.dark(N) == g)) out.push_back(s);
    return out;
}

// The sizes of the interval classes of the chain of `m` notes of generator `g` in N steps: whether each class, the
// intervals spanning c steps of the scale for c from 1 to m - 1, comes in exactly two sizes.
bool everyClassInTwoSizes(int N, int g, int m) {
    std::vector<int> notes;
    for (int j = 0; j < m; ++j) notes.push_back((int)(((long long)j * g) % N));
    std::sort(notes.begin(), notes.end());
    for (int c = 1; c < m; ++c) {
        std::vector<int> sizes;
        for (int i = 0; i < m; ++i) {
            const int size = (notes[(size_t)((i + c) % m)] - notes[(size_t)i] + N) % N;
            if (std::find(sizes.begin(), sizes.end(), size) == sizes.end()) sizes.push_back(size);
        }
        if (sizes.size() != 2) return false;
    }
    return true;
}

// How many step sizes the chain of `m` notes of generator G in M steps has, or 0 when two notes fall on one step.
int chainStepSizes(long long M, long long G, int m) {
    std::vector<long long> notes;
    for (long long j = 0; j < m; ++j) notes.push_back((j * G) % M);
    std::sort(notes.begin(), notes.end());
    if (std::adjacent_find(notes.begin(), notes.end()) != notes.end()) return 0;
    std::vector<long long> sizes;
    for (size_t i = 0; i < notes.size(); ++i) {
        const long long step = (i + 1 < notes.size() ? notes[i + 1] : M + notes[0]) - notes[i];
        if (std::find(sizes.begin(), sizes.end(), step) == sizes.end()) sizes.push_back(step);
    }
    return (int)sizes.size();
}

// The MOS test (MOS detection): a MOS has every interval class in two sizes, as Wilson defines it, and is its own
// generator's, so its nudge of 1/(2mN) gives the same answer as one a thousandth of a step, in every chain of 2 to 24
// notes of every generator of 2 to 120 steps. Two step sizes alone aren't enough, and an equal scale is none.
void testMosTest() {
    int mosCount = 0, notMyhill = 0, nudgeDiffers = 0;
    for (int N = 2; N <= 120; ++N)
        for (int g = 1; g < N; ++g)
            for (int m = 2; m <= std::min(24, N); ++m) {
                const bool isMos = mos::isMOS(N, g, m);
                const long long fine = 1000;
                const bool fineMos = chainStepSizes(N, g, m) == 2 && chainStepSizes(N * fine, g * fine + 1, m) == 2 &&
                                     chainStepSizes(N * fine, g * fine - 1, m) == 2;
                if (isMos != fineMos) ++nudgeDiffers;
                if (isMos) { ++mosCount; if (!everyClassInTwoSizes(N, g, m)) ++notMyhill; }
            }
    check(mosCount > 0 && notMyhill == 0, "every MOS of 2 to 120 steps has every interval class in two sizes, " +
          std::to_string(notMyhill) + " of " + std::to_string(mosCount) + " don't");
    check(nudgeDiffers == 0, "the MOS test's nudge of 1/(2mN) agrees with a thousandth of a step in every chain, " +
          std::to_string(nudgeDiffers) + " differ");

    check(!mos::isMOS(12, 7, 8), "12-EDO's eight notes of fifths, of two step sizes, are no MOS: their thirds come in three");
    check(chainStepSizes(12, 7, 8) == 2, "12-EDO's eight notes of fifths have two step sizes");
    check(!mos::isMOS(12, 7, 11) && mos::isMOS(12, 1, 11) && mos::isMOS(12, 11, 11),
          "12-EDO's eleven notes of fifths are the 1L 10s of generators 1 and 11, not of the fifth");
    check(!mos::isMOS(12, 1, 12) && !mos::isMOS(24, 2, 12) && !mos::isMOS(12, 4, 3), "equal scales are no MOS");
}

// The scales each tuning offers (MOS scales): its fifth's in 12-EDO and no more, the families its generators name in
// 22-, 31-, 53- and 120-EDO and Bohlen-Pierce, and none in 5-EDO, each a MOS of 4 to 24 notes and fewer than the
// tuning's steps, its large step at most 6 times its small one, sorted by size and then by the pair's smaller
// generator, 4143 in all over 5- to 120-EDO.
void testScalesOf() {
    const std::vector<mos::MosScale> twelve = mos::scalesOf(12, 1200.0);
    check(twelve.size() == 2 && twelve[0].notes == 5 && twelve[0].bright == 5 && twelve[0].largeCount == 2 &&
          twelve[0].smallCount == 3 && twelve[1].notes == 7 && twelve[1].bright == 7 && twelve[1].largeCount == 5 &&
          twelve[1].smallCount == 2, "12-EDO offers exactly its fifth's 2L 3s, bright generator 5, and 5L 2s, bright 7");
    check(mos::scalesOf(5, 1200.0).empty(), "5-EDO offers no MOS scale");

    const std::vector<mos::MosScale> diatonic31 = offered(31, 1200.0, 7, 18);
    check(diatonic31.size() == 1 && diatonic31[0].bright == 18 && diatonic31[0].largeCount == 5, "31-EDO offers 5L 2s from 18 steps");
    const std::vector<mos::MosScale> miracle31 = offered(31, 1200.0, 10, 3);
    check(miracle31.size() == 1 && miracle31[0].largeCount == 1 && miracle31[0].smallCount == 9, "31-EDO offers 1L 9s from 3 steps");
    const std::vector<mos::MosScale> fifths53 = offered(53, 1200.0, 12, 31);
    check(fifths53.size() == 1 && fifths53[0].largeCount == 5 && fifths53[0].smallCount == 7, "53-EDO offers 5L 7s from 31 steps");
    const std::vector<mos::MosScale> fifths120 = offered(120, 1200.0, 7, 70);
    check(fifths120.size() == 1 && fifths120[0].bright == 70 && fifths120[0].largeCount == 5,
          "120-EDO offers 5L 2s from 70 steps, which shares a factor with 120");
    const std::vector<mos::MosScale> superpyth22 = offered(22, 1200.0, 7, 13);
    check(superpyth22.size() == 1 && superpyth22[0].largeCount == 5 && superpyth22[0].large == 4 * superpyth22[0].small,
          "22-EDO offers 5L 2s from 13 steps, at 4:1");
    const std::vector<mos::MosScale> magic22 = offered(22, 1200.0, 7, 7);
    check(magic22.size() == 1 && magic22[0].largeCount == 3 && magic22[0].smallCount == 4 && magic22[0].large == 6 * magic22[0].small,
          "22-EDO offers magic's 3L 4s from 7 steps, at 6:1");
    const hi::music::NonOctavePreset& bp = pqtests::nonOctavePreset("Bohlen-Pierce");
    const std::vector<mos::MosScale> lambda = offered(bp.steps, periodCentsOf(bp), 9, 3);
    check(lambda.size() == 1 && lambda[0].largeCount == 4 && lambda[0].smallCount == 5, "Bohlen-Pierce offers the Lambda's 4L 5s from 3 steps");

    int total = 0, bad = 0, unsorted = 0;
    for (int N = 1; N <= 120; ++N) {
        const std::vector<mos::MosScale> scales = mos::scalesOf(N, 1200.0);
        total += N >= 5 ? (int)scales.size() : 0;
        for (size_t i = 0; i < scales.size(); ++i) {
            const mos::MosScale& s = scales[i];
            const bool ok = s.notes >= 4 && s.notes <= 24 && s.notes < N && mos::isMOS(N, s.bright, s.notes) &&
                            s.large <= 6 * s.small && s.small > 0 && s.largeCount + s.smallCount == s.notes &&
                            s.largeCount * s.large + s.smallCount * s.small == N;
            if (!ok) { ++bad; check(false, edoName(N) + "'s " + scaleName(s, N) + " is a MOS of 4 to 24 notes within 6:1"); }
            if (i > 0) {
                const mos::MosScale& p = scales[i - 1];
                if (p.notes > s.notes || (p.notes == s.notes && std::min(p.bright, p.dark(N)) >= std::min(s.bright, s.dark(N)))) ++unsorted;
            }
        }
    }
    check(bad == 0 && unsorted == 0, "every offered scale is a MOS of 4 to 24 notes within 6:1, sorted by size, then generator");
    check(total == 4143, "5- to 120-EDO offer 4143 MOS scales, not " + std::to_string(total));
}

// Each scale's modes (MOS scales): its m rotations, brightest first, from "m-1|0" to "0|m-1", each note of each mode at
// least as high as the next mode's and one higher, with its step pattern; 12-EDO's 5L 2s runs Lydian to Locrian.
void testModes() {
    int bad = 0;
    std::vector<std::pair<int, double>> tunings;
    for (int N = 5; N <= 120; ++N) tunings.push_back(std::make_pair(N, 1200.0));
    for (const hi::music::NonOctavePreset& p : hi::music::nonOctavePresets()) tunings.push_back(std::make_pair(p.steps, periodCentsOf(p)));
    for (const std::pair<int, double>& t : tunings) {
        const int N = t.first;
        for (const mos::MosScale& s : mos::scalesOf(N, t.second)) {
            const std::vector<mos::Mode> modes = mos::modesOf(s, N);
            bool ok = (int)modes.size() == s.notes;
            for (size_t k = 0; ok && k < modes.size(); ++k) {
                const mos::Mode& mode = modes[k];
                ok = mode.up == s.notes - 1 - (int)k && mode.down == (int)k && (int)mode.notes.size() == s.notes &&
                     mode.notes[0] == 0 && std::is_sorted(mode.notes.begin(), mode.notes.end()) &&
                     (int)mode.pattern.size() == s.notes &&
                     std::count(mode.pattern.begin(), mode.pattern.end(), 'L') == s.largeCount;
                // Its steps follow its pattern
                for (size_t i = 0; ok && i < mode.notes.size(); ++i) {
                    const int step = (i + 1 < mode.notes.size() ? mode.notes[i + 1] : N) - mode.notes[i];
                    ok = step == (mode.pattern[i] == 'L' ? s.large : s.small);
                }
                if (ok && k > 0) {
                    const std::vector<int>& brighter = modes[k - 1].notes;
                    bool higher = false;
                    for (size_t i = 0; ok && i < mode.notes.size(); ++i) {
                        ok = brighter[i] >= mode.notes[i];
                        higher = higher || brighter[i] > mode.notes[i];
                    }
                    ok = ok && higher;
                }
                if (ok) {   // a rotation of the brightest mode: its notes from one of them
                    const std::vector<int>& first = modes[0].notes;
                    bool rotation = false;
                    for (int r : first) {
                        std::vector<int> rotated;
                        for (int n : first) rotated.push_back((n - r + N) % N);
                        std::sort(rotated.begin(), rotated.end());
                        rotation = rotation || rotated == mode.notes;
                    }
                    ok = rotation;
                }
            }
            if (!ok) { ++bad; check(false, edoName(N) + "'s " + scaleName(s, N) + " lists its rotations, brightest first"); }
        }
    }
    check(bad == 0, "every scale's modes are its rotations, brightest first");

    const std::vector<mos::MosScale> twelve = mos::scalesOf(12, 1200.0);
    const std::vector<mos::Mode> church = mos::modesOf(twelve[1], 12);
    const std::vector<std::vector<int>> wantNotes = {{0, 2, 4, 6, 7, 9, 11}, {0, 2, 4, 5, 7, 9, 11}, {0, 2, 4, 5, 7, 9, 10},
        {0, 2, 3, 5, 7, 9, 10}, {0, 2, 3, 5, 7, 8, 10}, {0, 1, 3, 5, 7, 8, 10}, {0, 1, 3, 5, 6, 8, 10}};
    const char* const wantNames[] = {"Lydian", "Ionian", "Mixolydian", "Dorian", "Aeolian", "Phrygian", "Locrian"};
    bool churchOk = church.size() == 7;
    for (size_t k = 0; churchOk && k < 7; ++k) {
        const char* name = mos::churchName(twelve[1], church[k]);
        churchOk = church[k].notes == wantNotes[k] && name && std::string(name) == wantNames[k];
    }
    check(churchOk, "12-EDO's 5L 2s runs Lydian to Locrian, with their church names");
    check(church.size() > 1 && church[1].up == 5 && church[1].down == 1 && church[1].pattern == "LLsLLLs",
          "12-EDO's Ionian is 5|1, LLsLLLs");
    const std::vector<mos::Mode> pentatonic = mos::modesOf(twelve[0], 12);
    check(!pentatonic.empty() && pentatonic[0].notes == std::vector<int>({0, 3, 5, 8, 10}) && pentatonic[0].pattern == "LsLss" &&
          mos::churchName(twelve[0], pentatonic[0]) == nullptr,
          "12-EDO's 2L 3s is brightest as the minor pentatonic, LsLss, from its bright generator 5, with no church name");
}

// Each mode, picked in the Scale menu, writes its notes from the root at every root, as the quantizer plays them: every
// mode of 12-EDO's two scales and 31-EDO's 5L 2s.
void testModesWrite() {
    for (int N : {12, 31}) {
        for (const mos::MosScale& s : mos::scalesOf(N, 1200.0)) {
            if (N == 31 && !(s.notes == 7 && s.bright == 18)) continue;
            for (const mos::Mode& mode : mos::modesOf(s, N)) {
                int wrong = 0;
                for (int root = 0; root < N; ++root) {
                    const hi::dsp::TuningTable table = hi::dsp::tableForSettings(hi::dsp::kTuningEdo, N, N, 1.f, {}, root,
                                                                                hi::music::mask::fromSteps(mode.notes, N));
                    std::vector<int> want, got;
                    for (int n : mode.notes) want.push_back((root + n) % N);
                    std::sort(want.begin(), want.end());
                    for (int step = 0; step < N; ++step) if (table.allowed[(size_t)step]) got.push_back(step);
                    if (got != want) ++wrong;
                }
                check(wrong == 0, edoName(N) + "'s " + scaleName(s, N) + " mode " + std::to_string(mode.up) + "|" +
                      std::to_string(mode.down) + " plays its notes from every root");
            }
        }
    }
}

// The interval a generator row names (MOS scales): the nearest of the ten and their inverses, to the generator of the
// pair that lies nearer one, the bright one in an octave, so Bohlen-Pierce's 3 steps, 439¢, name 9/7.
void testNamedIntervals() {
    const hi::music::NonOctavePreset& bp = pqtests::nonOctavePreset("Bohlen-Pierce");
    const double bpStep = periodCentsOf(bp) / bp.steps;
    check(std::string(mos::nearestInterval(3 * bpStep).ratio) == "9/7", "Bohlen-Pierce's 3 steps, 439¢, name 9/7");
    const std::vector<mos::MosScale> bp4 = offered(bp.steps, periodCentsOf(bp), 4, 3);
    check(bp4.size() == 1 && bp4[0].bright == 10 && mos::namedGenerator(bp4[0], bp.steps, periodCentsOf(bp)) == 3,
          "Bohlen-Pierce's 1L 3s, bright generator 10 steps, names its 3 steps, nearer an interval");
    const std::vector<mos::MosScale> twelve = mos::scalesOf(12, 1200.0);
    check(twelve.size() == 2 && mos::namedGenerator(twelve[0], 12, 1200.0) == 5 && mos::namedGenerator(twelve[1], 12, 1200.0) == 7 &&
          std::string(mos::nearestInterval(500.0).ratio) == "4/3" && std::string(mos::nearestInterval(700.0).ratio) == "3/2",
          "12-EDO's 2L 3s names its bright 5 steps, 4/3, and 5L 2s its bright 7, 3/2");
    int notBright = 0;
    for (int N = 5; N <= 120; ++N)
        for (const mos::MosScale& s : mos::scalesOf(N, 1200.0))
            if (mos::namedGenerator(s, N, 1200.0) != s.bright) ++notBright;
    check(notBright == 0, "every EDO's rows name their bright generator, " + std::to_string(notBright) + " don't");
}

// MOS detection: every mode of a MOS scale, in any EDO or non-octave tuning, with the scale by its bright generator
// and the mode by how many of those climb above and below its root, as the Scale menu lists them; any generator, one
// sharing a factor with the steps included; and no scale that isn't a MOS of its own generator, nor an equal one.
void testMOSDetection() {
    struct Expect { const char* name; int N; std::vector<int> steps; int bright, largeCount, smallCount, up, down; };
    const Expect expects[] = {
        {"12-EDO Lydian",            12, {0, 2, 4, 6, 7, 9, 11}, 7, 5, 2, 6, 0},
        {"12-EDO Ionian",            12, {0, 2, 4, 5, 7, 9, 11}, 7, 5, 2, 5, 1},
        {"12-EDO Mixolydian",        12, {0, 2, 4, 5, 7, 9, 10}, 7, 5, 2, 4, 2},
        {"12-EDO Dorian",            12, {0, 2, 3, 5, 7, 9, 10}, 7, 5, 2, 3, 3},
        {"12-EDO Aeolian",           12, {0, 2, 3, 5, 7, 8, 10}, 7, 5, 2, 2, 4},
        {"12-EDO Phrygian",          12, {0, 1, 3, 5, 7, 8, 10}, 7, 5, 2, 1, 5},
        {"12-EDO Locrian",           12, {0, 1, 3, 5, 6, 8, 10}, 7, 5, 2, 0, 6},
        // 2L 3s's bright generator is the fourth, whose chain up from the root is its brightest mode
        {"12-EDO major pentatonic",  12, {0, 2, 4, 7, 9}, 5, 2, 3, 0, 4},
        {"12-EDO minor pentatonic",  12, {0, 3, 5, 7, 10}, 5, 2, 3, 3, 1},
        {"12-EDO's fifth alone",     12, {0, 7}, 7, 1, 1, 1, 0},
        {"19-EDO meantone major",    19, {0, 3, 6, 8, 11, 14, 17}, 11, 5, 2, 5, 1},
        {"31-EDO meantone major",    31, {0, 5, 10, 13, 18, 23, 28}, 18, 5, 2, 5, 1},
        {"24-EDO's 12-EDO major, from 14 steps",   24, {0, 4, 8, 10, 14, 18, 22}, 14, 5, 2, 5, 1},
        {"120-EDO's 12-EDO major, from 70 steps",  120, {0, 20, 40, 50, 70, 90, 110}, 70, 5, 2, 5, 1},
        {"12-EDO's eleven notes but B, the chain of 1 from C",           12, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10}, 11, 1, 10, 0, 10},
        {"12-EDO's eleven notes but F, the chain of 1 from F#",          12, {0, 1, 2, 3, 4, 6, 7, 8, 9, 10, 11}, 11, 1, 10, 6, 4},
    };
    for (const Expect& e : expects) {
        mos::MosMode found;
        const bool detected = mos::findMOS(maskOf(e.N, e.steps), e.N, found);
        check(detected, std::string(e.name) + " is detected as a MOS");
        if (!detected) continue;
        const mos::MosScale& s = found.scale;
        check(s.notes == (int)e.steps.size() && s.bright == e.bright && s.largeCount == e.largeCount && s.smallCount == e.smallCount,
              std::string(e.name) + " is " + std::to_string(e.largeCount) + "L " + std::to_string(e.smallCount) + "s of bright generator " +
              std::to_string(e.bright) + ", found " + scaleName(s, e.N));
        check(found.mode.up == e.up && found.mode.down == e.down && found.mode.notes == e.steps,
              std::string(e.name) + " is its mode " + std::to_string(e.up) + "|" + std::to_string(e.down) + ", found " +
              std::to_string(found.mode.up) + "|" + std::to_string(found.mode.down));
    }
    // Scales of three step sizes, even on a chain of fifths, and of two that aren't a MOS
    const std::vector<int> notMOS[] = {{0, 2, 3, 5, 7, 8, 11}, {0, 2, 4, 5, 7, 9}, {0, 2, 4, 7, 9, 11}, {0, 1, 2, 4, 6, 7, 9, 11}};
    for (const std::vector<int>& steps : notMOS) {
        mos::MosMode found;
        check(!mos::findMOS(maskOf(12, steps), 12, found), "12-EDO " + stepsText(steps) + " is not detected as a MOS");
    }
    // Every note of an EDO, an equal scale
    int equal = 0;
    for (int N = 2; N <= 24; ++N) {
        mos::MosMode found;
        if (mos::findMOS(std::vector<uint8_t>((size_t)N, 1), N, found)) { ++equal; check(false, "every note of " + edoName(N) + " is no MOS"); }
    }
    check(equal == 0, "every note of an EDO is no MOS");

    // Every mode of every offered scale is detected as that scale and mode
    std::vector<std::pair<int, double>> tunings;
    for (int N = 5; N <= 120; ++N) tunings.push_back(std::make_pair(N, 1200.0));
    for (const hi::music::NonOctavePreset& p : hi::music::nonOctavePresets()) tunings.push_back(std::make_pair(p.steps, periodCentsOf(p)));
    int modes = 0, missed = 0;
    for (const std::pair<int, double>& t : tunings) {
        const int N = t.first;
        for (const mos::MosScale& s : mos::scalesOf(N, t.second))
            for (const mos::Mode& mode : mos::modesOf(s, N)) {
                ++modes;
                mos::MosMode found;
                if (!mos::findMOS(hi::music::mask::fromSteps(mode.notes, N), N, found) || !(found.scale == s) ||
                    found.mode.down != mode.down || found.mode.up != mode.up) {
                    if (++missed <= 5)
                        check(false, edoName(N) + "'s " + scaleName(s, N) + " mode " + std::to_string(mode.up) + "|" +
                              std::to_string(mode.down) + " is detected as that scale and mode");
                }
            }
    }
    check(modes > 0 && missed == 0, "every mode of every offered scale is detected as that scale and mode, " +
          std::to_string(missed) + " of " + std::to_string(modes) + " aren't");

    // Every MOS of 2 to 24 notes detection can find, of any generator of 2 to 120 steps, the menu's or not: its
    // brightest, a middle and its darkest mode are each detected as a scale of its own notes and step counts whose mode
    // of that many generators below the root writes the scale back, so its label names the scale playing
    int chains = 0, wrong = 0;
    for (int N = 2; N <= 120; ++N)
        for (int g = 1; g < N; ++g)
            for (int m = 2; m <= 24; ++m) {
                if (N / mos::gcdInt(g, N) <= m || !mos::isMOS(N, g, m)) continue;
                ++chains;
                for (int down : {0, (m - 1) / 2, m - 1}) {
                    std::vector<int> notes;
                    for (int j = 0; j < m; ++j) notes.push_back((int)((((long long)(j - down) * g) % N + N) % N));
                    std::sort(notes.begin(), notes.end());
                    mos::MosMode found;
                    bool ok = mos::findMOS(hi::music::mask::fromSteps(notes, N), N, found) && found.scale.notes == m &&
                              (found.scale.bright == g || found.scale.dark(N) == g) &&
                              found.scale.large * found.scale.largeCount + found.scale.small * found.scale.smallCount == N &&
                              found.mode.up + found.mode.down == m - 1 && found.mode.notes == notes;
                    ok = ok && mos::modesOf(found.scale, N)[(size_t)found.mode.down].notes == notes;
                    if (!ok && ++wrong <= 5)
                        check(false, edoName(N) + "'s chain of " + std::to_string(m) + " notes of " + std::to_string(g) + " with " +
                              std::to_string(down) + " below its root is detected as its own scale and mode");
                }
            }
    check(chains > 0 && wrong == 0, "every MOS detection finds is named as the scale and mode playing, " + std::to_string(wrong) +
          " modes of " + std::to_string(chains) + " MOS chains aren't");
}

// The labels the SCALE box and the MOS scales menu show (MOS detection, MOS scales): the generator row's, a mode's with
// 5L 2s's church name and without one elsewhere, and a whole MOS's, of 2 notes and of 7.
void testLabels() {
    struct Expect { int N; std::vector<int> steps; const char* label; };
    const Expect expects[] = {
        {31, {0, 5, 8, 13, 18, 23, 26}, "MOS 7 · gen 18\\31 · 5L 2s · 3|3 Dorian"},
        {12, {0, 3, 5, 7, 10}, "MOS 5 · gen 5\\12 · 2L 3s · 3|1"},
        {12, {0, 7}, "MOS 2 · gen 7\\12 · 1L 1s · 1|0"},
    };
    for (const Expect& e : expects) {
        mos::MosMode found;
        const bool detected = mos::findMOS(maskOf(e.N, e.steps), e.N, found);
        const std::string label = detected ? mos::mosLabel(found, e.N) : std::string("none");
        check(label == e.label, edoName(e.N) + " " + stepsText(e.steps) + " is labelled \"" + e.label + "\", not \"" + label + "\"");
    }
    const std::vector<mos::MosScale> scales = mos::scalesOf(31, 1200.0);
    const mos::MosScale* meantone = nullptr;
    for (const mos::MosScale& s : scales) if (s.notes == 7 && s.bright == 18) meantone = &s;
    check(meantone && mos::generatorLabel(*meantone, 31) == "gen 18\\31 · 5L 2s", "31-EDO's meantone row reads gen 18\\31 · 5L 2s");
    if (meantone) {
        const std::vector<mos::Mode> modes = mos::modesOf(*meantone, 31);
        check(mos::modeLabel(*meantone, modes[5]) == "1|5 Phrygian", "31-EDO's meantone Phrygian reads 1|5 Phrygian");
    }
}

} // namespace

namespace pqtests {
int run_mos_scales_tests() {
    failures = 0;
    check(mos::gcdInt(53, 12) == 1 && mos::gcdInt(-24, 18) == 6, "gcdInt gives the greatest common divisor, never negative");
    testMosTest();
    testScalesOf();
    testModes();
    testModesWrite();
    testNamedIntervals();
    testMOSDetection();
    testLabels();
    if (failures) std::fprintf(stderr, "%d MOS scales test(s) failed.\n", failures);
    return failures ? 1 : 0;
}
} // namespace pqtests
