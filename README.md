# ScreenLingo

A live on-screen translator that runs fully offline. It watches the active
window, finds text in a foreign language and shows the translation in a small
translucent chip under that text.

| Original | With ScreenLingo, hovering over the paragraph |
|---|---|
| ![German Wikipedia article on Schloss Neuschwanstein](docs/images/screenlingo-original.png) | ![The same article with an English translation chip under the hovered paragraph](docs/images/screenlingo-translated.png) |

Captured pixels and recognized text stay in memory and are never written to
disk. The only network access is the one-time model download in
`scripts/setup_models.cmake`, where every file is checked against a pinned SHA-256.

Development happens in milestones; each section below describes what the
current milestone can do and how to build and run it.

## Prerequisites (Ubuntu)

```sh
sudo apt install -y build-essential ninja-build clang-format clang-tidy \
    curl zip unzip tar autoconf autoconf-archive automake libtool bison pkg-config \
    libpipewire-0.3-dev libdbus-1-dev libfontconfig-dev libfreetype-dev \
    libx11-xcb-dev libxkbcommon-x11-dev libxcb-util-dev libxcb-cursor-dev \
    libxcb-damage0-dev libxcb-xinput-dev libxcb-composite0-dev libxcb-shape0-dev \
    libxcb-xfixes0-dev libxcb-randr0-dev libxcb-render0-dev libxcb-render-util0-dev \
    libxcb-shm0-dev libxcb-sync-dev libxcb-xkb-dev libxcb-icccm4-dev libxcb-image0-dev \
    libxcb-keysyms1-dev

git clone https://github.com/microsoft/vcpkg.git ~/vcpkg
git -C ~/vcpkg checkout 2026.10.16
~/vcpkg/bootstrap-vcpkg.sh -disableMetrics
export VCPKG_ROOT=~/vcpkg          # add this to your shell profile
```

C++20, CMake 3.25 or newer and GCC 13 or newer (or Clang 17 or newer) are required.
vcpkg builds every dependency from the versions pinned in `vcpkg.json` and
`vcpkg-configuration.json` on the first configure. The first build compiles
Marian (the translation engine) and protobuf and takes several minutes.

To keep vcpkg's downloads and binary cache somewhere specific, also set
`VCPKG_DEFAULT_BINARY_CACHE` and `X_VCPKG_REGISTRIES_CACHE`.

## Dependencies

| Library | Version | Why it is needed |
|---|---|---|
| Tesseract | 5.5.3 | OCR. Built from `ports/tesseract` without curl and libarchive, so no network code is linked. |
| Leptonica | 1.87.0 | Tesseract's image library; also decodes image files for the CLI. |
| CLD3 | 3.0.14 | Language detection (brings protobuf 6.33). |
| bergamot-translator | main @ 9271618 (2024-05-12) | Offline translation, the engine Firefox uses. Built from `ports/bergamot-translator`, see below. |
| Qt | 6.11.2 | Overlay windows and the D-Bus calls to the screen-cast portal. Built with only core, GUI, widgets, D-Bus and xcb: no networking, OpenSSL, SQL or OpenGL. |
| dbus | 1.16.2 | Qt's D-Bus backend; built without its systemd feature, which would pull in libsystemd. |
| PipeWire (system) | 1.x | Receives screen-cast frames on Wayland. Part of the desktop, so taken from the system. |
| xcb (system) | 1.17 | X11 capture and window tracking, and Qt's X11 backend. Taken from the system, as vcpkg recommends. |
| GoogleTest | 1.18.0 | Tests only (`tests` manifest feature). |

### How bergamot-translator is built

bergamot has no install rules and fetches its dependencies (Marian, intgemm,
SentencePiece, ssplit) as git submodules. The overlay port downloads each one at
the commit the pinned bergamot revision records and verifies it by SHA-512. It
is built:

- without BLAS (`USE_WASM_COMPATIBLE_SOURCE`), using intgemm for the 8-bit
  matrix maths and a small built-in fallback for the rest;
- for a portable CPU baseline (`x86-64-v2`); intgemm still picks AVX2 or
  AVX-512 kernels at run time;
- release only, because unoptimized Marian is too slow to use, so Debug
  builds link the release libraries.

