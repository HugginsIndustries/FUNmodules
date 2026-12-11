/**
 * @file PolyQuanta.cpp
 * @author Christian Huggins (hugginsindustry@gmail.com)
 * @brief PolyQuanta — 8-channel polyphonic Swiss-army quantizer with slew/offset processor, musical quantizer (pre/post),
 *        strum, and pop-free poly fades, on a 48 HP panel with a block for each channel.
 * @license GPL-3.0-or-later
 * @sdk VCV Rack 2.6.6
 * @ingroup FUNmodules
 * 
 * @copyright
 * Copyright (c) 2025 Huggins Industries
 * 
 * @details
 * # Purpose & Design
 * PolyQuanta shapes polyphonic CV/pitch lines by combining per-channel slew and offset with a
 * blendable quantizer that you can place **PRE** or **POST** slew. Each channel plays from its own
 * settings, with no global settings over them, the audio path stays alloc-free, and poly width changes
 * fade to avoid clicks.
 *
 * ## Musical Role
 * Glide-and-land for pitch lines and stacked chords; precise CV conditioning with safe output limits.
 *
 * ## Constraints
 * - Alloc-free and lock-free in the audio thread.
 * - Deterministic per-channel loop for up to 8 channels.
 * - Pop-free channel-count transitions (fade-managed).
 * - Patch state saved as JSON; a missing key keeps its default (Old patches in docs/design.md).
 *
 * # Signal Flow (per channel)
 * docs/architecture.md's signal path section gives each channel's order, which hi::dsp::QuantaEngine runs.
 *
 * Polyphony: up to 8 channels; forced or auto width; width changes fade POLY OUT.
 *
 * # Ports
 * **Inputs**
 * - `POLY_INPUT` — POLY IN, every channel without its own IN (typically ±10 V).
 * - `CH_INPUT` — IN 1-8, each channel's own, a poly cable's first voice; with channel spreading on, a channel with
 *   neither its own IN nor a POLY IN voice plays the nearest plugged IN above it (hi::dsp::routeChannelInputs).
 *
 * **Outputs**
 * - `POLY_OUTPUT` — POLY OUT, every playing channel, faded at a change of count.
 * - `CH_OUTPUT` — OUT 1-8, each playing channel's own output, unfaded, and 0 V past the count.
 *
 * **Params (groups)**
 * - Per-channel Slew: `SL1_PARAM … SL8_PARAM` — each move's time with the channel's Constant time on, or an
 *   octave's with it off (exp mapping).
 * - Per-channel Offset: `OFF1_PARAM … OFF8_PARAM` — an offset in the tuning's steps, kept in volts, which keeps its
 *   share of the period across a tuning change.
 * - Global Shapes: `RISE_SHAPE_PARAM`, `FALL_SHAPE_PARAM` — the slew's shape while rising and falling (log/lin/exp).
 *
 * **Lights**
 * - 8 × bipolar channel indicators (activity/polarity).
 *
 * # DSP Core
 * The per-sample chain runs in core, in `hi::dsp::QuantaEngine` (src/core/QuantaEngine.hpp), which another module
 * can share.
 * - **Slew/glide** with independent rise/fall shaping, and each channel's slew options: Every note, a glide
 *   through every note of the tuning, and Constant time, the same time for every move.
 * - **Quantizer** with **PRE/POST** placement and each channel's **strength** blend (0% raw → 100% snapped).
 * - **Rounding**: Directional (slope-aware), Nearest, Ceil, Floor.
 * - **Hysteresis (stickiness)** in cents; a Schmitt latch with midpoint thresholds avoids boundary chatter.
 * - **Strum**: up/down/random start delays.
 * - **Detune**: each channel's own, in cents, after the quantizer.
 * - **Vibrato**: each channel's own, after the quantizer, with a rate, a depth in cents and an onset delay.
 * - **Output limit**: a hard clamp at ±10 V, and nothing limits a channel before it (Output limit in docs/design.md).
 *
 * ## Invariants
 * 1) Root-relative scale masks only (no chromatic leakage).  
 * 2) Schmitt latch: it switches once the input passes the midpoint to a neighbouring allowed step by more
 *    than the stickiness, then lands on the allowed step nearest the input at once.
 * 3) Directional Snap uses the **latched** step and slope sign to pick the next degree.
 *
 * # Randomization
 * - None of its own (No randomizing on PolyQuanta in docs/design.md): Rack's Randomize gives each knob and switch on
 *   the panel a fresh value, as Rack's default does, and leaves the params off the panel as they were (Rack's
 *   Randomize on PolyQuanta).
 *
 * # Strum
 * - Enable/disable; **Direction**: Up/Down/Random;
 *   **Spread** presets in ms. Sensible defaults when enabling.
 *
 * # Vibrato
 * - Each channel's On, **Rate** in Hz, **Depth** in cents each way and **Delay** after each note change, in its
 *   offset knob's menu with "Apply to"; a start delay holds the note with the vibrato running on top.
 *
 * # Timing & Threading
 * **Audio thread**
 * - process() reads the ports and knobs and routes each channel's input; the engine computes targets, applies strum
 *   delays, performs slew, quantization, the vibrato, and output limiting, and manages the fade ramps for poly width
 *   changes; process() writes the outputs and lights.
 *
 * **UI/Menu thread**
 * - The module menu's sections (appendModuleMenu), each knob's own menu items and the global strip's boxes' menus
 *   (UI & Menus below).
 *
 * # State & Persistence (JSON)
 * - Every setting is in core: `settings`, a `hi::dsp::QuantaSettings` (src/core/QuantaSettings.hpp), holds the
 *   quantizer, strum, output, and each channel's settings, its vibrato among them, and `tuning`, a
 *   `hi::dsp::TuningModel` (src/core/TuningModel.hpp), the tuning, root and scale, whose every writer publishes the
 *   quantizer's table, and `names`, a `hi::dsp::ChannelNames` (src/core/ChannelNames.hpp), each channel's name.
 * - dataToJson() and dataFromJson() save and load them through src/core/SettingsJson.hpp, which names each key.
 * - Rack's Initialize (onReset) returns every one of them, and every knob, to a new module's.
 *
 * # UI & Menus (highlights)
 * - The module menu's sections run Quantization, Output and Panel (appendModuleMenu), as Module menu order
 *   in docs/design.md says.
 * - **Quantization**: PRE vs POST, rounding & stickiness, and strum; submenu headers show their values. Built in core
 *   (src/core/ui/QuantizerMenus.hpp).
 * - **Output**: channel count (Auto or 1–8), channel spreading, and poly fade time presets.
 * - **Global strip**: the TUNING, ROOT and SCALE boxes show the tuning (EDO, non-octave, just intonation and
 *   historical temperaments, and the Scala .scl import), the root and the scale, and a click opens each one's menu
 *   (globalStripItem). Built in core (src/core/ui/QuantizerMenus.hpp), with the import's file dialog here. The PRESET
 *   box and every box's arrows do nothing yet.
 * - **Per-knob menus**: each channel's slew on or off and its slew options, Every note and Constant time, its scale
 *   before the offsets, period shift, quantize strength, detune and vibrato, each section with "Apply to ▸". Built in
 *   core (src/core/ui/ChannelMenus.hpp).
 * - **Panel**: the panel's theme, Dark, Orange or Auto, and the rings' sample CV arcs, the widget's own choices, which a
 *   patch doesn't save, and in a dev build the panel layout export (appendPanelMenu).
 * - **Name boxes**: each block's channel name, typed in, which names the channel's IN, OUT, MOD and CHANGE jacks
 *   and its knobs (nameChannelControls), a rename one undo step, and a right click's menu of
 *   Rack's text items and "Copy settings to ▸", which copies the channel to others (NameBox, appendNameBoxMenu).
 *
 * # Panel
 * - 48 HP: a plain background, res/PolyQuanta.svg or res/PolyQuanta-orange.svg, under the title, dark sections, the
 *   global strip's arrows, the knobs' rings and labels drawn in code (src/core/ui/PanelLayout.hpp), with every
 *   position from one table in mm (polyQuantaLayout).
 * - New params, inputs and outputs, registered after the ids the module had and doing nothing yet:
 *   - params: each channel 1-8's octave shift, quantize strength and detune, its slew rise curve, fall time and fall
 *     curve, and its vibrato rate, depth, delay, offset, swell, wave, width and drift; the channel's slew knob holds
 *     the slew rise time's place for now;
 *   - inputs: MOD 1-8 and MOD ALL;
 *   - outputs: CHANGE 1-8 and CHANGES.
 * - Off the panel but registered, so patches keep them: the Rise and Fall shape knobs, which Rack's Randomize leaves
 *   as they were.
 *
 * # Failure Modes / Notes
 * - A tuning change that moves the period keeps each offset knob's share of it (Offsets in steps in docs/design.md).
 * - In POST with strength < 100%, glide can pull off-scale (set 100% for strict post-slew quant).
 *
 * # Extensibility
 * - New params/ports: extend *_Id enums and `config*`; keep ParamQuantity helpers near their feature clusters.
 * - New settings: a field in QuantaSettings or TuningSettings, with its key in SettingsJson. A menu setting undoes only
 *   if dataToJson saves it, since Undo loads the module's JSON (Menu changes undo in docs/design.md).
 * - Features are built in src/core, where another module can share them (Features shared through the core in
 *   docs/design.md); keep the audio path alloc-free.
 *
 * # Implementation Index (jump points in this file, by name)
 * - Module class (`struct PolyQuanta`)
 * - ParamId enum
 * - InputId / OutputId / LightId enums
 * - Constructor
 * - process(const ProcessArgs&)
 * - onReset()
 * - dataToJson() / dataFromJson()
 * - The Scala import (`importScalaFromDialog`), each knob's menu items (`appendKnobMenu`), the name box's menu
 *   (`appendNameBoxMenu`) and the global strip's items (`globalStripItem`), which the module harness drives
 * - The panel's layout table (`polyQuantaLayout`), the Panel section (`appendPanelMenu`) and the module menu
 *   (`appendModuleMenu`), which the module harness checks
 * - Widget (`struct PolyQuantaWidget`), which places its widgets from the table, and the name boxes (`NameBox`), which
 *   the module harness drives
 * - Widget::appendContextMenu(), which adds the module menu
 */

// -----------------------------------------------------------------------------
// Includes
// -----------------------------------------------------------------------------

#include "PolyQuanta.hpp" // Include the main module header
// Standard C++ library includes for various functionality:
#include <cstdio>        // For C-style I/O functions like snprintf
#include <limits>        // For numeric limits (std::numeric_limits)
#include <fstream>       // For file stream operations (not used in current code)
#include <unordered_set> // For hash-based set containers
#include <set>           // For ordered set containers
#include <map>           // For associative containers (key-value pairs)
#include <cmath>         // For mathematical functions like round, log2, pow
#include <vector>        // For dynamic arrays
#include <string>        // For string manipulation
#include <functional>    // For std::function in the menu helpers
#include <algorithm>     // For algorithms like min_element, sort, unique
#include <cstdint>       // For fixed-width integer types like uint32_t
#include <cstdlib>       // For std::free, which releases osdialog's path
#include <osdialog.h>    // The Rack SDK's system file and message dialogs, for the Scala import

// -----------------------------------------------------------------------------
// Inline helpers
// -----------------------------------------------------------------------------

