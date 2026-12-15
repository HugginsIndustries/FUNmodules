// panel_preview: PolyQuanta's whole panel as Rack draws a new module's, with nothing patched, as one SVG for each of
// the theme builder's sets but Panel theme (hi::ui::layout::ThemeSet), today's three themes and Bogaudio's three, and
// one sheet of them all, for a look at the panel without Rack (make preview, docs/dev-setup.md).
// - Everything comes from the panel's layout table (polyQuantaLayout), placed and drawn as the module's widget places
//   and draws it, what the panel draws through PanelExport::layoutSvg, as the layout export draws it, in the set's
//   colours: the background (panelColor) with Rack's panel border, the screws, each section
//   in its fill and outline (frameFill, frameOutline), the dividers (dividerColor), each art from its SVG in the
//   plugin's folder, recoloured as the panel recolours it (recoloredArtSvg), the labels (labelColor), the knob rings' tracks
//   (ringTrackColor) and lit arcs, the knobs at their settings, the jacks, the channel lights, the boxes
//   (displayBoxColor) and their lit text, and the strip's arrows (arrowColor), greyed while they have nothing to step to.
// - What the rings, boxes, readouts and arrows show is read from the module's own widgets, built as the widget builds
//   them, after the module has run for 0.1 s, as a new module does in Rack. The plugin is loaded as Rack loads it, from
//   the repo, so the PRESET box and its arrows find the shipped presets in presets/, with Rack's user folder an empty
//   one under build/harness/, so nothing reads Rack's real user folder.
// - Rack's components, which the SDK doesn't ship, are plain shapes of their sizes: a Trimpot a dark knob with a light
//   pointer, a PJ301M jack a light nut round a black hole, or a dark one (darkJacks), with Rack's dark panels setting on
//   for every set but Orange's, as an Auto panel shows them, a screw a black or silver disc, and a light Rack's grey
//   until it's lit.
// - Text is set in Share Tech Mono, the font Rack draws it in, at nanovg's size: its px span the font's ascent to
//   descent, so the SVG's font size, the em, is svgFontSizeMM(px). A label sits on its baseline, the font's ascent
//   below its box's top (textAscent), as nanovg's middle alignment puts it, and a box's text on the baseline that
//   centres its capitals in the box (capsCentredBaseline), as the box draws it.
// Usage: panel_preview <folder>. It writes PolyQuanta-<set>.svg for each set, such as PolyQuanta-Bogaudio-Dark.svg, and
// PolyQuanta-sets.svg, the sheet, into the folder, which must exist, and prints each file's path. The sheet draws at
// half the panels' scale, so it converts to half their pixels.
#include "harness_common.hpp"
#include "core/ui/PanelExport.hpp"
#include <cstdlib>
#include <fstream>
#include <memory>

