#pragma once
/*
 * DisplayColors.hpp — a module's display colors (Lit displays and Knob rings in docs/design.md): the global ones under
 * "Display color ▸" and each channel's two picks, with the one place they resolve into the colors each channel lights
 * in, Match theme through the module's theme's file (ThemeLibrary). Rack-free, so the core tests check it. The colors
 * and their picks are in LitColors, their patch keys in SettingsJson, their drawing in ui/LitDisplays and their menu
 * items in ui/PanelMenus and ui/ChannelMenus.
 */
#include "LitColors.hpp"
#include "PanelTheme.hpp"
#include "QuantaSettings.hpp"

namespace hi { namespace ui {
    // The global display colors, "Display color ▸"'s, which a module's patch saves and its PRESET-box presets leave out,
    // as the panel's look (Lit displays, Presets of its own): the display color itself, which lights the global strip,
    // Match theme in a new module; "Channels ▸", what a channel's color on Match global takes, Match global, so a new
    // module's channels all light the display color; and "CV ▸", what a channel's CV color on Match global takes, Match
    // channel.
    struct GlobalColors {
        ColorPick display = ColorPick::MatchTheme;
        ColorPick channels = ColorPick::MatchGlobal;
        ColorPick cv = ColorPick::MatchChannel;
    };

    // A module's display colors (Lit displays, Knob rings): the global ones and each of its `count` channels' two picks,
    // its color, which lights its name, its readout and its knobs' setting arcs, and its CV color, which lights its
    // knobs' CV arcs, both Match global in a new module. A patch and a preset save each channel's picks. UI thread only:
    // the engine never reads them.
    // - `themePick` is the module whose panel theme Match theme follows, set at construction, or none, as in the module
    //   browser, where it follows the plugin's default theme. An assignment would take another's module along with its
    //   picks, so there is none: takePicks takes the picks alone.
    // - Each color is asked for with `band`, the band of an arch behind the part it lights (ThemeLibrary's
    //   themeDisplayColor), which only Match theme on an arch theme reads.
    struct DisplayColors {
        GlobalColors global;
        ColorPick colors[hi::dsp::kChannelCount];
        ColorPick cvColors[hi::dsp::kChannelCount];
        int count;
        const ThemePick* themePick;
        explicit DisplayColors(int count, const ThemePick* themePick = nullptr);
        DisplayColors(const DisplayColors&) = default;
        DisplayColors& operator=(const DisplayColors&) = delete;
        // Takes `from`'s global colors and its channels' picks, keeping its own module
        void takePicks(const DisplayColors& from);
        // The display color, which lights the global strip: "Display color ▸"'s, or on Match theme its module's theme's
        LitColor displayColor(int band) const;
        // The color channel `c`, counted from 0, lights in: its own pick's, or on Match global "Channels ▸"'s for it,
        // which on Match global is the display color
        LitColor channelColor(int c, int band) const;
        // The color channel `c`'s CV lights in: its own pick's, its channel's color on Match channel, or on Match
        // global "CV ▸"'s for it. With channelColor, the one place the picks resolve.
        LitColor cvColor(int c, int band) const;
    };
    // The display color a display of `colors` lights in over band `band`, its module's display colors, or with none, as
    // in the module browser, a new module's (ThemeLibrary's defaultDisplayColor).
    LitColor displayColorOf(const DisplayColors* colors, int band);

    // Gives channel `from`'s two picks to channel `to`, both counted from 0, a rule as the rule, so Match global stays
    // Match global (Copy a channel).
    inline void copyChannelColors(DisplayColors& colors, int from, int to) {
        colors.colors[to] = colors.colors[from];
        colors.cvColors[to] = colors.cvColors[from];
    }
}} // namespace hi::ui
