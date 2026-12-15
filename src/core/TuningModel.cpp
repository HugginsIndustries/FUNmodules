// TuningModel: the tuning's writers, each publishing the table, and its reads.
#include "TuningModel.hpp"
#include "MosScales.hpp"
#include "ScalaParser.hpp"

namespace hi { namespace dsp {

TuningModel::TuningModel() : tables(tableForSettings(s)) {}

void TuningModel::changed() {
    presetCache.valid = false;
    mosCache.valid = false;
    mosScalesCache.valid = false;
    tables.publish(tableForSettings(s));
}

void TuningModel::periodChanged(float fromPeriodOct) {
    const float to = periodOct();
    if (to != fromPeriodOct && onPeriodChange) onPeriodChange();
}

void TuningModel::load(const TuningSettings& settings) {
    if (settings == s) return;
    s = settings;
    changed();
}

void TuningModel::carryScaleTo(const hi::music::mask::TuningShape& to) {
    const hi::music::mask::TuningShape from = hi::music::mask::shapeOf(tableForSettings(s), s.tuningMode == kTuningUnequal);
    const hi::music::mask::Retuned carried = hi::music::mask::retuned(s.mask, s.rootNote, from, to);
    s.rootNote = carried.root;
    s.mask = carried.mask;
}

void TuningModel::changeTuning(int mode, int steps, float periodOct) {
    const float from = this->periodOct();
    // Placed on the module's reference, as the tuning playing is, so the carry follows pitch
    carryScaleTo(hi::music::mask::shapeOf(tableForSettings(mode, steps, steps, periodOct, {}, 0, {}, s.reference), false));
    s.tuningMode = mode;
    s.unequal = UnequalTuning();                  // as a patch saves none, so loading the settings back changes nothing
    if (mode == kTuningEdo) {
        s.edo = steps;
    } else {
        s.nonOctaveSteps = steps;
        s.nonOctavePeriodOct = periodOct;
    }
    changed();
    periodChanged(from);
}

void TuningModel::changeToUnequal(const UnequalTuning& tuning) {
    const float from = periodOct();
    carryScaleTo(hi::music::mask::shapeOf(unequalTable(tuning, 0, nullptr, 0), true));
    s.tuningMode = kTuningUnequal;
    s.unequal = tuning;
    changed();
    periodChanged(from);
}

std::string TuningModel::playScala(const std::string& text, const std::string& fallbackName) {
    const ScalaParse parsed = parseScala(text);
    if (!parsed.ok()) return parsed.reason;
    UnequalTuning tuning;
    tuning.offsets = parsed.table.offsets;
    tuning.periodCents = parsed.table.periodCents;
    tuning.name = parsed.table.name.empty() ? fallbackName : parsed.table.name;
    changeToUnequal(tuning);
    return "";
}

void TuningModel::setRoot(int root) {
    s.rootNote = root;
    changed();
}

// The mask is copy-assigned, so one no longer than the current mask keeps its buffer.
void TuningModel::setScaleMask(const std::vector<uint8_t>& mask) {
    s.mask = mask;
    changed();
}

void TuningModel::pickPreset(int index) {
    const hi::music::scale::PresetScales presets = presetScales();
    if (!presets.scales || index < 0 || index >= presets.count) return;
    s.scaleIndex = index;
    s.mask = hi::music::mask::fromPreset(presets.scales[index], scaleSteps());
    changed();
}

void TuningModel::setReference(const ReferencePitch& reference) {
    s.reference = reference;
    changed();
}

int TuningModel::scaleSteps() const {
    const int N = (s.tuningMode == kTuningUnequal) ? (int)s.unequal.offsets.size()
                : (s.tuningMode == kTuningEdo) ? s.edo : s.nonOctaveSteps;
    return N > 0 ? N : 12;
}

hi::music::scale::PresetScales TuningModel::presetScales() const {
    return hi::music::scale::presetScales(s.tuningMode, s.edo, s.nonOctaveSteps, s.nonOctavePeriodOct, s.unequal);
}

const hi::music::Scale* TuningModel::playingPreset() const {
    if (!presetCache.valid) {
        const hi::music::scale::PresetScales presets = presetScales();
        presetCache.preset = hi::music::scale::detectMatchingScale(hi::music::mask::current(s.mask, scaleSteps()), presets.scales,
                                                                   presets.count, s.scaleIndex);
        presetCache.valid = true;
    }
    return presetCache.preset;
}

const hi::music::mos::MosMode* TuningModel::mos() const {
    if (!mosCache.valid) {
        const int N = scaleSteps();
        mosCache.found = s.tuningMode != kTuningUnequal && N >= 2 &&
                         hi::music::mos::findMOS(hi::music::mask::current(s.mask, N), N, mosCache.mos);
        mosCache.valid = true;
    }
    return mosCache.found ? &mosCache.mos : nullptr;
}

const std::vector<hi::music::mos::MosScale>& TuningModel::mosScales() const {
    if (!mosScalesCache.valid) {
        mosScalesCache.scales = s.tuningMode == kTuningUnequal ? std::vector<hi::music::mos::MosScale>()
                                                               : hi::music::mos::scalesOf(scaleSteps(), 1200.0 * (double)periodOct());
        mosScalesCache.valid = true;
    }
    return mosScalesCache.scales;
}

}} // namespace hi::dsp
