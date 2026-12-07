// Unit tests for hi::dsp::QuantLatch: the config-change detector shared by the 16 channels, the
// Schmitt step in cents, the nearest note at a midpoint, a tuning with uneven intervals, Pre's round
// modes, Directional Snap's direction tracker, and stickiness in cents, also in tunings whose period isn't an octave. The
// latch's output over whole input sequences is covered by the trajectory goldens
// (LatchTrajectoryTests.cpp) and the comparison with the step latch (LatchComparisonTests.cpp).
#include "../src/core/QuantLatch.hpp"
#include "../src/core/TuningPresets.hpp"
#include <algorithm>
#include <initializer_list>
#include <random>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    if (!ok) { std::fprintf(stderr, "  QuantLatch test failed: %s\n", what.c_str()); ++failures; }
}

// The table for an EDO with a root-relative mask.
hi::dsp::TuningTable edoTable(int n, const std::vector<uint8_t>& mask, int root = 0) {
    return hi::dsp::tableForSettings(0, n, 9, 0.f, {}, root, mask);
}

// Latch settings for a table, Nearest, stickiness 5 cents.
hi::dsp::LatchSettings settingsFor(const hi::dsp::TuningTable& table) {
    hi::dsp::LatchSettings s;
    s.table = &table;
    s.quantRoundMode = 1; s.stickinessCents = 5.f;
    return s;
}

int initialisedCount(const hi::dsp::QuantLatch& latch) {
    int n = 0;
    for (int c = 0; c < 16; ++c) n += latch.ch[c].latchedInit ? 1 : 0;
    return n;
}

// Makes `calls` process() calls as the module makes them: the detector once, then each quantized
// channel. Returns the number of calls whose detector reset any latch.
int callsThatReset(hi::dsp::QuantLatch& latch, const hi::dsp::LatchSettings& s, int channels, int calls) {
    int resets = 0;
    for (int i = 0; i < calls; ++i) {
        const int before = initialisedCount(latch);
        latch.beginCall(s);
        if (initialisedCount(latch) < before) ++resets;
        for (int c = 0; c < channels; ++c) latch.processPost(c, 0.1f * (float)c);
    }
    return resets;
}

// The detector resets every channel once per new table, never while the table holds. The module
// publishes a new table on every change to the tuning, root or scale, a mask edit or a rebuild of the
// same settings included.
void testConfigDetector() {
    const int CH = 4;
    const std::vector<uint8_t> major = {1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1};
    const std::vector<uint8_t> minor = {1, 0, 1, 1, 0, 1, 0, 1, 1, 0, 1, 0};
    const hi::dsp::TuningTable first = edoTable(12, major);
    hi::dsp::QuantLatch latch;

    callsThatReset(latch, settingsFor(first), CH, 1);
    check(initialisedCount(latch) == CH, "every quantized channel seeds its latch on its first call");
    check(callsThatReset(latch, settingsFor(first), CH, 100) == 0, "an unchanged table keeps every latch");

    struct Change { const char* name; hi::dsp::TuningTable table; };
    const Change changes[] = {
        {"root", edoTable(12, major, 2)},
        {"mask edit", edoTable(12, minor, 2)},
        {"same settings rebuilt", edoTable(12, minor, 2)},
        {"EDO", edoTable(24, std::vector<uint8_t>(24, 1))},
        {"non-octave", hi::dsp::tableForSettings(1, 24, 13, std::log2(3.f), {}, 0, std::vector<uint8_t>(13, 1))},
    };
    for (const Change& k : changes) {
        const hi::dsp::LatchSettings s = settingsFor(k.table);
        latch.beginCall(s);
        check(initialisedCount(latch) == 0, std::string(k.name) + ": a new table resets all 16 latches");
        for (int c = 0; c < CH; ++c) latch.processPost(c, 0.1f * (float)c);
        check(callsThatReset(latch, s, CH, 10) == 0, std::string(k.name) + ": a new table resets the latches only once");
    }
}

// Stickiness is set in cents, so in 9 steps of a fifth, 78 cents each, 20 cents
// holds the latched step until the input is 20 cents past the 39-cent boundary, in Pre and Post.
void testStickinessFollowsPeriod() {
    const hi::dsp::TuningTable alpha = hi::dsp::tableForSettings(1, 12, 9, std::log2(1.5f), {}, 0, std::vector<uint8_t>(9, 1));
    hi::dsp::LatchSettings s = settingsFor(alpha);
    s.stickinessCents = 20.f;
    const float boundary = 1200.f * alpha.periodOct / 18.f;   // midpoint of steps 0 and 1, in cents
    for (int pos = 0; pos < 2; ++pos) {
        const std::string where = pos == 0 ? "Pre" : "Post";
        hi::dsp::QuantLatch latch;
        auto stepAt = [&](float cents) {
            latch.beginCall(s);
            const float v = cents / 1200.f;
            if (pos == 0) latch.processPre(0, v, 0); else latch.processPost(0, v);
            return noteNumber(latch.ch[0].latched, alpha);
        };
        check(stepAt(0.f) == 0, where + ": seeds on step 0");
        check(stepAt(boundary + 18.f) == 0, where + ": holds step 0 18 cents above the boundary");
        check(stepAt(boundary + 22.f) == 1, where + ": moves up 22 cents above the boundary");
        check(stepAt(boundary - 18.f) == 1, where + ": holds step 1 18 cents below the boundary");
        check(stepAt(boundary - 22.f) == 0, where + ": moves down 22 cents below the boundary");
    }
}

