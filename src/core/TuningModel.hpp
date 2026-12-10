#pragma once
// TuningModel: a module's tuning, root and scale, and the tables the quantizer plays them from. Its settings are
// private, and every writer rebuilds and publishes the quantizer's table, so no write can leave process()
// quantizing with an old one. UI thread only, but for acquire(), which process() calls. Jansson-free.
#include "ScaleMask.hpp"
#include "TablePublisher.hpp"
#include "TuningSettings.hpp"
#include "TuningTable.hpp"
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace hi { namespace dsp {

class TuningModel {
public:
    // The default tuning, 12-EDO with every note, its table published.
    TuningModel();

    const TuningSettings& settings() const { return s; }

    // Called by changeTuning and changeToUnequal, and so by playScala, once the new table is published, when the
    // period changes, with the periods before and after in octaves, so a module keeps what it holds as a share of the
    // period, such as its offset knobs (Offsets in steps in docs/design.md). load never calls it, since a patch
    // holds its knobs as they were saved, and Rack loads a patch's params before its data (Module::fromJson in
    // https://github.com/VCVRack/Rack/blob/v2.6.6/src/engine/Module.cpp).
    std::function<void(float fromPeriodOct, float toPeriodOct)> onPeriodChange;

    // Writers. Each rebuilds and publishes the table, which process() picks up on its next call and which resets
    // the latches.

    // Every setting at once, as a patch loads them.
    void load(const TuningSettings& settings);
    // Switches to an EDO of `steps` steps (kTuningEdo) or a non-octave tuning of `steps` steps per period of
    // `periodOct` octaves (kTuningNonOctave), from any tuning, carrying the root and the scale over.
    void changeTuning(int mode, int steps, float periodOct);
    // Switches to an unequal tuning, built in or imported, from any tuning, carrying the root and the scale over;
    // leaving an unequal tuning is a tuning change like any other (Imported tunings can be left in
    // docs/design.md).
    void changeToUnequal(const UnequalTuning& tuning);
    // Plays a Scala .scl file's text as an unequal tuning, as changeToUnequal does, named after its description,
    // or `fallbackName` when the description is empty (Imported tunings show their description). Returns "" when
    // it plays, otherwise parseScala's reason, with every setting as it was (Failed imports keep the current
    // tuning).
    std::string playScala(const std::string& text, const std::string& fallbackName);
    // Root's step, or in an unequal tuning its 12-EDO note.
    void setRoot(int root);
    // A mask from the Scale menu's writers.
    void setScaleMask(const std::vector<uint8_t>& mask);
    // Preset `index` of presetScales(): its scale, and the index that names it.
    void pickPreset(int index);

    // The tuning's notes per period as the scale menus use it, 12 when unset.
    int scaleSteps() const;
    // The tuning's period in octaves, as the quantizer uses it: the newest table's.
    float periodOct() const { return latest().periodOct; }
    // The preset scales the Scale menu lists for the tuning (hi::music::scale::presetScales).
    hi::music::scale::PresetScales presetScales() const;
    // The preset that holds the scale as it plays, which the Scale menu's header and checkmark name, or nullptr
    // when none does. Looked up again only after a write, since the menu reads it every frame.
    const hi::music::Scale* playingPreset() const;
    // Whether the scale as it plays is a mode of a MOS scale, with its note count `m` and generator `g`; never in
    // fewer than 2 steps or in an unequal tuning (MOS detection in docs/design.md). Worked out again only after a
    // write.
    bool mos(int& m, int& g) const;

    // The newest table, as the menus and quantities read it.
    const TuningTable& latest() const { return tables.latest(); }
    // process(), once per call: the newest tables, the scale's and every note's, valid until its next call.
    const QuantizerTables& acquire() { return tables.acquire(); }

private:
    // Carries the root and each note of the scale over from the tuning to one of shape `to`, by position in the
    // period (Scales keep their shape across tunings in docs/design.md).
    void carryScaleTo(const hi::music::mask::TuningShape& to);
    // After every write: clears the caches and publishes the settings' table.
    void changed();
    // After a tuning change: calls onPeriodChange if the period differs from `fromPeriodOct`.
    void periodChanged(float fromPeriodOct);

    TuningSettings s;
    TablePublisher tables;    // declared after the settings, whose table it starts with
    // The reads' answers, kept until a write clears them
    struct PresetCache {
        bool valid = false;
        const hi::music::Scale* preset = nullptr;
    };
    mutable PresetCache presetCache;
    struct MosCache {
        bool valid = false;
        bool found = false;
        int m = 0;
        int g = 0;
    };
    mutable MosCache mosCache;
};

}} // namespace hi::dsp
