/**
 * @file Blank.cpp
 * @author Christian Huggins (hugginsindustry@gmail.com)
 * @brief Blank — FUNmodules' plain panel, resizable from 1 HP
 * @license GPL-3.0-or-later
 * @sdk VCV Rack 2.6.6
 * @ingroup FUNmodules
 *
 * @copyright
 * Copyright (c) 2025 Huggins Industries
 *
 * @details
 * # Purpose
 * - A plain panel for filling gaps in the rack in the plugin's theme: its background and its screws, and nothing else
 *   (Blank panel in docs/design.md).
 * - It's added 1 HP wide, and dragging either edge resizes it a whole HP at a time, from 1 HP with no upper limit, as
 *   one undo step. A patch saves its width.
 *
 * # State & Persistence (JSON)
 * - `width`, in whole HP, and `panelTheme`, the module's pick of its theme and mode (Panel theme), saved and
 *   loaded through src/core/SettingsJson.hpp, which names each key.
 * - Rack's Initialize (onReset) returns the theme to Default and keeps the width, since that's its size in the rack
 *   rather than a setting (Initialize).
 *
 * # Panel
 * - Its background is drawn straight with nanovg in its panel color (hi::ui::layout::ThemedPanel), as Rack 2.6.6's own Blank
 *   draws its panel (https://github.com/VCVRack/Rack/blob/v2.6.6/src/core/Blank.cpp), rather than through an SVG
 *   panel's framebuffer, a texture of the panel's size at the rack's zoom, which a wide panel at a high zoom could take
 *   past the graphics card's largest texture.
 * - Its screws follow its width by the shared rule, joined with those of the main module's set it joins
 *   (hi::ui::layout::ThemedPanel, Panel screws and Joined panels).
 * - Joined into a main module's set, it shows the main module's theme, and its menu greys its own "Color ▸", "Mode ▸"
 *   and "Import theme file…", while its own pick stays saved for when it leaves the set (hi::ui::ThemePick::joinedMain,
 *   Joined panels).
 * - Its widget is the shared one (hi::ui::SharedModuleWidget), so it doesn't fade while it's bypassed (Bypass).
 * - A resize handle on each edge, drawn as nothing, takes the left button's drag, and every other click goes on to the
 *   module, so a right click opens its menu.
 * - In a dev build, its menu's "Test components" shows a sample of each of the plugin's components down its middle, in
 *   every state, the knob, jack and screw in its panel's colors and the switches and buttons in the theme builder's
 *   looks (Switches and buttons in docs/design.md), while it's wide enough for them. Nothing saves it.
 *
 * # Implementation Index (by name)
 * - Module (`struct Blank`), the resize's arithmetic (`resizedBox`, `handleWidthPx`), its move in the rack
 *   (`resizeBlank`), its undo step (`ResizeStep`), and the module menu (`appendBlankMenu`), which the module harness
 *   drives
 * - Widget (`struct BlankWidget`), its handles (`BlankResizeHandle`) and a dev build's component samples
 *   (`followSamples`)
 */

#include "plugin.hpp"
#include "core/SettingsJson.hpp"
#include "core/ui/MenuHelpers.hpp"
#include "core/DevVersion.hpp"
#include "core/ui/PanelComponents.hpp"
#include "core/ui/PanelLayout.hpp"
#include "core/ui/PanelMenus.hpp"
#include "core/ui/SharedModuleWidget.hpp"
#include <algorithm>
#include <cmath>

// ═════════════════════════════════════════════════════════════════════════════════════════
// Module - The Width and the Theme
// ═════════════════════════════════════════════════════════════════════════════════════════
// Its pick of its panel's theme, panelTheme, is hi::ui::ThemePick's (Panel theme).
struct Blank : Module, hi::ui::ThemePick {
    // A new Blank's width, so it drops into a 1 HP gap as it is (Blank panel in docs/design.md)
    static constexpr int kNewWidthHp = 1;

    // Its width in whole HP, at least 1, which its widget shows and its handles set. UI thread only.
    int width = kNewWidthHp;

