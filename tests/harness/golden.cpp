// Writes the latch trajectory goldens to stdout by driving the real PolyQuanta::process() with the scenarios in
// tests/golden/latch_scenarios.hpp. `make -C tests/harness golden` writes
// build/harness/latch_trajectories.txt; the committed copy is tests/golden/latch_trajectories.txt.
//
// Each scenario runs on a fresh module with one input channel, per-channel slew off and
// strength 1, configured before its first process() call, so the quantizer input equals the
// module input and the output is the latch's output.
#include "harness_common.hpp"
#include "../golden/latch_scenarios.hpp"
#include <cstring>

int main() {
    std::printf("# PolyQuanta latch trajectory goldens.\n");
    std::printf("# Written by tests/harness/golden.cpp from PolyQuanta::process() (plugin float flags,\n");
    std::printf("# 1 channel, no slew, strength 1). They pin the module's output, known bugs included;\n");
    std::printf("# each S line names the behavior its scenario shows, and a bug fix may change only the\n");
    std::printf("# trajectories that show that bug.\n");
    std::printf("# Inputs and configs: tests/golden/latch_scenarios.hpp. Checked by tests/LatchTrajectoryTests.cpp.\n");
    std::printf("# Block: \"S <name> <samples> <behavior>\", then \"<sample> <latchedNote> <out V>\" for\n");
    std::printf("# sample 0 and every sample where the note or the output changes, then \"E\".\n");
    for (const pqgolden::Scenario& s : pqgolden::buildScenarios()) {
        PolyQuanta* m = new PolyQuanta();
        rack::engine::Module::ProcessArgs args;
        args.sampleRate = 48000.f; args.sampleTime = 1.f / 48000.f; args.frame = 0;
        // Mark the ports patched the way the engine does (see harness_common.hpp); 1 channel.
        m->inputs[PolyQuanta::IN_INPUT].channels = 1;
        m->outputs[PolyQuanta::OUT_OUTPUT].channels = 1;
        m->settings.channels[0].quantize = true;
        m->settings.channels[0].slew = false;
        setTuning(*m, [&s](hi::dsp::TuningSettings& t) {
            t.tuningMode = s.tuningMode; t.edo = s.edo; t.nonOctaveSteps = s.nonOctaveSteps;
            t.nonOctavePeriodOct = s.nonOctavePeriodOct; t.rootNote = s.root; t.mask = s.mask;
        });
        hi::dsp::QuantizerSettings& q = m->settings.quantizer;
        q.position = s.pos; q.roundMode = s.round; q.stickinessCents = s.stick;
        q.strength = 1.f;
        std::printf("S %s %d %s\n", s.name.c_str(), (int)s.in.size(), s.behavior.c_str());
        int lastNote = 0; float lastOut = 0.f;
        for (size_t i = 0; i < s.in.size(); ++i) {
            m->inputs[PolyQuanta::IN_INPUT].setVoltage(s.in[i], 0);
            m->process(args); args.frame++;
            const int note = hi::dsp::noteNumber(m->engine.latch().ch[0].latched, m->tuning.latest());
            const float out = m->outputs[PolyQuanta::OUT_OUTPUT].getVoltage(0);
            // Bitwise change test so the golden records every distinct output value.
            if (i == 0 || note != lastNote || std::memcmp(&out, &lastOut, sizeof out) != 0)
                std::printf("%d %d %.9g\n", (int)i, note, out);
            lastNote = note; lastOut = out;
        }
        std::printf("E\n");
        delete m;
    }
    return 0;
}
