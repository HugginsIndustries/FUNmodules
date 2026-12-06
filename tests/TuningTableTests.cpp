// Unit tests for the tuning tables (src/core/TuningTable) and their publication to process()
// (src/core/TablePublisher): the generator's invariants for every EDO and TET preset, the invariant
// check, the scale arrays, the cents snap, the step lookups' tie rule, and the publisher's hand-off.
#include "../src/core/TuningTable.hpp"
#include "../src/core/TablePublisher.hpp"
#include "../src/core/EdoTetPresets.hpp"
#include <atomic>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <random>
#include <string>
#include <thread>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    if (!ok) { std::fprintf(stderr, "  Tuning table test failed: %s\n", what.c_str()); ++failures; }
}

using hi::dsp::TuningTable;

std::vector<uint8_t> degMask(int n, std::initializer_list<int> degs) {
    std::vector<uint8_t> m((size_t)n, 0);
    for (int d : degs) m[(size_t)d] = 1;
    return m;
}

TuningTable edo(int n, const std::vector<uint8_t>& mask, int root = 0) {
    return hi::dsp::makeEqualTable(n, 1200.0, mask.data(), (int)mask.size(), root);
}

const std::vector<uint8_t> kMajor = {1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1};

// Every EDO from 1 to 120 and every TET preset gives a table that holds the invariants, with its notes
// at equal steps and the TET's period exactly as the quantizer computes it.
void testGeneratedTablesHoldInvariants() {
    for (int n = 1; n <= 120; ++n) {
        const TuningTable t = hi::dsp::tableForSettings(0, n, 9, 0.f, 0, true, std::vector<uint8_t>((size_t)n, 1));
        const char* broken = hi::dsp::checkTable(t);
        check(broken == nullptr, std::to_string(n) + "-EDO holds the invariants" + (broken ? std::string(": ") + broken : ""));
        check(t.size() == n && t.periodCents == 1200.0 && t.periodOct == 1.f, std::to_string(n) + "-EDO has n notes per 1200 cents");
        bool equal = true;
        for (int i = 0; i < n; ++i) equal = equal && std::fabs(t.offsets[(size_t)i] - 1200.0 * i / n) < 1e-9;
        check(equal, std::to_string(n) + "-EDO's notes are equal steps");
    }
    std::vector<hi::music::tets::Tet> tets = hi::music::tets::carlos();
    for (const auto& tet : hi::music::tets::tetExperimental()) tets.push_back(tet);
    for (const auto& tet : tets) {
        const TuningTable t = hi::dsp::tableForSettings(1, 12, tet.steps, tet.periodOct, 0, true, std::vector<uint8_t>((size_t)tet.steps, 1));
        const char* broken = hi::dsp::checkTable(t);
        check(broken == nullptr, std::string(tet.name) + " holds the invariants" + (broken ? std::string(": ") + broken : ""));
        check(t.size() == tet.steps && t.periodOct == tet.periodOct, std::string(tet.name) + " has its steps and exact period");
    }
}

// checkTable names each broken invariant.
void testCheckTableRejectsMalformed() {
    const TuningTable good = edo(12, kMajor);
    check(hi::dsp::checkTable(good) == nullptr, "12-EDO major is valid");
    struct Case { const char* what; void (*breakIt)(TuningTable&); };
    const Case cases[] = {
        {"a period of 0", [](TuningTable& t) { t.periodCents = 0.0; }},
        {"no notes", [](TuningTable& t) { t.offsets.clear(); }},
        {"a first note above 0", [](TuningTable& t) { t.offsets[0] = 5.0; }},
        {"descending notes", [](TuningTable& t) { std::swap(t.offsets[3], t.offsets[4]); }},
        {"a last note at the period", [](TuningTable& t) { t.offsets.back() = 1200.0; }},
        {"two notes within 0.01 cents", [](TuningTable& t) { t.offsets[5] = t.offsets[4] + 0.005; }},
        {"a last note within 0.01 cents of the period", [](TuningTable& t) { t.offsets.back() = 1199.995; }},
        {"a scale of the wrong size", [](TuningTable& t) { t.allowed.pop_back(); }},
        {"a scale with no notes", [](TuningTable& t) { t.allowed.assign(t.allowed.size(), 0); }},
    };
    for (const Case& c : cases) {
        TuningTable t = good;
        c.breakIt(t);
        check(hi::dsp::checkTable(t) != nullptr, std::string("checkTable rejects ") + c.what);
    }
}