SentencePiece inside bergamot carries its own copy of protobuf, which clashes
with the one CLD3 links. ScreenLingo therefore loads translation through
`libscreenlingo_bergamot.so`, a shared library that hides every symbol except
`makeTranslator()`.

## Models

```sh
cmake -DMODELS_DIR=build/models -P scripts/setup_models.cmake                 # everything, about 2.2 GB
cmake -DMODELS_DIR=build/models "-DONLY=Latin;de;fr;es" -P scripts/setup_models.cmake
```

`ONLY` takes OCR script names (`Latin`, `Cyrillic`, `HanS`, ...) and source
language codes for translation (`de`, `fr`, `ja`, `zh-Hans`, ...). The script
detector is always included.

| Kind | Source | Size |
|---|---|---|
| OCR | `tessdata_fast` tag 4.1.0, one model per script | 340 MB for all 37 scripts |
| Translation | Firefox Translations models from Mozilla's Remote Settings, the versions Firefox desktop release uses | 56 languages into English, 1.8 GB in all, 20–70 MB each |

Without `MODELS_DIR` the models go to `~/.local/share/screenlingo/models`
(Linux) or `%LOCALAPPDATA%\ScreenLingo\models` (Windows), which is also where the programs look by default. Running the script
again only downloads files that are missing or fail their checksum.

`models/models.lock.json` pins every file's URL, size and SHA-256. Mozilla's
older GitHub model repository was archived and its Git LFS files deleted, so the
Remote Settings CDN, whose attachment URLs are immutable, is the source now.

## Milestone 1: OCR command-line tool

`screenlingo-cli` reads an image file, recognizes its text and prints each text
block with its bounding box.

```sh
cmake --preset release
cmake --build --preset release
./build/release/src/screenlingo-cli --models build/models tests/data/two_blocks.png
```

```
block 1  x=40 y=47 w=402 h=29  confidence=96
  The quick brown fox jumps

block 2  x=483 y=237 w=308 h=23  confidence=96
  Le renard brun saute
```

Options: `--models DIR`, `--ocr-model NAME` (default `script/Latin`; any
installed model such as `script/Cyrillic` works), `--help`.

### How text becomes blocks

Tesseract's page layout analysis is built for printed pages and merges
unrelated parts of a screen, so it runs in sparse-text mode. That mode splits
lines at wide word gaps, so `src/core/text_layout.cpp` rebuilds the layout:
fragments on one row with no more than a word gap become a line, and closely
stacked lines with similar font size that overlap horizontally become a block.

## Milestone 2: language detection and offline translation

The CLI now detects each block's language with CLD3 and translates foreign
blocks with bergamot into the target language, which defaults to the system
language (`--target` overrides it).

```sh
cmake -DMODELS_DIR=build/models "-DONLY=Latin;de;fr;es" -P scripts/setup_models.cmake
./build/release/src/screenlingo-cli --models build/models screen.png
```

```
block 1  x=42 y=37 w=840 h=60  confidence=96  language=de
  Die Übersetzung läuft vollständig lokal auf diesem Rechner.
  Bitte speichern Sie Ihre Änderungen, bevor Sie das Fenster schließen.
  => The translation runs completely locally on this computer. Please save your changes before closing the window.

block 2  x=42 y=179 w=630 h=26  confidence=97  language=fr
  Les paramètres de confidentialité ont été mis à jour.
  => The privacy settings have been updated.

block 3  x=40 y=281 w=517 h=24  confidence=96  language=en, already in target language
  This sentence is already written in English.

block 4  x=701 y=361 w=205 h=19  confidence=96  language=es
  Guardar cambios
  => Save changes
```

How blocks are handled (`src/core/block_translator.cpp`):

- Wrapped lines are joined before detection and translation, since screen
  text breaks where the layout ends rather than where sentences end.
- Detections below 70% probability are treated as unknown; short labels give
  weak signals.
- Blocks already in the target language, or in a language on the never
  translate list, are left alone; a language with no installed model is
  reported as such.
- All blocks of one language are translated in a single batch.

