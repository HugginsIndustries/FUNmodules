/**
 * @file PolyQuanta.hpp
 * @author Christian Huggins (hugginsindustry@gmail.com)
 * @brief PolyQuanta — 16-channel polyphonic Swiss-army quantizer with slew/offset processor, musical quantizer (pre/post),
 *        dual-mode globals, syncable randomization, strum, range conditioning, and pop-free poly fades.
 * @license GPL-3.0-or-later
 * @sdk VCV Rack 2.6.6
 * @ingroup FUNmodules
 * 
 * @copyright
 * Copyright (c) 2025 Huggins Industries
 * 
 * @details
 * This header file contains the forward declarations and includes needed for the PolyQuanta module.
 **/

 #pragma once

 #include <rack.hpp> // Include the Rack SDK
#include "plugin.hpp" // Include the main plugin header which provides access to VCV Rack's Module class and basic types
#include "core/PolyQuantaCore.hpp" // Core DSP functionality
#include "core/QuantaSettings.hpp" // Every setting but the tuning, which the module and its menus use directly
#include "core/TuningModel.hpp" // The tuning, root and scale, whose every writer publishes the quantizer's table
#include "core/SettingsJson.hpp" // Every setting's patch key
#include "core/QuantLatch.hpp" // Per-channel quantizer latch (moved out of process())
#include "core/Slew.hpp" // Per-channel slew stage and the slew-time knob taper
#include "core/KnobMaps.hpp" // The attenuverter gain and the Randomize time's taper and clock ratios
#include "core/ScaleDefs.hpp" // Centralized musical scale definitions
#include "core/ScaleMask.hpp" // Scale mask degrees and the notes they name
#include "core/TuningPresets.hpp" // The built-in non-octave, just-intonation and historical tunings
#include "core/CentsText.hpp" // Cents shown to two decimals
#include "core/Strum.hpp" // Strum timing functionality for creating delays between polyphonic channels
#include "core/ui/Quantities.hpp" // UI quantity classes for parameter display and input parsing
#include "core/ui/MenuHelpers.hpp" // UI menu helper functions for creating consistent context menus
#include "core/ui/PanelExport.hpp" // The panel layout export, a dev build's tool

 using namespace rack;

// Forward declaration of the main module class
struct PolyQuanta;

// Forward declaration of the widget class
struct PolyQuantaWidget;

// External model declaration (defined in PolyQuanta.cpp)
extern Model* modelPolyQuanta;