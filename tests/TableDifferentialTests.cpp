// Differential tests: the tuning tables' lookups (src/core/TuningTable) against the quantizer's linear
// searches, across EDO 1-120, non-octave periods, roots and masks, and tables placed on a reference pitch, whose
// origin the linear searches are given: 13-EDO, 10-EDO and Bohlen-Pierce at A4 = 440 Hz and at C4 = 256 Hz.
//   - nearestAllowedNote, in cents, picks the linear nearest search's note, except within one float ulp of
//     the midpoint of the two candidates, in steps or in volts, where the linear search's float steps
//     decided and nearestAllowedNote applies its own rule.
//   - A note's voltage from cents is identical to the step quantizer's in EDOs and within one float ulp in
//     periods that aren't a power of 2, where the step quantizer rounds N / periodOct first, and in placed
//     tables, where the two add the origin in their own order.
//   - The table's midpoints put every float within 2 ulps of each on the side the linear steps' midpoints do, but
//     a float exactly on a placed table's midpoint, which may round to either side.
//   - nearestAllowedNote plays only allowed notes, never goes down as the input goes up, snaps a snapped
//     value to itself, and moves by exactly one period when the input moves by one period.
// Sample points sit where the choices are made: every midpoint between adjacent allowed notes within a
// period of 0 and of +-10 V, each also +-1e-9, 1e-7 and 1e-5 V off, the allowed notes there, and seeded
// random points.
#include "../src/core/TuningTable.hpp"
#include "../src/core/MosScales.hpp"
#include "../src/core/ScaleMask.hpp"
#include "../src/core/TuningPresets.hpp"
#include "LinearSearches.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

