#include "PanelLayout.hpp"
#include "../PanelScrews.hpp"
#include "../PanelSets.hpp"
#include <algorithm>
#include <cmath>
namespace hi { namespace ui { namespace layout {
    namespace {
        // Share Tech Mono's metrics in its own units, as nanovg reads them: its em, which an SVG's font size spans, its
        // hhea ascent and descent, which nanovg's font size spans, its capitals' height, its OS/2 sCapHeight, which H,
        // P and O reach, and its glyphs' advances, every one of its ASCII glyphs and the cent sign the same, and its
        // widest, which stands in for any other glyph. Read with fontTools from the file Rack 2.6.6 ships, Version
        // 1.003, https://github.com/VCVRack/Rack/tree/v2.6.6/res/fonts. They're constants, so textWidthMM gives a
        // label's width without a window, as the module harness checks it.
        const int kUnitsPerEm = 1000, kAscent = 885, kDescent = -242, kCapHeight = 700;
        const int kAdvance = 540, kWidestAdvance = 1080;

        // The advance of each glyph of UTF-8 `text`, in font units, through `each`.
        template <typename F> void forEachAdvance(const std::string& text, F each) {
            for (size_t i = 0; i < text.size(); ++i) {
                const unsigned char c = (unsigned char)text[i];
                if (c >= 32 && c <= 126) each(kAdvance);
                else if (c == 0xC2 && i + 1 < text.size() && (unsigned char)text[i + 1] == 0xA2) { each(kAdvance); ++i; }
                else if (c >= 0xC0) each(kWidestAdvance);    // a character's first byte; its other bytes add nothing
            }
        }
    }

    float textHeightMM(float px) { return pxToMM(px); }

    // The capitals sit on the baseline, kAscent under the line's top, and reach kCapHeight above it
    float capitalsMiddleMM(float px) {
        return pxToMM(px) * ((float)kAscent - (float)kCapHeight * 0.5f) / (float)(kAscent - kDescent);
    }

    float svgFontSizeMM(float px) { return pxToMM(px) * (float)kUnitsPerEm / (float)(kAscent - kDescent); }

    float textWidthMM(const std::string& text, float px) {
        const float line = (float)(kAscent - kDescent);
        long units = 0;
        forEachAdvance(text, [&units](int advance) { units += advance; });
        float widest = (float)units * px / line;
        // fontstash draws at its size in tenths of a pixel, keeps each advance in tenths, and moves on by it rounded to
        // a whole pixel (fontstash.h's fons__getGlyph and fons__getQuad), at the font size times the zoom times the
        // pixel ratio, which nanovg quantizes to hundredths (nvg__getFontScale), times the pixel ratio again
        const float ratios[] = {1.f, 1.25f, 1.5f, 2.f};
        for (float ratio : ratios) {
            for (int hundredths = 75; hundredths <= 200; ++hundredths) {
                const float scale = (float)hundredths / 100.f * ratio;
                const float size = (float)(short)(px * scale * 10.f) / 10.f;
                float drawn = 0.f;
                forEachAdvance(text, [&drawn, size, line](int advance) {
                    const short tenths = (short)((float)advance * size / line * 10.f);
                    drawn += (float)(int)((float)tenths / 10.f + 0.5f);
                });
                widest = std::max(widest, drawn / scale);
            }
        }
        return pxToMM(widest);
    }

    std::string drawableText(std::string text) {
        const struct { const char* from; const char* to; } swaps[] = {{"♭", "b"}, {"♯", "#"}, {"ā", "a"}};
        for (const auto& swap : swaps) {
            const std::string from = swap.from;
            for (size_t at; (at = text.find(from)) != std::string::npos;) text.replace(at, from.size(), swap.to);
        }
        return text;
    }

    std::string fittedText(NVGcontext* vg, const std::string& text, float widthPx) {
        if (nvgTextBounds(vg, 0.f, 0.f, text.c_str(), nullptr, nullptr) <= widthPx) return text;
        std::string kept = text;
        while (!kept.empty()) {
            // Drop the last whole character, its continuation bytes with it
            size_t end = kept.size() - 1;
            while (end > 0 && ((unsigned char)kept[end] & 0xC0) == 0x80) --end;
            kept.erase(end);
            const std::string cut = kept + "…";
            if (nvgTextBounds(vg, 0.f, 0.f, cut.c_str(), nullptr, nullptr) <= widthPx) return cut;
        }
        return "…";
    }

