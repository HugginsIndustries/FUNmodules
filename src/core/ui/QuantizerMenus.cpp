#include "QuantizerMenus.hpp"
#include "../CentsText.hpp"
#include "../MosScales.hpp"
#include "../ReferencePitch.hpp"
#include "../ScaleMask.hpp"
#include "../TuningPresets.hpp"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace hi { namespace ui {

// The Signal chain menu: the quantizer before or after the slew, its value the chain's name.
void appendSignalChainMenu(Menu* menu, hi::dsp::QuantizerSettings& quantizer) {
    hi::dsp::QuantizerSettings* q = &quantizer;
    menu->addChild(hi::ui::menu::createSubmenuItem("Signal chain →", [q](rack::ui::Menu* sm){
        // Pre-slew quantization: allows pitch-bend effects through slewing
        sm->addChild(hi::ui::menu::createCheckItem("Pitch-bend: Quantize → Slew (Q→S)", "",
            [q]{ return q->position == hi::dsp::QuantizerSettings::Pre; },
            [q]{ q->position = hi::dsp::QuantizerSettings::Pre; }));
        // Post-slew quantization: ensures pitch-accurate final output
        sm->addChild(hi::ui::menu::createCheckItem("Pitch-accurate: Slew → Quantize (S→Q)", "",
            [q]{ return q->position == hi::dsp::QuantizerSettings::Post; },
            [q]{ q->position = hi::dsp::QuantizerSettings::Post; }));
    })->withValue([q]{
        return std::string(q->position == hi::dsp::QuantizerSettings::Pre ? "Quantize → Slew"
                         : q->position == hi::dsp::QuantizerSettings::Post ? "Slew → Quantize" : "");
    }));
}

// A named scale's name as the SCALE box and the Scale menu's named scales show it: its category, such as "Chord:" or
// "Maqām:", kept, but "Scale:", which the box's own name already says.
static std::string namedScaleText(const hi::music::Scale& scale) {
    static const std::string kScalePrefix = "Scale: ";
    std::string name = scale.name;
    if (name.compare(0, kScalePrefix.size(), kScalePrefix) == 0) name.erase(0, kScalePrefix.size());
    return name;
}

// The SCALE box's and the Scale item's value (MOS detection in docs/design.md): a named scale's name, a custom scale
// that is a MOS by its label, such as "MOS 7 · gen 18\31 · 5L 2s · 3|3 Dorian", and any other scale "Custom".
static std::string scaleValueText(const hi::dsp::TuningModel* tm) {
    if (const hi::music::Scale* named = tm->playingPreset()) return namedScaleText(*named);
    if (const hi::music::mos::MosMode* mos = tm->mos()) return hi::music::mos::mosLabel(*mos, tm->scaleSteps());
    return "Custom";
}

// The MOS playing, if it is one of `scales`, the ones "MOS scales ▸" lists, otherwise nullptr.
static const hi::music::mos::MosMode* listedMos(const hi::dsp::TuningModel* tm,
                                                const std::vector<hi::music::mos::MosScale>& scales) {
    const hi::music::mos::MosMode* mos = tm->mos();
    return (mos && std::find(scales.begin(), scales.end(), mos->scale) != scales.end()) ? mos : nullptr;
}

// A size's row in "MOS scales ▸", such as "MOS 7", and a mode's, such as "3|3  LsLLLsL": how many bright generators
// climb above and below its root, then its steps, as the rows show them and SCALE's arrows name their steps.
static std::string mosSizeText(int notes) { return rack::string::f("MOS %d", notes); }
static std::string mosModeText(const hi::music::mos::Mode& mode) {
    return rack::string::f("%d|%d  %s", mode.up, mode.down, mode.pattern.c_str());
}

// An EDO as the EDO rows and the EDO item show it: its number and its step size.
static std::string edoLabel(int e) { return std::to_string(e) + " (" + hi::ui::centsText(1200.0 / e) + ")"; }

// A non-octave preset's step size, its period over its steps, in cents.
static std::string nonOctaveStep(const hi::music::NonOctavePreset& p) { return hi::ui::centsText(1200.0 * p.periodOct / p.steps); }

