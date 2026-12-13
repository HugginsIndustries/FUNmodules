// Unit tests for the scale data: the built-in scale tables and the preset a mask is named after, the
// Root and Degrees menus' note names and the cents they show, MOS detection, the mask writers, and tuning
// changes, unequal tunings included.
#include "../src/core/ScaleDefs.hpp"
#include "../src/core/ScaleMask.hpp"
#include "../src/core/CentsText.hpp"
#include "../src/core/OutputUnits.hpp"
#include "../src/core/TuningPresets.hpp"
#include "TuningLookups.hpp"
#include "../src/core/QuantLatch.hpp"
#include "../src/core/PolyQuantaCore.hpp"
#include <cmath>
#include <cstdio>
#include <algorithm>
#include <cstring>
#include <random>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    if (!ok) { std::fprintf(stderr, "  Scale test failed: %s\n", what.c_str()); ++failures; }
}

std::string edoName(int edo) { return std::to_string(edo) + "-EDO"; }

std::vector<int> stepsOf(const std::vector<uint8_t>& mask) {
    std::vector<int> out;
    for (size_t i = 0; i < mask.size(); ++i) if (mask[i]) out.push_back((int)i);
    return out;
}

// The scale named `name` in `edo`'s table, or nullptr.
const hi::music::Scale* findScale(int edo, const char* name) {
    const hi::music::Scale* scales = hi::music::scalesEDO(edo);
    for (int i = 0; i < hi::music::numScalesEDO(edo); ++i)
        if (std::strcmp(scales[i].name, name) == 0) return &scales[i];
    return nullptr;
}

// Scales whose definitions give the same steps: in 53-EDO the Pythagorean major is maqām Ajam.
bool sameScaleByDefinition(int edo, const char* a, const char* b) {
    return edo == 53 && ((std::strcmp(a, "Pythagorean Major") == 0 && std::strcmp(b, "Maqām: Ajam") == 0) ||
                         (std::strcmp(a, "Maqām: Ajam") == 0 && std::strcmp(b, "Pythagorean Major") == 0));
}

// Each EDO lists exactly its own scales: the expected count, a mask of one entry per step, and no
// two scales with the same mask unless they are the same scale, so the Scale menu's header can name each.
void testTables() {
    for (int edo = 1; edo <= 120; ++edo) {
        int expected = 1;
        switch (edo) {
            case 7: expected = 16; break;
            case 12: expected = 54; break;
            case 24: expected = 12; break;
            case 31: expected = 3; break;
            case 53: expected = 26; break;
            case 72: expected = 9; break;
        }
        const int count = hi::music::numScalesEDO(edo);
        check(count == expected, edoName(edo) + " lists " + std::to_string(count) + " scales, expected " + std::to_string(expected));
        if (count != expected) continue; // a wrong count would read past the table
        const hi::music::Scale* scales = hi::music::scalesEDO(edo);
        for (int i = 0; i < count; ++i) {
            check((int)scales[i].mask.size() == edo, edoName(edo) + " \"" + scales[i].name + "\" has " +
                  std::to_string(scales[i].mask.size()) + " mask entries");
            for (int j = 0; j < i; ++j)
                check(scales[i].mask != scales[j].mask || sameScaleByDefinition(edo, scales[i].name, scales[j].name),
                      edoName(edo) + " \"" + scales[i].name + "\" has the same mask as \"" + scales[j].name + "\"");
        }
    }
}

// The repaired presets hold the steps of their scales.
void testRepairedMasks() {
    struct Expect { int edo; const char* name; std::vector<int> steps; };
    const Expect expects[] = {
        {53, "5-limit Major",           {0, 9, 17, 22, 31, 39, 48}},     // 1/1 9/8 5/4 4/3 3/2 5/3 15/8
        {53, "5-limit Minor",           {0, 9, 14, 22, 31, 36, 45}},     // 1/1 9/8 6/5 4/3 3/2 8/5 9/5
        {53, "7-limit Major",           {0, 9, 17, 22, 31, 39, 43, 48}}, // 1/1 9/8 5/4 4/3 3/2 5/3 7/4 15/8
        {53, "Harmonic Series",         {0, 9, 17, 24, 31, 37, 43, 48}}, // harmonics 8 to 15
        {53, "Pythagorean Major",       {0, 9, 18, 22, 31, 40, 49}},     // 1/1 9/8 81/64 4/3 3/2 27/16 243/128
        // Komal re is 16/15, step 5; the other flats are 6/5, 8/5 and 16/9, and tivra ma is 45/32
        {53, "Scale: Ahir Bhairav",     {0, 5, 17, 22, 31, 40, 44}},     // S r G m P D n
        {53, "Scale: Bhairav (Thaat)",  {0, 5, 17, 22, 31, 36, 49}},     // S r G m P d N
        {53, "Scale: Bhairavi (Thaat)", {0, 5, 14, 22, 31, 36, 44}},     // S r g m P d n
        {53, "Scale: Marwa (Thaat)",    {0, 5, 17, 26, 31, 40, 49}},     // S r G M# P D N
        {53, "Scale: Poorvi (Thaat)",   {0, 5, 17, 26, 31, 36, 49}},     // S r G M# P d N
        {53, "Scale: Todi (Thaat)",     {0, 5, 14, 26, 31, 36, 49}},     // S r g M# P d N
        // The 22 shrutis: 1/1 256/243 16/15 10/9 9/8 32/27 6/5 5/4 81/64 4/3 27/20 45/32 729/512 3/2
        // 128/81 8/5 5/3 27/16 16/9 9/5 15/8 243/128
        {53, "Tuning: Shruti (53-EDO — 22 positions)", {0, 4, 5, 8, 9, 13, 14, 17, 18, 22, 23, 26, 27, 31, 35, 36, 39, 40, 44, 45, 48, 49}},
        // Saba: the Saba jins on the tonic (the Bayati trichord and a diminished fourth), Hijaz on
        // its third, then the seventh from Ajam on its sixth, with the table's own Bayati and Hijaz steps
        {53, "Maqām: Saba",             {0, 7, 13, 17, 31, 35, 44}},
        {24, "Maqām: Saba",             {0, 3, 6, 8, 14, 16, 20}},
        {31, "Raga Yaman",              {0, 5, 10, 15, 18, 23, 28}},     // S R G M# P D N
        {31, "Raga Bhairav",            {0, 3, 10, 13, 18, 21, 28}},     // S r G M P d N
    };
    for (const Expect& e : expects) {
        const hi::music::Scale* s = findScale(e.edo, e.name);
        check(s != nullptr, edoName(e.edo) + " lists \"" + e.name + "\"");
        if (s) check(stepsOf(s->mask) == e.steps, edoName(e.edo) + " \"" + e.name + "\" holds its scale's steps");
    }
}

