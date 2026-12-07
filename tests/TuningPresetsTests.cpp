// Unit tests for the built-in tunings (src/core/TuningPresets): each just tuning's notes against its ratios,
// each non-octave preset's step against its published value, and each historical temperament's notes against
// a published table, each source cited beside its values here as in the code.
#include "../src/core/TuningPresets.hpp"
#include "../src/core/TuningTable.hpp"
#include "TuningLookups.hpp"
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    if (!ok) { std::fprintf(stderr, "  Tuning preset test failed: %s\n", what.c_str()); ++failures; }
}

double cents(double ratio) { return 1200.0 * std::log2(ratio); }

// Whether `t` has the notes `expected`, in cents from its first note, each within `tolerance`.
bool notesWithin(const hi::dsp::UnequalTuning* t, const std::vector<double>& expected, double tolerance, std::string* worst) {
    if (!t || t->offsets.size() != expected.size()) return false;
    bool ok = true;
    for (size_t i = 0; i < expected.size(); ++i)
        if (std::fabs(t->offsets[i] - expected[i]) > tolerance) {
            ok = false;
            if (worst->empty()) *worst = " (note " + std::to_string(i) + ": " + std::to_string(t->offsets[i]) + ", published " + std::to_string(expected[i]) + ")";
        }
    return ok;
}

// The Just intonation group's tunings are their ratios, exactly as cents of them, with their periods, and
// each holds the table invariants.
void testJustTuningsMatchTheirRatios() {
    struct Expected { const char* name; std::vector<double> ratios; double period; };
    const Expected expected[] = {
        // https://en.wikipedia.org/wiki/Pythagorean_tuning, its 12-tone table from its tonic
        {"Pythagorean", {1.0, 256.0 / 243, 9.0 / 8, 32.0 / 27, 81.0 / 64, 4.0 / 3, 729.0 / 512, 3.0 / 2, 128.0 / 81, 27.0 / 16, 16.0 / 9, 243.0 / 128}, 2.0},
        // https://en.wikipedia.org/wiki/Five-limit_tuning, the asymmetric scale
        {"5-limit just", {1.0, 16.0 / 15, 9.0 / 8, 6.0 / 5, 5.0 / 4, 4.0 / 3, 45.0 / 32, 3.0 / 2, 8.0 / 5, 5.0 / 3, 9.0 / 5, 15.0 / 8}, 2.0},
        {"Otonal 8–16", {8.0 / 8, 9.0 / 8, 10.0 / 8, 11.0 / 8, 12.0 / 8, 13.0 / 8, 14.0 / 8, 15.0 / 8}, 2.0},
        {"Utonal 16–8", {16.0 / 16, 16.0 / 15, 16.0 / 14, 16.0 / 13, 16.0 / 12, 16.0 / 11, 16.0 / 10, 16.0 / 9}, 2.0},
        {"Odd harmonics", {3.0 / 3, 5.0 / 3, 7.0 / 3}, 3.0},
    };
    const std::vector<hi::dsp::UnequalTuning>& group = hi::music::justIntonationPresets();
    check(group.size() == sizeof(expected) / sizeof(expected[0]), "Just intonation has five tunings");
    for (const Expected& e : expected) {
        const hi::dsp::UnequalTuning* t = &pqtests::builtIn(e.name);
        std::vector<double> notes;
        for (double r : e.ratios) notes.push_back(cents(r));
        std::string worst;
        check(notesWithin(t, notes, 1e-9, &worst) && t->periodCents == cents(e.period), std::string(e.name) + " is its ratios" + worst);
        if (t) {
            const hi::dsp::TuningTable table = hi::dsp::unequalTable(*t, 0, nullptr, 0);
            const char* broken = hi::dsp::checkTable(table);
            check(broken == nullptr, std::string(e.name) + " holds the invariants" + (broken ? std::string(": ") + broken : ""));
        }
    }
}

