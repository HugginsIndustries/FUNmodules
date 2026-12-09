// Latch trajectory tests.
// Replays every scenario in golden/latch_scenarios.hpp through hi::dsp::QuantLatch (channel 0)
// and compares each sample with golden/latch_trajectories.txt, which tests/harness/golden.cpp
// writes from the real PolyQuanta::process().
//
// Float flags: the goldens come from the plugin build (-O3 -funsafe-math-optimizations),
// core_tests builds with -O2 without them, once with fused multiply-adds, and the module output also passes through the
// strength blend in + (q - in) * 1. So the latched note must match exactly, and the output
// volts must match within VOLT_TOL (about 0.01 cent, far below any step or nudge).
#include "../src/core/QuantLatch.hpp"
#include "golden/latch_scenarios.hpp"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

// Absolute path set by tests/Makefile so the binary works from any directory.
#ifndef PQ_LATCH_GOLDENS
#define PQ_LATCH_GOLDENS "golden/latch_trajectories.txt"
#endif

namespace {

const float VOLT_TOL = 1e-5f; // volts

// One golden row: from `sample` on, the latch holds note `note` and outputs `out`.
struct Row { int sample; int note; float out; };
struct Golden { int samples = 0; std::vector<Row> rows; };

// Parse the golden file: "S <name> <samples> <behavior>", rows "<sample> <note> <out>", "E".
bool loadGoldens(const char* path, std::map<std::string, Golden>& goldens) {
    std::ifstream f(path);
    if (!f) return false;
    std::string line, cur;
    while (std::getline(f, line)) {
        if (line.empty() || line[0] == '#') continue;
        if (line[0] == 'S') {
            std::istringstream is(line.substr(2));
            is >> cur >> goldens[cur].samples;
        } else if (line[0] == 'E') {
            cur.clear();
        } else if (!cur.empty()) {
            Row r; std::istringstream is(line);
            if (is >> r.sample >> r.note >> r.out) goldens[cur].rows.push_back(r);
        }
    }
    return true;
}

} // namespace

namespace pqtests {

// Returns 0 when every scenario matches its golden sample by sample.
int run_latch_trajectory_tests() {
    std::map<std::string, Golden> goldens;
    if (!loadGoldens(PQ_LATCH_GOLDENS, goldens)) {
        std::fprintf(stderr, "Latch trajectory tests: cannot read %s\n", PQ_LATCH_GOLDENS);
        return 1;
    }
    const std::vector<pqgolden::Scenario> scenarios = pqgolden::buildScenarios();
    int failed = 0;
    long samples = 0;
    if (goldens.size() != scenarios.size()) {
        std::fprintf(stderr, "Latch trajectory tests: %zu goldens for %zu scenarios\n", goldens.size(), scenarios.size());
        ++failed;
    }
    for (const pqgolden::Scenario& sc : scenarios) {
        std::map<std::string, Golden>::const_iterator it = goldens.find(sc.name);
        if (it == goldens.end()) {
            std::fprintf(stderr, "  %s: no golden\n", sc.name.c_str());
            ++failed; continue;
        }
        const Golden& g = it->second;
        if (g.samples != (int)sc.in.size() || g.rows.empty() || g.rows[0].sample != 0) {
            std::fprintf(stderr, "  %s: golden has %d samples (%zu rows), scenario has %zu\n",
                         sc.name.c_str(), g.samples, g.rows.size(), sc.in.size());
            ++failed; continue;
        }
        // Fresh latch, configured the way golden.cpp configures the module.
        hi::dsp::QuantLatch latch;
        const hi::dsp::TuningTable table = hi::dsp::tableForSettings(sc.tuningMode, sc.edo, sc.nonOctaveSteps, sc.nonOctavePeriodOct, {},
                                                                     sc.root, sc.mask);
        hi::dsp::LatchSettings s;
        s.table = &table;
        s.quantRoundMode = sc.round; s.stickinessCents = sc.stick;
        s.clipLimit = 10.f; // module default range (OutputSettings::rangeVppIndex 0)
        size_t r = 0;
        int bad = 0;
        for (int i = 0; i < (int)sc.in.size(); ++i) {
            while (r + 1 < g.rows.size() && g.rows[r + 1].sample <= i) ++r; // golden row in force
            latch.beginCall(s); // once per process() call, as the module runs it
            const float out = (sc.pos == 0) ? latch.processPre(0, sc.in[i], 0)
                                            : latch.processPost(0, sc.in[i]);
            const int note = hi::dsp::noteNumber(latch.ch[0].latched, table);
            const Row& e = g.rows[r];
            if (note != e.note || !(std::fabs(out - e.out) <= VOLT_TOL)) {
                if (bad < 3)
                    std::fprintf(stderr, "  %s sample %d: in %.9g -> note %d out %.9g, golden note %d out %.9g\n",
                                 sc.name.c_str(), i, sc.in[i], note, out, e.note, e.out);
                ++bad;
            }
        }
        if (bad) {
            std::fprintf(stderr, "  %s: %d of %zu samples differ (behavior: %s)\n",
                         sc.name.c_str(), bad, sc.in.size(), sc.behavior.c_str());
            ++failed;
        }
        samples += (long)sc.in.size();
    }
    if (failed) {
        std::fprintf(stderr, "Latch trajectory tests FAILED: %d problem(s)\n", failed);
        return 1;
    }
    std::printf("Latch trajectory tests: %zu scenarios, %ld samples match the goldens.\n", scenarios.size(), samples);
    return 0;
}

} // namespace pqtests
