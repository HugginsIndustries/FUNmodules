#include "PanelScrews.hpp"

namespace hi { namespace ui {
    std::vector<ScrewPlace> screwPlaces(int hp) {
        if (hp < 1) hp = 1;
        const float w = (float)hp;
        std::vector<ScrewPlace> screws;
        auto add = [&screws](float xHp, bool top) {
            ScrewPlace s;
            s.xHp = xHp;
            s.top = top;
            screws.push_back(s);
        };
        if (hp == 1) {
            add(0.5f, true);
            add(0.5f, false);
        } else if (hp <= 8) {
            add(0.5f, true);
            add(w - 0.5f, false);
        } else {
            // A screw's middle half an HP in from each side edge, at the corners, or 1 HP more, 1 HP in from them
            const float in = hp <= 13 ? 0.5f : 1.5f;
            add(in, true);
            add(w - in, true);
            add(in, false);
            add(w - in, false);
        }
        return screws;
    }

    std::vector<ScrewPlace> joinedScrewPlaces(int setHp, int offsetHp, int ownHp) {
        std::vector<ScrewPlace> own;
        for (ScrewPlace place : screwPlaces(setHp)) {
            // Every centre is on a half HP, so none sits on the edge between two panels
            place.xHp -= (float)offsetHp;
            if (place.xHp > 0.f && place.xHp < (float)ownHp) own.push_back(place);
        }
        return own;
    }
}} // namespace hi::ui
