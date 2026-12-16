#pragma once
/*
 * PanelComponents.hpp — the plugin's own knob, jack, screw, light, switch and button, which every FUNmodules module
 * places. The knob, the jack and the screw are the plugin's SVGs from res/components/, in black, white or a panel
 * color, each shaded to read on a panel of its own color (Component art in docs/design.md), in the color their panel's
 * look gives them over the band of an arch behind their centre, which they pick again at each step, or the theme
 * builder's pick (knobColor, jackColor and screwColor in PanelLayout.hpp). The light is
 * Rack's SmallLight. The switch and the button take the builder's pick of Rack's look or the plugin's SVG in a light or
 * a dark version. Each is the size of its Rack counterpart, so nothing moves on a panel, and each marks its framebuffer
 * to draw again once its color or look changes. The switch and the button are the plugin's (Switches and buttons in
 * docs/design.md), which no module places yet: a dev build's Blank shows them among its samples
 * (testComponentSamples). UI thread only.
 */
#include "PanelLayout.hpp"
#include <memory>
#include <string>
#include <vector>
namespace hi { namespace ui { namespace layout {
    // The switch's size in mm, upright or turned.
    rack::math::Vec switchSizeMM(int positions, bool sideways);

    // A component's own SVG, by its file's name in res/components/, such as "knob", in its version `variant`, a panel
    // color's word (hi::ui::panelColorWord) for the knob, the jack and the screw, and "light" or "dark" for the switch's
    // and the button's, and for a switch or a button its frame, `frame`, from 0, as "switch3-sideways-dark_2.svg".
    std::string componentSvgPath(const std::string& name, const std::string& variant, int frame = -1);
    // The version of the plugin's SVG a switch's or a button's look shows, "light" or "dark", or "" for Rack's.
    std::string svgVariant(ComponentLook look);
    // The file name of a switch's SVG, such as "switch3-sideways".
    std::string switchSvgName(int positions, bool sideways);

    // A button light's lit colour `color`, a disc as wide as the smaller side of its widget of `size` px, painted over
    // the button's cap with the normal blend, then Rack's light blend set again for its halo, as LightWidget::drawLayer set it. Rack's
    // MultiLightWidget gives `color` its base colour at the opacity of its brightness, so this paints it as Rack's light
    // blend adds it over black, and keeps its own colour over a lighter body (Knob rings in docs/design.md, as the lit
    // arcs keep theirs).
    void drawLitDisc(NVGcontext* vg, rack::math::Vec size, NVGcolor color);

    // The plugin's knob: Rack's Trimpot showing the plugin's SVG knob, its knurl and pointer turning with its value
    // over its still shading, as the Trimpot's face is under its pointer, in the color its panel gives a knob of its
    // channel (knobColor). With no param, as a Blank's sample, it shows `sampleAngle`, set with setSampleAngle.
    struct PanelKnob : rack::componentlibrary::Trimpot {
        int channel = -1;                                    // its channel, from 0, or -1 for a knob of none
        const hi::ui::ThemePick* themePick = nullptr;        // whose pick its color follows: its module's when unset
        PanelKnob();
        // The color it shows now
        hi::ui::PanelColor shownColor() const { return shown; }
        // Its angle, as Rack's SvgKnob turns it, in radians clockwise from the top
        float angle();
        void setSampleAngle(float angle);
        void step() override;
    private:
        float sampleAngle = 0.f;
        hi::ui::PanelColor shown = hi::ui::PanelColor::Black;
        void showColor(hi::ui::PanelColor color);
        // Turns the SVG to angle(), as Rack's SvgKnob does for a change of its value
        void turn();
    };

