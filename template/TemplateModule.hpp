/**
 * @file TemplateModule.hpp
 * @author Your Name (your.email@example.com)
 * @brief TemplateModule header - A blank VCV Rack 2 module template
 * @license GPL-3.0-or-later
 * @sdk VCV Rack 2.6.6
 * @ingroup FUNmodules
 * 
 * @copyright
 * Copyright (c) 2025 Your Name
 * 
 * @details
 * This header file contains the forward declarations and includes needed for
 * the TemplateModule. It follows the same pattern as PolyQuanta.hpp and other
 * modules in the FUNmodules collection.
 */

#pragma once

#include <rack.hpp>
#include "plugin.hpp" // pluginInstance, which the module uses for its panel

using namespace rack;

// Forward declarations
struct TemplateModule;
struct TemplateModuleWidget;

// External model declaration (defined in TemplateModule.cpp)
extern Model* modelTemplateModule;
