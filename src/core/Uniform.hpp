#pragma once
// Uniform: the module's random generator, which the core draws from without Rack: strum's Random delays (Strum), the
// vibrato's Drift (Vibrato), and Rack's Randomize's picks of the tuning, root and scale (randomizeStrip in
// StripSteps.hpp, Rack's Randomize on PolyQuanta). The module gives it to the engine and to randomizeStrip, and
// core_tests a generator of their own.

namespace hi { namespace dsp {

// A uniform random float in [0, 1), from the module's generator, such as Rack's rack::random::uniform, one global
// xoroshiro128+ whose draw is a few integer operations, with no allocation and no lock, so the audio thread draws
// from it.
typedef float (*Uniform)();

}} // namespace hi::dsp