    // The plugin's jack: Rack's PJ301M port showing the plugin's SVG jack, in the color its panel gives it as an input
    // or an output (jackColor), by its id.
    struct PanelJack : rack::componentlibrary::PJ301MPort {
        const hi::ui::ThemePick* themePick = nullptr;        // whose pick its color follows: its module's when unset
        PanelJack();
        hi::ui::PanelColor shownColor() const { return shown; }
        void step() override;
    private:
        hi::ui::PanelColor shown = hi::ui::PanelColor::Black;
        void showColor(hi::ui::PanelColor color);
    };

    // The plugin's screw: Rack's black screw showing the plugin's SVG screw, in the color its panel gives a screw at
    // its corner (screwColor).
    struct PanelScrew : rack::componentlibrary::ScrewBlack {
        const hi::ui::ThemePick* themePick = nullptr;        // whose pick its color follows: Default when unset
        ScrewCorner corner = ScrewCorner::None;
        PanelScrew();
        hi::ui::PanelColor shownColor() const { return shown; }
        void step() override;
    private:
        hi::ui::PanelColor shown = hi::ui::PanelColor::Black;
        void showColor(hi::ui::PanelColor color);
    };

    // The plugin's light: Rack's SmallLight. With no module, as a Blank's sample, it shows `sampleBrightness`, from 0
    // to 1, in each of its colours, rather than lit at full, as Rack lights a light in the module browser, when it's 0
    // or more.
    template <typename TBase>
    struct PanelLight : rack::componentlibrary::SmallLight<TBase> {
        float sampleBrightness = -1.f;
        void step() override {
            if (!this->module && sampleBrightness >= 0.f) {
                this->setBrightnesses(std::vector<float>((size_t)this->getNumColors(), sampleBrightness));
                rack::widget::Widget::step();
                return;
            }
            rack::componentlibrary::SmallLight<TBase>::step();
        }
    };

    // The plugin's slide switch with `positions` positions, 2 or 3, upright or sideways (Switches and buttons in
    // docs/design.md): Rack's CKSS, CKSSThree or CKSSThreeHorizontal, or the plugin's SVG switch, a frame for each
    // position, as the theme builder picks (ThemeBuilder::switches). Rack has no sideways two-position switch, so that
    // one shows the plugin's light SVG in Rack's look. A click steps it as Rack's Switch does, whichever way it's
    // turned. With no param, as a Blank's sample, it shows the position set with setSamplePosition.
    struct PanelSwitch : rack::app::SvgSwitch {
        const int positions;
        const bool sideways;
        PanelSwitch(int positions, bool sideways);
        // Its position now, from 0, the frame it shows, which Rack's SvgSwitch sets from its value
        int position() const;
        // The look it shows now: the plugin's light SVG for Rack's look of a sideways two-position switch, which Rack
        // lacks
        ComponentLook shownLook() const { return shown; }
        // Shows position `p` with no param, as a Blank's sample
        void setSamplePosition(int p);
        void step() override;
    private:
        ComponentLook picked = ComponentLook::Rack;   // the builder's pick it last showed
        ComponentLook shown = ComponentLook::Rack;
        void showLook(ComponentLook look);
    };
    template <int Positions, bool Sideways> struct PanelSwitchOf : PanelSwitch {
        PanelSwitchOf() : PanelSwitch(Positions, Sideways) {}
    };
    using PanelSwitch2 = PanelSwitchOf<2, false>;
    using PanelSwitch3 = PanelSwitchOf<3, false>;
    using PanelSideSwitch2 = PanelSwitchOf<2, true>;
    using PanelSideSwitch3 = PanelSwitchOf<3, true>;

