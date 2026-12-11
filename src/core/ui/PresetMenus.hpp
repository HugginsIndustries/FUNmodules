#pragma once
/*
 * PresetMenus.hpp — a module's presets of its own, from a box on its panel (Presets of its own in docs/design.md):
 * Rack's own preset files in Rack's own folders for the module, so Rack's Preset menu lists the same presets, their
 * recall and save, "Save as…"'s starting place and file, the Preset item whose submenu the box opens, and what the box
 * and its arrows show (Strip arrows). Any module can show them, and the module harness drives them without a window. UI
 * thread only.
 */
#include "MenuHelpers.hpp"
#include "PanelLayout.hpp"
#include "../PresetList.hpp"
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace hi { namespace ui {
    using Menu = rack::ui::Menu;

    // The Preset item's title, with which its rows' undo step names start, as presetStepName's do.
    constexpr const char* kPresetTitle = "Preset";

    // Shows why a recall or a save failed, in words naming the file.
    using ShowFailure = std::function<void(const std::string& failure)>;

    // The folder of `model`'s presets that `folder` names: the user's, Rack's own preset folder for the module in its
    // user folder, or the factory's, the plugin's presets/<module slug>/ (Model::getUserPresetDirectory and
    // getFactoryPresetDirectory in the SDK's plugin/Model.hpp).
    std::string presetFolderPath(rack::plugin::Model* model, int folder);

    // The menu of `model`'s presets in `folder`, read from the disk at each call, as Rack's Preset menu reads its folders
    // each time it opens (hi::dsp::presetMenu), and empty while the folder doesn't exist.
    std::vector<hi::dsp::PresetEntry> readPresetMenu(rack::plugin::Model* model, int folder);

    // Recalls preset `file` of `folder` into `module`, whose pick is `pick`, as Rack's Preset menu loads one, through the
    // engine's moduleFromJson (ModuleWidget::load in https://github.com/VCVRack/Rack/blob/v2.6.6/src/app/ModuleWidget.cpp):
    // every knob and setting the file holds, the channels' names included, but its ids and its bypass, which name the
    // module's place and state in the patch rather than its sound. It then picks the preset, with the fingerprint of what
    // the module holds (hi::dsp::presetFingerprint), so the box marks it changed once that differs. What's under way
    // carries on, as at a patch's load. Records no undo step: the caller's holds it. Returns "" when it plays, otherwise
    // why it failed, naming the file, with the module and the pick as they were.
    std::string recallPreset(rack::engine::Module* module, hi::dsp::PresetPick& pick, int folder, const std::string& file);

    // Saves what `module` holds of a preset to the file at `path`, making its folder if it's missing: its JSON as Rack
    // writes a preset (ModuleWidget::save), without its ids, its bypass and its pick (hi::dsp::dropNonPresetKeys). When
    // the file is in the user's folder, it then picks it, with its fingerprint, so the box shows its name unmarked.
    // Records no undo step: the caller's holds it. Returns "" when it's written, otherwise why it failed, naming the file.
    std::string savePreset(rack::engine::Module* module, hi::dsp::PresetPick& pick, const std::string& path);

    // Where "Save as…"'s save dialog opens for `module`, whose pick is `pick`, as Rack's own Save as opens: the folder and
    // the file name it suggests.
    struct SaveAsStart {
        std::string folder, name;
    };
    // The user's preset folder, made first if it's missing, or the picked user preset's subfolder, with the picked
    // preset's file name, a factory preset's as its menu names it, or "Untitled.vcvm".
    SaveAsStart saveAsStart(rack::engine::Module* module, const hi::dsp::PresetPick& pick);
    // The file "Save as…" writes for `chosen`, the path the dialog returned: `chosen` with ".vcvm" added when it ends in
    // anything else, as Rack's Save as adds it.
    std::string presetSavePath(const std::string& chosen);

    // Whether `module` differs from the preset picked, `pick`: whether the fingerprint of what it holds differs from the
    // pick's. False while none is picked.
    bool presetChanged(rack::engine::Module* module, const hi::dsp::PresetPick& pick);

    // The name of the undo step that recalls preset `file`, as its row in the Preset item's submenu names it: "Preset",
    // its folders' names and its own, such as "Preset Chords Major triad" for "02_Chords/01_Major triad.vcvm".
    std::string presetStepName(const std::string& file);

    // The Preset item, for `module`, whose pick is `pick` (Presets of its own in docs/design.md). Its submenu, which the module's
    // PRESET box opens, has:
    // - "User presets", the user's presets, or "(None)", then "Factory presets", the plugin's, each folder's in Rack's
    //   order, a subfolder as a submenu (hi::dsp::presetMenu), read from the disk each time it opens. Each preset is a
    //   stay-open row, ticked while picked, that recalls it as one undo step named as its row (presetStepName), so
    //   presets can be heard one after another, and `showFailure` shows why one failed.
    // - "Save", which writes over the user preset picked, greyed while none is, "Save as…", which runs `saveAs`, the
    //   module's save dialog, both closing items whose pick change is the undo step, and "Open presets folder", Rack's
    //   own item, since it changes nothing in the module, which opens the user's folder, making it first if it's missing.
    menu::StayOpenItem* createPresetItem(rack::engine::Module* module, hi::dsp::PresetPick& pick, ShowFailure showFailure,
                                         std::function<void(const menu::RecordStep&)> saveAs);

    // What a module's PRESET box and its arrows show, read again by update() at most every kPresetReadSec, and at once
    // when the pick changes, such as at a recall or an undo, since reading the folders and the module's JSON each frame
    // would cost the UI thread. Without a module, as in the module browser, it shows the prompt.
    struct PresetView {
        static constexpr double kPresetReadSec = 0.25;
        rack::engine::Module* module = nullptr;      // none in the module browser
        hi::dsp::PresetPick* pick = nullptr;         // the module's
        std::string prompt;                          // shown while none is picked
        // As read last
        bool changed = false;                        // the module differs from the preset picked (presetChanged)
        std::vector<hi::dsp::PresetEntry> user, factory;

        // Reads the folders and compares the module with the preset picked, now.
        void read();
        // Reads again when kPresetReadSec has passed since the last read, at `now` in seconds, or the pick has changed.
        void update(double now);
        // The box's text: the prompt, or the picked preset's name, with a "*" before it while changed.
        std::string text() const;
        // Whether the arrow pointing `direction`, 1 for ▶ and -1 for ◀, has a preset to step to: one other than the
        // preset picked, or the one picked while it's changed, which a step recalls again.
        bool canStep(int direction) const;
        // The arrow pointing `direction`'s click: the folders read again, then the preset hi::dsp::stepPreset goes to
        // recalled as one undo step named as its row, as picking its row does, and `showFailure` showing why it failed.
        void step(int direction, const ShowFailure& showFailure);
    private:
        double readAt = -1.0;                        // when it last read, or never
        hi::dsp::PresetPick seen;                    // the pick it last read with
    };

    // Fill `arrow`, the PRESET box's ◀ or ▶, whose box shares `view` (Strip arrows in docs/design.md): greyed while
    // view->canStep says there's no other preset to step to, its reason "No other preset", and its click view->step,
    // with `showFailure` showing why a recall failed.
    void fillPresetArrow(layout::ArrowButton& arrow, const std::shared_ptr<PresetView>& view, ShowFailure showFailure);
}} // namespace hi::ui