    NVGcolor sectionGrey() { return nvgRGB(0x30, 0x30, 0x32); }
    NVGcolor lightText() { return nvgRGB(0xF2, 0xF2, 0xF2); }
    hi::ui::Theme shownTheme(hi::ui::Theme pick) {
        return hi::ui::shownTheme(pick, hi::ui::defaultTheme(), rack::settings::preferDarkPanels);
    }
    NVGcolor themeColor(hi::ui::Theme shown) {
        return shown == hi::ui::Theme::Dark ? sectionGrey() : nvgRGB(0xEF, 0x7F, 0x22);
    }
    NVGcolor labelColor(const Item& label, hi::ui::Theme pick) {
        return label.frame < 0 && shownTheme(pick) == hi::ui::Theme::Orange ? nvgRGB(0, 0, 0) : lightText();
    }

    std::vector<Item> screwItems(const std::vector<hi::ui::ScrewPlace>& places) {
        std::vector<Item> screws;
        for (const hi::ui::ScrewPlace& place : places) {
            Item it;
            it.kind = Kind::Screw;
            it.id = (int)screws.size();
            it.w = it.h = kScrewMM;
            it.x = place.xHp * kHpMM;
            it.y = place.top ? kScrewMM * 0.5f : kRackRowMM - kScrewMM * 0.5f;
            screws.push_back(it);
        }
        return screws;
    }

    rack::widget::Widget* createScrew(const Item& screw) {
        return rack::createWidgetCentered<rack::componentlibrary::ScrewBlack>(rack::mm2px(rack::math::Vec(screw.x, screw.y)));
    }

    namespace {
        // How many times any ThemedPanel has seen its module's links to its neighbours, or its width, change, which
        // every ThemedPanel walks its row again after. UI thread only.
        unsigned rowChanges = 0;

        int widthHp(const rack::widget::Widget* w) {
            return std::max(1, (int)std::round(w->box.size.x / rack::app::RACK_GRID_WIDTH));
        }

        // The widget of the module Rack links to `mw`'s on its right or its left, if it touches it there and its panel
        // is a ThemedPanel, as every FUNmodules module's is, or null. A link can be stale: Rack's Module::fromJson reads
        // the links back from the JSON it's given, and an undo of a module's change gives it the JSON it had then,
        // without Rack's updateExpanders, so a module moved since keeps its old links until the next layout event. So it
        // touches as updateExpanders decides it, by the two modules' grid boxes, and the walk along a row moves its x
        // the same way at each step and never comes back
        // (https://github.com/VCVRack/Rack/blob/v2.6.6/src/app/RackWidget.cpp).
        rack::app::ModuleWidget* touchingNeighbour(rack::app::RackWidget* rack, rack::app::ModuleWidget* mw, bool right) {
            const int64_t id = (right ? mw->module->rightExpander : mw->module->leftExpander).moduleId;
            rack::app::ModuleWidget* neighbour = id < 0 ? nullptr : rack->getModule(id);
            if (!neighbour || !dynamic_cast<ThemedPanel*>(neighbour->getPanel())) return nullptr;
            const rack::math::Rect own = mw->getGridBox(), other = neighbour->getGridBox();
            const bool touches = right ? other.getTopLeft().equals(own.getTopRight()) : other.getTopRight().equals(own.getTopLeft());
            return touches ? neighbour : nullptr;
        }
    } // namespace

    ThemedPanel::ThemedPanel(int hp, const hi::ui::ThemePick* module, hi::ui::PanelJoin join)
        : module(module), join(join), lastShown(shownTheme(pick())), ownHp(hp), setHp(hp) {
        box.size = rack::math::Vec((float)hp * rack::app::RACK_GRID_WIDTH, rack::app::RACK_GRID_HEIGHT);
        placeScrews();
    }

