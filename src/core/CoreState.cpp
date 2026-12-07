// CoreState's JSON keys: coreToJson and coreFromJson.
#include "CoreState.hpp"
#include <cstdio>

namespace hi { namespace dsp {
void coreToJson(json_t* root, const CoreState& s) noexcept {
    // Quantization meta
    json_object_set_new(root, "quantStrength", json_real(s.quantStrength));
    json_object_set_new(root, "quantRoundMode", json_integer(s.quantRoundMode));
    json_object_set_new(root, "stickinessCents", json_real(s.stickinessCents));
    // Tuning system
    json_object_set_new(root, "edo", json_integer(s.edo));
    json_object_set_new(root, "tuningMode", json_integer(s.tuningMode));
    json_object_set_new(root, "nonOctaveSteps", json_integer(s.nonOctaveSteps));
    json_object_set_new(root, "nonOctavePeriodOct", json_real(s.nonOctavePeriodOct));
    // An unequal tuning's notes in cents, which reals keep exactly, its period and its name
    // (Patches hold their tunings in docs/design.md)
    if (s.tuningMode == kTuningUnequal) {
        json_t* notes = json_array();
        for (double cents : s.unequal.offsets) json_array_append_new(notes, json_real(cents));
        json_object_set_new(root, "unequalNotes", notes);
        json_object_set_new(root, "unequalPeriodCents", json_real(s.unequal.periodCents));
        json_object_set_new(root, "unequalName", json_string(s.unequal.name.c_str()));
    }
    // Custom mask
    if (!s.customMaskGeneric.empty()) {
        json_t* arr = json_array();
        for (size_t i = 0; i < s.customMaskGeneric.size(); ++i)
            json_array_append_new(arr, json_integer((int)s.customMaskGeneric[i]));
        json_object_set_new(root, "customMaskGeneric", arr);
    }
    // Per-channel quantize enables + octave shifts
    for (int i = 0; i < 16; ++i) {
        char key[32];
        std::snprintf(key, sizeof(key), "qzEnabled%d", i+1);
        json_object_set_new(root, key, s.qzEnabled[i] ? json_true() : json_false());
        std::snprintf(key, sizeof(key), "postOctShift%d", i+1);
        json_object_set_new(root, key, json_integer(s.postOctShift[i]));
    }
    // Scale/root
    json_object_set_new(root, "rootNote", json_integer(s.rootNote));
    json_object_set_new(root, "scaleIndex", json_integer(s.scaleIndex));
}

void coreFromJson(const json_t* root, CoreState& s) noexcept {
    auto getInt=[&](const char* k, int& dst){ if (auto* j = json_object_get(root, k)) { if (json_is_integer(j)) dst = (int)json_integer_value(j); } };
    auto getFloat=[&](const char* k, float& dst){ if (auto* j = json_object_get(root, k)) { if (json_is_number(j)) dst = (float)json_number_value(j); } };
    // Quantization meta
    getFloat("quantStrength", s.quantStrength);
    getInt("quantRoundMode", s.quantRoundMode);
    getFloat("stickinessCents", s.stickinessCents);
    // Tuning system
    getInt("edo", s.edo); getInt("tuningMode", s.tuningMode); getInt("nonOctaveSteps", s.nonOctaveSteps); getFloat("nonOctavePeriodOct", s.nonOctavePeriodOct);
    // An unequal tuning
    if (auto* notes = json_object_get(root, "unequalNotes")) {
        if (json_is_array(notes)) {
            s.unequal.offsets.clear();
            for (size_t i = 0; i < json_array_size(notes); ++i) s.unequal.offsets.push_back(json_number_value(json_array_get(notes, i)));
        }
    }
    if (auto* j = json_object_get(root, "unequalPeriodCents")) { if (json_is_number(j)) s.unequal.periodCents = json_number_value(j); }
    if (auto* j = json_object_get(root, "unequalName")) { if (json_is_string(j)) s.unequal.name = json_string_value(j); }
    // Custom mask
    s.customMaskGeneric.clear();
    if (auto* arr = json_object_get(root, "customMaskGeneric")) {
        if (json_is_array(arr)) {
            size_t len = json_array_size(arr);
            s.customMaskGeneric.resize(len);
            for (size_t i = 0; i < len; ++i) {
                json_t* v = json_array_get(arr, i);
                s.customMaskGeneric[i] = (uint8_t)((int)json_integer_value(v) ? 1 : 0);
            }
        }
    }
    // Per-channel quantize enable + octave shift
    for (int i = 0; i < 16; ++i) {
        char key[32];
        std::snprintf(key, sizeof(key), "qzEnabled%d", i+1);
        if (auto* j = json_object_get(root, key)) s.qzEnabled[i] = json_is_true(j);
        std::snprintf(key, sizeof(key), "postOctShift%d", i+1);
        if (auto* j = json_object_get(root, key)) if (json_is_integer(j)) s.postOctShift[i] = (int)json_integer_value(j);
    }
    // Scale/root
    getInt("rootNote", s.rootNote); getInt("scaleIndex", s.scaleIndex);
}
}} // namespace hi::dsp
