#include "PanelComponents.hpp"
#include <algorithm>
#include <cmath>
namespace hi { namespace ui { namespace layout {
    rack::math::Vec switchSizeMM(int positions, bool sideways) {
        const rack::math::Vec upright = positions == 3 ? rack::math::Vec(kSwitchThreeWidthMM, kSwitchThreeHeightMM)
                                                       : rack::math::Vec(kSwitchWidthMM, kSwitchHeightMM);
        return sideways ? rack::math::Vec(upright.y, upright.x) : upright;
    }

    std::string svgVariant(ComponentLook look) {
        return look == ComponentLook::SvgLight ? "light" : look == ComponentLook::SvgDark ? "dark" : "";
    }
    std::string componentSvgPath(const std::string& name, const std::string& variant, int frame) {
        return rack::asset::plugin(pluginInstance, "res/components/" + name + "-" + variant +
                                                       (frame >= 0 ? "_" + std::to_string(frame) : std::string()) + ".svg");
    }
    std::string switchSvgName(int positions, bool sideways) {
        return "switch" + std::to_string(positions) + (sideways ? "-sideways" : "");
    }

    void drawLitDisc(NVGcontext* vg, rack::math::Vec size, NVGcolor color) {
        if (color.a <= 0.f) return;
        nvgGlobalCompositeOperation(vg, NVG_SOURCE_OVER);
        nvgBeginPath(vg);
        nvgCircle(vg, size.x * 0.5f, size.y * 0.5f, std::min(size.x, size.y) * 0.5f);
        nvgFillColor(vg, color);
        nvgFill(vg);
        nvgGlobalCompositeBlendFunc(vg, NVG_ONE_MINUS_DST_COLOR, NVG_ONE);
    }

    namespace {
        std::shared_ptr<rack::window::Svg> rackSvg(const std::string& file) {
            return rack::window::Svg::load(rack::asset::system("res/ComponentLibrary/" + file));
        }
        std::shared_ptr<rack::window::Svg> ownSvg(const std::string& name, const std::string& variant, int frame = -1) {
            return rack::window::Svg::load(componentSvgPath(name, variant, frame));
        }
        std::shared_ptr<rack::window::Svg> colorSvg(const std::string& name, hi::ui::PanelColor color) {
            return ownSvg(name, hi::ui::panelColorWord(color));
        }
        // The pick a component's colors follow: `own`, else its module's, if it's a ThemePick, as every FUNmodules
        // module is, else Default, as in the module browser
        const hi::ui::Theme& pickFor(const hi::ui::ThemePick* own, const rack::engine::Module* module) {
            return hi::ui::themePickOf(own ? own : dynamic_cast<const hi::ui::ThemePick*>(module));
        }
        // The band of an arch behind the centre of component `w` on the panel it's drawn on (bandOf), by its centre from
        // its module widget's top left, its parents' places added, as a dev build's Blank's samples sit on a widget of
        // their own
        int bandBehind(const rack::widget::Widget* w) {
            rack::math::Vec c = w->box.getCenter();
            for (const rack::widget::Widget* p = w->parent; p && !dynamic_cast<const rack::app::ModuleWidget*>(p); p = p->parent)
                c = c.plus(p->box.pos);
            return bandOf(pointPlace(pxToMM(c.x), pxToMM(c.y)), w);
        }
        // The version of the plugin's SVG frames a switch or a button shows in look `look`: its own SVG's, or the light
        // one's for a look with none
        std::string framesVariant(ComponentLook look) { return look == ComponentLook::SvgDark ? "dark" : "light"; }
    }

    PanelKnob::PanelKnob() { showColor(knobColor(hi::ui::Theme(), channel, 0)); }
    float PanelKnob::angle() {
        rack::engine::ParamQuantity* pq = getParamQuantity();
        if (!pq) return sampleAngle;
        if (pq->getMaxValue() == pq->getMinValue()) return 0.f;
        return rack::math::rescale(pq->getValue(), pq->getMinValue(), pq->getMaxValue(), minAngle, maxAngle);
    }
    void PanelKnob::setSampleAngle(float a) {
        sampleAngle = a;
        turn();
    }
    void PanelKnob::turn() {
        const rack::math::Vec centre = sw->box.getCenter();
        tw->identity();
        tw->translate(centre);
        tw->rotate(angle());
        tw->translate(centre.neg());
        fb->setDirty();
    }
    void PanelKnob::showColor(hi::ui::PanelColor color) {
        shown = color;
        setSvg(colorSvg("knob", color));
        bg->setSvg(colorSvg("knob-bg", color));
        turn();
    }
    void PanelKnob::step() {
        const hi::ui::PanelColor color = knobColor(pickFor(themePick, module), channel, bandBehind(this));
        if (color != shown) showColor(color);
        Trimpot::step();
    }

