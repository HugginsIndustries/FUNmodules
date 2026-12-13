// Module harness: compiles the real PolyQuanta module (src/PolyQuanta.cpp) and Blank (src/Blank.cpp), which the plugin's
// init registers, into this translation unit and drives Module::process() directly, linked against the SDK's libRack.
// module_check also compiles the module template (template/TemplateModule.cpp). Nothing here modifies repo sources.
#pragma once
#include "PolyQuanta.cpp"
#include "Blank.cpp"
#include <chrono>
#include <cstdio>
#include <vector>
#include <string>
#include <cmath>
#include <functional>

// A Rack context with an engine, which a ParamQuantity's getValue and setValue go through, and Rack's own undo
// history, for the harness programs that link rack_context.cpp: slew_golden, output_golden and module_check.
void initRackContext();
// Empties Rack's undo history (rack_context.cpp).
void freshHistory();
// Rack's own scene, with its rack, which Blank's resize asks for room and Rack's ModuleMove finds a module's widget in,
// built and deleted in rack_context.cpp, since Rack keeps its constructor and destructor to itself (PRIVATE in the SDK's
// include/app/Scene.hpp), with the tips window Rack shows at launch left out.
rack::app::Scene* newRackScene();
void deleteRackScene(rack::app::Scene* scene);

struct H {
    PolyQuanta* m;
    rack::engine::Module::ProcessArgs args;
    explicit H(int ch = PolyQuanta::kChannels) {
        m = new PolyQuanta();
        args.sampleRate = 48000.f; args.sampleTime = 1.f / 48000.f; args.frame = 0;
        // Rack 2 ignores setChannels() on a disconnected port; mark both ports patched the way the engine does.
        m->inputs[PolyQuanta::POLY_INPUT].channels = ch;
        m->outputs[PolyQuanta::POLY_OUTPUT].channels = 1;
        step();
    }
    ~H() { delete m; }
    void step() { m->process(args); args.frame++; }
    // Configure tuning + scale. mask is root-relative (index 0 = root), as stored by the module.
    void cfgEDO(int edo, int root, const std::vector<uint8_t>& mask);
    // Knob k of channel c's block (hi::dsp::ChannelKnob) set to v, and its value.
    void knob(int c, int k, float v) { m->params[(size_t)PolyQuanta::blockParam(c, k)].setValue(v); }
    float knob(int c, int k) const { return m->params[(size_t)PolyQuanta::blockParam(c, k)].getValue(); }
    // Every channel's rise and fall TIME knobs at 0, so no channel glides (Zero slew).
    void noSlew() {
        for (int c = 0; c < PolyQuanta::kChannels; ++c) {
            knob(c, hi::dsp::ChannelKnob::RiseTime, 0.f);
            knob(c, hi::dsp::ChannelKnob::FallTime, 0.f);
        }
    }
    // Channel c's own IN patched with a cable of `channels` voices, 0 to pull it, as Rack's engine marks a port
    void plugIn(int c, int channels = 1) { m->inputs[PolyQuanta::CH_INPUT + c].channels = channels; }
    void playIn(int c, float v, int voice = 0) { m->inputs[PolyQuanta::CH_INPUT + c].setVoltage(v, voice); }
    // MOD n+1 patched with a cable of `channels` voices, or MOD ALL for n of kChannels, 0 to pull it, and its voice k's
    // voltage, which moves knob k of its channels' blocks (MOD inputs)
    rack::engine::Input& modJack(int n) { return m->inputs[n < PolyQuanta::kChannels ? (int)PolyQuanta::MOD_INPUT + n : (int)PolyQuanta::MOD_ALL_INPUT]; }
    void plugMod(int n, int channels) { modJack(n).channels = channels; }
    void playMod(int n, int k, float v) { modJack(n).setVoltage(v, k); }
    float outJack(int c) const { return m->outputs[PolyQuanta::CH_OUTPUT + c].getVoltage(0); }
    float polyOut(int c) const { return m->outputs[PolyQuanta::POLY_OUTPUT].getVoltage(c); }
    int polyOutChannels() const { return m->outputs[PolyQuanta::POLY_OUTPUT].getChannels(); }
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
