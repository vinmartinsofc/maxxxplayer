# Feature: Windows installer

Status: In progress

## Goal

Package MaXXXPlayer for direct installation on supported 64-bit Windows systems without requiring users to install Qt separately.

## Behavior

- Produce a versioned Inno Setup `.exe` from the release build.
- Install per-user under Local AppData without requiring administrator privileges.
- Include the application executable, Qt runtime, Qt Multimedia plugins, and required compiler runtime.
- Add a Start Menu shortcut, offer an optional desktop shortcut, and provide a standard uninstaller.
- Keep build tools, tests, and other development artifacts out of the installed application.
- Launch the player as a GUI application without opening a command prompt.

## Acceptance criteria

1. A documented PowerShell command builds the release target and produces `dist/MaXXXPlayer-Setup-<version>.exe`.
2. The installer contains the deployed Qt and compiler runtime dependencies and does not include test executables.
3. The application installs and launches on a clean compatible Windows machine without a separately installed Qt runtime.
4. The installer supports per-user installation, Start Menu launch, optional desktop shortcut, and uninstall.
5. Launching the installed player does not open a command prompt.
