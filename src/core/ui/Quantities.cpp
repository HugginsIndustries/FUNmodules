#include "Quantities.hpp"
#include <algorithm>
#include <cmath>
#include <rack.hpp> // ensure rack::string & clamp available
using namespace rack;
namespace hi { namespace ui {
    std::string SlewTimeQuantity::getDisplayValueString() {
        float sec = hi::dsp::glide::knobToSec(getValue());
        if (sec < 1.f) return rack::string::f("%.1f ms", sec * 1000.f);
        if (sec < 10.f) return rack::string::f("%.2f s", sec);
        return rack::string::f("%.1f s", sec);
    }
    void SlewTimeQuantity::setDisplayValueString(std::string s) {
        // The leading number, in milliseconds when an "m" follows, otherwise in seconds; text that doesn't start
        // with a number, such as the Global slew field's own "Slew add: 5.0 ms", changes nothing (Knob fields keep
        // their value in docs/design.md)
        std::string t = s; for (auto& c : t) c = (char)std::tolower((unsigned char)c);
        float v;
        try { v = std::stof(t); } catch (...) { return; }
        const bool isMs = (t.find('m') != std::string::npos);
        setValue(hi::dsp::glide::secToKnob(isMs ? v / 1000.f : v));
    }
    std::string ShapeQuantity::getDisplayValueString() {
        float v = getValue(); float a = std::fabs(v);
        if (a < 0.02f) return std::string("Linear");
        int pct = (int)std::round(a * 100.f);
        if (v > 0.f) return rack::string::f("Exp %d%%", pct);
        return rack::string::f("Log %d%%", pct);
    }
    std::string SemitoneVoltQuantity::getDisplayValueString() {
        float v = getValue();
        int mode = (snapOffsetModePtr ? *snapOffsetModePtr : 0);
        if (mode == 1) { // steps of the playing tuning
            int st = (int)std::round(v * stepsPerOctave());
            return rack::string::f("%d st", st);
        } else if (mode == 2) { // whole cents (1/1200 V), as process() snaps them, to two decimals
            return hi::ui::centsText(std::round(v * 1200.f));
        }
        return rack::string::f("%.2f V", v);
    }
    void SemitoneVoltQuantity::setDisplayValueString(std::string s) {
        // The leading number, in the knob's own unit from its mode; text after it, such as the "st" or "¢" the
        // field shows, isn't read (Offset knobs take plain numbers in docs/design.md), and text that doesn't
        // start with a number, such as the Global offset field's own text, changes nothing (Knob fields keep
        // their value)
        float x;
        try { x = std::stof(s); } catch (...) { return; }
        const int mode = (snapOffsetModePtr ? *snapOffsetModePtr : 0);
        const float volts = mode == 1 ? x / stepsPerOctave() : mode == 2 ? x / 1200.f : x;
        setValue(rack::clamp(volts, -10.f, 10.f));
    }
}} // namespace hi::ui