    // Whether it shows the component samples, a dev build's "Test components", which nothing saves. UI thread only.
    bool testComponents = false;

    Blank() { config(0, 0, 0, 0); }

    json_t* dataToJson() override {
        json_t* rootJ = json_object();
        hi::dsp::panelWidthToJson(rootJ, width);
        hi::dsp::panelThemeToJson(rootJ, panelTheme);
        return rootJ;
    }

    // A key the patch lacks keeps what the module has, so a patch without them keeps a new module's width and theme
    void dataFromJson(json_t* rootJ) override {
        hi::dsp::panelWidthFromJson(rootJ, width);
        hi::dsp::panelThemeFromJson(rootJ, panelTheme);
    }

    // Rack's Initialize: the theme back to Default, and the width kept (Initialize in docs/design.md)
    void onReset(const ResetEvent& e) override {
        panelTheme = hi::ui::Theme();
        Module::onReset(e);
    }
};

// ═════════════════════════════════════════════════════════════════════════════════════════
// The Resize - Free Functions the Module Harness Drives
// ═════════════════════════════════════════════════════════════════════════════════════════

// The width in px of each resize handle of a Blank `hp` HP wide: a quarter of the panel's width, up to 1 HP, so the two
// leave at least the middle half of the panel to move the module by, which Rack moves from any part of a panel no child
// widget takes: 3.75 px each at 1 HP, leaving the middle 7.5 px, at Rack's 100% zoom. Rack 2.6.6's own Blank's handles
// are always 1 HP wide, which its least width, 3 HP, leaves room for
// (https://github.com/VCVRack/Rack/blob/v2.6.6/src/core/Blank.cpp), while a 1 HP Blank needs narrower ones.
static float handleWidthPx(int hp) {
    return std::min(RACK_GRID_WIDTH, (float)hp * RACK_GRID_WIDTH * 0.25f);
}

// The box of a Blank's widget whose box was `original` at a drag's start, once the drag has moved `dx` px from its
// right edge's handle or its left's: as wide as the drag makes it, to the nearest whole HP and at least 1 HP, with no
// upper limit, and from the left, keeping its right edge where it was, so it moves, as Rack's own Blank resizes.
static math::Rect resizedBox(math::Rect original, float dx, bool right) {
    math::Rect box = original;
    const float wanted = right ? original.size.x + dx : original.size.x - dx;
    box.size.x = std::max(1.f, std::round(wanted / RACK_GRID_WIDTH)) * RACK_GRID_WIDTH;
    if (!right) box.pos.x = original.pos.x + original.size.x - box.size.x;
    return box;
}

// Gives Blank widget `mw`, of module `m`, the box `box`, if the rack takes it there, and the module the box's width:
// the rack's requestModulePos refuses a box that overlaps another module, as it refuses one for Rack's own Blank, which
// leaves the widget and its width as they were. Returns whether it took the box.
static bool resizeBlank(app::ModuleWidget* mw, Blank* m, math::Rect box) {
    const math::Rect was = mw->box;
    mw->box = box;
    if (!APP->scene->rack->requestModulePos(mw, box.pos)) {
        mw->box = was;
        return false;
    }
    m->width = (int)std::round(mw->box.size.x / RACK_GRID_WIDTH);
    return true;
}

// The undo step of one resize, from a drag's start to its end, as Blank panel in docs/design.md asks: Rack's history has
// no resize action, so it's one complex step, "resize module", holding a change of the module's JSON, its width, and, for
// a resize from the left edge, the widget's move, which Rack's own ModuleMove takes back
// (https://github.com/VCVRack/Rack/blob/v2.6.6/src/history.cpp). A drag that ends at its starting width records nothing.
struct ResizeStep {
    ResizeStep() {}
    ResizeStep(const ResizeStep&) = delete;
    ResizeStep& operator=(const ResizeStep&) = delete;
    ~ResizeStep() { drop(); }

    // Takes the module's JSON and the widget's place at a drag's start.
    void start(app::ModuleWidget* mw) {
        drop();
        before = APP->engine->moduleToJson(mw->module);
        startPos = mw->box.pos;
    }

