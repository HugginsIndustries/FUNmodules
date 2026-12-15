#include "PanelExport.hpp"
#include "../../plugin.hpp" // for pluginInstance and Rack core symbols
#include "PanelLayout.hpp"
#include <rack.hpp>
#include <app/ModuleWidget.hpp>
#include <app/ParamWidget.hpp>
#include <app/PortWidget.hpp>
#include <app/LightWidget.hpp>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <typeinfo>
#include <vector>

namespace PanelExport {

using namespace rack;

std::string svgPaint(const char* what, NVGcolor c) {
    std::string out = rack::string::f("%s=\"%s\"", what, hi::ui::layout::svgColor(c).c_str());
    if (c.a < 1.f) out += rack::string::f(" %s-opacity=\"%.3f\"", what, c.a);
    return out;
}

// `text` with XML's special characters escaped
static std::string escaped(const std::string& text) {
    std::string out;
    for (char c : text) out += c == '&' ? std::string("&amp;") : c == '<' ? std::string("&lt;") : c == '>' ? std::string("&gt;") : std::string(1, c);
    return out;
}

std::string svgText(float x, float y, float px, NVGcolor color, const std::string& text) {
    return rack::string::f("<text x=\"%.4f\" y=\"%.4f\" font-family=\"Share Tech Mono, monospace\" font-size=\"%.4f\" %s "
                           "text-anchor=\"middle\">%s</text>\n",
                           x, y, hi::ui::layout::svgFontSizeMM(px), svgPaint("fill", color).c_str(), escaped(text).c_str());
}

std::string svgRingArc(const hi::ui::layout::Item& ring, float from, float to, NVGcolor color) {
    using namespace hi::ui::layout;
    if (from == to) return std::string();
    const rack::math::Vec c = ringCentre(ring);
    const float r = ringRadiusMM(ring), a0 = ringAngle(std::min(from, to)), a1 = ringAngle(std::max(from, to));
    return rack::string::f("<path d=\"M %.4f %.4f A %.4f %.4f 0 %d 1 %.4f %.4f\" fill=\"none\" %s stroke-width=\"%.4f\"/>\n",
                           c.x + r * std::sin(a0), c.y - r * std::cos(a0), r, r, a1 - a0 > (float)M_PI ? 1 : 0,
                           c.x + r * std::sin(a1), c.y - r * std::cos(a1), svgPaint("stroke", color).c_str(), kRingLineMM);
}

std::string layoutSvg(const hi::ui::layout::Table& t, hi::ui::Theme pick, float widthMM, bool layoutBoxes) {
    using namespace hi::ui::layout;
    std::string out = rack::string::f("<rect width=\"%.4f\" height=\"%.4f\" %s/>\n", widthMM, kRackRowMM, svgPaint("fill", panelColor(pick)).c_str());
    // An item's box, as the layout sizes it, outlined with layoutBoxes
    auto layoutBox = [&](const Item& it) {
        if (layoutBoxes)
            out += rack::string::f("<rect x=\"%.4f\" y=\"%.4f\" width=\"%.4f\" height=\"%.4f\" fill=\"none\" stroke=\"#4DD0E1\" stroke-width=\"0.1\"/>\n",
                                   it.left(), it.top(), it.w, it.h);
    };
    // In LayoutDrawing's order: sections, dividers, art, labels, then the rings' tracks, which their knobs draw
    for (const Item& it : t)
        if (it.kind == Kind::Frame)
            out += rack::string::f("<rect x=\"%.4f\" y=\"%.4f\" width=\"%.4f\" height=\"%.4f\" rx=\"1\" %s %s stroke-width=\"%.4f\"/>\n",
                                   it.left(), it.top(), it.w, it.h, svgPaint("fill", frameFill(it)).c_str(),
                                   svgPaint("stroke", frameOutline(it)).c_str(), outlineMM());
    for (const Item& it : t)
        if (it.kind == Kind::Divider)
            out += rack::string::f("<rect x=\"%.4f\" y=\"%.4f\" width=\"%.4f\" height=\"%.4f\" %s/>\n", it.left(), it.top(), it.w, it.h,
                                   svgPaint("fill", dividerColor(t, it)).c_str());
    for (const Item& it : t)
        if (it.kind == Kind::Art) {
            // Its SVG inlined as an image filling its box, in its colours as the panel draws them
            const std::vector<uint8_t> file = rack::system::readFile(rack::asset::plugin(pluginInstance, it.text));
            const std::string svg = recoloredArtSvg(std::string(file.begin(), file.end()), it, pick);
            out += rack::string::f("<image x=\"%.4f\" y=\"%.4f\" width=\"%.4f\" height=\"%.4f\" preserveAspectRatio=\"none\" "
                                   "href=\"data:image/svg+xml;base64,%s\"/>\n",
                                   it.left(), it.top(), it.w, it.h, rack::string::toBase64((const uint8_t*)svg.data(), svg.size()).c_str());
            layoutBox(it);
        }
    for (const Item& it : t)
        if (it.kind == Kind::Label) {
            out += svgText(it.x, it.top() + textAscent(textHeightMM(it.textPx)), it.textPx, labelColor(t, it, pick), it.text);
            layoutBox(it);
        }
    for (const Item& it : t)
        if (it.kind == Kind::Ring) {
            out += svgRingArc(it, 0.f, 1.f, ringTrackColor());
            layoutBox(it);
        }
    return out;
}

void exportPanelSnapshot(rack::app::ModuleWidget* mw, const std::string& moduleName) {
    // The panel's size in millimetres
    using hi::ui::layout::pxToMM;
    const float wMM = pxToMM(mw->box.size.x);
    const float hMM = hi::ui::layout::kRackRowMM;

    // The layout the panel draws, which its LayoutDrawing holds
    hi::ui::layout::LayoutDrawing* drawing = nullptr;
    for (widget::Widget* w : mw->children)
        if (auto* d = dynamic_cast<hi::ui::layout::LayoutDrawing*>(w)) drawing = d;
    if (!drawing) { WARN("Couldn't export the layout SVG: %s's panel has no layout", moduleName.c_str()); return; }

    // overlays/<moduleName>-panel-snapshot.svg in the plugin's folder of Rack's user folder
    std::string dir = ::rack::asset::user(::rack::string::f("%s/overlays", ::pluginInstance->slug.c_str()));
    ::rack::system::createDirectories(dir);
    std::string finalPath = dir + "/" + moduleName + "-panel-snapshot.svg";
    std::ofstream out(finalPath, std::ios::binary);
    if (!out) { WARN("Couldn't export the layout SVG: can't write %s", finalPath.c_str()); return; }


    // The SVG's header and its styles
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
    // The panel's background, its sections, dividers, art, labels and rings' tracks, with their boxes
    out << "  <g class=\"panel-group\" id=\"panelArtwork\">\n" << layoutSvg(*drawing->table, drawing->pick(), wMM, true) << "  </g>\n";
    out << "  <g id=\"components\">\n";

    // Each control, light and jack the widget shows, as a simple shape at its centre, and the layout's name, readout
    // and menu boxes and its arrows, over the panel's background
    for (widget::Widget* w : mw->children) {
        if (!w || !w->isVisible()) continue;
        if (w == drawing) {
            using namespace hi::ui::layout;
            for (const Item& it : *drawing->table) {
                const std::string box = rack::string::f("x=\"%.3f\" y=\"%.3f\" width=\"%.3f\" height=\"%.3f\"", it.left(), it.top(), it.w, it.h);
                if (it.kind == Kind::Arrow) {
                    const bool left = it.id == kArrowLeft;
                    out << rack::string::f("    <polygon points=\"%.3f,%.3f %.3f,%.3f %.3f,%.3f\" fill=\"%s\"/>\n",
                                           left ? it.right() : it.left(), it.top(), left ? it.left() : it.right(), it.y,
                                           left ? it.right() : it.left(), it.bottom(), svgColor(arrowColor(false)).c_str());
                }
                if (it.kind == Kind::NameBox || it.kind == Kind::Readout || it.kind == Kind::MenuBox) {
                    out << "    <rect " << box << " rx=\"0.5\" ry=\"0.5\" fill=\"" << svgColor(displayBoxColor()) << "\"/>\n";
                    // In a new module's lit color, Orange (Lit displays in docs/design.md), its capitals centred in the box
                    out << "    " << svgText(it.x, capsCentredBaseline(it.y, textHeightMM(it.textPx)), it.textPx,
                                                 litColor(hi::ui::LitColor::Orange), it.text);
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
