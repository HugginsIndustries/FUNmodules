/**
 * @file PolyQuanta.cpp
 * @author Christian Huggins (hugginsindustry@gmail.com)
 * @brief PolyQuanta — 8-channel polyphonic Swiss-army quantizer with slew/offset processor, musical quantizer (pre/post),
 *        strum, and pop-free poly fades, on a 50 HP panel with a block for each channel.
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
 * **Inputs**, in the panel's order from the left
 * - `CH_INPUT` — IN 1-8, each channel's own, a poly cable's first voice; with channel spreading on, a channel with
 *   neither its own IN nor a POLY IN voice plays the nearest plugged IN above it (hi::dsp::routeChannelInputs).
 * - `POLY_INPUT` — POLY IN, every channel without its own IN (typically ±10 V).
 * - `MOD_INPUT` and `MOD_ALL_INPUT` — MOD 1-8, each adding CV to its channel's knobs, poly channel k to knob k, and
 *   MOD ALL to every channel's; a knob past a cable's channels stays unmoved (MOD inputs in docs/design.md).
 *
 * **Outputs**, in the panel's order from the left
 * - `CHANGE_OUTPUT` — CHANGE 1-8, a 10 V gate the channel's gate length long at each of a playing channel's note
 *   changes, and when it joins the count.
 * - `CHANGES_OUTPUT` — CHANGES, CHANGE 1-8 on one cable of 8 channels.
 * - `CH_OUTPUT` — OUT 1-8, each playing channel's own output, unfaded, and 0 V past the count.
 * - `POLY_OUTPUT` — POLY OUT, every playing channel, faded at a change of count.
 *
 * **Params**
 * - `BLOCK_PARAM` — each channel's 16 knobs together, in its block's reading order (hi::dsp::ChannelKnob), knob k of
 *   channel c at 16c + k (blockParam): STEP, OCTAVE, STRENGTH and DETUNE, the slew's rise and fall TIME and CURVE,
 *   and the vibrato's RATE, DEPTH, OFFSET, DELAY, SWELL, WAVE, WIDTH and DRIFT.
 *
 * # DSP Core
 * The per-sample chain runs in core, in `hi::dsp::QuantaEngine` (src/core/QuantaEngine.hpp), which another module
 * can share.
 * - **Slew/glide** with each channel's own rise and fall times and curves, and each direction's slew options: Every
 *   note, a glide through every note of the tuning, and Constant time, the same time for every move.
 * - **Quantizer** with **PRE/POST** placement and each channel's **strength** blend (0% raw → 100% snapped).
 * - **Rounding**: Directional (slope-aware), Nearest, Ceil, Floor.
 * - **Hysteresis (stickiness)** in cents; a Schmitt latch with midpoint thresholds avoids boundary chatter.
 * - **Strum**: up/down/random start delays.
 * - **Detune**: each channel's own, in cents, after the quantizer.
 * - **Vibrato**: each channel's own, after the quantizer, with a rate up to 1 kHz, a depth in cents or the tuning's
 *   steps, an onset delay and its shape.
 * - **Output limit**: a hard clamp at ±10 V, and nothing limits a channel before it (Output limit in docs/design.md).
 *
 * ## Invariants
 * 1) Root-relative scale masks only (no chromatic leakage).  
 * 2) Schmitt latch: it switches once the input passes the midpoint to a neighbouring allowed step by more
 *    than the stickiness, then lands on the allowed step nearest the input at once.
 * 3) Directional Snap uses the **latched** step and slope sign to pick the next degree.
 *
 * # Randomization
 * - Rack's Randomize gives each knob on the panel a fresh value, as Rack's default does, then plays a random tuning
 *   from TUNING's arrows' list and picks a random root and named scale of it (onRandomize, Rack's Randomize on
 *   PolyQuanta in docs/design.md).
 *
 * # Strum
 * - Enable/disable; **Direction**: Up/Down/Random;
 *   **Spread** presets in ms. Sensible defaults when enabling.
 *
 * # Vibrato
 * - Each channel's **Rate** knob, 0.1 Hz to 1 kHz on a log taper, off at 0, **Depth**, the farthest from the note, in
 *   cents up to 300 or with its menu's Depth in steps in the tuning's steps, and **Delay** after each note change; a
 *   start delay holds the note with the vibrato running on top.
 * - Its shape: **Offset** moves the wobble below, around or above the note, Depth staying its farthest from the note,
 *   **Swell** grows it in after the delay, **Wave** picks a sine, a triangle or a square, **Width** sets each cycle's
 *   climb's share, and **Drift** varies each cycle's length at random.
 *
 * # Timing & Threading
 * **Audio thread**
 * - process() reads the ports and knobs and routes each channel's input; the engine computes targets, applies strum
 *   delays, performs slew, quantization, the vibrato, and output limiting, and manages the fade ramps for poly width
 *   changes; process() writes the outputs.
 *
 * **UI/Menu thread**
 * - The module menu's sections (appendModuleMenu), each knob's own menu items and the global strip's boxes' menus
 *   (UI & Menus below).
 *
 * # State & Persistence (JSON)
 * - Every setting but the knobs, which Rack saves as params, is in core: `settings`, a `hi::dsp::QuantaSettings`
 *   (src/core/QuantaSettings.hpp), holds the quantizer, strum, output, and each channel's slew options, and `tuning`, a
 *   `hi::dsp::TuningModel` (src/core/TuningModel.hpp), the tuning, root, scale and reference pitch, whose every writer
 *   publishes the quantizer's table, `names`, a `hi::dsp::ChannelNames` (src/core/ChannelNames.hpp), each channel's
 *   name, `preset`, a `hi::dsp::PresetPick` (src/core/PresetList.hpp), the preset picked, and `panelTheme`, its
 *   `hi::ui::ThemePick`'s (src/core/PanelTheme.hpp), the panel's theme, `displayColors`, a `hi::ui::DisplayColors`
 *   (src/core/LitColors.hpp), the global display colors and each channel's color and CV color picks, and
 *   `outputUnits`, a `hi::ui::OutputUnits` (src/core/OutputUnits.hpp), the readouts' units.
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
 *   (globalStripItem). Built in core (src/core/ui/QuantizerMenus.hpp), with the import's file dialog here.
 * - **Presets**: the PRESET box shows the preset picked, with a "*" while the module differs from it, and opens its
 *   menu: the user's and the shipped presets, Save, "Save as…" and "Open presets folder". Built in core
 *   (src/core/ui/PresetMenus.hpp), with Save as's file dialog here (savePresetFromDialog).
 * - **Arrows**: each strip box's ◀ and ▶ step it to its menu's previous or next row, wrapping, greyed with a tooltip
 *   while there's nothing else to step to. Built in core (src/core/ui/QuantizerMenus.hpp and PresetMenus.hpp), each
 *   box's arrows by its own filler, which polyQuantaArrow picks.
 * - **Per-knob menus**: each knob that plays has its own "Apply to ▸", and each TIME knob its direction's slew
 *   options, Every note and Constant time, with theirs. Built in core (src/core/ui/ChannelMenus.hpp).
 * - **Panel**: the shared "Theme ▸", the module's pick of its panel's color and mode, which a patch saves, and the
 *   plugin's default's, "Display color ▸", the global display colors, "Output units ▸", the readouts' units, and in a dev build
 *   "Theme builder ▸", which picks the panel and silkscreen colors and the components' colors to try themes, and the
 *   panel layout export
 *   (appendPanelMenu).
 * - **Channel displays**: the top of each block, its channel's name, typed into its left part, which names the
 *   channel's IN, OUT, MOD and CHANGE jacks and its knobs (nameChannelControls), a rename one undo step, and its
 *   readout on its right part, and a right click anywhere on it opens the channel's menu of Rack's text items, "Color
 *   ▸", the channel's color, the channel's Change gate length with its "Apply to ▸", "Copy settings to ▸", which copies
 *   the channel to others, and "Initialize", which gives the channel alone what the module's Initialize gives it
 *   (NameField, Readout, appendChannelDisplayMenu, initializeChannel).
 *
 * # Panel
 * - 50 HP: a plain background in the theme the module's pick shows, drawn in code (hi::ui::layout::ThemedPanel), with
 *   its screws, by the shared rule and joined with those of its set (Joined panels in docs/design.md), under
 *   the title and the maker's marks, from SVGs in res/, and dark sections, the global strip's arrows, the knobs' rings
 *   and labels drawn in code (src/core/ui/PanelLayout.hpp), with every position from one table in mm (polyQuantaLayout),
 *   inside a margin of the background 1 HP wide down each side (Side margins in docs/design.md).
 * - The channels' displays and the global strip's draw their backgrounds and their text lit, and the strip's arrows
 *   themselves, on Rack's light layer, in each channel's color or the strip's (Lit displays in docs/design.md,
 *   src/core/ui/LitDisplays.hpp).
 * - Each readout shows its channel's output in the units picked, Hertz or cents (Output units in docs/design.md).
 * - Each knob's ring is a light strip, lit in its channel's color to its setting and in its CV color where CV through
 *   the MOD inputs moves it (polyQuantaRing, Knob rings in docs/design.md).
 *
 * # Failure Modes / Notes
 * - A STEP knob in periods keeps its share of the period across a tuning change (Offsets in steps in docs/design.md).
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
 * - onReset(const ResetEvent&) and onRandomize(const RandomizeEvent&)
 * - dataToJson() / dataFromJson()
 * - The Scala import (`importScalaFromDialog`), the preset's Save as (`savePresetFromDialog`), each knob's menu items
 *   (`appendKnobMenu`), a channel display's menu (`appendChannelDisplayMenu`), the global strip's items
 *   (`globalStripItem`), boxes (`polyQuantaStripBox`) and arrows (`polyQuantaArrow`), which the module harness drives
 * - The panel's layout table (`polyQuantaLayout`), the Panel section (`appendPanelMenu`) and the module menu
 *   (`appendModuleMenu`), which the module harness checks
 * - Widget (`struct PolyQuantaWidget`), which places its widgets from the table, and the channel displays' names
 *   (`NameField`) and readouts (`Readout`), which the module harness drives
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
#include <utility>       // For std::pair, the theme builder's rows
#include <algorithm>     // For algorithms like min_element, sort, unique
#include <cstdint>       // For fixed-width integer types like uint32_t
#include <cstdlib>       // For std::free, which releases osdialog's path
#include <osdialog.h>    // The Rack SDK's system file and message dialogs, for the Scala import

// -----------------------------------------------------------------------------
// Inline helpers
// -----------------------------------------------------------------------------

// Import VCV Rack namespaces for convenience
using namespace rack;                    // Core VCV Rack types and functions
using namespace rack::componentlibrary;  // Standard UI components (knobs, ports, etc.)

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
│ • Parameter enumeration: each channel's 16 knobs, channel by channel        │
│ • Input/Output ports: each strip's jacks in the panel's order               │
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
│   slew options                                                              │
│ • tuning (TuningModel): the tuning, root and scale, and the quantizer's     │
│   tables, which its every writer publishes                                  │
└─────────────────────────────────────────────────────────────────────────────┘

┌─ UTILITY METHODS & HELPERS ──────────────────────────────────────────────────┐
│ • importScala(): reads a Scala file for the tuning model to play             │
└──────────────────────────────────────────────────────────────────────────────┘

┌─ CORE METHODS ───────────────────────────────────────────────────────────────┐
│ • Constructor: Comprehensive parameter setup, custom quantities and I/O      │
│   ports                                                                      │
│ • process(): reads the ports and knobs, calls the engine, and writes the     │
│   outputs                                                                    │
└──────────────────────────────────────────────────────────────────────────────┘

The PolyQuanta class represents a sophisticated balance between powerful features
and maintainable code organization. Its modular state management and extensive
configuration options support both simple and complex musical workflows while
maintaining real-time performance for up to 8 simultaneous channels.
*/

// Main module class - 8-channel polyphonic slew/glide processor with quantization
// Its pick of its panel's theme, panelTheme, which the widget shows and "Theme ▸" sets, is hi::ui::ThemePick's (Panel
// theme in docs/design.md).
struct PolyQuanta : Module, hi::ui::ThemePick {
    // The module's channels, one block on the panel each (Eight channels in docs/design.md), which size every
    // per-channel list below
    static constexpr int kChannels = 8;

