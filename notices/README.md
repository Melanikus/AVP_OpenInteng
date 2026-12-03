# Notices for the libraries the editor uses

Where each licence is:

- the libraries vcpkg builds from source for AvPx (OpenAL Soft, fmt, ENet, pthreads, mlkem-native, mldsa-native): vcpkg installs each
  licence as `share/<library>/copyright` in its install folder;
- Microsoft's redistributable files the zip ships beside the editor (D3DX9, its shader compiler, and the C++ runtime) are Microsoft's
  own programs, not built here: their licence terms come with them in the zip;
- Barry Duncan's Smacker and Bink video libraries (LGPL 2.1): their `COPYING` files are in `avpx/dependencies/`.

A release zip's `licences` folder carries the licence of each library that release ships (`.github/workflows/release.yml` picks them).
Gathering every notice in this folder as well is still a to-do (2026-12-02).
