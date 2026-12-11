/**
 * @file PolyQuanta.cpp
 * @author Christian Huggins (hugginsindustry@gmail.com)
 * @brief PolyQuanta — 16-channel polyphonic Swiss-army quantizer with slew/offset processor, musical quantizer (pre/post),
 *        dual-mode globals, syncable randomization, strum, range conditioning, and pop-free poly fades, on a 48 HP
 *        panel whose blocks show channels 1-8.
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
 * blendable quantizer that you can place **PRE** or **POST** slew. It separates local per-channel
 * control from global gestures (dual-mode globals), keeps the audio path alloc-free, and manages
 * poly width changes with fade ramps to avoid clicks.
 *
 * ## Musical Role
 * Glide-and-land for pitch lines and stacked chords; precise CV conditioning with safe output limits.
 *
 * ## Constraints
 * - Alloc-free and lock-free in the audio thread.
 * - Deterministic per-channel loop for up to 16 channels.
 * - Pop-free channel-count transitions (fade-managed).
 * - Patch state saved as JSON; a missing key keeps its default (Old patches in docs/design.md).
 *
 * # Signal Flow (per channel)
 * docs/architecture.md's signal path section gives each channel's order, which hi::dsp::QuantaEngine runs.
 *
 * Polyphony: up to 16 channels; forced or auto width; width changes are crossfaded.
 *
 * # Ports
 * **Inputs**
 * - `IN_INPUT` — Main poly signal (typically ±10 V).
 * - `RND_TRIG_INPUT` — Gate/clock for randomization (manual or sync timing).
 *
 * **Outputs**
 * - `OUT_OUTPUT` — Processed poly signal.
 *
 * **Params (groups)**
 * - Per-channel Slew: `SL1_PARAM … SL16_PARAM` — each move's time with the channel's Constant time on, or an
 *   octave's with it off (exp mapping).
 * - Per-channel Offset: `OFF1_PARAM … OFF16_PARAM` — an offset in the tuning's steps, kept in volts, which keeps its
 *   share of the period across a tuning change.
 * - `QZ1_PARAM … QZ16_PARAM` — unused placeholders where per-channel quantize buttons were, which keep the
 *   later params' ids, so knobs saved in patches keep their places; each channel's quantize strength is in its menu.
 * - Global Shapes: `RISE_SHAPE_PARAM`, `FALL_SHAPE_PARAM` — the slew's shape while rising and falling (log/lin/exp).
 * - Randomization: `RND_PARAM` (momentary), `RND_TIME_PARAM` (free/log or sync ratios),
 *   `RND_AMT_PARAM` (0–100%), `RND_AUTO_PARAM` (on/off), `RND_SYNC_PARAM` (free vs sync).
 * - Dual-mode Global Slew: `GLOBAL_SLEW_PARAM` + `GLOBAL_SLEW_MODE_PARAM`
 *   - Mode A = **Slew add** (time)  Mode B = **Attenuverter** (gain).
 * - Dual-mode Global Offset: `GLOBAL_OFFSET_PARAM` + `GLOBAL_OFFSET_MODE_PARAM`
 *   - Mode A = **Global offset** (tuning steps) Mode B = **Range offset** (±5 V; pre-quant/post-range).
 *
 * **Lights**
 * - 16 × bipolar channel indicators (activity/polarity).
 *
 * # DSP Core
 * The per-sample chain runs in core, in `hi::dsp::QuantaEngine` (src/core/QuantaEngine.hpp), which another module
 * can share.
 * - **Slew/glide** with independent rise/fall shaping, and each channel's slew options: Every note, a glide
 *   through every note of the tuning, and Constant time, the same time for every move.
 * - **Quantizer** with **PRE/POST** placement and **strength** blend (0% raw → 100% snapped), each channel's
 *   strength times the global one.
 * - **Rounding**: Directional (slope-aware), Nearest, Ceil, Floor.
 * - **Hysteresis (stickiness)** in cents; a Schmitt latch with midpoint thresholds avoids boundary chatter.
 * - **Strum**: up/down/random start delays.
 * - **Detune**: each channel's own, in cents, after the quantizer.
 * - **Vibrato**: each channel's own, after the quantizer, with a rate, a depth in cents and an onset delay.
 * - **Output safety**: soft-clip or hard clamp. **Range conditioning**: Clip/Scale around 0 V with selectable Vpp.
 *
 * ## Invariants
 * 1) Root-relative scale masks only (no chromatic leakage).  
 * 2) Schmitt latch: it switches once the input passes the midpoint to a neighbouring allowed step by more
 *    than the stickiness, then lands on the allowed step nearest the input at once.
 * 3) Directional Snap uses the **latched** step and slope sign to pick the next degree.
 *
 * # Randomization
 * - **Manual**: PUSH ME (`RND_PARAM`) or a gate at TRIG (`RND_TRIG_INPUT`), both off the panel, so neither fires.
 * - **Auto (free)**: logarithmic time (≈1 ms → 10,000 s).
 * - **Auto (sync)**: ratio grid ÷64..×64 from measured clock with smoothing.
 * - Auto, Sync and the Randomize time knob are off the panel, so only a loaded patch with Auto on randomizes by itself,
 *   at the time it saved, and Sync, which follows TRIG's clock, never fires.
 * - **Per knob**: each slew, offset and shape knob's tick, Amount, Chance and range (src/core/Randomizer.hpp); a step
 *   bounces off its range's ends, up to the **Amount** knob × the knob's Amount. PUSH ME skips the Chance, and Rack's
 *   Randomize gives each ticked knob a fresh pick within its range and leaves every other param alone.
 * - **Per-mode knob memory** preserves your time setting when switching Free/Sync.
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
 * - process() reads the ports and knobs, runs the randomize timing, and copies the Global knobs into their banks;
 *   the engine computes targets, applies strum delays, performs range conditioning, slew, quantization, the
 *   vibrato, and output limiting, and manages the fade ramps for poly width changes; process() writes the
 *   output and lights.
 *
 * **UI/Menu thread**
 * - The module menu's sections, each knob's own menu items and the global strip's boxes' menus (UI & Menus below).
 *
 * # State & Persistence (JSON)
 * - Every setting is in core: `settings`, a `hi::dsp::QuantaSettings` (src/core/QuantaSettings.hpp), holds the
 *   quantizer, strum, output and range, the Global knobs' banks and always-on flags, randomize, and each
 *   channel's settings, its vibrato among them, and `tuning`, a `hi::dsp::TuningModel` (src/core/TuningModel.hpp), the tuning, root and
 *   scale, whose every writer publishes the quantizer's table.
 * - dataToJson() and dataFromJson() save and load both through src/core/SettingsJson.hpp, which names each
 *   key; dataFromJson() then sets the Global knobs, their mode switches and the Randomize controls to match.
 *
 * # UI & Menus (highlights)
 * - **Output**: channel count (Auto or 1–16), poly fade time presets,
 *   soft-clip toggle, Vpp selection and range mode (Clip/Scale).
 * - **Quantization**: PRE vs POST, strength %, rounding & stickiness, and strum; submenu headers show their values.
 *   Built in core (src/core/ui/QuantizerMenus.hpp).
 * - **Global strip**: the TUNING, ROOT and SCALE boxes show the tuning (EDO, non-octave, just intonation and
 *   historical temperaments, and the Scala .scl import), the root and the scale, and a click opens each one's menu
 *   (globalStripItem). Built in core (src/core/ui/QuantizerMenus.hpp), with the import's file dialog here. The PRESET
 *   box and every box's arrows do nothing yet.
 * - **Controls**: the items for every channel at once, the slew and offset resets, the slews' batch menu over All,
 *   Odd and Even channels and the shifts' reset (appendChannelBatchMenu).
 * - **Randomize**: batch menus for the Slews, Offsets and Shapes. Built in core (src/core/ui/RandomizeMenus.hpp).
 * - **Per-knob menus**: each channel's slew on or off and its slew options, Every note and Constant time, its scale
 *   before the offsets, period shift, quantize strength, detune and vibrato, each section with "Apply to ▸", each
 *   slew and offset knob's Randomize section, and "Apply all settings to ▸", which copies the channel to others.
 *   Built in core (src/core/ui/ChannelMenus.hpp and RandomizeMenus.hpp).
 * - **Panel**: the panel's theme, Dark, Orange or Auto, and the rings' sample CV arcs, the widget's own choices, which a
 *   patch doesn't save, and in a dev build the panel layout export (appendPanelMenu).
 * - **Name boxes**: each block's channel name, typed in, kept by the widget only and naming nothing yet (NameBox).
 *
 * # Panel
 * - 48 HP: a plain background, res/PolyQuanta.svg or res/PolyQuanta-orange.svg, under the title, dark sections, the
 *   global strip's arrows, the knobs' rings and labels drawn in code (src/core/ui/PanelLayout.hpp), with every
 *   position from one table in mm (polyQuantaLayout).
 * - New params, inputs and outputs, registered after the ids the module had and doing nothing yet:
 *   - params: each channel 1-8's octave shift, quantize strength and detune, its slew rise curve, fall time and fall
 *     curve, and its vibrato rate, depth, delay, offset, swell, wave, width and drift; the channel's slew knob holds
 *     the slew rise time's place for now;
 *   - inputs: the randomize Amount CV and Chance CV, IN 1-8, MOD 1-8 and MOD ALL; POLY IN is the input patches had,
 *     IN_INPUT;
 *   - outputs: OUT 1-8, CHANGE 1-8 and CHANGES; POLY OUT is the output patches had, OUT_OUTPUT.
 * - Off the panel but registered, so patches keep them: channels 9-16's slew and offset knobs, the Global knobs and
 *   their mode switches, the Rise and Fall shape knobs, the randomize section's PUSH ME, Time and Amount knobs, TRIG,
 *   Amount CV and Chance CV, Auto and Sync, and the quantize-button placeholders.
 *
 * # Failure Modes / Notes
 * - Unticked knobs are not randomized.
 * - A tuning change that moves the period keeps each offset knob's share of it (Offsets in steps in docs/design.md).
 * - In POST with strength < 100%, glide can pull off-scale (set 100% for strict post-slew quant).
 * - Range mode **Scale** compresses toward 0 V; **Clip** limits (or soft-clips if enabled).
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
 * - process(const ProcessArgs&), and syncDualKnob(), which copies a Global knob into its bank
 * - onReset()
 * - dataToJson() / dataFromJson()
 * - The Scala import (`importScalaFromDialog`), each knob's menu items (`appendKnobMenu`), the module menu's items
 *   for every channel (`appendChannelBatchMenu`) and the global strip's items (`globalStripItem`), which the module
 *   harness drives
 * - The panel's layout table (`polyQuantaLayout`) and the Panel section (`appendPanelMenu`), which the module
 *   harness checks
 * - Widget (`struct PolyQuantaWidget`), which places its widgets from the table, and the name boxes' length rule
 *   (`nameFits`), which the module harness checks
 * - Widget::appendContextMenu() (main module menu)
 * - Output range & safety options
 * - Quantization menu section
 */

// -----------------------------------------------------------------------------
// Includes
// -----------------------------------------------------------------------------

