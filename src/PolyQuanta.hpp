/**
 * @file PolyQuanta.hpp
 * @author Christian Huggins (hugginsindustry@gmail.com)
 * @brief PolyQuanta — 8-channel polyphonic Swiss-army quantizer with slew/offset processor, musical quantizer (pre/post),
 *        strum, and pop-free poly fades.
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
#include "core/DevVersion.hpp"     // Whether this is a dev build, which shows the developer's tools
#include "core/QuantaSettings.hpp" // Every setting but the tuning, which the module and its menus use directly
#include "core/TuningModel.hpp" // The tuning, root and scale, whose every writer publishes the quantizer's table
#include "core/ChannelNames.hpp" // Each channel's name, which its display shows and its knobs and jacks are named after
#include "core/DisplayColors.hpp" // Each channel's color and the global strip's, which light the displays and the rings' CV
#include "core/SettingsJson.hpp" // Every setting's patch key
#include "core/QuantaEngine.hpp" // The per-sample chain: slews, latches, strum and the width fade
#include "core/Gate.hpp" // Each CHANGE jack's gate
#include "core/ChannelInputs.hpp" // Each channel's input from its own IN, POLY IN or spreading, and Auto's width
#include "core/OutputUnits.hpp" // The readouts' units, Hertz or cents, and the text they show
#include "core/ui/Quantities.hpp" // UI quantity classes for parameter display and input parsing
#include "core/ui/MenuHelpers.hpp" // UI menu helper functions for creating consistent context menus
#include "core/ui/SharedModuleWidget.hpp" // The widget every module's derives from, which looks switched off while bypassed
#include "core/ui/QuantizerMenus.hpp" // The Quantization section's menus
#include "core/ui/PresetMenus.hpp" // The presets of its own: their recall and save, and the PRESET box's menu
#include "core/ui/ChannelMenus.hpp" // The knobs' menus for the channels' settings, and the channel display's copy
#include "core/ui/PanelExport.hpp" // The panel layout export, a dev build's tool
#include "core/ui/PanelLayout.hpp" // The panel as one table of mm positions, and the sections and labels drawn from it
#include "core/ui/PanelComponents.hpp" // The plugin's own knob, jack, screw, light, switch and button
#include "core/ui/PanelMenus.hpp" // The Panel section's Theme item, which every module shares, "Color ▸" and "Output units ▸"
#include "core/ui/LitDisplays.hpp" // The lit displays' text and light strips

 using namespace rack;

// Forward declaration of the main module class
struct PolyQuanta;

// Forward declaration of the widget class
struct PolyQuantaWidget;

// External model declaration (defined in PolyQuanta.cpp)
extern Model* modelPolyQuanta;