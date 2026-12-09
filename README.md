# MaXXXPlayer

MaXXXPlayer is a lightweight, Windows-first music player focused on fast startup, a clean interface, drag-and-drop playlists, and an interactive waveform.

## Project status

MaXXXPlayer supports local playback, drag-and-drop playlists, decoder-provided metadata and artwork, embedded BPM/key tags, asynchronous BPM/key analysis, and cached waveform seeking.

## Demo

The demo clips use a neutral MaXXXPlayer cover tile in place of the source album artwork.

**Playlist and playback controls**

![Playlist and playback controls](docs/media/playlist-controls.gif)

**Themes and appearance settings**

![Themes and appearance settings](docs/media/appearance-settings.gif)

## Download

The Windows installer is generated locally and has not been published as a GitHub release yet. Once a release is available, download it from [GitHub Releases](https://github.com/vinmartinsofc/maxxxplayer/releases). To build the installer locally, see [Windows installer](#windows-installer).

## Requirements

- CMake 3.24 or newer
- C++20 compiler
- Qt 6.5 or newer (Widgets, Concurrent, Multimedia, Network)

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

## Windows installer

Install Inno Setup 6 and configure a CMake Release build with Qt 6. Run the packaging script from PowerShell:

```powershell
.\scripts\package-windows.ps1 -BuildDir build-mingw
```

The script stages only `MaXXXPlayer.exe` and its deployed Qt/compiler runtime dependencies, then creates `dist\MaXXXPlayer-Setup-<version>.exe`. The setup installs per-user under Local AppData, creates a Start Menu shortcut, offers an optional desktop shortcut, and includes an uninstaller.

The installer is for 64-bit Windows and bundles the Qt, multimedia plugin, and MinGW runtime files. End users do not need C++, Visual Studio, MinGW, or a separate Qt installation; Inno Setup is only required on the machine that builds the installer.

The installer registers MaXXXPlayer as an available handler for AAC, AIFF, FLAC, M4A, MP3, OGG, OPUS, WAV, and WMA files. Use **Open with** or Windows **Default apps** to choose it; installation does not replace your current default. Double-clicked audio files then open in MaXXXPlayer with its icon. Selecting multiple files opens them in one player instance; non-audio files in a mixed selection are ignored.

## SDD

Product requirements and acceptance criteria are under `specs/`. Start with `specs/001-player-foundation/spec.md`; contributor handoff instructions are in `AGENTS.md`.
