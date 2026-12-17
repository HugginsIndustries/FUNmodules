#include "PanelLayout.hpp"
#include "../PanelScrews.hpp"
#include "../PanelSets.hpp"
#include "UserThemes.hpp"
#include "../ThemeLibrary.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <map>
#include <utility>
namespace hi { namespace ui { namespace layout {
    namespace {
        // Share Tech Mono's metrics in its own units, as nanovg reads them: its em, which an SVG's font size spans, its
        // hhea ascent and descent, which nanovg's font size spans, its OS/2 cap height, and its glyphs' advances, every one of its ASCII glyphs, the cent sign and the middle dot the
        // same, and its widest, which stands in for any other glyph. Read with fontTools from the file Rack 2.6.6 ships,
        // Version 1.003, https://github.com/VCVRack/Rack/tree/v2.6.6/res/fonts. They're constants, so textWidthMM gives
        // a label's width without a window, as the module harness checks it.
        const int kUnitsPerEm = 1000, kAscent = 885, kDescent = -242, kCapHeight = 700;
        const int kAdvance = 540, kWidestAdvance = 1080;
        // Its stems' thickness, as its H and I draw them, and the side bearings of its glyphs from ! to ~, each one's
        // gap from its advance's start to its ink and from its ink to its advance's end, and the cent sign's and the
        // middle dot's, read with fontTools from the same file
        const int kStem = 87;
        const short kLeftBearings[94] = {220, 145, 80,  105, 12,  83,  222, 170, 170, 70,  79,  200, 107, 220, 50,  92,  102, 105, 121,
                                         87,  119, 97,  104, 86,  96,  220, 200, 80,  80,  80,  126, 29,  45,  85,  109, 82,  103, 106,
                                         94,  80,  136, 125, 81,  115, 53,  79,  70,  90,  70,  70,  100, 67,  77,  56,  51,  51,  44,
                                         87,  165, 50,  165, 71,  18,  163, 67,  87,  120, 84,  94,  99,  72,  87,  80,  137, 96,  70,
                                         43,  87,  83,  87,  84,  100, 118, 107, 93,  64,  35,  65,  63,  106, 147, 230, 147, 100};
        const short kRightBearings[94] = {220, 145, 80,  106, 13,  44,  223, 170, 170, 70,  80,  200, 108, 220, 50,  92,  103, 105, 121,
                                          87,  120, 92,  111, 86,  93,  220, 200, 80,  80,  80,  131, 29,  45,  85,  109, 82,  103, 100,
                                          95,  80,  137, 130, 75,  115, 52,  80,  70,  89,  20,  61,  101, 68,  78,  61,  55,  51,  45,
                                          89,  165, 50,  165, 72,  18,  169, 68,  87,  121, 85,  95,  100, 73,  87,  80,  138, 81,  70,
                                          43,  87,  84,  87,  85,  104, 118, 107, 93,  64,  35,  66,  64,  106, 148, 230, 148, 100};
        const short kCentBearings[2] = {120, 121}, kDotBearings[2] = {220, 220};

        // The side bearing, left (0) or right (1), in font units, of the glyph of UTF-8 `text` starting at byte `at`:
        // 0 for a space or a glyph the tables don't hold.
        int sideBearing(const std::string& text, size_t at, int side) {
            const unsigned char c = (unsigned char)text[at];
            if (c > 32 && c < 127) return side ? kRightBearings[c - 33] : kLeftBearings[c - 33];
            if (c == 0xC2 && at + 1 < text.size()) {
                const unsigned char next = (unsigned char)text[at + 1];
                if (next == 0xA2) return kCentBearings[side];
                if (next == 0xB7) return kDotBearings[side];
            }
            return 0;
        }

        // The advance of each glyph of UTF-8 `text`, in font units, through `each`.
        template <typename F> void forEachAdvance(const std::string& text, F each) {
            for (size_t i = 0; i < text.size(); ++i) {
                const unsigned char c = (unsigned char)text[i];
                if (c >= 32 && c <= 126) each(kAdvance);
                else if (c == 0xC2 && i + 1 < text.size() &&
                         ((unsigned char)text[i + 1] == 0xA2 || (unsigned char)text[i + 1] == 0xB7)) {
                    each(kAdvance);                           // the cent sign or the middle dot
                    ++i;
                } else if (c >= 0xC0) each(kWidestAdvance);    // a character's first byte; its other bytes add nothing
            }
        }
    }

    float textHeightMM(float px) { return pxToMM(px); }

    float svgFontSizeMM(float px) { return pxToMM(px) * (float)kUnitsPerEm / (float)(kAscent - kDescent); }

    float textAscent(float size) { return size * (float)kAscent / (float)(kAscent - kDescent); }

    float capsCentredBaseline(float middle, float size) { return middle + 0.5f * size * (float)kCapHeight / (float)(kAscent - kDescent); }

    float capHeightMM(float px) { return textHeightMM(px) * (float)kCapHeight / (float)(kAscent - kDescent); }

    float strokeWidthMM(float px) { return textHeightMM(px) * (float)kStem / (float)(kAscent - kDescent); }

    float inkLeftMM(const std::string& text, float px) {
        if (text.empty()) return 0.f;
        return textHeightMM(px) * (float)sideBearing(text, 0, 0) / (float)(kAscent - kDescent);
    }

