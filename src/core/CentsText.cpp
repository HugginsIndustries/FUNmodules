#include "CentsText.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace hi { namespace ui {

// `cents` in whole hundredths of a cent, rounded half away from 0: the one rounding every cents value shows.
static long long hundredthsOf(double cents) { return std::llround(cents * 100.0); }

std::string centsText(double cents, bool withSign) {
    // From whole hundredths, so the sign follows the rounded value and -0.001 shows as 0.00
    const long long hundredths = hundredthsOf(cents);
    const long long magnitude = std::llabs(hundredths);
    const char* sign = hundredths < 0 ? "-" : (withSign ? "+" : "");
    char text[48];
    std::snprintf(text, sizeof(text), "%s%lld.%02lld¢", sign, magnitude / 100, magnitude % 100);
    return text;
}

bool roundsToZeroCents(double cents) { return hundredthsOf(cents) == 0; }

double floorToHundredth(double cents) {
    return std::floor(cents * 100.0 + 1e-5) / 100.0;
}

}} // namespace hi::ui
