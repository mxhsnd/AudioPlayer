# AudioPlayer

A desktop audio player and soundboard built with Qt 6 and CMake.

AudioPlayer is designed for quickly importing local audio files, organizing them into boards, and playing them with responsive controls in a dark desktop UI.

## Features

- Drag and drop local audio files into the window
- Organize sounds across multiple tabs
- Play, stop, and fade out audio playback
- Global volume control
- Button reorder mode for arranging sounds visually
- Auto-save and project save/load support
- Background file validation for smoother bulk imports
- Built-in audio format conversion flow via FFmpeg
- Dark themed Qt Widgets interface

## Tech stack

- C++17
- Qt 6 Widgets
- Qt Multimedia
- Qt Svg
- Qt Concurrent
- CMake

## Supported audio formats

The importer explicitly accepts common formats such as:

- MP3
- WAV
- OGG
- FLAC
- M4A
- AAC
- WMA

Qt Multimedia may support additional formats depending on the deployed runtime.

## Build requirements

- CMake 3.16 or newer
- A C++17 compiler
- Qt 6 with these components:
  - Widgets
  - Multimedia
  - Svg
  - Concurrent
  - LinguistTools

## Build

### Windows example

```bash
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build --config Release
```

### Generic CMake

```bash
cmake -S . -B build
cmake --build build
```

## Run

After building, launch the generated `AudioPlayer` executable from the build output directory.

## FFmpeg note

This repository does not include bundled FFmpeg binaries.

The project currently contains an audio conversion dialog that looks for `ffmpeg.exe` under `3rdparty/ffmpeg/bin/` relative to the app or source tree. If you want conversion to work, provide FFmpeg separately in that location or adapt `audioconverter.cpp` to your local setup.

Playback itself relies on Qt Multimedia.

## Project structure

- `main.cpp` — application entry point
- `mainwindow.cpp` / `mainwindow.h` / `mainwindow.ui` — main window and primary interaction flow
- `sound.cpp` / `sound.h` — sound playback model
- `soundbutton.cpp` / `soundbutton.h` — sound button UI and interaction
- `soundboardwidget.cpp` / `soundboardwidget.h` — tab board with drag-reorder behavior
- `audiomanager.cpp` / `audiomanager.h` — sound collection and bulk control
- `projectmanager.cpp` / `projectmanager.h` — project persistence and autosave timer
- `fileimporter.cpp` / `fileimporter.h` — asynchronous file validation/import pipeline
- `audioconverter.cpp` / `audioconverter.h` — FFmpeg-based conversion dialog
- `settingspage.cpp` / `settingspage.h` — settings dialog
- `plasmabackground.cpp` / `plasmabackground.h` — animated background effect

## What is intentionally not committed

This repository excludes local and generated artifacts such as:

- `build/` output
- `.qtcreator/` project-local IDE files
- bundled FFmpeg binaries under `3rdparty/ffmpeg/bin` and `3rdparty/ffmpeg/lib`
- runtime logs

## Known limitations

- The conversion feature assumes a Windows-style `ffmpeg.exe` path.
- Packaging steps are not yet automated in this repository.
- Some UI text is currently Chinese-first.

## License

MIT. See `LICENSE`.