    float inkRightMM(const std::string& text, float px) {
        if (text.empty()) return 0.f;
        // The last character's first byte, past its continuation bytes
        size_t last = text.size() - 1;
        while (last > 0 && ((unsigned char)text[last] & 0xC0) == 0x80) --last;
        return textHeightMM(px) * (float)sideBearing(text, last, 1) / (float)(kAscent - kDescent);
    }

    float displayMarginMM(float h, float px) { return (h - capHeightMM(px)) * 0.5f - kOutlineMM * 0.5f; }

    float leftAlignedTextMM(const Item& part, const std::string& text) {
        return part.left() + kOutlineMM * 0.5f + displayMarginMM(part.h, part.textPx) - inkLeftMM(text, part.textPx);
    }

    float rightAlignedTextMM(const Item& part, const std::string& text) {
        return part.right() - kOutlineMM * 0.5f - displayMarginMM(part.h, part.textPx) + inkRightMM(text, part.textPx);
    }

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

    hi::ui::Theme shownTheme(const hi::ui::Theme& pick) {
        return hi::ui::shownTheme(pick, hi::ui::defaultTheme(), rack::settings::preferDarkPanels);
    }

    DrawnTheme drawnTheme(const hi::ui::Theme& pick) {
        const hi::ui::Theme shown = shownTheme(pick);
        DrawnTheme drawn;
        drawn.theme = hi::ui::Theme(hi::ui::themeOf(shown.id).id, shown.mode);
        drawn.revision = hi::ui::themesRevision();
        return drawn;
    }

    ThemeBuilder::ThemeBuilder() {
        std::fill(channelKnobs, channelKnobs + kBuilderChannels, kFromTheme);
        std::fill(inputJacks, inputJacks + kBuilderJacks, kFromTheme);
        std::fill(outputJacks, outputJacks + kBuilderJacks, kFromTheme);
        std::fill(screwCorners, screwCorners + kScrewCornerCount, kFromTheme);
    }
    bool ThemeBuilder::operator==(const ThemeBuilder& o) const {
        return panel == o.panel && silkscreen == o.silkscreen && knobs == o.knobs &&
               std::equal(channelKnobs, channelKnobs + kBuilderChannels, o.channelKnobs) && inputs == o.inputs &&
               outputs == o.outputs && std::equal(inputJacks, inputJacks + kBuilderJacks, o.inputJacks) &&
               std::equal(outputJacks, outputJacks + kBuilderJacks, o.outputJacks) && screws == o.screws &&
               std::equal(screwCorners, screwCorners + kScrewCornerCount, o.screwCorners) && switches == o.switches &&
               buttons == o.buttons;
    }
    ThemeBuilder themeBuilder;

    namespace {
        // A pick's color, or `fromTheme` for kFromTheme
        hi::ui::PanelColor pickedColor(int pick, hi::ui::PanelColor fromTheme) {
            return pick >= 0 && pick < hi::ui::kPanelColorCount ? hi::ui::kPanelColors[pick] : fromTheme;
        }
        hi::ui::Paint pickedPaint(int pick, const hi::ui::Paint& fromTheme) {
            return pick >= 0 && pick < hi::ui::kPanelColorCount ? hi::ui::Paint(hi::ui::kPanelColors[pick]) : fromTheme;
        }
        // The picks with every color cleared and the switches' and the buttons' looks of `from`
        ThemeBuilder clearedPicks(const ThemeBuilder& from) {
            ThemeBuilder picks;
            picks.switches = from.switches;
            picks.buttons = from.buttons;
            return picks;
        }
    }
    void clearBuilderPicks() { themeBuilder = clearedPicks(themeBuilder); }
    bool builderPicksClear() { return themeBuilder == clearedPicks(themeBuilder); }

    NVGcolor colorOf(hi::ui::PanelColor color) {
        const unsigned rgb = hi::ui::panelColorRgb(color);
        return nvgRGB(rgb >> 16 & 0xFF, rgb >> 8 & 0xFF, rgb & 0xFF);
    }
    hi::ui::PanelLook panelLook(const hi::ui::Theme& pick) {
        hi::ui::PanelLook look = hi::ui::themeLook(shownTheme(pick));
        look.panel = pickedPaint(themeBuilder.panel, look.panel);
        look.silkscreen = pickedPaint(themeBuilder.silkscreen, look.silkscreen);
        return look;
    }
    namespace {
        // The components' picks of the look a panel whose module's pick is `pick` shows, its theme's
        const hi::ui::ComponentPicks& themePicks(const hi::ui::Theme& pick) {
            const hi::ui::Theme shown = shownTheme(pick);
            return hi::ui::themeOf(shown.id).look(shown.mode).picks;
        }
        // The color a component in role `role` takes by its role in the look of a panel whose module's pick is `pick`,
        // over band `band`
        hi::ui::PanelColor ruleColor(const hi::ui::Theme& pick, hi::ui::ComponentRole role, int band) {
            return hi::ui::roleColor(panelLook(pick), role).at(band);
        }
    }
    hi::ui::PanelColor knobColor(const hi::ui::Theme& pick, int channel, int band) {
        const hi::ui::PanelColor theme = themePicks(pick).knobs.colorOr(ruleColor(pick, hi::ui::ComponentRole::Knob, band));
        const hi::ui::PanelColor group = pickedColor(themeBuilder.knobs, theme);
        return channel >= 0 && channel < kBuilderChannels ? pickedColor(themeBuilder.channelKnobs[channel], group) : group;
    }
    hi::ui::PanelColor jackColor(const hi::ui::Theme& pick, bool output, int id, int band) {
        const hi::ui::ComponentPicks& picks = themePicks(pick);
        const hi::ui::PanelColor theme = output
            ? picks.outputs.colorOr(ruleColor(pick, hi::ui::ComponentRole::OutputJack, band))
            : picks.inputs.colorOr(ruleColor(pick, hi::ui::ComponentRole::InputJack, band));
        const hi::ui::PanelColor group = pickedColor(output ? themeBuilder.outputs : themeBuilder.inputs, theme);
        const int* own = output ? themeBuilder.outputJacks : themeBuilder.inputJacks;
        return id >= 0 && id < kBuilderJacks ? pickedColor(own[id], group) : group;
    }
    hi::ui::PanelColor screwColor(const hi::ui::Theme& pick, ScrewCorner corner, int band) {
        const hi::ui::ComponentPicks& picks = themePicks(pick);
        hi::ui::PanelColor theme = picks.screws.colorOr(ruleColor(pick, hi::ui::ComponentRole::Screw, band));
        if (corner != ScrewCorner::None) theme = picks.screwCorners[(int)corner].colorOr(theme);
        const hi::ui::PanelColor group = pickedColor(themeBuilder.screws, theme);
        return corner == ScrewCorner::None ? group : pickedColor(themeBuilder.screwCorners[(int)corner], group);
    }

