#include "OutputUnits.hpp"
#include "CentsText.hpp"
#include <cmath>
#include <cstdio>
#include <cstring>

namespace hi { namespace ui {

const char* outputUnitsName(OutputUnits units) {
    switch (units) {
        case OutputUnits::Hertz: return "Hertz (Hz)";
        case OutputUnits::CentsFromC4: return "Cents from C4 (¢)";
        case OutputUnits::CentsFromA4: return "Cents from A4 (¢)";
        case OutputUnits::CentsFromReference: return "Cents from reference (¢)";
    }
    return "";
}

const char* outputUnitsWord(OutputUnits units) {
    switch (units) {
        case OutputUnits::Hertz: return "hertz";
        case OutputUnits::CentsFromC4: return "centsFromC4";
        case OutputUnits::CentsFromA4: return "centsFromA4";
        case OutputUnits::CentsFromReference: return "centsFromReference";
    }
    return "";
}

bool outputUnitsFromWord(const char* word, OutputUnits& units) {
    if (!word) return false;
    for (OutputUnits u : kOutputUnitsPicks) {
        if (std::strcmp(word, outputUnitsWord(u)) != 0) continue;
        units = u;
        return true;
    }
    return false;
}

double hertzOf(double volts) { return kFreqC4 * std::pow(2.0, volts); }

std::string hertzText(double hz) {
    // From whole hundredths of the unit, as centsText shows cents, so the rounded value picks the unit
    const long long hundredthsHz = std::llround(hz * 100.0);
    const bool kilo = hundredthsHz >= 1000000;
    const long long hundredths = kilo ? std::llround(hz / 10.0) : hundredthsHz;
    char text[48];
    std::snprintf(text, sizeof(text), "%lld.%02lld %s", hundredths / 100, hundredths % 100, kilo ? "kHz" : "Hz");
    return text;
}

double centsFrom(double volts, OutputUnits units, const hi::dsp::ReferencePitch& reference) {
    // Cents above the reference's own C4, which its shift moves from Rack's, 0 V
    const double fromC4 = volts * 1200.0 - hi::dsp::referenceShiftCents(reference);
    switch (units) {
        case OutputUnits::CentsFromA4: return fromC4 - 900.0;
        case OutputUnits::CentsFromReference: return fromC4 - 100.0 * reference.note;
        default: return fromC4;
    }
}

std::string readoutText(double volts, OutputUnits units, const hi::dsp::ReferencePitch& reference) {
    return units == OutputUnits::Hertz ? hertzText(hertzOf(volts)) : centsText(centsFrom(volts, units, reference), true);
}

}} // namespace hi::ui
