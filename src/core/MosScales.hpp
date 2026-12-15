#pragma once
// MosScales: the MOS (moment of symmetry) scales of an equal tuning, which the Scale menu's "MOS scales ▸" offers,
// with their modes, the MOS test the SCALE box detects one by, and the labels both show (MOS scales and MOS detection
// in docs/design.md), without Rack. Every count is in the tuning's steps: N equal steps per period, an octave in an EDO.
#include <cstdint>
#include <string>
#include <vector>

namespace hi { namespace music { namespace mos {

// The greatest common divisor of a and b, never negative.
int gcdInt(int a, int b);

// Whether the chain of `m` notes 0, g, 2g, ... of generator `g` in N steps is a MOS of g's own (MOS detection): m
// different notes with two step sizes, which keeps two step sizes with the generator a hair above and below g, so
// every interval class comes in two sizes, as Wilson defines a MOS, and the scale isn't another generator's MOS. The
// hair is one step of N·k with k = 2m, so the test runs in integers: the chain's step sizes change only at generators
// p/j of the period with j up to 2m - 2, which a nudge of 1/(2mN) stays clear of. A chain of one step size, an equal
// scale, is none.
bool isMOS(int N, int g, int m);

// A MOS scale the Scale menu offers (MOS scales in docs/design.md).
struct MosScale {
    int notes = 0;        // its note count, m
    int bright = 0;       // its bright generator in steps, whose chain stacked up from the root is its brightest mode
    int large = 0;        // its large step in steps
    int small = 0;        // its small step in steps
    int largeCount = 0;   // how many large steps it has, the 5 of "5L 2s"
    int smallCount = 0;   // how many small steps it has, the 2 of "5L 2s"
    // Its bright generator's inverse in the period, the dark generator.
    int dark(int N) const { return N - bright; }
};

// Whether two MOS scales of one tuning are the same scale.
inline bool operator==(const MosScale& a, const MosScale& b) {
    return a.notes == b.notes && a.bright == b.bright && a.large == b.large && a.small == b.small &&
           a.largeCount == b.largeCount && a.smallCount == b.smallCount;
}

// The MOS scales of 4 to 24 notes, and fewer than N, that N equal steps of a period `periodCents` cents wide offer
// (MOS scales): for each of the ten just intervals narrower than the period, its nearest step and that step's inverse
// in the period form one generator pair; a pair of one step of N, or of N / gcd, is left out, since its chains are runs
// of equal steps; and each size whose chain is a MOS of that pair (isMOS) with its large step at most 6 times its small
// one is offered. Sorted by size, then by the smaller generator of each pair.
std::vector<MosScale> scalesOf(int N, double periodCents);

// A mode of a MOS scale: its notes with one of them as the root.
struct Mode {
    int up = 0;              // how many bright generators of its chain lie above the root, the 5 of "5|1"
    int down = 0;            // how many lie below it, the 1 of "5|1"
    std::vector<int> notes;  // its notes in steps above the root, from 0, sorted, as mask::fromSteps writes them
    std::string pattern;     // its steps from the root up, "L" for a large one and "s" for a small one, such as "LLsLLLs"
};

// The modes of `scale` in N steps, brightest first: the chain of its bright generator from the root up, "6|0" for 5L
// 2s, then each with one more generator below the root, down to "0|6", as the moment-of-symmetry library lists them
// (https://xenharmonic-devs.github.io/moment-of-symmetry/).
std::vector<Mode> modesOf(const MosScale& scale, int N);

// A 5L 2s mode's church name, Lydian for "6|0" to Locrian for "0|6", or nullptr for any other mode.
const char* churchName(const MosScale& scale, const Mode& mode);

// A just interval: one of the ten whose nearest steps MOS scales offer, or its inverse in the octave, by its ratio.
struct JustInterval {
    const char* ratio;   // such as "3/2"
    double cents;
};

// Of the ten just intervals and their inverses in the octave, such as 4/3 for 3/2, the one nearest `cents`.
const JustInterval& nearestInterval(double cents);

// The generator of `scale`, in N steps of a period `periodCents` wide, whose size the Scale menu shows with its nearest
// interval: the bright one, or its inverse if that lies nearer its own nearest interval, as in a non-octave tuning,
// whose inverse in the period is no interval's inverse, so Bohlen-Pierce's 1L 3s from 10 steps shows its 3 steps, near
// 9/7. In an octave the two always lie equally near, so the bright one shows.
int namedGenerator(const MosScale& scale, int N, double periodCents);

// A mode of a MOS scale, as the scale playing is one.
struct MosMode {
    MosScale scale;
    Mode mode;
};

// Whether a root-relative mask, one entry per step of N, is a mode of a MOS scale of 2 to 24 notes with the root among
// them (MOS detection), of any generator, one sharing a factor with N included, with the scale and the mode in `out`,
// as the Scale menu would list them.
bool findMOS(const std::vector<uint8_t>& mask, int N, MosMode& out);

// A MOS scale's generator row text in N steps, such as "gen 18\31 · 5L 2s": its bright generator as steps of N in
// backslash notation, then its counts of large and small steps (MOS scales).
std::string generatorLabel(const MosScale& scale, int N);
// A mode's name, such as "3|3 Dorian": how many bright generators climb above and below its root, then 5L 2s's church
// name.
std::string modeLabel(const MosScale& scale, const Mode& mode);
// A MOS mode's whole label in N steps, such as "MOS 7 · gen 18\31 · 5L 2s · 3|3 Dorian", which the SCALE box shows
// for a custom scale that is one (MOS detection).
std::string mosLabel(const MosMode& mos, int N);

// The generator coprime with N of N's most even m-note scale of one or two step sizes, nearest 7 or 3 twelfths of N on a
// tie, which the benchmark builds its seven-note masks with (tests/harness/bench.cpp).
int findBestGenerator(int N, int m);

}}} // namespace hi::music::mos
