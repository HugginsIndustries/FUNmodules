#include "PanelLayout.hpp"
#include "../PanelScrews.hpp"
#include "../PanelSets.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <map>
namespace hi { namespace ui { namespace layout {
    namespace {
        // Share Tech Mono's metrics in its own units, as nanovg reads them: its em, which an SVG's font size spans, its
        // hhea ascent and descent, which nanovg's font size spans, its OS/2 cap height, and its glyphs' advances, every one of its ASCII glyphs, the cent sign and the middle dot the
        // same, and its widest, which stands in for any other glyph. Read with fontTools from the file Rack 2.6.6 ships,
        // Version 1.003, https://github.com/VCVRack/Rack/tree/v2.6.6/res/fonts. They're constants, so textWidthMM gives
        // a label's width without a window, as the module harness checks it.
        const int kUnitsPerEm = 1000, kAscent = 885, kDescent = -242, kCapHeight = 700;
        const int kAdvance = 540, kWidestAdvance = 1080;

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
        switch (shown) {
            case hi::ui::Theme::Dark: return sectionGrey();
            case hi::ui::Theme::Black: return nvgRGB(0, 0, 0);
            default: return nvgRGB(0xEF, 0x7F, 0x22);
        }
    }

    // Bogaudio's colours are sampled from screenshots of its PolyCon16 in Rack, in its Light, Dark and Dark low contrast
    // themes, each named by the theme and the part it's sampled from
    const Swatch kSwatches[] = {
        {"Today", "Faint", "black at 43%", 0x000000, true},
        {"Today", "Orange", "#EF7F22", 0xEF7F22, false},
        {"Today", "Dark grey", "#303032", 0x303032, false},
        {"Today", "Black", "#000000", 0x000000, false},
        {"Today", "Light text", "#F2F2F2", 0xF2F2F2, false},
        {"Today", "White", "#FFFFFF", 0xFFFFFF, false},
        {"Bogaudio", "#FAFAFA", "Light input box", 0xFAFAFA, false},
        {"Bogaudio", "#F0F0F0", "Light jack ring", 0xF0F0F0, false},
        {"Bogaudio", "#EEEEEE", "Light knob, Dark text", 0xEEEEEE, false},
        {"Bogaudio", "#DDDDDD", "Light panel, Dark output text", 0xDDDDDD, false},
        {"Bogaudio", "#CCCCCC", "Low contrast output text", 0xCCCCCC, false},
        {"Bogaudio", "#C0C0C0", "Dark jack ring", 0xC0C0C0, false},
        {"Bogaudio", "#BBBBBB", "Light output box, Low contrast knob and jack ring", 0xBBBBBB, false},
        {"Bogaudio", "#B3B3B3", "Low contrast text and input box", 0xB3B3B3, false},
        {"Bogaudio", "#AAAAAA", "Dark input box", 0xAAAAAA, false},
        {"Bogaudio", "#888888", "Dark knob, Low contrast output box", 0x888888, false},
        {"Bogaudio", "#666666", "Dark output box, Low contrast input text", 0x666666, false},
        {"Bogaudio", "#444444", "Dark knob's edge", 0x444444, false},
        {"Bogaudio", "#333333", "Light text and knob's edge, Low contrast panel", 0x333333, false},
        {"Bogaudio", "#222222", "Dark input text, every jack's hole", 0x222222, false},
        {"Bogaudio", "#111111", "Dark panel", 0x111111, false}};
    const int kSwatchCount = (int)(sizeof(kSwatches) / sizeof(kSwatches[0]));
    int partPicks[kPartCount] = {kFromTheme, kFromTheme, kFromTheme, kFromTheme, kFromTheme, kFromTheme,
                                 kFromTheme, kFromTheme, kFromTheme, kFromTheme, kFromTheme, kFromTheme,
                                 kFromTheme, kFromTheme, kFromTheme, kFromTheme, kFromTheme};
    OutlineWidth outlineWidth = OutlineWidth::Today;
    ScrewLook screwLook = ScrewLook::Black;
    JackLook jackLook = JackLook::FollowRack;

    const char* partName(Part part) {
        static const char* const names[kPartCount] = {"Background", "Section fill", "Input fill", "Output fill",
                                                      "Section outline", "Input outline", "Output outline", "Section labels",
                                                      "Input labels", "Output labels", "Title", "Marks", "Logo background",
                                                      "Logo letters", "Ring track", "Display boxes", "Strip arrows"};
        return names[(int)part];
    }
    bool partTakes(Part part, int swatch) {
        return !kSwatches[swatch].faint || part == Part::SectionOutline || part == Part::InputOutline || part == Part::OutputOutline;
    }
    NVGcolor swatchColor(int swatch) {
        const Swatch& s = kSwatches[swatch];
        return s.faint ? nvgRGBAf(0.f, 0.f, 0.f, kOutlineAlpha) : nvgRGB(s.rgb >> 16 & 0xFF, s.rgb >> 8 & 0xFF, s.rgb & 0xFF);
    }
    NVGcolor partColor(Part part, NVGcolor fromTheme) {
        const int pick = partPicks[(int)part];
        return pick == kFromTheme ? fromTheme : swatchColor(pick);
    }
    float outlineMM() { return outlineWidth == OutlineWidth::Thin ? kThinOutlineMM : kOutlineMM; }
    bool darkJacks() { return jackLook == JackLook::FollowRack ? rack::settings::preferDarkPanels : jackLook == JackLook::Dark; }

