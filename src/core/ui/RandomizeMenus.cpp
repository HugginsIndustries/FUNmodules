#include "RandomizeMenus.hpp"
#include "Quantities.hpp"
#include <string>
#include <utility>
#include <vector>

namespace hi { namespace ui {

// A knob's Randomize section: its tick, its Amount and Chance sliders, from 0 to 100%, and its range's sliders,
// `minEnd` and `maxEnd`. The sliders' texts say nothing without the section's name, so their undo steps take it, such as
// "Randomize Amount" (Menu changes undo in docs/design.md).
static void appendSection(Menu* menu, hi::dsp::KnobRandomize& k, rack::Quantity* minEnd, rack::Quantity* maxEnd) {
    hi::ui::menu::addSection(menu, "Randomize");
    menu->addChild(hi::ui::menu::createBoolPtrItem("Please randomize me :)", &k.on));
    hi::ui::menu::addSlider(menu, new PercentMenuQuantity(&k.amount, "Amount", /*default*/100.f, /*precision*/3), "Randomize Amount");
    hi::ui::menu::addSlider(menu, new PercentMenuQuantity(&k.chance, "Chance", /*default*/100.f, /*precision*/3), "Randomize Chance");
    hi::ui::menu::addSlider(menu, minEnd, "Randomize Min");
    hi::ui::menu::addSlider(menu, maxEnd, "Randomize Max");
}

// Channel `c`'s "Apply to ▸" of `count` channels, giving its Randomize section to the same kind of knob of each
// channel of the set or the channel picked (Apply to in docs/design.md).
static hi::ui::menu::StayOpenItem* applyToItem(hi::dsp::KnobRandomize* knobs, int count, int c) {
    return hi::ui::menu::createApplyToItem("Apply to", hi::ui::menu::channelSets(count), count, c,
        [knobs, c](int other){ knobs[other] = knobs[c]; })->withStepName("Apply randomize settings to");
}

void appendSlewRandomizeItems(Menu* menu, hi::dsp::KnobRandomize* slews, int count, int c, const bool* constantTime) {
    appendSection(menu, slews[c], new SlewRangeQuantity(&slews[c], false, constantTime),
                  new SlewRangeQuantity(&slews[c], true, constantTime));
    menu->addChild(applyToItem(slews, count, c));
}

void appendOffsetRandomizeItems(Menu* menu, hi::dsp::KnobRandomize* offsets, int count, int c,
                                const hi::dsp::TuningModel& tuning) {
    appendSection(menu, offsets[c], new OffsetRangeQuantity(&offsets[c], false, &tuning),
                  new OffsetRangeQuantity(&offsets[c], true, &tuning));
    menu->addChild(applyToItem(offsets, count, c));
}

void appendShapeRandomizeItems(Menu* menu, hi::dsp::KnobRandomize* shapes, int k) {
    appendSection(menu, shapes[k], new RangeEndQuantity(&shapes[k], false, hi::dsp::kShapeTravel),
                  new RangeEndQuantity(&shapes[k], true, hi::dsp::kShapeTravel));
    const int other = k == hi::dsp::kRiseShape ? hi::dsp::kFallShape : hi::dsp::kRiseShape;
    menu->addChild(hi::ui::menu::createItem("Apply to both shapes", "", [shapes, k, other]{ shapes[other] = shapes[k]; })
                       ->withStepName("Apply randomize settings to both shapes"));
}

// Whether every one, or any one, of `count` knobs is ticked.
static bool allTicked(const hi::dsp::KnobRandomize* knobs, int count) {
    for (int i = 0; i < count; ++i) if (!knobs[i].on) return false;
    return true;
}
static bool anyTicked(const hi::dsp::KnobRandomize* knobs, int count) {
    for (int i = 0; i < count; ++i) if (knobs[i].on) return true;
    return false;
}

// A kind's batch menu, as the slews' "Batch: Slew processing" is (Batch menus in docs/design.md): its sets' rows turn
// the "Please randomize me :)" tick of exactly their knobs on, then off, each one undo step named by its path, such as
// "Randomize Offsets Odd on". Its value is "On" while every knob of the kind is ticked, "Some" while only some are, and
// "Off" while none is.
static hi::ui::menu::StayOpenItem* batchItem(const char* text, std::vector<hi::ui::menu::ChannelSet> sets,
                                             hi::dsp::KnobRandomize* knobs, int count) {
    return hi::ui::menu::createOnOffBatchItem(text, std::move(sets), count, [knobs](int c, bool on){ knobs[c].on = on; })
        ->withValue([knobs, count]{
            return std::string(allTicked(knobs, count) ? "On" : (anyTicked(knobs, count) ? "Some" : "Off"));
        });
}

void appendRandomizeMenu(Menu* menu, hi::dsp::KnobRandomizeSettings& knobs) {
    hi::dsp::KnobRandomizeSettings* s = &knobs;
    struct Kind { const char* name; hi::dsp::KnobRandomize* knobs; int count; };
    const Kind kinds[] = {{"Slews", s->slews, hi::dsp::kChannelCount}, {"Offsets", s->offsets, hi::dsp::kChannelCount},
                          {"Shapes", s->shapes, hi::dsp::kShapeCount}};
    menu->addChild(hi::ui::menu::createSubmenuItem("Randomize", [s](Menu* sm){
        // The slews and offsets by All, Odd and Even, and the two shapes together
        sm->addChild(batchItem("Slews", hi::ui::menu::channelSets(hi::dsp::kChannelCount), s->slews, hi::dsp::kChannelCount));
        sm->addChild(batchItem("Offsets", hi::ui::menu::channelSets(hi::dsp::kChannelCount), s->offsets, hi::dsp::kChannelCount));
        sm->addChild(batchItem("Shapes", {{"All", hi::dsp::allChannels(hi::dsp::kShapeCount)}}, s->shapes, hi::dsp::kShapeCount));
    })->withValue([kinds]{
        // The kinds every knob of which is ticked, "Some" when only some knobs are, and "Off" when none is
        std::string value;
        bool any = false;
        for (const Kind& k : kinds) {
            if (allTicked(k.knobs, k.count)) value += (value.empty() ? "" : ", ") + std::string(k.name);
            any = any || anyTicked(k.knobs, k.count);
        }
        return !value.empty() ? value : (any ? std::string("Some") : std::string("Off"));
    }));
}

}} // namespace hi::ui