Measured on the 1200x420 test image above (Release, Ryzen 7 9700F): 0.56 s and
728 MB peak memory. The memory is the Latin OCR model (about 270 MB) plus three
translation models loaded at once; keeping only recently used models loaded
comes with the change detection milestone.

## Proof of concept: live overlay on Linux (milestones 3 and 4)

`screenlingo` watches the screen and shows translations next to foreign text.
`screenlingo-cli --screen` does a single scan and prints what it found.

```sh
cmake --preset release && cmake --build --preset release
./build/release/src/screenlingo-cli --screen --models build/models   # one scan, printed
./build/release/src/screenlingo --models build/models                # live overlay
```

The first run asks, through GNOME's screen-sharing dialog, which screen to
share. The portal's restore token is kept in `~/.local/state/screenlingo`
(or `--state DIR`), so later runs skip the dialog.

### What it does

- **Capture.** On Wayland, through xdg-desktop-portal's ScreenCast API and
  PipeWire (`src/platform/linux/wayland`). Frames arrive only when the screen
  changes and at most 5 a second, and stay in memory. On X11, xcb reads the
  root window directly.
- **Active window.** GNOME on Wayland does not tell applications which
  window is focused or where it is, so a small GNOME Shell extension does
  (`extras/gnome-shell-extension`). It shares only the application ID and
  window rectangle, on the local session bus. Without it the whole first
  monitor is scanned.
- **Filtering.** Blocks with OCR confidence below 60% or fewer than three
  letters are skipped (icons, thumbnails), and a translation that changes
  nothing (short English labels misdetected as another language) gets no chip.
- **Overlay.** Each translated block gets a frameless, translucent,
  always-on-top window below it, flipped above it near the bottom of the
  screen. The block nearest the pointer shows the full translation and lets
  clicks through; the others show a small dot that expands on hover. GNOME
  has no blur for application windows, so chips use a dark translucent
  background. On Wayland the overlay runs through XWayland, because only X11
  lets a window choose its own screen position.
- **Memory.** Crash dumps are disabled at startup; once screen sharing is set
  up the process is also marked non-dumpable. That is not done earlier
  because the portal identifies callers through `/proc`. At most two
  translation models stay loaded.

### Installing the GNOME Shell extension

```sh
scripts/install_gnome_extension.sh
```

GNOME on Wayland loads newly installed extensions only after logging out and
back in; then run `gnome-extensions enable screenlingo@waseertanvir.github.io`
if the script could not enable it.

### Known limitations

Measured on a 2560x1440 monitor without the extension (Release, Ryzen 7 9700F):
one scan of the whole monitor takes about 17 s and the process peaks around
1.2 GB. The app rescans every 2 s (`--interval`) whether or not anything
changed, and has no tray icon yet; stop it with Ctrl+C. Scanning only the
active window, scanning only after changes, and caching are the next steps.

## Proof of concept on Windows

The same overlay runs on Windows 10 (1703 or newer) and Windows 11. The
Windows code is in `src/platform/windows`:

- **Capture.** GDI copies the needed part of the composed desktop
  (`BitBlt`). No permission dialog is needed, so `--state` is unused.
- **Active window.** The foreground window's client area
  (`GetForegroundWindow`); its application ID is the executable's name.
- **Pointer.** `GetCursorPos`.
- **Scaling.** The process is per-monitor DPI aware and Qt's own scaling is
  turned off, so window bounds, the pointer, captured pixels and chips all use
  physical pixels, even across monitors with different scale factors. Chips
  scale their text by the monitor's DPI instead.
- **Memory.** Unhandled crashes end the process before Windows Error
  Reporting can write a dump, and the process's access list lets other
  processes only see, wait for and end it, not read its memory
  (administrators with the debug privilege still can).
- **Paths.** Models in `%LOCALAPPDATA%\ScreenLingo\models`, which
  `scripts/setup_models.cmake` also uses by default.

### Building on Windows

Install Visual Studio 2022 (or its Build Tools) with the "Desktop development
with C++" workload, which brings MSVC, CMake and Ninja, and Git. Then, in an
**x64 Native Tools Command Prompt for VS 2022**:

