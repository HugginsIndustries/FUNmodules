#pragma once
// The quantizer's linear step searches as they were before the tuning tables replaced them: the
// reference that tests/TableDifferentialTests.cpp holds the tables to. Each scans the scale step by step,
// so it costs O(N). Their bodies are unchanged but for the config type.
#include <cstdint>

namespace linear {

// A tuning of `edo` steps per `periodOct` octaves with a root-relative scale mask; no mask, or a length
// other than edo, allows every step.
struct Config {
    int edo = 12;
    float periodOct = 1.f;
    int root = 0;
    const uint8_t* customMaskGeneric = nullptr;
    int customMaskLen = 0;
};

// Snaps a voltage to the nearest allowed step; with boundToLimit, keeps it within +-boundLimit volts.
float snapEDO(float volts, const Config& qc, float boundLimit = 10.f, bool boundToLimit = false);
bool isAllowedStep(int s, const Config& qc);
int nextAllowedStep(int start, int dir, const Config& qc);
int nearestAllowedStep(int sGuess, float fs, const Config& qc);

} // namespace linear