// LED control utilities for bipolar (green/red) channel activity indicators
namespace hi { namespace ui { namespace led {
// Set brightness of bipolar LED pair based on positive/negative voltage
// Positive voltages light the green LED, negative voltages light the red LED
// g: reference to green LED light object
// r: reference to red LED light object  
// val: input voltage value (positive = green, negative = red)
// dt: delta time for smooth brightness transitions
static inline void setBipolar(rack::engine::Light& g, rack::engine::Light& r, float val, float dt) {
    // Scale positive voltage to green LED brightness (0.0 to 1.0)
    float gs = rack::clamp( val / hi::consts::LED_SCALE_V, 0.f, 1.f);
    // Scale negative voltage to red LED brightness (0.0 to 1.0)
    float rs = rack::clamp(-val / hi::consts::LED_SCALE_V, 0.f, 1.f);
    // Apply smooth brightness changes to avoid LED flickering
    g.setBrightnessSmooth(gs, dt); 
    r.setBrightnessSmooth(rs, dt);
}
}}} // namespace hi::ui::led

// Import VCV Rack namespaces for convenience
using namespace rack;                    // Core VCV Rack types and functions
using namespace rack::componentlibrary;  // Standard UI components (knobs, ports, etc.)

/*
-----------------------------------------------------------------------
 Section: Forward declarations
 - The panel's layout table, which the constructor reads to leave the
   params off the panel out of Rack's Randomize.
 - The offset and slew-time quantities are in src/core/ui/Quantities.hpp.
-----------------------------------------------------------------------
*/
static hi::ui::layout::Table polyQuantaLayout();

/*
-----------------------------------------------------------------------
 Section: Module class (PolyQuanta)
 - Comprehensive 8-channel polyphonic slew/glide processor with advanced
   musical quantization
-----------------------------------------------------------------------

This is the main module class that implements PolyQuanta's complete feature set.
It serves as both the VCV Rack module interface and the central state manager
for all DSP processing, user interface, and persistence operations.

┌─ VCV RACK INTERFACE DECLARATIONS ───────────────────────────────────────────┐
│ • Parameter enumeration: per-channel controls and global shape parameters   │
│ • Input/Output ports: POLY IN, POLY OUT, IN 1-8, OUT 1-8 and the new jacks  │
│ • LED indicators: 16 lights (8 channels × 2 colors) for voltage display     │
│ • Static parameter index arrays: channel-to-enum mapping for DSP loops      │
└─────────────────────────────────────────────────────────────────────────────┘

┌─ DSP STATE VARIABLES ───────────────────────────────────────────────────────┐
│ • engine (QuantaEngine, in core): the per-sample chain, with its slews,     │
│   latches and their config-change detector, strum's start delays (Up, Down  │
│   or Random), the vibrato, the width and its fade-out, switch and fade-in,  │
│   and each channel's value before the detune, the vibrato and the output    │
│   limit, which a start delay holds, and its last output                     │
└─────────────────────────────────────────────────────────────────────────────┘

┌─ SETTINGS (src/core) ───────────────────────────────────────────────────────┐
│ • settings (QuantaSettings): quantizer, strum, output, and each channel's   │
│   settings, its vibrato among them                                          │
│ • tuning (TuningModel): the tuning, root and scale, and the quantizer's     │
│   tables, which its every writer publishes                                  │
└─────────────────────────────────────────────────────────────────────────────┘

┌─ UTILITY METHODS & HELPERS ──────────────────────────────────────────────────┐
│ • importScala(): reads a Scala file for the tuning model to play             │
└──────────────────────────────────────────────────────────────────────────────┘

┌─ CORE METHODS ───────────────────────────────────────────────────────────────┐
│ • Constructor: Comprehensive parameter setup, custom quantities, I/O ports,  │
│   and leaving the params off the panel out of Randomize                      │
│ • process(): reads the ports and knobs, calls the engine, and writes the     │
│   output and lights                                                          │
└──────────────────────────────────────────────────────────────────────────────┘

The PolyQuanta class represents a sophisticated balance between powerful features
and maintainable code organization. Its modular state management and extensive
configuration options support both simple and complex musical workflows while
maintaining real-time performance for up to 8 simultaneous channels.
*/

// Main module class - 8-channel polyphonic slew/glide processor with quantization
struct PolyQuanta : Module {
    // The module's channels, one block on the panel each (Eight channels in docs/design.md), which size every
    // per-channel list below
    static constexpr int kChannels = 8;

    // Parameter enumeration - defines all knobs, buttons, and controls
    enum ParamId {
        // Per-channel slew (SL) and offset (OFF) parameters for the module's 8 channels
        // SL parameters control the slew time, an octave's, with exponential scaling
        // OFF parameters set each channel's offset in the tuning's steps
        SL1_PARAM, SL2_PARAM, OFF1_PARAM, OFF2_PARAM,     // Channel 1-2
        SL3_PARAM, SL4_PARAM, OFF3_PARAM, OFF4_PARAM,     // Channel 3-4
        SL5_PARAM, SL6_PARAM, OFF5_PARAM, OFF6_PARAM,     // Channel 5-6
        SL7_PARAM, SL8_PARAM, OFF7_PARAM, OFF8_PARAM,     // Channel 7-8
        // Global shape parameters: the slew's shape while rising and while falling
        RISE_SHAPE_PARAM,         // Rising: -1 fast then slow, 0 an even rate, +1 slow then fast
        FALL_SHAPE_PARAM,         // Falling: -1 fast then slow, 0 an even rate, +1 slow then fast

        // The panel's new knobs, registered with their names, ranges, defaults and units, and doing nothing yet: each
        // channel block's knobs for channels 1-8
        ENUMS(CH_OCTAVE_PARAM, kChannels),      // Each channel's shift in whole periods of the tuning, octaves in most
        ENUMS(CH_STRENGTH_PARAM, kChannels),    // Each channel's quantize strength
        ENUMS(CH_DETUNE_PARAM, kChannels),      // Each channel's detune, in cents
        ENUMS(VIB_RATE_PARAM, kChannels),       // Each channel's vibrato rate, in Hz, off at 0
        ENUMS(VIB_DEPTH_PARAM, kChannels),      // Each channel's vibrato depth, in cents
        ENUMS(VIB_DELAY_PARAM, kChannels),      // Each channel's vibrato delay, in seconds
        // Each channel block's slew row: its rise's curve, its fall time and its fall's curve; the channel's slew knob,
        // SL_PARAM, holds the rise time's place for now, setting the rise and the fall
        ENUMS(CH_RISE_SHAPE_PARAM, kChannels),
        ENUMS(CH_FALL_TIME_PARAM, kChannels),
        ENUMS(CH_FALL_SHAPE_PARAM, kChannels),
        // Each channel's vibrato shape (Vibrato in docs/design.md)
        ENUMS(VIB_OFFSET_PARAM, kChannels),     // -1 only below the note, 0 around it, +1 only above it
        ENUMS(VIB_SWELL_PARAM, kChannels),      // the time from nothing to its full depth, once its delay has passed
        ENUMS(VIB_WAVE_PARAM, kChannels),       // sine, triangle or square
        ENUMS(VIB_WIDTH_PARAM, kChannels),      // the wave's climb's share of its cycle, a square's pulse width
        ENUMS(VIB_DRIFT_PARAM, kChannels),      // the most each cycle's length varies at random, either way
        PARAMS_LEN
    };
    // The hand-written slew and offset knobs, SL1_PARAM to OFF8_PARAM, are one of each for every channel
    static_assert(RISE_SHAPE_PARAM == 2 * kChannels, "a slew and an offset knob for each channel, before the shapes");

    // Input enumeration - defines all input jacks
    enum InputId {
        POLY_INPUT,                         // POLY IN, every channel without its own IN, from a poly cable, or a mono
                                            // cable on every channel
        ENUMS(CH_INPUT, kChannels),         // IN 1-8, each channel's own, played in place of POLY IN's voice (Eight channels)
        // The new panel's jacks, doing nothing yet: MOD 1-8, each channel's knobs, and MOD ALL, every channel's
        ENUMS(MOD_INPUT, kChannels),
        MOD_ALL_INPUT,
        INPUTS_LEN                          // Total count of inputs
    };

    // Output enumeration - defines all output jacks
    enum OutputId {
        POLY_OUTPUT,                        // POLY OUT, every channel on one cable
        ENUMS(CH_OUTPUT, kChannels),        // OUT 1-8, each channel on its own jack
        ENUMS(CHANGE_OUTPUT, kChannels),    // CHANGE 1-8, a trigger at each of the channel's note changes, doing nothing yet
        CHANGES_OUTPUT,                     // CHANGES, CHANGE 1-8 on one cable, doing nothing yet
        OUTPUTS_LEN                         // Total count of outputs
    };

    // Light enumeration - defines all LED indicators
    // Each channel has 2 LEDs: green for positive voltage, red for negative voltage
    enum LightId {
        ENUMS(CH_LIGHT, 2 * kChannels),     // a green and a red for each channel
        LIGHTS_LEN                          // Total count of lights
    };

    // A channel block's 16 knobs in its reading order, which builds the block's rows and which a MOD input's poly
    // channels follow, channel k to knob k: the top row, STEP first so a mono cable moves the steps, the slew row, then
    // the vibrato's two rows. Each knob's param, its label on the panel, its words in the MOD inputs' descriptions, and
    // its words after the channel's name in its own name (nameChannelControls), which for OCTAVE follow the tuning's
    // period (PeriodShiftQuantity::nameWords). The rise time's place holds the channel's slew knob for now, which sets
    // the rise and the fall alike, until each channel has its own rise and fall.
    static constexpr int kBlockKnobs = 16;
    struct BlockKnob { int id; const char* label; const char* modWords; const char* nameWords; };
    static BlockKnob blockKnob(int c, int k) {
        const BlockKnob knobs[kBlockKnobs] = {
            {OFF_PARAM[c], "STEP", "step", "step"},
            {CH_OCTAVE_PARAM + c, "OCTAVE", "octave", nullptr},
            {CH_STRENGTH_PARAM + c, "STRENGTH", "strength", "quantize strength"},
            {CH_DETUNE_PARAM + c, "DETUNE", "detune", "detune"},
            {SL_PARAM[c], "TIME", "slew rise time", "slew (rise & fall)"},
            {CH_RISE_SHAPE_PARAM + c, "CURVE", "slew rise curve", "slew rise curve"},
            {CH_FALL_TIME_PARAM + c, "TIME", "slew fall time", "slew fall time"},
            {CH_FALL_SHAPE_PARAM + c, "CURVE", "slew fall curve", "slew fall curve"},
            {VIB_RATE_PARAM + c, "RATE", "rate", "vibrato rate"},
            {VIB_DEPTH_PARAM + c, "DEPTH", "depth", "vibrato depth"},
            {VIB_OFFSET_PARAM + c, "OFFSET", "offset", "vibrato offset"},
            {VIB_DELAY_PARAM + c, "DELAY", "delay", "vibrato delay"},
            {VIB_SWELL_PARAM + c, "SWELL", "swell", "vibrato swell"},
            {VIB_WAVE_PARAM + c, "WAVE", "wave", "vibrato wave"},
            {VIB_WIDTH_PARAM + c, "WIDTH", "width", "vibrato width"},
            {VIB_DRIFT_PARAM + c, "DRIFT", "drift", "vibrato drift"}};
        return knobs[k];
    }

    // ═══════════════════════════════════════════════════════════════════════════
    // DSP STATE VARIABLES - Runtime processing state for audio computation
    // ═══════════════════════════════════════════════════════════════════════════

    // The per-sample chain: slews, latches, strum, the vibrato, the width and its fade, and each channel's chain value
    // and last output, in core (src/core/QuantaEngine.hpp)
    hi::dsp::QuantaEngine engine{rack::random::uniform, kChannels};
    // The engine's per-call structs, kept here so their defaults are set once, not on every sample, which costs a few
    // percent of process() (measured), and the jacks that route each channel's input (src/core/ChannelInputs.hpp)
    hi::dsp::QuantaEngine::Inputs engineIn;
    hi::dsp::QuantaEngine::Outputs engineOut;
    hi::dsp::ChannelJacks jacks;