namespace {
using namespace hi::ui::layout;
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

void circle(std::string& out, float x, float y, float r, const char* fill) {
    out += rack::string::f("<circle cx=\"%.4f\" cy=\"%.4f\" r=\"%.4f\" fill=\"%s\"/>\n", x, y, r, fill);
}

// The panel's width and height in mm
const float kPanelW = (float)pqlayout::kWidthHp * kHpMM, kPanelH = kRackRowMM;

// Module `m`'s panel, laid out by `t`, in the theme builder's picks, as the elements of an SVG of kPanelW by kPanelH mm
std::string panelSvg(PolyQuanta* m, const Table& t) {
    const float W = kPanelW, H = kPanelH, line = pxToMM(1.f);
    // What LayoutDrawing draws, in its order: the background, sections, dividers, art, labels and the rings' tracks
    std::string out = PanelExport::layoutSvg(t, m->panelTheme, W, false);
    // Rack's panel border, a 1 px line of half-clear grey (ThemedPanel), and the screws
    out += rack::string::f("<rect x=\"%.4f\" y=\"%.4f\" width=\"%.4f\" height=\"%.4f\" fill=\"none\" %s stroke-width=\"%.4f\"/>\n",
                           line * 0.5f, line * 0.5f, W - line, H - line, svgPaint("stroke", nvgRGBAf(0.5f, 0.5f, 0.5f, 0.5f)).c_str(), line);
    for (const Item& it : t)
        if (it.kind == Kind::Screw) circle(out, it.x, it.y, it.w * 0.4f, screwLook == ScrewLook::Silver ? "#C8C8C8" : "#1A1A1A");

    // The widgets, in the table's order, then their light layer over them all, which Rack draws after every widget
    std::string lit;
    std::unique_ptr<hi::dsp::TuningModel> browserTuning;
    const std::shared_ptr<hi::ui::PresetView> presets = polyQuantaPresetView(m);
    const bool dark = darkJacks();
    for (const Item& it : t) {
        switch (it.kind) {
            case Kind::Ring: {
                std::unique_ptr<KnobRing> ring(polyQuantaRing(it, m));
                const hi::ui::StripLights lights = ring->shownLights();
                lit += PanelExport::svgRingArc(it, lights.setting.from, lights.setting.to, litColor(ring->litColor()));
                lit += PanelExport::svgRingArc(it, lights.cv.from, lights.cv.to, litColor(ring->cvLitColor()));
                break;
            }
            case Kind::Param: {
                const float a = ringAngle(m->paramQuantities[(size_t)it.id]->getScaledValue());
                out += rack::string::f("<circle cx=\"%.4f\" cy=\"%.4f\" r=\"%.4f\" fill=\"#303030\" stroke=\"#161616\" stroke-width=\"0.3\"/>\n",
                                       it.x, it.y, it.w * 0.5f);
                out += rack::string::f("<line x1=\"%.4f\" y1=\"%.4f\" x2=\"%.4f\" y2=\"%.4f\" stroke=\"#F0F0F0\" stroke-width=\"0.45\" "
                                       "stroke-linecap=\"round\"/>\n",
                                       it.x + 0.8f * std::sin(a), it.y - 0.8f * std::cos(a), it.x + it.w * 0.42f * std::sin(a),
                                       it.y - it.w * 0.42f * std::cos(a));
                break;
            }
            case Kind::Input: case Kind::Output:
                circle(out, it.x, it.y, it.w * 0.5f, dark ? "#2A2A2A" : "#9A9A9A");
                circle(out, it.x, it.y, it.w * 0.44f, dark ? "#4A4A4A" : "#E0E0E0");
                circle(out, it.x, it.y, 2.6f, dark ? "#202020" : "#555555");
                circle(out, it.x, it.y, 2.2f, "#0A0A0A");
                break;
            case Kind::Light: {
                // Rack's GreenRedLight: its grey with a faint black border, lit green, red or both by its brightnesses
                out += rack::string::f("<circle cx=\"%.4f\" cy=\"%.4f\" r=\"%.4f\" fill=\"#333333\" %s stroke-width=\"%.4f\"/>\n",
                                       it.x, it.y, it.w * 0.5f, svgPaint("stroke", nvgRGBA(0, 0, 0, 53)).c_str(), pxToMM(0.5f));
                const NVGcolor colors[] = {nvgRGB(0x90, 0xc7, 0x3e), nvgRGB(0xed, 0x2c, 0x24)};
                for (int i = 0; i < 2; ++i) {
                    NVGcolor c = colors[i];
                    c.a = rack::clamp(m->lights[(size_t)(it.id + i)].getBrightness(), 0.f, 1.f);
                    if (c.a > 0.f)
                        out += rack::string::f("<circle cx=\"%.4f\" cy=\"%.4f\" r=\"%.4f\" %s/>\n", it.x, it.y, it.w * 0.5f, svgPaint("fill", c).c_str());
                }
                break;
            }
            case Kind::Readout: case Kind::NameBox: case Kind::MenuBox: {
                out += rack::string::f("<rect x=\"%.4f\" y=\"%.4f\" width=\"%.4f\" height=\"%.4f\" rx=\"0.5\" %s/>\n",
                                       it.left(), it.top(), it.w, it.h, svgPaint("fill", displayBoxColor()).c_str());
                const float boxBaseline = capsCentredBaseline(it.y, textHeightMM(it.textPx));
                if (it.kind == Kind::Readout) {
                    PolyQuantaWidget::Readout readout(it, m);
                    lit += PanelExport::svgText(it.x, boxBaseline, it.textPx, litColor(readout.litColor()), readout.text());
                } else if (it.kind == Kind::NameBox) {
                    lit += PanelExport::svgText(it.x, boxBaseline, it.textPx, litColor(polyQuantaColors(m).channelColor(it.id)),
                                                m->names.names[(size_t)it.id]);
                } else {
                    std::unique_ptr<MenuBox> box(polyQuantaStripBox(it, m, browserTuning, presets));
                    lit += PanelExport::svgText(it.x, boxBaseline, it.textPx, litColor(box->litColor()),
                                                fitted(drawableText(box->value()), it.textPx, it.w - 2.f * box->padXmm));
                }
                break;
            }
            case Kind::Arrow: {
                std::unique_ptr<ArrowButton> arrow(polyQuantaArrow(it, m, presets));
                const NVGcolor light = arrowColor(!arrow->isEnabled());
                const float point = it.id == kArrowLeft ? it.left() : it.right(), back = it.id == kArrowLeft ? it.right() : it.left();
                out += rack::string::f("<polygon points=\"%.4f,%.4f %.4f,%.4f %.4f,%.4f\" %s/>\n", back, it.top(), point, it.y, back,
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
    initRackContext();
    rack::plugin::Plugin* plugin = new rack::plugin::Plugin;
    plugin->slug = "FUNmodules";
    plugin->version = "harness";
    init(plugin);
    rack::plugin::plugins.push_back(plugin);
    plugin->path = PQ_REPO;
    const std::string user = std::string(PQ_REPO) + "/build/harness/preview-user";
    rack::system::removeRecursively(user);
    rack::asset::userDir = user;
    const Table t = polyQuantaLayout();
    PolyQuanta* m = dynamic_cast<PolyQuanta*>(modelPolyQuanta->createModule());
    rack::engine::Module::ProcessArgs args;
    args.sampleRate = 48000.f;
    args.sampleTime = 1.f / 48000.f;
    args.frame = 0;
    for (int i = 0; i < 4800; ++i, ++args.frame) m->process(args);
    // Each set, its file's name, and Rack's dark panels setting it's shown with, on for all but Orange's, as an Auto
    // panel shows today's themes, and the sheet, three sets a row, each under its name, on a mid grey
    const struct { ThemeSet set; const char* file; bool rackDark; } sets[] = {
        {ThemeSet::Orange, "Today-Orange", false}, {ThemeSet::Dark, "Today-Dark", true}, {ThemeSet::Black, "Today-Black", true},
        {ThemeSet::BogaudioLight, "Bogaudio-Light", true}, {ThemeSet::BogaudioDark, "Bogaudio-Dark", true},
        {ThemeSet::BogaudioLowContrast, "Bogaudio-Dark-low-contrast", true}};
    const float gap = 6.f, caption = 10.f, sheetW = 3.f * kPanelW + 4.f * gap, sheetH = 2.f * (caption + kPanelH) + 3.f * gap;
    std::string sheet = rack::string::f("<rect width=\"%.4f\" height=\"%.4f\" fill=\"#808080\"/>\n", sheetW, sheetH);
    const bool preferDark = rack::settings::preferDarkPanels;
    for (size_t i = 0; i < sizeof(sets) / sizeof(sets[0]); ++i) {
        loadThemeSet(sets[i].set);
        rack::settings::preferDarkPanels = sets[i].rackDark;
        const std::string panel = panelSvg(m, t);
        writeFile(folder + "/PolyQuanta-" + sets[i].file + ".svg", svgFile(kPanelW, kPanelH, 1.f, panel));
        const float x = gap + (float)(i % 3) * (kPanelW + gap), y = gap + (float)(i / 3) * (caption + kPanelH + gap);
        sheet += PanelExport::svgText(x + kPanelW * 0.5f, y + caption * 0.7f, 24.f, nvgRGB(0xFF, 0xFF, 0xFF), themeSetName(sets[i].set));
        sheet += rack::string::f("<svg x=\"%.4f\" y=\"%.4f\" width=\"%.4f\" height=\"%.4f\" viewBox=\"0 0 %.4f %.4f\">\n", x, y + caption,
                                 kPanelW, kPanelH, kPanelW, kPanelH) +
                 panel + "</svg>\n";
    }
    writeFile(folder + "/PolyQuanta-sets.svg", svgFile(sheetW, sheetH, 0.5f, sheet));
    loadThemeSet(ThemeSet::PanelTheme);
    rack::settings::preferDarkPanels = preferDark;
    delete m;
}
