#pragma once
// QuantaSettings: a module's settings other than its tuning, as plain data the module and its menus read and write
// directly, and the engine (QuantaEngine) reads. Each field names the patch key SettingsJson saves it under.
// copyChannelSettings gives one channel's ChannelSettings to another.
// Jansson-free, so headers that only use the settings don't bring in Jansson.
// Menus write them on the UI thread while the engine reads them, and the module's process() writes none.

namespace hi { namespace dsp {

// The most channels a module can have, each with its ChannelSettings: 16, as many as a Rack cable carries. A module
// with fewer, such as PolyQuanta with 8, uses the first ones, and its engine and patches take its own count.
const int kChannelCount = 16;

// One channel's vibrato, after the quantizer (Vibrato in docs/design.md). Its keys end in the channel's number, such
// as "vibratoOn1" to "vibratoOn8" for a module of 8 channels.
struct VibratoSettings {
    bool  on = false;                 // "vibratoOn"
    float rateHz = 5.f;               // "vibratoRateHz": 0.1 to 20 Hz
    float depthCents = 20.f;          // "vibratoDepthCents": how far it moves the pitch each way, 0 to 100 cents
    float delaySec = 0.f;             // "vibratoDelaySec": its onset after each note change, 0 to 2 s
};

// One channel's settings.
struct ChannelSettings {
    float quantizeStrength = 1.f; // "quantStrength1" and on, one per channel: 0 to 1 (Quantize strength in
                               // docs/design.md); at 0 the channel plays its input (Raw voices at 0%)
    bool  slew = true;         // off sets the channel's bit in "slewDisabledMask"
    // The slew options (Slew options in docs/design.md): Every note, a glide through every note of the tuning in
    // Slew → Quantize, off by default, and Constant time, each move taking the slew's time whatever its distance, on
    bool  everyNote = false;   // "everyNote1" and on
    bool  constantTime = true; // "constantTime1" and on
    int   periodShift = 0;     // "periodShift1" and on: whole periods of the tuning, -5 to +5, before the
                               // quantizer (Period shift in docs/design.md)
    float preScale = 1.f;      // "preScale": the input's scale before the offsets, -10 to 10 (Channel scale before
                               // the offsets in docs/design.md)
    float detuneCents = 0.f;   // "detuneCents1" and on: cents added to the output after every other stage,
                               // -100 to 100 (Detune in docs/design.md)
    VibratoSettings vibrato;   // "vibratoOn1" and on, and the same for its rate, depth and delay
};

// The quantizer: where it sits in the signal chain, its round mode and its stickiness.
struct QuantizerSettings {
    // The signal chain: Quantize → Slew (Pre) or Slew → Quantize (Post)
    enum Position { Pre = 0, Post = 1 };
    int   position = Post;            // "quantizerPos"
    int   roundMode = 0;              // "quantRoundMode": 0 Directional Snap, 1 Nearest, 2 Up, 3 Down
    float stickinessCents = 5.f;      // "stickinessCents", clamped at each boundary to the table's limit
};

// Strum.
struct StrumSettings {
    bool  enabled = false;            // "strumEnabled"
    int   direction = 0;              // "strumMode": 0 up, 1 down, 2 random
    float spreadMs = 0.f;             // "strumMs": the delay between channels, in milliseconds
};

// The channels: their count, its fade, and spreading (Eight channels in docs/design.md).
struct OutputSettings {
    int   forcedChannels = 0;         // "forcedChannels": 0 plays Auto's width, 1 to the module's count forces that count
    float fadeSec = 0.1f;             // "polyFadeSec": POLY OUT's fade out and in at a channel count change
    bool  spreading = false;          // "channelSpreading": a channel with neither its own IN nor a POLY IN voice plays
                                      // the nearest plugged IN above it
};

// Every setting of a module but its tuning (TuningModel).
struct QuantaSettings {
    QuantizerSettings quantizer;
    StrumSettings strum;
    OutputSettings output;
    ChannelSettings channels[kChannelCount];
};

// Gives channel `from`'s settings to channel `to`, both counted from 0: its whole ChannelSettings, so a setting added
// to it later is copied too (Copy a channel in docs/design.md). The knobs themselves are the module's to copy.
inline void copyChannelSettings(QuantaSettings& s, int from, int to) {
    s.channels[to] = s.channels[from];
}

}} // namespace hi::dsp
