@echo off
rem make-fmv-his-film.cmd <data folder> <the folder holding his film>: for acceptance-strategy-message-fmv-long (Vasquez 2026-11-21, the owner's "her video is long so it got stuck for a
rem few seconds, we need a loading video %"). Copies HIS film, message1.smk, from AvP-builds-excluded\owner-films (a copy of it; never his Steam game folder, Bishop 2026-11-24) (read, never written: 164.7 s, 2,471 frames of SMK2 128 x 96 at 15 a second,
rem 22050 Hz 8-bit mono, 21,844,593 bytes, SHA-256 2a2985c8...), into the run's own data folder's FMVs\ (run-shards' {datadir}: only that copy is written; its scenario says changes-data, so run-shards
rem makes the shard's data afresh right after it, before a later scenario of the shard could list these files). The repository holds no game video (its only video is our own test clip in tests/ffmpeg-hostile).
rem Gives back 0 when the file was copied.
setlocal
if "%~1"=="" exit /b 2
if "%~2"=="" exit /b 2
set "DATA=%~1"
set "DATA=%DATA:/=\%"
set "HIS=%~2"
if not exist "%DATA%\FMVs" mkdir "%DATA%\FMVs" || exit /b 1
copy /y "%HIS%\message1.smk" "%DATA%\FMVs\message1.smk" >nul || exit /b 1
exit /b 0