using hi::dsp::TableNote;
using hi::dsp::noteNumber;

TableNote note(int entry, int period = 0) {
    TableNote k;
    k.entry = entry; k.period = period;
    return k;
}

float centsToVolts(double cents) { return (float)(cents / 1200.0); }

// schmittStep() in C minor pentatonic {0, 3, 5, 7, 10}, 12-EDO, stickiness 10 cents.
void testSchmittStep() {
    const hi::dsp::TuningTable pent = edoTable(12, {1, 0, 0, 1, 0, 1, 0, 1, 0, 0, 1, 0});
    const double hs = 10.0;
    auto step = [&](TableNote k, double cents, double stick) { return noteNumber(hi::dsp::schmittStep(k, centsToVolts(cents), stick, pent), pent); };

    // An input wavering inside the stickiness band around the C-Eb midpoint (150 cents) holds the latched
    // note, from either side.
    for (int seed : {0, 3}) {
        TableNote latched = note(seed);
        bool held = true;
        for (int k = 0; k < 240; ++k) {
            const double cents = 150.0 + 0.8 * hs * std::sin(k * 2.0 * 3.14159265358979 / 240.0);
            latched = hi::dsp::schmittStep(latched, centsToVolts(cents), hs, pent);
            held = held && noteNumber(latched, pent) == seed;
        }
        check(held, "a wobble inside the stickiness band holds note " + std::to_string(seed));
    }

    // Past the threshold the latch moves.
    check(step(note(0), 150.0 + 1.1 * hs, hs) == 3, "past the threshold the latch moves up");
    check(step(note(3), 150.0 - 1.1 * hs, hs) == 0, "past the threshold the latch moves down");

    // An input exactly on a threshold holds, and one float step past it moves. 0.125 V is exactly 150 cents,
    // and with 1200 * 2^-8 cents of stickiness the thresholds are exactly 0.125 V + 2^-8 V and 0.125 V - 2^-8 V.
    check(noteNumber(hi::dsp::schmittStep(note(0), 0.125f, 0.0, pent), pent) == 0 &&
          noteNumber(hi::dsp::schmittStep(note(3), 0.125f, 0.0, pent), pent) == 3, "an input on the midpoint, with no stickiness, holds");
    check(noteNumber(hi::dsp::schmittStep(note(0), std::nextafter(0.125f, 1.f), 0.0, pent), pent) == 3 &&
          noteNumber(hi::dsp::schmittStep(note(3), std::nextafter(0.125f, 0.f), 0.0, pent), pent) == 0, "one float step past the midpoint moves");
    const double exactStick = 1200.0 / 256.0;
    const float upThreshold = 0.125f + 1.f / 256.f, downThreshold = 0.125f - 1.f / 256.f;
    check(noteNumber(hi::dsp::schmittStep(note(0), upThreshold, exactStick, pent), pent) == 0 &&
          noteNumber(hi::dsp::schmittStep(note(3), downThreshold, exactStick, pent), pent) == 3, "an input on a threshold holds");
    check(noteNumber(hi::dsp::schmittStep(note(0), std::nextafter(upThreshold, 1.f), exactStick, pent), pent) == 3 &&
          noteNumber(hi::dsp::schmittStep(note(3), std::nextafter(downThreshold, 0.f), exactStick, pent), pent) == 0,
          "one float step past a threshold moves");

    // A midpoint a float can sit on stays exact below 0 V too: in 14-EDO with notes 8 and 13 only, the
    // midpoint of the previous period's notes is exactly -300 cents, -0.25 V, which the notes' cents from
    // 0 V would place a rounding error away.
    const hi::dsp::TuningTable fourteen = edoTable(14, {0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1});
    check(noteNumber(hi::dsp::schmittStep(note(8, -1), -0.25f, 0.0, fourteen), fourteen) == -6 &&
          noteNumber(hi::dsp::schmittStep(note(13, -1), -0.25f, 0.0, fourteen), fourteen) == -1,
          "14-EDO: an input on the midpoint below 0 V holds from either side");
    check(noteNumber(hi::dsp::schmittStep(note(8, -1), std::nextafter(-0.25f, 0.f), 0.0, fourteen), fourteen) == -1 &&
          noteNumber(hi::dsp::schmittStep(note(13, -1), std::nextafter(-0.25f, -1.f), 0.0, fourteen), fourteen) == -6,
          "14-EDO: one float step past the midpoint below 0 V moves");

    // A jump lands on the nearest allowed note in one update.
    check(step(note(0), 720.0, hs) == 7, "a jump up lands on the nearest allowed note at once");
    check(step(note(0, 1), 260.0, hs) == 3, "a jump down lands on the nearest allowed note at once");

    // A slow ramp over an octave visits every allowed note in order.
    std::vector<int> visited(1, 0);
    TableNote latched = note(0);
    for (int k = 0; k <= 1200; ++k) {
        latched = hi::dsp::schmittStep(latched, centsToVolts(k), hs, pent);
        if (noteNumber(latched, pent) != visited.back()) visited.push_back(noteNumber(latched, pent));
    }
    check(visited == std::vector<int>({0, 3, 5, 7, 10, 12}), "a slow ramp visits every allowed note in order");
}

