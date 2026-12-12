# Menu helpers

How the shared menu items in `MenuHelpers.*` work, which every module's menus are built from. `docs/architecture.md` maps the rest of `src/core/ui/`.

## Items that keep the menu open

- `StayOpenItem` is the menu item for every setting and submenu in every module's menus, which implements **Menus stay open** in `docs/design.md`.
  - Rack closes a menu when an item's action event is still consumed after `onAction`. `StayOpenItem::onAction` runs the action, as an undo step, and unconsumes it; a Ctrl-click, which Rack doesn't consume, stays open too.
  - Its `step()` reads its text, right-hand text, tick and enabled state from functions every frame, through `refresh`. A disabled item shows its reason, if any, as its right-hand text, and Rack ignores clicks on it.
  - `createItem`, `createCheckItem`, `createBoolPtrItem` and `createSubmenuItem` mirror Rack's helpers. `enabledWhen` adds the enabled state and its reason, and `withValue` gives a submenu's parent the value its submenu picks, in the short form its ticked row shows, or a short summary of the settings it holds, such as Strum's `strumValueText`.
- Rack builds a submenu again each time its parent item is hovered, so a submenu that lists something set elsewhere in the menu, such as the Degrees rows after an EDO change, is current when it opens.
  - Ctrl+Z works while a menu is open, as Rack 2.6.6's https://github.com/VCVRack/Rack/blob/v2.6.6/src/app/Scene.cpp handles it before the scene's children, so `rebuildsWhen` builds an open submenu again once its key changes.
  - The Root and Scale items key on the tuning's kind, step count, period and an unequal tuning's notes, and Scale also on the root, which its Degrees rows name notes from. None is something their own rows change, so a row's click leaves them open.
  - Rack places a submenu beside its parent item once, as it opens, so the parent item keeps it there every frame when a change resizes the open menu.
- A panel box that opens an item's submenu on a click, such as PolyQuanta's TUNING, ROOT and SCALE boxes, opens it through `openSourcedMenu` as a `SourcedMenu`, a menu of its own at the mouse, as Rack's `createMenu` opens one.
  - The `SourcedMenu` owns the item, which no menu holds, and builds its rows through the item's `buildRows`, the same function that builds the item's submenu, so they read and act as the item's do.
  - It builds them again in its `step()` once the item's rows key changes, as an open submenu does, so an undo that changes the tuning while the Scale box's menu is open rebuilds its rows.
- `addRowsInSubmenus` splits a long list, such as the Root and Degrees rows, into submenus titled with their rows' numbers, counted from 0.
- A one-off action, such as the Scala import, the Preset item's Save and "Save as…", or the panel export, closes the menu.
  - `createClosingItem` makes a `ClosingItem`, a `StayOpenItem` in all but its click, which leaves the action event consumed, so Rack closes the menu. It reads its text and enabled state every frame, as a stay-open item does, so it can be greyed with its reason, as Save is while no user preset is picked. Its action is handed a `RecordStep`.
  - An action that changes nothing in the module, such as the panel export or "Open presets folder", is Rack's own plain item.
- A setting kept outside the module, such as the plugin's default theme, which "Theme ▸"'s "Default to Orange", "Default to Dark" and "Default to Auto" set and Rack's settings keep, is a stay-open item like any other: its click leaves the module's JSON as it was, so `recordChange` records no step, while the same menu's pick of the module's own theme, which its patch saves, is one step.
- `channelSets` gives All, Odd and Even, named `ChannelSet`s in the order **Batch menus** in `docs/design.md` sets, and `addChannelSetRows` adds a row for each set that applies a function to its channels through `forEachChannel`. Each channel's "Apply to ▸" in `ChannelMenus` builds `channelSets` itself.
- `createApplyToItem` builds "Apply to ▸" under the text it's given, whose rows give a channel's value to each channel of their set through the function its menu passes. It takes the list of sets, so a module with more sets passes a longer list.
  - After the sets' rows and a separator, "Apply to ▸" adds `otherChannels`, a one-channel set for each channel but the menu's own, named "Ch. 1" on, up to the module's count, so a channel row goes through the same `addChannelSetRows` and changes exactly its channel. Every channel knob offers "Apply to ▸" for its value alone, through `createKnobApplyToItem`, but DEPTH, whose `createDepthApplyToItem` gives its Depth in steps and Steps stay in scale with the value, each TIME knob's Slew options for that direction's options, and a channel's name box's Change gate section for its gate length, and so does the name box's copy, as "Copy settings to ▸".
