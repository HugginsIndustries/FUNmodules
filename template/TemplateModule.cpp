/**
 * @file TemplateModule.cpp
 * @author Your Name (your.email@example.com)
 * @brief TemplateModule — A blank VCV Rack 2 module template
 * @license GPL-3.0-or-later
 * @sdk VCV Rack 2.6.6
 * @ingroup FUNmodules
 * 
 * @copyright
 * Copyright (c) 2025 Your Name
 * 
 * @details
 * # Purpose & Design
 * This is a blank template for creating new VCV Rack 2 modules. It includes:
 * - Complete module structure with parameter, input, output, and light enums
 * - Basic DSP processing framework
 * - Widget layout system with proper coordinate management
 * - Context menu system for advanced controls
 * - JSON state persistence
 * - The panel every FUNmodules module shares: a plain background in the module's theme, drawn in code, its screws
 *   placed by its width, a margin of the background 1 HP wide down each side that every control stays inside, and
 *   "Theme ▸" in its menu's Panel section (Panel theme, Panel screws and Side margins in docs/design.md)
 * - Proper VCV Rack 2 integration
 *
 * ## Usage
 * 1. Copy this template to your new module directory
 * 2. Rename TemplateModule to your module name
 * 3. Update the file header with your information
 * 4. Modify parameters, inputs, outputs, and lights as needed
 * 5. Implement your DSP logic in the process() method
 * 6. Update the widget layout in the constructor
 * 7. Register your module in plugin.hpp, plugin.cpp and plugin.json
 *
 * ## Signal Flow
 * `Input → [Your DSP Processing] → Output`
 *
 * # Ports
 * **Inputs**
 * - `IN_INPUT` — Main input signal
 *
 * **Outputs**
 * - `OUT_OUTPUT` — Main output signal
 *
 * **Params**
 * - `KNOB_PARAM` — Main control knob
 * - `BUTTON_PARAM` — Momentary button
 *
 * **Lights**
 * - `LED_LIGHT` — Status indicator LED
 */

#include "TemplateModule.hpp"
#include "core/SettingsJson.hpp"      // Every patch key, the panel's theme among them
#include "core/ui/MenuHelpers.hpp"    // The shared menu items, which keep the menu open and record undo steps
#include "core/ui/PanelComponents.hpp" // The plugin's jack, in its panel theme's colors
#include "core/ui/PanelLayout.hpp"    // The plain themed panel and the screws
#include "core/ui/PanelMenus.hpp"     // "Theme ▸"
#include "core/ui/SharedModuleWidget.hpp" // The widget every module's derives from, which looks switched off while bypassed

using namespace rack;

// -----------------------------------------------------------------------------
// PARAMETER QUANTITY CLASSES - Custom parameter behaviors
// -----------------------------------------------------------------------------

/**
 * @brief Custom parameter quantity for specialized knob behaviors
 * @note Add custom parameter quantities here as needed for your module
 */
struct TemplateQuantity : ParamQuantity {
    // Override methods here for custom parameter behavior
    // Example: custom display formatting, snap modes, etc.
};

// -----------------------------------------------------------------------------
// MODULE CLASS - Main DSP processing and state management
// -----------------------------------------------------------------------------

// Its pick of its panel's theme, panelTheme, which a patch saves, is hi::ui::ThemePick's (Panel theme in
// docs/design.md).
struct TemplateModule : Module, hi::ui::ThemePick {
    // Parameter enumeration - defines all knobs, buttons, and controls
    enum ParamId {
        // Main control parameters
        KNOB_PARAM,             // Primary control knob
        BUTTON_PARAM,           // Momentary button
        
        PARAMS_LEN              // Total count of parameters
    };
    
    // Input enumeration - defines all input jacks
    enum InputId { 
        IN_INPUT,               // Main input signal
        INPUTS_LEN              // Total count of inputs
    };
    
    // Output enumeration - defines all output jacks
    enum OutputId { 
        OUT_OUTPUT,             // Main output signal
        OUTPUTS_LEN             // Total count of outputs
    };

    // Light enumeration - defines all LED indicators
    enum LightId { 
        LED_LIGHT,              // Status indicator LED
        LIGHTS_LEN              // Total count of lights
    };

    // ═══════════════════════════════════════════════════════════════════════════
    // DSP STATE VARIABLES - Runtime processing state for audio computation
    // ═══════════════════════════════════════════════════════════════════════════
    
    // Add your DSP state variables here
    // Examples:
    // dsp::SlewLimiter slewLimiter;
    // float lastValue = 0.f;
    // dsp::SchmittTrigger trigger;
    
    // ═══════════════════════════════════════════════════════════════════════════
    // MODULE CONFIGURATION OPTIONS - User-configurable behavior settings
    // ═══════════════════════════════════════════════════════════════════════════
    
    // Add your module configuration options here
    // Examples:
    // bool someOption = false;
    // int someMode = 0;
    // float someValue = 1.f;


