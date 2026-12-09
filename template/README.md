# VCV Rack 2 Module Template

This template provides a complete starting point for creating new VCV Rack 2 modules, based on the structure and patterns used in the FUNmodules collection (specifically PolyQuanta).

## Files Included

- `TemplateModule.cpp` - Main module implementation with DSP processing
- `TemplateModule.hpp` - Header file with forward declarations and the model's `extern`
- `TemplateModule.svg` - A blank panel to start from
- `README.md` - This documentation file
- `TEMPLATE_OVERVIEW.md` - A summary of the template

## Quick Start

1. **Copy the template's `.cpp` and `.hpp`** to `src/`, and its `.svg` to `res/`
2. **Rename the files** to match your module name:
   - `TemplateModule.cpp` → `YourModule.cpp`
   - `TemplateModule.hpp` → `YourModule.hpp`
3. **Update the class names** throughout the files:
   - `TemplateModule` → `YourModule`
   - `TemplateModuleWidget` → `YourModuleWidget`
4. **Update the file headers** with your information
5. **Register your module**: declare `extern Model* modelYourModule;` in `src/plugin.hpp`, add `p->addModel(modelYourModule);` in `src/plugin.cpp`, and add the module to `plugin.json`'s `modules`
6. **Rename the panel** to `res/YourModule.svg` and draw your panel on it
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

- **Constructor** - UI layout and component placement
- **Coordinate System** - Millimeter-based positioning for scalability
- **Context Menu** - Right-click menu for advanced controls

### Key Features

- **Proper VCV Rack 2 Integration** - Uses correct APIs and patterns
- **Scalable UI Layout** - Millimeter-based coordinates that scale with HP size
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

Update the widget constructor to place your components:

```cpp
// Add your components
addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(cxMM, yKnobMM)), module, YourModule::NEW_KNOB_PARAM));
addInput(createInputCentered<PJ301MPort>(mm2px(Vec(cxMM, yInputMM)), module, YourModule::NEW_INPUT));
addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(cxMM, yOutputMM)), module, YourModule::NEW_OUTPUT));
addChild(createLightCentered<MediumLight<RedLight>>(mm2px(Vec(cxMM, yLEDMM)), module, YourModule::NEW_LIGHT));
```

### 6. State Persistence

Add your module state to the JSON methods:

```cpp
json_t* dataToJson() override {
    json_t* root = json_object();
    json_object_set_new(root, "someOption", json_boolean(someOption));
    return root;
}

void dataFromJson(json_t* root) override {
    json_t* someOptionJ = json_object_get(root, "someOption");
    if (someOptionJ) someOption = json_boolean_value(someOptionJ);
}
```

### 7. Context Menu

Add advanced controls to the context menu with the shared items in `src/core/ui/MenuHelpers.hpp`, which keep the menu open when a setting is clicked, as **Menus stay open** in `docs/design.md` describes. Open a `ModuleScope` before them, so each change from them is one step in Rack's undo history and they do nothing once the module is gone, as **Menu changes undo** describes:

```cpp
#include "core/ui/MenuHelpers.hpp"

void appendContextMenu(Menu* menu) override {
    YourModule* module = dynamic_cast<YourModule*>(this->module);
    if (!module) return;
    hi::ui::menu::ModuleScope owner(module);    // the items below belong to the module

    menu->addChild(new MenuSeparator);
    menu->addChild(hi::ui::menu::createBoolPtrItem("Some Option", &module->someOption));
}
```

## Building Your Module

1. **Register it** - The `Makefile` builds every `.cpp` in `src/`, so a new module needs only its registration, as Quick Start's step 5 says
2. **Create Panel SVG** - Design your module panel in SVG format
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