    namespace {
        // A set's picks: each part's colour in Part's order, as 0xRRGGBB, kFaint for the faint outline or kTheme for the
        // panel's theme's, and its outlines, screws and jacks
        const unsigned kFaint = 0x1000000u, kTheme = 0x2000000u;
        struct SetPicks {
            unsigned colors[kPartCount];
            OutlineWidth width;
            ScrewLook screws;
            JackLook jacks;
        };
        // Today's sets draw every panel as its theme draws it, but for its background and its title and marks. Bogaudio's
        // put the sections on its panel's colour, since its knobs sit on the panel, marked by a thin line in its output
        // box's grey, the input strips in its input box and the output strips in its output box, unlined, as its boxes
        // are, each with its labels in that box's text, and the title, the marks and the strip's arrows in its text. The
        // rings' track takes the light panel's text, the colour of its knobs' scale arcs, and black on the dark panels,
        // whose light arcs would wash the lit strip out. The display boxes stay black, the screws are its own and the
        // jacks its light ones. Every set draws the logo in its own colours, its background black and its letters orange.
        SetPicks setPicks(ThemeSet set) {
            const unsigned F = kFaint, T = kTheme, K = 0x000000, G = 0x303032, L = 0xF2F2F2, O = 0xEF7F22;
            switch (set) {
                case ThemeSet::Orange:
                    return {{0xEF7F22, G, G, K, F, F, F, L, L, L, K, K, K, O, K, K, L}, OutlineWidth::Today, ScrewLook::Black,
                            JackLook::FollowRack};
                case ThemeSet::Dark:
                    return {{G, G, G, K, F, F, F, L, L, L, O, O, K, O, K, K, L}, OutlineWidth::Today, ScrewLook::Black,
                            JackLook::FollowRack};
                case ThemeSet::Black:
                    return {{K, G, G, K, F, F, F, L, L, L, O, O, K, O, K, K, L}, OutlineWidth::Today, ScrewLook::Black,
                            JackLook::FollowRack};
                case ThemeSet::BogaudioLight:
                    return {{0xDDDDDD, 0xDDDDDD, 0xFAFAFA, 0xBBBBBB, 0xBBBBBB, 0xFAFAFA, 0xBBBBBB, 0x333333, 0x333333, 0x333333,
                             0x333333, 0x333333, K, O, 0x333333, K, 0x333333},
                            OutlineWidth::Thin, ScrewLook::Silver, JackLook::Light};
                case ThemeSet::BogaudioDark:
                    return {{0x111111, 0x111111, 0xAAAAAA, 0x666666, 0x666666, 0xAAAAAA, 0x666666, 0xEEEEEE, 0x222222, 0xDDDDDD,
                             0xEEEEEE, 0xEEEEEE, K, O, K, K, 0xEEEEEE},
                            OutlineWidth::Thin, ScrewLook::Black, JackLook::Light};
                case ThemeSet::BogaudioLowContrast:
                    return {{0x333333, 0x333333, 0xB3B3B3, 0x888888, 0x888888, 0xB3B3B3, 0x888888, 0xB3B3B3, 0x666666, 0xCCCCCC,
                             0xB3B3B3, 0xB3B3B3, K, O, K, K, 0xB3B3B3},
                            OutlineWidth::Thin, ScrewLook::Black, JackLook::Light};
                default:
                    return {{T, T, T, T, T, T, T, T, T, T, T, T, T, T, T, T, T}, OutlineWidth::Today, ScrewLook::Black,
                            JackLook::FollowRack};
            }
        }
        // The swatch of a set's colour, by its place in kSwatches
        int swatchOf(unsigned color) {
            if (color == kTheme) return kFromTheme;
            for (int s = 0; s < kSwatchCount; ++s)
                if (color == kFaint ? kSwatches[s].faint : (!kSwatches[s].faint && kSwatches[s].rgb == color)) return s;
            return kFromTheme;
        }
        // The pick of part `first`'s kind, in FrameKind's order from `first`, for a frame of kind `kind`
        Part kindPart(Part first, FrameKind kind) { return (Part)((int)first + (int)kind); }
        // The labels' colour in frame `frame` of table `t`
        NVGcolor frameLabels(const Table& t, int frame) {
            return partColor(kindPart(Part::SectionLabels, t[(size_t)frame].frameKind), lightText());
        }
    }

