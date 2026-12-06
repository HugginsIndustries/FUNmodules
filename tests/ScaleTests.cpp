// Unit tests for the scale data: the built-in scale tables and the preset a mask is named after, the
// Degrees menu's note names, MOS detection, and the mask writers.
#include "../src/core/ScaleDefs.hpp"
#include "../src/core/ScaleMask.hpp"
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
// two scales with the same mask unless they are the same scale, so the status line can name each.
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

// A picked preset names the scale on the status line and ticks its row in the Scale menu, both from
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
    {"a TET of 9 steps over 1.5 octaves", 1, 9, 1.5f},
    {"Carlos Alpha", 1, 9, std::log2(1.5f)},
    {"a TET of 16 steps over an octave", 1, 16, 1.f},
};

// The quantizer's table for `t` with `root` and a root-relative mask.
hi::dsp::TuningTable tableFor(const Tuning& t, int root, const std::vector<uint8_t>& mask) {
    return hi::dsp::tableForSettings(t.tuningMode, t.steps, t.steps, t.periodOct, root, true, mask);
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
                for (int s = 0; s < N; ++s) if (hi::dsp::isAllowedStep(s, table)) sounding = s;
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
    for (int s = 0; s < N; ++s) if (hi::dsp::isAllowedStep(s, table)) out.push_back(s);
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

        // An EDO change keeps the scale and moves the root to the nearest step of the new EDO
        const int root24 = mask::resampledRoot(root, 12, 24);
        check(root24 == 2 * root, "12- to 24-EDO keeps root " + std::to_string(root) + " on the same pitch");
        checkWriter("12-EDO major changed to 24-EDO", 24, root24, mask::resampled(maskOf(12, major), 12, 24), {0, 4, 8, 10, 14, 18, 22});
        const int root19 = mask::resampledRoot(root, 12, 19);
        check(std::fabs(root19 / 19.0 - root / 12.0) <= 0.5 / 19.0, "12- to 19-EDO moves root " + std::to_string(root) + " to the nearest step");
        checkWriter("12-EDO major changed to 19-EDO", 19, root19, mask::resampled(maskOf(12, major), 12, 19), {0, 3, 6, 8, 11, 14, 17});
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

    // A degree that rounds up to the new EDO's step count lands on its top step
    check(stepsOf(mask::resampled(maskOf(12, {0, 11}), 12, 5)) == std::vector<int>({0, 4}),
          "12- to 5-EDO moves degree 11 to the top step");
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
    // The status line and the Scale menu's checkmark name the scale as it plays
    check(hi::music::scale::detectMatchingScale(mask::current(maskOf(12, {}), 12), 12, -1) == findScale(12, "Scale: Chromatic"),
          "an empty 12-EDO mask, read as it plays, names Chromatic");

    // An EDO change from a mask of the wrong length resamples every note, not none
    check(stepsOf(mask::resampled(maskOf(9, {0, 3}), 12, 24)) == std::vector<int>({0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22}),
          "an EDO change from a mask of the wrong length resamples every step of the old EDO");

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
    testScalesKeepANote();
    if (failures) std::fprintf(stderr, "%d scale test(s) failed.\n", failures);
    return failures ? 1 : 0;
}
} // namespace pqtests
