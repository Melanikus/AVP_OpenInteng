# Construction: the state it keeps

Every file-level and static variable the Construction screen (the hub) and its sub-states use, where each is set, read and let go of, and whether every way out of the screen lets it go. The hub's ways out are a Mode row, Module Overlaps off, the end of Merge Objects and of both Fix tears, Quit and a level opened again; a mode comes back by its own Exit.

Marks: **SHARED** = another screen uses it too. **NOT CLEARED** = some way out of the hub leaves it set.

## The leave and the start

The hub is left, and started again, by two functions in `engine/core/editor_main.cpp`, in the order inteng's own leave (FUN_004476d0) and start (FUN_00447550) have:

- `LeaveTheHub(atStart)`: the level file written when the hub changed it (not when the only changes are ones "Save changes?" was answered No for; a program's own start writes nothing), Find Small Modules' list forgotten, Module Overlaps off (`ModuleOverlapsOff`), the selection let go of, the camera slot 10 saved (not at a program's start). It gives back the words of the save.
- `StartTheHub()`: Module Overlaps off, the rotation centre on the objects' average, the look white lines, and the read-only box (once in a run, below).

They are called by: a Mode row (`ChangeTheScreen`: the leave; the start when a mode comes back by it), Module Overlaps off (both), the end of Merge Objects and of Fix tears Selected and All (both), a mode's own Exit (`LeaveTheMode`: the start), and Quit (the leave only). A level opened again (`LevelReopen_Open`) lets go of the found list and Module Overlaps itself.

## The hub's own

| Variable | Where | Holds | Set by | Read by | Cleared | Every way out? |
|---|---|---|---|---|---|---|
| `moduleOverlapsOn` | modes/strategy-data/strategy_data_screen.cpp | Module Overlaps is on | `ToggleModuleOverlaps` (on) | the window's L key, Esc and click, the frame's selection colour, `UpdateModuleTints` | `ModuleOverlapsOff`: by `LeaveTheHub`, `StartTheHub` and `LevelReopen_Open` | yes. It lives in Strategy Data's file though it is the hub's; the state line's `overlaps` (on / off) shows it |
| `overlapObjects`, `overlapColours` | the same | the overlapping modules and their colours | `WorkOutModuleOverlaps`, `WorkOutModuleOverlapsOfPicked` | `UpdateModuleTints` | `ModuleOverlapsOff`, with the switch | as the switch |
| `overlapsFor` | the same | the level generation the two lists were worked out for | `WorkOutModuleOverlaps` | `UpdateModuleTints` (worked out again when the level changed) | `ModuleOverlapsOff` | as the switch |
| `overlapsPicked` | the same | the module a click picked while on, or -1 | `ModuleOverlapsPicked` | `WorkOutModuleOverlaps` | the switch going on, L, `ModuleOverlapsOff` | yes |
| `smallFound`, `smallAt` | engine/core/editor_questions.cpp | Find Small Modules' found list and the place G stands on | `RunSmallLimit`, `SmallModuleGoTo` | `SmallModuleStep` (G / Shift + G), `RunSmallPick` | `SmallModulesForget`: by `LeaveTheHub`, `LevelReopen_Open` and the next search | yes |
| `smallLimit` | the same | the limit last typed, in millimetres (500 to start) | `RunSmallLimit` | the window's start value | never: it is the next search's start value | kept on purpose |
| `typeCalls`, `typeHasLinks`, `typeAsking` | the same | Change Object Type: the selected objects, which hold module data, and the one being asked about | `ChangeTheObjectType`, `RunTypeAnswer` | `AskTheNextTypeObject`, the question's words | `ApplyTheObjectType` | yes: the questions are a window, which takes every key and press until its last answer |
| `tearAll`, `tearTolerance` | engine/core/editor_main.cpp | Fix tears: all or the two selected; the tolerance last typed | `FixTearsStart`, `FixTearsDo` | `FixTearsDo`, the window's start value | never: read only between the row and its window's answer | harmless |
| `centreIds`, `centreTop`, `centreDone`, `centreUsersMoved`, `centreRefused`, `centreFirstWhy` | modes/texture-map/texture_map_screen.cpp | Move centre: the objects, top or bottom, the counts so far | `MoveTheCentre`'s Yes, `MoveTheCentreFrom` | `MoveTheCentreFrom` | set again at each Yes | harmless. They live in Texture Map's file though the hub uses them |
| `hubDistanceApplied` | engine/core/editor_main.cpp | the hub hid what is beyond the view distance last frame | `HubViewDistanceEveryFrame` | the same | the first frame off the hub | yes |
| `hubStartScreen`, `hubStartLevel` | static in `HubViewDistanceEveryFrame` | the screen and the level of the frame before: a change of either is "the hub starts" | every frame | the same | followed every frame | yes. `hubStartLevel` is a pointer kept only to be compared |
| `hubReadOnlyBoxPending` | engine/core/editor_main.cpp | the read-only box has not been shown yet in this run | starts true | `HubReadOnlyBoxOnce` (from `StartTheHub` and the frame that sees the hub start with a level) | the first start with a level open: it shows the box when the file can't be written, and no start does after | once in a run, as inteng's DAT_005cf514 |

## Shared with other screens

| Variable | Where | Holds | The hub's use | Cleared | Mark |
|---|---|---|---|---|---|
| `barScreen` | engine/core/editor_main.cpp | the screen shown | everything | set by `ChangeTheScreen` and `ShowTheScreen` (track_edit_screen.cpp): two paths, below | **SHARED**: every screen |
| the selection: `selected`, `members` (as many objects as the level holds: `bound`) | engine/core/selection.cpp | the one thing selected, and the set of selected objects | the click (a module is selected by its object ID, so it is in the set), Find Object, every Object and Shape row, R, the text lines | `LeaveTheHub`, a mode's Exit (`LeaveTheMode`), Module Overlaps on, L and Esc, a level opened again | **SHARED**: one selection for the whole editor |
| `viewDistance` | engine/core/editor_main.cpp | the view distance | H / N | never: one number for the hub, Module Linking, Object Placement, Strategy Data, Light Sourcing and Texture Map | **SHARED** on purpose (one number in the old editor too) |
| `rotationCentre` | engine/core/editor_main.cpp | the point the camera swings round | set at every start of the hub (`StartTheHub`) | by Scroll Lock's pick | **SHARED**: read on every screen |
| `rotationPickWaiting`, `rotationPickButtonHeld` | engine/core/editor_main.cpp | Scroll Lock's pick is waiting | Scroll Lock | its answer, the right button | **SHARED**. Takes every key and press while set, so no row can be picked under it; Esc leaves the selection alone |
| `zoomStage` | engine/core/editor_main.cpp | Insert's zoom wait | Insert (`ZoomStart`) | its presses, Esc, Home | **SHARED**. Takes every key and press while set |
| `textPanelText`, `textPanelNext` | engine/core/editor_main.cpp | a help text over the level, and the page after it | Keys - Movement, Keys - Mode | any press (Esc does not close it) | **SHARED**: every screen's help. Takes every key and press while set |
| `promptFor` and the windows | engine/core/editor_main.cpp | the question or window that is open | every row that asks | its answer | **SHARED**. Takes every key and press while set |
| `listOpenedAt`, `fieldsOpenedAt` | engine/core/editor_main.cpp | when the object list and the field panel were opened (0 closed) | the View menu's Object list; the field panel on the screens that show it (the hub shows none) | Esc closes the one opened last, before it lets go of the selection | **SHARED** |
| `editorOptions` | engine/core/editor_main.cpp | the three Options switches | the Options rows | never: kept in the settings file | **SHARED** on purpose (Adjacent Modules shows Select by polygons too) |
| `screenWire`, `screenWireFor` | engine/core/editor_main.cpp | the white-line look, and the screen it was set for | `ScreenLookPass` | at a change of screen, and `StartTheHub` | **SHARED** by the five screens that start as lines |
| `cameraSlots`, `cameraSlotSet` | engine/core/editor_main.cpp | the twelve camera places | slot 10 saved by `LeaveTheHub` | kept: they are the camera file | **SHARED** on purpose |
| `copySavedChanges`, `declinedChanges` | engine/core/editor_main.cpp | the level's change count at the last save, and at the last "No" to Save changes? | Quit and `LeaveTheHub` read them | by a save | **SHARED** on purpose |

## The two paths of a change of screen

A row of a bar that names another screen goes through `ChangeTheScreen`. A mode's own Exit goes through `ExitTheMode`, `LeaveTheMode` and `ShowTheScreen` (track_edit_screen.cpp). They do not do the same things:

| Step | ChangeTheScreen | LeaveTheMode |
|---|---|---|
| Texture Map, Light Sourcing, Hierarchy left | yes | yes, inside `ExitCleanup` (path_screen.cpp) |
| Strategy Data's and Path's own state let go | **no** | yes (`ExitCleanup`) |
| The hub's leave (`LeaveTheHub`) | yes, when the hub is the screen left | not applicable: the hub is the screen entered |
| The hub's start (`StartTheHub`) | yes, when the hub is the screen entered | yes |
| The selection cleared | by `LeaveTheHub` | yes |
| The view loads the working bytes | yes | yes |
| Camera slot 10 saved | yes, but for Shape Morph | yes, but for Video, Shape Mode and Shape Morph |
| `OnScreenChanged` (click waits given up; Sky Map, Shape Mode, Video, Object Placement's family) | yes | yes (in `ShowTheScreen`) |
| The bar's page back to its first | yes | **no** |
| Waypoint mode started again | yes | **no** |
| Track Editing left, Acoustic Mode left | yes | **no** |

Which path a way out takes is decided by its row's kind in the menus' table (`IntengWork`): ExitMode is the second path; ToScreen, ToHub, the Module Linking and Adjacent Modules exits and the Shape Chooser are the first.

Object Placement's Tab does not use either: it shows the hub (`ShowTheScreen`) and then does the hub's Strategy Data row, so it runs the hub's leave (`LeaveTheHub`) on its way. That is the Tab's own business, not the hub's.
