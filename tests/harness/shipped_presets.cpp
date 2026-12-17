// The presets PolyQuanta ships, its factory presets (Presets of its own in docs/design.md): each made on a new module
// from its table entry below and written by the module's own save, as a user's preset is, to build/harness/presets/.
// Copying them into the repo's presets/PolyQuanta/ is a deliberate step, as docs/dev-setup.md says, so a preset tuned
// by ear in Rack and copied in from there isn't overwritten. Each folder and file is numbered, so Rack's menus and the
// PRESET box list them in this order, without the numbers.
#include "harness_common.hpp"
#include "../TuningLookups.hpp"
#include <cstdio>
#include <string>
#include <vector>

#if !defined(PQ_OUT) || !defined(PQ_REPO)
#error "PQ_OUT must name the harness's build folder, and PQ_REPO the repo"
#endif

namespace {

typedef hi::dsp::ChannelKnob K;
const int kChannels = PolyQuanta::kChannels;

void knob(PolyQuanta& m, int c, int k, float v) { m.params[(size_t)PolyQuanta::blockParam(c, k)].setValue(v); }
// Channel c's STEP at `steps` of a period of `perPeriod` steps, and its OCTAVE at `periods`
void voice(PolyQuanta& m, int c, int steps, int periods = 0, int perPeriod = 12) {
    knob(m, c, K::Step, (float)steps / (float)perPeriod);
    knob(m, c, K::Octave, (float)periods);
}
// Every channel's RISE and FALL TIME at `sec`, with their Constant time on, as a new channel's is
void glide(PolyQuanta& m, float sec) {
    for (int c = 0; c < kChannels; ++c) {
        knob(m, c, K::RiseTime, hi::dsp::glide::secToKnob(sec));
        knob(m, c, K::FallTime, hi::dsp::glide::secToKnob(sec));
    }
}
// Channel c's vibrato at `hz`, `cents` deep
void vibrato(PolyQuanta& m, int c, float hz, float cents) {
    knob(m, c, K::Rate, hi::dsp::rateHzTurn(hz));
    knob(m, c, K::Depth, hi::dsp::depthCentsTurn(cents));
}
// IN 1 on the first `count` channels, through channel spreading, with the channel count forced to them (Eight
// channels in docs/design.md), so each channel's STEP and OCTAVE voice one note of a chord
void chordOf(PolyQuanta& m, int count) {
    m.settings.output.spreading = true;
    m.settings.output.forcedChannels = count;
}
// The tuning's named scale `name`, which the module plays from the SCALE box's menu
void namedScale(PolyQuanta& m, const std::string& name) {
    const hi::music::scale::PresetScales presets = m.tuning.presetScales();
    for (int i = 0; i < presets.count; ++i)
        if (name == presets.scales[i].name) { m.tuning.pickPreset(i); return; }
    std::fprintf(stderr, "The tuning has no named scale \"%s\"\n", name.c_str());
    std::abort();
}

struct ShippedPreset {
    const char* file;                  // within presets/PolyQuanta/
    void (*setUp)(PolyQuanta&);        // from a new module
};

// The presets: each from a new module, 12-EDO playing every note on root C, so each sets only what it changes. A chord
// keeps every note playing, so each voice plays its interval above any note IN 1 plays.
const std::vector<ShippedPreset>& shippedPresets() {
    static const std::vector<ShippedPreset> presets = {
        // Chords, each IN 1 voiced on several channels by their STEP and OCTAVE knobs
        {"01_Chords/01_Major triad.vcvm", [](PolyQuanta& m) {
            chordOf(m, 3);
            voice(m, 1, 4); voice(m, 2, 7);
        }},
        {"01_Chords/02_Minor seventh.vcvm", [](PolyQuanta& m) {
            chordOf(m, 4);
            voice(m, 1, 3); voice(m, 2, 7); voice(m, 3, 10);
        }},
        {"01_Chords/03_Quartal stack.vcvm", [](PolyQuanta& m) {      // fourths: 0, 5, 10 and 15 semitones
            chordOf(m, 4);
            voice(m, 1, 5); voice(m, 2, 10); voice(m, 3, 3, 1);
        }},
        {"01_Chords/04_Wide pad.vcvm", [](PolyQuanta& m) {           // a major ninth across three octaves, each voice
            chordOf(m, 6);                                             // detuned, gliding, with a slow drifting vibrato
            voice(m, 0, 0, -1); voice(m, 1, 7, -1); voice(m, 3, 4); voice(m, 4, 11); voice(m, 5, 2, 1);
            const float detune[] = {0.f, 3.f, -4.f, 5.f, -3.f, 4.f};
            for (int c = 0; c < 6; ++c) {
                knob(m, c, K::Detune, detune[c]);
                vibrato(m, c, 0.3f + 0.05f * (float)c, 6.f);
                knob(m, c, K::Drift, 0.25f);
            }
            glide(m, 0.4f);
        }},
        // Glides and strums
        {"02_Glides and strums/01_Portamento.vcvm", [](PolyQuanta& m) {     // Quantize → Slew: a smooth glide to each note
            m.settings.quantizer.position = hi::dsp::QuantizerSettings::Pre;
            glide(m, 0.15f);
        }},
        {"02_Glides and strums/02_Glissando.vcvm", [](PolyQuanta& m) {      // Slew → Quantize through every note
            for (int c = 0; c < kChannels; ++c) {
                m.settings.channels[c].everyNote[hi::dsp::kRise] = true;
                m.settings.channels[c].everyNote[hi::dsp::kFall] = true;
            }
            glide(m, 0.25f);
        }},
        {"02_Glides and strums/03_Strum up.vcvm", [](PolyQuanta& m) {       // a major triad and its octave, strummed up
            chordOf(m, 4);
            voice(m, 1, 4); voice(m, 2, 7); voice(m, 3, 0, 1);
            m.settings.strum.enabled = true;
            m.settings.strum.direction = 0;
            m.settings.strum.spreadMs = 40.f;
        }},
        {"02_Glides and strums/04_Random strum.vcvm", [](PolyQuanta& m) {   // a minor ninth, strummed in a random order
            chordOf(m, 5);
            voice(m, 1, 7); voice(m, 2, 10); voice(m, 3, 2, 1); voice(m, 4, 3, 1);
            m.settings.strum.enabled = true;
            m.settings.strum.direction = 2;
            m.settings.strum.spreadMs = 30.f;
        }},
        // Vibrato
        {"03_Vibrato/01_Gentle vibrato.vcvm", [](PolyQuanta& m) {     // coming in a moment after each note, as a singer's
            for (int c = 0; c < kChannels; ++c) {
                vibrato(m, c, 5.f, 20.f);
                knob(m, c, K::Delay, 0.3f);
                knob(m, c, K::Swell, 0.6f);
            }
        }},
        {"03_Vibrato/02_Ensemble.vcvm", [](PolyQuanta& m) {           // IN 1 in unison on four detuned voices, each
            chordOf(m, 4);                                              // wobbling at its own drifting rate
            const float detune[] = {-8.f, -3.f, 3.f, 8.f};
            for (int c = 0; c < 4; ++c) {
                knob(m, c, K::Detune, detune[c]);
                vibrato(m, c, 0.8f + 0.2f * (float)c, 6.f);
                knob(m, c, K::Drift, 0.3f);
            }
        }},
        {"03_Vibrato/03_Scale trill.vcvm", [](PolyQuanta& m) {        // a square wave from each note to the scale's next
            namedScale(m, "Scale: Major");
            for (int c = 0; c < kChannels; ++c) {
                hi::dsp::ChannelSettings& ch = m.settings.channels[c];
                ch.depthInSteps = true;
                ch.stepsInScale = true;
                knob(m, c, K::Rate, hi::dsp::rateHzTurn(7.f));
                knob(m, c, K::Depth, hi::dsp::depthStepsTurn(1.f));
                knob(m, c, K::Wave, 2.f);
                knob(m, c, K::Offset, 1.f);
            }
        }},
        // Tunings, each with a scale of its own
        {"04_Tunings/01_31-EDO meantone.vcvm", [](PolyQuanta& m) {
            // 31-EDO's major scale, its whole tone 5 steps and its diatonic semitone 3, as quarter-comma meantone's
            // (https://en.wikipedia.org/wiki/31_equal_temperament)
            m.tuning.changeTuning(hi::dsp::kTuningEdo, 31, 1.f);
            m.tuning.setScaleMask(maskFrom(31, {0, 5, 10, 13, 18, 23, 28}));
        }},
        {"04_Tunings/02_5-limit just.vcvm", [](PolyQuanta& m) {
            m.tuning.changeToUnequal(pqtests::builtIn("5-limit just"));
            namedScale(m, "Scale: Major");
        }},
        {"04_Tunings/03_Bohlen-Pierce.vcvm", [](PolyQuanta& m) {
            // The Lambda mode, steps 2 1 1 2 1 2 1 2 1, the BP scale's diatonic reference mode
            // (http://www.huygens-fokker.org/bpsite/modes.html)
            const hi::music::NonOctavePreset& bp = pqtests::nonOctavePreset("Bohlen-Pierce");
            m.tuning.changeTuning(hi::dsp::kTuningNonOctave, bp.steps, bp.periodOct);
            m.tuning.setScaleMask(maskFrom(bp.steps, {0, 2, 3, 4, 6, 7, 9, 10, 12}));
        }},
        {"04_Tunings/04_Werckmeister III.vcvm", [](PolyQuanta& m) {
            m.tuning.changeToUnequal(pqtests::builtIn("Werckmeister III"));
            namedScale(m, "Scale: Major");
        }},
    };
    return presets;
}

} // namespace

