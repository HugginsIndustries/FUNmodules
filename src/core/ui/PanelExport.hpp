#pragma once
#include "../../plugin.hpp"
#include <string>

// PanelExport: writes a module's panel layout as an SVG, for drawing its panel art over: the panel's background, with
// each knob, switch, button, jack and light the module's widget shows drawn where it places it, and its layout table's
// sections, dividers, name, readout and menu boxes, arrows and labels, each label with its box
// (hi::ui::layout::LayoutDrawing). The module menu's "Export layout SVG (user folder)" item, which only a dev build
// shows, calls it.
namespace PanelExport {
    // Writes the layout of `mw`, over the panel SVG at panelSvgRelPath in the plugin's folder, to
    // overlays/<moduleName>-panel-snapshot.svg in the plugin's folder of Rack's user folder, and logs the path it
    // wrote, or why it couldn't.
    void exportPanelSnapshot(rack::app::ModuleWidget* mw, const std::string& moduleName, const std::string& panelSvgRelPath);
}