    // A channel block's 16 knobs in its reading order (hi::dsp::ChannelKnob), which builds the block's rows and which a
    // MOD input's poly channels follow, channel k to knob k: the top row, STEP first so a mono cable moves the steps, the
    // slew row, then the vibrato's two rows.
    static constexpr int kBlockKnobs = hi::dsp::ChannelKnob::Count;

    // The params: each channel's 16 knobs together, in its block's reading order, channel by channel, so knob k of
    // channel c is BLOCK_PARAM + 16c + k (blockParam), as the panel reads (The panel's sections in docs/design.md)
    enum ParamId {
        ENUMS(BLOCK_PARAM, kChannels * kBlockKnobs),
        PARAMS_LEN
    };

    // The inputs, in the panel's order from the left: the IN strip, IN 1-8 then POLY IN, and the MOD strip, MOD 1-8
    // then MOD ALL (The panel's sections)
    enum InputId {
        ENUMS(CH_INPUT, kChannels),         // IN 1-8, each channel's own, played in place of POLY IN's voice (Eight channels)
        POLY_INPUT,                         // POLY IN, every channel without its own IN, from a poly cable, or a mono
                                            // cable on every channel
        // MOD 1-8, each adding CV to its channel's knobs, and MOD ALL to every channel's (MOD inputs)
        ENUMS(MOD_INPUT, kChannels),
        MOD_ALL_INPUT,
        INPUTS_LEN
    };

    // The outputs, in the panel's order from the left: the CHANGE strip, CHANGE 1-8 then CHANGES, and the OUT strip,
    // OUT 1-8 then POLY OUT (The panel's sections)
    enum OutputId {
        ENUMS(CHANGE_OUTPUT, kChannels),    // CHANGE 1-8, a gate at each of the channel's note changes
        CHANGES_OUTPUT,                     // CHANGES, CHANGE 1-8 on one cable
        ENUMS(CH_OUTPUT, kChannels),        // OUT 1-8, each channel on its own jack
        POLY_OUTPUT,                        // POLY OUT, every channel on one cable
        OUTPUTS_LEN
    };

    // No lights: each channel's display shows its output (Channels grouped on the panel in docs/design.md)
    enum LightId {
        LIGHTS_LEN
    };

    // Knob k of channel c's block, both counted from 0, and the channel and the knob, both counted from 0, of a block's
    // knob `id`.
    static int blockParam(int c, int k) { return BLOCK_PARAM + kBlockKnobs * c + k; }
    static int blockChannel(int id) { return (id - BLOCK_PARAM) / kBlockKnobs; }
    static int blockKnobOf(int id) { return (id - BLOCK_PARAM) % kBlockKnobs; }

    // Knob k of channel c's block: its param, the ChannelKnob its words' row is for, which the module check checks is
    // k, its label on the panel, its words in the MOD inputs' descriptions, and its words after the channel's name in
    // its own name (nameChannelControls), which for OCTAVE follow the tuning's period (PeriodShiftQuantity::nameWords).
    struct BlockKnob { int id; int knob; const char* label; const char* modWords; const char* nameWords; };
    static BlockKnob blockKnob(int c, int k) {
        typedef hi::dsp::ChannelKnob K;
        struct Words { int knob; const char* label; const char* modWords; const char* nameWords; };
        static const Words words[kBlockKnobs] = {
            {K::Step, "STEP", "step", "step"},
            {K::Octave, "OCTAVE", "octave", nullptr},
            {K::Strength, "STRENGTH", "strength", "quantize strength"},
            {K::Detune, "DETUNE", "detune", "detune"},
            {K::RiseTime, "TIME", "slew rise time", "slew rise time"},
            {K::RiseCurve, "CURVE", "slew rise curve", "slew rise curve"},
            {K::FallTime, "TIME", "slew fall time", "slew fall time"},
            {K::FallCurve, "CURVE", "slew fall curve", "slew fall curve"},
            {K::Rate, "RATE", "rate", "vibrato rate"},
            {K::Depth, "DEPTH", "depth", "vibrato depth"},
            {K::Offset, "OFFSET", "offset", "vibrato offset"},
            {K::Delay, "DELAY", "delay", "vibrato delay"},
            {K::Swell, "SWELL", "swell", "vibrato swell"},
            {K::Wave, "WAVE", "wave", "vibrato wave"},
            {K::Width, "WIDTH", "width", "vibrato width"},
            {K::Drift, "DRIFT", "drift", "vibrato drift"}};
        BlockKnob knob;
        knob.id = blockParam(c, k);
        knob.knob = words[k].knob;
        knob.label = words[k].label;
        knob.modWords = words[k].modWords;
        knob.nameWords = words[k].nameWords;
        return knob;
    }

    // The words a knob's "Apply to ▸" names its undo steps with, such as "slew rise time": its own name's words after
    // the channel's name (nameChannelControls).
    std::string knobWords(int c, int k) {
        const BlockKnob knob = blockKnob(c, k);
        return knob.nameWords ? knob.nameWords : static_cast<hi::ui::PeriodShiftQuantity*>(paramQuantities[(size_t)knob.id])->nameWords();
    }

    // ═══════════════════════════════════════════════════════════════════════════
    // DSP STATE VARIABLES - Runtime processing state for audio computation
    // ═══════════════════════════════════════════════════════════════════════════

    // The per-sample chain: slews, latches, strum, the vibrato, the width and its fade, and each channel's chain value
    // and last output, in core (src/core/QuantaEngine.hpp)
    hi::dsp::QuantaEngine engine{rack::random::uniform, kChannels};
    // The engine's per-call structs, kept here so their defaults are set once, not on every sample, which costs a few
    // percent of process() (measured), and the jacks that route each channel's input (src/core/ChannelInputs.hpp).
    // Each knob's ring reads its CV from engineIn on the UI thread each frame, without synchronisation, as Rack's
    // Light's value is read.
    hi::dsp::QuantaEngine::Inputs engineIn;
    hi::dsp::QuantaEngine::Outputs engineOut;
    hi::dsp::ChannelJacks jacks;
    // Each channel's CHANGE gate, held for its gate length (src/core/Gate.hpp)
    hi::dsp::Gate changeGates[kChannels];

    // ═══════════════════════════════════════════════════════════════════════════
    // SETTINGS - Every setting a patch saves, in core (src/core/QuantaSettings.hpp and TuningModel.hpp)
    // ═══════════════════════════════════════════════════════════════════════════

    // The quantizer, strum, output, and each channel's settings. The menus write them on the UI thread while
    // process() reads them.
    hi::dsp::QuantaSettings settings;
    // The tuning, root and scale: every writer publishes the quantizer's table, which process() acquires once per
    // call, and the menus read the newest.
    hi::dsp::TuningModel tuning;
    // Each channel's name, which its display shows and its name field writes, and its jacks and knobs are named after
    // (Channel names in docs/design.md). UI thread only: process() never reads them.
    hi::dsp::ChannelNames names;
    // The preset picked, which the PRESET box shows, with the fingerprint of what the module held of it just after its
    // recall or save, which marks it changed once the module differs (Presets of its own in docs/design.md). UI thread
    // only.
    hi::dsp::PresetPick preset;
    // The global display colors, the display color, which lights the global strip's display, and "Channels ▸" and
    // "CV ▸", and each channel's picks of its color, which lights its display, its name and readout, and its knobs'
    // setting arcs, and its CV color, which lights its knobs' CV arcs (Lit displays in docs/design.md), whose Match
    // theme follows the module's own panel theme. UI thread only: process() never reads them.
    hi::ui::DisplayColors displayColors{kChannels, this};
    // The units each channel's readout shows its output in, "Output units ▸"'s pick, Hertz in a new module (Output units
    // in docs/design.md). UI thread only: process() never reads it.
    hi::ui::OutputUnits outputUnits = hi::ui::OutputUnits::Hertz;

