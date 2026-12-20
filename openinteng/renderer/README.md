# openinteng/renderer/

Drawing. The Windows editor draws through Direct3D 9 and the Linux one through OpenGL. Each seam is a header in `shared/` that both answer: its Direct3D side in `d3d9/` (`*_d3d.cpp`), its OpenGL side in `opengl/` (`*_gl.cpp`).

| folder | what it holds |
|---|---|
| `d3d9/` | everything drawn through Direct3D 9 (the Windows build) |
| `opengl/` | everything drawn through OpenGL (the Linux build) |
| `shared/` | what any renderer uses: the seams' headers, the shaders' text, small shape pictures, screen measures |