int main() {
    // The save writes the module's JSON through the engine, as Rack's own does, which names a model of a plugin, and
    // the plugin's version from its plugin.json, as Rack reads it
    initRackContext();
    rack::plugin::Plugin* plugin = new rack::plugin::Plugin;
    plugin->slug = "FUNmodules";
    json_error_t error;
    json_t* manifest = json_load_file((std::string(PQ_REPO) + "/plugin.json").c_str(), 0, &error);
    const char* version = manifest ? json_string_value(json_object_get(manifest, "version")) : nullptr;
    if (!version) {
        std::fprintf(stderr, "Couldn't read the version in plugin.json\n");
        return 1;
    }
    plugin->version = version;
    json_decref(manifest);
    // Rack's user folder in a test folder of the build's, emptied first, set before the plugin starts, since its start
    // reads the user's themes folder
    const std::string user = std::string(PQ_OUT) + "/presets-user";
    rack::system::removeRecursively(user);
    rack::asset::userDir = user;
    // The plugin's folder is the repo while it starts, so it reads its themes from res/themes/, as Rack's does from its
    // package
    plugin->path = PQ_REPO;
    init(plugin);
    rack::plugin::plugins.push_back(plugin);
    const std::string folder = std::string(PQ_OUT) + "/presets";
    rack::system::removeRecursively(folder);
    for (const ShippedPreset& preset : shippedPresets()) {
        PolyQuanta* m = dynamic_cast<PolyQuanta*>(modelPolyQuanta->createModule());
        APP->engine->addModule(m);
        preset.setUp(*m);
        const std::string failure = hi::ui::savePreset(m, m->preset, folder + "/" + preset.file);
        APP->engine->removeModule(m);
        delete m;
        if (!failure.empty()) {
            std::fprintf(stderr, "%s\n", failure.c_str());
            return 1;
        }
    }
    std::printf("%d presets in %s\n", (int)shippedPresets().size(), folder.c_str());
    return 0;
}
