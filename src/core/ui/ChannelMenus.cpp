#include "ChannelMenus.hpp"
#include "../ChannelSets.hpp"
#include "../TuningTable.hpp"
#include <cstdlib>
#include <string>

namespace hi { namespace ui {

// Whether a channel's shift reads in octaves, in a tuning whose period is an octave, or in periods in other
// tunings (Period shift in docs/design.md). The tuning can't change while a knob's menu is open, so the menus
// read it when they're built.
static bool shiftsByOctave(const hi::dsp::TuningModel& tuning) { return hi::dsp::periodIsOctave(tuning.latest().periodCents); }

// The word every shift item counts in: "oct" in an octave tuning, and "period" in others.
static const char* shiftWord(bool octave) { return octave ? "oct" : "period"; }

// A shift of `periods` as its rows and value show it: "+1 oct", or "+1 period" and "-2 periods", and "0".
static std::string periodShiftText(int periods, bool octave) {
    if (periods == 0) return "0";
    const bool plural = !octave && std::abs(periods) != 1;
    return rack::string::f("%+d %s%s", periods, shiftWord(octave), plural ? "s" : "");
}

void appendPeriodShiftItems(Menu* menu, hi::dsp::ChannelSettings& channel, const hi::dsp::TuningModel& tuning) {
    const bool octave = shiftsByOctave(tuning);
    hi::dsp::ChannelSettings* ch = &channel;
    menu->addChild(hi::ui::menu::createItem(std::string("Reset this channel's ") + shiftWord(octave) + " shift", "",
        [ch]{ ch->periodShift = 0; }));
    menu->addChild(hi::ui::menu::createSubmenuItem(octave ? "Octave shift" : "Period shift", [ch, octave](rack::ui::Menu* sm){
        for (int o = -5; o <= 5; ++o) {
            sm->addChild(hi::ui::menu::createCheckItem(o == 0 ? std::string("0 (default)") : periodShiftText(o, octave), "",
                [ch, o]{ return ch->periodShift == o; },
                [ch, o]{ ch->periodShift = o; }));
        }
    })->withValue([ch, octave]{
        const int o = ch->periodShift;
        return (o < -5 || o > 5) ? std::string() : periodShiftText(o, octave);
    }));
}

void appendResetAllShiftsItem(Menu* menu, hi::dsp::ChannelSettings* channels, int count,
                              const hi::dsp::TuningModel& tuning) {
    menu->addChild(hi::ui::menu::createItem(std::string("Reset all ") + shiftWord(shiftsByOctave(tuning)) + " shifts", "",
        [channels, count]{
            hi::dsp::forEachChannel(hi::dsp::allChannels(count), count, [channels](int c){ channels[c].periodShift = 0; });
        }));
}

// An offset knob's snap mode, by ChannelSettings::offsetSnap: each row, and the value its submenu's parent shows,
// the same in a channel's own menu and in the Global offset knob's batch menu.
struct SnapMode { const char* row; const char* value; };
static const SnapMode kSnapModes[] = {
    {"Voltage (±10 V)", "Voltage"},
    {"Semitones (EDO/non-octave accurate)", "Semitones"},
    {"Cents (1/1200 V)", "Cents"},
};
static const int kSnapModeCount = (int)(sizeof(kSnapModes) / sizeof(kSnapModes[0]));

// A snap mode submenu titled `text`, ticking the mode `mode` returns and calling set(m) for the row picked.
static hi::ui::menu::StayOpenItem* createSnapMenu(std::string text, std::function<int()> mode, std::function<void(int)> set) {
    return hi::ui::menu::createSubmenuItem(std::move(text), [mode, set](rack::ui::Menu* sm){
        for (int m = 0; m < kSnapModeCount; ++m) {
            sm->addChild(hi::ui::menu::createCheckItem(kSnapModes[m].row, "",
                [mode, m]{ return mode() == m; },
                [set, m]{ set(m); }));
        }
    })->withValue([mode]{
        const int m = mode();
        return std::string(m >= 0 && m < kSnapModeCount ? kSnapModes[m].value : "");
    });
}

void appendChannelSlewItems(Menu* menu, hi::dsp::ChannelSettings& channel) {
    hi::dsp::ChannelSettings* ch = &channel;
    hi::ui::menu::addSection(menu, "Slew Processing");
    menu->addChild(hi::ui::menu::createCheckItem("Slew processing enabled", "",
        [ch]{ return ch->slew; },
        [ch]{ ch->slew = !ch->slew; }));
}

void appendChannelOffsetItems(Menu* menu, hi::dsp::ChannelSettings& channel, const hi::dsp::TuningModel& tuning) {
    hi::dsp::ChannelSettings* ch = &channel;
    hi::ui::menu::addSection(menu, "Controls");
    // The input's scale and offset before the Range stage, bound directly to the channel's settings
    hi::ui::menu::addSlider(menu, new FloatMenuQuantity(&ch->preScale, -10.0f, 10.0f, 1.0f, "Scale (attenuverter)", " ×", 2));
    hi::ui::menu::addSlider(menu, new FloatMenuQuantity(&ch->preOffset, -10.0f, 10.0f, 0.0f, "Offset (post-scale)", " V", 2));
    menu->addChild(createSnapMenu("Offset knob snap mode",
        [ch]{ return ch->offsetSnap; },
        [ch](int m){ ch->offsetSnap = m; }));

    hi::ui::menu::addSection(menu, "Quantization");
    menu->addChild(hi::ui::menu::createCheckItem("Quantize to scale", "",
        [ch]{ return ch->quantize; },
        [ch]{ ch->quantize = !ch->quantize; }));
    appendPeriodShiftItems(menu, channel, tuning);
}

void appendGlobalSlewItems(Menu* menu, hi::dsp::GlobalKnobSettings& globals, hi::dsp::ChannelSettings* channels,
                           int count, std::function<void()> resetSlews) {
    hi::ui::menu::addSection(menu, "Controls");
    menu->addChild(hi::ui::menu::createItem("Set all slews to 0", "", std::move(resetSlews)));

    hi::ui::menu::addSection(menu, "Dual-mode: Global Slew");
    menu->addChild(hi::ui::menu::createBoolPtrItem("Attenuverter always on", &globals.attenuverterAlwaysOn));
    menu->addChild(hi::ui::menu::createBoolPtrItem("Global slew always on", &globals.slewAddAlwaysOn));

    menu->addChild(new rack::ui::MenuSeparator);
    menu->addChild(hi::ui::menu::createOnOffBatchItem("Batch: Slew processing", hi::ui::menu::channelSets(count), count,
        [channels](int c, bool on){ channels[c].slew = on; }));
}

void appendGlobalOffsetItems(Menu* menu, hi::dsp::GlobalKnobSettings& globals, hi::dsp::ChannelSettings* channels,
                             int count, const hi::dsp::TuningModel& tuning, std::function<void()> resetOffsets) {
    hi::dsp::GlobalKnobSettings* g = &globals;
    hi::ui::menu::addSection(menu, "Controls");
    // The Global offset knob's own unit, and every channel's offset knob's with it
    menu->addChild(createSnapMenu("Batch: Offset knob snap mode",
        [g]{ return g->offsetSnap; },
        [g, channels, count](int m){
            g->offsetSnap = m;
            hi::dsp::forEachChannel(hi::dsp::allChannels(count), count, [channels, m](int c){ channels[c].offsetSnap = m; });
        }));
    menu->addChild(hi::ui::menu::createItem("Set all offsets to 0", "", std::move(resetOffsets)));

    hi::ui::menu::addSection(menu, "Quantization");
    menu->addChild(hi::ui::menu::createOnOffBatchItem("Batch: Quantize to scale", hi::ui::menu::channelSets(count), count,
        [channels](int c, bool on){ channels[c].quantize = on; }));
    appendResetAllShiftsItem(menu, channels, count, tuning);

    hi::ui::menu::addSection(menu, "Dual-mode: Global Offset");
    menu->addChild(hi::ui::menu::createBoolPtrItem("Global offset always on", &globals.globalOffsetAlwaysOn));
    menu->addChild(hi::ui::menu::createBoolPtrItem("Range offset always on", &globals.rangeOffsetAlwaysOn));
}

}} // namespace hi::ui