    void ThemedPanel::followSet() {
        const int hp = widthHp(this);
        rack::app::ModuleWidget* mw = getAncestorOfType<rack::app::ModuleWidget>();
        rack::app::RackWidget* rack = mw && mw->module ? mw->getAncestorOfType<rack::app::RackWidget>() : nullptr;
        const int64_t left = rack ? mw->module->leftExpander.moduleId : -1;
        const int64_t right = rack ? mw->module->rightExpander.moduleId : -1;
        if (left != seenLeft || right != seenRight || hp != seenHp) {
            seenLeft = left;
            seenRight = right;
            seenHp = hp;
            ++rowChanges;
        }
        if (walkedAt == rowChanges) return;
        walkedAt = rowChanges;
        int offset = 0, set = hp;
        if (rack) {
            // Its row, from the left: its own module and the FUNmodules modules side by side with it, each touching the
            // next, whose sets panelSets finds
            std::vector<rack::app::ModuleWidget*> row;
            for (rack::app::ModuleWidget* n = touchingNeighbour(rack, mw, false); n; n = touchingNeighbour(rack, n, false)) row.push_back(n);
            std::reverse(row.begin(), row.end());
            const size_t own = row.size();
            row.push_back(mw);
            for (rack::app::ModuleWidget* n = touchingNeighbour(rack, mw, true); n; n = touchingNeighbour(rack, n, true)) row.push_back(n);
            std::vector<hi::ui::PanelJoin> joins;
            for (rack::app::ModuleWidget* n : row) joins.push_back(static_cast<ThemedPanel*>(n->getPanel())->join);
            std::vector<int> sets(row.size());
            hi::ui::panelSets(joins.data(), (int)joins.size(), sets.data());
            for (size_t i = 0; i < row.size(); ++i) {
                if (i == own || sets[i] != sets[own]) continue;
                if (i < own) offset += widthHp(row[i]);
                set += widthHp(row[i]);
            }
        }
        if (offset == offsetHp && set == setHp && hp == ownHp) return;
        offsetHp = offset;
        setHp = set;
        ownHp = hp;
        placeScrews();
    }

    void ThemedPanel::placeScrews() {
        for (rack::widget::Widget* screw : screws) {
            removeChild(screw);
            delete screw;
        }
        screws.clear();
        for (const Item& it : screwItems(hi::ui::joinedScrewPlaces(setHp, offsetHp, ownHp))) {
            rack::widget::Widget* screw = createScrew(it);
            addChild(screw);
            screws.push_back(screw);
        }
    }

    void ThemedPanel::step() {
        followSet();
        const hi::ui::Theme shown = shownTheme(pick());
        if (shown != lastShown) {
            lastShown = shown;
            if (auto* preview = getAncestorOfType<rack::widget::FramebufferWidget>()) preview->setDirty();
        }
        Widget::step();
    }