```bat
git clone https://github.com/microsoft/vcpkg.git C:\vcpkg
git -C C:\vcpkg checkout 2026.10.16
C:\vcpkg\bootstrap-vcpkg.bat -disableMetrics
set VCPKG_ROOT=C:\vcpkg

cd ScreenLingo
cmake --preset windows-release
cmake --build --preset windows-release
cmake "-DONLY=Latin;de;fr;es" -P scripts/setup_models.cmake
```

The first configure builds every dependency, Qt and Marian included, and
takes a while (roughly an hour). Only release libraries are built: Marian is
release-only, and MSVC cannot mix debug and release runtimes in one program,
so there is no Windows debug preset. Keep the checkout path short (for
example `C:\src\ScreenLingo`) to stay clear of Windows' path length limit.

Executables, the translation DLL and the copied Qt and vcpkg DLLs all land in
`build\windows-release\bin`:

```bat
build\windows-release\bin\screenlingo-cli.exe --screen --delay 3   & rem one scan, printed
build\windows-release\bin\screenlingo.exe                          & rem live overlay
ctest --preset windows-release
```

Stop the overlay with Ctrl+C in its console window. If MSVC reports a warning
that stops the build, `-DSCREENLINGO_WARNINGS_AS_ERRORS=OFF` on the configure
command lets it through; please report it so it can be fixed.

### Cross-building for Windows on Linux

Without Visual Studio, the Windows version can be built on Ubuntu with
MinGW-w64 and tested under Wine:

```sh
sudo apt install -y g++-mingw-w64-x86-64-posix wine64
cmake --preset mingw-release && cmake --build --preset mingw-release
ctest --preset mingw-release              # runs the tests under Wine
scripts/package_windows.sh "Latin;de;fr;es"
```

`scripts/package_windows.sh` collects the executables, every DLL they need,
Qt's Windows plugin and the GCC runtime, plus the named models, into
`build/package/ScreenLingo-windows.zip`. Unzipped anywhere, `screenlingo.exe`
runs as is: a `models` folder next to the executable takes precedence over
`%LOCALAPPDATA%\ScreenLingo\models`.

To make bergamot and its dependencies build with MinGW, the overlay ports
lowercase Windows header and library names (Linux file systems are
case-sensitive), build PCRE2 with the cross compiler instead of the host one,
and drop `-Werror` from Marian. `triplets/x64-mingw-dynamic-release.cmake`
turns off Qt's WebAssembly deployment tool, which a cross build cannot get
from the host tools.

## Building, testing and linting

| Preset | What it does |
|---|---|
| `debug` | Debug build with AddressSanitizer and UndefinedBehaviorSanitizer |
| `release` | Optimized build |
| `lint` | Debug build where clang-tidy checks every file and fails on any finding |
| `windows-release` | Optimized MSVC build on Windows (see above) |
| `mingw-release` | Windows build cross-compiled on Linux with MinGW-w64; tests run under Wine |

```sh
cmake --preset debug && cmake --build --preset debug && ctest --preset debug
cmake --preset lint && cmake --build --preset lint
clang-format --dry-run --Werror $(git ls-files '*.cpp' '*.h')
```

OCR and translation integration tests use the models in `build/models` (or
`SCREENLINGO_MODELS_DIR`) and are skipped if the Latin OCR model or the German
translation model is missing.

`scripts/dev_build.sh`, `scripts/dev_test.sh` and `scripts/dev_lint.sh` wrap
these commands and print only diagnostics.

## Measuring performance

`scripts/measure_process.sh PID [SECONDS]` reports a running process's average
CPU use and its resident, peak and proportional memory.

## Layout

```
src/core/       pipeline types and logic; no OS or third-party headers
src/engines/    third-party engines behind core interfaces (tesseract/, leptonica/, cld3/, bergamot/)
src/platform/   OS-specific code (linux/ so far): capture, window tracking, paths
src/ui/         Qt overlay windows
src/app/        the overlay application
src/cli/        the command-line tool
extras/         the GNOME Shell extension
tests/          GoogleTest suites and fixture images
ports/          vcpkg overlay ports
models/         pinned model URLs and checksums
scripts/        model setup and measurement
```

## License

Copyright (C) 2026 Tanvir Waseer

ScreenLingo is free software, licensed under the GNU General Public
License v3.0. See [LICENSE](LICENSE) for the full text.