// A non-octave preset as its row in the Tuning menu shows it: its name, steps and step size.
static std::string nonOctaveLabel(const hi::music::NonOctavePreset& p) {
    return rack::string::f("%s — %d steps / period (%s)", p.name, p.steps, nonOctaveStep(p).c_str());
}

// The Tuning menu's group of built-in unequal tunings that holds `u`.
static const char* unequalGroup(const hi::dsp::UnequalTuning* u) {
    for (const hi::dsp::UnequalTuning& j : hi::music::justIntonationPresets()) if (&j == u) return kJustIntonationTitle;
    return kHistoricalTitle;
}

std::string tuningStopStepName(const hi::music::TuningStop& stop) {
    const std::string tuning = std::string(kTuningTitle) + " ";
    switch (stop.mode) {
        case hi::dsp::kTuningNonOctave: return tuning + kNonOctaveTitle + " " + nonOctaveLabel(*stop.nonOctave);
        case hi::dsp::kTuningUnequal: return tuning + unequalGroup(stop.unequal) + " " + stop.unequal->name;
        default: return tuning + kEdoTitle + " " + edoLabel(stop.edo);
    }
}

// The Tuning menu's row for TUNING's stop `i` (hi::music::tuningStops), showing `text` and `rightText`: ticked while
// the stop plays (tuningStopOf), and its click plays it (playTuningStop), so the row and the arrows share each rule.
static hi::ui::menu::StayOpenItem* tuningStopRow(hi::dsp::TuningModel* tm, int i, const std::string& text,
                                                 const std::string& rightText) {
    const hi::music::TuningStop* stop = &hi::music::tuningStops()[(size_t)i];
    return hi::ui::menu::createCheckItem(text, rightText,
        [tm, i]{ return hi::music::tuningStopOf(tm->settings()) == i; },
        [tm, stop]{ hi::music::playTuningStop(*tm, *stop); });
}

// The Tuning menu header's value, the tuning playing (One Tuning menu in docs/design.md): an EDO by its number
// and step size, a non-octave preset by its name and step size, and an unequal tuning, whose steps vary, by its
// name. A non-octave tuning that is no preset, which no menu sets, shows nothing.
static std::string tuningValueText(const hi::dsp::TuningModel* tm) {
    const hi::dsp::TuningSettings& t = tm->settings();
    if (t.tuningMode == hi::dsp::kTuningEdo)
        return (t.edo >= 1 && t.edo <= 120) ? std::to_string(t.edo) + "-EDO (" + hi::ui::centsText(1200.0 / t.edo) + ")" : std::string();
    if (t.tuningMode == hi::dsp::kTuningNonOctave) {
        const hi::music::NonOctavePreset* preset = hi::music::findNonOctavePreset(t.nonOctaveSteps, t.nonOctavePeriodOct);
        return preset ? std::string(preset->name) + " (" + nonOctaveStep(*preset) + ")" : std::string();
    }
    return t.unequal.name;
}

