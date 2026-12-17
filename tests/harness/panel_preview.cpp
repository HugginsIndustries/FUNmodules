// panel_preview: PolyQuanta's whole panel as Rack draws a new module's, with nothing patched, as one SVG for each of
// the eighteen themes, each color in Light and in Dark, with its displays on Match theme, one sheet of them all,
// Rainbow's two joined to a 9 HP Blank on its right, and sheets of the plugin's knob, jack and screw in each of their
// colors, for a look at the panel without Rack (make preview, docs/dev-setup.md).
// - Everything comes from the panel's layout table (polyQuantaLayout), placed and drawn as the module's widget places
//   and draws it, what the panel draws through PanelExport::layoutSvg, as the layout export draws it, in the look's
//   paints, each part over the band of an arch behind it (bandPlace, Rainbow theme in docs/design.md): the background
//   (archSvg) with Rack's panel border, the screws, each section in its fill (frameFill) and the silkscreen outline,
//   the dividers and labels (printPaint), the borders round the displays, rings and lights
//   (hasBorder), each art from its SVG in the plugin's folder, recoloured as the panel recolours it (recoloredArtSvg),
//   the knob rings' tracks in their channel's display color's background and their lit arcs, the knobs at their
//   settings, the jacks, the displays in their display color's background (displayBackgroundSvg), with the lit text of
//   their names, readouts and strip boxes (displayTextSvg), the strip's arrows inside their boxes, lit as the boxes'
//   text is, at their rest level, or greyed while they have nothing to step to (arrowColor), and its lit dividers.
// - What the rings, displays, names, readouts, strip boxes, arrows and lit dividers show is read from the module's own
//   widgets, built as the widget builds them, after the module has run for 0.1 s, as a new module does in Rack. The
//   plugin is loaded as Rack loads it, from the repo, so the PRESET box and its arrows find the shipped presets in
//   presets/, with Rack's user folder an empty one under build/harness/, so nothing reads Rack's real user folder.
// - The knobs, jacks and screws are the plugin's SVGs from res/components/, each in the color the panel's look gives it
//   (knobColor, jackColor and screwColor) over its band, and a light is Rack's grey until it's lit, its lit colour
//   painted over its body at its brightness. The widgets whose colour follows their band take it from a ThemedPanel
//   they're drawn on, at the panel's place in its set (OnPanel).
// - The parts sheet shows the plugin's SVG knob, jack and screw in each of their colours, black, white and the seven
//   panel colours (helpers/components/), on a panel of each of those colours, at Rack's 400%, 200% and 100% zoom.
// - The parts sheet is drawn a second time as Rack draws it, which an SVG renderer can differ from: each part parsed by
//   Rack's nanosvg and drawn by its svgDraw and its nanovg, through a back end that draws as nanovg's GL back end does
//   (rack_raster.hpp), each part in the same place.
// - The knobs and the jacks show Rack's shadow under them, as Rack draws it under every SvgKnob and SvgPort
//   (rackShadow).
// - Text is set in Share Tech Mono, the font Rack draws it in, at nanovg's size: its px span the font's ascent to
//   descent, so the SVG's font size, the em, is svgFontSizeMM(px). A label sits on its baseline, the font's ascent
//   below its box's top (textAscent), as nanovg's middle alignment puts it, and a display's text on the baseline that
//   centres its capitals in its part (capsCentredBaseline), as the part draws it.
// Usage: panel_preview <folder>. It writes PolyQuanta-<look>.svg for each look, such as PolyQuanta-Theme-Orange-Dark.svg,
// PolyQuanta-Joined-Rainbow-Light.svg and PolyQuanta-Joined-Rainbow-Dark.svg, PolyQuanta-looks.svg, the sheet of them all, Parts.svg and, as Rack draws it, Parts-rack.png
// into the folder, which must exist, and prints each file's path. The looks' sheet draws at half the panels' scale, so
// it converts to half their pixels, and the parts sheet at its own, the 8 px per mm Parts-rack.png is drawn at.
#include "../../src/core/ThemeLibrary.hpp"
#include "harness_common.hpp"
#include "rack_raster.hpp"
#include "core/ui/PanelExport.hpp"
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <sstream>

