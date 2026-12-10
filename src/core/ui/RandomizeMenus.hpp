#pragma once
/*
 * RandomizeMenus.hpp — the knobs' Randomize sections and the module menu's Randomize submenu, as free functions taking
 * the knob settings of the core's randomizer (Randomizer.hpp) they show and set, so a module with slew, offset and
 * shape knobs builds them, and the module harness drives their items without a window.
 */
#include "MenuHelpers.hpp"
#include "../Randomizer.hpp"
#include "../TuningModel.hpp"

namespace hi { namespace ui {
    using Menu = rack::ui::Menu;

    // Channel `c`'s slew knob of `count` channels: its Randomize section (Randomize per knob in docs/design.md), its
    // range as times, as the knob shows its own, per octave unless `constantTime`, the channel's Constant time, is on,
    // and "Apply to ▸", which gives the section to the slew knobs of the set or the channel picked (Apply to).
    void appendSlewRandomizeItems(Menu* menu, hi::dsp::KnobRandomize* slews, int count, int c, const bool* constantTime);
    // Channel `c`'s offset knob of `count` channels: its Randomize section, its range in whole steps of the playing
    // tuning, and "Apply to ▸", which gives the section to the offset knobs of the set or the channel picked.
    void appendOffsetRandomizeItems(Menu* menu, hi::dsp::KnobRandomize* offsets, int count, int c,
                                    const hi::dsp::TuningModel& tuning);
    // Shape `k` of the rise and fall shapes: its Randomize section, its range from -1 to 1, and "Apply to both shapes",
    // which gives the section to the other shape.
    void appendShapeRandomizeItems(Menu* menu, hi::dsp::KnobRandomize* shapes, int k);
    // The module menu's "Randomize" submenu: a batch menu each for the slews, the offsets and the shapes, whose rows turn
    // the "Please randomize me :)" tick of all, the odd or the even channels' knobs on or off, or both shapes', and whose
    // values say whether every knob of the kind is ticked (Batch ticks in docs/design.md).
    void appendRandomizeMenu(Menu* menu, hi::dsp::KnobRandomizeSettings& knobs);
}} // namespace hi::ui
