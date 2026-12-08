// Module harness: compiles the real PolyQuanta module (src/PolyQuanta.cpp) into this
// translation unit and drives Module::process() directly, linked against the SDK's libRack.
// Nothing here modifies repo sources.
#pragma once
#include "PolyQuanta.cpp"
#include <chrono>
#include <cstdio>
#include <vector>
#include <string>
#include <cmath>
#include <functional>

// A Rack context with an engine, which a ParamQuantity's getValue and setValue go through, for the harness
// programs that link rack_context.cpp: slew_golden, output_golden and module_check.
void initRackContext();

struct H {
    PolyQuanta* m;
    rack::engine::Module::ProcessArgs args;
    explicit H(int ch = 16) {
        m = new PolyQuanta();
        args.sampleRate = 48000.f; args.sampleTime = 1.f / 48000.f; args.frame = 0;
        // Rack 2 ignores setChannels() on a disconnected port; mark both ports patched the way the engine does.
        m->inputs[PolyQuanta::IN_INPUT].channels = ch;
        m->outputs[PolyQuanta::OUT_OUTPUT].channels = 1;
        for (int c = 0; c < hi::dsp::kChannelCount; ++c) m->settings.channels[c].quantize = true;
        step();
    }
    ~H() { delete m; }
    void step() { m->process(args); args.frame++; }
    // Configure tuning + scale. mask is root-relative (index 0 = root), as stored by the module.
    void cfgEDO(int edo, int root, const std::vector<uint8_t>& mask);
    // Every channel's "Slew processing enabled" menu option off, so no knob setting glides.
    void noSlew() { for (int c = 0; c < hi::dsp::kChannelCount; ++c) m->settings.channels[c].slew = false; }
    void mode(int pos, int round, float stick) {
        hi::dsp::QuantizerSettings& q = m->settings.quantizer;
        q.position = pos; q.roundMode = round; q.stickinessCents = stick;
    }
};

// Sets several of the module's tuning settings at once, as a patch loads them: `set` changes a copy of the current
// ones, which the tuning model then loads, publishing their table.
static void setTuning(PolyQuanta& m, const std::function<void(hi::dsp::TuningSettings&)>& set) {
    hi::dsp::TuningSettings t = m.tuning.settings();
    set(t);
    m.tuning.load(t);
}

inline void H::cfgEDO(int edo, int root, const std::vector<uint8_t>& mask) {
    setTuning(*m, [&](hi::dsp::TuningSettings& t) { t.tuningMode = hi::dsp::kTuningEdo; t.edo = edo; t.rootNote = root; t.mask = mask; });
}

static std::vector<uint8_t> maskFrom(int N, std::initializer_list<int> degs) {
    std::vector<uint8_t> m((size_t)N, 0); for (int d : degs) m[(size_t)(((d % N) + N) % N)] = 1; return m;
}
static std::vector<uint8_t> allOn(int N) { return std::vector<uint8_t>((size_t)N, 1); }