#include "PolyQuanta.hpp" // Include the main module header
// Standard C++ library includes for various functionality:
#include <cstdio>        // For C-style I/O functions like snprintf
#include <cctype>        // For character classification functions like isdigit, tolower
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
 - Forward‑declare the module type for dynamic_cast inside quantities.
 - The offset and slew-time quantities are in src/core/ui/Quantities.hpp;
     the global dual‑mode and Randomize time quantities, which read the
     module's modes, are defined inline in the ctor.
-----------------------------------------------------------------------
*/
// Forward declaration for the quantities' dynamic_cast
struct PolyQuanta;
// (Auto-randomize ParamQuantities are defined locally in constructor to allow
// access to full PolyQuanta type without separate forward dependency.)

/*
-----------------------------------------------------------------------
 Section: Module class (PolyQuanta)
 - Comprehensive 16-channel polyphonic slew/glide processor with advanced
   musical quantization, dual-mode controls, and sophisticated randomization
-----------------------------------------------------------------------

This is the main module class that implements PolyQuanta's complete feature set.
It serves as both the VCV Rack module interface and the central state manager
for all DSP processing, user interface, and persistence operations.

┌─ VCV RACK INTERFACE DECLARATIONS ───────────────────────────────────────────┐
│ • Parameter enumeration: 50+ parameters including per-channel controls,     │
│   global shape parameters, dual-mode knobs, and randomization controls      │
│ • Input/Output ports: polyphonic main I/O and randomization trigger input   │
│ • LED indicators: 32 lights (16 channels × 2 colors) for voltage display    │
│ • Static parameter index arrays: channel-to-enum mapping for DSP loops      │
└─────────────────────────────────────────────────────────────────────────────┘

┌─ DSP STATE VARIABLES ───────────────────────────────────────────────────────┐
│ • engine (QuantaEngine, in core): the per-sample chain, with its slews,     │
│   latches and their config-change detector, strum's start delays (Up, Down  │
│   or Random), the vibrato, the width and its fade-out, switch and fade-in,  │
│   and each channel's value before the detune, the vibrato and the output    │
│   limit, which a start delay holds, and its last output                     │
│ • Trigger detection: randomization button and external gate processing      │
│ • Randomize timing: the free timer and the clock measurement                │
└─────────────────────────────────────────────────────────────────────────────┘

┌─ SETTINGS (src/core) ───────────────────────────────────────────────────────┐
│ • settings (QuantaSettings): quantizer, strum, output and range, the Global │
│   knobs' banks and always-on flags, randomize, and each channel's settings, │
│   its vibrato among them                                                    │
│ • tuning (TuningModel): the tuning, root and scale, and the quantizer's     │
│   tables, which its every writer publishes                                  │
└─────────────────────────────────────────────────────────────────────────────┘

┌─ ADVANCED DUAL-MODE GLOBAL CONTROLS ────────────────────────────────────────┐
│ • Sophisticated knob banking: each global control has two independent       │
│   functions with value persistence across mode switches                     │
│ • Cross-mode application: "always on" flags allow simultaneous use of       │
│   both knob functions for maximum flexibility                               │
│ • Global slew: Mode A (slew-add time) ↔ Mode B (attenuverter gain)          │
│ • Global offset: Mode A (global offset) ↔ Mode B (range offset)             │
└─────────────────────────────────────────────────────────────────────────────┘

┌─ COMPREHENSIVE RANDOMIZATION SYSTEM ─────────────────────────────────────────┐
│ • Per-knob settings in core: each knob's tick, Amount, Chance and range      │
│ • Advanced timing: free-running logarithmic scale and clock synchronization  │
│ • Clock sync features: division/multiplication ratios with precise timing    │
│ • Batch menus: a kind's knobs on or off by All, Odd or Even at once          │
│ • Auto-randomization: sophisticated engine with external clock integration   │
└──────────────────────────────────────────────────────────────────────────────┘

┌─ UTILITY METHODS & HELPERS ──────────────────────────────────────────────────┐
│ • importScala(): reads a Scala file for the tuning model to play             │
│ • syncDualKnob(): copies a Global knob into its mode's bank                  │
└──────────────────────────────────────────────────────────────────────────────┘

┌─ CORE METHODS ───────────────────────────────────────────────────────────────┐
│ • Constructor: Comprehensive parameter setup, custom quantities, I/O ports,  │
│   dual-mode banking, randomization system, and runtime state initialization  │
│ • process(): reads the ports and knobs, runs the randomize timing, calls the │
│   engine, and writes the output and lights                                   │
└──────────────────────────────────────────────────────────────────────────────┘

The PolyQuanta class represents a sophisticated balance between powerful features
and maintainable code organization. Its modular state management and extensive
configuration options support both simple and complex musical workflows while
maintaining real-time performance for up to 16 simultaneous channels.
*/

// Main module class - 16-channel polyphonic slew/glide processor with quantization
struct PolyQuanta : Module {
    // Parameter enumeration - defines all knobs, buttons, and controls
    enum ParamId {
        // Per-channel slew (SL) and offset (OFF) parameters for 16 channels
        // SL parameters control the slew time, an octave's, with exponential scaling
        // OFF parameters set each channel's offset in the tuning's steps
        SL1_PARAM, SL2_PARAM, OFF1_PARAM, OFF2_PARAM,     // Channel 1-2
        SL3_PARAM, SL4_PARAM, OFF3_PARAM, OFF4_PARAM,     // Channel 3-4
        SL5_PARAM, SL6_PARAM, OFF5_PARAM, OFF6_PARAM,     // Channel 5-6
        SL7_PARAM, SL8_PARAM, OFF7_PARAM, OFF8_PARAM,     // Channel 7-8
        SL9_PARAM, SL10_PARAM, OFF9_PARAM, OFF10_PARAM,   // Channel 9-10
        SL11_PARAM, SL12_PARAM, OFF11_PARAM, OFF12_PARAM, // Channel 11-12
        SL13_PARAM, SL14_PARAM, OFF13_PARAM, OFF14_PARAM, // Channel 13-14
        SL15_PARAM, SL16_PARAM, OFF15_PARAM, OFF16_PARAM, // Channel 15-16
        // Unused placeholders where per-channel quantize buttons were: they keep the ids of the params after
        // them, so knobs saved in patches keep their places. Each channel's quantize strength is in its menu
        // (ChannelSettings::quantizeStrength).
        QZ1_PARAM, QZ2_PARAM, QZ3_PARAM, QZ4_PARAM,       // Channels 1-4
        QZ5_PARAM, QZ6_PARAM, QZ7_PARAM, QZ8_PARAM,       // Channels 5-8
        QZ9_PARAM, QZ10_PARAM, QZ11_PARAM, QZ12_PARAM,    // Channels 9-12
        QZ13_PARAM, QZ14_PARAM, QZ15_PARAM, QZ16_PARAM,   // Channels 13-16
        // Global shape parameters: the slew's shape while rising and while falling
        RISE_SHAPE_PARAM,         // Rising: -1 fast then slow, 0 an even rate, +1 slow then fast
        FALL_SHAPE_PARAM,         // Falling: -1 fast then slow, 0 an even rate, +1 slow then fast
        
        // Manual randomization trigger button
        RND_PARAM,                // Momentary button to trigger immediate randomization
        
        // Auto-randomization control parameters
        RND_TIME_PARAM,           // Time interval (free mode) or division/multiplication (sync mode)
        RND_AMT_PARAM,            // Maximum randomization amount as percentage of parameter range
        RND_AUTO_PARAM,           // Enable/disable auto-randomization
        RND_SYNC_PARAM,           // Mode: 0=free timing, 1=sync to external clock
        
        // Dual-mode global controls with mode switches
        GLOBAL_SLEW_PARAM,        // Dual function: slew-add time OR attenuverter gain
        GLOBAL_SLEW_MODE_PARAM,   // Mode switch: 0=Slew add (time), 1=Attenuverter (gain)
        GLOBAL_OFFSET_PARAM,      // Dual function: global offset OR range offset
        GLOBAL_OFFSET_MODE_PARAM, // Mode switch: 0=Global offset, 1=Range offset

        // The panel's new knobs, registered with their names, ranges, defaults and units, and doing nothing yet: each
        // channel block's knobs for channels 1-8
        ENUMS(CH_OCTAVE_PARAM, 8),          // Each channel's shift in whole periods of the tuning, octaves in most
        ENUMS(CH_STRENGTH_PARAM, 8),        // Each channel's quantize strength
        ENUMS(CH_DETUNE_PARAM, 8),          // Each channel's detune, in cents
        ENUMS(VIB_RATE_PARAM, 8),           // Each channel's vibrato rate, in Hz, off at 0
        ENUMS(VIB_DEPTH_PARAM, 8),          // Each channel's vibrato depth, in cents
        ENUMS(VIB_DELAY_PARAM, 8),          // Each channel's vibrato delay, in seconds
        // Each channel block's slew row: its rise's curve, its fall time and its fall's curve; the channel's slew knob,
        // SL_PARAM, holds the rise time's place for now, setting the rise and the fall
        ENUMS(CH_RISE_SHAPE_PARAM, 8),
        ENUMS(CH_FALL_TIME_PARAM, 8),
        ENUMS(CH_FALL_SHAPE_PARAM, 8),
        // Each channel's vibrato shape (Vibrato in docs/design.md)
        ENUMS(VIB_OFFSET_PARAM, 8),         // -1 only below the note, 0 around it, +1 only above it
        ENUMS(VIB_SWELL_PARAM, 8),          // the time from nothing to its full depth, once its delay has passed
        ENUMS(VIB_WAVE_PARAM, 8),           // sine, triangle or square
        ENUMS(VIB_WIDTH_PARAM, 8),          // the wave's climb's share of its cycle, a square's pulse width
        ENUMS(VIB_DRIFT_PARAM, 8),          // the most each cycle's length varies at random, either way
        PARAMS_LEN
    };
    // Input enumeration - defines all input jacks
    enum InputId {
        IN_INPUT,        // POLY IN, every channel from a poly cable, or a mono cable on every channel
        RND_TRIG_INPUT,  // External trigger/clock for randomization
        AMOUNT_CV_INPUT, // The new panel's jacks, doing nothing yet: the randomize Amount and Chance CV, IN 1-8, each
        CHANCE_CV_INPUT, // channel's own, MOD 1-8, each channel's knobs, and MOD ALL, every channel's
        ENUMS(CH_INPUT, 8),
        ENUMS(MOD_INPUT, 8),
        MOD_ALL_INPUT,
        INPUTS_LEN       // Total count of inputs
    };
    
    // Output enumeration - defines all output jacks
    enum OutputId {
        OUT_OUTPUT,             // POLY OUT, every channel on one cable
        ENUMS(CH_OUTPUT, 8),    // OUT 1-8, each channel on its own jack, doing nothing yet
        ENUMS(CHANGE_OUTPUT, 8),// CHANGE 1-8, a trigger at each of the channel's note changes, doing nothing yet
        CHANGES_OUTPUT,         // CHANGES, CHANGE 1-8 on one cable, doing nothing yet
        OUTPUTS_LEN             // Total count of outputs
    };

