# The hostile MP4 files for FFmpeg's decoder (made, never stored)

The Linux editor reads a player's MP4 with FFmpeg. This folder holds what is needed to make the files that decoder must **refuse or survive**, and nothing else.

- `make-hostile-mp4.js` makes 83 files from ONE clip, each the clip with one change or one cut (or, for film-grain-sei.mp4, one valid film-grain SEI put in) (a picture of 0 x 0, a stream claiming hours, a time of 2^61, a box that points past the end of the file, and so on). It is plain node: no tool is downloaded and no clip maker is run. It writes `out/` and `rows.md` (every file, its size, its SHA-256 and how it is made) **beside itself**, so the CI copies this folder to a temporary one first. It stops unless the clip is the one it was written for.
- `boxes.js` is the small, bounded reader of an MP4's boxes it uses.
- `grain_probe.c` decodes the first picture of a clip given on the standard input with the film grain asked for as side data or not, and prints a hash of the picture; `tools/ffmpeg-grain-check.sh` runs it on `control-clip.mp4` and on `film-grain-sei.mp4` (the clip with one valid film-grain SEI) and shows that the grain is never applied: with it asked for as side data the picture is the control's, and not asked for (the positive control) the decoder applies it and the picture differs.
- `source/clip.mp4` is that clip: 104,284 bytes, SHA-256 `eaee9ef99a8cba5fe7497d70c7f261be33854388646471102453cc5ebf460a3a`, 320 x 180, H.264 + AAC, 6 seconds.

## Where the clip comes from (so a stranger can make it again)

It was made by our own maker, `verify_videomake` (source: `tests/scenarios/verify_videomake.cpp`, built by `projects/windows/videomake_static.vcxproj`), which encodes with Windows' own Media Foundation (H.264 video, AAC sound). Its defaults are the clip's: 320 x 180, 30 frames a second, the first half red and the second half blue above green, with a 440 Hz tone:

    verify_videomake.exe make clip.mp4 6

Said plainly: the encoder is Microsoft's and its output is not promised to be the same bytes on every Windows version. A clip made again is an equivalent clip with another SHA-256; then `make-hostile-mp4.js` stops at its first check, and its one `kSource` hash is changed with the new clip in the same commit. This clip is the repository's only video: ours, 104 KB, and the one thing the hostile files cannot be made without. No game video is ever held.

## Who runs it

`tools/ffmpeg-hostile-run.sh` runs every made file, and the clip itself as the positive control, through Video mode's import under AddressSanitizer and UndefinedBehaviorSanitizer; the pull request's Linux job runs it as a required step.
