#pragma once
/*
 * PanelSets.hpp — which FUNmodules modules side by side in a rack row join into one panel, a set (Joined panels in
 * docs/design.md). Each set holds one main module, with the Blanks and the expanders beside it that join it. Rack-free,
 * so the core tests check it; ui/PanelLayout's ThemedPanel draws each set as one panel from it.
 */
#include <cstdint>

namespace hi { namespace ui {
    // A module's part in a set: a main module, which every module is that isn't an expander or a Blank, an expander of
    // main modules, or a Blank.
    enum class PanelRole : uint8_t { Main, Expander, Blank };

    // Kinds number the plugin's main modules, each a bit of an expander's fits, and its expanders, of which a set
    // holds one of each kind at most: each from 0 to kMaxPanelKinds - 1, mains and expanders numbered apart.
    const int kMaxPanelKinds = 32;
    // A main module's kind while no expander fits it, such as a new module's from the template
    const int kNoPanelKind = -1;
    const int kPolyQuantaPanelKind = 0;

    // How one module joins the modules beside it.
    struct PanelJoin {
        PanelRole role;
        int kind;          // a main module's or an expander's kind; a Blank's is kNoPanelKind
        uint32_t fits;     // an expander's main modules, a bit for each kind it fits; 0 for any other module

        static PanelJoin main(int kind) { return PanelJoin{PanelRole::Main, kind, 0u}; }
        static PanelJoin expander(int kind, uint32_t fits) { return PanelJoin{PanelRole::Expander, kind, fits}; }
        static PanelJoin blank() { return PanelJoin{PanelRole::Blank, kNoPanelKind, 0u}; }
    };

    // The bit of `kind` in an expander's fits, or 0 for kNoPanelKind.
    inline uint32_t panelKindBit(int kind) { return kind >= 0 && kind < kMaxPanelKinds ? 1u << kind : 0u; }

    // Writes the set of each of the `count` modules of `row` to `sets`: modules side by side in a rack row, each
    // touching the next, from the left. Sets are numbered from 0, left to right, and a module that joins no set stands
    // alone, in a set of its own. Each main module's set is the modules beside it that join it, by these rules:
    // - Two main modules never join.
    // - A Blank joins any main module or expander but never another Blank, and passes the set on to the module on its
    //   other side, so in Blank, PolyQuanta, Blank, expander, Blank all five join.
    // - An expander joins if it fits the set's main module and the set has no expander of its kind yet.
    // - A Blank or an expander favours the main module on its left, and a main module the expander on its right: a
    //   Blank or an expander that could join the main module on either side joins the left one, and of two expanders
    //   of a kind either side of a main module, the right one joins. So main modules take theirs from the left, each its
    //   right side first, then its left side as far as the set on its left reaches.
    // - A module that can't join ends the set on that side, and a module no main module's set reaches stands alone, so
    //   in Blank, ChordMorph, PolyQuanta, ChordMorph, the left ChordMorph and the Blank beside it each stand alone.
    // It allocates nothing, takes no lock and builds no string, and `row` and `sets` are the caller's, so a module's
    // process() may call it on the audio thread, as CLAUDE.md's audio thread rule asks.
    void panelSets(const PanelJoin* row, int count, int* sets);
}} // namespace hi::ui