// The scale arrays: the root rotates the root-relative mask onto the notes, nextUp and nextDn count to
// the next allowed note either way, and a mask of the wrong length, an empty mask or the custom scale
// off allows every note, since a scale always keeps a note.
void testScale() {
    const TuningTable d = edo(12, kMajor, 2);          // D major: D E F# G A B C#
    std::vector<int> on;
    for (int i = 0; i < 12; ++i) if (d.allowed[(size_t)i]) on.push_back(i);
    check(on == std::vector<int>({1, 2, 4, 6, 7, 9, 11}), "D major allows C# D E F# G A B");
    check(d.nextUp[2] == 2 && d.nextDn[2] == 1, "from D the next notes are E up and C# down");
    check(d.nextUp[0] == 1 && d.nextDn[0] == 1, "from C, off the scale, the next notes are C# up and B down");
    check(d.nextUp[11] == 2 && d.nextDn[1] == 2, "nextUp and nextDn wrap across the octave");
    const TuningTable rootPast = edo(12, kMajor, 14);
    check(rootPast.allowed == d.allowed, "a root past the step count wraps");

    const TuningTable single = edo(12, degMask(12, {5}));
    check(single.nextUp[5] == 12 && single.nextDn[5] == 12, "a single note's next note is itself a period away");

    const TuningTable wrongLength = hi::dsp::makeEqualTable(12, 1200.0, kMajor.data(), 7, 0);
    const TuningTable off = hi::dsp::tableForSettings(0, 12, 9, 0.f, 0, false, kMajor);
    bool allOn = true;
    for (int i = 0; i < 12; ++i) allOn = allOn && wrongLength.allowed[(size_t)i] && off.allowed[(size_t)i] && wrongLength.nextUp[(size_t)i] == 1;
    check(allOn, "a mask of the wrong length, or the custom scale off, allows every note");

    // At every root of several step counts, allowed is the mask rotated by the root, and nextUp and nextDn
    // count to the next allowed note as a scan does.
    std::mt19937 rng(7);
    for (int n : {1, 5, 12, 31, 120}) {
        for (int m = 0; m < 3; ++m) {
            std::vector<uint8_t> mask((size_t)n, 0);
            for (auto& bit : mask) bit = (rng() % 3 == 0) ? 1 : 0;
            mask[rng() % (unsigned)n] = 1;
            for (int root = 0; root < n; ++root) {
                const TuningTable t = edo(n, mask, root);
                bool ok = true;
                for (int i = 0; i < n; ++i) {
                    ok = ok && t.allowed[(size_t)i] == mask[(size_t)(((i - root) % n + n) % n)];
                    int up = 1, dn = 1;
                    while (!mask[(size_t)(((i + up - root) % n + n) % n)]) ++up;
                    while (!mask[(size_t)(((i - dn - root) % n + n) % n)]) ++dn;
                    ok = ok && t.nextUp[(size_t)i] == up && t.nextDn[(size_t)i] == dn;
                }
                check(ok, std::to_string(n) + "-EDO at root " + std::to_string(root) + ": the scale arrays are the mask rotated by the root");
            }
        }
    }

    for (int n : {1, 12, 31}) {
        const TuningTable empty = edo(n, std::vector<uint8_t>((size_t)n, 0), 5 % n);
        const TuningTable full = edo(n, std::vector<uint8_t>((size_t)n, 1), 5 % n);
        check(empty.allowed == full.allowed && empty.nextUp == full.nextUp && empty.nextDn == full.nextDn,
              std::to_string(n) + "-EDO: an empty mask allows every note, as a full one does");
        const TuningTable emptySettings = hi::dsp::tableForSettings(0, n, 9, 0.f, 0, true, std::vector<uint8_t>((size_t)n, 0));
        check(emptySettings.allowed == full.allowed, std::to_string(n) + "-EDO: the settings' empty mask allows every note");
    }
    check(hi::dsp::playsEveryNote(nullptr, 0, 12) && hi::dsp::playsEveryNote(kMajor.data(), 7, 12) &&
          hi::dsp::playsEveryNote(std::vector<uint8_t>(12, 0).data(), 12, 12) && !hi::dsp::playsEveryNote(kMajor.data(), 12, 12),
          "a missing, wrong-length or empty mask plays every note, and a scale plays its own");
}