    PanelJack::PanelJack() { showColor(jackColor(hi::ui::Theme(), false, -1, 0)); }
    void PanelJack::showColor(hi::ui::PanelColor color) {
        shown = color;
        setSvg(colorSvg("jack", color));
        fb->setDirty();
    }
    void PanelJack::step() {
        const hi::ui::PanelColor color = jackColor(pickFor(themePick, module), type == rack::engine::Port::OUTPUT, portId, bandBehind(this));
        if (color != shown) showColor(color);
        PJ301MPort::step();
    }

    PanelScrew::PanelScrew() { showColor(screwColor(hi::ui::Theme(), corner, 0)); }
    void PanelScrew::showColor(hi::ui::PanelColor color) {
        shown = color;
        setSvg(colorSvg("screw", color));
        fb->setDirty();
    }
    void PanelScrew::step() {
        const hi::ui::PanelColor color = screwColor(hi::ui::themePickOf(themePick), corner, bandBehind(this));
        if (color != shown) showColor(color);
        ScrewBlack::step();
    }
    rack::widget::Widget* createScrew(const Item& screw, const hi::ui::ThemePick* module, ScrewCorner corner) {
        PanelScrew* w = rack::createWidgetCentered<PanelScrew>(rack::mm2px(rack::math::Vec(screw.x, screw.y)));
        w->themePick = module;
        w->corner = corner;
        return w;
    }

    namespace {
        // The frame `sw` shows among `frames`, or 0
        int shownFrame(const rack::app::SvgSwitch& s) {
            for (size_t f = 0; f < s.frames.size(); ++f)
                if (s.sw->svg == s.frames[f]) return (int)f;
            return 0;
        }
    }

    // Rack's CKSS draws no shadow, and neither does this switch in any look
    PanelSwitch::PanelSwitch(int positions, bool sideways) : positions(positions), sideways(sideways) {
        shadow->opacity = 0.f;
        showLook(themeBuilder.switches);
    }
    int PanelSwitch::position() const { return shownFrame(*this); }
    void PanelSwitch::showLook(ComponentLook look) {
        const int p = position();
        picked = look;
        shown = look == ComponentLook::Rack && sideways && positions == 2 ? ComponentLook::SvgLight : look;
        frames.clear();
        for (int f = 0; f < positions; ++f) {
            if (shown == ComponentLook::Rack)
                addFrame(rackSvg((positions == 2 ? "CKSS_" : sideways ? "CKSSThreeHorizontal_" : "CKSSThree_") + std::to_string(f) + ".svg"));
            else addFrame(ownSvg(switchSvgName(positions, sideways), framesVariant(shown), f));
        }
        sw->setSvg(frames[(size_t)p]);
        fb->setDirty();
    }
    void PanelSwitch::setSamplePosition(int p) {
        sw->setSvg(frames[(size_t)rack::math::clamp(p, 0, positions - 1)]);
        fb->setDirty();
    }
    void PanelSwitch::step() {
        if (themeBuilder.switches != picked) showLook(themeBuilder.switches);
        SvgSwitch::step();
    }

    PanelButton::PanelButton() {
        momentary = true;
        showLook(themeBuilder.buttons);
    }
    void PanelButton::setLatch(bool latching) {
        latch = latching;
        momentary = !latching;
    }
    bool PanelButton::isPressed() const { return shownFrame(*this) == 1; }
    void PanelButton::setSamplePressed(bool pressed) {
        sw->setSvg(frames[pressed ? 1 : 0]);
        fb->setDirty();
    }
    void PanelButton::showLook(ComponentLook look) {
        const bool pressed = isPressed();
        shown = look;
        frames.clear();
        for (int f = 0; f < 2; ++f) {
            if (look == ComponentLook::Rack) addFrame(rackSvg("VCVButton_" + std::to_string(f) + ".svg"));
            else addFrame(ownSvg("button", framesVariant(look), f));
        }
        sw->setSvg(frames[pressed ? 1 : 0]);
        fb->setDirty();
    }
    void PanelButton::step() {
        if (themeBuilder.buttons != shown) showLook(themeBuilder.buttons);
        SvgSwitch::step();
    }

