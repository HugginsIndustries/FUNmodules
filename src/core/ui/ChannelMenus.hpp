#pragma once
/*
 * ChannelMenus.hpp — the menus for the channels' settings, as free functions taking the settings they show and set: a
 * channel's knobs' "Apply to ▸", its slew options in its TIME knobs' menus and its depth items in its DEPTH knob's, and
 * its Change gate length and the copy in its display's, from its ChannelSettings and, for the copy, its colors, whose
 * "Apply to ▸" items go through the channel sets of MenuHelpers.hpp. A module adds Rack's own knob items before a
 * knob's and passes what writes its knobs, such as giving a knob's value to another channel, as a callback, so the
 * knobs stay the module's. The module harness builds them and drives their items without a window.
 */
#include "MenuHelpers.hpp"
#include "../QuantaSettings.hpp"
#include "../DisplayColors.hpp"
#include <functional>
#include <string>

namespace hi { namespace ui {
    using Menu = rack::ui::Menu;

    // Channel `c`'s "Apply to ▸" for one of its knobs, of `count` channels: each row calls give(other) for each channel
    // of its set, which gives the knob's value to that channel, and its undo steps read "Apply ", the knob's `words`
    // and " to", then the set, such as "Apply slew rise time to Odd" (Batch menus in docs/design.md).
    hi::ui::menu::StayOpenItem* createKnobApplyToItem(const std::string& words, int count, int c,
                                                      std::function<void(int)> give);
    // Channel `c`'s "Apply to ▸" for its DEPTH knob, as createKnobApplyToItem's, whose rows give the channel's Depth in
    // steps and Steps stay in scale with the knob, since its turn is another depth in the other mode (Vibrato in
    // docs/design.md).
    hi::ui::menu::StayOpenItem* createDepthApplyToItem(const std::string& words, hi::dsp::ChannelSettings* channels,
                                                       int count, int c, std::function<void(int)> give);
    // Why "Every note" is greyed outside Slew → Quantize: every note glides through the quantizer, so it needs the slew
    // before it.
    constexpr const char* kEveryNoteReason = "Needs Slew → Quantize";
    // Why "Steps stay in scale" is greyed while Depth in steps is off.
    constexpr const char* kStepsInScaleReason = "Needs Depth in steps";

    // Channel `c`'s slew options in its `direction` TIME knob's menu, of `count` channels: a "Slew options" section with
    // the direction's "Every note", greyed with its reason (kEveryNoteReason) outside Slew → Quantize, which
    // `quantizer` sets, and its "Constant time", then "Apply to ▸", which gives both to the channels of the set or the
    // channel picked. Each undo step takes the direction, such as "Rise Constant time" or "Apply rise slew options to
    // Odd" (Slew options in docs/design.md).
    void appendSlewOptionItems(Menu* menu, hi::dsp::ChannelSettings* channels, int count, int c,
                               hi::dsp::SlewDirection direction, const hi::dsp::QuantizerSettings& quantizer);
    // Channel `c`'s depth items in its DEPTH knob's menu, under its "Apply to ▸": "Depth in steps", whose switch calls
    // convertKnob(toSteps) first, which converts the knob's depth to the other range, so both are one undo step, and
    // "Steps stay in scale", greyed with its reason (kStepsInScaleReason) while Depth in steps is off (Vibrato in
    // docs/design.md).
    void appendDepthItems(Menu* menu, hi::dsp::ChannelSettings* channels, int c, std::function<void(bool)> convertKnob);
    // Channel `c`'s Change gate section in its display's menu, of `count` channels: the "Length" slider of the gate its
    // CHANGE sends, 1 ms to 2 s on a log taper (LogTimeMenuQuantity), each drag one undo step, "Change gate length",
    // then "Apply to ▸", which gives the length to the channels of the set or the channel picked, its steps such as
    // "Apply change gate length to Odd" (Change gates in docs/design.md).
    void appendChangeGateItems(Menu* menu, hi::dsp::ChannelSettings* channels, int count, int c);
    // Channel `c`'s "Copy settings to ▸" of `count` channels, for its display's menu: gives the channel's every setting
    // to the channels of the set or the channel picked, its settings through copyChannelSettings and its two colors
    // through copyChannelColors, and calls copyKnobs(c, other) for each, so the module copies the knobs it owns (Copy a
    // channel in docs/design.md). Its rows' undo steps read such as "Copy settings to Ch. 2".
    hi::ui::menu::StayOpenItem* createCopySettingsItem(hi::dsp::QuantaSettings& settings, hi::ui::DisplayColors& colors, int count, int c,
                                                       std::function<void(int, int)> copyKnobs);
}} // namespace hi::ui