    hi::ui::ArchShape archOf(SetPlace set) {
        hi::ui::ArchShape arch = hi::ui::archShape((float)set.setHp * rack::app::RACK_GRID_WIDTH);
        arch.centreX -= (float)set.offsetHp * rack::app::RACK_GRID_WIDTH;
        return arch;
    }
    BandPlace pointPlace(float x, float y) {
        BandPlace p;
        p.left = p.right = x;
        p.y = y;
        return p;
    }
    BandPlace spanPlace(const Item& it) {
        BandPlace p;
        p.left = it.left();
        p.right = it.right();
        p.y = it.y;
        return p;
    }
    BandPlace bandPlace(const Table& t, const Item& it) {
        if (it.matches >= 0 && it.matches < (int)t.size()) return bandPlace(t, t[(size_t)it.matches]);
        switch (it.kind) {
            case Kind::Ring: {
                const rack::math::Vec c = ringCentre(it);
                return pointPlace(c.x, c.y);
            }
            case Kind::Param: case Kind::Input: case Kind::Output: case Kind::Light: case Kind::Screw:
                return pointPlace(it.x, it.y);
            case Kind::Name: case Kind::Readout: case Kind::MenuBox: case Kind::Arrow: case Kind::LitDivider:
                if (it.frame >= 0 && it.frame < (int)t.size()) return spanPlace(t[(size_t)it.frame]);
                return spanPlace(it);
            default: return spanPlace(it);
        }
    }
    int bandOf(const BandPlace& place, SetPlace set) {
        const hi::ui::ArchShape arch = archOf(set);
        const float y = rack::mm2px(place.y);
        if (place.left == place.right) return hi::ui::archBandAt(arch, rack::mm2px(place.left), y);
        return hi::ui::archBandOfSpan(arch, rack::mm2px(place.left), rack::mm2px(place.right), y);
    }
    SetPlace setPlaceOf(const rack::widget::Widget* w) {
        for (const rack::widget::Widget* at = w; at; at = at->parent) {
            if (const ThemedPanel* panel = dynamic_cast<const ThemedPanel*>(at)) return panel->setPlace();
            if (const rack::app::ModuleWidget* mw = dynamic_cast<const rack::app::ModuleWidget*>(at)) {
                const ThemedPanel* panel = dynamic_cast<const ThemedPanel*>(const_cast<rack::app::ModuleWidget*>(mw)->getPanel());
                return panel ? panel->setPlace() : SetPlace();
            }
        }
        return SetPlace();
    }
    int bandOf(const BandPlace& place, const rack::widget::Widget* w) { return bandOf(place, setPlaceOf(w)); }

    NVGcolor panelColor(const hi::ui::Theme& pick, int band) { return colorOf(panelLook(pick).panel.at(band)); }
    NVGcolor silkscreenColor(const hi::ui::Theme& pick, int band) { return colorOf(panelLook(pick).silkscreen.at(band)); }
    hi::ui::Paint frameFill(const Item& frame, const hi::ui::Theme& pick) {
        const hi::ui::PanelLook look = panelLook(pick);
        return frame.frameKind == FrameKind::Outputs ? look.silkscreen : look.panel;
    }
    hi::ui::Paint printPaint(const Table& t, const Item& item, const hi::ui::Theme& pick) {
        const hi::ui::PanelLook look = panelLook(pick);
        const bool onOutputs = item.frame >= 0 && t[(size_t)item.frame].frameKind == FrameKind::Outputs;
        return onOutputs ? look.panel : look.silkscreen;
    }
    NVGcolor arrowColor(hi::ui::LitColor color, float level) {
        NVGcolor lit = litColor(color);
        lit.a *= level;
        return lit;
    }
    float arrowLevel(bool greyed, bool hovered) { return greyed ? kGreyedArrowLevel : hovered ? kHoverArrowLevel : kRestArrowLevel; }
    NVGcolor artShapeColor(const Item& art, NVGcolor own, NVGcolor print) { return art.id == kArtLogo ? own : print; }
    NVGcolor displayBackgroundColor(hi::ui::LitColor color) {
        const hi::ui::Rgb rgb = hi::ui::displayBackground(color);
        return nvgRGB(rgb.r, rgb.g, rgb.b);
    }
    bool hasBorder(const Item& it) { return it.kind == Kind::Display || it.kind == Kind::Ring || it.kind == Kind::Light; }

