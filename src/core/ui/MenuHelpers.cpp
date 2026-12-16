#include "MenuHelpers.hpp"
#include <utility>
namespace hi { namespace ui { namespace menu {
    MenuModule::MenuModule(rack::engine::Module* m) : module(m), id(m ? m->id : -1) {}

    bool MenuModule::gone() const { return module && APP->engine->getModule(id) != module; }

    // The innermost ModuleScope's module and path
    static MenuModule scopeModule;
    static StepPath scopePath;

    ModuleScope::ModuleScope(rack::engine::Module* module) : ModuleScope(MenuModule(module), StepPath()) {}

    ModuleScope::ModuleScope(const MenuModule& module, StepPath path) : outerModule(scopeModule), outerPath(scopePath) {
        scopeModule = module;
        scopePath = std::move(path);
    }

    ModuleScope::~ModuleScope() {
        scopeModule = outerModule;
        scopePath = std::move(outerPath);
    }

    const MenuModule& ModuleScope::module() { return scopeModule; }
    const StepPath& ModuleScope::path() { return scopePath; }

    ChangeRecord::~ChangeRecord() { drop(); }

    void ChangeRecord::drop() {
        if (before) json_decref(before);
        before = nullptr;
        module = MenuModule();
    }

    // The JSON is the engine's, as Rack's own Initialize takes it, under the engine's lock shared with the audio
    // thread; Undo loads it under the lock held alone, so process() never runs during the load.
    void ChangeRecord::start(const MenuModule& m) {
        drop();
        if (!m.module || m.gone()) return;
        module = m;
        before = APP->engine->moduleToJson(module.module);
    }

    void ChangeRecord::finish(const std::string& name) {
        if (!before || module.gone()) {
            drop();
            return;
        }
        json_t* after = APP->engine->moduleToJson(module.module);
        if (json_equal(before, after)) {
            json_decref(after);
            drop();
            return;
        }
        rack::history::ModuleChange* step = new rack::history::ModuleChange;
        step->name = name;
        step->moduleId = module.id;
        step->oldModuleJ = before;          // the history owns both now
        step->newModuleJ = after;
        before = nullptr;
        drop();
        APP->history->push(step);
    }

    void recordChange(const MenuModule& module, const std::string& name, const std::function<void()>& change) {
        if (module.gone()) return;
        ChangeRecord record;
        record.start(module);
        change();
        record.finish(name);
    }

    // An item's text as its undo step names it: without a closing "…", which says only that a dialog comes, as Menu
    // changes undo in docs/design.md says.
    static std::string stepText(std::string text) {
        static const std::string kEllipsis = "\xE2\x80\xA6";
        if (text.size() >= kEllipsis.size() && text.compare(text.size() - kEllipsis.size(), kEllipsis.size(), kEllipsis) == 0)
            text.erase(text.size() - kEllipsis.size());
        return text;
    }

    // A step's name: what `path` reads, then the item's own text as stepText gives it.
    static std::string stepName(const StepPath& path, const std::string& text) {
        return (path ? path() : std::string()) + stepText(text);
    }

    StayOpenItem::StayOpenItem() : owner(ModuleScope::module()), undoPath(ModuleScope::path()) {}

    StayOpenItem* StayOpenItem::enabledWhen(std::function<bool()> enabled, std::string reason) {
        isEnabled = std::move(enabled);
        disabledReason = std::move(reason);
        return this;
    }

    StayOpenItem* StayOpenItem::withValue(std::function<std::string()> value) {
        getRightText = std::move(value);
        return this;
    }

    StayOpenItem* StayOpenItem::tickedWhen(std::function<bool()> ticked) {
        isChecked = std::move(ticked);
        return this;
    }

    StayOpenItem* StayOpenItem::withStepName(std::string text) {
        ownStepText = std::move(text);
        return this;
    }

    StayOpenItem* StayOpenItem::rebuildsWhen(std::function<std::string()> key) {
        rowsKey = std::move(key);
        return this;
    }

    std::string StayOpenItem::stepName() const {
        return menu::stepName(undoPath, !ownStepText.empty() ? ownStepText : getText ? getText() : text);
    }

    // Rack builds a submenu as its item is hovered and keeps it until another item is, so a submenu whose rows an
    // undo made stale is replaced the way Rack replaces it then.
    void StayOpenItem::followRows() {
        Menu* parentMenu = dynamic_cast<Menu*>(parent);
        if (!rowsKey || owner.gone() || !parentMenu || parentMenu->activeEntry != this || !parentMenu->childMenu) return;
        if (rowsKey() == builtRowsKey) return;
        parentMenu->setChildMenu(createChildMenu());
    }

    void StayOpenItem::step() {
        followRows();
        // Rack places a submenu beside its parent item once, as it opens, so keep it there when a
        // change in the open menu, such as an item's new value, resizes or moves the parent menu.
        // Before MenuItem::step(), box still has the width the menu gave it, as when Rack placed it.
        if (buildSubmenu) {
            Menu* parentMenu = dynamic_cast<Menu*>(parent);
            if (parentMenu && parentMenu->activeEntry == this && parentMenu->childMenu)
                parentMenu->childMenu->box.pos = parentMenu->box.pos.plus(box.getTopRight());
        }
        refresh();
        rack::ui::MenuItem::step();
    }

