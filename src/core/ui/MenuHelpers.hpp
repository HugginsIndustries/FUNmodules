#pragma once
/*
 * MenuHelpers.hpp — the menu pieces every module's context menus share: the stay-open menu item
 * with its factories, long lists split into submenus, section headers, the batch menus' channel-set
 * rows and "Apply to ▸", and slider quantities bound to a float.
 */
#include "../../plugin.hpp"
#include "../CentsText.hpp"
#include "../ChannelSets.hpp"
#include <functional>
#include <string>
#include <vector>
namespace hi { namespace ui { namespace menu {
    using Menu = rack::ui::Menu;

    // A menu item that keeps its menu open when clicked, so several settings can be changed
    // without reopening it, as **Menus stay open** in docs/design.md describes. Rack closes a menu
    // when an item's action event is still consumed after onAction, so onAction unconsumes it; a
    // Ctrl-click, which Rack doesn't consume, stays open too.
    // The text, right-hand text, tick and enabled state are functions, read every frame in step(),
    // so the open menu follows each change. A disabled item ignores clicks and shows its reason, if
    // it has one, as its right-hand text, since Rack's menu items have no tooltips.
    // With buildSubmenu set the item opens a submenu, which Rack builds again each time the item is
    // hovered.
    struct StayOpenItem : rack::ui::MenuItem {
        std::function<std::string()> getText;
        std::function<std::string()> getRightText;
        std::function<bool()> isChecked;          // empty: no tick
        std::function<bool()> isEnabled;          // empty: always enabled
        std::string disabledReason;               // the right-hand text while disabled, if not empty
        std::function<void()> action;             // empty: does nothing, as a submenu's parent
        std::function<void(Menu*)> buildSubmenu;  // empty: opens no submenu

        // Disables the item while `enabled` returns false, with `reason` as its right-hand text.
        StayOpenItem* enabledWhen(std::function<bool()> enabled, std::string reason = "");
        // Shows what `value` returns as the right-hand text: on a submenu's parent, the value the
        // submenu picks, in the short form its ticked row shows, or "" when no row is ticked.
        StayOpenItem* withValue(std::function<std::string()> value);
        void step() override;
        void onAction(const ActionEvent& e) override;
        Menu* createChildMenu() override;
    };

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

    // Adds menu rows 0..N-1 through addRows(menu, first, last): directly for up to 36 rows, in two
    // submenus for up to 72, and in three above that. Each submenu is titled with its first and last
    // row's numbers, counted from 0, as the Root and Degrees rows number themselves.
    void addRowsInSubmenus(Menu* menu, int N, const std::function<void(Menu*, int, int)>& addRows);

    // A separator, then a label naming the section that follows.
    void addSection(Menu* m, const char* label);

    // A slider for `quantity`, such as a FloatMenuQuantity bound to a setting, at the width every menu slider shares.
    // The slider owns the quantity.
    void addSlider(Menu* menu, rack::Quantity* quantity);

    // A set of channels a batch menu or "Apply to ▸" offers, by the name its row shows.
    struct ChannelSet {
        std::string name;
        hi::dsp::ChannelMask channels;
    };
    // All, Odd and Even of `count` channels, in the one order every batch menu and "Apply to ▸" lists them (Batch
    // menus in docs/design.md).
    std::vector<ChannelSet> channelSets(int count);
    // Each channel of `count` but `self`, counted from 0, as a set of its own named by the panel's number, "Ch. 1" to
    // "Ch. 16", short so "Apply to ▸" stays narrow (Batch menus).
    std::vector<ChannelSet> otherChannels(int count, int self);
    // A row for each set, its name followed by `suffix`, such as "Odd on", that calls apply(c) for each channel c
    // of the set below `count`, through hi::dsp::forEachChannel.
    void addChannelSetRows(Menu* menu, const std::vector<ChannelSet>& sets, int count, const std::string& suffix,
                           const std::function<void(int)>& apply);
    // "Apply to ▸", titled `text`, in channel `self`'s menu: a submenu of the sets, then, after a separator, each other
    // channel alone (otherChannels), each row applying the channel's value to every channel of its set through
    // apply(c), so a setting set on one channel can be given to others.
    StayOpenItem* createApplyToItem(std::string text, std::vector<ChannelSet> sets, int count, int self,
                                    std::function<void(int)> apply);
    // A batch menu for an on/off setting: a submenu titled `text` with the sets' rows turning it on, then, after a
    // separator, their rows turning it off, each calling set(c, on) for each channel of its set.
    StayOpenItem* createOnOffBatchItem(std::string text, std::vector<ChannelSet> sets, int count,
                                       std::function<void(int, bool)> set);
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
// "Detune: 25.00¢" or "Depth: 20.00¢" (Cents to two decimals in docs/design.md), where Rack would show significant
// digits.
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