    // Light enumeration - defines all LED indicators
    // Each channel has 2 LEDs: green for positive voltage, red for negative voltage
    enum LightId { 
        ENUMS(CH_LIGHT, 32),  // 32 lights total (16 channels × 2 colors each)
        LIGHTS_LEN            // Total count of lights
    };

    // The channels the panel's blocks show
    static constexpr int kPanelChannels = 8;

    // A channel block's 16 knobs in its reading order, which builds the block's rows and which a MOD input's poly
    // channels follow, channel k to knob k: the top row, STEP first so a mono cable moves the steps, the slew row, then
    // the vibrato's two rows. Each knob's param, its label on the panel, and its name in the MOD inputs' descriptions.
    // The rise time's place holds the channel's slew knob for now, which sets the rise and the fall alike, until each
    // channel has its own rise and fall.
    static constexpr int kBlockKnobs = 16;
    struct BlockKnob { int id; const char* label; const char* name; };
    static BlockKnob blockKnob(int c, int k) {
        const BlockKnob knobs[kBlockKnobs] = {
            {OFF_PARAM[c], "STEP", "step"}, {CH_OCTAVE_PARAM + c, "OCTAVE", "octave"},
            {CH_STRENGTH_PARAM + c, "STRENGTH", "strength"}, {CH_DETUNE_PARAM + c, "DETUNE", "detune"},
            {SL_PARAM[c], "TIME", "slew rise time"}, {CH_RISE_SHAPE_PARAM + c, "CURVE", "slew rise curve"},
            {CH_FALL_TIME_PARAM + c, "TIME", "slew fall time"}, {CH_FALL_SHAPE_PARAM + c, "CURVE", "slew fall curve"},
            {VIB_RATE_PARAM + c, "RATE", "rate"}, {VIB_DEPTH_PARAM + c, "DEPTH", "depth"},
            {VIB_OFFSET_PARAM + c, "OFFSET", "offset"}, {VIB_DELAY_PARAM + c, "DELAY", "delay"},
            {VIB_SWELL_PARAM + c, "SWELL", "swell"}, {VIB_WAVE_PARAM + c, "WAVE", "wave"},
            {VIB_WIDTH_PARAM + c, "WIDTH", "width"}, {VIB_DRIFT_PARAM + c, "DRIFT", "drift"}};
        return knobs[k];
    }

    // ═══════════════════════════════════════════════════════════════════════════
    // DSP STATE VARIABLES - Runtime processing state for audio computation
    // ═══════════════════════════════════════════════════════════════════════════

    // The per-sample chain: slews, latches, strum, the vibrato, the width and its fade, and each channel's chain value
    // and last output, in core (src/core/QuantaEngine.hpp)
    hi::dsp::QuantaEngine engine{rack::random::uniform};
    // The engine's per-call structs, kept here so their defaults are set once, not on every sample, which costs a few
    // percent of process() (measured)
    hi::dsp::QuantaEngine::Inputs engineIn;
    hi::dsp::QuantaEngine::Outputs engineOut;

    // Trigger detection for randomization controls
    dsp::BooleanTrigger rndBtnTrig;  // Detects PUSH ME's presses (RND_PARAM), off the panel
    dsp::SchmittTrigger rndGateTrig; // Detects external randomization trigger/clock signals

    // The channel lights update every kLightDivision samples
    static constexpr int kLightDivision = 16;
    dsp::ClockDivider lightDivider;

    // ═══════════════════════════════════════════════════════════════════════════
    // SETTINGS - Every setting a patch saves, in core (src/core/QuantaSettings.hpp and TuningModel.hpp)
    // ═══════════════════════════════════════════════════════════════════════════

    // The quantizer, strum, output and range, the Global knobs, randomize, and each channel's settings. The menus
    // write them on the UI thread while process() reads them.
    hi::dsp::QuantaSettings settings;
    // The tuning, root and scale: every writer publishes the quantizer's table, which process() acquires once per
    // call, and the menus read the newest.
    hi::dsp::TuningModel tuning;
    // Each slew, offset and shape knob's Randomize section, which the menus write on the UI thread while process()
    // reads them (src/core/Randomizer.hpp).
    hi::dsp::KnobRandomizeSettings knobRandomize;
    // The generator every randomize draws from, seeded from Rack's random numbers: process() draws from it, and so does
    // onRandomize, never at once, since Rack runs onRandomize under the engine's exclusive lock.
    hi::dsp::Randomizer randomizer;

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
    // RANDOMIZATION TIMING STATE - Auto-randomize's timer and clock measurement
    // ═══════════════════════════════════════════════════════════════════════════

    // Clock measurement and timing state for sync mode
    dsp::SchmittTrigger rndClockTrig;        // Trigger detector for external clock input
    double rndTimerSec = 0.0;                // Free-running timer accumulator (seconds, double precision for long runs)
    double rndClockPeriodSec = -1.0;         // Measured clock period with smoothing (seconds, double precision for stability)
    double rndClockLastEdge = -1.0;          // Timestamp of last rising edge (absolute seconds, stored with extra precision)
    bool  rndClockReady = false;             // Flag: at least two edges measured for period calc
    double rndAbsTimeSec = 0.0;              // Running absolute time counter for edge timing (double precision to prevent drift)
    bool  prevRndSyncMode = false;           // Previous sync mode state for change detection
    double rndNextFireTime = -1.0;           // Scheduled randomization time (sync mode, absolute, kept in double precision)
    
    // Clock division/multiplication state for sync mode rhythmic patterns
    int   rndDivCounter = 0;                 // Edge counter for division ratios (÷2, ÷4, etc.)
    int   rndCurrentDivide = 1;              // Active division factor (1=no division)
    int   rndCurrentMultiply = 1;            // Active multiplication factor (1=no multiplication)
    int   rndMulIndex = 0;                   // Current subdivision index within multiply window
    double rndMulBaseTime = -1.0;            // Anchor timestamp for current multiplication cycle (double precision anchor)
    double rndMulNextTime = -1.0;            // Next subdivision event time (absolute seconds, high precision for scheduling)
    int   rndPrevRatioIdx = -1;              // Previous ratio index for phase reset detection

    // ═══════════════════════════════════════════════════════════════════════════
    // PARAMETER INDEX MAPPING - Static arrays for channel-to-enum translation
    // ═══════════════════════════════════════════════════════════════════════════
    
    // Map channel index (0-15) to interleaved parameter enum IDs
	static const int SL_PARAM[16];           // Slew time parameter indices
	static const int OFF_PARAM[16];          // Offset parameter indices, in tuning steps

    // ═══════════════════════════════════════════════════════════════════════════
    // MODULE CONSTRUCTOR - Parameter configuration and initialization
    // ═══════════════════════════════════════════════════════════════════════════
    //
    // This constructor performs comprehensive module initialization, setting up all VCV Rack 
    // parameters, custom parameter quantities, I/O ports, and internal state management.
    // It establishes the foundation for the module's sophisticated dual-mode controls,
    // polyphonic processing capabilities, and advanced quantization features.
    //
    // ┌─ PER-CHANNEL PARAMETER SETUP ───────────────────────────────────────────────────────────────────┐
    // │ • 16 offset parameters: ±10V range with StepOffsetQuantity, read and played in tuning steps     │
    // │ • 16 slew parameters: 0 at the minimum, then exponential 0.1ms-10s, with SlewTimeQuantity       │
    // │ • Per-channel quantize strengths set in each offset knob's menu (not front-panel)               │
    // └─────────────────────────────────────────────────────────────────────────────────────────────────┘
    //
    // ┌─ GLOBAL CURVE SHAPING CONTROLS ─────────────────────────────────────────────────────────────────┐
    // │ • Rise shape: the slew while rising, fast then slow (-1) ↔ even (0) ↔ slow then fast (+1)       │
    // │ • Fall shape: the same while falling                                                            │
    // │ • Each shows its plain value; both are off the panel, so only a loaded patch sets them          │
    // └─────────────────────────────────────────────────────────────────────────────────────────────────┘
    //
    // ┌─ ADVANCED DUAL-MODE GLOBAL CONTROLS ────────────────────────────────────────────────────────────┐
    // │ Global Slew Control (Mode A ↔ Mode B):                                                          │
    // │ • Mode A: Slew-add seconds (exponential 0ms-10s) - adds to per-channel slew times               │
    // │ • Mode B: Attenuverter gain (-10x to +10x) - multiplies input signals before processing         │
    // │ • Bank switching with value persistence across mode changes                                     │
    // │                                                                                                 │
    // │ Global Offset Control (Mode A ↔ Mode B):                                                        │
    // │ • Mode A: Global offset in tuning steps - its steps add to each channel's offset                │
    // │ • Mode B: Range offset ±5V - applied after range processing, before quantizer                   │
    // └─────────────────────────────────────────────────────────────────────────────────────────────────┘
    //
    // ┌─ INPUT/OUTPUT PORT CONFIGURATION ───────────────────────────────────────────────────────────────┐
    // │ • Polyphonic input: main signal processing input (1-16 channels)                                │
    // │ • Randomization trigger: external gate/trigger input for randomization events                   │
    // │ • Polyphonic output: processed signal with slew, quantization, and offset applied               │
    // │ • VCV Rack bypass routing: direct input-to-output connection when module is bypassed            │
    // └─────────────────────────────────────────────────────────────────────────────────────────────────┘
    //
    // ┌─ SOPHISTICATED RANDOMIZATION SYSTEM ────────────────────────────────────────────────────────────┐
    // │ Manual Controls:                                                                                │
    // │ • Randomize button: momentary trigger for immediate randomization                               │
    // │ • Randomization amount: 0-100% strength control                                                 │
    // │                                                                                                 │
    // │ Auto-Randomization Engine:                                                                      │
    // │ • Auto enable/disable toggle for automatic randomization                                        │
    // │ • Sync mode toggle: free-running timer vs. external clock synchronization                       │
    // │ • Advanced timing control with custom RandomTimeQuantity:                                       │
    // │   - Free mode: logarithmic time scale (1ms to 10000s), shown in ms below 1 s and s above        │
    // │   - Sync mode: clock division (÷64..÷2), unity (1×), multiplication (×2..×64)                   │
    // │   - Typed ratios: ÷8, /8 or -8 divide, ×8, x8 or 8 multiply                                     │
    // │   - 127-position ratio mapping in hi::dsp::rndtime, shared with process()                       │
    // └─────────────────────────────────────────────────────────────────────────────────────────────────┘
    //
    // ┌─ CUSTOM PARAMETER QUANTITY ARCHITECTURE ────────────────────────────────────────────────────────┐
    // │ • Each knob gives Rack its label, number and unit, and Rack formats the number and reads        │
    // │   typed text, so the knobs read as Rack's own do (Knobs read like Rack's in docs/design.md)     │
    // │ • StepOffsetQuantity: the tuning's whole steps an offset plays                                  │
    // │ • SlewTimeQuantity: an octave's slew time (0, then exponential 0.1ms-10s), in ms/oct or s/oct,  │
    // │   or with its channel's Constant time on the time every move takes, in ms or s                  │
    // │ • GlobalSlewDualQuantity and GlobalOffsetDualQuantity: labelled with their mode's name, in core │
    // │ • RandomTimeQuantity: a free time, or a clock ratio shown as ÷8, 1× or ×8                       │
    // │ • The mode, Auto and Sync switches are Rack's switches, whose menus list both choices           │
    // └─────────────────────────────────────────────────────────────────────────────────────────────────┘
    //
    
