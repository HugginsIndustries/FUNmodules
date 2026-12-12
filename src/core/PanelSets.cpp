#include "PanelSets.hpp"

namespace hi { namespace ui {
    namespace {
        // Whether `m` joins the set it's beside, through `inSet`, the set's module next to it, in a set whose main
        // module is of kind `mainKind` and which holds expanders of `kinds`, a bit each.
        bool joins(const PanelJoin& m, const PanelJoin& inSet, int mainKind, uint32_t kinds) {
            switch (m.role) {
                case PanelRole::Blank: return inSet.role != PanelRole::Blank;
                case PanelRole::Expander:
                    return (m.fits & panelKindBit(mainKind)) != 0u && (kinds & panelKindBit(m.kind)) == 0u;
                case PanelRole::Main: break;
            }
            return false;
        }
    } // namespace

    void panelSets(const PanelJoin* row, int count, int* sets) {
        // First the main module whose set holds each module, by its place in the row, or -1
        for (int i = 0; i < count; ++i) sets[i] = -1;
        for (int main = 0; main < count; ++main) {
            if (row[main].role != PanelRole::Main) continue;
            const int kind = row[main].kind;
            uint32_t kinds = 0u;
            sets[main] = main;
            // Its right side first, which no main module has taken from yet, then its left side, as far as the set on its
            // left reaches
            for (int i = main + 1; i < count && joins(row[i], row[i - 1], kind, kinds); ++i) {
                sets[i] = main;
                if (row[i].role == PanelRole::Expander) kinds |= panelKindBit(row[i].kind);
            }
            for (int i = main - 1; i >= 0 && sets[i] < 0 && joins(row[i], row[i + 1], kind, kinds); --i) {
                sets[i] = main;
                if (row[i].role == PanelRole::Expander) kinds |= panelKindBit(row[i].kind);
            }
        }
        // Then each set's number, from the left, each module standing alone in a set of its own
        int number = -1, lastMain = -1;
        for (int i = 0; i < count; ++i) {
            const int main = sets[i];
            if (main < 0 || main != lastMain) ++number;
            lastMain = main;
            sets[i] = number;
        }
    }
}} // namespace hi::ui