// tableForSettings keeps the quantizer's fallbacks.
void testSettingsFallbacks() {
    const std::vector<uint8_t> none;
    const TuningTable unsetEdo = hi::dsp::tableForSettings(0, 0, 9, 0.f, 0, true, none);
    check(unsetEdo.size() == 12 && unsetEdo.periodCents == 1200.0, "an unset EDO is 12-EDO");
    const TuningTable unsetTet = hi::dsp::tableForSettings(1, 12, 0, 0.f, 0, true, none);
    check(unsetTet.size() == 9 && unsetTet.periodOct == std::log2(3.f / 2.f), "an unset TET is 9 steps of log2(3/2) octaves");
    const TuningTable tet = hi::dsp::tableForSettings(1, 12, 13, std::log2(3.f), 0, true, none);
    check(tet.size() == 13 && tet.periodOct == std::log2(3.f) && tet.periodCents == 1200.0 * (double)std::log2(3.f),
          "a TET keeps its steps and its exact period");
}

float volts(double cents) { return (float)(cents / 1200.0); }

// snapTable: the nearest allowed note in cents, across period boundaries both ways, the upper one on
// an exact tie, and the bound's fallbacks.
void testSnapTable() {
    using hi::dsp::snapTable;
    const TuningTable chromatic = edo(12, std::vector<uint8_t>(12, 1));
    check(snapTable(0.37f, chromatic) == volts(400.0), "chromatic: 444 cents plays E");

    const TuningTable cMajor = edo(12, kMajor);
    check(snapTable(volts(1160.0), cMajor) == 1.f, "C major: B+60 cents plays the next period's C, not B");
    check(snapTable(volts(-40.0), cMajor) == 0.f && snapTable(volts(-60.0), cMajor) == volts(-100.0),
          "C major: just below C plays C, and below the midpoint B");

    const TuningTable dMajor = edo(12, kMajor, 2);      // C is off
    check(snapTable(volts(30.0), dMajor) == volts(100.0), "D major: just above C, off the scale, plays C#");
    const TuningTable eMinorTriad = edo(12, degMask(12, {4, 7, 11}));
    check(snapTable(volts(20.0), eMinorTriad) == volts(-100.0),
          "E G B: just above C, off the scale, plays the previous period's B");

    // In 4-EDO the midpoints are exact in float volts: 150 cents is 0.125 V.
    const TuningTable four = edo(4, std::vector<uint8_t>(4, 1));
    check(snapTable(0.125f, four) == 0.25f, "an exact tie above 0 V goes up");
    check(snapTable(-0.125f, four) == 0.f, "an exact tie below 0 V goes up");
    // 1/7 octave isn't exact in double, so the two notes' distances differ by rounding alone.
    const TuningTable noRoot7 = edo(7, degMask(7, {1, 2, 3, 4, 5, 6}));
    check(snapTable(0.f, noRoot7) == volts(1200.0 / 7.0), "an exact tie across a period boundary goes up despite rounding");

    check(snapTable(0.6f, cMajor, 0.5f, true) == volts(500.0), "bound 0.5 V: G above F# plays F, the highest allowed note within it");
    check(snapTable(-0.6f, cMajor, 0.5f, true) == volts(-500.0),
          "bound 0.5 V: F below -F# plays G, the lowest allowed note within it");
    const TuningTable onlyFs = edo(12, degMask(12, {6}));
    check(snapTable(0.6f, onlyFs, 0.25f, true) == 0.25f, "bound with no allowed note within it: the highest note within it");
    check(snapTable(-0.6f, onlyFs, 0.25f, true) == -0.25f, "bound with no allowed note within it, below: the lowest note within it");
}