    // Constructor - Initialize module with all parameters, inputs, outputs, and lights
    PolyQuanta() {
        // Configure VCV Rack module with total counts of each component type
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
        lightDivider.setDivision(kLightDivision);
        randomizer.seed(rack::random::u64(), rack::random::u64());
        // A tuning change that moves the period keeps each offset's share of it (Offsets in steps in docs/design.md)
        tuning.onPeriodChange = [this](float fromPeriodOct, float toPeriodOct) { keepOffsetShares(fromPeriodOct, toPeriodOct); };

        // Configure per-channel parameter controls (16 channels total)
        for (int i = 0; i < 16; ++i) {
            // Offset parameter: kept in volts, played and read as the tuning's whole steps (Offsets in steps)
            // Range: -10V to +10V, default: 0V (no offset)
            auto* pq = configParam<hi::ui::StepOffsetQuantity>(OFF_PARAM[i], -10.f, 10.f, 0.f, string::f("Ch %d step", i+1), "");
            pq->tuning = &tuning;                          // The playing table's steps, which the knob counts
            
            // Slew parameter: exponential time scaling for smooth voltage transitions
            // Range: 0.0 to 1.0 (0 is no glide, then every move's time with Constant time on, as it is by default, or an
            // octave's with it off, exponential from 0.1 ms to 10 s), default: 0.0 (instant)
            auto* sq = configParam<hi::ui::SlewTimeQuantity>(SL_PARAM[i], 0.f, 1.f, 0.0f, string::f("Ch %d slew (rise & fall)", i+1), "");
            sq->constantTime = &settings.channels[i].constantTime;   // its time reads plainly with Constant time on
            
            // Each channel's quantize strength is in its offset knob's menu (ChannelSettings::quantizeStrength), not
            // on the panel
        }
        // The slew's shapes (glide::shapePower): -1 fast then slow, 0 an even rate, the default, +1 slow then fast
        configParam(RISE_SHAPE_PARAM, -1.f, 1.f, 0.f, "Rise shape");
        configParam(FALL_SHAPE_PARAM, -1.f, 1.f, 0.f, "Fall shape");

        // ═══════════════════════════════════════════════════════════════════════════
        // DUAL-MODE GLOBAL CONTROL CONFIGURATION - Advanced parameter quantities
        // ═══════════════════════════════════════════════════════════════════════════
        
        // ═══════════════════════════════════════════════════════════════════════════
        // DUAL-MODE PARAMETER QUANTITIES - Custom UI behavior for mode-switching controls
        // ═══════════════════════════════════════════════════════════════════════════
        
        // The Global slew knob, labelled with its mode's name, Slew add or Attenuverter, from its bank's mode
        {
            auto* sq = configParam<hi::ui::GlobalSlewDualQuantity>(GLOBAL_SLEW_PARAM, 0.f, 1.f, 0.0f, "Global Slew (dual)", "");
            sq->attenuverterMode = &settings.globals.slew.mode;
        }
        
        // The Global slew knob's mode switch, whose menu lists both modes, as Rack's own switches do
        configSwitch(GLOBAL_SLEW_MODE_PARAM, 0.f, 1.f, 0.f, "Global Slew knob mode", {"Slew add", "Attenuverter"});
        
        // The Global offset knob, labelled with its mode's name, Global offset or Range offset, from its bank's mode
        {
            auto* gq = configParam<hi::ui::GlobalOffsetDualQuantity>(GLOBAL_OFFSET_PARAM, -10.f, 10.f, 0.0f, "Global Offset (dual)", "");
            gq->rangeOffsetMode = &settings.globals.offset.mode;
            gq->tuning = &tuning;                     // The playing table's steps, which the knob counts
        }
        
        // The Global offset knob's mode switch, whose menu lists both modes, as Rack's own switches do
        configSwitch(GLOBAL_OFFSET_MODE_PARAM, 0.f, 1.f, 0.f, "Global Offset knob mode", {"Global offset", "Range offset"});

        // ═══════════════════════════════════════════════════════════════════════════
        // INPUT/OUTPUT PORT CONFIGURATION - Audio signal routing
        // ═══════════════════════════════════════════════════════════════════════════
        
        // Configure polyphonic input and output ports with descriptive hover text
        // Each jack named as its panel label reads, since Rack adds " input" or " output" (PortInfo::getFullName), and
        // explained in its description
        configInput(IN_INPUT, "POLY IN")->description = "Every channel from a poly cable, or a mono cable on every channel";
        configInput(RND_TRIG_INPUT, "TRIG")->description = "Randomizes the ticked knobs on each trigger, each by its own Chance";
        configOutput(OUT_OUTPUT, "POLY OUT")->description = "Every channel playing, on one cable";

        // ═══════════════════════════════════════════════════════════════════════════
        // BYPASS AND RANDOMIZATION CONFIGURATION - Additional module controls
        // ═══════════════════════════════════════════════════════════════════════════
        
        // Configure VCV Rack bypass routing (input passes directly to output when bypassed)
        configBypass(IN_INPUT, OUT_OUTPUT);
        
        // Configure momentary randomization button (edge-detected in process() method)
        configParam(RND_PARAM, 0.f, 1.f, 0.f, "Randomize");

        // ═══════════════════════════════════════════════════════════════════════════
        // AUTO-RANDOMIZATION PARAMETER QUANTITIES - Complex timing and ratio controls
        // ═══════════════════════════════════════════════════════════════════════════
        
        // The Randomize time knob: in free mode the time between randomizes, shown and typed as the slew times are, and
        // in sync mode a ratio to the clock, shown as "÷8", "1×" or "×8" in its field too, since a ratio isn't a number
        // with a unit (Knobs read like Rack's).
        struct RandomTimeQuantity : rack::engine::ParamQuantity {
            bool sync() {
                auto* m = dynamic_cast<PolyQuanta*>(module);
                return m && m->settings.randomizeTiming.sync;
            }
            float sec() { return hi::dsp::rndtime::rawToSec(getValue()); }
            float getDisplayValue() override { return hi::ui::shownTime(sec()); }
            void setDisplayValue(float shown) override { setValue(hi::dsp::rndtime::secToRaw(hi::ui::typedTime(shown, sec()))); }
            std::string getUnit() override { return sync() ? "" : hi::ui::timeUnit(sec()); }
            std::string getDisplayValueString() override {
                if (!sync()) return ParamQuantity::getDisplayValueString();
                const hi::dsp::rndtime::Ratio r = hi::dsp::rndtime::ratioAt(hi::dsp::rndtime::indexOf(getValue()));
                if (r.divide > 1) return rack::string::f("÷%d", r.divide);
                if (r.multiply > 1) return rack::string::f("×%d", r.multiply);
                return "1×";
            }
            // In sync mode a ratio: "÷8", "/8", "d8" or "-8" divide, "×8", "x8", "*8" or "8" multiply, and a factor of 1
            // is 1×; other text changes nothing (Knob fields keep their value)
            void setDisplayValueString(std::string s) override {
                if (!sync()) { ParamQuantity::setDisplayValueString(s); return; }
                std::string t = rack::string::trim(s);
                auto replaceAll = [&t](const std::string& from, const char* to) {
                    for (size_t at; (at = t.find(from)) != std::string::npos;) t.replace(at, from.size(), to);
                };
                replaceAll("÷", "/");
                replaceAll("×", "x");
                t = rack::string::lowercase(t);
                size_t pos = 0;
                bool divide = false;
                if (pos < t.size() && (t[pos] == '-' || t[pos] == '+')) divide = t[pos++] == '-';
                if (pos < t.size() && (t[pos] == '/' || t[pos] == 'd')) { divide = true; ++pos; }
                else if (pos < t.size() && (t[pos] == 'x' || t[pos] == '*')) ++pos;
                int factor = 0;                                     // capped, since a factor above 64 reads as 64
                for (; pos < t.size() && std::isdigit((unsigned char)t[pos]); ++pos)
                    factor = std::min(factor * 10 + (t[pos] - '0'), 1000);
                if (factor == 0) return;                            // no number, or 0
                setValue(hi::dsp::rndtime::rawOf(divide ? hi::dsp::rndtime::Ratio{factor, 1} : hi::dsp::rndtime::Ratio{1, factor}));
            }
        };
        
        // ═══════════════════════════════════════════════════════════════════════════════════════════════════
        // Auto-Randomization Parameter Configuration
        // ═══════════════════════════════════════════════════════════════════════════════════════════════════
        configParam<RandomTimeQuantity>(RND_TIME_PARAM, 0.f, 1.f, 0.5f, "Time");     // Randomization timing (sync ratios or free time)
        configParam(RND_AMT_PARAM, 0.f, 1.f, 1.f, "Amount", "%", 0.f, 100.f);        // Randomization strength (0-100%)
        configSwitch(RND_AUTO_PARAM, 0.f, 1.f, 0.f, "Auto", {"Off", "On"});          // Enable/disable auto-randomization
        configSwitch(RND_SYNC_PARAM, 0.f, 1.f, 0.f, "Sync", {"Trig", "Sync"});       // Sync mode toggle (clock sync vs trigger)

        // ═══════════════════════════════════════════════════════════════════════════════════════════════════
        // The new panel's knobs and jacks, which do nothing yet: each reads as it will, so its tooltip is right
        // ═══════════════════════════════════════════════════════════════════════════════════════════════════
        for (int c = 0; c < kPanelChannels; ++c) {
            // The OCTAVE knob, its label and unit following the tuning's period as the channel's shift items do
            auto* shift = configParam<hi::ui::PeriodShiftQuantity>(CH_OCTAVE_PARAM + c, -5.f, 5.f, 0.f, string::f("Ch %d octave shift", c + 1));
            shift->tuning = &tuning;
            shift->channel = c;
            shift->snapEnabled = true;
            configParam(CH_STRENGTH_PARAM + c, 0.f, 1.f, 1.f, string::f("Ch %d quantize strength", c + 1), "%", 0.f, 100.f);
            configParam(CH_DETUNE_PARAM + c, -100.f, 100.f, 0.f, string::f("Ch %d detune", c + 1), "¢");
            configParam<hi::ui::OffAtZeroQuantity>(VIB_RATE_PARAM + c, 0.f, 20.f, 0.f, string::f("Ch %d vibrato rate", c + 1), " Hz");
            configParam(VIB_DEPTH_PARAM + c, 0.f, 100.f, 20.f, string::f("Ch %d vibrato depth", c + 1), "¢");
            configParam<hi::ui::TimeQuantity>(VIB_DELAY_PARAM + c, 0.f, 2.f, 0.f, string::f("Ch %d vibrato delay", c + 1));
            // The slew row's knobs, as the channel's slew knob and the Rise and Fall shape knobs read
            configParam(CH_RISE_SHAPE_PARAM + c, -1.f, 1.f, 0.f, string::f("Ch %d slew rise curve", c + 1));
            configParam<hi::ui::SlewTimeQuantity>(CH_FALL_TIME_PARAM + c, 0.f, 1.f, 0.f, string::f("Ch %d slew fall time", c + 1))->constantTime = &settings.channels[c].constantTime;
            configParam(CH_FALL_SHAPE_PARAM + c, -1.f, 1.f, 0.f, string::f("Ch %d slew fall curve", c + 1));
            // The vibrato's shape
            configParam(VIB_OFFSET_PARAM + c, -1.f, 1.f, 0.f, string::f("Ch %d vibrato offset", c + 1));
            configParam<hi::ui::TimeQuantity>(VIB_SWELL_PARAM + c, 0.f, 2.f, 0.f, string::f("Ch %d vibrato swell", c + 1));
            configSwitch(VIB_WAVE_PARAM + c, 0.f, 2.f, 0.f, string::f("Ch %d vibrato wave", c + 1), {"Sine", "Triangle", "Square"});
            configParam(VIB_WIDTH_PARAM + c, 0.f, 1.f, 0.5f, string::f("Ch %d vibrato width", c + 1), "%", 0.f, 100.f);
            configParam(VIB_DRIFT_PARAM + c, 0.f, 0.5f, 0.f, string::f("Ch %d vibrato drift", c + 1), "%", 0.f, 100.f);
        }
        const char* const nothingYet = "Does nothing yet";
        configInput(AMOUNT_CV_INPUT, "Amount CV")->description = nothingYet;
        configInput(CHANCE_CV_INPUT, "Chance CV")->description = nothingYet;
        // Each MOD input adds to its channel's knobs, MOD ALL to every channel's, one poly channel to each knob in its
        // block's reading order, which the port's description lists (blockKnob)
        std::string order;
        for (int k = 0; k < kBlockKnobs; ++k) order += string::f("%s%d %s", k ? ", " : "", k + 1, blockKnob(0, k).name);
        for (int c = 0; c < kPanelChannels; ++c) {
            configInput(CH_INPUT + c, string::f("IN %d", c + 1))->description = nothingYet;
            configOutput(CH_OUTPUT + c, string::f("OUT %d", c + 1))->description = nothingYet;
            configInput(MOD_INPUT + c, string::f("MOD %d", c + 1))->description =
                string::f("Adds to channel %d's knobs, 10 V a knob's full travel, one poly channel each: %s. %s", c + 1, order.c_str(), nothingYet);
            configOutput(CHANGE_OUTPUT + c, string::f("CHANGE %d", c + 1))->description =
                string::f("A trigger each time channel %d's note changes. %s", c + 1, nothingYet);
        }
        configInput(MOD_ALL_INPUT, "MOD ALL")->description =
            string::f("Adds to every channel's knobs, with each channel's own MOD, one poly channel each: %s. %s", order.c_str(), nothingYet);
        configOutput(CHANGES_OUTPUT, "CHANGES")->description = string::f("CHANGE 1-8 on one cable. %s", nothingYet);
    }

