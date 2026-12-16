#pragma once
/*
 * MenuHelpers.hpp — the menu pieces every module's context menus share: the undo step each change
 * from them records, the stay-open menu item with its factories, long lists split into submenus,
 * section headers, "Apply to ▸" with its channel-set rows, and sliders bound to a float.
 */
#include "../../plugin.hpp"
#include "../CentsText.hpp"
#include "../ChannelSets.hpp"
#include <functional>
#include <memory>
#include <string>
#include <vector>
namespace hi { namespace ui { namespace menu {
    using Menu = rack::ui::Menu;

    // The module a menu's items belong to, which each keeps as it's built. Every item reads its module each frame, so
    // once the engine no longer has it, such as after Undo takes back the module's add while its menu is open, every
    // item stops reading and changing it.
    struct MenuModule {
        rack::engine::Module* module = nullptr;   // nullptr: none, for items built outside a ModuleScope
        int64_t id = -1;                          // the module's id, by which the engine has it
        MenuModule() {}
        // `module`, as the engine has it now; nullptr is none.
        explicit MenuModule(rack::engine::Module* module);
        // Whether the engine no longer has the module, which is never so for none. UI thread only.
        bool gone() const;
    };

    // What comes before an item's text in its undo step's name, read as the step is recorded, so it follows a change
    // to the text of an item the submenu was opened from; empty for none.
    using StepPath = std::function<std::string()>;

    // While it lives, every item and slider built belongs to `module`, and one built with no scope belongs to none. A
    // module's menu opens one as it starts building its items. Each stay-open item opens one around building its
    // submenu, for its own module, with a `path` that reads its own step's name and a space, which comes before each
    // row's step name, so the rows read like the menus the user went through, such as "Strum Direction Up". UI thread
    // only.
    class ModuleScope {
    public:
        explicit ModuleScope(rack::engine::Module* module);
        ModuleScope(const MenuModule& module, StepPath path);
        ~ModuleScope();
        ModuleScope(const ModuleScope&) = delete;
        ModuleScope& operator=(const ModuleScope&) = delete;
        // The innermost scope's module and path, which each item and slider keeps as it's built.
        static const MenuModule& module();
        static const StepPath& path();
    private:
        MenuModule outerModule;
        StepPath outerPath;
    };

    // Undo, as Menu changes undo in docs/design.md says: each change from a module's menus is one step in Rack's undo
    // history holding the module's JSON before and after it, as Rack's own Initialize records itself, so Undo loads
    // the module as it was and Redo as it became. A change that leaves the JSON as it was records nothing, as Rack's
    // knob drag records only a knob that moved.

    // One change to a module, from start() to finish(), such as a slider's drag.
    class ChangeRecord {
    public:
        ChangeRecord() {}
        ChangeRecord(const ChangeRecord&) = delete;
        ChangeRecord& operator=(const ChangeRecord&) = delete;
        ~ChangeRecord();                                  // drops a change not finished
        // Starts a change to `module`, taking its JSON; none, or one gone, records nothing.
        void start(const MenuModule& module);
        // Finishes the change, recording it as one step named `name` if the module's JSON changed and the module isn't
        // gone.
        void finish(const std::string& name);
    private:
        void drop();
        MenuModule module;
        json_t* before = nullptr;
    };

    // Runs `change` as one step named `name` for `module`, as each item's click does; for none it records nothing, and
    // once the module is gone it doesn't run `change`, which would write to it.
    void recordChange(const MenuModule& module, const std::string& name, const std::function<void()>& change);

