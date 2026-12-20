# openinteng/modes/waypoint/

inteng's Waypoint mode (waypoints, their boxes and links, the entry point markers, picking and deleting), and the Alien auto waypoint plot (`autoplot_*`): the editor's own alien pathfinder of the open level, the volume planner and its repairs, and the preview while it plots. The plot's items are hidden unless `AVP_OpenInteng.ini` says `AutoPlot=1` (`autoplot_switch`).

## What it may use, and what uses it

May use engine/, renderer/, platform/ and modes/shared/. Never another mode's folder: what two screens both need goes to modes/shared/.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `engine/core` 67, `engine/level` 24, `modes/shared` 22, `engine/files` 17, `engine/harness` 8, `modes/shared/fields` 8, `engine/model` 6, `platform/windows` 6, `modes/shared/widgets` 5, `renderer/shared` 4, and 3 more folders (174 in all)
- other modes it includes: `modes/object-placement` 40, `modes/module-linking` 24, `modes/light-sourcing` 14, `modes/construction` 12, `modes/strategy-data` 12, `modes/hierarchy` 10, `modes/adjacent-modules` 9, `modes/track-editing` 8, `modes/texture-map` 6, `modes/point-editing` 4, and 4 more folders (149 in all)
- included by: `engine/core` 31, `engine/harness` 3 (34 in all)
- other modes that include it: `modes/strategy-data` 7, `modes/construction` 6, `modes/hierarchy` 6, `modes/texture-map` 6, `modes/light-sourcing` 3, `modes/object-placement` 3, `modes/path` 3, `modes/track-editing` 3 (37 in all)
- against the rule above: the other modes it includes, above. A later move settles these.

## Main files

The ones other folders include most, each in its own words (the first sentence of its header); then the rest, by name.

- `waypoint_mode` (.cpp, .h): inteng's WAYPOINT MODE as a state machine on the open level, with no window
- `entry_markers` (.cpp, .h): Waypoint mode's ENTRY POINT MARKERS and Entry points > Fly: the markers, and the write-back of a marker that was moved
- `waypoint_view` (.cpp, .h): the lines Waypoint mode's three views draw: each waypoint's box, the links between waypoints, the current and the base waypoint in their own colours
- `autoplot_command` (.cpp, .h): WAYPOINT MODE'S AUTO-PLOT ALIEN WAYS: mode 0's "Auto-plot AI module" and "Auto-plot all AI modules", our menu items
- `autoplot_switch` (.h): Waypoint mode's two Auto-plot items, hidden (and their command doing nothing) unless AVP_OpenInteng.ini says AutoPlot=1 under [Editor]
- `alien_auto_waypoint` (.cpp, .h): the "Alien auto waypoint" menu of Waypoint mode's first bar: Environment (every AI module) or Modules (several, by name)
- `autoplot_budget` (.cpp, .h): THE PLOT BUDGET'S SETTING, READ AS TEXT
- `autoplot_closers` (.cpp, .h): THE GAP CLOSERS, boxes that close the wall band the volume planner leaves open
- `autoplot_grid` (.cpp, .h): the editor's OWN alien pathfinder of the open level, for Waypoint mode's Auto-plot alien ways
- `autoplot_preview` (.cpp, .h): the plot's preview: the newest planned module, with its boxes, in an inset at the view's bottom right while the plot runs
- `autoplot_volumes` (.cpp, .h): THE VOLUME SHAPE
- `autoplot_waits` (.cpp, .h): AN EDIT WAITS FOR THE PLOT

Also here: `plot_preview_state`, `plot_preview_view`, `waypoint_all`, `waypoint_delete`, `waypoint_gizmo`, `waypoint_mouse`, `ai_modules_edit`, `alien_auto_waypoint_editor`, `autoplot_arrival`, `autoplot_entry_reach`, `autoplot_grid_feed`, `autoplot_grid_game`, `autoplot_handoff`, `autoplot_lane`, `autoplot_levels`, `autoplot_merge`, `autoplot_nest`, `autoplot_plan`, `autoplot_progress`, `autoplot_repair`, `autoplot_rooms`, `autoplot_shortcut`, `autoplot_stairs`, `autoplot_volume_repair`, `movable_entry_point`, `movable_waypoint`, `waypoint_box_gizmo`, `waypoint_box_mode`, `waypoint_delete_editor`, `waypoint_model`, `waypoint_net_check`, `waypoint_net_level`, `waypoint_pick`.