    // The channel lights update every kLightDivision samples
    static constexpr int kLightDivision = 16;
    dsp::ClockDivider lightDivider;

    // ═══════════════════════════════════════════════════════════════════════════
    // SETTINGS - Every setting a patch saves, in core (src/core/QuantaSettings.hpp and TuningModel.hpp)
    // ═══════════════════════════════════════════════════════════════════════════

    // The quantizer, strum, output, and each channel's settings. The menus write them on the UI thread while
    // process() reads them.
    hi::dsp::QuantaSettings settings;
    // The tuning, root and scale: every writer publishes the quantizer's table, which process() acquires once per
    // call, and the menus read the newest.
    hi::dsp::TuningModel tuning;
    // Each channel's name, which its name box shows and writes and its jacks and knobs are named after (Channel names
    // in docs/design.md). UI thread only: process() never reads them.
    hi::dsp::ChannelNames names;

    // Names each channel's knobs and jacks after the channel (Channel names in docs/design.md): every knob of its block
    // its name and then the knob's words, such as "CHANNEL 01 step" and "CHANNEL 01 period shift" in a tuning whose
    // period isn't an octave (blockKnob), and its IN and OUT "CHANNEL 01 V/oct", MOD "CHANNEL 01 mod" and CHANGE
    // "CHANNEL 01 change", to which Rack adds " input" or " output" (PortInfo::getFullName). Rack's MIDI-Map shows a
    // mapped knob's ParamQuantity::name, not its label (MIDIMapChoice::getParamName in
    // https://raw.githubusercontent.com/VCVRack/Rack/v2.6.6/src/core/MIDIMap.cpp), so every name is written here, at a
    // rename, a load, which an undo is, Initialize and a change of the tuning's period. UI thread only.
    void nameChannelControls() {
        for (int c = 0; c < kChannels; ++c) {
            const std::string& name = names.names[c];
            for (int k = 0; k < kBlockKnobs; ++k) {
                const BlockKnob knob = blockKnob(c, k);
                rack::engine::ParamQuantity* q = paramQuantities[(size_t)knob.id];
                q->name = name + " " + (knob.nameWords ? knob.nameWords : static_cast<hi::ui::PeriodShiftQuantity*>(q)->nameWords());
            }
            inputInfos[(size_t)(CH_INPUT + c)]->name = name + " V/oct";
            outputInfos[(size_t)(CH_OUTPUT + c)]->name = name + " V/oct";
            inputInfos[(size_t)(MOD_INPUT + c)]->name = name + " mod";
            outputInfos[(size_t)(CHANGE_OUTPUT + c)]->name = name + " change";
        }
    }

    // Names channel c, counted from 0, and its knobs and jacks.
    void renameChannel(int c, const std::string& name) {
        names.names[c] = name;
        nameChannelControls();
    }

    // Plays the Scala .scl file at `path` as an unequal tuning, carrying the root and the scale over as any tuning
    // change does, named after its description, or after the file's name without its extension when the description
    // is empty (Imported tunings show their description in docs/design.md). Returns "" when it plays, otherwise why it
    // failed, in words naming the file, with the tuning as it was (Failed imports keep the current tuning).
    std::string importScala(const std::string& path) {
        const std::string fileName = rack::system::getFilename(path);
        std::string text;
        try {
            const std::vector<uint8_t> bytes = rack::system::readFile(path);
            text.assign(bytes.begin(), bytes.end());
        } catch (const std::exception&) {
            return "Couldn't read " + fileName + ".";
        }
        const std::string reason = tuning.playScala(text, rack::system::getStem(path));
        return reason.empty() ? "" : "Couldn't import " + fileName + ": " + reason;
    }

    // ═══════════════════════════════════════════════════════════════════════════
    // PARAMETER INDEX MAPPING - Static arrays for channel-to-enum translation
    // ═══════════════════════════════════════════════════════════════════════════
    
    // Map channel index (0-7) to interleaved parameter enum IDs
	static const int SL_PARAM[kChannels];    // Slew time parameter indices
	static const int OFF_PARAM[kChannels];   // Offset parameter indices, in tuning steps

    // ═══════════════════════════════════════════════════════════════════════════
    // MODULE CONSTRUCTOR - Parameter configuration and initialization
    // ═══════════════════════════════════════════════════════════════════════════
    //
    // This constructor performs comprehensive module initialization, setting up all VCV Rack 
    // parameters, custom parameter quantities, I/O ports, and internal state management.
    // It establishes the foundation for the module's polyphonic processing capabilities
    // and advanced quantization features.
    //
    // ┌─ PER-CHANNEL PARAMETER SETUP ───────────────────────────────────────────────────────────────────┐
    // │ • 8 offset parameters: ±10V range with StepOffsetQuantity, read and played in tuning steps      │
    // │ • 8 slew parameters: 0 at the minimum, then exponential 0.1ms-10s, with SlewTimeQuantity        │
    // │ • Per-channel quantize strengths set in each offset knob's menu (not front-panel)               │
    // └─────────────────────────────────────────────────────────────────────────────────────────────────┘
    //
    // ┌─ GLOBAL CURVE SHAPING CONTROLS ─────────────────────────────────────────────────────────────────┐
    // │ • Rise shape: the slew while rising, fast then slow (-1) ↔ even (0) ↔ slow then fast (+1)       │
    // │ • Fall shape: the same while falling                                                            │
    // │ • Each shows its plain value; both are off the panel, so only a loaded patch sets them          │
    // └─────────────────────────────────────────────────────────────────────────────────────────────────┘
    //
    // ┌─ INPUT/OUTPUT PORT CONFIGURATION ───────────────────────────────────────────────────────────────┐
    // │ • POLY IN and IN 1-8: each channel's input, routed by routeChannelInputs (Eight channels)       │
    // │ • POLY OUT and OUT 1-8: every channel playing on one cable, and each channel on its own jack    │
    // │ • VCV Rack bypass routing: POLY IN to POLY OUT and each IN to its OUT when module is bypassed   │
    // └─────────────────────────────────────────────────────────────────────────────────────────────────┘
    //
    // ┌─ CUSTOM PARAMETER QUANTITY ARCHITECTURE ────────────────────────────────────────────────────────┐
    // │ • Each knob gives Rack its label, number and unit, and Rack formats the number and reads        │
    // │   typed text, so the knobs read as Rack's own do (Knobs read like Rack's in docs/design.md)     │
    // │ • StepOffsetQuantity: the tuning's whole steps an offset plays                                  │
    // │ • SlewTimeQuantity: an octave's slew time (0, then exponential 0.1ms-10s), in ms/oct or s/oct,  │
    // │   or with its channel's Constant time on the time every move takes, in ms or s                  │
    // └─────────────────────────────────────────────────────────────────────────────────────────────────┘
    //
    
    // Constructor - Initialize module with all parameters, inputs, outputs, and lights
    PolyQuanta() {
        // Configure VCV Rack module with total counts of each component type
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
        lightDivider.setDivision(kLightDivision);
        // A tuning change that moves the period keeps each offset's share of it (Offsets in steps in docs/design.md),
        // and the OCTAVE knobs' names follow the period's word (nameChannelControls)
        tuning.onPeriodChange = [this](float fromPeriodOct, float toPeriodOct) {
            keepOffsetShares(fromPeriodOct, toPeriodOct);
            nameChannelControls();
        };

        // Configure per-channel parameter controls, each named after its channel by nameChannelControls below
        for (int i = 0; i < kChannels; ++i) {
            // Offset parameter: kept in volts, played and read as the tuning's whole steps (Offsets in steps)
            // Range: -10V to +10V, default: 0V (no offset)
            auto* pq = configParam<hi::ui::StepOffsetQuantity>(OFF_PARAM[i], -10.f, 10.f, 0.f, "", "");
            pq->tuning = &tuning;                          // The playing table's steps, which the knob counts
            
            // Slew parameter: exponential time scaling for smooth voltage transitions
            // Range: 0.0 to 1.0 (0 is no glide, then every move's time with Constant time on, as it is by default, or an
            // octave's with it off, exponential from 0.1 ms to 10 s), default: 0.0 (instant)
            auto* sq = configParam<hi::ui::SlewTimeQuantity>(SL_PARAM[i], 0.f, 1.f, 0.0f, "", "");
            sq->constantTime = &settings.channels[i].constantTime;   // its time reads plainly with Constant time on
            
            // Each channel's quantize strength is in its offset knob's menu (ChannelSettings::quantizeStrength), not
            // on the panel
        }
        // The slew's shapes (glide::shapePower): -1 fast then slow, 0 an even rate, the default, +1 slow then fast
        configParam(RISE_SHAPE_PARAM, -1.f, 1.f, 0.f, "Rise shape");
        configParam(FALL_SHAPE_PARAM, -1.f, 1.f, 0.f, "Fall shape");

        // ═══════════════════════════════════════════════════════════════════════════
        // INPUT/OUTPUT PORT CONFIGURATION - Audio signal routing
        // ═══════════════════════════════════════════════════════════════════════════
        
        // Configure polyphonic input and output ports with descriptive hover text
        // POLY IN and POLY OUT are named "POLY V/oct", as the channels' IN and OUT are "CHANNEL 01 V/oct", since Rack adds
        // " input" or " output" (PortInfo::getFullName), which "POLY IN" would repeat (Channel names in docs/design.md),
        // and each is explained in its description
        configInput(POLY_INPUT, "POLY V/oct")->description = "Every channel without its own IN, from a poly cable, or a mono cable on every channel";
        configOutput(POLY_OUTPUT, "POLY V/oct")->description = "Every channel playing, on one cable";

        // Rack's bypass passes POLY IN straight to POLY OUT, and each IN to its OUT below
        configBypass(POLY_INPUT, POLY_OUTPUT);

        // ═══════════════════════════════════════════════════════════════════════════════════════════════════
        // The new panel's knobs and jacks, which do nothing yet: each reads as it will, so its tooltip is right, and each
        // is named after its channel by nameChannelControls below
        // ═══════════════════════════════════════════════════════════════════════════════════════════════════
        for (int c = 0; c < kChannels; ++c) {
            // The OCTAVE knob, its label and unit following the tuning's period as the channel's shift items do
            auto* shift = configParam<hi::ui::PeriodShiftQuantity>(CH_OCTAVE_PARAM + c, -5.f, 5.f, 0.f);
            shift->tuning = &tuning;
            shift->snapEnabled = true;
            configParam(CH_STRENGTH_PARAM + c, 0.f, 1.f, 1.f, "", "%", 0.f, 100.f);
            configParam(CH_DETUNE_PARAM + c, -100.f, 100.f, 0.f, "", "¢");
            configParam<hi::ui::OffAtZeroQuantity>(VIB_RATE_PARAM + c, 0.f, 20.f, 0.f, "", " Hz");
            configParam(VIB_DEPTH_PARAM + c, 0.f, 100.f, 20.f, "", "¢");
            configParam<hi::ui::TimeQuantity>(VIB_DELAY_PARAM + c, 0.f, 2.f, 0.f, "");
            // The slew row's knobs, as the channel's slew knob and the Rise and Fall shape knobs read
            configParam(CH_RISE_SHAPE_PARAM + c, -1.f, 1.f, 0.f, "");
            configParam<hi::ui::SlewTimeQuantity>(CH_FALL_TIME_PARAM + c, 0.f, 1.f, 0.f, "")->constantTime = &settings.channels[c].constantTime;
            configParam(CH_FALL_SHAPE_PARAM + c, -1.f, 1.f, 0.f, "");
            // The vibrato's shape
            configParam(VIB_OFFSET_PARAM + c, -1.f, 1.f, 0.f, "");
            configParam<hi::ui::TimeQuantity>(VIB_SWELL_PARAM + c, 0.f, 2.f, 0.f, "");
            configSwitch(VIB_WAVE_PARAM + c, 0.f, 2.f, 0.f, "", {"Sine", "Triangle", "Square"});
            configParam(VIB_WIDTH_PARAM + c, 0.f, 1.f, 0.5f, "", "%", 0.f, 100.f);
            configParam(VIB_DRIFT_PARAM + c, 0.f, 0.5f, 0.f, "", "%", 0.f, 100.f);
        }
        const char* const nothingYet = "Does nothing yet";
        // Each MOD input adds to its channel's knobs, MOD ALL to every channel's, one poly channel to each knob in its
        // block's reading order, which the port's description lists (blockKnob)
        std::string order;
        for (int k = 0; k < kBlockKnobs; ++k) order += string::f("%s%d %s", k ? ", " : "", k + 1, blockKnob(0, k).modWords);
        // Each channel's IN, OUT, MOD and CHANGE jacks, explained in their descriptions
        for (int c = 0; c < kChannels; ++c) {
            configInput(CH_INPUT + c)->description =
                string::f("Channel %d's own input, played in place of POLY IN's voice %d. A poly cable plays its first voice", c + 1, c + 1);
            configOutput(CH_OUTPUT + c)->description = string::f("Channel %d's output", c + 1);
            configBypass(CH_INPUT + c, CH_OUTPUT + c);
            configInput(MOD_INPUT + c)->description =
                string::f("Adds to channel %d's knobs, 10 V a knob's full travel, one poly channel each: %s. %s", c + 1, order.c_str(), nothingYet);
            configOutput(CHANGE_OUTPUT + c)->description = string::f("A trigger each time channel %d's note changes. %s", c + 1, nothingYet);
        }
        // Every channel's knobs and jacks named after it
        nameChannelControls();
        configInput(MOD_ALL_INPUT, "MOD ALL")->description =
            string::f("Adds to every channel's knobs, with each channel's own MOD, one poly channel each: %s. %s", order.c_str(), nothingYet);
        configOutput(CHANGES_OUTPUT, "CHANGES")->description = string::f("CHANGE 1-8 on one cable. %s", nothingYet);

        // Rack's own Randomize gives every knob and switch on the panel a fresh value, as Rack's default does, and
        // leaves a param with no control on the panel as it was, since the panel couldn't show the change (Rack's
        // Randomize on PolyQuanta in docs/design.md). A param Rack itself leaves out, such as a button, stays out.
        const hi::ui::layout::Table panel = polyQuantaLayout();
        for (int id = 0; id < PARAMS_LEN; ++id) {
            bool placed = false;
            for (const hi::ui::layout::Item& it : panel)
                placed = placed || (it.kind == hi::ui::layout::Kind::Param && it.id == id);
            paramQuantities[id]->randomizeEnabled = paramQuantities[id]->randomizeEnabled && placed;
        }
    }

