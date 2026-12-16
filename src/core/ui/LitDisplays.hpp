#pragma once
/*
 * LitDisplays.hpp — the styles every module's lit displays and light strips share (Lit displays and Knob rings in
 * docs/design.md): a lit color's nanovg color, a display's lit text, a light strip's unlit track and its lit stretches
 * with their glow. "Color ▸", which picks a display's color, is in PanelMenus.hpp. Each lit part draws on Rack's light
 * layer, layer 1, which Rack 2.6.6 draws after dimming the room and before its tint, so it stays bright however far
 * Room brightness is turned down, while what's drawn in draw, such as the silkscreen borders round them, dims with the panel
 * (https://github.com/VCVRack/Rack/blob/v2.6.6/src/app/RackWidget.cpp). The module browser draws layer 1 into its
 * previews too (https://github.com/VCVRack/Rack/blob/v2.6.6/src/app/Browser.cpp). The colors, and which parts of a
 * strip are lit, are Rack-free in src/core/LitColors.hpp and src/core/LightStrip.hpp.
 */
#include "../../plugin.hpp"
#include "../LitColors.hpp"

namespace hi { namespace ui {
    namespace layout {
        // The nanovg color of lit color `color`.
        NVGcolor litColor(hi::ui::LitColor color);

        // Sets `vg` to draw a display's lit text in `color`, at `px` in the labels' font, Share Tech Mono, with
        // `align`, returning false without the font, which is loaded at each call, as Rack's window/Window.hpp asks, or
        // without a window, as in a headless run. What a display shows calls it from its drawLayer on layer 1, over
        // the display's background there (DisplayBackground). The text has no glow, as Rack's own displays have none, and draws with nanovg's usual
        // blend, which on its box shows its color as it is.
        bool setUpLitText(NVGcontext* vg, float px, hi::ui::LitColor color, int align);

        // A light strip along an arc: its centre and its middle line's radius, in px, and its thickness, in px.
        // Angles are nanovg's, in radians clockwise from the right.
        struct StripShape {
            rack::math::Vec centre;
            float radius = 0.f;
            float width = 0.f;
        };
        // One lit stretch of a strip, from angle `from` to `to`, either way round, in `color`.
        struct LitStretch {
            float from = 0.f, to = 0.f;
            NVGcolor color;
        };

        // The strip's unlit track in `color` from angle `from` to `to`, drawn on the light layer under its lit stretches,
        // so it keeps its level as the room dims, as light bleeding from the strip. The lit stretches paint over it with
        // the normal blend (drawLitStrip).
        void drawStripTrack(NVGcontext* vg, const StripShape& strip, float from, float to, NVGcolor color);
        // One ramp of a lit strip's glow: its brightness at the strip's edge, as a share of the strip's color times
        // Rack's Light bloom, which fades to nothing `reachMM` past the edge.
        struct GlowRamp {
            float strength, reachMM;
        };
        // The glow's reach past the strip's edge, its long ramp's, which keeps two strips' glows apart where the strips
        // are at least twice it apart.
        const float kGlowReachMM = 1.7f;
        // A lit strip's glow, two ramps the light blend stacks: a brighter short one that softens the strip's edge,
        // and a faint long one, the wash that spreads past it, as a light's halo spreads past its dot. A light's halo
        // reaches four times its radius, which on a strip about 1.3 px thick would read as the strip's own blurred
        // edge, so the reach is set in mm instead. Neither ramp is as bright as the strip, so the strip stays the
        // brightest thing and its edge stays sharp.
        const GlowRamp kGlowRamps[] = {{0.5f, 0.5f}, {0.4f, kGlowReachMM}};

        // The strip's lit stretches, `count` of them, which meet end to end where two are lit, drawn from drawLayer on
        // layer 1: each painted with the normal blend, so it keeps its own colour over any track (Knob rings in
        // docs/design.md), then its glow by Rack's Light bloom setting with Rack's light blend, NVG_ONE_MINUS_DST_COLOR
        // and NVG_ONE, so it adds to what's under it, as LightWidget::drawHalo draws a light's halo
        // (https://github.com/VCVRack/Rack/blob/v2.6.6/src/app/LightWidget.cpp):
        // - each of the glow's ramps (kGlowRamps) is at full over the strip's outer half and fades past its edge, on
        //   both sides of the strip alike, as a light's halo is the same all round, and round each end of the lit run;
        // - it isn't drawn while Light bloom is 0, nor in a framebuffer, args.fb, such as the module browser's preview,
        //   as a light's halo isn't.
        void drawLitStrip(const rack::widget::Widget::DrawArgs& args, const StripShape& strip, const LitStretch* stretches, int count);
    } // namespace layout
}} // namespace hi::ui
