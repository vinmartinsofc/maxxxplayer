# Feature: Vertical mini player and Windows taskbar controls

Status: Implemented; manual taskbar verification pending

## Goal

Let users reduce the full player to a portrait mini player, then minimize it to the taskbar without losing playback controls.

## Behavior

- A dedicated Mini player action converts the full interface to a compact vertical player showing artwork, track title and artist, waveform, and Previous/Play-Pause/Next controls.
- The same waveform widget is used in both layouts, preserving seeking and mouse-wheel zoom in mini mode.
- The compact player hides the playlist and full-window controls, while preserving playback and queue state.
- The compact player's restore control returns to the full window at its prior geometry and maximized state.
- The standard minimize action minimizes the current layout directly to the Windows taskbar; restoring the window preserves whether it was full-size or compact.
- The Windows taskbar thumbnail toolbar provides Previous, Play/Pause, and Next controls while the window is minimized or hovered.
- Taskbar thumbnail control icons remain legible on both light and dark taskbar preview surfaces.
- Thumbnail toolbar availability and button state are updated as the queue and playback state change.
- Window resizing remains available in both full and compact modes.

## Acceptance criteria

1. The dedicated Mini player action switches to a narrow portrait layout with synchronized track metadata and playback controls.
2. Restoring from the mini player returns to the full layout and prior window geometry/state.
3. The waveform remains visible, seekable, and zoomable in the mini player.
4. Minimize reaches the taskbar in one click, and taskbar thumbnail buttons operate the current queue.
5. Taskbar Play/Pause icon and tooltip reflect the active playback state.
6. The taskbar integration uses Windows APIs and does not add a runtime dependency.
7. Taskbar control icons have sufficient contrast on both light and dark taskbar preview surfaces, including after the Windows theme changes.

## Out of scope

- Always-on-top behavior or configurable mini-player dimensions.
- Custom taskbar jump lists and system media transport key integration.
