# Feature: Windows file associations

Status: In progress

## Goal

Make MaXXXPlayer available as a Windows app for supported audio files, so users can choose it through "Open with" or Windows default-app settings and launch tracks by double-clicking when it is the selected default.

## Behavior

- The Windows installer registers MaXXXPlayer for AAC, AIFF, FLAC, M4A, MP3, OGG, OPUS, WAV, and WMA files.
- The installer makes the app available in Windows "Open with" and default-app settings without silently replacing the user's current default.
- Registered audio files use the MaXXXPlayer application icon when Windows uses MaXXXPlayer as their selected association.
- Launching MaXXXPlayer with one or more supported audio paths adds them to the playlist and starts the first supplied track.
- When Windows opens multiple selected files separately, only one MaXXXPlayer instance remains active; subsequent launches forward their paths to that instance.
- Unsupported files included in a selection are ignored.
- The application has at most one running instance.
- Normal launches without file arguments retain session restoration behavior.
- The application and installer use the supplied MaXXXPlayer Windows icon.

## Acceptance criteria

1. The installer registers each supported audio extension for "Open with" and Windows default-app selection, and uninstall removes only MaXXXPlayer's registrations.
2. Opening one supported audio file with MaXXXPlayer starts it; multiple supplied files are queued in one active instance and the first supplied track starts.
3. The user's existing default app is not changed by installation.
4. The Windows application and installer display the supplied icon.
5. Selecting audio and non-audio files together queues only supported audio files.
6. Launching MaXXXPlayer again forwards file paths to the existing instance instead of starting another player instance.

## Out of scope

- Associating image, video, or playlist files.
- Forcing MaXXXPlayer to become the Windows default app.