// With no stickiness, a latch on either neighbour of a midpoint holds on the float nearest it, wherever the
// float's rounding falls: in C major, a latch on C or on D holds with C# as input, in every octave. In some
// octaves float(C#) is above the C-D midpoint and in others below, so both directions are tested.
void testMidpointHolds() {
    const hi::dsp::TuningTable cMajor = edoTable(12, {1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1});
    int above = 0, below = 0;
    for (int octave = -4; octave <= 4; ++octave) {
        const float cSharp = (float)(12 * octave + 1) / 12.f;
        ((double)cSharp * 1200.0 > 1200.0 * octave + 100.0 ? above : below)++;
        const std::string where = " with C# in octave " + std::to_string(octave);
        check(noteNumber(hi::dsp::schmittStep(note(0, octave), cSharp, 0.0, cMajor), cMajor) == 12 * octave, "a latch on C holds" + where);
        check(noteNumber(hi::dsp::schmittStep(note(2, octave), cSharp, 0.0, cMajor), cMajor) == 12 * octave + 2, "a latch on D holds" + where);
    }
    check(above > 0 && below > 0, "float(C#) falls on both sides of the midpoint in the octaves tested");
}

// A black key that sits exactly between two notes of C major, as a keyboard sends it, plays the upper
// note in every octave, wherever the float's rounding falls: after a jump to it and from a seed on it, held,
// with stickiness and with none.
void testJumpToMidpointGoesUp() {
    const hi::dsp::TuningTable cMajor = edoTable(12, {1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1});
    for (float stick : {5.f, 0.f})
        for (bool seed : {false, true})
            for (int octave = -4; octave <= 4; ++octave)
                for (int key : {1, 3, 6, 8, 10}) {               // C#, D#, F#, G#, A#: each between two scale notes
                    hi::dsp::QuantLatch latch;
                    hi::dsp::LatchSettings s = settingsFor(cMajor);
                    s.stickinessCents = stick;
                    if (!seed) {
                        const int from = 12 * octave + (key < 6 ? 11 : 0);   // a scale note a jump away
                        latch.beginCall(s);
                        latch.processPost(0, (float)from / 12.f);
                    }
                    for (int i = 0; i < 10; ++i) {
                        latch.beginCall(s);
                        latch.processPost(0, (float)(12 * octave + key) / 12.f);
                    }
                    check(noteNumber(latch.ch[0].latched, cMajor) == 12 * octave + key + 1,
                          std::string(seed ? "a seed on" : "a jump to") + " key " + std::to_string(key) + " in octave " +
                          std::to_string(octave) + " at " + std::to_string((int)stick) + " cents plays the note above it");
                }
}

