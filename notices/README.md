# Notices for the libraries the editor uses

Each library the editor uses brings its licence with its pinned source:

- the libraries vcpkg builds for AvPx (OpenAL Soft, fmt, ENet, pthreads, mlkem-native, mldsa-native, D3DX9): vcpkg installs each licence as
  `share/<library>/copyright` in its install folder;
- Barry Duncan's Smacker and Bink video libraries (LGPL 2.1): their `COPYING` files are in `avpx/dependencies/`.

A release zip's `licences` folder carries the licence of each library that release ships (`.github/workflows/release.yml` picks them).
Gathering every notice in this folder as well is still a to-do (2026-12-02).