    // ═══════════════════════════════════════════════════════════════════════════
    // CONSTRUCTOR - Initialize module and configure parameters
    // ═══════════════════════════════════════════════════════════════════════════
    
    TemplateModule() {
        // Configure VCV Rack module with total counts of each component type
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

        // Configure parameters
        configParam(KNOB_PARAM, 0.f, 1.f, 0.5f, "Main knob", "");
        configButton(BUTTON_PARAM, "Button");
        
        // Configure inputs
        configInput(IN_INPUT, "Input");
        
        // Configure outputs  
        configOutput(OUT_OUTPUT, "Output");
        
        // Configure lights
        configLight(LED_LIGHT, "Status LED");
    }

    // ═══════════════════════════════════════════════════════════════════════════
    // JSON STATE PERSISTENCE - Save and restore module state
    // ═══════════════════════════════════════════════════════════════════════════
    
    /**
     * @brief Save module state to JSON for patch persistence
     * @param root JSON object to save state to
     */
    json_t* dataToJson() override {
        json_t* root = json_object();
        hi::dsp::panelThemeToJson(root, panelTheme);

        // Save your module state here
        // Examples:
        // json_object_set_new(root, "someOption", json_boolean(someOption));
        // json_object_set_new(root, "someMode", json_integer(someMode));
        // json_object_set_new(root, "someValue", json_real(someValue));
        
        return root;
    }

    /**
     * @brief Load module state from JSON for patch restoration
     * @param root JSON object containing saved state
     */
    void dataFromJson(json_t* root) override {
        hi::dsp::panelThemeFromJson(root, panelTheme);

        // Load your module state here
        // Examples:
        // json_t* someOptionJ = json_object_get(root, "someOption");
        // if (someOptionJ) someOption = json_boolean_value(someOptionJ);
        // 
        // json_t* someModeJ = json_object_get(root, "someMode");
        // if (someModeJ) someMode = json_integer_value(someModeJ);
        // 
        // json_t* someValueJ = json_object_get(root, "someValue");
        // if (someValueJ) someValue = json_real_value(someValueJ);
    }

    /**
     * @brief Rack's Initialize: every setting back to a new module's, the panel's theme to Default (Initialize in
     * docs/design.md), then every param
     */
    void onReset(const ResetEvent& e) override {
        panelTheme = hi::ui::Theme();
        // Reset your module configuration options here
        Module::onReset(e);
    }

    // ═══════════════════════════════════════════════════════════════════════════
    // DSP PROCESSING - Main audio processing function
    // ═══════════════════════════════════════════════════════════════════════════
    
    /**
     * @brief Main DSP processing function - called every audio sample
     * @param args Processing arguments containing sample rate, etc.
     */
    void process(const ProcessArgs& args) override {
        // Get input signal
        float input = inputs[IN_INPUT].getVoltage();
        
        // Get parameter values
        float knobValue = params[KNOB_PARAM].getValue();
        bool buttonPressed = params[BUTTON_PARAM].getValue() > 0.f;
        
        // Your DSP processing goes here
        float output = input * knobValue;  // Simple example: multiply by knob value
        
        // Apply button effect if pressed
        if (buttonPressed) {
            output *= 2.f;  // Example: double the signal when button is pressed
        }
        
        // Set output signal
        outputs[OUT_OUTPUT].setVoltage(output);
        
        // Update lights
        lights[LED_LIGHT].setBrightness(buttonPressed ? 1.f : 0.f);
    }
};

// -----------------------------------------------------------------------------
// WIDGET CLASS - User interface layout and interaction
// -----------------------------------------------------------------------------

// It derives from the plugin's shared module widget, as every module's widget does, so the module looks switched off
// while it's bypassed: nothing fades, and its light layer goes dark (Bypass in docs/design.md). That shows only if the
// module draws something on the light layer, as this one's status LED does, so a module with controls keeps at least
// one thing there, such as a light or a lit display.
struct TemplateModuleWidget : hi::ui::SharedModuleWidget {
    // The panel's width in HP
    static constexpr int kWidthHp = 8;