// On a tuning with uneven intervals, a 5-limit just major scale, a slow ramp moves up at each midpoint
// between neighbouring notes plus the stickiness, down at each minus it, and plays each note's own pitch,
// with Root C and with Root D, which moves the tuning 200 cents up (Root moves unequal tunings).
void testUnevenTuning() {
    hi::dsp::UnequalTuning justMajor;
    for (double ratio : {1.0, 9.0 / 8.0, 5.0 / 4.0, 4.0 / 3.0, 3.0 / 2.0, 5.0 / 3.0, 15.0 / 8.0})
        justMajor.offsets.push_back(1200.0 * std::log2(ratio));
    const double stick = 5.0;
    for (int root : {0, 2})
        for (int pos = 0; pos < 2; ++pos) {
            const hi::dsp::TuningTable just = hi::dsp::unequalTable(justMajor, root, nullptr, 0);
            check(hi::dsp::checkTable(just) == nullptr, "the just major table holds the invariants");
            const double origin = 100.0 * root;
            const std::string where = std::string(pos == 0 ? "Pre" : "Post") + " with Root " + (root == 0 ? "C" : "D");
            hi::dsp::QuantLatch latch;
            hi::dsp::LatchSettings s = settingsFor(just);
            s.stickinessCents = (float)stick;
            std::vector<double> upAt, downAt;
            bool pitches = true;
            int last = 0;
            auto run = [&](double cents, std::vector<double>& movedAt) {
                latch.beginCall(s);
                const float y = centsToVolts(cents);
                const float out = pos == 0 ? latch.processPre(0, y, 0) : latch.processPost(0, y);
                const TableNote latched = latch.ch[0].latched;
                const int k = noteNumber(latched, just);
                pitches = pitches && out == centsToVolts(origin + latched.period * 1200.0 + justMajor.offsets[(size_t)latched.entry]);
                if (k != last) movedAt.push_back((double)y * 1200.0);   // the input the latch saw
                last = k;
            };
            for (int c = 0; c <= 1300 * 100; ++c) run(origin + c / 100.0, upAt);
            for (int c = 1300 * 100; c >= 0; --c) run(origin + c / 100.0, downAt);
            std::vector<double> mids;
            for (int i = 0; i < 7; ++i) mids.push_back(origin + 0.5 * (justMajor.offsets[(size_t)i] + (i < 6 ? justMajor.offsets[(size_t)i + 1] : 1200.0)));
            bool upOk = upAt.size() == 7, downOk = downAt.size() == 7;
            // each move on the first ramp step past its threshold, which is 0.01 cents plus the float's rounding
            for (size_t i = 0; upOk && i < 7; ++i) upOk = upAt[i] > mids[i] + stick && upAt[i] - 0.011 <= mids[i] + stick;
            for (size_t i = 0; downOk && i < 7; ++i) downOk = downAt[i] < mids[6 - i] - stick && downAt[i] + 0.011 >= mids[6 - i] - stick;
            check(upOk, where + ": a rising ramp moves up at each midpoint plus the stickiness");
            check(downOk, where + ": a falling ramp moves down at each midpoint minus the stickiness");
            check(pitches, where + ": each note plays its own pitch");
        }
}

// Pre's Up, Down and Directional play the next allowed note across a gap wider than one step, within the
// clip limit, in C major.
void testPreNudges() {
    const hi::dsp::TuningTable cMajor = edoTable(12, {1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1});
    // Holds `first` for a call, then plays `then` for 50 calls in Pre with round mode `round` and the clip
    // limit, and returns the output.
    auto pre = [&](int round, float clip, float first, float then) {
        hi::dsp::QuantLatch latch;
        hi::dsp::LatchSettings s = settingsFor(cMajor);
        s.quantRoundMode = round; s.clipLimit = clip;
        latch.beginCall(s);
        latch.processPre(0, first, 0);
        float out = 0.f;
        for (int i = 0; i < 50; ++i) { latch.beginCall(s); out = latch.processPre(0, then, 0); }
        return out;
    };
    const float c4 = 0.f, d4 = 2.f / 12.f, e4 = 4.f / 12.f, g4 = 7.f / 12.f;
    check(pre(2, 10.f, c4, centsToVolts(520.0)) == g4, "Pre/Up: F4+20 cents plays G4, across the F-G whole tone");
    check(pre(3, 10.f, c4, 0.25f) == d4, "Pre/Down: D#4 latches E4 and plays D4, across the D-E whole tone");
    check(pre(2, 10.f, c4, e4) == e4, "Pre/Up: an input on a note plays it");

    // Directional plays the next note while the input travels that way.
    {
        hi::dsp::QuantLatch latch;
        hi::dsp::LatchSettings s = settingsFor(cMajor);
        s.quantRoundMode = 0;
        float out = 0.f;
        for (int i = 0; i <= 100; ++i) { latch.beginCall(s); out = latch.processPre(0, centsToVolts(500.0 + 0.2 * i), 0); }
        check(out == g4, "Pre/Directional: a rise from F4 plays G4");
    }

    // The clip limit: a next note above it isn't played, and from above it Down plays the highest allowed
    // note within it.
    const float c5 = 1.f, e5 = 16.f / 12.f;
    check(pre(2, 1.f, c4, centsToVolts(1120.0)) == c5, "Pre/Up with a 1 V limit: B4+20 cents plays C5, at the limit");
    check(pre(2, 1.f, c4, centsToVolts(1220.0)) == c5, "Pre/Up with a 1 V limit: C5+20 cents stays on C5, as D5 is above the limit");
    check(pre(3, 1.f, c4, e5 - centsToVolts(20.0)) == c5, "Pre/Down with a 1 V limit: below E5 plays C5, the highest allowed note within it");

    // A change of the range limit while the latch runs takes effect on the next call.
    {
        hi::dsp::QuantLatch latch;
        hi::dsp::LatchSettings s = settingsFor(cMajor);
        s.quantRoundMode = 2;
        const float in = centsToVolts(1220.0);                 // C5+20 cents: Up plays D5 unless the limit is below it
        latch.beginCall(s);
        const float wide = latch.processPre(0, in, 0);
        s.clipLimit = 1.f;
        latch.beginCall(s);
        const float narrow = latch.processPre(0, in, 0);
        check(wide == 14.f / 12.f && narrow == c5, "a new range limit bounds Pre's neighbour from the next call");
    }

    // The range window moves with the Range offset and with the channel's period shift, so Up and Down keep
    // their neighbour on a channel past the window around 0 V, and the moved window still bounds it.
    {
        auto nudged = [&](int round, float rangeOffset, int periodShift, float in) {
            hi::dsp::QuantLatch latch;
            hi::dsp::LatchSettings s = settingsFor(cMajor);
            s.quantRoundMode = round; s.clipLimit = 1.f; s.rangeOffset = rangeOffset;
            float out = 0.f;
            for (int i = 0; i < 50; ++i) { latch.beginCall(s); out = latch.processPre(0, in, periodShift); }
            return out;
        };
        const float c6 = 2.f, d6 = 26.f / 12.f, c7 = 3.f;
        const float c6Up30 = c6 + centsToVolts(30.0), c7Up20 = c7 + centsToVolts(20.0);
        check(nudged(2, 0.f, 2, c6Up30) == d6, "Pre/Up with a 1 V limit, shifted two periods: C6+30 cents plays D6");
        check(nudged(2, 2.f, 0, c6Up30) == d6, "Pre/Up with a 1 V limit moved 2 V by the Range offset: C6+30 cents plays D6");
        check(nudged(2, 1.f, 1, c6Up30) == d6, "Pre/Up with a 1 V limit moved 1 V and shifted a period: C6+30 cents plays D6");
        check(nudged(2, 2.f, 0, c7Up20) == c7, "Pre/Up with a 1 V limit moved 2 V: C7+20 cents stays on C7, as D7 is above the window");
        const float c2Dn30 = -2.f - centsToVolts(30.0), b1 = -25.f / 12.f;
        check(nudged(3, 0.f, -2, c2Dn30) == b1, "Pre/Down with a 1 V limit, shifted down two periods: C2-30 cents plays B1");
        check(nudged(3, -2.f, 0, c2Dn30) == b1, "Pre/Down with a 1 V limit moved -2 V by the Range offset: C2-30 cents plays B1");
    }
}

