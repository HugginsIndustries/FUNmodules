#pragma once
#include <cstdint>
#include <vector>
/*
 * ScaleDefs.hpp — the built-in scale tables, one per EDO from 1 to 120.
 * A patch saves its scale's mask, and its scaleIndex, an index into its EDO's table, only picks
 * which preset the Scale menu's header and checkmark name. Tables can change freely, since patches
 * from earlier versions aren't kept working until the VCV Library release ("Old patches" in
 * docs/design.md).
 */
namespace hi { namespace music {
struct Scale {
    const char* name;
    std::vector<uint8_t> mask; // root-relative: entry i is i steps above the root, one entry per step

    Scale(const char* n, const std::vector<uint8_t>& m) : name(n), mask(m) {}
};

// The scales of an EDO from 1 to 120, and how many there are; nullptr and 0 for any other EDO.
const Scale* scalesEDO(int edo);
int numScalesEDO(int edo);
}} // namespace hi::music
