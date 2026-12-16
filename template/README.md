# VCV Rack 2 Module Template

This template provides a complete starting point for creating new VCV Rack 2 modules, based on the structure and patterns used in the FUNmodules collection (specifically PolyQuanta).

## Files Included

- `TemplateModule.cpp` - Main module implementation with DSP processing
- `TemplateModule.hpp` - Header file with forward declarations and the model's `extern`
- `README.md` - This documentation file
- `TEMPLATE_OVERVIEW.md` - A summary of the template

## Quick Start

1. **Copy the template's `.cpp` and `.hpp`** to `src/`
2. **Rename the files** to match your module name:
   - `TemplateModule.cpp` → `YourModule.cpp`
   - `TemplateModule.hpp` → `YourModule.hpp`
3. **Update the class names** throughout the files:
   - `TemplateModule` → `YourModule`
   - `TemplateModuleWidget` → `YourModuleWidget`
4. **Update the file headers** with your information
5. **Register your module**: declare `extern Model* modelYourModule;` in `src/plugin.hpp`, add `p->addModel(modelYourModule);` in `src/plugin.cpp`, and add the module to `plugin.json`'s `modules`
6. **Set the panel's width** in the widget's `kWidthHp`: its plain background, in the module's theme, and its screws, which the panel places, follow it
7. **Implement your DSP logic** in the `process()` method
8. **Update the widget layout** in the widget constructor

## Template Structure

### Module Class (`TemplateModule`)

The module class contains:

- **Parameter/Input/Output/Light Enums** - Define all UI elements
- **DSP State Variables** - Runtime processing state
- **Configuration Options** - User-configurable settings
- **Constructor** - Parameter configuration
- **JSON Methods** - State persistence (`dataToJson`/`dataFromJson`)
- **Process Method** - Main DSP processing loop

### Widget Class (`TemplateModuleWidget`)

The widget class contains:

- **The panel every FUNmodules module shares** - A plain background in the module's theme, drawn in code, with its screws, which the panel places by its width and joins with the FUNmodules modules of its set, all from `ThemedPanel` in `src/core/ui/PanelLayout.hpp`, so a new module adds no screws of its own. The rule for where screws go is shared too, in `src/core/PanelScrews.hpp`, and the rule for which modules join, in `src/core/PanelSets.hpp`. The template's module joins as a main module that no expander fits, `PanelJoin::main(kNoPanelKind)`, until it has a kind of its own there
- **The widget every FUNmodules module shares** - `SharedModuleWidget` in `src/core/ui/SharedModuleWidget.hpp`, which the widget derives from, so a bypassed module looks switched off: its panel unfaded and its light layer dark (**Bypass** in `docs/design.md`). Every module with controls needs at least one thing on the light layer, such as the template's status light, a lit display or a knob ring, so its bypass shows
- **Constructor** - UI layout and component placement
  - The jacks are the plugin's own, `PanelJack`, as the screws the panel places are. The knob, the button and the light are still Rack's own, `RoundBlackKnob`, `LEDButton` and `MediumLight`: the plugin's knob is trimpot-sized, its lights are Rack's (**Component art** in `docs/design.md`), and its button's look isn't settled (**Switches and buttons**).
- **Coordinate System** - Millimeter-based positioning for scalability
- **Context Menu** - Right-click menu for advanced controls, ending with the Panel section's shared "Theme ▸", the module's pick of its theme's color and mode, which its patch saves, and the plugin's default's

### Key Features

- **Proper VCV Rack 2 Integration** - Uses correct APIs and patterns
- **Scalable UI Layout** - Millimeter-based coordinates that scale with HP size, every control inside the 1 HP side margins every FUNmodules module with controls keeps (Side margins in `docs/design.md`)
- **JSON State Persistence** - Saves/loads module state in patches
- **Context Menu System** - Advanced controls via right-click menu
- **Comprehensive Documentation** - Detailed comments throughout
- **Error Handling** - Proper null checks and validation

## Customization Guide

### 1. Parameters

Add parameters to the `ParamId` enum:

```cpp
enum ParamId {
    KNOB_PARAM,             // Existing
    BUTTON_PARAM,           // Existing
    NEW_KNOB_PARAM,         // Add new parameters here
    NEW_SWITCH_PARAM,
    PARAMS_LEN
};
```

Configure them in the constructor:

```cpp
configParam(NEW_KNOB_PARAM, 0.f, 10.f, 5.f, "New knob", "V");
configSwitch(NEW_SWITCH_PARAM, 0.f, 1.f, 0.f, "New switch", {"Off", "On"});
```

### 2. Inputs/Outputs

Add inputs/outputs to their respective enums:

```cpp
enum InputId { 
    IN_INPUT,               // Existing
    NEW_INPUT,              // Add new inputs here
    INPUTS_LEN
};

enum OutputId { 
    OUT_OUTPUT,             // Existing
    NEW_OUTPUT,             // Add new outputs here
    OUTPUTS_LEN
};
```

Configure them in the constructor:

```cpp
configInput(NEW_INPUT, "New input");
configOutput(NEW_OUTPUT, "New output");
```