    // A menu item that keeps its menu open when clicked, so several settings can be changed
    // without reopening it, as **Menus stay open** in docs/design.md describes. Rack closes a menu
    // when an item's action event is still consumed after onAction, so onAction unconsumes it; a
    // Ctrl-click, which Rack doesn't consume, stays open too.
    // The text, right-hand text, tick and enabled state are functions, read every frame in step(),
    // so the open menu follows each change. A disabled item ignores clicks and shows its reason, if
    // it has one, as its right-hand text, since Rack's menu items have no tooltips.
    // With buildSubmenu set the item opens a submenu, which Rack builds again each time the item is
    // hovered.
    // Its action runs as one undo step for the module of the ModuleScope it was built in, named its step
    // name: its scope's path, then its text, or its own name where its text says nothing without its
    // section, such as a TIME knob's "Constant time". Once its module is gone it reads nothing, keeps showing what
    // it last showed, disabled, and opens no submenu.
    struct StayOpenItem : rack::ui::MenuItem {
        std::function<std::string()> getText;
        std::function<std::string()> getRightText;
        std::function<bool()> isChecked;          // empty: no tick
        std::function<bool()> isEnabled;          // empty: always enabled
        std::string disabledReason;               // the right-hand text while disabled, if not empty
        std::function<void()> action;             // empty: does nothing, as a submenu's parent
        std::function<void(Menu*)> buildSubmenu;  // empty: opens no submenu
        MenuModule owner;                         // the module it reads and changes
        StepPath undoPath;                        // what comes before its text in its step name
        std::string ownStepText;                  // its step name's text in place of its own, if not empty
        bool partOfList = false;                  // a submenu holding one part of a long list, adding nothing to its rows' step names
        std::function<std::string()> rowsKey;     // empty: its open submenu is never built again
        std::string builtRowsKey;                 // rowsKey's value when its submenu was built

        // Takes the module and path of the innermost ModuleScope.
        StayOpenItem();
        // Disables the item while `enabled` returns false, with `reason` as its right-hand text, and a submenu's parent
        // opens no submenu while it's disabled.
        StayOpenItem* enabledWhen(std::function<bool()> enabled, std::string reason = "");
        // Shows what `value` returns as the right-hand text: on a submenu's parent, the value the
        // submenu picks, in the short form its ticked row shows, or "" when no row is ticked.
        StayOpenItem* withValue(std::function<std::string()> value);
        // Ticks it while `ticked` returns true, after its right-hand text: for a submenu's parent whose
        // right-hand text already says something else, such as a MOS generator row's cents, so it shows
        // the pick playing within it by a tick instead of a value (Menus stay open in docs/design.md).
        StayOpenItem* tickedWhen(std::function<bool()> ticked);
        // Names its undo step `text`, after its path, in place of its own text, which says nothing
        // without its knob, such as "Rise Constant time" for RISE TIME's "Constant time" or "Apply slew
        // rise time to" for its "Apply to ▸", whose rows then read "Apply slew rise time to Odd".
        StayOpenItem* withStepName(std::string text);
        // Builds its submenu again, while it's open, once what `key` returns changes: for a submenu
        // whose rows are built from state that can change while it's open, such as the tuning's steps,
        // which an undo can change, so the open menu follows every change (Menus stay open in
        // docs/design.md).
        StayOpenItem* rebuildsWhen(std::function<std::string()> key);
        // The name of its undo step, and of each of its submenu's rows' before their own text.
        std::string stepName() const;
        // Builds its open submenu again if its rowsKey changed since it was built, as step() does each
        // frame before placing the submenu beside it.
        void followRows();
        // Reads its text, right-hand text, tick and enabled state from its functions, as step() does each
        // frame, or once its module is gone, disables itself and reads nothing.
        void refresh();
        // Builds its submenu's rows into `into`, as createChildMenu does for the submenu it opens: in a ModuleScope
        // of its module whose path reads its own step name, so each row's step reads like the menus the user went
        // through, such as "Tuning EDO 31 (38.71¢)".
        void buildRows(Menu* into);
        void step() override;
        void onAction(const ActionEvent& e) override;
        Menu* createChildMenu() override;
    };

    // A menu of its own holding `source`'s submenu, as a panel display opens it on a click, such as PolyQuanta's TUNING
    // box opening the Tuning item's: built as the item builds its submenu, so its rows read, act and name their undo
    // steps as the item's do, and built again while it's open once the item's rowsKey changes, as the item's open
    // submenu is (Menus stay open in docs/design.md). It owns `source`, which no menu holds.
    struct SourcedMenu : rack::ui::Menu {
        std::unique_ptr<StayOpenItem> source;
        explicit SourcedMenu(StayOpenItem* source);
        // Builds its rows again if the source's rowsKey changed since they were built, as step() does each frame.
        void followRows();
        void step() override;
    };
    // Opens `source`'s submenu at the mouse in a SourcedMenu, as Rack's createMenu opens a menu, for a panel display's
    // click. Takes `source`.
    SourcedMenu* openSourcedMenu(StayOpenItem* source);

