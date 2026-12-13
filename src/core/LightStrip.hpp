#pragma once
/*
 * LightStrip.hpp — which parts of a knob ring's light strip are lit, and in which light (Knob rings in docs/design.md):
 * its channel's color from the knob's zero to its setting, and its channel's CV color on the stretch CV moves it, each
 * part lit once, since one light over another adds to it. Rack-free, so the core tests check it. Drawing the strip is
 * in ui/LitDisplays, and the ring that reads its knob, its CV and its colors in ui/PanelLayout's KnobRing.
 */

namespace hi { namespace ui {
    // A stretch of a strip along a knob's travel, by scaled position, 0 at the left end to 1 at the right, from `from`
    // to `to`, which runs either way; it's empty while the two are equal.
    struct StripArc {
        float from, to;
        StripArc() : from(0.f), to(0.f) {}
        StripArc(float from, float to) : from(from), to(to) {}
        bool empty() const { return from == to; }
    };

    // A strip's lit parts: its setting's light, in the channel's color from the knob's zero, and its CV's light, in the
    // channel's CV color from the setting. Either can be empty, and when both are lit they meet end to end.
    struct StripLights {
        StripArc setting, cv;
    };

    // The lit parts of a strip whose knob's zero is at `zero`, its setting at `setting` and where CV moves it at `moved`,
    // its setting while no CV moves it, each a scaled position:
    // - the CV's light on the CV's stretch, from the setting to where CV moves it;
    // - the setting's light on the rest of the stretch from the zero to the setting: all of it while CV moves the knob
    //   away from its zero, from the zero to where CV moves it while CV moves it back toward its zero, and none once CV
    //   moves it past its zero, so CV that lowers the value shows in the CV color over what the setting lit;
    // - on a channel whose two colors are the same, `sameColors`, where the CV's light couldn't be told from the
    //   setting's, the setting's light from the zero to where CV moves it, the value playing, and no CV light.
    StripLights stripLights(float zero, float setting, float moved, bool sameColors);
}} // namespace hi::ui