    // ═══════════════════════════════════════════════════════════════════════════════════════════════════
    // JSON Persistence: dataToJson() and dataFromJson() - Save and Restore the Settings
    // ═══════════════════════════════════════════════════════════════════════════════════════════════════
    // Every setting a patch holds, and the channels' names, through the core's SettingsJson, which names each key.
    json_t* dataToJson() override {
        json_t* rootJ = json_object();
        hi::dsp::settingsToJson(rootJ, settings, kChannels);
        hi::dsp::channelNamesToJson(rootJ, names, kChannels);
        hi::dsp::tuningToJson(rootJ, tuning.settings());
        return rootJ;
    }

    // Loads every setting and name from the patch, a key it lacks keeping its default (Old patches in docs/design.md).
    // A load changes no knob for its tuning's period: the patch holds its knobs as they were saved.
    void dataFromJson(json_t* rootJ) override {
        hi::dsp::QuantaSettings loaded;
        hi::dsp::settingsFromJson(rootJ, loaded, kChannels);
        settings = loaded;
        hi::dsp::ChannelNames loadedNames;
        hi::dsp::channelNamesFromJson(rootJ, loadedNames, kChannels);
        names = loadedNames;
        hi::dsp::TuningSettings loadedTuning;
        hi::dsp::tuningFromJson(rootJ, loadedTuning);
        tuning.load(loadedTuning);                  // publishes its table, which resets the latches
        nameChannelControls();                      // after the tuning, whose period OCTAVE's name follows
    }

    // ═══════════════════════════════════════════════════════════════════════════════════════════════════
    // Module Lifecycle: onReset() - Initialize
    // ═══════════════════════════════════════════════════════════════════════════════════════════════════
    // Rack's Initialize returns the module to a new module's state (Initialize in docs/design.md): Rack resets every
    // knob just before this (Module::onReset), and this resets every setting the patch holds, the names and the tuning,
    // root and scale as a new module has them, the outputs, the latches, strum's delays and the vibrato, and the lights.
    // The tuning's load calls no onPeriodChange, so the step knobs stay as Rack reset them.
    void onReset() override {
        engine.initialize();                                            // Outputs, strum, the latches and the vibrato
        for (int i = 0; i < kChannels; ++i) {
            lights[CH_LIGHT + 2*i + 0].setBrightness(0.f);             // Turn off positive LED
            lights[CH_LIGHT + 2*i + 1].setBrightness(0.f);             // Turn off negative LED
        }
        settings = hi::dsp::QuantaSettings();
        names = hi::dsp::ChannelNames();
        tuning.load(hi::dsp::TuningSettings());                         // publishes its table, which resets the latches
        nameChannelControls();                                          // after the tuning, whose period OCTAVE's name follows
    }

    // After a tuning change from `fromPeriodOct` to `toPeriodOct` octaves: each channel's offset knob keeps its share
    // of the period, within its travel, as the scale stretches across the new tuning (Offsets in steps in
    // docs/design.md). On the UI thread, within the tuning change's undo step.
    void keepOffsetShares(float fromPeriodOct, float toPeriodOct) {
        auto kept = [this, fromPeriodOct, toPeriodOct](int id, float volts) {
            rack::engine::ParamQuantity* q = paramQuantities[id];
            return rack::clamp(hi::dsp::offsetKeepingShare(volts, fromPeriodOct, toPeriodOct), q->getMinValue(), q->getMaxValue());
        };
        for (int c = 0; c < kChannels; ++c)
            params[OFF_PARAM[c]].setValue(kept(OFF_PARAM[c], params[OFF_PARAM[c]].getValue()));
    }

    // ═══════════════════════════════════════════════════════════════════════════════════════════════════
    // Audio/DSP: process()
    // ═══════════════════════════════════════════════════════════════════════════════════════════════════
    // Reads the ports and knobs, runs the per-sample chain in core (hi::dsp::QuantaEngine, which
    // src/core/QuantaEngine.hpp describes), and writes the outputs and the channel lights. It allocates nothing and
    // takes no locks.
    void process(const ProcessArgs& args) override {
        // The newest tuning tables, the only tuning state the engine reads; they stay valid until the next call
        const hi::dsp::QuantizerTables& tables = tuning.acquire();

        // ───────────────────────────────────────────────────────────────────────────────────────────────
        // The engine, on this sample's inputs and knobs
        // ───────────────────────────────────────────────────────────────────────────────────────────────
        // Each channel's input from its own IN, POLY IN's voice or spreading, and the width Auto plays (Eight channels
        // in docs/design.md)
        rack::engine::Input& polyIn = inputs[POLY_INPUT];
        jacks.polyChannels = polyIn.isConnected() ? polyIn.getChannels() : 0;
        jacks.polyVolts = polyIn.getVoltages();
        for (int c = 0; c < kChannels; ++c) {
            rack::engine::Input& own = inputs[CH_INPUT + c];
            jacks.plugged[c] = own.isConnected();
            jacks.own[c] = own.getVoltage(0);                           // a poly cable's first voice
        }
        jacks.spreading = settings.output.spreading;
        hi::dsp::QuantaEngine::Inputs& in = engineIn;
        in.autoWidth = hi::dsp::routeChannelInputs(jacks, kChannels, in.in);
        for (int c = 0; c < kChannels; ++c) {
            in.offsetKnob[c] = params[OFF_PARAM[c]].getValue();
            in.slewKnob[c] = params[SL_PARAM[c]].getValue();
        }
        in.riseShape = params[RISE_SHAPE_PARAM].getValue();
        in.fallShape = params[FALL_SHAPE_PARAM].getValue();
        in.sampleTime = args.sampleTime;
        in.sampleRate = args.sampleRate;
        hi::dsp::QuantaEngine::Outputs& out = engineOut;
        engine.process(settings, tables, in, out);

        // POLY OUT: its channel count while this sample's voltages are written, then after the sample, which a
        // finished fade-out switches, zeroing the voltages above the new count (Rack's Port::setChannels)
        rack::engine::Output& outPort = outputs[POLY_OUTPUT];
        outPort.setChannels(out.width);
        for (int c = 0; c < out.width; ++c) outPort.setVoltage(out.volts[c], c);
        outPort.setChannels(out.widthAfter);
        // OUT 1-8: each playing channel's own output, which the width's fade leaves alone, and 0 V for the others, a
        // channel the fade-out drops included
        for (int c = 0; c < kChannels; ++c)
            outputs[CH_OUTPUT + c].setVoltage(c < out.playing ? engine.lastOut(c) : 0.f);

        // The channel lights, every kLightDivision samples, smoothing over that time: each processed channel's output,
        // and the other channels dark
        if (lightDivider.process()) {
            const float lightDt = args.sampleTime * (float)kLightDivision;
            for (int c = 0; c < out.width; ++c)
                hi::ui::led::setBipolar(lights[CH_LIGHT + 2*c + 0], lights[CH_LIGHT + 2*c + 1], engine.lastOut(c), lightDt);
            for (int c = out.width; c < kChannels; ++c) {
                lights[CH_LIGHT + 2*c + 0].setBrightness(0.f);
                lights[CH_LIGHT + 2*c + 1].setBrightness(0.f);
            }
        }
    }
};

// ═════════════════════════════════════════════════════════════════════════════════════════
// Parameter Index Mapping Arrays
// ═════════════════════════════════════════════════════════════════════════════════════════
// These arrays provide convenient mapping from compact indices (0-7) to the generated
// parameter enum IDs, enabling loop-based access to per-channel controls without hardcoding
// individual parameter names throughout the codebase.
// ═════════════════════════════════════════════════════════════════════════════════════════

/**
 * @brief Maps channel indices (0-7) to slew parameter enum IDs
 * @note Required as out-of-class definition for C++11 compliance
 */
const int PolyQuanta::SL_PARAM[PolyQuanta::kChannels] = {
    PolyQuanta::SL1_PARAM,  PolyQuanta::SL2_PARAM,                   // Channels 1-2
    PolyQuanta::SL3_PARAM,  PolyQuanta::SL4_PARAM,                   // Channels 3-4
    PolyQuanta::SL5_PARAM,  PolyQuanta::SL6_PARAM,                   // Channels 5-6
    PolyQuanta::SL7_PARAM,  PolyQuanta::SL8_PARAM                    // Channels 7-8
};

/**
 * @brief Maps channel indices (0-7) to offset parameter enum IDs
 * @note Required as out-of-class definition for C++11 compliance
 */
