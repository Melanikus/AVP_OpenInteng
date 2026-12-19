# openinteng/

The level editor's own code (AVP_OpenInteng): everything the editor compiles that is not the game's (`avpx/`) or a library's.

| folder | what it holds |
|---|---|
| `engine/` | the editor without its screens: the shell that starts it and runs its frame, the open level, files in and out, the models of what a level holds, the scenario harness, and the edge (what it gives the game in place of the parts it leaves out) |
| `renderer/` | drawing: Direct3D 9 (`d3d9/`), and what any renderer uses (`shared/`) |
| `platform/` | the operating system: Windows (`windows/`) |
| `modes/` | the screens of the old editor (inteng), one folder each, and what several screens use (`shared/`) |

## Who may use whom

- `platform/`: Uses nothing of the editor's but engine/common/: everything else may use it.
- `engine/`: May use engine/ and platform/. Never renderer/ or modes/: those use it. Two folders are the exception: `engine/core/` (the shell) and `engine/harness/` (the proof runs) start and drive every screen, so they may use every folder.
- `renderer/`: May use engine/, platform/ and renderer/shared/. Never modes/: the screens use the renderer, not the other way round.
- `modes/shared/`: May use engine/, renderer/, platform/ and the other folders of modes/shared/. Never a mode's own folder: every mode may use this one.
- a mode: May use engine/, renderer/, platform/ and modes/shared/. Never another mode's folder: what two screens both need goes to modes/shared/.

Today, counted from the code (a file that includes a header of another folder, once for each pair of files):

| from | to | includes | within the rule |
|---|---|---|---|
| a mode | another mode | 983 | no |
| a mode | the rest of engine/ | 512 | yes |
| a mode | engine/core, engine/harness | 488 | yes |
| engine/core, engine/harness | a mode | 444 | yes |
| a mode | modes/shared/ | 197 | yes |
| engine/core, engine/harness | the rest of engine/ | 123 | yes |
| a mode | renderer/ | 86 | yes |
| engine/core, engine/harness | modes/shared/ | 69 | yes |
| a mode | platform/ | 43 | yes |
| engine/core, engine/harness | renderer/ | 27 | yes |
| modes/shared/ | the rest of engine/ | 23 | yes |
| the rest of engine/ | engine/core, engine/harness | 22 | yes |
| the rest of engine/ | a mode | 20 | no |
| modes/shared/ | engine/core, engine/harness | 17 | yes |
| engine/core, engine/harness | platform/ | 16 | yes |
| the rest of engine/ | modes/shared/ | 10 | no |
| modes/shared/ | a mode | 8 | no |
| renderer/ | a mode | 7 | no |
| renderer/ | engine/core, engine/harness | 6 | yes |
| the rest of engine/ | renderer/ | 4 | no |
| renderer/ | the rest of engine/ | 4 | yes |
| renderer/ | modes/shared/ | 3 | no |
| modes/shared/ | renderer/ | 2 | yes |
| platform/ | the rest of engine/ | 2 | no |
| platform/ | modes/shared/ | 1 | no |

Of the 983 includes from one mode into another, 917 come from 13 files that each include about 70 headers of every screen, as the shell's own files do: the screens of Track Editing, Hierarchy (and placed hierarchies), Construction's modes, Path, Strategy Data (two), Texture Map (and its submodes) and Light Sourcing, Object Placement's special windows, and Waypoint's mouse and auto-plot command. Each folder's README counts its own.