    // The factories, which mirror Rack's createMenuItem helpers. Each item's text and right-hand
    // text are fixed; set getText or getRightText for text that changes while the menu is open.
    // An item that runs `action`.
    StayOpenItem* createItem(std::string text, std::string rightText, std::function<void()> action);
    // An item that runs `action`, ticked while `checked` returns true.
    StayOpenItem* createCheckItem(std::string text, std::string rightText,
                                  std::function<bool()> checked, std::function<void()> action);
    // An item that flips *ptr, ticked while it's true.
    StayOpenItem* createBoolPtrItem(std::string text, bool* ptr);
    // A submenu's parent: `build` fills the submenu each time it opens.
    StayOpenItem* createSubmenuItem(std::string text, std::function<void(Menu*)> build);
    // A submenu holding one part of a long list, such as "31-60": its rows' step names leave it out, so
    // they read as the list's own, such as "Tuning EDO 31 (38.71¢)".
    StayOpenItem* createListPartItem(std::string text, std::function<void(Menu*)> build);
    // Runs `change` as one undo step for the item that hands it over, for an action that changes the module in only
    // one part of it, such as an import, which changes the tuning only once its file dialog has returned a file.
    using RecordStep = std::function<void(const std::function<void()>& change)>;
    // An item that closes its menu, for a one-off action, such as an import from a file (Menus stay open in
    // docs/design.md): a StayOpenItem in all but its click, so it reads its text, right-hand text and enabled state each
    // frame, and a disabled one shows its reason, but its click closes the menu as Rack's own items do. Its action is
    // handed a RecordStep, which runs the part that changes the module as one undo step, named as a stay-open item's
    // would be, so a file dialog's wait, while process() runs on, is no part of the step, and a cancelled dialog records
    // none. Once its module is gone, its action doesn't run.
    struct ClosingItem : StayOpenItem {
        std::function<void(const RecordStep&)> closingAction;
        void onAction(const ActionEvent& e) override;
    };
    ClosingItem* createClosingItem(std::string text, std::string rightText,
                                   std::function<void(const RecordStep&)> action);

    // Adds menu rows 0..N-1 through addRows(menu, first, last): directly for up to 36 rows, in two
    // submenus for up to 72, and in three above that. Each submenu is titled title(first, last), such as the Root
    // menu's "A–D#", or without `title` by its first and last row's numbers, counted from 0, as the Degrees rows
    // number themselves, such as "0..26". With `value`, each submenu shows value(first, last) as its value, such as
    // the Root row playing within it, or "" for none.
    void addRowsInSubmenus(Menu* menu, int N, const std::function<void(Menu*, int, int)>& addRows,
                           const std::function<std::string(int, int)>& title = std::function<std::string(int, int)>(),
                           const std::function<std::string(int, int)>& value = std::function<std::string(int, int)>());

    // A separator, then a label naming the section that follows.
    void addSection(Menu* m, const char* label);

    // A menu slider at the width every menu slider shares. It owns its quantity, since Rack's Slider doesn't, so each
    // menu opened would leave its sliders' quantities behind. Each drag is one undo step for the module of the
    // ModuleScope it was built in, whatever its mouse button, a double-click's reset to the default included, since
    // Rack sends the double-click within the second click's drag, and a click without a move changes nothing, so
    // records nothing. Once its module is gone it deletes its quantity, which reads the module, so it shows an empty
    // bar and a drag changes nothing, as Rack's Slider does without a quantity.
    struct MenuSlider : rack::ui::Slider {
        MenuModule owner;                        // the module its quantity reads and changes
        StepPath undoPath;                       // what comes before its own name in its step name
        std::string ownStepText;                 // its own name in its step name
        ChangeRecord drag;

        // A slider for `quantity`, its step named `name` after its scope's path, or its quantity's label when empty.
        MenuSlider(rack::Quantity* quantity, const std::string& name);
        ~MenuSlider() override;
        // Its step's name: its scope's path, then its own name.
        std::string stepName() const;
        void step() override;
        void onDragStart(const DragStartEvent& e) override;
        void onDragEnd(const DragEndEvent& e) override;
        // A drag's start and end, which onDragStart and onDragEnd call around Rack's own, which lock and unlock the
        // cursor.
        void startDrag();
        void endDrag();
    };
    // Adds a MenuSlider for `quantity`, such as a FloatMenuQuantity bound to a setting, its undo step named `name`, or
    // its quantity's label when empty.
    void addSlider(Menu* menu, rack::Quantity* quantity, const std::string& name = "");