const int PolyQuanta::OFF_PARAM[PolyQuanta::kChannels] = {
    PolyQuanta::OFF1_PARAM,  PolyQuanta::OFF2_PARAM,                 // Channels 1-2
    PolyQuanta::OFF3_PARAM,  PolyQuanta::OFF4_PARAM,                 // Channels 3-4
    PolyQuanta::OFF5_PARAM,  PolyQuanta::OFF6_PARAM,                 // Channels 5-6
    PolyQuanta::OFF7_PARAM,  PolyQuanta::OFF8_PARAM                  // Channels 7-8
};

// The folder of the last file picked for import in this Rack session, whether it imported or not, where the next
// import's dialog opens (Imports start in the last folder in docs/design.md). Never saved, since a patch holds its
// tuning, not a file path.
static std::string lastScalaFolder;

// The Tuning menu's import: the system's file dialog for a .scl file, from the Rack SDK's osdialog as Rack's own
// Open dialog is, then the file played, through `record` as the menu's undo step, or why it failed in a warning
// dialog, as Rack shows its own load errors. Only the import is the step, not the dialog's wait, during which
// process() runs on.
static void importScalaFromDialog(PolyQuanta* m, const hi::ui::menu::RecordStep& record) {
    osdialog_filters* filters = osdialog_filters_parse("Scala scale (.scl):scl");
    char* chosen = osdialog_file(OSDIALOG_OPEN, lastScalaFolder.empty() ? nullptr : lastScalaFolder.c_str(), nullptr, filters);
    osdialog_filters_free(filters);
    if (!chosen) return;           // cancelled
    const std::string path = chosen;
    std::free(chosen);
    lastScalaFolder = rack::system::getDirectory(path);
    std::string failure;
    record([m, &path, &failure]{ failure = m->importScala(path); });
    if (!failure.empty()) osdialog_message(OSDIALOG_WARNING, OSDIALOG_OK, failure.c_str());
}

// Each knob's own menu items, after Rack's: a channel's slew or step settings, and its quantize strength, detune and
// vibrato. Each change is one undo step (Menu changes undo in docs/design.md). Copying a channel is its name box's
// (appendNameBoxMenu), as Channel menu sections says.
// A free function, so the module harness can build any knob's menu and drive its items without a window.
static void appendKnobMenu(rack::ui::Menu* menu, PolyQuanta* m, int paramId) {
    hi::ui::menu::ModuleScope owner(m);                               // Every item reads and changes the module
    hi::dsp::QuantaSettings& s = m->settings;
    const int count = PolyQuanta::kChannels;
    for (int i = 0; i < count; ++i) {
        if (paramId == PolyQuanta::SL_PARAM[i]) {
            hi::ui::appendChannelSlewItems(menu, s.channels, count, i, s.quantizer);
        }
        if (paramId == PolyQuanta::OFF_PARAM[i]) {
            hi::ui::appendChannelOffsetItems(menu, s.channels[i], m->tuning);
            hi::ui::appendStrengthItems(menu, s.channels, count, i);
            hi::ui::appendDetuneItems(menu, s.channels, count, i);
            hi::ui::appendVibratoItems(menu, s.channels, count, i);
        }
    }
}

// Channel `c`'s name box's menu, which a right click on `field`, the box, opens (Copy a channel in docs/design.md):
// Rack's own text items, Cut, Copy, Paste and Select all, as Rack's text fields offer them, then, given module `m`,
// "Copy settings to ▸", which gives the channel's every setting and every knob in its block, but not its name, to the
// channels picked, as one undo step. Each text item selects the box first, as Rack's do after acting, so a Cut or a
// Paste changes the name within the box's own rename step, as typing does (NameBox), and once the module is gone,
// with its box, it does nothing. A free function, so the module harness builds it without a window.
static void appendNameBoxMenu(rack::ui::Menu* menu, PolyQuanta* m, int c, rack::ui::TextField* field) {
    const hi::ui::menu::MenuModule owner(m);
    auto textItem = [menu, field, owner](const char* text, const char* key, std::function<void(rack::ui::TextField*)> act) {
        menu->addChild(rack::createMenuItem(text, std::string(RACK_MOD_CTRL_NAME "+") + key, [field, owner, act]{
            if (owner.gone()) return;
            APP->event->setSelectedWidget(field);
            act(field);
        }));
    };
    textItem("Cut", "X", [](rack::ui::TextField* f){ f->cutClipboard(); });
    textItem("Copy", "C", [](rack::ui::TextField* f){ f->copyClipboard(); });
    textItem("Paste", "V", [](rack::ui::TextField* f){ f->pasteClipboard(); });
    textItem("Select all", "A", [](rack::ui::TextField* f){ f->selectAll(); });
    if (!m) return;
    menu->addChild(new rack::ui::MenuSeparator);
    hi::ui::menu::ModuleScope scope(m);                               // The copy reads and changes the module
    menu->addChild(hi::ui::createCopySettingsItem(m->settings, PolyQuanta::kChannels, c, [m](int from, int to){
        for (int k = 0; k < PolyQuanta::kBlockKnobs; ++k)
            m->params[(size_t)PolyQuanta::blockKnob(to, k).id].setValue(m->params[(size_t)PolyQuanta::blockKnob(from, k).id].getValue());
    }));
}

// The global strip's boxes, in its order from the left: the preset, which nothing sets yet, then the tuning, root and
// scale (Global strip in docs/design.md).
enum GlobalStripBox { kPresetBox, kTuningBox, kRootBox, kScaleBox, kGlobalStripBoxes };

// The item whose value global strip box `box` shows and whose submenu it opens: the Tuning, Root or Scale item, built on
// `tuning`, the module's, its Tuning menu's import through `m`'s file dialog, or none without a module; nullptr for the
// preset box, which opens nothing yet. A free function, so the module harness builds what each box shows and opens.
static hi::ui::menu::StayOpenItem* globalStripItem(int box, hi::dsp::TuningModel& tuning, PolyQuanta* m) {
    switch (box) {
        case kTuningBox:
            return hi::ui::createTuningItem(tuning, [m](const hi::ui::menu::RecordStep& record){ if (m) importScalaFromDialog(m, record); });
        case kRootBox: return hi::ui::createRootItem(tuning);
        case kScaleBox: return hi::ui::createScaleItem(tuning);
        default: return nullptr;
    }
}

// ═════════════════════════════════════════════════════════════════════════════════════════
// The Panel's Layout - One Table of Positions and Sizes
// ═════════════════════════════════════════════════════════════════════════════════════════
// The panel is a plain background, res/PolyQuanta-orange.svg's orange or res/PolyQuanta.svg's dark grey, under dark
// sections and labels drawn in code, whose new knobs and jacks do nothing yet (Layout modules instead of sketches
// in CLAUDE.md): the title between the top screws; IN 1-8 and POLY IN down the left edge with MOD 1-8 and MOD ALL
// beside them, and OUT 1-8 and POLY OUT down the right with CHANGE 1-8 and CHANGES beside them, on black, so their
// cables hang clear of the knobs; the global strip along the top, its preset, tuning, root and scale boxes each
// between arrows; and PolyQuanta's 8 channel blocks in 4 columns of 2 rows, each knob in its ring (The panel's
// sections, Title between the screws, Global strip, Channels grouped on the panel, Knob rings and Eight channels in
// docs/design.md). Every position is one of the mm constants below.
namespace pqlayout {
    const float kWidth = 48.f * hi::ui::layout::kHpMM;           // 48 HP (The panel's sections)
    const float kMargin = 1.f;                                    // the panel's sides to the frames, and between frames
    const float kPad = 0.8f;                                      // a frame's edge to what it holds
    const float kBandInset = hi::ui::layout::kScrewMM + 0.5f;     // the sections clear the screws above and below them
    const float kLabelPx = 7.f;                                   // a control's label
    const float kHeaderPx = 9.f;                                  // a block's name and readout
    const float kLabelGap = 0.4f;                                 // a control's edge to its label
    // A block's least gaps between its rows, which each block widens by the same amount to fill its height
    const float kHeaderGap = 0.8f;                                // a block's header to its first knobs' rings
    const float kRowGap = 0.8f;                                   // the vibrato's first row's labels to its second's rings
    const float kBoxPadX = 0.6f, kBoxPadY = 0.4f;                 // a name, readout or strip box around its widest text
    const float kDividerGap = 0.6f;                               // a block's divider row to the knob rows around it, and
                                                                  // a divider's line to its labels, the labels' clearance
    const float kDividerLineMM = 0.3f;                            // a divider's thickness
    // The title, centred between the top screws, its capitals centred between the panel's top edge and the global
    // strip's: 12 px, its capitals about 2.5 mm tall, the most whole px that keeps its box the labels' 0.6 mm clear of
    // the strip
    const char* const kTitle = "POLYQUANTA: EXPRESSIVE POLYPHONIC QUANTIZER";
    const float kTitlePx = 12.f;
    // The global strip's boxes, at 8 px, the size at which the longest scale fits with the gaps between the boxes kept
    // wider than an arrow, each as wide as the longest value it likely shows, as Share Tech Mono draws it: a preset's
    // name of up to 16 characters, which nothing names yet, the longest built-in tuning's name, the widest root, a step
    // of 120-EDO, and the longest preset scale's name with its MOS. A longer value, such as an imported tuning's
    // description, is cut short with "…" (hi::ui::layout::MenuBox).
    const float kStripPx = 8.f;
    const int kPresetNameLength = 16;
    const char* const kPresetPrompt = "SELECT PRESET";               // the preset box's text until a preset is picked
    const char* const kTuningWidest = "Quarter-comma meantone";
    const char* const kRootWidest = "100 (A# +43.48¢)";
    const char* const kScaleWidest = "Chord: Quartal Triad (1–4–b7), MOS 3/gen 5";
    const float kArrowW = 1.8f, kArrowH = 2.4f;                   // the ◀ and ▶ beside each box
    const float kArrowGap = 0.6f;                                 // an arrow to its box
    const char* const kReadoutWidest = "-12000.00¢";              // the widest readout, CentsDisplay's limit
}