// The Tuning item (One Tuning menu in docs/design.md): every tuning, grouped by kind in submenus, each group's
// item showing its pick while that group plays, then the Scala import. Picking a tuning carries the root and the
// scale over. A free function, so the module harness can build it and drive its items without a window.
hi::ui::menu::StayOpenItem* createTuningItem(hi::dsp::TuningModel& tuning,
                                             std::function<void(const hi::ui::menu::RecordStep&)> importScala) {
    hi::dsp::TuningModel* tm = &tuning;
    return hi::ui::menu::createSubmenuItem(kTuningTitle, [tm, importScala](rack::ui::Menu* tuningMenu) {
        // EDO: the quick picks, the stops of an EDO, each with its description, then every EDO from 1 to 120
        tuningMenu->addChild(hi::ui::menu::createSubmenuItem(kEdoTitle, [tm](rack::ui::Menu* sm) {
            // ───────────────────────────────────────────────────────────────────────────────────────
            // Quick Picks Menu Section
            // ───────────────────────────────────────────────────────────────────────────────────────
            sm->addChild(rack::createMenuLabel("Quick picks"));
            const std::vector<hi::music::TuningStop>& stops = hi::music::tuningStops();
            for (size_t i = 0; i < stops.size(); ++i)
                if (stops[i].mode == hi::dsp::kTuningEdo)
                    sm->addChild(tuningStopRow(tm, (int)i, edoLabel(stops[i].edo), stops[i].quickPick->desc));
            
            sm->addChild(new MenuSeparator);
            
            // ───────────────────────────────────────────────────────────────────────────────────────
            // Full Range (1-120 EDO) Navigator - Complete N-EDO Selection
            // ───────────────────────────────────────────────────────────────────────────────────────
            sm->addChild(rack::createMenuLabel("N-EDO"));
            auto addRange = [tm](rack::ui::Menu* dst, int a, int b){
                for (int e = a; e <= b; ++e) {
                    hi::music::TuningStop edo;   // played as a quick pick's stop is, though most EDOs are none
                    edo.edo = e;
                    dst->addChild(hi::ui::menu::createCheckItem(
                        edoLabel(e), "",
                        [tm, e]{ return tm->settings().tuningMode == hi::dsp::kTuningEdo && tm->settings().edo == e; },
                        [tm, edo]{ hi::music::playTuningStop(*tm, edo); }
                    ));
                }
            };
            
            // ───────────────────────────────────────────────────────────────────────────────────────
            // Range-Based EDO Selection Submenus
            // ───────────────────────────────────────────────────────────────────────────────────────
            sm->addChild(hi::ui::menu::createListPartItem("1-30", [addRange](rack::ui::Menu* sm2){ addRange(sm2, 1, 30); }));
            sm->addChild(hi::ui::menu::createListPartItem("31-60", [addRange](rack::ui::Menu* sm2){ addRange(sm2, 31, 60); }));
            sm->addChild(hi::ui::menu::createListPartItem("61-90", [addRange](rack::ui::Menu* sm2){ addRange(sm2, 61, 90); }));
            sm->addChild(hi::ui::menu::createListPartItem("91-120", [addRange](rack::ui::Menu* sm2){ addRange(sm2, 91, 120); }));
        })->withValue([tm]{
            return (tm->settings().tuningMode == hi::dsp::kTuningEdo && tm->settings().edo >= 1 && tm->settings().edo <= 120) ? edoLabel(tm->settings().edo) : std::string();
        }));

        // Non-octave: the presets, the stops of a non-octave tuning, each with its steps and step size
        tuningMenu->addChild(hi::ui::menu::createSubmenuItem(kNonOctaveTitle, [tm](rack::ui::Menu* sm) {
            const std::vector<hi::music::TuningStop>& stops = hi::music::tuningStops();
            for (size_t i = 0; i < stops.size(); ++i)
                if (stops[i].mode == hi::dsp::kTuningNonOctave)
                    sm->addChild(tuningStopRow(tm, (int)i, nonOctaveLabel(*stops[i].nonOctave), ""));
        })->withValue([tm]{ return tm->settings().tuningMode == hi::dsp::kTuningNonOctave ? tuningValueText(tm) : std::string(); }));

        // Just intonation and Historical temperaments: the built-in unequal tunings, the stops of an unequal tuning, by
        // name, each group showing its stop while one plays
        auto addUnequalGroup = [tm, tuningMenu](const char* title) {
            const std::string group = title;
            tuningMenu->addChild(hi::ui::menu::createSubmenuItem(title, [tm, group](rack::ui::Menu* sm) {
                const std::vector<hi::music::TuningStop>& stops = hi::music::tuningStops();
                for (size_t i = 0; i < stops.size(); ++i)
                    if (stops[i].mode == hi::dsp::kTuningUnequal && unequalGroup(stops[i].unequal) == group)
                        sm->addChild(tuningStopRow(tm, (int)i, stops[i].unequal->name, ""));
            })->withValue([tm, group]{
                const std::vector<hi::music::TuningStop>& stops = hi::music::tuningStops();
                const int at = hi::music::tuningStopOf(tm->settings());
                const bool shown = at >= 0 && stops[(size_t)at].mode == hi::dsp::kTuningUnequal &&
                                   unequalGroup(stops[(size_t)at].unequal) == group;
                return shown ? stops[(size_t)at].unequal->name : std::string();
            }));
        };
        addUnequalGroup(kJustIntonationTitle);
        addUnequalGroup(kHistoricalTitle);

        // Reference pitch: the 15 standards, low to high, each placing every tuning on its note and Hz, its value the
        // reference playing, such as "A4 = 440 Hz" (Reference pitch in docs/design.md)
        tuningMenu->addChild(hi::ui::menu::createSubmenuItem(kReferenceTitle, [tm](rack::ui::Menu* sm) {
            for (const hi::music::ReferenceStandard& standard : hi::music::referenceStandards()) {
                const hi::dsp::ReferencePitch pitch = standard.pitch;
                sm->addChild(hi::ui::menu::createCheckItem(hi::music::referenceRowText(standard), "",
                    [tm, pitch]{ return tm->settings().reference == pitch; },
                    [tm, pitch]{ tm->setReference(pitch); }));
            }
        })->withValue([tm]{ return hi::music::referenceText(tm->settings().reference); }));

        // Import: a Scala file, picked in the system's file dialog. A one-off action outside the module, so it's
        // Rack's own item, which closes the menu (Menus stay open in docs/design.md). The import of the file picked is
        // one undo step, so a cancelled or failed import records none.
        tuningMenu->addChild(new rack::ui::MenuSeparator);
        tuningMenu->addChild(hi::ui::menu::createClosingItem("Import Scala scale (.scl)…", "", importScala));
    })->withValue([tm]{ return tuningValueText(tm); });
}

