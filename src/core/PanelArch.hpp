#pragma once
/*
 * PanelArch.hpp — the arch an arch theme paints, such as Rainbow (Rainbow theme in docs/design.md): seven bands of
 * circles centred under the foot of the set a panel is joined into, sized by the set's width, the outermost band
 * filling the rest, and the band behind each part, whose color a part of one color takes. Everything is in Rack's px,
 * 15 to an HP and 380 down a panel, from the set's top left, and nothing is rounded, so the panels of a set draw one
 * arch that meets at every join. Rack-free, so the core tests check it. Drawing it is in ui/PanelLayout.
 */
#include "LitColors.hpp"
#include "PanelTheme.hpp"

namespace hi { namespace ui {
    const int kArchBands = 7;

    // An arch's colors, its outermost band's first: each band's paint, which the panel or its print takes over it, and
    // its display color, which Match theme lights a display or a knob's ring in over it.
    struct ArchColors {
        PanelColor paint[kArchBands];
        LitColor display[kArchBands];
    };
    // Rainbow's: Red outermost to Violet innermost, each band in the panel color and the display color of its name.
    extern const ArchColors kRainbowArch;

    // The arch of a set `w` px wide is the arch of a set min(w, kArchWidest) wide, stretched sideways by w over that,
    // centred kArchCentreY px down, under the panel's foot. Its outer circle is kArchOuterInset inside the set's top
    // corners, and its seven bands split that circle's radius down to kArchInnerRadius evenly.
    const float kArchWidest = 750.f, kArchCentreY = 452.f, kArchOuterInset = 26.f, kArchInnerRadius = 97.f;

    // An arch's shape: its centre, its sideways stretch, and the radius of each band's circle inside the outermost,
    // before the stretch, so orange's is radii[0] and violet's radii[5].
    struct ArchShape {
        float centreX = 0.f, centreY = kArchCentreY;
        float stretch = 1.f;
        float radii[kArchBands - 1];
    };
    // The arch of a set `setWidth` px wide.
    ArchShape archShape(float setWidth);
    // The band behind the point (x, y), 0 for the outermost to kArchBands - 1 for the innermost: inside the most
    // circles, a point on a circle taking the band outside it.
    int archBandAt(const ArchShape& arch, float x, float y);
    // The band behind a part from `left` to `right` along its middle, `y`: the band most of nine evenly spaced points
    // from its left end to its right end take, or of two that tie, the one taking the point nearest the part's centre,
    // and of two as near, the inner. A part with no width takes the band behind its centre.
    int archBandOfSpan(const ArchShape& arch, float left, float right, float y);
}} // namespace hi::ui