// trackDirection() in 12-EDO at 48 kHz, unless a case says otherwise, with the input in cents.
void testDirectionTracker() {
    const double move = (double)hi::dsp::kDirectionMoveVolts * 1200.0;   // cents
    const int hold = (int)(hi::dsp::kDirectionHoldSec * 48000.f);
    const float sr = 48000.f;
    const hi::dsp::DirectionSizes edo12 = hi::dsp::directionSizes(100.0, sr);
    hi::dsp::QuantLatch latch;

    // A ramp of 1e-3 cents per call (about 8e-7 V per sample, like a 0.01 Hz triangle of 2 Vpp) keeps
    // rising once it has moved past the movement threshold.
    double cents = 410.0;
    int wrong = 0;
    for (int i = 0; i < 20000; ++i) {
        const int d = latch.trackDirection(0, cents, edo12);
        if (i > 20 && d != +1) ++wrong;
        cents += 1e-3;
    }
    check(wrong == 0, "a very slow rise keeps its direction");

    // Steps of half a cent every 64 calls, like an input updated at control rate, keep rising.
    wrong = 0;
    for (int i = 0; i < 2048; ++i) {
        if (i % 64 == 0) cents += 0.5;
        if (latch.trackDirection(0, cents, edo12) != +1) ++wrong;
    }
    check(wrong == 0, "a stepped rise keeps its direction");

    // Once the input stops, the direction lasts the hold time, then clears.
    cents += 0.5;
    latch.trackDirection(0, cents, edo12);
    int lastRising = -1;
    for (int i = 1; i <= hold + 10; ++i)
        if (latch.trackDirection(0, cents, edo12) == +1) lastRising = i;
    check(lastRising == hold, "a held input keeps its direction for the hold time, then none");

    // Moving back past the threshold reverses the direction.
    latch.trackDirection(0, cents + 1.0, edo12);
    check(latch.trackDirection(0, cents + 1.0 - 2.0 * move, edo12) == -1, "moving back reverses the direction");

    // A change of more than half a step in one call is a jump and clears the direction; a smaller one is
    // travel.
    check(latch.trackDirection(0, cents + 40.0, edo12) == +1, "a change of 0.4 steps is travel");
    check(latch.trackDirection(0, cents + 140.0, edo12) == 0, "a change of one step is a jump");

    // In 5-EDO, whose step is 240 cents, the jump size is capped at 50 cents: a semitone keypress is a
    // jump, and 24 cents in one call is still travel.
    {
        const hi::dsp::DirectionSizes edo5 = hi::dsp::directionSizes(240.0, sr);
        hi::dsp::QuantLatch coarse;
        const double held = 480.0;
        for (int i = 0; i < 100; ++i) coarse.trackDirection(0, held, edo5);
        check(coarse.trackDirection(0, held + 100.0, edo5) == 0, "5-EDO: a semitone keypress is a jump");
        check(coarse.trackDirection(0, held + 124.0, edo5) == +1, "5-EDO: 24 cents in one call is travel");
    }

    // The direction restarts when the tuning changes and when the channel is released: the next call
    // returns no direction and anchors at the input.
    {
        hi::dsp::QuantLatch r;
        const hi::dsp::TuningTable t12 = edoTable(12, std::vector<uint8_t>(12, 1));
        const hi::dsp::TuningTable t19 = edoTable(19, std::vector<uint8_t>(19, 1));
        r.beginCall(settingsFor(t12));
        double x = 400.0;
        for (int i = 0; i < 100; ++i) { r.trackDirection(0, x, edo12); x += 0.1; }
        check(r.trackDirection(0, x, edo12) == +1, "restart: the input is rising before the change");
        r.beginCall(settingsFor(t19));
        x += 0.1;
        check(r.trackDirection(0, x, edo12) == 0, "a changed tuning restarts the direction");
        check(r.trackDirection(0, x - 2.0 * move, edo12) == -1, "a changed tuning re-anchors the direction at the input");

        for (int i = 0; i < 100; ++i) { x += 0.1; r.trackDirection(0, x, edo12); }
        check(r.trackDirection(0, x + 0.1, edo12) == +1, "restart: the input is rising before the release");
        r.release(0);
        x += 0.2;
        check(r.trackDirection(0, x, edo12) == 0, "a released channel restarts its direction");
        check(r.trackDirection(0, x - 2.0 * move, edo12) == -1, "a released channel re-anchors the direction at the input");
    }

    // Fast LFOs keep their direction: a 10 Vpp triangle at 50 Hz in 5- and 12-EDO and at 5 Hz in
    // 120-EDO, each moving half the jump size per sample.
    struct Lfo { int N; double hz; };
    for (const Lfo& l : {Lfo{5, 50.0}, Lfo{12, 50.0}, Lfo{120, 5.0}}) {
        hi::dsp::QuantLatch fast;
        const hi::dsp::DirectionSizes sizes = hi::dsp::directionSizes(1200.0 / l.N, sr);
        const int period = (int)(48000.0 / l.hz);
        int mismatches = 0;
        for (int i = 0; i < 4 * period; ++i) {
            const int p = i % period;
            const double v = (p < period / 2) ? -5.0 + 20.0 * p / period : 5.0 - 20.0 * (p - period / 2) / period;
            const int want = (p < period / 2) ? +1 : -1;
            const int d = fast.trackDirection(0, v * 1200.0, sizes);
            if (i > 0 && p != 0 && p != period / 2 && d != want) ++mismatches;
        }
        check(mismatches == 0, std::to_string(l.N) + "-EDO: a fast LFO keeps its direction");
    }
}

