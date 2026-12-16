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

std::string svgText(float x, float y, float px, NVGcolor color, const std::string& text, const char* anchor) {
    return rack::string::f("<text x=\"%.4f\" y=\"%.4f\" font-family=\"Share Tech Mono, monospace\" font-size=\"%.4f\" %s "
                           "text-anchor=\"%s\">%s</text>\n",
                           x, y, hi::ui::layout::svgFontSizeMM(px), svgPaint("fill", color).c_str(), anchor, escaped(text).c_str());
}

// The arc of ring `ring`'s strip from angle `a0` to `a1`, clockwise from the top, `width` mm thick in `color`, as an
// SVG path in mm
static std::string ringArcPath(const hi::ui::layout::Item& ring, float a0, float a1, float width, NVGcolor color) {
    using namespace hi::ui::layout;
    const rack::math::Vec c = ringCentre(ring);
    const float r = ringRadiusMM(ring);
    return rack::string::f("<path d=\"M %.4f %.4f A %.4f %.4f 0 %d 1 %.4f %.4f\" fill=\"none\" %s stroke-width=\"%.4f\"/>\n",
                           c.x + r * std::sin(a0), c.y - r * std::cos(a0), r, r, a1 - a0 > (float)M_PI ? 1 : 0,
                           c.x + r * std::sin(a1), c.y - r * std::cos(a1), svgPaint("stroke", color).c_str(), width);
}

std::string svgRingArc(const hi::ui::layout::Item& ring, float from, float to, NVGcolor color) {
    using namespace hi::ui::layout;
    if (from == to) return std::string();
    return ringArcPath(ring, ringAngle(std::min(from, to)), ringAngle(std::max(from, to)), kRingLineMM, color);
}

std::string displayBackgroundSvg(const hi::ui::layout::Item& display, hi::ui::LitColor color) {
    using namespace hi::ui::layout;
    const float in = kOutlineMM * 0.5f;
    return rack::string::f("<rect x=\"%.4f\" y=\"%.4f\" width=\"%.4f\" height=\"%.4f\" rx=\"%.4f\" %s/>\n", display.left() + in,
                           display.top() + in, display.w - 2.f * in, display.h - 2.f * in, kFrameRadiusMM - in,
                           svgPaint("fill", displayBackgroundColor(color)).c_str());
}

std::string litDividerSvg(const hi::ui::layout::Item& divider, hi::ui::LitColor color) {
    using namespace hi::ui::layout;
    return rack::string::f("<rect x=\"%.4f\" y=\"%.4f\" width=\"%.4f\" height=\"%.4f\" %s/>\n", divider.left(), divider.top(), divider.w,
                           divider.h, svgPaint("fill", arrowColor(color, kRestArrowLevel)).c_str());
}

std::string displayTextSvg(const hi::ui::layout::Item& part, const std::string& text, NVGcolor color) {
    using namespace hi::ui::layout;
    const float baseline = capsCentredBaseline(part.y, textHeightMM(part.textPx));
    if (part.kind == Kind::Name) return svgText(leftAlignedTextMM(part, text), baseline, part.textPx, color, text, "start");
    if (part.kind == Kind::Readout) return svgText(rightAlignedTextMM(part, text), baseline, part.textPx, color, text, "end");
    return svgText(part.x, baseline, part.textPx, color, text);
}

std::string archSvg(const hi::ui::Paint& paint, hi::ui::layout::SetPlace set, float widthMM) {
    using hi::ui::layout::pxToMM;
    std::string out = rack::string::f("<rect width=\"%.4f\" height=\"%.4f\" %s/>\n", widthMM, hi::ui::layout::kRackRowMM,
                                      svgPaint("fill", hi::ui::layout::colorOf(paint.at(0))).c_str());
    if (!paint.isArch()) return out;
    const hi::ui::ArchShape arch = hi::ui::layout::archOf(set);
    for (int band = 1; band < hi::ui::kArchBands; ++band)
        out += rack::string::f("<ellipse cx=\"%.4f\" cy=\"%.4f\" rx=\"%.4f\" ry=\"%.4f\" %s/>\n", pxToMM(arch.centreX), pxToMM(arch.centreY),
                               pxToMM(arch.radii[band - 1] * arch.stretch), pxToMM(arch.radii[band - 1]),
                               svgPaint("fill", hi::ui::layout::colorOf(paint.at(band))).c_str());
    return out;
}

