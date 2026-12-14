# ScreenLingo

A live on-screen translator that runs fully offline. It watches the active
window, finds text in a foreign language and shows the translation in a small
translucent chip under that text.

Captured pixels and recognized text stay in memory and are never written to
disk. The only network access is the one-time model download in
`scripts/setup_models.cmake`, where every file is checked against a pinned SHA-256.

Development happens in milestones; each section below describes what the
current milestone can do and how to build and run it.

## Prerequisites (Ubuntu)

```sh
sudo apt install -y build-essential ninja-build clang-format clang-tidy \
    curl zip unzip tar autoconf autoconf-archive automake libtool bison pkg-config

git clone https://github.com/microsoft/vcpkg.git ~/vcpkg
git -C ~/vcpkg checkout 2026.10.16
~/vcpkg/bootstrap-vcpkg.sh -disableMetrics
export VCPKG_ROOT=~/vcpkg          # add this to your shell profile
```

C++20, CMake 3.25 or newer and GCC 13 or newer (or Clang 17 or newer) are required.
vcpkg builds every dependency from the versions pinned in `vcpkg.json` and
`vcpkg-configuration.json` on the first configure.

## Dependencies

| Library | Version | Why it is needed |
|---|---|---|
| Tesseract | 5.5.3 | OCR. Built from `ports/tesseract` without curl and libarchive, so no network code is linked. |
| Leptonica | 1.87.0 | Tesseract's image library; also decodes image files for the CLI. |
| GoogleTest | 1.18.0 | Tests only (`tests` manifest feature). |

## Models

```sh
cmake -DMODELS_DIR=build/models -P scripts/setup_models.cmake          # all scripts, about 340 MB
cmake -DMODELS_DIR=build/models -DONLY=Latin -P scripts/setup_models.cmake   # just Latin, about 100 MB
```

Without `MODELS_DIR` the models go to `~/.local/share/screenlingo/models`
(Linux), which is also where the programs look by default. Running the script
again only downloads files that are missing or fail their checksum.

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

## Building, testing and linting

| Preset | What it does |
|---|---|
| `debug` | Debug build with AddressSanitizer and UndefinedBehaviorSanitizer |
| `release` | Optimized build |
| `lint` | Debug build where clang-tidy checks every file and fails on any finding |

```sh
cmake --preset debug && cmake --build --preset debug && ctest --preset debug
cmake --preset lint && cmake --build --preset lint
clang-format --dry-run --Werror $(git ls-files '*.cpp' '*.h')
```

OCR integration tests use the models in `build/models` (or
`SCREENLINGO_MODELS_DIR`) and are skipped if the Latin model is missing.

## Measuring performance

`scripts/measure_process.sh PID [SECONDS]` reports a running process's average
CPU use and its resident, peak and proportional memory.

## Layout

```
src/core/       pipeline types and logic; no OS or third-party headers
src/engines/    third-party engines behind core interfaces (tesseract/, leptonica/)
src/platform/   OS-specific code (linux/ so far)
src/cli/        the command-line tool
tests/          GoogleTest suites and fixture images
ports/          vcpkg overlay ports
models/         pinned model URLs and checksums
scripts/        model setup and measurement
```
