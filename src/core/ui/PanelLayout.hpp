#pragma once
/*
 * PanelLayout.hpp — a module's panel as one table: every screw, control, knob ring, readout, name box, menu box and its
 * arrows, label, section and divider, by its centre and size in mm, which the module's widget places its widgets from
 * and draws its sections, dividers, arrows and labels from, and which the module harness checks without a window. A free
 * function of the module builds its table. Labels are drawn in code in light Share Tech Mono capitals, since Rack draws
 * no SVG text, on each section's dark fill or the panel's plain background, and each label's box holds its text as
 * Rack draws it at a zoom times pixel ratio from 0.75 to 2.
 */
#include "../../plugin.hpp"
#include <functional>
#include <string>
#include <vector>
namespace hi { namespace ui { namespace layout {
    // The sizes in mm of Rack's components, from Rack 2.6.6's res/ComponentLibrary SVGs at its 75 px per inch
    // (SVG_DPI in the SDK's window/Svg.hpp), https://github.com/VCVRack/Rack/tree/v2.6.6/res/ComponentLibrary.
    const float kTrimpotMM = 6.05f;
    const float kJackMM = 8.03f;               // PJ301M
    const float kSmallLightMM = 2.f;           // SmallLight
    const float kScrewMM = 5.08f;              // a screw fills one HP, RACK_GRID_WIDTH
    const float kHpMM = 5.08f;                 // https://vcvrack.com/manual/Panel
    const float kPanelHeightMM = 128.5f;

    // Millimetres from Rack's pixels, at its 75 px per inch.
    inline float pxToMM(float px) { return px * 25.4f / 75.f; }

    enum class Kind { Screw, Frame, Divider, Ring, Param, Input, Output, Light, Readout, NameBox, MenuBox, Arrow, Label };

    // One thing on the panel: its centre and size in mm, and the frame it sits in. A Divider is a thin line across a
    // section, between two of its rows. A Ring is the extent a knob's ring draws in, around its knob (knobRing). A
    // MenuBox is a black box showing a value, which a click opens a menu from, and an Arrow a triangle beside one,
    // pointing left or right. Every label is in capitals.
    struct Item {
        Kind kind;
        int id = -1;                 // a param's, input's, output's or light's id, the param of a ring's knob, a
                                     // readout's or name box's channel, a menu box's place in its strip, an arrow's
                                     // direction (kArrowLeft or kArrowRight), or a screw's number
        float x = 0.f, y = 0.f;      // centre
        float w = 0.f, h = 0.f;      // size
        std::string text;            // a label's, a name box's first name, or a readout's or menu box's widest reading
        float textPx = 0.f;          // a label's, readout's, name box's or menu box's font size, as nanovg takes it
        bool black = false;          // a frame filled black, as the outputs' strip is, rather than dark grey
        int frame = -1;              // the table index of the frame it sits in, or -1 for a screw, a frame or a label on
                                     // the panel's background
        int box = -1;                // an arrow's menu box, by the box's place in its strip, as the box's id gives it
        float left() const { return x - w * 0.5f; }
        float right() const { return x + w * 0.5f; }
        float top() const { return y - h * 0.5f; }
        float bottom() const { return y + h * 0.5f; }
    };
    using Table = std::vector<Item>;
    enum { kArrowLeft, kArrowRight };

    // The labels', readouts' and names' font, which Rack 2.6.6 ships,
    // https://github.com/VCVRack/Rack/tree/v2.6.6/res/fonts.
    const char* const kLabelFontFile = "res/fonts/ShareTechMono-Regular.ttf";

    // A line's height in mm at `px`: nanovg sizes a font so its ascent to descent is `px` (stbtt_ScaleForPixelHeight in
    // the SDK's dep/include/fontstash.h).
    float textHeightMM(float px);
    // The middle of a line's capitals at `px`, in mm below the line's top, so a label of capitals can be centred by
    // them rather than by its line, which reaches lower for the descenders.
    float capitalsMiddleMM(float px);
    // The font size in mm an SVG gives text that Rack draws at `px`: the font's em, 1000 of the units a line spans,
    // where nanovg's size spans all of them.
    float svgFontSizeMM(float px);
    // The widest that UTF-8 `text` at `px` draws in Rack, in mm, at a zoom times pixel ratio from 0.75 to 2, with a
    // pixel ratio of 1, 1.25, 1.5 or 2. Rack applies the pixel ratio twice, through nvgBeginFrame's device pixel ratio
    // and an nvgScale (libRack's Window::step), so fontstash draws a font at its size times the zoom times the pixel
    // ratio, quantized to hundredths (nanovg's nvg__getFontScale), times the pixel ratio, and rounds each glyph's advance
    // to whole pixels there (fontstash.h's fons__getQuad). So a label draws up to about 0.2 mm a glyph wider than its
    // advances' sum at 7 px. Share Tech Mono has no kerning that widens text.
    float textWidthMM(const std::string& text, float px);

