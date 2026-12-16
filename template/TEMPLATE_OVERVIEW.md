# VCV Rack 2 Module Template - Complete Overview

This template provides everything needed to create a new VCV Rack 2 module, for the FUNmodules collection.

## 📁 Template Structure

```
template/
├── TemplateModule.cpp          # Main module implementation
├── TemplateModule.hpp          # Header file with declarations
├── README.md                   # Detailed documentation
└── TEMPLATE_OVERVIEW.md        # This overview file
```

## 🚀 Quick Start

Follow `README.md`'s Quick Start: copy the files into `src/`, rename them and their classes, register the module, and set its panel's width.


## 📋 What's Included

### Core Module Files
- **Complete Module Class** - Full VCV Rack 2 module implementation
- **Widget Class** - UI layout and interaction handling
- **Parameter System** - A knob and a button with proper configuration
- **Input/Output System** - Jacks with proper signal handling
- **Light System** - LEDs and status indicators
- **JSON Persistence** - Save/load module state in patches
- **Context Menu** - Right-click menu for advanced controls
- **Shared Widget** - `SharedModuleWidget`, so a bypassed module looks switched off, its light layer dark, which needs at least one thing on the light layer, such as the status light
- **Shared Panel** - A plain background in the module's theme, drawn in code, screws the panel places by its width and joins with those of its set's FUNmodules modules, as a main module, and "Theme ▸" in its menu, as every FUNmodules module has them. The plugin's panels are drawn in code: panel art in each theme would need shared support for it first

### Design Features
- **Scalable UI** - Millimeter-based coordinates that scale with HP size
- **Professional Layout** - Follows VCV Rack design patterns
- **Comprehensive Comments** - Detailed documentation throughout
- **Error Handling** - Proper null checks and validation
- **Thread Safety** - Correct audio/UI thread separation

## 🎯 Key Features

### Based on PolyQuanta Structure
- **Proven Architecture** - Uses the same patterns as the successful PolyQuanta module
- **Professional Quality** - Follows VCV Rack best practices
- **Comprehensive Documentation** - Detailed comments and examples
- **Modular Design** - Easy to extend and customize

### VCV Rack 2 Compatible
- **Rack 2 APIs** - Uses the Rack 2 SDK the plugin builds against
- **Proper Integration** - Correct module registration and lifecycle
- **Performance Optimized** - Alloc-free audio processing
- **Cross-Platform** - Works on Windows, macOS, and Linux

### Developer Friendly
- **Clear Structure** - Well-organized code with logical sections
- **Easy Customization** - Simple to modify and extend
- **Comprehensive Examples** - Shows how to implement common features
- **Best Practices** - Follows VCV Rack development guidelines

## 🔧 Customization Guide

`README.md`'s Customization Guide shows how to add parameters, inputs, outputs, lights, DSP, layout, state and menu items.


## 📚 Documentation

### README.md
- Complete usage guide
- Customization instructions
- Best practices

### Code Comments
- Detailed function documentation
- Parameter explanations
- Usage examples
- Implementation notes

### Examples
- Basic module implementation
- Advanced features
- Common patterns
- Best practices

## 🛠️ Development Workflow

Set up the module as `README.md`'s Quick Start says, then design its panel, implement it, build it, and load it in VCV Rack to try each control.


## 🎨 Design Patterns

### Module Structure
```cpp
struct YourModule : Module {
    // Enums for all UI elements
    enum ParamId { ... };
    enum InputId { ... };
    enum OutputId { ... };
    enum LightId { ... };
    
    // DSP state variables
    // Configuration options
    // Constructor
    // JSON persistence
    // Process method
};
```

### Widget Structure
```cpp
struct YourModuleWidget : hi::ui::SharedModuleWidget {
    // Constructor with UI layout
    // Coordinate system setup
    // Component placement
    // Context menu
};
```

### Coordinate System
- **Millimeter-based** - Consistent with Rack's `mm2px` and panel SVGs
- **Centered layout** - Scales with HP size changes, between the 1 HP side margins every FUNmodules module with controls keeps
- **Professional spacing** - Follows Eurorack standards

## 🔍 Quality Assurance

### Code Quality
- **Comprehensive Comments** - Every function documented
- **Error Handling** - Proper null checks and validation
- **Thread Safety** - Correct audio/UI separation
- **Performance** - Alloc-free audio processing

### Testing
- **Build Validation** - Compilation and linking
- **Runtime Testing** - Functionality in VCV Rack

### Documentation
- **Complete Guides** - Setup, customization, and usage
- **Code Examples** - Real implementations
- **Best Practices** - VCV Rack development guidelines

## 🚀 Getting Started

Start with `README.md`'s Quick Start.


## 📞 Support

- **Documentation** - Comprehensive guides included
- **Examples** - Real code examples throughout
- **Best Practices** - VCV Rack development guidelines
- **Community** - VCV Rack developer community

## 📄 License

This template is provided under the GPL-3.0-or-later license, same as the FUNmodules collection.

---

**Happy coding! 🎛️**

Create amazing VCV Rack modules with this professional template based on the proven FUNmodules architecture.