// The index of the scale named `name` in `edo`'s table, or -1.
int scaleIndexOf(int edo, const char* name) {
    const hi::music::Scale* s = findScale(edo, name);
    return s ? (int)(s - hi::music::scalesEDO(edo)) : -1;
}

// A picked preset names the scale on the Scale menu's header and ticks its row, both from
// detectMatchingScale, also when another preset holds the same notes.
void testPickedPresetNamesTheScale() {
    const char* const sameNotes[] = {"Pythagorean Major", "Maqām: Ajam"};
    for (const char* name : sameNotes) {
        const int index = scaleIndexOf(53, name);
        check(index >= 0, std::string("53-EDO lists \"") + name + "\"");
        if (index < 0) continue;
        const hi::music::Scale* picked = &hi::music::scalesEDO(53)[index];
        const hi::music::Scale* match = hi::music::scale::detectMatchingScale(hi::music::mask::fromPreset(*picked, 53), 53, index);
        check(match == picked, std::string("Picking \"") + name + "\" names it and ticks its row");
    }
    // A mask edited away from the picked preset is named after the first preset that holds it
    const hi::music::Scale* match = hi::music::scale::detectMatchingScale(
        hi::music::mask::fromPreset(*findScale(12, "Scale: Major"), 12), 12, scaleIndexOf(12, "Scale: Dorian"));
    check(match == findScale(12, "Scale: Major"), "A major mask with Dorian last picked is named \"Scale: Major\"");
}

struct Tuning { const char* name; int tuningMode; int steps; float periodOct; };

const Tuning kTunings[] = {
    {"12-EDO", 0, 12, 1.f},
    {"24-EDO", 0, 24, 1.f},
    {"a non-octave tuning of 9 steps over 1.5 octaves", 1, 9, 1.5f},
    {"9 steps of a fifth", 1, 9, std::log2(1.5f)},
    {"a non-octave tuning of 16 steps over an octave", 1, 16, 1.f},
};

// The quantizer's table for `t` with `root` and a root-relative mask.
hi::dsp::TuningTable tableFor(const Tuning& t, int root, const std::vector<uint8_t>& mask) {
    return hi::dsp::tableForSettings(t.tuningMode, t.steps, t.steps, t.periodOct, {}, root, mask);
}

// Each Degrees row names the note that sounds when only that row is on: the one step in the first
// period that the quantizer then allows, counting from C at step 0.
void testDegreeNotes() {
    for (const Tuning& t : kTunings) {
        const int N = t.steps;
        for (int root = 0; root < N; ++root) {
            for (int row = 0; row < N; ++row) {
                std::vector<uint8_t> mask((size_t)N, 0);
                mask[(size_t)row] = 1;
                const hi::dsp::TuningTable table = tableFor(t, root, mask);
                int sounding = -1;
                for (int s = 0; s < N; ++s) if (table.allowed[(size_t)s]) sounding = s;
                const double semis = sounding * 12.0 * t.periodOct / N;
                const long nearest = std::lround(semis);
                const int pitchClass = (int)(((nearest % 12) + 12) % 12);
                const hi::music::NearestNote got = hi::music::degreeNote(row, root, N, t.periodOct);
                const std::string what = std::string(t.name) + " root " + std::to_string(root) + " row " + std::to_string(row);
                check(got.pitchClass == pitchClass, what + " names pitch class " + std::to_string(got.pitchClass) +
                      ", the step that sounds is nearest " + std::to_string(pitchClass));
                check(std::fabs(got.offsetSemis - (semis - (double)nearest)) < 1e-4, what + " has the sounding step's offset");
            }
        }
    }
}

std::vector<uint8_t> maskOf(int N, const std::vector<int>& steps) {
    std::vector<uint8_t> mask((size_t)N, 0);
    for (int s : steps) mask[(size_t)s] = 1;
    return mask;
}

// Every mode of a MOS scale is detected, with the generator that stacks up from its root over most
// of the scale; a scale that isn't a MOS isn't.
void testMOSDetection() {
    struct Expect { const char* name; int N; std::vector<int> steps; int g; };
    const Expect expects[] = {
        {"12-EDO Lydian",            12, {0, 2, 4, 6, 7, 9, 11}, 7},
        {"12-EDO Ionian",            12, {0, 2, 4, 5, 7, 9, 11}, 7},
        {"12-EDO Mixolydian",        12, {0, 2, 4, 5, 7, 9, 10}, 7},
        {"12-EDO Dorian",            12, {0, 2, 3, 5, 7, 9, 10}, 5},
        {"12-EDO Aeolian",           12, {0, 2, 3, 5, 7, 8, 10}, 5},
        {"12-EDO Phrygian",          12, {0, 1, 3, 5, 7, 8, 10}, 5},
        {"12-EDO Locrian",           12, {0, 1, 3, 5, 6, 8, 10}, 5},
        {"12-EDO major pentatonic",  12, {0, 2, 4, 7, 9}, 7},
        {"12-EDO minor pentatonic",  12, {0, 3, 5, 7, 10}, 5},
        {"19-EDO meantone major",    19, {0, 3, 6, 8, 11, 14, 17}, 11},
        {"31-EDO meantone major",    31, {0, 5, 10, 13, 18, 23, 28}, 18},
    };
    for (const Expect& e : expects) {
        int m = 0, g = 0;
        const bool found = hi::music::mos::findMOS(maskOf(e.N, e.steps), e.N, m, g);
        check(found, std::string(e.name) + " is detected as a MOS");
        if (found) {
            check(m == (int)e.steps.size(), std::string(e.name) + " has " + std::to_string(e.steps.size()) + " notes, found " + std::to_string(m));
            check(g == e.g, std::string(e.name) + " has generator " + std::to_string(e.g) + ", found " + std::to_string(g));
        }
    }
    // Scales with three step sizes, even when they lie on a chain of fifths
    const std::vector<int> notMOS[] = {{0, 2, 3, 5, 7, 8, 11}, {0, 2, 4, 5, 7, 9}, {0, 2, 4, 7, 9, 11}};
    for (const std::vector<int>& steps : notMOS) {
        int m = 0, g = 0;
        std::string name = "12-EDO {";
        for (size_t i = 0; i < steps.size(); ++i) name += (i ? "," : "") + std::to_string(steps[i]);
        check(!hi::music::mos::findMOS(maskOf(12, steps), 12, m, g), name + "} is not detected as a MOS");
    }
}

// The steps the quantizer allows in the first period of an EDO with `root` and `mask`.
std::vector<int> allowedSteps(int N, int root, const std::vector<uint8_t>& mask) {
    const Tuning t = {"", 0, N, 1.f};
    const hi::dsp::TuningTable table = tableFor(t, root, mask);
    std::vector<int> out;
    for (int s = 0; s < N; ++s) if (table.allowed[(size_t)s]) out.push_back(s);
    return out;
}