    // Records the resize since start(), if the width changed, as one step.
    void finish(app::ModuleWidget* mw) {
        if (!before) return;
        json_t* after = APP->engine->moduleToJson(mw->module);
        if (json_equal(before, after)) {
            json_decref(after);
            drop();
            return;
        }
        history::ComplexAction* resize = new history::ComplexAction;
        resize->name = "resize module";
        history::ModuleChange* change = new history::ModuleChange;
        change->moduleId = mw->module->id;
        change->oldModuleJ = before;
        change->newModuleJ = after;
        before = nullptr;
        resize->push(change);
        if (!mw->box.pos.equals(startPos)) {
            history::ModuleMove* move = new history::ModuleMove;
            move->moduleId = mw->module->id;
            move->oldPos = startPos;
            move->newPos = mw->box.pos;
            resize->push(move);
        }
        APP->history->push(resize);
    }

private:
    void drop() {
        if (before) json_decref(before);
        before = nullptr;
    }
    json_t* before = nullptr;
    math::Vec startPos;
};

// Blank's module menu: the shared Panel section with "Theme ▸" (hi::ui::appendPanelSection), so far its only one, and
// in a dev build, `devBuild`, "Test components", ticked while the Blank shows the component samples, and greyed, with
// the width they need as its reason, while it's narrower (Dev-build tools in docs/design.md). Its tick changes nothing
// a patch saves, so it records no step. Every item belongs to the module (hi::ui::menu::ModuleScope), so once it's gone,
// as after Undo takes back its add while its menu is open, they read and change nothing. A free function, so the module
// harness builds it without a window.
static void appendBlankMenu(ui::Menu* menu, Blank* m, bool devBuild) {
    hi::ui::menu::ModuleScope owner(m);
    hi::ui::appendPanelSection(menu, m);
    if (!devBuild) return;
    const int needed = hi::ui::layout::testComponentsHp();
    menu->addChild(hi::ui::menu::createBoolPtrItem("Test components", &m->testComponents)
                       ->enabledWhen([m, needed]{ return m->width >= needed; }, rack::string::f("Needs %d HP", needed)));
}

// ═════════════════════════════════════════════════════════════════════════════════════════
// ModuleWidget - The Panel, Its Screws and Its Handles
// ═════════════════════════════════════════════════════════════════════════════════════════

// A resize handle on one of the panel's edges, filling its height, which a drag with the left button resizes from
// (resizedBox and resizeBlank) as one undo step (ResizeStep). It draws nothing, since the panel shows only its
// background and screws (Blank panel in docs/design.md). Its other clicks go on to the module, so a right click opens
// the module's menu. While Rack's "Lock module positions" (settings::lockModules) is on, the left edge's handle takes no
// click either, since its drag moves the module, so the module's own click, which the lock keeps from moving it, takes
// its place, while the right edge's, which keeps the module where it is, still resizes. In the module browser, which
// has no module, a drag does nothing.
struct BlankResizeHandle : widget::Widget {
    bool right;
    math::Vec dragStart;
    math::Rect startBox;
    ResizeStep step;

    explicit BlankResizeHandle(bool right) : right(right) {}

    app::ModuleWidget* moduleWidget() {
        app::ModuleWidget* mw = getAncestorOfType<app::ModuleWidget>();
        return mw && mw->module && APP->scene ? mw : nullptr;
    }

    void onButton(const ButtonEvent& e) override {
        if (e.button == GLFW_MOUSE_BUTTON_LEFT && (right || !settings::lockModules)) {
            e.consume(this);
            return;
        }
        Widget::onButton(e);
    }

    void onDragStart(const DragStartEvent& e) override {
        app::ModuleWidget* mw = moduleWidget();
        if (e.button != GLFW_MOUSE_BUTTON_LEFT || !mw) return;
        dragStart = APP->scene->rack->getMousePos();
        startBox = mw->box;
        step.start(mw);
    }

    void onDragMove(const DragMoveEvent& e) override {
        app::ModuleWidget* mw = moduleWidget();
        if (e.button != GLFW_MOUSE_BUTTON_LEFT || !mw) return;
        const float dx = APP->scene->rack->getMousePos().x - dragStart.x;
        resizeBlank(mw, dynamic_cast<Blank*>(mw->module), resizedBox(startBox, dx, right));
    }