// A table of listed notes, in cents from 0, with its period and the scale `mask` (every note when empty).
hi::dsp::TuningTable listedTable(const std::vector<double>& offsets, double periodCents, const std::vector<uint8_t>& mask = {}) {
    hi::dsp::TuningTable t;
    t.offsets = offsets;
    t.periodCents = periodCents;
    t.periodOct = (float)(periodCents / 1200.0);
    hi::dsp::setScale(t, mask.empty() ? nullptr : mask.data(), (int)mask.size(), 0);
    return t;
}

// A just-intonation table from its ratios, the first 1/1, and its period ratio.
hi::dsp::TuningTable ratioTable(std::initializer_list<double> ratios, double periodRatio) {
    std::vector<double> offsets;
    for (double r : ratios) offsets.push_back(1200.0 * std::log2(r));
    return listedTable(offsets, 1200.0 * std::log2(periodRatio));
}

// The limit each boundary holds: 20 cents, or 40% of the narrowest interval its two notes span. In an
// equal tuning that is the old cap, 20 cents or 40% of a step, within the rounding of its offsets; one tight
// interval lowers only the boundaries that span it.
void testStickinessLimit() {
    // The cap from before the limit was per boundary, in float
    auto oldCap = [](int n, float periodOct) { return std::min(20.f, 0.4f * 1200.f * (periodOct / (float)n)); };
    std::vector<hi::music::NonOctavePreset> equal = hi::music::nonOctavePresets();
    for (int n = 1; n <= 120; ++n) equal.push_back(hi::music::NonOctavePreset{"EDO", n, 1.f, ""});
    for (const auto& e : equal) {
        const hi::dsp::TuningTable t = hi::dsp::tableForSettings(e.periodOct == 1.f ? 0 : 1, e.steps, e.steps, e.periodOct, {}, 0,
                                                                 std::vector<uint8_t>((size_t)e.steps, 1));
        const double cap = (double)oldCap(e.steps, t.periodOct);
        bool same = std::fabs(t.maxStickiness - cap) < 2e-6;
        for (int i = 0; i < t.size(); ++i)
            same = same && std::fabs(t.maxStickUp[(size_t)i] - cap) < 2e-6 && std::fabs(t.maxStickDn[(size_t)i] - cap) < 2e-6;
        check(same, std::string(e.name) + " " + std::to_string(e.steps) + ": every boundary's limit is the old cap");
    }
    check(edoTable(12, std::vector<uint8_t>(12, 1)).maxStickiness == 20.0, "12-EDO's limit is 20 cents");
    check(edoTable(120, std::vector<uint8_t>(120, 1)).maxStickiness == 4.0, "120-EDO's limit is 40% of 10 cents");

    // 12-EDO with an extra note at 110 cents, 10 above C# and 90 below D
    std::vector<double> offsets;
    for (int i = 0; i < 12; ++i) { offsets.push_back(100.0 * i); if (i == 1) offsets.push_back(110.0); }
    const hi::dsp::TuningTable tight = listedTable(offsets, 1200.0);
    check(tight.maxStickUp[1] == 4.0 && tight.maxStickDn[2] == 4.0, "the 10-cent interval's boundary holds 4 cents");
    check(tight.maxStickUp[0] == 20.0 && tight.maxStickUp[2] == 20.0 && tight.maxStickDn[1] == 20.0, "the other boundaries hold 20 cents");
    check(tight.maxStickiness == 4.0, "the table's limit is the tight boundary's");
    auto entryAfter = [&](const hi::dsp::TuningTable& t, int from, double cents) {
        return hi::dsp::schmittStep(note(from), centsToVolts(cents), 20.0, t).entry;
    };
    check(entryAfter(tight, 0, 69.9) == 0 && entryAfter(tight, 0, 70.1) == 1, "C moves up at its midpoint plus 20 cents");
    check(entryAfter(tight, 1, 108.9) == 1 && entryAfter(tight, 1, 109.1) == 2, "C# moves up to 110 at their midpoint plus 4 cents");
    check(entryAfter(tight, 2, 175.1) == 3 && entryAfter(tight, 2, 174.9) == 2, "110 moves up to D at their midpoint plus 20 cents");
    check(entryAfter(tight, 2, 101.1) == 2 && entryAfter(tight, 2, 100.9) == 1, "110 moves down to C# at their midpoint minus 4 cents");
    // With 110 out of the scale, the C#-D boundary spans the 10-cent interval, so it holds 4 cents
    std::vector<uint8_t> mask(13, 1);
    mask[2] = 0;
    const hi::dsp::TuningTable gapped = listedTable(offsets, 1200.0, mask);
    check(entryAfter(gapped, 1, 153.9) == 1 && entryAfter(gapped, 1, 154.1) == 3, "across the gap, C# moves up to D at their midpoint plus 4 cents");
    check(gapped.maxStickiness == 4.0, "the gapped table's limit is 4 cents");
}