    /**
     * @brief Constructor - builds the complete user interface layout
     * @param module Pointer to the TemplateModule instance (can be null for library browser)
     */
    TemplateModuleWidget(TemplateModule* module) {
        setModule(module);
        
        // The panel: a plain background in the theme the module's pick shows, drawn in code, which follows a change
        // of the pick or the plugin's default at once. The plugin's panels are drawn in code: draw the labels and
        // sections over it, as PolyQuanta does (src/core/ui/PanelLayout.hpp). Panel art in each theme would need
        // shared support for it first, since ThemedPanel draws only the plain background. The panel places the
        // screws too, by its width and joined with the FUNmodules modules of its set (Panel screws and Joined panels
        // in docs/design.md). The module is a main module, which no expander fits until it has its own kind in
        // src/core/PanelSets.hpp; an expander passes PanelJoin::expander instead, and a module like Blank
        // PanelJoin::blank.
        setPanel(new hi::ui::layout::ThemedPanel(kWidthHp, module, hi::ui::PanelJoin::main(hi::ui::kNoPanelKind)));

        // ───────────────────────────────────────────────────────────────────────────────────────
        // UI Layout Coordinate System and Placement Constants
        // ───────────────────────────────────────────────────────────────────────────────────────
        // All component positions are defined in millimeters, and every control sits between leftMM and rightMM:
        // every FUNmodules module with controls keeps a margin of its panel's background 1 HP wide down each side, so
        // the background shows all the way round its controls and sections (Side margins in docs/design.md). The
        // coordinate system is centered horizontally (cxMM) and follows kWidthHp, requiring no code edits when
        // changing HP size.
        // ───────────────────────────────────────────────────────────────────────────────────────

        // The side margins' inner edges, and the middle between them
        const float leftMM = hi::ui::layout::kSideMarginMM;
        const float rightMM = (float)kWidthHp * hi::ui::layout::kHpMM - hi::ui::layout::kSideMarginMM;
        const float cxMM = (leftMM + rightMM) * 0.5f;
        
        // Layout constants (adjust these for your module)
        const float yKnobMM = 30.0f;                                            // Knob Y position
        const float yButtonMM = 50.0f;                                          // Button Y position
        const float yInputMM = 80.0f;                                           // Input jack Y position
        const float yOutputMM = 100.0f;                                         // Output jack Y position
        const float yLEDMM = 60.0f;                                             // LED Y position
        const float dxLEDMM = 10.0f;                                            // LED X offset from center, inside rightMM

        // ───────────────────────────────────────────────────────────────────────────────────────
        // Control Elements - Knobs, Buttons, Switches
        // ───────────────────────────────────────────────────────────────────────────────────────
        
        // Main control knob
        addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(cxMM, yKnobMM)), module, TemplateModule::KNOB_PARAM));
        
        // Button
        addParam(createParamCentered<LEDButton>(mm2px(Vec(cxMM, yButtonMM)), module, TemplateModule::BUTTON_PARAM));

        // ───────────────────────────────────────────────────────────────────────────────────────
        // Input/Output Jacks
        // ───────────────────────────────────────────────────────────────────────────────────────
        
        // Input jack, the plugin's, in the color its panel theme gives an input (Component art in docs/design.md)
        addInput(createInputCentered<hi::ui::layout::PanelJack>(mm2px(Vec(cxMM, yInputMM)), module, TemplateModule::IN_INPUT));
        
        // Output jack, the plugin's, in the color its panel theme gives an output
        addOutput(createOutputCentered<hi::ui::layout::PanelJack>(mm2px(Vec(cxMM, yOutputMM)), module, TemplateModule::OUT_OUTPUT));

        // ───────────────────────────────────────────────────────────────────────────────────────
        // Status Lights
        // ───────────────────────────────────────────────────────────────────────────────────────
        
        // Status LED
        addChild(createLightCentered<MediumLight<RedLight>>(mm2px(Vec(cxMM + dxLEDMM, yLEDMM)), module, TemplateModule::LED_LIGHT));
    }

    // ═══════════════════════════════════════════════════════════════════════════
    // CONTEXT MENU - Right-click menu for advanced controls
    // ═══════════════════════════════════════════════════════════════════════════
    
    /**
     * @brief Add context menu items for advanced module controls
     * @param menu Pointer to the context menu being built
     */
    void appendContextMenu(Menu* menu) override {
        TemplateModule* module = dynamic_cast<TemplateModule*>(this->module);
        if (!module) return;

        // Every item below belongs to the module, so each change from them is one undo step for it and they do
        // nothing once it's gone (Menu changes undo in docs/design.md)
        hi::ui::menu::ModuleScope owner(module);

        // Add your context menu items here, each section after hi::ui::menu::addSection(menu, "Its name"), with the
        // shared items from "core/ui/MenuHelpers.hpp", which keep the menu open when a setting is clicked (Menus stay
        // open in docs/design.md).
        // Examples:
        // menu->addChild(hi::ui::menu::createBoolPtrItem("Some Option", &module->someOption));
        //
        // menu->addChild(hi::ui::menu::createSubmenuItem("Some Mode", [=](Menu* sm) {
        //     const char* const labels[] = {"Mode 1", "Mode 2", "Mode 3"};
        //     for (int i = 0; i < 3; ++i)
        //         sm->addChild(hi::ui::menu::createCheckItem(labels[i], "",
        //             [=]() { return module->someMode == i; }, [=]() { module->someMode = i; }));
        // }));

        // The Panel section, last: the shared "Theme ▸", the module's pick and the plugin's default
        hi::ui::appendPanelSection(menu, module);
    }
};

// -----------------------------------------------------------------------------
// MODULE REGISTRATION - Register module with VCV Rack
// -----------------------------------------------------------------------------

Model* modelTemplateModule = createModel<TemplateModule, TemplateModuleWidget>("TemplateModule");