// The Stickiness menu: its presets, and a header with the setting, which may be none of them, and the limit it
// meets first, from the quantizer's own table, rounded down to a hundredth so it never shows more than the latch
// applies (Stickiness limit and Cents to two decimals in docs/design.md). A free function, so the module harness
// can build it and drive its items without a window.
void appendStickinessMenu(Menu* menu, hi::dsp::QuantizerSettings& quantizer, const hi::dsp::TuningModel& tuning) {
    static const float kStickinessPresets[] = {0.f, 2.f, 5.f, 7.f, 10.f, 15.f, 20.f};
    hi::dsp::QuantizerSettings* q = &quantizer;
    const hi::dsp::TuningModel* tm = &tuning;
    menu->addChild(hi::ui::menu::createSubmenuItem("Stickiness (¢)", [q](rack::ui::Menu* sm){
        for (float v : kStickinessPresets) {
            sm->addChild(hi::ui::menu::createCheckItem(hi::ui::centsText(v), "",
                [q, v]{ return std::fabs(q->stickinessCents - v) < 1e-3f; },
                [q, v]{ q->stickinessCents = v; }));
        }
    })->withValue([q, tm]{
        return hi::ui::centsText(q->stickinessCents) + " (max " +
               hi::ui::centsText(hi::ui::floorToHundredth(tm->latest().maxStickiness)) + ")";
    }));
}

// What the Root menu's rows are built from: the tuning's kind, its steps and period, an unequal tuning's notes, and
// the reference pitch, which places and names them, none of which a Root row changes. An undo can change them while
// the menu is open, so its open submenu is built again when they do (Menus stay open in docs/design.md).
static std::string tuningShapeKey(const hi::dsp::TuningModel* tm) {
    const hi::dsp::TuningSettings& t = tm->settings();
    std::string key = rack::string::f("%d %d %.9g", t.tuningMode, tm->scaleSteps(), tm->periodOct());
    if (t.tuningMode == hi::dsp::kTuningUnequal)
        for (double offset : t.unequal.offsets) key += rack::string::f(" %.9g", offset);
    key += rack::string::f(" reference %d %.17g", t.reference.note, t.reference.hz);
    return key;
}

std::string rootStepName(const hi::dsp::TuningModel& tuning, int root) {
    return std::string(kRootTitle) + " " + hi::music::rootLabel(root, tuning.settings(), tuning.latest());
}

std::string scaleStopStepName(const hi::dsp::TuningModel& tuning, const hi::music::ScaleStop& stop) {
    if (stop.preset < 0) {
        const int N = tuning.scaleSteps();
        return std::string(kScaleTitle) + " " + kMosScalesTitle + " " + mosSizeText(stop.scale.notes) + " " +
               hi::music::mos::generatorLabel(stop.scale, N) + " " + mosModeText(stop.mode);
    }
    const hi::music::scale::PresetScales presets = tuning.presetScales();
    return std::string(kScaleTitle) + " " + presets.label + " " + presets.scales[stop.preset].name;
}