// The steps `degrees` steps above `root`, sorted.
std::vector<int> stepsAbove(int N, int root, const std::vector<int>& degrees) {
    std::vector<int> out;
    for (int d : degrees) out.push_back((root + d) % N);
    std::sort(out.begin(), out.end());
    return out;
}

// Checks that `mask`, written for `root`, makes the quantizer allow exactly the steps `degrees` above it.
void checkWriter(const std::string& writer, int N, int root, const std::vector<uint8_t>& mask, const std::vector<int>& degrees) {
    check(allowedSteps(N, root, mask) == stepsAbove(N, root, degrees),
          writer + " in " + edoName(N) + " at root " + std::to_string(root) + " allows the scale's steps above the root");
}

// Every mask writer stores the scale root-relative, so at each root the quantizer allows the scale's
// steps above that root.
void testMaskWriters() {
    namespace mask = hi::music::mask;
    const std::vector<int> major = {0, 2, 4, 5, 7, 9, 11};
    const std::vector<int> rast24 = {0, 4, 7, 10, 14, 18, 21};
    for (int root = 0; root < 12; ++root) {
        checkWriter("Preset \"Scale: Major\"", 12, root, mask::fromPreset(*findScale(12, "Scale: Major"), 12), major);
        checkWriter("MOS preset generator 7, 7 notes", 12, root, mask::fromSteps(hi::music::mos::generateCycle(12, 7, 7), 12), {0, 2, 4, 6, 7, 9, 11});
        checkWriter("Select aligned 12-EDO notes", 12, root, mask::aligned12(12), {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11});
        checkWriter("Select All Notes", 12, root, mask::full(12), {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11});
        checkWriter("Clear to Root", 12, root, mask::rootOnly(12), {0});
        checkWriter("Invert Selection of major", 12, root, mask::inverted(maskOf(12, major), 12), {1, 3, 6, 8, 10});
        std::vector<uint8_t> toggledMask = mask::rootOnly(12);
        for (int d : major) if (d != 0) toggledMask = mask::toggled(toggledMask, 12, d);
        checkWriter("Degrees rows of major", 12, root, toggledMask, major);

        // An EDO change to a multiple keeps the scale and the root on their pitches
        const mask::Retuned to24 = mask::retuned(maskOf(12, major), root, 12, 24);
        check(to24.root == 2 * root, "12- to 24-EDO keeps root " + std::to_string(root) + " on the same pitch");
        checkWriter("12-EDO major changed to 24-EDO", 24, to24.root, to24.mask, {0, 4, 8, 10, 14, 18, 22});
    }
    for (int root = 0; root < 24; ++root) {
        checkWriter("Preset \"Maqām: Rast\"", 24, root, mask::fromPreset(*findScale(24, "Maqām: Rast"), 24), rast24);
        checkWriter("MOS preset generator 7, 7 notes", 24, root, mask::fromSteps(hi::music::mos::generateCycle(24, 7, 7), 24), {0, 4, 7, 11, 14, 18, 21});
        // With 24-EDO and root 1 the aligned notes are the odd steps (Aligned notes follow the root)
        checkWriter("Select aligned 12-EDO notes", 24, root, mask::aligned12(24), {0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22});
        checkWriter("Invert Selection of Rast", 24, root, mask::inverted(maskOf(24, rast24), 24),
                    {1, 2, 3, 5, 6, 8, 9, 11, 12, 13, 15, 16, 17, 19, 20, 22, 23});
        std::vector<uint8_t> toggledMask = mask::rootOnly(24);
        for (int d : rast24) if (d != 0) toggledMask = mask::toggled(toggledMask, 24, d);
        checkWriter("Degrees rows of Rast", 24, root, toggledMask, rast24);
    }
    for (int root = 0; root < 53; ++root)
        checkWriter("Select aligned 12-EDO notes", 53, root, mask::aligned12(53), {0, 9, 22, 31, 44});
    check(allowedSteps(24, 1, mask::aligned12(24)) == std::vector<int>({1, 3, 5, 7, 9, 11, 13, 15, 17, 19, 21, 23}),
          "24-EDO aligned notes at root 1 are the odd steps");

    // A note that rounds up to the new tuning's step count wraps to the period's start, a period up
    check(stepsOf(mask::retuned(maskOf(12, {0, 11}), 0, 12, 5).mask) == std::vector<int>({0}),
          "12- to 5-EDO moves B onto C, a period up");
    check(stepsOf(mask::retuned(maskOf(12, major), 0, 12, 5).mask) == std::vector<int>({0, 1, 2, 3, 4}),
          "12-EDO major in 5-EDO plays every step, B on C");
    check(stepsOf(mask::retuned(maskOf(12, major), 0, 12, 19).mask) == std::vector<int>({0, 3, 6, 8, 11, 14, 17}),
          "12-EDO C major in 19-EDO plays its nearest steps");
}