std::string layoutSvg(const hi::ui::layout::Table& t, hi::ui::Theme pick, hi::ui::layout::SetPlace set, float widthMM, bool layoutBoxes,
                      const std::function<hi::ui::LitColor(const hi::ui::layout::Item&)>& ringColor) {
    using namespace hi::ui::layout;
    const hi::ui::PanelLook look = panelLook(pick);
    std::string out = archSvg(look.panel, set, widthMM);
    // An item's box, as the layout sizes it, outlined with layoutBoxes
    auto layoutBox = [&](const Item& it) {
        if (layoutBoxes)
            out += rack::string::f("<rect x=\"%.4f\" y=\"%.4f\" width=\"%.4f\" height=\"%.4f\" fill=\"none\" stroke=\"#4DD0E1\" stroke-width=\"0.1\"/>\n",
                                   it.left(), it.top(), it.w, it.h);
    };
    const NVGcolor white = nvgRGB(0xFF, 0xFF, 0xFF), black = nvgRGB(0, 0, 0);
    // As LayoutDrawing draws its passes (PrintPass): each part in its paint over its band, or in white in the banded
    // print, which an SVG mask of it then shows the silkscreen's arch through
    const auto pass = [&](PrintPass p) {
        std::string svg;
        const auto color = [&](const hi::ui::Paint& paint, const Item& it) {
            return p == PrintPass::Banded ? white : colorOf(paint.at(bandOf(bandPlace(t, it), set)));
        };
        const auto drawn = [&](const hi::ui::Paint& paint, PrintPass solid) {
            const PrintPass own = paint.isArch() && paint == look.silkscreen ? PrintPass::Banded : solid;
            return p == PrintPass::All || p == own;
        };
        const auto in = [&](PrintPass own) { return p == PrintPass::All || p == own; };
        for (const Item& it : t) {
            if (it.kind != Kind::Frame) continue;
            const hi::ui::Paint fill = frameFill(it, pick);
            const bool filled = !(fill.isArch() && fill == look.panel) && drawn(fill, PrintPass::Under);
            const bool outlined = drawn(look.silkscreen, PrintPass::Under);
            if (!filled && !outlined) continue;
            svg += rack::string::f("<rect x=\"%.4f\" y=\"%.4f\" width=\"%.4f\" height=\"%.4f\" rx=\"%.4f\" %s %s stroke-width=\"%.4f\"/>\n",
                                   it.left(), it.top(), it.w, it.h, kFrameRadiusMM, filled ? svgPaint("fill", color(fill, it)).c_str() : "fill=\"none\"",
                                   outlined ? svgPaint("stroke", color(look.silkscreen, it)).c_str() : "stroke=\"none\"", kOutlineMM);
        }
        for (const Item& it : t) {
            if (it.kind != Kind::Divider) continue;
            const hi::ui::Paint paint = printPaint(t, it, pick);
            if (drawn(paint, PrintPass::Over))
                svg += rack::string::f("<rect x=\"%.4f\" y=\"%.4f\" width=\"%.4f\" height=\"%.4f\" %s/>\n", it.left(), it.top(), it.w, it.h,
                                       svgPaint("fill", color(paint, it)).c_str());
        }
        for (const Item& it : t) {
            if (!hasBorder(it)) continue;
            const NVGcolor print = color(look.silkscreen, it);
            if (it.kind == Kind::Ring) {
                const float over = ringBorderOverhang(it);
                // In one paint, as drawBorders draws a ring's and a light's border, then black in the strip's own shape,
                // which the track covers
                if (in(PrintPass::Over)) {
                    svg += ringArcPath(it, ringAngle(0.f) - over, ringAngle(1.f) + over, kRingLineMM + 2.f * kBorderMM, print);
                    svg += svgRingArc(it, 0.f, 1.f, black);
                }
            } else if (it.kind == Kind::Light) {
                if (in(PrintPass::Over))
                    svg += rack::string::f("<circle cx=\"%.4f\" cy=\"%.4f\" r=\"%.4f\" fill=\"none\" %s stroke-width=\"%.4f\"/>\n", it.x, it.y,
                                           std::min(it.w, it.h) * 0.5f + kBorderMM * 0.5f, svgPaint("stroke", print).c_str(), kBorderMM);
            } else if (in(PrintPass::Under) || in(PrintPass::Banded)) {
                // A display's, centred on its edges, as a frame's outline is, over black filling it to its middle
                svg += rack::string::f("<rect x=\"%.4f\" y=\"%.4f\" width=\"%.4f\" height=\"%.4f\" rx=\"%.4f\" %s %s stroke-width=\"%.4f\"/>\n",
                                       it.left(), it.top(), it.w, it.h, kFrameRadiusMM, in(PrintPass::Under) ? "fill=\"#000000\"" : "fill=\"none\"",
                                       in(PrintPass::Banded) ? svgPaint("stroke", print).c_str() : "stroke=\"none\"", kOutlineMM);
            }
        }
        if (!in(PrintPass::Over)) return svg;
        for (const Item& it : t)
            if (it.kind == Kind::Art) {
                // Its SVG inlined as an image filling its box, in its colours as the panel draws them
                const std::vector<uint8_t> file = rack::system::readFile(rack::asset::plugin(pluginInstance, it.text));
                const std::string art = recoloredArtSvg(std::string(file.begin(), file.end()), it, color(look.silkscreen, it));
                svg += rack::string::f("<image x=\"%.4f\" y=\"%.4f\" width=\"%.4f\" height=\"%.4f\" preserveAspectRatio=\"none\" "
                                       "href=\"data:image/svg+xml;base64,%s\"/>\n",
                                       it.left(), it.top(), it.w, it.h, rack::string::toBase64((const uint8_t*)art.data(), art.size()).c_str());
            }
        for (const Item& it : t)
            if (it.kind == Kind::Label) svg += svgText(it.x, it.top() + textAscent(textHeightMM(it.textPx)), it.textPx, color(printPaint(t, it, pick), it), it.text);
        return svg;
    };
    if (!bandedPrint(look)) {
        out += pass(PrintPass::All);
    } else {
        // The banded print as a mask over the silkscreen's arch, each SVG's mask its own
        static int masks = 0;
        const std::string id = rack::string::f("banded%d", ++masks);
        out += pass(PrintPass::Under);
        out += "<mask id=\"" + id + "\" maskUnits=\"userSpaceOnUse\">\n" + pass(PrintPass::Banded) + "</mask>\n";
        out += "<g mask=\"url(#" + id + ")\">\n" + archSvg(look.silkscreen, set, widthMM) + "</g>\n";
        out += pass(PrintPass::Over);
    }
    for (const Item& it : t)
        if (it.kind == Kind::Art || it.kind == Kind::Label) layoutBox(it);
    for (const Item& it : t)
        if (it.kind == Kind::Ring) {
            const int band = bandOf(bandPlace(t, it), set);
            out += svgRingArc(it, 0.f, 1.f, displayBackgroundColor(ringColor ? ringColor(it) : hi::ui::defaultDisplayColor(band)));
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
    // Each ring's color, its KnobRing's, the widget whose box is the ring's
    const auto ringColor = [mw](const hi::ui::layout::Item& ring) {
        const math::Vec at = mm2px(math::Vec(ring.left(), ring.top()));
        for (widget::Widget* w : mw->children)
            if (auto* r = dynamic_cast<hi::ui::layout::KnobRing*>(w))
                if (r->box.pos.minus(at).norm() < 0.01f) return r->litColor();
        return hi::ui::defaultDisplayColor(0);
    };
    const hi::ui::layout::SetPlace set = hi::ui::layout::setPlaceOf(drawing);
    out << "  <g class=\"panel-group\" id=\"panelArtwork\">\n" << layoutSvg(*drawing->table, drawing->pick(), set, wMM, true, ringColor) << "  </g>\n";
    out << "  <g id=\"components\">\n";

    // Each control, light and jack the widget shows, as a simple shape at its centre, and the layout's displays, with
    // their names, readouts and menu boxes and its arrows, over the panel's background
    for (widget::Widget* w : mw->children) {
        if (!w || !w->isVisible()) continue;
        if (w == drawing) {
            using namespace hi::ui::layout;
            for (const Item& it : *drawing->table) {
                // In a new module's lit color, Match theme's on the plugin's default theme over its display's band (Lit
                // displays in docs/design.md), the display's background, then what it shows
                const hi::ui::LitColor lit = hi::ui::defaultDisplayColor(bandOf(bandPlace(*drawing->table, it), set));
                if (it.kind == Kind::Display) out << "    " << displayBackgroundSvg(it, lit);
                if (it.kind == Kind::Name || it.kind == Kind::Readout || it.kind == Kind::MenuBox)
                    out << "    " << displayTextSvg(it, it.text, litColor(lit));
                if (it.kind == Kind::LitDivider) out << "    " << litDividerSvg(it, lit);
                // An arrow comes after its box, inside it, lit as its box's text is, at rest (Global strip)
                if (it.kind == Kind::Arrow) {
                    const bool left = it.id == kArrowLeft;
                    out << rack::string::f("    <polygon points=\"%.3f,%.3f %.3f,%.3f %.3f,%.3f\" %s/>\n",
                                           left ? it.right() : it.left(), it.top(), left ? it.left() : it.right(), it.y,
                                           left ? it.right() : it.left(), it.bottom(),
                                           svgPaint("fill", arrowColor(lit, kRestArrowLevel)).c_str());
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
