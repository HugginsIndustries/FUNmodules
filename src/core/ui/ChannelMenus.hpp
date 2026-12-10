#pragma once
/*
 * ChannelMenus.hpp — the knobs' menus for the channels' settings, as free functions taking the settings they show
 * and set: a channel's own items, from its ChannelSettings, and the Global knobs' items, from GlobalKnobSettings and
 * every channel's settings with their count, whose batch menus go through the channel sets of MenuHelpers.hpp. A
 * module adds Rack's own knob items before them and passes what writes its knobs, such as resetting every slew
 * knob, as a callback, so the knobs stay the module's. The module harness builds them and drives their items without
 * a window.
 */
#include "MenuHelpers.hpp"
#include "../QuantaSettings.hpp"
#include "../Randomizer.hpp"
#include "../TuningModel.hpp"
#include <functional>

namespace hi { namespace ui {
    using Menu = rack::ui::Menu;

    // Channel `c`'s slew knob of `count` channels: its "Slew processing enabled" item, and its slew options, "Every
    // note", greyed with its reason outside Slew → Quantize, which `quantizer` sets, and "Constant time", with "Apply
    // to ▸", which gives all three to the channels of the set or the channel picked (Slew options in docs/design.md).
    void appendChannelSlewItems(Menu* menu, hi::dsp::ChannelSettings* channels, int count, int c,
                                const hi::dsp::QuantizerSettings& quantizer);
    // A channel's offset knob: its Scale slider and its period shift items.
    void appendChannelOffsetItems(Menu* menu, hi::dsp::ChannelSettings& channel, const hi::dsp::TuningModel& tuning);
    // Channel `c`'s quantize strength of `count` channels: its slider, 0 to 100%, and "Apply to ▸", which gives the
    // strength to the channels of the set or the channel picked (Quantize strength in docs/design.md).
    void appendStrengthItems(Menu* menu, hi::dsp::ChannelSettings* channels, int count, int c);
    // Channel `c`'s detune of `count` channels: its slider in cents and "Apply to ▸", which gives the detune to the
    // channels of the set or the channel picked (Detune in docs/design.md).
    void appendDetuneItems(Menu* menu, hi::dsp::ChannelSettings* channels, int count, int c);
    // Channel `c`'s vibrato of `count` channels: On, its Rate, Depth and Delay sliders, and "Apply to ▸", which gives
    // all four to the channels of the set or the channel picked (Vibrato in docs/design.md).
    void appendVibratoItems(Menu* menu, hi::dsp::ChannelSettings* channels, int count, int c);
    // Channel `c`'s last section of `count` channels: "Apply all settings to ▸", which gives the channel's every setting
    // to the channels of the set or the channel picked, its settings through copyChannelSettings and its knobs'
    // Randomize sections through copyChannelRandomize, and calls copyKnobs(c, other) for each, so the module copies
    // the knobs it owns (Copy a channel in docs/design.md).
    void appendCopyChannelItems(Menu* menu, hi::dsp::QuantaSettings& settings, hi::dsp::KnobRandomizeSettings& randomize,
                                int count, int c, std::function<void(int, int)> copyKnobs);
    // A channel's period shift items: its reset, and its submenu from -5 to +5, which read "Octave shift" or "Period
    // shift" as the playing tuning's period is, every frame, so they follow an undo (Period shift in docs/design.md).
    void appendPeriodShiftItems(Menu* menu, hi::dsp::ChannelSettings& channel, const hi::dsp::TuningModel& tuning);
    // The reset of every channel's shift, named in the same word as each channel's items.
    void appendResetAllShiftsItem(Menu* menu, hi::dsp::ChannelSettings* channels, int count,
                                  const hi::dsp::TuningModel& tuning);
    // The Global slew knob: "Set all slews to 0", which calls `resetSlews`, its always-on items, and the batch menu of
    // the channels' slew.
    void appendGlobalSlewItems(Menu* menu, hi::dsp::GlobalKnobSettings& globals, hi::dsp::ChannelSettings* channels,
                               int count, std::function<void()> resetSlews);
    // The Global offset knob: "Set all offsets to 0", which calls `resetOffsets`, the reset of every shift, and its
    // always-on items.
    void appendGlobalOffsetItems(Menu* menu, hi::dsp::GlobalKnobSettings& globals, hi::dsp::ChannelSettings* channels,
                                 int count, const hi::dsp::TuningModel& tuning, std::function<void()> resetOffsets);
}} // namespace hi::ui