// Switching between EDO and non-octave tunings carries the scale over by each note's position in the
// period (Scales keep their shape across tunings): between every pair of 1- to 60-step tunings with seeded
// random scales and roots, every note of the new scale lies within half a new step of an old note's pitch,
// around the period, every old note lands on one, and the root on its nearest step. A scale that plays every
// note plays every note of the new tuning.
void testTuningChangesKeepTheShape() {
    namespace mask = hi::music::mask;
    std::mt19937 rng(1205);
    // Whether step a of na and step b of nb are within half a step of nb of each other, around the period
    auto near = [](int a, int na, int b, int nb) {
        double d = std::fabs((double)a / na - (double)b / nb);
        d -= std::floor(d);
        d = std::min(d, 1.0 - d);
        return d <= 0.5 / nb + 1e-12;
    };
    int far = 0;
    std::string first;
    for (int from = 1; from <= 60; ++from)
        for (int to = 1; to <= 60; ++to) {
            std::vector<uint8_t> m((size_t)from, 0);
            for (auto& bit : m) bit = (rng() % 3 == 0) ? 1 : 0;
            m[0] = 1;
            const int root = (int)(rng() % (unsigned)from);
            const mask::Retuned r = mask::retuned(m, root, from, to);
            if (std::find(m.begin(), m.end(), 0) == m.end()) continue;   // every note: checked below
            const std::string where = std::to_string(from) + " to " + std::to_string(to) + " at root " + std::to_string(root);
            for (int j = 0; j < to; ++j) {
                if (!r.mask[(size_t)j]) continue;
                bool fromOld = false;
                for (int i = 0; i < from; ++i) fromOld = fromOld || (m[(size_t)i] && near(root + i, from, r.root + j, to));
                if (!fromOld && far++ == 0) first = where + ": new degree " + std::to_string(j);
            }
            for (int i = 0; i < from; ++i) {
                if (!m[(size_t)i]) continue;
                bool landed = false;
                for (int j = 0; j < to; ++j) landed = landed || (r.mask[(size_t)j] && near(root + i, from, r.root + j, to));
                if (!landed && far++ == 0) first = where + ": degree " + std::to_string(i);
            }
            if (!near(root, from, r.root, to) && far++ == 0) first = where + ": the root";
        }
    check(far == 0, "a tuning change keeps every note and the root within half a new step of their pitches" + (first.empty() ? "" : " (" + first + ")"));

    // With root F#, C lands on 19-EDO's C, not a step above it
    const mask::Retuned fSharp = mask::retuned(maskOf(12, {0, 6}), 6, 12, 19);
    check(fSharp.root == 10 && fSharp.mask[9] && !fSharp.mask[10], "12-EDO F# and C in 19-EDO play steps 10 and 0");

    // A scale that plays every note, empty or full, plays every note of the new tuning
    bool everyNote = true;
    for (int from : {1, 9, 12, 31})
        for (int to : {5, 12, 13, 53})
            for (const std::vector<uint8_t>& m : {std::vector<uint8_t>(), maskOf(from, {}), std::vector<uint8_t>((size_t)from, 1)}) {
                const mask::Retuned r = mask::retuned(m, 1 % from, from, to);
                everyNote = everyNote && stepsOf(mask::current(r.mask, to)).size() == (size_t)to;
            }
    check(everyNote, "a scale that plays every note keeps playing every note, as a new module's empty scale going to Bohlen-Pierce");

    // 12-EDO C major to Carlos Alpha, 9 steps of about a fifth, plays 7 of its steps, not all 9
    const std::vector<int> major = {0, 2, 4, 5, 7, 9, 11};
    const mask::Retuned alpha = mask::retuned(maskOf(12, major), 0, 12, 9);
    check(alpha.root == 0 && stepsOf(alpha.mask) == std::vector<int>({0, 2, 3, 4, 5, 7, 8}), "12-EDO C major in Carlos Alpha holds its shape");
    const Tuning alphaTuning = {"Carlos Alpha", 1, 9, hi::music::defaultNonOctavePreset().periodOct};
    const hi::dsp::TuningTable alphaTable = tableFor(alphaTuning, alpha.root, alpha.mask);
    int playing = 0;
    for (uint8_t a : alphaTable.allowed) playing += a;
    check(playing == 7, "C major carried to Carlos Alpha plays 7 of its 9 steps");
}

hi::music::mask::TuningShape equalShape(int n, double periodCents = 1200.0) {
    return hi::music::mask::shapeOf(hi::dsp::makeEqualTable(n, periodCents, nullptr, 0, 0), false);
}
// The shape of the built-in unequal tuning named `name`.
hi::music::mask::TuningShape unequalShape(const std::string& name) {
    return hi::music::mask::shapeOf(hi::dsp::unequalTable(pqtests::builtIn(name), 0, nullptr, 0), true);
}

// Switching into and out of an unequal tuning carries the scale over by position in the period (Scales keep
// their shape across tunings): into an unequal tuning the root goes to the 12-EDO note nearest its position
// and each note keeps its interval above it, landing on the tuning's nearest note; out of one, the root and
// each note go to the step nearest their pitch, the root's 12-EDO pitch plus the note's offset.
void testUnequalTuningChanges() {
    namespace mask = hi::music::mask;
    std::mt19937 rng(20261206);
    // 1,200 seeded 12-EDO scales, 20 at each root for each 12-note built-in tuning, carry into it note for note
    // and back unchanged, since each of their notes lies within 30 cents of 12-EDO's
    int changed = 0;
    std::string first;
    for (const char* name : {"Pythagorean", "5-limit just", "Quarter-comma meantone", "Werckmeister III", "Vallotti"}) {
        const mask::TuningShape twelve = equalShape(12), tuning = unequalShape(name);
        for (int root = 0; root < 12; ++root)
            for (int k = 0; k < 20; ++k) {
                std::vector<uint8_t> m(12, 0);
                for (auto& bit : m) bit = (rng() % 2) ? 1 : 0;
                m[(size_t)(rng() % 12)] = 1;
                const mask::Retuned in = mask::retuned(m, root, twelve, tuning);
                const mask::Retuned back = mask::retuned(in.mask, in.root, tuning, twelve);
                if ((in.root != root || in.mask != m || back.root != root || back.mask != m) && changed++ == 0)
                    first = std::string(" (") + name + " at root " + std::to_string(root) + ")";
            }
    }
    check(changed == 0, "seeded 12-EDO scales carry into the 12-note built-in tunings note for note, and back unchanged" + first);

    const std::vector<uint8_t> major = maskOf(12, {0, 2, 4, 5, 7, 9, 11});
    // 12-EDO C major into the harmonic tunings: the harmonics nearest its notes
    const mask::Retuned otonal = mask::retuned(major, 0, equalShape(12), unequalShape("Otonal 8–16"));
    check(otonal.root == 0 && stepsOf(otonal.mask) == std::vector<int>({0, 1, 2, 3, 4, 5, 7}),
          "12-EDO C major in Otonal 8–16 plays 1/1 9/8 5/4 11/8 3/2 13/8 15/8");
    const mask::Retuned utonal = mask::retuned(major, 0, equalShape(12), unequalShape("Utonal 16–8"));
    check(utonal.root == 0 && stepsOf(utonal.mask) == std::vector<int>({0, 2, 3, 4, 5, 6}), "12-EDO C major in Utonal 16–8 plays six of its notes");
    // Into the tritave the scale stretches, but an unequal tuning's root keeps its name: D, 2/12 of the octave,
    // is Root D, 2/12 of the tritave
    const mask::Retuned odd = mask::retuned(major, 2, equalShape(12), unequalShape("Odd harmonics"));
    check(odd.root == 2 && stepsOf(odd.mask) == std::vector<int>({0, 1, 2}), "12-EDO D major in Odd harmonics is on D with all three notes");

    // Pythagorean major into 53-EDO is 53-EDO's Pythagorean Major, and into 19-EDO its major seventh, 1109.8
    // cents, is nearer step 18 than step 17
    const mask::TuningShape pythagorean = unequalShape("Pythagorean");
    const mask::Retuned in53 = mask::retuned(major, 0, pythagorean, equalShape(53));
    const hi::music::Scale* pythagoreanMajor53 = findScale(53, "Pythagorean Major");
    check(pythagoreanMajor53 && in53.root == 0 && in53.mask == pythagoreanMajor53->mask, "Pythagorean major in 53-EDO is its Pythagorean Major");
    const mask::Retuned in19 = mask::retuned(major, 0, pythagorean, equalShape(19));
    check(stepsOf(in19.mask) == std::vector<int>({0, 3, 6, 8, 11, 14, 18}), "Pythagorean major in 19-EDO plays each note's nearest step");

    // A root that a finer EDO left above 11 lands on the 12-EDO note nearest it: 24-EDO's step 22 is B
    const mask::Retuned fromB = mask::retuned(maskOf(24, {0, 8, 14}), 22, equalShape(24), pythagorean);
    check(fromB.root == 11 && stepsOf(fromB.mask) == std::vector<int>({0, 4, 7}), "24-EDO step 22 is Root B in Pythagorean");
    // The root lands on the tuning's first note, though the tuning moves with Root: from 24-EDO step 1, 50
    // cents, Root rounds to C# and the old root, 50 cents below it, is nearer Pythagorean's B, 90 cents below
    const mask::Retuned fromQuarter = mask::retuned(maskOf(24, {0, 8, 14}), 1, equalShape(24), pythagorean);
    check(fromQuarter.root == 1 && fromQuarter.mask[0], "24-EDO's quarter tone above C is Root C#, with the root on the first note");
    bool rootFirst = true;
    for (int k = 0; k < 200; ++k) {
        const int n = 1 + (int)(rng() % 60);
        std::vector<uint8_t> m((size_t)n, 0);
        for (auto& bit : m) bit = (rng() % 3 == 0) ? 1 : 0;
        m[0] = 1;
        for (const char* name : {"Pythagorean", "Otonal 8–16", "Odd harmonics", "Quarter-comma meantone"})
            rootFirst = rootFirst && mask::retuned(m, (int)(rng() % (unsigned)n), equalShape(n), unequalShape(name)).mask[0];
    }
    check(rootFirst, "a scale with its root on keeps it on the unequal tuning's first note");

    // A scale that plays every note plays every note of the new tuning, both ways
    bool everyNote = true;
    for (const std::vector<uint8_t>& m : {std::vector<uint8_t>(), mask::full(12), maskOf(12, {})})
        everyNote = everyNote && mask::retuned(m, 3, equalShape(12), unequalShape("Otonal 8–16")).mask == mask::full(8);
    for (const std::vector<uint8_t>& m : {std::vector<uint8_t>(), mask::full(8), maskOf(5, {0, 2})})
        everyNote = everyNote && mask::retuned(m, 3, unequalShape("Otonal 8–16"), equalShape(31)).mask == mask::full(31);
    check(everyNote, "a scale that plays every note keeps playing every note into and out of an unequal tuning");

    // Between EDO and non-octave tunings the shapes give retuned by step counts, bit for bit
    bool same = true;
    for (int from : {5, 12, 19, 31})
        for (int to : {7, 12, 13, 53}) {
            const std::vector<uint8_t> m = maskOf(from, {0, 1, 3});
            const mask::Retuned a = mask::retuned(m, 2, equalShape(from), equalShape(to, 1901.955));
            const mask::Retuned b = mask::retuned(m, 2, from, to);
            same = same && a.root == b.root && a.mask == b.mask;
        }
    check(same, "EDO and non-octave tuning changes are as before");
}

