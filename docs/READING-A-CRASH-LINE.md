# Reading a crash line

When the Linux editor dies on a signal (a segmentation fault, an abort, ...), it writes a few lines to its log before it ends. This page says what they are
and how to turn a place in them into the name of a function, and a line of the source. The exact shape of every line is in
[CRASH-RECORD-FORMAT.md](CRASH-RECORD-FORMAT.md); this page is about using them.

## What you have

The log is `avp_log.txt` in the editor's save folder. After a crash its last lines look like this:

```
crash: code SIGSEGV (11) at open_inteng+A0CFDF, address 0x0
crash: on the stack: open_inteng+A0CFDF open_inteng+9F00 libc.so.6+29D90 open_inteng+4C
crash: build 0123456789ab
crash: open level Demo.rif, screen Object Placement
```

- The first line says which signal, the **place** of the instruction that failed, and the address it touched (`0x0` is a null pointer).
- The second line is the stack: the place of the failing instruction, then the places that called it, newest first.
- The third line says which build it was: the first twelve letters of the commit the release was built from.
- The fourth line says which level and screen were open (names only; no folder, no user name, no machine name is ever written).

A **place** is `file+offset`: the file the address was in (the program, or a library of the system) and how far from the start of that file's code it is, in
hexadecimal. `open_inteng+A0CFDF` means "0xA0CFDF bytes into the program". A place the program could not name is written `? 0x<address>`.

The record holds no function names, on purpose: a program that is crashing looks nothing up. You do that afterwards, with the files of the same build.

## The files of a build

The `open_inteng` inside a release's archive has its debug text taken out (it is that much smaller: 21 MB, not 260 MB) but keeps its **symbol table**. So:

| you have | you get |
|---|---|
| only the program from the archive | the **function name**, always |
| the program's **debug file** | the function name **and the file and line** of the source |

The debug file is NOT in the release: at 91 MB it is bigger than the 32 MB the release's VirusTotal check accepts, and a file that cannot be scanned is not shipped. Two ways to have it:

1. **The release run's artefact.** The run that made the release keeps it as a workflow artefact called `release-debug-linux` (90 days), with a `SHA256SUMS-debug` beside it. Its name,
   `open_inteng-<commit>.debug`, has the same twelve letters as the `crash: build` line.
2. **Make it again** from the commit the build line names, with the compiler the release used. The release's own steps are in `.github/workflows/release.yml` (the job `build-linux`:
   "Install the packages...", "Configure", "Build the editor", "Keep the debug text apart"); the short form:
   - `git checkout <the twelve letters>` and `git submodule update --init`;
   - install what the release installs: on Ubuntu 24.04, `g++-13`, `gcc-13`, `cpp-13`, `libgcc-13-dev` and `libstdc++-13-dev` at the version the release's step names (13.3.0-6ubuntu2~24.04.2 at the time of writing; the exact
     list is in that step and in the release's BUILD.txt), and `libx11-dev`, `libgl-dev`, `libasound2-dev`, `cmake`, `ninja-build`; the libraries' sources and how the build finds them are in `projects/linux/README.md`;
   - configure like the release: `cmake -S . -B build -G Ninja -DCMAKE_C_COMPILER=gcc-13 -DCMAKE_CXX_COMPILER=g++-13 "-DCMAKE_C_FLAGS=-g -ffile-prefix-map=$PWD=." "-DCMAKE_CXX_FLAGS=-g -ffile-prefix-map=$PWD=." -DOI_BUILD_COMMIT=<the twelve letters>`
     with the other words that README gives, then `ninja -C build open_inteng`;
   - split it: `objcopy --only-keep-debug --compress-debug-sections=zlib build/open_inteng open_inteng-<the twelve letters>.debug`, then `strip --strip-debug build/open_inteng`.
   - **Check it is the same build:** the stripped `build/open_inteng` must have the same `sha256sum` as the `open_inteng` in the release's archive. If it has, every offset in a crash record is the same in your file, and
     the `.debug` fits. If it has not (another compiler, other flags, another version of a library), the offsets differ and the lines it gives are wrong: do not read them.

Check an artefact's `.debug` the same way against `SHA256SUMS-debug` (`sha256sum -c`), and see that `readelf -x .gnu_debuglink open_inteng` starts with its name.

## By hand

For the failing place, the offset is the part after the `+`:

```
addr2line -f -C -e open_inteng 0xA0CFDF
```

prints the function's name (`-f` asks for it, `-C` makes a C++ name readable); with the program alone the second line it prints is `??:?`, which only means it has no
source lines to give. With the debug file (above):

```
addr2line -f -C -e open_inteng-0123456789ab.debug 0xA0CFDF
```

prints the name and then `file:line`.

If you have the debug file and it is in the same folder as `open_inteng`, `addr2line -f -C -e open_inteng 0xA0CFDF` finds it by itself (the program holds a link to it, by name and checksum) and
prints the file and line too.

**The callers' places are return addresses.** They point at the instruction after the call, which can belong to the next line of the source. Ask for the offset **one less**
(`0x9EFF` for `open_inteng+9F00`) and the line is the one that made the call. The first place (the one that failed) is asked as it is.

Places in a library (`libc.so.6+29D90`) are the system's own. No file of ours covers them: they tell you where the program was (inside the C library, say), and that is all.

If a line `crash: places may be wrong: the list of mappings was cut` follows the stack, the handler could not read the whole list of where files were loaded, and a place it names may be
wrong: read the names with care.

## With the tool

`tools/crash-lines.js` does the reading for you, and nothing more: it takes the log on **standard input**, opens no file and starts no program. You run the commands it prints yourself.

```
node tools/crash-lines.js < avpx.log
```

It prints each crash record and, under it, **one** `addr2line` command with the places of the program (a caller's place one byte before, as explained above). Run that command on the program or its
`.debug` file, and keep addr2line's output in a file. To put the names beside the places, give the tool the log, then a line `--- addr2line`, then that output:

```
( cat avpx.log; echo "--- addr2line"; cat names.txt ) | node tools/crash-lines.js --names
```

Places in a library are shown as the system's own, with no name. If the output does not fit the places (another count of lines), the tool says so and writes nothing beside them.