    // `text` as the labels' font draws it: Share Tech Mono has no ♭, ♯ or ā, which a few of the Scale menu's preset
    // names use, so they read b, # and a.
    std::string drawableText(std::string text);
    // `text` cut short with "…" so it draws within `widthPx` at the font and size `vg` is set to, whole UTF-8 characters
    // at a time, or as it is when it fits.
    std::string fittedText(NVGcontext* vg, const std::string& text, float widthPx);

    // The panel's colours: the sections' dark grey, which the Dark theme's background matches, and the light text of
    // every name, readout and label in a section.
    NVGcolor sectionGrey();
    NVGcolor lightText();
    // The sections' faint outline, its thickness in mm and its black's opacity, and the dividers' light's opacity, which
    // the layout export draws too, and a greyed arrow's light's opacity.
    const float kOutlineMM = 0.3f, kOutlineAlpha = 110.f / 255.f, kDividerAlpha = 0.45f, kGreyedArrowAlpha = 0.3f;
    // A name box, readout or menu box: a black box of `size` px with rounded corners, which its text is centred on.
    void drawTextBox(NVGcontext* vg, rack::math::Vec size);
    // An arrow of `size` px pointing left or right (kArrowLeft or kArrowRight), a triangle in the light text, its
    // point at the middle of the side it points to, greyed to kGreyedArrowAlpha's light if `greyed`.
    void drawArrow(NVGcontext* vg, rack::math::Vec size, int direction, bool greyed = false);

    // A knob's ring, as MindMeld MixMaster's pan knob shows one (Knob rings in docs/design.md): dots along the knob's
    // travel just outside it, a light grey arc over them from the knob's zero to its setting, and an orange arc from
    // the setting on to where CV moves it. Its sizes are MixMaster's proportions around a Trimpot, with the line and
    // the dots kept wide enough to see at Rack's 100% zoom, about 1.3 px.
    const float kRingGapMM = 0.4f;             // the knob's edge to the arcs' inner edge
    const float kRingLineMM = 0.45f;           // the arcs' width and the dots' diameter
    const int kRingDots = 19;                  // a dot every 15° of the knob's travel, as MixMaster spaces them
    const float kRingTravel = 0.75f * (float)M_PI;   // either side of the top, Rack's Trimpot's minAngle and maxAngle
    // The ring of the knob `knob`, which it's drawn around: its extent, as wide as the ring, from the arcs' top to the
    // dots at the travel's ends, which sit above the knob's foot, so the ring takes no room below the knob.
    Item knobRing(const Item& knob);
    // The centre of a ring's dots and arcs in mm, its knob's, and the radius of their middle line.
    rack::math::Vec ringCentre(const Item& ring);
    float ringRadiusMM(const Item& ring);
    // The angle of a scaled position along a knob's travel, 0 at the left end to 1 at the right, in radians clockwise
    // from the top.
    float ringAngle(float scaled);
    // The ring's colours: its dots' grey, its setting arc's light grey, and its CV arc's orange, the logo's #EF7F22.
    NVGcolor ringDotGrey();
    NVGcolor ringSettingGrey();
    NVGcolor ringCvOrange();

    // A knob's ring, drawn in its table item (knobRing) under the knob: the dots, the setting's arc from the knob's
    // zero, the middle for a knob whose range is centred on 0 and the left end for the rest, and the CV arc, drawn only
    // while CV moves the knob. Each arc is by scaled position along the knob's travel, 0 to 1.
    struct KnobRing : rack::widget::TransparentWidget {
        struct Arc {
            float from = 0.f, to = 0.f;
            bool empty() const { return from == to; }
        };
        rack::engine::ParamQuantity* quantity = nullptr;   // the knob's, none in the module browser
        std::function<float(float)> cvMoves;              // where CV moves the knob, from its scaled setting, which
                                                          // it gives back while no CV moves it; unset, no CV arc
        KnobRing(const Item& ring);
        // The knob's zero: 0 for a knob whose range doesn't span 0, its 0's place for one that does
        float zero() const;
        Arc settingArc() const;
        Arc cvArc() const;
        void draw(const DrawArgs& args) override;
    };

