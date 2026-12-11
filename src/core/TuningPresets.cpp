// The built-in non-octave and unequal tunings, each from its published definition, with its source.
#include "TuningPresets.hpp"
#include <algorithm>
#include <cmath>

namespace hi { namespace music {

namespace {

double centsOf(double ratio) { return 1200.0 * std::log2(ratio); }

// A Wendy Carlos scale's period, `fifthSteps` of its steps, in octaves. Carlos chose each step to approximate
// the just 3:2, 5:4 and 6:5 in the given numbers of steps, and gives the steps to a tenth of a cent: alpha
// 78.0, beta 63.8 and gamma 35.1 cents (https://www.wendycarlos.com/resources/pitch.html). The step here is
// the least-squares fit to those three intervals, as https://en.wikipedia.org/wiki/Wendy_Carlos_scales
// computes it for beta, 63.832932576 cents, citing Benson, Music: a Mathematical Offering, pp. 221–4; that
// page gives the step counts used below.
float carlosPeriodOct(int fifthSteps, int majorThirdSteps, int minorThirdSteps) {
    const double fit = (fifthSteps * std::log2(3.0 / 2.0) + majorThirdSteps * std::log2(5.0 / 4.0) +
                        minorThirdSteps * std::log2(6.0 / 5.0)) /
                       (double)(fifthSteps * fifthSteps + majorThirdSteps * majorThirdSteps + minorThirdSteps * minorThirdSteps);
    return (float)(fifthSteps * fit);
}

// A tuning from its ratios above 1/1, ascending, and its period's ratio.
hi::dsp::UnequalTuning fromRatios(const char* name, std::initializer_list<double> ratios, double periodRatio) {
    hi::dsp::UnequalTuning t;
    t.name = name;
    t.periodCents = centsOf(periodRatio);
    for (double r : ratios) t.offsets.push_back(centsOf(r));
    return t;
}

// A 12-note octave tuning from its chain of 11 fifths, in cents, starting `chainStart` fifths from C, such as
// -3 for a chain from E♭; its notes count from C.
hi::dsp::UnequalTuning fromFifths(const char* name, int chainStart, std::initializer_list<double> fifths) {
    std::vector<double> chain(1, 0.0);
    for (double f : fifths) chain.push_back(chain.back() + f);
    const double c = chain[(size_t)-chainStart];
    hi::dsp::UnequalTuning t;
    t.name = name;
    t.periodCents = 1200.0;
    for (double cents : chain) {
        double offset = std::fmod(cents - c, 1200.0);
        if (offset < 0.0) offset += 1200.0;
        t.offsets.push_back(offset);
    }
    std::sort(t.offsets.begin(), t.offsets.end());
    return t;
}

// The tritave, 3:1, and the golden ratio, φ = (1 + √5) / 2 (https://en.wikipedia.org/wiki/Golden_ratio), in
// octaves.
float tritaveOct() { return (float)std::log2(3.0); }
float goldenRatioOct() { return (float)std::log2((1.0 + std::sqrt(5.0)) / 2.0); }

// Whether two lists of cents hold the same notes, as a patch saved on another system's maths library loads them.
bool sameCents(double a, double b) { return std::fabs(a - b) < 1e-6; }

} // namespace

const std::vector<EdoQuickPick>& edoQuickPicks() {
    static const std::vector<EdoQuickPick> v{
        {5,  "Equal pentatonic; spacious, open."},
        {6,  "Whole-tone planing; dreamy."},
        {7,  "“Neutral diatonic” with singable modes."},
        {8,  "Symmetric; tritone center."},
        {9,  "Neutral chain; edgy fifths."},
        {10, "Wide-step palette; broad fifth analogue."},
        {11, "Neutral 2nds/3rds; distinctive color."},
        {12, "Baseline tonal workflow & compatibility."},
        {13, "Blackwood flavor; coherent alien triads."},
        {14, "Slightly finer than 12; softened fifths."},
        {16, "Binary grid; symmetric flows."},
        {17, "Alt to 12; bright minor/soft major."},
        {18, "Third-tone palette ideal for expressive slides."},
        {19, "Meantone-like diatonicism; strong fifths."},
        {20, "Hybrid diatonic/symmetric design."},
        {22, "Porcupine temperament; crunchy chords."},
        {24, "Quarter-tone system; nests with 12."},
        {25, "Mid-resolution microtonal; pairs with 50."},
        {26, "Neutral thirds; distinctive harmonic color."},
        {27, "Tripled 9-EDO; third-tone precision."},
        {29, "Superpyth temperament; wide fifths."},
        {31, "Meantone champion; near-JI accuracy."},
        {34, "Superpyth double; enhanced precision."},
        {36, "Sixth-tone system; dense inflection."},
        {38, "Double-19; added precision."},
        {41, "Strong 7-limit approximations."},
        {43, "Partch-like color while equal."},
        {44, "Double-22; finer porcupine grain."},
        {48, "Eighth-tone; nests with 12/24."},
        {50, "Fine control; halves of 25-EDO."},
        {52, "Double-26; smoother stepwork."},
        {53, "Near-JI accuracy; 5/7-limit hero."},
        {55, "Divisible by 5 & 11; limit color sets."},
        {60, "Five per semitone; consistent micro-bends."},
        {62, "Double-31; precise meantone family."},
        {64, "Power-of-two grid; precise experiments."},
        {72, "Twelfth-tone system; embeds 12/24/36."},
        {96, "Sixteenth-tone; detailed retuning."},
        {120, "Ultra-fine granularity; easy rescaling."},
    };
    return v;
}

const std::vector<NonOctavePreset>& nonOctavePresets() {
    static const std::vector<NonOctavePreset> v{
        {"Carlos Alpha", 9, carlosPeriodOct(9, 5, 4), "Experimental"},
        {"Carlos Beta", 11, carlosPeriodOct(11, 6, 5), "Experimental"},
        {"Carlos Gamma", 20, carlosPeriodOct(20, 11, 9), "Experimental"},
        // 13 equal steps of the tritave (https://en.wikipedia.org/wiki/Bohlen%E2%80%93Pierce_scale)
        {"Bohlen-Pierce", 13, tritaveOct(), "Bohlen-Pierce"},
        // Equal steps of the golden ratio
        {"Golden Ratio", 12, goldenRatioOct(), "Golden Ratio Scales"},
        {"Fibonacci (5-tone)", 5, goldenRatioOct(), "Fibonacci Scales"},
        {"Fibonacci (8-tone)", 8, goldenRatioOct(), "Fibonacci Scales"},
    };
    return v;
}

const NonOctavePreset& defaultNonOctavePreset() { return nonOctavePresets().front(); }

const NonOctavePreset* findNonOctavePreset(int steps, float periodOct) {
    for (const NonOctavePreset& p : nonOctavePresets())
        if (p.steps == steps && std::fabs(p.periodOct - periodOct) < 1e-6f) return &p;
    return nullptr;
}

const std::vector<hi::dsp::UnequalTuning>& justIntonationPresets() {
    static const std::vector<hi::dsp::UnequalTuning> v{
        // The 12-tone Pythagorean scale of https://en.wikipedia.org/wiki/Pythagorean_tuning, its chain of fifths
        // running 5 below the tonic to 6 above, so its tritone is 729/512
        fromRatios("Pythagorean", {1.0, 256.0 / 243.0, 9.0 / 8.0, 32.0 / 27.0, 81.0 / 64.0, 4.0 / 3.0, 729.0 / 512.0, 3.0 / 2.0,
                                   128.0 / 81.0, 27.0 / 16.0, 16.0 / 9.0, 243.0 / 128.0}, 2.0),
        // The asymmetric 12-tone five-limit scale of https://en.wikipedia.org/wiki/Five-limit_tuning, the one it
        // gives the justest ratios
        fromRatios("5-limit just", {1.0, 16.0 / 15.0, 9.0 / 8.0, 6.0 / 5.0, 5.0 / 4.0, 4.0 / 3.0, 45.0 / 32.0, 3.0 / 2.0,
                                    8.0 / 5.0, 5.0 / 3.0, 9.0 / 5.0, 15.0 / 8.0}, 2.0),
        // Harmonics 8 to 15 over 8, and subharmonics 16 to 9 under 16, as Partch's otonality and utonality
        // (https://en.wikipedia.org/wiki/Otonality_and_utonality)
        fromRatios("Otonal 8–16", {1.0, 9.0 / 8.0, 5.0 / 4.0, 11.0 / 8.0, 3.0 / 2.0, 13.0 / 8.0, 7.0 / 4.0, 15.0 / 8.0}, 2.0),
        fromRatios("Utonal 16–8", {1.0, 16.0 / 15.0, 8.0 / 7.0, 16.0 / 13.0, 4.0 / 3.0, 16.0 / 11.0, 8.0 / 5.0, 16.0 / 9.0}, 2.0),
        // Harmonics 3, 5 and 7 over 3, in the tritave, 3:1, the odd harmonics the Bohlen-Pierce scale is built on
        // (https://en.wikipedia.org/wiki/Bohlen%E2%80%93Pierce_scale)
        fromRatios("Odd harmonics", {1.0, 5.0 / 3.0, 7.0 / 3.0}, 3.0),
    };
    return v;
}

const std::vector<hi::dsp::UnequalTuning>& historicalPresets() {
    // The pure fifth, and the Pythagorean comma, 3^12 / 2^19, by which 12 pure fifths overshoot 7 octaves
    const double p = centsOf(3.0 / 2.0);
    const double pythagoreanComma = centsOf(531441.0 / 524288.0);
    // Quarter-comma meantone's fifth, 5^(1/4), so four fifths less two octaves make a just 5:4
    // (https://en.wikipedia.org/wiki/Meantone_temperament), in Kyle Gann's chain from E♭ to G♯, with the
    // wolf between G♯ and E♭ (https://www.kylegann.com/histune.html)
    const double q = centsOf(5.0) / 4.0;
    // Werckmeister III: C–G, G–D, D–A and B–F♯ each a quarter of the Pythagorean comma narrow, the other
    // fifths pure (https://en.wikipedia.org/wiki/Werckmeister_temperament, https://www.kylegann.com/histune.html)
    const double w = p - pythagoreanComma / 4.0;
    // Vallotti, as https://en.wikipedia.org/wiki/Vallotti_temperament gives its modern version: F–C, C–G, G–D,
    // D–A, A–E and E–B each a sixth of the Pythagorean comma narrow, the other six fifths pure
    const double v6 = p - pythagoreanComma / 6.0;
    static const std::vector<hi::dsp::UnequalTuning> v{
        fromFifths("Quarter-comma meantone", -3, {q, q, q, q, q, q, q, q, q, q, q}),
        //                     C–G G–D D–A A–E E–B B–F♯ F♯–C♯ C♯–G♯ G♯–D♯ D♯–A♯ A♯–F
        fromFifths("Werckmeister III", 0, {w, w, w, p, p, w, p, p, p, p, p}),
        //               F–C C–G G–D D–A A–E E–B B–F♯ F♯–C♯ C♯–G♯ G♯–D♯ D♯–A♯
        fromFifths("Vallotti", -1, {v6, v6, v6, v6, v6, v6, p, p, p, p, p}),
    };
    return v;
}

const std::vector<const hi::dsp::UnequalTuning*>& unequalPresets() {
    static const std::vector<const hi::dsp::UnequalTuning*> v = [] {
        std::vector<const hi::dsp::UnequalTuning*> all;
        for (const auto* group : {&justIntonationPresets(), &historicalPresets()})
            for (const hi::dsp::UnequalTuning& t : *group) all.push_back(&t);
        return all;
    }();
    return v;
}

const hi::dsp::UnequalTuning* findUnequalPreset(const hi::dsp::UnequalTuning& tuning) {
    for (const hi::dsp::UnequalTuning* p : unequalPresets()) {
        if (p->name != tuning.name || p->offsets.size() != tuning.offsets.size() || !sameCents(p->periodCents, tuning.periodCents)) continue;
        bool same = true;
        for (size_t i = 0; i < p->offsets.size(); ++i) same = same && sameCents(p->offsets[i], tuning.offsets[i]);
        if (same) return p;
    }
    return nullptr;
}

const hi::dsp::UnequalTuning* findUnequalPreset(const std::string& name) {
    for (const hi::dsp::UnequalTuning* p : unequalPresets()) if (p->name == name) return p;
    return nullptr;
}

}} // namespace hi::music
