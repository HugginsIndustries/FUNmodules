// The vibrato's depth in steps (Vibrato.hpp), which the engine works out only when what it's worked out from changes.
#include "Vibrato.hpp"

namespace hi { namespace dsp {

// The note one step from k in direction `dir`: the tuning's next note, or with `inScale` the scale's.
static TableNote stepFrom(TableNote k, int dir, const TuningTable& t, bool inScale) {
    return inScale ? nextAllowedNote(k, dir, t) : noteOfNumber(noteNumber(k, t) + dir, t);
}

// The cents from note k to `steps` steps in direction `dir`, at least 0: the whole steps' note, then the fraction's
// share of the way on to the step after it.
static double centsAway(TableNote k, int dir, double steps, const TuningTable& t, bool inScale) {
    const int whole = (int)steps;
    const double fraction = steps - (double)whole;
    TableNote at = k;
    for (int i = 0; i < whole; ++i) at = stepFrom(at, dir, t, inScale);
    double cents = noteCents(at, t);
    if (fraction > 0.0) cents += fraction * (noteCents(stepFrom(at, dir, t, inScale), t) - cents);
    return std::fabs(cents - noteCents(k, t));
}

DepthCents stepDepthCents(TableNote k, float steps, const TuningTable& t, bool inScale) {
    const double held = std::min(std::max((double)steps, 0.0), (double)kMaxDepthSteps);
    DepthCents d;
    d.up = (float)centsAway(k, +1, held, t, inScale);
    d.down = (float)centsAway(k, -1, held, t, inScale);
    return d;
}

}} // namespace hi::dsp
