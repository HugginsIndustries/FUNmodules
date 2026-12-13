#include "ChannelMenus.hpp"
#include "Quantities.hpp"
#include <utility>

namespace hi { namespace ui {

// Channel `c`'s "Apply to ▸" of `count` channels, titled `text`: All, Odd, Even and each other channel, each row
// calling give(other) for each channel of its set (Batch menus in docs/design.md).
static hi::ui::menu::StayOpenItem* applyToItem(const char* text, int count, int c, std::function<void(int)> give) {
    return hi::ui::menu::createApplyToItem(text, hi::ui::menu::channelSets(count), count, c, std::move(give));
}

hi::ui::menu::StayOpenItem* createKnobApplyToItem(const std::string& words, int count, int c,
                                                  std::function<void(int)> give) {
    return applyToItem("Apply to", count, c, std::move(give))->withStepName("Apply " + words + " to");
}

hi::ui::menu::StayOpenItem* createDepthApplyToItem(const std::string& words, hi::dsp::ChannelSettings* channels,
                                                   int count, int c, std::function<void(int)> give) {
    return createKnobApplyToItem(words, count, c, [channels, c, give](int other){
        give(other);
        channels[other].depthInSteps = channels[c].depthInSteps;
        channels[other].stepsInScale = channels[c].stepsInScale;
    });
}

void appendSlewOptionItems(Menu* menu, hi::dsp::ChannelSettings* channels, int count, int c,
                           hi::dsp::SlewDirection direction, const hi::dsp::QuantizerSettings& quantizer) {
    hi::dsp::ChannelSettings* ch = &channels[c];
    const hi::dsp::QuantizerSettings* q = &quantizer;
    const int d = direction;
    // The same items sit in both TIME knobs' menus, so their undo steps take the knob's direction
    const std::string way = direction == hi::dsp::kRise ? "Rise" : "Fall";
    hi::ui::menu::addSection(menu, "Slew options");
    // Every note glides through the quantizer, so it needs the slew before it
    menu->addChild(hi::ui::menu::createBoolPtrItem("Every note", &ch->everyNote[d])->enabledWhen(
        [q]{ return q->position == hi::dsp::QuantizerSettings::Post; }, "Needs Slew → Quantize")->withStepName(way + " Every note"));
    menu->addChild(hi::ui::menu::createBoolPtrItem("Constant time", &ch->constantTime[d])->withStepName(way + " Constant time"));
    menu->addChild(applyToItem("Apply to", count, c, [channels, c, d](int other){
        channels[other].everyNote[d] = channels[c].everyNote[d];
        channels[other].constantTime[d] = channels[c].constantTime[d];
    })->withStepName("Apply " + std::string(direction == hi::dsp::kRise ? "rise" : "fall") + " slew options to"));
}

void appendDepthItems(Menu* menu, hi::dsp::ChannelSettings* channels, int c, std::function<void(bool)> convertKnob) {
    hi::dsp::ChannelSettings* ch = &channels[c];
    menu->addChild(hi::ui::menu::createCheckItem("Depth in steps", "", [ch]{ return ch->depthInSteps; }, [ch, convertKnob]{
        convertKnob(!ch->depthInSteps);
        ch->depthInSteps = !ch->depthInSteps;
    }));
    menu->addChild(hi::ui::menu::createBoolPtrItem("Steps stay in scale", &ch->stepsInScale)->enabledWhen(
        [ch]{ return ch->depthInSteps; }, "Needs Depth in steps"));
}

void appendChangeGateItems(Menu* menu, hi::dsp::ChannelSettings* channels, int count, int c) {
    hi::ui::menu::addSection(menu, "Change gate");
    hi::ui::menu::addSlider(menu, new LogTimeMenuQuantity(&channels[c].changeGateSec, hi::dsp::kMinChangeGateSec,
                                                          hi::dsp::kMaxChangeGateSec, hi::dsp::kDefaultChangeGateSec, "Length"),
                            "Change gate length");
    menu->addChild(applyToItem("Apply to", count, c, [channels, c](int other){
        channels[other].changeGateSec = channels[c].changeGateSec;
    })->withStepName("Apply change gate length to"));
}

hi::ui::menu::StayOpenItem* createCopySettingsItem(hi::dsp::QuantaSettings& settings, hi::ui::DisplayColors& colors, int count, int c,
                                                   std::function<void(int, int)> copyKnobs) {
    hi::dsp::QuantaSettings* s = &settings;
    hi::ui::DisplayColors* channelColors = &colors;
    return applyToItem("Copy settings to", count, c, [s, channelColors, c, copyKnobs](int other){
        hi::dsp::copyChannelSettings(*s, c, other);
        hi::ui::copyChannelColors(*channelColors, c, other);
        copyKnobs(c, other);
    });
}

}} // namespace hi::ui