// At the most stickiness every allowed note of a table is reachable from both directions: from a latch on
// the allowed note below it, and on the one above it, an input on the note's own voltage moves the latch
// onto it. Every EDO and non-octave preset with every note and with seeded random scales, just major and the
// built-in just-intonation and historical tunings, and seeded random tables with intervals down to the
// 0.01-cent minimum, the last two also with Roots C#, F# and B, which move their notes off 0 V, in the periods
// at 0 V and at +-10 V, where a float's rounding is coarsest.
void testEveryNoteReachable() {
    std::mt19937 rng(20261205);
    auto randomMask = [&](int n) {
        std::vector<uint8_t> m((size_t)n, 0);
        for (auto& b : m) b = (rng() % 3 == 0) ? 1 : 0;
        m[(size_t)(rng() % (unsigned)n)] = 1;
        return m;
    };
    struct Named { std::string name; hi::dsp::TuningTable table; };
    std::vector<Named> tables;
    std::vector<hi::music::NonOctavePreset> equal = hi::music::nonOctavePresets();
    for (int n = 1; n <= 120; ++n) equal.push_back(hi::music::NonOctavePreset{"EDO", n, 1.f, ""});
    for (const auto& e : equal) {
        const int mode = e.periodOct == 1.f ? 0 : 1;
        const std::string name = std::string(e.name) + " " + std::to_string(e.steps);
        tables.push_back({name, hi::dsp::tableForSettings(mode, e.steps, e.steps, e.periodOct, {}, 0, std::vector<uint8_t>((size_t)e.steps, 1))});
        for (int k = 0; k < 2; ++k)
            tables.push_back({name + " random scale", hi::dsp::tableForSettings(mode, e.steps, e.steps, e.periodOct, {}, (int)(rng() % 12), randomMask(e.steps))});
    }
    const size_t firstListed = tables.size();
    const hi::dsp::TuningTable just = ratioTable({1.0, 9.0 / 8, 5.0 / 4, 4.0 / 3, 3.0 / 2, 5.0 / 3, 15.0 / 8}, 2.0);
    tables.push_back({"just major", just});
    for (const hi::dsp::UnequalTuning* u : hi::music::unequalPresets()) tables.push_back({u->name, hi::dsp::unequalTable(*u, 0, nullptr, 0)});
    for (int k = 0; k < 40; ++k) {
        const double period = 300.0 + (double)(rng() % 2101);
        std::vector<double> offsets = {0.0};
        for (;;) {
            const double gap = (rng() % 4 == 0) ? 0.0101 + 0.0001 * (double)(rng() % 400) : 0.0101 + 0.01 * (double)(rng() % 6000);
            if (offsets.back() + gap > period - 0.0101) break;
            offsets.push_back(offsets.back() + gap);
        }
        hi::dsp::TuningTable t = listedTable(offsets, period);
        tables.push_back({"random table " + std::to_string(k), t});
        tables.push_back({"random table " + std::to_string(k) + " random scale", listedTable(offsets, period, randomMask(t.size()))});
    }
    // The listed tables as unequal tunings with Roots C#, F# and B, so their notes count from a pitch origin
    const size_t lastListed = tables.size();
    for (size_t i = firstListed; i < lastListed; ++i) {
        const hi::dsp::TuningTable t = tables[i].table;
        hi::dsp::UnequalTuning unequal;
        unequal.offsets = t.offsets;
        unequal.periodCents = t.periodCents;
        for (int root : {1, 6, 11})
            tables.push_back({tables[i].name + " with root " + std::to_string(root), hi::dsp::unequalTable(unequal, root, t.allowed.data(), t.size())});
    }

    for (const Named& named : tables) {
        const hi::dsp::TuningTable& t = named.table;
        const char* broken = hi::dsp::checkTable(t);
        check(broken == nullptr, named.name + " holds the invariants" + (broken ? std::string(": ") + broken : ""));
        if (broken) continue;
        const int top = (int)std::floor((12000.0 - t.originCents) / t.periodCents);
        const int bottom = (int)std::floor((-12000.0 - t.originCents) / t.periodCents);
        int unreachable = 0;
        std::string first;
        for (int period : {bottom, bottom + 1, -1, 0, top - 1, top}) {
            for (int e = 0; e < t.size(); ++e) {
                TableNote k = note(e, period);
                if (!t.allowed[(size_t)e] || std::fabs(hi::dsp::noteCents(k, t)) > 12000.0) continue;
                const float v = hi::dsp::noteVolts(k, t);
                for (double stick : {20.0, 1000.0})
                    for (int dir : {-1, +1}) {
                        const TableNote from = hi::dsp::nextAllowedNote(k, dir, t);
                        if (hi::dsp::schmittStep(from, v, stick, t) != k && unreachable++ == 0)
                            first = " (note " + std::to_string(e) + " in period " + std::to_string(period) + " from " +
                                    (dir > 0 ? "above" : "below") + " at " + std::to_string((int)stick) + " cents)";
                    }
            }
        }
        check(unreachable == 0, named.name + ": every note is reachable from both directions at the most stickiness" + first);
    }

    // The same through the latch, which takes the setting as it is
    hi::dsp::LatchSettings s = settingsFor(just);
    s.stickinessCents = 20.f;
    bool reached = true;
    for (int e = 0; e < just.size(); ++e) {
        hi::dsp::QuantLatch latch;
        const TableNote k = note(e), below = hi::dsp::nextAllowedNote(k, -1, just);
        latch.beginCall(s);
        latch.processPost(0, hi::dsp::noteVolts(below, just));
        latch.beginCall(s);
        latch.processPost(0, hi::dsp::noteVolts(k, just));
        reached = reached && latch.ch[0].latched == k;
    }
    check(reached, "just major: the latch at 20 cents reaches every note from below");
}

} // namespace

namespace pqtests {

// Returns 0 when every QuantLatch unit test passes.
int run_quant_latch_tests() {
    testConfigDetector();
    testSchmittStep();
    testMidpointHolds();
    testJumpToMidpointGoesUp();
    testUnevenTuning();
    testPreNudges();
    testDirectionTracker();
    testStickinessFollowsPeriod();
    testStickinessLimit();
    testEveryNoteReachable();
    if (failures) std::fprintf(stderr, "QuantLatch tests FAILED: %d check(s)\n", failures);
    return failures ? 1 : 0;
}

} // namespace pqtests