    void ThemedPanel::draw(const DrawArgs& args) {
        const float w = box.size.x, h = box.size.y;
        nvgSave(args.vg);
        // Where its background and border reach on each side: its own edges, or past a joined side's cut
        float from = 0.f, to = w;
        if (joinedLeft() || joinedRight()) {
            // Rack's ModuleWidget::draw clips each module at its own box with nanovg's scissor, whose edge fades across
            // a device pixel (scissorMask in the SDK's dep/include/nanovg_gl.h), so where a joined edge falls inside a
            // pixel, neither panel draws that pixel whole and the rack behind shows through as a dark line. So a
            // joined side is cut instead at the device pixel edge nearest it, where nanovg's scissor cuts hard, and the
            // background and border run a pixel past the cut. The neighbour cuts at the same pixel edge, so each pixel
            // there is drawn whole by one panel of the two, at any zoom, in whichever order Rack draws them
            // (https://github.com/VCVRack/Rack/blob/v2.6.6/src/app/ModuleWidget.cpp). Rack's transform maps the panel
            // to device pixels, scaled and moved, never turned.
            float t[6];
            nvgCurrentTransform(args.vg, t);
            const float pixel = 1.f / t[0];
            const auto cut = [&](float x) { return (std::round(x * t[0] + t[4]) - t[4]) * pixel; };
            const rack::math::Rect clip = args.clipBox;
            float left = clip.pos.x, right = clip.getRight();
            // A joined side scrolled out of view keeps Rack's clip there
            if (joinedLeft() && left <= 0.f) { left = cut(0.f); from = left - pixel; }
            if (joinedRight() && right >= w) { right = cut(w); to = right + pixel; }
            nvgScissor(args.vg, left, clip.pos.y, right - left, clip.size.y);
        }
        // The background without anti-aliasing, so its edge at a joined side's cut is as hard as the cut
        nvgShapeAntiAlias(args.vg, 0);
        nvgBeginPath(args.vg);
        nvgRect(args.vg, from, 0.f, to - from, h);
        nvgFillColor(args.vg, themeColor(shownTheme(pick())));
        nvgFill(args.vg);
        nvgShapeAntiAlias(args.vg, 1);
        // Rack's panel border as its PanelBorder draws it, a 1 px line of half-clear grey round the panel's edge
        // (https://github.com/VCVRack/Rack/blob/v2.6.6/src/app/SvgPanel.cpp), without a joined side's, where the top
        // and bottom lines run past the cut to meet the neighbour's
        const float in = 0.5f;
        nvgBeginPath(args.vg);
        if (!joinedLeft() && !joinedRight()) {
            nvgRect(args.vg, in, in, w - 1.f, h - 1.f);
        } else if (joinedLeft() && joinedRight()) {
            nvgMoveTo(args.vg, from, in);
            nvgLineTo(args.vg, to, in);
            nvgMoveTo(args.vg, from, h - in);
            nvgLineTo(args.vg, to, h - in);
        } else {
            // Open on its joined side: along the top from that edge, down the other side, and back along the bottom
            const float open = joinedLeft() ? from : to, side = joinedLeft() ? w - in : in;
            nvgMoveTo(args.vg, open, in);
            nvgLineTo(args.vg, side, in);
            nvgLineTo(args.vg, side, h - in);
            nvgLineTo(args.vg, open, h - in);
        }
        nvgLineCap(args.vg, NVG_BUTT);
        nvgLineJoin(args.vg, NVG_MITER);
        nvgStrokeColor(args.vg, nvgRGBAf(0.5f, 0.5f, 0.5f, 0.5f));
        nvgStrokeWidth(args.vg, 1.f);
        nvgStroke(args.vg);
        nvgRestore(args.vg);
        Widget::draw(args);
    }

    void drawTextBox(NVGcontext* vg, rack::math::Vec size) {
        nvgBeginPath(vg);
        nvgRoundedRect(vg, 0.f, 0.f, size.x, size.y, rack::mm2px(0.5f));
        nvgFillColor(vg, nvgRGB(0, 0, 0));
        nvgFill(vg);
    }

    void drawArrow(NVGcontext* vg, rack::math::Vec size, int direction, bool greyed) {
        const bool left = direction == kArrowLeft;
        nvgBeginPath(vg);
        nvgMoveTo(vg, left ? size.x : 0.f, 0.f);
        nvgLineTo(vg, left ? 0.f : size.x, size.y * 0.5f);
        nvgLineTo(vg, left ? size.x : 0.f, size.y);
        nvgClosePath(vg);
        NVGcolor color = lightText();
        if (greyed) color.a = kGreyedArrowAlpha;
        nvgFillColor(vg, color);
        nvgFill(vg);
    }

    Item knobRing(const Item& knob) {
        const float outer = knob.w * 0.5f + kRingGapMM + kRingLineMM;
        const float radius = outer - kRingLineMM * 0.5f;
        // The dots at the travel's ends are its lowest: below the knob's centre by cos of their angle from the bottom
        const float lowest = -radius * std::cos(kRingTravel) + kRingLineMM * 0.5f;
        Item ring;
        ring.kind = Kind::Ring;
        ring.id = knob.id;
        ring.frame = knob.frame;
        ring.w = 2.f * outer;
        ring.h = outer + lowest;
        ring.x = knob.x;
        ring.y = knob.y - outer + ring.h * 0.5f;
        return ring;
    }

    rack::math::Vec ringCentre(const Item& ring) { return rack::math::Vec(ring.x, ring.top() + ring.w * 0.5f); }
    float ringRadiusMM(const Item& ring) { return ring.w * 0.5f - kRingLineMM * 0.5f; }
    float ringAngle(float scaled) { return -kRingTravel + 2.f * kRingTravel * scaled; }

