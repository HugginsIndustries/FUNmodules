#pragma once
// QuantaSettings: a module's settings other than its tuning and its knobs, which Rack saves as params, as plain data
// the module and its menus read and write directly, and the engine (QuantaEngine) reads. Each field names the patch key SettingsJson saves it under.
// copyChannelSettings gives one channel's ChannelSettings to another.
// Jansson-free, so headers that only use the settings don't bring in Jansson.
// Menus write them on the UI thread while the engine reads them, and the module's process() writes none.

namespace hi { namespace dsp {

// The most channels a module can have, each with its ChannelSettings: 16, as many as a Rack cable carries. A module
// with fewer, such as PolyQuanta with 8, uses the first ones, and its engine and patches take its own count.
const int kChannelCount = 16;

// A slew's two directions, which index each channel's slew options: the rise, while its target is above its output,
// and the fall, while it's below (Rise and fall per channel in docs/design.md).
enum SlewDirection { kRise = 0, kFall = 1, kSlewDirections = 2 };

// A CHANGE gate's length, in seconds: 200 ms in a new channel, from 1 ms, a trigger's length, to 2 s (Change gates in
// docs/design.md).
static constexpr float kDefaultChangeGateSec = 0.2f;
static constexpr float kMinChangeGateSec = 1e-3f;
static constexpr float kMaxChangeGateSec = 2.f;

// One channel's settings: its slew options for each direction, kRise and kFall (Slew options in docs/design.md), its
// CHANGE gate's length, and how its vibrato's DEPTH counts (Vibrato). Its keys end in the channel's number, such as
// "everyNoteRise1" to "everyNoteRise8" for a module of 8 channels.
struct ChannelSettings {
    // Every note: a glide in its direction through every note of the tuning in Slew → Quantize, off by default
    bool everyNote[kSlewDirections] = {false, false};    // "everyNoteRise1" and "everyNoteFall1", and on
    // Constant time: each move in its direction taking its TIME knob's time whatever its distance, on by default
    bool constantTime[kSlewDirections] = {true, true};   // "constantTimeRise1" and "constantTimeFall1", and on
    // The length of the gate the channel's CHANGE sends at each of its note changes
    float changeGateSec = kDefaultChangeGateSec;         // "changeGateSec1", and on
    // Depth in steps: the DEPTH knob in the tuning's steps rather than cents, off by default
    bool depthInSteps = false;                           // "depthInSteps1", and on
    // Steps stay in scale: Depth in steps counting the scale's notes rather than the tuning's, off by default
    bool stepsInScale = false;                           // "stepsInScale1", and on
};

// The quantizer: where it sits in the signal chain, its round mode and its stickiness.
struct QuantizerSettings {
    // The signal chain: Quantize → Slew (Pre) or Slew → Quantize (Post)
    enum Position { Pre = 0, Post = 1 };
    int   position = Post;            // "quantizerPos"
    int   roundMode = 1;              // "quantRoundMode": 0 Directional Snap, 1 Nearest, 2 Up, 3 Down (Nearest by default)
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