    void onDragEnd(const DragEndEvent& e) override {
        app::ModuleWidget* mw = moduleWidget();
        if (e.button != GLFW_MOUSE_BUTTON_LEFT || !mw) return;
        step.finish(mw);
    }
};

// The widget follows its module's width each frame, whether a drag, an undo or a load changes it: its size, its plain
// panel's, which places its screws for it, and its handles' places and widths. A width that changes in the rack by
// anything but a drag, such as a preset's load or a paste onto the module, can make it overlap
// the module beside it, so it then moves to the nearest place it fits, as Rack places a duplicated module
// (RackWidget::setModulePosNearest), rather than overlapping it as Rack's own Blank does (Blank panel in
// docs/design.md).
struct BlankWidget : hi::ui::SharedModuleWidget {
    hi::ui::layout::ThemedPanel* panel;
    BlankResizeHandle* leftHandle;
    BlankResizeHandle* rightHandle;
    int shownHp = 0;                        // the width it last took
    // The component samples (hi::ui::layout::testComponentSamples), built the first time they show, in a box
    // testComponentsHp wide, centred on the panel, under the handles, shown while its module's Test components is on
    // and it's wide enough
    widget::Widget* samples = nullptr;

    BlankWidget(Blank* module) {
        setModule(module);
        panel = new hi::ui::layout::ThemedPanel(widthHp(), module, hi::ui::PanelJoin::blank());
        setPanel(panel);
        leftHandle = new BlankResizeHandle(false);
        rightHandle = new BlankResizeHandle(true);
        addChild(leftHandle);
        addChild(rightHandle);
        followWidth();
    }

    // The module's width, or a new module's in the module browser
    int widthHp() const {
        const Blank* m = dynamic_cast<const Blank*>(module);
        return m ? m->width : Blank::kNewWidthHp;
    }

    void followWidth() {
        const int hp = widthHp();
        box.size = math::Vec((float)hp * RACK_GRID_WIDTH, RACK_GRID_HEIGHT);
        panel->box.size = box.size;
        const float handleW = handleWidthPx(hp);
        leftHandle->box = math::Rect(math::Vec(0.f, 0.f), math::Vec(handleW, box.size.y));
        rightHandle->box = math::Rect(math::Vec(box.size.x - handleW, 0.f), math::Vec(handleW, box.size.y));
        followSamples();
        if (hp == shownHp) return;
        shownHp = hp;
        // A drag's width the rack has already taken, so this moves only a widget a load or a paste widened. A new
        // widget isn't in the rack yet, which places it itself.
        if (auto* rack = getAncestorOfType<app::RackWidget>()) rack->setModulePosNearest(this, box.pos);
    }

    void followSamples() {
        const Blank* m = dynamic_cast<const Blank*>(module);
        const int needed = hi::ui::layout::testComponentsHp();
        const bool show = m && m->testComponents && m->width >= needed;
        if (show && !samples) {
            samples = new widget::Widget;
            samples->box.size = math::Vec((float)needed * RACK_GRID_WIDTH, RACK_GRID_HEIGHT);
            for (const hi::ui::layout::ComponentSample& s : hi::ui::layout::testComponentSamples())
                samples->addChild(hi::ui::layout::createSampleWidget(s, mm2px(math::Vec(s.x + (float)needed * hi::ui::layout::kHpMM * 0.5f, s.y)), m));
            addChildBelow(samples, leftHandle);
        }
        if (!samples) return;
        samples->visible = show;
        samples->box.pos = math::Vec((box.size.x - samples->box.size.x) * 0.5f, 0.f);
    }

    void step() override {
        followWidth();
        ModuleWidget::step();
    }

    void appendContextMenu(Menu* menu) override {
        if (Blank* m = dynamic_cast<Blank*>(module)) appendBlankMenu(menu, m, hi::util::isDevVersion(pluginInstance->version));
    }
};

Model* modelBlank = createModel<Blank, BlankWidget>("Blank");