### 3. Lights

Add lights to the `LightId` enum:

```cpp
enum LightId { 
    LED_LIGHT,              // Existing
    NEW_LIGHT,              // Add new lights here
    LIGHTS_LEN
};
```

Configure them in the constructor:

```cpp
configLight(NEW_LIGHT, "New light");
```

### 4. DSP Processing

Implement your audio processing in the `process()` method:

```cpp
void process(const ProcessArgs& args) override {
    // Get input signals
    float input = inputs[IN_INPUT].getVoltage();
    
    // Get parameter values
    float knobValue = params[KNOB_PARAM].getValue();
    
    // Your DSP processing here
    float output = input * knobValue;
    
    // Set output signals
    outputs[OUT_OUTPUT].setVoltage(output);
    
    // Update lights
    lights[LED_LIGHT].setBrightness(output > 0.f ? 1.f : 0.f);
}
```

### 5. UI Layout

Update the widget constructor to place your components, each between `leftMM` and `rightMM`, the inner edges of the 1 HP side margins, which the module check checks for the template's own controls:

```cpp
// Add your components
addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(cxMM, yKnobMM)), module, YourModule::NEW_KNOB_PARAM));
addInput(createInputCentered<hi::ui::layout::PanelJack>(mm2px(Vec(cxMM, yInputMM)), module, YourModule::NEW_INPUT));
addOutput(createOutputCentered<hi::ui::layout::PanelJack>(mm2px(Vec(cxMM, yOutputMM)), module, YourModule::NEW_OUTPUT));
addChild(createLightCentered<MediumLight<RedLight>>(mm2px(Vec(cxMM, yLEDMM)), module, YourModule::NEW_LIGHT));
```

### 6. State Persistence

Add your module state to the JSON methods, beside the panel's theme, `panelTheme`, its color and mode, which the module has from `hi::ui::ThemePick` and every module saves through `src/core/SettingsJson.hpp`, and return each setting to a new module's in `onReset`, Rack's Initialize, the theme to Default included, as **Initialize** in `docs/design.md` says:

```cpp
json_t* dataToJson() override {
    json_t* root = json_object();
    hi::dsp::panelThemeToJson(root, panelTheme);
    json_object_set_new(root, "someOption", json_boolean(someOption));
    return root;
}

void dataFromJson(json_t* root) override {
    hi::dsp::panelThemeFromJson(root, panelTheme);
    json_t* someOptionJ = json_object_get(root, "someOption");
    if (someOptionJ) someOption = json_boolean_value(someOptionJ);
}

void onReset(const ResetEvent& e) override {
    panelTheme = hi::ui::Theme();
    someOption = false;
    Module::onReset(e);
}
```

### 7. Context Menu

Add advanced controls to the context menu with the shared items in `src/core/ui/MenuHelpers.hpp`, which keep the menu open when a setting is clicked, as **Menus stay open** in `docs/design.md` describes. Open a `ModuleScope` before them, so each change from them is one step in Rack's undo history and they do nothing once the module is gone, as **Menu changes undo** describes. End with the shared Panel section, which holds "Theme ▸" and opens its own `ModuleScope`:

```cpp
#include "core/ui/MenuHelpers.hpp"
#include "core/ui/PanelMenus.hpp"

void appendContextMenu(Menu* menu) override {
    YourModule* module = dynamic_cast<YourModule*>(this->module);
    if (!module) return;
    hi::ui::menu::ModuleScope owner(module);    // the items below belong to the module

    hi::ui::menu::addSection(menu, "Options");
    menu->addChild(hi::ui::menu::createBoolPtrItem("Some Option", &module->someOption));

    hi::ui::appendPanelSection(menu, module);   // the Panel section, with "Theme ▸"
}
```

## Building Your Module

1. **Register it** - The `Makefile` builds every `.cpp` in `src/`, so a new module needs only its registration, as Quick Start's step 5 says
2. **Lay out the panel in code** - Place the controls, and draw the labels and sections over the plain background, as PolyQuanta does (`src/core/ui/PanelLayout.hpp`). The plugin's panels are drawn in code: panel art in each theme would need shared support for it first
3. **Test in Rack** - Load and test your module in VCV Rack
4. **Debug** - Use the debug console and logging for troubleshooting

## Best Practices

- **Keep DSP Alloc-Free** - Avoid memory allocation in the audio thread
- **Use Proper Threading** - UI updates only in the UI thread
- **Validate Inputs** - Check for null pointers and valid ranges
- **Document Everything** - Add comprehensive comments
- **Follow Naming Conventions** - Use consistent naming patterns
- **Test Thoroughly** - Test all features and edge cases

## Resources

- [VCV Rack 2 Developer Documentation](https://vcvrack.com/manual/PluginDevelopmentTutorial)
- [FUNmodules Repository](https://github.com/HugginsIndustries/FUNmodules) - Reference implementation
- [VCV Community Forum](https://community.vcvrack.com/) - Developer support

## License

This template is provided under the GPL-3.0-or-later license, same as the FUNmodules collection.