namespace {

using hi::dsp::TuningTable;

int failures = 0;
long comparisons = 0;

// The configuration and point being checked, named in a failure's message.
struct Context { int n = 0; float periodOct = 1.f; int root = 0; int mask = 0; float v = 0.f; const char* snap = ""; const char* placed = ""; } ctx;

void check(bool ok, const char* what, float a = NAN, float b = NAN) {
    ++comparisons;
    if (ok) return;
    if (failures < 20)
        std::fprintf(stderr, "  Table differential test failed: N=%d period=%.6g oct%s root=%d mask#%d at %.9g V%s%s: %s (%.9g, %.9g)\n",
                     ctx.n, ctx.periodOct, ctx.placed, ctx.root, ctx.mask, ctx.v, *ctx.snap ? ", " : "", ctx.snap, what, a, b);
    ++failures;
}

// The quantizer's linear searches, the reference the tables must match (tests/LinearSearches.cpp).
namespace ref {
int nearest(float fs, const linear::Config& qc) { return linear::nearestAllowedStep((int)std::round(fs), fs, qc); }
} // namespace ref

const float kPeriods[] = {1.f, std::log2(3.f / 2.f), std::log2(3.f), 0.5f};
const double kOffsets[] = {0.0, 1e-9, -1e-9, 1e-7, -1e-7, 1e-5, -1e-5};
const int kRandomMasksEdo = 6;       // seeded random masks per EDO
const int kRandomMasksPeriod = 2;    // per EDO in each other period
const int kRandomPoints = 100;
const double kShiftClear = 5e-6;     // volts from a midpoint beyond which one period up is one period up

std::vector<uint8_t> randomMask(int n, std::mt19937& rng) {
    std::vector<uint8_t> m((size_t)n, 0);
    for (auto& bit : m) bit = (rng() % 3 == 0) ? 1 : 0;
    m[rng() % (unsigned)n] = 1;
    return m;
}

// The MOS scales the Scale menu offers for n steps of an octave, each in its brightest mode.
std::vector<std::vector<uint8_t>> mosScales(int n) {
    std::vector<std::vector<uint8_t>> out;
    for (const hi::music::mos::MosScale& s : hi::music::mos::scalesOf(n, 1200.0))
        out.push_back(hi::music::mask::fromSteps(hi::music::mos::modesOf(s, n)[0].notes, n));
    return out;
}

// All on, one note, then the given MOS scales and `randomCount` seeded random masks. No mask is empty,
// since a table plays an empty mask as every note, as the linear searches didn't.
std::vector<std::vector<uint8_t>> masksFor(int n, const std::vector<std::vector<uint8_t>>& mos, int randomCount, std::mt19937& rng) {
    std::vector<std::vector<uint8_t>> out;
    out.push_back(std::vector<uint8_t>((size_t)n, 1));
    std::vector<uint8_t> single((size_t)n, 0);
    single[rng() % (unsigned)n] = 1;
    out.push_back(single);
    out.insert(out.end(), mos.begin(), mos.end());
    for (int r = 0; r < randomCount; ++r) out.push_back(randomMask(n, rng));
    return out;
}

using hi::dsp::noteNumber;
using hi::dsp::noteOfNumber;

// Whether note number s is in the scale, and the next allowed note above it (dir > 0) or below it.
bool allowed(const TuningTable& t, int s) { return t.allowed[(size_t)noteOfNumber(s, t).entry] != 0; }
int nextAllowed(const TuningTable& t, int s, int dir) { return noteNumber(hi::dsp::nextAllowedNote(noteOfNumber(s, t), dir, t), t); }

// The table's origin, the pitch of its note 0 above 0 V, in its own steps: 0 until it is placed on a reference, which the
// linear searches, whose step 0 is on 0 V, are given by counting steps from it.
double originSteps(const TuningTable& t) { return t.originCents * (double)t.size() / t.periodCents; }

// Volts from v to the nearest midpoint between adjacent allowed steps.
double midpointDistance(const TuningTable& t, float v) {
    const double stepsPerVolt = (double)t.size() / (double)t.periodOct;
    const double fs = (double)v * stepsPerVolt - originSteps(t);
    const int s = (int)std::floor(fs);
    const int a = allowed(t, s) ? s : nextAllowed(t, s, -1);   // at or below fs
    const int below = nextAllowed(t, a, -1), b = nextAllowed(t, a, +1);
    const int above = nextAllowed(t, b, +1);
    double d = std::fabs(fs - 0.5 * (a + b));
    d = std::min(d, std::fabs(fs - 0.5 * (below + a)));
    d = std::min(d, std::fabs(fs - 0.5 * (b + above)));
    return d / stepsPerVolt;
}

struct Point { float v; double midDistance; };

// The sample points, ascending and without repeats.
std::vector<Point> pointsFor(const TuningTable& t, std::mt19937& rng) {
    const int n = t.size();
    const double stepVolts = (double)t.periodOct / n, origin = originSteps(t);
    std::vector<double> centres = {0.0, 10.0, -10.0};
    std::vector<Point> out;
    for (double c : centres) {
        const int lo = (int)std::floor((c - t.periodOct) / stepVolts - origin), hi = (int)std::ceil((c + t.periodOct) / stepVolts - origin);
        bool havePrev = false;
        int prev = 0;
        for (int s = lo; s <= hi; ++s) {
            if (!allowed(t, s)) continue;
            if (std::fabs((s + origin) * stepVolts) <= 10.5) out.push_back(Point{(float)((s + origin) * stepVolts), 0.0});
            if (havePrev) {
                const double mid = (0.5 * (prev + s) + origin) * stepVolts;
                if (std::fabs(mid) <= 10.5)
                    for (double o : kOffsets) out.push_back(Point{(float)(mid + o), 0.0});
            }
            prev = s;
            havePrev = true;
        }
    }
    std::uniform_real_distribution<float> uniform(-10.f, 10.f);
    for (int i = 0; i < kRandomPoints; ++i) out.push_back(Point{uniform(rng), 0.0});
    for (float v : {-10.f, 0.f, 10.f}) out.push_back(Point{v, 0.0});
    std::sort(out.begin(), out.end(), [](const Point& a, const Point& b) { return a.v < b.v; });
    out.erase(std::unique(out.begin(), out.end(), [](const Point& a, const Point& b) { return a.v == b.v; }), out.end());
    for (Point& p : out) p.midDistance = midpointDistance(t, p.v);
    return out;
}

bool powerOfTwo(float periodOct) {
    int e;
    return std::frexp(periodOct, &e) == 0.5f;
}

// One float ulp at x's magnitude.
float ulp(float x) {
    return std::nextafter(std::fabs(x), INFINITY) - std::fabs(x);
}

// One snap's results at every point, for the properties, as notes: its note, its output's note snapped
// again, and the input one period up snapped.
struct Snaps { std::vector<int> out, again, up; };

// The properties every snap must have: it plays an allowed note, a rising input never falls, snapping a
// snapped value gives it back, and one period up plays one period up away from midpoints.
void checkProperties(const TuningTable& t, const std::vector<Point>& pts, const Snaps& snaps, const char* snap) {
    const int n = t.size();
    ctx.snap = snap;
    for (size_t i = 0; i < pts.size(); ++i) {
        ctx.v = pts[i].v;
        check(allowed(t, snaps.out[i]), "plays an allowed note", (float)snaps.out[i]);
        check(i == 0 || snaps.out[i] >= snaps.out[i - 1], "a rising input doesn't fall", (float)snaps.out[i], i ? (float)snaps.out[i - 1] : NAN);
        check(snaps.again[i] == snaps.out[i], "snapping a snapped value gives it back", (float)snaps.again[i], (float)snaps.out[i]);
        if (pts[i].midDistance > kShiftClear && std::fabs(pts[i].v) <= 9.f)
            check(snaps.up[i] == snaps.out[i] + n, "one period up plays one period up", (float)snaps.up[i], (float)snaps.out[i]);
    }
    ctx.snap = "";
}

// The table's midpoints against the linear steps': for every allowed step a within reach of the points and
// the next allowed step b, every float within 2 ulps of their midpoint is above the table's midpoint from a
// exactly when it is above the steps' midpoint, and below the table's midpoint from b likewise.
void checkMidpoints(const TuningTable& t, const std::vector<Point>& pts) {
    const int n = t.size();
    const double stepsPerVolt = (double)n / (double)t.periodOct, origin = originSteps(t);
    ctx.snap = "midpoints";
    for (const Point& p : pts) {
        const int a = (int)std::floor((double)p.v * stepsPerVolt - origin);
        if (!allowed(t, a)) continue;
        const int b = nextAllowed(t, a, +1);
        const double M = 0.5 * (a + b);
        const hi::dsp::TableNote ka = noteOfNumber(a, t), kb = noteOfNumber(b, t);
        const double upAt = t.originCents + (double)ka.period * t.periodCents + t.midUp[(size_t)ka.entry];
        const double downAt = t.originCents + (double)kb.period * t.periodCents + t.midDn[(size_t)kb.entry];
        float y = (float)((M + origin) / stepsPerVolt);
        for (int k = 0; k < 2; ++k) y = std::nextafter(y, -INFINITY);
        for (int k = 0; k < 5; ++k, y = std::nextafter(y, INFINITY)) {
            ctx.v = y;
            const double fs = (double)y * (double)n / (double)t.periodOct - origin, cents = (double)y * 1200.0;
            // A float on the midpoint itself, in exact arithmetic, as 0.25 V is in 13-EDO placed at A4 = 440 Hz, is on
            // neither side: the table adds a placed origin to its midpoints and the steps here take it from the input,
            // so each rounds its own way, and either side is right
            if (origin != 0.0 && std::fabs(fs - M) <= 1e-9) continue;
            check((cents > upAt) == (fs > M), "a float is above the table's midpoint from a note where it is above the steps' midpoint", (float)a, (float)b);
            check((cents < downAt) == (fs < M), "a float is below the table's midpoint from a note where it is below the steps' midpoint", (float)a, (float)b);
        }
    }
    ctx.snap = "";
}

// One configuration: nearestAllowedNote against the linear nearest search, and its notes' voltages
// against the step quantizer's; the table's midpoints; and nearestAllowedNote's properties. With `reference`, the
// table is placed on it, and the linear searches count their steps from its origin.
void runConfig(int n, float periodOct, int root, const std::vector<uint8_t>& mask, int maskIndex, std::mt19937& rng,
               const hi::dsp::ReferencePitch* reference = nullptr, const char* placed = "") {
    TuningTable t = hi::dsp::makeEqualTable(n, 1200.0 * (double)periodOct, mask.data(), n, root);
    if (reference) hi::dsp::placeOnReference(t, *reference);
    const double origin = originSteps(t);
    linear::Config qc;
    qc.edo = n; qc.periodOct = periodOct; qc.root = root;
    qc.customMaskGeneric = mask.data(); qc.customMaskLen = n;
    const std::vector<Point> pts = pointsFor(t, rng);
    const bool exactPeriod = powerOfTwo(periodOct);
    const double stepsPerVolt = (double)n / (double)periodOct;
    const float stepsPerVoltF = (float)n / periodOct;
    Snaps centsSnaps;
    auto voltsOf = [&](int note) { return hi::dsp::noteVolts(noteOfNumber(note, t), t); };
    auto nearest = [&](float v) { return noteNumber(hi::dsp::nearestAllowedNote(v, t), t); };
    ctx.n = n; ctx.periodOct = periodOct; ctx.root = root; ctx.mask = maskIndex; ctx.placed = placed;
    for (const Point& p : pts) {
        ctx.v = p.v;
        // nearestAllowedNote against the linear nearest search, from the input in fractional steps as the
        // step latch computed it
        const int old = ref::nearest((float)((double)p.v * (double)n / (double)periodOct - origin), qc);
        const int note = nearest(p.v);
        if (note != old) {
            // Only within a float ulp of the midpoint of two neighbouring notes, where the linear search's
            // float steps can't tell them apart, and by nearestAllowedNote's own rule
            const int lo = std::min(note, old), hi = std::max(note, old);
            const hi::dsp::TableNote kl = noteOfNumber(lo, t);
            const double mid = t.originCents + (double)kl.period * t.periodCents + t.midUp[(size_t)kl.entry];   // the table's own
            const double fs = (double)p.v * stepsPerVolt - origin;
            const bool adjacent = nextAllowed(t, lo, +1) == hi;
            const bool nearMid = std::fabs(fs - 0.5 * (lo + hi)) <= (double)ulp((float)std::max(std::max(std::abs(lo), std::abs(hi)), hi - lo)) ||
                                 std::fabs(p.v - (float)(mid / 1200.0)) <= ulp(p.v);
            const bool tie = (float)(mid / 1200.0) == p.v;
            const bool rule = tie ? note == (((hi - lo) % 2 != 0 && mid < 0.0) ? lo : hi) : note == ((double)p.v * 1200.0 > mid ? hi : lo);
            check(adjacent && nearMid && rule, "nearestAllowedNote differs only within a float ulp of a midpoint, by its rule", (float)note, (float)old);
        }
        // The note's voltage, from cents, against the step quantizer's for the same note, counted from the origin
        const float stepVolts = reference ? (float)(((double)note + origin) / stepsPerVolt) : (float)note / stepsPerVoltF;
        const float centsVolts = voltsOf(note);
        if (centsVolts != stepVolts)
            check((!exactPeriod || reference) && std::fabs(centsVolts - stepVolts) <= ulp(std::max(std::fabs(centsVolts), std::fabs(stepVolts))),
                  "a note's voltage from cents is the step quantizer's, within one ulp where the period isn't a power of 2 or the table is placed",
                  centsVolts, stepVolts);

        // The note, its voltage snapped again, and one period up, for the properties
        centsSnaps.out.push_back(note);
        centsSnaps.again.push_back(nearest(centsVolts));
        centsSnaps.up.push_back(nearest(p.v + periodOct));
    }
    checkProperties(t, pts, centsSnaps, "nearestAllowedNote");
    checkMidpoints(t, pts);
}

// Every EDO from 1 to 120 with every mask kind, at every root up to 12-EDO and one seeded root above,
// since the root only rotates the scale; then each other period with one MOS scale, fewer random masks
// and one root. The full product would take hours, since the linear searches are O(N).
void runMatrix() {
    std::mt19937 rng(20261205);
    for (int n = 1; n <= 120; ++n) {
        const std::vector<std::vector<uint8_t>> mos = mosScales(n);
        const std::vector<std::vector<uint8_t>> masks = masksFor(n, mos, kRandomMasksEdo, rng);
        std::vector<int> roots;
        if (n <= 12) for (int r = 0; r < n; ++r) roots.push_back(r);
        else roots.push_back((int)(rng() % (unsigned)n));
        for (int root : roots)
            for (size_t mi = 0; mi < masks.size(); ++mi) runConfig(n, 1.f, root, masks[mi], (int)mi, rng);
        const std::vector<std::vector<uint8_t>> oneMos(mos.begin(), mos.begin() + std::min<size_t>(1, mos.size()));
        for (size_t pi = 1; pi < sizeof kPeriods / sizeof kPeriods[0]; ++pi) {
            const std::vector<std::vector<uint8_t>> few = masksFor(n, oneMos, kRandomMasksPeriod, rng);
            const int root = (int)(rng() % (unsigned)n);
            for (size_t mi = 0; mi < few.size(); ++mi) runConfig(n, kPeriods[pi], root, few[mi], (int)mi, rng);
        }
    }
}

// Tables placed on a reference pitch, whose note 0 moves off 0 V, against the linear searches counting from it: 13-EDO,
// whose origin is a quarter step below 0 V at A4 = 440 Hz, 10-EDO, half a step below, and Bohlen-Pierce, at A4 = 440 Hz
// and at C4 = 256 Hz, each with every mask kind at every root, from a seed of their own so the matrix above keeps its.
void runPlaced() {
    std::mt19937 rng(20261214);
    hi::dsp::ReferencePitch a440, scientific;
    scientific.note = 0;
    scientific.hz = 256.0;
    struct Placed { const hi::dsp::ReferencePitch* reference; const char* name; };
    struct Tuning { int n; float periodOct; };
    float tritave = 0.f;
    for (const hi::music::NonOctavePreset& p : hi::music::nonOctavePresets())
        if (std::string(p.name) == "Bohlen-Pierce") tritave = p.periodOct;
    check(tritave > 1.f, "Bohlen-Pierce is a built-in tuning");
    for (const Placed& placed : {Placed{&a440, " placed at A4 = 440 Hz"}, Placed{&scientific, " placed at C4 = 256 Hz"}})
        for (const Tuning& tuning : {Tuning{13, 1.f}, Tuning{10, 1.f}, Tuning{13, tritave}}) {
            const std::vector<std::vector<uint8_t>> mos = tuning.periodOct == 1.f ? mosScales(tuning.n) : std::vector<std::vector<uint8_t>>();
            const std::vector<std::vector<uint8_t>> masks = masksFor(tuning.n, mos, kRandomMasksEdo, rng);
            for (int root = 0; root < tuning.n; ++root)
                for (size_t mi = 0; mi < masks.size(); ++mi)
                    runConfig(tuning.n, tuning.periodOct, root, masks[mi], (int)mi, rng, placed.reference, placed.name);
        }
}

} // namespace

namespace pqtests {
int run_table_differential_tests() {
    failures = 0;
    comparisons = 0;
    runMatrix();
    runPlaced();
    if (failures) std::fprintf(stderr, "Table differential tests: %d of %ld checks failed\n", failures, comparisons);
    else std::printf("Table differential tests: %ld checks pass.\n", comparisons);
    return failures ? 1 : 0;
}
}
