#include "OutputUnits.hpp"
#include "CentsText.hpp"
#include <cmath>
#include <cstdio>
#include <cstring>

namespace hi { namespace ui {

const char* outputUnitsName(OutputUnits units) {
    switch (units) {
        case OutputUnits::Hertz: return "Hertz (Hz)";
        case OutputUnits::Cents: return "Cents (¢)";
    }
    return "";
}

const char* outputUnitsWord(OutputUnits units) {
    switch (units) {
        case OutputUnits::Hertz: return "hertz";
        case OutputUnits::Cents: return "cents";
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

std::string readoutText(double volts, OutputUnits units) {
    return units == OutputUnits::Hertz ? hertzText(hertzOf(volts)) : centsText(volts * 1200.0, true);
}

}} // namespace hi::ui
