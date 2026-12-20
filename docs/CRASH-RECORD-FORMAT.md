# The crash record of the Linux editor

Written 2026-12-20 for AVP_OpenInteng.

When the Linux editor dies on a signal it leaves a short record in its own log, so that a crash can be looked into later by someone who was not
there. This page says exactly what the record looks like, where it goes, what it never holds, and how a person (or a program) reads it. The code
that writes it is `openinteng/platform/linux/stand-ins/crash_report_linux.cpp`; its test is `tests/linux/crash_report_linux_test.cpp`.

## When it is written

When the editor gets SIGSEGV, SIGBUS, SIGFPE, SIGILL or SIGABRT. The handler writes the record, puts the signal's default action back and raises the
signal again, so the program ends by the signal as it would have without a handler (exit status 128 plus the signal: 139 for SIGSEGV, 136 for
SIGFPE, 134 for SIGABRT). Nothing is saved, deleted or renamed by the handler: a level on disk is left as it was.

## Where it goes

- Into the run's own log, `avp_log.txt` in the save folder, appended after the lines the log already held (the same file the Windows editor writes
  its crash lines to).
- Onto the error output too.

The editor opens a second descriptor on the log when it starts, with `O_WRONLY | O_APPEND | O_NOFOLLOW`, and keeps it only if the log is a plain file
with one name. A link, a pipe, a folder or a file with a second (hard) name is refused: one line in the log says `crash record: ...` and the record then
goes to the error output only. Nothing is ever written through a link to some other file.

## The lines

Each line starts with `crash: ` and ends with a line feed:

    crash: code SIGSEGV (11) at open_inteng+1A2B3, address 0x0
    crash: on the stack: open_inteng+1A2B3 open_inteng+9F00 libc.so.6+29D90 open_inteng+4C
    crash: build 0123456789ab
    crash: open level demo.rif, screen Object Placement

- **Line 1.** The signal's name and number, `at` the place of the crashing instruction, and the `address` the signal says was touched (`0x0` for a
  null pointer). A signal the program sent itself (`abort()`, the abort a failed check or a double free ends in) has no address: the line then says
  `, address none`.
- **Line 2.** The crashing thread's places, the crashing instruction first and then its callers, at most 32, one space between them.
- **An extra line** may follow line 2: `crash: places may be wrong: the list of mappings was cut`. It means the list of loaded files was longer than the
  space kept for it, so some places may read `? 0x...`.
- **Line 3.** The build's commit, as given when the program was configured (`-DOI_BUILD_COMMIT=<12 letters>`, or read from git), or `unknown`.
- **Line 4.** The open level's name with no folder (the file name with its extension) and the screen's name, as last told to the handler by the editor;
  `none` for each when nothing was open yet.

Lines 3 and 4 are additions: the Windows editor's record has lines 1 and 2 only.

## A place

A place is `<file name>+<offset>`: the file name of the program or library the address is in, with **no folder**, a plus sign, and the distance of
the address from that file's load base (the lowest address its mappings start at), in capital hexadecimal letters with no `0x`. A space or a `+` inside
a file name is written as `_`, so a place is always one word. An address that is in no loaded file is written as two words: `? 0x<address>`.

To name a place in the program itself, use the unstripped copy of the same build (the commit in line 3 says which) and give addr2line the offset:

    addr2line -f -C -e open_inteng-<commit>.debug 0x1A2B3

The same works for a library with that library's own file, if you have it. The libraries a record names (`libc.so.6`, and so on) are the user's own, so
they are context more than answers.

## What it never holds

No folder path, no user name and no machine name is written. The level and the screen are names only: a path given to the handler is cut to the part
after its last `/`, and a `/` in a name is written as `_`. Control letters are written as `_`.

## Limits

- At most 32 places, and the whole record is under 8,192 letters, however deep an endless recursion went.
- The handler may call only what a signal handler may call: `write`, `open`, `read`, `close`, `sigaction`, `raise`, `alarm`, `lseek`, plus glibc's
  `backtrace()`, which is called once at start so that its library is loaded and it asks for no memory later. Everything the handler uses is static, and
  it runs on an alternate stack, so a stack overflow is reported.
- Each thread the editor starts gives itself an alternate stack first thing (`CrashReport_ThisThread`). A thread that does not leaves no record for a stack
  overflow on it (the system ends it silently); every other crash on it is reported.
- The first thing the handler does is set an alarm of 3 seconds: if it ever hangs (for instance in the stack walk), the program ends by SIGALRM
  (exit status 142) with the first line already in the log.
- A crash inside the handler ends the program at once by that signal, with the lines already written still in the log.
- The log's own lines that were still waiting in memory when the crash came are not written by this handler.
- Two threads crashing at the same moment may cut each other's record; the exit status is still right.

## Test builds

`-DOI_CRASH_TEST=ON` at configure time adds the switch `-crashnow[=null|abort|fpe|overflow|thread]`, which makes the editor crash itself three frames
into its run, to show the record of a real run. A release build does not have the switch and does not know the word.
