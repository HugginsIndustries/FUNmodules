#include "PanelArch.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace hi { namespace ui {
    const ArchColors kRainbowArch = {
        {PanelColor::Red, PanelColor::Orange, PanelColor::Yellow, PanelColor::Green, PanelColor::Blue, PanelColor::Indigo, PanelColor::Violet},
        {LitColor::Red, LitColor::Orange, LitColor::Yellow, LitColor::Green, LitColor::Blue, LitColor::Indigo, LitColor::Violet}};

    ArchShape archShape(float setWidth) {
        ArchShape arch;
        const float w = std::min(setWidth, kArchWidest);
        const float outer = std::sqrt(w * 0.5f * (w * 0.5f) + kArchCentreY * kArchCentreY) - kArchOuterInset;
        const float band = (outer - kArchInnerRadius) / (float)kArchBands;
        arch.centreX = setWidth * 0.5f;
        arch.centreY = kArchCentreY;
        arch.stretch = std::max(1.f, setWidth / kArchWidest);
        for (int k = 1; k < kArchBands; ++k) arch.radii[k - 1] = outer - band * (float)k;
        return arch;
    }

    int archBandAt(const ArchShape& arch, float x, float y) {
        const float dx = (x - arch.centreX) / arch.stretch, dy = y - arch.centreY;
        const float d2 = dx * dx + dy * dy;
        int band = 0;
        while (band < kArchBands - 1 && d2 < arch.radii[band] * arch.radii[band]) ++band;
        return band;
    }

    int archBandOfSpan(const ArchShape& arch, float left, float right, float y) {
        const int kPoints = 9, middle = kPoints / 2;
        int count[kArchBands] = {}, nearest[kArchBands];
        std::fill(nearest, nearest + kArchBands, kPoints);
        for (int i = 0; i < kPoints; ++i) {
            const int band = archBandAt(arch, left + (right - left) * (float)i / (float)(kPoints - 1), y);
            ++count[band];
            nearest[band] = std::min(nearest[band], std::abs(i - middle));
        }
        int best = 0;
        for (int band = 1; band < kArchBands; ++band) {
            const bool more = count[band] > count[best];
            const bool tie = count[band] == count[best] && count[band] > 0;
            // Of a tie, the band nearer the centre wins, and of two as near, this one, the inner
            if (more || (tie && nearest[band] <= nearest[best])) best = band;
        }
        return best;
    }
}} // namespace hi::ui
