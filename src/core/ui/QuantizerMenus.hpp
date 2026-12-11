#pragma once
/*
 * QuantizerMenus.hpp — the menus of a module's quantizer and strum, as free functions taking the settings and the
 * tuning model they show and set, so any module with them can show them and the module harness can build them and
 * drive their items without a window: the module menu's Quantization section, and the Tuning, Root and Scale items,
 * whose submenus PolyQuanta's global strip opens (Global strip in docs/design.md). Every item is a stay-open item
 * (MenuHelpers.hpp), but the Scala import, which reads a file from outside the module, so it's MenuHelpers' closing
 * item. Each change is one undo step for the module of the ModuleScope they're built in.
 */
#include "MenuHelpers.hpp"
#include "../QuantaSettings.hpp"
#include "../TuningModel.hpp"
#include <functional>
#include <string>

namespace hi { namespace ui {
    using Menu = rack::ui::Menu;

    // The Signal chain menu: Quantize → Slew or Slew → Quantize.
    void appendSignalChainMenu(Menu* menu, hi::dsp::QuantizerSettings& quantizer);
    // The Tuning item, its value the tuning playing (One Tuning menu in docs/design.md): its submenu has every tuning,
    // grouped by kind in submenus, each group's item showing its pick while that group plays, then "Import Scala scale
    // (.scl)…", Rack's own item, which closes the menu and calls `importScala`, the module's file dialog, which
    // imports the file picked through the RecordStep it's handed, as one undo step. Picking a tuning carries the root
    // and the scale over.
    hi::ui::menu::StayOpenItem* createTuningItem(hi::dsp::TuningModel& tuning,
                                                 std::function<void(const hi::ui::menu::RecordStep&)> importScala);
    // The Root item, its value the root: its submenu has each step, naming its nearest 12-EDO note, or in an unequal
    // tuning the 12 note names. Its open submenu is built again when an undo changes the tuning.
    hi::ui::menu::StayOpenItem* createRootItem(hi::dsp::TuningModel& tuning);
    // The Scale item, its value the scale's name and its MOS: its submenu has the tuning's preset scales, the MOS
    // presets in EDO and non-octave tunings, and the scale's editors, the Degrees rows among them. Its open submenu is
    // built again when an undo changes the tuning or the root.
    hi::ui::menu::StayOpenItem* createScaleItem(hi::dsp::TuningModel& tuning);
    // The global Quantize strength slider, in percent: the master each channel's strength is multiplied by (Quantize
    // strength in docs/design.md).
    void appendGlobalStrengthSlider(Menu* menu, hi::dsp::QuantizerSettings& quantizer);
    // The Round menu: the round modes, each with what it does.
    void appendRoundMenu(Menu* menu, hi::dsp::QuantizerSettings& quantizer);
    // The Stickiness menu: its presets, and a header with the setting and the tuning's limit (Stickiness limit in
    // docs/design.md).
    void appendStickinessMenu(Menu* menu, hi::dsp::QuantizerSettings& quantizer, const hi::dsp::TuningModel& tuning);
    // The Strum menu: on or off, direction and spread. Its item shows strumValueText.
    void appendStrumMenu(Menu* menu, hi::dsp::StrumSettings& strum);
    // The Strum menu's value, a short summary of its settings (Menus stay open in docs/design.md): "Off", or the
    // direction and spread, such as "Up, 100 ms".
    std::string strumValueText(const hi::dsp::StrumSettings& strum);
}} // namespace hi::ui