// Switches between non-octave and unequal tunings, both ways, and between unequal tunings, carry the scale
// over and back: the root by its position in the period, each note by its interval above the root.
void testNonOctaveAndUnequalSwitches() {
    namespace mask = hi::music::mask;
    const std::vector<uint8_t> major = maskOf(12, {0, 2, 4, 5, 7, 9, 11});
    const hi::music::NonOctavePreset& alpha = hi::music::defaultNonOctavePreset();
    const mask::TuningShape twelve = equalShape(12), alphaShape = equalShape(alpha.steps, 1200.0 * (double)alpha.periodOct);
    const mask::TuningShape bohlenPierce = equalShape(13, 1200.0 * std::log2(3.0)), pythagorean = unequalShape("Pythagorean");

    // 12-EDO C major in Carlos Alpha, then in Pythagorean: Alpha's notes, k steps of 77.97 cents in its
    // 701.7-cent period, stretched to the octave, 133.3k cents, each on Pythagorean's nearest note
    const mask::Retuned inAlpha = mask::retuned(major, 0, twelve, alphaShape);
    const mask::Retuned fromAlpha = mask::retuned(inAlpha.mask, inAlpha.root, alphaShape, pythagorean);
    check(fromAlpha.root == 0 && stepsOf(fromAlpha.mask) == std::vector<int>({0, 3, 4, 5, 7, 9, 11}),
          "C major by way of Carlos Alpha in Pythagorean plays 0 3 4 5 7 9 11");
    // The root goes by position: 12-EDO's D, half way between Alpha's steps 1 and 2, takes step 2, and Alpha's
    // step 2, 2/9 of its period, is 2/9 of the octave in Pythagorean, 267 cents, nearest D#
    const mask::Retuned dInAlpha = mask::retuned(major, 2, twelve, alphaShape);
    check(dInAlpha.root == 2 && mask::retuned(dInAlpha.mask, dInAlpha.root, alphaShape, pythagorean).root == 3,
          "12-EDO's D is Alpha's step 2, which is Pythagorean's D#");
    // And back: Carlos Alpha into Pythagorean and back to Alpha keeps the Alpha scale, at every root
    int changed = 0;
    std::string first;
    for (int root = 0; root < 12; ++root) {
        const mask::Retuned a = mask::retuned(major, root, twelve, alphaShape);
        const mask::Retuned p = mask::retuned(a.mask, a.root, alphaShape, pythagorean);
        const mask::Retuned back = mask::retuned(p.mask, p.root, pythagorean, alphaShape);
        if ((back.root != a.root || back.mask != a.mask) && changed++ == 0) first = " (12-EDO root " + std::to_string(root) + ")";
    }
    check(changed == 0, "Carlos Alpha's scale into Pythagorean and back is unchanged at every root" + first);

    // Pythagorean C major in Bohlen-Pierce: each note's share of the octave, of the 13-step tritave
    const mask::Retuned inBp = mask::retuned(major, 0, pythagorean, bohlenPierce);
    check(inBp.root == 0 && stepsOf(inBp.mask) == std::vector<int>({0, 2, 4, 5, 8, 10, 12}), "Pythagorean C major in Bohlen-Pierce plays 0 2 4 5 8 10 12");
    // And back: Pythagorean major into Bohlen-Pierce and back is major at the same root, at every root
    changed = 0;
    first.clear();
    for (int root = 0; root < 12; ++root) {
        const mask::Retuned bp = mask::retuned(major, root, pythagorean, bohlenPierce);
        const mask::Retuned back = mask::retuned(bp.mask, bp.root, bohlenPierce, pythagorean);
        if ((back.root != root || back.mask != major) && changed++ == 0) first = " (root " + std::to_string(root) + ")";
    }
    check(changed == 0, "Pythagorean major into Bohlen-Pierce and back is major at every root" + first);

    // Between the 12-note built-ins every scale carries note for note, at every root: Pythagorean major is
    // 5-limit just major
    std::mt19937 rng(20261207);
    changed = 0;
    first.clear();
    const char* const twelveNote[] = {"Pythagorean", "5-limit just", "Quarter-comma meantone", "Werckmeister III", "Vallotti"};
    for (const char* from : twelveNote)
        for (const char* to : twelveNote)
            for (int root = 0; root < 12; ++root)
                for (int k = 0; k < 6; ++k) {
                    std::vector<uint8_t> m = major;
                    if (k > 0) {
                        for (auto& bit : m) bit = (rng() % 2) ? 1 : 0;
                        m[(size_t)(rng() % 12)] = 1;
                    }
                    const mask::Retuned r = mask::retuned(m, root, unequalShape(from), unequalShape(to));
                    if ((r.root != root || r.mask != m) && changed++ == 0)
                        first = std::string(" (") + from + " to " + to + " at root " + std::to_string(root) + ")";
                }
    check(changed == 0, "between the 12-note built-in tunings every scale carries note for note at its root" + first);

    // Through a tritave unequal tuning the root keeps its name and comes back: every 12-EDO root and every
    // Pythagorean root into Odd harmonics and back, and Bohlen-Pierce's step 10, 10/13 of the tritave, which is
    // Root A, 9/12, in Odd harmonics
    const mask::TuningShape odd = unequalShape("Odd harmonics");
    bool sameRoot = true;
    for (int root = 0; root < 12; ++root) {
        const mask::Retuned fromTwelve = mask::retuned(major, root, twelve, odd);
        const mask::Retuned fromPythagorean = mask::retuned(major, root, pythagorean, odd);
        sameRoot = sameRoot && fromTwelve.root == root && mask::retuned(fromTwelve.mask, fromTwelve.root, odd, twelve).root == root &&
                   fromPythagorean.root == root && mask::retuned(fromPythagorean.mask, fromPythagorean.root, odd, pythagorean).root == root;
    }
    check(sameRoot, "12-EDO and Pythagorean roots keep their names into Odd harmonics and back");
    const mask::Retuned bpInOdd = mask::retuned(maskOf(13, {0, 4, 6}), 10, bohlenPierce, odd);
    check(bpInOdd.root == 9 && mask::retuned(bpInOdd.mask, bpInOdd.root, odd, bohlenPierce).root == 10,
          "Bohlen-Pierce's step 10 is Root A in Odd harmonics, and comes back as step 10");
    // Pythagorean major in Odd harmonics keeps its intervals stretched to the tritave: 0 to 1110 cents of the
    // octave are 0 to 1759 of the tritave, so 5/3 and 7/3 both play, and back every note plays
    const mask::Retuned majorInOdd = mask::retuned(major, 0, pythagorean, odd);
    check(stepsOf(majorInOdd.mask) == std::vector<int>({0, 1, 2}), "Pythagorean major in Odd harmonics plays all three notes");
    check(mask::retuned(majorInOdd.mask, majorInOdd.root, odd, pythagorean).mask == mask::full(12),
          "Odd harmonics with every note plays every note of Pythagorean");
}