    NVGcolor ringDotGrey() { return nvgRGB(0x5A, 0x5A, 0x5C); }
    NVGcolor ringSettingGrey() { return nvgRGB(0x80, 0x80, 0x82); }
    NVGcolor ringCvOrange() { return nvgRGB(0xEF, 0x7F, 0x22); }

    KnobRing::KnobRing(const Item& ring) {
        box.pos = rack::mm2px(rack::math::Vec(ring.left(), ring.top()));
        box.size = rack::mm2px(rack::math::Vec(ring.w, ring.h));
    }

    float KnobRing::zero() const {
        if (!quantity) return 0.f;
        const float lo = quantity->getMinValue(), hi = quantity->getMaxValue();
        return lo < 0.f && hi > 0.f ? -lo / (hi - lo) : 0.f;
    }

    KnobRing::Arc KnobRing::settingArc() const {
        Arc arc;
        if (quantity) {
            arc.from = zero();
            arc.to = quantity->getScaledValue();
        }
        return arc;
    }

    KnobRing::Arc KnobRing::cvArc() const {
        Arc arc;
        if (quantity) {
            arc.from = arc.to = quantity->getScaledValue();
            if (cvMoves) arc.to = rack::clamp(cvMoves(arc.from), 0.f, 1.f);
        }
        return arc;
    }

    void KnobRing::draw(const DrawArgs& args) {
        NVGcontext* vg = args.vg;
        // Its circle's centre, the box's top middle down by the ring's outer radius, half the box's width
        const float cx = box.size.x * 0.5f, cy = box.size.x * 0.5f;
        const float radius = box.size.x * 0.5f - rack::mm2px(kRingLineMM) * 0.5f;
        nvgFillColor(vg, ringDotGrey());
        for (int i = 0; i < kRingDots; ++i) {
            const float a = ringAngle((float)i / (float)(kRingDots - 1));
            nvgBeginPath(vg);
            nvgCircle(vg, cx + radius * std::sin(a), cy - radius * std::cos(a), rack::mm2px(kRingLineMM) * 0.5f);
            nvgFill(vg);
        }
        // nanovg's angles run clockwise from the right, a ring's from the top
        auto stroke = [&](const Arc& arc, NVGcolor color) {
            if (arc.empty()) return;
            const float a0 = ringAngle(std::min(arc.from, arc.to)) - 0.5f * (float)M_PI;
            const float a1 = ringAngle(std::max(arc.from, arc.to)) - 0.5f * (float)M_PI;
            nvgBeginPath(vg);
            nvgArc(vg, cx, cy, radius, a0, a1, NVG_CW);
            nvgStrokeColor(vg, color);
            nvgStrokeWidth(vg, rack::mm2px(kRingLineMM));
            nvgLineCap(vg, NVG_BUTT);
            nvgStroke(vg);
        };
        stroke(settingArc(), ringSettingGrey());
        stroke(cvArc(), ringCvOrange());
    }

    LayoutDrawing::LayoutDrawing(const Table* table, rack::math::Vec panelSize, const hi::ui::ThemePick* module) : table(table), module(module) {
        box.size = panelSize;
    }