    // ═══════════════════════════════════════════════════════════════════════════════════════════════════
    // JSON Persistence: dataToJson() and dataFromJson() - Save and Restore the Settings
    // ═══════════════════════════════════════════════════════════════════════════════════════════════════
    // Every setting a patch holds, through the core's SettingsJson, which names each key.
    json_t* dataToJson() override {
        json_t* rootJ = json_object();
        hi::dsp::settingsToJson(rootJ, settings);
        hi::dsp::knobRandomizeToJson(rootJ, knobRandomize);
        hi::dsp::tuningToJson(rootJ, tuning.settings());
        return rootJ;
    }

    // Loads every setting from the patch, a key it lacks keeping its default (Old patches in docs/design.md), then
    // sets the Global slew and offset knobs to their modes' banks, their mode switches, and the Randomize time knob
    // and switches to the loaded settings, since process() reads those settings back from them. A load changes no
    // knob for its tuning's period: the patch holds its knobs as they were saved.
    void dataFromJson(json_t* rootJ) override {
        hi::dsp::QuantaSettings loaded;
        hi::dsp::settingsFromJson(rootJ, loaded);
        settings = loaded;
        hi::dsp::KnobRandomizeSettings loadedKnobs;
        hi::dsp::knobRandomizeFromJson(rootJ, loadedKnobs);
        knobRandomize = loadedKnobs;
        hi::dsp::TuningSettings loadedTuning;
        hi::dsp::tuningFromJson(rootJ, loadedTuning);
        tuning.load(loadedTuning);                  // publishes its table, which resets the latches

        const hi::dsp::GlobalKnobSettings& g = settings.globals;
        params[GLOBAL_SLEW_PARAM].setValue(g.slew.mode ? g.slew.b : g.slew.a);
        params[GLOBAL_SLEW_MODE_PARAM].setValue(g.slew.mode ? 1.f : 0.f);
        params[GLOBAL_OFFSET_PARAM].setValue(g.offset.mode ? g.offset.b : g.offset.a);
        params[GLOBAL_OFFSET_MODE_PARAM].setValue(g.offset.mode ? 1.f : 0.f);
        const hi::dsp::RandomizeTiming& r = settings.randomizeTiming;
        params[RND_TIME_PARAM].setValue(r.sync ? r.timeSync : r.timeFree);
        params[RND_AUTO_PARAM].setValue(r.autoOn ? 1.f : 0.f);
        params[RND_SYNC_PARAM].setValue(r.sync ? 1.f : 0.f);
    }

    // ═══════════════════════════════════════════════════════════════════════════════════════════════════
    // Module Lifecycle: onReset() - Initialize
    // ═══════════════════════════════════════════════════════════════════════════════════════════════════
    // Rack's Initialize: clears last outputs, LEDs, the latches, strum delay state and the randomize timing,
    // restarts the vibrato, and resets each channel's scale. Every other setting a patch holds stays.
    void onReset() override {
        const hi::dsp::ChannelSettings defaults;
        engine.initialize();                                            // Outputs, strum, the latches and the vibrato
        // ───────────────────────────────────────────────────────────────────────────────────────────────
        // Per-Channel State Reset
        // ───────────────────────────────────────────────────────────────────────────────────────────────
        for (int i = 0; i < 16; ++i) {
            lights[CH_LIGHT + 2*i + 0].setBrightness(0.f);             // Turn off positive LED
            lights[CH_LIGHT + 2*i + 1].setBrightness(0.f);             // Turn off negative LED
            settings.channels[i].preScale = defaults.preScale;          // Reset the channel's scale to unity
        }
        
        // ───────────────────────────────────────────────────────────────────────────────────────────────
        // Auto-Randomization Timing State Reset
        // ───────────────────────────────────────────────────────────────────────────────────────────────
        rndTimerSec = 0.0;                                              // Reset free-running timer with double precision accumulator
        rndClockPeriodSec = -1.0;                                       // Reset detected clock period stored as double
        rndClockLastEdge = -1.0;                                        // Reset last clock edge time (double precision timestamp)
        rndClockReady = false;                                          // Reset clock detection state
        rndAbsTimeSec = 0.0;                                            // Reset absolute time counter maintained in double
        rndNextFireTime = -1.0;                                         // Reset next randomization time (double timestamp)
        
        // Reset clock division/multiplication state
        rndDivCounter = 0;                                              // Reset division counter
        rndCurrentDivide = 1;                                           // Reset current division factor
        rndCurrentMultiply = 1;                                         // Reset current multiplication factor
        rndMulIndex = 0;                                                // Reset multiplication index
        rndMulBaseTime = -1.0;                                          // Reset multiplication base time using double anchor
        rndMulNextTime = -1.0;                                          // Reset next multiplication time with double precision
        rndPrevRatioIdx = -1;                                           // Reset previous ratio index
    }

    // ═══════════════════════════════════════════════════════════════════════════════════════════════════
    // Randomization: doRandomize() and onRandomize() - The Knobs Through the Core's Randomizer
    // ═══════════════════════════════════════════════════════════════════════════════════════════════════
    // The knobs a randomize moves, as the core's randomizer reads them.
    hi::dsp::RandomizedKnobs randomizedKnobs() {
        hi::dsp::RandomizedKnobs k;
        for (int c = 0; c < hi::dsp::kChannelCount; ++c) {
            k.slews[c] = params[SL_PARAM[c]].getValue();
            k.offsets[c] = params[OFF_PARAM[c]].getValue();
        }
        k.shapes[hi::dsp::kRiseShape] = params[RISE_SHAPE_PARAM].getValue();
        k.shapes[hi::dsp::kFallShape] = params[FALL_SHAPE_PARAM].getValue();
        return k;
    }
    // Writes back each knob the randomizer moved, leaving the rest alone, so a knob the user turns meanwhile keeps its
    // turn.
    void writeRandomizedKnobs(const hi::dsp::RandomizedKnobs& was, const hi::dsp::RandomizedKnobs& now) {
        auto write = [this](int id, float before, float after) { if (after != before) params[id].setValue(after); };
        for (int c = 0; c < hi::dsp::kChannelCount; ++c) {
            write(SL_PARAM[c], was.slews[c], now.slews[c]);
            write(OFF_PARAM[c], was.offsets[c], now.offsets[c]);
        }
        write(RISE_SHAPE_PARAM, was.shapes[hi::dsp::kRiseShape], now.shapes[hi::dsp::kRiseShape]);
        write(FALL_SHAPE_PARAM, was.shapes[hi::dsp::kFallShape], now.shapes[hi::dsp::kFallShape]);
    }

    // One randomize event, on the audio thread: every ticked knob takes its step within its range, up to the Amount
    // knob × its own Amount, an offset's in whole steps of the playing table `t`, each first through its own chance
    // unless `chance` skips it, as PUSH ME does (Steps bounce off the range and PUSH ME always randomizes in
    // docs/design.md).
    void doRandomize(const hi::dsp::TuningTable& t, hi::dsp::Randomizer::Chance chance) {
        const hi::dsp::RandomizedKnobs was = randomizedKnobs();
        hi::dsp::RandomizedKnobs knobs = was;
        randomizer.randomize(knobs, knobRandomize, rack::clamp(params[RND_AMT_PARAM].getValue(), 0.f, 1.f), chance, t);
        writeRandomizedKnobs(was, knobs);
    }

    // Rack's Randomize: a fresh pick within its range for every ticked knob, and every other param left alone, so it
    // doesn't call Module::onRandomize, which would randomize them all (Rack's Randomize follows the ticks in
    // docs/design.md). Rack runs it under the engine's exclusive lock and records it as its own undo step.
    void onRandomize(const RandomizeEvent& e) override {
        const hi::dsp::RandomizedKnobs was = randomizedKnobs();
        hi::dsp::RandomizedKnobs knobs = was;
        randomizer.pick(knobs, knobRandomize, tuning.latest());
        writeRandomizedKnobs(was, knobs);
    }