// The non-octave presets' steps are their published values.
void testNonOctaveStepsArePublished() {
    const std::vector<hi::music::NonOctavePreset>& presets = hi::music::nonOctavePresets();
    auto step = [](const char* name) {
        const hi::music::NonOctavePreset& p = pqtests::nonOctavePreset(name);
        return 1200.0 * (double)p.periodOct / p.steps;
    };
    // Wendy Carlos's own steps, to a tenth of a cent (https://www.wendycarlos.com/resources/pitch.html)
    check(std::fabs(step("Carlos Alpha") - 78.0) < 0.05, "Carlos Alpha's step is Carlos's 78.0 cents");
    check(std::fabs(step("Carlos Beta") - 63.8) < 0.05, "Carlos Beta's step is Carlos's 63.8 cents");
    check(std::fabs(step("Carlos Gamma") - 35.1) < 0.05, "Carlos Gamma's step is Carlos's 35.1 cents");
    // Beta's least-squares fit, as https://en.wikipedia.org/wiki/Wendy_Carlos_scales gives it, to the float
    // period's precision
    check(std::fabs(step("Carlos Beta") - 63.832932576) < 1e-5, "Carlos Beta's step is the published 63.832932576 cents");
    // Each Carlos step is the least-squares fit of its steps to 3:2, 5:4 and 6:5, as the page computes beta's:
    // the squared error rises a thousandth of a cent either way
    struct Carlos { const char* name; int fifth, majorThird, minorThird; };
    for (const Carlos& c : {Carlos{"Carlos Alpha", 9, 5, 4}, Carlos{"Carlos Beta", 11, 6, 5}, Carlos{"Carlos Gamma", 20, 11, 9}}) {
        auto error = [&](double s) {
            const double a = c.fifth * s - cents(1.5), b = c.majorThird * s - cents(1.25), d = c.minorThird * s - cents(1.2);
            return a * a + b * b + d * d;
        };
        const double s = step(c.name);
        check(error(s) < error(s - 0.001) && error(s) < error(s + 0.001), std::string(c.name) + "'s step is its least-squares fit");
    }
    // 13 equal steps of the tritave, 1901.955 cents (https://en.wikipedia.org/wiki/Bohlen%E2%80%93Pierce_scale)
    check(std::fabs(13.0 * step("Bohlen-Pierce") - 1901.955) < 0.0005, "Bohlen-Pierce is 13 steps of the 1901.955-cent tritave");
    // Equal steps of φ, 1.618033988749894 (https://en.wikipedia.org/wiki/Golden_ratio)
    const float phiOct = (float)std::log2(1.618033988749894);
    for (const char* name : {"Golden Ratio", "Fibonacci (5-tone)", "Fibonacci (8-tone)"})
        check(pqtests::nonOctavePreset(name).periodOct == phiOct, std::string(name) + "'s period is φ");
    check(presets.size() == 7, "Non-octave has seven presets");
}

