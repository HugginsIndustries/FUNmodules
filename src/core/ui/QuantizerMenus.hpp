#pragma once
/*
 * QuantizerMenus.hpp — the menus of a module's quantizer and strum, as free functions taking the settings and the
 * tuning model they show and set, so any module with them can show them and the module harness can build them and
 * drive their items without a window: the module menu's Quantization section, and the Tuning, Root and Scale items,
 * whose submenus PolyQuanta's global strip opens (Global strip in docs/design.md), and the strip's TUNING, ROOT and SCALE
 * arrows, which step through their rows (Strip arrows). Every item is a stay-open item (MenuHelpers.hpp), but the Scala
 * import, which reads a file from outside the module, so it's MenuHelpers' closing item. Each change is one undo step
 * for the module of the ModuleScope they're built in.
 */
#include "MenuHelpers.hpp"
#include "PanelLayout.hpp"
#include "../QuantaSettings.hpp"
#include "../StripSteps.hpp"
#include "../TuningModel.hpp"
#include <functional>
#include <string>

namespace hi { namespace ui {
    using Menu = rack::ui::Menu;

    // The Tuning, Root and Scale items' titles, the Tuning menu's groups' and the Scale menu's "MOS scales ▸", with which
    // their rows' undo step names start, so the strip's arrows name their steps as the rows' clicks do.
    constexpr const char* kTuningTitle = "Tuning";
    constexpr const char* kEdoTitle = "EDO";
    constexpr const char* kNonOctaveTitle = "Non-octave";
    constexpr const char* kJustIntonationTitle = "Just intonation";
    constexpr const char* kHistoricalTitle = "Historical temperaments";
    constexpr const char* kReferenceTitle = "Reference pitch";
    constexpr const char* kRootTitle = "Root";
    constexpr const char* kScaleTitle = "Scale";
    constexpr const char* kMosScalesTitle = "MOS scales";

    // The Signal chain menu: Quantize → Slew or Slew → Quantize.
    void appendSignalChainMenu(Menu* menu, hi::dsp::QuantizerSettings& quantizer);
    // The Tuning item, its value the tuning playing (One Tuning menu in docs/design.md): its submenu has every tuning,
    // grouped by kind in submenus, each group's item showing its pick while that group plays, the rows of TUNING's
    // stops (hi::music::tuningStops) playing and ticking their tunings as the stops do, then "Reference pitch ▸", its 15
    // standards (hi::music::referenceStandards) its rows and its value the one playing, such as "A4 = 440 Hz" (Reference
    // pitch), then "Import Scala scale (.scl)…", the shared createClosingItem, which closes the menu and calls
    // `importScala`, the module's file dialog, which imports the file picked through the RecordStep it's handed, as one
    // undo step. Picking a tuning carries the root and the scale over.
    hi::ui::menu::StayOpenItem* createTuningItem(hi::dsp::TuningModel& tuning,
                                                 std::function<void(const hi::ui::menu::RecordStep&)> importScala);
    // The Root item, its value the root: its submenu has one period of roots from the reference note's, each named where
    // it lands (hi::music::rootRows). Its open submenu is built again when an undo changes the tuning or the reference.
    hi::ui::menu::StayOpenItem* createRootItem(hi::dsp::TuningModel& tuning);
    // The Scale item, its value the named scale's name, a custom MOS's label, or "Custom" (MOS detection in
    // docs/design.md): its submenu has the tuning's named scales, "MOS scales ▸" in EDO and non-octave tunings that offer
    // any, and the scale's editors, the Degrees rows among them. Its open submenu is built again when an undo changes the
    // tuning, the reference or the root.
    hi::ui::menu::StayOpenItem* createScaleItem(hi::dsp::TuningModel& tuning);
    // The undo step names the Tuning, Root and Scale items' rows record, each as the menus read on the way to it, so the
    // global strip's arrows, which pick a row of their box's menu, name their steps as its click does (Menu changes undo
    // in docs/design.md): the row for `stop`, such as "Tuning EDO 31 (38.71¢)"; the Root row for `root` in the tuning
    // playing, such as "Root E"; and the Scale row for scale stop `stop` in the tuning playing, a named scale's such as
    // "Scale 12-EDO Chords & Scales Scale: Major", or a MOS mode's such as "Scale MOS scales MOS 7 gen 18\31 · 5L 2s
    // 3|3  LsLLLsL".
    std::string tuningStopStepName(const hi::music::TuningStop& stop);
    std::string rootStepName(const hi::dsp::TuningModel& tuning, int root);
    std::string scaleStopStepName(const hi::dsp::TuningModel& tuning, const hi::music::ScaleStop& stop);
    // Fill `arrow`, the global strip's TUNING, ROOT or SCALE ◀ or ▶, for `tuning` (Strip arrows in docs/design.md): its
    // click steps its box to the row hi::music::stepTuning, stepRoot or stepScaleStop names, as one undo step for the
    // module of the ModuleScope it's filled in, named as that row's click names it. ROOT's and SCALE's are greyed while
    // canStepRoot or hasOtherScaleStop says there's no other row to step to, their reasons "No other root" and "No other
    // scale"; TUNING's always have another tuning.
    void fillTuningArrow(layout::ArrowButton& arrow, hi::dsp::TuningModel& tuning);
    void fillRootArrow(layout::ArrowButton& arrow, hi::dsp::TuningModel& tuning);
    void fillScaleArrow(layout::ArrowButton& arrow, hi::dsp::TuningModel& tuning);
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
