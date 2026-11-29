# MaXXXPlayer

MaXXXPlayer is a lightweight, Windows-first music player focused on fast startup, a clean interface, drag-and-drop playlists, and an interactive waveform.

## Project status

The project has drag-and-drop playlist ingestion, local playback, decoder-provided title/artist/cover, and asynchronous waveform peaks with caching and seeking. The panoramic monolith redesign is defined in `specs/005-visual-identity-monolith-ui/`; BPM/key analysis remains pending.

## Requirements

- CMake 3.24 or newer
- C++20 compiler
- Qt 6.5 or newer (Widgets)

## Build

```powershell
$qt = "C:\Qt\6.12.1\mingw_64"
$mingw = "C:\Qt\Tools\mingw1510_64\bin"
$env:Path = "$mingw;$qt\bin;C:\Qt\Tools\Ninja;$env:Path"
cmake -S . -B build-mingw -G Ninja `
  -DCMAKE_CXX_COMPILER="$mingw\g++.exe" `
  -DCMAKE_PREFIX_PATH="$qt" `
  -DCMAKE_BUILD_TYPE=Release
cmake --build build-mingw
```

The executable target is `MaXXXPlayer`. The commands above use the Qt/MinGW kit installed in this environment; update `$qt` and `$mingw` if your installation uses different paths. On Windows, each build deploys the required Qt DLLs, plugins, and MinGW runtime next to the executable, so it can be launched directly from Explorer.

## SDD

Product requirements and acceptance criteria are under `specs/`. Start with `specs/001-player-foundation/spec.md`; contributor handoff instructions are in `AGENTS.md`.