    void StayOpenItem::refresh() {
        if (owner.gone()) {
            disabled = true;           // its text and right-hand text stay as they last were
            return;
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
    }

    void StayOpenItem::onAction(const ActionEvent& e) {
        if (action) recordChange(owner, stepName(), action);
        e.unconsume();
    }

    // A greyed item's submenu doesn't open, as a greyed menu item's doesn't elsewhere
    Menu* StayOpenItem::createChildMenu() {
        if (!buildSubmenu || owner.gone() || (isEnabled && !isEnabled())) return nullptr;
        Menu* sub = new Menu;
        buildRows(sub);
        return sub;
    }

    void StayOpenItem::buildRows(Menu* into) {
        // The rows' path reads this item's step name when they record, through copies of what it reads, so it
        // follows a change to its text, and needs this item to outlive none of them
        StepPath rowsPath = undoPath;
        if (!partOfList) {
            const StepPath path = undoPath;
            const std::string own = ownStepText, fixed = text;
            const std::function<std::string()> readText = getText;
            rowsPath = [path, own, fixed, readText]{
                return menu::stepName(path, !own.empty() ? own : readText ? readText() : fixed) + " ";
            };
        }
        ModuleScope scope(owner, rowsPath);
        builtRowsKey = rowsKey ? rowsKey() : std::string();
        buildSubmenu(into);
    }

    SourcedMenu::SourcedMenu(StayOpenItem* s) : source(s) {
        if (source->buildSubmenu && !source->owner.gone()) source->buildRows(this);
    }

    // Its rows replaced as an item's open submenu is replaced, its open submenu, if any, closed with them
    void SourcedMenu::followRows() {
        if (!source->rowsKey || source->owner.gone() || source->rowsKey() == source->builtRowsKey) return;
        setChildMenu(nullptr);
        activeEntry = nullptr;
        clearChildren();
        source->buildRows(this);
    }

    void SourcedMenu::step() {
        followRows();
        Menu::step();
    }

    SourcedMenu* openSourcedMenu(StayOpenItem* source) {
        SourcedMenu* menu = new SourcedMenu(source);
        menu->box.pos = APP->scene->mousePos;
        rack::ui::MenuOverlay* overlay = new rack::ui::MenuOverlay;
        overlay->addChild(menu);
        APP->scene->addChild(overlay);
        return menu;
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

    StayOpenItem* createListPartItem(std::string text, std::function<void(Menu*)> build) {
        StayOpenItem* item = createSubmenuItem(std::move(text), std::move(build));
        item->partOfList = true;
        return item;
    }

    // Leaves the event consumed, so Rack closes the menu, after handing the action its RecordStep
    void ClosingItem::onAction(const ActionEvent& e) {
        if (!closingAction || owner.gone()) return;
        const MenuModule module = owner;
        const std::string name = stepName();
        closingAction([&module, &name](const std::function<void()>& change){ recordChange(module, name, change); });
    }

    ClosingItem* createClosingItem(std::string text, std::string rightText,
                                   std::function<void(const RecordStep&)> action) {
        ClosingItem* item = new ClosingItem;
        item->getText = [text]{ return text; };
        item->getRightText = [rightText]{ return rightText; };
        item->closingAction = std::move(action);
        return item;
    }

    void addRowsInSubmenus(Menu* menu, int N, const std::function<void(Menu*, int, int)>& addRows,
                           const std::function<std::string(int, int)>& title,
                           const std::function<std::string(int, int)>& value) {
        auto addSubmenu = [&](int first, int last) {
            StayOpenItem* part = createListPartItem(title ? title(first, last) : rack::string::f("%d..%d", first, last),
                [addRows, first, last](Menu* sub){ addRows(sub, first, last); });
            if (value) part->withValue([value, first, last]{ return value(first, last); });
            menu->addChild(part);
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

    MenuSlider::MenuSlider(rack::Quantity* q, const std::string& name)
        : owner(ModuleScope::module()), undoPath(ModuleScope::path()), ownStepText(name.empty() ? q->getLabel() : name) {
        quantity = q;
        box.size.x = 220.f;
    }

    MenuSlider::~MenuSlider() { delete quantity; }

    void MenuSlider::step() {
        if (quantity && owner.gone()) {
            delete quantity;
            quantity = nullptr;
        }
        rack::ui::Slider::step();
    }

    void MenuSlider::startDrag() { drag.start(owner); }
    std::string MenuSlider::stepName() const { return menu::stepName(undoPath, ownStepText); }

    void MenuSlider::endDrag() { drag.finish(stepName()); }

    // Rack's Slider moves its value in a drag with any mouse button, though it locks the cursor only for the left one,
    // so every drag is a step, whatever its button
    void MenuSlider::onDragStart(const DragStartEvent& e) {
        startDrag();
        rack::ui::Slider::onDragStart(e);
    }

    void MenuSlider::onDragEnd(const DragEndEvent& e) {
        rack::ui::Slider::onDragEnd(e);
        endDrag();
    }

    void addSlider(Menu* menu, rack::Quantity* quantity, const std::string& name) {
        menu->addChild(new MenuSlider(quantity, name));
    }

    std::vector<ChannelSet> channelSets(int count) {
        return {{"All", hi::dsp::allChannels(count)},
                {"Odd", hi::dsp::oddChannels(count)},
                {"Even", hi::dsp::evenChannels(count)}};
    }

    void addChannelSetRows(Menu* menu, const std::vector<ChannelSet>& sets, int count,
                           const std::function<void(int)>& apply) {
        for (const ChannelSet& set : sets) {
            const hi::dsp::ChannelMask channels = set.channels;
            menu->addChild(createItem(set.name, "",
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
            addChannelSetRows(sub, sets, count, apply);
            sub->addChild(new rack::ui::MenuSeparator);
            addChannelSetRows(sub, otherChannels(count, self), count, apply);
        });
    }
}}} // namespace hi::ui::menu