    void LayoutDrawing::draw(const DrawArgs& args) {
        NVGcontext* vg = args.vg;
        for (const Item& it : *table) {
            if (it.kind != Kind::Frame) continue;
            const rack::math::Vec at = rack::mm2px(rack::math::Vec(it.left(), it.top()));
            nvgBeginPath(vg);
            nvgRoundedRect(vg, at.x, at.y, rack::mm2px(it.w), rack::mm2px(it.h), rack::mm2px(1.f));
            nvgFillColor(vg, it.black ? nvgRGB(0, 0, 0) : sectionGrey());
            nvgFill(vg);
            nvgStrokeColor(vg, nvgRGBAf(0.f, 0.f, 0.f, kOutlineAlpha));
            nvgStrokeWidth(vg, rack::mm2px(kOutlineMM));
            nvgStroke(vg);
        }
        for (const Item& it : *table) {
            if (it.kind != Kind::Divider) continue;
            const rack::math::Vec at = rack::mm2px(rack::math::Vec(it.left(), it.top()));
            nvgBeginPath(vg);
            nvgRect(vg, at.x, at.y, rack::mm2px(it.w), rack::mm2px(it.h));
            NVGcolor line = lightText();
            line.a = kDividerAlpha;
            nvgFillColor(vg, line);
            nvgFill(vg);
        }
        // Loaded at each draw, as Rack's window/Window.hpp asks, since a font isn't kept across frames
        std::shared_ptr<rack::window::Font> font = APP->window->loadFont(rack::asset::system(kLabelFontFile));
        if (!font) return;
        nvgFontFaceId(vg, font->handle);
        nvgTextAlign(vg, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
        for (const Item& it : *table) {
            if (it.kind != Kind::Label) continue;
            nvgFillColor(vg, labelColor(it, pick()));
            nvgFontSize(vg, it.textPx);
            const rack::math::Vec at = rack::mm2px(rack::math::Vec(it.x, it.y));
            nvgText(vg, at.x, at.y, it.text.c_str(), nullptr);
        }
    }

    MenuBox::MenuBox(const Item& at, float padXmm) : textPx(at.textPx), padXmm(padXmm) {
        box.size = rack::mm2px(rack::math::Vec(at.w, at.h));
        box.pos = rack::mm2px(rack::math::Vec(at.left(), at.top()));
    }

    void MenuBox::draw(const DrawArgs& args) {
        NVGcontext* vg = args.vg;
        drawTextBox(vg, box.size);
        if (!value) return;
        // Loaded at each draw, as Rack's window/Window.hpp asks, since a font isn't kept across frames
        std::shared_ptr<rack::window::Font> font = APP->window->loadFont(rack::asset::system(kLabelFontFile));
        if (!font) return;
        nvgFontFaceId(vg, font->handle);
        nvgFontSize(vg, textPx);
        nvgTextAlign(vg, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
        nvgFillColor(vg, lightText());
        const std::string text = fittedText(vg, drawableText(value()), box.size.x - 2.f * rack::mm2px(padXmm));
        nvgText(vg, box.size.x * 0.5f, box.size.y * 0.5f, text.c_str(), nullptr);
    }

    void MenuBox::onButton(const ButtonEvent& e) {
        if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT && openMenu) {
            openMenu();
            e.consume(this);
            return;
        }
        Widget::onButton(e);
    }

    ArrowButton::ArrowButton(const Item& at) : direction(at.id) {
        box.size = rack::mm2px(rack::math::Vec(at.w, at.h));
        box.pos = rack::mm2px(rack::math::Vec(at.left(), at.top()));
    }

    ArrowButton::~ArrowButton() { removeTooltip(); }

    void ArrowButton::draw(const DrawArgs& args) { drawArrow(args.vg, box.size, direction, !isEnabled()); }

    // Shows the reason while hovered and greyed, as Rack's ParamWidget shows a knob's tooltip, following Rack's
    // tooltip setting (the SDK's app/ParamWidget.hpp and settings.hpp)
    void ArrowButton::step() {
        const std::string why = (hovered && rack::settings::tooltips && !isEnabled() && reason) ? reason() : std::string();
        if (why.empty()) removeTooltip();
        else if (APP->scene) {
            if (!tooltip) {
                tooltip = new rack::ui::Tooltip;
                APP->scene->addChild(tooltip);
            }
            tooltip->text = why;
        }
        Widget::step();
    }

    void ArrowButton::onButton(const ButtonEvent& e) {
        if (e.button == GLFW_MOUSE_BUTTON_LEFT) {
            if (e.action == GLFW_PRESS && stepBox && isEnabled()) stepBox();
            e.consume(this);
            return;
        }
        Widget::onButton(e);
    }

    // Taking the hover, so the arrow gets onEnter and onLeave
    void ArrowButton::onHover(const HoverEvent& e) {
        Widget::onHover(e);
        e.consume(this);
    }

    void ArrowButton::onEnter(const EnterEvent& e) { hovered = true; }

    void ArrowButton::onLeave(const LeaveEvent& e) {
        hovered = false;
        removeTooltip();
    }

    void ArrowButton::removeTooltip() {
        if (!tooltip) return;
        if (APP->scene) APP->scene->removeChild(tooltip);
        delete tooltip;
        tooltip = nullptr;
    }
}}} // namespace hi::ui::layout