    namespace {
        // nanosvg's colours are 0xAABBGGRR, as Rack's window/Svg.cpp reads them back into nanovg's
        unsigned packedColor(NVGcolor c) {
            return (unsigned)std::lround(c.r * 255.f) | (unsigned)std::lround(c.g * 255.f) << 8 | (unsigned)std::lround(c.b * 255.f) << 16 |
                   (unsigned)std::lround(c.a * 255.f) << 24;
        }
        NVGcolor unpackedColor(unsigned c) { return nvgRGBA(c & 0xFF, c >> 8 & 0xFF, c >> 16 & 0xFF, c >> 24 & 0xFF); }
        // Each recoloured image's shapes' fill and stroke colours as its file gives them, in its shapes' order, recorded
        // at its first recolour, before any pick has changed them, since every recolour goes through recolorArt. Rack's
        // cache keeps each parsed image for the plugin's life.
        std::map<const NSVGimage*, std::vector<NSVGpaint>> fileColors;
    }

    void recolorArt(NSVGimage* image, const Item& art, NVGcolor print) {
        std::vector<NSVGpaint>& own = fileColors[image];
        if (own.empty())
            for (NSVGshape* shape = image->shapes; shape; shape = shape->next) {
                own.push_back(shape->fill);
                own.push_back(shape->stroke);
            }
        size_t at = 0;
        for (NSVGshape* shape = image->shapes; shape && at + 1 < own.size(); shape = shape->next, at += 2) {
            if (shape->fill.type == NSVG_PAINT_COLOR) shape->fill.color = packedColor(artShapeColor(art, unpackedColor(own[at].color), print));
            if (shape->stroke.type == NSVG_PAINT_COLOR)
                shape->stroke.color = packedColor(artShapeColor(art, unpackedColor(own[at + 1].color), print));
        }
    }

    std::string recoloredArtSvg(std::string svg, const Item& art, NVGcolor print) {
        for (size_t at = svg.find('#'); at != std::string::npos; at = svg.find('#', at + 1)) {
            if (at + 7 > svg.size()) break;
            bool hex = true;
            for (size_t i = at + 1; i < at + 7; ++i) hex = hex && std::isxdigit((unsigned char)svg[i]);
            if (!hex) continue;
            const unsigned rgb = (unsigned)std::strtoul(svg.substr(at + 1, 6).c_str(), nullptr, 16);
            svg.replace(at, 7, svgColor(artShapeColor(art, nvgRGB(rgb >> 16 & 0xFF, rgb >> 8 & 0xFF, rgb & 0xFF), print)));
        }
        return svg;
    }

    std::string svgColor(NVGcolor c) {
        return rack::string::f("#%02X%02X%02X", (int)(c.r * 255.f + 0.5f), (int)(c.g * 255.f + 0.5f), (int)(c.b * 255.f + 0.5f));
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

        // The pick of the module with id `id` in `rack`, looked up as touchingNeighbour looks up a link, or null once
        // it's gone from the rack or if its panel isn't a ThemedPanel
        const hi::ui::ThemePick* pickInRack(rack::app::RackWidget* rack, int64_t id) {
            rack::app::ModuleWidget* mw = rack->getModule(id);
            const ThemedPanel* panel = mw ? dynamic_cast<const ThemedPanel*>(mw->getPanel()) : nullptr;
            return panel ? panel->module : nullptr;
        }
    } // namespace

    ThemedPanel::ThemedPanel(int hp, hi::ui::ThemePick* module, hi::ui::PanelJoin join)
        : module(module), join(join), lastDrawn(drawnTheme(pick())), lastBuilder(themeBuilder), ownHp(hp), setHp(hp) {
        box.size = rack::math::Vec((float)hp * rack::app::RACK_GRID_WIDTH, rack::app::RACK_GRID_HEIGHT);
        placeScrews();
        if (module) hi::ui::askToReadUserThemes();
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
        int64_t mainId = -1;                    // its set's main module's id, if it isn't that module itself
        std::string mainName;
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
                if (joins[i].role == hi::ui::PanelRole::Main) {
                    mainId = row[i]->module->id;
                    mainName = row[i]->model->name;
                }
            }
        }
        if (module) {
            if (mainId < 0) module->joinedMain = nullptr;
            else module->joinedMain = [rack, mainId]{ return pickInRack(rack, mainId); };
            module->joinedName = mainName;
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
        // A screw's corner by its row and by which side of its own panel's middle it's on
        const float middle = (float)ownHp * kHpMM * 0.5f;
        for (const Item& it : screwItems(hi::ui::joinedScrewPlaces(setHp, offsetHp, ownHp))) {
            const bool top = it.y < kRackRowMM * 0.5f, left = it.x < middle;
            const ScrewCorner corner = top ? (left ? ScrewCorner::TopLeft : ScrewCorner::TopRight)
                                           : (left ? ScrewCorner::BottomLeft : ScrewCorner::BottomRight);
            rack::widget::Widget* screw = createScrew(it, module, corner);
            addChild(screw);
            screws.push_back(screw);
        }
    }