void fillTuningArrow(layout::ArrowButton& arrow, hi::dsp::TuningModel& tuning) {
    const hi::ui::menu::MenuModule owner = hi::ui::menu::ModuleScope::module();
    hi::dsp::TuningModel* tm = &tuning;
    const int direction = arrow.stepDirection();
    arrow.stepBox = [owner, tm, direction]{
        const hi::music::TuningStop& stop = hi::music::stepTuning(tm->settings(), direction);
        hi::ui::menu::recordChange(owner, tuningStopStepName(stop), [tm, &stop]{ hi::music::playTuningStop(*tm, stop); });
    };
}

void fillRootArrow(layout::ArrowButton& arrow, hi::dsp::TuningModel& tuning) {
    const hi::ui::menu::MenuModule owner = hi::ui::menu::ModuleScope::module();
    hi::dsp::TuningModel* tm = &tuning;
    const int direction = arrow.stepDirection();
    arrow.enabled = [tm, direction]{ return hi::music::canStepRoot(*tm, direction); };
    arrow.reason = []{ return std::string("No other root"); };
    arrow.stepBox = [owner, tm, direction]{
        const int root = hi::music::stepRoot(*tm, direction);
        hi::ui::menu::recordChange(owner, rootStepName(*tm, root), [tm, root]{ tm->setRoot(root); });
    };
}

void fillScaleArrow(layout::ArrowButton& arrow, hi::dsp::TuningModel& tuning) {
    const hi::ui::menu::MenuModule owner = hi::ui::menu::ModuleScope::module();
    hi::dsp::TuningModel* tm = &tuning;
    const int direction = arrow.stepDirection();
    arrow.enabled = [tm]{ return hi::music::hasOtherScaleStop(*tm); };
    arrow.reason = []{ return std::string("No other scale"); };
    arrow.stepBox = [owner, tm, direction]{
        const std::vector<hi::music::ScaleStop> stops = hi::music::scaleStops(*tm);
        const int index = hi::music::stepScaleStop(*tm, stops, direction);
        if (index < 0) return;
        const hi::music::ScaleStop stop = stops[(size_t)index];
        hi::ui::menu::recordChange(owner, scaleStopStepName(*tm, stop), [tm, stop]{ hi::music::playScaleStop(*tm, stop); });
    };
}

// The Root item (Notes named in 12-EDO in docs/design.md): one period of rows in pitch order from the reference note's
// row, each named where its root lands, with no step number (hi::music::rootRows). A large EDO's rows fall into
// submenus titled by their first and last rows' note names, such as "A–D#" in 53-EDO, the one holding the root showing
// its row (Menus stay open). A free function, so the module harness can build it and drive its items without a window.
hi::ui::menu::StayOpenItem* createRootItem(hi::dsp::TuningModel& tuning) {
    hi::dsp::TuningModel* tm = &tuning;
    return hi::ui::menu::createSubmenuItem(kRootTitle, [tm](rack::ui::Menu* sm) {
        const std::vector<hi::music::RootRow> rows = hi::music::rootRows(tm->settings(), tm->latest());
        hi::ui::menu::addRowsInSubmenus(sm, (int)rows.size(), [tm, rows](rack::ui::Menu* dst, int first, int last) {
            for (int k = first; k <= last; ++k) {
                const int root = rows[(size_t)k].root;
                dst->addChild(hi::ui::menu::createCheckItem(rows[(size_t)k].label, "",
                    [tm, root]{ return tm->settings().rootNote == root; },
                    [tm, root]{ tm->setRoot(root); }));
            }
        }, [rows](int first, int last) { return rows[(size_t)first].name + "–" + rows[(size_t)last].name; },
        [tm, rows](int first, int last) {
            for (int k = first; k <= last; ++k)
                if (rows[(size_t)k].root == tm->settings().rootNote) return rows[(size_t)k].label;
            return std::string();
        });
    })->withValue([tm]{
        const int root = tm->settings().rootNote;
        return (root >= 0 && root < hi::music::rootCount(*tm)) ? hi::music::rootLabel(root, tm->settings(), tm->latest())
                                                                : std::string();
    })->rebuildsWhen([tm]{ return tuningShapeKey(tm); });
}

// Why the Scale menu disables a Degrees row or Invert Selection: it would leave the scale with no notes. Rack's
// menu items have no tooltips, so the item shows it as its right-hand text.
static const char* const kScaleKeepsANote = "A scale needs at least one note";

