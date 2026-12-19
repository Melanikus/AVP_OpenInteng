# openinteng/modes/

The screens of the old editor (inteng), one folder for each, named as its Mode menu names them; and `shared/`, for what several screens use. Video and Sky Map are AvPx's own screens (inteng had neither).

| folder | the screen | files |
|---|---|---|
| `acoustic/` | Object Placement's Acoustic mode | 2 |
| `adjacent-modules/` | inteng's Adjacent Modules screen | 10 |
| `construction/` | inteng's Construction screen | 21 |
| `hierarchy/` | inteng's Hierarchy mode | 14 |
| `light-sourcing/` | inteng's Light Sourcing | 24 |
| `module-linking/` | inteng's Module Linking | 38 |
| `object-placement/` | inteng's Object Placement | 77 |
| `path/` | inteng's Path mode | 3 |
| `point-editing/` | inteng's Point Editing | 4 |
| `shape-chooser/` | inteng's Shape Chooser | 7 |
| `shape-mode/` | Shape Mode | 27 |
| `sky-map/` | Sky Map | 29 |
| `strategy-data/` | inteng's Strategy Data | 23 |
| `texture-map/` | inteng's Texture Map | 28 |
| `track-editing/` | inteng's Track Editing | 13 |
| `video/` | Video mode | 22 |
| `waypoint/` | inteng's Waypoint mode | 81 |
| `shared/` | what several screens use: dialogs, the object list, the gizmo; `fields/` (the field panel) and `widgets/` (the UI kit) | 62 |

inteng's screens with no folder here: Shape Morph and Flag View have no code yet; Quick-create Lists is Object Placement's (`object-placement/quick_create`). `docs/inteng/menu-status.json` says how far each screen is.

## What a mode may use

May use engine/, renderer/, platform/ and modes/shared/. Never another mode's folder: what two screens both need goes to modes/shared/.

Each mode's README counts, from the code, the other modes it includes and the ones that include it today.
