#pragma once
/*
 * PanelLayout.hpp — a module's panel as one table: every screw, control, knob ring, readout, name box, menu box and its
 * arrows, label, section and divider, by its centre and size in mm, which the module's widget places its widgets from
 * and draws its sections, dividers, arrows and labels from, and which the module harness checks without a window. A free
 * function of the module builds its table. Labels are drawn in code in light Share Tech Mono capitals, since Rack draws
 * no SVG text, on each section's dark fill or the panel's plain background, and each label's box holds its text as
 * Rack draws it at a zoom times pixel ratio from 0.75 to 2. Every module's panel shares the theme it shows, from its
 * module's pick and the plugin's default (src/core/PanelTheme.hpp), its screws by its width (src/core/PanelScrews.hpp),
 * and a plain background in its theme, joined into one panel with the FUNmodules modules of its set
 * (src/core/PanelSets.hpp, ThemedPanel), with a margin of it down each side (kSideMarginMM). Its displays' text and its
 * knob rings are lit in the shared styles of LitDisplays.hpp.
 */
#include "../../plugin.hpp"
#include "LitDisplays.hpp"
#include "../PanelScrews.hpp"
#include "../PanelSets.hpp"
#include "../PanelTheme.hpp"
#include "../LightStrip.hpp"
#include "../LitColors.hpp"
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
    const float kPanelHeightMM = 128.5f;       // a 3U panel, as Rack's panel guide gives it, which the layout fits

    // The margin of the panel's plain background down each side of every module with controls, outside its sections'
    // frames, so the background shows all the way round them, as it does above and below (Side margins in
    // docs/design.md): 1 HP, which every control and section stays inside.
    const int kSideMarginHp = 1;
    const float kSideMarginMM = (float)kSideMarginHp * kHpMM;

    // Millimetres from Rack's pixels, at its 75 px per inch.
    inline float pxToMM(float px) { return px * 25.4f / 75.f; }

    // A rack row's height in mm, RACK_GRID_HEIGHT's 380 px, the height Rack gives every panel and ThemedPanel fills,
    // a little over kPanelHeightMM, since Rack rounds a panel up to whole grid cells.
    const float kRackRowMM = pxToMM(rack::app::RACK_GRID_HEIGHT);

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

    // A knob's ring, as MindMeld MixMaster's pan knob shows one (Knob rings in docs/design.md): a light strip along the
    // knob's travel just outside it, black where it's unlit, lit in its channel's color from the knob's zero to its
    // setting and in its channel's CV color on the stretch CV moves it (hi::ui::stripLights). Its sizes are MixMaster's
    // proportions around a Trimpot, with the strip kept thick enough to see at Rack's 100% zoom, about 1.3 px.
    const float kRingGapMM = 0.4f;             // the knob's edge to the strip's inner edge
    const float kRingLineMM = 0.45f;           // the strip's thickness
    const float kRingTravel = 0.75f * (float)M_PI;   // either side of the top, Rack's Trimpot's minAngle and maxAngle
    // The ring of the knob `knob`, which it's drawn around: its extent, as wide as the ring, from the strip's top to its
    // ends at the travel's ends, which sit above the knob's foot, so the ring takes no room below the knob.
    Item knobRing(const Item& knob);
    // The centre of a ring's strip in mm, its knob's, and the radius of its middle line.
    rack::math::Vec ringCentre(const Item& ring);
    float ringRadiusMM(const Item& ring);
    // The angle of a scaled position along a knob's travel, 0 at the left end to 1 at the right, in radians clockwise
    // from the top.
    float ringAngle(float scaled);

    // A knob's ring, drawn in its table item (knobRing) under the knob, as a Rack light is drawn: its strip's black in
    // draw, dimming with the panel, and its lit parts on the light layer, which stays bright as the room dims, with
    // their glow by Rack's Light bloom setting (hi::ui::layout::drawLitStrip). Its setting's arc runs from the knob's
    // zero, the middle for a knob whose range is centred on 0 and the left end for the rest, to its setting, and its CV
    // arc from the setting to where CV moves the knob, only while CV moves it, each by scaled position along the
    // knob's travel, 0 to 1; its lit parts follow from them and its channel's two colors.
    struct KnobRing : rack::widget::TransparentWidget {
        using Arc = hi::ui::StripArc;
        rack::engine::ParamQuantity* quantity = nullptr;   // the knob's, none in the module browser
        std::function<float(float)> cvMoves;              // where CV moves the knob, from its scaled setting, which
                                                          // it gives back while no CV moves it; unset, no CV arc
        const hi::ui::DisplayColors* colors = nullptr;    // its module's display colors, or a new module's in the
        int channel = 0;                                  // module browser, and its channel, counted from 0, whose
                                                          // color lights its setting's arc and CV color its CV arc;
                                                          // with none, both Orange
        KnobRing(const Item& ring);
        // The knob's zero: 0 for a knob whose range doesn't span 0, its 0's place for one that does
        float zero() const;
        Arc settingArc() const;
        Arc cvArc() const;
        hi::ui::LitColor litColor() const { return colors ? colors->channelColor(channel) : hi::ui::kDefaultColor; }
        hi::ui::LitColor cvLitColor() const { return colors ? colors->cvColor(channel) : hi::ui::kDefaultColor; }
        // Its lit parts (hi::ui::stripLights): its setting's light and its CV's, the setting's alone while its channel's
        // two colors are the same
        hi::ui::StripLights lights() const;
        void draw(const DrawArgs& args) override;
        void drawLayer(const DrawArgs& args, int layer) override;
    private:
        // Its strip in px, around its box's top middle
        hi::ui::layout::StripShape strip() const;
    };

    // The theme a panel shows for its module's pick `pick` (hi::ui::Theme), Orange or Dark: Default shows the plugin's
    // default (hi::ui::defaultTheme), and Auto, or a default of Auto, shows Dark while Rack's settings::preferDarkPanels
    // is on and Orange while it's off. Both are read at each call, so a panel that asks each frame follows a change of
    // either at once, as Rack's ThemedSvgPanel follows Rack's setting (the SDK's app/SvgPanel.hpp). UI thread only.
    hi::ui::Theme shownTheme(hi::ui::Theme pick);
    // The plain background's colour of a shown theme, as Panel theme in docs/design.md gives them: Orange, the logo's
    // #EF7F22, or Dark, the sections' dark grey, #303032.
    NVGcolor themeColor(hi::ui::Theme shown);
    // The colour of label `label` on a panel whose pick is `pick`: black for one on the panel's background while it
    // shows Orange, such as the title, and the light text on the Dark background and in every section, which stays dark.
    NVGcolor labelColor(const Item& label, hi::ui::Theme pick);

    // The screws at `places`, hi::ui::screwPlaces' or joinedScrewPlaces' (Panel screws and Joined panels in
    // docs/design.md), as table items numbered from 0 in their order, each one HP square, in the top or bottom HP of a
    // rack row, kRackRowMM, so each is centred 7.5 px from the panel's top or bottom edge, on the rows Rack's own panels
    // place theirs on, as VCV's module template does (https://vcvrack.com/manual/PluginDevelopmentTutorial).
    std::vector<Item> screwItems(const std::vector<hi::ui::ScrewPlace>& places);
    // Rack's black screw centred on table item `screw`, which ThemedPanel places every module's screws with.
    rack::widget::Widget* createScrew(const Item& screw);

    // Every module's panel: a plain background in its module's theme (themeColor), drawn straight with nanovg each frame
    // rather than through an SVG panel's framebuffer, as Rack 2.6.6's own Blank draws its panel
    // (https://github.com/VCVRack/Rack/blob/v2.6.6/src/core/Blank.cpp), so no texture grows with a wide panel at a high
    // zoom, with Rack's panel border round it and the module's screws, its children. It's `hp` HP wide and a rack row
    // tall, RACK_GRID_HEIGHT, as Rack's SvgPanel sizes a panel to whole grid cells, and follows its size, which a
    // resizable panel's widget sets, and its module's pick at each frame, so a change of the pick, the plugin's default
    // or Rack's dark panel setting shows at once.
    // - `module` is null in the module browser, where it shows Default, the plugin's default.
    // - Rack's module browser draws each module's preview once into a framebuffer and draws it again only when the zoom
    //   or Rack's dark panel setting changes (Rack 2.6.6's https://github.com/VCVRack/Rack/blob/v2.6.6/src/app/Browser.cpp),
    //   so when the theme shown changes, its step marks the framebuffer around it, if any, to draw again, and a preview
    //   follows a change of the plugin's default too.
    // - Its set is the FUNmodules modules side by side with its module in its row that join it into one panel, by
    //   `join`, its module's part in a set (hi::ui::panelSets, Joined panels in docs/design.md): it leaves out the
    //   border on a side where its set goes on, and shows the set's screws on its own HPs (hi::ui::joinedScrewPlaces).
    //   A panel with no module, in the module browser, or outside a rack, stands alone.
    // - Rack links each module to the one touching it on each side in its row, by its Module's leftExpander and
    //   rightExpander moduleId, which RackWidget::updateExpanders sets on the UI thread whenever a module is added,
    //   removed, moved, pasted or loaded, and never each frame (https://github.com/VCVRack/Rack/blob/v2.6.6/src/app/RackWidget.cpp).
    //   An undo of a module's change can bring back a stale link, so a linked module counts only while it touches.
    //   Each step reads its own module's two links and its width, and when they change, counts the change in a count all
    //   panels share. A panel walks its row along the links again only once that count has moved, and places its screws
    //   again only when its place in its set changes. Any change to a row changes some member's links or width, so every
    //   member follows it within a frame.
    // - Its draw cuts a joined side at the device pixel edge nearest it, where its neighbour's cuts too, so no seam
    //   shows between them at any zoom.
    struct ThemedPanel : rack::widget::Widget {
        const hi::ui::ThemePick* module;
        const hi::ui::PanelJoin join;           // its module's part in a set
        hi::ui::Theme lastShown;                // the theme shown at the last step
        int ownHp;                              // its width in whole HP
        int offsetHp = 0;                       // from its set's left edge to its own, in HP
        int setHp;                              // its set's width in HP, its own while it stands alone
        std::vector<rack::widget::Widget*> screws;   // its screws, among its children
        ThemedPanel(int hp, const hi::ui::ThemePick* module, hi::ui::PanelJoin join);
        hi::ui::Theme pick() const { return hi::ui::pickOf(module); }
        // Whether its set goes on past its left side, or its right, so it leaves out that side's border
        bool joinedLeft() const { return offsetHp > 0; }
        bool joinedRight() const { return offsetHp + ownHp < setHp; }
        void step() override;
        void draw(const DrawArgs& args) override;

    private:
        void followSet();
        void placeScrews();
        int64_t seenLeft = -2, seenRight = -2;  // its module's links at its last step, -2 before its first
        int seenHp = 0;                         // its width at its last step
        unsigned walkedAt = 0;                  // the shared count at its last walk of its row
    };

    // Draws a table's sections, dividers and labels over the panel's background and under its controls: each frame
    // filled dark grey, or black for the outputs' strip, the inverted background Rack's panel guide asks for behind
    // output ports (https://vcvrack.com/manual/Panel), with a faint black outline; dividers light, and labels in their
    // theme's colour (labelColor). Each arrow is an ArrowButton, which draws itself.
    struct LayoutDrawing : rack::widget::TransparentWidget {
        const Table* table = nullptr;
        const hi::ui::ThemePick* module = nullptr;   // whose pick's theme colours its labels; null in the module browser
        LayoutDrawing(const Table* table, rack::math::Vec panelSize, const hi::ui::ThemePick* module);
        hi::ui::Theme pick() const { return hi::ui::pickOf(module); }
        void draw(const DrawArgs& args) override;
    };

    // A menu box: what `value` returns each frame, as the labels' font draws it, centred and lit in its color on a
    // black box filling its table item (Lit displays in docs/design.md), cut short with "…" when it's wider than the box
    // less its padding, `padXmm` each side, and a left click on it calls `openMenu`, if set, which opens the box's menu,
    // as Rack's own displays open theirs. Its other clicks go on to the module, so a right click opens the module's menu.
    // The box draws in draw, dimming with the panel, and the text on the light layer, which stays lit as the room dims.
    struct MenuBox : rack::widget::Widget {
        float textPx = 9.f;
        float padXmm = 0.f;
        std::function<std::string()> value;
        std::function<void()> openMenu;
        const hi::ui::LitColor* color = nullptr;   // its text's; none in the module browser, where it's Orange
        MenuBox(const Item& at, float padXmm);
        hi::ui::LitColor litColor() const { return hi::ui::litColorOf(color); }
        void draw(const DrawArgs& args) override;
        void drawLayer(const DrawArgs& args, int layer) override;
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
