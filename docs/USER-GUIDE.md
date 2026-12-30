# Open Inteng: the user guide

How to use the editor once it is set up (see the README for setting it up). Moved here word for word from the README on 2026-12-02,
so the README stays short.

## Its settings (AVP_OpenInteng.ini)

The zip has an `AVP_OpenInteng.ini` beside the editor. Put the editor in your game's own `Tools` folder (`<the game>\Tools`, as inteng
was) and there is nothing to set: it reads the game's files from the folder above it, the one that holds `avp_rifs`. A plain Steam
install works as it is.

- `DataFolder=` under `[Editor]` names that folder yourself: your game's folder or a copy of it, the one that holds `avp_rifs`. Add it
  when the editor is anywhere else. A `DataFolder=` line always wins: one that can't be used stops the editor, saying why.
- `Level=` is read only by hidden test runs (`-picture`), as the level they open. With you at the screen it is never read: see
  "Opening a level file" below.

- `StartWidth=` and `StartHeight=` are the size the window starts at, inside its frame: 1280 x 720 in the zip. They're kept to at least
  640 x 480 and at most your monitor.
- `Windowed=true` keeps the window framed, as the command line's `-w` does. With `false`, a size as big as the monitor covers it whole,
  as classic inteng's full screen does.
- `AutoPlot=1` shows the Waypoint screen's Alien auto waypoint menu, which plots the alien waypoints for you: on in the zip. `0` hides it.
- What wins: inteng's own 640 x 480, then `StartWidth` and `StartHeight`, then the command line's `-r<width>x<height>`, then a classic
  `IntengOptions.ini` (beside the editor, or in the Tools folder `IntengTools=` names), whose `Screen Width` and `Screen Height` win, as in
  inteng. The editor never writes to `IntengOptions.ini`.

## Opening a level file with the editor ("Open with")

The editor opens a level named on its command line: `AVP_OpenInteng.exe <file.rif>`. Started with none, it does what inteng does: it
says "Please load a rif file by double clicking on it", and Ok ends it. To open `.rif` files from Windows' own menus, set it up once by
hand. **The editor never writes to the registry**: Windows keeps the choice itself.

1. Right-click a `.rif` file and choose **Open with**, then **Choose another app**.
2. Choose **More apps**, then **Look for another app on this PC**, and pick `AVP_OpenInteng.exe`.
3. To have Windows open every `.rif` file this way, tick **Always use this app to open .rif files** before you choose it.

What happens to the file:

