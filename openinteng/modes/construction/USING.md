# Using Construction

Construction is the screen the editor starts on, and the one every other mode comes back to. From it you choose a mode, select objects, and do the few jobs that work on whole objects and modules. The level is drawn as white lines; what is selected is orange.

## Looking around

The camera keys work as on every screen (Miscellaneous > Keys - Movement lists them; any mouse press puts the list away).

- **H** held: the view distance grows. **N** held: it shrinks, down to 0. Whatever is farther than the view distance is hidden. The text at the top left says `View Distance :<n>`.
- **Insert**, then a press: zoom in on the place pressed (the right button zooms out). **Esc** gives it up. **Home**: the zoom is back to the default level.
- **Scroll Lock**, then a press on a module or an object: the camera's swing (the `/` key) is centred there. The right button gives it up. Coming back to Construction puts the centre on the middle of the level's objects again.
- **7**, **8**, **9**: filled polygons, lines, filled polygons with lines. **B**: Gouraud on and off.

## Selecting

- **A click** selects what is under the pointer, alone, a module or a placed object. The status line says `Picked: module <n> (<name>), <metres> away` or `Picked: object <id>, <metres> away`, or `Nothing there to pick`. A module that is picked is in the selection like any other object, so every row below that works on the selection takes it.
- With **Options > Select by polygons** switched off, a click selects the object whose centre is nearest the pointer instead.
- **Shift + click** adds one more to the selection, a module or a placed object. One that is already selected stays selected: Shift + click never takes one out. The status line says how many are selected (for a module it says what the click found).
- **L** lets go of everything: `Deselected all objects`.
- **Esc** does the same, when nothing else needs it: an open window or question, the zoom wait, Scroll Lock's wait, a help text, the field panel's typing and a panel to close each take the key first. An open object list is closed first.
- **Object > Find Object** lists every object of the level by name. **Enter** or a press on a name selects that one alone and puts the camera at its place: `Found <name>`.
- The right button on the view does nothing on this screen: there is no pop-up menu.

The text at the top left shows, for each selected object, its name, its radius, `(placed)` or `(base)` where it applies, and its location.

## The rows that work on the selection

| Row | What it does | What it says when it cannot |
|---|---|---|
| File > Write C File | With one object selected, asks for a file name and writes its shape as C: `Written <name>.c (the shape of one object: <n> points, <n> polygons)` | With none selected: a message window, `Write C File: select an object first`; with several: `Write C File: select just one object` (inteng itself does nothing there) |
| Object > Set Base Module | The selected module becomes the level's base module | `Set Base Module: select one object first`; a placed object: `a placed object can't be the base module` |
| Object > Change Object Type > Module / Placed | Every selected object becomes a module, or a placed object. Placed asks, for each one that has module linking data, whether to delete it; No leaves that object as it was | `Change Object Type: select an object first` |
| Object > Delete Module's Data | The selected module's adjacency data is destroyed: `Module's data deleted from <name>: <n> adjacency array(s)` | `select an object first`; `select just one object`; `the object has no module data to delete` |
| Object > Merge Objects | With two or more selected, asks `Do you want to merge the selected objects?`; Yes merges the others into the first one selected and writes the level | `Merge Objects: select the objects to merge`; `Cannot merge objects with morphing data` |
| Object > Fix tears between Objects (Selected) | With exactly two modules selected (click one, Shift + click the other), asks for a tolerance in millimetres (5 to start) and welds the first one's points onto the second's | `You need to select two objects for tear fixing`; `Tear fixing doesn't work on placed objects` |
| Shape > Recentre Shape > Move centre to top / bottom | Asks `Recentre selected shapes?`; Yes moves each selected shape's centre to its top or bottom, and keeps every object that uses the shape where it was in the world | `Please select an object first`; `Recentreing not supported on morphing objects` |
| **R** | The first selected object's shape is turned a quarter turn about the vertical axis: `Rotate object 90 degrees: the selected object's shape is turned` | Nothing selected, or no shape: nothing happens |

Nothing on this screen is dragged with the mouse. **R** is its only turn.

## The rows that work on the whole level

- **File > Save** writes the level as a copy, `<level>-edited.rif`, in the editor's own folder. The file that was opened is never written over.
- **File > Export map...** writes the open level's whole tree into the editor's folder for exports, ready to paste at the game's root.
- **File > Write Asc File** and **Write Asc File (Doors closed)** ask for a name (the level's own to start with) and write every shape as an `.asc` text file: `Written <name>.asc (<n> objects)`.
- **Object > Find Small Modules** asks for a size in metres, lists the modules smaller than that in x or z, and goes to the one chosen. After it, **G** goes to the next one found and **Shift + G** to the one before. `No small module found.` when there is none. The list is forgotten when the level is left by a mode, when Module Overlaps goes off, after Merge Objects and Fix tears, and when the level is opened again.
- **Object > Fix tears between Objects (All)** asks for the tolerance and welds every pair of modules: `Fixing tears for all objects: <n> pairs of <n> objects welded`. The level is then written, as after Merge Objects, and nothing stays selected.
- **Miscellaneous > Module Overlaps** colours the modules whose boxes overlap another's: red (over 1000), purple (101 to 1000), orange (3 to 100), yellow (touching). A click then shows only the modules that overlap the one clicked, and **L** shows all of them again. The row again turns it off: `Module Overlaps off`, and a changed level is written. It is off whenever the screen starts again, however you left it.
- **Miscellaneous > Recalculate Normals and Extents** works every shape's normals and extents out again.
- **Options**: Select by polygons (how a click selects), Prefer .BMP over .RIM (for the next level opened), Use Polygon View Distance (the view distance cuts polygon by polygon). Each is ticked while on and kept between runs. Text size 1, 1.25, 1.5 and 2 change the size of every letter, bar and window at once.
- **Fast Files > Unpack Textures (this level)** and **(All maps)** say first what will be written, then take the game's textures out of its packs into its graphics folder.

## Going to a mode, and leaving

Each row of **Mode** opens that mode. Before it does, a changed level is written, the camera's place is saved, and the selection, the list of small modules and Module Overlaps are let go of. Merge Objects, both Fix tears and Module Overlaps off end the same way and start the screen again: nothing is selected afterwards. Each mode's own **Mode > Exit** comes back here and starts the screen again.

**File > Quit** closes the editor. A changed level is written first; if it cannot be written the editor stays open and says why. Closing the window asks `Save changes?` when the level has changes that were not saved.

When the opened level's file cannot be written, the editor says so once in a run, the first time the screen starts: `This file is read only`. Going to a mode and back, or turning Module Overlaps off, does not say it again.
