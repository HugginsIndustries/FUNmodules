// Per-channel quantizer latch for PolyQuanta's Pre and Post positions, in cents against the tuning
// table's notes, and the config-change detector the 16 channels share. The trajectory goldens in
// tests/golden/ pin its output, and tests/golden/latch_scenarios.hpp says what each scenario shows.
#include "QuantLatch.hpp"
#include <algorithm>

namespace hi { namespace dsp {

TableNote schmittStep(TableNote latched, float volts, double stickinessCents, const TuningTable& t) {
    const double cents = (double)volts * 1200.0;
    const double periodStart = t.originCents + (double)latched.period * t.periodCents;
    const size_t e = (size_t)latched.entry;
    const double midUp = t.midUp[e], midDn = t.midDn[e];
    const double stickUp = std::min(stickinessCents, t.maxStickUp[e]), stickDn = std::min(stickinessCents, t.maxStickDn[e]);
    // An input on the midpoint (onMidpoint) holds the latched note, as any stickiness above 0 does, so with
    // none a latch on either neighbour keeps it whichever side the float rounds to; a seed or a jump onto
    // the midpoint takes nearestAllowedNote's tie rule
    if (cents > periodStart + (midUp + stickUp) && !onMidpoint(volts, periodStart + midUp))
        return std::max(nextAllowedNote(latched, +1, t), nearestAllowedNote(volts, t));
    if (cents < periodStart + (midDn - stickDn) && !onMidpoint(volts, periodStart + midDn))
        return std::min(nextAllowedNote(latched, -1, t), nearestAllowedNote(volts, t));
    return latched;
}

void QuantLatch::beginCall(const LatchSettings& s) {
    ++calls;
    // Every note's landings depend on the stickiness and the round mode, so a change of either works them out again
    if (s.stickinessCents != call.settings.stickinessCents || s.quantRoundMode != call.settings.quantRoundMode)
        for (int k = 0; k < 16; ++k) ch[k].landingInit = false;
    call.settings = s;
    const TuningTable& t = *s.table;
    const int N = t.size();
    const float period = t.periodOct;
    call.stickinessCents = std::max(0.0, (double)s.stickinessCents);
    call.direction = directionSizes(t.periodCents / (double)N, s.sampleRate);
    call.voltsPerStep = period / static_cast<float>(N);
    call.stepTolSteps = std::max(1e-5f, call.voltsPerStep * 1e-3f) / call.voltsPerStep;   // 0.1% of a step, at least 1e-5 V
    // Two searches, only when the table or the window changes; a period shift moves the bounds without one
    if (s.table != prevTable || s.clipLimit != boundsLimit || s.rangeOffset != boundsOffset) {
        call.bounds = noteBounds(s.rangeOffset, s.clipLimit, t);
        boundsLimit = s.clipLimit;
        boundsOffset = s.rangeOffset;
    }

    if (s.table == prevTable) return;
    for (int k = 0; k < 16; ++k) ch[k].reseed();
    prevTable = s.table;
}

int QuantLatch::trackDirection(int c, double cents, const DirectionSizes& sizes) {
    QuantChannel& k = ch[c];
    const double moved = cents - k.prevCents;
    k.prevCents = cents;
    if (!k.directionInit || std::fabs(moved) > sizes.jumpCents) {     // first call, or a jump
        k.directionInit = true;
        k.directionAnchor = cents; k.direction = 0; k.stillSamples = 0;
        return 0;
    }
    const double d = cents - k.directionAnchor;
    if (d > sizes.moveCents)       { k.direction = +1; k.directionAnchor = cents; k.stillSamples = 0; }
    else if (d < -sizes.moveCents) { k.direction = -1; k.directionAnchor = cents; k.stillSamples = 0; }
    else if (k.direction != 0 && ++k.stillSamples > sizes.holdSamples) { k.direction = 0; k.stillSamples = 0; }
    return k.direction;
}

TableNote QuantLatch::updateLatch(int c, float volts) {
    QuantChannel& k = ch[c];
    const TuningTable& t = *call.settings.table;
    if (!k.latchedInit) {                              // first call since a reset: nearest allowed note
        k.latched = nearestAllowedNote(volts, t);
        k.latchedInit = true;
    }
    k.latched = schmittStep(k.latched, volts, call.stickinessCents, t);
    return k.latched;
}

// Pre position (Quantize -> Mix Strength -> Slew): latch, then the round mode's nudge to the next note.
float QuantLatch::processPre(int c, float volts, int periodShift) {
    const LatchSettings& s = call.settings;
    const TuningTable& t = *s.table;
    const int moving = trackDirection(c, (double)volts * 1200.0, call.direction);
    const TableNote latched = updateLatch(c, volts);
    float out = noteVolts(latched, t);

    // Up and Down play the next allowed note above or below when the input is past the latched note by
    // more than the tolerance; Directional does the same, past it at all, only while the input travels that
    // way. The nudge stays within the range window, moved by the channel's period shift.
    if (s.quantRoundMode != 1) {
        const float diffSteps = (volts - out) / call.voltsPerStep;       // input minus output, in average steps
        int dir = 0;
        if (s.quantRoundMode == 0) {
            if (moving > 0 && diffSteps > 0.f) dir = +1;
            else if (moving < 0 && diffSteps < 0.f) dir = -1;
        } else if (s.quantRoundMode == 2) {
            if (diffSteps > call.stepTolSteps) dir = +1;
        } else if (s.quantRoundMode == 3) {
            if (diffSteps < -call.stepTolSteps) dir = -1;
        }
        if (dir != 0) {
            NoteBounds bounds = call.bounds;
            bounds.top.period += periodShift;
            bounds.bottom.period += periodShift;
            TableNote to = nextAllowedNote(latched, dir, t);
            if (bounds.top < to || to < bounds.bottom) to = boundNote(to, bounds, t);   // past the range window
            if (dir > 0 ? latched < to : to < latched) out = noteVolts(to, t);
        }
    }
    return out;
}

namespace {

// Post's round mode `mode` for an input of `volts` moving `moving` and a latched note at `latchedVolts`: +1 or -1 for
// the neighbour above or below, or 0 for the latched note. Up and Down play the next allowed note above or below when
// the input is past the latched note; Directional does the same only while the input travels that way, and holds
// otherwise. Internal, so the plugin's -fPIC build inlines it into processPost, which runs on every sample.
int postNeighbour(int mode, float volts, float latchedVolts, int moving) {
    if (mode == 1) return 0;
    const float diff = volts * 12.f - latchedVolts * 12.f;         // input minus output, in semitones
    if (mode == 0) {
        if (moving > 0 && diff > 1e-5f) return +1;
        if (moving < 0 && diff < -1e-5f) return -1;
    } else if (mode == 2) {
        if (diff > 1e-5f) return +1;
    } else if (mode == 3) {
        if (diff < -1e-5f) return -1;
    }
    return 0;
}

// The note Post plays for latched note `latched` of table t, by postNeighbour.
TableNote postNote(int mode, TableNote latched, float volts, int moving, const TuningTable& t) {
    const int dir = postNeighbour(mode, volts, noteVolts(latched, t), moving);
    return dir != 0 ? nextAllowedNote(latched, dir, t) : latched;
}

} // namespace

// Post position (Slew -> Quantize): latch, then the round mode's choice of neighbour. The latched note's volts are
// worked out once, for the round mode and to play.
float QuantLatch::processPost(int c, float volts) {
    const TuningTable& t = *call.settings.table;
    const int moving = trackDirection(c, (double)volts * 1200.0, call.direction);
    const TableNote latched = updateLatch(c, volts);
    const float out = noteVolts(latched, t);
    const int dir = postNeighbour(call.settings.quantRoundMode, volts, out, moving);
    return dir != 0 ? noteVolts(nextAllowedNote(latched, dir, t), t) : out;
}

// Post with Every note on: the scale's latch, which plays once caught up, and while behind the every-note latch's note,
// between the note playing and the landing.
float QuantLatch::processPostEveryNote(int c, float volts, float landingVolts, bool behind) {
    const TuningTable& t = *call.settings.table;
    const TuningTable& every = *call.settings.everyNoteTable;
    QuantChannel& k = ch[c];
    const int moving = trackDirection(c, (double)volts * 1200.0, call.direction);
    const TableNote latched = updateLatch(c, volts);
    const int mode = call.settings.quantRoundMode;
    const TableNote scaleNote = postNote(mode, latched, volts, moving, t);
    // A call after one Every note missed starts from the note playing
    if (k.everyNoteCall + 1 != calls) { k.playedInit = false; k.gliding = false; }
    k.everyNoteCall = calls;
    if (!k.playedInit) { k.played = scaleNote; k.playedInit = true; }
    if (!behind) {                                         // caught up: the scale's note, as with Every note off
        k.gliding = false;
        k.played = scaleNote;
        return noteVolts(scaleNote, t);
    }
    if (!k.gliding) {                                      // a glide starts on the note playing
        k.gliding = true;
        k.everyLatched = k.played;
    }
    k.everyLatched = schmittStep(k.everyLatched, volts, call.stickinessCents, every);
    TableNote note = postNote(mode, k.everyLatched, volts, moving, every);
    // The landing, which the glide never passes: Directional's neighbour lapses once the input stops, so only Up's and
    // Down's count
    if (!k.landingInit || latched != k.landingFrom || landingVolts != k.landingVolts) {
        k.landing = postNote(mode, schmittStep(latched, landingVolts, call.stickinessCents, t), landingVolts, 0, t);
        k.landingFrom = latched;
        k.landingVolts = landingVolts;
        k.landingInit = true;
    }
    const TableNote landing = k.landing;
    // Never back from the note playing, and never past the landing
    if (k.played < landing) note = std::min(std::max(note, k.played), landing);
    else if (landing < k.played) note = std::max(std::min(note, k.played), landing);
    else note = landing;
    k.played = note;
    return noteVolts(note, every);
}

}} // namespace hi::dsp