    // Names each channel's knobs and jacks after the channel (Channel names in docs/design.md): every knob of its block
    // its name and then the knob's words, such as "CHANNEL 1 step" and "CHANNEL 1 period shift" in a tuning whose
    // period isn't an octave (knobWords), and its IN and OUT "CHANNEL 1 V/oct", MOD "CHANNEL 1 mod" and CHANGE
    // "CHANNEL 1 change", to which Rack adds " input" or " output" (PortInfo::getFullName). Rack's MIDI-Map shows a
    // mapped knob's ParamQuantity::name, not its label (MIDIMapChoice::getParamName in
    // https://raw.githubusercontent.com/VCVRack/Rack/v2.6.6/src/core/MIDIMap.cpp), so every name is written here, at a
    // rename, a load, which an undo is, Initialize and a change of the tuning's period. UI thread only.
    void nameChannelControls() {
        for (int c = 0; c < kChannels; ++c) {
            const std::string& name = names.names[c];
            for (int k = 0; k < kBlockKnobs; ++k) paramQuantities[(size_t)blockParam(c, k)]->name = name + " " + knobWords(c, k);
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

    // Initialize for channel c alone, counted from 0, from its display's menu (Initialize in docs/design.md): its
    // settings and its two color picks as a new module has them, every knob in its block to its default, and its name
    // back to its default. Its settings come before its knobs, as onReset's do, since a DEPTH knob's default follows
    // its channel's Depth in steps.
    void initializeChannel(int c) {
        settings.channels[c] = hi::dsp::ChannelSettings();
        const hi::ui::DisplayColors fresh(kChannels);
        displayColors.colors[c] = fresh.colors[c];
        displayColors.cvColors[c] = fresh.cvColors[c];
        for (int k = 0; k < kBlockKnobs; ++k) paramQuantities[(size_t)blockParam(c, k)]->reset();
        renameChannel(c, hi::dsp::defaultChannelName(c));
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
    // MODULE CONSTRUCTOR - Parameter configuration and initialization
    // ═══════════════════════════════════════════════════════════════════════════
    //
    // This constructor performs comprehensive module initialization, setting up all VCV Rack 
    // parameters, custom parameter quantities, I/O ports, and internal state management.
    // It establishes the foundation for the module's polyphonic processing capabilities
    // and advanced quantization features.
    //
    // ┌─ PER-CHANNEL KNOBS ─────────────────────────────────────────────────────────────────────────────┐
    // │ • Each channel's 16 knobs, each with its range, and its default from hi::dsp::ChannelKnob, so a │
    // │   new module plays as an engine nobody sets up does                                            │
    // │ • STEP: ±1 period with StepOffsetQuantity, read and played as the tuning's nearest whole step   │
    // │ • OCTAVE: whole periods, -5 to +5, with PeriodShiftQuantity                                     │
    // │ • RISE TIME and FALL TIME: 0, then exponential 0.1ms-10s, with SlewTimeQuantity, each reading   │
    // │   its own direction's Constant time                                                             │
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
    // │ • StepOffsetQuantity: the tuning's whole steps a STEP knob plays                                │
    // │ • SlewTimeQuantity: an octave's slew time (0, then exponential 0.1ms-10s), in ms/oct or s/oct,  │
    // │   or with its direction's Constant time on the time every move takes, in ms or s                │
    // └─────────────────────────────────────────────────────────────────────────────────────────────────┘
    //
    
    // Constructor - Initialize module with all parameters, inputs and outputs
    PolyQuanta() {
        // Configure VCV Rack module with total counts of each component type
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
        // A tuning change that moves the period renames the OCTAVE knobs, whose names follow the period's word
        // (nameChannelControls). The STEP knobs, in periods, keep their shares of it as they are (Offsets in steps in
        // docs/design.md).
        tuning.onPeriodChange = [this]{ nameChannelControls(); };

        // Each channel's 16 knobs, each named after its channel by nameChannelControls below, with the ends a MOD
        // input's CV stops at, the defaults an engine nobody sets up plays, and the snap of OCTAVE and WAVE, which play
        // their nearest place (hi::dsp::ChannelKnob)
        typedef hi::dsp::ChannelKnob K;
        for (int c = 0; c < kChannels; ++c) {
            auto id = [c](int k) { return blockParam(c, k); };
            auto low = [](int k) { return K::minValue(k); };
            auto high = [](int k) { return K::maxValue(k); };
            auto def = [](int k) { return K::defaultValue(k); };
            // STEP: one period either way, played and read as the tuning's nearest whole step (Offsets in steps)
            configParam<hi::ui::StepOffsetQuantity>(id(K::Step), low(K::Step), high(K::Step), def(K::Step), "", "")->tuning = &tuning;
            // OCTAVE: whole periods, its label and unit following the tuning's period (Period shift)
            configParam<hi::ui::PeriodShiftQuantity>(id(K::Octave), low(K::Octave), high(K::Octave), def(K::Octave))->tuning = &tuning;
            configParam(id(K::Strength), low(K::Strength), high(K::Strength), def(K::Strength), "", "%", 0.f, 100.f);
            configParam(id(K::Detune), low(K::Detune), high(K::Detune), def(K::Detune), "", "¢");
            // The slew row: each direction's time, read plainly with its own Constant time on, and its curve
            configParam<hi::ui::SlewTimeQuantity>(id(K::RiseTime), low(K::RiseTime), high(K::RiseTime), def(K::RiseTime), "")->constantTime =
                &settings.channels[c].constantTime[hi::dsp::kRise];
            configParam(id(K::RiseCurve), low(K::RiseCurve), high(K::RiseCurve), def(K::RiseCurve), "");
            configParam<hi::ui::SlewTimeQuantity>(id(K::FallTime), low(K::FallTime), high(K::FallTime), def(K::FallTime), "")->constantTime =
                &settings.channels[c].constantTime[hi::dsp::kFall];
            configParam(id(K::FallCurve), low(K::FallCurve), high(K::FallCurve), def(K::FallCurve), "");
            // RATE: its turn, off at 0 and in Hz on its log taper (Vibrato)
            configParam<hi::ui::RateQuantity>(id(K::Rate), low(K::Rate), high(K::Rate), def(K::Rate), "", " Hz");
            // DEPTH: its turn, in cents on its taper or in the tuning's steps (Vibrato)
            configParam<hi::ui::DepthQuantity>(id(K::Depth), low(K::Depth), high(K::Depth), def(K::Depth), "")->inSteps =
                &settings.channels[c].depthInSteps;
            configParam(id(K::Offset), low(K::Offset), high(K::Offset), def(K::Offset), "");
            configParam<hi::ui::TimeQuantity>(id(K::Delay), low(K::Delay), high(K::Delay), def(K::Delay), "");
            configParam<hi::ui::TimeQuantity>(id(K::Swell), low(K::Swell), high(K::Swell), def(K::Swell), "");
            configSwitch(id(K::Wave), low(K::Wave), high(K::Wave), def(K::Wave), "", {"Sine", "Triangle", "Square"});
            configParam(id(K::Width), low(K::Width), high(K::Width), def(K::Width), "", "%", 0.f, 100.f);
            configParam(id(K::Drift), low(K::Drift), high(K::Drift), def(K::Drift), "", "%", 0.f, 100.f);
            for (int k = 0; k < kBlockKnobs; ++k) paramQuantities[(size_t)id(k)]->snapEnabled = K::snaps(k);
        }

        // ═══════════════════════════════════════════════════════════════════════════
        // INPUT/OUTPUT PORT CONFIGURATION - Audio signal routing
        // ═══════════════════════════════════════════════════════════════════════════
        
        // Configure polyphonic input and output ports with descriptive hover text
        // POLY IN and POLY OUT are named "POLY V/oct", as the channels' IN and OUT are "CHANNEL 1 V/oct", since Rack adds
        // " input" or " output" (PortInfo::getFullName), which "POLY IN" would repeat (Channel names in docs/design.md),
        // and each is explained in its description
        configInput(POLY_INPUT, "POLY V/oct")->description = "Every channel without its own IN, from a poly cable, or a mono cable on every channel";
        configOutput(POLY_OUTPUT, "POLY V/oct")->description = "Every channel playing, on one cable";

        // Rack's bypass passes POLY IN straight to POLY OUT, and each IN to its OUT below
        configBypass(POLY_INPUT, POLY_OUTPUT);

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
                string::f("Adds to channel %d's knobs, 10 V a knob's full travel, one poly channel each: %s", c + 1, order.c_str());
            configOutput(CHANGE_OUTPUT + c)->description =
                string::f("A gate each time channel %d's note changes, as long as its display menu's Change gate Length", c + 1);
        }
        // Every channel's knobs and jacks named after it
        nameChannelControls();
        configInput(MOD_ALL_INPUT, "MOD ALL")->description =
            string::f("Adds to every channel's knobs, with each channel's own MOD, one poly channel each: %s", order.c_str());
        configOutput(CHANGES_OUTPUT, "CHANGES")->description = "CHANGE 1-8 on one cable";
    }

    // ═══════════════════════════════════════════════════════════════════════════════════════════════════
    // JSON Persistence: dataToJson() and dataFromJson() - Save and Restore the Settings
    // ═══════════════════════════════════════════════════════════════════════════════════════════════════
    // Every setting a patch holds, the channels' names and color picks, the preset picked, the panel's theme, the global
    // display colors and the readouts' units, through the core's SettingsJson, which names each key.
    json_t* dataToJson() override {
        json_t* rootJ = json_object();
        hi::dsp::settingsToJson(rootJ, settings, kChannels);
        hi::dsp::channelNamesToJson(rootJ, names, kChannels);
        hi::dsp::channelColorsToJson(rootJ, displayColors, kChannels);
        hi::dsp::tuningToJson(rootJ, tuning.settings());
        hi::dsp::presetToJson(rootJ, preset);
        hi::dsp::panelThemeToJson(rootJ, panelTheme);
        hi::dsp::displayColorsToJson(rootJ, displayColors.global);
        hi::dsp::outputUnitsToJson(rootJ, outputUnits);
        return rootJ;
    }

    // Loads every setting, name and the preset picked from the patch, a key it lacks keeping its default (Old patches
    // in docs/design.md), so a preset the PRESET box saved, which holds no pick, leaves none picked wherever it's loaded,
    // while one Rack's own Preset menu saved, a default preset or a duplicate brings back the pick it holds (Presets of
    // its own). The panel's theme, the global display colors and the readouts' units load into the module's own, so a
    // preset the PRESET box saved, which holds none of them, keeps the module's.
    void dataFromJson(json_t* rootJ) override {
        hi::dsp::QuantaSettings loaded;
        hi::dsp::settingsFromJson(rootJ, loaded, kChannels);
        settings = loaded;
        hi::dsp::ChannelNames loadedNames;
        hi::dsp::channelNamesFromJson(rootJ, loadedNames, kChannels);
        names = loadedNames;
        hi::ui::DisplayColors loadedColors(kChannels);
        loadedColors.global = displayColors.global;
        hi::dsp::channelColorsFromJson(rootJ, loadedColors, kChannels);
        hi::dsp::displayColorsFromJson(rootJ, loadedColors.global);
        displayColors.takePicks(loadedColors);
        hi::dsp::PresetPick loadedPick;
        hi::dsp::presetFromJson(rootJ, loadedPick);
        preset = loadedPick;
        hi::dsp::panelThemeFromJson(rootJ, panelTheme);
        hi::dsp::outputUnitsFromJson(rootJ, outputUnits);
        hi::dsp::TuningSettings loadedTuning;
        hi::dsp::tuningFromJson(rootJ, loadedTuning);
        tuning.load(loadedTuning);                  // publishes its table if it differs, which resets the latches
        nameChannelControls();                      // after the tuning, whose period OCTAVE's name follows
    }

    // ═══════════════════════════════════════════════════════════════════════════════════════════════════
    // Module Lifecycle: onReset(const ResetEvent&) - Initialize
    // ═══════════════════════════════════════════════════════════════════════════════════════════════════
    // Rack's Initialize returns the module to a new module's state (Initialize in docs/design.md): every setting the
    // patch holds, the names, the global display colors and the channels' picks, no preset picked, the panel's theme on
    // Default, the readouts' units on Hertz and the tuning, root and scale as a new module has them, then every knob,
    // which Module::onReset resets, then the outputs, the latches, strum's delays and the vibrato, and the CHANGE
    // gates. The settings come before the knobs, since a DEPTH knob's default follows its channel's Depth in
    // steps.
    void onReset(const ResetEvent& e) override {
        settings = hi::dsp::QuantaSettings();
        names = hi::dsp::ChannelNames();
        displayColors.takePicks(hi::ui::DisplayColors(kChannels));
        preset = hi::dsp::PresetPick();
        panelTheme = hi::ui::Theme();
        outputUnits = hi::ui::OutputUnits::Hertz;
        tuning.load(hi::dsp::TuningSettings());                         // publishes a new module's table if it differs
        Module::onReset(e);                                             // every knob to its default
        engine.initialize();                                            // Outputs, strum, the latches and the vibrato
        for (hi::dsp::Gate& gate : changeGates) gate.reset();           // A gate in progress ends
        nameChannelControls();                                          // after the tuning, whose period OCTAVE's name follows
    }

    // ═══════════════════════════════════════════════════════════════════════════════════════════════════
    // Module Lifecycle: onRandomize(const RandomizeEvent&) - Randomize
    // ═══════════════════════════════════════════════════════════════════════════════════════════════════
    // Rack's Randomize (Rack's Randomize on PolyQuanta in docs/design.md): every knob a fresh value, as Rack's default
    // does, then a random tuning from TUNING's arrows' list, then a random root and named scale of that tuning
    // (hi::music::randomizeStrip). Rack runs it on the UI thread under the engine's lock, and records the module's JSON
    // before and after it, so Undo puts everything back.
    void onRandomize(const RandomizeEvent& e) override {
        Module::onRandomize(e);
        hi::music::randomizeStrip(tuning, rack::random::uniform);
    }

    // ═══════════════════════════════════════════════════════════════════════════════════════════════════
    // Audio/DSP: process()
    // ═══════════════════════════════════════════════════════════════════════════════════════════════════
    // MOD input `port`'s CV for each knob of a block, added to `add`'s and written to `cv`: its poly channel k for knob
    // k, and 0 V for a knob past its channels, a knob it has no channel for.
    static void readMod(rack::engine::Input& port, const float* add, float* cv) {
        const int n = port.getChannels();
        const float* volts = port.getVoltages();    // all 16 channels, each read only below the count
        for (int k = 0; k < kBlockKnobs; ++k) cv[k] = (k < n ? volts[k] : 0.f) + add[k];
    }

    // Reads the ports and knobs, runs the per-sample chain in core (hi::dsp::QuantaEngine, which
    // src/core/QuantaEngine.hpp describes), and writes the outputs. It allocates nothing and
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
        for (int c = 0; c < kChannels; ++c)
            for (int k = 0; k < kBlockKnobs; ++k) in.knob[c][k] = params[(size_t)blockParam(c, k)].getValue();
        // Each channel's CV, its own MOD's added to MOD ALL's, poly channel k to knob k, a knob past the cable's
        // channels unmoved, so a mono cable moves only STEP, rather than every knob as Rack's getPolyVoltage would give
        // it (MOD inputs), read only while one of them is patched, as the engine adds it only then. Adding MOD ALL's
        // here leaves the engine with no MOD ALL of its own, so another module can run it as it is
        bool modPatched = inputs[MOD_ALL_INPUT].isConnected();
        for (int c = 0; c < kChannels; ++c) modPatched = modPatched || inputs[MOD_INPUT + c].isConnected();
        in.knobCvPatched = modPatched;
        if (modPatched) {
            static const float none[kBlockKnobs] = {};
            float all[kBlockKnobs];
            readMod(inputs[MOD_ALL_INPUT], none, all);
            for (int c = 0; c < kChannels; ++c) readMod(inputs[MOD_INPUT + c], all, in.knobCv[c]);
        }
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
        // CHANGE 1-8 and CHANGES' 8 channels: a gate its channel's length long at each of a playing channel's note
        // changes, and 0 V for the others, a channel the fade-out drops included, whose gate ends at once as its OUT
        // does (Change gates in docs/design.md)
        rack::engine::Output& changes = outputs[CHANGES_OUTPUT];
        changes.setChannels(kChannels);
        for (int c = 0; c < kChannels; ++c) {
            hi::dsp::Gate& gate = changeGates[c];
            if (c >= out.playing) gate.reset();
            else if (out.noteChanged[c]) gate.fire();
            const float v = gate.process(args.sampleTime, settings.channels[c].changeGateSec) ? hi::dsp::kGateVolts : 0.f;
            outputs[CHANGE_OUTPUT + c].setVoltage(v);
            changes.setVoltage(v, c);
        }
    }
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

// Shows why a preset's recall or save failed in a warning dialog, as Rack shows its own load errors. The module harness
// swaps it for one that keeps the words, since a dialog opens a window.
static hi::ui::ShowFailure showPresetFailure = [](const std::string& failure) {
    osdialog_message(OSDIALOG_WARNING, OSDIALOG_OK, failure.c_str());
};

// The PRESET menu's "Save as…" (Presets of its own in docs/design.md): the system's save dialog, from the Rack SDK's
// osdialog as Rack's own Save as is, with Rack's preset filter, opening where hi::ui::saveAsStart says, and saving to
// hi::ui::presetSavePath of the path picked. The file is then written and picked through `record`, as the menu's undo
// step, or why it failed shows in a warning dialog. The dialog asks before replacing a file, and its wait is no part of
// the step.
static void savePresetFromDialog(PolyQuanta* m, const hi::ui::menu::RecordStep& record) {
    const hi::ui::SaveAsStart start = hi::ui::saveAsStart(m, m->preset);
    osdialog_filters* filters = osdialog_filters_parse("VCV Rack module preset (.vcvm):vcvm");
    char* chosen = osdialog_file(OSDIALOG_SAVE, start.folder.c_str(), start.name.c_str(), filters);
    osdialog_filters_free(filters);
    if (!chosen) return;           // cancelled
    const std::string path = hi::ui::presetSavePath(chosen);
    std::free(chosen);
    std::string failure;
    record([m, &path, &failure]{ failure = hi::ui::savePreset(m, m->preset, path); });
    if (!failure.empty()) showPresetFailure(failure);
}

// Each knob's own menu items, after Rack's (Channel menu sections in docs/design.md): its "Apply to ▸", which gives its
// value alone to the channels picked, DEPTH's with its mode, in a TIME knob's menu its direction's slew options, and in
// DEPTH's its Depth in steps and Steps stay in scale (Vibrato). Each change is one undo
// step (Menu changes undo in docs/design.md). Copying a channel is its display's (appendChannelDisplayMenu).
// A free function, so the module harness can build any knob's menu and drive its items without a window.
static void appendKnobMenu(rack::ui::Menu* menu, PolyQuanta* m, int paramId) {
    typedef hi::dsp::ChannelKnob K;
    const int c = PolyQuanta::blockChannel(paramId);
    const int k = PolyQuanta::blockKnobOf(paramId);
    if (paramId < PolyQuanta::BLOCK_PARAM || c >= PolyQuanta::kChannels) return;
    hi::ui::menu::ModuleScope owner(m);                               // Every item reads and changes the module
    hi::dsp::QuantaSettings& s = m->settings;
    const int count = PolyQuanta::kChannels;
    menu->addChild(new rack::ui::MenuSeparator);
    const std::function<void(int)> giveKnob = [m, c, k](int other){
        m->params[(size_t)PolyQuanta::blockParam(other, k)].setValue(m->params[(size_t)PolyQuanta::blockParam(c, k)].getValue());
    };
    menu->addChild(k == K::Depth ? hi::ui::createDepthApplyToItem(m->knobWords(c, k), s.channels, count, c, giveKnob)
                                 : hi::ui::createKnobApplyToItem(m->knobWords(c, k), count, c, giveKnob));
    if (k == K::Depth) hi::ui::appendDepthItems(menu, s.channels, c, [m, c](bool toSteps){
        rack::engine::Param& depth = m->params[(size_t)PolyQuanta::blockParam(c, K::Depth)];
        depth.setValue(hi::dsp::depthTurnSwitched(depth.getValue(), toSteps, hi::dsp::averageStepCents(m->tuning.latest())));
    });
    if (k == K::RiseTime) hi::ui::appendSlewOptionItems(menu, s.channels, count, c, hi::dsp::kRise, s.quantizer);
    if (k == K::FallTime) hi::ui::appendSlewOptionItems(menu, s.channels, count, c, hi::dsp::kFall, s.quantizer);
}

// Channel `c`'s display's menu, which a right click anywhere on the display opens, `field` being its name's text field
// (Copy a channel in docs/design.md):
// Rack's own text items, Cut, Copy, Paste and Select all, as Rack's text fields offer them, then, given module `m`,
// "Color ▸", the channel's color, which lights its name, readout and knobs' setting arcs, and "CV color ▸", which
// lights its knobs' CV arcs, each Match global or a color, and the CV color also Match channel (Lit displays), the
// channel's Change gate section, its gate length's slider and "Apply to ▸" (Change gates), "Copy settings to ▸", which
// gives the channel's every setting, both its color picks and every knob in its block, but not its name, to the
// channels picked, as one undo step, and last "Initialize", which gives the channel what the module's Initialize gives
// it, its name included, as one undo step (PolyQuanta::initializeChannel).
// Each text item selects the name's field first, as Rack's do after acting, so a Cut or a Paste changes the name within
// the field's own rename step, as typing does (NameField), and once the module is gone, with its field, it does
// nothing. A free function, so the module harness builds it without a window.
static void appendChannelDisplayMenu(rack::ui::Menu* menu, PolyQuanta* m, int c, rack::ui::TextField* field) {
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
    hi::ui::menu::ModuleScope scope(m);                               // The colors, the gate's items and the copy read and change the module
    menu->addChild(new rack::ui::MenuSeparator);
    menu->addChild(hi::ui::createColorPickItem("Color", &m->displayColors.colors[c], hi::ui::kChannelColorPicks));
    menu->addChild(hi::ui::createColorPickItem("CV color", &m->displayColors.cvColors[c], hi::ui::kChannelCvPicks));
    hi::ui::appendChangeGateItems(menu, m->settings.channels, PolyQuanta::kChannels, c);
    menu->addChild(new rack::ui::MenuSeparator);
    menu->addChild(hi::ui::createCopySettingsItem(m->settings, m->displayColors, PolyQuanta::kChannels, c, [m](int from, int to){
        for (int k = 0; k < PolyQuanta::kBlockKnobs; ++k)
            m->params[(size_t)PolyQuanta::blockParam(to, k)].setValue(m->params[(size_t)PolyQuanta::blockParam(from, k)].getValue());
    }));
    menu->addChild(hi::ui::menu::createItem("Initialize", "", [m, c]{ m->initializeChannel(c); })->withStepName("Initialize channel"));
}

// The global strip's boxes, in its order from the left: the preset, the tuning, the root and the scale (Global strip in
// docs/design.md).
enum GlobalStripBox { kPresetBox, kTuningBox, kRootBox, kScaleBox, kGlobalStripBoxes };

// The item whose submenu global strip box `box` opens, and for the tuning, root and scale whose value it shows: `m`'s
// Preset item, its "Save as…" through the module's save dialog, or nullptr without a module, or the Tuning, Root or
// Scale item, built on `tuning`, the module's, its Tuning menu's import through `m`'s file dialog, or none without a
// module. A free function, so the module harness builds what each box shows and opens.
static hi::ui::menu::StayOpenItem* globalStripItem(int box, hi::dsp::TuningModel& tuning, PolyQuanta* m) {
    switch (box) {
        case kPresetBox:
            if (!m) return nullptr;
            return hi::ui::createPresetItem(m, m->preset, showPresetFailure,
                                            [m](const hi::ui::menu::RecordStep& record){ savePresetFromDialog(m, record); });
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
// The panel is a plain background in its theme, its color in Light or black in Dark (hi::ui::layout::ThemedPanel),
// under dark sections and labels drawn in code (Layout modules instead of sketches in CLAUDE.md): the title between the top screws
// and the maker's marks along the foot, from SVGs in res/; IN 1-8 and POLY IN down the left edge with MOD 1-8 and MOD
// ALL beside them, and OUT 1-8 and POLY OUT down the right with CHANGE 1-8 and CHANGES beside them, on the silkscreen
// color, so their cables hang clear of the knobs; the global strip's display along the top, its preset, tuning, root and
// scale boxes each between arrows; and PolyQuanta's 8 channel blocks in 4 columns of 2 rows, each topped by its
// channel's display and each knob in its ring (The panel's sections, Title
// between the screws, Global strip, Channels grouped on the panel, Knob rings, Eight channels and Maker's marks in
// docs/design.md), inside a margin of the background down each side (Side margins). Every position is one of the mm
// constants below.
namespace pqlayout {
    const int kWidthHp = 50;                                      // 50 HP (The panel's sections)
    const float kWidth = (float)kWidthHp * hi::ui::layout::kHpMM;
    const float kMargin = 1.f;                                    // between frames, and the side margin to the frames
    // The panel's side edges to the outer frames: the shared side margin, 1 HP, then kMargin, so each frame sits 1 HP and
    // 1 mm in (Side margins)
    const float kEdge = hi::ui::layout::kSideMarginMM + kMargin;
    // A frame's edge to what it holds, and a channel display's top and foot to its text's box
    const float kPad = 0.8f;
    const float kBandInset = hi::ui::layout::kScrewMM + 0.5f;     // the sections clear the screws above and below them
    const float kLabelPx = 7.f;                                   // a control's label
    const float kDisplayTextPx = 9.f;                                  // a channel display's name and readout
    const float kLabelGap = 0.4f;                                 // a control's edge to its label
    // A block's least gaps between its rows, which each block widens by the same amount to fill its height
    const float kDisplayGap = 0.8f;                                // a channel's display to its first knobs' rings
    const float kRowGap = 0.8f;                                   // the vibrato's first row's labels to its second's rings
    const float kBoxPadX = 0.6f, kBoxPadY = 0.4f;                 // a strip box's text from its arrows, and a text's box
                                                                  // above and below it
    // A channel display's height, from its block's top: kPad, then its text's box, a 9 px text's height and kBoxPadY
    // above and below it
    const float kDisplayH = kPad + hi::ui::layout::textHeightMM(kDisplayTextPx) + 2.f * kBoxPadY;
    // The panel's display margin, a channel display's (hi::ui::layout::displayMarginMM): the gap from the inside of its
    // border to its text's capitals, which its name and readout keep from its sides and the global strip's outer
    // arrows from the strip's ends (Lit displays in docs/design.md)
    const float kDisplayMargin = hi::ui::layout::displayMarginMM(kDisplayH, kDisplayTextPx);
    const float kDividerGap = 0.6f;                               // a block's divider row to the knob rows around it, and
                                                                  // a divider's line to its labels, the labels' clearance
    const float kDividerLineMM = 0.3f;                            // a divider's thickness
    // The title, "PolyQuanta: Expressive Polyphonic Quantizer", centred between the top screws, and the maker's marks,
    // the HI logo, the wordmark and the smiley, one row centred along the panel's foot (Title between the screws and
    // Maker's marks in docs/design.md). Each is an SVG in res/ with the size its width and height give it, whose
    // proportions its box keeps, filling the strip above or below the sections, kBandInset, but for kArtGap above and
    // below, the labels' clearance from the sections, and the marks are kMarkGap apart. The title and the wordmark are
    // Righteous's outlines, made by helpers/outline_text.py at one height, so they draw at one font size. All but the
    // logo, which keeps its own colours, print in the silkscreen paint over their band (Panel theme, Rainbow theme).
    struct PanelArt { const char* file; float widthMM, heightMM; int colors; };
    const PanelArt kTitleArt = {"res/PolyQuantaTitle.svg", 94.92326f, 4.38f, hi::ui::layout::kArtTitle};
    const char* const kWordmarkFile = "res/wordmark.svg";
    const char* const kSmileyFile = "res/smiley.svg";
    const PanelArt kMarks[] = {{"res/logo.svg", 19.715321f, 22.687681f, hi::ui::layout::kArtLogo},
                               {kWordmarkFile, 38.57409f, 4.38f, hi::ui::layout::kArtMarks},
                               {kSmileyFile, 6.60985f, 5.255f, hi::ui::layout::kArtMarks}};
    const float kArtGap = kDividerGap;
    const float kMarkGap = 1.3f;
    // The global strip's boxes, at 8 px, parts of one display (Global strip in docs/design.md), each with its ◀ and ▶
    // inside it at its ends: TUNING, ROOT and SCALE each as wide as the widest value it can show, as Share Tech Mono
    // draws it, with its arrows, and PRESET as wide as the display leaves, the boxes a small gap apart. A longer value,
    // such as a long preset's name or an imported tuning's description, is cut short with "…" (hi::ui::layout::MenuBox).
    const float kStripPx = 8.f;
    const char* const kPresetPrompt = "SELECT PRESET";               // the preset box's text until a preset is picked
    const char* const kTuningWidest = "Fibonacci 5-tone (166.62¢)";  // the widest tuning's value, a non-octave preset's
    const char* const kRootWidest = "A#4 +46.30¢";                   // a non-octave tuning's root, with its octave
    // A 5L 2s mode's MOS label in a three-digit EDO, with Mixolydian, wider than any named scale (MOS detection)
    const char* const kScaleWidest = "MOS 7 · gen 59\\100 · 5L 2s · 4|2 Mixolydian";
    const float kArrowW = 1.8f, kArrowH = 2.4f;                   // the ◀ and ▶ in each box
    const float kStripBoxH = hi::ui::layout::textHeightMM(kStripPx) + 2.f * kBoxPadY;
    const float kArrowInset = (kStripBoxH - kArrowH) * 0.5f;      // a box's end to its arrow
    const float kStripPadX = kArrowInset + kArrowW + kBoxPadX;    // a box's end to its text: its arrow, then the padding
    const float kStripBoxGap = 1.2f;                              // one box to the next
    const float kStripDividerGap = hi::ui::layout::pxToMM(2.f);   // a lit divider's ends to the inside of the border
    // The display's ends to its first and last boxes' ends, so the arrows at its ends sit kDisplayMargin in from the
    // inside of its border
    const float kStripEndInset = hi::ui::layout::kOutlineMM * 0.5f + kDisplayMargin - kArrowInset;
    // The widest readout, -10 V, the readout's limit, in cents from C4 at A4 = 440 Hz, as wide as the widest cents on any
    // reference, "-12999.39¢" from A4 at 466 Hz, and as 10 V's "267.90 kHz" in Hertz, since Share Tech Mono draws every
    // glyph they show at one width (Output units in docs/design.md)
    const char* const kReadoutWidest = "-12000.00¢";
    // The widest name, hi::dsp::kChannelNameLength characters, which Share Tech Mono draws at one width
    const std::string kNameWidest(hi::dsp::kChannelNameLength, 'W');
    // The four strips of jacks, from the left, IN, MOD, CHANGE and OUT: each one's kind, its channels' first jack and
    // its poly jack, and their labels, a channel's jack's the strip's word and its number, such as "IN 3", and the poly
    // jack's its own (The panel's sections)
    struct JackStrip { hi::ui::layout::Kind kind; int first, poly; const char* name; const char* polyName; };
    const JackStrip kJackStrips[] = {
        {hi::ui::layout::Kind::Input, PolyQuanta::CH_INPUT, PolyQuanta::POLY_INPUT, "IN ", "POLY IN"},
        {hi::ui::layout::Kind::Input, PolyQuanta::MOD_INPUT, PolyQuanta::MOD_ALL_INPUT, "MOD ", "MOD ALL"},
        {hi::ui::layout::Kind::Output, PolyQuanta::CHANGE_OUTPUT, PolyQuanta::CHANGES_OUTPUT, "CHANGE ", "CHANGES"},
        {hi::ui::layout::Kind::Output, PolyQuanta::CH_OUTPUT, PolyQuanta::POLY_OUTPUT, "OUT ", "POLY OUT"}};
    const int kJackStripCount = 4;
    static_assert(sizeof(kJackStrips) / sizeof(kJackStrips[0]) == kJackStripCount, "the panel has four strips of jacks");
    // The label input or output `id`, by `kind`, shows on the panel, such as "IN 3" or "POLY OUT", or "" for none
    static std::string jackLabel(hi::ui::layout::Kind kind, int id) {
        for (const JackStrip& strip : kJackStrips) {
            if (strip.kind != kind) continue;
            if (id == strip.poly) return strip.polyName;
            if (id >= strip.first && id < strip.first + PolyQuanta::kChannels) return strip.name + std::to_string(id - strip.first + 1);
        }
        return std::string();
    }
}

// PolyQuanta's panel layout (hi::ui::layout): the screws, the title and the maker's marks, every control, knob ring,
// display, with its name and readout or its strip boxes and arrows, the panel shows, and each label, divider and
// section. Every gap between
// two sections is kMargin, as the blocks have side by side, so the two block rows fill the height the strip leaves,
// each block's extra height spread evenly over the gaps between its rows, and the outer sections sit kEdge in from the
// side edges (The panel's sections and Side margins in docs/design.md). A free function, so the module harness checks
// its geometry without a window.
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
    // A label in capitals at `px`, centred on x, its top at `top`, in frame `fr`, or on the panel's background at -1,
    // taking the band of the control it names, `control`, if any (bandPlace)
    auto label = [&t, &add](const std::string& text, float px, float x, float top, int fr, int control = -1) {
        const float w = textWidthMM(text, px), h = textHeightMM(px);
        const int i = add(Kind::Label, -1, x, top + h * 0.5f, w, h, fr);
        t[(size_t)i].text = text;
        t[(size_t)i].textPx = px;
        t[(size_t)i].matches = control;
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
            label(k.label, kLabelPx, knob.x, knob.y + kTrimpotMM * 0.5f + kLabelGap, fr, (int)t.size() - 1);
        }
    };

    // The screws, by the shared rule for a panel's width, four at 50 HP, each 1 HP in from the side edges (Panel screws
    // in docs/design.md), as the panel places them standing alone, for the export and the harness's checks: the panel
    // itself places them, joined with those of its set (hi::ui::layout::ThemedPanel)
    const float H = kPanelHeightMM, W = kWidth;
    for (const Item& screw : screwItems(hi::ui::screwPlaces(kWidthHp))) t.push_back(screw);

    // A piece of art's width, filling a strip but for kArtGap above and below, and the art itself, its left at `left`
    // in the strip whose top is `stripTop`
    auto artWidth = [](const PanelArt& art) { return (kBandInset - 2.f * kArtGap) * art.widthMM / art.heightMM; };
    auto addArt = [&t, &add, &artWidth](const PanelArt& art, float left, float stripTop) {
        const float w = artWidth(art);
        const int i = add(Kind::Art, art.colors, left + w * 0.5f, stripTop + kBandInset * 0.5f, w, kBandInset - 2.f * kArtGap, -1);
        t[(size_t)i].text = art.file;
        return i;
    };
    // The title, centred on the panel's width, between the top screws, in the strip above the sections
    addArt(kTitleArt, (W - artWidth(kTitleArt)) * 0.5f, 0.f);
    // The maker's marks, one row centred on the panel's width, in the strip below the sections
    float rowW = -kMarkGap;
    for (const PanelArt& art : kMarks) rowW += artWidth(art) + kMarkGap;
    float markLeft = (W - rowW) * 0.5f;
    // The smiley takes the maker's name's band, as one mark with it (Rainbow theme in docs/design.md)
    int name = -1;
    for (const PanelArt& art : kMarks) {
        const int i = addArt(art, markLeft, H - kBandInset);
        if (art.file == kSmileyFile) t[(size_t)i].matches = name;
        if (art.file == kWordmarkFile) name = i;
        markLeft += artWidth(art) + kMarkGap;
    }

    // The heights: every section between the screws' rows, the two block rows filling what the strip leaves, kMargin
    // under it and apart
    const float labelH = textHeightMM(kLabelPx);
    const float top = kBandInset, bottom = H - kBandInset;
    const float knobRowH = ringOver + kTrimpotMM * 0.5f + kLabelGap + labelH;   // a ring's top to its knob's label's foot
    const float dividerRowH = 2.f * kDividerGap + labelH;                         // a divider row with its gaps
    const float topBottom = top + 2.f * kPad + kStripBoxH;      // the global strip's foot
    const float blockH = (bottom - topBottom - 2.f * kMargin) / 2.f;
    // A block's height over its least, its display, four knob rows and two divider rows at their least gaps, added to
    // each of its six gaps between its display and rows alike
    const float leastBlockH = kDisplayH + kPad + kDisplayGap + 4.f * knobRowH + 2.f * dividerRowH + kRowGap;
    const float spread = (blockH - leastBlockH) / 6.f;

    // The four strips of jacks (kJackStrips), each jack over its label, centred in a ninth of the height, the strips as
    // wide as their widest label needs: IN 1-8 then POLY IN down the left edge with MOD 1-8 then MOD ALL beside them,
    // and OUT 1-8 then POLY OUT down the right edge with CHANGE 1-8 then CHANGES beside them, the outputs on the
    // silkscreen color, the outer ones kEdge in from the side edges
    const float columnW = std::max(2.f * kPad + kJackMM, 2.f * kPad + textWidthMM("POLY OUT", kLabelPx));
    const float columnSlot = (bottom - top - 2.f * kPad) / (float)(P::kChannels + 1);
    const float stripLefts[kJackStripCount] = {kEdge, kEdge + columnW + kMargin, W - kEdge - 2.f * columnW - kMargin, W - kEdge - columnW};
    for (int s = 0; s < kJackStripCount; ++s) {
        const JackStrip& strip = kJackStrips[s];
        const float left = stripLefts[s];
        const int fr = frame(left, top, left + columnW, bottom);
        t[(size_t)fr].frameKind = strip.kind == Kind::Output ? hi::ui::layout::FrameKind::Outputs : hi::ui::layout::FrameKind::Inputs;
        const float x = left + columnW * 0.5f;
        for (int n = 1; n <= P::kChannels + 1; ++n) {
            const int id = n > P::kChannels ? strip.poly : strip.first + n - 1;
            const float y = top + kPad + columnSlot * (float)(n - 1) + (columnSlot - (kJackMM + kLabelGap + labelH)) * 0.5f + kJackMM * 0.5f;
            const int jack = add(strip.kind, id, x, y, kJackMM, kJackMM, fr);
            label(jackLabel(strip.kind, id), kLabelPx, x, y + kJackMM * 0.5f + kLabelGap, fr, jack);
        }
    }
    const float innerLeft = kEdge + 2.f * (columnW + kMargin), innerRight = W - innerLeft;
    const float inner = innerRight - innerLeft;                  // the width the strip and the blocks fill

    // The global strip: one display in a section's place, lit in the display color, holding the preset, tuning, root
    // and scale boxes, kStripBoxGap apart, a lit divider centred in each gap and on the display's height, its ends
    // kStripDividerGap from the inside of its border, and as thick as the boxes' text's strokes, each box the display's height with a left and a right arrow inside it, kArrowInset from
    // its ends, the first and last kStripEndInset in from the display's ends, so the arrows at its ends keep the
    // display's margin, TUNING, ROOT and SCALE as wide as their widest values with their arrows and PRESET as wide as
    // the display leaves. The display comes first, so its background draws under the boxes, and each box before its
    // arrows, so the widget adds the arrows after it, over it, and they take the clicks on them first. Each box's text
    // is what the panel layout export shows in it.
    const std::string shown[kGlobalStripBoxes] = {kPresetPrompt, kTuningWidest, kRootWidest, kScaleWidest};
    float stripBoxW[kGlobalStripBoxes], othersW = 0.f;
    for (int b = 0; b < kGlobalStripBoxes; ++b) {
        if (b == kPresetBox) continue;
        stripBoxW[b] = textWidthMM(shown[b], kStripPx) + 2.f * kStripPadX;
        othersW += stripBoxW[b];
    }
    stripBoxW[kPresetBox] = inner - 2.f * kStripEndInset - othersW - (float)(kGlobalStripBoxes - 1) * kStripBoxGap;
    const float stripY = (top + topBottom) * 0.5f, stripH = topBottom - top;
    const int strip = add(Kind::Display, -1, (innerLeft + innerRight) * 0.5f, stripY, inner, stripH, -1);
    float x = innerLeft + kStripEndInset;
    for (int b = 0; b < kGlobalStripBoxes; ++b) {
        const int box = add(Kind::MenuBox, b, x + stripBoxW[b] * 0.5f, stripY, stripBoxW[b], stripH, strip);
        t[(size_t)box].text = shown[b];
        t[(size_t)box].textPx = kStripPx;
        t[(size_t)add(Kind::Arrow, kArrowLeft, x + kArrowInset + kArrowW * 0.5f, stripY, kArrowW, kArrowH, strip)].box = b;
        t[(size_t)add(Kind::Arrow, kArrowRight, x + stripBoxW[b] - kArrowInset - kArrowW * 0.5f, stripY, kArrowW, kArrowH, strip)].box = b;
        x += stripBoxW[b] + kStripBoxGap;
        if (b + 1 < kGlobalStripBoxes)
            add(Kind::LitDivider, -1, x - kStripBoxGap * 0.5f, stripY, hi::ui::layout::strokeWidthMM(kStripPx),
                stripH - hi::ui::layout::kOutlineMM - 2.f * kStripDividerGap, strip);
    }

    // The channel blocks, channels 1-4 over 5-8: the channel's display at the top, flush with the block's top and sides,
    // its foot kPad below its text's box, with its name on its left part and its readout on its right, both sitting in
    // it and meeting halfway between the widest name, left-aligned, and the widest readout, right-aligned, the Step, Octave, Strength and Detune knobs, then a divider broken by the RISE, SLEW and FALL labels over the
    // rise's and fall's times and curves, and one broken by the VIBRATO label over the vibrato's two rows, Rate, Depth,
    // Offset and Delay over Swell, Wave, Width and Drift, every row on the top row's places (PolyQuanta::blockKnob)
    const float blockW = (inner - 3.f * kMargin) / 4.f;
    const float slot = (blockW - 2.f * kPad) / 4.f;
    for (int c = 0; c < P::kChannels; ++c) {
        const float left = innerLeft + (float)(c % 4) * (blockW + kMargin), right = left + blockW;
        const float blockTop = topBottom + kMargin + (float)(c / 4) * (blockH + kMargin);
        const int fr = frame(left, blockTop, right, blockTop + blockH);
        // Where the widest name ends and the widest readout starts, each placed by its ink (leftAlignedTextMM and
        // rightAlignedTextMM)
        const float displayY = blockTop + kDisplayH * 0.5f, inset = hi::ui::layout::kOutlineMM * 0.5f + kDisplayMargin;
        const float nameEnd = left + inset - hi::ui::layout::inkLeftMM(kNameWidest, kDisplayTextPx) + textWidthMM(kNameWidest, kDisplayTextPx);
        const float readoutStart = right - inset + hi::ui::layout::inkRightMM(kReadoutWidest, kDisplayTextPx) - textWidthMM(kReadoutWidest, kDisplayTextPx);
        const float split = (nameEnd + readoutStart) * 0.5f;
        const int display = add(Kind::Display, c, (left + right) * 0.5f, displayY, blockW, kDisplayH, fr);
        const int name = add(Kind::Name, c, (left + split) * 0.5f, displayY, split - left, kDisplayH, display);
        t[(size_t)name].textPx = kDisplayTextPx;
        t[(size_t)name].text = hi::dsp::defaultChannelName(c);
        const int readout = add(Kind::Readout, c, (split + right) * 0.5f, displayY, right - split, kDisplayH, display);
        t[(size_t)readout].textPx = kDisplayTextPx;
        t[(size_t)readout].text = kReadoutWidest;
        const float row0 = blockTop + kDisplayH + kDisplayGap + spread;   // each knob row by its rings' top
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

// The display colors module `m`'s displays and rings light in, or in the module browser, which has no module, a new
// module's, so it shows the channels' colors as a new module does (Lit displays in docs/design.md).
static const hi::ui::DisplayColors& polyQuantaColors(const PolyQuanta* m) {
    static const hi::ui::DisplayColors fresh(PolyQuanta::kChannels);
    return m ? m->displayColors : fresh;
}

// Whether module `m` plays its knobs' CV as its rings show it: while the engine adds MOD CV. A bypassed module's rings,
// on the light layer, don't show (Bypass in docs/design.md).
static bool ringsShowCv(PolyQuanta* m) { return m->engine.modulated(); }

// The ring of table item `ring`, around its knob of module `m`, if any, lit in its channel's color on its setting's arc
// and in its CV color on its CV arc while a MOD input is patched, from the knob's setting to where its CV moves it,
// stopping at its ends and on the place it plays for a knob that snaps or lands, as WAVE and OCTAVE, STEP, and DEPTH
// in steps play (Knob rings and MOD inputs in docs/design.md). The arc adds the CV to the setting the knob shows, not to the value the engine last played, which
// lags a knob Rack smooths while it's dragged. It goes dark, its lit parts off, while the
// knob that switches it off, its channel's RATE for the vibrato's other knobs and its direction's TIME for a curve,
// plays 0, its setting plus its CV as the CV arc adds them (ChannelKnob::switchedOffBy). A free function, so the module
// harness builds it without a window.
static hi::ui::layout::KnobRing* polyQuantaRing(const hi::ui::layout::Item& ring, PolyQuanta* m) {
    hi::ui::layout::KnobRing* r = new hi::ui::layout::KnobRing(ring);
    const int c = PolyQuanta::blockChannel(ring.id);
    r->colors = &polyQuantaColors(m);
    r->channel = c;
    if (!m) return r;
    rack::engine::ParamQuantity* q = m->paramQuantities[(size_t)ring.id];
    r->quantity = q;
    const int k = PolyQuanta::blockKnobOf(ring.id);
    hi::ui::LandingQuantity* lands = dynamic_cast<hi::ui::LandingQuantity*>(q);
    r->cvMoves = [m, q, lands, c, k](float setting) {
        if (!ringsShowCv(m)) return setting;
        const float moved = hi::dsp::ChannelKnob::withCv(k, q->getValue(), m->engineIn.knobCv[c][k]);
        return q->toScaled(lands ? lands->landing(moved) : moved);
    };
    const int off = hi::dsp::ChannelKnob::switchedOffBy(k);
    if (off >= 0) {
        rack::engine::ParamQuantity* offQ = m->paramQuantities[(size_t)PolyQuanta::blockParam(c, off)];
        r->idle = [m, offQ, c, off] {
            const float setting = offQ->getValue();
            return (ringsShowCv(m) ? hi::dsp::ChannelKnob::withCv(off, setting, m->engineIn.knobCv[c][off]) : setting) <= 0.f;
        };
    }
    return r;
}

// What module `m`'s PRESET box and its arrows show (hi::ui::PresetView), its prompt "SELECT PRESET", or the prompt
// alone in the module browser, which has no module. The widget makes one, which the box and the arrows share.
static std::shared_ptr<hi::ui::PresetView> polyQuantaPresetView(PolyQuanta* m) {
    std::shared_ptr<hi::ui::PresetView> view = std::make_shared<hi::ui::PresetView>();
    view->module = m;
    view->pick = m ? &m->preset : nullptr;
    view->prompt = pqlayout::kPresetPrompt;
    return view;
}

// Global strip box `it` of module `m`, if any, lit in the display color: the PRESET box's text, from `presets`, the
// picked preset's name, with a "*" before it while the module differs from it, or "SELECT PRESET", or the value of its
// item (globalStripItem), and a click opens the item's submenu as a menu of its own, as the item would from a menu, so
// each change is one undo step. In the module browser, which has no module, a box shows a new module's tuning, which
// `browserTuning` holds from the first box that needs it, or the prompt, and a click opens nothing. A free function, so
// the module harness builds each box from the table.
static hi::ui::layout::MenuBox* polyQuantaStripBox(const hi::ui::layout::Item& it, const hi::ui::layout::BandPlace& place, PolyQuanta* m,
                                                   std::unique_ptr<hi::dsp::TuningModel>& browserTuning,
                                                   const std::shared_ptr<hi::ui::PresetView>& presets) {
    hi::ui::layout::MenuBox* box = new hi::ui::layout::MenuBox(it, place, pqlayout::kStripPadX);
    if (m) box->colors = &m->displayColors;
    const int which = it.id;
    if (which == kPresetBox) {
        box->value = [presets]{
            presets->update(rack::system::getTime());
            return presets->text();
        };
    } else {
        if (!m && !browserTuning) browserTuning.reset(new hi::dsp::TuningModel);
        hi::dsp::TuningModel& tuning = m ? m->tuning : *browserTuning;
        std::shared_ptr<hi::ui::menu::StayOpenItem> shown;
        {
            hi::ui::menu::ModuleScope owner(m);
            shown.reset(globalStripItem(which, tuning, m));
        }
        box->value = [shown]{ return shown->getRightText(); };
    }
    if (m) box->openMenu = [m, which]{
        hi::ui::menu::ModuleScope owner(m);
        hi::ui::menu::openSourcedMenu(globalStripItem(which, m->tuning, m));
    };
    return box;
}

// Global strip arrow `it` of module `m`, if any (Strip arrows in docs/design.md), lit in the display color, as its box
// is: its box's own filler, by it.box, makes its click step the box to its menu's next or previous row as one undo
// step, and greys it while there's no other row, with its reason as its tooltip. PRESET's share `presets` with its box, and a failed recall shows in a warning dialog
// (showPresetFailure, read at the click). In the module browser, which has no module, a click does nothing. A free
// function, so the module harness builds each arrow from the table and clicks it.
static hi::ui::layout::ArrowButton* polyQuantaArrow(const hi::ui::layout::Item& it, const hi::ui::layout::BandPlace& place, PolyQuanta* m,
                                                    const std::shared_ptr<hi::ui::PresetView>& presets) {
    hi::ui::layout::ArrowButton* arrow = new hi::ui::layout::ArrowButton(it, place);
    if (!m) return arrow;
    arrow->colors = &m->displayColors;
    hi::ui::menu::ModuleScope owner(m);
    switch (it.box) {
        case kPresetBox:
            hi::ui::fillPresetArrow(*arrow, presets, [](const std::string& failure) { showPresetFailure(failure); });
            break;
        case kTuningBox: hi::ui::fillTuningArrow(*arrow, m->tuning); break;
        case kRootBox: hi::ui::fillRootArrow(*arrow, m->tuning); break;
        case kScaleBox: hi::ui::fillScaleArrow(*arrow, m->tuning); break;
        default: break;
    }
    return arrow;
}

// The theme builder's item titled `title` for color pick `pick` (hi::ui::layout::ThemeBuilder): a submenu of
// `unpicked`, its row for kFromTheme, then the nine colors (hi::ui::kPanelColors), the picked one ticked, its value the
// pick's row. A row `greyed` returns true for is greyed, with `reason` as its right-hand text.
static hi::ui::menu::StayOpenItem* createColorItem(const std::string& title, int* pick, const std::string& unpicked,
                                                   std::function<bool(hi::ui::PanelColor)> greyed = nullptr,
                                                   const std::string& reason = "") {
    using hi::ui::layout::kFromTheme;
    return hi::ui::menu::createSubmenuItem(title, [pick, unpicked, greyed, reason](rack::ui::Menu* sub) {
        sub->addChild(hi::ui::menu::createCheckItem(unpicked, "", [pick]{ return *pick == kFromTheme; }, [pick]{ *pick = kFromTheme; }));
        for (int c = 0; c < hi::ui::kPanelColorCount; ++c) {
            const hi::ui::PanelColor color = hi::ui::kPanelColors[c];
            hi::ui::menu::StayOpenItem* row = hi::ui::menu::createCheckItem(hi::ui::panelColorName(color), "",
                [pick, c]{ return *pick == c; }, [pick, c]{ *pick = c; });
            if (greyed) row->enabledWhen([greyed, color]{ return !greyed(color); }, reason);
            sub->addChild(row);
        }
    })->withValue([pick, unpicked]{
        return *pick == kFromTheme ? unpicked : std::string(hi::ui::panelColorName(hi::ui::kPanelColors[*pick]));
    });
}

// The theme builder's item titled `title` for the switches' or the buttons' look `look`: a submenu of Rack's, SVG light
// and SVG dark, the picked one ticked, its value the pick's row.
static hi::ui::menu::StayOpenItem* createLookItem(const std::string& title, hi::ui::layout::ComponentLook* look) {
    using hi::ui::layout::ComponentLook;
    static const std::pair<ComponentLook, const char*> rows[] = {
        {ComponentLook::Rack, "Rack's"}, {ComponentLook::SvgLight, "SVG light"}, {ComponentLook::SvgDark, "SVG dark"}};
    return hi::ui::menu::createSubmenuItem(title, [look](rack::ui::Menu* sub) {
        for (const auto& row : rows) {
            const ComponentLook each = row.first;
            sub->addChild(hi::ui::menu::createCheckItem(row.second, "", [look, each]{ return *look == each; }, [look, each]{ *look = each; }));
        }
    })->withValue([look]{
        for (const auto& row : rows)
            if (row.first == *look) return std::string(row.second);
        return std::string();
    });
}

// The theme builder, "Theme builder ▸" (hi::ui::layout::ThemeBuilder), from module `m`'s menu: "Clear picks", which
// clears every color picked (hi::ui::layout::clearBuilderPicks), greyed while none is, so each panel shows its own
// theme, which "Theme ▸"'s defaults set for every module on Default at once; then the panel color and the silkscreen
// color, each greyed on the color the other draws `m`'s panel in, since the print would
// vanish, and greying none once `m` is gone (hi::ui::menu::MenuModule), since the builder belongs to no module and its
// rows keep reading; then the knobs, all and each channel's, the jacks, the inputs and the outputs and each one, by its panel
// label (pqlayout::jackLabel), and the screws, all and each corner's; then the switches' and the buttons' looks, which a dev build's
// Blank's samples show. Each is a stay-open item, so combinations can be tried without reopening the menu.
static hi::ui::menu::StayOpenItem* createThemeBuilderItem(PolyQuanta* m) {
    using namespace hi::ui::layout;
    static_assert(PolyQuanta::kChannels <= kBuilderChannels && PolyQuanta::INPUTS_LEN <= kBuilderJacks &&
                      PolyQuanta::OUTPUTS_LEN <= kBuilderJacks, "the theme builder colors each of PolyQuanta's knobs and jacks");
    const hi::ui::menu::MenuModule owner(m);
    return hi::ui::menu::createSubmenuItem("Theme builder", [m, owner](rack::ui::Menu* sub) {
        ThemeBuilder& b = themeBuilder;
        sub->addChild(hi::ui::menu::createItem("Clear picks", "", clearBuilderPicks)
                          ->enabledWhen([]{ return !builderPicksClear(); }, "Nothing picked"));
        hi::ui::menu::addSection(sub, "Panel");
        const hi::ui::ThemePick* pick = m;
        sub->addChild(createColorItem("Panel color", &b.panel, "Theme's",
                                      [pick, owner](hi::ui::PanelColor c) { return !owner.gone() && panelLook(hi::ui::themePickOf(pick)).silkscreen == c; }, "the print's"));
        sub->addChild(createColorItem("Silkscreen color", &b.silkscreen, "Theme's",
                                      [pick, owner](hi::ui::PanelColor c) { return !owner.gone() && panelLook(hi::ui::themePickOf(pick)).panel == c; }, "the panel's"));
        hi::ui::menu::addSection(sub, "Components");
        sub->addChild(hi::ui::menu::createSubmenuItem("Knobs", [](rack::ui::Menu* knobs) {
            knobs->addChild(createColorItem("All", &themeBuilder.knobs, "Theme's"));
            for (int c = 0; c < PolyQuanta::kChannels; ++c)
                knobs->addChild(createColorItem("Channel " + std::to_string(c + 1), &themeBuilder.channelKnobs[c], "All's"));
        }));
        sub->addChild(hi::ui::menu::createSubmenuItem("Jacks", [](rack::ui::Menu* jacks) {
            jacks->addChild(createColorItem("Inputs", &themeBuilder.inputs, "Theme's"));
            jacks->addChild(createColorItem("Outputs", &themeBuilder.outputs, "Theme's"));
            hi::ui::menu::addSection(jacks, "Inputs");
            for (int i = 0; i < PolyQuanta::INPUTS_LEN; ++i)
                jacks->addChild(createColorItem(pqlayout::jackLabel(Kind::Input, i), &themeBuilder.inputJacks[i], "Inputs'"));
            hi::ui::menu::addSection(jacks, "Outputs");
            for (int i = 0; i < PolyQuanta::OUTPUTS_LEN; ++i)
                jacks->addChild(createColorItem(pqlayout::jackLabel(Kind::Output, i), &themeBuilder.outputJacks[i], "Outputs'"));
        }));
        sub->addChild(hi::ui::menu::createSubmenuItem("Screws", [](rack::ui::Menu* screws) {
            screws->addChild(createColorItem("All", &themeBuilder.screws, "Theme's"));
            const char* corners[] = {"Top left", "Top right", "Bottom left", "Bottom right"};
            for (int c = 0; c < kScrewCornerCount; ++c) screws->addChild(createColorItem(corners[c], &themeBuilder.screwCorners[c], "All's"));
        }));
        sub->addChild(createLookItem("Switches", &b.switches));
        sub->addChild(createLookItem("Buttons", &b.buttons));
    });
}

// The module menu's Panel section, for module `m`: the shared section with "Theme ▸" (hi::ui::appendPanelSection), the
// module's pick and the plugin's default; "Display color ▸", the global display colors (Lit displays in
// docs/design.md); "Output units ▸", the readouts' units (Output units), each pick of either one undo step; and in a
// dev build, `devBuild`, "Theme builder ▸", then "Export layout SVG (user folder)", which runs `exportLayout`, if
// given, as the widget gives it and the module harness gives one that writes no files, and which does nothing once `m`
// is gone.
// The developer's tools show only in a dev build (Dev-build tools in docs/design.md). The export writes the panel's
// layout for drawing its art. It changes nothing in the module, so it's Rack's own item, which closes the menu, and
// records no undo step (Menu changes undo). The theme builder (createThemeBuilderItem) picks the colors every panel
// and its components draw in, to try combinations to turn into themes: stay-open items, whose picks change nothing in a module,
// so they're built in a scope of no module, and a pick reads no module's JSON and records no step. A free function, so
// the module harness builds it without a window.
static void appendPanelMenu(rack::ui::Menu* menu, PolyQuanta* m, bool devBuild, std::function<void()> exportLayout) {
    hi::ui::appendPanelSection(menu, m);
    {
        hi::ui::menu::ModuleScope owner(m);
        menu->addChild(hi::ui::createDisplayColorItem("Display color", &m->displayColors.global));
        menu->addChild(hi::ui::createOutputUnitsItem("Output units", &m->outputUnits));
    }
    if (!devBuild) return;
    {
        hi::ui::menu::ModuleScope none(nullptr);
        menu->addChild(createThemeBuilderItem(m));
    }
    const hi::ui::menu::MenuModule owner(m);
    if (exportLayout) menu->addChild(rack::createMenuItem("Export layout SVG (user folder)", "", [owner, exportLayout]{
        if (!owner.gone()) exportLayout();
    }));
}

// The module menu, its sections in the order Module menu order in docs/design.md gives: Quantization, the core's menus
// in src/core/ui/QuantizerMenus.hpp but the tuning, root and scale, which the global strip's boxes open
// (globalStripItem); Output, the channel count with its fade time; and Panel (appendPanelMenu), with a dev build's
// tools, `devBuild`, and `exportLayout`. Each change is one undo step (Menu changes undo in docs/design.md). A free
// function, so the module harness builds it without a window.
static void appendModuleMenu(rack::ui::Menu* menu, PolyQuanta* m, bool devBuild, std::function<void()> exportLayout) {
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
        auto isFade = [m](float ms){ return std::fabs(m->settings.output.fadeSec - (ms * 0.001f)) < 1e-6f; };
        sm->addChild(hi::ui::menu::createSubmenuItem("Channel switch fade time", [m, isFade](rack::ui::Menu* sm2){
            for (float msVal : kFadeMs) {
                sm2->addChild(hi::ui::menu::createCheckItem(
                    rack::string::f("%.0f ms", msVal),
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

    appendPanelMenu(menu, m, devBuild, exportLayout);
}

// ═════════════════════════════════════════════════════════════════════════════════════════
// ModuleWidget - The Panel and the Module Menu
// ═════════════════════════════════════════════════════════════════════════════════════════
// The widget draws a plain background in the theme the module's pick shows, which follows a change of the pick, the
// plugin's default or Rack's dark panel setting at once, with Rack's panel border and its screws, both joined with
// those of its set (hi::ui::layout::ThemedPanel), draws the table's sections, dividers, art and labels over it
// (hi::ui::layout::LayoutDrawing), and places every knob ring, control, display, name, readout, strip box, arrow and lit
// divider from the layout table.
//
// CUSTOM WIDGET CLASSES:
// - MenuKnob: the plugin's knob (hi::ui::layout::PanelKnob), whose menu adds each knob's own items (appendKnobMenu), and
//   whose drag and scroll land
//   STEP and DEPTH on the places they play
// - hi::ui::layout::DisplayBackground: each display's lit background, a channel's or the global strip's
// - NameField: the left part of each channel's display, its name, typed in, which the module keeps and its jacks are
//   named after
// - Readout: the right part of each channel's display, its output in Hertz or in cents, the units picked
// - hi::ui::layout::LitDivider: the lit lines between the global strip's boxes
// - hi::ui::layout::MenuBox: the global strip's boxes, each opening its menu (globalStripItem), the PRESET box showing
//   the preset picked (polyQuantaStripBox)
// - hi::ui::layout::ArrowButton: each box's ◀ and ▶, which step it (polyQuantaArrow)
// - hi::ui::layout::KnobRing: each knob's ring, its setting's arc and its CV's (polyQuantaRing)
//
// CONTEXT MENU INTEGRATION:
// - Each knob's own items (appendKnobMenu), each channel display's menu (appendChannelDisplayMenu), and the module menu
//   (appendModuleMenu)
// ═════════════════════════════════════════════════════════════════════════════════════════

/**
 * @brief Main UI widget class for PolyQuanta module
 * @note Creates and positions all visual components including knobs, displays and jacks. It's the shared module widget
 *       (hi::ui::SharedModuleWidget), so while bypassed it looks switched off: nothing fades, and its lit
 *       displays and rings go dark (Bypass in docs/design.md).
 */
struct PolyQuantaWidget : hi::ui::SharedModuleWidget {
    // The plugin's knob (hi::ui::layout::PanelKnob), whose menu adds the knob's own items after Rack's (appendKnobMenu)
    // STEP's and DEPTH's drag and scroll land on the places they play (hi::ui::LandingQuantity), through `landingMove`.
    struct MenuKnob : hi::ui::layout::PanelKnob {
        hi::ui::KnobMove landingMove;
        void onDragStart(const DragStartEvent& e) override {
            landingMove.stop();
            PanelKnob::onDragStart(e);
        }
        void onDragMove(const DragMoveEvent& e) override {
            landingMove.move(getParamQuantity(), [&] { PanelKnob::onDragMove(e); });
        }
        void onDragEnd(const DragEndEvent& e) override {
            landingMove.stop();
            PanelKnob::onDragEnd(e);
        }
        void onHoverScroll(const HoverScrollEvent& e) override {
            landingMove.move(getParamQuantity(), [&] { PanelKnob::onHoverScroll(e); });
        }
        void onLeave(const LeaveEvent& e) override {
            landingMove.stop();
            PanelKnob::onLeave(e);
        }
        void appendContextMenu(Menu* menu) override {
            PanelKnob::appendContextMenu(menu);                               // Rack's own knob items first
            auto* pq = getParamQuantity();
            auto* m = pq ? dynamic_cast<PolyQuanta*>(pq->module) : nullptr;
            if (m) appendKnobMenu(menu, m, pq->paramId);                    // None in the module browser
        }
    };

    // A channel's readout, the right part of its display: its output in the module's units, in Hertz, or in cents on
    // the reference pitch (hi::ui::readoutText), right-aligned at the display's margin (rightAlignedTextMM), so its unit
    // and decimal point stay put as its length changes, or nothing while the channel isn't playing, lit in its
    // channel's color (Output units and Lit displays in docs/design.md), on the light layer, over its display's
    // background, so it keeps its level as the room dims. The text is formatted here, on the UI thread, from the
    // engine's last output, so process() does nothing for it. A right click on it opens its channel's menu, as one on
    // the name does, with Rack's text items acting on the name, `name`, so the menu works across the whole display
    // (Copy a channel), and a left click goes on to the module, so it renames nothing.
    struct Readout : Widget {
        PolyQuanta* mod = nullptr;
        int ch = 0;
        hi::ui::layout::Item part;                       // its table item
        const hi::ui::DisplayColors* colors = nullptr;   // its module's, or a new module's in the module browser
        rack::ui::TextField* name = nullptr;             // its channel's name, on the display's other part
        hi::ui::layout::BandPlace place;                 // its display's
        Readout(const hi::ui::layout::Item& at, const hi::ui::layout::BandPlace& place, PolyQuanta* m) : part(at), place(place) {
            box.size = mm2px(Vec(at.w, at.h));
            box.pos = mm2px(Vec(at.left(), at.top()));
            mod = m;
            ch = at.id;
            colors = &polyQuantaColors(m);
        }
        hi::ui::LitColor litColor() const { return colors->channelColor(ch, hi::ui::layout::bandOf(place, this)); }
        // The text it shows: nothing while its channel isn't playing, as in the module browser, which has no module,
        // and otherwise the channel's output, clamped to ±10 V, kReadoutWidest's width, in the module's units
        std::string text() const {
            if (!mod || ch >= std::max(0, mod->engine.processedChannels())) return std::string();
            return hi::ui::readoutText(rack::clamp(mod->engine.lastOut(ch), -10.f, 10.f), mod->outputUnits, mod->tuning.settings().reference);
        }
        // Its text, on the light layer
        void drawLayer(const DrawArgs& args, int layer) override {
            if (layer != 1) return;
            const std::string txt = text();
            if (txt.empty() || !hi::ui::layout::setUpLitText(args.vg, part.textPx, litColor(), NVG_ALIGN_RIGHT | NVG_ALIGN_BASELINE)) return;
            nvgText(args.vg, mm2px(hi::ui::layout::rightAlignedTextMM(part, txt) - part.left()),
                    hi::ui::layout::capsCentredBaseline(box.size.y * 0.5f, part.textPx), txt.c_str(), nullptr);
        }
        // A right click opens the channel's menu
        void onButton(const ButtonEvent& e) override {
            if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_RIGHT && name) {
                appendChannelDisplayMenu(rack::createMenu(), mod, ch, name);
                e.consume(this);
                return;
            }
            Widget::onButton(e);
        }
    };

    // A channel's name, the left part of its display (Channel names in docs/design.md): its channel's name, left-aligned
    // at the display's margin (leftAlignedTextMM), as its readout is right-aligned on the other part, which a click lets
    // the user type into, up to hi::dsp::kChannelNameLength characters, and Enter or a click elsewhere leaves.
    // - Its name, cursor and selection while it's typed in, are lit in its channel's color on the light layer, over its
    //   display's background, so they keep their level as the room dims (Lit displays).
    // - While it isn't being typed in, it shows the module's name for its channel, so a load, an undo or Initialize
    //   shows at once, or the default name in the module browser, which has no module.
    // - Each change, whether typed, pasted with Ctrl+V or from its menu, drops line breaks and tabs, and one that
    //   would pass the length is taken back, with the cursor and selection as they were, since every one of them goes
    //   through TextField::insertText, which isn't virtual, and then onChange. The channel's name is then what the box
    //   holds, without spaces at either end, or the default when that's nothing (keptChannelName).
    // - A rename is one undo step, from selecting the field to leaving it, which then shows the name kept. A Ctrl+Z or
    //   Ctrl+Shift+Z typed into it leaves it first, so the rename is a step before Rack's undo or redo takes the key,
    //   which the text field leaves to Rack.
    // - A right click opens its channel's menu (appendChannelDisplayMenu), since TextField's createContextMenu isn't
    //   virtual.
    struct NameField : ui::TextField {
        PolyQuanta* module = nullptr;           // none in the module browser
        int channel = 0;
        hi::ui::layout::Item part;              // its table item
        const hi::ui::DisplayColors* colors = nullptr;   // its module's, or a new module's in the module browser
        // The name, cursor and selection as they last fitted, kept at each change and each frame
        std::string kept;
        int keptCursor = 0, keptSelection = 0;
        hi::ui::menu::ChangeRecord rename;      // from selecting the field to leaving it
        hi::ui::layout::BandPlace place;        // its display's
        NameField(const hi::ui::layout::Item& at, const hi::ui::layout::BandPlace& place, PolyQuanta* m) : part(at), place(place) {
            box.size = mm2px(Vec(at.w, at.h));
            box.pos = mm2px(Vec(at.left(), at.top()));
            module = m;
            channel = at.id;
            colors = &polyQuantaColors(m);
            text = kept = shownName();
        }
        hi::ui::LitColor litColor() const { return colors->channelColor(channel, hi::ui::layout::bandOf(place, this)); }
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
        // Sets `vg` to draw the name lit, on its baseline (hi::ui::layout::setUpLitText), returning its left edge in px,
        // at the display's margin, or a negative value without the font.
        float setUpText(NVGcontext* vg) {
            if (!hi::ui::layout::setUpLitText(vg, part.textPx, litColor(), NVG_ALIGN_LEFT | NVG_ALIGN_BASELINE)) return -1.f;
            return mm2px(hi::ui::layout::leftAlignedTextMM(part, text) - part.left());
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
        // Nothing on the panel, in place of TextField's own drawing: its name draws on the light layer
        void draw(const DrawArgs& args) override {}
        // The name, and while it's typed in its cursor or selection, lit in its channel's color
        void drawLayer(const DrawArgs& args, int layer) override {
            if (layer == 1) drawLit(args.vg);
            TextField::drawLayer(args, layer);
        }
        void drawLit(NVGcontext* vg) {
            const float left = setUpText(vg);
            if (left < 0.f) return;
            const NVGcolor lit = hi::ui::layout::litColor(litColor());
            // Its capitals centred in the box (capsCentredBaseline), and the cursor and selection over its line, from the
            // line's top, its ascent above the baseline, down the font size
            const float baseline = hi::ui::layout::capsCentredBaseline(box.size.y * 0.5f, part.textPx);
            const float lineTop = baseline - hi::ui::layout::textAscent(part.textPx);
            if (APP->event->getSelectedWidget() == this) {
                const std::vector<std::pair<int, float>> at = places(vg, left);
                const float a = placeX(at, std::min(cursor, selection)), b = placeX(at, std::max(cursor, selection));
                nvgBeginPath(vg);
                if (cursor == selection) nvgRect(vg, a - 0.5f, lineTop, 1.f, part.textPx);
                else nvgRect(vg, a, lineTop, b - a, part.textPx);
                NVGcolor mark = lit;
                if (cursor != selection) mark.a = 0.35f;
                nvgFillColor(vg, mark);
                nvgFill(vg);
            }
            nvgFillColor(vg, lit);
            nvgText(vg, left, baseline, text.c_str(), nullptr);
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
        // Leaving the field shows the name kept, and ends the rename as one step, if the name changed
        void onDeselect(const DeselectEvent& e) override {
            text = shownName();
            cursor = selection = (int)text.size();
            rename.finish(rack::string::f("Rename channel %d", channel + 1));
        }
        // Enter leaves the field, as a click elsewhere does
        void onAction(const ActionEvent& e) override { APP->event->setSelectedWidget(nullptr); }
        // Undo and redo leave the field first, then go on to Rack, which handles them
        void onSelectKey(const SelectKeyEvent& e) override {
            if (e.action != GLFW_RELEASE && (e.isKeyCommand(GLFW_KEY_Z, RACK_MOD_CTRL) || e.isKeyCommand(GLFW_KEY_Z, RACK_MOD_CTRL | GLFW_MOD_SHIFT))) {
                APP->event->setSelectedWidget(nullptr);
                return;
            }
            TextField::onSelectKey(e);
        }
        // A right click opens its channel's menu
        void onButton(const ButtonEvent& e) override {
            if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_RIGHT) {
                appendChannelDisplayMenu(rack::createMenu(), module, channel, this);
                e.consume(this);
                return;
            }
            TextField::onButton(e);
        }
    };

    hi::ui::layout::Table table;
    // The tuning the strip's boxes show in the module browser, which has no module: a new module's
    std::unique_ptr<hi::dsp::TuningModel> browserTuning;
    // What the PRESET box and its arrows show
    std::shared_ptr<hi::ui::PresetView> presetView;

    PolyQuantaWidget(PolyQuanta* module) {
        using hi::ui::layout::Kind;
        setModule(module);
        setPanel(new hi::ui::layout::ThemedPanel(pqlayout::kWidthHp, module, hi::ui::PanelJoin::main(hi::ui::kPolyQuantaPanelKind)));
        table = polyQuantaLayout();
        presetView = polyQuantaPresetView(module);
        addChild(new hi::ui::layout::LayoutDrawing(&table, box.size, module));
        // Each channel's name field, which its readout's menu acts on, the name coming before its readout in the table
        NameField* names[PolyQuanta::kChannels] = {};
        const hi::ui::DisplayColors& colors = polyQuantaColors(module);
        for (const hi::ui::layout::Item& it : table) {
            const Vec at = mm2px(Vec(it.x, it.y));
            switch (it.kind) {
                case Kind::Ring: addChild(polyQuantaRing(it, module)); break;   // before its knob, under it
                case Kind::Param: {
                    MenuKnob* knob = createParamCentered<MenuKnob>(at, module, it.id);
                    knob->channel = PolyQuanta::blockChannel(it.id);
                    addParam(knob);
                    break;
                }
                case Kind::Input: addInput(createInputCentered<hi::ui::layout::PanelJack>(at, module, it.id)); break;
                case Kind::Output: addOutput(createOutputCentered<hi::ui::layout::PanelJack>(at, module, it.id)); break;
                case Kind::Light: break;   // none: each channel's display shows its output
                case Kind::Display: {
                    // A channel's display in its channel's color, the global strip's in the display color
                    const int c = it.id;
                    addChild(new hi::ui::layout::DisplayBackground(it, [&colors, c](int band) {
                        return c >= 0 ? colors.channelColor(c, band) : colors.displayColor(band);
                    }));
                    break;
                }
                case Kind::LitDivider:
                    addChild(new hi::ui::layout::LitDivider(it, bandPlace(table, it), [&colors](int band) { return colors.displayColor(band); }));
                    break;
                case Kind::Name: addChild(names[it.id] = new NameField(it, bandPlace(table, it), module)); break;
                case Kind::Readout: {
                    Readout* readout = new Readout(it, bandPlace(table, it), module);
                    readout->name = names[it.id];
                    addChild(readout);
                    break;
                }
                case Kind::MenuBox: addChild(polyQuantaStripBox(it, bandPlace(table, it), module, browserTuning, presetView)); break;
                case Kind::Arrow: addChild(polyQuantaArrow(it, bandPlace(table, it), module, presetView)); break;
                case Kind::Frame: case Kind::Divider: case Kind::Label: case Kind::Art: break;   // LayoutDrawing draws them
                case Kind::Screw: break;                                         // the panel places them
            }
        }
    }

    // The module menu (appendModuleMenu), with the theme builder and the panel layout SVG export in a dev build
    void appendContextMenu(Menu* menu) override {
        const bool devBuild = hi::util::isDevVersion(pluginInstance->version);
        std::function<void()> exportLayout;
        if (devBuild) exportLayout = [this]{ PanelExport::exportPanelSnapshot(this, "PolyQuanta"); };
        appendModuleMenu(menu, dynamic_cast<PolyQuanta*>(module), devBuild, exportLayout);
    }
};


Model* modelPolyQuanta = createModel<PolyQuanta, PolyQuantaWidget>("PolyQuanta");