#include "PanelExport.hpp"
#include "../../plugin.hpp" // for pluginInstance and Rack core symbols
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

void exportPanelSnapshot(rack::app::ModuleWidget* mw, const std::string& moduleName, const std::string& panelSvgRelPath) {
    // The panel's size in millimetres
    const float pxPerMM = rack::app::RACK_GRID_WIDTH / 5.08f; // Rack constant: 1 HP = 5.08 mm
    const float wMM = mw->box.size.x / pxPerMM;
    const float hMM = rack::app::RACK_GRID_HEIGHT / pxPerMM;

    // The panel's artwork, without its outer <svg> element
    std::string panelPath = ::rack::asset::plugin(::pluginInstance, panelSvgRelPath);
    std::ifstream pf(panelPath, std::ios::binary);
    if (!pf) { WARN("Couldn't export the layout SVG: can't read the panel %s", panelPath.c_str()); return; }
    std::string panelSrc(std::istreambuf_iterator<char>(pf), (std::istreambuf_iterator<char>()));
    auto stripOuterSvg = [](const std::string& src)->std::string {
        size_t open = src.find("<svg"); if (open == std::string::npos) return src;
        size_t gt = src.find('>', open); if (gt == std::string::npos) return src;
        size_t close = src.rfind("</svg"); if (close == std::string::npos || close <= gt) return src.substr(gt+1);
        return src.substr(gt+1, close - (gt+1));
    };
    std::string panelInner = stripOuterSvg(panelSrc);

    // overlays/<moduleName>-panel-snapshot.svg in the plugin's folder of Rack's user folder
    std::string dir = ::rack::asset::user(::rack::string::f("%s/overlays", ::pluginInstance->slug.c_str()));
    ::rack::system::createDirectories(dir);
    std::string finalPath = dir + "/" + moduleName + "-panel-snapshot.svg";
    std::ofstream out(finalPath, std::ios::binary);
    if (!out) { WARN("Couldn't export the layout SVG: can't write %s", finalPath.c_str()); return; }

    auto pxToMM = [pxPerMM](float px){ return px / pxPerMM; };

    // The SVG's header, its styles, and the panel's artwork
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
        "      .panel-group *{vector-effect:non-scaling-stroke}\n"
        "    ]]></style>\n"
        "  </defs>\n";
    out << "  <g class=\"panel-group\" id=\"panelArtwork\">\n" << panelInner << "\n  </g>\n";
    out << "  <g id=\"components\">\n";

    // Each control, light and jack the widget holds, as a simple shape at its centre
    for (widget::Widget* w : mw->children) {
        if (!w) continue;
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