    // After a tuning change from `fromPeriodOct` to `toPeriodOct` octaves: each channel's offset knob and the Global
    // offset, from its knob in Global offset mode or its bank in Range offset mode, keep their shares of the period,
    // within their knobs' travel, as the scale stretches across the new tuning (Offsets in steps in docs/design.md).
    // The Range offset stays in volts (Range in volts). On the UI thread, within the tuning change's undo step.
    void keepOffsetShares(float fromPeriodOct, float toPeriodOct) {
        auto kept = [this, fromPeriodOct, toPeriodOct](int id, float volts) {
            rack::engine::ParamQuantity* q = paramQuantities[id];
            return rack::clamp(hi::dsp::offsetKeepingShare(volts, fromPeriodOct, toPeriodOct), q->getMinValue(), q->getMaxValue());
        };
        for (int c = 0; c < hi::dsp::kChannelCount; ++c)
            params[OFF_PARAM[c]].setValue(kept(OFF_PARAM[c], params[OFF_PARAM[c]].getValue()));
        hi::dsp::DualBank& global = settings.globals.offset;
        if (global.mode) {
            global.a = kept(GLOBAL_OFFSET_PARAM, global.a);
        } else {
            global.a = kept(GLOBAL_OFFSET_PARAM, params[GLOBAL_OFFSET_PARAM].getValue());
            params[GLOBAL_OFFSET_PARAM].setValue(global.a);
        }
    }

    // Copies a dual-mode knob into its mode's bank, and on a change of its mode switch sets the knob to the new mode's
    // bank and switches the bank's mode, so afterwards the knob holds its mode's bank exactly.
    void syncDualKnob(int knobId, int modeId, hi::dsp::DualBank& bank) {
        const bool modeNow = params[modeId].getValue() > 0.5f;
        if (bank.mode) bank.b = params[knobId].getValue(); else bank.a = params[knobId].getValue();
        if (modeNow != bank.mode) {
            params[knobId].setValue(modeNow ? bank.b : bank.a);
            bank.mode = modeNow;
        }
    }

    // ═══════════════════════════════════════════════════════════════════════════════════════════════════
    // Audio/DSP: process()
    // ═══════════════════════════════════════════════════════════════════════════════════════════════════
    // Reads the ports and knobs, runs the randomize timing, copies the Global knobs into their banks, runs the
    // per-sample chain in core (hi::dsp::QuantaEngine, which src/core/QuantaEngine.hpp describes), and writes the
    // output and the channel lights. It allocates nothing and takes no locks.
    void process(const ProcessArgs& args) override {
        // The newest tuning tables, the only tuning state the engine reads; they stay valid until the next call
        const hi::dsp::QuantizerTables& tables = tuning.acquire();
        hi::dsp::RandomizeTiming& rnd = settings.randomizeTiming;       // process() copies the Randomize controls here

        // ───────────────────────────────────────────────────────────────────────────────────────────────
        // Randomization System: Handle Manual Triggers and Auto-Randomization Timing
        // ───────────────────────────────────────────────────────────────────────────────────────────────
        // Cache toggle states for randomization system
        rnd.autoOn = params[RND_AUTO_PARAM].getValue() > 0.5f;
        rnd.sync = params[RND_SYNC_PARAM].getValue() > 0.5f;
        
        // Handle mode switch: recall per-mode stored raw value & reset schedulers appropriately
        if (rnd.sync != prevRndSyncMode) {
            params[RND_TIME_PARAM].setValue(rnd.sync ? rnd.timeSync : rnd.timeFree);
            if (rnd.sync) { rndNextFireTime = -1.0; } else { rndTimerSec = 0.0; } // Reset appropriate scheduler with double timestamps
            prevRndSyncMode = rnd.sync;                                 // Update previous state
        }
        
        // PUSH ME always randomizes, skipping each knob's chance; a trigger, when not in sync mode, where triggers are
        // the clock, draws each knob's chance (PUSH ME always randomizes in docs/design.md)
        const hi::dsp::TuningTable& table = tables.scale;
        bool manualFire = rndBtnTrig.process(params[RND_PARAM].getValue() > 0.5f);
        bool extFire = (!rnd.sync) && rndGateTrig.process(inputs[RND_TRIG_INPUT].getVoltage());
        if (manualFire) doRandomize(table, hi::dsp::Randomizer::SkipChance);
        else if (extFire) doRandomize(table, hi::dsp::Randomizer::DrawChance);
        
        // ───────────────────────────────────────────────────────────────────────────────────────────────
        // Auto-Randomization Clock Measurement and Timing (Sync Mode)
        // ───────────────────────────────────────────────────────────────────────────────────────────────
        // Measure external clock period when in sync mode (edges do NOT randomize directly)
        const double dt = args.sampleTime;                              // Get sample time delta using double precision for timing
        rndAbsTimeSec += dt;                                            // Update absolute time counter
        bool edgeThisBlock = false;
        
        if (rnd.sync) {
            // Measure clock period (single SchmittTrigger.process call per block)
            edgeThisBlock = rndClockTrig.process(inputs[RND_TRIG_INPUT].getVoltage());
            if (edgeThisBlock) {
                if (rndClockLastEdge >= 0.0) {                          // Valid previous edge exists
                    double p = rndAbsTimeSec - rndClockLastEdge;        // Calculate period between edges with double precision
                    if (p > 1e-4) {                                     // Minimum valid period threshold
                        const double alpha = 0.25;                      // EMA smoothing factor (slightly faster than previous 0.2)
                        if (rndClockPeriodSec < 0.0)
                            rndClockPeriodSec = p;                      // Initialize with first measurement
                        else
                            rndClockPeriodSec = (1.0 - alpha) * rndClockPeriodSec + alpha * p; // Smooth with EMA in double precision
                        rndClockReady = true;                           // Mark clock as stable and ready
                    }
                }
                rndClockLastEdge = rndAbsTimeSec;                       // Update last edge timestamp
                rndDivCounter++;                                        // Advance division counter for clock division ratios
            }
        }
        
        // ───────────────────────────────────────────────────────────────────────────────────────────────
        // Auto-Randomization Scheduling: Free-Running or Clock-Synchronized
        // ───────────────────────────────────────────────────────────────────────────────────────────────
        if (rnd.autoOn) {
            float raw = params[RND_TIME_PARAM].getValue();
            
            if (rnd.sync) {
                rnd.timeSync = raw;                                     // Store raw value for sync mode
                if (rndClockReady && rndClockPeriodSec > 0.0) {
                    // The clock ratio the knob shows (hi::dsp::rndtime), one of div and mul being 1
                    const hi::dsp::rndtime::Ratio ratio = hi::dsp::rndtime::ratioAt(hi::dsp::rndtime::indexOf(raw));
                    const int div = ratio.divide, mul = ratio.multiply;

                    // Detect significant ratio changes (ignore tiny index flips from knob jitter)
                    bool ratioChanged = (div != rndCurrentDivide) || (mul != rndCurrentMultiply);
                    if (ratioChanged) {
                        // Reset phase/counters when ratio changes; anchor timing is chosen below per case
                        rndMulIndex = 0;                                // Reset multiplication phase counter
                        rndMulNextTime = -1.0;                          // Clear next scheduled time (double precision value)
                        if (div > 1) rndDivCounter = 0;                 // Reset division counter for new ratio
                    }
                    
                    // Store current ratio for UI display and future comparisons
                    rndCurrentDivide = div;
                    rndCurrentMultiply = mul;

                    // ───────────────────────────────────────────────────────────────────────────
                    // Clock Division/Multiplication Logic: Execute Randomization at Proper Times
                    // ───────────────────────────────────────────────────────────────────────────
                    if (div > 1 && mul == 1) {
                        // Pure division: emit randomization only on qualifying edges (every Nth clock)
                        if (edgeThisBlock && (rndDivCounter % div) == 0) doRandomize(table, hi::dsp::Randomizer::DrawChance);
                    } else if (div == 1 && mul == 1) {
                        // 1× ratio: fire randomization on every clock edge
                        if (edgeThisBlock) doRandomize(table, hi::dsp::Randomizer::DrawChance);
                    } else if (mul > 1 && div == 1) {
                        // Clock multiplication: 1 pulse AT the edge, then (mul-1) evenly spaced subdivisions
                        // Re-anchor timing on clock edge (best alignment) or when ratio changes
                        if (edgeThisBlock) {
                            doRandomize(table, hi::dsp::Randomizer::DrawChance); // Execute randomization at clock edge
                            rndMulBaseTime = rndClockLastEdge;          // Align exactly to measured edge timestamp
                            rndMulIndex = 0;                            // Reset subdivision counter
                            if (rndClockPeriodSec > 0.0) {
                                double subdiv = rndClockPeriodSec / (double)mul; // Calculate subdivision interval using doubles
                                rndMulNextTime = rndMulBaseTime + subdiv;   // Schedule first subdivision
                            } else {
                                rndMulNextTime = -1.0;                  // Invalid period, disable subdivisions
                            }
                        } else if (ratioChanged) {
                            // If user changed ratio between clock edges, anchor timing to current time
                            rndMulBaseTime = rndAbsTimeSec;             // Use current time as base
                            rndMulIndex = 0;                            // Reset subdivision counter
                            if (rndClockPeriodSec > 0.0) {
                                double subdiv = rndClockPeriodSec / (double)mul; // Calculate subdivision interval using doubles
                                rndMulNextTime = rndMulBaseTime + subdiv;   // Schedule first subdivision
                            } else {
                                rndMulNextTime = -1.0;                      // Invalid period, disable subdivisions
                            }
                        }

                        // Execute interior subdivision pulses when their scheduled times arrive
                        if (rndMulNextTime >= 0.0 && rndClockPeriodSec > 0.0) {
                            double subdiv = rndClockPeriodSec / (double)mul;  // Subdivision interval maintained in double
                            while (rndMulNextTime >= 0.0 && rndMulNextTime <= rndAbsTimeSec + 1e-9) {
                                doRandomize(table, hi::dsp::Randomizer::DrawChance); // Execute randomization at subdivision
                                rndMulIndex++;                              // Advance subdivision counter
                                if (rndMulIndex >= mul - 1) {               // All subdivisions completed?
                                    rndMulNextTime = -1.0;                  // Disable further subdivisions until next edge
                                    break;
                                }
                                rndMulNextTime += subdiv;                   // Schedule next subdivision
                            }
                        }
                    }
                }
            } else {
                // ───────────────────────────────────────────────────────────────────────────
                // Free-Running Mode: Logarithmic Time-Based Auto-Randomization
                // ───────────────────────────────────────────────────────────────────────────
                rnd.timeFree = raw;                                         // Store raw value for free mode
                float intervalSec = hi::dsp::rndtime::rawToSec(raw);         // Convert to seconds using log scale
                if (intervalSec < 0.001f) intervalSec = 0.001f;            // Enforce minimum interval (1ms)
                rndTimerSec += dt;                                          // Accumulate elapsed time in double precision
                if (rndTimerSec >= intervalSec) {                           // Time to randomize?
                    doRandomize(table, hi::dsp::Randomizer::DrawChance);    // Execute randomization
                    while (rndTimerSec >= intervalSec) rndTimerSec -= intervalSec; // Handle multiple intervals per block
                }
            }
        } else {
            // Auto-randomization disabled: prevent timer overflow for long idle periods
            if (rndTimerSec > 60.0) rndTimerSec = std::fmod(rndTimerSec, 60.0); // Wrap timer safely using double constants
        }

        // ───────────────────────────────────────────────────────────────────────────────────────────────
        // The Global knobs: each knob goes to its mode's bank, and a mode switch's change brings back the new mode's
        // value, so the engine reads both modes from the banks
        // ───────────────────────────────────────────────────────────────────────────────────────────────
        syncDualKnob(GLOBAL_SLEW_PARAM, GLOBAL_SLEW_MODE_PARAM, settings.globals.slew);
        syncDualKnob(GLOBAL_OFFSET_PARAM, GLOBAL_OFFSET_MODE_PARAM, settings.globals.offset);

        // ───────────────────────────────────────────────────────────────────────────────────────────────
        // The engine, on this sample's input and knobs
        // ───────────────────────────────────────────────────────────────────────────────────────────────
        hi::dsp::QuantaEngine::Inputs& in = engineIn;
        rack::engine::Input& inPort = inputs[IN_INPUT];
        in.inputConnected = inPort.isConnected();
        in.inputChannels = in.inputConnected ? inPort.getChannels() : 0;
        for (int c = 0; c < hi::dsp::kChannelCount; ++c) {
            float v = 0.f;                                              // 0 V past a narrower input's channels
            if (in.inputConnected) {
                if (in.inputChannels <= 1) v = inPort.getVoltage(0);    // a mono input on every channel
                else if (c < in.inputChannels) v = inPort.getVoltage(c);
            }
            in.in[c] = v;
            in.offsetKnob[c] = params[OFF_PARAM[c]].getValue();
            in.slewKnob[c] = params[SL_PARAM[c]].getValue();
        }
        in.riseShape = params[RISE_SHAPE_PARAM].getValue();
        in.fallShape = params[FALL_SHAPE_PARAM].getValue();
        in.sampleTime = args.sampleTime;
        in.sampleRate = args.sampleRate;
        hi::dsp::QuantaEngine::Outputs& out = engineOut;
        engine.process(settings, tables, in, out);

        // The output: its channel count while this sample's voltages are written, then after the sample, which a
        // finished fade-out switches, zeroing the voltages above the new count (Rack's Port::setChannels)
        rack::engine::Output& outPort = outputs[OUT_OUTPUT];
        outPort.setChannels(out.width);
        for (int c = 0; c < out.width; ++c) outPort.setVoltage(out.volts[c], c);
        outPort.setChannels(out.widthAfter);

        // The channel lights, every kLightDivision samples, smoothing over that time: each processed channel's output,
        // and the other channels dark
        if (lightDivider.process()) {
            const float lightDt = args.sampleTime * (float)kLightDivision;
            for (int c = 0; c < out.width; ++c)
                hi::ui::led::setBipolar(lights[CH_LIGHT + 2*c + 0], lights[CH_LIGHT + 2*c + 1], engine.lastOut(c), lightDt);
            for (int c = out.width; c < hi::dsp::kChannelCount; ++c) {
                lights[CH_LIGHT + 2*c + 0].setBrightness(0.f);
                lights[CH_LIGHT + 2*c + 1].setBrightness(0.f);
            }
        }
    }
};

