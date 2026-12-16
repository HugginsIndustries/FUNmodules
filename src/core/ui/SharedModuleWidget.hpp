#pragma once
/*
 * SharedModuleWidget.hpp — the widget every FUNmodules module's widget derives from in place of Rack's ModuleWidget,
 * so each module looks switched off while it's bypassed (Bypass in docs/design.md): nothing fades, and its light layer,
 * its lit displays, knob rings and lights, goes dark, leaving each display and ring a dark slot over the black its
 * panel draws under it (drawBorders in PanelLayout.hpp). UI thread only.
 */
#include <rack.hpp>

namespace hi { namespace ui {
    // The opacity Rack 2.6.6's ModuleWidget::draw multiplies a bypassed module's drawing by, with
    // nvgAlpha(args.vg, 0.33), before drawing its children (https://github.com/VCVRack/Rack/blob/v2.6.6/src/app/ModuleWidget.cpp).
    // SharedModuleWidget cancels it, so this has to match Rack's.
    const float kRackBypassAlpha = 0.33f;

    struct SharedModuleWidget : rack::app::ModuleWidget {
        // Whether its module is bypassed; never in the module browser, which has no module
        bool moduleBypassed() const;
        // Rack's ModuleWidget::draw, without its fade while the module is bypassed
        void draw(const DrawArgs& args) override;
        // Rack's ModuleWidget::drawLayer, drawing nothing on the light layer, layer 1, while the module is bypassed
        void drawLayer(const DrawArgs& args, int layer) override;
    };
}} // namespace hi::ui
