# openinteng/engine/

The editor without its screens.

| folder | what it holds |
|---|---|
| `core/` | the shell: the start, the frame, the menus and keys, the camera, picking and the selection |
| `level/` | the open level, its objects, the edit store and the save |
| `files/` | opening, saving, importing and exporting files |
| `model/` | plain models of what a level file holds, from bytes and back, each tested alone |
| `harness/` | the scenario harness, screenshots and the proof runs |
| `edge/` | what the editor gives the game in place of the parts it leaves out (and `edge/generated/`, written by a tool) |
| `common/` | one header every part may use |
