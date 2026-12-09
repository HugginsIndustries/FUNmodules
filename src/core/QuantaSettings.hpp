#pragma once
// QuantaSettings: a module's settings other than its tuning, as plain data the module and its menus read and write
// directly, and the engine (QuantaEngine) reads. Each field names the patch key SettingsJson saves it under.
// copyChannelSettings gives one channel's every setting to another, wherever the settings keep it.
// Jansson-free, so headers that only use the settings don't bring in Jansson.
// Menus write them on the UI thread while the engine reads them. The module's process() writes only the copies of
// knobs and switches kept for their patch keys: each Global knob's banks and mode (GlobalKnobSettings' slew and
// offset), and RandomizeSettings' amount, autoOn, sync, timeFree and timeSync.

namespace hi { namespace dsp {

// The channels a module has, each with its ChannelSettings.
const int kChannelCount = 16;

// One channel's vibrato, after the quantizer (Vibrato in docs/design.md). Its keys end in the channel's number, such
// as "vibratoOn1" to "vibratoOn16".
struct VibratoSettings {
    bool  on = false;                 // "vibratoOn"
    float rateHz = 5.f;               // "vibratoRateHz": 0.1 to 20 Hz
    float depthCents = 20.f;          // "vibratoDepthCents": how far it moves the pitch each way, 0 to 100 cents
    float delaySec = 0.f;             // "vibratoDelaySec": its onset after each note change, 0 to 2 s
};

// One channel's settings.
struct ChannelSettings {
    float quantizeStrength = 1.f; // "quantStrength1" to "quantStrength16": 0 to 1, times the global strength
                               // (Quantize strength in docs/design.md); at 0 the channel plays its input (Raw voices
                               // at 0%)
    bool  slew = true;         // off sets the channel's bit in "slewDisabledMask"
    // The slew options (Slew options in docs/design.md): Every note, a glide through every note of the tuning in
    // Slew → Quantize, off by default, and Constant time, each move taking the slew's time whatever its distance, on
    bool  everyNote = false;   // "everyNote1" to "everyNote16"
    bool  constantTime = true; // "constantTime1" to "constantTime16"
    int   periodShift = 0;     // "periodShift1" to "periodShift16": whole periods of the tuning, -5 to +5, before the
                               // quantizer (Period shift in docs/design.md)
    float preScale = 1.f;      // "preScale": the input's scale before the offsets, -10 to 10 (Channel scale before
                               // the offsets in docs/design.md)
    float detuneCents = 0.f;   // "detuneCents1" to "detuneCents16": cents added to the output after every other stage,
                               // -100 to 100 (Detune in docs/design.md)
    VibratoSettings vibrato;   // "vibratoOn1" to "vibratoOn16", and the same for its rate, depth and delay
};

// The quantizer: where it sits in the signal chain, its strength, its round mode and its stickiness.
struct QuantizerSettings {
    // The signal chain: Quantize → Slew (Pre) or Slew → Quantize (Post)
    enum Position { Pre = 0, Post = 1 };
    int   position = Post;            // "quantizerPos"
    float strength = 1.f;             // "quantStrength": 0 to 1, the master each channel's strength is multiplied
                                      // by (Quantize strength in docs/design.md)
    int   roundMode = 0;              // "quantRoundMode": 0 Directional Snap, 1 Nearest, 2 Up, 3 Down
    float stickinessCents = 5.f;      // "stickinessCents", clamped at each boundary to the table's limit
};

// Strum.
struct StrumSettings {
    bool  enabled = false;            // "strumEnabled"
    int   direction = 0;              // "strumMode": 0 up, 1 down, 2 random
    float spreadMs = 0.f;             // "strumMs": the delay between channels, in milliseconds
};

// The channel count, the output and the Range stage.
struct OutputSettings {
    int   forcedChannels = 0;         // "forcedChannels": 0 follows the input, 1 to 16 forces that count
    float fadeSec = 0.1f;             // "polyFadeSec": the fade out and in at a channel count change
    bool  softClip = false;           // "softClipOut": soft clip in the Range stage's Clip mode and at the output
    int   rangeVppIndex = 0;          // "clipVppIndex": 20, 15, 10, 5, 2 or 1 Vpp (hi::dsp::range::clipLimitFromIndex)
    int   rangeMode = 0;              // "rangeMode": 0 Clip, 1 Scale
};

// A dual-mode knob's value in each of its modes, and which mode it's in, so switching modes brings back the other
// mode's value. The module's process() copies the knob into its mode's bank, and the mode from the knob's switch, and
// the engine reads both modes' values from the banks.
struct DualBank {
    float a;                          // the value in mode A
    float b;                          // the value in mode B
    bool  mode;                       // false for mode A, true for mode B
    DualBank(float aValue = 0.f, float bValue = 0.f) : a(aValue), b(bValue), mode(false) {}
};

// The Global slew and offset knobs: each one's banks, and whether each mode applies in the other.
struct GlobalKnobSettings {
    DualBank slew{0.f, 0.55f};        // "globalSlewMode", "globalSlewBank0" and "globalSlewBank1": Slew add, and
                                      // Attenuverter, from unity gain
    DualBank offset;                  // "globalOffsetMode", "globalOffsetBank0" and "globalOffsetBank1": Global offset,
                                      // and Range offset
    bool attenuverterAlwaysOn = true; // "attenuverterAlwaysOn"
    bool slewAddAlwaysOn = true;      // "slewAddAlwaysOn"
    bool globalOffsetAlwaysOn = true; // "globalOffsetAlwaysOn"
    bool rangeOffsetAlwaysOn = true;  // "rangeOffsetAlwaysOn"
};

// Randomize: which knobs it moves and by how much, and its Auto timing.
struct RandomizeSettings {
    // Its scope: while a kind is on, each knob of that kind randomizes unless locked; while it's off, only allowed
    // knobs do
    bool slews = true;                // "randSlew"
    bool offsets = true;              // "randOffset"
    bool shapes = true;               // "randShapes"
    bool lockSlew[kChannelCount] = {};           // "lockSlew1" to "lockSlew16"
    bool lockOffset[kChannelCount] = {};         // "lockOffset1" to "lockOffset16"
    bool allowSlew[kChannelCount] = {};          // "allowSlew1" to "allowSlew16"
    bool allowOffset[kChannelCount] = {};        // "allowOffset1" to "allowOffset16"
    bool lockRiseShape = false;       // "lockRiseShape"
    bool lockFallShape = false;       // "lockFallShape"
    bool allowRiseShape = false;      // "allowRiseShape"
    bool allowFallShape = false;      // "allowFallShape"
    float amount = 1.f;               // "randMaxPct": the Amount knob, 0 to 1, which process() copies here
    bool autoOn = false;              // "rndAutoEnabled": the Auto switch, which process() copies here
    bool sync = false;                // "rndSyncMode": the Sync switch, which process() copies here
    float timeFree = 0.5f;            // "rndTimeRawFree": the Time knob in free mode, which process() copies here
    float timeSync = 0.5f;            // "rndTimeRawSync": the Time knob in sync mode, which process() copies here
};

// Every setting of a module but its tuning (TuningModel).
struct QuantaSettings {
    QuantizerSettings quantizer;
    StrumSettings strum;
    OutputSettings output;
    GlobalKnobSettings globals;
    RandomizeSettings randomize;
    ChannelSettings channels[kChannelCount];
};

// Gives channel `from`'s every setting to channel `to`, both counted from 0: its whole ChannelSettings, so a setting
// added to it later is copied too, and its slew and offset knobs' randomize lock and allow (Copy a channel in
// docs/design.md). The knobs themselves are the module's to copy.
inline void copyChannelSettings(QuantaSettings& s, int from, int to) {
    s.channels[to] = s.channels[from];
    RandomizeSettings& r = s.randomize;
    r.lockSlew[to] = r.lockSlew[from];
    r.allowSlew[to] = r.allowSlew[from];
    r.lockOffset[to] = r.lockOffset[from];
    r.allowOffset[to] = r.allowOffset[from];
}

}} // namespace hi::dsp
