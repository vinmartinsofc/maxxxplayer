# Feature: Player foundation and now-playing UI

Status: In progress

## Goal

Create a lightweight Windows-first music player foundation with a modern, minimal interface. The application should feel ready quickly and must not block startup on library scanning or audio analysis.

## User experience

- The main window presents the current track, artist, BPM, musical key, album artwork, waveform, timeline, and simple transport controls.
- Album artwork, when available, may be used as a softly blurred and subdued background; foreground text and waveform remain sharp and readable.
- A missing cover uses a neutral placeholder.
- Dragging a set of audio files or a music folder into the player adds discovered tracks to a playlist. Folder traversal and metadata work must not freeze the interface.
- The waveform is navigable; clicking or dragging seeks playback.

## Metadata behavior

- Read artist, title, BPM, key, and embedded artwork from supported tags when present.
- If BPM or key is absent, analyze the audio asynchronously and cache the result.
- Never display fabricated values. Show a clear pending or unavailable state while analysis has not produced a value.
- BPM and key are estimates when calculated; the UI or documentation must not imply certainty.

## Performance and quality requirements

- Show the usable main window before scanning folders, reading every track, or computing analysis.
- Keep all scanning, artwork decoding, and analysis work off the UI thread.
- Preserve playback responsiveness while analysis runs.
- Avoid rescanning or recomputing analysis for unchanged files when cached results are available.
- Keep album-art blur subtle, with sufficient contrast for controls and metadata.

## Acceptance criteria

1. The application launches to a usable, modern dark UI with no library or track required.
2. Empty, loading, missing, and unavailable metadata states are visually distinct; no placeholder is presented as a real analysis result.
3. The now-playing layout has dedicated artist/title, BPM, key, album-art, waveform, timeline, and transport areas.
4. Adding files or folders does not block the UI; supported tracks appear in playlist order.
5. Waveform seeking and transport controls operate on the active track.
6. Artwork and calculated BPM/key do not delay initial window display.

## Out of scope for the foundation milestone

- Cloud services, accounts, streaming, and remote library management.
- DJ mixing, effects, and advanced audio routing.
- A plugin ecosystem.
- Automatic online artwork lookup.