- `addSlider` adds a `MenuSlider`, which deletes its quantity with itself, since Rack's `Slider` doesn't own one.
  - `FloatMenuQuantity` binds a slider to a float, `PercentMenuQuantity` shows a float from 0 to 1 as 0–100%, and `CentsMenuQuantity` shows its value with two decimals, such as "25.00¢", where Rack would show significant digits, which implements **Cents to two decimals** in `docs/design.md`.
  - `LogTimeMenuQuantity`, in `Quantities.hpp`, binds a slider to a time in seconds on a log taper, so each tenfold of time gets the same share of the slider, as a channel's Change gate Length does from 1 ms to 2 s. Rack's `Quantity::getScaledValue`, which the slider draws and drags, isn't virtual, so its value is the slider's position, and it reads and writes the seconds itself.

## Undo

- Each change from the menus is one step in Rack's undo history, which implements **Menu changes undo** in `docs/design.md`.
  - `recordChange`, and `ChangeRecord` for a slider's drag and a name box's rename, take the module's JSON through `Engine::moduleToJson` before and after the change and push a Rack `history::ModuleChange` holding both, named the item's step name, unless the JSON didn't change. Rack's Initialize records itself the same way.
  - Undo and Redo load the JSON through `Engine::moduleFromJson`, which holds the engine's lock alone, so `process()` never runs during the load, while the snapshots share it with the audio thread, as Rack 2.6.6's https://github.com/VCVRack/Rack/blob/v2.6.6/src/history.cpp and https://github.com/VCVRack/Rack/blob/v2.6.6/src/engine/Engine.cpp show.
  - So a menu setting undoes only if `dataToJson` saves it.
  - A load runs `dataFromJson`, which loads the tuning, and publishes its table only when the undo or redo changes the tuning, root or scale. Only then does every latch reset, as when a patch loads, so an undo of any other change leaves the notes playing and fires no CHANGE gate.
- A `ModuleScope` names the module whose menu is being built: PolyQuanta's module menu, `appendKnobMenu`, `appendNameBoxMenu` and Blank's `appendBlankMenu` each open one, and each stay-open item and `MenuSlider` keeps its module, as a `MenuModule`, and its `StepPath` as it's built. An item built with no scope records nothing.
- A step's name is its item's text after its `StepPath`, without a closing "…", which says only that a dialog comes.
  - A stay-open item opens a scope around building its submenu, whose path reads the item's step name and a space, so a row's step reads like the menus the user went through, such as "Strum Direction Up".
  - A `SourcedMenu`'s rows are built in the same scope, of the module the box belongs to, so a pick from the TUNING box is one step named as from the module menu, such as "Tuning EDO 19 (63.16¢)".
  - The path reads copies of the item's own text functions as the step is recorded, so it follows any change to the item's text while its menu is open, and needs no pointer to the item.
  - `createListPartItem`'s parts of a long list, such as "31-60" or `addRowsInSubmenus`' "0..35", add nothing, and `withStepName` gives an item whose text says nothing without its section its own, such as "Rise Constant time" or "Apply quantize strength to".
- A `MenuSlider` records from each drag's start to its end, with any mouse button, since Rack's `Slider` moves its value with any button though it locks the cursor only for the left one, so a drag is one step, and a double-click's reset, which Rack sends within the second click's drag, is one too (Rack 2.6.6's https://github.com/VCVRack/Rack/blob/v2.6.6/src/ui/Slider.cpp and https://github.com/VCVRack/Rack/blob/v2.6.6/src/widget/event.cpp).
  - The JSON is taken at the drag's start and end, so anything else that changes the module during a drag is part of its step, and Undo takes it back with it.
- The Scala import's step is only the import of the file picked: `createClosingItem` hands its action a `RecordStep`, and the module's file dialog runs the import through it once the dialog returns a file, so a change to the module during the dialog's wait is no part of the step, and a cancelled dialog records none. "Save as…" records only the save once its dialog returns a file, the same way.
- A control outside the menus that picks a menu's row, such as a global strip arrow (`ArrowButton` in `PanelLayout`), calls `recordChange` with that row's step name, from the same title constants as the rows', such as `kTuningTitle`, through its box's filler, such as `fillTuningArrow`, so its step reads as the row's click would, such as "Tuning EDO 31 (38.71¢)" or "Preset Chords Major triad".

## A module gone

- Rack removes a module when Undo takes back its add, which Ctrl+Z can do while the module's menu is open, and every item reads its module each frame.
  - So `MenuModule::gone` asks the engine for the module by its id, and once the engine no longer has it, an item reads nothing and is disabled with what it last showed, opens no submenu and runs no action; a slider deletes its quantity, so Rack's `Slider` draws an empty bar and a drag changes nothing; and the closing item's action doesn't run.