// A tie picks the upper step or note whichever way its last bit rounds, which the plugin's
// -funsafe-math-optimizations may change: each tie below is nudged a last bit low.
void testTiesGoUp() {
    namespace mask = hi::music::mask;
    const mask::TuningShape pythagorean = unequalShape("Pythagorean");
    // The root: 24-EDO's step 1, 50 cents, half way between C and C#, is Root C# in Pythagorean
    mask::TuningShape quarter = equalShape(24);
    quarter.offsets[1] = std::nextafter(50.0, 0.0);
    check(mask::retuned(maskOf(24, {0}), 1, quarter, pythagorean).root == 1, "a root half way between two notes takes the upper one");
    // A note into an equal tuning: 150 cents above C, half way between 12-EDO's C# and D, is D
    mask::TuningShape halfway;
    halfway.offsets = {0.0, std::nextafter(150.0, 0.0)};
    halfway.rootMovesTuning = true;
    check(stepsOf(mask::retuned(maskOf(2, {1}), 0, halfway, equalShape(12)).mask) == std::vector<int>({2}),
          "a note half way between two steps takes the upper one");
    // A note into an unequal tuning: 24-EDO's step 1 above C, half way between the notes at 0 and 100 cents, is 100
    mask::TuningShape semitone;
    semitone.offsets = {0.0, 100.0};
    semitone.rootMovesTuning = true;
    check(stepsOf(mask::retuned(maskOf(24, {1}), 0, quarter, semitone).mask) == std::vector<int>({1}),
          "a note half way between two notes takes the upper one");
}

// The Scale menu's preset scales for each kind of tuning (Scale presets in unequal tunings): an EDO's own, a
// non-octave tuning's for its step count under its preset's group, 12-EDO's for a 12-note unequal tuning of an
// octave, and none for other unequal tunings.
void testPresetScales() {
    using hi::music::scale::presetScales;
    const hi::music::scale::PresetScales edo19 = presetScales(0, 19, 9, 1.f, {});
    check(edo19.scales == hi::music::scalesEDO(19) && edo19.count == hi::music::numScalesEDO(19) && edo19.label == "19-EDO Chords & Scales",
          "19-EDO lists its own presets");
    check(presetScales(0, 121, 9, 1.f, {}).scales == nullptr, "an EDO beyond 120 lists none");
    struct Group { const char* preset; const char* label; };
    for (const Group& g : {Group{"Carlos Alpha", "Experimental"}, Group{"Bohlen-Pierce", "Bohlen-Pierce"},
                           Group{"Golden Ratio", "Golden Ratio Scales"}, Group{"Fibonacci (5-tone)", "Fibonacci Scales"}}) {
        const hi::music::NonOctavePreset& p = pqtests::nonOctavePreset(g.preset);
        const hi::music::scale::PresetScales s = presetScales(1, 12, p.steps, p.periodOct, {});
        check(s.scales == hi::music::scalesEDO(p.steps) && s.label == g.label, std::string(g.preset) + " lists its step count's presets under " + g.label);
    }
    check(presetScales(1, 12, 9, std::log2(1.5f), {}).label == "Experimental", "a non-octave tuning that is no preset lists them as Experimental");
    for (const hi::dsp::UnequalTuning* t : hi::music::unequalPresets()) {
        const hi::music::scale::PresetScales s = presetScales(2, 12, 9, 1.f, *t);
        const bool twelveNote = t->offsets.size() == 12;
        check(twelveNote ? (s.scales == hi::music::scalesEDO(12) && s.count == hi::music::numScalesEDO(12)) : s.scales == nullptr,
              t->name + (twelveNote ? " lists 12-EDO's presets" : " lists none"));
    }
}