    const char* themeSetName(ThemeSet set) {
        switch (set) {
            case ThemeSet::Orange: return "Today's Orange";
            case ThemeSet::Dark: return "Today's Dark";
            case ThemeSet::Black: return "Today's Black";
            case ThemeSet::BogaudioLight: return "Bogaudio Light";
            case ThemeSet::BogaudioDark: return "Bogaudio Dark";
            case ThemeSet::BogaudioLowContrast: return "Bogaudio Dark low contrast";
            default: return "Panel theme";
        }
    }
    void loadThemeSet(ThemeSet set) {
        const SetPicks picks = setPicks(set);
        for (int p = 0; p < kPartCount; ++p) partPicks[p] = swatchOf(picks.colors[p]);
        outlineWidth = picks.width;
        screwLook = picks.screws;
        jackLook = picks.jacks;
    }
    bool showsThemeSet(ThemeSet set) {
        const SetPicks picks = setPicks(set);
        for (int p = 0; p < kPartCount; ++p)
            if (partPicks[p] != swatchOf(picks.colors[p])) return false;
        return outlineWidth == picks.width && screwLook == picks.screws && jackLook == picks.jacks;
    }

    NVGcolor panelColor(hi::ui::Theme pick) { return partColor(Part::Background, themeColor(shownTheme(pick))); }
    NVGcolor frameFill(const Item& frame) {
        return partColor(kindPart(Part::SectionFill, frame.frameKind), frame.frameKind == FrameKind::Outputs ? nvgRGB(0, 0, 0) : sectionGrey());
    }
    NVGcolor frameOutline(const Item& frame) {
        return partColor(kindPart(Part::SectionOutline, frame.frameKind), nvgRGBAf(0.f, 0.f, 0.f, kOutlineAlpha));
    }
    NVGcolor labelColor(const Table& t, const Item& label, hi::ui::Theme pick) {
        if (label.frame >= 0) return frameLabels(t, label.frame);
        return shownTheme(pick) == hi::ui::Theme::Orange ? nvgRGB(0, 0, 0) : lightText();
    }
    NVGcolor dividerColor(const Table& t, const Item& divider) {
        NVGcolor color = divider.frame >= 0 ? frameLabels(t, divider.frame) : lightText();
        color.a = kDividerAlpha;
        return color;
    }
    NVGcolor arrowColor(bool greyed) {
        NVGcolor color = partColor(Part::StripArrows, lightText());
        if (greyed) color.a = kGreyedArrowAlpha;
        return color;
    }
    NVGcolor artColor(const Item& art, hi::ui::Theme pick) {
        return partColor(art.id == kArtTitle ? Part::Title : Part::Marks,
                         shownTheme(pick) == hi::ui::Theme::Orange ? nvgRGB(0, 0, 0) : themeColor(hi::ui::Theme::Orange));
    }
    NVGcolor ringTrackColor() { return partColor(Part::RingTrack, nvgRGB(0, 0, 0)); }
    NVGcolor displayBoxColor() { return partColor(Part::DisplayFill, nvgRGB(0, 0, 0)); }

    NVGcolor artShapeColor(const Item& art, NVGcolor own, hi::ui::Theme pick) {
        if (art.id != kArtLogo) return artColor(art, pick);
        const int r = (int)std::lround(own.r * 255.f), g = (int)std::lround(own.g * 255.f), b = (int)std::lround(own.b * 255.f);
        if (r == 0 && g == 0 && b == 0) return partColor(Part::LogoBackground, own);
        if (r == 0xEF && g == 0x7F && b == 0x22) return partColor(Part::LogoLetters, own);
        return own;
    }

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

    void recolorArt(NSVGimage* image, const Item& art, hi::ui::Theme pick) {
        std::vector<NSVGpaint>& own = fileColors[image];
        if (own.empty())
            for (NSVGshape* shape = image->shapes; shape; shape = shape->next) {
                own.push_back(shape->fill);
                own.push_back(shape->stroke);
            }
        size_t at = 0;
        for (NSVGshape* shape = image->shapes; shape && at + 1 < own.size(); shape = shape->next, at += 2) {
            if (shape->fill.type == NSVG_PAINT_COLOR) shape->fill.color = packedColor(artShapeColor(art, unpackedColor(own[at].color), pick));
            if (shape->stroke.type == NSVG_PAINT_COLOR)
                shape->stroke.color = packedColor(artShapeColor(art, unpackedColor(own[at + 1].color), pick));
        }
    }

