// Latch comparison tests: the cents latch (hi::dsp::QuantLatch) against the step latch it replaced
// (StepLatch.hpp), sample by sample over whole input sequences, in equal tunings where both apply.
//
// The two compare in different units, so they can't agree to the last bit, and two kinds of decision may
// differ. At each, the test checks that the difference is that kind, then the step latch takes the cents
// latch's note and the comparison goes on:
//   - a threshold decision on an input within kThresholdCents of the step latch's threshold, which the
//     step latch placed with the stickiness rounded to float steps (at most 6e-8 of 20 cents) and the
//     cents latch with the stickiness as set;
//   - the note on an input at a midpoint between two scale notes, where the step latch's float steps decided
//     and the cents latch applies its rule (TuningTable.hpp, onMidpoint and nearestAllowedNote): on a seed
//     or a jump past the neighbour where the two latches' nearest lookups disagree, which
//     TableDifferentialTests.cpp allows only within a float ulp of a midpoint, each latch must have gone
//     where its own lookup sends it; and on the float nearest a midpoint, a cents latch already on either
//     of its notes must hold it, and one arriving from elsewhere or seeding must be on its own lookup's note.
// While the notes agree, the outputs must be identical in tunings whose period is a power of 2 octaves and
// within one float ulp in others, where the step latch converted with a rounded steps-per-volt. Where the
// step latch's Pre tried to nudge from a note whose next allowed note that way is more than one step away,
// which its re-snap undid, the cents latch must play that next note, kept within the clip limit.
#include "../src/core/QuantLatch.hpp"
#include "StepLatch.hpp"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <random>
#include <string>
#include <vector>