// ═════════════════════════════════════════════════════════════════════════════════════════
// Parameter Index Mapping Arrays
// ═════════════════════════════════════════════════════════════════════════════════════════
// These arrays provide convenient mapping from compact indices (0-15) to the generated
// parameter enum IDs, enabling loop-based access to per-channel controls without hardcoding
// individual parameter names throughout the codebase.
// ═════════════════════════════════════════════════════════════════════════════════════════

/**
 * @brief Maps channel indices (0-15) to slew parameter enum IDs
 * @note Required as out-of-class definition for C++11 compliance
 */
const int PolyQuanta::SL_PARAM[16] = {
    PolyQuanta::SL1_PARAM,  PolyQuanta::SL2_PARAM,                   // Channels 1-2
    PolyQuanta::SL3_PARAM,  PolyQuanta::SL4_PARAM,                   // Channels 3-4
    PolyQuanta::SL5_PARAM,  PolyQuanta::SL6_PARAM,                   // Channels 5-6
    PolyQuanta::SL7_PARAM,  PolyQuanta::SL8_PARAM,                   // Channels 7-8
    PolyQuanta::SL9_PARAM,  PolyQuanta::SL10_PARAM,                  // Channels 9-10
    PolyQuanta::SL11_PARAM, PolyQuanta::SL12_PARAM,                  // Channels 11-12
    PolyQuanta::SL13_PARAM, PolyQuanta::SL14_PARAM,                  // Channels 13-14
    PolyQuanta::SL15_PARAM, PolyQuanta::SL16_PARAM                   // Channels 15-16
};

/**
 * @brief Maps channel indices (0-15) to offset parameter enum IDs
 * @note Required as out-of-class definition for C++11 compliance
 */
const int PolyQuanta::OFF_PARAM[16] = {
    PolyQuanta::OFF1_PARAM,  PolyQuanta::OFF2_PARAM,                 // Channels 1-2
    PolyQuanta::OFF3_PARAM,  PolyQuanta::OFF4_PARAM,                 // Channels 3-4
    PolyQuanta::OFF5_PARAM,  PolyQuanta::OFF6_PARAM,                 // Channels 5-6
    PolyQuanta::OFF7_PARAM,  PolyQuanta::OFF8_PARAM,                 // Channels 7-8
    PolyQuanta::OFF9_PARAM,  PolyQuanta::OFF10_PARAM,                // Channels 9-10
    PolyQuanta::OFF11_PARAM, PolyQuanta::OFF12_PARAM,                // Channels 11-12
    PolyQuanta::OFF13_PARAM, PolyQuanta::OFF14_PARAM,                // Channels 13-14
    PolyQuanta::OFF15_PARAM, PolyQuanta::OFF16_PARAM                 // Channels 15-16
};

// The folder of the last file picked for import in this Rack session, whether it imported or not, where the next
// import's dialog opens (Imports start in the last folder in docs/design.md). Never saved, since a patch holds its
// tuning, not a file path.
static std::string lastScalaFolder;

// The Tuning menu's import: the system's file dialog for a .scl file, from the Rack SDK's osdialog as Rack's own
// Open dialog is, then the file played, through `record` as the menu's undo step, or why it failed in a warning
// dialog, as Rack shows its own load errors. Only the import is the step, not the dialog's wait, during which
// process() and its randomize run on.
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

// Each knob's own menu items, after Rack's: a channel's slew or step settings, its quantize strength, detune and
// vibrato, each slew and step knob's Randomize section, and last, on a step knob, "Apply all settings to ▸". The copy
// writes the knobs, so it's the module's callback. Each change is one undo step (Menu changes undo in docs/design.md).
// A free function, so the module harness can build any knob's menu and drive its items without a window.
static void appendKnobMenu(rack::ui::Menu* menu, PolyQuanta* m, int paramId) {
    hi::ui::menu::ModuleScope owner(m);                               // Every item reads and changes the module
    hi::dsp::QuantaSettings& s = m->settings;
    hi::dsp::KnobRandomizeSettings& r = m->knobRandomize;
    const int count = hi::dsp::kChannelCount;
    for (int i = 0; i < count; ++i) {
        if (paramId == PolyQuanta::SL_PARAM[i]) {
            hi::ui::appendChannelSlewItems(menu, s.channels, count, i, s.quantizer);
            hi::ui::appendSlewRandomizeItems(menu, r.slews, count, i, &s.channels[i].constantTime);
        }
        if (paramId == PolyQuanta::OFF_PARAM[i]) {
            hi::ui::appendChannelOffsetItems(menu, s.channels[i], m->tuning);
            hi::ui::appendStrengthItems(menu, s.channels, count, i);
            hi::ui::appendDetuneItems(menu, s.channels, count, i);
            hi::ui::appendVibratoItems(menu, s.channels, count, i);
            hi::ui::appendOffsetRandomizeItems(menu, r.offsets, count, i, m->tuning);
            // A copy takes the offset and slew knobs too, through their params, so the panel's knobs move (Copy a
            // channel)
            hi::ui::appendCopyChannelItems(menu, s, r, count, i, [m](int from, int to){
                m->params[PolyQuanta::OFF_PARAM[to]].setValue(m->params[PolyQuanta::OFF_PARAM[from]].getValue());
                m->params[PolyQuanta::SL_PARAM[to]].setValue(m->params[PolyQuanta::SL_PARAM[from]].getValue());
            });
        }
    }
}

// The module menu's items for every channel at once, in its Controls section: "Set all slews to 0", "Batch: Slew
// processing", "Set all offsets to 0" and the reset of every channel's shift. The resets write the knobs, so they're the
// module's callbacks. Each change is one undo step. A free function, so the module harness drives its items without a
// window.
static void appendChannelBatchMenu(rack::ui::Menu* menu, PolyQuanta* m) {
    hi::ui::menu::ModuleScope owner(m);
    auto zero = [m](const int* knobs) {
        hi::dsp::forEachChannel(hi::dsp::allChannels(hi::dsp::kChannelCount), hi::dsp::kChannelCount,
                                [m, knobs](int c){ m->params[(size_t)knobs[c]].setValue(0.f); });
    };
    hi::ui::appendChannelBatchItems(menu, m->settings.channels, hi::dsp::kChannelCount, m->tuning,
        [zero]{ zero(PolyQuanta::SL_PARAM); }, [zero]{ zero(PolyQuanta::OFF_PARAM); });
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
    const int kNameLength = 10;                                   // a channel name's characters, "CHANNEL 01"'s
}