// A MOS scale's generator row in "MOS scales ▸" (MOS scales in docs/design.md), such as "gen 18\31 · 5L 2s": its
// bright generator as steps of N in backslash notation, and its counts of large and small steps. Its right-hand text, such as
// "696.77¢ ≈ 3/2", is the size of the pair's generator nearer one of the intervals, the bright one in an octave, in a
// period `periodCents` wide, with that interval, and a tick after it while one of its modes plays (Menus stay open). Its
// submenu holds the scale's modes, brightest first, each such as "5|1  LLsLLLs", 5L 2s's with their church names on the
// right, ticked while it plays and writing its notes from the root.
static hi::ui::menu::StayOpenItem* mosScaleItem(hi::dsp::TuningModel* tm, const hi::music::mos::MosScale& scale, int N,
                                                double periodCents) {
    const double cents = hi::music::mos::namedGenerator(scale, N, periodCents) * periodCents / N;
    const std::string interval = hi::ui::centsText(cents) + " ≈ " + hi::music::mos::nearestInterval(cents).ratio;
    hi::ui::menu::StayOpenItem* item = hi::ui::menu::createSubmenuItem(hi::music::mos::generatorLabel(scale, N),
        [tm, scale, N](rack::ui::Menu* smModes) {
            for (const hi::music::mos::Mode& mode : hi::music::mos::modesOf(scale, N)) {
                const std::vector<uint8_t> mask = hi::music::mask::fromSteps(mode.notes, N);
                const char* church = hi::music::mos::churchName(scale, mode);
                hi::music::ScaleStop stop;   // played as SCALE's arrows play a MOS stop, though a mode a named scale matches is none
                stop.scale = scale;
                stop.mode = mode;
                smModes->addChild(hi::ui::menu::createCheckItem(mosModeText(mode), church ? church : "",
                    [tm, N, mask]{ return hi::music::mask::current(tm->settings().mask, N) == mask; },
                    [tm, stop]{ hi::music::playScaleStop(*tm, stop); }));
            }
        });
    item->getRightText = [interval]{ return interval; };
    return item->tickedWhen([tm, scale]{
        const hi::music::mos::MosMode* mos = tm->mos();
        return mos && mos->scale == scale;
    });
}