// Each Degrees row in an unequal tuning names the 12-EDO note nearest the note it names, which Root moves:
// the note that sounds when only that row is on.
void testUnequalDegreeNotes() {
    int wrong = 0;
    std::string first;
    for (const hi::dsp::UnequalTuning* tuning : hi::music::unequalPresets()) {
        const hi::dsp::UnequalTuning& t = *tuning;
        for (int root = 0; root < 12; ++root)
            for (int row = 0; row < (int)t.offsets.size(); ++row) {
                std::vector<uint8_t> m(t.offsets.size(), 0);
                m[(size_t)row] = 1;
                const hi::dsp::TuningTable table = hi::dsp::unequalTable(t, root, m.data(), (int)m.size());
                hi::dsp::TableNote k;
                k.entry = row;
                const double semis = hi::dsp::noteCents(k, table) / 100.0;
                const hi::music::NearestNote got = hi::music::unequalDegreeNote(row, root, t.offsets);
                const int pitchClass = (int)(((std::lround(semis) % 12) + 12) % 12);
                if ((!table.allowed[(size_t)row] || got.pitchClass != pitchClass || std::fabs(got.offsetSemis - (semis - std::round(semis))) > 1e-6) &&
                    wrong++ == 0)
                    first = " (" + t.name + " root " + std::to_string(root) + " row " + std::to_string(row) + ")";
            }
    }
    check(wrong == 0, "each unequal Degrees row names the note that sounds" + first);
    const hi::music::NearestNote e = hi::music::unequalDegreeNote(4, 0, pqtests::builtIn("5-limit just").offsets);
    check(e.pitchClass == 4 && std::lround(e.offsetSemis * 100.f) == -14, "5-limit just's 5/4 on C is E -14 cents");
    const hi::music::NearestNote eleven = hi::music::unequalDegreeNote(3, 2, pqtests::builtIn("Otonal 8–16").offsets);
    check(eleven.pitchClass == 8 && std::lround(eleven.offsetSemis * 100.f) == -49, "Otonal 8–16's 11/8 on D is G# -49 cents");
}

// Every Root and Degrees row names its note's nearest 12-EDO note with its offset to two decimals, left out when
// it rounds to 0.00, in every kind of tuning, both counting from 0 (Notes named in 12-EDO in docs/design.md).
void testNoteLabels() {
    using hi::music::noteLabel;
    for (int row : {0, 4, 7})
        check(noteLabel(row, hi::music::degreeNote(row, 0, 12, 1.f)) == std::to_string(row) + " (" + hi::music::noteName(row) + ")",
              "12-EDO's Degrees row " + std::to_string(row) + " on C names its note without an offset");
    check(noteLabel(2, hi::music::degreeNote(2, 0, 13, 1.f)) == "2 (D -15.38¢)", "13-EDO's Degrees row 2 on C is D -15.38 cents");
    check(noteLabel(1, hi::music::nearestNote(1, 13, 1.f)) == "1 (C# -7.69¢)" &&
          noteLabel(1, hi::music::degreeNote(1, 0, 13, 1.f)) == noteLabel(1, hi::music::nearestNote(1, 13, 1.f)),
          "13-EDO's Root row 1 and, on C, Degrees row 1 name the same note, C# -7.69 cents");
    check(noteLabel(4, hi::music::unequalDegreeNote(4, 0, pqtests::builtIn("5-limit just").offsets)) == "4 (E -13.69¢)",
          "5-limit just's Degrees row 4, the 5/4, on C is E -13.69 cents");
    check(noteLabel(1, hi::music::nearestNote(1, 13, pqtests::nonOctavePreset("Bohlen-Pierce").periodOct)) == "1 (C# +46.30¢)",
          "Bohlen-Pierce's step 1, 146.30 cents above C, is C# +46.30 cents");
    // Halfway between two notes, the upper one's name: every odd step of 24-EDO, whichever way its pitch rounds
    int wrong = 0;
    for (int step = 1; step < 24; step += 2) {
        const std::string upper = hi::music::noteName((step + 1) / 2);
        wrong += noteLabel(step, hi::music::nearestNote(step, 24, 1.f)) != std::to_string(step) + " (" + upper + " -50.00¢)";
        wrong += hi::music::nearestNoteOf(step / 2.0 - 1e-12).pitchClass != (step + 1) / 2 % 12;
    }
    check(wrong == 0, "24-EDO's odd steps take the upper note's name, -50.00 cents, also a hair below halfway");
    // The offset is left out only when it rounds to 0.00
    check(noteLabel(3, hi::music::nearestNoteOf(4.00004)) == "3 (E)" && noteLabel(3, hi::music::nearestNoteOf(3.99996)) == "3 (E)",
          "an offset under half a hundredth of a cent is left out, with no minus sign");
    check(noteLabel(3, hi::music::nearestNoteOf(4.00006)) == "3 (E +0.01¢)", "an offset that rounds to 0.01 cents shows");
}

// Every cents value shows two decimals, and the Stickiness limit is rounded down to a hundredth (Cents to two
// decimals and Stickiness limit in docs/design.md).
void testCentsText() {
    using hi::ui::centsText;
    check(centsText(5.0) == "5.00¢" && centsText(-13.6863) == "-13.69¢" && centsText(77.96499) == "77.96¢",
          "cents show two decimals, rounded");
    check(centsText(0.005) == "0.01¢" && centsText(-0.005) == "-0.01¢", "a half hundredth rounds away from 0");
    check(centsText(-0.004) == "0.00¢" && centsText(-0.004, true) == "+0.00¢", "a value that rounds to 0 shows no minus sign");
    check(centsText(12.5, true) == "+12.50¢" && centsText(-1200.0, true) == "-1200.00¢", "a signed value shows its sign");
    check(hi::ui::floorToHundredth(1200.0 / 31.0 * 0.4) == 15.48, "31-EDO's limit, 15.4839 cents, rounds down to 15.48");
    check(hi::ui::floorToHundredth(4.0 - 1e-9) == 4.0, "a limit a hair under 4 cents still shows 4.00");
    check(hi::ui::floorToHundredth(15.489999) == 15.48, "a limit just under the next hundredth rounds down");
}

