#include "SharedModuleWidget.hpp"

namespace hi { namespace ui {
    bool SharedModuleWidget::moduleBypassed() const {
        return module && module->isBypassed();
    }

    void SharedModuleWidget::draw(const DrawArgs& args) {
        // Rack's ModuleWidget::draw multiplies nanovg's alpha by kRackBypassAlpha for a bypassed module before it draws
        // its panel and children. In Rack's nanovg, nvgAlpha multiplies the state's alpha, `state->tint.a *= alpha`,
        // and fills, strokes and text multiply each paint by it, none of them clamping it (Rack 2.6.6 pins nanovg at
        // https://github.com/VCVRack/nanovg/blob/0bebdb314aff9cfa28fde4744bcb037a2b3fd756/src/nanovg.c). So
        // multiplying it by 1 / kRackBypassAlpha first cancels the fade. Rack's Widget::drawChild saves and restores
        // nanovg's state around each module's draw (https://github.com/VCVRack/Rack/blob/v2.6.6/src/widget/Widget.cpp),
        // so it reaches no other module.
        if (moduleBypassed()) nvgAlpha(args.vg, 1.f / kRackBypassAlpha);
        ModuleWidget::draw(args);
    }

    void SharedModuleWidget::drawLayer(const DrawArgs& args, int layer) {
        if (layer == 1 && moduleBypassed()) return;
        ModuleWidget::drawLayer(args, layer);
    }
}} // namespace hi::ui
