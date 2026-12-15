// Unit tests for the scale data: the built-in scale tables and the preset a mask is named after, the
// Root and Degrees menus' note names and the cents they show, the mask writers, and tuning changes, unequal
// tunings included. MOS detection and the MOS scales' writers are tested in tests/MosScalesTests.cpp.
#include "../src/core/ScaleDefs.hpp"
#include "../src/core/ScaleMask.hpp"
#include "../src/core/CentsText.hpp"
#include "../src/core/OutputUnits.hpp"
#include "../src/core/TuningPresets.hpp"
#include "TuningLookups.hpp"
#include "../src/core/QuantLatch.hpp"
#include "../src/core/MosScales.hpp"
#include <cmath>
#include <cstdio>
#include <algorithm>
#include <cstring>
#include <random>
#include <string>
#include <utility>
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
    return edo == 53 && ((std::strcmp(a, "Pythagorean Major") == 0 && std::strcmp(b, "Maqām: Ajam (Major)") == 0) ||
                         (std::strcmp(a, "Maqām: Ajam (Major)") == 0 && std::strcmp(b, "Pythagorean Major") == 0));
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
    const char* const sameNotes[] = {"Pythagorean Major", "Maqām: Ajam (Major)"};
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

// The settings of `t` with `root` and a root-relative mask, at an A4 = 440 Hz reference.
hi::dsp::TuningSettings settingsFor(const Tuning& t, int root, const std::vector<uint8_t>& mask) {
    hi::dsp::TuningSettings s;
    s.tuningMode = t.tuningMode;
    s.edo = t.steps;
    s.nonOctaveSteps = t.steps;
    s.nonOctavePeriodOct = t.periodOct;
    s.rootNote = root;
    s.mask = mask;
    return s;
}

// The 12-EDO note nearest entry `entry` of the placed table `t`, worked out apart from placedNote: its cents from the
// table's origin, moved by whole periods into the period that starts at the note on the reference.
hi::music::NearestNote soundingNote(const hi::dsp::TuningTable& t, int entry) {
    const double start = t.originCents + (double)t.onReference.period * t.periodCents + t.offsets[(size_t)t.onReference.entry];
    double cents = t.originCents + t.offsets[(size_t)entry];
    while (cents < start - 1e-6) cents += t.periodCents;
    while (cents >= start + t.periodCents - 1e-6) cents -= t.periodCents;
    return hi::music::nearestNoteOf(cents / 100.0);
}

// Each Degrees row names the note that sounds when only that row is on, the one step the quantizer then allows, at its
// copy in the period from the note on the reference, with its octave number in a non-octave tuning (Notes named in
// 12-EDO in docs/design.md).
void testDegreeNotes() {
    int wrong = 0;
    std::string first;
    for (const Tuning& t : kTunings) {
        const int N = t.steps;
        for (int root = 0; root < N; ++root) {
            for (int row = 0; row < N; ++row) {
                std::vector<uint8_t> mask((size_t)N, 0);
                mask[(size_t)row] = 1;
                const hi::dsp::TuningSettings settings = settingsFor(t, root, mask);
                const hi::dsp::TuningTable table = hi::dsp::tableForSettings(settings);
                int sounding = -1;
                for (int s = 0; s < N; ++s) if (table.allowed[(size_t)s]) sounding = s;
                const bool octave = t.periodOct != 1.f;
                const std::string want = hi::music::noteLabel(row, soundingNote(table, sounding), octave);
                if ((hi::music::namesOctaves(table) != octave || hi::music::degreeLabel(row, settings, table) != want) && wrong++ == 0)
                    first = std::string(" (") + t.name + " root " + std::to_string(root) + " row " + std::to_string(row) + ": " +
                            hi::music::degreeLabel(row, settings, table) + ", not " + want + ")";
            }
        }
    }
    check(wrong == 0, "each EDO and non-octave Degrees row names the note that sounds" + first);
}

