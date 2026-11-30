# Feature: File navigation, waveform interaction, and player preferences

Status: In progress

## Goal

Make MaXXXPlayer usable as a standalone desktop music player without relying on drag-and-drop, while keeping playback controls discoverable and configurable.

## Behavior

- Provide an Open Music action and `Ctrl+O` that opens a multi-select audio file dialog. Selecting tracks from one folder and confirming queues them in deterministic filename order and starts the first track. Drag-and-drop remains an optional shortcut.
- A playlist context menu opens the selected track's actual containing folder in Windows File Explorer and selects that file.
- Waveform seeking remains enabled for every seekable track. The mouse wheel zooms around the pointer; zoom is bounded and seeking maps to the visible portion of the waveform.
- Artwork backdrop blur has persistent user-selectable strengths, including off. The backdrop remains available when enabled.
- Provide persistent light/dark themes and a playlist show/hide control.
- Reduce the initial window footprint while keeping native edge resizing, Aero Snap, and taskbar controls.
- The Space key toggles playback for the current/selected track.
- Playback status leaves its loading state when media becomes ready or playback starts.
- Provide a volume slider and an `M` mute/unmute button; use clear contrast in both themes and compact metadata pills.

## Acceptance criteria

1. `Ctrl+O`, Open Music, multi-select, and Enter add selected audio in deterministic folder order and start the first track.
2. The selected playlist item can be revealed in Explorer from its context menu.
3. Seeking works on successive seekable tracks; wheel zoom is pointer-anchored and wheel-down restores the full waveform.
4. Blur strength, theme, and playlist visibility are controllable; theme and blur preference persist across restarts.
5. The playlist can be hidden and restored without losing tracks or playback state.
6. Space toggles playback without requiring the transport button.
7. Volume can be adjusted and toggled between muted/unmuted; the mute control reflects the current state.
8. Track loading status does not remain visible after media is ready.
9. Metadata pills remain compact in the Now-Playing row and waveform colors are legible in light mode.
10. The window opens at a compact size and can be resized from its edges and corners.

## Constraints

- Keep all file discovery and artwork processing off the UI thread where applicable.
- Do not fabricate metadata or waveform samples.
- Preserve existing drag-and-drop behavior as an additional input method.