// Channel `c`'s name, counted from 0, as its block's name box first shows it: "CHANNEL 01" to "CHANNEL 08".
static std::string defaultChannelName(int c) { return rack::string::f("CHANNEL %02d", c + 1); }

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
    const float columnSlot = (bottom - top - 2.f * kPad) / (float)(P::kPanelChannels + 1);
    const struct { float left; Kind kind; int first, poly; const char* name; const char* polyName; } strips[] = {
        {kMargin, Kind::Input, P::CH_INPUT, P::IN_INPUT, "IN ", "POLY IN"},
        {2.f * kMargin + columnW, Kind::Input, P::MOD_INPUT, P::MOD_ALL_INPUT, "MOD ", "MOD ALL"},
        {W - 2.f * (kMargin + columnW), Kind::Output, P::CHANGE_OUTPUT, P::CHANGES_OUTPUT, "CHANGE ", "CHANGES"},
        {W - kMargin - columnW, Kind::Output, P::CH_OUTPUT, P::OUT_OUTPUT, "OUT ", "POLY OUT"}};
    for (const auto& strip : strips) {
        const int fr = frame(strip.left, top, strip.left + columnW, bottom);
        t[(size_t)fr].black = strip.kind == Kind::Output;
        const float x = strip.left + columnW * 0.5f;
        for (int n = 1; n <= P::kPanelChannels + 1; ++n) {
            const bool poly = n > P::kPanelChannels;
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
    for (int c = 0; c < P::kPanelChannels; ++c) {
        const float left = innerLeft + (float)(c % 4) * (blockW + kMargin), right = left + blockW;
        const float blockTop = topBottom + kMargin + (float)(c / 4) * (blockH + kMargin);
        const int fr = frame(left, blockTop, right, blockTop + blockH);
        const float headerY = blockTop + kPad + boxH * 0.5f;
        const int name = add(Kind::NameBox, c, left + kPad + boxW * 0.5f, headerY, boxW, boxH, fr);
        t[(size_t)name].textPx = kHeaderPx;
        t[(size_t)name].text = defaultChannelName(c);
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

// Whether a channel's name holds at most kNameLength characters, counting a UTF-8 character's bytes as one. A free
// function, so the module harness checks it.
static bool nameFits(const std::string& name) {
    int characters = 0;
    for (unsigned char c : name) if ((c & 0xC0) != 0x80) ++characters;
    return characters <= pqlayout::kNameLength;
}

// ═════════════════════════════════════════════════════════════════════════════════════════
// ModuleWidget - The Panel and the Module Menu
// ═════════════════════════════════════════════════════════════════════════════════════════
// The widget loads its theme's plain background, swapping it when the theme shown changes, under Rack's
// panel border, draws the table's sections, dividers, arrows and labels over it (hi::ui::layout::LayoutDrawing), and
// places every screw, knob ring, control, light, readout, name box and strip box from the layout table. Off the panel
// but still registered, so patches keep them: channels 9-16's slew and offset knobs, the Global knobs and their mode
// switches, the Rise and Fall shape knobs, the randomize section's PUSH ME, Time and Amount knobs, its TRIG and CV
// inputs and its Auto and Sync switches, and the quantize-button placeholders.
//
// CUSTOM WIDGET CLASSES:
// - KnobMenuTrimpot: a Trimpot whose menu adds each knob's own items (appendKnobMenu)
// - CentsDisplay: each channel's output in cents relative to 0 V = middle C
// - NameBox: each channel's name, typed in, kept by the widget only
// - hi::ui::layout::MenuBox: the global strip's boxes, the tuning, root and scale opening their menus (globalStripItem)
// - hi::ui::layout::KnobRing: each knob's ring, its setting's arc and its CV's (polyQuantaRing)
//
// CONTEXT MENU INTEGRATION:
// - Each knob's own items (appendKnobMenu), and the module menu's sections, below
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

    // A channel's name box: its name centred in the light text on a black box, as its readout beside it, which a click
    // lets the user type into, up to kNameLength characters, and Enter or a click elsewhere leaves. A change that
    // would pass them, whether typed, pasted with Ctrl+V or from its text menu, is taken back, with the cursor and
    // selection as they were, since every one of them goes through TextField::insertText, which isn't virtual, and
    // then onChange. The widget keeps the name only until the patch loads again: it isn't saved and names nothing yet.
    struct NameBox : ui::TextField {
        float textPx = 9.f;
        // The name, cursor and selection as they last fitted, kept at each change and each frame
        std::string kept;
        int keptCursor = 0, keptSelection = 0;
        NameBox(const hi::ui::layout::Item& at) {
            box.size = mm2px(Vec(at.w, at.h));
            box.pos = mm2px(Vec(at.left(), at.top()));
            textPx = at.textPx;
            text = kept = at.text;
        }
        void keep() {
            kept = text;
            keptCursor = cursor;
            keptSelection = selection;
        }
        void step() override {
            if (nameFits(text)) keep();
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
        // A change that passes the name's length is taken back, the cursor and selection with it
        void onChange(const ChangeEvent& e) override {
            if (nameFits(text)) keep();
            else {
                text = kept;
                cursor = keptCursor;
                selection = keptSelection;
            }
            TextField::onChange(e);
        }
        // Enter leaves the box, as a click elsewhere does
        void onAction(const ActionEvent& e) override { APP->event->setSelectedWidget(nullptr); }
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
                case Kind::NameBox: addChild(new NameBox(it)); break;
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

    // ═════════════════════════════════════════════════════════════════════════════════════════
    // Main Module Context Menu Implementation
    // ═════════════════════════════════════════════════════════════════════════════════════════
    // This comprehensive context menu provides organized access to all module configuration
    // options, grouped into logical sections:
    //
    // OUTPUT SECTION:
    // - Channel count configuration (Auto/1-16 channels with fade timing)
    // - Output processing (soft clipping)
    // - Range level selection (20V to 1V peak-to-peak)
    // - Range mode selection (Clip vs Scale pre-quantization)
    //
    // CONTROLS SECTION:
    // - The items for every channel at once: the slew and offset resets, the slew's batch menu, and the shifts' reset
    // - Randomize: the batch menus of the slews, offsets and shapes
    //
    // QUANTIZATION SECTION: the core's menus, in src/core/ui/QuantizerMenus.hpp, but the tuning, root and scale, which
    // the global strip's boxes open
    //
    // PANEL SECTION: the panel's theme, the rings' sample CV arcs and, in a dev build, the panel layout SVG export
    // (appendPanelMenu)
    // ═════════════════════════════════════════════════════════════════════════════════════════

        /**
         * @brief Builds the main module context menu with organized sections
         * @param menu Pointer to the menu being constructed
         * @note Provides comprehensive access to all module configuration options
         */
        void appendContextMenu(Menu* menu) override {
            auto* m = dynamic_cast<PolyQuanta*>(module);
            hi::ui::menu::ModuleScope owner(m); // Each change is one undo step (Menu changes undo in docs/design.md)
            
            // ───────────────────────────────────────────────────────────────────────────────────────
            // Output Section - Range Management and Channel Configuration
            // ───────────────────────────────────────────────────────────────────────────────────────
            hi::ui::menu::addSection(menu, "Output");
            
            // ───────────────────────────────────────────────────────────────────────────────────────
            // Channel Count Configuration Submenu
            // ───────────────────────────────────────────────────────────────────────────────────────
            menu->addChild(hi::ui::menu::createSubmenuItem("Channels", [m](rack::ui::Menu* sm){
                // Auto mode: match input polyphony
                sm->addChild(hi::ui::menu::createCheckItem("Auto (match input)", "", 
                    [m]{ return m->settings.output.forcedChannels == 0; }, 
                    [m]{ m->settings.output.forcedChannels = 0; }));
                sm->addChild(new MenuSeparator);
                
                // Fixed channel count options (1-16)
                for (int n = 1; n <= hi::dsp::kChannelCount; ++n) {
                    sm->addChild(hi::ui::menu::createCheckItem(rack::string::f("%d", n), "", 
                        [m, n]{ return m->settings.output.forcedChannels == n; }, 
                        [m, n]{ m->settings.output.forcedChannels = n; }));
                }
                sm->addChild(new MenuSeparator);
                
                // ───────────────────────────────────────────────────────────────────────────────────────
                // Channel Switch Fade Time Configuration
                // ───────────────────────────────────────────────────────────────────────────────────────
                // Controls fade-in/out timing when polyphony changes to prevent audio pops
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
                return (m->settings.output.forcedChannels >= 1 && m->settings.output.forcedChannels <= hi::dsp::kChannelCount) ? rack::string::f("%d", m->settings.output.forcedChannels) : std::string();
            }));
            
            // ───────────────────────────────────────────────────────────────────────────────────────
            // Output Processing Options
            // ───────────────────────────────────────────────────────────────────────────────────────
            menu->addChild(hi::ui::menu::createBoolPtrItem("Soft clip (range + final)", &m->settings.output.softClip));
            
            // ───────────────────────────────────────────────────────────────────────────────────────
            // Range Level Configuration (Peak-to-Peak Voltage)
            // ───────────────────────────────────────────────────────────────────────────────────────
            static const char* const kVppLabels[] = {"20 V", "15 V", "10 V", "5 V", "2 V", "1 V"}; // by OutputSettings::rangeVppIndex
            static const int kVppCount = (int)(sizeof(kVppLabels) / sizeof(kVppLabels[0]));
            menu->addChild(hi::ui::menu::createSubmenuItem("Range (Vpp)", [m](rack::ui::Menu* sm){
                for (int idx = 0; idx < kVppCount; ++idx) {
                    sm->addChild(hi::ui::menu::createCheckItem(kVppLabels[idx], "",
                        [m, idx]{ return m->settings.output.rangeVppIndex == idx; },
                        [m, idx]{ m->settings.output.rangeVppIndex = idx; }));
                }
            })->withValue([m]{
                return std::string(m->settings.output.rangeVppIndex >= 0 && m->settings.output.rangeVppIndex < kVppCount ? kVppLabels[m->settings.output.rangeVppIndex] : "");
            }));
            
            // ───────────────────────────────────────────────────────────────────────────────────────
            // Range Mode Configuration (Pre-Quantization)
            // ───────────────────────────────────────────────────────────────────────────────────────
            menu->addChild(hi::ui::menu::createSubmenuItem("Range mode (pre‑quant)", [m](rack::ui::Menu* sm){
                sm->addChild(hi::ui::menu::createCheckItem("Clip", "", 
                    [m]{ return m->settings.output.rangeMode == 0; }, 
                    [m]{ m->settings.output.rangeMode = 0; }));
                sm->addChild(hi::ui::menu::createCheckItem("Scale", "", 
                    [m]{ return m->settings.output.rangeMode == 1; }, 
                    [m]{ m->settings.output.rangeMode = 1; }));
            })->withValue([m]{ return std::string(m->settings.output.rangeMode == 0 ? "Clip" : m->settings.output.rangeMode == 1 ? "Scale" : ""); }));
            // ───────────────────────────────────────────────────────────────────────────────────────
            // Controls Section - The Items for Every Channel at Once and Randomize
            // ───────────────────────────────────────────────────────────────────────────────────────
            hi::ui::menu::addSection(menu, "Controls");

            // The items for every channel at once, which the Global knobs' menus held
            appendChannelBatchMenu(menu, m);
            
            // ───────────────────────────────────────────────────────────────────────────────────────
            // Randomize: a batch menu for each kind of knob, from the core (RandomizeMenus.hpp)
            // ───────────────────────────────────────────────────────────────────────────────────────
            hi::ui::appendRandomizeMenu(menu, m->knobRandomize);

            // ───────────────────────────────────────────────────────────────────────────────────────
            // Quantization Section - Musical Scale Processing Configuration
            // ───────────────────────────────────────────────────────────────────────────────────────
            hi::ui::menu::addSection(menu, "Quantization");
            
            // The quantizer's and strum's menus, from the core (QuantizerMenus.hpp); the tuning, root and scale are the
            // global strip's (globalStripItem)
            hi::ui::appendSignalChainMenu(menu, m->settings.quantizer);
            hi::ui::appendGlobalStrengthSlider(menu, m->settings.quantizer);
            hi::ui::appendRoundMenu(menu, m->settings.quantizer);
            hi::ui::appendStickinessMenu(menu, m->settings.quantizer, m->tuning);
            hi::ui::appendStrumMenu(menu, m->settings.strum);

            // ───────────────────────────────────────────────────────────────────────────────────────
            // Panel Section - The Panel's Look Choices, the Widget's Own, and a Dev Build's Layout Export
            // ───────────────────────────────────────────────────────────────────────────────────────
            std::function<void()> exportLayout;
            if (hi::util::isDevVersion(pluginInstance->version))
                exportLayout = [this]{ PanelExport::exportPanelSnapshot(this, "PolyQuanta", themeFile(choices.look.theme)); };
            appendPanelMenu(menu, choices, exportLayout);
    }
};


Model* modelPolyQuanta = createModel<PolyQuanta, PolyQuantaWidget>("PolyQuanta");