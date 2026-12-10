#include "ChannelMenus.hpp"
#include "../ChannelSets.hpp"
#include "../TuningTable.hpp"
#include <cstdlib>
#include <string>
#include <utility>

namespace hi { namespace ui {

// Whether a channel's shift reads in octaves, in a tuning whose period is an octave, or in periods in other
// tunings (Period shift in docs/design.md). The shift items read it every frame, since Ctrl+Z can change the tuning
// while a knob's menu is open, so they follow it, their undo steps' names with them (Menus stay open).
static bool shiftsByOctave(const hi::dsp::TuningModel* tuning) { return hi::dsp::periodIsOctave(tuning->latest().periodCents); }

// The word every shift item counts in: "oct" in an octave tuning, and "period" in others.
static const char* shiftWord(bool octave) { return octave ? "oct" : "period"; }

// A shift of `periods` as its rows and value show it: "+1 oct", or "+1 period" and "-2 periods", and "0".
static std::string periodShiftText(int periods, bool octave) {
    if (periods == 0) return "0";
    const bool plural = !octave && std::abs(periods) != 1;
    return rack::string::f("%+d %s%s", periods, shiftWord(octave), plural ? "s" : "");
}

void appendPeriodShiftItems(Menu* menu, hi::dsp::ChannelSettings& channel, const hi::dsp::TuningModel& tuning) {
    const hi::dsp::TuningModel* tm = &tuning;
    hi::dsp::ChannelSettings* ch = &channel;
    hi::ui::menu::StayOpenItem* reset = hi::ui::menu::createItem("", "", [ch]{ ch->periodShift = 0; });
    reset->getText = [tm]{ return std::string("Reset this channel's ") + shiftWord(shiftsByOctave(tm)) + " shift"; };
    menu->addChild(reset);
    hi::ui::menu::StayOpenItem* shift = hi::ui::menu::createSubmenuItem("", [ch, tm](rack::ui::Menu* sm){
        for (int o = -5; o <= 5; ++o) {
            hi::ui::menu::StayOpenItem* row = hi::ui::menu::createCheckItem("", "",
                [ch, o]{ return ch->periodShift == o; },
                [ch, o]{ ch->periodShift = o; });
            row->getText = [tm, o]{ return o == 0 ? std::string("0 (default)") : periodShiftText(o, shiftsByOctave(tm)); };
            sm->addChild(row);
        }
    })->withValue([ch, tm]{
        const int o = ch->periodShift;
        return (o < -5 || o > 5) ? std::string() : periodShiftText(o, shiftsByOctave(tm));
    });
    shift->getText = [tm]{ return std::string(shiftsByOctave(tm) ? "Octave shift" : "Period shift"); };
    menu->addChild(shift);
}

void appendResetAllShiftsItem(Menu* menu, hi::dsp::ChannelSettings* channels, int count,
                              const hi::dsp::TuningModel& tuning) {
    const hi::dsp::TuningModel* tm = &tuning;
    hi::ui::menu::StayOpenItem* resetAll = hi::ui::menu::createItem("", "", [channels, count]{
        hi::dsp::forEachChannel(hi::dsp::allChannels(count), count, [channels](int c){ channels[c].periodShift = 0; });
    });
    resetAll->getText = [tm]{ return std::string("Reset all ") + shiftWord(shiftsByOctave(tm)) + " shifts"; };
    menu->addChild(resetAll);
}

// Channel `c`'s "Apply to ▸" of `count` channels, titled `text`: All, Odd, Even and each other channel, each row
// calling give(other) for each channel of its set (Batch menus in docs/design.md).
static hi::ui::menu::StayOpenItem* applyToItem(const char* text, int count, int c, std::function<void(int)> give) {
    return hi::ui::menu::createApplyToItem(text, hi::ui::menu::channelSets(count), count, c, std::move(give));
}

void appendChannelSlewItems(Menu* menu, hi::dsp::ChannelSettings* channels, int count, int c,
                            const hi::dsp::QuantizerSettings& quantizer) {
    hi::dsp::ChannelSettings* ch = &channels[c];
    const hi::dsp::QuantizerSettings* q = &quantizer;
    hi::ui::menu::addSection(menu, "Slew Processing");
    menu->addChild(hi::ui::menu::createCheckItem("Slew processing enabled", "",
        [ch]{ return ch->slew; },
        [ch]{ ch->slew = !ch->slew; }));
    // Every note glides through the quantizer, so it needs the slew before it
    menu->addChild(hi::ui::menu::createBoolPtrItem("Every note", &ch->everyNote)->enabledWhen(
        [q]{ return q->position == hi::dsp::QuantizerSettings::Post; }, "Needs Slew → Quantize"));
    menu->addChild(hi::ui::menu::createBoolPtrItem("Constant time", &ch->constantTime));
    menu->addChild(applyToItem("Apply to", count, c, [channels, c](int other){
        channels[other].slew = channels[c].slew;
        channels[other].everyNote = channels[c].everyNote;
        channels[other].constantTime = channels[c].constantTime;
    })->withStepName("Apply slew processing to"));
}

void appendChannelOffsetItems(Menu* menu, hi::dsp::ChannelSettings& channel, const hi::dsp::TuningModel& tuning) {
    hi::ui::menu::addSection(menu, "Controls");
    // The input's scale before the offsets, bound directly to the channel's settings
    hi::ui::menu::addSlider(menu, new FloatMenuQuantity(&channel.preScale, -10.0f, 10.0f, 1.0f, "Scale (attenuverter)", " ×", 2));
    appendPeriodShiftItems(menu, channel, tuning);
}

void appendStrengthItems(Menu* menu, hi::dsp::ChannelSettings* channels, int count, int c) {
    hi::ui::menu::addSection(menu, "Quantization");
    // 0 to 100% over the strength's 0 to 1, as the global slider shows it
    hi::ui::menu::addSlider(menu, new PercentMenuQuantity(&channels[c].quantizeStrength, "Quantize strength", /*default*/100.f, /*precision*/3));
    menu->addChild(applyToItem("Apply to", count, c,
        [channels, c](int other){ channels[other].quantizeStrength = channels[c].quantizeStrength; })->withStepName("Apply quantize strength to"));
}

void appendDetuneItems(Menu* menu, hi::dsp::ChannelSettings* channels, int count, int c) {
    hi::ui::menu::addSection(menu, "Detune");
    hi::ui::menu::addSlider(menu, new CentsMenuQuantity(&channels[c].detuneCents, -100.f, 100.f, 0.f, "Detune"));
    menu->addChild(applyToItem("Apply to", count, c,
        [channels, c](int other){ channels[other].detuneCents = channels[c].detuneCents; })->withStepName("Apply detune to"));
}

void appendVibratoItems(Menu* menu, hi::dsp::ChannelSettings* channels, int count, int c) {
    hi::dsp::VibratoSettings* v = &channels[c].vibrato;
    const hi::dsp::VibratoSettings defaults;
    // Its items' texts say nothing without the section's name, so their undo steps take it, such as "Vibrato On"
    hi::ui::menu::addSection(menu, "Vibrato");
    menu->addChild(hi::ui::menu::createBoolPtrItem("On", &v->on)->withStepName("Vibrato On"));
    hi::ui::menu::addSlider(menu, new FloatMenuQuantity(&v->rateHz, 0.1f, 20.f, defaults.rateHz, "Rate", " Hz", 3), "Vibrato Rate");
    hi::ui::menu::addSlider(menu, new CentsMenuQuantity(&v->depthCents, 0.f, 100.f, defaults.depthCents, "Depth"), "Vibrato Depth");
    hi::ui::menu::addSlider(menu, new FloatMenuQuantity(&v->delaySec, 0.f, 2.f, defaults.delaySec, "Delay", " s", 3), "Vibrato Delay");
    menu->addChild(applyToItem("Apply to", count, c,
        [channels, c](int other){ channels[other].vibrato = channels[c].vibrato; })->withStepName("Apply vibrato to"));
}

void appendCopyChannelItems(Menu* menu, hi::dsp::QuantaSettings& settings, hi::dsp::KnobRandomizeSettings& randomize,
                            int count, int c, std::function<void(int, int)> copyKnobs) {
    hi::dsp::QuantaSettings* s = &settings;
    hi::dsp::KnobRandomizeSettings* r = &randomize;
    hi::ui::menu::addSection(menu, "Copy Channel");
    menu->addChild(applyToItem("Apply all settings to", count, c, [s, r, c, copyKnobs](int other){
        hi::dsp::copyChannelSettings(*s, c, other);
        hi::dsp::copyChannelRandomize(*r, c, other);
        copyKnobs(c, other);
    }));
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
    hi::ui::menu::addSection(menu, "Controls");
    menu->addChild(hi::ui::menu::createItem("Set all offsets to 0", "", std::move(resetOffsets)));
    appendResetAllShiftsItem(menu, channels, count, tuning);

    hi::ui::menu::addSection(menu, "Dual-mode: Global Offset");
    menu->addChild(hi::ui::menu::createBoolPtrItem("Global offset always on", &globals.globalOffsetAlwaysOn));
    menu->addChild(hi::ui::menu::createBoolPtrItem("Range offset always on", &globals.rangeOffsetAlwaysOn));
}

}} // namespace hi::ui