// The Scale item: the tuning's preset scales, the MOS scales in EDO and non-octave tunings, and the custom
// scale's editors, the Degrees rows among them. Its value is the SCALE box's text (scaleValueText), and the named
// scales' and MOS scales' rows show the pick playing within them (Menus stay open in docs/design.md). A free function,
// so the module harness can build it and read its items without a window.
hi::ui::menu::StayOpenItem* createScaleItem(hi::dsp::TuningModel& tuning) {
    hi::dsp::TuningModel* tm = &tuning;
    return hi::ui::menu::createSubmenuItem(kScaleTitle, [tm](rack::ui::Menu* sm) {
        
        // The tuning's preset scales, with checkmarks for matching scales
        const hi::music::scale::PresetScales presets = tm->presetScales();
        if (presets.scales && presets.count > 0) {
            const hi::music::Scale* scales = presets.scales;
            const int count = presets.count;
            sm->addChild(hi::ui::menu::createSubmenuItem(presets.label, [tm, scales, count](rack::ui::Menu* smScales) {
                for (int i = 0; i < count; ++i) {
                    // The preset that holds the scale as it plays gets the checkmark
                    smScales->addChild(hi::ui::menu::createCheckItem(scales[i].name, "",
                        [tm, scales, i]{ return tm->playingPreset() == &scales[i]; },
                        [tm, i]{ tm->pickPreset(i); }));
                }
            })->withValue([tm]{
                const hi::music::Scale* named = tm->playingPreset();
                return named ? namedScaleText(*named) : std::string();
            }));
        }
        
        // The tuning's MOS scales, by size, then generator, then mode, in EDO and non-octave tunings that have any (MOS
        // scales in docs/design.md), the item showing the MOS playing as the SCALE box does, each size the rest of its
        // label, and each generator row ticked, when it's one they list. The Scale submenu is built again when the
        // tuning changes, so they follow it.
        const std::vector<hi::music::mos::MosScale> scales = tm->mosScales();
        if (!scales.empty()) {
            const int N = tm->scaleSteps();
            const double periodCents = 1200.0 * (double)tm->periodOct();
            sm->addChild(hi::ui::menu::createSubmenuItem(kMosScalesTitle, [tm, N, periodCents, scales](rack::ui::Menu* smMos) {
                for (size_t i = 0; i < scales.size(); ++i) {
                    if (i > 0 && scales[i].notes == scales[i - 1].notes) continue;
                    const int notes = scales[i].notes;
                    smMos->addChild(hi::ui::menu::createSubmenuItem(mosSizeText(notes),
                        [tm, N, periodCents, scales, notes](rack::ui::Menu* smSize) {
                            for (const hi::music::mos::MosScale& scale : scales)
                                if (scale.notes == notes) smSize->addChild(mosScaleItem(tm, scale, N, periodCents));
                        })->withValue([tm, N, scales, notes]{
                            // The rest of the MOS playing's label, such as "gen 18\31 · 5L 2s · 3|3 Dorian"
                            const hi::music::mos::MosMode* mos = listedMos(tm, scales);
                            return (mos && mos->scale.notes == notes) ? hi::music::mos::generatorLabel(mos->scale, N) + " · " +
                                                                        hi::music::mos::modeLabel(mos->scale, mos->mode)
                                                                      : std::string();
                        }));
                }
            })->withValue([tm, N, scales]{
                const hi::music::mos::MosMode* mos = listedMos(tm, scales);
                return mos ? hi::music::mos::mosLabel(*mos, N) : std::string();
            }));
        }

        // Custom Scale Editor - Direct menu items. The editors start from the mask as it plays
        // (mask::current), and none leaves the scale without a note.
        sm->addChild(hi::ui::menu::createItem("Select All Notes", "", [tm]{
            tm->setScaleMask(hi::music::mask::full(tm->scaleSteps()));
        }));
        
        sm->addChild(hi::ui::menu::createItem("Clear to Root", "", [tm]{
            tm->setScaleMask(hi::music::mask::rootOnly(tm->scaleSteps()));
        }));
        
        sm->addChild(hi::ui::menu::createItem("Invert Selection", "", [tm]{
            tm->setScaleMask(hi::music::mask::inverted(tm->settings().mask, tm->scaleSteps()));
        })->enabledWhen([tm]{ return hi::music::mask::canInvert(tm->settings().mask, tm->scaleSteps()); },
                        kScaleKeepsANote));
        
        // 12-EDO Alignment Helper (EDO Mode Only)
        if (tm->settings().tuningMode == hi::dsp::kTuningEdo) {
            sm->addChild(hi::ui::menu::createItem("Select aligned 12-EDO notes", "", [tm]{
                tm->setScaleMask(hi::music::mask::aligned12(std::max(1, tm->settings().edo)));
            }));
        }
            
        // Individual Degree Editor with proper division
        sm->addChild(hi::ui::menu::createSubmenuItem("Degrees", [tm](rack::ui::Menu* smDeg){
            const int N = tm->scaleSteps();
            
            // Row i, numbered i, toggles mask entry i and names its note (hi::music::degreeLabel; Notes named in
            // 12-EDO in docs/design.md). The rows tick the scale as it plays, and the only ticked row is disabled.
            hi::ui::menu::addRowsInSubmenus(smDeg, N, [tm, N](rack::ui::Menu* dst, int first, int last) {
                for (int i = first; i <= last; ++i) {
                    const std::string label = hi::music::degreeLabel(i, tm->settings(), tm->latest());
                    dst->addChild(hi::ui::menu::createCheckItem(label, "",
                        [tm, N, i]{ return hi::music::mask::isOn(tm->settings().mask, N, i); },
                        [tm, N, i]{ tm->setScaleMask(hi::music::mask::toggled(tm->settings().mask, N, i)); })
                        ->enabledWhen([tm, N, i]{ return hi::music::mask::canToggle(tm->settings().mask, N, i); },
                                      kScaleKeepsANote));
                }
            });
        }));
    })->withValue([tm]{ return scaleValueText(tm); })
      // Its presets and Degrees rows are built from the tuning and, for the rows' note names, the reference pitch and
      // the root, none of which a Scale item changes
      ->rebuildsWhen([tm]{ return tuningShapeKey(tm) + rack::string::f(" root %d", tm->settings().rootNote); });
}