namespace {

const double kThresholdCents = 2e-6;
// Below the sequences' highest notes, so Pre's nudges meet the bound
const float kClipLimit = 2.f;

int failures = 0;
long samples = 0, thresholdDiffs = 0, tieDiffs = 0;

void fail(const std::string& what) {
    if (failures < 20) std::fprintf(stderr, "  Latch comparison failed: %s\n", what.c_str());
    ++failures;
}

struct Config { int tuningMode; int n; float periodOct; int root; std::vector<uint8_t> mask; };

hi::dsp::TuningTable tableFor(const Config& c) {
    return hi::dsp::tableForSettings(c.tuningMode, c.n, c.n, c.periodOct, {}, c.root, c.mask);
}

struct Sequence { std::string name; std::vector<float> in; int switchAt = -1; };

int ulps(float a, float b) {
    int32_t ia, ib;
    std::memcpy(&ia, &a, 4); std::memcpy(&ib, &b, 4);
    if ((ia < 0) != (ib < 0)) return a == b ? 0 : 1 << 30;
    return std::abs(ia - ib);
}

bool powerOfTwo(float periodOct) {
    int e;
    return std::frexp(periodOct, &e) == 0.5f;
}

using hi::dsp::noteNumber;
using hi::dsp::noteOfNumber;

// The next allowed note above note number s (dir > 0) or below it, as a number.
int nextAllowed(const hi::dsp::TuningTable& t, int s, int dir) {
    return noteNumber(hi::dsp::nextAllowedNote(noteOfNumber(s, t), dir, t), t);
}

// Where a latch holding `before` goes on a move past a threshold the `dir` way, given its nearest-note
// lookup's note: the later or earlier of that note and the neighbour.
int moveTarget(const hi::dsp::TuningTable& t, int before, int dir, int nearest) {
    const int neighbour = nextAllowed(t, before, dir);
    return dir > 0 ? std::max(neighbour, nearest) : std::min(neighbour, nearest);
}

std::string where(const std::string& label, const Sequence& seq, int pos, int round, float stick, size_t i) {
    return label + ", " + seq.name + ", " + (pos ? "Post" : "Pre") + ", round mode " + std::to_string(round) +
           ", " + std::to_string((int)stick) + " cents, sample " + std::to_string(i);
}

// Runs one sequence through both latches with one round mode, stickiness and position.
void runSequence(const std::string& label, const hi::dsp::TuningTable& first, const hi::dsp::TuningTable* second,
                 int pos, int round, float stick, const Sequence& seq) {
    steplatch::Latch ref;
    hi::dsp::QuantLatch cents;
    steplatch::Settings rs; rs.table = &first; rs.quantRoundMode = round; rs.stickinessCents = stick; rs.clipLimit = kClipLimit;
    hi::dsp::LatchSettings cs; cs.table = &first; cs.quantRoundMode = round; cs.stickinessCents = stick; cs.clipLimit = kClipLimit;
    bool started = false;
    for (size_t i = 0; i < seq.in.size(); ++i) {
        if ((int)i == seq.switchAt && second) { rs.table = second; cs.table = second; }
        const hi::dsp::TuningTable& t = *cs.table;
        const float y = seq.in[i];
        ref.beginCall(rs);
        cents.beginCall(cs);
        const bool synced = started && ref.ch.latchedInit && cents.ch[0].latchedInit;
        const int before = ref.ch.latchedStep, centsBefore = synced ? noteNumber(cents.ch[0].latched, t) : 0;
        const float refOut = pos == 0 ? ref.processPre(y) : ref.processPost(y);
        const float centsOut = pos == 0 ? cents.processPre(0, y, 0) : cents.processPost(0, y);
        started = true;
        ++samples;
        const int r = ref.ch.latchedStep, c = noteNumber(cents.ch[0].latched, t);
        if (r != c) {
            bool accepted = false;
            // The nearest note, on an input where the two lookups disagree, which the table differential tests
            // allow only within a float ulp of a midpoint: each latch must have gone where its own lookup
            // sends it, on a seed that note, and on a move past a threshold the later or earlier of that
            // note and the neighbour
            const int nearRef = ref.nearest(y), nearCents = noteNumber(hi::dsp::nearestAllowedNote(y, t), t);
            if (nearRef != nearCents) {
                bool own = !synced && r == nearRef && c == nearCents;
                for (int dir : {+1, -1})
                    own = own || (synced && before == centsBefore && r == moveTarget(t, before, dir, nearRef) &&
                                  c == moveTarget(t, before, dir, nearCents));
                if (own) { accepted = true; ++tieDiffs; }
            }
            // An input on the midpoint of two neighbouring scale notes, where the step latch's float steps put
            // it on one side: a cents latch already on either note must hold it, and one arriving from
            // elsewhere, or seeding, must be on its own lookup's note
            if (!accepted) {
                const int lo = std::min(r, c), hi = std::max(r, c);
                const hi::dsp::TableNote kl = noteOfNumber(lo, t);
                const bool neighbours = nextAllowed(t, lo, +1) == hi;
                const bool onMid = hi::dsp::onMidpoint(y, (double)kl.period * t.periodCents + t.midUp[(size_t)kl.entry]);
                const bool wasOnOne = synced && before == centsBefore && (before == lo || before == hi);
                const bool byRule = wasOnOne ? c == before : c == nearCents;
                if (neighbours && onMid && byRule) { accepted = true; ++tieDiffs; }
            }
            // A threshold decision: they agreed before, and one moved while the other held, on an input at
            // the step latch's threshold
            if (!accepted && synced && before == centsBefore && (r == before || c == before)) {
                const int dir = (r != before ? r : c) > before ? +1 : -1;
                const double thr = ref.threshold(before, dir) * t.periodCents / t.size();
                if (std::fabs((double)y * 1200.0 - thr) <= kThresholdCents) { accepted = true; ++thresholdDiffs; }
            }
            if (!accepted) {
                char buf[160];
                std::snprintf(buf, sizeof buf, ": in %.9g V, step latch %d, cents latch %d", y, r, c);
                fail(where(label, seq, pos, round, stick, i) + buf);
            }
            ref.ch.latchedStep = c;           // follow the cents latch from here
            continue;
        }
        const int next = ref.nudgeDir != 0 ? nextAllowed(t, c, ref.nudgeDir) : c;
        if (pos == 0 && std::abs(next - c) > 1) {
            // The step latch tried to nudge across a gap wider than one step, which its re-snap undid: the
            // cents latch plays the next allowed note that way, kept within the clip limit, or the latched note
            const int to = noteNumber(hi::dsp::boundNote(noteOfNumber(next, t), hi::dsp::noteBounds(0.f, kClipLimit, t), t), t);
            const int played = (ref.nudgeDir > 0 ? to > c : to < c) ? to : c;
            const float want = hi::dsp::noteVolts(noteOfNumber(played, t), t);
            if (centsOut != want) {
                char buf[160];
                std::snprintf(buf, sizeof buf, ": in %.9g V, note %d, nudge %+d, cents latch %.9g V, next note %.9g V", y, c, ref.nudgeDir, centsOut, want);
                fail(where(label, seq, pos, round, stick, i) + buf);
            }
            continue;
        }
        const int d = ulps(refOut, centsOut);
        if (d != 0 && (powerOfTwo(t.periodOct) || d > 1)) {
            char buf[160];
            std::snprintf(buf, sizeof buf, ": in %.9g V, note %d, step latch %.9g V, cents latch %.9g V", y, r, refOut, centsOut);
            fail(where(label, seq, pos, round, stick, i) + buf);
        }
    }
}

std::vector<uint8_t> degMask(int n, std::initializer_list<int> degs) {
    std::vector<uint8_t> m((size_t)n, 0);
    for (int d : degs) m[(size_t)d] = 1;
    return m;
}

// The sequences for one tuning and stickiness: slow ramps over several periods, ramps reversing just inside
// and just outside each threshold, a seeded random walk, steps larger than a period, the input parked on
// each threshold and dithered by one float ulp from each side, tuned whole and half steps, scrambled and
// then a half step either side of each note, and a walk whose root changes halfway.
std::vector<Sequence> sequencesFor(const hi::dsp::TuningTable& t, float stick, std::mt19937& rng) {
    const int n = t.size();
    const float P = t.periodOct;
    const float hf = steplatch::stickinessSteps(stick, n, P);
    auto stepVolts = [&](double s) { return (float)(s * (double)P / (double)n); };
    std::vector<Sequence> out;
    {
        Sequence s; s.name = "ramp";
        const int len = 6000;
        for (int i = 0; i < len; ++i) s.in.push_back(-0.1f + 3.4f * P * (float)i / (len - 1));
        for (int i = len - 1; i >= 0; --i) s.in.push_back(-0.1f + 3.4f * P * (float)i / (len - 1));
        out.push_back(s);
    }
    {
        Sequence s; s.name = "reverse";
        for (int a = 0; a < n; ++a) {
            if (!t.allowed[(size_t)a]) continue;
            const int b = a + t.nextUp[(size_t)a];
            for (double frac : {0.5, 1.5}) {
                // with no stickiness, 0.01 steps inside or outside the midpoint
                const double past = stick == 0.f ? (frac < 1.0 ? -0.01 : 0.01) : frac * hf;
                const float up = stepVolts(0.5 * (a + b) + past), dn = stepVolts(0.5 * (a + b) - past);
                const float va = stepVolts(a), vb = stepVolts(b);
                for (int i = 0; i < 40; ++i) s.in.push_back(va + (up - va) * i / 39.f);
                for (int i = 0; i < 40; ++i) s.in.push_back(up + (va - up) * i / 39.f);
                for (int i = 0; i < 40; ++i) s.in.push_back(vb + (dn - vb) * i / 39.f);
                for (int i = 0; i < 40; ++i) s.in.push_back(dn + (vb - dn) * i / 39.f);
            }
        }
        out.push_back(s);
    }
    {
        Sequence s; s.name = "walk";
        std::normal_distribution<float> d(0.f, 0.004f);
        float v = 0.37f;
        for (int i = 0; i < 10000; ++i) { v += d(rng); if (std::fabs(v) > 4.f) v *= 0.5f; s.in.push_back(v); }
        out.push_back(s);
    }
    {
        Sequence s; s.name = "big steps";
        for (float v : {0.2f, 0.2f + 1.3f * P, 0.2f - 0.4f * P, 0.2f + 2.6f * P, -1.1f * P, 0.f})
            for (int i = 0; i < 30; ++i) s.in.push_back(v);
        out.push_back(s);
    }
    {
        // The tuning's whole and half steps as floats, as a tuned sequencer sends them, where the half steps
        // between scale notes sit within a float ulp of a midpoint: every half step within two periods of 0 in
        // a scrambled order, so most moves are jumps, then from each step in a period either side of 0 to the
        // half steps above and below it, moves to the neighbouring midpoints
        Sequence s; s.name = "tuned steps";
        const int span = 4 * n, m = 2 * span + 1;
        for (int j = 0; j < m; ++j) {
            const int k = ((j * 7919) % m + m) % m - span;
            for (int i = 0; i < 4; ++i) s.in.push_back(stepVolts(0.5 * k));
        }
        for (int step = -n; step <= n; ++step)
            for (double offset : {0.0, 0.5, -0.5})
                for (int i = 0; i < 4; ++i) s.in.push_back(stepVolts(step + offset));
        out.push_back(s);
    }
    {
        Sequence s; s.name = "parked";
        for (int a = -n; a < 2 * n; ++a) {
            const int ia = ((a % n) + n) % n;
            if (!t.allowed[(size_t)ia]) continue;
            const int b = a + t.nextUp[(size_t)ia];
            for (int side = 0; side < 2; ++side) {
                const double thr = side == 0 ? 0.5 * (a + b) + hf : 0.5 * (a + b) - hf;
                const float y0 = stepVolts(thr), from = stepVolts(side == 0 ? a : b);
                const float above = std::nextafter(y0, INFINITY), below = std::nextafter(y0, -INFINITY);
                for (int i = 0; i < 4; ++i) s.in.push_back(from);
                for (int i = 0; i < 6; ++i) {
                    s.in.push_back(y0); s.in.push_back(side == 0 ? below : above);
                    s.in.push_back(y0); s.in.push_back(side == 0 ? above : below);
                }
                for (int i = 0; i < 4; ++i) s.in.push_back(from);
            }
        }
        out.push_back(s);
    }
    return out;
}

void runMatrix() {
    const float fifth = std::log2(3.f / 2.f);
    struct Tuning { std::string name; int mode; int n; float p; std::vector<std::pair<std::string, std::vector<uint8_t>>> masks; };
    const std::vector<Tuning> tunings = {
        {"12-EDO", 0, 12, 1.f, {{"major", degMask(12, {0, 2, 4, 5, 7, 9, 11})}, {"maj7", degMask(12, {0, 4, 7, 11})}}},
        {"13-EDO", 0, 13, 1.f, {{"seven", degMask(13, {0, 2, 4, 6, 8, 10, 11})}, {"three", degMask(13, {0, 5, 9})}}},
        {"31-EDO", 0, 31, 1.f, {{"meantone", degMask(31, {0, 5, 10, 13, 18, 23, 28})}, {"three", degMask(31, {0, 10, 18})}}},
        {"120-EDO", 0, 120, 1.f, {{"MOS 7", degMask(120, {0, 22, 44, 66, 71, 93, 115})}, {"three", degMask(120, {0, 50, 70})}}},
        {"9 steps of a fifth", 1, 9, fifth, {{"five", degMask(9, {0, 2, 4, 5, 7})}, {"two", degMask(9, {0, 4})}}},
    };
    for (const Tuning& tu : tunings) {
        std::vector<std::pair<std::string, std::vector<uint8_t>>> masks = tu.masks;
        masks.insert(masks.begin(), {"chromatic", std::vector<uint8_t>((size_t)tu.n, 1)});
        for (const auto& mask : masks)
            for (int root : {0, tu.n / 2}) {
                const Config c{tu.mode, tu.n, tu.p, root, mask.second};
                Config moved = c;
                moved.root = (root + 1) % tu.n;
                const hi::dsp::TuningTable t = tableFor(c), t2 = tableFor(moved);
                const std::string label = tu.name + " " + mask.first + " root " + std::to_string(root);
                std::mt19937 rng((unsigned)(tu.n * 31 + root));
                for (float stick : {0.f, 5.f, 20.f}) {
                    std::vector<Sequence> seqs = sequencesFor(t, stick, rng);
                    Sequence change; change.name = "root change"; change.switchAt = 2500;
                    std::normal_distribution<float> d(0.f, 0.004f);
                    float v = 0.5f;
                    for (int i = 0; i < 5000; ++i) { v += d(rng); change.in.push_back(v); }
                    for (int pos = 0; pos < 2; ++pos)
                        for (int round = 0; round < 4; ++round) {
                            for (const Sequence& s : seqs) runSequence(label, t, nullptr, pos, round, stick, s);
                            runSequence(label, t, &t2, pos, round, stick, change);
                        }
                }
            }
    }
}

} // namespace

namespace pqtests {
int run_latch_comparison_tests() {
    failures = 0; samples = 0; thresholdDiffs = 0; tieDiffs = 0;
    runMatrix();
    if (failures) {
        std::fprintf(stderr, "Latch comparison tests FAILED: %d problem(s)\n", failures);
        return 1;
    }
    std::printf("Latch comparison tests: %ld samples agree, but for %ld threshold and %ld midpoint decisions of the allowed kinds.\n",
                samples, thresholdDiffs, tieDiffs);
    return 0;
}
}