// PolyQuanta's panel layout (hi::ui::layout): the screws, the title, every control, knob ring, light, readout, name
// box, strip box and arrow the panel shows, and each label, divider and section. Every gap between two sections is
// kMargin, as the blocks have side by side, so the two block rows fill the height the strip leaves, each block's extra
// height spread evenly over the gaps between its rows (The panel's sections in docs/design.md). A free function, so the
// module harness checks its geometry without a window.
static hi::ui::layout::Table polyQuantaLayout() {
    using namespace hi::ui::layout;
    using namespace pqlayout;
    typedef PolyQuanta P;
    Table t;
    auto add = [&t](Kind kind, int id, float x, float y, float w, float h, int frame) {
        Item it;
        it.kind = kind; it.id = id; it.x = x; it.y = y; it.w = w; it.h = h; it.frame = frame;
        t.push_back(it);
        return (int)t.size() - 1;
    };
    auto frame = [&add](float left, float top, float right, float bottom) {
        return add(Kind::Frame, -1, (left + right) * 0.5f, (top + bottom) * 0.5f, right - left, bottom - top, -1);
    };
    // A label in capitals at `px`, centred on x, its top at `top`, in frame `fr`, or on the panel's background at -1
    auto label = [&t, &add](const std::string& text, float px, float x, float top, int fr) {
        const float w = textWidthMM(text, px), h = textHeightMM(px);
        const int i = add(Kind::Label, -1, x, top + h * 0.5f, w, h, fr);
        t[(size_t)i].text = text;
        t[(size_t)i].textPx = px;
    };
    // Knob `k` of channel c's block (PolyQuanta::blockKnob) and its ring, `slot` mm apart from the frame's left, the
    // first `first` places in, its ring's top at `ringTop`, labelled below the knob
    Item knob;
    knob.kind = Kind::Param; knob.w = knob.h = kTrimpotMM;
    const float ringOver = -knobRing(knob).top();                // a ring's top over its knob's centre
    auto knobRow = [&](int fr, int c, float left, float slot, float first, float ringTop, int from, int count) {
        for (int i = 0; i < count; ++i) {
            const P::BlockKnob k = P::blockKnob(c, from + i);
            knob.id = k.id; knob.frame = fr;
            knob.x = left + kPad + slot * ((float)i + first);
            knob.y = ringTop + ringOver;
            t.push_back(knobRing(knob));
            t.push_back(knob);
            label(k.label, kLabelPx, knob.x, knob.y + kTrimpotMM * 0.5f + kLabelGap, fr);
        }
    };

    // The screws in the corners, as Rack's panels have them
    const float H = kPanelHeightMM, W = kWidth, s = kScrewMM;
    int screw = 0;
    for (float sy : {s * 0.5f, H - s * 0.5f})
        for (float sx : {s * 0.5f, W - s * 0.5f}) add(Kind::Screw, screw++, sx, sy, s, s, -1);

    // The title, centred between the top screws, its capitals centred between the panel's top edge and the strip's,
    // kBandInset
    label(kTitle, kTitlePx, W * 0.5f, kBandInset * 0.5f - capitalsMiddleMM(kTitlePx), -1);

    // The heights: every section between the screws' rows, the two block rows filling what the strip leaves, kMargin
    // under it and apart
    const float labelH = textHeightMM(kLabelPx), headerH = textHeightMM(kHeaderPx);
    const float boxW = textWidthMM(kReadoutWidest, kHeaderPx) + 2.f * kBoxPadX;
    const float top = kBandInset, bottom = H - kBandInset;
    const float boxH = headerH + 2.f * kBoxPadY;
    const float knobRowH = ringOver + kTrimpotMM * 0.5f + kLabelGap + labelH;   // a ring's top to its knob's label's foot
    const float dividerRowH = 2.f * kDividerGap + labelH;                         // a divider row with its gaps
    const float stripBoxH = textHeightMM(kStripPx) + 2.f * kBoxPadY;
    const float topBottom = top + 2.f * kPad + stripBoxH;       // the global strip's foot
    const float blockH = (bottom - topBottom - 2.f * kMargin) / 2.f;
    // A block's height over its least, its header, four knob rows and two divider rows at their least gaps, added to
    // each of its six gaps between its header and rows alike
    const float leastBlockH = 2.f * kPad + boxH + kHeaderGap + 4.f * knobRowH + 2.f * dividerRowH + kRowGap;
    const float spread = (blockH - leastBlockH) / 6.f;

    // Four strips of jacks, each jack over its label, centred in a ninth of the height, the strips as wide as their
    // widest label needs: IN 1-8 then POLY IN down the left edge with MOD 1-8 then MOD ALL beside them, and OUT 1-8
    // then POLY OUT down the right edge with CHANGE 1-8 then CHANGES beside them, the outputs on black
    const float columnW = std::max(2.f * kPad + kJackMM, 2.f * kPad + textWidthMM("POLY OUT", kLabelPx));
    const float columnSlot = (bottom - top - 2.f * kPad) / (float)(P::kChannels + 1);
    const struct { float left; Kind kind; int first, poly; const char* name; const char* polyName; } strips[] = {
        {kMargin, Kind::Input, P::CH_INPUT, P::POLY_INPUT, "IN ", "POLY IN"},
        {2.f * kMargin + columnW, Kind::Input, P::MOD_INPUT, P::MOD_ALL_INPUT, "MOD ", "MOD ALL"},
        {W - 2.f * (kMargin + columnW), Kind::Output, P::CHANGE_OUTPUT, P::CHANGES_OUTPUT, "CHANGE ", "CHANGES"},
        {W - kMargin - columnW, Kind::Output, P::CH_OUTPUT, P::POLY_OUTPUT, "OUT ", "POLY OUT"}};
    for (const auto& strip : strips) {
        const int fr = frame(strip.left, top, strip.left + columnW, bottom);
        t[(size_t)fr].black = strip.kind == Kind::Output;
        const float x = strip.left + columnW * 0.5f;
        for (int n = 1; n <= P::kChannels + 1; ++n) {
            const bool poly = n > P::kChannels;
            const float y = top + kPad + columnSlot * (float)(n - 1) + (columnSlot - (kJackMM + kLabelGap + labelH)) * 0.5f + kJackMM * 0.5f;
            add(strip.kind, poly ? strip.poly : strip.first + n - 1, x, y, kJackMM, kJackMM, fr);
            label(poly ? std::string(strip.polyName) : strip.name + std::to_string(n), kLabelPx, x, y + kJackMM * 0.5f + kLabelGap, fr);
        }
    }
    const float innerLeft = 3.f * kMargin + 2.f * columnW, innerRight = W - innerLeft;
    const float inner = innerRight - innerLeft;                  // the width the strip and the blocks fill

    // The global strip: the preset, tuning, root and scale boxes, each as wide as its widest value and between a left
    // and a right arrow, the strip's width left over shared evenly between them
    const std::string widest[kGlobalStripBoxes] = {std::string((size_t)kPresetNameLength, 'W'), kTuningWidest, kRootWidest, kScaleWidest};
    float stripBoxW[kGlobalStripBoxes], groupsW = 0.f;
    for (int b = 0; b < kGlobalStripBoxes; ++b) {
        stripBoxW[b] = textWidthMM(widest[b], kStripPx) + 2.f * kBoxPadX;
        groupsW += stripBoxW[b] + 2.f * (kArrowW + kArrowGap);
    }
    const int strip = frame(innerLeft, top, innerRight, topBottom);
    const float stripY = top + kPad + stripBoxH * 0.5f;
    const float groupGap = (inner - 2.f * kPad - groupsW) / (float)(kGlobalStripBoxes - 1);
    float x = innerLeft + kPad;
    for (int b = 0; b < kGlobalStripBoxes; ++b) {
        add(Kind::Arrow, kArrowLeft, x + kArrowW * 0.5f, stripY, kArrowW, kArrowH, strip);
        x += kArrowW + kArrowGap;
        const int box = add(Kind::MenuBox, b, x + stripBoxW[b] * 0.5f, stripY, stripBoxW[b], stripBoxH, strip);
        t[(size_t)box].text = widest[b];
        t[(size_t)box].textPx = kStripPx;
        x += stripBoxW[b] + kArrowGap;
        add(Kind::Arrow, kArrowRight, x + kArrowW * 0.5f, stripY, kArrowW, kArrowH, strip);
        x += kArrowW + groupGap;
    }

    // The channel blocks, channels 1-4 over 5-8: a header of the name box at the left, the readout at the right and the
    // light centred between them, the Step, Octave, Strength and Detune knobs, then a divider broken by the RISE, SLEW
    // and FALL labels over the rise's and fall's times and curves, and one broken by the VIBRATO label over the
    // vibrato's two rows, Rate, Depth, Offset and Delay over Swell, Wave, Width and Drift, every row on the top row's
    // places (PolyQuanta::blockKnob)
    const float blockW = (inner - 3.f * kMargin) / 4.f;
    const float slot = (blockW - 2.f * kPad) / 4.f;
    for (int c = 0; c < P::kChannels; ++c) {
        const float left = innerLeft + (float)(c % 4) * (blockW + kMargin), right = left + blockW;
        const float blockTop = topBottom + kMargin + (float)(c / 4) * (blockH + kMargin);
        const int fr = frame(left, blockTop, right, blockTop + blockH);
        const float headerY = blockTop + kPad + boxH * 0.5f;
        const int name = add(Kind::NameBox, c, left + kPad + boxW * 0.5f, headerY, boxW, boxH, fr);
        t[(size_t)name].textPx = kHeaderPx;
        t[(size_t)name].text = hi::dsp::defaultChannelName(c);
        const int readout = add(Kind::Readout, c, right - kPad - boxW * 0.5f, headerY, boxW, boxH, fr);
        t[(size_t)readout].textPx = kHeaderPx;
        t[(size_t)readout].text = kReadoutWidest;
        add(Kind::Light, P::CH_LIGHT + 2 * c, (left + right) * 0.5f, headerY, kSmallLightMM, kSmallLightMM, fr);
        const float row0 = blockTop + kPad + boxH + kHeaderGap + spread;   // each knob row by its rings' top
        knobRow(fr, c, left, slot, 0.5f, row0, 0, 4);
        // A divider broken by its labels, each centred on its x, under the knob row whose rings' top is `above`: a line
        // from the block's padding to its first label, between each two, and from its last to the padding, each
        // kDividerGap clear of the labels. Returns the divider's top.
        const float middle = (left + right) * 0.5f;
        struct DividerLabel { const char* text; float x; };
        auto dividerRow = [&](float above, std::initializer_list<DividerLabel> labels) {
            const float dividerTop = above + knobRowH + kDividerGap + spread, dividerY = dividerTop + labelH * 0.5f;
            float lineL = left + kPad;
            for (const DividerLabel& l : labels) {
                const float w = textWidthMM(l.text, kLabelPx);
                label(l.text, kLabelPx, l.x, dividerTop, fr);
                const float lineR = l.x - w * 0.5f - kDividerGap;
                add(Kind::Divider, -1, (lineL + lineR) * 0.5f, dividerY, lineR - lineL, kDividerLineMM, fr);
                lineL = l.x + w * 0.5f + kDividerGap;
            }
            const float lineR = right - kPad;
            add(Kind::Divider, -1, (lineL + lineR) * 0.5f, dividerY, lineR - lineL, kDividerLineMM, fr);
            return dividerTop;
        };
        // The next knob row's rings' top under a divider row whose top is `dividerTop`
        auto rowUnder = [&](float dividerTop) { return dividerTop + labelH + kDividerGap + spread; };
        // The slew row: RISE, SLEW and FALL on its divider, RISE and FALL centred over their halves and SLEW at the
        // middle, over each half's time and curve, with a line down the middle between the halves, from kDividerGap
        // under the SLEW label to the knob labels' foot
        const float slewTop = dividerRow(row0, {{"RISE", left + kPad + slot}, {"SLEW", middle}, {"FALL", left + kPad + 3.f * slot}});
        const float row1 = rowUnder(slewTop);
        knobRow(fr, c, left, slot, 0.5f, row1, 4, 4);
        const float splitTop = slewTop + labelH + kDividerGap, splitBottom = row1 + knobRowH;
        add(Kind::Divider, -1, middle, (splitTop + splitBottom) * 0.5f, kDividerLineMM, splitBottom - splitTop, fr);
        const float row2 = rowUnder(dividerRow(row1, {{"VIBRATO", middle}}));
        knobRow(fr, c, left, slot, 0.5f, row2, 8, 4);
        knobRow(fr, c, left, slot, 0.5f, row2 + knobRowH + kRowGap + spread, 12, 4);
    }
    return t;
}

// The panel's look choices, the widget's own: kept until the patch loads again and never saved, so they change
// nothing in the module and record no undo step (Menu changes undo in docs/design.md).
struct PolyQuantaPanelChoices {
    hi::ui::layout::Look look;
};

// The themes the Panel section offers, by their names.
struct PolyQuantaTheme { hi::ui::layout::Theme theme; const char* name; };
static const PolyQuantaTheme kPolyQuantaThemes[] = {
    {hi::ui::layout::Theme::Dark, "Dark"},
    {hi::ui::layout::Theme::Orange, "Orange"},
    {hi::ui::layout::Theme::Auto, "Auto"},
};