// The historical temperaments' notes are their published values, to the precision each source gives.
void testHistoricalNotesArePublished() {
    const std::vector<hi::dsp::UnequalTuning>& group = hi::music::historicalPresets();
    check(group.size() == 3, "Historical temperaments has three tunings");
    std::string worst;
    // https://en.wikipedia.org/wiki/Werckmeister_temperament and https://www.kylegann.com/histune.html, to the
    // thousandth of a cent they give
    check(notesWithin(&pqtests::builtIn("Werckmeister III"),
                      {0, 90.225, 192.180, 294.135, 390.225, 498.045, 588.270, 696.090, 792.180, 888.270, 996.090, 1092.180}, 0.0005, &worst),
          "Werckmeister III's notes are published" + worst);
    // Vallotti's differences from 12-tone equal temperament with A fixed, C to B, to a tenth of a cent
    // (https://en.wikipedia.org/wiki/Vallotti_temperament), counted from C: each note within the two
    // differences' rounding
    const double fromEqual[12] = {+5.9, 0.0, +2.0, +3.9, -2.0, +7.8, -2.0, +3.9, +2.0, 0.0, +5.9, -3.9};
    std::vector<double> vallotti;
    for (int k = 0; k < 12; ++k) vallotti.push_back(100.0 * k + fromEqual[k] - fromEqual[0]);
    worst.clear();
    check(notesWithin(&pqtests::builtIn("Vallotti"), vallotti, 0.1 + 1e-9, &worst), "Vallotti's notes are published" + worst);
    // Kyle Gann's quarter-comma meantone, to a tenth of a cent (https://www.kylegann.com/histune.html), except
    // G: Gann gives 696.8, against his own D of 193.2, two fifths up less an octave, and the fifth of 5^(1/4),
    // 696.578 cents, that defines the tuning (https://en.wikipedia.org/wiki/Meantone_temperament), so G is
    // that fifth, rounded as he rounds
    worst.clear();
    check(notesWithin(&pqtests::builtIn("Quarter-comma meantone"),
                      {0, 76.0, 193.2, 310.3, 386.3, 503.4, 579.5, 696.6, 772.6, 889.7, 1006.8, 1082.9}, 0.05 + 1e-9, &worst),
          "quarter-comma meantone's notes are published" + worst);
    const hi::dsp::UnequalTuning* meantone = &pqtests::builtIn("Quarter-comma meantone");
    // Its whole tone, 193.157 cents (https://en.wikipedia.org/wiki/Meantone_temperament)
    check(meantone && std::fabs(meantone->offsets[2] - 193.157) < 0.0005, "quarter-comma meantone's whole tone is 193.157 cents");
    for (const hi::dsp::UnequalTuning& t : group) {
        const char* broken = hi::dsp::checkTable(hi::dsp::unequalTable(t, 0, nullptr, 0));
        check(broken == nullptr && t.periodCents == 1200.0, t.name + " holds the invariants and repeats at the octave");
    }
}

// unequalPresets lists every built-in unequal tuning, Just intonation's then Historical temperaments', and
// findUnequalPreset names a built-in only by its notes, period and name together, so the Tuning menu names the
// built-in that plays, also after a patch saved on another system reloads it with a last bit rounded
// differently, and nothing else.
void testFindingBuiltIns() {
    std::vector<const hi::dsp::UnequalTuning*> expected;
    for (const auto* group : {&hi::music::justIntonationPresets(), &hi::music::historicalPresets()})
        for (const hi::dsp::UnequalTuning& t : *group) expected.push_back(&t);
    check(hi::music::unequalPresets() == expected && expected.size() == 8, "unequalPresets lists the eight built-ins, by group");
    for (const hi::dsp::UnequalTuning* built : hi::music::unequalPresets()) {
        const hi::dsp::UnequalTuning& t = *built;
        hi::dsp::UnequalTuning copy = t;
        check(hi::music::findUnequalPreset(copy) == &t && hi::music::findUnequalPreset(t.name) == &t, t.name + " is found");
        for (double& cents : copy.offsets) cents = std::nextafter(cents, 1e9);
        copy.periodCents = std::nextafter(copy.periodCents, 0.0);
        check(hi::music::findUnequalPreset(copy) == &t, t.name + " with each value a last bit off is found");
        copy = t;
        copy.name = "Imported";
        check(hi::music::findUnequalPreset(copy) == nullptr, t.name + " renamed is not");
        copy = t;
        copy.offsets.back() += 0.001;
        check(hi::music::findUnequalPreset(copy) == nullptr, t.name + " with a note moved is not");
    }
    check(hi::music::findUnequalPreset(std::string("Meantone")) == nullptr, "no built-in is named Meantone");
    for (const hi::music::NonOctavePreset& p : hi::music::nonOctavePresets())
        check(hi::music::findNonOctavePreset(p.steps, p.periodOct) == &p, std::string(p.name) + " is found");
    check(hi::music::findNonOctavePreset(9, std::log2(1.5f)) == nullptr, "9 steps of an exact 3:2 is no preset");
}

} // namespace

namespace pqtests {
// Returns 0 when every tuning preset test passes.
int run_tuning_presets_tests() {
    failures = 0;
    testJustTuningsMatchTheirRatios();
    testNonOctaveStepsArePublished();
    testHistoricalNotesArePublished();
    testFindingBuiltIns();
    if (failures) std::fprintf(stderr, "Tuning preset tests FAILED: %d check(s)\n", failures);
    return failures ? 1 : 0;
}
}