// A readout shows its output in Hertz by Rack's pitch standard, 1 V per octave with 0 V at C4, two decimals and in kHz
// from 10 kHz up, or in cents from 0 V with their sign (Output units in docs/design.md).
void testReadoutText() {
    using hi::ui::OutputUnits;
    using hi::ui::readoutText;
    check(hi::ui::hertzOf(0.0) == hi::ui::kFreqC4 && hi::ui::kFreqC4 == 261.6256, "0 V plays C4, 261.6256 Hz");
    check(readoutText(0.0, OutputUnits::Hertz) == "261.63 Hz" && readoutText(1.0, OutputUnits::Hertz) == "523.25 Hz" &&
              readoutText(-1.0, OutputUnits::Hertz) == "130.81 Hz",
          "an octave up doubles the frequency and one down halves it, to two decimals");
    check(readoutText(-10.0, OutputUnits::Hertz) == "0.26 Hz" && readoutText(10.0, OutputUnits::Hertz) == "267.90 kHz",
          "the readout's ends, -10 V and 10 V, read 0.26 Hz and 267.90 kHz");
    using hi::ui::hertzText;
    check(hertzText(9999.99) == "9999.99 Hz" && hertzText(9999.994) == "9999.99 Hz", "under 10 kHz reads in Hz");
    check(hertzText(10000.0) == "10.00 kHz" && hertzText(9999.996) == "10.00 kHz", "from 10 kHz, as rounded, reads in kHz");
    check(hertzText(26790.4) == "26.79 kHz" && hertzText(12345.0) == "12.35 kHz", "kHz show two decimals, a half rounding up");
    check(hertzText(0.005) == "0.01 Hz" && hertzText(0.004) == "0.00 Hz", "Hz round half up to a hundredth");
    check(readoutText(1.0, OutputUnits::Cents) == "+1200.00¢" && readoutText(-10.0, OutputUnits::Cents) == "-12000.00¢" &&
              readoutText(0.0, OutputUnits::Cents) == "+0.00¢",
          "cents show 1200 a volt from 0 V, with their sign");
}

// A scale always keeps a note (Scales keep a note in docs/design.md): no writer leaves the mask without
// a step on, and the editors start from the mask as it plays.
void testScalesKeepANote() {
    namespace mask = hi::music::mask;
    const std::vector<uint8_t> major = maskOf(12, {0, 2, 4, 5, 7, 9, 11});
    const std::vector<uint8_t> full12 = mask::full(12);

    // The last note's Degrees row can't be unticked, and every other row can
    const std::vector<uint8_t> root = mask::rootOnly(12);
    check(!mask::canToggle(root, 12, 0) && mask::toggled(root, 12, 0) == root, "the only note can't be unticked");
    check(mask::canToggle(root, 12, 5) && stepsOf(mask::toggled(root, 12, 5)) == std::vector<int>({0, 5}), "another row ticks");
    const std::vector<uint8_t> fifthOnly = mask::toggled(maskOf(12, {0, 7}), 12, 0);
    check(stepsOf(fifthOnly) == std::vector<int>({7}) && !mask::canToggle(fifthOnly, 12, 7),
          "the root can be unticked while another note is on, and then that note is the last");
    check(!mask::canToggle(mask::full(1), 1, 0), "a 1-EDO scale keeps its one note");

    // Invert is refused when every note is on
    check(!mask::canInvert(full12, 12) && mask::inverted(full12, 12) == full12, "inverting a full scale is refused");
    check(mask::canInvert(major, 12), "a scale with a note off can be inverted");

    // The editors read a mask of the wrong length, or with no note, as every note, which is what plays
    check(mask::current(major, 12) == major, "a scale reads as itself");
    check(mask::current(major, 9) == mask::full(9), "a 12-entry mask in a 9-step tuning reads as every step");
    check(mask::current(maskOf(12, {}), 12) == full12, "an empty mask reads as every step");
    check(mask::current(std::vector<uint8_t>(), 12) == full12, "no mask reads as every step");
    check(stepsOf(mask::toggled(major, 9, 3)) == std::vector<int>({0, 1, 2, 4, 5, 6, 7, 8}),
          "after a tuning change, a Degrees row unticks from every step");
    check(!mask::canInvert(major, 9), "after a tuning change, Invert is refused");
    // The Degrees rows' live ticks read the mask as it plays, as current() does
    bool liveTicks = true;
    for (const auto& c : {std::make_pair(major, 12), std::make_pair(major, 9), std::make_pair(maskOf(12, {}), 12)})
        for (int row = 0; row < c.second; ++row)
            liveTicks = liveTicks && mask::isOn(c.first, c.second, row) == (mask::current(c.first, c.second)[(size_t)row] != 0);
    check(liveTicks, "isOn reads a step as current() does");
    // The Scale menu's header and checkmark name the scale as it plays
    check(hi::music::scale::detectMatchingScale(mask::current(maskOf(12, {}), 12), 12, -1) == findScale(12, "Scale: Chromatic"),
          "an empty 12-EDO mask, read as it plays, names Chromatic");

    // A tuning change from a mask of the wrong length, which plays every note, plays every note of the new one
    check(stepsOf(mask::current(mask::retuned(maskOf(9, {0, 3}), 0, 12, 24).mask, 24)).size() == 24,
          "a tuning change from a mask of the wrong length plays every step of the new tuning");

    // Every preset has its root on, and so a note
    for (int edo = 1; edo <= 120; ++edo) {
        const hi::music::Scale* scales = hi::music::scalesEDO(edo);
        for (int i = 0; i < hi::music::numScalesEDO(edo); ++i)
            check(!scales[i].mask.empty() && scales[i].mask[0] != 0, edoName(edo) + " \"" + scales[i].name + "\" has its root");
    }

    // No run of Degrees toggles, inverts and Clear to Root leaves a scale without a note
    std::mt19937 rng(11);
    for (int N : {1, 2, 12, 31}) {
        std::vector<uint8_t> m = mask::rootOnly(N);
        bool kept = true;
        for (int k = 0; k < 2000; ++k) {
            const unsigned op = rng() % 20;
            if (op == 0) m = mask::inverted(m, N);
            else if (op == 1) m = mask::rootOnly(N);
            else m = mask::toggled(m, N, (int)(rng() % (unsigned)N));
            kept = kept && std::find(m.begin(), m.end(), 1) != m.end();
        }
        check(kept, edoName(N) + ": edits always keep a note");
    }
}

} // namespace

namespace pqtests {
int run_scale_tests() {
    testTables();
    testRepairedMasks();
    testPickedPresetNamesTheScale();
    testDegreeNotes();
    testMOSDetection();
    testMaskWriters();
    testTuningChangesKeepTheShape();
    testUnequalTuningChanges();
    testUnequalDegreeNotes();
    testNoteLabels();
    testCentsText();
    testReadoutText();
    testNonOctaveAndUnequalSwitches();
    testTiesGoUp();
    testPresetScales();
    testScalesKeepANote();
    if (failures) std::fprintf(stderr, "%d scale test(s) failed.\n", failures);
    return failures ? 1 : 0;
}
} // namespace pqtests