namespace {
using namespace hi::ui::layout;
using hi::ui::ScrewCorner;
using PanelExport::svgPaint;

// `text` cut short with "…" so it draws within `widthMM` at `px`, whole UTF-8 characters at a time, or as it is when
// it fits, as a menu box fits its text (fittedText), by the widest Rack draws it at (textWidthMM)
std::string fitted(const std::string& text, float px, float widthMM) {
    if (textWidthMM(text, px) <= widthMM) return text;
    std::string cut = text;
    while (!cut.empty()) {
        while (!cut.empty()) {
            const unsigned char last = (unsigned char)cut.back();
            cut.pop_back();
            if ((last & 0xC0) != 0x80) break;
        }
        if (textWidthMM(cut + "\xE2\x80\xA6", px) <= widthMM) return cut + "\xE2\x80\xA6";
    }
    return "\xE2\x80\xA6";
}

// The text of the file at `path`, or "" if it can't be read
std::string fileText(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    std::stringstream text;
    text << file.rdbuf();
    return text.str();
}
// The length an SVG's attribute `name` gives in `svg`, in mm, from mm or Rack's px at 75 dpi
float svgLengthMM(const std::string& svg, const std::string& name) {
    const size_t at = svg.find(" " + name + "=\"");
    if (at == std::string::npos) return 0.f;
    const std::string value = svg.substr(at + name.size() + 3, svg.find('"', at + name.size() + 3) - (at + name.size() + 3));
    const float number = (float)std::atof(value.c_str());
    return value.find("mm") != std::string::npos ? number : pxToMM(number);
}
// The plugin's own SVG component `name` in its version `variant`, a panel color's word, and its frame, if any, centred at
// (x, y) mm and turned `degrees` clockwise round its centre, as elements of a preview in mm, its gradients' ids made
// its own
std::string ownSvg(const std::string& name, const std::string& variant, float x, float y, float degrees = 0.f, int frame = -1) {
    static int embeds = 0;
    std::string svg = fileText(componentSvgPath(name, variant, frame));
    const size_t open = svg.find("<svg"), body = svg.find('>', open) + 1, close = svg.rfind("</svg>");
    if (open == std::string::npos || close == std::string::npos) {
        std::fprintf(stderr, "panel_preview: can't read %s\n", componentSvgPath(name, variant, frame).c_str());
        std::exit(1);
    }
    const std::string head = svg.substr(open, body - open);
    const float w = svgLengthMM(head, "width"), h = svgLengthMM(head, "height");
    const size_t vb = head.find("viewBox=\"") + 9;
    const std::string viewBox = head.substr(vb, head.find('"', vb) - vb);
    std::string inner = svg.substr(body, close - body);
    const std::string prefix = rack::string::f("c%d", ++embeds);
    for (const char* from : {"id=\"", "url(#"}) {
        for (size_t at = inner.find(from); at != std::string::npos; at = inner.find(from, at + 1)) inner.insert(at + std::strlen(from), prefix);
    }
    return rack::string::f("<g transform=\"rotate(%.4f %.4f %.4f)\"><svg x=\"%.4f\" y=\"%.4f\" width=\"%.4f\" height=\"%.4f\" viewBox=\"%s\">",
                           degrees, x, y, x - w * 0.5f, y - h * 0.5f, w, h, viewBox.c_str()) +
           inner + "</svg></g>\n";
}
void circle(std::string& out, float x, float y, float r, const char* fill) {
    out += rack::string::f("<circle cx=\"%.4f\" cy=\"%.4f\" r=\"%.4f\" fill=\"%s\"/>\n", x, y, r, fill);
}
// Rack's shadow under a knob or a jack `size` mm wide centred at (x, y): a black disc of its size at 15% opacity, 10%
// of its height lower, with no blur (CircularShadow's defaults, which SvgKnob and SvgPort place so,
// https://github.com/VCVRack/Rack/blob/v2.6.6/src/app/CircularShadow.cpp and SvgKnob.cpp beside it)
std::string rackShadow(float x, float y, float size) {
    return rack::string::f("<circle cx=\"%.4f\" cy=\"%.4f\" r=\"%.4f\" fill=\"#000000\" fill-opacity=\"0.15\"/>\n", x, y + size * 0.1f,
                           size * 0.5f);
}

// The plugin's own SVG component `name` in its version `variant` as Rack parses it, through window::Svg::loadFile,
// which reads it with nanosvg at Rack's 75 dpi, so in Rack's px, each file once
NSVGimage* rackParsed(const std::string& name, const std::string& variant) {
    static std::map<std::string, std::unique_ptr<rack::window::Svg>> parsed;
    const std::string path = componentSvgPath(name, variant);
    std::unique_ptr<rack::window::Svg>& svg = parsed[path];
    if (!svg) {
        svg.reset(new rack::window::Svg);
        svg->loadFile(path);
    }
    return svg->handle;
}
// The plugin's own SVG component through Rack's own path, onto `vg` in mm: its shadow first, for a knob or a jack, as
// Rack's CircularShadow draws it with its defaults inside SvgKnob's and SvgPort's framebuffer, a circle of the SVG's
// width at 15% black, 10% of its height lower (https://github.com/VCVRack/Rack/blob/v2.6.6/src/app/CircularShadow.cpp,
// SvgKnob.cpp and SvgPort.cpp beside it); then `under`, a knob's still part, if any; then the SVG centred at (x, y),
// turned `angle` radians clockwise round its centre as a knob's TransformWidget turns it, drawn by svgDraw
void rackDrawPart(NVGcontext* vg, const std::string& name, const std::string& under, const std::string& variant, float x, float y,
                  bool shadow, float angle = 0.f) {
    const float mmPerPx = 25.4f / 75.f;
    NSVGimage* svg = rackParsed(name, variant);
    nvgSave(vg);
    nvgTranslate(vg, x, y);
    nvgScale(vg, mmPerPx, mmPerPx);
    nvgTranslate(vg, -svg->width * 0.5f, -svg->height * 0.5f);
    if (shadow) {
        nvgBeginPath(vg);
        nvgCircle(vg, svg->width * 0.5f, svg->height * 0.5f + svg->height * 0.1f, svg->width * 0.5f);
        nvgFillColor(vg, nvgRGBAf(0.f, 0.f, 0.f, 0.15f));
        nvgFill(vg);
    }
    if (!under.empty()) rack::window::svgDraw(vg, rackParsed(under, variant));
    nvgTranslate(vg, svg->width * 0.5f, svg->height * 0.5f);
    nvgRotate(vg, angle);
    nvgTranslate(vg, -svg->width * 0.5f, -svg->height * 0.5f);
    rack::window::svgDraw(vg, svg);
    nvgRestore(vg);
}

// The plugin's own SVG knob in colour `variant`, centred at (x, y) mm and turned to `angle`, clockwise from the top, its
// shading still under its turning knurl and pointer, with Rack's shadow under it
std::string ownKnobSvg(const std::string& variant, float x, float y, float angle) {
    return rackShadow(x, y, kTrimpotMM) + ownSvg("knob-bg", variant, x, y) + ownSvg("knob", variant, x, y, angle * 180.f / (float)M_PI);
}
// The plugin's own SVG jack in colour `variant`, centred at (x, y) mm, with Rack's shadow under it
std::string ownJackSvg(const std::string& variant, float x, float y) { return rackShadow(x, y, kJackMM) + ownSvg("jack", variant, x, y); }

// A light's body, `w` mm wide, without its lit colour: Rack's GreenRedLight, its grey with a faint black border
std::string lightBodySvg(float x, float y, float w) {
    return rack::string::f("<circle cx=\"%.4f\" cy=\"%.4f\" r=\"%.4f\" fill=\"#333333\" %s stroke-width=\"%.4f\"/>\n", x, y, w * 0.5f,
                           svgPaint("stroke", nvgRGBA(0, 0, 0, 53)).c_str(), pxToMM(0.5f));
}
// A light's lit colour `c`, at the opacity of its brightness, `w` mm wide
std::string litSvg(float x, float y, float w, NVGcolor c) {
    if (c.a <= 0.f) return std::string();
    return rack::string::f("<circle cx=\"%.4f\" cy=\"%.4f\" r=\"%.4f\" %s/>\n", x, y, w * 0.5f, svgPaint("fill", c).c_str());
}

// The panel's width and height in mm
const float kPanelW = (float)pqlayout::kWidthHp * kHpMM, kPanelH = kRackRowMM;

// Widget `w` drawn on panel `host` while this is in scope, so it takes its band from the host's place in its set
// (setPlaceOf), as it does on its module's panel
struct OnPanel {
    rack::widget::Widget* w;
    OnPanel(rack::widget::Widget* w, rack::widget::Widget* host) : w(w) { w->parent = host; }
    ~OnPanel() { w->parent = nullptr; }
};

// The screws of a panel `ownHp` HP wide at `set` in its set, whose module's pick is `pick`, placed and coloured as its
// ThemedPanel places and colours them, each over the band behind its centre
std::string screwsSvg(const hi::ui::Theme& pick, SetPlace set, int ownHp) {
    std::string out;
    const float middle = (float)ownHp * kHpMM * 0.5f;
    for (const Item& it : screwItems(hi::ui::joinedScrewPlaces(set.setHp, set.offsetHp, ownHp))) {
        const bool top = it.y < kPanelH * 0.5f, left = it.x < middle;
        const ScrewCorner corner = top ? (left ? ScrewCorner::TopLeft : ScrewCorner::TopRight)
                                       : (left ? ScrewCorner::BottomLeft : ScrewCorner::BottomRight);
        out += ownSvg("screw", hi::ui::panelColorWord(screwColor(pick, corner, bandOf(pointPlace(it.x, it.y), set))), it.x, it.y);
    }
    return out;
}

// Rack's panel border round a set `w` mm wide, a 1 px line of half-clear grey (ThemedPanel)
std::string borderSvg(float w) {
    const float line = pxToMM(1.f);
    return rack::string::f("<rect x=\"%.4f\" y=\"%.4f\" width=\"%.4f\" height=\"%.4f\" fill=\"none\" %s stroke-width=\"%.4f\"/>\n",
                           line * 0.5f, line * 0.5f, w - line, kPanelH - line, svgPaint("stroke", nvgRGBAf(0.5f, 0.5f, 0.5f, 0.5f)).c_str(), line);
}

// Module `m`'s panel at `set` in its set, laid out by `t`, in its pick's look with the theme builder's picks, with its
// screws but without Rack's border, as the elements of an SVG of kPanelW by kPanelH mm
std::string panelSvg(PolyQuanta* m, const Table& t, SetPlace set) {
    const float W = kPanelW;
    const hi::ui::Theme pick = m->panelTheme;
    ThemedPanel host(pqlayout::kWidthHp, m, hi::ui::PanelJoin::main(hi::ui::kPolyQuantaPanelKind));
    host.offsetHp = set.offsetHp;
    host.setHp = set.setHp;
    // What LayoutDrawing draws, in its order: the background, sections, dividers, borders, art and labels, then the
    // rings' tracks in their channels' colors
    const auto ringColor = [m, &host](const Item& ring) {
        std::unique_ptr<KnobRing> r(polyQuantaRing(ring, m));
        OnPanel on(r.get(), &host);
        return r->litColor();
    };
    std::string out = PanelExport::layoutSvg(t, pick, set, W, false, ringColor) + screwsSvg(pick, set, pqlayout::kWidthHp);
    // The band behind table item `it`
    const auto band = [&](const Item& it) { return bandOf(bandPlace(t, it), set); };

    // The widgets, in the table's order, then their light layer over them all, which Rack draws after every widget
    std::string lit;
    std::unique_ptr<hi::dsp::TuningModel> browserTuning;
    const std::shared_ptr<hi::ui::PresetView> presets = polyQuantaPresetView(m);
    for (const Item& it : t) {
        switch (it.kind) {
            case Kind::Ring: {
                std::unique_ptr<KnobRing> ring(polyQuantaRing(it, m));
                OnPanel on(ring.get(), &host);
                const hi::ui::StripLights lights = ring->shownLights();
                lit += PanelExport::svgRingArc(it, lights.setting.from, lights.setting.to, litColor(ring->litColor()));
                lit += PanelExport::svgRingArc(it, lights.cv.from, lights.cv.to, litColor(ring->cvLitColor()));
                break;
            }
            case Kind::Param:
                out += ownKnobSvg(hi::ui::panelColorWord(knobColor(pick, PolyQuanta::blockChannel(it.id), band(it))), it.x, it.y,
                                  ringAngle(m->paramQuantities[(size_t)it.id]->getScaledValue()));
                break;
            case Kind::Input: case Kind::Output:
                out += ownJackSvg(hi::ui::panelColorWord(jackColor(pick, it.kind == Kind::Output, it.id, band(it))), it.x, it.y);
                break;
            case Kind::Light: {
                // GreenRedLight's colours, lit green, red or both by its brightnesses
                out += lightBodySvg(it.x, it.y, it.w);
                const NVGcolor colors[] = {nvgRGB(0x90, 0xc7, 0x3e), nvgRGB(0xed, 0x2c, 0x24)};
                for (int i = 0; i < 2; ++i) {
                    NVGcolor c = colors[i];
                    c.a = rack::clamp(m->lights[(size_t)(it.id + i)].getBrightness(), 0.f, 1.f);
                    out += litSvg(it.x, it.y, it.w, c);
                }
                break;
            }
            case Kind::Display: {
                // A channel's in its channel's color, the global strip's in the display color, on the light layer
                const hi::ui::DisplayColors& colors = polyQuantaColors(m);
                lit += PanelExport::displayBackgroundSvg(it, it.id >= 0 ? colors.channelColor(it.id, band(it)) : colors.displayColor(band(it)));
                break;
            }
            case Kind::LitDivider: lit += PanelExport::litDividerSvg(it, polyQuantaColors(m).displayColor(band(it))); break;
            case Kind::Readout: case Kind::Name: case Kind::MenuBox: {
                if (it.kind == Kind::Readout) {
                    PolyQuantaWidget::Readout readout(it, bandPlace(t, it), m);
                    OnPanel on(&readout, &host);
                    lit += PanelExport::displayTextSvg(it, readout.text(), litColor(readout.litColor()));
                } else if (it.kind == Kind::Name) {
                    const hi::ui::LitColor color = polyQuantaColors(m).channelColor(it.id, band(it));
                    lit += PanelExport::displayTextSvg(it, m->names.names[(size_t)it.id], litColor(color));
                } else {
                    std::unique_ptr<MenuBox> box(polyQuantaStripBox(it, bandPlace(t, it), m, browserTuning, presets));
                    OnPanel on(box.get(), &host);
                    lit += PanelExport::displayTextSvg(it, fitted(drawableText(box->value()), it.textPx, it.w - 2.f * box->padXmm),
                                                       litColor(box->litColor()));
                }
                break;
            }
            case Kind::Arrow: {
                std::unique_ptr<ArrowButton> arrow(polyQuantaArrow(it, bandPlace(t, it), m, presets));
                OnPanel on(arrow.get(), &host);
                const NVGcolor light = arrowColor(arrow->litColor(), arrow->level());
                const float point = it.id == kArrowLeft ? it.left() : it.right(), back = it.id == kArrowLeft ? it.right() : it.left();
                lit += rack::string::f("<polygon points=\"%.4f,%.4f %.4f,%.4f %.4f,%.4f\" %s/>\n", back, it.top(), point, it.y, back,
                                       it.bottom(), svgPaint("fill", light).c_str());
                break;
            }
            case Kind::Screw: case Kind::Frame: case Kind::Divider: case Kind::Label: case Kind::Art: break;
        }
    }
    return out + lit;
}

// An SVG of `w` by `h` mm holding `body`, drawn at `scale` of its size
std::string svgFile(float w, float h, float scale, const std::string& body) {
    return rack::string::f("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%.4fmm\" height=\"%.4fmm\" viewBox=\"0 0 %.4f %.4f\">\n",
                           w * scale, h * scale, w, h) +
           body + "</svg>\n";
}

// Writes `svg` into `path` and prints the path
void writeFile(const std::string& path, const std::string& svg) {
    std::ofstream file(path, std::ios::binary);
    file << svg;
    file.close();
    if (!file) {
        std::fprintf(stderr, "panel_preview: can't write %s\n", path.c_str());
        std::exit(1);
    }
    std::printf("%s\n", path.c_str());
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "Usage: panel_preview <folder>\n");
        return 2;
    }
    const std::string folder = argv[1];
    // Deleting a widget with children, as a panel the widgets are drawn on (OnPanel), goes through the event state
    initRackContext();
    APP->event = new rack::widget::EventState;
    rack::plugin::Plugin* plugin = new rack::plugin::Plugin;
    plugin->slug = "FUNmodules";
    plugin->version = "harness";
    // Rack's user folder in a test folder of the build's, emptied first, set before the plugin starts, since its start
    // reads the user's themes folder
    const std::string user = std::string(PQ_REPO) + "/build/harness/preview-user";
    rack::system::removeRecursively(user);
    rack::asset::userDir = user;
    // The plugin's folder is the repo, so it reads its themes from res/themes/ as it starts, and its panel's art from res/
    plugin->path = PQ_REPO;
    init(plugin);
    rack::plugin::plugins.push_back(plugin);
    const Table t = polyQuantaLayout();
    PolyQuanta* m = dynamic_cast<PolyQuanta*>(modelPolyQuanta->createModule());
    rack::engine::Module::ProcessArgs args;
    args.sampleRate = 48000.f;
    args.sampleTime = 1.f / 48000.f;
    args.frame = 0;
    for (int i = 0; i < 4800; ++i, ++args.frame) m->process(args);
    // Each theme, the module's own pick of a theme and a mode, with the builder's picks cleared, its file's name and
    // its caption, and the sheet, four looks a row, each theme's Light then its Dark, each under its caption, on a mid
    // grey
    struct Look { hi::ui::Theme theme; std::string file, caption; };
    std::vector<Look> looks;
    for (const hi::ui::ThemeFile& t : hi::ui::shippedThemes())
        for (hi::ui::ThemeMode mode : {hi::ui::ThemeMode::Light, hi::ui::ThemeMode::Dark}) {
            const hi::ui::Theme theme(t.id, mode);
            looks.push_back({theme, "Theme-" + t.name + "-" + hi::ui::themeModeName(mode), t.name + " " + hi::ui::themeModeName(mode)});
        }
    clearBuilderPicks();
    const int perRow = 4, count = (int)looks.size(), rows = (count + perRow - 1) / perRow;
    const float gap = 6.f, caption = 10.f, sheetW = (float)perRow * kPanelW + (float)(perRow + 1) * gap,
                sheetH = (float)rows * (caption + kPanelH) + (float)(rows + 1) * gap;
    std::string sheet = rack::string::f("<rect width=\"%.4f\" height=\"%.4f\" fill=\"#808080\"/>\n", sheetW, sheetH);
    SetPlace alone;
    alone.setHp = pqlayout::kWidthHp;
    for (int i = 0; i < count; ++i) {
        m->panelTheme = looks[(size_t)i].theme;
        const std::string panel = panelSvg(m, t, alone) + borderSvg(kPanelW);
        writeFile(folder + "/PolyQuanta-" + looks[(size_t)i].file + ".svg", svgFile(kPanelW, kPanelH, 1.f, panel));
        const float x = gap + (float)(i % perRow) * (kPanelW + gap), y = gap + (float)(i / perRow) * (caption + kPanelH + gap);
        sheet += PanelExport::svgText(x + kPanelW * 0.5f, y + caption * 0.7f, 24.f, nvgRGB(0xFF, 0xFF, 0xFF), looks[(size_t)i].caption);
        sheet += rack::string::f("<svg x=\"%.4f\" y=\"%.4f\" width=\"%.4f\" height=\"%.4f\" viewBox=\"0 0 %.4f %.4f\">\n", x, y + caption,
                                 kPanelW, kPanelH, kPanelW, kPanelH) +
                 panel + "</svg>\n";
    }
    writeFile(folder + "/PolyQuanta-looks.svg", svgFile(sheetW, sheetH, 0.5f, sheet));

    // Rainbow in Light and Dark joined to a 9 HP Blank on its right, one arch across the 59 HP set (Rainbow theme in
    // docs/design.md): the module's panel at the set's left, and the Blank's, whose look follows the module's (Joined
    // panels), with its screws, beside it
    {
        const int blankHp = 9, setHp = pqlayout::kWidthHp + blankHp;
        const float setW = (float)setHp * kHpMM;
        SetPlace main, blank;
        main.setHp = blank.setHp = setHp;
        blank.offsetHp = pqlayout::kWidthHp;
        for (hi::ui::ThemeMode mode : {hi::ui::ThemeMode::Light, hi::ui::ThemeMode::Dark}) {
            m->panelTheme = hi::ui::Theme("rainbow", mode);
            // Each panel in an SVG of its own, which clips it at its edges, as Rack clips each module at its box
            const float blankW = (float)blankHp * kHpMM;
            const std::string body = rack::string::f("<svg width=\"%.4f\" height=\"%.4f\" viewBox=\"0 0 %.4f %.4f\">\n", kPanelW, kPanelH, kPanelW, kPanelH) +
                                     panelSvg(m, t, main) +
                                     rack::string::f("</svg>\n<svg x=\"%.4f\" width=\"%.4f\" height=\"%.4f\" viewBox=\"0 0 %.4f %.4f\">\n", kPanelW,
                                                     blankW, kPanelH, blankW, kPanelH) +
                                     PanelExport::archSvg(panelLook(m->panelTheme).panel, blank, blankW) + screwsSvg(m->panelTheme, blank, blankHp) +
                                     "</svg>\n" + borderSvg(setW);
            writeFile(folder + "/PolyQuanta-Joined-Rainbow-" + hi::ui::themeModeName(mode) + ".svg", svgFile(setW, kPanelH, 1.f, body));
        }
        m->panelTheme = hi::ui::Theme();
    }

    // The parts sheet: the knob, the jack and the screw in each colour of the plugin's SVGs (helpers/components/), in a
    // row on a band of each colour's panel, at Rack's 400% zoom, and under it at 200% and 100%, 300, 150 and 75 px per
    // inch, which this sheet's 8 px per mm (make preview) shows at 1.48, 0.74 and 0.37 times. Each colour's panel is the
    // panel colour of its name, and white's and black's plain white and black.
    const struct { const char* name; unsigned rgb; const char* caption; } partColors[] = {
        {"black", 0x000000, "Black #000000"}, {"white", 0xFFFFFF, "White #FFFFFF"}, {"red", 0xF1453F, "Red #F1453F"},
        {"orange", 0xEF7F22, "Orange #EF7F22"}, {"yellow", 0xF5C40D, "Yellow #F5C40D"}, {"green", 0x3FBE4D, "Green #3FBE4D"},
        {"blue", 0x33A7F3, "Blue #33A7F3"}, {"indigo", 0x7676F8, "Indigo #7676F8"}, {"violet", 0xBE6DF2, "Violet #BE6DF2"}};
    const int colorCount = (int)(sizeof(partColors) / sizeof(partColors[0]));
    const float partGap = 2.5f, colorGap = 5.f, groupW = kTrimpotMM + kJackMM + kScrewMM + 2.f * partGap, rowH = kJackMM + 2.f * partGap,
                rowW = (float)colorCount * (groupW + colorGap) - colorGap;
    const float zoom100 = 75.f / 25.4f / 8.f, zoom200 = 2.f * zoom100, zoom400 = 4.f * zoom100, pad = 2.f;
    const float bandH = pad + rowH * zoom400 + pad + rowH * zoom200 + pad, partsW = gap + rowW * zoom400 + gap,
                partsH = caption + (float)colorCount * (caption + bandH) + gap;
    const auto panelColor = [](unsigned rgb) { return nvgRGB(rgb >> 16 & 0xFF, rgb >> 8 & 0xFF, rgb & 0xFF); };
    // The rows of the band whose top is at y: the 400% row across it, and under it the 200% row and the 100% one beside
    // it, centred on it, each drawn by `row(x, y, scale)`, its top left at (x, y)
    const auto bandRows = [&](float y, const std::function<void(float, float, float)>& row) {
        row(gap, y + pad, zoom400);
        const float smallY = y + pad + rowH * zoom400 + pad;
        row(gap, smallY, zoom200);
        row(gap + rowW * zoom200 + gap, smallY + rowH * (zoom200 - zoom100) * 0.5f, zoom100);
    };
    // The row at 1 time, rowW by rowH mm
    const auto partsRow = [&]() {
        std::string out;
        float x = 0.f;
        for (const auto& c : partColors) {
            out += ownKnobSvg(c.name, x + kTrimpotMM * 0.5f, rowH * 0.5f, 0.f);
            x += kTrimpotMM + partGap;
            out += ownJackSvg(c.name, x + kJackMM * 0.5f, rowH * 0.5f);
            x += kJackMM + partGap;
            out += ownSvg("screw", c.name, x + kScrewMM * 0.5f, rowH * 0.5f);
            x += kScrewMM + colorGap;
        }
        return out;
    };
    std::string parts = rack::string::f("<rect width=\"%.4f\" height=\"%.4f\" fill=\"#808080\"/>\n", partsW, partsH);
    for (int c = 0; c < colorCount; ++c)
        parts += PanelExport::svgText(gap + ((float)c * (groupW + colorGap) + groupW * 0.5f) * zoom400, caption * 0.7f, 20.f,
                                      nvgRGB(0xFF, 0xFF, 0xFF), partColors[c].name);
    float y = caption;
    for (const auto& panel : partColors) {
        parts += PanelExport::svgText(partsW * 0.5f, y + caption * 0.7f, 24.f, nvgRGB(0xFF, 0xFF, 0xFF),
                                      std::string(panel.caption) + ": at Rack's 400% zoom, then 200% and 100%");
        y += caption;
        parts += rack::string::f("<rect x=\"0\" y=\"%.4f\" width=\"%.4f\" height=\"%.4f\" %s/>\n", y, partsW, bandH,
                                 svgPaint("fill", panelColor(panel.rgb)).c_str());
        bandRows(y, [&](float x, float top, float scale) {
            parts += rack::string::f("<svg x=\"%.4f\" y=\"%.4f\" width=\"%.4f\" height=\"%.4f\" viewBox=\"0 0 %.4f %.4f\">\n", x, top,
                                     rowW * scale, rowH * scale, rowW, rowH) +
                     partsRow() + "</svg>\n";
        });
        y += bandH;
    }
    writeFile(folder + "/Parts.svg", svgFile(partsW, partsH, 1.f, parts));

    // The parts sheet as Rack draws it, through Rack's own nanosvg parse, svgDraw and nanovg, with a back end that
    // draws as nanovg's GL back end does in Rack (rack_raster.hpp), at the sheet's 8 px per mm: the same bands and rows
    // in the same places, without the captions
    {
        RackRaster raster((int)std::lround(partsW * 8.f), (int)std::lround(partsH * 8.f), nvgRGB(0x80, 0x80, 0x80));
        NVGcontext* vg = raster.vg;
        nvgScale(vg, 8.f, 8.f);
        float top = caption;
        for (const auto& panel : partColors) {
            top += caption;
            nvgBeginPath(vg);
            nvgRect(vg, 0.f, top, partsW, bandH);
            nvgFillColor(vg, panelColor(panel.rgb));
            nvgFill(vg);
            bandRows(top, [&](float x, float rowTop, float scale) {
                nvgSave(vg);
                nvgTranslate(vg, x, rowTop);
                nvgScale(vg, scale, scale);
                float at = 0.f;
                for (const auto& c : partColors) {
                    rackDrawPart(vg, "knob", "knob-bg", c.name, at + kTrimpotMM * 0.5f, rowH * 0.5f, true);
                    at += kTrimpotMM + partGap;
                    rackDrawPart(vg, "jack", "", c.name, at + kJackMM * 0.5f, rowH * 0.5f, true);
                    at += kJackMM + partGap;
                    rackDrawPart(vg, "screw", "", c.name, at + kScrewMM * 0.5f, rowH * 0.5f, false);
                    at += kScrewMM + colorGap;
                }
                nvgRestore(vg);
            });
            top += bandH;
        }
        const std::string path = folder + "/Parts-rack.png";
        if (!raster.writePng(path)) {
            std::fprintf(stderr, "panel_preview: can't write %s\n", path.c_str());
            std::exit(1);
        }
        std::printf("%s\n", path.c_str());
    }

    delete m;
}
