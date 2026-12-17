/**
 * @file plugin.cpp
 * @author Christian Huggins (hugginsindustry@gmail.com)
 * @brief Plugin for VCV Rack 2 :)
 * @license GPL-3.0-or-later
 * @sdk VCV Rack 2.6.6
 * @ingroup FUNmodules
 * 
 * @copyright
 * Copyright (c) 2025 Huggins Industries
 * 
 * @details
 * This is the plugin.cpp file for the FUNmodules collection.
 * It registers the modules with VCV Rack 2, and keeps the plugin's own settings, the default panel theme, in Rack's
 * settings.
 **/

#include "plugin.hpp"
#include "core/PanelTheme.hpp"
#include "core/SettingsJson.hpp"
#include "core/ThemeLibrary.hpp"
#include "core/ui/RackFiles.hpp"
#include "core/ui/UserThemes.hpp"


Plugin* pluginInstance;


void init(Plugin* p) {
	pluginInstance = p;

	// The shipped themes, res/themes's files in its index.json's order, then the user's, from their themes folder in
	// Rack's user folder, read before Rack loads the plugin's settings and any module, after this returns, so the
	// default theme and every module's pick draw their files from the first frame (Themes users build in
	// docs/design.md), through Rack, which reads a folder whose path isn't in Windows's code page too. A file that can't
	// be read or isn't a theme is left out of the menus and logged, and a pick of it shows the default's look.
	for (const std::string& reason : hi::ui::loadShippedThemes(asset::plugin(p, "res/themes"), hi::ui::readText))
		WARN("FUNmodules theme files: %s", reason.c_str());
	for (const std::string& reason : hi::ui::readUserThemes())
		WARN("FUNmodules user theme files: %s", reason.c_str());

	// Add modules here
	// p->addModel(modelMyModule);
	p->addModel(modelPolyQuanta);
	p->addModel(modelBlank);
	//p->addModel(modelPolyQuantaXL); // future expansion
	// Any other plugin initialization may go here.
	// As an alternative, consider lazy-loading assets and lookup tables when your module is created to reduce startup times of Rack.
}

// The plugin's settings, which Rack keeps in its settings under settings["pluginSettings"]["FUNmodules"] (the SDK's
// include/plugin/callbacks.hpp): the default panel theme of every module on Default (Panel theme in docs/design.md).
json_t* settingsToJson() {
	json_t* rootJ = json_object();
	hi::dsp::defaultThemeToJson(rootJ, hi::ui::defaultTheme());
	return rootJ;
}

// Called once Rack's settings hold the plugin's, so until then the default stays Orange in Auto.
void settingsFromJson(json_t* rootJ) {
	hi::ui::Theme theme = hi::ui::defaultTheme();
	hi::dsp::defaultThemeFromJson(rootJ, theme);
	hi::ui::setDefaultTheme(theme);
}
