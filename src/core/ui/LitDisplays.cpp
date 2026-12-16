#include "LitDisplays.hpp"
#include "PanelLayout.hpp"
#include <algorithm>
#include <cmath>

namespace hi { namespace ui {
    namespace layout {
        NVGcolor litColor(hi::ui::LitColor color) {
            const hi::ui::Rgb rgb = hi::ui::litColorRgb(color);
            return nvgRGB(rgb.r, rgb.g, rgb.b);
        }

        bool setUpLitText(NVGcontext* vg, float px, hi::ui::LitColor color, int align) {
            if (!APP->window) return false;
            std::shared_ptr<rack::window::Font> font = APP->window->loadFont(rack::asset::system(kLabelFontFile));
            if (!font) return false;
            nvgFontFaceId(vg, font->handle);
            nvgFontSize(vg, px);
            nvgTextAlign(vg, align);
            nvgFillColor(vg, litColor(color));
            return true;
        }

        void drawStripTrack(NVGcontext* vg, const StripShape& strip, float from, float to, NVGcolor color) {
            nvgBeginPath(vg);
            nvgArc(vg, strip.centre.x, strip.centre.y, strip.radius, std::min(from, to), std::max(from, to), NVG_CW);
            nvgStrokeColor(vg, color);
            nvgStrokeWidth(vg, strip.width);
            nvgLineCap(vg, NVG_BUTT);
            nvgStroke(vg);
        }

        void drawLitStrip(const rack::widget::Widget::DrawArgs& args, const StripShape& strip, const LitStretch* stretches, int count) {
            NVGcontext* vg = args.vg;
            const float cx = strip.centre.x, cy = strip.centre.y, r = strip.radius;
            // The stretches painted over the track with the normal blend, so each keeps its own colour over any track
            nvgGlobalCompositeOperation(vg, NVG_SOURCE_OVER);
            // The lit run's two ends, and each one's light, for its glow's caps
            float first = 0.f, last = 0.f;
            NVGcolor firstColor = nvgRGBA(0, 0, 0, 0), lastColor = firstColor;
            bool lit = false;
            for (int i = 0; i < count; ++i) {
                const LitStretch& s = stretches[i];
                if (s.from == s.to) continue;
                const float a0 = std::min(s.from, s.to), a1 = std::max(s.from, s.to);
                nvgBeginPath(vg);
                nvgArc(vg, cx, cy, r, a0, a1, NVG_CW);
                nvgStrokeColor(vg, s.color);
                nvgStrokeWidth(vg, strip.width);
                nvgLineCap(vg, NVG_BUTT);
                nvgStroke(vg);
                if (!lit || a0 < first) { first = a0; firstColor = s.color; }
                if (!lit || a1 > last) { last = a1; lastColor = s.color; }
                lit = true;
            }
            // The glow, as LightWidget::drawHalo's: none in a framebuffer, such as the module browser's preview, nor while
            // Light bloom is off
            const float halo = rack::settings::haloBrightness;
            if (!lit || args.fb || halo == 0.f) return;
            // The glow with Rack's light blend, lightColor * (1 - dest) + dest, so it adds to what's under it
            nvgGlobalCompositeBlendFunc(vg, NVG_ONE_MINUS_DST_COLOR, NVG_ONE);
            const float half = strip.width * 0.5f;
            const NVGcolor clear = nvgRGBA(0, 0, 0, 0);
            // An annulus's part from radius r0 to r1 between angles a0 and a1, filled with `paint`
            auto band = [&](float r0, float r1, float a0, float a1, NVGpaint paint) {
                nvgBeginPath(vg);
                nvgArc(vg, cx, cy, r1, a0, a1, NVG_CW);
                nvgArc(vg, cx, cy, r0, a1, a0, NVG_CCW);
                nvgClosePath(vg);
                nvgFillPaint(vg, paint);
                nvgFill(vg);
            };
            // A half disc round an end of the lit run at angle `a`, beyond it toward `outward`, glowing as the strip's
            // sides do by the distance from the end, `reach` past the strip's edge
            auto cap = [&](float a, float outward, NVGcolor color, float reach) {
                if (color.r == 0.f && color.g == 0.f && color.b == 0.f) return;
                const float px = cx + r * std::cos(a), py = cy + r * std::sin(a);
                nvgBeginPath(vg);
                nvgArc(vg, px, py, half + reach, outward - 0.5f * (float)M_PI, outward + 0.5f * (float)M_PI, NVG_CW);
                nvgClosePath(vg);
                nvgFillPaint(vg, nvgRadialGradient(vg, px, py, half, half + reach, color, clear));
                nvgFill(vg);
            };
            for (const GlowRamp& ramp : kGlowRamps) {
                const float reach = rack::mm2px(ramp.reachMM), strength = halo * ramp.strength;
                for (int i = 0; i < count; ++i) {
                    const LitStretch& s = stretches[i];
                    if (s.from == s.to || (s.color.r == 0.f && s.color.g == 0.f && s.color.b == 0.f)) continue;
                    const float a0 = std::min(s.from, s.to), a1 = std::max(s.from, s.to);
                    const NVGcolor glow = rack::color::mult(s.color, strength);
                    // Outside the strip's middle line, the ramp at full over the strip's outer half and fading past its
                    // edge, and inside it the same, as a light's halo covers the light and fades past its radius
                    band(r, r + half + reach, a0, a1, nvgRadialGradient(vg, cx, cy, r + half, r + half + reach, glow, clear));
                    band(std::max(0.f, r - half - reach), r, a0, a1, nvgRadialGradient(vg, cx, cy, r - half - reach, r - half, clear, glow));
                }
                // Past the run's end the strip would go on clockwise, a quarter turn on from its angle, and past its start
                // anticlockwise
                cap(last, last + 0.5f * (float)M_PI, rack::color::mult(lastColor, strength), reach);
                cap(first, first - 0.5f * (float)M_PI, rack::color::mult(firstColor, strength), reach);
            }
        }
    } // namespace layout
}} // namespace hi::ui
