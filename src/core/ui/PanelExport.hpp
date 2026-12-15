#pragma once
#include "../../plugin.hpp"
#include "PanelLayout.hpp"
#include <string>

// PanelExport: a module's panel as SVG, from its layout table. exportPanelSnapshot writes its layout, for drawing its
// panel art over: the panel's plain background in the theme it shows (hi::ui::layout::ThemedPanel), with each knob,
// switch, button, jack and light the module's widget shows drawn where it places it, and its layout table's sections,
// dividers, name, readout and menu boxes, arrows, art and labels, each label and art with its box
// (hi::ui::layout::LayoutDrawing). The module menu's "Export layout SVG (user folder)" item, which only a dev build
// shows, calls it. The harness's panel preview (tests/harness/panel_preview.cpp) draws the same parts with layoutSvg.
namespace PanelExport {
    // Writes the layout of `mw` to overlays/<moduleName>-panel-snapshot.svg in the plugin's folder of Rack's user
    // folder, and logs the path it wrote, or why it couldn't.
    void exportPanelSnapshot(rack::app::ModuleWidget* mw, const std::string& moduleName);

    // The SVG attribute `what`, fill or stroke, in colour `c`, with its opacity when it isn't opaque.
    std::string svgPaint(const char* what, NVGcolor c);
    // Text centred on `x` in Share Tech Mono, the font Rack draws it in, at nanovg's size `px`, in `color`, on its
    // baseline at `y`, as an SVG element in mm.
    std::string svgText(float x, float y, float px, NVGcolor color, const std::string& text);
    // The stretch of knob ring `ring`'s strip from scaled position `from` to `to` along its knob's travel, in `color`, as
    // an SVG element in mm, or nothing when the stretch is empty.
    std::string svgRingArc(const hi::ui::layout::Item& ring, float from, float to, NVGcolor color);
    // What a panel `widthMM` wide draws from its layout table `t` in theme `pick`, as SVG elements in mm: its plain
    // background (panelColor), the sections (frameFill, frameOutline), the dividers (dividerColor), each art from its SVG
    // in the plugin's folder, recoloured as the panel recolours it (recoloredArtSvg), the labels on their baselines
    // (labelColor), and the knob rings' tracks (ringTrackColor). With `layoutBoxes`, each art's, label's and ring's box,
    // as the layout sizes it, is outlined over it.
    std::string layoutSvg(const hi::ui::layout::Table& t, hi::ui::Theme pick, float widthMM, bool layoutBoxes);
}