    // A set of channels "Apply to ▸" offers, by the name its row shows.
    struct ChannelSet {
        std::string name;
        hi::dsp::ChannelMask channels;
    };
    // All, Odd and Even of `count` channels, in the one order every "Apply to ▸" lists them (Batch menus in
    // docs/design.md).
    std::vector<ChannelSet> channelSets(int count);
    // Each channel of `count` but `self`, counted from 0, as a set of its own named by the panel's number, "Ch. 1" on,
    // short so "Apply to ▸" stays narrow (Batch menus).
    std::vector<ChannelSet> otherChannels(int count, int self);
    // A row for each set, named after it, that calls apply(c) for each channel c of the set below `count`, through
    // hi::dsp::forEachChannel.
    void addChannelSetRows(Menu* menu, const std::vector<ChannelSet>& sets, int count,
                           const std::function<void(int)>& apply);
    // "Apply to ▸", titled `text`, in channel `self`'s menu: a submenu of the sets, then, after a separator, each other
    // channel alone (otherChannels), each row applying the channel's value to every channel of its set through
    // apply(c), so a setting set on one channel can be given to others.
    StayOpenItem* createApplyToItem(std::string text, std::vector<ChannelSet> sets, int count, int self,
                                    std::function<void(int)> apply);
}}} // namespace hi::ui::menu
//───────────────────────────────────────────────────────────────────────────────
// Helper Quantity for menu sliders bound directly to a float*
// Put this before any code that uses `FloatMenuQuantity`.
struct FloatMenuQuantity : rack::Quantity {
    float* ref = nullptr;
    float minV = 0.f, maxV = 1.f, defV = 0.f;
    std::string label, unit;
    int prec = 2;

    FloatMenuQuantity(float* r, float mn, float mx, float df,
                    std::string lab, std::string un = "", int pr = 2)
        : ref(r), minV(mn), maxV(mx), defV(df),
        label(std::move(lab)), unit(std::move(un)), prec(pr) {}
    void  setValue(float v) override {
        if (v < minV) v = minV;
        if (v > maxV) v = maxV;
        *ref = v;
    }
    float getValue() override        { return *ref; }
    float getDefaultValue() override { return defV; }
    float getMinValue() override     { return minV; }
    float getMaxValue() override     { return maxV; }
    std::string getLabel() override  { return label; }
    std::string getUnit() override   { return unit; }
    int   getDisplayPrecision() override { return prec; }
};
//───────────────────────────────────────────────────────────────────────────────

// A slider in cents bound to a float, which reads with two decimals, as every cents value in the menus does, such as
// "25.00¢" (Cents to two decimals in docs/design.md), where Rack would show significant digits.
struct CentsMenuQuantity : FloatMenuQuantity {
    CentsMenuQuantity(float* r, float mn, float mx, float df, std::string lab)
        : FloatMenuQuantity(r, mn, mx, df, std::move(lab)) {}
    std::string getDisplayValueString() override { return hi::ui::centsText(getValue()); }
};
//───────────────────────────────────────────────────────────────────────────────

// Helper Quantity that exposes a 0–100% slider while storing a 0–1 float.
// Useful for “amount/strength” style controls that live as normalized floats.
struct PercentMenuQuantity : rack::Quantity {
    float* ref = nullptr;
    float  defPct = 100.f;       // default shown in percent
    std::string label;
    int prec = 0;                // typically we want integer % steps

    explicit PercentMenuQuantity(float* r,
                                 std::string lab,
                                 float defPercent = 100.f,
                                 int displayPrecision = 0)
        : ref(r), defPct(defPercent), label(std::move(lab)), prec(displayPrecision) {}

    void  setValue(float v) override {
        if (v < 0.f)   v = 0.f;
        if (v > 100.f) v = 100.f;
        *ref = v / 100.f;        // store normalized 0..1
    }
    float getValue() override        { return *ref * 100.f; }  // show 0..100
    float getDefaultValue() override { return defPct; }
    float getMinValue() override     { return 0.f; }
    float getMaxValue() override     { return 100.f; }
    std::string getLabel() override  { return label; }
    std::string getUnit() override   { return " %"; }
    int   getDisplayPrecision() override { return prec; }
};
//───────────────────────────────────────────────────────────────────────────────
