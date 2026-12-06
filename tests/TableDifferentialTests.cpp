// Differential tests: the tuning tables' lookups (src/core/TuningTable) against the quantizer's linear
// searches, across EDO 1-120, TET periods, roots, masks and bounds.
//   - The step lookups give exactly the linear searches' steps and voltages.
//   - snapTable, in cents, plays the same note as snapEDO except within one float ulp of a midpoint,
//     where snapEDO's float rounding and its tie rule decide; its output is identical in EDOs and within
//     one float ulp in periods that aren't a power of 2, since snapEDO rounds N / periodOct first.
//   - Old and new alike play only allowed notes, never go down as the input goes up, snap a snapped
//     value to itself, and move by exactly one period when the input moves by one period.
// Sample points sit where the choices are made: every midpoint between adjacent allowed notes within a
// period of 0, of each bound and of +-10 V, each also +-1e-9, 1e-7 and 1e-5 V off, the allowed notes
// there, and seeded random points.
#include "../src/core/TuningTable.hpp"
#include "../src/core/PolyQuantaCore.hpp"
#include "LinearSearches.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

namespace {

using hi::dsp::TuningTable;

int failures = 0;
long comparisons = 0;

// The configuration and point being checked, named in a failure's message.
struct Context { int n = 0; float periodOct = 1.f; int root = 0; int mask = 0; float v = 0.f; const char* snap = ""; } ctx;

void check(bool ok, const char* what, float a = NAN, float b = NAN) {
    ++comparisons;
    if (ok) return;
    if (failures < 20)
        std::fprintf(stderr, "  Table differential test failed: N=%d period=%.6g oct root=%d mask#%d at %.9g V%s%s: %s (%.9g, %.9g)\n",
                     ctx.n, ctx.periodOct, ctx.root, ctx.mask, ctx.v, *ctx.snap ? ", " : "", ctx.snap, what, a, b);
    ++failures;
}

// The quantizer's linear searches, the reference the tables must match (tests/LinearSearches.cpp).
namespace ref {
int nearest(float fs, const linear::Config& qc) { return linear::nearestAllowedStep((int)std::round(fs), fs, qc); }
int next(int s, int dir, const linear::Config& qc) { return linear::nextAllowedStep(s, dir, qc); }
bool allowed(int s, const linear::Config& qc) { return linear::isAllowedStep(s, qc); }
float snap(float v, const linear::Config& qc, float bound, bool toBound) { return linear::snapEDO(v, qc, bound, toBound); }
} // namespace ref

const float kPeriods[] = {1.f, std::log2(3.f / 2.f), std::log2(3.f), 0.5f};
const int kBoundCount = 3;
const float kBounds[kBoundCount] = {10.f, 2.f, 0.5f};
const double kOffsets[] = {0.0, 1e-9, -1e-9, 1e-7, -1e-7, 1e-5, -1e-5};
const int kRandomMasksEdo = 6;       // seeded random masks per EDO
const int kRandomMasksPeriod = 2;    // per EDO in each other period
const int kRandomPoints = 100;
const double kNearMidpoint = 1e-6;   // volts from a midpoint within which either note may win
const double kShiftClear = 5e-6;     // volts from a midpoint beyond which one period up is one period up

std::vector<uint8_t> randomMask(int n, std::mt19937& rng) {
    std::vector<uint8_t> m((size_t)n, 0);
    for (auto& bit : m) bit = (rng() % 3 == 0) ? 1 : 0;
    m[rng() % (unsigned)n] = 1;
    return m;
}

// The MOS presets the Scale menu offers for n steps: each curated generator at 5 to 9 notes.
std::vector<std::vector<uint8_t>> mosPresets(int n) {
    std::vector<std::vector<uint8_t>> out;
    const auto curated = hi::music::mos::curated.find(n);
    if (curated == hi::music::mos::curated.end()) return out;
    for (int g : curated->second)
        for (int size = 5; size <= 9; ++size) {
            const std::vector<int> cycle = hi::music::mos::generateCycle(n, g, size);
            if (cycle.size() < 2 || !hi::music::mos::isMOS(cycle, n)) continue;
            std::vector<uint8_t> m((size_t)n, 0);
            for (int s : cycle) m[(size_t)s] = 1;
            if (std::find(out.begin(), out.end(), m) == out.end()) out.push_back(m);
        }
    return out;
}

// All on, empty, one note, then the given MOS presets and `randomCount` seeded random masks.
std::vector<std::vector<uint8_t>> masksFor(int n, const std::vector<std::vector<uint8_t>>& mos, int randomCount, std::mt19937& rng) {
    std::vector<std::vector<uint8_t>> out;
    out.push_back(std::vector<uint8_t>((size_t)n, 1));
    out.push_back(std::vector<uint8_t>((size_t)n, 0));
    std::vector<uint8_t> single((size_t)n, 0);
    single[rng() % (unsigned)n] = 1;
    out.push_back(single);
    out.insert(out.end(), mos.begin(), mos.end());
    for (int r = 0; r < randomCount; ++r) out.push_back(randomMask(n, rng));
    return out;
}

// Volts from v to the nearest midpoint between adjacent allowed steps, or between adjacent steps when
// none is allowed.
double midpointDistance(const TuningTable& t, float v) {
    const double stepsPerVolt = (double)t.size() / (double)t.periodOct;
    const double fs = (double)v * stepsPerVolt;
    const int s = (int)std::floor(fs);
    if (t.nextUp[0] == 0) return std::fabs(fs - (s + 0.5)) / stepsPerVolt;
    const int a = hi::dsp::isAllowedStep(s, t) ? s : hi::dsp::nextAllowedStep(s, -1, t);   // at or below fs
    const int below = hi::dsp::nextAllowedStep(a, -1, t), b = hi::dsp::nextAllowedStep(a, +1, t);
    const int above = hi::dsp::nextAllowedStep(b, +1, t);
    double d = std::fabs(fs - 0.5 * (a + b));
    d = std::min(d, std::fabs(fs - 0.5 * (below + a)));
    d = std::min(d, std::fabs(fs - 0.5 * (b + above)));
    return d / stepsPerVolt;
}

struct Point { float v; double midDistance; };

// The sample points, ascending and without repeats.
std::vector<Point> pointsFor(const TuningTable& t, std::mt19937& rng) {
    const int n = t.size();
    const double stepVolts = (double)t.periodOct / n;
    const bool any = t.nextUp[0] != 0;
    std::vector<double> centres = {0.0, 10.0, -10.0};
    for (float b : kBounds) { centres.push_back(b); centres.push_back(-b); }
    std::vector<Point> out;
    for (double c : centres) {
        const int lo = (int)std::floor((c - t.periodOct) / stepVolts), hi = (int)std::ceil((c + t.periodOct) / stepVolts);
        bool havePrev = false;
        int prev = 0;
        for (int s = lo; s <= hi; ++s) {
            if (any && !hi::dsp::isAllowedStep(s, t)) continue;
            if (std::fabs(s * stepVolts) <= 10.5) out.push_back(Point{(float)(s * stepVolts), 0.0});
            if (havePrev) {
                const double mid = 0.5 * (prev + s) * stepVolts;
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

// One snap's results at every point, for the properties: its output, its output snapped again, and the
// input one period up snapped.
struct Snaps { std::vector<float> out, again, up; };

// The properties every snap must have: it plays an allowed step, a rising input never falls, snapping a
// snapped value gives it back, and one period up plays one period up (as a step, since the input plus a
// period isn't exact in float) away from midpoints.
void checkProperties(const TuningTable& t, const std::vector<Point>& pts, const Snaps& snaps, const char* snap) {
    const int n = t.size();
    const double stepsPerVolt = (double)n / (double)t.periodOct;
    const bool any = t.nextUp[0] != 0;
    ctx.snap = snap;
    for (size_t i = 0; i < pts.size(); ++i) {
        ctx.v = pts[i].v;
        const int step = (int)std::lround((double)snaps.out[i] * stepsPerVolt);
        check(!any || hi::dsp::isAllowedStep(step, t), "plays an allowed step", snaps.out[i]);
        check(i == 0 || snaps.out[i] >= snaps.out[i - 1], "a rising input doesn't fall", snaps.out[i], i ? snaps.out[i - 1] : NAN);
        check(snaps.again[i] == snaps.out[i], "snapping a snapped value gives it back", snaps.again[i], snaps.out[i]);
        if (pts[i].midDistance > kShiftClear && std::fabs(pts[i].v) <= 9.f)
            check((int)std::lround((double)snaps.up[i] * stepsPerVolt) == step + n, "one period up plays one period up", snaps.up[i], snaps.out[i]);
    }
    ctx.snap = "";
}

// One configuration: the step lookups and the table's snapEDO against the linear searches, exactly;
// snapTable against the linear snapEDO; and the properties of all three snaps.
void runConfig(int n, float periodOct, int root, const std::vector<uint8_t>& mask, int maskIndex, std::mt19937& rng) {
    const TuningTable t = hi::dsp::makeEqualTable(n, 1200.0 * (double)periodOct, mask.data(), n, root);
    linear::Config qc;
    qc.edo = n; qc.periodOct = periodOct; qc.root = root;
    qc.customMaskGeneric = mask.data(); qc.customMaskLen = n;
    const std::vector<Point> pts = pointsFor(t, rng);
    const bool exactPeriod = powerOfTwo(periodOct);
    const double stepsPerVolt = (double)n / (double)periodOct, stepCents = t.periodCents / n;
    Snaps linearSnaps, tableSnaps, centsSnaps;
    ctx.n = n; ctx.periodOct = periodOct; ctx.root = root; ctx.mask = maskIndex;
    for (const Point& p : pts) {
        ctx.v = p.v;

        // Step lookups, from the input in fractional steps as the latch computes it
        const float fs = (float)((double)p.v * (double)n / (double)periodOct);
        const int s = (int)std::round(fs);
        const int latched = ref::nearest(fs, qc);
        check(hi::dsp::nearestAllowedStep(fs, t) == latched, "nearestAllowedStep");
        check(hi::dsp::isAllowedStep(s, t) == ref::allowed(s, qc), "isAllowedStep");
        for (int dir : {+1, -1}) {
            check(hi::dsp::nextAllowedStep(s, dir, t) == ref::next(s, dir, qc), "nextAllowedStep from the rounded input");
            check(hi::dsp::nextAllowedStep(latched, dir, t) == ref::next(latched, dir, qc), "nextAllowedStep from the latched step");
        }

        // Snaps, unbounded (b = -1) and at each bound
        float oldUnbounded = 0.f, centsUnbounded = 0.f;
        for (int b = -1; b < kBoundCount; ++b) {
            const bool bounded = b >= 0;
            const float bound = bounded ? kBounds[b] : 10.f;
            const float old = ref::snap(p.v, qc, bound, bounded);
            const float table = hi::dsp::snapEDO(p.v, t, bound, bounded);
            const float cents = hi::dsp::snapTable(p.v, t, bound, bounded);
            if (!bounded) { oldUnbounded = old; centsUnbounded = cents; }
            check(table == old, bounded ? "the table's bounded snapEDO" : "the table's snapEDO", table, old);

            if (cents == old) continue;
            if (!exactPeriod && std::fabs(cents - old) <= ulp(std::max(std::fabs(cents), std::fabs(old)))) continue;
            if (bounded) {
                // A bound only moves the two apart where the unbounded snaps already differ
                check(centsUnbounded != oldUnbounded, "bounded snapTable and snapEDO differ only where unbounded they do", cents, old);
                continue;
            }
            // Different notes: the input must sit at their midpoint, and snapTable's note must be the
            // nearer by the notes' exact pitches, the upper on a tie
            const long kCents = std::lround((double)cents * stepsPerVolt), kOld = std::lround((double)old * stepsPerVolt);
            const double cNew = (double)kCents * stepCents, cOld = (double)kOld * stepCents, c = (double)p.v * 1200.0;
            const double dNew = std::fabs(c - cNew), dOld = std::fabs(c - cOld);
            const bool nearMid = std::fabs(c - 0.5 * (cNew + cOld)) <= kNearMidpoint * 1200.0;
            const bool ownRule = dNew < dOld - hi::dsp::kTieCents || (std::fabs(dNew - dOld) <= hi::dsp::kTieCents && kCents > kOld);
            check(nearMid && ownRule, "snapTable and snapEDO differ only at a midpoint, by snapTable's own rule", cents, old);
        }

        // Each snap's output, snapped again, and one period up, for the properties
        linearSnaps.out.push_back(oldUnbounded);
        linearSnaps.again.push_back(ref::snap(oldUnbounded, qc, 10.f, false));
        linearSnaps.up.push_back(ref::snap(p.v + periodOct, qc, 10.f, false));
        const float tableOut = hi::dsp::snapEDO(p.v, t);
        tableSnaps.out.push_back(tableOut);
        tableSnaps.again.push_back(hi::dsp::snapEDO(tableOut, t));
        tableSnaps.up.push_back(hi::dsp::snapEDO(p.v + periodOct, t));
        centsSnaps.out.push_back(centsUnbounded);
        centsSnaps.again.push_back(hi::dsp::snapTable(centsUnbounded, t));
        centsSnaps.up.push_back(hi::dsp::snapTable(p.v + periodOct, t));
    }
    checkProperties(t, pts, linearSnaps, "linear snapEDO");
    checkProperties(t, pts, tableSnaps, "table snapEDO");
    checkProperties(t, pts, centsSnaps, "snapTable");
}

// Every EDO from 1 to 120 with every mask kind, at every root up to 12-EDO and one seeded root above,
// since the root only rotates the scale; then each other period with one MOS preset, fewer random masks
// and one root. The full product would take hours, since the linear searches are O(N).
void runMatrix() {
    std::mt19937 rng(20261205);
    for (int n = 1; n <= 120; ++n) {
        const std::vector<std::vector<uint8_t>> mos = mosPresets(n);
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

} // namespace

namespace pqtests {
int run_table_differential_tests() {
    failures = 0;
    comparisons = 0;
    runMatrix();
    if (failures) std::fprintf(stderr, "Table differential tests: %d of %ld checks failed\n", failures, comparisons);
    else std::printf("Table differential tests: %ld checks pass.\n", comparisons);
    return failures ? 1 : 0;
}
}
