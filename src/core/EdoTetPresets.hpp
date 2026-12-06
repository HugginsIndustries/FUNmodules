#pragma once
/*
 * EdoTetPresets.hpp — Single source of truth for curated EDO (equal divisions
 * of the octave) and selected TET (alternative period) preset groups used by
 * PolyQuanta's menus, in the order the menus list them. Patches save a TET
 * as its step count and period, never as its place in these lists.
 */
#include <vector>

namespace hi { namespace music { namespace edo {
// Curated EDO presets grouped by usefulness (declarations)
const std::vector<int>& near12();
const std::vector<int>& diatonicFavs();
const std::vector<int>& microFamilies();
const std::vector<int>& jiAccurate();
const std::vector<int>& extras();
const std::vector<int>& justIntonation();
const std::vector<int>& historical();
const std::vector<int>& worldMusic();
const std::vector<int>& experimental();
std::vector<int> allRecommended();
}}} // namespace hi::music::edo

namespace hi { namespace music { namespace tets {
struct Tet { const char* name; int steps; float periodOct; };
const std::vector<Tet>& carlos();
const std::vector<Tet>& tetExperimental();
}}} // namespace hi::music::tets
