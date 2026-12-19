# openinteng/engine/core/

The editor's shell. `editor_main.cpp` starts the editor and runs its frame; around it: the window's places (`host_frame`), the menus and the bar (`inteng_menus`, `editor_bar`, `menu_paint`), the actions and their keys (`editor_actions`, `screen_keys`), the camera, picking and the one selection (`pick_ray`, `pick_game`, `selection`), "command, then click" (`click_mode`), the status line, the prompts and the help text. `editor_main.cpp`, `editor_panels.cpp`, `editor_prompts.cpp` and `editor_screen_keys.cpp` start and serve every screen: they hold 355 of this folder's 370 includes of a mode's header.

## What it may use, and what uses it

May use every folder: it starts and serves every screen, so it is where the editor names the modes. The other folders of engine/ never name renderer/ or modes/.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `modes/object-placement` 81, `engine/level` 52, `modes/module-linking` 51, `engine/files` 37, `modes/light-sourcing` 30, `modes/waypoint` 30, `modes/construction` 27, `modes/shared` 26, `modes/strategy-data` 24, `modes/hierarchy` 21, and 17 more folders (585 in all)
- included by: `modes/waypoint` 67, `modes/object-placement` 59, `modes/texture-map` 59, `modes/hierarchy` 52, `modes/strategy-data` 52, `modes/construction` 29, `modes/track-editing` 27, `engine/harness` 26, `modes/light-sourcing` 26, `modes/path` 24, and 11 more folders (504 in all)
- against the rule above: nothing

## Main files

The ones other folders include most, each in its own words (the first sentence of its header); then the rest, by name.

- `editor_shared` (.h): what the editor's own files share, the names one of them makes and another uses
- `state_line` (.cpp, .h): the scenario harness's state line, its fields added by the code that owns them
- `selection` (.cpp, .h): what's selected in the editor, one thing for the whole editor, and the words the status line shows for a pick
- `inteng_menus` (.cpp, .h): every menu of the old editor, screen by screen, as the editor shows them: inteng's own words, order and commands
- `pick_game` (.cpp, .h): what a click on the level's view hits, found by the game's own line of sight
- `click_mode` (.cpp, .h): "command, then click": an item that says what the next click in the view means, remembered until the click answers it (Esc gives it up)
- `file_pick` (.cpp, .h): a click's ray against the polygons of an object's shape as the level FILE holds them
- `editor_actions` (.cpp, .h): the editor's one table of actions: every command the menu bar offers, its words, its key, and what it does; and the camera's keys
- `inteng_options` (.cpp, .h): the screen size inteng starts at, from its command line's -r and its IntengOptions.ini
- `menu_font` (.cpp, .h): inteng's own menu font, read through these checks and drawn by the editor's menus
- `three_view` (.cpp, .h): the click and crosshair sums of inteng's THREE-VIEW layout for track and point editing
- `view_toggles` (.cpp, .h): The level view's draw mode and switches, as plain data a test can drive: the draw mode, the Gouraud switch, back faces, the headlight and brightness

Also here: `camera_file`, `editor_bar`, `editor_icons`, `editor_options`, `hidden_objects`, `host_frame`, `inteng_help`, `inteng_text`, `menu_paint`, `panel_paint`, `pick_ray`, `place_at_view`, `screen_keys`, `tool_buttons`, `view_toggles_game`, `text_scale`, `world_overlay`, `first_launch_ui`, `orbit_command`, `all_stock_maps_screen`, `all_stock_maps_ui`, `orbit_camera`, `camera_orbit`, `camera_start`, `can_crawl_offer`, `first_launch_screen`, `screen_names`, `all_stock_maps`, `all_stock_maps_host`, `bar_letter`, `editor_icon_shapes`, `editor_main`, `editor_panels`, `editor_prompts`, `editor_screen_keys`, `inteng_menus_lookup`, `menu_font_data`, `panel_rows`, `save_changes_form`, `status_words`.