std::vector<uint8_t> maskOf(int N, const std::vector<int>& steps) {
    std::vector<uint8_t> mask((size_t)N, 0);
    for (int s : steps) mask[(size_t)s] = 1;
    return mask;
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

// The notes of the brightest mode of the MOS scale of `notes` notes that N steps of an octave offer with the generator
// pair {g, N - g}, as the Scale menu's "MOS scales ▸" writes it, or none when it offers no such scale.
std::vector<int> brightestMode(int N, int notes, int g) {
    for (const hi::music::mos::MosScale& s : hi::music::mos::scalesOf(N, 1200.0))
        if (s.notes == notes && (s.bright == g || s.dark(N) == g)) return hi::music::mos::modesOf(s, N)[0].notes;
    return std::vector<int>();
}

// Every mask writer stores the scale root-relative, so at each root the quantizer allows the scale's
// steps above that root.
// The shape of `n` equal steps of a period `periodCents` wide, with step 0 on 0 V.
hi::music::mask::TuningShape equalShape(int n, double periodCents = 1200.0) {
    return hi::music::mask::shapeOf(hi::dsp::makeEqualTable(n, periodCents, nullptr, 0, 0), false);
}
// The shape of the built-in unequal tuning named `name`.
hi::music::mask::TuningShape unequalShape(const std::string& name) {
    return hi::music::mask::shapeOf(hi::dsp::unequalTable(pqtests::builtIn(name), 0, nullptr, 0), true);
}

void testMaskWriters() {
    namespace mask = hi::music::mask;
    const std::vector<int> major = {0, 2, 4, 5, 7, 9, 11};
    const std::vector<int> rast24 = {0, 4, 7, 10, 14, 18, 21};
    for (int root = 0; root < 12; ++root) {
        checkWriter("Preset \"Scale: Major\"", 12, root, mask::fromPreset(*findScale(12, "Scale: Major"), 12), major);
        checkWriter("MOS scales 5L 2s Lydian", 12, root, mask::fromSteps(brightestMode(12, 7, 7), 12), {0, 2, 4, 6, 7, 9, 11});
        checkWriter("Select aligned 12-EDO notes", 12, root, mask::aligned12(12), {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11});
        checkWriter("Select All Notes", 12, root, mask::full(12), {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11});
        checkWriter("Clear to Root", 12, root, mask::rootOnly(12), {0});
        checkWriter("Invert Selection of major", 12, root, mask::inverted(maskOf(12, major), 12), {1, 3, 6, 8, 10});
        std::vector<uint8_t> toggledMask = mask::rootOnly(12);
        for (int d : major) if (d != 0) toggledMask = mask::toggled(toggledMask, 12, d);
        checkWriter("Degrees rows of major", 12, root, toggledMask, major);

        // An EDO change to a multiple keeps the scale and the root on their pitches
        const mask::Retuned to24 = mask::retuned(maskOf(12, major), root, equalShape(12), equalShape(24));
        check(to24.root == 2 * root, "12- to 24-EDO keeps root " + std::to_string(root) + " on the same pitch");
        checkWriter("12-EDO major changed to 24-EDO", 24, to24.root, to24.mask, {0, 4, 8, 10, 14, 18, 22});
    }
    for (int root = 0; root < 24; ++root) {
        checkWriter("Preset \"Maqām: Rast\"", 24, root, mask::fromPreset(*findScale(24, "Maqām: Rast"), 24), rast24);
        checkWriter("MOS scales 3L 4s from 7 steps, 6|0", 24, root, mask::fromSteps(brightestMode(24, 7, 7), 24), {0, 4, 7, 11, 14, 18, 21});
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
    check(stepsOf(mask::retuned(maskOf(12, {0, 11}), 0, equalShape(12), equalShape(5)).mask) == std::vector<int>({0}),
          "12- to 5-EDO moves B onto C, a period up");
    check(stepsOf(mask::retuned(maskOf(12, major), 0, equalShape(12), equalShape(5)).mask) == std::vector<int>({0, 1, 2, 3, 4}),
          "12-EDO major in 5-EDO plays every step, B on C");
    check(stepsOf(mask::retuned(maskOf(12, major), 0, equalShape(12), equalShape(19)).mask) == std::vector<int>({0, 3, 6, 8, 11, 14, 17}),
          "12-EDO C major in 19-EDO plays its nearest steps");
}

// Table `t`'s tuning as the module plays it, its origin read from the table itself, so the checks below see where it
// sits whatever shapeOf keeps.
hi::music::mask::TuningShape placedShape(const hi::dsp::TuningTable& t, bool rootMovesTuning) {
    hi::music::mask::TuningShape shape = hi::music::mask::shapeOf(t, rootMovesTuning);
    shape.originCents = t.originCents;
    return shape;
}

// The shape of `n`-EDO placed on `reference`, as the module plays it.
hi::music::mask::TuningShape placedEdoShape(int n, const hi::dsp::ReferencePitch& reference) {
    return placedShape(hi::dsp::tableForSettings(hi::dsp::kTuningEdo, n, n, 1.f, {}, 0, {}, reference), false);
}

// Scientific pitch, C4 = 256 Hz, whose reference note is C.
hi::dsp::ReferencePitch scientificPitch() {
    hi::dsp::ReferencePitch r;
    r.note = 0;
    r.hz = 256.0;
    return r;
}

// Switching between EDO tunings, each placed on the reference pitch as the module plays them, carries the scale over by
// each note's pitch (Scales keep their shape across tunings): between every pair of 1- to 60-EDO, at A4 = 440 Hz and at
// C4 = 256 Hz, with seeded random scales and roots, every note of the new scale lies within half a new step of an old
// note's pitch, around the octave, every old note lands on one, and the root on its nearest step. A scale that plays
// every note plays every note of the new tuning.
void testTuningChangesKeepTheShape() {
    namespace mask = hi::music::mask;
    std::mt19937 rng(1205);
    // Step k's pitch in the equal tuning `t`, as a share of its period above 0 V
    auto share = [](const mask::TuningShape& t, int k) { return t.originCents / t.periodCents + (double)k / (double)t.offsets.size(); };
    // Whether two shares are within half a step of nb steps of each other, around the period
    auto near = [](double a, double b, int nb) {
        double d = std::fabs(a - b);
        d -= std::floor(d);
        d = std::min(d, 1.0 - d);
        return d <= 0.5 / nb + 1e-9;
    };
    int far = 0;
    std::string first;
    for (const hi::dsp::ReferencePitch& reference : {hi::dsp::ReferencePitch(), scientificPitch()}) {
        std::vector<mask::TuningShape> edos(61);
        for (int n = 1; n <= 60; ++n) edos[(size_t)n] = placedEdoShape(n, reference);
        for (int from = 1; from <= 60; ++from)
            for (int to = 1; to <= 60; ++to) {
                const mask::TuningShape& a = edos[(size_t)from];
                const mask::TuningShape& b = edos[(size_t)to];
                std::vector<uint8_t> m((size_t)from, 0);
                for (auto& bit : m) bit = (rng() % 3 == 0) ? 1 : 0;
                m[0] = 1;
                const int root = (int)(rng() % (unsigned)from);
                const mask::Retuned r = mask::retuned(m, root, a, b);
                if (std::find(m.begin(), m.end(), 0) == m.end()) continue;   // every note: checked below
                const std::string where = std::to_string(from) + " to " + std::to_string(to) + "-EDO at root " + std::to_string(root) +
                                          (reference.note == 0 ? " at C4 = 256 Hz" : "");
                for (int j = 0; j < to; ++j) {
                    if (!r.mask[(size_t)j]) continue;
                    bool fromOld = false;
                    for (int i = 0; i < from; ++i) fromOld = fromOld || (m[(size_t)i] && near(share(a, root + i), share(b, r.root + j), to));
                    if (!fromOld && far++ == 0) first = where + ": new degree " + std::to_string(j);
                }
                for (int i = 0; i < from; ++i) {
                    if (!m[(size_t)i]) continue;
                    bool landed = false;
                    for (int j = 0; j < to; ++j) landed = landed || (r.mask[(size_t)j] && near(share(a, root + i), share(b, r.root + j), to));
                    if (!landed && far++ == 0) first = where + ": degree " + std::to_string(i);
                }
                if (!near(share(a, root), share(b, r.root), to) && far++ == 0) first = where + ": the root";
            }
    }
    check(far == 0, "a tuning change keeps every note and the root within half a new step of their pitches" + (first.empty() ? "" : " (" + first + ")"));

    // A switch and its way back keep the root when the other tuning has at least as many root positions, between every
    // pair of the built-in EDO, non-octave and unequal tunings, placed on each reference
    int lost = 0;
    std::string lostFirst;
    for (const hi::dsp::ReferencePitch& reference : {hi::dsp::ReferencePitch(), scientificPitch()}) {
        std::vector<std::pair<std::string, mask::TuningShape>> tunings;
        for (const hi::music::EdoQuickPick& p : hi::music::edoQuickPicks())
            tunings.push_back({std::to_string(p.edo) + "-EDO", placedEdoShape(p.edo, reference)});
        for (const hi::music::NonOctavePreset& p : hi::music::nonOctavePresets())
            tunings.push_back({p.name, placedShape(hi::dsp::tableForSettings(hi::dsp::kTuningNonOctave, p.steps, p.steps, p.periodOct, {}, 0, {},
                                                                             reference), false)});
        for (const hi::dsp::UnequalTuning* u : hi::music::unequalPresets())
            tunings.push_back({u->name, mask::shapeOf(hi::dsp::unequalTable(*u, 0, nullptr, 0), true)});
        auto rootPositions = [](const mask::TuningShape& t) { return t.rootMovesTuning ? 12 : (int)t.offsets.size(); };
        for (const auto& a : tunings)
            for (const auto& b : tunings) {
                if (rootPositions(b.second) < rootPositions(a.second)) continue;
                for (int root = 0; root < rootPositions(a.second); ++root) {
                    const mask::Retuned there = mask::retuned(mask::rootOnly((int)a.second.offsets.size()), root, a.second, b.second);
                    const mask::Retuned back = mask::retuned(there.mask, there.root, b.second, a.second);
                    if (back.root != root && lost++ == 0)
                        lostFirst = " (" + a.first + " to " + b.first + " and back at root " + std::to_string(root) +
                                    (reference.note == 0 ? " at C4 = 256 Hz" : "") + ")";
                }
            }
    }
    check(lost == 0, "a switch and its way back keep the root, placed on the reference" + lostFirst);

    // With root F#, C lands on 19-EDO's C, not a step above it
    const mask::Retuned fSharp = mask::retuned(maskOf(12, {0, 6}), 6, equalShape(12), equalShape(19));
    check(fSharp.root == 10 && fSharp.mask[9] && !fSharp.mask[10], "12-EDO F# and C in 19-EDO play steps 10 and 0");

    // A scale that plays every note, empty or full, plays every note of the new tuning
    bool everyNote = true;
    for (int from : {1, 9, 12, 31})
        for (int to : {5, 12, 13, 53})
            for (const std::vector<uint8_t>& m : {std::vector<uint8_t>(), maskOf(from, {}), std::vector<uint8_t>((size_t)from, 1)}) {
                const mask::Retuned r = mask::retuned(m, 1 % from, equalShape(from), equalShape(to));
                everyNote = everyNote && stepsOf(mask::current(r.mask, to)).size() == (size_t)to;
            }
    check(everyNote, "a scale that plays every note keeps playing every note, as a new module's empty scale going to Bohlen-Pierce");

    // 12-EDO C major to Carlos Alpha, 9 steps of about a fifth, plays 7 of its steps, not all 9
    const std::vector<int> major = {0, 2, 4, 5, 7, 9, 11};
    const hi::music::NonOctavePreset& carlosAlpha = hi::music::defaultNonOctavePreset();
    const mask::Retuned alpha = mask::retuned(maskOf(12, major), 0, equalShape(12),
                                              equalShape(carlosAlpha.steps, 1200.0 * (double)carlosAlpha.periodOct));
    check(alpha.root == 0 && stepsOf(alpha.mask) == std::vector<int>({0, 2, 3, 4, 5, 7, 8}), "12-EDO C major in Carlos Alpha holds its shape");
    const Tuning alphaTuning = {"Carlos Alpha", 1, 9, carlosAlpha.periodOct};
    const hi::dsp::TuningTable alphaTable = tableFor(alphaTuning, alpha.root, alpha.mask);
    int playing = 0;
    for (uint8_t a : alphaTable.allowed) playing += a;
    check(playing == 7, "C major carried to Carlos Alpha plays 7 of its 9 steps");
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

    // Between EDO and non-octave tunings with step 0 on 0 V each note goes by its share of the period, so the new
    // tuning's period changes nothing
    bool same = true;
    for (int from : {5, 12, 19, 31})
        for (int to : {7, 12, 13, 53}) {
            const std::vector<uint8_t> m = maskOf(from, {0, 1, 3});
            const mask::Retuned a = mask::retuned(m, 2, equalShape(from), equalShape(to, 1901.955));
            const mask::Retuned b = mask::retuned(m, 2, equalShape(from), equalShape(to));
            same = same && a.root == b.root && a.mask == b.mask;
        }
    check(same, "a tuning change between equal tunings follows the period's shares, whatever the periods");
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
                           Group{"Golden Ratio", "Golden Ratio Scales"}, Group{"Fibonacci 5-tone", "Fibonacci Scales"}}) {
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

// The settings of unequal tuning `t` with `root` and a root-relative mask, at `reference`.
hi::dsp::TuningSettings unequalSettings(const hi::dsp::UnequalTuning& t, int root, const std::vector<uint8_t>& mask,
                                        const hi::dsp::ReferencePitch& reference = hi::dsp::ReferencePitch()) {
    hi::dsp::TuningSettings s;
    s.tuningMode = hi::dsp::kTuningUnequal;
    s.unequal = t;
    s.rootNote = root;
    s.mask = mask;
    s.reference = reference;
    return s;
}

// Each Degrees row in an unequal tuning, which Root moves, names the note that sounds when only that row is on, the
// tuning's note `row` where the reference places it.
void testUnequalDegreeNotes() {
    int wrong = 0;
    std::string first;
    for (const hi::dsp::UnequalTuning* tuning : hi::music::unequalPresets()) {
        const hi::dsp::UnequalTuning& t = *tuning;
        for (int root = 0; root < 12; ++root)
            for (int row = 0; row < (int)t.offsets.size(); ++row) {
                std::vector<uint8_t> m(t.offsets.size(), 0);
                m[(size_t)row] = 1;
                const hi::dsp::TuningSettings settings = unequalSettings(t, root, m);
                const hi::dsp::TuningTable table = hi::dsp::tableForSettings(settings);
                const std::string want = hi::music::noteLabel(row, soundingNote(table, row), hi::music::namesOctaves(table));
                if ((!table.allowed[(size_t)row] || hi::music::degreeLabel(row, settings, table) != want) && wrong++ == 0)
                    first = " (" + t.name + " root " + std::to_string(root) + " row " + std::to_string(row) + ")";
            }
    }
    check(wrong == 0, "each unequal Degrees row names the note that sounds" + first);
}

// The labels of the Root rows, laid out by rootRows, and of `settings`' Degrees rows.
std::vector<std::string> rootLabels(const hi::dsp::TuningSettings& settings) {
    std::vector<std::string> out;
    for (const hi::music::RootRow& row : hi::music::rootRows(settings, hi::dsp::tableForSettings(settings))) out.push_back(row.label);
    return out;
}
std::string degreeLabelOf(int row, const hi::dsp::TuningSettings& settings) {
    return hi::music::degreeLabel(row, settings, hi::dsp::tableForSettings(settings));
}
std::string rootLabelOf(const hi::dsp::TuningSettings& settings) {
    return hi::music::rootLabel(settings.rootNote, settings, hi::dsp::tableForSettings(settings));
}

// The Root rows list one period in pitch order from the reference note's row, each root named where it lands, with no
// step number, and the Degrees rows count from 0, both naming each note's nearest 12-EDO note on the reference's own
// 12-EDO with its offset to two decimals, left out when it rounds to 0.00, and with its octave number in a non-octave
// tuning only (Notes named in 12-EDO in docs/design.md).
void testNoteLabels() {
    using hi::music::noteLabel;
    using hi::music::noteText;
    using hi::music::nearestNoteOf;
    const std::vector<std::string> fromA = {"A", "A#", "B", "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#"};
    hi::dsp::TuningSettings twelve;                          // a new module's: 12-EDO on C at A4 = 440 Hz
    check(rootLabels(twelve) == fromA && rootLabelOf(twelve) == "C", "12-EDO's Root rows run from A to G#, and a new module's root reads C");
    const std::vector<hi::music::RootRow> twelveRows = hi::music::rootRows(twelve, hi::dsp::tableForSettings(twelve));
    check(twelveRows.size() == 12 && twelveRows[0].root == 9 && twelveRows[2].root == 11 && twelveRows[3].root == 0 && twelveRows[11].root == 8,
          "12-EDO's Root rows pick roots 9, 10, 11, then 0 to 8");
    twelve.mask = maskOf(12, {0, 2, 4, 5, 7, 9, 11});
    check(degreeLabelOf(0, twelve) == "0 (C)" && degreeLabelOf(4, twelve) == "4 (E)" && degreeLabelOf(7, twelve) == "7 (G)",
          "12-EDO's Degrees rows on C count from 0 and name C, E and G without offsets");

    const Tuning thirteen = {"13-EDO", 0, 13, 1.f};
    const hi::dsp::TuningSettings onC13 = settingsFor(thirteen, 0, hi::music::mask::full(13));
    const std::vector<std::string> rows13 = rootLabels(onC13);
    check(rows13.size() == 13 && std::vector<std::string>(rows13.begin(), rows13.begin() + 4) ==
                                     std::vector<std::string>({"A", "A# -7.69¢", "B -15.38¢", "C -23.08¢"}),
          "13-EDO's Root rows run A, A# -7.69¢, B -15.38¢, C -23.08¢ …");
    check(degreeLabelOf(2, onC13) == "2 (D -38.46¢)", "13-EDO's Degrees row 2 on C reads 2 (D -38.46¢)");

    const hi::dsp::TuningSettings fiveLimit = unequalSettings(pqtests::builtIn("5-limit just"), 0, maskOf(12, {0, 2, 4, 5, 7, 9, 11}));
    const std::vector<hi::music::RootRow> fiveRows = hi::music::rootRows(fiveLimit, hi::dsp::tableForSettings(fiveLimit));
    check(fiveRows.size() == 12 && fiveRows[0].root == 9 && fiveRows[0].label == "A" && fiveRows[3].root == 0 && fiveRows[3].label == "C +15.64¢" &&
              rootLabelOf(fiveLimit) == "C +15.64¢",
          "5-limit just's Root rows run from A, and its root C lands on C +15.64¢");
    check(degreeLabelOf(4, fiveLimit) == "4 (E +1.96¢)", "5-limit just's Degrees row 4, the 5/4, on C reads 4 (E +1.96¢)");
    const hi::dsp::TuningSettings otonal = unequalSettings(pqtests::builtIn("Otonal 8–16"), 0, {});
    const std::vector<std::string> otonalRows = rootLabels(otonal);
    check(otonalRows.size() == 12 && otonalRows[3] == "C# -40.53¢" && otonalRows[4] == "C# -40.53¢", "Otonal 8–16's roots C and C# both land 59.47 cents above C, C# -40.53¢");
    // Each unequal root's label is the same whether its tuning plays or another root's does
    int differ = 0;
    for (const hi::dsp::UnequalTuning* tuning : hi::music::unequalPresets())
        for (int playing : {0, 5})
            for (int root = 0; root < 12; ++root) {
                const hi::dsp::TuningSettings s = unequalSettings(*tuning, playing, {});
                const hi::dsp::TuningSettings own = unequalSettings(*tuning, root, {});
                differ += hi::music::rootLabel(root, s, hi::dsp::tableForSettings(s)) != rootLabelOf(own);
            }
    check(differ == 0, "an unequal root reads the same in the Root rows whichever root plays");

    const hi::music::NonOctavePreset& bpPreset = pqtests::nonOctavePreset("Bohlen-Pierce");
    const Tuning bohlenPierce = {"Bohlen-Pierce", 1, bpPreset.steps, bpPreset.periodOct};
    const hi::dsp::TuningSettings bp = settingsFor(bohlenPierce, 0, {});
    const std::vector<hi::music::RootRow> bpRows = hi::music::rootRows(bp, hi::dsp::tableForSettings(bp));
    check(bpRows.size() == 13 && bpRows[0].label == "A4" && bpRows[1].label == "A#4 +46.30¢" && bpRows[1].name == "A#4" && bpRows[2].label == "C5 -7.39¢",
          "Bohlen-Pierce's Root rows run A4, A#4 +46.30¢, C5 -7.39¢ …, with their octave numbers");
    check(rootLabelOf(bp) == "G5 +24.13¢" && degreeLabelOf(0, bp) == "0 (G5 +24.13¢)",
          "Bohlen-Pierce's root 0, its step nearest middle C, reads G5 +24.13¢ in the period from A4, in its Root and Degrees rows");

    hi::dsp::TuningSettings scientific;
    scientific.reference.note = 0; scientific.reference.hz = 256.0;
    check(rootLabels(scientific) == std::vector<std::string>({"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"}),
          "at C4 = 256 Hz, 12-EDO's Root rows run from C");
    hi::dsp::TuningSettings baroque;
    baroque.reference.hz = 415.0;
    check(rootLabels(baroque) == fromA, "at A4 = 415 Hz, 12-EDO's Root rows run from A, whose row reads A");

    // A large EDO's rows by name, which its Root submenus are titled by: 53-EDO's first, 27th, 28th and last
    const Tuning fiftyThree = {"53-EDO", 0, 53, 1.f};
    const hi::dsp::TuningSettings fifty = settingsFor(fiftyThree, 0, {});
    const std::vector<hi::music::RootRow> rows53 = hi::music::rootRows(fifty, hi::dsp::tableForSettings(fifty));
    check(rows53.size() == 53 && rows53[0].name == "A" && rows53[26].name == "D#" && rows53[27].name == "D#" && rows53[52].name == "A",
          "53-EDO's Root rows run from A to D# and from D# to A in its two submenus");

    // Halfway between two notes, the upper one's name: every odd step of 24-EDO, whichever way its pitch rounds
    const Tuning twentyFour = {"24-EDO", 0, 24, 1.f};
    const hi::dsp::TuningSettings quarter = settingsFor(twentyFour, 0, hi::music::mask::full(24));
    const hi::dsp::TuningTable quarterTable = hi::dsp::tableForSettings(quarter);
    int wrong = 0;
    for (int step = 1; step < 24; step += 2) {
        const std::string upper = std::string(hi::music::noteName((step + 1) / 2)) + " -50.00¢";
        wrong += hi::music::rootLabel(step, quarter, quarterTable) != upper;
        wrong += hi::music::degreeLabel(step, quarter, quarterTable) != std::to_string(step) + " (" + upper + ")";
        wrong += nearestNoteOf(step / 2.0 - 1e-12).pitchClass != (step + 1) / 2 % 12;
    }
    check(wrong == 0, "24-EDO's odd steps take the upper note's name, -50.00 cents, also a hair below halfway");
    // The octave numbers count from C4 at 0 V
    const hi::music::NearestNote b3 = nearestNoteOf(-0.6), c4 = nearestNoteOf(-0.2), c5 = nearestNoteOf(11.6);
    check(b3.pitchClass == 11 && b3.octave == 3 && c4.pitchClass == 0 && c4.octave == 4 && c5.pitchClass == 0 && c5.octave == 5 &&
              noteText(c5, true) == "C5 -40.00¢" && noteText(c5, false) == "C -40.00¢",
          "60 cents below C4 is B3 +40.00¢, 20 below is C4 -20.00¢, and 1160 above is C5 -40.00¢");
    // The offset is left out only when it rounds to 0.00
    check(noteLabel(3, nearestNoteOf(4.00004), false) == "3 (E)" && noteLabel(3, nearestNoteOf(3.99996), false) == "3 (E)",
          "an offset under half a hundredth of a cent is left out, with no minus sign");
    check(noteLabel(3, nearestNoteOf(4.00006), false) == "3 (E +0.01¢)", "an offset that rounds to 0.01 cents shows");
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
// from 10 kHz up, or in cents with their sign from the reference pitch's own C4, A4 or reference note (Output units in
// docs/design.md).
void testReadoutText() {
    using hi::ui::OutputUnits;
    const hi::dsp::ReferencePitch concert;
    auto readoutText = [&concert](double volts, OutputUnits units) { return hi::ui::readoutText(volts, units, concert); };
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
    check(readoutText(1.0, OutputUnits::CentsFromC4) == "+1200.00¢" && readoutText(-10.0, OutputUnits::CentsFromC4) == "-12000.00¢" &&
              readoutText(0.0, OutputUnits::CentsFromC4) == "+0.00¢",
          "at A4 = 440 Hz, cents from C4 show 1200 a volt from 0 V, with their sign");
    check(readoutText(0.75, OutputUnits::CentsFromA4) == "+0.00¢" && readoutText(0.75, OutputUnits::CentsFromReference) == "+0.00¢" &&
              readoutText(0.0, OutputUnits::CentsFromA4) == "-900.00¢",
          "at A4 = 440 Hz, A4 reads 0.00 cents from A4 and from the reference, and C4 -900.00 from A4");
    using hi::ui::centsFrom;
    // At A4 = 415 Hz: 415's A4, which the module plays as every reference, from Rack's A4 at 0.75 V, reads 900 cents
    // from its C4 and 0 from its A4 and the reference, and 0 V, Rack's C4, a 0% channel's untouched input, 101.27 cents
    // above 415's C4
    hi::dsp::ReferencePitch baroque;
    baroque.hz = 415.0;
    const double a415 = 0.75 + std::log2(415.0 / 440.0);
    check(hi::ui::readoutText(a415, OutputUnits::CentsFromC4, baroque) == "+900.00¢" && hi::ui::readoutText(a415, OutputUnits::CentsFromA4, baroque) == "+0.00¢" &&
              hi::ui::readoutText(a415, OutputUnits::CentsFromReference, baroque) == "+0.00¢" && std::fabs(centsFrom(a415, OutputUnits::CentsFromA4, baroque)) < 1e-6,
          "at A4 = 415 Hz, 415 Hz reads 900.00 cents from C4 and 0.00 from A4 and from the reference");
    check(hi::ui::readoutText(0.0, OutputUnits::CentsFromC4, baroque) == "+101.27¢", "at A4 = 415 Hz, 0 V reads +101.27 cents from C4");
    // At C4 = 256 Hz: 256 Hz reads 0 cents from C4 and from the reference, and its A4, 430.54 Hz, 0 from A4
    hi::dsp::ReferencePitch scientific;
    scientific.note = 0; scientific.hz = 256.0;
    const double c256 = 0.75 + std::log2(256.0 / 440.0), a256 = c256 + 0.75;
    check(std::fabs(centsFrom(c256, OutputUnits::CentsFromC4, scientific)) < 1e-6 && std::fabs(centsFrom(c256, OutputUnits::CentsFromReference, scientific)) < 1e-6 &&
              std::fabs(centsFrom(a256, OutputUnits::CentsFromA4, scientific)) < 1e-6 && hi::ui::readoutText(a256, OutputUnits::CentsFromA4, scientific) == "+0.00¢",
          "at C4 = 256 Hz, 256 Hz reads 0.00 cents from C4 and from the reference, and 430.54 Hz 0.00 from A4");
    check(std::fabs(256.0 * std::pow(2.0, 0.75) - 430.54) < 0.005, "Scientific pitch's A4 is 430.54 Hz");
    // Hertz reads the output as it plays, whatever the reference
    check(hi::ui::readoutText(a415, OutputUnits::Hertz, baroque) == "415.00 Hz" && hi::ui::readoutText(a415, OutputUnits::Hertz, scientific) == "415.00 Hz",
          "Hertz reads 415.00 Hz for 415 Hz at any reference");
    // The widest cents, -10 V from A4 at 466 Hz
    hi::dsp::ReferencePitch chorton;
    chorton.hz = 466.0;
    check(hi::ui::readoutText(-10.0, OutputUnits::CentsFromA4, chorton) == "-12999.39¢", "-10 V reads -12999.39 cents from A4 at 466 Hz");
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
    check(stepsOf(mask::current(mask::retuned(maskOf(9, {0, 3}), 0, equalShape(12), equalShape(24)).mask, 24)).size() == 24,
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