    // The plugin's button's light, in its cap, kButtonLightMM wide: Rack's medium light over Rack's VCVButton, or a
    // disc of its lit colour over the cap in the plugin's SVG looks (drawLitDisc), with no body of its own, by the
    // theme builder's pick for the buttons. With no module it shows `sampleBrightness` when that's 0 or more, as
    // PanelLight does.
    template <typename TBase>
    struct PanelButtonLight : TBase {
        float sampleBrightness = -1.f;
        PanelButtonLight() { this->box.size = rack::mm2px(rack::math::Vec(kButtonLightMM, kButtonLightMM)); }
        // Whether it paints its lit colour over its cap, in the plugin's looks, rather than adding it with Rack's light
        // blend, as Rack's own does
        bool litOver() const { return themeBuilder.buttons != ComponentLook::Rack; }
        void step() override {
            if (!this->module && sampleBrightness >= 0.f) {
                this->setBrightnesses(std::vector<float>((size_t)this->getNumColors(), sampleBrightness));
                rack::widget::Widget::step();
                return;
            }
            TBase::step();
        }
        void drawBackground(const rack::widget::Widget::DrawArgs& args) override {
            if (!litOver()) TBase::drawBackground(args);
        }
        void drawLight(const rack::widget::Widget::DrawArgs& args) override {
            if (litOver()) drawLitDisc(args.vg, this->box.size, this->color);
            else TBase::drawLight(args);
        }
    };

    // The plugin's button (Switches and buttons in docs/design.md): Rack's VCVButton or the plugin's SVG button, as
    // the theme builder picks (ThemeBuilder::buttons), with a frame for its cap up and pressed. It's momentary, for an action, unless it latches,
    // for a setting that stays on, set with setLatch, as Rack's VCVLatch does. PanelLightButton holds a light in its
    // cap. With no param, as a Blank's sample, it shows its cap up.
    struct PanelButton : rack::app::SvgSwitch {
        PanelButton();
        void setLatch(bool latching);
        // Whether it shows its cap pressed, the frame Rack's SvgSwitch sets while it's held
        bool isPressed() const;
        // Shows its cap pressed, or up, with no param, as a Blank's sample
        void setSamplePressed(bool pressed);
        ComponentLook shownLook() const { return shown; }
        void step() override;
    private:
        ComponentLook shown = ComponentLook::Rack;
        void showLook(ComponentLook look);
    };
    // A PanelButton with its light, a PanelButtonLight of TLight, Rack's MediumSimpleLight of it in Rack's look, centred
    // in it, as Rack's LightButton holds one.
    template <typename TLight>
    struct PanelLightButton : PanelButton {
        PanelButtonLight<rack::componentlibrary::MediumSimpleLight<TLight>>* light;
        PanelLightButton() {
            light = new PanelButtonLight<rack::componentlibrary::MediumSimpleLight<TLight>>;
            light->box.pos = box.size.div(2.f).minus(light->box.size.div(2.f));
            addChild(light);
        }
        rack::app::ModuleLightWidget* getLight() { return light; }
    };

    // A dev build's Blank's samples of every component ("Test components"), each by its kind and the state it shows,
    // centred at (x, y) in mm from the top of a column down the Blank's middle: in rows, the knob, the jack and the
    // screw; two lights, unlit and lit, and three buttons, up unlit, up lit and pressed lit; the upright two- and
    // three-position switches in each position;
    // the sideways two-position switch in each; and the sideways three-position switch in each. testComponentsHp is
    // the width they need, in whole HP, with a side margin each side (kSideMarginMM).
    struct ComponentSample {
        enum class Kind { Knob, Jack, Screw, Light, Button, Switch };
        Kind kind;
        float x, y;                  // its centre in mm, x from the column's middle, y from the panel's top
        int positions = 0;           // a switch's positions
        bool sideways = false;       // a switch turned
        int state = 0;               // a switch's position, a light's 0 unlit or 1 lit, or a button's 0 up unlit, 1 up lit
                                     // or 2 pressed lit
    };
    std::vector<ComponentSample> testComponentSamples();
    int testComponentsHp();
    // A sample's widget, centred at `centre` in px, bound to no module, showing its state, its colors following the
    // pick of `module`, the Blank's.
    rack::widget::Widget* createSampleWidget(const ComponentSample& sample, rack::math::Vec centre, const hi::ui::ThemePick* module);
}}} // namespace hi::ui::layout
