# openinteng/platform/

The operating system. The editor runs on Windows, and on Linux as a first proof: `shared/` holds the window seam every system answers, `windows/` and `linux/` their sides.

| folder | what it holds |
|---|---|
| `windows/` | Windows itself: window messages, keys, the one-editor lock, DLL loading, the out-of-memory guard, the window seam's Windows side |
| `linux/` | Linux itself, through X11: the window seam's Linux side; `include/` (stand-ins for Windows' and Direct3D's headers) and `stand-ins/` (the Linux bodies of the Windows-only files) |
| `shared/` | the window seam: the window, its keys, its command line |
