// Audit harness: compiles the real PolyQuanta module (src/PolyQuanta.cpp) into this
// translation unit and drives Module::process() directly, linked against the SDK's libRack.
// Nothing here modifies repo sources.
#include "PolyQuanta.cpp"
#include <chrono>
#include <cstdio>
#include <set>
#include <vector>
#include <string>
#include <cmath>

struct H {
    PolyQuanta* m;
    rack::engine::Module::ProcessArgs args;
    explicit H(int ch = 16) {
        m = new PolyQuanta();
        args.sampleRate = 48000.f; args.sampleTime = 1.f / 48000.f; args.frame = 0;
        // Rack 2 ignores setChannels() on a disconnected port; mark both ports patched the way the engine does.
        m->inputs[PolyQuanta::IN_INPUT].channels = ch;
        m->outputs[PolyQuanta::OUT_OUTPUT].channels = 1;
        for (int c = 0; c < 16; ++c) m->qzEnabled[c] = true;
        step();
    }
    ~H() { delete m; }
    void setIn(float v) { for (int c = 0; c < 16; ++c) m->inputs[PolyQuanta::IN_INPUT].setVoltage(v, c); }
    void setInCh(int c, float v) { m->inputs[PolyQuanta::IN_INPUT].setVoltage(v, c); }
    void step() { m->process(args); args.frame++; }
    float out(int c = 0) const { return m->outputs[PolyQuanta::OUT_OUTPUT].getVoltage(c); }
    // Configure tuning + scale. mask is root-relative (index 0 = root), as stored by the module.
    void cfgEDO(int edo, int root, const std::vector<uint8_t>& mask) {
        m->tuningMode = 0; m->edo = edo; m->rootNote = root;
        m->useCustomScale = true; m->customMaskGeneric = mask;
    }
    void cfgTET(int steps, float periodOct, int root, const std::vector<uint8_t>& mask) {
        m->tuningMode = 1; m->tetSteps = steps; m->tetPeriodOct = periodOct; m->rootNote = root;
        m->useCustomScale = true; m->customMaskGeneric = mask;
    }
    // Per-channel slew off (menu option): the default always slews >=0.2 ms (knobToSec(0) twice), see report.
    void noSlew() { for (int c = 0; c < 16; ++c) m->slewEnabled[c] = false; }
    void mode(int pos, int round, float stick) { m->quantizerPos = pos; m->quantRoundMode = round; m->stickinessCents = stick; }
};

static std::vector<uint8_t> maskFrom(int N, std::initializer_list<int> degs) {
    std::vector<uint8_t> m((size_t)N, 0); for (int d : degs) m[(size_t)(((d % N) + N) % N)] = 1; return m;
}
static std::vector<uint8_t> allOn(int N) { return std::vector<uint8_t>((size_t)N, 1); }
static const char* NN[12] = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
static inline int pmod(int a, int n) { int r = a % n; return r < 0 ? r + n : r; }
