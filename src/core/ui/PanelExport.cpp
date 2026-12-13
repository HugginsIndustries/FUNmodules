#include "PanelExport.hpp"
#include "../../plugin.hpp" // for pluginInstance and Rack core symbols
#include "PanelLayout.hpp"
#include <rack.hpp>
#include <app/ModuleWidget.hpp>
#include <app/ParamWidget.hpp>
#include <app/PortWidget.hpp>
#include <app/LightWidget.hpp>
#include <cmath>
#include <fstream>
#include <typeinfo>

namespace PanelExport {

using namespace rack;

namespace {
    // An SVG colour, such as "#303032", from a nanovg one
    std::string svgColor(NVGcolor c) {
        return rack::string::f("#%02X%02X%02X", (int)(c.r * 255.f + 0.5f), (int)(c.g * 255.f + 0.5f), (int)(c.b * 255.f + 0.5f));
    }
}

void exportPanelSnapshot(rack::app::ModuleWidget* mw, const std::string& moduleName) {
    // The panel's size in millimetres
    using hi::ui::layout::pxToMM;
    const float wMM = pxToMM(mw->box.size.x);
    const float hMM = hi::ui::layout::kRackRowMM;

    // The panel's plain background, in the theme it shows
    auto* panel = dynamic_cast<hi::ui::layout::ThemedPanel*>(mw->getPanel());
    if (!panel) { WARN("Couldn't export the layout SVG: %s's panel isn't a themed panel", moduleName.c_str()); return; }
    const std::string background = svgColor(hi::ui::layout::themeColor(hi::ui::layout::shownTheme(panel->pick())));

    // overlays/<moduleName>-panel-snapshot.svg in the plugin's folder of Rack's user folder
    std::string dir = ::rack::asset::user(::rack::string::f("%s/overlays", ::pluginInstance->slug.c_str()));
    ::rack::system::createDirectories(dir);
    std::string finalPath = dir + "/" + moduleName + "-panel-snapshot.svg";
    std::ofstream out(finalPath, std::ios::binary);
    if (!out) { WARN("Couldn't export the layout SVG: can't write %s", finalPath.c_str()); return; }


    // The SVG's header, its styles, and the panel's background
    out << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    out << rack::string::f("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%.3fmm\" height=\"%.3fmm\" viewBox=\"0 0 %.3f %.3f\" font-family=\"ShareTechMono,monospace\" font-size=\"3.2\" stroke-linejoin=\"round\" stroke-linecap=\"round\">\n", wMM, hMM, wMM, hMM);
    out <<
        "  <defs>\n"
        "    <style><![CDATA[\n"
        "      .knob-body{fill:#222;stroke:#888;stroke-width:0.3}\n"
        "      .knob-pointer{stroke:#ffb300;stroke-width:0.45}\n"
        "      .jack{fill:#111;stroke:#5c6bc0;stroke-width:0.35}\n"
        "      .btn{fill:#303030;stroke:#aaa;stroke-width:0.35}\n"
        "      .sw{fill:#252525;stroke:#ba68c8;stroke-width:0.35}\n"
        "      .led{fill:#000}\n"
        "      .text-box{fill:#000}\n"
        "      .label-box{fill:none;stroke:#4dd0e1;stroke-width:0.1}\n"
        "      .label{text-anchor:middle;dominant-baseline:middle;font-family:ShareTechMono,monospace}\n"
        "      .panel-group *{vector-effect:non-scaling-stroke}\n"
        "    ]]></style>\n"
        "  </defs>\n";
    out << "  <g class=\"panel-group\" id=\"panelArtwork\">\n"
        << rack::string::f("    <rect x=\"0\" y=\"0\" width=\"%.3f\" height=\"%.3f\" fill=\"%s\"/>\n", wMM, hMM, background.c_str())
        << "  </g>\n";
    out << "  <g id=\"components\">\n";

    // Each control, light and jack the widget shows, as a simple shape at its centre, and a layout's sections, its
    // dividers, its knob rings' strips, each ring with its extent, its name, readout and menu boxes, its arrows, and its
    // labels, each label with the box the layout sizes for it, over the panel's background
    for (widget::Widget* w : mw->children) {
        if (!w || !w->isVisible()) continue;
        if (auto* drawing = dynamic_cast<hi::ui::layout::LayoutDrawing*>(w)) {
            using namespace hi::ui::layout;
            const std::string grey = svgColor(sectionGrey()), light = svgColor(lightText());
            for (const Item& it : *drawing->table) {
                const std::string box = rack::string::f("x=\"%.3f\" y=\"%.3f\" width=\"%.3f\" height=\"%.3f\"", it.left(), it.top(), it.w, it.h);
                if (it.kind == Kind::Frame)
                    out << "    <rect " << box << " rx=\"1\" ry=\"1\" fill=\"" << (it.black ? std::string("#000000") : grey)
                        << rack::string::f("\" stroke=\"#000000\" stroke-opacity=\"%.3f\" stroke-width=\"%.2f\"/>\n", kOutlineAlpha, kOutlineMM);
                if (it.kind == Kind::Divider)
                    out << "    <rect " << box << " fill=\"" << light << rack::string::f("\" fill-opacity=\"%.2f\"/>\n", kDividerAlpha);
                if (it.kind == Kind::Ring) {
                    out << "    <rect class=\"label-box\" " << box << "/>\n";
                    const rack::math::Vec c = ringCentre(it);
                    const float r = ringRadiusMM(it);
                    // Its strip's black along the knob's whole travel, three quarters of a turn clockwise through the top
                    const float a0 = ringAngle(0.f), a1 = ringAngle(1.f);
                    out << rack::string::f("    <path d=\"M %.3f %.3f A %.3f %.3f 0 1 1 %.3f %.3f\" fill=\"none\" stroke=\"#000000\" stroke-width=\"%.2f\"/>\n",
                                           c.x + r * std::sin(a0), c.y - r * std::cos(a0), r, r, c.x + r * std::sin(a1), c.y - r * std::cos(a1), kRingLineMM);
                }
                if (it.kind == Kind::Arrow) {
                    const bool left = it.id == kArrowLeft;
                    out << rack::string::f("    <polygon points=\"%.3f,%.3f %.3f,%.3f %.3f,%.3f\" fill=\"%s\"/>\n",
                                           left ? it.right() : it.left(), it.top(), left ? it.left() : it.right(), it.y,
                                           left ? it.right() : it.left(), it.bottom(), light.c_str());
                }
                if (it.kind == Kind::NameBox || it.kind == Kind::Readout || it.kind == Kind::MenuBox) {
                    out << "    <rect class=\"text-box\" " << box << " rx=\"0.5\" ry=\"0.5\"/>\n";
                    // In a new module's lit color, Orange (Lit displays in docs/design.md)
                    out << rack::string::f("    <text class=\"label\" x=\"%.3f\" y=\"%.3f\" font-size=\"%.3f\" fill=\"%s\">%s</text>\n", it.x, it.y, svgFontSizeMM(it.textPx),
                                           svgColor(litColor(hi::ui::LitColor::Orange)).c_str(), it.text.c_str());
                }
                if (it.kind == Kind::Label) {
                    out << "    <rect class=\"label-box\" " << box << "/>\n";
                    out << rack::string::f("    <text class=\"label\" x=\"%.3f\" y=\"%.3f\" font-size=\"%.3f\" fill=\"%s\">%s</text>\n", it.x, it.y, svgFontSizeMM(it.textPx),
                                           svgColor(labelColor(it, drawing->pick())).c_str(), it.text.c_str());
                }
            }
            continue;
        }
    math::Vec center = w->box.getCenter();
        float cxMM = pxToMM(center.x);
        float cyMM = pxToMM(center.y);
        std::string cls = typeid(*w).name();

    if (dynamic_cast<app::LightWidget*>(w)) {
            float r = 1.2f; // a light's approximate radius
            out << rack::string::f("    <circle class=\"led\" cx=\"%.3f\" cy=\"%.3f\" r=\"%.3f\"/>\n", cxMM, cyMM, r);
            continue;
        }

    if (auto* pw = dynamic_cast<app::ParamWidget*>(w)) {
            float r = pxToMM(std::max(w->box.size.x, w->box.size.y) * 0.5f);
            bool isKnob = (cls.find("Knob") != std::string::npos) || (cls.find("Trimpot") != std::string::npos);
            bool isSwitch = (cls.find("CKSS") != std::string::npos) || (cls.find("Switch") != std::string::npos);
            bool isButton = (cls.find("Button") != std::string::npos);
            rack::engine::ParamQuantity* pq = pw->getParamQuantity();
            if (isKnob) {
                float bodyR = r * 0.95f;
                out << rack::string::f("    <circle class=\"knob-body\" cx=\"%.3f\" cy=\"%.3f\" r=\"%.3f\"/>\n", cxMM, cyMM, bodyR);
                if (pq) {
                    float v = pq->getValue();
                    float norm = 0.f;
                    float minV = pq->getMinValue();
                    float maxV = pq->getMaxValue();
                    if (maxV > minV) norm = (v - minV) / (maxV - minV);
                    float angleDeg = -150.f + 300.f * math::clamp(norm, 0.f, 1.f);
                    float ang = angleDeg * (float)M_PI / 180.f;
                    float pr = bodyR * 0.78f;
                    float px2 = cxMM + pr * std::sin(ang);
                    float py2 = cyMM - pr * std::cos(ang);
                    out << rack::string::f("    <line class=\"knob-pointer\" x1=\"%.3f\" y1=\"%.3f\" x2=\"%.3f\" y2=\"%.3f\"/>\n", cxMM, cyMM, px2, py2);
                }
                continue;
            }
            if (isSwitch) {
                float wMMb = pxToMM(w->box.size.x);
                float hMMb = pxToMM(w->box.size.y);
                out << rack::string::f("    <rect class=\"sw\" x=\"%.3f\" y=\"%.3f\" width=\"%.3f\" height=\"%.3f\" rx=\"0.8\" ry=\"0.8\"/>\n", cxMM - wMMb*0.5f, cyMM - hMMb*0.5f, wMMb, hMMb);
                continue;
            }
            if (isButton) {
                out << rack::string::f("    <circle class=\"btn\" cx=\"%.3f\" cy=\"%.3f\" r=\"%.3f\"/>\n", cxMM, cyMM, r*0.85f);
                continue;
            }
            // Any other param
            out << rack::string::f("    <circle class=\"knob-body\" cx=\"%.3f\" cy=\"%.3f\" r=\"%.3f\"/>\n", cxMM, cyMM, r*0.6f);
            continue;
        }

    if (dynamic_cast<app::PortWidget*>(w)) {
            float rr = pxToMM(std::max(w->box.size.x, w->box.size.y) * 0.5f) * 0.85f;
            out << rack::string::f("    <circle class=\"jack\" cx=\"%.3f\" cy=\"%.3f\" r=\"%.3f\"/>\n", cxMM, cyMM, rr);
            continue;
        }
    }
    out << "  </g>\n";
    out << "</svg>\n";
    if (!out) { WARN("Couldn't export the layout SVG: writing %s failed", finalPath.c_str()); return; }
    INFO("Exported the layout SVG to %s", finalPath.c_str());
}

} // namespace PanelExport