// The panel file of the plain background `theme` shows, Auto's by Rack's dark panel setting.
static const char* themeFile(hi::ui::layout::Theme theme) {
    return hi::ui::layout::shownTheme(theme) == hi::ui::layout::Theme::Dark ? "res/PolyQuanta.svg" : "res/PolyQuanta-orange.svg";
}

// The panel file to load once the theme `theme` shows is no longer `drawn`, the theme whose background the panel
// shows, which it then becomes, or nullptr while they're the same. A free function, so the module harness checks when
// the widget's step() swaps the background.
static const char* themeFileToLoad(hi::ui::layout::Theme theme, hi::ui::layout::Theme& drawn) {
    const hi::ui::layout::Theme shown = hi::ui::layout::shownTheme(theme);
    if (shown == drawn) return nullptr;
    drawn = shown;
    return themeFile(shown);
}

// Where a sample CV moves a knob, by its scaled setting, so the rings' CV arcs can be judged before anything gives CV:
// a quarter of its travel on, or back for a setting in the travel's last quarter, so every knob shows one.
static float sampleCvMove(float setting) { return setting <= 0.75f ? setting + 0.25f : setting - 0.25f; }

// The ring of table item `ring`, around its knob of module `m`, if any, its CV arc the sample's while the Panel
// section's "Sample CV arcs" is on. A free function, so the module harness builds it without a window.
static hi::ui::layout::KnobRing* polyQuantaRing(const hi::ui::layout::Item& ring, PolyQuanta* m, const hi::ui::layout::Look* look) {
    hi::ui::layout::KnobRing* r = new hi::ui::layout::KnobRing(ring);
    r->quantity = m ? m->paramQuantities[(size_t)ring.id] : nullptr;
    r->cvMoves = [look](float setting) { return look->sampleCvArcs ? sampleCvMove(setting) : setting; };
    return r;
}

// Global strip box `it` of module `m`, if any: the preset box's prompt, which a click opens nothing from, or the value
// of its item (globalStripItem), which a click opens the submenu of as a menu of its own, as the item would from a
// menu, so each change is one undo step. In the module browser, which has no module, a box shows a new module's
// tuning, which `browserTuning` holds from the first box that needs it, and a click opens nothing. A free function,
// so the module harness builds each box from the table.
static hi::ui::layout::MenuBox* polyQuantaStripBox(const hi::ui::layout::Item& it, PolyQuanta* m,
                                                   std::unique_ptr<hi::dsp::TuningModel>& browserTuning) {
    hi::ui::layout::MenuBox* box = new hi::ui::layout::MenuBox(it, pqlayout::kBoxPadX);
    const int which = it.id;
    if (which == kPresetBox) {
        box->value = []{ return std::string(pqlayout::kPresetPrompt); };
        return box;
    }
    if (!m && !browserTuning) browserTuning.reset(new hi::dsp::TuningModel);
    hi::dsp::TuningModel& tuning = m ? m->tuning : *browserTuning;
    std::shared_ptr<hi::ui::menu::StayOpenItem> shown;
    {
        hi::ui::menu::ModuleScope owner(m);
        shown.reset(globalStripItem(which, tuning, m));
    }
    box->value = [shown]{ return shown->getRightText(); };
    if (m) box->openMenu = [m, which]{
        hi::ui::menu::ModuleScope owner(m);
        hi::ui::menu::openSourcedMenu(globalStripItem(which, m->tuning, m));
    };
    return box;
}

// The module menu's Panel section: "Theme ▸", Dark, Orange or Auto, the shared stay-open items, so they can be
// compared without reopening the menu, drawn from the next frame; "Sample CV arcs", which shows a sample CV arc on
// every knob's ring; and, given `exportLayout`, "Export layout SVG (user folder)", which runs it. The export writes the
// panel's layout for drawing its art, so only a dev build gives it (Dev-build tools in docs/design.md). It changes
// nothing in the module, so it's Rack's own item, which closes the menu, and records no undo step (Menu changes undo).
// A free function, so the module harness builds it without a window.
static void appendPanelMenu(rack::ui::Menu* menu, PolyQuantaPanelChoices& choices, std::function<void()> exportLayout) {
    using hi::ui::layout::Theme;
    hi::ui::menu::addSection(menu, "Panel");
    hi::ui::layout::Look* look = &choices.look;
    menu->addChild(hi::ui::menu::createSubmenuItem("Theme", [look](rack::ui::Menu* sub) {
        for (const PolyQuantaTheme& t : kPolyQuantaThemes) {
            const Theme theme = t.theme;
            sub->addChild(hi::ui::menu::createCheckItem(t.name, "",
                [look, theme]{ return look->theme == theme; },
                [look, theme]{ look->theme = theme; }));
        }
    })->withValue([look]{
        for (const PolyQuantaTheme& t : kPolyQuantaThemes) if (t.theme == look->theme) return std::string(t.name);
        return std::string();
    }));
    menu->addChild(hi::ui::menu::createBoolPtrItem("Sample CV arcs", &look->sampleCvArcs));
    if (exportLayout) menu->addChild(rack::createMenuItem("Export layout SVG (user folder)", "", exportLayout));
}

// The module menu, its sections in the order Module menu order in docs/design.md gives: Quantization, the core's menus
// in src/core/ui/QuantizerMenus.hpp but the tuning, root and scale, which the global strip's boxes open
// (globalStripItem); Output, the channel count with its fade time; and Panel (appendPanelMenu), with `exportLayout`. Each change is one undo step
// (Menu changes undo in docs/design.md). A free function, so the module harness builds it without a window.
static void appendModuleMenu(rack::ui::Menu* menu, PolyQuanta* m, PolyQuantaPanelChoices& choices,
                             std::function<void()> exportLayout) {
    hi::ui::menu::ModuleScope owner(m);

    hi::ui::menu::addSection(menu, "Quantization");
    hi::ui::appendSignalChainMenu(menu, m->settings.quantizer);
    hi::ui::appendRoundMenu(menu, m->settings.quantizer);
    hi::ui::appendStickinessMenu(menu, m->settings.quantizer, m->tuning);
    hi::ui::appendStrumMenu(menu, m->settings.strum);

    // The channel count, Auto to play up to the highest channel with something to play or 1-8, channel spreading, and
    // the fade at a change of count, which keeps POLY OUT from popping (Eight channels in docs/design.md)
    hi::ui::menu::addSection(menu, "Output");
    menu->addChild(hi::ui::menu::createSubmenuItem("Channels", [m](rack::ui::Menu* sm){
        sm->addChild(hi::ui::menu::createCheckItem("Auto (match inputs)", "",
            [m]{ return m->settings.output.forcedChannels == 0; },
            [m]{ m->settings.output.forcedChannels = 0; }));
        sm->addChild(new MenuSeparator);
        for (int n = 1; n <= PolyQuanta::kChannels; ++n) {
            sm->addChild(hi::ui::menu::createCheckItem(rack::string::f("%d", n), "",
                [m, n]{ return m->settings.output.forcedChannels == n; },
                [m, n]{ m->settings.output.forcedChannels = n; }));
        }
        sm->addChild(new MenuSeparator);
        sm->addChild(hi::ui::menu::createBoolPtrItem("Channel spreading", &m->settings.output.spreading));
        sm->addChild(new MenuSeparator);
        static const float kFadeMs[] = {0.f, 5.f, 10.f, 20.f, 50.f, 100.f, 200.f, 500.f, 1000.f};
        static const float kDefaultFadeMs = 100.f;
        auto isFade = [m](float ms){ return std::fabs(m->settings.output.fadeSec - (ms * 0.001f)) < 1e-6f; };
        sm->addChild(hi::ui::menu::createSubmenuItem("Channel switch fade time", [m, isFade](rack::ui::Menu* sm2){
            for (float msVal : kFadeMs) {
                sm2->addChild(hi::ui::menu::createCheckItem(
                    rack::string::f("%.0f ms%s", msVal, msVal == kDefaultFadeMs ? " (default)" : ""),
                    "",
                    [isFade, msVal]{ return isFade(msVal); },
                    [m, msVal]{ m->settings.output.fadeSec = msVal * 0.001f; }
                ));
            }
        })->withValue([isFade]{
            for (float ms : kFadeMs) if (isFade(ms)) return rack::string::f("%.0f ms", ms);
            return std::string();
        }));
    })->withValue([m]{
        if (m->settings.output.forcedChannels == 0) return std::string("Auto");
        return (m->settings.output.forcedChannels >= 1 && m->settings.output.forcedChannels <= PolyQuanta::kChannels) ? rack::string::f("%d", m->settings.output.forcedChannels) : std::string();
    }));

    appendPanelMenu(menu, choices, exportLayout);
}

// ═════════════════════════════════════════════════════════════════════════════════════════
// ModuleWidget - The Panel and the Module Menu
// ═════════════════════════════════════════════════════════════════════════════════════════
// The widget loads its theme's plain background, swapping it when the theme shown changes, under Rack's
// panel border, draws the table's sections, dividers, arrows and labels over it (hi::ui::layout::LayoutDrawing), and
// places every screw, knob ring, control, light, readout, name box and strip box from the layout table. Off the panel
// but still registered, so patches keep them: the Rise and Fall shape knobs.
//
// CUSTOM WIDGET CLASSES:
// - KnobMenuTrimpot: a Trimpot whose menu adds each knob's own items (appendKnobMenu)
// - CentsDisplay: each channel's output in cents relative to 0 V = middle C
// - NameBox: each channel's name, typed in, which the module keeps and its jacks are named after
// - hi::ui::layout::MenuBox: the global strip's boxes, the tuning, root and scale opening their menus (globalStripItem)
// - hi::ui::layout::KnobRing: each knob's ring, its setting's arc and its CV's (polyQuantaRing)
//
// CONTEXT MENU INTEGRATION:
// - Each knob's own items (appendKnobMenu), each name box's menu (appendNameBoxMenu), and the module menu
//   (appendModuleMenu)
// ═════════════════════════════════════════════════════════════════════════════════════════

/**
 * @brief Main UI widget class for PolyQuanta module
 * @note Creates and positions all visual components including knobs, LEDs, jacks, and buttons
 */
struct PolyQuantaWidget : ModuleWidget {
    // A Trimpot whose menu adds the knob's own items after Rack's (appendKnobMenu)
    struct KnobMenuTrimpot : Trimpot {
        void appendContextMenu(Menu* menu) override {
            Trimpot::appendContextMenu(menu);                               // Rack's own knob items first
            auto* pq = getParamQuantity();
            auto* m = pq ? dynamic_cast<PolyQuanta*>(pq->module) : nullptr;
            if (m) appendKnobMenu(menu, m, pq->paramId);                    // None in the module browser
        }
    };

    // A channel's output in cents from middle C (0 V), 1 V to 1200 cents, to two decimals with its sign, centred in a
    // black box filling its layout box, or "—" while the channel isn't playing. The text draws on the light layer, so
    // it stays lit as the room dims, while the box is the panel's, dimming with it.
    struct CentsDisplay : TransparentWidget {
        PolyQuanta* mod = nullptr;
        int ch = 0;
        float textPx = 9.f;
        CentsDisplay(const hi::ui::layout::Item& at, PolyQuanta* m) {
            box.size = mm2px(Vec(at.w, at.h));
            box.pos = mm2px(Vec(at.left(), at.top()));
            mod = m;
            ch = at.id;
            textPx = at.textPx;
        }
        void draw(const DrawArgs& args) override { hi::ui::layout::drawTextBox(args.vg, box.size); }
        void drawLayer(const DrawArgs& args, int layer) override {
            if (layer != 1) return;
            // Loaded at each draw, as Rack's window/Window.hpp asks, since a font isn't kept across frames
            std::shared_ptr<Font> font = APP->window->loadFont(asset::system(hi::ui::layout::kLabelFontFile));
            if (!font) return;
            nvgFontFaceId(args.vg, font->handle);
            nvgFontSize(args.vg, textPx);
            nvgTextAlign(args.vg, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
            nvgFillColor(args.vg, hi::ui::layout::lightText());
            std::string txt = "—";
            if (mod && ch < std::max(0, mod->engine.processedChannels())) {
                // Clamped to ±10 V, kReadoutWidest's width
                const float cents = rack::clamp(mod->engine.lastOut(ch) * 1200.f, -12000.f, 12000.f);
                txt = hi::ui::centsText(cents, true);
            }
            nvgText(args.vg, box.size.x * 0.5f, box.size.y * 0.5f, txt.c_str(), nullptr);
        }
    };