- It's copied into the editor's data folder (the game's folder above `Tools`, or `DataFolder=`), into its `avp_rifs\OpenedByEditor`, under its
  own name, and opened from there. Only the editor puts files in that folder. The file you picked is only read.
- Only a regular `.rif` file of at most 16 MB is taken: not a folder, a link or a device.
- Its name, without `.rif`, has to be one a game file could have: plain letters and digits, and `_ - . + & @` and spaces. Otherwise
  the editor asks you to rename it.
- A file opened before under the same name is replaced by the new copy, since that folder is the editor's own. Opening that copy
  itself simply opens it.

## Runs with nobody at the screen (switches for tests and measuring)

A run started with `-picture <frames>` opens a level, takes a picture and ends, with nobody at the screen: it takes no keyboard, writes its copies in a folder of its own, and **plays no sound** (every sound is silent). Beside it:

- `-shown`: the window is shown on the screen (a hidden run's window is made and never shown).
- `-keys <script>`: keys, clicks and pictures played a frame at a time (only with `-picture`; the steps are listed in `openinteng/engine/harness/key_script.h`).
- `-sound`: a `-picture` run keeps its **sound on**: the sounds the run makes (a film's preview, a track's sounds, a sound placed in a level) are played aloud, as in a run with someone at the screen, and the log says `sound: ON in this picture run (-sound)`. It is for one job, showing that the sound leaves the program (a recording of the sound card made by a script); without `-picture` it is refused (a run with someone at the screen has its sound on already). Nothing else of the hidden run changes.

## A picture numbered 0 (the repair)

A textured polygon names its picture by a number, looked up in a picture list: the level's own, or the list a shape brought from its shape file. The game takes any number from 0 up. The original
editor (inteng) does not: with **No Textures** on, it stops on a level in which a polygon names picture 0. Files made by some outside exporters number their first picture 0.

- **What the editor brings into a level never holds a picture 0.** A shape brought in from a shape file (Create > With shape, Quick create, a Predator pick-up's weapon) has its picture 0 given a
  free number of its own list (from 1 up, one that nothing else names), with every polygon and animation frame that named it, its pieces', skins' and morph frames' too. The status line and the log
  say so: `picture 0 of <file> is numbered <n> here`. The same pictures are shown; only the number changes. A shape file whose picture numbers can't be read safely is refused whole, in words.
- **An outside shape of a level is mended when the level is opened, if its shape file is in the shape folder.** The open brings such a shape up to date from its file, as it always did, and that
  now also gives a picture 0 its free number, in the shape as the level holds it. The words above say it, once a shape file; a save then writes the shape so. Nothing else of a level is changed by
  opening or saving it: a shape whose file is not in the shape folder, a shape that is not from a file, and the level's own picture list keep their picture 0.
- **What is left is said, and the repair mends it.** The status line says it once at the open (`Picture 0: <n> polygons ... name a picture numbered 0`), the log has one line a picture list, and
  Shape Mode says it of the shape it shows. A polygon that names a picture numbered past 4095 whose number the original editor would read as 0 is said too; it is not changed, here or by the
  repair. To mend the file as it is saved, use the repair, which writes a mended **copy**:

  `AVP_OpenInteng.exe -repair-picture-zero <the file> <the copy to write>`

  It opens no window and no level. It reads the file (a level or a shape file, packed or not), gives picture 0 of each of its picture lists a free number, and writes the copy **as a new file**:
  a file of that name already there is never written over, so the file you read is never touched. A packed file gives a packed copy. It prints one line a mended list and the totals (shown in a box
  too, when it was not started by a test run). Nothing is written when the file has no picture 0, or when any part of it is refused; the words say which part and why. The picture lists
  that some files' game modes keep for outside shapes are left as they are (the game does not read them); the totals say how many the file holds.
- Look at the copy (open it, and in the original editor too if you use it) before you put it in the place of your file. Replacing your file is your step, never the editor's.

## Your own videos (Mode > Video)

AvP plays its in-game videos (the messages on a level's monitors) as Smacker `.smk` files. The editor makes them itself: Mode > Video.

- **Load one:** drop a video on the editor's window, or Load > Browse. A big "Loading N%" shows while it's read.
- **In:** `.mp4`, `.m4v`, `.mov`, `.mkv`, `.webm`, `.avi`, `.wmv`, `.mpg`, `.mpeg`, `.vob`, `.ts`, `.m2ts` or `.3gp`, read by Windows' own Media Foundation. Whether a
  video decodes depends on the codecs your Windows has: one it can't decode is named in words, with the Microsoft extension that adds it
  (for example "HEVC picture: Microsoft's HEVC Video Extension adds it"). At most 256 MB and 600 seconds (10 minutes), and 4096 pixels a side. A video too
  big for the editor's memory is refused in words.
- **Out, always:** 128 x 96 at 15 frames a second, sound at 22,050 Hz, 8-bit, mono: the format of AvP's own message videos.
- **On screen:** fit it (the whole picture, with black bars), crop it to fill, or expand it; cut its start and end; turn its volume up or down.
  A rectangle over your video shows the part that becomes the game's 128 x 96, and Preview plays it as the game would.
- **Save** writes `FMVs\message<N>.smk` in your game's folder, for a number from the free list, and touches no level. In the level, the
  Message strategy with that number plays it when it fires; the editor's Message window lists the videos it finds and plays them.

**How a level plays it.** A Message strategy, when it fires, plays `FMVs\message<n>.smk` from the game's folder, where `<n>` is
the Message's own number. A level's monitor is a 128 x 128 picture with `FMVs` in its name, and it shows those message videos.

- For your own level, give its Message a number no stock level uses, and name your file after it. Replacing a stock
  `messageNNN.smk` changes that stock level too. The release notes (https://github.com/Melanikus/AVP_OpenInteng/releases) list the free
  numbers: 417 to 450 and the other numbers no stock level uses.
- A monitor shows nothing when a video named after its own picture exists in `FMVs\`, and no video plays while a cheat is on.

**The encoder** is libsmackerenc, made from Barry Duncan's libsmackerdec (LGPL 2.1), and it is linked into the editor itself (its Video
mode makes films with it): there is no DLL beside it, and none is loaded. The editor's FMV preview has Barry's decoder, libsmackerdec (LGPL 2.1), linked into it the same
way. Each library's licence is in the zip's `licences` folder, and `licences/README.txt` links its whole source, at the very commit the
release was built from (the sources are not in the zip, so each release scans fewer files on VirusTotal). To use your own
build of either, as the LGPL allows, build the program again from this project's source with yours in its place
(`projects/windows/libsmackerenc_static.vcxproj` and `libsmackerdec_static.vcxproj` build them).

## Your own textures (Import texture)

Drag a `.png`, `.bmp`, `.jpg` or `.jpeg` picture onto the editor's window (or, in Texture Map, **Import** > **Import texture...**): it becomes a
texture of the open level, saved as `graphics\Custom\<level>\<name>.RIM` in your game's folder. The picture is read by Windows' own PNG, BMP or
JPEG decoder, each made by name, never a decoder another program installed, up to 16 MB and 4096 pixels a side. A picture cut short, or whose
bytes aren't what its name says, is refused, saying why.

## Animated objects from Blender: the track import

An animation baked in Blender becomes a set of **track objects** that move together in a level, one for each rigid part of the model
(an arm's segments, a mech's limbs). The game's own track code plays them, so nothing new runs in the game. It was proven on
2026-11-19 with a three-part arm in Colony (`Genshd1`), played in Steam AvP.

**What you need:**

- `track-import.exe`, a command-line tool built from this repository's `tools/track-import` with its `.args`, as the verifiers are.
  It isn't in the release zip yet.
- Blender, to bake the animation and write it as `anim.json` (below). The proof used a small Blender script that builds the arm and
  its IK, then bakes it.

**Steps:**

1. **Bake.** In Blender, bake each part's origin and turn at a fixed rate, in the level's units (millimetres, y down). The proof used
   15 keys a second. Make the last key the same pose as the first, so the animation loops. Write it as `anim.json`: the format is at
   the top of `tools/track-import/track-import.cpp`.
2. **Find a spot.** `track-import probe <level.rif> <x> <y> <z>` gives the floor below that point and the ceiling above it, so the
   model fits.
3. **Make the parts.** `track-import parts <level.rif> <out.rif> <source> <scale> <name> [...]` makes each part a NEW placed object,
   around a copy of an existing object's shape, rescaled. The level's own objects stay as they were.
4. **Import.** `track-import import <out.rif> <anim.json> <final.rif> [linear|smooth] [--pool-free-mib <MB>]` turns each part into a
   Track object (strategy 72). Its track has one section for each pair of keys, loops, and plays from the level's start, so all parts
   keep in step.
   - `linear` (the default) turns each part about its root joint.
   - `smooth` lets the game smooth the motion through the keys. The game then ignores the part's offset, so each part turns about
     its own origin.
   - `--pool-free-mib` is the level's free memory, as the editor's status line shows it when the level opens: on Rebellion's Colony,
     **Level memory: 6 of 40 blocks taken, 34.23 MB free**, so `--pool-free-mib 34.23`. The tracks are fitted into it the way the
     game packs them, and an import that wouldn't fit is refused, naming the first track that doesn't. Without it, the import keeps
     to 4 MB.
5. **Check.** `track-import check <final.rif> <anim.json>` plays every part together with the game's own track code, 100 loops at
   60 frames a second and again at an uneven frame rate. It reports:
   - the gap at each joint two parts share;
   - how far each part drifts from the bake;
   - the loop's seam;
   - how near any part comes to the player's start.
6. **Look in the editor.** Open `final.rif`, go to Object Placement and pick a part. **Object > Edit Track** opens it in Track
   Editing, and **Play Track** moves it. The editor plays one track at a time, as inteng does.
   `track-import posecopy <final.rif> <anim.json> <seconds> <copy.rif>` makes a still copy at any moment, for pictures.
7. **In the game.** Put the level in the game's `avp_rifs` folder, keeping a copy of the original, and play it. The parts move from
   the level's start, in step.

**Limits:**

- Each part is a rigid object. There's no bending skin, so a model is as many objects as it has parts.
- The shapes are copies of objects already in the level, rescaled. Blender's own models don't come in yet.
- The parts loop from the level's start. Nothing starts or stops them yet, but a switch could, as with any track object.
- **How long an animation can be.** These are the game's own limits, from its code, and they hold in Rebellion's Steam AvP, which is
  what the editor writes for.
  - **Each section takes 180 bytes.** A section is the move between two keys. The game keeps a level's data in its level memory: 40
    blocks of 1 MB each (`mempool.cpp`), which the level's own shapes, objects and strategies use too.
  - **One track: at most 5,825 sections.** A track's sections are one piece of that memory, and a piece has to fit in one 1 MB block.
    At 15 keys a second that's about 6.5 minutes of one part. The tool checks this before it writes.
  - **All the tracks: the level's free memory.** A piece that doesn't fit what's left of the block in use takes the next block whole,
    so how the parts pack matters, not only their total. The tool fits the tracks the way the game packs them (`--pool-free-mib`,
    above, or 4 MB without it) and refuses more, because the game's loader would trust the counts.
  - **What a figure costs.** 40 parts at 15 keys a second need about 105 KB a second. Each free MB holds at most about 10 seconds of
    such a figure, and less once each part's track is over half a block (0.5 MB, about 3.2 minutes of that part at 15 keys a second):
    then no two share a block, so 40 such parts need 40 free blocks. `--pool-free-mib` gives the exact answer.
- `anim.json` is read as hostile input: its size, depth, strings and counts all have bounds, and every number is checked before use.

## AvPx-only tools

Some tools write things that only AvPx, the modern port of the game, uses. Their menu items end in "(AvPx)". What they make is kept in a
block of the level file that is AvPx's own (`AVPXDATA`): Steam's AvP keeps that block as plain bytes and never reads it, so the level still
plays there, only without these.

| Tool | Where | What it does |
|---|---|---|
| Weather and Water | The hub: **Mode > Weather and Water (AvPx)** | One screen for every AvPx weather and water tool of the rows below: the level's weather and its look and play (its **Weather** menu), water sources and drains, water surfaces and waterfalls (its **Create** menu), the water's window and the rain. Its **Mode > Save** saves a copy, as Object Placement's does; **Mode > Exit** goes back to the hub. A click on nothing lets go of the current water thing. |
| Water surface | Weather and Water: **Create > Water Surface (AvPx)** | Makes a 4 m by 4 m water surface ahead of the view, a metre above the first floor below it (within 20 m; with no floor there, a metre below the view), and opens the picture grid to choose its look (AvPx's five stock waters first, then the level's own pictures, then the game's other ones). Esc keeps the first picture; Ctrl+Z undoes a pick. Its handles move and resize it. |
| Waterfall | Weather and Water: **Create > Waterfall (AvPx)** | Makes a falling curtain of water. |
| Water options | Weather and Water: **Water Options (AvPx) > Water Options...** | The selected water surface's or waterfall's picture and settings, and whether the water shows while editing. |
| Rain | Weather and Water: **Rain (AvPx) > Rain rooms...** | Shows Strategy Data's module flags page with the rain's own view: the rooms that rain are drawn orange, and the 3D view shows where the drops land. Pick rooms, then **F** makes them rain (its window sets the rain's intensity and its wind) and **Shift+F** takes it off. **Mode > Exit** goes back to Weather and Water. |
| Rain everywhere, one wind | Weather and Water: **Rain (AvPx) > Every room...** and **Wind on every rain room...** | Rain in every room at once, and the first raining room's wind given to every room that rains. |
| Sky Map | The hub: **Mode > Sky Map** | The level's own AvPx sky, in a mode of its own: its sun, its air and its day (the row below), and the three **Lighting** looks to see them by (as on Strategy Data; **L** steps through them). The stock AvP sky (its colour, the stars) stays in Strategy Data's **Level > AvP Environment Settings...**. **Mode > Exit** goes back to the hub, saving a changed level as the other modes do. |
| The level's own sun | Sky Map: **Sky > Sun, air and day (AvPx)...**, its **STAR**, **AIR** and **DAY** tabs | The level's own star: none (the level's own sky, as before), one of the nine kinds, a pulsar, a black hole (it lights nothing: a night sky with the stars out), or a colour of its own; its air or lattice; and its day: a day that runs (how long it lasts, the hour it starts, the latitude) for sunrises and sunsets, or a sun that stands at an hour or where it is put. A preset at the top of the STAR tab fills every choice from a look known to be good. A choice that doesn't apply to the star picked is hidden. The level keeps the choices in AvPx's own record: Steam's AvP and an older AvPx play it with its own sky. |
| Riders | Track Editing: **Properties > Track**, the fifth box, **Carries riders (AvPx)** | Players standing on that moving track object ride it: carried along and turned with it. |
