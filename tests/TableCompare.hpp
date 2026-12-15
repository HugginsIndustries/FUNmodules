#pragma once
// Whether two tuning tables are the same in every field, for the core tests and the module harness.
#include "../src/core/TuningTable.hpp"

namespace pqtests {

inline bool sameTable(const hi::dsp::TuningTable& a, const hi::dsp::TuningTable& b) {
    return a.periodCents == b.periodCents && a.originCents == b.originCents && a.offsets == b.offsets && a.name == b.name &&
           a.periodOct == b.periodOct && a.equal == b.equal && a.allowed == b.allowed && a.nextUp == b.nextUp && a.nextDn == b.nextDn &&
           a.midUp == b.midUp && a.midDn == b.midDn && a.maxStickUp == b.maxStickUp && a.maxStickDn == b.maxStickDn &&
           a.maxStickiness == b.maxStickiness && a.shiftCents == b.shiftCents && a.shiftVolts == b.shiftVolts &&
           a.onReference == b.onReference;
}

} // namespace pqtests