    // The panel's theme, which the Panel section picks: Dark, a plain background of the sections' dark grey, Orange,
    // the logo's, or Auto, which follows Rack's dark panel setting.
    enum class Theme { Dark, Orange, Auto };
    // The theme a panel shows for `theme`: Auto shows Dark while Rack's settings::preferDarkPanels is on and Orange
    // while it's off, read at each call, so a panel that asks each frame follows a change of it at once, as Rack's
    // ThemedSvgPanel does (the SDK's app/SvgPanel.hpp).
    Theme shownTheme(Theme theme);
    // The colour of label `label` in `theme`: black for one on the panel's background while it shows Orange, such as
    // the title, and the light text on the Dark background and in every section, which stays dark.
    NVGcolor labelColor(const Item& label, Theme theme);

    // How a panel looks, which the Panel section chooses: the widget's own, never saved.
    struct Look {
        Theme theme = Theme::Orange;
    };

    // Draws a table's sections, dividers and labels over the panel's background and under its controls: each frame
    // filled dark grey, or black for the outputs' strip, the inverted background Rack's panel guide asks for behind
    // output ports (https://vcvrack.com/manual/Panel), with a faint black outline; dividers light, and labels in their
    // theme's colour (labelColor). Each arrow is an ArrowButton, which draws itself.
    struct LayoutDrawing : rack::widget::TransparentWidget {
        const Table* table = nullptr;
        const Look* look = nullptr;    // the panel's look, whose theme colours its labels
        LayoutDrawing(const Table* table, rack::math::Vec panelSize, const Look* look);
        void draw(const DrawArgs& args) override;
    };

    // A menu box: what `value` returns each frame, as the labels' font draws it, centred in the light text on a black
    // box filling its table item, cut short with "…" when it's wider than the box less its padding, `padXmm` each
    // side, and a left click on it calls `openMenu`, if set, which opens the box's menu, as Rack's own displays open
    // theirs. Its other clicks go on to the module, so a right click opens the module's menu.
    struct MenuBox : rack::widget::Widget {
        float textPx = 9.f;
        float padXmm = 0.f;
        std::function<std::string()> value;
        std::function<void()> openMenu;
        MenuBox(const Item& at, float padXmm);
        void draw(const DrawArgs& args) override;
        void onButton(const ButtonEvent& e) override;
    };

    // An arrow beside a menu box, filling its table item, whose left click calls `stepBox`, if set, which steps its box's
    // choice the arrow's way (Strip arrows in docs/design.md). While `enabled` returns false, when its box has nothing
    // to step to, it's drawn greyed, a click does nothing, and hovering it shows `reason` as its tooltip, as Rack shows a
    // knob's, so a control that makes no sense at that moment says why. A left click never reaches the module, so it
    // never drags it, and its other clicks go on to the module, as a menu box's do.
    struct ArrowButton : rack::widget::Widget {
        int direction = kArrowLeft;
        std::function<bool()> enabled;            // empty: always enabled
        std::function<std::string()> reason;      // why it's greyed, its tooltip while it is
        std::function<void()> stepBox;            // empty: does nothing, as in the module browser
        explicit ArrowButton(const Item& at);
        ~ArrowButton() override;
        bool isEnabled() const { return !enabled || enabled(); }
        // The way its click steps its box's choice: 1 for ▶, the next, and -1 for ◀, the previous.
        int stepDirection() const { return direction == kArrowRight ? 1 : -1; }
        void draw(const DrawArgs& args) override;
        void step() override;
        void onButton(const ButtonEvent& e) override;
        void onHover(const HoverEvent& e) override;
        void onEnter(const EnterEvent& e) override;
        void onLeave(const LeaveEvent& e) override;
    private:
        bool hovered = false;
        rack::ui::Tooltip* tooltip = nullptr;     // shown while hovered and greyed
        void removeTooltip();
    };
}}} // namespace hi::ui::layout
