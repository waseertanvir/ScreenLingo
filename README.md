# ScreenLingo

A live on-screen translator that runs fully offline. Hover over foreign text
in any window and ScreenLingo shows the translation in a small chip right
under it.

| Original | With ScreenLingo, hovering over the paragraph |
|---|---|
| ![German Wikipedia article on Schloss Neuschwanstein](docs/images/screenlingo-original.png) | ![The same article with an English translation chip under the hovered paragraph](docs/images/screenlingo-translated.png) |

## How it works

1. **Capture** the active window.
2. **Recognize** the text on it (Tesseract OCR).
3. **Detect** each block's language (CLD3).
4. **Translate** foreign blocks into your system language (bergamot, the
   engine behind Firefox Translations).
5. **Show** the translation next to the text under the pointer.

## Privacy

Everything runs on your machine. Screenshots and recognized text stay in
memory and are never written to disk. The only network access is the
one-time download of the OCR and translation models. Each model file is
checked against a SHA-256 checksum stored in the repository
(`models/models.lock.json`), so a corrupted or tampered download is rejected.

## Platforms

- **Linux** (GNOME on Wayland, or X11). On GNOME Wayland, install the bundled
  extension with `scripts/install_gnome_extension.sh`, then log out and back in.
- **Windows** 10 and 11. Can be built natively with Visual Studio or
  cross-compiled on Linux with MinGW-w64.
- **macOS** is in progress and coming soon.

## Quick start (Linux)

Requires CMake 3.25+, a C++20 compiler and
[vcpkg](https://github.com/microsoft/vcpkg) with `VCPKG_ROOT` set. vcpkg builds
all dependencies on the first configure, which takes a while.

```sh
cmake --preset release
cmake --build --preset release
cmake -DMODELS_DIR=build/models "-DONLY=Latin;de;fr;es" -P scripts/setup_models.cmake
./build/release/src/screenlingo --models build/models
```

The first run asks which screen to share. Stop it with Ctrl+C.

For Windows, use the `windows-release` preset (Visual Studio) or
`mingw-release` plus `scripts/package_windows.sh` (cross-build from Linux).

## Status

Early proof of concept. Next up: faster scanning (only after changes),
caching, a tray icon and settings.

## License

Copyright (C) 2026 Tanvir Waseer

ScreenLingo is free software, licensed under the GNU General Public
License v3.0. See [LICENSE](LICENSE) for the full text.