// The step lookups' tie rule is the linear scans': an exact tie goes upward, except at a half-step
// midpoint below 0, where round() takes the step below.
void testStepTieRule() {
    const TuningTable chromatic = edo(12, std::vector<uint8_t>(12, 1));
    check(hi::dsp::nearestAllowedStep(2.5f, chromatic) == 3 && hi::dsp::nearestAllowedStep(-2.5f, chromatic) == -3,
          "chromatic half steps round away from 0");
    const TuningTable wholeTone = edo(12, degMask(12, {0, 2, 4, 6, 8, 10}));
    check(hi::dsp::nearestAllowedStep(1.f, wholeTone) == 2 && hi::dsp::nearestAllowedStep(-1.f, wholeTone) == 0,
          "an even gap's midpoint goes upward on both sides of 0");
    const TuningTable thirds = edo(12, degMask(12, {0, 3, 6, 9}));
    check(hi::dsp::nearestAllowedStep(1.5f, thirds) == 3 && hi::dsp::nearestAllowedStep(-1.5f, thirds) == -3,
          "an odd gap's midpoint goes upward above 0 and downward below it");
    check(hi::dsp::nextAllowedStep(4, +1, edo(12, kMajor)) == 5 && hi::dsp::nextAllowedStep(12, -1, edo(12, kMajor)) == 11,
          "nextAllowedStep steps to the neighbouring scale note");
    const TuningTable four = edo(4, std::vector<uint8_t>(4, 1));
    check(hi::dsp::snapEDO(-0.125f, four) == -0.25f, "snapEDO keeps round()'s step below at a half step below 0");
}

// The publisher hands process() the newest table and frees the older ones once process() moved past them.
void testPublisher() {
    hi::dsp::TablePublisher pub(edo(12, kMajor));
    check(pub.acquire().size() == 12, "acquire returns the first table");
    pub.publish(edo(19, std::vector<uint8_t>(19, 1)));
    check(pub.held() == 2, "the table process() is reading stays held");
    pub.publish(edo(31, std::vector<uint8_t>(31, 1)));
    check(pub.held() == 3, "tables published since process() last acquired stay held");
    check(pub.acquire().size() == 31, "acquire returns the newest table");
    pub.publish(edo(53, std::vector<uint8_t>(53, 1)));
    check(pub.held() == 2, "tables older than the one process() acquired are freed");
    check(pub.acquire().size() == 53, "acquire returns the newest table again");
}

// A UI thread publishing while an audio thread acquires and reads: every acquired table is whole.
void testPublisherAcrossThreads() {
    hi::dsp::TablePublisher pub(edo(12, kMajor));
    std::atomic<bool> started(false), done(false);
    long bad = 0, reads = 0;
    std::thread audio([&] {
        started.store(true, std::memory_order_release);
        while (!done.load(std::memory_order_acquire)) {
            const TuningTable& t = pub.acquire();
            const int n = t.size();
            if (n < 1 || (int)t.allowed.size() != n || t.offsets[(size_t)(n - 1)] >= t.periodCents) ++bad;
            ++reads;
        }
    });
    while (!started.load(std::memory_order_acquire)) std::this_thread::yield();
    for (int i = 0; i < 4000; ++i) pub.publish(edo(1 + i % 120, std::vector<uint8_t>((size_t)(1 + i % 120), 1)));
    done.store(true, std::memory_order_release);
    audio.join();
    check(bad == 0, "every table the audio thread acquired while the UI thread published was whole");
    pub.acquire();
    pub.publish(edo(12, kMajor));
    check(pub.held() == 2, "once the audio thread moves on, every table before its last is freed");
}

} // namespace

namespace pqtests {
int run_tuning_table_tests() {
    failures = 0;
    testGeneratedTablesHoldInvariants();
    testCheckTableRejectsMalformed();
    testScale();
    testSettingsFallbacks();
    testSnapTable();
    testStepTieRule();
    testPublisher();
    testPublisherAcrossThreads();
    if (failures) std::fprintf(stderr, "Tuning table tests: %d failed\n", failures);
    return failures ? 1 : 0;
}
}
