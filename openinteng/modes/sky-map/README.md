# openinteng/modes/sky-map/

Sky Map (AvPx's, not inteng's): the level's star system drawn as the main view and edited there (its bodies, their air, the home the map stands on, the orbits, the clock's start), the view from the ground as a mini screen inside the mode, the ships in the sky, and the level's own sun.

## What it may use, and what uses it

May use engine/, renderer/, platform/ and modes/shared/. Never another mode's folder: what two screens both need goes to modes/shared/.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `engine/core` 20, `modes/shared` 18, `engine/level` 13, `engine/files` 5, `platform/shared` 2, `renderer/shared` 2, `renderer/d3d9` 1 (61 in all)
- other modes it includes: `modes/shape-chooser` 1, `modes/shape-mode` 1 (2 in all)
- included by: `engine/core` 15, `engine/level` 1 (16 in all)
- other modes that include it: `modes/strategy-data` 1 (1 in all)
- against the rule above: the other modes it includes, above. A later move settles these.

## Main files

The ones other folders include most, each in its own words (the first sentence of its header); then the rest, by name.

- `sky_map_screen` (.cpp, .h): THE SKY MAP MODE, ITS SCREEN AND ITS SKY WINDOW
- `ground_proof_view` (.cpp, .h): Sky Map's view from the ground, a mini screen in the mode
- `star_proof_view` (.cpp, .h): the open level's star system drawn as Sky Map's main view, so it can be looked at before the Star System editing is built
- `sky_clock_window` (.cpp, .h): "AvPx Sky Map", the sky's clock in the editing modes
- `sky_ships` (.cpp, .h): the ships in a level's sky, as the editor shows them
- `sky_ships_view` (.cpp, .h): ships on Sky Map: "Add a shape..." on the right-click menu, and each ship drawn on its orbit
- `star_air` (.cpp, .h): A PLANET'S OR A MOON'S AIR, set in Sky Map's settings form for a body
- `star_ring` (.cpp, .h): A PLANET'S RING, set in Sky Map's settings form for a planet and tuned in a form of its own
- `star_edit` (.cpp, .h): EDITING THE LEVEL'S STAR SYSTEM ON SKY MAP
- `star_home` (.cpp, .h): Sky Map's HOME, the body of the level's star system the map stands on and where on it
- `star_start` (.cpp, .h): THE LEVEL'S CLOCK START put in a star system record, alone, so a test can check it
- `avpx_sun` (.cpp, .h): THE LEVEL'S OWN SUN, chosen in the editor
- `sky_map_balls` (.cpp, .h): SKY MAP'S ORBITS AS A LITTLE MODEL OF THE STAR SYSTEM: each body drawn as a small ball with its own look, as the game's sky draws it

Also here: `avpx_sun_level`, `sky_map_handles`, `star_orbit_sums`.