    namespace {
        const float kSampleGapMM = 2.f, kSampleRowGapMM = 4.f, kSamplesTopMM = 18.f;
        // A sample's size in mm
        rack::math::Vec sampleSize(const ComponentSample& s) {
            switch (s.kind) {
                case ComponentSample::Kind::Knob: return rack::math::Vec(kTrimpotMM, kTrimpotMM);
                case ComponentSample::Kind::Jack: return rack::math::Vec(kJackMM, kJackMM);
                case ComponentSample::Kind::Screw: return rack::math::Vec(kScrewMM, kScrewMM);
                case ComponentSample::Kind::Light: return rack::math::Vec(kSmallLightMM, kSmallLightMM);
                case ComponentSample::Kind::Button: return rack::math::Vec(kButtonMM, kButtonMM);
                case ComponentSample::Kind::Switch: return switchSizeMM(s.positions, s.sideways);
            }
            return rack::math::Vec();
        }
        // The rows of samples, each by its samples' kinds and states, before they're placed
        std::vector<std::vector<ComponentSample>> sampleRows() {
            using K = ComponentSample::Kind;
            const auto sample = [](K kind, int state, int positions, bool sideways) {
                ComponentSample s;
                s.kind = kind;
                s.x = s.y = 0.f;
                s.state = state;
                s.positions = positions;
                s.sideways = sideways;
                return s;
            };
            std::vector<std::vector<ComponentSample>> rows(5);
            rows[0] = {sample(K::Knob, 0, 0, false), sample(K::Jack, 0, 0, false), sample(K::Screw, 0, 0, false)};
            rows[1] = {sample(K::Light, 0, 0, false), sample(K::Light, 1, 0, false), sample(K::Button, 0, 0, false),
                       sample(K::Button, 1, 0, false), sample(K::Button, 2, 0, false)};
            for (int p = 0; p < 2; ++p) rows[2].push_back(sample(K::Switch, p, 2, false));
            for (int p = 0; p < 3; ++p) rows[2].push_back(sample(K::Switch, p, 3, false));
            for (int p = 0; p < 2; ++p) rows[3].push_back(sample(K::Switch, p, 2, true));
            for (int p = 0; p < 3; ++p) rows[4].push_back(sample(K::Switch, p, 3, true));
            return rows;
        }
        float rowWidth(const std::vector<ComponentSample>& row) {
            float w = kSampleGapMM * (float)(row.size() - 1);
            for (const ComponentSample& s : row) w += sampleSize(s).x;
            return w;
        }
    }

    std::vector<ComponentSample> testComponentSamples() {
        std::vector<ComponentSample> samples;
        float top = kSamplesTopMM;
        for (std::vector<ComponentSample>& row : sampleRows()) {
            float height = 0.f;
            for (const ComponentSample& s : row) height = std::max(height, sampleSize(s).y);
            float x = -rowWidth(row) * 0.5f;
            for (ComponentSample& s : row) {
                const rack::math::Vec size = sampleSize(s);
                s.x = x + size.x * 0.5f;
                s.y = top + height * 0.5f;
                x += size.x + kSampleGapMM;
                samples.push_back(s);
            }
            top += height + kSampleRowGapMM;
        }
        return samples;
    }
    int testComponentsHp() {
        float widest = 0.f;
        for (const std::vector<ComponentSample>& row : sampleRows()) widest = std::max(widest, rowWidth(row));
        return (int)std::ceil((widest + 2.f * kSideMarginMM) / kHpMM);
    }

    rack::widget::Widget* createSampleWidget(const ComponentSample& sample, rack::math::Vec centre, const hi::ui::ThemePick* module) {
        using K = ComponentSample::Kind;
        switch (sample.kind) {
            case K::Knob: {
                auto* knob = rack::createWidgetCentered<PanelKnob>(centre);
                knob->themePick = module;
                knob->setSampleAngle(0.f);
                return knob;
            }
            case K::Jack: {
                auto* jack = rack::createWidgetCentered<PanelJack>(centre);
                jack->themePick = module;
                return jack;
            }
            case K::Screw: {
                auto* screw = rack::createWidgetCentered<PanelScrew>(centre);
                screw->themePick = module;
                return screw;
            }
            case K::Light: {
                auto* light = rack::createWidgetCentered<PanelLight<rack::componentlibrary::GreenLight>>(centre);
                light->sampleBrightness = (float)sample.state;
                return light;
            }
            case K::Button: {
                auto* button = rack::createWidgetCentered<PanelLightButton<rack::componentlibrary::GreenLight>>(centre);
                button->setLatch(true);
                button->light->sampleBrightness = sample.state > 0 ? 1.f : 0.f;
                button->setSamplePressed(sample.state == 2);
                return button;
            }
            case K::Switch: {
                PanelSwitch* s;
                if (sample.positions == 2) s = sample.sideways ? (PanelSwitch*)new PanelSideSwitch2 : new PanelSwitch2;
                else s = sample.sideways ? (PanelSwitch*)new PanelSideSwitch3 : new PanelSwitch3;
                s->box.pos = centre.minus(s->box.size.div(2.f));
                s->setSamplePosition(sample.state);
                return s;
            }
        }
        return nullptr;
    }
}}} // namespace hi::ui::layout