    // A channel's name box (Channel names in docs/design.md): its channel's name centred in the light text on a black
    // box, as its readout beside it, which a click lets the user type into, up to hi::dsp::kChannelNameLength
    // characters, and Enter or a click elsewhere leaves.
    // - While it isn't being typed in, it shows the module's name for its channel, so a load, an undo or Initialize
    //   shows at once, or the default name in the module browser, which has no module.
    // - Each change, whether typed, pasted with Ctrl+V or from its menu, drops line breaks and tabs, and one that
    //   would pass the length is taken back, with the cursor and selection as they were, since every one of them goes
    //   through TextField::insertText, which isn't virtual, and then onChange. The channel's name is then what the box
    //   holds, without spaces at either end, or the default when that's nothing (keptChannelName).
    // - A rename is one undo step, from selecting the box to leaving it, which then shows the name kept. A Ctrl+Z or
    //   Ctrl+Shift+Z typed into it leaves it first, so the rename is a step before Rack's undo or redo takes the key,
    //   which the text field leaves to Rack.
    // - A right click opens its own menu (appendNameBoxMenu), since TextField's createContextMenu isn't virtual.
    struct NameBox : ui::TextField {
        PolyQuanta* module = nullptr;           // none in the module browser
        int channel = 0;
        float textPx = 9.f;
        // The name, cursor and selection as they last fitted, kept at each change and each frame
        std::string kept;
        int keptCursor = 0, keptSelection = 0;
        hi::ui::menu::ChangeRecord rename;      // from selecting the box to leaving it
        NameBox(const hi::ui::layout::Item& at, PolyQuanta* m) {
            box.size = mm2px(Vec(at.w, at.h));
            box.pos = mm2px(Vec(at.left(), at.top()));
            textPx = at.textPx;
            module = m;
            channel = at.id;
            text = kept = shownName();
        }
        // The name the box shows while it isn't being typed in.
        std::string shownName() const { return module ? module->names.names[channel] : hi::dsp::defaultChannelName(channel); }
        bool typedIn() const { return APP->event->getSelectedWidget() == this; }
        void keep() {
            kept = text;
            keptCursor = cursor;
            keptSelection = selection;
        }
        void step() override {
            if (!typedIn()) {
                const std::string shown = shownName();
                if (text != shown) {
                    text = shown;
                    cursor = selection = (int)text.size();
                }
            }
            if (hi::dsp::channelNameFits(text)) keep();
            TextField::step();
        }
        // Sets `vg` to draw the name, centred: its font, size and alignment, returning its left edge in px, or a
        // negative value without the font. The font is loaded at each use, as Rack's window/Window.hpp asks.
        float setUpText(NVGcontext* vg) {
            std::shared_ptr<Font> font = APP->window->loadFont(asset::system(hi::ui::layout::kLabelFontFile));
            if (!font) return -1.f;
            nvgFontFaceId(vg, font->handle);
            nvgFontSize(vg, textPx);
            nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
            const float width = nvgTextBounds(vg, 0.f, 0.f, text.c_str(), nullptr, nullptr);
            return (box.size.x - width) * 0.5f;
        }
        // The x of each place between characters, from before the first to after the last, by byte index, for the
        // name drawn from `left`.
        std::vector<std::pair<int, float>> places(NVGcontext* vg, float left) {
            std::vector<NVGglyphPosition> glyphs(text.size() + 1);
            const int n = nvgTextGlyphPositions(vg, left, 0.f, text.c_str(), nullptr, glyphs.data(), (int)glyphs.size());
            std::vector<std::pair<int, float>> out;
            for (int i = 0; i < n; ++i) out.push_back({(int)(glyphs[(size_t)i].str - text.c_str()), glyphs[(size_t)i].x});
            out.push_back({(int)text.size(), n > 0 ? glyphs[(size_t)n - 1].maxx : left});
            return out;
        }
        float placeX(const std::vector<std::pair<int, float>>& at, int index) {
            for (const auto& p : at) if (p.first >= index) return p.second;
            return at.back().second;
        }
        void draw(const DrawArgs& args) override {
            NVGcontext* vg = args.vg;
            hi::ui::layout::drawTextBox(vg, box.size);
            const float left = setUpText(vg);
            if (left < 0.f) return;
            const float middle = box.size.y * 0.5f;
            if (APP->event->getSelectedWidget() == this) {
                const std::vector<std::pair<int, float>> at = places(vg, left);
                const float a = placeX(at, std::min(cursor, selection)), b = placeX(at, std::max(cursor, selection));
                nvgBeginPath(vg);
                if (cursor == selection) nvgRect(vg, a - 0.5f, middle - textPx * 0.5f, 1.f, textPx);
                else nvgRect(vg, a, middle - textPx * 0.5f, b - a, textPx);
                NVGcolor mark = hi::ui::layout::lightText();
                if (cursor != selection) mark.a = 0.35f;
                nvgFillColor(vg, mark);
                nvgFill(vg);
            }
            nvgFillColor(vg, hi::ui::layout::lightText());
            nvgText(vg, left, middle, text.c_str(), nullptr);
        }
        // The place between characters nearest a click, for the name as it's drawn
        int getTextPosition(math::Vec mousePos) override {
            NVGcontext* vg = APP->window->vg;
            nvgSave(vg);
            nvgReset(vg);
            const float left = setUpText(vg);
            int nearest = 0;
            if (left >= 0.f) {
                float best = INFINITY;
                for (const auto& p : places(vg, left))
                    if (std::fabs(p.second - mousePos.x) < best) { best = std::fabs(p.second - mousePos.x); nearest = p.first; }
            }
            nvgRestore(vg);
            return nearest;
        }
        // Drops the line breaks and tabs a paste can bring, keeping the cursor and selection on the same characters.
        void dropLineBreaks() {
            std::string out;
            int newCursor = cursor, newSelection = selection;
            for (size_t i = 0; i < text.size(); ++i) {
                if (text[i] != '\n' && text[i] != '\t') { out += text[i]; continue; }
                if ((int)i < cursor) --newCursor;
                if ((int)i < selection) --newSelection;
            }
            text = out;
            cursor = newCursor;
            selection = newSelection;
        }
        // A change loses its line breaks and tabs, is taken back with the cursor and selection if it passes the name's
        // length, and gives the channel its name
        void onChange(const ChangeEvent& e) override {
            dropLineBreaks();
            if (hi::dsp::channelNameFits(text)) keep();
            else {
                text = kept;
                cursor = keptCursor;
                selection = keptSelection;
            }
            if (module) module->renameChannel(channel, hi::dsp::keptChannelName(text, channel));
            TextField::onChange(e);
        }
        void onSelect(const SelectEvent& e) override { rename.start(hi::ui::menu::MenuModule(module)); }
        // Leaving the box shows the name kept, and ends the rename as one step, if the name changed
        void onDeselect(const DeselectEvent& e) override {
            text = shownName();
            cursor = selection = (int)text.size();
            rename.finish(rack::string::f("Rename channel %d", channel + 1));
        }
        // Enter leaves the box, as a click elsewhere does
        void onAction(const ActionEvent& e) override { APP->event->setSelectedWidget(nullptr); }
        // Undo and redo leave the box first, then go on to Rack, which handles them
        void onSelectKey(const SelectKeyEvent& e) override {
            if (e.action != GLFW_RELEASE && (e.isKeyCommand(GLFW_KEY_Z, RACK_MOD_CTRL) || e.isKeyCommand(GLFW_KEY_Z, RACK_MOD_CTRL | GLFW_MOD_SHIFT))) {
                APP->event->setSelectedWidget(nullptr);
                return;
            }
            TextField::onSelectKey(e);
        }
        // A right click opens the box's own menu
        void onButton(const ButtonEvent& e) override {
            if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_RIGHT) {
                appendNameBoxMenu(rack::createMenu(), module, channel, this);
                e.consume(this);
                return;
            }
            TextField::onButton(e);
        }
    };

    PolyQuantaPanelChoices choices;
    hi::ui::layout::Table table;
    hi::ui::layout::Theme drawnTheme;      // the theme whose background the panel's file shows, Dark or Orange
    // The tuning the strip's boxes show in the module browser, which has no module: a new module's
    std::unique_ptr<hi::dsp::TuningModel> browserTuning;

    PolyQuantaWidget(PolyQuanta* module) {
        using hi::ui::layout::Kind;
        setModule(module);
        drawnTheme = hi::ui::layout::shownTheme(choices.look.theme);
        setPanel(createPanel(asset::plugin(pluginInstance, themeFile(drawnTheme))));
        table = polyQuantaLayout();
        addChild(new hi::ui::layout::LayoutDrawing(&table, box.size, &choices.look));
        for (const hi::ui::layout::Item& it : table) {
            const Vec at = mm2px(Vec(it.x, it.y));
            switch (it.kind) {
                case Kind::Screw: addChild(createWidgetCentered<ScrewBlack>(at)); break;
                case Kind::Ring: addChild(polyQuantaRing(it, module, &choices.look)); break;   // before its knob, under it
                case Kind::Param: addParam(createParamCentered<KnobMenuTrimpot>(at, module, it.id)); break;
                case Kind::Input: addInput(createInputCentered<ThemedPJ301MPort>(at, module, it.id)); break;
                case Kind::Output: addOutput(createOutputCentered<ThemedPJ301MPort>(at, module, it.id)); break;
                case Kind::Light: addChild(createLightCentered<SmallLight<GreenRedLight>>(at, module, it.id)); break;
                case Kind::Readout: addChild(new CentsDisplay(it, module)); break;
                case Kind::NameBox: addChild(new NameBox(it, module)); break;
                case Kind::MenuBox: addChild(polyQuantaStripBox(it, module, browserTuning)); break;
                case Kind::Frame: case Kind::Divider: case Kind::Arrow: case Kind::Label: break;   // LayoutDrawing draws them
            }
        }
    }

    // Swaps the panel's background when the theme shown changes, by the Panel section's pick or, under Auto, by Rack's
    // dark panel setting, keeping Rack's panel border over it
    void step() override {
        if (const char* file = themeFileToLoad(choices.look.theme, drawnTheme))
            if (auto* panel = dynamic_cast<app::SvgPanel*>(getPanel()))
                panel->setBackground(Svg::load(asset::plugin(pluginInstance, file)));
        ModuleWidget::step();
    }

    // The module menu (appendModuleMenu), with the panel layout SVG export in a dev build
    void appendContextMenu(Menu* menu) override {
        std::function<void()> exportLayout;
        if (hi::util::isDevVersion(pluginInstance->version))
            exportLayout = [this]{ PanelExport::exportPanelSnapshot(this, "PolyQuanta", themeFile(choices.look.theme)); };
        appendModuleMenu(menu, dynamic_cast<PolyQuanta*>(module), choices, exportLayout);
    }
};


Model* modelPolyQuanta = createModel<PolyQuanta, PolyQuantaWidget>("PolyQuanta");