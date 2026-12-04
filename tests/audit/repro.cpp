// Targeted repros for the audit report (real module code, no slew unless stated).
#include "harness_common.hpp"

static std::string ns(float v) {
    float semis = v * 12.f; int n = (int)std::lround(semis); float dev = (semis - n) * 100.f;
    return rack::string::f("%s%d%+.0fc", NN[pmod(n, 12)], 4 + (int)std::floor(n / 12.0), dev);
}
static float run(H& h, float v, int n = 50) { h.setIn(v); for (int i = 0; i < n; ++i) h.step(); return h.out(); }

int main() {
    std::printf("R1: Post/Nearest, preset 'Chord: Major 7' {0,4,7,11}, stick 5c — down-threshold uses the up-gap\n");
    for (int root : {0, 2, 7}) {
        H h; h.cfgEDO(12, root, maskFrom(12, {0,4,7,11})); h.mode(1, 1, 5.f); h.noSlew();
        for (float semis : {9.2f, 9.5f, 9.9f, 10.2f}) {
            float v = (semis + root) / 12.f; float o = run(h, v);
            std::printf("  root %-2s in %-10s -> out %-8s (nearest chord tone: %s)\n", NN[root], ns(v).c_str(), ns(o).c_str(), NN[(11 + root) % 12]);
        }
    }
    std::printf("R1b: same input, Pre/Nearest root C: in A4+50 -> %s\n", [](){ H h; h.cfgEDO(12, 0, maskFrom(12, {0,4,7,11})); h.mode(0, 1, 5.f); h.noSlew(); return ns(run(h, 9.5f/12.f)); }().c_str());

    std::printf("\nR2: Post/Directional (defaults), chromatic 12-EDO, held input slightly off-grid\n");
    for (float c : {+1.f, +10.f, -10.f, +40.f}) {
        H h; h.cfgEDO(12, 0, allOn(12)); h.mode(1, 0, 5.f); h.noSlew();
        run(h, 0.f); float o = run(h, (0.f + c / 100.f) / 12.f + 0.f);
        std::printf("  in C4%+.0fc held -> out %s\n", c, ns(o).c_str());
    }
    std::printf("  root sweep: C major, held input F4+20c, every root (input transposed with root):\n   ");
    for (int root = 0; root < 12; ++root) {
        H h; h.cfgEDO(12, root, maskFrom(12, {0,2,4,5,7,9,11})); h.mode(1, 0, 5.f); h.noSlew();
        float v = (5.2f + root) / 12.f; run(h, 0.f); float o = run(h, v);
        std::printf(" %s:%s", NN[root], ns(o - root / 12.f).c_str());
    }
    std::printf("   (expected F4 or G4; shown relative to root)\n");

    std::printf("\nR3: Post/Directional, 1-sample step into off-scale D#4 from C4 (C major, no slew)\n  ");
    { H h; h.cfgEDO(12, 0, maskFrom(12, {0,2,4,5,7,9,11})); h.mode(1, 0, 5.f); h.noSlew(); run(h, 0.f);
      h.setIn(3.f / 12.f); for (int i = 0; i < 4; ++i) { h.step(); std::printf("s%d=%s ", i + 1, ns(h.out()).c_str()); } std::printf("\n"); }

    std::printf("\nR4: 53-EDO diatonic MOS (g31, 7 notes), Post/Nearest, root 0: inputs near the large step\n");
    { std::vector<uint8_t> mk((size_t)53, 0); for (int p : hi::music::mos::generateCycle(53, 31, 7)) mk[(size_t)p] = 1;
      std::printf("  degrees:"); for (int i = 0; i < 53; ++i) if (mk[(size_t)i]) std::printf(" %d", i); std::printf("\n");
      H h; h.cfgEDO(53, 0, mk); h.mode(1, 1, 5.f); h.noSlew();
      for (float st : {4.5f, 5.0f, 6.0f, 7.0f}) { float v = st / 53.f; float o = run(h, v); std::printf("  in step %.1f (%.0fc) -> out step %.2f\n", st, st * 1200 / 53, o * 53); } }

    std::printf("\nR5: 'Select aligned 12-EDO notes' (copied logic, PolyQuanta.cpp:4733-4741) with 24-EDO root 1\n  absolute steps selected:");
    { int N = 24, root = 1; std::vector<uint8_t> mk((size_t)N, 0);
      for (int d = 0; d < N; ++d) { int n = ((root + d) % N + N) % N; bool aligned = (d % (N / 12)) == 0; int bit = (((n - root) % N + N) % N); mk[(size_t)bit] = aligned; }
      for (int s = 0; s < N; ++s) if (mk[(size_t)pmod(s - root, N)]) std::printf(" %d", s); std::printf("  (all odd = quarter tones, none on the 12-EDO grid)\n"); }

    std::printf("\nR6: effective Pre stickiness for TET (Hs = Hc*N/1200 ignores period; true steps = Hc*N/(1200*p))\n");
    struct T { const char* n; int N; float p; } ts[] = {{"Carlos Alpha", 9, std::log2(1.5f)}, {"Carlos Gamma", 20, std::log2(1.5f)}, {"Bohlen-Pierce", 13, std::log2(3.f)}, {"Golden 12", 12, std::log2(1.618f)}};
    for (auto& t : ts) { float stepC = 1200.f * t.p / t.N; float Hc = std::min(20.f, 0.4f * stepC); float eff = Hc * t.p;
      std::printf("  %-14s step %.1fc: user 20c -> clamp %.1fc -> Pre applies %.1fc (Post applies %.1fc)\n", t.n, stepC, Hc, eff, Hc); }

    std::printf("\nR7: status-line stickiness max vs effective cap\n");
    for (int N : {5, 12, 24, 31, 53, 120}) { float stepC = 1200.f / N; std::printf("  %3d-EDO: status says max %.0fc, effective max %.1fc\n", N, std::floor(0.4f * stepC), std::min(20.f, 0.4f * stepC)); }

    std::printf("\nR8: default slew path: knobToSec(0)=%.6g s, two of them = %.6g s vs MIN_SEC %.6g -> noSlew=%d\n",
        hi::ui::ExpTimeQuantity::knobToSec(0.f), 2 * hi::ui::ExpTimeQuantity::knobToSec(0.f), hi::consts::MIN_SEC,
        (int)(2 * hi::ui::ExpTimeQuantity::knobToSec(0.f) <= hi::consts::MIN_SEC));
    { H h; h.cfgEDO(12, 0, allOn(12)); h.mode(1, 1, 0.f); run(h, 0.f); h.setIn(1.f); int k = 0; while (h.out() < 1.f - 1e-6f && k < 1000) { h.step(); ++k; }
      std::printf("  0 -> 1 V jump with all slew knobs at 0 reaches target after %d samples at 48 kHz\n", k); }

    std::printf("\nR9: unconnected input still processes 16 channels: ");
    { PolyQuanta* m = new PolyQuanta(); rack::engine::Module::ProcessArgs a; a.sampleRate = 48000; a.sampleTime = 1 / 48000.f; a.frame = 0;
      m->process(a); std::printf("curProcN=%d\n", m->polyTrans.curProcN); delete m; }

    // P10: in Post the slew rate comes from |target - lastOut| (the quantized output), so the
    // slew freezes once the quantized note reaches the target, leaving the quantizer input short.
    std::printf("\nR10: Post, default slew, C major, held A3 (-0.25 V) from 0 V for 0.25 s\n");
    for (int rm : {0, 1}) {
        H h; h.cfgEDO(12, 0, maskFrom(12, {0,2,4,5,7,9,11})); h.mode(1, rm, 5.f);
        h.setIn(-3 / 12.f); for (int i = 0; i < 12000; ++i) h.step();
        std::printf("  round %-7s: out=%.4f V (target -0.2500), quantizer input (slew state)=%.4f V\n",
                    rm ? "Nearest" : "Dir", h.out(0), h.m->prevYRel[0]);
    }
    return 0;
}
