#pragma once
/*
 * PanelLayout.hpp — a module's panel as one table: every screw, control, knob ring, display, with what it shows, a
 * channel's name and readout or a strip's menu boxes and their arrows, label, piece of art, section and divider, by its
 * centre and size in mm, which the module's widget places its widgets from and draws its sections, dividers, arrows,
 * labels and art from, and which the module harness checks without a window. A free function of the module builds its
 * table. Labels are drawn in code in light Share Tech Mono capitals, since Rack draws
 * no SVG text, in the silkscreen paint of its panel's look, and each label's box holds its text as Rack draws it at a
 * zoom times pixel ratio from 0.75 to 2. Every module's panel shares the theme it shows, from its module's pick and the
 * plugin's default, and the look it draws in, a panel paint and a silkscreen paint (src/core/PanelTheme.hpp), each a
 * color or an arch of bands across its set (src/core/PanelArch.hpp), its
 * screws by its width (src/core/PanelScrews.hpp), and a plain background in its panel paint, joined into one panel with the FUNmodules modules of its set
 * (src/core/PanelSets.hpp, ThemedPanel), with a margin of it down each side (kSideMarginMM). Its displays' text and its
 * knob rings are lit in the shared styles of LitDisplays.hpp.
 */
#include "../../plugin.hpp"
#include "LitDisplays.hpp"
#include "../PanelScrews.hpp"
#include "../PanelSets.hpp"
#include "../PanelTheme.hpp"
#include "../PanelArch.hpp"
#include "../LightStrip.hpp"
#include "../DisplayColors.hpp"
#include "../ThemeLibrary.hpp"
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
    // Rack's switches and button, from the same SVGs: CKSS_0.svg's 14 by 20.64 px, CKSSThree_0.svg's 13.457 by
    // 28.348 px, which CKSSThreeHorizontal_0.svg turns, and VCVButton_0.svg's 18 px, with the 3 mm of the medium light
    // Rack's lit buttons hold (MediumSimpleLight in the SDK's componentlibrary.hpp).
    const float kSwitchWidthMM = pxToMM(14.f), kSwitchHeightMM = pxToMM(20.64111f);
    const float kSwitchThreeWidthMM = pxToMM(13.457f), kSwitchThreeHeightMM = pxToMM(28.34766f);
    const float kButtonMM = pxToMM(18.f);
    const float kButtonLightMM = 3.f;

    // A rack row's height in mm, RACK_GRID_HEIGHT's 380 px, the height Rack gives every panel and ThemedPanel fills,
    // a little over kPanelHeightMM, since Rack rounds a panel up to whole grid cells.
    const float kRackRowMM = pxToMM(rack::app::RACK_GRID_HEIGHT);

    enum class Kind { Screw, Frame, Divider, Ring, Param, Input, Output, Light, Display, Name, Readout, MenuBox, Arrow, LitDivider, Label, Art };

    // A frame's kind, which its fill, outline and labels' colours go by: a section, as each channel block is, or a strip
    // of input jacks or of output jacks.
    enum class FrameKind { Section, Inputs, Outputs };

    // One thing on the panel: its centre and size in mm, and the frame or display it sits in. A Divider is a thin line
    // across a section, between two of its rows. A Ring is the extent a knob's ring draws in, around its knob
    // (knobRing). A Display is a section lit from behind (Lit displays in docs/design.md), which comes before what it
    // shows: a Name, a channel's name typed into the left part of its channel's display, and a Readout, its output on
    // the right part, or MenuBoxes, each a part of a display showing a value, which a click opens a menu from, with an
    // Arrow at each end, a triangle pointing left or right, and a LitDivider between each two, a line lit in the
    // display's color. Every label is in capitals. An Art is one of the plugin's
    // SVGs, stretched to its box, which keeps the SVG's own proportions, on the panel's background.
    struct Item {
        Kind kind;
        int id = -1;                 // a param's, input's, output's or light's id, the param of a ring's knob, a
                                     // display's, name's or readout's channel, -1 for a display or lit divider lit in
                                     // the display color, a menu box's place in its strip, an arrow's direction (kArrowLeft or
                                     // kArrowRight), a screw's number, or an art's colours (kArtLogo, kArtTitle or
                                     // kArtMarks)
        float x = 0.f, y = 0.f;      // centre
        float w = 0.f, h = 0.f;      // size
        std::string text;            // a label's, a name's first name, a readout's or menu box's widest reading, or an
                                     // art's SVG, by its path in the plugin's folder
        float textPx = 0.f;          // a label's, name's, readout's or menu box's font size, as nanovg takes it
        FrameKind frameKind = FrameKind::Section;   // a frame's kind
        int frame = -1;              // the table index of the frame or display it sits in, or -1 for a screw, a frame,
                                     // a display on the panel's background, such as the global strip, or a label there
        int box = -1;                // an arrow's menu box, by the box's place in its strip, as the box's id gives it
        int matches = -1;            // the table index of the item whose band of an arch it takes (bandPlace): a
                                     // knob's or a jack's for its label, the maker's name's for the smiley, -1 for its own
        float left() const { return x - w * 0.5f; }
        float right() const { return x + w * 0.5f; }
        float top() const { return y - h * 0.5f; }
        float bottom() const { return y + h * 0.5f; }
    };
    using Table = std::vector<Item>;
    enum { kArrowLeft, kArrowRight };
    // An art's colours (artShapeColor): the maker's logo, in its SVG's own colours, or the title or the maker's marks,
    // in the silkscreen paint, so art that is one colour, such as PolyQuanta's title, reads on every panel
    enum { kArtLogo, kArtTitle, kArtMarks };

    // The labels', readouts' and names' font, which Rack 2.6.6 ships,
    // https://github.com/VCVRack/Rack/tree/v2.6.6/res/fonts.
    const char* const kLabelFontFile = "res/fonts/ShareTechMono-Regular.ttf";

    // A line's height in mm at `px`: nanovg sizes a font so its ascent to descent is `px` (stbtt_ScaleForPixelHeight in
    // the SDK's dep/include/fontstash.h).
    float textHeightMM(float px);
    // The font size in mm an SVG gives text that Rack draws at `px`: the font's em, 1000 of the units a line spans,
    // where nanovg's size spans all of them.
    float svgFontSizeMM(float px);
    // The font's ascent at font size `size`, nanovg's, in any unit, px or mm: from a line's top to its baseline.
    float textAscent(float size);
    // The baseline that centres text's capitals on `middle` at font size `size`, nanovg's, in the same unit, px or mm:
    // half the capitals' height below it, by the font's cap height. Every box's text draws on it, so its capitals sit
    // centred in the box, where nanovg's middle alignment centres the font's ascent to descent, which sits them high.
    float capsCentredBaseline(float middle, float size);
    // The height in mm of the capitals of text `px` tall, by the font's cap height.
    float capHeightMM(float px);
    // The thickness in mm of the strokes of text `px` tall, as the font's H and I draw their stems.
    float strokeWidthMM(float px);
    // The gap in mm at `px` from where UTF-8 `text` starts to its first glyph's ink, and from its last glyph's ink to
    // where it ends, by the font's side bearings, so text can be placed by its ink rather than its advances: 0 for a
    // space, which has none, and for a glyph past the ASCII ones but the cent sign and the middle dot.
    float inkLeftMM(const std::string& text, float px);
    float inkRightMM(const std::string& text, float px);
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

    // The outlines' thickness, every frame's and display's, and the thin border round each knob ring and light (Panel
    // theme in docs/design.md), both in the silkscreen paint at full strength, as everything printed is.
    const float kOutlineMM = 0.3f, kBorderMM = 0.2f;
    // A frame's and a display's rounded corners' radius.
    const float kFrameRadiusMM = 1.f;
    // A display's margin (Lit displays in docs/design.md): for a display `h` mm tall with text `px` tall centred in it,
    // the gap from the inside of its border, kOutlineMM centred on its edges, to the capitals' ink, above and below
    // them, which the text keeps from the display's sides too.
    float displayMarginMM(float h, float px);
    // Where text `text` starts, in mm, drawn left-aligned in `part`, a Name or other part of a display that starts at
    // the display's left edge and is as tall, with the part's font size: its first glyph's ink the display's margin in
    // from the inside of its border (displayMarginMM, inkLeftMM).
    float leftAlignedTextMM(const Item& part, const std::string& text);
    // Where text `text` ends, in mm, drawn right-aligned in `part`, a Readout or other part of a display that ends at the
    // display's right edge and is as tall: its last glyph's ink the display's margin in from the inside of its border,
    // so the end of a reading of one unit stays put as its length changes.
    float rightAlignedTextMM(const Item& part, const std::string& text);
    // A strip arrow's light, a share of its box's display color's (Global strip in docs/design.md): dim while it's
    // greyed, brighter at rest and full under the mouse.
    const float kGreyedArrowLevel = 0.3f, kRestArrowLevel = 0.65f, kHoverArrowLevel = 1.f;

    // A dev build's theme builder, "Theme builder ▸" in PolyQuanta's Panel section, which tries panel and silkscreen
    // colors and the components' colors on every panel, to settle the themes (Panel theme in docs/design.md). Every
    // panel draws as its theme draws it until a pick gives it a color. Nothing saves the picks, a pick is no
    // undo step, since it changes nothing in a module, and every panel draws them, a Blank's too. UI thread only.
    // - The panel color and the silkscreen color, each one of the nine (hi::ui::kPanelColors), by its place there, or
    //   kFromTheme, the theme's look's.
    // - The knobs' color, all together or each channel's; the jacks', the inputs' and the outputs' together or each
    //   jack's, by its direction and id; and the screws', all together or each one's by its corner. A component's own
    //   pick wins over its group's, which wins over the look's rule (hi::ui::roleColor).
    // - The switches' and the buttons' looks (PanelComponents.hpp), which only a dev build's Blank's samples show:
    //   Rack's own, or the plugin's SVG in a light or a dark version.
    const int kFromTheme = -1;
    // The most channels whose knobs, and the most inputs and outputs, the builder colors each one of, more than
    // PolyQuanta's
    const int kBuilderChannels = 16, kBuilderJacks = 32;
    enum class ComponentLook { Rack, SvgLight, SvgDark };
    struct ThemeBuilder {
        int panel = kFromTheme, silkscreen = kFromTheme;
        int knobs = kFromTheme;
        int channelKnobs[kBuilderChannels];
        int inputs = kFromTheme, outputs = kFromTheme;
        int inputJacks[kBuilderJacks], outputJacks[kBuilderJacks];
        int screws = kFromTheme;
        int screwCorners[kScrewCornerCount];
        ComponentLook switches = ComponentLook::Rack, buttons = ComponentLook::Rack;
        ThemeBuilder();
        bool operator==(const ThemeBuilder& o) const;
        bool operator!=(const ThemeBuilder& o) const { return !(*this == o); }
    };
    extern ThemeBuilder themeBuilder;
    // Clears every pick but the switches' and the buttons' looks, so each panel draws in its own theme ("Clear picks").
    void clearBuilderPicks();
    // Whether every pick but the switches' and the buttons' looks is clear, so "Clear picks" has nothing to clear.
    bool builderPicksClear();

    // A panel color as nanovg's.
    NVGcolor colorOf(hi::ui::PanelColor color);
    // The look of a panel whose module's pick is `pick`: its theme's look (hi::ui::themeLook), with the builder's panel
    // and silkscreen picks, each a color in place of the theme's paint.
    hi::ui::PanelLook panelLook(const hi::ui::Theme& pick);
    // The color each component takes on a panel whose module's pick is `pick`, over band `band` of an arch, the band
    // behind its centre (bandOf): its own builder pick, its group's, its theme's pick (hi::ui::ComponentPicks), a
    // screw's corner's before all the screws', or its role's in the panel's look (hi::ui::roleColor). A knob of no
    // channel, -1, and a jack whose id is past the builder's, take their group's, and a screw of no corner all the
    // screws'. A theme's picks for single parts, by module and label, aren't drawn.
    hi::ui::PanelColor knobColor(const hi::ui::Theme& pick, int channel, int band);
    hi::ui::PanelColor jackColor(const hi::ui::Theme& pick, bool output, int id, int band);
    hi::ui::PanelColor screwColor(const hi::ui::Theme& pick, ScrewCorner corner, int band);

    // A panel's place in the set it's joined into (Joined panels in docs/design.md): from the set's left edge to its
    // own, and the set's width, in HP, which an arch spans (Rainbow theme in docs/design.md). A panel standing alone is
    // a set of one.
    struct SetPlace {
        int offsetHp = 0, setHp = 1;
        bool operator==(const SetPlace& o) const { return offsetHp == o.offsetHp && setHp == o.setHp; }
        bool operator!=(const SetPlace& o) const { return !(*this == o); }
    };
    // The arch across the set of a panel at `set`, in px from its own panel's top left, as hi::ui::archShape gives it
    // from the set's.
    hi::ui::ArchShape archOf(SetPlace set);
    // Where a part takes its band of an arch from, in mm on its own panel: the point at its centre, while `left` and
    // `right` are the same, or the nine points along its middle, `y`, from `left` to `right` (hi::ui::archBandOfSpan).
    struct BandPlace { float left = 0.f, right = 0.f, y = 0.f; };
    BandPlace pointPlace(float x, float y);
    BandPlace spanPlace(const Item& it);
    // Where table item `it` of table `t` takes its band (Rainbow theme): a knob, jack, light or screw its centre; a
    // knob's ring its knob's; a display, frame, divider, label or art the span of its middle; a display's name,
    // readout, menu box, arrow or lit divider its display's; and an item that `matches` another, that item's.
    BandPlace bandPlace(const Table& t, const Item& it);
    // The band behind `place` on a panel at `set`.
    int bandOf(const BandPlace& place, SetPlace set);
    // The place of the panel widget `w` is drawn on, its module widget's ThemedPanel's, or a ThemedPanel it sits on, or
    // a set of one HP for neither, as for a widget standing on its own in the harness. UI thread only.
    SetPlace setPlaceOf(const rack::widget::Widget* w);
    // The band behind `place` on the panel widget `w` is drawn on, now.
    int bandOf(const BandPlace& place, const rack::widget::Widget* w);

    // A display's background and a knob ring's unlit track: its lit color `color` at a fifth of its brightness
    // (hi::ui::displayBackground, Lit displays in docs/design.md).
    NVGcolor displayBackgroundColor(hi::ui::LitColor color);
    // A display's lit background: a shape of `size` px, its corners rounded as a frame's, filling the display but for
    // half the outline at each edge, inside its border, which is centred on its edges as a frame's outline is, so the
    // background, drawn on the light layer after the panel, doesn't cover the outline where the display meets its
    // section, in its color `color`'s background (displayBackgroundColor), on the light layer, so it keeps its level as
    // the room dims, as light bleeding from the display. Its edge blends with the black under the display
    // (drawBorders), not with the section.
    void drawDisplayBackground(NVGcontext* vg, rack::math::Vec size, hi::ui::LitColor color);
    // An arrow of `size` px pointing left or right (kArrowLeft or kArrowRight), a triangle in `color`, its point at the
    // middle of the side it points to.
    void drawArrow(NVGcontext* vg, rack::math::Vec size, int direction, NVGcolor color);

    // A knob's ring, as MindMeld MixMaster's pan knob shows one (Knob rings in docs/design.md): a light strip along the
    // knob's travel just outside it, its unlit track its channel's color's background (displayBackgroundColor), lit in
    // its channel's color from the knob's zero to its setting and in its channel's CV color on the stretch CV moves it
    // (hi::ui::stripLights), with a border round it (kBorderMM). Its sizes are MixMaster's proportions around a
    // Trimpot, with the strip kept thick enough to see at Rack's 100% zoom, about 1.3 px. Its border runs inside the gap
    // to its knob and outside its table item, which holds the strip alone.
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
    // The angle a ring's border runs past each end of its strip, so its ends' border is kBorderMM wide at the strip's
    // middle line, in radians.
    float ringBorderOverhang(const Item& ring);

    // A knob's ring, drawn in its table item (knobRing) under the knob, as a Rack light is drawn, all on the light layer,
    // which keeps its level as the room dims: its strip's track, in its channel's color's background, as light bleeding
    // from it, then its lit parts, with their glow by Rack's Light bloom setting (hi::ui::layout::drawLitStrip). Its setting's arc runs from the knob's
    // zero, the middle for a knob whose range is centred on 0 and the left end for the rest, to its setting, and its CV
    // arc from the setting to where CV moves the knob, only while CV moves it, each by scaled position along the
    // knob's travel, 0 to 1; its lit parts follow from them and its channel's two colors. While its knob does nothing,
    // it goes dark, showing its track alone. Match theme lights it over the band of an arch behind its knob's centre.
    struct KnobRing : rack::widget::TransparentWidget {
        using Arc = hi::ui::StripArc;
        rack::engine::ParamQuantity* quantity = nullptr;   // the knob's, none in the module browser
        std::function<float(float)> cvMoves;              // where CV moves the knob, from its scaled setting, which
                                                          // it gives back while no CV moves it; unset, no CV arc
        const hi::ui::DisplayColors* colors = nullptr;    // its module's display colors, or a new module's in the
        int channel = 0;                                  // module browser, and its channel, counted from 0, whose
                                                          // color lights its setting's arc and CV color its CV arc;
                                                          // with none, both a new module's display color
        std::function<bool()> idle;                       // whether its knob does nothing now; unset, never
        BandPlace place;                                  // its knob's centre (bandPlace)
        KnobRing(const Item& ring);
        int band() const { return bandOf(place, this); }
        // The knob's zero: 0 for a knob whose range doesn't span 0, its 0's place for one that does
        float zero() const;
        Arc settingArc() const;
        Arc cvArc() const;
        hi::ui::LitColor litColor() const { return colors ? colors->channelColor(channel, band()) : hi::ui::defaultDisplayColor(band()); }
        hi::ui::LitColor cvLitColor() const { return colors ? colors->cvColor(channel, band()) : hi::ui::defaultDisplayColor(band()); }
        // Its lit parts (hi::ui::stripLights): its setting's light and its CV's, the setting's alone while its channel's
        // two colors are the same
        hi::ui::StripLights lights() const;
        // Whether it's dark, showing its track alone: while its knob does nothing (idle)
        bool dark() const { return idle && idle(); }
        // Its lit parts as it draws them: lights(), or none while it's dark
        hi::ui::StripLights shownLights() const { return dark() ? hi::ui::StripLights() : lights(); }
        void drawLayer(const DrawArgs& args, int layer) override;
    private:
        // Its strip in px, around its box's top middle
        hi::ui::layout::StripShape strip() const;
    };

    // The theme a panel shows for its module's pick `pick` (hi::ui::shownTheme): each part on Default shows the plugin's
    // default's (hi::ui::defaultTheme), and Auto shows Dark while Rack's settings::preferDarkPanels is on and Light while
    // it's off. Both are read at each call, so a panel that asks each
    // frame follows a change of either at once, as Rack's ThemedSvgPanel follows Rack's setting (the SDK's
    // app/SvgPanel.hpp). UI thread only.
    hi::ui::Theme shownTheme(const hi::ui::Theme& pick);
    // What a panel whose module's pick is `pick` draws, which it draws again once it changes: the theme it shows
    // (shownTheme), a missing theme's by the theme drawn in its place (hi::ui::themeOf), so it follows a change of the
    // plugin's default, and the themes read's revision (hi::ui::themesRevision), so it follows a theme read again under
    // the same id.
    struct DrawnTheme {
        hi::ui::Theme theme;
        unsigned revision = 0;
        bool operator==(const DrawnTheme& o) const { return theme == o.theme && revision == o.revision; }
        bool operator!=(const DrawnTheme& o) const { return !(*this == o); }
    };
    DrawnTheme drawnTheme(const hi::ui::Theme& pick);
    // A panel whose module's pick is `pick` draws in its look's two paints (panelLook, Panel theme in docs/design.md):
    // its background, its sections and its input strips in the panel paint, and everything printed on it in the
    // silkscreen paint, at full strength, since a silkscreen prints no tints. Each is a part's color over band `band` of
    // an arch (bandOf).
    NVGcolor panelColor(const hi::ui::Theme& pick, int band);
    NVGcolor silkscreenColor(const hi::ui::Theme& pick, int band);
    // Section `frame`'s fill on a panel whose pick is `pick`: the panel paint for a section or an input strip, and the
    // silkscreen paint for an output strip, the inverted background Rack's panel guide asks for behind output ports
    // (https://vcvrack.com/manual/Panel). Every frame's outline is the silkscreen paint, kOutlineMM thick. A section on an
    // arch panel draws no fill, so the panel's bands show through it (Rainbow theme in docs/design.md).
    hi::ui::Paint frameFill(const Item& frame, const hi::ui::Theme& pick);
    // The paint of label or divider `item` of table `t` on a panel whose pick is `pick`: the panel paint inside an
    // output strip, which it's printed on, and the silkscreen paint everywhere else.
    hi::ui::Paint printPaint(const Table& t, const Item& item, const hi::ui::Theme& pick);
    // A strip arrow's light (Global strip in docs/design.md): its box's display color, `color`, at `level`, one of
    // kGreyedArrowLevel, kRestArrowLevel or kHoverArrowLevel, which arrowLevel gives for its state.
    NVGcolor arrowColor(hi::ui::LitColor color, float level);
    float arrowLevel(bool greyed, bool hovered);
    // The colour a shape of art `art` draws in, where its SVG colours it `own` and the print is `print`, the silkscreen
    // paint over the art's band: the print for the title and the maker's marks, whatever their own (Title between the
    // screws and Maker's marks in docs/design.md), and its own for the maker's logo, which keeps its black and orange on
    // every panel.
    NVGcolor artShapeColor(const Item& art, NVGcolor own, NVGcolor print);
    // Colours every shape of `image`, art `art`'s SVG, that is filled or stroked in a plain colour as it draws with the
    // print `print` (artShapeColor), from the colour its file gives it, which it records at the image's first recolour:
    // Rack's cache shares one parsed image per file, which each draw recolours, so a pick maps each shape again after an
    // earlier one. UI thread only.
    void recolorArt(NSVGimage* image, const Item& art, NVGcolor print);
    // The text of art `art`'s SVG file, `svg`, with each colour it gives as #RRGGBB, in either case, as the art draws
    // with the print `print` (artShapeColor), for the layout export and the panel preview.
    std::string recoloredArtSvg(std::string svg, const Item& art, NVGcolor print);
    // An SVG colour, such as "#303032", from a nanovg one, without its opacity.
    std::string svgColor(NVGcolor c);
    // Whether table item `it` has a border round it: a display, kOutlineMM thick, or a knob ring or a light, kBorderMM.
    bool hasBorder(const Item& it);

    // The passes a table's print draws in (LayoutDrawing). A look whose silkscreen is a color draws it all in one pass,
    // All. One whose silkscreen is an arch, as Dark Rainbow's is, draws its banded print, the frames' outlines, the
    // output strips, the dividers and the displays' borders, in a pass of its own, Banded, in one colour, which the
    // arch's bands then colour (BandedPrint), between the parts of one color under it, Under, and those over it, Over,
    // each in the band behind it, the knob rings' and lights' borders among them, as their controls are.
    enum class PrintPass { All, Under, Banded, Over };
    // Whether the print of a look `look` is drawn in passes, its silkscreen being an arch.
    inline bool bandedPrint(const hi::ui::PanelLook& look) { return look.silkscreen.isArch(); }
    // The borders of table `t`'s displays, rings and lights (hasBorder) on a panel at `set` whose pick is `pick`, in
    // pass `pass`, each in the silkscreen paint over its band, or in `*banded`, if any, in the Banded pass: a display's centred on its edges, as
    // a frame's outline is, its corners rounded as a frame's, so where it meets its section's edge the two are one line,
    // over black filling the display to the border's middle, so the edge of its background, drawn on the light layer
    // over the border's inner half, blends with black rather than the section's color; and a light's and a ring's
    // outside its shape, so the light or ring drawn over it leaves it whole, a light's round its disc and a ring's a
    // band along its strip and past its ends (ringBorderOverhang), with black in the strip's own shape over its middle,
    // which the ring's track covers. So each display and ring is a dark slot while the light layer draws nothing over
    // it, as while its module is bypassed (Bypass in docs/design.md). The display's black is in Under and its border
    // in Banded, and a ring's and a light's border, in one paint, its control's band's, and the ring's black in Over.
    void drawBorders(NVGcontext* vg, const Table& t, const hi::ui::Theme& pick, SetPlace set, PrintPass pass, const NVGcolor* banded);
    // The bands inside the outermost of the arch of paint `paint`'s colors across the set of a panel at `set`, over its
    // outermost band, which the caller fills first: each band a real ellipse over the band outside it, whose edge
    // nanovg smooths, so the panels of a set meet exactly (Rainbow theme in docs/design.md).
    void drawArch(NVGcontext* vg, const hi::ui::Paint& paint, SetPlace set);

    // The screws at `places`, hi::ui::screwPlaces' or joinedScrewPlaces' (Panel screws and Joined panels in
    // docs/design.md), as table items numbered from 0 in their order, each one HP square, in the top or bottom HP of a
    // rack row, kRackRowMM, so each is centred 7.5 px from the panel's top or bottom edge, on the rows Rack's own panels
    // place theirs on, as VCV's module template does (https://vcvrack.com/manual/PluginDevelopmentTutorial).
    std::vector<Item> screwItems(const std::vector<hi::ui::ScrewPlace>& places);
    // The plugin's screw (PanelScrew in PanelComponents.hpp) centred on table item `screw`, at corner `corner` of a
    // panel whose colors follow `module`'s pick, which ThemedPanel places every module's screws with.
    rack::widget::Widget* createScrew(const Item& screw, const hi::ui::ThemePick* module, ScrewCorner corner);

    // Every module's panel: a plain background in its module's panel paint (panelColor), or an arch's bands across its set
    // (drawArch, Rainbow theme in docs/design.md), drawn straight with nanovg each frame
    // rather than through an SVG panel's framebuffer, as Rack 2.6.6's own Blank draws its panel
    // (https://github.com/VCVRack/Rack/blob/v2.6.6/src/core/Blank.cpp), so no texture grows with a wide panel at a high
    // zoom, with Rack's panel border round it and the module's screws, its children. It's `hp` HP wide and a rack row
    // tall, RACK_GRID_HEIGHT, as Rack's SvgPanel sizes a panel to whole grid cells, and follows its size, which a
    // resizable panel's widget sets, and its module's pick at each frame, so a change of the pick, the plugin's default
    // or Rack's dark panel setting shows at once.
    // - `module` is null in the module browser, where it shows Default, the plugin's default.
    // - Made for a module, as a module is added or a patch opens, it asks for the user's themes folder to be read again
    //   (hi::ui::askToReadUserThemes), and its step, as LayoutDrawing's, reads it first if anything asked
    //   (hi::ui::readUserThemesIfAsked), so a theme file put in the folder or taken out shows without a menu opening, and
    //   a patch's modules share one read.
    // - Rack's module browser draws each module's preview once into a framebuffer and draws it again only when the zoom
    //   or Rack's dark panel setting changes (Rack 2.6.6's https://github.com/VCVRack/Rack/blob/v2.6.6/src/app/Browser.cpp),
    //   so when the theme it draws (drawnTheme) or any of the theme builder's picks (themeBuilder) changes, its step
    //   marks the framebuffer around it, if any, to draw again, and a preview follows a change of the plugin's default,
    //   a pick or a theme read again too.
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
    // - A Blank's or an expander's panel joined into a main module's set shows the main module's theme, as that module
    //   shows it: each walk of its row sets its module's joinedMain, a lookup of the set's main module by its id in the
    //   rack, as a link is looked up, at each call, and its joinedName, the main module's name, or clears them while
    //   it stands alone (hi::ui::ThemePick, Joined panels), so its screws and anything else that shows its module's
    //   pick (hi::ui::themePickOf) follow too, and a main module removed since is never read, whatever the order of a removal,
    //   a walk and a draw.
    // - Its place in its set (setPlace) places an arch's bands, and every part of one color on it picks its band from
    //   it at each step (setPlaceOf), so they all follow a change of its set within a frame.
    // - Its draw cuts a joined side at the device pixel edge nearest it, where its neighbour's cuts too, so no seam
    //   shows between them at any zoom.
    struct ThemedPanel : rack::widget::Widget {
        hi::ui::ThemePick* module;
        const hi::ui::PanelJoin join;           // its module's part in a set
        DrawnTheme lastDrawn;                   // the theme drawn at the last step
        ThemeBuilder lastBuilder;               // the theme builder's picks at the last step
        int ownHp;                             // its width in whole HP
        int offsetHp = 0;                       // from its set's left edge to its own, in HP
        int setHp;                              // its set's width in HP, its own while it stands alone
        std::vector<rack::widget::Widget*> screws;   // its screws, among its children
        ThemedPanel(int hp, hi::ui::ThemePick* module, hi::ui::PanelJoin join);
        const hi::ui::Theme& pick() const { return hi::ui::themePickOf(module); }
        SetPlace setPlace() const { SetPlace p; p.offsetHp = offsetHp; p.setHp = setHp; return p; }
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

    struct LayoutDrawing;
    // The banded print of a table whose look's silkscreen is an arch (PrintPass's Banded), as Dark Rainbow's is, drawn
    // in its own framebuffer, which keeps its alpha: the print in one colour, then the arch's bands with nanovg's ATOP,
    // which paints each only where the print is, so every line is cut by the bands' edges as the panel would be (Rainbow
    // theme in docs/design.md). Its drawing (drawing) knows which framebuffer it draws into, so it never paints ATOP
    // onto an opaque one:
    // - While Rack renders its own framebuffer (rendering), it draws as above.
    // - Drawn inside another framebuffer, as Rack's module browser draws a module's preview into one and a framebuffer
    //   inside it draws straight there, it uses that framebuffer's alpha as the print's mask instead: it clears the
    //   alpha over the panel, draws the print's coverage into it, darkens what's under the print by it, adds each band's
    //   own ring in the band's color by it, and sets the alpha back to opaque, as the panel is.
    // - Drawn straight onto the screen, as when Rack bypasses a framebuffer, whose alpha Rack never promises, it draws
    //   each part of the print in the band behind its middle.
    // It keeps its framebuffer within the screen and a margin round it (viewportMargin), so no texture grows with a wide
    // panel at a high zoom. Its LayoutDrawing shows it only while its look's print is an arch, and marks it to draw again
    // once the theme shown, the builder's picks or its panel's place in its set changes.
    struct BandedPrint : rack::widget::FramebufferWidget {
        bool rendering = false;                 // while Rack renders its framebuffer
        BandedPrint(LayoutDrawing* drawing);
        void drawFramebuffer() override;
    };

    // Draws a table's silkscreen over the panel's background and under its controls, on a panel at its module widget's
    // place in its set (setPlaceOf), each part over its band (bandPlace): each frame in its fill (frameFill) with its
    // outline; dividers in their paint (printPaint); the borders (drawBorders); each art from its SVG, through Rack's own
    // SVG drawing, in its colours (recolorArt); and labels in their paint (printPaint). A look whose silkscreen is an
    // arch draws these in passes (PrintPass), with the banded print in its child BandedPrint. Each arrow is an
    // ArrowButton, which draws itself.
    struct LayoutDrawing : rack::widget::TransparentWidget {
        const Table* table = nullptr;
        const hi::ui::ThemePick* module = nullptr;   // whose pick's look colours it; null in the module browser
        // Each art's SVG, in the table's order, loaded through Rack's cache at the first draw, so the harness, which
        // draws nothing, never needs the files
        std::vector<std::shared_ptr<rack::window::Svg>> art;
        bool artLoaded = false;
        BandedPrint* banded;                         // its child
        LayoutDrawing(const Table* table, rack::math::Vec panelSize, const hi::ui::ThemePick* module);
        const hi::ui::Theme& pick() const { return hi::ui::themePickOf(module); }
        // Its print's pass `pass` (PrintPass), each part of the banded print in `*banded`, if any, or in the silkscreen
        // paint over its band
        void drawPass(const DrawArgs& args, PrintPass pass, const NVGcolor* banded);
        void step() override;
        void draw(const DrawArgs& args) override;
    private:
        DrawnTheme lastDrawn;
        ThemeBuilder lastBuilder;
        SetPlace lastPlace;
    };

    // A display's lit background (drawDisplayBackground), filling its table item `display`, in the color `color`
    // returns each frame for the band of an arch behind the display (bandPlace), so a pick shows at once. What the
    // display shows, such as a channel's name and readout or a strip's menu boxes, are widgets of their own over it,
    // added after it, so they draw over it on the light layer. It takes no clicks, so they go on to what's under it.
    struct DisplayBackground : rack::widget::TransparentWidget {
        std::function<hi::ui::LitColor(int band)> color;
        BandPlace place;
        DisplayBackground(const Item& display, std::function<hi::ui::LitColor(int band)> color);
        void drawLayer(const DrawArgs& args, int layer) override;
    };

    // A lit divider between two parts of a display, filling its table item, a line lit as the strip's arrows are at rest,
    // its display's color at kRestArrowLevel (arrowColor), on the light layer, which keeps its level as the room dims,
    // in the color `color` returns each frame for its display's band, `place` (Global strip in docs/design.md). It
    // takes no clicks.
    struct LitDivider : rack::widget::TransparentWidget {
        std::function<hi::ui::LitColor(int band)> color;
        BandPlace place;
        LitDivider(const Item& at, const BandPlace& place, std::function<hi::ui::LitColor(int band)> color);
        void drawLayer(const DrawArgs& args, int layer) override;
    };

    // A menu box, a part of a display (Lit displays in docs/design.md): what `value` returns each frame, as the labels'
    // font draws it, centred and lit in its color, filling its table item, cut short with "…" when it's wider than the
    // box less its padding, `padXmm` each side, and a left click on it calls `openMenu`, if set, which opens the box's
    // menu, as Rack's own displays open theirs. Its other clicks go on to the module, so a right click opens the module's
    // menu. Its text draws on the light layer, which keeps its level as the room dims, over its display's background
    // (DisplayBackground), which nothing separates it from, lit over its display's band, `place`.
    struct MenuBox : rack::widget::Widget {
        float textPx = 9.f;
        float padXmm = 0.f;
        std::function<std::string()> value;
        std::function<void()> openMenu;
        const hi::ui::DisplayColors* colors = nullptr;   // its module's, whose display color lights it; none in the
                                                         // module browser, where it's a new module's
        BandPlace place;                                 // its display's (bandPlace)
        MenuBox(const Item& at, const BandPlace& place, float padXmm);
        hi::ui::LitColor litColor() const { return hi::ui::displayColorOf(colors, bandOf(place, this)); }
        void drawLayer(const DrawArgs& args, int layer) override;
        void onButton(const ButtonEvent& e) override;
    };

    // An arrow inside a menu box, at one of its ends, filling its table item, whose left click calls `stepBox`, if set,
    // which steps its box's choice the arrow's way (Strip arrows in docs/design.md). It's lit in its box's display color,
    // as the box's value is, on Rack's light layer, which stays bright as the room dims: at kRestArrowLevel, at
    // kHoverArrowLevel while the mouse is over it, and at kGreyedArrowLevel while `enabled` returns false, when its box
    // has nothing to step to, when a click does nothing and hovering it shows `reason` as its tooltip, as Rack shows a
    // knob's, so a control that makes no sense at that moment says why (Global strip). A left click never reaches the
    // box or the module, so it neither opens the box's menu nor drags the module, and its other clicks go on to the
    // module, as a menu box's do. It's added after its box, so it takes the clicks over it first.
    struct ArrowButton : rack::widget::Widget {
        int direction = kArrowLeft;
        std::function<bool()> enabled;            // empty: always enabled
        std::function<std::string()> reason;      // why it's greyed, its tooltip while it is
        std::function<void()> stepBox;            // empty: does nothing, as in the module browser
        const hi::ui::DisplayColors* colors = nullptr;   // its box's, as MenuBox's
        BandPlace place;                          // its display's (bandPlace)
        ArrowButton(const Item& at, const BandPlace& place);
        ~ArrowButton() override;
        bool isEnabled() const { return !enabled || enabled(); }
        bool isHovered() const { return hovered; }
        hi::ui::LitColor litColor() const { return hi::ui::displayColorOf(colors, bandOf(place, this)); }
        // Its light now, by arrowLevel
        float level() const { return arrowLevel(!isEnabled(), hovered); }
        // The way its click steps its box's choice: 1 for ▶, the next, and -1 for ◀, the previous.
        int stepDirection() const { return direction == kArrowRight ? 1 : -1; }
        void drawLayer(const DrawArgs& args, int layer) override;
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
