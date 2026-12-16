#pragma once
#include "../../plugin.hpp"
#include "PanelLayout.hpp"
#include <functional>
#include <string>

// PanelExport: a module's panel as SVG, from its layout table. exportPanelSnapshot writes its layout, for drawing its
// panel art over: the panel's plain background in the look it shows (hi::ui::layout::ThemedPanel), with each knob,
// switch, button, jack and light the module's widget shows drawn where it places it, and its layout table's sections,
// dividers, displays with their names, readouts, menu boxes, arrows and lit dividers, art and labels, each label and art with its box
// (hi::ui::layout::LayoutDrawing). The module menu's "Export layout SVG (user folder)" item, which only a dev build
// shows, calls it. The harness's panel preview (tests/harness/panel_preview.cpp) draws the same parts with layoutSvg.
namespace PanelExport {
    // Writes the layout of `mw` to overlays/<moduleName>-panel-snapshot.svg in the plugin's folder of Rack's user
    // folder, and logs the path it wrote, or why it couldn't.
    void exportPanelSnapshot(rack::app::ModuleWidget* mw, const std::string& moduleName);

    // The SVG attribute `what`, fill or stroke, in colour `c`, with its opacity when it isn't opaque.
    std::string svgPaint(const char* what, NVGcolor c);
    // Text in Share Tech Mono, the font Rack draws it in, at nanovg's size `px`, in `color`, on its baseline at `y`, as
    // an SVG element in mm: centred on `x`, or starting or ending there with `anchor` "start" or "end".
    std::string svgText(float x, float y, float px, NVGcolor color, const std::string& text, const char* anchor = "middle");
    // The stretch of knob ring `ring`'s strip from scaled position `from` to `to` along its knob's travel, in `color`, as
    // an SVG element in mm, or nothing when the stretch is empty.
    std::string svgRingArc(const hi::ui::layout::Item& ring, float from, float to, NVGcolor color);
    // Display `display`'s background, inside its border, as the panel draws it (hi::ui::layout::drawDisplayBackground),
    // filled with display color `color`'s background (displayBackgroundColor), as an SVG element in mm.
    std::string displayBackgroundSvg(const hi::ui::layout::Item& display, hi::ui::LitColor color);
    // Lit divider `divider`, as it draws (hi::ui::layout::LitDivider), in display color `color` at the strip arrows'
    // rest level (arrowColor at kRestArrowLevel), as an SVG element in mm.
    std::string litDividerSvg(const hi::ui::layout::Item& divider, hi::ui::LitColor color);
    // The text of a display's part `part`, a Name, a Readout or a MenuBox, showing `text` in `color`, where the panel
    // draws it, as an SVG element in mm: a name left-aligned and a readout right-aligned at the display's margin
    // (leftAlignedTextMM, rightAlignedTextMM), and a menu box's centred, each with its capitals centred on the part.
    std::string displayTextSvg(const hi::ui::layout::Item& part, const std::string& text, NVGcolor color);
    // The plain background of paint `paint` on a panel `widthMM` wide at `set` in its set, and an arch's bands inside
    // its outermost (hi::ui::layout::drawArch), as SVG elements in mm.
    std::string archSvg(const hi::ui::Paint& paint, hi::ui::layout::SetPlace set, float widthMM);
    // What a panel `widthMM` wide at `set` in its set draws from its layout table `t` in theme `pick`, as SVG elements
    // in mm, as LayoutDrawing and the rings draw it, each part in its paint over its band (hi::ui::layout::bandPlace):
    // its plain background (archSvg), the sections in their fill (frameFill) and the silkscreen outline, the dividers
    // (printPaint), the borders round its displays, rings and lights (hasBorder), each display's over black and each
    // ring's with black in its strip's shape, each art from its SVG in the plugin's folder, recoloured as the panel
    // recolours it (recoloredArtSvg), the labels on their baselines (printPaint), and the knob rings' tracks, each in
    // its display color's background, which `ringColor` gives, a new module's when it's unset
    // (hi::ui::defaultDisplayColor). A look whose silkscreen is an arch draws its passes (hi::ui::layout::PrintPass) as
    // LayoutDrawing does, its banded print as an SVG mask over the arch. With `layoutBoxes`, each art's, label's and
    // ring's box, as the layout sizes it, is outlined over it.
    std::string layoutSvg(const hi::ui::layout::Table& t, const hi::ui::Theme& pick, hi::ui::layout::SetPlace set, float widthMM, bool layoutBoxes,
                          const std::function<hi::ui::LitColor(const hi::ui::layout::Item&)>& ringColor = nullptr);
}
