#include "MenuHelpers.hpp"
#include <utility>
namespace hi { namespace ui { namespace menu {
    StayOpenItem* StayOpenItem::enabledWhen(std::function<bool()> enabled, std::string reason) {
        isEnabled = std::move(enabled);
        disabledReason = std::move(reason);
        return this;
    }

    StayOpenItem* StayOpenItem::withValue(std::function<std::string()> value) {
        getRightText = std::move(value);
        return this;
    }

    void StayOpenItem::step() {
        // Rack places a submenu beside its parent item once, as it opens, so keep it there when a
        // change in the open menu, such as an item's new value, resizes or moves the parent menu.
        // Before MenuItem::step(), box still has the width the menu gave it, as when Rack placed it.
        if (buildSubmenu) {
            Menu* parentMenu = dynamic_cast<Menu*>(parent);
            if (parentMenu && parentMenu->activeEntry == this && parentMenu->childMenu)
                parentMenu->childMenu->box.pos = parentMenu->box.pos.plus(box.getTopRight());
        }
        if (getText) text = getText();
        disabled = isEnabled && !isEnabled();
        std::string right = (disabled && !disabledReason.empty()) ? disabledReason
                          : (getRightText ? getRightText() : std::string());
        auto append = [&right](const char* mark) {
            if (!right.empty()) right += "  ";
            right += mark;
        };
        if (isChecked && isChecked()) append(CHECKMARK_STRING);
        if (buildSubmenu) append(RIGHT_ARROW);
        rightText = right;
        rack::ui::MenuItem::step();
    }

    void StayOpenItem::onAction(const ActionEvent& e) {
        if (action) action();
        e.unconsume();
    }

    Menu* StayOpenItem::createChildMenu() {
        if (!buildSubmenu) return nullptr;
        Menu* sub = new Menu;
        buildSubmenu(sub);
        return sub;
    }

    static StayOpenItem* createWithText(std::string text, std::string rightText) {
        StayOpenItem* item = new StayOpenItem;
        item->getText = [text]{ return text; };
        item->getRightText = [rightText]{ return rightText; };
        return item;
    }

    StayOpenItem* createItem(std::string text, std::string rightText, std::function<void()> action) {
        StayOpenItem* item = createWithText(std::move(text), std::move(rightText));
        item->action = std::move(action);
        return item;
    }

    StayOpenItem* createCheckItem(std::string text, std::string rightText,
                                  std::function<bool()> checked, std::function<void()> action) {
        StayOpenItem* item = createItem(std::move(text), std::move(rightText), std::move(action));
        item->isChecked = std::move(checked);
        return item;
    }

    StayOpenItem* createBoolPtrItem(std::string text, bool* ptr) {
        return createCheckItem(std::move(text), "", [ptr]{ return *ptr; }, [ptr]{ *ptr = !*ptr; });
    }

    StayOpenItem* createSubmenuItem(std::string text, std::function<void(Menu*)> build) {
        StayOpenItem* item = createWithText(std::move(text), "");
        item->buildSubmenu = std::move(build);
        return item;
    }

    void addRowsInSubmenus(Menu* menu, int N, const std::function<void(Menu*, int, int)>& addRows) {
        auto addSubmenu = [&](int first, int last) {
            menu->addChild(createSubmenuItem(rack::string::f("%d..%d", first, last),
                [addRows, first, last](Menu* sub){ addRows(sub, first, last); }));
        };
        if (N > 72) {
            // Thirds, the first ones taking the remainder
            const int base = N / 3, rem = N % 3;
            const int size1 = base + (rem > 0 ? 1 : 0);
            const int size2 = base + (rem > 1 ? 1 : 0);
            addSubmenu(0, size1 - 1);
            addSubmenu(size1, size1 + size2 - 1);
            addSubmenu(size1 + size2, N - 1);
        } else if (N > 36) {
            // Halves, the lower one taking the odd row
            const int halfLo = (N + 1) / 2;
            addSubmenu(0, halfLo - 1);
            addSubmenu(halfLo, N - 1);
        } else {
            addRows(menu, 0, N - 1);
        }
    }

    void addSection(Menu* m, const char* label) {
        m->addChild(new rack::ui::MenuSeparator);
        m->addChild(rack::createMenuLabel(label));
    }

    // A slider that deletes its quantity with itself, since Rack's Slider doesn't own its quantity, so each menu
    // opened would leave its sliders' quantities behind.
    struct OwningSlider : rack::ui::Slider {
        ~OwningSlider() override { delete quantity; }
    };

    void addSlider(Menu* menu, rack::Quantity* quantity) {
        auto* s = new OwningSlider();
        s->quantity = quantity;
        s->box.size.x = 220.f;
        menu->addChild(s);
    }

    std::vector<ChannelSet> channelSets(int count) {
        return {{"All", hi::dsp::allChannels(count)},
                {"Odd", hi::dsp::oddChannels(count)},
                {"Even", hi::dsp::evenChannels(count)}};
    }

    void addChannelSetRows(Menu* menu, const std::vector<ChannelSet>& sets, int count, const std::string& suffix,
                           const std::function<void(int)>& apply) {
        for (const ChannelSet& set : sets) {
            const hi::dsp::ChannelMask channels = set.channels;
            menu->addChild(createItem(suffix.empty() ? set.name : set.name + " " + suffix, "",
                [channels, count, apply]{ hi::dsp::forEachChannel(channels, count, apply); }));
        }
    }

    std::vector<ChannelSet> otherChannels(int count, int self) {
        std::vector<ChannelSet> out;
        for (int c = 0; c < count && c < 32; ++c)
            if (c != self) out.push_back({rack::string::f("Ch. %d", c + 1), hi::dsp::ChannelMask(1u) << c});
        return out;
    }

    StayOpenItem* createApplyToItem(std::string text, std::vector<ChannelSet> sets, int count, int self,
                                    std::function<void(int)> apply) {
        return createSubmenuItem(std::move(text), [sets, count, self, apply](Menu* sub){
            addChannelSetRows(sub, sets, count, "", apply);
            sub->addChild(new rack::ui::MenuSeparator);
            addChannelSetRows(sub, otherChannels(count, self), count, "", apply);
        });
    }

    StayOpenItem* createOnOffBatchItem(std::string text, std::vector<ChannelSet> sets, int count,
                                       std::function<void(int, bool)> set) {
        return createSubmenuItem(std::move(text), [sets, count, set](Menu* sub){
            addChannelSetRows(sub, sets, count, "on", [set](int c){ set(c, true); });
            sub->addChild(new rack::ui::MenuSeparator);
            addChannelSetRows(sub, sets, count, "off", [set](int c){ set(c, false); });
        });
    }
}}} // namespace hi::ui::menu