    std::string recoloredArtSvg(std::string svg, const Item& art, hi::ui::Theme pick) {
        for (size_t at = svg.find('#'); at != std::string::npos; at = svg.find('#', at + 1)) {
            if (at + 7 > svg.size()) break;
            bool hex = true;
            for (size_t i = at + 1; i < at + 7; ++i) hex = hex && std::isxdigit((unsigned char)svg[i]);
            if (!hex) continue;
            const unsigned rgb = (unsigned)std::strtoul(svg.substr(at + 1, 6).c_str(), nullptr, 16);
            svg.replace(at, 7, svgColor(artShapeColor(art, nvgRGB(rgb >> 16 & 0xFF, rgb >> 8 & 0xFF, rgb & 0xFF), pick)));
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

    PanelScrew::PanelScrew() : black(sw->svg), silver(rack::window::Svg::load(rack::asset::system("res/ComponentLibrary/ScrewSilver.svg"))) {}
    void PanelScrew::step() {
        const std::shared_ptr<rack::window::Svg>& shown = screwLook == ScrewLook::Silver ? silver : black;
        if (sw->svg != shown) setSvg(shown);
        ScrewBlack::step();
    }
    rack::widget::Widget* createScrew(const Item& screw) {
        return rack::createWidgetCentered<PanelScrew>(rack::mm2px(rack::math::Vec(screw.x, screw.y)));
    }
    void PanelJack::step() {
        // Skips ThemedSvgPort's step, which shows the jack Rack's dark panels setting gives
        const std::shared_ptr<rack::window::Svg>& shown = darkJacks() ? darkSvg : lightSvg;
        if (sw->svg != shown) rack::app::SvgPort::setSvg(shown);
        rack::app::SvgPort::step();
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
        nvgFillColor(args.vg, panelColor(pick()));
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
        nvgFillColor(vg, displayBoxColor());
        nvgFill(vg);
    }

    void drawArrow(NVGcontext* vg, rack::math::Vec size, int direction, bool greyed) {
        const bool left = direction == kArrowLeft;
        nvgBeginPath(vg);
        nvgMoveTo(vg, left ? size.x : 0.f, 0.f);
        nvgLineTo(vg, left ? 0.f : size.x, size.y * 0.5f);
        nvgLineTo(vg, left ? size.x : 0.f, size.y);
        nvgClosePath(vg);
        nvgFillColor(vg, arrowColor(greyed));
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

    void KnobRing::draw(const DrawArgs& args) { drawStripTrack(args.vg, strip(), nvgAngle(0.f), nvgAngle(1.f), ringTrackColor()); }

    void KnobRing::drawLayer(const DrawArgs& args, int layer) {
        if (layer == 1) {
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
            nvgFillColor(vg, frameFill(it));
            nvgFill(vg);
            nvgStrokeColor(vg, frameOutline(it));
            nvgStrokeWidth(vg, rack::mm2px(outlineMM()));
            nvgStroke(vg);
        }
        for (const Item& it : *table) {
            if (it.kind != Kind::Divider) continue;
            const rack::math::Vec at = rack::mm2px(rack::math::Vec(it.left(), it.top()));
            nvgBeginPath(vg);
            nvgRect(vg, at.x, at.y, rack::mm2px(it.w), rack::mm2px(it.h));
            nvgFillColor(vg, dividerColor(*table, it));
            nvgFill(vg);
        }
        if (!artLoaded) {
            for (const Item& it : *table)
                if (it.kind == Kind::Art) art.push_back(rack::window::Svg::load(rack::asset::plugin(pluginInstance, it.text)));
            artLoaded = true;
        }
        size_t next = 0;
        for (const Item& it : *table) {
            if (it.kind != Kind::Art) continue;
            const std::shared_ptr<rack::window::Svg>& svg = art[next++];
            if (!svg || !svg->handle || svg->handle->width <= 0.f || svg->handle->height <= 0.f) continue;
            // Recoloured at each draw, on the UI thread, since Rack's cache shares the parsed SVG among the panels
            recolorArt(svg->handle, it, pick());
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
        for (const Item& it : *table) {
            if (it.kind != Kind::Label) continue;
            nvgFillColor(vg, labelColor(*table, it, pick()));
            nvgFontSize(vg, it.textPx);
            const rack::math::Vec at = rack::mm2px(rack::math::Vec(it.x, it.y));
            nvgText(vg, at.x, at.y, it.text.c_str(), nullptr);
        }
    }

    MenuBox::MenuBox(const Item& at, float padXmm) : textPx(at.textPx), padXmm(padXmm) {
        box.size = rack::mm2px(rack::math::Vec(at.w, at.h));
        box.pos = rack::mm2px(rack::math::Vec(at.left(), at.top()));
    }

    void MenuBox::draw(const DrawArgs& args) { drawTextBox(args.vg, box.size); }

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