    void ThemedPanel::step() {
        followSet();
        hi::ui::readUserThemesIfAsked();
        const DrawnTheme drawn = drawnTheme(pick());
        if (drawn != lastDrawn || themeBuilder != lastBuilder) {
            lastDrawn = drawn;
            lastBuilder = themeBuilder;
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
        const hi::ui::PanelLook look = panelLook(pick());
        nvgShapeAntiAlias(args.vg, 0);
        nvgBeginPath(args.vg);
        nvgRect(args.vg, from, 0.f, to - from, h);
        nvgFillColor(args.vg, colorOf(look.panel.at(0)));
        nvgFill(args.vg);
        nvgShapeAntiAlias(args.vg, 1);
        // An arch's bands inside its outermost, which the background is
        if (look.panel.isArch()) drawArch(args.vg, look.panel, setPlace());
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

    void drawDisplayBackground(NVGcontext* vg, rack::math::Vec size, hi::ui::LitColor color) {
        const float inset = kOutlineMM * 0.5f, in = rack::mm2px(inset);
        nvgBeginPath(vg);
        nvgRoundedRect(vg, in, in, size.x - 2.f * in, size.y - 2.f * in, rack::mm2px(kFrameRadiusMM - inset));
        nvgFillColor(vg, displayBackgroundColor(color));
        nvgFill(vg);
    }

    void drawArrow(NVGcontext* vg, rack::math::Vec size, int direction, NVGcolor color) {
        const bool left = direction == kArrowLeft;
        nvgBeginPath(vg);
        nvgMoveTo(vg, left ? size.x : 0.f, 0.f);
        nvgLineTo(vg, left ? 0.f : size.x, size.y * 0.5f);
        nvgLineTo(vg, left ? size.x : 0.f, size.y);
        nvgClosePath(vg);
        nvgFillColor(vg, color);
        nvgFill(vg);
    }

    Item knobRing(const Item& knob) {
        const float outer = knob.w * 0.5f + kRingGapMM + kRingLineMM;
        const float radius = outer - kRingLineMM * 0.5f;
        // The strip's square ends at the travel's ends are its lowest, each end's outer corner below the knob's centre
        // by the strip's outer radius times cos of the end's angle from the bottom
        const float lowest = -(radius + kRingLineMM * 0.5f) * std::cos(kRingTravel);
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
    float ringBorderOverhang(const Item& ring) { return kBorderMM / ringRadiusMM(ring); }

    KnobRing::KnobRing(const Item& ring) {
        const rack::math::Vec c = ringCentre(ring);
        place = pointPlace(c.x, c.y);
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

    hi::ui::StripLights KnobRing::lights() const {
        return hi::ui::stripLights(zero(), settingArc().to, cvArc().to, litColor() == cvLitColor());
    }

    hi::ui::layout::StripShape KnobRing::strip() const {
        // Its circle's centre, the box's top middle down by the ring's outer radius, half the box's width
        hi::ui::layout::StripShape shape;
        shape.centre = rack::math::Vec(box.size.x * 0.5f, box.size.x * 0.5f);
        shape.width = rack::mm2px(kRingLineMM);
        shape.radius = box.size.x * 0.5f - shape.width * 0.5f;
        return shape;
    }

    // nanovg's angles run clockwise from the right, a ring's from the top
    static float nvgAngle(float scaled) { return ringAngle(scaled) - 0.5f * (float)M_PI; }

    void KnobRing::drawLayer(const DrawArgs& args, int layer) {
        if (layer == 1) {
            drawStripTrack(args.vg, strip(), nvgAngle(0.f), nvgAngle(1.f), displayBackgroundColor(litColor()));
            const hi::ui::StripLights lit = shownLights();
            LitStretch stretches[2];
            stretches[0].from = nvgAngle(lit.setting.from);
            stretches[0].to = nvgAngle(lit.setting.to);
            stretches[0].color = hi::ui::layout::litColor(litColor());
            stretches[1].from = nvgAngle(lit.cv.from);
            stretches[1].to = nvgAngle(lit.cv.to);
            stretches[1].color = hi::ui::layout::litColor(cvLitColor());
            drawLitStrip(args, strip(), stretches, 2);
        }
        Widget::drawLayer(args, layer);
    }

    namespace {
        // Whether pass `pass` draws a part that a look drawn in one pass draws in All, and one drawn in passes draws in
        // `own`
        bool inPass(PrintPass pass, PrintPass own) { return pass == PrintPass::All || pass == own; }
    }

    void drawBorders(NVGcontext* vg, const Table& t, const hi::ui::Theme& pick, SetPlace set, PrintPass pass, const NVGcolor* banded) {
        const float border = rack::mm2px(kBorderMM);
        for (const Item& it : t) {
            if (!hasBorder(it)) continue;
            const NVGcolor print = pass == PrintPass::Banded && banded ? *banded : silkscreenColor(pick, bandOf(bandPlace(t, it), set));
            // A ring's and a light's border in one paint, its control's band's, over the banded print; a display's in it
            const PrintPass strokePass = it.kind == Kind::Ring || it.kind == Kind::Light ? PrintPass::Over : PrintPass::Banded;
            nvgBeginPath(vg);
            if (it.kind == Kind::Ring) {
                // A band as wide as the strip and its two borders, past its ends by the overhang, butt-ended as the
                // strip is, whose middle the black below covers
                const rack::math::Vec c = rack::mm2px(ringCentre(it));
                const float over = ringBorderOverhang(it);
                nvgArc(vg, c.x, c.y, rack::mm2px(ringRadiusMM(it)), nvgAngle(0.f) - over, nvgAngle(1.f) + over, NVG_CW);
                nvgLineCap(vg, NVG_BUTT);
                nvgStrokeWidth(vg, rack::mm2px(kRingLineMM) + 2.f * border);
            } else if (it.kind == Kind::Light) {
                const rack::math::Vec c = rack::mm2px(rack::math::Vec(it.x, it.y));
                nvgCircle(vg, c.x, c.y, rack::mm2px(std::min(it.w, it.h) * 0.5f) + border * 0.5f);
                nvgStrokeWidth(vg, border);
            } else {
                // A display's, centred on its edges, as a frame's outline is, over black filling it to its middle
                const rack::math::Vec at = rack::mm2px(rack::math::Vec(it.left(), it.top()));
                nvgRoundedRect(vg, at.x, at.y, rack::mm2px(it.w), rack::mm2px(it.h), rack::mm2px(kFrameRadiusMM));
                if (inPass(pass, PrintPass::Under)) {
                    nvgFillColor(vg, nvgRGB(0, 0, 0));
                    nvgFill(vg);
                }
                nvgStrokeWidth(vg, rack::mm2px(kOutlineMM));
            }
            if (inPass(pass, strokePass)) {
                nvgStrokeColor(vg, print);
                nvgStroke(vg);
            }
            if (it.kind == Kind::Ring && inPass(pass, PrintPass::Over)) {
                // Black in the strip's own shape, the track's (KnobRing), so the ring is a dark slot while its light
                // layer draws nothing, as while its module is bypassed (Bypass in docs/design.md)
                const rack::math::Vec c = rack::mm2px(ringCentre(it));
                nvgBeginPath(vg);
                nvgArc(vg, c.x, c.y, rack::mm2px(ringRadiusMM(it)), nvgAngle(0.f), nvgAngle(1.f), NVG_CW);
                nvgStrokeColor(vg, nvgRGB(0, 0, 0));
                nvgStrokeWidth(vg, rack::mm2px(kRingLineMM));
                nvgStroke(vg);
            }
        }
    }

    namespace {
        // Band `band` of arch `arch`'s alone, without the bands inside it: the outermost's from `area`'s edges
        void archBandPath(NVGcontext* vg, const hi::ui::ArchShape& arch, int band, rack::math::Rect area) {
            nvgBeginPath(vg);
            if (band == 0) nvgRect(vg, area.pos.x, area.pos.y, area.size.x, area.size.y);
            else nvgEllipse(vg, arch.centreX, arch.centreY, arch.radii[band - 1] * arch.stretch, arch.radii[band - 1]);
            if (band + 1 < hi::ui::kArchBands) {
                nvgEllipse(vg, arch.centreX, arch.centreY, arch.radii[band] * arch.stretch, arch.radii[band]);
                nvgPathWinding(vg, NVG_HOLE);
            }
        }
    }

    void drawArch(NVGcontext* vg, const hi::ui::Paint& paint, SetPlace set) {
        const hi::ui::ArchShape arch = archOf(set);
        for (int band = 1; band < hi::ui::kArchBands; ++band) {
            nvgBeginPath(vg);
            nvgEllipse(vg, arch.centreX, arch.centreY, arch.radii[band - 1] * arch.stretch, arch.radii[band - 1]);
            nvgFillColor(vg, colorOf(paint.at(band)));
            nvgFill(vg);
        }
    }

    namespace {
        // A rectangle `area` in `color`, with no edge smoothing, so none of it falls past its edges
        void fillArea(NVGcontext* vg, rack::math::Rect area, NVGcolor color) {
            nvgShapeAntiAlias(vg, 0);
            nvgBeginPath(vg);
            nvgRect(vg, area.pos.x, area.pos.y, area.size.x, area.size.y);
            nvgFillColor(vg, color);
            nvgFill(vg);
            nvgShapeAntiAlias(vg, 1);
        }

        // BandedPrint's drawing, its one child, which draws its LayoutDrawing's banded print by the framebuffer it draws
        // into (BandedPrint)
        struct BandedPrintDrawing : rack::widget::Widget {
            LayoutDrawing* drawing;
            BandedPrint* print;
            BandedPrintDrawing(LayoutDrawing* drawing, BandedPrint* print) : drawing(drawing), print(print) {}
            void draw(const DrawArgs& args) override {
                const hi::ui::PanelLook look = panelLook(drawing->pick());
                if (!bandedPrint(look)) return;
                NVGcontext* vg = args.vg;
                const rack::math::Rect area(rack::math::Vec(), box.size);
                const NVGcolor white = nvgRGB(0xFF, 0xFF, 0xFF);
                if (print->rendering) {
                    // Its own framebuffer, clear before it: the print, then the bands over it alone
                    drawing->drawPass(args, PrintPass::Banded, &white);
                    nvgGlobalCompositeOperation(vg, NVG_ATOP);
                    fillArea(vg, area, colorOf(look.silkscreen.at(0)));
                    drawArch(vg, look.silkscreen, setPlaceOf(drawing));
                    nvgGlobalCompositeOperation(vg, NVG_SOURCE_OVER);
                } else if (args.fb) {
                    // Another framebuffer, opaque over the panel: its alpha as the print's mask, then opaque again
                    const hi::ui::ArchShape arch = archOf(setPlaceOf(drawing));
                    nvgGlobalCompositeBlendFuncSeparate(vg, NVG_ZERO, NVG_ONE, NVG_ZERO, NVG_ZERO);
                    fillArea(vg, area, white);
                    nvgGlobalCompositeBlendFuncSeparate(vg, NVG_ZERO, NVG_ONE, NVG_ONE, NVG_ONE);
                    drawing->drawPass(args, PrintPass::Banded, &white);
                    nvgGlobalCompositeBlendFuncSeparate(vg, NVG_ZERO, NVG_ONE_MINUS_DST_ALPHA, NVG_ZERO, NVG_ONE);
                    fillArea(vg, area, white);
                    nvgGlobalCompositeBlendFuncSeparate(vg, NVG_DST_ALPHA, NVG_ONE, NVG_ZERO, NVG_ONE);
                    for (int band = 0; band < hi::ui::kArchBands; ++band) {
                        archBandPath(vg, arch, band, area);
                        nvgFillColor(vg, colorOf(look.silkscreen.at(band)));
                        nvgFill(vg);
                    }
                    nvgGlobalCompositeBlendFuncSeparate(vg, NVG_ZERO, NVG_ONE, NVG_ONE, NVG_ZERO);
                    fillArea(vg, area, white);
                    nvgGlobalCompositeOperation(vg, NVG_SOURCE_OVER);
                } else {
                    // The screen itself: each part in the band behind its middle
                    drawing->drawPass(args, PrintPass::Banded, nullptr);
                }
            }
        };
    }

    BandedPrint::BandedPrint(LayoutDrawing* drawing) {
        box.size = drawing->box.size;
        viewportMargin = rack::math::Vec(rack::app::RACK_GRID_WIDTH * 4.f, rack::app::RACK_GRID_WIDTH * 4.f);
        BandedPrintDrawing* child = new BandedPrintDrawing(drawing, this);
        child->box.size = box.size;
        addChild(child);
    }

    void BandedPrint::drawFramebuffer() {
        rendering = true;
        FramebufferWidget::drawFramebuffer();
        rendering = false;
    }

    LayoutDrawing::LayoutDrawing(const Table* table, rack::math::Vec panelSize, const hi::ui::ThemePick* module)
        : table(table), module(module), lastDrawn(drawnTheme(pick())), lastBuilder(themeBuilder) {
        box.size = panelSize;
        banded = new BandedPrint(this);
        banded->visible = bandedPrint(panelLook(pick()));
        addChild(banded);
    }

    void LayoutDrawing::step() {
        hi::ui::readUserThemesIfAsked();
        const DrawnTheme drawn = drawnTheme(pick());
        const SetPlace place = setPlaceOf(this);
        if (drawn != lastDrawn || themeBuilder != lastBuilder || place != lastPlace) {
            lastDrawn = drawn;
            lastBuilder = themeBuilder;
            lastPlace = place;
            banded->setDirty();
        }
        banded->visible = bandedPrint(panelLook(pick()));
        Widget::step();
    }

    void LayoutDrawing::draw(const DrawArgs& args) {
        if (!bandedPrint(panelLook(pick()))) {
            drawPass(args, PrintPass::All, nullptr);
            return;
        }
        drawPass(args, PrintPass::Under, nullptr);
        Widget::draw(args);
        drawPass(args, PrintPass::Over, nullptr);
    }

    void LayoutDrawing::drawPass(const DrawArgs& args, PrintPass pass, const NVGcolor* banded) {
        NVGcontext* vg = args.vg;
        const hi::ui::Theme pick = this->pick();
        const hi::ui::PanelLook look = panelLook(pick);
        const SetPlace set = setPlaceOf(this);
        const Table& t = *table;
        // A part's color: in the Banded pass `banded`, if any, and otherwise its paint over its band
        const auto color = [&](const hi::ui::Paint& paint, const Item& it) {
            return pass == PrintPass::Banded && banded ? *banded : colorOf(paint.at(bandOf(bandPlace(t, it), set)));
        };
        // Which pass a part in paint `paint` draws in: the banded print's, while it's the silkscreen's arch, or `solid`'s
        const auto passOf = [&](const hi::ui::Paint& paint, PrintPass solid) {
            return paint.isArch() && paint == look.silkscreen ? PrintPass::Banded : solid;
        };
        for (const Item& it : t) {
            if (it.kind != Kind::Frame) continue;
            const rack::math::Vec at = rack::mm2px(rack::math::Vec(it.left(), it.top()));
            nvgBeginPath(vg);
            nvgRoundedRect(vg, at.x, at.y, rack::mm2px(it.w), rack::mm2px(it.h), rack::mm2px(kFrameRadiusMM));
            // A fill in the panel's own arch is the panel's bands, which show through it
            const hi::ui::Paint fill = frameFill(it, pick);
            if (!(fill.isArch() && fill == look.panel) && inPass(pass, passOf(fill, PrintPass::Under))) {
                nvgFillColor(vg, color(fill, it));
                nvgFill(vg);
            }
            if (inPass(pass, passOf(look.silkscreen, PrintPass::Under))) {
                nvgStrokeColor(vg, color(look.silkscreen, it));
                nvgStrokeWidth(vg, rack::mm2px(kOutlineMM));
                nvgStroke(vg);
            }
        }
        // A divider in one color goes over the banded print, which an output strip it's on may be
        for (const Item& it : t) {
            if (it.kind != Kind::Divider) continue;
            const hi::ui::Paint paint = printPaint(t, it, pick);
            if (!inPass(pass, passOf(paint, PrintPass::Over))) continue;
            const rack::math::Vec at = rack::mm2px(rack::math::Vec(it.left(), it.top()));
            nvgBeginPath(vg);
            nvgRect(vg, at.x, at.y, rack::mm2px(it.w), rack::mm2px(it.h));
            nvgFillColor(vg, color(paint, it));
            nvgFill(vg);
        }
        drawBorders(vg, t, pick, set, pass, banded);
        if (!inPass(pass, PrintPass::Over)) return;
        if (!artLoaded) {
            for (const Item& it : t)
                if (it.kind == Kind::Art) art.push_back(rack::window::Svg::load(rack::asset::plugin(pluginInstance, it.text)));
            artLoaded = true;
        }
        size_t next = 0;
        for (const Item& it : t) {
            if (it.kind != Kind::Art) continue;
            const std::shared_ptr<rack::window::Svg>& svg = art[next++];
            if (!svg || !svg->handle || svg->handle->width <= 0.f || svg->handle->height <= 0.f) continue;
            // Recoloured at each draw, on the UI thread, since Rack's cache shares the parsed SVG among the panels
            recolorArt(svg->handle, it, color(look.silkscreen, it));
            const rack::math::Vec at = rack::mm2px(rack::math::Vec(it.left(), it.top()));
            nvgSave(vg);
            nvgTranslate(vg, at.x, at.y);
            nvgScale(vg, rack::mm2px(it.w) / svg->handle->width, rack::mm2px(it.h) / svg->handle->height);
            rack::window::svgDraw(vg, svg->handle);
            nvgRestore(vg);
        }
        // Loaded at each draw, as Rack's window/Window.hpp asks, since a font isn't kept across frames
        std::shared_ptr<rack::window::Font> font = APP->window->loadFont(rack::asset::system(kLabelFontFile));
        if (!font) return;
        nvgFontFaceId(vg, font->handle);
        nvgTextAlign(vg, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
        for (const Item& it : t) {
            if (it.kind != Kind::Label) continue;
            nvgFillColor(vg, color(printPaint(t, it, pick), it));
            nvgFontSize(vg, it.textPx);
            const rack::math::Vec at = rack::mm2px(rack::math::Vec(it.x, it.y));
            nvgText(vg, at.x, at.y, it.text.c_str(), nullptr);
        }
    }

    DisplayBackground::DisplayBackground(const Item& display, std::function<hi::ui::LitColor(int band)> color)
        : color(std::move(color)), place(spanPlace(display)) {
        box.size = rack::mm2px(rack::math::Vec(display.w, display.h));
        box.pos = rack::mm2px(rack::math::Vec(display.left(), display.top()));
    }

    void DisplayBackground::drawLayer(const DrawArgs& args, int layer) {
        if (layer == 1 && color) drawDisplayBackground(args.vg, box.size, color(bandOf(place, this)));
        Widget::drawLayer(args, layer);
    }

    LitDivider::LitDivider(const Item& at, const BandPlace& place, std::function<hi::ui::LitColor(int band)> color)
        : color(std::move(color)), place(place) {
        box.size = rack::mm2px(rack::math::Vec(at.w, at.h));
        box.pos = rack::mm2px(rack::math::Vec(at.left(), at.top()));
    }

    void LitDivider::drawLayer(const DrawArgs& args, int layer) {
        if (layer == 1 && color) {
            nvgBeginPath(args.vg);
            nvgRect(args.vg, 0.f, 0.f, box.size.x, box.size.y);
            nvgFillColor(args.vg, arrowColor(color(bandOf(place, this)), kRestArrowLevel));
            nvgFill(args.vg);
        }
        Widget::drawLayer(args, layer);
    }

    MenuBox::MenuBox(const Item& at, const BandPlace& place, float padXmm) : textPx(at.textPx), padXmm(padXmm), place(place) {
        box.size = rack::mm2px(rack::math::Vec(at.w, at.h));
        box.pos = rack::mm2px(rack::math::Vec(at.left(), at.top()));
    }

    void MenuBox::drawLayer(const DrawArgs& args, int layer) {
        if (layer == 1 && value && setUpLitText(args.vg, textPx, litColor(), NVG_ALIGN_CENTER | NVG_ALIGN_BASELINE)) {
            const std::string text = fittedText(args.vg, drawableText(value()), box.size.x - 2.f * rack::mm2px(padXmm));
            nvgText(args.vg, box.size.x * 0.5f, capsCentredBaseline(box.size.y * 0.5f, textPx), text.c_str(), nullptr);
        }
        Widget::drawLayer(args, layer);
    }

    void MenuBox::onButton(const ButtonEvent& e) {
        if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT && openMenu) {
            openMenu();
            e.consume(this);
            return;
        }
        Widget::onButton(e);
    }

    ArrowButton::ArrowButton(const Item& at, const BandPlace& place) : direction(at.id), place(place) {
        box.size = rack::mm2px(rack::math::Vec(at.w, at.h));
        box.pos = rack::mm2px(rack::math::Vec(at.left(), at.top()));
    }

    ArrowButton::~ArrowButton() { removeTooltip(); }

    // Lit on the light layer, as its box's text is, so it stays bright as the room dims
    void ArrowButton::drawLayer(const DrawArgs& args, int layer) {
        if (layer == 1) drawArrow(args.vg, box.size, direction, arrowColor(litColor(), level()));
        Widget::drawLayer(args, layer);
    }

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