// The Round menu: the round modes by QuantizerSettings::roundMode, each with what it does.
void appendRoundMenu(Menu* menu, hi::dsp::QuantizerSettings& quantizer) {
    struct RoundMode { const char* name; const char* desc; };
    static const RoundMode kRoundModes[] = {
        {"Directional Snap", "Ceil when rising, floor when falling"},
        {"Nearest", "Standard nearest note"},
        {"Up", "Always ceil to next note"},
        {"Down", "Always floor to previous note"}
    };
    static const int kRoundModeCount = (int)(sizeof(kRoundModes) / sizeof(kRoundModes[0]));
    hi::dsp::QuantizerSettings* q = &quantizer;
    menu->addChild(hi::ui::menu::createSubmenuItem("Round", [q](rack::ui::Menu* sm){
        for (int mode = 0; mode < kRoundModeCount; ++mode) {
            sm->addChild(hi::ui::menu::createCheckItem(kRoundModes[mode].name, kRoundModes[mode].desc,
                [q, mode]{ return q->roundMode == mode; },
                [q, mode]{ q->roundMode = mode; }));
        }
    })->withValue([q]{
        return std::string(q->roundMode >= 0 && q->roundMode < kRoundModeCount ? kRoundModes[q->roundMode].name : "");
    }));
}

// Strum's directions, by StrumSettings::direction.
static const char* const kStrumDirections[] = {"Up", "Down", "Random"};

std::string strumValueText(const hi::dsp::StrumSettings& strum) {
    if (!strum.enabled) return "Off";
    const char* direction = strum.direction >= 0 && strum.direction < 3 ? kStrumDirections[strum.direction] : "";
    return rack::string::f("%s, %.0f ms", direction, strum.spreadMs);
}

// The Strum menu: on or off, its direction and its spread between channels, its item showing them.
void appendStrumMenu(Menu* menu, hi::dsp::StrumSettings& strum) {
    hi::dsp::StrumSettings* st = &strum;
    menu->addChild(hi::ui::menu::createSubmenuItem("Strum", [st](rack::ui::Menu* sm){
        // Enabled toggle (default OFF). When enabling, auto-set spread to 100ms if unset
        sm->addChild(hi::ui::menu::createCheckItem("Enabled (default off)", "",
            [st]{ return st->enabled; },
            [st]{
                st->enabled = !st->enabled;
                if (st->enabled) {
                    if (st->spreadMs <= 0.f) st->spreadMs = 100.f;           // Sensible default so enabling has audible effect
                } else {
                    st->spreadMs = 0.f;
                }
            }));

        sm->addChild(new rack::ui::MenuSeparator);

        // Strum direction selection, by StrumSettings::direction
        sm->addChild(hi::ui::menu::createSubmenuItem("Direction", [st](rack::ui::Menu* sm2){
            for (int mode = 0; mode < 3; ++mode) {
                sm2->addChild(hi::ui::menu::createCheckItem(kStrumDirections[mode], "",
                    [st, mode]{ return st->direction == mode; },
                    [st, mode]{ st->direction = mode; }));
            }
        })->withValue([st]{
            return std::string(st->direction >= 0 && st->direction < 3 ? kStrumDirections[st->direction] : "");
        }));

        // Strum spread timing presets
        static const float kSpreadMs[] = {5.f, 10.f, 20.f, 50.f, 100.f, 200.f, 500.f, 1000.f};
        auto isSpread = [st](float v){ return st->enabled && std::fabs(st->spreadMs - v) < 1e-3f; };
        sm->addChild(hi::ui::menu::createSubmenuItem("Spread (ms)", [st, isSpread](rack::ui::Menu* sm2){
            for (float v : kSpreadMs) {
                sm2->addChild(hi::ui::menu::createCheckItem(rack::string::f("%.0f", v), "",
                    [isSpread, v]{ return isSpread(v); },
                    [st, v]{ st->enabled = true; st->spreadMs = v; }));
            }
        })->withValue([isSpread]{
            for (float v : kSpreadMs) if (isSpread(v)) return rack::string::f("%.0f", v);
            return std::string();
        }));
    })->withValue([st]{ return strumValueText(*st); }));
}

}} // namespace hi::ui
