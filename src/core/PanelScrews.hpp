#pragma once
/*
 * PanelScrews.hpp — where a panel's screws go, by its width (Panel screws in docs/design.md). Each is centred on a half
 * HP and in the top or bottom HP of the panel's height, so it sits over one of the rack rail's holes, which Rack 2.6.6's
 * rail has in the middle of every HP, top and bottom: its res/ComponentLibrary/Rail.svg has holes at x = 7.5 + 15k px,
 * on rows at y = 7.70 and 372.63 px, and its RailWidget tiles it every 300 px, a whole 20 HP
 * (https://github.com/VCVRack/Rack/blob/v2.6.6/res/ComponentLibrary/Rail.svg,
 * https://github.com/VCVRack/Rack/blob/v2.6.6/src/app/RailWidget.cpp). Panels joined side by side place theirs as one
 * panel (Joined panels in docs/design.md). Rack-free, so the core tests check it; ui/PanelLayout places Rack's screws
 * from it, on Rack's own rows, centred 7.5 px from the panel's top and bottom.
 */
#include <vector>

namespace hi { namespace ui {
    // One screw: its centre's distance from the panel's left edge in HP, and its row.
    struct ScrewPlace {
        float xHp;
        bool top;
    };

    // A screw's corner of its panel, by its row and by which side of its own panel's middle it sits on, which a theme
    // and the theme builder pick a screw's color by, or None for a screw of no panel, a dev build's Blank's sample
    enum class ScrewCorner { TopLeft, TopRight, BottomLeft, BottomRight, None };
    const int kScrewCornerCount = 4;

    // The screws of a panel `hp` HP wide, at least 1, the top row's first, each row's from the left: 1 HP, one at the
    // top and one at the bottom, in line; 2 to 8 HP, one at the top left and one at the bottom right; 9 to 13 HP, one in
    // each corner; and 14 HP and wider, four, each 1 HP in from the side edges, where Rack's own module template puts
    // them.
    std::vector<ScrewPlace> screwPlaces(int hp);

    // The screws a panel `ownHp` HP wide shows in a set of joined panels `setHp` HP wide, `offsetHp` HP from the set's
    // left edge: those of screwPlaces(setHp) whose centre falls on the panel's own HPs, from its own left edge, in their
    // order (Joined panels in docs/design.md). A panel alone, a set of its own width, shows screwPlaces(ownHp).
    std::vector<ScrewPlace> joinedScrewPlaces(int setHp, int offsetHp, int ownHp);
}} // namespace hi::ui
